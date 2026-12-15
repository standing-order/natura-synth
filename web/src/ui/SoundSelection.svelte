<script lang="ts">
  import type {EngineBridge,PatternChild} from '../bridge/EngineBridge';
  import type {SoundMetadata,LibraryEntry} from '../store/library';
  import {selection} from '../generated/selection';
  import {identity,inherit} from './abyss/identity';
  import Portrait from './abyss/Portrait.svelte';
  import PanelIcon from './PanelIcon.svelte';

  type Child=PatternChild&{metadata:SoundMetadata;number:number};
  let {bridge,powered,current,entries,abyss=false,slots,onCurrent,onRefresh,emphasis,busy=$bindable(false),parentB=$bindable(),browseParent}:{
    abyss?:boolean;bridge:EngineBridge;powered:boolean;current:SoundMetadata;entries:LibraryEntry[];
    slots:(SoundMetadata|undefined)[];onCurrent:(metadata:SoundMetadata)=>void;
    onRefresh:()=>Promise<void>;emphasis:'mutate'|'breed';busy?:boolean;parentB:string;browseParent:()=>void
  }=$props();
  let amount=$state<number>(selection.amountInitial),locks=$state<number[]>([]);
  let perParameter=$state(false);
  let message=$state(''),error=$state(''),generating=$state(false);
  let children=$state<Child[]>([]),kept=$state<string[]>([]),generation=$state(0);
  let protectedAll=$derived(locks.length===selection.genes.length);
  let candidates=$derived(entries.filter(e=>!e.project));
  const first=$derived(parentB==='compare'?slots[0]:current);
  const firstParent=$derived(first?.name??current.name);
  const second=$derived(parentB==='compare'?slots[1]:entries.find(e=>e.id===parentB));
  let grid=$state<HTMLDivElement>();
  let breed:HTMLButtonElement,mutate:HTMLButtonElement;
  export function focusAction(key:'mutate'|'breed'){
    (key==='mutate'?mutate:breed).focus({preventScroll:true});
  }

  async function generate(kind:0|1|2){
    if(busy||protectedAll||!powered)return;
    busy=generating=true;
    error='';
    message='Checking one-second sound auditions…';
    try{
      const parent=current;
      const selected=children.filter(child=>kept.includes(child.metadata.id));
      const left=kind===1&&parentB==='compare'?slots[0]??parent:parent;
      const right=kind===1?second:undefined;
      const variation=amount/selection.amountMaximum;
      const result=await bridge.generateSounds(kind,parentB,amount,locks.reduce((n,i)=>n|(1<<i),0),perParameter,selected,text=>message=text);
      generation++;
      children=result.children.map((child,i)=>{
        // The actual pair is selected by C++ and may include the same parent twice.
        const [a,b]=child.parentIndices?child.parentIndices.map(n=>selected[n].metadata):[left,right];
        const id=crypto.randomUUID();
        return {...child,number:i+1,metadata:{...a,project:false,id,
          organism:inherit(id,a,b,variation,i),
          name:kind===0?parent.name+' variation':`Generation ${generation} · Child ${i+1}`,
          description:b?`Bred from ${a.name} × ${b.name}`:`Mutated from ${a.name} · ${amount}%`,
          tags:b?a.tags.filter(tag=>b.tags.includes(tag)):a.tags,
          parentIds:[a.id,b?.id??''].filter(Boolean),createdAt:new Date().toISOString(),
          needsListeningReview:true,rating:0,favorite:false}};
      });
      kept=[];
      if(kind===0){
        await bridge.applySound(children[0],children[0].metadata,false);
        onCurrent(children[0].metadata);
      }
      message=`${children.length} passed · ${result.rejected} rejected · Loudness within ${selection.rmsTolerancePercent}% of parent A.`;
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}
    finally{busy=generating=false;}
  }
  async function use(child:Child,keep=false){
    if(!powered||busy)return;
    busy=true;
    error='';
    try{
      await bridge.applySound(child,child.metadata,keep);
      if(keep){
        kept=[...kept,child.metadata.id];
        await onRefresh();
        message='Saved to My library with parent lineage.';
      }else{
        onCurrent(child.metadata);
        message='Loaded for audition. Play notes or run a pattern to hear it.';
      }
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}
    finally{busy=false;}
  }
  function discard(child:Child){
    children=children.filter(other=>child.metadata.id!==other.metadata.id);
    kept=kept.filter(id=>id!==child.metadata.id);
    message='Removed from this generation. Saved sounds stay in your library.';
  }
  function compare(event:KeyboardEvent,index:number){
    if(!['ArrowLeft','ArrowRight','ArrowDown','ArrowUp'].includes(event.key))return;
    event.preventDefault();
    if(busy||children.length<2)return;
    const delta=event.key==='ArrowLeft'?-1:event.key==='ArrowRight'?1:event.key==='ArrowDown'?4:-4;
    const next=(index+delta%children.length+children.length)%children.length;
    if(next!==index){
      grid?.querySelectorAll<HTMLButtonElement>('.audition')[next]?.focus();
      void use(children[next]);
    }
  }
