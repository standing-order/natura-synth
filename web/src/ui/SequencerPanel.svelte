<script lang="ts">
  import {tick} from 'svelte';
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
  let tab=$state('steps'),amount=$state<number>(sequencer.advanced.mutationAmountInitial);
  let page=$state(0),selected=$state(0),selection=$state<number[]>([0]),boundary=$state(0),fixture=$state(0),copyFrom=$state(0),lockSlot=$state(0),lockParameter=$state(0);
  let playbackText=$state<HTMLOutputElement>();const stepNodes=new Map<number,HTMLElement>(),padNodes=new Map<number,HTMLElement>();
  let expandedGrid=$state<{paint(data:Float64Array):void}>();
  const fields=Object.keys(sequencer.fields) as (keyof typeof sequencer.fields)[];
  const settingFields=Object.keys(sequencer.patternFields) as (keyof typeof sequencer.patternFields)[];
  let current=$derived(patternState?.steps[selected]);
  let length=$derived(patternState?.settings[settingFields.indexOf('length')]??0);
  let pastEnd=$derived(Math.max(...selection)>=length);
  let anchor=0;
  let locksPanel=$state<HTMLDetailsElement>();
  let editor:HTMLElement;
  function go(view:string){
    tab=view;
    editor.closest('dialog')?.scrollTo(0,0);
  }
  let entryEnabled=$state(false);
  $effect(()=>{entryEnabled=patternState?.entryEnabled??false;});
  let projects=$derived(powered?bridge.getSequenceFixtures():[]);
  let noteNames=$derived(powered?bridge.getNoteNames():[]);
  const lockable=parameters.map((p,i)=>({p,i})).filter(({p})=>p.automatable);
  let chosenLock=$derived(lockable.find(x=>x.i===lockParameter)??lockable[0]);
  function registerStep(node:HTMLElement,index:number){stepNodes.set(index,node);return {destroy(){stepNodes.delete(index);}};}
  function registerPad(node:HTMLElement,index:number){padNodes.set(index,node);return {destroy(){padNodes.delete(index);}};}
  export function showCapture(){go('capture');}
  export function showGrid(){go('grid');}
  export function releaseLocks(){if(powered)safe(()=>bridge.lockSteps(0,[]));}
  export function selectStep(index:number,locks=false){
    go('steps');
    anchor=selected=index;
    selection=[index];
    page=Math.floor(index/16);
    if(locks)void tick().then(openLocks);
  }
  function openLocks(){
    if(!locksPanel)return;
    const slot=current?.locked.indexOf(true)??-1;
    if(slot!==-1&&patternState){lockSlot=slot;lockParameter=patternState.lockParameters[slot];}
    locksPanel.open=true;
    locksPanel.querySelector('select')?.focus();
  }
  export function paint(data:Float64Array){
    expandedGrid?.paint(data);
    const at=TIMING_OFFSET,running=data[at]===1,pattern=data[at+2],step=data[at+4],queued=data[at+3];
    const text=(data[at+10]?'Count-in':running?'Playing':'Stopped')+' · quarter '+data[at+1].toFixed(2)+' · pattern '+(pattern+1)+' · step '+(step+1)+' · '+data[at+8].toFixed(1)+' BPM';if(playbackText&&playbackText.textContent!==text)playbackText.textContent=text;
    for(const [index,node] of stepNodes){const active=running&&index===step;if(node.dataset.playing!==String(active))node.dataset.playing=String(active);}
    for(const [index,node] of padNodes){const status=index===queued?'queued':index===pattern?'current':'idle';if(node.dataset.status!==status)node.dataset.status=status;}
  }
  function choose(index:number,shift:boolean){
    if(!shift)anchor=index;
    selection=Array.from({length:Math.abs(index-anchor)+1},(_,i)=>Math.min(index,anchor)+i);
    page=Math.floor(index/16);
    selected=index;
    if(patternState?.entryEnabled)safe(()=>bridge.setStepEntry(index,true));
  }
  function stepKey(event:KeyboardEvent,index:number){
    if(event.key!=='ArrowLeft'&&event.key!=='ArrowRight')return;
    event.preventDefault();
    const next=Math.max(0,Math.min(sequencer.steps-1,index+(event.key==='ArrowLeft'?-1:1)));
    choose(next,event.shiftKey);
    void tick().then(()=>stepNodes.get(next)?.querySelector('button')?.focus());
  }
  function editGridStep(index:number,shift:boolean,locks=false){
    choose(index,shift);
    go('steps');
    void tick().then(()=>{
      if(locks)openLocks();
      else stepNodes.get(index)?.querySelector('button')?.focus();
    });
  }
  function editSelection(apply:(pattern:number,step:number)=>void){
    const pattern=patternState?.pattern;
    if(pattern===undefined)return;
    safe(()=>{
      bridge.beginEdit();
      try{for(const at of selection)apply(pattern,at);}
      finally{bridge.endEdit();}
    });
  }
  function edit(field:number,value:number){editSelection((pattern,at)=>bridge.editStep(pattern,at,field,value));}
  function fill(enabled:boolean){if(powered)safe(()=>bridge.fill(enabled));}
  function options(field:string):readonly string[]|undefined{return field==='division'?sequencer.divisionNames:field==='direction'?sequencer.directions:field==='scale'?Object.keys(sequencer.scales):field==='poly'?['Mono','Poly']:field==='root'?sequencer.roots:undefined;}
