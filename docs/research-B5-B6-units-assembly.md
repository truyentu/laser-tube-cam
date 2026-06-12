# Research B5-B6: Units Detection & STEP Assembly Handling

Date: 2026-06-04
Status: Complete

---

## B5. Units Detection và Conversion

### B5.1 DXF Units — $INSUNITS Variable

Nằm trong HEADER section, group code 70:

| $INSUNITS | Unit | Ghi chú |
|-----------|------|---------|
| 0 | Unspecified | Cần heuristic detection |
| 1 | Inches | Phổ biến ở Mỹ |
| 2 | Feet | Hiếm cho machining |
| 4 | **Millimeters** | Phổ biến nhất cho laser/CNC |
| 5 | Centimeters | Ít gặp |
| 6 | Meters | FreeCAD, một số CAD exports |
| 8 | Microinches | Precision machining |
| 9 | Mils (thousandths inch) | PCB design |
| 13 | Microns | Micro-machining |
| 14 | Decimeters | Hiếm |

**Biến bổ trợ:** `$MEASUREMENT` (group code 70)
- 0 = Imperial (English)
- 1 = Metric

DXF R12 trở về trước KHÔNG có `$INSUNITS` — phải dùng `$MEASUREMENT` hoặc heuristic.

### B5.2 Đọc Units từ DXF Header

```cpp
struct DxfHeader {
    int insunits = 0;       // $INSUNITS value
    int measurement = 1;    // $MEASUREMENT (default metric)
};

// Parse trong HEADER section
void ParseHeader(DxfTokenizer& tok, DxfHeader& header) {
    while (tok.HasNext()) {
        auto [code, value] = tok.Next();
        if (code == 0 && value == "ENDSEC") break;

        if (code == 9) {
            if (value == "$INSUNITS") {
                auto [c, v] = tok.Next();  // code 70
                header.insunits = std::stoi(v);
            }
            else if (value == "$MEASUREMENT") {
                auto [c, v] = tok.Next();  // code 70
                header.measurement = std::stoi(v);
            }
        }
    }
}

// Convert factor → mm
double GetScaleToMM(int insunits) {
    switch (insunits) {
        case 1:  return 25.4;        // inch → mm
        case 2:  return 304.8;       // feet → mm
        case 4:  return 1.0;         // mm (no conversion)
        case 5:  return 10.0;        // cm → mm
        case 6:  return 1000.0;      // m → mm
        case 8:  return 25.4e-6;     // microinch → mm
        case 9:  return 0.0254;      // mils → mm
        case 13: return 0.001;       // micron → mm
        case 14: return 100.0;       // dm → mm
        default: return 1.0;         // unspecified → assume mm
    }
}
```

### B5.3 Heuristic Detection (khi $INSUNITS = 0)

Khi file không khai báo units, dùng bounding box để đoán:

```cpp
enum DetectedUnit { UNIT_MM, UNIT_INCH, UNIT_UNKNOWN };

struct UnitDetectionResult {
    DetectedUnit unit;
    double confidence;      // 0.0 - 1.0
    double scaleFactor;     // multiply to get mm
    std::string reason;     // explanation for user
};

UnitDetectionResult DetectUnitsHeuristic(
    const BoundingBox2D& bbox,
    int measurement) {

    double w = bbox.Width();
    double h = bbox.Height();
    double diag = hypot(w, h);

    // Fallback 1: $MEASUREMENT variable
    if (measurement == 0) {
        return {UNIT_INCH, 0.7, 25.4, "$MEASUREMENT = Imperial"};
    }
    if (measurement == 1) {
        return {UNIT_MM, 0.7, 1.0, "$MEASUREMENT = Metric"};
    }

    // Fallback 2: Bounding box heuristic
    // Tube cutting context: typical parts are 10mm–6000mm

    // Nếu bbox rất nhỏ (< 30 units) → có thể inches
    // Ống nhỏ nhất ~10mm đường kính, wrap = ~31mm
    // Nếu bbox < 30 và geometry phức tạp → inches
    if (diag < 30.0) {
        // 30 inches = 762mm — vẫn hợp lý cho tube part
        // Nhưng < 30mm thì quá nhỏ cho tube cutting pattern
        return {UNIT_INCH, 0.6, 25.4,
                "BBox diagonal < 30: likely inches for tube pattern"};
    }

    // Nếu bbox hợp lý cho mm (30–6000mm)
    if (diag >= 30.0 && diag <= 6000.0) {
        return {UNIT_MM, 0.8, 1.0,
                "BBox diagonal in typical tube range (30-6000mm)"};
    }

    // Nếu bbox quá lớn (> 6000) → có thể meters hoặc sai scale
    if (diag > 6000.0 && diag < 20000.0) {
        // Có thể ống 6m unrolled (chu vi 300mm × dài 6000mm → diag ~6007mm)
        return {UNIT_MM, 0.5, 1.0,
                "BBox large but plausible for 6m tube unroll"};
    }

    if (diag > 20000.0) {
        return {UNIT_UNKNOWN, 0.3, 1.0,
                "BBox too large — unknown scale, ask user"};
    }

    return {UNIT_MM, 0.5, 1.0, "Default assumption: mm"};
}
```

