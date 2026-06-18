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

        // Convert CLPoints to 3D points — skip rapid segments
        std::vector<gp_Pnt> pts;
        pts.reserve(path.points.size());
        for (const auto& cl : path.points) {
            if (cl.pointType == CLPoint::Rapid) continue;  // skip rapids
            Vec2 uv{cl.x, cl.a / 360.0 * perimeter};
            Vec3 p3d = mapper->to3D(uv);
            pts.push_back(gp_Pnt(p3d.x, p3d.y, p3d.z));
        }

        if (pts.size() < 2) continue;

        // Build wire
        BRepBuilderAPI_MakeWire wireBuilder;
        bool validWire = true;
        for (size_t i = 1; i < pts.size(); i++) {
            if (pts[i].Distance(pts[i-1]) < 1e-6) continue;
            TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(pts[i-1], pts[i]);
            wireBuilder.Add(edge);
            if (!wireBuilder.IsDone()) { validWire = false; break; }
        }

        if (!validWire || !wireBuilder.IsDone()) continue;

        Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());

        // Color by first point type
        Quantity_NameOfColor color = Quantity_NOC_RED;
        if (!path.points.empty()) {
            switch (path.points[0].pointType) {
                case CLPoint::Rapid:   color = Quantity_NOC_GRAY50; break;
                case CLPoint::Pierce:  color = Quantity_NOC_GREEN; break;
                case CLPoint::LeadIn:  color = Quantity_NOC_YELLOW; break;
                case CLPoint::Cut:     color = Quantity_NOC_RED; break;
                case CLPoint::LeadOut: color = Quantity_NOC_ORANGE; break;
                case CLPoint::Engrave: color = Quantity_NOC_CYAN1; break;
            }
        }

        aisWire->SetColor(color);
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
