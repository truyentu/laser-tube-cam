# Research J: Cut Ordering cho Laser Tube Cutting

Date: 2026-06-05
Status: Complete

---

## Tổng quan

Cut ordering = thứ tự cắt các features trên ống. Ảnh hưởng trực tiếp đến:
- Chất lượng cắt (thermal management)
- An toàn (slug drop, head crash)
- Thời gian gia công (rapid travel)
- Độ chính xác (part shift sau end-cut)

```
Constraint Priority (cao → thấp):

1. End-cut-last (J5)          — HARD, không override
2. Inside-first (J1)          — HARD, không override
3. User priority (J7)         — override soft constraints
4. Zone grouping (J6)         — soft
5. Thermal exclusion (J3)     — soft (override with warning)
6. Gravity ordering (J4)      — soft
7. Nearest-neighbor (J2)      — soft, tiebreaker
```

---

## J1. Inside-First Rule

### J1.1 Physics

Cắt outer contour trước → part tách khỏi stock → holes mất reference position.

**Rule:** Deepest nesting level cắt trước, work outward.
**Cho tube:** Holes/slots TRƯỚC end-cuts.

### J1.2 Dependency Model (DAG)

```cpp
// Edge A → B: "A must be cut before B"
// Holes depend on end-cut (hole must finish before end-cut)

struct FeatureDependency {
    int featureId;
    std::vector<int> mustCutBefore;  // predecessors
};

void BuildDependencyGraph(
    const std::vector<TubeFeature>& features,
    std::vector<FeatureDependency>& deps) {

    for (auto& f : features) {
        FeatureDependency dep;
        dep.featureId = f.id;

        // All interior features must be cut before their workpiece's end-cut
        if (f.type != FeatureType::END_CUT) {
            for (auto& other : features) {
                if (other.type == FeatureType::END_CUT &&
                    other.workpieceId == f.workpieceId) {
                    dep.mustCutBefore.push_back(other.id);
                }
            }
        }

        // Nested: inner contours before outer
        for (auto& other : features) {
            if (other.parentId == f.id) {
                // f is parent of other → other must cut before f
                dep.mustCutBefore.push_back(f.id);
            }
        }

        deps.push_back(dep);
    }
}
```

### J1.3 Exception: Micro-Joints / Tabs

Tabs intentionally giữ part dính stock → cắt tab cuối cùng (sau tất cả features khác trên piece).

---

## J2. Nearest-Neighbor Ordering

### J2.1 Distance Metric cho Tube

```cpp
// Kết hợp X (axial) + A (rotational) thành 1 distance
double TubeDistance(double x1, double a1_deg,
                    double x2, double a2_deg,
                    double tubeRadius) {
    double dx = x2 - x1;

    // Shortest angular path (handle 0°/360° wrap)
    double da = a2_deg - a1_deg;
    da = fmod(da + 180.0, 360.0) - 180.0;  // [-180, +180]
    double dArc = tubeRadius * da * M_PI / 180.0;  // mm arc length

    return sqrt(dx * dx + dArc * dArc);
}
```

### J2.2 Greedy Nearest-Neighbor (O(n²))

```cpp
std::vector<int> NearestNeighborOrder(
    const std::vector<TubeFeature>& features,
    double tubeRadius) {

    std::vector<int> order;
    std::vector<bool> visited(features.size(), false);
    double curX = 0, curA = 0;  // start at home

    for (int step = 0; step < features.size(); ++step) {
        double bestDist = 1e9;
        int bestIdx = -1;

        for (int i = 0; i < features.size(); ++i) {
            if (visited[i]) continue;
            double d = TubeDistance(curX, curA,
                features[i].pierceX, features[i].pierceA, tubeRadius);
            if (d < bestDist) {
                bestDist = d;
                bestIdx = i;
            }
        }

        order.push_back(bestIdx);
        visited[bestIdx] = true;
        curX = features[bestIdx].exitX;
        curA = features[bestIdx].exitA;
    }
    return order;
}
```

### J2.3 2-opt Improvement

