import {execFileSync} from 'node:child_process';
import path from 'node:path';
const python=path.resolve('debug_output/inspire-upgrade/runtime/python/python.exe');
execFileSync(python,['docs/skills/inspire/scripts/pdf.py','render','C:/Users/admin/Documents/coding_project/pressbrake/docs/references/manuals/cybtouch-v16.pdf','--project','debug_output/inspire-upgrade/trial','--pages','84','--out','docs/ui-reference/R01','--printed-labels',JSON.stringify({84:'85/97'}),'--dpi','150'],{stdio:'inherit',windowsHide:true});
