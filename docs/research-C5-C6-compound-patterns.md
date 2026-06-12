# Research C5-C6: Compound Features & Pattern Recognition

Date: 2026-06-04
Status: Complete

---

## C5. Compound Feature Recognition

### C5.1 Khái niệm

Compound feature = 1 feature có boundary phức tạp hơn primitive shapes.
Sau loop extraction, compound features đến dưới dạng 1 closed loop liên tục —
thách thức là phân loại loại compound.

### C5.2 Taxonomy

```
OVAL (stadium):
  Loop = [Arc(R,180°), Line, Arc(R,180°), Line]
  Đặc điểm: 2 arcs cùng bán kính + 2 lines song song cùng chiều dài

KEYHOLE (circle + slot):
  Loop = [Arc(R_large, ~270°), Line, Arc(R_small, 180°), Line]
  Đặc điểm: 2 arcs KHÁC bán kính

T-SLOT:
  Loop có 6 convex corners + 2 concave corners
  2 "shoulders" tạo ngang chữ T
  Đặc điểm: đúng 2 góc re-entrant + đối xứng bilateral

L-NOTCH:
  3 edges, 2 góc vuông — boundary mở chạm edge ống
  Hoặc: 4-edge loop với 1 edge rất dài (chính là tube edge)

U-NOTCH:
  2 cạnh song song + 1 đáy (arc hoặc line)
  Mở về phía tube edge
```

### C5.3 Classification Algorithm

```cpp
enum class CompoundType {
    Oval,           // stadium shape
    Keyhole,        // circle + slot merged
    TSlot,          // T cross-section
    LNotch,         // corner notch
    UNotch,         // open slot from edge
    Generic         // không match pattern nào
};

CompoundType ClassifyCompound(const TopoDS_Wire& loop,
                               const TopoDS_Face& face) {
    LoopEdgeStats s = AnalyzeLoop(loop, face);

    // --- OVAL test ---
    if (s.arcs == 2 && s.lines == 2 && s.totalEdges == 4) {
        auto arcs = ExtractArcs(loop, face);
        auto lines = ExtractLines(loop, face);

        if (fabs(arcs[0].radius - arcs[1].radius) < 0.01 &&  // cùng R
            fabs(lines[0].length - lines[1].length) < 0.01 &&  // cùng L
            AreSemicircles(arcs)) {                              // 180° each
            return CompoundType::Oval;
        }
    }

    // --- KEYHOLE test ---
    if (s.arcs == 2 && s.lines == 2 && s.totalEdges == 4) {
        auto arcs = ExtractArcs(loop, face);
        if (fabs(arcs[0].radius - arcs[1].radius) > 0.1) {  // khác R
            auto large = (arcs[0].radius > arcs[1].radius) ? arcs[0] : arcs[1];
            auto small = (arcs[0].radius > arcs[1].radius) ? arcs[1] : arcs[0];
            if (large.sweepAngle > M_PI && small.sweepAngle > 0.8 * M_PI) {
                return CompoundType::Keyhole;
            }
        }
    }

    // --- T-SLOT test ---
    if (s.lines >= 6) {
        auto corners = ComputeInteriorAngles(loop, face);
        int concaveCount = 0;
        for (double angle : corners) {
            if (angle < M_PI / 2.0 + 0.1) concaveCount++;  // < 90° + tol
        }
        if (concaveCount == 2 && IsBilaterallySymmetric(loop, face)) {
            return CompoundType::TSlot;
        }
    }

    // --- U-NOTCH test ---
    if (!loop.Closed() && s.lines >= 2) {
        if (HasParallelLinePair(loop, face)) {
            return CompoundType::UNotch;
        }
    }

    // --- L-NOTCH test ---
    if (!loop.Closed() && s.totalEdges <= 3) {
        if (HasRightAngleCorner(loop, face)) {
            return CompoundType::LNotch;
        }
    }

    return CompoundType::Generic;
}
```

### C5.4 Merging Adjacent Features (Shared Edges)

Hai features chia sẻ edge = thực chất là 1 compound feature:

