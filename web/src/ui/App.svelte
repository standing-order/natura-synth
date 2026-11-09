<script lang="ts">
  import { onMount,tick } from 'svelte';
  import { WebEngineBridge } from '../bridge/WebEngineBridge';
  import type { BasicPatch, AuditionKey, ModulationState,SequenceState } from '../bridge/EngineBridge';
  import { parameters, parameterGroups as groups } from '../generated/parameters';
  import { version } from '../generated/version';
  import { TELEMETRY_WIDTH,LIVE_OFFSET,SOURCE_OFFSET,TIMING_OFFSET } from '../audio/ring';
  import ParameterControl from './ParameterControl.svelte';
  import ModulationPanel from './ModulationPanel.svelte';
  import SequencerPanel from './SequencerPanel.svelte';
  import EffectsPanel from './EffectsPanel.svelte';
  import {modulation} from '../generated/modulation';
  // Bridge snapshots are immutable; a deep proxy would break the identity check.
  let modState=$state.raw<ModulationState>();
  let sequenceState=$state.raw<SequenceState>();let sequencePanel:{paint(data:Float64Array):void}|undefined;let transportRunning=false;
  let midiOutputs=$state<readonly {id:string;name:string}[]>([]),midiOutputId=$state('');
  let contextIndex=$state<number|null>(null),contextSource=$state(1),learnLow=$state(0),learnHigh=$state(100),learnPerPatch=$state(false),learnOmni=$state(true);
  const clockSourceIndex=parameters.findIndex(p=>p.id==='clock.source');
  const modulationControls=new Map<number,{range:SVGPathElement;dot:SVGCircleElement;low?:number;high?:number;active?:boolean;position?:number}>();
  function registerMod(node:HTMLElement,index:number){const range=node.querySelector<SVGPathElement>('.mod-range'),dot=node.querySelector<SVGCircleElement>('.mod-live');if(range&&dot)modulationControls.set(index,{range,dot});return {destroy(){modulationControls.delete(index);}};}
  function configure(index:number){contextIndex=index;void tick().then(()=>document.querySelector<HTMLElement>('.control-menu button')?.focus());}
  function change(index:number,value:number){safe(()=>{values[index]=value;bridge.setParameter(parameters[index].id,value);});}
  function position(index:number,value:number){const p=parameters[index];value=Math.max(p.min,Math.min(p.max,value));return 6+100*('scale' in p&&p.scale==='log'?Math.log(value/p.min)/Math.log(p.max/p.min):((value-p.min)/(p.max-p.min))**p.skew);}
  async function exportMidi(){try{const text=await bridge.exportMappings();const url=URL.createObjectURL(new Blob([text],{type:'text/plain;charset=utf-8'}));const link=document.createElement('a');link.href=url;link.download='natura-midi.naturamidi';link.click();URL.revokeObjectURL(url);}catch(cause){error=String(cause);}}
  async function importMidi(event:Event){const input=event.currentTarget as HTMLInputElement;const file=input.files?.[0];if(!file)return;try{await bridge.importMappings(await file.text());error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{input.value='';}}
  let values = $state<number[]>(parameters.map(p=>Number(p.default)));
  let powered = $state(false), pending = $state(false), error = $state('');
  let status = $state('Flip POWER, choose a basic patch, then hold a note.');
  let details = $state('No audio device opened');
  let patches = $state<readonly BasicPatch[]>([]);
  let keys = $state<readonly AuditionKey[]>([]);
  let selectedPatch = $state(0);
  let midiInputs = $state<readonly {id:string;name:string}[]>([]), midiId = $state(''), midiStatus = $state('MIDI disconnected');
  let inputStatus = $state('Audio input disconnected'), inputConnected = $state(false), devicePending = $state(false);
  const isolated = globalThis.crossOriginIsolated === true;
  const bridge = new WebEngineBridge(message=>{error=message;});
  let frameText: HTMLElement, peakText: HTMLElement, noteText: HTMLElement, levelText: HTMLElement;
  let scope: SVGPolylineElement;
  let activeText: HTMLElement, stealsText: HTMLElement, keyboardText: HTMLElement, gapsText: HTMLElement;
  const voiceLeds = new Map<number,HTMLElement>();
  function registerLed(node: HTMLElement,index: number) { voiceLeds.set(index,node); return {destroy(){voiceLeds.delete(index);}}; }
  async function connectMidi(){devicePending=true;try{midiInputs=await bridge.connectMidi();midiId=midiInputs[0]?.id??'';midiOutputs=bridge.getMidiOutputs();midiStatus='MIDI connected';error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{devicePending=false;}}
  async function connectInput(){devicePending=true;try{inputStatus=await bridge.connectInput();inputConnected=true;error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{devicePending=false;}}
  const keyButtons = new Map<number,HTMLButtonElement>();
  function registerKey(node: HTMLButtonElement, note: number) { keyButtons.set(note,node);return {destroy(){keyButtons.delete(note);}}; }
  function safe(action:()=>void) { try { action();error=''; } catch(cause){error=cause instanceof Error?cause.message:String(cause);} }
  async function togglePower(){
    pending=true;error='';
    try{
      const audio=await bridge.setPower(!powered);powered=audio.powered;
      patches=bridge.getPatches();keys=bridge.getAuditionKeys();
      status=powered?'Ready. Hold keys A–K, use MIDI, or play the engine phrase.':'Audio is off';
      if(!powered){midiInputs=[];midiId='';midiOutputs=[];midiOutputId='';midiStatus='MIDI disconnected';inputConnected=false;inputStatus='Audio input disconnected';}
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
        const nextSequenceState=bridge.getSequenceState();if(nextSequenceState!==sequenceState)sequenceState=nextSequenceState;sequencePanel?.paint(telemetry);transportRunning=telemetry[TIMING_OFFSET]===1;
        const currentState=bridge.getModulationState();if(currentState!==modState)modState=currentState;
        if(modState)for(const [index,nodes] of modulationControls){
          const range=modState.ranges[index],active=!!range&&range.low!==range.high;
          if(nodes.low!==range?.low||nodes.high!==range?.high){nodes.low=range?.low;nodes.high=range?.high;const path=active?'M'+position(index,range.low)+' 6H'+position(index,range.high):'';if(nodes.range.getAttribute('d')!==path)nodes.range.setAttribute('d',path);}
          if(nodes.active!==active){nodes.active=active;const visibility=active?'visible':'hidden';if(nodes.dot.getAttribute('visibility')!==visibility)nodes.dot.setAttribute('visibility',visibility);}
          if(active){const current=position(index,telemetry[LIVE_OFFSET+index]);if(nodes.position!==current){nodes.position=current;nodes.dot.setAttribute('cx',String(current));}}
        }
        for(const meter of document.querySelectorAll<HTMLMeterElement>('meter[data-source]'))meter.value=telemetry[SOURCE_OFFSET+Number(meter.dataset.source)];
        frameText.textContent=Math.trunc(telemetry[0]).toLocaleString();peakText.textContent=telemetry[1].toFixed(4);
        if(selectedPatch!==telemetry[39])selectedPatch=telemetry[39];
        noteText.textContent=String(telemetry[36]);levelText.textContent=telemetry[37].toFixed(4);
        activeText.textContent=String(telemetry[40]);stealsText.textContent=String(telemetry[41]);
        keyboardText.textContent='C'+telemetry[42]+' · velocity '+telemetry[43];gapsText.textContent=String(telemetry[44]);
        for(const [index,node] of voiceLeds)node.setAttribute('data-active',String(telemetry[48+index]>0.001));
        for(let i=0;i<parameters.length;i++)if(values[i]!==telemetry[80+i])values[i]=telemetry[80+i];
        for(const [note,node] of keyButtons)node.setAttribute('data-playing',String(note===telemetry[36] && telemetry[37]>0.001));
        if(telemetry[38]>lastErrorCount){error='A note queue overflowed. Press All notes off and try again.';lastErrorCount=telemetry[38];}
        let points='';for(let i=0;i<32;i++)points+=(i*10)+','+(80-telemetry[4+i]*70)+' ';
        scope.setAttribute('points',points);
      }
      raf=requestAnimationFrame(paint);
    }
    const silence=()=>bridge.panic();
    const visibility=()=>{if(document.hidden)silence();};
    const keyDown=(event:KeyboardEvent)=>{
      if(event.code==='Escape'&&contextIndex!==null){contextIndex=null;return;}
      const target=event.target as HTMLElement;
      if(event.repeat||event.altKey||event.ctrlKey||event.metaKey||target.isContentEditable||target.closest('textarea,select,input:not([type="range"]):not([type="checkbox"])'))return;
      if(event.code==='Space'&&powered&&!target.closest('button,input,select,textarea')){event.preventDefault();safe(()=>bridge.transport(event.shiftKey?'restart':transportRunning?'stop':'play'));return;}
      if(bridge.keyboard(event.code,true))event.preventDefault();
    };
    const keyUp=(event:KeyboardEvent)=>{if(bridge.keyboard(event.code,false))event.preventDefault();};
    window.addEventListener('keydown',keyDown);window.addEventListener('keyup',keyUp);
    window.addEventListener('blur',silence);document.addEventListener('visibilitychange',visibility);
    raf=requestAnimationFrame(paint);
    return ()=>{cancelAnimationFrame(raf);window.removeEventListener('keydown',keyDown);window.removeEventListener('keyup',keyUp);window.removeEventListener('blur',silence);document.removeEventListener('visibilitychange',visibility);void bridge.dispose();};
  });
</script>

<main>
  <header>
    <div><p class="eyebrow">DJ NATURAL SELECTION</p><h1>NATURA</h1><p>Survival of the Fattest.</p></div>
    <span class="badge">EMBRYO · MILESTONE 5</span>
  </header>
  <section aria-labelledby="voice-title">
    <p class="eyebrow">SEVEN EFFECTS · LIVING TAILS</p><h2 id="voice-title">Give the sound its habitat.</h2>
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
        {#if patches.length===0}<option value={0}>Flip POWER to load the sounds</option>{/if}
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
  <EffectsPanel {bridge} rackState={modState} {powered} {values} {change} {safe} {configure} {registerMod} />
  <SequencerPanel {bridge} patternState={sequenceState} {powered} {safe} bind:this={sequencePanel} />
  <ModulationPanel {bridge} state={modState} {powered} {values} {change} {safe} {configure} macrosOnly />
  <section aria-label="Performance inputs">
    <h2>Play your way</h2>
    <p>Computer keys A W S E D F T G Y H U J K play an octave. Z / X move octaves; C / V change velocity. Hold several notes in Poly mode.</p>
    <div class="patch-row">
      <button disabled={!powered||devicePending} onclick={connectMidi}>Connect MIDI</button>
      {#if midiOutputs.length}<label>MIDI clock output<select aria-label="MIDI clock output" bind:value={midiOutputId} onchange={()=>safe(()=>bridge.selectMidiOutput(midiOutputId))}><option value="">None</option>{#each midiOutputs as output}<option value={output.id}>{output.name}</option>{/each}</select></label>{/if}
      {#if midiInputs.length}<label>MIDI input<select aria-label="MIDI input" bind:value={midiId} onchange={()=>safe(()=>bridge.selectMidi(midiId))}>{#each midiInputs as input}<option value={input.id}>{input.name}</option>{/each}</select></label><button onclick={()=>{bridge.disconnectMidi();midiInputs=[];midiStatus='MIDI disconnected';}}>Disconnect MIDI</button>{/if}
      <button disabled={!powered||devicePending||inputConnected} onclick={connectInput}>Connect audio input</button>
      {#if inputConnected}<button onclick={()=>{bridge.disconnectInput();inputConnected=false;inputStatus='Audio input disconnected';}}>Disconnect audio input</button>{/if}
    </div>
    <p data-testid="midi-status">{midiStatus}</p><p data-testid="input-status">{inputStatus}</p>
    <small>For audio input, select External on the fifth mixer channel, enable it, raise its level and hold a note to open the VCA. Use headphones to avoid microphone feedback.</small>
    <div class="voice-leds" aria-label="32 voice activity indicators">{#each Array.from({length:32},(_,i)=>i) as index}<span use:registerLed={index} data-active="false" aria-hidden="true"></span>{/each}</div>
  </section>
  <section class="diagnostics" aria-label="Audio diagnostics">
    <div><p class="eyebrow">LIVE ENGINE OUTPUT</p><svg class="scope" viewBox="0 0 310 160" role="img" aria-label="Live voice waveform"><path d="M0 80h310" /><polyline bind:this={scope} points="" /></svg></div>
    <dl>
      <div><dt>Cross-origin isolation</dt><dd data-testid="isolation">{isolated?'Active':'Unavailable'}</dd></div>
      <div><dt>Control transport</dt><dd>{isolated?'SharedArrayBuffer':'MessagePort fallback'}</dd></div>
      <div><dt>Rendered frames</dt><dd bind:this={frameText} data-testid="frames">0</dd></div>
      <div><dt>Output peak</dt><dd bind:this={peakText} data-testid="peak">0.0000</dd></div>
      <div><dt>Current note</dt><dd bind:this={noteText} data-testid="note">69</dd></div>
      <div><dt>Active voices</dt><dd bind:this={activeText} data-testid="active-voices">0</dd></div>
      <div><dt>Voice steals</dt><dd bind:this={stealsText} data-testid="steals">0</dd></div>
      <div><dt>Computer keyboard</dt><dd bind:this={keyboardText} data-testid="keyboard">C3 · velocity 100</dd></div>
      <div><dt>Observed quantum gaps</dt><dd bind:this={gapsText} data-testid="quantum-gaps">0</dd></div>
      <div><dt>Voice envelope</dt><dd bind:this={levelText} data-testid="voice-level">0.0000</dd></div>
    </dl>
  </section>
  {#if !isolated}<p class="warning" role="alert">Cross-origin isolation is unavailable. MessagePort fallback is active; control timing may vary. Open the preview directly or use a host with COOP and COEP headers.</p>{/if}
  <ModulationPanel {bridge} state={modState} {powered} {values} {change} {safe} {configure} />
  <section aria-labelledby="midi-learn-title"><h2 id="midi-learn-title">MIDI learn</h2>
    <p>Open any control’s ••• menu, choose MIDI Learn, then move a controller. Mappings are saved in this browser. Export a backup to carry them to another preview.</p>
    {#if modState?.armed}<p role="status">MIDI Learn: waiting for a control change…</p><button onclick={()=>safe(()=>bridge.cancelLearn())}>Cancel MIDI learn</button>{/if}
    <div class="patch-row"><button disabled={!powered} onclick={exportMidi}>Export MIDI mappings</button><label>Import MIDI mappings<input aria-label="Import MIDI mappings" type="file" accept=".naturamidi,.txt" disabled={!powered} onchange={importMidi} /></label></div>
    {#each modState?.mappings??[] as mapping}
      <form class="mapping-row" onsubmit={(event)=>{event.preventDefault();const form=new FormData(event.currentTarget);safe(()=>bridge.setMappingRange(mapping.slot,Number(form.get('low'))/100,Number(form.get('high'))/100));}}>
        <span>{parameters[mapping.parameter].name} · CC {mapping.cc} · {mapping.channel===16?'all channels':'channel '+(mapping.channel+1)} · {mapping.scope?'patch '+mapping.scope:'global'}</span>
        <label>Low %<input name="low" aria-label={'Mapping '+mapping.slot+' low'} type="number" min="0" max="100" value={mapping.low*100} /></label>
        <label>High %<input name="high" aria-label={'Mapping '+mapping.slot+' high'} type="number" min="0" max="100" value={mapping.high*100} /></label>
        <button type="submit" disabled={!powered}>Save range</button><button type="button" aria-label={'Remove mapping '+mapping.slot} disabled={!powered} onclick={()=>safe(()=>bridge.removeMapping(mapping.slot))}>Remove</button>
      </form>
    {/each}
  </section>
  {#if contextIndex!==null}
    {@const parameter=parameters[contextIndex]}
    <dialog open class="control-menu" aria-labelledby="control-menu-title" aria-modal="false">
      <div class="patch-row"><h2 id="control-menu-title">{parameter.name}</h2><button aria-label="Close control menu" onclick={()=>contextIndex=null}>Close</button></div>
      {#if parameter.modulatable}<label>Modulate with…<select aria-label="Modulate with" bind:value={contextSource}>{#each modulation.sources.filter(s=>s.id!==0) as source}<option value={source.id}>{source.name}</option>{/each}</select></label><button disabled={!powered} onclick={()=>safe(()=>{bridge.assignModulation(contextSource,contextIndex!);contextIndex=null;})}>Add modulation</button>
        <div class="patch-row">{#each Array.from({length:modulation.macroCount},(_,i)=>i) as macro}<button disabled={!powered} onclick={()=>safe(()=>{bridge.assignMacro(macro,contextIndex!);contextIndex=null;})}>Assign to Macro {macro+1}</button>{/each}</div>
      {/if}
      <div class="controls"><label>Low range %<input aria-label="MIDI learn low range" type="number" min="0" max="100" bind:value={learnLow} /></label><label>High range %<input aria-label="MIDI learn high range" type="number" min="0" max="100" bind:value={learnHigh} /></label></div>
      <label class="inline-label"><input aria-label="Save mapping per preset" type="checkbox" bind:checked={learnPerPatch} />Save mapping per preset</label><label class="inline-label"><input aria-label="Learn on all MIDI channels" type="checkbox" bind:checked={learnOmni} />All MIDI channels</label>
      <button disabled={!powered} onclick={()=>safe(()=>{bridge.learnMidi(contextIndex!,learnPerPatch,learnOmni,learnLow/100,learnHigh/100);contextIndex=null;})}>MIDI Learn</button>
    </dialog>
  {/if}
  <div class="control-groups">
    {#each groups.filter(g=>g!=='Macros'&&g!=='Matrix'&&!g.startsWith('FX')) as group}
      <details open={group!=='Diagnostics' && group!=='DNA' && group!=='MIDI'}>
        <summary>{group}</summary>
        <div class="controls">
          {#each parameters as parameter,index}
            {#if parameter.group===group}
              <div use:registerMod={index}><ParameterControl {parameter} value={values[index]} disabled={(parameter.id==='clock.tempo'||parameter.id==='clock.send')&&values[clockSourceIndex]>.5}
                change={(value)=>safe(()=>{values[index]=value;bridge.setParameter(parameter.id,value);})}
                begin={()=>bridge.beginGesture(parameter.id)} end={()=>bridge.endGesture(parameter.id)}
                configure={parameter.learnable?()=>configure(index):undefined} assign={parameter.modulatable?(source)=>safe(()=>bridge.assignModulation(source,index)):undefined} /></div>
            {/if}
          {/each}
        </div>
      </details>
    {/each}
  </div>
  <footer><p>{version} · Effects preview · C++20 → WebAssembly → AudioWorklet</p><a href="/renders/m5/index.html">About this preview and listening renders</a> · <a href="/benchmark.html">Engine speed check</a><p>Advanced sequencer editing, the full library and designed panel arrive in later milestones.</p></footer>
</main>
