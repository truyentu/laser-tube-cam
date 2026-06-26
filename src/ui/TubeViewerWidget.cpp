#include "TubeViewerWidget.h"

#ifdef LTC_HAS_OCCT
#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Aspect_Handle.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Quantity_Color.hxx>
#include <STEPControl_Reader.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <WNT_Window.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <TopoDS_Wire.hxx>
#endif

#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QMenu>
#include <QContextMenuEvent>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

class TubeViewerWidget::Impl {
public:
#ifdef LTC_HAS_OCCT
    Handle(Aspect_DisplayConnection) displayConnection;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(AIS_InteractiveContext) context;
    Handle(V3d_View) view;
    Handle(AIS_Shape) tubeShape;
    std::vector<Handle(AIS_Shape)> toolpathShapes;
    std::map<int, int> featureIdToShapeIdx;  // featureId → index in toolpathShapes
    int highlightedFeatureId = -1;
    Handle(AIS_Shape) laserMarker;
#endif
    bool initialized = false;
    QPoint lastMousePos;
    QPoint pressPos;  // track press position for click detection
    bool rotating = false;
    bool panning = false;
    double seamAngleDeg = 0.0;
};

TubeViewerWidget::TubeViewerWidget(QWidget* parent)
    : QWidget(parent)
    , impl_(new Impl())
{
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAutoFillBackground(false);
    setMinimumSize(400, 300);
    setMouseTracking(true);
}

TubeViewerWidget::~TubeViewerWidget() {
    delete impl_;
}

QPaintEngine* TubeViewerWidget::paintEngine() const {
    return nullptr;
}

void TubeViewerWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);

#ifdef LTC_HAS_OCCT
    if (!impl_->initialized) {
        impl_->displayConnection = new Aspect_DisplayConnection();
        impl_->graphicDriver = new OpenGl_GraphicDriver(impl_->displayConnection);
        impl_->viewer = new V3d_Viewer(impl_->graphicDriver);
        impl_->viewer->SetDefaultLights();
        impl_->viewer->SetLightOn();

        impl_->context = new AIS_InteractiveContext(impl_->viewer);
        impl_->view = impl_->viewer->CreateView();

        auto windowHandle = reinterpret_cast<Aspect_Handle>(winId());
        Handle(WNT_Window) window = new WNT_Window(windowHandle);
        impl_->view->SetWindow(window);
        if (!window->IsMapped()) {
            window->Map();
        }

        impl_->view->SetBackgroundColor(Quantity_Color(0.08, 0.08, 0.10, Quantity_TOC_sRGB));
        impl_->view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_GRAY30, 0.08, V3d_ZBUFFER);

        impl_->initialized = true;
    }
#endif
}

void TubeViewerWidget::paintEvent(QPaintEvent*) {
#ifdef LTC_HAS_OCCT
    if (impl_->initialized && !impl_->view.IsNull()) {
        impl_->view->Redraw();
    }
#endif
}

void TubeViewerWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
#ifdef LTC_HAS_OCCT
    if (impl_->initialized && !impl_->view.IsNull()) {
        impl_->view->MustBeResized();
    }
#endif
}

void TubeViewerWidget::mousePressEvent(QMouseEvent* event) {
    impl_->lastMousePos = event->pos();
    impl_->pressPos = event->pos();
    if (event->button() == Qt::LeftButton) {
        impl_->rotating = true;
#ifdef LTC_HAS_OCCT
        if (!impl_->view.IsNull()) {
            impl_->view->StartRotation(event->pos().x(), event->pos().y());
        }
#endif
    } else if (event->button() == Qt::MiddleButton) {
        impl_->panning = true;
    }
}

void TubeViewerWidget::mouseMoveEvent(QMouseEvent* event) {
#ifdef LTC_HAS_OCCT
    if (impl_->view.IsNull()) return;

    if (impl_->rotating) {
        impl_->view->Rotation(event->pos().x(), event->pos().y());
        update();
    } else if (impl_->panning) {
        int dx = event->pos().x() - impl_->lastMousePos.x();
        int dy = event->pos().y() - impl_->lastMousePos.y();
        impl_->view->Pan(dx, -dy);
        impl_->lastMousePos = event->pos();
        update();
    }
#endif
}

