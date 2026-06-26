# Implementation Plan: Cut Order Optimization

## Context

Spec: `docs/spec-ordering-optimization.md`
Code hiện tại: `src/ordering/OrderingStage.h/.cpp` — có skeleton cơ bản (priority sort + NN)
Cần nâng cấp: thêm axial grouping, thermal penalty, 2-opt, clamp zone, validation

## Approach

Refactor OrderingStage hiện tại — KHÔNG tạo file mới (trừ tests).
Giữ nguyên interface `execute()`, mở rộng internal logic.

---

## Task 1: Mở rộng ProcessParams + OrderingParams

**Files:** `src/core/process_params.h`

**Thay đổi:**
- Thêm `OrderingParams` struct thay thế các field rời rạc hiện tại
- Giữ backward-compatible (các field cũ vẫn hoạt động)

```cpp
struct OrderingParams {
    bool    insideFirst = true;
    bool    endCutLast = true;
    bool    optimizeTravel = true;
    bool    thermalAware = false;
    double  thermalMinDist = 8.0;       // mm
    double  thermalWeight = 50.0;       // β
    double  travelWeight = 1.0;         // α
    double  axialGroupThreshold = 50.0; // mm
    bool    clampZoneDefer = true;
};
```

- Thêm `OrderingParams ordering;` vào `ProcessParams`
- Deprecate các field cũ (`insideFirst`, `optimizeTravel`, `endCutLast`, `thermalMinDist`)

**Test:** Compile check — existing code vẫn build.

---

## Task 2: Distance metric với angular wrap-around

**Files:** `src/ordering/OrderingStage.h`, `src/ordering/OrderingStage.cpp`

**Thêm:**
```cpp
double travelDistance(double axialA, double angularA,
                      double axialB, double angularB,
                      double perimeter) const;
```

**Logic:**
- dx = axialA - axialB
- Convert angular (degrees) → mm trên circumference
- dRaw = |mmA - mmB|
- dy = min(dRaw, perimeter - dRaw)  ← wrap-around
- return sqrt(dx² + dy²)

**Test:** `testAngularWrapAround`
- 350° → 10° với perimeter=157mm → dy = 20/360 * 157 ≈ 8.7mm (KHÔNG phải 340/360 * 157)

---

## Task 3: Thermal penalty function

**Files:** `src/ordering/OrderingStage.cpp`

**Thêm:**
```cpp
double thermalPenalty(double axialA, double angularA,
                      double axialB, double angularB,
                      double minDist, double perimeter) const;

double edgeCost(/* params */) const;
```

**Logic:**
- dist = travelDistance(A, B)
- if dist >= minDist → return 0
- else → return (minDist - dist) / minDist
- edgeCost = α * travel + β * thermal

**Test:** `testThermalPenalty`
- dist = 0 → penalty = 1.0
- dist = minDist/2 → penalty = 0.5
- dist >= minDist → penalty = 0.0

---

## Task 4: Priority classification nâng cao

**Files:** `src/ordering/OrderingStage.cpp`

**Refactor `assignPriority()`:**

```cpp
enum class CutPriority : int {
    EngraveMark = 0,
    InnerFeature = 1,
    SmallHole = 2,       // CircularHole, diameter < 20mm
    MediumFeature = 3,   // OvalHole, RectSlot
    LargeFeature = 4,    // FreeformCutout, CopeCut
    ClampZone = 99,      // trong clamp zone
    EndCut = 100         // parting cuts
};
```

**Logic mới:**
- Engrave/Mark → 0
- isInner() → 1
- CircularHole && bbox width < 20mm → 2
- OvalHole, RectSlot → 3
- FreeformCutout, CopeCut, MiterCut → 4
- axialPosition < chuckGripLength && clampZoneDefer → 99
- isEndCut() → 100

**Cần:** Thêm MachineConfig parameter vào execute()

**Test:** `testPriorityAssignment` — verify mỗi type → đúng priority

---

## Task 5: Axial grouping

**Files:** `src/ordering/OrderingStage.cpp`

**Thêm:**
```cpp
struct AxialBin {
    double startX, endX;
    std::vector<int> featureIds;  // sẽ split theo priority sau
};

std::vector<AxialBin> buildAxialBins(const FeatureList& features,
                                      double threshold);
```

**Algorithm:**
1. Collect tất cả features (trừ end cuts)
2. Sort theo axialPosition
3. Greedy binning: feature tiếp theo cách feature trước < threshold → cùng bin
4. Ngược lại → new bin
5. Order bins: free-end trước (X lớn → X nhỏ, hướng về chuck)

**Test:** `testAxialGrouping`
- 5 features: X = [100, 120, 500, 520, 900] với threshold=50
- → 3 bins: [100,120], [500,520], [900]
- Order: [900], [500,520], [100,120] (xa chuck trước)

---

## Task 6: Nearest Neighbor with thermal scoring

**Files:** `src/ordering/OrderingStage.cpp`

**Refactor `nearestNeighbor()` → `nnWithThermal()`:**

