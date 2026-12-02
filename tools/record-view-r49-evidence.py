"""One-shot final product/desktop evidence; never writes approved packages."""
from pathlib import Path
import hashlib
import json
from datetime import datetime, timezone

root=Path(__file__).resolve().parents[1]
out=root/'docs/reviews/qt-view'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest().upper()
read=lambda p:json.loads(p.read_bytes().decode('utf-16' if p.read_bytes().startswith(b'\xff\xfe') else 'utf-8-sig'))
write=lambda p,v:p.open('x',encoding='utf-8').write(json.dumps(v,indent=2)+'\n')
exe=root/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r49.exe'
binary=sha(exe)
assert binary=='81BB685EF485E0D629DA849C99C1C98D65BBA47DD3CE478567330538F239ADBA'
visual=read(out/'comparisons-r49c03/PAIRS.json')
assert visual['binarySha256']==binary and len(visual['states'])==29
assert all(r['imageViewed'] for r in visual['states'])
assert '100% tests passed, 0 tests failed out of 714' in (root/'debug_output/view-pseudo-r49-resume-ctest.log').read_text(encoding='utf-16')
baselines=read(root/'debug_output/view-pseudo-r49-resume-baselines.json')
assert baselines['status']=='PASS' and len(baselines['checked'])==14
desktop=root/'debug_output/view-r49-desktop-c01'
view=read(desktop/'PRE-CLOSE.json');close=read(desktop/'CLOSE.json')
assert view['success'] and not view['dirty'] and view['projectSha256']==view['beforeViewProjectSha256']
assert view['selectionScope'].startswith('Selected 2 / 6') and close['processExited']
fixture=desktop/'editable-fixture.ltcp'
assert sha(fixture)==view['projectSha256'].upper()
images=[]
for p in sorted(desktop.glob('*.png')):
    receipt=read(Path(str(p)+'.json'))
    assert receipt['sha256'].upper()==sha(p) and receipt['executable_sha256'].upper()==binary
    images.append({'path':p.relative_to(root).as_posix(),'sha256':sha(p),'opened':True,
                   'window':receipt['window'],'size':receipt['image_size']})
assert len(images)==14
actions=[read(p) for p in desktop.glob('*.action.json')]
assert sum(a['status']=='CAPTURED_AFTER_INPUT_VISUAL_CHECK_REQUIRED' for a in actions)==12
assert sum(a['status']=='REFUSED_OR_FAILED' for a in actions)==1
write(out/'R49-DESKTOP.json',{'status':'PASS_BOUNDED_LIVE_SMOKE','binarySha256':binary,
 'pid':22720,'images':images,'successfulInputs':12,'refusedBeforeInput':1,
 'observed':['Select all6 to Pseudo2; internal serials2/3 selected; third occurrence excluded',
             'Advanced Pseudo+All size Matched2/Selected2; Confirm2',
             'Reopen zero-match staged filter; Cancel retains2'],
 'fixtureSha256':sha(fixture),'projectHashBeforeAfter':view['projectSha256'],
 'contentRevision':view['contentRevision'],'dirty':False,'normalClose':close,
 'boundary':'Real producer invoked by diagnostic fixture; no new Manual Merge authoring UI or native positive Merge parity. Desktop outer1382x744/client1366x705 supplements normalized1366x768.'})
sources=['src/core/project_layers.h','src/core/cam_result.h','src/core/cam_project.cpp',
 'src/core/result_workflow.h','src/core/result_workflow.cpp','src/core/job_preview.cpp',
 'src/io/LtcpAuthoring.cpp','src/io/LtcpReader.cpp','src/io/LtcpWriter.cpp',
 'src/ui/DocumentController.h','src/ui/DocumentController.cpp','src/ui/MainWindowView.cpp',
 'src/ui/ViewTools.h','src/ui/ViewTools.cpp','src/ui/ViewDiagnostics.cpp',
 'src/ui/TubeViewerWidget.cpp','src/ui/PortableProjectCapture.cpp','src/ui/PortableProjectRestore.cpp',
 'tests/test_merge.cpp','tests/test_ltcp.cpp','tests/test_view_pseudo.cpp','tests/test_view_tools_ui.cpp',
 'tools/qt_desktop.py','tools/tests/test_qt_desktop.py','tools/qa-view-qt.py']
write(out/'R49-SOURCE-HASHES.json',[{'path':p,'sha256':sha(root/p)} for p in sources])
write(out/'R49-EVIDENCE.json',{'date':datetime.now(timezone.utc).isoformat(),
 'status':'APPROVED_PRODUCER_CONSUMERS_VERIFIED_AUTHORING_UI_OPEN',
 'fullEndToEndManualMergeUiComplete':False,
 'designAuthority':'TK-VIEW-012/VW-R01-P1 + technical VIEW-PSEUDO-MP/MP-R01; no new UI approval',
 'binary':{'path':exe.relative_to(root).as_posix(),'sha256':binary,'configuration':'Debug / Machine OFF'},
 'baseline':{'id':'TK-VIEW-012/VW-R01-P1','sha256':visual['baselineManifestSha256']},
 'build':{'allTargets':True,'exitCode':0,'log':'debug_output/view-pseudo-r49-resume-build.log'},
 'tests':{'ctest':{'passed':714,'total':714,'failed':0,'serial':True,'seconds':346.57,
                   'log':'debug_output/view-pseudo-r49-resume-ctest.log'},
          'repeat':{'passed':100,'test':'ViewPseudo.ControllerMergePublishesQualifiedViewRefsAndUndoRedo',
                    'log':'debug_output/view-pseudo-r49-final-repeat100.log'},
          'helpers':{'passed':60,'log':'debug_output/view-pseudo-r49-helpers.log','scope':'Data-only desktop guards'},
          'baselines':{'passed':14,'report':'debug_output/view-pseudo-r49-resume-baselines.json'}},
 'visual':{'states':29,'approvedPairs':14,'supplementaryActual':15,'allOpened':True,
           'client':[1366,768],'DPR':1,'manifest':'docs/reviews/qt-view/comparisons-r49c03/PAIRS.json',
           'status':'PASS_SCOPED_UI; supplementary PASS_ACTUAL_SUPPORTED_CONTEXT; font/icon ACCEPTED_COSMETIC'},
 'desktop':'docs/reviews/qt-view/R49-DESKTOP.json',
 'sourceHashes':'docs/reviews/qt-view/R49-SOURCE-HASHES.json',
 'viewer':'Pending final browser link/image smoke; separate from product verification',
 'native':{'status':'UNVERIFIED','currentAttempt':'node_repl initialization failed: kernel assets os error3',
           'fallback':'User-authorized exact-app guarded GDI worked; no security/provider changes'},
 'remaining':['Exact Manual Merge authoring source-to-target UI package, approval and Qt binding',
              'OEM algorithms/arbitrary CAD/full-workspace/native and user implementation acceptance',
              'English-only approved exclusion; full Auto Merge/output extension/Machine/hardware outside scope'],
 'processes':close,'partCorrection':'DEFERRED; no transition'})
print(out/'R49-EVIDENCE.json')