```cpp
void TwoOptImprove(std::vector<int>& order,
                    const std::vector<TubeFeature>& features,
                    double tubeRadius, int maxIter = 100) {
    for (int iter = 0; iter < maxIter; ++iter) {
        bool improved = false;
        for (int i = 1; i < order.size() - 1; ++i) {
            for (int j = i + 1; j < order.size(); ++j) {
                double dOld = TravelCost(order, features, i-1, j, tubeRadius);
                std::reverse(order.begin() + i, order.begin() + j + 1);
                double dNew = TravelCost(order, features, i-1, j, tubeRadius);
                if (dNew < dOld) {
                    improved = true;
                } else {
                    std::reverse(order.begin() + i, order.begin() + j + 1);
                }
            }
        }
        if (!improved) break;
    }
}
```

### J2.4 Simple Alternative: Sort by X

```cpp
// Đơn giản nhất, hiệu quả ~85% so với optimal
std::vector<int> SortByXPosition(const std::vector<TubeFeature>& features) {
    std::vector<int> order(features.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
        [&](int a, int b) { return features[a].pierceX < features[b].pierceX; });
    return order;
}
```

---

## J3. Thermal Management

### J3.1 Problem

2 features gần nhau cắt liên tiếp → tích nhiệt → burn-through / warping.

### J3.2 Thermal Exclusion Distance

| Material thickness | d_thermal |
|-------------------|-----------|
| < 1.5mm steel | 20–30mm |
| 1.5–3mm steel | 10–20mm |
| 3–6mm steel | 5–10mm |
| > 6mm steel | 3–5mm |
| Aluminum | 1.5× steel values |
| Stainless | 1.2× steel values |

### J3.3 Algorithm: Thermal-Aware Nearest Neighbor

```cpp
std::vector<int> ThermalAwareOrder(
    const std::vector<TubeFeature>& features,
    double tubeRadius,
    double dThermal,
    int cooldownCount = 3) {

    std::vector<int> order;
    std::vector<bool> visited(features.size(), false);
    std::map<int, int> cooldown;  // featureIdx → remaining cooldown
    double curX = 0, curA = 0;

    while (order.size() < features.size()) {
        // Decrement cooldowns
        for (auto it = cooldown.begin(); it != cooldown.end(); ) {
            if (--it->second <= 0) it = cooldown.erase(it);
            else ++it;
        }

        // Find eligible candidates (not visited, not in cooldown)
        std::vector<int> candidates;
        for (int i = 0; i < features.size(); ++i) {
            if (!visited[i] && cooldown.find(i) == cooldown.end()) {
                candidates.push_back(i);
            }
        }

        // Fallback: if all remaining in cooldown, ignore cooldown
        if (candidates.empty()) {
            for (int i = 0; i < features.size(); ++i) {
                if (!visited[i]) candidates.push_back(i);
            }
        }

        // Pick nearest among candidates
        int best = *std::min_element(candidates.begin(), candidates.end(),
            [&](int a, int b) {
                return TubeDistance(curX, curA,
                    features[a].pierceX, features[a].pierceA, tubeRadius)
                     < TubeDistance(curX, curA,
                    features[b].pierceX, features[b].pierceA, tubeRadius);
            });

        order.push_back(best);
        visited[best] = true;
        curX = features[best].exitX;
        curA = features[best].exitA;

        // Add nearby features to cooldown
        for (int i = 0; i < features.size(); ++i) {
            if (!visited[i]) {
                double d = TubeDistance(
                    features[best].exitX, features[best].exitA,
                    features[i].pierceX, features[i].pierceA, tubeRadius);
                if (d < dThermal) {
                    cooldown[i] = cooldownCount;
                }
            }
        }
    }
    return order;
}
```

---

## J4. Gravity / Slug Drop

### J4.1 Physics

Ống nằm ngang → slugs rơi xuống bởi trọng lực:
- Bottom (A ≈ 180° thường): slug rơi ngay → an toàn
- Top (A ≈ 0°): slug nằm trên ống → nguy hiểm
- Side: slug trượt → có thể kẹt

