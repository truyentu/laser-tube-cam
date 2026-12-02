#pragma once
#include <QWidget>
#include <QString>
#include <core/project_layers.h>
#include <vector>

class QLabel;
class QPushButton;
class QToolButton;

namespace ltc {
class ContextText;
// Presentation of the current source/result. It owns no project data or commands.
class LayerContextWidget final : public QWidget {
    Q_OBJECT
public:
    explicit LayerContextWidget(QWidget* parent = nullptr);
    void setContext(const LayerProject&, const LayerWorkspace&, bool reviewPresentation, bool camGeometryCurrent = false);
    void setPlaceAvailable(bool allowed);
signals:
    void exportCurrentRequested(const QString &resultId);
    void sortCurrentRequested(const QString &resultId);
    void manualStockRequested(const QString &partId);
    void placeCurrentRequested(const QString &resultId);
protected:
    void resizeEvent(QResizeEvent*) override;
private:
    void arrange();
    ContextText *heading_, *summary_, *view_, *reason_, *preview_, *identity_;
    QToolButton* disclosure_;
    QPushButton *export_, *sort_, *manualStock_, *place_;
    struct BindingRow { QLabel* swatch; ContextText* label; ContextText* layer; };
    std::vector<BindingRow> bindings_;
    bool resultContext_ = false;
};
}
