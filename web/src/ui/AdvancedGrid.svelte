<script lang="ts">
  import {onMount, onDestroy, untrack} from 'svelte';
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import {TIMING_OFFSET} from '../audio/ring';
  let {bridge,patternState,safe,choose}:{bridge:EngineBridge;patternState:SequenceState;safe:(action:()=>void)=>void;choose:(step:number,shift:boolean,locks?:boolean)=>void}=$props();
  const first=untrack(()=>patternState.steps.find(step=>step.values[0])?.notes[0]??sequencer.fields.note[2]);
  let bottom=$state(Math.min(108,Math.floor(first/12)*12)),painting=false,paintOn=true;
  let scroll:HTMLDivElement;
  let keyNote=$state(first),keyStep=$state(0);
  let length=$derived(patternState.settings[Object.keys(sequencer.patternFields).indexOf('length')]);
  let activeStep=$derived(Math.min(keyStep,length-1));
  function centerNotes(){
    const rows=scroll.querySelectorAll<HTMLElement>('.note-row:has(button[aria-pressed="true"])');
    scroll.scrollTop=rows.length?(rows[0].offsetTop+rows[rows.length-1].offsetTop-scroll.clientHeight)/2:0;
  }
  function preview(event:Event){
    const input=event.currentTarget as HTMLInputElement;
    input.style.setProperty('--fill',level(input.valueAsNumber,Number(input.min),Number(input.max)));
  }
  function level(value:number,min:number,max:number){return (value-min)/(max-min)*100+'%';}
  function showLanes(){scroll.scrollTop=scroll.scrollHeight;}
  function navigate(event:KeyboardEvent,step:number,note:number){
    if(!['ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(event.key))return;
    event.preventDefault();
    const targetNote=note+(event.key==='ArrowUp'?1:event.key==='ArrowDown'?-1:0);
    const targetStep=step+(event.key==='ArrowRight'?1:event.key==='ArrowLeft'?-1:0);
    scroll.querySelector<HTMLButtonElement>('[data-pitch="'+targetNote+'"] [data-step="'+targetStep+'"]')?.focus();
  }
  onMount(centerNotes);
  onDestroy(finish);
  let playhead:HTMLDivElement;let lastStep=-1,lastRunning=false;
  export function paint(data:Float64Array){const step=data[TIMING_OFFSET+4],running=data[TIMING_OFFSET]===1;if(!playhead)return;if(step!==lastStep){playhead.style.setProperty('--playhead-step',String(step));lastStep=step;}if(running!==lastRunning){playhead.hidden=!running;lastRunning=running;}}
  const fields=Object.keys(sequencer.fields) as (keyof typeof sequencer.fields)[];
  let notes=$derived(bridge.getNoteNames().map((name,note)=>({name,note})).slice(bottom,Math.min(128,bottom+24)).reverse());
  function finish(){if(painting){painting=false;safe(()=>bridge.endEdit());}}
  function has(step:number,note:number){return patternState.steps[step].values[0]>.5&&patternState.steps[step].notes.slice(0,patternState.steps[step].count).includes(note);}
  function draw(step:number,note:number){
    if(step<length&&paintOn!==has(step,note))safe(()=>bridge.gridNote(patternState.pattern,step,note,paintOn));
  }
</script>
<svelte:window onpointerup={finish} onpointercancel={finish} onblur={finish}/>
<div class="patch-row grid-tools"><label>Keyboard range<select aria-label="Grid keyboard range" bind:value={bottom} onchange={(e)=>{keyNote=Number(e.currentTarget.value);scroll.scrollTop=0;}}>{#each Array.from({length:10},(_,i)=>i*12) as at}<option value={at}>{bridge.getNoteNames()[at]} and above</option>{/each}</select></label><button onclick={()=>{scroll.scrollTop=0;centerNotes();}}>Notes</button><button onclick={showLanes}>Lanes</button><p>Drag to draw or erase. Select a step number to edit its values.</p></div>
<div class="expanded-scroll" bind:this={scroll} style:--pattern-columns={Math.max(16,length)} role="region" aria-label="64-step piano roll and lanes">
  <div class="expanded-grid">
    <div class="grid-playhead" aria-hidden="true" hidden bind:this={playhead}></div>
    <div class="grid-row step-header"><strong>STEP</strong>{#each patternState.steps as _,step}<button disabled={step>=length} onclick={(event)=>choose(step,event.shiftKey)} aria-label={'Edit grid step '+(step+1)}>{step+1}</button>{/each}</div>
    {#each notes as {name,note}}
      <div class="grid-row note-row" data-pitch={note} class:root={note%12===0} class:accidental={name.includes('#')}><strong>{name}</strong>{#each patternState.steps as _,step}
        <button disabled={step>=length} aria-label={'Step '+(step+1)+' '+name} aria-pressed={has(step,note)}
          data-step={step} tabindex={note===keyNote&&step===activeStep?0:-1}
          onfocus={()=>{keyNote=note;keyStep=step;}} onkeydown={(event)=>navigate(event,step,note)}
          onpointerdown={(event)=>{if(event.button!==0)return;event.preventDefault();painting=true;paintOn=!has(step,note);safe(()=>bridge.beginEdit());draw(step,note);}}
          onpointerenter={()=>{if(painting)draw(step,note);}}
          onclick={(event)=>{if(event.detail===0)safe(()=>bridge.gridNote(patternState.pattern,step,note,!has(step,note)));}}></button>
      {/each}</div>
    {/each}
    {#each ['velocity','gate','probability','ratchet','micro'] as field}
      {@const key=field as keyof typeof sequencer.fields}{@const range=sequencer.fields[key]}{@const at=fields.indexOf(key)}
      <div class="grid-row data-row"><strong>{sequencer.stepLabels[key]}</strong>{#each patternState.steps as step,index}<input disabled={index>=length} type="range" aria-label={'Grid step '+(index+1)+' '+field} min={range[0]} max={range[1]} step={sequencer.continuousFields.includes(key as 'gate'|'probability'|'micro')?.1:1} value={step.values[at]} title={step.values[at].toFixed(1)} style:--fill={level(step.values[at],range[0],range[1])} oninput={preview} onchange={(event)=>safe(()=>bridge.editStep(patternState.pattern,index,at,Number(event.currentTarget.value)))}/>{/each}</div>
    {/each}
    {#each [0,1] as lane}<div class="grid-row data-row mod-row"><strong>Mod {lane+1}</strong>{#each patternState.steps as step,index}<input disabled={index>=length} type="range" aria-label={'Grid step '+(index+1)+' mod '+(lane+1)} min={sequencer.laneRange[0]} max={sequencer.laneRange[1]} step="any" value={step.lanes[lane]} title={step.lanes[lane].toFixed(2)} style:--fill={level(step.lanes[lane],sequencer.laneRange[0],sequencer.laneRange[1])} oninput={preview} onchange={(event)=>safe(()=>bridge.setStepLane(patternState.pattern,index,lane,Number(event.currentTarget.value)))}/>{/each}</div>{/each}
    <div class="grid-row data-row"><strong>Locks</strong>{#each patternState.steps as step,index}<button class:locked={step.locked.some(Boolean)} disabled={index>=length} aria-label={'Edit locks for step '+(index+1)} onclick={(event)=>choose(index,event.shiftKey,true)}>{step.locked.filter(Boolean).length||'·'}</button>{/each}</div>
  </div>
</div>
<style>
  .expanded-scroll {
    container-type:inline-size;
    position:relative;
    overflow:auto;
    max-width:100%;
    height:min(50vh,var(--layout-main-height));
    scroll-padding-top:var(--size-button);
    scroll-padding-left:var(--size-deck-control-min);
    background:var(--color-line);
    border:var(--size-rule) solid var(--color-line);
    scrollbar-color:var(--color-time) var(--color-panel);
  }
  .expanded-grid {
    --cell:max(var(--size-hit),calc((100cqw - var(--size-deck-control-min)) / var(--pattern-columns) - var(--size-rule)));
    position:relative;
    display:grid;
    gap:var(--size-rule);
    width:max-content;
  }
  .grid-playhead {
    position:absolute;
    inset-block:0;
    left:calc(var(--size-deck-control-min) + var(--size-rule) + var(--playhead-step,0) * (var(--cell) + var(--size-rule)));
    width:var(--cell);
    border-inline:var(--size-focus) solid var(--color-time);
    pointer-events:none;
    z-index:1;
  }
  .grid-row {
    display:grid;
    grid-template-columns:var(--size-deck-control-min) repeat(64,var(--cell));
    gap:var(--size-rule);
    align-items:stretch;
  }
  .grid-tools {margin-block:var(--space-sm)}
  .grid-tools label {flex-direction:row;align-items:center}
  .step-header {position:sticky;top:0;z-index:3}
  .grid-row strong {
    display:flex;
    align-items:center;
    justify-content:flex-end;
    padding-right:var(--space-md);
    position:sticky;
    left:0;
    background:var(--color-panel);
    font:var(--size-legend) var(--font-mono);
    z-index:2;
  }
  .grid-row button {
    min-width:0;
    min-height:var(--size-hit);
    padding:0;
    border:0;
    border-radius:0;
    font:var(--size-legend) var(--font-mono);
  }
  .grid-row button:nth-child(4n+2) {box-shadow:inset var(--size-rule) 0 0 var(--color-muted)}
  .grid-row button:disabled {background:var(--color-lcd)}
  .note-row button {background:var(--color-raised);cursor:crosshair}
  .note-row.accidental button,.note-row.accidental strong {background:var(--color-lcd)}
  .note-row.root button {background:color-mix(in srgb,var(--color-time) 15%, var(--color-raised))}
  .note-row.root strong,.mod-row strong {color:var(--color-time)}
  .note-row button:hover:enabled {background:var(--color-muted)}
  .note-row button[aria-pressed="true"] {background:var(--color-active);box-shadow:inset 0 0 0 var(--size-focus) var(--color-raised);border-radius:var(--radius-button)}
  .grid-row.note-row button[aria-pressed="true"]:focus-visible {outline-color:var(--color-panel)}
  .grid-row.data-row input[type="range"] {
    --indicator:var(--color-active);
    appearance:none;
    background:linear-gradient(to top,color-mix(in srgb,var(--indicator) 25%,var(--color-lcd)) var(--fill),var(--color-lcd) var(--fill));
    border:0;
    border-radius:0;
    writing-mode:vertical-lr;
    direction:rtl;
    width:100%;
    min-width:0;
    margin:0;
    padding:0;
    cursor:ns-resize;
    height:calc(var(--size-control) - var(--space-xs));
  }
  .grid-row.data-row input[type="range"]::-webkit-slider-thumb {
    appearance:none;
    height:var(--space-xs);
    width:var(--size-hit);
    background:var(--indicator);
  }
  .grid-row.data-row input[type="range"]::-moz-range-thumb {
    height:var(--space-xs);
    width:var(--size-hit);
    border:0;
    background:var(--indicator);
  }
  .grid-row.data-row input:disabled {opacity:var(--layout-opacity-disabled)}
  .grid-row.data-row.mod-row input[type="range"] {--indicator:var(--color-time)}
  .locked {color:var(--color-mod)}
</style>
