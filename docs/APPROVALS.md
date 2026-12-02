# UI approval registry

Design approval is separate from implementation tests and hardware authorization.

## Engineering contract — G4

**APPROVED 2026-11-14:** [G4 technical decision](decisions/2026-11-14-qt-g4-job.md)
pins [the presented contract](reviews/qt-g4-job/G4-DRAFT.md), SHA256
`331A30D05AC25BF85B6438A188F43111432B4D598395E177FADA8BA2C1A6A911`.
Scope: sections2–7 and the required supported producer matrix, under G0's separate
technical gate. Historical draft wording remains unchanged. Producer/codec/QA and
production output stay gated; exact new UI delta review is still required before
T11 binding. This entry does not change the selected UI baselines below.

## Engineering contract ? View Pseudo MP-01?06

**APPROVED 2026-11-15:** [Decision](approval-decisions/2026-11-15-view-pseudo-mp-r01.json)
records user ?ok,ti?n h?nh? after the scope explanation/confirmation. Exact
[presented contract](reviews/qt-view/PSEUDO-MERGE-CONTRACT.md), SHA256
`0FC3E0EF61EE683D87972DCFBF982773A0EFDAEC1B4F50FFE73BC0CA5DEA196F`, is frozen byte-for-byte in
[MP-R01](approved/VIEW-PSEUDO-MP/MP-R01/BASELINE.json), manifest SHA256 `9783729203F01ECF6ADFA702B8D04917F3FB6EB78963767D6B26A6433DA4E7A4`.
Technical approval covers MP-01?06, bounded real Manual Merge membership/IO/Undo,
Pseudo Select/Advanced consumers and grouped Export rejection. It does not approve
a new Merge authoring UI, full Auto Merge, implementation or hardware acceptance.
New authoring UI needs an exact source-to-target package review before Qt binding.
VW-R01-P1 and six View contracts remain selected and unchanged.

<!-- INSPIRE_TABLE_START -->
| ID | Screen | UI | Functions | Active baseline |
| --- | --- | --- | --- | --- |
| TK-IMPORT-001 | Import parts · B02 R01 | APPROVED | APPROVED | TK-IMPORT-001-B02-R01-P1 |
| TK-PROFILES-002 | Standard profiles · B02 R01 | APPROVED | APPROVED | TK-PROFILES-002-B02-R01-P1 |
| TK-CRAFT-003 | B03 Craft · Starting Point / Lead / Compensation / Microjoint | APPROVED | APPROVED | TK-CRAFT-003-B03-R01-P1 |
| TK-NEST-004 | B04 Nest · R02 source-verified review | APPROVED | APPROVED | TK-NEST-004-B04-R02-P1 |
| TK-SORT-005 | B05 Sort / Simulation · R02 actual-app study | APPROVED | APPROVED | TK-SORT-005-B05-R02-P1 |
| TK-FILES-006 | B06 Files / Export · R02 actual-app study | APPROVED | APPROVED | TK-FILES-006-B06-R02-P1 |
| TK-MAIN-001 | B07 · Main / pending functions | APPROVED | APPROVED | TK-MAIN-001-B07-R01-P1 |
| TK-PART-001 | B07 · Circle / pending functions | APPROVED | APPROVED | TK-PART-001-B07-R01-P1 |
| TK-FLOW-007 | B07 · Integrated workflow | APPROVED | APPROVED | TK-FLOW-007-B07-R01-P1 |
| TK-LAYERS-008 | Settings / Layers V1 · SL-R02-P1 | APPROVED | APPROVED | TK-LAYERS-008-SL-R02-P1 |
| TK-REPORTS-009 | Reports V1 · RP-R01-P1 | APPROVED | APPROVED | TK-REPORTS-009-RP-R01-P1 |
| QT-G4-EXPORT-010 | G4 Export R01-P3 | APPROVED | APPROVED | G4-EXPORT-R01-P3 |
| QT-CRAFT-VIEWPORT-011 | Craft / Layer Viewport V1 · supported fixtures R02 | APPROVED | APPROVED | CV-R02-P1 |
| TK-VIEW-012 | View group ? Select / Display / View / Measure | APPROVED | APPROVED | VW-R01-P1 |
| TK-PART-CORRECTION-013 | Part correction · Section / Curve / Collision | NOT_REVIEWED | NOT_REVIEWED | — |
| TK-MERGE-014 | Manual Merge · View dependency | APPROVED | APPROVED | MM-R02-P2 |
| TK-ADD-DRAW-015 | Add part & Draw part (Smart Draw 100% TubeKit Alignment) | APPROVED | APPROVED | AD-R01-P1 |
<!-- INSPIRE_TABLE_END -->

