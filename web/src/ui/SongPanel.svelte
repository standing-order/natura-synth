<script lang="ts">
  import {tick} from 'svelte';
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import EngineNumber from './EngineNumber.svelte';
  let {bridge,patternState,safe}:{bridge:EngineBridge;patternState:SequenceState;safe:(action:()=>void)=>void}=$props();
  let dragging=$state<number|null>(null), target=$state<number|null>(null);
  let list:HTMLOListElement;
  function endDrag(){dragging=target=null;}
  // Reorder whole entries via the existing bridge. No arrangement state lives in the UI.
  function move(from:number,to:number,focus=false){
    endDrag();
    if(patternState.songRunning||from===to||to<0||to>=patternState.song.length)return;
    const entries=patternState.song.slice();
    const [entry]=entries.splice(from,1);
    entries.splice(to,0,entry);
    safe(()=>{
      bridge.beginEdit();
      try{
        for(let i=Math.min(from,to);i<=Math.max(from,to);i++){
          const item=entries[i];
          bridge.setSongEntry(i,item.pattern,item.repeats,item.transpose);
        }
      }finally{bridge.endEdit();}
    });
    if(focus)void tick().then(()=>list.querySelectorAll<HTMLButtonElement>('.move-entry')[to]?.focus());
  }
  function moveKey(event:KeyboardEvent,from:number){
    if(event.key!=='ArrowLeft'&&event.key!=='ArrowRight')return;
    event.preventDefault();
    move(from,from+(event.key==='ArrowLeft'?-1:1),true);
  }
</script>
<section class="song-chain" aria-label="Song chain">
  <div class="patch-row">
    <button class="primary" disabled={!patternState.song.length} onclick={()=>safe(()=>{bridge.setSongMode(true);bridge.transport('restart');})}>Play song from start</button>
    <label class="inline-label"><input type="checkbox" aria-label="Song mode" checked={patternState.songMode} disabled={!patternState.song.length}
      onchange={(event)=>safe(()=>bridge.setSongMode(event.currentTarget.checked))}/>Song mode</label>
    <label class="inline-label"><input type="checkbox" aria-label="Loop song" checked={patternState.songLoop}
      onchange={(event)=>safe(()=>bridge.setSongLoop(event.currentTarget.checked))}/>Loop song</label>
    <button disabled={patternState.songRunning||patternState.song.length>=sequencer.advanced.songEntries}
      onclick={()=>safe(()=>bridge.setSongEntry(patternState.song.length,patternState.pattern,1,0))}>Add current pattern</button>
    <span class="counter">{patternState.song.length} / {sequencer.advanced.songEntries}</span>
    <button onclick={()=>safe(()=>bridge.loadSongStudy())}>Load song study</button>
  </div>
  {#if patternState.song.length}
    <p>{patternState.songRunning?'Stop playback to edit the chain.':'Drag an entry by its grip or use the arrow buttons to reorder. Each repeat plays one full pattern cycle.'}</p>
  {:else}
    <p>Start with pattern {patternState.pattern+1}. Add an entry for each section, then choose its pattern, repeats and transpose.</p>
  {/if}
  <ol bind:this={list}>
    {#each patternState.song as entry,at}
      {@const playing=patternState.songRunning&&patternState.songPosition===at}
      <li aria-current={playing?'step':undefined} class:destination={target===at&&dragging!==at}
        ondragover={event=>{if(dragging!==null){event.preventDefault();target=at;}}}
        ondrop={event=>{if(dragging!==null){event.preventDefault();move(dragging,at);}}}>
        <fieldset disabled={patternState.songRunning}>
          <legend>Entry {at+1}{playing?' · playing':''}</legend>
          <div class="entry-summary">
            <button class="move-entry" draggable={!patternState.songRunning} title="Drag to move, or press the left and right arrows"
              aria-label={'Reorder entry '+(at+1)} onkeydown={event=>moveKey(event,at)} ondragend={endDrag}
              ondragstart={event=>{dragging=at;event.dataTransfer?.setData('application/x-natura-song-entry',String(at));}}>
              <svg viewBox="0 0 16 16" aria-hidden="true"><path d="M4 3h2m4 0h2M4 8h2m4 0h2M4 13h2m4 0h2"/></svg>
            </button>
            <strong>{String(entry.pattern+1).padStart(2,'0')}</strong>
            <span>×{entry.repeats}</span>
            <span>{entry.transpose>0?'+':''}{entry.transpose} st</span>
          </div>
          <label>Pattern<select aria-label={'Song entry '+(at+1)+' pattern'} value={entry.pattern} onchange={(event)=>safe(()=>bridge.setSongEntry(at,Number(event.currentTarget.value),entry.repeats,entry.transpose))}>
            {#each patternState.filled as filled,p}<option value={p}>Pattern {p+1}{filled?'':' (empty)'}</option>{/each}
          </select></label>
          <div class="entry-values">
            <label>Repeats<EngineNumber label={'Song entry '+(at+1)+' repeats'} min={sequencer.advanced.songRepeatMinimum} max={sequencer.advanced.songRepeatMaximum} step={1} value={entry.repeats} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setSongEntry(at,entry.pattern,value,entry.transpose))}/></label>
            <label>Transpose<EngineNumber label={'Song entry '+(at+1)+' transpose'} min={sequencer.advanced.songTransposeMinimum} max={sequencer.advanced.songTransposeMaximum} step={1} value={entry.transpose} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setSongEntry(at,entry.pattern,entry.repeats,value))}/></label>
          </div>
          <div class="patch-row">
            <button disabled={at===0} aria-label={'Move entry '+(at+1)+' earlier'} onclick={()=>move(at,at-1,true)}>←</button>
            <button disabled={at===patternState.song.length-1} aria-label={'Move entry '+(at+1)+' later'} onclick={()=>move(at,at+1,true)}>→</button>
            <button aria-label={'Remove entry '+(at+1)} onclick={()=>safe(()=>bridge.removeSongEntry(at))}>Remove</button>
          </div>
        </fieldset>
      </li>
    {/each}
  </ol>
</section>
<style>
  .counter {font:var(--size-small) var(--font-mono); color:var(--color-time);margin-right:auto}
  ol {display:grid;grid-template-columns:repeat(4,minmax(0,1fr));list-style:none;padding:0;gap:var(--space-md)}
  fieldset {display:grid;gap:var(--space-sm);padding:var(--space-md);background:var(--color-raised);border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-card)}
  legend {color:var(--color-muted)}
  .destination fieldset,li[aria-current="step"] fieldset {border-color:var(--color-active)}
  .entry-summary {display:flex;align-items:center;gap:var(--space-sm);font:var(--size-section) var(--font-mono)}
  .entry-summary strong {font:var(--size-wordmark) var(--font-mono);color:var(--color-active)}
  .entry-summary span:last-child {margin-left:auto;color:var(--color-mod)}
  .entry-values {display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:var(--space-sm)}
  .entry-summary .move-entry {cursor:grab;padding:0}
  .entry-summary svg {width:var(--size-preset);height:var(--size-preset)}
  .entry-summary button:disabled {cursor:default}
  fieldset .patch-row button:last-child {margin-left:auto}
</style>