void TubeViewerWidget::mouseReleaseEvent(QMouseEvent* event) {
    // Detect click (not drag) — small movement threshold
    bool isClick = (event->pos() - impl_->pressPos).manhattanLength() < 5;

    if (isClick && event->button() == Qt::LeftButton) {
#ifdef LTC_HAS_OCCT
        // Pick detection: find which feature boundary was clicked
        if (!impl_->context.IsNull() && !impl_->view.IsNull()) {
            impl_->context->MoveTo(event->pos().x(), event->pos().y(), impl_->view, Standard_True);
            if (impl_->context->HasDetected()) {
                Handle(AIS_InteractiveObject) detected = impl_->context->DetectedInteractive();
                // Find matching feature ID
                for (const auto& [fid, idx] : impl_->featureIdToShapeIdx) {
                    if (idx >= 0 && idx < (int)impl_->toolpathShapes.size()) {
                        if (impl_->toolpathShapes[idx] == detected) {
                            emit featureClicked(fid);
                            impl_->rotating = false;
                            impl_->panning = false;
                            return;
                        }
                    }
                }
            }
            // Clicked on empty space
            emit emptyClicked();
        }
#endif
    }

    impl_->rotating = false;
    impl_->panning = false;
}

void TubeViewerWidget::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu;
    int featureId = -1;

#ifdef LTC_HAS_OCCT
    // Check if right-clicked on a feature
    if (!impl_->context.IsNull() && !impl_->view.IsNull()) {
        impl_->context->MoveTo(event->pos().x(), event->pos().y(), impl_->view, Standard_True);
        if (impl_->context->HasDetected()) {
            Handle(AIS_InteractiveObject) detected = impl_->context->DetectedInteractive();
            for (const auto& [fid, idx] : impl_->featureIdToShapeIdx) {
                if (idx >= 0 && idx < (int)impl_->toolpathShapes.size()) {
                    if (impl_->toolpathShapes[idx] == detected) {
                        featureId = fid;
                        break;
                    }
                }
            }
        }
    }
#endif

    if (featureId >= 0) {
        menu.addAction("Set Start Point Here");
        menu.addSeparator();
        menu.addAction("Set Lead-in: Arc");
        menu.addAction("Set Lead-in: Line");
        menu.addAction("Remove Lead-in");
        menu.addSeparator();
        menu.addAction("Reverse Direction");
        menu.addSeparator();
        menu.addAction("Properties...");
    } else {
        menu.addAction("Fit All (F3)");
        menu.addAction("Reset View");
        menu.addSeparator();
        menu.addAction("Top View");
        menu.addAction("Front View");
        menu.addAction("Isometric View");
    }

    QAction* selected = menu.exec(event->globalPos());
    if (selected) {
        QString action = selected->text();
        if (action == "Fit All (F3)") {
            fitAll();
        } else {
            emit contextAction(action, featureId);
        }
    }
}

void TubeViewerWidget::wheelEvent(QWheelEvent* event) {
#ifdef LTC_HAS_OCCT
    if (impl_->view.IsNull()) return;

    double delta = event->angleDelta().y();
    double zoomFactor = (delta > 0) ? 1.1 : 0.9;
    impl_->view->SetZoom(zoomFactor);
    update();
#endif
}

void TubeViewerWidget::displayTube(const TubeProfile& profile) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove old tube
    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }

    TopoDS_Shape shape;
    if (profile.isRound()) {
        // Cylinder along X axis — XDir=(0,1,0) so angle=0 matches cylinderTo3D convention (+Y)
        gp_Ax2 axis(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0), gp_Dir(0, 1, 0));
        shape = BRepPrimAPI_MakeCylinder(axis, profile.outerRadius, profile.length).Shape();
    } else {
        // Box centered on YZ
        double hw = profile.width / 2.0;
        double hh = profile.height / 2.0;
        shape = BRepPrimAPI_MakeBox(
            gp_Pnt(0, -hh, -hw),
            gp_Pnt(profile.length, hh, hw)).Shape();
    }

    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetColor(Quantity_NOC_LIGHTSTEELBLUE);
    impl_->tubeShape->SetTransparency(0.6);
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);

    fitAll();
#else
    (void)profile;
#endif
}

void TubeViewerWidget::displayStepShape(const std::filesystem::path& stepFile) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove old tube
    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }

    // Load actual shape from STEP file
    STEPControl_Reader reader;
    auto status = reader.ReadFile(stepFile.string().c_str());
    if (status != IFSelect_RetDone) return;

    reader.TransferRoots();
    TopoDS_Shape shape = reader.OneShape();
    if (shape.IsNull()) return;

    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetColor(Quantity_NOC_LIGHTSTEELBLUE);
    impl_->tubeShape->SetTransparency(0.3);
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);

    fitAll();
