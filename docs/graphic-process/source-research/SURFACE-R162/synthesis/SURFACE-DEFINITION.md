# Surface — what the sources now support

| Claim | Classification / evidence | Practical limit |
|---|---|---|
| “Face” can mean a machining/sorting region of the tube; special round-tube use may treat a small angular region as one face | MANUAL [E001](../evidence/E-SURFACE-001.md), physical/printed72 | No exact region classifier, angular width or topology rule |
| Sort by face prioritizes same-face graphics within each length segment; within a face increasing Y and clockwise; face changes reduce rotations and use S travel | MANUAL [E001](../evidence/E-SURFACE-001.md) | Sort command documentation; not automatic proof of every Flycut rule |
| Historical by-face Flycut results are sorted by face | MANUAL OEM release1.0.0.39284 [E002](../evidence/E-SURFACE-002.md) | Current2.0.0.53437 ON/OFF differences still require observation |
| Current resource calls 分面飞切 “Flycut by surface”; persisted Arc/Square recipes use IsFlyByFace | OEM resource [E003](../evidence/E-SURFACE-003.md), read-only config [E004](../evidence/E-SURFACE-004.md) | A flag is not per-contour membership |
| Native app offers selection by up/bottom/left/right plane | OBSERVED [E005](../evidence/E-SURFACE-005.md) | Mapping not exercised; equivalence to Flycut face classifier unproven |
| Flat oval tube is a historical by-face Flycut profile lead | MANUAL release [E010](../evidence/E-SURFACE-010.md) | Not current native eligibility; no new fixture qualified |

**INFERRED:** order across several independently successful Flycut groups on different faces is a stronger next discriminator than group count alone. A null group-count contrast does not establish that the checkbox is ineffective. Conversely, the historical sort linkage does not establish that it never changes group membership.

**OPEN:** exact current meaning of Surface ON versus OFF; seam/corner membership; multiple-group ordering/segment interaction; per-contour native membership property; runtime binding of the candidate same-surface explanatory string and generic property label.

Do not equate this face concept with a single OpenCascade TopoDS_Face or infer an algorithm from it. No public current-build FaceId API/property was verified. Import “分面切割” is a different special-toolpath context ([E009](../evidence/E-SURFACE-009.md)). Flycut pages44–46 give qualitative eligibility but no Surface definition ([E006](../evidence/E-SURFACE-006.md), [E007](../evidence/E-SURFACE-007.md), [E008](../evidence/E-SURFACE-008.md)).

Next source-supported observation: on an existing suitable source, use one native face selector at a time, record selected contour IDs against2D face regions, Deselect between probes, and restore initial selection. Only after mapping, assess whether existing holes can form at least two independently successful groups on different faces with competing face-major versus longitudinal/interleaved order predictions. Record processing order/route/serials, group membership and geometry/history separately. Reuse existing fixtures first; no additional fixture is justified yet. Keep old R5 exceptions/four-face belt and seam-adjacent arrays out of the replay queue.
