<script lang="ts">
  import {onMount,untrack} from 'svelte';
  import type {EngineBridge,TuningInfo,MtsStatus} from '../bridge/EngineBridge';
  let {bridge,powered,revision,recording}:{bridge:EngineBridge;powered:boolean;revision:number;recording:boolean}=$props();
  let info=$state<TuningInfo>(),busy=$state(false),message=$state(''),error=$state('');
  let refresh=0;
  let pairingKey=$state(''),mts=$state<MtsStatus>(untrack(()=>bridge.mtsEspStatus()));
  onMount(()=>{const timer=setInterval(()=>{mts=bridge.mtsEspStatus();},500);return()=>clearInterval(timer);});
  async function connectMts(){busy=true;error='';try{const key=pairingKey;pairingKey='';await bridge.connectMtsEsp(key);mts=bridge.mtsEspStatus();info=await bridge.tuningInfo();}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;}}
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
<section class="tuning-panel" aria-labelledby="tuning-title">
  <h3 id="tuning-title">SCALE &amp; KEYBOARD MAP</h3>
  <p>{info?(info.external?'MTS-ESP tuning snapshot':info.scaleLoaded?`${info.degrees}-degree Scala scale`:'12-tone equal temperament'):'Turn POWER on to load a tuning.'}{info?.mappingLoaded?` · KBM ${info.mapSize||'linear'} · ${info.mapped} mapped keys`:''}</p>
  {#if info?.mappingLoaded}<p>Reference: MIDI {info.reference} at {info.frequency} Hz. A4 reference scales this tuning relative to 440 Hz.</p>{/if}
  <div class="patch-row"><label>Import scale / map<input type="file" accept=".scl,.kbm" multiple disabled={!powered||busy||recording} onchange={filesChanged}/></label><button disabled={!powered||busy||recording} onclick={reset}>Reset to 12-TET</button></div>
  <p>Choose a scale and its keyboard map together, or load a map after its scale. A new scale clears the previous map. Unmapped keys are silent.</p>
  {#if recording}<p>Finish recording before changing tuning.</p>{/if}
  <h3>MTS-ESP</h3>
  <p>Follow a tuning master on this computer using the local Natura tuning relay. <a href="/help/MTS_ESP.md" target="_blank" rel="noreferrer">Setup instructions ↗</a></p>
  <div class="patch-row"><label>Temporary relay key<input type="password" autocomplete="off" spellcheck="false" bind:value={pairingKey} disabled={!powered||busy} /></label><button disabled={!powered||busy||recording} onclick={connectMts}>Connect MTS-ESP</button><button disabled={mts.status==='disconnected'} onclick={()=>{bridge.disconnectMtsEsp();mts=bridge.mtsEspStatus();}}>Disconnect MTS-ESP</button></div>
  <p data-testid="mts-status" role="status">{mts.name?mts.name+' · ':''}{mts.message||'Disconnected. Your scale and keyboard map remain active.'}</p>
  <p>Disconnecting or losing the master retains the last applied tuning. Saved sounds and projects include that snapshot; reconnect explicitly to resume following. Live master changes do not add undo steps. Import or Reset disconnects the master.</p>
  {#if error}<p role="alert">{error}</p>{/if}{#if message}<p role="status">{message}</p>{/if}
</section>
<style>
  .tuning-panel{margin-bottom:var(--space-lg);padding-bottom:var(--space-md);border-bottom:var(--size-rule) solid var(--color-line);}
  input{max-width:100%;}
</style>
