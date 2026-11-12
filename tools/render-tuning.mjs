import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const hash=b=>createHash('sha256').update(b).digest('hex');
const dir='web/public/renders/m10-tuning';mkdirSync(dir,{recursive:true});
const source='web/public/help/recipes/warm-pad.natura';
const scale='! Original Natura listening scale\nSeven-limit-free just major scale\n7\n9/8\n5/4\n4/3\n3/2\n5/3\n15/8\n2/1\n';
const mapping='! Original Natura listening map: white keys only, C4=264 Hz and A4=440 Hz\n12\n0\n127\n60\n69\n440\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n';
writeFileSync(dir+'/just-major.scl',scale);writeFileSync(dir+'/white-keys.kbm',mapping);
const tuned=execFileSync('build/native/natura-library',['tune',source,dir+'/just-major.scl',dir+'/white-keys.kbm']);writeFileSync(dir+'/just-major.natura',tuned);
const studies=[['equal-temperament','12-TET reference',source,'Hear the familiar equal-tempered chord and natural tail.'],['just-major','Just major, white-key map',dir+'/just-major.natura','Compare chord beating and interval color. A4 remains 440 Hz; mapped C4 is 264 Hz. Black keys are intentionally unmapped.']];
const results=[];
for(const [id,name,file,listen] of studies){
 const report=JSON.parse(execFileSync('build/native/natura-render',['--preset',file,'--offline','--bars','1','--quality','ultra','--sr','48000','--seed','123','--out',`${dir}/${id}.wav`],{encoding:'utf8'}));
 const bytes=readFileSync(`${dir}/${id}.wav`);let peak=0,sum=0,lSum=0,rSum=0;
 for(let at=44;at<bytes.length;at+=6){const l=bytes.readIntLE(at,3)/8388607,r=bytes.readIntLE(at+3,3)/8388607;peak=Math.max(peak,Math.abs(l),Math.abs(r));sum+=l*l+r*r;lSum+=l;rSum+=r;}
 const frames=(bytes.length-44)/6,dc=Math.max(Math.abs(lSum),Math.abs(rSum))/frames;
 if(report.truncated||report.eventErrors||peak<=.001||peak>=1||dc>.001)throw Error('Render fitness failed');
 results.push({id,name,file:id+'.wav',listen,...report,seconds:frames/48000,peakDbFS:20*Math.log10(peak),rmsDbFS:20*Math.log10(Math.sqrt(sum/(frames*2))),dc,sha256:hash(bytes),documentSha256:hash(readFileSync(file))});
}
const report={engineSha256:hash(readFileSync('web/public/engine/natura-wasm.wasm')),nativeRendererSha256:hash(readFileSync('build/native/natura-render')),rate:48000,oversampling:8,seed:123,format:'Stereo PCM24',normalization:false,results};
writeFileSync(dir+'/metrics.json',JSON.stringify(report,null,2)+'\n');
writeFileSync(dir+'/INDEX.md','# M10 tuning comparisons\n\nSame original Warm Pad guide recipe, 48 kHz Ultra 8x, stereo PCM24, seed 123, one bar plus natural tails, no normalization. The custom version changes only tuning. Compare chord beating and interval color; these are verification aids and remain awaiting owner listening.\n\n'+results.map(r=>`- [${r.name}](${r.file}): ${r.seconds.toFixed(3)} s, ${r.peakDbFS.toFixed(2)} dBFS peak. ${r.listen}`).join('\n')+'\n');
writeFileSync(dir+'/index.html',`<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Natura tuning comparisons</title><link rel="stylesheet" href="/help/tokens.css"><link rel="stylesheet" href="/help/help.css"><style>body{display:block}main{margin:auto}audio{width:100%}article{padding-block:var(--space-lg);border-bottom:var(--size-rule) solid var(--color-line)}</style></head><body><main><h1>Tuning comparisons</h1><p>Same original Warm Pad guide recipe. 48 kHz, Ultra 8x, PCM24, seed 123, natural tails, no normalization. Start at a comfortable level. Final sound and groove approval remains open.</p><p><a href="/">Synth</a> · <a href="/renders/m10/">Mac review</a> · <a href="INDEX.md">Render index</a> · <a href="metrics.json">Measurements</a></p>${results.map(r=>`<article><h2>${r.name}</h2><audio controls preload="metadata" src="${r.file}"></audio><p>${r.listen}</p><p>${r.seconds.toFixed(3)} s · peak ${r.peakDbFS.toFixed(2)} dBFS</p></article>`).join('')}<p>In TUNE, import <a href="just-major.scl" download>just-major.scl</a> and <a href="white-keys.kbm" download>white-keys.kbm</a> together. Play white keys; black keys stay silent. Save/reopen a project, then use Reset to 12-TET and Undo. <a href="just-major.natura" download>Custom-tuned recipe</a>.</p></main></body></html>`);console.log(JSON.stringify(report,null,2));
