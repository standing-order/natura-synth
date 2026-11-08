import workletUrl from '../../../engine-wasm/processor.ts?worker&url';
import benchmarkWorkerUrl from '../audio/benchmark.worker.ts?worker&url';
import { parameters, type ParameterId } from '../generated/parameters';
import { createRing, Ring, Op, COMMAND_WIDTH, TELEMETRY_WIDTH } from '../audio/ring';
import type { EngineBridge, AudioStatus, BasicPatch, AuditionKey, BenchmarkReport } from './EngineBridge';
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
  private gestures = new Set<ParameterId>();
  private values = new Map(parameters.map(p => [p.id, Number(p.default)]));
  private readonly shared = globalThis.crossOriginIsolated === true;
  private initialization?: Promise<void>;
  private benchmarkWorker?: Worker;
  private benchmarkSerial = 0;
  private rejectBenchmark?: (cause: Error) => void;
  constructor(private readonly onError: (message: string) => void = () => {}) {}
  benchmark(trials: number, progress: (completed: number, total: number) => void): Promise<BenchmarkReport> {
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
      worker.postMessage({ trials });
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
        numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2],
        processorOptions: { module, commands, telemetry },
      });
      this.node = node;
      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => reject(new Error('The audio engine did not start. Reload and try again.')), 10000);
        node.onprocessorerror = () => { clearTimeout(timeout); reject(new Error('The audio engine stopped. Turn POWER off and reload.')); this.onError('The audio engine stopped. Reload before playing.'); };
        node.port.onmessage = ({ data }) => {
          if (data.type === 'ready') {
            clearTimeout(timeout);
            if (data.parameterCount !== parameters.length) { reject(new Error('The engine and controls have different versions. Reload the page.')); return; }
            this.patches = data.patches; this.keys = data.keys; resolve();
          }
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
  getPatches(): readonly BasicPatch[] { return this.patches; }
  getAuditionKeys(): readonly AuditionKey[] { return this.keys; }
  loadPatch(index: number): readonly number[] {
    const patch = this.patches.find(p => p.index === index);
    if (!patch || !this.powered) throw new Error('Turn POWER on before loading a basic patch.');
    this.send(Op.Patch, index, 0);
    for (let i = 0; i < parameters.length; i++) this.values.set(parameters[i].id, patch.values[i]);
    return Array.from(patch.values);
  }
  noteOn(note: number, velocity = 100): void { if (this.powered) this.send(Op.NoteOn, note, velocity); }
  noteOff(note: number): void { this.send(Op.NoteOff, note, 0); }
  playDemo(): void { if (this.powered) this.send(Op.Demo, 0, 0); }
  panic(): void { this.send(Op.Panic, 0, 0); }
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
    this.cancelBenchmark();
    this.node?.disconnect(); await this.context?.close();
    this.context = undefined; this.node = undefined; this.initialization = undefined; this.powered = false;
  }
}
