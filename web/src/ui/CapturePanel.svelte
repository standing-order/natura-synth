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
<section aria-label="Recording and export"><h3>Recording and export</h3>
  <div class="patch-row"><button disabled={pending} aria-pressed={recording} onclick={record}>{pending?'Please wait…':recording?'Stop and save WAV':'Record audio'}</button><output aria-label="Audio recording length">{Math.floor(elapsed/60)}:{Math.floor(elapsed%60).toString().padStart(2,'0')}</output></div>
  <p>Records the master output at the device sample rate, including live playing and external input. Stop and save WAV when the take is finished.</p>
  <fieldset disabled={busy}><legend>Offline export</legend><div class="patch-row"><label>Source<select aria-label="Export source" bind:value={song}><option value={false}>Current pattern</option><option value={true} disabled={!patternState.song.length}>Whole song</option></select></label><label>Loop bars<input type="number" aria-label="Export loop bars" min={sequencer.advanced.exportBarsMinimum} max={sequencer.advanced.exportBarsMaximum} step="1" bind:value={bars} disabled={song}/></label><button onclick={()=>exportFile('wav')}>Export WAV</button><button onclick={()=>exportFile('midi')}>Export MIDI</button></div></fieldset>
  {#if busy}<button onclick={()=>bridge.cancelEditorJob()}>Cancel export</button>{/if}
  <label>Import MIDI into current pattern<input type="file" aria-label="Import MIDI file" accept=".mid,.midi,audio/midi" onchange={(event)=>{void importFile(event.currentTarget.files?.[0]);event.currentTarget.value='';}}/></label>
  <p role="status">{message}</p>{#if error}<p role="alert">{error}</p>{/if}
</section>
