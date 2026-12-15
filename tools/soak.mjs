import { chromium, firefox } from '@playwright/test';
import { mkdirSync,writeFileSync,readFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import os from 'node:os';
import path from 'node:path';
import { createHash } from 'node:crypto';
import { assessSoak,soakAcceptanceModes } from './soak-acceptance.mjs';
import {telemetryLayout} from './telemetry-layout.mjs';
const uiTokens=JSON.parse(readFileSync('brand/tokens.json','utf8'));
const definitions=JSON.parse(readFileSync('params/parameters.json','utf8'));
const layout=telemetryLayout(definitions);
const fxIndices=['fx.bypass',...definitions.effects.modules.flatMap(m=>[m.parameters[0],m.parameters.find(id=>id.endsWith('.mix'))])].map(id=>definitions.parameters.findIndex(p=>p.id===id));
const fullEffects=s=>s.fxTargets[0]<.5&&s.fxTargets.slice(1).every(value=>value>0);
const revision=execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim();
const trackedChanges=execFileSync('git',['diff','HEAD','--name-only'],{encoding:'utf8'}).trim().split('\n').filter(Boolean);
const hostScriptSha256=createHash('sha256').update(readFileSync(new URL(import.meta.url))).digest('hex');
const workingTreeDirty=execFileSync('git',['status','--porcelain'],{encoding:'utf8'}).trim().length>0;
const seconds=Number(process.env.SOAK_SECONDS||600);
const uiTab=process.env.SOAK_UI_TAB;
if(uiTab&&!['MOD','LFO','SEQ','ARP','VOICE','FX','TUNE','BROWSER'].includes(uiTab))throw Error('Invalid UI tab');
const requestedRate=Number(process.env.SOAK_SAMPLE_RATE||0),patch=Number(process.env.SOAK_PATCH||12),expectedVoices=Number(process.env.SOAK_VOICES||8);
const effect=Number(process.env.SOAK_EFFECT??-1);
if(!Number.isInteger(effect)||effect< -1||effect>9)throw Error('Invalid effects fixture');
const sequence=Number(process.env.SOAK_SEQUENCE??-1);
if(!Number.isInteger(sequence)||sequence< -1||sequence>4)throw Error('Invalid sequencer fixture');
const outputBufferFrames=Number(process.env.SOAK_OUTPUT_BUFFER_FRAMES||0);
const warmupSeconds=Number(process.env.SOAK_WARMUP_SECONDS||0);
const acceptanceMode=process.env.SOAK_ACCEPTANCE||'playback';
if(!Number.isFinite(seconds)||seconds<1||seconds>1800)throw Error('Invalid soak duration');
if((requestedRate!==0&&![44100,48000,96000,192000].includes(requestedRate))||!Number.isInteger(patch)||patch<0||!Number.isInteger(expectedVoices)||expectedVoices<1||expectedVoices>32)throw Error('Invalid soak fixture');
if(![0,512,1024].includes(outputBufferFrames))throw Error('Invalid output buffer size');
if(!Number.isFinite(warmupSeconds)||warmupSeconds<0||warmupSeconds>60)throw Error('Invalid warm-up duration');
if(!soakAcceptanceModes.includes(acceptanceMode))throw Error('Invalid soak acceptance mode');
const browserName = process.env.SOAK_BROWSER ?? (process.env.SOAK_CHROME ? 'chrome' : 'chromium');
const chromeChannels = {chromium: undefined, chrome: 'chrome', edge: 'msedge'};
if (browserName === 'firefox' && (process.env.SOAK_PROFILE || outputBufferFrames)) {
  throw Error('CPU profiling and host buffer overrides require a Chromium browser');
}
if (browserName !== 'firefox' && !Object.hasOwn(chromeChannels, browserName)) {
  throw Error('Choose chromium, chrome, edge or firefox for SOAK_BROWSER');
}
const browser = browserName === 'firefox' ? await firefox.launch({
  // Headless Firefox still sends audio to the host. Mute this test profile's output stream.
  firefoxUserPrefs: {'media.volume_scale': '0.0'},
}) : await chromium.launch({
  channel: chromeChannels[browserName],
  args: outputBufferFrames ? ['--audio-buffer-size=' + outputBufferFrames] : [],
});
try{
  const context=await browser.newContext({viewport:{width:parseFloat(uiTokens.layout['panel-width']),height:parseFloat(uiTokens.layout['panel-height'])},storageState:process.env.PREVIEW_STORAGE_STATE||undefined});
  await context.addInitScript(({requestedRate})=>{
    const NativeContext=AudioContext,NativeNode=AudioWorkletNode;
    Object.assign(window,{AudioContext:class extends NativeContext {constructor(options){super(requestedRate?{...options,sampleRate:requestedRate}:options);window.__soakContext=this;}},AudioWorkletNode:class extends NativeNode{constructor(context,name,options){super(context,name,options);window.__soakTelemetry=options.processorOptions.telemetry;window.__soakNode=this;}}});
  },{requestedRate});
  const page=await context.newPage(),errors=[];page.on('pageerror',e=>errors.push(e.message));
  let profile;
  if(process.env.SOAK_PROFILE){const host=await browser.newBrowserCDPSession(),main=await context.newCDPSession(page);await main.send('Performance.enable',{timeDomain:'timeTicks'});profile=async()=>({browser:(await host.send('SystemInfo.getProcessInfo')).processInfo,main:(await main.send('Performance.getMetrics')).metrics});}
  await context.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
  await page.goto(process.env.PREVIEW_URL||'http://127.0.0.1:5174');
  const engineSha256=createHash('sha256').update(await(await page.request.get(new URL('/engine/natura-wasm.wasm',page.url()).href)).body()).digest('hex');
  await page.getByRole('switch',{name:'POWER'}).click();await page.getByRole('combobox',{name:'Basic patch'}).selectOption(String(patch));
  if(effect>=0){await page.getByRole('tab',{name:'FX',exact:true}).click();await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption(String(effect));await page.getByRole('button',{name:'Load effects study',exact:true}).click();await page.getByRole('button',{name:'Play effects study',exact:true}).click();}
  else if(sequence>=0){await page.getByRole('button',{name:'Step editor',exact:true}).click();await page.getByRole('combobox',{name:'Test project',exact:true}).selectOption(String(sequence));await page.getByRole('button',{name:'Load test project',exact:true}).click();await page.getByRole('button',{name:'Play',exact:true}).click();}
  else {await page.getByRole('button',{name:'Settings',exact:true}).click();await page.getByText('Diagnostics',{exact:true}).click();await page.getByRole('checkbox',{name:'Loop demo phrase',exact:true}).check();await page.getByRole('button',{name:'Close settings',exact:true}).click();await page.getByRole('tab',{name:'BROWSER',exact:true}).click();await page.getByRole('button',{name:'Play phrase',exact:true}).click();}
  await page.waitForFunction(expected=>document.querySelector('[data-testid="active-voices"]')?.textContent===String(expected),expectedVoices);
  const read=()=>page.evaluate(({fxIndices,layout})=>{
    const context=window.__soakContext,buffer=window.__soakTelemetry,indices=new Int32Array(buffer,0,4),width=(buffer.byteLength-16)/(256*8),head=Atomics.load(indices,0),slot=(head+255)%256,data=new Float64Array(buffer,16+slot*width*8,width);
    const stats=context.playbackStats||context.playoutStats;
    return {fxTargets:fxIndices.map(i=>data[80+i]),contextSeconds:context.currentTime,sampleRate:context.sampleRate,baseLatency:context.baseLatency,outputLatency:context.outputLatency||0,frames:data[0],quanta:data[3],patch:data[39],activeVoices:data[40],missedQuanta:data[44],hostOffset:data[45],hostFrame:data[46],eventErrors:data[38],
      controlErrors:data[layout.state+3],sequencerRunning:data[layout.timing]===1,
      pattern:data[layout.timing+2],step:data[layout.timing+4],playbackStats:stats?.toJSON?.()||null};
  },{fxIndices,layout});
  if(uiTab)await page.getByRole('tab',{name:uiTab,exact:true}).click();
  const experimentStyle=process.env.SOAK_UI_CSS?await page.addStyleTag({path:process.env.SOAK_UI_CSS}):undefined;
  if(warmupSeconds)await page.waitForTimeout(warmupSeconds*1000);
  if(profile)await page.evaluate(()=>{const scope=document.querySelector('.scope-trace')??document.querySelector('.panel-scope polyline'),renderer=scope instanceof HTMLCanvasElement?'canvas':'svg',sample={renderer,frames:0,first:performance.now(),last:0,maxIntervalMs:0,over25ms:0,scopeUpdates:0};Object.assign(window,{__uiFrames:sample});if(scope)new MutationObserver(records=>sample.scopeUpdates+=records.length).observe(scope,{attributes:true,attributeFilter:[renderer==='canvas'?'data-frame':'points']});const tick=time=>{if(sample.last){const interval=time-sample.last;sample.maxIntervalMs=Math.max(sample.maxIntervalMs,interval);if(interval>25)sample.over25ms++;}sample.frames++;sample.last=time;requestAnimationFrame(tick);};requestAnimationFrame(tick);});
  const firstProfile=profile?await profile():undefined;
  const first=await read(),started=Date.now(),samples=[first];let last=first,failure=effect===9&&!fullEffects(first)?'Full FX fixture is not active':'';
  console.log(JSON.stringify({type:'started',seconds,sampleRate:first.sampleRate,activeVoices:first.activeVoices}));
  while((last.frames-first.frames)/first.sampleRate<seconds){
    await new Promise(resolve=>setTimeout(resolve,Math.min(10000,seconds*1000)));
    last=await read();samples.push(last);
    if(effect===9&&!fullEffects(last)){failure='Full FX fixture is not active';break;}
    if(last.missedQuanta||last.eventErrors||last.controlErrors||((sequence>=0||effect>=0)&&!last.sequencerRunning)||errors.length){failure='Engine watchdog or event/page error';break;}
    if(Date.now()-started>(seconds+60)*1000){failure='Audio clock stopped advancing';break;}
    if(samples.length%3===1)console.log(JSON.stringify({type:'progress',audioSeconds:last.contextSeconds-first.contextSeconds,missedQuanta:last.missedQuanta}));
  }
  const report={cssExperimentSha256:process.env.SOAK_UI_CSS?createHash('sha256').update(readFileSync(process.env.SOAK_UI_CSS)).digest('hex'):undefined,uiTab,viewport:page.viewportSize(),date:new Date().toISOString(),revision,trackedChanges,hostScriptSha256,workingTreeDirty,engineSha256,patch:first.patch,requestedPatch:patch,sequence,effect,requestedRate,outputBufferFrames,hardware:os.cpus()[0].model,platform:os.platform(),userAgent:await page.evaluate(()=>navigator.userAgent),seconds:(last.frames-first.frames)/first.sampleRate,contextSeconds:last.contextSeconds-first.contextSeconds,wallSeconds:(Date.now()-started)/1000,renderedFrames:last.frames-first.frames,renderedQuanta:last.quanta-first.quanta,missedQuanta:last.missedQuanta,clockDifferenceFrames:(last.hostFrame-first.hostFrame)-(last.frames-first.frames),eventErrors:last.eventErrors+last.controlErrors,errors,methodology:'Headless browser, muted output; '+(effect>=0?'C++ full effects fixture '+effect:sequence>=0?'C++ sequencer test project '+sequence:'C++ looping audition')+', High 4x; fixture, requested rate, optional host output buffer and observed latency are recorded. The worklet remains 128 frames. Watchdog compares consecutive AudioWorklet currentFrame values while POWER is on. Independent host-clock/frame accounting is checked. This is not physical-device or Apple M1 validation. All seven effects are active when effect fixture 9 is selected.',samples};
  report.watchdog=await page.evaluate(()=>new Promise(resolve=>{
    const node=window.__soakNode;
    const listener=event=>{if(event.data.type==='watchdog')finish(event.data.values);};
    const finish=value=>{clearTimeout(timeout);node.port.removeEventListener('message',listener);resolve(value);};
    const timeout=setTimeout(()=>finish({unavailable:true}),1000);
    node.port.addEventListener('message',listener);node.port.postMessage({type:'watchdog-read'});
  }));
  report.methodology+=' Host frames are sampled consistently at callback entry. A fixed eight-record history preserves between-callback discontinuities and separately records host-frame changes inside a callback; diagnostic objects are requested outside process().';
  const firstStats=first.playbackStats,lastStats=last.playbackStats;
  report.playbackStatsAvailable=Boolean(lastStats&&(lastStats.totalDuration||lastStats.totalFramesDuration)>0);
  if(report.playbackStatsAvailable){
    report.underrunEvents=(lastStats.underrunEvents??lastStats.fallbackFramesEvents)-(firstStats?.underrunEvents??firstStats?.fallbackFramesEvents??0);
    report.underrunDuration=(lastStats.underrunDuration??lastStats.fallbackFramesDuration)-(firstStats?.underrunDuration??firstStats?.fallbackFramesDuration??0);
  }
  report.warmupSeconds=warmupSeconds;
  report.browser = {name: browserName, version: browser.version()};
  report.fullEffectsObserved=effect===9?samples.every(fullEffects):null;
  if(failure)report.failure=failure;
  report.acceptance=assessSoak(report,acceptanceMode,seconds);
  if(profile){report.animationFrames=await page.evaluate(()=>window.__uiFrames);report.framesPerWallSecond=report.animationFrames.frames/report.wallSeconds;report.paintUpdatesPerWallSecond=report.animationFrames.scopeUpdates/report.wallSeconds;report.cpuProfile={timeDomain:'timeTicks',first:firstProfile,last:await profile()};const metric=(p,name)=>p.main.find(m=>m.name===name).value;report.uiTaskWallPercent=100*(metric(report.cpuProfile.last,'TaskDuration')-metric(firstProfile,'TaskDuration'))/report.wallSeconds;report.uiThreadOneCorePercent=100*(metric(report.cpuProfile.last,'ThreadTime')-metric(firstProfile,'ThreadTime'))/report.wallSeconds;}
  const output=process.env.SOAK_OUTPUT||'renders/m6/soak.json';mkdirSync(path.dirname(output),{recursive:true});writeFileSync(output,JSON.stringify(report,null,2)+'\n');
  // Preserve the complete observations even when the acceptance check fails.
  if(!report.acceptance.passed)throw Error('Soak acceptance failed: '+JSON.stringify(report.acceptance));
  console.log(JSON.stringify({type:'playback-observation',available:report.playbackStatsAvailable,underrunEvents:report.underrunEvents,underrunDuration:report.underrunDuration,passed:report.acceptance.playbackPassed}));
  if(experimentStyle)await experimentStyle.evaluate(node=>node.remove());
  const closeEditor=page.getByRole('button',{name:'Close step editor',exact:true});if(await closeEditor.isVisible())await closeEditor.click();await page.getByRole('button',{name:'Settings',exact:true}).click();await page.getByRole('button',{name:'All notes off',exact:true}).click();await page.getByRole('button',{name:'Close settings',exact:true}).click();await page.getByRole('switch',{name:'POWER'}).click();
  console.log(JSON.stringify({type:'complete',seconds:report.seconds,renderedQuanta:report.renderedQuanta,missedQuanta:report.missedQuanta,clockDifferenceFrames:report.clockDifferenceFrames}));
}finally{await browser.close();}
