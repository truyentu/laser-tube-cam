#include "RibbonGroup.h"
#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QStackedLayout>
#include <QToolButton>
#include <QVBoxLayout>

namespace ltc {
RibbonGroup::RibbonGroup(const QString& label, QWidget* expanded,
                         const QList<QAction*>& actions, QWidget* parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    pages_ = new QStackedLayout(this);
    pages_->setContentsMargins(0, 0, 0, 0);
    pages_->addWidget(expanded);

    auto* compact = new QWidget(this);
    auto* layout = new QVBoxLayout(compact);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);
    auto* button = new QToolButton(compact);
    button->setText(label);
    button->setToolTip(label);
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setIconSize(QSize(28, 28));
    if (!actions.isEmpty()) button->setIcon(actions.first()->icon());
    button->setFixedSize(96, 66);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setStyleSheet(
        "QToolButton { border: 1px solid transparent; border-radius: 3px; font-size: 10px; }"
        "QToolButton:hover { background: #dbeafe; border-color: #93c5fd; }");
    auto* menu = new QMenu(button);
    menu->addActions(actions);
    button->setMenu(menu);
    layout->addWidget(button);
    auto* caption = new QLabel(label, compact);
    caption->setAlignment(Qt::AlignCenter);
    caption->setStyleSheet("font-size: 10px; color: #666; border-top: 1px solid #ddd; padding-top: 2px;");
    layout->addWidget(caption);
    pages_->addWidget(compact);
}

void RibbonGroup::setCollapsed(bool collapsed) {
    const int index = collapsed ? 1 : 0;
    if (pages_->currentIndex() == index) return;
    pages_->setCurrentIndex(index);
    updateGeometry();
}

QSize RibbonGroup::sizeHint() const {
    const auto* page = pages_->currentWidget();
    return page->sizeHint().expandedTo(page->minimumSizeHint());
}

QSize RibbonGroup::minimumSizeHint() const {
    return sizeHint();
}
} // namespace ltc