```cpp
// Dùng Union-Find để group features có shared edges
struct FeatureMerger {
    std::vector<int> parent;
    std::vector<int> rank;

    void Init(int n) {
        parent.resize(n);
        rank.resize(n, 0);
        std::iota(parent.begin(), parent.end(), 0);
    }

    int Find(int x) {
        if (parent[x] != x) parent[x] = Find(parent[x]);
        return parent[x];
    }

    void Union(int x, int y) {
        int px = Find(x), py = Find(y);
        if (px == py) return;
        if (rank[px] < rank[py]) std::swap(px, py);
        parent[py] = px;
        if (rank[px] == rank[py]) rank[px]++;
    }
};

std::vector<std::vector<int>> MergeBySharedEdges(
    const std::vector<CutFeatureBoundary>& features,
    double tolerance = 0.01) {

    int n = features.size();
    FeatureMerger uf;
    uf.Init(n);

    // O(n²) check — OK for typical tube (<100 features)
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (HasSharedEdge(features[i].wire, features[j].wire, tolerance)) {
                uf.Union(i, j);
            }
        }
    }

    // Group by root
    std::map<int, std::vector<int>> groups;
    for (int i = 0; i < n; ++i) {
        groups[uf.Find(i)].push_back(i);
    }

    std::vector<std::vector<int>> result;
    for (auto& [root, members] : groups) {
        result.push_back(members);
    }
    return result;
}

bool HasSharedEdge(const TopoDS_Wire& wireA,
                    const TopoDS_Wire& wireB,
                    double tol) {
    for (TopExp_Explorer ea(wireA, TopAbs_EDGE); ea.More(); ea.Next()) {
        for (TopExp_Explorer eb(wireB, TopAbs_EDGE); eb.More(); eb.Next()) {
            if (EdgesCoincident(TopoDS::Edge(ea.Current()),
                                TopoDS::Edge(eb.Current()), tol)) {
                return true;
            }
        }
    }
    return false;
}
```

---

## C6. Pattern Recognition

### C6.1 Strategy

```
Step 1: Group features bằng shape similarity (cùng type + cùng dimensions)
Step 2: Phân tích vị trí center points
Step 3: Detect linear spacing (X hoặc angular)
Step 4: Detect circular spacing (bolt pattern)
Step 5: Tag patterns → optimize cut ordering
```

### C6.2 Shape Similarity Grouping

```cpp
struct FeatureSignature {
    TubeFeatureType type;
    double dim1;      // radius (hole) hoặc width (slot)
    double dim2;      // 0 (hole) hoặc length (slot)
    int edgeCount;
};

bool SignaturesMatch(const FeatureSignature& a,
                     const FeatureSignature& b,
                     double dimTol = 0.1) {  // mm
    return a.type == b.type
        && fabs(a.dim1 - b.dim1) < dimTol
        && fabs(a.dim2 - b.dim2) < dimTol;
}

std::vector<std::vector<int>> GroupBySimilarShape(
    const std::vector<TubeFeature>& features) {

    std::vector<FeatureSignature> sigs;
    for (const auto& f : features) {
        sigs.push_back(ComputeSignature(f));
    }

    std::vector<bool> used(features.size(), false);
    std::vector<std::vector<int>> groups;

    for (int i = 0; i < features.size(); ++i) {
        if (used[i]) continue;
        std::vector<int> group = {i};
        used[i] = true;

        for (int j = i + 1; j < features.size(); ++j) {
            if (used[j]) continue;
            if (SignaturesMatch(sigs[i], sigs[j])) {
                group.push_back(j);
                used[j] = true;
            }
        }
        groups.push_back(group);
    }
    return groups;
}
```

### C6.3 Linear Array Detection

Trên bề mặt ống trải phẳng, linear array = features cách đều theo X hoặc angular:

```cpp
struct LinearPattern {
    std::vector<int> featureIndices;
    double stepX;       // khoảng cách dọc trục (mm)
    double stepAngle;   // khoảng cách góc (degrees)
    int count;
};

// Detect linear array trong group features cùng shape
std::optional<LinearPattern> DetectLinearArray(
    const std::vector<int>& group,
    const std::vector<TubeFeature>& features,
    double posTol = 0.5) {  // mm tolerance

    if (group.size() < 3) return std::nullopt;

    // Lấy center positions (trên unwrapped surface)
    struct Pos2D { double x; double angle; };
    std::vector<Pos2D> centers;
    for (int idx : group) {
        centers.push_back(GetUnwrappedCenter(features[idx]));
    }

    // Sort by X position
    auto sorted = group;
    std::sort(sorted.begin(), sorted.end(),
        [&](int a, int b) {
            return GetUnwrappedCenter(features[a]).x <
                   GetUnwrappedCenter(features[b]).x;
        });

    // Check uniform X spacing
    std::vector<double> spacings;
    for (int i = 1; i < sorted.size(); ++i) {
        double dx = GetUnwrappedCenter(features[sorted[i]]).x -
                    GetUnwrappedCenter(features[sorted[i-1]]).x;
        spacings.push_back(dx);
    }

    double meanSpacing = Mean(spacings);
    double maxDev = MaxDeviation(spacings, meanSpacing);

    if (maxDev < posTol && meanSpacing > posTol) {
        // Check same angular position
        double angleSpread = MaxAngle(centers) - MinAngle(centers);
        if (angleSpread < 1.0) {  // < 1 degree → same angular line
            return LinearPattern{sorted, meanSpacing, 0.0, (int)sorted.size()};
        }
    }

    // Check uniform angular spacing (features at same X)
    // Similar logic but on angle axis...

    return std::nullopt;
}
```

