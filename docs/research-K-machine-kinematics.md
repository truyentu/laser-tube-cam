# Research K: Machine Kinematics cho Laser Tube Cutting

Date: 2026-06-05
Status: Complete

---

## Tổng quan

Machine kinematics = chuyển đổi giữa toolpath (surface coordinates) và machine axes.

```
Tube surface point (3D)
    │
    ├── K1: XA (2-axis) → round tube only
    ├── K2: XYA (3-axis) → rect/square tube
    ├── K3: XYZA (4-axis) → any profile + standoff control
    └── K4: XYZAB (5-axis) → bevel cuts
    │
    ├── K5: Feedrate scaling (axis velocity limits)
    ├── K6: Acceleration (corner slowdown)
    ├── K7: Singularity (0°/360° wrap-around)
    └── K8: Chuck avoidance zone
```

---

## K1. XA Machine (2-Axis: Feed + Rotation)

### K1.1 Axes

| Axis | Function | Unit |
|------|----------|------|
| X | Tube feed (dọc trục) | mm |
| A | Chuck rotation | degrees |

Simplest config — chỉ cho **round tube** (standoff constant).

### K1.2 Forward Transform (3D → Machine)

```cpp
// Round tube, radius R, axis along X
// Convention: A=0° = top, A tăng CCW nhìn từ chuck

TubeCLPoint ToXA(const gp_Pnt& pt3d, double R) {
    TubeCLPoint cl;
    cl.X = pt3d.X();  // axial position
    cl.A = atan2(pt3d.Y(), pt3d.Z()) * 180.0 / M_PI;  // degrees
    return cl;
}
```

### K1.3 Inverse Transform (Machine → 3D)

```cpp
gp_Pnt FromXA(double X, double A_deg, double R) {
    double A_rad = A_deg * M_PI / 180.0;
    return {X, R * sin(A_rad), R * cos(A_rad)};
}
```

### K1.4 Interpolation

G1 X→X, A→A linear = **helix** trên tube surface.
Arc length on surface:
```
L = √(ΔX² + (R·ΔA_rad)²)
```

### K1.5 G-code

```gcode
G1 X50.000 A90.000 F3000    ; surface speed 3000 mm/min
G1 X100.000 A180.000 F3000  ; helix segment
```

---

## K2. XYA Machine (3-Axis: + Head Height)

### K2.1 Purpose

Rectangular/square tube: head phải adjust Y theo face đang cắt.

### K2.2 Axes

| Axis | Function | Round tube | Rect tube |
|------|----------|-----------|-----------|
| X | Feed | mm | mm |
| A | Rotation | degrees | degrees |
| Y | Head height | = R + standoff (const) | varies per face |

### K2.3 Face → Y Mapping (Rect tube W×H)

```cpp
// A=0° = top face center
// standoff d = nozzle-to-surface distance

double GetYForFace(double A_deg, double W, double H, double standoff) {
    double a = fmod(A_deg, 360.0);
    if (a < 0) a += 360.0;

    if (a >= 315 || a < 45) {
        return H / 2.0 + standoff;   // Top face
    } else if (a >= 45 && a < 135) {
        return W / 2.0 + standoff;   // Right face
    } else if (a >= 135 && a < 225) {
        return H / 2.0 + standoff;   // Bottom face
    } else {
        return W / 2.0 + standoff;   // Left face
    }
}
```

### K2.4 Corner Radius Transition

Khi A đi qua corner (45°, 135°, 225°, 315°):
- Y phải theo arc path (không step change)
- A quay liên tục qua corner
- Y interpolate theo corner geometry

```cpp
// At corner between face1 (Y1) and face2 (Y2):
// Corner arc center = (W/2 - r_c, H/2 - r_c) tùy corner
// Y follows: Y = sqrt(cx² + cz²) + r_c + standoff (simplified)

// Practical: emit 3-5 intermediate points through corner
void InterpolateCorner(double A_start, double A_end,
                        double Y_start, double Y_end,
                        int N, std::vector<CLPoint>& output) {
    for (int i = 0; i <= N; ++i) {
        double t = (double)i / N;
        double A = A_start + t * (A_end - A_start);
        // Y follows corner arc (not linear!)
        double Y = CornerArcY(A, W, H, r_corner, standoff);
        output.push_back({X_current, A, Y, 0, F, P});
    }
}
```

