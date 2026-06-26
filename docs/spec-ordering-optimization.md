# Spec: Cut Order Optimization (OrderingStage)

## 1. Mục tiêu

Xác định thứ tự cắt tối ưu cho tập features trên ống, đảm bảo:
- An toàn cấu trúc (ống không rơi/rung trong quá trình cắt)
- Giảm thiểu thời gian cycle (minimize rapid travel)
- Quản lý nhiệt (không cắt liên tiếp features gần nhau)
- Tương thích với ràng buộc máy (clamping zone, chuck position)

## 2. Bài toán

**Input:**
- `FeatureList` — danh sách features đã detected + unwrapped
- `ToolpathSet` — compensated toolpaths (1 path per feature)
- `ProcessParams` — ordering params (thermal distance, flags)
- `MachineConfig` — chuck grip length, machine type

**Output:**
- `OrderingOutput` — toolpaths đã sắp xếp + rapid moves inserted

**Formulation:** Constrained TSP variant — tìm permutation tối ưu hàm mục tiêu dưới ràng buộc cứng.

## 3. Ràng buộc cứng (Hard Constraints)

Ràng buộc cứng KHÔNG ĐƯỢC vi phạm. Nếu vi phạm → output sai, có thể hỏng phôi.

### 3.1 Inner-before-outer (Containment)

```
Rule: Nếu feature B nằm trong feature A (B.parentId == A.id),
      thì B PHẢI cắt TRƯỚC A.
      
Lý do: Cắt outer trước → phôi rớt/dịch → inner cut sai vị trí.

Implement: Build containment tree từ parentId/childIds.
           Topological sort: children trước parent.
```

### 3.2 End cuts cuối cùng (Parting cuts)

```
Rule: Feature có type = StraightEndCut | AngledEndCut | CompoundEndCut
      LUÔN cắt SAU tất cả features khác trong cùng axial zone.

Lý do: End cut = cắt đứt hoàn toàn chu vi ống → mất clamping.
        Phần đã tách rời không thể cắt thêm.

Implement: Tag end cuts → đặt vào priority group cuối.
```

### 3.3 Clamping zone avoidance

```
Rule: Features có axialPosition < chuckGripLength KHÔNG được cắt
      cho đến khi chuck reposition (hoặc cắt cuối cùng).

Lý do: Cắt trong vùng chuck kẹp → va chạm hoặc mất lực kẹp.

Implement: 
  - Xác định clampZone = [0, MachineConfig.chuckGripLength]
  - Features trong clampZone → đưa vào group riêng, cắt sau
  - Hoặc: defer đến khi tất cả features ngoài zone đã xong
```

### 3.4 Structural integrity

```
Rule: Không cắt feature nào khiến ống mất khả năng chịu lực
      TRƯỚC KHI tất cả features trong vùng đó hoàn thành.

Lý do: Ống yếu → rung → các cut tiếp theo bị lệch.

Heuristic: 
  - Feature lớn (bbox area > threshold) cắt sau feature nhỏ
    trong cùng axial window
  - Cope cut / large cutout → cắt sau holes/slots cùng zone
```

## 4. Ràng buộc mềm (Soft Constraints — penalty-weighted)

### 4.1 Thermal spacing (HAZ)

```
Model: Sau khi cắt feature F, vùng nhiệt bán kính r_HAZ tồn tại
       trong thời gian t_cool.

Decay: r(t) = r_HAZ * exp(-t / τ)
  - r_HAZ: bán kính HAZ ban đầu (mm) — phụ thuộc vật liệu/power
  - τ: hằng số thời gian thermal (giây)

Defaults (thin-wall steel tube < 3mm):
  - r_HAZ = 8.0 mm
  - τ = 3.0 s

Config: ProcessParams.thermalMinDist (mm)
  - Nếu = 0 → disable thermal constraint
  - Nếu > 0 → penalty khi 2 cuts liên tiếp gần hơn thermalMinDist

Penalty function:
  penalty(F_i, F_j) = 
    if dist(F_i, F_j) >= thermalMinDist: 0
    else: (thermalMinDist - dist(F_i, F_j)) / thermalMinDist

Scoring:
  score(sequence) = α * totalTravel + β * Σ thermalPenalty(i, i+1)
  
  Defaults: α = 1.0, β = 50.0 (thermal penalty nặng hơn travel)
```

