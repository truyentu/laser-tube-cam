/* Reports review model. Pure fixture arithmetic; no CAM, pricing or output producer. */
(function(root,factory){const api=factory();if(typeof module==='object'&&module.exports)module.exports=api;else root.ReportsModel=api;})(globalThis,function(){
'use strict';
const clone=x=>JSON.parse(JSON.stringify(x));
function fixture(name='native'){
 const p=(id,length,demand,section='Circle D100 · t2')=>({id,name:'Circle D'+(section.includes('D80')?'80':'100'),section,length,demand});
 const r=(id,placements,length=6000,repeats=1)=>({id,name:'Nest '+(id+1),placements,length,repeats,gap:2,tail:0,locked:id===0,revision:0,stale:false});
 const f={parts:[p(0,100,3),p(1,200,2),p(2,200,1,'Circle D80 · t2')],results:[r(0,[0,1,0]),r(1,[0,1]),r(2,[2])],current:1,selectedResults:[],stale:false,revision:0};
 if(name==='shared'){f.parts=[p(0,100,1),p(1,200,1)];f.results=[r(0,[0,1])];}
 if(['repeats','weighted'].includes(name)){f.parts=[p(0,100,7)];f.results=[r(0,[0,0],6000,3)];if(name==='weighted'){f.parts.push(p(1,1000,1));f.results.push(r(1,[1],2000));}}
 if(name==='empty')f.results=[];
 if(name==='stale')f.results[0].stale=true;
 if(name==='no-current')f.current=-1;
 if(name==='checked'){f.current=1;f.selectedResults=[0];}
 return f;
}
function aggregate(f){
 const unavailable=(status,reason)=>({status,reason,rows:[],parts:[],groups:[],stockCount:null,partCount:null,stockLength:null,span:null,remnant:null,utilization:null});
 if(!f||!Array.isArray(f.parts)||!Array.isArray(f.results))return unavailable('invalid','Report data is incomplete.');
 if(!f.results.length)return unavailable('empty','No nesting results. Complete Nest before opening a report.');
 if(f.stale||f.results.some(r=>r.stale===true||Array.isArray(r.stale)&&r.stale.length))return unavailable('stale','Nesting results are stale. Rebuild affected results before viewing report totals.');
 const parts=new Map(),seen=new Set();
 for(const p of f.parts){if(parts.has(p.id)||!Number.isFinite(p.length)||p.length<=0||!Number.isInteger(p.demand)||p.demand<0||typeof p.section!=='string')return unavailable('invalid','Source identity, length or demand is invalid.');parts.set(p.id,{...p,placed:0,unplaced:p.demand});}
 const rows=[];
 for(const r of f.results){
  if(r.id==null||seen.has(r.id)||!Array.isArray(r.placements)||!r.placements.length||!Number.isInteger(r.repeats)||r.repeats<=0||!Number.isFinite(r.length)||r.length<=0||!Number.isFinite(r.gap)||r.gap<0||!Number.isFinite(r.tail)||r.tail<0||r.tail>r.length)return unavailable('invalid','Stock identity, placements, repeats or accounting is invalid.');
  seen.add(r.id);let length=0;const counts=new Map(),sections=new Set();
  for(const id of r.placements){const p=parts.get(id);if(!p)return unavailable('invalid','A placement has no source part.');length+=p.length;counts.set(id,(counts.get(id)||0)+1);sections.add(p.section);}
  if(sections.size!==1)return unavailable('invalid','A stock contains incompatible sections.');
  const span=length+Math.max(0,r.placements.length-1)*r.gap;
  if(!Number.isFinite(span)||span>r.length-r.tail+0.001)return unavailable('invalid','Placements exceed usable stock capacity.');
  for(const [id,count]of counts)parts.get(id).placed+=count*r.repeats;
  rows.push({...r,section:[...sections][0],partCount:r.placements.length,span,remnant:r.length-span,capacity:r.length-r.tail,utilization:100*span/r.length,sourceCounts:[...counts].map(([id,count])=>({id,count})),contourCount:null,cuttingLength:null,price:null});
 }
 const partRows=[...parts.values()].map(p=>({...p,unplaced:Math.max(0,p.demand-p.placed),overplaced:Math.max(0,p.placed-p.demand)}));
 const groups=[...new Set([...partRows.map(p=>p.section),...rows.map(r=>r.section)])].map(section=>({section,parts:partRows.filter(p=>p.section===section),rows:rows.filter(r=>r.section===section),stockCount:rows.filter(r=>r.section===section).reduce((a,r)=>a+r.repeats,0)}));
 const sum=fn=>rows.reduce((a,r)=>a+fn(r)*r.repeats,0),stockLength=sum(r=>r.length),span=sum(r=>r.span),remnant=sum(r=>r.remnant);
 if(![stockLength,span,remnant,...partRows.map(p=>p.placed)].every(Number.isFinite))return unavailable('invalid','Report totals exceed numeric capacity.');
 return {status:'ready',reason:'All nesting results · read-only',parts:partRows,rows,groups,stockCount:sum(()=>1),partCount:sum(r=>r.partCount),stockLength,span,remnant,utilization:100*span/stockLength};
}
return {fixture,aggregate,clone};
});
