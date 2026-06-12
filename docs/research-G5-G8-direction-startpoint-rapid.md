# Research G5-G8: Direction, Start Point, Multi-Pass & Rapid Moves

Date: 2026-06-04
Status: Complete

---

## G5. Direction Assignment: CW vs CCW

### G5.1 Tại sao Direction quan trọng

| Yếu tố | Ảnh hưởng |
|---------|-----------|
| Kerf compensation | G41 (left) vs G42 (right) phụ thuộc hướng đi |
| Dross formation | Dross tích tụ 1 phía kerf → hướng đúng = dross trên scrap |
| Controller convention | G2 = CW, G3 = CCW (nhìn từ +Z) |

### G5.2 Standard Convention

```
Outer contour → CCW → G41 (left-side kerf comp) → offset OUTWARD
Inner hole    → CW  → G42 (right-side kerf comp) → offset INWARD

Result: laser luôn offset VỀ PHÍA SCRAP, giữ part dimension đúng.
```

### G5.3 Detection & Enforcement

```cpp
double SignedArea(const std::vector<Point2D>& contour) {
    double area = 0;
    int n = contour.size();
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        area += contour[i].x * contour[j].y;
        area -= contour[j].x * contour[i].y;
    }
    return area / 2.0;
    // > 0 → CCW, < 0 → CW
}

void EnforceDirection(std::vector<Point2D>& contour, bool isOuter) {
    double area = SignedArea(contour);
    bool isCCW = (area > 0);

    // Outer → want CCW, Hole → want CW
    bool wantCCW = isOuter;

    if (wantCCW && !isCCW) {
        std::reverse(contour.begin(), contour.end());
    } else if (!wantCCW && isCCW) {
        std::reverse(contour.begin(), contour.end());
    }
}
```

### G5.4 G-code Kerf Compensation

```gcode
; Outer contour (CCW, G41 = left offset = outward)
G41 D[kerf_offset]
G3 X... A... I... K... F2800    ; CCW arc moves
; ...
G40                              ; cancel comp before closing

; Hole (CW, G42 = right offset = inward)
G42 D[kerf_offset]
G2 X... A... I... K... F2800    ; CW arc moves
; ...
G40
```

---

## G6. Start Point Selection

### G6.1 Criteria (Priority Order)

| # | Criterion | Reason |
|---|-----------|--------|
| 1 | NOT at corner (angle < 150°) | Pierce quality kém tại corner |
| 2 | NOT at minimum radius | Stress concentration |
| 3 | Middle of longest straight | Best pierce quality |
| 4 | Inside slug (cho holes) | Blemish trên scrap |
| 5 | Least-visible edge (outer) | Cosmetic |
| 6 | Đủ chỗ cho lead-in | Cần space cho approach |

### G6.2 Scoring Algorithm

```cpp
struct StartCandidate {
    int index;
    Point2D position;
    double score;
};

double ScoreCandidate(int idx, const std::vector<Point2D>& contour,
                       bool isHole) {
    double score = 100.0;

    // Penalty: near corner
    double angle = InteriorAngleAt(idx, contour);  // degrees
    if (angle < 150.0) {
        score -= 80.0 * (1.0 - angle / 150.0);
    }

    // Penalty: small radius
    double localR = EstimateLocalRadius(idx, contour);
    if (localR < 3.0) {  // < 3mm radius
        score -= 50.0 * (1.0 - localR / 3.0);
    }

    // Bonus: on long straight segment
    double segLen = StraightSegmentLengthAt(idx, contour);
    score += std::min(segLen / 20.0, 1.0) * 30.0;

    // Bonus: for outer contour, prefer bottom (less visible)
    if (!isHole) {
        double yMin = MinY(contour);
        double yMax = MaxY(contour);
        double yNorm = (contour[idx].y - yMin) / (yMax - yMin + 1e-9);
        score += (1.0 - yNorm) * 10.0;  // lower = better
    }

    return score;
}

int SelectStartPoint(const std::vector<Point2D>& contour, bool isHole) {
    int bestIdx = 0;
    double bestScore = -1e9;

    // Sample every N-th point (or all if contour is small)
    int step = std::max(1, (int)contour.size() / 64);
    for (int i = 0; i < contour.size(); i += step) {
        double s = ScoreCandidate(i, contour, isHole);
        if (s > bestScore) {
            bestScore = s;
            bestIdx = i;
        }
    }

    return bestIdx;
}

// Rotate contour to start at selected index
void RotateContourStart(std::vector<Point2D>& contour, int startIdx) {
    std::rotate(contour.begin(), contour.begin() + startIdx, contour.end());
}
```

