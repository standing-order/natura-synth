import workletUrl from '../../../engine-wasm/processor.ts?worker&url';
import benchmarkWorkerUrl from '../audio/benchmark.worker.ts?worker&url';
import { parameters, type ParameterId } from '../generated/parameters';
import { createRing, Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH,STATE_OFFSET } from '../audio/ring';
import { modulation } from '../generated/modulation';
import type { EngineBridge, AudioStatus, BasicPatch, AuditionKey, BenchmarkReport,ModulationState } from './EngineBridge';
export class WebEngineBridge implements EngineBridge {
  private context?: AudioContext;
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
  private keyboardCodes: string[] = [];
  private midiAccess?: MIDIAccess;
  private midiInput?: MIDIInput;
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
      const response = await fetch('/engine/natura-wasm.wasm');
      if (!response.ok) throw new Error('The audio engine could not be downloaded. Reload and try again.');
      const module = await WebAssembly.compile(await response.arrayBuffer());
      await context.audioWorklet.addModule(workletUrl);
      const commands = this.shared ? createRing(COMMAND_WIDTH) : undefined;
      const telemetry = this.shared ? createRing(TELEMETRY_WIDTH) : undefined;
      if (commands && telemetry) {
        this.commandRing = new Ring(commands, COMMAND_WIDTH);
        this.telemetryRing = new Ring(telemetry, TELEMETRY_WIDTH);
      }
      const node = new AudioWorkletNode(context, 'natura-engine', {
        numberOfInputs: 1, numberOfOutputs: 1, outputChannelCount: [2],
        processorOptions: { module, commands, telemetry,mappingBytes:this.savedMappings() },
      });
      this.node = node;
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio engine did not start. Reload and try again.')), 10000);
        node.onprocessorerror = () => { clearTimeout(timeout); reject(new Error('The audio engine stopped. Turn POWER off and reload.')); this.onError('The audio engine stopped. Reload before playing.'); };
        node.port.onmessage = ({ data }) => {
          if (data.type === 'ready') {
            clearTimeout(timeout);
            if (data.parameterCount !== parameters.length) { reject(new Error('The engine and controls have different versions. Reload the page.')); return; }
            this.patches = data.patches; this.keys = data.keys; this.keyboardCodes = data.keyboardCodes; resolve();
            this.acceptState(data.state);
            this.storedMappingRevision=data.state.mappingRevision;
            if(!data.restored)this.onError('Saved MIDI mappings could not be restored. The stored copy has been preserved; import a valid backup or learn a new mapping.');
          }
          if (data.type === 'telemetry') { this.latest.set(data.values); this.fresh = true; }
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
      this.context = undefined; this.node = undefined;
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
      await this.context!.resume();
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
  private send(op: number, index: number, value: number, two = 0, stamp = 0, perf = 0, context = 0): number {
    if (!this.node) return 0;
    this.command.fill(0);
    this.command[0] = op; this.command[1] = index; this.command[2] = value; this.command[3] = two;
    this.command[4] = stamp; this.command[5] = perf; this.command[6] = context; this.command[7] = ++this.sequence;
    if (this.commandRing) {
      if (!this.commandRing.write(this.command)) { this.commandRing.requestPanic(); throw new Error('Control queue was full. Notes were stopped; wait a moment and try again.'); }
    } else this.node.port.postMessage({ type: 'command', values: this.command });
    return this.sequence;
  }
  setParameter(id: ParameterId, value: number): void {
    const index = parameters.findIndex(p => p.id === id);
    if (index < 0 || !Number.isFinite(value)) throw new Error('Invalid parameter');
    // The engine validates and clamps. The UI never computes musical data.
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
  loadPatch(index: number): readonly number[] {
    const patch = this.patches.find(p => p.index === index);
    if (!patch || !this.powered) throw new Error('Turn POWER on before loading a basic patch.');
    const quality = this.values.get('quality.mode')!;
    const sequence = this.send(Op.Patch, index, 0);
    for (let i = 0; i < parameters.length; i++) { this.values.set(parameters[i].id, parameters[i].id === 'quality.mode' ? quality : patch.values[i]); this.pending[i] = sequence; }
    return parameters.map(p => this.values.get(p.id)!);
  }
  noteOn(note: number, velocity = 100): void { if (this.powered) this.send(Op.NoteOn, note, velocity); }
  noteOff(note: number): void { this.send(Op.NoteOff, note, 0); }
  playDemo(): void { if (this.powered) this.send(Op.Demo, 0, 0); }
  panic(): void { this.send(Op.Panic, 0, 0); }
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
      if (this.midiInput?.state === 'disconnected') { this.panic(); this.onError('The MIDI input disconnected. Reconnect it to continue.'); }
    };
    const inputs = Array.from(this.midiAccess.inputs.values()).map(input => ({ id: input.id, name: input.name || 'MIDI input' }));
    if (!inputs.length) throw new Error('No MIDI input found. Connect a controller and try again.');
    this.selectMidi(inputs[0].id); return inputs;
  }
  selectMidi(id: string): void {
    if (this.midiInput) { this.midiInput.onmidimessage = null; void this.midiInput.close(); this.panic(); }
    const input = this.midiAccess?.inputs.get(id);
    if (!input) throw new Error('That MIDI input is no longer available.');
    this.midiInput = input;
    input.onmidimessage = event => {
      if (!this.powered || !event.data?.length) return;
      const timestamp = this.context!.getOutputTimestamp();
      try { this.send(Op.Midi, event.data[0], event.data[1] || 0, event.data[2] || 0, event.timeStamp, timestamp.performanceTime || performance.now(), timestamp.contextTime || this.context!.currentTime); }
      catch (cause) { this.onError(cause instanceof Error ? cause.message : 'MIDI input failed.'); }
    };
    void input.open().catch(() => { this.panic(); this.onError('The MIDI input could not be opened. Reconnect it and try again.'); });
  }
  disconnectMidi(): void {
    if (this.midiInput) { this.midiInput.onmidimessage = null; void this.midiInput.close(); }
    if (this.midiAccess) this.midiAccess.onstatechange = null;
    this.midiInput = undefined; this.midiAccess = undefined; this.panic();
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
    for (let i = 0; i < parameters.length; i++) {
      if (this.pending[i] > into[47]) into[80 + i] = this.values.get(parameters[i].id)!;
      else {if(this.values.get(parameters[i].id)!==into[80+i])this.rangeDirty=true;this.values.set(parameters[i].id, into[80 + i]);}
    }
    if(into[STATE_OFFSET+3]>this.controlErrors){this.controlErrors=into[STATE_OFFSET+3];this.rangeDirty=true;this.onError('That routing, macro label or MIDI mapping could not be applied. Check the destination, range, label length and available slots.');}
    if(!this.stateRequestPending&&performance.now()-this.lastStateRequest>50&&(this.rangeDirty||this.modulationState?.revision!==into[STATE_OFFSET]||this.modulationState?.mappingRevision!==into[STATE_OFFSET+1])){
      this.lastStateRequest=performance.now();this.rangeDirty=false;this.stateRequestPending=true;this.node?.port.postMessage({type:'state'});
    }
  }
  readTelemetry(into: Float64Array): boolean {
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
    this.context = undefined; this.node = undefined; this.initialization = undefined; this.powered = false;
    for(const request of this.requests.values()){clearTimeout(request.timeout);request.reject(new Error('The audio engine closed.'));}this.requests.clear();
  }
}
