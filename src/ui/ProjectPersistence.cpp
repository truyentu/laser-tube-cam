#include "DocumentController.h"
#include "PortableProjectRestore.h"
#include <core/document_state.h>
#include <io/ProjectFile.h>
#include <QFileInfo>
#include <core/tolerances.h>
#include <algorithm>
#include <limits>
namespace ltc {
bool DocumentController::saveProject(const QString &path,io::IAtomicFileStore &store,QString *error) {
  const auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(path.trimmed().isEmpty()||!path.endsWith(".ltcp",Qt::CaseInsensitive))return fail("Choose an editable project path ending in .ltcp");
  if(generating_||playbackBusy_)return fail("Workspace is busy - wait until stopped");
  try {
    const auto snapshot=captureProject();
    const DocumentToken token{doc_.layerProject.generation,doc_.layerProject.contentRevision};
    // Do not acknowledge a portable Save which this runtime cannot restore.
    // Validate before beginning the atomic write, preserving any previous file.
    const auto rebuilt=reconstructPortableProject(snapshot);
    for(const auto &source:doc_.library) {
      const auto &features=source.id==layerWorkspace_.partId?doc_.features:source.features;
      const auto regenerated=std::find_if(rebuilt.library.begin(),rebuilt.library.end(),[&](const auto &p){return p.id==source.id;});
      if(regenerated==rebuilt.library.end()||features.features.size()!=regenerated->features.features.size())
        throw LayerError("Runtime source has no matching portable geometry recipe");
      for(const auto &feature:features.features) {
        const auto f=std::find_if(regenerated->features.features.begin(),regenerated->features.features.end(),[&](const auto &v){return v.id==feature.id;});
        if(f==regenerated->features.features.end()||f->type!=feature.type||f->isThrough!=feature.isThrough||
           f->boundary3D.points.size()!=feature.boundary3D.points.size())
          throw LayerError("Runtime contour differs from its portable geometry recipe");
        for(size_t i=0;i<feature.boundary3D.points.size();++i) {
          const auto difference=(feature.boundary3D.points[i]-f->boundary3D.points[i]).length();
          if(!std::isfinite(difference)||difference>tol::gapClose)
            throw LayerError("Source geometry changed without a reproducible authoring recipe");
        }
      }
    }
    if(doc_.layerProject.generation!=token.generation||doc_.layerProject.contentRevision!=token.contentRevision||generating_||playbackBusy_)
      return fail("Context changed - save the current project again");
    // LayerProject is the controller's single runtime clock, shared with all
    // existing dialog/worker guards. The headless state validates this handoff.
    DocumentState state(snapshot.project,{token.generation,token.contentRevision,savedRevision_});
    const auto receipt=io::saveProjectFile(store,std::filesystem::path(path.toStdWString()),state,snapshot);
    if(!receipt.acknowledged||doc_.layerProject.generation!=token.generation||
       doc_.layerProject.contentRevision!=token.contentRevision)
      return fail("Project bytes committed; current document changed and remains unsaved");
    savedRevision_=token.contentRevision;projectFilename_=path;setDirty(false);emit documentChanged();return true;
  }catch(const std::exception &e){return fail(QString::fromUtf8(e.what()));}
}
bool DocumentController::openProject(const QString &path,io::IAtomicFileStore &store,QString *error) {
  const auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(path.trimmed().isEmpty()||!path.endsWith(".ltcp",Qt::CaseInsensitive))return fail("Choose an editable project path ending in .ltcp");
  if(generating_||playbackBusy_)return fail("Workspace is busy - wait until stopped");
  const DocumentToken token{doc_.layerProject.generation,doc_.layerProject.contentRevision};
  if(token.generation==std::numeric_limits<std::uint64_t>::max())return fail("Project generation exhausted");
  try {
    const auto file=io::readProjectFile(store,std::filesystem::path(path.toStdWString()));
    auto candidate=reconstructPortableProject(file);
    if(doc_.layerProject.generation!=token.generation||doc_.layerProject.contentRevision!=token.contentRevision||generating_||playbackBusy_)
      return fail("Context changed - reopen the project");

    // Option A2: Auto-repair legacy projects with physically unsafe cutting order
    // (e.g. chuck-end cutoff before interior holes, H-beam/T-steel flange before web,
    // or child contour after parent) and emit a clear user-visible log notice.
    int repairedResults = 0;
    int totalPlacements = 0;
    int totalChuckBeforeInterior = 0;
    int totalFlangeBeforeWeb = 0;
    int totalChildAfterParent = 0;
    for (auto &res : candidate.layerProject.results) {
      if (!res.stale.empty() || res.locked || res.placementItems.empty()) continue;
      const auto audit = inspectResultCuttingOrderSafety(candidate, res.id);
      if (audit.isSafe) continue;
      if (auto safe = ::ltc::sortResultPhysicallySafe(candidate, res.id); safe && safe->changed) {
        res.order = std::move(safe->order);
        ++repairedResults;
        totalPlacements += audit.placementsAffected;
        totalChuckBeforeInterior += audit.chuckEndBeforeInteriorCount;
        totalFlangeBeforeWeb += audit.flangeBeforeWebCount;
        totalChildAfterParent += audit.childAfterParentCount;
      }
    }
    QString notice;
    if (repairedResults > 0) {
      QStringList reasons;
      if (totalChuckBeforeInterior > 0)
        reasons << QStringLiteral("%1 chuck-end-before-hole").arg(totalChuckBeforeInterior);
      if (totalFlangeBeforeWeb > 0)
        reasons << QStringLiteral("%1 flange-before-web").arg(totalFlangeBeforeWeb);
      if (totalChildAfterParent > 0)
        reasons << QStringLiteral("%1 child-after-parent").arg(totalChildAfterParent);
      notice = QString::fromUtf8(
                   "Auto-repaired unsafe cutting order (A2) in %1 result(s) (%2 placement(s): %3) — "
                   "Phase 1 Free-end (Web→Flange) → Phase 2 Holes (x_max) → Phase 3 Chuck-end (Web→Flange).")
                   .arg(repairedResults)
                   .arg(totalPlacements)
                   .arg(reasons.join(QStringLiteral(", ")));
    }

    const auto current=file.resumeContext?file.resumeContext->partId:std::string();
    replaceValidatedDocument({std::move(candidate),current,false});projectFilename_=path;
    lastProjectNotice_ = notice;
    emit documentChanged();
    if (!notice.isEmpty()) emit projectNotice(notice);
    return true;
  }catch(const std::exception &e){return fail(QString::fromUtf8(e.what()));}
}
}
