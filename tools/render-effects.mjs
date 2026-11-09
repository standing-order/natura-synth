import {readFileSync,writeFileSync,mkdirSync,copyFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const dir='web/public/renders/m5';mkdirSync(dir,{recursive:true});
const sha=bytes=>createHash('sha256').update(bytes).digest('hex');
const engineBytes=readFileSync('web/public/engine/natura-wasm.wasm');
const e=(await WebAssembly.instantiate(engineBytes,{})).instance.exports;e._initialize?.();e.natura_init(48000);
const string=pointer=>{const memory=new Uint8Array(e.memory.buffer);let end=pointer;while(memory[end])end++;return new TextDecoder().decode(memory.subarray(pointer,end));};
const listen=[
 'Compare four-step blocks of Tube, Transistor, Tape and Fuzz. Does autogain keep the phrase usable?',
 'Hear Chorus I, Chorus II and Strings change every few steps. Is the stereo motion smooth?',
 'Compare four, eight and twelve stages. Do notches move smoothly without a click on each mode change?',
 'Compare Tape, BBD and Digital repeats. Stop arrives at eight seconds; follow the remaining echoes.',
 'Listen for the spring drip on attacks and the dispersive, metallic tail after eight seconds.',
 'Does Plate build a dense but clear space around the chords, with a smooth release?',
 'Can you hear a wide Hall decay after the notes stop, without flutter or a metallic pitch?',
 'Does the mid cut leave the phrase clear while shelves and band limits shape its body?',
 'Are note attacks controlled without obvious stereo pumping? Compare with FX Bypass live.',
 'Eight voices, independent lanes and all seven effects. Listen for timing, clarity and the released tail.'
];
const results=[];
for(let index=0;index<e.natura_fx_fixture_count();index++){
  const name=string(e.natura_fx_fixture(index,0)),description=string(e.natura_fx_fixture(index,1)),file=name.toLowerCase().replaceAll(' ','-')+'.wav';
  execFileSync('build/native/natura-render',['--fx',String(index),'--quality','ultra','--sr','48000','--seconds','12','--stop-at','8','--block','128','--fade-out','--seed','123','--out',dir+'/'+file]);
  const bytes=readFileSync(dir+'/'+file);if(bytes.toString('ascii',0,4)!=='RIFF'||bytes.length!==4608044||bytes.readUInt16LE(20)!==3||bytes.readUInt16LE(22)!==2)throw Error('Invalid stereo float WAV');
  if(bytes.readFloatLE(bytes.length-8)!==0||bytes.readFloatLE(bytes.length-4)!==0)throw Error('Audition must end in silence');
  let peak=0,squared=0,sum=0;const count=(bytes.length-44)/4;
  for(let at=44;at<bytes.length;at+=4){const value=bytes.readFloatLE(at);if(!Number.isFinite(value))throw Error('Non-finite render');peak=Math.max(peak,Math.abs(value));squared+=value*value;sum+=value;}
  if(peak<=.001||peak>=1)throw Error('Silent or clipped render');
  results.push({index,name,description,file,seconds:12,peakDbFS:20*Math.log10(peak),rmsDbFS:20*Math.log10(Math.sqrt(squared/count)),dc:sum/count,sha256:sha(bytes),listen:listen[index]});
}
const metadata={engineRevision:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),engineSha256:sha(engineBytes),nativeRendererSha256:sha(readFileSync('build/native/natura-render')),sampleRate:48000,format:'stereo float32 WAV',oversampling:8,seed:123,normalization:false,effects:true,stopAtSeconds:8,endingFadeMs:10,results};
writeFileSync(dir+'/metrics.json',JSON.stringify(metadata,null,2)+'\n');
copyFileSync('web/public/renders/m3/barlow.woff2',dir+'/barlow.woff2');
const tokens=readFileSync('web/src/generated/tokens.css','utf8');
const escape=text=>text.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
writeFileSync(dir+'/index.html',`<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Natura · Effects listening room</title><style>
@font-face{font-family:Barlow;src:url(barlow.woff2) format('woff2');font-display:swap}
${tokens}
*{box-sizing:border-box}body{margin:0;background:var(--color-panel);color:var(--color-text);font:var(--size-body) var(--font-body);line-height:1.6}main{max-width:var(--size-content);margin:auto;padding:var(--space-xl)}h1{font-size:var(--size-title)}h2{font-size:var(--size-heading)}article{background:var(--color-raised);border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-card);padding:var(--space-xl);margin:var(--space-lg) 0}a{color:var(--color-active)}small{color:var(--color-muted)}audio{width:100%;margin:var(--space-md) 0}a:focus-visible,audio:focus-visible{outline:var(--size-focus) solid var(--color-active);outline-offset:var(--space-xs)}
</style></head><body><main><p>DJ NATURAL SELECTION · NATURA · MILESTONE 5</p><h1>Effects listening room</h1><p>Ten original C++ effects studies, rendered at 48 kHz in Ultra quality. Stereo float WAV, seed 123, twelve seconds each. Sequencer input stops at eight seconds so the remaining four seconds reveal tails. No normalization. Each audition ends with the engine’s 10 ms POWER fade.</p><p><a href="/">Open the playable synth</a> · <a href="INDEX.md">Render index and listening checklist</a> · <a href="metrics.json">Measurements</a></p><p>Start quietly with your usual interface or wired headphones.</p>
${results.map(r=>`<article><h2>${escape(r.name)}</h2><p>${escape(r.description)}</p><audio controls preload="metadata" src="${r.file}"></audio><p>${escape(r.listen)}</p><p><a href="${r.file}" download>Download stereo WAV</a> · Peak ${r.peakDbFS.toFixed(2)} dBFS · RMS ${r.rmsDbFS.toFixed(2)} dBFS</p></article>`).join('\n')}
<p><small>These are engineering test projects. The full factory library, designed panel, song chain and browser file workflows arrive in later milestones. Owner listening and physical-device acceptance remain open.</small></p></main></body></html>\n`);
writeFileSync(dir+'/INDEX.md','# Milestone 5 listening renders\n\nTen original C++ effects studies. 48 kHz, Ultra 8x, stereo float32 WAV, twelve seconds, seed 123. Sequencer input stops at eight seconds; the last four seconds reveal tails. No normalization. Each audition ends with the engine’s 10 ms POWER fade.\n\n| Project | Peak dBFS | RMS dBFS | Listen for |\n| --- | ---: | ---: | --- |\n'+results.map(r=>`| [${r.name}](${r.file}) | ${r.peakDbFS.toFixed(2)} | ${r.rmsDbFS.toFixed(2)} | ${r.listen} |`).join('\n')+'\n\nThe native renderer supports --fx INDEX --stop-at 8 --seconds 12 --fade-out. Full browser song/file workflows remain M7. Record owner feedback in docs/SOUND_REVIEW.md.\n');
console.log(JSON.stringify(results.map(({name,peakDbFS,rmsDbFS,dc})=>({name,peakDbFS,rmsDbFS,dc})),null,2));
