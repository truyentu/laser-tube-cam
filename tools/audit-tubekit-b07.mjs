import fs from 'node:fs';import path from 'node:path';import crypto from 'node:crypto';import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8')),sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const v=verifyProject(process.cwd());assert.equal(v.status,'PASS');assert.equal(v.checked.length,8);
const out='docs/drafts/tubekit/B07/R01';fs.mkdirSync(out,{recursive:true});
const entries=readRegistry(process.cwd()).registry.screens.filter(e=>e.baseline).map(e=>{const file='docs/'+e.baseline,m=read(file),dir=path.dirname(file),d=read(dir+'/'+m.review_data);return {id:e.id,baseline:e.baseline_id,manifest:file,sha256:sha(file),layout:e.layout,functions_status:e.functions,approved_functions:e.approved_function_ids,pending_functions:e.unreviewed_function_ids,variants:d.variants.map(x=>x.state),functions:d.functions,data:d.data,open:d.open_items,spec:dir+'/SPEC.md'};});
const a={date:'2026-11-10',status:'AUDITED',baselines:entries};fs.writeFileSync(out+'/BASELINE-AUDIT.json',JSON.stringify(a,null,2)+'\n');
for(const e of entries)console.log(JSON.stringify({id:e.id,baseline:e.baseline,layout:e.layout,functions_status:e.functions_status,functions:e.functions.map(f=>({id:f.id,title:f.title,input:f.input,result:f.result,data_effect:f.data_effect})),data:e.data}));
