<script lang="ts">
  import type {EngineBridge,SequenceState} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  import EngineNumber from './EngineNumber.svelte';
  let {bridge,patternState,safe}:{bridge:EngineBridge;patternState:SequenceState;safe:(action:()=>void)=>void}=$props();
</script>
<section aria-label="Song chain">
  <div class="patch-row"><button onclick={()=>safe(()=>bridge.loadSongStudy())}>Load song study</button><label class="inline-label"><input type="checkbox" aria-label="Song mode" checked={patternState.songMode} disabled={!patternState.song.length} onchange={(event)=>safe(()=>bridge.setSongMode(event.currentTarget.checked))}/>Song mode</label><label class="inline-label"><input type="checkbox" aria-label="Loop song" checked={patternState.songLoop} onchange={(event)=>safe(()=>bridge.setSongLoop(event.currentTarget.checked))}/>Loop song</label><button disabled={patternState.songRunning||patternState.song.length>=sequencer.advanced.songEntries} onclick={()=>safe(()=>bridge.setSongEntry(patternState.song.length,patternState.pattern,1,0))}>Add current pattern</button><button disabled={!patternState.song.length} onclick={()=>safe(()=>{bridge.setSongMode(true);bridge.transport('restart');})}>Play song from start</button></div>
  <p>Up to {sequencer.advanced.songEntries} entries. Each plays the pattern’s full direction cycle. Stop song playback before editing the chain. Selecting a pattern pad returns to pattern mode.</p>
  {#if !patternState.song.length}<p>Add patterns to begin a chain.</p>{/if}
  <ol>{#each patternState.song as entry,at}<li aria-current={patternState.songRunning&&patternState.songPosition===at?'step':undefined}>
    <fieldset disabled={patternState.songRunning}><legend>Entry {at+1}{patternState.songRunning&&patternState.songPosition===at?' · playing':''}</legend><div class="patch-row">
      <label>Pattern<select aria-label={'Song entry '+(at+1)+' pattern'} value={entry.pattern} onchange={(event)=>safe(()=>bridge.setSongEntry(at,Number(event.currentTarget.value),entry.repeats,entry.transpose))}>{#each patternState.filled as _,p}<option value={p}>Pattern {p+1}</option>{/each}</select></label>
      <label>Repeats<EngineNumber label={'Song entry '+(at+1)+' repeats'} min={sequencer.advanced.songRepeatMinimum} max={sequencer.advanced.songRepeatMaximum} step={1} value={entry.repeats} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setSongEntry(at,entry.pattern,value,entry.transpose))}/></label>
      <label>Transpose<EngineNumber label={'Song entry '+(at+1)+' transpose'} min={sequencer.advanced.songTransposeMinimum} max={sequencer.advanced.songTransposeMaximum} step={1} value={entry.transpose} revision={patternState.sequence} change={(value)=>safe(()=>bridge.setSongEntry(at,entry.pattern,entry.repeats,value))}/></label>
      <button onclick={()=>safe(()=>bridge.removeSongEntry(at))}>Remove entry {at+1}</button>
    </div></fieldset>
  </li>{/each}</ol>
</section>
