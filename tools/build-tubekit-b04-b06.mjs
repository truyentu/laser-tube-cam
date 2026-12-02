import fs from 'node:fs';
const base='docs/drafts/tubekit/B04-B06/R01';fs.mkdirSync(base,{recursive:true});for(const f of ['prototype.css','ribbon.js'])if(!fs.existsSync(base+'/'+f))fs.copyFileSync('docs/drafts/tubekit/B03/R01/'+f,base+'/'+f,fs.constants.COPYFILE_EXCL);console.log('Prepared shared authoring assets, previous packages untouched.');
