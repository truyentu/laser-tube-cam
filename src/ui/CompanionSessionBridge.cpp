#include "CompanionSessionBridge.h"
#include "DocumentController.h"
#include <core/cam_project.h>
#include <core/part_draw_spec.h>
#include <core/result_workflow.h>
#include <io/QtAtomicFileStore.h>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ltc {
namespace {
bool fail(QString *error, const QString &message) { if (error) *error = message; return false; }
double num(const QJsonObject &o, const char *key, double fallback) {
    const auto v = o.value(QLatin1String(key));
    return v.isDouble() && std::isfinite(v.toDouble()) ? v.toDouble() : fallback;
}
QString str(const QJsonObject &o, const char *key) { return o.value(QLatin1String(key)).toString(); }
QString fmt(double v) { return QString::number(v, 'f', 3); }
}

bool parseCompanionSessionJson(const QByteArray &json, CompanionSession *out, QString *error) {
    if (!out) return fail(error, QStringLiteral("null session"));
    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject())
        return fail(error, QStringLiteral("session.json is not a JSON object: ") + pe.errorString());
    const QJsonObject root = doc.object();
    CompanionSession s;
    s.schemaVersion = root.value(QStringLiteral("schemaVersion")).toInt(0);
    if (s.schemaVersion != 1) return fail(error, QStringLiteral("Unsupported companion schemaVersion"));
    s.sessionId = str(root, "sessionId");
    s.mode = str(root, "mode");
    if (s.mode != QStringLiteral("laser_only") && s.mode != QStringLiteral("hybrid_enrich"))
        return fail(error, QStringLiteral("Unknown companion mode: ") + s.mode);
    s.handoffDir = str(root, "handoffDir");
    if (s.sessionId.isEmpty() || s.handoffDir.isEmpty()) return fail(error, QStringLiteral("sessionId/handoffDir required"));
    const QJsonObject m = root.value(QStringLiteral("machine")).toObject();
    s.stockLengthMm = std::max(500.0, num(m, "stockLengthMm", 6000.0));
    s.tailDeadZoneMm = std::max(kCompanionMinTailDeadZoneMm, num(m, "tailDeadZoneMm", kCompanionMinTailDeadZoneMm));
    s.partGapMm = std::max(0.0, num(m, "partGapMm", 5.0));
    s.kerfMm = std::max(0.0, num(m, "kerfMm", 0.2));
    s.torchMountAngleCDeg = num(m, "torchMountAngleCDeg", 0.0);
    for (const auto &v : root.value(QStringLiteral("layers")).toArray()) {
        const QJsonObject l = v.toObject();
        CompanionLayer layer;
        layer.id = l.value(QStringLiteral("id")).toInt(0);
        if (layer.id < 1 || layer.id > 8) continue;
        layer.name = str(l, "name");
        layer.feedMmMin = num(l, "feedMmMin", 0.0);
        layer.powerW = num(l, "powerW", 0.0);
        layer.pierceMs = num(l, "pierceMs", 0.0);
        s.layers.push_back(layer);
    }
    const QJsonObject seed = root.value(QStringLiteral("seed")).toObject();
    s.openProjectLtcpPath = str(seed, "openProjectLtcpPath");
    s.openStepPath = str(seed, "openStepPath");
    s.lockedEndsLtcpPath = str(seed, "lockedEndsLtcpPath");
    const QJsonObject tube = seed.value(QStringLiteral("parametricTube")).toObject();
    if (!tube.isEmpty()) {
        if (str(tube, "profileKind").compare(QStringLiteral("circle"), Qt::CaseInsensitive) != 0)
            return fail(error, QStringLiteral("parametricTube must be a circle"));
        s.hasParametricTube = true;
        s.tubeDiameterMm = num(tube, "diameterMm", 0.0);
        s.tubeWallMm = num(tube, "wallThicknessMm", 0.0);
        s.tubeLengthMm = num(tube, "lengthMm", 0.0);
        s.initialBendRollDeg = num(tube, "initialBendRollDeg", 0.0);
        s.sourceYbcDigest = str(tube, "sourceYbcDigest");
        if (s.tubeDiameterMm <= 1.0 || s.tubeLengthMm <= 1.0 || s.tubeWallMm <= 0.0 || s.tubeWallMm * 2.0 >= s.tubeDiameterMm)
            return fail(error, QStringLiteral("parametricTube dimensions are invalid"));
    }
    for (const auto &v : seed.value(QStringLiteral("bendExclusionZones")).toArray()) {
        const QJsonObject z = v.toObject();
        CompanionBendZone zone{z.value(QStringLiteral("bendIndex")).toInt(0), num(z, "sStartMm", 0.0), num(z, "sEndMm", 0.0), str(z, "reason")};
        if (zone.sEndMm > zone.sStartMm) s.bendExclusionZones.push_back(zone);
    }
    if (s.isHybridEnrich() && !s.hasParametricTube && s.openProjectLtcpPath.isEmpty())
        return fail(error, QStringLiteral("hybrid_enrich requires seed.parametricTube or a G3 project"));
    *out = std::move(s);
    return true;
}

