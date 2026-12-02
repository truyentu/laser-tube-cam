// Repeat with a NEW run directory. Runs only local browser fixtures; no desktop input.
import fs from 'node:fs';
import path from 'node:path';
import {spawn} from 'node:child_process';
const draft='docs/drafts/tubekit/reports-v1/R01',run=process.argv[2];
if(!run||!run.startsWith('debug_output/reports-v1-20261113/qa-')||fs.existsSync(run))throw Error('Pass a new Reports QA run directory');
fs.mkdirSync(run,{recursive:true});
const click=selector=>({type:'click',selector}),text=(selector,text)=>({type:'assertText',selector,text}),hidden=selector=>({type:'assertHidden',selector}),wait=selector=>({type:'waitFor',selector});
const cases=[
 ['workspace','',[],null,'Exact B07 selected shell, only review badge changed'],
 ['file-menu','report=file-menu',[text('#menu-content','Nesting report'),text('#menu-content','Quotation config para')],'003-file-menu','B07 menu adaptation adds2entries'],
 ['simple','fixture=native&report=simple',[text('#rp-preview','Part info:'),text('#rp-preview','Tube info:'),text('#rp-preview','Nest list:'),wait('#rp-save-template:disabled')],'007-report-maximized','Simple native fixture layout, target unknowns/adaptations explicit'],
 ['detailed','fixture=native&report=detailed',[text('#rp-preview','Nest summary:')],'008-detailed-top','Detailed adds Summary before Nest list'],
 ['detailed-summary','fixture=native&report=detailed-summary',[text('#rp-summary-section','6.733%'),text('#rp-summary-section','5.033%')],'010-detailed-summary-right','Regional summary columns; no native grand total claim'],
 ['simple-list','fixture=native&report=simple-list',[text('#rp-list-section','Same-part count')],'013-simple-list','List consolidated by source ID adaptation'],
 ['detailed-list','fixture=native&report=detailed-list',[text('#rp-list-section','6000')],'011-detailed-list-page2','Detailed list; source different scroll offset'],
 ['native-totals','fixture=native&report=simple-totals',[text('#rp-placed-total','6'),text('#rp-stock-total','3'),text('#rp-span-total','906')],'010-detailed-summary-right','Proposed totals reconcile native visible rows'],
 ['shared','fixture=shared&report=simple-totals',[text('#rp-span-total','302'),text('#rp-stock-total','1')],'019-report-closed','Target shared-stock arithmetic, source context only'],
 ['repeats','fixture=repeats&report=simple-totals',[text('#rp-placed-total','6'),text('#rp-stock-total','3'),text('#rp-span-total','606')],null,'PROPOSED repeats>1 native OPEN'],
 ['weighted','fixture=weighted&report=simple-totals',[text('#rp-totals-section','8.03%'),text('#rp-stock-total','4')],null,'PROPOSED weighted totals'],
 ['empty','fixture=empty&report=simple',[text('#rp-preview','No nesting report available')],null,'PROPOSED no-result behavior, exact empty Main excluded'],
 ['stale','fixture=stale&report=simple',[text('#rp-preview','stale results')],null,'PROPOSED stale gate; no numerical report'],
 ['no-current','fixture=no-current&report=simple',[text('#rp-status','3 stocks · 6 placed parts')],null,'PROPOSED fixed All results even no current'],
 ['checked','fixture=checked&report=simple',[text('#rp-status','3 stocks · 6 placed parts')],'024-report-checked-recovered','current1/checked0 still All; native fixture-bounded evidence'],
 ['quotation','fixture=native&report=quotation',[text('#rp-notice-reason','Pricing is not available')],'017-pricing-config','Visible destination replaced with scoped reason, editable pricing deferred'],
 ['output','fixture=native&report=output',[text('#rp-notice-reason','creates no PDF file')],'007-report-maximized','Visible output reason; no file/printing producer'],
 ['simple-right','fixture=native&report=simple-right',[text('#rp-preview','Part length (mm)')],'014-simple-part-tube-right','Right edge columns readable via native-style horizontal scroll'],
 ['summary-right','fixture=native&report=detailed-summary-right',[text('#rp-summary-section','Not available')],'010-detailed-summary-right','Right edge unknown Cutting length/Price columns retained'],
 ['list-right','fixture=native&report=simple-list-right',[text('#rp-list-section','Thumbnail')],'013-simple-list','Right edge thumbnail column and source counts'],
 ['roundtrip','',[click('#tool-file'),click('#file-report'),click('#rp-detailed'),click('#rp-simple'),click('#rp-simple'),click('#rp-quotation'),click('#rp-notice-close'),click('#rp-close'),text('#status','workspace unchanged'),hidden('#rp-window')],null,'Open/templates/no-op/notice/Close preserves B07 workspace'],
 ['deferred-actions','fixture=native&report=simple',[
   ...[['#rp-import-template','Custom template import'],['#rp-export-template','Template file export'],['#rp-save-as','Custom template editing'],['#rp-excel','creates no workbook'],['#rp-pdf','creates no PDF file'],['#rp-print','No print job'],['#rp-quotation','No prices were changed']].flatMap(([s,t])=>[click(s),text('#rp-notice-reason',t),click('#rp-notice-close')]),
   click('#rp-close'),text('#status','workspace unchanged'),hidden('#rp-window')],null,'All7deferred controls reason/return; no mutation'],
 ['busy','',[click('#sim-play'),wait('#tool-file:disabled'),hidden('#rp-window'),click('#sim-stop')],null,'Busy playback prevents entry; no new report snapshot']
].map(([id,query,actions,source,note])=>({id,query,actions,source,note}));
fs.writeFileSync(run+'/CASES.json',JSON.stringify(cases,null,2));
const invoke=args=>new Promise(resolve=>{const child=spawn(process.execPath,args,{windowsHide:true,stdio:['ignore','pipe','pipe']});let output='';child.stdout.on('data',x=>output+=x);child.stderr.on('data',x=>output+=x);child.on('error',err=>resolve({code:-1,output:String(err)}));child.on('exit',code=>resolve({code,output}));});
let at=0;const results=[];
await Promise.all(Array.from({length:3},async()=>{while(at<cases.length){const c=cases[at++],act=run+'/'+c.id+'.actions.json';fs.writeFileSync(act,JSON.stringify(c.actions,null,2));const output=await invoke(['docs/skills/inspire/scripts/inspire.mjs','capture','--project','.', '--url',draft+'/prototype.html'+(c.query?'?'+c.query:''),'--width','1366','--height','768','--out',run+'/'+c.id+'.png','--actions',act]);fs.writeFileSync(run+'/'+c.id+'.log',output.output);results.push({id:c.id,exit:output.code});console.log(c.id+': '+output.code);}}));
fs.writeFileSync(run+'/RESULTS.json',JSON.stringify(results,null,2));
process.exitCode=results.every(x=>x.exit===0)?0:1;
