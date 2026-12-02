#include "LogWidget.h"
#include <QDateTime>
#include <QDialog>
#include <QMenu>
#include <QTextCharFormat>
#include <QVBoxLayout>

namespace ltc {

LogWidget::LogWidget(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    setStyleSheet("background:white;border:0;");
    tabs_ = new QTabWidget(this);
    tabs_->hide();
    logView_ = new QPlainTextEdit(this);
    logView_->setReadOnly(true);
    logView_->setFrameShape(QFrame::NoFrame);
    QFont font("Segoe UI");
    font.setPixelSize(10);
    logView_->setFont(font);
    logView_->setStyleSheet("background:white;color:#089500;border:0;padding:5px;");
    layout->addWidget(logView_);
    alarmView_ = new QPlainTextEdit(tabs_);
    alarmView_->setReadOnly(true);
    tabs_->addTab(alarmView_, "Alarm");
    gcodeView_ = new QPlainTextEdit(tabs_);
    gcodeView_->setReadOnly(true);
    tabs_->addTab(gcodeView_, "Legacy G-code");
    consoleView_ = new QPlainTextEdit(tabs_);
    consoleView_->setReadOnly(true);
    tabs_->addTab(consoleView_, "Console");
    auto *details = new QDialog(this);
    details->setWindowTitle("Legacy diagnostics");
    details->resize(700, 400);
    auto *dl = new QVBoxLayout(details);
    dl->addWidget(tabs_);
    tabs_->show();
    logView_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(logView_, &QWidget::customContextMenuRequested, this, [this, details](const QPoint &pos) {
        QMenu menu(this);
        menu.addAction("Clear log", this, &LogWidget::clearLog);
        menu.addAction("Legacy diagnostics…", details, &QDialog::show);
        menu.exec(logView_->mapToGlobal(pos));
    });
}

void LogWidget::appendLog(const QString &msg, LogLevel level) {
    QString prefix;
    QString color;
    switch (level) {
    case Success:
        prefix = QString::fromUtf8("✓");
        color = "#1a8c3a";
        break;
    case Info:
        prefix = QString::fromUtf8("●");
        color = "#0891b2";
        break;
    case Warning:
        prefix = QString::fromUtf8("⚠");
        color = "#c8a000";
        break;
    case Error:
        prefix = QString::fromUtf8("✗");
        color = "#cc2222";
        break;
    }

    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    QString html = QString("<span style=\"color:%1\">[%2] %3 %4</span>")
                       .arg(color)
                       .arg(timestamp)
                       .arg(prefix)
                       .arg(msg.toHtmlEscaped());

    logView_->appendHtml(html);
}

void LogWidget::appendAlarm(const QString &msg) {
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    alarmView_->appendPlainText(QString("[%1] %2").arg(timestamp).arg(msg));
    tabs_->setCurrentWidget(alarmView_);
}

void LogWidget::setGcodePreview(const QString &gcode) { gcodeView_->setPlainText(gcode); }

void LogWidget::clearLog() { logView_->clear(); }

} // namespace ltc
