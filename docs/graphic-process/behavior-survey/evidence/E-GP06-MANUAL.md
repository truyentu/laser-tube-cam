# E-GP06-MANUAL

- Source ID: SRC-TK-APP
- PDF page or HTML locator: TubeKit2.0.0.53437 / GP-06 MANUAL /19-Nov2026
- Printed page: N/A; manual context43 §2.3.6
- Figure/table: actual main window and Conner form/picking state
- Evidence type: OBSERVED
- Extraction method: exact-app Pillow capture; native AX/set_value for numeric input
- Confidence: HIGH
- Status: VERIFIED
- Asset: ../../../../debug_output/gp06-corner-manual-20261119/53-multi-exit.png

## Observation

Manual enters first/second-point mode without a form; completed second pick commits cyan line immediately and resets first prompt. Esc after one point cancels incomplete pair; Esc after completed pair retains line. Two pairs in same session need two Undos: each removes last completed line only. Three completed pairs/three Undos. Invalid/cross-face/snapping/exact metric/disk OPEN.

[Full report](../../native-evidence/GP-06-corner-manual-20261119.md) /
[image/action hashes](../GP-06-CORNER-MANUAL-OBSERVATIONS-20261119.json).
