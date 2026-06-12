# Spec 04: Feature Recognition (từ 3D STEP)

---

## 1. Mục tiêu

Nhận diện tất cả cut features trên ống từ BRep topology. Output: danh sách `CutFeature` với type, boundary 3D, và boundary 2D (unwrapped).

```
Loaded STEP (shape in analyzer)
    │
    ├── [1] Find main tube face(s)
    ├── [2] Extract inner loops → candidate features
    ├── [3] Classify each feature (hole, slot, cope, miter...)
    ├── [4] Detect end cuts
    ├── [5] Build edge chains (ordered, continuous)
    ├── [6] Handle seam edge (0°/360° wrap-around)
    ├── [7] Detect nesting (feature inside feature)
    └── [8] Output: FeatureList
```

---

## 2. Main Tube Face Detection

### 2.1 Algorithm

```
1. Duyệt tất cả faces trong shape (TopExp_Explorer, TopAbs_FACE)
2. Với mỗi face: lấy surface type (GeomAdaptor_Surface::GetType())
3. Filter: chỉ giữ GeomAbs_Cylinder
4. Trong các cylindrical faces: chọn face có diện tích lớn nhất
5. Face đó = MAIN TUBE FACE
6. Extract: axis, radius, u/v bounds → TubeInfo
```

### 2.2 Ống vuông/chữ nhật

Không có 1 cylindrical face lớn, mà có nhiều planar faces:

```
1. Tìm tất cả planar faces
2. Group theo normal direction (4 groups cho rect: ±Y, ±Z)
3. Mỗi group: face lớn nhất = main face cho mặt đó
4. 4 main faces + 4 corner cylinder faces (nếu có cornerR) = MAIN TUBE FACES
5. Inner loops trên BẤT KỲ main face nào = candidate features
```

### 2.3 Output

```cpp
struct MainTubeResult {
    TubeProfile             profile;
    std::vector<int>        mainFaceIds;    // 1 cho round, 4+ cho rect
    int                     outerWireId;    // outer boundary wire
};
```

---

## 3. Inner Loop Extraction

### 3.1 Nguyên lý

Trên mỗi main face, có 1 OUTER WIRE (boundary của face) và 0..N INNER WIRES.
Mỗi inner wire = boundary của 1 cut feature (lỗ, slot, cope...).

```cpp
// Pseudo-code
for (int faceId : mainFaceIds) {
    Wire outerWire = BRepTools::OuterWire(face);
    
    for (Wire wire : allWires(face)) {
        if (wire != outerWire) {
            // wire = inner loop = feature boundary
            candidates.push_back({faceId, wire});
        }
    }
}
```

### 3.2 Edge Chain Ordering

Inner wire chứa nhiều edges — cần đảm bảo:
- Edges liên tục (end of edge N = start of edge N+1)
- Hướng consistent (tất cả cùng CW hoặc CCW)

```cpp
// OCCT: BRepTools_WireExplorer tự cho edges theo thứ tự
BRepTools_WireExplorer explorer(wire, face);
while (explorer.More()) {
    edge = explorer.Current();
    // edge đã ordered + oriented đúng
    explorer.Next();
}
```

---

## 4. Feature Classification

### 4.1 Decision Tree

```
Inner loop detected
    │
    ├── Loop có 1 edge duy nhất, edge là circle?
    │   └── YES → CircularHole
    │
    ├── Loop có 2 edges (2 arcs, cùng radius)?
    │   └── YES → check adjacent faces
    │       ├── Adjacent = 1 cylindrical face → CircularHole (split edge case)
    │       └── Adjacent = complex → OvalHole component
    │
    ├── Loop có 2 arcs + 2 lines?
    │   └── YES → OvalHole (oblong)
    │
    ├── Loop có 4 edges (lines + arcs at corners)?
    │   └── YES → RectSlot
    │
    ├── Loop edges nằm trên intersection curve (non-planar adjacent)?
    │   └── YES → CopeCut
    │
    ├── Loop nằm tại end of tube (axial position ≈ 0 hoặc ≈ length)?
    │   └── YES → EndCut (straight/angled/compound — xem section 5)
    │
    └── Else → FreeformCutout
```

### 4.2 Classification Criteria chi tiết

| Feature | Edge types | Adjacent face types | Geometry hints |
|---------|-----------|-------------------|----------------|
| CircularHole | 1 circle edge | 1 inner cylinder (same axis as hole) | radius < tube_radius |
| OvalHole | 2 arcs + 2 lines | 2 inner cylinders + 2 planes | symmetric |
| RectSlot | 4 lines (+ optional corner arcs) | 4 planes (+ optional corner cylinders) | W/H ratio |
| CopeCut | BSpline/complex edges | Non-planar face (tube intersection surface) | adjacent = saddle shape |
| MiterCut | 1 ellipse (hoặc arc chain xấp xỉ ellipse) | 1 plane (cutting plane) | tại end of tube |
| FreeformCutout | Any other | Any | catch-all |

### 4.3 Through vs Blind Detection

