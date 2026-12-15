import workletUrl from '../../../engine-wasm/processor.ts?worker&url';
import editorWorkerUrl from '../audio/editor.worker.ts?worker&url';
import libraryWorkerUrl from '../audio/library.worker.ts?worker&url';
import * as storage from '../store/library';
import type {SoundMetadata,LibraryEntry} from '../store/library';
import {zip,unzip} from '../store/backup';
import { createPcmRing } from '../audio/pcm-ring';
import benchmarkWorkerUrl from '../audio/benchmark.worker.ts?worker&url';
import liveLoadWorkerUrl from '../audio/live-load.worker.ts?worker&url';
import { parameters, type ParameterId } from '../generated/parameters';
import { createRing, Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH,STATE_OFFSET,TIMING_OFFSET,MIDI_WIDTH } from '../audio/ring';
import { modulation } from '../generated/modulation';
import { sequencer } from '../generated/sequencer';
import type { EngineBridge, AudioStatus, AudioDiagnostics, BasicPatch, AuditionKey, BenchmarkReport,ModulationState,SequenceState,PatternChild,SelectionResult,TuningInfo,MtsStatus } from './EngineBridge';
export class WebEngineBridge implements EngineBridge {
  private context?: AudioContext;
  private clockMapper?:WebAssembly.Exports&{_initialize?:()=>void;natura_clock_init:(rate:number)=>number;natura_clock_reset:()=>void;natura_clock_observe:(milliseconds:number,seconds:number)=>void;natura_clock_timestamp:(frame:number)=>number;natura_clock_anchor_valid:(ms:number,seconds:number,now:number,current:number,base:number,output:number)=>number};
  private clockUsesOutputTimestamp=false;
  private midiEpochAnnounced=false;
  private midiObservationAt=0;
  private node?: AudioWorkletNode;
  private commandRing?: Ring;
  private telemetryRing?: Ring;
  private readonly command = new Float64Array(COMMAND_WIDTH);
  private readonly latest = new Float64Array(TELEMETRY_WIDTH);
  private fresh = false;
  private lastRequest = 0;
  private powered = false;
  private observedFrames=0;
  private observedGaps=0;
  private observedErrors=0;
  private patches: BasicPatch[] = [];
  private keys: AuditionKey[] = [];
  private keyboardBanks:AuditionKey[][]=[];
  private keyboardCodes: string[] = [];
  private midiAccess?: MIDIAccess;
  private midiInput?: MIDIInput;
  private midiOutput?:MIDIOutput;
  private midiPoll?:ReturnType<typeof setInterval>;
  private lastMidiStartTime=0;
  private midiRing?:Ring;
  private readonly midiEvent=new Float64Array(MIDI_WIDTH);
  private readonly midiBytes=new Uint8Array(3);
  private sequenceState?:SequenceState;
  private noteNames:string[]=[];
  private effectFixtures:{name:string;description:string}[]=[];
  private sequenceFixtures:{name:string;description:string}[]=[];
  private lastSequenceCommand=0;
  private sequenceRequestPending=false;
  private sequenceRequestTime=0;
  private stream?: MediaStream;
  private source?: MediaStreamAudioSourceNode;
  private sequence = 0;
  // Startup telemetry cannot acknowledge controls that have not been sent yet.
  private readonly pending = new Float64Array(parameters.length).fill(Infinity);
  private gestures = new Set<ParameterId>();
  private values = new Map(parameters.map(p => [p.id, Number(p.default)]));
  private readonly shared = globalThis.crossOriginIsolated === true;
  private initialization?: Promise<void>;
  private benchmarkWorker?: Worker;
  private liveLoad?:Int32Array;
  private liveLoadWorker?:Worker;
  private cpuMonitorRequested=false;
  private liveCpu:AudioDiagnostics['liveCpu']={status:'off',percent:null,samples:0,seconds:0};
  private liveCpuAt=0;
  private mtsStatus:MtsStatus={status:'disconnected',name:'',message:''};
  private mtsTimer?:ReturnType<typeof setTimeout>;
  private mtsAbort?:AbortController;
  private mtsGeneration=0;
  private benchmarkSerial = 0;
  private rejectBenchmark?: (cause: Error) => void;
  private modulationState?:ModulationState;
  private rangeDirty=false;
  private lastStateRequest=0;
  private stateRequestPending=false;
  private controlErrors=0;
  private readonly pendingRoutes=new Map<number,{sequence:number;route:ModulationState['routes'][number]}>();
  private readonly pendingTargets=new Map<number,{sequence:number;target:ModulationState['macros'][number]['targets'][number]}>();
  private storedMappingRevision=0;
  private requestId=0;
  private lastSoundStamp=0;
  soundStamp():number{return this.lastSoundStamp;}
  private readonly documentRun=crypto.randomUUID();
  private requests=new Map<number,{resolve:(text:string)=>void;reject:(cause:Error)=>void;timeout:ReturnType<typeof setTimeout>}>();
  private editorRequests=new Map<number,{resolve:(values:Float64Array|undefined)=>void;reject:(cause:Error)=>void;timeout:ReturnType<typeof setTimeout>}>();
  private editorWorker?:Worker;private rejectEditor?: (cause:Error)=>void;
  private editorSerial=0;
  private recordingWorker?:Worker;private recordingPoll?:ReturnType<typeof setInterval>;
  private rejectRecording?:(cause:Error)=>void;private rejectRecordingReady?:(cause:Error)=>void;
  private recordingResult?:Promise<Blob>;private finishRecording?:()=>void;
  private compareSlots:(Float64Array|undefined)[]=[];
  private factoryIndex?:LibraryEntry[];
  constructor(private readonly onError: (message: string) => void = () => {}) {}
  private documentJob(request:Record<string,unknown>):Promise<{text:string;snapshot:Float64Array}>{return new Promise((resolve,reject)=>{
    // WebKit can retain an aborted module load across reloads under COEP.
    const url=new URL(libraryWorkerUrl,import.meta.url);url.searchParams.set('run',`${this.documentRun}-${++this.requestId}`);const worker=new Worker(url,{type:'module',credentials:'same-origin'});const timeout=setTimeout(()=>{worker.terminate();reject(Error('The document worker timed out.'));},30000);
    const finish=()=>{clearTimeout(timeout);worker.terminate();};worker.onmessage=({data})=>{finish();if(data.ok)resolve(data);else reject(Error(data.error));};worker.onerror=event=>{event.preventDefault();finish();reject(Error('The document worker stopped.'));};try{worker.postMessage({...request,...(request.metadata?{metadata:JSON.parse(JSON.stringify(request.metadata))}:{})});}catch(cause){finish();reject(cause);}
  });}
  async tuningInfo():Promise<TuningInfo>{const v=await this.editorRequest('tuning-info');if(!v)throw Error('The tuning state was empty.');return {scaleLoaded:!!v[0],mappingLoaded:!!v[1],degrees:v[2],mapSize:v[3],first:v[4],last:v[5],reference:v[6],frequency:v[7],mapped:v[8],external:!!v[9]};}
  async importTuning(files:{scale?:string;mapping?:string}):Promise<void>{const result=await this.documentJob({action:'tuning',files,snapshot:await this.snapshot()});this.disconnectMtsEsp();await this.editorRequest('tuning',{values:result.snapshot,reset:false});this.rangeDirty=true;}
  async resetTuning():Promise<void>{this.disconnectMtsEsp();await this.editorRequest('tuning',{values:await this.snapshot(),reset:true});this.rangeDirty=true;}
  mtsEspStatus():MtsStatus{return {...this.mtsStatus};}
  disconnectMtsEsp():void{++this.mtsGeneration;if(this.mtsTimer)clearTimeout(this.mtsTimer);this.mtsTimer=undefined;this.mtsAbort?.abort();this.mtsAbort=undefined;this.mtsStatus={status:'disconnected',name:'',message:'Last applied tuning retained. Reset or import a scale to replace it.'};}
  async connectMtsEsp(key:string):Promise<void>{
    if(!this.powered)throw Error('Turn POWER on before connecting MTS-ESP.');
    if(!/^[A-Za-z0-9_-]{43}$/.test(key))throw Error('Paste the temporary pairing key printed by the local tuning relay.');
    this.disconnectMtsEsp();const generation=this.mtsGeneration;
    this.mtsStatus={status:'waiting',name:'',message:'Connecting to the local tuning relay…'};
    const poll=async()=>{
      if(generation!==this.mtsGeneration)return;
      const abort=new AbortController();this.mtsAbort=abort;const timeout=setTimeout(()=>abort.abort(),2000);
      try {
        const options:RequestInit&{targetAddressSpace:'loopback'}={headers:{Authorization:`Bearer ${key}`},mode:'cors',cache:'no-store',credentials:'omit',redirect:'error',signal:abort.signal,targetAddressSpace:'loopback'};
        const response=await fetch('http://127.0.0.1:32179/v1/tuning',options);
        if(!response.ok)throw Error('The relay did not authorize this origin and pairing key.');
        const text=await response.text();if(text.length>262144)throw Error('The relay snapshot is too large.');
        const packet=JSON.parse(text) as {schema:number;master:boolean;name:string;libraryUpdate:boolean;values:number[]};
        if(packet.schema!==1||typeof packet.master!=='boolean'||typeof packet.libraryUpdate!=='boolean'||typeof packet.name!=='string'||packet.name.length>255||!Array.isArray(packet.values)||packet.values.length!==(packet.master?4352:0)||packet.values.some(v=>typeof v!=='number'||!Number.isFinite(v)))throw Error('Invalid tuning relay snapshot.');
        if(generation!==this.mtsGeneration)return;
        if(!packet.master)this.mtsStatus={status:'waiting',name:'',message:'Relay connected. Waiting for an MTS-ESP master; last applied tuning retained.'};
        else if(this.recordingWorker||this.sequenceState?.recording)this.mtsStatus={status:'paused',name:packet.name,message:'Live tuning paused during recording. It will resume afterward.'};
        else {
          // Frequencies are transported unchanged. C++ validates and converts
          // all 17 tables, then crossfades the prepared update between quanta.
          try{await this.editorRequest('mts',{values:new Float64Array(packet.values)});if(generation===this.mtsGeneration)this.mtsStatus={status:'following',name:packet.name,message:packet.libraryUpdate?'Following master. Update the installed MTS-ESP library when convenient.':'Following master. Global tuning and MIDI channels 1–16 are active.'};}
          catch{if(generation===this.mtsGeneration)this.mtsStatus={status:'paused',name:packet.name,message:'Tuning update held during an engine transition; retrying.'};}
        }
      }catch(cause){if(generation===this.mtsGeneration)this.mtsStatus={status:'error',name:'',message:cause instanceof Error?cause.message:'The local tuning relay could not be reached.'};}
      finally{clearTimeout(timeout);if(this.mtsAbort===abort)this.mtsAbort=undefined;}
      if(generation===this.mtsGeneration)this.mtsTimer=setTimeout(()=>void poll(),250);
    };
    await poll();
  }
  async library():Promise<LibraryEntry[]>{
    if(!this.factoryIndex){const response=await fetch('/presets/index.json');if(!response.ok)throw Error('The factory library could not be loaded.');this.factoryIndex=await response.json() as LibraryEntry[];}
    const annotations=await storage.setting<Record<string,{favorite?:boolean;rating?:number;lastUsed?:number}>>('annotations')??{};
    return [...this.factoryIndex,...(await storage.records()).map(record=>record.entry)].map(entry=>({...entry,...annotations[entry.id]}));
  }
  private async soundText(id:string):Promise<string>{const entry=(await this.library()).find(e=>e.id===id);if(!entry)throw Error('This sound is not in the library.');if(entry.factory){const response=await fetch(entry.url!);if(!response.ok)throw Error('The factory preset could not be loaded.');return response.text();}const saved=await storage.record(id);if(!saved)throw Error('This document is no longer in browser storage.');return saved.text;}
  async loadSound(id:string,withPattern:boolean):Promise<SoundMetadata>{const entry=(await this.library()).find(e=>e.id===id);const metadata=await this.importDocument(await this.soundText(id),withPattern);await this.annotateSound(id,{lastUsed:Date.now()});return {...metadata,favorite:entry?.favorite??metadata.favorite,rating:entry?.rating??metadata.rating};}
  async importDocument(text:string,withPattern:boolean):Promise<SoundMetadata>{
    const result=await this.documentJob({action:'read',text});const document=JSON.parse(result.text) as {format:string;metadata:SoundMetadata};await this.editorRequest('document',{values:result.snapshot,project:document.format==='naturaproj',withPattern});this.rangeDirty=true;return {...document.metadata,project:document.format==='naturaproj'};
  }
  private async encodedDocument(project:boolean,metadata:SoundMetadata):Promise<{text:string;snapshot:Float64Array}>{const portable={...metadata};delete portable.project;return this.documentJob({action:'write',snapshot:await this.snapshot(),project,metadata:portable});}
  async saveDocument(project:boolean,metadata:SoundMetadata):Promise<LibraryEntry>{
    if(metadata.id.startsWith('factory-'))throw Error('Factory presets are read-only. Use Save As.');const result=await this.encodedDocument(project,metadata);const canonical=JSON.parse(result.text) as {metadata:SoundMetadata;midiScope:number};const entry={...canonical.metadata,project,factory:false,lastUsed:Date.now()};await storage.putRecords([{id:entry.id,text:result.text,entry}]);if(!project)await this.editorRequest('identity',{scope:canonical.midiScope});return entry;
  }
  async exportDocument(project:boolean,metadata:SoundMetadata):Promise<Blob>{const result=await this.encodedDocument(project,metadata);return new Blob([result.text],{type:'application/json'});}
  async annotateSound(id:string,changes:{favorite?:boolean;rating?:number;lastUsed?:number}):Promise<void>{const annotations=await storage.setting<Record<string,object>>('annotations')??{};annotations[id]={...annotations[id],...changes};await storage.setSetting('annotations',annotations);}
  async backupLibrary():Promise<Blob>{const saved=await storage.records(),annotations=await storage.setting('annotations')??{};const files=saved.map(record=>({name:record.id+(record.entry.project?'.naturaproj':'.natura'),text:record.text}));files.push({name:'annotations.json',text:JSON.stringify(annotations)});const result=zip(files);await storage.setSetting('lastBackupReminder',Date.now());return result;}
  async restoreLibrary(bytes:Uint8Array):Promise<number>{
    const files=unzip(bytes),saved:storage.StoredDocument[]=[];let annotations:unknown;const ids=new Set<string>();for(const file of files){if(file.name==='annotations.json'){annotations=JSON.parse(file.text);continue;}const result=await this.documentJob({action:'read',text:file.text});const document=JSON.parse(result.text) as {format:string;metadata:SoundMetadata};const metadata=document.metadata;if(!/^[a-zA-Z0-9_-]+$/.test(metadata.id)||metadata.id.startsWith('factory-')||ids.has(metadata.id))throw Error('The backup has invalid or duplicate document IDs.');ids.add(metadata.id);saved.push({id:metadata.id,text:result.text,entry:{...metadata,project:document.format==='naturaproj',factory:false,lastUsed:0}});}await storage.putRecords(saved);if(annotations&&typeof annotations==='object'&&!Array.isArray(annotations))await storage.setSetting('annotations',annotations);return saved.length;
  }
  async libraryBackupDue():Promise<boolean>{const last=await storage.setting<number>('lastBackupReminder')??0;return Date.now()-last>=7*24*60*60*1000;}
  async dismissBackupReminder():Promise<void>{await storage.setSetting('lastBackupReminder',Date.now());}
  requestPersistentStorage():Promise<boolean>{return storage.persist();}
  async captureCompare(slot:0|1):Promise<void>{this.compareSlots[slot]=await this.snapshot();}
  async recallCompare(slot:0|1):Promise<void>{const values=this.compareSlots[slot];if(!values)throw Error('Capture this compare slot first.');await this.editorRequest('document',{values,project:false,withPattern:false});this.rangeDirty=true;}
  async enableEvolve(enabled:boolean):Promise<void>{if(enabled&&(!this.compareSlots[0]||!this.compareSlots[1]))throw Error('Capture both A and B before enabling Evolve.');await this.editorRequest('evolve',{enabled,parents:this.compareSlots});this.rangeDirty=true;}
  async applySound(child:PatternChild,metadata:SoundMetadata,keep:boolean):Promise<void>{if(keep){const encoded=await this.documentJob({action:'write',snapshot:child.snapshot,project:false,metadata});const canonical=JSON.parse(encoded.text) as {metadata:SoundMetadata};await storage.putRecords([{id:canonical.metadata.id,text:encoded.text,entry:{...canonical.metadata,factory:false,project:false,lastUsed:Date.now()}}]);}else{await this.editorRequest('document',{values:child.snapshot,project:false,withPattern:false});this.rangeDirty=true;}}
  async generateSounds(kind:0|1|2,parentB:string,amount:number,locks:number,perParameter:boolean,kept:PatternChild[],progress:(text:string)=>void):Promise<SelectionResult>{let left:Float64Array|undefined,right:Float64Array|undefined;if(kind===1){if(parentB==='compare'){left=this.compareSlots[0];right=this.compareSlots[1];if(!left||!right)throw Error('Capture both compare slots or choose a library parent.');}else right=(await this.documentJob({action:'read',text:await this.soundText(parentB)})).snapshot;}const result=await this.editorJob({type:'sounds',kind,left,right,amount,locks,perParameter,kept:kept.map(c=>c.snapshot)},progress);if(!result.children||!result.parent)throw Error('No sound passed the fitness check.');return {children:result.children,parent:result.parent,rejected:result.rejected??0};}
  benchmark(trials: number, progress: (completed: number, total: number) => void,quick=false): Promise<BenchmarkReport> {
    if (this.powered) return Promise.reject(new Error('Turn POWER off before measuring offline performance.'));
    if (!Number.isInteger(trials) || trials < 1 || trials > 7) return Promise.reject(new Error('Choose 1–7 benchmark trials.'));
    this.cancelBenchmark();
    return new Promise((resolve, reject) => {
      // An early-aborted module-worker request can poison a subsequent WebKit
      // load under COEP. Keep each lifecycle request distinct, on this origin.
      const workerUrl = new URL(benchmarkWorkerUrl, import.meta.url);
      workerUrl.searchParams.set('run', String(++this.benchmarkSerial));
      const worker = new Worker(workerUrl, { type: 'module', credentials: 'same-origin' });
      this.benchmarkWorker = worker; this.rejectBenchmark = reject;
      const finish = () => { worker.terminate(); this.benchmarkWorker = undefined; this.rejectBenchmark = undefined; };
      worker.onmessage = ({ data }) => {
        if (this.benchmarkWorker !== worker) return;
        if (data.type === 'progress') progress(data.completed, data.total);
        if (data.type === 'complete') { finish(); resolve(data.report); }
        if (data.type === 'error') { finish(); reject(new Error(data.message)); }
      };
      worker.onerror = event => { event.preventDefault(); if (this.benchmarkWorker !== worker) return; finish(); reject(new Error('The offline benchmark stopped. Reload and try again.')); };
      worker.postMessage({ trials,quick });
    });
  }
  cancelBenchmark(): void {
    this.benchmarkWorker?.terminate(); this.benchmarkWorker = undefined;
    this.rejectBenchmark?.(new Error('Benchmark cancelled.')); this.rejectBenchmark = undefined;
  }
  private async initialize(): Promise<void> {
    const context = new AudioContext({ latencyHint: 'interactive' });
    this.context = context;
    context.onstatechange=()=>this.monitorEngineCpu(this.cpuMonitorRequested);
    try {
      // Resume during the user gesture, before network/WASM awaits. A suspended
      // context may defer processor construction on some browser backends.
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio device did not start. Check your output device and try again.')), 10000);
        context.resume().then(() => { clearTimeout(timeout); resolve(); }, cause => { clearTimeout(timeout); reject(cause); });
      });
      const [response,clockResponse]=await Promise.all([fetch('/engine/natura-wasm.wasm'),fetch('/engine/natura-clock.wasm')]);
      if (!response.ok||!clockResponse.ok) throw new Error('The audio engine could not be downloaded. Reload and try again.');
      const [module,clockModule]=await Promise.all([WebAssembly.compile(await response.arrayBuffer()),WebAssembly.compile(await clockResponse.arrayBuffer())]);
      this.clockMapper=new WebAssembly.Instance(clockModule,{}).exports as NonNullable<WebEngineBridge['clockMapper']>;this.clockMapper._initialize?.();if(!this.clockMapper.natura_clock_init(context.sampleRate))throw new Error('The device clock could not be initialized.');
      await context.audioWorklet.addModule(workletUrl);
      const commands = this.shared ? createRing(COMMAND_WIDTH) : undefined;
      const telemetry = this.shared ? createRing(TELEMETRY_WIDTH) : undefined;
      const midi = this.shared ? createRing(MIDI_WIDTH) : undefined;
      if (commands && telemetry) {
        this.commandRing = new Ring(commands, COMMAND_WIDTH);
        this.telemetryRing = new Ring(telemetry, TELEMETRY_WIDTH);
        this.midiRing=new Ring(midi!,MIDI_WIDTH);
      }
      const node = new AudioWorkletNode(context, 'natura-engine', {
        numberOfInputs: 1, numberOfOutputs: 1, outputChannelCount: [2],
        processorOptions: { module, commands, telemetry,midi,liveLoad:this.shared?(this.liveLoad=new Int32Array(new SharedArrayBuffer(8))).buffer:undefined,mappingBytes:this.savedMappings() },
      });
      this.node = node;
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio engine did not start. Reload and try again.')), 10000);
        node.onprocessorerror = () => { clearTimeout(timeout); reject(new Error('The audio engine stopped. Turn POWER off and reload.')); this.onError('The audio engine stopped. Reload before playing.'); };
        node.port.onmessage = ({ data }) => {
          if (data.type === 'ready') {
            clearTimeout(timeout);
            if (data.parameterCount !== parameters.length) { reject(new Error('The engine and controls have different versions. Reload the page.')); return; }
            this.patches = data.patches; this.keys = data.keys; this.keyboardCodes = data.keyboardCodes;
            // The engine publishes both chromatic keys and computer key codes.
            // Attach only the playable letters, up to the octave controls.
            const shortcuts=this.keyboardCodes.slice(0,this.keyboardCodes.indexOf('KeyZ'));
            this.keyboardBanks=data.keyboardBanks.map((bank:AuditionKey[])=>bank.map((key,i)=>({...key,shortcut:shortcuts[i]?.replace('Key','')}))); resolve();
            this.acceptState(data.state);this.acceptSequence(data.sequenceData,0);this.sequenceFixtures=data.fixtures;this.effectFixtures=data.effectFixtures;this.noteNames=data.noteNames;
            this.storedMappingRevision=data.state.mappingRevision;
            if(!data.restored)this.onError('Saved MIDI mappings could not be restored. The stored copy has been preserved; import a valid backup or learn a new mapping.');
          }
          if(data.type==='editor-result'){const request=this.editorRequests.get(data.id);if(request){clearTimeout(request.timeout);this.editorRequests.delete(data.id);if(data.ok)request.resolve(data.values);else request.reject(new Error('The edit could not be applied. Check file size, MIDI compatibility, or recording overflow. Existing pattern data was preserved.'));}this.node?.port.postMessage({type:'sequence-state'});this.rangeDirty=true;}
          if(data.type==='record-data'){this.recordingWorker?.postMessage({type:'record-data',samples:data.samples,overflow:data.overflow});if(data.overflow)this.onError('Recording overflowed. Stop the take and try again with less background work.');}
          if (data.type === 'telemetry') { this.latest.set(data.values); this.fresh = true;if(data.midi)for(let i=0;i<data.midi.length;i+=MIDI_WIDTH)this.sendMidiOutput(data.midi.subarray(i,i+MIDI_WIDTH)); }
          if(data.type==='midi')for(let i=0;i<data.values.length;i+=MIDI_WIDTH)this.sendMidiOutput(data.values.subarray(i,i+MIDI_WIDTH));
          if(data.type==='sequence-state'){this.sequenceRequestPending=false;if(data.sequence>=this.lastSequenceCommand)this.acceptSequence(data.values,data.sequence);}
          if(data.type==='state'){
            this.stateRequestPending=false;this.acceptState(data.state);
            if(data.state.mappingRevision!==this.storedMappingRevision){this.storeMappings(new TextDecoder().decode(data.mappingBytes));this.storedMappingRevision=data.state.mappingRevision;}
          }
          if(data.type==='mapping-result'){
            const request=this.requests.get(data.id);if(!request)return;clearTimeout(request.timeout);this.requests.delete(data.id);
            if(data.ok===false)request.reject(new Error('Invalid or unsupported MIDI mapping file. Existing mappings were preserved.'));
            else {const text=new TextDecoder().decode(data.bytes);if(data.ok)this.storeMappings(text);request.resolve(text);this.rangeDirty=true;}
          }
        };
      });
      for (const p of parameters) this.setParameter(p.id, this.values.get(p.id)!);
      node.connect(context.destination);
    } catch (error) {
      await context.close();
      this.context = undefined;this.clockMapper=undefined; this.node = undefined;
      this.commandRing = this.telemetryRing = undefined;
      throw error;
    }
  }
  async setPower(enabled: boolean): Promise<AudioStatus> {
    if(enabled)this.cancelBenchmark();
    if(!enabled&&this.recordingWorker)throw Error('Stop and save the audio recording before turning POWER off.');
    if (enabled && !this.context) {
      // Creation happens synchronously inside initialize(), preserving the gesture.
      this.initialization ??= this.initialize().catch(error => { this.initialization = undefined; throw error; });
      await this.initialization;
    }
    if (enabled) {
      const suspended=this.context!.state==='suspended';await this.context!.resume();if(suspended||!this.powered)await this.primeDeviceClock();
      this.send(Op.Power, 0, 1);
    } else if (this.context && this.powered) {
      this.disconnectMtsEsp();
      this.disconnectInput(); this.disconnectMidi(); this.send(Op.Power, 0, 0);
      // Lifecycle wait only; the gain ramp itself runs sample by sample in C++.
      await new Promise(resolve => setTimeout(resolve, 40));
      await this.context.suspend();
    }
    this.powered = enabled;
    this.monitorEngineCpu(this.cpuMonitorRequested);
    return {
      powered: enabled, sampleRate: this.context?.sampleRate ?? 0,
      latencyMs: this.context ? (this.context.baseLatency + (this.context.outputLatency || 0)) * 1000 : 0,
      transport: this.shared ? 'SharedArrayBuffer' : 'MessagePort',
    };
  }
  private send(op: number, index: number, value: number, two = 0, stamp = 0, perf = 0, context = 0,extra=0): number {
    if (!this.node) return 0;
    this.command.fill(0);
    this.command[0] = op; this.command[1] = index; this.command[2] = value; this.command[3] = two;
    this.command[4] = stamp; this.command[5] = perf; this.command[6] = context; this.command[7] = ++this.sequence;this.command[8]=extra;
    if (this.commandRing) {
      if (!this.commandRing.write(this.command)) { this.commandRing.requestPanic(); throw new Error('Control queue was full. Notes were stopped; wait a moment and try again.'); }
    } else this.node.port.postMessage({ type: 'command', values: this.command });
    return this.sequence;
  }
  setParameter(id: ParameterId, value: number): void {
    const index = parameters.findIndex(p => p.id === id);
    if (index < 0 || !Number.isFinite(value)) throw new Error('Invalid parameter');
    // The engine validates and clamps. The UI never computes musical data.
    if((id==='clock.send'&&value<.5)||(id==='clock.source'&&value>.5))this.stopMidiNow();
    const discrete=this.powered&&!this.gestures.has(id);if(discrete)this.beginEdit();
    this.values.set(id, value); this.pending[index] = this.send(Op.Parameter, index, value) || Infinity;
    if(discrete)this.endEdit();this.rangeDirty=true;
  }
  private savedMappings():Uint8Array|undefined {try {const text=localStorage.getItem('natura.midi.v1');return text?new TextEncoder().encode(text):undefined;}catch{this.onError('Browser storage is unavailable. Export MIDI mappings to keep a backup.');return undefined;}}
  private storeMappings(text:string):void {try{localStorage.setItem('natura.midi.v1',text);}catch{this.onError('MIDI mappings are active but could not be saved in this browser. Export a backup.');}}
  private acceptState(state:ModulationState):void {
    const decoder=new TextDecoder();for(const macro of state.macros)macro.label=decoder.decode(Uint8Array.from(macro.label,c=>c.charCodeAt(0)));
    for(const [slot,pending] of this.pendingRoutes){if(pending.sequence>state.sequence)state.routes[slot]=pending.route;else this.pendingRoutes.delete(slot);}
    for(const [key,pending] of this.pendingTargets){if(pending.sequence>state.sequence)state.macros[Math.floor(key/modulation.macroTargets)].targets[key%modulation.macroTargets]=pending.target;else this.pendingTargets.delete(key);}
    if(this.pendingRoutes.size||this.pendingTargets.size)this.rangeDirty=true;
    this.modulationState=state;
  }
  getModulationState():ModulationState|undefined{return this.modulationState;}
  private acceptSequence(data:Float64Array,sequence:number):void {
    let at=0;const take=(count:number)=>{const values=Array.from(data.slice(at,at+count));at+=count;return values;};
    const [revision,pattern,queued,entryEnabled,entryStep,chordCount]=take(6),chord=take(sequencer.chordNotes).slice(0,chordCount),filled=take(sequencer.patterns).map(Boolean),settings=take(Object.keys(sequencer.patternFields).length),lockParameters=take(sequencer.locks);
    const steps=Array.from({length:sequencer.steps},()=>({values:take(Object.keys(sequencer.fields).length),notes:take(sequencer.polyphony),count:take(1)[0],lanes:take(sequencer.modLanes),locks:take(sequencer.locks),locked:take(sequencer.locks).map(Boolean)}));
    const [recording,quantize,recordErrors,songMode,songLoop,songCount,songPosition,songRunning,undoCount,redoCount]=take(10);
    const song=Array.from({length:sequencer.advanced.songEntries},()=>{const [pattern,repeats,transpose]=take(3);return {pattern,repeats,transpose};}).slice(0,songCount);
    if(at!==data.length){this.onError('The pattern and engine have different versions. Reload the page.');return;}
    this.sequenceState={revision,sequence,pattern,queued,entryEnabled:!!entryEnabled,entryStep,chord,filled,settings,lockParameters,steps,recording:!!recording,quantize,recordErrors,songMode:!!songMode,songLoop:!!songLoop,songPosition,songRunning:!!songRunning,song,undoCount,redoCount};
  }
  getEffectFixtures():readonly {name:string;description:string}[]{return this.effectFixtures;}
  moveEffect(from:number,to:number):void {if(!this.powered)throw new Error('Turn POWER on before moving effects.');this.send(Op.Effects,0,from,to);this.rangeDirty=true;}
  loadEffectFixture(index:number):void {if(!this.powered)throw new Error('Turn POWER on before loading effects.');this.send(Op.Effects,1,index);this.rangeDirty=true;}
  getSequenceState():SequenceState|undefined{return this.sequenceState;}
  getSequenceFixtures():readonly {name:string;description:string}[]{return this.sequenceFixtures;}
  private seq(op:number,a=0,b=0,c=0,d=0,e=0,f=0):void {
    if(!this.powered)throw new Error('Turn POWER on before editing or playing patterns.');
    if(![op,a,b,c,d,e,f].every(Number.isFinite))throw new Error('Invalid pattern edit.');
    this.lastSequenceCommand=this.send(Op.Sequencer,op,a,b,c,d,e,f);
  }
  transport(command:'play'|'stop'|'restart'|'continue'|'tap'):void{this.seq(0,{play:0,stop:1,restart:2,continue:3,tap:4}[command]);}
  loadSequence(index:number):void{this.stopMidiNow();this.seq(12,index);}
  selectPattern(index:number,boundary:number):void{this.seq(1,index,boundary);}
  setPatternSetting(pattern:number,field:number,value:number):void{this.seq(2,pattern,field,0,value);}
  editStep(pattern:number,step:number,field:number,value:number):void{this.seq(3,pattern,step,field,value);}
  setStepNote(pattern:number,step:number,slot:number,note:number):void{this.seq(4,pattern,step,slot,note);}
  setStepNoteCount(pattern:number,step:number,count:number):void{this.seq(5,pattern,step,count);}
  captureChord():void{this.seq(6);}
  fill(enabled:boolean):void{this.seq(13,Number(enabled));}
  getNoteNames():readonly string[]{return this.noteNames;}
  setStepEntry(step:number,enabled:boolean):void{this.seq(7,step,Number(enabled));}
  setStepLock(pattern:number,step:number,slot:number,parameter:number,value:number,enabled:boolean):void{this.seq(8,pattern,step,slot,parameter,value,Number(enabled));}
  setStepLane(pattern:number,step:number,lane:number,value:number):void{this.seq(9,pattern,step,lane,value);}
  copyPattern(source:number,destination:number):void{this.seq(10,source,destination);}
  clearPattern(pattern:number):void{this.seq(11,pattern);}
  gridNote(pattern:number,step:number,note:number,on:boolean):void{this.seq(26,pattern,step,note,Number(on));}
  lockSteps(pattern:number,steps:number[]):void{this.seq(28);for(const step of steps)this.seq(27,pattern,step,1);}
  setRecording(enabled:boolean,quantize:number):void{this.seq(14,Number(enabled),0,0,quantize);}
  beginEdit():void{this.seq(24);}endEdit():void{this.seq(25);}undo():void{this.seq(22);this.rangeDirty=true;}redo():void{this.seq(23);this.rangeDirty=true;}
  copySteps(pattern:number,start:number,count:number):void{this.seq(15,pattern,start,count);}
  pasteSteps(pattern:number,start:number):void{this.seq(16,pattern,start);}
  transformSteps(pattern:number,tool:number,start:number,count:number,amount:number):void{this.seq(17,pattern,tool,start,count,amount,crypto.getRandomValues(new Uint32Array(1))[0]);}
  loadSongStudy():void{this.seq(29);}
  setSongEntry(at:number,pattern:number,repeats:number,transpose:number):void{this.seq(18,at,pattern,repeats,transpose);}
  removeSongEntry(at:number):void{this.seq(19,at);}setSongLoop(enabled:boolean):void{this.seq(20,Number(enabled));}setSongMode(enabled:boolean):void{this.seq(21,Number(enabled));}
  private editorRequest(action:string,extra:Record<string,unknown>={}):Promise<Float64Array|undefined>{
    if(!this.powered||!this.node)return Promise.reject(new Error('Turn POWER on first.'));
    const id=++this.requestId;
    return new Promise((resolve,reject)=>{
      const timeout=setTimeout(()=>{this.editorRequests.delete(id);reject(new Error('The audio host did not acknowledge the request.'));},10000);
      this.editorRequests.set(id,{resolve:values=>{
        if(action==='document'||action==='evolve')this.lastSoundStamp=id;
        resolve(values);
      },reject,timeout});
      this.node!.port.postMessage({type:'editor-request',id,action,...extra});
    });
  }
  private async snapshot():Promise<Float64Array>{const data=await this.editorRequest('snapshot');if(!data)throw Error('The engine snapshot was empty.');return data;}
  async importMidi(bytes:Uint8Array,pattern:number):Promise<void>{await this.editorRequest('midi',{bytes,pattern});}
  async applyPattern(child:PatternChild,pattern:number):Promise<void>{await this.editorRequest('pattern',{values:child.snapshot,pattern});}
  cancelEditorJob():void{++this.editorSerial;this.editorWorker?.terminate();this.editorWorker=undefined;this.rejectEditor?.(new Error('Operation cancelled.'));this.rejectEditor=undefined;}
  private async editorJob(request:Record<string,unknown>,progress:(text:string)=>void=()=>{}):Promise<{blob?:Blob;children?:PatternChild[];parent?:PatternChild['stats'];rejected?:number}>{
    this.cancelEditorJob();const serial=this.editorSerial,snapshot=await this.snapshot();if(serial!==this.editorSerial)throw Error('Operation cancelled.');
    return new Promise((resolve,reject)=>{const url=new URL(editorWorkerUrl,import.meta.url);url.searchParams.set('run',String(++this.requestId));const worker=new Worker(url,{type:'module',credentials:'same-origin'});this.editorWorker=worker;this.rejectEditor=reject;
      const finish=()=>{worker.terminate();if(this.editorWorker===worker){this.editorWorker=undefined;this.rejectEditor=undefined;}};
      worker.onmessage=({data})=>{if(data.type==='progress')progress(`Rendering ${Math.round(Math.min(100,data.frames/data.contentFrames*100))}% and effect tails`);if(data.type==='selection-progress')progress(`Checked ${data.completed}/${data.total} children · ${data.rejected} rejected`);if(data.type==='complete'){finish();resolve(data);}if(data.type==='error'){finish();reject(new Error(data.message));}};
      worker.onerror=event=>{event.preventDefault();finish();reject(new Error('The offline engine stopped. Reload and try again.'));};worker.postMessage({...request,snapshot,rate:this.context!.sampleRate,seed:crypto.getRandomValues(new Uint32Array(1))[0]});
    });
  }
  async exportFile(kind:'wav'|'midi',song:boolean,bars:number,progress?:(text:string)=>void):Promise<Blob>{const result=await this.editorJob({type:kind,song,bars,pattern:this.sequenceState?.pattern??0},progress);if(!result.blob)throw Error('No file was produced.');return result.blob;}
  async generatePatterns(kind:0|1|2,parentA:number,parentB:number,amount:number,locks:number,kept:PatternChild[],progress:(text:string)=>void):Promise<SelectionResult>{const result=await this.editorJob({type:'select',kind,parentA,parentB,amount,locks,kept:kept.map(c=>c.snapshot)},progress);if(!result.children||!result.parent)throw Error('No children were produced.');return {children:result.children,parent:result.parent,rejected:result.rejected??0};}
  async startAudioRecording(progress:(frames:number,rate:number)=>void):Promise<void>{
    if(!this.powered||!this.context)throw Error('Turn POWER on before recording audio.');if(this.recordingWorker)throw Error('An audio recording is already running.');
    const url=new URL(editorWorkerUrl,import.meta.url);url.searchParams.set('record',String(++this.requestId));const worker=new Worker(url,{type:'module',credentials:'same-origin'});this.recordingWorker=worker;
    let readyResolve!:()=>void,readyReject!:(cause:Error)=>void;const ready=new Promise<void>((resolve,reject)=>{readyResolve=resolve;readyReject=reject;this.rejectRecordingReady=reject;});
    this.recordingResult=new Promise<Blob>((resolve,reject)=>{this.rejectRecording=reject;
      const finish=()=>{if(this.recordingPoll)clearInterval(this.recordingPoll);worker.terminate();this.recordingWorker=undefined;this.finishRecording=undefined;this.rejectRecording=undefined;this.rejectRecordingReady=undefined;};
      this.finishRecording=()=>worker.postMessage({type:'record-stop'});
      worker.onmessage=({data})=>{if(data.type==='record-ready')readyResolve();if(data.type==='record-progress')progress(data.frames,data.rate);if(data.type==='complete'){finish();resolve(data.blob);}if(data.type==='error'){const error=new Error(data.message);finish();readyReject(error);this.onError(error.message);reject(error);}};
      worker.onerror=event=>{event.preventDefault();const error=new Error('The audio recording worker stopped.');finish();readyReject(error);reject(error);};
    });
    // A rejection is surfaced by stopAudioRecording and onError; attach a
    // handler immediately so a failed long-running take is never unhandled.
    void this.recordingResult.catch(()=>{});
    const ring=this.shared?createPcmRing(this.context.sampleRate,true):undefined;
    worker.postMessage({type:'record-start',rate:this.context.sampleRate,buffer:ring?.buffer});await ready;
    await this.editorRequest('record-start',{buffer:ring?.buffer});
    if(!ring)this.recordingPoll=setInterval(()=>this.node?.port.postMessage({type:'record-read'}),20);
  }
  async stopAudioRecording():Promise<Blob>{if(!this.recordingResult)throw Error('No audio recording is running.');if(this.recordingPoll){clearInterval(this.recordingPoll);this.recordingPoll=undefined;}let failure:unknown;try{await this.editorRequest('record-stop');}catch(cause){failure=cause;}this.finishRecording?.();const blob=await this.recordingResult;this.recordingResult=undefined;if(failure)throw failure;return blob;}
  getMidiOutputs():readonly {id:string;name:string}[]{return Array.from(this.midiAccess?.outputs?.values()??[]).map(p=>({id:p.id,name:p.name||'MIDI output'}));}
  selectMidiOutput(id:string):void {
    const output=id?this.midiAccess?.outputs?.get(id):undefined;
    // A stale picker choice must not stop the working port. Reselecting the
    // same connected object must not clear its queue, send Stop or reset time.
    if(id&&(!output||output.state!=='connected'))throw new Error('That MIDI output is no longer available.');
    if(output&&this.midiOutput===output)return;
    this.stopMidiPolling();
    this.stopMidiNow();this.lastMidiStartTime=0;this.clearMidiQueue();if(this.midiOutput)void this.midiOutput.close();this.midiOutput=undefined;this.midiEpochAnnounced=false;
    if(!output)return;
    this.midiOutput=output;void output.open().then(()=>{if(this.midiOutput===output)this.startMidiPolling();}).catch(()=>{if(this.midiOutput===output){this.stopMidiPolling();this.midiOutput=undefined;this.onError('The MIDI output could not be opened.');}});
  }
  private stopMidiPolling():void {if(this.midiPoll!==undefined){clearInterval(this.midiPoll);this.midiPoll=undefined;}}
  private startMidiPolling():void {
    this.stopMidiPolling();this.midiObservationAt=0;
    // Deliver already timestamped C++ events independently of UI painting.
    // This timer never generates pulses, tempo, notes or musical timestamps.
    this.midiPoll=setInterval(()=>{
      // Keep host observations near 30 Hz, independently of painting.
      // Avoid taking the host audio graph lock on every delivery poll.
      const now=performance.now();if(now-this.midiObservationAt>=32){this.observeDeviceClock();this.midiObservationAt=now;}
      if(this.midiRing)this.drainMidiOutput();
      else this.node?.port.postMessage({type:'midi-read'});
    },8);
  }
  private drainMidiOutput():void {if(this.midiRing)while(this.midiRing.read(this.midiEvent))this.sendMidiOutput(this.midiEvent);}
  private clearMidiQueue():void {const output=this.midiOutput as (MIDIOutput&{clear?:()=>void})|undefined;try{output?.clear?.();}catch{/* A disconnected port has no usable queue. */}}
  private sendMidiOutput(event:ArrayLike<number>):void {
    if(!this.midiOutput||!this.context)return;
    try {
      const status=event[1];if(status===0){this.clearMidiQueue();return;}
      if(!this.midiEpochAnnounced){
        // POWER may precede opening this port by seconds. Select a fresh host
        // epoch before its first timestamp, while its output queue is empty.
        // Once announced, only the C++ mapper's bounded correction may move it.
        const stamp=this.context.getOutputTimestamp();this.clockUsesOutputTimestamp=this.validDeviceAnchor(stamp);
        this.clockMapper!.natura_clock_reset();
        if(this.clockUsesOutputTimestamp)this.clockMapper!.natura_clock_observe(stamp.performanceTime!,stamp.contextTime!);
        else this.clockMapper!.natura_clock_observe(performance.now(),this.context.currentTime);
        this.midiEpochAnnounced=true;
      }
      // Device-I/O conversion only: the C++ engine supplied the absolute frame.
      const time=this.clockMapper!.natura_clock_timestamp(event[0]);
      this.midiBytes[0]=status;this.midiBytes[1]=event[2];this.midiBytes[2]=event[3];
      if(status===0xfa||status===0xfb)this.lastMidiStartTime=time;
      this.midiOutput.send(status>=0xf8?this.midiBytes.subarray(0,1):this.midiBytes,time);
    }catch{this.stopMidiPolling();this.midiOutput=undefined;this.onError('MIDI clock output stopped. Reconnect and select the output again.');}
  }
  private validDeviceAnchor(stamp:AudioTimestamp):boolean {const context=this.context!;return !!this.clockMapper!.natura_clock_anchor_valid(stamp.performanceTime??0,stamp.contextTime??0,performance.now(),context.currentTime,context.baseLatency||0,context.outputLatency||0);}
  private async primeDeviceClock():Promise<void>{
    const context=this.context!,started=performance.now(),deadline=started+5000,domainDeadline=started+1000;
    let previous=context.currentTime,previousFrames=this.latest[0],advances=0,engineAdvances=0;this.clockMapper!.natura_clock_reset();
    // Device startup only: require real worklet progress, then choose one
    // coherent device/context epoch before any MIDI timestamps are announced.
    do {
      this.node!.port.postMessage({type:'read'});
      const current=context.currentTime;if(current>previous)advances++;else if(current<previous)advances=0;previous=current;
      if(this.latest[0]>previousFrames)engineAdvances++;previousFrames=this.latest[0];
      if(advances>=2&&engineAdvances>=2){
        const stamp=context.getOutputTimestamp();
        if(this.validDeviceAnchor(stamp)){this.clockUsesOutputTimestamp=true;this.clockMapper!.natura_clock_observe(stamp.performanceTime!,stamp.contextTime!);return;}
        if(performance.now()>=domainDeadline){this.clockUsesOutputTimestamp=false;this.clockMapper!.natura_clock_observe(performance.now(),context.currentTime);return;}
      }
      await new Promise(resolve=>setTimeout(resolve,10));
    }while(context.state==='running'&&performance.now()<deadline);
    throw new Error('The audio device clock did not start. Check your output device and try again.');
  }
  private mod(op:number,a=0,b=0,c=0,d=0,e=0):number {if(!this.powered)throw new Error('Turn POWER on before configuring modulation.');this.rangeDirty=true;return this.send(Op.Modulation,op,a,b,c,d,e);}
  setRoute(slot:number,source:number,destination:number,via:number,curve:number):void {
    const sequence=this.mod(0,slot,source,destination,via,curve),route={source,destination,via,curve};
    if(slot>=0&&slot<modulation.slots&&this.modulationState){this.pendingRoutes.set(slot,{sequence,route});this.modulationState={...this.modulationState,routes:this.modulationState.routes.map((r,i)=>i===slot?route:r)};}
  }
  assignModulation(source:number,destination:number):void {this.mod(1,source,destination);}
  setMacroTarget(macro:number,slot:number,destination:number,low:number,high:number):void {
    const sequence=this.mod(2,macro,slot,destination,low,high),target={destination,low,high};
    if(macro>=0&&macro<modulation.macroCount&&slot>=0&&slot<modulation.macroTargets&&this.modulationState){this.pendingTargets.set(macro*modulation.macroTargets+slot,{sequence,target});this.modulationState={...this.modulationState,macros:this.modulationState.macros.map((m,i)=>i===macro?{...m,targets:m.targets.map((t,j)=>j===slot?target:t)}:m)};}
  }
  assignMacro(macro:number,destination:number):void {this.mod(3,macro,destination);}
  setMacroLabel(macro:number,label:string):void {if(!this.powered)throw new Error('Turn POWER on before editing macro labels.');this.node!.port.postMessage({type:'label',macro,bytes:new TextEncoder().encode(label),barrier:this.sequence});}
  learnMidi(parameter:number,perPatch:boolean,omni:boolean,low:number,high:number):void {this.mod(4,parameter,Number(perPatch),Number(omni),low,high);}
  cancelLearn():void{this.mod(5);}
  removeMapping(slot:number):void{this.mod(6,slot);}
  setMappingRange(slot:number,low:number,high:number):void{this.mod(7,slot,0,0,low,high);}
  private mappingRequest(type:'mapping-export'|'mapping-import',bytes?:Uint8Array):Promise<string> {
    if(!this.powered)return Promise.reject(new Error('Turn POWER on before importing or exporting MIDI mappings.'));
    const id=++this.requestId;
    return new Promise((resolve,reject)=>{const timeout=setTimeout(()=>{this.requests.delete(id);reject(new Error('The mapping request timed out. Try again with POWER on.'));},5000);this.requests.set(id,{resolve,reject,timeout});this.node!.port.postMessage({type,id,bytes});});
  }
  exportMappings():Promise<string>{return this.mappingRequest('mapping-export');}
  async importMappings(text:string):Promise<void>{const bytes=new TextEncoder().encode(text);if(bytes.length>modulation.stateBytes)throw new Error('The MIDI mapping file is too large.');await this.mappingRequest('mapping-import',bytes);}
  beginGesture(id: ParameterId): void {if(this.gestures.has(id))return;if(this.powered)this.beginEdit();this.gestures.add(id);}
  endGesture(id: ParameterId): void {if(!this.gestures.delete(id))return;if(this.powered)this.endEdit();}
  getPatches(): readonly BasicPatch[] { return this.patches; }
  getAuditionKeys(): readonly AuditionKey[] { return this.keys; }
  getKeyboardBank(octave:number):readonly AuditionKey[]{return this.keyboardBanks[octave]??[];}
  hold(enabled:boolean):void{this.keyboard('NaturaHold',enabled);}
  pitchBend(value:number):void{if(this.powered){const raw=Math.max(0,Math.min(16383,Math.round(value)));this.send(Op.Midi,0xe0,raw&127,raw>>>7);}}
  loadPatch(index: number): readonly number[] {
    const patch = this.patches.find(p => p.index === index);
    if (!patch || !this.powered) throw new Error('Turn POWER on before loading a basic patch.');
    const sequence = this.send(Op.Patch, index, 0);
    this.lastSoundStamp=0;
    // Patch values and retained transport settings come from C++ telemetry.
    for(let i=0;i<parameters.length;i++)this.pending[i]=sequence;
    return parameters.map(p => this.values.get(p.id)!);
  }
  noteOn(note: number, velocity = 100): void { if (this.powered) this.send(Op.NoteOn, note, velocity); }
  noteOff(note: number): void { this.send(Op.NoteOff, note, 0); }
  playDemo(): void { if (this.powered) this.send(Op.Demo, 0, 0); }
  private stopMidiNow():void {
    if(!this.midiOutput||!(this.values.get('clock.send')!>.5&&this.values.get('clock.source')!<.5||this.lastMidiStartTime>performance.now()))return;
    this.clearMidiQueue();
    try{this.midiBytes[0]=0xfc;const stop=this.midiBytes.subarray(0,1);this.midiOutput.send(stop);if(this.lastMidiStartTime>performance.now())this.midiOutput.send(stop,this.lastMidiStartTime);}catch{/* Disconnect handling reports the unavailable device. */}
    if(this.midiRing)while(this.midiRing.read(this.midiEvent)){/* Discard data superseded by the lifecycle stop. */}
  }
  panic(): void {this.stopMidiNow();this.send(Op.Panic, 0, 0); }
  keyboard(code: string, down: boolean): boolean {
    const index = this.keyboardCodes.indexOf(code);
    if (!this.powered || index < 0) return false;
    this.send(Op.Keyboard, index, Number(down)); return true;
  }
  async connectMidi(): Promise<readonly {id: string; name: string}[]> {
    if (!this.powered) throw new Error('Turn POWER on before connecting MIDI.');
    if (!navigator.requestMIDIAccess) throw new Error('Web MIDI is unavailable in this browser. Use Chrome, Edge or Firefox.');
    this.midiAccess = await navigator.requestMIDIAccess({ sysex: false });
    if (!this.powered) { this.midiAccess = undefined; throw new Error('POWER was turned off before MIDI connected.'); }
    this.midiAccess.onstatechange = () => {
      if(this.midiOutput?.state==='disconnected'){this.stopMidiPolling();this.clearMidiQueue();this.midiOutput=undefined;this.onError('The MIDI output disconnected. Select an output to send clock.');}
      if (this.midiInput?.state === 'disconnected') { this.panic(); this.onError('The MIDI input disconnected. Reconnect it to continue.'); }
    };
    const inputs = Array.from(this.midiAccess.inputs.values()).map(input => ({ id: input.id, name: input.name || 'MIDI input' }));
    if(!inputs.length&&!this.midiAccess.outputs?.size)throw new Error('No MIDI ports found. Connect a device and try again.');
    if(inputs.length)this.selectMidi(inputs[0].id);return inputs;
  }
  selectMidi(id: string): void {
    const input = this.midiAccess?.inputs.get(id);
    if (!input) throw new Error('That MIDI input is no longer available.');
    if(this.midiInput?.id===id&&this.midiInput.state==='connected'){
      void this.midiInput.open().catch(()=>{this.panic();this.onError('The MIDI input could not be opened. Reconnect it and try again.');});return;
    }
    if (this.midiInput) { this.midiInput.onmidimessage = null; void this.midiInput.close(); this.panic(); }
    this.midiInput = input;
    input.onmidimessage = event => {
      if (!this.powered || !event.data?.length) return;
      const timestamp = this.context!.getOutputTimestamp(),useDevice=this.clockUsesOutputTimestamp&&this.validDeviceAnchor(timestamp);
      try { this.send(Op.Midi, event.data[0], event.data[1] || 0, event.data[2] || 0, event.timeStamp, useDevice?timestamp.performanceTime!:performance.now(), useDevice?timestamp.contextTime!:this.context!.currentTime); }
      catch (cause) { this.onError(cause instanceof Error ? cause.message : 'MIDI input failed.'); }
    };
    void input.open().catch(() => { this.panic(); this.onError('The MIDI input could not be opened. Reconnect it and try again.'); });
  }
  disconnectMidi(): void {
    this.stopMidiPolling();
    this.stopMidiNow();
    if (this.midiInput) { this.midiInput.onmidimessage = null; void this.midiInput.close(); }
    if(this.midiOutput){this.clearMidiQueue();void this.midiOutput.close();this.midiOutput=undefined;}
    if (this.midiAccess) this.midiAccess.onstatechange = null;
    this.midiInput = undefined; this.midiAccess = undefined;this.lastMidiStartTime=0; this.panic();
  }
  monitorEngineCpu(enabled:boolean):void {
    this.cpuMonitorRequested=enabled;
    const running=enabled&&this.powered&&this.context?.state==='running';
    if(!running||!this.liveLoad){
      if(this.liveLoad){Atomics.store(this.liveLoad,0,0);Atomics.notify(this.liveLoad,0);}
      this.liveLoadWorker?.terminate();this.liveLoadWorker=undefined;
      this.liveCpu={status:running?'unavailable':'off',percent:null,samples:0,seconds:0};return;
    }
    if(this.liveLoadWorker)return;
    this.liveCpu={status:'warming',percent:null,samples:0,seconds:0};
    Atomics.store(this.liveLoad,0,1);
    const worker=new Worker(liveLoadWorkerUrl,{type:'module'});this.liveLoadWorker=worker;
    worker.onmessage=({data})=>{if(this.liveLoadWorker!==worker)return;this.liveCpuAt=performance.now();this.liveCpu=data.samples/data.seconds<200?{status:'unavailable',percent:null,samples:data.samples,seconds:data.seconds}:{status:'sampling',...data};};
    worker.onerror=event=>{event.preventDefault();if(this.liveLoadWorker!==worker)return;this.monitorEngineCpu(false);this.cpuMonitorRequested=enabled;this.liveCpu.status='unavailable';};
    worker.postMessage({buffer:this.liveLoad.buffer});
  }
  audioDiagnostics():AudioDiagnostics {
    const context=this.context as (AudioContext & {setSinkId?:(id:string)=>Promise<void>;sinkId?:string})|undefined;
    return {state:context?.state??'closed',quality:this.values.get('quality.mode')??0,sampleRate:context?.sampleRate??0,
      baseLatencyMs:context&&Number.isFinite(context.baseLatency)?context.baseLatency*1000:null,
      outputLatencyMs:context&&Number.isFinite(context.outputLatency)?context.outputLatency*1000:null,
      canSelectOutput:!!context&&typeof context.setSinkId==='function',outputId:context?.sinkId??'',inputConnected:!!this.stream,
      frames:this.observedFrames,quantumGaps:this.observedGaps,eventErrors:this.observedErrors,
      liveCpu:this.context?.state!=='running'?{status:'off',percent:null,samples:0,seconds:0}:this.liveCpu.status==='sampling'&&performance.now()-this.liveCpuAt>2500?{status:'warming',percent:null,samples:0,seconds:0}:{...this.liveCpu}};
  }
  async audioDevices():Promise<readonly {id:string;name:string;kind:'audioinput'|'audiooutput'}[]> {
    if(!navigator.mediaDevices?.enumerateDevices)throw Error('Device listing is unavailable. Use your operating system audio settings.');
    const devices=await navigator.mediaDevices.enumerateDevices();
    return devices.filter((d):d is MediaDeviceInfo & {kind:'audioinput'|'audiooutput'}=>d.kind==='audioinput'||d.kind==='audiooutput').map(d=>({id:d.deviceId,name:d.label||(d.kind==='audioinput'?'Audio input':'Audio output'),kind:d.kind}));
  }
  async selectAudioOutput(id:string):Promise<void> {
    const context=this.context as (AudioContext & {setSinkId?:(id:string)=>Promise<void>})|undefined;
    if(!context?.setSinkId)throw Error('Output selection is unavailable here. Use your operating system audio settings.');
    if(this.powered)throw Error('Turn POWER off before changing output.');
    await context.setSinkId(id);
    // A different sink has a different clock epoch. Calibrate on the next POWER gesture.
    this.midiEpochAnnounced=false;
  }
  async connectInput(deviceId?:string): Promise<string> {
    if (!this.powered || !this.node || !this.context) throw new Error('Turn POWER on before connecting audio input.');
    if (!navigator.mediaDevices?.getUserMedia) throw new Error('Audio input is unavailable in this browser.');
    this.disconnectInput();
    const stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false,...(deviceId?{deviceId:{exact:deviceId}}:{}) }, video: false });
    if (!this.powered || !this.context || !this.node) { stream.getTracks().forEach(track => track.stop()); throw new Error('POWER was turned off before the input connected.'); }
    this.stream = stream;
    try { this.source = this.context.createMediaStreamSource(stream); this.source.connect(this.node); }
    catch (cause) { this.disconnectInput(); throw cause; }
    for (const track of stream.getAudioTracks()) track.onended = () => { this.disconnectInput(); this.onError('The audio input disconnected.'); };
    return stream.getAudioTracks()[0]?.label || 'Audio input connected';
  }
  disconnectInput(): void {
    this.source?.disconnect(); this.source = undefined;
    this.stream?.getTracks().forEach(track => { track.onended = null; track.stop(); }); this.stream = undefined;
  }
  private acceptTelemetry(into: Float64Array): void {
    this.observedFrames=into[0];this.observedGaps=into[44];this.observedErrors=into[38]+into[STATE_OFFSET+3];
    if(!this.sequenceRequestPending&&performance.now()-this.sequenceRequestTime>100&&(this.sequenceState?.revision!==into[TIMING_OFFSET+5]||this.sequenceState.sequence<this.lastSequenceCommand)){
      this.sequenceRequestPending=true;this.sequenceRequestTime=performance.now();this.node?.port.postMessage({type:'sequence-state'});
    }
    for (let i = 0; i < parameters.length; i++) {
      if (this.pending[i] > into[47]) into[80 + i] = this.values.get(parameters[i].id)!;
      else {if(this.values.get(parameters[i].id)!==into[80+i])this.rangeDirty=true;this.values.set(parameters[i].id, into[80 + i]);}
    }
    if(into[STATE_OFFSET+3]>this.controlErrors){this.controlErrors=into[STATE_OFFSET+3];this.rangeDirty=true;this.onError('An engine edit or MIDI-output event could not be applied. Check the selected field, range and available slots.');}
    if(!this.stateRequestPending&&performance.now()-this.lastStateRequest>50&&(this.rangeDirty||this.modulationState?.revision!==into[STATE_OFFSET]||this.modulationState?.mappingRevision!==into[STATE_OFFSET+1])){
      this.lastStateRequest=performance.now();this.rangeDirty=false;this.stateRequestPending=true;this.node?.port.postMessage({type:'state'});
    }
  }
  private observeDeviceClock():void {
    if(this.powered&&this.clockMapper&&this.context?.state==='running'){
      if(this.clockUsesOutputTimestamp){const stamp=this.context.getOutputTimestamp();if(this.validDeviceAnchor(stamp))this.clockMapper.natura_clock_observe(stamp.performanceTime!,stamp.contextTime!);}
      else this.clockMapper.natura_clock_observe(performance.now(),this.context.currentTime);
    }
  }
  readTelemetry(into: Float64Array): boolean {
    // MIDI has its own delivery/correlation service. Painting may also drain
    // ready events, but never controls observation of the host device clock.
    this.drainMidiOutput();
    if (this.telemetryRing) {
      let received = false;
      while (this.telemetryRing.read(into)) received = true;
      if (received) this.acceptTelemetry(into);
      return received;
    }
    if (this.node && this.powered && performance.now() - this.lastRequest > 50) {
      this.lastRequest = performance.now(); this.node.port.postMessage({ type: 'read' });
    }
    if (!this.fresh) return false;
    into.set(this.latest); this.acceptTelemetry(into); this.fresh = false; return true;
  }
  async dispose(): Promise<void> {
    this.disconnectMtsEsp();
    this.monitorEngineCpu(false);this.liveLoad=undefined;
    this.cancelBenchmark();this.cancelEditorJob();if(this.recordingPoll)clearInterval(this.recordingPoll);this.recordingWorker?.terminate();this.rejectRecording?.(new Error('The audio engine closed.'));this.rejectRecordingReady?.(new Error('The audio engine closed.'));this.recordingWorker=undefined;this.recordingResult=undefined;for(const request of this.editorRequests.values()){clearTimeout(request.timeout);request.reject(new Error('The audio engine closed.'));}this.editorRequests.clear(); this.disconnectInput(); this.disconnectMidi();
    this.node?.disconnect(); await this.context?.close();
    this.context = undefined;this.clockMapper=undefined; this.node = undefined; this.initialization = undefined; this.powered = false;this.lastSoundStamp=0;
    for(const request of this.requests.values()){clearTimeout(request.timeout);request.reject(new Error('The audio engine closed.'));}this.requests.clear();
  }
}
