import { instantiate, type WasmEngine } from './abi';
import { Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH, STATE_OFFSET, SOUND_OFFSET, MIDI_WIDTH } from '../web/src/audio/ring';
import { modulation } from '../web/src/generated/modulation';
import type { BasicPatch, AuditionKey, ModulationState } from '../web/src/bridge/EngineBridge';
import { QuantumWatchdog } from './quantum-watchdog';
import { PcmRing,createPcmRing } from '../web/src/audio/pcm-ring';
declare const sampleRate: number;
declare const currentFrame: number;
declare abstract class AudioWorkletProcessor {
  readonly port: MessagePort;
  constructor(options?: AudioWorkletNodeOptions);
  abstract process(inputs: Float32Array[][], outputs: Float32Array[][]): boolean;
}
declare function registerProcessor(name: string, ctor: typeof AudioWorkletProcessor): void;

class NaturaProcessor extends AudioWorkletProcessor {
  private readonly engine: WasmEngine;
  private readonly left: Float32Array;
  private readonly right: Float32Array;
  private readonly command = new Float64Array(COMMAND_WIDTH);
  private readonly snapshot = new Float64Array(TELEMETRY_WIDTH);
  private readonly engineTelemetry:Float64Array;
  private readonly commands?: Ring;
  private readonly telemetry?: Ring;
  private readonly midi?:Ring;
  private readonly midiView:Float64Array;
  private readonly midiCommand=new Float64Array(MIDI_WIDTH);
  private readonly fallbackMidi=new Float64Array(256*MIDI_WIDTH);
  private fallbackMidiCount=0;
  private readonly inputLeft: Float32Array;
  private readonly inputRight: Float32Array;
  private readonly watchdog=new QuantumWatchdog();
  private ack = 0;
  private controlErrors = 0;
  private readonly labelBytes=Array.from({length:modulation.macroCount},()=>new Uint8Array(modulation.labelBytes));
  private readonly labelLengths=new Int16Array(modulation.macroCount).fill(-1);
  private readonly labelBarriers=new Float64Array(modulation.macroCount);
  private readonly stateBuffer:Uint8Array;
  private frames = 0;
  private quanta = 0;
  private readonly patches: BasicPatch[] = [];
  private readonly keys: AuditionKey[] = [];
  private recording?:PcmRing;
  private recordShared=false;
  private readonly liveLoad?:Int32Array;
  constructor(options: AudioWorkletNodeOptions) {
    super();
    const setup = options.processorOptions;
    if(setup.liveLoad)this.liveLoad=new Int32Array(setup.liveLoad);
    this.engine = instantiate(setup.module, sampleRate);
    if(this.engine.natura_telemetry_count()!==TELEMETRY_WIDTH)throw new Error('Telemetry layout mismatch');
    this.snapshot[SOUND_OFFSET+1]=-1;
    this.engineTelemetry=new Float64Array(this.engine.memory.buffer,this.engine.natura_telemetry(),TELEMETRY_WIDTH);
    this.midiView=new Float64Array(this.engine.memory.buffer,this.engine.natura_midi_output(),256*MIDI_WIDTH);
    this.stateBuffer=new Uint8Array(this.engine.memory.buffer,this.engine.natura_state_buffer(),this.engine.natura_state_capacity());
    this.left = new Float32Array(this.engine.memory.buffer, this.engine.natura_left(), 128);
    this.right = new Float32Array(this.engine.memory.buffer, this.engine.natura_right(), 128);
    this.inputLeft = new Float32Array(this.engine.memory.buffer, this.engine.natura_input_left(), 128);
    this.inputRight = new Float32Array(this.engine.memory.buffer, this.engine.natura_input_right(), 128);
    if (setup.commands) {
      this.commands = new Ring(setup.commands, COMMAND_WIDTH);
      this.telemetry = new Ring(setup.telemetry, TELEMETRY_WIDTH);
      this.midi=new Ring(setup.midi,MIDI_WIDTH);
    }
    this.port.onmessage = ({ data }) => {
      if(data.type==='editor-request'){
        // Flush controls that preceded this request before taking/applying a
        // snapshot. This handler is outside the realtime process callback.
        if(this.commands)for(let i=0;i<255&&this.commands.read(this.command);i++)this.apply(this.command);
        let ok=true,values:Float64Array|undefined;
        if(data.action==='snapshot'){const count=this.engine.natura_snapshot_export();values=new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),count).slice();ok=count>0;}
        if(data.action==='document'){ok=data.values.length<=this.engine.natura_snapshot_capacity();if(ok){new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),data.values.length).set(data.values);ok=!!this.engine.natura_document_apply(data.values.length,Number(data.project),Number(data.withPattern),data.id);}}
        if(data.action==='tuning-info')values=new Float64Array(this.engine.memory.buffer,this.engine.natura_tuning_info(),10).slice();
        if(data.action==='mts'){ok=data.values.length===4352;if(ok){new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),data.values.length).set(data.values);ok=!!this.engine.natura_mts_apply(data.values.length);}}
        if(data.action==='tuning'){ok=data.values.length<=this.engine.natura_snapshot_capacity();if(ok){new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),data.values.length).set(data.values);ok=!!this.engine.natura_tuning_apply(data.values.length,Number(data.reset));}}
        if(data.action==='identity')ok=!!this.engine.natura_sound_identity(data.scope);
        if(data.action==='evolve'){if(data.enabled)for(let i=0;i<2;i++){const parent=data.parents[i];if(parent.length>this.engine.natura_snapshot_capacity()){ok=false;break;}new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),parent.length).set(parent);if(!this.engine.natura_evolve_parent(parent.length,i)){ok=false;break;}}if(ok)ok=!!this.engine.natura_evolve_enable(Number(data.enabled),data.id);}
        if(data.action==='pattern'){ok=data.values.length<=this.engine.natura_snapshot_capacity();if(ok){new Float64Array(this.engine.memory.buffer,this.engine.natura_snapshot_buffer(),data.values.length).set(data.values);ok=!!this.engine.natura_pattern_apply(data.values.length,data.pattern);}}
        if(data.action==='midi'){ok=data.bytes.length<=this.engine.natura_midi_file_capacity();if(ok){new Uint8Array(this.engine.memory.buffer,this.engine.natura_midi_file_buffer(),data.bytes.length).set(data.bytes);ok=!!this.engine.natura_pattern_midi_import(data.bytes.length,data.pattern);}}
        if(data.action==='record-start'){this.recordShared=!!data.buffer;this.recording=data.buffer?new PcmRing(data.buffer):createPcmRing(sampleRate,false);this.recording.store(2,1);}
        if(data.action==='record-stop'){this.recording?.store(2,0);if(!this.recordShared)this.flushRecording();ok=!this.recording?.load(3);this.recording=undefined;}
        this.port.postMessage({type:'editor-result',id:data.id,ok,values,sequence:this.ack});
      }
      if(data.type==='record-read')this.flushRecording();
      if (data.type === 'command') this.apply(data.values);
      // Fallback telemetry is requested at UI rate, outside process().
      if (data.type === 'read') {this.port.postMessage({ type: 'telemetry', values: this.snapshot,midi:this.fallbackMidi.slice(0,this.fallbackMidiCount*MIDI_WIDTH) });this.fallbackMidiCount=0;}
      if(data.type==='midi-read'&&this.fallbackMidiCount){this.port.postMessage({type:'midi',values:this.fallbackMidi.slice(0,this.fallbackMidiCount*MIDI_WIDTH)});this.fallbackMidiCount=0;}
      if(data.type==='watchdog-read')this.port.postMessage({type:'watchdog',values:this.watchdog.report()});
      if(data.type==='sequence-state')this.port.postMessage({type:'sequence-state',values:this.sequenceData(),sequence:this.ack});
      if (data.type === 'state') this.port.postMessage({type:'state',state:this.state(),mappingBytes:this.mappingBytes()});
      if (data.type === 'label') {
        if(!Number.isInteger(data.macro)||data.macro<0||data.macro>=modulation.macroCount||data.bytes.length>modulation.labelBytes)this.controlErrors++;
        else {this.labelBytes[data.macro].set(data.bytes);this.labelLengths[data.macro]=data.bytes.length;this.labelBarriers[data.macro]=data.barrier;}
      }
      if(data.type==='mapping-export')this.port.postMessage({type:'mapping-result',id:data.id,bytes:this.mappingBytes()});
      if(data.type==='mapping-import'){
        const ok=this.restoreMappings(data.bytes);this.port.postMessage({type:'mapping-result',id:data.id,ok,bytes:ok?this.mappingBytes():undefined});
      }
    };
    const bytes = new Uint8Array(this.engine.memory.buffer);
    const string = (pointer: number) => {
      let text = '';
      for (let i = pointer; i < pointer + 512 && bytes[i]; i++) text += String.fromCharCode(bytes[i]);
      return text;
    };
    for (let index = 0; index < this.engine.natura_patch_count(); index++) {
      const values = new Float64Array(this.engine.natura_parameter_count());
      for (let p = 0; p < values.length; p++) values[p] = this.engine.natura_patch_value(index, p);
      this.patches.push({ index, name: string(this.engine.natura_patch_name(index)), description: string(this.engine.natura_patch_description(index)), values });
    }
    for (let i = 0; i < this.engine.natura_audition_count(); i++)
      this.keys.push({ note: this.engine.natura_audition_note(i), label: string(this.engine.natura_audition_name(i)) });
    const keyboardBanks=Array.from({length:9},(_,octave)=>Array.from({length:this.engine.natura_panel_key_count(octave)},(_,key)=>{const note=this.engine.natura_panel_key_note(octave,key);return {note,label:string(this.engine.natura_seq_note_name(note))};}));
    const keyboardCodes: string[] = [];
    for (let i = 0; i < this.engine.natura_keyboard_count(); i++) keyboardCodes.push(string(this.engine.natura_keyboard_code(i)));
    const restored=!setup.mappingBytes||this.restoreMappings(setup.mappingBytes);
    const fixtures=Array.from({length:this.engine.natura_seq_fixture_count()},(_,i)=>({name:string(this.engine.natura_seq_fixture(i,0)),description:string(this.engine.natura_seq_fixture(i,1))}));
    this.port.postMessage({ type: 'ready',keyboardBanks, keyboardCodes, patches: this.patches, keys: this.keys, effectFixtures:Array.from({length:this.engine.natura_fx_fixture_count()},(_,i)=>({name:string(this.engine.natura_fx_fixture(i,0)),description:string(this.engine.natura_fx_fixture(i,1))})), parameterCount: this.engine.natura_parameter_count(),restored,state:this.state(),sequenceData:this.sequenceData(),fixtures,noteNames:Array.from({length:128},(_,n)=>string(this.engine.natura_seq_note_name(n))) });
  }
  private flushRecording():void {const ring=this.recording;if(!ring)return;while((ring.load(0)>>>0)!==(ring.load(1)>>>0))this.port.postMessage({type:'record-data',samples:ring.drain(),overflow:!!ring.load(3)});if(ring.load(3))this.port.postMessage({type:'record-data',samples:new Float32Array(0),overflow:true});}
  private sequenceData():Float64Array {return new Float64Array(this.engine.memory.buffer,this.engine.natura_seq_state(),this.engine.natura_seq_state_count()).slice();}
  private restoreMappings(bytes:Uint8Array):boolean {
    const buffer=new Uint8Array(this.engine.memory.buffer,this.engine.natura_state_buffer(),this.engine.natura_state_capacity());
    if(bytes.length>buffer.length)return false;buffer.set(bytes);return this.engine.natura_mappings_import(bytes.length)!==0;
  }
  private mappingBytes():Uint8Array {const count=this.engine.natura_mappings_export();return new Uint8Array(this.engine.memory.buffer,this.engine.natura_state_buffer(),count).slice();}
  private state():ModulationState {
    const e=this.engine,get=(kind:number,a=0,b=0)=>e.natura_mod_value(kind,a,b);
    const memory=new Uint8Array(e.memory.buffer);
    const macros=Array.from({length:modulation.macroCount},(_,m)=>{
      const at=e.natura_macro_label(m);let end=at;while(end-at<modulation.labelBytes&&memory[end])end++;
      // Decode UTF-8 on the main thread; TextDecoder is not required in a worklet.
      const label=Array.from(memory.slice(at,end)).map(b=>String.fromCharCode(b)).join('');
      return {label,targets:Array.from({length:modulation.macroTargets},(_,t)=>({destination:get(4,m,t),low:get(5,m,t),high:get(6,m,t)}))};
    });
    return {fxOrder:Array.from({length:7},(_,p)=>e.natura_fx_order(p)),revision:get(12),sequence:this.ack,mappingRevision:get(13),armed:get(14)!==0,macros,
      routes:Array.from({length:modulation.slots},(_,r)=>({source:get(0,r),destination:get(1,r),via:get(2,r),curve:get(3,r)})),
      ranges:Array.from({length:e.natura_parameter_count()},(_,p)=>({low:get(9,p),high:get(10,p)})),
      mappings:Array.from({length:modulation.learnMappings},(_,slot)=>({slot,parameter:get(15,slot),cc:get(16,slot),channel:get(17,slot),scope:get(18,slot),low:get(19,slot),high:get(20,slot)})).filter(m=>m.parameter<e.natura_parameter_count())};
  }
  private apply(command: ArrayLike<number>): void {
    if (command[0] === Op.Power) {
      this.watchdog.power(command[2]!==0);this.engine.natura_set_power(command[2]);
    }
    if(command[0]===Op.Parameter&&!this.engine.natura_set_parameter(command[1],command[2]))this.controlErrors++;
    if (command[0] === Op.NoteOn) this.engine.natura_screen(command[1], command[2]);
    if (command[0] === Op.NoteOff) this.engine.natura_screen(command[1], 0);
    if (command[0] === Op.Panic) this.engine.natura_panic();
    if (command[0] === Op.Demo) this.engine.natura_play_demo();
    if (command[0] === Op.Patch) this.engine.natura_load_patch(command[1]);
    if (command[0] === Op.Midi) this.engine.natura_midi(command[1], command[2], command[3], command[4], command[5], command[6]);
    if (command[0] === Op.Keyboard) this.engine.natura_keyboard(command[1], command[2]);
    if(command[0]===Op.Modulation&&!this.engine.natura_mod_command(command[1],command[2],command[3],command[4],command[5],command[6],command[8]))this.controlErrors++;
    if(command[0]===Op.Sequencer&&!this.engine.natura_seq_command(command[1],command[2],command[3],command[4],command[5],command[6],command[8]))this.controlErrors++;
    if(command[0]===Op.Effects&&!this.engine.natura_fx_command(command[1],command[2],command[3]))this.controlErrors++;
    this.ack = command[7];
  }
  process(inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
    // Fixed 128-frame browser quantum, fixed WASM memory, no object creation,
    // subarray views, promises, logging, timers or postMessage in this callback.
    const hostFrame=currentFrame;
    this.engine.natura_host_frame(hostFrame);
    this.watchdog.observe(hostFrame,this.frames,this.quanta);
    if (inputs[0]?.[0]) {
      this.inputLeft.set(inputs[0][0]); this.inputRight.set(inputs[0][1] || inputs[0][0]);
    } else { this.inputLeft.fill(0); this.inputRight.fill(0); }
    if (this.commands) {
      const panic = this.commands.takePanic();
      // Bounded work even if the producer keeps adding commands.
      for (let i = 0; i < 255 && this.commands.read(this.command); i++) this.apply(this.command);
      if (panic) this.engine.natura_panic();
    }
    for(let m=0;m<modulation.macroCount;m++)if(this.labelLengths[m]>=0&&this.ack>=this.labelBarriers[m]){
      for(let b=0;b<this.labelLengths[m];b++)this.stateBuffer[b]=this.labelBytes[m][b];
      if(!this.engine.natura_macro_label_set(m,this.labelLengths[m]))this.controlErrors++;
      this.labelLengths[m]=-1;
    }
    const monitor=this.liveLoad&&Atomics.load(this.liveLoad,0)===1;
    if(monitor)Atomics.store(this.liveLoad!,1,1);
    this.engine.natura_render(128);
    if(monitor)Atomics.store(this.liveLoad!,1,0);
    this.recording?.push(this.left,this.right);
    const midiCount=this.engine.natura_midi_output_update();
    for(let i=0;i<midiCount;i++){
      for(let j=0;j<MIDI_WIDTH;j++)this.midiCommand[j]=this.midiView[i*MIDI_WIDTH+j];
      if(this.midi){if(!this.midi.write(this.midiCommand))this.controlErrors++;}
      else if(this.fallbackMidiCount<256){for(let j=0;j<MIDI_WIDTH;j++)this.fallbackMidi[this.fallbackMidiCount*MIDI_WIDTH+j]=this.midiCommand[j];this.fallbackMidiCount++;}else this.controlErrors++;
    }
    outputs[0][0].set(this.left);
    outputs[0][1].set(this.right);
    this.frames += 128; this.quanta++;
    const publish=(this.quanta&7)===0;
    if(publish){
      // Typed memory copies avoid boxing hundreds of f64 return values across
      // the WASM/JS boundary on the audio thread.
      this.engine.natura_update_telemetry();this.snapshot.set(this.engineTelemetry);
      this.snapshot[47]=this.ack;
    }
    this.snapshot[0]=this.frames;this.snapshot[3]=this.quanta;
    this.snapshot[44]=this.watchdog.gaps;this.snapshot[45]=hostFrame+128-this.frames;
    this.snapshot[46]=hostFrame;
    this.watchdog.end(hostFrame,currentFrame,this.frames,this.quanta);
    this.snapshot[STATE_OFFSET+3]=this.controlErrors;
    if(publish)this.telemetry?.write(this.snapshot);
    return true;
  }
}
registerProcessor('natura-engine', NaturaProcessor);
