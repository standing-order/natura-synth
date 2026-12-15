import { instantiate,type WasmEngine } from '../../../engine-wasm/abi';
import type {PatternChild} from '../bridge/EngineBridge';
import {sequencer} from '../generated/sequencer';
import { PcmRing } from './pcm-ring';
import {selection} from '../generated/selection';
interface Request {type:'wav'|'midi'|'select'|'sounds'|'record-start'|'record-data'|'record-stop';snapshot:Float64Array;rate:number;song?:boolean;bars?:number;pattern?:number;seed?:number;kind?:number;parentA?:number;parentB?:number;amount?:number;locks?:number;kept?:Float64Array[];buffer?:SharedArrayBuffer;samples?:Float32Array;overflow?:boolean;left?:Float64Array;right?:Float64Array;perParameter?:boolean;}
let module:WebAssembly.Module|undefined,recordEngine:WasmEngine|undefined,recordRing:PcmRing|undefined,recordTimer:ReturnType<typeof setInterval>|undefined,recordChunks:Uint8Array[]=[],recordFrames=0,recordRate=0;
const pause=()=>new Promise<void>(resolve=>setTimeout(resolve,0));
async function engine(rate:number):Promise<WasmEngine>{module??=await WebAssembly.compileStreaming(fetch('/engine/natura-wasm.wasm'));return instantiate(module,rate);}
function load(e:WasmEngine,data:Float64Array):void {if(data.length>e.natura_snapshot_capacity())throw Error('The pattern snapshot is too large.');new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),data.length).set(data);if(!e.natura_snapshot_import(data.length))throw Error('The pattern snapshot could not be loaded.');}
function candidateData(e:WasmEngine):Float64Array {const count=e.natura_candidate_export();if(!count)throw Error('The generated pattern could not be read.');return new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),count).slice();}
function pcm(e:WasmEngine,count:number,input=0):Uint8Array {const size=e.natura_wav_block(count,input);return new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),size).slice();}
function finishWav(e:WasmEngine,chunks:Uint8Array[],rate:number,frames:number):Blob {if(!e.natura_wav_header(rate,frames))throw Error('This recording exceeds the WAV file size limit.');const header=new Uint8Array(e.memory.buffer,e.natura_wav_buffer(),44).slice();return new Blob([header,...chunks] as BlobPart[],{type:'audio/wav'});}
function acceptPcm(samples:Float32Array):void {const e=recordEngine;if(!e)return;const left=new Float32Array(e.memory.buffer,e.natura_input_left(),4096),right=new Float32Array(e.memory.buffer,e.natura_input_right(),4096);for(let start=0;start<samples.length/2;start+=4096){const count=Math.min(4096,samples.length/2-start);for(let i=0;i<count;i++){left[i]=samples[(start+i)*2];right[i]=samples[(start+i)*2+1];}recordChunks.push(pcm(e,count,1));recordFrames+=count;}if(recordFrames*6>0xffffffff-36)throw Error('The recording reached the WAV file size limit.');}
function drain():void {if(!recordRing)return;if(recordRing.load(3))throw Error('Audio recording overflowed. Stop other background work and record again.');while((recordRing.load(0)>>>0)!==(recordRing.load(1)>>>0))acceptPcm(recordRing.drain());self.postMessage({type:'record-progress',frames:recordFrames,rate:recordRate});}
async function fitness(e:WasmEngine,rate:number):Promise<{peak:number;rms:number;pre:number;dc:number;pass:boolean;frames:number}>{if(!e.natura_fitness_begin(rate))throw Error('The audition engine could not start.');let blocks=0;while(e.natura_fitness_render())if((++blocks&31)===0)await pause();return {peak:e.natura_fitness_value(0),rms:e.natura_fitness_value(1),pre:e.natura_fitness_value(2),dc:e.natura_fitness_value(3),pass:!!e.natura_fitness_value(5),frames:e.natura_fitness_value(4)};}
self.onmessage=async({data}:MessageEvent<Request>)=>{
  try{
    if(data.type==='record-data'){acceptPcm(data.samples!);self.postMessage({type:'record-progress',frames:recordFrames,rate:recordRate});return;}
    if(data.type==='record-stop'){if(recordTimer)clearInterval(recordTimer);drain();if(data.overflow)throw Error('Audio recording overflowed. The incomplete take was discarded.');if(!recordEngine||!recordFrames)throw Error('No audio was captured.');const blob=finishWav(recordEngine,recordChunks,recordRate,recordFrames);self.postMessage({type:'complete',blob,frames:recordFrames,rate:recordRate});recordChunks=[];recordEngine=undefined;return;}
    const e=await engine(data.rate);
    if(data.type==='record-start'){recordEngine=e;recordChunks=[];recordFrames=0;recordRate=data.rate;recordRing=data.buffer?new PcmRing(data.buffer):undefined;if(recordRing)recordTimer=setInterval(()=>{try{drain();}catch(cause){if(recordTimer)clearInterval(recordTimer);self.postMessage({type:'error',message:cause instanceof Error?cause.message:String(cause)});}},20);self.postMessage({type:'record-ready'});return;}
    load(e,data.snapshot);
    if(data.type==='sounds'){
      const put=(values:Float64Array)=>new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),values.length).set(values);
      const audition=async()=>{if(!e.natura_sound_fitness(data.rate))throw Error('The sound audition could not start.');let blocks=0;while(e.natura_sound_render())if((++blocks&15)===0)await pause();return {peak:e.natura_sound_value(0),rms:e.natura_sound_value(1),pre:e.natura_sound_value(2),dc:e.natura_sound_value(3),pass:!!e.natura_sound_value(5),frames:e.natura_sound_value(4)};};
      put(data.left??data.snapshot);if(!e.natura_sound_base((data.left??data.snapshot).length))throw Error('Parent A could not be read.');const parent=await audition();if(!parent.pass)throw Error('Parent A must be audible, below −1 dBFS before the limiter and free of sustained DC.');
      if(data.right){put(data.right);if(!e.natura_sound_second(data.right.length))throw Error('Parent B could not be read.');}
      for(let i=0;i<(data.kept?.length??0);i++){put(data.kept![i]);if(!e.natura_sound_parent(i,data.kept![i].length))throw Error('A kept sound could not be read.');}
      const children:PatternChild[]=[];let rejected=0;const target=data.kind===0?1:8;
      for(let attempt=0;attempt<selection.attempts&&children.length<target;attempt++){
        const candidate=e.natura_sound_candidate(data.kind??0,(1<<(data.kept?.length??0))-1,data.amount??selection.amountInitial,data.locks??0,Number(data.perParameter),(data.seed??1)+attempt*7919);
        if(!candidate){rejected++;continue;}
        let stats=await audition();if(!stats.pass){rejected++;continue;}for(let pass=0;pass<selection.matchPasses&&!e.natura_sound_matched(parent.rms);pass++){if(!e.natura_sound_match(parent.rms))break;stats=await audition();}
        if(!stats.pass||!e.natura_sound_matched(parent.rms)){rejected++;continue;}const snapshot=candidateData(e);if(children.some(c=>c.snapshot.every((n,i)=>n===snapshot[i]))){rejected++;continue;}
        const child:PatternChild={snapshot,stats};
        if(data.kind===2){
          // The engine returns its two kept slots in bits 1–3 and 4–6.
          const a=(candidate>>>1)&7,b=(candidate>>>4)&7;
          if(!data.kept?.[a]||!data.kept[b])throw Error('Missing parent for the generated sound.');
          child.parentIndices=[a,b];
        }
        children.push(child);self.postMessage({type:'selection-progress',completed:children.length,total:target,rejected});await pause();
      }
      if(children.length!==target)throw Error(`Only ${children.length} sounds passed the one-second safety and loudness checks. Use gentler mutation or different parents.`);self.postMessage({type:'complete',children,parent,rejected});return;
    }
    if(data.type==='midi'){const size=data.song?e.natura_song_midi_export(data.seed??1):e.natura_pattern_midi_export(data.pattern??0,data.seed??1);if(!size)throw Error('This pattern or song could not be exported to MIDI.');const bytes=new Uint8Array(e.memory.buffer,data.song?e.natura_song_midi_buffer():e.natura_midi_file_buffer(),size).slice();self.postMessage({type:'complete',blob:new Blob([bytes],{type:'audio/midi'})});return;}
    if(data.type==='wav'){if(!e.natura_export_begin(Number(data.song),data.bars??1,data.rate))throw Error('Choose a nonempty song and a loop within the 4 GB WAV limit. External input must be captured with Record Audio.');const chunks:Uint8Array[]=[];let count=0,blocks=0;while((count=e.natura_export_render(4096))>0){chunks.push(pcm(e,count));if((++blocks&31)===0){self.postMessage({type:'progress',frames:e.natura_export_value(1),contentFrames:e.natura_export_value(2)});await pause();}}if(e.natura_export_value(3))throw Error('The effect tail exceeded 60 seconds. Lower feedback and export again, or capture the performance with Record Audio.');self.postMessage({type:'complete',blob:finishWav(e,chunks,data.rate,e.natura_export_value(1)),frames:e.natura_export_value(1),rate:data.rate});return;}
    if(data.type==='select'){
      const base=data.snapshot;
      new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),base.length).set(base);if(!e.natura_candidate_base(base.length))throw Error('The parent pattern could not be read.');
      const parent=await fitness(e,data.rate);if(!parent.pass)throw Error('The parent needs a safe audible level before breeding: peak above −60 dBFS, headroom below −1 dBFS, and no sustained DC. Lower the output or feedback, or choose another pattern.');
      for(let i=0;i<(data.kept?.length??0);i++){const kept=data.kept![i];new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),kept.length).set(kept);if(!e.natura_candidate_parent(i,kept.length))throw Error('A kept parent could not be loaded.');}
      const children:{snapshot:Float64Array;stats:Awaited<ReturnType<typeof fitness>>}[]=[];let rejected=0;
      for(let attempt=0;attempt<sequencer.advanced.fitnessAttempts&&children.length<8;attempt++){
        if(!e.natura_candidate_make(data.kind??0,data.parentA??data.pattern??0,data.kind===2?(1<<(data.kept?.length??0))-1:data.parentB??0,data.amount??35,data.locks??0,(data.seed??1)+attempt*7919))throw Error('Choose valid parent patterns and unlocked genes.');
        let stats=await fitness(e,data.rate);if(!stats.pass){rejected++;continue;}
        for(let pass=0;pass<sequencer.advanced.fitnessMatchPasses&&!e.natura_candidate_matched(parent.rms);pass++){if(!e.natura_candidate_match(parent.rms))break;stats=await fitness(e,data.rate);}
        if(!stats.pass||!e.natura_candidate_matched(parent.rms)){rejected++;continue;}
        children.push({snapshot:candidateData(e),stats});self.postMessage({type:'selection-progress',completed:children.length,total:8,rejected});await pause();
      }
      if(children.length!==8)throw Error(`Only ${children.length} children passed the two-bar safety and loudness tests. Try gentler mutation or a different parent.`);
      self.postMessage({type:'complete',children,parent,rejected});
    }
  }catch(cause){if(recordTimer)clearInterval(recordTimer);self.postMessage({type:'error',message:cause instanceof Error?cause.message:String(cause)});}
};
