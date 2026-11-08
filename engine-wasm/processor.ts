import { instantiate, type WasmEngine } from './abi';
import { Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH } from '../web/src/audio/ring';
import type { BasicPatch, AuditionKey } from '../web/src/bridge/EngineBridge';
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
  private readonly commands?: Ring;
  private readonly telemetry?: Ring;
  private readonly inputLeft: Float32Array;
  private readonly inputRight: Float32Array;
  private lastFrame = -1;
  private gaps = 0;
  private monitoring = false;
  private ack = 0;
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
    this.inputLeft = new Float32Array(this.engine.memory.buffer, this.engine.natura_input_left(), 128);
    this.inputRight = new Float32Array(this.engine.memory.buffer, this.engine.natura_input_right(), 128);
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
    const keyboardCodes: string[] = [];
    for (let i = 0; i < this.engine.natura_keyboard_count(); i++) keyboardCodes.push(string(this.engine.natura_keyboard_code(i)));
    this.port.postMessage({ type: 'ready', keyboardCodes, patches: this.patches, keys: this.keys, parameterCount: this.engine.natura_parameter_count() });
  }
  private apply(command: ArrayLike<number>): void {
    if (command[0] === Op.Power) {
      if (command[2] && !this.monitoring) { this.gaps = 0; this.lastFrame = -1; }
      this.monitoring = command[2] !== 0; this.engine.natura_set_power(command[2]);
    }
    if (command[0] === Op.Parameter) this.engine.natura_set_parameter(command[1], command[2]);
    if (command[0] === Op.NoteOn) this.engine.natura_screen(command[1], command[2]);
    if (command[0] === Op.NoteOff) this.engine.natura_screen(command[1], 0);
    if (command[0] === Op.Panic) this.engine.natura_panic();
    if (command[0] === Op.Demo) this.engine.natura_play_demo();
    if (command[0] === Op.Patch) this.engine.natura_load_patch(command[1]);
    if (command[0] === Op.Midi) this.engine.natura_midi(command[1], command[2], command[3], command[4], command[5], command[6]);
    if (command[0] === Op.Keyboard) this.engine.natura_keyboard(command[1], command[2]);
    this.ack = command[7];
  }
  process(inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
    // Fixed 128-frame browser quantum, fixed WASM memory, no object creation,
    // subarray views, promises, logging, timers or postMessage in this callback.
    this.engine.natura_host_frame(currentFrame);
    if (this.monitoring && this.lastFrame >= 0 && currentFrame !== this.lastFrame + 128) this.gaps += Math.abs(currentFrame - this.lastFrame - 128) / 128;
    this.lastFrame = currentFrame;
    if (inputs[0]?.[0]) {
      this.inputLeft.set(inputs[0][0]); this.inputRight.set(inputs[0][1] || inputs[0][0]);
    } else { this.inputLeft.fill(0); this.inputRight.fill(0); }
    if (this.commands) {
      const panic = this.commands.takePanic();
      // Bounded work even if the producer keeps adding commands.
      for (let i = 0; i < 255 && this.commands.read(this.command); i++) this.apply(this.command);
      if (panic) this.engine.natura_panic();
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
    this.snapshot[40] = this.engine.natura_active_voices();
    this.snapshot[41] = this.engine.natura_steals();
    this.snapshot[42] = this.engine.natura_keyboard_octave();
    this.snapshot[43] = this.engine.natura_keyboard_velocity();
    this.snapshot[44] = this.gaps;
    this.snapshot[45] = currentFrame + 128 - this.frames;
    this.snapshot[46] = currentFrame;
    this.snapshot[47] = this.ack;
    if ((this.quanta & 7) === 0) {
      for (let i = 0; i < 32; i++) this.snapshot[48 + i] = this.engine.natura_voice_led(i);
      for (let i = 0; i < this.engine.natura_parameter_count(); i++) this.snapshot[80 + i] = this.engine.natura_parameter_target(i);
      this.telemetry?.write(this.snapshot);
    }
    return true;
  }
}
registerProcessor('natura-engine', NaturaProcessor);