<!-- APPROVAL_REGISTRY -->
```json
{
  "schema_version": 1,
  "baseline_format": "inspire-1",
  "authority": "APPROVALS.md",
  "approval_is_not_implementation_test": true,
  "screens": [
    {
      "id": "TK-IMPORT-001",
      "name": "Import parts · B02 R01",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-IMPORT-001-B02-R01-P1",
      "baseline": "approved/TK-IMPORT-001/B02-R01-P1/BASELINE.json",
      "manifest_sha256": "7E073EDDFC7CD83F17711E42A5849872E17032C333F1A20DA4EECFD46BC6BFF8",
      "approved_function_ids": [
        "TK-I01",
        "TK-I02",
        "TK-I03",
        "TK-I04",
        "TK-I05"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B02/review/IMPORT-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-PROFILES-002",
      "name": "Standard profiles · B02 R01",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-PROFILES-002-B02-R01-P1",
      "baseline": "approved/TK-PROFILES-002/B02-R01-P1/BASELINE.json",
      "manifest_sha256": "EEDF910F5999B68DD2A569A44901AFCB516DD1E108E9AB0E9E32D4088688A4B0",
      "approved_function_ids": [
        "TK-P21",
        "TK-P22",
        "TK-P23",
        "TK-P24",
        "TK-P25"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B02/review/PROFILES-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-CRAFT-003",
      "name": "B03 Craft · Starting Point / Lead / Compensation / Microjoint",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-CRAFT-003-B03-R01-P1",
      "baseline": "approved/TK-CRAFT-003/B03-R01-P1/BASELINE.json",
      "manifest_sha256": "1119F184563C663FBFC566EFC971889743625FAF026849BD8B3ADB305C0F0957",
      "approved_function_ids": [
        "TK-C01",
        "TK-C02",
        "TK-C03",
        "TK-C04",
        "TK-C05",
        "TK-C06",
        "TK-C07",
        "TK-C08",
        "TK-C09",
        "TK-C10"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B03/review/CRAFT-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-NEST-004",
      "name": "B04 Nest · R02 source-verified review",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-NEST-004-B04-R02-P1",
      "baseline": "approved/TK-NEST-004/B04-R02-P1/BASELINE.json",
      "manifest_sha256": "74C220F4C9876A5F86A7D2DF4A70370DF3DF22B91D34092E766D3C5C0D19CB77",
      "approved_function_ids": [
        "TK-N01",
        "TK-N02",
        "TK-N03",
        "TK-N04",
        "TK-N05",
        "TK-N06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B04/review/NEST-R02-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-SORT-005",
      "name": "B05 Sort / Simulation · R02 actual-app study",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-SORT-005-B05-R02-P1",
      "baseline": "approved/TK-SORT-005/B05-R02-P1/BASELINE.json",
      "manifest_sha256": "DA25513895ACA9560B3EB18E6AA3915E3605498C27D5B1A418D43C5AF28A9B27",
      "approved_function_ids": [
        "TK-S01",
        "TK-S02",
        "TK-S03",
        "TK-S04",
        "TK-S05"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B05/review/SORT-R02-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-FILES-006",
      "name": "B06 Files / Export · R02 actual-app study",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-FILES-006-B06-R02-P1",
      "baseline": "approved/TK-FILES-006/B06-R02-P1/BASELINE.json",
      "manifest_sha256": "FD79874B950F5F11096D21EB416D91B4FA06D05F496777E7A65228877216F539",
      "approved_function_ids": [
        "TK-E01",
        "TK-E02",
        "TK-E03",
        "TK-E04",
        "TK-E05"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B06/review/FILES-R02-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-MAIN-001",
      "name": "B07 · Main / pending functions",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-MAIN-001-B07-R01-P1",
      "baseline": "approved/TK-MAIN-001/B07-R01-P1/BASELINE.json",
      "manifest_sha256": "AF5BE421E7949E0DB157AAD694A544551743A7B045EFC3DC4169FDB44E6E59F4",
      "approved_function_ids": [
        "TK-F01",
        "TK-F05",
        "TK-F06",
        "TK-F07",
        "TK-F08",
        "TK-F09",
        "TK-F10",
        "TK-F11",
        "TK-F12"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B07/review/MAIN-B07-R01-P1/REVIEW.html",
      "draft_review": "APPROVED",
      "layout_scope": {
        "kind": "reviewed_variant_subset",
        "variant_ids": [
          "main-workspace",
          "main-part-context",
          "main-selected",
          "main-add-menu",
          "main-display-menu",
          "main-view-menu",
          "main-layer",
          "main-dirty",
          "main-notice"
        ],
        "states": [
          "workspace",
          "part-context",
          "selected",
          "add-menu",
          "display-menu",
          "view-menu",
          "layer",
          "dirty",
          "notice"
        ]
      },
      "excluded_layout_states": [
        "empty"
      ]
    },
    {
      "id": "TK-PART-001",
      "name": "B07 · Circle / pending functions",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-PART-001-B07-R01-P1",
      "baseline": "approved/TK-PART-001/B07-R01-P1/BASELINE.json",
      "manifest_sha256": "A06BBB02B0099910036560A5F6D7413B547771999DCADEC125553DC752095B37",
      "approved_function_ids": [
        "TK-F02",
        "TK-F03",
        "TK-F04",
        "TK-F13",
        "TK-F14"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B07/review/PART-B07-R01-P1/REVIEW.html",
      "draft_review": "APPROVED",
      "layout_scope": {
        "kind": "reviewed_variant_subset",
        "variant_ids": [
          "part-chooser",
          "part-diameter",
          "part-parameters",
          "part-diameter-error",
          "part-parameter-error",
          "part-circle-created"
        ],
        "states": [
          "chooser",
          "diameter",
          "parameters",
          "diameter-error",
          "parameter-error",
          "circle-created"
        ]
      }
    },
    {
      "id": "TK-FLOW-007",
      "name": "B07 · Integrated workflow",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-FLOW-007-B07-R01-P1",
      "baseline": "approved/TK-FLOW-007/B07-R01-P1/BASELINE.json",
      "manifest_sha256": "744BF74C2B8664AA2D768D6410D65458FF53A9591D357334BBD271DCBDF5A10B",
      "approved_function_ids": [
        "TK-W01",
        "TK-W02",
        "TK-W03",
        "TK-W04",
        "TK-W05",
        "TK-W06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/B07/review/FLOW-B07-R01-P1/REVIEW.html",
      "draft_review": "APPROVED",
      "layout_scope": {
        "kind": "reviewed_variant_subset",
        "variant_ids": [
          "flow-import-bridge",
          "flow-compensation",
          "flow-crafted",
          "flow-nested",
          "flow-craft-stale",
          "flow-locked-stale",
          "flow-locked-demand",
          "flow-retained",
          "flow-export-preview"
        ],
        "states": [
          "import-bridge",
          "compensation",
          "crafted",
          "nested",
          "craft-stale",
          "locked-stale",
          "locked-demand",
          "retained",
          "export-preview"
        ]
      }
    },
    {
      "id": "TK-LAYERS-008",
      "name": "Settings / Layers V1 · SL-R02-P1",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-LAYERS-008-SL-R02-P1",
      "baseline": "approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json",
      "manifest_sha256": "2266DB5FA5D11F031C61AE48F4723055C0325EC06C31E42077C1BF1220C0F010",
      "approved_function_ids": [
        "SL-01",
        "SL-02",
        "SL-03",
        "SL-04"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/settings-layers-v1/review/SL-R02-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-REPORTS-009",
      "name": "Reports V1 · RP-R01-P1",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "TK-REPORTS-009-RP-R01-P1",
      "baseline": "approved/TK-REPORTS-009/RP-R01-P1/BASELINE.json",
      "manifest_sha256": "FAE1520BD4F3DBDD25CB3A2B0939F9649E47D1CECDF87F340FDAC7B8A01952FB",
      "approved_function_ids": [
        "TK-R01",
        "TK-R02",
        "TK-R03",
        "TK-R04",
        "TK-R05",
        "TK-R06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit/reports-v1/review/RP-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "QT-G4-EXPORT-010",
      "name": "G4 Export R01-P3",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "G4-EXPORT-R01-P3",
      "baseline": "approved/QT-G4-EXPORT-010/G4-EXPORT-R01-P3/BASELINE.json",
      "manifest_sha256": "784F0A238A877A1544FF3802EE0A1A5B604C4F0E9E412BBBA5BFDBE4567D0DED",
      "approved_function_ids": [
        "G4-E01",
        "G4-E02",
        "G4-E03",
        "G4-E04",
        "G4-E05"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/qt-g4-export/review/G4-EXPORT-R01-P3/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "QT-CRAFT-VIEWPORT-011",
      "name": "Craft / Layer Viewport V1 · supported fixtures R02",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "CV-R02-P1",
      "baseline": "approved/QT-CRAFT-VIEWPORT-011/CV-R02-P1/BASELINE.json",
      "manifest_sha256": "9069E1A76657E2E26A344B999F1F8384CA57690BE0E20EADCDA917DF9F287FE5",
      "approved_function_ids": [
        "CV-01",
        "CV-02",
        "CV-03",
        "CV-04",
        "CV-05",
        "CV-06",
        "CV-07",
        "CV-08"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/qt-craft-viewport/R02/review/CV-R02-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-VIEW-012",
      "name": "View group ? Select / Display / View / Measure",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "VW-R01-P1",
      "baseline": "approved/TK-VIEW-012/VW-R01-P1/BASELINE.json",
      "manifest_sha256": "6F88A1B1DF4A6FA1911C66FFC13E35A9DEE1FC4D29FE663F26FDB9B53341C140",
      "approved_function_ids": [
        "VW-01",
        "VW-02",
        "VW-03",
        "VW-04",
        "VW-05",
        "VW-06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit-view/R01/review/VW-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-PART-CORRECTION-013",
      "name": "Part correction · Section / Curve / Collision",
      "layout": "NOT_REVIEWED",
      "functions": "NOT_REVIEWED",
      "draft": "drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html",
      "draft_review": "NOT_REVIEWED",
      "unreviewed_function_ids": [
        "PC-01",
        "PC-02",
        "PC-03",
        "PC-04",
        "PC-05",
        "PC-06",
        "PC-07",
        "PC-08",
        "PC-09",
        "PC-10",
        "PC-11",
        "PC-12",
        "PC-13",
        "PC-14"
      ]
    },
    {
      "id": "TK-MERGE-014",
      "name": "Manual Merge · View dependency",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "MM-R02-P2",
      "baseline": "approved/TK-MERGE-014/MM-R02-P2/BASELINE.json",
      "manifest_sha256": "AEC4202A4E350FCDE1F930CA37665F9BB1764AD1ECBD6225B6122FF0588247F9",
      "approved_function_ids": [
        "MM-01",
        "MM-02",
        "MM-03",
        "MM-04",
        "MM-05",
        "MM-06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html",
      "draft_review": "APPROVED"
    },
    {
      "id": "TK-ADD-DRAW-015",
      "name": "Add part & Draw part (Smart Draw 100% TubeKit Alignment)",
      "layout": "APPROVED",
      "functions": "APPROVED",
      "baseline_id": "AD-R01-P1",
      "baseline": "approved/TK-ADD-DRAW-015/AD-R01-P1/BASELINE.json",
      "manifest_sha256": "1258E8EAB5C253BC97D826F9C26CE3A36E7ADA5ABF905962E90BDB176959EF9B",
      "approved_function_ids": [
        "AD-01",
        "AD-02",
        "AD-03",
        "AD-04",
        "AD-05",
        "AD-06"
      ],
      "unreviewed_function_ids": [],
      "draft": "drafts/tubekit-add-draw/R01/review/AD-R01-P1/REVIEW.html",
      "draft_review": "APPROVED"
    }
  ],
  "history": [
    {
      "screen": "TK-MAIN-001",
      "baseline_id": "TK-MAIN-001-B01-R02-UI1",
      "date": "2026-11-09",
      "quote": "ok,duyệt UI R02 cơ bản nhưng R02 chưa cover hết toàn bộ UI đúng chứ ,tôi thấy còn rất nhiều function tiếp sau chưa có ?",
      "scope": "Basic visual layout only for states loaded, selected, add-menu; excludes empty, every function contract and all destination screens not included in these variants."
    },
    {
      "screen": "TK-PART-001",
      "baseline_id": "TK-PART-001-B01-R02-UI1",
      "date": "2026-11-09",
      "quote": "ok,duyệt UI R02 cơ bản nhưng R02 chưa cover hết toàn bộ UI đúng chứ ,tôi thấy còn rất nhiều function tiếp sau chưa có ?",
      "scope": "Basic visual layout only for states chooser, diameter, parameters; excludes diameter-error, parameter-error, every function contract and all destination screens not included in these variants."
    },
    {
      "screen": "TK-IMPORT-001",
      "baseline_id": "TK-IMPORT-001-B02-R01-P1",
      "date": "2026-11-09",
      "quote": "duyệt,Batch tiếp theo là **B03 Craft**, rồi Nest → Sort/Simulation → Files/Export.",
      "scope": "B02 R01-P1 as presented: 7 English visual variants and five target function contracts (TK-I01, TK-I02, TK-I03, TK-I04, TK-I05). Preserve SPEC proposals, source gaps, fixture/schematic-only demo and implementation dependencies; no OEM algorithm/validation, Qt/CAM implementation, hardware acceptance, R02 function approval or future batch/destination approval."
    },
    {
      "screen": "TK-PROFILES-002",
      "baseline_id": "TK-PROFILES-002-B02-R01-P1",
      "date": "2026-11-09",
      "quote": "duyệt,Batch tiếp theo là **B03 Craft**, rồi Nest → Sort/Simulation → Files/Export.",
      "scope": "B02 R01-P1 as presented: 12 English visual variants and five target function contracts (TK-P21, TK-P22, TK-P23, TK-P24, TK-P25). Preserve SPEC proposals, source gaps, fixture/schematic-only demo and implementation dependencies; no OEM algorithm/validation, Qt/CAM implementation, hardware acceptance, R02 function approval or future batch/destination approval."
    },
    {
      "screen": "TK-CRAFT-003",
      "baseline_id": "TK-CRAFT-003-B03-R01-P1",
      "date": "2026-11-09",
      "quote": "đồng ý duyệt, tiếp theo là **B04 Nest → B05 Sort/Simulation → B06 Files/Export**.",
      "scope": "B03 CRAFT-R01-P1 as presented: all18 English visual states and10 target function contracts TK-C01…TK-C10. Preserve SPEC source gaps, proposed ranges/errors/staging, fixed illustrative geometry and page-local metadata. No source/OEM validation, CAM solver/implementation, hardware acceptance, R02 function or B04/B05/B06 destination approval."
    },
    {
      "screen": "TK-NEST-004",
      "baseline_id": "TK-NEST-004-B04-R02-P1",
      "date": "2026-11-10",
      "quote": "approved B04 và tiếp tục,app tubekit vẫn đang ready",
      "scope": "B04 NEST-R02-P1 as presented: all 11 English states and 6 target function contracts TK-N01…TK-N06. Preserve SPEC limitations: schematic geometry and length-only fixture calculation, no production solver; native move/remove/rotation outcomes, general numeric ranges/errors, repeats>1 and multi-profile behavior remain OPEN. General replacement outside checked scope is PROPOSED. No OEM algorithm validation, Qt/CAM implementation, hardware acceptance, B01 R02 function approval, or B05/B06 destination approval."
    },
    {
      "screen": "TK-SORT-005",
      "baseline_id": "TK-SORT-005-B05-R02-P1",
      "date": "2026-11-10",
      "quote": "approved B05,next task là gì",
      "scope": "B05 SORT-R02-P1 as presented: all 10 English states and 5 target function contracts TK-S01…TK-S05. Preserve SPEC limitations and declared adaptations: fixed schematic geometry and natural-ID auto ordering, explicit Manual Finish/Cancel and remaining-ID rule, target 1/2/4x timer/ordinal marker, retained stopped percentage, proposed numeric validation/stale/edit guards. Native geometric Y/face optimization, full custom order/cancel semantics, exact speed multipliers/timing, slider drag and arbitrary paths/collision remain OPEN. No Qt/CAM implementation, solver or hardware acceptance, B01 function approval, or B06 Files/Export approval."
    },
    {
      "screen": "TK-FILES-006",
      "baseline_id": "TK-FILES-006-B06-R02-P1",
      "date": "2026-11-10",
      "quote": "ok,approved,chuyển sang next task là gì",
      "scope": "B06 FILES-R02-P1 as presented: all16 English states and5 target function contracts TK-E01…TK-E05. Preserve SPEC limitations and declared adaptations: proposed New/Open/Save dirty Save/Discard/Cancel, tab-only .review.json deep-copy snapshot, independent current/checked selection, explicit filename/unchecked/empty/stale validation and read-only .ltcp review summary. Native current/all EPF file paths/hashes/logs observed; proprietary payload/membership/round-trip and EEDF generation/reimport remain OPEN. Native project dirty workflow not established. No LTCP serializer/parser/disk output, Qt/CAM implementation, CAD/Craft geometry, solver/hardware acceptance or B01 function approval."
    },
    {
      "screen": "TK-MAIN-001",
      "baseline_id": "TK-MAIN-001-B07-R01-P1",
      "date": "2026-11-10",
      "quote": "ok,duyệt B07",
      "scope": "B07 MAIN-B07-R01-P1 as presented. Main9states workspace/part-context/selected/Add/Display/View/layer/dirty/notice and9 contracts TK-F01,F05…F12. Approves current-versus-checks/selection ownership, target single-click part activation, demand0..9999, view-only overlays/presets/layer, explicit New dirty Save/Discard/Cancel binding and declared deferred notices. Exact empty Main layout remains excluded/OPEN. All declared SPEC source/target adaptations remain effective: schematic geometry, static STEP fixture and Compensation metadata, tab-only snapshot lost on reload, readable .ltcp summary without file output. Approval is target layout/function design only; no full OEM parity, real CAD/Craft/Nest geometry/solver, LTCP serializer/parser/disk persistence, Qt/CAM implementation, machine or hardware acceptance. Prepared historical NOT_REVIEWED/PROPOSED wording is preserved; this decision and registry establish current scoped approval."
    },
    {
      "screen": "TK-PART-001",
      "baseline_id": "TK-PART-001-B07-R01-P1",
      "date": "2026-11-10",
      "quote": "ok,duyệt B07",
      "scope": "B07 PART-B07-R01-P1 as presented. Circle6states chooser/diameter/parameters/diameter-error/parameter-error/circle-created and5 contracts TK-F02,F03,F04,F13,F14. Approves Circle-only staged wizard/Back/Cancel/validation, append unique part/demand1, preserving prior library/results with stale invalidation and no automatic downstream stage. Other profile forms remain separate B02 scope; numeric/end geometry OEM parity remains OPEN. All declared SPEC source/target adaptations remain effective: schematic geometry, static STEP fixture and Compensation metadata, tab-only snapshot lost on reload, readable .ltcp summary without file output. Approval is target layout/function design only; no full OEM parity, real CAD/Craft/Nest geometry/solver, LTCP serializer/parser/disk persistence, Qt/CAM implementation, machine or hardware acceptance. Prepared historical NOT_REVIEWED/PROPOSED wording is preserved; this decision and registry establish current scoped approval."
    },
    {
      "screen": "TK-FLOW-007",
      "baseline_id": "TK-FLOW-007-B07-R01-P1",
      "date": "2026-11-10",
      "quote": "ok,duyệt B07",
      "scope": "B07 FLOW-B07-R01-P1 as presented. Workflow9states import-bridge/compensation/crafted/nested/craft-stale/locked-stale/locked-demand/retained/export-preview and6 contracts TK-W01…W06. Approves stable part/result/placement identity distinct from order; per-part Compensation metadata/revision; atomic locked excess-demand/stale-Craft Nest guards; extended snapshot including Craft/revisions/stock/order; explicit stages; current/checked/all export summary; append/Cancel across contexts. Integrated Simulation is result-only. All declared SPEC source/target adaptations remain effective: schematic geometry, static STEP fixture and Compensation metadata, tab-only snapshot lost on reload, readable .ltcp summary without file output. Approval is target layout/function design only; no full OEM parity, real CAD/Craft/Nest geometry/solver, LTCP serializer/parser/disk persistence, Qt/CAM implementation, machine or hardware acceptance. Prepared historical NOT_REVIEWED/PROPOSED wording is preserved; this decision and registry establish current scoped approval."
    },
    {
      "screen": "TK-LAYERS-008",
      "baseline_id": "TK-LAYERS-008-SL-R02-P1",
      "date": "2026-11-11",
      "quote": "ok,duyệt R02",
      "scope": "Exact presented SL-R02-P1 Settings/Layers V1 delta: all 17 included visual states and four complete target function contracts SL-01 through SL-04, English en-US client 1366x768/DPR1. Approves eight stable layers, protected L1 Default Cut/L8 Mark-Engrave intents, staged atomic catalogue Apply/Cancel, explicit current-part selected/all/filter contour assignment with counts and Mixed state, optional preview suggestions in mm/min/W/ms, metadata versus process revision/stale ownership, view-only swatches and the presented import/dirty/snapshot boundaries. B07 shell is inherited with only the SPEC/FIDELITY scoped deltas; B01-B07 selections and their full workflow contracts are unchanged. SL-empty is reviewed within this Settings/Layers package and does not retroactively approve the excluded B07 exact empty Main state. Supporting fixture commands/notices do not replace full approved B07 behavior. Shell PASS is scoped; different full fixtures remain CONTEXT_MISMATCH. Approval is target UI/function design only: native build/cardinality/editor/assignment/recipe/persistence parity, actual Qt screenshots/implementation, real engine/CAD/solver/preview capability, LTCP disk serializer/parser/round-trip, W versus percent adapter, technical G0/version/assets/normal/arc gates and machine/hardware acceptance remain open or separately gated as declared. R01 remains requires-revision evidence and is not an implementation authority. Historical NOT_REVIEWED/PROPOSED wording in the immutable prepared package and pinned source contracts is preserved; this decision, frozen BASELINE.json and the active registry establish the current scoped approval."
    },
    {
      "screen": "TK-REPORTS-009",
      "baseline_id": "TK-REPORTS-009-RP-R01-P1",
      "date": "2026-11-13",
      "quote": "ok,đồng ý",
      "scope": "Approve the presented RP-R01-P1 target UI: all 20 English review variants and six target contracts TK-R01 through TK-R06, including declared All-results read-only scope, Simple/Detailed sections, quantity/shared-stock/repeats/weighted accounting, empty/stale/busy/invalid guards, unknown-value display, source-list consolidation/totals, and visible deferred-control notices. Preserve SPEC/DATA-CONTRACT/DELTAS and all source/producer limitations. This target-design decision does not establish native empty/stale/repeats/source-change parity, pricing/formula validation, functioning editable templates/Excel/PDF/printing output, Qt implementation acceptance, geometric CAM/disk/codec or hardware acceptance. Existing approvals remain effective."
    },
    {
      "screen": "QT-G4-EXPORT-010",
      "baseline_id": "G4-EXPORT-R01-P3",
      "date": "2026-11-14",
      "quote": "Duyệt 9 states và 5 contracts, tiếp tục T11–T12",
      "scope": "Exact presented G4-EXPORT-R01-P3: nine modal layout states and complete five function contracts G4-E01 through G4-E05 at English1366x768/DPR1. Approves scoped machine-neutral Export .ltcp action left of retained Done/Cancel, staged immutable preview, native Windows Save As and destination/overwrite Cancel, active editable-project destination/alias rejection, atomic error/retry/exact receipt, pre-write context/reopen, busy/owner-safe late completion and one primary Export route without implicit Apply/Nest/Sort/legacy Generate. Existing Craft Apply/Cancel/no-op and B03/B06/B07/SL shell/workflow approvals remain unchanged. Native chooser illustration layout, static backdrop/CAD, fixture receipt/counters and real disk/Qt/engine/native/hardware acceptance are excluded or remain T11/T12 verification obligations. Fonts/equivalent icons ACCEPTED_COSMETIC. Historical PROPOSED/NOT_REVIEWED text in immutable snapshot remains unchanged; this decision, frozen baseline and registry establish scoped approval. User explicitly authorizes continuing T11 implementation and T12 final binary QA."
    },
    {
      "screen": "QT-CRAFT-VIEWPORT-011",
      "baseline_id": "CV-R01-P1",
      "date": "2026-11-14",
      "quote": "ok,duyệt,tiếp theo",
      "scope": "Exact presented CV-R01-P1 Craft/Layer Viewport V1: 17 visual states and eight complete CV-01 through CV-08 contracts at English en-US client 1366x768/DPR1. Approves the proposed current-part read-only overlay representation inheriting B07/SL shell: committed start marker, separate lead roles, raw-versus-compensated reference, beam-off gap indication, assigned-layer styling, stable selection, explicit authoring boundary and stale/context isolation. Fonts and equivalent icons remain ACCEPTED_COSMETIC. This is UI/function design approval only; native TubeKit numeric solver parity, picked tools, physical placed Result paths, OCCT/Qt implementation, same-context binary QA, engine, machine and hardware acceptance remain separate T03-T06 gates. Native nonzero Compensation Apply and exact OEM displacement remain OPEN as documented in T01."
    },
    {
      "screen": "QT-CRAFT-VIEWPORT-011",
      "baseline_id": "CV-R02-P1",
      "date": "2026-11-15",
      "quote": "ok,duyệt,tiếp theo",
      "scope": "Exact presented CV-R02-P1: 18 states and eight CV-01..08 contracts, English client 1366x768/DPR1. Selects the supported-fixture target inheriting CV-R01/B07/SL: F02-B actual two-contour DXF hole/L2 plus open mark/L8, independent F01 cutoffs/L1, actual F04 analytic DXF loops and one wrap transform, existing Microjoint dialog inline rejection with Apply/Cancel and error-dismissed retained scene. Existing Manual stock control restored in context. Font/equivalent icons ACCEPTED_COSMETIC. This is design/function target approval, not Qt implementation or M4 acceptance. Actual final-binary same-context comparison and rejected-Apply prior-valid-scene/revision/Cancel QA remain required. Picked tools, physical placed Result CAM, timing, native numeric solver parity and Machine/hardware remain outside V1."
    },
    {
      "screen": "TK-VIEW-012",
      "baseline_id": "VW-R01-P1",
      "date": "2026-11-15",
      "quote": "duyệt **UI và 6 contracts của VW-R01-P1** để  triển khai vào Qt",
      "scope": "Exact VW-R01-P1: 14 UI states and VW-01..06 contracts for Select/Advanced/Display/View/Measure/appearance. Preserve B07/SL-R02/CV-R02 shell, English and eight layers. Compact Select/View popups and staged Advanced are approved deltas. Target path-length Advanced semantics and X-axis camera adaptation approved as target policies, not OEM numeric facts. Implement with real qualified Part/Result selection, available geometry producers and model-space measurement; unavailable pseudo/similar/Section/localization/physical Result dependencies remain explicit. HTML fixtures do not establish Qt implementation, same-context visual, numerical, engine or hardware acceptance. User explicitly authorizes Qt implementation."
    },
    {
      "screen": "TK-MERGE-014",
      "baseline_id": "MM-R02-P2",
      "date": "2026-11-15",
      "quote": "ok,duyệt và triển khai Qt",
      "scope": "Exact presented MM-R02-P2:20 states and MM-01..06. Nest compact Merge dropdown, in-place first/last body/chip range, modifiers, guarded commit/Exit, history and View Pseudo consumers. Reuse approved MP producer and selected VW shell. Auto Merge and optional layer override unavailable. Source layer styling retained; font/equivalent icons accepted cosmetic. User authorizes Qt implementation; final-binary behavioral/visual, persistence/output verification and implementation acceptance remain separate. Part correction deferred; no hardware authorization."
    },
    {
      "screen": "TK-ADD-DRAW-015",
      "baseline_id": "AD-R01-P1",
      "date": "2026-11-25",
      "quote": "doongfo ý duyệt",
      "scope": "Exact presented AD-R01-P1: 22 English states and 6 target contracts AD-01..AD-06 at 1366x768/DPR1. Approves 100% TubeKit-aligned empty library 7-item sidebar, anchored + 7-item icon dropdown, unified 511x348/511x369 Standard/Wrap 3-step wizards (1-row 5-shape chooser, Wrap para incl. Nested hole recognition, Part para), and full-workspace Draw part (QAT 5 actions, Design/Generate part/Display ribbon, 2-column PropertyGrid with Type selector, 12 Main tube profiles, 5 Branch items incl. Create nested holes, Reverse cut, planar X/Y Array, 6 Sharp V-groove extrusion cut tools, Arc tube top & Cut, 8 View presets, Resource tree context menu, and part card re-edit). Inherited MM-R02-P2/VW-R01-P1/SL-R02-P1/B07 CAM shell unchanged. Fonts and semantically equivalent icons ACCEPTED_COSMETIC. ADR-001 4-axis normal-to-surface cutting boundary preserved; Add railing/Quick create/Stair dismantling sub-windows remain separate scopes; no hardware authorization. User authorizes freezing AD-R01-P1 and proceeding to Qt r57 implementation."
    }
  ],
  "updated": "2026-11-25"
}
```
