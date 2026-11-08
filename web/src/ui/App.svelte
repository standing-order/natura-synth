<script lang="ts">
  import { onMount } from 'svelte';
  import { WebEngineBridge } from '../bridge/WebEngineBridge';
  import type { BasicPatch, AuditionKey } from '../bridge/EngineBridge';
  import { parameters, parameterGroups as groups } from '../generated/parameters';
  import { version } from '../generated/version';
  import { TELEMETRY_WIDTH } from '../audio/ring';
  import ParameterControl from './ParameterControl.svelte';
  let values = $state<number[]>(parameters.map(p=>Number(p.default)));
  let powered = $state(false), pending = $state(false), error = $state('');
  let status = $state('Flip POWER, choose a basic patch, then hold a note.');
  let details = $state('No audio device opened');
  let patches = $state<readonly BasicPatch[]>([]);
  let keys = $state<readonly AuditionKey[]>([]);
  let selectedPatch = $state(0);
  const isolated = globalThis.crossOriginIsolated === true;
  const bridge = new WebEngineBridge(message=>{error=message;powered=false;});
  let frameText: HTMLElement, peakText: HTMLElement, noteText: HTMLElement, levelText: HTMLElement;
  let scope: SVGPolylineElement;
  const keyButtons = new Map<number,HTMLButtonElement>();
  function registerKey(node: HTMLButtonElement, note: number) { keyButtons.set(note,node);return {destroy(){keyButtons.delete(note);}}; }
  function safe(action:()=>void) { try { action();error=''; } catch(cause){error=cause instanceof Error?cause.message:String(cause);} }
  async function togglePower(){
    pending=true;error='';
    try{
      const audio=await bridge.setPower(!powered);powered=audio.powered;
      patches=bridge.getPatches();keys=bridge.getAuditionKeys();
      status=powered?'Ready. Hold a note or play the engine demo phrase.':'Audio is off';
      details=audio.sampleRate.toLocaleString()+' Hz · '+audio.latencyMs.toFixed(1)+' ms reported output latency';
    }catch(cause){error=cause instanceof Error?cause.message:'Audio could not start. Reload and try again.';}
    finally{pending=false;}
  }
  function loadPatch(index:number){safe(()=>{values=Array.from(bridge.loadPatch(index));selectedPatch=index;});}
  function press(note:number){safe(()=>bridge.noteOn(note));}
  function release(note:number){safe(()=>bridge.noteOff(note));}
  onMount(()=>{
    const telemetry=new Float64Array(TELEMETRY_WIDTH);let raf=0,lastErrorCount=0;
    function paint(){
      if(bridge.readTelemetry(telemetry)){
        frameText.textContent=Math.trunc(telemetry[0]).toLocaleString();peakText.textContent=telemetry[1].toFixed(4);
        noteText.textContent=String(telemetry[36]);levelText.textContent=telemetry[37].toFixed(4);
        for(const [note,node] of keyButtons)node.setAttribute('data-playing',String(note===telemetry[36] && telemetry[37]>0.001));
        if(telemetry[38]>lastErrorCount){error='A note queue overflowed. Press All notes off and try again.';lastErrorCount=telemetry[38];}
        let points='';for(let i=0;i<32;i++)points+=(i*10)+','+(80-telemetry[4+i]*70)+' ';
        scope.setAttribute('points',points);
      }
      raf=requestAnimationFrame(paint);
    }
    const silence=()=>bridge.panic();
    const visibility=()=>{if(document.hidden)silence();};
    window.addEventListener('blur',silence);document.addEventListener('visibilitychange',visibility);
    raf=requestAnimationFrame(paint);
    return ()=>{cancelAnimationFrame(raf);window.removeEventListener('blur',silence);document.removeEventListener('visibilitychange',visibility);void bridge.dispose();};
  });
</script>

