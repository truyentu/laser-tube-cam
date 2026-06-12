# Phase 3: Import Pipeline (Part 1/3) — STEP Import Stage

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build import stages that load STEP/DXF files, extract tube profile, classify layers, build contours, and store results in TubeDocument.

**Architecture:** `import/` module depends on `core/` and `geometry/api/` only. Uses IStepReader, ITubeAnalyzer, IDxfReader through interfaces. Outputs into TubeDocument fields.

**Tech Stack:** C++20, core types, geometry interfaces (from Phase 1-2)

**Specs:** spec-03 (full), spec-01 §3-4 (TubeDocument, ImportedGeometry)

**Depends on:** Phase 2 complete (geometry interfaces + implementations)

---

## File Structure

```
src/
├── import/
│   ├── CMakeLists.txt
│   ├── StepImportStage.h
│   ├── StepImportStage.cpp
│   ├── DxfImportStage.h
│   ├── DxfImportStage.cpp
│   ├── ContourBuilder.h
│   └── ContourBuilder.cpp
├── core/
│   ├── imported_geometry.h     ← new: ImportedGeometry struct
│   └── tube_document.h         ← new: TubeDocument (shell)
tests/
├── test_step_import.cpp
├── test_dxf_import.cpp
└── test_contour_builder.cpp
```

---

## Task 1: ImportedGeometry & TubeDocument Shell

**Files:**
- Create: `src/core/imported_geometry.h`
- Create: `src/core/tube_document.h`
- Modify: `src/core/CMakeLists.txt`

- [ ] **Step 1: Create src/core/imported_geometry.h**

```cpp
#pragma once

#include "types.h"
#include "math_types.h"
#include "contour.h"
#include <vector>
#include <filesystem>
#include <utility>

namespace ltc {

struct WrapAlignment {
    double xOffset = 0.0;       // mm — shift along tube axis
    double yOffset = 0.0;       // mm — shift around circumference
    double rotation = 0.0;      // degrees
    double scale = 1.0;
};

struct TilingParams {
    bool    enabled = false;
    double  repeatSpacing = 0.0;    // mm
    int     repeatCount = 0;        // 0 = auto-fill
};

struct ImportedGeometry {
    ImportSource        source = ImportSource::None;
    std::filesystem::path originalFile;

    // STEP data — opaque handle referencing shape in geometry engine
    int                 shapeHandle = -1;

    // DXF data
    std::vector<Contour2D>  dxfCutContours;
    std::vector<Contour2D>  dxfEngraveContours;
    std::vector<Contour2D>  dxfMarkContours;
    std::vector<std::pair<int,int>> dxfNesting;  // (parent_idx, child_idx)

    // Wrap alignment (DXF only)
    WrapAlignment       wrapAlignment;
    TilingParams        tiling;

    // State queries
    bool hasGeometry() const { return source != ImportSource::None; }
    bool isSTEP() const { return source == ImportSource::STEP; }
    bool isDXF() const { return source == ImportSource::DXF; }
};

} // namespace ltc
```

- [ ] **Step 2: Create src/core/tube_document.h**

```cpp
#pragma once

#include "types.h"
#include "tube_profile.h"
#include "imported_geometry.h"
#include "cut_feature.h"
#include "toolpath.h"
#include "process_params.h"
#include "pipeline_state.h"
#include <map>
#include <string>
#include <filesystem>

namespace ltc {

struct ProjectInfo {
    std::string name;
    std::string notes;
    std::string createdDate;
    std::string modifiedDate;
};

class TubeDocument {
public:
    // --- Geometry ---
    TubeProfile         profile;

    // --- Input data ---
    ImportedGeometry    importedGeom;

    // --- Recognition results ---
    FeatureList         features;
    double              seamAngle = 0.0;    // degrees — optimal seam position

    // --- Toolpath ---
    ToolpathSet         toolpaths;

    // --- Machine output ---
    MachineToolpathSet  machinePaths;

    // --- Process parameters ---
    ProcessParams       params;

    // --- Per-feature overrides ---
    std::map<int, FeatureOverride> featureOverrides;

    // --- Machine ---
    MachineConfig       machine;

    // --- Post-processor ---
    std::string         selectedPostName = "custom";

    // --- Output ---
    GCodeProgram        gcode;

    // --- Project metadata ---
    ProjectInfo         info;

    // --- State tracking ---
    PipelineState       pipelineState;

    // --- Pipeline orchestration (implemented in plan-phase8b-pipeline-wiring) ---
    void rebuildFrom(PipelineStage stage);
};

} // namespace ltc
```

- [ ] **Step 3: Verify build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles (headers only, no new .cpp).

- [ ] **Step 4: Commit**

