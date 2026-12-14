<script lang="ts">
  import {tick} from 'svelte';
  import {parameters} from '../generated/parameters';
  import {modulation} from '../generated/modulation';
  import type {EngineBridge,ModulationState} from '../bridge/EngineBridge';
  import ParameterControl from './ParameterControl.svelte';
  let {bridge,state:matrix,powered,values,change,safe,macrosOnly=false,configure,registerSource}: {bridge:EngineBridge;state?:ModulationState;powered:boolean;values:number[];change:(index:number,value:number)=>void;safe:(action:()=>void)=>void;macrosOnly?:boolean;configure?:(index:number)=>void;registerSource?:(node:HTMLSpanElement,index:number)=>{destroy:()=>void}}=$props();
  function meter(node:HTMLSpanElement,index:number){return registerSource?.(node,index);}
  const destinations=parameters.map((p,index)=>({...p,index})).filter(p=>p.modulatable);
  const macroIndices=parameters.map((p,index)=>p.group==='Macros'?index:-1).filter(i=>i>=0);
  const amountIndices=parameters.map((p,index)=>p.group==='Matrix'?index:-1).filter(i=>i>=0);
  const none=parameters.length;
  const displayRange=(value:number)=>Number(value.toPrecision(10));
  function route(slot:number,field:'source'|'destination'|'via'|'curve',value:number){const r={source:0,destination:none,via:0,curve:0,...bridge.getModulationState()?.routes[slot],[field]:value};safe(()=>bridge.setRoute(slot,r.source,r.destination,r.via,r.curve));}
  function target(m:number,t:number,field:'destination'|'low'|'high',value:number){const old=bridge.getModulationState()?.macros[m].targets[t]??{destination:none,low:0,high:1};const next={...old,[field]:value};if(field==='destination'&&value<parameters.length){next.low=values[value];next.high=parameters[value].max;}safe(()=>bridge.setMacroTarget(m,t,next.destination,next.low,next.high));}
  const destinationGroups=Array.from(new Set(destinations.map(p=>p.group)),name=>({
    name,items:destinations.filter(p=>p.group===name)
  }));
  const sources=modulation.sources.filter(s=>s.id!==0);
  const slots=Array.from({length:modulation.slots},(_,i)=>i);
  const targets=Array.from({length:modulation.macroTargets},(_,i)=>i);
  const rowsPerPage=4;
  let showMacros=$state(false),macro=$state(0),selectedSource=$state<number|null>(null);
  let picker=$state<HTMLSelectElement>(),table=$state<HTMLDivElement>();
  let sourceNode:HTMLButtonElement|undefined;
  let source=$derived(sources.find(s=>s.id===selectedSource));
  let used=$derived(matrix?.routes.filter(entry=>entry.source).length??0);
  $effect(()=>{if(!powered)selectedSource=null;});
  async function chooseSource(id:number,node:HTMLButtonElement){
    if(id===selectedSource){cancel();return;}
    sourceNode=node;selectedSource=id;await tick();picker?.focus();
  }
  function cancel(){selectedSource=null;sourceNode?.focus();}
  function jump(slot:number){
    if(!table)return;
    table.scrollTop=Math.floor(slot/rowsPerPage)*table.clientHeight;
    table.querySelector<HTMLSelectElement>('[data-slot="'+slot+'"]')?.focus({preventScroll:true});
  }
  function connect(destination:number){
    if(!source||destination===none)return;
    const firstFree=bridge.getModulationState()?.routes.findIndex(entry=>!entry.source)??-1;
    const id=source.id;
    safe(()=>{
      bridge.assignModulation(id,destination);
      selectedSource=null;
      if(firstFree>=0)jump(firstFree);
    });
  }
</script>

