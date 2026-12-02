"""Configure mutable PC draft. Read before use; not a prepared-package finalizer."""
from pathlib import Path
import hashlib,json,shutil
R=Path(__file__).resolve().parents[1];D=R/'docs/drafts/tubekit-part-correction/R01';S=R/'docs/ui-reference/tubekit/PART-CORRECTION-R01-source';B=R/'docs/approved/TK-VIEW-012/VW-R01-P1'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest().upper()
def js(p,v):p.write_text(json.dumps(v,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
status=json.loads((S/'SURVEY_STATUS.json').read_text(encoding='utf-8'))
# Validator uses lowercase hexdigest/string comparison; original digest is identical.
assert status['sources'][0]['sha256'].lower()==sha(R/'docs/raytools/TubeKit.pdf').lower()
status['sources'][0]['sha256']=status['sources'][0]['sha256'].lower();js(S/'SURVEY_STATUS.json',status)
assert not (D/'source').exists(),'Do not recopy evidence on resume'
shutil.copytree(S,D/'source')
(D/'source/reference').mkdir()
shutil.copyfile(B/'screens-r2/workspace.png',D/'source/reference/approved-workspace.png')
shutil.copyfile(B/'BASELINE.json',D/'source/reference/VW-BASELINE.json')
inherit=json.loads((D/'BASELINE-INHERITANCE.json').read_text(encoding='utf-8'))
inherit['unchanged_assets']=[a for a in inherit['unchanged_assets'] if a['path']!='viewport.js']
inherit['fixture_delta']={'path':'viewport.js','baseline_sha256':sha(B/'viewport.js'),'draft_sha256':sha(D/'viewport.js'),'scope':'Adds pc-irregular profile and polygon sampling only; inherited cases/shell unchanged'}
js(D/'BASELINE-INHERITANCE.json',inherit)
states=[
('workspace','start','native/01-baseline.png',[],'Native populated reference, context only; exact selected shell in source/reference/approved-workspace.png'),
('section-menu','rectangle','native/02-section-menu.png',['PC-01','PC-02','PC-03'],''),
('radius','rectangle','native/04-radius-dialog.png',['PC-01'],''),
('radius-invalid','rectangle','native/04-radius-dialog.png',['PC-01','PC-14'],'PROPOSED invalid branch; native validation untested'),
('mirror','rectangle','manual/TK-PC-MANUAL-pdf-052.png',['PC-02','PC-14'],'MANUAL geometry example; target staged confirmation is a new delta'),
('rotate','pc-irregular','manual/TK-PC-MANUAL-pdf-053.png',['PC-03'],'MANUAL eligible dialog only; native current rectangle rejects operation'),
('rerotate','pc-irregular','manual/TK-PC-MANUAL-pdf-053.png',['PC-03'],'PROPOSED Re-rotate opens same staged angle dialog; native eligible branch unobserved'),
('rotate-unavailable','rectangle','native/08-rotate-prompt.png',['PC-03'],'Native restriction observed; target message says nested instead of sampled'),
('curve-menu','rectangle','native/10-curve-menu.png',['PC-04','PC-05','PC-06','PC-07','PC-08','PC-09','PC-10','PC-11'],''),
('text','rectangle','native/12-text-dialog.png',['PC-04'],'Eight layers and preview font list are target adaptation'),
('text-placement','rectangle','manual/TK-PC-MANUAL-pdf-054.png',['PC-04','PC-14'],'PROPOSED staged placement; native Confirm/placement not exercised'),
('wrap-mode','rectangle','manual/TK-PC-MANUAL-pdf-055.png',['PC-05','PC-14'],'MANUAL mode and escape/right-click; target Finish cancels/commits only draft intent'),
('segment-mode','rectangle','manual/TK-PC-MANUAL-pdf-055.png',['PC-06','PC-14'],'MANUAL mode; local point is schematic, not geometry split'),
('merge','rectangle','native/16-merge-dialog.png',['PC-07'],''),
('merge-empty','rectangle','native/16-merge-dialog.png',['PC-07','PC-14'],'PROPOSED empty selection error; native form/Cancel only observed'),
('long','rectangle','native/20-long-dialog.png',['PC-09'],'Target+X replaces OEMY; process-loss acknowledgment and unavailable batch rows are deliberate deltas'),
('replace','rectangle','native/26-replace-dialog.png',['PC-10'],''),
('quick','rectangle','manual/TK-PC-MANUAL-pdf-059.png',['PC-11'],'MANUAL four-cut example; target confirmation and geometry fixture differ'),
('break','rectangle','manual/TK-PC-MANUAL-pdf-057.png',['PC-08'],'MANUAL angled-section example; current rectangle rejects commit'),
('collision-menu','rectangle','native/28-collision-menu.png',['PC-12','PC-13'],''),
('auto','rectangle','native/30-auto-dialog.png',['PC-12'],'Preview head fixture only; no OEM profile imported; All group unavailable'),
('auto-unavailable','rectangle','native/30-auto-dialog.png',['PC-12'],'PROPOSED missing-profile gate; same source context only'),
('manual','rectangle','native/34-manual-dialog.png',['PC-13'],'Illustrative vectors only, not actual contour normals'),
('manual-edited','rectangle','native/35-detection.png',['PC-13','PC-14'],'PROPOSED edited/freshness branch. Source No interference label does not validate target detection'),
('stale-error','rectangle','native/04-radius-dialog.png',['PC-14'],'PROPOSED stale-generation rejection; native form is context only'),
('result-disabled','workspace','native/01-baseline.png',['PC-14'],'PROPOSED Result-context gate; source populated part context only'),
('empty','empty','native/01-baseline.png',['PC-14'],'PROPOSED empty context; source populated context only')]
functions=json.loads((D/'FUNCTIONS.json').read_text(encoding='utf-8'))
variants=[{'id':'PC-'+s,'page':'Part correction','state':s,'language':'en-US','profile':'Local '+f+' fixture',
 'source':{'image':'source/'+src,'label':('MANUAL physical/printed'+src[-7:-4] if src.startswith('manual') else 'OBSERVED TubeKit; different client/fixture context'),'note':note or 'Form/control facts observed; successful geometry commit untested. Target is a schematic fixture.'},
 'draft':{'html':f'prototype.html?state={s}&fixture={f}','image':f'screens/{s}.png'},'function_ids':ids or [x['id'] for x in functions]} for s,f,src,ids,note in states]
js(D/'REVIEW-DATA.json',{'schema_version':1,'screen_id':'TK-PART-CORRECTION-013','title':'Part correction · PC-R01-P1 · NOT_REVIEWED','viewport':{'width':1366,'height':768},'functions':functions,'variants':variants,
 'data':[{'key':'correction draft','origin':'Local review fixture, not a geometry/collision engine','unit':'mm/deg','ownership':'HTML tab only; no disk persistence'}],
 'navigation':[{'from':'Part correction','to':'Source Part / dialogs / viewport modes','status':'PROPOSED'}],
 'open_items':['All14contracts and27states NOT_REVIEWED; no new Qt implementation approval','R47 remains current Qt binary; no source edit/build/CTest in this design task','Geometry topology, per-segment multi-layer path ownership, irregular profiles, font/surface mapping, collision/head-envelope producers remain OPEN','Eligible rotation live screen and source successful mutation/persistence untested','Make curve independent manual-only59 absent in live eight-entry Curve menu; excluded','Font/equivalent icons ACCEPTED_COSMETIC; native/full-workspace/hardware acceptance separate']})
print('Configured27states,14contracts;7unchangedassets and1fixture-only delta')