#else
    (void)stepFile;
#endif
}

void TubeViewerWidget::displayToolpath(const ToolpathSet& toolpaths,
                                        const TubeProfile& profile) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(profile);
    mapper->setSeamAngle(impl_->seamAngleDeg);

    double perimeter = profile.perimeter();
    const double maxArcStep = 3.0;

    // Helper: map CLPoint to 3D
    auto clTo3D = [&](const CLPoint& cl) -> gp_Pnt {
        Vec2 uv{cl.x, cl.a / 360.0 * perimeter};
        Vec3 p3d = mapper->to3D(uv);
        return gp_Pnt(p3d.x, p3d.y, p3d.z);
    };

    // Helper: color for point type
    auto colorForType = [](CLPoint::PointType type) -> Quantity_NameOfColor {
        switch (type) {
            case CLPoint::Pierce:  return Quantity_NOC_GREEN;
            case CLPoint::LeadIn:  return Quantity_NOC_GREEN;
            case CLPoint::LeadOut: return Quantity_NOC_ORANGE;
            case CLPoint::Engrave: return Quantity_NOC_RED;
            case CLPoint::Cut:     return Quantity_NOC_RED;
            default:               return Quantity_NOC_RED;
        }
    };

    for (const auto& path : toolpaths.paths) {
        if (path.points.size() < 2) continue;

        // Build color-coded segments: group consecutive points with same color
        CLPoint::PointType currentType = path.points[0].pointType;
        std::vector<gp_Pnt> segPts;
        std::vector<Vec2> segUVs;

        auto flushSegment = [&]() {
            if (segPts.size() < 2) return;

            BRepBuilderAPI_MakeWire wireBuilder;
            bool valid = true;

            for (size_t i = 1; i < segPts.size() && valid; i++) {
                double uvDist = std::sqrt(
                    (segUVs[i].x - segUVs[i-1].x) * (segUVs[i].x - segUVs[i-1].x) +
                    (segUVs[i].y - segUVs[i-1].y) * (segUVs[i].y - segUVs[i-1].y));

                if (uvDist < 0.001) continue;

                if (uvDist <= maxArcStep) {
                    if (segPts[i].Distance(segPts[i-1]) < 1e-6) continue;
                    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(segPts[i-1], segPts[i]);
                    wireBuilder.Add(edge);
                    if (!wireBuilder.IsDone()) valid = false;
                } else {
                    int numSub = static_cast<int>(std::ceil(uvDist / maxArcStep));
                    gp_Pnt prev = segPts[i-1];
                    for (int s = 1; s <= numSub; s++) {
                        double t = static_cast<double>(s) / numSub;
                        Vec2 interpUV{
                            segUVs[i-1].x + (segUVs[i].x - segUVs[i-1].x) * t,
                            segUVs[i-1].y + (segUVs[i].y - segUVs[i-1].y) * t};
                        Vec3 p3d = mapper->to3D(interpUV);
                        gp_Pnt next(p3d.x, p3d.y, p3d.z);
                        if (next.Distance(prev) < 1e-6) continue;
                        TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(prev, next);
                        wireBuilder.Add(edge);
                        if (!wireBuilder.IsDone()) { valid = false; break; }
                        prev = next;
                    }
                }
            }

            if (!valid || !wireBuilder.IsDone()) return;

            Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());
            aisWire->SetColor(colorForType(currentType));
            aisWire->SetWidth(2.0);
            impl_->context->Display(aisWire, AIS_WireFrame, -1, Standard_False);
            impl_->toolpathShapes.push_back(aisWire);
        };

        for (const auto& cl : path.points) {
            if (cl.pointType == CLPoint::Rapid) continue;

            Quantity_NameOfColor newColor = colorForType(cl.pointType);
            Quantity_NameOfColor curColor = colorForType(currentType);

            if (newColor != curColor && !segPts.empty()) {
                // Color change — flush current segment, keep last point as start of next
                flushSegment();
                gp_Pnt lastPt = segPts.back();
                Vec2 lastUV = segUVs.back();
                segPts.clear();
                segUVs.clear();
                segPts.push_back(lastPt);
                segUVs.push_back(lastUV);
                currentType = cl.pointType;
            }

            Vec2 uv{cl.x, cl.a / 360.0 * perimeter};
            segPts.push_back(clTo3D(cl));
            segUVs.push_back(uv);
            currentType = cl.pointType;
        }
        // Flush last segment
        flushSegment();
    }

    impl_->view->Redraw();
    update();