</script>

<section class="selection" aria-label="Sound Natural Selection">
  <fieldset disabled={!powered||busy}>
    <legend>Protect genes</legend>
    <div class="gene-locks">
      {#each selection.genes as gene,i}
        <label>
          <input aria-label={'Protect sound '+gene} type="checkbox" checked={locks.includes(i)}
            onchange={(event)=>locks=event.currentTarget.checked?[...locks,i]:locks.filter(n=>n!==i)}/>
          <span>{gene}</span>
        </label>
      {/each}
    </div>
    <div class="parameters">
      <label class="amount">Mutation amount <output>{amount}%</output>
        <input aria-label="Sound mutation amount" type="range" min={selection.amountMinimum} max={selection.amountMaximum} bind:value={amount}/>
      </label>
      <div class="parent">
        <label>Second parent
          <select aria-label="Sound breed parent B" bind:value={parentB}>
            <option value="compare" disabled={!slots[0]||!slots[1]}>A/B compare slots</option>
            {#each candidates as entry}<option value={entry.id}>{entry.name}</option>{/each}
          </select>
        </label>
        <button aria-label="Browse for parent B" title="Find a second sound without changing the first" onclick={browseParent}>
          <PanelIcon name="bank"/>Browse
        </button>
      </div>
    </div>
    <label class="crossover"><input type="checkbox" bind:checked={perParameter}/>Per-parameter crossover</label>
    <div class="actions">
      <button bind:this={mutate} disabled={protectedAll} class:primary={emphasis==='mutate'} onclick={()=>generate(0)}>Mutate sound</button>
      <button bind:this={breed} disabled={protectedAll||!candidates.length} class:primary={emphasis==='breed'} onclick={()=>generate(1)}>Breed sounds</button>
      <button disabled={!kept.length||protectedAll} onclick={()=>generate(2)}>Next sound generation</button>
    </div>
  </fieldset>
  <div class="generation">
    <div class="report">
      <strong>{generation?'Generation '+generation:'Natural Selection'}</strong>
      {#if protectedAll}<p role="status">Unlock a gene to generate sounds.</p>
      {:else if error}<p class="error" role="alert">{error}</p>
      {:else}<p role="status">{message||'Parent A · '+firstParent}</p>{/if}
      {#if generating}
        <button onclick={()=>bridge.cancelEditorJob()}>Cancel sound generation</button>
      {:else if children.length}
        <span>{kept.length} kept</span>
      {/if}
    </div>
    {#if !children.length}
      <div class="guide">
        {#if abyss}
          <div class="parents" aria-hidden="true">
            <Portrait code={identity(first??current)}/>
            {#if second&&emphasis==='breed'}<strong>+</strong><Portrait code={identity(second)}/>{/if}
          </div>
        {:else}
        <svg class="fern" viewBox="0 0 140 110" fill="none" stroke="currentColor" aria-hidden="true">
          <path d="M21 99C43 96 55 63 75 49C92 38 97 34 109 15M51 75Q82 61 109 72M67 55Q55 37 56 17M88 40Q111 41 118 48M38 89Q41 74 31 57"/>
          {#each [[109,15,31],[56,17,-13],[109,72,111],[118,48,116],[31,57,-19],[66,55,60],[85,42,16]] as leaf}
            <g transform={'translate('+leaf[0]+' '+leaf[1]+') rotate('+leaf[2]+')'}>
              <path d="M0 0C-11 -8 -6 -19 0 -24Q12 -10 0 0ZM0 0V-21M0 -5L-5 -11M0 -11L-4 -16M0 -6L4 -12"/>
            </g>
          {/each}
          <path d="M42 85q25 5 51 3M56 70Q75 55 98 55M65 54Q46 45 45 26"/>
          <g fill="currentColor"><circle cx="93" cy="88" r="2"/><circle cx="98" cy="55" r="2"/><circle cx="45" cy="26" r="2"/></g>
        </svg>
        {/if}
        <div>
          <h3>Start with {firstParent}</h3>
          <p><strong>Mutate</strong> makes one variation. <strong>Breed</strong> crosses two sounds and gives you eight to compare.</p>
          <p>Play a pattern, switch between children with the arrow keys, then keep your favorites.</p>
        </div>
      </div>
    {:else}
      <div class="sound-children" bind:this={grid}>
        {#each children as child,index (child.metadata.id)}
          {@const loaded=current.id===child.metadata.id}
          {@const saved=kept.includes(child.metadata.id)}
          <article class:loaded class:saved style:--slot={index}>
            <div class="child-header">
              {#if abyss}<Portrait code={identity(child.metadata)}/>{/if}
              <span>Child {child.number}{saved?' · Kept':''}</span>
              <small title={'DC '+child.stats.dc.toFixed(5)}>{(20*Math.log10(child.stats.peak)).toFixed(1)} dBFS</small>
            </div>
            <div class="child-actions">
              <button class="audition" aria-label={'Audition sound child '+child.number}
                title="Load this variation. Use arrow keys to compare." aria-pressed={loaded} aria-disabled={busy||!powered}
                onkeydown={(event)=>compare(event,index)} onclick={()=>use(child)}>{loaded?'Loaded':'Audition'}</button>
              <button disabled={busy||!powered||saved} aria-label={'Keep sound child '+child.number}
                title={saved?'Saved to your library':'Keep in your library'} aria-pressed={saved} onclick={()=>use(child,true)}>
                <PanelIcon name="favorite"/>
              </button>
              <button disabled={busy} aria-label={'Discard sound child '+child.number} title="Remove from this generation" onclick={()=>discard(child)}>
                <PanelIcon name="close"/>
              </button>
            </div>
          </article>
        {/each}
      </div>
    {/if}
  </div>
</section>

<style>
  .selection {
    display:grid;grid-template-columns:calc(var(--layout-oscillators-width) + var(--size-tempo-width)) 1fr;
    grid-template-rows:minmax(0,1fr);height:100%;gap:var(--space-lg);
    font:var(--size-small) var(--font-body);
  }
  .selection :is(button, label, select) {font:inherit;letter-spacing:normal}
  .selection button {background:var(--color-panel);border-color:var(--color-line);padding:0 var(--space-sm)}
  .selection button.primary {background:var(--color-active);font-weight:600;color:var(--color-panel)}
  .selection button.primary:hover:not(:disabled) {background:var(--color-text);color:var(--color-panel)}
  fieldset {
    display:flex;flex-direction:column;gap:var(--space-xs);justify-content:space-between;
    min-width:0;margin:0;border:0;padding:var(--size-focus) var(--space-lg) var(--size-focus) 0;
    border-right:var(--size-rule) solid var(--color-line)
  }
  legend,.report strong {font:var(--size-section) var(--font-legend);text-transform:uppercase;letter-spacing:var(--size-labelTrack);color:var(--color-mod);padding:0}
  .gene-locks,.parameters,.actions,.report,.child-header,.child-actions {display:flex;align-items:center;gap:var(--space-xs)}
  .gene-locks label {position:relative;flex:1 0 auto}
  .gene-locks input {position:absolute;inset:0;opacity:0;cursor:pointer;margin:0}
  .gene-locks input:focus-visible+span {outline:var(--size-focus) solid var(--color-active)}
  .gene-locks span {min-height:var(--size-hit);display:grid;place-items:center;background:var(--color-panel);border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-button)}
  .gene-locks label:hover span {border-color:var(--color-active)}
  .gene-locks input:checked+span {background:var(--color-lcd);color:var(--color-active);border-color:var(--color-active)}
  .gene-locks input:checked+span {box-shadow:inset 0 calc(-1*var(--size-focus)) var(--color-active)}
  .parameters {gap:var(--space-lg)}
  .parameters label {flex:1}
  .parameters .parent {flex:1.25;display:flex;align-items:end;gap:var(--space-xs)}
  .parent button :global(svg) {width:var(--space-lg);height:var(--space-lg)}
  .parameters .amount {display:grid;grid-template-columns:1fr auto}
  .amount output {color:var(--color-active);font:var(--size-legend) var(--font-mono)}
  .amount input {grid-column:1/-1;margin:0}
  .selection .crossover {flex-direction:row;align-items:center;gap:var(--space-xs);color:var(--color-muted)}
  .crossover input[type=checkbox] {
    display:grid;place-items:center;appearance:none;background:none;width:var(--size-hit);margin:0;
    border:0;border-radius:0;box-shadow:none;padding:0;
  }
  .crossover input[type=checkbox]::before {
    content:'';display:grid;place-items:center;width:var(--space-md);height:var(--space-md);
    background:var(--color-lcd);border:var(--size-rule) solid var(--color-muted);border-radius:var(--radius-button);
  }
  .crossover input[type=checkbox]:checked::before {
    content:'✓';font:600 var(--size-legend)/1 var(--font-body);color:var(--color-panel);
    background:var(--color-active);border-color:var(--color-active)
  }
  .actions button {flex:1 0 auto}
  .generation {display:grid;grid-template-rows:var(--size-hit) minmax(0,1fr);gap:var(--space-xs)}
  .report {gap:var(--space-md)}
  .report p {margin-left:auto;max-height:var(--size-hit);overflow:auto;line-height:1}
  .report span {font:var(--size-legend) var(--font-mono);color:var(--color-time)}
  .guide {display:flex;align-items:center;gap:var(--space-md);padding:var(--space-md) var(--space-lg);background:var(--color-lcd)}
  .guide h3 {font:500 var(--size-heading) var(--font-display);letter-spacing:normal;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}
  .guide p {margin-top:var(--space-xs);color:var(--color-muted);font-size:var(--size-section)}
  .guide strong {color:var(--color-active)}
  .parents {display:flex;align-items:center;gap:var(--space-xs)}
  .parents :global(.offspring) {width:var(--size-scope-width);height:var(--size-scope-height)}
  .guide>div:last-child {min-width:0}
  .fern {height:100%;flex:none;color:var(--color-time)}
  .sound-children {display:grid;grid-template-columns:repeat(4,minmax(0,1fr));grid-template-rows:repeat(2,minmax(0,1fr));gap:var(--space-xs)}
  article {
    display:grid;align-content:space-between;
    border:var(--size-rule) solid var(--color-line);padding:var(--space-xs) var(--space-sm);
    border-radius:var(--radius-button);background:var(--color-panel);
  }
  @media (prefers-reduced-motion:no-preference) {
    article {animation:reveal var(--motion-tab) ease-out calc(var(--slot)*var(--motion-breed-stagger)) backwards}
  }
  @keyframes reveal {from {opacity:0} to {opacity:1}}
  article.loaded {border-color:var(--color-active);background:var(--color-lcd)}
  .child-header {justify-content:space-between}
  .child-header small {font:var(--size-scale) var(--font-mono)}
  .child-header span {font-weight:600;font-size:var(--size-section)}
  .loaded .child-header span {color:var(--color-active)}
  .saved .child-actions button[aria-pressed=true] :global(svg path) {color:var(--color-mod);fill:currentColor}
  .saved .child-actions button[aria-pressed=true]:disabled {opacity:1}
  .selection .child-actions button {padding:0}
  .child-actions button :global(svg) {width:var(--space-lg);height:var(--space-lg)}
  .child-actions .audition {flex:1}
</style>
