#pragma once

#include <QList>
#include <QWidget>

class QAction;
class QStackedLayout;

namespace ltc {
class RibbonGroup : public QWidget {
public:
    RibbonGroup(const QString& label, QWidget* expanded,
                const QList<QAction*>& actions, QWidget* parent = nullptr);
    void setCollapsed(bool collapsed);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    QStackedLayout* pages_ = nullptr;
};
} // namespace ltc
