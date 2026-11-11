<script lang="ts">
  import {onDestroy} from 'svelte';
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import {TIMING_OFFSET} from '../audio/ring';
  import EngineNumber from './EngineNumber.svelte';
  let {bridge,patternState,powered,safe,openEditor}:{bridge:EngineBridge;patternState?:SequenceState;powered:boolean;safe:(action:()=>void)=>void;openEditor:(selected:number)=>void}=$props();
  let knobLocks=$state(false),held=false;
  let page=$state(0),selected=$state(0),lane=$state('note'),copy=$state<number|null>(null);
  const nodes=new Map<number,HTMLElement>();const fields=Object.keys(sequencer.fields);
  const lanes=['note','velocity','gate','probability','ratchet','micro','condition','mod1','mod2','locks'];
  let names=$derived(powered?bridge.getNoteNames():[]);
  let current=$derived(patternState?.steps[selected]);let field=$derived(fields.indexOf(lane));
  let entryEnabled=$state(false);
  $effect(()=>{entryEnabled=patternState?.entryEnabled??false;});
  const register=(node:HTMLElement,index:number)=>{nodes.set(index,node);return{destroy:()=>nodes.delete(index)}};
  export function paint(data:Float64Array){for(const [index,node] of nodes){const playing=data[TIMING_OFFSET]===1&&data[TIMING_OFFSET+4]===index;const text=String(playing);if(node.dataset.playing!==text)node.dataset.playing=text;}}
  export function releaseLocks(){held=false;knobLocks=false;if(powered)safe(()=>bridge.lockSteps(0,[]));}
  function releaseHeld(){if(held){held=false;if(powered)safe(()=>bridge.lockSteps(patternState?.pattern??0,knobLocks?[selected]:[]));}}
  function holdStep(step:number){selected=step;held=true;if(patternState)safe(()=>bridge.lockSteps(patternState!.pattern,[step]));}
  let lastPattern=-1;
  $effect(()=>{const pattern=patternState?.pattern??-1;if(!powered||pattern!==lastPattern){knobLocks=false;held=false;}lastPattern=pattern;});
  onDestroy(()=>{if(powered)safe(()=>bridge.lockSteps(0,[]));});
  function shown(step:NonNullable<SequenceState['steps'][number]>){if(lane==='note')return names[step.notes[0]];if(lane==='condition')return sequencer.conditions[step.values[field]];if(lane==='mod1'||lane==='mod2')return step.lanes[lane==='mod1'?0:1].toFixed(2);if(lane==='locks')return step.locked.filter(Boolean).length+' LOCK';return step.values[field]?.toFixed(lane==='micro'?1:0);}
  function height(step:SequenceState['steps'][number]){if(field<0)return 0;const range=Object.values(sequencer.fields)[field];return Math.max(0,Math.min(1,(step.values[field]-range[0])/(range[1]-range[0])))*100;}
