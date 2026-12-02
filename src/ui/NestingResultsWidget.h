#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <core/project_layers.h>
#include <core/system_config.h>
class QLabel;

namespace ltc {

class LogWidget;

class NestingResultsWidget : public QWidget {
    Q_OBJECT

public:
    explicit NestingResultsWidget(LogWidget* logWidget, QWidget* parent = nullptr);
    ~NestingResultsWidget() override;

    void setGcodePreview(const QString& gcode);
    void clearResults();
    void setReviewPresentation(bool selected);
    // Local table refresh preserves current identity; an explicit empty ID
    // from the workspace clears the result current when returning to a source.
    void refreshLayerState(const LayerProject&);
    void refreshLayerState(const LayerProject&, const QString &currentResultId);
    void setSystemUnitMode(SystemUnitMode mode);
    QStringList checkedResultIds() const;

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject *, QEvent *) override;

signals:
    void resultSelected(int index);
    void resultLockToggled(const QString &resultId, bool locked);

private:
    QTabWidget* tabs_ = nullptr;
    QTableWidget* table_ = nullptr;
    QTextEdit* gcodeView_ = nullptr;
    QWidget* resultsPane_ = nullptr;
    LogWidget* log_ = nullptr;
    QLabel* empty_ = nullptr;
    bool checkPressed_ = false;
    SystemUnitMode unitMode_ = SystemUnitMode::Metric;
    void updateTableLayout();
};

} // namespace ltc
