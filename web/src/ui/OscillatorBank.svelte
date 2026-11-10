<script lang="ts">
  import type {ComponentProps} from 'svelte';
  import ControlBank from './ControlBank.svelte';
  type Props = Pick<ComponentProps<typeof ControlBank>, 'values'|'change'|'begin'|'end'|'configure'|'assign'|'registerMod'> & {organic?:boolean};
  let {values,change,begin,end,configure,assign,registerMod,organic=false}:Props=$props();
  const rows = [
    ['osc1.range','osc1.shape','osc1.width','osc1.fm'],
    ['osc2.range','osc2.tune','osc2.shape','osc2.width','osc2.sync'],
    ['osc3.range','osc3.tune','osc3.shape','osc3.width','osc3.keyboard'],
  ];
</script>

<section class="hardware-section oscillator-bank" class:organic-oscillators={organic} aria-label="Oscillator bank">
  {#if organic}
    <div class="growth-header"><span class="growth-kicker">SOUND SOURCE</span><h2>Oscillators</h2><span class="growth-count">01—03</span></div>
    <svg class="growth-spine" viewBox="0 0 360 380" preserveAspectRatio="none" aria-hidden="true">
      <path class="root-shadow" d="M23 377C11 340 34 306 24 274S12 218 25 188S15 131 25 101S26 66 37 43"/>
      <path class="root-stem" d="M23 377C11 340 34 306 24 274S12 218 25 188S15 131 25 101S26 66 37 43"/>
      <path class="root-branch" d="M23 92Q32 84 47 91M23 192Q31 184 47 191M23 292Q31 284 47 291M23 355Q40 347 52 353M22 365Q13 354 8 354"/>
      <path class="root-leaf" d="M24 148C9 143 9 134 11 129C23 131 28 139 24 148ZM23 248C6 245 8 234 11 229C23 231 28 239 23 248ZM24 338C37 337 43 329 41 324C30 325 23 330 24 338Z"/>
      <path class="root-vein" d="M24 148L14 134M23 248L14 234M24 338L38 328"/>
    </svg>
  {/if}
  <div class="section-body">
    {#each rows as ids,at}
      <div class="oscillator-row">
        <h3>{#if organic}<span class="oscillator-number">0{at+1}</span><span class="sr-only">Oscillator {at+1}</span>{:else}OSC {at+1}{/if}</h3>
        <ControlBank {ids} {values} {change} {begin} {end} {configure} {assign} {registerMod} className="oscillator-controls" botanical={organic}/>
      </div>
    {/each}
  </div>
  {#if !organic}<h2>OSCILLATOR BANK</h2>{/if}
</section>
