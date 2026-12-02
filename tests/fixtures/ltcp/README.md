# LTCP project codec fixtures

These are headless authoring/asset fixtures, not production jobs or proof that a
geometry engine can regenerate a project.

- `empty-project-v2.json`: deterministic editable empty envelope with the existing
  eight-layer catalogue. No derived or machine data.
- `triangle-cut.dxf`: ASCII three-LINE closed triangle from the existing
  `DxfImportTest.ImportTriangleOnCutLayer` input. It is embedded as source bytes
  for relocation/asset-binding tests.
- `straight-D50-t2-L200-X.step`: byte-for-byte copy of the existing immutable
  `docs/approved/TK-IMPORT-001/B02-R01-P1/fixtures/straight-D50-t2-L200-X.step`.
  The approved original is read-only and remains untouched.

Full tests construct independent source/Craft/stock/placement/stamp/order values,
embed the STEP/DXF bytes, encode/decode in memory, and compare the restored
authoring values. Hashes are recorded in `SHA256.json`; asset digest failure and
missing embedded source are separate negative cases. No original path is needed
to decode the bytes. Qt re-import/restart verification is a later gate.

G4 adds separate typed `cam-job`1.0 golden files:
`g4-current-job-v1.json` and `g4-multi-result-job-v1.json`. These were authored
independently of `encodeCamJob`. They exercise Current/All scope, qualified order,
two placements, two stock repeats, a D50 surface and outward endpoint normals.
The consumer oracle is local x10 + offset302 = x312, with +Y normal rotated
90 degrees to +Z. The multi-result fixture keeps repeat coordinates separate
per result/stock. They are codec/consumer fixtures, not production Export files.
See `docs/reviews/qt-g4-job/T09-SCHEMA.md` for the transport and limits.
