<script lang="ts">
  import {onDestroy, tick} from 'svelte';
  import type {EngineBridge, SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import {parameters} from '../generated/parameters';
  import {tokens} from '../generated/tokens';
  import {TIMING_OFFSET} from '../audio/ring';
  import EngineNumber from './EngineNumber.svelte';
  import './rhythm.css';

  let {bridge, patternState, powered, values, change, safe, openEditor}:{
    bridge:EngineBridge; patternState?:SequenceState; powered:boolean; values:number[];
    change:(index:number,value:number)=>void; safe:(action:()=>void)=>void; openEditor:(selected:number,locks?:boolean)=>void
  }=$props();
  type Step=SequenceState['steps'][number];
  type Field=keyof typeof sequencer.fields;
  const fields=Object.keys(sequencer.fields);
  const settings=Object.keys(sequencer.patternFields);
  const lanes={note:'Note',velocity:'Velocity',gate:'Gate',probability:'Probability',ratchet:'Ratchet',
    micro:'Micro-timing',condition:'Condition',mod1:'Mod 1',mod2:'Mod 2',locks:'Locks'};
  const route=parameters.findIndex(p=>p.id==='seq.enabled');
  const output=parameters[route];
  const nodes=new Map<number,HTMLElement>();
  let knobLocks=$state(false), held=false, entryEnabled=$state(false);
  let page=$state(0), selected=$state(0), lane=$state<keyof typeof lanes>('note'), copy=$state<number|null>(null);
  let names=$derived(powered?bridge.getNoteNames():[]);
  let current=$derived(patternState?.steps[selected]);
  let enabled=$derived(values[route]===output.max);
  let length=$derived(patternState?.settings[settings.indexOf('length')]??0);
  let field=$derived(fields.indexOf(lane));
  let mod=$derived(lane==='mod1'?0:lane==='mod2'?1:-1);
  let range=$derived(mod>=0?sequencer.laneRange:sequencer.fields[lane as Field]);
  let pageSteps=$derived(patternState?.steps.slice(page*16,Math.min(page*16+16,length))??[]);
  // A page uses one visual pitch scale. Pitch and gate come directly from the engine snapshot.
  let pitches=$derived(pageSteps.flatMap(step=>step.values[0]?step.notes.slice(0,step.count):[]));
  let low=$derived(Math.min(...pitches)), high=$derived(Math.max(...pitches));
  function pitchPosition(note:number){return high===low?50:100*(note-low)/(high-low);}
  function fieldValue(step:Step){return mod>=0?step.lanes[mod]:step.values[field];}
  function shown(step:Step){
    if(lane==='note')return names[step.notes[0]]+(step.count>1?' +'+(step.count-1):'');
    if(lane==='condition')return sequencer.conditions[step.values[field]];
    if(lane==='locks')return step.locked.filter(Boolean).length+' LOCK';
    return fieldValue(step).toFixed(mod>=0?2:lane==='micro'?1:0);
  }
  function marker(step:Step){
    if(lane==='locks')return 100*step.locked.filter(Boolean).length/sequencer.locks;
    return 100*(fieldValue(step)-range[0])/(range[1]-range[0]);
  }

  let lastPattern=-1;
  $effect(()=>{
    entryEnabled=patternState?.entryEnabled??false;
    const pattern=patternState?.pattern??-1;
    if(!powered||pattern!==lastPattern){
      knobLocks=false;
      held=false;
      lastPattern=pattern;
      if(powered)releaseLocks();
    }
  });
  const register=(node:HTMLElement,index:number)=>{nodes.set(index,node);return{destroy:()=>nodes.delete(index)}};
  let lit:HTMLElement|undefined;
  export function paint(data:Float64Array){
    const next=data[TIMING_OFFSET]===1?nodes.get(data[TIMING_OFFSET+4]):undefined;
    if(next===lit)return;
    if(lit)lit.dataset.playing='false';
    if(next)next.dataset.playing='true';
    lit=next;
  }
  function lockSelection(){
    if(patternState&&powered)safe(()=>bridge.lockSteps(patternState!.pattern,knobLocks||held?[selected]:[]));
  }
  export function releaseLocks(){finishDrag();held=false;knobLocks=false;if(powered)safe(()=>bridge.lockSteps(0,[]));}
  function releaseHeld(){finishDrag();if(held){held=false;lockSelection();}}
  onDestroy(releaseLocks);

  function select(at:number){
    selected=at;
    page=Math.floor(at/16);
    if(knobLocks||held)lockSelection();
    if(patternState?.entryEnabled&&powered)safe(()=>bridge.setStepEntry(at,true));
  }
  function toggle(at:number,key:Field){
    if(!patternState||!powered)return;
    select(at);
    const index=fields.indexOf(key);
    safe(()=>bridge.editStep(patternState!.pattern,at,index,Number(!patternState!.steps[at].values[index])));
  }
  function clearLocks(event:MouseEvent,at:number){
    const state=patternState;
    if(!state?.steps[at].locked.some(Boolean)||!powered)return;
    event.preventDefault();
    safe(()=>{
      bridge.beginEdit();
      try{state.steps[at].locked.forEach((active,i)=>{
        if(active)bridge.setStepLock(state.pattern,at,i,state.lockParameters[i],state.steps[at].locks[i],false);
      });}finally{bridge.endEdit();}
    });
  }
  function edit(at:number,value:number){
    if(!patternState||!powered||lane==='locks')return;
    const pattern=patternState.pattern;
    const next=Math.max(range[0],Math.min(range[1],value));
    safe(()=>mod>=0?bridge.setStepLane(pattern,at,mod,next):bridge.editStep(pattern,at,field,next));
  }
  // One gesture, one Undo. The bridge owns the entire edit, including scale snapping.
  let drag:{pointer:number;step:number;y:number;start:number;last:number;editing:boolean}|undefined;
  function startDrag(event:PointerEvent,at:number){
    if(!patternState||event.button!==0||drag)return;
    (event.currentTarget as HTMLButtonElement).setPointerCapture(event.pointerId);
    held=true;
    select(at);
    const start=lane==='locks'?0:fieldValue(patternState.steps[at]);
    drag={pointer:event.pointerId,step:at,y:event.clientY,start,last:start,editing:false};
  }
  function move(event:PointerEvent){
    if(!drag||drag.pointer!==event.pointerId||lane==='locks')return;
    const dy=drag.y-event.clientY;
    if(!drag.editing&&Math.abs(dy)<parseFloat(tokens.space.xs))return;
    const step=lane==='note'?parseFloat(tokens.space.sm):lane==='condition'||lane==='ratchet'?parseFloat(tokens.space.lg):1;
    const value=drag.start+(mod>=0?dy/tokens.interaction['drag-pixels']:Math.round(dy/step));
    if(value===drag.last)return;
    if(!drag.editing){safe(()=>bridge.beginEdit());drag.editing=true;}
    drag.last=value;
    edit(drag.step,value);
  }
  function finishDrag(){if(drag?.editing&&powered)safe(()=>bridge.endEdit());drag=undefined;}
  function key(event:KeyboardEvent,at:number){
    if(!patternState||!powered||event.metaKey||event.ctrlKey||event.altKey)return;
    if(event.key==='ArrowLeft'||event.key==='ArrowRight'){
      event.preventDefault();
      const next=Math.min(sequencer.steps-1,Math.max(0,at+(event.key==='ArrowLeft'?-1:1)));
      select(next);
      void tick().then(()=>nodes.get(next)?.querySelector<HTMLButtonElement>('.step-main')?.focus());
    }else if(event.key==='ArrowUp'||event.key==='ArrowDown'){
      event.preventDefault();
      edit(at,fieldValue(patternState.steps[at])+(event.key==='ArrowUp'?1:-1)*(mod>=0?tokens.interaction.wheel:1));
    }else if(event.code==='Space'){
      event.preventDefault();
      if(!event.repeat){held=true;select(at);}
    }else if(event.key==='Delete'||event.key==='Backspace'){
      event.preventDefault();
      if(patternState.steps[at].values[0])toggle(at,'on');
    }
  }
</script>
<svelte:window onpointerup={releaseHeld} onpointercancel={releaseHeld} onblur={releaseHeld} onkeyup={(event)=>{if(event.code==='Space')releaseHeld();}}/>
<div class="rhythm compact-sequencer" class:standby={!powered} data-lane={lane}>
  <div class="compact-toolbar">
    <button class="seq-route" aria-label={output.name} title={output.description} role="switch" aria-checked={enabled} disabled={!powered}
      onclick={()=>change(route,enabled?output.min:output.max)}>SEQ {enabled?'ON':'OFF'}</button>
    <label>LANE<select aria-label="Sequencer lane" bind:value={lane}>
      {#each Object.entries(lanes) as [id,label]}<option value={id}>{label}</option>{/each}
    </select></label>
    <div class="sequence-pages">PAGE
      {#each [0,1,2,3] as at}
        <button aria-label={'Page '+(at+1)} aria-pressed={page===at} onclick={()=>select(at*16)}>{at+1}</button>
      {/each}
    </div>
    <div class="seq-tools">
      <button disabled={!powered} title="Copy pattern" onclick={()=>copy=patternState?.pattern??null}>Copy</button>
      <button disabled={!powered||copy===null} title={copy===null?'Copy a pattern first':'Paste from pattern '+(copy+1)}
        onclick={()=>safe(()=>bridge.copyPattern(copy!,patternState!.pattern))}>Paste</button>
      <button disabled={!powered} aria-label="Clear pattern" onclick={()=>safe(()=>bridge.clearPattern(patternState!.pattern))}>Clear</button>
    </div>
    <div class="flag-key" aria-hidden="true"><b>S</b> Slide <b>A</b> Accent <b>T</b> Tie</div>
    <label class="inline-label"><input type="checkbox" aria-label="Step entry" disabled={!powered} bind:checked={entryEnabled}
      onchange={(event)=>safe(()=>bridge.setStepEntry(selected,event.currentTarget.checked))}/>Step entry</label>
    <label class="inline-label"><input type="checkbox" aria-label="Lock selected step with panel knobs" disabled={!powered} checked={knobLocks}
      onchange={(event)=>{knobLocks=event.currentTarget.checked;lockSelection();}}/>Lock knobs</label>
    <button class="edit-sequence" disabled={!powered} onclick={()=>openEditor(selected)}>Step editor <svg viewBox="0 0 16 16" aria-hidden="true"><path d="M9 2h5v5M14 2 9 7M7 14H2V9m0 5 5-5"/></svg></button>
  </div>
  <div class="compact-steps" role="group" aria-label={'Pattern '+((patternState?.pattern??0)+1)+' page '+(page+1)}>
    {#each [0,1,2,3] as beat}
      <div class="beat">
        {#each [0,1,2,3].map(i=>page*16+beat*4+i) as at (at)}
          {@const step=patternState?.steps[at]}
          {@const on=(step?.values[0]??0)>.5}
          {@const locked=step?.locked.some(Boolean)}
          <div class="compact-step" use:register={at} class:selected={selected===at&&powered} class:outside={powered&&at>=length} data-on={on}>
            <button class="step-gate" aria-label={'Enable step '+(at+1)} aria-pressed={on} title={'Step '+(at+1)+(on?' on':' off')+(at>=length&&powered?' · Outside pattern length':'')}
              disabled={!powered} onclick={()=>toggle(at,'on')}><span>{String(at+1).padStart(2,'0')}</span><i></i>{#if locked}<em aria-label="Locked"></em>{/if}</button>
            <button class="step-main" disabled={!powered} aria-label={'Select step '+(at+1)} aria-pressed={selected===at}
              aria-describedby={step?'lane-summary-'+at:undefined}
              title={locked?'Right-click to clear locks':lane==='locks'?'Hold and move a knob to lock a value':'Drag up or down to edit · Arrow keys move and adjust'}
              onpointerdown={(event)=>startDrag(event,at)} onpointermove={move} onlostpointercapture={releaseHeld}
              onkeydown={(event)=>key(event,at)} oncontextmenu={(event)=>clearLocks(event,at)} onclick={()=>select(at)}>
              {#if step&&powered}
                <span class="lane-display" aria-hidden="true">
                  {#if lane==='note'}
                    {#if on&&at<length}
                      {#each step.notes.slice(0,step.count) as note}
                        <i class="pitch-mark" style:bottom={pitchPosition(note)+'%'} style:width={step.values[fields.indexOf('tie')]?'100%':step.values[fields.indexOf('gate')]+'%'}></i>
                      {/each}
                    {/if}
                  {:else}
                    <i class="data-mark" style:height={marker(step)+'%'}></i>
                  {/if}
                </span>
                <span class="lane-value" id={'lane-summary-'+at}>{shown(step)}<i class="sr-only">{on?' enabled':' disabled'}{locked?', parameter locks applied':''}</i></span>
              {:else}<span class="lane-display" aria-hidden="true"></span>{/if}
            </button>
            <div class="step-flags">
              {#each ['slide','accent','tie'] as flag}
                {@const index=fields.indexOf(flag)}
                <button disabled={!powered} title={sequencer.stepLabels[flag as Field]} aria-label={'Step '+(at+1)+' '+flag}
                  aria-pressed={(step?.values[index]??0)>.5} onclick={()=>toggle(at,flag as Field)}>{flag[0].toUpperCase()}</button>
              {/each}
            </div>
          </div>
        {/each}
      </div>
    {/each}
  </div>
  <div class="compact-settings">
    {#if patternState&&powered}
      <label>ON<input type="checkbox" aria-label={'Step '+(selected+1)+' on'} checked={current!.values[0]>.5} onchange={()=>toggle(selected,'on')}/></label>
      <label>Step {selected+1}
        {#if lane==='note'}<select aria-label="Step note and octave" value={current!.values[field]} onchange={(event)=>edit(selected,Number(event.currentTarget.value))}>
          {#each names as name,n}<option value={n}>{name}</option>{/each}
        </select>
        {:else if lane==='condition'}<select aria-label="Step condition" value={current!.values[field]} onchange={(event)=>edit(selected,Number(event.currentTarget.value))}>
          {#each sequencer.conditions as condition,n}<option value={n}>{condition}</option>{/each}
        </select>
        {:else if lane==='locks'}<button aria-label="Edit locks" onclick={()=>openEditor(selected,true)}>Edit locks</button>
        {:else}<EngineNumber label={mod>=0?'Step mod lane '+(mod+1):'Step '+sequencer.stepLabels[lane as Field]} min={range[0]} max={range[1]} step="any"
          value={fieldValue(current!)} revision={patternState.sequence} change={(value)=>edit(selected,value)}/>{/if}
      </label>
      {#each ['length','division','direction','scale','root','poly'] as setting}
        {@const index=settings.indexOf(setting)}
        {@const label=sequencer.patternLabels[setting as keyof typeof sequencer.patternLabels]}
        <label>{label}
          {#if setting==='length'}<EngineNumber step={1} label={label} min={sequencer.patternFields.length[0]} max={sequencer.patternFields.length[1]} value={patternState.settings[index]}
            revision={patternState.sequence} change={(value)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,value))}/>
          {:else}{@const options=setting==='division'?sequencer.divisionNames:setting==='direction'?sequencer.directions:setting==='scale'?Object.keys(sequencer.scales):setting==='root'?sequencer.roots:['Mono','Poly']}
            <select aria-label={label} value={patternState.settings[index]} onchange={(event)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,Number(event.currentTarget.value)))}>
              {#each options as option,i}<option value={i}>{option}</option>{/each}
            </select>{/if}
        </label>
      {/each}
      <label>{sequencer.patternLabels.swingOverride}<input type="checkbox" aria-label={sequencer.patternLabels.swingOverride}
        checked={patternState.settings[settings.indexOf('swingOverride')]>.5} onchange={(event)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,settings.indexOf('swingOverride'),Number(event.currentTarget.checked)))}/></label>
      <label>{sequencer.patternLabels.swing}<EngineNumber step={.1} label={sequencer.patternLabels.swing} min={sequencer.patternFields.swing[0]} max={sequencer.patternFields.swing[1]}
        disabled={!patternState.settings[settings.indexOf('swingOverride')]} value={patternState.settings[settings.indexOf('swing')]} revision={patternState.sequence}
        change={(value)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,settings.indexOf('swing'),value))}/></label>
      <p>{selected>=length?'Outside the loop. Increase pattern length to include step '+(selected+1)+'.':!enabled?'Turn SEQ on to hear the pattern during playback.':lane==='locks'?'Move a knob while holding a step. Right-click to clear locks.':'Click a number to toggle a step. Drag a value up or down.'}</p>
    {:else}
      <p class="power-tip"><b>Turn POWER on to edit.</b> Click a step number to place a note. Drag the value below it to change pitch.</p>
    {/if}
  </div>
</div>
