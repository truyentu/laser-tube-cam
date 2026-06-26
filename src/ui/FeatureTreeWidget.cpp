#include "FeatureTreeWidget.h"

namespace ltc {

FeatureTreeWidget::FeatureTreeWidget(QWidget* parent)
    : QTreeWidget(parent)
{
    setHeaderHidden(true);
    setColumnCount(1);
    setIndentation(12);
    setRootIsDecorated(true);

    connect(this, &QTreeWidget::itemClicked,
            this, &FeatureTreeWidget::onItemClicked);
    connect(this, &QTreeWidget::itemDoubleClicked,
            this, &FeatureTreeWidget::onItemDoubleClicked);
    connect(this, &QTreeWidget::itemChanged,
            this, &FeatureTreeWidget::onItemChanged);
}

void FeatureTreeWidget::setFeatures(const FeatureList& features) {
    buildTree(features);
}

void FeatureTreeWidget::selectFeature(int featureId) {
    for (int g = 0; g < topLevelItemCount(); g++) {
        auto* group = topLevelItem(g);
        for (int i = 0; i < group->childCount(); i++) {
            auto* item = group->child(i);
            if (item->data(0, Qt::UserRole).toInt() == featureId) {
                setCurrentItem(item);
                scrollToItem(item);
                return;
            }
        }
    }
}

void FeatureTreeWidget::setGroupMode(GroupMode mode) {
    groupMode_ = mode;
}

void FeatureTreeWidget::buildTree(const FeatureList& features) {
    buildingTree_ = true;
    clear();

    // Group features by type
    std::map<FeatureType, std::vector<const CutFeature*>> groups;
    for (const auto& f : features.features) {
        groups[f.type].push_back(&f);
    }

    int seq = 1;
    for (auto& [type, feats] : groups) {
        auto* groupItem = new QTreeWidgetItem(this);
        groupItem->setText(0, QString("%1 %2 (%3)")
            .arg(QString::fromUtf8("▼"))
            .arg(featureTypeName(type))
            .arg(feats.size()));
        groupItem->setExpanded(true);
        groupItem->setFlags(groupItem->flags() & ~Qt::ItemIsSelectable);

        for (const auto* f : feats) {
            auto* item = createFeatureItem(*f, seq++);
            groupItem->addChild(item);
        }
    }

    buildingTree_ = false;
}

QTreeWidgetItem* FeatureTreeWidget::createFeatureItem(
    const CutFeature& feature, int seqNum)
{
    auto* item = new QTreeWidgetItem();
    item->setCheckState(0, feature.enabled ? Qt::Checked : Qt::Unchecked);
    item->setText(0, QString("%1. %2  %3")
        .arg(seqNum)
        .arg(featureTypeName(feature.type))
        .arg(featurePositionText(feature)));
    item->setData(0, Qt::UserRole, feature.id);
    return item;
}

QString FeatureTreeWidget::featureTypeName(FeatureType type) const {
    switch (type) {
        case FeatureType::CircularHole:    return "Hole";
        case FeatureType::OvalHole:        return "Oval";
        case FeatureType::RectSlot:        return "Slot";
        case FeatureType::FreeformCutout:  return "Cutout";
        case FeatureType::CopeCut:         return "Cope";
        case FeatureType::StraightEndCut:  return "EndCut";
        case FeatureType::AngledEndCut:    return "AngledEnd";
        case FeatureType::CompoundEndCut:  return "CompoundEnd";
        case FeatureType::Engrave:         return "Engrave";
        case FeatureType::Mark:            return "Mark";
        default:                           return "Other";
    }
}

QString FeatureTreeWidget::featurePositionText(const CutFeature& feature) const {
    return QString("X:%1 A:%2")
        .arg(feature.axialPosition, 0, 'f', 1)
        .arg(feature.angularPosition, 0, 'f', 1);
}

void FeatureTreeWidget::onItemClicked(QTreeWidgetItem* item, int) {
    QVariant data = item->data(0, Qt::UserRole);
    if (data.isValid()) {
        emit featureClicked(data.toInt());
    }
}

void FeatureTreeWidget::onItemDoubleClicked(QTreeWidgetItem* item, int) {
    QVariant data = item->data(0, Qt::UserRole);
    if (data.isValid()) {
        emit featureDoubleClicked(data.toInt());
    }
}

void FeatureTreeWidget::onItemChanged(QTreeWidgetItem* item, int) {
    if (buildingTree_) return;  // ignore during rebuild
    QVariant data = item->data(0, Qt::UserRole);
    if (data.isValid()) {
        bool enabled = (item->checkState(0) == Qt::Checked);
        emit featureToggled(data.toInt(), enabled);
    }
}

} // namespace ltc
