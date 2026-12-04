#include "TubeViewerWidget.h"
#include "ViewPathScene.h"
#ifdef LTC_HAS_OCCT
#include <Image_AlienPixMap.hxx>
#include <TCollection_AsciiString.hxx>
#endif

#ifdef LTC_HAS_OCCT
#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <AIS_Trihedron.hxx>
#include <Geom_Axis2Placement.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Aspect_GradientFillMethod.hxx>
#include <Aspect_Handle.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepAlgoAPI_Section.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <OpenGl_Caps.hxx>
#include <OpenGl_Context.hxx>
#include <IGESControl_Reader.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Quantity_Color.hxx>
#include <STEPControl_Reader.hxx>
#include <SelectMgr_EntityOwner.hxx>
#include <SelectMgr_ViewerSelector.hxx>
#include <StdSelect_ViewerSelector3d.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <WNT_Window.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <TopoDS_Wire.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <gp_Trsf.hxx>
#include <gp_Ax1.hxx>
#include <BRep_Builder.hxx>
#include <BRepTools.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <TopoDS_Compound.hxx>
#include <Standard_Failure.hxx>
#endif

#include <core/tolerances.h>
#include <core/cam_surface.h>
#include <algorithm>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/IStepReader.h>
#include <import/StepImportStage.h>
#include <QFile>
#include <QTemporaryDir>
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctSectionWires.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QMenu>
#include <QContextMenuEvent>
#include <QFont>
#include <QLabel>
#include <QJsonArray>
#include <QKeyEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QActionGroup>
#include <QLocale>
#include <QSurfaceFormat>
#include <QPointer>
#include <cmath>
#include <tuple>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

void configureSafeViewportSurfaceFormat() {
    QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    // Native OCCT WNT_Window manages its own WGL pixel format; forcing samples=0 on Qt
    // prevents WGL/iGPU multi-sample FBO teardown crashes (0xc0000005 in ig9icd64.dll).
    fmt.setSamples(0);
    QSurfaceFormat::setDefaultFormat(fmt);
}

#ifdef LTC_HAS_OCCT
namespace {
std::pair<Handle(Aspect_DisplayConnection), Handle(OpenGl_GraphicDriver)> sharedOcctGraphicDriver() {
    static Handle(Aspect_DisplayConnection) sDisplay;
    static Handle(OpenGl_GraphicDriver) sDriver;
    if (sDriver.IsNull()) {
        sDisplay = new Aspect_DisplayConnection();
        sDriver = new OpenGl_GraphicDriver(sDisplay, Standard_False);
        sDriver->ChangeOptions().buffersNoSwap = Standard_False;
        const QByteArray safeEnv = qgetenv("LTC_SAFE_IGPU_GL").trimmed().toLower();
        if (safeEnv == "1" || safeEnv == "true" || safeEnv == "on") {
            sDriver->ChangeOptions().contextCompatible = Standard_True;
        }
        sDriver->InitContext();
    }
    return {sDisplay, sDriver};
}

bool isIntelLegacyIgpuDriver(const Handle(OpenGl_GraphicDriver) &driver) {
    const QByteArray safeEnv = qgetenv("LTC_SAFE_IGPU_GL").trimmed().toLower();
    if (safeEnv == "1" || safeEnv == "true" || safeEnv == "on") return true;
    if (driver.IsNull()) return false;
    const Handle(OpenGl_Context) &ctx = driver->GetSharedContext();
    if (ctx.IsNull()) return false;
    TColStd_IndexedDataMapOfStringString dict;
    ctx->DiagnosticInformation(dict, Graphic3d_DiagnosticInfo_Basic);
    for (TColStd_IndexedDataMapOfStringString::Iterator it(dict); it.More(); it.Next()) {
        const QString val = QString::fromUtf8(it.Value().ToCString());
        if (val.contains(QStringLiteral("Intel(R) HD Graphics"), Qt::CaseInsensitive) ||
            val.contains(QStringLiteral("Intel(R) UHD Graphics"), Qt::CaseInsensitive) ||
            val.contains(QStringLiteral("ig9icd64"), Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}
} // namespace
#endif

class TubeViewerWidget::Impl {
public:
    TubeViewerWidget *owner = nullptr;
    QPointer<QWidget> watchedTopWindow;
    bool pendingResize = false;
    bool pendingFitAll = false;
    bool pendingSmartFit = false;
    int simDynamicShapeAllocCount = 0;
    std::tuple<std::size_t, std::size_t, double, double, double> lastTrailGeomKey{0, 0, 0.0, 0.0, 0.0};
    std::tuple<std::size_t, std::size_t, double, double, double> lastTravelGeomKey{0, 0, 0.0, 0.0, 0.0};
    bool simTravelDisplayed = false;
    bool simCollisionRingDisplayed = false;

    bool canRenderWindowSurface() const {
        if (!owner || !owner->isVisible()) return false;
        if (owner->width() < 2 || owner->height() < 2) return false;
        if (const QWidget *top = owner->window()) {
            if (top->isMinimized() || (top->windowState() & Qt::WindowMinimized) ||
                top->width() < 2 || top->height() < 2) {
                return false;
            }
        }
        return true;
    }

#ifdef LTC_HAS_OCCT
    bool safeMustBeResized() {
        if (!initialized || view.IsNull()) return false;
        if (!canRenderWindowSurface()) {
            pendingResize = true;
            return false;
        }
        pendingResize = false;
        view->MustBeResized();
        return true;
    }

    void safeRedraw() {
        if (!initialized || view.IsNull()) return;
        if (!canRenderWindowSurface()) {
            pendingResize = true;
            return;
        }
        if (pendingResize) {
            pendingResize = false;
            view->MustBeResized();
        }
        if (pendingSmartFit) {
            pendingSmartFit = false;
            if (!smartFitBounds.IsVoid()) {
                view->FitAll(smartFitBounds, 0.10, Standard_False);
            } else {
                view->FitAll(0.10, Standard_False);
            }
        }
        if (pendingFitAll) {
            pendingFitAll = false;
            if (!resultBounds.IsVoid()) view->FitAll(resultBounds, 0.20, Standard_False);
            else view->FitAll(0.05, Standard_False);
            const int topInset = resultBounds.IsVoid() ? 36 : 70;
            constexpr int bottomInset = 105;
            const int usableHeight = std::max(1, owner->height() - topInset - bottomInset);
            auto camera = view->Camera();
            camera->SetScale(camera->Scale() * owner->height() / usableHeight);
            view->Pan(0, (bottomInset - topInset) / 2);
        }
        view->Redraw();
    }

    void applyViewportBackground() {
        if (!initialized || view.IsNull()) return;
        if (useCustomSolidBg || !viewportGradientEnabled || bgPreset == ViewportBgPreset::ClassicBlack) {
            view->SetBgGradientStyle(Aspect_GFM_NONE, Standard_False);
            const QColor solid = useCustomSolidBg ? backgroundColor : QColor(Qt::black);
            view->SetBackgroundColor(Quantity_Color(
                solid.redF(), solid.greenF(), solid.blueF(), Quantity_TOC_sRGB));
        } else if (bgPreset == ViewportBgPreset::IceSteelLight) {
            view->SetBgGradientColors(
                Quantity_Color(0xB8 / 255.0, 0xC7 / 255.0, 0xD9 / 255.0, Quantity_TOC_sRGB),
                Quantity_Color(0xE2 / 255.0, 0xE8 / 255.0, 0xF0 / 255.0, Quantity_TOC_sRGB),
                Aspect_GFM_VER, Standard_False);
        } else if (bgPreset == ViewportBgPreset::SteelHorizon) {
            view->SetBgGradientColors(
                Quantity_Color(0x2B / 255.0, 0x3D / 255.0, 0x54 / 255.0, Quantity_TOC_sRGB),
                Quantity_Color(0x4B / 255.0, 0x62 / 255.0, 0x7E / 255.0, Quantity_TOC_sRGB),
                Aspect_GFM_VER, Standard_False);
        } else {
            view->SetBgGradientColors(
                Quantity_Color(0x33 / 255.0, 0x41 / 255.0, 0x55 / 255.0, Quantity_TOC_sRGB),
                Quantity_Color(0x52 / 255.0, 0x63 / 255.0, 0x7A / 255.0, Quantity_TOC_sRGB),
                Aspect_GFM_VER, Standard_False);
        }
        if (isLightViewport()) {
            view->ZBufferTriedronSetup(
                Quantity_Color(0.86, 0.15, 0.15, Quantity_TOC_sRGB),
                Quantity_Color(0.08, 0.50, 0.24, Quantity_TOC_sRGB),
                Quantity_Color(0.11, 0.31, 0.85, Quantity_TOC_sRGB),
                0.82, 0.05, 16);
            view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_GRAY15, 0.10, V3d_ZBUFFER);
        } else {
            view->ZBufferTriedronSetup(
                Quantity_Color(0.96, 0.25, 0.37, Quantity_TOC_sRGB),
                Quantity_Color(0.13, 0.80, 0.38, Quantity_TOC_sRGB),
                Quantity_Color(0.22, 0.74, 0.97, Quantity_TOC_sRGB),
                0.82, 0.05, 16);
            view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_SNOW, 0.10, V3d_ZBUFFER);
        }
    }

    Quantity_Color adaptWireColor(const Quantity_Color &raw, bool rawReference = false) const {
        if (!isLightViewport()) return raw;
        Standard_Real r = 0.0, g = 0.0, b = 0.0;
        raw.Values(r, g, b, Quantity_TOC_sRGB);
        if (rawReference || (r > 0.90 && g > 0.90 && b > 0.90)) {
            return Quantity_Color(0.200, 0.255, 0.333, Quantity_TOC_sRGB); // #334155 Slate-Charcoal
        }
        if (r > 0.82 && g > 0.72 && b < 0.32) {
            return Quantity_Color(0.706, 0.325, 0.035, Quantity_TOC_sRGB); // #B45309 Deep Industrial Amber
        }
        if (r < 0.22 && g > 0.70 && b > 0.78) {
            return Quantity_Color(0.012, 0.412, 0.631, Quantity_TOC_sRGB); // #0369A1 Deep Cerulean Cyan
        }
        if (r < 0.25 && g > 0.78 && b < 0.30) {
            return Quantity_Color(0.016, 0.471, 0.341, Quantity_TOC_sRGB); // #047857 Crisp Emerald Cut Green
        }
        if (r > 0.88 && g < 0.35 && b < 0.35) {
            return Quantity_Color(0.863, 0.149, 0.149, Quantity_TOC_sRGB); // #DC2626 Rich Crimson Lead
        }
        if (r > 0.88 && g >= 0.45 && g <= 0.74 && b < 0.35) {
            return Quantity_Color(0.761, 0.255, 0.047, Quantity_TOC_sRGB); // #C2410C Burnt Orange Microjoint
        }
        const double lum = 0.299 * r + 0.587 * g + 0.114 * b;
        if (lum > 0.70) {
            return Quantity_Color(r * 0.56, g * 0.56, b * 0.56, Quantity_TOC_sRGB);
        }
        return raw;
    }

    Quantity_Color baseTubeBodyColor() const {
        return isLightViewport()
            ? Quantity_Color(0.49, 0.61, 0.76, Quantity_TOC_sRGB)
            : Quantity_Color(kTubeColor);
    }

    void applyCadFaceEdges(const Handle(AIS_Shape) &ais, double width = 1.15) const {
        if (ais.IsNull()) return;
        ais->Attributes()->SetFaceBoundaryDraw(Standard_True);
        const Quantity_Color edgeCol = isLightViewport()
            ? Quantity_Color(0.20, 0.27, 0.36, Quantity_TOC_sRGB)
            : Quantity_Color(0.10, 0.14, 0.20, Quantity_TOC_sRGB);
        ais->Attributes()->SetFaceBoundaryAspect(
            new Prs3d_LineAspect(edgeCol, Aspect_TOL_SOLID, width));
    }
#endif
    ViewportBgPreset bgPreset = ViewportBgPreset::IceSteelLight;
    ViewportBgPreset lastGradientPreset = ViewportBgPreset::IceSteelLight;
    bool viewportGradientEnabled = true;
    bool useCustomSolidBg = false;
    bool showChuckDeadZone = true;
    double activeDeadZoneMm = 0.0;
    QColor backgroundColor = QColor("#DCE5F0");

    bool isLightViewport() const {
        if (useCustomSolidBg) return backgroundColor.lightness() > 140;
        return viewportGradientEnabled && bgPreset == ViewportBgPreset::IceSteelLight;
    }

    QString badgeBgHex() const {
        if (useCustomSolidBg) return backgroundColor.name();
        if (!viewportGradientEnabled || bgPreset == ViewportBgPreset::ClassicBlack) return QStringLiteral("#000000");
        switch (bgPreset) {
            case ViewportBgPreset::IceSteelLight: return QStringLiteral("#DCE5F0");
            case ViewportBgPreset::SteelHorizon:  return QStringLiteral("#364B65");
            case ViewportBgPreset::SoftSlate:     return QStringLiteral("#3E4F65");
            case ViewportBgPreset::ClassicBlack:  return QStringLiteral("#000000");
        }
        return QStringLiteral("#DCE5F0");
    }
    ViewInventory viewInventory;
    std::shared_ptr<const CamPathScene> viewScene;
    std::map<QString,bool> viewFlags;
    int sectionEdgeCount=0;
    int travelLinkCount=0,placedPathCount=0;
    QString placedSceneKey;
    QString viewToken;
    QString craftPickContext;
    bool craftPickAvailable=false;
    CraftPickMode craftPickMode=CraftPickMode::None;
    QFrame *craftPickStrip=nullptr;
    QLabel *craftPickText=nullptr,*craftPickWidthLabel=nullptr,*craftPickUnit=nullptr;
    QLineEdit *craftPickWidth=nullptr;
    QCheckBox *craftPickMoveStart=nullptr;
    std::optional<Vec3> twoPointFirstPick;
    std::optional<ContourRef> twoPointFirstRef;
    std::optional<Vec3> lastWrapHoverPoint;
    QMenu *craftPickContextMenu=nullptr;
    TubeProfile currentProfile;
    bool measureAvailable=false,measuring=false,axialRotation=false;
    bool mergePicking=false;
    std::optional<Vec3> measureStart;
    std::optional<ViewMeasurement> measurement;
    QLabel* measureTip=nullptr;
    QLabel* measureNote=nullptr;
    QLabel* layoutInfo=nullptr;
#ifdef LTC_HAS_OCCT
    std::vector<Handle(AIS_Shape)> viewOverlays;
    Handle(AIS_Shape) measureWire;
    Handle(AIS_Shape) wrapPreviewWire;
    Handle(Aspect_DisplayConnection) displayConnection;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(AIS_InteractiveContext) context;
    Handle(V3d_View) view;
    Handle(AIS_Shape) tubeShape;
    struct PlacementBody { Handle(AIS_Shape) shape; QString id; Quantity_Color color; };
    std::vector<PlacementBody> resultBodies;
    std::map<int,QString> resultFeaturePlacement;
    std::map<int,QString> resultFeatureContour;
    Bnd_Box resultBounds;
    std::vector<Handle(AIS_Shape)> toolpathShapes;
    // Màu chức năng gốc của từng wire, song song 1-1 với toolpathShapes. Cần lưu
    // vì khi chọn ta sơn wire thành xanh dương, sau đó không còn đường nào lấy lại
    // được green (cut) / cyan (lead-in) / vàng (lead-out) từ chính shape.
    std::vector<Quantity_Color> toolpathBaseColors;
    // Serial number vẽ bằng QLabel overlay thay vì AIS_TextLabel.
    //
    // Lý do: số là thông tin ĐỌC, ba yêu cầu của nó đều thuộc không gian màn hình —
    // cỡ chữ không đổi theo zoom, lệch khỏi biên dạng một khoảng cố định tính bằng
    // pixel, và ẩn khi lỗ quay ra mặt xa. Một nhãn 3D không diễn đạt được: lệch 4mm
    // trong 3D thành 40px khi zoom vào và 0.4px khi zoom ra.
    //
    // Neo vẫn là điểm 3D trên mặt ống; mỗi lần vẽ thì chiếu ra pixel bằng
    // V3d_View::Convert() rồi move() widget tới đó.
    struct SerialLabel {
        gp_Pnt   anchor;     // điểm 3D trên mặt ống, tại tâm biên dạng
        gp_Dir   outward;    // pháp tuyến hướng ra — dùng để quyết định ẩn/hiện
        QLabel*  widget = nullptr;
        int      featureId = -1;
        bool     selected = false;
        bool     resultLabel = false;
        bool     yellowSublabel = false;
        int      resultOrdinal = 0;
        QString  customResultText;
        std::optional<ContourRef> contour;
        std::vector<SurfaceValue> surfaceAnchors;
    };
    std::vector<SerialLabel> serialLabels;
    struct PathStart {gp_Pnt anchor; QLabel *widget;};
    std::vector<PathStart> pathStarts;
    // featureId → mọi index trong toolpathShapes thuộc feature đó. Phải là vector
    // vì displayToolpath() tách mỗi feature thành nhiều wire theo màu
    // (cut/lead-in/lead-out), nên map 1-1 không đủ để chọn hay highlight.
    std::map<int, std::vector<int>> featureIdToShapeIdx;
    std::map<ContourRef, std::vector<int>> camContourToShapeIdx;
    struct CamWire {
        ContourRef contour;
        CamPathRole role;
        bool rawReference, pickable;
        Aspect_TypeOfLine baseStyle;
        Vec3 first, last;
        std::string viewKey;
    };
    std::map<int, CamWire> camWires;
    QString camPartId;
    std::set<int> highlightedFeatureIds;     // Task 2.2: Multi-select highlight
    Handle(AIS_Shape) laserMarker;
    Handle(AIS_Shape) simHeadShape;
    Handle(AIS_Shape) simWhiteTrailShape;
    Handle(AIS_Shape) simTravelShape;
    Handle(AIS_Shape) simCollisionRingShape;
    Handle(AIS_Trihedron) originAxes;
    Handle(AIS_Shape) chuckShape;
    Handle(AIS_Shape) deadZoneShape;
    std::vector<Handle(AIS_Shape)> bendExclusionShapes;
    Handle(AIS_Shape) smartPreviewCutter;
    std::vector<Handle(AIS_Shape)> smartMarkWires;
    Bnd_Box smartFitBounds;
#endif
    QLabel *simCollisionBanner = nullptr;
    bool simActive = false;
    double simChuckDeg = 0.0;
    QString simHeadModel = QStringLiteral("BC.BM03E.1002");
    CuttingHeadPreset activeHeadPreset = builtinCuttingHeadPresets().front();
    CuttingHeadPreset builtSimHeadPreset{};
    bool simHeadUsing3DFile = false;
    CircleExpressionMode circleExprMode = CircleExpressionMode::Diameter;
    SystemUnitMode systemUnitMode = SystemUnitMode::Metric;
    std::optional<double> lastNominalCornerRadiusMm;
    int simWhiteTrailCount = 0;
    int simTravelWireCount = 0;
    SimPose4Axis lastSimPose{};
    bool smartDrawMode = false;
    bool smartHasBaseSolid = false;
    bool smartHasPendingCutter = false;
    int smartCommittedFeatureCount = 0;
    bool hasPendingSmartState = false;
    PartDrawSpec pendingSmartCommitted;
    std::optional<SmartDrawFeature> pendingSmartCutterSpec;
    bool pendingSmartHasSolid = false;
    bool smartCameraInitialized = false;
    std::vector<std::pair<double, double>> bendExclusionZones;
    double bendExclusionRadiusMm = 0.0;
    bool initialized = false;

    void clearBendExclusionShapes() {
#ifdef LTC_HAS_OCCT
        if (!context.IsNull()) {
            for (auto &s : bendExclusionShapes) {
                if (!s.IsNull()) context->Remove(s, Standard_False);
            }
        }
        bendExclusionShapes.clear();
#endif
    }

    void rebuildBendExclusionShapes(bool smartTkAxis) {
        clearBendExclusionShapes();
#ifdef LTC_HAS_OCCT
        if (!initialized || context.IsNull() || bendExclusionZones.empty() || bendExclusionRadiusMm <= 0.5) return;
        const double rBand = bendExclusionRadiusMm * 1.14;
        for (const auto &[s0, s1] : bendExclusionZones) {
            const double len = s1 - s0;
            if (len <= 1e-3) continue;
            const gp_Ax2 ax = smartTkAxis
                ? gp_Ax2(gp_Pnt(0.0, s0, 0.0), gp_Dir(0.0, 1.0, 0.0))
                : gp_Ax2(gp_Pnt(s0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
            TopoDS_Shape cyl = BRepPrimAPI_MakeCylinder(ax, rBand, len).Shape();
            Handle(AIS_Shape) ais = new AIS_Shape(cyl);
            ais->SetColor(Quantity_Color(0.92, 0.16, 0.20, Quantity_TOC_sRGB));
            ais->SetTransparency(0.62);
            ais->Attributes()->SetFaceBoundaryDraw(Standard_True);
            ais->Attributes()->SetFaceBoundaryAspect(
                new Prs3d_LineAspect(Quantity_Color(0.98, 0.35, 0.35, Quantity_TOC_sRGB), Aspect_TOL_DASH, 1.4));
            context->Display(ais, AIS_Shaded, -1, Standard_False);
            bendExclusionShapes.push_back(ais);
        }
#else
        (void)smartTkAxis;
#endif
    }
    QString resultId;
    bool resultManual = false;
    QPoint lastMousePos;
    QPoint pressPos;  // track press position for click detection
    bool rotating = false;
    bool panning = false;
    double seamAngleDeg = 0.0;

    // Task 1.1: Tube info overlay
    QLabel* tubeInfoLabel = nullptr;
    QLabel* camStatusLabel = nullptr;
    QPushButton* staleNestBtn = nullptr;
    QLabel* camLegend = nullptr;
    QFrame* floatingViewBar = nullptr;
    QFrame* floatingViewSep1 = nullptr;
    QFrame* floatingViewSep2 = nullptr;
    QToolButton* quickRapidBtn = nullptr;
    QToolButton* quickChuckBtn = nullptr;
    QToolButton* quickViewBgBtn = nullptr;
    QAction* bgPresetActions[4]{nullptr, nullptr, nullptr, nullptr};
    bool showTubeInfo = true;

    // Rendering mode: shaded tube body overlay. Mặc định BẬT như TubeKit — phải
    // thấy ống mới click được vào ống để chọn toàn bộ biên dạng.
    bool showTube = true;

    // Màu dùng cho MỌI thứ đang được chọn: wire của feature và cả thân ống.
    // DODGERBLUE1 chứ không BLUE1 — blue thuần quá tối trên nền viewport (0.08).
    static constexpr Quantity_NameOfColor kSelectedColor = Quantity_NOC_DODGERBLUE1;
    static constexpr Quantity_NameOfColor kTubeColor = Quantity_NOC_LIGHTSTEELBLUE;

    // Khoảng nhô của nhãn số ra ngoài mặt ống (mm). Đủ để không bị thân ống che
    // nhưng vẫn đọc ra là thuộc biên dạng nào.
    static constexpr double kLabelStandoff = 4.0;

    // Serial number — số thứ tự cắt cạnh mỗi biên dạng. Mặc định BẬT như TubeKit.
    bool showFeatureLabels = true;
    bool showPathStarts = true;

    // Khoảng số nhô lên phía trên tâm biên dạng, tính bằng PIXEL nên không đổi theo
    // zoom. Đủ để chữ không bao giờ chồng lên đường cắt.
    static constexpr int kLabelPixelOffset = 16;

    // Nền trong suốt để ô chữ không che biên dạng. Magenta khi chọn, khớp với chỉ
    // dấu selected của wire (nét đứt).
    // Dạng có selector "QLabel { ... }" — khai báo trần bị Qt bỏ qua nên nhãn rơi về
    // palette mặc định (chữ đen trên ô trắng). tubeInfoLabel trong file này cũng
    // dùng dạng có selector.
    // OCCT paints this native WGL surface without Qt background clearing; an opaque
    // background matching backgroundColor prevents glyph alpha-overdraw smearing at 30 FPS.
    static QString styleForSerial(bool selected, bool yellow = false,
                                  const QString &bgHex = QStringLiteral("#DCE5F0"),
                                  bool lightMode = true) {
        if (lightMode) {
            if (yellow)
                return QStringLiteral("QLabel { color: #B45309; background-color: %1; border: 1px solid #94A3B8; padding: 0px 3px; border-radius: 2px; font-weight: bold; }").arg(bgHex);
            if (selected)
                return QStringLiteral("QLabel { color: #A21CAF; background-color: #FAE8FF; border: 1px solid #C026D3; padding: 0px 3px; border-radius: 2px; font-weight: bold; }");
            return QStringLiteral("QLabel { color: #0F172A; background-color: %1; border: 1px solid #94A3B8; padding: 0px 3px; border-radius: 2px; font-weight: 600; }").arg(bgHex);
        }
        if (yellow)
            return QStringLiteral("QLabel { color: #ffd800; background-color: %1; padding: 0px 2px; border-radius: 2px; font-weight: bold; }").arg(bgHex);
        if (selected)
            return QStringLiteral("QLabel { color: #ff5aff; background-color: %1; padding: 0px 2px; border-radius: 2px; font-weight: bold; }").arg(bgHex);
        return QStringLiteral("QLabel { color: #ffffff; background-color: %1; padding: 0px 2px; border-radius: 2px; }").arg(bgHex);
    }

    QString serialStyle(bool selected, bool yellow = false) const {
        return styleForSerial(selected, yellow, badgeBgHex(), isLightViewport());
    }

    QString pathStartStyle() const {
        return isLightViewport()
            ? QStringLiteral("QLabel {background:#FFFFFF;border:1px solid #0F172A;}")
            : QStringLiteral("QLabel {background:white;border:1px solid #222;}");
    }

    void applyHudThemeStyles() {
        const bool light = isLightViewport();
        if (floatingViewBar) {
            floatingViewBar->setStyleSheet(light
                ? QStringLiteral(
                    "QFrame#floatingViewBar { background:#F8FAFC; border:1px solid #94A3B8; border-radius:0px; }"
                    "QToolButton { background:transparent; color:#1E293B; border:1px solid transparent; "
                    "border-radius:4px; padding:2px 7px; font:600 10px 'Segoe UI'; }"
                    "QToolButton:hover { background:#E2E8F0; border-color:#94A3B8; color:#0F172A; }"
                    "QToolButton:checked { background:#2563EB; border-color:#1D4ED8; color:#FFFFFF; }"
                    "QToolButton::menu-indicator { image:none; width:0; height:0; }")
                : QStringLiteral(
                    "QFrame#floatingViewBar { background:#0F172A; border:1px solid #334155; border-radius:0px; }"
                    "QToolButton { background:transparent; color:#E2E8F0; border:1px solid transparent; "
                    "border-radius:4px; padding:2px 7px; font:600 10px 'Segoe UI'; }"
                    "QToolButton:hover { background:#1E293B; border-color:#475569; color:#FFFFFF; }"
                    "QToolButton:checked { background:#1D4ED8; border-color:#3B82F6; color:#FFFFFF; }"
                    "QToolButton::menu-indicator { image:none; width:0; height:0; }"));
        }
        const QString sepCss = light ? QStringLiteral("background:#CBD5E1;border:0;")
                                     : QStringLiteral("background:#334155;border:0;");
        if (floatingViewSep1) floatingViewSep1->setStyleSheet(sepCss);
        if (floatingViewSep2) floatingViewSep2->setStyleSheet(sepCss);

        if (tubeInfoLabel) {
            tubeInfoLabel->setStyleSheet(light
                ? QStringLiteral(
                    "QLabel { color:#0F172A; background-color:#F8FAFC; border:1px solid #94A3B8; "
                    "padding:5px 9px; font:600 11px 'Segoe UI'; border-radius:0px; }")
                : QStringLiteral(
                    "QLabel { color:#F8FAFC; background-color:#0F172A; border:1px solid #334155; "
                    "padding:5px 9px; font:11px 'Segoe UI'; border-radius:0px; }"));
        }
        if (camLegend) {
            camLegend->setStyleSheet(light
                ? QStringLiteral("QLabel {color:#1E293B;background:#F8FAFC;border:1px solid #94A3B8;border-radius:0px;padding:2px 8px;font:600 10px 'Segoe UI';}")
                : QStringLiteral("QLabel {color:#CBD5E1;background:#0F172A;border:1px solid #334155;border-radius:0px;padding:2px 8px;font-size:10px;}"));
            camLegend->setText(light
                ? QStringLiteral("<span style='color:#047857'>■</span> Layer &nbsp; "
                                 "<span style='color:#DC2626'>■</span> Lead &nbsp; "
                                 "<span style='color:#C2410C'>■</span> Microjoint")
                : QStringLiteral("<span style='color:#22C55E'>■</span> Layer &nbsp; "
                                 "<span style='color:#EF4444'>■</span> Lead &nbsp; "
                                 "<span style='color:#F59E0B'>■</span> Microjoint"));
        }
        if (camStatusLabel) {
            camStatusLabel->setStyleSheet(light
                ? QStringLiteral("QLabel { color:#78350F; background:#FEF3C7; border:1px solid #D97706; border-radius:4px; "
                                 "padding:4px 104px 4px 10px; font:600 11px 'Segoe UI'; }")
                : QStringLiteral("QLabel { color:#FDE68A; background:#451A03; border:1px solid #D97706; border-radius:4px; "
                                 "padding:4px 104px 4px 10px; font:600 11px 'Segoe UI'; }"));
        }
        if (layoutInfo) {
            layoutInfo->setStyleSheet(light
                ? QStringLiteral("QLabel{color:#0F172A;background:#F8FAFC;border:1px solid #94A3B8;border-radius:4px;padding:4px 8px;font:600 10px 'Segoe UI';}")
                : QStringLiteral("QLabel{color:white;background:#202020;padding:4px;}"));
        }
#ifdef LTC_HAS_OCCT
        for (auto &sl : serialLabels) {
            if (sl.widget) sl.widget->setStyleSheet(serialStyle(sl.selected, sl.yellowSublabel));
        }
        for (auto &st : pathStarts) {
            if (st.widget) st.widget->setStyleSheet(pathStartStyle());
        }
#endif
    }

    void clearWrapPreview() {
        lastWrapHoverPoint.reset();
#ifdef LTC_HAS_OCCT
        if (!context.IsNull() && !wrapPreviewWire.IsNull()) {
            context->Remove(wrapPreviewWire, Standard_False);
        }
        wrapPreviewWire.Nullify();
#endif
    }

    void applyFeatureLabelsVisibility() {
        // Ẩn/hiện thực sự do updateSerialLabelPositions() quyết định, vì nó còn phải
        // tính cả việc lỗ có đang ở mặt xa hay không.
        updateSerialLabelPositions();
    }

    // QLabel là con của widget nên Qt sẽ tự xoá khi widget chết, nhưng displayToolpath()
    // dựng lại nhãn mỗi lần Generate — không xoá tay thì nhãn cũ chồng lên nhãn mới.
    void clearSerialLabels() {
        for (auto& sl : serialLabels) delete sl.widget;
        serialLabels.clear();
    }
    void clearPathStarts() {
        for(auto &start:pathStarts)delete start.widget;
        pathStarts.clear();
    }
    void clearSmartPreview() {
        smartDrawMode = false;
        smartHasBaseSolid = false;
        smartHasPendingCutter = false;
        smartCommittedFeatureCount = 0;
        hasPendingSmartState = false;
#ifdef LTC_HAS_OCCT
        smartFitBounds.SetVoid();
        if (!context.IsNull() && !smartPreviewCutter.IsNull()) {
            context->Remove(smartPreviewCutter, Standard_False);
        }
        smartPreviewCutter.Nullify();
        if (!context.IsNull()) {
            for (auto &mw : smartMarkWires) {
                if (!mw.IsNull()) context->Remove(mw, Standard_False);
            }
        }
        smartMarkWires.clear();
#endif
    }

    // Neo trong 3D, vẽ trong 2D: chiếu điểm neo ra pixel rồi move() widget tới đó.
    void updateSerialLabelPositions() {
#ifdef LTC_HAS_OCCT
        if (view.IsNull()) return;
        const bool schematic=!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()&&qEnvironmentVariable("LTC_UI_REVIEW_SCENE")=="schematic";
        const gp_Dir viewDir = view->Camera()->Direction();  // từ camera hướng vào scene
        const double simRad = simActive ? (simChuckDeg * M_PI / 180.0) : 0.0;
        const double simC = std::cos(simRad), simS = std::sin(simRad);
        const auto rotPnt = [&](const gp_Pnt &p) {
            if (!simActive) return p;
            return gp_Pnt(p.X(), p.Y() * simC - p.Z() * simS, p.Y() * simS + p.Z() * simC);
        };
        const auto rotDir = [&](const gp_Dir &d) {
            if (!simActive) return d;
            return gp_Dir(d.X(), d.Y() * simC - d.Z() * simS, d.Y() * simS + d.Z() * simC);
        };
        for(auto &start:pathStarts) {
            if(schematic){start.widget->hide();continue;}
            const gp_Pnt rp = rotPnt(start.anchor);
            Standard_Integer x=0,y=0;view->Convert(rp.X(),rp.Y(),rp.Z(),x,y);
            start.widget->move(x-start.widget->width()/2,y-start.widget->height()/2);start.widget->setVisible(showPathStarts);
            if(showPathStarts)start.widget->raise();
        }

        for (auto& sl : serialLabels) {
            if (!sl.widget) continue;
            if(schematic){sl.widget->hide();continue;}
            if (!showFeatureLabels) { sl.widget->hide(); continue; }

            // A closed contour can start on the far side and still be visible.
            // Choose a real cut/engrave sample for the current camera; this is
            // presentation only and must never move the committed path entry.
            if (!sl.surfaceAnchors.empty()) {
                const auto best=std::min_element(sl.surfaceAnchors.begin(),sl.surfaceAnchors.end(),
                    [&](const auto& a,const auto& b) {
                        const auto facing=[&](const auto& n) {
                            const gp_Dir rn = rotDir(gp_Dir(n.x, n.y, n.z));
                            return rn.X()*viewDir.X()+rn.Y()*viewDir.Y()+rn.Z()*viewDir.Z();
                        };
                        return facing(a.normal)<facing(b.normal);
                    });
                sl.anchor=gp_Pnt(best->position.x,best->position.y,best->position.z);
                sl.outward=gp_Dir(best->normal.x,best->normal.y,best->normal.z);
            }

            const gp_Pnt projAnchor = rotPnt(sl.anchor);
            const gp_Dir projOutward = rotDir(sl.outward);
            const double facing=projOutward.Dot(viewDir);
            const bool backFacing=sl.contour ? facing > -0.15 : facing < 0.15;
            if (!sl.resultLabel && backFacing) { sl.widget->hide(); continue; }

            Standard_Integer xp = 0, yp = 0;
            view->Convert(projAnchor.X(), projAnchor.Y(), projAnchor.Z(), xp, yp);

            sl.widget->adjustSize();
            const QSize sz = sl.widget->size();
            sl.widget->move(xp - sz.width() / 2, yp - sz.height() - kLabelPixelOffset);
            sl.widget->show();
            sl.widget->raise();
        }
        if (simCollisionBanner && simCollisionBanner->isVisible()) {
            simCollisionBanner->raise();
        }
        if (floatingViewBar && floatingViewBar->isVisible()) {
            floatingViewBar->raise();
        }
        if (staleNestBtn && staleNestBtn->isVisible()) {
            staleNestBtn->raise();
        }
        // Scene labels are reprojected and raised on every repaint. Keep the
        // measurement instructions and values above them, including after picks
        // and camera repaint; raising only when the tooltip opens is insufficient.
        for(auto* surface:{measureNote,measureTip})
            if(surface&&surface->isVisible())surface->raise();
#endif
    }

    // Origin coordinate system — mặc định BẬT như TubeKit.
    bool showOriginAxes = true;

    void applyOriginAxesVisibility() {
#ifdef LTC_HAS_OCCT
        if (context.IsNull() || originAxes.IsNull()) return;
        // Selection mode -1 ở đây là CỐ Ý: bộ trục không được phép chọn, nếu không
        // nó chắn việc pick feature. Đừng đổi thành 0 — khác với wire trong
        // displayToolpath(), chỗ đó buộc phải là 0 mới chọn được.
        if (showOriginAxes) context->Display(originAxes, AIS_WireFrame, -1, Standard_False);
        else context->Erase(originAxes, Standard_False);
        safeRedraw();
#endif
    }

#ifdef LTC_HAS_OCCT
    // Shape vừa pick được → featureId, hoặc -1 nếu không thuộc feature nào.
    // Duyệt cả vector vì một feature gồm nhiều wire (tách theo màu).
    int featureIdForShape(const Handle(AIS_InteractiveObject)& detected) const {
        for (const auto& [fid, idxs] : featureIdToShapeIdx) {
            for (int idx : idxs) {
                if (idx >= 0 && idx < (int)toolpathShapes.size() &&
                    toolpathShapes[idx] == detected) {
                    return fid;
                }
            }
        }
        return -1;
    }
    std::optional<ContourRef> contourForShape(const Handle(AIS_InteractiveObject)& detected) const {
        for (const auto& [ref, indices] : camContourToShapeIdx)
            for (const auto index : indices)
                if (index >= 0 && index < static_cast<int>(toolpathShapes.size()) &&
                    toolpathShapes[index] == detected) return ref;
        return {};
    }
#endif

    // Selection look như TubeKit: biên dạng đổi NÉT (liền → đứt), thân ống đổi MÀU
    // (sang xanh dương, xem highlightFeatures). Hai kênh thị giác tách biệt cho hai
    // loại đối tượng — nếu sơn biên dạng cùng màu xanh với ống thì nó tan vào thân
    // ống và mất hẳn tương phản.
    //
    // Màu nét lấy từ toolpathBaseColors thay vì shape->Color() cho tất định: giữ
    // được nghĩa green (cut) / cyan (lead-in) / vàng (lead-out) khi đang chọn.
    // Nhãn số đổi trắng ↔ magenta làm chỉ dấu phụ.
    void setFeatureSelected(int featureId, bool selected) {
#ifdef LTC_HAS_OCCT
        if (context.IsNull()) return;

        auto it = featureIdToShapeIdx.find(featureId);
        if (it != featureIdToShapeIdx.end()) {
            for (int idx : it->second) {
                if (idx < 0 || idx >= (int)toolpathShapes.size()) continue;
                auto& shape = toolpathShapes[idx];
                if (shape.IsNull()) continue;
                const Quantity_Color baseCol = (idx < (int)toolpathBaseColors.size())
                    ? toolpathBaseColors[idx]
                    : Quantity_Color(Quantity_NOC_GREEN);
                const auto cwIt = camWires.find(idx);
                const bool rawRef = (cwIt != camWires.end() && cwIt->second.rawReference);
                const Quantity_Color col = adaptWireColor(baseCol, rawRef);
                Handle(Prs3d_LineAspect) aspect = new Prs3d_LineAspect(
                    col, selected ? Aspect_TOL_DASH : Aspect_TOL_SOLID, shape->Width());
                shape->Attributes()->SetWireAspect(aspect);
                context->Redisplay(shape, Standard_False);
            }
        }

        for (auto& sl : serialLabels) {
            if (sl.featureId != featureId || !sl.widget) continue;
            sl.selected = selected;
            sl.widget->setStyleSheet(serialStyle(selected, sl.yellowSublabel));
        }
#else
        (void)featureId;
        (void)selected;
#endif
    }

    // Apply the current rendering mode to the tube presentation. Erase (not
    // Remove) keeps the object in the context so re-enabling only needs Display.
    void applyTubeVisibility() {
#ifdef LTC_HAS_OCCT
        if (context.IsNull()) return;
        if (!tubeShape.IsNull()) {
            if (showTube) context->Display(tubeShape, AIS_Shaded, 0, Standard_False);
            else context->Erase(tubeShape, Standard_False);
        }
        for(const auto &body:resultBodies) {
            if(showTube && !resultManual) context->Display(body.shape,AIS_Shaded,body.id.isEmpty()?-1:0,Standard_False);
            else context->Erase(body.shape,Standard_False);
        }
        safeRedraw();
#endif
    }

    void refreshLiveSceneContrast() {
        applyHudThemeStyles();
#ifdef LTC_HAS_OCCT
        if (!initialized || context.IsNull() || view.IsNull()) return;
        for (int idx = 0; idx < static_cast<int>(toolpathShapes.size()); ++idx) {
            auto &shape = toolpathShapes[idx];
            if (shape.IsNull()) continue;
            const auto cwIt = camWires.find(idx);
            const bool rawRef = (cwIt != camWires.end() && cwIt->second.rawReference);
            const Quantity_Color baseCol = (idx < static_cast<int>(toolpathBaseColors.size()))
                ? toolpathBaseColors[idx]
                : Quantity_Color(Quantity_NOC_GREEN);
            Aspect_TypeOfLine curType = Aspect_TOL_SOLID;
            Standard_Real curWidth = shape->Width() > 0.0 ? shape->Width() : 2.5;
            if (!shape->Attributes()->WireAspect().IsNull()) {
                curType = shape->Attributes()->WireAspect()->Aspect()->Type();
                curWidth = shape->Attributes()->WireAspect()->Aspect()->Width();
            }
            const Quantity_Color dispCol = adaptWireColor(baseCol, rawRef);
            shape->SetColor(dispCol);
            shape->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispCol, curType, curWidth));
            context->Redisplay(shape, Standard_False);
        }
        if (!resultId.isEmpty() && resultId != QStringLiteral("unavailable") && owner) {
            std::vector<std::string> order;
            std::set<std::string> selected;
            for (const auto &id : owner->property("resultReviewOrder").toStringList())
                order.push_back(id.toStdString());
            for (const auto &id : owner->property("resultReviewSelection").toStringList())
                selected.insert(id.toStdString());
            if (!order.empty() || resultManual) {
                owner->showResultContourState(order, selected,
                                              owner->property("resultReviewActive").toString(),
                                              owner->property("resultReviewManual").toBool());
            }
        }
        if (!tubeShape.IsNull() && !smartDrawMode) {
            const bool allSelected = !featureIdToShapeIdx.empty() &&
                                     highlightedFeatureIds.size() >= featureIdToShapeIdx.size();
            tubeShape->SetColor(allSelected ? Quantity_Color(kSelectedColor) : baseTubeBodyColor());
            applyCadFaceEdges(tubeShape);
            context->Redisplay(tubeShape, Standard_False);
        }
        for (const auto &body : resultBodies) {
            if (!body.shape.IsNull()) {
                applyCadFaceEdges(body.shape, 1.05);
                context->Redisplay(body.shape, Standard_False);
            }
        }
        if (!simWhiteTrailShape.IsNull()) {
            const Quantity_Color trailCol = isLightViewport()
                ? Quantity_Color(0.06, 0.09, 0.16, Quantity_TOC_sRGB)
                : Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB);
            simWhiteTrailShape->Attributes()->SetWireAspect(
                new Prs3d_LineAspect(trailCol, Aspect_TOL_SOLID, 3.6));
            context->Redisplay(simWhiteTrailShape, Standard_False);
        }
        if (!simTravelShape.IsNull()) {
            const Quantity_Color travCol = isLightViewport()
                ? Quantity_Color(0.706, 0.325, 0.035, Quantity_TOC_sRGB)
                : Quantity_Color(1.0, 0.85, 0.15, Quantity_TOC_RGB);
            simTravelShape->Attributes()->SetWireAspect(
                new Prs3d_LineAspect(travCol, Aspect_TOL_DASH, 1.5));
            context->Redisplay(simTravelShape, Standard_False);
        }
        if (owner) {
            owner->refreshViewOverlays();
        }
#endif
    }
};

