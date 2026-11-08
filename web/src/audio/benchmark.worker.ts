import { measureCore } from './benchmark-core';
self.onmessage = async ({ data }: MessageEvent<{ trials: number;quick?:boolean }>) => {
  try {
    const response = await fetch('/engine/natura-wasm.wasm');
    if (!response.ok) throw new Error('The benchmark engine could not be downloaded.');
    const binary = await response.arrayBuffer();
    const hash = await crypto.subtle.digest('SHA-256', binary);
    const engineSha256 = Array.from(new Uint8Array(hash), value => value.toString(16).padStart(2, '0')).join('');
    const module = await WebAssembly.compile(binary);
    const report = measureCore(module, data.trials, (completed, total) => self.postMessage({ type: 'progress', completed, total }), engineSha256,data.quick);
    self.postMessage({ type: 'complete', report });
  } catch (cause) { self.postMessage({ type: 'error', message: cause instanceof Error ? cause.message : String(cause) }); }
};
