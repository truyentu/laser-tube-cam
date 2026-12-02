"""One-shot source/draft intake. Never use on prepared or approved artifacts."""
from pathlib import Path
import csv, hashlib, json, shutil

ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs/drafts/tubekit-part-correction/R01'
S = ROOT / 'docs/ui-reference/tubekit/PART-CORRECTION-R01-source'
B = ROOT / 'docs/approved/TK-VIEW-012/VW-R01-P1'
assert not D.exists(), 'Existing draft: edit deliberately; do not replay bootstrap'
D.mkdir(parents=True)
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
def write(p, value):
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(value, encoding='utf-8', newline='\n')
def js(p, obj): write(p, json.dumps(obj, ensure_ascii=False, indent=2)+'\n')
assets = ['prototype.css','flow.css','ribbon.js','layers.css','viewport.css','viewport.js','view.css','view.js']
for f in assets: shutil.copyfile(B/f, D/f)
h=(B/'prototype.html').read_text(encoding='utf-8')
h=h.replace('VIEW R01 · FIXTURE REVIEW','PART CORRECTION R01 · FIXTURE REVIEW')
h=h.replace('</head>','<link rel="stylesheet" href="part-correction.css"><script src="part-correction.js" defer></script></head>')
write(D/'prototype.html', h)
native = ROOT/'debug_output/part-correction-r01'
for p in native.iterdir():
    if p.is_file():
        dest=S/'native'/p.name; dest.parent.mkdir(exist_ok=True); shutil.copyfile(p,dest)
images=sorted((S/'native').glob('*.png'))
js(S/'OBSERVATIONS.json', {'date':'2026-11-15','transport':'Pillow.ImageGrab.screen, exact executable guarded input',
 'native_capture':'UNVERIFIED: first/retry capture timeout; one reset then init os error 3',
 'images':[{'path':str(p.relative_to(S)).replace('\\','/'),'sha256':sha(p),'model_visual_inspection':'OPENED in image-returning tool','sidecar':p.name+'.json'} for p in images],
 'baseline_equals_final':sha(native/'01-baseline.png')==sha(native/'40-final.png'),
 'limits':['No source correction Apply, geometry edit, Nest, Save or export','No native disk-byte invariance claim','Eligible irregular rotation, Mirror, quick special, break, placement and actual solver outcomes untested']})
page_notes={
51:'Section2.5 begins; R-corner fine adjustment ±3 mm; processing effect only, original drawing radius retained. Prior weld compensation figure is adjacent context.',
52:'Mirror across OEM yoz; section rotation menu with four entries; thumbnail edge-up and red path-start; re-rotation.',
53:'Rotation dialog: section selector, thumbnail, additional angle, CW/CCW, total angle, tips, Confirm/Cancel. Example orientation.',
54:'135-degree result; Draw text form font/text/height/layer/90-degree/disrupt, Confirm then position by mouse.',
55:'Wrapping and curve split modes exit by Escape/right click; merge max distance and path-only preserves segment layer/process.',
56:'Merged continuous path retains per-segment layer and intersection process; example, no inferred solver.',
57:'Break curves for angle/channel/I sections; long-hole split for OEM longitudinal Y with C common-edge.',
58:'Long-hole equal/max length, segment length and remainder tolerance; replace narrow rectangle by one line below maximum width.',
59:'Zero-radius rectangular four-cut special toolpath; Make curve independent described but absent in live eight-item menu.',
60:'Auto anti-collision: cutting head config, follow height, allowance, deviation distance, current/all section groups, Auto modify.',
61:'Manual contour-vector editor: head/follow/allowance, drag nodes, Shift-left add, Shift-right remove, detection/default, Confirm/Cancel.',
62:'Confirm required to retain manual vector edits; subsequent Nest section excluded.'}
pdf=ROOT/'docs/raytools/TubeKit.pdf'
js(S/'SURVEY_STATUS.json',{'schema_version':1,'survey_id':'PART-CORRECTION-R01','status':'COMPLETE',
 'scope':{'pages':list(range(51,63)),'section':'2.5 only; adjacent2.4/2.6 excluded'},
 'sources':[{'source_id':'SRC-TK-PC','path_or_url':'docs/raytools/TubeKit.pdf','resolved_path':str(pdf),'sha256':sha(pdf),'page_count':77,'revision':'UNKNOWN'}]})