### J4.2 Gravity Score

```cpp
// Score = angular distance from bottom (lower = better = cut first)
double GravityPriority(double featureAngleDeg, double bottomAngleDeg = 180.0) {
    double delta = fmod(fabs(featureAngleDeg - bottomAngleDeg), 360.0);
    return std::min(delta, 360.0 - delta);  // 0 = bottom, 180 = top
}
```

### J4.3 Application

Soft constraint — sort within each zone/group:
```cpp
// Features gần bottom (score thấp) cắt trước
std::sort(features.begin(), features.end(),
    [](const TubeFeature& a, const TubeFeature& b) {
        return GravityPriority(a.centerAngle) < GravityPriority(b.centerAngle);
    });
```

**Disable nếu:** Machine có vacuum extraction hoặc air blast cho slug.

---

## J5. End-Cut Last

### J5.1 Hard Constraint

End-cut tách workpiece khỏi stock → **TẤT CẢ features trên piece đó phải xong trước**.

### J5.2 Multiple Workpieces trên 1 Bar

Xử lý từ **xa chuck → gần chuck**:

```cpp
std::vector<int> OrderMultipleWorkpieces(
    std::vector<Workpiece>& workpieces) {

    // Sort: farthest from chuck first
    std::sort(workpieces.begin(), workpieces.end(),
        [](const Workpiece& a, const Workpiece& b) {
            return a.xCenter > b.xCenter;
        });

    std::vector<int> schedule;

    for (auto& wp : workpieces) {
        // 1. All interior features (inside-first ordered)
        auto interior = GetInteriorFeatures(wp);
        auto ordered = InsideFirstOrder(interior);
        for (auto& f : ordered) schedule.push_back(f.id);

        // 2. Far end-cut (separates from piece behind)
        if (wp.endCutFar.valid)
            schedule.push_back(wp.endCutFar.id);
    }

    // 3. Near end-cut of last piece = FINAL severing cut
    auto& lastPiece = workpieces.back();
    if (lastPiece.endCutNear.valid)
        schedule.push_back(lastPiece.endCutNear.id);

    return schedule;
}
```

### J5.3 Near-End Features

Features within 2× wall thickness of end-cut → cắt ngay trước end-cut:

```cpp
void ScheduleNearEndFeatures(std::vector<int>& schedule,
                              const Workpiece& wp,
                              double wallThickness) {
    double threshold = 2.0 * wallThickness;

    std::vector<int> nearEnd, normal;
    for (auto& f : wp.interiorFeatures) {
        if (fabs(f.x - wp.endCutNear.x) < threshold) {
            nearEnd.push_back(f.id);
        } else {
            normal.push_back(f.id);
        }
    }

    // Normal features first, then near-end, then end-cut
    schedule.insert(schedule.end(), normal.begin(), normal.end());
    schedule.insert(schedule.end(), nearEnd.begin(), nearEnd.end());
}
```

---

## J6. Zone-Based Grouping

### J6.1 Rationale

X-axis (tube feed) chậm hơn A-axis (rotation) → nhóm features theo X zone → giảm travel.

### J6.2 Boustrophedon (Snake) Order

```cpp
std::vector<int> ZoneBasedOrder(
    const std::vector<TubeFeature>& features,
    double zoneWidth = 100.0) {

    if (features.empty()) return {};

    double xMin = MinX(features);
    int numZones = std::max(1, (int)ceil((MaxX(features) - xMin) / zoneWidth));

    // Assign features to zones
    std::vector<std::vector<int>> zones(numZones);
    for (int i = 0; i < features.size(); ++i) {
        int z = std::min((int)((features[i].pierceX - xMin) / zoneWidth), numZones - 1);
        zones[z].push_back(i);
    }

    // Snake through zones, alternate direction
    std::vector<int> order;
    for (int z = 0; z < numZones; ++z) {
        if (zones[z].empty()) continue;

        auto& zone = zones[z];
        // Secondary sort: by angle within zone
        std::sort(zone.begin(), zone.end(),
            [&](int a, int b) {
                return features[a].centerAngle < features[b].centerAngle;
            });

        // Reverse every other zone (boustrophedon)
        if (z % 2 == 1) {
            std::reverse(zone.begin(), zone.end());
        }

        order.insert(order.end(), zone.begin(), zone.end());
    }
    return order;
}
```

