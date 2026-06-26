#include "LogWidget.h"
#include <QVBoxLayout>
#include <QTextCharFormat>
#include <QDateTime>

namespace ltc {

LogWidget::LogWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    tabs_ = new QTabWidget();

    logView_ = new QPlainTextEdit();
    logView_->setReadOnly(true);
    logView_->setFont(QFont("Consolas", 9));
    tabs_->addTab(logView_, "Log");

    alarmView_ = new QPlainTextEdit();
    alarmView_->setReadOnly(true);
    alarmView_->setFont(QFont("Consolas", 9));
    tabs_->addTab(alarmView_, "Alarm");

    gcodeView_ = new QPlainTextEdit();
    gcodeView_->setReadOnly(true);
    gcodeView_->setFont(QFont("Consolas", 9));
    tabs_->addTab(gcodeView_, "G-code");

    consoleView_ = new QPlainTextEdit();
    consoleView_->setReadOnly(true);
    consoleView_->setFont(QFont("Consolas", 9));
    tabs_->addTab(consoleView_, "Console");

    layout->addWidget(tabs_);
}

void LogWidget::appendLog(const QString& msg, LogLevel level) {
    QString prefix;
    QString color;
    switch (level) {
        case Success: prefix = QString::fromUtf8("✓"); color = "#1a8c3a"; break;
        case Info:    prefix = QString::fromUtf8("●"); color = "#0891b2"; break;
        case Warning: prefix = QString::fromUtf8("⚠"); color = "#c8a000"; break;
        case Error:   prefix = QString::fromUtf8("✗"); color = "#cc2222"; break;
    }

    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    QString html = QString("<span style=\"color:%1\">[%2] %3 %4</span>")
        .arg(color).arg(timestamp).arg(prefix).arg(msg.toHtmlEscaped());

    logView_->appendHtml(html);
}

void LogWidget::appendAlarm(const QString& msg) {
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    alarmView_->appendPlainText(QString("[%1] %2").arg(timestamp).arg(msg));
    tabs_->setCurrentWidget(alarmView_);
}

void LogWidget::setGcodePreview(const QString& gcode) {
    gcodeView_->setPlainText(gcode);
}

void LogWidget::clearLog() {
    logView_->clear();
}

} // namespace ltc
