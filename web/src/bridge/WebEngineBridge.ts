import workletUrl from '../../../engine-wasm/processor.ts?worker&url';
import { parameters, type ParameterId } from '../generated/parameters';
import { createRing, Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH } from '../audio/ring';
import type { EngineBridge, AudioStatus } from './EngineBridge';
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
  private gestures = new Set<ParameterId>();
  private values = new Map(parameters.map(p => [p.id, Number(p.default)]));
  private readonly shared = globalThis.crossOriginIsolated === true;
  private initialization?: Promise<void>;
  constructor(private readonly onError: (message: string) => void = () => {}) {}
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
        numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2],
        processorOptions: { module, commands, telemetry },
      });
      this.node = node;
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio engine did not start. Reload and try again.')), 10000);
        node.onprocessorerror = () => { clearTimeout(timeout); reject(new Error('The audio engine stopped. Turn POWER off and reload.')); this.onError('The audio engine stopped. Reload before playing.'); };
        node.port.onmessage = ({ data }) => {
          if (data.type === 'ready') { clearTimeout(timeout); resolve(); }
          if (data.type === 'telemetry') { this.latest.set(data.values); this.fresh = true; }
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
      this.send(Op.Power, 0, 0);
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
  private send(op: number, index: number, value: number): void {
    if (!this.node) return;
    this.command[0] = op; this.command[1] = index; this.command[2] = value; this.command[3] = 0;
    if (this.commandRing) {
      if (!this.commandRing.write(this.command)) throw new Error('Control queue is full. Wait a moment and try again.');
    } else this.node.port.postMessage({ type: 'command', values: this.command });
  }
  setParameter(id: ParameterId, value: number): void {
    const index = parameters.findIndex(p => p.id === id);
    if (index < 0 || !Number.isFinite(value)) throw new Error('Invalid parameter');
    // The engine validates and clamps. The UI never computes musical data.
    this.values.set(id, value); this.send(Op.Parameter, index, value);
  }
  beginGesture(id: ParameterId): void { this.gestures.add(id); }
  endGesture(id: ParameterId): void { this.gestures.delete(id); }
  readTelemetry(into: Float64Array): boolean {
    if (this.telemetryRing) {
      let received = false;
      while (this.telemetryRing.read(into)) received = true;
      return received;
    }
    if (this.node && this.powered && performance.now() - this.lastRequest > 50) {
      this.lastRequest = performance.now(); this.node.port.postMessage({ type: 'read' });
    }
    if (!this.fresh) return false;
    into.set(this.latest); this.fresh = false; return true;
  }
  async dispose(): Promise<void> {
    this.node?.disconnect(); await this.context?.close();
    this.context = undefined; this.node = undefined; this.initialization = undefined; this.powered = false;
  }
}
