<script lang="ts">
  import type {ComponentProps} from 'svelte';
  import ControlBank from './ControlBank.svelte';
  import type {OscillatorStudy,OscillatorAppearance} from './oscillator-studies';
  type Props = Pick<ComponentProps<typeof ControlBank>, 'values'|'change'|'begin'|'end'|'configure'|'assign'|'registerMod'> & {organic?:boolean;variant?:OscillatorStudy;appearance:OscillatorAppearance;changeAppearance:(appearance:OscillatorAppearance)=>void};
  let {values,change,begin,end,configure,assign,registerMod,organic=false,variant='strata',appearance,changeAppearance}:Props=$props();
  const rows = [
    ['osc1.range','osc1.shape','osc1.width','osc1.fm'],
    ['osc2.range','osc2.tune','osc2.shape','osc2.width','osc2.sync'],
    ['osc3.range','osc3.tune','osc3.shape','osc3.width','osc3.keyboard'],
  ];
</script>

<section class="hardware-section oscillator-bank" class:organic-oscillators={organic} data-study={organic?variant:'classic'} data-appearance={variant==='strata'?appearance:undefined} aria-label="Oscillator bank">
  {#if organic}
    <div class="growth-header"><span class="growth-kicker">{variant==='rhizome'?'RHIZOME / SOUND SOURCE':variant==='strata'?'STRATA / SOUND SOURCE':'SOUND SOURCE'}</span><h2>Oscillators</h2>{#if variant==='strata'}<button class="appearance-switch" role="switch" aria-label="Strata light mode" aria-checked={appearance==='light'} onclick={()=>changeAppearance(appearance==='light'?'dark':'light')}>{appearance==='light'?'LIGHT':'DARK'}</button>{:else}<span class="growth-count">01—03</span>{/if}</div>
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
      <svg class="growth-spine strata-contours" viewBox="0 0 360 380" preserveAspectRatio="none" aria-hidden="true">
        <path class="terrain-line" d="M-12 73C68 40 102 85 184 57S289 31 375 66M-12 80C68 47 102 92 184 64S289 38 375 73M-12 87C68 54 102 99 184 71S289 45 375 80M-12 94C68 61 102 106 184 78S289 52 375 87M-15 355C63 330 98 378 173 351S281 328 372 348M-15 363C63 338 98 386 173 359S281 336 372 356M-15 371C63 346 98 394 173 367S281 344 372 364M-15 379C63 354 98 402 173 375S281 352 372 372"/>
        <path class="mineral-vein" d="M20 80L27 124L15 170L28 213L19 267L30 313L22 371M27 124L47 111M28 213L48 226M30 313L46 305M19 267L8 252"/>
        <path class="crystal-tip" d="M17 166L15 151L22 159L26 173ZM20 265L13 250L22 255L25 268Z"/>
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
        <h3>{#if organic}<span class="oscillator-number">0{at+1}</span><span class="sr-only">Oscillator {at+1}</span>{:else}OSC {at+1}{/if}</h3>
        <ControlBank {ids} {values} {change} {begin} {end} {configure} {assign} {registerMod} className="oscillator-controls" botanical={organic} botanicalVariant={variant}/>
      </div>
    {/each}
  </div>
  {#if !organic}<h2>OSCILLATOR BANK</h2>{/if}
</section>
