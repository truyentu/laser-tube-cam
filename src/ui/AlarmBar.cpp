#include "AlarmBar.h"
#include <QHBoxLayout>
#include <QFont>

namespace ltc {

AlarmBar::AlarmBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(28);
    setStyleSheet("background-color: #FFC107;");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 2, 8, 2);

    label_ = new QLabel();
    label_->setAlignment(Qt::AlignCenter);
    label_->setFont(QFont("", 10, QFont::Bold));
    label_->setStyleSheet("color: #000; background: transparent;");
    layout->addWidget(label_);

    blinkTimer_ = new QTimer(this);
    connect(blinkTimer_, &QTimer::timeout, this, [this]() {
        visible_ = !visible_;
        label_->setVisible(visible_);
    });

    hide();  // hidden by default
}

void AlarmBar::showAlarm(const QString& message) {
    label_->setText(message);
    label_->setVisible(true);
    visible_ = true;
    show();
    blinkTimer_->start(500);  // blink every 500ms
}

void AlarmBar::clearAlarm() {
    blinkTimer_->stop();
    label_->setVisible(true);
    hide();
}

} // namespace ltc
