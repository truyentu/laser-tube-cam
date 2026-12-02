"""Create a new, supported-fixture review revision; never edit approved bytes."""
from pathlib import Path
import hashlib
import json
import shutil
import sys

ROOT = Path(__file__).resolve().parents[1]
B = ROOT / 'docs/approved/QT-CRAFT-VIEWPORT-011/CV-R01-P1'
D = ROOT / 'docs/drafts/qt-craft-viewport/R02'
if D.exists() and '--resume-authoring' not in sys.argv:
    raise SystemExit('R02 exists: inspect it; do not replay authoring')
if (D/'PREPARE.json').exists() or (D/'REVIEW_SNAPSHOT.json').exists():
    raise SystemExit('Prepared revision is immutable')
D.mkdir(parents=True, exist_ok=True)

def write(name, value):
    p = D / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(value if isinstance(value, str) else json.dumps(value, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest().upper()

for name in ['prototype.html','prototype.css','flow.css','layers.css','ribbon.js','viewport.css','viewport.js','workflow-demo.html']:
    shutil.copy2(B/name, D/name)
shutil.copytree(B/'source', D/'source', dirs_exist_ok=True)
html = (D/'prototype.html').read_text(encoding='utf-8').replace('R01','R02')
write('prototype.html', html)
js = (D/'viewport.js').read_text(encoding='utf-8')
js = js.replace("'F02'", "'F02-B'")
js = js.replace("error:'F02-B'", "error:'F02-B','error-dismissed':'F02-B'")
js = js.replace("selected:stateId==='layers'?['c3']:[]", "selected:stateId==='layers'?['c1']:[]")
js = js.replace("stateId==='error'?'Apply rejected — unsupported contour. Previous committed paths retained.':''", "''")
js = js.replace("let draft=null;", "let draft=null, errorOpen=stateId==='error';")
old = " if(['F02-B','F04'].includes(s.fixture))result.push({id:'c3',kind:'hole',layer:2},{id:'c4',kind:'mark',layer:8});"
new = """ if(s.fixture==='F02-B')return [{id:'c1',kind:'hole',layer:2},{id:'c2',kind:'mark',layer:8}];
 if(s.fixture==='F04')return [{id:'c1',kind:'analytic-loop',layer:2},{id:'c2',kind:'analytic-circle',layer:2}];"""
assert old in js
js = js.replace(old, new)
js = js.replace("name:s.fixture==='F04'?'Accepted transformed source':'Circle D50'", "name:s.fixture==='F04'?'g4-line-arc-circle':s.fixture==='F02-B'?'cv-hole-mark':'Circle D50'")
js = js.replace(" if(c.kind==='hole')return", """ if(c.kind==='analytic-circle')return [60+4*Math.cos(t*2*Math.PI),30+4*Math.sin(t*2*Math.PI)];
 if(c.kind==='analytic-loop'){
  if(t<=1/3){const a=t*3*Math.PI/2;return [20+5*Math.cos(a),30+5*Math.sin(a)];}
  if(t<=2/3)return [20,35-(t-1/3)*15];
  return [20+(t-2/3)*15,30];
 }
 if(c.kind==='hole')return"""
)
js = js.replace(" const points=cs.slice(0,2).flatMap", " const solidEnds=[{id:'solid-start',kind:'cutoff',end:0},{id:'solid-end',kind:'cutoff',end:profile().L}];\n const points=solidEnds.flatMap")
js = js.replace("${c.id} · ${c.kind}", "${c.id.slice(1)} · ${c.kind.startsWith('analytic-')?'hole':c.kind}")
js = js.replace("${pop?0:1} unplaced", "${pop?0:1} unplaced")
js = js.replace(" $('context-actions').innerHTML=s.context==='result'?", " $('context-actions').innerHTML=s.context==='result'?")
# Retain existing shell controls. The manual-stock context action was already
# present in the approved B07/SL workflow; the R01 review harness omitted it.
js = js.replace("'<button id=\"export-current\">Export current result</button><button id=\"sort-context\">Sort current</button>':'';", "'<button id=\"export-current\">Export current result</button><button id=\"sort-context\">Sort current</button>':s.context==='part'?'<button id=\"cv-manual-stock\">Manual stock</button>':'';")
js = js.replace(" document.documentElement.dataset.ready='true';", " renderError();\n document.documentElement.dataset.ready='true';")
js = js.replace("if(values.invalid){s.reason='Apply rejected — unsupported contour. Previous committed paths retained.';render();return false;}", "if(values.invalid){errorOpen=true;render();return false;}")
js = js.replace("function cancel(){draft=null;return snapshot();}", "function cancel(){draft=null;errorOpen=false;render();return snapshot();}")
error_dialog = r'''
function renderError(){
 $('cv-error-dialog')?.remove();
 if(!errorOpen)return;
 const layer=document.createElement('div');layer.id='cv-error-dialog';
 layer.innerHTML=`<section role="dialog" aria-modal="true" aria-labelledby="cv-error-title" class="cv-craft-dialog">
 <header><span>Batch set microjoints</span><button id="cv-error-close" aria-label="Close microjoints">×</button></header>
 <h3 id="cv-error-title">Batch set microjoints</h3><p class="cv-error-subtitle">Retain small uncut connections on matching contours</p>
 <fieldset class="cv-error-scope"><legend>Applied to</legend><label>Scope<select disabled><option>All current-part graphics</option></select></label><p><input type="checkbox" checked disabled> Cutoff lines <input type="checkbox" checked disabled> Surface holes</p><small>Current part only; never the whole library.</small></fieldset>
 <fieldset class="cv-error-filter"><legend>Type filter</legend><label><input type="checkbox" disabled> Pseudo-cutoff lines</label><p><small>Pseudo-cutoff producer unavailable for current sources.</small></p></fieldset>
 <fieldset class="cv-error-range"><legend>Contour path-length range</legend><label>Apply to<select disabled><option>Any size</option></select></label><label>Minimum path length<input value="0" disabled> mm</label><label>Maximum path length<input value="999" disabled> mm</label><small>Path length along contour, not bounding-box size.</small></fieldset>
 <fieldset class="cv-error-settings"><legend>Microjoint settings</legend><label>Method<select disabled><option>By count</option></select></label><label>Joint count<input id="cv-joint-count" value="1.5"></label><label>Uncut width<input value="1" disabled> mm</label><p><input type="checkbox" checked disabled> Move start to a microjoint</p><small>Apply calculates gaps on supported closed Cut contours.</small></fieldset>
 <p class="cv-craft-error" role="alert">Joint count must be a positive integer</p>
 <footer><span>Staged until Apply</span><button id="cv-error-apply">Apply</button><button id="cv-error-cancel">Cancel</button></footer></section>`;
 document.body.append(layer);
 const close=()=>{errorOpen=false;render();};
 $('cv-error-close').onclick=close;$('cv-error-cancel').onclick=close;
 $('cv-error-apply').onclick=()=>{layer.querySelector('[role=alert]').textContent='Joint count must be a positive integer';};
}
'''
js = js.replace('function display(){', error_dialog+'\nfunction display(){')
js = js.replace("if(ev.key==='Escape')$('cv-display')?.remove();", "if(ev.key==='Escape'){if(errorOpen){errorOpen=false;render();}else $('cv-display')?.remove();}")
write('viewport.js', js)
write('viewport.css', (D/'viewport.css').read_text(encoding='utf-8')+'''
/* R02 error placement: retain the existing Craft dialog, no viewport error toast. */
#cv-error-dialog{position:fixed;inset:0;background:#0003;z-index:50;display:grid;place-items:center}
.cv-craft-dialog{position:relative;box-sizing:border-box;width:800px;height:506px;background:#f0f0f0;border:1px solid #a6b4c3;color:#123b64;font:11px Arial}
.cv-craft-dialog header{height:31px;box-sizing:border-box;border-bottom:1px solid #b3bcc5;padding:8px 10px}.cv-craft-dialog header button{float:right;border:0;background:none}
.cv-craft-dialog h3{position:absolute;left:10px;top:40px;margin:0;color:#111;font-size:13px}.cv-error-subtitle{position:absolute;left:10px;top:57px}
.cv-craft-dialog fieldset{position:absolute;margin:0;box-sizing:border-box;border:1px solid #bbb;padding:18px 9px 7px}.cv-craft-dialog legend{padding:0 5px}.cv-craft-dialog small{font-size:10px;color:#777}
.cv-error-scope{left:10px;top:110px;width:383px;height:138px}.cv-error-filter{left:405px;top:110px;width:383px;height:82px}.cv-error-range{left:10px;top:260px;width:383px;height:140px}.cv-error-settings{left:405px;top:206px;width:383px;height:164px}
.cv-craft-dialog label{display:block;height:28px}.cv-craft-dialog select{float:right;width:130px;height:23px;color:#123b64}.cv-error-scope select{display:block;float:none;width:100%;margin-top:6px}.cv-error-scope label{height:48px}.cv-craft-dialog input:not([type=checkbox]){width:84px;float:right;height:23px;box-sizing:border-box;border:1px solid #aaa;color:#123b64;padding:3px}.cv-craft-dialog p{margin:8px 0}.cv-craft-dialog input[type=checkbox]{margin:0;vertical-align:middle}
.cv-craft-error{position:absolute;left:10px;right:10px;top:412px;height:33px;box-sizing:border-box;background:#ffebe2;border-left:3px solid #c65b36;padding:10px 6px;color:#9b3215}
.cv-craft-dialog footer{position:absolute;left:1px;right:1px;bottom:0;height:48px;border-top:1px solid #aaa;display:flex;align-items:center;gap:9px;padding:0 14px;box-sizing:border-box}.cv-craft-dialog footer span{margin-right:auto}.cv-craft-dialog footer button{width:65px;height:27px;background:#fafafa;border:1px solid #aaa;color:#123b64}.cv-craft-dialog footer button:first-of-type{background:#e8f0fc;border-color:#7497c5}
''')

data = json.loads((B/'REVIEW_DATA.json').read_text(encoding='utf-8'))
data['title'] = 'Craft / Layer Viewport · CV-R02-P1 · supported fixtures · NOT_REVIEWED'
for v in data['variants']:
    old_image = B/v['draft']['image']
    v['id'] = v['id'].replace('R01','R02')
    v['draft'] = {'html':'prototype.html?state='+v['state'], 'image':'screens/'+v['state']+'.png'}
    v['source']['image']='source/reference/'+v['state']+'.png'
    v['source'].pop('page',None)
    v['source']['label']='APPROVED CV-R01-P1 target · revision reference, not native TubeKit'
    v['source']['note']='R02 changes supported fixture inventory/F04 curves/error placement only; see UI-DELTA.md.'
    v['profile'] = 'F02-B' if v['profile']=='F02' else v['profile']
    v['note']='PROPOSED R02 target. '+v['profile']+'; exact producer recipe in FIXTURES.json. Projection illustrates roles; not OEM numeric evidence.'
    dest=D/v['source']['image'];dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(old_image,dest)
extra = json.loads(json.dumps(next(v for v in data['variants'] if v['state']=='error')))
extra.update(id='CV-R02-error-dismissed',state='error-dismissed',note='PROPOSED Cancel after rejection: prior committed F02-B scene retained, no viewport error toast.')
extra['draft']={'html':'prototype.html?state=error-dismissed','image':'screens/error-dismissed.png'}
data['variants'].append(extra)
for fn in data['functions']:
    fn['review_status']='NOT_REVIEWED'
    if fn['id']=='CV-06':
        fn['input'] += '; R02 verifies L1 on F01 and L2/L8 on F02-B separately; no invented composite source'
    if fn['id']=='CV-07':
        fn['error']='Cancel discards draft; invalid/unsupported Apply leaves the existing Craft dialog open with inline error above Apply/Cancel and retains the prior scene/project. No additional viewport error toast is required.'
    if fn['id']=='CV-08':
        fn['error']='Context-raced Apply rejected; failed Apply keeps the previous current scene and existing dialog error. Stale loaded cache is never resurrected.'
data['open_items']=['NOT_REVIEWED: exact R02 target requires user approval before replacing CV-R01-P1.', 'No composite source producer; F02-B uses only the imported circle and open mark.', 'Physical placed Result CAM, picked tools, native numeric parity and machining timing remain outside V1.', 'Actual final same-context recapture/behavior evidence is required after R02 approval; this draft does not complete M4.']
write('REVIEW-DATA.json',data)
fixtures=json.loads((B/'FIXTURES.json').read_text(encoding='utf-8'))
fixtures['classification']='PROPOSED R02 reconstructible fixture contracts; standalone review projection'
f02=next(f for f in fixtures['fixtures'] if f['id']=='F02')
f02.update(id='F02-B',recipe='prepareDxf(cv-hole-mark.dxf); recognize=true; CUT→L2, MARK→L8; current part', contours=['1:closed chart circle center(100,25*pi/2),radius10/L2','2:open chart mark (82..118,25*pi/2+8)/L8'],limit='Exactly two source contours. Tube solid is contextual geometry, not two additional cutoff paths. L1 is independently covered by F01.')
f02['files']=[{'path':'tests/fixtures/ltcp/cv-hole-mark.dxf','sha256':sha(ROOT/'tests/fixtures/ltcp/cv-hole-mark.dxf')}]
f04=next(f for f in fixtures['fixtures'] if f['id']=='F04')
f04.update(recipe='prepareDxf(g4-line-arc-circle.dxf); CUT→L2; chart wrap x+5 mm, s+25*20*pi/180 mm once',contours=['1:closed quarter ARC center(20,30) radius5 0..90deg + LINE(20,35→20,30) + LINE(20,30→25,30)/L2','2:CIRCLE center(60,30),radius4/L2'],limit='Two actual closed chart loops; no end cutoffs/open mark. STEP is supplementary actual producer evidence, not this DXF target.')
fixtures['common']['selection']='none except layers:contour1 of F02-B'
write('FIXTURES.json',fixtures)
write('UI-DELTA.md','''# CV-R02-P1 — proposed delta from CV-R01-P1

1. F02-B has the two actual imported chart contours: circle/L2 and open mark/L8.
   Render-only tube silhouette is never included as cutoff contours or markers.
   F01 independently covers L1/end cutoffs. No new composite producer.
2. F04 uses the actual DXF quarter-arc/lines loop plus circle, both L2, with the
   single accepted chart translation/seam transform. STEP remains supplementary.
3. Invalid Apply retains the existing Craft dialog and inline error above the
   footer. Cancel reveals the retained scene; remove the extra viewport error
   toast requirement from R01. Error and error-dismissed are distinct states.
4. Restore the existing Manual stock current-part action omitted by R01's local
   review harness. B07/SL ribbon/groups/panels/Results/layers are inherited.
   Typography/equivalent icons remain ACCEPTED_COSMETIC.

All eight CV contracts are included; CV-06/07/08 have only the clarifications
above. All18 states are supplied for a self-contained replacement target.
No registry/approved/prepared package is changed by this draft.
''')
write('SPEC.md','''# Craft / Layer Viewport V1 · CV-R02-P1

NOT_REVIEWED. Proposed replacement target for QT-CRAFT-VIEWPORT-011:18 states,
eight CV-01..08 contracts. [Delta](UI-DELTA.md), [fixtures](FIXTURES.json).
Inherits the frozen CV-R01-P1/B07/SL shell. This revision corrects unsupported
fixture assumptions; it does not reduce Cut/Lead/Compensation/Microjoint or
layer/selection/context behavior. No product code or composite adapter is added.

F02-B uses two real imported contours. F04 uses the actual analytic DXF loops.
Solid tube end silhouettes are contextual geometry, never extra CAM contours.
F01 retains the independent end-cutoff/L1 checks; all18 states use1366x768/DPR1.
The inherited SVG projection/shading is an illustration. Geometric correctness
requires independent typed sample/consumer tests; full-workspace/native equality
is not inferred. Font/equivalent icons are ACCEPTED_COSMETIC.

Error is the existing Microjoint dialog with rejected count1.5 and inline error,
Apply and Cancel retained. The error screenshot is a local mockup of that form;
the actual final-binary form capture is supplied separately as Qt evidence, not
TubeKit source. A prior-valid-scene retention test and exact same-context dialog
capture are still required after approval; the form screenshot alone cannot
prove retention. Error-dismissed illustrates Cancel revealing the retained scene.
Demo form fields are illustrative; only rejection/Cancel/close are simulated.

Review identity/log labels are harness metadata. Existing non-overlay dialog
workflows stay under their B03/B07/SL contracts. View-only changes do not assign,
generate, save/export or affect authoring revisions. Picked tools, physical
placed Result CAM and timing, native solver parity and Machine remain OPEN.

Approval of R02 selects a design target only. Final actual Qt comparison and
workflow QA follow; M4 cannot be marked complete by preparing this package.
''')
actual=ROOT/'debug_output/qt-workspace-r02/cv45-invalid-micro-a24/client.png'
shutil.copy2(actual,D/'source/actual-qt-invalid-micro.png')
write('INHERITANCE.json',{'baseline':'QT-CRAFT-VIEWPORT-011/CV-R01-P1','manifestSha256':sha(B/'BASELINE.json'),'unchangedAssets':[{'path':n,'sha256':sha(D/n)} for n in ['prototype.css','flow.css','layers.css','ribbon.js']], 'actualQtError':{'path':'source/actual-qt-invalid-micro.png','sha256':sha(actual),'classification':'OBSERVED Qt R45 app-owned capture; F01 without prior cache; context only for form; not OEM evidence'}, 'approval':'NOT_REVIEWED'})
print(json.dumps({'draft':str(D),'states':len(data['variants']),'functions':len(data['functions'])}))