### 4.2 Travel distance minimization

```
Objective: Minimize tổng khoảng cách rapid move giữa các features.

Distance metric trên tube (2D unwrapped):
  d(F_i, F_j) = sqrt((X_i - X_j)² + (A_i - A_j)²)
  
  Trong đó:
  - X = axialPosition (mm)
  - A = angularPosition đã convert sang mm: angle/360 * perimeter
  
  Chú ý: angular wrap-around:
  dA = min(|A_i - A_j|, perimeter - |A_i - A_j|)
```

### 4.3 Minimize chuck repositions

```
Trên máy XA (chuck feed): mỗi lần chuck advance = thời gian chết.

Strategy: Nhóm features theo axial windows.
  windowSize = tubeLength / numWindows
  
Cắt tất cả features trong window hiện tại trước khi advance.
```

## 5. Thuật toán

### 5.1 Pipeline tổng thể

```
OrderingStage::execute():
  1. buildContainmentTree(features)
  2. classifyFeatures(features) → priority groups
  3. applyAxialGrouping(groups, machineConfig) → axial bins
  4. FOR each bin (axial order):
       FOR each priority group within bin:
         IF group.size() > 1:
           order = nearestNeighborWithThermal(group)
           order = twoOptImprove(order)
         result.append(order)
  5. appendEndCuts(result)
  6. validateConstraints(result) → warnings nếu có conflict
  7. insertRapids(result)
```

### 5.2 Priority Classification

```cpp
enum CutPriority {
    ENGRAVE_MARK = 0,      // Engrave/Mark — không cắt đứt
    INNER_FEATURE = 1,     // Feature nằm trong feature khác
    SMALL_HOLE = 2,        // CircularHole diameter < 20mm
    MEDIUM_FEATURE = 3,    // OvalHole, RectSlot
    LARGE_CUTOUT = 4,      // FreeformCutout, CopeCut (lớn)
    END_CUT = 100,         // LUÔN cuối cùng
    CLAMP_ZONE = 99,       // Trong clamping zone → gần cuối
};

Criteria:
  - type == Engrave|Mark → ENGRAVE_MARK
  - isInner() → INNER_FEATURE
  - type == CircularHole && diameter < threshold → SMALL_HOLE
  - type == OvalHole|RectSlot → MEDIUM_FEATURE
  - type == FreeformCutout|CopeCut → LARGE_CUTOUT
  - isEndCut() → END_CUT
  - axialPosition < chuckGripLength → CLAMP_ZONE
```

### 5.3 Axial Grouping

```
Purpose: Minimize chuck advance moves.

Algorithm:
  1. Sort features by axialPosition
  2. Bin into groups where gap between consecutive features < groupThreshold
     groupThreshold = max(50.0, tubeLength / 10) mm
  3. Order bins: từ phía xa chuck → về phía chuck
     (cắt phía free-end trước, tránh ảnh hưởng clamping)
  4. Trong mỗi bin: giữ nguyên priority groups

Alternative (simple):
  - Không bin, chỉ sort features theo axial position trong mỗi priority group
  - Phù hợp khi features phân bố đều
```

### 5.4 Nearest Neighbor with Thermal Penalty

```cpp
// Modified NN: thay vì chọn nearest, chọn theo weighted score
nearestNeighborWithThermal(ids, features, params):
  result = []
  remaining = set(ids)
  current = {0, 0}  // start position
  lastCutTime = 0
  
  WHILE remaining not empty:
    bestId = -1
    bestScore = +INF
    
    FOR id in remaining:
      f = features.findById(id)
      travel = distance(current, f.position)
      thermal = thermalPenalty(current, f.position, params.thermalMinDist)
      score = α * travel + β * thermal
      
      IF score < bestScore:
        bestScore = score
        bestId = id
    
    result.push(bestId)
    current = features[bestId].position
    remaining.erase(bestId)
  
  RETURN result
```

### 5.5 2-opt Local Search

```cpp
// Standard 2-opt improvement
twoOptImprove(order, features, params):
  improved = true
  WHILE improved:
    improved = false
    FOR i in [0, n-2]:
      FOR j in [i+2, n-1]:
        // Try reversing segment [i+1 .. j]
        oldCost = edgeCost(i, i+1) + edgeCost(j, j+1)
        newCost = edgeCost(i, j) + edgeCost(i+1, j+1)
        IF newCost < oldCost:
          reverse(order[i+1 .. j])
          improved = true
  
  RETURN order

edgeCost(a, b):
  travel = distance(features[a], features[b])
  thermal = thermalPenalty(features[a], features[b])
  RETURN α * travel + β * thermal
```

