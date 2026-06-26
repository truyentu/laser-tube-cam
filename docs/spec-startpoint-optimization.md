# Spec: Start Point Selection Optimization

## Mục tiêu

Cải thiện StartPointSelector để chọn pierce point thông minh hơn:
1. Hard constraint — reject candidates quá gần corner
2. Thermal-aware scoring — ưu tiên xa vùng vừa cắt (approximate)

## Hiện trạng

`StartPointSelector::selectStartPoint(contour, profile)` — scoring 4 criteria:
- Low curvature (40pts) — ưu tiên đoạn thẳng
- Adjacent segment dài (30pts) — ưu tiên cạnh dài
- Xa seam (15pts)
- Flat face cho rect tube (15pts)
- **Tổng: 100pts**

Chạy trong `ToolpathStage` — TRƯỚC ordering → không biết thứ tự cắt.

## Thay đổi

### 1. Hard Constraint: Min Distance From Corner

Reject candidates nằm quá gần curvature peaks:

```cpp
const double MIN_CORNER_DIST = 2.0;  // mm arc-length dọc contour

// Pre-compute corner positions (curvature > threshold)
std::vector<int> corners;
for (int i = 0; i < n; i++) {
    if (localCurvature(contour, i) > cornerCurvatureThreshold)
        corners.push_back(i);
}

// Reject candidates too close to any corner
for each candidate:
    for each corner:
        if arcDistance(candidate, corner) < MIN_CORNER_DIST:
            candidate.eligible = false
```

**Fallback:** Nếu tất cả candidates bị reject → disable hard constraint, dùng scoring only (contour quá nhỏ hoặc toàn corners).

**cornerCurvatureThreshold:** Dùng cùng formula `localCurvature()` hiện có, threshold = `1.0/MIN_CORNER_DIST` (curvature radius < 2mm = corner).

### 2. Thermal-Aware Criterion (approximate)

Thêm criterion thứ 5, **KHÔNG rebalance** criteria cũ — add budget riêng:

```
Criterion 5: Distance from previous feature end point
Weight: 25pts (additive, tổng mới = 125pts max)

Logic:
  if (hasPreviousEnd):
      dist = euclidean(candidate_uv, previousEnd_uv)
      score5 = min(dist / thermalMinDist, 1.0) * 25
  else:
      score5 = 25  // first feature → full bonus
```

**previousEndPoint từ đâu?** Ordering chạy SAU ToolpathStage → không thể biết previous feature lúc chọn start point lần đầu.

**Giải pháp: Ordering truyền ngược info.**

OrderingStage sau khi sort xong → biết thứ tự cắt. Lưu `previousEndPoint` cho mỗi feature vào `CutFeature` (hoặc side-channel). Khi user nhấn "Generate" lần 2+ → ToolpathStage đọc `previousEndPoint` từ lần ordering trước → thermal criterion có data.

Cách cụ thể:
```cpp
// Trong TubeDocument hoặc FeatureList — lưu sau ordering
struct CutFeature {
    // ... existing ...
    Vec2 prevFeatureEndUV = {0, 0};  // set by ordering stage
    bool hasPrevFeatureEnd = false;
};
```

**Lần Generate đầu tiên:** `hasPrevFeatureEnd = false` → thermal criterion cho full score (không penalty).
**Lần Generate thứ 2+:** Ordering result từ lần trước → ToolpathStage dùng được.

Trường hợp thực tế: user thường nhấn Generate nhiều lần (adjust params). Lần 2 trở đi sẽ có thermal optimization.

### 3. Interface Changes

```cpp
class StartPointSelector {
public:
    // Updated: optional previousEndPoint for thermal scoring
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile,
                         const Vec2* previousEndPoint = nullptr,
                         double thermalMinDist = 8.0);

private:
    double localCurvature(const Contour2D& contour, int idx) const;
    bool isOnFlatFace(double arcPos, const TubeProfile& profile) const;
    double arcDistance(const Contour2D& contour, int a, int b) const;
    
    static constexpr double MIN_CORNER_DIST = 2.0;      // mm
    static constexpr double CORNER_CURV_THRESHOLD = 0.5; // 1/mm (radius < 2mm)
};
```

### 4. Scoring Summary

| # | Criterion | Weight | Logic |
|---|-----------|--------|-------|
| 1 | Low curvature (thẳng) | 40 | `1/(1 + curv*100) * 40` (unchanged) |
| 2 | Adjacent segment dài | 30 | `segLen / 5.0 * 30` (unchanged) |
| 3 | Xa seam | 15 | distance to seam (unchanged) |
| 4 | Flat face (rect) | 15 | bonus on flat face (unchanged) |
| 5 | Xa previous cut (thermal) | 25 | `min(dist/thermalMinDist, 1.0) * 25` (NEW) |
| **Total** | | **125** | |

Hard constraint applied BEFORE scoring — ineligible candidates get score = -∞.

## Edge Cases

- **Open contours** (end cuts): `selectStartPoint` not called — start/end defined by geometry. No change needed.
- **Very small contours** (< 10 points): hard constraint fallback → scoring only.
- **First Generate** (no ordering history): thermal criterion gives full score to all → no effect, purely geometric selection.
- **All candidates near corners** (tiny hole): fallback → best scoring without hard constraint.

## Files cần modify

| File | Thay đổi |
|------|----------|
| `src/toolpath/StartPointSelector.h` | Thêm params, constants, `arcDistance` |
| `src/toolpath/StartPointSelector.cpp` | Hard constraint + thermal criterion |
| `src/core/cut_feature.h` | Thêm `prevFeatureEndUV`, `hasPrevFeatureEnd` |
| `src/ordering/OrderingStage.cpp` | Set `prevFeatureEndUV` sau sorting |
| `src/toolpath/ToolpathStage.cpp` | Pass `previousEndPoint` vào selector |

## Scope exclusion

- ~~2-pass architecture~~ — quá phức tạp (re-run compensation/ordering loop)
- Per-feature user override start point (drag trên UI) — future
- Full contour distance (closest point on prev contour) — future, end point approximation đủ cho MVP
- Joint ordering + start point iterative optimization — future

## Verification

1. Build + run existing tests (no regression)
2. Test với STEP file:
   - Visual: lead-in (xanh lá) KHÔNG ở góc nhọn contour
   - Visual: consecutive features có start points xa nhau (lần Generate thứ 2)
3. Unit test: contour hình vuông → start point ở mid-edge, không ở corner
4. Unit test: thermal bonus → candidate xa prevEnd gets higher score
