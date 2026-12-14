<script lang="ts">
  import {onMount,untrack} from 'svelte';
  import type {EngineBridge,AudioDiagnostics,BenchmarkReport} from '../bridge/EngineBridge';
  import {parameterSchemaVersion} from '../generated/schema';
  import {version} from '../generated/version';
  import {startOffline,type OfflineState} from '../host/offline';
  let {bridge,powered,active,onInput}:{bridge:EngineBridge;powered:boolean;active:boolean;onInput:(label:string|null)=>void}=$props();
  let audio=$state<AudioDiagnostics>(untrack(()=>bridge.audioDiagnostics())),devices=$state<Awaited<ReturnType<EngineBridge['audioDevices']>>>([]);
  let offline=$state<OfflineState>({message:'Checking offline support…',ready:false,update:false,bytes:0});
  let message=$state(''),systemInfo=$state(''),busy=$state(false),report=$state<BenchmarkReport>(),progress=$state(''),output=$state(''),input=$state(''),inputPending=$state(false);
  let installEvent=$state<(Event&{prompt:()=>Promise<void>;userChoice:Promise<{outcome:string}>})|undefined>();
  $effect(()=>{if(active){audio=bridge.audioDiagnostics();window.dispatchEvent(new Event('natura-offline-check'));}});
  const ms=(value:number|null)=>value===null?'Not reported':value.toFixed(2)+' ms';
  const totalLatencyMs = $derived(powered && audio.state === 'running' && audio.baseLatencyMs !== null && audio.outputLatencyMs !== null
    ? audio.baseLatencyMs + audio.outputLatencyMs : null);
  async function refreshDevices(){try{devices=await bridge.audioDevices();message='Available devices refreshed. Names may require audio-input permission.';}catch(cause){message=String(cause);}}
  async function selectInput(){inputPending=true;try{const label=await bridge.connectInput(input||undefined);onInput(label);audio=bridge.audioDiagnostics();message=label;}catch(cause){onInput(null);message=String(cause);}finally{inputPending=false;}}
  async function selectOutput(){try{await bridge.selectAudioOutput(output);audio=bridge.audioDiagnostics();message='Output changed. Turn POWER on when ready.';}catch(cause){message=String(cause);output=audio.outputId;}}
  async function measure(){busy=true;message='';progress='Starting silent offline measurement…';try{report=await bridge.benchmark(1,(done,total)=>progress=done+' / '+total+' fixtures',true);progress='Measurement complete';}catch(cause){message=String(cause);progress='';}finally{busy=false;}}
  async function copyInfo(){
    audio=bridge.audioDiagnostics();
    systemInfo=JSON.stringify({app:'Natura Synth',version,parameterSchema:parameterSchemaVersion,browser:navigator.userAgent,secureContext:window.isSecureContext,crossOriginIsolated:globalThis.crossOriginIsolated===true,
      transport:globalThis.crossOriginIsolated?'SharedArrayBuffer':'MessagePort',audio:{...audio,outputId:undefined},offline,
      offlineCpu:report?{methodology:report.methodology,engineSha256:report.engineSha256,rate:report.sampleRate,oversampling:report.oversampling,seconds:report.audioSeconds,results:report.results.map(r=>({name:r.name,percent:r.medianWallAudioPercent}))}:undefined},null,2);
    try{await navigator.clipboard.writeText(systemInfo);message='System info copied. Add the steps and what you expected.';}catch{message='Clipboard unavailable. Select and copy the system info below.';}
  }
  async function install(){try{await installEvent?.prompt();const result=await installEvent?.userChoice;message=result?.outcome==='accepted'?'Installation requested.':'You can install later from the browser menu.';installEvent=undefined;}catch{message='Use your browser menu to install Natura.';}}
  onMount(()=>{
    let cleanup=()=>{},closed=false;void startOffline(state=>{offline=state;}).then(stop=>{if(closed)stop();else cleanup=stop;});
    const timer=setInterval(()=>{if(active)audio=bridge.audioDiagnostics();},1000);
    const installPrompt=(event:Event)=>{event.preventDefault();installEvent=event as typeof installEvent;};window.addEventListener('beforeinstallprompt',installPrompt);
    return()=>{closed=true;cleanup();clearInterval(timer);window.removeEventListener('beforeinstallprompt',installPrompt);if(busy)bridge.cancelBenchmark();};
  });
