import { chromium } from '@playwright/test';
import { execFileSync } from 'node:child_process';
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs';
const browser = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
mkdirSync('renders/m0', { recursive: true });
const results = [];
try {
  const page = await browser.newPage();
  await page.goto(process.env.PREVIEW_URL || 'http://127.0.0.1:5173');
  for (const rate of [44100, 48000, 96000, 192000]) {
    const path = 'renders/m0/native-' + rate + '.f32';
    execFileSync('build/native/natura-render', ['--raw', path, '--sr', String(rate), '--seconds', '1', '--block', '17']);
    const binary = readFileSync(path);
    const native = new Float32Array(binary.buffer, binary.byteOffset, binary.byteLength / 4);
    const wasm = await page.evaluate(async rate => {
      const bytes = await (await fetch('/engine/natura-wasm.wasm')).arrayBuffer();
      const instance = (await WebAssembly.instantiate(bytes, { env: { abort() { throw Error('abort'); } }, wasi_snapshot_preview1: { proc_exit() { throw Error('exit'); } } })).instance;
      const e = instance.exports;
      e._initialize?.(); e.natura_init(rate); e.natura_set_power(1);
      const out = new Float32Array(rate);
      const buffer = new Float32Array(e.memory.buffer, e.natura_left(), 4096);
      for (let i = 0; i < rate;) { const n = Math.min(128, rate - i); e.natura_render(n); out.set(buffer.subarray(0, n), i); i += n; }
      return Array.from(out);
    }, rate);
    let maxDifference = 0, squared = 0;
    for (let i = 0; i < native.length; i++) { const delta = native[i] - wasm[i]; maxDifference = Math.max(maxDifference, Math.abs(delta)); squared += delta * delta; }
    const nullDb = maxDifference ? 20 * Math.log10(Math.sqrt(squared / native.length)) : null;
    results.push({ rate, frames: native.length, maxDifference, nullDb, bitIdentical: maxDifference === 0 });
    if (nullDb !== null && nullDb >= -90) throw Error('Native/WASM parity failed at ' + rate);
  }
} finally { await browser.close(); }
writeFileSync('renders/m0/parity.json', JSON.stringify(results, null, 2) + '\n');
console.log(JSON.stringify(results, null, 2));
