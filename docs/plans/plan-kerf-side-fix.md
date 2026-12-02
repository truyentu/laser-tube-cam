# Kerf Side Fix — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Bù kerf và đặt điểm mồi lead-in về đúng phía vật liệu phế, thay vì luôn offset ra ngoài như hiện tại.

**Architecture:** Hiện có hai đường quyết định "bên nào là phế" chạy song song và lệch nhau. Plan này gộp về một nguồn sự thật: hai hàm thuần trong `core` (`wasteNormal` cho hình học, `resolveCutSide` cho policy), rồi cả kerf offset và lead-in đều gọi chúng. Không sửa winding trong `DirectionAssigner`.

**Tech Stack:** C++20, CMake + Visual Studio 17 2022, GoogleTest, OCCT (không dùng trong plan này — hai helper là hình học 2D thuần).

**Spec:** Không có spec file. Cơ sở của plan là kết quả điều tra dưới đây, đã được user review và chốt quyết định.

---

## Bối cảnh bug (đã xác minh)

Một tiền đề sai được áp ở hai nơi. Comment tại `src/compensation/CompensationStage.cpp:50` và `:148` khẳng định:

> `ToolpathStage ensures CW direction → "left of tangent" = inward (waste side).`

Nhận định này **sai về hình học**. Quy ước của chính codebase: `src/core/types.h:6` định nghĩa `CW` = "signed area > 0 in Y-up 2D unwrapped space", khớp `signedArea()` tại `src/core/contour.cpp:7-17`. Với contour CW theo quy ước đó, `{-t.y, t.x}` trỏ **ra ngoài** contour.

**Hệ quả 1 — kerf (đã đo runtime):** `CompensationStage.cpp:92-93` dùng left-normal, dòng 58 đặt `offsetDist = +kerf/2`, dòng 98 apply. Log thực tế trên ống D51, kerf 0.2mm:

```
[BOUNDARY] fid=1     x=[25.6734 .. 49.7943]
[TOOLPATH] path=10   x=[25.5734 .. 49.8943]
```

Toolpath rộng hơn biên thiết kế đúng 0.1mm mỗi đầu = `kerf/2`. Lỗ cắt ra to hơn thiết kế.

**Hệ quả 2 — lead-in (suy ra cùng hình học, CHƯA đo):** `CompensationStage.cpp:150` và `:165` dùng cùng left-normal, nên `pierceInside = true` (mặc định cho lỗ) đặt điểm mồi ra ngoài lỗ, tức vào phần vật liệu giữ lại. Task 5 có test pin lại hành vi đúng.

**Vấn đề cấu trúc:**

- `CompensationStage.cpp:52-60` đọc `params.kerf.autoDirection` (default `true` tại `src/core/process_params.h:11`) → luôn resolve `OffsetSide::Left`, **không bao giờ** đọc `feature.isInner()` hay `feature.type`. Tên `autoDirection` không đúng thực chất.
- `params.leadInOut.cutSide` (`process_params.h:26`, nhãn "lead-in direction control") **có** được đọc cho lead-in tại dòng 152-163.
- `src/core/types.h:17-20` đã định nghĩa `CutSide{Auto,Inner,Outer}` với ngữ nghĩa **đúng** theo phía phế — chỉ là kerf không dùng tới.

**Lý do bug sống sót:** `tests/test_compensation.cpp` chỉ assert `result.success`, `paths.size()`, `isCompensated` (xem `AppliesKerfOffset` dòng 48-73). Không có test nào so kích thước trước/sau bù.

## Quyết định đã chốt với user

1. **Gộp về một field.** Một `cutSide` duy nhất, cả kerf offset và lead-in đều đọc. Bỏ `params.kerf.autoDirection` và `params.kerf.defaultSide`.
2. **Scope global.** `cutSide` nằm trong `ProcessParams`, không thêm field per-feature vào `CutFeature`.
3. **End cut / cutoff:** coi remnant là phế → `CutSide::Outer`, để part đúng kích thước.

## Global Constraints

Áp cho mọi task:

- Namespace `ltc::`. Không exceptions — dùng `Result<T,E>` hoặc `std::optional`. Không `shared_ptr`.
- Mọi so sánh float **phải** dùng constant từ `src/core/tolerances.h` (`ltc::tol::coincident` = 0.001mm cho so sánh điểm). **Không** hardcode `0.001`, `1e-6`.
- Giới hạn kích thước: header <100 dòng, impl <300 dòng, test <400 dòng.
- TDD bắt buộc: viết test → chạy để thấy FAIL → implement tối thiểu → chạy để thấy PASS → `ctest` → commit.
- Commit format `type(scope): description`, mỗi commit = một behavior.
- **KHÔNG** sửa `src/toolpath/DirectionAssigner.cpp` trong plan này. Nó đang force CW thật (`ToolpathStage.cpp:59-61` gọi `ensureDirection`, `DirectionAssigner.cpp:59-69` reverse bằng `std::reverse`). Đổi winding đồng thời với đổi dấu offset là cách kinh điển để hai lần đảo triệt tiêu nhau — test pass mà kết quả vẫn sai. Xem Pattern 6 trong `~/.claude/rules/known-bug-patterns.md`.
- **KHÔNG** xóa `enum class OffsetSide` (`types.h:11-15`). Nó vẫn được `ICurveOperations::offset()` dùng (`src/geometry/api/ICurveOperations.h:15`, `src/geometry/occt/OcctCurveOperations.cpp:13-19`, `tests/test_curve_operations.cpp:87`).

### Baseline test đã biết trước

`ctest` hiện **đang có 1 suite fail sẵn**, không liên quan plan này:

```
recognition_tests — 2 case FAIL:
  RecognitionTest.EmptyAnalyzerReturnsNoFaces
  SeamAngleTest.OptimalSeamInLargestGap
  Cả hai: "Unknown C++ exception thrown in the test body"
```

Nguyên nhân: thay đổi chưa commit trong `src/geometry/occt/OcctTubeAnalyzer.cpp`. `recognition_tests` chỉ link `recognition` + `geometry_occt` (`tests/CMakeLists.txt:59-63`), không link `core` hay `compensation`. **Đừng nhầm fail này là regression do plan.** Con số cần thấy sau mỗi task: `143/144 pass`.

### Lệnh build và test

