#pragma once

#include <QWidget>
#include <QLabel>
#include <QTimer>

namespace ltc {

class AlarmBar : public QWidget {
    Q_OBJECT

public:
    explicit AlarmBar(QWidget* parent = nullptr);

public slots:
    void showAlarm(const QString& message);
    void clearAlarm();

private:
    QLabel* label_ = nullptr;
    QTimer* blinkTimer_ = nullptr;
    bool visible_ = true;
};

} // namespace ltc
