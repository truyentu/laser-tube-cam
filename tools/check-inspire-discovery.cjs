// Read-only Codex protocol query. Never starts a thread or calls a model.
const {spawn} = require('node:child_process');
const path = require('node:path');
const fs = require('node:fs');
const exe = process.argv[2];
if (!exe || !fs.existsSync(exe)) throw new Error('Supply the installed Codex executable');
const cwd = path.resolve(__dirname, '..');
const child = spawn(exe, ['app-server','--listen','stdio://'], {cwd,windowsHide:true,stdio:['pipe','pipe','pipe']});
let buffer = '', errors = '', done = false;
const timer = setTimeout(() => finish(new Error('Timed out reading skills/list')), 45000);
function finish(error, result) {
  if (done) return;
  done = true; clearTimeout(timer);
  child.stdin.end(); child.kill();
  if (error) { console.error(error.message); if (errors) console.error(errors.slice(-2000)); process.exitCode=1; }
  else {
    fs.writeFileSync(path.join(cwd,'debug_output/inspire-validation/discovery.json'),JSON.stringify(result,null,2));
    console.log(JSON.stringify(result,null,2));
  }
}
function send(value) { child.stdin.write(JSON.stringify(value)+'\n'); }
child.on('error', error => finish(error));
child.on('exit', code => { if (!done) finish(new Error(`Codex app-server exited: ${code}`)); });
child.stderr.on('data', data => { errors += data.toString(); });
child.stdout.on('data', data => {
  buffer += data.toString();
  let newline;
  while ((newline=buffer.indexOf('\n')) !== -1) {
    const line=buffer.slice(0,newline); buffer=buffer.slice(newline+1);
    let message; try { message=JSON.parse(line); } catch { continue; }
    if (message.id===1) {
      if (message.error) return finish(new Error(JSON.stringify(message.error)));
      send({method:'initialized'});
      send({id:2,method:'skills/list',params:{cwds:[cwd],forceReload:true}});
    }
    if (message.id===2) {
      if (message.error) return finish(new Error(JSON.stringify(message.error)));
      const groups=message.result?.data || [];
      const skills=groups.flatMap(g=>g.skills || []);
      const inspire=skills.filter(s=>s.name==='inspire');
      const personal=skills.filter(s=>String(s.path).replace(/\\/g,'/').includes('/.agents/skills/'));
      const relevantErrors=groups.flatMap(g=>g.errors || []).filter(e=>JSON.stringify(e).includes('inspire'));
      finish(null,{status:inspire.length===1 && relevantErrors.length===0?'DISCOVERED':'NOT_DISCOVERED',
        inspire,personalSkillCount:personal.length,errors:relevantErrors});
    }
  }
});
send({id:1,method:'initialize',params:{clientInfo:{name:'inspire_validation',title:'Inspire skill validation',version:'1.0'}}});
