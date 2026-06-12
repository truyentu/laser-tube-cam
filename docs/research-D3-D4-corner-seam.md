# Research D3-D4: Corner Radius & Seam Line Placement

Date: 2026-06-04
Status: Complete

---

## D3. Corner Radius Transition Zone

### D3.1 Geometry

Ống vuông/chữ nhật thực tế có corner radius r (thường 1–3× wall thickness).
Mỗi corner = quarter circle arc, arc length = πr/2.

**Perimeter có corner radius:**
```
P = 2(W - 2r) + 2(H - 2r) + 4·(πr/2)
  = 2(W + H) - 8r + 2πr
  = 2(W + H) + 2r(π - 4)
```

(Luôn < 2(W+H) vì π - 4 < 0)

### D3.2 Segment Layout (8 segments)

Bắt đầu từ giữa bottom face, đi CCW:

| # | Segment | Type | Length | Cumulative |
|---|---------|------|--------|-----------|
| 0 | Bottom-right half | Flat | W/2 - r | W/2 - r |
| 1 | Bottom-Right arc | Arc | πr/2 | W/2 - r + πr/2 |
| 2 | Right face | Flat | H - 2r | ... |
| 3 | Top-Right arc | Arc | πr/2 | ... |
| 4 | Top face | Flat | W - 2r | ... |
| 5 | Top-Left arc | Arc | πr/2 | ... |
| 6 | Left face | Flat | H - 2r | ... |
| 7 | Bottom-Left arc | Arc | πr/2 | ... |
| 8 | Bottom-left half | Flat | W/2 - r | P |

### D3.3 Corner Arc — 3D Position Mapping

4 corner centers (trên cross-section YZ plane):
```
BR: (cy, cz) = (+W/2 - r, -H/2 + r)
TR: (cy, cz) = (+W/2 - r, +H/2 - r)
TL: (cy, cz) = (-W/2 + r, +H/2 - r)
BL: (cy, cz) = (-W/2 + r, -H/2 + r)
```

Mỗi arc có start angle:
```
BR: φ_start = -π/2   (sweep -π/2 → 0)
TR: φ_start = 0      (sweep 0 → +π/2)
TL: φ_start = +π/2   (sweep +π/2 → π)
BL: φ_start = π      (sweep π → 3π/2)
```

**Tại arc position s_local ∈ [0, πr/2]:**
```
θ = φ_start + s_local / r

y_3d = cy + r · cos(θ)
z_3d = cz + r · sin(θ)
```

### D3.4 Machine Behavior tại Corner

**A-axis angle:** Outward normal = radial direction tại θ:
```
A(s) = θ = φ_start + (s - s_corner_start) / r

Rate: dA/ds = 1/r    (rad/mm)
```

Trên flat face: dA/ds = 0 (A giữ nguyên).

**Y-head position** (maintain standoff d):
```
Y_head = cy + (r + d) · cos(θ)
Z_head = cz + (r + d) · sin(θ)
```

Head di chuyển trên arc bán kính (r + d) — lớn hơn corner radius.

### D3.5 Feedrate Constraint tại Corner

Giới hạn tốc độ tại corner (binding constraints):

```
F_max_corner = min(
    V_Y · r / (r + d),       ← Y-axis speed limit
    V_Z · r / (r + d),       ← Z-axis speed limit
    ω_A · r                   ← A-axis angular speed limit (thường dominant)
)
```

**Corner amplification factor:** `(1 + d/r)`

Ví dụ: r = 1.5mm, d = 1mm, ω_A = 200°/s = 3.49 rad/s:
```
F_max = 3.49 × 1.5 = 5.24 mm/s = 314 mm/min
```

So với flat face feedrate 3000-8000 mm/min → **giảm 10-25x tại corner!**

### D3.6 Sampling Density tại Corner

Cho chord error tolerance ε:
```
Δθ_max = √(8ε / R_eff)        R_eff = r + d
Δs_max = r · Δθ_max = √(8ε · r² / (r + d))
```

Ví dụ: r = 1.5mm, d = 1mm, ε = 0.01mm:
```
Δs_max = √(8 × 0.01 × 2.25 / 2.5) ≈ 0.27mm
```

→ ~6 points per corner arc (πr/2 ≈ 2.36mm / 0.27mm).
So với flat: 1 point mỗi 1-5mm.

### D3.7 Implementation

