import { chromium } from '@playwright/test';
import { execFileSync } from 'node:child_process';
import { mkdirSync, writeFileSync } from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const output = process.env.BENCHMARK_OUTPUT || 'renders/m1/benchmark.json';
const trials = Number(process.env.BENCHMARK_TRIALS || 3);
if (![1, 3, 5].includes(trials)) throw Error('Choose 1, 3 or 5 benchmark trials');
mkdirSync(path.dirname(output), { recursive: true });
const browser = await chromium.launch({ channel: process.env.BENCHMARK_CHROME ? 'chrome' : undefined });
try {
  const context = await browser.newContext({ storageState: process.env.PREVIEW_STORAGE_STATE || undefined });
  const page = await context.newPage();
  await page.goto(new URL('/benchmark.html', process.env.PREVIEW_URL || 'http://127.0.0.1:5173').href);
  await page.getByLabel('Trials per sound', { exact: true }).selectOption(String(trials));
  await page.getByLabel('Computer model', { exact: true }).fill(os.cpus()[0].model + ' / ' + os.arch());
  await page.getByRole('button', { name: 'Run benchmark', exact: true }).click();
  await page.getByRole('status').filter({ hasText: 'Benchmark complete' }).waitFor({ timeout: 300000 });
  const report = JSON.parse(await page.locator('#benchmark-report').textContent());
  const results = [];
  for (const patch of report.results) {
    const native = [];
    for (let trial = 0; trial < trials; trial++) native.push(JSON.parse(execFileSync('build/native/natura-render', ['--benchmark', '--seconds', '60', '--warmup', '10', ...(patch.patch===18?['--fx','9']:['--patch',String(patch.patch)]), '--seed', '123'], { encoding: 'utf8' })));
    const cpu = native.map(n => n.oneCorePercent).sort((a, b) => a - b);
    const result = { ...patch, native, nativeOneCorePercent: cpu[Math.floor(cpu.length / 2)] };
    results.push(result);
    console.log(`${patch.name}: native ${result.nativeOneCorePercent.toFixed(3)}%, browser elapsed/audio ${patch.medianWallAudioPercent.toFixed(3)}%`);
  }
  writeFileSync(output, JSON.stringify({ ...report, revision: execFileSync('git', ['rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(), platform: os.platform(), architecture: os.arch(), methodology: report.methodology + ' Native percentage is process CPU/audio time, measured separately after the browser worker completes.', results }, null, 2) + '\n');
} finally { await browser.close(); }
