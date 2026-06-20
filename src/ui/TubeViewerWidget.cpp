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
    Handle(AIS_Shape) laserMarker;
#endif
    bool initialized = false;
    QPoint lastMousePos;
    bool rotating = false;
    bool panning = false;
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

        impl_->view->SetBackgroundColor(Quantity_NOC_GRAY85);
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
    if (event->button() == Qt::LeftButton) {
        impl_->rotating = true;
#ifdef LTC_HAS_OCCT
        if (!impl_->view.IsNull()) {
            impl_->view->StartRotation(event->pos().x(), event->pos().y());
        }
#endif
    } else if (event->button() == Qt::MiddleButton) {
        impl_->panning = true;
    } else if (event->button() == Qt::RightButton) {
        fitAll();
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

void TubeViewerWidget::mouseReleaseEvent(QMouseEvent*) {
    impl_->rotating = false;
    impl_->panning = false;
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
        // Cylinder along X axis
        gp_Ax2 axis(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0));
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

    // Remove old toolpath shapes
    for (auto& s : impl_->toolpathShapes) {
        if (!s.IsNull()) impl_->context->Remove(s, Standard_False);
    }
    impl_->toolpathShapes.clear();

    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(profile);
    mapper->setSeamAngle(0.0);

    double perimeter = profile.perimeter();

    for (const auto& path : toolpaths.paths) {
        if (path.points.size() < 2) continue;

        // Skip paths that are only rapid moves
        bool hasCutPoints = false;
        for (const auto& cl : path.points) {
            if (cl.pointType != CLPoint::Rapid) { hasCutPoints = true; break; }
        }
        if (!hasCutPoints) continue;

        // Build wire from cut points — interpolate in UV space to follow surface
        std::vector<gp_Pnt> pts;
        std::vector<Vec2> uvs;  // store UV for interpolation
        for (const auto& cl : path.points) {
            if (cl.pointType == CLPoint::Rapid) continue;
            Vec2 uv{cl.x, cl.a / 360.0 * perimeter};
            uvs.push_back(uv);
            Vec3 p3d = mapper->to3D(uv);
            pts.push_back(gp_Pnt(p3d.x, p3d.y, p3d.z));
        }

        if (pts.size() < 2) continue;

        // Build wire — subdivide in UV space (not 3D) to stay on surface
        const double maxArcStep = 3.0;  // mm in UV space
        BRepBuilderAPI_MakeWire wireBuilder;
        bool validWire = true;

        for (size_t i = 1; i < pts.size() && validWire; i++) {
            double uvDist = std::sqrt(
                (uvs[i].x - uvs[i-1].x) * (uvs[i].x - uvs[i-1].x) +
                (uvs[i].y - uvs[i-1].y) * (uvs[i].y - uvs[i-1].y));

            if (uvDist < 0.001) continue;  // skip zero-length

            if (uvDist <= maxArcStep) {
                // Short segment — direct edge
                if (pts[i].Distance(pts[i-1]) < 1e-6) continue;
                TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(pts[i-1], pts[i]);
                wireBuilder.Add(edge);
                if (!wireBuilder.IsDone()) validWire = false;
            } else {
                // Long segment — subdivide in UV space then project to 3D
                int numSub = static_cast<int>(std::ceil(uvDist / maxArcStep));
                gp_Pnt prev = pts[i-1];
                for (int s = 1; s <= numSub; s++) {
                    double t = static_cast<double>(s) / numSub;
                    Vec2 interpUV{
                        uvs[i-1].x + (uvs[i].x - uvs[i-1].x) * t,
                        uvs[i-1].y + (uvs[i].y - uvs[i-1].y) * t};
                    Vec3 p3d = mapper->to3D(interpUV);
                    gp_Pnt next(p3d.x, p3d.y, p3d.z);
                    if (next.Distance(prev) < 1e-6) continue;
                    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(prev, next);
                    wireBuilder.Add(edge);
                    if (!wireBuilder.IsDone()) { validWire = false; break; }
                    prev = next;
                }
            }
        }

        if (!validWire || !wireBuilder.IsDone()) continue;

        Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());
        aisWire->SetColor(Quantity_NOC_RED);
        aisWire->SetWidth(2.0);
        impl_->context->Display(aisWire, AIS_WireFrame, -1, Standard_False);
        impl_->toolpathShapes.push_back(aisWire);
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
        aisWire->SetColor(Quantity_NOC_RED);
        aisWire->SetWidth(2.0);
        impl_->context->Display(aisWire, AIS_WireFrame, -1, Standard_False);
        impl_->toolpathShapes.push_back(aisWire);
    }

    impl_->view->Redraw();
    update();
#else
    (void)features;
#endif
}

void TubeViewerWidget::updateFrame(double x, double a, bool laserOn) {
#ifdef LTC_HAS_OCCT
    if (impl_->tubeShape.IsNull() || impl_->context.IsNull()) return;

    // Compose transform: rotate first (tube spins), then translate (feed)
    gp_Ax1 xAxis(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0));
    gp_Trsf rotTrsf;
    rotTrsf.SetRotation(xAxis, a * M_PI / 180.0);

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
        Quantity_NameOfColor color = laserOn ? Quantity_NOC_RED : Quantity_NOC_GRAY50;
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
