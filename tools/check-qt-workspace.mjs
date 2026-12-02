// Acceptance of actual Qt widget structure/geometry, not source-string tests or visual acceptance.
import fs from 'node:fs';
const directory=process.argv[2]; if(!directory) throw Error('Pass a captured attempt directory');
const report=JSON.parse(fs.readFileSync(directory+'/layout.json','utf8')), checks=[];
const widgets=report.namedWidgets||[];
function check(label,condition,actual){checks.push({label,status:condition?'PASS':'FAIL',actual});}
function rect(name,expected){const w=widgets.find(w=>w.name===name&&w.visible);const r=w?.rect;check(name,r&&['x','y','width','height'].every((k,i)=>r[k]===expected[i]),r||'missing');}
check('exact client',report.window.geometry.width===1366&&report.window.geometry.height===768,report.window.geometry);
check('actual captured Qt + OCCT',report.capture?.status==='CAPTURED_VISUAL_CHECK_REQUIRED'&&report.capture?.occtFramebuffer,report.capture);
rect('camTitleBar',[0,0,1366,27]);rect('camRibbon',[0,27,1366,105]);
rect('camLibrary',[0,132,296,613]);rect('camCenter',[299,132,1037,613]);
rect('camViewportRegion',[299,132,1037,464]);rect('camLayers',[1339,132,27,613]);
rect('camBottomPanes',[299,600,1037,145]);rect('camStatus',[0,745,1366,23]);
const groups=widgets.filter(w=>w.name.startsWith('ribbonGroup-')&&w.visible).sort((a,b)=>a.rect.x-b.rect.x);
check('eight groups in approved order',JSON.stringify(groups.map(w=>w.name))===JSON.stringify(['View','Part correction','Graphic process','Nest','Sort','Process','File','Help'].map(n=>'ribbonGroup-'+n)),groups.map(w=>w.name));
check('ribbon buttons not clipped',(report.visibleRibbonButtons||[]).length===24&&(report.visibleRibbonButtons||[]).every(b=>b.insideRibbon),report.visibleRibbonButtons?.length);
const swatches=widgets.filter(w=>/^viewLayer[1-8]$/.test(w.name)&&w.visible);
check('8 swatches',swatches.length===8,swatches.length);
check('swatch geometry',swatches.every(w=>w.rect.width===22&&w.rect.height===23),swatches.map(w=>w.rect));
check('approved seven headers',JSON.stringify(report.resultsHeaders)===JSON.stringify(['Name','Repeats','Parts / stock','Stock mm','Remnant mm','Utilization','Lock']),report.resultsHeaders);
for(const interaction of report.interactionChecks||[])check(interaction.label,interaction.pass,interaction.pass);
check('interaction evidence exists',(report.interactionChecks||[]).length===4,report.interactionChecks?.length);
const playback=widgets.find(w=>w.name==='camPlayback'&&w.visible);
check('playback inside viewport lower edge',playback&&playback.rect.x===310&&playback.rect.y===545&&playback.rect.width===1015&&playback.rect.height===43,playback?.rect||'missing');
const results=widgets.find(w=>w.name==='camResults'&&w.visible), log=widgets.find(w=>w.name==='camLog'&&w.visible);
check('side-by-side Results/Log 65/35',results&&log&&results.rect.x===299&&log.rect.x>results.rect.x+results.rect.width&&results.rect.y===log.rect.y&&Math.abs(results.rect.width/(results.rect.width+log.rect.width)-.65)<.003,{results:results?.rect,log:log?.rect});
const outcome={status:checks.every(c=>c.status==='PASS')?'PASS':'FAIL',scope:'Actual Qt shell structure/geometry only; image must be opened and compared separately',checks};
fs.writeFileSync(directory+'/SHELL-CHECKS.json',JSON.stringify(outcome,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(outcome,null,2));process.exitCode=outcome.status==='PASS'?0:1;