### J6.3 Zone Width Guidelines

| Feature density | Zone width |
|----------------|-----------|
| Dense (> 5 per 50mm) | 50mm |
| Moderate | 100mm |
| Sparse (< 2 per 100mm) | 200mm |

---

## J7. User Priority Override

### J7.1 Priority Field

```cpp
struct TubeFeature {
    // ... existing fields ...
    int priority = 0;  // 0=normal, >0=cut earlier, <0=cut later
};

// Use cases:
// priority = 10: reference/alignment holes (first)
// priority = 5:  quality-critical features
// priority = 0:  normal
// priority = -1: fragile bridges (last before end-cut)
```

### J7.2 Constraint Resolution

```
Priority > 0 AND inside-first conflict:
  → REJECT: cannot cut outer before inner
  → WARN user

Priority > 0 AND thermal conflict:
  → ALLOW with warning

Priority < 0:
  → Schedule after all normal features, before end-cuts
  → Still subject to inside-first
```

---

## Full Scheduler

```cpp
std::vector<int> ScheduleAllFeatures(
    const std::vector<TubeFeature>& features,
    const TubeGeometry& tube,
    const SchedulerParams& params) {

    // 1. Separate end-cuts from interior
    std::vector<int> endCuts, interior;
    for (int i = 0; i < features.size(); ++i) {
        if (features[i].type == FeatureType::END_CUT)
            endCuts.push_back(i);
        else
            interior.push_back(i);
    }

    // 2. Build dependency graph (J1)
    auto deps = BuildDependencyGraph(features);

    // 3. Zone grouping (J6) — initial ordering
    auto zoneOrder = ZoneBasedOrder(features, params.zoneWidth);
    // Filter to interior only
    std::vector<int> interiorZoned;
    for (int idx : zoneOrder) {
        if (std::find(interior.begin(), interior.end(), idx) != interior.end())
            interiorZoned.push_back(idx);
    }

    // 4. Thermal-aware reorder within zones (J3)
    auto thermalOrder = ThermalAwareOrder(features, tube.radius,
                                          params.dThermal, params.cooldownCount);

    // 5. Apply priority override (J7)
    // Pull high-priority features forward (respecting hard constraints)
    std::stable_sort(thermalOrder.begin(), thermalOrder.end(),
        [&](int a, int b) {
            return features[a].priority > features[b].priority;
        });

    // 6. Verify hard constraints (J1, J5) — topological sort
    auto finalInterior = TopologicalSort(thermalOrder, deps);

    // 7. Append end-cuts (J5) — far-to-near order
    std::sort(endCuts.begin(), endCuts.end(),
        [&](int a, int b) { return features[a].pierceX > features[b].pierceX; });

    // 8. Combine
    std::vector<int> result = finalInterior;
    result.insert(result.end(), endCuts.begin(), endCuts.end());

    return result;
}
```

---

## Summary

| Rule | Type | Algorithm | Override? |
|------|------|-----------|----------|
| J1 Inside-first | HARD | DAG + topological sort | No |
| J2 Nearest-neighbor | Soft | Greedy NN + 2-opt | Yes (by priority) |
| J3 Thermal | Soft | Exclusion zone + cooldown | Yes (with warning) |
| J4 Gravity | Soft | Angular distance from bottom | Yes |
| J5 End-cut last | HARD | Workpiece ordering far→near | No |
| J6 Zone grouping | Soft | Boustrophedon by X zones | Yes |
| J7 User priority | Override | Priority field per feature | N/A |

---

## References

- Laser cutting path optimization with heat accumulation (Springer 2019)
- Evolutionary algorithms for cut sequence (MDPI 2023)
- Thermal field ant colony algorithm (IJACSA 2024)
- 2-opt algorithm for TSP
- JETCAM heat avoidance strategies
