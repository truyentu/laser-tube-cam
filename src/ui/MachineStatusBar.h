#pragma once

#include <QWidget>
#include <QLabel>
#include "MachineStatus.h"

namespace ltc {

class MachineStatusBar : public QWidget {
    Q_OBJECT

public:
    explicit MachineStatusBar(QWidget* parent = nullptr);

public slots:
    void updateStatus(const MachineStatus& status);

private:
    QWidget* createGroup(const QString& title, QStringList labels, QList<QLabel*>& out);

    // Position group (4 rows)
    QLabel* posX_ = nullptr;
    QLabel* posY_ = nullptr;
    QLabel* posZ_ = nullptr;
    QLabel* posB_ = nullptr;

    // Speed group (4 rows)
    QLabel* speedTrace_ = nullptr;
    QLabel* speedX_ = nullptr;
    QLabel* speedY_ = nullptr;
    QLabel* speedB_ = nullptr;

    // Laser group (4 rows)
    QLabel* laserPower_ = nullptr;
    QLabel* laserRatio_ = nullptr;
    QLabel* laserFreq_ = nullptr;
    QLabel* laserFocus_ = nullptr;

    // Schedule group (4 rows)
    QLabel* schedProgress_ = nullptr;
    QLabel* schedTotal_ = nullptr;
    QLabel* schedDone_ = nullptr;
    QLabel* schedWork_ = nullptr;

    // Common group
    QLabel* commonAxis_ = nullptr;
};

} // namespace ltc