<main>
  <header>
    <div><p class="eyebrow">DJ NATURAL SELECTION</p><h1>NATURA</h1><p>Survival of the Fattest.</p></div>
    <span class="badge">EMBRYO · MILESTONE 1</span>
  </header>
  <section aria-labelledby="voice-title">
    <p class="eyebrow">CORE MONO VOICE</p><h2 id="voice-title">Three oscillators. One living voice.</h2>
    <p>Start quietly. Flip POWER, choose a sound, then hold a note below.</p>
    <div class="power-row">
      <button class:active={powered} role="switch" aria-checked={powered} aria-label="POWER" disabled={pending} onclick={togglePower}>
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2v10M6 5a9 9 0 1 0 12 0" /></svg>
        POWER <span>{pending?(powered?'STOPPING':'STARTING'):powered?'ON':'OFF'}</span>
      </button>
      <div><p role="status">{status}</p><small>{details}</small></div>
    </div>
    {#if error}<p class="error" role="alert">{error}</p>{/if}
    <div class="patch-row">
      <label><span>Basic patch</span><select aria-label="Basic patch" value={selectedPatch} disabled={!powered} onchange={(e)=>loadPatch(Number(e.currentTarget.value))}>
        {#if patches.length===0}<option value="0">Flip POWER to load the sounds</option>{/if}
        {#each patches as patch}<option value={patch.index}>{patch.name}</option>{/each}
      </select></label>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.playDemo())}>Play phrase</button>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.panic())}>All notes off</button>
    </div>
    <p class="patch-description">{patches.find(p=>p.index===selectedPatch)?.description ?? 'The basic patch bank becomes available when POWER is on.'}</p>
    <div class="audition-keys" aria-label="Audition keyboard">
      {#each keys as key}
        <button class="audition-key" class:accidental={key.label.includes('#')} disabled={!powered}
          aria-label={'Play '+key.label} use:registerKey={key.note}
          onpointerdown={(e)=>{e.currentTarget.setPointerCapture(e.pointerId);press(key.note);}}
          onpointerup={()=>release(key.note)} onpointercancel={()=>release(key.note)} onlostpointercapture={()=>release(key.note)}
          onkeydown={(e)=>{if((e.code==='Space'||e.code==='Enter')&&!e.repeat){e.preventDefault();press(key.note);}}}
          onkeyup={(e)=>{if(e.code==='Space'||e.code==='Enter'){e.preventDefault();release(key.note);}}}
          onblur={()=>release(key.note)}>{key.label}</button>
      {/each}
    </div>
  </section>
  <section class="diagnostics" aria-label="Audio diagnostics">
    <div><p class="eyebrow">LIVE ENGINE OUTPUT</p><svg class="scope" viewBox="0 0 310 160" role="img" aria-label="Live voice waveform"><path d="M0 80h310" /><polyline bind:this={scope} points="" /></svg></div>
    <dl>
      <div><dt>Cross-origin isolation</dt><dd data-testid="isolation">{isolated?'Active':'Unavailable'}</dd></div>
      <div><dt>Control transport</dt><dd>{isolated?'SharedArrayBuffer':'MessagePort fallback'}</dd></div>
      <div><dt>Rendered frames</dt><dd bind:this={frameText} data-testid="frames">0</dd></div>
      <div><dt>Output peak</dt><dd bind:this={peakText} data-testid="peak">0.0000</dd></div>
      <div><dt>Current note</dt><dd bind:this={noteText} data-testid="note">69</dd></div>
      <div><dt>Voice envelope</dt><dd bind:this={levelText} data-testid="voice-level">0.0000</dd></div>
    </dl>
  </section>
  {#if !isolated}<p class="warning" role="alert">Cross-origin isolation is unavailable. MessagePort fallback is active; control timing may vary. Open the preview directly or use a host with COOP and COEP headers.</p>{/if}
  <div class="control-groups">
    {#each groups as group}
      <details open={group!=='Diagnostics' && group!=='Voice'}>
        <summary>{group}</summary>
        <div class="controls">
          {#each parameters as parameter,index}
            {#if parameter.group===group}
              <ParameterControl {parameter} value={values[index]}
                change={(value)=>safe(()=>{values[index]=value;bridge.setParameter(parameter.id,value);})}
                begin={()=>bridge.beginGesture(parameter.id)} end={()=>bridge.endGesture(parameter.id)} />
            {/if}
          {/each}
        </div>
      </details>
    {/each}
  </div>
  <footer><p>{version} · Core voice preview · C++20 → WebAssembly → AudioWorklet</p><a href="/renders/m1/index.html">About this preview and listening renders</a> · <a href="/benchmark.html">Engine speed check</a><p>The sequencer, polyphony, MIDI devices and designed panel arrive in later milestones.</p></footer>
</main>
