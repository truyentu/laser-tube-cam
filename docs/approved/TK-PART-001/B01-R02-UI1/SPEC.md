# TK-PART-001 — R02 basic UI layout scope

User decision 2026-11-09: “ok,duyệt UI R02 cơ bản nhưng R02 chưa cover hết toàn bộ UI đúng chứ ,tôi thấy còn rất nhiều function tiếp sau chưa có ?”

## Selected layout only

Included states: chooser, diameter, parameters. Variant IDs: part-chooser, part-diameter, part-parameters. English en-US, 1366 x 768. This package selects already-reviewed R02-P1 images; it introduces no changed UI pixels, HTML, CSS or JavaScript. Exact source/target image hashes and prototype bytes are checked against the reviewed original package. User approval concerns basic visual layout only.

Excluded/pending layouts: diameter-error, parameter-error; all unseen destination screens, all remaining profile parameter pages and the broader TubeKit UI. Exact empty source is missing; proposed error layouts are kept pending under the conservative interpretation of “UI R02 cơ bản”. Approval does not resolve those gaps.

## Function and implementation status

Every function contract in FUNCTIONS.json remains NOT_REVIEWED; approved_function_ids is empty. Contracts are included as unapproved context only. No acceptance of validation ranges, edited-value retention, selection gestures, source defaults, numeric keypad adaptation, calculations, CAD solver, files, export, hardware or Qt implementation follows from layout approval. The full live prototype retains unapproved states for traceability; only the variants explicitly listed above are selected layout authority. The approved viewer disables live demo mode.

## Provenance / existing constraints

Origin package: TK-PART-001-B01-R02-P1, preserved unchanged. ORIGIN-REVIEW_SNAPSHOT.json pins that original review; ORIGIN-SPEC.md is historical context, while this scoped SPEC and BASELINE.json define selected approval. Source dossier and original R02 verification reports remain included. Native popup 511 x 348 and main 1382 x 744 differ from target viewport. Fixed SVG does not compute geometry from numeric inputs. Source metadata paths describe original provenance. CAM/Machine separation, manual user steps, .ltcp primary output and existing ADR-002/003 remain effective.
