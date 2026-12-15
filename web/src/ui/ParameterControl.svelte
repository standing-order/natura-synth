<script lang="ts">
  import {onDestroy,tick} from 'svelte';
  import EngineNumber from './EngineNumber.svelte';
  import type { ParameterId } from '../generated/parameters';
  import {tokens} from '../generated/tokens';
  import {knobArc,knobPoint,knobRotation} from './geometry';
  import type {OscillatorStudy} from './oscillator-studies';
  type Definition = { id: ParameterId; name: string;shortName?:string; min: number; max: number; default:number;kind: string; step?:number; unit: string; skew: number; scale?: string; description: string; tip: string; options?: readonly {value: number; label: string}[]; marks?: readonly string[] };
  let { parameter, value, change, begin, end,configure,assign,numeric=false,revision=0,disabled=false,presentation='slider',size='m',label,botanical=false,botanicalVariant='organic' }: { parameter: Definition; value: number; change: (value: number) => void; begin: () => void; end: () => void;configure?:()=>void;assign?:(source:number)=>void;numeric?:boolean;revision?:number;disabled?:boolean;presentation?:'slider'|'knob';size?:'l'|'m'|'s';label?:string;botanical?:boolean;botanicalVariant?:OscillatorStudy } = $props();
  const uid=$props.id();
  let normalized = $derived(parameter.scale==='log'?Math.log(value/parameter.min)/Math.log(parameter.max/parameter.min):((value-parameter.min)/(parameter.max-parameter.min))**parameter.skew);
  let position = $derived(normalized*100);
  // Compare at engine precision, then give the select the original JSON option value.
  let selectedOption = $derived(parameter.options?.find(option=>Math.fround(option.value)===Math.fround(value)));
  let display = $derived(selectedOption?.label??(parameter.marks ? parameter.marks[Math.round(value)] : value.toLocaleString(undefined,{maximumFractionDigits: value<1?4:2})+(parameter.unit?' '+parameter.unit:'')));
  let legend=$derived(label??(presentation==='knob'?parameter.shortName??parameter.name:parameter.name));
  let strataLegend=$derived(legend.length<=3?legend:legend.charAt(0)+legend.slice(1).toLowerCase());
  // Static panel formatting and arc geometry only; full engine values retain their units below.
  let strataReadout=$derived(parameter.options||parameter.marks?display:value.toLocaleString(undefined,{maximumFractionDigits:2}));
  let faceValue=$derived(parameter.options||parameter.marks?display:
    value.toLocaleString(undefined,{maximumFractionDigits:Math.abs(value)>100?0:Math.abs(value)>=.1?2:3,useGrouping:false}));
  let strataZero=$derived(parameter.min<0&&parameter.max>0?((0-parameter.min)/(parameter.max-parameter.min))**parameter.skew:null);
  let editing=$state(false),draft=$state(''),tip=$state(false),dragging=$state(false);
  let root=$state<HTMLDivElement>(),tooltipNode=$state<HTMLElement>(),editorPanel=$state<HTMLDivElement>(),rangeInput=$state<HTMLInputElement>();let editor=$state<HTMLInputElement>();let tipTimer:ReturnType<typeof setTimeout>|undefined;
  let gesture=false,custom=false,right=false,moved=false,lastX=0,lastY=0,dragValue=0,faderTravel=0;
  function fromPosition(at: number) {const value=parameter.scale==='log'?parameter.min*(parameter.max/parameter.min)**at:parameter.min+at**(1/parameter.skew)*(parameter.max-parameter.min);return parameter.step?Math.round(value/parameter.step)*parameter.step:parameter.kind==='integer'?Math.round(value):value;}
  function finish(){window.removeEventListener('mousemove',move);window.removeEventListener('mouseup',stop);if(gesture){gesture=false;dragging=false;end();}}
  function start(event:MouseEvent){
    if(disabled)return;right=event.button===2;moved=false;
    if(event.ctrlKey||event.metaKey){event.preventDefault();void editValue();return;}
    gesture=true;dragging=true;begin();custom=presentation==='knob'||event.shiftKey||right;
    if(custom){event.preventDefault();const target=event.currentTarget as HTMLInputElement;target.focus({preventScroll:true});if('pointerId' in event)target.setPointerCapture((event as PointerEvent).pointerId);lastX=event.clientX;lastY=event.clientY;dragValue=normalized;
      // Convert the printed fader travel into screen pixels once per grab.
      faderTravel=0;
      if(parameter.id.startsWith('macro')){
        const track=parseFloat(getComputedStyle(target).getPropertyValue('--fader-travel'));
        if(track>0&&target.offsetHeight)faderTravel=track*target.getBoundingClientRect().height/target.offsetHeight;
      }
    }
  }
  function move(event:MouseEvent){if(!gesture||!custom)return;const dx=event.clientX-lastX,dy=lastY-event.clientY;lastX=event.clientX;lastY=event.clientY;if(dx||dy)moved=true;const delta=faderTravel?dy:Math.abs(dx)>Math.abs(dy)?dx:dy;dragValue=Math.max(0,Math.min(1,dragValue+delta/(faderTravel||tokens.interaction['drag-pixels'])*(event.shiftKey||right?tokens.interaction.fine:1)));change(fromPosition(dragValue));}
  // WebKit can omit the first pointerdown after native HTML drag-and-drop.
  // Compatibility mouse events preserve the same gesture rather than losing it.
  function mouseStart(event:MouseEvent){if(gesture||disabled||editing)return;start(event);if(gesture){window.addEventListener('mousemove',move);window.addEventListener('mouseup',stop,{once:true});}}
  function stop(){finish();if(right&&!moved)configure?.();}
  function wheel(event:WheelEvent){if(disabled)return;event.preventDefault();begin();change(fromPosition(Math.max(0,Math.min(1,normalized-Math.sign(event.deltaY)*tokens.interaction.wheel*(event.shiftKey?tokens.interaction.fine:1)))));end();}
  async function editValue(){if(disabled)return;finish();rangeInput?.focus({preventScroll:true});draft=String(value);editing=true;document.addEventListener('pointerdown',outside,true);document.addEventListener('mousedown',outside,true);await tick();if(editorPanel){editorPanel.showPopover();place(editorPanel);}editor?.focus();editor?.select();}
  function clearEditorListeners(){document.removeEventListener('pointerdown',outside,true);document.removeEventListener('mousedown',outside,true);}
  function outside(event:Event){if(root&&!root.contains(event.target as Node))closeEditor(false);}
  function closeEditor(restore=true){clearEditorListeners();editing=false;if(restore)void tick().then(()=>rangeInput?.focus({preventScroll:true}));}
  function place(node:HTMLElement){const control=root!.getBoundingClientRect(),box=node.getBoundingClientRect(),gap=parseFloat(tokens.space.sm);node.style.left=Math.max(gap,Math.min(window.innerWidth-box.width-gap,control.x+(control.width-box.width)/2))+'px';node.style.top=(control.top>box.height+gap?control.top-box.height-gap:Math.min(window.innerHeight-box.height-gap,control.bottom+gap))+'px';}
  function commit(){const number=Number(draft);if(draft.trim()&&Number.isFinite(number)&&number>=parameter.min&&number<=parameter.max){begin();change(number);end();closeEditor();}}
  function hover(event:PointerEvent){const node=event.currentTarget as HTMLElement;clearTimeout(tipTimer);tipTimer=setTimeout(async()=>{tip=true;await tick();if(!tooltipNode||!tip)return;tooltipNode.showPopover();place(tooltipNode);},tokens.interaction['tooltip-ms']);}
  function leave(){clearTimeout(tipTimer);tip=false;}
  onDestroy(()=>{clearEditorListeners();leave();finish();});
