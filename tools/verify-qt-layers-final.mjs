// Read-only checks of selected implementation evidence; writes only its mutable report.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const review = 'docs/reviews/qt-layers-v1-r01';
const output = `${review}/FINAL-VERIFICATION.json`;
const absolute = p => path.resolve(root, p);
const hash = p => crypto.createHash('sha256').update(fs.readFileSync(absolute(p))).digest('hex');
const read = p => {
  const bytes = fs.readFileSync(absolute(p));
  return bytes[0] === 0xff && bytes[1] === 0xfe
    ? bytes.subarray(2).toString('utf16le') : bytes.toString('utf8').replace(/^\uFEFF/, '');
};
const json = p => JSON.parse(read(p));
const errors = [];
const check = (condition, message) => { if (!condition) errors.push(message); };
const baseline = 'docs/approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json';
const baselineHash = '2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010';
const executable = 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe';
const executableHash = 'cf02d3c54cad8e9e63c1b31234172f59524655235c14e972a16dfc188044e233';
check(hash(baseline) === baselineHash, 'Selected baseline hash changed');
check(hash(executable) === executableHash, 'Executable differs from selected captures');
const sources = json(`${review}/SOURCE-INVENTORY.json`);
for (const file of sources.files) {
  check(hash(file.path) === file.sha256, `Source hash mismatch: ${file.path}`);
  check(fs.statSync(absolute(file.path)).size === file.bytes, `Source size mismatch: ${file.path}`);
}
const captures = json(`${review}/CAPTURE-CHECKS.json`);
check(captures.status === 'PASS' && captures.checks.length === 12, 'Capture geometry checks failed');
for (const state of captures.checks) {
  for (const kind of ['actual', 'reference']) {
    const relative = path.relative(root, path.resolve(root, review, state[kind]));
    check(hash(relative) === state[`${kind}_sha256`], `${state.state} ${kind} hash mismatch`);
    const png = fs.readFileSync(absolute(relative));
    check(png.readUInt32BE(16) === 1366 && png.readUInt32BE(20) === 768,
      `${state.state} ${kind} dimensions mismatch`);
  }
  check(state.executable_sha256 === executableHash && state.client && state.process &&
    state.dialog && state.library_layout, `${state.state} provenance/geometry failed`);
  check(state.fullState === 'CONTEXT_MISMATCH', `${state.state} missing context limitation`);
}
const shellFile = 'debug_output/qt-workspace-r02/layers-r08-empty/SHELL-CHECKS.json';
const shell = json(shellFile);
check(shell.status === 'PASS' && shell.checks.length === 22 &&
  shell.checks.every(c => c.status === 'PASS'), 'Empty shell checks failed');
const buildLog = 'debug_output/qt-workspace-r02/LAYERS-BUILD-r08.log';
const testsLog = 'debug_output/qt-workspace-r02/LAYERS-CTEST-r05.log';
const integrityLog = 'debug_output/qt-workspace-r02/LAYERS-APPROVAL-INTEGRITY-r03.log';
const launchFile = 'debug_output/qt-workspace-r02/LAYERS-NORMAL-LAUNCH-r01.json';
const launch = json(launchFile);
check(launch.sha256 === executableHash && launch.usable_native_png === false &&
  launch.desktop_visual_acceptance === 'UNVERIFIED', 'Launch receipt hash/limitations mismatch');
check(read(buildLog).includes('laser-tube-cam-ui-r02.exe') &&
  !/error (?:C\d+|LNK\d+|MSB\d+)/i.test(read(buildLog)), 'Selected build log is not successful');
check(read(testsLog).includes('100% tests passed, 0 tests failed out of 57'), 'Selected tests not 57/57');
const integrity = json(integrityLog);
check(integrity.status === 'PASS' && integrity.errors.length === 0, 'Approval integrity failed');
const cache = read('out/build/windows-cam/CMakeCache.txt');
for (const option of ['BUILD_MACHINE_MODE:BOOL=OFF', 'BUILD_UI:BOOL=ON', 'USE_OCCT:BOOL=ON'])
  check(cache.includes(option), `Build option missing: ${option}`);

let links = 0;
const documents = [
  `${review}/REVIEW.html`, `${review}/FINDINGS.md`,
  'docs/plans/qt-cam/05-r02-workspace-fidelity.md',
  'docs/plans/qt-cam/06-layer-model-dialogs.md',
  'docs/ui-inspire/CURRENT.md', 'docs/PROJECT_STATUS.md'
];
for (const document of documents) {
  const content = document === 'docs/PROJECT_STATUS.md'
    ? read(document).split('## Previous checkpoint')[0] : read(document);
  const matches = document.endsWith('.html')
    ? [...content.matchAll(/(?:src|href)="([^"]+)"/g)].map(m => m[1])
    : [...content.matchAll(/\[[^\]]*\]\(([^)]+)\)/g)].map(m => m[1]);
  for (const target of matches) {
    if (/^(?:https?:|mailto:|#)/.test(target)) continue;
    const clean = decodeURIComponent(target.split(/[?#]/)[0].replace(/^<|>$/g, ''));
    const resolved = path.resolve(path.dirname(absolute(document)), clean);
    links++;
    check(fs.existsSync(resolved) || resolved === absolute(output), `Missing link: ${document} -> ${target}`);
  }
}
const report = {
  checked_at: new Date().toISOString(), status: errors.length ? 'FAIL' : 'PASS',
  scope: 'Current source/capture hashes, retained successful build/test evidence, options and local links. Not a rerun of build/tests or visual/solver/hardware acceptance.',
  baseline: { path: baseline, sha256: hash(baseline) },
  executable: { path: executable, sha256: hash(executable) },
  source_files: sources.files.length, selected_state_captures: captures.checks.length,
  normal_empty_shell_checks: shell.checks.length, local_links_checked: links,
  retained_evidence: [buildLog, testsLog, integrityLog, shellFile, launchFile].map(p => ({ path: p, sha256: hash(p) })),
  visual_assessment: { findings: `${review}/FINDINGS.md`, scoped_layout: 'PASS', full_state: 'CONTEXT_MISMATCH',
    note: 'Image inspection is recorded in FINDINGS; this script checks evidence bytes only.' },
  verifier_sha256: hash('tools/verify-qt-layers-final.mjs'), errors
};
fs.writeFileSync(absolute(output), JSON.stringify(report, null, 2) + '\n');
console.log(JSON.stringify({ status: report.status, source_files: report.source_files,
  states: report.selected_state_captures, local_links: links, errors, output }, null, 2));
process.exitCode = errors.length ? 1 : 0;
