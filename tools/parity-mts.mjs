import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const dir='renders/m10-mts';mkdirSync(dir,{recursive:true});
const hash=b=>createHash('sha256').update(b).digest('hex');
const binary=readFileSync('web/public/engine/natura-wasm.wasm'),module=await WebAssembly.compile(binary);
if(WebAssembly.Module.imports(module).length)throw Error('Unexpected WASM imports');
const e=(await WebAssembly.instantiate(module,{})).exports;e._initialize?.();
const source=readFileSync('web/public/presets/factory-04.natura','utf8'),metadata=JSON.parse(source).metadata;
const put=text=>{const bytes=Buffer.from(text);if(bytes.length>e.natura_document_capacity())throw Error('Oversize');new Uint8Array(e.memory.buffer,e.natura_document_buffer(),bytes.length).set(bytes);return bytes.length;};
const text=count=>Buffer.from(e.memory.buffer,e.natura_document_buffer(),count).toString();
const packet=JSON.parse(execFileSync('build/native/natura-mts-test-client',['--once'],{encoding:'utf8'}));
e.natura_init_quality(48000,4);if(!e.natura_document_read(put(source))||!e.natura_snapshot_import(e.natura_candidate_export()))throw Error('Source load');e.natura_render(1024);
new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),packet.values.length).set(packet.values);
if(!e.natura_mts_apply(packet.values.length))throw Error('Official client packet was not applied');
const count=e.natura_snapshot_export();const canonical=text(e.natura_document_write(count,0,put(JSON.stringify(metadata))));
const file=dir+'/client-snapshot.natura';writeFileSync(file,canonical);
if(execFileSync('build/native/natura-library',['validate',file],{encoding:'utf8'})!==canonical)throw Error('Native/WASM MTS canonical mismatch');
const params=JSON.parse(readFileSync('params/parameters.json')).parameters,qualityId=params.findIndex(p=>p.id==='quality.mode');
const cases=[...Array.from({length:17},(_,channel)=>({channel,note:69,silent:false})),{channel:16,note:60,silent:true},{channel:1,note:61,silent:true},{channel:0,note:60,silent:false}];
const results=[];
for(const {channel,note,silent} of cases)for(const rate of [44100,48000,96000,192000])for(const factor of [2,4,8]){
 const path=dir+'/current.f32',quality=factor===2?'eco':factor===4?'high':'ultra';
 execFileSync('build/native/natura-render',['--preset',file,'--raw',path,'--raw-right',path+'.right','--sr',String(rate),'--quality',quality,'--seconds','.25','--block','17','--note',String(note),'--channel',String(channel),'--seed','123']);
 const native=Buffer.concat([readFileSync(path),readFileSync(path+'.right')]);
 e.natura_init_quality(rate,factor);if(!e.natura_document_read(put(canonical))||!e.natura_snapshot_import(e.natura_candidate_export()))throw Error('Snapshot load');e.natura_set_parameter(qualityId,factor===2?0:factor===4?1:2);e.natura_set_seed(123);e.natura_set_power(1);
 const frames=rate/4,off=Math.trunc(frames*.7);if(channel<16){e.natura_midi(0x90+channel,note,100,0,0,0);e.natura_midi(0x80+channel,note,64,0,0,off/rate);}else{e.natura_note_on(note,100,0);e.natura_note_off(note,off);}
 const out=new Float32Array(frames*2),left=new Float32Array(e.memory.buffer,e.natura_left(),4096),right=new Float32Array(e.memory.buffer,e.natura_right(),4096);
 for(let at=0;at<frames;){const n=Math.min(128,frames-at);if(!e.natura_render(n))throw Error('Render');out.set(left.subarray(0,n),at);out.set(right.subarray(0,n),frames+at);at+=n;}
 const wasm=Buffer.from(out.buffer);if(!native.equals(wasm))throw Error(`MTS parity mismatch ${channel}/${note}/${rate}/${factor}`);
 let peak=0;for(const v of out)peak=Math.max(peak,Math.abs(v));if(silent!==(peak===0))throw Error('Filter expectation');
 results.push({channel,note,rate,factor,frames,peak,bitIdentical:true,sha256:hash(wasm)});
}
const report={engineSha256:hash(binary),memoryBytes:e.memory.buffer.byteLength,imports:0,clientCommit:'f214739b8832e7f297cb9970d0c0efbf783f1462',cases:results.length,canonicalSha256:hash(canonical),results};
writeFileSync(dir+'/parity.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify({cases:results.length,bitIdentical:results.length,memoryBytes:report.memoryBytes}));