```bash
cd e:/DEV_CONTEXT_PROJECTs/general_asking/laser_asking
cmake --build build --config Debug --target core_tests
./build/bin/Debug/core_tests.exe --gtest_filter='WasteNormalTest.*'
ctest --test-dir build -C Debug --output-on-failure
```

---

## File Structure

| File | Trạng thái | Trách nhiệm |
|---|---|---|
| `src/core/cut_side.h` | **Tạo** | Khai báo `wasteNormal()` + `resolveCutSide()`. Ghi rõ quy ước hình học trong comment, kèm ví dụ số chứng minh. |
| `src/core/cut_side.cpp` | **Tạo** | Impl hai hàm thuần. Không phụ thuộc OCCT, không state. |
| `src/core/CMakeLists.txt` | Sửa (dòng 1-7) | Thêm `cut_side.cpp` vào target `core`. |
| `src/core/process_params.h` | Sửa (dòng 9-13, 26, 51-60) | Bỏ `KerfParams::autoDirection`/`defaultSide`; chuyển `cutSide` từ `LeadInOutParams` lên `ProcessParams`. |
| `src/compensation/CompensationStage.h` | Sửa | `addLeadIn()` nhận thêm `CutSide resolvedSide`. |
| `src/compensation/CompensationStage.cpp` | Sửa (dòng 49-116, 132-165) | Kerf offset và lead-in cùng gọi hai helper. Xóa hai comment sai. |
| `src/ui/ParamsPanel.h` | Sửa (dòng 52) | Giữ `cutSide_`, chỉ đổi binding. |
| `src/ui/ParamsPanel.cpp` | Sửa (dòng 75, 234, 289) | Relabel "Lead-in Side" → "Cut Side"; bind vào `params.cutSide`. |
| `tests/test_cut_side.cpp` | **Tạo** | Unit test hai helper, dùng ví dụ số tính tay. |
| `tests/test_compensation.cpp` | Sửa (dòng 24) + thêm test | Bỏ `params.kerf.autoDirection`; thêm test assert **hình học**. |
| `tests/CMakeLists.txt` | Sửa (dòng 8-19) | Thêm `test_cut_side.cpp` vào `core_tests`. |

`cut_side` đặt trong `core` vì là logic domain thuần trên `CutFeature`, cho phép `core_tests` test nó mà không cần link OCCT. Đây là lựa chọn nhỏ — nếu về sau chỉ `compensation` dùng thì chuyển sang `src/compensation/` cũng được, không ảnh hưởng thiết kế.

---

## Task 1: `wasteNormal()` — hình học

Đây là task nền. Nó biến nhận định hình học từ comment (đang sai) thành code có test.

**Files:**
- Create: `src/core/cut_side.h`
- Create: `src/core/cut_side.cpp`
- Modify: `src/core/CMakeLists.txt:1-7`
- Create: `tests/test_cut_side.cpp`
- Modify: `tests/CMakeLists.txt:8-19`

**Interfaces:**
- Consumes: `Vec2` (`src/core/math_types.h` — có `.x`, `.y`, `.normalized()`, `.dot()`, `operator+`, `operator-`, `operator*`), `ContourDirection` và `CutSide` (`src/core/types.h`).
- Produces: `Vec2 ltc::wasteNormal(const Vec2& tangent, ContourDirection dir, CutSide side)` — Task 4 và Task 5 gọi hàm này.

- [ ] **Step 1: Viết test fail trước**

Tạo `tests/test_cut_side.cpp`. Ví dụ số dưới đây tính tay trên hình vuông đơn vị, không lấy từ code:

```cpp
#include <gtest/gtest.h>
#include <core/cut_side.h>
#include <core/contour.h>
#include <core/tolerances.h>

using namespace ltc;

// Hình vuông đi (0,0)→(0,1)→(1,1)→(1,0)→về (0,0).
// signedArea() (core/contour.cpp:7-17) trả +1 → CW theo types.h:6.
// Trên cạnh (0,1)→(1,1): tangent = (1,0). {-t.y, t.x} = (0,+1),
// trỏ RA KHỎI lòng hình vuông (lòng nằm phía y nhỏ hơn).
// Vậy với CW, {-t.y, t.x} là normal HƯỚNG RA NGOÀI.

TEST(WasteNormalTest, CwSquareIsPositiveSignedArea) {
    Contour2D square;
    square.points = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};
    square.isClosed = true;
    EXPECT_GT(square.signedArea(), 0.0);  // xác nhận đây đúng là CW theo quy ước codebase
}

TEST(WasteNormalTest, CwInnerWastePointsIntoContour) {
    // Lỗ: phế nằm TRONG contour → normal phải trỏ vào trong = (0,-1)
    Vec2 n = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(n.x, 0.0, tol::coincident);
    EXPECT_NEAR(n.y, -1.0, tol::coincident);
}

TEST(WasteNormalTest, CwOuterWastePointsOutOfContour) {
    // Cắt biên ngoài: phế nằm NGOÀI contour → normal trỏ ra ngoài = (0,+1)
    Vec2 n = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Outer);
    EXPECT_NEAR(n.x, 0.0, tol::coincident);
    EXPECT_NEAR(n.y, 1.0, tol::coincident);
}

TEST(WasteNormalTest, CcwFlipsBothCases) {
    // Đảo chiều quay thì đảo cả hai — đây là lý do hàm nhận dir làm tham số
    Vec2 inner = wasteNormal(Vec2{1, 0}, ContourDirection::CCW, CutSide::Inner);
    EXPECT_NEAR(inner.y, 1.0, tol::coincident);

    Vec2 outer = wasteNormal(Vec2{1, 0}, ContourDirection::CCW, CutSide::Outer);
    EXPECT_NEAR(outer.y, -1.0, tol::coincident);
}

TEST(WasteNormalTest, UnknownDirectionTreatedAsCw) {
    // ToolpathStage force CW, nên Unknown coi như CW là mặc định an toàn
    Vec2 a = wasteNormal(Vec2{1, 0}, ContourDirection::Unknown, CutSide::Inner);
    Vec2 b = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(a.y, b.y, tol::coincident);
}

TEST(WasteNormalTest, ResultIsUnitLength) {
    Vec2 n = wasteNormal(Vec2{0.6, 0.8}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(std::sqrt(n.x * n.x + n.y * n.y), 1.0, tol::coincident);
}
```