### G6.3 Through-Hole: Pierce inside Slug

```
Pierce point = contour start point + offset INWARD (toward hole center)

   ┌──────────────────┐
   │     SLUG         │
   │   (scrap)        │
   │      ★ ← pierce │
   │     ╱            │
   │   lead-in arc    │
   │  ╱               │
   ├─●─── contour ────┤  ← start point on contour
   │                   │
   └───────────────────┘
```

```cpp
Point2D ComputePiercePoint(const Point2D& startPt,
                            const Point2D& inwardNormal,
                            double leadInLength) {
    return {startPt.x + inwardNormal.x * leadInLength,
            startPt.y + inwardNormal.y * leadInLength};
}
```

---

## G7. Multi-Pass Cutting

### G7.1 When to Use

| Wall thickness | Passes | Typical setup |
|---------------|--------|---------------|
| < 3mm | 1 pass | Standard |
| 3–6mm | 1 pass | Higher power/slower speed |
| 6–10mm | 2 passes | Score + through |
| > 10mm | 2–3 passes | Rare cho tube cutting |

Tube cutting: wall thickness thường < 6mm → **single pass** gần như luôn đủ.

### G7.2 Parameter Table per Pass

```cpp
struct PassParams {
    int passNumber;
    double powerPct;          // 0–100%
    double feedRate;          // mm/min
    double focusOffset;       // mm (shift focal point per pass)
    double gasPressure;       // bar
    int pierceDelay_ms;       // ms
};

std::vector<PassParams> GetPassTable(double thickness_mm) {
    if (thickness_mm <= 3.0) {
        return {{1, 100, 3500, 0.0, 0.6, 300}};
    }
    if (thickness_mm <= 6.0) {
        return {{1, 100, 2000, 0.0, 0.8, 500}};
    }
    if (thickness_mm <= 10.0) {
        return {
            {1, 80,  3000, +1.0, 0.5, 300},  // score (focus above center)
            {2, 100, 1200, -1.0, 1.2, 600}   // through (focus below)
        };
    }
    // > 10mm
    return {
        {1, 70,  2500, +2.0, 0.4, 300},
        {2, 90,  1500, 0.0,  0.8, 500},
        {3, 100, 800,  -2.0, 1.5, 800}
    };
}
```

### G7.3 G-code Structure

```gcode
; === PASS 1 (score) ===
M10 P80                         ; power 80%
G0 X[start] A[start_a]         ; position
G0 Z[pierce_height]
(PIERCE)
G1 X... A... F3000             ; contour pass 1
(LASER_OFF)
G0 Z[safe]

; === PASS 2 (through, same path) ===
M10 P100                        ; power 100%
G0 X[start] A[start_a]         ; return to start
G0 Z[pierce_height]
(PIERCE)
G1 X... A... F1200             ; same contour, lower speed
(LASER_OFF)
G0 Z[safe]
```

---

## G8. Rapid Moves Between Contours

### G8.1 Sequence

```
[End contour N]
  1. Laser OFF
  2. Retract Z → Z_safe           G0 Z[safe]
  3. Rapid X+A → next pierce      G0 X[next] A[next_a]
  4. Lower Z → pierce height      G0 Z[pierce_h]
  5. Pierce dwell                  G4 P[ms]
  6. Lead-in                       G1 ... F[cut_feed]
  7. Laser ON
  8. Cut contour N+1
```

### G8.2 Safe Height

```cpp
double ComputeSafeHeight(const TubeGeometry& tube, double clearance = 5.0) {
    switch (tube.profile) {
        case ROUND:
            return tube.radius + clearance;
        case RECTANGULAR:
            return std::max(tube.width, tube.height) / 2.0 + clearance;
        case SQUARE:
            return tube.side / 2.0 + clearance;
    }
}
```

### G8.3 Travel Optimization (Nearest Neighbor)

