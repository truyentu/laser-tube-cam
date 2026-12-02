import fs from 'node:fs';
import crypto from 'node:crypto';
import {browser} from './ui-review-browser.mjs';
const d='docs/drafts/tubekit-view/R01', suffix=process.argv.includes('--r2')?'-r2':process.argv.includes('--final')?'-final':'';
const data=JSON.parse(fs.readFileSync(d+'/REVIEW-DATA.json','utf8'));
const b=await browser(),checks=[],captures=[];
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
async function assert(name,expression){const value=await b.evaluate(expression);checks.push({name,status:value?'PASS':'FAIL'});if(!value)throw Error(name);}
async function ready(){await b.evaluate("new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))");await assert('View fixture ready',"document.documentElement.dataset.viewReady==='true'");}
async function open(){await b.navigate(d+'/prototype.html');await ready();}
try{
 for(const v of data.variants){await b.navigate(d+'/'+v.draft.html);await ready();
  await assert(v.state+' viewport',"innerWidth===1366&&innerHeight===768&&devicePixelRatio===1");
  await assert(v.state+' no overflow',"document.documentElement.scrollWidth===1366&&document.documentElement.scrollHeight===768");
  if(['advanced','invalid'].includes(v.state))await assert(v.state+' labels contained',"(()=>{const d=document.querySelector('.view-advanced').getBoundingClientRect();return [...document.querySelectorAll('.view-advanced fieldset label')].every(x=>{const r=x.getBoundingClientRect();return r.left>=d.left&&r.right<=d.right&&r.bottom<=d.bottom-39;})&&[...document.querySelectorAll('.view-advanced input[type=checkbox],.view-advanced input[type=radio]')].every(x=>x.getBoundingClientRect().width===13);})()");
  if(v.state==='empty')await assert('Empty geometry-dependent entries disabled',"['normal','processing','travel','section','unclosed','highlightLead','layout'].every(k=>document.getElementById('display-'+k).disabled)&&!document.querySelector('#view-overlay')");
  const files=await b.evaluate("[...document.images].filter(i=>!i.complete||!i.naturalWidth).map(i=>i.src)");if(files.length)throw Error('Broken images');
  const file=d+'/screens'+suffix+'/'+v.state+'.png';await b.capture(file);captures.push({state:v.state,file,sha256:sha(file),viewport:[1366,768],dpr:1});console.log('Captured '+v.state);
 }
 await open();await b.click('#tool-select');await b.click('#select-all');await assert('Select all qualified fixture refs',"ViewReview.snapshot().fixture.selected.length===2");
 await b.click('#tool-select');await b.click('#select-reverse');await assert('Reverse all yields none',"ViewReview.snapshot().fixture.selected.length===0");
 await b.click('#tool-select');await b.click('#select-layer');await b.click('#select-layer-1');await assert('Layer query selects without assignment',"ViewReview.snapshot().fixture.selected.length===2&&ViewFixture.contours().every(c=>c.layer===1)");
 await b.click('#tool-select');await b.click('#select-advanced');await b.click('#type-hole');await b.click('#advanced-cancel');await assert('Staged Cancel retains selection',"ViewReview.snapshot().fixture.selected.length===2&&!document.querySelector('#view-advanced')");
 await b.click('#tool-select');await b.click('#select-advanced');await b.fill('#filter-min','200');await b.fill('#filter-max','100');await b.click('#advanced-confirm');await assert('Invalid advanced retains old selection',"!document.querySelector('#advanced-error').hidden&&ViewReview.snapshot().fixture.selected.length===2");
 await b.fill('#filter-min','0');await b.fill('#filter-max','200');await b.click('[name=range][value=between]');await b.click('#type-cutoff');await b.click('#advanced-confirm');await assert('Valid Advanced commits matched set',"!document.querySelector('#view-advanced')&&ViewReview.snapshot().fixture.selected.length===2");
 await b.evaluate('window.beforeView=JSON.stringify([ViewFixture.snapshot().contentRevision,ViewFixture.snapshot().craftRevision,ViewFixture.contours()])');
 await b.click('#tool-display');await b.click('#display-showBody');await assert('Rendering toggles actual fixture body',"!document.querySelector('.cv-solid')&&!ViewReview.snapshot().fixture.showBody");
 await b.click('#tool-display');await b.click('#display-showBody');await b.click('#tool-view');await b.click('#camera-front');await assert('Front preset retains selection',"ViewReview.snapshot().fixture.camera==='front'&&ViewReview.snapshot().fixture.selected.length===2");
 await b.click('#tool-display');await b.click('#display-theme');await b.click('#theme-dark');await assert('Dark preference',"document.body.classList.contains('view-dark')");
 await b.click('#tool-display');await b.click('#display-theme');await b.click('#theme-light');await b.click('#tool-display');await b.click('#display-language');await assert('English V1 other language explicit disabled',"document.querySelector('#language-other').disabled");await b.key('Escape','Escape',27);
 await assert('View controls preserve content/Craft/bindings',"window.beforeView===JSON.stringify([ViewFixture.snapshot().contentRevision,ViewFixture.snapshot().craftRevision,ViewFixture.contours()])");
 await b.click('#tool-view');await b.click('#camera-full');await b.click('#tool-measure');await b.click('#measure-p1');await assert('Measure first point pending',"ViewReview.snapshot().measuring&&ViewReview.snapshot().points.length===1");await b.key('Escape','Escape',27);await assert('Escape clears pending measurement',"!ViewReview.snapshot().measuring&&ViewReview.snapshot().points.length===0");
 await b.click('#tool-measure');await b.click('#measure-p1');await b.click('#measure-p2');await assert('Two model fixture points produce distance/deltas',"ViewReview.snapshot().lastMeasurement.distance===200&&ViewReview.snapshot().lastMeasurement.delta.join(',')==='200,0,0'&&!ViewReview.snapshot().measuring");
 await assert('Measurement never edits document',"window.beforeView===JSON.stringify([ViewFixture.snapshot().contentRevision,ViewFixture.snapshot().craftRevision,ViewFixture.contours()])");
 await b.evaluate("ViewReview.beginMeasure();ViewReview.measurePick(0);document.querySelector('#viewport').dispatchEvent(new MouseEvent('contextmenu',{bubbles:true,cancelable:true}))");await assert('Right click cancels measure',"!ViewReview.snapshot().measuring&&ViewReview.snapshot().points.length===0");
 await b.evaluate("ViewReview.beginMeasure();ViewReview.measurePick(0);CVReview.context('result')");await assert('Context clears measurement state',"!ViewReview.snapshot().measuring&&ViewReview.snapshot().points.length===0&&!document.querySelector('#view-measure-tooltip')");
 await b.evaluate("ViewReview.showAdvanced();CVReview.context('empty');document.querySelector('#advanced-confirm').click()");await assert('Context race rejected',"document.querySelector('#advanced-error').textContent.includes('Context changed')");
 await b.capture(d+'/workflow-checks'+suffix+'.png');
 if(b.errors.length)throw Error(b.errors.join('\n'));
 console.log('PASS '+checks.length+' checks; '+captures.length+' states');
}finally{
 fs.writeFileSync(d+'/QA-REPORT'+suffix+'.json',JSON.stringify({status:checks.every(x=>x.status==='PASS')&&captures.length===14&&!b.errors.length?'PASS':'FAIL',checks,captures,browserErrors:b.errors,productTestRun:false},null,2)+'\n');await b.close();
}
