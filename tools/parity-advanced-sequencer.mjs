import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
mkdirSync('renders/m7',{recursive:true});const sha=bytes=>createHash('sha256').update(bytes).digest('hex');
const binary=readFileSync('web/public/engine/natura-wasm.wasm'),module=await WebAssembly.compile(binary),results=[];
for(const song of [false,true]){
  const path=`renders/m7/native-${song?'song':'loop'}.wav`;
  execFileSync('build/native/natura-render',[...(song?['--song']:['--sequence','3']),'--offline','--quality','ultra','--seed','123','--sr','48000','--block','128','--out',path]);
  const native=readFileSync(path),e=(await WebAssembly.instantiate(module,{})).exports;e._initialize?.();if(!e.natura_init_quality(48000,8))throw Error('WASM init failed');
  if(!e.natura_seq_command(song?29:12,song?0:3,0,0,0,0,0))throw Error('Fixture load failed');e.natura_set_seed(123);
  const size=e.natura_snapshot_export(),snapshot=new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),size).slice();
  if(!e.natura_init_quality(48000,8))throw Error('Fresh WASM init failed');new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),size).set(snapshot);if(!e.natura_snapshot_import(size)||!e.natura_export_begin(Number(song),4,48000))throw Error('WASM export init failed');
  const chunks=[];let count=0;while((count=e.natura_export_render(128))){const bytes=e.natura_wav_block(count,0);chunks.push(Buffer.from(new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),bytes)));}
  if(e.natura_export_value(3)||!e.natura_wav_header(48000,e.natura_export_value(1)))throw Error('WASM export failed');const wav=Buffer.concat([Buffer.from(new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),44)),...chunks]);
  if(wav.length!==native.length)throw Error('Export length mismatch');let squared=0,worst=0;for(let at=44;at<wav.length;at+=3){const difference=(wav.readIntLE(at,3)-native.readIntLE(at,3))/8388607;worst=Math.max(worst,Math.abs(difference));squared+=difference*difference;}const rms=Math.sqrt(squared/((wav.length-44)/3));
  const result={kind:song?'song':'loop',sampleRate:48000,channels:2,bits:24,frames:e.natura_export_value(1),contentFrames:e.natura_export_value(2),bitIdentical:sha(native)===sha(wav),worstDifference:worst,nullRms:rms,nullDbFS:rms?20*Math.log10(rms):null,nativeSha256:sha(native),wasmSha256:sha(wav)};results.push(result);
  if(worst>=.0000316227766017)throw Error('Native/WASM export null exceeds -90 dBFS: '+JSON.stringify(result));
}
const report={sourceCommit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),engineSha256:sha(binary),results};writeFileSync('renders/m7/export-parity.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));
