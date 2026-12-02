#pragma once

#include <QWidget>
#include <QToolButton>
#include <QAction>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QVector>
#include <QHash>
#include "IndustrialHmiTheme.h"

class QResizeEvent;
class QScrollArea;

namespace ltc {
class RibbonGroup;

class RibbonToolbar : public QWidget {
    Q_OBJECT

public:
    explicit RibbonToolbar(QWidget* parent = nullptr);

    // Access actions for external wiring
    QAction* generateAction() const { return generateAction_; }
    QAction* exportAction() const { return exportAction_; }
    QAction* simulateAction() const { return simulateAction_; }
    QAction* openFileAction() const { return openFileAction_; }

    // Display dropdown — owners add their own toggle actions to this menu.
    QAction* displayAction() const { return displayAction_; }
    QAction* action(const QString& id) const { return actions_.value(id); }
    void setPartAvailable(bool available);
    void applyLanguage(UiLanguage lang);

signals:
    void openFileRequested();
    void generateRequested();
    void exportRequested();
    void simulateRequested();
    void settingsRequested();
    void userParaConfigRequested();
    void cuttingHeadParaRequested();
    void supportRequested();
    void aboutRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void addAdaptiveGroup(const QString& label, QWidget* expanded, const QList<QAction*>& actions);
    void updateRibbonLayout();
    QWidget* createLargeGroup(const QString& label, const QList<QAction*>& actions);
    QWidget* createSmallRowsGroup(const QString& label, const QList<QList<QAction*>>& rows);
    QWidget* createSeparator();

    void setupViewGroup();
    void setupPartCorrectionGroup();
    void setupGraphicProcessGroup();
    void setupNestGroup();
    void setupSortGroup();
    void setupFileGroup();
    void setupHelpGroup();
    void setupProcessGroup();
    QHash<QString, QAction*> actions_;

    QHBoxLayout* mainLayout_ = nullptr;
    QWidget* ribbonContent_ = nullptr;
    QScrollArea* ribbonScroll_ = nullptr;
    QList<RibbonGroup*> adaptiveGroups_;
    bool updatingLayout_ = false;

    // Key actions (wired externally)
    QAction* generateAction_ = nullptr;
    QAction* exportAction_ = nullptr;
    QAction* simulateAction_ = nullptr;
    QAction* openFileAction_ = nullptr;
    QAction* displayAction_ = nullptr;
};

} // namespace ltc
