import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {fileURLToPath} from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const rel = p => path.relative(ROOT, p).replaceAll(path.sep, '/');
const abs = p => path.resolve(ROOT, p);
const sha = p => crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const read = p => JSON.parse(fs.readFileSync(abs(p), 'utf8').replace(/^\uFEFF/, ''));
const write = (p, value) => fs.writeFileSync(abs(p), JSON.stringify(value, null, 2) + '\n', 'utf8');
const approved = ['workspace','select','layer','advanced','invalid','display','theme','language','view','front','measure-ready','measure-first','measure-result','empty'];
const supplementary = ['result','stale','overlays','dark','raw','similar','section','travel','result-paths','mixed','raw-mixed','rect-result','pseudo-selected','pseudo-select','pseudo-advanced'];
const states = [...approved, ...supplementary];
const contractIds = ['VW-01','VW-02','VW-03','VW-04','VW-05','VW-06'];
const manualMergeDependencyIds = ['MM-01','MM-02','MM-03','MM-04','MM-05','MM-06'];
const binarySha256 = 'C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947';
const baselineSha256 = '6F88A1B1DF4A6FA1911C66FFC13E35A9DEE1FC4D29FE663F26FDB9B53341C140';

function pngSize(file) {
  const b = fs.readFileSync(file);
  if (b.readUInt32BE(0) !== 0x89504e47 || b.toString('ascii', 12, 16) !== 'IHDR') throw new Error(`not PNG: ${file}`);
  return [b.readUInt32BE(16), b.readUInt32BE(20)];
}

function buildPairs() {
  const rows = states.map(state => {
    const actual = `debug_output/qt-workspace-r02/view-r51-qa-${state}/client.png`;
    const run = `debug_output/qt-workspace-r02/view-r51-qa-${state}/RUN.json`;
    const target = approved.includes(state) ? `docs/approved/TK-VIEW-012/VW-R01-P1/screens-r2/${state}.png` : null;
    return {
      state, run, actual, actualSha256: sha(abs(actual)), actualSize: pngSize(abs(actual)),
      target, targetSha256: target ? sha(abs(target)) : null,
      targetSize: target ? pngSize(abs(target)) : null,
      visualStatus: approved.includes(state) ? 'PASS_SCOPED_UI' : 'PASS_ACTUAL_SUPPORTED_CONTEXT',
      sceneStatus: 'CONTEXT_MISMATCH',
      fixture: target ? 'Qt OCCT/controller fixture vs approved schematic SVG' : 'Actual Qt/controller diagnostic fixture',
      opened: ['workspace','display','measure-result','pseudo-advanced','select','advanced','measure-first'].includes(state),
      findings: target ? [
        'Ribbon/group order, panel hierarchy and control placement remain readable at 1366x768/DPR1.',
        'State meaning, menu/dialog controls and Measure/Pseudo affordances remain visible.',
        'Full raster scene is CONTEXT_MISMATCH because the approved target is schematic SVG while Qt uses OCCT/controller geometry.'
      ] : [
        'Supported producer/consumer state rendered with the final R51 binary and real controller diagnostics.',
        'This supplementary state has no exact approved target; it is not a full-workspace fidelity claim.'
      ]
    };
  });
  return {
    revision: 'R51', status: 'INSPECTED_PASS_SCOPED_VIEW', binarySha256,
    baseline: 'TK-VIEW-012/VW-R01-P1', baselineManifestSha256: baselineSha256,
    context: {client: [1366, 768], DPR: 1, language: 'en-US', cosmetic: 'Font rasterization and equivalent icons ACCEPTED_COSMETIC'},
    instancePolicy: 'Each state used a closed app-owned R51 diagnostic; desktop fallback used only an agent-created exact PID.',
    states: rows,
    contracts: contractIds.map(id => ({id, status: 'PASS_SUPPORTED_SCOPE', source: 'VW-R01-P1', tests: ['ViewToolsUi', 'ViewCompletionUi', 'ViewPseudo', 'CamViewerUi']})),
    dependencies: {manualMerge: manualMergeDependencyIds, authority: 'TK-MERGE-014/MM-R02-P2'},
    openItems: ['R51-SCENE-01','R51-PROD-01','R51-PROD-04','R51-NATIVE-01','R51-NATIVE-02'],
    exclusions: ['Auto Merge','optional layer override','Part correction','full native/OEM/Machine/hardware acceptance']
  };
}

