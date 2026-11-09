import type { WasmEngine } from '../../../engine-wasm/abi';
import type { BenchmarkPatch, BenchmarkReport } from '../bridge/EngineBridge';
import { version } from '../generated/version';

export function measureCore(module: WebAssembly.Module, trials: number, progress: (completed: number, total: number) => void, engineSha256: string,quick=false): BenchmarkReport {
  if (!Number.isInteger(trials) || trials < 1 || trials > 7) throw new Error('Choose 1–7 benchmark trials.');
  const audioSeconds=quick?2:60,warmupSeconds=quick?.256:10;
  const results: BenchmarkPatch[] = [];
  let completed = 0;
  // Offline measurements only. No AudioContext and no musical browser timers.
  const e = new WebAssembly.Instance(module, {}).exports as WasmEngine;
  e._initialize?.();
  const count = e.natura_patch_count()+1;
  for (let patch = 0; patch < count; patch++) {
    const wallSeconds: number[] = [];
    let peak = 0;
    for (let trial = 0; trial < trials; trial++) {
      if (!e.natura_init_quality(48000, 4) || !(patch===count-1?e.natura_fx_command(1,9,0):e.natura_load_patch(patch))) throw new Error('Benchmark setup failed.');
      e.natura_set_seed(123); e.natura_set_power(1);
      // C++ supplies one held note or an eight-note polyphonic fixture.
      if (!(patch===count-1?e.natura_seq_command(0,2,0,0,0,0,0):e.natura_hold_fixture())) throw new Error('Benchmark note was rejected.');
      for (let frame = 0; frame < 48000*warmupSeconds; frame += 128) e.natura_render(128);
      const start = performance.now();
      for (let frame = 0; frame < 48000*audioSeconds; frame += 128) e.natura_render(128);
      wallSeconds.push((performance.now() - start) / 1000);
      peak = e.natura_peak();
      if (!(peak > 0.001) || e.memory.buffer.byteLength !== 67108864) throw new Error('Silent fixture or changed heap size.');
      progress(++completed, count * trials);
    }
    const bytes = new Uint8Array(e.memory.buffer); let name = '';
    for (let p = patch===count-1?e.natura_fx_fixture(9,0):e.natura_patch_name(patch); bytes[p]; p++) name += String.fromCharCode(bytes[p]);
    const sorted = [...wallSeconds].sort((a, b) => a - b), middle = Math.floor(sorted.length / 2);
    const median = sorted.length % 2 ? sorted[middle] : (sorted[middle - 1] + sorted[middle]) / 2;
    results.push({ patch, name, wallSeconds, medianWallAudioPercent: median / audioSeconds * 100, memoryBytes: e.memory.buffer.byteLength, peak });
  }
  return { engineSha256, appVersion: version, date: new Date().toISOString(), userAgent: navigator.userAgent, sampleRate: 48000, oversampling: 4, block: 128, audioSeconds, warmupSeconds, trials,
    methodology: 'Median of independent trials after warm-up. Offline elapsed time divided by audio duration, including scheduling pauses. This is not AudioWorklet CPU or an underrun measurement. Hardware identity must be supplied by the tester.', results };
}
