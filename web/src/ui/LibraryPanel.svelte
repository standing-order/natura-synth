<script lang="ts">
  import {onMount} from 'svelte';
  import type {EngineBridge} from '../bridge/EngineBridge';
  import type {LibraryEntry,SoundMetadata} from '../store/library';
  import {identity,evolved,baseCode} from './abyss/identity';
  import Portrait from './abyss/Portrait.svelte';
  import SoundSelection from './SoundSelection.svelte';
  import ParameterControl from './ParameterControl.svelte';
  import PanelIcon from './PanelIcon.svelte';
  import {parameters} from '../generated/parameters';
  import {selection} from '../generated/selection';

  const sections=[
    {id:'browse',name:'Browse'},
    {id:'breed',name:'Mutate & Breed'},
    {id:'compare',name:'A/B & Evolve'},
    {id:'save',name:'Save & files'}
  ] as const;
  type Section=typeof sections[number]['id']|'mutate'|'evolve';
  let stack:HTMLDivElement,searchField:HTMLInputElement,presetField:HTMLInputElement,selectionPanel:SoundSelection;
  let active=$state(0),focusAction=$state<Section>('browse'),breeding=$state(false);
  let parentB=$state('factory-08'),choosingParent=$state(false);
  let restoreBrowse:(()=>void)|undefined;
  function closeParentBrowser(){
    restoreBrowse?.();
    restoreBrowse=undefined;
    choosingParent=false;
  }
  export function openSection(key:Section) {
    focusAction=key;
    message='';
    closeParentBrowser();
    const section=key==='mutate'?'breed':key==='evolve'?'compare':key;
    active=sections.findIndex(item=>item.id===section);
    stack.scrollTop=active*stack.clientHeight;
    if(key==='browse') searchField.focus({preventScroll:true});
    if(key==='breed'||key==='mutate')selectionPanel.focusAction(key);
    if(key==='save'&&powered) {
      presetField.focus({preventScroll:true});
      presetField.select();
    }
  }
  function syncPage(){
    if(stack.clientHeight) active=Math.max(0,Math.min(sections.length-1,Math.round(stack.scrollTop/stack.clientHeight)));
    if(active!==0&&choosingParent)closeParentBrowser();
  }
  let {bridge,powered,current,onCurrent,values,ensurePower,abyss=false,slots=$bindable<(SoundMetadata|undefined)[]>([])}:{abyss?:boolean;bridge:EngineBridge;ensurePower:()=>Promise<boolean>;powered:boolean;current:SoundMetadata;onCurrent:(metadata:SoundMetadata)=>void;values:number[];slots?:(SoundMetadata|undefined)[]}=$props();
  let entries=$state<LibraryEntry[]>([]),query=$state(''),category=$state(''),tag=$state(''),author=$state(''),favorites=$state(false),recent=$state(false),selected=$state(''),withPattern=$state(false),busy=$state(false),message=$state(''),error=$state(''),backupDue=$state(false);
  let name=$state(''),saveAuthor=$state(''),saveCategory=$state('Bass'),description=$state(''),tags=$state('');
  $effect(()=>{selected=current.id;name=current.name;saveAuthor=current.author;saveCategory=current.category;description=current.description;tags=current.tags.join(', ');});
  let compare=$state<number|null>(null);
  const evolveParameter=parameters.find(p=>p.id==='selection.evolve')!,evolveIndex=parameters.indexOf(evolveParameter);
  const categories=Object.keys(selection.categoryLufsTargets);
  let availableTags=$derived([...new Set(entries.flatMap(e=>e.tags))].sort()),authors=$derived([...new Set(entries.map(e=>e.author))].sort());
  let source=$state(''),searchTerms=$derived(query.trim().toLowerCase().split(/\s+/));
  let filtering=$derived(!!(query.trim()||category||tag||author||favorites||recent||source));
  let filtered=$derived(entries.filter(entry=>{
    if(choosingParent&&entry.project)return false;
    if(source==='user'&&entry.factory||source==='factory'&&!entry.factory||source==='projects'&&!entry.project)return false;
    if(category&&entry.category!==category||tag&&!entry.tags.includes(tag)||author&&entry.author!==author)return false;
    if(favorites&&!entry.favorite||recent&&!entry.lastUsed)return false;
    const fields=[entry.name,entry.category,...entry.tags,entry.description,entry.author].join(' ').toLowerCase();
    return searchTerms.every(term=>fields.includes(term));
  }).sort((a,b)=>recent?b.lastUsed-a.lastUsed:a.name.localeCompare(b.name)));
  let detail=$derived(filtered.find(e=>e.id===selected)??(filtering?filtered[0]:undefined));
  let shown=$derived(detail??current);
  let focused=$derived(Math.max(0,filtered.findIndex(entry=>entry.id===detail?.id)));
  let pending=$derived(busy||breeding);
  function clearFilters(){
    query=category=tag=author=source=''; favorites=recent=false;
    searchField.focus();
  }
  function browseParent(){
    openSection('browse');
    const saved={query,category,tag,author,source,favorites,recent,selected};
    restoreBrowse=()=>({query,category,tag,author,source,favorites,recent,selected}=saved);
    choosingParent=true;
    selected=parentB;
    clearFilters();
  }
  function focusResult(index:number){
    const entry=filtered[index];
    if(entry)document.getElementById('sound-'+entry.id)?.focus();
  }
  function searchKey(event:KeyboardEvent){
    if(event.key==='ArrowDown'||event.key==='ArrowUp'){
      event.preventDefault();
      focusResult(event.key==='ArrowDown'?0:filtered.length-1);
    }else if(event.key==='Enter'&&filtered.length){
      event.preventDefault();
      const entry=detail??filtered[0];
      focusResult(filtered.indexOf(entry));
      void load(entry);
    }
  }
  async function powerAndLoad(entry:LibraryEntry){
    if(pending)return;
    busy=true;
    const ready=await ensurePower();
    busy=false;
    if(ready)await load(entry);
  }
  async function demo(){
    const entry=detail;
    await run(async()=>{
      if(!await ensurePower())return;
      if(entry){
        display(await bridge.loadSound(entry.id,true));
        compare=null;
        bridge.setParameter('seq.enabled',1);
        bridge.transport('restart');
        await refresh();
        message=entry.project?'Playing the project.':'Playing the preset demo pattern.';
      }else{
        bridge.playDemo();
        message='Playing the basic patch audition phrase.';
      }
    });
  }
  function backup(){
    return run(async()=>{
      download(await bridge.backupLibrary(),'Natura-library.zip');
      backupDue=false;
      message='Library backup exported.';
    });
  }
  async function run(action:()=>Promise<void>){busy=true;message='';error='';try{await action();}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{busy=false;}}
  export async function refresh(){entries=await bridge.library();backupDue=await bridge.libraryBackupDue();}
  export function hasEntry(id:string){return entries.some(entry=>entry.id===id);}
  function display(metadata:SoundMetadata){onCurrent(metadata);name=metadata.name;saveAuthor=metadata.author;saveCategory=metadata.category;description=metadata.description;tags=metadata.tags.join(', ');selected=metadata.id;}
  async function load(entry:LibraryEntry){
    if(pending)return;
    if(choosingParent){
      parentB=entry.id;
      openSection('breed');
      message='Parent B · '+entry.name;
      return;
    }
    selected=entry.id;
    if(!powered)return;
    const demoPattern=withPattern;
    await run(async()=>{
      display(await bridge.loadSound(entry.id,demoPattern));
      compare=null;
      await refresh();
      message=`Loaded ${entry.name} · ${entry.project?'Full project':demoPattern?'Demo pattern loaded':'Current pattern kept'}`;
    });
  }
  export async function save(asNew=false,project=current.project??false){await run(async()=>{const metadata={...current,organism:identity(current),name,author:saveAuthor,category:saveCategory,description,tags:tags.split(',').map(t=>t.trim()).filter(Boolean),id:asNew||!current.id||current.id.startsWith('factory-')?crypto.randomUUID():current.id,createdAt:asNew||!current.createdAt?new Date().toISOString():current.createdAt};display(await bridge.saveDocument(project,metadata));await refresh();message='Saved to this browser’s user library. Export or back up to keep an independent copy.';});}
  function download(blob:Blob,filename:string){const url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=filename;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
  async function exportFile(project:boolean){await run(async()=>download(await bridge.exportDocument(project,{...current,organism:identity(current),name,author:saveAuthor,category:saveCategory,description,tags:tags.split(',').map(t=>t.trim()).filter(Boolean)}),(name||'Natura')+(project?'.naturaproj':'.natura')));}
  export async function importFile(file:File){await run(async()=>{if(file.name.toLowerCase().endsWith('.zip')){if(file.size>128*1024*1024)throw Error('Choose a library backup smaller than 128 MB.');const count=await bridge.restoreLibrary(new Uint8Array(await file.arrayBuffer()));message=`Restored ${count} user documents.`;await refresh();}else{if(file.size>2*1024*1024)throw Error('Choose a Natura file smaller than 2 MB.');display(await bridge.importDocument(await file.text(),withPattern));message='Imported into the instrument. Save As to add it to your library.';}});}
  async function annotation(entry:LibraryEntry,changes:{favorite?:boolean;rating?:number}){await run(async()=>{await bridge.annotateSound(entry.id,changes);if(current.id===entry.id)onCurrent({...current,...changes,name,author:saveAuthor,category:saveCategory,description,tags:tags.split(',').map(t=>t.trim()).filter(Boolean)});await refresh();});}
  async function slot(index:0|1,capture:boolean){await run(async()=>{if(capture){await bridge.captureCompare(index);slots[index]={...current};message=`Captured ${index?'B':'A'}: ${current.name}.`;}else{await bridge.recallCompare(index);if(slots[index])display(slots[index]!);compare=index;message=`Comparing ${index?'B':'A'}; the current pattern continues.`;}});}
  function navigate(event:KeyboardEvent){
    if(!filtered.length)return;
    if(['ArrowDown','ArrowUp','Home','End'].includes(event.key)){
      event.preventDefault();
      const next=event.key==='Home'?0:event.key==='End'?filtered.length-1:(focused+(event.key==='ArrowDown'?1:-1)+filtered.length)%filtered.length;
      focusResult(next);
    }
    if(event.key==='Enter'){event.preventDefault();void load(filtered[focused]);}
  }
  async function folder(){const host=window as unknown as {showDirectoryPicker?:()=>Promise<{getFileHandle:(name:string,options:{create:boolean})=>Promise<{createWritable:()=>Promise<{write:(blob:Blob)=>Promise<void>;close:()=>Promise<void>}>}>}>};if(!host.showDirectoryPicker)return;const directory=await host.showDirectoryPicker();await run(async()=>{const blob=await bridge.exportDocument(true,{...current,name}),file=await directory.getFileHandle((name||'Natura')+'.naturaproj',{create:true}),writer=await file.createWritable();await writer.write(blob);await writer.close();message='Project saved to the selected folder.';});}
  onMount(()=>{void refresh().catch(cause=>error=String(cause));});
</script>

<section aria-label="Preset and project library" class="library-panel">
  <div class="library-head">
    <nav aria-label="Library sections">
      {#each sections as section,index}
        <button aria-pressed={active===index} onclick={()=>openSection(section.id)}>{section.name}</button>
      {/each}
    </nav>
    <div class="library-feedback">
      {#if error}
        <p class="error" role="alert">{error}</p>
        <button aria-label="Dismiss library error" onclick={()=>error=''}>×</button>
      {:else if choosingParent}
        <p role="status" class="picking">Choose parent B for {current.name}. Your current sound stays loaded.</p>
        <button onclick={()=>openSection('breed')}>Cancel selection</button>
      {:else}
        <p role="status">{!powered?'Select a sound, then power on to load it.':message||(active===0?'↑ ↓ to browse · Enter or click to load':current.name)}</p>
      {/if}
    </div>
    {#if backupDue&&!choosingParent&&entries.some(entry=>!entry.factory||entry.favorite||entry.rating)}
      <aside class="backup-reminder">
        <span>Browser storage can be cleared.</span>
        <button disabled={pending} onclick={backup}>Back up library</button>
        <button disabled={pending} onclick={()=>run(async()=>{await bridge.dismissBackupReminder();backupDue=false;})}>Remind me next week</button>
      </aside>
    {/if}
  </div>

  <div class="library-stack" bind:this={stack} onscroll={syncPage}>
    <div class="library-page library-browse">
      <div class="filters">
        <div class="row">
          <label class="search">
            <svg viewBox="0 0 20 20" aria-hidden="true"><circle cx="8" cy="8" r="5.5"/><path d="M12 12l6 6"/></svg>
            <input bind:this={searchField} aria-label="Search sounds" type="search" placeholder="Search by name, tone or tag" bind:value={query} onkeydown={searchKey}/>
          </label>
          <button class="reset" disabled={!filtering} onclick={clearFilters}>Clear filters</button>
        </div>
        <div class="chips" role="group" aria-label="Category filters">
          <button aria-label="All categories" aria-pressed={!category} onclick={()=>category=''}>All</button>
          {#each categories as c}
            <button aria-pressed={category===c} onclick={()=>category=category===c?'':c}>{c}</button>
          {/each}
        </div>
        <div class="chips tags" role="group" aria-label="Tag filters">
          <button aria-pressed={!tag} onclick={()=>tag=''}>All tags</button>
          {#each availableTags as t}<button title={t} aria-pressed={tag===t} onclick={()=>tag=tag===t?'':t}>{t}</button>{/each}
        </div>
        <div class="row">
          <select aria-label="Filter author" bind:value={author}><option value="">All authors</option>{#each authors as a}<option>{a}</option>{/each}</select>
          <select aria-label="Filter collection" bind:value={source}>
            <option value="">All collections</option><option value="factory">Factory</option><option value="user">My library</option>{#if !choosingParent}<option value="projects">Projects</option>{/if}
          </select>
        </div>
      </div>

      <div class="results">
        <div class="row result-head">
          <strong>{filtered.length} {source==='projects'?'projects':'results'}</strong>
          <label class="inline-label"><input type="checkbox" bind:checked={favorites}/>Favorites</label>
          <label class="inline-label"><input type="checkbox" bind:checked={recent}/>Recently used</label>
          {#if !choosingParent}
            <label class="inline-label"><input aria-label="Load with pattern" type="checkbox" bind:checked={withPattern}/>Load with pattern</label>
          {/if}
        </div>
        <div class="library-list" role="listbox" aria-label="Sounds and projects" onkeydown={navigate} tabindex="-1">
          {#each filtered as entry,i (entry.id)}
            <button id={'sound-'+entry.id} role="option" aria-selected={detail?.id===entry.id}
              aria-current={entry.id===current.id?'true':undefined} tabindex={i===focused?0:-1}
              aria-disabled={pending} onfocus={()=>selected=entry.id} onclick={()=>load(entry)}>
              <span aria-hidden="true" class="marker">{entry.id===current.id?'●':entry.favorite?'♥':''}</span>
              <strong title={entry.name}>{entry.name}</strong>
              <span>{entry.category}</span>
              <span title={entry.tags.join(' · ')}>{entry.tags.slice(0,2).join(' · ')}</span>
              <small>{entry.project?'Project':entry.factory?'Factory':'User'}{#if entry.favorite}<span class="sr-only"> · Favorite</span>{/if}</small>
            </button>
          {/each}
        </div>
        {#if !filtered.length}<div class="empty"><p>No matches. Try another sound or clear your filters.</p></div>{/if}
      </div>

      <section class="details" aria-label="Sound details">
        <div class="row">
          {#if abyss&&active===0}<Portrait code={identity(shown)}/>{/if}
          <h3 title={shown.name}>{shown.name}</h3>
          {#if detail}
            <button class="heart" title={detail.favorite?'Remove from favorites':'Add to favorites'} aria-label="Favorite sound" disabled={pending} aria-pressed={detail.favorite} onclick={()=>annotation(detail!,{favorite:!detail!.favorite})}>
              <PanelIcon name="favorite"/>
            </button>
            <select aria-label="Sound rating" value={detail.rating} disabled={pending} onchange={(event)=>annotation(detail!,{rating:Number(event.currentTarget.value)})}>
              <option value={0}>Unrated</option>{#each [1,2,3,4,5] as n}<option value={n}>{n} {n===1?'star':'stars'}</option>{/each}
            </select>
          {/if}
        </div>
        <div class="description">
          <p class="credit">{shown.author} &nbsp;·&nbsp; {shown.category}{shown.tags.length?' / '+shown.tags.join(' · '):''}</p>
          {#if shown.parentIds.length}
            <div aria-label="Family tree" class="family-tree">
              {#each shown.parentIds as id}
                {@const parent=entries.find(e=>e.id===id)}
                <p>Parent: {parent?.name??id}</p>
                {#each parent?.parentIds??[] as grandparent}<p>Grandparent: {entries.find(e=>e.id===grandparent)?.name??grandparent}</p>{/each}
              {/each}
            </div>
          {/if}
          <p>{shown.description}</p>
          {#if shown.needsListeningReview}<small>Needs listening review</small>{/if}
        </div>
        <div class="row">
          {#if choosingParent}
            <button class="primary" disabled={!detail||pending} onclick={()=>load(detail!)}>Use as parent B</button>
          {:else}
            {#if detail&&current.id!==detail.id}
              {#if powered}
                <button disabled={pending} onclick={()=>load(detail!)}>Load {detail.project?'project':'sound'}</button>
              {:else}
                <button disabled={pending} onclick={()=>powerAndLoad(detail!)}>Power &amp; load</button>
              {/if}
            {/if}
            <button class="primary" disabled={pending} title={detail?'Load this sound with its pattern and start playback':'Audition the current patch'} onclick={demo}>
              <PanelIcon name="play"/>Play demo
            </button>
          {/if}
          <button disabled={!powered} onclick={()=>{bridge.transport('stop');bridge.panic();message='Playback stopped.';}}>All notes off</button>
        </div>
      </section>
    </div>

    <div class="library-page">
      <SoundSelection {abyss} bind:this={selectionPanel} {bridge} powered={powered&&!busy} {current} {entries} {slots} {browseParent} bind:parentB
        emphasis={focusAction==='mutate'?'mutate':'breed'} bind:busy={breeding} onCurrent={display} onRefresh={refresh}/>
    </div>

    <div class="library-page compare">
      <fieldset disabled={!powered||pending}>
        <legend>A/B comparison</legend>
        {#each [0,1] as i}
          {@const key=i?'B':'A'}
          <div class="row">
            <button onclick={()=>slot(i as 0|1,true)}>Capture {key}</button>
            {#if abyss&&active===2&&slots[i]}<Portrait code={identity(slots[i]!)}/>{/if}
            <button class="slot" disabled={!slots[i]} aria-pressed={compare===i} onclick={()=>slot(i as 0|1,false)}>
              Listen {key}{slots[i]?' · '+slots[i]!.name:''}
            </button>
          </div>
        {/each}
        <p>Capture a sound, load another, then switch between them while your pattern plays.</p>
      </fieldset>
      <fieldset class="morph" disabled={!powered||pending}>
        <legend>Evolve</legend>
        <div class="row">
          <button class="primary" disabled={!slots[0]||!slots[1]} onclick={()=>run(async()=>{await bridge.enableEvolve(true);onCurrent({...current,organism:evolved(current,slots[0]!,slots[1]!)});message='Evolve is active. Moving another sound control commits the blend.';})}>Enable Evolve from A/B</button>
          <button onclick={()=>run(async()=>{await bridge.enableEvolve(false);onCurrent({...current,organism:baseCode(identity(current))});message='Evolve disabled. The base sound is restored.';})}>Disable Evolve</button>
        </div>
        <ParameterControl parameter={evolveParameter} value={values[evolveIndex]} disabled={!powered||pending} begin={()=>bridge.beginGesture(evolveParameter.id)} end={()=>bridge.endGesture(evolveParameter.id)} change={(value)=>bridge.setParameter(evolveParameter.id,value)} assign={(source)=>bridge.assignModulation(source,evolveIndex)}/>
        <div class="row endpoints"><span>A · {slots[0]?.name??'Empty'}</span><span>B · {slots[1]?.name??'Empty'}</span></div>
      </fieldset>
      <fieldset disabled={!powered||pending}>
        <legend>Patch</legend>
        <div class="row">
          <button onclick={()=>bridge.undo()}>Undo</button>
          <button onclick={()=>bridge.redo()}>Redo</button>
          <button onclick={()=>run(async()=>{bridge.loadPatch(0);display({...current,id:'',organism:undefined,project:false,name:'Init',description:'One saw, an open filter and a fast envelope.',parentIds:[]});compare=null;message='Initialized the sound. Current pattern kept.';})}>Init sound</button>
        </div>
        <p>Capture A and B to enable Evolve. Sweep between them, or lock the blend to a step. Switches flip halfway.</p>
      </fieldset>
    </div>

    <div class="library-page files">
      <fieldset disabled={!powered||pending}>
        <legend>Save to this browser</legend>
        <div class="row">
          <label>Name<input type="text" bind:this={presetField} aria-label="Preset name" bind:value={name} maxlength="128"/></label>
          <label>Author<input type="text" aria-label="Preset author" bind:value={saveAuthor}/></label>
          <label>Category<select aria-label="Preset category" bind:value={saveCategory}>{#each categories as c}<option>{c}</option>{/each}</select></label>
        </div>
        <div class="row">
          <label>Tags, separated by commas<input type="text" aria-label="Preset tags" bind:value={tags}/></label>
          <label>Description<textarea rows="1" aria-label="Preset description" bind:value={description}></textarea></label>
        </div>
        <div class="row">
          <button class="primary" onclick={()=>save(false)}>Save {current.project?'project':'sound'}</button>
          <button onclick={()=>save(true)}>Save As</button>
          <button onclick={()=>save(!current.project,true)}>Save project to library</button>
        </div>
      </fieldset>
      <fieldset disabled={!powered||pending}>
        <legend>Import &amp; export</legend>
        <label>Import preset, project or backup<input aria-label="Import Natura file" type="file" accept=".natura,.naturaproj,.zip" onchange={(event)=>{const file=event.currentTarget.files?.[0];if(file)void importFile(file);event.currentTarget.value='';}}/></label>
        <div class="row">
          <button onclick={()=>exportFile(false)}>Export preset</button><button onclick={()=>exportFile(true)}>Export project</button>
          {#if 'showDirectoryPicker' in window}<button onclick={()=>void folder().catch(cause=>error=String(cause))}>Save to folder</button>{/if}
        </div>
        <p>Projects include all 16 patterns, the song and MIDI mappings.</p>
      </fieldset>
      <fieldset disabled={pending}>
        <legend>Backup</legend>
        <div class="row"><button onclick={backup}>Back up library</button><button onclick={()=>run(async()=>{message=await bridge.requestPersistentStorage()?'Persistent storage granted. Keep an independent backup too.':'Persistent storage unavailable. Export files to keep your work.';})}>Protect browser storage</button></div>
        <p>Import a backup ZIP to restore your sounds, projects and ratings.</p>
      </fieldset>
    </div>
  </div>
</section>

<style>
  .library-panel {
    display:grid;
    height:100%;
    grid-template-rows:var(--size-button) minmax(0,1fr);
    gap:var(--space-sm);
    font:var(--size-small) var(--font-body);
  }
  .library-panel :is(input,select,button,textarea) {font:inherit;letter-spacing:normal}
  .library-panel :is(input,textarea) {cursor:text}
  .library-panel :is(input[type=checkbox],input[type=file]) {margin:0;cursor:pointer}
  .library-panel :is(input[type=text],input[type=search],textarea,select) {
    color:var(--color-text);background:var(--color-lcd);
    border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-button);
    padding:var(--space-xs) var(--space-sm);height:var(--size-hit)
  }
  .library-panel button {border-color:var(--color-line);background:var(--color-panel);white-space:nowrap}
  .library-panel button :global(svg) {width:var(--space-lg);height:var(--space-lg)}
  .library-panel button.primary {background:var(--color-active);color:var(--color-panel);font-weight:600}
  .library-panel button.primary:hover:not(:disabled) {background:var(--color-text);color:var(--color-panel)}
  .library-panel .row,.library-head,nav,.library-feedback,.backup-reminder {display:flex;align-items:center;gap:var(--space-sm)}
  .library-head {gap:var(--space-lg);border-bottom:var(--size-rule) solid var(--color-line);padding-bottom:var(--space-xs)}
  nav {flex:none;gap:var(--space-xs)}
  .library-panel nav button {
    color:var(--color-muted);background:none;border:0;border-radius:0;padding:0 var(--space-md);
    font:var(--size-section) var(--font-legend);text-transform:uppercase;letter-spacing:var(--size-labelTrack)
  }
  .library-panel nav button[aria-pressed=true] {color:var(--color-active);box-shadow:inset 0 calc(-1*var(--size-focus)) var(--color-active)}
  .backup-reminder {color:var(--color-muted);flex:none}
  .backup-reminder button {padding:0 var(--space-sm)}
  .library-feedback {flex:1;color:var(--color-muted);justify-content:flex-end;min-width:0}
  .library-feedback p {line-height:1.1;max-height:var(--size-button);overflow:auto;overflow-wrap:anywhere}
  .library-feedback button {padding:0}
  .library-feedback .picking {color:var(--color-mod);font-weight:600}
  .library-feedback .picking+button {padding:0 var(--space-sm)}
  .library-stack {height:100%;overflow:auto;scroll-snap-type:y mandatory;scrollbar-width:none;overscroll-behavior:contain}
  .library-stack::-webkit-scrollbar {display:none}
  .library-page {
    height:100%;scroll-snap-align:start;scroll-snap-stop:always;
    padding:var(--size-rule) var(--space-xs);
  }
  .library-browse,.files,.compare {display:grid;gap:var(--space-lg);grid-template-rows:minmax(0,1fr)}
  .library-browse {grid-template-columns:var(--layout-oscillators-width) minmax(0,1.15fr) minmax(0,1fr)}
  .filters {display:flex;flex-direction:column;justify-content:space-between;gap:var(--space-xs);padding:0 var(--size-focus)}
  .search {position:relative;flex:1;}
  .search svg {
    position:absolute;left:var(--space-sm);top:50%;transform:translateY(-50%);
    width:var(--space-lg);height:var(--space-lg);fill:none;stroke:var(--color-muted);
    stroke-width:var(--size-focus);pointer-events:none;
  }
  .library-panel .search input {padding-left:var(--size-button);height:var(--size-button)}
  .search input::placeholder {color:var(--color-muted)}
  .filters select {flex:1}
  .chips {display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:var(--size-focus)}
  .library-panel .chips button {
    font:var(--size-section) var(--font-legend);
    padding:0 var(--size-focus);overflow:hidden;text-overflow:ellipsis;
    display:block;white-space:nowrap;
  }
  .library-panel .chips button[aria-pressed=true] {
    color:var(--color-active);background:var(--color-lcd);
    box-shadow:inset 0 calc(-1*var(--size-focus)) var(--color-active)
  }
  .chips.tags {display:flex;overflow:auto;overscroll-behavior:contain;scrollbar-width:thin;padding-bottom:var(--size-rule)}
  .library-panel .tags button {flex:1 0 auto;max-width:var(--size-deck-control-min);color:var(--color-muted);padding:0 var(--space-sm)}
  .results {
    display:grid;grid-template-rows:var(--size-hit) minmax(0,1fr);gap:var(--space-xs);
    border-inline:var(--size-rule) solid var(--color-line);
    padding:0 var(--space-md);
  }
  .result-head strong {margin-right:auto;font:var(--size-legend) var(--font-mono);color:var(--color-time);white-space:nowrap}
  .result-head .inline-label {font:var(--size-small) var(--font-body);white-space:nowrap;gap:0;cursor:pointer}
  .result-head .inline-label input[type=checkbox] {
    display:grid;place-items:center;appearance:none;background:none;
    border:0;border-radius:0;box-shadow:none;padding:0;
  }
  .result-head input[type=checkbox]::before {
    content:'';display:grid;place-items:center;width:var(--space-md);height:var(--space-md);
    background:var(--color-lcd);border:var(--size-rule) solid var(--color-muted);border-radius:var(--radius-button);
  }
  .result-head input[type=checkbox]:checked::before {
    content:'✓';font:600 var(--size-legend)/1 var(--font-body);color:var(--color-panel);
    background:var(--color-active);border-color:var(--color-active)
  }
  .library-list {
    display:grid;grid-template-columns:minmax(0,1fr);grid-auto-rows:max(20%,var(--size-hit));
    overflow:auto;overscroll-behavior:contain;scrollbar-width:thin;
  }
  .library-panel .library-list button {
    display:grid;text-align:left;padding:0 var(--space-xs);gap:var(--space-xs);
    grid-template-columns:var(--space-md) minmax(0,1.1fr) var(--size-tempo-width) minmax(0,1fr) var(--size-control);
    background:none;border:none;border-radius:0;outline-offset:calc(-1*var(--size-focus));
    border-bottom:var(--size-rule) solid var(--color-line);color:var(--color-muted);
  }
  .library-panel .library-list button[aria-selected=true] {box-shadow:inset var(--size-focus) 0 var(--color-active);background:var(--color-lcd)}
  .library-list button strong {color:var(--color-text);font-weight:600;font-size:var(--size-section)}
  .library-list button[aria-selected=true] strong,.library-list button:hover strong,.library-list .marker {color:var(--color-active)}
  .library-list button :is(strong,span),.details h3,.endpoints span {white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
  .library-list button small {font:var(--size-legend) var(--font-legend);text-align:right;letter-spacing:var(--size-labelTrack);text-transform:uppercase}
  .empty {grid-row:2;grid-column:1;display:grid;place-items:center;background:var(--color-lcd);color:var(--color-muted)}
  .library-list {grid-row:2;grid-column:1}
  .library-panel .details {display:grid;grid-template-rows:auto minmax(0,1fr) auto;gap:var(--space-xs)}
  .details h3 {font:500 var(--size-heading) var(--font-display);letter-spacing:normal;margin-right:auto}
  .description {overflow:auto;overscroll-behavior:contain;scrollbar-width:thin;line-height:1.3;overflow-wrap:anywhere}
  .description .credit {color:var(--color-time);margin-bottom:var(--space-xs)}
  .description small {display:block;margin-top:var(--space-xs)}
  .family-tree {border-left:var(--size-focus) solid var(--color-mod);padding-left:var(--space-sm);margin-bottom:var(--space-xs)}
  .library-panel .heart {padding:0}
  .heart[aria-pressed=true] :global(svg path) {fill:currentColor}
  .files {grid-template-columns:1.45fr 1.15fr 0.8fr}
  .compare {grid-template-columns:1fr 1.3fr .9fr}
  .library-panel fieldset {
    border:0;border-left:var(--size-rule) solid var(--color-line);margin:0;padding:var(--space-sm) var(--space-lg);
    min-width:0;min-height:0;display:flex;flex-direction:column;gap:var(--space-sm);
    overflow:auto;overscroll-behavior:contain;scrollbar-width:thin;
  }
  .library-panel fieldset:first-child {border:0;padding-left:0}
  .files fieldset:last-child {padding-right:0}
  .library-panel fieldset legend {color:var(--color-mod);font:var(--size-section) var(--font-legend);text-transform:uppercase;letter-spacing:var(--size-labelTrack);padding:0}
  .library-panel fieldset p {color:var(--color-muted);font-size:var(--size-section);line-height:1.3}
  .files label {flex:1;font:var(--size-small) var(--font-body);color:var(--color-muted)}
  .files textarea {resize:none;min-height:var(--size-hit)}
  .files input::file-selector-button {font:inherit;color:var(--color-text);background:var(--color-lcd);border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-button);min-height:var(--size-hit);cursor:pointer}
  .files :is(input,textarea):focus-visible {outline:var(--size-focus) solid var(--color-active);outline-offset:var(--size-rule)}
  .slot {flex:1;display:block;overflow:hidden;text-overflow:ellipsis}
  .compare .row :global(.offspring) {height:var(--size-hit);width:var(--size-control)}
  .compare .endpoints {justify-content:space-between;color:var(--color-time)}
  .morph :global(.parameter>small) {display:none}
  .morph :global(.parameter label) {display:grid;grid-template-columns:auto 1fr}
  .morph :global(.control-value) {justify-self:end}
  .morph :global(.slider-control) {grid-column:1/-1}
  .morph :global(.slider-control),.morph :global(.slider-control svg) {height:var(--size-button)}
</style>
