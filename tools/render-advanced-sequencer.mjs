import {readFileSync,writeFileSync,mkdirSync,copyFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const dir='web/public/renders/m7';mkdirSync(dir,{recursive:true});
const sha=data=>createHash('sha256').update(data).digest('hex');
const fixtures=[
  {name:'Four-pattern song',file:'four-pattern-song.wav',args:['--song'],listen:'Hear the acid phrase, its octave-up repeat, a sparse low passage, and the ratcheted final section. Changes should feel continuous; the delay and reverb should decay naturally after the song stops.'},
  {name:'Polymeter loop',file:'polymeter-loop.wav',args:['--sequence','3'],listen:'Four-note chords and probability run against the independent 15-step and 7-step modulation lanes. Listen for a stable pulse while the cutoff and stereo position evolve.'},
];
const results=[];
for(const fixture of fixtures){
  const report=JSON.parse(execFileSync('build/native/natura-render',[...fixture.args,'--offline','--quality','ultra','--sr','48000','--block','128','--seed','123','--out',dir+'/'+fixture.file],{encoding:'utf8'}));
  const bytes=readFileSync(dir+'/'+fixture.file);
  if(bytes.toString('ascii',0,4)!=='RIFF'||bytes.readUInt16LE(20)!==1||bytes.readUInt16LE(22)!==2||bytes.readUInt16LE(34)!==24||bytes.readUInt32LE(40)!==bytes.length-44)throw Error('Invalid PCM24 stereo WAV');
  let peak=0,squared=0,dcLeft=0,dcRight=0;
  for(let at=44;at<bytes.length;at+=6){const left=bytes.readIntLE(at,3)/8388607,right=bytes.readIntLE(at+3,3)/8388607;peak=Math.max(peak,Math.abs(left),Math.abs(right));squared+=left*left+right*right;dcLeft+=left;dcRight+=right;}
  const frames=(bytes.length-44)/6;if(frames!==report.frames||peak<=.001||peak>=1||report.eventErrors)throw Error('Render is silent, clipped or has scheduling errors');
  results.push({...fixture,args:undefined,...report,seconds:frames/report.sampleRate,tailSeconds:(frames-report.contentFrames)/report.sampleRate,peakDbFS:20*Math.log10(peak),rmsDbFS:20*Math.log10(Math.sqrt(squared/(frames*2))),dc:Math.max(Math.abs(dcLeft),Math.abs(dcRight))/frames,sha256:sha(bytes)});
}
const metadata={sourceCommit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),engineSha256:sha(readFileSync('web/public/engine/natura-wasm.wasm')),nativeRendererSha256:sha(readFileSync('build/native/natura-render')),sampleRate:48000,format:'stereo PCM24 WAV',oversampling:8,seed:123,normalization:false,results};
writeFileSync(dir+'/metrics.json',JSON.stringify(metadata,null,2)+'\n');copyFileSync('web/public/renders/m3/barlow.woff2',dir+'/barlow.woff2');
const tokens=readFileSync('web/src/generated/tokens.css','utf8');
writeFileSync(dir+'/index.html',`<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Natura · Advanced sequencer listening room</title><style>
@font-face{font-family:Barlow;src:url(barlow.woff2) format('woff2');font-display:swap}
${tokens}
*{box-sizing:border-box}body{margin:0;background:var(--color-panel);color:var(--color-text);font:var(--size-body) var(--font-body);line-height:1.6}main{max-width:var(--size-content);margin:auto;padding:var(--space-xl)}h1{font-size:var(--size-title)}h2{font-size:var(--size-heading)}article{background:var(--color-raised);border:var(--size-rule) solid var(--color-line);padding:var(--space-xl);margin:var(--space-lg) 0}a{color:var(--color-active)}audio{width:100%;margin:var(--space-md) 0}a:focus-visible,audio:focus-visible{outline:var(--size-focus) solid var(--color-active);outline-offset:var(--space-xs)}
</style></head><body><main><p>NATURA · MILESTONE 7</p><h1>Advanced sequencer listening room</h1><p>Two original engine studies, rendered at 48 kHz in Ultra quality as stereo 24-bit WAV. Seed 123, no normalization. The engine retains release and effect tails after the final bar.</p><p><a href="/">Open the synth</a> · <a href="INDEX.md">Render index</a> · <a href="metrics.json">Measurements</a></p>
${results.map(r=>`<article><h2>${r.name}</h2><audio controls preload="metadata" src="${r.file}"></audio><p>${r.listen}</p><p>${r.seconds.toFixed(3)} s · tail ${r.tailSeconds.toFixed(3)} s · peak ${r.peakDbFS.toFixed(2)} dBFS · RMS ${r.rmsDbFS.toFixed(2)} dBFS</p><a href="${r.file}" download>Download stereo WAV</a></article>`).join('\n')}
<p>The current visual design is provisional. M1 reference-device acceptance remains open.</p></main></body></html>\n`);
writeFileSync(dir+'/INDEX.md','# Milestone 7 listening renders\n\n48 kHz, stereo PCM24, Ultra 8x, seed 123, no normalization. Offline engine boundaries and naturally decaying tails.\n\n| Study | Duration | Tail | Peak dBFS | RMS dBFS | Listen for |\n| --- | ---: | ---: | ---: | ---: | --- |\n'+results.map(r=>`| [${r.name}](${r.file}) | ${r.seconds.toFixed(3)} s | ${r.tailSeconds.toFixed(3)} s | ${r.peakDbFS.toFixed(2)} | ${r.rmsDbFS.toFixed(2)} | ${r.listen} |`).join('\n')+'\n\nNative CLI: `--song --offline --out FILE.wav` or `--sequence 3 --offline --out FILE.wav`. The browser exposes loop/song export, master recording and MIDI files through EngineBridge.\n');
console.log(JSON.stringify(results.map(({name,frames,contentFrames,tailSeconds,peakDbFS,rmsDbFS,dc})=>({name,frames,contentFrames,tailSeconds,peakDbFS,rmsDbFS,dc})),null,2));
