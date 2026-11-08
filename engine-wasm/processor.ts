import { instantiate, type WasmEngine } from './abi';
import { Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH } from '../web/src/audio/ring';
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
    this.port.postMessage({ type: 'ready' });
  }
  private apply(command: ArrayLike<number>): void {
    if (command[0] === Op.Power) this.engine.natura_set_power(command[2]);
    if (command[0] === Op.Parameter) this.engine.natura_set_parameter(command[1], command[2]);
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
    this.telemetry?.write(this.snapshot);
    return true;
  }
}
registerProcessor('natura-engine', NaturaProcessor);
