<script lang="ts">
  import type {EngineBridge,ModulationState} from '../bridge/EngineBridge';
  import {parameters} from '../generated/parameters';
  import {effects} from '../generated/effects';
  import ParameterControl from './ParameterControl.svelte';

  let {bridge,rackState,powered,values,change,safe,configure,registerMod}:{
    bridge:EngineBridge;rackState:ModulationState|undefined;powered:boolean;values:number[];
    change:(index:number,value:number)=>void;safe:(action:()=>void)=>void;
    configure:(index:number)=>void;registerMod:(node:HTMLElement,index:number)=>{destroy:()=>void}
  }=$props();
  let selected=$state(0),dragged=$state(-1),start=$state(0);
  let rack:HTMLOListElement;
  const controls=effects.modules.map(module=>{
    const indices=module.parameters.map(id=>parameters.findIndex(p=>p.id===id));
    const compact=(i:number)=>'options' in parameters[i]||parameters[i].kind==='switch';
    return {enabled:indices[0],choices:indices.slice(1).filter(compact),levels:indices.filter(i=>!compact(i))};
  });
  const bypass=parameters.findIndex(p=>p.id==='fx.bypass');
  let fixtures=$derived(powered?bridge.getEffectFixtures():[]);
  let order=$derived(rackState?.fxOrder??effects.modules.map((_,i)=>i));

  // Engraved signal symbols. These identify processors, they are not level meters.
  const symbol={
    drive:'M1 16H7C15 16 12 4 20 4H27M1 19L27 1',
    ensemble:'M1 8Q7 -2 14 8T27 8M1 12Q7 2 14 12T27 12M1 16Q7 6 14 16T27 16',
    phaser:'M1 10C8 -11 20 31 27 10M1 10C8 31 20 -11 27 10',
    delay:'M2 1V19M8 4V16M14 6V14M20 7V13M26 9V11',
    reverb:'M1 2V18M5 6V14M9 3V17M13 8V12M17 5V15M21 7V13M25 9V11',
    eq:'M1 14C10 14 8 3 14 3S16 15 27 15M1 10H27',
    comp:'M2 18L14 6L26 3M2 6H8M20 12H26'
  };
  function show(position:number){
    // Snap in logical panel coordinates even when the panel has a CSS scale.
    rack.scrollLeft=(rack.children[position] as HTMLElement).offsetLeft;
  }
  function follow(position:number){
    if(position<start||position>start+1)show(position);
  }
  function move(from:number,to:number){
    if(from!==to)safe(()=>{bridge.moveEffect(from,to);follow(to);});
  }
  function drop(event:DragEvent,position:number){
    if(dragged<0||position>=effects.movable)return;
    event.preventDefault();move(dragged,position);dragged=-1;
  }
  function allow(event:DragEvent,position:number){
    if(dragged>=0&&position<effects.movable)event.preventDefault();
  }
</script>

