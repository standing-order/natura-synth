<script lang="ts">
  import type {EngineBridge,ModulationState} from '../bridge/EngineBridge';
  import {parameters} from '../generated/parameters';
  import {effects} from '../generated/effects';
  import ParameterControl from './ParameterControl.svelte';
  let {bridge,rackState,powered,values,change,safe,configure,registerMod}:{bridge:EngineBridge;rackState:ModulationState|undefined;powered:boolean;values:number[];change:(index:number,value:number)=>void;safe:(action:()=>void)=>void;configure:(index:number)=>void;registerMod:(node:HTMLElement,index:number)=>{destroy:()=>void}}=$props();
  let selected=$state(0),dragged=$state(-1);
  const indices=effects.modules.map(module=>module.parameters.map(id=>parameters.findIndex(p=>p.id===id)));
  const bypass=parameters.findIndex(p=>p.id==='fx.bypass');
  let fixtures=$derived(powered?bridge.getEffectFixtures():[]);
  let order=$derived(rackState?.fxOrder??effects.modules.map((_,i)=>i));
  function move(from:number,to:number){safe(()=>bridge.moveEffect(from,to));}
</script>
<section aria-labelledby="effects-title">
  <p class="eyebrow">DRIVE → MOTION → SPACE → TONE</p><h2 id="effects-title">Effects rack</h2>
  <p>Move the first five cards to change signal flow. EQ and Comp stay last. Bypass fades new input while delay and reverb tails continue.</p>
  <div class="patch-row">
    <ParameterControl parameter={parameters[bypass]} value={values[bypass]} disabled={!powered} change={(v)=>change(bypass,v)} begin={()=>bridge.beginGesture(parameters[bypass].id)} end={()=>bridge.endGesture(parameters[bypass].id)} configure={()=>configure(bypass)} />
    <label>Effects study<select aria-label="Effects study" disabled={!powered} bind:value={selected}>{#each fixtures as fixture,i}<option value={i}>{fixture.name}</option>{/each}</select></label>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.loadEffectFixture(selected))}>Load effects study</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('restart'))}>Play effects study</button>
    <button disabled={!powered} onclick={()=>safe(()=>bridge.transport('stop'))}>Stop and hear tails</button>
  </div>
  <p>{fixtures[selected]?.description??'Flip POWER to explore ten original effects studies.'}</p>
  <ol class="fx-rack" aria-label="Effects signal flow">
    {#each order as module,position (module)}
      {@const definition=effects.modules[module]}
      <li class="fx-card" data-effect={definition.key} draggable={powered&&position<effects.movable}
        ondragstart={(event)=>{dragged=position;event.dataTransfer?.setData('application/x-natura-effect',String(position));}}
        ondragend={()=>dragged=-1} ondragover={(event)=>{if(position<effects.movable&&dragged>=0)event.preventDefault();}}
        ondrop={(event)=>{event.preventDefault();if(position<effects.movable&&dragged>=0)move(dragged,position);dragged=-1;}}>
        <div class="patch-row"><h3>{position+1}. {definition.name}</h3>
          {#if position<effects.movable}
            <button type="button" draggable={powered} disabled={!powered} aria-label={'Drag '+definition.name}>↕</button>
            <button aria-label={'Move '+definition.name+' earlier'} disabled={!powered||position===0} onclick={()=>move(position,position-1)}>←</button>
            <button aria-label={'Move '+definition.name+' later'} disabled={!powered||position===effects.movable-1} onclick={()=>move(position,position+1)}>→</button>
          {:else}<span class="badge">FIXED</span>{/if}
        </div>
        <div class="controls">
          {#each indices[module] as index}
            {@const parameter=parameters[index]}
            <div use:registerMod={index}><ParameterControl {parameter} value={values[index]} disabled={!powered} numeric={parameter.id==='fx.eq.midfreq'} revision={rackState?.sequence??0} change={(v)=>change(index,v)}
              begin={()=>bridge.beginGesture(parameter.id)} end={()=>bridge.endGesture(parameter.id)} configure={()=>configure(index)} assign={parameter.modulatable?(source)=>safe(()=>bridge.assignModulation(source,index)):undefined} /></div>
          {/each}
        </div>
      </li>
    {/each}
  </ol>
</section>
<style>
  .fx-rack{display:grid;gap:var(--space-md);list-style:none;padding:0;}
  .fx-card{border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-card);padding:var(--space-lg);min-width:0;}
</style>
