"""One-shot Plan28 T01 dossier + mutable T02 target; never edits frozen inputs."""
from pathlib import Path
import json, hashlib, shutil

ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs/drafts/qt-craft-viewport'
R = ROOT / 'docs/reviews/qt-craft-viewport'
S = ROOT / 'docs/ui-reference/tubekit/craft-viewport-v1-source'
RAW = ROOT / 'debug_output/craft-viewport-t01-20261114'
B = ROOT / 'docs/approved/TK-LAYERS-008/SL-R02-P1'
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def write(p, text):
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding='utf-8')
def js(p, obj): write(p, json.dumps(obj, indent=2, ensure_ascii=False)+'\n')

if (D/'prototype.html').exists(): raise SystemExit('Draft exists; inspect instead of replaying author script')
D.mkdir(parents=True, exist_ok=True)
S.mkdir(parents=True, exist_ok=True)
selected = [1,18,20,21,22,23,24,25,26,28,29,30,31,32,35,36,37,40,41,42,43,49]
evidence = []
for n in selected:
    p = next(RAW.glob(f'{n:02d}-*.png'))
    shutil.copy2(p,S/p.name); shutil.copy2(Path(str(p)+'.json'),S/(p.name+'.json'))
    side=json.loads(Path(str(p)+'.json').read_text())
    evidence.append({'image':p.name,'sha256':sha(p),'dimensions':side['image_size'],
                     'visually_opened':True,'sidecar':p.name+'.json','method':side['method']})
js(S/'OBSERVATIONS.json',{'date':'2026-11-14','classification':'OBSERVED bounded visual effects',
 'executable':'C:/RayToolSoftWare/TubeKit/TubeKit.exe','pid':19852,
 'fixture':{'profile':'Rectangle 80x80 R5','thickness_mm':2,'length_mm':200,'cutoffs':2,
 'ownership':'Agent-added unsaved part in user-owned instance; existing three parts/three Results retained'},
 'native_transport':'UNVERIFIED: sky initialize os error 3; one reset already exhausted',
 'fallback':'Pillow/GDI capture + guarded app-scoped input worked after user restored minimized window',
 'open':['D50 numeric entry: keypad foreign-hit refusal before digit input',
 'Nonzero native compensation not executed; use manual38',
 'Exact OEM gap count/width/lead geometry/start displacement not numerically verified',
 'Picked tools and exact source application build not checked'], 'images':evidence})
