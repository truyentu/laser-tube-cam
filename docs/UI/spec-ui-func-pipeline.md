# UI Function — Generate Pipeline

Mô tả chi tiết quá trình Generate (chạy pipeline), mỗi stage làm gì, progress hiển thị, error handling.

Tham khảo: TubesT workflow (Technique → Nest → Sort → Export), TubePro (imported file → ready to cut)

---

## 1. Pipeline Overview

```
User clicks [Generate] (Ctrl+G)
      │
      ▼
┌─────────────────────────────────────────────────────┐
│ Stage 1: ToolpathStage                               │
│   - Direction normalization (CW)                     │
│   - Start point selection                            │
│   - Contour → CLPoints                              │
│   - Close contour (A-axis continuity)               │
├─────────────────────────────────────────────────────┤
│ Stage 2: CompensationStage                           │
│   - Kerf offset (CLPoints level)                    │
│   - Lead-in generation                              │
│   - Lead-out (overcut)                              │
├─────────────────────────────────────────────────────┤
│ Stage 3: OrderingStage                               │
│   - Priority assignment                             │
│   - Axial binning                                   │
│   - NN + 2-opt within bins                          │
│   - Constraint validation (inner before outer)      │
│   - Insert rapids                                   │
│   - Set prevFeatureEndUV for thermal                │
├─────────────────────────────────────────────────────┤
│ Stage 4: PostProcessor (future)                      │
│   - CLPoints → G-code                              │
│   - Pierce sequences                                │
│   - Corner slow-down                                │
│   - Micro-joint gaps                                │
│   - Cooling point dwells                            │
└─────────────────────────────────────────────────────┘
      │
      ▼
Display toolpaths in viewport + update UI
```

---

## 2. Trigger Conditions

### Khi nào cần Generate

| Trigger | Auto-generate? | Lý do |
|---------|---------------|-------|
| Sau Import | Không | User cần set params trước |
| User click [Generate] | Có (explicit) | Main trigger |
| Thay đổi cutting params | Không | Chờ user click Generate |
| Thay đổi tube params + [Apply] | Không | Chờ user click Generate |
| Thay đổi feature enable/disable | Không | Chờ user |
| Drag reorder features | Không | Chờ user |
| Manual start point change | Auto re-run cho feature đó | Instant feedback |
| Lead-in type change | Auto re-run compensation cho feature đó | Instant feedback |

### Generate lần 2+ (re-generate)

```
Lần 1: Pipeline chạy đầy đủ, ordering KHÔNG có thermal info (tất cả features = first-time)
Lần 2+: OrderingStage đã set prevFeatureEndUV → ToolpathStage dùng thermal scoring
         → Start points có thể thay đổi so với lần 1
```

---

## 3. Progress UI

### Progress Dialog (modal, cho pipeline dài)

Chỉ show dialog nếu pipeline > 500ms (tránh flash cho small files):

```
┌──────────────────────────────────────────────┐
│ Generating Toolpaths...                       │
│                                              │
│ ████████████████░░░░░░░░░░░░░░ 45%          │
│                                              │
│ Stage: Compensation (2/3)                    │
│ Feature: 5/9 — RectSlot 20×10               │
│                                              │
│                           [Cancel]           │
└──────────────────────────────────────────────┘
```

### Progress cho small files (<500ms)

Không dialog, chỉ update status bar + log:
```
Status bar: "Generating..." → "Generated 9 features, 892mm, est 01:24"
```

---

## 4. Stage Details

### Stage 1: ToolpathStage

**Input:** FeatureList (boundary2D per feature), TubeProfile, ProcessParams

**Process per feature:**
```
1. Skip nếu feature.enabled = false
2. Skip nếu boundary2D.points empty
3. Chọn CuttingParams (engrave vs cutting)
4. Copy boundary2D → working contour
5. Direction: ensure CW (normalize)
6. Start point selection:
   - Nếu Manual mode → dùng user-set index
   - Nếu Auto mode → run StartPointSelector (multi-criteria + thermal)
   - Rotate contour points để start point ở index 0
7. Convert contour → CLPoints:
   - p.x → cl.x (axial position)
   - p.y → cl.a (angular position, degrees, continuous unwrap)
   - Set feedrate, power, pointType
8. Close contour: append first point với A-axis continuity (±360° wrap)
9. Compute total path length + estimated time
```

**Output:** ToolpathSet (vector of Toolpath, mỗi feature 1 Toolpath)

### Stage 2: CompensationStage

**Input:** ToolpathSet, FeatureList, ProcessParams, TubeProfile, ICurveOperations

**Process per toolpath:**
```
1. Skip engrave/mark (no compensation)
2. Kerf offset:
   - Remove closing point (nếu có)
   - Convert CLPoints → UV points
   - Compute local left normal tại mỗi point
   - Offset by kerf/2 along averaged normal
   - Write back to CLPoints
   - Re-add closing point
3. Lead-in:
   - Compute entry point + tangent
   - Determine pierce direction (CutSide: Auto/Inner/Outer)
   - Compute pierce point (entry + normal × leadLength)
   - Insert Pierce + LeadIn CLPoints trước cut path
4. Lead-out:
   - Skip cho end cuts
   - Trace overcut distance along path from cut start
   - Append LeadOut CLPoints
```

**Output:** CompensationOutput (compensated ToolpathSet)

### Stage 3: OrderingStage