```cpp
struct CornerArcParams {
    double cy, cz;          // center trên cross-section
    double phiStart;        // start angle
    double radius;          // corner radius r
    double vStart;          // v position where arc begins
};

struct RoundedRectUnwrapper {
    double W, H, r;         // tube dimensions
    double standoff;        // nozzle standoff d
    double perimeter;
    std::vector<CornerArcParams> corners;  // 4 corners

    void Init() {
        perimeter = 2*(W + H) + 2*r*(M_PI - 4.0);
        // Setup 4 corners with positions...
    }

    // Xác định segment type tại v
    enum SegType { FLAT, ARC };

    struct SegInfo {
        SegType type;
        int segIndex;       // 0-7
        double localS;      // offset trong segment
        double A_rad;       // A-axis angle (radians)
        double Y_head;      // head Y position
        double Z_head;      // head Z position
    };

    SegInfo Evaluate(double v) const {
        v = fmod(v, perimeter);
        if (v < 0) v += perimeter;

        double accum = 0;
        // Walk through 8 segments to find which contains v
        // ... (piecewise evaluation)

        // If in corner arc:
        // θ = φ_start + localS / r
        // A = θ
        // Y_head = cy + (r + standoff) * cos(θ)
        // Z_head = cz + (r + standoff) * sin(θ)

        // If on flat face:
        // A = face normal angle (0, π/2, π, 3π/2)
        // Y_head = face distance + standoff
    }

    // Adaptive sampling: dense at corners
    std::vector<double> GenerateSamplePositions(double chordError) const {
        std::vector<double> positions;
        double v = 0;

        while (v < perimeter) {
            positions.push_back(v);
            auto seg = Evaluate(v);
            if (seg.type == ARC) {
                double ds = sqrt(8.0 * chordError * r * r / (r + standoff));
                v += ds;
            } else {
                v += 1.0;  // flat: 1mm step (adjustable)
            }
        }
        return positions;
    }
};
```

---

## D4. Seam Line Placement

### D4.1 Vấn đề

Seam = đường cắt mở khi trải phẳng (v = 0 ≡ v = P).
Feature vượt qua seam → bị split → cần wire merging (phức tạp).

**Mục tiêu:** Tìm vị trí seam MINIMIZE số features bị split.

### D4.2 Feature Angular Span

Mỗi feature chiếm khoảng [v_min, v_max] trên chu vi:

```cpp
struct FeatureSpan {
    double vMin, vMax;  // arc-length span trên perimeter
    bool wrapsAround;   // vMax < vMin (feature bao quanh seam hiện tại)
};

// Tính span từ feature boundary points
FeatureSpan ComputeSpan(const std::vector<gp_Pnt>& boundaryPts,
                         const TubeUnwrapper& unwrapper) {
    double vMin = 1e9, vMax = -1e9;
    for (const auto& pt : boundaryPts) {
        auto uv = unwrapper.Forward(pt);
        vMin = std::min(vMin, uv.v);
        vMax = std::max(vMax, uv.v);
    }
    // Check wrap-around: nếu span > P/2 → likely wrapping
    bool wraps = (vMax - vMin) > unwrapper.perimeter / 2.0;
    return {vMin, vMax, wraps};
}
```

### D4.3 Sweep-Line Algorithm

```cpp
struct SeamCandidate {
    double position;    // v position
    int splitCount;     // số features bị split tại position này
};

std::vector<SeamCandidate> FindOptimalSeam(
    const std::vector<FeatureSpan>& features,
    double perimeter) {

    // Events: feature start (+1) và end (-1)
    struct Event {
        double v;
        int delta;  // +1 = feature opens, -1 = closes
    };
    std::vector<Event> events;
    int baseSplits = 0;  // wrap-around features (always split)

    for (const auto& f : features) {
        if (f.wrapsAround) {
            baseSplits++;
            events.push_back({f.vMax, -1});
            events.push_back({f.vMin, +1});
        } else {
            events.push_back({f.vMin, +1});
            events.push_back({f.vMax, -1});
        }
    }

    std::sort(events.begin(), events.end(),
        [](const Event& a, const Event& b) { return a.v < b.v; });

    // Sweep: count active features at each gap
    int active = baseSplits;
    int minSplits = features.size();
    std::vector<SeamCandidate> best;
    double prevV = 0;

    for (const auto& evt : events) {
        if (evt.v > prevV + 1e-6) {
            // Gap [prevV, evt.v]: seam here → active splits
            double midV = (prevV + evt.v) / 2.0;
            if (active < minSplits) {
                minSplits = active;
                best.clear();
                best.push_back({midV, active});
            } else if (active == minSplits) {
                best.push_back({midV, active});
            }
        }
        active += evt.delta;
        prevV = evt.v;
    }

    // Check final gap [prevV, P]
    if (perimeter > prevV + 1e-6) {
        double midV = (prevV + perimeter) / 2.0;
        if (active <= minSplits) {
            best.push_back({midV, active});
        }
    }

    return best;
}
```