```cpp
struct ContourJob {
    int id;
    Point2D piercePoint;    // start position (X, A in machine coords)
    // ... contour data
};

std::vector<int> OptimizeTravel(std::vector<ContourJob>& jobs) {
    // Nearest-neighbor greedy TSP
    std::vector<int> order;
    std::vector<bool> visited(jobs.size(), false);
    Point2D current = {0, 0};  // home position

    for (int step = 0; step < jobs.size(); ++step) {
        double bestDist = 1e9;
        int bestIdx = -1;

        for (int i = 0; i < jobs.size(); ++i) {
            if (visited[i]) continue;
            double dist = Distance(current, jobs[i].piercePoint);
            if (dist < bestDist) {
                bestDist = dist;
                bestIdx = i;
            }
        }

        order.push_back(bestIdx);
        visited[bestIdx] = true;
        current = jobs[bestIdx].piercePoint;
    }

    return order;
}

// 2-opt improvement (reduce total travel distance)
void TwoOptImprove(std::vector<int>& order,
                    const std::vector<ContourJob>& jobs,
                    int maxIter = 100) {
    for (int iter = 0; iter < maxIter; ++iter) {
        bool improved = false;
        for (int i = 1; i < order.size() - 1; ++i) {
            for (int j = i + 1; j < order.size(); ++j) {
                double oldDist = TravelDistance(order, jobs, i-1, j);
                // Reverse segment [i..j]
                std::reverse(order.begin() + i, order.begin() + j + 1);
                double newDist = TravelDistance(order, jobs, i-1, j);
                if (newDist < oldDist) {
                    improved = true;
                } else {
                    // Revert
                    std::reverse(order.begin() + i, order.begin() + j + 1);
                }
            }
        }
        if (!improved) break;
    }
}
```

### G8.4 Bridge Cutting (Skip Retract)

Khi 2 contours gần nhau trong scrap zone → cắt thẳng qua (không retract):

```cpp
bool CanBridge(const ContourJob& current, const ContourJob& next,
               double maxBridge = 8.0) {
    double dist = Distance(current.endPoint, next.piercePoint);
    if (dist > maxBridge) return false;

    // Verify path is in scrap zone (not through finished part)
    return IsPathInScrapZone(current.endPoint, next.piercePoint);
}

// If bridge possible: no retract, just G1 at reduced speed through scrap
// G1 X[next_pierce] A[next_a] F[bridge_feed]  ; cut through scrap
```

### G8.5 Tube-Specific: No XY Collision Concern

For tube cutting: head ALWAYS retracts above tube surface → no risk of hitting dropped slugs. Simplifies rapid planning significantly compared to flat sheet cutting.

### G8.6 Complete G-code Template

```gcode
O0001 (TUBE LASER CUTTING)
G21 G90 G94                     ; mm, absolute, feed/min
G28                             ; home

; === CONTOUR 1 (hole, CW, G42) ===
G0 Z50.0                        ; safe height
G0 X45.3 A12.5                  ; rapid to pierce (inside slug)
G0 Z2.5                         ; lower to pierce height
M3 S80                          ; laser on, pierce power
G4 P0.4                         ; pierce 400ms
M3 S100                         ; cut power
G42 D1                          ; kerf comp right (hole=CW)
G1 X47.5 A13.0 F2800           ; lead-in
G2 X... A... I... K... F2800   ; contour CW
; ... more moves ...
G40                             ; cancel comp
G1 X47.5 A13.0                  ; lead-out (overcut)
M5                              ; laser off

; === RAPID TO CONTOUR 2 ===
G0 Z50.0
G0 X112.7 A-15.2               ; simultaneous X+A rapid

; === CONTOUR 2 (outer, CCW, G41) ===
G0 Z2.5
M3 S80
G4 P0.5
M3 S100
G41 D1                          ; kerf comp left (outer=CCW)
G1 X114.2 A-14.8 F2800         ; lead-in
G3 X... A... I... K...         ; contour CCW
; ...
G40
G1 X114.2 A-14.8
M5
G0 Z50.0

G28                             ; home
M30                             ; end
```

---

## Summary — Section G Complete

| Item | Key Algorithm/Concept |
|------|----------------------|
| G1 | GCPnts_TangentialDeflection cho curves, manual subdivision cho lines |
| G2 | Adaptive: Δs = √(8Rε), hybrid with min/max step |
| G3 | Standard ε = 0.01mm, floor = 2-5× encoder resolution |
| G4 | Arc fitting (G2/G3): reduces G1 count 60-80% |
| G5 | Outer=CCW+G41, Hole=CW+G42 (shoelace formula) |
| G6 | Score candidates: avoid corners, prefer straight midpoints |
| G7 | Multi-pass: rare for tube (<6mm), score+through pattern |
| G8 | Retract→rapid→approach, NN+2-opt for travel optimization |

---

## References

- OCCT GCPnts_TangentialDeflection — combined chord + angular control
- CNC chord error fundamentals (sagitta formula)
- TSP nearest-neighbor + 2-opt for cut sequencing
- Laser tube cutting G-code conventions (Fanuc-based)
- Bridge cutting optimization (KU Leuven ICP research)
