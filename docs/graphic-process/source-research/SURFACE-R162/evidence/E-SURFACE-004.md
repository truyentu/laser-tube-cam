# E-SURFACE-004

- Evidence ID: E-SURFACE-004
- Source ID: SRC-004
- PDF page or HTML locator: FlyCutCircleParamter/IsFlyByFace; FlyCutRectangleParameter/IsFlyByFace
- Printed page: N/A
- Figure/table: See Observation
- Evidence type: OBSERVED
- Extraction method: Read-only source extraction / direct guarded native screenshot
- Confidence: HIGH
- Status: VERIFIED
- Asset: ../../../../../debug_output/gp-surface-definition-r162-20261123/CONFIG-FLYCUT-READONLY.json

## Observation / Verbatim

Read-only persisted config has IsFlyByFace=true under Arc and Square recipe nodes. Arc Max200/SortType0/segmentfalse60/accuracy0.001; Square deviation0.1/segmentfalse60/IsSortByYfalse. These are recipe settings, not per-contour membership/FaceId. No config edit or live form readback in R162. Historical R161 live readbacks remain separate.
