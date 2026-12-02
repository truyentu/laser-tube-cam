import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..'),base=path.join(root,'docs/drafts/tubekit/B01/R02');
fs.writeFileSync(path.join(base,'ribbon.js'),fs.readFileSync(path.join(base,'ribbon-prefix.txt'),'utf8')+'})();\n');
const html=fs.readFileSync(path.join(base,'prototype.html'),'utf8');
if(!html.includes('src="ribbon.js"'))fs.writeFileSync(path.join(base,'prototype.html'),html.replace('<script src="prototype.js"','<script src="ribbon.js" defer></script>\n<script src="prototype.js"'));
console.log('Staged R02 ribbon and wizard scripts');
