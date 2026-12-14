<script lang="ts">
  import {parameters} from '../generated/parameters';
  let {group,values}:{group:'filterenv'|'ampenv'|'modenv';values:number[]}=$props();
  // Schematic of dial positions, not an audio or time-domain simulation.
  function position(part:string){
    const i=parameters.findIndex(p=>p.id===group+'.'+part);
    const p=parameters[i];
    return ((values[i]-p.min)/(p.max-p.min))**p.skew;
  }
  let attack=$derived(4+position('attack')*30);
  let decay=$derived(attack+6+position('decay')*30);
  let sustain=$derived(21-position('sustain')*18);
  let release=$derived(110-position(group!=='modenv'&&position('releasetie')?'decay':'release')*28);
  let trace=$derived('M1 22L'+attack+' 2Q'+(attack+2)+' '+sustain+' '+decay+' '+sustain+'H'+release+'Q'+(release+2)+' 22 118 22');
</script>
<svg class="contour-diagram" viewBox="0 0 120 24" aria-hidden="true">
  <path d={trace+'Z'} fill="currentColor" opacity=".12"/>
  <path d={trace} fill="none" stroke="currentColor" stroke-width="1.5"/>
  {#each [[attack,2],[decay,sustain],[release,sustain]] as at}
    <circle cx={at[0]} cy={at[1]} r="2" fill="currentColor"/>
  {/each}
</svg>