#else
    (void)toolpaths;
    (void)profile;
#endif
}

void TubeViewerWidget::displayFeatureBoundaries(const FeatureList& features) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove old toolpath shapes
    for (auto& s : impl_->toolpathShapes) {
        if (!s.IsNull()) impl_->context->Remove(s, Standard_False);
    }
    impl_->toolpathShapes.clear();
    impl_->featureIdToShapeIdx.clear();
    impl_->highlightedFeatureId = -1;

    // Display raw boundary3D points directly as wires
    for (const auto& feature : features.features) {
        const auto& pts3d = feature.boundary3D.points;
        if (pts3d.size() < 3) continue;

        BRepBuilderAPI_MakeWire wireBuilder;
        bool validWire = true;

        for (size_t i = 1; i < pts3d.size() && validWire; i++) {
            gp_Pnt p1(pts3d[i-1].x, pts3d[i-1].y, pts3d[i-1].z);
            gp_Pnt p2(pts3d[i].x, pts3d[i].y, pts3d[i].z);
            if (p1.Distance(p2) < 1e-6) continue;
            TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2);
            wireBuilder.Add(edge);
            if (!wireBuilder.IsDone()) validWire = false;
        }

        // Close the loop
        if (feature.boundary3D.isClosed && pts3d.size() >= 3) {
            gp_Pnt pLast(pts3d.back().x, pts3d.back().y, pts3d.back().z);
            gp_Pnt pFirst(pts3d.front().x, pts3d.front().y, pts3d.front().z);
            if (pLast.Distance(pFirst) > 1e-6) {
                TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(pLast, pFirst);
                wireBuilder.Add(edge);
                if (!wireBuilder.IsDone()) validWire = false;
            }
        }

        if (!validWire || !wireBuilder.IsDone()) continue;

        Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());
        aisWire->SetColor(Quantity_NOC_PINK);
        aisWire->SetWidth(1.5);
        impl_->context->Display(aisWire, AIS_WireFrame, -1, Standard_False);

        impl_->featureIdToShapeIdx[feature.id] = (int)impl_->toolpathShapes.size();
        impl_->toolpathShapes.push_back(aisWire);
    }

    impl_->view->Redraw();
    update();
#else
    (void)features;
#endif
}

void TubeViewerWidget::highlightFeature(int featureId) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    clearHighlight();

    auto it = impl_->featureIdToShapeIdx.find(featureId);
    if (it != impl_->featureIdToShapeIdx.end()) {
        int idx = it->second;
        if (idx >= 0 && idx < (int)impl_->toolpathShapes.size()) {
            auto& shape = impl_->toolpathShapes[idx];
            if (!shape.IsNull()) {
                shape->SetColor(Quantity_NOC_WHITE);
                shape->SetWidth(3.0);
                impl_->context->Redisplay(shape, Standard_False);
                impl_->highlightedFeatureId = featureId;
            }
        }
    }

    impl_->view->Redraw();
    update();
#else
    (void)featureId;
#endif
}

void TubeViewerWidget::clearHighlight() {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    if (impl_->highlightedFeatureId >= 0) {
        auto it = impl_->featureIdToShapeIdx.find(impl_->highlightedFeatureId);
        if (it != impl_->featureIdToShapeIdx.end()) {
            int idx = it->second;
            if (idx >= 0 && idx < (int)impl_->toolpathShapes.size()) {
                auto& shape = impl_->toolpathShapes[idx];
                if (!shape.IsNull()) {
                    shape->SetColor(Quantity_NOC_PINK);
                    shape->SetWidth(1.5);
                    impl_->context->Redisplay(shape, Standard_False);
                }
            }
        }
        impl_->highlightedFeatureId = -1;
        impl_->view->Redraw();
        update();
    }
#endif
}

void TubeViewerWidget::setShowTube(bool visible) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    if (!impl_->tubeShape.IsNull()) {
        if (visible) impl_->context->Display(impl_->tubeShape, Standard_False);
        else impl_->context->Erase(impl_->tubeShape, Standard_False);
        impl_->view->Redraw();
        update();
    }
#else
    (void)visible;
#endif
}

