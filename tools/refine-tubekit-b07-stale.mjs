import fs from 'node:fs';import assert from 'node:assert/strict';
const p='docs/drafts/tubekit/B07/R01/flow.js';let js=fs.readFileSync(p,'utf8');assert(js.includes('STALE — rebuild Nest after demand changes'));fs.writeFileSync(p,js.replace('STALE — rebuild Nest after demand changes','STALE — rebuild Nest after document edits'));
