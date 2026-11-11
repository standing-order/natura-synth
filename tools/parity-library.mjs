import {readFileSync,writeFileSync,mkdirSync,readdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const sha=bytes=>createHash('sha256').update(bytes).digest('hex'),binary=readFileSync('web/public/engine/natura-wasm.wasm'),module=await WebAssembly.compile(binary);
if(WebAssembly.Module.imports(module).length)throw Error('The standalone engine unexpectedly imports host functions.');
const e=new WebAssembly.Instance(module,{}).exports;e._initialize?.();if(!e.natura_init(48000))throw Error('WASM initialization failed');
const decoder=new TextDecoder(),encoder=new TextEncoder();
function load(path){const bytes=readFileSync(path);if(bytes.length>e.natura_document_capacity())throw Error('Fixture exceeds document limit');new Uint8Array(e.memory.buffer,e.natura_document_buffer(),bytes.length).set(bytes);const size=e.natura_document_read(bytes.length);if(!size)throw Error('C++ WASM rejected '+path);const canonical=decoder.decode(new Uint8Array(e.memory.buffer,e.natura_document_buffer(),size));const native=execFileSync('build/native/natura-library',['validate',path],{encoding:'utf8'});if(canonical!==native)throw Error('Canonical document parity mismatch: '+path);return canonical;}
const canonical=[];for(const directory of ['web/public/presets','tests/fixtures/documents','web/public/renders/m8'])for(const file of readdirSync(directory).filter(f=>/\.(natura|naturaproj)$/.test(f))){const text=load(directory+'/'+file);canonical.push({file:directory+'/'+file,sha256:sha(encoder.encode(text)),bitIdentical:true});}
mkdirSync('renders/m8',{recursive:true});const audio=[];
for(const file of readdirSync('web/public/renders/m8').filter(f=>/\.(natura|naturaproj)$/.test(f))){
  const path='web/public/renders/m8/'+file,name=file.replace(/\.(natura|naturaproj)$/,'.wav'),nativePath='renders/m8/'+name,bars=file.startsWith('evolve')?2:1;
  execFileSync('build/native/natura-render',[file.endsWith('.natura')?'--preset':'--project',path,'--offline','--bars',String(bars),'--quality','ultra','--sr','48000','--block','128','--seed','123','--out',nativePath]);
  const native=readFileSync(nativePath);load(path);const count=e.natura_candidate_export();const snapshot=new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),count).slice();if(!e.natura_init_quality(48000,8))throw Error('Fresh WASM initialization failed');new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),count).set(snapshot);if(!e.natura_snapshot_import(count))throw Error('Prepared document could not be applied');e.natura_set_seed(123);if(!e.natura_export_begin(0,bars,48000))throw Error('WASM loop export failed');
  const chunks=[];let frames=0;while((frames=e.natura_export_render(128))){const size=e.natura_wav_block(frames,0);chunks.push(Buffer.from(new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),size)));}
  if(e.natura_export_value(3)||!e.natura_wav_header(48000,e.natura_export_value(1)))throw Error('WASM export did not finish its tail');const wav=Buffer.concat([Buffer.from(new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),44)),...chunks]);if(!native.equals(wav))throw Error('PCM24 library export differs: '+file);
  audio.push({file:name,frames:e.natura_export_value(1),bitIdentical:true,nullRms:0,worstDifference:0,sha256:sha(wav)});
}
const report={sourceCommit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),engineSha256:sha(binary),memoryBytes:e.memory.buffer.byteLength,canonical,audio};writeFileSync('renders/m8/library-parity.json',JSON.stringify(report,null,2)+'\n');console.log(`${canonical.length} canonical documents and ${audio.length} PCM24 exports are byte-identical; fixed memory ${report.memoryBytes} bytes.`);