### D4.4 Tiebreaking (Secondary Criteria)

Khi nhiều positions có cùng min splits, chọn theo ưu tiên:

```cpp
double ChooseBestSeam(const std::vector<SeamCandidate>& candidates,
                       double W, double H, double r) {
    // Priority 1: Tránh corner arcs
    std::vector<SeamCandidate> filtered;
    for (const auto& c : candidates) {
        if (!IsInCornerArc(c.position, W, H, r)) {
            filtered.push_back(c);
        }
    }
    if (filtered.empty()) filtered = candidates;

    // Priority 2: Prefer bottom face center (v ≈ 0)
    // → chọn candidate gần 0 hoặc gần P nhất
    std::sort(filtered.begin(), filtered.end(),
        [&](const SeamCandidate& a, const SeamCandidate& b) {
            double distA = std::min(a.position, P - a.position);
            double distB = std::min(b.position, P - b.position);
            return distA < distB;
        });

    return filtered[0].position;
}

bool IsInCornerArc(double v, double W, double H, double r) {
    // Check nếu v nằm trong bất kỳ corner arc zone nào
    double arcLen = M_PI * r / 2.0;
    double flatBottom = W/2.0 - r;
    std::vector<double> arcStarts = {
        flatBottom,                              // BR
        flatBottom + arcLen + (H - 2*r),         // TR
        flatBottom + 2*arcLen + (H-2*r) + (W-2*r), // TL
        flatBottom + 3*arcLen + 2*(H-2*r) + (W-2*r) // BL
    };
    for (double s : arcStarts) {
        if (v >= s && v <= s + arcLen) return true;
    }
    return false;
}
```

### D4.5 Placement Strategies

| Strategy | Vị trí | Khi nào dùng |
|----------|--------|-------------|
| Default | Bottom center (v=0) | Không có yêu cầu đặc biệt |
| Anti-weld | Top center (đối diện weld seam) | ERW tube có weld ở bottom |
| Optimal | Algorithm tìm min splits | Nhiều features |
| User-defined | User chọn trên UI | Override manual |

### D4.6 Cylinder Seam — Đơn giản hơn

Cho cylinder, seam = 1 đường thẳng dọc trục tại angle θ_seam:
```
v_seam = R · θ_seam

Chọn θ_seam sao cho KHÔNG feature nào cross [θ_min, θ_max] chứa θ_seam.
```

Algorithm tương tự nhưng trên angular domain [0, 2π].

### D4.7 Handling Mandatory Splits

Khi min_splits > 0 (không tránh được split):

```
Feature bị split tại v_seam:
  Part A: [v_seam, v_max] → phía phải trong unwrap (v > 0)
  Part B: [v_min, v_seam] → phía trái (wrap sang v = P)

Toolpath:
  1. Pierce + cut Part A
  2. Rapid travel
  3. Cut Part B (nối vào cuối Part A trên 3D)
  → Machine cắt liên tục vì 3D endpoints trùng nhau (chỉ khác v trong 2D)
```

Thực tế: controller biết A-axis wrap → G-code output bình thường, machine tự xoay qua 0°/360°.

---

## Summary

| Topic | Key Formula |
|-------|-------------|
| Perimeter with corners | P = 2(W+H) + 2r(π-4) |
| Corner arc length | πr/2 per corner |
| A-axis rate at corner | dA/ds = 1/r rad/mm |
| Feedrate limit | F_max = ω_A · r |
| Sampling step at corner | Δs = √(8ε·r²/(r+d)) |
| Optimal seam | Sweep-line O(N log N) |

---

## References

- Machine kinematics for rounded rectangular tube cutting
- Beckhoff TF5290 CNC Cutting Plus — edge rounding transitions
- ASTM A500 — standard corner radius = 2× wall thickness