### K2.5 Square Tube (W = H)

Y = const cho tất cả faces → **không cần Y adjustment** → behaves like XA machine.

---

## K3. XYZA Machine (4-Axis: + Standoff Z)

### K3.1 Axes

| Axis | Function |
|------|----------|
| X | Feed (axial) |
| Y | Cross-slide (lateral offset from center) |
| Z | Standoff (normal distance nozzle → surface) |
| A | Rotation |

Z independent of Y: Y = lateral position, Z = focal distance.

### K3.2 Round Tube

```
Y = 0 (head centered)
Z = d_standoff (constant, e.g. 1-2mm)
```

### K3.3 Rect Tube

```
Y = lateral offset (0 on flat face center, shifts at corners)
Z = standoff (constant on flat, adjusts at corners if height sensor)
```

### K3.4 Capacitive Height Following

Many machines: Z driven by capacitive sensor (auto-maintain standoff):

```gcode
M68 E0 Q1       ; enable capacitive height following
G1 X200 A360 F3000
M68 E0 Q0       ; disable (for rapid moves)
```

Z in G-code = target standoff; servo loop maintains it.

---

## K4. 5-Axis: Bevel Tilt (B-Axis)

### K4.1 B-axis Definition

B tilts cutting head from surface normal:
- B = 0° → perpendicular to surface (normal cut)
- B = +30° → tilted 30° toward feed direction (bevel)
- Typical range: ±45°

### K4.2 Applications

| Cut type | B angle | Use case |
|----------|---------|----------|
| Normal through-cut | 0° | Standard |
| V-bevel (weld prep) | 30°–45° | Butt weld preparation |
| Y-bevel | Variable | Root face + angle |
| Compound miter+bevel | B + rotated plane | Complex joints |

### K4.3 Head Direction Vector

```cpp
// N = surface normal at cut point
// T = tangent (cut direction)
// β = bevel angle (radians)

gp_Dir HeadDirection(const gp_Dir& normal, const gp_Dir& tangent, double beta) {
    gp_Vec N(normal);
    gp_Vec T(tangent);
    gp_Vec headDir = N * cos(beta) + T * sin(beta);
    return gp_Dir(headDir);
}
```

### K4.4 G-code

```gcode
G1 X150.000 A45.000 Y60.000 Z2.000 B30.000 F2000
; X=feed, A=rotation, Y=height, Z=standoff, B=bevel tilt
```

---

## K5. Feedrate Scaling (Velocity Limits)

### K5.1 Problem

Programmed F = surface speed (mm/min). Machine has per-axis velocity limits.
On diagonal cuts (helix), multiple axes move simultaneously → one may exceed limit.

### K5.2 Helix Angle

```cpp
double HelixAngle(double dX, double dA_deg, double R) {
    double dArc = R * fabs(dA_deg) * M_PI / 180.0;  // mm arc length
    return atan2(dArc, fabs(dX));  // radians
}
```

### K5.3 Axis Velocity Decomposition

```
v_x = F · cos(α)           [mm/min, X-axis]
v_a_arc = F · sin(α)       [mm/min, tangential]
ω_a = v_a_arc / R          [rad/min]
ω_a_deg = ω_a × 180/π     [deg/min]
```

### K5.4 Feedrate Ceiling

```cpp
double ScaleFeedrate(double F_programmed,
                      double helix_angle,    // radians
                      double R,              // tube radius mm
                      double Vx_max,         // X max mm/min
                      double Omega_max_deg,  // A max deg/min
                      double Vy_max = 1e9) { // Y max mm/min (if applicable)

    double cosA = cos(helix_angle);
    double sinA = sin(helix_angle);

    double F_limit = F_programmed;

    // X-axis limit
    if (cosA > 1e-6) {
        F_limit = std::min(F_limit, Vx_max / cosA);
    }

    // A-axis limit
    if (sinA > 1e-6) {
        double omega_limit_arc = Omega_max_deg * M_PI / 180.0 * R;  // mm/min
        F_limit = std::min(F_limit, omega_limit_arc / sinA);
    }

    return F_limit;
}
```