</script>
<svelte:window onpointerup={releaseHeld} onpointercancel={releaseHeld} onkeyup={(event)=>{if(event.code==='Space')releaseHeld();}}/>
<div class="compact-sequencer">
  <div class="compact-toolbar"><label>LANE<select aria-label="Sequencer lane" bind:value={lane}>{#each lanes as id}<option value={id}>{id.toUpperCase()}</option>{/each}</select></label>
    <div class="sequence-pages">{#each [0,1,2,3] as at}<button aria-pressed={page===at} onclick={()=>page=at}>Page {at+1}</button>{/each}</div>
    <button disabled={!powered} onclick={()=>copy=patternState?.pattern??null}>Copy</button><button disabled={!powered||copy===null} onclick={()=>safe(()=>bridge.copyPattern(copy!,patternState!.pattern))}>Paste</button><button disabled={!powered} onclick={()=>safe(()=>bridge.clearPattern(patternState!.pattern))}>Clear pattern</button>
    <label class="inline-label"><input type="checkbox" aria-label="Step entry" disabled={!powered} bind:checked={entryEnabled} onchange={(event)=>safe(()=>bridge.setStepEntry(selected,event.currentTarget.checked))}/>STEP ENTRY</label>
    <label class="inline-label"><input type="checkbox" aria-label="Lock selected step with panel knobs" disabled={!powered} checked={knobLocks} onchange={(event)=>{knobLocks=event.currentTarget.checked;safe(()=>bridge.lockSteps(patternState!.pattern,knobLocks?[selected]:[]));}}/>LOCK KNOBS</label>
    <button onclick={()=>openEditor(selected)}>Step editor</button>
  </div>
  <div class="compact-steps" role="group" aria-label={'Pattern '+((patternState?.pattern??0)+1)+' page '+(page+1)}>
    {#each Array.from({length:16},(_,i)=>page*16+i) as at (at)}
      {@const step=patternState?.steps[at]}
      <div class="compact-step" use:register={at} class:selected={selected===at} data-on={(step?.values[0]??0)>.5}>
        <button class="step-main" disabled={!powered} aria-label={'Select step '+(at+1)} aria-pressed={selected===at} onpointerdown={(event)=>{event.currentTarget.setPointerCapture(event.pointerId);holdStep(at);}} onlostpointercapture={releaseHeld} onkeydown={(event)=>{if(event.code==='Space'){event.preventDefault();holdStep(at);}}} onclick={()=>{selected=at;if(knobLocks)safe(()=>bridge.lockSteps(patternState!.pattern,[at]));if(patternState?.entryEnabled)safe(()=>bridge.setStepEntry(at,true));}}>
          <i class="lane-bar" style={'--lane-height:'+(step?height(step):0)+'%'}></i><b>{at+1}</b><span>{step?shown(step):'—'}</span>
        </button>
        <div class="step-flags">{#each ['slide','accent','tie'] as flag}{@const index=fields.indexOf(flag)}<button disabled={!powered} aria-label={'Step '+(at+1)+' '+flag} aria-pressed={(step?.values[index]??0)>.5} onclick={()=>safe(()=>bridge.editStep(patternState!.pattern,at,index,(step?.values[index]??0)>.5?0:1))}>{flag[0].toUpperCase()}</button>{/each}</div>
      </div>
    {/each}
  </div>
  <div class="compact-settings">
    {#if patternState}
      <label>ON<input type="checkbox" aria-label={'Step '+(selected+1)+' on'} checked={current!.values[0]>.5} onchange={(event)=>safe(()=>bridge.editStep(patternState!.pattern,selected,0,Number(event.currentTarget.checked)))}/></label>
      {#if lane==='note'}<label>STEP {selected+1}<select aria-label="Step note and octave" value={current!.values[fields.indexOf('note')]} onchange={(event)=>safe(()=>bridge.editStep(patternState!.pattern,selected,fields.indexOf('note'),Number(event.currentTarget.value)))}>{#each names as name,n}<option value={n}>{name}</option>{/each}</select></label>
      {:else if field>=0&&lane!=='condition'}{@const range=Object.values(sequencer.fields)[field]}<label>STEP {selected+1}<EngineNumber label={'Step '+sequencer.stepLabels[lane as keyof typeof sequencer.stepLabels]} min={range[0]} max={range[1]} step="any" value={current!.values[field]} revision={patternState.sequence} change={(value)=>safe(()=>bridge.editStep(patternState!.pattern,selected,field,value))}/></label>{/if}
      {#each ['length','division','direction','scale','root','poly'] as setting}
        {@const index=Object.keys(sequencer.patternFields).indexOf(setting)}
        <label>{sequencer.patternLabels[setting as keyof typeof sequencer.patternLabels]}
          {#if setting==='length'}<EngineNumber step={1} label="Pattern length" min={sequencer.patternFields.length[0]} max={sequencer.patternFields.length[1]} value={patternState.settings[index]} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,value))}/>
          {:else}{@const options=setting==='division'?sequencer.divisionNames:setting==='direction'?sequencer.directions:setting==='scale'?Object.keys(sequencer.scales):setting==='root'?sequencer.roots:['Mono','Poly']}<select aria-label={sequencer.patternLabels[setting as keyof typeof sequencer.patternLabels]} value={patternState.settings[index]} onchange={(event)=>safe(()=>bridge.setPatternSetting(patternState!.pattern,index,Number(event.currentTarget.value)))}>{#each options as option,i}<option value={i}>{option}</option>{/each}</select>{/if}
        </label>
      {/each}
    {:else}<p>Flip POWER to edit the sequencer. S · SLIDE / A · ACCENT / T · TIE</p>{/if}
  </div>
</div>
