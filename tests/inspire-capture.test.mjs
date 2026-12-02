import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {randomUUID} from 'node:crypto';
import {pathToFileURL} from 'node:url';
const helper=path.resolve('docs/skills/inspire/scripts/capture.mjs');
if(!fs.existsSync(helper))test('review requires a working native HTML capture helper',()=>assert.ok(fs.existsSync(helper),'Missing capture.mjs'));
else {
  const {capture,findBrowser}=await import(pathToFileURL(helper));
  function fixture(){const root=path.resolve('debug_output/inspire-upgrade/capture-tests',randomUUID());fs.mkdirSync(root,{recursive:true});fs.writeFileSync(path.join(root,'draft.html'),'<!doctype html><meta name="viewport" content="width=device-width"><style>body{margin:0}#popup[hidden]{display:none}</style><button id="open" onclick="popup.hidden=false">Open</button><div id="popup" hidden><input id="value" value="10"><button id="cancel" onclick="popup.hidden=true">Cancel</button></div>');return root;}
  test('browser discovery reports an unavailable explicit executable',()=>assert.equal(findBrowser('Z:/missing-inspire-browser.exe').available,false));
  test('capture refuses nonlocal navigation before launching a browser',async()=>{const root=fixture();await assert.rejects(capture({project:root,url:'https://example.com',out:'shot.png'}),/local|localhost/i)});
  test('capture refuses writes to approved or prepared snapshots',async()=>{const root=fixture();fs.mkdirSync(path.join(root,'snapshot'));fs.writeFileSync(path.join(root,'snapshot/REVIEW_SNAPSHOT.json'),'{}');for(const out of ['docs/approved/UI01/B01/shot.png','snapshot/shot.png'])await assert.rejects(capture({project:root,url:'draft.html',out}),/immutable|approved|snapshot/i)});
  test('capture refuses arbitrary evaluation actions',async()=>{const root=fixture();await assert.rejects(capture({project:root,url:'draft.html',out:'shot.png',actions:[{type:'eval',code:'1'}]}),/action/i)});
  test('native screenshots measure exact desktop and narrow viewports and exercise local UI',{skip:process.env.INSPIRE_BROWSER_TEST!=='1',timeout:60000},async()=>{const root=fixture();for(const [width,height]of [[1280,800],[390,844]]){const out=`shot-${width}.png`;const r=await capture({project:root,url:'draft.html',out,width,height,actions:[{type:'click',selector:'#open'},{type:'fill',selector:'#value',value:'25'},{type:'assertValue',selector:'#value',value:'25'},{type:'click',selector:'#cancel'},{type:'assertHidden',selector:'#popup'}]});assert.equal(r.status,'PASS');assert.equal(r.metrics.innerWidth,width);assert.equal(r.metrics.innerHeight,height);const png=fs.readFileSync(path.join(root,out));assert.equal(png.readUInt32BE(16),width);assert.equal(png.readUInt32BE(20),height);assert.equal(r.checks.length,5);assert.equal(r.model_visual_inspection,'NOT_RECORDED');await assert.rejects(capture({project:root,url:'draft.html',out,width,height}),/exist/i)}});
  test('native capture reports browser errors and failed assertions',{skip:process.env.INSPIRE_BROWSER_TEST!=='1',timeout:60000},async()=>{const root=fixture();fs.appendFileSync(path.join(root,'draft.html'),'<script>console.error("fixture browser error")</script>');const r=await capture({project:root,url:'draft.html',out:'error.png',actions:[{type:'assertText',selector:'#open',text:'Wrong'}]});assert.equal(r.status,'FAIL');assert.ok(r.errors.some(e=>e.includes('fixture browser error')));assert.equal(r.checks.at(-1).status,'FAIL');assert.ok(fs.existsSync(path.join(root,'error.png')))});
}
