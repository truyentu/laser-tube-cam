#include "RibbonToolbar.h"
#include "RibbonGroup.h"
#include <QResizeEvent>
#include <QScrollArea>

namespace ltc {
void RibbonToolbar::addAdaptiveGroup(const QString& label, QWidget* expanded,
                                     const QList<QAction*>& actions) {
    auto* group = new RibbonGroup(label, expanded, actions, this);
    adaptiveGroups_.append(group);
    mainLayout_->addWidget(group);
}

void RibbonToolbar::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateRibbonLayout();
}

void RibbonToolbar::updateRibbonLayout() {
    if (!ribbonContent_ || updatingLayout_) return;
    updatingLayout_ = true;
    for (auto* group : adaptiveGroups_) group->setCollapsed(false);
    mainLayout_->invalidate();
    int requiredWidth = mainLayout_->minimumSize().width();
    // Collapse the long correction/process groups first; retain direct CAM actions.
    for (auto* group : adaptiveGroups_) {
        if (requiredWidth <= width()) break;
        group->setCollapsed(true);
        mainLayout_->invalidate();
        requiredWidth = mainLayout_->minimumSize().width();
    }
    ribbonContent_->setMinimumWidth(requiredWidth);
    ribbonContent_->resize(qMax(requiredWidth, ribbonScroll_->viewport()->width()),
                           ribbonContent_->height());
    updatingLayout_ = false;
}
} // namespace ltc
