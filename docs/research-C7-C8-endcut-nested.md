# Research C7-C8: End-Cut Detection & Feature on Feature

Date: 2026-06-04
Status: Complete

---

## C7. End-Cut Detection (Cắt đầu ống)

### C7.1 Các loại End-Cut

| Loại | Boundary curve trên cylinder | Đặc điểm hình học |
|------|------------------------------|-------------------|
| Straight | Vòng tròn (Z = const) | Vuông góc với trục ống |
| Miter | Ellipse trên cylinder | Mặt phẳng nghiêng cắt ống |
| Cope (saddle) | Intersection curve 2 cylinders | Đường giao hình sin |
| Compound | Kết hợp miter + cope | Partial ellipse + partial saddle |

### C7.2 Nhận biết End-Cut

**Đặc điểm chung:** Loop bao quanh toàn bộ chu vi ống (angular span ≈ 360°).

```cpp
struct EndCutInfo {
    enum Type { STRAIGHT, MITER, COPE, COMPOUND, NONE };
    Type type = NONE;
    double miterAngle = 0;      // degrees (cho miter)
    double branchRadius = 0;    // mm (cho cope)
    double zPosition = 0;       // vị trí trung bình trên trục
};

EndCutInfo DetectEndCut(const TopoDS_Wire& loop,
                         const TopoDS_Face& tubeFace,
                         double tubeRadius) {
    EndCutInfo result;

    // Sample loop points
    auto pts = SampleWirePoints(loop, tubeFace, 64);
    if (pts.empty()) return result;

    // 1. Kiểm tra angular span (có bao hết chu vi không?)
    double minAngle = 1e9, maxAngle = -1e9;
    std::vector<double> angles, zValues;

    for (const auto& pt : pts) {
        double angle = atan2(pt.Y(), pt.X()) * 180.0 / M_PI;
        angles.push_back(angle);
        zValues.push_back(pt.Z());
    }

    double angularSpan = ComputeAngularSpan(angles);
    if (angularSpan < 350.0) return result;  // không đủ 360° → not end cut

    // 2. Phân loại dựa trên Z variation
    double zMin = *std::min_element(zValues.begin(), zValues.end());
    double zMax = *std::max_element(zValues.begin(), zValues.end());
    double zSpread = zMax - zMin;
    result.zPosition = (zMin + zMax) / 2.0;

    // --- STRAIGHT: Z gần như hằng số ---
    if (zSpread < 0.1) {  // < 0.1mm variation
        result.type = EndCutInfo::STRAIGHT;
        return result;
    }

    // --- MITER: Z(θ) = A + B·cos(θ) + C·sin(θ) ---
    // Fit sinusoidal bậc 1
    double fitError = FitSinusoidal(angles, zValues, 1);
    if (fitError < 0.1) {  // RMS error < 0.1mm
        double amplitude = (zMax - zMin) / 2.0;
        result.miterAngle = atan(amplitude / tubeRadius) * 180.0 / M_PI;
        result.type = EndCutInfo::MITER;
        return result;
    }

    // --- COPE: Z(θ) có dạng intersection curve ---
    // Fit: Z(θ) = Z0 ± √(R_branch² - R_tube²·sin²(θ))
    double fitErrorCope = FitCopeProfile(angles, zValues, tubeRadius);
    if (fitErrorCope < 0.2) {
        result.type = EndCutInfo::COPE;
        return result;
    }

    // --- COMPOUND ---
    if (fitError < 0.5 || fitErrorCope < 0.5) {
        result.type = EndCutInfo::COMPOUND;
    }

    return result;
}
```

### C7.3 Sinusoidal Fit (cho Miter detection)

Miter cut = mặt phẳng nghiêng cắt cylinder → Z(θ) dạng sin:

```cpp
// Least squares: Z(θ) = A + B·cos(θ) + C·sin(θ)
// Returns RMS residual
double FitSinusoidal(const std::vector<double>& anglesDeg,
                      const std::vector<double>& zValues,
                      int order) {
    int n = anglesDeg.size();
    // Build matrix [1, cos(θ), sin(θ)] cho mỗi point
    // Solve overdetermined system bằng least squares

    // Simplified: compute mean, cos coefficient, sin coefficient
    double sumZ = 0, sumZcosT = 0, sumZsinT = 0;
    double sumCos2 = 0, sumSin2 = 0;

    for (int i = 0; i < n; ++i) {
        double t = anglesDeg[i] * M_PI / 180.0;
        sumZ += zValues[i];
        sumZcosT += zValues[i] * cos(t);
        sumZsinT += zValues[i] * sin(t);
        sumCos2 += cos(t) * cos(t);
        sumSin2 += sin(t) * sin(t);
    }

    double A = sumZ / n;
    double B = sumZcosT / sumCos2;
    double C = sumZsinT / sumSin2;

    // Compute RMS residual
    double sumResid2 = 0;
    for (int i = 0; i < n; ++i) {
        double t = anglesDeg[i] * M_PI / 180.0;
        double predicted = A + B * cos(t) + C * sin(t);
        double resid = zValues[i] - predicted;
        sumResid2 += resid * resid;
    }

    return sqrt(sumResid2 / n);
}
```