Thêm vào `tests/CMakeLists.txt`, trong block `add_executable(core_tests ...)` (dòng 8-19), sau `test_import_options.cpp`:

```cmake
    test_cut_side.cpp
```

- [ ] **Step 2: Chạy test để thấy fail**

Run: `cmake --build build --config Debug --target core_tests`
Expected: FAIL ở bước compile — `core/cut_side.h`: No such file or directory.

- [ ] **Step 3: Implement tối thiểu**

Tạo `src/core/cut_side.h`:

```cpp
#pragma once

#include "math_types.h"
#include "types.h"

namespace ltc {

// Normal đơn vị trong mặt phẳng unwrap (u,v), trỏ về phía VẬT LIỆU PHẾ.
//
// Quy ước hình học, kiểm chứng bằng tay trên hình vuông đơn vị:
//   Đường đi (0,0)→(0,1)→(1,1)→(1,0)→(0,0) cho signedArea() = +1,
//   tức CW theo types.h:6 ("signed area > 0 in Y-up 2D unwrapped space").
//   Trên cạnh (0,1)→(1,1): tangent = (1,0), nên {-t.y, t.x} = (0,+1) —
//   trỏ RA KHỎI lòng hình vuông.
//   => Với CW, {-t.y, t.x} là normal HƯỚNG RA NGOÀI.
//
// Do đó:
//   CutSide::Inner (phế nằm trong contour, ví dụ lỗ) → ngược {-t.y, t.x}
//   CutSide::Outer (phế nằm ngoài contour)           → thuận {-t.y, t.x}
// và cả hai đảo dấu khi dir == CCW.
//
// dir là THAM SỐ, không phải giả định hardcode: ToolpathStage hiện force CW
// (ToolpathStage.cpp:59-61), nhưng nếu điều đó đổi thì hàm này vẫn đúng.
// ContourDirection::Unknown được xử lý như CW.
//
// tangent phải là vector đơn vị. side không được là CutSide::Auto —
// gọi resolveCutSide() trước.
Vec2 wasteNormal(const Vec2& tangent, ContourDirection dir, CutSide side);

} // namespace ltc
```

Tạo `src/core/cut_side.cpp`:

```cpp
#include "cut_side.h"

namespace ltc {

Vec2 wasteNormal(const Vec2& tangent, ContourDirection dir, CutSide side) {
    const Vec2 leftNormal{-tangent.y, tangent.x};

    // Với CW, leftNormal trỏ ra ngoài; với CCW nó trỏ vào trong.
    const bool leftIsOutward = (dir != ContourDirection::CCW);
    const bool wantOutward   = (side == CutSide::Outer);

    if (wantOutward == leftIsOutward) return leftNormal;
    return Vec2{-leftNormal.x, -leftNormal.y};
}

} // namespace ltc
```

Thêm vào `src/core/CMakeLists.txt`, trong `add_library(core STATIC ...)` (dòng 1-7), sau `cut_feature.cpp`:

```cmake
    cut_side.cpp
```

- [ ] **Step 4: Chạy test để thấy pass**

Run: `cmake --build build --config Debug --target core_tests && ./build/bin/Debug/core_tests.exe --gtest_filter='WasteNormalTest.*'`
Expected: PASS — 6 test.

- [ ] **Step 5: Chạy toàn bộ ctest**

Run: `ctest --test-dir build -C Debug --output-on-failure`
Expected: 143/144 pass. Chỉ `recognition_tests` fail (baseline đã biết ở trên).

- [ ] **Step 6: Commit**

```bash
git add src/core/cut_side.h src/core/cut_side.cpp src/core/CMakeLists.txt tests/test_cut_side.cpp tests/CMakeLists.txt
git commit -m "feat(core): add wasteNormal() with verified CW/CCW convention"
```

---

## Task 2: `resolveCutSide()` — policy

**Files:**
- Modify: `src/core/cut_side.h`
- Modify: `src/core/cut_side.cpp`
- Modify: `tests/test_cut_side.cpp`

**Interfaces:**
- Consumes: `wasteNormal()` từ Task 1 (chỉ cùng file, không gọi trực tiếp). `CutFeature` (`src/core/cut_feature.h` — có `isInner()` trả `parentId >= 0` tại dòng 44, `isEndCut()` tại dòng 45, field `type`).
- Produces: `CutSide ltc::resolveCutSide(const CutFeature& feature, CutSide userSetting)` — Task 4 và Task 5 gọi hàm này. Không bao giờ trả `CutSide::Auto`.

- [ ] **Step 1: Viết test fail trước**

Thêm vào cuối `tests/test_cut_side.cpp`:

```cpp
#include <core/cut_feature.h>

namespace {
CutFeature makeFeature(FeatureType type, int parentId) {
    CutFeature f;
    f.id = 1;
    f.type = type;
    f.parentId = parentId;
    f.isClosed = true;
    f.isThrough = true;
    return f;
}
}  // namespace

TEST(ResolveCutSideTest, UserOverrideWinsOverTopology) {
    // Lỗ, nhưng user chọn Outer → phải tôn trọng user
    auto hole = makeFeature(FeatureType::CircularHole, 7);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Outer), CutSide::Outer);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Inner), CutSide::Inner);
}

TEST(ResolveCutSideTest, HoleDefaultsToInner) {
    // parentId >= 0 → lỗ nằm trong mặt cha → phế là slug bên trong
    auto hole = makeFeature(FeatureType::CircularHole, 7);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Auto), CutSide::Inner);
}

TEST(ResolveCutSideTest, EndCutDefaultsToOuter) {
    // Quyết định đã chốt: remnant là phế
    auto straight = makeFeature(FeatureType::StraightEndCut, -1);
    EXPECT_EQ(resolveCutSide(straight, CutSide::Auto), CutSide::Outer);

    auto angled = makeFeature(FeatureType::AngledEndCut, -1);
    EXPECT_EQ(resolveCutSide(angled, CutSide::Auto), CutSide::Outer);
}

TEST(ResolveCutSideTest, CopeAndMiterDefaultToOuter) {
    auto cope = makeFeature(FeatureType::CopeCut, -1);
    EXPECT_EQ(resolveCutSide(cope, CutSide::Auto), CutSide::Outer);

    auto miter = makeFeature(FeatureType::MiterCut, -1);
    EXPECT_EQ(resolveCutSide(miter, CutSide::Auto), CutSide::Outer);
}

TEST(ResolveCutSideTest, StandaloneCutoutDefaultsToInner) {
    // Cutout không có parent và không phải end cut → vẫn là lỗ trên thành ống
    auto cutout = makeFeature(FeatureType::FreeformCutout, -1);
    EXPECT_EQ(resolveCutSide(cutout, CutSide::Auto), CutSide::Inner);
}

TEST(ResolveCutSideTest, NeverReturnsAuto) {
    const FeatureType types[] = {
        FeatureType::CircularHole, FeatureType::OvalHole, FeatureType::RectSlot,
        FeatureType::Keyhole, FeatureType::FreeformCutout, FeatureType::CopeCut,
        FeatureType::MiterCut, FeatureType::StraightEndCut, FeatureType::AngledEndCut,
        FeatureType::CompoundEndCut, FeatureType::Engrave, FeatureType::Mark};
    for (auto t : types) {
        EXPECT_NE(resolveCutSide(makeFeature(t, -1), CutSide::Auto), CutSide::Auto);
        EXPECT_NE(resolveCutSide(makeFeature(t, 3), CutSide::Auto), CutSide::Auto);
    }
}
```

