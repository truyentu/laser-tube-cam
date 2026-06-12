# Research I: Lead-In / Lead-Out cho Laser Tube Cutting

Date: 2026-06-05
Status: Complete

---

## Tổng quan

Lead-in = đường tiếp cận từ pierce point vào contour cắt.
Lead-out = đường rời khỏi contour (overcut) sau khi hoàn thành loop.

```
Pierce point (laser xuyên material)
    │
    ├── Lead-in (arc hoặc line) → tangent vào contour
    │
    ├── Contour cutting (full loop)
    │
    └── Lead-out (overcut) → đảm bảo closed → laser off → retract
```

---

## I1. Arc Lead-In Geometry

### I1.1 Concept

Arc lead-in = circular arc **tangent** với contour tại entry point (G1 continuity).

```
          P_pierce (★ pierce here)
         ╱
        ╱  arc radius r
       ╱
      ●───────── Contour ──────────→
   P_entry     (tangent at entry)
```

### I1.2 Mathematical Formula

```
Given:
  P_entry = (xe, ye)       — điểm bắt đầu cắt trên contour
  T = (tx, ty)             — unit tangent vector tại P_entry (hướng cắt)
  N_out = (ty, -tx)        — outward normal (cho outer contour CCW)
  r                        — arc radius (2–5mm)
  θ                        — sweep angle (60°–120°, thường 90°)

Arc center (outer contour):
  C = P_entry + r · N_out = (xe + r·ty, ye - r·tx)

Pierce point (rotate P_entry quanh C ngược hướng arc):
  V = P_entry - C = (-r·ty, r·tx)
  V_rotated = Rotate(V, +θ)

  P_pierce = C + V_rotated
  P_pierce.x = xe + r·ty·(1 - cosθ) - r·tx·sinθ
  P_pierce.y = ye - r·tx·(1 - cosθ) - r·ty·sinθ
```

### I1.3 Implementation

```cpp
struct ArcLeadIn {
    Point2D piercePoint;
    Point2D arcCenter;
    double radius;
    double startAngle;   // at pierce
    double endAngle;     // at entry
    bool ccw;            // arc direction
};

ArcLeadIn ComputeArcLeadIn(
    const Point2D& entry,
    const Vec2D& tangent,     // unit tangent at entry
    double radius,
    double sweepAngle,        // radians (π/2 = 90°)
    bool isOuterContour) {

    ArcLeadIn result;
    result.radius = radius;

    // Normal direction (outward for outer, inward for hole)
    Vec2D normal;
    if (isOuterContour) {
        normal = {tangent.y, -tangent.x};   // right of travel = outward
    } else {
        normal = {-tangent.y, tangent.x};   // left of travel = into slug
    }

    // Arc center
    result.arcCenter = {entry.x + radius * normal.x,
                        entry.y + radius * normal.y};

    // Vector from center to entry
    Vec2D V = {entry.x - result.arcCenter.x,
               entry.y - result.arcCenter.y};

    // Rotate V by +sweepAngle to get pierce point
    double cs = cos(sweepAngle), sn = sin(sweepAngle);
    Vec2D Vrot = {V.x * cs - V.y * sn, V.x * sn + V.y * cs};

    result.piercePoint = {result.arcCenter.x + Vrot.x,
                          result.arcCenter.y + Vrot.y};

    // Angles for G-code
    result.startAngle = atan2(Vrot.y, Vrot.x);
    result.endAngle = atan2(V.y, V.x);
    result.ccw = isOuterContour;  // CCW for outer, CW for hole

    return result;
}
```

### I1.4 Typical Parameters

| Material thickness | Arc radius | Sweep angle |
|-------------------|-----------|-------------|
| < 2mm | 1.5–2mm | 60°–90° |
| 2–6mm | 2–3mm | 90° |
| 6–12mm | 3–5mm | 90°–120° |

---

## I2. Line Lead-In Geometry

### I2.1 Concept

Đường thẳng từ pierce point đến entry, tiếp cận contour tại góc α.
Đơn giản hơn arc nhưng có velocity discontinuity tại entry.

### I2.2 Formula

