const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),{createHash}=require('node:crypto');
const root=path.resolve('debug_output/inspire-upgrade'),read=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,'')),hash=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const install=read(path.join(root,'installation.json'));assert.equal(install.status,'INSTALLED');
for(const a of install.files){assert.equal(hash(path.join('docs/skills/inspire',a.file)),a.sha256);assert.equal(hash(path.join(install.destination,a.file)),a.sha256);}
for(const a of install.runtime)assert.equal(hash(path.join(install.destination,'.runtime/python',a.file)),a.sha256);
assert.ok(fs.existsSync(path.join(install.backup,'HASHES.json')));
const discovery=read('debug_output/inspire-validation/discovery.json');assert.equal(discovery.status,'DISCOVERED');assert.equal(discovery.inspire.length,1);assert.equal(discovery.inspire[0].scope,'user');assert.equal(discovery.inspire[0].enabled,true);assert.equal(discovery.errors.length,0);
fs.writeFileSync(path.join(root,'discovery.json'),JSON.stringify(discovery,null,2));
const trial=path.join(root,'trial'),snapshot=path.join(trial,'docs/drafts/TEACH01/review/B02'),manifest=read(path.join(snapshot,'REVIEW_SNAPSHOT.json'));
assert.equal(manifest.approval,'NOT_REVIEWED');for(const a of manifest.artifacts)assert.equal(hash(path.join(snapshot,a.path)),a.sha256);for(const s of manifest.sources)assert.equal(hash(path.join(trial,'docs',s.path)),s.sha256);
const registryText=fs.readFileSync(path.join(trial,'docs/APPROVALS.md'),'utf8'),registry=JSON.parse(registryText.match(/<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)```/)[1]);assert.ok(registry.screens.every(s=>!s.baseline&&s.layout==='NOT_REVIEWED'&&s.functions==='NOT_REVIEWED'));
const checks={};for(const name of ['saved-v2','closed-v2','error-v2','actions-result-v2']){const report=read(path.join(trial,'docs/drafts/TEACH01',name+'.png.json'));assert.equal(report.status,'PASS');assert.equal(report.metrics.innerWidth,1024);assert.equal(report.metrics.innerHeight,680);assert.equal(report.metrics.scrollHeight,680);assert.equal(report.image.width,1024);assert.equal(report.image.height,680);checks[name]=report.checks.length;}
for(const name of ['desktop','narrow']){const report=read(path.join(trial,'debug_output/viewer-final-'+name+'.png.json'));assert.equal(report.status,'PASS');assert.ok(report.metrics.scrollWidth<=report.metrics.innerWidth);assert.equal(report.metrics.innerWidth,name==='desktop'?1366:390);checks['viewer-'+name]=report.checks.length;}
assert.equal(checks['actions-result-v2'],12);assert.equal(checks['viewer-narrow'],15);
const entry=path.join(trial,'OPEN-REVIEW.html');for(const m of fs.readFileSync(entry,'utf8').matchAll(/href="([^"]+)"/g))assert.ok(fs.existsSync(path.resolve(path.dirname(entry),m[1])));
const result={status:'PASS',portable_files_verified:install.files.length,runtime_files_verified:install.runtime.length,discovery:{name:'inspire',scope:'user',enabled:true},trial:{status:'NOT_REVIEWED',snapshot:'TEACH01-B02',artifacts_verified:manifest.artifacts.length,checks},backup:install.backup,review:entry};
fs.writeFileSync(path.join(root,'final-verification.json'),JSON.stringify(result,null,2));console.log(JSON.stringify(result,null,2));