</script>
<section class="rhythm-editor" bind:this={editor} aria-label="Sequencer workspace">
  <fieldset class="sequence-fieldset" disabled={!powered} aria-label="Sequencer controls">
  {#if patternState}
  <div class="rhythm-nav">
    <div class="editor-toolbar">
      <div class="editor-transport">
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('play'))}>Play</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('stop'))}>Stop</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('continue'))}>Continue</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('restart'))}>Restart</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('tap'))}>Tap tempo</button>
      </div>
      <output aria-live="off" aria-label="Transport position" bind:this={playbackText}>Stopped</output>
    </div>
    <div class="editor-toolbar">
    <div class="patch-row view-tabs" role="group" aria-label="Sequencer views">{#each [{id:'steps',label:'Steps'},{id:'grid',label:'Piano roll'},{id:'song',label:'Song'},{id:'selection',label:'Pattern selection'},{id:'capture',label:'Recording & export'}] as view}<button aria-pressed={tab===view.id} onclick={()=>go(view.id)}>{view.label}</button>{/each}</div>
    <div class="record-tools"><button class="record" aria-pressed={patternState.recording} onclick={()=>safe(()=>bridge.setRecording(!patternState!.recording,patternState!.quantize))}>Record sequence</button><label>Quantize %<EngineNumber label="Recording quantize" min={sequencer.advanced.recordQuantizeMinimum} max={sequencer.advanced.recordQuantizeMaximum} step={1} value={patternState.quantize} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setRecording(patternState!.recording,value))}/></label><button disabled={!patternState.undoCount||patternState.recording} onclick={()=>safe(()=>bridge.undo())}>Undo</button><button disabled={!patternState.redoCount||patternState.recording} onclick={()=>safe(()=>bridge.redo())}>Redo</button></div>
    </div>
  </div>
    {#if patternState.recording}<p role="status">Armed: Play records notes, velocity, gates and knob movements. Count-in follows the transport setting. Most recent note release sets a poly step’s shared gate.</p>{/if}
    {#if patternState.recordErrors}<p role="alert">{patternState.recordErrors} recording events exceeded the four-note or eight-lock capacity. Stop and review the take.</p>{/if}
    <div hidden={tab!=='song'}><SongPanel {bridge} {patternState} {safe}/></div>
    <div hidden={tab!=='selection'}><PatternSelection {bridge} {patternState}/></div>
    <div hidden={tab!=='capture'}><CapturePanel {bridge} {patternState}/></div>
    {#if tab==='steps'||tab==='grid'}
      <div class="pattern-selector"><h3>Pattern</h3>
    <div class="pattern-pads" aria-label="Pattern slots">
      {#each patternState.filled as filled,index}<button use:registerPad={index} disabled={!powered} aria-label={'Pattern '+(index+1)+(filled?' filled':' empty')} aria-current={index===patternState.pattern?'true':undefined} onclick={()=>{releaseLocks();safe(()=>bridge.selectPattern(index,boundary));}}>{index+1} <span class="pad-light" data-filled={filled} aria-hidden="true"></span></button>{/each}
    </div>
      </div>
    {#if tab==='grid'}
      <AdvancedGrid {bridge} {patternState} {safe} choose={editGridStep} bind:this={expandedGrid}/>
    {:else}
    <div class="patch-row sequence-pages" aria-label="Step pages">{#each [0,1,2,3] as i}<button aria-pressed={page===i} onclick={(e)=>choose(i*16,e.shiftKey)}>Page {i+1}</button>{/each}
      <p>Shift-click for a range. Use ← and → to move.</p>
      <label class="inline-label"><input type="checkbox" aria-label="Step entry" bind:checked={entryEnabled} onchange={(e)=>safe(()=>bridge.setStepEntry(selected,e.currentTarget.checked))} />Step entry</label>
      <button onpointerdown={()=>fill(true)} onpointerup={()=>fill(false)} onpointercancel={()=>fill(false)} onpointerleave={()=>fill(false)} onkeydown={(e)=>{if(e.code==='Space'||e.code==='Enter'){e.preventDefault();fill(true);}}} onkeyup={(e)=>{if(e.code==='Space'||e.code==='Enter'){e.preventDefault();fill(false);}}} onblur={()=>fill(false)}>Hold FILL</button>
    </div>
    <div class="step-grid" aria-label={'Pattern '+(patternState.pattern+1)+' page '+(page+1)}>
      {#each patternState.steps.slice(page*16,page*16+16) as step,index (page*16+index)}
        {@const at=page*16+index}
        <div class="step-cell" use:registerStep={at} class:outside={at>=length} data-on={step.values[0]>.5}>
          <i class="velocity" aria-hidden="true" style:width={(100*step.values[fields.indexOf('velocity')]/sequencer.fields.velocity[1])+'%'}></i>
          <button aria-label={'Select step '+(at+1)} aria-pressed={selection.includes(at)} onkeydown={(e)=>stepKey(e,at)} onclick={(e)=>choose(at,e.shiftKey)}><span>{String(at+1).padStart(2,'0')}{step.locked.some(Boolean)?' ◆':''}</span><small>{noteNames[step.notes[0]]}</small></button>
          <label class="inline-label"><input type="checkbox" aria-label={'Step '+(at+1)+' on'} checked={step.values[0]>.5} onchange={(e)=>safe(()=>bridge.editStep(patternState!.pattern,at,0,Number(e.currentTarget.checked)))} />On</label>
        </div>
      {/each}
    </div>
    {#if current}
      <h3 class="inspector-title">Step {selected+1}{selection.length>1?' · '+selection.length+' selected':''}
        {#if pastEnd}<small>Outside the loop. Increase pattern length to include these steps.</small>{/if}
      </h3>
      <div class="controls sequence-settings step-fields">
        {#each fields as field,index}
          {@const range=sequencer.fields[field]}
          <label>{sequencer.stepLabels[field]}
            {#if field==='note'}<select aria-label="Step note and octave" value={current.values[index]} onchange={(e)=>edit(index,Number(e.currentTarget.value))}>{#each noteNames as text,note}<option value={note}>{text}</option>{/each}</select>
            {:else if field==='condition'}<select aria-label="Step condition" value={current.values[index]} onchange={(e)=>edit(index,Number(e.currentTarget.value))}>{#each sequencer.conditions as text,i}<option value={i}>{text}</option>{/each}</select>
            {:else if range[0]===0&&range[1]===1}<input aria-label={'Step '+sequencer.stepLabels[field]} type="checkbox" checked={current.values[index]>.5} onchange={(e)=>edit(index,Number(e.currentTarget.checked))} />
            {:else}<EngineNumber label={'Step '+sequencer.stepLabels[field]} min={range[0]} max={range[1]} step={field==='gate'||field==='probability'||field==='micro'?.1:1} value={current.values[index]} revision={patternState.sequence} change={(value)=>edit(index,value)} />{/if}
          </label>
        {/each}
        <label>Notes in chord<EngineNumber label="Notes in chord" min={1} max={sequencer.polyphony} step={1} value={current.count} revision={patternState.sequence} change={(value)=>editSelection((pattern,at)=>bridge.setStepNoteCount(pattern,at,value))} /></label>
        {#each current.notes.slice(1,current.count) as note,index}<label>Chord note {index+2}<select aria-label={'Chord note '+(index+2)} value={note} onchange={(e)=>editSelection((pattern,at)=>bridge.setStepNote(pattern,at,index+1,Number(e.currentTarget.value)))}>{#each noteNames as text,n}<option value={n}>{text}</option>{/each}</select></label>{/each}
        {#each current.lanes as value,lane}<label>Mod lane {lane+1}<EngineNumber label={'Step mod lane '+(lane+1)} min={sequencer.laneRange[0]} max={sequencer.laneRange[1]} step="any" {value} revision={patternState.sequence} change={(next)=>editSelection((pattern,at)=>bridge.setStepLane(pattern,at,lane,next))} /></label>{/each}
      </div>
      <details class="sequence-locks" bind:this={locksPanel}><summary>Step parameter locks</summary>
        <p>A slot controls one parameter across the pattern. Reassigning it replaces all locks in that slot.</p>
        <div class="controls">
          <label>Lock slot<select aria-label="Step lock slot" bind:value={lockSlot}>{#each Array.from({length:sequencer.locks},(_,i)=>i) as i}<option value={i}>{i+1} · {parameters[patternState.lockParameters[i]]?.name??'Empty'}</option>{/each}</select></label>
          <label>Parameter<select aria-label="Step lock parameter" bind:value={lockParameter}>{#each lockable as {p,i}}<option value={i}>{p.name}</option>{/each}</select></label>
        </div>
        <form class="patch-row" onsubmit={(event)=>{event.preventDefault();const value=Number(new FormData(event.currentTarget).get('value'));editSelection((pattern,at)=>bridge.setStepLock(pattern,at,lockSlot,chosenLock.i,value,true));}}>
          <label>Lock value<input name="value" aria-label="Step lock value" type="number" step="any" min={chosenLock.p.min} max={chosenLock.p.max} value={current.locked[lockSlot]&&patternState.lockParameters[lockSlot]===chosenLock.i?current.locks[lockSlot]:chosenLock.p.default} /></label>
          <button>Set step lock</button><button type="button" onclick={()=>editSelection((pattern,at)=>bridge.setStepLock(pattern,at,lockSlot,chosenLock.i,chosenLock.p.default,false))}>Clear step lock</button>
        </form>
        <p>{current.locked.map((locked,i)=>locked?parameters[patternState!.lockParameters[i]]?.name+': '+current!.locks[i]:'').filter(Boolean).join(' · ')||'No locks on this step.'}</p>
      </details>
    {/if}
    <div class="patch-row edit-tools">
      <button disabled={pastEnd} onclick={()=>safe(()=>bridge.copySteps(patternState!.pattern,Math.min(...selection),selection.length))}>Copy steps</button><button disabled={pastEnd} onclick={()=>safe(()=>bridge.pasteSteps(patternState!.pattern,Math.min(...selection)))}>Paste steps</button>
      <button disabled={page*16>=length} onclick={()=>safe(()=>bridge.copySteps(patternState!.pattern,page*16,Math.min(16,patternState!.settings[0]-page*16)))}>Copy page</button><button disabled={page*16>=length} onclick={()=>safe(()=>bridge.pasteSteps(patternState!.pattern,page*16))}>Paste page</button>
      {#each ['Clear selected','Shift left','Shift right','Reverse','Double pattern','Randomize'] as text,tool}<button disabled={pastEnd||(tool===4&&length*2>sequencer.steps)} onclick={()=>safe(()=>bridge.transformSteps(patternState!.pattern,tool,Math.min(...selection),selection.length,amount))}>{text}</button>{/each}
      <label>Randomize · {amount}%<input type="range" aria-label="Randomize amount" min={sequencer.advanced.mutationAmountMinimum} max={sequencer.advanced.mutationAmountMaximum} bind:value={amount}/></label>

    </div>
    {/if}
    <h3 class="inspector-title">Pattern {patternState.pattern+1}</h3>
    <div class="patch-row pattern-tools">
      <label>Switch at<select aria-label="Pattern switch boundary" bind:value={boundary}><option value={0}>Pattern end</option><option value={1}>Bar</option><option value={2}>Beat</option><option value={3}>Immediately</option></select></label>
      <label>Copy from pattern<select aria-label="Copy from pattern" bind:value={copyFrom}>{#each patternState.filled as _,i}<option value={i}>{i+1}</option>{/each}</select></label>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.copyPattern(copyFrom,patternState!.pattern))}>Copy into current</button>
      <button disabled={!powered} onclick={()=>safe(()=>bridge.clearPattern(patternState!.pattern))}>Clear pattern</button>
    </div>
    <div class="controls sequence-settings pattern-fields">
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
    <div class="patch-row sequence-pages"><button disabled={!powered} onclick={()=>safe(()=>bridge.captureChord())}>Capture chord</button><p>{patternState.chord.length?'Captured intervals: '+patternState.chord.join(', '):'Hold up to six notes, Capture, then enable Chord memory.'}</p></div>
    {/if}
    {#if tab==='steps'}<div class="patch-row studies">
    <label>Test project<select aria-label="Test project" disabled={!powered} bind:value={fixture}>{#each projects as project,index}<option value={index}>{project.name}</option>{/each}</select></label>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.loadSequence(fixture))}>Load test project</button>
      <p>{projects[fixture]?.description}</p>
    </div>{/if}
  {:else}
    <p>Turn POWER on to edit patterns.</p>
  {/if}
  </fieldset>
</section>