void TubeViewerWidget::setShowBoundaries(bool visible) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    for (auto& shape : impl_->toolpathShapes) {
        if (!shape.IsNull()) {
            if (visible) impl_->context->Display(shape, Standard_False);
            else impl_->context->Erase(shape, Standard_False);
        }
    }
    impl_->view->Redraw();
    update();
#else
    (void)visible;
#endif
}

void TubeViewerWidget::setShowToolpath(bool visible) {
    // Toolpath shapes share toolpathShapes_ vector with boundaries for now
    // Future: separate toolpath layer from boundary layer
    setShowBoundaries(visible);
}

void TubeViewerWidget::setShowLaserCone(bool visible) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    if (!impl_->laserMarker.IsNull()) {
        if (visible) impl_->context->Display(impl_->laserMarker, Standard_False);
        else impl_->context->Erase(impl_->laserMarker, Standard_False);
        impl_->view->Redraw();
        update();
    }
#else
    (void)visible;
#endif
}

void TubeViewerWidget::updateFrame(double x, double a, bool laserOn) {
#ifdef LTC_HAS_OCCT
    if (impl_->tubeShape.IsNull() || impl_->context.IsNull()) return;

    // Compose transform: rotate first (tube spins), then translate (feed)
    // CLPoint.a is relative to seam — physical angle = a + seamAngle
    // To bring cutting point to +Y (cone position), rotate tube by -(a + seamAngle)
    gp_Ax1 xAxis(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0));
    gp_Trsf rotTrsf;
    rotTrsf.SetRotation(xAxis, -(a + impl_->seamAngleDeg) * M_PI / 180.0);

    gp_Trsf combined;
    combined.SetTranslation(gp_Vec(-x, 0, 0));
    combined.Multiply(rotTrsf);

    // Move tube
    impl_->context->SetLocation(impl_->tubeShape, TopLoc_Location(combined));

    // Move feature boundary wires with tube
    for (auto& wire : impl_->toolpathShapes) {
        if (!wire.IsNull())
            impl_->context->SetLocation(wire, TopLoc_Location(combined));
    }

    // Update laser marker color
    if (!impl_->laserMarker.IsNull()) {
        Quantity_NameOfColor color = laserOn ? Quantity_NOC_RED : Quantity_NOC_GREEN;
        impl_->laserMarker->SetColor(color);
        impl_->context->Redisplay(impl_->laserMarker, Standard_False);
    }

    // Single Redraw for entire frame
    impl_->view->Redraw();
    update();
#else
    (void)x; (void)a; (void)laserOn;
#endif
}

void TubeViewerWidget::setSeamAngle(double angleDeg) {
    impl_->seamAngleDeg = angleDeg;
}

void TubeViewerWidget::createLaserMarker(double tubeRadius, double standoff) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove existing marker
    if (!impl_->laserMarker.IsNull()) {
        impl_->context->Remove(impl_->laserMarker, Standard_False);
        impl_->laserMarker.Nullify();
    }

    // Create cone (laser nozzle) pointing DOWN toward tube surface
    // Cone: apex at tube surface, base at standoff+height above
    double coneHeight = tubeRadius * 0.6;  // visible size relative to tube
    double coneRadius = tubeRadius * 0.15;
    gp_Ax2 coneAxis(
        gp_Pnt(0, tubeRadius + standoff + coneHeight, 0),  // base center (top)
        gp_Dir(0, -1, 0)  // pointing DOWN toward tube
    );
    BRepPrimAPI_MakeCone cone(coneAxis, coneRadius, 0.5, coneHeight);  // tapers to 0.5mm tip

    impl_->laserMarker = new AIS_Shape(cone.Shape());
    impl_->laserMarker->SetColor(Quantity_NOC_GRAY50);
    impl_->context->Display(impl_->laserMarker, AIS_Shaded, -1, Standard_False);
    impl_->view->Redraw();
#else
    (void)tubeRadius; (void)standoff;
#endif
}

void TubeViewerWidget::clearAll() {
#ifdef LTC_HAS_OCCT
    if (impl_->context.IsNull()) return;

    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }
    for (auto& s : impl_->toolpathShapes) {
        if (!s.IsNull()) impl_->context->Remove(s, Standard_False);
    }
    impl_->toolpathShapes.clear();

    impl_->view->Redraw();
    update();
#endif
}

void TubeViewerWidget::fitAll() {
#ifdef LTC_HAS_OCCT
    if (!impl_->view.IsNull()) {
        impl_->view->FitAll(0.01, Standard_False);
        impl_->view->Redraw();
        update();
    }
#endif
}

} // namespace ltc