### B5.4 Tube-Specific Context Validation

Sau khi đoán units, validate bằng tube parameters:

```cpp
bool ValidateUnitsForTube(const std::vector<Contour>& contours,
                          double tubeCircumference_mm,
                          double tubeLength_mm,
                          double scaleFactor) {
    BoundingBox2D bbox = ComputeBBox(contours);
    double w = bbox.Width() * scaleFactor;   // → mm
    double h = bbox.Height() * scaleFactor;  // → mm

    // Kiểm tra: pattern có nằm vừa trên bề mặt ống không?
    // Width (X direction) phải ≤ tube length
    // Height (Y direction) phải ≤ tube circumference
    bool fitsLength = (w <= tubeLength_mm * 1.05);  // 5% tolerance
    bool fitsCircum = (h <= tubeCircumference_mm * 1.05);

    return fitsLength && fitsCircum;
}
```

**Workflow UI:**
1. Parse DXF → detect units
2. Nếu confidence < 0.7 → hiện dialog hỏi user
3. Sau khi user chọn ống (biết circumference + length) → validate
4. Nếu không fit → cảnh báo "pattern vượt kích thưc ống, kiểm tra units"

### B5.5 STEP Units — Automatic Handling

STEP file khai báo units rõ ràng trong header:

```
(* STEP header unit declaration *)
#1 = (LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI., .METRE.));
#2 = (NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($, .RADIAN.));
```

**OCCT tự động xử lý:** Khi `STEPControl_Reader` transfer shape, nó convert về
internal units (mm by default).

```cpp
// Kiểm tra / set đơn vị OCCT internal
// Trước khi đọc:
Interface_Static::SetCVal("xstep.cascade.unit", "MM");

// Sau khi đọc — verify:
double unitFactor = Interface_Static::RVal("xstep.cascade.unit");
// 1.0 = mm, 0.001 = m (cần nhân 1000), 25.4 = inch
```

**Kết luận:** STEP import KHÔNG cần unit detection — OCCT handle 100%.
Chỉ DXF mới cần heuristic.

### B5.6 Conversion Matrix

```cpp
// Master conversion function
void ConvertAllToMM(std::vector<Segment>& segments, double scaleFactor) {
    if (fabs(scaleFactor - 1.0) < 1e-10) return;  // already mm

    for (auto& seg : segments) {
        seg.pStart.x *= scaleFactor;
        seg.pStart.y *= scaleFactor;
        seg.pEnd.x   *= scaleFactor;
        seg.pEnd.y   *= scaleFactor;

        if (seg.type == ARC || seg.type == CIRCLE) {
            seg.center.x *= scaleFactor;
            seg.center.y *= scaleFactor;
            seg.radius   *= scaleFactor;
        }
        if (seg.type == SPLINE) {
            for (auto& cp : seg.controlPoints) {
                cp.x *= scaleFactor;
                cp.y *= scaleFactor;
            }
        }
    }
}
```