TubeViewerWidget::TubeViewerWidget(QWidget* parent)
    : QWidget(parent)
    , impl_(new Impl())
{
    impl_->owner = this;
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAutoFillBackground(false);
    setMinimumSize(320, 200);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    impl_->craftPickStrip=new QFrame(this);impl_->craftPickStrip->setObjectName("craftPickStrip");
    impl_->craftPickStrip->setStyleSheet("QFrame#craftPickStrip{background:#213b4b;border:1px solid #688797;} QLabel,QCheckBox{color:white;background:transparent;} QLineEdit{background:white;color:#173e67;} QPushButton{background:#f5f5f5;color:#173e67;padding:5px 9px;}");
    auto *pickLayout=new QHBoxLayout(impl_->craftPickStrip);pickLayout->setContentsMargins(10,5,10,5);
    impl_->craftPickText=new QLabel(impl_->craftPickStrip);impl_->craftPickText->setWordWrap(true);pickLayout->addWidget(impl_->craftPickText,1);
    impl_->craftPickWidthLabel=new QLabel("Width",impl_->craftPickStrip);pickLayout->addWidget(impl_->craftPickWidthLabel);
    impl_->craftPickWidth=new QLineEdit("2",impl_->craftPickStrip);impl_->craftPickWidth->setObjectName("craftPickJointWidth");impl_->craftPickWidth->setFixedWidth(44);pickLayout->addWidget(impl_->craftPickWidth);
    impl_->craftPickUnit=new QLabel("mm",impl_->craftPickStrip);pickLayout->addWidget(impl_->craftPickUnit);
    impl_->craftPickMoveStart=new QCheckBox("Auto move start",impl_->craftPickStrip);impl_->craftPickMoveStart->setObjectName("craftPickMoveStart");pickLayout->addWidget(impl_->craftPickMoveStart);
    auto *finishPick=new QPushButton("Finish",impl_->craftPickStrip);finishPick->setObjectName("craftPickFinish");pickLayout->addWidget(finishPick);
    connect(finishPick,&QPushButton::clicked,this,[this]{setCraftPickMode(CraftPickMode::None);});impl_->craftPickStrip->hide();
    impl_->measureTip=new QLabel(this);impl_->measureTip->setObjectName("viewMeasureTooltip");
    impl_->measureTip->setAttribute(Qt::WA_TransparentForMouseEvents);impl_->measureTip->setWordWrap(true);
    impl_->measureTip->setStyleSheet("QLabel{color:#173e67;background:white;border-radius:4px;padding:10px;}");
    impl_->measureTip->setGeometry(280,140,256,100);impl_->measureTip->hide();
    impl_->measureNote=new QLabel(this);impl_->measureNote->setObjectName("viewMeasureNote");
    impl_->measureNote->setAttribute(Qt::WA_TransparentForMouseEvents);
    impl_->measureNote->setStyleSheet("QLabel{color:white;background:#183a59;padding:7px 10px;}");
    impl_->measureNote->move(14,60);impl_->measureNote->hide();
    impl_->layoutInfo=new QLabel(this);impl_->layoutInfo->setObjectName("viewLayoutInfo");
    impl_->layoutInfo->setAttribute(Qt::WA_TransparentForMouseEvents);
    impl_->layoutInfo->setStyleSheet("QLabel{color:white;background:#202020;padding:4px;}");impl_->layoutInfo->move(15,60);impl_->layoutInfo->hide();
    impl_->camStatusLabel = new QLabel(this);
    impl_->camStatusLabel->setObjectName("camSceneStatus");
    impl_->camStatusLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    impl_->camStatusLabel->setStyleSheet(
        "QLabel { color:#FDE68A; background:#451A03; border:1px solid #D97706; border-radius:4px; "
        "padding:4px 104px 4px 10px; font:600 11px 'Segoe UI'; }");
    impl_->camStatusLabel->hide();
    impl_->staleNestBtn = new QPushButton(QStringLiteral("Auto Nest ▸"), this);
    impl_->staleNestBtn->setObjectName("staleNestButton");
    impl_->staleNestBtn->setCursor(Qt::PointingHandCursor);
    impl_->staleNestBtn->setStyleSheet(
        "QPushButton { background:#D97706; color:#FFFFFF; border:1px solid #F59E0B; border-radius:3px; "
        "padding:2px 8px; font:600 10px 'Segoe UI'; }"
        "QPushButton:hover { background:#B45309; }");
    impl_->staleNestBtn->hide();
    connect(impl_->staleNestBtn, &QPushButton::clicked, this, &TubeViewerWidget::autoNestRequested);

    impl_->camLegend = new QLabel(this);
    impl_->camLegend->setObjectName("camRoleLegend");
    impl_->camLegend->setAttribute(Qt::WA_TransparentForMouseEvents);
    impl_->camLegend->setStyleSheet("QLabel {color:#CBD5E1;background:#0F172A;border:1px solid #334155;border-radius:4px;padding:2px 8px;font-size:10px;}");
    impl_->camLegend->setText("<span style='color:#22C55E'>■</span> Layer &nbsp; "
                            "<span style='color:#EF4444'>■</span> Lead &nbsp; "
                            "<span style='color:#F59E0B'>■</span> Microjoint");
    impl_->camLegend->hide();
    impl_->simCollisionBanner = new QLabel(this);
    impl_->simCollisionBanner->setObjectName("simCollisionWarning");
    impl_->simCollisionBanner->setAttribute(Qt::WA_TransparentForMouseEvents);
    impl_->simCollisionBanner->setStyleSheet(
        "QLabel { color:#ffffff; background:#c62828; border:1px solid #ff8a80; "
        "padding:4px 10px; font:bold 11px 'Segoe UI'; border-radius:4px; }");
    impl_->simCollisionBanner->hide();

    // Task 1.1: Create tube info overlay label
    impl_->tubeInfoLabel = new QLabel(this);
    impl_->tubeInfoLabel->setObjectName("tubeInfoOverlay");
    impl_->tubeInfoLabel->setStyleSheet(
        "QLabel {"
        "  color: #F8FAFC;"
        "  background-color: #0F172A;"
        "  border: 1px solid #334155;"
        "  padding: 5px 9px;"
        "  font: 11px 'Segoe UI';"
        "  border-radius: 5px;"
        "}"
    );
    impl_->tubeInfoLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    impl_->tubeInfoLabel->move(10, 10);
    impl_->tubeInfoLabel->hide();  // Hidden until profile is set

    // Floating Quick-View & Rapid/Chuck Pill Bar (top-right HUD)
    impl_->floatingViewBar = new QFrame(this);
    impl_->floatingViewBar->setObjectName("floatingViewBar");
    impl_->floatingViewBar->setStyleSheet(
        "QFrame#floatingViewBar { background:#0F172A; border:1px solid #334155; border-radius:6px; }"
        "QToolButton { background:transparent; color:#E2E8F0; border:1px solid transparent; "
        "border-radius:4px; padding:2px 7px; font:600 10px 'Segoe UI'; }"
        "QToolButton:hover { background:#1E293B; border-color:#475569; color:#FFFFFF; }"
        "QToolButton:checked { background:#1D4ED8; border-color:#3B82F6; color:#FFFFFF; }");
    auto *fvLay = new QHBoxLayout(impl_->floatingViewBar);
    fvLay->setContentsMargins(5, 3, 5, 3);
    fvLay->setSpacing(3);
    auto makeQuickBtn = [this](const QString &objName, const QString &text, const QString &tip, bool checkable = false) {
        auto *b = new QToolButton(impl_->floatingViewBar);
        b->setObjectName(objName);
        b->setText(text);
        b->setToolTip(tip);
        b->setCheckable(checkable);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };
    auto *btnFit = makeQuickBtn("quickViewFit", "Fit", "Fit to window (F)");
    auto *btnIso = makeQuickBtn("quickViewIso", "Iso", "Isometric 3D view");
    auto *btnTop = makeQuickBtn("quickViewTop", "Top", "Top view");
    auto *btnFront = makeQuickBtn("quickViewFront", "Front", "Front section view");
    auto *btnRight = makeQuickBtn("quickViewRight", "Right", "Right side view");
    connect(btnFit, &QToolButton::clicked, this, &TubeViewerWidget::fitAll);
    connect(btnIso, &QToolButton::clicked, this, [this] { setTubeKitCamViewPreset("full"); });
    connect(btnTop, &QToolButton::clicked, this, [this] { setTubeKitCamViewPreset("top"); });
    connect(btnFront, &QToolButton::clicked, this, [this] { setTubeKitCamViewPreset("front"); });
    connect(btnRight, &QToolButton::clicked, this, [this] { setTubeKitCamViewPreset("right"); });
    fvLay->addWidget(btnFit);
    fvLay->addWidget(btnIso);
    fvLay->addWidget(btnTop);
    fvLay->addWidget(btnFront);
    fvLay->addWidget(btnRight);
    auto *sep = new QFrame(impl_->floatingViewBar);
    impl_->floatingViewSep1 = sep;
    sep->setFixedSize(1, 16);
    fvLay->addWidget(sep);
    impl_->quickRapidBtn = makeQuickBtn("quickViewRapid", "G0", "Toggle rapid G0 travel links", true);
    connect(impl_->quickRapidBtn, &QToolButton::toggled, this, [this](bool on) {
        setViewOverlay("travel", on);
        emit rapidOverlayToggled(on);
    });
    fvLay->addWidget(impl_->quickRapidBtn);
    impl_->quickChuckBtn = makeQuickBtn("quickViewChuck", "Chuck", "Toggle 3D tail chuck & dead-zone", true);
    impl_->quickChuckBtn->setChecked(true);
    connect(impl_->quickChuckBtn, &QToolButton::toggled, this, [this](bool on) {
        setShowChuckDeadZone(on);
        emit chuckDisplayToggled(on);
    });
    fvLay->addWidget(impl_->quickChuckBtn);
    impl_->floatingViewSep2 = new QFrame(impl_->floatingViewBar);
    impl_->floatingViewSep2->setFixedSize(1, 16);
    fvLay->addWidget(impl_->floatingViewSep2);
    impl_->quickViewBgBtn = makeQuickBtn("quickViewBg", QString::fromUtf8("Bg ▾"), "3D viewport background theme", false);
    impl_->quickViewBgBtn->setPopupMode(QToolButton::InstantPopup);
    auto *bgMenu = new QMenu(impl_->quickViewBgBtn);
    bgMenu->setObjectName("quickViewBgMenu");
    bgMenu->setStyleSheet(
        "QMenu { background:#FFFFFF; color:#0F172A; border:1px solid #94A3B8; padding:4px 0; font:11px 'Segoe UI'; }"
        "QMenu::item { padding:4px 18px 4px 26px; }"
        "QMenu::item:selected { background:#DBEAFE; color:#1E3A8A; }");
    auto *bgGrp = new QActionGroup(bgMenu);
    bgGrp->setExclusive(true);
    struct PresetDef { ViewportBgPreset p; const char *obj; QString label; };
    const PresetDef defs[4]{
        {ViewportBgPreset::IceSteelLight, "quickBgIceSteel", QString::fromUtf8("Ice-Steel Light (#B8C7D9 → #E2E8F0)")},
        {ViewportBgPreset::SteelHorizon,  "quickBgHorizon",  QString::fromUtf8("CAD Steel Horizon (#2B3D54 → #4B627E)")},
        {ViewportBgPreset::SoftSlate,     "quickBgSlate",    QString::fromUtf8("Soft Slate (#334155 → #52637A)")},
        {ViewportBgPreset::ClassicBlack,  "quickBgBlack",    QStringLiteral("Classic Black (#000000)")},
    };
    for (int i = 0; i < 4; ++i) {
        auto *act = bgMenu->addAction(defs[i].label);
        act->setObjectName(QString::fromLatin1(defs[i].obj));
        act->setCheckable(true);
        act->setChecked(i == 0);
        bgGrp->addAction(act);
        impl_->bgPresetActions[i] = act;
        const ViewportBgPreset preset = defs[i].p;
        connect(act, &QAction::triggered, this, [this, preset] { setViewportBgPreset(preset); });
    }
    impl_->quickViewBgBtn->setMenu(bgMenu);
    fvLay->addWidget(impl_->quickViewBgBtn);
    impl_->applyHudThemeStyles();
    impl_->floatingViewBar->adjustSize();
    impl_->floatingViewBar->show();
}