- [ ] **Step 2: Chạy test để thấy fail**

Run: `cmake --build build --config Debug --target core_tests`
Expected: FAIL ở compile — `resolveCutSide` chưa khai báo.

- [ ] **Step 3: Implement tối thiểu**

Thêm vào `src/core/cut_side.h`, sau khai báo `wasteNormal` (thêm `#include "cut_feature.h"` ở đầu file):

```cpp
// Giải CutSide::Auto thành Inner hoặc Outer cụ thể. Không bao giờ trả Auto.
//
// Thứ tự ưu tiên:
//   1. userSetting != Auto  → tôn trọng lựa chọn của user
//   2. end cut / cope / miter → Outer (phế là remnant; part giữ đúng kích thước)
//   3. còn lại (lỗ, slot, cutout) → Inner (phế là slug bên trong contour)
//
// Engrave/Mark cũng đi qua đây nhưng CompensationStage bỏ qua chúng trước khi
// bù kerf (CompensationStage.cpp:44-47), nên giá trị trả về không được dùng.
CutSide resolveCutSide(const CutFeature& feature, CutSide userSetting);
```

Thêm vào `src/core/cut_side.cpp`:

```cpp
CutSide resolveCutSide(const CutFeature& feature, CutSide userSetting) {
    if (userSetting != CutSide::Auto) return userSetting;

    if (feature.isEndCut()) return CutSide::Outer;
    if (feature.type == FeatureType::CopeCut ||
        feature.type == FeatureType::MiterCut) {
        return CutSide::Outer;
    }

    return CutSide::Inner;
}
```

`isEndCut()` (`cut_feature.h:45-49`) cover đúng ba type: `StraightEndCut`, `AngledEndCut`, `CompoundEndCut`. Cả ba đều về `Outer`, nên không cần liệt kê tay trong `resolveCutSide()`. Đừng sửa `isEndCut()` trong task này.

- [ ] **Step 4: Chạy test để thấy pass**

Run: `cmake --build build --config Debug --target core_tests && ./build/bin/Debug/core_tests.exe --gtest_filter='ResolveCutSideTest.*'`
Expected: PASS — 6 test.

- [ ] **Step 5: Chạy toàn bộ ctest**

Run: `ctest --test-dir build -C Debug --output-on-failure`
Expected: 143/144 pass.

- [ ] **Step 6: Commit**

```bash
git add src/core/cut_side.h src/core/cut_side.cpp tests/test_cut_side.cpp
git commit -m "feat(core): add resolveCutSide() deriving waste side from topology"
```

---

## Task 3: Kerf offset dùng helper + gộp field `cutSide`

Params restructure và kerf wiring phải cùng một task: bỏ `KerfParams::autoDirection` sẽ phá build ở `CompensationStage.cpp:54` ngay lập tức, nên không tách được thành hai commit xanh.

**Files:**
- Modify: `src/core/process_params.h:9-13, 15-27, 51-60`
- Modify: `src/compensation/CompensationStage.cpp:49-116`
- Modify: `src/ui/ParamsPanel.cpp:75, 234, 289`
- Modify: `tests/test_compensation.cpp:24` + thêm test mới

**Interfaces:**
- Consumes: `wasteNormal()` (Task 1), `resolveCutSide()` (Task 2), `Contour2D::signedArea()` (`src/core/contour.cpp:7-17`), `ltc::tol::coincident` và `ltc::tol::gapClose` (`src/core/tolerances.h`).
- Produces: `ProcessParams::cutSide` (field mới, thay `LeadInOutParams::cutSide`) — Task 4 đọc field này.

### Ghi chú về chiều quay thực tế

Fixture `makeCirclePath()` (`tests/test_compensation.cpp:30-45`) sinh điểm theo `a = 2π·i/N` tăng dần, tức **CCW** trong không gian UV, `signedArea() < 0`. Đây là lý do implementation dưới đây **đo** chiều quay từ chính điểm dữ liệu thay vì hardcode `ContourDirection::CW`. Hardcode CW ở đây sẽ làm test pass với ống thật (ToolpathStage force CW) nhưng sai với fixture — và tệ hơn, che mất việc `wasteNormal` có dùng tham số `dir` thật hay không.

### Behavior change cần biết

Bỏ `KerfParams::defaultSide` nghĩa là mất luôn `OffsetSide::None` như cách tắt bù kerf. Cách tắt mới: đặt `params.kerf.width = 0.0`. Chấp nhận được vì `autoDirection` default `true` khiến `defaultSide` (và do đó `None`) **không bao giờ** tới được ở code cũ.

- [ ] **Step 1: Viết test fail trước**

Sửa `tests/test_compensation.cpp`. Thêm include ở đầu file:

```cpp
#include <core/tolerances.h>
#include <core/cut_side.h>
```

Xóa dòng 24 trong `SetUp()` (`params.kerf.autoDirection = true;` — field không còn tồn tại).

Thêm helper vào trong `class CompensationTest`, sau `makeCirclePath()`:

