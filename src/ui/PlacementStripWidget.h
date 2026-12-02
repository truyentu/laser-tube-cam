#pragma once
#include <QWidget>
#include <core/project_layers.h>

namespace ltc {
// Presentation only: the result producer owns every placement and its identity.
class PlacementStripWidget final : public QWidget {
  Q_OBJECT
public:
  explicit PlacementStripWidget(QWidget *parent=nullptr);
  void setContext(const LayerProject &,const LayerWorkspace &);
  void setMergeRange(bool active,const std::vector<std::string>&);
signals:
  void placementRequested(const QString &resultId,const QString &placementId);
  void mergePlacementRequested(const QString &resultId,const QString &placementId,int modifiers);
private:
  bool mergeActive_=false;
};
}
