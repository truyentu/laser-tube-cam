#include "DocumentController.h"
#include <core/cam_job_assembly.h>
#include <QDir>
#include <QFileInfo>
#include <QPointer>
#include <QScopeGuard>
#include <limits>

namespace ltc {
namespace {
bool sameDestination(const QString &destination,const QString &editable) {
  if(editable.isEmpty())return false;
  const QFileInfo target(destination),project(editable);
  const auto a=QDir::cleanPath(target.absoluteFilePath());
  const auto b=QDir::cleanPath(project.absoluteFilePath());
#ifdef _WIN32
  if(a.compare(b,Qt::CaseInsensitive)==0)return true;
#else
  if(a==b)return true;
#endif
  if(!target.exists()||!project.exists())return false;
  std::error_code error;
  const bool equivalent=std::filesystem::equivalent(
      std::filesystem::path(a.toStdWString()),std::filesystem::path(b.toStdWString()),error);
  if(error)throw LayerError("Cannot verify destination identity; choose another destination");
  return equivalent;
}
std::vector<ResultId> strings(const QStringList &values) {
  std::vector<ResultId> out;out.reserve(values.size());
  for(const auto &id:values)out.push_back(id.toStdString());return out;
}
}
std::shared_ptr<const PreparedJobExport> DocumentController::prepareJobExport(
    ResultScope scope,const QString &current,const QStringList &checked,QString *error) {
  try {
    if(jobWriteBusy_||layerWorkspace().busy||pendingCam_)throw LayerError("Workspace is busy - wait until stopped");
    pendingJobExport_.reset();
    const DocumentToken token{doc_.layerProject.generation,doc_.layerProject.contentRevision};
    const auto context=layerToken(layerProject(),layerWorkspace());
    const auto project=captureProject().project;
    const auto selected=buildJobPreview(project,static_cast<JobPreviewScope>(scope),current.toStdString(),strings(checked));
    std::vector<CamSourcePaths> paths;paths.reserve(selected.sources.size());
    for(const auto &source:selected.sources) {
      QString message;
      if(!compileCamPaths(source.partId,&message))
        throw LayerError("/parts/"+source.partId+": "+message.toStdString());
      const auto path=camPaths(source.partId);
      if(!path)throw LayerError("Missing validated CAM path: "+source.partId);
      paths.push_back(*path);
    }
    if(token!=DocumentToken{doc_.layerProject.generation,doc_.layerProject.contentRevision}||
       context!=layerToken(layerProject(),layerWorkspace()))throw LayerError("Context changed - reopen this dialog");
    auto assembled=assembleCamJob(project,static_cast<JobPreviewScope>(scope),current.toStdString(),strings(checked),paths);
    if(assembled.isErr())throw LayerError(assembled.error().path+": "+assembled.error().message);
    // C187: carry vendor extensions (e.g. mach3wpfDatumSync, companionMeta) from the open project into the
    // exported G4 cam-job instead of wiping them to {} - Mach3WPF needs initialBendRollDeg/sourceYbcDigest.
    io::CamJobDocument document{assembled.takeValue(),doc_.extensionFields};
    io::validateCamJob(document.job); // Typed per-job producer/geometry/codec/resource report.
    pendingJobExport_=std::make_shared<const PreparedJobExport>(PreparedJobExport{std::move(document),token,context});
    jobExportCamOperation_=camOperationId_;return pendingJobExport_;
  }catch(const std::exception &e){if(error)*error=QString::fromUtf8(e.what());return {};}
}
bool DocumentController::isJobExportCurrent(const std::shared_ptr<const PreparedJobExport> &candidate) const {
  if(!candidate||candidate!=pendingJobExport_||layerWorkspace().busy||pendingCam_||
     jobExportCamOperation_!=camOperationId_||
     candidate->token!=DocumentToken{doc_.layerProject.generation,doc_.layerProject.contentRevision}||
     candidate->context!=layerToken(layerProject(),layerWorkspace()))return false;
  for(const auto &source:candidate->document.job.paths) {
    const auto current=camPaths(source.partId);
    if(!current||current->stamp!=source.stamp||current->layerRevision!=source.layerRevision||
       current->producerSignature!=source.producerSignature||current->sourceDigest!=source.sourceDigest)return false;
  }
  return true;
}
void DocumentController::cancelJobExport(const std::shared_ptr<const PreparedJobExport> &candidate) {
  if(candidate==pendingJobExport_)pendingJobExport_.reset();
}
std::optional<JobExportReceipt> DocumentController::writeJobExport(
    const std::shared_ptr<const PreparedJobExport> &candidate,const QString &path,
    io::IAtomicFileStore &store,QString *error) {
  try {
    if(jobWriteBusy_)throw LayerError("An export write is already in progress");
    if(path.trimmed().isEmpty()||!path.endsWith(".ltcp",Qt::CaseInsensitive))
      throw LayerError("Choose an output destination ending in .ltcp");
    if(sameDestination(path,projectFilename_))
      throw LayerError("Choose a different destination; this is the open editable project.");
    if(!isJobExportCurrent(candidate))throw LayerError("Context changed - reopen this dialog");
    // Own detached bytes/snapshot across begin/commit. No DocumentState or Save
    // acknowledgment after this call, even when a store callback replaces New.
    const auto owned=candidate;
    const QString destination=path;
    jobWriteBusy_=true;
    QPointer<DocumentController> alive(this);
    const auto reset=qScopeGuard([alive]{if(alive)alive->jobWriteBusy_=false;});
    const auto receipt=io::exportCamJobFile(store,std::filesystem::path(destination.toStdWString()),owned->document);
    return JobExportReceipt{destination,receipt.bytes};
  }catch(const std::exception &e){if(error)*error=QString::fromUtf8(e.what());return std::nullopt;}
}
Result<std::string, QString> DocumentController::compileG4Gcode(
    ResultScope scope,
    const QString &currentResultId,
    const QStringList &checkedResultIds,
    const PostProcessorOptions &opts,
    PostProcessAuditReport *outAudit) {
  try {
    if (jobWriteBusy_ || layerWorkspace().busy || pendingCam_) {
      return Result<std::string, QString>::err(QStringLiteral("Workspace is busy - wait until stopped"));
    }
    const DocumentToken token{doc_.layerProject.generation, doc_.layerProject.contentRevision};
    const auto context = layerToken(layerProject(), layerWorkspace());
    const auto project = captureProject().project;
    const auto selected = buildJobPreview(
        project, static_cast<JobPreviewScope>(scope),
        currentResultId.toStdString(), strings(checkedResultIds),
        opts.enableMergedResultExport);
    std::vector<CamSourcePaths> paths;
    paths.reserve(selected.sources.size());
    for (const auto &source : selected.sources) {
      QString message;
      if (!compileCamPaths(source.partId, &message)) {
        return Result<std::string, QString>::err(
            QString::fromStdString("/parts/" + source.partId + ": ") + message);
      }
      const auto path = camPaths(source.partId);
      if (!path) {
        return Result<std::string, QString>::err(
            QString::fromStdString("Missing validated CAM path: " + source.partId));
      }
      paths.push_back(*path);
    }
    if (token != DocumentToken{doc_.layerProject.generation, doc_.layerProject.contentRevision} ||
        context != layerToken(layerProject(), layerWorkspace())) {
      return Result<std::string, QString>::err(QStringLiteral("Context changed - retry G-code compilation"));
    }
    auto assembled = assembleCamJob(
        project, static_cast<JobPreviewScope>(scope),
        currentResultId.toStdString(), strings(checkedResultIds), paths,
        opts.enableMergedResultExport);
    if (assembled.isErr()) {
      return Result<std::string, QString>::err(
          QString::fromStdString(assembled.error().path + ": " + assembled.error().message));
    }
    const CamJob job = assembled.takeValue();
    io::validateCamJob(job);
    PostProcessorOptions effectiveOpts = opts;
    if (effectiveOpts.hBeamProcessLabels == ProcessLabelsConfig{}) {
      effectiveOpts.hBeamProcessLabels = doc_.processLabels;
    }
    if (!effectiveOpts.hBeamRootLayer2) {
      const auto &l2 = doc_.layerProject.layers[1];
      effectiveOpts.hBeamRootLayer2 = CamLayer{l2.id, l2.name, l2.intent, l2.color, l2.suggested};
    }
    auto postRes = CustomPostProcessor::generateFromCamJob(job, effectiveOpts, outAudit);
    if (postRes.isErr()) {
      return Result<std::string, QString>::err(QString::fromStdString(postRes.error()));
    }
    return Result<std::string, QString>::ok(postRes.takeValue());
  } catch (const std::exception &e) {
    return Result<std::string, QString>::err(QString::fromUtf8(e.what()));
  }
}
} // namespace ltc