```
Given:
  P_entry, T (tangent), L (length), α (approach angle)

Lead-in direction (arriving at entry):
  D = (tx·cosα - ty·sinα, tx·sinα + ty·cosα)

Pierce point:
  P_pierce = P_entry - L · D

  P_pierce.x = xe - L·(tx·cosα - ty·sinα)
  P_pierce.y = ye - L·(tx·sinα + ty·cosα)
```

### I2.3 Implementation

```cpp
Point2D ComputeLineLeadIn(
    const Point2D& entry,
    const Vec2D& tangent,
    double length,
    double angle_rad,    // approach angle (15°-45° typical)
    bool isOuterContour) {

    // Flip angle for hole (approach from inside slug)
    double alpha = isOuterContour ? angle_rad : -angle_rad;

    // Lead-in direction
    double dx = tangent.x * cos(alpha) - tangent.y * sin(alpha);
    double dy = tangent.x * sin(alpha) + tangent.y * cos(alpha);

    // Pierce point = entry - length × direction
    return {entry.x - length * dx, entry.y - length * dy};
}
```

### I2.4 When to Use

- Controller không support arc interpolation
- Tight spaces (arc won't fit)
- Very thin material (< 1mm) where arc lead-in is overkill

---

## I3. Pierce Point Selection

### I3.1 Scoring Algorithm

```cpp
double ScorePierceCandidate(int idx,
                             const std::vector<Point2D>& contour,
                             bool isHole,
                             double leadInRadius) {
    double score = 100.0;

    // 1. Curvature penalty (avoid corners)
    double kappa = LocalCurvature(idx, contour);
    score -= std::min(kappa * 50.0, 80.0);  // high curvature → big penalty

    // 2. Straight segment bonus
    double straightLen = StraightRunLength(idx, contour, /*tol=*/ 0.01);
    score += std::min(straightLen / 10.0, 30.0);  // up to +30 for long straight

    // 3. Corner proximity penalty
    double distToCorner = DistanceToNearestCorner(idx, contour);
    if (distToCorner < 3.0) {  // mm
        score -= 60.0 * (1.0 - distToCorner / 3.0);
    }

    // 4. Lead-in clearance (collision check)
    if (!LeadInFitsWithoutCollision(idx, contour, leadInRadius)) {
        score -= 200.0;  // effectively disqualified
    }

    // 5. For outer: prefer lower edge (less visible)
    if (!isHole) {
        double yNorm = NormalizedY(idx, contour);  // 0=bottom, 1=top
        score += (1.0 - yNorm) * 10.0;
    }

    return score;
}

int SelectBestPiercePoint(const std::vector<Point2D>& contour,
                           bool isHole, double leadInRadius) {
    int bestIdx = 0;
    double bestScore = -1e9;

    int step = std::max(1, (int)contour.size() / 64);
    for (int i = 0; i < contour.size(); i += step) {
        double s = ScorePierceCandidate(i, contour, isHole, leadInRadius);
        if (s > bestScore) {
            bestScore = s;
            bestIdx = i;
        }
    }
    return bestIdx;
}
```

### I3.2 Preferred Zones

| Feature | Best pierce location | Avoid |
|---------|---------------------|-------|
| Outer profile | Middle of longest straight | Corners |
| Circular hole | Any point (uniform curvature) | — |
| Slot | Long straight side | Semicircular ends |
| Square hole | Middle of longest side | Corners (within 3mm) |
| Cope/saddle | Midpoint (lowest curvature) | Peaks (max curvature) |

---

## I4. Lead-In cho Small Features (< 2mm)

### I4.1 Decision Tree

```
Feature diameter D:

D < 1.0mm → Pierce on contour (no lead-in), soft pierce (low power)
D < 3×r_standard → Micro lead-in: L=D×0.15, α=60°
D ≥ 3×r_standard → Normal arc/line lead-in
```

### I4.2 Micro Lead-In

```cpp
Point2D ComputeMicroLeadIn(const Point2D& entry,
                            const Vec2D& tangent,
                            double featureDiameter) {
    double L = std::max(0.3, featureDiameter * 0.15);  // 15% of diameter
    double alpha = 60.0 * M_PI / 180.0;  // steep angle
    return ComputeLineLeadIn(entry, tangent, L, alpha, false);
}
```

### I4.3 Alternatives

- **Power ramping:** Start at 30% power on contour, ramp to 100% over 0.5mm
- **Spiral-out:** Pierce at slug center, spiral outward to contour (for D = 2-5mm)
- **Direct pierce:** No lead-in, pierce directly on contour (D < 1mm)

---

## I5. Lead-Out (Overcut)

### I5.1 Purpose

Sau khi cắt đủ 360° quay lại P_entry, tiếp tục cắt thêm 1 chút → đảm bảo closed.

### I5.2 Parameters

```
Overcut distance: 0.5–2.0mm (typical)
  Too little: slug không rơi (incomplete closure)
  Too much: double-cut zone → kerf rộng hơn, surface rough

Guidelines:
  Thin metal (< 2mm): 0.3–0.8mm
  Medium (2-6mm): 0.5–1.5mm
  Thick (> 6mm): 1.0–2.0mm
```

### I5.3 Types

**Linear overcut (phổ biến nhất):**
```cpp
Point2D ComputeLinearOvercut(const Point2D& entry,
                              const Vec2D& exitTangent,
                              double overcutDist) {
    return {entry.x + exitTangent.x * overcutDist,
            entry.y + exitTangent.y * overcutDist};
}
```

**Arc overcut (smooth exit):**
```cpp
// Small arc curving away from contour
// Better for thin material: avoids re-cutting the exact same line
ArcLeadIn ComputeArcOvercut(const Point2D& entry,
                              const Vec2D& tangent,
                              double radius = 1.0,
                              double sweep = M_PI / 4.0) {  // 45°
    // Same math as arc lead-in but exit direction
    return ComputeArcLeadIn(entry, tangent, radius, sweep, true);
}
```

### I5.4 G-code

```gcode
; ... contour loop complete, back at entry ...
G1 X[overcut_x] A[overcut_a] F[cut_feed]   ; overcut
M5                                           ; laser off
G0 Z[safe_height]                            ; retract
```

---

## I6. Lead-In trên Ống Vuông tại Corner

### I6.1 Rule

```
TOÀN BỘ lead-in geometry phải nằm TRONG 1 face duy nhất.
KHÔNG được cross fold line trong lúc lead-in.
```

### I6.2 Minimum Distance from Fold

```
d_safe = r_lead_in + r_lead_in × sin(θ/2) + 1.0mm

Ví dụ: r=2mm, θ=90°:
  d_safe = 2 + 2×sin(45°) + 1 = 2 + 1.41 + 1 ≈ 4.4mm

→ Entry point phải cách fold line ít nhất 4.4mm
```

### I6.3 Implementation

```cpp
int ClampEntryAwayFromFold(int entryIdx,
                            const std::vector<Point2D>& contour,
                            const TubeGeometry& tube,
                            double leadInRadius) {
    double dSafe = leadInRadius * (1.0 + sin(M_PI/4.0)) + 1.0;
    auto folds = tube.GetFoldVPositions();

    double vEntry = contour[entryIdx].y;  // v = circumferential

    for (double foldV : folds) {
        if (fabs(vEntry - foldV) < dSafe) {
            // Too close to fold → shift entry along contour
            // Try both directions, pick one with better score
            int shifted = ShiftAlongContour(entryIdx, contour, dSafe);
            return shifted;
        }
    }
    return entryIdx;  // OK, not near fold
}
```

---

## I7. Collision Detection

### I7.1 What to Check

1. Lead-in arc/line **intersects** another feature's contour
2. Pierce point **lands on** another feature
3. Lead-in **exits tube surface** (v < 0 or v > perimeter)

### I7.2 Segment Intersection Test

```cpp
bool SegmentsIntersect(const Point2D& P1, const Point2D& P2,
                        const Point2D& P3, const Point2D& P4) {
    Vec2D d1 = {P2.x - P1.x, P2.y - P1.y};
    Vec2D d2 = {P4.x - P3.x, P4.y - P3.y};
    double cross = d1.x * d2.y - d1.y * d2.x;

    if (fabs(cross) < 1e-10) return false;  // parallel

    Vec2D diff = {P3.x - P1.x, P3.y - P1.y};
    double t = (diff.x * d2.y - diff.y * d2.x) / cross;
    double s = (diff.x * d1.y - diff.y * d1.x) / cross;

    return (t >= -0.001 && t <= 1.001 && s >= -0.001 && s <= 1.001);
}
```

### I7.3 Full Collision Check

```cpp
bool CheckLeadInCollision(
    const std::vector<Point2D>& leadInPath,  // discretized arc/line
    const std::vector<std::vector<Point2D>>& allContours,
    int skipContourIdx,    // don't check against own contour
    double tubePerimeter,
    double tubeLength) {

    for (int i = 0; i < leadInPath.size() - 1; ++i) {
        Point2D A = leadInPath[i];
        Point2D B = leadInPath[i + 1];

        // Check tube boundary
        if (A.y < 0 || A.y > tubePerimeter || A.x < 0 || A.x > tubeLength)
            return true;

        // Check against all other contours
        for (int c = 0; c < allContours.size(); ++c) {
            if (c == skipContourIdx) continue;
            const auto& contour = allContours[c];
            for (int j = 0; j < contour.size() - 1; ++j) {
                if (SegmentsIntersect(A, B, contour[j], contour[j+1]))
                    return true;
            }
        }
    }
    return false;
}
```

### I7.4 Recovery Strategy

```
1. Shift entry ±5mm along contour → recompute → recheck
2. Reduce radius 25% → recompute → recheck
3. Switch arc → line lead-in (smaller footprint)
4. Reduce sweep angle (90° → 45°)
5. Micro lead-in (I4)
6. Fallback: direct pierce on contour (no lead-in)
```

```cpp
std::optional<ArcLeadIn> FindValidLeadIn(
    int entryIdx,
    const std::vector<Point2D>& contour,
    const std::vector<std::vector<Point2D>>& allContours,
    int contourIdx,
    const LeadInParams& params,
    const TubeGeometry& tube) {

    double radius = params.arcRadius;
    double sweep = params.sweepAngle;

    for (int attempt = 0; attempt < 6; ++attempt) {
        auto leadIn = ComputeArcLeadIn(
            contour[entryIdx], TangentAt(entryIdx, contour),
            radius, sweep, params.isOuter);

        auto path = DiscretizeArc(leadIn, 0.1);  // 0.1mm chord

        if (!CheckLeadInCollision(path, allContours, contourIdx,
                                   tube.perimeter, tube.length)) {
            return leadIn;  // valid!
        }

        // Recovery
        switch (attempt) {
            case 0: entryIdx = ShiftEntry(entryIdx, contour, +5.0); break;
            case 1: entryIdx = ShiftEntry(entryIdx, contour, -5.0); break;
            case 2: radius *= 0.75; break;
            case 3: sweep *= 0.5; break;
            case 4: radius = 0.5; sweep = 0.3; break;  // micro
            case 5: return std::nullopt;  // give up, direct pierce
        }
    }
    return std::nullopt;
}
```

---

## Summary

| Item | Key Formula / Concept |
|------|----------------------|
| I1 Arc | C = P_entry + r·N; P_pierce = C + Rotate(P_entry-C, θ) |
| I2 Line | P_pierce = P_entry - L·Rotate(T, α) |
| I3 Pierce selection | Weighted score: curvature, straight length, corner dist, clearance |
| I4 Small features | D < 3r → micro lead-in (L=D×0.15); D < 1mm → direct pierce |
| I5 Overcut | 0.5–2mm past entry; linear or arc exit |
| I6 Rect corner | Lead-in must stay within 1 face; d_safe from fold |
| I7 Collision | Segment intersection test; 6-step recovery strategy |

---

## References

- Amada AP100 — lead-in/out parameter taxonomy
- SigmaNest — pierce point reduction, lead-in constraints
- Hypertherm SureCut — adaptive lead size per hole/material
- Carveco — lead-in/out definitions for closed contour profiling
