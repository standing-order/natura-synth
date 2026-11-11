import {readFileSync,existsSync} from 'node:fs';
import {createHash} from 'node:crypto';
const read=path=>readFileSync(path,'utf8');const sha=bytes=>createHash('sha256').update(bytes).digest('hex');
const source=JSON.parse(read('params/parameters.json')),guides=JSON.parse(read('web/public/help/source.json'));
const manual=guides.find(g=>g.id==='user-manual').markdown;
for(const p of source.parameters){
 if(!p.description?.trim()||!p.tip?.trim()||p.description===p.name+'.'||p.description===p.tip||p.tip==='Double-click to restore the default.')throw Error('Undocumented parameter '+p.id);
 const entry='### '+p.name+' · '+p.id+'\n';if(manual.split(entry).length!==2)throw Error('Missing/duplicate reference '+p.id);
 if(!manual.includes(p.description)||!manual.includes('Tip: '+p.tip))throw Error('Stale parameter text '+p.id);
}
const presets=JSON.parse(read('web/public/presets/index.json')),guide=guides.find(g=>g.id==='preset-guide').markdown;
if(presets.length!==64)throw Error('Factory inventory changed without guide review');
for(const p of presets){const doc=JSON.parse(read('web/public'+p.url));if(!guide.includes('### '+p.name+'\n')||!guide.includes(doc.modMatrix.labels.join(' · ')))throw Error('Stale preset guide '+p.id);}
const metadata=JSON.parse(read('docs/measurements/m9-documents.json'));
const sourceSha256=sha(Buffer.concat([readFileSync('docs/guide-blocks.json'),readFileSync('brand/tokens.json')]));
const lengths={'quick-start':[2,2],'user-manual':[50,70],'sound-design-guide':[14,17],'groove-guide':[9,11],'midi-implementation':[1,1],'tester-guide':[1,1]};
for(const doc of metadata){const bytes=readFileSync('web/public/help/pdf/'+doc.id+'.pdf');if(!bytes.subarray(0,5).equals(Buffer.from('%PDF-'))||sha(bytes)!==doc.sha256||bytes.length!==doc.bytes||doc.sourceSha256!==sourceSha256)throw Error('Stale PDF '+doc.id);if(lengths[doc.id]&&(doc.pages<lengths[doc.id][0]||doc.pages>lengths[doc.id][1]))throw Error('Wrong guide length '+doc.id);}
if(metadata.length!==7)throw Error('Expected seven PDFs');
for(const g of guides){if(/<!-- include:/.test(g.markdown))throw Error('Unexpanded include');for(const match of g.markdown.matchAll(/!\[[^\]]*\]\((guide-assets\/[^)]+)\)/g))if(!existsSync('web/public/help/'+match[1]))throw Error('Missing screenshot');}
console.log(`Documentation: ${source.parameters.length}/${source.parameters.length} parameters, ${presets.length}/64 presets, seven current PDFs (${metadata.reduce((s,p)=>s+p.pages,0)} pages).`);
