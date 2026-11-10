<script lang="ts">
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import {TIMING_OFFSET} from '../audio/ring';
  let {bridge,patternState,safe,choose}:{bridge:EngineBridge;patternState:SequenceState;safe:(action:()=>void)=>void;choose:(step:number,shift:boolean)=>void}=$props();
  let bottom=$state(48),painting=false,paintOn=true;
  let playhead:HTMLDivElement;let lastStep=-1,lastRunning=false;
  export function paint(data:Float64Array){const step=data[TIMING_OFFSET+4],running=data[TIMING_OFFSET]===1;if(!playhead)return;if(step!==lastStep){playhead.style.setProperty('--playhead-step',String(step));lastStep=step;}if(running!==lastRunning){playhead.hidden=!running;lastRunning=running;}}
  const fields=Object.keys(sequencer.fields) as (keyof typeof sequencer.fields)[];
  let notes=$derived(bridge.getNoteNames().map((name,note)=>({name,note})).slice(bottom,Math.min(128,bottom+24)).reverse());
  let length=$derived(patternState.settings[Object.keys(sequencer.patternFields).indexOf('length')]);
  function finish(){if(painting){painting=false;safe(()=>bridge.endEdit());}}
  function has(step:number,note:number){return patternState.steps[step].values[0]>.5&&patternState.steps[step].notes.slice(0,patternState.steps[step].count).includes(note);}
  function draw(step:number,note:number){safe(()=>bridge.gridNote(patternState.pattern,step,note,paintOn));}
</script>
<svelte:window onpointerup={finish} onpointercancel={finish} onblur={finish}/>
<div class="patch-row"><label>Keyboard range<select aria-label="Grid keyboard range" bind:value={bottom}>{#each Array.from({length:10},(_,i)=>i*12) as at}<option value={at}>{bridge.getNoteNames()[at]} and above</option>{/each}</select></label><p>Drag to draw or erase. Use the step editor for exact values. Poly mode permits four notes per step.</p></div>
<div class="expanded-scroll" role="region" aria-label="64-step piano roll and lanes">
  <div class="expanded-grid">
    <div class="grid-playhead" aria-hidden="true" hidden bind:this={playhead}></div>
    <div class="grid-row"><strong>STEP</strong>{#each patternState.steps as _,step}<button disabled={step>=length} onclick={(event)=>choose(step,event.shiftKey)} aria-label={'Edit grid step '+(step+1)}>{step+1}</button>{/each}</div>
    {#each notes as {name,note}}
      <div class="grid-row note-row" class:root={note%12===0}><strong>{name}</strong>{#each patternState.steps as _,step}
        <button disabled={step>=length} aria-label={'Step '+(step+1)+' '+name} aria-pressed={has(step,note)}
          onpointerdown={(event)=>{if(event.button!==0)return;event.preventDefault();painting=true;paintOn=!has(step,note);safe(()=>bridge.beginEdit());draw(step,note);}}
          onpointerenter={()=>{if(painting)draw(step,note);}}
          onclick={(event)=>{if(event.detail===0)safe(()=>bridge.gridNote(patternState.pattern,step,note,!has(step,note)));}}></button>
      {/each}</div>
    {/each}
    {#each ['velocity','gate','probability','ratchet','micro'] as field}
      {@const key=field as keyof typeof sequencer.fields}{@const range=sequencer.fields[key]}{@const at=fields.indexOf(key)}
      <div class="grid-row data-row"><strong>{sequencer.stepLabels[key]}</strong>{#each patternState.steps as step,index}<input disabled={index>=length} type="range" aria-label={'Grid step '+(index+1)+' '+field} min={range[0]} max={range[1]} step={sequencer.continuousFields.includes(key as 'gate'|'probability'|'micro')?.1:1} value={step.values[at]} onchange={(event)=>safe(()=>bridge.editStep(patternState.pattern,index,at,Number(event.currentTarget.value)))}/>{/each}</div>
    {/each}
    {#each [0,1] as lane}<div class="grid-row data-row"><strong>Mod {lane+1}</strong>{#each patternState.steps as step,index}<input disabled={index>=length} type="range" aria-label={'Grid step '+(index+1)+' mod '+(lane+1)} min={sequencer.laneRange[0]} max={sequencer.laneRange[1]} step="any" value={step.lanes[lane]} onchange={(event)=>safe(()=>bridge.setStepLane(patternState.pattern,index,lane,Number(event.currentTarget.value)))}/>{/each}</div>{/each}
    <div class="grid-row data-row"><strong>Locks</strong>{#each patternState.steps as step,index}<button class:locked={step.locked.some(Boolean)} disabled={index>=length} aria-label={'Edit locks for step '+(index+1)} onclick={(event)=>choose(index,event.shiftKey)}>{step.locked.filter(Boolean).length||'·'}</button>{/each}</div>
  </div>
</div>
<style>
  .expanded-scroll{overflow:auto;max-width:100%;border:var(--size-rule) solid var(--color-line);padding:var(--space-sm)}
  .expanded-grid{position:relative;display:grid;gap:var(--size-rule);width:max-content}
  .grid-playhead{position:absolute;inset-block:0;left:calc(var(--size-deck-control-min) + var(--size-rule) + var(--playhead-step,0) * (var(--size-hit) + var(--size-rule)));width:var(--size-hit);border-inline:var(--size-focus) solid var(--color-time);pointer-events:none;z-index:2}
  .grid-row{display:grid;grid-template-columns:var(--size-deck-control-min) repeat(64,var(--size-hit));gap:var(--size-rule);align-items:center}
  .grid-row strong{position:sticky;left:0;background:var(--color-panel);font:var(--size-legend) var(--font-mono);z-index:1}
  .grid-row button{min-width:0;min-height:var(--size-hit);padding:0;border:var(--size-rule) solid var(--color-line);border-radius:0;font:var(--size-scale) var(--font-mono)}
  .note-row button{background:var(--color-raised)}.note-row.root button{background:var(--color-line)}
  .note-row button[aria-pressed="true"]{background:var(--color-active);border-color:var(--color-active)}
  .data-row input{width:100%;min-width:0;padding:0;height:var(--size-button)}
  .locked{color:var(--color-mod)}
</style>
