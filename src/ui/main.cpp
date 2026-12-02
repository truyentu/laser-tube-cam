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
#include <io/LtcpAuthoring.h>
#include <QApplication>
#include <QFile>
#include <QSettings>
#include <QTimer>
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
    if (qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty() &&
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

    const auto exitCode = app.exec();
    if (!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()) {
        QFile file(qEnvironmentVariable("LTC_UI_CAPTURE_DIR") + "/layout.json.lifecycle.log");
        if (file.open(QIODevice::WriteOnly | QIODevice::Append))
            file.write("app.exec: returned\n");
    }
    return exitCode;
}
