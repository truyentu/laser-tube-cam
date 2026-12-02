import {browser} from './ui-review-browser.mjs';
const b=await browser();
try{
 await b.navigate('docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html');
 await b.evaluate("document.querySelector('#show-live').scrollIntoView({block:'center'})");
 await b.click('#show-live');
 await b.evaluate('new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))');
 console.log(JSON.stringify(await b.evaluate("({state:inspire.getState(),liveHidden:document.querySelector('#live-stage').hidden,src:document.querySelector('#draft-frame').src,contentDocument:!!document.querySelector('#draft-frame').contentDocument})")));
 const frames=await b.send('Page.getFrameTree');console.log(JSON.stringify(frames));
 const frame=frames.frameTree.childFrames?.[0]?.frame;
 if(frame){const world=await b.send('Page.createIsolatedWorld',{frameId:frame.id,worldName:'merge-review-diagnostic'});console.log(JSON.stringify(await b.send('Runtime.evaluate',{expression:"({ready:document.readyState,mergeReady:document.documentElement.dataset.manualMergeReady,title:document.title})",contextId:world.executionContextId,returnByValue:true})));}
 console.log(JSON.stringify(b.errors));
}finally{await b.close();}