TubeViewerWidget::~TubeViewerWidget() {
    if (impl_ && impl_->watchedTopWindow) {
        impl_->watchedTopWindow->removeEventFilter(this);
    }
#ifdef LTC_HAS_OCCT
    if (impl_ && !impl_->view.IsNull()) {
        try {
            impl_->view->Remove();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
        impl_->view.Nullify();
    }
    if (impl_) {
        impl_->context.Nullify();
        impl_->viewer.Nullify();
        impl_->graphicDriver.Nullify();
        impl_->displayConnection.Nullify();
    }
#endif
    delete impl_;
}

bool TubeViewerWidget::eventFilter(QObject* watched, QEvent* event) {
    if (impl_ && watched == impl_->watchedTopWindow && event) {
        const QEvent::Type t = event->type();
        if (t == QEvent::WindowStateChange || t == QEvent::Hide || t == QEvent::Show || t == QEvent::Resize) {
            if (!impl_->canRenderWindowSurface()) {
                impl_->pendingResize = true;
            } else if (impl_->pendingResize) {
#ifdef LTC_HAS_OCCT
                try {
                    impl_->safeRedraw();
                    impl_->updateSerialLabelPositions();
                } catch (const Standard_Failure&) {
                } catch (...) {
                }
#endif
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

QPaintEngine* TubeViewerWidget::paintEngine() const {
    return nullptr;
}

void TubeViewerWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);

    if (QWidget *top = window(); top && top != this && impl_->watchedTopWindow != top) {
        if (impl_->watchedTopWindow) impl_->watchedTopWindow->removeEventFilter(this);
        impl_->watchedTopWindow = top;
        top->installEventFilter(this);
    }

#ifdef LTC_HAS_OCCT
    if (!impl_->initialized) {
        if (width() < 2 || height() < 2 || (window() && (window()->isMinimized() || (window()->windowState() & Qt::WindowMinimized)))) {
            impl_->pendingResize = true;
            return;
        }
        try {
            auto [sharedDisp, sharedDrv] = sharedOcctGraphicDriver();
            impl_->displayConnection = sharedDisp;
            impl_->graphicDriver = sharedDrv;
            impl_->viewer = new V3d_Viewer(impl_->graphicDriver);
            impl_->viewer->SetDefaultLights();
            impl_->viewer->SetLightOn();

            impl_->context = new AIS_InteractiveContext(impl_->viewer);
            impl_->context->SetAutomaticHilight(Standard_False);
            impl_->context->SetPixelTolerance(10);

            impl_->view = impl_->viewer->CreateView();

            auto windowHandle = reinterpret_cast<Aspect_Handle>(winId());
            Handle(WNT_Window) wntWindow = new WNT_Window(windowHandle);
            impl_->view->SetWindow(wntWindow);
            if (!wntWindow->IsMapped()) {
                wntWindow->Map();
            }
            if (isIntelLegacyIgpuDriver(impl_->graphicDriver)) {
                impl_->view->ChangeRenderingParams().NbMsaaSamples = 0;
            }

            impl_->initialized = true;
            impl_->applyViewportBackground();
            impl_->view->SetProj(-1.0, 1.0, 1.0);
            impl_->view->SetUp(0.0, 1.0, 0.0);
            impl_->pendingResize = false;
            if (impl_->hasPendingSmartState) {
                const PartDrawSpec specCopy = impl_->pendingSmartCommitted;
                const auto cutterCopy = impl_->pendingSmartCutterSpec;
                const bool hasSolidCopy = impl_->pendingSmartHasSolid;
                displaySmartDrawPreview(specCopy, cutterCopy, hasSolidCopy);
            }
        } catch (const Standard_Failure&) {
            impl_->initialized = false;
            impl_->view.Nullify();
            impl_->context.Nullify();
            impl_->viewer.Nullify();
            impl_->graphicDriver.Nullify();
        } catch (...) {
            impl_->initialized = false;
            impl_->view.Nullify();
            impl_->context.Nullify();
            impl_->viewer.Nullify();
            impl_->graphicDriver.Nullify();
        }
    } else if (impl_->pendingResize && impl_->canRenderWindowSurface()) {
        try {
            impl_->safeRedraw();
            impl_->updateSerialLabelPositions();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
}

void TubeViewerWidget::paintEvent(QPaintEvent*) {
    if (!isVisible()) return;
#ifdef LTC_HAS_OCCT
    if (impl_->initialized && !impl_->view.IsNull()) {
        if (!impl_->canRenderWindowSurface()) {
            impl_->pendingResize = true;
            return;
        }
        try {
            impl_->safeRedraw();
            // Số neo trong 3D nhưng vẽ bằng QLabel, nên phải chiếu lại mỗi lần vẽ —
            // đó là cách chúng bám theo ống khi xoay/zoom/pan.
            impl_->updateSerialLabelPositions();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
}

void TubeViewerWidget::setBackgroundColor(const QColor& color) {
    if (color == QColor(Qt::black) && impl_->viewportGradientEnabled) {
        setViewportBgPreset(impl_->lastGradientPreset);
        return;
    }
    impl_->useCustomSolidBg = true;
    impl_->backgroundColor = color;
    impl_->refreshLiveSceneContrast();
#ifdef LTC_HAS_OCCT
    if (impl_->initialized && !impl_->view.IsNull()) {
        try {
            impl_->applyViewportBackground();
            impl_->safeRedraw();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
    emit viewportPresetChanged(impl_->bgPreset, impl_->isLightViewport());
    update();
}

void TubeViewerWidget::setViewportBgPreset(ViewportBgPreset preset) {
    impl_->useCustomSolidBg = false;
    impl_->bgPreset = preset;
    if (preset != ViewportBgPreset::ClassicBlack) {
        impl_->lastGradientPreset = preset;
        impl_->viewportGradientEnabled = true;
    } else {
        impl_->viewportGradientEnabled = false;
    }
    impl_->backgroundColor = QColor(impl_->badgeBgHex());
    const int idx = static_cast<int>(preset);
    for (int i = 0; i < 4; ++i) {
        if (impl_->bgPresetActions[i]) {
            impl_->bgPresetActions[i]->blockSignals(true);
            impl_->bgPresetActions[i]->setChecked(i == idx);
            impl_->bgPresetActions[i]->blockSignals(false);
        }
    }
    impl_->refreshLiveSceneContrast();
#ifdef LTC_HAS_OCCT
    if (impl_->initialized && !impl_->view.IsNull()) {
        try {
            impl_->applyViewportBackground();
            impl_->safeRedraw();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
    emit viewportPresetChanged(impl_->bgPreset, impl_->isLightViewport());
    update();
}

ViewportBgPreset TubeViewerWidget::viewportBgPreset() const {
    return impl_->bgPreset;
}

bool TubeViewerWidget::isLightViewport() const {
    return impl_->isLightViewport();
}

void TubeViewerWidget::setViewportGradientEnabled(bool enabled) {
    if (enabled) {
        setViewportBgPreset(impl_->lastGradientPreset);
    } else {
        setViewportBgPreset(ViewportBgPreset::ClassicBlack);
    }
}

bool TubeViewerWidget::isViewportGradientEnabled() const {
    return impl_->viewportGradientEnabled;
}

void TubeViewerWidget::setShowChuckDeadZone(bool visible) {
    impl_->showChuckDeadZone = visible;
    if (impl_->quickChuckBtn && impl_->quickChuckBtn->isChecked() != visible) {
        impl_->quickChuckBtn->blockSignals(true);
        impl_->quickChuckBtn->setChecked(visible);
        impl_->quickChuckBtn->blockSignals(false);
    }
#ifdef LTC_HAS_OCCT
    if (!impl_->context.IsNull()) {
        if (!impl_->chuckShape.IsNull()) {
            if (visible) impl_->context->Display(impl_->chuckShape, AIS_Shaded, -1, Standard_False);
            else impl_->context->Erase(impl_->chuckShape, Standard_False);
        }
        if (!impl_->deadZoneShape.IsNull()) {
            if (visible) impl_->context->Display(impl_->deadZoneShape, AIS_Shaded, -1, Standard_False);
            else impl_->context->Erase(impl_->deadZoneShape, Standard_False);
        }
        impl_->safeRedraw();
    }
#endif
    update();
}

bool TubeViewerWidget::showChuckDeadZone() const {
    return impl_->showChuckDeadZone;
}

void TubeViewerWidget::setBendExclusionZones(const std::vector<std::pair<double, double>> &zones, double tubeRadiusMm) {
    impl_->bendExclusionZones = zones;
    impl_->bendExclusionRadiusMm = tubeRadiusMm;
    impl_->rebuildBendExclusionShapes(impl_->smartDrawMode);
#ifdef LTC_HAS_OCCT
    if (isVisible() && !impl_->view.IsNull()) impl_->safeRedraw();
#endif
    update();
}

const std::vector<std::pair<double, double>> &TubeViewerWidget::bendExclusionZones() const {
    return impl_->bendExclusionZones;
}

double TubeViewerWidget::bendExclusionRadiusMm() const {
    return impl_->bendExclusionRadiusMm;
}

void TubeViewerWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (impl_->floatingViewBar) {
        impl_->floatingViewBar->adjustSize();
        impl_->floatingViewBar->move(qMax(12, width() - impl_->floatingViewBar->width() - 12), 10);
        impl_->floatingViewBar->raise();
    }
    layoutViewCaptions();
    impl_->measureTip->move(qMax(8,qMin(280,width()-impl_->measureTip->width()-8)),
                            qMax(32,qMin(140,height()-impl_->measureTip->height()-8)));
    impl_->camStatusLabel->setGeometry(20, height()-92, qMax(1,width()-40), 28);
    if (impl_->staleNestBtn) {
        impl_->staleNestBtn->setGeometry(qMax(24, width() - 114), height() - 89, 88, 22);
    }
    impl_->camLegend->setGeometry(qMax(0,width()-270), height()-122, 255, 24);
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized && isVisible() && impl_->canRenderWindowSurface()) {
        QShowEvent syntheticShow;
        showEvent(&syntheticShow);
        return;
    }
    if (impl_->initialized && !impl_->view.IsNull()) {
        try {
            impl_->safeMustBeResized();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
}

void TubeViewerWidget::mousePressEvent(QMouseEvent* event) {
    setFocus(Qt::MouseFocusReason);
    impl_->lastMousePos = event->pos();
    impl_->pressPos = event->pos();
    if(impl_->craftPickMode!=CraftPickMode::None && event->button()!=Qt::MiddleButton) {
        return;
    }
    if(impl_->measuring)return;
    impl_->axialRotation=false;
    if (event->button() == Qt::LeftButton) {
        impl_->rotating = true;
#ifdef LTC_HAS_OCCT
        if (!impl_->view.IsNull()) {
            impl_->view->StartRotation(event->pos().x(), event->pos().y());
        }
#endif
    } else if (event->button() == Qt::MiddleButton) {
        if(event->modifiers()&Qt::ControlModifier)impl_->panning=true;
        else if(event->modifiers()&Qt::ShiftModifier)impl_->axialRotation=true;
        else {
            impl_->rotating=true;
#ifdef LTC_HAS_OCCT
            if(!impl_->view.IsNull())impl_->view->StartRotation(event->pos().x(),event->pos().y());
#endif
        }
    }
}

void TubeViewerWidget::mouseMoveEvent(QMouseEvent* event) {
#ifdef LTC_HAS_OCCT
    if (impl_->view.IsNull()) return;
    if(impl_->measuring){if(const auto p=pickViewPoint(event->pos()))updateMeasurePreview(*p);return;}
    if(impl_->axialRotation) {
        gp_Trsf rotation;rotation.SetRotation(gp_Ax1(impl_->view->Camera()->Center(),gp_Dir(1,0,0)),(event->pos().x()-impl_->lastMousePos.x())*.01);
        impl_->view->Camera()->Transform(rotation);impl_->lastMousePos=event->pos();impl_->safeRedraw();update();
    } else if (impl_->rotating) {
        impl_->view->Rotation(event->pos().x(), event->pos().y());
        update();
    } else if (impl_->panning) {
        int dx = event->pos().x() - impl_->lastMousePos.x();
        int dy = event->pos().y() - impl_->lastMousePos.y();
        impl_->view->Pan(dx, -dy);
        impl_->lastMousePos = event->pos();
        update();
    } else if (impl_->craftPickMode == CraftPickMode::WrappingLinePick && impl_->twoPointFirstPick) {
        if (const auto p = pickViewPoint(event->pos())) {
            impl_->lastWrapHoverPoint = *p;
            updateWrapPreview(*p, (event->modifiers() & Qt::ShiftModifier) != 0);
        } else if (impl_->lastWrapHoverPoint) {
            impl_->clearWrapPreview();
            impl_->safeRedraw();
            update();
        }
    }
#endif
}

void TubeViewerWidget::mouseReleaseEvent(QMouseEvent* event) {
    // Detect click (not drag) — small movement threshold
    bool isClick = (event->pos() - impl_->pressPos).manhattanLength() < 5;
    if (event->button() == Qt::MiddleButton) {
        impl_->rotating = false;
        impl_->panning = false;
        impl_->axialRotation = false;
        return;
    }
    if(impl_->craftPickMode!=CraftPickMode::None) {
        if(isClick&&event->button()==Qt::LeftButton) {
#ifdef LTC_HAS_OCCT
            if(impl_->craftPickMode!=CraftPickMode::DrawTextPick &&
               impl_->craftPickMode!=CraftPickMode::WrappingLinePick &&
               !impl_->context.IsNull()&&!impl_->view.IsNull()) {
                impl_->context->MoveTo(event->pos().x(),event->pos().y(),impl_->view,Standard_False);
                const auto selector=impl_->context->MainSelector();
                if(!selector.IsNull())for(int rank=1;rank<=selector->NbPicked();++rank) {
                    const auto owner=selector->Picked(rank);if(owner.IsNull())continue;
                    const auto object=Handle(AIS_InteractiveObject)::DownCast(owner->Selectable());
                    const auto contour=impl_->contourForShape(object);if(!contour)continue;
                    const auto p=selector->PickedPoint(rank);acceptCraftPoint({p.X(),p.Y(),p.Z()},contour,event->modifiers());return;
                }
            }
#endif
            if(const auto p=pickViewPoint(event->pos()))acceptCraftPoint(*p,std::nullopt,event->modifiers());
        }
        return;
    }
    if(impl_->measuring&&event->button()==Qt::LeftButton) {
        if(isClick)if(const auto point=pickViewPoint(event->pos()))acceptMeasurePoint(*point);
        return;
    }

    if (isClick && event->button() == Qt::LeftButton) {
#ifdef LTC_HAS_OCCT
        if (!impl_->context.IsNull() && !impl_->view.IsNull()) {
            impl_->context->MoveTo(event->pos().x(), event->pos().y(), impl_->view, Standard_True);

            // Ống cũng pickable, và contour nằm sát mặt ống nên hai thứ tranh pick.
            // DetectedInteractive() chỉ trả object trên cùng — có thể là ống — nên
            // duyệt CẢ danh sách và ưu tiên wire của feature; chỉ coi là click ống
            // khi trong danh sách không có wire nào. Nhờ vậy pixel tolerance rộng
            // vẫn an toàn.
            int fid = -1;
            std::optional<ContourRef> contour;
            bool hitTube = false;
            QString placement;
            for (impl_->context->InitDetected();
                 impl_->context->MoreDetected() && (impl_->mergePicking || (fid < 0 && !contour));
                 impl_->context->NextDetected()) {
                Handle(SelectMgr_EntityOwner) owner = impl_->context->DetectedCurrentOwner();
                if (owner.IsNull()) continue;
                Handle(AIS_InteractiveObject) obj =
                    Handle(AIS_InteractiveObject)::DownCast(owner->Selectable());
                if (obj.IsNull()) continue;

                const int candidate = impl_->featureIdForShape(obj);
                contour = impl_->contourForShape(obj);
                if (candidate >= 0) fid = candidate;
                else if (obj == impl_->tubeShape) hitTube = true;
                for(const auto &body:impl_->resultBodies)
                    if(body.shape==obj && !body.id.isEmpty())placement=body.id;
                if(impl_->mergePicking&&impl_->resultFeaturePlacement.contains(candidate))placement=impl_->resultFeaturePlacement.at(candidate);
                if(impl_->mergePicking&&!placement.isEmpty())break;
            }

            impl_->rotating = false;
            impl_->panning = false;

            if(!impl_->resultId.isEmpty()) {
                if(impl_->mergePicking) {
                    if(!placement.isEmpty())emit resultPlacementClicked(impl_->resultId,placement);
                    return;
                }
                if(impl_->resultFeatureContour.contains(fid)) {
                    emit resultContourClicked(impl_->resultId,impl_->resultFeatureContour.at(fid));
                    return;
                }
                if(!placement.isEmpty()) {
                    highlightResultPlacement(placement);
                    emit resultPlacementClicked(impl_->resultId,placement);
                } else emit emptyClicked();
                return;
            }
            if (contour)         emit contourClicked(*contour);
            else if (fid >= 0)   emit featureClicked(fid);
            else if (hitTube)    emit tubeClicked();
            else                 emit emptyClicked();
            return;
        }
#endif
    }

    impl_->rotating = false;
    impl_->panning = false;
    impl_->axialRotation = false;
}

void TubeViewerWidget::contextMenuEvent(QContextMenuEvent* event) {
    if(impl_->craftPickMode!=CraftPickMode::None){
        if(impl_->craftPickMode==CraftPickMode::ManualCutoffPick||
           impl_->craftPickMode==CraftPickMode::BridgePick||
           impl_->craftPickMode==CraftPickMode::DrawTextPick||
           impl_->craftPickMode==CraftPickMode::WrappingLinePick||
           impl_->craftPickMode==CraftPickMode::CurveSegmentPick){
            delete impl_->craftPickContextMenu;
            impl_->craftPickContextMenu=new QMenu(this);
            impl_->craftPickContextMenu->setObjectName("craftPickContextMenu");
            const CraftPickMode curMode = impl_->craftPickMode;
            const QString label = (curMode==CraftPickMode::BridgePick) ? QStringLiteral("Cancel bridge")
                : (curMode==CraftPickMode::ManualCutoffPick) ? QStringLiteral("Cancel cutoff")
                : (curMode==CraftPickMode::DrawTextPick) ? QStringLiteral("Cancel draw text")
                : (curMode==CraftPickMode::WrappingLinePick) ? QStringLiteral("Cancel draw wrapping line")
                : QStringLiteral("Cancel curve segment");
            auto *act=impl_->craftPickContextMenu->addAction(label,this,[this,curMode]{
                emit partCorrectionPickCancelled(curMode);
                setCraftPickMode(CraftPickMode::None);
            });
            act->setObjectName("cancelCraftPickAction");
            impl_->craftPickContextMenu->addSeparator();
            auto *zoom = impl_->craftPickContextMenu->addMenu("Zoom");
            zoom->setObjectName("viewZoomMenu");
            zoom->addAction("View all", this, &TubeViewerWidget::fitAll);
            impl_->craftPickContextMenu->popup(event->globalPos());
            event->accept();
            return;
        }
        setCraftPickMode(CraftPickMode::None);event->accept();return;
    }
    if(impl_->measuring){setMeasureMode(false);return;}
    QMenu menu;
    auto* zoom=menu.addMenu("Zoom");zoom->setObjectName("viewZoomMenu");
    zoom->addAction("View all",this,&TubeViewerWidget::fitAll);
    menu.addSeparator();
    int featureId = -1;

#ifdef LTC_HAS_OCCT
    // Check if right-clicked on a feature
    if (!impl_->context.IsNull() && !impl_->view.IsNull()) {
        impl_->context->MoveTo(event->pos().x(), event->pos().y(), impl_->view, Standard_True);
        if (impl_->context->HasDetected()) {
            Handle(AIS_InteractiveObject) detected = impl_->context->DetectedInteractive();
            featureId = impl_->featureIdForShape(detected);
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
        menu.addAction("Reset View",this,[this]{setViewPreset("full");});
        menu.addSeparator();
        menu.addAction("Top View",this,[this]{setViewPreset("top");});
        menu.addAction("Front View",this,[this]{setViewPreset("front");});
        menu.addAction("Isometric View",this,[this]{setViewPreset("full");});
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
    if(impl_->measuring){event->accept();return;}
#ifdef LTC_HAS_OCCT
    if (impl_->view.IsNull()) return;

    double delta = event->angleDelta().y();
    double zoomFactor = (delta > 0) ? 1.1 : 0.9;
    impl_->view->SetZoom(zoomFactor);
    update();
#endif
}

void TubeViewerWidget::displayTube(const TubeProfile& profile) {
    impl_->clearSmartPreview();
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove old tube
    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }

    PartDrawSpec spec;spec.profile=profile;OcctTubeAnalyzer analyzer;
    auto builder=GeometryFactory::createPartBuilder();
    if(!builder->buildInto(spec,analyzer).isOk())return;
    const auto shape=analyzer.getNormalizedShape();

    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetColor(impl_->baseTubeBodyColor());
    impl_->tubeShape->SetTransparency(0.45);
    impl_->applyCadFaceEdges(impl_->tubeShape);
    // Selection mode 0 để click được vào ống (→ chọn toàn bộ biên dạng). Ống nằm
    // sát contour nên nó sẽ tranh pick; mouseReleaseEvent xử lý bằng cách duyệt
    // toàn bộ danh sách detected và ưu tiên wire của feature.
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, 0, Standard_False);

    // Fit while the tube is still displayed so framing uses its extents, then
    // honour the current rendering mode.
    impl_->rebuildBendExclusionShapes(false);
    fitAll();
    impl_->applyTubeVisibility();
#else
    (void)profile;
#endif
}

void TubeViewerWidget::displayStepShape(const std::filesystem::path& stepFile) {
    impl_->clearSmartPreview();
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
    impl_->tubeShape->SetColor(impl_->baseTubeBodyColor());
    impl_->tubeShape->SetTransparency(0.28);
    impl_->applyCadFaceEdges(impl_->tubeShape);
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);

    impl_->rebuildBendExclusionShapes(false);
    fitAll();
    impl_->applyTubeVisibility();
#else
    (void)stepFile;
#endif
}

void TubeViewerWidget::displayAnalyzerShape(ITubeAnalyzer& analyzer) {
    impl_->clearSmartPreview();
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    // Remove old tube
    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }

    // Get normalized shape from analyzer (already in correct coordinate frame)
    auto* occtAnalyzer = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (!occtAnalyzer) return;

    const TopoDS_Shape& shape = occtAnalyzer->getNormalizedShape();
    if (shape.IsNull()) return;

    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetColor(impl_->baseTubeBodyColor());
    impl_->tubeShape->SetTransparency(0.28);
    impl_->applyCadFaceEdges(impl_->tubeShape);
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);

    impl_->rebuildBendExclusionShapes(false);
    fitAll();
    impl_->applyTubeVisibility();
#else
    (void)analyzer;
#endif
}

bool TubeViewerWidget::displaySourceGeometry(const ImportedGeometry &geometry,const std::optional<SourceAsset> &asset) {
    auto analyzer=GeometryFactory::createTubeAnalyzer();
    if(geometry.isDrawn()&&geometry.drawSpec) {
        auto builder=GeometryFactory::createPartBuilder();
        if(!builder->buildInto(*geometry.drawSpec,*analyzer).isOk())return false;
    }else if(geometry.isDXF()&&(geometry.wrapTubeProfile||geometry.camProfile)) {
        PartDrawSpec spec;
        spec.profile=geometry.wrapTubeProfile?*geometry.wrapTubeProfile:tubeProfileFromCam(*geometry.camProfile);
        auto builder=GeometryFactory::createPartBuilder();
        if(!builder->buildInto(spec,*analyzer).isOk())return false;
    }else if(geometry.isSTEP()&&asset&&!asset->bytes.empty()) {
        // AIS retains the loaded shape. No original source path, private file or
        // analyzer lifetime is required after this function returns.
        QTemporaryDir dir;if(!dir.isValid())return false;
        const auto path=dir.filePath("embedded.step");QFile file(path);
        if(!file.open(QIODevice::WriteOnly)||file.write(reinterpret_cast<const char*>(asset->bytes.data()),
           static_cast<qint64>(asset->bytes.size()))!=static_cast<qint64>(asset->bytes.size()))return false;
        file.close();auto reader=GeometryFactory::createStepReader();StepImportStage stage;
        if(!stage.execute(path.toStdWString(),*reader,*analyzer,asset->options).success)return false;
    }else return false;
    displayAnalyzerShape(*analyzer);return true;
}

void TubeViewerWidget::displayToolpath(const ToolpathSet& toolpaths,
                                        const TubeProfile& profile) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    clearPathOverlay();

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

    // Helper: color for point type (Raytools-style: green=cut, cyan=lead-in)
    auto colorForType = [](CLPoint::PointType type) -> Quantity_NameOfColor {
        switch (type) {
            case CLPoint::Pierce:  return Quantity_NOC_CYAN1;
            case CLPoint::LeadIn:  return Quantity_NOC_CYAN1;
            case CLPoint::LeadOut: return Quantity_NOC_YELLOW;
            case CLPoint::Engrave: return Quantity_NOC_GREEN;
            case CLPoint::Cut:     return Quantity_NOC_GREEN;
            default:               return Quantity_NOC_GREEN;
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
            const Quantity_Color baseColor(colorForType(currentType));
            const Quantity_Color dispColor = impl_->adaptWireColor(baseColor, false);
            aisWire->SetColor(dispColor);
            aisWire->SetWidth(3.0);
            aisWire->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispColor, Aspect_TOL_SOLID, 3.0));
            // Selection mode 0 = cả object. KHÔNG dùng -1: theo AIS_InteractiveContext.hxx,
            // -1 nghĩa là "displayed but will not be selectable" — đó là lý do
            // click-chọn trước đây không hoạt động dù map featureId vẫn được build.
            impl_->context->Display(aisWire, AIS_WireFrame, 0, Standard_False);
            // Register every wire of this feature — selection runs on the toolpath
            // now that the boundary layer is hidden on the main viewport.
            impl_->featureIdToShapeIdx[path.featureId].push_back(
                (int)impl_->toolpathShapes.size());
            impl_->toolpathShapes.push_back(aisWire);
            impl_->toolpathBaseColors.push_back(baseColor);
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

    // Display feature order labels (1, 2, 3...) at centroid of each feature
    impl_->clearSerialLabels();

    int orderIdx = 1;
    for (const auto& path : toolpaths.paths) {
        if (path.points.empty()) { orderIdx++; continue; }

        // Compute centroid from cut points only
        double cx = 0, cy = 0, cz = 0;
        int count = 0;
        for (const auto& cl : path.points) {
            if (cl.pointType == CLPoint::Cut || cl.pointType == CLPoint::Engrave) {
                gp_Pnt p = clTo3D(cl);
                cx += p.X(); cy += p.Y(); cz += p.Z();
                count++;
            }
        }
        if (count > 0) {
            cx /= count; cy /= count; cz /= count;

            // Centroid của một đường kín nằm TRÊN mặt trụ luôn rơi vào bên trong
            // lòng ống (bị kéo về trục), nên đặt nhãn thẳng ở đó thì số nằm giữa
            // thân ống, xa biên dạng và bị ống bán trong suốt làm mờ. Đẩy ra ngoài
            // mặt theo phương bán kính, giữ nguyên x — TubeKit đặt số sát biên dạng.
            const double r = std::sqrt(cy * cy + cz * cz);
            const double surfaceR = profile.isRound()
                ? profile.outerRadius
                : (profile.width > profile.height ? profile.width : profile.height) / 2.0;
            if (r > tol::coincident) {
                const double target = surfaceR + Impl::kLabelStandoff;
                cy *= target / r;
                cz *= target / r;
            }

            // Pháp tuyến hướng ra tại tâm biên dạng. Sau phép chiếu ở trên, (cy,cz)
            // đã nằm đúng hướng đó — dùng để ẩn số khi lỗ quay sang mặt xa.
            const gp_Dir outward = (std::sqrt(cy * cy + cz * cz) > tol::coincident)
                ? gp_Dir(0.0, cy, cz)
                : gp_Dir(0.0, 0.0, 1.0);

            auto* w = new QLabel(QString::number(orderIdx), this);
            w->setAttribute(Qt::WA_TransparentForMouseEvents);  // không chắn việc pick
            w->setStyleSheet(impl_->serialStyle(false, false));
            QFont f = w->font();
            f.setPointSize(11);
            f.setBold(true);
            w->setFont(f);
            w->adjustSize();
            w->hide();  // updateSerialLabelPositions() mới quyết định hiện hay không

            Impl::SerialLabel sl;
            sl.anchor = gp_Pnt(cx, cy, cz);
            sl.outward = outward;
            sl.widget = w;
            sl.featureId = path.featureId;
            impl_->serialLabels.push_back(sl);
        }
        orderIdx++;
    }

    // Nhãn vừa được Display() ở trên, nên nếu user đã tắt Serial number thì phải
    // ẩn lại ngay — không thì mỗi lần Generate nó tự hiện lại.
    impl_->applyFeatureLabelsVisibility();

    impl_->safeRedraw();
    update();
#else
    (void)toolpaths;
    (void)profile;
#endif
}

bool TubeViewerWidget::displayCamPathScene(const CamPathScene& scene) {
    clearPathOverlay();
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull() || impl_->view.IsNull()) return false;
    try {
        // Preflight the complete detached scene before constructing/displaying
        // objects. A malformed direct caller cannot publish a partial wire.
        if (scene.partId.empty() || scene.stamp.partId != scene.partId ||
            scene.layers.size() != 8) return false;
        std::map<LayerId, Quantity_Color> colors;
        for (const auto& layer : scene.layers) {
            const QColor color(QString::fromStdString(layer.color));
            if (!color.isValid() || colors.contains(layer.id)) return false;
            colors.emplace(layer.id, Quantity_Color(color.redF(), color.greenF(), color.blueF(), Quantity_TOC_RGB));
        }
        std::size_t nodeCount = 0;
        for (const auto& segment : scene.segments) {
            if (segment.contour.partId != scene.partId ||
                segment.contour.epoch != scene.stamp.topologyEpoch ||
                segment.contour.localId.empty() || !colors.contains(segment.layerId) ||
                (segment.segmentLayerOverride && !colors.contains(*segment.segmentLayerOverride)) ||
                segment.nodes.size() < 2 || segment.nodes.size() > 1000000 - nodeCount) return false;
            nodeCount += segment.nodes.size();
            if (segment.role != CamPathRole::Cut && segment.role != CamPathRole::Engrave &&
                segment.role != CamPathRole::LeadIn && segment.role != CamPathRole::LeadOut &&
                segment.role != CamPathRole::MicrojointGap) return false;
            for (const auto& node : segment.nodes) {
                for (double value : {node.position.x, node.position.y, node.position.z,
                                     node.normal.x, node.normal.y, node.normal.z, node.aDeg})
                    if (!std::isfinite(value)) return false;
                if (std::abs(node.normal.length() - 1) > 1e-6) return false;
            }
        }
        struct PendingWire {
            Handle(AIS_Shape) shape;
            Quantity_Color color;
            Impl::CamWire info;
        };
        std::vector<PendingWire> pending;
        std::map<ContourRef, SurfaceValue> entries;
        std::map<ContourRef, std::vector<SurfaceValue>> serialAnchors;
        std::vector<ContourRef> contourOrder;
        for (const auto& segment : scene.segments) {
            if (segment.rawReference && !scene.compensationReferences.contains(segment.contour)) continue;
            const bool cut = segment.role == CamPathRole::Cut || segment.role == CamPathRole::Engrave;
            const bool pickable = !segment.rawReference && cut;
            if (!segment.rawReference && (cut || segment.role == CamPathRole::LeadIn) &&
                !entries.contains(segment.contour)) {
                entries.emplace(segment.contour, segment.nodes.front());
                contourOrder.push_back(segment.contour);
            }
            if (pickable) {
                auto& anchors=serialAnchors[segment.contour];
                anchors.insert(anchors.end(),segment.nodes.begin(),segment.nodes.end());
            }
            BRepBuilderAPI_MakeWire builder;
            bool hasEdge = false;
            for (std::size_t i = 1; i < segment.nodes.size(); ++i) {
                const auto& a = segment.nodes[i - 1].position;
                const auto& b = segment.nodes[i].position;
                gp_Pnt p1(a.x, a.y, a.z), p2(b.x, b.y, b.z);
                if (p1.Distance(p2) < 1e-7) continue;
                BRepBuilderAPI_MakeEdge edge(p1, p2);
                if (!edge.IsDone()) return false;
                builder.Add(edge.Edge());
                if (!builder.IsDone()) return false;
                hasEdge = true;
            }
            if (!hasEdge || !builder.IsDone()) return false;
            auto color = colors.at(segment.segmentLayerOverride.value_or(segment.layerId));
            auto style = Aspect_TOL_SOLID;
            Standard_Real width = 2.5;
            if (segment.rawReference) { color = Quantity_Color(Quantity_NOC_WHITE); width = 1.0; }
            else if (segment.role == CamPathRole::LeadIn || segment.role == CamPathRole::LeadOut) {
                const QColor lead("#ff3e3e");
                color = Quantity_Color(lead.redF(), lead.greenF(), lead.blueF(), Quantity_TOC_RGB);
                style = segment.role == CamPathRole::LeadOut ? Aspect_TOL_DASH : Aspect_TOL_SOLID;
                width = 2.0;
            } else if (segment.cyanLink) {
                const QColor cyan("#00e5ff");
                color = Quantity_Color(cyan.redF(), cyan.greenF(), cyan.blueF(), Quantity_TOC_RGB);
                style = Aspect_TOL_DASH; width = 1.9;
            } else if (segment.role == CamPathRole::MicrojointGap) {
                const QColor gap("#ff9c36");
                color = Quantity_Color(gap.redF(), gap.greenF(), gap.blueF(), Quantity_TOC_RGB);
                style = Aspect_TOL_DOT; width = 3.2;
            } else if (segment.cyanProcess) {
                const QColor cyan("#00e5ff");
                color = Quantity_Color(cyan.redF(), cyan.greenF(), cyan.blueF(), Quantity_TOC_RGB);
                style = Aspect_TOL_SOLID; width = 2.6;
            }
            Handle(AIS_Shape) wire = new AIS_Shape(builder.Wire());
            const Quantity_Color dispColor = impl_->adaptWireColor(color, segment.rawReference);
            wire->SetColor(dispColor); wire->SetWidth(width);
            wire->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispColor, style, width));
            pending.push_back({wire, color, {segment.contour, segment.role,
                segment.rawReference, pickable, style,
                segment.nodes.front().position, segment.nodes.back().position}});
        }
        // Publish only after all geometry has been built. The failure handler
        // removes any objects if OCCT raises during publication.
        for (const auto& item : pending) {
            const int index = static_cast<int>(impl_->toolpathShapes.size());
            impl_->toolpathShapes.push_back(item.shape);
            impl_->toolpathBaseColors.push_back(item.color);
            impl_->camWires.emplace(index, item.info);
            if (item.info.pickable)
                impl_->camContourToShapeIdx[item.info.contour].push_back(index);
            impl_->context->Display(item.shape, AIS_WireFrame, item.info.pickable ? 0 : -1, Standard_False);
        }
        int nextOrdinal = 0;
        std::map<std::string, int> textGroupOrdinal;
        std::map<std::string, int> textGroupCount;
        for (std::size_t i = 0; i < contourOrder.size(); ++i) {
            const auto& ref = contourOrder[i];
            const auto& entry = entries.at(ref);
            const auto anchor = serialAnchors.find(ref);
            const auto tagIt = scene.groupTags.find(ref);
            const std::string tag = (tagIt != scene.groupTags.end()) ? tagIt->second : std::string{};
            if (tag.starts_with("special_r0") && anchor != serialAnchors.end() && anchor->second.size() >= 4) {
                const int ord = ++nextOrdinal;
                const auto& pts = anchor->second;
                std::vector<Vec3> corners;
                corners.push_back(pts.front().position);
                Vec3 prevDir{0, 0, 0};
                for (std::size_t k = 1; k < pts.size(); ++k) {
                    const Vec3 d = pts[k].position - pts[k - 1].position;
                    const double len = d.length();
                    if (len < 1e-4) continue;
                    const Vec3 u = d / len;
                    if (prevDir.lengthSq() > 0.5 && (prevDir.x * u.x + prevDir.y * u.y + prevDir.z * u.z) < 0.75) {
                        if ((pts[k - 1].position - corners.back()).length() > 1e-3 &&
                            (pts[k - 1].position - corners.front()).length() > 1e-3) {
                            corners.push_back(pts[k - 1].position);
                        }
                    }
                    prevDir = u;
                }
                if (corners.size() < 4) {
                    corners.clear();
                    for (int q = 0; q < 4; ++q) {
                        const std::size_t idx = std::min(pts.size() - 1, (pts.size() * static_cast<std::size_t>(q)) / 4);
                        corners.push_back(pts[idx].position);
                    }
                }
                {
                    const Vec3& p0 = corners.front();
                    Vec3 pDir{0.0, p0.y, p0.z};
                    if (pDir.length() < 1e-6) pDir = {0.0, 1.0, 0.0};
                    else pDir = pDir.normalized();
                    Impl::SerialLabel parentSerial;
                    parentSerial.anchor = gp_Pnt(p0.x, p0.y, p0.z);
                    parentSerial.outward = gp_Dir(pDir.x, pDir.y, pDir.z);
                    parentSerial.contour = ref;
                    parentSerial.resultLabel = true;
                    parentSerial.yellowSublabel = false;
                    parentSerial.widget = new QLabel(QString::number(ord), this);
                    parentSerial.widget->setObjectName(QString("camSerial-%1").arg(QString::fromStdString(ref.localId)));
                    parentSerial.widget->setAttribute(Qt::WA_TransparentForMouseEvents);
                    parentSerial.widget->setStyleSheet(impl_->serialStyle(false, false));
                    parentSerial.widget->adjustSize();
                    impl_->serialLabels.push_back(parentSerial);
                }
                for (int c = 0; c < 4; ++c) {
                    const Vec3& cp = corners[static_cast<std::size_t>(c)];
                    auto* marker = new QLabel(this);
                    marker->setObjectName(QString("camPathStart-%1-%2").arg(QString::fromStdString(ref.localId)).arg(c + 1));
                    marker->setToolTip("Special R0 corner cut start");
                    marker->setAttribute(Qt::WA_TransparentForMouseEvents);
                    marker->setFixedSize(6, 6);
                    marker->setStyleSheet(impl_->pathStartStyle());
                    impl_->pathStarts.push_back({gp_Pnt(cp.x, cp.y, cp.z), marker});

                    const Vec3& cpNext = corners[static_cast<std::size_t>((c + 1) % 4)];
                    const Vec3 mid = (cp + cpNext) * 0.5;
                    Vec3 outDir{0.0, mid.y, mid.z};
                    if (outDir.length() < 1e-6) outDir = {0.0, 1.0, 0.0};
                    else outDir = outDir.normalized();
                    Impl::SerialLabel serial;
                    serial.anchor = gp_Pnt(mid.x, mid.y, mid.z);
                    serial.outward = gp_Dir(outDir.x, outDir.y, outDir.z);
                    serial.contour = ref;
                    serial.resultLabel = true;
                    serial.yellowSublabel = true;
                    serial.widget = new QLabel(QString("%1_%2").arg(ord).arg(c + 1), this);
                    serial.widget->setObjectName(QString("camSerial-%1-%2").arg(QString::fromStdString(ref.localId)).arg(c + 1));
                    serial.widget->setAttribute(Qt::WA_TransparentForMouseEvents);
                    serial.widget->setStyleSheet(impl_->serialStyle(false, true));
                    serial.widget->adjustSize();
                    impl_->serialLabels.push_back(serial);
                }
                continue;
            }
            auto* marker = new QLabel(this);
            marker->setObjectName(QString("camPathStart-%1").arg(QString::fromStdString(ref.localId)));
            marker->setToolTip("Committed CAM path entry");
            marker->setAttribute(Qt::WA_TransparentForMouseEvents);
            marker->setFixedSize(6, 6);
            marker->setStyleSheet(impl_->pathStartStyle());
            impl_->pathStarts.push_back({gp_Pnt(entry.position.x, entry.position.y, entry.position.z), marker});
            if (anchor == serialAnchors.end()) continue;
            const auto& node = anchor->second.front();
            QString labelText;
            if (tag.starts_with("text:")) {
                auto [itOrd, inserted] = textGroupOrdinal.emplace(tag, nextOrdinal + 1);
                if (inserted) ++nextOrdinal;
                const int subIdx = ++textGroupCount[tag];
                labelText = QString("%1_%2").arg(itOrd->second).arg(subIdx);
            } else {
                labelText = QString::number(++nextOrdinal);
            }
            Impl::SerialLabel serial;
            serial.anchor = gp_Pnt(node.position.x, node.position.y, node.position.z);
            serial.outward = gp_Dir(node.normal.x, node.normal.y, node.normal.z);
            serial.contour = ref;
            serial.surfaceAnchors = std::move(anchor->second);
            serial.widget = new QLabel(labelText, this);
            serial.widget->setObjectName(QString("camSerial-%1").arg(QString::fromStdString(ref.localId)));
            serial.widget->setAttribute(Qt::WA_TransparentForMouseEvents);
            serial.widget->setStyleSheet(impl_->serialStyle(false, false));
            serial.widget->adjustSize();
            impl_->serialLabels.push_back(serial);
        }
        impl_->camPartId = QString::fromStdString(scene.partId);
        impl_->applyFeatureLabelsVisibility();
        impl_->safeRedraw(); update(); return true;
    } catch (const Standard_Failure&) {
        clearPathOverlay(); return false;
    } catch (const std::exception&) {
        clearPathOverlay(); return false;
    }
#else
    (void)scene;
    return false;
#endif
}

void TubeViewerWidget::clearPathOverlay() {
    showCamSceneStatus(QString(), false);
    impl_->placedPathCount=0;impl_->placedSceneKey.clear();
#ifdef LTC_HAS_OCCT
    impl_->camPartId.clear();
    impl_->camWires.clear();
    if (impl_->context.IsNull()) return;
    for (auto& shape : impl_->toolpathShapes)
        if (!shape.IsNull()) impl_->context->Remove(shape, Standard_False);
    impl_->toolpathShapes.clear();
    impl_->toolpathBaseColors.clear();
    impl_->featureIdToShapeIdx.clear();
    impl_->camContourToShapeIdx.clear();
    impl_->highlightedFeatureIds.clear();
    impl_->clearSerialLabels();
    impl_->clearPathStarts();
    update();
#endif
}

QJsonObject TubeViewerWidget::camSceneDiagnostics() const {
    QJsonObject out{{"partId", ""}, {"wireCount", 0}, {"rawWireCount", 0}, {"pickableContourCount", 0}};
#ifdef LTC_HAS_OCCT
    out["partId"] = impl_->camPartId;
    out["wireCount"] = static_cast<int>(impl_->camWires.size());
    out["pickableContourCount"] = static_cast<int>(impl_->camContourToShapeIdx.size());
    QJsonArray wires, starts, serials;
    int rawCount = 0;
    const auto xyz = [](const auto& point) { return QJsonArray{point.X(), point.Y(), point.Z()}; };
    for (const auto& [index, item] : impl_->camWires) {
        const auto& shape = impl_->toolpathShapes.at(index);
        const auto aspect = shape->Attributes()->WireAspect()->Aspect();
        const auto renderedColor = aspect->Color();
        const auto color = (index >= 0 && index < static_cast<int>(impl_->toolpathBaseColors.size()))
            ? impl_->toolpathBaseColors.at(index)
            : renderedColor;
        const auto point = [](const Vec3& p) { return QJsonArray{p.x, p.y, p.z}; };
        wires.append(QJsonObject{{"contour", QString::fromStdString(item.contour.localId)},
            {"partId", QString::fromStdString(item.contour.partId)},
            {"epoch", static_cast<qint64>(item.contour.epoch)}, {"role", static_cast<int>(item.role)},
            {"raw", item.rawReference}, {"pickable", item.pickable},
            {"lineType", static_cast<int>(aspect->Type())}, {"width", aspect->Width()},
            {"color", QJsonArray{color.Red(), color.Green(), color.Blue()}},
            {"displayColor", QJsonArray{renderedColor.Red(), renderedColor.Green(), renderedColor.Blue()}},
            {"first", point(item.first)}, {"last", point(item.last)}});
        if (item.rawReference) ++rawCount;
    }
    for (const auto& start : impl_->pathStarts) {
        Standard_Integer x = 0, y = 0;
        if (!impl_->view.IsNull()) impl_->view->Convert(start.anchor.X(), start.anchor.Y(), start.anchor.Z(), x, y);
        starts.append(QJsonObject{{"name", start.widget->objectName()}, {"position", xyz(start.anchor)},
            {"pixel", QJsonArray{x, y}}, {"visible", start.widget->isVisible()}, {"style", start.widget->styleSheet()}});
    }
    for(const auto& serial:impl_->serialLabels)if(serial.contour) {
        serials.append(QJsonObject{{"name",serial.widget->objectName()},{"text",serial.widget->text()},
            {"visible",serial.widget->isVisible()},{"position",xyz(serial.anchor)},
            {"style",serial.widget->styleSheet()}});
    }
    out["rawWireCount"] = rawCount; out["wires"] = wires; out["starts"] = starts;out["serials"]=serials;
    out["placedPathCount"]=impl_->placedPathCount;
    QJsonArray bodies;
    for(const auto& body:impl_->resultBodies) {
        Bnd_Box box;BRepBndLib::AddOptimal(body.shape->Shape(),box,Standard_False);
        if(box.IsVoid())continue;
        Standard_Real x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);
        bodies.append(QJsonObject{{"placement",body.id},{"bounds",QJsonArray{x0,y0,z0,x1,y1,z1}}});
    }
    out["resultBodies"]=bodies;
    out["chuckDisplayed"] = impl_->showChuckDeadZone && !impl_->chuckShape.IsNull() &&
                            !impl_->context.IsNull() && impl_->context->IsDisplayed(impl_->chuckShape);
    out["deadZoneDisplayed"] = impl_->showChuckDeadZone && !impl_->deadZoneShape.IsNull() &&
                               !impl_->context.IsNull() && impl_->context->IsDisplayed(impl_->deadZoneShape);
    out["deadZoneLengthMm"] = impl_->activeDeadZoneMm;
    out["viewportGradientEnabled"] = impl_->viewportGradientEnabled;
    out["viewportPreset"] = static_cast<int>(impl_->bgPreset);
    out["viewportLightMode"] = impl_->isLightViewport();
    if (!impl_->view.IsNull()) {
        const auto camera = impl_->view->Camera();
        out["camera"] = QJsonObject{{"eye", xyz(camera->Eye())}, {"center", xyz(camera->Center())},
            {"up", xyz(camera->Up())}, {"scale", camera->Scale()}};
    }
#endif
    return out;
}

void TubeViewerWidget::showCamSceneStatus(const QString& reason, bool current) {
    impl_->camStatusLabel->setText(reason);
    const bool showWarn = !current && !reason.isEmpty();
    impl_->camStatusLabel->setVisible(showWarn);
    if (impl_->staleNestBtn) {
        const bool showAction = showWarn && reason.contains(QStringLiteral("stale"), Qt::CaseInsensitive);
        impl_->staleNestBtn->setVisible(showAction);
        if (showAction) impl_->staleNestBtn->raise();
    }
    impl_->camLegend->setVisible(current);
    if (current) impl_->camLegend->raise();
    else if (showWarn) {
        impl_->camStatusLabel->raise();
        if (impl_->staleNestBtn && impl_->staleNestBtn->isVisible()) impl_->staleNestBtn->raise();
    }
}

void TubeViewerWidget::displayFeatureBoundaries(const FeatureList& features) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    clearPathOverlay();
    int ordinal=0;

    // Display raw boundary3D points directly as wires
    for (const auto& feature : features.features) {
        const auto& pts3d = feature.boundary3D.points;
        if (pts3d.size() < 2) continue;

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

        // Green like TubeKit. Matters mainly for the ImportDialog preview, which
        // has no toolpath — on the main viewport this layer is normally hidden.
        Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());
        const Quantity_Color dispGreen = impl_->adaptWireColor(Quantity_Color(Quantity_NOC_GREEN), false);
        aisWire->SetColor(dispGreen);
        aisWire->SetWidth(2.5);
        aisWire->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispGreen, Aspect_TOL_SOLID, 2.5));
        // Selection mode 0 — xem ghi chú ở displayToolpath về lý do không dùng -1.
        impl_->context->Display(aisWire, AIS_WireFrame, 0, Standard_False);

        impl_->featureIdToShapeIdx[feature.id].push_back((int)impl_->toolpathShapes.size());
        impl_->toolpathShapes.push_back(aisWire);
        impl_->toolpathBaseColors.push_back(Quantity_Color(Quantity_NOC_GREEN));
        const auto &start=pts3d.front();
        Impl::SerialLabel serial;
        serial.anchor=gp_Pnt(start.x,start.y,start.z);serial.outward=gp_Dir(0,1,0);
        serial.featureId=feature.id;
        // A raw boundary can be an entire cutoff loop, with no single outward normal.
        serial.resultLabel=true;
        serial.widget=new QLabel(QString::number(++ordinal),this);
        serial.widget->setObjectName(QString("boundarySerial-%1").arg(feature.id));
        serial.widget->setAttribute(Qt::WA_TransparentForMouseEvents);
        serial.widget->setStyleSheet(impl_->serialStyle(false, false));
        serial.widget->adjustSize();impl_->serialLabels.push_back(serial);
        auto* marker=new QLabel(this);marker->setObjectName(QString("boundaryPathStart-%1").arg(feature.id));
        marker->setAttribute(Qt::WA_TransparentForMouseEvents);marker->setFixedSize(6,6);
        marker->setStyleSheet(impl_->pathStartStyle());
        impl_->pathStarts.push_back({gp_Pnt(start.x,start.y,start.z),marker});
    }

    if (isVisible() && !impl_->view.IsNull()) {
        try {
            impl_->safeRedraw();
            impl_->updateSerialLabelPositions();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
    update();
#else
    (void)features;
#endif
}

void TubeViewerWidget::setSourceLayerColors(const std::map<int,QColor>& colors) {
#ifdef LTC_HAS_OCCT
    if(!impl_->initialized || impl_->context.IsNull())return;
    for(const auto& [id,color]:colors) {
        const auto found=impl_->featureIdToShapeIdx.find(id);
        if(found==impl_->featureIdToShapeIdx.end())continue;
        const Quantity_Color native(color.redF(),color.greenF(),color.blueF(),Quantity_TOC_RGB);
        for(int index:found->second)if(index>=0 && index<static_cast<int>(impl_->toolpathBaseColors.size()))impl_->toolpathBaseColors[index]=native;
        impl_->setFeatureSelected(id,impl_->highlightedFeatureIds.contains(id));
    }
    impl_->safeRedraw();update();
#else
    (void)colors;
#endif
}

bool TubeViewerWidget::displayResultScene(const ResultScene& scene) {
    clearAll();
    impl_->resultId=QString::fromStdString(scene.resultId);
#ifdef LTC_HAS_OCCT
    if(!impl_->initialized || impl_->context.IsNull()) {
        showResultUnavailable("3D viewer is not ready");return false;
    }
    try {
        FeatureList features;std::map<int,QString> placementByFeature,contourByFeature;
        std::map<int,QColor> colors;
        struct LabelInfo {int id,ordinal;gp_Pnt point;QString customText;bool yellowSub=false;};
        std::vector<LabelInfo> labels;
        int fid=0;
        for(const auto &placement:scene.placements)for(const auto &contour:placement.contours) {
            if(contour.suppressedByCoEdge)continue;
            const QColor cColor(QString::fromStdString(contour.color));
            const double radius=placement.profile.isRound()?placement.profile.outerRadius:placement.profile.height/2;
            if(!contour.islandSubs.empty()) {
                for(const auto &sub:contour.islandSubs) {
                    if(sub.boundary.points.size()<2)continue;
                    CutFeature feature;feature.id=fid;feature.boundary3D=sub.boundary;
                    placementByFeature[fid]=QString::fromStdString(placement.id);
                    contourByFeature[fid]=QString::fromStdString(contour.id);
                    colors[fid]=cColor;
                    const Vec3 subAnchor=sub.boundary.points[sub.boundary.points.size()/2];
                    Vec3 radial{0.0,subAnchor.y,subAnchor.z};
                    const double rLen=radial.length();
                    radial = rLen > 1e-6 ? (radial * (1.0 / rLen)) : Vec3{0.0, 1.0, 0.0};
                    const double pushMm = (radial.y < -0.15) ? 9.0 : 4.5;
                    const Vec3 lifted = subAnchor + radial * pushMm;
                    labels.push_back({fid,contour.ordinal,gp_Pnt(lifted.x,lifted.y,lifted.z),
                                      QString::fromStdString(sub.subLabel),true});
                    features.features.push_back(std::move(feature));++fid;
                }
                continue;
            }
            CutFeature feature;feature.id=fid;feature.boundary3D=contour.boundary;
            placementByFeature[fid]=QString::fromStdString(placement.id);
            contourByFeature[fid]=QString::fromStdString(contour.id);
            colors[fid]=cColor;
            Vec3 center;for(const auto &point:contour.boundary.points)center=center+point;
            center=center/static_cast<double>(contour.boundary.points.size());
            labels.push_back({fid,contour.ordinal,gp_Pnt(center.x,center.y+radius,center.z),QString(),false});
            features.features.push_back(std::move(feature));++fid;
        }
        displayFeatureBoundaries(features);setSourceLayerColors(colors);
        // Replace source traversal ordinals with result-owned contour ordinals.
        impl_->clearSerialLabels();
        impl_->resultFeaturePlacement=std::move(placementByFeature);
        impl_->resultFeatureContour=std::move(contourByFeature);
        for(const auto &label:labels) {
            Impl::SerialLabel sl;sl.anchor=label.point;sl.outward=gp_Dir(0,1,0);
            sl.featureId=label.id;sl.resultLabel=true;
            sl.yellowSublabel=label.yellowSub;
            sl.resultOrdinal=label.ordinal;
            sl.customResultText=label.customText;
            sl.widget=new QLabel(label.customText.isEmpty()?QString::number(label.ordinal):label.customText,this);
            sl.widget->setAttribute(Qt::WA_TransparentForMouseEvents);
            sl.widget->setStyleSheet(impl_->serialStyle(false,label.yellowSub));sl.widget->adjustSize();
            impl_->serialLabels.push_back(sl);
        }
        const auto body=[&](TubeProfile profile,double offset,double rotation,const QString &id,const QColor &color,
                            const std::optional<PartDrawSpec> &recipe=std::nullopt,const std::optional<SourceAsset> &asset=std::nullopt,bool flipZ=false,
                            const std::vector<PartCorrectionStep> &partCorrections={}){
            PartDrawSpec spec=recipe.value_or(PartDrawSpec{});if(!recipe)spec.profile=profile;
            OcctTubeAnalyzer analyzer;auto builder=GeometryFactory::createPartBuilder();
            if(asset) {
                QTemporaryDir dir;if(!dir.isValid())throw Standard_Failure("Cannot prepare embedded STEP body");
                const auto path=dir.filePath("embedded.step");QFile file(path);
                if(!file.open(QIODevice::WriteOnly)||file.write(reinterpret_cast<const char*>(asset->bytes.data()),static_cast<qint64>(asset->bytes.size()))!=static_cast<qint64>(asset->bytes.size()))throw Standard_Failure("Cannot materialize embedded STEP body");
                file.close();auto reader=GeometryFactory::createStepReader();StepImportStage stage;
                const auto imported=stage.execute(path.toStdWString(),*reader,analyzer,asset->options);if(!imported.success)throw Standard_Failure(imported.errorMessage.c_str());
            } else {
                const auto built=builder->buildInto(spec,analyzer);if(built.isErr())throw Standard_Failure(built.error().c_str());
            }
            auto shape=analyzer.getNormalizedShape();
            for (const auto &corr : partCorrections) {
                if (corr.kind == PartCorrectionOpKind::MirrorYoz) {
                    gp_Trsf mir;
                    if (profile.type == ProfileType::Angle || profile.type == ProfileType::HotRolledAngle)
                        mir.SetMirror(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, -1.0)));
                    else
                        mir.SetMirror(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
                    shape = BRepBuilderAPI_Transform(shape, mir, true).Shape();
                } else if (corr.kind == PartCorrectionOpKind::RotateSection && std::abs(corr.rotateAngleDeg) > 1e-9) {
                    gp_Trsf rotSec;
                    rotSec.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                                       corr.rotateAngleDeg * M_PI / 180.0);
                    shape = BRepBuilderAPI_Transform(shape, rotSec, true).Shape();
                }
            }
            if(flipZ) {gp_Trsf flip;flip.SetRotation(gp_Ax1(gp_Pnt(profile.length/2,0,0),gp_Dir(0,0,1)),M_PI);shape=BRepBuilderAPI_Transform(shape,flip).Shape();}
            gp_Trsf transform;transform.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),rotation*M_PI/180.);
            transform.SetTranslationPart(gp_Vec(offset,0,0));
            Handle(AIS_Shape) ais=new AIS_Shape(BRepBuilderAPI_Transform(shape,transform).Shape());
            Quantity_Color native(color.redF(),color.greenF(),color.blueF(),Quantity_TOC_RGB);
            ais->SetColor(native);ais->SetTransparency(.15);
            impl_->applyCadFaceEdges(ais, 1.05);
            impl_->resultBodies.push_back({ais,id,native});
            impl_->context->Display(ais,AIS_Shaded,id.isEmpty()?-1:0,Standard_False);
        };
        const QColor palette[]={QColor("#9974df"),QColor("#337e85"),QColor("#c79853"),QColor("#668ac7")};
        for(const auto &placement:scene.placements) {
            // A source keeps its display color after reordering/removing peers.
            unsigned colorIndex=0;
            for(unsigned char value:placement.partId)colorIndex=31u*colorIndex+value;
            body(placement.profile,placement.offsetMm,placement.rotationDeg,QString::fromStdString(placement.id),palette[colorIndex%4],placement.drawSpec,placement.stepAsset,placement.flipZ,placement.partCorrections);
        }
        const double remnant=scene.stock.lengthMm-scene.stock.usedSpanMm;
        if(remnant>1e-6) {auto profile=scene.profile;profile.length=remnant;body(profile,scene.stock.usedSpanMm,0,{},QColor("#aa5942"));}
        const double radius=scene.profile.isRound()?scene.profile.outerRadius:std::max(scene.profile.width,scene.profile.height)/2;

        // Build 3D 4-Jaw Tail Chuck + Translucent Crimson Forbidden Dead-Zone at bar tail
        const double tailX = scene.stock.lengthMm > 0.0 ? scene.stock.lengthMm : scene.displayLengthMm;
        const double chuckBodyLen = std::clamp(radius * 1.35, 42.0, 110.0);
        const double chuckOuterR = std::max(radius * 1.62, radius + 22.0);
        if (tailX > 1.0 && radius > 0.5) {
            BRep_Builder bb;
            TopoDS_Compound chuckComp;
            bb.MakeCompound(chuckComp);
            TopoDS_Shape collar = BRepPrimAPI_MakeCylinder(
                gp_Ax2(gp_Pnt(tailX, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                chuckOuterR, chuckBodyLen).Shape();
            bb.Add(chuckComp, collar);
            const double jawGrip = std::clamp(scene.stock.reservedTailMm > 1.0 ? scene.stock.reservedTailMm * 0.22 : 12.0, 8.0, 24.0);
            const double jawLen = jawGrip + chuckBodyLen * 0.55;
            const double jawThick = std::max(6.0, radius * 0.28);
            const double jawRadial = std::max(8.0, chuckOuterR - radius * 0.92);
            for (int j = 0; j < 4; ++j) {
                TopoDS_Shape jawBox = BRepPrimAPI_MakeBox(
                    gp_Pnt(tailX - jawGrip, radius * 0.92, -jawThick * 0.5),
                    jawLen, jawRadial, jawThick).Shape();
                if (j > 0) {
                    gp_Trsf rotJaw;
                    rotJaw.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), j * M_PI * 0.5);
                    jawBox = BRepBuilderAPI_Transform(jawBox, rotJaw, true).Shape();
                }
                bb.Add(chuckComp, jawBox);
            }
            impl_->chuckShape = new AIS_Shape(chuckComp);
            Graphic3d_MaterialAspect steelMat(Graphic3d_NOM_STEEL);
            impl_->chuckShape->SetMaterial(steelMat);
            impl_->chuckShape->SetColor(Quantity_Color(0.30, 0.36, 0.45, Quantity_TOC_sRGB));
            impl_->chuckShape->Attributes()->SetFaceBoundaryDraw(Standard_True);
            impl_->chuckShape->Attributes()->SetFaceBoundaryAspect(
                new Prs3d_LineAspect(Quantity_Color(0.12, 0.16, 0.22, Quantity_TOC_sRGB), Aspect_TOL_SOLID, 1.0));
            if (impl_->showChuckDeadZone) {
                impl_->context->Display(impl_->chuckShape, AIS_Shaded, -1, Standard_False);
            }

            const double dzLen = std::clamp(scene.stock.reservedTailMm, 0.0, tailX);
            impl_->activeDeadZoneMm = dzLen;
            if (dzLen > 1e-3) {
                const double xStart = std::max(0.0, tailX - dzLen);
                TopoDS_Shape dzSolid;
                if (scene.profile.isRound()) {
                    dzSolid = BRepPrimAPI_MakeCylinder(
                        gp_Ax2(gp_Pnt(xStart, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                        radius * 1.15, dzLen).Shape();
                } else {
                    const double hy = std::max(4.0, scene.profile.height * 0.58);
                    const double hz = std::max(4.0, scene.profile.width * 0.58);
                    dzSolid = BRepPrimAPI_MakeBox(
                        gp_Pnt(xStart, -hy, -hz), dzLen, 2.0 * hy, 2.0 * hz).Shape();
                }
                impl_->deadZoneShape = new AIS_Shape(dzSolid);
                impl_->deadZoneShape->SetColor(Quantity_Color(0.92, 0.16, 0.20, Quantity_TOC_sRGB));
                impl_->deadZoneShape->SetTransparency(0.68);
                impl_->deadZoneShape->Attributes()->SetFaceBoundaryDraw(Standard_True);
                impl_->deadZoneShape->Attributes()->SetFaceBoundaryAspect(
                    new Prs3d_LineAspect(Quantity_Color(0.98, 0.44, 0.44, Quantity_TOC_sRGB), Aspect_TOL_DASH, 1.4));
                if (impl_->showChuckDeadZone) {
                    impl_->context->Display(impl_->deadZoneShape, AIS_Shaded, -1, Standard_False);
                }
            }
        }

        impl_->resultBounds.Add(gp_Pnt(0,-chuckOuterR,-chuckOuterR));
        impl_->resultBounds.Add(gp_Pnt(std::max(scene.displayLengthMm, tailX + chuckBodyLen),chuckOuterR,chuckOuterR));
        impl_->rebuildBendExclusionShapes(false);
        setOriginAxes(scene.profile);impl_->applyTubeVisibility();
        impl_->view->SetProj(-1.0, 1.0, 1.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
        fitAll();
        impl_->tubeInfoLabel->setText(QString("%1\n%2 placements × %3 repeats · Stock %4 mm · Used %5 mm · Remnant %6 mm\nLayout preview · profile bodies%7")
            .arg(QString::fromStdString(scene.stock.name)).arg(scene.placements.size()).arg(scene.stock.repeats)
            .arg(scene.stock.lengthMm).arg(scene.stock.usedSpanMm).arg(scene.stock.lengthMm-scene.stock.usedSpanMm)
            .arg(scene.displayLengthMm<scene.stock.lengthMm?" · Remnant continues beyond view":""));
        impl_->tubeInfoLabel->setVisible(impl_->showTubeInfo);layoutViewCaptions();update();return true;
    } catch(const Standard_Failure &failure) {
        showResultUnavailable(QString("3D display failed: %1").arg(failure.GetMessageString()));return false;
    }
#else
    showResultUnavailable("3D viewer is unavailable");return false;
#endif
}
void TubeViewerWidget::showResultUnavailable(const QString& reason) {
    clearAll();impl_->resultId="unavailable";
    impl_->tubeInfoLabel->setText("Result preview unavailable\n"+reason);
    impl_->tubeInfoLabel->show();layoutViewCaptions();
}
void TubeViewerWidget::highlightResultPlacement(const QString& placementId) {
#ifdef LTC_HAS_OCCT
    if(impl_->context.IsNull())return;
    for(const auto &body:impl_->resultBodies) {
        body.shape->SetColor(body.id==placementId?Quantity_Color(Impl::kSelectedColor):body.color);
        impl_->context->Redisplay(body.shape,Standard_False);
    }
    for(const auto &[fid,id]:impl_->resultFeaturePlacement)impl_->setFeatureSelected(fid,id==placementId);
    impl_->safeRedraw();update();
#else
    (void)placementId;
#endif
}
void TubeViewerWidget::setMergePlacementRange(bool active,const std::vector<std::string>& ids) {
    // The Result caption has a third explanatory line at the banner's y=55.
    // Keep its first two lines visible, with the full text in its tooltip.
    auto* caption=impl_->tubeInfoLabel;
    if(active&&caption->text().count('\n')>=2) {
        caption->setProperty("mergeFullText",caption->text());caption->setToolTip(caption->text());
        caption->setText(caption->text().split('\n').mid(0,2).join('\n'));caption->adjustSize();
    } else if(!active&&impl_->mergePicking) {
        const auto full=caption->property("mergeFullText").toString();
        if(!full.isEmpty()&&caption->text()==full.split('\n').mid(0,2).join('\n')){caption->setText(full);caption->adjustSize();}
        caption->setProperty("mergeFullText",QVariant());
    }
    impl_->mergePicking=active;QStringList selected;
    for(const auto& id:ids)selected<<QString::fromStdString(id);
    setProperty("mergePlacementSelection",selected);
#ifdef LTC_HAS_OCCT
    if(impl_->context.IsNull())return;
    for(const auto& body:impl_->resultBodies) {
        body.shape->SetColor(selected.contains(body.id)?Quantity_Color(.075,.16,.74,Quantity_TOC_RGB):body.color);
        impl_->context->Redisplay(body.shape,Standard_False);
    }
    impl_->safeRedraw();update();
#endif
}

void TubeViewerWidget::showResultContourState(const std::vector<std::string>& order,
    const std::set<std::string>& selected,const QString& active,bool manual) {
    impl_->resultManual=manual;
    QStringList displayOrder,displaySelection;
    for(const auto &id:order)displayOrder<<QString::fromStdString(id);
    for(const auto &id:selected)displaySelection<<QString::fromStdString(id);
    setProperty("resultReviewOrder",displayOrder);setProperty("resultReviewSelection",displaySelection);
    setProperty("resultReviewActive",active);setProperty("resultReviewManual",manual);
    if(auto *scene=findChild<QWidget*>("layerReviewScene"))scene->update();
#ifdef LTC_HAS_OCCT
    if(impl_->context.IsNull() || impl_->view.IsNull())return;
    impl_->applyTubeVisibility();
    for(const auto &[fid,id]:impl_->resultFeatureContour) {
        const auto position=std::find(order.begin(),order.end(),id.toStdString());
        const bool picked=position!=order.end();
        const bool marked=selected.contains(id.toStdString());
        const bool current=id==active;
        const auto shapes=impl_->featureIdToShapeIdx.find(fid);
        if(shapes!=impl_->featureIdToShapeIdx.end())for(int index:shapes->second) {
            auto &shape=impl_->toolpathShapes[index];
            const auto rawColor=manual?Quantity_Color(picked?Quantity_NOC_GREEN:Quantity_NOC_GRAY50):
                marked?Quantity_Color(Quantity_NOC_YELLOW):impl_->toolpathBaseColors[index];
            const auto cwIt=impl_->camWires.find(index);
            const bool isRaw=(cwIt!=impl_->camWires.end()&&cwIt->second.rawReference);
            const auto color=impl_->adaptWireColor(rawColor,isRaw);
            shape->Attributes()->SetWireAspect(new Prs3d_LineAspect(color,
                marked||current?Aspect_TOL_DASH:Aspect_TOL_SOLID,shape->Width()));
            impl_->context->Redisplay(shape,Standard_False);
        }
        for(auto &label:impl_->serialLabels)if(label.featureId==fid) {
            label.selected = marked;
            const int ordNum = manual ? label.resultOrdinal : static_cast<int>(std::distance(order.begin(),position))+1;
            if (label.yellowSublabel) {
                const int us = label.customResultText.indexOf('_');
                const QString suffix = us >= 0 ? label.customResultText.mid(us) : QString();
                label.widget->setText(picked ? QString("%1%2").arg(ordNum).arg(suffix) : QString());
                label.widget->setStyleSheet(impl_->serialStyle(marked, true));
            } else {
                const bool legacyArrow = current && !impl_->simActive;
                label.widget->setText(picked ? QString(legacyArrow ? "▼ %1" : "%1").arg(ordNum) : QString());
                label.widget->setStyleSheet(legacyArrow
                    ? (impl_->isLightViewport()
                        ? QStringLiteral("QLabel {color:#DC2626;background:#FEE2E2;border:1px solid #DC2626;padding:0px 3px;border-radius:2px;font-weight:bold;}")
                        : QStringLiteral("QLabel {color:#ff3b30;background:black;}"))
                    : impl_->serialStyle(marked, false));
            }
        }
    }
    impl_->updateSerialLabelPositions();impl_->safeRedraw();update();
    if(auto *scene=findChild<QWidget*>("layerReviewScene")) {
        scene->raise();
        for(const auto &name:{"placementStrip","camPlayback","manualSortBar"})
            if(auto *control=findChild<QWidget*>(name);control&&!control->isHidden())control->raise();
    }
#else
    (void)order;(void)selected;(void)active;
#endif
}

void TubeViewerWidget::highlightFeatures(const std::set<int>& featureIds) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    clearHighlight();

    for (int featureId : featureIds) {
        impl_->setFeatureSelected(featureId, true);
    }

    // Ống sang xanh dương khi TẤT CẢ feature đang được chọn. Suy ra từ state nên
    // không cần cờ riêng để nhớ "lần trước người dùng click vào ống".
    if (!impl_->tubeShape.IsNull()) {
        const bool allSelected = !impl_->featureIdToShapeIdx.empty() &&
                                 featureIds.size() >= impl_->featureIdToShapeIdx.size();
        impl_->tubeShape->SetColor(allSelected ? Quantity_Color(Impl::kSelectedColor) : impl_->baseTubeBodyColor());
        impl_->context->Redisplay(impl_->tubeShape, Standard_False);
    }

    impl_->highlightedFeatureIds = featureIds;
    impl_->safeRedraw();
    update();
#else
    (void)featureIds;
#endif
}