write(S/'SOURCE-STUDY.md','''# Plan28 T01 — targeted live TubeKit study

2026-11-14, Asia/Bangkok. OBSERVED through exact-app Pillow/GDI, not native CUA.
User restored the existing PID19852. Native initialization had failed with os
error3 before and after one reset; no repeated native attempts or security edits.
Raw before/after/action receipts: `debug_output/craft-viewport-t01-20261114/`.
Selected full images and original sidecars are copied here; hashes in
[OBSERVATIONS](OBSERVATIONS.json). Every selected PNG was actually opened.

## Fixture and preserved work

Initial user context: Circle D100 L100 demand3, Circle D100 L200 demand2,
Circle D80 L200 demand1; three pre-existing Results. Main1364x726, window at
(10,3); this is NOT the target1366x768 fixture. No user part/result was deleted,
saved, exported or intentionally edited. Added one separate in-memory standard
Rectangle80x80/R5/t2/L200 with demand1 and two cutoffs. This rounded profile is
source evidence ONLY, not a new G4-supported producer or the Qt D50 fixture.

Numeric D50 entry was attempted in the uncommitted wizard. The keypad lies partly
outside the window and digit click was refused: “Another window owns foreground
or action point”. No digit input reached it. Returned Back and used valid default
Square wizard values. No guard was removed or second transport invented.

## Observations and limits

| Topic | Viewed evidence | Established / remaining |
| --- | --- | --- |
| Batch Start |18,20–22|Selected/All and cutoff/hole flags visible; All + Angle0 Confirm logs command. White markers remain at same visible positions: actual displacement NOT established.|
| Lead |23–24|Line90deg/3mm independently in/out; All, cutoff/hole enabled. Confirm logs Set lead; white point shifts slightly near contour1. Exact trajectory/length/color remains OPEN.|
| Compensation |25–26|Value0, Auto/Shrink/Expand; Cancel closes, prior scene retained. Nonzero Apply NOT executed due numeric-input boundary. Manual38 is authority for raw white/compensated green.|
| Microjoint Count |28–30,36|All, Count5/width1mm/auto move start ON. Confirm logs Batch set microjoint. In wire view contour interruptions visible; exact count/physical width not extracted.|
| Selected Interval |37,40–43|Contour1 dotted + purple ordinal. Selected, Interval10mm/width1, move-start ON; Confirm logs command. After deselect, front contour has visibly denser gaps while rear retains earlier pattern. No full-library mutation inferred.|
| Display |31–36|Rendering ON, Serial ON, Path starting ON; processing path and highlight lead initially OFF. Enabling processing path adds a visible direction arrow. Turning rendering OFF makes gaps much easier to inspect. Highlight lead ON did not establish red native trajectories.|
| Final |49|No modal/pending action. Rendering restored ON, processing path OFF, highlight lead OFF, serial/start unchanged ON; no contour selected. New unsaved part retained.|

Two inputs returned an after-capture title mismatch (Standard part and Batch set
starting point). Fresh inventory/capture identified the actual modal; no click
was replayed. One keypad digit attempt was refused before input. Actions/receipts
distinguish these from successful input. No native transport, OEM numerical
solver, revision/no-op/persistence or hardware parity is claimed.

## Source → target decision

Enough bounded evidence exists to review the display adaptation. Use B07/SL
hierarchy, actual G4 role geometry, white entry marker, assigned-layer Cut/Engrave,
red separate LeadIn/Out and orange dashed beam-off gap. The exact lead-entry
meaning, red treatment and orange dashed indicator are PROPOSED adaptations.
Do not draw a cutting wire through a gap. Current-part cache readiness is
independent of recipe/playback readiness. Existing target Display labels/controls
remain; new OEM menu entries are evidence, not automatically added UI scope.
Picked/native nonzero compensation/solver details stay OPEN; this is the bounded
T01 exit allowed by Plan28, not “all native effects verified”.

Process: reused user TubeKit; no new desktop app/process launched. Leave it open
with its unsaved work. Do not delete the added part or close/discard user app.
''')

for name in ['prototype.css','flow.css','layers.css','ribbon.js']:
    shutil.copy2(B/name,D/name)
html=(B/'prototype.html').read_text(encoding='utf-8')
html=html.replace('<script src="model.js" defer></script>','').replace('<script src="app.js" defer></script>','<link rel="stylesheet" href="viewport.css"><script src="viewport.js" defer></script>')
html=html.replace('Settings / Layers V1 · R02','Craft / Layer Viewport · R01').replace('SETTINGS / LAYERS R02 · NOT REVIEWED','CRAFT VIEWPORT R01 · NOT REVIEWED')
html=html.replace('SCHEMATIC · REVIEW FIXTURES','PROJECTED REVIEW FIXTURE')
write(D/'prototype.html',html)
js(R/'INHERITANCE.json',{'unchanged_assets':[{'path':n,'source':str((B/n).relative_to(ROOT)).replace('\\','/'),'sha256':sha(D/n)} for n in ['prototype.css','flow.css','layers.css','ribbon.js']],
 'shell_source':str((B/'prototype.html').relative_to(ROOT)).replace('\\','/'),
 'html_delta':'Change title/review label; replace old schematic model/app scripts with scoped fixture presentation. Shell DOM and styles preserved.',
 'behavior_limit':'Only new overlay/view demo active. Existing dialogs/Craft authorship unchanged in product; harness simulates commit outcomes outside target screen.'})
print('Created T01 dossier and mutable T02 shell; no product changes')
