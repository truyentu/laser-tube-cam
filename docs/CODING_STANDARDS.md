# Coding Standards — Laser Tube Cutting CAM

> Đọc trước khi viết dòng code đầu tiên. Vi phạm = code review reject.

---

## Naming

| Item | Convention | Example |
|------|-----------|---------|
| File | `snake_case.h/.cpp` | `tube_profile.h`, `cut_feature.cpp` |
| Class/Struct | `PascalCase` | `TubeDocument`, `CLPoint` |
| Method/Function | `camelCase` | `signedArea()`, `findById()` |
| Variable | `camelCase` | `chordError`, `seamAngle` |
| Member (private) | `camelCase_` trailing underscore | `radius_`, `impl_` |
| Constant | `camelCase` in namespace | `ltc::tol::coincident` |
| Enum value | `PascalCase` | `ContourDirection::CW` |
| Namespace | `ltc` (top), `ltc::ui` (UI), `ltc::tol` (tolerances) | |
| Macro | `UPPER_SNAKE` | `#ifndef M_PI` |
| Template param | `PascalCase` single letter or word | `T`, `E`, `ValueType` |

---

## File Organization

### Size Limits (cứng)
- Header: **< 100 dòng** (declarations only, no implementation except trivial inline)
- Implementation: **< 300 dòng**
- Test file: **< 400 dòng**
- Vượt → tách file. Không exception.

### Header Structure
```cpp
#pragma once

// 1. Standard library
#include <vector>
#include <string>

// 2. Third-party (Qt, OCCT) — CHỈ trong geometry/occt/ và ui/viewer/*.cpp
#include <QWidget>

// 3. Project headers (dùng angle brackets + relative path)
#include <core/math_types.h>
#include <geometry/api/ISurfaceMapper.h>

namespace ltc {

// declarations here

} // namespace ltc
```

### Include Rules
- **KHÔNG** include OCCT headers ngoài `geometry/occt/*.cpp` và `ui/viewer/TubeViewer.cpp`
- **KHÔNG** include Qt headers ngoài `ui/`
- Header chỉ include những gì nó TRỰC TIẾP dùng. Forward-declare khi có thể.
- Implementation file include header của nó TRƯỚC, rồi mới include khác.

---

## Ownership & Lifetime

| Pattern | Meaning |
|---------|---------|
| `std::unique_ptr<T>` | Owning. Caller tạo, single owner. |
| `T&` | Non-owning reference. Caller guarantee lifetime. |
| `const T&` | Non-owning read-only. |
| `T*` | Non-owning, nullable. NEVER delete through raw ptr. |
| `std::shared_ptr<T>` | **KHÔNG DÙNG** trừ khi có lý do rất cụ thể (document trong luận). |

---

## Error Handling

- **Result<T, E>** cho operations có thể fail (import, file I/O, stage execution)
- **std::optional<T>** cho "may not have value" (query results, lookup)
- **assert()** cho programming errors (violated preconditions in debug)
- **KHÔNG** dùng exceptions. Toàn bộ project exception-free.

---

## Float Comparison

```cpp
// KHÔNG BAO GIỜ:
if (a == b) ...
if (distance == 0.0) ...

// LUÔN dùng tolerance từ core/tolerances.h:
#include <core/tolerances.h>
if (std::abs(a - b) < ltc::tol::coincident) ...
if (distance < ltc::tol::coincident) ...
```

---

## Const Correctness

- Method không modify state → `const`
- Parameter không modify → `const&`
- Local variable không reassign → `const`
- **Default to const.** Remove const chỉ khi cần mutate.

```cpp
// Good
double signedArea() const;
void process(const Contour2D& input, Contour2D& output);
const auto& features = doc.features.features;

// Bad
double signedArea();  // missing const
void process(Contour2D input, Contour2D& output);  // unnecessary copy
```

---

## OCCT Isolation

> Rule #1 của project: OCCT KHÔNG LEAK ra ngoài `geometry/occt/`.

Checklist trước khi commit:
- [ ] Grep `#include.*\.hxx` — chỉ xuất hiện trong `src/geometry/occt/*.cpp` và `src/ui/viewer/TubeViewer.cpp`
- [ ] Grep `TopoDS\|gp_\|Handle(` — chỉ trong files trên
- [ ] Headers trong `geometry/occt/*.h` dùng pimpl nếu cần OCCT member

---

## Testing

### Tầng test
| Target | Deps | Speed | Khi nào chạy |
|--------|------|-------|-------------|
| `core_tests` | core only | < 1s | Mỗi lần save |
| `toolpath_tests` | toolpath + core | < 1s | Mỗi lần save |
| `ordering_tests` | ordering + core | < 1s | Mỗi lần save |
| `geometry_tests` | geometry_occt + OCCT | < 5s | Trước commit |
| `pipeline_tests` | all | < 10s | Trước push |

### Test naming
```cpp
TEST(ClassName, MethodName_Scenario_ExpectedBehavior)
TEST(Vec3, CrossProduct_OrthogonalVectors_ReturnsPerpendicularVector)
TEST(ContourBuilder, BuildContours_GapSmallerThanTolerance_ClosesGap)
```

### Test structure
```cpp
TEST(Foo, Bar) {
    // Arrange
    auto input = ...;
    
    // Act
    auto result = function(input);
    
    // Assert
    EXPECT_EQ(result, expected);
}
```

---

## Commit Messages

Format: `type(scope): description`

Types: `feat`, `fix`, `test`, `refactor`, `chore`, `docs`

Scope: module name (`core`, `geometry`, `import`, `toolpath`, `ui`, `pipeline`)

```
feat(core): add Vec3 cross product operator
fix(toolpath): correct direction assignment for nested features  
test(compensation): verify kerf offset expands CCW contour
refactor(recognition): extract FeatureClassifier from RecognitionStage
chore: update CMake OCCT library list
```

---

## Code Smells — Immediate Fix Required

| Smell | Fix |
|-------|-----|
| File > 400 dòng | Tách |
| Function > 50 dòng | Extract sub-functions |
| More than 5 params | Dùng struct |
| Nested if > 3 levels | Early return / extract |
| Comment giải thích "what" | Rewrite code cho clear, comment chỉ cho "why" |
| `// TODO` | File issue hoặc fix ngay. Không commit TODO. |
| Magic number | Move to `tolerances.h` hoặc named constant |
| Copy-paste code | Extract function ngay lập tức |

---

## Performance Mindset (cho CAM)

- **Batch operations** preferred (batchTo2D thay vì loop gọi to2D 10000 lần)
- **Reserve vectors** khi biết size: `points.reserve(n)`
- **Avoid allocations trong hot loops** (pre-allocate buffers)
- **Profile trước khi optimize** — đừng optimize sớm, nhưng đừng ignore O(n²) khi biết n lớn

---

## Documentation

- **Public API** (interfaces trong geometry/api/): Doxygen comment mỗi method
- **Internal implementation**: Comment chỉ khi "why" không obvious từ code
- **Algorithm**: Link to spec section. E.g., `// See spec-06 §2.2 — chord error subdivision`
- **KHÔNG** comment "what": `// increment i` trước `i++` → xóa ngay