bool readCompanionSessionFile(const QString &path, CompanionSession *out, QString *error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return fail(error, QStringLiteral("Cannot read session file: ") + path);
    return parseCompanionSessionJson(f.readAll(), out, error);
}

bool writeFileAtomically(const QString &path, const QByteArray &bytes, QString *error) {
    const QString tmp = path + QStringLiteral(".tmp");
    {
        QFile f(tmp);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return fail(error, QStringLiteral("Cannot write ") + tmp);
        if (f.write(bytes) != bytes.size() || !f.flush()) return fail(error, QStringLiteral("Short write ") + tmp);
        f.close();
    }
#ifdef _WIN32
    if (!MoveFileExW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(tmp).utf16()),
                     reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return fail(error, QStringLiteral("Atomic rename failed for ") + path);
#else
    if (std::rename(tmp.toLocal8Bit().constData(), path.toLocal8Bit().constData()) != 0)
        return fail(error, QStringLiteral("Atomic rename failed for ") + path);
#endif
    return true;
}

CompanionSessionBridge::CompanionSessionBridge(DocumentController *controller, CompanionSession session, QObject *parent)
    : QObject(parent), ctrl_(controller), session_(std::move(session)) {}

QStringList CompanionSessionBridge::targetsForMode() const {
    return session_.isHybridEnrich() ? QStringList{QStringLiteral("enrich_part_studio")}
                                     : QStringList{QStringLiteral("simulate_3d"), QStringLiteral("add_to_queue_6m")};
}

bool CompanionSessionBridge::applySession(QString *error) {
    if (!ctrl_) return fail(error, QStringLiteral("No DocumentController"));
    const double tail = std::max(kCompanionMinTailDeadZoneMm, session_.tailDeadZoneMm);
    ctrl_->seedNestSessionSettings(session_.stockLengthMm, session_.partGapMm, tail);
    QString err;
    if (!session_.openProjectLtcpPath.isEmpty() && QFileInfo::exists(session_.openProjectLtcpPath)) {
        io::QtAtomicFileStore store;
        if (!ctrl_->openProject(session_.openProjectLtcpPath, store, &err)) return fail(error, err);
    } else if (!session_.openStepPath.isEmpty() && QFileInfo::exists(session_.openStepPath)) {
        ImportOptions opts;
        opts.extensionDirection = ImportOptions::ExtensionDirection::Z;
        opts.preserveRoll = true;
        ctrl_->importStep(session_.openStepPath, opts);
    } else if (session_.hasParametricTube) {
        PartDrawSpec spec;
        spec.authoredInSmartDraw = true;
        spec.profile.type = ProfileType::Round;
        spec.profile.outerRadius = session_.tubeDiameterMm * 0.5;
        spec.profile.width = session_.tubeDiameterMm;
        spec.profile.height = session_.tubeDiameterMm;
        spec.profile.wallThickness = session_.tubeWallMm;
        spec.profile.length = session_.tubeLengthMm;
        if (!ctrl_->createSmartDrawnPart(spec, &err)) return fail(error, err);
    }
    // Apply Mach3WPF's real machine layers AFTER openProject so stale project layers never override them.
    try {
        if (!session_.layers.empty()) {
            LayersDraft draft = ctrl_->beginLayerEdit();
            for (const auto &l : session_.layers) {
                auto &row = draft.layers[static_cast<std::size_t>(l.id - 1)];
                if (!l.name.isEmpty()) row.name = l.name.toStdString();
                if (l.feedMmMin > 0.0) row.feed = fmt(l.feedMmMin).toStdString();
                if (l.powerW > 0.0) row.power = fmt(l.powerW).toStdString();
                if (row.intent == LayerIntent::Engrave) row.pierce.clear();
                else if (l.pierceMs >= 0.0) row.pierce = fmt(l.pierceMs).toStdString();
            }
            ctrl_->commitLayers(draft);
        }
    } catch (const std::exception &e) {
        return fail(error, QStringLiteral("Layer apply failed: ") + QString::fromUtf8(e.what()));
    }
    ctrl_->seedNestSessionSettings(session_.stockLengthMm, session_.partGapMm, tail);
    if (session_.hasParametricTube || !ctrl_->extensionFields().contains("mach3wpfDatumSync")) {
        QJsonObject datum{{QStringLiteral("schemaVersion"), QStringLiteral("1.0")}, {QStringLiteral("axisHint"), QStringLiteral("Z")},
                          {QStringLiteral("preserveRoll"), true}, {QStringLiteral("initialBendRollDeg"), session_.initialBendRollDeg},
                          {QStringLiteral("sourceYbcDigest"), session_.sourceYbcDigest}};
        ctrl_->setExtensionField("mach3wpfDatumSync", QJsonDocument(datum).toJson(QJsonDocument::Compact).toStdString());
    }
    QJsonObject meta{{QStringLiteral("sessionId"), session_.sessionId}, {QStringLiteral("mode"), session_.mode}};
    ctrl_->setExtensionField("companionMeta", QJsonDocument(meta).toJson(QJsonDocument::Compact).toStdString());
    if (ctrl_->layerProject().parts.empty()) return true;
    std::string pid, rid;
    return ensureResult(&pid, &rid, error);
}

