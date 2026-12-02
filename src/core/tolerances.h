#pragma once

/// Central tolerance definitions for the Laser Tube Cutting CAM project.
/// NEVER hardcode numeric tolerances in code — always reference these constants.
/// See docs/CODING_STANDARDS.md for usage rules.

namespace ltc::tol {

// --- Geometric coincidence ---
/// Two points are the same point (mm)
constexpr double coincident = 0.001;

/// Two directions are parallel (dot product threshold: 1 - parallel)
constexpr double parallel = 1e-6;

/// Unit-normal magnitude error (dimensionless); G4 contract section 3.
constexpr double unitNormal = 1e-6;

/// Angular degeneracy/comparison tolerance (degrees), not a length tolerance.
constexpr double angleDeg = 1e-9;

// --- DXF import ---
/// Max distance to close gap between DXF entity endpoints (mm)
constexpr double gapClose = 0.01;

/// Max distance to consider two entities as duplicates (mm)
constexpr double duplicate = 0.001;

// --- Discretization (chord error) ---
/// Cutting quality — production G-code (mm)
constexpr double chordCut = 0.01;

/// Engrave quality (mm)
constexpr double chordEngrave = 0.01;

/// Preview/viewer quality (mm)
constexpr double chordPreview = 0.1;

// --- Discretization constraints ---
/// Minimum segment length — avoid excessive points at sharp corners (mm)
constexpr double minSegment = 0.05;

/// Maximum segment length — ensure smooth motion on straight lines (mm)
constexpr double maxSegment = 2.0;

// --- Surface mapping ---
/// Round-trip accuracy: to3D(to2D(p)) ≈ p within this tolerance (mm)
constexpr double roundTrip = 0.001;

// --- Seam detection ---
/// Y-jump threshold for detecting seam crossing: |Δy| > perimeter * seamJumpRatio
constexpr double seamJumpRatio = 0.5;

// --- Feature classification ---
/// Aspect ratio range for "circular" detection (min, max)
constexpr double circularAspectMin = 0.7;
constexpr double circularAspectMax = 1.4;

// --- Topology healing ---
/// Default tolerance for ShapeFix (mm)
constexpr double healing = 0.001;

// --- Machine ---
/// Minimum feedrate (% of nominal) at sharp corners — never fully stop
constexpr double minFeedrateRatio = 0.1;

/// Velocity comparison threshold (mm/min)
constexpr double velocityEps = 1e-6;

} // namespace ltc::tol
