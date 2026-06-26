#pragma once

#include <QTreeWidget>
#include <core/cut_feature.h>

namespace ltc {

class FeatureTreeWidget : public QTreeWidget {
    Q_OBJECT

public:
    explicit FeatureTreeWidget(QWidget* parent = nullptr);

    // Populate tree from feature list
    void setFeatures(const FeatureList& features);

    // Selection
    void selectFeature(int featureId);

    // Grouping mode
    enum GroupMode { ByType, ByOrder };
    void setGroupMode(GroupMode mode);

signals:
    void featureClicked(int featureId);
    void featureDoubleClicked(int featureId);
    void featureToggled(int featureId, bool enabled);

private slots:
    void onItemClicked(QTreeWidgetItem* item, int column);
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onItemChanged(QTreeWidgetItem* item, int column);

private:
    void buildTree(const FeatureList& features);
    QTreeWidgetItem* createFeatureItem(const CutFeature& feature, int seqNum);
    QString featureTypeName(FeatureType type) const;
    QString featurePositionText(const CutFeature& feature) const;

    GroupMode groupMode_ = ByType;
    bool buildingTree_ = false;  // guard against spurious itemChanged during rebuild
};

} // namespace ltc