void TubeViewerWidget::clearHighlight() {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    for (int featureId : impl_->highlightedFeatureIds) {
        impl_->setFeatureSelected(featureId, false);
    }
    impl_->highlightedFeatureIds.clear();
    for (const auto& [contour, indices] : impl_->camContourToShapeIdx) {
        (void)contour;
        for (const int index : indices) {
            if (index < 0 || index >= static_cast<int>(impl_->toolpathShapes.size())) continue;
            auto& shape = impl_->toolpathShapes[index];
            if (shape.IsNull()) continue;
            const auto baseCol = index < static_cast<int>(impl_->toolpathBaseColors.size())
                ? impl_->toolpathBaseColors[index] : Quantity_Color(Quantity_NOC_GREEN);
            const auto cwIt = impl_->camWires.find(index);
            const bool rawRef = (cwIt != impl_->camWires.end() && cwIt->second.rawReference);
            const auto color = impl_->adaptWireColor(baseCol, rawRef);
            shape->Attributes()->SetWireAspect(new Prs3d_LineAspect(color, Aspect_TOL_SOLID, shape->Width()));
            impl_->context->Redisplay(shape, Standard_False);
        }
    }
    for (auto& label : impl_->serialLabels) {
        if (label.contour) {
            label.selected = false;
            label.widget->setStyleSheet(impl_->serialStyle(false, label.yellowSublabel));
        }
    }
    impl_->safeRedraw();
    update();
#endif
}

