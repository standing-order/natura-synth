<script lang="ts">
  import Waveform from './Waveform.svelte';
  import Habitat from './Habitat.svelte';
  import PanelIcon from './PanelIcon.svelte';
  import Contour from './Contour.svelte';
  import Inlay from './Inlay.svelte';
  import {onMount,tick} from 'svelte';
  import {WebEngineBridge} from '../bridge/WebEngineBridge';
  import type {BasicPatch,AuditionKey,ModulationState,SequenceState} from '../bridge/EngineBridge';
  import {parameters,type ParameterId} from '../generated/parameters';
  import {tokens} from '../generated/tokens';
  import {version} from '../generated/version';
  import {modulation} from '../generated/modulation';
  import {TELEMETRY_WIDTH,LIVE_OFFSET,SOURCE_OFFSET,TIMING_OFFSET,NOTE_OFFSET,SOUND_OFFSET} from '../audio/ring';
  import {knobArc,knobRotation,visualFrameSlot} from './geometry';
  import ControlBank from './ControlBank.svelte';
  import OscillatorBank from './OscillatorBank.svelte';
  import {oscillatorStudies,oscillatorStudy,oscillatorAppearances,parseOscillatorAppearance,type OscillatorAppearance} from './oscillator-studies';
  import ParameterControl from './ParameterControl.svelte';
  import ModulationPanel from './ModulationPanel.svelte';
  import TuningPanel from './TuningPanel.svelte';
  import EffectsPanel from './EffectsPanel.svelte';
  import SequencerPanel from './SequencerPanel.svelte';
  import CompactSequencer from './CompactSequencer.svelte';
  import KeyboardStrip from './KeyboardStrip.svelte';
  import LibraryPanel from './LibraryPanel.svelte';
  import SystemSettings from './SystemSettings.svelte';
  import CpuMeter from './CpuMeter.svelte';
  import type {SoundMetadata} from '../store/library';
  import * as uiStorage from '../store/library';
  import './panel.css';
  import './organic-oscillators.css';
  import './instrument.css';
  import PollenPrint from './PollenPrint.svelte';
  import AbyssForm from './AbyssForm.svelte';
  import {identity,settled} from './abyss/identity';
  import './directions.css';

  const designs=['Strata','Pollen','Abyss'] as const;
  const requested=new URLSearchParams(window.location.search).get('compare');
  const initialDesign=designs.find(name=>name.toLowerCase()===requested)?.toLowerCase()??'';
  const comparing=!!initialDesign;
  const comparisonHeight=comparing?parseFloat(tokens.comparison.height):0;
  let direction=$state(initialDesign);
  const fixedPalette=$derived(comparing&&(direction==='pollen'||direction==='abyss'));
  function chooseDesign(name:typeof designs[number]){
    if(direction===name.toLowerCase())return;
    direction=name.toLowerCase();
    theme=direction==='pollen'?'light':'strata';
    applyPreferences();
    const url=new URL(window.location.href);
    url.searchParams.set('compare',direction);
    history.replaceState(history.state,'',url);
  }

  const bridge=new WebEngineBridge(message=>error=message);
  const designReview=new URLSearchParams(window.location.search).has('design');
  const requestedDesign=new URLSearchParams(window.location.search).get('design');
  let organicStudy=$state(oscillatorStudies.some(study=>study.id===requestedDesign));
  let oscillatorStyle=$state(oscillatorStudy(requestedDesign));
  const requestedAppearance=new URLSearchParams(window.location.search).get('appearance');
  const explicitAppearance=oscillatorAppearances.some(appearance=>appearance.id===requestedAppearance);
  let oscillatorAppearance=$state(parseOscillatorAppearance(requestedAppearance));
  let modState=$state.raw<ModulationState>(),sequenceState=$state.raw<SequenceState>();
  let values=$state.raw<number[]>(parameters.map(p=>Number(p.default)));
  let powered=$state(false),pending=$state(false),error=$state(''),status=$state('Flip POWER to start the instrument.');
  let patches=$state<readonly BasicPatch[]>([]),keys=$state<readonly AuditionKey[]>([]),selectedPatch=$state(0),octave=$state(3);
  let currentSound=$state<SoundMetadata>({id:'',name:'First Light',author:'DJ Natural Selection',category:'Bass',tags:[],description:'A useful starting sound.',rating:0,favorite:false,parentIds:[],createdAt:'',needsListeningReview:true});
  let libraryPanel=$state<LibraryPanel>();
  let compareSounds=$state<(SoundMetadata|undefined)[]>([]);
  let libraryMode=$state(false);
  let perform=$state(comparing),libraryVisited=$state(false),playing=$state(false);
  let introSound=$state('factory-47');
  let savingFavorite=$state(false);
  async function favorite(){
    const id=currentSound.id,favorite=!currentSound.favorite;
    savingFavorite=true;
    try{
      await bridge.annotateSound(id,{favorite});
      if(id===currentSound.id)currentSound.favorite=favorite;
      await libraryPanel?.refresh();
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}
    finally{savingFavorite=false;}
  }
  const tabIcons=['mod','lfo','seq','arp','voice','fx','tune','bank'] as const;
  const tabNames=['Modulation','LFO','Sequencer','Arpeggiator','Voice','Effects','Tuning','Browser'];
  let deckArea:HTMLDivElement;
  $effect(()=>{
    if(activeTab==='BROWSER')libraryVisited=true;
    if(deckArea)deckArea.scrollTop=0;
  });
  function toggleView(){perform=!perform;preferences();}
  let darkFinish='abyss';
  function swapLight(){
    if(theme==='light')theme=comparing?'strata':darkFinish;
    else {darkFinish=theme;theme='light';}
    applyPreferences();
  }
  async function openLibrary(key:'browse'|'save'|'compare'|'mutate'|'breed'|'evolve'){
    if(direction==='abyss'&&['mutate','breed','evolve'].includes(key)&&!perform){perform=true;preferences();}
    activeTab='BROWSER';
    await tick();
    libraryPanel?.openSection(key);
  }
  async function ensurePower(){
    if(!powered&&!pending)await togglePower();
    return powered&&!pending;
  }
  async function audition(){
    if(await ensurePower())safe(()=>bridge.playDemo());
  }
  let displayedName=$derived(libraryMode?currentSound.name:patches[selectedPatch]?.name??currentSound.name);
  let canFavorite=$derived(libraryMode&&!!currentSound.id&&
    (currentSound.id.startsWith('factory-')||libraryPanel?.hasEntry(currentSound.id)));
  let displayedDetail=$derived(libraryMode?currentSound.description:patches[selectedPatch]?.description??'');
  // Keep the exposed parameter inventory in one place, keyed by the engine IDs.
  const extraVoice=['controllers.wheel','osc3.lowrate','osc1.pitch','osc2.pitch','osc3.pitch','filterenv.velocity','ampenv.velocity','controllers.pitchdepth','controllers.filterdepth','amp.level'];
  const voicePanels=['Voice','DNA','Filter 2'].map(group=>({
    group,ids:parameters.filter(p=>p.group===group&&p.id!=='voice.dna'&&p.id!=='master.reference'||group==='Voice'&&extraVoice.includes(p.id)).map(p=>p.id)
  }));
  const stageMacros=['macro1.value','macro2.value','macro3.value','macro4.value'];
  const stageTone=['filter.cutoff','filter.emphasis','filter.contour','voice.dna'];

  let creature=$state<AbyssForm>(),cover=$state<AbyssForm>();
  let soundCode=$derived(identity(currentSound));
  const firstChoices:Record<string,string>={'factory-47':'Sequence','factory-00':'Bass','factory-16':'Pad','factory-30':'Pluck'};
  const introCode=$derived(identity({id:introSound,name:'',category:firstChoices[introSound]}));
  // Committing Evolve is an edit inside the same document. Its undo history can
  // contain both the live pair and the single portrait that edit produced.
  const portraits=new Map<number,{single?:SoundMetadata;active?:SoundMetadata}>();
  let currentStamp=0,awaitingStamp=false,lastBlend=-1;
  function remember(stamp:number,meta:SoundMetadata){
    const entry=portraits.get(stamp)??{};
    if(meta.organism?.length===128)entry.active=meta;
    else entry.single=meta;
    portraits.set(stamp,entry);
    // History is bounded. A visual reference is only needed while undo can reach it.
    if(portraits.size>256)portraits.delete(portraits.keys().next().value!);
  }
  let requestStamp=0;
  function libraryCurrent(metadata:SoundMetadata){
    const request=bridge.soundStamp();
    if(request!==requestStamp){
      currentStamp=requestStamp=request;awaitingStamp=true;lastBlend=-1;
    }
    currentSound={...metadata,organism:identity(metadata)};
    remember(currentStamp,currentSound);
    libraryMode=true;
  }
  function basicSound(at:number){
    currentSound={...currentSound,id:'',organism:undefined,project:false,name:patches[at]?.name??'First Light',
      description:patches[at]?.description??'',category:'Bass',tags:[],favorite:false,parentIds:[]};
    libraryMode=false;currentStamp=0;lastBlend=-1;
  }
  function followSound(stamp:number,blend:number,patch:number){
    // The bridge drains its queue on read. Skip at most one older sample,
    // since a rapid Undo can skip the acknowledged stamp altogether.
    const stale=awaitingStamp&&stamp!==currentStamp;
    awaitingStamp=false;
    if(stale)return;
    if(stamp!==currentStamp){
      const entry=portraits.get(stamp);
      const restored=blend>=0?entry?.active??entry?.single:entry?.single??entry?.active;
      if(stamp===0)basicSound(patch);
      else if(restored){currentSound=restored;libraryMode=true;currentStamp=stamp;}
      else return; // Its document is still loading.
      lastBlend=-1;
    }else if(!stamp&&!libraryMode&&patch!==selectedPatch)basicSound(patch);
    if(lastBlend>=0&&blend<0&&soundCode.length===128){
      // An edit commits the current morph. Preserve the A/B pair for Undo.
      currentSound={...currentSound,organism:settled(soundCode,lastBlend)};
      remember(stamp,currentSound);
    }else if(blend>=0&&lastBlend<0){
      const restored=portraits.get(stamp)?.active;
      if(restored)currentSound=restored;
    }
    lastBlend=blend;
    creature?.morph(blend);
  }
  async function previousNext(delta:number){try{if(!libraryMode){loadPatch((selectedPatch+patches.length+delta)%patches.length);return;}const sounds=(await bridge.library()).filter(e=>!e.project),at=sounds.findIndex(e=>e.id===currentSound.id);if(sounds.length)libraryCurrent(await bridge.loadSound(sounds[(at+sounds.length+delta)%sounds.length].id,false));}catch(cause){error=cause instanceof Error?cause.message:String(cause);}}
  async function libraryAction(action:'save'|'saveAs'){await openLibrary('save');await libraryPanel?.save(action==='saveAs');}
  async function dropFile(event:DragEvent){event.preventDefault();const file=event.dataTransfer?.files[0];if(!file||!file.name.match(/\.(natura|naturaproj|zip)$/i))return;await openLibrary('save');await libraryPanel?.importFile(file);}
  const tabs=['MOD','LFO','SEQ','ARP','VOICE','FX','TUNE','BROWSER'] as const;
  let topModal=$state('');
  let activeTab=$state<typeof tabs[number]>('SEQ'),theme=$state<string>(initialDesign==='pollen'?'light':comparing||designReview?'strata':'abyss'),zoom=$state('fit'),scale=$state(1),phone=$state(false),reduceMotion=$state(false),systemMotion=$state(false),welcomeDismissed=$state(comparing);
  let contextIndex=$state<number|null>(null),contextSource=$state(1),learnLow=$state(0),learnHigh=$state(100),learnPerPatch=$state(false),learnOmni=$state(true),copiedValue=$state<number|null>(null),lcdIndex=$state<number|null>(null);
  let midiInputs=$state<readonly {id:string;name:string}[]>([]),midiOutputs=$state<readonly {id:string;name:string}[]>([]),midiId=$state(''),midiOutputId=$state(''),midiStatus=$state('MIDI disconnected'),inputStatus=$state('Audio input disconnected'),inputConnected=$state(false),devicePending=$state(false);
  let settingsDialog:HTMLDialogElement,welcomeDialog:HTMLDialogElement,aboutDialog:HTMLDialogElement,helpDialog:HTMLDialogElement,manualDialog:HTMLDialogElement,editorDialog:HTMLDialogElement;
  let scope:{paint:(data?:Float64Array)=>void},pilot:HTMLElement,outputMeter:HTMLElement,clipLed:HTMLElement,positionText:HTMLOutputElement;
  let frameText:HTMLElement,peakText:HTMLElement,noteText:HTMLElement,levelText:HTMLElement,activeText:HTMLElement,stealsText:HTMLElement,keyboardText:HTMLElement,gapsText:HTMLElement;
  let compact=$state<{paint(data:Float64Array):void;releaseLocks():void}>(),sequencePanel=$state<{paint(data:Float64Array):void;selectStep(index:number,locks?:boolean):void;showCapture():void;showGrid():void;releaseLocks():void}>(),keyboardStrip=$state<{reset():void}>();
  const isolated=globalThis.crossOriginIsolated===true,clockSourceIndex=parameters.findIndex(p=>p.id==='clock.source');
  const index=(id:string)=>parameters.findIndex(p=>p.id===id);
  let macroLabels=$derived(Object.fromEntries((modState?.macros??[]).map((macro,i)=>['macro'+(i+1)+'.value',macro.label])));
  const modControls=new Map<HTMLElement,{index:number;range:SVGPathElement;dot:SVGSVGElement;knob:boolean;low?:number;high?:number;active?:boolean;position?:number}>(),sourceMeters=new Map<HTMLSpanElement,{source:number;bar:HTMLElement;min:number;max:number;value?:number}>(),keyButtons=new Map<number,HTMLButtonElement>(),voiceLeds=new Map<number,HTMLElement>(),patternPads=new Map<number,HTMLElement>();
  function registerMod(node:HTMLElement,index:number){const range=node.querySelector<SVGPathElement>('.mod-range'),dot=node.querySelector<SVGSVGElement>('.mod-live');if(range&&dot)modControls.set(node,{index,range,dot,knob:!!node.querySelector('[data-mod-kind="knob"]')});return{destroy:()=>modControls.delete(node)};}
  function registerSource(node:HTMLSpanElement,source:number){sourceMeters.set(node,{source,bar:node.querySelector<HTMLElement>('i')!,min:Number(node.getAttribute('aria-valuemin')),max:Number(node.getAttribute('aria-valuemax'))});return{destroy:()=>sourceMeters.delete(node)};}
  function registerKey(node:HTMLButtonElement,note:number){keyButtons.set(note,node);return{destroy(){if(node.dataset.uiHeld==='true')safe(()=>bridge.noteOff(note));keyButtons.delete(note);}};}
  function registerLed(node:HTMLElement,index:number){voiceLeds.set(index,node);return{destroy:()=>voiceLeds.delete(index)};}
  function registerPad(node:HTMLElement,index:number){patternPads.set(index,node);return{destroy:()=>patternPads.delete(index)};}
  function safe(action:()=>void){try{action();error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}}
  function change(index:number,value:number){safe(()=>{const next=values.slice();next[index]=value;values=next;bridge.setParameter(parameters[index].id,value);});}
  const begin=(index:number)=>{lcdIndex=index;bridge.beginGesture(parameters[index].id);};
  const end=(index:number)=>{bridge.endGesture(parameters[index].id);if(lcdIndex===index)lcdIndex=null;};
  function configure(index:number){contextIndex=index;void tick().then(()=>document.querySelector<HTMLElement>('.control-menu button')?.focus());}
  const assign=(index:number,source:number)=>safe(()=>bridge.assignModulation(source,index));
  function normalized(index:number,value:number){const p=parameters[index];value=Math.max(p.min,Math.min(p.max,value));return 'scale' in p&&p.scale==='log'?Math.log(value/p.min)/Math.log(p.max/p.min):((value-p.min)/(p.max-p.min))**p.skew;}
  const format=(index:number)=>{const p=parameters[index];return p.name.toUpperCase()+' '+values[index].toLocaleString(undefined,{maximumFractionDigits:2})+(p.unit?' '+p.unit:'');};
  function panic(){compact?.releaseLocks();safe(()=>{bridge.panic();keyboardStrip?.reset();});}
  async function togglePower(){pending=true;error='';try{if(powered)keyboardStrip?.reset();const audio=await bridge.setPower(!powered);powered=audio.powered;patches=bridge.getPatches();keys=bridge.getKeyboardBank(octave);status=powered?'Ready. Play the keys or press Play.':'Audio is off';if(!powered){playing=false;scope?.paint();creature?.level(0,0,.6,0,0,0);midiInputs=[];midiOutputs=[];midiId='';midiOutputId='';midiStatus='MIDI disconnected';inputConnected=false;inputStatus='Audio input disconnected';}}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{pending=false;}}
  function loadPatch(at:number){safe(()=>{
    values=Array.from(bridge.loadPatch(at));selectedPatch=at;basicSound(at);
    requestStamp=bridge.soundStamp();awaitingStamp=true;
  });}
  async function connectMidi(){devicePending=true;try{midiInputs=await bridge.connectMidi();midiId=midiInputs[0]?.id??'';midiOutputs=bridge.getMidiOutputs();midiStatus='MIDI connected';error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{devicePending=false;}}
  function selectMidiOutput(event:Event){const select=event.currentTarget as HTMLSelectElement;safe(()=>{bridge.selectMidiOutput(select.value);midiOutputId=select.value;});select.value=midiOutputId;}
  async function connectInput(){devicePending=true;try{inputStatus=await bridge.connectInput();inputConnected=true;error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{devicePending=false;}}
  async function exportMidi(){try{const text=await bridge.exportMappings(),url=URL.createObjectURL(new Blob([text],{type:'text/plain;charset=utf-8'})),link=document.createElement('a');link.href=url;link.download='natura-midi.naturamidi';link.click();URL.revokeObjectURL(url);}catch(cause){error=String(cause);}}
  async function importMidi(event:Event){const input=event.currentTarget as HTMLInputElement,file=input.files?.[0];if(!file)return;try{await bridge.importMappings(await file.text());error='';}catch(cause){error=cause instanceof Error?cause.message:String(cause);}finally{input.value='';}}
  function fit(){
    const l=tokens.layout,panelHeight=parseFloat(l['panel-height']);
    phone=window.innerWidth<parseFloat(l.phone);
    const available=(window.innerHeight-comparisonHeight)/panelHeight;
    const minimum=Number(l['zoom-min'])-comparisonHeight/panelHeight;
    scale=zoom==='fit'?Math.max(minimum,Math.min(Number(l['zoom-max']),window.innerWidth/parseFloat(l['panel-width']),available)):Number(zoom);
  }
  let preferenceRevision=0;
  function restorePreferences(saved:Record<string,unknown>){if(comparing){reduceMotion=saved.reduceMotion===true;return;}perform=saved.perform===true;if(['abyss','strata','light','classic','night','highContrast'].includes(String(saved.theme)))theme=String(saved.theme);if(saved.zoom==='fit'||[.75,1,1.25,1.5,1.75,2].includes(Number(saved.zoom)))zoom=String(saved.zoom);reduceMotion=saved.reduceMotion===true;welcomeDismissed=saved.welcomeDismissed===true;if(!explicitAppearance)oscillatorAppearance=parseOscillatorAppearance(typeof saved.oscillatorAppearance==='string'?saved.oscillatorAppearance:null);}
  function preferences(){if(comparing)return;preferenceRevision++;const saved={theme,perform,zoom,reduceMotion,welcomeDismissed,oscillatorAppearance};try{localStorage.setItem('natura.ui.v1',JSON.stringify(saved));}catch{/* The fast startup mirror is optional. */}void uiStorage.setSetting('ui.v1',saved).catch(()=>{/* File exports remain available when site storage is denied. */});}

  function updateStudyUrl(){if(!designReview)return;const url=new URL(window.location.href);url.searchParams.set('design',organicStudy?oscillatorStyle:'classic');if(organicStudy&&oscillatorStyle==='strata')url.searchParams.set('appearance',oscillatorAppearance);else url.searchParams.delete('appearance');history.replaceState(history.state,'',url);}
  function changeAppearance(appearance:OscillatorAppearance){oscillatorAppearance=appearance;preferences();updateStudyUrl();}
  function applyPreferences(){if(!comparing)direction=theme==='abyss'?'abyss':'';
    if(direction)document.documentElement.dataset.direction=direction;else delete document.documentElement.dataset.direction;
    if(reduceMotion||systemMotion)scope?.paint();document.documentElement.dataset.theme=theme;document.documentElement.dataset.reduceMotion=String(reduceMotion||systemMotion);preferences();fit();}
  function dismissWelcome(){welcomeDismissed=true;preferences();welcomeDialog.close();}
  async function firstAction(action:'browse'|'demo'|'midi'){
    const fresh=!welcomeDismissed;
    if(settingsDialog.open)settingsDialog.close();
    if(fresh&&theme==='abyss')perform=true;
    dismissWelcome();
    if(action==='browse'){await openLibrary('browse');return;}
    if(!powered)await togglePower();
    if(!powered)return;
    if(action==='midi'){await connectMidi();return;}
    perform=true;preferences();
    // Reopening tips must never replace the user's existing pattern.
    if(!fresh){await audition();return;}
    await loadDemo();
  }
  async function loadDemo(){
    try{
      libraryCurrent(await bridge.loadSound(introSound,true));
      bridge.setParameter('seq.enabled',1);
      bridge.transport('restart');
    }catch(cause){error=cause instanceof Error?cause.message:String(cause);}
  }
  async function fullscreen(){try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen();}catch{error='Fullscreen is unavailable here. Use the zoom control instead.';}}
  function checkAppFocus(){setTimeout(()=>{const frame=manualDialog?.querySelector('iframe');if(!(manualDialog?.open&&document.activeElement===frame&&document.hasFocus()))panic();},0);}
  // Leaving the guide frame for its Close button still keeps focus inside the app.
  function checkHelpFocus(){setTimeout(()=>{if(!document.hasFocus())panic();},0);}
  function helpMessage(event:MessageEvent){if(event.origin!==location.origin||event.source!==manualDialog?.querySelector('iframe')?.contentWindow)return;if(event.data?.type==='natura-close-help')manualDialog.close();else if(event.data?.type==='natura-help-keyup'&&typeof event.data.code==='string')safe(()=>{bridge.keyboard(event.data.code,false);});else if(event.data?.type==='natura-help-focus-check')checkHelpFocus();}
  function trapFocus(event:KeyboardEvent){if(event.key!=='Tab')return;const dialog=event.currentTarget as HTMLDialogElement,items=Array.from(dialog.querySelectorAll<HTMLElement>('button:not(:disabled),input:not(:disabled),select:not(:disabled),textarea:not(:disabled),a[href],iframe,[tabindex]:not([tabindex="-1"])')).filter(node=>node.getClientRects().length>0&&getComputedStyle(node).visibility!=='hidden'),first=items[0],last=items.at(-1);if(!first)return;if(event.shiftKey&&(document.activeElement===first||!dialog.contains(document.activeElement))){event.preventDefault();last?.focus();}else if(!event.shiftKey&&(document.activeElement===last||!dialog.contains(document.activeElement))){event.preventDefault();first.focus();}}
  // Native dialogs stack in opening order, independent of their DOM order.
  let dialogs:HTMLDialogElement[]=[];
  function syncDialogs(){
    dialogs=dialogs.filter(dialog=>dialog.open);
    topModal=dialogs.at(-1)?.id??'';
  }
  function show(dialog:HTMLDialogElement){
    if(dialog.open)return;
    dialog.showModal();
    dialogs=dialogs.filter(item=>item!==dialog);
    dialogs.push(dialog);
    syncDialogs();
  }
  function openEditor(selected:number,locks=false){compact?.releaseLocks();sequencePanel?.selectStep(selected,locks);show(editorDialog);}
  function tabKey(event:KeyboardEvent,at:number){let next=at;if(event.key==='ArrowRight')next=(at+1)%tabs.length;else if(event.key==='ArrowLeft')next=(at+tabs.length-1)%tabs.length;else if(event.key==='Home')next=0;else if(event.key==='End')next=tabs.length-1;else return;event.preventDefault();activeTab=tabs[next];void tick().then(()=>document.getElementById('tab-'+tabs[next])?.focus());}
  const write=(node:HTMLElement|undefined,text:string)=>{if(!node)return;const child=node.firstChild;if(child?.nodeType===Node.TEXT_NODE&&!child.nextSibling){if(child.nodeValue!==text)child.nodeValue=text;}else if(node.textContent!==text)node.textContent=text;};
  onMount(()=>{
    const storedPreferences=uiStorage.setting<Record<string,unknown>>('ui.v1');let legacyPreferences=false;
    try{const saved=JSON.parse(localStorage.getItem('natura.ui.v1')??'null');if(saved&&typeof saved==='object'){legacyPreferences=true;restorePreferences(saved);}}catch{/* Invalid UI preferences fall back to Strata/Fit. */}

    const media=matchMedia('(prefers-reduced-motion: reduce)'),motion=()=>{systemMotion=media.matches;applyPreferences();};motion();media.addEventListener('change',motion);window.addEventListener('resize',fit);document.addEventListener('fullscreenchange',fit);
    const initialRevision=preferenceRevision;void storedPreferences.then(saved=>{if(!legacyPreferences&&saved&&preferenceRevision===initialRevision){restorePreferences(saved);applyPreferences();if(welcomeDismissed&&welcomeDialog.open)welcomeDialog.close();}else if(!saved)preferences();}).catch(()=>{/* Preferences remain usable without IndexedDB. */});
    if(!welcomeDismissed&&!phone)show(welcomeDialog);
    const cutoff=index('filter.cutoff'),emphasis=index('filter.emphasis'),drive=index('master.drive');
    const fxDrive=index('fx.drive.enabled'),wet=index('fx.drive.mix'),gain=index('fx.drive.amount');
    const delay=index('fx.delay.enabled'),echo=index('fx.delay.mix'),reverb=index('fx.reverb.enabled'),space=index('fx.reverb.mix');
    const live=(i:number)=>normalized(i,data[LIVE_OFFSET+i]);
    const data=new Float64Array(TELEMETRY_WIDTH);let raf=0,lastErrorCount=0,lastText=0,running=false,paintSlot=-1,meterSlot=-1;
    function paint(now:number){
      const slot=visualFrameSlot(now,tokens.motion['visual-hz']);if(slot===paintSlot){raf=requestAnimationFrame(paint);return;}paintSlot=slot;
      if(bridge.readTelemetry(data)){
        const nextMeterSlot=visualFrameSlot(now,tokens.motion['telemetry-hz']),continuous=!topModal&&nextMeterSlot!==meterSlot;if(continuous)meterSlot=nextMeterSlot;
        const nextSequence=bridge.getSequenceState();if(nextSequence!==sequenceState)sequenceState=nextSequence;const nextMod=bridge.getModulationState();if(nextMod!==modState)modState=nextMod;
        if(!topModal)compact?.paint(data);if(editorDialog.open)sequencePanel?.paint(data);running=data[TIMING_OFFSET]===1;if(playing!==running)playing=running;
        if(modState)for(const nodes of modControls.values()){
          const range=modState.ranges[nodes.index],active=!!range&&range.low!==range.high;
          if(nodes.low!==range?.low||nodes.high!==range?.high){nodes.low=range?.low;nodes.high=range?.high;const low=range?normalized(nodes.index,range.low):0,high=range?normalized(nodes.index,range.high):0,path=active?(nodes.knob?knobArc(low,high):'M'+(6+low*100)+' 6H'+(6+high*100)):'';nodes.range.setAttribute('d',path);}
          if(nodes.active!==active){nodes.active=active;nodes.dot.setAttribute('visibility',active?'visible':'hidden');}
          if(active&&continuous){const at=normalized(nodes.index,data[LIVE_OFFSET+nodes.index]);if(nodes.position!==at){nodes.position=at;nodes.dot.style.transform=nodes.knob?'rotate('+knobRotation(at)+'deg)':'translate('+((6+at*100)/112*100)+'%,25%)';}}
        }
        if(continuous)for(const [meter,item] of sourceMeters){const value=data[SOURCE_OFFSET+item.source];if(item.value!==value){item.value=value;item.bar.style.transform='scaleX('+Math.max(0,Math.min(1,(value-item.min)/(item.max-item.min)))+')';}if(now-lastText>100&&meter.getAttribute('aria-valuenow')!==String(value))meter.setAttribute('aria-valuenow',String(value));}
        if(!topModal){for(const [at,node] of voiceLeds){const active=String(data[48+at]>.001);if(node.dataset.active!==active)node.dataset.active=active;}
        for(const [note,node] of keyButtons){const active=String(!!((data[NOTE_OFFSET+(note>>>5)]>>>(note&31))&1));if(node.dataset.playing!==active){node.dataset.playing=active;node.setAttribute('aria-pressed',active);}}
        for(const [at,node] of patternPads){const state=at===data[TIMING_OFFSET+3]?'queued':at===data[TIMING_OFFSET+2]?'current':sequenceState?.filled[at]?'filled':'empty';if(node.dataset.status!==state)node.dataset.status=state;}}
        let nextValues:number[]|undefined;for(let i=0;i<parameters.length;i++)if(values[i]!==data[80+i]){nextValues??=values.slice();nextValues[i]=data[80+i];}if(nextValues)values=nextValues;
        followSound(data[SOUND_OFFSET],data[SOUND_OFFSET+1],data[39]);
        if(creature&&continuous&&!phone&&!(reduceMotion||systemMotion)){
          creature.level(data[1],data[2],live(cutoff),live(emphasis),
            Math.max(live(drive),live(fxDrive)*live(gain)*live(wet)),
            Math.max(live(delay)*live(echo),live(reverb)*live(space)));
        }
        if(selectedPatch!==data[39])selectedPatch=data[39];if(octave!==data[42]){octave=data[42];keys=bridge.getKeyboardBank(octave);}
        if(continuous&&!(reduceMotion||systemMotion)){scope.paint(data);pilot.style.opacity=String(Math.min(1,.4+data[1]));}
        if(continuous){const peak=Math.min(1,data[1]);outputMeter.style.transform='scaleX('+peak+')';const level=peak>.891?'clip':peak>.501?'hot':'normal';if(outputMeter.dataset.level!==level)outputMeter.dataset.level=level;const clipping=String(peak>.891);if(clipLed.dataset.active!==clipping){clipLed.dataset.active=clipping;clipLed.setAttribute('aria-label',peak>.891?'Clip detected':'No clip');}}
        if(now-lastText>100){lastText=now;write(frameText,Math.trunc(data[0]).toLocaleString());write(peakText,data[1].toFixed(4));write(noteText,String(data[36]));write(levelText,data[37].toFixed(4));write(activeText,String(data[40]));write(stealsText,String(data[41]));write(keyboardText,'C'+data[42]+' · velocity '+data[43]);write(gapsText,String(data[44]));write(positionText,(data[TIMING_OFFSET+10]?'Count-in':running?'Playing':'Stopped')+' · '+data[TIMING_OFFSET+8].toFixed(1)+' BPM · quarter '+data[TIMING_OFFSET+1].toFixed(2)+' · '+(data[TIMING_OFFSET+2]+1)+':'+(data[TIMING_OFFSET+4]+1));}
        if(data[38]>lastErrorCount){error='A note queue overflowed. Press All notes off and try again.';lastErrorCount=data[38];}
      }
      if(!phone&&!document.hidden){
        if(topModal==='welcome-overlay')cover?.paint(now);
        else if(!topModal)creature?.paint(now);
      }
      raf=requestAnimationFrame(paint);
    }
    const keyDown=(event:KeyboardEvent)=>{
      const target=event.target as HTMLElement,command=event.metaKey||event.ctrlKey;
      // Reading a guide or a tip must never edit the patch behind it. Key-up
      // still goes to the engine so a note held before the dialog can end.
      if(welcomeDialog.open||aboutDialog.open||helpDialog.open||manualDialog.open){
        if(command&&(event.code==='KeyS'||event.code==='KeyE'))event.preventDefault();
        return;
      }
      if(command&&event.code==='KeyS'){
        event.preventDefault();
        if(event.repeat||settingsDialog.open||editorDialog.open)return;
        if(powered)void libraryAction(event.shiftKey?'saveAs':'save');
        else error='Turn POWER on before saving a sound.';
        return;
      }
      if(event.code==='Escape'&&contextIndex!==null){contextIndex=null;return;}
      if(event.repeat||target.isContentEditable||target.closest('textarea,select,input:not([type="range"]):not([type="checkbox"])'))return;
      if(powered&&!settingsDialog.open){
        if(command&&event.code==='KeyZ'&&!sequenceState?.recording){
          event.preventDefault();safe(()=>event.shiftKey?bridge.redo():bridge.undo());return;
        }
        if(command&&event.code==='KeyE'){
          event.preventDefault();
          if(!editorDialog.open)openEditor(sequenceState?.entryStep??0);
          sequencePanel?.showGrid();return;
        }
        if(!command&&event.shiftKey&&event.code==='KeyR'){
          event.preventDefault();safe(()=>bridge.setRecording(!sequenceState?.recording,sequenceState?.quantize??100));return;
        }
      }
      if(event.altKey||command)return;
      if(event.key==='?'){event.preventDefault();show(manualDialog);return;}
      if(event.code==='Space'&&powered&&!event.defaultPrevented&&
        (!target.closest('button,input')||target.closest('.transport-key,.mode-button,[role="option"]'))){
        event.preventDefault();safe(()=>bridge.transport(event.shiftKey?'restart':running?'stop':'play'));return;
      }
      if(bridge.keyboard(event.code,true))event.preventDefault();
    };
    const keyUp=(event:KeyboardEvent)=>{if(bridge.keyboard(event.code,false))event.preventDefault();};
    const visibility=()=>{if(document.hidden)panic();};window.addEventListener('keydown',keyDown);window.addEventListener('keyup',keyUp);window.addEventListener('blur',checkAppFocus);document.addEventListener('visibilitychange',visibility);raf=requestAnimationFrame(paint);
    return()=>{cancelAnimationFrame(raf);window.removeEventListener('keydown',keyDown);window.removeEventListener('keyup',keyUp);window.removeEventListener('blur',checkAppFocus);document.removeEventListener('visibilitychange',visibility);window.removeEventListener('resize',fit);document.removeEventListener('fullscreenchange',fit);media.removeEventListener('change',motion);void bridge.dispose();};
  });
</script>

{#snippet bank(ids:readonly string[],className='',size:'l'|'m'|'s'='m',large:string[]=[],small:string[]=[])}
  <ControlBank {ids} {values} {change} {begin} {end} {configure} {assign} {registerMod} {size} {large} {small} {className} labels={macroLabels}/>
{/snippet}
<svelte:window onmessage={helpMessage} ondragover={(event)=>{if(event.dataTransfer?.types.includes('Files'))event.preventDefault();}} ondrop={dropFile}/>
<main aria-hidden={topModal?true:undefined} class="panel-workspace" class:phone style={'--panel-scale:'+scale}>
  {#if !phone}<h1 class="sr-only">NATURA</h1>{/if}
  {#if phone}<div class="bigger-screen"><img src="/brand/symbol-bone.svg" alt=""/><h1>Natura needs a bigger screen</h1><p>Open Natura Synth on a desktop or laptop. The panel needs at least 960 × 600 pixels.</p><p>Survival of the Fattest.</p>{#if powered}<button disabled={pending} onclick={togglePower}>Turn sound off</button>{/if}</div>{/if}
  <div class="panel-stage" style={'width:'+parseFloat(tokens.layout['panel-width'])*scale+'px;height:'+(comparisonHeight+parseFloat(tokens.layout['panel-height'])*scale)+'px'}>
    {#if comparing}
      <div class="compare-strip">
        <span class="compare-title">Natura <i></i> Design study</span>
        <div class="directions" role="group" aria-label="Compare designs">
          {#each designs as name,i}
            <button aria-label={name} aria-pressed={direction===name.toLowerCase()} onclick={()=>chooseDesign(name)}>
              <span aria-hidden="true">{'ABC'[i]}</span>{name}
            </button>
          {/each}
        </div>
        {#if !powered}
          <button class="compare-play" disabled={pending} onclick={async()=>{if(await ensurePower())await loadDemo();}}><PanelIcon name="play"/>Play demo</button>
        {:else}
          <button class="compare-play" onclick={()=>safe(()=>bridge.transport(playing?'stop':'play'))}><PanelIcon name={playing?'stop':'play'}/>{playing?'Stop playback':'Play pattern'}</button>
        {/if}
      </div>
    {/if}
    <div class="instrument" class:perform data-powered={powered} data-testid="instrument" aria-label="Natura Synth panel">
      <div class="metal-trim"></div>
      <header class="top-bar">
        <button class="brand-lockup" aria-label="About Natura Synth" onclick={()=>show(aboutDialog)}><img src={'/brand/wordmark-'+(theme==='light'?'tar':theme==='highContrast'?'white':'bone')+'.svg'} alt="NATURA"/><small>by DJ NATURAL SELECTION</small></button>
        <button class="mode-button" aria-label={perform?'Design sound':'Perform sound'} title={perform?'Return to the full signal path':'Large controls and live waveform'} onclick={toggleView}><PanelIcon name={perform?'edit':'perform'}/>{perform?'Design':'Perform'}</button>
        <div class="preset-bank">
          <button aria-label="Previous patch" disabled={!powered} onclick={()=>previousNext(-1)}><PanelIcon name="previous"/></button>
          <div class="preset-lcd">
            {#if libraryMode}
              <button class="preset-name" aria-label="Browse presets" onclick={()=>openLibrary('browse')}>{currentSound.name}</button>
            {:else}
              <select aria-label="Basic patch" value={selectedPatch} disabled={!powered} onchange={(event)=>loadPatch(Number(event.currentTarget.value))}>
                {#if !patches.length}<option value={0}>First Light</option>{/if}
                {#each patches as patch}<option value={patch.index}>{patch.name}</option>{/each}
              </select>
            {/if}
            {#if lcdIndex!==null}<output class="lcd-live" aria-live="off">{format(lcdIndex)}</output>{/if}
          </div>
          <button aria-label="Next patch" disabled={!powered} onclick={()=>previousNext(1)}><PanelIcon name="next"/></button>
          <button class="bank-button" aria-label="Open preset browser" onclick={()=>openLibrary('browse')}><PanelIcon name="bank"/>Sounds</button>
        </div>
        <div class="history-tools">
          <button disabled={!powered} title="Save and export" aria-label="Open save and files" onclick={()=>openLibrary('save')}><PanelIcon name="save"/></button>
          <button disabled={!powered} title="Compare sounds" aria-label="Open compare" onclick={()=>openLibrary('compare')}>A/B</button>
          <button disabled={!powered||sequenceState?.recording} title="Undo" aria-label="Undo edit" onclick={()=>safe(()=>bridge.undo())}><PanelIcon name="undo"/></button>
          <button disabled={!powered||sequenceState?.recording} title="Redo" aria-label="Redo edit" onclick={()=>safe(()=>bridge.redo())}><PanelIcon name="redo"/></button>
        </div>
        <div class="selection-tools">
          {#each ['mutate','breed','evolve'] as const as tool}
            <button aria-label={'Open '+tool} onclick={()=>openLibrary(tool)}><PanelIcon name={tool}/>{tool}</button>
          {/each}
        </div>
        {#if !perform}
          <div class="top-macros">{@render bank(stageMacros,'','s')}{@render bank(['voice.dna'],'top-dna','s')}</div>
        {:else}
          <div class="play-actions">
            {#if canFavorite}<button aria-label="Favorite current preset" disabled={savingFavorite} aria-pressed={currentSound.favorite} onclick={favorite}><PanelIcon name="favorite"/>{currentSound.favorite?'Favorited':'Favorite'}</button>{/if}
            <button disabled={pending} onclick={audition}><PanelIcon name="play"/>Audition phrase</button><button disabled={!powered} onclick={panic}>Silence notes</button></div>
        {/if}
        <div class="utilities">
          <CpuMeter {bridge} active={powered&&(!phone||topModal==='settings-overlay')}/>
          {#if !fixedPalette}<button aria-label={theme==='light'?'Switch to dark theme':'Switch to light theme'} title="Switch light or dark" onclick={swapLight}><PanelIcon name={theme==='light'?'moon':'sun'}/></button>{/if}
          <button aria-label="Help" title="Help" onclick={()=>show(manualDialog)}>?</button>
          <button class="settings-button" aria-label="Settings" title="Settings" onclick={()=>show(settingsDialog)}><PanelIcon name="settings"/></button>
        </div>
      </header>
      <div class="transport-bar" role="group" aria-label="Transport">
        <button disabled={!powered} class="transport-key" aria-label="Play" title="Play · Space" aria-pressed={playing} onclick={()=>safe(()=>bridge.transport('play'))}><PanelIcon name="play"/></button><button disabled={!powered} class="transport-key" aria-label="Stop" title="Stop" onclick={()=>safe(()=>bridge.transport('stop'))}><PanelIcon name="stop"/></button><button disabled={!powered} class="transport-key" aria-label="Restart" title="Restart · Shift Space" onclick={()=>safe(()=>bridge.transport('restart'))}><PanelIcon name="restart"/></button>
        <button disabled={!powered} aria-label="Record sequence" aria-pressed={sequenceState?.recording??false} onclick={()=>safe(()=>bridge.setRecording(!sequenceState?.recording,sequenceState?.quantize??100))} title="Record sequence · Shift R"><PanelIcon name="record"/></button><button disabled={!powered} onclick={()=>{openEditor(0);sequencePanel?.showCapture();}}>EXPORT / REC</button>
        <div class="tempo-control">{@render bank(['clock.tempo'],'','s')}</div><button disabled={!powered} onclick={()=>safe(()=>bridge.transport('tap'))}>TAP</button>
        {@render bank(['clock.swing'],'transport-controls','s')}
        <div class="time-signature">{#each ['clock.numerator','clock.denominator'] as id}{@const p=parameters[index(id)]}<label><span class="sr-only">{p.name}</span>{#if 'options' in p}<select aria-label={p.name} value={values[index(id)]} onchange={(event)=>change(index(id),Number(event.currentTarget.value))}>{#each p.options as option}<option value={option.value}>{option.label}</option>{/each}</select>{:else}<input type="number" aria-label={p.name} min={p.min} max={p.max} step={'step' in p?p.step:1} value={values[index(id)]} onchange={(event)=>change(index(id),event.currentTarget.valueAsNumber)}/>{/if}</label>{#if id==='clock.numerator'}<span>/</span>{/if}{/each}</div>
        {#each ['clock.metronome','clock.countin'] as id}{@const p=parameters[index(id)]}<label class="transport-choice">{p.name}<select aria-label={p.name} value={values[index(id)]} onchange={(event)=>change(index(id),Number(event.currentTarget.value))}>{#each ('options' in p?p.options:[]) as option}<option value={option.value}>{option.label}</option>{/each}</select></label>{/each}
        <div class="transport-patterns" aria-label="Pattern slots">{#each Array.from({length:16},(_,i)=>i) as at}<button use:registerPad={at} disabled={!powered} aria-label={'Pattern '+(at+1)+(sequenceState?.filled[at]?' filled':' empty')} onclick={()=>safe(()=>bridge.selectPattern(at,0))}>{at+1}</button>{/each}</div>
        <button disabled={!powered} onpointerdown={(event)=>{event.currentTarget.setPointerCapture(event.pointerId);safe(()=>bridge.fill(true));}} onpointerup={()=>safe(()=>bridge.fill(false))} onpointercancel={()=>safe(()=>bridge.fill(false))} onlostpointercapture={()=>safe(()=>bridge.fill(false))} onkeydown={(event)=>{if(event.key===' '||event.key==='Enter'){event.preventDefault();safe(()=>bridge.fill(true));}}} onkeyup={()=>safe(()=>bridge.fill(false))} onblur={()=>safe(()=>bridge.fill(false))}>FILL</button>
        <button aria-label="MIDI settings" onclick={()=>show(settingsDialog)}>MIDI <i class="status-dot" data-active={midiInputs.length>0}></i></button>
      </div>
      <div class="walnut left"><Inlay/></div><div class="walnut right"><Inlay/></div>{#each ['tl','tr','bl','br'] as corner}<i class={'hex-screw '+corner}></i>{/each}
      <div class="main-panel">
        {#if perform}
          <section class="performance-surface" aria-label="Performance">
            <div class="portrait">
              {#if direction==='pollen'}<PollenPrint/>
              {:else if direction==='abyss'}<AbyssForm bind:this={creature} code={soundCode} reduced={reduceMotion||systemMotion}/>
              {:else}<Habitat family={libraryMode?currentSound.category:''}/>{/if}
              <div class="sound-caption">
                <span class="folio">{libraryMode?currentSound.category:'Studio patch'}{libraryMode&&currentSound.tags.length?'  /  '+currentSound.tags.slice(0,2).join('  ·  '):''}</span>
                <h2 class:long-title={displayedName.length>16} title={displayedName}>{displayedName}</h2>
                <p>{displayedDetail.split('Recipe variation')[0]||'Switch on the instrument to play this sound.'}</p>
              </div>
            </div>
            <div class="performance-controls">
              <h3>Performance macros</h3>
              {@render bank(stageMacros,'performance-bank','l')}
              <h3>Tone &amp; character</h3>
              {@render bank(stageTone,'performance-bank','l')}
            </div>
          </section>
        {:else}
        <section class="hardware-section controllers" aria-label="Controllers"><div class="section-body">{@render bank(['master.tune','voice.glide','controllers.mix','controllers.osc','controllers.filter','midi.bendup','midi.benddown'],'controllers-bank','m',[],['midi.bendup','midi.benddown'])}</div><h2>CONTROLLERS</h2></section>
        <OscillatorBank {values} {change} {begin} {end} {configure} {assign} {registerMod} organic={organicStudy} variant={oscillatorStyle} appearance={oscillatorAppearance} {changeAppearance}/>
        <section class="hardware-section mixer" aria-label="Mixer"><div class="section-body">{#each ['osc1','osc2','osc3','noise','fifth'] as channel}<div class="mixer-row">{@render bank(['mixer.'+channel,'mixer.'+channel+'.enabled'],'mixer-controls')}{#if channel==='noise'}{@render bank(['noise.color'],'row-source','s')}{:else if channel==='fifth'}{@render bank(['input.source'],'row-source','s')}{/if}</div>{/each}</div><h2>MIXER</h2></section>
        <section class="hardware-section modifiers" aria-label="Modifiers"><div class="section-body"><div class="filter-row">{@render bank(['filter.cutoff','filter.emphasis','filter.contour','filter.drive','filter.basscomp','filter.mode','filter.keytrack'],'filter-controls','m',['filter.cutoff'],['filter.drive','filter.basscomp','filter.mode','filter.keytrack'])}</div><div class="contour-row"><h3>FILTER CONTOUR<Contour group="filterenv" {values}/></h3>{@render bank(['filterenv.attack','filterenv.decay','filterenv.sustain','filterenv.release','filterenv.releasetie'],'envelope-controls')}</div><div class="contour-row"><h3>LOUDNESS CONTOUR<Contour group="ampenv" {values}/></h3>{@render bank(['ampenv.attack','ampenv.decay','ampenv.sustain','ampenv.release','ampenv.releasetie'],'envelope-controls')}</div></div><h2>MODIFIERS</h2></section>
        {/if}
        <section class="hardware-section output" aria-label="Output"><div class="section-body">{@render bank(['master.volume'],'volume-control','l')}{@render bank(['master.drive'],'','s')}<Waveform bind:this={scope}/>
          <div class="output-hud"><span class="sr-only">Output</span><div class="output-meter"><i bind:this={outputMeter}></i></div><i class="clip-led" role="img" bind:this={clipLed} aria-label="No clip"></i></div><div class="panel-voice-leds" aria-label="8 voice activity indicators">{#each Array.from({length:8},(_,i)=>i) as at}<i use:registerLed={at} data-active="false"></i>{/each}</div><button class="power-rocker" role="switch" aria-checked={powered} aria-label="POWER" disabled={pending} onclick={togglePower}><PanelIcon name="power"/><span>POWER {pending?'…':powered?'ON':'OFF'}</span><i class="pilot-lamp" bind:this={pilot} data-active={powered}></i></button></div><h2>OUTPUT</h2></section>
      </div>
      <div class="deck"><div class="deck-strip"><div role="tablist" aria-label="Deck">{#each tabs as tab,at}<button role="tab" aria-label={tab} id={'tab-'+tab} aria-controls={'deck-'+tab} aria-selected={activeTab===tab} tabindex={activeTab===tab?0:-1} onclick={()=>activeTab=tab} onkeydown={(event)=>tabKey(event,at)}><PanelIcon name={tabIcons[at]}/>{tabNames[at]}</button>{/each}</div>{#if powered&&playing&&values[index('seq.enabled')]===parameters[index('seq.enabled')].min&&sequenceState?.filled[sequenceState.pattern]}
            <button class="hear-pattern" onclick={()=>change(index('seq.enabled'),parameters[index('seq.enabled')].max)}>SEQ off · Enable pattern</button>
          {/if}
          <div class="transport-readout"><output aria-live="off" aria-label="Transport position" bind:this={positionText}>Stopped</output></div></div>
        <div bind:this={deckArea} class="deck-content" role="tabpanel" id={'deck-'+activeTab} aria-labelledby={'tab-'+activeTab} tabindex="0">
          {#if activeTab==='FX'}<EffectsPanel {bridge} rackState={modState} {powered} {values} {change} {safe} {configure} {registerMod}/>
          {:else if activeTab==='MOD'}<ModulationPanel {bridge} state={modState} {powered} {values} {change} {safe} {configure} {registerSource}/>
          {:else if activeTab==='SEQ'}<CompactSequencer {values} {change} {bridge} patternState={sequenceState} {powered} {safe} {openEditor} bind:this={compact}/>
          {:else if activeTab==='LFO'}
            <div class="lfo-deck">
              {#each ['LFO 1','LFO 2','Mod Envelope'] as group}
                <section>
                  <h3>{group.toUpperCase()}{#if group==='Mod Envelope'}<Contour group="modenv" {values}/>{/if}</h3>
                  {@render bank(parameters.filter(p=>p.group===group).map(p=>p.id),'deck-knobs','s')}
                </section>
              {/each}
            </div>
          {:else if activeTab==='ARP'}
            <div class="arp-deck">
              <section>
                <h3>Arpeggiator</h3>
                {@render bank(parameters.filter(p=>p.group==='Arpeggiator'&&p.id!=='arp.chordmemory').map(p=>p.id),'deck-knobs')}
              </section>
              <section>
                <h3>Chord memory</h3>
                <div class="chord-strip">
                  {@render bank(['arp.chordmemory'],'deck-knobs')}
                  <div>
                    <button disabled={!powered} onclick={()=>safe(()=>bridge.captureChord())}>Capture chord</button>
                    <p>{sequenceState?.chord.length?'Captured intervals: '+sequenceState.chord.join(', '):'Hold a chord, then capture it. Turn memory on to transpose it with one key.'}</p>
                  </div>
                </div>
              </section>
            </div>
          {:else if activeTab==='VOICE'}
            <div class="voice-deck">
              {#each voicePanels as panel}
                <section><h3>{panel.group.toUpperCase()}</h3>{@render bank(panel.ids,'deck-knobs','s')}</section>
              {/each}
            </div>
          {:else if activeTab==='TUNE'}<TuningPanel {bridge} {powered} revision={modState?.revision??0} recording={sequenceState?.recording??false}>{@render bank(parameters.filter(p=>p.group==='MIDI'||p.id==='master.reference').map(p=>p.id),'deck-knobs','s')}
          </TuningPanel>
          {/if}
          {#if libraryVisited||activeTab==='BROWSER'}<div hidden={activeTab!=='BROWSER'} class="library-mount"><LibraryPanel abyss={direction==='abyss'} {ensurePower} {bridge} {powered} {values} current={currentSound} onCurrent={libraryCurrent} bind:this={libraryPanel} bind:slots={compareSounds}/></div>{/if}
        </div>
      </div>
      <KeyboardStrip wheel={values[index('controllers.wheel')]} {bridge} {powered} {keys} {registerKey} {safe} {octave} bind:this={keyboardStrip}/>
    </div>
  </div>
  {#if error}<p class="panel-message error" role="alert">{error}</p>{/if}
  <p class="sr-only" role="status">{status}</p>
  {#if !isolated}<p class="panel-message warning" role="alert">Cross-origin isolation is unavailable. MessagePort fallback is active; control timing may vary. Open the preview directly or use a host with COOP and COEP headers.</p>{/if}
</main>

<dialog onkeydown={trapFocus} id="settings-overlay" onclose={syncDialogs} aria-hidden={topModal&&topModal!=='settings-overlay'?true:undefined} bind:this={settingsDialog} class="panel-dialog settings-dialog" aria-labelledby="settings-title"><header><h2 id="settings-title">Settings</h2><nav class="settings-nav" aria-label="Settings sections">
    {#each [['Display','display'],['Audio & MIDI','devices'],['CPU','load'],['Offline','storage'],['System','system'],['MIDI learn','learn']] as item}
      <button onclick={()=>document.getElementById('prefs-'+item[1])?.scrollIntoView({block:'start'})}>{item[0]}</button>
    {/each}
  </nav><button onclick={()=>settingsDialog.close()}>Close settings</button></header>
  {#if error}<p class="error" role="alert">{error}</p>{/if}<button disabled={!powered} onclick={panic}>All notes off</button>
  {#if designReview}<div class="study-settings"><label class="inline-label"><input type="checkbox" checked={organicStudy} onchange={(event)=>{organicStudy=event.currentTarget.checked;updateStudyUrl();}}/>Organic oscillator study</label><label>Oscillator design<select aria-label="Oscillator design" value={oscillatorStyle} onchange={(event)=>{oscillatorStyle=oscillatorStudy(event.currentTarget.value);updateStudyUrl();}} disabled={!organicStudy}>{#each oscillatorStudies as study}<option value={study.id}>{study.name}</option>{/each}</select></label>{#if oscillatorStyle==='strata'}<label>Strata appearance<select aria-label="Strata appearance" value={oscillatorAppearance} onchange={(event)=>changeAppearance(parseOscillatorAppearance(event.currentTarget.value))} disabled={!organicStudy}>{#each oscillatorAppearances as appearance}<option value={appearance.id}>{appearance.name}</option>{/each}</select></label>{/if}</div>{/if}
  <div class="settings-grid" id="prefs-display"><section><h3>DISPLAY</h3>{#if fixedPalette}<label>Theme<select disabled aria-label="Theme"><option>{direction==='pollen'?'Pollen':'Abyss'}</option></select></label>{:else}<label>Theme<select aria-label="Theme" bind:value={theme} onchange={applyPreferences}>{#if !comparing}<option value="abyss">Abyss</option>{/if}<option value="strata">Strata</option><option value="light">Strata Light</option><option value="classic">Classic</option><option value="night">Night</option><option value="highContrast">High Contrast</option></select></label>{/if}<label>Panel zoom<select aria-label="Panel zoom" bind:value={zoom} onchange={applyPreferences}><option value="fit">Fit window</option>{#each [.75,1,1.25,1.5,1.75,2] as at}<option value={String(at)}>{at*100}%</option>{/each}</select></label><label class="inline-label"><input type="checkbox" aria-label="Reduce Motion" bind:checked={reduceMotion} onchange={applyPreferences}/>Reduce Motion</label><button onclick={fullscreen}>Fullscreen</button><button onclick={()=>show(welcomeDialog)}>Show first-run tips</button><button onclick={()=>show(helpDialog)}>Keyboard shortcuts</button><button onclick={()=>show(manualDialog)}>Open help</button></section>
    <section><h3>AUDIO &amp; MIDI</h3><button disabled={!powered||devicePending} onclick={connectMidi}>Connect MIDI</button>{#if midiInputs.length}<label>MIDI input<select aria-label="MIDI input" bind:value={midiId} onchange={()=>safe(()=>bridge.selectMidi(midiId))}>{#each midiInputs as input}<option value={input.id}>{input.name}</option>{/each}</select></label><button onclick={()=>{bridge.disconnectMidi();midiInputs=[];midiOutputs=[];midiStatus='MIDI disconnected';}}>Disconnect MIDI</button>{/if}{#if midiOutputs.length}<label>MIDI clock output<select aria-label="MIDI clock output" value={midiOutputId} onchange={selectMidiOutput}><option value="">None</option>{#each midiOutputs as output}<option value={output.id}>{output.name}</option>{/each}</select></label>{/if}<p data-testid="midi-status">{midiStatus}</p><button disabled={!powered||devicePending||inputConnected} onclick={connectInput}>Connect audio input</button>{#if inputConnected}<button onclick={()=>{bridge.disconnectInput();inputConnected=false;inputStatus='Audio input disconnected';}}>Disconnect audio input</button>{/if}<p data-testid="input-status">{inputStatus}</p><small>For external audio: select External, enable the fifth mixer channel, raise its level and hold a note. Use headphones.</small><a href="/benchmark.html" target="_blank" rel="noreferrer">Measure engine CPU silently ↗</a><div class="patch-row"><button disabled={!powered} aria-label="Play" onclick={()=>safe(()=>bridge.transport('play'))}>Play</button><button disabled={!powered} aria-label="Stop" onclick={()=>safe(()=>bridge.transport('stop'))}>Stop</button></div>{@render bank(['quality.mode','master.limiter',...parameters.filter(p=>p.group==='Clock Reference'||p.group==='Transport').map(p=>p.id)],'settings-controls','s')}</section></div>
  <details><summary>Diagnostics</summary>{@render bank(parameters.filter(p=>p.group==='Diagnostics').map(p=>p.id),'settings-controls','s')}</details>
  <SystemSettings {bridge} {powered} active={topModal==='settings-overlay'} onInput={(label)=>{inputConnected=label!==null;inputStatus=label??'Audio input disconnected';}}/>
  <div class="diagnostics"><dl><div><dt>Cross-origin isolation</dt><dd data-testid="isolation">{isolated?'Active':'Unavailable'}</dd></div><div><dt>Control transport</dt><dd>{isolated?'SharedArrayBuffer':'MessagePort fallback'}</dd></div><div><dt>Rendered frames</dt><dd bind:this={frameText} data-testid="frames">0</dd></div><div><dt>Output peak</dt><dd bind:this={peakText} data-testid="peak">0.0000</dd></div><div><dt>Current note</dt><dd bind:this={noteText} data-testid="note">69</dd></div><div><dt>Active voices</dt><dd bind:this={activeText} data-testid="active-voices">0</dd></div><div><dt>Voice steals</dt><dd bind:this={stealsText} data-testid="steals">0</dd></div><div><dt>Computer keyboard</dt><dd bind:this={keyboardText} data-testid="keyboard">C3 · velocity 100</dd></div><div><dt>Observed quantum gaps</dt><dd bind:this={gapsText} data-testid="quantum-gaps">0</dd></div><div><dt>Voice envelope</dt><dd bind:this={levelText} data-testid="voice-level">0.0000</dd></div></dl></div>
  <section id="prefs-learn"><h3>MIDI LEARN</h3>{#if modState?.armed}<p role="status">MIDI Learn: waiting for a control change…</p><button disabled={!powered} onclick={()=>safe(()=>bridge.cancelLearn())}>Cancel MIDI learn</button>{/if}<div class="patch-row"><button disabled={!powered} onclick={exportMidi}>Export MIDI mappings</button><label>Import MIDI mappings<input aria-label="Import MIDI mappings" type="file" accept=".naturamidi,.txt" disabled={!powered} onchange={importMidi}/></label></div>{#each modState?.mappings??[] as mapping}<form class="mapping-row" onsubmit={(event)=>{event.preventDefault();const form=new FormData(event.currentTarget);safe(()=>bridge.setMappingRange(mapping.slot,Number(form.get('low'))/100,Number(form.get('high'))/100));}}><span>{parameters[mapping.parameter].name} · CC {mapping.cc}</span><label>Low %<input disabled={!powered} name="low" aria-label={'Mapping '+mapping.slot+' low'} type="number" min="0" max="100" value={mapping.low*100}/></label><label>High %<input disabled={!powered} name="high" aria-label={'Mapping '+mapping.slot+' high'} type="number" min="0" max="100" value={mapping.high*100}/></label><button disabled={!powered}>Save range</button><button disabled={!powered} type="button" aria-label={'Remove mapping '+mapping.slot} onclick={()=>safe(()=>bridge.removeMapping(mapping.slot))}>Remove</button></form>{/each}</section><footer>{version} · Embryo · by DJ Natural Selection</footer>
</dialog>
<dialog onkeydown={trapFocus} id="welcome-overlay" onclose={()=>{welcomeDismissed=true;preferences();syncDialogs();}} aria-hidden={topModal&&topModal!=='welcome-overlay'?true:undefined} bind:this={welcomeDialog} class="panel-dialog welcome-dialog" aria-labelledby="welcome-title">
  <div class="welcome-cover">
    {#if direction==='abyss'}
      {#if topModal==='welcome-overlay'}<AbyssForm bind:this={cover} code={welcomeDismissed?soundCode:introCode} reduced={reduceMotion||systemMotion}/>{/if}
    {:else}<Habitat/>{/if}
    <button aria-label="Close first-run tips" onclick={dismissWelcome}><PanelIcon name="close"/></button>
    <div class="introduction">
      <img src="/brand/wordmark-bone.svg" alt="NATURA"/>
      <h2 id="welcome-title" class="sr-only">Welcome to Natura</h2>
      <p class="folio">Evolved analog · DJ Natural Selection</p>
      {#if !welcomeDismissed}
        <label>First sound · demo only
          <select bind:value={introSound} aria-label="First sound">
            <option value="factory-47">Night Pollinator · Sequence</option>
            <option value="factory-00">Tar Pit · Bass</option>
            <option value="factory-16">Primordial Soup · Pad</option>
            <option value="factory-30">Galapagos Pluck · Pluck</option>
          </select>
        </label>
      {:else}<p>Hear the current sound with a short phrase.</p>{/if}
      <button class="demo-action" onclick={()=>firstAction('demo')}><PanelIcon name="play"/>Play a Demo</button>
    </div>
  </div>
  <div class="welcome-footer">
    <div class="intro-tips">
      <p><b>Design</b>Follow the signal from left to right.</p>
      <p><b>Modulate</b>Drag a source jack onto a knob.</p>
      <p><b>Breed</b>Cross sounds. Keep your picks.</p>
    </div>
    <div class="start-row">
      <button onclick={()=>{if(!welcomeDismissed&&theme==='abyss')perform=true;dismissWelcome();}}>Open instrument <PanelIcon name="next"/></button>
      <button onclick={()=>firstAction('browse')}><PanelIcon name="bank"/>Browse Presets</button>
      <button onclick={()=>firstAction('midi')}>Connect MIDI</button>
    </div>
  </div>
</dialog>
<dialog onkeydown={trapFocus} id="about-overlay" onclose={syncDialogs} aria-hidden={topModal&&topModal!=='about-overlay'?true:undefined} bind:this={aboutDialog} class="panel-dialog" aria-labelledby="about-title"><header><h2 id="about-title">Natura Synth</h2><button onclick={()=>aboutDialog.close()}>Close About</button></header><img class="about-symbol" src="/brand/symbol-bone.svg" alt="Seed Knob"/><p>Survival of the Fattest.</p><p>by DJ Natural Selection · {version} Embryo</p><p>An original analog instrument. Signal flows from the controllers through three oscillators, the mixer and modifiers to the output. The Deck opens the sound’s wider habitat.</p><p><a href="/renders/m10/" target="_blank" rel="noreferrer">M10 listening and tester review ↗</a> · <a href="/renders/m10/INDEX.md" target="_blank" rel="noreferrer">M10 render index ↗</a></p><p><a href="/renders/m9/" target="_blank" rel="noreferrer">Sound design studies ↗</a> · <a href="/renders/m9/INDEX.md" target="_blank" rel="noreferrer">M9 render index ↗</a></p><p><a href="/renders/m8/" target="_blank" rel="noreferrer">Natural Selection listening room ↗</a> · <a href="/renders/m8/INDEX.md" target="_blank" rel="noreferrer">Render index ↗</a></p></dialog>
<dialog onkeydown={trapFocus} id="help-overlay" onclose={syncDialogs} aria-hidden={topModal&&topModal!=='help-overlay'?true:undefined} bind:this={helpDialog} class="panel-dialog" aria-labelledby="shortcuts-title"><header><h2 id="shortcuts-title">Keyboard shortcuts</h2><button onclick={()=>helpDialog.close()}>Close shortcuts</button></header><dl><div><dt>Cmd/Ctrl-S / Shift-Cmd/Ctrl-S</dt><dd>Save / Save As</dd></div><div><dt>Cmd/Ctrl-Z / Shift-Cmd/Ctrl-Z</dt><dd>Undo / Redo</dd></div><div><dt>Space / Shift Space</dt><dd>Play or stop / restart</dd></div><div><dt>A W S E D F T G Y H U J K</dt><dd>Play notes</dd></div><div><dt>Z / X · C / V</dt><dd>Octave · velocity</dd></div><div><dt>Shift-drag / right-drag</dt><dd>Fine adjustment</dd></div><div><dt>Cmd/Ctrl-click / double-click</dt><dd>Type a value / reset</dd></div><div><dt>Arrow keys / wheel</dt><dd>Adjust focused control</dd></div><div><dt>?</dt><dd>Open help</dd></div><div><dt>Escape</dt><dd>Close an overlay</dd></div></dl></dialog>
<dialog onkeydown={trapFocus} id="manual-overlay" onclose={syncDialogs} aria-hidden={topModal&&topModal!=='manual-overlay'?true:undefined} bind:this={manualDialog} class="panel-dialog manual-dialog" aria-label="Natura help"><header><h2>Natura help</h2><button onclick={()=>manualDialog.close()}>Close help</button></header>{#if topModal==='manual-overlay'}<iframe src={'/help/?theme='+theme} title="Natura user guides"></iframe>{/if}</dialog>
<dialog onkeydown={trapFocus} id="editor-overlay" onclose={()=>{sequencePanel?.releaseLocks();syncDialogs();}} aria-hidden={topModal&&topModal!=='editor-overlay'?true:undefined} bind:this={editorDialog} class="panel-dialog step-editor-dialog" aria-label="Step editor"><header><h2>Sequencer editor</h2><button disabled={!powered} onclick={panic}>All notes off</button><button onclick={()=>editorDialog.close()}>Close step editor</button></header>{#if error}<p class="error" role="alert">{error}</p>{/if}<SequencerPanel {bridge} patternState={sequenceState} {powered} {safe} bind:this={sequencePanel}/></dialog>
{#if contextIndex!==null}{@const parameter=parameters[contextIndex]}<dialog open class="control-menu" aria-labelledby="control-menu-title" aria-modal="false"><div class="patch-row"><h2 id="control-menu-title">{parameter.name}</h2><button aria-label="Close control menu" onclick={()=>contextIndex=null}>Close</button></div><button disabled={!powered} onclick={()=>{change(contextIndex!,parameter.default);contextIndex=null;}}>Reset</button><button onclick={()=>{copiedValue=values[contextIndex!];contextIndex=null;}}>Copy value</button><button disabled={copiedValue===null||copiedValue<parameter.min||copiedValue>parameter.max} onclick={()=>{change(contextIndex!,copiedValue!);contextIndex=null;}}>Paste value</button>
  {#if parameter.modulatable}<label>Modulate with…<select aria-label="Modulate with" bind:value={contextSource}>{#each modulation.sources.filter(source=>source.id!==0) as source}<option value={source.id}>{source.name}</option>{/each}</select></label><button disabled={!powered} onclick={()=>safe(()=>{bridge.assignModulation(contextSource,contextIndex!);contextIndex=null;})}>Add modulation</button><div class="patch-row">{#each [0,1,2,3] as macro}<button disabled={!powered} onclick={()=>safe(()=>{bridge.assignMacro(macro,contextIndex!);contextIndex=null;})}>Assign to Macro {macro+1}</button>{/each}</div>{/if}
  <div class="controls"><label>Low range %<input aria-label="MIDI learn low range" type="number" min="0" max="100" bind:value={learnLow}/></label><label>High range %<input aria-label="MIDI learn high range" type="number" min="0" max="100" bind:value={learnHigh}/></label></div><label class="inline-label"><input aria-label="Save mapping per preset" type="checkbox" bind:checked={learnPerPatch}/>Save mapping per preset</label><label class="inline-label"><input aria-label="Learn on all MIDI channels" type="checkbox" bind:checked={learnOmni}/>All MIDI channels</label><button disabled={!powered} onclick={()=>safe(()=>{bridge.learnMidi(contextIndex!,learnPerPatch,learnOmni,learnLow/100,learnHigh/100);contextIndex=null;show(settingsDialog);})}>MIDI Learn</button></dialog>{/if}
