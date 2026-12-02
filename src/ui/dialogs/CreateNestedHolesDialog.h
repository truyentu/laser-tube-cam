#pragma once

#include <QDialog>
#include <core/smart_draw.h>
#include <core/system_config.h>
#include <vector>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QToolButton;
class QWidget;

namespace ltc {

class CreateNestedHolesDialog : public QDialog {
    Q_OBJECT

public:
    explicit CreateNestedHolesDialog(const std::vector<SmartNestedHoleItem> &initialItems = {},
                                     QWidget *parent = nullptr,
                                     SystemUnitMode unitMode = SystemUnitMode::Metric,
                                     CircleExpressionMode circleMode = CircleExpressionMode::Diameter);

    const std::vector<SmartNestedHoleItem> &holes() const { return holes_; }

    void addHole(NestedHoleShapeKind shape);
    void selectHoleAt(int index);
    bool copySelectedHole();
    bool deleteSelectedHole();
    void clearAllHoles();
    void adaptToWindow();

private:
    void initUi();
    void rebuildList();
    int holeIndexForListRow(int row) const;
    int listRowForHoleIndex(int holeIndex) const;
    void populateFieldsFromSelected();
    void applyFieldsToSelected();
    void updateRowVisibility();
    void onConfirmClicked();

    std::vector<SmartNestedHoleItem> holes_;
    int selectedIndex_ = -1;
    bool suppressFieldSync_ = false;
    SystemUnitMode unitMode_ = SystemUnitMode::Metric;
    CircleExpressionMode circleMode_ = CircleExpressionMode::Diameter;

    QToolButton *newBtn_ = nullptr;
    QToolButton *addCircularBtn_ = nullptr;
    QToolButton *addSquareBtn_ = nullptr;
    QToolButton *addEllipticalBtn_ = nullptr;
    QToolButton *addStadiumBtn_ = nullptr;
    QToolButton *adaptViewBtn_ = nullptr;
    QToolButton *confirmBtn_ = nullptr;

    QListWidget *holeList_ = nullptr;
    QPushButton *deleteBtn_ = nullptr;
    QWidget *gridHost_ = nullptr;
    QWidget *posHeader_ = nullptr;
    QWidget *centerXRow_ = nullptr;
    QWidget *centerYRow_ = nullptr;
    QWidget *rotateRow_ = nullptr;

    QWidget *diaRow_ = nullptr;
    QWidget *widthRow_ = nullptr;
    QWidget *heightRow_ = nullptr;
    QWidget *radiusRow_ = nullptr;

    QLineEdit *diaEdit_ = nullptr;
    QLineEdit *widthEdit_ = nullptr;
    QLineEdit *heightEdit_ = nullptr;
    QLineEdit *radiusEdit_ = nullptr;
    QLineEdit *centerXEdit_ = nullptr;
    QLineEdit *centerYEdit_ = nullptr;
    QLineEdit *rotateEdit_ = nullptr;
    QCheckBox *markCheck_ = nullptr;
    QLabel *errorLabel_ = nullptr;

    QWidget *canvas_ = nullptr;
};

} // namespace ltc