{#snippet options()}
  {#each destinationGroups as group}
    <optgroup label={group.name}>{#each group.items as d}<option value={d.index}>{d.name}</option>{/each}</optgroup>
  {/each}
{/snippet}
{#if macrosOnly}
  <section class="macro-bar" aria-label="Performance macros">
    {#each macroIndices as index,m}
      <div class="macro-knob">
        <ParameterControl parameter={parameters[index]} value={values[index]} change={(value)=>change(index,value)} begin={()=>bridge.beginGesture(parameters[index].id)} end={()=>bridge.endGesture(parameters[index].id)} configure={configure?()=>configure(index):undefined} />
        <label>Label<input aria-label={'Macro '+(m+1)+' label'} value={matrix?.macros[m].label??('MACRO '+(m+1))} disabled={!powered} onchange={(e)=>safe(()=>bridge.setMacroLabel(m,e.currentTarget.value))} /></label>
      </div>
    {/each}
  </section>
{:else}
  <section class="routing" aria-labelledby="modulation-title">
    <h2 id="modulation-title">Modulation</h2>
    <div class="sources">
      <div class="switcher">
        <button aria-pressed={!showMacros} onclick={()=>showMacros=false}>Source jacks</button>
        <button aria-pressed={showMacros} onclick={()=>{showMacros=true;selectedSource=null;}}>Macro target ranges</button>
      </div>
      {#if !showMacros}
        <div class="jacks" role="group" aria-label="Modulation source jacks">
          {#each sources as s}
            {@const routed=matrix?.routes.some(r=>r.source===s.id||r.via===s.id)}
            <button class="jack" class:routed class:clock={s.key.startsWith('Lfo')||s.key.startsWith('Seq')}
              class:expression={s.key.startsWith('Mpe')||s.key.includes('Pressure')||s.key.includes('touch')}
              draggable={powered} disabled={!powered} aria-label={s.name+' source jack'}
              aria-pressed={s.id===selectedSource} title={'Drag '+s.name+' to a knob or click to choose a destination'}
              ondragstart={(e)=>{selectedSource=null;e.dataTransfer?.setData('application/x-natura-source',String(s.id));if(e.dataTransfer)e.dataTransfer.effectAllowed='copy';}}
              onclick={e=>chooseSource(s.id,e.currentTarget)}>
              <svg viewBox="0 0 16 16" aria-hidden="true"><circle cx="8" cy="8" r="6.5"/><circle cx="8" cy="8" r="2.5"/></svg>
              {s.name}
              {#if routed}
                <span class="source-meter" role="meter" use:meter={s.id} data-source={s.id} aria-valuemin={s.min}
                  aria-valuemax={s.max===s.min?s.max+1:s.max} aria-valuenow={s.min>0?s.min:0}
                  aria-label={s.name+' live source'}><i></i></span>
              {/if}
            </button>
          {/each}
        </div>
      {:else}
        <div class="macro-editor">
          <div class="macro-labels" role="group" aria-label="Edit macro labels and select targets">
            {#each macroIndices as _,m}
              <div class:active={macro===m}>
                <button aria-label={'Edit Macro '+(m+1)+' targets'} aria-pressed={macro===m} onclick={()=>macro=m}>{m+1}</button>
                <input type="text" aria-label={'Macro '+(m+1)+' label'} value={matrix?.macros[m].label??('MACRO '+(m+1))}
                  disabled={!powered} onfocus={()=>macro=m}
                  onchange={e=>safe(()=>bridge.setMacroLabel(m,e.currentTarget.value))}/>
              </div>
            {/each}
          </div>
          <div class="target-heading" aria-hidden="true"><span>Macro {macro+1} targets</span><span>Low</span><span>High</span></div>
          {#key macro}
            <div class="targets">
              {#each targets as t}
                {@const item=matrix?.macros[macro].targets[t]??{destination:none,low:0,high:1}}
                {@const label='Macro '+(macro+1)+' target '+(t+1)}
                <div class="target">
                  <label>{t+1}<select aria-label={label} value={item.destination} disabled={!powered}
                    onchange={e=>target(macro,t,'destination',Number(e.currentTarget.value))}>
                    <option value={none}>Unassigned</option>{@render options()}
                  </select></label>
                  {#if item.destination<none}
                    {@const p=parameters[item.destination]}
                    {#each ['low','high'] as limit}
                      {@const bound=limit==='low'?'low':'high'}
                      <label>
                        <input aria-label={label+' '+bound} type="number" min={p.min} max={p.max} step="any"
                          value={displayRange(item[bound])} disabled={!powered}
                          onchange={e=>target(macro,t,bound,e.currentTarget.valueAsNumber)}/>
                        {p.unit}
                      </label>
                    {/each}
                  {/if}
                </div>
              {/each}
            </div>
          {/key}
        </div>
      {/if}
    </div>
    <div class="routes" data-matrix>
      <div class="route-heading">
        <h3>Routes <span>{used} / {modulation.slots}</span></h3>
        {#if source}
          {#if used<modulation.slots}
            <label>{source.name} →
              <select bind:this={picker} aria-label={'Route '+source.name+' to'} value={none}
                onchange={e=>connect(Number(e.currentTarget.value))} onkeydown={e=>{if(e.key==='Escape')cancel();}}>
                <option value={none}>Choose a destination</option>{@render options()}
              </select>
            </label>
          {:else}<span role="status">Clear a slot to add a route.</span>{/if}
          <button onclick={cancel}>Cancel</button>
        {:else}
          <p>{showMacros?'Select a macro number to edit its ranges.':'Drag a jack to a knob or click it to choose a destination.'}</p>
          <div class="jump" role="group" aria-label="Jump to matrix slots">
            {#each slots.filter(n=>n%rowsPerPage===0) as base}
              <button disabled={!powered} onclick={()=>jump(base)}>{base+1}–{base+rowsPerPage}</button>
            {/each}
          </div>
        {/if}
      </div>
      <div class="columns" aria-hidden="true"><span>#</span><span>Source</span><span>Destination</span><span>Amount</span><span>Via</span><span>Curve</span></div>
      <div class="rows" role="group" aria-label="16-slot modulation matrix" bind:this={table}>
        {#each slots as slot}
          {@const r=matrix?.routes[slot]??{source:0,destination:none,via:0,curve:0}}
          {@const amount=amountIndices[slot]}
          {@const label='Slot '+(slot+1)+' '}
          <div class="route" class:assigned={r.source!==0} data-testid={'matrix-slot-'+(slot+1)}>
            <span class="id">{String(slot+1).padStart(2,'0')}</span>
            <select data-slot={slot} aria-label={label+'source'} value={r.source} disabled={!powered}
              onchange={e=>route(slot,'source',Number(e.currentTarget.value))}>
              {#each modulation.sources as s}<option value={s.id}>{s.name}</option>{/each}
            </select>
            <select aria-label={label+'destination'} value={r.destination} disabled={!powered}
              onchange={e=>route(slot,'destination',Number(e.currentTarget.value))}>
              <option value={none}>Choose a control</option>{@render options()}
            </select>
            <ParameterControl parameter={parameters[amount]} value={values[amount]} disabled={!powered}
              change={value=>change(amount,value)} begin={()=>bridge.beginGesture(parameters[amount].id)}
              end={()=>bridge.endGesture(parameters[amount].id)} configure={configure?()=>configure(amount):undefined} />
            <select aria-label={label+'via'} value={r.via} disabled={!powered}
              onchange={e=>route(slot,'via',Number(e.currentTarget.value))}>
              {#each modulation.sources as s}<option value={s.id}>{s.id===0?'Unity':s.name}</option>{/each}
            </select>
            <select aria-label={label+'curve'} value={r.curve} disabled={!powered}
              onchange={e=>route(slot,'curve',Number(e.currentTarget.value))}>
              {#each modulation.curves as curve,c}<option value={c}>{curve}</option>{/each}
            </select>
            <button disabled={!powered||!r.source} aria-label={'Clear slot '+(slot+1)} title={'Clear slot '+(slot+1)} onclick={()=>safe(()=>bridge.setRoute(slot,0,none,0,0))}>×</button>
          </div>
        {/each}
      </div>
    </div>
  </section>
{/if}

<style>
  .routing {
    display:grid;grid-template-columns:37% 1fr;gap:var(--space-md);height:100%;
    --route-columns:var(--size-hit) 1.1fr 1.5fr 1.8fr 1.1fr 1fr var(--size-hit);
    --target-columns:1.8fr 1fr 1fr;
  }
  .sources,.routes,.macro-editor {min-height:0;display:flex;flex-direction:column;gap:var(--space-xs);}
  .sources {border-right:var(--size-rule) solid var(--color-line);padding-right:var(--space-sm);}
  .switcher,.route-heading,.route-heading label,.jump,.macro-labels,.macro-labels>div,.target label {
    display:flex;align-items:center;flex-direction:row;gap:var(--space-xs);
  }
  .routing button {font:var(--size-small) var(--font-legend);height:var(--size-hit);padding-block:0;}
  .routing .switcher button {text-transform:uppercase;letter-spacing:var(--size-labelTrack);color:var(--color-muted);background:none;border-color:transparent;border-bottom-color:var(--color-line);}
  .routing .switcher button[aria-pressed="true"] {color:var(--color-active);border-bottom-color:currentColor;}
  .jacks {
    display:grid;grid-auto-flow:column;grid-template-columns:1fr 1.28fr 1.2fr 1fr;grid-template-rows:repeat(7,var(--size-hit));
  }
  .routing .jack {
    --jack-ink:var(--color-mod);
    position:relative;justify-content:start;gap:var(--space-xs);padding:0 var(--space-xs);
    border-color:transparent;letter-spacing:normal;white-space:nowrap;background:transparent;
  }
  .jack:enabled {cursor:grab;}
  .routing .jack.clock {--jack-ink:var(--color-time);}
  .routing .jack.expression {--jack-ink:var(--color-active);}
  .jack:enabled:active {cursor:grabbing;}
  .jack svg {color:var(--jack-ink);width:var(--size-section);height:var(--size-section);flex:none;stroke-width:1.5;fill:var(--color-lcd);}
  .jack circle+circle {fill:var(--color-muted);stroke:none;}
  .routing .jack.routed {background:var(--color-panel);}
  .jack.routed circle+circle {fill:currentColor;}
  .jack .source-meter {position:absolute;inset:auto var(--space-sm) 0 var(--space-xl);width:auto;height:var(--size-focus);}
  .source-meter i {background:var(--jack-ink);}
  .route-heading {gap:var(--space-sm);}
  .route-heading h3,.columns,.target-heading {letter-spacing:var(--size-labelTrack);text-transform:uppercase;color:var(--color-muted);}
  .route-heading h3 {font:var(--size-section) var(--font-legend);color:var(--color-text);margin-right:auto;}
  .route-heading h3 span,.id {font:var(--size-legend) var(--font-mono);color:var(--color-muted);}
  .route-heading h3 span {margin-left:var(--space-sm);}
  .route-heading p {font:var(--size-small) var(--font-body);color:var(--color-muted);}
  .route-heading label {color:var(--color-mod);font-size:var(--size-section);}
  .route-heading label select {width:var(--size-scope);}
  .jump button {font:var(--size-scale) var(--font-mono);padding-inline:var(--space-xs);letter-spacing:normal;}
  .columns,.route,.target-heading,.target {display:grid;grid-template-columns:var(--route-columns);gap:var(--space-sm);align-items:center;padding-inline:var(--space-xs);}
  .columns,.target-heading {margin-top:var(--space-xs);}
  .rows,.targets {overflow:auto;min-height:0;scrollbar-width:thin;scroll-padding-block:var(--space-xs);}
  .rows {display:grid;grid-auto-rows:25%;flex:1;}
  .route {border-bottom:var(--size-rule) solid var(--color-line);}
  .route.assigned {background:var(--color-panel);}
  .route.assigned .id {color:var(--color-mod);}
  .route select,.target select,.macro-labels input,.target input,.route-heading select {font:var(--size-small) var(--font-body);width:100%;}
  .route:not(.assigned) select {color:var(--color-muted);}
  .route>button {font:var(--size-preset) var(--font-body);padding:0;}
  .route :global(.parameter>small),.route :global(.parameter>label>span) {display:none;}
  .route :global(.parameter>label) {display:flex;flex-direction:row;align-items:center;padding-right:var(--size-hit);}
  .route :global(.parameter>.configure-control) {width:var(--size-hit);height:var(--size-hit);padding:0;background:none;border:0;color:var(--color-muted);}
  .route :global(.parameter>.configure-control:focus-visible),.route :global(.parameter>.configure-control:hover) {color:var(--color-active);}
  .route :global(.control-value) {width:var(--size-control);order:1;text-align:center;font:var(--size-legend) var(--font-mono);}
  .route :global(.slider-control) {height:var(--size-hit);flex:1;}
  .route :global(.slider-control svg),.route :global(.slider-control input) {height:var(--size-hit);min-height:var(--size-hit);}
  .route :global(.slider-control::after) {content:"";position:absolute;top:25%;bottom:25%;left:50%;width:var(--size-rule);background:var(--color-muted);pointer-events:none;}
  .route :global(.slider-control svg .fill),.route :global(.slider-control svg circle) {stroke:var(--color-mod);}
  .route :global(.slider-control svg circle) {fill:var(--color-mod);}
  .macro-editor {flex:1;}
  .macro-labels {padding:var(--space-xs);}
  .macro-labels>div {flex:1;gap:0;border-bottom:var(--size-focus) solid transparent;}
  .macro-labels .active {border-color:var(--color-active);}
  .macro-labels button {padding:0;width:var(--size-hit);}
  .target-heading,.target {grid-template-columns:var(--target-columns);}
  .targets {display:grid;grid-auto-rows:calc(100% / 3);flex:1;}
  .target label {color:var(--color-muted);font-family:var(--font-mono);}
</style>