### C7.4 End-Cut-Last Rule (CRITICAL)

**Lý do vật lý:** Khi end cut hoàn thành → phôi tách khỏi ống → mất reference.
Nếu còn features trên phôi chưa cắt → vị trí bị lệch → hỏng.

```cpp
// RULE: End cuts PHẢI cắt SAU TẤT CẢ features khác trên cùng segment

struct CutSequencer {
    std::vector<int> OrderFeatures(
        const std::vector<TubeFeature>& features,
        const std::vector<EndCutInfo>& endCuts) {

        std::vector<int> interior;   // features thường
        std::vector<int> endCutIdx;  // end cuts

        for (int i = 0; i < features.size(); ++i) {
            if (endCuts[i].type != EndCutInfo::NONE) {
                endCutIdx.push_back(i);
            } else {
                interior.push_back(i);
            }
        }

        // Interior features → optimized order (nearest neighbor, etc.)
        auto ordered = OptimizeInteriorOrder(interior, features);

        // End cuts → cuối cùng
        // Nếu có 2 end cuts (near + far): severing cut cuối cùng
        SortEndCutsByPosition(endCutIdx, features);
        ordered.insert(ordered.end(), endCutIdx.begin(), endCutIdx.end());

        return ordered;
    }

    // Severing cut = end cut ở phía lead end (xa chuck nhất)
    void SortEndCutsByPosition(std::vector<int>& endCuts,
                                const std::vector<TubeFeature>& features) {
        // Near-end cuts trước, far-end (severing) cut cuối
        std::sort(endCuts.begin(), endCuts.end(),
            [&](int a, int b) {
                return GetZPosition(features[a]) >
                       GetZPosition(features[b]);
            });
    }
};
```

### C7.5 Miter trên Rectangular Tube

**Lưu ý đặc biệt:** Trên ống vuông, miter boundary KHÔNG phải ellipse
mà là 4 đoạn thẳng nối tại 4 corners ở Z khác nhau:

```
Miter trên ống vuông (unfolded):

Z  ┤    /\      /\
   │   /  \    /  \
   │  /    \  /    \
   │ /      \/      \
   └──────────────────→ v (arc length)
     face1  face2  face3  face4
```

Mỗi face có Z biến đổi tuyến tính → tổng thể trông giống zigzag, KHÔNG sin.

---

## C8. Feature on Feature (Nested Features)

### C8.1 Khái niệm

Feature on feature = features lồng nhau hoặc chia sẻ boundary:
- **Nested:** Lỗ nằm BÊN TRONG slot
- **Shared edge:** 2 features chia sẻ 1 cạnh
- **Corner feature:** Feature nằm trên corner radius của ống vuông

### C8.2 Nesting Detection

```cpp
struct FeatureHierarchy {
    int featureId;
    int parentId;           // -1 nếu top-level
    std::vector<int> children;
    int nestingDepth;       // 0 = outer, 1 = first level nested
};

// Kiểm tra loop A chứa loop B (trên unwrapped 2D surface)
bool LoopContainsLoop(const Contour2D& outer, const Contour2D& inner) {
    // Lấy sample points của inner loop
    auto samples = inner.SamplePoints(16);

    // Tất cả sample points phải nằm trong outer
    return std::all_of(samples.begin(), samples.end(),
        [&](const Point2D& p) {
            return outer.ContainsPoint(p);  // ray-casting
        });
}

// Build hierarchy
std::vector<FeatureHierarchy> BuildHierarchy(
    const std::vector<TubeFeature>& features) {

    int n = features.size();
    std::vector<FeatureHierarchy> hierarchy(n);

    for (int i = 0; i < n; ++i) {
        hierarchy[i].featureId = i;
        hierarchy[i].parentId = -1;
        hierarchy[i].nestingDepth = 0;
    }

    // Sort by area descending (largest = likely parent)
    std::vector<int> sortedByArea(n);
    std::iota(sortedByArea.begin(), sortedByArea.end(), 0);
    std::sort(sortedByArea.begin(), sortedByArea.end(),
        [&](int a, int b) {
            return features[a].area > features[b].area;
        });

    // Find smallest enclosing parent for each feature
    for (int i = 0; i < n; ++i) {
        int fi = sortedByArea[i];
        for (int j = 0; j < i; ++j) {  // j < i → larger area
            int fj = sortedByArea[j];
            if (LoopContainsLoop(features[fj].contour2D,
                                  features[fi].contour2D)) {
                // fj contains fi — update if smaller than current parent
                if (hierarchy[fi].parentId == -1 ||
                    features[fj].area < features[hierarchy[fi].parentId].area) {
                    hierarchy[fi].parentId = fj;
                }
            }
        }
    }

    // Compute depth + children lists
    for (int i = 0; i < n; ++i) {
        if (hierarchy[i].parentId >= 0) {
            hierarchy[hierarchy[i].parentId].children.push_back(i);
        }
        // Depth = count ancestors
        int depth = 0, p = hierarchy[i].parentId;
        while (p >= 0) { depth++; p = hierarchy[p].parentId; }
        hierarchy[i].nestingDepth = depth;
    }

    return hierarchy;
}
```