write(S/'SOURCE_MANIFEST.md',f'''# Part correction sources

| Source ID | Title | Revision | SHA256 | Role |
| --- | --- | --- | --- | --- |
| SRC-TK-PC | RayTools TubeKit.pdf,77pages | UNKNOWN; manual/build match unverified | {sha(pdf)} | OEM manual physical/printed51–62, section2.5 |
| SRC-LIVE-PC | C:/RayToolSoftWare/TubeKit/TubeKit.exe, existing PID19852 | historical2.0.0.53437; About not rechecked | {sha(Path('C:/RayToolSoftWare/TubeKit/TubeKit.exe'))} | Live English UI |

Read source [study](SOURCE-STUDY.md), [ledger](COVERAGE_LEDGER.csv), [observations](OBSERVATIONS.json).
''')
columns=['source_id','unit_id','chapter','section','pdf_page','printed_page','batch_id','page_type','text_status','image_status','ocr_status','relevance','evidence_ids','review_status','reviewer','notes']
with (S/'COVERAGE_LEDGER.csv').open('w',newline='',encoding='utf-8') as f:
    w=csv.DictWriter(f,fieldnames=columns);w.writeheader()
    for n,note in page_notes.items():
        eid=f'E-PC-{n:03}'
        w.writerow(dict(zip(columns,['SRC-TK-PC',f'pdf-{n}', '2.5','Part correction',n,n,'R01','ui','READ','IMAGE_REVIEWED','NOT_USED','IN_SCOPE',eid,'REVIEWED','Codex',note])))
        write(S/'evidence'/f'{eid}.md', f'''# {eid}

- Source ID: SRC-TK-PC
- PDF page: {n}
- Printed page: {n}
- Evidence type: MANUAL
- Extraction method: PyMuPDF text and130DPI full-page render
- Confidence: HIGH
- Status: VERIFIED
- Asset: ../manual/TK-PC-MANUAL-pdf-{n:03}.png

## Observation

{note}

Text and full PNG opened. Original PDF unchanged. Example values are OEM examples, not target defaults or calculation validation.
''')
write(S/'SOURCE-STUDY.md',f'''# Part correction — source study R01

2026-11-15 Asia/Bangkok. User authorized manual/live survey→HTML/contracts review; no Qt implementation approval for this new scope.

## OBSERVED live

Existing user TubeKit PID19852 HWND134390, title EmpowerTubekit, executable pinned by manifest, visible/not minimized, outer bounds(6,0)-(1370,726),1364×726. Helper sidecars retain timestamps/foreground/hit/identity checks; sampled occlusion is not a per-pixel proof. Native first/retry failed capture, one reset failed initialization os error3. Native UNVERIFIED; existing exact-app GDI used without changing guards/security.

{len(images)} actual PNGs opened. Section menu02/06/37 has4entries: R corner adjust., Mirror, Rotate section, Re-rotate. Radius04 shows5mm; Cancel05. Rotate08 and Re-rotate39 reject current rectangle: “Please select an irregularly shaped section part that has not been sampled!” Prompt acknowledged, no edit. Live8-item Curve10/14/18/24: Quick set special toolpath, Draw text, Drawing wrapping line, Curve segment, Merge connecting line, Break up the curve, Split long hole, Replace as line. Make curve independent absent, despite manual59.

Text12 has font宋体, text文字, height20mm, layer1, Rotate90°, Disrupt text(when bridging), preview and Confirm/Cancel. Merge16: max distance0.1mm, Apply to selected graphic, path-only checked/preserves each segment layer/intersecting-hole process. Long20/21: Currently displayed selected ON, part list/Nest list OFF with Selected combos; Selected/all observed in first combo; equal parts(default)/max length; segment20mm, tolerance0.1mm; process-loss warning. Replace26: maximum width0.1mm, Confirm/Cancel.

Collision28/32 has2entries. Auto30: cutting head BC.BM03E.1002, follow1mm, allowance1mm, deviation20mm, Current/All section group and Auto correct; only Close used. Manual34: profile thumbnail/vectors/nodes and cutting head schematic, same head, follow/allowance1mm, drag/add/delete instructions, Interference detection/Restore default, Confirm/Cancel. One detection35 displayed “No interference”; this is a label for this fixture/head only, not independent collision or hardware acceptance. Cancel36. No nodes dragged, no Auto correct/Confirm edit executed.

Every new modal occluded main after menu input; helper recorded SENT then refused main after-capture. Fresh list selected exact modal, fresh capture recovered it without replay. Missing03/07/11/15/19/25/29/33/38 PNGs must not be counted as viewed.

## MANUAL

Physical/printed51–62 text and12full PNGs opened; E-PC-051…062, ledger and original PDF hash pinned. Scope section2.5 only;2.4 and2.6 excluded. Source OEM tube length isY; target normalized tube length+X mapping requires explicit contract. Rotation eligible live screen remains unobserved; manual53 is visual authority for its draft, not a live parity claim. Proprietary algorithms, tolerances beyond described examples, validation and edit persistence are OPEN.

## Final app / side effects

Final40 and initial01 are byte-identical PNGs ({sha(native/'40-final.png')}). Same rectangle80×80/R5/t2/L200, library quantities and3results, stopped/no selection/modal. This proves displayed invariance only; native serialized/disk invariance untested. No source create, correction Apply, Craft, Nest, Save/export, install or security change. User R46 preview unchanged; no agent-owned desktop process launched. Keep both user apps open.

## Target adaptation (PROPOSED)

Preserve selected VW-R01-P1 shell/CSS/ribbon and its eight layers/English; only Part correction menus/destinations/modes and minimal transaction feedback added. Diagram changes are local illustrative fixtures. Geometry/curve/vector producers and multi-layer path ownership require technical gates; HTML stages intent only. Existing design approvals remain effective. Fonts/equivalent icons ACCEPTED_COSMETIC under user2026-11-12 preference.
''')
write(S/'handoff/HANDOFF_TO_INSPIRE.md','''# Handoff to Inspire

Status: READY_FOR_INSPIRE, not approval. UI ID TK-PART-CORRECTION-013. Source SRC-TK-PC physical/printed51–62; rendered assets/evidence IDs in ledger. Native states and controls in SOURCE-STUDY/OBSERVATIONS. Known form/Cancel/detection labels OBSERVED; algorithms/valid commit behavior OPEN. Rotation dialog MANUAL53 only. All12manual images and available native PNGs opened. Target inherited shell authority VW-R01-P1, new scope pending.
''')
write(S/'QA_REPORT.md','''# Source QA

Text/full images51–62 reviewed; ledger12/12. Actual native images opened, counts in OBSERVATIONS. Run coverage/evidence validators before final handoff. COMPLETE is limited to bounded manual reading, not native behavior/implementation parity.
''')
contracts=[
('PC-01','R corner adjust.','Section → R corner adjust. → Confirm','Effective corner radius mm; rectangular profile; finite nonnegative R; |R−nominal R|≤3mm and valid wall/profile envelope','Processing correction only; nominal drawing dimensions remain unchanged','manual51; native04/05','Radius correction producer and effective-vs-nominal surface model'),
('PC-02','Mirror','Section → Mirror → Confirm','Current source part; target normalized reflection x→−x about yz then translate longitudinal bounds back to0…L; layers/process identities preserved','Mirror geometry including features/start/vector transforms once; retain demand; invalidate dependent results','manual52; native02 label only','Reflection/orientation/topology remapping and stable source identities'),
('PC-03','Rotate section / Re-rotate','Section → Rotate section or Re-rotate → Confirm','Eligible un-nested irregular section; explicit section selection; finite additional angle0…360deg; CW/CCW from+X looking toward origin; total normalized[0,360)','Rotate source around+X with selected edge facing+Z; Re-rotate reuses eligible section and opens additional angle. Not a camera action','manual52–54; native08/39 rejection','Irregular profile/edge selection, rotation model and OEM-axis adaptation; angle mapping is target policy'),
('PC-04','Draw text','Curve → Draw text → Confirm → place → Confirm','Font; nonempty Unicode text; positive height mm; one of8LayerIds;90° and disrupt flags; valid surface point','Stage wrapping-text geometry; cancel placement retains original; Confirm commits one operation','manual54; native12/13','Font outlines, wrapping/face mapping, text topology and surface picking'),
('PC-05','Drawing wrapping line','Curve → Drawing wrapping line → points → Finish','Two or more distinct finite model-space surface points, layer; no cross-context picks','Stage one open wrapping curve; Finish commits; Escape/right-click cancels uncommitted preview','manual55; native10 label only','Surface projection/UV seam policy and open-curve storage'),
('PC-06','Curve segment','Curve → Curve segment → select curve / split point → Finish','Supported selected curve and interior point; topology tolerance must come from geometry kernel policy','Split curve with new stable IDs and inherited layer/process on each fragment; preserve coverage/orientation','manual55; native10 label only','Curve splitting, provenance and stable identity migration'),
('PC-07','Merge connecting line','Curve → Merge connecting line → Confirm','Positive finite max distance mm; Selected/All current source curves; path-only defaultON','Merge compatible endpoint-connected chain; path-only preserves segment layer/intersection process; reject mixed-process merge when unchecked rather than drop metadata','manual55–56; native16/17','Multi-segment/multi-layer path representation; ambiguous branch handling; typed process ownership'),
('PC-08','Break up the curve','Curve → Break up the curve → Confirm','Current supported angle/channel/I-section cutoff; at least one eligible curve','Produce independent segments with inherited metadata; no-op if already independent','manual57; native10 label only','Profile-specific curve decomposition; basic round/rectangle rejected'),
('PC-09','Split long hole','Curve → Split long hole → Confirm','Currently displayed / part list / Nest list rows; Selected/all combos; equal parts/max length; positive segment length;0≤tolerance<length mm','Longitudinal+X segments; remainder below tolerance joins prior segment. Explicit process-loss acknowledgement required. V1 only current source scope; part/Nest rows visible disabled with reason until transaction/placement producers exist','manual57–58; native20/21/23','Long-hole recognition, C common-edge topology, exact equal/max policy and process remapping'),
('PC-10','Replace as line','Curve → Replace as line → Confirm','Selected eligible narrow rectangular holes; positive max width mm; strict width<threshold','Replace qualifying narrow holes by one open line; retain nonqualifying curves; match count0 is no-op','manual58; native26/27','Narrow-hole classifier, centerline extraction and open-curve model'),
('PC-11','Quick set special toolpath','Curve → Quick set special toolpath → Confirm','Supported nominal rectangular profile with radius0 and cutoff curves','Produce four-cut special path; reject R>0/unsupported profile; no generic success placeholder','manual59; native10 label only','Four-cut producer and lead/start semantics'),
('PC-12','Auto anti-collision','Collision → Auto anti-collision → Auto correct','Explicit available validated cutting-head geometry profile; finite follow>0, allowance≥0, deviation≥0 mm; current/all section groups','Atomic offline contour-vector correction for supported scope; never run motion; no head profile/solver means Auto correct disabled. V1 current group only; all-group dependency visible','manual60; native30/31','Head envelope geometry, collision engine, vector interpolation and section-group transactions'),
('PC-13','Manual modify contour vector','Collision → Manual modify contour vector → Confirm','Supported section/vector nodes, head profile, follow/allowance; drag; Shift-left add; Shift-right remove; Restore default staged','Edit normal/vector layer without changing nominal solid; detection bound to current draft/head/config; modifying any input invalidates detection; Confirm requires fresh valid result, never infer safe operation','manual61–62; native34/35/36','Editable normal-field model, interpolation, head envelope and interference detection'),
('PC-14','Atomic commit / context / dependencies','Any correction → Confirm / Finish / Auto correct','Stopped source context, producer available; capture project generation/content/Craft and exact target IDs; compare at commit','One changed commit increments content once, clears dependent CAM cache and marks affected retained Results stale; Craft revision advances only on explicit successful Craft. No automatic Craft/Nest/Sort/export; no-op/Cancel/error changes nothing. Locked affected Results block mutation until unlocked','PROPOSED target transaction policy; inherited controller/Craft rules','Geometry content ownership, undo transaction and per-result source dependencies')]
func=[]
for id,title,trigger,inp,result,src,dep in contracts:
    func.append({'id':id,'title':title,'trigger':trigger,'input':inp,'condition':'Offline CAM stopped; source Part context; capability/profile checked before action',
      'result':result,'cancel':'Cancel/×/Escape discards uncommitted draft; context/revision change rejects commit and preserves document. No silent partial commit. No-op preserves revisions/cache/results.',
      'data_effect':'Target design contract; HTML fixture stages local intent only. No CAD solver, disk or machine writes. Actual implementation requires producer validation.',
      'source':src,'evidence':'PROPOSED target adaptation; source form facts separately OBSERVED/MANUAL in dossier','open_dependency':dep})
