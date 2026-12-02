"""Launch the existing project's opt-in Qt render capture with unique evidence outputs."""
import argparse, datetime, hashlib, json, os, pathlib, subprocess

p = argparse.ArgumentParser()
p.add_argument('attempt')
p.add_argument('--state', choices=['empty', 'part', 'result'] + ['layers-'+s for s in
    ['editor','invalid','engrave','assign','all','mixed','no-selection','metadata','suggestions','intent','stale','empty','result','workspace','workspace-result']] +
    ['result-export-'+s for s in ['current','selected','all','unchecked','invalid','empty','stale','preview']] +
    ['result-sort-menu','result-lock-toggle','manual-sort','result-playback','nest-dialog','nest-selected','nest-invalid','nest-insufficient','manual-stock','manual-place','placement-menu','placement-moved','placement-removed'] +
    ['shell-'+s for s in ['source','result','selected','display','view','add','notice']] +
    ['circle-'+s for s in ['chooser','diameter','parameters','diameter-error','parameter-error','created']] +
    ['import-'+s for s in ['empty','preview','failure','preview-off','ready','mapping','blocked']] +
    ['profile-'+p+'-'+s for p in ['square','rectangle','ellipse','stadium'] for s in ['section','ends','unavailable']] +
    ['scene-'+s for s in ['mixed','empty','moved','removed','stale','source','menu']] +
    ['shared-dialog','shared-manual','shared-auto'] +
    ['craft-'+s for s in ['start-menu','start-tool','micro-tool','start-batch','start-priority','lead-line','lead-arc','lead-none','comp','micro-count','micro-interval','no-selection','invalid-lead','invalid-micro','filter-empty']] +
    ['workflow-'+s for s in ['result','manual','manual-empty','manual-cancel','sort-menu','face','face-invalid','face-unavailable','review-selected','review-playing','review-complete','stale','export-current','export-selected','export-all','export-unchecked','export-invalid','export-empty','export-stale','export-preview','save','save-invalid','dirty','dirty-save','open-retained','new']] +
    ['reports-'+s for s in ['workspace','file-menu','simple','detailed','detailed-summary','simple-list','detailed-list','totals','shared','repeats','weighted','empty','stale','no-current','checked','quotation','output','simple-right','summary-right','list-right','busy']] + ['persistence-save','persistence-open'] + ['cv-'+s for s in ['raw','start','starts-off','lead-line','lead-arc','comp','micro-count','micro-interval','layers','stale','error','error-dismissed','rectangle','transformed','step','workspace','result','empty','display-menu']] + ['g4-export-'+s for s in ['form','preview','all','checked','unchecked','unsupported','busy','success','write-error','context-changed','engine']] + ['vw-'+s for s in ['workspace','select','layer','advanced','invalid','display','theme','language','view','front','measure-ready','measure-first','measure-result','empty','result','stale','overlays','dark','raw','similar','section','travel','result-paths','mixed','raw-mixed','rect-result','pseudo-selected','pseudo-select','pseudo-advanced']] + ['wave2a-'+s for s in ['comp-extended-dialog','oblique-max','oblique-min','picked-start-overcut','picked-microjoint','lead-menu','clear-menu','move-dialog','angle-outside-lead']] + ['wave2b-'+s for s in ['nest-multistock-dialog','commonline-result','placement-6actions','automerge-dialog','automerge-pseudo','sort-menu','face-sort-travel','static-reorder']], default='empty')
# Manual Merge states use real producer/UI diagnostics, never schematic geometry.
next(a for a in p._actions if a.dest=='state').choices += ['mm-'+s for s in ['workspace','merge-menu','mode-empty','first-selected','range-selected','context-menu','invalid-range','locked','stale','empty-result','part-context','late-token','cancel','merged','pseudo-selected','advanced-pseudo','already-merged','undo','redo','export-blocked']]
p.add_argument('--review-build',choices=['r02','r20','r21','r22','r23','r24','r25','r26','r27','r28','r29','r30','r31','r32','r33','r34','r37','r38','r39','r40','r41','r42','r43','r44','r45','r46','r47','r48','r49','r50','r51','r54','r55'],default='r02',
    help='One fixed project executable; no arbitrary path or desktop input')