```
Với mỗi feature:
1. Tìm adjacent faces (faces mà feature boundary edges nằm trên)
2. Nếu adjacent face là INNER cylindrical/planar face 
   VÀ face đó connected ra mặt trong ống → Through (cắt xuyên)
3. Nếu adjacent face = partial pocket → Blind (khắc / engrave)

MVP simplification: Trên tube cutting, hầu hết features là through.
Blind features chỉ khi user explicitly mark là engrave.
Default = through.
```

---

## 5. End Cut Detection

### 5.1 Identification

End cut = feature tại đầu ống (axial position = 0 hoặc = tube length).

```
Dấu hiệu:
- Loop nằm tại extreme axial position
- Loop cắt ngang TOÀN BỘ chu vi ống (span 360°)
- Adjacent face = end cap (planar face vuông góc trục ống)
```

### 5.2 End Cut Types

| Type | Dấu hiệu |
|------|-----------|
| StraightEndCut | End boundary = circle (vuông góc trục) |
| AngledEndCut (Miter) | End boundary = ellipse (plane nghiêng) |
| CompoundEndCut | Boundary = cope curve + miter (giao ống + plane) |

### 5.3 Đặc biệt

- End cuts LUÔN cắt cuối cùng (ordering rule)
- End cut tách ống ra → mất reference → phải cắt NGAY LÚC cuối
- Nếu 2 end cuts (đầu + cuối): cuối cắt trước, đầu (gần chuck) cắt sau

---

## 6. Seam Edge Handling

### 6.1 Vấn đề

Cylindrical face trong OCCT có SEAM EDGE — edge ảo tại đường ghép (thường ở 0° hoặc 180°).
Feature boundary có thể bị SPLIT bởi seam edge → wire có thêm edges ảo.

### 6.2 Giải pháp

```
1. Detect seam edge: BRep_Tool::IsClosed(edge, face) = true
2. Khi build edge chain: bỏ qua seam edges
3. Nối 2 nửa wire thành 1 wire liên tục
4. Đặc biệt: feature CHỨA seam point → contour wrap-around 0°/360°
   → Cần xử lý khi unwrap (xem spec-05)
```

### 6.3 Seam Position Choice

Trong analyzer, seam mặc định ở vị trí OCCT tạo ra (thường 0° = +Y hoặc +X).
Tối ưu: chọn seam position TRÁNH cắt qua feature nào → minimize split cases.

```cpp
// Chọn seam angle:
// 1. Scan tất cả feature angular positions
// 2. Tìm angular gap lớn nhất không có feature
// 3. Đặt seam tại giữa gap đó
double findOptimalSeamAngle(const std::vector<CutFeature>& features);
```

---

## 7. Nesting Detection

Features có thể nằm TRONG nhau (ví dụ: lỗ nhỏ nằm trong slot lớn).

### 7.1 Algorithm

Nesting detection xảy ra SAU Unwrap stage (khi boundary2D đã có).
Tuy nhiên, Recognition stage có thể detect nesting sơ bộ bằng 3D bbox:

```
1. Với mỗi pair (A, B) trong feature list:
2. Check 3D: A.boundary3D bbox nằm trong B.boundary3D bbox?
3. Ghi nhận candidate nesting → confirm SAU Unwrap stage bằng 2D point-in-contour test
```

Final nesting confirmation (trong Unwrap stage, khi boundary2D đã có):
```
1. Với mỗi candidate pair (A, B):
2. A.bbox2D nằm trong B.bbox2D?
3. Nếu có: point-in-contour test — centroid của A nằm trong boundary2D của B?
4. Nếu yes: A.parentId = B.id, B.childIds.push_back(A.id)
```

### 7.2 Ordering Implication

- Child features (inner) phải cắt TRƯỚC parent (outer)
- Nếu không: parent cut xong → child rơi ra → không cắt được

---

## 8. Recognition Output

```cpp
class RecognitionStage {
public:
    struct Input {
        ITubeAnalyzer&      analyzer;   // shape đã loaded
        TubeProfile         profile;
        // NOTE: KHÔNG cần ISurfaceMapper — Recognition chỉ output boundary3D
        //       boundary2D được fill bởi Unwrap stage (spec-01 §11)
    };
    
    struct Output {
        bool                success;
        std::string         errorMessage;
        FeatureList         features;
        int                 mainFaceCount;
        double              seamAngle;      // chosen seam position (degrees, per spec-01 §14)
        std::vector<std::string> warnings;  // non-critical issues
    };
    
    Output execute(const Input& input);
};
```

---

## 9. Limitations (MVP)

- Không nhận diện pattern arrays (8 lỗ đều nhau → chỉ thấy 8 lỗ riêng biệt, không thấy "pattern")
- Không nhận diện thread holes vs plain holes
- Compound features (keyhole = circle + slot) → nhận diện thành 1 FreeformCutout (đúng boundary, sai classification — acceptable cho MVP)
- Text/logo trên STEP → thành FreeformCutout (nhiều small features)
