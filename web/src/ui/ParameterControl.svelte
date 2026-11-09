<script lang="ts">
  import EngineNumber from './EngineNumber.svelte';
  import type { ParameterId } from '../generated/parameters';
  type Definition = { id: ParameterId; name: string; min: number; max: number; default:number;kind: string; step?:number; unit: string; skew: number; scale?: string; description: string; tip: string; options?: readonly {value: number; label: string}[]; marks?: readonly string[] };
  let { parameter, value, change, begin, end,configure,assign,numeric=false,revision=0,disabled=false }: { parameter: Definition; value: number; change: (value: number) => void; begin: () => void; end: () => void;configure?:()=>void;assign?:(source:number)=>void;numeric?:boolean;revision?:number;disabled?:boolean } = $props();
  let normalized = $derived(parameter.scale==='log'?Math.log(value/parameter.min)/Math.log(parameter.max/parameter.min):((value-parameter.min)/(parameter.max-parameter.min))**parameter.skew);
  let position = $derived(normalized*100);
  function fromPosition(position: number) {const value=parameter.scale==='log'?parameter.min*(parameter.max/parameter.min)**position:parameter.min+position**(1/parameter.skew)*(parameter.max-parameter.min);return parameter.step?Math.round(value/parameter.step)*parameter.step:parameter.kind==='integer'?Math.round(value):value;}
  let display = $derived(parameter.marks ? parameter.marks[Math.round(value)] : value.toLocaleString(undefined,{maximumFractionDigits: value<1?4:2})+(parameter.unit?' '+parameter.unit:''));
</script>
<div class="parameter" onfocusin={()=>{if(numeric)begin();}} onfocusout={()=>{if(numeric)end();}} role="group" aria-label={parameter.name+' control'}
  oncontextmenu={(event)=>{if(configure){event.preventDefault();configure();}}}
  ondragover={(event)=>{if(assign&&event.dataTransfer?.types.includes('application/x-natura-source'))event.preventDefault();}}
  ondrop={(event)=>{const text=event.dataTransfer?.getData('application/x-natura-source');if(assign&&text){event.preventDefault();assign(Number(text));}}}>
  {#if configure}<button class="configure-control" aria-label={'Configure '+parameter.name} onclick={configure}>•••</button>{/if}
  {#if parameter.kind === 'switch'}
    <label class="switch-label">
      <input type="checkbox" {disabled} aria-label={parameter.name} checked={value>0.5} onchange={(e)=>change(e.currentTarget.checked?parameter.max:parameter.min)} />
      <svg class="switch-art" viewBox="0 0 40 24" aria-hidden="true"><rect x="1" y="1" width="38" height="22" rx="3" /><circle cx={value>0.5?28:12} cy="12" r="7" /></svg>
      <span>{parameter.name}</span>
    </label>
  {:else if parameter.options}
    <label><span>{parameter.name}</span>
      <select {disabled} aria-label={parameter.name} value={value} onchange={(e)=>change(Number(e.currentTarget.value))}>
        {#each parameter.options as option}<option value={option.value}>{option.label}</option>{/each}
      </select>
    </label>
  {:else if numeric}
    <label><span>{parameter.name}</span><EngineNumber label={parameter.name} min={parameter.min} max={parameter.max} step={parameter.step??'any'} {value} {revision} {change} {disabled} /></label>
  {:else}
    <label><span>{parameter.name}</span><output>{display}</output>
      <div class="slider-control">
        <svg viewBox="0 0 112 24" preserveAspectRatio="none" aria-hidden="true"><path d="M6 12H106" /><path class="fill" d={'M6 12H'+(6+position)} /><path class="mod-range" d="" /><circle cx={6+position} cy="12" r="5" /><circle class="mod-live" cx="6" cy="6" r="3" visibility="hidden" /></svg>
        <input type="range" {disabled} aria-label={parameter.name} aria-valuetext={display} min="0" max="1" step="any" value={normalized}
          onpointerdown={begin} onpointerup={end} onpointercancel={end} onkeydown={begin} onkeyup={end} onblur={end}
          oninput={(e)=>change(fromPosition(e.currentTarget.valueAsNumber))} ondblclick={()=>change(parameter.default)} />
      </div>
    </label>
  {/if}
  <small title={parameter.tip}>{parameter.description}</small>
</div>
