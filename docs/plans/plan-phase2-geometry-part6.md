# Phase 2: Geometry Engine (Part 6/6) — StepReader, TubeAnalyzer, Factory

> Continues from [plan-phase2-geometry-part5.md](plan-phase2-geometry-part5.md)

---

## Task 9: OcctStepReader (Skeleton)

**Files:**
- Create: `src/geometry/occt/OcctStepReader.h`
- Modify: `src/geometry/occt/OcctStepReader.cpp`

Note: Full STEP reader testing requires real STEP files. This task implements the skeleton + OCCT API calls. Integration tests come in Phase 3.

- [ ] **Step 1: Implement OcctStepReader.h**

```cpp
#pragma once

#include <geometry/api/IStepReader.h>
#include <memory>
#include <vector>

namespace ltc {

// Pimpl — hides OCCT TopoDS_Shape from header
class OcctStepReaderImpl;

class OcctStepReader : public IStepReader {
public:
    OcctStepReader();
    ~OcctStepReader();

    StepImportResult import(const std::filesystem::path& path) override;
    void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) override;

private:
    std::unique_ptr<OcctStepReaderImpl> impl_;
};

} // namespace ltc
```

- [ ] **Step 2: Implement OcctStepReader.cpp**

```cpp
#include "OcctStepReader.h"
#include "OcctTubeAnalyzer.h"

#include <STEPControl_Reader.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Shape.hxx>
#include <vector>

namespace ltc {

class OcctStepReaderImpl {
public:
    std::vector<TopoDS_Shape> solids;
};

OcctStepReader::OcctStepReader() : impl_(std::make_unique<OcctStepReaderImpl>()) {}
OcctStepReader::~OcctStepReader() = default;

StepImportResult OcctStepReader::import(const std::filesystem::path& path) {
    StepImportResult result;
    impl_->solids.clear();

    if (!std::filesystem::exists(path)) {
        result.success = false;
        result.errorMessage = "File not found: " + path.string();
        return result;
    }

    STEPControl_Reader reader;
    IFSelect_ReturnStatus status = reader.ReadFile(path.string().c_str());

    if (status != IFSelect_RetDone) {
        result.success = false;
        result.errorMessage = "STEP parse failed";
        return result;
    }

    reader.TransferRoots();
    TopoDS_Shape shape = reader.OneShape();

    // Extract solids
    TopExp_Explorer explorer(shape, TopAbs_SOLID);
    int idx = 0;
    while (explorer.More()) {
        impl_->solids.push_back(explorer.Current());
        result.tubeIndices.push_back(idx);  // assume all are tubes initially
        idx++;
        explorer.Next();
    }

    result.success = true;
    result.numSolids = idx;
    return result;
}

void OcctStepReader::transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) {
    if (solidIndex < 0 || solidIndex >= static_cast<int>(impl_->solids.size())) return;
    auto* occtAnalyzer = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (occtAnalyzer) {
        occtAnalyzer->loadFromShape(impl_->solids[solidIndex]);
    }
}

} // namespace ltc
```

- [ ] **Step 3: Commit**

```powershell
git add src/geometry/occt/OcctStepReader.h src/geometry/occt/OcctStepReader.cpp
git commit -m "feat(geometry): implement OcctStepReader skeleton"
```

---

## Task 10: OcctTubeAnalyzer (Skeleton)

**Files:**
- Create: `src/geometry/occt/OcctTubeAnalyzer.h`
- Modify: `src/geometry/occt/OcctTubeAnalyzer.cpp`

Note: Full topology analysis is complex — this is the structural skeleton. Detailed recognition logic is Phase 4.

- [ ] **Step 1: Implement OcctTubeAnalyzer.h**

```cpp
#pragma once

#include <geometry/api/ITubeAnalyzer.h>
#include <TopoDS_Shape.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <vector>

namespace ltc {

class OcctTubeAnalyzer : public ITubeAnalyzer {
public:
    bool loadFromFile(const std::filesystem::path& path) override;
    std::optional<TubeInfo> analyzeTube() override;
    std::vector<FaceInfo> getFaces() override;
    std::vector<WireLoopInfo> getInnerLoops(int faceId) override;
    std::vector<Vec3> discretizeLoop(int loopId, double chordError) override;
    SurfaceType getSurfaceType(int faceId) override;
    std::pair<int, int> getAdjacentFaces(int edgeId) override;
    bool healTopology(double tolerance) override;

    // Internal — called by OcctStepReader
    void loadFromShape(const TopoDS_Shape& shape);

private:
    TopoDS_Shape shape_;
    TopTools_IndexedMapOfShape faceMap_;
    TopTools_IndexedMapOfShape edgeMap_;
    TopTools_IndexedMapOfShape wireMap_;
    bool loaded_ = false;

    void buildMaps();
};

} // namespace ltc
```