```cpp
    // Bán kính trung bình của path trong không gian UV quanh tâm (cx, cv).
    // Chỉ tính điểm Cut để lead-in/lead-out không làm lệch số đo.
    double meanRadiusUV(const Toolpath& path, double cx, double cv) const {
        double sum = 0.0;
        int n = 0;
        for (const auto& cl : path.points) {
            if (cl.pointType != CLPoint::Cut) continue;
            const double v = cl.a / 360.0 * profile.perimeter();
            sum += std::hypot(cl.x - cx, v - cv);
            n++;
        }
        return n > 0 ? sum / n : 0.0;
    }

    // Lỗ tròn bán kính 10 tại (100,50) trong UV, có parent → isInner() == true.
    CutFeature makeHoleFeature(int id, int parentId, FeatureType type) {
        CutFeature f;
        f.id = id;
        f.type = type;
        f.isThrough = true;
        f.isClosed = true;
        f.parentId = parentId;
        int N = 36;
        for (int i = 0; i < N; i++) {
            double a = 2.0 * M_PI * i / N;
            f.boundary2D.points.push_back({100 + 10 * std::cos(a), 50 + 10 * std::sin(a)});
        }
        f.boundary2D.isClosed = true;
        return f;
    }
```

Thêm ba test mới:

```cpp
TEST_F(CompensationTest, HoleOffsetsInwardByHalfKerf) {
    // Lỗ: phế là slug bên trong contour → toolpath phải NHỎ HƠN biên thiết kế
    // đúng kerf/2. Đây chính là test mà code cũ fail — nó offset RA NGOÀI.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::None;   // tách khỏi lead-in
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);

    EXPECT_NEAR(before, 10.0, tol::gapClose);
    EXPECT_NEAR(after, 10.0 - params.kerf.width / 2.0, tol::gapClose);
    EXPECT_LT(after, before);
}

TEST_F(CompensationTest, EndCutOffsetsOutwardByHalfKerf) {
    // End cut: phế là remnant → offset RA NGOÀI, ngược dấu với lỗ.
    // Fixture vẫn là contour tròn (end cut thật là vòng quanh ống) — ở đây chỉ
    // kiểm tra DẤU của offset, không mô phỏng hình học end cut thật.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, -1, FeatureType::StraightEndCut));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::None;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);

    EXPECT_NEAR(after, 10.0 + params.kerf.width / 2.0, tol::gapClose);
    EXPECT_GT(after, before);
}

TEST_F(CompensationTest, UserOverrideFlipsOffsetDirection) {
    // Cùng một lỗ, user chọn Outer → phải offset ra ngoài thay vì vào trong.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Outer;
    params.leadInOut.leadInType = LeadInOutParams::None;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);
    EXPECT_NEAR(after, 10.0 + params.kerf.width / 2.0, tol::gapClose);
}

TEST_F(CompensationTest, EngraveGeometryUnchanged) {
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::Engrave));

    params.cutSide = CutSide::Auto;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    EXPECT_FALSE(result.compensatedPaths.paths[0].isCompensated);
    EXPECT_NEAR(meanRadiusUV(result.compensatedPaths.paths[0], 100, 50), before,
                tol::coincident);
}
```

- [ ] **Step 2: Chạy test để thấy fail**

Run: `cmake --build build --config Debug --target compensation_tests`
Expected: FAIL ở compile — `params.cutSide` chưa tồn tại (nó vẫn đang là `params.leadInOut.cutSide`), và `core/cut_side.h` chưa được `compensation` include.

- [ ] **Step 3: Sửa `src/core/process_params.h`**

`KerfParams` — bỏ hai field:

```cpp
struct KerfParams {
    double      width = 0.2;            // kerf width (mm). 0 = không bù kerf.
};
```

`LeadInOutParams` — bỏ `cutSide` (dòng 26), giữ nguyên phần còn lại:

```cpp
struct LeadInOutParams {
    enum LeadType { Arc, Line, None };

    LeadType    leadInType = Arc;
    double      leadInRadius = 3.0;     // mm (for Arc)
    double      leadInAngle = 30.0;     // degrees (for Line)
    double      leadInLength = 3.0;     // mm (for Line)

    LeadType    leadOutType = None;
    double      overcut = 1.0;          // mm overlap
};
```

`ProcessParams` — thêm `cutSide` ở cấp trên:

```cpp
struct ProcessParams {
    KerfParams          kerf;
    LeadInOutParams     leadInOut;
    CuttingParams       cutting;
    CuttingParams       engrave;        // separate params for engrave
    OrderingParams      ordering;

    // Bên nào của contour là vật liệu phế. Điều khiển CẢ hướng bù kerf VÀ vị trí
    // mồi lead-in — hai thứ này buộc phải nhất quán, nên chỉ có đúng một field.
    // Auto = suy từ topology, xem resolveCutSide() trong core/cut_side.h.
    CutSide             cutSide = CutSide::Auto;

    // Legacy accessors (backward-compatible)
    bool optimizeTravel() const { return ordering.optimizeTravel; }
};
```

- [ ] **Step 4: Sửa kerf offset trong `src/compensation/CompensationStage.cpp`**

Thêm include ở đầu file:

```cpp
#include <core/cut_side.h>
#include <core/tolerances.h>
```

Thay toàn bộ block dòng 49-116 (từ comment `// Apply kerf offset...` đến hết `}` của `if (feature.isClosed ...)`) bằng:

