import fs from 'node:fs';
import path from 'node:path';
import {spawn,spawnSync} from 'node:child_process';
import {randomUUID} from 'node:crypto';
import {fileURLToPath,pathToFileURL} from 'node:url';
import {guard} from './project.mjs';

export function findBrowser(explicit){
  const names=process.platform==='win32'?['chrome.exe','msedge.exe']:process.platform==='darwin'?['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome','/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge']:['google-chrome','chromium','chromium-browser','microsoft-edge'];
  const roots=[process.env.PROGRAMFILES,process.env['PROGRAMFILES(X86)'],process.env.LOCALAPPDATA].filter(Boolean);
  const candidates=explicit?[explicit]:[process.env.INSPIRE_BROWSER,...roots.flatMap(r=>['Google/Chrome/Application/chrome.exe','Microsoft/Edge/Application/msedge.exe'].map(p=>path.join(r,p))),...names].filter(Boolean);
  for(const candidate of candidates){if(fs.existsSync(candidate)&&fs.statSync(candidate).isFile())return {available:true,executable:path.resolve(candidate)};
    if(!candidate.includes('/')&&!candidate.includes('\\')){const r=spawnSync(process.platform==='win32'?'where.exe':'which',[candidate],{encoding:'utf8',windowsHide:true,timeout:3000});const found=r.status===0?r.stdout.trim().split(/\r?\n/)[0]:null;if(found&&fs.existsSync(found))return {available:true,executable:found};}}
  return {available:false,reason:'Chrome/Chromium/Edge not found; pass --browser or INSPIRE_BROWSER',candidates};
}
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
export async function readDevToolsPort(file,timeoutMs=15000,readText=p=>fs.readFileSync(p,'utf8')){
  const deadline=Date.now()+timeoutMs;
  while(Date.now()<deadline){
    try{const first=readText(file).split(/\r?\n/)[0];const port=Number(first);if(/^\d+$/.test(first)&&Number.isInteger(port)&&port>0&&port<=65535)return port;}
    catch(error){if(!['EBUSY','ENOENT'].includes(error.code))throw error;}
    await pause(50);
  }
  throw Error('Browser startup port file timeout');
}
function outputPath(root,value){const p=guard(root,value);if(path.relative(root,p).split(path.sep).some(x=>x.toLowerCase()==='approved'))throw Error('Approved output is immutable');for(let at=path.dirname(p);;at=path.dirname(at)){if(fs.existsSync(path.join(at,'REVIEW_SNAPSHOT.json')))throw Error('Prepared snapshot is immutable');if(at===root||at===path.dirname(at))break;}if(fs.existsSync(p)||fs.existsSync(p+'.json'))throw Error('Capture output already exists');return p;}
function navigation(root,value){
  if(!value)throw Error('A local HTML path or localhost URL is required');
  if(/^https?:/i.test(value)){const u=new URL(value);if(!['localhost','127.0.0.1','[::1]'].includes(u.hostname)||u.username||u.password)throw Error('Capture supports local files and localhost URLs only');return u.href;}
  if(/^file:/i.test(value)){const u=new URL(value),target=guard(root,fileURLToPath(u));if(!fs.statSync(target).isFile())throw Error('Missing local HTML');return pathToFileURL(target).href+u.search+u.hash;}
  if(/^[A-Za-z][A-Za-z\d+.-]*:/.test(value)&&!path.isAbsolute(value))throw Error('Capture requires a local file or localhost URL');
  const at=value.search(/[?#]/),p=at<0?value:value.slice(0,at),suffix=at<0?'':value.slice(at);const target=guard(root,p);if(!fs.statSync(target).isFile())throw Error('Missing local HTML');return pathToFileURL(target).href+suffix;
}
async function connect(url){
  if(typeof WebSocket==='undefined')throw Error('Native capture requires Node >=22 with WebSocket support');
  const socket=new WebSocket(url),pending=new Map(),listeners=new Map();let sequence=0;
  await new Promise((resolve,reject)=>{const timer=setTimeout(()=>reject(Error('CDP connection timeout')),10000);socket.addEventListener('open',()=>{clearTimeout(timer);resolve()},{once:true});socket.addEventListener('error',()=>{clearTimeout(timer);reject(Error('CDP connection failed'))},{once:true});});
  socket.addEventListener('message',event=>{const m=JSON.parse(event.data);if(m.id){const p=pending.get(m.id);if(p){clearTimeout(p.timer);pending.delete(m.id);m.error?p.reject(Error(m.error.message)):p.resolve(m.result);}}else for(const fn of listeners.get(m.method)||[])fn(m.params);});
  socket.addEventListener('close',()=>{for(const p of pending.values()){clearTimeout(p.timer);p.reject(Error('CDP disconnected'));}pending.clear();});
  return {send(method,params={}){return new Promise((resolve,reject)=>{const id=++sequence,timer=setTimeout(()=>{pending.delete(id);reject(Error('CDP timeout: '+method))},15000);pending.set(id,{resolve,reject,timer});socket.send(JSON.stringify({id,method,params}));});},on(method,fn){listeners.set(method,[...(listeners.get(method)||[]),fn]);},close:()=>socket.close()};
}
async function evaluate(cdp,expression){const r=await cdp.send('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value;}
// Arguments are serialized as data. The CLI does not accept arbitrary JavaScript.
function domAction(action){
  const el=document.querySelector(action.selector);if(!el)throw Error('Selector not found: '+action.selector);
  const hidden=()=>el.hidden||getComputedStyle(el).display==='none'||getComputedStyle(el).visibility==='hidden'||el.getClientRects().length===0;
  if(action.type==='assertHidden'){if(!hidden())throw Error('Expected hidden: '+action.selector);return true;}
  if(action.type==='waitFor')return !hidden();
  if(hidden())throw Error('Element is hidden: '+action.selector);
  if(action.type==='click'){if(el.disabled)throw Error('Element disabled');el.click();}
  else if(action.type==='fill'){if(!['INPUT','TEXTAREA','SELECT'].includes(el.tagName)||el.disabled||el.readOnly)throw Error('Element is not editable');const proto=el.tagName==='INPUT'?HTMLInputElement.prototype:el.tagName==='TEXTAREA'?HTMLTextAreaElement.prototype:HTMLSelectElement.prototype;Object.getOwnPropertyDescriptor(proto,'value').set.call(el,String(action.value));el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));}
  else if(action.type==='assertText'){if(!el.textContent.includes(String(action.text)))throw Error('Expected text: '+action.text);}
  else if(action.type==='assertValue'){if(el.value!==String(action.value))throw Error('Expected value: '+action.value+', actual: '+el.value);}
  return true;
}
export async function capture({project='.',url,out,browser,width=1280,height=800,full=false,actions=[]}){
  const root=fs.realpathSync(path.resolve(project)),target=navigation(root,url),output=outputPath(root,out);
  if(!Number.isInteger(width)||!Number.isInteger(height)||Math.min(width,height)<100||Math.max(width,height)>8192)throw Error('Invalid capture viewport');
  if(!Array.isArray(actions)||actions.some(a=>!['click','fill','assertText','assertValue','assertHidden','waitFor'].includes(a.type)||typeof a.selector!=='string'||!a.selector))throw Error('Unsupported action or missing selector');
  const executable=findBrowser(browser);if(!executable.available)throw Error(executable.reason);
  const profile=guard(root,path.join('debug_output/inspire-browser',randomUUID()));fs.mkdirSync(profile,{recursive:true});
  const log=fs.openSync(path.join(profile,'browser.log'),'a'),child=spawn(executable.executable,['--headless=new','--remote-debugging-address=127.0.0.1','--remote-debugging-port=0','--user-data-dir='+profile,'--no-first-run','--no-default-browser-check','about:blank'],{windowsHide:true,stdio:['ignore',log,log]});fs.closeSync(log);
  let spawnError;child.on('error',e=>{spawnError=e});let cdp;const checks=[],errors=[];
  try{
    const portFile=path.join(profile,'DevToolsActivePort'),deadline=Date.now()+15000;while(!fs.existsSync(portFile)){if(spawnError)throw spawnError;if(child.exitCode!==null)throw Error('Browser exited; inspect '+path.join(profile,'browser.log'));if(Date.now()>deadline)throw Error('Browser startup timeout; inspect '+path.join(profile,'browser.log'));await pause(100);}
    const port=await readDevToolsPort(portFile);
    const endpoint='http://127.0.0.1:'+port;const pages=await (await fetch(endpoint+'/json/list')).json(),page=pages.find(p=>p.type==='page');if(!page?.webSocketDebuggerUrl)throw Error('No local browser page');
    cdp=await connect(page.webSocketDebuggerUrl);cdp.on('Runtime.exceptionThrown',p=>errors.push(p.exceptionDetails.exception?.description||p.exceptionDetails.text));cdp.on('Runtime.consoleAPICalled',p=>{if(p.type==='error')errors.push(p.args.map(a=>a.value??a.description).join(' '))});cdp.on('Network.loadingFailed',p=>{if(!p.canceled)errors.push(p.errorText)});
    await cdp.send('Page.enable');await cdp.send('Runtime.enable');await cdp.send('Network.enable');await cdp.send('Emulation.setDeviceMetricsOverride',{width,height,deviceScaleFactor:1,mobile:false});
    const nav=await cdp.send('Page.navigate',{url:target});if(nav.errorText)throw Error(nav.errorText);
    const readyBy=Date.now()+15000;while(await evaluate(cdp,'document.readyState')!=='complete'){if(Date.now()>readyBy)throw Error('Document load timeout');await pause(100);}
    await evaluate(cdp,'document.fonts.ready.then(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))).then(()=>true)');
    for(const action of actions){try{const expression='('+domAction.toString()+')('+JSON.stringify(action)+')';if(action.type==='waitFor'){const deadline=Date.now()+Math.min(15000,Number(action.timeout_ms)||5000);let last;while(Date.now()<deadline){try{if(await evaluate(cdp,expression)){last=null;break;}}catch(e){last=e;}await pause(100);}if(last||Date.now()>=deadline)throw last||Error('waitFor timeout');}else await evaluate(cdp,expression);checks.push({...action,status:'PASS'});}catch(e){checks.push({...action,status:'FAIL',error:e.message});break;}}
    await evaluate(cdp,'new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))).then(()=>true)');
    const metrics=await evaluate(cdp,'({innerWidth,innerHeight,devicePixelRatio,scrollWidth:document.documentElement.scrollWidth,scrollHeight:document.documentElement.scrollHeight,brokenImages:[...document.images].filter(i=>!i.complete||i.naturalWidth===0).map(i=>i.getAttribute("src"))})');
    if(metrics.innerWidth!==width||metrics.innerHeight!==height)errors.push('Actual viewport does not match requested dimensions');if(metrics.brokenImages.length)errors.push('Broken images: '+metrics.brokenImages.join(', '));
    const shot=await cdp.send('Page.captureScreenshot',{format:'png',fromSurface:true,captureBeyondViewport:full,...(full?{clip:{x:0,y:0,width:Math.max(width,metrics.scrollWidth),height:Math.max(height,metrics.scrollHeight),scale:1}}:{})});
    const bytes=Buffer.from(shot.data,'base64'),image={width:bytes.readUInt32BE(16),height:bytes.readUInt32BE(20)};if(!full&&(image.width!==width||image.height!==height))errors.push('Native image dimensions do not match viewport');
    fs.mkdirSync(path.dirname(output),{recursive:true});fs.writeFileSync(output,bytes,{flag:'wx'});
    const report={status:errors.length||checks.some(c=>c.status==='FAIL')?'FAIL':'PASS',url:target,browser:executable.executable,requested_viewport:{width,height,deviceScaleFactor:1},metrics,image,full,checks,errors,profile,output,model_visual_inspection:'NOT_RECORDED'};
    fs.writeFileSync(output+'.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});return report;
  }finally{if(cdp){try{await cdp.send('Browser.close')}catch{}cdp.close();}if(child.exitCode===null)child.kill();}
}