### 5.6 Constraint Validation

```
Sau khi ordering xong, validate:
  1. Inner-before-outer: FOR each feature with parentId:
       assert indexOf(child) < indexOf(parent)
  2. End cuts last: assert all endCuts are at end of sequence
  3. Clamp zone: warn if clamping zone feature not deferred

Nếu validation fail → swap offending features + log warning
```

## 6. Cấu trúc mới

### 6.1 Params mở rộng (ProcessParams)

```cpp
// Thêm vào ProcessParams (src/core/process_params.h)
struct OrderingParams {
    bool    insideFirst = true;         // inner before outer
    bool    endCutLast = true;          // end cuts at end
    bool    optimizeTravel = true;      // NN + 2-opt
    bool    thermalAware = false;       // thermal penalty
    double  thermalMinDist = 8.0;       // mm — min distance giữa 2 cuts liên tiếp
    double  thermalWeight = 50.0;       // β weight cho thermal penalty
    double  travelWeight = 1.0;         // α weight cho travel
    double  axialGroupThreshold = 50.0; // mm — bin size for axial grouping
    bool    clampZoneDefer = true;      // defer features in clamp zone
};
```

### 6.2 OrderingStage interface mở rộng

```cpp
class OrderingStage {
public:
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           const FeatureList& features,
                           const ProcessParams& params,
                           const MachineConfig& machine);

private:
    // Phase 1: Classification
    struct FeatureNode {
        int id;
        CutPriority priority;
        double axialPos;
        double angularPos;
        int parentId;
        std::vector<int> childIds;
    };
    
    std::vector<FeatureNode> buildFeatureGraph(const FeatureList& features,
                                               const MachineConfig& machine);
    
    // Phase 2: Grouping
    struct AxialBin {
        double startX, endX;
        std::map<CutPriority, std::vector<int>> priorityGroups;
    };
    
    std::vector<AxialBin> axialGrouping(const std::vector<FeatureNode>& nodes,
                                         double threshold);
    
    // Phase 3: Intra-group ordering
    std::vector<int> nnWithThermal(const std::vector<int>& ids,
                                    const std::vector<FeatureNode>& nodes,
                                    const OrderingParams& params,
                                    double tubePerimeter);
    
    std::vector<int> twoOpt(const std::vector<int>& order,
                             const std::vector<FeatureNode>& nodes,
                             const OrderingParams& params,
                             double tubePerimeter);
    
    // Phase 4: Validation
    bool validatePrecedence(const std::vector<int>& order,
                            const std::vector<FeatureNode>& nodes,
                            std::vector<std::string>& warnings);
    
    // Utilities
    double travelDistance(const FeatureNode& a, const FeatureNode& b,
                          double perimeter) const;
    double thermalPenalty(const FeatureNode& a, const FeatureNode& b,
                          double minDist) const;
    double edgeCost(const FeatureNode& a, const FeatureNode& b,
                     const OrderingParams& params, double perimeter) const;
    
    void insertRapids(ToolpathSet& set);
};
```

## 7. Distance Metric trên Tube

Khoảng cách giữa 2 features trên ống (unwrapped space):

```cpp
double travelDistance(const FeatureNode& a, const FeatureNode& b,
                      double perimeter) {
    double dx = a.axialPos - b.axialPos;
    
    // Angular wrap-around (shortest path on circumference)
    double mmA = a.angularPos / 360.0 * perimeter;
    double mmB = b.angularPos / 360.0 * perimeter;
    double dRaw = std::abs(mmA - mmB);
    double dy = std::min(dRaw, perimeter - dRaw);
    
    return std::sqrt(dx * dx + dy * dy);
}
```

## 8. Thermal Model

```cpp
double thermalPenalty(const FeatureNode& a, const FeatureNode& b,
                      double minDist, double perimeter) {
    double dist = travelDistance(a, b, perimeter);
    if (dist >= minDist) return 0.0;
    // Linear penalty: 1.0 khi dist=0, 0.0 khi dist=minDist
    return (minDist - dist) / minDist;
}
```

