import {chromium} from '@playwright/test';
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import path from 'node:path';
import os from 'node:os';

const tabs=(process.env.UI_PROFILE_TABS??'MOD,LFO,SEQ,ARP,VOICE,FX,TUNE,BROWSER').split(',');
const theme=process.env.UI_PROFILE_THEME??'strata',perform=process.env.UI_PROFILE_PERFORM==='1';
if(!['abyss','strata','light','classic','night','highContrast'].includes(theme)) throw Error('Unknown profile theme.');
const seconds=Number(process.env.UI_PROFILE_SECONDS??30),warmup=Number(process.env.UI_PROFILE_WARMUP??10);
if(tabs.some(t=>!['MOD','LFO','SEQ','ARP','VOICE','FX','TUNE','BROWSER'].includes(t))||!Number.isFinite(seconds)||seconds<3||seconds>300||!Number.isFinite(warmup)||warmup<0||warmup>60)throw Error('Invalid profile settings.');
const build=process.env.UI_PROFILE_BUILD_DIR??'web/dist';
const sha=file=>createHash('sha256').update(readFileSync(file)).digest('hex');
const report={date:new Date().toISOString(),revision:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),trackedChanges:execFileSync('git',['diff','HEAD','--name-only'],{encoding:'utf8'}).trim().split('\n').filter(Boolean),hardware:os.cpus()[0].model,platform:os.platform(),buildDirectory:build,buildRevision:process.env.UI_PROFILE_BUILD_REVISION??execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),previewUrl:process.env.PREVIEW_URL??'http://127.0.0.1:5174',engineSha256:sha(path.join(build,'engine/natura-wasm.wasm')),offlineVersion:JSON.parse(readFileSync(path.join(build,'offline-manifest.json'),'utf8')).version,theme,perform,method:'Sequential fresh muted installed-Chrome contexts, 1280 x 800, selected view and theme, full-FX C++ fixture 9, 48 kHz High 4x, ten-second warm-up and thirty-second observation by default. CPU is CDP main-thread ThreadTime / wall time; TaskDuration and raw metrics are separate. RAF cadence is not physical display delivery. Musical fixture varies 4–8 voices; not constant-held-eight, M1, UI design or physical-output acceptance.',seconds,warmup,results:[]};
const definitions=JSON.parse(readFileSync('params/parameters.json','utf8'));
const layout={state:80+2*definitions.parameters.length+definitions.modulation.sources.length};
layout.timing=layout.state+4;
const fxIndices=['fx.bypass',...definitions.effects.modules.flatMap(m=>[m.parameters[0],m.parameters.find(id=>id.endsWith('.mix'))])].map(id=>definitions.parameters.findIndex(p=>p.id===id));
const qualityIndex=definitions.parameters.findIndex(p=>p.id==='quality.mode');
report.layout=layout;
const output=process.env.UI_PROFILE_OUTPUT??'renders/m10/ui-profile.json';
mkdirSync(path.dirname(output),{recursive:true});
const save=()=>writeFileSync(output,JSON.stringify(report,null,2)+'\n');
const browser=await chromium.launch({channel:process.env.UI_PROFILE_CHANNEL??'chrome',args:['--mute-audio']});
report.browser=browser.version();
try{
  for(const tab of tabs){
    const context=await browser.newContext({viewport:{width:1280,height:800}}),page=await context.newPage(),errors=[];
    page.on('pageerror',e=>errors.push(e.message));
    await page.addInitScript(({theme,perform})=>{
      localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true,zoom:'1',theme,perform,reduceMotion:false}));
      const NativeContext=AudioContext,NativeNode=AudioWorkletNode;
      Object.assign(window,{AudioContext:class extends NativeContext{constructor(options){super({...options,sampleRate:48000});window.__profileContext=this;}},AudioWorkletNode:class extends NativeNode{constructor(context,name,options){super(context,name,options);window.__profileTelemetry=options.processorOptions.telemetry;}}});
    },{theme,perform});
    await page.goto(process.env.PREVIEW_URL??'http://127.0.0.1:5174');
    await page.waitForFunction(({theme,perform})=>document.documentElement.dataset.theme===theme&&document.querySelector('.instrument')?.classList.contains('perform')===perform,{theme,perform});
    await page.getByRole('switch',{name:'POWER',exact:true}).click();
    await page.getByRole('switch',{name:'POWER',exact:true}).waitFor({state:'visible'});
    await page.waitForFunction(()=>document.querySelector('[aria-label="POWER"]')?.getAttribute('aria-checked')==='true');
    await page.getByRole('tab',{name:'FX',exact:true}).click();
    await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');
    await page.getByRole('button',{name:'Load effects study',exact:true}).click();
    await page.getByRole('button',{name:'Play effects study',exact:true}).click();
    await page.getByRole('tab',{name:tab,exact:true}).click();await page.mouse.move(0,0);
    await page.waitForTimeout(warmup*1000);
    await page.evaluate(()=>{
      const sample={frames:0,scopeUpdates:0,intervals:[],last:0};window.__profileSample=sample;
      const tick=now=>{sample.frames++;if(sample.last)sample.intervals.push(now-sample.last);sample.last=now;sample.raf=requestAnimationFrame(tick);};sample.raf=requestAnimationFrame(tick);
      const scope=document.querySelector('.scope-trace')??document.querySelector('.panel-scope polyline');
      sample.renderer=scope instanceof HTMLCanvasElement?'canvas':'svg';sample.observer=new MutationObserver(records=>sample.scopeUpdates+=records.length);sample.observer.observe(scope,{attributes:true,attributeFilter:[sample.renderer==='canvas'?'data-frame':'points']});
    });
    const cdp=await context.newCDPSession(page);await cdp.send('Performance.enable',{timeDomain:'timeTicks'});
    const snapshot=()=>page.evaluate(({layout,fxIndices,qualityIndex})=>{
      const b=window.__profileTelemetry,indices=new Int32Array(b,0,4),width=(b.byteLength-16)/(256*8),at=(Atomics.load(indices,0)+255)%256,d=new Float64Array(b,16+at*width*8,width),c=window.__profileContext;
      return{frames:d[0],quanta:d[3],eventErrors:d[38],missedQuanta:d[44],hostFrame:d[46],controlErrors:d[layout.state+3],sequenceRunning:d[layout.timing]===1,quality:d[80+qualityIndex],fxTargets:fxIndices.map(i=>d[80+i]),voices:d[40],sampleRate:c.sampleRate,baseLatency:c.baseLatency,outputLatency:c.outputLatency??null,playbackStats:(c.playbackStats??c.playoutStats)?.toJSON?.()??null};
    },{layout,fxIndices,qualityIndex});
    const first=await snapshot(),start=(await cdp.send('Performance.getMetrics')).metrics;
    await page.waitForTimeout(seconds*1000);
    const end=(await cdp.send('Performance.getMetrics')).metrics,last=await snapshot();
    const sample=await page.evaluate(()=>{const s=window.__profileSample;cancelAnimationFrame(s.raf);s.observer.disconnect();return{renderer:s.renderer,frames:s.frames,scopeUpdates:s.scopeUpdates,intervals:s.intervals};});
    const metric=(values,name)=>values.find(v=>v.name===name)?.value??0,wall=metric(end,'Timestamp')-metric(start,'Timestamp');
    const intervals=sample.intervals.sort((a,b)=>a-b),thread=100*(metric(end,'ThreadTime')-metric(start,'ThreadTime'))/wall;
    const row={tab,scopeRenderer:sample.renderer,wallSeconds:wall,audioSeconds:(last.frames-first.frames)/last.sampleRate,uiThreadPercent:thread,uiTaskPercent:100*(metric(end,'TaskDuration')-metric(start,'TaskDuration'))/wall,rafPerSecond:sample.frames/wall,scopeUpdatesPerSecond:sample.scopeUpdates/wall,p95RafIntervalMs:intervals[Math.floor(intervals.length*.95)],maxRafIntervalMs:intervals.at(-1),withinFivePercentObservation:thread<=5,first,last,errors,rawMetrics:{first:start,last:end}};
    report.results.push(row);save();console.log(JSON.stringify({tab,uiThreadPercent:thread,rafPerSecond:row.rafPerSecond,scopeUpdatesPerSecond:row.scopeUpdatesPerSecond,missedQuanta:last.missedQuanta,errors}));
    await context.close();
  }
}finally{save();await browser.close();}
if(report.results.some(r=>r.errors.length||r.last.missedQuanta||r.last.eventErrors||r.last.controlErrors||!r.last.sequenceRunning||r.last.quality!==1||r.last.fxTargets[0]>=.5||r.last.fxTargets.slice(1).some(v=>v<=0)))throw Error('Profile captured engine or page errors; retain observations.');