---

## B6. Xử lý STEP Assembly (Multiple Tubes, Fixtures)

### B6.1 Assembly Structure trong STEP

Một STEP assembly file cho tube cutting có thể chứa:

```
Assembly (PRODUCT)
  ├── Tube_Main (MANIFOLD_SOLID_BREP)    ← cần cắt
  ├── Tube_Branch (MANIFOLD_SOLID_BREP)  ← tube giao cắt (tham chiếu)
  ├── Fixture_Clamp (MANIFOLD_SOLID_BREP) ← fixture → ignore
  ├── Weldment_Joint                      ← weld symbol → ignore
  └── Reference_Plane                     ← datum → ignore
```

### B6.2 Assembly Resolution Pipeline

```cpp
struct AssemblyPart {
    TDF_Label label;
    TopoDS_Shape shape;
    TopLoc_Location location;     // transform trong assembly
    std::string name;             // tên từ STEP
    PartRole role;                // MAIN_TUBE, BRANCH_TUBE, FIXTURE, UNKNOWN
};

enum PartRole {
    MAIN_TUBE,      // ống chính cần cắt
    BRANCH_TUBE,    // ống nhánh (dùng tính intersection curve)
    FIXTURE,        // fixture/jig → ignore
    REFERENCE,      // datum/reference geometry → ignore
    UNKNOWN
};

std::vector<AssemblyPart> ResolveAssembly(Handle(TDocStd_Document) doc) {
    Handle(XCAFDoc_ShapeTool) shapeTool =
        XCAFDoc_DocumentTool::ShapeTool(doc->Main());
    Handle(XCAFDoc_ColorTool) colorTool =
        XCAFDoc_DocumentTool::ColorTool(doc->Main());

    std::vector<AssemblyPart> parts;

    TDF_LabelSequence freeShapes;
    shapeTool->GetFreeShapes(freeShapes);

    for (int i = 1; i <= freeShapes.Length(); ++i) {
        TDF_Label label = freeShapes.Value(i);
        TraverseLabel(shapeTool, colorTool, label,
                      TopLoc_Location(), parts);
    }

    // Classify each part
    for (auto& part : parts) {
        part.role = ClassifyPartRole(part);
    }

    return parts;
}

void TraverseLabel(Handle(XCAFDoc_ShapeTool) shapeTool,
                   Handle(XCAFDoc_ColorTool) colorTool,
                   TDF_Label label,
                   TopLoc_Location parentLoc,
                   std::vector<AssemblyPart>& parts) {

    if (shapeTool->IsAssembly(label)) {
        TDF_LabelSequence components;
        shapeTool->GetComponents(label, components);
        for (int i = 1; i <= components.Length(); ++i) {
            TDF_Label comp = components.Value(i);
            TopLoc_Location compLoc = shapeTool->GetLocation(comp);
            TopLoc_Location absLoc = parentLoc * compLoc;

            TDF_Label refLabel;
            if (shapeTool->GetReferredShape(comp, refLabel)) {
                TraverseLabel(shapeTool, colorTool, refLabel,
                              absLoc, parts);
            }
        }
    }
    else if (shapeTool->IsSimpleShape(label)) {
        AssemblyPart part;
        part.label = label;
        part.shape = shapeTool->GetShape(label);
        part.location = parentLoc;
        part.name = GetShapeName(label);  // từ TDataStd_Name attribute
        parts.push_back(part);
    }
}
```

### B6.3 Part Classification Algorithm

