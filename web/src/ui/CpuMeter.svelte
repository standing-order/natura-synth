<script lang="ts">
  import { onMount } from 'svelte';
  import type { AudioDiagnostics, EngineBridge } from '../bridge/EngineBridge';

  let { bridge, active }: { bridge: EngineBridge; active: boolean } = $props();
  let visible = $state(false);
  let load = $state.raw<AudioDiagnostics['liveCpu']>({status:'off', percent:null, samples:0, seconds:0});
  let percent = $derived(load.status === 'sampling' ? load.percent : null);
  let label = $derived(percent !== null ? `Engine render load, about ${Math.round(percent)} percent`
    : load.status === 'warming' ? 'Engine render load, sampling'
    : load.status === 'unavailable' ? 'Engine render load unavailable' : 'Engine render load, audio off');

  onMount(() => {
    const updateVisibility = () => { visible = !document.hidden; };
    updateVisibility();
    document.addEventListener('visibilitychange', updateVisibility);
    return () => document.removeEventListener('visibilitychange', updateVisibility);
  });

  $effect(() => {
    const enabled = active && visible;
    bridge.monitorEngineCpu(enabled);
    const refresh = () => { load = bridge.audioDiagnostics().liveCpu; };
    refresh();
    if (!enabled) return;
    const timer = setInterval(refresh, 1000);
    return () => {
      clearInterval(timer);
      bridge.monitorEngineCpu(false);
    };
  });
</script>

<output class="cpu-meter" aria-live="off" aria-label={label} title={label}
  data-testid="top-cpu-meter" data-status={load.status}>
  <span class="reading" aria-hidden="true"><span>CPU</span><span>{percent === null ? '—' : Math.round(percent) + '%'}</span></span>
  <span class="track" aria-hidden="true"><i style:transform={'scaleX(' + (percent ?? 0) / 100 + ')'}></i></span>
</output>

<style>
  .cpu-meter {
    flex: 0 0 var(--size-scope-height);
    height: var(--size-hit);
    display: grid;
    grid-template-rows: 1fr var(--size-meter);
    gap: var(--space-xs);
    color: var(--color-muted);
    font: var(--size-scale) var(--font-mono);
    contain: strict;
  }
  .reading { display: flex; align-items: end; justify-content: space-between; white-space: nowrap; }
  .track { overflow: hidden; background: var(--color-line); }
  .track i { display: block; width: 100%; height: 100%; transform-origin: left; background: var(--color-mod); }
</style>