std::string CompanionSessionBridge::resolveActivePartId() const {
    const auto &lp = ctrl_->layerProject();
    if (lp.parts.empty()) return {};
    const auto ws = ctrl_->layerWorkspace();
    if (!ws.resultContext && !ws.partId.empty()) {
        for (const auto &p : lp.parts) if (p.id == ws.partId) return p.id;
    }
    if (ws.resultContext && !ws.resultId.empty()) {
        for (const auto &r : lp.results) {
            if (r.id == ws.resultId && !r.placementItems.empty()) return r.placementItems.front().partId;
        }
    }
    return lp.parts.back().id;
}

bool CompanionSessionBridge::ensureResult(std::string *outPartId, std::string *outResultId, QString *error) {
    const std::string partId = resolveActivePartId();
    if (partId.empty()) return fail(error, QStringLiteral("Draw or open a tube part first"));
    if (outPartId) *outPartId = partId;
    const auto &results = ctrl_->layerProject().results;
    for (auto it = results.rbegin(); it != results.rend(); ++it) {
        if (!it->stale.empty()) continue;
        bool hasPart = false;
        for (const auto &pl : it->placementItems) {
            if (pl.partId == partId) { hasPart = true; break; }
        }
        if (hasPart && ctrl_->canUseResult(it->id, ResultAction::Export)) {
            if (outResultId) *outResultId = it->id;
            return true;
        }
    }
    QString err;
    const double tail = std::max(kCompanionMinTailDeadZoneMm, session_.tailDeadZoneMm);
    bool hasStaleForPart = false;
    for (const auto &r : results) {
        if (r.stale.empty()) continue;
        for (const auto &pl : r.placementItems) {
            if (pl.partId == partId) { hasStaleForPart = true; break; }
        }
        if (hasStaleForPart) break;
    }
    if (hasStaleForPart) {
        if (!ctrl_->autoNest(NestScope::Checked, {partId}, session_.stockLengthMm, session_.partGapMm, tail, &err))
            return fail(error, err);
        for (auto it = ctrl_->layerProject().results.rbegin(); it != ctrl_->layerProject().results.rend(); ++it) {
            if (!it->stale.empty()) continue;
            for (const auto &pl : it->placementItems) {
                if (pl.partId == partId) {
                    if (outResultId) *outResultId = it->id;
                    return true;
                }
            }
        }
        return fail(error, QStringLiteral("Re-nesting updated part produced no current result"));
    }
    if (!ctrl_->createManualStock(partId, session_.stockLengthMm, session_.partGapMm, tail, &err, 1)) return fail(error, err);
    if (ctrl_->layerProject().results.empty()) return fail(error, QStringLiteral("ManualStock creation produced no result"));
    const std::string newResultId = ctrl_->layerProject().results.back().id;
    if (!ctrl_->placeManualResult(newResultId, partId, &err)) return fail(error, err);
    if (outResultId) *outResultId = newResultId;
    return true;
}

