<script lang="ts">
  import { onMount } from 'svelte';
  import { WebEngineBridge } from '../bridge/WebEngineBridge';
  import { parameters } from '../generated/parameters';
  import { TELEMETRY_WIDTH } from '../audio/ring';
  let powered = $state(false);
  let pending = $state(false);
  let error = $state('');
  let status = $state('Audio is off. Flip POWER to start the test tone.');
  let details = $state('No audio device opened');
  const isolated = globalThis.crossOriginIsolated === true;
  const bridge = new WebEngineBridge(message => { error = message; powered = false; });
  let frameText: HTMLElement;
  let peakText: HTMLElement;
  let scope: SVGPolylineElement;
  async function togglePower() {
    pending = true; error = '';
    try {
      const audio = await bridge.setPower(!powered);
      powered = audio.powered;
      status = powered ? 'Test tone is playing' : 'Audio is off';
      details = audio.sampleRate ? audio.sampleRate.toLocaleString() + ' Hz · ' + audio.latencyMs.toFixed(1) + ' ms reported output latency' : 'No audio device opened';
    } catch (cause) { error = cause instanceof Error ? cause.message : 'Audio could not start. Reload and try again.'; }
    finally { pending = false; }
  }
  onMount(() => {
    const telemetry = new Float64Array(TELEMETRY_WIDTH);
    let raf = 0;
    function paint() {
      if (bridge.readTelemetry(telemetry)) {
        frameText.textContent = Math.trunc(telemetry[0]).toLocaleString();
        peakText.textContent = telemetry[1].toFixed(4);
        let points = '';
        for (let i = 0; i < 32; i++) points += (i * 10) + ',' + (80 - telemetry[4 + i] * 70) + ' ';
        scope.setAttribute('points', points);
      }
      raf = requestAnimationFrame(paint);
    }
    raf = requestAnimationFrame(paint);
    return () => { cancelAnimationFrame(raf); void bridge.dispose(); };
  });
</script>

<main>
  <header>
    <div><p class="eyebrow">DJ NATURAL SELECTION</p><h1>NATURA</h1><p>Survival of the Fattest.</p></div>
    <span class="badge">EMBRYO · MILESTONE 0</span>
  </header>
  <section aria-labelledby="foundation-title">
    <p class="eyebrow">FOUNDATION / AUDIO PATH</p>
    <h2 id="foundation-title">The first sound.</h2>
    <p>A quiet test tone from the C++ engine. Start with your speakers or headphones turned down.</p>
    <div class="power-row">
      <button class:active={powered} role="switch" aria-checked={powered} aria-label="POWER" disabled={pending} onclick={togglePower}>
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2v10M6 5a9 9 0 1 0 12 0" /></svg>
        POWER <span>{pending ? (powered ? 'STOPPING' : 'STARTING') : powered ? 'ON' : 'OFF'}</span>
      </button>
      <div><p role="status">{status}</p><small>{details}</small></div>
    </div>
    {#if error}<p class="error" role="alert">{error}</p>{/if}
    <div class="controls">
      {#each parameters as parameter}
        <label>
          <span>{parameter.name}</span>
          <input type="range" aria-label={parameter.name} min={parameter.min} max={parameter.max} value={parameter.default} step="any"
            onpointerdown={() => bridge.beginGesture(parameter.id)} onpointerup={() => bridge.endGesture(parameter.id)}
            onkeydown={() => bridge.beginGesture(parameter.id)} onkeyup={() => bridge.endGesture(parameter.id)}
            onblur={() => bridge.endGesture(parameter.id)}
            oninput={(event) => { try { bridge.setParameter(parameter.id, event.currentTarget.valueAsNumber); } catch (cause) { error = String(cause); } }} />
          <small>{parameter.description}</small>
        </label>
      {/each}
    </div>
  </section>
  <section class="diagnostics" aria-label="Audio diagnostics">
    <div><p class="eyebrow">LIVE ENGINE OUTPUT</p>
      <svg class="scope" viewBox="0 0 310 160" role="img" aria-label="Live test-tone waveform">
        <path d="M0 80h310" /><polyline bind:this={scope} points="" />
      </svg>
    </div>
    <dl>
      <div><dt>Cross-origin isolation</dt><dd data-testid="isolation">{isolated ? 'Active' : 'Unavailable'}</dd></div>
      <div><dt>Control transport</dt><dd>{isolated ? 'SharedArrayBuffer' : 'MessagePort fallback'}</dd></div>
      <div><dt>Rendered frames</dt><dd bind:this={frameText} data-testid="frames">0</dd></div>
      <div><dt>Output peak</dt><dd bind:this={peakText} data-testid="peak">0.0000</dd></div>
    </dl>
  </section>
  {#if !isolated}<p class="warning" role="alert">Cross-origin isolation is unavailable. MessagePort fallback is active; control timing may vary. Open the preview directly or use a host with COOP and COEP headers.</p>{/if}
  <footer>
    <p>0.0.0 · Foundation preview · C++20 → WebAssembly → AudioWorklet</p>
    <a href="/renders/m0/INDEX.md">About this preview and listening renders</a>
    <p>The full synth, sequencer and designed panel arrive in later milestones.</p>
  </footer>
</main>