{#snippet control(index:number)}
  {@const parameter=parameters[index]}
  <div use:registerMod={index}>
    <ParameterControl {parameter} value={values[index]} disabled={!powered} label={parameter.shortName}
      numeric={parameter.id==='fx.eq.midfreq'} revision={rackState?.sequence??0} change={(v)=>change(index,v)}
      begin={()=>bridge.beginGesture(parameter.id)} end={()=>bridge.endGesture(parameter.id)}
      configure={()=>configure(index)} assign={parameter.modulatable?(source)=>safe(()=>bridge.assignModulation(source,index)):undefined}/>
  </div>
{/snippet}

<section class="effects" aria-labelledby="effects-title">
  <h2 id="effects-title">Effects rack</h2>
  <div class="flow" role="group" aria-label="Jump to an effect" class:bypassed={values[bypass]>.5}>
    {#each order as module,position (module)}
      {@const definition=effects.modules[module]}
      {@const enabled=values[controls[module].enabled]>.5}
      <button class="node" class:visible={position===start||position===start+1} class:enabled
        class:landing={dragged>=0&&position<effects.movable&&dragged!==position}
        aria-label={'Show '+definition.name+(enabled?' on':' off')}
        title={'Show '+definition.name+' controls'} onclick={()=>show(position)}
        ondragover={e=>allow(e,position)} ondrop={e=>drop(e,position)}>
        <svg viewBox="0 0 28 20" aria-hidden="true"><path d={symbol[definition.key]}/></svg>
        {definition.name}<span>{enabled?'ON':'OFF'}</span>
      </button>
      {#if position<order.length-1}<svg class="wire" viewBox="0 0 16 12" aria-hidden="true"><path d="M0 6H15M11 2L15 6L11 10"/></svg>{/if}
    {/each}
    <div class="bypass">{@render control(bypass)}</div>
  </div>

  <ol class="fx-rack" aria-label="Effects signal flow" bind:this={rack}
    onscroll={()=>start=Math.round(rack.scrollLeft/(rack.children[1] as HTMLElement).offsetLeft)}>
    {#each order as module,position (module)}
      {@const definition=effects.modules[module]}
      {@const group=controls[module]}
      <li class="processor" class:landing={dragged>=0&&position<effects.movable&&dragged!==position}
        data-effect={definition.key} ondragover={e=>allow(e,position)} ondrop={e=>drop(e,position)}
        onfocusin={()=>follow(position)}>
        <div class="strip">
          {#if position<effects.movable}
            <button type="button" class="handle" draggable={powered} disabled={!powered} aria-label={'Drag '+definition.name}
              title="Drag to another effect or use the arrows to reorder"
              ondragstart={(event)=>{dragged=position;event.dataTransfer?.setData('application/x-natura-effect',String(position));}}
              ondragend={()=>dragged=-1}>
              <svg viewBox="0 0 16 16" aria-hidden="true"><path d="M5 2V14M10 2V14" stroke-dasharray="2 3"/></svg>
            </button>
          {/if}
          <h3><span>{String(position+1).padStart(2,'0')}</span> {definition.name}</h3>
          <div class="toggle">{@render control(group.enabled)}</div>
          <div class="choices">{#each group.choices as i}{@render control(i)}{/each}</div>
          {#if position<effects.movable}
            <button class="arrow" aria-label={'Move '+definition.name+' earlier'} title="Earlier in the chain" disabled={!powered||position===0} onclick={()=>move(position,position-1)}>←</button>
            <button class="arrow" aria-label={'Move '+definition.name+' later'} title="Later in the chain" disabled={!powered||position===effects.movable-1} onclick={()=>move(position,position+1)}>→</button>
          {:else}<span class="fixed">Fixed</span>{/if}
        </div>
        <div class="levels">{#each group.levels as i}{@render control(i)}{/each}</div>
      </li>
    {/each}
  </ol>
  <div class="studies">
    <label>Effects study<select aria-label="Effects study" disabled={!powered} bind:value={selected}>{#each fixtures as fixture,i}<option value={i}>{fixture.name}</option>{/each}</select></label>
    <button disabled={!powered} aria-label="Load effects study" onclick={()=>safe(()=>{bridge.loadEffectFixture(selected);show(0);})}>Load study</button>
    <span>{powered?'Replaces sound and pattern.':'Turn on POWER to load a study.'}</span>
    <button disabled={!powered} aria-label="Play effects study" onclick={()=>safe(()=>bridge.transport('restart'))}>▶ Play</button>
    <button disabled={!powered} aria-label="Stop and hear tails" onclick={()=>safe(()=>bridge.transport('stop'))}>■ Hear tails</button>
    <p>{fixtures[selected]?.description??'Drag the grip on an effect to change its position. EQ and Comp stay last.'}</p>
  </div>
</section>

<style>
  .effects {gap:var(--space-sm);font-size:var(--size-small);}
  .effects :global(.parameter>small) {display:none;}
  .effects :global(.parameter>.configure-control) {
    width:var(--size-hit);height:var(--size-hit);padding:0;border:0;
    color:var(--color-muted);background:transparent;opacity:0;pointer-events:none;
    font-size:var(--size-scale);letter-spacing:normal;
  }
  .effects :global(.parameter:hover>.configure-control),.effects :global(.parameter:focus-within>.configure-control) {
    opacity:1;background:var(--color-lcd);pointer-events:auto;
  }
  .effects :global(.parameter>label>span) {padding:0;white-space:nowrap;}
  .effects :global(.switch-label) {min-height:var(--size-hit);height:var(--size-hit);gap:var(--space-xs);}
  .effects :global(.switch-label input) {width:100%;height:100%;inset:0;margin:0;}
  .effects :global(.switch-art) {width:var(--size-hit);height:var(--size-rocker-height);}
  .effects :global(.switch-label .on-label) {display:none;}
  .flow,.strip,.choices,.levels,.studies,.studies label {display:flex;align-items:center;}
  .flow {gap:var(--space-xs);}
  .flow .node {flex:1;padding:0 var(--space-sm);height:var(--size-button);gap:var(--space-sm);
    border:var(--size-rule) solid transparent;border-bottom-color:var(--color-line);background:none;
    color:var(--color-text);font-size:var(--size-section);letter-spacing:var(--size-labelTrack);text-transform:uppercase;}
  .flow .node.visible {border-bottom-color:var(--color-active);background:var(--color-panel);}
  .node svg {width:var(--size-hit);height:var(--size-rocker-height);stroke-width:1.6;color:var(--color-muted);}
  .node span,.fixed,.strip h3 span {font:var(--size-scale) var(--font-mono);letter-spacing:normal;color:var(--color-muted);}
  .flow:not(.bypassed) .enabled :is(svg,span) {color:var(--color-active);}
  .wire {width:var(--space-md);fill:none;stroke:var(--color-muted);}
  .bypass {padding:0 var(--size-hit) 0 var(--space-md);border-left:var(--size-rule) solid var(--color-line);}
  .bypass :global(.switch-label .on-label) {display:inline;color:var(--color-muted);}
  .bypassed .bypass :global(.switch-label span) {color:var(--color-mod);}
  .strip :global(.parameter>.configure-control),.bypass :global(.parameter>.configure-control) {right:calc(-1 * var(--size-hit));}
  .effects .fx-rack {
    position:relative;margin:0;padding:0;list-style:none;scroll-snap-type:x mandatory;
    scrollbar-width:none;overscroll-behavior-x:contain;
  }
  .fx-rack::-webkit-scrollbar {display:none;}
  .processor {
    flex:0 0 calc((100% - var(--space-sm)) / 2);scroll-snap-align:start;
    display:grid;grid-template-rows:auto 1fr;gap:var(--space-xs);
    padding:var(--space-xs) var(--space-sm);background:var(--color-panel);
    border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-button);
  }
  .flow .node.landing,.processor.landing {border-color:var(--color-mod);border-style:dashed;}
  .strip {gap:var(--space-xs);padding-bottom:var(--space-xs);border-bottom:var(--size-rule) solid var(--color-line);}
  .strip h3 {display:flex;align-items:center;gap:var(--space-xs);font:var(--size-preset) var(--font-display);
    letter-spacing:normal;white-space:nowrap;margin-right:var(--space-xs);}
  .strip .handle,.strip .arrow {padding:0;width:var(--size-hit);height:var(--size-hit);color:var(--color-muted);}
  .strip .handle {border:0;background:none;}
  .strip .handle:enabled {cursor:grab;}
  .handle svg {width:var(--space-lg);height:var(--space-lg);pointer-events:none;}
  .choices {margin-inline:auto;gap:var(--size-hit);padding-inline:var(--size-hit);}
  .choices :global(select) {padding-inline:var(--space-xs);font:var(--size-small) var(--font-body);width:100%;}
  .choices :global(.parameter>label:has(select)>span),.toggle :global(.switch-label>span:not(.on-label)) {display:none;}
  .toggle :global(.switch-label .on-label) {display:inline;color:var(--color-muted);font-size:var(--size-scale);}
  .toggle :global(input:checked~.on-label) {color:var(--color-active);}
  .fixed {text-transform:uppercase;padding-right:var(--space-xs);}
  .levels {gap:var(--space-sm);}
  .levels>div {flex:1;min-width:0;}
  .levels :global(.parameter>label) {gap:0;align-items:center;}
  .levels :global(.parameter>label>span) {font:var(--size-small) var(--font-legend);letter-spacing:var(--size-labelTrack);}
  .levels :global(.control-value) {order:1;font:var(--size-legend) var(--font-mono);line-height:var(--space-lg);white-space:nowrap;}
  .levels :global(.slider-control),.levels :global(.slider-control svg) {height:var(--size-hit);width:100%;}
  .levels :global(.slider-control input) {height:var(--size-hit);min-height:var(--size-hit);}
  .levels :global(.parameter>.configure-control) {top:calc(-1 * var(--space-sm));}
  .levels :global(input[type="number"]) {margin:var(--space-xs) 0;font:var(--size-small) var(--font-mono);color:var(--color-active);}
  .studies {gap:var(--space-sm);}
  .studies label {flex-direction:row;align-items:center;gap:var(--space-sm);letter-spacing:var(--size-labelTrack);text-transform:uppercase;}
  .studies select {min-width:var(--size-scope);font:var(--size-small) var(--font-body);}
  .studies p,.studies span {color:var(--color-muted);font:var(--size-small) var(--font-body);}
  .studies p {flex:1;padding-left:var(--space-sm);border-left:var(--size-rule) solid var(--color-line);}
</style>
