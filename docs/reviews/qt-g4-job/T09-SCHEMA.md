# T09 typed cam-job transport

Authority: approved [G4 contract](G4-DRAFT.md), sections 2–7. This note describes
the implementation; it does not amend the approved contract or release Export.

`CamJobCodec.h` exposes `CamJobDocument`, `encodeCamJob`, `decodeCamJob` and
`io::validateCamJob`. Core types remain independent of JSON. Generic `decode`
dispatches `kind=cam-job` plus `jobSchema=1.0` to the distinct `CamJobDocument`
variant. Legacy flat `LtcpJob` remains experimental and uses its existing API.

The root requires `formatVersion=2.0`, `kind=cam-job`, `jobSchema=1.0`,
`frame=part-local-x-right-handed-v1`, `curveSpace=developed-xs-mm-v1`,
`normalLaw=stock-outward-v1`, `units`, `generator`, `capabilities` and `job`.
Only `extensions` is optional. Units are mm, deg, mm/min, W, ms and s for
length, angle, feedrate, power, pierceTime and estimatedTime respectively.
Generator engineSignature must equal the job producerSignature.

All four required capabilities must be present, unique and supported:

- `cam-job/chart-path-v1`
- `cam-job/surface-normal-v1`
- `cam-job/arc-chart-v1`
- `cam-job/placement-once-v1`

The job stores scope, projectId, layerRevision, producerSignature, referenced
layers, read-only sources, typed source paths and selected results. Sources carry
captured qualified contours, profile, revisions and Craft, plus source kind and
optional SHA256 sourceDigest. No editable recipe, embedded assets or original
source pathname is needed by the consumer. Results retain stock accounting,
placements, qualified order, input stamps and engine provenance. Optional layer
process suggestions retain null rather than receiving invented defaults.

Curves are tagged `line-chart` or `arc-chart`. Both have full start/end nodes:
chart xMm/sMm, normalLocal x/y/z and nullable face. Arcs also have center,
radiusMm and signed sweepDeg. Face tags are bottom/right/top/left; roles are
Cut/Engrave/LeadIn/LeadOut/MicrojointGap. Coordinates and sweep remain unwrapped;
the codec never fits arcs or interpolates stored endpoint normals. The consumer
evaluates the declared surface law and applies placement exactly once.

Required record fields are always present, including nullable optionals.
The shared strict reader rejects unknown fields and enum tags, coerced types,
non-finite values, missing fields and invalid integers. Optional vendor JSON
belongs at root extensions and is retained semantically. Validation rejects
duplicate identities, bad qualified references/order, stale stamps, unsupported
producers, invalid normal/face/arc geometry and complete path stock overflow.
Errors use `LtcpError` code and a JSON pointer to the field or owning collection;
a missing-field pointer names the required absent field.

Streaming SAX preflight runs before DOM allocation, charging encoded bytes,
depth, nodes, string/key overhead and decoded budget. It counts sources, source
paths, placements, segments and curve nodes across their collections. The default
caps remain 128 MiB encoded, 32 MiB decoded budget, 4096 parts, 100000 placements,
1000000 path budget, depth 64 and 1000000 JSON nodes. Path budget means the maximum
of aggregate curve nodes, segments and actual evaluated samples, not their sum.
The consumer's checked counting pass includes actual subdivisions, order and
repeats before output allocation. Per-repeat multiplication is checked by division
against the remaining budget. Repeats represent separate stocks.

Golden Current/All fixtures are under `tests/fixtures/ltcp/g4-*-job-v1.json`.
They were written independently of the encoder: a D50 round path at local x=10,
placement p1 at offset 302 with 90-degree rotation produces x=312 and +Z normal.
Repeats preserve those coordinates as separate stock instances. Tests also cover
actual DXF disk Open, analytic arcs, sharp Square/Rectangle faces and Engrave.
Project2 mappings and the legacy writer remain unchanged. Compatibility tests
exercise the current reader's refusal to decode typed jobs through `decodeJob`;
they do not execute the historical R43 reader binary.
