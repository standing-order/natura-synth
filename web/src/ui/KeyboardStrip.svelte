<script lang="ts">
  import type {EngineBridge,AuditionKey} from '../bridge/EngineBridge';
  let {bridge,powered,keys,registerKey,safe,octave,wheel}:{bridge:EngineBridge;powered:boolean;keys:readonly AuditionKey[];registerKey:(node:HTMLButtonElement,note:number)=>{destroy:()=>void};safe:(action:()=>void)=>void;octave:number;wheel:number}=$props();
  let hold=$state(false),bend=$state(8192);
  let layout=$derived.by(()=>{let whites=0;return keys.map(key=>({...key,black:key.label.includes('#'),white: key.label.includes('#')?whites:whites++}));});
  let whiteCount=$derived(layout.filter(key=>!key.black).length);
  const releaseBend=()=>{bend=8192;safe(()=>bridge.pitchBend(8192));};
  export function reset(){hold=false;releaseBend();bridge.hold(false);}
  $effect(()=>{if(!powered){hold=false;bend=8192;}});
</script>
<div class="keyboard-strip">
  <div class="wheels">
    <label>PITCH<input aria-label="Pitch wheel" type="range" min="0" max="16383" step="1" disabled={!powered} bind:value={bend} oninput={()=>safe(()=>bridge.pitchBend(bend))} onpointerup={releaseBend} onpointercancel={releaseBend} onlostpointercapture={releaseBend} onkeyup={releaseBend} onblur={releaseBend}/></label>
    <label>MOD<input aria-label="Modulation wheel" type="range" min="0" max="1" step="any" disabled={!powered} value={wheel} oninput={(event)=>safe(()=>bridge.setParameter('controllers.wheel',event.currentTarget.valueAsNumber))}/></label>
  </div>
  <div class="piano" aria-label="Audition keyboard" style={'--white-count:'+Math.max(1,whiteCount)}>
    {#if !keys.length}<div class="piano-off" aria-hidden="true">{#each Array.from({length:28}) as _}<i></i>{/each}</div>{/if}
    {#each layout as key (key.note)}
      <button class="piano-key" class:accidental={key.black} disabled={!powered} style={'--key-position:'+key.white} aria-label={'Play '+key.label} use:registerKey={key.note}
        onpointerdown={(event)=>{event.preventDefault();event.currentTarget.dataset.uiHeld='true';event.currentTarget.setPointerCapture(event.pointerId);safe(()=>bridge.noteOn(key.note));}}
        onpointerup={(event)=>{event.currentTarget.dataset.uiHeld='false';safe(()=>bridge.noteOff(key.note));}} onpointercancel={(event)=>{event.currentTarget.dataset.uiHeld='false';safe(()=>bridge.noteOff(key.note));}} onlostpointercapture={(event)=>{event.currentTarget.dataset.uiHeld='false';safe(()=>bridge.noteOff(key.note));}}
        onkeydown={(event)=>{if((event.code==='Space'||event.code==='Enter')&&!event.repeat){event.preventDefault();event.currentTarget.dataset.uiHeld='true';safe(()=>bridge.noteOn(key.note));}}}
        onkeyup={(event)=>{if(event.code==='Space'||event.code==='Enter'){event.preventDefault();event.currentTarget.dataset.uiHeld='false';safe(()=>bridge.noteOff(key.note));}}} onblur={()=>safe(()=>bridge.noteOff(key.note))}>
        {#if key.shortcut}<kbd aria-hidden="true">{key.shortcut}</kbd>{/if}
        <span>{key.label.startsWith('C')&&!key.black?key.label:''}</span>
      </button>
    {/each}
  </div>
  <div class="keyboard-actions"><div><button aria-label="Octave down" disabled={!powered} onclick={()=>safe(()=>bridge.keyboard('KeyZ',true))}>−</button><output aria-label="Computer keyboard octave">C{octave}</output><button aria-label="Octave up" disabled={!powered} onclick={()=>safe(()=>bridge.keyboard('KeyX',true))}>+</button></div>
    <button class:active={hold} aria-pressed={hold} disabled={!powered} onclick={()=>safe(()=>{hold=!hold;bridge.hold(hold);})}>HOLD {hold?'ON':'OFF'}</button>
    <small>A–K · Z/X OCTAVE</small>
  </div>
</div>
