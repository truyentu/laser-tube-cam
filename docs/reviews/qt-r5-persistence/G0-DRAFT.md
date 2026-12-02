# R5 G0 — Persistence / Output contract draft

**Status:** `APPROVED`  
**Date:** 2026-11-13 (Asia/Bangkok)  
**Scope:** machine-neutral project persistence and job-output boundary for the existing Qt/CAM project.

This document is the reviewable engineering contract for R5. It does not approve a
new UI baseline, close the G4 producer gate, or enable production `.ltcp`, G-code,
machine coordinates, or hardware output. Existing approved UI packages and ADR-002/
ADR-003 remain unchanged.

## 1. Envelope and discriminator

Every file is UTF-8 JSON with one top-level object and these required fields:

```json
{
  "formatVersion": "2.0",
  "kind": "cam-project",
  "units": {
    "length": "mm",
    "angle": "deg",
    "feedrate": "mm/min",
    "power": "W",
    "pierceTime": "ms",
    "estimatedTime": "s"
  },
  "generator": {
    "name": "laser_asking-cam",
    "version": "0.1.0",
    "engineSignature": "declared-by-build"
  },
  "project": {"id": "project-1", "name": "Tube job", "notes": ""},
  "parts": [],
  "layers": [],
  "results": [],
  "assets": [],
  "resumeContext": null
}
```

`formatVersion` is exactly `2.0` for this contract. Version `1.x`, unknown
major versions, unknown `kind`, missing required capabilities, duplicate JSON
keys, and invalid required fields are rejected before any live document changes.
The two accepted kinds are:

| Kind | Meaning | Reader behavior |
| --- | --- | --- |
| `cam-project` | Editable authoring project, including empty or stale state | CAM Save/Open only; may be opened in the authoring UI |
| `cam-job` | Read-only ordered machine-neutral job snapshot | Job reader only; CAM may inspect it, but it is never promoted to a full editable project |

The empty `cam-project` above is valid. An empty `cam-job` is invalid because a
job must contain at least one complete, fresh selected result.

## 2. Types, units, limits, and validation

All IDs are non-empty UTF-8 strings. They are compared as exact strings and are
never converted through a floating-point number. JSON booleans, strings, and
fractional numbers are not coerced to integer fields. Every numeric value must be
finite and within the declared domain; negative lengths, angles outside the
documented representation, negative demand/repeats, and non-positive stock are
rejected with a JSON path.

The initial reader limits are hard validation limits and must be checked before
allocation:

| Limit | Maximum |
| --- | ---: |
| Encoded file | 128 MiB |
| Decoded asset bytes (aggregate) | 32 MiB |
| Parts | 4,096 |
| Placements | 100,000 |
| Path points (aggregate) | 1,000,000 |
| Nest/order/stale/asset reference collections | bounded by the same aggregate decoded allocation budget |

The codec returns a structured error `{code, path, message}`. UI displays a
short user-facing message and does not expose parser stacks or engine internals.
Optional extension data may be retained in an opaque extension map. Unknown
**required** capabilities are errors; optional extensions never silently change
the meaning of persisted core fields.

## 3. Persisted authoring ownership (`cam-project`)

The project payload is the source of truth for editable content:

- `project`: stable project ID, display name, notes, and metadata.
- `parts`: stable PartId, name, profile/end recipe, source recipe, demand,
  topology epoch, geometry/Craft revisions, contour inventory, per-contour Craft
  intent, and any captured provenance needed to restore the authoring state.
- `layers`: the fixed eight-layer catalogue and layer intent/metadata approved in
  Settings/Layers. Layer IDs are stable; row position is not identity.
- `results`: ResultId, compatible stock/profile key, stock length, gap, reserved
  tail, repeats, lock state, placements, committed order, captured input stamps,
  and explicit stale/validity reasons.
- `assets`: imported STEP/DXF bytes, digest, media type, original filename and
  import options. The original path is provenance only; it is never authority.
- `resumeContext`: optional current part/result/layer context. Invalid or missing
  IDs fall back to a documented neutral context and never change content.

`ContourRef` identity is `(partId, topologyEpoch, localId)`. Reordering rows does
not change it. A topology rebuild increments the epoch and invalidates old
bindings, Craft intent, and order references; the reader must not rebind an old
integer/local ID merely because it is numerically equal.