**Input:** Compensated ToolpathSet, FeatureList, ProcessParams, MachineConfig, tubePerimeter

**Process:**
```
1. Build axial bins:
   - Group non-endcut features by axial proximity
   - Threshold: params.ordering.axialGroupThreshold (default 20mm)
   - Order bins: far from chuck first (descending X)

2. Within each bin — classify by priority:
   - EngraveMark → cut first (surface prep)
   - SmallHole → early (thermal, quick)
   - InnerFeature → before parent
   - MediumFeature → standard
   - LargeFeature → later
   - ClampZone → defer (near chuck)
   - EndCut → always last

3. Within each priority group — optimize:
   - NN with thermal: nearest neighbor considering distance + thermal penalty
   - 2-opt improvement: local search for shorter total travel
   - Max 100 iterations

4. Append end cuts at end

5. Validate & repair:
   - Check: child before parent (inner before outer)
   - Check: end cuts at end
   - Auto-fix if violated + log warning

6. Map order → output ToolpathSet

7. Insert Rapid points (G0) before each path

8. Set prevFeatureEndUV:
   - Feature i gets end position of feature i-1 as thermal reference
   - First feature: hasPrevFeatureEnd = false
```

**Output:** OrderingOutput (ordered ToolpathSet + warnings)

---

## 5. Post-Generate UI Updates

### Viewport updates

```
1. Clear previous toolpath display
2. Render per feature:
   - Cut segments: Red solid
   - Lead-in: Green solid
   - Lead-out: Orange solid
   - Rapid/Travel: Gray dashed (if display toggle ON)
3. Show start points: Cyan dots
4. Show sequence numbers: White text (if toggle ON)
5. Show direction arrows: Yellow triangles (if toggle ON)
```

### Feature Tree updates

```
Features re-ordered theo cutting sequence:
  ☑ 1. CircularHole ø8 (was #3) ← number = cutting order
  ☑ 2. CircularHole ø8 (was #1)
  ☑ 3. OvalHole 12×6 (was #2)
  ...
  ☑ 9. StraightEndCut (always last)
```

### Right Panel updates

```
Tab "Cutting" → show computed values:
  Computed start point: index 12 (Auto)
  Computed direction: CW
  Path length: 25.1mm
  Est. time: 0.75s
```

### Timeline updates

```
Total time updated: est 01:24
Feature segments marked on timeline
Animation ready to play
```

### Log output

```
14:32:01 ⚙ Generating toolpaths...
14:32:01 ● Stage 1/3: Toolpath — 9 features
14:32:01 ● Stage 2/3: Compensation — kerf 0.15mm, lead-in 3.0mm
14:32:01 ● Stage 3/3: Ordering — 2 bins, NN+2opt, thermal ON
14:32:01 ⚠ Repaired: child feature 7 moved before parent 6
14:32:02 ✓ Generated: 9 features, 892mm total, est 01:24
```

---

## 6. Error Handling

### Per-feature errors (non-fatal)

| Error | Handling | Log |
|-------|----------|-----|
| boundary2D empty | Skip feature | "⚠ Feature #N has no boundary — skipped" |
| Contour < 3 points | Skip feature | "⚠ Feature #N too few points — skipped" |
| Kerf offset self-intersection | Use original path | "⚠ Feature #N kerf offset failed — using original" |
| Start point all rejected | Use fallback (best score regardless) | "⚠ Feature #N all start points near corners — using best" |

### Pipeline-level errors (fatal)

| Error | Handling | UI |
|-------|----------|-----|
| No features enabled | Abort pipeline | "✗ No features to generate — enable at least one" |
| No features with valid geometry | Abort | "✗ All features have empty geometry" |
| Tube profile invalid | Abort | "✗ Invalid tube profile — check dimensions" |

### Warning aggregation

```
Nếu > 3 warnings cùng loại:
  "⚠ 5 features skipped (empty boundary) — check import"
thay vì log 5 dòng riêng lẻ.
```

---

## 7. Incremental Generate (Future Enhancement)

### Concept

Chỉ re-run stages cần thiết khi user thay đổi 1 thứ:

| User changes | Re-run |
|-------------|--------|
| Lead-in params | CompensationStage only (cho affected features) |
| Start point (manual) | ToolpathStage (1 feature) → Compensation → keep order |
| Ordering params | OrderingStage only |
| Kerf width | CompensationStage only |
| Cutting feedrate/power | Chỉ update CLPoint values (no re-run) |
| Tube profile | Full pipeline (everything depends on profile) |
| Feature enable/disable | Full pipeline |

### MVP: Full pipeline mỗi lần Generate

Incremental là optimization cho production — MVP luôn chạy full.

---

## 8. Generate Validation (Pre-flight Check)

Trước khi chạy pipeline, validate:

```
┌──────────────────────────────────────────────────┐
│ Pre-flight Check                                  │
│                                                  │
│ ✓ Tube profile defined (Round ø60)               │
│ ✓ Features loaded (9 features, 8 enabled)        │
│ ✓ Cutting params set (F2000, P80%)               │
│ ⚠ Lead-in not set for 3 features (will use None)│
│ ✓ Kerf compensation set (0.15mm)                 │
│                                                  │
│ Ready to generate.                               │
│                                                  │
└──────────────────────────────────────────────────┘
```

Nếu có critical issues → block generate + show chi tiết.
Nếu chỉ warnings → proceed + log warnings.
