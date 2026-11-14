import {test,expect} from '@playwright/test';
import {readFile} from 'node:fs/promises';
import {randomBytes} from 'node:crypto';
import {createRelay} from '../../tools/mts-esp/relay.mjs';
import {preparePanel,flipPower,deck,settings} from './panel-helpers';
test.beforeEach(async({page})=>{await preparePanel(page);await page.addInitScript(()=>{
 const counts={started:0,stopped:0};(window as unknown as {cpuWorkers:typeof counts}).cpuWorkers=counts;const Base=window.Worker;
 window.Worker=class extends Base {private measured=false;constructor(...args:ConstructorParameters<typeof Worker>){super(...args);this.measured=String(args[0]).includes('live-load.worker');if(this.measured)counts.started++;}override terminate(){if(this.measured){counts.stopped++;this.measured=false;}super.terminate();}};
});await page.goto('/');await flipPower(page);});
test('header and Settings share one engine load sampler during playback',async({page})=>{
 const errors:string[]=[];
 page.on('pageerror',e=>errors.push(e.message));
 const counts=()=>page.evaluate(()=>(window as unknown as {cpuWorkers:{started:number;stopped:number}}).cpuWorkers);
 const header=page.getByTestId('top-cpu-meter');
 await expect(header).toHaveAttribute('data-status','sampling',{timeout:15000});
 await expect(header).toHaveAccessibleName(/Engine render load, about \d+ percent/);
 await expect(header).toHaveAttribute('aria-live','off');
 expect(await counts()).toEqual({started:1,stopped:0});
 await settings(page);
 const meter=page.getByTestId('live-engine-cpu');
 await expect(meter).toContainText('about',{timeout:15000});
 await expect(page.getByText(/observations over/)).toBeVisible();
 await page.getByRole('button',{name:'Copy system info',exact:true}).click();
 const info=JSON.parse(await page.getByLabel('System info',{exact:true}).inputValue());
 expect(info.audio.liveCpu.percent).toBeGreaterThanOrEqual(0);
 expect(info.audio.liveCpu.percent).toBeLessThanOrEqual(100);
 expect(info.audio.liveCpu.samples).toBeGreaterThan(100);
 await page.getByRole('button',{name:'Close settings',exact:true}).click();
 await expect(header).toHaveAttribute('data-status','sampling');
 expect(await counts()).toEqual({started:1,stopped:0});

 await page.evaluate(()=>{
  Object.defineProperty(document,'hidden',{configurable:true,value:true});
  document.dispatchEvent(new Event('visibilitychange'));
 });
 await expect.poll(counts).toEqual({started:1,stopped:1});
 await expect(header).toHaveAttribute('data-status','off');
 await page.evaluate(()=>{
  Object.defineProperty(document,'hidden',{configurable:true,value:false});
  document.dispatchEvent(new Event('visibilitychange'));
 });
 await expect(header).toHaveAttribute('data-status','sampling',{timeout:15000});
 expect(await counts()).toEqual({started:2,stopped:1});

 await flipPower(page);
 await expect(header).toHaveAttribute('data-status','off');
 expect(await counts()).toEqual({started:2,stopped:2});
 await settings(page);
 await expect(meter).toContainText('Turn POWER on');
 expect(errors).toEqual([]);
});
test('MessagePort audio remains playable and live CPU is honestly unavailable',async({page})=>{
 await page.addInitScript(()=>Object.defineProperty(globalThis,'crossOriginIsolated',{value:false}));await page.reload();await flipPower(page);
 await expect(page.getByTestId('top-cpu-meter')).toHaveAccessibleName('Engine render load unavailable');
 await settings(page);await expect(page.getByTestId('live-engine-cpu')).toContainText('Unavailable');await expect(page.getByTestId('audio-state')).toHaveText('running');
});
test('MTS relay follows changes, freezes on loss, saves snapshots and resets',async({page,baseURL})=>{
 const token=randomBytes(32).toString('base64url');
 let packet={schema:1,master:true,name:'Browser integration master',libraryUpdate:false,values:Array.from({length:4352},(_,i)=>i%2?1:432*2**((Math.floor(i/2)%128-69)/12))};
 const server=createRelay({origin:new URL(baseURL!).origin,token,snapshot:()=>packet});await new Promise<void>((resolve,reject)=>{server.once('error',reject);server.listen(32179,'127.0.0.1',resolve);});
 try {
  await deck(page,'TUNE');await page.getByLabel('Temporary relay key').fill(token);await page.getByRole('button',{name:'Connect MTS-ESP',exact:true}).click();await expect(page.getByTestId('mts-status')).toContainText('Following master',{timeout:15000});await expect(page.getByLabel('Temporary relay key')).toHaveValue('');await expect(page.getByText('MTS-ESP tuning snapshot',{exact:true})).toBeVisible();
  const exportProject=async()=>{await deck(page,'BROWSER');const download=page.waitForEvent('download');await page.getByRole('button',{name:'Export project',exact:true}).click();const bytes=await readFile((await (await download).path())!);return {bytes,doc:JSON.parse(bytes.toString())};};
  const first=await exportProject();expect(first.doc.schemaVersion).toBe(3);expect(first.doc.tuning.mtsEsp.pitch).toHaveLength(17);expect(first.doc.tuning.mtsEsp.pitch[0][69]).toBeCloseTo(69+12*Math.log2(432/440),8);expect(first.bytes.toString()).not.toContain(token);
  packet={...packet,name:'Changed master',values:packet.values.map((v,i)=>i%2?v:v*1.01)};await deck(page,'TUNE');await expect(page.getByTestId('mts-status')).toContainText('Changed master');
  const second=await exportProject();expect(second.doc.tuning.mtsEsp.pitch[0][69]).toBeCloseTo(first.doc.tuning.mtsEsp.pitch[0][69]+12*Math.log2(1.01),8);
  packet={...packet,master:false,values:[]};await deck(page,'TUNE');await expect(page.getByTestId('mts-status')).toContainText('Waiting for an MTS-ESP master');await page.getByRole('button',{name:'Disconnect MTS-ESP',exact:true}).click();await expect(page.getByText('MTS-ESP tuning snapshot',{exact:true})).toBeVisible();
  const frozen=await exportProject();expect(frozen.doc.tuning).toEqual(second.doc.tuning);await deck(page,'TUNE');await page.getByRole('button',{name:'Reset to 12-TET',exact:true}).click();await expect(page.getByText('12-tone equal temperament',{exact:true})).toBeVisible();
  await deck(page,'BROWSER');await page.getByLabel('Import Natura file',{exact:true}).setInputFiles({name:'mts.naturaproj',mimeType:'application/json',buffer:second.bytes});await deck(page,'TUNE');await expect(page.getByText('MTS-ESP tuning snapshot',{exact:true})).toBeVisible();await expect(page.getByTestId('mts-status')).not.toContainText('Following master');
 }finally{await new Promise<void>(resolve=>server.close(()=>resolve()));}
});