bool CompanionSessionBridge::emitHandoff(const QString &target, QString *error) {
    if (!targetsForMode().contains(target)) return fail(error, QStringLiteral("Target not allowed in this mode: ") + target);
    std::string partId, rid;
    if (!ensureResult(&partId, &rid, error)) return false;
    QDir dir(session_.handoffDir);
    if (!dir.exists() && !QDir().mkpath(session_.handoffDir)) return fail(error, QStringLiteral("Cannot create handoff dir"));
    const int seq = sequence_ + 1;
    const QString tag = QStringLiteral("%1").arg(seq, 3, 10, QLatin1Char('0'));
    const QString jobPath = dir.filePath(QStringLiteral("handoff_") + tag + QStringLiteral("_job.ltcp"));
    const QString projectPath = dir.filePath(QStringLiteral("handoff_") + tag + QStringLiteral("_project.ltcp"));
    QString err;
    const QString resultId = QString::fromStdString(rid);
    auto prepared = ctrl_->prepareJobExport(ResultScope::Current, resultId, {}, &err);
    if (!prepared) return fail(error, QStringLiteral("G4 job export failed: ") + err);
    io::QtAtomicFileStore store;
    if (!ctrl_->writeJobExport(prepared, jobPath, store, &err)) return fail(error, QStringLiteral("G4 write failed: ") + err);
    if (!ctrl_->saveProject(projectPath, store, &err)) return fail(error, QStringLiteral("G3 save failed: ") + err);

    const auto project = ctrl_->captureProject().project;
    double od = session_.tubeDiameterMm, wall = session_.tubeWallMm, len = ctrl_->effectivePartLengthMm(partId);
    QString kind = QStringLiteral("circle");
    QString displayName = QString::fromStdString(partId);
    for (const auto &lp : ctrl_->doc().library) {
        if (lp.id == partId && !lp.name.empty()) { displayName = QString::fromStdString(lp.name); break; }
    }
    for (const auto &p : project.parts) {
        if (p.id != partId) continue;
        kind = p.profile.kind == CamProfileKind::Circle ? QStringLiteral("circle") : QStringLiteral("non-circle");
        od = p.profile.diameterMm; wall = p.profile.wallMm;
    }
    QJsonObject h{{QStringLiteral("schemaVersion"), 1}, {QStringLiteral("sessionId"), session_.sessionId},
                  {QStringLiteral("sequence"), seq}, {QStringLiteral("target"), target}, {QStringLiteral("mode"), session_.mode},
                  {QStringLiteral("jobLtcpPath"), QDir::toNativeSeparators(jobPath)},
                  {QStringLiteral("projectLtcpPath"), QDir::toNativeSeparators(projectPath)},
                  {QStringLiteral("partName"), displayName}, {QStringLiteral("profileKind"), kind},
                  {QStringLiteral("diameterMm"), od}, {QStringLiteral("wallThicknessMm"), wall}, {QStringLiteral("lengthMm"), len},
                  {QStringLiteral("sourceYbcDigest"), session_.sourceYbcDigest},
                  {QStringLiteral("exportedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}};
    const QString handoff = dir.filePath(QStringLiteral("handoff_ready.json"));
    if (!writeFileAtomically(handoff, QJsonDocument(h).toJson(QJsonDocument::Indented), error)) return false;
    sequence_ = seq;
    lastHandoffPath_ = handoff;
    emit handoffWritten(handoff, seq, target);
    return true;
}

QWidget *CompanionSessionBridge::createActionBar(QWidget *parent) {
    auto *bar = new QWidget(parent);
    bar->setObjectName(QStringLiteral("companionActionBar"));
    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(6, 2, 6, 2);
    auto *title = new QLabel(QStringLiteral("Mach3WPF Companion · %1 · Stock %2 mm · Dead zone %3 mm")
                                 .arg(session_.mode).arg(session_.stockLengthMm, 0, 'f', 0).arg(session_.tailDeadZoneMm, 0, 'f', 0), bar);
    row->addWidget(title);
    const auto add = [this, bar, row](const QString &text, const QString &target) {
        auto *btn = new QPushButton(text, bar);
        btn->setObjectName(QStringLiteral("companion_") + target);
        connect(btn, &QPushButton::clicked, this, [this, target] {
            QString err;
            const bool ok = emitHandoff(target, &err);
            if (status_) status_->setText(ok ? QStringLiteral("✓ Đã gửi #%1 → Mach3WPF").arg(sequence_) : QStringLiteral("⛔ ") + err);
        });
        row->addWidget(btn);
    };
    if (session_.isHybridEnrich()) {
        add(QStringLiteral("✓ Cập nhật lỗ về LẬP TRÌNH"), QStringLiteral("enrich_part_studio"));
        QStringList zones;
        for (const auto &z : session_.bendExclusionZones)
            zones << QStringLiteral("#%1 [%2..%3]").arg(z.bendIndex).arg(z.sStartMm, 0, 'f', 1).arg(z.sEndMm, 0, 'f', 1);
        auto *zl = new QLabel(QStringLiteral("⛔ Vùng cấm uốn: ") + zones.join(QStringLiteral("  ")), bar);
        zl->setObjectName(QStringLiteral("companionBendZones"));
        zl->setStyleSheet(QStringLiteral("color:#dc2626;font-weight:600;"));
        row->addWidget(zl);
    } else {
        add(QStringLiteral("⚡ Gửi → Mô Phỏng 3D"), QStringLiteral("simulate_3d"));
        add(QStringLiteral("📦 + Hàng Đợi 6m"), QStringLiteral("add_to_queue_6m"));
    }
    status_ = new QLabel(bar);
    row->addWidget(status_, 1);
    return bar;
}
} // namespace ltc
