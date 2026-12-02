import fs from 'node:fs';
import {browser} from './ui-review-browser.mjs';
const b=await browser(),out='debug_output/part-correction-r01-final';
try{
 await b.navigate('docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html?variant=PC-manual');
 await b.click('#show-live');
 await b.evaluate('new Promise(resolve=>setTimeout(resolve,600))');
 const frameTree=await b.send('Page.getFrameTree');
 const parent=await b.evaluate("(()=>{const f=document.querySelector('#draft-frame');let access;try{access={document:!!f.contentDocument,window:!!f.contentWindow,ready:f.contentWindow.document.documentElement.dataset.pcReady}}catch(e){access={error:String(e)}}return{access,src:f.src,hidden:document.querySelector('#live-stage').hidden}})()");
 const frameId=frameTree.frameTree.childFrames?.[0]?.frame.id;
 let child;
 if(frameId){const world=await b.send('Page.createIsolatedWorld',{frameId,worldName:'diagnose-PC'});child=await b.send('Runtime.evaluate',{contextId:world.executionContextId,expression:"({url:location.href,ready:document.documentElement.dataset.pcReady,text:document.body.innerText.slice(-300)})",returnByValue:true});}
 await b.capture(out+'/diagnose-live-settled.png');
 const report={parent,frameTree,child,errors:b.errors};fs.writeFileSync(out+'/DIAGNOSE.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));
}finally{await b.close();}
