{
  "decision_id": "qt-r5-g0-persistence-2026-11-13",
  "date": "2026-11-13",
  "status": "APPROVED",
  "approval": {
    "approved_by": "user",
    "approved_at": "2026-11-13",
    "evidence": "User explicitly replied: Duyệt G0 contract R5",
    "scope_limits": "Approves the R5 G0 engineering contract only; does not close G3/G4 or enable production output."
  },
  "scope": "R5 G0 machine-neutral persistence and output contract",
  "authority": [
    "docs/DECISIONS.md ADR-002",
    "docs/DECISIONS.md ADR-003",
    "docs/spec-qt-cam-workflow-integration.md",
    "docs/plans/qt-cam/25-r5-g0-persistence.md",
    "docs/reviews/qt-r5-persistence/PREFLIGHT.md"
  ],
  "contract": {
    "formatVersion": "2.0",
    "kinds": ["cam-project", "cam-job"],
    "units": {
      "length": "mm",
      "angle": "deg",
      "feedrate": "mm/min",
      "power": "W",
      "pierceTime": "ms",
      "estimatedTime": "s"
    },
    "project": "editable authoring source of truth; empty and stale states are valid",
    "job": "read-only Current/Checked/All snapshot of fresh complete results",
    "asset_policy": "embedded STEP/DXF bytes with digest; original path is provenance only",
    "identity": "ContourRef = partId + topologyEpoch + localId; row order is not identity",
    "transaction": "parse and validate temporary DTO before replace; QSaveFile atomic adapter with direct fallback disabled",
    "dirty": "contentRevision != savedRevision; Save alone updates savedRevision after matching token",
    "g4_fence": "RequiredCapabilityMissing until normal/arc/units/producers are accepted; no production output before then",
    "limits": {
      "encoded_file_bytes": 134217728,
      "decoded_asset_bytes": 33554432,
      "parts": 4096,
      "placements": 100000,
      "path_points": 1000000
    }
  },
  "non_goals": [
    "backward compatibility with draft format 1.x",
    "machine coordinates or G-code persistence",
    "hardware/network commands",
    "automatic pipeline execution",
    "claiming native TubeKit parity from the contract"
  ],
  "gates": {
    "G0": "APPROVED",
    "G3_persistence": "OPEN",
    "G4_production_job": "OPEN_REQUIRED_NORMAL_ARC_PRODUCERS",
    "dependency_nlohmann_json_3_12_0": "PINNED_OFFLINE"
  },
  "implementation_order": [
    "explicit G0 acceptance",
    "T03 value-only authoring foundation and RED-to-GREEN tests",
    "offline or separately authorized nlohmann/json dependency",
    "T04 strict codec and validation fixtures",
    "T05 atomic Qt Save/Open",
    "T06 read-only job preview with G4 guard",
    "T07/T08 final Qt and process QA"
  ],
  "approval_required": [
    "explicit technical acceptance of G0 contract",
    "separate authorization if dependency procurement is needed",
    "separate G4 decision for normal/arc/units/producers"
  ]
}