### K5.5 Example

R=25mm, Vx_max=60000 mm/min, ω_max=3600°/min, F=4000mm/min, α=45°:
```
v_x = 4000×cos45° = 2828 mm/min  ← OK (< 60000)
ω_a = 4000×sin45° / 25 = 113 rad/min = 6480°/min ← EXCEEDS 3600°/min

F_from_A = 3600 × 25 × π/180 / sin45° ≈ 2221 mm/min
F_actual = min(4000, 2221) = 2221 mm/min
```

### K5.6 Per-Segment Feedrate Assignment

```cpp
void AssignFeedrates(std::vector<TubeCLPoint>& pts,
                      double F_nominal,
                      double R,
                      const MachineParams& machine) {
    for (int i = 1; i < pts.size(); ++i) {
        double dX = pts[i].X - pts[i-1].X;
        double dA = pts[i].A - pts[i-1].A;
        double alpha = HelixAngle(dX, dA, R);
        pts[i].F = ScaleFeedrate(F_nominal, alpha, R,
                                  machine.VxMax, machine.OmegaMaxDeg);
    }
}
```

---

## K6. Acceleration Constraints: Corner Slowdown

### K6.1 Corner Speed Limit

```
v_corner = √(a_max × R_curve)

a_max = machine max centripetal acceleration (mm/s²)
R_curve = path curvature radius at corner (mm)
```

### K6.2 Deceleration Distance

```
L_decel = v² / (2 × a_max)    [mm needed to stop from speed v]
```

### K6.3 Power Compensation

Laser power phải giảm tỷ lệ với speed tại corners (tránh burn):
```cpp
double PowerAtSpeed(double v_actual, double v_nominal, double P_nominal) {
    return P_nominal * (v_actual / v_nominal);
    // Minimum floor: P_min = P_nominal × 0.1 (avoid zero power)
}
```

### K6.4 Controller Path Blending

```gcode
; LinuxCNC / Mach3: allow corner smoothing within tolerance
G64 P0.02       ; path blending with 0.02mm tolerance

; Fanuc: continuous path mode
G64              ; continuous
; or G61          ; exact stop (for sharp corners)
```

---

## K7. Singularity: A-axis 0°/360° Wrap-Around

### K7.1 Problem

Contour crosses A=0°/360° → naïve G-code: `A359 → A1` = 358° backward jump.

### K7.2 Unwrap Algorithm

```cpp
void UnwrapAngles(std::vector<TubeCLPoint>& pts) {
    for (int i = 1; i < pts.size(); ++i) {
        double delta = pts[i].A - pts[i-1].A;

        // Keep delta within (-180, +180]
        while (delta > 180.0)  delta -= 360.0;
        while (delta <= -180.0) delta += 360.0;

        pts[i].A = pts[i-1].A + delta;
    }
}
```

### K7.3 Result

```
Before: A = 355, 359, 3, 7     ← 356° backward jump!
After:  A = 355, 359, 363, 367  ← continuous forward
```

### K7.4 Cable Wrap Limit

Physical limit (e.g., ±720°). Khi gần limit → insert rewind giữa 2 features:

```cpp
void InsertRewindsIfNeeded(std::vector<TubeCLPoint>& pts,
                            double cableWrapLimit = 720.0) {
    for (int i = 1; i < pts.size(); ++i) {
        if (fabs(pts[i].A) > cableWrapLimit - 90.0) {
            // Insert rewind: rapid rotate back by 360°
            // Must be between features (not mid-cut)
            double rewindTarget = pts[i].A - 360.0 * Sign(pts[i].A);
            InsertRapidRewind(pts, i, rewindTarget);
        }
    }
}
```

### K7.5 G-code Rewind