- [ ] **Step 2: Implement OcctTubeAnalyzer.cpp**

```cpp
#include "OcctTubeAnalyzer.h"

#include <STEPControl_Reader.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepTools.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <ShapeFix_Shape.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>

namespace ltc {

bool OcctTubeAnalyzer::loadFromFile(const std::filesystem::path& path) {
    STEPControl_Reader reader;
    if (reader.ReadFile(path.string().c_str()) != IFSelect_RetDone)
        return false;
    reader.TransferRoots();
    shape_ = reader.OneShape();
    buildMaps();
    loaded_ = true;
    return true;
}

void OcctTubeAnalyzer::loadFromShape(const TopoDS_Shape& shape) {
    shape_ = shape;
    buildMaps();
    loaded_ = true;
}

void OcctTubeAnalyzer::buildMaps() {
    faceMap_.Clear();
    edgeMap_.Clear();
    wireMap_.Clear();
    TopExp::MapShapes(shape_, TopAbs_FACE, faceMap_);
    TopExp::MapShapes(shape_, TopAbs_EDGE, edgeMap_);
    TopExp::MapShapes(shape_, TopAbs_WIRE, wireMap_);
}

bool OcctTubeAnalyzer::healTopology(double tolerance) {
    if (shape_.IsNull()) return false;
    Handle(ShapeFix_Shape) fixer = new ShapeFix_Shape(shape_);
    fixer->SetPrecision(tolerance);
    fixer->Perform();
    shape_ = fixer->Shape();
    buildMaps();
    return true;
}

std::optional<TubeInfo> OcctTubeAnalyzer::analyzeTube() {
    if (!loaded_) return std::nullopt;

    // Find largest cylindrical face → main tube
    // Full implementation in Phase 4 (Recognition)
    TubeInfo info;
    info.profileType = ProfileType::Round;
    return info;  // skeleton
}

std::vector<FaceInfo> OcctTubeAnalyzer::getFaces() {
    std::vector<FaceInfo> result;
    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        BRepAdaptor_Surface surf(face);

        FaceInfo fi;
        fi.faceId = i;
        switch (surf.GetType()) {
            case GeomAbs_Cylinder: fi.surfaceType = SurfaceType::Cylindrical; break;
            case GeomAbs_Plane:    fi.surfaceType = SurfaceType::Planar; break;
            case GeomAbs_Cone:     fi.surfaceType = SurfaceType::Conical; break;
            case GeomAbs_BSplineSurface: fi.surfaceType = SurfaceType::BSpline; break;
            default: fi.surfaceType = SurfaceType::Other; break;
        }

        Bnd_Box box;
        BRepBndLib::Add(face, box);
        double xmin, ymin, zmin, xmax, ymax, zmax;
        box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        fi.bbox = {{xmin, ymin, zmin}, {xmax, ymax, zmax}};

        result.push_back(fi);
    }
    return result;
}

std::vector<WireLoopInfo> OcctTubeAnalyzer::getInnerLoops(int faceId) {
    std::vector<WireLoopInfo> result;
    if (faceId < 1 || faceId > faceMap_.Extent()) return result;

    const TopoDS_Face& face = TopoDS::Face(faceMap_(faceId));
    TopoDS_Wire outerWire = BRepTools::OuterWire(face);

    TopExp_Explorer wireExp(face, TopAbs_WIRE);
    while (wireExp.More()) {
        TopoDS_Wire wire = TopoDS::Wire(wireExp.Current());
        if (!wire.IsSame(outerWire)) {
            int wireIdx = wireMap_.FindIndex(wire);
            WireLoopInfo wli;
            wli.loopId = wireIdx;
            wli.parentFaceId = faceId;
            wli.isOuter = false;
            result.push_back(wli);
        }
        wireExp.Next();
    }
    return result;
}

std::vector<Vec3> OcctTubeAnalyzer::discretizeLoop(int loopId, double chordError) {
    std::vector<Vec3> points;
    if (loopId < 1 || loopId > wireMap_.Extent()) return points;

    const TopoDS_Wire& wire = TopoDS::Wire(wireMap_(loopId));
    // Find parent face for oriented exploration
    TopoDS_Face face;
    for (int i = 1; i <= faceMap_.Extent(); i++) {
        TopExp_Explorer we(faceMap_(i), TopAbs_WIRE);
        while (we.More()) {
            if (TopoDS::Wire(we.Current()).IsSame(wire)) {
                face = TopoDS::Face(faceMap_(i));
                break;
            }
            we.Next();
        }
        if (!face.IsNull()) break;
    }

    BRepTools_WireExplorer explorer(wire, face);
    while (explorer.More()) {
        BRepAdaptor_Curve curve(explorer.Current());
        GCPnts_QuasiUniformDeflection discretizer(curve, chordError);
        if (discretizer.IsDone()) {
            for (int i = 1; i <= discretizer.NbPoints(); i++) {
                gp_Pnt p = discretizer.Value(i);
                points.push_back({p.X(), p.Y(), p.Z()});
            }
        }
        explorer.Next();
    }
    return points;
}

SurfaceType OcctTubeAnalyzer::getSurfaceType(int faceId) {
    if (faceId < 1 || faceId > faceMap_.Extent()) return SurfaceType::Other;
    BRepAdaptor_Surface surf(TopoDS::Face(faceMap_(faceId)));
    switch (surf.GetType()) {
        case GeomAbs_Cylinder: return SurfaceType::Cylindrical;
        case GeomAbs_Plane:    return SurfaceType::Planar;
        case GeomAbs_Cone:     return SurfaceType::Conical;
        default: return SurfaceType::Other;
    }
}

std::pair<int, int> OcctTubeAnalyzer::getAdjacentFaces(int edgeId) {
    if (edgeId < 1 || edgeId > edgeMap_.Extent()) return {-1, -1};
    // Find faces sharing this edge
    std::vector<int> adjacent;
    const TopoDS_Edge& edge = TopoDS::Edge(edgeMap_(edgeId));
    for (int i = 1; i <= faceMap_.Extent() && adjacent.size() < 2; i++) {
        TopExp_Explorer exp(faceMap_(i), TopAbs_EDGE);
        while (exp.More()) {
            if (exp.Current().IsSame(edge)) {
                adjacent.push_back(i);
                break;
            }
            exp.Next();
        }
    }
    if (adjacent.size() == 2) return {adjacent[0], adjacent[1]};
    if (adjacent.size() == 1) return {adjacent[0], -1};
    return {-1, -1};
}

} // namespace ltc
```

