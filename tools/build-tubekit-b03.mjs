// Authoring only. Never writes into prepared or approved packages.
import fs from 'node:fs';
const base='docs/drafts/tubekit/B03/R01';fs.mkdirSync(base,{recursive:true});
for(const file of ['prototype.css','ribbon.js']){if(!fs.existsSync(base+'/'+file))fs.copyFileSync('docs/drafts/tubekit/B02/R01/'+file,base+'/'+file,fs.constants.COPYFILE_EXCL);}
console.log('Reused existing B02 frame CSS and vector ribbon in B03 authoring directory.');
