<script lang="ts">
  import {onMount,untrack,type Snippet} from 'svelte';
  import type {EngineBridge,TuningInfo,MtsStatus} from '../bridge/EngineBridge';
  let {bridge,powered,revision,recording,children}:{children?:Snippet;bridge:EngineBridge;powered:boolean;revision:number;recording:boolean}=$props();
  let info=$state<TuningInfo>(),busy=$state(false),message=$state(''),error=$state('');
  let refresh=0;
  let pairingKey=$state(''),mts=$state<MtsStatus>(untrack(()=>bridge.mtsEspStatus()));
  onMount(()=>{const timer=setInterval(()=>{mts=bridge.mtsEspStatus();},500);return()=>clearInterval(timer);});
  async function connectMts(){busy=true;error='';message='';try{const key=pairingKey;pairingKey='';await bridge.connectMtsEsp(key);mts=bridge.mtsEspStatus();info=await bridge.tuningInfo();}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;}}
  $effect(()=>{const active=powered,changed=revision;void changed;const serial=++refresh;if(!active){info=undefined;return;}void bridge.tuningInfo().then(next=>{if(serial===refresh)info=next;}).catch(cause=>{if(serial===refresh)error=String(cause);});});
  async function filesChanged(event:Event){
    const input=event.currentTarget as HTMLInputElement,files=Array.from(input.files??[]);if(!files.length)return;
    busy=true;error='';message='';
    try{
      const selected:{scale?:string;mapping?:string}={};
      for(const file of files){const kind=/\.scl$/i.test(file.name)?'scale':/\.kbm$/i.test(file.name)?'mapping':undefined;if(!kind)throw Error('Choose .scl and/or .kbm files.');if(selected[kind]!==undefined)throw Error('Choose at most one scale and one keyboard map.');if(file.size>65536)throw Error('Each tuning file must be within 64 KiB.');selected[kind]=await file.text();}
      await bridge.importTuning(selected);info=await bridge.tuningInfo();message='Tuning loaded. Save the sound or project to keep it.';
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;input.value='';}
  }
  async function reset(){busy=true;error='';message='';try{await bridge.resetTuning();info=await bridge.tuningInfo();message='12-TET restored, A4 reference and master tune reset. Undo restores the previous tuning.';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;}}