```cpp
    // Kerf offset. Hướng đến từ MỘT nguồn duy nhất: resolveCutSide() chọn bên
    // phế, wasteNormal() đổi nó thành hướng. Không tự suy lại ở đây.
    //
    // Code cũ giả định "left of tangent = inward cho contour CW" — SAI. Với CW
    // theo quy ước types.h:6 thì {-t.y, t.x} trỏ RA NGOÀI. Xem ví dụ số tính tay
    // trong core/cut_side.h. Sai này làm mọi lỗ cắt ra to hơn thiết kế.
    const CutSide side = resolveCutSide(feature, params.cutSide);

    if (feature.isClosed && result.points.size() >= 3) {
        const double offsetDist = params.kerf.width / 2.0;

        if (offsetDist > tol::coincident) {
            const double perim = profile.perimeter();
            size_t n = result.points.size();

            // Remove closing point if present (last == first) — offset as pure loop
            bool hadClose = false;
            if (n >= 3 &&
                std::abs(result.points.back().x - result.points.front().x) < tol::coincident &&
                std::abs(result.points.back().a - result.points.front().a) < tol::coincident) {
                result.points.pop_back();
                n = result.points.size();
                hadClose = true;
            }
            if (n < 3) { return result; }

            // Work in UV space (x, a_as_arc_length)
            std::vector<Vec2> uvPts;
            uvPts.reserve(n);
            for (const auto& cl : result.points) {
                uvPts.push_back({cl.x, cl.a / 360.0 * perim});
            }

            // ĐO chiều quay từ chính dữ liệu, không giả định. ToolpathStage hiện
            // force CW, nhưng đo thì đúng cả khi điều đó thay đổi.
            Contour2D loop;
            loop.points = uvPts;
            loop.isClosed = true;
            const ContourDirection dir = (loop.signedArea() > 0.0)
                                             ? ContourDirection::CW
                                             : ContourDirection::CCW;

            std::vector<Vec2> offsetPts;
            offsetPts.reserve(n);
            for (size_t i = 0; i < n; i++) {
                size_t prev = (i == 0) ? n - 1 : i - 1;
                size_t next = (i + 1) % n;

                Vec2 d1 = (uvPts[i] - uvPts[prev]).normalized();
                Vec2 d2 = (uvPts[next] - uvPts[i]).normalized();
                Vec2 n1 = wasteNormal(d1, dir, side);
                Vec2 n2 = wasteNormal(d2, dir, side);
                Vec2 avgN = (n1 + n2).normalized();
                double dot = n1.dot(avgN);
                if (std::abs(dot) < 0.1) dot = 1.0;  // góc gãy — bỏ hiệu chỉnh miter

                offsetPts.push_back(uvPts[i] + avgN * (offsetDist / dot));
            }

            // Write back to CLPoints
            for (size_t i = 0; i < n; i++) {
                result.points[i].x = offsetPts[i].x;
                result.points[i].a = offsetPts[i].y / perim * 360.0;
            }

            // Re-add closing point if we removed one
            if (hadClose && !result.points.empty()) {
                CLPoint closePoint = result.points.front();
                closePoint.pointType = CLPoint::Cut;
                result.points.push_back(closePoint);
            }

            result.isCompensated = true;
        }
    }
```

`const CutSide side` phải khai báo **trước** block `if` vì Task 4 sẽ dùng lại nó cho lead-in. Ngưỡng `0.1` ở dòng miter là code cũ, để nguyên — nó không phải bug đang sửa.

`src/compensation/CMakeLists.txt:10` đã có `target_link_libraries(compensation PUBLIC core geometry_api)`, nên `core/cut_side.h` include được ngay — không cần đổi CMake.

- [ ] **Step 5: Sửa `src/ui/ParamsPanel.cpp`**

Dòng 75 — relabel vì field không còn riêng cho lead-in:

```cpp
    layout->addRow("Cut Side:", cutSide_);
```

Dòng 234:

```cpp
    cutSide_->setCurrentIndex(static_cast<int>(doc.params.cutSide));
```

Dòng 289:

```cpp
    params.cutSide = static_cast<CutSide>(cutSide_->currentIndex());
```

Thứ tự item combo ở dòng 74 (`{"Auto", "Inner (keep outside)", "Outer (keep inside)"}`) đã khớp thứ tự enum `CutSide{Auto,Inner,Outer}` nên `static_cast` từ index vẫn đúng — không đổi dòng 74.

- [ ] **Step 6: Chạy test để thấy pass**

Run: `cmake --build build --config Debug --target compensation_tests && ./build/bin/Debug/compensation_tests.exe`
Expected: PASS toàn bộ, gồm 4 test mới. `HoleOffsetsInwardByHalfKerf` và `EndCutOffsetsOutwardByHalfKerf` phải ngược dấu nhau.

- [ ] **Step 7: Build toàn bộ + ctest**

Run: `cmake --build build --config Debug && ctest --test-dir build -C Debug --output-on-failure`
Expected: 143/144 pass. Target `laser-tube-cam-ui` phải build được (nó dùng `ParamsPanel`).

- [ ] **Step 8: Commit**

```bash
git add src/core/process_params.h src/compensation/CompensationStage.cpp src/ui/ParamsPanel.cpp tests/test_compensation.cpp
git commit -m "fix(compensation): offset kerf toward waste side instead of always outward"
```

---

## Task 4: Lead-in mồi vào vùng phế

**Files:**
- Modify: `src/compensation/CompensationStage.h` (signature `addLeadIn`)
- Modify: `src/compensation/CompensationStage.cpp:119-127, 132-168`
- Modify: `tests/test_compensation.cpp` (thêm test)

**Interfaces:**
- Consumes: `wasteNormal()` (Task 1), `resolveCutSide()` (Task 2), `ProcessParams::cutSide` (Task 3), biến local `side` đã có trong `compensatePath()` (Task 3 Step 4).
- Produces: không có API mới cho task sau.

- [ ] **Step 1: Viết test fail trước**

Thêm vào `tests/test_compensation.cpp`:

```cpp
TEST_F(CompensationTest, HolePiercePointLiesInsideHole) {
    // Điểm mồi phải nằm TRONG lỗ (vùng phế). Mồi vào phần giữ lại sẽ làm hỏng
    // cạnh thành phẩm: lỗ mồi rộng hơn kerf, xỉ bám, vùng ảnh hưởng nhiệt rộng.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::Line;
    params.leadInOut.leadInLength = 3.0;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const auto& pts = result.compensatedPaths.paths[0].points;
    ASSERT_FALSE(pts.empty());
    ASSERT_EQ(pts[0].pointType, CLPoint::Pierce);

    // Bán kính lỗ sau bù = 10 - kerf/2 = 9.9. Mồi cách cạnh 3mm vào trong
    // → bán kính điểm mồi ≈ 6.9, phải NHỎ HƠN rõ rệt bán kính contour.
    const double pierceV = pts[0].a / 360.0 * profile.perimeter();
    const double pierceR = std::hypot(pts[0].x - 100.0, pierceV - 50.0);
    const double contourR = 10.0 - params.kerf.width / 2.0;

    EXPECT_LT(pierceR, contourR);
    EXPECT_NEAR(pierceR, contourR - params.leadInOut.leadInLength, tol::gapClose);
}

TEST_F(CompensationTest, EndCutPiercePointLiesOutside) {
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, -1, FeatureType::StraightEndCut));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::Line;
    params.leadInOut.leadInLength = 3.0;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    const auto& pts = result.compensatedPaths.paths[0].points;
    ASSERT_FALSE(pts.empty());
    ASSERT_EQ(pts[0].pointType, CLPoint::Pierce);

    const double pierceV = pts[0].a / 360.0 * profile.perimeter();
    const double pierceR = std::hypot(pts[0].x - 100.0, pierceV - 50.0);
    const double contourR = 10.0 + params.kerf.width / 2.0;

    EXPECT_GT(pierceR, contourR);
}
```

