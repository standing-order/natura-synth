<script lang="ts">
  import type { EngineBridge,SequenceState } from '../bridge/EngineBridge';
  import { sequencer } from '../generated/sequencer';
  import { parameters } from '../generated/parameters';
  import { TIMING_OFFSET } from '../audio/ring';
  import AdvancedGrid from './AdvancedGrid.svelte';
  import SongPanel from './SongPanel.svelte';
  import PatternSelection from './PatternSelection.svelte';
  import CapturePanel from './CapturePanel.svelte';
  import EngineNumber from './EngineNumber.svelte';
  let {bridge,patternState,powered,safe}:{bridge:EngineBridge;patternState:SequenceState|undefined;powered:boolean;safe:(action:()=>void)=>void}=$props();
  let tab=$state('steps'),amount=$state<number>(sequencer.advanced.mutationAmountInitial),knobLocks=$state(false);
  let page=$state(0),selected=$state(0),selection=$state<number[]>([0]),boundary=$state(0),fixture=$state(0),copyFrom=$state(0),lockSlot=$state(0),lockParameter=$state(0);
  let playbackText:HTMLOutputElement;const stepNodes=new Map<number,HTMLElement>(),padNodes=new Map<number,HTMLElement>();
  const fields=Object.keys(sequencer.fields) as (keyof typeof sequencer.fields)[];
  const settingFields=Object.keys(sequencer.patternFields) as (keyof typeof sequencer.patternFields)[];
  let current=$derived(patternState?.steps[selected]);
  let projects=$derived(powered?bridge.getSequenceFixtures():[]);
  let noteNames=$derived(powered?bridge.getNoteNames():[]);
  const lockable=parameters.map((p,i)=>({p,i})).filter(({p})=>p.automatable);
  let chosenLock=$derived(lockable.find(x=>x.i===lockParameter)??lockable[0]);
  function registerStep(node:HTMLElement,index:number){stepNodes.set(index,node);return {destroy(){stepNodes.delete(index);}};}
  function registerPad(node:HTMLElement,index:number){padNodes.set(index,node);return {destroy(){padNodes.delete(index);}};}
  export function showCapture(){tab='capture';}
  export function showGrid(){tab='grid';}
  export function releaseLocks(){knobLocks=false;if(powered)safe(()=>bridge.lockSteps(0,[]));}
  export function selectStep(index:number){selected=index;selection=[index];page=Math.floor(index/16);}
  export function paint(data:Float64Array){
    const at=TIMING_OFFSET,running=data[at]===1,pattern=data[at+2],step=data[at+4],queued=data[at+3];
    const text=(data[at+10]?'Count-in':running?'Playing':'Stopped')+' · quarter '+data[at+1].toFixed(2)+' · pattern '+(pattern+1)+' · step '+(step+1)+' · '+data[at+8].toFixed(1)+' BPM';if(playbackText&&playbackText.textContent!==text)playbackText.textContent=text;
    for(const [index,node] of stepNodes){const active=running&&index===step;if(node.dataset.playing!==String(active))node.dataset.playing=String(active);}
    for(const [index,node] of padNodes){const status=index===queued?'queued':index===pattern?'current':'idle';if(node.dataset.status!==status)node.dataset.status=status;}
  }
  function choose(index:number,shift:boolean){selection=shift?Array.from({length:Math.abs(index-selected)+1},(_,i)=>Math.min(index,selected)+i):[index];selected=index;if(knobLocks&&patternState)safe(()=>bridge.lockSteps(patternState!.pattern,selection));if(patternState?.entryEnabled)safe(()=>bridge.setStepEntry(index,true));}
  function edit(field:number,value:number){if(patternState)safe(()=>{bridge.beginEdit();try{for(const step of selection)bridge.editStep(patternState!.pattern,step,field,value);}finally{bridge.endEdit();}});}
  function fill(enabled:boolean){if(powered)safe(()=>bridge.fill(enabled));}
  function options(field:string):readonly string[]|undefined{return field==='division'?sequencer.divisionNames:field==='direction'?sequencer.directions:field==='scale'?Object.keys(sequencer.scales):field==='poly'?['Mono','Poly']:field==='root'?sequencer.roots:undefined;}