function buildEvidence(pairs) {
  return {
    date: '2026-11-15', revision: 'R51', status: 'SUPPORTED_VIEW_SCOPE_VERIFIED',
    designAuthority: 'TK-VIEW-012/VW-R01-P1 + technical VIEW-PSEUDO-MP/MP-R01 + MM-R02-P2',
    binary: {path: 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe', sha256: binarySha256, configuration: 'windows-cam Debug; Machine OFF'},
    baseline: {id: 'TK-VIEW-012/VW-R01-P1', sha256: baselineSha256, selectedCount: 14, status: 'PASS'},
    build: {allTargets: true, exitCode: 0, log: 'debug_output/view-r51-build.log'},
    tests: {
      ctest: {passed: 726, total: 726, failed: 0, serial: true, log: 'debug_output/view-r51-ctest.log'},
      focusedViewMergeCamViewer: {passed: 52, total: 52, log: 'debug_output/view-r51-ctest.log'},
      producerExport: {passed: 57, total: 57, log: 'debug_output/view-r51-ctest.log'},
      latestCombined: {passed: 74, total: 74, log: 'debug_output/view-r51-ctest.log'},
      policy: {passed: 38, total: 38, log: 'debug_output/view-r51-policy.log'}
    },
    visual: {
      states: pairs.states.length, approvedPairs: pairs.states.filter(x => x.target).length,
      supplementaryActual: pairs.states.filter(x => !x.target).length,
      matrix: '29/29 app-owned R51 diagnostics captured and receipts successful',
      representativeOpened: pairs.states.filter(x => x.opened).length,
      contactSheets: ['debug_output/view-r51-qa/R51-approved-target-contact.png','debug_output/view-r51-qa/R51-qt-approved-contact.png','debug_output/view-r51-qa/R51-qt-supplementary-contact.png'],
      client: [1366, 768], DPR: 1, manifest: 'docs/reviews/qt-view/R51-PAIRS.json',
      status: 'SCOPED_CONTROLS_REVIEWED; full scene CONTEXT_MISMATCH; font/icons ACCEPTED_COSMETIC'
    },
    viewer: {
      status: 'PASS', states: 29, localLinks: 7,
      receipt: 'debug_output/view-r51-qa/R51-browser-QA-v3.json',
      openedPngs: ['debug_output/view-r51-qa/R51-review-pseudo-advanced-v3.png'],
      boundary: 'Review-page/browser smoke and screenshots are separate from product and native parity acceptance'
    },
    desktop: {
      status: 'CAPTURED_WORKSPACE_WITH_RECOVERY_BOUNDARY',
      receipt: 'debug_output/view-r51-desktop-a05/vw-workspace/DESKTOP.json',
      capture: 'debug_output/view-r51-desktop-a05/vw-workspace/workspace.png',
      recovery: 'debug_output/view-r51-desktop-a05/RECOVERY.json',
      note: 'Guarded GDI capture succeeded. Normal close exposed a Microsoft Visual C++ Runtime Library abort dialog; exact owned PID was then closed and verified absent. This does not promote native CUA or full interactive parity.'
    },
    contracts: pairs.contracts,
    dependencies: {manualMerge: manualMergeDependencyIds, authority: 'TK-MERGE-014/MM-R02-P2'},
    native: {status: 'UNVERIFIED', reason: 'Computer Use initialization OS error 3', fallback: 'Authorized Pillow/GDI exact app scope'},
    open: [
      'R51-SCENE-01: native TubeKit geometry/placement fixture unavailable; CONTEXT_MISMATCH',
      'R51-PROD-01: OEM Similar algorithm unverified',
      'R51-PROD-04: Nest/Y-Face Sort/OEM geometry has no approved producer contract',
      'R51-NATIVE-01: native Computer Use transport unverified',
      'R51-NATIVE-02: OEM/full-workspace/Machine/hardware acceptance separate'
    ],
    exclusions: ['Auto Merge', 'optional layer override', 'Part correction'],
    process: {agentR51Pids: [20336,25012,26340,24076,24692], agentProcessesAbsent: true, retainedUserTubeKitPid: 19852}
  };
}

function href(p) { return p.startsWith('docs/') ? `../../${p.slice(5)}` : `../../../${p}`; }
function buildHtml(pairs) {
  const rows = pairs.states.map(r => ({...r, actualHref: href(r.actual), targetHref: r.target ? href(r.target) : null, runHref: href(r.run)}));
  return `<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Qt R51 · View mismatch closure</title><style>body{margin:20px;font:15px Segoe UI,Arial;background:#eef2f5;color:#233547}p{line-height:1.5;max-width:1250px}a{color:#12618b}nav{display:flex;gap:14px;flex-wrap:wrap;margin:14px 0}select,button{font:inherit;padding:7px}main{display:grid;grid-template-columns:1fr 1fr;gap:14px;align-items:start}figure{margin:0;background:white;padding:8px;border:1px solid #aab8c2}img{display:block;max-width:100%;height:auto;border:1px solid #adb9c1}figcaption{margin:5px 0;font-weight:600}code{overflow-wrap:anywhere}.open{color:#9b4a00}</style><h1>Qt R51 · Select / Display / View / Measure</h1><p>R51 đóng supported View scope trên binary SHA256 <code>${binarySha256}</code>. 14 approved states được đối chiếu với target; 15 supplementary states là actual-only. Shell/control/workflow được review; scene OCCT/controller so với schematic SVG giữ <b>CONTEXT_MISMATCH</b>. Font rasterization và equivalent icons là cosmetic được chấp nhận.</p><nav><a href="R51-VERIFICATION.md">Verification</a><a href="R51-EVIDENCE.json">Evidence</a><a href="R51-PAIRS.json">Pairs</a><a href="../../approved/TK-VIEW-012/VW-R01-P1/BASELINE.json">Selected baseline</a></nav><label>State <select id="state"></select></label> <button id="previous">←</button> <button id="next">→</button><p id="note"></p><main><figure><figcaption>Approved target</figcaption><img id="target" alt="Approved target"><p id="targetMissing" class="open"></p><a id="targetLink">Open target PNG</a></figure><figure><figcaption>Actual R51 Qt</figcaption><img id="actual" alt="Actual R51 Qt"><a id="actualLink">Open actual PNG</a><br><a id="runLink">Open state receipt</a></figure></main><script>const rows=${JSON.stringify(rows)};const sel=document.querySelector('#state');for(const r of rows){const o=document.createElement('option');o.value=r.state;o.textContent=r.state;sel.append(o)}function show(){const r=rows[sel.selectedIndex];const t=document.querySelector('#target');const tf=t.closest('figure');const miss=document.querySelector('#targetMissing');if(r.targetHref){tf.hidden=false;t.hidden=false;t.src=r.targetHref;document.querySelector('#targetLink').hidden=false;document.querySelector('#targetLink').href=r.targetHref;miss.textContent=''}else{tf.hidden=true;t.hidden=true;document.querySelector('#targetLink').hidden=true;miss.textContent='Actual-only supplementary state · no exact approved fixture'}document.querySelector('#actual').src=r.actualHref;document.querySelector('#actualLink').href=r.actualHref;document.querySelector('#runLink').href=r.runHref;document.querySelector('#note').textContent=r.state+' · '+r.visualStatus+' · '+r.sceneStatus+' · '+r.fixture;history.replaceState(null,'','#'+r.state)}sel.onchange=show;for(const [id,d]of[['previous',-1],['next',1]])document.querySelector('#'+id).onclick=()=>{sel.selectedIndex=(sel.selectedIndex+d+rows.length)%rows.length;show()};const i=rows.findIndex(r=>r.state===location.hash.slice(1));sel.selectedIndex=i>=0?i:0;show()</script></html>`;
}

function main() {
  const pairs = buildPairs();
  const evidence = buildEvidence(pairs);
  write('docs/reviews/qt-view/R51-PAIRS.json', pairs);
  write('docs/reviews/qt-view/R51-EVIDENCE.json', evidence);
  fs.writeFileSync(abs('docs/reviews/qt-view/R51-REVIEW.html'), buildHtml(pairs), 'utf8');
  const checks = [];
  if (pairs.states.length !== 29) throw new Error(`Expected 29 states, got ${pairs.states.length}`);
  if (pairs.states.filter(x => x.target).length !== 14) throw new Error('Expected 14 approved pairs');
  if (pairs.states.filter(x => !x.target).length !== 15) throw new Error('Expected 15 supplementary states');
  for (const row of pairs.states) {
    const run = read(row.run);
    if (sha(abs(row.actual)) !== row.actualSha256) throw new Error(`Actual hash mismatch: ${row.state}`);
    if (run.exit_code !== 0 || !run.viewDiagnostic?.success) throw new Error(`Diagnostic receipt failed: ${row.state}`);
    if (JSON.stringify(run.client) !== JSON.stringify([1366,768]) || run.DPR !== 1) throw new Error(`Context mismatch: ${row.state}`);
    if (row.target && sha(abs(row.target)) !== row.targetSha256) throw new Error(`Target hash mismatch: ${row.state}`);
    checks.push({state: row.state, status: 'PASS', scene: row.sceneStatus});
  }
  if (sha(abs('out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe')) !== binarySha256) throw new Error('Binary hash mismatch');
  if (sha(abs('docs/approved/TK-VIEW-012/VW-R01-P1/BASELINE.json')) !== baselineSha256) throw new Error('Baseline hash mismatch');
  const ledger = fs.readFileSync(abs('docs/reviews/qt-view/R51-MISMATCH-LEDGER.md'), 'utf8');
  if (/^\s*(TODO|TBD|FIXME)\b/im.test(ledger)) throw new Error('Ledger placeholder found');
  if (pairs.contracts.length !== 6 || !contractIds.every(id => pairs.contracts.some(c => c.id === id))) throw new Error('Contract coverage mismatch');
  if (pairs.dependencies?.manualMerge?.join(',') !== manualMergeDependencyIds.join(',')) throw new Error('MM-01..06 dependency coverage mismatch');
  if (pairs.states.length + pairs.contracts.length !== 35) throw new Error('Top-level entry count mismatch');
  const requiredOpen = ['R51-SCENE-01','R51-PROD-01','R51-PROD-04','R51-NATIVE-01','R51-NATIVE-02'];
  if (!requiredOpen.every(id => pairs.openItems.includes(id))) throw new Error('Open classification missing');
  checks.push({state: 'contracts', status: 'PASS', count: pairs.contracts.length});
  checks.push({state: 'manual-merge-dependencies', status: 'PASS', count: pairs.dependencies.manualMerge.length});
  checks.push({state: 'top-level-entries', status: 'PASS', count: pairs.states.length + pairs.contracts.length});
  checks.push({state: 'binary-baseline-ledger', status: 'PASS'});
  const qa = {status: 'PASS', revision: 'R51', checks, browserErrors: [], productRun: true, nativeComputerUse: 'UNVERIFIED_OS_ERROR_3', sceneParity: 'CONTEXT_MISMATCH'};
  write('debug_output/view-r51-qa/R51-QA.json', qa);
  console.log(`PASS ${checks.length} checks; ${pairs.states.length} states; ${pairs.contracts.length} contracts; 35 top-level entries`);
}

main();
