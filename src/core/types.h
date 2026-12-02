#pragma once

namespace ltc {

enum class ContourDirection {
    CW,         // clockwise (signed area > 0 in Y-up 2D unwrapped space)
    CCW,        // counter-clockwise (signed area < 0)
    Unknown
};

enum class OffsetSide {
    Left,       // offset left of travel direction
    Right,      // offset right of travel direction
    None
};

enum class CutSide {
    Auto,       // system decides based on feature type
    Inner,      // waste = inside contour (pierce inside, keep outside)
    Outer       // waste = outside contour (pierce outside, keep inside)
};

enum class SurfaceType {
    Cylindrical,
    Planar,
    Conical,
    BSpline,
    Other
};

enum class ProfileType {
    Round,
    Rectangular,
    Square,
    Ellipse,
    Stadium,
    Angle,
    Channel,
    HBeam,
    HotRolledAngle,
    HotRolledChannel,
    FlatSteel,
    CSteel,
    TSteel
};

enum class FeatureType {
    CircularHole,
    OvalHole,
    RectSlot,
    Keyhole,
    FreeformCutout,
    CopeCut,
    MiterCut,
    StraightEndCut,
    AngledEndCut,
    CompoundEndCut,
    Engrave,
    Mark
};

enum class FeatureOrigin {
    FromSTEP,
    FromDXF,
    Drawn
};

enum class ImportSource {
    STEP,
    DXF,
    Drawn,   // part vẽ parametric (PartDrawSpec) thay vì import file
    None
};

enum class MachineType {
    XA,     // 2-axis: feed + rotation (round tube only)
    XYA,    // 3-axis: + head height (rect tube)
    XYZA    // 4-axis: + standoff
};

enum class PipelineStage {
    Import      = 0,
    Recognition = 1,
    Unwrap      = 2,
    Toolpath    = 3,
    Compensate  = 4,
    Ordering    = 5,
    Kinematics  = 6,
    PostProcess = 7
};

} // namespace ltc
