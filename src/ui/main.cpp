#include "MainWindow.h"
#include <QApplication>
#include <postprocessor/PostProcessorRegistry.h>
#include <postprocessor/custom/CustomPostProcessor.h>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Laser Tube CAM");
    app.setApplicationVersion("0.1.0");

    // Register post-processors
    ltc::PostProcessorRegistry::instance().registerPost("custom",
        []{ return std::make_unique<ltc::CustomPostProcessor>(); });

    ltc::MainWindow window;
    window.show();

    return app.exec();
}