</script>
<section aria-labelledby="sequencer-title">
  <p class="eyebrow">TRANSPORT · SEQUENCER · ARP</p><h2 id="sequencer-title">Give it a pulse.</h2>
  <p>Load a test project, then Play. Select steps to edit; Shift-click selects a range. Step entry sends played keys to the selected step.</p>
  <fieldset class="sequence-fieldset" disabled={!powered} aria-label="Sequencer controls">
  <div class="patch-row">
    <label>Test project<select aria-label="Test project" disabled={!powered} bind:value={fixture}>{#each projects as project,index}<option value={index}>{project.name}</option>{/each}</select></label>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.loadSequence(fixture))}>Load test project</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('play'))}>Play</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('stop'))}>Stop</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('continue'))}>Continue</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('restart'))}>Restart</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('tap'))}>Tap tempo</button>
  </div>
  <p>{projects[fixture]?.description??'Test projects become available with POWER on.'}</p>
  <p><output aria-live="off" aria-label="Transport position" bind:this={playbackText}>Stopped</output></p>
  <p class="patch-description">Tempo, swing, meter, count-in and arp controls are in the Transport and Arpeggiator groups below. Clock output schedules transport and tempo edits 120 ms ahead. Internal playback without clock output starts immediately.</p>
  {#if patternState}
    <div class="patch-row" role="group" aria-label="Sequencer views">{#each [{id:'steps',label:'Steps'},{id:'grid',label:'Piano roll'},{id:'song',label:'Song'},{id:'selection',label:'Pattern selection'},{id:'capture',label:'Recording & export'}] as view}<button aria-pressed={tab===view.id} onclick={()=>tab=view.id}>{view.label}</button>{/each}</div>
    <div class="patch-row"><button aria-pressed={patternState.recording} onclick={()=>safe(()=>bridge.setRecording(!patternState!.recording,patternState!.quantize))}>Record sequence</button><label>Quantize %<EngineNumber label="Recording quantize" min={sequencer.advanced.recordQuantizeMinimum} max={sequencer.advanced.recordQuantizeMaximum} step={1} value={patternState.quantize} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setRecording(patternState!.recording,value))}/></label><button disabled={!patternState.undoCount||patternState.recording} onclick={()=>safe(()=>bridge.undo())}>Undo</button><button disabled={!patternState.redoCount||patternState.recording} onclick={()=>safe(()=>bridge.redo())}>Redo</button></div>
    {#if patternState.recording}<p role="status">Armed: Play records notes, velocity, gates and knob movements. Count-in follows the transport setting. Most recent note release sets a poly step’s shared gate.</p>{/if}
    {#if patternState.recordErrors}<p role="alert">{patternState.recordErrors} recording events exceeded the four-note or eight-lock capacity. Stop and review the take.</p>{/if}
    <div hidden={tab!=='song'}><SongPanel {bridge} {patternState} {safe}/></div>
    <div hidden={tab!=='selection'}><PatternSelection {bridge} {patternState}/></div>
    <div hidden={tab!=='capture'}><CapturePanel {bridge} {patternState}/></div>
    {#if tab==='steps'||tab==='grid'}
    <div class="pattern-pads" aria-label="Pattern slots">
      {#each patternState.filled as filled,index}<button use:registerPad={index} disabled={!powered} aria-label={'Pattern '+(index+1)+(filled?' filled':' empty')} aria-current={index===patternState.pattern?'true':undefined} onclick={()=>{releaseLocks();safe(()=>bridge.selectPattern(index,boundary));}}>{index+1} <small>{index===patternState.queued?'Queued':filled?'Filled':'Empty'}</small></button>{/each}
    </div>
    <div class="patch-row">
      <label>Switch at<select aria-label="Pattern switch boundary" bind:value={boundary}><option value={0}>Pattern end</option><option value={1}>Bar</option><option value={2}>Beat</option><option value={3}>Immediately</option></select></label>
      <label>Copy from pattern<select aria-label="Copy from pattern" bind:value={copyFrom}>{#each patternState.filled as _,i}<option value={i}>{i+1}</option>{/each}</select></label>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.copyPattern(copyFrom,patternState!.pattern))}>Copy into current</button>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.clearPattern(patternState!.pattern))}>Clear pattern</button>
    </div>
    <div class="controls sequence-settings">
      {#each settingFields as field,index}
        {@const range=sequencer.patternFields[field]}
        {@const choices=options(field)}
        <label>{sequencer.patternLabels[field]}
          {#if choices}<select aria-label={sequencer.patternLabels[field]} value={patternState.settings[index]} onchange={(e)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,Number(e.currentTarget.value)))}>{#each choices as text,i}<option value={i}>{text}</option>{/each}</select>
          {:else if range[0]===0&&range[1]===1}<input aria-label={sequencer.patternLabels[field]} type="checkbox" checked={patternState.settings[index]>.5} onchange={(e)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,Number(e.currentTarget.checked)))} />
          {:else}<EngineNumber label={sequencer.patternLabels[field]} min={range[0]} max={range[1]} step={sequencer.continuousPatternFields.includes(field as 'swing'|'gain')?.1:1} value={patternState.settings[index]} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,value))} />{/if}
        </label>
      {/each}
    </div>
    <div class="patch-row sequence-pages" aria-label="Step pages">{#each [0,1,2,3] as i}<button aria-pressed={page===i} onclick={()=>page=i}>Page {i+1}</button>{/each}
      <label class="inline-label"><input type="checkbox" aria-label="Step entry" checked={patternState.entryEnabled} onchange={(e)=>safe(()=>bridge.setStepEntry(selected,e.currentTarget.checked))} />Step entry</label>
      <button onpointerdown={()=>fill(true)} onpointerup={()=>fill(false)} onpointercancel={()=>fill(false)} onpointerleave={()=>fill(false)} onkeydown={(e)=>{if(e.code==='Space'||e.code==='Enter'){e.preventDefault();fill(true);}}} onkeyup={(e)=>{if(e.code==='Space'||e.code==='Enter'){e.preventDefault();fill(false);}}} onblur={()=>fill(false)}>Hold FILL</button>
    </div>
    <div class="patch-row">
      <button onclick={()=>safe(()=>bridge.copySteps(patternState!.pattern,Math.min(...selection),selection.length))}>Copy steps</button><button onclick={()=>safe(()=>bridge.pasteSteps(patternState!.pattern,Math.min(...selection)))}>Paste steps</button>
      <button onclick={()=>safe(()=>bridge.copySteps(patternState!.pattern,page*16,Math.min(16,patternState!.settings[0]-page*16)))}>Copy page</button><button onclick={()=>safe(()=>bridge.pasteSteps(patternState!.pattern,page*16))}>Paste page</button>
      {#each ['Clear selected','Shift left','Shift right','Reverse','Double pattern','Randomize'] as text,tool}<button onclick={()=>safe(()=>bridge.transformSteps(patternState!.pattern,tool,Math.min(...selection),selection.length,amount))}>{text}</button>{/each}
      <label>Randomize amount<input type="range" aria-label="Randomize amount" min={sequencer.advanced.mutationAmountMinimum} max={sequencer.advanced.mutationAmountMaximum} bind:value={amount}/></label>
      <label class="inline-label"><input type="checkbox" aria-label="Use panel knobs for step locks" checked={knobLocks} onchange={(event)=>{knobLocks=event.currentTarget.checked;safe(()=>bridge.lockSteps(patternState!.pattern,knobLocks?selection:[]));}}/>Use panel knobs for selected step locks</label>
    </div>
    {#if tab==='grid'}<AdvancedGrid {bridge} {patternState} {safe} {choose}/>{/if}
    <div class="step-grid" aria-label={'Pattern '+(patternState.pattern+1)+' page '+(page+1)}>
      {#each patternState.steps.slice(page*16,page*16+16) as step,index (page*16+index)}
        {@const at=page*16+index}
        <div class="step-cell" use:registerStep={at}>
          <button aria-label={'Select step '+(at+1)} aria-pressed={selection.includes(at)} onclick={(e)=>choose(at,e.shiftKey)}><span>{at+1}</span><small>{noteNames[step.notes[0]]}</small></button>
          <label class="inline-label"><input type="checkbox" aria-label={'Step '+(at+1)+' on'} checked={step.values[0]>.5} onchange={(e)=>safe(()=>bridge.editStep(patternState!.pattern,at,0,Number(e.currentTarget.checked)))} />On</label>
        </div>
      {/each}
    </div>
    {#if current}
      <h3>Step {selected+1}{selection.length>1?' · '+selection.length+' selected':''}</h3>
      <div class="controls sequence-settings">
        {#each fields as field,index}
          {@const range=sequencer.fields[field]}
          <label>{sequencer.stepLabels[field]}
            {#if field==='note'}<select aria-label="Step note and octave" value={current.values[index]} onchange={(e)=>edit(index,Number(e.currentTarget.value))}>{#each noteNames as text,note}<option value={note}>{text}</option>{/each}</select>
            {:else if field==='condition'}<select aria-label="Step condition" value={current.values[index]} onchange={(e)=>edit(index,Number(e.currentTarget.value))}>{#each sequencer.conditions as text,i}<option value={i}>{text}</option>{/each}</select>
            {:else if range[0]===0&&range[1]===1}<input aria-label={'Step '+sequencer.stepLabels[field]} type="checkbox" checked={current.values[index]>.5} onchange={(e)=>edit(index,Number(e.currentTarget.checked))} />
            {:else}<EngineNumber label={'Step '+sequencer.stepLabels[field]} min={range[0]} max={range[1]} step={field==='gate'||field==='probability'||field==='micro'?.1:1} value={current.values[index]} revision={patternState.sequence} change={(value)=>edit(index,value)} />{/if}
          </label>
        {/each}
        <label>Notes in chord<EngineNumber label="Notes in chord" min={1} max={sequencer.polyphony} step={1} value={current.count} revision={patternState.sequence} change={(value)=>safe(()=>{for(const step of selection)bridge.setStepNoteCount(patternState!.pattern,step,value);})} /></label>
        {#each current.notes.slice(1,current.count) as note,index}<label>Chord note {index+2}<select aria-label={'Chord note '+(index+2)} value={note} onchange={(e)=>safe(()=>{for(const step of selection)bridge.setStepNote(patternState!.pattern,step,index+1,Number(e.currentTarget.value));})}>{#each noteNames as text,n}<option value={n}>{text}</option>{/each}</select></label>{/each}
        {#each current.lanes as value,lane}<label>Mod lane {lane+1}<EngineNumber label={'Step mod lane '+(lane+1)} min={sequencer.laneRange[0]} max={sequencer.laneRange[1]} step="any" {value} revision={patternState.sequence} change={(next)=>safe(()=>{for(const step of selection)bridge.setStepLane(patternState!.pattern,step,lane,next);})} /></label>{/each}
      </div>
      <details class="sequence-locks"><summary>Step parameter locks</summary>
        <p>Each slot belongs to one parameter across the pattern. Assigning another parameter replaces that slot’s locks. Ordinary knob edits are saved as the base value while a running lock keeps control of the sound.</p>
        <div class="controls">
          <label>Lock slot<select aria-label="Step lock slot" bind:value={lockSlot}>{#each Array.from({length:sequencer.locks},(_,i)=>i) as i}<option value={i}>{i+1}</option>{/each}</select></label>
          <label>Parameter<select aria-label="Step lock parameter" bind:value={lockParameter}>{#each lockable as {p,i}}<option value={i}>{p.name}</option>{/each}</select></label>
        </div>
        <form class="patch-row" onsubmit={(event)=>{event.preventDefault();const value=Number(new FormData(event.currentTarget).get('value'));safe(()=>{for(const step of selection)bridge.setStepLock(patternState!.pattern,step,lockSlot,chosenLock.i,value,true);});}}>
          <label>Lock value<input name="value" aria-label="Step lock value" type="number" step="any" min={chosenLock.p.min} max={chosenLock.p.max} value={current.locked[lockSlot]&&patternState.lockParameters[lockSlot]===chosenLock.i?current.locks[lockSlot]:chosenLock.p.default} /></label>
          <button>Set step lock</button><button type="button" onclick={()=>safe(()=>{for(const step of selection)bridge.setStepLock(patternState!.pattern,step,lockSlot,chosenLock.i,chosenLock.p.default,false);})}>Clear step lock</button>
        </form>
        <p>{current.locked.map((locked,i)=>locked?parameters[patternState!.lockParameters[i]]?.name+': '+current!.locks[i]:'').filter(Boolean).join(' · ')||'No locks on this step.'}</p>
      </details>
    {/if}
    {/if}
    <div class="patch-row sequence-pages"><button disabled={!powered} onclick={()=>safe(()=>bridge.captureChord())}>Capture chord</button><p>{patternState.chord.length?'Captured intervals: '+patternState.chord.join(', '):'Hold up to six notes, Capture, then enable Chord memory.'}</p></div>
  {/if}
  </fieldset>
</section>
