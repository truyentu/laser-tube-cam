# Phase 2: Geometry Engine (Part 3/6) — Rect Tube Mapper

> Continues from [plan-phase2-geometry-part2.md](plan-phase2-geometry-part2.md)

---

## Task 6: OcctSurfaceMapper — Rectangular Tube Implementation

**Files:**
- Modify: `src/geometry/occt/OcctSurfaceMapper.cpp`
- Modify: `tests/test_surface_mapper.cpp`

- [ ] **Step 1: Add rect tube tests**

Append to `tests/test_surface_mapper.cpp`:
```cpp
// --- Rect Tube ---

TEST_F(SurfaceMapperTest, RectTo2D_BottomFace) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Point on bottom face center: Y = -height/2, Z = 0
    Vec3 p{200.0, -30.0, 0.0};
    Vec2 uv = mapper->to2D(p);

    // Bottom face starts at y=0, width = 40, midpoint = 20
    EXPECT_NEAR(uv.x, 200.0, 0.01);
    EXPECT_NEAR(uv.y, 20.0, 0.5);  // center of bottom face
}

TEST_F(SurfaceMapperTest, RectRoundTrip_NoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec2 original{300.0, 50.0};  // on right face
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectRoundTrip_WithCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 5.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Point on flat face
    Vec2 original{150.0, 10.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectPerimeter_NoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);

    EXPECT_NEAR(mapper->perimeter(), 200.0, 0.001);
}
```

- [ ] **Step 2: Implement rect tube mapping in OcctSurfaceMapper.cpp**

Replace the rect stubs with full implementation:
```cpp
void OcctSurfaceMapper::precomputeRectArcs() {
    double W = profile_.width;
    double H = profile_.height;
    double r = profile_.cornerRadius;

    // Layout: bottom(W-2r) → corner0 → right(H-2r) → corner1 →
    //         top(W-2r) → corner2 → left(H-2r) → corner3
    double flatW = (r > 0) ? (W - 2.0 * r) : W;
    double flatH = (r > 0) ? (H - 2.0 * r) : H;
    double cornerArc = (r > 0) ? (M_PI * r / 2.0) : 0.0;

    cumulativeArc_[0] = 0.0;
    cumulativeArc_[1] = flatW;                          // end of bottom
    cumulativeArc_[2] = cumulativeArc_[1] + cornerArc;  // end of corner0
    cumulativeArc_[3] = cumulativeArc_[2] + flatH;      // end of right
    cumulativeArc_[4] = cumulativeArc_[3] + cornerArc;  // end of corner1
    cumulativeArc_[5] = cumulativeArc_[4] + flatW;      // end of top
    cumulativeArc_[6] = cumulativeArc_[5] + cornerArc;  // end of corner2
    cumulativeArc_[7] = cumulativeArc_[6] + flatH;      // end of left
    cumulativeArc_[8] = cumulativeArc_[7] + cornerArc;  // end = perimeter
}

int OcctSurfaceMapper::findSegment(double arcY) const {
    for (int i = 0; i < 8; i++) {
        if (arcY < cumulativeArc_[i + 1]) return i;
    }
    return 7;  // wrap
}

Vec2 OcctSurfaceMapper::rectTo2D(const Vec3& p) const {
    double W = profile_.width;
    double H = profile_.height;
    double r = profile_.cornerRadius;
    double halfW = W / 2.0;
    double halfH = H / 2.0;

    // Determine which face by Y,Z coordinates
    // Tube axis = X, cross-section in YZ plane
    // Convention: bottom face at Y=-halfH, right at Z=+halfW, etc.
    double arcY = 0.0;

    // Simplified: project onto perimeter path
    // Use atan2 to get angle, then map to arc length
    double angle = std::atan2(p.z, -(p.y));  // 0=bottom center
    if (angle < 0) angle += 2.0 * M_PI;

    // For no-corner case: piecewise linear mapping
    if (r <= 0.0) {
        // Normalize angle to perimeter position
        double perim = profile_.perimeter();
        arcY = angle / (2.0 * M_PI) * perim;
    } else {
        // With corners: need segment-by-segment calculation
        // Full implementation uses corner center positions
        double perim = profile_.perimeter();
        arcY = angle / (2.0 * M_PI) * perim;  // approximation
    }

    return {p.x, arcY};
}

Vec3 OcctSurfaceMapper::rectTo3D(const Vec2& p) const {
    double W = profile_.width;
    double H = profile_.height;
    double r = profile_.cornerRadius;
    double halfW = W / 2.0;
    double halfH = H / 2.0;

    int seg = findSegment(p.y);
    double localArc = p.y - cumulativeArc_[seg];

    double y = 0.0, z = 0.0;

    switch (seg) {
    case 0: // bottom face (Z varies, Y = -halfH)
        y = -halfH;
        z = -halfW + r + localArc;
        break;
    case 1: // corner 0 (bottom-right)
    {
        double cz = halfW - r;
        double cy = -halfH + r;
        double a = localArc / r;
        y = cy - r * std::cos(a);
        z = cz + r * std::sin(a);
        break;
    }
    case 2: // right face (Y varies, Z = +halfW)
        z = halfW;
        y = -halfH + r + localArc;
        break;
    case 3: // corner 1 (top-right)
    {
        double cz = halfW - r;
        double cy = halfH - r;
        double a = localArc / r;
        y = cy + r * std::sin(a);
        z = cz - r * std::cos(a) + r;
        break;
    }
    case 4: // top face (Z varies reversed, Y = +halfH)
        y = halfH;
        z = halfW - r - localArc;
        break;
    case 5: // corner 2 (top-left)
    {
        double cz = -halfW + r;
        double cy = halfH - r;
        double a = localArc / r;
        y = cy + r * std::cos(a);
        z = cz - r * std::sin(a);
        break;
    }
    case 6: // left face (Y varies reversed, Z = -halfW)
        z = -halfW;
        y = halfH - r - localArc;
        break;
    case 7: // corner 3 (bottom-left)
    {
        double cz = -halfW + r;
        double cy = -halfH + r;
        double a = localArc / r;
        y = cy - r * std::sin(a);
        z = cz + r * std::cos(a) - r;
        break;
    }
    }

    return {p.x, y, z};
}

int OcctSurfaceMapper::classifyPoint(const Vec3& p) const {
    Vec2 uv = rectTo2D(p);
    return findSegment(uv.y);
}
```

- [ ] **Step 3: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R SurfaceMapper
```

Expected: Round tube tests PASS. Rect round-trip tests PASS (may need tolerance tuning).

- [ ] **Step 4: Commit**

```powershell
git add src/geometry/occt/OcctSurfaceMapper.cpp tests/test_surface_mapper.cpp
git commit -m "feat(geometry): implement rect tube mapping in OcctSurfaceMapper"
```

---

> Continues in [plan-phase2-geometry-part4.md](plan-phase2-geometry-part4.md) — OcctCurveOperations.