void TubeViewerWidget::highlightContours(const std::set<ContourRef>& refs) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    clearHighlight();
    for (const auto& ref : refs) {
        const auto found = impl_->camContourToShapeIdx.find(ref);
        if (found == impl_->camContourToShapeIdx.end()) continue;
        for (const int index : found->second) {
            if (index < 0 || index >= static_cast<int>(impl_->toolpathShapes.size())) continue;
            auto& shape = impl_->toolpathShapes[index];
            if (shape.IsNull()) continue;
            const auto baseCol = index < static_cast<int>(impl_->toolpathBaseColors.size())
                ? impl_->toolpathBaseColors[index] : Quantity_Color(Quantity_NOC_GREEN);
            const auto cwIt = impl_->camWires.find(index);
            const bool rawRef = (cwIt != impl_->camWires.end() && cwIt->second.rawReference);
            const auto color = impl_->adaptWireColor(baseCol, rawRef);
            shape->Attributes()->SetWireAspect(new Prs3d_LineAspect(
                color, Aspect_TOL_DOT, shape->Width()));
            impl_->context->Redisplay(shape, Standard_False);
        }
        for (auto& label : impl_->serialLabels)
            if (label.contour && *label.contour == ref) {
                label.selected = true;
                label.widget->setStyleSheet(impl_->serialStyle(true, label.yellowSublabel));
            }
    }
    impl_->safeRedraw();
    update();
#else
    (void)refs;
#endif
}

void TubeViewerWidget::setOriginAxes(const TubeProfile& profile) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;

    if (!impl_->originAxes.IsNull()) {
        impl_->context->Remove(impl_->originAxes, Standard_False);
        impl_->originAxes.Nullify();
    }

    // Gốc phôi là (0,0,0) và trục ống là +X: normalizeOrientation() trong
    // OcctTubeAnalyzer biến đổi shape để trục ống trùng +X đi qua gốc, và
    // displayTube() dựng hình trụ từ x=0 tới x=length. Nên trục vẽ ở đây nằm
    // đúng mặt đầu ống đang hiển thị.
    Handle(Geom_Axis2Placement) placement = new Geom_Axis2Placement(
        gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1), gp_Dir(1, 0, 0));
    impl_->originAxes = new AIS_Trihedron(placement);

    // Dài trục theo kích thước tiết diện để luôn đọc được ở mức zoom vừa ống.
    const double halfSection = profile.isRound()
        ? profile.outerRadius
        : (profile.width > profile.height ? profile.width : profile.height) / 2.0;
    // 0.8× nửa tiết diện (~20mm trên ống D51), khớp tỷ lệ bộ trục của TubeKit.
    // Gốc (0,0,0) là TÂM mặt đầu nên nằm trong lòng vật liệu — trục càng dài thì
    // mũi X càng đâm sâu vào thân ống và đọc ra như thể gốc bị lùi vào trong.
    impl_->originAxes->SetSize(halfSection > 0.0 ? 0.8 * halfSection : 20.0);
    if (impl_->smartDrawMode) {
        impl_->originAxes->SetZLayer(Graphic3d_ZLayerId_Top);
        impl_->originAxes->SetDatumDisplayMode(Prs3d_DM_Shaded);
        impl_->originAxes->SetDatumPartColor(Prs3d_DP_XAxis, Quantity_NOC_RED);
        impl_->originAxes->SetDatumPartColor(Prs3d_DP_YAxis, Quantity_NOC_GREEN1);
        impl_->originAxes->SetDatumPartColor(Prs3d_DP_ZAxis, Quantity_NOC_BLUE1);
        impl_->originAxes->SetArrowColor(Prs3d_DP_XAxis, Quantity_NOC_RED);
        impl_->originAxes->SetArrowColor(Prs3d_DP_YAxis, Quantity_NOC_GREEN1);
        impl_->originAxes->SetArrowColor(Prs3d_DP_ZAxis, Quantity_NOC_BLUE1);
        impl_->originAxes->SetTextColor(Prs3d_DP_XAxis, Quantity_NOC_RED);
        impl_->originAxes->SetTextColor(Prs3d_DP_YAxis, Quantity_NOC_GREEN1);
        impl_->originAxes->SetTextColor(Prs3d_DP_ZAxis, Quantity_NOC_BLUE1);
    }

    impl_->applyOriginAxesVisibility();
#else
    (void)profile;
#endif
}

void TubeViewerWidget::setShowOriginAxes(bool visible) {
    impl_->showOriginAxes = visible;
    impl_->applyOriginAxesVisibility();
    update();
}

void TubeViewerWidget::setShowFeatureLabels(bool visible) {
    impl_->showFeatureLabels = visible;
    impl_->applyFeatureLabelsVisibility();
    update();
}

void TubeViewerWidget::setShowPathStarts(bool visible) {
    impl_->showPathStarts=visible;
    impl_->updateSerialLabelPositions();
    update();
}

