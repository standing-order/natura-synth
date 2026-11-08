export interface WasmEngine extends WebAssembly.Exports {
  memory: WebAssembly.Memory;
  _initialize: () => void;
  natura_init: (sampleRate: number) => number;
  natura_set_parameter: (index: number, value: number) => number;
  natura_set_power: (enabled: number) => void;
  natura_render: (frames: number) => number;
  natura_left: () => number;
  natura_right: () => number;
  natura_peak: () => number;
  natura_rms: () => number;
}
export function instantiate(module: WebAssembly.Module, rate: number): WasmEngine {
  const instance = new WebAssembly.Instance(module, {
    env: { abort: () => { throw new Error('WASM engine aborted'); } },
    wasi_snapshot_preview1: { proc_exit: () => { throw new Error('WASM engine exited'); } },
  });
  const engine = instance.exports as WasmEngine;
  engine._initialize?.();
  if (!engine.natura_init(rate)) throw new Error('Unsupported audio sample rate');
  return engine;
}
