<script lang="ts">
  import {onDestroy} from 'svelte';
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  let {bridge,patternState}:{bridge:EngineBridge;patternState:SequenceState}=$props();
  let recording=$state(false),pending=$state(false),busy=$state(false),elapsed=$state(0),song=$state(false),bars=$state(4),message=$state(''),error=$state('');
  function download(blob:Blob,name:string){const url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),60000);}
  async function record(){pending=true;error='';try{if(recording){const blob=await bridge.stopAudioRecording();recording=false;download(blob,'natura-performance.wav');message='24-bit stereo WAV saved.';}else{await bridge.startAudioRecording((frames,rate)=>elapsed=frames/rate);elapsed=0;recording=true;message='Recording the master output.';}}catch(cause){recording=false;error=cause instanceof Error?cause.message:String(cause);}finally{pending=false;}}
  async function exportFile(kind:'wav'|'midi'){busy=true;error='';message='Starting export…';try{const blob=await bridge.exportFile(kind,song,bars,text=>message=text);download(blob,'natura-'+(song?'song':'pattern')+'.'+(kind==='wav'?'wav':'mid'));message=kind==='wav'?'Ultra-quality 24-bit WAV saved, including effect tails.':'Standard MIDI File saved.';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;}}
  async function importFile(file:File|undefined){if(!file)return;error='';try{await bridge.importMidi(new Uint8Array(await file.arrayBuffer()),patternState.pattern);message='First note track imported and quantized to the pattern’s step grid. Data beyond 64 steps is omitted.';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}}
  onDestroy(()=>{bridge.cancelEditorJob();});
</script>
<section class="capture" aria-label="Recording and export">
  <div class="live-capture">
  <h3>Live take</h3>
  <div class="patch-row"><button class="record" disabled={pending} aria-pressed={recording} onclick={record}>{pending?'Please wait…':recording?'Stop and save WAV':'Record audio'}</button><output aria-label="Audio recording length">{Math.floor(elapsed/60)}:{Math.floor(elapsed%60).toString().padStart(2,'0')}</output></div>
  <p>Record the master output at the device sample rate, including live playing and audio input. Stop to save a 24-bit stereo WAV.</p></div>
  <div class="offline-capture">
  <h3>Offline export</h3>
  <fieldset disabled={busy}><div class="patch-row"><label>Source<select aria-label="Export source" bind:value={song}><option value={false}>Pattern {patternState.pattern+1}</option><option value={true} disabled={!patternState.song.length}>Whole song</option></select></label><label>Loop bars<input type="number" aria-label="Export loop bars" min={sequencer.advanced.exportBarsMinimum} max={sequencer.advanced.exportBarsMaximum} step="1" bind:value={bars} disabled={song}/></label></div><div class="patch-row"><button class="primary" disabled={!song&&(!Number.isInteger(bars)||bars<sequencer.advanced.exportBarsMinimum||bars>sequencer.advanced.exportBarsMaximum)} onclick={()=>exportFile('wav')}>Export WAV</button><button onclick={()=>exportFile('midi')}>Export MIDI</button></div></fieldset>
  {#if busy}<button onclick={()=>bridge.cancelEditorJob()}>Cancel export</button>{/if}
  <p>WAV includes effects and their tails. MIDI exports the notes of the chosen pattern or song.</p>
  </div>
  <div class="import-track">
  <h3>Import MIDI</h3>
  <label>Load into pattern {patternState.pattern+1}<input type="file" aria-label="Import MIDI file" accept=".mid,.midi,audio/midi" onchange={(event)=>{void importFile(event.currentTarget.files?.[0]);event.currentTarget.value='';}}/></label>
  <p>Use the first note track, snapped to the step grid. This replaces the current pattern, up to {sequencer.steps} steps.</p>
  </div>
  <p role="status">{message}</p>{#if error}<p role="alert">{error}</p>{/if}
</section>
<style>
  .capture {display:grid;grid-template-columns:1fr 1.2fr 1fr;gap:var(--space-lg)}
  .capture>div {border-top:var(--size-focus) solid var(--color-line);padding-top:var(--space-md)}
  .capture h3 {margin-bottom:var(--space-md);color:var(--color-active)}
  .capture .live-capture h3 {color:var(--color-mod)}
  .capture .import-track h3 {color:var(--color-time)}
  .capture .patch-row {gap:var(--space-sm);margin-bottom:var(--space-sm)}
  .capture .patch-row label {flex:1}
  .capture .patch-row button {flex:1}
  fieldset {min-width:0;margin:0;padding:0;border:none}
  output {font:var(--size-heading) var(--font-mono)}
  .capture>p {grid-column:1/-1;margin:0}
  input[type=file]::file-selector-button {background:var(--color-raised);border:var(--size-rule) solid var(--color-line);color:var(--color-text);min-height:var(--size-hit);font:var(--size-small) var(--font-legend);cursor:pointer}
</style>
