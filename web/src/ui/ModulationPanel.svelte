<script lang="ts">
  import {parameters} from '../generated/parameters';
  import {modulation} from '../generated/modulation';
  import type {EngineBridge,ModulationState} from '../bridge/EngineBridge';
  import ParameterControl from './ParameterControl.svelte';
  let {bridge,state,powered,values,change,safe,macrosOnly=false,configure,registerSource}: {bridge:EngineBridge;state?:ModulationState;powered:boolean;values:number[];change:(index:number,value:number)=>void;safe:(action:()=>void)=>void;macrosOnly?:boolean;configure?:(index:number)=>void;registerSource?:(node:HTMLSpanElement,index:number)=>{destroy:()=>void}}=$props();
  function meter(node:HTMLSpanElement,index:number){return registerSource?.(node,index);}
  const destinations=parameters.map((p,index)=>({...p,index})).filter(p=>p.modulatable);
  const macroIndices=parameters.map((p,index)=>p.group==='Macros'?index:-1).filter(i=>i>=0);
  const amountIndices=parameters.map((p,index)=>p.group==='Matrix'?index:-1).filter(i=>i>=0);
  const none=parameters.length;
  const displayRange=(value:number)=>Number(value.toPrecision(10));
  function route(slot:number,field:'source'|'destination'|'via'|'curve',value:number){const r={source:0,destination:none,via:0,curve:0,...bridge.getModulationState()?.routes[slot],[field]:value};safe(()=>bridge.setRoute(slot,r.source,r.destination,r.via,r.curve));}
  function target(m:number,t:number,field:'destination'|'low'|'high',value:number){const old=bridge.getModulationState()?.macros[m].targets[t]??{destination:none,low:0,high:1};const next={...old,[field]:value};if(field==='destination'&&value<parameters.length){next.low=values[value];next.high=parameters[value].max;}safe(()=>bridge.setMacroTarget(m,t,next.destination,next.low,next.high));}
