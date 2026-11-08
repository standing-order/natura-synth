import { instantiate, type WasmEngine } from './abi';
import { Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH } from '../web/src/audio/ring';
import type { BasicPatch, AuditionKey } from '../web/src/bridge/EngineBridge';
declare const sampleRate: number;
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
  private readonly commands?: Ring;
  private readonly telemetry?: Ring;
  private frames = 0;
  private quanta = 0;
  private readonly patches: BasicPatch[] = [];
  private readonly keys: AuditionKey[] = [];
  constructor(options: AudioWorkletNodeOptions) {
    super();
    const setup = options.processorOptions;
    this.engine = instantiate(setup.module, sampleRate);
    this.left = new Float32Array(this.engine.memory.buffer, this.engine.natura_left(), 128);
    this.right = new Float32Array(this.engine.memory.buffer, this.engine.natura_right(), 128);
    if (setup.commands) {
      this.commands = new Ring(setup.commands, COMMAND_WIDTH);
      this.telemetry = new Ring(setup.telemetry, TELEMETRY_WIDTH);
    }
    this.port.onmessage = ({ data }) => {
      if (data.type === 'command') this.apply(data.values);
      // Fallback telemetry is requested at UI rate, outside process().
      if (data.type === 'read') this.port.postMessage({ type: 'telemetry', values: this.snapshot });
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
    this.port.postMessage({ type: 'ready', patches: this.patches, keys: this.keys, parameterCount: this.engine.natura_parameter_count() });
  }
  private apply(command: ArrayLike<number>): void {
    if (command[0] === Op.Power) this.engine.natura_set_power(command[2]);
    if (command[0] === Op.Parameter) this.engine.natura_set_parameter(command[1], command[2]);
    if (command[0] === Op.NoteOn) this.engine.natura_note_on(command[1], command[2], command[3]);
    if (command[0] === Op.NoteOff) this.engine.natura_note_off(command[1], command[3]);
    if (command[0] === Op.Panic) this.engine.natura_panic();
    if (command[0] === Op.Demo) this.engine.natura_play_demo();
    if (command[0] === Op.Patch) this.engine.natura_load_patch(command[1]);
  }
  process(_inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
    // Fixed 128-frame browser quantum, fixed WASM memory, no object creation,
    // subarray views, promises, logging, timers or postMessage in this callback.
    if (this.commands) {
      // Bounded work even if the producer keeps adding commands.
      for (let i = 0; i < 255 && this.commands.read(this.command); i++) this.apply(this.command);
    }
    this.engine.natura_render(128);
    outputs[0][0].set(this.left);
    outputs[0][1].set(this.right);
    this.frames += 128; this.quanta++;
    this.snapshot[0] = this.frames;
    this.snapshot[1] = this.engine.natura_peak();
    this.snapshot[2] = this.engine.natura_rms();
    this.snapshot[3] = this.quanta;
    for (let i = 0; i < 32; i++) this.snapshot[4 + i] = this.left[i * 4];
    this.snapshot[36] = this.engine.natura_note();
    this.snapshot[37] = this.engine.natura_voice_level();
    this.snapshot[38] = this.engine.natura_event_errors();
    this.snapshot[39] = this.engine.natura_current_patch();
    this.telemetry?.write(this.snapshot);
    return true;
  }
}
registerProcessor('natura-engine', NaturaProcessor);
