import {readFileSync,writeFileSync,mkdirSync,copyFileSync} from 'node:fs';
import {html,slug,expand} from './markdown.mjs';
await import('./prepare-guides.mjs');
const definitions=[['QUICK_START','Quick Start'],['USER_MANUAL','User Manual'],['SOUND_DESIGN_GUIDE','Sound Design Guide'],['GROOVE_GUIDE','Groove Guide'],['PRESET_GUIDE','Preset Guide'],['MIDI_IMPLEMENTATION','MIDI Implementation Chart'],['TESTER_GUIDE','Tester Guide']];

const docs=definitions.map(([file,title])=>({id:slug(file),file,title,markdown:expand(file+'.md')}));
mkdirSync('web/public/help',{recursive:true});
copyFileSync('docs/MTS_ESP.md','web/public/help/MTS_ESP.md');
const tokens=JSON.parse(readFileSync('brand/tokens.json'));
writeFileSync('web/public/manifest.webmanifest',JSON.stringify({id:'/',name:'Natura Synth',short_name:'Natura',description:'An original browser instrument by DJ Natural Selection.',start_url:'/',scope:'/',display:'standalone',background_color:tokens.color.panel,theme_color:tokens.color.panel,icons:[192,512].map(size=>({src:'/brand/app-'+size+'.png',sizes:size+'x'+size,type:'image/png',purpose:'any maskable'}))},null,2)+'\n');
writeFileSync('web/public/help/documents.json',JSON.stringify(docs.map(d=>({...d,markdown:undefined,html:html(d.markdown)})))+'\n');
writeFileSync('web/public/help/source.json',JSON.stringify(docs.map(d=>({...d,blocks:undefined})))+'\n');
copyFileSync('web/src/generated/tokens.css','web/public/help/tokens.css');
mkdirSync('web/public/help/guide-assets',{recursive:true});
for(const doc of docs)for(const [,file] of doc.markdown.matchAll(/!\[[^\]]*\]\((guide-assets\/[a-z-]+\.png)\)/g)){
  copyFileSync('docs/'+file,'web/public/help/'+file);
}
for(const file of ['help.css','help.js'])copyFileSync('tools/docs/'+file,'web/public/help/'+file);
copyFileSync('node_modules/@fontsource/barlow/files/barlow-latin-600-normal.woff2','web/public/help/barlow-semibold.woff2');
copyFileSync('node_modules/@fontsource/jost/files/jost-latin-500-normal.woff2','web/public/help/jost.woff2');
copyFileSync('node_modules/@fontsource/barlow/files/barlow-latin-400-normal.woff2','web/public/help/barlow.woff2');
writeFileSync('web/public/help/licenses.txt',readFileSync('THIRD_PARTY.md','utf8')+'\n\n'+readFileSync('docs/licenses/npm-notices.txt','utf8')+'\n\n'+readFileSync('docs/licenses/Catch2.txt','utf8')+'\n\n'+readFileSync('docs/licenses/MTS-ESP.txt','utf8'));
writeFileSync('web/public/help/index.html',`<!doctype html><html lang="en" data-theme="strata"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Natura help</title><link rel="stylesheet" href="tokens.css"><link rel="stylesheet" href="help.css"></head><body><header><a href="/" target="_blank" rel="noreferrer"><img id="mark" src="/brand/wordmark-bone.svg" alt="Natura"></a><span>Embryo · User guides</span></header><nav aria-label="User guides"><label>Guide<select id="guide" aria-label="Guide" disabled>${docs.map(d=>`<option value="${d.id}">${d.title}</option>`).join('')}</select></label><label>Jump to section<select id="chapter" aria-label="Jump to section" disabled></select></label><label>Search all guides<input type="search" id="search" disabled placeholder="Try cutoff, MIDI or offline"></label><p id="result-count" role="status"></p><div id="results"></div><a id="pdf" href="pdf/quick-start.pdf" download>Download this guide as PDF</a><a href="licenses.txt">Credits and licenses</a><a href="/renders/m9/" target="_blank" rel="noreferrer">Recipe listening room (online)</a></nav><main id="content" tabindex="-1"><p>Loading the guides…</p></main><script type="module" src="help.js"></script></body></html>\n`);
// Machine-readable blocks let PDF authoring share exactly the HTML help source.
const {blocks}=await import('./markdown.mjs');writeFileSync('docs/guide-blocks.json',JSON.stringify(docs.map(d=>({id:d.id,title:d.title,blocks:blocks(d.markdown)})))+'\n');
console.log('Built seven guides from Markdown; full parameter and factory references included.');