### C8.3 Ray-Casting (Point in Polygon)

```cpp
bool Contour2D::ContainsPoint(const Point2D& p) const {
    int crossings = 0;
    auto pts = this->ToPolyline(0.01);  // flatten
    int n = pts.size();

    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        double yi = pts[i].y, yj = pts[j].y;
        double xi = pts[i].x, xj = pts[j].x;

        if ((yi <= p.y && yj > p.y) || (yj <= p.y && yi > p.y)) {
            double xIntersect = xi + (p.y - yi) / (yj - yi) * (xj - xi);
            if (p.x < xIntersect) {
                crossings++;
            }
        }
    }
    return (crossings % 2) == 1;
}
```

### C8.4 Features at Rectangular Tube Corners

Feature trên corner = loop vượt qua fold line trong unwrapped view:

```cpp
struct RectTubeGeometry {
    double width, height;
    double cornerRadius;

    // Fold lines trong unwrapped view (tại V positions):
    // V=0..W (bottom), V=W..W+H (right), V=W+H..2W+H (top), etc.
    std::vector<double> GetFoldLinePositions() const {
        double P = GetPerimeter();
        std::vector<double> folds;
        double v = 0;
        // 8 transitions cho rounded rect (4 flat + 4 arc)
        v += width - cornerRadius;  folds.push_back(v);   // bottom→arc
        v += cornerRadius * M_PI/2; folds.push_back(v);   // arc→right
        v += height - 2*cornerRadius; folds.push_back(v); // right→arc
        v += cornerRadius * M_PI/2; folds.push_back(v);   // arc→top
        // ... continue for all 8 transitions
        return folds;
    }
};

bool IsCornerFeature(const TubeFeature& feature,
                      const RectTubeGeometry& tube) {
    auto foldLines = tube.GetFoldLinePositions();
    auto bbox = feature.GetUnwrappedBBox();

    for (double foldV : foldLines) {
        if (bbox.vMin < foldV && bbox.vMax > foldV) {
            return true;  // feature spans across a fold line
        }
    }
    return false;
}
```

### C8.5 Cut Ordering cho Nested Features

**Rules:**

| Situation | Order | Lý do |
|-----------|-------|-------|
| Hole inside slot | Hole TRƯỚC slot | Cắt slot → strip rơi, hole phải xong trước |
| Small inside large | Small TRƯỚC large | Feature nhỏ xong trước, large cut releases material |
| Features share edge | Merge thành 1 compound | Cắt cùng lúc |

```cpp
std::vector<int> OrderNestedFeatures(
    const std::vector<TubeFeature>& features,
    const std::vector<FeatureHierarchy>& hierarchy) {

    std::vector<int> result;

    // Post-order traversal: children trước parent
    std::function<void(int)> Visit = [&](int idx) {
        // Cắt tất cả children trước
        for (int child : hierarchy[idx].children) {
            Visit(child);
        }
        // Rồi cắt parent
        result.push_back(idx);
    };

    // Start from roots (no parent)
    for (int i = 0; i < features.size(); ++i) {
        if (hierarchy[i].parentId == -1) {
            Visit(i);
        }
    }

    return result;
}
```

### C8.6 End-Cut Adjacent Features

Features gần end cut cần cắt TRƯỚC end cut:

```cpp
// Flag features gần end cut position
void FlagEndAdjacentFeatures(
    std::vector<TubeFeature>& features,
    const std::vector<EndCutInfo>& endCuts,
    double wallThickness) {

    for (int i = 0; i < features.size(); ++i) {
        if (endCuts[i].type != EndCutInfo::NONE) continue;

        // Check proximity với bất kỳ end cut nào
        double featureZ = GetZPosition(features[i]);
        for (int j = 0; j < features.size(); ++j) {
            if (endCuts[j].type == EndCutInfo::NONE) continue;
            double endZ = endCuts[j].zPosition;

            if (fabs(featureZ - endZ) < wallThickness * 2.0) {
                features[i].isEndAdjacent = true;
                features[i].associatedEndCut = j;
                break;
            }
        }
    }
}
```

---

## Summary

| Item | Key Concept |
|------|-------------|
| C7 End-cut detection | Angular span ≈ 360° + Z variation analysis |
| C7 End-cut-last | CRITICAL rule: end cuts cuối cùng, severing cut cuối nhất |
| C7 Miter | Z(θ) = sinusoidal fit, angle = atan(amplitude/R) |
| C7 Cope | Z(θ) = intersection curve fit |
| C8 Nesting | Area sort + containment test (ray-casting) |
| C8 Corner features | Loop crosses fold line in unwrapped view |
| C8 Cut order | Post-order: children before parent |

---

## References

- Laser tube cutting end-cut sequencing rules
- Feature interaction detection in CAM
- Point-in-polygon ray-casting algorithm
- Tube cutting thermal management near end cuts
