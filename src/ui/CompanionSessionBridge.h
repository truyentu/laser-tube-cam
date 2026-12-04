#pragma once
// C187 Mach3WPF Companion Studio bridge (--companion-session <session.json>).
// Reads CompanionSessionContract v1, applies real machine parameters (layers, 6 m stock, >= 530 mm chuck
// dead zone) to the DocumentController without touching global QSettings, and emits lossless dual
// G4 job + G3 project exports followed by an atomic handoff_ready.json (tmp -> rename) without quitting Qt.
#include <QObject>
#include <QString>
#include <QStringList>
#include <vector>

class QWidget;
class QLabel;

namespace ltc {
class DocumentController;

struct CompanionBendZone {
    int bendIndex = 0;
    double sStartMm = 0.0;
    double sEndMm = 0.0;
    QString reason;
};

struct CompanionLayer {
    int id = 1;
    QString name;
    double feedMmMin = 0.0;
    double powerW = 0.0;
    double pierceMs = 0.0;
};

struct CompanionSession {
    int schemaVersion = 1;
    QString sessionId;
    QString mode = QStringLiteral("laser_only");
    QString handoffDir;
    double stockLengthMm = 6000.0;
    double tailDeadZoneMm = 530.0;
    double partGapMm = 5.0;
    double kerfMm = 0.2;
    double torchMountAngleCDeg = 0.0;
    std::vector<CompanionLayer> layers;
    QString openProjectLtcpPath;
    QString openStepPath;
    QString lockedEndsLtcpPath;
    bool hasParametricTube = false;
    double tubeDiameterMm = 0.0;
    double tubeWallMm = 0.0;
    double tubeLengthMm = 0.0;
    double initialBendRollDeg = 0.0;
    QString sourceYbcDigest;
    std::vector<CompanionBendZone> bendExclusionZones;

    bool isHybridEnrich() const { return mode == QStringLiteral("hybrid_enrich"); }
};

inline constexpr double kCompanionMinTailDeadZoneMm = 530.0;

bool parseCompanionSessionJson(const QByteArray &json, CompanionSession *out, QString *error = nullptr);
bool readCompanionSessionFile(const QString &path, CompanionSession *out, QString *error = nullptr);
// Writes bytes to <path>.tmp, flushes, then atomically replaces <path> (MoveFileExW REPLACE_EXISTING on Windows).
bool writeFileAtomically(const QString &path, const QByteArray &bytes, QString *error = nullptr);

class CompanionSessionBridge : public QObject {
    Q_OBJECT
public:
    CompanionSessionBridge(DocumentController *controller, CompanionSession session, QObject *parent = nullptr);

    const CompanionSession &session() const { return session_; }
    int sequence() const { return sequence_; }
    QString lastHandoffPath() const { return lastHandoffPath_; }
    QStringList targetsForMode() const;

    // Layers -> beginLayerEdit/commitLayers; seed project / STEP / parametric circle; ManualStock with
    // reservedTailMm = max(530, tailDeadZoneMm) so the viewer shows the red chuck dead zone immediately.
    bool applySession(QString *error = nullptr);
    // Exports handoff_<seq>_job.ltcp (G4) + handoff_<seq>_project.ltcp (G3) then handoff_ready.json.
    bool emitHandoff(const QString &target, QString *error = nullptr);
    // Companion-only action bar (never created in standalone mode, keeping inspire baselines untouched).
    QWidget *createActionBar(QWidget *parent);

signals:
    void handoffWritten(const QString &handoffPath, int sequence, const QString &target);

private:
    std::string resolveActivePartId() const;
    bool ensureResult(std::string *outPartId, std::string *outResultId, QString *error);
    DocumentController *ctrl_ = nullptr;
    CompanionSession session_;
    int sequence_ = 0;
    QString lastHandoffPath_;
    QLabel *status_ = nullptr;
};
} // namespace ltc