```powershell
git add src/core/imported_geometry.h src/core/tube_document.h
git commit -m "feat(core): add ImportedGeometry and TubeDocument shell"
```

---

## Task 2: StepImportStage

**Files:**
- Create: `src/import/CMakeLists.txt`
- Create: `src/import/StepImportStage.h`
- Create: `src/import/StepImportStage.cpp`
- Modify: `CMakeLists.txt` (top-level)

- [ ] **Step 1: Create src/import/CMakeLists.txt**

```cmake
add_library(import STATIC
    StepImportStage.cpp
    DxfImportStage.cpp
    ContourBuilder.cpp
)

target_include_directories(import PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(import PUBLIC
    core
    geometry_api
)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

Add after geometry subdirectories:
```cmake
# Import module
add_subdirectory(src/import)
```

- [ ] **Step 3: Create src/import/StepImportStage.h**

```cpp
#pragma once

#include <core/tube_profile.h>
#include <core/types.h>
#include <core/result.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/IStepReader.h>
#include <filesystem>
#include <string>
#include <vector>

namespace ltc {

enum class ImportError {
    FileNotFound,
    ParseFailed,
    NoTubeFound,
    MultipleTubes,
    HealingFailed,
    UnitAmbiguous,
};

struct StepImportOutput {
    bool                success = false;
    std::string         errorMessage;
    TubeProfile         profile;
    int                 shapeHandle = -1;
    std::vector<std::string> warnings;
};

class StepImportStage {
public:
    StepImportOutput execute(const std::filesystem::path& stepFile,
                             IStepReader& reader,
                             ITubeAnalyzer& analyzer);

private:
    TubeProfile extractProfile(const TubeInfo& info);
};

} // namespace ltc
```

- [ ] **Step 4: Create src/import/StepImportStage.cpp**

```cpp
#include "StepImportStage.h"

namespace ltc {

StepImportOutput StepImportStage::execute(const std::filesystem::path& stepFile,
                                           IStepReader& reader,
                                           ITubeAnalyzer& analyzer) {
    StepImportOutput output;

    // Step 1: Import STEP file
    auto importResult = reader.import(stepFile);
    if (!importResult.success) {
        output.success = false;
        output.errorMessage = importResult.errorMessage;
        return output;
    }

    if (importResult.numSolids == 0) {
        output.success = false;
        output.errorMessage = "No solids found in STEP file";
        return output;
    }

    // Step 2: Transfer first tube to analyzer
    int tubeIdx = importResult.tubeIndices.empty() ? 0 : importResult.tubeIndices[0];
    reader.transferToAnalyzer(analyzer, tubeIdx);

    if (importResult.numSolids > 1) {
        output.warnings.push_back("Multiple solids found (" +
            std::to_string(importResult.numSolids) + "), using first tube");
    }

    // Step 3: Heal topology
    analyzer.healTopology(0.001);

    // Step 4: Analyze tube
    auto tubeInfo = analyzer.analyzeTube();
    if (!tubeInfo.has_value()) {
        output.success = false;
        output.errorMessage = "Cannot identify tube geometry in solid";
        return output;
    }

    // Step 5: Extract profile
    output.profile = extractProfile(tubeInfo.value());
    output.shapeHandle = tubeIdx;
    output.success = true;
    return output;
}

TubeProfile StepImportStage::extractProfile(const TubeInfo& info) {
    TubeProfile profile;
    profile.type = info.profileType;
    profile.outerRadius = info.mainCylinder.radius;
    profile.width = info.width;
    profile.height = info.height;
    profile.cornerRadius = info.cornerRadius;
    profile.length = info.length;
    return profile;
}

} // namespace ltc
```

- [ ] **Step 5: Create placeholder files for DxfImportStage and ContourBuilder**

`src/import/DxfImportStage.cpp`:
```cpp
#include "DxfImportStage.h"
// Implementation in Task 3
```

`src/import/ContourBuilder.cpp`:
```cpp
#include "ContourBuilder.h"
// Implementation in Task 4
```

Create minimal headers `DxfImportStage.h` and `ContourBuilder.h`:

`src/import/DxfImportStage.h`:
```cpp
#pragma once
namespace ltc {
class DxfImportStage {};
} // namespace ltc
```

`src/import/ContourBuilder.h`:
```cpp
#pragma once
namespace ltc {
class ContourBuilder {};
} // namespace ltc
```

- [ ] **Step 6: Build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles.

- [ ] **Step 7: Commit**

```powershell
git add src/import/ CMakeLists.txt
git commit -m "feat(import): add StepImportStage with tube profile extraction"
```

---

> Continues in [plan-phase3-import-part2.md](plan-phase3-import-part2.md) — ContourBuilder + DxfImportStage.
