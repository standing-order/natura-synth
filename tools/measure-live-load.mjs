// Diagnostic only. Compares the shipped passive sampler with Chromium's native
// audio-render capacity. Worklet Date.now() busy work is a test stimulus only.
import http from 'node:http';
import {readFile,writeFile} from 'node:fs/promises';
import {transform} from 'esbuild';
import {chromium} from '@playwright/test';
const worker=(await transform(await readFile('web/src/audio/live-load.worker.ts','utf8'),{loader:'ts',target:'es2022'})).code;
const server=http.createServer((req,res)=>{res.setHeader('Cross-Origin-Opener-Policy','same-origin');res.setHeader('Cross-Origin-Embedder-Policy','require-corp');res.setHeader('Content-Type',req.url==='/sampler.js'?'text/javascript':'text/html');res.end(req.url==='/sampler.js'?worker:'<title>CPU sampler validation</title>');});
await new Promise(resolve=>server.listen(5177,'127.0.0.1',resolve));
const browser=await chromium.launch({channel:process.env.LIVE_CPU_CHROME?'chrome':undefined,headless:true,args:['--autoplay-policy=no-user-gesture-required']});
const observations=[];
try {
 const page=await browser.newPage();const cdp=await page.context().newCDPSession(page);await cdp.send('WebAudio.enable');let contextId;cdp.on('WebAudio.contextCreated',({context})=>{if(context.contextType==='realtime')contextId=context.contextId;});await page.goto('http://127.0.0.1:5177');
 for(const milliseconds of [0,1,2]){
  await page.evaluate(async(ms)=>{
   const buffer=new SharedArrayBuffer(8),state=new Int32Array(buffer);state[0]=1;
   const code=`class Probe extends AudioWorkletProcessor {constructor(o){super();this.s=new Int32Array(o.processorOptions.buffer);this.ms=o.processorOptions.ms;}process(i,o){Atomics.store(this.s,1,1);if(this.ms){const start=Date.now();while(Date.now()-start<this.ms){}}Atomics.store(this.s,1,0);return true;}}registerProcessor('probe',Probe);`;
   const c=new AudioContext({sampleRate:48000});await c.resume();const url=URL.createObjectURL(new Blob([code],{type:'text/javascript'}));await c.audioWorklet.addModule(url);URL.revokeObjectURL(url);const n=new AudioWorkletNode(c,'probe',{processorOptions:{buffer,ms}});n.connect(c.destination);
   const worker=new Worker('/sampler.js');window.cpuTrial={c,n,worker,state,samples:[]};worker.onmessage=e=>window.cpuTrial.samples.push(e.data);worker.postMessage({buffer});
  },milliseconds);
  await new Promise(resolve=>setTimeout(resolve,6000));
  const events=[];const collect=({value})=>events.push(...value);cdp.on('Tracing.dataCollected',collect);
  await cdp.send('Tracing.start',{categories:'disabled-by-default-audio-worklet',transferMode:'ReportEvents'});
  const native=[];const until=Date.now()+12000;
  while(Date.now()<until){await new Promise(resolve=>setTimeout(resolve,1000));if(contextId)native.push((await cdp.send('WebAudio.getRealtimeData',{contextId})).realtimeData.renderCapacity*100);}
  const complete=new Promise(resolve=>cdp.once('Tracing.tracingComplete',resolve));await cdp.send('Tracing.end');await complete;cdp.off('Tracing.dataCollected',collect);
  const spans=events.filter(e=>e.name==='AudioWorkletProcessor::Process (author script execution)'&&e.ph==='X');
  const duration=spans.length?(spans.at(-1).ts+spans.at(-1).dur-spans[0].ts):0;
  const tracedPercent=duration?100*spans.reduce((sum,e)=>sum+e.dur,0)/duration:null;
  observations.push({milliseconds,nativePercent:native,tracedPercent,tracedSpans:spans.length,sampled:await page.evaluate(()=>window.cpuTrial.samples)});
  await page.evaluate(async()=>{const t=window.cpuTrial;Atomics.store(t.state,0,0);Atomics.notify(t.state,0);t.worker.terminate();t.n.disconnect();await t.c.close();});
 }
 const result={at:new Date().toISOString(),browser:browser.version(),method:'Synthetic worklet; 12 seconds each; Date busy stimulus only; native renderCapacity includes graph overhead',observations};
 await writeFile(process.env.LIVE_CPU_OUTPUT||'.tools/live-load-validation.json',JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result));
}finally{await browser.close();server.close();}