```cpp
PartRole ClassifyPartRole(const AssemblyPart& part) {
    // Strategy 1: Tên chứa keyword
    std::string lower = ToLower(part.name);
    if (Contains(lower, "tube") || Contains(lower, "pipe") ||
        Contains(lower, "ống"))
        return MAIN_TUBE;
    if (Contains(lower, "branch") || Contains(lower, "nhánh"))
        return BRANCH_TUBE;
    if (Contains(lower, "fixture") || Contains(lower, "clamp") ||
        Contains(lower, "jig") || Contains(lower, "chuck"))
        return FIXTURE;
    if (Contains(lower, "datum") || Contains(lower, "ref"))
        return REFERENCE;

    // Strategy 2: Geometry analysis (khi tên không rõ)
    TubeCandidate tc = AnalyzeAsTube(part.shape);  // từ B1.2

    if (tc.confidence > 0.6) {
        // Là ống — nhưng main hay branch?
        // Main tube thường dài nhất
        // (sẽ resolve ở bước sau bằng cách so sánh tất cả tubes)
        return MAIN_TUBE;  // tentative
    }

    if (tc.confidence < 0.3) {
        return FIXTURE;  // compact shape, không giống ống
    }

    return UNKNOWN;
}

// Sau khi classify tất cả parts, resolve main vs branch
void ResolveMainVsBranch(std::vector<AssemblyPart>& parts) {
    // Main tube = ống dài nhất (hoặc lớn nhất)
    AssemblyPart* longest = nullptr;
    double maxLength = 0;

    for (auto& p : parts) {
        if (p.role != MAIN_TUBE) continue;
        TubeCandidate tc = AnalyzeAsTube(p.shape);
        if (tc.length > maxLength) {
            maxLength = tc.length;
            longest = &p;
        }
    }

    // Tất cả tubes khác → BRANCH_TUBE
    for (auto& p : parts) {
        if (p.role == MAIN_TUBE && &p != longest) {
            p.role = BRANCH_TUBE;
        }
    }
}
```

### B6.4 Applying Assembly Transforms

Mỗi part trong assembly có transform riêng (position + rotation):

```cpp
TopoDS_Shape GetPartInAssemblyPosition(const AssemblyPart& part) {
    // Apply location transform
    if (part.location.IsIdentity()) {
        return part.shape;
    }

    // BRepBuilderAPI_Transform cho deep copy với transform
    gp_Trsf trsf = part.location.IsIdentity() ?
        gp_Trsf() : part.location.IsIdentity() ?
        gp_Trsf() : part.location.Transformation();

    BRepBuilderAPI_Transform xform(part.shape, trsf, Standard_True);
    return xform.Shape();

    // Hoặc lightweight: chỉ set location
    // TopoDS_Shape moved = part.shape.Located(part.location);
    // return moved;
}
```

### B6.5 Branch Tube → Intersection Curve

Khi có branch tube, cần tính đường giao với main tube (cope/saddle cut):

```cpp
TopoDS_Shape ComputeIntersectionCurve(
    const TopoDS_Shape& mainTube,
    const TopoDS_Shape& branchTube) {

    BRepAlgoAPI_Section section(mainTube, branchTube, Standard_False);
    section.ComputePCurveOn1(Standard_True);  // PCurve trên main tube surface
    section.Approximation(Standard_True);
    section.Build();

    if (!section.IsDone()) {
        throw std::runtime_error("Intersection computation failed");
    }

    TopoDS_Shape intersectionEdges = section.Shape();

    // Connect edges thành wire liên tục
    Handle(TopTools_HSequenceOfShape) edges = new TopTools_HSequenceOfShape;
    for (TopExp_Explorer ex(intersectionEdges, TopAbs_EDGE);
         ex.More(); ex.Next()) {
        edges->Append(ex.Current());
    }

    Handle(TopTools_HSequenceOfShape) wires;
    ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
        edges, /*tol=*/ 0.01, Standard_False, wires);

    // Return first wire (main intersection curve)
    if (wires->Length() > 0) {
        return wires->Value(1);
    }
    return TopoDS_Shape();
}
```

### B6.6 Multiple Tubes trong cùng file

Trường hợp STEP chứa nhiều ống cần cắt (batch processing):

