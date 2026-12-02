import fs from 'node:fs';import assert from 'node:assert/strict';
for(const p of ['docs/drafts/tubekit/B07/R01/flow.js','tools/tubekit-b07-extension.js']){
 let js=fs.readFileSync(p,'utf8');const old="${({Circle:'◯',Square:'□',Rectangle:'▭',Ellipse:'⬭',Stadium:'▱'})[n]}";assert(js.includes(old));
 js=js.replace(old,"${'<svg viewBox=\"0 0 80 70\" width=\"72\" height=\"64\" fill=\"none\" stroke-width=\"2\" stroke=\"'+({Circle:'#e87842',Square:'#008d25',Rectangle:'#314fe5',Ellipse:'#942195',Stadium:'#e23a28'})[n]+'\">'+({Circle:'<circle cx=\"40\" cy=\"35\" r=\"27\"/>',Square:'<rect x=\"13\" y=\"8\" width=\"54\" height=\"54\" rx=\"4\"/>',Rectangle:'<rect x=\"7\" y=\"14\" width=\"66\" height=\"42\" rx=\"4\"/>',Ellipse:'<ellipse cx=\"40\" cy=\"35\" rx=\"33\" ry=\"22\"/>',Stadium:'<rect x=\"7\" y=\"14\" width=\"66\" height=\"42\" rx=\"21\"/>'})[n]+'</svg>'}");fs.writeFileSync(p,js);
}
