#include "MainWindow.h"
#include "IndustrialHmiTheme.h"
#include "TubeViewerWidget.h"
#include "DocumentController.h"
#include "LayoutDiagnostics.h"
#include "PersistenceDiagnostics.h"
#include "Wave1ADiagnostics.h"
#include "Wave1BDiagnostics.h"
#include "Wave2ADiagnostics.h"
#include "Wave2BDiagnostics.h"
#include "Wave3ADiagnostics.h"
#include "JobDiagnostics.h"
#include "CraftViewportDiagnostics.h"
#include "ViewDiagnostics.h"
#include "ManualMergeDiagnostics.h"
#include "CompanionSessionBridge.h"
#include "TubeViewerWidget.h"
#include <io/LtcpAuthoring.h>
#include <io/QtAtomicFileStore.h>
#include <QApplication>
#include <QFile>
#include <QSettings>
#include <QStringList>
#include <QTimer>
#include <QToolBar>
#include <postprocessor/PostProcessorRegistry.h>
#include <postprocessor/custom/CustomPostProcessor.h>

int main(int argc, char* argv[]) {
    ltc::configureSafeViewportSurfaceFormat();
    QApplication app(argc, argv);
    app.setApplicationName("Laser Tube CAM");
    app.setApplicationVersion("1.0.0");
    app.setWindowIcon(ltc::makeLaserTubeAppIcon());
    app.setStyleSheet(app.styleSheet() + ltc::globalIndustrialScrollbarAndTooltipQss());
    ltc::installShopFloorSelectOnFocus(&app);
    ltc::installManualMergeCrashTrace();

    // Register post-processors
    ltc::PostProcessorRegistry::instance().registerPost("custom",
        []{ return std::make_unique<ltc::CustomPostProcessor>(); });

    ltc::MainWindow window;
    // C187: --companion-session <session.json> (Mach3WPF Companion Studio). Parsed before any QSettings use so the
    // user's global workspace preferences are neither read into nor written from a companion session.
    QString companionSessionPath;
    {
        const QStringList early = app.arguments();
        const int idx = early.indexOf(QStringLiteral("--companion-session"));
        if (idx > 0 && idx + 1 < early.size()) companionSessionPath = early[idx + 1];
    }
    if (companionSessionPath.isEmpty() &&
        qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty() &&
        qEnvironmentVariable("LTC_DISABLE_WORKSPACE_SETTINGS").isEmpty()) {
        if (auto *ctrl = window.findChild<ltc::DocumentController *>()) {
            QSettings wsSettings(QStringLiteral("laser_asking"), QStringLiteral("workspace_r63"));
            const QByteArray savedBytes = wsSettings.value(QStringLiteral("preferencesJson")).toByteArray();
            if (!savedBytes.isEmpty()) {
                ltc::SystemConfig savedSys;
                ltc::ReportQuotationConfig savedQuote;
                std::vector<ltc::ReportUserTemplate> savedTemplates;
                std::string parseErr;
                if (ltc::io::readWorkspacePreferencesJson(
                        std::string(savedBytes.constData(), static_cast<std::size_t>(savedBytes.size())),
                        &savedSys, &savedQuote, &savedTemplates, &parseErr)) {
                    ctrl->setSystemConfig(savedSys);
                    ctrl->setReportUserTemplates(savedTemplates);
                    ltc::ReportQuotationConfig currencyMeta;
                    currencyMeta.priceUnit = savedQuote.priceUnit;
                    currencyMeta.customCurrencies = savedQuote.customCurrencies;
                    ctrl->setReportQuotation(currencyMeta);
                }
            }
            const auto persistPrefs = [ctrl]() {
                QSettings s(QStringLiteral("laser_asking"), QStringLiteral("workspace_r63"));
                const std::string jsonStr = ltc::io::writeWorkspacePreferencesJson(
                    ctrl->systemConfig(), ctrl->reportQuotation(), ctrl->reportUserTemplates());
                s.setValue(QStringLiteral("preferencesJson"),
                           QByteArray(jsonStr.data(), static_cast<int>(jsonStr.size())));
                s.sync();
            };
            QObject::connect(ctrl, &ltc::DocumentController::systemConfigChanged, &window, persistPrefs);
            QObject::connect(ctrl, &ltc::DocumentController::reportTemplatesChanged, &window, persistPrefs);
            QObject::connect(ctrl, &ltc::DocumentController::reportQuotationChanged, &window, persistPrefs);
        }
    }
    if (!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()) {
        // App-owned diagnostic capture measures client pixels, excluding native frame.
        window.setWindowFlag(Qt::FramelessWindowHint);
        window.resize(1366, 768);
        window.show();
    } else {
        window.showMaximized();
    }
    if (!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()) {
        QTimer::singleShot(300,&window,[&window]{
            const bool jobPrepared = ltc::prepareWave3ADiagnostic(window) || ltc::prepareWave2BDiagnostic(window) || ltc::prepareWave2ADiagnostic(window) || ltc::prepareWave1BDiagnostic(window) || ltc::prepareWave1ADiagnostic(window) || ltc::prepareManualMergeDiagnostic(window) || ltc::prepareViewDiagnostic(window) || ltc::prepareCraftViewportDiagnostic(window) || ltc::prepareJobDiagnostic(window);
            const bool persistencePrepared = jobPrepared || ltc::preparePersistenceDiagnostic(window);
            if (!persistencePrepared)
                window.prepareReviewCapture(qEnvironmentVariable("LTC_UI_REVIEW_STATE","empty"));
            // Start settling after real OCCT fixture construction has returned.
            // A wall-clock timer started before that work can fire ahead of
            // queued Qt layouts/scrollbar updates on a slow startup.
            ltc::scheduleLayoutReport(window);
        });
    } else {
        if(!qEnvironmentVariable("LTC_UI_MM_DESKTOP_DIR").isEmpty()||!qEnvironmentVariable("LTC_UI_VIEW_DESKTOP_DIR").isEmpty()||!qEnvironmentVariable("LTC_UI_JOB_DESKTOP_DIR").isEmpty()||!qEnvironmentVariable("LTC_UI_CV_DESKTOP_DIR").isEmpty())
            QTimer::singleShot(300,&window,[&window]{if(!ltc::prepareManualMergeDiagnostic(window)&&!ltc::prepareViewDiagnostic(window)&&!ltc::prepareCraftViewportDiagnostic(window))ltc::prepareJobDiagnostic(window);});
        ltc::scheduleLayoutReport(window);
    }

    // Optional on-demand CLI hooks for external CAD/CAM host integration (Mach3WPF C183).
    // Never activates when invoked without flags.
    QString cliOpenStep;
    QString cliOpenLtcp;
    QString cliAxis;
    QString cliExportLtcpOnSave;
    bool cliPreserveRoll = false;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString &arg = args[i];
        if (arg == QStringLiteral("--open-step") && i + 1 < args.size()) cliOpenStep = args[++i];
        else if (arg == QStringLiteral("--open-ltcp") && i + 1 < args.size()) cliOpenLtcp = args[++i];
        else if (arg == QStringLiteral("--axis") && i + 1 < args.size()) cliAxis = args[++i];
        else if (arg == QStringLiteral("--export-ltcp-on-save") && i + 1 < args.size()) cliExportLtcpOnSave = args[++i];
        else if (arg == QStringLiteral("--preserve-roll")) cliPreserveRoll = true;
    }

    if (!companionSessionPath.isEmpty()) {
        QTimer::singleShot(200, &window, [&window, companionSessionPath]() {
            auto *ctrl = window.findChild<ltc::DocumentController *>();
            ltc::CompanionSession session;
            QString err;
            if (!ctrl || !ltc::readCompanionSessionFile(companionSessionPath, &session, &err)) {
                window.setWindowTitle(QStringLiteral("Laser Tube CAM - Companion session error: ") + err);
                return;
            }
            auto *bridge = new ltc::CompanionSessionBridge(ctrl, session, &window);
            if (!bridge->applySession(&err)) window.setWindowTitle(QStringLiteral("Laser Tube CAM - Companion: ") + err);
            else window.setWindowTitle(QStringLiteral("Laser Tube CAM - Mach3WPF Companion (") + session.mode + QStringLiteral(")"));
            if (auto *viewer = window.findChild<ltc::TubeViewerWidget *>()) {
                if (!session.bendExclusionZones.empty() && session.tubeDiameterMm > 1.0) {
                    std::vector<std::pair<double, double>> zones;
                    zones.reserve(session.bendExclusionZones.size());
                    for (const auto &z : session.bendExclusionZones) zones.emplace_back(z.sStartMm, z.sEndMm);
                    viewer->setBendExclusionZones(zones, session.tubeDiameterMm * 0.5);
                }
            }
            if (!session.isHybridEnrich() && !ctrl->layerProject().results.empty()) {
                ctrl->setLayerResultContext(ctrl->layerProject().results.back().id);
            }
            QToolBar *tb = window.addToolBar(QStringLiteral("Mach3WPF Companion"));
            tb->setObjectName(QStringLiteral("companionToolBar"));
            tb->setMovable(false);
            tb->addWidget(bridge->createActionBar(tb));
        });
    }

    if (!cliOpenStep.isEmpty() || !cliOpenLtcp.isEmpty()) {
        QTimer::singleShot(150, &window, [&window, cliOpenStep, cliOpenLtcp, cliAxis, cliPreserveRoll]() {
            auto *ctrl = window.findChild<ltc::DocumentController *>();
            if (!ctrl) return;
            bool openedProject = false;
            if (!cliOpenLtcp.isEmpty()) {
                ltc::io::QtAtomicFileStore store;
                QString openErr;
                openedProject = ctrl->openProject(cliOpenLtcp, store, &openErr);
            }
            if (!openedProject && !cliOpenStep.isEmpty()) {
                ltc::ImportOptions opts;
                if (cliAxis.compare(QStringLiteral("X"), Qt::CaseInsensitive) == 0)
                    opts.extensionDirection = ltc::ImportOptions::ExtensionDirection::X;
                else if (cliAxis.compare(QStringLiteral("Y"), Qt::CaseInsensitive) == 0)
                    opts.extensionDirection = ltc::ImportOptions::ExtensionDirection::Y;
                else if (cliAxis.compare(QStringLiteral("Z"), Qt::CaseInsensitive) == 0)
                    opts.extensionDirection = ltc::ImportOptions::ExtensionDirection::Z;
                opts.preserveRoll = cliPreserveRoll;
                ctrl->importStep(cliOpenStep, opts);
            }
        });
    }

    if (!cliExportLtcpOnSave.isEmpty()) {
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, [&window, cliExportLtcpOnSave]() {
            auto *ctrl = window.findChild<ltc::DocumentController *>();
            if (!ctrl || ctrl->layerProject().parts.empty()) return;
            QString err;
            if (ctrl->layerProject().results.empty()) {
                const auto &firstPart = ctrl->layerProject().parts.front();
                const double lenMm = ctrl->effectivePartLengthMm(firstPart.id);
                if (ctrl->createManualStock(firstPart.id, std::max(6000.0, lenMm + 100.0), 5.0, 0.0, &err, 1)) {
                    if (!ctrl->layerProject().results.empty()) {
                        ctrl->placeManualResult(ctrl->layerProject().results.front().id, firstPart.id, &err);
                    }
                }
            }
            if (!ctrl->layerProject().results.empty()) {
                const QString curRes = QString::fromStdString(ctrl->layerProject().results.front().id);
                auto prepared = ctrl->prepareJobExport(ltc::ResultScope::All, curRes, {}, &err);
                if (prepared) {
                    ltc::io::QtAtomicFileStore store;
                    ctrl->writeJobExport(prepared, cliExportLtcpOnSave, store, &err);
                }
            }
        });
    }

    const auto exitCode = app.exec();
    if (!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()) {
        QFile file(qEnvironmentVariable("LTC_UI_CAPTURE_DIR") + "/layout.json.lifecycle.log");
        if (file.open(QIODevice::WriteOnly | QIODevice::Append))
            file.write("app.exec: returned\n");
    }
    return exitCode;
}