</script>
<section class="tuning-panel" aria-label="Tuning">
  <div class="expression">
    <h3>Reference &amp; expression</h3>
    {@render children?.()}
  </div>
  <div class="scale">
    <h3>Scale &amp; keyboard map</h3>
    <div class="readout">
      <p>{info?(info.external?'MTS-ESP tuning snapshot':info.scaleLoaded?`${info.degrees}-degree Scala scale`:'12-tone equal temperament'):'Turn POWER on to load a tuning.'}{info?.mappingLoaded?` · KBM ${info.mapSize||'linear'} · ${info.mapped} mapped keys`:''}</p>
      {#if info?.mappingLoaded}<p>Reference: MIDI {info.reference} at {info.frequency} Hz.</p>{/if}
    </div>
    <div class="actions">
      <label class="picker">
        <svg viewBox="0 0 16 16" aria-hidden="true"><path d="M2 10V14H14V10M8 1V10M4 6L8 10L12 6"/></svg>
        Import scale / map
        <input type="file" accept=".scl,.kbm" multiple disabled={!powered||busy||recording} onchange={filesChanged}/>
      </label>
      <button disabled={!powered||busy||recording} onclick={reset}>Reset to 12-TET</button>
    </div>
    {#if recording}
      <p>Finish recording before changing tuning.</p>
    {:else}
      <p>Open a Scala (.scl) scale with its optional .kbm map. A new scale clears the old map. Unmapped keys stay silent.</p>
    {/if}
    {#if error}<p class="error" role="alert">{error}</p>
    {:else if message}<p role="status">{message}</p>
    {:else if info?.mappingLoaded}<p>A4 scales this tuning relative to 440 Hz.</p>{/if}
  </div>
  <div class="relay">
    <h3>MTS-ESP <a href="/help/MTS_ESP.md" target="_blank" rel="noreferrer">Setup instructions ↗</a></h3>
    <div class="readout" data-state={mts.status}>
      <p data-testid="mts-status" role="status">{mts.name?mts.name+' · ':''}{mts.message||'Disconnected. Your scale and keyboard map remain active.'}</p>
    </div>
    <div class="actions">
      <label class="key">
        <input aria-label="Temporary relay key" placeholder="Temporary relay key" type="password" autocomplete="off"
          spellcheck="false" bind:value={pairingKey} disabled={!powered||busy}
          onkeydown={e=>{if(e.key==='Enter'&&!recording&&pairingKey.trim())void connectMts();}}/>
      </label>
      <button aria-label="Connect MTS-ESP" disabled={!powered||busy||recording||!pairingKey.trim()} onclick={connectMts}>Connect</button>
      <button aria-label="Disconnect MTS-ESP" disabled={mts.status==='disconnected'}
        onclick={()=>{bridge.disconnectMtsEsp();mts=bridge.mtsEspStatus();}}>Disconnect</button>
    </div>
    <p>Follow a tuning master with the local Natura relay. Disconnect to keep the last tuning. Importing or resetting a scale disconnects the relay.</p>
  </div>
</section>

<style>
  .tuning-panel {display:grid;grid-template-columns:1.35fr 1fr 1fr;height:100%;overflow-wrap:anywhere;}
  .expression,.scale,.relay {display:flex;flex-direction:column;gap:var(--space-sm);padding:var(--space-xs) var(--space-lg);}
  .scale,.relay {border-left:var(--size-rule) solid var(--color-line);}
  .tuning-panel h3 {display:flex;align-items:center;justify-content:space-between;font:var(--size-section) var(--font-legend);text-transform:uppercase;letter-spacing:var(--size-labelTrack);}
  h3 a {letter-spacing:normal;text-transform:none;}
  .expression {gap:var(--space-xs);}
  .expression :global(.control-bank) {
    display:grid;align-items:start;grid-template-columns:repeat(5,minmax(0,1fr));
    row-gap:var(--space-xs);column-gap:var(--space-xs);padding-top:var(--space-xs);
  }
  .expression :global(.hardware.parameter>label>span:not(.on-label)) {
    white-space:normal;line-height:1;min-height:var(--size-hit);display:grid;align-items:center;
    letter-spacing:normal;padding:0;font:var(--size-small) var(--font-legend);
  }
  .expression :global(.control-bank .hardware .control-value) {display:block;order:1;font:var(--size-legend) var(--font-mono);}
  .expression :global(.hardware .switch-label) {height:auto;}
  .expression :global(.hardware .switch-art) {height:var(--size-knob-s);}
  .expression :global(.hardware .switch-label>span:not(.on-label)) {order:-1;}
  .tuning-panel p {font:var(--size-small)/1.25 var(--font-body);color:var(--color-muted);}
  .readout {
    display:grid;align-content:center;gap:var(--space-xs);padding:var(--space-xs) var(--space-sm);
    min-height:var(--size-control);background:var(--color-lcd);border-radius:var(--radius-button);
    border:var(--size-rule) solid var(--color-line);
  }
  .scale .readout p:first-child {color:var(--color-active);font:var(--size-small) var(--font-mono);}
  .readout[data-state="following"] p {color:var(--color-active);}
  .tuning-panel p.error,.readout[data-state="error"] p {color:var(--color-alert);}
  .scale>p[role="status"] {color:var(--color-active);}
  .actions {display:flex;gap:var(--space-sm);align-items:stretch;}
  .actions button,.picker {white-space:nowrap;font-size:var(--size-small);letter-spacing:var(--size-labelTrack);}
  .scale .actions>* {flex:1;}
  .picker {
    display:flex;align-items:center;justify-content:center;flex-direction:row;gap:var(--space-xs);
    position:relative;background:var(--color-panel);color:var(--color-active);
    border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-button);
  }
  .picker:has(:disabled) {opacity:var(--layout-opacity-disabled);}
  .picker:hover,.picker:focus-within {border-color:var(--color-active);}
  .picker:focus-within {outline:var(--size-focus) solid var(--color-active);}
  .picker input {position:absolute;inset:0;width:100%;height:100%;opacity:0;}
  .picker svg {width:var(--size-legend);height:var(--size-legend);stroke:currentColor;stroke-width:1.5;fill:none;}
  .key {flex:1;}
  .key input {
    flex:1;color:var(--color-text);font:var(--size-small) var(--font-body);cursor:text;
    background:var(--color-lcd);border:var(--size-rule) solid var(--color-line);
    border-radius:var(--radius-button);padding:0 var(--space-sm);
  }
  .key input::placeholder {color:var(--color-muted);opacity:1;}
</style>
