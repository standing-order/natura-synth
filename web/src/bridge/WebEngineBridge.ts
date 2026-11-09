import workletUrl from '../../../engine-wasm/processor.ts?worker&url';
import benchmarkWorkerUrl from '../audio/benchmark.worker.ts?worker&url';
import { parameters, type ParameterId } from '../generated/parameters';
import { createRing, Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH,STATE_OFFSET,TIMING_OFFSET,MIDI_WIDTH } from '../audio/ring';
import { modulation } from '../generated/modulation';
import { sequencer } from '../generated/sequencer';
import type { EngineBridge, AudioStatus, BasicPatch, AuditionKey, BenchmarkReport,ModulationState,SequenceState } from './EngineBridge';
export class WebEngineBridge implements EngineBridge {
  private context?: AudioContext;
  private clockMapper?:WebAssembly.Exports&{_initialize?:()=>void;natura_clock_init:(rate:number)=>number;natura_clock_reset:()=>void;natura_clock_observe:(milliseconds:number,seconds:number)=>void;natura_clock_timestamp:(frame:number)=>number;natura_clock_anchor_valid:(ms:number,seconds:number,now:number,current:number,base:number,output:number)=>number};
  private clockUsesOutputTimestamp=false;
  private node?: AudioWorkletNode;
  private commandRing?: Ring;
  private telemetryRing?: Ring;
  private readonly command = new Float64Array(COMMAND_WIDTH);
  private readonly latest = new Float64Array(TELEMETRY_WIDTH);
  private fresh = false;
  private lastRequest = 0;
  private powered = false;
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
  private requests=new Map<number,{resolve:(text:string)=>void;reject:(cause:Error)=>void;timeout:ReturnType<typeof setTimeout>}>();
  constructor(private readonly onError: (message: string) => void = () => {}) {}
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
        processorOptions: { module, commands, telemetry,midi,mappingBytes:this.savedMappings() },
      });
      this.node = node;
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio engine did not start. Reload and try again.')), 10000);
        node.onprocessorerror = () => { clearTimeout(timeout); reject(new Error('The audio engine stopped. Turn POWER off and reload.')); this.onError('The audio engine stopped. Reload before playing.'); };
        node.port.onmessage = ({ data }) => {
          if (data.type === 'ready') {
            clearTimeout(timeout);
            if (data.parameterCount !== parameters.length) { reject(new Error('The engine and controls have different versions. Reload the page.')); return; }
            this.patches = data.patches; this.keys = data.keys; this.keyboardBanks=data.keyboardBanks;this.keyboardCodes = data.keyboardCodes; resolve();
            this.acceptState(data.state);this.acceptSequence(data.sequenceData,0);this.sequenceFixtures=data.fixtures;this.effectFixtures=data.effectFixtures;this.noteNames=data.noteNames;
            this.storedMappingRevision=data.state.mappingRevision;
            if(!data.restored)this.onError('Saved MIDI mappings could not be restored. The stored copy has been preserved; import a valid backup or learn a new mapping.');
          }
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
    if (enabled && !this.context) {
      // Creation happens synchronously inside initialize(), preserving the gesture.
      this.initialization ??= this.initialize().catch(error => { this.initialization = undefined; throw error; });
      await this.initialization;
    }
    if (enabled) {
      const suspended=this.context!.state==='suspended';await this.context!.resume();if(suspended||!this.powered)await this.primeDeviceClock();
      this.send(Op.Power, 0, 1);
    } else if (this.context && this.powered) {
      this.disconnectInput(); this.disconnectMidi(); this.send(Op.Power, 0, 0);
      // Lifecycle wait only; the gain ramp itself runs sample by sample in C++.
      await new Promise(resolve => setTimeout(resolve, 40));
      await this.context.suspend();
    }
    this.powered = enabled;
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
    this.values.set(id, value); this.pending[index] = this.send(Op.Parameter, index, value) || Infinity;
    this.rangeDirty=true;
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
    if(at!==data.length){this.onError('The pattern and engine have different versions. Reload the page.');return;}
    this.sequenceState={revision,sequence,pattern,queued,entryEnabled:!!entryEnabled,entryStep,chord,filled,settings,lockParameters,steps};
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
  getMidiOutputs():readonly {id:string;name:string}[]{return Array.from(this.midiAccess?.outputs?.values()??[]).map(p=>({id:p.id,name:p.name||'MIDI output'}));}
  selectMidiOutput(id:string):void {
    this.stopMidiPolling();
    this.stopMidiNow();this.lastMidiStartTime=0;this.clearMidiQueue();if(this.midiOutput)void this.midiOutput.close();this.midiOutput=undefined;
    if(!id)return;const output=this.midiAccess?.outputs?.get(id);if(!output)throw new Error('That MIDI output is no longer available.');
    this.midiOutput=output;void output.open().then(()=>{if(this.midiOutput===output)this.startMidiPolling();}).catch(()=>{if(this.midiOutput===output){this.stopMidiPolling();this.midiOutput=undefined;this.onError('The MIDI output could not be opened.');}});
  }
  private stopMidiPolling():void {if(this.midiPoll!==undefined){clearInterval(this.midiPoll);this.midiPoll=undefined;}}
  private startMidiPolling():void {
    this.stopMidiPolling();
    // Deliver already timestamped C++ events independently of UI painting.
    // This timer never generates pulses, tempo, notes or musical timestamps.
    this.midiPoll=setInterval(()=>{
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
  beginGesture(id: ParameterId): void { this.gestures.add(id); }
  endGesture(id: ParameterId): void { this.gestures.delete(id); }
  getPatches(): readonly BasicPatch[] { return this.patches; }
  getAuditionKeys(): readonly AuditionKey[] { return this.keys; }
  getKeyboardBank(octave:number):readonly AuditionKey[]{return this.keyboardBanks[octave]??[];}
  hold(enabled:boolean):void{if(this.powered)this.send(Op.Midi,0xb0,64,enabled?127:0);}
  pitchBend(value:number):void{if(this.powered){const raw=Math.max(0,Math.min(16383,Math.round(value)));this.send(Op.Midi,0xe0,raw&127,raw>>>7);}}
  loadPatch(index: number): readonly number[] {
    const patch = this.patches.find(p => p.index === index);
    if (!patch || !this.powered) throw new Error('Turn POWER on before loading a basic patch.');
    const sequence = this.send(Op.Patch, index, 0);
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
  async connectInput(): Promise<string> {
    if (!this.powered || !this.node || !this.context) throw new Error('Turn POWER on before connecting audio input.');
    if (!navigator.mediaDevices?.getUserMedia) throw new Error('Audio input is unavailable in this browser.');
    this.disconnectInput();
    const stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false }, video: false });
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
    // Device correlation is needed for an active output, not UI meters.
    // Avoid unnecessary host graph-lock queries while only audio is playing.
    if(this.midiOutput)this.observeDeviceClock();this.drainMidiOutput();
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
    this.cancelBenchmark(); this.disconnectInput(); this.disconnectMidi();
    this.node?.disconnect(); await this.context?.close();
    this.context = undefined;this.clockMapper=undefined; this.node = undefined; this.initialization = undefined; this.powered = false;
    for(const request of this.requests.values()){clearTimeout(request.timeout);request.reject(new Error('The audio engine closed.'));}this.requests.clear();
  }
}