p.add_argument('--scene',choices=['occt','schematic'],default='occt',help='Capture-only vector fixture, or actual OCCT; never an engine result')
p.add_argument('--source',help='Existing diagnostic DXF under debug_output; mapping preview only, no commit')
p.add_argument('--persistence-fixture',help='Explicit editable QA project under debug_output; only persistence-save/open')
p.add_argument('--persistence-scenario',choices=['r42-circle','g3'],default='r42-circle')
p.add_argument('--persistence-seed',help='Existing mixed QA project under debug_output for g3 Save As')
p.add_argument('--persistence-part',help='Existing source PartId to display after Open/Save')
p.add_argument('--persistence-stale',action='store_true',help='Change first source demand before g3 Save')
args = p.parse_args()
if args.scene=='schematic' and args.state not in ('layers-workspace','layers-workspace-result','result-sort-menu','result-lock-toggle','manual-sort','result-playback','nest-dialog','nest-selected','nest-invalid','nest-insufficient','manual-stock','manual-place','placement-menu','placement-moved','placement-removed') and not args.state.startswith(('result-export-','shell-','workflow-')):
    p.error('Schematic capture is restricted to the two closed diagnostic workspaces')
root = pathlib.Path(__file__).resolve().parent.parent
base = root / ('debug_output/wave2a-r54' if args.state.startswith('wave2a-') else 'debug_output/wave2b-r55' if args.state.startswith('wave2b-') else 'debug_output/qt-workspace-r02')
out = (base / args.attempt).resolve()
if out.parent != base.resolve() or not args.attempt.replace('-', '').isalnum():
    raise SystemExit('Use a unique direct child attempt under qt-workspace-r02')
out.mkdir(exist_ok=False)
exe = root / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{args.review_build}.exe'
env = dict(os.environ, QT_SCALE_FACTOR='1', LTC_UI_CAPTURE_DIR=str(out), LTC_UI_REVIEW_STATE=args.state,LTC_UI_REVIEW_SCENE=args.scene)
if args.source:
    source=(root / args.source).resolve()
    if not source.is_relative_to(root / 'debug_output') or not source.is_file() or source.suffix.lower()!='.dxf' or args.state not in ('import-mapping','import-blocked'):
        raise SystemExit('Source must be an existing diagnostic DXF for an import mapping state')
    env['LTC_UI_REVIEW_SOURCE']=str(source)
record = {'started_at': datetime.datetime.now(datetime.timezone.utc).isoformat(), 'executable': str(exe),
          'sha256': hashlib.sha256(exe.read_bytes()).hexdigest(), 'client': [1366,768], 'DPR': 1,
          'state': args.state, 'scene':args.scene, 'solverRun':False, 'fileImported':False, 'fileSaved':False,
          'build': 'windows-cam Debug; Machine OFF; existing project; optional side-by-side executable name',
          'capture_method': 'App-owned QWidget render + actual OCCT framebuffer; native frame/desktop occlusion excluded'}
if args.state.startswith('cv-'):
    record['fixtureContext']='Actual source/controller/raw+crafted producers; read craft-viewport.json for fixture limits'
if args.state.startswith('persistence-'):
    if not args.persistence_fixture:
        raise SystemExit('Persistence diagnostic requires an explicit scoped QA fixture')
    fixture=(root / args.persistence_fixture).resolve()
    if not fixture.is_relative_to((root / 'debug_output').resolve()) or not fixture.parent.is_dir() or fixture.suffix.lower()!='.ltcp':
        raise SystemExit('Persistence fixture must have an existing debug_output parent and .ltcp extension')
    if (args.state=='persistence-save' and fixture.exists()) or (args.state=='persistence-open' and not fixture.is_file()):
        raise SystemExit('Save needs a new fixture; Open needs an existing fixture')
    env['LTC_UI_PERSISTENCE_FIXTURE']=str(fixture)
    env['LTC_UI_PERSISTENCE_SCENARIO']=args.persistence_scenario
    if args.persistence_scenario=='g3':
        if args.persistence_seed:
            seed=(root/args.persistence_seed).resolve()
            if not seed.is_relative_to((root/'debug_output').resolve()) or not seed.is_file() or seed.suffix.lower()!='.ltcp':
                raise SystemExit('G3 seed must be an existing debug_output editable fixture')
            env['LTC_UI_PERSISTENCE_SEED']=str(seed)
        if args.persistence_part:
            env['LTC_UI_PERSISTENCE_PART']=args.persistence_part
        if args.persistence_stale:
            env['LTC_UI_PERSISTENCE_STALE']='1'
    record['persistenceFixture']=str(fixture)
    record['bounded_length_nest']=args.state=='persistence-save'
    record['persistence_context']='Actual Circle/manual/length-Nest; app-owned Qt dialog driver; separate process for disk Open'
    if args.persistence_scenario=='g3':
        record['persistence_context']='Mixed actual reconstructed geometry, parametric producer fixtures, real Assign/Craft/manual/length-Nest; app-owned Qt disk dialog driver'
        record['persistence_part']=args.persistence_part
        record['persistence_seed']=args.persistence_seed
        record['live_demand_change_before_save']=args.persistence_stale
