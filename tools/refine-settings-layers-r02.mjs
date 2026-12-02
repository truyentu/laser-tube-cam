// Targeted refinement of mutable R02 only; keep prior evidence intact.
import fs from 'node:fs';const p='docs/drafts/tubekit/settings-layers-v1/R02/app.js';let s=fs.readFileSync(p,'utf8');
s=s.replace('type="number" min="1"','type="number" min="0" max="9999"').replace('0 unplaced / ${p.demand} requested','${Math.max(0,p.demand-s.results.filter(r=>r.partIds.includes(p.id)).reduce((n,r)=>n+r.placements*r.repeats,0))} unplaced / ${p.demand} requested');
s=s.replace('aria-label="${r.locked?\'Locked\':\'Unlocked\'} ${r.id}" ${r.locked?\'checked\':\'\'} disabled','data-lock="${r.id}" aria-label="${r.locked?\'Locked\':\'Unlocked\'} ${r.id}" ${r.locked?\'checked\':\'\'}');
s=s.replace('Number.isSafeInteger(n)&&n>0&&n!==p.demand','Number.isSafeInteger(n)&&n>=0&&n<=9999&&n!==p.demand');
fs.writeFileSync(p,s);
