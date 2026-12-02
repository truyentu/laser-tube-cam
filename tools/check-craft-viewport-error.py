"""Check the real rejected-Apply diagnostic, independently of screenshot review."""
import argparse
import json
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('run', type=Path)
args = parser.parse_args()
run = json.loads(args.run.read_text(encoding='utf-8'))
assert run['exit_code'] == 0, 'Diagnostic process failed'
receipt = run['craftViewport']
assert receipt['success'] and receipt['sceneAvailable'], 'Prior valid scene required'
assert receipt['fixture'].startswith('F02-B'), 'Actual two-contour source required'
check = receipt.get('rejectedApply')
assert check is not None, 'Missing real Craft-dialog rejected Apply evidence'
assert check['inlineError'] == 'Joint count must be a positive integer'
assert check['count'] == '1.5'
assert check['scope'] == 'All current-part graphics'
assert check['retainedScene'] is True
assert check['before'] == check['afterRejected'], 'Rejected Apply mutated authoring/cache state'
assert check['before']['sceneAvailable'] is True
if receipt['state'] == 'cv-error-dismissed':
    assert check['cancelled'] is True and check['dialogVisible'] is False
    assert check['afterCancel'] == check['before'], 'Cancel mutated authoring/cache state'
else:
    assert receipt['state'] == 'cv-error'
    assert check['cancelled'] is False and check['dialogVisible'] is True
assert receipt['serializedProjectSha256'] == check['before']['projectSha256']
print(json.dumps({'status': 'PASS', 'state': receipt['state'], 'pid': run['pid'],
                  'binarySha256': run['sha256'], 'retainedScene': True,
                  'revisionsUnchanged': True, 'dialogCancelled': check['cancelled']}))
