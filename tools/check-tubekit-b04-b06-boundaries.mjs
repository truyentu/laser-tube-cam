import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const C=selector=>({type:'click',selector}),F=(selector,value)=>({type:'fill',selector,value}),T=(selector,text)=>({type:'assertText',selector,text}),W=selector=>({type:'waitFor',selector,timeout_ms:1000});
export const boundaryFlows={
 'selected-simulation':['nested',[C('#contour-2'),C('#sim-play'),W('#contours>g:nth-child(2) .head-marker'),C('#sim-stop'),T('#context-summary','1 → 2')]],
 'playback-edit-boundary':['nested',[C('#sim-play'),W('#demand-2:disabled'),W('#lock-2:disabled'),C('#sim-stop'),W('#demand-2:enabled')]],
 'stale-manual-placement':['nested',[F('#demand-2','2'),C('#part-check-2'),C('#place-part'),T('#dialog-content','Rebuild stale'),C('#dialog-cancel'),T('#context-summary','STALE'),T('#remaining-2','1 unplaced')]],
 'save-cancel-pending':['nested',[C('#tool-file'),C('#file-new'),C('#dialog-confirm'),C('#dialog-cancel'),T('#results','6000'),C('#tool-file'),C('#file-save'),C('#dialog-confirm'),T('#results','6000')]]
};
if(process.argv[1]?.replaceAll('\\','/').endsWith('/check-tubekit-b04-b06-boundaries.mjs')){
 const out='debug_output/tubekit-b04-b06-boundaries-'+new Date().toISOString().replace(/[-:.]/g,''),results=[];
 for(const [name,[state,actions]] of Object.entries(boundaryFlows)){
  const r=await capture({project:process.cwd(),url:'docs/drafts/tubekit/B04-B06/R01/prototype.html?state='+state,out:out+'/'+name+'.png',width:1366,height:768,actions});
  const row={name,status:r.status,checks:r.checks.length,failed:r.checks.filter(x=>x.status!=='PASS'),errors:r.errors,image:out+'/'+name+'.png'};results.push(row);console.log(JSON.stringify(row));
 }
 fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify({status:results.every(x=>x.status==='PASS')?'PASS':'FAIL',results},null,2));
 assert(results.every(x=>x.status==='PASS'),'Draft boundary scenarios failed; inspect reports.');
}
