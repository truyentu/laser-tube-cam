#!/usr/bin/env node
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {parseArgs} from 'node:util';
import {fileURLToPath} from 'node:url';
import * as project from './project.mjs';
import {capture,findBrowser} from './capture.mjs';

const skill=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
export function findPython(explicit) {
  const candidates=[explicit,process.env.INSPIRE_PYTHON,path.join(skill,'.runtime/python/python.exe'),path.join(skill,'.runtime/bin/python3'),'python','python3','py'].filter(Boolean),failures=[];
  for(const exe of candidates){const prefix=exe==='py'?['-3']:[];const run=spawnSync(exe,[...prefix,'-c','import sys,json,pymupdf,PIL;print(json.dumps(dict(resolved_executable=sys.executable,pymupdf=pymupdf.VersionBind,pillow=PIL.__version__)))'],{encoding:'utf8',windowsHide:true,timeout:10000});if(run.status===0){try{return {...JSON.parse(run.stdout),available:true,executable:exe,prefix}}catch{}}failures.push({candidate:exe,reason:run.error?.code||'Python or PDF modules unavailable'});}
  return {available:false,failures};
}
async function main(args){
  const command=args.shift();if(!command||command==='help'||command==='--help'){console.log('Inspire: doctor | init | review | prepare | freeze | verify | index | approved | pdf | capture\nUse --project ROOT, --registry PATH (default docs/APPROVALS.md). See references/helpers.md for exact command/data contracts.');return;}
  if(command==='pdf'){
    let explicit;const at=args.indexOf('--python');if(at>=0){explicit=args[at+1];if(!explicit)throw Error('--python requires an executable');args.splice(at,2);}
    const python=findPython(explicit);if(!python.available)throw Error('No Python with PyMuPDF/Pillow. Run doctor, provide --python, or install scripts/requirements.txt in an authorized environment.');
    const run=spawnSync(python.executable,[...(python.prefix||[]),path.join(skill,'scripts/pdf.py'),...args],{stdio:'inherit',windowsHide:true});if(run.error)throw run.error;process.exitCode=run.status??1;return;
  }
  const {values:v}=parseArgs({args,options:{project:{type:'string'},registry:{type:'string'},data:{type:'string'},out:{type:'string'},plan:{type:'string'},snapshot:{type:'string'},decision:{type:'string'},screen:{type:'string'},python:{type:'string'},browser:{type:'string'},url:{type:'string'},width:{type:'string'},height:{type:'string'},actions:{type:'string'},full:{type:'boolean'},track:{type:'boolean'},'confirm-user-approval':{type:'boolean'}}});
  const root=path.resolve(v.project||'.'),options={...(v.registry?{registry:v.registry}:{}),track:v.track===true};
  const need=k=>{if(!v[k])throw Error('--'+k+' is required');return v[k]};
  const load=p=>JSON.parse(fs.readFileSync(project.guard(fs.realpathSync(root),p),'utf8').replace(/^\uFEFF/,''));
  let result;
  if(command==='doctor')result={node:process.version,pdf:findPython(v.python),browser:findBrowser(v.browser),image_viewing:'Requires an actual image-returning host tool; this helper cannot verify model inspection'};
  else if(command==='init')result=project.initProject(root,options);
  else if(command==='review')result={status:'BUILT',file:project.buildReview(root,need('data'),need('out'),options)};
  else if(command==='prepare')result=project.prepareSnapshot(root,load(need('plan')),need('out'),options);
  else if(command==='freeze')result=project.freezeSnapshot(root,need('snapshot'),load(need('decision')),v['confirm-user-approval']===true,options);
  else if(command==='verify'){result=project.verifyProject(root,options);if(result.status!=='PASS')process.exitCode=1;}
  else if(command==='index')result={status:'BUILT',file:project.buildIndex(root,options)};
  else if(command==='approved')result={status:'BUILT',file:project.buildApproved(root,need('screen'),need('out'),options)};
  else if(command==='capture')result=await capture({project:root,url:need('url'),out:need('out'),browser:v.browser,width:Number(v.width||1280),height:Number(v.height||800),full:v.full===true,actions:v.actions?load(v.actions):[]});
  else throw Error('Unknown command: '+command);
  console.log(JSON.stringify(result,null,2));if(result?.status==='FAIL')process.exitCode=1;
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url))main(process.argv.slice(2)).catch(error=>{console.error(JSON.stringify({status:'FAIL',error:error.message}));process.exitCode=1});
