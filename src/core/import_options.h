#pragma once

namespace ltc {

// Options for STEP/DXF import dialog
struct ImportOptions {
    // Tube extension direction
    enum class ExtensionDirection {
        Auto,
        X,
        Y,
        Z,
        Manual
    };

    ExtensionDirection extensionDirection = ExtensionDirection::Auto;
    int manualAxisIndex = 0;

    // Profile steel checkbox (for angle/channel/H-beam)
    bool isProfileSteel = false;

    // Lead-in/out lengths (mm)
    double leadInLength = 0.0;
    double leadOutLength = 0.0;

    // Nested hole recognition
    bool nestedHoleRecognition = false;

    // Only recognize outer wall
    bool onlyOuterWall = false;

    // Layer mapping
    bool identifyMarkingLayer = false;

    // Preview enabled
    bool previewEnabled = true;

    // Preserve tube azimuth around X after axis alignment (skip heuristic roll recovery)
    bool preserveRoll = false;
    bool operator==(const ImportOptions &) const = default;
};

} // namespace ltc