- [ ] **Step 2: Chạy test để thấy fail**

Run: `cmake --build build --config Debug --target compensation_tests && ./build/bin/Debug/compensation_tests.exe --gtest_filter='*PiercePoint*'`
Expected: FAIL — `HolePiercePointLiesInsideHole` báo `pierceR` khoảng 12.9 thay vì 6.9 (mồi đang bị đặt ra ngoài).

- [ ] **Step 3: Đổi signature trong `src/compensation/CompensationStage.h`**

Thêm `CutSide resolvedSide` vào `addLeadIn`:

```cpp
    void addLeadIn(Toolpath& path, const CutFeature& feature,
                   const LeadInOutParams& leadParams,
                   const TubeProfile& profile,
                   ICurveOperations& curveOps,
                   CutSide resolvedSide);
```

- [ ] **Step 4: Sửa call site và thân hàm trong `src/compensation/CompensationStage.cpp`**

Tại dòng 120, truyền `side` (biến đã khai báo ở Task 3):

```cpp
        addLeadIn(result, feature, params.leadInOut, profile, curveOps, side);
```

Trong `addLeadIn`, thay dòng 147-165 (từ comment `// Lead-in = perpendicular line...` đến dòng tính `normal`) bằng:

```cpp
    // Lead-in = đoạn thẳng vuông góc từ điểm mồi tới điểm vào.
    // Điểm mồi PHẢI nằm trong vùng phế — dùng cùng wasteNormal() như kerf offset
    // để hai thứ không bao giờ lệch nhau.
    //
    // Chiều quay đo từ dữ liệu, không giả định (xem ghi chú ở compensatePath).
    Contour2D loop;
    loop.points.reserve(path.points.size());
    for (const auto& cl : path.points) {
        loop.points.push_back({cl.x, cl.a / 360.0 * perim});
    }
    loop.isClosed = true;
    const ContourDirection dir = (loop.signedArea() > 0.0) ? ContourDirection::CW
                                                           : ContourDirection::CCW;

    const Vec2 normal = wasteNormal(tangent, dir, resolvedSide);
```

Xóa hoàn toàn khối `bool pierceInside` (dòng 152-163) và dòng `Vec2 leftNormal` (150) — `resolvedSide` đã mang đủ thông tin, gồm cả override của user, và `resolveCutSide()` đã xử lý các loại end cut/cope mà khối cũ liệt kê tay.

Giữ nguyên phần còn lại của hàm từ `double leadLength = leadParams.leadInLength;` trở đi.

- [ ] **Step 5: Chạy test để thấy pass**

Run: `cmake --build build --config Debug --target compensation_tests && ./build/bin/Debug/compensation_tests.exe`
Expected: PASS toàn bộ, gồm hai test pierce mới. `AddsLeadIn` (test cũ, dòng 75) vẫn phải pass.

- [ ] **Step 6: Build toàn bộ + ctest**

Run: `cmake --build build --config Debug && ctest --test-dir build -C Debug --output-on-failure`
Expected: 143/144 pass.

- [ ] **Step 7: Commit**

```bash
git add src/compensation/CompensationStage.h src/compensation/CompensationStage.cpp tests/test_compensation.cpp
git commit -m "fix(compensation): place lead-in pierce point in waste region"
```

---

## Task 5: Verify end-to-end trên ống thật

Unit test chứng minh dấu đúng trong không gian UV. Task này chứng minh nó đi hết pipeline và ra đúng ở viewport 3D. Dùng lại harness logging **đã có sẵn** trong working tree — không viết mới.

**Files:** không sửa file nào. Đây là task đo và xác nhận.

**Interfaces:**
- Consumes: logging tạm đã có trong `src/ui/TubeViewerWidget.cpp` (`openDbgLog()`, block `[BOUNDARY]` trong `displayFeatureBoundaries()`, block `[TOOLPATH]` trong `displayToolpath()`), ghi ra `debug_output/debug_log.txt`.
- Produces: không có code. Output là xác nhận bằng số, ghi vào commit message của Task 6.

- [ ] **Step 1: Build UI**

Run: `cmake --build build --config Debug --target laser-tube-cam-ui`
Expected: build thành công.

- [ ] **Step 2: Chạy app và import lại đúng file ống cũ**

Run: `./build/bin/Debug/laser-tube-cam-ui.exe`

Import **cùng file STEP ống tròn D51 x L500** đã dùng để đo baseline. Metric bán kính trong log chỉ đúng cho ống tròn — ống vuông/chữ nhật sẽ cho số vô nghĩa vì `sqrt(y²+z²)` không phải hằng số.

Log bị truncate mỗi lần `displayTube()` chạy, nên file luôn là lần import cuối.

- [ ] **Step 3: Đọc log và so với baseline**

Run: đọc `debug_output/debug_log.txt`

Baseline **trước** fix (toolpath rộng hơn — sai):

```
[BOUNDARY] fid=1   x=[25.6734 .. 49.7943]
[TOOLPATH] path=10 x=[25.5734 .. 49.8943]     ← rộng hơn 0.1mm mỗi đầu
```

Kỳ vọng **sau** fix (toolpath hẹp hơn — đúng):

```
[BOUNDARY] fid=1   x=[25.6734 .. 49.7943]
[TOOLPATH] path=10 x=[25.7734 .. 49.6943]     ← hẹp hơn 0.1mm mỗi đầu
```

Điều kiện pass:
- `[BOUNDARY]` **không đổi** so với baseline (kerf fix không được chạm vào recognition)
- `[TOOLPATH]` xMin **tăng** ~0.1mm, xMax **giảm** ~0.1mm
- `rMax-rOuter` vẫn ≈ 0.0000 ở cả hai block (bù kerf là offset trong mặt phẳng unwrap, không được đổi bán kính)

Nếu `[TOOLPATH]` vẫn rộng hơn: dấu chưa đổi — kiểm tra `resolveCutSide()` có trả `Inner` cho feature đó không (feature từ STEP có `parentId >= 0` chưa?). Nếu `parentId == -1` cho lỗ thật thì đó là bug **riêng** ở recognition, không phải ở compensation — ghi lại, đừng sửa `resolveCutSide()` để vá.