void TubeViewerWidget::setViewPreset(const QString& preset) {
#ifdef LTC_HAS_OCCT
    if(impl_->view.IsNull())return;
    if (impl_->smartDrawMode) {
        if (preset == "front") {
            impl_->view->SetProj(0.0, -1.0, 0.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
        } else if (preset == "rear") {
            impl_->view->SetProj(0.0, 1.0, 0.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
        } else if (preset == "bottom") {
            impl_->view->SetProj(0.0, 0.0, 1.0);
            impl_->view->SetUp(0.0, 1.0, 0.0);
        } else if (preset == "top") {
            impl_->view->SetProj(0.0, 0.0, -1.0);
            impl_->view->SetUp(0.0, -1.0, 0.0);
        } else if (preset == "left") {
            impl_->view->SetProj(-1.0, 0.0, 0.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
        } else if (preset == "right") {
            impl_->view->SetProj(1.0, 0.0, 0.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
        } else if (preset == "full") {
            impl_->view->SetProj(1.0, -1.0, 1.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
        } else if (preset != "adapt" && preset != "fit") {
            return;
        }
        if (!impl_->safeMustBeResized()) {
            impl_->pendingSmartFit = true;
            return;
        }
        impl_->pendingSmartFit = false;
        if (!impl_->smartFitBounds.IsVoid()) {
            impl_->view->FitAll(impl_->smartFitBounds, 0.10, Standard_False);
        } else {
            impl_->view->FitAll(0.10, Standard_False);
        }
        impl_->safeRedraw();
        update();
        return;
    }
    if(preset == "adapt" || preset == "fit") { fitAll(); impl_->updateSerialLabelPositions(); return; }
    // OCCT's documented Z-up aliases; source tube length is the X axis.
    const std::map<QString,V3d_TypeOfOrientation> directions{
        {"front",V3d_Xneg},{"rear",V3d_Xpos},{"left",V3d_Yneg},
        {"right",V3d_Ypos},{"top",V3d_Zpos},{"bottom",V3d_Zneg},
        {"full",V3d_XnegYnegZpos}};
    const auto found=directions.find(preset);
    if(found==directions.end())return;
    impl_->view->SetProj(found->second,Standard_False);
    fitAll();impl_->updateSerialLabelPositions();
#else
    (void)preset;
#endif
}

void TubeViewerWidget::setShowTube(bool visible) {
    // Store before any early return so toggling before an import still takes
    // effect on the next display* call.
    impl_->showTube = visible;
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull()) return;
    if (!impl_->tubeShape.IsNull()) {
        if (visible) impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);
        else impl_->context->Erase(impl_->tubeShape, Standard_False);
        impl_->safeRedraw();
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
    impl_->safeRedraw();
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
        impl_->safeRedraw();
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

    // Bộ trục gốc phôi phải đi theo phôi, không neo vào hệ máy. Dùng đúng
    // `combined` như ống: gốc dính ở tâm mặt đầu, và trục Y/Z quay cùng ống nên
    // đọc được vị trí góc hiện tại. Cone laser thì KHÔNG dịch vì nó là đầu cắt
    // của máy, đứng yên trong hệ máy.
    if (!impl_->originAxes.IsNull()) {
        impl_->context->SetLocation(impl_->originAxes, TopLoc_Location(combined));
    }

    // Update laser marker color
    if (!impl_->laserMarker.IsNull()) {
        Quantity_NameOfColor color = laserOn ? Quantity_NOC_RED : Quantity_NOC_GREEN;
        impl_->laserMarker->SetColor(color);
        impl_->context->Redisplay(impl_->laserMarker, Standard_False);
    }

    // Single Redraw for entire frame
    impl_->safeRedraw();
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
    impl_->safeRedraw();
#else
    (void)tubeRadius; (void)standoff;
#endif
}

void TubeViewerWidget::setActiveCuttingHeadPreset(const CuttingHeadPreset &preset) {
    if (impl_->activeHeadPreset == preset) return;
    impl_->activeHeadPreset = preset;
    if (!preset.name.empty()) {
        impl_->simHeadModel = QString::fromStdString(preset.name);
    }
#ifdef LTC_HAS_OCCT
    if (!impl_->simHeadShape.IsNull() && !impl_->context.IsNull()) {
        impl_->context->Remove(impl_->simHeadShape, Standard_False);
        impl_->simHeadShape.Nullify();
    }
#endif
    impl_->builtSimHeadPreset = {};
    impl_->simHeadUsing3DFile = false;
}

void TubeViewerWidget::setSystemDisplayPrefs(CircleExpressionMode circleMode, SystemUnitMode unitMode) {
    if (impl_->circleExprMode == circleMode && impl_->systemUnitMode == unitMode) return;
    impl_->circleExprMode = circleMode;
    impl_->systemUnitMode = unitMode;
    if (impl_->currentProfile.length > 0.0 && impl_->currentProfile.wallThickness > 0.0 &&
        impl_->resultId.isEmpty()) {
        setTubeInfo(impl_->currentProfile, impl_->lastNominalCornerRadiusMm);
    }
}

void TubeViewerWidget::applyDynamicSimulationPose(const SimPose4Axis &pose,
                                                  const std::vector<SimPolylineChain> &travelLinks,
                                                  const QString &headModel) {
    if (!pose.valid) {
        clearDynamicSimulationPose();
        return;
    }
    impl_->simActive = true;
    impl_->simChuckDeg = pose.chuckRotationDeg;
    impl_->simHeadModel = headModel.isEmpty()
                              ? (impl_->activeHeadPreset.name.empty()
                                     ? QStringLiteral("BC.BM03E.1002")
                                     : QString::fromStdString(impl_->activeHeadPreset.name))
                              : headModel;
    impl_->lastSimPose = pose;
    impl_->simWhiteTrailCount = static_cast<int>(pose.completedCutTrails.size());
    impl_->simTravelWireCount = static_cast<int>(travelLinks.size());

    if (impl_->simCollisionBanner) {
        if (pose.headCollision) {
            const QString reason = pose.collisionDetail.empty()
                                       ? QStringLiteral("Head-section clearance violation")
                                       : QString::fromStdString(pose.collisionDetail);
            impl_->simCollisionBanner->setText(
                QStringLiteral("⚠ Head collision (%1): %2").arg(impl_->simHeadModel, reason));
            impl_->simCollisionBanner->adjustSize();
            const int bannerY = (impl_->floatingViewBar && impl_->floatingViewBar->isVisible()) ? 44 : 10;
            impl_->simCollisionBanner->move(qMax(12, width() - impl_->simCollisionBanner->width() - 14), bannerY);
            impl_->simCollisionBanner->show();
            impl_->simCollisionBanner->raise();
        } else {
            impl_->simCollisionBanner->hide();
        }
    }

#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->context.IsNull() || impl_->view.IsNull()) return;

    // 1. Lazily create or rebuild 3D cutting head along +Y_cam from activeHeadPreset (associated 3D file or multi-tier revolution)
    if (!impl_->simHeadShape.IsNull() && !(impl_->builtSimHeadPreset == impl_->activeHeadPreset)) {
        impl_->context->Remove(impl_->simHeadShape, Standard_False);
        impl_->simHeadShape.Nullify();
    }
    if (impl_->simHeadShape.IsNull()) {
        TopoDS_Shape loaded3D;
        impl_->simHeadUsing3DFile = false;
        if (!impl_->activeHeadPreset.associated3DFile.empty()) {
            try {
                const auto p = std::filesystem::u8path(impl_->activeHeadPreset.associated3DFile);
                if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p)) {
                    QString ext = QString::fromStdWString(p.extension().wstring()).toLower();
                    const QByteArray utf8Path = QString::fromStdWString(p.wstring()).toUtf8();
                    if (ext == QStringLiteral(".step") || ext == QStringLiteral(".stp")) {
                        STEPControl_Reader reader;
                        if (reader.ReadFile(utf8Path.constData()) == IFSelect_RetDone) {
                            reader.TransferRoots();
                            loaded3D = reader.OneShape();
                        }
                    } else if (ext == QStringLiteral(".igs") || ext == QStringLiteral(".iges")) {
                        IGESControl_Reader reader;
                        if (reader.ReadFile(utf8Path.constData()) == IFSelect_RetDone) {
                            reader.TransferRoots();
                            loaded3D = reader.OneShape();
                        }
                    } else if (ext == QStringLiteral(".brep") || ext == QStringLiteral(".brp")) {
                        BRep_Builder bb;
                        BRepTools::Read(loaded3D, utf8Path.constData(), bb);
                    } else if (ext == QStringLiteral(".stl")) {
                        QFile stlFile(QString::fromStdWString(p.wstring()));
                        if (stlFile.open(QIODevice::ReadOnly)) {
                            const QByteArray bytes = stlFile.readAll();
                            BRep_Builder bb;
                            TopoDS_Compound stlComp;
                            bb.MakeCompound(stlComp);
                            int triCount = 0;
                            if (bytes.size() >= 84) {
                                quint32 nTri = 0;
                                std::memcpy(&nTri, bytes.constData() + 80, sizeof(quint32));
                                if (static_cast<qint64>(84) + static_cast<qint64>(nTri) * 50 == bytes.size() && nTri > 0 && nTri <= 50000) {
                                    for (quint32 t = 0; t < nTri; ++t) {
                                        float v[9]{};
                                        std::memcpy(v, bytes.constData() + 84 + t * 50 + 12, sizeof(v));
                                        gp_Pnt a(v[0], v[1], v[2]), b(v[3], v[4], v[5]), c(v[6], v[7], v[8]);
                                        if (a.Distance(b) > 1e-4 && b.Distance(c) > 1e-4 && c.Distance(a) > 1e-4) {
                                            BRepBuilderAPI_MakePolygon poly(a, b, c, Standard_True);
                                            if (poly.IsDone()) {
                                                BRepBuilderAPI_MakeFace mf(poly.Wire(), Standard_True);
                                                if (mf.IsDone()) {
                                                    bb.Add(stlComp, mf.Face());
                                                    ++triCount;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            if (triCount == 0) {
                                const QString text = QString::fromUtf8(bytes);
                                const QStringList lines = text.split('\n');
                                std::vector<gp_Pnt> cur;
                                for (const QString &rawLine : lines) {
                                    const QString trimmed = rawLine.trimmed();
                                    if (trimmed.startsWith(QStringLiteral("vertex"), Qt::CaseInsensitive)) {
                                        const QStringList parts = trimmed.split(' ', Qt::SkipEmptyParts);
                                        if (parts.size() >= 4) {
                                            cur.emplace_back(parts[1].toDouble(), parts[2].toDouble(), parts[3].toDouble());
                                            if (cur.size() == 3) {
                                                if (cur[0].Distance(cur[1]) > 1e-4 && cur[1].Distance(cur[2]) > 1e-4 &&
                                                    cur[2].Distance(cur[0]) > 1e-4) {
                                                    BRepBuilderAPI_MakePolygon poly(cur[0], cur[1], cur[2], Standard_True);
                                                    if (poly.IsDone()) {
                                                        BRepBuilderAPI_MakeFace mf(poly.Wire(), Standard_True);
                                                        if (mf.IsDone()) {
                                                            bb.Add(stlComp, mf.Face());
                                                            ++triCount;
                                                        }
                                                    }
                                                }
                                                cur.clear();
                                            }
                                        }
                                    }
                                }
                            }
                            if (triCount > 0) loaded3D = stlComp;
                        }
                    }
                    if (!loaded3D.IsNull()) {
                        Bnd_Box bbox;
                        BRepBndLib::Add(loaded3D, bbox);
                        if (!bbox.IsVoid()) {
                            Standard_Real xmin = 0, ymin = 0, zmin = 0, xmax = 0, ymax = 0, zmax = 0;
                            bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
                            gp_Trsf alignTip;
                            alignTip.SetTranslation(gp_Vec(-0.5 * (xmin + xmax), -ymin, -0.5 * (zmin + zmax)));
                            loaded3D = BRepBuilderAPI_Transform(loaded3D, alignTip, Standard_True).Shape();
                            impl_->simHeadUsing3DFile = true;
                        } else {
                            loaded3D.Nullify();
                        }
                    }
                }
            } catch (...) {
                loaded3D.Nullify();
            }
        }

        TopoDS_Shape finalHeadShape = loaded3D;
        if (finalHeadShape.IsNull()) {
            BRep_Builder builder;
            TopoDS_Compound headComp;
            builder.MakeCompound(headComp);
            // Focal laser beam tip (-1.2 .. 0.0)
            builder.Add(headComp, BRepPrimAPI_MakeCylinder(
                gp_Ax2(gp_Pnt(0.0, -1.2, 0.0), gp_Dir(0.0, 1.0, 0.0)), 0.85, 1.2).Shape());

            const auto &tiers = impl_->activeHeadPreset.tiers.empty()
                                    ? builtinCuttingHeadPresets().front().tiers
                                    : impl_->activeHeadPreset.tiers;
            double cumY = 0.0;
            for (std::size_t rev = 0; rev < tiers.size(); ++rev) {
                const auto &tier = tiers[tiers.size() - 1 - rev];
                const double rBot = std::max(0.4, 0.5 * tier.bottomDiaMm);
                const double rTop = std::max(0.4, 0.5 * tier.topDiaMm);
                const double h = std::max(0.2, tier.heightMm);
                if (std::abs(rTop - rBot) <= 1e-4) {
                    builder.Add(headComp, BRepPrimAPI_MakeCylinder(
                        gp_Ax2(gp_Pnt(0.0, cumY, 0.0), gp_Dir(0.0, 1.0, 0.0)), rBot, h).Shape());
                } else {
                    builder.Add(headComp, BRepPrimAPI_MakeCone(
                        gp_Ax2(gp_Pnt(0.0, cumY, 0.0), gp_Dir(0.0, 1.0, 0.0)), rBot, rTop, h).Shape());
                }
                cumY += h;
            }
            finalHeadShape = headComp;
        }

        impl_->builtSimHeadPreset = impl_->activeHeadPreset;
        impl_->simHeadShape = new AIS_Shape(finalHeadShape);
        ++impl_->simDynamicShapeAllocCount;
        impl_->simHeadShape->SetZLayer(Graphic3d_ZLayerId_Top);
        impl_->simHeadShape->Attributes()->SetFaceBoundaryDraw(Standard_True);
        impl_->simHeadShape->Attributes()->SetFaceBoundaryAspect(
            new Prs3d_LineAspect(Quantity_Color(0.08, 0.02, 0.02, Quantity_TOC_RGB), Aspect_TOL_SOLID, 1.2));
        impl_->context->Display(impl_->simHeadShape, AIS_Shaded, -1, Standard_False);
    }

    Quantity_Color headCol(0.92, 0.02, 0.02, Quantity_TOC_RGB); // TubeKit bright red Cut/Lead
    double headTransp = 0.0;
    if (pose.headCollision) {
        headCol = Quantity_Color(1.0, 0.06, 0.35, Quantity_TOC_RGB);
    } else if (pose.role == SimMotionRole::Mark) {
        headCol = Quantity_Color(1.0, 0.62, 0.0, Quantity_TOC_RGB);
    } else if (pose.role == SimMotionRole::Travel || pose.role == SimMotionRole::MicrojointGap) {
        headCol = Quantity_Color(0.75, 0.25, 0.20, Quantity_TOC_RGB);
        headTransp = 0.18;
    }
    impl_->simHeadShape->SetColor(headCol);
    impl_->simHeadShape->SetTransparency(headTransp);
    gp_Trsf headTrsf;
    headTrsf.SetTranslation(gp_Vec(pose.worldHeadTip.x, pose.worldHeadTip.y, pose.worldHeadTip.z));
    impl_->context->SetLocation(impl_->simHeadShape, TopLoc_Location(headTrsf));
    impl_->context->Redisplay(impl_->simHeadShape, Standard_False);

    // 2. Rotate tube, nested placement bodies, and contour wires by rotary chuck A around X_cam
    gp_Trsf chuckRot;
    chuckRot.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                         pose.chuckRotationDeg * M_PI / 180.0);
    const TopLoc_Location chuckLoc(chuckRot);
    if (!impl_->tubeShape.IsNull()) impl_->context->SetLocation(impl_->tubeShape, chuckLoc);
    for (const auto &body : impl_->resultBodies) {
        if (!body.shape.IsNull()) impl_->context->SetLocation(body.shape, chuckLoc);
    }
    for (const auto &wire : impl_->toolpathShapes) {
        if (!wire.IsNull()) impl_->context->SetLocation(wire, chuckLoc);
    }
    for (const auto &ov : impl_->viewOverlays) {
        if (!ov.IsNull()) impl_->context->SetLocation(ov, chuckLoc);
    }
    if (!impl_->originAxes.IsNull()) {
        impl_->context->SetLocation(impl_->originAxes, chuckLoc);
    }
    if (!impl_->chuckShape.IsNull()) {
        impl_->context->SetLocation(impl_->chuckShape, chuckLoc);
    }
    if (!impl_->deadZoneShape.IsNull()) {
        impl_->context->SetLocation(impl_->deadZoneShape, chuckLoc);
    }

    // 3. Render progressive bright white (#ffffff) completed cut/mark trail (reusing AIS_Shape & VBOs)
    std::size_t totalTrailPts = 0;
    Vec3 trailTip{0.0, 0.0, 0.0};
    for (const auto &ch : pose.completedCutTrails) {
        if (ch.size() >= 2) {
            totalTrailPts += ch.size();
            trailTip = ch.back();
        }
    }
    const auto trailKey = std::make_tuple(pose.completedCutTrails.size(), totalTrailPts,
                                          std::round(trailTip.x * 1e4), std::round(trailTip.y * 1e4),
                                          std::round(trailTip.z * 1e4));
    if (totalTrailPts == 0) {
        if (!impl_->simWhiteTrailShape.IsNull()) {
            impl_->context->Erase(impl_->simWhiteTrailShape, Standard_False);
        }
        impl_->lastTrailGeomKey = {0, 0, 0.0, 0.0, 0.0};
    } else {
        if (impl_->simWhiteTrailShape.IsNull() || trailKey != impl_->lastTrailGeomKey) {
            BRep_Builder builder;
            TopoDS_Compound trailComp;
            builder.MakeCompound(trailComp);
            int edgeAdded = 0;
            for (const auto &chain : pose.completedCutTrails) {
                if (chain.size() < 2) continue;
                BRepBuilderAPI_MakeWire mw;
                for (std::size_t i = 0; i + 1 < chain.size(); ++i) {
                    const gp_Pnt p0(chain[i].x, chain[i].y, chain[i].z);
                    const gp_Pnt p1(chain[i + 1].x, chain[i + 1].y, chain[i + 1].z);
                    if (p0.Distance(p1) <= 1e-5) continue;
                    mw.Add(BRepBuilderAPI_MakeEdge(p0, p1));
                    ++edgeAdded;
                }
                if (mw.IsDone()) builder.Add(trailComp, mw.Wire());
            }
            if (edgeAdded > 0) {
                if (impl_->simWhiteTrailShape.IsNull()) {
                    impl_->simWhiteTrailShape = new AIS_Shape(trailComp);
                    ++impl_->simDynamicShapeAllocCount;
                    impl_->simWhiteTrailShape->SetZLayer(Graphic3d_ZLayerId_Top);
                    const Quantity_Color trailCol = impl_->isLightViewport()
                        ? Quantity_Color(0.06, 0.09, 0.16, Quantity_TOC_sRGB)
                        : Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB);
                    impl_->simWhiteTrailShape->Attributes()->SetWireAspect(
                        new Prs3d_LineAspect(trailCol, Aspect_TOL_SOLID, 3.6));
                    impl_->context->Display(impl_->simWhiteTrailShape, AIS_WireFrame, -1, Standard_False);
                } else {
                    impl_->simWhiteTrailShape->SetShape(trailComp);
                    impl_->context->Display(impl_->simWhiteTrailShape, AIS_WireFrame, -1, Standard_False);
                    impl_->context->Redisplay(impl_->simWhiteTrailShape, Standard_False);
                }
                impl_->lastTrailGeomKey = trailKey;
            }
        }
        if (!impl_->simWhiteTrailShape.IsNull()) {
            impl_->context->SetLocation(impl_->simWhiteTrailShape, chuckLoc);
        }
    }

    // 4. Render dashed lifted rapid Travel air-links (reusing cached AIS_Shape across trajectory ticks)
    const bool showTravelLinks = !travelLinks.empty() &&
        (pose.role == SimMotionRole::Travel || pose.role == SimMotionRole::MicrojointGap ||
         (impl_->viewFlags.contains("travel") && impl_->viewFlags.at("travel")));
    if (!showTravelLinks) {
        if (!impl_->simTravelShape.IsNull() && impl_->simTravelDisplayed) {
            impl_->context->Erase(impl_->simTravelShape, Standard_False);
            impl_->simTravelDisplayed = false;
        }
    } else {
        std::size_t totalTravelPts = 0;
        Vec3 travelEnd{0.0, 0.0, 0.0};
        for (const auto &tl : travelLinks) {
            if (tl.points.size() >= 2) {
                totalTravelPts += tl.points.size();
                travelEnd = tl.points.back();
            }
        }
        const auto travelKey = std::make_tuple(travelLinks.size(), totalTravelPts,
                                               std::round(travelEnd.x * 1e3), std::round(travelEnd.y * 1e3),
                                               std::round(travelEnd.z * 1e3));
        if (impl_->simTravelShape.IsNull() || travelKey != impl_->lastTravelGeomKey) {
            BRep_Builder builder;
            TopoDS_Compound travelComp;
            builder.MakeCompound(travelComp);
            int tEdges = 0;
            for (const auto &tl : travelLinks) {
                if (tl.points.size() < 2) continue;
                BRepBuilderAPI_MakeWire mw;
                for (std::size_t i = 0; i + 1 < tl.points.size(); ++i) {
                    const gp_Pnt p0(tl.points[i].x, tl.points[i].y, tl.points[i].z);
                    const gp_Pnt p1(tl.points[i + 1].x, tl.points[i + 1].y, tl.points[i + 1].z);
                    if (p0.Distance(p1) <= 1e-5) continue;
                    mw.Add(BRepBuilderAPI_MakeEdge(p0, p1));
                    ++tEdges;
                }
                if (mw.IsDone()) builder.Add(travelComp, mw.Wire());
            }
            if (tEdges > 0) {
                if (impl_->simTravelShape.IsNull()) {
                    impl_->simTravelShape = new AIS_Shape(travelComp);
                    ++impl_->simDynamicShapeAllocCount;
                    impl_->simTravelShape->SetZLayer(Graphic3d_ZLayerId_Top);
                    const Quantity_Color travCol = impl_->isLightViewport()
                        ? Quantity_Color(0.706, 0.325, 0.035, Quantity_TOC_sRGB)
                        : Quantity_Color(1.0, 0.85, 0.15, Quantity_TOC_RGB);
                    impl_->simTravelShape->Attributes()->SetWireAspect(
                        new Prs3d_LineAspect(travCol, Aspect_TOL_DASH, 1.5));
                } else {
                    impl_->simTravelShape->SetShape(travelComp);
                    impl_->context->Redisplay(impl_->simTravelShape, Standard_False);
                }
                impl_->lastTravelGeomKey = travelKey;
            }
        }
        if (!impl_->simTravelShape.IsNull()) {
            if (!impl_->simTravelDisplayed) {
                impl_->context->Display(impl_->simTravelShape, AIS_WireFrame, -1, Standard_False);
                impl_->simTravelDisplayed = true;
            }
            impl_->context->SetLocation(impl_->simTravelShape, chuckLoc);
        }
    }

    // 5. Render 3D collision warning ring at nozzle zone (reusing canonical cylinder via SetLocation)
    if (!pose.headCollision) {
        if (!impl_->simCollisionRingShape.IsNull() && impl_->simCollisionRingDisplayed) {
            impl_->context->Erase(impl_->simCollisionRingShape, Standard_False);
            impl_->simCollisionRingDisplayed = false;
        }
    } else {
        if (impl_->simCollisionRingShape.IsNull()) {
            TopoDS_Shape ring = BRepPrimAPI_MakeCylinder(
                gp_Ax2(gp_Pnt(0.0, 12.0, 0.0), gp_Dir(0.0, 1.0, 0.0)),
                16.0, 3.0).Shape();
            impl_->simCollisionRingShape = new AIS_Shape(ring);
            ++impl_->simDynamicShapeAllocCount;
            impl_->simCollisionRingShape->SetZLayer(Graphic3d_ZLayerId_Top);
            impl_->simCollisionRingShape->SetColor(Quantity_Color(1.0, 0.08, 0.08, Quantity_TOC_RGB));
            impl_->simCollisionRingShape->SetTransparency(0.35);
        }
        gp_Trsf ringTrsf;
        ringTrsf.SetTranslation(gp_Vec(pose.worldHeadTip.x, pose.worldHeadTip.y, pose.worldHeadTip.z));
        if (!impl_->simCollisionRingDisplayed) {
            impl_->context->Display(impl_->simCollisionRingShape, AIS_Shaded, -1, Standard_False);
            impl_->simCollisionRingDisplayed = true;
        }
        impl_->context->SetLocation(impl_->simCollisionRingShape, TopLoc_Location(ringTrsf));
    }

    impl_->updateSerialLabelPositions();
    impl_->safeRedraw();
    update();
#else
    (void)travelLinks;
#endif
}

void TubeViewerWidget::clearDynamicSimulationPose() {
    const bool wasActive = impl_->simActive;
    impl_->simActive = false;
    impl_->simChuckDeg = 0.0;
    impl_->simWhiteTrailCount = 0;
    impl_->simTravelWireCount = 0;
    impl_->simDynamicShapeAllocCount = 0;
    impl_->lastTrailGeomKey = {0, 0, 0.0, 0.0, 0.0};
    impl_->lastTravelGeomKey = {0, 0, 0.0, 0.0, 0.0};
    impl_->simTravelDisplayed = false;
    impl_->simCollisionRingDisplayed = false;
    impl_->lastSimPose = {};
    if (impl_->simCollisionBanner) impl_->simCollisionBanner->hide();
#ifdef LTC_HAS_OCCT
    if (!impl_->context.IsNull()) {
        for (Handle(AIS_Shape) *ptr : {&impl_->simHeadShape, &impl_->simWhiteTrailShape,
                                       &impl_->simTravelShape, &impl_->simCollisionRingShape}) {
            if (!ptr->IsNull()) {
                impl_->context->Remove(*ptr, Standard_False);
                ptr->Nullify();
            }
        }
        if (wasActive) {
            const TopLoc_Location home;
            if (!impl_->tubeShape.IsNull()) impl_->context->SetLocation(impl_->tubeShape, home);
            for (const auto &body : impl_->resultBodies) {
                if (!body.shape.IsNull()) impl_->context->SetLocation(body.shape, home);
            }
            for (const auto &wire : impl_->toolpathShapes) {
                if (!wire.IsNull()) impl_->context->SetLocation(wire, home);
            }
            for (const auto &ov : impl_->viewOverlays) {
                if (!ov.IsNull()) impl_->context->SetLocation(ov, home);
            }
            if (!impl_->originAxes.IsNull()) impl_->context->SetLocation(impl_->originAxes, home);
            if (!impl_->chuckShape.IsNull()) impl_->context->SetLocation(impl_->chuckShape, home);
            if (!impl_->deadZoneShape.IsNull()) impl_->context->SetLocation(impl_->deadZoneShape, home);
            impl_->updateSerialLabelPositions();
            impl_->safeRedraw();
            update();
        }
    }
#else
    (void)wasActive;
#endif
}

QJsonObject TubeViewerWidget::simulationDiagnostics() const {
    QJsonObject obj;
    obj.insert("active", impl_->simActive);
    obj.insert("headModel", impl_->simHeadModel);
    obj.insert("headTierCount", static_cast<int>(impl_->activeHeadPreset.tiers.size()));
    obj.insert("headTotalHeightMm", cuttingHeadTotalHeightMm(impl_->activeHeadPreset));
    obj.insert("headUsingAssociated3DFile", impl_->simHeadUsing3DFile);
    obj.insert("chuckRotationDeg", impl_->simChuckDeg);
    obj.insert("pct", impl_->lastSimPose.pct);
    obj.insert("headCollision", impl_->lastSimPose.headCollision);
    obj.insert("exceedsRotaryLimit", impl_->lastSimPose.exceedsRotaryLimit);
    obj.insert("collisionDetail", QString::fromStdString(impl_->lastSimPose.collisionDetail));
    obj.insert("whiteTrailCount", impl_->simWhiteTrailCount);
    obj.insert("travelWireCount", impl_->simTravelWireCount);
    obj.insert("simDynamicShapeAllocCount", impl_->simDynamicShapeAllocCount);
    obj.insert("pendingResize", impl_->pendingResize || !impl_->canRenderWindowSurface());
    obj.insert("role", static_cast<int>(impl_->lastSimPose.role));
    obj.insert("localNormalX", impl_->lastSimPose.localNormal.x);
    obj.insert("localNormalY", impl_->lastSimPose.localNormal.y);
    obj.insert("localNormalZ", impl_->lastSimPose.localNormal.z);
    obj.insert("worldTipX", impl_->lastSimPose.worldHeadTip.x);
    obj.insert("worldTipY", impl_->lastSimPose.worldHeadTip.y);
    obj.insert("worldTipZ", impl_->lastSimPose.worldHeadTip.z);
#ifdef LTC_HAS_OCCT
    obj.insert("hasHeadShape", !impl_->simHeadShape.IsNull());
    obj.insert("hasWhiteTrailShape", !impl_->simWhiteTrailShape.IsNull());
    obj.insert("sharedGraphicDriverId",
               QString::number(reinterpret_cast<quintptr>(impl_->graphicDriver.get())));
#else
    obj.insert("hasHeadShape", false);
    obj.insert("hasWhiteTrailShape", false);
    obj.insert("sharedGraphicDriverId", QStringLiteral("0"));
#endif
    return obj;
}

void TubeViewerWidget::clearAll() {
    clearDynamicSimulationPose();
    setViewContext(QString(),false);
    impl_->placedPathCount=0;impl_->placedSceneKey.clear();
    impl_->viewInventory={};impl_->viewScene.reset();refreshViewOverlays();
    impl_->resultId.clear();
    impl_->resultManual=false;
    impl_->clearSmartPreview();
    impl_->clearWrapPreview();
    showCamSceneStatus(QString(), false);
#ifdef LTC_HAS_OCCT
    impl_->camPartId.clear();
    impl_->camWires.clear();
    if (impl_->context.IsNull()) return;

    try {
        if (!impl_->tubeShape.IsNull()) {
            impl_->context->Remove(impl_->tubeShape, Standard_False);
            impl_->tubeShape.Nullify();
        }
        for (auto& s : impl_->toolpathShapes) {
            if (!s.IsNull()) impl_->context->Remove(s, Standard_False);
        }
        impl_->toolpathShapes.clear();
        impl_->toolpathBaseColors.clear();
        for(const auto &body:impl_->resultBodies)impl_->context->Remove(body.shape,Standard_False);
        impl_->resultBodies.clear();impl_->resultFeaturePlacement.clear();impl_->resultFeatureContour.clear();impl_->resultBounds.SetVoid();

        impl_->clearSerialLabels();
        impl_->clearPathStarts();

        if (!impl_->originAxes.IsNull()) {
            impl_->context->Remove(impl_->originAxes, Standard_False);
            impl_->originAxes.Nullify();
        }
        if (!impl_->chuckShape.IsNull()) {
            impl_->context->Remove(impl_->chuckShape, Standard_False);
            impl_->chuckShape.Nullify();
        }
        if (!impl_->deadZoneShape.IsNull()) {
            impl_->context->Remove(impl_->deadZoneShape, Standard_False);
            impl_->deadZoneShape.Nullify();
        }
        impl_->clearBendExclusionShapes();
        impl_->activeDeadZoneMm = 0.0;

        impl_->featureIdToShapeIdx.clear();
        impl_->camContourToShapeIdx.clear();
        impl_->highlightedFeatureIds.clear();

        if (isVisible() && !impl_->view.IsNull()) {
            impl_->safeRedraw();
        }
        update();
    } catch (const Standard_Failure&) {
    } catch (...) {
    }
#endif
}

void TubeViewerWidget::fitAll() {
#ifdef LTC_HAS_OCCT
    if (!impl_->view.IsNull()) {
        try {
            // Must call MustBeResized before FitAll to ensure OCCT knows current window size
            // (especially on first show, when resizeEvent may not have fired yet)
            if (!impl_->safeMustBeResized()) {
                impl_->pendingFitAll = true;
                return;
            }
            impl_->pendingFitAll = false;
            if(!impl_->resultBounds.IsVoid())impl_->view->FitAll(impl_->resultBounds,.20,Standard_False);
            else impl_->view->FitAll(0.05, Standard_False);
            // Fit both source and Result geometry into the usable area above the
            // placement/playback overlays. Camera scale is a projection height;
            // Pan takes screen pixels.
            const int topInset = impl_->resultBounds.IsVoid() ? 36 : 70;
            constexpr int bottomInset = 105;
            const int usableHeight = std::max(1, height()-topInset-bottomInset);
            auto camera = impl_->view->Camera();
            camera->SetScale(camera->Scale()*height()/usableHeight);
            impl_->view->Pan(0, (bottomInset-topInset)/2);
            impl_->safeRedraw();
            update();
        } catch (const Standard_Failure&) {
        } catch (...) {
        }
    }
#endif
}

// Task 1.1: Tube info overlay
void TubeViewerWidget::setTubeInfo(const TubeProfile& profile, std::optional<double> nominalCornerRadiusMm) {
    impl_->currentProfile = profile;
    impl_->lastNominalCornerRadiusMm = nominalCornerRadiusMm;
    if (!impl_->tubeInfoLabel) return;

    // Hide if profile is empty
    if (profile.length <= 0.0 || profile.wallThickness <= 0.0) {
        impl_->tubeInfoLabel->hide();
        layoutViewCaptions();
        return;
    }

    const SystemUnitMode unitMode = impl_->systemUnitMode;
    const CircleExpressionMode circleMode = impl_->circleExprMode;
    const QString unitTag = QString::fromLatin1(systemUnitSuffix(unitMode));
    const auto toDisp = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };

    // Format text based on profile type
    const auto fmtLen = [](double len) {
        if (std::abs(len - std::round(len)) < 1e-4) {
            return QString::number(std::round(len), 'f', 0);
        }
        QString s = QString::number(len, 'f', 3);
        while (s.contains('.') && (s.endsWith('0') || s.endsWith('.'))) {
            const bool wasDot = s.endsWith('.');
            s.chop(1);
            if (wasDot) break;
        }
        return s;
    };
    QString text;
    if (nominalCornerRadiusMm.has_value() &&
        (profile.type == ProfileType::Square || profile.isRectangular())) {
        text = QString("Rectangular tube Width%1 X Height%2 X R%3\n"
                       "Rectangular tube Width%1 X Height%2 X R%4 X Thickness%5 X Length%6 Unit: %7")
               .arg(fmtLen(toDisp(profile.width)))
               .arg(fmtLen(toDisp(profile.height)))
               .arg(fmtLen(toDisp(*nominalCornerRadiusMm)))
               .arg(fmtLen(toDisp(profile.cornerRadius)))
               .arg(fmtLen(toDisp(profile.wallThickness)))
               .arg(fmtLen(toDisp(profile.length)))
               .arg(unitTag);
    } else if (profile.isRound()) {
        if (circleMode == CircleExpressionMode::Diameter && unitMode == SystemUnitMode::Metric) {
            double diameter = profile.outerRadius * 2.0;
            text = QString("Circle D%1 X Thickness%2 X Length%3 Unit: mm")
                   .arg(diameter, 0, 'f', 1)
                   .arg(profile.wallThickness, 0, 'f', 1)
                   .arg(fmtLen(profile.length));
        } else {
            const QString prefix = (circleMode == CircleExpressionMode::Radius)
                                       ? QStringLiteral("Circle R")
                                       : QStringLiteral("Circle D");
            const double valMm = (circleMode == CircleExpressionMode::Radius)
                                     ? profile.outerRadius
                                     : (profile.outerRadius * 2.0);
            text = QString("%1%2 X Thickness%3 X Length%4 Unit: %5")
                   .arg(prefix)
                   .arg(fmtLen(toDisp(valMm)))
                   .arg(fmtLen(toDisp(profile.wallThickness)))
                   .arg(fmtLen(toDisp(profile.length)))
                   .arg(unitTag);
        }
    } else if (profile.type == ProfileType::Square) {
        if (unitMode == SystemUnitMode::Metric) {
            text = QString("Square %1 X Thickness%2 X Length%3 Unit: mm")
                   .arg(profile.width, 0, 'f', 0)
                   .arg(profile.wallThickness, 0, 'f', 1)
                   .arg(fmtLen(profile.length));
        } else {
            text = QString("Square %1 X Thickness%2 X Length%3 Unit: %4")
                   .arg(fmtLen(toDisp(profile.width)))
                   .arg(fmtLen(toDisp(profile.wallThickness)))
                   .arg(fmtLen(toDisp(profile.length)))
                   .arg(unitTag);
        }
    } else if (profile.isRectangular()) {
        if (unitMode == SystemUnitMode::Metric) {
            text = QString("Rect %1×%2 X Thickness%3 X Length%4 Unit: mm")
                   .arg(profile.width, 0, 'f', 0)
                   .arg(profile.height, 0, 'f', 0)
                   .arg(profile.wallThickness, 0, 'f', 1)
                   .arg(fmtLen(profile.length));
        } else {
            text = QString("Rect %1×%2 X Thickness%3 X Length%4 Unit: %5")
                   .arg(fmtLen(toDisp(profile.width)))
                   .arg(fmtLen(toDisp(profile.height)))
                   .arg(fmtLen(toDisp(profile.wallThickness)))
                   .arg(fmtLen(toDisp(profile.length)))
                   .arg(unitTag);
        }
    } else if (profile.type == ProfileType::FlatSteel) {
        if (unitMode == SystemUnitMode::Metric) {
            text = QString("Flat %1 X Thickness%2 X Length%3 Unit: mm").arg(profile.width, 0, 'f', 0).arg(profile.wallThickness, 0, 'f', 1).arg(fmtLen(profile.length));
        } else {
            text = QString("Flat %1 X Thickness%2 X Length%3 Unit: %4")
                   .arg(fmtLen(toDisp(profile.width)))
                   .arg(fmtLen(toDisp(profile.wallThickness)))
                   .arg(fmtLen(toDisp(profile.length)))
                   .arg(unitTag);
        }
    } else if (profile.width > 0.0 && profile.height > 0.0) {
        if (unitMode == SystemUnitMode::Metric) {
            text = QString("%1x%2 X Thickness%3 X Length%4 Unit: mm").arg(profile.width, 0, 'f', 0).arg(profile.height, 0, 'f', 0).arg(profile.wallThickness, 0, 'f', 1).arg(fmtLen(profile.length));
        } else {
            text = QString("%1x%2 X Thickness%3 X Length%4 Unit: %5")
                   .arg(fmtLen(toDisp(profile.width)))
                   .arg(fmtLen(toDisp(profile.height)))
                   .arg(fmtLen(toDisp(profile.wallThickness)))
                   .arg(fmtLen(toDisp(profile.length)))
                   .arg(unitTag);
        }
    } else {
        impl_->tubeInfoLabel->hide();
        layoutViewCaptions();
        return;
    }

    impl_->tubeInfoLabel->setText(text);
    impl_->tubeInfoLabel->adjustSize();

    // Show if enabled
    if (impl_->showTubeInfo) {
        impl_->tubeInfoLabel->show();
    }
    layoutViewCaptions();
}

void TubeViewerWidget::setShowTubeInfo(bool visible) {
    impl_->showTubeInfo = visible;
    if (impl_->tubeInfoLabel) {
        if (visible && !impl_->tubeInfoLabel->text().isEmpty()) {
            impl_->tubeInfoLabel->show();
        } else {
            impl_->tubeInfoLabel->hide();
        }
    }
    layoutViewCaptions();
}

bool TubeViewerWidget::saveRenderedView(const QString& path) {
#ifdef LTC_HAS_OCCT
    if (!impl_->initialized || impl_->view.IsNull() || !impl_->canRenderWindowSurface()) return false;
    Image_AlienPixMap pixels;
    if (!impl_->view->ToPixMap(pixels, width(), height(), Graphic3d_BT_RGB)) return false;
    return pixels.Save(TCollection_AsciiString(path.toUtf8().constData()));
#else
    Q_UNUSED(path);
    return false;
#endif
}

void TubeViewerWidget::setCraftPickContext(const QString &token,bool available) {
    if(token!=impl_->craftPickContext||!available)setCraftPickMode(CraftPickMode::None);
    impl_->craftPickContext=token;impl_->craftPickAvailable=available;
}
void TubeViewerWidget::setCraftPickMode(CraftPickMode mode) {
    if(mode!=CraftPickMode::None&&!impl_->craftPickAvailable)return;
    if(mode!=CraftPickMode::None)setMeasureMode(false);
    impl_->craftPickMode=mode;impl_->rotating=impl_->panning=impl_->axialRotation=false;
    impl_->twoPointFirstPick.reset();impl_->twoPointFirstRef.reset();
    impl_->clearWrapPreview();
    const bool micro=mode==CraftPickMode::MicrojointPick;
    for(auto *widget:{static_cast<QWidget*>(impl_->craftPickWidthLabel),static_cast<QWidget*>(impl_->craftPickWidth),static_cast<QWidget*>(impl_->craftPickUnit),static_cast<QWidget*>(impl_->craftPickMoveStart)})widget->setVisible(micro);
    const QString prompt = micro ? QStringLiteral("Place microjoint: click contour · Esc / Right-click finishes")
        : mode == CraftPickMode::ManualCutoffPick ? QStringLiteral("Manual cutoff: click 1st point on hole · Right-click -> Cancel cutoff")
        : mode == CraftPickMode::BridgePick ? QStringLiteral("Bridge: click 1st point near curve · Right-click -> Cancel bridge")
        : mode == CraftPickMode::DrawTextPick ? QStringLiteral("Specify text placement point on tube surface · Esc / Right-click cancels")
        : mode == CraftPickMode::WrappingLinePick ? QStringLiteral("Specify starting point of wrapping line · Tip: hold Shift to change wrapping direction")
        : mode == CraftPickMode::CurveSegmentPick ? QStringLiteral("Specify split point on curve (hold Ctrl to reverse) · Esc / Right-click finishes")
        : QStringLiteral("Place starting point: click contour · Esc / Right-click finishes");
    impl_->craftPickText->setText(prompt);
    impl_->craftPickStrip->setVisible(mode!=CraftPickMode::None);
    setCursor(mode==CraftPickMode::None?Qt::ArrowCursor:Qt::CrossCursor);setFocus(Qt::OtherFocusReason);layoutViewCaptions();
#ifdef LTC_HAS_OCCT
    impl_->safeRedraw();
#endif
    update();
}
bool TubeViewerWidget::cancelOrStepBackCraftPick() {
    if(impl_->craftPickMode==CraftPickMode::None)return false;
    if(impl_->craftPickMode==CraftPickMode::DrawTextPick ||
       impl_->craftPickMode==CraftPickMode::WrappingLinePick ||
       impl_->craftPickMode==CraftPickMode::CurveSegmentPick) {
        const CraftPickMode oldMode = impl_->craftPickMode;
        setCraftPickMode(CraftPickMode::None);
        emit partCorrectionPickCancelled(oldMode);
        return true;
    }
    if(impl_->twoPointFirstPick){
        impl_->twoPointFirstPick.reset();impl_->twoPointFirstRef.reset();
        impl_->craftPickText->setText(impl_->craftPickMode==CraftPickMode::BridgePick
            ? QStringLiteral("Bridge: click 1st point near curve · Right-click -> Cancel bridge")
            : QStringLiteral("Manual cutoff: click 1st point on hole · Right-click -> Cancel cutoff"));
        return true;
    }
    setCraftPickMode(CraftPickMode::None);
    return true;
}
CraftPickMode TubeViewerWidget::craftPickMode() const{return impl_->craftPickMode;}
double TubeViewerWidget::craftPickToleranceMm() const {
#ifdef LTC_HAS_OCCT
    if(!impl_->view.IsNull())return std::max(5.,impl_->view->Camera()->Scale()*.03);
#endif
    return 5;
}
bool TubeViewerWidget::acceptCraftPoint(const Vec3 &point,std::optional<ContourRef> preferred,Qt::KeyboardModifiers mods) {
    if(impl_->craftPickMode==CraftPickMode::None||!impl_->craftPickAvailable||!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))return false;
    if(impl_->craftPickMode==CraftPickMode::DrawTextPick || impl_->craftPickMode==CraftPickMode::CurveSegmentPick) {
        emit partCorrectionPointPicked(impl_->craftPickMode, point, preferred, mods);
        return true;
    }
    if(impl_->craftPickMode==CraftPickMode::WrappingLinePick) {
        if(!impl_->twoPointFirstPick) {
            impl_->twoPointFirstPick = point;
            impl_->twoPointFirstRef = preferred;
            impl_->craftPickText->setText(QStringLiteral("Specify end point of wrapping line · Hold Shift to change wrapping direction · Esc / Right-click exits"));
            return true;
        }
        const Vec3 firstPt = *impl_->twoPointFirstPick;
        impl_->twoPointFirstPick.reset();
        impl_->twoPointFirstRef.reset();
        impl_->clearWrapPreview();
        impl_->craftPickText->setText(QStringLiteral("Specify starting point of wrapping line · Tip: hold Shift to change wrapping direction"));
        emit partCorrectionWrapSegmentPicked(firstPt, point, mods);
        return true;
    }
    double width=2;
    if(impl_->craftPickMode==CraftPickMode::MicrojointPick) {
        bool valid=false;width=QLocale::c().toDouble(impl_->craftPickWidth->text(),&valid);
        if(!valid||!std::isfinite(width)||width<=tol::coincident){impl_->craftPickWidth->setFocus();impl_->craftPickWidth->selectAll();return false;}
    }
    if(impl_->craftPickMode==CraftPickMode::ManualCutoffPick||impl_->craftPickMode==CraftPickMode::BridgePick) {
        if(!impl_->twoPointFirstPick) {
            impl_->twoPointFirstPick=point;
            impl_->twoPointFirstRef=preferred;
            impl_->craftPickText->setText(impl_->craftPickMode==CraftPickMode::BridgePick
                ? QStringLiteral("Bridge: click 2nd point across 2nd curve · Esc resets 1st point · Right-click -> Cancel bridge")
                : QStringLiteral("Manual cutoff: click 2nd point on hole · Esc resets 1st point · Right-click -> Cancel cutoff"));
            return true;
        }
        const Vec3 firstPt=*impl_->twoPointFirstPick;
        const auto firstRef=impl_->twoPointFirstRef;
        impl_->twoPointFirstPick.reset();
        impl_->twoPointFirstRef.reset();
        impl_->craftPickText->setText(impl_->craftPickMode==CraftPickMode::BridgePick
            ? QStringLiteral("Bridge: click 1st point near curve · Right-click -> Cancel bridge")
            : QStringLiteral("Manual cutoff: click 1st point on hole · Right-click -> Cancel cutoff"));
        emit craftSegmentPicked(impl_->craftPickMode,firstPt,firstRef,point,preferred);
        return true;
    }
    emit craftPointPicked(point,preferred,width,impl_->craftPickMoveStart->isChecked());return true;
}
void TubeViewerWidget::setViewContext(const QString& token,bool available) {
    if(token!=impl_->viewToken||!available) {
        setMeasureMode(false);impl_->measurement.reset();impl_->measureTip->hide();
#ifdef LTC_HAS_OCCT
        if(!impl_->context.IsNull()&&!impl_->measureWire.IsNull())impl_->context->Remove(impl_->measureWire,Standard_False);
        impl_->measureWire.Nullify();
#endif
    }
    impl_->viewToken=token;impl_->measureAvailable=available;
}
void TubeViewerWidget::setMeasureMode(bool active) {
    if(active)setCraftPickMode(CraftPickMode::None);
    active=active&&impl_->measureAvailable;
    impl_->measuring=active;impl_->measureStart.reset();impl_->measurement.reset();
    impl_->rotating=impl_->panning=impl_->axialRotation=false;
    setCursor(active?Qt::CrossCursor:Qt::ArrowCursor);
    impl_->measureTip->hide();
    impl_->measureNote->setText("Pick starting point · Escape cancels");impl_->measureNote->adjustSize();
    impl_->measureNote->setVisible(active);if(active){setFocus();impl_->measureNote->raise();}
    layoutViewCaptions();
#ifdef LTC_HAS_OCCT
    if(!impl_->context.IsNull()&&!impl_->measureWire.IsNull())impl_->context->Remove(impl_->measureWire,Standard_False);
    impl_->measureWire.Nullify();
    impl_->safeRedraw();
#endif
    emit measureModeChanged(active);update();
}
std::optional<Vec3> TubeViewerWidget::pickViewPoint(const QPoint& pixel) {
#ifdef LTC_HAS_OCCT
    if(impl_->view.IsNull()||impl_->context.IsNull())return std::nullopt;
    impl_->context->MoveTo(pixel.x(),pixel.y(),impl_->view,Standard_False);
    const auto selector=impl_->context->MainSelector();
    if(selector.IsNull()||selector->NbPicked()<1) {
        const bool allowRayTubeFallback =
            impl_->craftPickMode==CraftPickMode::BridgePick ||
            impl_->craftPickMode==CraftPickMode::ManualCutoffPick ||
            impl_->craftPickMode==CraftPickMode::DrawTextPick ||
            impl_->craftPickMode==CraftPickMode::WrappingLinePick ||
            impl_->craftPickMode==CraftPickMode::CurveSegmentPick;
        const bool strictTubeSpan =
            impl_->craftPickMode==CraftPickMode::DrawTextPick ||
            impl_->craftPickMode==CraftPickMode::WrappingLinePick ||
            impl_->craftPickMode==CraftPickMode::CurveSegmentPick;
        if(allowRayTubeFallback && impl_->currentProfile.length>0.0) {
            Standard_Real ox=0,oy=0,oz=0,vx=0,vy=0,vz=0;
            impl_->view->ConvertWithProj(pixel.x(),pixel.y(),ox,oy,oz,vx,vy,vz);
            const Vec3 ro{ox,oy,oz},rd{vx,vy,vz};
            if(rd.length()>1e-9) {
                const Vec3 d=rd.normalized();
                if(impl_->currentProfile.isRound()&&impl_->currentProfile.outerRadius>0.0) {
                    const double R=impl_->currentProfile.outerRadius;
                    const double a=d.y*d.y+d.z*d.z;
                    const double b=2.0*(ro.y*d.y+ro.z*d.z);
                    const double c=ro.y*ro.y+ro.z*ro.z-R*R;
                    const double disc=b*b-4.0*a*c;
                    if(a>1e-12&&disc>=0.0) {
                        const double t=(-b-std::sqrt(disc))/(2.0*a);
                        const Vec3 hit=ro+d*t;
                        if(std::isfinite(hit.x)) {
                            if (strictTubeSpan && (hit.x < -1e-3 || hit.x > impl_->currentProfile.length + 1e-3))
                                return std::nullopt;
                            return Vec3{std::clamp(hit.x,0.0,impl_->currentProfile.length),hit.y,hit.z};
                        }
                    }
                } else if(impl_->currentProfile.width>0.0&&impl_->currentProfile.height>0.0) {
                    const double hh=impl_->currentProfile.height*0.5,hw=impl_->currentProfile.width*0.5,L=impl_->currentProfile.length;
                    double tMin=-1e30,tMax=1e30;
                    const double boundsMin[3]={0.0,-hh,-hw},boundsMax[3]={L,hh,hw};
                    const double oArr[3]={ro.x,ro.y,ro.z},dArr[3]={d.x,d.y,d.z};
                    bool okBox=true;
                    for(int ax=0;ax<3;++ax) {
                        if(std::abs(dArr[ax])<1e-12) { if(oArr[ax]<boundsMin[ax]||oArr[ax]>boundsMax[ax]) okBox=false; }
                        else {
                            double t1=(boundsMin[ax]-oArr[ax])/dArr[ax],t2=(boundsMax[ax]-oArr[ax])/dArr[ax];
                            if(t1>t2) std::swap(t1,t2);
                            tMin=std::max(tMin,t1); tMax=std::min(tMax,t2);
                        }
                    }
                    if(okBox&&tMax>=tMin) return ro+d*tMin;
                }
            }
        }
        return std::nullopt;
    }
    const auto p=selector->PickedPoint(1);Vec3 point{p.X(),p.Y(),p.Z()};
    if(measureViewPoints(point,point))return point;
#else
    (void)pixel;
#endif
    return std::nullopt;
}
bool TubeViewerWidget::acceptMeasurePoint(const Vec3& point) {
    if(!impl_->measuring||!impl_->measureAvailable||!measureViewPoints(point,point))return false;
    if(!impl_->measureStart){impl_->measureStart=point;updateMeasurePreview(point);return true;}
    const auto result=measureViewPoints(*impl_->measureStart,point);if(!result)return false;
    updateMeasurePreview(point);impl_->measurement=result;impl_->measuring=false;
    impl_->measureStart.reset();impl_->measureNote->hide();setCursor(Qt::ArrowCursor);
    emit measureModeChanged(false);emit measurementCompleted(formatViewMeasurement(*result));return true;
}
void TubeViewerWidget::updateMeasurePreview(const Vec3& point) {
    if(!impl_->measureStart)return;
    impl_->measureNote->setText("Pick end point · Escape cancels");impl_->measureNote->adjustSize();
    impl_->measureNote->show();impl_->measureNote->raise();
    layoutViewCaptions();
    const auto result=measureViewPoints(impl_->measureStart.value_or(point),point);if(!result)return;
    impl_->measureTip->setText(impl_->measureStart?formatViewMeasurement(*result):
        QString("Select starting point: X %1 / Y %2 / Z %3 mm").arg(point.x).arg(point.y).arg(point.z));
    impl_->measureTip->show();impl_->measureTip->raise();
#ifdef LTC_HAS_OCCT
    if(impl_->context.IsNull()||impl_->view.IsNull())return;
    if(!impl_->measureWire.IsNull())impl_->context->Remove(impl_->measureWire,Standard_False);
    impl_->measureWire.Nullify();
    if(impl_->measureStart&&result->distance>1e-7) {
        const auto& a=result->start;const auto& b=result->end;
        BRepBuilderAPI_MakeEdge edge(gp_Pnt(a.x,a.y,a.z),gp_Pnt(b.x,b.y,b.z));
        if(edge.IsDone()) {impl_->measureWire=new AIS_Shape(edge.Edge());impl_->measureWire->SetColor(Quantity_NOC_TOMATO);impl_->measureWire->SetWidth(2);
            impl_->context->Display(impl_->measureWire,AIS_WireFrame,-1,Standard_False);}
    }
    impl_->safeRedraw();update();
#endif
}
void TubeViewerWidget::updateWrapPreview(const Vec3& endPt, bool shiftAlternate) {
#ifdef LTC_HAS_OCCT
    if(!impl_->twoPointFirstPick || impl_->context.IsNull() || impl_->view.IsNull() || impl_->currentProfile.length <= 0.0) return;
    if(!impl_->wrapPreviewWire.IsNull()) {
        impl_->context->Remove(impl_->wrapPreviewWire, Standard_False);
        impl_->wrapPreviewWire.Nullify();
    }
    const CamProfile cp = camProfileFor(impl_->currentProfile, impl_->seamAngleDeg);
    const auto perimRes = camProfilePerimeter(cp);
    const double P = perimRes.isOk() ? perimRes.value() : 0.0;
    if(P <= 1e-6) return;
    auto evalAt = [&](double xMm, double sMm) -> std::optional<Vec3> {
        double sUse = sMm;
        if(!camIsOpenProfile(cp)) {
            sUse = std::fmod(sUse, P);
            if(sUse < 0.0) sUse += P;
        } else {
            sUse = std::clamp(sUse, 0.0, P);
        }
        auto r = evaluateCamSurface(cp, {xMm, sUse}, std::nullopt);
        if(r.isOk()) return r.value().position;
        for(CamFace f : {CamFace::Top, CamFace::Right, CamFace::Bottom, CamFace::Left, CamFace::Web}) {
            r = evaluateCamSurface(cp, {xMm, sUse}, f);
            if(r.isOk()) return r.value().position;
        }
        return std::nullopt;
    };
    auto findChart = [&](const Vec3& pt) -> Vec2 {
        const double xClamped = std::clamp(pt.x, 0.0, impl_->currentProfile.length);
        double bestS = 0.0, bestD2 = 1e30;
        for(int i = 0; i < 180; ++i) {
            const double s = P * static_cast<double>(i) / 180.0;
            if(const auto p = evalAt(xClamped, s)) {
                const double d2 = (*p - pt).lengthSq();
                if(d2 < bestD2) { bestD2 = d2; bestS = s; }
            }
        }
        double step = P / 180.0;
        for(int it = 0; it < 16; ++it) {
            for(double dir : {-1.0, 1.0}) {
                const double cand = bestS + dir * step;
                if(const auto p = evalAt(xClamped, cand)) {
                    const double d2 = (*p - pt).lengthSq();
                    if(d2 < bestD2) { bestD2 = d2; bestS = cand; }
                }
            }
            step *= 0.5;
        }
        return {xClamped, bestS};
    };
    const Vec2 c0 = findChart(*impl_->twoPointFirstPick);
    const Vec2 c1 = findChart(endPt);
    double ds = c1.y - c0.y;
    if(!camIsOpenProfile(cp)) {
        ds = std::remainder(ds, P);
        if(shiftAlternate) {
            if(std::abs(ds) < 1e-6) ds = P;
            else ds = (ds > 0.0) ? (ds - P) : (ds + P);
        }
    }
    BRepBuilderAPI_MakeWire wb;
    bool hasEdge = false;
    constexpr int kSteps = 48;
    std::optional<gp_Pnt> prev;
    for(int i = 0; i <= kSteps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kSteps);
        const double x = c0.x + (c1.x - c0.x) * t;
        const double s = c0.y + ds * t;
        if(const auto p = evalAt(x, s)) {
            gp_Pnt cur(p->x, p->y, p->z);
            if(prev && cur.Distance(*prev) > 1e-5) {
                BRepBuilderAPI_MakeEdge edge(*prev, cur);
                if(edge.IsDone()) { wb.Add(edge.Edge()); hasEdge = wb.IsDone(); }
            }
            prev = cur;
        }
    }
    if(hasEdge && wb.IsDone()) {
        impl_->wrapPreviewWire = new AIS_Shape(wb.Wire());
        const Quantity_Color wrapCol = impl_->adaptWireColor(Quantity_Color(Quantity_NOC_YELLOW), false);
        impl_->wrapPreviewWire->SetColor(wrapCol);
        impl_->wrapPreviewWire->SetWidth(2.2);
        impl_->wrapPreviewWire->Attributes()->SetWireAspect(new Prs3d_LineAspect(wrapCol, Aspect_TOL_SOLID, 2.2));
        impl_->context->Display(impl_->wrapPreviewWire, AIS_WireFrame, -1, Standard_False);
    }
    impl_->safeRedraw();
    update();
#else
    (void)endPt; (void)shiftAlternate;
#endif
}
void TubeViewerWidget::keyPressEvent(QKeyEvent* event) {
    if(event->key()==Qt::Key_Escape&&cancelOrStepBackCraftPick()){event->accept();return;}
    if(event->key()==Qt::Key_Escape&&(impl_->measuring||impl_->measurement)){setMeasureMode(false);event->accept();return;}
    if(event->key()==Qt::Key_F && event->modifiers()==Qt::NoModifier) {
        fitAll();
        event->accept();
        return;
    }
    if(event->key()==Qt::Key_Shift && impl_->craftPickMode==CraftPickMode::WrappingLinePick &&
       impl_->twoPointFirstPick && impl_->lastWrapHoverPoint) {
        updateWrapPreview(*impl_->lastWrapHoverPoint, true);
    }
    QWidget::keyPressEvent(event);
}
void TubeViewerWidget::keyReleaseEvent(QKeyEvent* event) {
    if(event->key()==Qt::Key_Shift && impl_->craftPickMode==CraftPickMode::WrappingLinePick &&
       impl_->twoPointFirstPick && impl_->lastWrapHoverPoint) {
        updateWrapPreview(*impl_->lastWrapHoverPoint, false);
    }
    QWidget::keyReleaseEvent(event);
}
void TubeViewerWidget::setViewOverlayData(const ViewInventory& inventory,std::shared_ptr<const CamPathScene> scene) {
    impl_->viewInventory=inventory;impl_->viewScene=std::move(scene);refreshPlacedViewPaths();refreshViewOverlays();
}
void TubeViewerWidget::refreshPlacedViewPaths() {
#ifdef LTC_HAS_OCCT
    const auto& scene=impl_->viewInventory.paths;
    if(!scene||!scene->available()||!scene->token.resultContext||impl_->context.IsNull()||impl_->view.IsNull()||
       impl_->resultId!=QString::fromStdString(scene->token.resultId))return;
    QString key=impl_->viewToken;
    for(const auto& source:scene->provenance)key+="/"+QString::number(reinterpret_cast<quintptr>(source.get()),16);
    if(impl_->placedSceneKey==key)return;
    try {
        std::map<std::string,int> ids;
        for(const auto& [fid,id]:impl_->resultFeatureContour)if(!ids.emplace(id.toStdString(),fid).second)return;
        if(ids.size()!=scene->paths.size())return;
        std::map<std::string,Quantity_Color> colors;
        for(const auto& layer:scene->layers) {
            const QColor c(QString::fromStdString(layer.color));if(!c.isValid()||colors.contains(layer.id))return;
            colors.emplace(layer.id,Quantity_Color(c.redF(),c.greenF(),c.blueF(),Quantity_TOC_RGB));
        }
        struct Pending {Handle(AIS_Shape) shape;Quantity_Color color;Impl::CamWire info;int featureId;};
        std::vector<Pending> pending;
        std::map<std::string,SurfaceValue> entries;
        std::map<std::string,std::vector<SurfaceValue>> anchors;
        for(const auto& path:scene->paths) {
            if(!ids.contains(path.key))return;
            for(const auto& segment:path.segments) {
                if(segment.nodes.size()<2||!colors.contains(segment.layerId)||
                   (segment.segmentLayerOverride&&!colors.contains(*segment.segmentLayerOverride)))return;
                const bool cut=segment.role==CamPathRole::Cut||segment.role==CamPathRole::Engrave;
                if(!segment.rawReference&&(cut||segment.role==CamPathRole::LeadIn)&&!entries.contains(path.key))entries.emplace(path.key,segment.nodes.front());
                if(!segment.rawReference&&cut)anchors[path.key].insert(anchors[path.key].end(),segment.nodes.begin(),segment.nodes.end());
                BRepBuilderAPI_MakeWire builder;bool edgeAdded=false;
                for(std::size_t i=1;i<segment.nodes.size();++i) {
                    const auto& a=segment.nodes[i-1].position;const auto& b=segment.nodes[i].position;
                    const gp_Pnt p(a.x,a.y,a.z),q(b.x,b.y,b.z);if(p.Distance(q)<1e-7)continue;
                    BRepBuilderAPI_MakeEdge edge(p,q);if(!edge.IsDone())return;
                    builder.Add(edge.Edge());if(!builder.IsDone())return;edgeAdded=true;
                }
                if(!edgeAdded||!builder.IsDone())return;
                auto color=colors.at(segment.segmentLayerOverride.value_or(segment.layerId));auto style=Aspect_TOL_SOLID;double width=2.5;
                if(segment.rawReference){color=Quantity_Color(Quantity_NOC_WHITE);width=1.;}
                else if(segment.role==CamPathRole::LeadIn||segment.role==CamPathRole::LeadOut) {
                    color=Quantity_Color(1.,.243,.243,Quantity_TOC_RGB);width=2.;
                    if(segment.role==CamPathRole::LeadOut)style=Aspect_TOL_DASH;
                }else if(segment.cyanLink){color=Quantity_Color(0.,.898,1.,Quantity_TOC_RGB);width=1.9;style=Aspect_TOL_DASH;}
                else if(segment.role==CamPathRole::MicrojointGap){color=Quantity_Color(1.,.612,.212,Quantity_TOC_RGB);width=3.2;style=Aspect_TOL_DOT;}
                else if(segment.cyanProcess){color=Quantity_Color(0.,.898,1.,Quantity_TOC_RGB);width=2.6;style=Aspect_TOL_SOLID;}
                Handle(AIS_Shape) wire=new AIS_Shape(builder.Wire());
                const Quantity_Color dispColor=impl_->adaptWireColor(color,segment.rawReference);
                wire->SetColor(dispColor);wire->SetWidth(width);
                wire->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispColor,style,width));
                pending.push_back({wire,color,{segment.contour,segment.role,segment.rawReference,!segment.rawReference&&cut,
                    style,segment.nodes.front().position,segment.nodes.back().position,path.key},ids.at(path.key)});
            }
            if(!entries.contains(path.key)||anchors[path.key].empty())return;
        }
        // Publish only after complete preflight. Result keys retain placement
        // identity independently of the original source ContourRef.
        clearPathOverlay();
        for(const auto& item:pending) {
            const auto index=static_cast<int>(impl_->toolpathShapes.size());
            impl_->toolpathShapes.push_back(item.shape);impl_->toolpathBaseColors.push_back(item.color);impl_->camWires.emplace(index,item.info);
            if(item.info.pickable)impl_->featureIdToShapeIdx[item.featureId].push_back(index);
            impl_->context->Display(item.shape,AIS_WireFrame,item.info.pickable?0:-1,Standard_False);
        }
        for(const auto& path:scene->paths) {
            const auto& p=entries.at(path.key).position;
            auto* marker=new QLabel(this);marker->setObjectName("placedPathStart-"+QString::fromStdString(path.key));
            marker->setAttribute(Qt::WA_TransparentForMouseEvents);marker->setFixedSize(6,6);
            marker->setStyleSheet(impl_->pathStartStyle());impl_->pathStarts.push_back({gp_Pnt(p.x,p.y,p.z),marker});
            Impl::SerialLabel label;const auto& node=anchors.at(path.key).front();
            label.anchor=gp_Pnt(node.position.x,node.position.y,node.position.z);
            label.outward=gp_Dir(node.normal.x,node.normal.y,node.normal.z);label.surfaceAnchors=anchors.at(path.key);
            label.featureId=ids.at(path.key);label.resultLabel=true;label.resultOrdinal=path.ordinal;
            label.widget=new QLabel(QString::number(path.ordinal),this);label.widget->setObjectName("placedCamSerial-"+QString::fromStdString(path.key));
            label.widget->setAttribute(Qt::WA_TransparentForMouseEvents);label.widget->setStyleSheet(impl_->serialStyle(false));label.widget->adjustSize();impl_->serialLabels.push_back(std::move(label));
        }
        impl_->placedPathCount=static_cast<int>(scene->paths.size());impl_->placedSceneKey=key;
        std::vector<std::string> order;std::set<std::string> selected;
        for(const auto& id:property("resultReviewOrder").toStringList())order.push_back(id.toStdString());
        for(const auto& id:property("resultReviewSelection").toStringList())selected.insert(id.toStdString());
        showResultContourState(order,selected,property("resultReviewActive").toString(),property("resultReviewManual").toBool());
        impl_->applyFeatureLabelsVisibility();showCamSceneStatus(QString(),true);impl_->safeRedraw();update();
    }catch(const Standard_Failure&){clearPathOverlay();showCamSceneStatus("Placed CAM scene could not be rendered",false);}
     catch(const std::exception&){clearPathOverlay();showCamSceneStatus("Placed CAM scene could not be rendered",false);}
#endif
}
void TubeViewerWidget::setViewOverlay(const QString& name,bool on) {
    impl_->viewFlags[name]=on;
    if (name == QLatin1String("travel") && impl_->quickRapidBtn && impl_->quickRapidBtn->isChecked() != on) {
        impl_->quickRapidBtn->blockSignals(true);
        impl_->quickRapidBtn->setChecked(on);
        impl_->quickRapidBtn->blockSignals(false);
    }
    refreshViewOverlays();
}
void TubeViewerWidget::layoutViewCaptions() {
    // Result summaries can span several lines; size tightly to text width unless narrower than viewport.
    int nextY=60;
    if(impl_->tubeInfoLabel&&!impl_->tubeInfoLabel->isHidden()) {
        const int available=qMax(1,width()-40);
        impl_->tubeInfoLabel->setMinimumWidth(0);
        impl_->tubeInfoLabel->setMaximumWidth(available);
        impl_->tubeInfoLabel->setWordWrap(false);
        if(impl_->tubeInfoLabel->sizeHint().width()>available) {
            impl_->tubeInfoLabel->setWordWrap(true);
            impl_->tubeInfoLabel->setFixedWidth(available);
        }
        impl_->tubeInfoLabel->adjustSize();
        nextY=qMax(nextY,impl_->tubeInfoLabel->geometry().bottom()+6);
    }
    if(impl_->craftPickStrip&&!impl_->craftPickStrip->isHidden()) {
        impl_->craftPickStrip->setGeometry(14,nextY,qMax(1,width()-28),48);impl_->craftPickStrip->raise();nextY+=54;
    }
    for(auto* caption:{impl_->layoutInfo,impl_->measureNote}) {
        if(!caption||caption->isHidden())continue;
        const int available=qMax(1,width()-30);
        caption->setMinimumWidth(0);caption->setMaximumWidth(available);
        caption->setWordWrap(false);
        if(caption->sizeHint().width()>available) {
            caption->setWordWrap(true);caption->setFixedWidth(available);
        }
        caption->adjustSize();caption->move(caption->x(),nextY);caption->raise();
        nextY=caption->geometry().bottom()+6;
    }
}
void TubeViewerWidget::refreshViewOverlays() {
    impl_->sectionEdgeCount=0;
    impl_->travelLinkCount=0;
    QStringList layout;
    if(impl_->viewFlags["layout"]&&impl_->viewInventory.token.resultContext&&impl_->viewInventory.available()) {
        std::set<std::string> placements;
        for(const auto& c:impl_->viewInventory.contours)placements.insert(c.key.substr(0,c.key.rfind('/')));
        layout<<QString("%1 · %2 placements · %3 contours").arg(QString::fromStdString(impl_->viewInventory.token.resultId)).arg(placements.size()).arg(impl_->viewInventory.contours.size());
    }
    impl_->layoutInfo->setText(layout.join('\n'));impl_->layoutInfo->adjustSize();impl_->layoutInfo->setVisible(!layout.empty());
    layoutViewCaptions();
#ifdef LTC_HAS_OCCT
    if(impl_->context.IsNull()||impl_->view.IsNull())return;
    for(auto& object:impl_->viewOverlays)impl_->context->Remove(object,Standard_False);
    impl_->viewOverlays.clear();
    const auto line=[&](const Vec3& a,const Vec3& b,Quantity_NameOfColor color,double width=2.,Aspect_TypeOfLine style=Aspect_TOL_SOLID) {
        if(!measureViewPoints(a,b)||(a-b).length()<1e-7)return;
        BRepBuilderAPI_MakeEdge edge(gp_Pnt(a.x,a.y,a.z),gp_Pnt(b.x,b.y,b.z));if(!edge.IsDone())return;
        const Quantity_Color dispCol=impl_->adaptWireColor(Quantity_Color(color),false);
        Handle(AIS_Shape) shape=new AIS_Shape(edge.Edge());shape->SetColor(dispCol);shape->SetWidth(width);
        shape->Attributes()->SetWireAspect(new Prs3d_LineAspect(dispCol,style,width));
        impl_->context->Display(shape,AIS_WireFrame,-1,Standard_False);impl_->viewOverlays.push_back(shape);
    };
    if(impl_->viewFlags["section"]) {
        const auto section=viewSectionBoundary(impl_->viewInventory);
        const auto before=impl_->viewOverlays.size();
        for(std::size_t i=0;i<section.points.size();++i)
            line(section.points[i],section.points[(i+1)%section.points.size()],Quantity_NOC_YELLOW,1.5);
        impl_->sectionEdgeCount=static_cast<int>(impl_->viewOverlays.size()-before);
    }
    if(impl_->viewFlags["travel"]&&impl_->viewInventory.paths&&impl_->viewInventory.paths->available())
        for(const auto& link:impl_->viewInventory.paths->travel) {
            const auto delta=link.end-link.start;const auto length=delta.length();if(length<1e-7)continue;
            const auto before=impl_->viewOverlays.size();line(link.start,link.end,Quantity_NOC_YELLOW,1.5,Aspect_TOL_DASH);
            if(impl_->viewOverlays.size()>before)++impl_->travelLinkCount;
            const auto direction=delta/length;
            auto side=direction.cross({0,0,1});if(side.length()<1e-7)side=direction.cross({0,1,0});side=side.normalized();
            const double head=std::min(5.,length*.2);const auto center=(link.start+link.end)*.5,tip=center+direction*head;
            line(tip,center+side*head*.4,Quantity_NOC_YELLOW,1.5);line(tip,center-side*head*.4,Quantity_NOC_YELLOW,1.5);
        }
    if(impl_->viewFlags["unclosed"])for(const auto& c:impl_->viewInventory.contours)if(!c.boundary.isClosed)
        for(std::size_t i=1;i<c.boundary.points.size();++i)line(c.boundary.points[i-1],c.boundary.points[i],Quantity_NOC_YELLOW,4.);
    const auto pathOverlay=[&](const CamPathSceneSegment& s) {
        if(s.rawReference||s.nodes.size()<2)return;
        const bool cut=s.role==CamPathRole::Cut||s.role==CamPathRole::Engrave;
        const bool hasCustomNormals = !s.perNodeDisplayNormals.empty() || s.displayNormalOverride.has_value();
        const std::size_t stride = hasCustomNormals ? std::max(std::size_t(1), s.nodes.size()/12) : std::max(std::size_t(1), s.nodes.size()/4);
        for(std::size_t i=0;i+1<s.nodes.size();i+=stride) {
            const auto& p=s.nodes[i].position;
            const Vec3 n = (i < s.perNodeDisplayNormals.size())
                ? s.perNodeDisplayNormals[i]
                : s.displayNormalOverride.value_or(s.nodes[i].normal);
            if(impl_->viewFlags["normals"]&&cut)line(p,p+n*6,Quantity_NOC_CYAN1);
            if(impl_->viewFlags["processing"]&&cut) {
                const auto d=s.nodes[i+1].position-p;const double len=d.length();if(len<1e-7)continue;
                const auto tip=p+d*(5/len);const Vec3 wing{d.y*n.z-d.z*n.y,d.z*n.x-d.x*n.z,d.x*n.y-d.y*n.x};
                line(p,tip,Quantity_NOC_YELLOW);line(tip,tip-d*(1.5/len)+wing*(1./len),Quantity_NOC_YELLOW);
                line(tip,tip-d*(1.5/len)-wing*(1./len),Quantity_NOC_YELLOW);
            }
        }
    };
    if(impl_->viewInventory.paths&&impl_->viewInventory.paths->available()) {
        for(const auto& path:impl_->viewInventory.paths->paths)for(const auto& segment:path.segments)pathOverlay(segment);
    }else if(impl_->viewScene)for(const auto& segment:impl_->viewScene->segments)pathOverlay(segment);
    for(const auto& [i,wire]:impl_->camWires)if(!wire.rawReference&&(wire.role==CamPathRole::LeadIn||wire.role==CamPathRole::LeadOut)) {
        auto& shape=impl_->toolpathShapes.at(i);const double width=impl_->viewFlags["lead"]?5.:2.;shape->SetWidth(width);
        auto aspect=shape->Attributes()->WireAspect();if(!aspect.IsNull())aspect->SetWidth(width);
        impl_->context->Redisplay(shape,Standard_False);
    }
    impl_->safeRedraw();update();
#endif
}
QJsonObject TubeViewerWidget::viewToolDiagnostics() const {
    QJsonObject out{{"measuring",impl_->measuring},{"available",impl_->measureAvailable},{"context",impl_->viewToken}};
    out["sectionEdgeCount"]=impl_->sectionEdgeCount;
    out["travelLinkCount"]=impl_->travelLinkCount;
    const auto p=[](const Vec3& v){return QJsonArray{v.x,v.y,v.z};};
    if(impl_->measureStart)out["first"]=p(*impl_->measureStart);
    if(impl_->measurement){const auto& m=*impl_->measurement;out["start"]=p(m.start);out["end"]=p(m.end);out["delta"]=p(m.delta);out["distanceMm"]=m.distance;}
#ifdef LTC_HAS_OCCT
    out["overlayCount"]=static_cast<int>(impl_->viewOverlays.size());
    if(!impl_->tubeShape.IsNull()) {
        GProp_GProps mass;BRepGProp::VolumeProperties(impl_->tubeShape->Shape(),mass);
        out["sourceBodyVolumeMm3"]=mass.Mass();
    }
#endif
    return out;
}

void TubeViewerWidget::setTubeKitCamViewPreset(const QString& preset) {
#ifdef LTC_HAS_OCCT
    if (impl_->view.IsNull()) return;
    if (impl_->smartDrawMode) {
        setViewPreset(preset);
        return;
    }
    if (preset == "adapt" || preset == "fit") {
        fitAll();
        impl_->updateSerialLabelPositions();
        return;
    }
    if (preset == "front") {
        impl_->view->SetProj(-1.0, 0.0, 0.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
    } else if (preset == "rear") {
        impl_->view->SetProj(1.0, 0.0, 0.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
    } else if (preset == "bottom") {
        impl_->view->SetProj(0.0, -1.0, 0.0);
        impl_->view->SetUp(1.0, 0.0, 0.0);
    } else if (preset == "top") {
        impl_->view->SetProj(0.0, 1.0, 0.0);
        impl_->view->SetUp(-1.0, 0.0, 0.0);
    } else if (preset == "left") {
        impl_->view->SetProj(0.0, 0.0, -1.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
    } else if (preset == "right") {
        impl_->view->SetProj(0.0, 0.0, 1.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
    } else if (preset == "full") {
        impl_->view->SetProj(-1.0, 1.0, 1.0);
        impl_->view->SetUp(0.0, 1.0, 0.0);
    } else {
        return;
    }
    fitAll();
    impl_->updateSerialLabelPositions();
#else
    (void)preset;
#endif
}

bool TubeViewerWidget::displaySmartDrawPreview(const PartDrawSpec &committed,
                                               const std::optional<SmartDrawFeature> &pendingCutter,
                                               bool hasCommittedSolid) {
    clearPathOverlay();
    impl_->clearSmartPreview();
    impl_->smartDrawMode = true;
#ifdef LTC_HAS_OCCT
    if (!impl_->context.IsNull() && !impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
        impl_->tubeShape.Nullify();
    }

    // Cyclic right-handed frame mapping: (X_tk, Y_tk, Z_tk) = (Z_cam, X_cam, Y_cam)
    gp_Trsf camToTk;
    camToTk.SetValues(0.0, 0.0, 1.0, 0.0,
                      1.0, 0.0, 0.0, 0.0,
                      0.0, 1.0, 0.0, 0.0);

    TopoDS_Shape solid;
    std::vector<TopoDS_Shape> markSectionShapes;
    double shiftX = 0.0;
    if (hasCommittedSolid) {
        std::string solidErr;
        solid = OcctPartBuilder::buildSolidShape(committed, solidErr, &shiftX);
        if (solid.IsNull()) {
            if (!impl_->view.IsNull()) {
                impl_->safeRedraw();
                update();
            }
            return false;
        }
        // Keep solid in authoring [0..L] coordinates so OriginAxes(0,0,0) and pendingCutter align.
        if (std::abs(shiftX) > 1e-12) {
            gp_Trsf unshift;
            unshift.SetTranslation(gp_Vec(-shiftX, 0.0, 0.0));
            solid = BRepBuilderAPI_Transform(solid, unshift, true).Shape();
        }

        // Compute outer-surface mark etch curves in CAM frame, then transform to Tk frame.
        try {
            TopoDS_Shape outerSkin;
            if (committed.profile.length > 0.0) {
                outerSkin = BRepPrimAPI_MakePrism(
                    occtSectionWire(committed.profile, -2.0),
                    gp_Vec(committed.profile.length + 4.0, 0.0, 0.0)).Shape();
            }
            if (!outerSkin.IsNull()) {
                for (const auto &feat : committed.smartFeatures) {
                    if (feat.hidden) continue;
                    bool hasMark = feat.isMarkFeature();
                    if (!hasMark) {
                        if (const auto *br = std::get_if<SmartBranchHole>(&feat.data)) {
                            if (br->shape == BranchShapeKind::NestedHole) {
                                hasMark = std::any_of(br->nestedHoles.begin(), br->nestedHoles.end(),
                                                      [](const SmartNestedHoleItem &it) { return it.isMark; });
                            }
                        }
                    }
                    if (!hasMark) continue;
                    std::string mErr;
                    TopoDS_Shape mCutter = OcctPartBuilder::buildSmartFeatureCutter(feat, committed.profile, mErr, 2);
                    if (mCutter.IsNull()) continue;
                    BRepAlgoAPI_Section sec(outerSkin, mCutter, Standard_False);
                    sec.Build();
                    if (sec.IsDone() && !sec.Shape().IsNull()) {
                        markSectionShapes.push_back(BRepBuilderAPI_Transform(sec.Shape(), camToTk, true).Shape());
                    }
                }
            }
        } catch (...) {
        }

        solid = BRepBuilderAPI_Transform(solid, camToTk, true).Shape();
        impl_->smartHasBaseSolid = true;
        impl_->smartCommittedFeatureCount = static_cast<int>(committed.smartFeatures.size());
    }

    TopoDS_Shape cutter;
    if (pendingCutter.has_value()) {
        std::string cutterErr;
        cutter = OcctPartBuilder::buildSmartFeatureCutter(*pendingCutter, committed.profile, cutterErr);
        if (!cutter.IsNull()) {
            if (const auto *planeCut = std::get_if<SmartPlaneCut>(&pendingCutter->data)) {
                Vec3 n = smartPlaneCutNormal(*planeCut);
                if (n.length() > 1e-9) {
                    n = n.normalized();
                    const double halfExt = std::max({committed.profile.width,
                                                     committed.profile.height,
                                                     2.0 * committed.profile.outerRadius,
                                                     30.0}) * 0.95;
                    const gp_Ax2 frame(gp_Pnt(planeCut->xMm, planeCut->yMm, planeCut->zMm),
                                       gp_Dir(n.x, n.y, n.z));
                    const gp_Dir uDir = frame.XDirection();
                    const gp_Dir vDir = frame.YDirection();
                    const gp_Pnt origin(planeCut->xMm, planeCut->yMm, planeCut->zMm);
                    const auto quadPt = [&](double u, double v) {
                        return gp_Pnt(origin.XYZ() + u * uDir.XYZ() + v * vDir.XYZ());
                    };
                    BRepBuilderAPI_MakeWire qw;
                    const gp_Pnt q1 = quadPt(-halfExt, -halfExt);
                    const gp_Pnt q2 = quadPt(+halfExt, -halfExt);
                    const gp_Pnt q3 = quadPt(+halfExt, +halfExt);
                    const gp_Pnt q4 = quadPt(-halfExt, +halfExt);
                    qw.Add(BRepBuilderAPI_MakeEdge(q1, q2));
                    qw.Add(BRepBuilderAPI_MakeEdge(q2, q3));
                    qw.Add(BRepBuilderAPI_MakeEdge(q3, q4));
                    qw.Add(BRepBuilderAPI_MakeEdge(q4, q1));
                    BRepBuilderAPI_MakeFace qf(gp_Pln(frame), qw.Wire());
                    if (qf.IsDone()) {
                        cutter = qf.Face();
                    }
                }
            }
            cutter = BRepBuilderAPI_Transform(cutter, camToTk, true).Shape();
            impl_->smartHasPendingCutter = true;
        }
    }

    if (!impl_->initialized || impl_->context.IsNull() || impl_->view.IsNull()) {
        impl_->hasPendingSmartState = true;
        impl_->pendingSmartCommitted = committed;
        impl_->pendingSmartCutterSpec = pendingCutter;
        impl_->pendingSmartHasSolid = hasCommittedSolid;
        return (!hasCommittedSolid || impl_->smartHasBaseSolid) &&
               (!pendingCutter.has_value() || impl_->smartHasPendingCutter);
    }

    try {
        if (!solid.IsNull()) {
            impl_->tubeShape = new AIS_Shape(solid);
            Graphic3d_MaterialAspect tubeMat(Graphic3d_NOM_SATIN);
            tubeMat.SetSpecularColor(Quantity_Color(0.06, 0.06, 0.06, Quantity_TOC_RGB));
            impl_->tubeShape->SetMaterial(tubeMat);
            impl_->tubeShape->SetColor(Quantity_Color(0.53, 0.46, 0.82, Quantity_TOC_sRGB));
            impl_->tubeShape->SetTransparency(impl_->smartHasPendingCutter ? 0.12 : 0.0);
            impl_->tubeShape->Attributes()->SetFaceBoundaryDraw(Standard_True);
            impl_->tubeShape->Attributes()->SetFaceBoundaryAspect(
                new Prs3d_LineAspect(Quantity_Color(0.16, 0.14, 0.25, Quantity_TOC_sRGB), Aspect_TOL_SOLID, 1.2));
            impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);

            for (const auto &ms : markSectionShapes) {
                Handle(AIS_Shape) mw = new AIS_Shape(ms);
                const Quantity_Color gold(1.0, 0.85, 0.0, Quantity_TOC_sRGB);
                mw->SetColor(gold);
                mw->SetWidth(2.0);
                mw->Attributes()->SetWireAspect(new Prs3d_LineAspect(gold, Aspect_TOL_SOLID, 2.0));
                impl_->context->Display(mw, AIS_WireFrame, -1, Standard_False);
                impl_->smartMarkWires.push_back(mw);
            }

            setOriginAxes(committed.profile);
            setTubeInfo(committed.profile);
            impl_->rebuildBendExclusionShapes(true);
        } else {
            TubeProfile defaultOriginProfile;
            defaultOriginProfile.outerRadius = 30.0;
            setOriginAxes(defaultOriginProfile);
            setTubeInfo(TubeProfile{});
        }

        if (!cutter.IsNull() && impl_->smartHasPendingCutter) {
            impl_->smartPreviewCutter = new AIS_Shape(cutter);
            Graphic3d_MaterialAspect cutMat(Graphic3d_NOM_SATIN);
            cutMat.SetSpecularColor(Quantity_Color(0.05, 0.05, 0.05, Quantity_TOC_RGB));
            impl_->smartPreviewCutter->SetMaterial(cutMat);
            impl_->smartPreviewCutter->SetColor(Quantity_Color(0.26, 0.74, 0.36, Quantity_TOC_sRGB));
            impl_->smartPreviewCutter->SetTransparency(0.52);
            impl_->smartPreviewCutter->Attributes()->SetFaceBoundaryDraw(Standard_True);
            impl_->smartPreviewCutter->Attributes()->SetFaceBoundaryAspect(
                new Prs3d_LineAspect(Quantity_Color(0.08, 0.26, 0.12, Quantity_TOC_sRGB), Aspect_TOL_SOLID, 1.1));
            impl_->context->Display(impl_->smartPreviewCutter, AIS_Shaded, -1, Standard_False);
        }

        if (!impl_->smartCameraInitialized) {
            impl_->view->SetProj(1.0, -1.0, 1.0);
            impl_->view->SetUp(0.0, 0.0, 1.0);
            impl_->smartCameraInitialized = true;
        }

        const bool canFitNow = impl_->safeMustBeResized();
        if (!solid.IsNull()) {
            Bnd_Box frameBox;
            BRepBndLib::AddOptimal(solid, frameBox, Standard_False, Standard_False);
            if (!cutter.IsNull() && impl_->smartHasPendingCutter) {
                BRepBndLib::AddOptimal(cutter, frameBox, Standard_False, Standard_False);
            }
            const double pad = std::max({committed.profile.width,
                                         committed.profile.height,
                                         2.0 * committed.profile.outerRadius,
                                         24.0}) * 0.35;
            if (!frameBox.IsVoid()) {
                Standard_Real x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
                frameBox.Get(x0, y0, z0, x1, y1, z1);
                Bnd_Box padded;
                padded.Add(gp_Pnt(x0 - pad, y0 - pad * 0.5, z0 - pad));
                padded.Add(gp_Pnt(x1 + pad, y1 + pad * 0.5, z1 + pad));
                impl_->smartFitBounds = padded;
                if (canFitNow) impl_->view->FitAll(padded, 0.10, Standard_False);
                else impl_->pendingSmartFit = true;
            } else {
                impl_->smartFitBounds = Bnd_Box{};
                if (canFitNow) impl_->view->FitAll(0.10, Standard_False);
                else impl_->pendingSmartFit = true;
            }
        } else {
            Bnd_Box emptyFrame;
            emptyFrame.Add(gp_Pnt(-40.0, -40.0, -40.0));
            emptyFrame.Add(gp_Pnt(40.0, 80.0, 40.0));
            impl_->smartFitBounds = emptyFrame;
            if (canFitNow) impl_->view->FitAll(emptyFrame, 0.15, Standard_False);
            else impl_->pendingSmartFit = true;
        }
        impl_->safeRedraw();
        update();
    } catch (const Standard_Failure&) {
    } catch (...) {
    }
    return (!hasCommittedSolid || impl_->smartHasBaseSolid) &&
           (!pendingCutter.has_value() || impl_->smartHasPendingCutter);
#else
    if (hasCommittedSolid) {
        if (!committed.isValid()) return false;
        impl_->smartHasBaseSolid = true;
        impl_->smartCommittedFeatureCount = static_cast<int>(committed.smartFeatures.size());
    }
    if (pendingCutter.has_value() && validateSmartDrawFeature(*pendingCutter, committed.profile)) {
        impl_->smartHasPendingCutter = true;
    }
    return (!hasCommittedSolid || impl_->smartHasBaseSolid) &&
           (!pendingCutter.has_value() || impl_->smartHasPendingCutter);
#endif
}

QJsonObject TubeViewerWidget::smartDrawPreviewDiagnostics() const {
    return QJsonObject{{"hasBaseSolid", impl_->smartHasBaseSolid},
                       {"hasPendingCutter", impl_->smartHasPendingCutter},
                       {"committedFeatureCount", impl_->smartCommittedFeatureCount}};
}
} // namespace ltc
