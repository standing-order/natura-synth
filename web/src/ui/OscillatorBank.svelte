<script lang="ts">
  import type {ComponentProps} from 'svelte';
  import {parameters} from '../generated/parameters';
  import ControlBank from './ControlBank.svelte';
  import type {OscillatorStudy,OscillatorAppearance} from './oscillator-studies';
  type Props = Pick<ComponentProps<typeof ControlBank>, 'values'|'change'|'begin'|'end'|'configure'|'assign'|'registerMod'> & {organic?:boolean;variant?:OscillatorStudy;appearance:OscillatorAppearance;changeAppearance:(appearance:OscillatorAppearance)=>void};
  let {values,change,begin,end,configure,assign,registerMod,organic=false,variant='strata',appearance,changeAppearance}:Props=$props();
  const rows = [
    ['osc1.range','osc1.shape','osc1.width','osc1.fm'],
    ['osc2.range','osc2.tune','osc2.shape','osc2.width','osc2.sync'],
    ['osc3.range','osc3.tune','osc3.shape','osc3.width','osc3.keyboard'],
  ];
  // Symbols for the marked positions on each shape dial. Only the Output
  // oscilloscope displays measured samples.
  const marks = ['M0 15 12 3 36 27 60 3 72 15','M0 18 17 3 24 27 59 3 66 27 72 22','M0 22 27 3V27L63 3V27L72 20','M0 27V3H18V27H36V3H54V27H72','M0 27V3H24V27H36V3H60V27H72','M0 27V3H8V27H36V3H44V27H72'];
</script>

<section class="hardware-section oscillator-bank" class:organic-oscillators={organic} data-study={organic?variant:'classic'} data-appearance={variant==='strata'?appearance:undefined} aria-label="Oscillator bank">
  {#if organic}
    <div class="growth-header">{#if variant!=='strata'}<span class="growth-kicker">{variant==='rhizome'?'RHIZOME / SOUND SOURCE':'SOUND SOURCE'}</span>{/if}<h2>Oscillators</h2>{#if variant==='strata'}<button class="appearance-switch" role="switch" aria-label="Strata light mode" aria-checked={appearance==='light'} onclick={()=>changeAppearance(appearance==='light'?'dark':'light')}>{appearance==='light'?'LIGHT':'DARK'}</button>{:else}<span class="growth-count">01—03</span>{/if}</div>
    {#if variant==='rhizome'}
      <svg class="growth-spine rhizome-roots" viewBox="0 0 360 380" preserveAspectRatio="none" aria-hidden="true">
        <path class="root-shadow" d="M12 379C40 336 8 299 27 258S12 193 25 157S12 84 31 51"/>
        <path class="root-stem" d="M12 379C40 336 8 299 27 258S12 193 25 157S12 84 31 51"/>
        <path class="root-branch" d="M23 121C66 138 85 112 128 122S193 137 237 118S291 108 337 126M24 221C66 238 85 212 128 222S193 237 237 218S291 208 337 226M23 321C66 338 85 312 128 322S193 337 237 318S291 308 337 326"/>
        <path class="root-branch fine-root" d="M51 127Q48 154 39 164M112 120Q117 101 130 97M176 130Q189 151 204 154M288 115Q299 100 313 99M51 227Q48 254 39 264M112 220Q117 201 130 197M176 230Q189 251 204 254M288 215Q299 200 313 199M51 327Q48 354 39 364M112 320Q117 301 130 297M176 330Q189 351 204 354M288 315Q299 300 313 299"/>
        <path class="root-leaf" d="M25 180C8 177 7 165 11 156C23 160 30 170 25 180ZM25 280C8 277 7 265 11 256C23 260 30 270 25 280ZM19 364C34 364 43 352 41 344C26 346 18 355 19 364Z"/>
        <path class="root-vein" d="M25 180L14 161M25 280L14 261M19 364L38 349"/>
      </svg>
    {:else if variant==='strata'}
      <svg class="strata-surface" viewBox="0 0 360 380" preserveAspectRatio="none" aria-hidden="true">
        <path class="strata-ground" d="M10 0H360V380H6C15 347 0 329 4 294C9 261 3 238 8 206C13 171 5 154 8 119C11 82 3 65 6 35C8 22 7 10 10 0Z"/>
        <path class="strata-edge" d="M10 0C7 10 8 22 6 35C3 65 11 82 8 119C5 154 13 171 8 206C3 238 9 261 4 294C0 329 15 347 6 380"/>
        <path class="strata-division" d="M40 160C132 157 248 164 344 160M40 256C146 259 248 253 344 256"/>
        <path class="strata-stem" d="M6 380C12 376 18 367 30 354"/>
        <path class="strata-leaf" d="M17 370C15 359 20 350 34 347C38 356 30 368 17 370Z"/>
        <path class="strata-leaf-vein" d="M17 370Q23 359 33 350M23 359L19 356M26 356L31 358"/>
      </svg>
    {:else}<svg class="growth-spine" viewBox="0 0 360 380" preserveAspectRatio="none" aria-hidden="true">
      <path class="root-shadow" d="M23 377C11 340 34 306 24 274S12 218 25 188S15 131 25 101S26 66 37 43"/>
      <path class="root-stem" d="M23 377C11 340 34 306 24 274S12 218 25 188S15 131 25 101S26 66 37 43"/>
      <path class="root-branch" d="M23 92Q32 84 47 91M23 192Q31 184 47 191M23 292Q31 284 47 291M23 355Q40 347 52 353M22 365Q13 354 8 354"/>
      <path class="root-leaf" d="M24 148C9 143 9 134 11 129C23 131 28 139 24 148ZM23 248C6 245 8 234 11 229C23 231 28 239 23 248ZM24 338C37 337 43 329 41 324C30 325 23 330 24 338Z"/>
      <path class="root-vein" d="M24 148L14 134M23 248L14 234M24 338L38 328"/>
    </svg>{/if}
  {/if}
  <div class="section-body">
    {#each rows as ids,at}
      <div class="oscillator-row">
        <h3>{#if organic}<span class="oscillator-number">0{at+1}</span><span class="sr-only">Oscillator {at+1}</span>{:else}
          {@const i=parameters.findIndex(p=>p.id==='osc'+(at+1)+'.shape')}
          <span>OSC {at+1}</span>
          <svg class="wave-symbol" viewBox="0 0 72 30" aria-hidden="true">
            <path d="M0 15H72M18 0V30M36 0V30M54 0V30" class="wire-grid"/>
            <path d={marks[Math.round(values[i])]} class="wire-shape"/>
          </svg>
        {/if}</h3>
        <ControlBank {ids} {values} {change} {begin} {end} {configure} {assign} {registerMod} className="oscillator-controls" botanical={organic} botanicalVariant={variant}/>
      </div>
    {/each}
  </div>
  {#if !organic}<h2>OSCILLATOR BANK</h2>{/if}
</section>
