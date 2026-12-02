#pragma once
#include <core/cut_feature.h>
#include <core/project_layers.h>
#include <core/tube_profile.h>
#include <QDialog>
#include <QString>
#include <functional>
#include <memory>
#include <optional>

namespace ltc {
class DocumentController;
struct ViewPathScene;
struct ViewContour {
    std::string key;
    ContourRef source;
    int featureId=-1;
    ContourKind kind=ContourKind::Hole;
    std::string layer;
    EdgeChain3D boundary;
    bool planar=false;
    bool pseudo=false;
    // Supported rectangular face in world coordinates: up/bottom/left/right.
    std::string face;
};
struct ViewInventory {
    LayerToken token;
    std::optional<TubeProfile> profile;
    double seamAngleDeg=0;
    std::shared_ptr<const ViewPathScene> paths;
    std::vector<ViewContour> contours;
    std::set<std::string> selected;
    QString unavailable;
    bool available() const {return unavailable.isEmpty()&&!contours.empty();}
};
enum class ViewRange {All,Smaller,Larger,Between};
struct ViewFilter {
    std::set<ContourKind> types;
    bool pseudo=false;
    std::set<std::string> layers;
    std::string face;
    ViewRange range=ViewRange::All;
    double minMm=1,maxMm=100;
    bool keep=false;
};
ViewInventory inspectView(const DocumentController&,const std::set<std::string>& resultSelection={});
std::set<std::string> queryViewSelection(const ViewInventory&,const ViewFilter&);
std::set<std::string> querySimilarViewSelection(const ViewInventory&);
EdgeChain3D viewSectionBoundary(const ViewInventory&);
bool applyPartViewSelection(DocumentController&,const ViewInventory&,const std::set<std::string>&,QString* error=nullptr);
struct ViewMeasurement {Vec3 start,end,delta;double distance=0;};
std::optional<ViewMeasurement> measureViewPoints(const Vec3&,const Vec3&);
QString formatViewMeasurement(const ViewMeasurement&);
class AdvancedSelectionDialog : public QDialog {
public:
    using Read=std::function<ViewInventory()>;
    using Commit=std::function<bool(const ViewInventory&,const std::set<std::string>&,QString*)>;
    AdvancedSelectionDialog(Read,Commit,const std::array<ProjectLayer,8>&,QWidget* owner);
};
}
