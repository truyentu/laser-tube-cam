#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QPlainTextEdit>

namespace ltc {

class LogWidget : public QWidget {
    Q_OBJECT

public:
    explicit LogWidget(QWidget* parent = nullptr);

    enum LogLevel { Info, Success, Warning, Error };

    void appendLog(const QString& msg, LogLevel level = Info);
    void appendAlarm(const QString& msg);
    void setGcodePreview(const QString& gcode);
    void clearLog();

private:
    QTabWidget* tabs_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;
    QPlainTextEdit* alarmView_ = nullptr;
    QPlainTextEdit* gcodeView_ = nullptr;
    QPlainTextEdit* consoleView_ = nullptr;
};

} // namespace ltc
