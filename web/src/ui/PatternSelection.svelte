<script lang="ts">
  import type {EngineBridge,SequenceState,PatternChild} from '../bridge/EngineBridge';
  import {sequencer} from '../generated/sequencer';
  let {bridge,patternState}:{bridge:EngineBridge;patternState:SequenceState}=$props();
  let parentB=$state(1),amount=$state<number>(sequencer.advanced.mutationAmountInitial),locks=$state<number[]>([]);
  let children=$state.raw<PatternChild[]>([]),kept=$state<number[]>([]),discarded=$state<number[]>([]);
  let busy=$state(false),loading=$state(false),message=$state(''),error=$state(''),generation=$state(0);
  let patternLength=$derived(patternState.settings[Object.keys(sequencer.patternFields).indexOf('length')]);
  const velocity=Object.keys(sequencer.fields).indexOf('velocity');
  let protectedAll=$derived(locks.length===sequencer.patternGenes.length);
  async function generate(kind:0|1|2){
    busy=true;error='';message='Rendering two-bar auditions…';
    try{
      const result=await bridge.generatePatterns(kind,patternState.pattern,parentB,amount,locks.reduce((mask,n)=>mask|(1<<n),0),
        kept.map(i=>children[i]),text=>message=text);
      children=result.children;
      kept=[];discarded=[];
      generation=kind===2?generation+1:1;
      message=children.length+' passed the two-bar check. '+result.rejected+' rejected. Keep the rhythms you want to breed again.';
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);message='';}
    finally{busy=false;}
  }
  async function use(child:PatternChild){
    error='';loading=true;
    try{
      await bridge.applyPattern(child,patternState.pattern);
      bridge.transport('restart');
      message='Loaded into the current pattern. Undo restores the previous pattern.';
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}
    finally{loading=false;}
  }
</script>
<section aria-label="Pattern selection">
  <div class="parents">
    <div class="parent">
      <h3>Pattern {patternState.pattern+1} <small>{patternLength} steps</small></h3>
      <svg class="gates" viewBox={'0 0 '+(patternLength*10)+' 32'} preserveAspectRatio="none" role="img" aria-label="Current pattern velocity">
        {#each patternState.steps.slice(0,patternLength) as step,i}
          {@const value=step.values[0]?step.values[velocity]/sequencer.fields.velocity[1]*32:1}
          <rect x={i*10} y={32-value} width="8" height={value} class:active={step.values[0]>.5}/>
        {/each}
      </svg>
    </div>
    <fieldset disabled={busy||loading}>
      <legend>Keep these parts unchanged</legend>
      <div class="patch-row">
        {#each sequencer.patternGenes as name,index}
          <label class="inline-label"><input type="checkbox" aria-label={'Protect '+name} checked={locks.includes(index)}
            onchange={(event)=>locks=event.currentTarget.checked?[...locks,index]:locks.filter(i=>i!==index)}/>{name}</label>
        {/each}
      </div>
      <div class="patch-row actions">
        <label>Mutation · {amount}%<input type="range" aria-label="Pattern mutation amount"
          min={sequencer.advanced.mutationAmountMinimum} max={sequencer.advanced.mutationAmountMaximum} bind:value={amount}/></label>
        <label>Second parent<select aria-label="Pattern breed parent B" bind:value={parentB}>
          {#each patternState.filled as filled,index}<option value={index}>Pattern {index+1}{filled?'':' (empty)'}</option>{/each}
        </select></label>
        <button disabled={protectedAll||amount===0} onclick={()=>generate(0)}>Mutate pattern</button>
        <button class="primary" disabled={protectedAll} onclick={()=>generate(1)}>Breed patterns</button>
        <button disabled={!kept.length||protectedAll} onclick={()=>generate(2)}>Next generation</button>
      </div>
    </fieldset>
  </div>
  {#if busy}<button onclick={()=>bridge.cancelEditorJob()}>Cancel generation</button>{/if}
  {#if error}<p role="alert">{error}</p>{/if}
  <p role="status">{message||'Mutate to vary this rhythm. Breed to mix it with a second pattern. Every result gets a two-bar sound check.'}</p>
  {#if children.length}
    <h3 class="inspector-title">Generation {generation} · {kept.length} kept</h3>
    <div class="children">
      {#each children as child,index (child)}
        {#if !discarded.includes(index)}
          <article class:kept={kept.includes(index)} style:--slot={index}>
            <h4>Child {String(index+1).padStart(2,'0')} <small title={'DC '+child.stats.dc.toFixed(5)}>Peak {(20*Math.log10(child.stats.peak)).toFixed(1)} dBFS</small></h4>
            <div class="patch-row">
              <button disabled={busy||loading} aria-label={'Load and play child '+(index+1)} onclick={()=>use(child)}>Load &amp; play</button>
              <label class="inline-label"><input type="checkbox" aria-label={'Keep child '+(index+1)} disabled={busy||loading} checked={kept.includes(index)}
                onchange={(event)=>kept=event.currentTarget.checked?[...kept,index]:kept.filter(i=>i!==index)}/>Keep</label>
              <button disabled={busy||loading} aria-label={'Discard child '+(index+1)} onclick={()=>{discarded=[...discarded,index];kept=kept.filter(i=>i!==index);}}>Discard</button>
            </div>
          </article>
        {/if}
      {/each}
    </div>
    {#if discarded.length}<button disabled={busy||loading} onclick={()=>discarded=[]}>Restore discarded rhythms</button>{/if}
  {/if}
</section>
<style>
  .parents {display:grid;grid-template-columns:1fr 3fr;gap:var(--space-lg);align-items:stretch}
  .parent {display:grid;grid-template-rows:auto 1fr;padding:var(--space-md);background:var(--color-lcd);gap:var(--space-sm)}
  h3,h4 {display:flex;align-items:center;justify-content:space-between;gap:var(--space-xs);margin:0}
  small {font:var(--size-legend) var(--font-mono);font-weight:400}
  .gates {width:100%;height:var(--size-control);align-self:end}
  .gates rect {fill:var(--color-muted)}
  .gates rect.active {fill:var(--color-active)}
  fieldset {border:0;padding:0;margin:0}
  legend {color:var(--color-mod)}
  .actions {margin-top:var(--space-sm);align-items:end}
  .children {display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:var(--space-sm);margin-block:var(--space-sm)}
  article {border:var(--size-rule) solid var(--color-line);background:var(--color-raised);padding:var(--space-md);border-radius:var(--radius-button)}
  article.kept {border-color:var(--color-mod)}
  article .patch-row {justify-content:space-between;gap:var(--space-xs);margin-top:var(--space-sm)}
  @media(prefers-reduced-motion:no-preference) {
    article {animation:reveal var(--motion-tab) ease-out calc(var(--slot) * var(--motion-breed-stagger)) backwards}
  }
  @keyframes reveal {from{opacity:0}to{opacity:1}}
  @media (max-width:1100px) {.children {grid-template-columns:repeat(3,minmax(0,1fr))}}
</style>
