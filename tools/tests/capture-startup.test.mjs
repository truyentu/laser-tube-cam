import test from 'node:test';
import assert from 'node:assert/strict';
import * as helper from '../../docs/skills/inspire/scripts/capture.mjs';
test('browser startup tolerates a briefly locked and incomplete port file',async()=>{
 assert.equal(typeof helper.readDevToolsPort,'function','Bounded startup port reader missing');
 let tries=0;
 const port=await helper.readDevToolsPort('unused',500,()=>{tries++;if(tries<3)throw Object.assign(new Error('locked'),{code:'EBUSY'});return tries===3?'':'52125\n/devtools/browser/test';});
 assert.equal(port,52125);assert.equal(tries,4);
});
test('port file reader does not swallow permanent IO failures',async()=>{
 assert.equal(typeof helper.readDevToolsPort,'function','Bounded startup port reader missing');
 await assert.rejects(helper.readDevToolsPort('unused',500,()=>{throw Object.assign(new Error('denied'),{code:'EACCES'});}),{code:'EACCES'});
});
test('missing startup file has a bounded timeout',async()=>{
 assert.equal(typeof helper.readDevToolsPort,'function','Bounded startup port reader missing');
 await assert.rejects(helper.readDevToolsPort('unused',60,()=>{throw Object.assign(new Error('missing'),{code:'ENOENT'});}),/timeout/);
});
