import { createHash } from 'node:crypto';
import { chromium } from '@playwright/test';
import { execFileSync } from 'node:child_process';
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs';
const browser=await chromium.launch();
const count=JSON.parse(execFileSync('build/native/natura-render',['--catalog'],{encoding:'utf8'})).length;
mkdirSync('renders/m6',{recursive:true});
const results=[];
try{
  const page=await browser.newPage();
  await page.goto(process.env.PREVIEW_URL||'http://127.0.0.1:5173');
  const sequenceCount=await page.evaluate(async()=>{const e=(await WebAssembly.instantiate(await(await fetch('/engine/natura-wasm.wasm')).arrayBuffer(),{})).instance.exports;return e.natura_seq_fixture_count();});
  for(const kind of ['patch','sequence','fx']) for(const factor of [2,4,8]) for(let patch=0;patch<(kind==='patch'?count:kind==='fx'?10:sequenceCount);patch++) for(const rate of [44100,48000,96000,192000]){
    const path='renders/m6/native-'+kind+'-'+factor+'-'+patch+'-'+rate+'.f32';
    execFileSync('build/native/natura-render',['--raw',path,'--raw-right',path+'.right','--sr',String(rate),'--seconds','1.5','--block','17',kind==='patch'?'--patch':kind==='fx'?'--fx':'--sequence',String(patch),'--quality',factor===2?'eco':factor===4?'high':'ultra','--seed','123',...(kind==='patch'?['--demo']:[])]);
    const binary=Buffer.concat([readFileSync(path),readFileSync(path+'.right')]);const native=new Float32Array(binary.buffer,binary.byteOffset,binary.length/4);
    const wasm=await page.evaluate(async({rate,factor,patch,kind})=>{
      const bytes=await(await fetch('/engine/natura-wasm.wasm')).arrayBuffer();
      const e=(await WebAssembly.instantiate(bytes,{})).instance.exports;
      e._initialize?.();e.natura_init_quality(rate,factor);if(kind==='patch')e.natura_load_patch(patch);else if(kind==='fx')e.natura_fx_command(1,patch,0);else e.natura_seq_command(12,patch,0,0,0,0,0);e.natura_set_seed(123);e.natura_set_power(1);if(kind==='patch')e.natura_play_demo();else e.natura_seq_command(0,2,0,0,0,0,0);
      const frames=rate*1.5,out=new Float32Array(frames*2);
      const buffer=new Float32Array(e.memory.buffer,e.natura_left(),4096),right=new Float32Array(e.memory.buffer,e.natura_right(),4096);
      for(let offset=0;offset<frames;){const n=Math.min(128,frames-offset);e.natura_render(n);out.set(buffer.subarray(0,n),offset);out.set(right.subarray(0,n),frames+offset);offset+=n;}
      window.__parity=out;
      const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',out.buffer)),b=>b.toString(16).padStart(2,'0')).join('');
      return {hash,samples:out.length};
    },{rate,factor,patch,kind});
    const nativeHash=createHash('sha256').update(binary).digest('hex');
    if(wasm.samples!==native.length)throw Error('Parity sample count differs');
    let difference=0,squared=0,peak=0;
    for(const value of native)peak=Math.max(peak,Math.abs(value));
    if(nativeHash!==wasm.hash){const values=await page.evaluate(()=>Array.from(window.__parity));for(let i=0;i<native.length;i++){const delta=native[i]-values[i];difference=Math.max(difference,Math.abs(delta));squared+=delta*delta;}}
    const nullDb=difference?20*Math.log10(Math.sqrt(squared/native.length)):null;
    results.push({kind,rate,factor,patch,frames:native.length/2,channels:2,maxDifference:difference,nullDb,peak,bitIdentical:nativeHash===wasm.hash,nativeSha256:nativeHash,wasmSha256:wasm.hash});
    if(!(peak>0.001))throw Error('Parity fixture is silent: '+patch);
    if(nullDb!==null && nullDb>=-90)throw Error('Native/WASM parity failed: '+JSON.stringify(results.at(-1)));
  }
  const midi=[];
  for(let index=0;index<sequenceCount;index++){
    const file='renders/m6/project-'+index+'.mid';execFileSync('build/native/natura-render',['--sequence',String(index),'--seed','123','--seconds','.01','--midi-out',file]);
    const nativeHash=createHash('sha256').update(readFileSync(file)).digest('hex');
    const wasm=await page.evaluate(async index=>{const e=(await WebAssembly.instantiate(await(await fetch('/engine/natura-wasm.wasm')).arrayBuffer(),{})).instance.exports;e._initialize?.();e.natura_init_quality(48000,8);e.natura_seq_command(12,index,0,0,0,0,0);e.natura_set_seed(123);const length=e.natura_pattern_midi_export(0,123);const bytes=new Uint8Array(e.memory.buffer,e.natura_midi_file_buffer(),length);return {length,hash:Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',bytes)),b=>b.toString(16).padStart(2,'0')).join('')};},index);
    if(!wasm.length||wasm.hash!==nativeHash)throw Error('Native/WASM MIDI bytes differ for project '+index);midi.push({project:index,bytes:wasm.length,bitIdentical:true,sha256:nativeHash});
  }
  writeFileSync('renders/m6/midi-parity.json',JSON.stringify(midi,null,2)+'\n');
}finally{await browser.close();}
writeFileSync('renders/m6/parity.json',JSON.stringify(results,null,2)+'\n');
console.log(JSON.stringify({cases:results.length,bitIdentical:results.filter(r=>r.bitIdentical).length,worstNullDb:Math.max(...results.map(r=>r.nullDb??-Infinity)),maxDifference:Math.max(...results.map(r=>r.maxDifference))}));