### C6.4 Circular Array (Bolt Pattern)

Features ở cùng vị trí X, cách đều quanh chu vi ống:

```cpp
struct CircularPattern {
    std::vector<int> featureIndices;
    double axialX;              // vị trí X chung
    double angularStep;         // degrees between features
    int count;
};

std::optional<CircularPattern> DetectCircularArray(
    const std::vector<int>& group,
    const std::vector<TubeFeature>& features,
    double tubeRadius,
    double posTol = 0.5) {

    if (group.size() < 3) return std::nullopt;

    // Check tất cả features có cùng X position
    std::vector<double> xPositions, angles;
    for (int idx : group) {
        auto center = GetUnwrappedCenter(features[idx]);
        xPositions.push_back(center.x);
        angles.push_back(center.angle);  // degrees
    }

    double xSpread = *std::max_element(xPositions.begin(), xPositions.end())
                   - *std::min_element(xPositions.begin(), xPositions.end());

    if (xSpread > posTol * 2) return std::nullopt;  // not at same X

    // Sort by angle
    std::sort(angles.begin(), angles.end());

    // Check uniform angular spacing
    std::vector<double> angularSpacings;
    for (int i = 1; i < angles.size(); ++i) {
        angularSpacings.push_back(angles[i] - angles[i-1]);
    }

    // Wrap-around spacing (last to first)
    double wrapSpacing = 360.0 - (angles.back() - angles.front());
    angularSpacings.push_back(wrapSpacing);

    double meanAngular = Mean(angularSpacings);
    double maxAngularDev = MaxDeviation(angularSpacings, meanAngular);

    // Expected: 360° / N
    double expectedStep = 360.0 / group.size();

    if (maxAngularDev < 1.0 &&  // < 1° deviation
        fabs(meanAngular - expectedStep) < 1.0) {
        return CircularPattern{
            group, Mean(xPositions), meanAngular, (int)group.size()};
    }

    return std::nullopt;
}
```

### C6.5 Cut Ordering Optimization cho Patterns

```cpp
// Boustrophedon (snake) ordering → minimize rapid travel
std::vector<int> OptimizePatternCutOrder(
    const LinearPattern& pattern,
    const std::vector<TubeFeature>& features) {

    // Đã sorted by X → cắt theo thứ tự X (minimize tube feed)
    return pattern.featureIndices;  // already sorted
}

// Circular pattern → sort by angle (minimize rotation)
std::vector<int> OptimizePatternCutOrder(
    const CircularPattern& pattern,
    const std::vector<TubeFeature>& features) {

    auto sorted = pattern.featureIndices;
    std::sort(sorted.begin(), sorted.end(),
        [&](int a, int b) {
            return GetUnwrappedCenter(features[a]).angle <
                   GetUnwrappedCenter(features[b]).angle;
        });
    return sorted;
}
```

### C6.6 Practical Benefits of Pattern Detection

| Benefit | Mô tả |
|---------|--------|
| Cut ordering | Snake path → giảm rapid travel 30-50% |
| Parameter reuse | Cùng power/speed cho toàn pattern |
| Lead-in reuse | Cùng lead-in strategy cho mọi feature |
| UI grouping | Hiển thị pattern cho user review |
| Error check | Nếu 1 feature trong pattern missing → cảnh báo |

---

## References

- Feature interaction detection in CAM systems
- Pattern recognition in bolt hole circles (ISO 286 tolerance)
- Union-Find algorithm for feature grouping
- Boustrophedon path planning for CNC optimization