elif args.persistence_fixture:
    raise SystemExit('Persistence fixture is limited to explicit persistence states')
if args.state.startswith('reports-'):
    record['report_context'] = ('Detached partial-repeats/weighted accounting diagnostic; not a producer result'
        if args.state in ('reports-repeats','reports-weighted') else
        'Real Circle/manual-stock/bounded length-Nest commands; source/result metadata not relabeled to HTML names')
    record['bounded_length_nest'] = args.state not in ('reports-repeats','reports-weighted','reports-empty')
    record['solverRun_meaning'] = 'No geometric/collision solver; bounded length accounting is recorded separately'
if args.source:
    record['sourceRead']={'path':str(source),'sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'committed':False}
with (out / 'process.log').open('w', encoding='utf8') as log:
    try:
        child = subprocess.Popen([str(exe)], cwd=root, env=env, stdout=log, stderr=subprocess.STDOUT,
                                 creationflags=subprocess.CREATE_NO_WINDOW)
        record['pid'] = child.pid
        record['exit_code'] = child.wait(timeout=45)
    except subprocess.TimeoutExpired:
        # This helper starts only a closed diagnostic fixture, never a reused
        # user's process or file dialog. Terminate only its own clean child.
        child.kill(); child.wait()
        record['error'] = 'Application capture timeout; stopped only its own diagnostic child'
        record['exit_code'] = child.returncode
record['completed_at'] = datetime.datetime.now(datetime.timezone.utc).isoformat()
if args.state.startswith('persistence-') and record.get('exit_code')==0:
    receipt_path=out / 'persistence.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Final binary did not emit the persistence diagnostic receipt'}
    record['persistence']=receipt
    record['fileSaved']=receipt.get('bytesWritten',False)
    record['fileImported']=receipt.get('projectRead',False)
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('g4-export-') and record.get('exit_code')==0:
    receipt_path=out / 'job-diagnostic.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Missing final-binary job diagnostic receipt'}
    record['jobDiagnostic']=receipt
    record['fileImported']=args.state=='g4-export-engine' and receipt.get('sourceReconstructedOnThisBinary',False)
    record['jobFilesWritten']=bool(receipt.get('jobPath') or receipt.get('exports'))
    record['editableProjectSaved']=args.state=='g4-export-engine' and receipt.get('success',False)
    record['fileSaved']=record['jobFilesWritten'] or record['editableProjectSaved']
    record['boundedLengthNest']=True
    record['solverRunMeaning']='No geometric/collision solver; actual bounded length accounting and CAM producers recorded separately'
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('cv-'):
    receipt_path=out/'craft-viewport.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Missing Craft diagnostic receipt'}
    record['craftViewport']=receipt
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('wave2a-'):
    receipt_path=out/'wave2a.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Missing Wave2A diagnostic receipt'}
    record['wave2aDiagnostic']=receipt
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('wave2b-'):
    receipt_path=out/'wave2b.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Missing Wave2B diagnostic receipt'}
    record['wave2bDiagnostic']=receipt
    record['fixtureContext']='Actual Qt production controls and controller routes; same-context visual inspection required.'
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('vw-'):
    receipt_path=out/'view.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {'success':False,'error':'Missing View diagnostic receipt'}
    record['viewDiagnostic']=receipt
    record['fixtureContext']='Actual Circle/controller/Craft/OCCT; known model-mm Measure points injected for visual state only. Real picking is tested separately.'
    if not receipt.get('success'):
        record['exit_code']=1
if args.state.startswith('mm-'):
    receipt_path=out/'manual-merge.json'
    receipt=json.loads(receipt_path.read_text(encoding='utf8')) if receipt_path.is_file() else {}
    record['manualMergeDiagnostic']=receipt
    record['fixtureContext']='Actual Circle D100/t2/L100; ordinary authoring UI calls real producer. Read receipt for mode/range/selection.'
    if not receipt.get('seed',{}).get('success'):
        record['exit_code']=1
(out / 'RUN.json').write_text(json.dumps(record, indent=2)+'\n', encoding='utf8')
print(json.dumps(record, indent=2))
raise SystemExit(record.get('exit_code',1))
