import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const directory='renders/m10-tuning';mkdirSync(directory,{recursive:true});
const hash=b=>createHash('sha256').update(b).digest('hex');
const binary=readFileSync('web/public/engine/natura-wasm.wasm'),module=await WebAssembly.compile(binary);
if(JSON.parse(readFileSync('web/public/renders/m10-tuning/metrics.json')).engineSha256!==hash(binary))throw Error('Tuning listening/review engine identity is stale');
if(WebAssembly.Module.imports(module).length)throw Error('Engine has imports');
const e=(await WebAssembly.instantiate(module,{})).exports;e._initialize?.();
const source=readFileSync('web/public/presets/factory-04.natura','utf8'),meta=JSON.parse(source).metadata;
const put=text=>{const b=Buffer.from(text);if(b.length>e.natura_document_capacity())throw Error('Oversize');new Uint8Array(e.memory.buffer,e.natura_document_buffer(),b.length).set(b);return b.length;};
const text=count=>Buffer.from(e.memory.buffer,e.natura_document_buffer(),count).toString();
const cases=[['five-equal','-',64],['five-equal','gaps',62],['five-equal','gaps',61],['negative','-',64],['unison','-',72]];
const results=[];
for(const [scale,map,note] of cases){
  const scl=`tests/fixtures/tuning/${scale}.scl`,kbm=map==='-'?'-':`tests/fixtures/tuning/${map}.kbm`,files={scale:readFileSync(scl,'utf8'),...(kbm==='-'?{}:{mapping:readFileSync(kbm,'utf8')})};
  const canonical=execFileSync('build/native/natura-library',['tune','web/public/presets/factory-04.natura',scl,kbm],{encoding:'utf8'}),file=`${directory}/${scale}-${map}.natura`;writeFileSync(file,canonical);
  for(const rate of [44100,48000,96000,192000])for(const factor of [2,4,8]){
    e.natura_init_quality(rate,factor);if(!e.natura_document_read(put(source)))throw Error('Source read');const original=e.natura_candidate_export();
    if(!e.natura_tuning_import(original,put(JSON.stringify(files))))throw Error(text(e.natura_document_error()));const count=e.natura_candidate_export();
    const written=e.natura_document_write(count,0,put(JSON.stringify(meta)));if(!written||text(written)!==canonical)throw Error('Native/WASM tuning parse/canonical differs');
    if(!e.natura_snapshot_import(e.natura_candidate_export()))throw Error('Snapshot');
    const quality=factor===2?'eco':factor===4?'high':'ultra',path=`${directory}/current.f32`;
    execFileSync('build/native/natura-render',['--preset',file,'--raw',path,'--raw-right',path+'.right','--sr',String(rate),'--quality',quality,'--seconds','.25','--block','17','--note',String(note),'--seed','123']);
    const native=Buffer.concat([readFileSync(path),readFileSync(path+'.right')]);
    const params=JSON.parse(readFileSync('params/parameters.json')).parameters;e.natura_set_parameter(params.findIndex(p=>p.id==='quality.mode'),factor===2?0:factor===4?1:2);
    e.natura_set_seed(123);e.natura_set_power(1);e.natura_note_on(note,100,0);e.natura_note_off(note,Math.trunc(rate*.25*.7));
    const frames=rate/4,out=new Float32Array(frames*2),l=new Float32Array(e.memory.buffer,e.natura_left(),4096),r=new Float32Array(e.memory.buffer,e.natura_right(),4096);
    for(let at=0;at<frames;){const n=Math.min(128,frames-at);if(!e.natura_render(n))throw Error('Render');out.set(l.subarray(0,n),at);out.set(r.subarray(0,n),frames+at);at+=n;}
    const wasm=Buffer.from(out.buffer),identical=hash(native)===hash(wasm);if(!identical)throw Error(`Tuning audio differs: ${scale}/${map}/${note}/${rate}/${factor}`);
    let peak=0;for(const sample of out)peak=Math.max(peak,Math.abs(sample));if((note===61)!==(peak===0))throw Error('Mapped/silent expectation');
    results.push({scale,map,note,rate,factor,frames,peak,bitIdentical:identical,sha256:hash(wasm),documentSha256:hash(canonical)});
  }
}
const exports=[];
for(const [file,wav] of [['web/public/help/recipes/warm-pad.natura','equal-temperament.wav'],['web/public/renders/m10-tuning/just-major.natura','just-major.wav']]){
  e.natura_init_quality(48000,8);if(!e.natura_document_read(put(readFileSync(file,'utf8')))||!e.natura_snapshot_import(e.natura_candidate_export()))throw Error('Tuned export state');
  e.natura_set_seed(123);if(!e.natura_export_begin(0,1,48000))throw Error('Export begin');const chunks=[];let frames=0;
  while((frames=e.natura_export_render(128))){const n=e.natura_wav_block(frames,0);chunks.push(Buffer.from(new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),n)));}
  if(e.natura_export_value(3)||!e.natura_wav_header(48000,e.natura_export_value(1)))throw Error('Truncated export');
  const rendered=Buffer.concat([Buffer.from(e.memory.buffer,e.natura_wav_buffer(),44).slice(),...chunks]),expected=readFileSync('web/public/renders/m10-tuning/'+wav);
  if(!rendered.equals(expected))throw Error('Published tuned PCM24 export differs');exports.push({file:wav,frames:e.natura_export_value(1),bitIdentical:true,sha256:hash(rendered)});
}
const report={engineSha256:hash(binary),memoryBytes:e.memory.buffer.byteLength,imports:0,cases:results.length,canonicalCases:results.length,exports,results};writeFileSync(directory+'/parity.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify({cases:results.length,bitIdentical:results.filter(r=>r.bitIdentical).length,memoryBytes:report.memoryBytes,exports:exports.length}));