js(D/'FUNCTIONS.json',func)
write(D/'FUNCTIONS.md','# Part correction —14 proposed contracts\n\n'+ '\n\n'.join(f"## {f['id']} · {f['title']}\n\n"+'\n\n'.join(f"**{k}:** {f[k]}" for k in ['trigger','input','condition','result','cancel','data_effect','source','open_dependency']) for f in func)+'\n')
write(D/'DESIGN.md','''# Part correction R01 — design proposed for review

## Scope and approach

User2026-11-15 approved proceeding with Part correction Inspire, not this design or Qt implementation. Recommended: preserve the selected workspace and reproduce complete menus/destination forms with explicit capability gates, followed by producer-by-producer Qt implementation after exact UI/contracts approval. Alternatives: menu-only pass is faster but leaves destinations unspecified; all solver implementation before UI review couples unapproved workflow with substantial engine work. Neither is selected.

Authority: registry → VW-R01-P1 shell; B07/SL-R02/CV-R02 inherited. Same1366×768/DPR1/en-US, eight layers. All shell CSS/ribbon copied byte-identically. Default Circle D50 remains selected-baseline context. Rectangle60×40 F03 is an inherited illustrative fixture; irregular thumbnail/text/vector previews are explicit new schematic content. No source image is presented as HTML output.

## UI deltas requiring this review

Three native-style menus: Section4, Curve8, Collision2, same ribbon positions. Small dialogs reproduce source proportions/heading/controls/footer. Rotation uses manual53 because eligible native state unobserved. Make curve independent is manual-only, absent in live menu; excluded from this revision, retained as gap. Target uses8layers instead of OEM10.

Mirror / Quick special / Break receive an explicit staged confirmation preview (new target adaptation instead of unobserved immediate source semantics). Wrapping/Curve segment/Text placement use a temporary viewport action strip with Finish/Cancel; uncommitted work cancels by Escape/right-click. These modes are schematic and require real model-space picking later.

Long-hole part list/Nest list rows remain present but disabled until batch/placed transactions; current Selected/all supported contract. Auto all section group likewise visible disabled in V1. Missing cutting-head profile disables correction/detection with a useful reason. OEM head name is not imported as a default. Manual editor keeps drag/add/remove/detection/default/Confirm/Cancel and two-column preview hierarchy. Fresh detection gate is required after every edit/config change. HTML demonstration result says Preview only; never safety clearance.

## State/data/commit rules

See PC-01…14 in FUNCTIONS.md. Nominal geometry, effective correction, curve topology, segmented process ownership and editable vector fields are separate. Every edit stages then commits one atomic operation; no-op/Cancel/error/revision-race changes nothing. Changed geometry invalidates derived CAM, marks affected retained Results stale, preserves unrelated rows/demand/locks/order, and blocks on affected locks. No automatic Craft/Nest/Sort/Export. Native OEM Y-axis versus normalized target+X requires explicit transforms, not a global relabel. Per-operation numeric restrictions are proposed target policy unless attributed to manual. Solver algorithms/interpolation/tolerances remain OPEN.

## Verification and handoff

Browser test matrix covers menus/forms, Cancel/invalid/no-selection/no-op, staged mode cancellation, stale token, context gates, locks, detection freshness and nominal-vs-effective radius. Actual PNGs must be opened against source/reference and clipping fixed before prepare. Immutable prepared package is the review authority, not mutable draft. UI approval, actual Qt capability, native parity, collision accuracy and hardware acceptance remain distinct. Fonts/equivalent icons ACCEPTED_COSMETIC by user2026-11-12; layout/workflow/clipped controls still block review readiness.
''')
write(D/'SPEC.md','''# PC-R01-P1 — Part correction UI/contracts

Status NOT_REVIEWED. Screen TK-PART-CORRECTION-013. Fourteen contracts PC-01…14 in FUNCTIONS.json; full included state list in REVIEW-DATA.json. Target English/en-US1366×768/DPR1, fixed8layers, inherited VW-R01-P1 shell. Read DESIGN.md for every intentional delta, source limitations and engine gates. Source dossier manual51–62 and native evidence is included. HTML demonstration stages local metadata and drawings, never executes a geometry/collision solver or writes a project. Review authorizes only the exact UI/contracts when explicitly accepted; no approval is inferred from this prepared snapshot.
''')
js(D/'BASELINE-INHERITANCE.json',{'selected':'TK-VIEW-012/VW-R01-P1','manifest_sha256':sha(B/'BASELINE.json'),
 'unchanged_assets':[{'path':f,'sha256':sha(D/f),'baseline_sha256':sha(B/f)} for f in assets],
 'reference_state':'workspace','reference_sha256':sha(B/'screens-r2/workspace.png')})
write(ROOT/'docs/plan-part-correction-inspire-r01.md','''# Part correction Inspire R01

Authorized2026-11-15 by “ok,tiến hành” following proposed manual/live→UI/contracts→review→Qt sequence. This is a design task, not an approved Qt Plan30.

- [x] Read current registry/status/capability and selected shell.
- [x] Read manual51–62 text/full images; survey live menu/forms/Cancel with guarded GDI.
- [ ] Draft inherited UI and14contracts with explicit source/target/engine gaps.
- [ ] Browser behavior/layout QA and inspect every selected PNG against references.
- [ ] Prepare immutable PC-R01-P1, verify package/links/baseline integrity, publish review entry.
- [ ] Synchronize CURRENT/status/capability and handoff.
- [ ] User decision on exact UI/contracts (future; never self-approve).
- [ ] Qt implementation plan/engine producer acceptance after that decision (future).
''')
print(json.dumps({'draft':str(D),'source':str(S),'native_images':len(images),'contracts':len(func)},indent=2))
