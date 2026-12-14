<script lang="ts">
  import {parameters} from '../generated/parameters';
  import ParameterControl from './ParameterControl.svelte';
  import type {OscillatorStudy} from './oscillator-studies';
  let {ids,values,change,begin,end,configure,assign,registerMod,disabled=false,size='m',large=[],small=[],className='',labels={},botanical=false,botanicalVariant='organic'}:{ids:readonly string[];values:number[];change:(index:number,value:number)=>void;begin:(index:number)=>void;end:(index:number)=>void;configure:(index:number)=>void;assign:(index:number,source:number)=>void;registerMod:(node:HTMLElement,index:number)=>{destroy:()=>void};disabled?:boolean;size?:'l'|'m'|'s';large?:string[];small?:string[];className?:string;labels?:Record<string,string>;botanical?:boolean;botanicalVariant?:OscillatorStudy}=$props();
  function panelLegend(p:typeof parameters[number]){
    if(labels[p.id])return labels[p.id];
    if(p.group==='MIDI'||p.id==='master.reference'||className==='settings-controls')return p.name;
    if(className==='deck-knobs'){
      if(p.group==='Filter 2'||p.group==='Arpeggiator')return p.name.replace(p.group+' ','');
      if(!['LFO 1','LFO 2','Mod Envelope'].includes(p.group))return p.name
        .replace(/oscillator/i,'Osc').replace(' contour Velocity',' velocity').replace('Classic ','');
    }
  }
  let indices=$derived(ids.map(id=>{const index=parameters.findIndex(p=>p.id===id);if(index<0)throw new Error('Unknown panel control '+id);return index;}));
</script>
<div class={'control-bank '+className}>
  {#each indices as index}
    <div use:registerMod={index}><ParameterControl {botanical} {botanicalVariant} parameter={parameters[index]} value={values[index]} disabled={disabled||(['clock.tempo','clock.send'].includes(parameters[index].id)&&values[parameters.findIndex(p=>p.id==='clock.source')]>.5)} presentation="knob" label={panelLegend(parameters[index])} size={large.includes(parameters[index].id)?'l':small.includes(parameters[index].id)?'s':size}
      change={(value)=>change(index,value)} begin={()=>begin(index)} end={()=>end(index)} configure={()=>configure(index)} assign={parameters[index].modulatable?(source)=>assign(index,source):undefined}/></div>
  {/each}
</div>