```gcode
; Between features: rewind A from 700° to 340°
M5                  ; laser off
G0 Z50.0            ; retract
G0 A340.000         ; rapid rewind (700 - 360 = 340)
; Continue cutting from A=340...
```

### K7.6 Controller Config

- **Fanuc:** Parameter 1008 bit 0 = 1 (disable rotary rollover)
- **Siemens 840D:** ROTAUTO / ROT_AX_POSS
- **LinuxCNC:** WRAPPED_ROTARY = 0 in INI (continuous rotation)

---

## K8. Chuck/Jaw Avoidance Zone

### K8.1 Geometry

```
Chuck face: X = 0 (hoặc X_chuck)
Jaw grip length: L_jaw (20-80mm tùy tube OD)
Safety clearance: d_safe (5-10mm)

Minimum cut X position:
  X_min_cut = L_jaw + d_safe
```

### K8.2 Feature Validation

```cpp
bool IsFeatureInSafeZone(const TubeFeature& f, double X_min_cut) {
    return f.xMin >= X_min_cut;
}

void ValidateAllFeatures(const std::vector<TubeFeature>& features,
                          double X_min_cut) {
    for (const auto& f : features) {
        if (f.xMin < X_min_cut) {
            WARN("Feature " + f.name + " at X=" + std::to_string(f.xMin)
                 + " is inside chuck grip zone (min=" + std::to_string(X_min_cut) + ")");
        }
    }
}
```

### K8.3 Re-grip cho Long Tubes (> 3m)

Khi tube dài hơn machine travel range:

```
Usable X range per grip: X_range = X_max_travel - X_min_cut
Number of re-grips: N = ceil(tube_length / X_range) - 1

Sequence:
  Grip 1: Cut features in [X_min_cut, X_range]
  Re-grip: advance tube by X_advance
  Grip 2: Cut features in [X_min_cut, X_range] (new reference)
  ...
```

### K8.4 Re-grip G-code Sequence

```gcode
; === End of grip 1 cuts ===
M5                          ; laser off
G0 Z[safe_height]           ; retract head
G0 X[park_position]         ; head clear of chuck

; Machine-specific re-grip
M100                        ; open chuck
G0 X[advance_amount]        ; feed tube forward (or separate axis)
M101                        ; close chuck

; Reset X reference (or apply offset)
G92 X0                      ; set current position as new X=0
; OR: G10 L2 P1 X[offset]  ; adjust work coordinate offset

; === Begin grip 2 cuts ===
G0 Z[cut_height]
; ... continue cutting ...
```

### K8.5 Tail Support (Steady Rest)

Tubes > 3m: cần roller support ở đuôi để tránh sag:
```
Sag = (w × L⁴) / (384 × E × I)

w = weight per unit length (kg/mm)
L = unsupported span (mm)
E = Young's modulus
I = moment of inertia of tube cross-section
```

Nếu sag > 0.5mm → cần steady rest support.

---

## Summary — Section K Complete

| Item | Config | Key Formula |
|------|--------|-------------|
| K1 XA | 2-axis round | A = atan2(y,z)×180/π |
| K2 XYA | 3-axis rect | Y = face_dim/2 + standoff |
| K3 XYZA | 4-axis any | Z = capacitive standoff |
| K4 5-axis | + bevel | HeadDir = N·cosβ + T·sinβ |
| K5 Feedrate | all | F_act = min(F, Vx/cosα, ω·R/sinα) |
| K6 Accel | all | v_corner = √(a_max × R_curve) |
| K7 Wrap | round | unwrap Δ ∈ (-180, +180] |
| K8 Chuck | all | X_min = L_jaw + d_safe |

---

## Phase 1 Research — COMPLETE

Tất cả 11 sections (A–K) đã hoàn thành deep research.

---

## References

- BLM Group — 3D laser tube cutting kinematics
- ANCA Motion TubeCut Master — multi-axis tube cutting
- Fanuc / Siemens — rotary axis configuration parameters
- Feedrate profile shaping under axis constraints (MDPI Machines)
- Golden Laser i25A/i35A — 5-axis tube laser specs
- The Fabricator — fiber laser bevel cutting
