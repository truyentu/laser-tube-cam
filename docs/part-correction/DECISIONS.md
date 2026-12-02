# Part correction execution decisions

## PC-R01-SCOPE-001 - Function-only parity track

- Date: 2026-11-15, Asia/Bangkok
- Decision: focus the execution track exclusively on TubeKit Part correction
  functions PC-01 through PC-14 (Section, Curve and Collision).
- Included: controlled native behavior evidence, focused algorithm research,
  offline geometry/topology/toolpath/collision producers, TDD and persistence
  verification for those functions.
- Excluded: View, Craft, Nest, Sort, Export, Settings/Layers and Machine/CNC
  behavior unless a completed Part correction function has a direct dependency
  that must be measured and documented.
- Safety: no motion, CNC, machine or hardware command; TubeKit experiments use
  offline/scratch fixtures and preserve the retained user context.
- Authority: this is an execution-scope decision. It does not change the
  `NOT_REVIEWED` approval status of PC-R01 in `docs/APPROVALS.md` and does not
  modify prepared/approved Inspire bytes.

## PC-R01-SCOPE-002 - Ordered execution

- E1 native behavior matrix comes before producer coding.
- PC-10 Replace as line is the first pilot producer, followed by PC-02, PC-01
  and PC-03; topology, surface/special path and collision follow their roadmap
  gates.
- One function is active at a time and must leave evidence/status before the
  next function starts.

## PC-R01-SCOPE-003 — Preliminary OCCT feasibility before more native survey

- Date: 2026-11-18, Asia/Bangkok.
- User steering: khảo sát OpenCascade sơ bộ, tìm API/hàm phù hợp để kiểm tính
  khả thi tái hiện Part correction trước khi tiếp tục khảo sát TubeKit thêm.
- Scope: read installed version/source, official version-matched APIs/examples,
  map13 function cards, identify application logic, risks and minimal probe
  proposals. Existing E1 gaps may stay OPEN during this library review.
- This permits preliminary engineering research now; SCOPE-002's ordering
  before producer coding remains. No new implementation/PoC design approved.
- Evidence: [OCCT7.9 feasibility](research/OCCT-PRELIMINARY-FEASIBILITY-20261118.md).
- Native coverage, Qt-G07/missing producers, UI target NOT_REVIEWED, approved
  packages and hardware scope are unchanged.

## PC-R01-SCOPE-004 — Survey other TubeKit groups before PoC

- Date: 2026-11-19, Asia/Bangkok.
- User clarified that preliminary feasibility should allow continued survey
  of other TubeKit functions; many groups still need behavior work.
- Supersedes the proposed immediate PC-10 PoC next step, not the PC-10 native
  findings or OCCT source/API assessment. F01/F02/F03 probes are DEFERRED.
- Continue behavior survey across CAM groups. Next inventory: Graphic Process;
  Special Process/advanced authoring follow as proposed in the
  [survey sequence](../plans/2026-11-19-tubekit-behavior-survey-sequence.md).
- This broadens the survey-only scope of SCOPE-001. Implementation order in
  SCOPE-002 is retained for the later implementation phase, not a survey gate.
- PC-06/12 native gaps remain OPEN; no implicit full-survey/algorithm/producer/
  UI approval. No Machine/CNC/hardware scope expansion.