**Mở rộng sau (nếu cần):**
- Time-based decay: tính thời gian cắt feature trước đó (dựa trên path length + feedrate) → HAZ đã giảm bao nhiêu khi bắt đầu cut tiếp theo
- Multi-feature accumulation: track HAZ từ N features gần nhất (không chỉ feature ngay trước)

## 9. Ví dụ thứ tự cắt

```
Input: Ống tròn R=25mm, L=1000mm
Features:
  F1: CircularHole,   X=200, A=0°,   diameter=10mm
  F2: CircularHole,   X=220, A=90°,  diameter=8mm
  F3: RectSlot,       X=500, A=180°, size=30x15mm
  F4: Engrave (text), X=500, A=0°
  F5: CopeCut,        X=800, A=0°,   large
  F6: StraightEndCut, X=950
  F7: CircularHole,   X=510, A=180°, parent=F3 (nested inside slot)

Priority classification:
  F4 → ENGRAVE_MARK (0)
  F7 → INNER_FEATURE (1) — child of F3
  F1 → SMALL_HOLE (2)
  F2 → SMALL_HOLE (2)
  F3 → MEDIUM_FEATURE (3)
  F5 → LARGE_CUTOUT (4)
  F6 → END_CUT (100)

Ordering result:
  1. F4 (engrave — safe, no structural impact)
  2. F7 (inner feature — MUST before F3)
  3. F1 (small hole, nearest to start)
  4. F2 (small hole, X=220 close to F1)
  5. F3 (medium — after child F7 done)
  6. F5 (large cutout — near end, weakening)
  7. F6 (end cut — ALWAYS last)
```

## 10. Micro-tab Strategy (Phase 2 — optional)

Khi feature lớn (cope cut, large cutout) có nguy cơ phần phôi rơi:

```
Strategy:
  1. Detect "drop risk": feature perimeter > threshold (e.g. > 60% circumference)
  2. Insert micro-tabs: 2-4 điểm trên contour, chiều rộng ~0.3mm, depth = wallThickness
  3. Cut feature với gaps tại tab positions
  4. Sau khi TẤT CẢ features khác xong → "destruction pass":
     cắt lại chỉ tại các tab locations để giải phóng

Benefit: Cho phép cắt features lớn ở bất kỳ thứ tự nào mà không rơi phôi.
```

Đây là optimization nâng cao — KHÔNG cần cho MVP. Ghi nhận để implement khi cần.

## 11. Testing Strategy

```
Unit tests:
  - testPriorityAssignment: verify classification đúng cho mỗi feature type
  - testInnerBeforeOuter: child luôn trước parent trong output
  - testEndCutLast: end cuts luôn cuối sequence
  - testNearestNeighbor: output ngắn hơn random order
  - testTwoOpt: output <= NN output (never worse)
  - testThermalPenalty: 2 features gần nhau không liên tiếp (khi enabled)
  - testClampZoneDefer: features trong clamp zone ở cuối (trước end cuts)
  - testAngularWrapAround: distance 350° → 10° = 20° (không phải 340°)

Integration test:
  - Load real STEP → full pipeline → verify ordering constraints
  - Compare cycle time (total rapid distance) vs naive order
```

## 12. Performance

- N features (typical: 5-200 per tube)
- Priority sort: O(n log n)
- NN construction: O(n²) per group
- 2-opt: O(n²) per iteration, typically 3-10 iterations
- Total: O(n² × iterations) — <10ms cho 200 features

Không cần metaheuristics (GA/SA) cho production tubes. NN + 2-opt đủ tốt.

## 13. References

- [Evolutionary Algorithms for LCPP — MDPI 2023](https://www.mdpi.com/2076-3417/13/18/10133)
- [HAZ constraint in path optimization — IJAMT 2019](https://link.springer.com/10.1007/s00170-019-04455-x)
- [Improvement heuristic framework — IJPR 2015](http://www.tandfonline.com/doi/pdf/10.1080/00207543.2014.959268)
- [Ant colony cutting trajectory — ResearchGate 2014](https://www.researchgate.net/publication/259191582)
- [Lantek Flex3D Tubes](https://www.lantek.com/us/blog/flex3d-tubes)
- [LightBurn Optimization Settings](https://docs.lightburnsoftware.com/1.7/Reference/OptimizationSettings/)
