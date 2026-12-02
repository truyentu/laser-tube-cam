"""Assemble the reviewed draft metadata and prepare-plan. Does not approve/freeze."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs/drafts/tubekit-manual-merge/R02'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

def write(name, text):
    path = D / name
    if path.exists():
        raise RuntimeError(f'One-shot output already exists: {name}')
    path.write_text(text.strip() + '\n', encoding='utf-8')

def dump(name, value):
    write(name, json.dumps(value, ensure_ascii=False, indent=2))

def main():
    qa = json.loads((D / 'qa-a03/QA.json').read_text(encoding='utf-8'))
    assert qa['status'] == 'PASS' and len(qa['checks']) == 116 and len(qa['captures']) == 20
    changed = {'already-merged', 'export-blocked', 'merged', 'part-context', 'redo'}
    visual = []
    for c in qa['captures']:
        p = ROOT / c['path']
        assert sha(p) == c['sha256']
        prior = D / 'qa-a02' / p.name
        equal = sha(p) == sha(prior)
        assert equal == (c['state'] not in changed)
        visual.append({'state': c['state'], 'path': 'qa-a03/' + p.name,
                       'sha256': sha(p), 'model_visual_inspection': 'OPENED_AND_INSPECTED',
                       'inspection': 'a03 opened directly' if not equal else 'exact bytes equal to opened a02 PNG',
                       'visual_status': 'PASS_SCOPED_TARGET_LAYOUT',
                       'cosmetic': 'ACCEPTED_COSMETIC: font and equivalent icons',
                       'native_parity': 'NOT_CLAIMED'})
    dump('VISUAL-QA.json', {'selected_baseline': 'VW-R01-P1',
         'viewport': [1366, 768], 'DPR': 1, 'images': visual,
         'fixes': ['Move guidance away from XYZ axes', 'Keep complete selected View menu',
                   'Make unavailable entry reasons reachable', 'Clear empty-result invalid selection',
                   'Retain original cutoff layer styling after Merge'],
         'limits': ['Native fixture and target fixture differ; full scene CONTEXT_MISMATCH',
                    'HTML schematic is not a CAD solver, Qt binding, Save/Open or export test',
                    'Positive native Merge and exact OEM contour counts not observed']})
    functions = []
    def function(i, title, trigger, inp, condition, result, cancel, effect, source):
        functions.append(dict(id=f'MM-{i:02}', title=title, trigger=trigger, input=inp,
            condition=condition, result=result, cancel=cancel, data_effect=effect, source=source,
            evidence='PROPOSED target UI; approved MP-01…06 technical semantics; native/manual facts separately cited'))
    function(1, 'Nest / Merge entry and availability', 'Nest → Merge ▾ → Manual merge',
        'Current ResultId, placement occurrences, fresh stamps; no implicit current/all scope',
        'Stopped/offline; Result fresh, unlocked, ≥2 placements; final producer eligibility checked before Merge',
        'Enter in-place range mode. Unrelated authoring controls disabled. Auto merge and optional layer override unavailable with reason.',
        'Unavailable entry gives reason; opening/closing menu does not alter selection/document.',
        'Session only until MM-03', 'Native03/04; manual70; MP-01')
    function(2, 'Contiguous placement range', 'Click first, then last body or occurrence chip; Ctrl/Shift extends',
        'Stable placement occurrence IDs in one stock order; all between endpoints included; reverse endpoints normalize',
        'Active captured Manual Merge session; camera interaction must not pick parts; ≥2 members for commit',
        'Separate blue range highlight/count. Third unmodified click starts a new anchor. Keep contour selection separately.',
        'Exit/Escape restores prior contour selection in current valid context; no model write. Already merged or ambiguous ends show inline reason.',
        'Session range only; no document dirty/revision/Craft change', 'Native05/06; manual70–71; MP-01/02')
    function(3, 'Guarded Merge commit', 'Right-click viewport → Merge',
        'Detached producer candidate: generation/content/Result/source stamps + ordered occurrence refs',
        'Producer validates supported Round/Rect axial cutoff geometry, contiguous fresh unlocked unmerged members; exact token rechecked at commit',
        'One atomic Result-owned group. Outer cutoffs ordinary; both actual interior end/start refs Pseudo; preserve gaps, geometry, source layers and quantities. Exit mode after success.',
        'Empty/single/invalid/stale/late/locked/busy: reason, no partial write. Repeated late confirmation cannot commit again; user exits or reopens.',
        'One content revision/dirty change, unchanged source/Craft revisions; existing controller persistence/export guards retained', 'Native07 shows command only; no positive native commit. Approved MP-01…04')
    function(4, 'Exit / Cancel and mode isolation', 'Exit in banner or context menu; Escape',
        'Prior contour selection + current captured context', 'Active mode or popup',
        'Escape closes popup first; next Escape exits. Restore prior contour selection; discard staged range/candidate; unlock UI.',
        'Context replacement clears transient state and never restores refs into a different project/context. Normal close/New/Open cannot commit.',
        'No authoring or disk effect', 'Native07/08 Exit; manual70; MP-03/05')
    function(5, 'Undo / Redo complete group', 'Stopped viewport context menu Undo/Redo; Ctrl+Z / Ctrl+Y',
        'Existing guarded DocumentController history; exact generation/revision and current filename handling',
        'No active range mode; history current and nonempty',
        'Atomic membership/Pseudo restore, cache refresh, one history action; unavailable action disabled; revisions follow existing R49 controller.',
        'Stale/busy/empty history rejects without partial changes; do not substitute fixture history for product implementation.',
        'Existing authored history; no source geometry regeneration or machine output', 'Manual71; R49 DocumentController undo/redo; MP-03')
    function(6, 'View consumption / persistence and output boundary',
        'After Merge: Select Pseudo; Advanced → Pseudo; project Save/Open; grouped Export',
        'Current Result-qualified refs; existing VW boolean/layer/size/Keep/Clear rules',
        'Validated current Merge groups; stale queries reject',
        'Pseudo consumers include only current group internal refs; repeated source P3 excluded. Ordinary cutoff disjoint. Existing strict Save/Open preserves real metadata; grouped output rejects visibly.',
        'View Cancel/error preserves model and selection; valid empty query clears. No query authors groups. Save/Open/export actual Qt QA remains required.',
        'Queries view-only; persistence uses approved result-merge/1.0 capability; export writes no grouped job',
        'Approved VW-01/02 and MP-04/05/06; R49 producer/consumer evidence (historical, not rerun here)')
    dump('FUNCTIONS-DRAFT.json', {'screen_id': 'TK-MERGE-014', 'functions': functions})
    write('SOURCE-STUDY.md', r'''
# Manual Merge source study — R02

2026-11-15 · source for MM-R02-P1 · NOT_REVIEWED target.

**MANUAL:** original `docs/raytools/TubeKit.pdf`, SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Physical and printed70/71: text read and both full PNGs opened.70 specifies disabling
other functions, first/last part range, Ctrl/Shift extension, third ordinary click
reset and right-click Execute Merge;71 specifies Manual Merge Undo/Redo. Source
manual permits moving merged parts; bounded MP currently rejects unsupported child
structural edits. Whole-group move remains separate.

**OBSERVED this continuation:** fresh fixed-executable GDI inventory returned TubeKit
PID19852/HWND134390, visible/nonminimized, rect(6,0,1370,726). Eight fresh PNGs01–08
were opened individually. Seven guarded inputs: split command/arrow → menu → Manual
merge → first body → last body → right-click → Exit. Native04 locks unrelated tools;
05 highlights first;06 highlights range;07 exposes Merge, checked Change cutoff
line layer, Exit, Zoom;08 exits and log says Cancel manual merging parts. No Merge
confirmation, source/Craft/Nest/save/export was invoked.03/04/05/06/07 are direct
state sources. Native01 final pretask hash6A2963… equals prior R49 baseline;08 differs
because the Cancel log changes. No native disk-byte invariance claim.

**Tool boundary:** current native initialization failed with `os error3`; one reset
and reinitialization failed identically. No native input occurred. The documented,
previously authorized exact-app GDI fallback supplied these observations. Each
action consumed one fresh inspected snapshot; capture sidecars and input receipts
are preserved in source/native. No security/provider/skills changes. User TubeKit
remains open; no TubeKit process was launched by this task.

**PROPOSED target:** bounded in-place viewport authoring mode inheriting VW-R01-P1;
compact Merge entry fits inside existing Nest group without shifting other groups.
Persistent instruction/Exit banner and occurrence chips adapt native hover hints.
After successful Merge, exit mode for direct View use. Original layers remain;
optional Change cutoff line layer is visible disabled with reason. Auto merge
visible disabled, separately scoped. These are target decisions pending review.

**APPROVED:** MP-01…06 Result-owned producer semantics and selected View shell;
no exact Manual Merge UI approval yet. **OPEN:** native positive Merge, actual OEM
classification/count/automatic strategies, exact edition/build equivalence and
Qt authoring acceptance. HTML schematic/counts use approved MP target policy,
not a recovered OEM algorithm.
''')
    write('SPEC.md', r'''
# Manual Merge — MM-R02-P1

**Status: PREPARED REVIEW CANDIDATE / NOT_REVIEWED.**
Screen TK-MERGE-014;20 states;6 complete UI/workflow contracts MM-01…06.
English en-US client1366×768, DPR1, eight project layers. User authorized completing
Manual Merge as the Nest dependency for View. This package requests exact new UI
approval before Qt binding; no product code/build/test run is represented here.

## Goal and boundaries

Expose the existing R49 real producer through ordinary user controls:
Nest → Merge → Manual merge → first/last placement → right-click Merge →
View Select Pseudo / Advanced Pseudo. Inherit VW-R01-P1 without moving group
boundaries/panels/columns/playback. MP-01…06 is technical authority and is unchanged.
Full Auto Merge, optional internal layer override, whole-group move, Machine,
Part correction and OEM numeric algorithm recovery are outside this narrow task.

## Chosen interaction and alternatives

Recommend the native-style in-place range mode: source70–71 and current native
04–07 directly support it; no modal hides the part context. A range-list dialog
would show identities but introduce a new workflow unlike the inspected source.
Full Auto/Manual strategy authoring expands beyond this View dependency. The old
R01 written dialog handoff is superseded as a proposal, never an approved baseline.

## Exact deliberate deltas

1. Add compact Merge dropdown below Nest inside its existing56px group. Keep every
other group at its exact selected geometry; Auto merge disabled with reason.
2. In-place banner names mode, first/last/range/count or rejection and Exit. Body
and bottom occurrence chips select the same contiguous range; first/last inclusive,
Ctrl/Shift extends; ordinary third click resets. No number-field dialog.
3. Disable unrelated controls while mode active. Separate blue placement range
from prior contour selection; Merge alone authors. Right-click Merge/Exit/Zoom.
Optional Change cutoff line layer retained disabled; no guessed layer remapping.
4. Commit exits mode, logs membership and exposes Result-qualified Pseudo to existing
Select/Advanced. Preserve actual source layer color; Pseudo has no invented special
layer. Context Undo/Redo restores group atomically; grouped export explicitly rejects.

Persistent banner/chips, after-commit exit, disabled optional layer override,
strict locked/eligibility checks and MP internal-ref policy are explicit adaptations.
No native positive Confirm was observed. All fixture numbers are demonstrations.

## Functions / ownership

See FUNCTIONS.json for complete MM-01…06. Only MM-03 and existing history/persistence
author data. Begin/pick/range/Exit and every View query are detached session state.
Production binding must call DocumentController prepareManualMerge/commitManualMerge;
do not reproduce this JavaScript fixture state as the engine or infer groups from
colors/proximity. Keep source topology/Craft, demand, used span/repeats/remnant.
If context changes, invalidate the detached session/token; never restore selection
to an unrelated context or accept a late input. Stale/lock/invalid failures are atomic.

## Review evidence and remaining acceptance

QA-a03:116 automated HTML checks PASS,20 final PNGs visually inspected (15 exact
hash matches to opened a02 images +5 opened a03). All groups/regions/Results columns
have exact DOM geometry equality against selected VW shell; see QA.json/INHERITANCE.
Text/control readability, state locks, guidance placement, original layer styling
and Pseudo consumer route checked. Fonts/equivalent icons ACCEPTED_COSMETIC.
Native and target fixtures differ: full scene CONTEXT_MISMATCH; no pixel parity claim.
Design approval is separate from actual final-binary Qt behavioral/visual acceptance,
strict Save/Open/Undo/export tests and native/OEM/full-workspace/hardware acceptance.

After exact decision: freeze this snapshot, bind UI, run focused real controller and
UI tests including body picking/Cancel/revision/stale, build final distinct binary,
exercise normal user Merge→Pseudo→Save/Open and open same-state Qt captures. Preserve
R49 evidence and all prior approved packages. Part correction stays deferred.
''')
    dump('CONTROL-MAP.json', {'status': 'PROPOSED_QT_MAPPING_NOT_BOUND',
         'selected_and_target_geometry': qa['geometry'],
         'mapping': [
             {'region': 'Nest / Merge', 'baseline': 'VW-R01-P1 Nest group; native03 Merge menu',
              'target': '#tool-merge / #mm-entry-menu', 'qt': 'RibbonToolbar.cpp / RibbonToolbarLayout.cpp; new named QAction/menu in existing Nest group'},
             {'region': 'range mode', 'target': '#mm-banner / #mm-pick-* / [data-mm-placement]',
              'qt': 'MainWindow new isolated range-session coordinator; Scene3DWidget placed-occurrence picking; existing placement strip'},
             {'region': 'Merge commit', 'target': '#mm-commit',
              'qt': 'DocumentController::prepareManualMerge/commitManualMerge; no new model algorithm'},
             {'region': 'Exit and rejection', 'target': '#mm-exit / #mm-exit-menu / Escape',
              'qt': 'Scoped input mode; restore selection only if generation/context still match; reason in existing message/banner'},
             {'region': 'Undo/Redo', 'target': '#mm-undo / #mm-redo',
              'qt': 'DocumentController::undo/redo and exact current history guards'},
             {'region': 'Pseudo consumers', 'target': 'Selected existing Select/Advanced shell; Pseudo checkbox active',
              'qt': 'Existing MainWindowView.cpp / ViewTools qualified predicates; no layout change'},
         ]})
    write('VISUAL-QA.md', '''
# Manual Merge R02 visual review

Final target: qa-a03,20 variants at1366×768/DPR1.116 checks PASS; zero browser
exceptions. Each final image was inspected:15 byte-identical to opened qa-a02,
5changed images directly reopened after final fixes. See VISUAL-QA.json for hashes.

Shell: all8 group bounds/order,296px library,27px layer strip,145px Results/Log,
playback bounds and Results headings exactly equal selected VW DOM geometry.
Visual inspection confirms inherited hierarchy; only documented Nest/mode deltas.
Native source03/04/05/06/07 and manual70/71 were opened. Source fixtures differ;
full native/target scene is CONTEXT_MISMATCH. Font/equivalent icons accepted cosmetic.

Fixed during review: guidance overlapped axes in a01; moved under banner in a02.
Restored complete View menu; empty Result stale selection removed; unavailable
reasons reachable from dropdown; source layers remain after Merge (final a03).
No control clipping, missing mode controls or shell group shifts found in final
scoped captures. HTML geometry is schematic; no Qt/product/OEM acceptance implied.
''')
    source_by_state = {'workspace':'01-before', 'merge-menu':'03-merge-menu',
        'mode-empty':'04-manual-mode', 'first-selected':'05-first-selected',
        'range-selected':'06-range-selected', 'context-menu':'07-context', 'cancel':'08-exit'}
    variants = []
    for c in qa['captures']:
        state = c['state']
        direct = state in source_by_state
        source = source_by_state.get(state, '07-context')
        variants.append({'id': 'MM-' + state, 'page': 'Manual Merge', 'state': state,
            'language': 'en-US', 'profile': 'Circle D100 · 3 occurrence fixture',
            'source': {'image': f'source/native/{source}.png',
                'page': 'source/manual/TK-MANUAL-pdf-070.png',
                'label': ('Native observed source state' if direct else 'CONTEXT ONLY — target guard/positive result proposed'),
                'note': 'Native1364×726; target1366×768. Different fixtures. Positive Merge/guard states follow approved MP target semantics, not native observed outcomes.'},
            'draft': {'html': 'prototype.html?fixture=result&mmstate=' + state,
                      'image': 'qa-a03/' + state + '.png'},
            'function_ids': [f'MM-{i:02}' for i in range(1,7)],
            'hotspots': [{'function_id': 'MM-01', 'rect': [799/1366,89/768,47/1366,20/768]},
                         {'function_id': 'MM-02', 'rect': [318/1366,509/768,999/1366,29/768]}]})
    data = {'schema_version': 1, 'screen_id': 'TK-MERGE-014',
        'title': 'Manual Merge · MM-R02-P1 · NOT_REVIEWED',
        'viewport': {'width': 1366, 'height': 768}, 'functions': functions, 'variants': variants,
        'data': [{'key':'Merge membership', 'origin':'Approved MP producer; HTML fixture only in this review',
                  'unit':'Result/placement/contour identities; geometry mm', 'ownership':'Result-owned, strict persistence'},
                 {'key':'Range / contour selection', 'origin':'current UI session', 'ownership':'detached; Cancel preserves authoring'}],
        'navigation': [{'from':'Nest / Manual merge', 'to':'View / Select Pseudo + Advanced', 'status':'DESIGN_PROPOSED; real producer and consumers R49 verified separately'}],
        'open_items': ['Exact design decision needed before Qt binding', 'Actual final-binary authoring and same-context Qt capture QA',
                       'Auto Merge and optional cutoff-layer override excluded', 'Positive native Merge / exact OEM algorithm unknown',
                       'Part correction deferred']}
    dump('REVIEW-DATA.json', data)
    names = ['SPEC.md','SOURCE-STUDY.md','CONTROL-MAP.json','INHERITANCE.json','VISUAL-QA.json','VISUAL-QA.md',
             'prototype.html','prototype.css','flow.css','ribbon.js','layers.css','viewport.js','viewport.css','view.js','view.css','manual-merge.js','manual-merge.css']
    paths = [D / n for n in names] + sorted((D / 'source').rglob('*')) + sorted((D / 'qa-a03').glob('*'))
    dump('PREPARE-PLAN.json', {'screen_id': 'TK-MERGE-014', 'baseline_id': 'MM-R02-P1',
         'name': 'Manual Merge · View dependency',
         'review_data': str((D / 'REVIEW-DATA.json').relative_to(ROOT)).replace('\\','/'),
         'sources': [{'id':'TubeKit-manual', 'path':'raytools/TubeKit.pdf', 'model':'TubeKit', 'revision':'edition/build match unknown'},
                     {'id':'VW-R01-P1', 'path':'approved/TK-VIEW-012/VW-R01-P1/BASELINE.json', 'model':'Selected target shell'}],
         'artifacts': [{'source': str(p.relative_to(ROOT)).replace('\\','/'), 'path': str(p.relative_to(D)).replace('\\','/')} for p in paths if p.is_file()]})
    print('Prepared metadata:20 variants /6 contracts /116 HTML checks; no approval recorded')

if __name__ == '__main__':
    main()
