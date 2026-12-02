// Supplemental local browser QA: keys, focus, snapshot integrity and control bounds.
import fs from 'node:fs';import path from 'node:path';import {spawn} from 'node:child_process';import {pathToFileURL} from 'node:url';import {findBrowser,readDevToolsPort} from '../docs/skills/inspire/scripts/capture.mjs';
const out=process.argv[2],draft=process.argv[3]||'docs/drafts/tubekit/reports-v1/R01';if(!out?.startsWith('debug_output/reports-v1-20261113/')||fs.existsSync(out))throw Error('New scoped output JSON required');
if(!['docs/drafts/tubekit/reports-v1/R01','docs/drafts/tubekit/reports-v1/review/RP-R01-P1'].includes(draft))throw Error('Unexpected Reports path');
const profile=path.resolve(path.dirname(out),'supplemental-profile');if(fs.existsSync(profile))throw Error('Profile already exists');fs.mkdirSync(profile,{recursive:true});
const browser=findBrowser(),child=spawn(browser.executable,['--headless=new','--remote-debugging-address=127.0.0.1','--remote-debugging-port=0','--user-data-dir='+profile,'--no-first-run','--no-default-browser-check','about:blank'],{windowsHide:true,stdio:'ignore'});
const pause=ms=>new Promise(r=>setTimeout(r,ms));let socket,seq=0;const pending=new Map(),checks=[];
try{
 const port=await readDevToolsPort(path.join(profile,'DevToolsActivePort'));const pages=await(await fetch('http://127.0.0.1:'+port+'/json/list')).json();socket=new WebSocket(pages.find(p=>p.type==='page').webSocketDebuggerUrl);await new Promise((r,j)=>{socket.addEventListener('open',r,{once:true});socket.addEventListener('error',j,{once:true});});
 socket.addEventListener('message',e=>{const m=JSON.parse(e.data),p=pending.get(m.id);if(p){clearTimeout(p.timer);pending.delete(m.id);m.error?p.reject(Error(m.error.message)):p.resolve(m.result);}});
 const send=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq,timer=setTimeout(()=>{pending.delete(id);reject(Error('CDP timeout '+method));},15000);pending.set(id,{resolve,reject,timer});socket.send(JSON.stringify({id,method,params}));});
 const evaluate=async expression=>{const r=await send('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value;};
 const check=async(name,expression)=>{const actual=await evaluate(expression);checks.push({name,pass:actual===true,actual});if(actual!==true)throw Error(name+': '+JSON.stringify(actual));};
 const key=async(key,code,virtual,modifiers=0)=>{for(const type of ['keyDown','keyUp'])await send('Input.dispatchKeyEvent',{type,key,code,windowsVirtualKeyCode:virtual,modifiers});await pause(30);};
 await send('Page.enable');await send('Runtime.enable');await send('Emulation.setDeviceMetricsOverride',{width:1366,height:768,deviceScaleFactor:1,mobile:false});
 await send('Page.navigate',{url:pathToFileURL(path.resolve(draft,'prototype.html')).href+'?fixture=native'});
 const deadline=Date.now()+15000;while(await evaluate('document.readyState!=="complete" || !window.RPWorkspace')){if(Date.now()>deadline)throw Error('load timeout');await pause(100);}
 await evaluate('window.__before=RPWorkspace.fingerprint(); document.querySelector("#tool-file").focus();document.querySelector("#tool-file").click();document.querySelector("#file-report").click();true');
 await check('Report entry reads actual all-result snapshot','document.querySelector("#rp-status").textContent.includes("3 stocks · 6 placed parts") && document.querySelector("#app").inert');
 await check('All report controls are fully inside viewport','[...document.querySelectorAll("#rp-window button")].every(b=>{const r=b.getBoundingClientRect();return r.width>0&&r.left>=0&&r.top>=0&&r.right<=1366&&r.bottom<=768})');
 await evaluate('document.querySelector("#rp-detailed").click();document.querySelector("#rp-preview").scrollTop=400;window.__scroll=document.querySelector("#rp-preview").scrollTop;document.querySelector("#rp-quotation").click();true');
 await key('Escape','Escape',27);
 await check('Escape closes only scope notice and retains report scroll/template','!document.querySelector("#rp-notice").open && !document.querySelector("#rp-window").hidden && document.querySelector("#rp-preview").scrollTop===window.__scroll && document.querySelector("#rp-detailed").getAttribute("aria-selected")==="true"');
 await evaluate('document.querySelector("#rp-close").focus();true');await key('Tab','Tab',9,8);
 await check('Shift Tab traps within report','document.activeElement.id==="rp-preview"');
 await key('Tab','Tab',9);
 await check('Tab wraps back to first report control','document.activeElement.id==="rp-close"');
 await key('Escape','Escape',27);
 await check('Escape returns original workspace with same revisions/order/dirty/checks','document.querySelector("#rp-window").hidden && !document.querySelector("#app").inert && RPWorkspace.fingerprint()===window.__before');
 await check('Focus returns to File opener','document.activeElement.id==="tool-file"');
 await evaluate('const e=document.querySelector("#demand-0");e.value="4";e.dispatchEvent(new Event("change",{bubbles:true}));document.querySelector("#tool-file").click();document.querySelector("#file-report").click();true');
 await check('Reopen after real fixture demand edit reads stale snapshot','document.querySelector("#rp-preview").textContent.includes("stale results") && !document.querySelector("#rp-placed-total")');
 await check('Root viewport has no unwanted overflow','document.documentElement.scrollWidth===1366&&document.documentElement.scrollHeight===768');
 await send('Browser.close').catch(()=>{});
}catch(error){checks.push({name:'fatal',pass:false,error:String(error)});process.exitCode=1;}finally{
 socket?.close();for(const p of pending.values())clearTimeout(p.timer);
 const deadline=Date.now()+5000;while(child.exitCode===null&&Date.now()<deadline)await pause(50);
 if(child.exitCode===null)child.kill();
 fs.writeFileSync(out,JSON.stringify({status:checks.every(c=>c.pass)?'PASS':'FAIL',checks,agent_browser_pid:child.pid,exitCode:child.exitCode,profile},null,2));console.log(JSON.stringify(checks));
}