</script>
{#if macrosOnly}
  <section class="macro-bar" aria-label="Performance macros">
    {#each macroIndices as index,m}
      <div class="macro-knob">
        <ParameterControl parameter={parameters[index]} value={values[index]} change={(value)=>change(index,value)} begin={()=>bridge.beginGesture(parameters[index].id)} end={()=>bridge.endGesture(parameters[index].id)} configure={configure?()=>configure(index):undefined} />
        <label>Label<input aria-label={'Macro '+(m+1)+' label'} value={state?.macros[m].label??('MACRO '+(m+1))} disabled={!powered} onchange={(e)=>safe(()=>bridge.setMacroLabel(m,e.currentTarget.value))} /></label>
      </div>
    {/each}
  </section>
{:else}
  <section aria-labelledby="modulation-title">
    <p class="eyebrow">SOURCES · ROUTES · PERFORMANCE</p><h2 id="modulation-title">Modulation</h2>
    <p>Drag a source jack onto a continuous control, or open its ••• menu. Green spans show the potential range; dots show the live value.</p>
    <div class="source-jacks" aria-label="Modulation source jacks">
      {#each modulation.sources.filter(s=>s.id!==0) as source}
        <button class="source-jack" draggable={powered} disabled={!powered} aria-label={source.name+' source jack'}
          ondragstart={(e)=>{e.dataTransfer?.setData('application/x-natura-source',String(source.id));if(e.dataTransfer)e.dataTransfer.effectAllowed='copy';}}
          onclick={()=>{document.querySelector<HTMLElement>('[data-matrix]')?.scrollIntoView({block:'nearest'});}}><span aria-hidden="true">⊙</span>{source.name}{#if state?.routes.some(r=>r.source===source.id||r.via===source.id)}<span class="source-meter" role="meter" use:meter={source.id} data-source={source.id} aria-valuemin={source.min} aria-valuemax={source.max===source.min?source.max+1:source.max} aria-valuenow="0" aria-label={source.name+' live source'}><i></i></span>{/if}</button>
      {/each}
    </div>
    <div class="matrix" data-matrix aria-label="16-slot modulation matrix">
      {#each Array.from({length:modulation.slots},(_,i)=>i) as slot}
        {@const r=state?.routes[slot]??{source:0,destination:none,via:0,curve:0}}
        <div class="matrix-row" data-testid={'matrix-slot-'+(slot+1)}>
          <span class="slot-number">{slot+1}</span>
          <label>Source<select aria-label={'Slot '+(slot+1)+' source'} value={r.source} disabled={!powered} onchange={(e)=>route(slot,'source',Number(e.currentTarget.value))}>{#each modulation.sources as s}<option value={s.id}>{s.name}</option>{/each}</select></label>
          <label>Destination<select aria-label={'Slot '+(slot+1)+' destination'} value={r.destination} disabled={!powered} onchange={(e)=>route(slot,'destination',Number(e.currentTarget.value))}><option value={none}>Choose a control</option>{#each destinations as d}<option value={d.index}>{d.name}</option>{/each}</select></label>
          <ParameterControl parameter={parameters[amountIndices[slot]]} value={values[amountIndices[slot]]} change={(value)=>change(amountIndices[slot],value)} begin={()=>bridge.beginGesture(parameters[amountIndices[slot]].id)} end={()=>bridge.endGesture(parameters[amountIndices[slot]].id)} configure={configure?()=>configure(amountIndices[slot]):undefined} />
          <label>Via<select aria-label={'Slot '+(slot+1)+' via'} value={r.via} disabled={!powered} onchange={(e)=>route(slot,'via',Number(e.currentTarget.value))}>{#each modulation.sources as s}<option value={s.id}>{s.id===0?'Unity':s.name}</option>{/each}</select></label>
          <label>Curve<select aria-label={'Slot '+(slot+1)+' curve'} value={r.curve} disabled={!powered} onchange={(e)=>route(slot,'curve',Number(e.currentTarget.value))}>{#each modulation.curves as curve,c}<option value={c}>{curve}</option>{/each}</select></label>
          <button disabled={!powered||!r.source} aria-label={'Clear slot '+(slot+1)} onclick={()=>safe(()=>bridge.setRoute(slot,0,none,0,0))}>Clear</button>
        </div>
      {/each}
    </div>
    <details><summary>Macro target ranges</summary>
      {#each macroIndices as _,m}
        <h3>{state?.macros[m].label??('MACRO '+(m+1))}</h3><label>Label<input aria-label={'Macro '+(m+1)+' label'} value={state?.macros[m].label??('MACRO '+(m+1))} disabled={!powered} onchange={(event)=>safe(()=>bridge.setMacroLabel(m,event.currentTarget.value))}/></label>
        {#each Array.from({length:modulation.macroTargets},(_,i)=>i) as t}
          {@const item=state?.macros[m].targets[t]??{destination:none,low:0,high:1}}
          <div class="macro-target">
            <label>Target {t+1}<select aria-label={'Macro '+(m+1)+' target '+(t+1)} value={item.destination} disabled={!powered} onchange={(e)=>target(m,t,'destination',Number(e.currentTarget.value))}><option value={none}>Unassigned</option>{#each destinations as d}<option value={d.index}>{d.name}</option>{/each}</select></label>
            {#if item.destination<parameters.length}
              {@const p=parameters[item.destination]}
              <label>Low ({p.unit||'value'})<input aria-label={'Macro '+(m+1)+' target '+(t+1)+' low'} type="number" min={p.min} max={p.max} step="any" value={displayRange(item.low)} onchange={(e)=>target(m,t,'low',e.currentTarget.valueAsNumber)} /></label>
              <label>High ({p.unit||'value'})<input aria-label={'Macro '+(m+1)+' target '+(t+1)+' high'} type="number" min={p.min} max={p.max} step="any" value={displayRange(item.high)} onchange={(e)=>target(m,t,'high',e.currentTarget.valueAsNumber)} /></label>
            {/if}
          </div>
        {/each}
      {/each}
    </details>
  </section>
{/if}
