#pragma once

#include <QWidget>
#include <QToolButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QCheckBox>
#include <core/tube_profile.h>
#include <QPixmap>
#include <core/project_layers.h>
#include "IndustrialHmiTheme.h"

namespace ltc {

class TubeDocument;
struct TubeProfile;
class LayerContextWidget;

class PartsListWidget : public QWidget {
    Q_OBJECT

public:
    explicit PartsListWidget(QWidget* parent = nullptr);

    void setDocument(const TubeDocument& doc);
    void clearParts();
    void setReviewPresentation(bool resultContext);
    void setLayerContext(const LayerProject&,const LayerWorkspace&, bool camGeometryCurrent = false);
    void applyLanguage(UiLanguage lang);
    QStringList checkedPartIds() const;

    // Task 5.1: Sort methods
    enum SortMode {
        SortByLength,
        SortByLengthReverse,
        SortByName,
        SortByNameReverse
    };
    void sortParts(SortMode mode);
    void restorePartOrder();

    // Task 5.2: Copy/Delete parts
    void copyActivePart();
    void deleteActivePart();
    int activePartIndex() const { return activeIndex_; }

    // Task 5.4: Set error state for a part (red text)
    void setPartError(int partIndex, bool hasError);

signals:
    void addMenuRequested();
    void standardPartRequested();
    void addFromFileRequested();
    void wrappingPartRequested();
    void drawPartRequested();
    void editDrawnPartRequested(const QString &partId);
    void authoringScopeNoticeRequested(const QString &featureName);
    void railingPartRequested();
    void quickCreateRequested();
    void stairRailingRequested();
    void partSelected(int partIndex);
    void partActivated(const QString &partId);
    void demandChanged(const QString &partId, int demand);
    void partQuantityChanged(int partIndex, int qty);
    void copyPartRequested(int partIndex);
    void deletePartRequested(int partIndex);
    void exportCurrentResultRequested(const QString &resultId);
    void sortCurrentResultRequested(const QString &resultId);
    void manualStockRequested(const QString &partId);
    void placeCurrentRequested(const QString &resultId);
    void checkedPartsChanged();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void setupEmptyState();
    void setupHasPartsState();
    void showEmptyState();
    void showHasPartsState();
    void updatePartCount();  // Task 1.3
    void updateHeader(const TubeDocument& doc);  // TubeKit-style header
    void addRow(const QString& name, const QString& description, int demand, bool checked, bool current, const QString& smartEditPartId = QString());
    void resetRows();
    LayerContextWidget* context_ = nullptr;
    QLabel* summary_ = nullptr;
    QWidget* listContent_ = nullptr;

    // Top toolbar
    QWidget* miniToolbar_ = nullptr;
    QToolButton* manualStockTool_ = nullptr;
    QToolButton* placeTool_ = nullptr;

    // Empty state (7 buttons)
    QWidget* emptyState_ = nullptr;

    // Has-parts state
    QWidget* partsContainer_ = nullptr;
    QScrollArea* scrollArea_ = nullptr;
    QScrollArea* contextScroll_ = nullptr;
    QWidget* checksRow_ = nullptr;
    QWidget* addSection_ = nullptr;  // Bottom buttons (Select/Sort/Hide nested)
    QLabel* partCountLabel_ = nullptr;  // Task 1.3: Part count header
    QLabel* sectionTypeLabel_ = nullptr;  // TubeKit: "Circle D51 Thickness1.5"
    QLabel* partTypeLabel_ = nullptr;     // TubeKit: "Part type: 1, Un-nested: 1, Total count: 1"

    struct PartItem {
        QString id;
        double length = 0;
        std::int64_t placedCount = 0;
        QWidget* widget = nullptr;
        QCheckBox* includeCheck = nullptr;  // Task 5.3: Include in nesting
        QLabel* thumbnail = nullptr;
        QLabel* name = nullptr;
        QLabel* description = nullptr;
        QLabel* wallInfo = nullptr;      // Task 1.2: Wall thickness
        QLabel* featuresInfo = nullptr;  // Task 1.2: Features count
        QSpinBox* quantity = nullptr;
        QPushButton* editButton = nullptr;
        QLabel* demandSummary = nullptr;
    };
    QVector<PartItem> items_;
    QVector<PartItem> originalOrder_;  // Task 5.1: For restore
    int activeIndex_ = -1;
    bool reviewPresentation_ = false;
};

} // namespace ltc
