<script lang="ts">
  import { onDestroy } from 'svelte';
  import { WebEngineBridge } from '../bridge/WebEngineBridge';
  import type { EngineBridge, BenchmarkReport } from '../bridge/EngineBridge';
  const bridge: EngineBridge = new WebEngineBridge();
  let quick=$state(false);
  let trials = $state(3), running = $state(false), completed = $state(0), total = $state(0);
  let error = $state(''), machine = $state(''), report = $state<BenchmarkReport>();
  let cancelled = $state(false);
  let reportText = $derived(report ? JSON.stringify({ ...report, testerHardware: machine.trim() || 'Not supplied' }, null, 2) : '');
  async function run() {
    running = true; cancelled = false; error = ''; report = undefined; completed = total = 0;
    try { report = await bridge.benchmark(trials, (done, count) => { completed = done; total = count; },quick); }
    catch (cause) { if (!cancelled) error = cause instanceof Error ? cause.message : String(cause); }
    finally { running = false; }
  }
  function download() {
    const url = URL.createObjectURL(new Blob([reportText], { type: 'application/json' }));
    const link = document.createElement('a'); link.href = url; link.download = 'natura-core-benchmark.json'; link.click(); URL.revokeObjectURL(url);
  }
  onDestroy(() => { void bridge.dispose(); });
</script>
<main>
  <p class="eyebrow">NATURA · ENGINEERING CHECK</p><h1>Engine speed check</h1>
  <p><a href="/">Playable synth</a> · <a href="/renders/m5/index.html">Listening room</a></p>
  <section>
    <h2>Measure this computer</h2>
    <p>This silent test runs eighteen C++ basic patches plus the eight-voice full FX sequencer at 48 kHz, High 4x, in fixed 128-frame blocks. Poly patches hold an eight-note C++ chord. Standard trials warm up for 10 audio seconds and measure 60 audio seconds. The short functional check warms up for 0.256 seconds and measures 2 seconds; use Standard for CPU comparisons. The work runs in a worker so this page stays responsive.</p>
    <p>Close other synth tabs and pause heavy tasks before running. Keep this tab visible. The report lists every trial and the median elapsed/audio percentage.</p>
    <div class="controls benchmark-controls">
      <label>Computer model (optional)<input aria-label="Computer model" type="text" bind:value={machine} placeholder="Enter the actual processor and model" /></label>
      <label>Measurement length<select aria-label="Measurement length" bind:value={quick} disabled={running}><option value={false}>Standard · 60 seconds</option><option value={true}>Short functional check · 2 seconds</option></select></label>
      <label>Trials per sound<select aria-label="Trials per sound" bind:value={trials} disabled={running}><option value={1}>1 · single trial</option><option value={3}>3 · standard</option><option value={5}>5 · extended</option></select></label>
    </div>
    <div class="power-row"><button disabled={running} onclick={run}>Run benchmark</button><button disabled={!running} onclick={()=>{cancelled=true;bridge.cancelBenchmark();}}>Cancel</button><button disabled={!report || running} onclick={download}>Download report</button></div>
    <p role="status">{running ? total ? `${completed} of ${total} trials complete` : 'Loading the engine…' : report ? 'Benchmark complete' : cancelled ? 'Benchmark cancelled.' : 'Ready. No audio device will open.'}</p>
    {#if error}<p role="alert" class="error">{error}</p>{/if}
  </section>
  {#if report}
    <section aria-label="Benchmark results"><h2>Results</h2><div class="benchmark-table"><table><thead><tr><th>Sound</th><th>Median elapsed/audio</th><th>Trial seconds</th></tr></thead><tbody>
      {#each report.results as result}<tr><td>{result.name}</td><td>{result.medianWallAudioPercent.toFixed(3)}%</td><td>{result.wallSeconds.map(value=>value.toFixed(4)).join(' / ')}</td></tr>{/each}
    </tbody></table></div><p>Memory stayed fixed at {report.results[0].memoryBytes / (1024 * 1024)} MiB. Every fixture produced a non-silent output.</p><details><summary>Report data</summary><pre id="benchmark-report">{reportText}</pre></details></section>
  {/if}
  <section><h2>What this measures</h2><p>Elapsed time includes browser scheduling pauses. This is an offline engine-speed proxy, not AudioWorklet CPU or a hardware underrun test. The spec's 2% acceptance requirement still needs current Chrome on an actual Apple M1; this page does not infer your processor or award a pass.</p></section>
</main>
<style>
  .benchmark-controls{margin-top:var(--space-xl)}input{font:inherit;background:var(--color-panel);color:var(--color-text);border:var(--size-rule) solid var(--color-muted);padding:var(--space-sm);border-radius:var(--radius-button)}
  input::placeholder{color:var(--color-muted);opacity:1}
  .benchmark-table{overflow-x:auto}table{border-collapse:collapse;width:100%;text-align:left}th,td{padding:var(--space-md);border-bottom:var(--size-rule) solid var(--color-line)}pre{overflow:auto;font:var(--size-small)/1.6 var(--font-mono);color:var(--color-muted)}
</style>