- [ ] **Step 3: Commit**

```powershell
git add src/geometry/occt/OcctTubeAnalyzer.h src/geometry/occt/OcctTubeAnalyzer.cpp
git commit -m "feat(geometry): implement OcctTubeAnalyzer with OCCT topology API"
```

---

## Task 11: GeometryFactory Implementation

**Files:**
- Modify: `src/geometry/occt/GeometryFactoryOcct.cpp`

- [ ] **Step 1: Implement GeometryFactoryOcct.cpp**

```cpp
#include <geometry/api/GeometryFactory.h>
#include "OcctTubeAnalyzer.h"
#include "OcctSurfaceMapper.h"
#include "OcctCurveOperations.h"
#include "OcctStepReader.h"
#include "DxfReader.h"

namespace ltc {

std::unique_ptr<ITubeAnalyzer> GeometryFactory::createTubeAnalyzer() {
    return std::make_unique<OcctTubeAnalyzer>();
}

std::unique_ptr<ISurfaceMapper> GeometryFactory::createSurfaceMapper() {
    return std::make_unique<OcctSurfaceMapper>();
}

std::unique_ptr<ICurveOperations> GeometryFactory::createCurveOperations() {
    return std::make_unique<OcctCurveOperations>();
}

std::unique_ptr<IStepReader> GeometryFactory::createStepReader() {
    return std::make_unique<OcctStepReader>();
}

std::unique_ptr<IDxfReader> GeometryFactory::createDxfReader() {
    return std::make_unique<DxfReader>();
}

} // namespace ltc
```

- [ ] **Step 2: Build all and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure
```

Expected: All core + geometry tests PASS.

- [ ] **Step 3: Commit**

```powershell
git add src/geometry/occt/GeometryFactoryOcct.cpp
git commit -m "feat(geometry): implement GeometryFactory wiring all OCCT implementations"
```

---

## Phase 2 Completion Checklist

```
[ ] geometry/api/ — 5 interfaces (ITubeAnalyzer, ISurfaceMapper, ICurveOperations, IStepReader, IDxfReader)
[ ] geometry/api/GeometryFactory.h — factory declarations
[ ] OcctSurfaceMapper — cylinder + rect tube mapping with round-trip tests
[ ] OcctCurveOperations — offset, nesting, direction, lead-in, isInside
[ ] DxfReader — LINE, ARC, CIRCLE parsing + layer classification
[ ] OcctStepReader — STEP load + solid extraction skeleton
[ ] OcctTubeAnalyzer — face listing, inner loops, discretize, heal
[ ] GeometryFactory — wires all implementations
[ ] All tests pass with USE_OCCT=ON
[ ] No OCCT headers leak outside geometry/occt/
```

**Next phase:** [plan-phase3-import-part1.md](plan-phase3-import-part1.md) — STEP + DXF import pipeline stages.