```cpp
struct TubeCuttingJob {
    AssemblyPart mainTube;
    std::vector<AssemblyPart> branchTubes;  // cho intersection
    std::vector<TopoDS_Shape> intersectionCurves;
};

std::vector<TubeCuttingJob> CreateJobs(
    const std::vector<AssemblyPart>& parts) {

    std::vector<TubeCuttingJob> jobs;

    // Trường hợp 1: 1 main tube + N branches
    auto mainTubes = Filter(parts, MAIN_TUBE);
    auto branches  = Filter(parts, BRANCH_TUBE);

    if (mainTubes.size() == 1) {
        TubeCuttingJob job;
        job.mainTube = mainTubes[0];
        job.branchTubes = branches;
        // Tính intersection curves
        for (auto& branch : branches) {
            auto curve = ComputeIntersectionCurve(
                GetPartInAssemblyPosition(job.mainTube),
                GetPartInAssemblyPosition(branch));
            if (!curve.IsNull()) {
                job.intersectionCurves.push_back(curve);
            }
        }
        jobs.push_back(job);
    }
    else {
        // Trường hợp 2: nhiều ống độc lập (batch)
        for (auto& tube : mainTubes) {
            TubeCuttingJob job;
            job.mainTube = tube;
            // Tìm branches gần tube này (proximity check)
            for (auto& branch : branches) {
                if (IsNearTube(tube, branch, /*tol=*/ 1.0)) {
                    job.branchTubes.push_back(branch);
                }
            }
            jobs.push_back(job);
        }
    }

    return jobs;
}
```

### B6.7 User Interaction cho Assembly

Khi classification không chắc chắn (confidence thấp), cần UI:

```
┌─────────────────────────────────────────────┐
│ Assembly Import                              │
├─────────────────────────────────────────────┤
│ Found 4 parts:                               │
│                                              │
│  ☑ [MAIN TUBE]  "RHS_100x50x3" (L=2400mm)  │
│  ☑ [BRANCH]     "Pipe_DN50" (L=200mm)       │
│  ☐ [FIXTURE]    "V_Block_Clamp"             │
│  ☐ [IGNORE]     "Datum_Plane_A"             │
│                                              │
│ [✓] Auto-detect tube roles                   │
│ [ ] Manual assignment                        │
│                                              │
│              [Import]  [Cancel]               │
└─────────────────────────────────────────────┘
```

MVP: Auto-classify + cho user override trước khi process.

### B6.8 Edge Cases

| Case | Handling |
|------|----------|
| STEP chỉ có 1 solid (không assembly) | Coi luôn là main tube |
| Assembly nhưng tất cả parts giống ống | Main = dài nhất, còn lại = branch |
| Fixture lớn hơn tube (chuck assembly) | Name-based classification ưu tiên |
| Branch tube offset (lệch tâm) | `BRepAlgoAPI_Section` xử lý OK |
| Nhiều branch cùng vị trí (T-junction) | Tạo riêng intersection cho mỗi branch |
| STEP chứa mesh (tessellated) | Warning: cần BRep, mesh không đủ |

---

## Summary — Section B Complete

| Item | Status | Nội dung chính |
|------|--------|----------------|
| B1 | ✓ | STEP Reader (STEPControl vs XDE), tube detection algorithm |
| B2 | ✓ | DXF entities (LINE/ARC/CIRCLE/LWPOLYLINE/SPLINE/ELLIPSE), bulge formula, De Boor, dxflib |
| B3 | ✓ | Layer convention (name + color), process parameter mapping |
| B4 | ✓ | Gap closing, duplicate removal, healing pipeline, direction normalization |
| B5 | ✓ | $INSUNITS, heuristic detection, STEP auto-handling |
| B6 | ✓ | Assembly traversal, part classification, intersection curves, batch jobs |

**Files:**
- `research-B-input-processing.md` — B1, B2
- `research-B3-B4-layers-tolerance.md` — B3, B4
- `research-B5-B6-units-assembly.md` — B5, B6 (file này)

---

## References

- ezdxf documentation — DXF units, $INSUNITS reference
- Autodesk DXF Reference 2024 — INSUNITS system variable
- OCCT XDE User Guide — assembly structure, ShapeTool
- OCCT STEP Processor Guide — STEPControl_Reader, unit handling
- Altium Designer — DXF scale/units heuristic detection