</script>
<section class="system-settings" aria-label="System settings">
  <h3 id="prefs-devices">LATENCY &amp; DEVICES</h3>
  <dl class="system-values">
    <div><dt>Audio state</dt><dd data-testid="audio-state">{audio.state}</dd></div>
    <div><dt>Device sample rate</dt><dd>{audio.sampleRate?audio.sampleRate.toLocaleString()+' Hz':'Open POWER to measure'}</dd></div>
    <div><dt>Base latency</dt><dd data-testid="base-latency">{ms(audio.baseLatencyMs)}</dd></div>
    <div><dt>Output latency</dt><dd data-testid="output-latency">{ms(audio.outputLatencyMs)}</dd></div>
    <div><dt>Total reported latency</dt><dd data-testid="total-latency">{ms(totalLatencyMs)}</dd></div>
  </dl>
  <p>These browser-reported latencies exclude MIDI, input and acoustic round-trip delay. The audio context uses the device rate and interactive latency. Wired headphones or an interface reduce delay.</p>
  <button onclick={refreshDevices}>Refresh audio devices</button>
  {#if audio.canSelectOutput}<label>Audio output<select aria-label="Audio output" bind:value={output} disabled={powered} onchange={selectOutput}><option value="">System default</option>{#each devices.filter(d=>d.kind==='audiooutput'&&d.id&&d.id!=='default') as device}<option value={device.id}>{device.name}</option>{/each}</select></label><small>Turn POWER off before changing output. Refresh after granting audio-input permission to reveal other outputs.</small>{:else}<p>Choose your output in the operating system audio settings. This browser does not expose output selection, or POWER has not opened a device yet.</p>{/if}
  {#if devices.some(d=>d.kind==='audioinput')}<label>Audio input device<select aria-label="Audio input device" bind:value={input}><option value="">System default</option>{#each devices.filter(d=>d.kind==='audioinput'&&d.id) as device}<option value={device.id}>{device.name}</option>{/each}</select></label><button disabled={!powered||inputPending} onclick={selectInput}>Connect selected input</button>{/if}
  {#if devices.length}<ul>{#each devices as device}<li>{device.kind==='audioinput'?'Input':'Output'}: {device.name}</li>{/each}</ul>{/if}
  <h3 id="prefs-load">ENGINE CPU</h3>
  <p data-testid="live-engine-cpu">Live render load: {audio.liveCpu.status==='sampling'&&audio.liveCpu.percent!==null?`about ${audio.liveCpu.percent.toFixed(1)}%`:audio.liveCpu.status==='warming'?'Sampling…':audio.liveCpu.status==='unavailable'?'Unavailable in this session':'Turn POWER on to measure'}</p>
  {#if audio.liveCpu.status==='sampling'}<small>{audio.liveCpu.samples.toLocaleString()} observations over {audio.liveCpu.seconds.toFixed(1)} seconds. This estimates the time spent rendering the engine. The header meter uses the same samples.</small>{/if}
  <p>Measure silent offline engine cost below. Elapsed render time divided by audio duration includes scheduling pauses. Neither measurement establishes the M1 reference target.</p>
  <button disabled={powered||busy} onclick={measure}>Measure offline CPU</button>{#if busy}<button onclick={()=>bridge.cancelBenchmark()}>Cancel CPU measurement</button>{/if}<p role="status">{progress}</p>
  {#if report}<p>48 kHz · High 4x · {report.audioSeconds} seconds per fixture · one quick trial</p><dl class="system-values">{#each report.results as result}<div><dt>{result.name}</dt><dd>{result.medianWallAudioPercent.toFixed(2)}%</dd></div>{/each}</dl><a href="/benchmark.html" target="_blank" rel="noreferrer">Run the full warmed-up benchmark ↗</a>{/if}
  <h3 id="prefs-storage">OFFLINE &amp; INSTALL</h3><p data-testid="offline-status" role="status">{offline.message}{#if offline.ready} ({(offline.bytes/1048576).toFixed(1)} MiB){/if}</p>
  <button onclick={()=>window.dispatchEvent(new Event('natura-offline-repair'))}>Repair offline files</button>
  {#if offline.update}<p>An update is ready. Save your project and recording, turn POWER off, then close every Natura window and reopen. Updates never interrupt a playing session.</p>{/if}
  {#if installEvent}<button disabled={!offline.ready} onclick={install}>Install Natura</button>{:else}<p>Use the browser menu’s Install app or Add to Dock command when available. You can also keep a bookmark; offline playback works in a normal tab.</p>{/if}
  <p>Private preview: sign in online once. After “Ready offline,” use this same address, browser and profile. New preview addresses need a new download. The listening archive is online only. Clearing site data removes offline files and your browser library; export a backup first.</p>
  <h3 id="prefs-system">SYSTEM INFO</h3><button onclick={copyInfo}>Copy system info</button><p role="status">{message}</p>{#if systemInfo}<label>System info<textarea readonly value={systemInfo} aria-label="System info" rows="12"></textarea></label>{/if}
</section>
