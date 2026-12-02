// One-shot authoring setup for Plan23. Never freezes, selects approval or overwrites files.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
const root=process.cwd(), draft='docs/drafts/tubekit/reports-v1/R01', source='docs/ui-reference/tubekit/reports-v1-20261113', raw='debug_output/reports-v1-20261113';
const b07='docs/approved/TK-MAIN-001/B07-R01-P1';
const read=p=>fs.readFileSync(p,'utf8'), hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const write=(p,t)=>{if(fs.existsSync(p))throw Error('Refuse overwrite '+p);fs.mkdirSync(path.dirname(p),{recursive:true});fs.writeFileSync(p,t);};
const json=(p,x)=>write(p,JSON.stringify(x,null,2)+'\n');
const copy=(a,b)=>{if(fs.existsSync(b))throw Error('Refuse overwrite '+b);fs.mkdirSync(path.dirname(b),{recursive:true});fs.copyFileSync(a,b);};
for(const f of ['prototype.css','flow.css','ribbon.js'])copy(b07+'/'+f,draft+'/'+f);
let html=read(b07+'/prototype.html').replace('Integrated workflow review','Reports V1 review').replace('B07 R01 · WORKFLOW REVIEW','REPORTS V1 R01 · NOT REVIEWED');
html=html.replace('</head>','<link rel="stylesheet" href="reports.css"><script src="reports-model.cjs" defer></script><script src="reports.js" defer></script></head>');
write(draft+'/prototype.html',html);
let flow=read(b07+'/flow.js');
// Local copy only: expose a detached DTO and a review-only fixture initializer.
const seam=`
 window.RPWorkspace={snapshot:()=>({parts:copy(s.parts),results:s.results.map((r,i)=>({...copy(r),id:i})),current:s.current,selectedResults:[...s.selectedResults],stale:s.stale,revision:Math.max(0,...s.parts.map(p=>p.revision||0)),busy:s.playing||!!s.manual}),fingerprint:()=>JSON.stringify({...s,checked:[...s.checked],selected:[...s.selected],selectedResults:[...s.selectedResults]}),seed:f=>{s.parts=copy(f.parts).map(partMeta);s.results=copy(f.results).map(r=>({...r,profile:r.placements[0],order:r.placements.flatMap((_,i)=>[i*2+1,i*2+2]),placementKeys:r.placements.map((_,i)=>i+1),revision:0,craftSnapshot:{}}));s.current=f.current;s.currentPart=s.parts[0]?.id??-1;s.selectedResults=new Set(f.selectedResults);s.stale=!!f.stale;s.selected.clear();s.checked.clear();s.dirty=false;render();}};
`;
flow=flow.replace(' initialize();\n})();',' initialize();\n'+seam+'})();');
if(!flow.includes('window.RPWorkspace='))throw Error('Baseline seam not found');
write(draft+'/flow.js',flow);
const selected=['003-file-menu','004-report-scope-menu','006-report-simple','007-report-maximized','008-detailed-top','009-detailed-summary','010-detailed-summary-right','011-detailed-list-page2','013-simple-list','014-simple-part-tube-right','017-pricing-config','019-report-closed','021-current1-checked0','024-report-checked-recovered','028-context-restored'];
const images=selected.map(name=>{const p=raw+'/'+name+'.png',meta=JSON.parse(read(p+'.json'));copy(p,source+'/live/'+name+'.png');copy(p+'.json',source+'/live/'+name+'.png.json');return {id:name,path:'live/'+name+'.png',original:p,sha256:hash(p),size:meta.image_size,window:meta.window,method:meta.method,viewed:true,viewed_by:'assistant via view_image,2026-11-13',context: name.startsWith('024')?'current result1; checked result0; report still includes all3results':'see SOURCE-STUDY'};});
json(source+'/OBSERVATIONS.json',{
 schema_version:1,date:'2026-11-13',screen_id:'TK-REPORTS-009',approval:'NOT_REVIEWED',images,
 manual:{path:'manual/TK-MANUAL-pdf-076.png',sha256:hash(source+'/manual/TK-MANUAL-pdf-076.png'),pdf_sha256:hash('docs/raytools/TubeKit.pdf'),physical_page:76,printed_label:'76',text_and_full_image_viewed:true,statement:'Simple: Part info, Tube info, Nest list. Detailed adds Nest summary. Quotation config can set part prices.'},
 observed:[
  {id:'RP-O01',evidence:'OBSERVED',sources:['003-file-menu','004-report-scope-menu'],finding:'File flyout has Export and split Nesting report; lower menu has Quotation config para. Report main command opens Nesting report window; dropdown is not current/checked/all selector.'},
  {id:'RP-O02',evidence:'OBSERVED',sources:['006-report-simple','007-report-maximized','008-detailed-top'],finding:'Separate report window, left Import/Export template, Simple/Detailed tree, User template, bottom Quotation config; upper Save template(disabled), Save as new template, Export excel file, Export pdf file, Printing; Print preview with horizontal/vertical scrolling.'},
  {id:'RP-O03',evidence:'OBSERVED',sources:['009-detailed-summary','010-detailed-summary-right','011-detailed-list-page2','013-simple-list','014-simple-part-tube-right'],finding:'Part: Number, Part name, Count, Part length(mm). Tube: Number, Tube count, Tube length(mm), Cut distance(mm). Detailed summary: Nesting result, Count, Part count of single tube, Tube length, Remnant length, Utilization, Contour count, Cutting length, Price. Nest list has result row then source part rows, same-part count and thumbnails.'},
  {id:'RP-O04',evidence:'OBSERVED',sources:['019-report-closed','010-detailed-summary-right'],finding:'Fixture sources D100 L100 demand3 / D100 L200 demand2 / D80 L200 demand1. Three results, repeats1: placements3/span404/remnant5596/util6.733%; placements2/span302/remnant5698/util5.033%; placements1/span200/remnant5800/util3.333%. Part count ratios3/3,2/2,1/1; tube supply ratios2/999 and1/999. Native cutting lengths/contours/prices are visible but do not validate producer/formula for target.'},
  {id:'RP-O05',evidence:'OBSERVED',sources:['021-current1-checked0','024-report-checked-recovered'],finding:'With result1 current and only result0 checked, report still shows all3sources/sections and tube counts2+1. Same as initially no checked results. This supports All results for this fixture only.'},
  {id:'RP-O06',evidence:'OBSERVED',sources:['017-pricing-config'],finding:'General config para for report: Quotation para; Price unit CNY; Excluding currency conversion; Number/Thumbnail/Part name/Unit price of part, zeros; Confirm/Cancel. Cancel used, no price edit/Confirm.'},
  {id:'RP-O07',evidence:'OBSERVED',sources:['028-context-restored'],finding:'Report/config closed; all results unchecked; result1 current, source0 selected; unchanged demands/results/locks. User process19852 retained. No app launched by agent.'}
 ],
 recovery:{input_receipt:raw+'/022-file-checked0.png.json.action.json',failure:'Input sent; expected Nesting report title not yet available at after-capture',resolution:'No click replay. Fresh window inventory/capture024 located report; closed with one guarded action. Fresh026 then uncheck027/current restore028.',native_capture:'UNVERIFIED; not retested',fallback:'Authorized exact-TubeKit Pillow/GDI captures and guarded inputs'},
 open:['Native empty/no-result/source-change/repeats>1 report branches unobserved; retained user geometry was not replaced.','Complete OEM pricing formula, validation, Save/Import/Export template, Excel/PDF/Printing dialog/file producers not observed.','Installed build/edition match UNKNOWN.','Full native report viewport differs from target1366x768; compare regional controls/layout, not full pixel identity.']
});
json(source+'/SOURCE-MAP.json',{schema_version:1,manual:'manual/SOURCE_MAP.json',observations:'OBSERVATIONS.json',live:images.map(({id,path,sha256})=>({id,path,sha256}))});
write(source+'/SOURCE-STUDY.md',`# Reports V1 source study —2026-11-13

Scope: Plan23 M1. Sources are native TubeKit and manual, distinct from target fixture HTML.
Manual section2.9 physical/printed76 text and full PNG actually opened. Source PDF
SHA256 ${hash('docs/raytools/TubeKit.pdf')}. See OBSERVATIONS.json for image pins.

## OBSERVED — native

${JSON.parse(read(source+'/OBSERVATIONS.json')).observed.map(o=>'- '+o.id+': '+o.finding+' Sources: '+o.sources.join(', ')+'.').join('\n')}

Native all3result span=404+302+200=906mm, stock18000mm, remnant17094mm;
weighted span/stock=5.033333%. These sums are target arithmetic reconciled to
the visible rows, not an observed native grand-total field. Native same-part list
may repeat entries in placement order; target consolidates by source ID and labels
the count per stock explicitly. Native Count3/3 is observed with full placement;
general numerator semantics on partial demand remain OPEN. Target specifies them.

## Gap disposition

RP-G01 navigation and RP-G02 layouts: OBSERVED in this dossier. RP-G03 rows/units
reconciled for repeats1; repeats>1 and partial demand remain native OPEN. RP-G04
no-check vs checked0/current1 supports All results on retained fixture; empty and
post-change native behavior remain OPEN. These do not block proposed, explicit
target policies; they must not be relabeled OEM parity. RP-G05 pricing fields
observed, mutation/formula DEFERRED. RP-G06 controls observed; dialogs/files DEFERRED.

## Recovery, changes and final state

An after-capture expected Nesting report too early.022 receipt records input SENT,
not refusal before input. Recovery inventory found report;024 was opened and inspected,
then report closed.026 resumed unique user-owned TubeKit19852/HWND134390.027 uncheck
also activated result0, so028 separately restored result1.028 opened and inspected:
all checks off, result1 current, L302, source0 still selected; demands3/2/1 and
results404/302/200, lock0 retained, no modal. No source/demand/result/config mutation,
save/export/printing or file output. Transient navigation/checks only. User-owned
TubeKit remains open; zero agent-created app processes. Do not replay these handles.

Native screenshots UNVERIFIED; fresh native inventory/activation worked and scoped
GDI/input worked. No security/configuration/helper scope or installed-skill edits.
${images.length} selected live PNGs + full manual PNG actually inspected in this continuation.
`);
const baselineFiles=['docs/APPROVALS.md',b07+'/BASELINE.json',b07+'/screens/workspace.png','docs/approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json'];
json(draft+'/BASELINE-PINS.json',{registry:baselineFiles.map(p=>({path:p,sha256:hash(p)})),inherited_files:['prototype.css','flow.css','ribbon.js'].map(f=>({source:b07+'/'+f,destination:f,sha256:hash(b07+'/'+f)})),mutable_seams:['prototype.html: Reports title/tag and new module dependencies','flow.js: detached Reports snapshot and review-fixture seeding, no baseline method changes']});
const functions=[
 ['TK-R01','Open / close Nesting report','File → Nesting report; close × or Escape','Current read-only workspace snapshot','Not playing/manual; report is modal','Open separate report surface; close restores prior current/checks/focus','Close/Escape leave source/results/revisions/dirty/order untouched','No project mutation','RP-O01,02,07; target full-size report and Escape PROPOSED'],
 ['TK-R02','Simple / Detailed template','Click sidebar Simple/Detailed','Built-in presentation enum','Report open','Simple Part/Tube/List; Detailed adds Summary; scroll sections','Switch preserves snapshot; Close returns workspace','Local presentation only','MANUAL76; RP-O02,03'],
 ['TK-R03','Report scope','Open report','All results including locked, independent of current/checks','Valid fresh results','Aggregate all result rows exactly once with repeats','Empty checks/no current still All results; no hidden fallback scope','Read-only snapshot, no auto refresh/mutation','RP-O05 fixture-bounded; target fixed All PROPOSED'],
 ['TK-R04','Quantity / stock accounting','Render report tables','Stable source IDs, placements, repeat count, stock/gap/tail in mm','Valid ownership and capacity','Demand vs placed/unplaced; stock count; span/remnant; weighted utilization','Invalid ownership/accounting shows reason, no totals','Pure fixture aggregation only','RP-O03,04, MANUAL76; formulas PROPOSED'],
 ['TK-R05','Empty / stale / busy guards','Open/reopen report','Source snapshot freshness and result availability','No project mutation','Empty/stale/invalid show reason and hide numerical report; busy prevents open','Close preserves state; locked fresh included, locked stale blocks report','No automatic Nest/Craft/order operations','Target PROPOSED; native branches OPEN'],
 ['TK-R06','Pricing / template / output scope','Click Quotation config, Import/Export template, Save as new, Excel/PDF/Printing','Action label only','Report open; built-in Save template disabled','Show scoped unavailable reason; no output/config producer','OK/Escape returns to same report/template/scroll','No files, prices, templates or print jobs created','RP-O02,06 controls OBSERVED; destination notices PROPOSED']
].map(([id,title,trigger,input,condition,result,cancel,data_effect,evidence])=>({id,title,trigger,input,condition,result,cancel,data_effect,evidence,source:'SOURCE-STUDY.md; OBSERVATIONS.json'}));
json(draft+'/FUNCTIONS.json',functions);
write(draft+'/SPEC.md',`# Reports V1 R01 — review contract

Screen TK-REPORTS-009; functions TK-R01…TK-R06. **PROPOSED / NOT_REVIEWED**.
Plan23 approval authorizes source/contract/HTML work, not these design bytes or Qt.
English1366×768/DPR1. Exact selected B07 shell is inherited; B07 approvals and SL8
remain effective. Reports is a new surface, no prior selected Reports baseline.

## Layout and workflow

File menu retains its four existing entries and adds Nesting report / Quotation
config para. Native has split File/report flyout; adaptation to inherited menu is
explicit. Open a separate full-viewport report surface, sidebar208px at x10 and
preview starts x307, width754px with both scroll axes. Preserve native template
list, User template heading, lower Quotation config; upper Save template(disabled),
Save as new template, Excel, PDF, Printing, Print preview. No broad shell redesign.
Simple has Part info → Tube info → Nest list. Detailed inserts Nest summary before
Nest list. Built-in templates are read-only; Save template is disabled.

Report opens a detached snapshot of ALL results including fresh locked stocks.
Current and checked are independent, do not select report scope. Native evidence
supports this only for the tested retained fixture. Target rule is PROPOSED for
every state. No current/no checks still reports All; no results has empty reason.
Any stale row blocks numerical report until rebuild; locked stale also blocks.
Malformed data blocks rather than inventing zero totals. Busy playback/manual
blocks opening. Report options/Close/Escape never change content/Craft revision,
dirty state, geometry, demand, locks, order, checks or current. Reopen reads latest
snapshot; it does not auto-run Nest. Escape on scope notice closes notice first.

## Data, deliberate adaptations and missing producers

Use DATA-CONTRACT.md. Demand is source-owned; placed sums placements×repeats across
results; unplaced=max(0,demand−placed). Count column explicitly placed/requested.
Stock count sums repeats once per stock; do not sum one shared stock per source.
Simple/Detailed share accounting. Native source supply2/999 is adapted to used
stock count because target has no reliable supply catalogue in this fixture.
Part rows in Nest list consolidate source IDs; preserve part length, count per
stock and repeats columns, recognizable schematic thumbnail. Source geometric
thumbnails and exact pagination are not target CAD proof. Target uses continuous
scroll pages/section headings; no claimed native page-count equivalence.

Contour count, Cutting length and Price controls/columns remain visible with
Not available. Do not infer prices/time/weight/pierces from lengths or use0 for
unknown. Generic Price replaces native yuan to avoid claiming currency pricing.
Cut distance(mm) remains present but Not available because native semantics are
not established. Span includes inter-placement gap; remnant includes reserved
tail; capacity subtracts tail once. Added placed/unplaced and weighted grand
totals at report end are PROPOSED. Native report interiors regional comparison;
whole-workspace/native pixel parity CONTEXT_MISMATCH due size/fixture differences.

Pricing/import/export/editable templates, Excel/PDF/Printing destinations are
visible, each opens clear scope notice. No fake file picker or unsupported output
claim. Pricing native config is reference-only; target V1 does not offer editable
prices. No Qt/report DTO production implementation, engine/codec/file/hardware.

## Review gates

FUNCTIONS.json defines actions, conditions, Cancel and data effects. STATE-MATRIX
defines exact rendered states and sources. DELTAS maps inherited regions. All
selected actual PNGs must be opened; automated tests/build/hash do not prove
visual fidelity. Fonts/equivalent icons ACCEPTED_COSMETIC per2026-11-12 user rule.
No missing/clipped controls or workflow drift exemption. Review exact prepared
RP-R01-P1; freeze/Qt implementation only after scoped explicit user approval.

## OPEN

Native empty/stale/change/repeats>1 behavior, generic count-ratio semantics and
pricing/output producers not verified. All target policies above are reviewable
adaptations. Native transport screenshot remains UNVERIFIED; authorized exact-app
GDI provided source images. Qt R40 unchanged and Reports NOT IMPLEMENTED there.
`);
write(draft+'/DATA-CONTRACT.md',`# Reports data contract — PROPOSED V1

Snapshot owns parts(id,name,section,length mm,demand integer) and unique result
IDs(name,placements ordered source IDs,length mm,repeats integer,gap mm,tail mm,
locked,stale). Current/checks are transient and ignored for scope. Revision is
provenance only. Detached snapshot read-only; only review wrapper may seed fixtures.

| Field | Ownership / formula | Unknown / guard |
| --- | --- | --- |
| Requested | source demand | finite integer>=0 |
| Placed | sum occurrences(source,result)×repeats | dangling source rejects snapshot |
| Unplaced | max(0,requested−placed) | overplaced=max(0,placed−requested), explicit warning |
| Count | placed/requested, not stock repeats | target definition; native partial numerator OPEN |
| Stock count | sum result.repeats | positive integer; shared stocks counted once |
| Span per stock | sum source.length + max(0,placements−1)×gap | no geometric/collision acceptance |
| Capacity | stock.length−tail | span<=capacity +0.001mm |
| Remnant per stock | stock.length−span | tail included, never subtract twice |
| Utilization | span/stock.length×100 | per-stock3decimals; no early rounding |
| Total span/remnant/stock length | sum per-stock value×repeats | finite totals |
| Grand utilization | total span / total stock length ×100 | weighted; never mean percentages |
| Contour count / Cutting length / Price / Cut distance | missing producer or semantics | null→Not available, never0 |
| Order / locks / Craft revisions / dirty / checks | preserve exactly | report changes none |

Group by section identity; one stock must contain compatible sections. Different
length stocks within a section remain separate Tube info rows. Keep source IDs
separate even same names. List rows consolidate by source ID, not display name.
Snapshot stale -> no numerical report; empty -> no results; invalid -> explicit
reason; busy -> no open. Do not omit stale rows silently. Fresh locks included.

Numerical fixtures: shared A100+B200 gap2/stock6000 -> span302/remnant5698,
2placed/1stock. repeats:2×L100 gap2/stock6000 repeats3 demand7 -> span202 per
stock,6placed/3stocks,total606/remnant17394,unplaced1. Weighted adds L1000 on
stock2000 -> span1606/stock20000=8.03%,4stocks,remnant18394. Native observed
repeats1:404+302+200=906/18000=5.033333%,6placed,3stocks,remnant17094.
Assertion tolerance0.001. All figures are fixture arithmetic, not CAM acceptance.
`);
write(draft+'/DELTAS.md',`# Inherited shell and declared Reports delta

BASELINE-PINS.json pins registry and exact TK-MAIN-001-B07-R01-P1 selected workspace
image. prototype.css,flow.css,ribbon.js copied byte-for-byte. Local flow.js adds
only detached report snapshot/fingerprint and known review-fixture initialization.

| Region | B07 target / retained placement at1366×768 | Allowed delta |
| --- | --- | --- |
| Title | y0..27 | Reports review badge/title only |
| Ribbon | y27..132; View/Part correction/Graphic process/Nest/Sort/Process/File/Help | none; File dropdown adds Reports/Quotation entries |
| Library | x0..296,y132..745 | same default fixture and controls; optional labelled review fixtures change data only |
| Scene/playback | x299..1338,y132..596 | no region/controls changes; default same SVG fixture |
| Results/Log | x299..1338,y600..745 | no column/panel changes |
| Layer strip/status | x1340..1366; footer y745..768 | no change; catalogue8 remains separate SL-approved scope, not redefined by Reports |
| New report window | full viewport, title32px; sidebar208px; preview x307,width754 | new native-backed Reports surface |
| New scope notice | centered dialog, same report remains behind | target unavailable destination for pricing/template/output |

Reports target adaptations: fixed All results, explicit stale/empty/invalid guards,
known-used stock count rather than source supply ratio, consolidated per-source
list, unknown values, continuous scroll and proposed extra totals/availability
text. No current/checked selector invented. Report controls are source-backed;
pricing/output destination implementations DEFERRED. Reference screenshots have
different native frame/viewport and report fixture; regional comparison only.
Fonts/equivalent icons ACCEPTED_COSMETIC, clipping/missing controls still defects.
`);
console.log('Created source dossier, baseline clones/pins, contract and function map; no prepare/freeze.');