- [ ] **Step 4: Kiểm tra mắt trên viewport**

Bật Rendering mode. Đường xanh (toolpath) phải nằm **bên trong** đường trắng (boundary) ở mọi lỗ. Trước fix nó nằm bên ngoài.

---

## Task 6: Dọn logging tạm + commit Rendering mode

Task này để **cuối cùng** là có chủ ý. `kDbgLogPath` hardcode đường dẫn tuyệt đối `e:/DEV_CONTEXT_PROJECTs/...` — không được commit. Nhưng logging nằm chung file `TubeViewerWidget.cpp` với feature Rendering mode, và staging từng phần cần `git add -p` (interactive, không dùng được ở đây). Làm kerf fix trước — nó không chạm `TubeViewerWidget.cpp` — rồi dọn logging, rồi commit Rendering mode sạch trong một commit.

**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp` (xóa toàn bộ phần logging tạm)
- Commit: `src/ui/TubeViewerWidget.cpp`, `src/ui/RibbonToolbar.h`, `src/ui/RibbonToolbar.cpp`, `src/ui/MainWindow.cpp`, `src/ui/dialogs/ImportDialog.cpp`

**Interfaces:** không có API mới.

- [ ] **Step 1: Xóa logging khỏi `src/ui/TubeViewerWidget.cpp`**

Xóa đúng bốn chỗ sau, tất cả đều có comment `TEMP DEBUG`:

1. Anonymous namespace chứa `kDbgLogPath` và `openDbgLog()` (ngay sau `namespace ltc {`), cùng khối comment `// ==== TEMP DEBUG ====` bao quanh.
2. Field `TubeProfile dbgProfile;` trong `class TubeViewerWidget::Impl`.
3. Block gán `impl_->dbgProfile = profile;` + ghi header ở đầu `displayTube()`.
4. Hai block diagnostic: `{ auto dbg = openDbgLog(...); ... }` ở đầu `displayFeatureBoundaries()` và ở giữa `displayToolpath()` (block `[TOOLPATH]`, nằm trước comment `// Helper: color for point type`).

Xóa include `<fstream>` và `<iomanip>` — chỉ logging dùng chúng. **Giữ** `<cmath>` (code cũ dùng). Với `<algorithm>`: nó được thêm cho `std::min`/`std::max` trong logging — grep `std::min`/`std::max` trong file, nếu không còn chỗ nào dùng thì xóa luôn.

**Giữ nguyên** `impl_->applyTubeVisibility()` và `Impl::showTube` — đó là feature Rendering mode, không phải logging.

- [ ] **Step 2: Build để xác nhận không sót tham chiếu**

Run: `cmake --build build --config Debug --target laser-tube-cam-ui`
Expected: build thành công, không lỗi "undeclared identifier `openDbgLog`" hay "`dbgProfile`".

- [ ] **Step 3: Chạy app kiểm tra Rendering mode vẫn hoạt động**

Run: `./build/bin/Debug/laser-tube-cam-ui.exe`

Ba case:
- Mới mở → chỉ thấy cut paths, không có ống (default OFF)
- View → Rendering mode, hoặc ribbon Display ▾ → ống shaded hiện ra; check state hai chỗ đồng bộ
- Đang OFF mà import file mới → ống vẫn ẩn

Xác nhận `debug_output/debug_log.txt` **không** được tạo mới sau khi import (logging đã xóa hết).

- [ ] **Step 4: ctest lần cuối**

Run: `ctest --test-dir build -C Debug --output-on-failure`
Expected: 143/144 pass.

- [ ] **Step 5: Commit**

```bash
git add src/ui/TubeViewerWidget.cpp src/ui/RibbonToolbar.h src/ui/RibbonToolbar.cpp src/ui/MainWindow.cpp src/ui/dialogs/ImportDialog.cpp
git commit -m "feat(ui): add rendering mode toggle for tube body overlay"
```

Kiểm tra `git status` trước khi commit: chỉ được có năm file trên. Nếu thấy `debug_output/` xuất hiện thì thêm nó vào `.gitignore` chứ đừng commit.

---

## Ngoài phạm vi plan này

Ghi lại để không bị quên, **không** làm trong plan này:

1. **`wallThickness` = 0.1mm** — `StepImportStage::extractProfile()` (`src/import/StepImportStage.cpp:47-56`) không gán `wallThickness`, để nó ở default `0.0`; rồi `QDoubleSpinBox::setRange(0.1, 50.0)` (`src/ui/MainWindow.cpp:169`) clamp lên `0.1`; rồi `ParamsPanel::getTubeProfile()` (`ParamsPanel.cpp:300-307`) ghi giá trị đã clamp ngược vào document. Không có code nào đo wall thickness từ hình học STEP — `TubeInfo` (`src/geometry/api/ITubeAnalyzer.h:12-14`) không có field đó. Ảnh hưởng `OcctPartBuilder.cpp:38` (`Ri = R - wallThickness`) và các dòng 48, 85, 91, 100-101.

2. **`recognition_tests` fail sẵn** — 2 case ném exception, do thay đổi chưa commit trong `src/geometry/occt/OcctTubeAnalyzer.cpp`.

3. **`DirectionAssigner::desiredDirection()`** (`src/toolpath/DirectionAssigner.cpp:6-15`) trả `CW` cho cả ba nhánh dù comment ngụ ý phân biệt inner/through-cut. Sau plan này thì hướng offset đã đúng độc lập với winding (vì `wasteNormal` nhận `dir` và `CompensationStage` đo `dir` từ dữ liệu), nên đây chỉ còn là comment gây nhầm — dọn riêng.

4. **Per-feature override `cutSide`** — TubeKit có nút `外轮廓/内轮廓` áp cho từng feature đang chọn (`docs/tubekit/01-ui-structure.md:99`). Plan này chốt scope global. Nâng lên per-feature cần thêm field vào `CutFeature` + UI + serialize.

5. **Ngưỡng miter `0.1`** trong vòng offset (`CompensationStage.cpp`, `if (std::abs(dot) < 0.1) dot = 1.0;`) là số hardcode có sẵn, vi phạm quy tắc tolerances. Không sửa trong plan này vì không phải bug đang xử lý.