The following are **transient** and must not be persisted as authoring authority:
QObject/HWND/PID, Qt selection or checkbox state, camera/overlay state, playback
position, busy flags, worker request IDs, process-local `shapeHandle`, absolute
path authority, machine axes, G-code, or any hardware/network command. Restored
runtime caches are optional and are fresh only when their full input stamp and
engine signature match; otherwise authoring data is retained and the cache is
marked stale.

## 4. Dirty, generation, and stale contract

- `contentRevision` increments only after a committed content change.
- `savedRevision` changes only after a successful atomic project Save whose
  captured generation/revision token still matches the live document.
- `isDirty` is exactly `contentRevision != savedRevision`.
- `generation` is runtime-only and increments on New/Open; it is checked on
  asynchronous completion to discard late work. It must not wrap.
- Prepare, Generate, Craft preview, Nest preview, Sort preview, playback, and
  Job Export never implicitly clean the project.
- Save does not clear stale reasons.

Stale reasons are explicit and additive: `DemandChanged`, `CraftChanged`,
`GeometryChanged`, `PlacementChanged`, `EngineMismatch`, and `MissingSource`.
Invalid or missing source assets fail Open before replacement unless a future,
explicit recovery mode is introduced; recovery may not claim a fresh document.

## 5. `cam-job` scope and output boundary

The job snapshot is read-only and records exactly one export scope:
`Current`, `Checked`, or `All`. It contains the selected result IDs, source
Part/Craft/layer provenance, stock repeat multiplicity, part-local pre-kinematic
paths, and placement/order references. It contains no mutable authoring assets,
shape handles, machine axes, or G-code.

Scope rules are deterministic:

| Situation | Required result |
| --- | --- |
| `Current` with no current result | `NoCurrentResult`; no bytes written |
| `Checked` with zero checked results | `NoCheckedResults`; no bytes written |
| Any scope with an empty result set | `EmptyResults`; no bytes written |
| Any selected result stale/invalid/missing source | `StaleResults` or `MissingSource`; no bytes written |
| Valid scope with all selected results fresh and complete | Read-only DTO/preview may be built; production write still requires G4 |

Each placement offset is applied exactly once when a consumer materializes the
part-local path. Encoding itself does not run Kinematics or PostProcess. The
existing export-preview UI may show a DTO and provenance without changing the
document, dirty marker, selection, or saved revision.

## 6. G4 capability fence

The current `CLPoint` model has linear `x/a` samples and no normal or arc
representation. Therefore production job validation must return
`RequiredCapabilityMissing` until all of the following are accepted with tests:

1. normal semantics, units, and coordinate frame;
2. arc representation, sweep, seam, and lossless round-trip behavior;
3. producer coverage for the supported geometry/process layers; and
4. explicit units/power semantics (including whether power is W or another
   machine-domain unit).

Fixture parsing/round-trip tests may be developed behind this fence. They must
not be reported as production output acceptance and must not enable `.ltcp`,
G-code, machine coordinates, or hardware commands.

## 7. Save/Open transaction and atomicity

The codec parses and validates a complete temporary DTO before replacing the live
document. Open of an invalid file, missing asset, canceled dialog, or failed Save
leaves the existing project, results, order, transient context, dirty marker, and
pending destination unchanged. A pending New/Open intent is cleared on Cancel or
failure; Save success is the only path that advances it.

The Qt adapter uses an injected atomic store backed by `QSaveFile` with direct
write fallback disabled. It checks the complete write and commit result. The old
file remains untouched on write/commit failure. This contract claims atomic
whole-file replacement, not universal crash/power-loss durability.

## 8. Review status and explicit open gates

This contract is now `APPROVED` for the R5 engineering scope because the user
explicitly accepted it on 2026-11-13. The approval covers the envelope, ownership,
scope guards, asset policy, atomic transaction, and the G4 fence. It does not:

- no production codec is enabled yet;
- no production `.ltcp`, G-code, machine-coordinate, or hardware output is
  created;
- T03 value-only authoring model tests and implementation may proceed, while
  T04/T05 remain gated on an offline/authorized `nlohmann/json 3.12.0` dependency;
- nlohmann/json remains the selected dependency; RapidJSON is not a substitute.

The remaining technical gates are the dependency availability, normal/arc
producer design, full asset fixtures, and final Qt visual/workflow verification.