</script>
{#snippet machinedKnob()}
  <svg class="knob-art machined" class:stepped={!!parameter.options} viewBox="0 0 64 64" aria-hidden="true" data-mod-kind="knob">
    <defs>
      <linearGradient id={uid+'-bevel'} x1=".22" y1="0" x2=".8" y2="1">
        <stop stop-color="var(--color-metal)"/><stop offset=".5" stop-color="var(--color-line)"/><stop offset="1" stop-color="var(--color-skirt)"/>
      </linearGradient>
      <linearGradient id={uid+'-cap'} x1=".26" y1="0" x2=".6" y2="1">
        <stop stop-color="var(--instrument-dial-light)"/><stop offset="1" stop-color="var(--instrument-dial-dark)"/>
      </linearGradient>
    </defs>
    <path class="detent-track" d={knobArc(0,1)}/>
    <path class="value-arc" d={knobArc(strataZero??0,normalized)}/>
    {#if parameter.options}
      {#each parameter.options as option}
        {@const at=(option.value-parameter.min)/(parameter.max-parameter.min)}
        <path class="scale-index" d="M32 .5V3" transform={'rotate('+knobRotation(at)+' 32 32)'}/>
      {/each}
    {:else if size==='l'}
      <path class="dial-ticks" d={knobArc(0,1)} transform="translate(32 32) scale(1.16) translate(-32 -32)" pathLength="40"/>
    {/if}
    <circle cx="32" cy="33.5" r="22.5" fill="var(--color-skirt)"/>
    <circle cx="32" cy="32" r="22.5" fill={'url(#'+uid+'-bevel)'}/>
    <circle cx="32" cy="32" r="21" fill={'url(#'+uid+'-cap)'}/>
    <path class="dial-pointer" d="M32 11.5V26" transform={'rotate('+knobRotation(normalized)+' 32 32)'}/>
  </svg>
{/snippet}

{#snippet botanicalKnob()}
  <svg class="knob-art botanical-art" viewBox="0 0 64 64" aria-hidden="true" data-mod-kind="knob">
    {#if botanicalVariant==='strata'}
      <g class="strata-value-scale" transform="translate(32 32) scale(.85) translate(-32 -32)">
        <path class="detent-track" d={knobArc(0,1)}/>
        <path class="value-arc" d={knobArc(strataZero??0,normalized)}/>
      </g>
      {#if parameter.options}
        {#each parameter.options as option}
          {@const at=(option.value-parameter.min)/(parameter.max-parameter.min)}
          {@const a=knobPoint(at,26)}{@const b=knobPoint(at,29)}
          <path class="strata-detent" class:current={option===selectedOption} d={'M'+a.x+' '+a.y+'L'+b.x+' '+b.y}/>
        {/each}
      {/if}
      {#if strataZero!==null}{@const zero=knobPoint(strataZero,23)}<circle class="strata-zero" cx={zero.x} cy={zero.y} r="1"/>{/if}
      <path class="stone-base" d="M32 13C44 12 53 21 53 33C54 45 45 55 33 55C20 56 10 47 11 34C10 22 19 13 32 13Z"/>
      <path class="stone-face" d="M32 11C44 10 52 19 52 31C53 43 44 53 32 53C20 54 11 45 12 32C11 20 20 11 32 11Z"/>
      <path class="stone-highlight" d="M18 23Q22 16 30 16"/>
      <path class="seed-pointer" d="M32 34V17" transform={'rotate('+knobRotation(normalized)+' 32 32)'}/>
    {:else}
    <defs><linearGradient id={uid+'-stone'} x1="0" y1="0" x2=".8" y2="1"><stop class="stone-top"/><stop class="stone-bottom" offset="1"/></linearGradient></defs>
    <path class="detent-track" d={knobArc(0,1)}/>
    <path class="value-arc" d={knobArc(0,normalized)}/>
    {#each [.16,.40,.65,.88] as at}
      {#if normalized>=at}{@const point=knobPoint(at)}<path class="value-leaf" d="M0 0C-5-1-7-6-6-9C0-8 3-4 0 0Z" transform={'translate('+point.x+' '+point.y+') rotate('+(-135+at*270)+')'}/>{/if}
    {/each}
    {#if botanicalVariant==='rhizome'}
      <path class="stone-base" d="M30 12C46 14 55 27 51 40C46 54 31 59 19 53C5 44 10 27 17 18C21 13 26 10 30 12Z"/>
      <path class="stone-face" fill={'url(#'+uid+'-stone)'} d="M30 9C46 11 54 24 50 37C45 51 30 56 18 50C4 41 9 24 16 15C21 10 26 7 30 9Z"/>
      <path class="stone-highlight" d="M17 28C18 19 25 14 32 14M44 36Q41 44 34 46"/>
    {:else}
      <path class="stone-base" d="M32 11C44 9 54 19 54 32C56 45 46 56 33 56C19 58 9 47 10 34C8 21 18 12 32 11Z"/>
      <path class="stone-face" fill={'url(#'+uid+'-stone)'} d="M32 10C43 8 52 18 52 30C54 42 45 53 33 53C20 55 11 45 12 32C10 20 19 11 32 10Z"/>
      <path class="stone-highlight" d="M17 24Q20 15 29 15"/>
    {/if}
    <g transform={'rotate('+knobRotation(normalized)+' 32 32)'}><path class="seed-pointer" d="M32 34Q30 26 32 17"/><path class="seed-tip" d="M32 23C26 22 26 17 27 15C32 15 35 20 32 23Z"/></g>
    {/if}
  </svg>
{/snippet}
<div bind:this={root} class="parameter" class:hardware={presentation==='knob'} class:dragging data-size={size} data-parameter={parameter.id}
  onfocusin={()=>{if(numeric)begin();}} onfocusout={()=>{if(numeric)end();}} role="group" aria-label={parameter.name+' control'} aria-describedby={uid+'-help'}
  onpointerenter={hover} onpointerleave={leave}
  oncontextmenu={(event)=>{if(configure&&!editing){event.preventDefault();if(!right)configure();}}}
  ondragover={(event)=>{if(assign&&event.dataTransfer?.types.includes('application/x-natura-source'))event.preventDefault();}}
  ondrop={(event)=>{const text=event.dataTransfer?.getData('application/x-natura-source');if(assign&&text){event.preventDefault();assign(Number(text));}}}>
  <span class="sr-only" id={uid+'-help'}>{parameter.tip||parameter.description}</span>
  {#if configure}<button class="configure-control" aria-label={'Configure '+parameter.name} onclick={configure}>•••</button>{/if}
  {#if parameter.kind === 'switch'}
    <label class="switch-label"><input type="checkbox" {disabled} aria-label={parameter.name} checked={value>0.5} onchange={(e)=>{begin();change(e.currentTarget.checked?parameter.max:parameter.min);end();}} />
      {#if botanical}<svg class="switch-art botanical-switch" viewBox="0 0 40 40" aria-hidden="true"><path class="switch-pod" d={botanicalVariant==='strata'?'M12 11C20 10 33 10 35 18C39 29 29 31 19 30C8 32 3 28 4 20C4 15 7 12 12 11Z':'M8 10C17 7 33 9 35 18C38 29 24 31 13 30C2 31 1 14 8 10Z'}/>{#if botanicalVariant!=='strata'}<path class="switch-stem" d="M9 22Q20 17 31 19"/>{/if}<circle cx={value>.5?28:12} cy="20" r="6"/></svg>{:else}<svg class="switch-art" viewBox="0 0 40 24" aria-hidden="true"><rect x="1" y="1" width="38" height="22" rx="11"/><circle cx={value>0.5?28:12} cy="12" r="7" /></svg>{/if}
      <span>{botanical&&botanicalVariant==='strata'?strataLegend:legend}</span><span class="on-label" aria-hidden="true">{value>.5?'ON':'OFF'}</span>
    </label>
  {:else if parameter.options}
    <label><span>{botanical&&botanicalVariant==='strata'?strataLegend:legend}</span>
      <div class:rotary-select={presentation==='knob'}>
        {#if presentation==='knob'}{#if botanical}{@render botanicalKnob()}{:else}{@render machinedKnob()}{/if}{/if}
        <select {disabled} aria-label={parameter.name} value={selectedOption?.value??value} onchange={(e)=>{begin();change(Number(e.currentTarget.value));end();}}>{#each parameter.options as option}<option value={option.value}>{option.label}</option>{/each}</select>
      </div>
      {#if presentation==='knob'}<output class="detent-value" aria-hidden="true">{display}</output>{/if}
    </label>
  {:else if numeric}
    <label><span>{legend}</span><EngineNumber label={parameter.name} min={parameter.min} max={parameter.max} step={parameter.step??'any'} {value} {revision} {change} {disabled} /></label>
  {:else}
    <label><span>{botanical&&botanicalVariant==='strata'?strataLegend:legend}</span><output class="control-value" aria-hidden="true">{botanical&&botanicalVariant==='strata'?strataReadout:presentation==='knob'&&parameter.id!=='clock.tempo'?faceValue:display}</output>
      <div class={presentation==='knob'?'knob-control':'slider-control'}
        style:--fader-position={parameter.id.startsWith('macro')?position+'%':undefined}>
        {#if presentation==='knob'}
          {#if botanical}{@render botanicalKnob()}{:else}{@render machinedKnob()}{/if}
          <svg class="knob-overlay" viewBox="0 0 64 64" aria-hidden="true"><path class="mod-range" d=""/></svg><svg class="mod-live knob-live" viewBox="0 0 64 64" aria-hidden="true" visibility="hidden"><circle cx="32" cy="5" r="2"/></svg>
        {:else}<svg viewBox="0 0 112 24" preserveAspectRatio="none" aria-hidden="true"><path d="M6 12H106"/><path class="fill" d={'M6 12H'+(6+position)}/><path class="mod-range" d=""/><circle cx={6+position} cy="12" r="5"/></svg><svg class="mod-live" viewBox="0 0 112 24" preserveAspectRatio="none" aria-hidden="true" visibility="hidden"><circle cx="0" cy="0" r="3"/></svg>{/if}
        <input bind:this={rangeInput} type="range" {disabled} aria-label={parameter.name} aria-valuetext={display} min="0" max="1" step="any" value={normalized}
          onpointerdown={start} onmousedown={mouseStart} onpointermove={move} onpointerup={stop} onpointercancel={finish} onlostpointercapture={finish}
          onkeydown={(event)=>{if(event.key==='ContextMenu'||event.shiftKey&&event.key==='F10'){event.preventDefault();configure?.();}else begin();}} onkeyup={end} onblur={()=>{finish();end();}} onwheel={wheel}
          oninput={(e)=>change(fromPosition(e.currentTarget.valueAsNumber))} ondblclick={()=>{begin();change(parameter.default);end();}} />
      </div>
    </label>
  {/if}
  <small title={parameter.tip}>{parameter.description}</small>
  {#if tip&&!editing}<span bind:this={tooltipNode} class="parameter-tooltip" role="tooltip" popover="manual"><strong>{parameter.name} · {display}</strong><span>{parameter.tip||parameter.description}</span></span>{/if}
  {#if editing}<div bind:this={editorPanel} popover="manual" role="dialog" aria-label={'Type '+parameter.name} aria-modal="false" tabindex="-1" onkeydown={(event)=>{if(event.key==='Escape'){event.preventDefault();event.stopPropagation();closeEditor();}}} onfocusout={(event)=>{if(event.relatedTarget&&editorPanel&&!editorPanel.contains(event.relatedTarget as Node))closeEditor(false);}} class="value-editor"><form onsubmit={(event)=>{event.preventDefault();commit();}}><label>{parameter.name}<input bind:this={editor} aria-label={'Type '+parameter.name} type="number" min={parameter.min} max={parameter.max} step={parameter.step??'any'} value={draft} oninput={(event)=>draft=event.currentTarget.value} onkeydown={(event)=>{event.stopPropagation();if(event.key==='Escape'){event.preventDefault();closeEditor();}}} /></label><button>Set</button><button type="button" onclick={()=>closeEditor()}>Cancel</button></form></div>{/if}
</div>