```cpp
std::vector<int> nnWithThermal(const std::vector<int>& ids,
                                const FeatureList& features,
                                const OrderingParams& params,
                                double perimeter);
```

**Logic:**
- Giống NN cũ nhưng thay distance bằng `edgeCost()`
- edgeCost = α * travelDistance + β * thermalPenalty
- Nếu thermalAware = false → β = 0 (giống NN thuần)

**Test:** `testNNWithThermal`
- 3 features: A(0,0), B(5,0), C(100,0) với thermalMinDist=10
- Without thermal: order = A → B → C (nearest)
- With thermal: order = A → C → B (B quá gần A, bị penalty)

---

## Task 7: 2-opt local search

**Files:** `src/ordering/OrderingStage.cpp`

**Thêm:**
```cpp
std::vector<int> twoOptImprove(const std::vector<int>& order,
                                const FeatureList& features,
                                const OrderingParams& params,
                                double perimeter);
```

**Algorithm:**
```
repeat:
  improved = false
  for i = 0 to n-2:
    for j = i+2 to n-1:
      oldCost = edge(i,i+1) + edge(j, j+1 mod n)
      newCost = edge(i,j) + edge(i+1, j+1 mod n)
      if newCost < oldCost - epsilon:
        reverse(order[i+1 .. j])
        improved = true
until !improved
```

**Guard:** Max 100 iterations (tránh infinite loop do floating point)

**Test:** `testTwoOpt`
- Order suboptimal: [A, C, B, D] (cross path)
- Sau 2-opt: [A, B, C, D] (uncrossed, shorter total)

---

## Task 8: Constraint validation

**Files:** `src/ordering/OrderingStage.cpp`

**Thêm:**
```cpp
bool validateAndRepair(std::vector<int>& order,
                       const FeatureList& features,
                       std::vector<std::string>& warnings);
```

**Checks:**
1. Inner-before-outer: tìm child xuất hiện SAU parent → swap
2. End cuts at end: tìm end cut không ở cuối → move to end
3. Log warning nếu phải repair

**Test:** `testValidation`
- Input order vi phạm inner-before-outer → repair + warning
- Input order đúng → no warning, no change

---

## Task 9: Tích hợp pipeline — refactor execute()

**Files:** `src/ordering/OrderingStage.h`, `src/ordering/OrderingStage.cpp`

**Thay đổi signature:**
```cpp
OrderingOutput execute(const ToolpathSet& compensatedPaths,
                       const FeatureList& features,
                       const ProcessParams& params,
                       const MachineConfig& machine);
```

**New execute() flow:**
```
1. Compute perimeter from tube profile (cần thêm TubeProfile param hoặc lấy từ features)
2. assignPriority cho mỗi feature
3. buildAxialBins (nếu grouping enabled)
4. Cho mỗi bin, mỗi priority group:
     nnWithThermal → twoOptImprove
5. Append end cuts
6. validateAndRepair
7. Map order → ToolpathSet (giống hiện tại)
8. insertRapids
```

**Cập nhật PipelineRunner** call site để truyền thêm MachineConfig.

**Test:** Integration test — full pipeline với real features

---

## Task 10: Unit tests

**File mới:** `tests/test_ordering.cpp`

**Test cases:**
```
testPriorityAssignment
testAngularWrapAround
testThermalPenalty
testAxialGrouping
testNNBasic (no thermal)
testNNWithThermal
testTwoOptImprovement
testInnerBeforeOuter
testEndCutLast
testClampZoneDefer
testFullPipeline (integration)
```

**Framework:** Catch2 (giống các tests hiện có)

---

## Thứ tự thực hiện

```
Task 1 (params)      → Foundation, không break gì
Task 2 (distance)    → Pure function, test độc lập
Task 3 (thermal)     → Depends on Task 2
Task 4 (priority)    → Depends on Task 1
Task 5 (axial bins)  → Independent
Task 6 (NN+thermal)  → Depends on Task 2, 3
Task 7 (2-opt)       → Depends on Task 2, 3
Task 8 (validation)  → Independent
Task 9 (integrate)   → Depends on ALL above
Task 10 (tests)      → Viết song song với mỗi task
```

**Dependency graph:**
```
Task 1 ──┐
Task 2 ──┼── Task 3 ──┐
Task 4 ──┤            ├── Task 6 ──┐
Task 5 ──┤            ├── Task 7 ──┼── Task 9 ── Task 10
Task 8 ──┘            │            │
                      └────────────┘
```

## Ước tính

- Lines of code mới: ~300-400 (impl) + ~200 (tests)
- Không tạo file mới (trừ test file)
- Không thay đổi interface public (chỉ thêm overload execute)
- Backward-compatible: code cũ vẫn compile với signature cũ (deprecated)

## Verification

Sau mỗi task:
1. Build: `cmake --build build`
2. Test: `ctest --test-dir build`
3. Run UI: Open STEP → Generate → kiểm tra thứ tự features trong log
