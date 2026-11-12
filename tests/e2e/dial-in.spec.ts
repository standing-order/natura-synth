import {test,expect} from '@playwright/test';
import {preparePanel,flipPower,settings} from './panel-helpers';

for(const fallback of [false,true])test(`reselecting or rejecting a MIDI output preserves the running clock (${fallback?'MessagePort':'shared ring'})`,async({page})=>{
  await preparePanel(page);
  await page.addInitScript(({fallback})=>{
    if(fallback)Object.defineProperty(window,'crossOriginIsolated',{value:false});
    const sent:{bytes:number[];time:number}[]=[],port={id:'steady-output',name:'Steady output',state:'connected',opens:0,closes:0,clears:0,open:async()=>{port.opens++;},close:async()=>{port.closes++;},clear:()=>{port.clears++;},send:(bytes:Iterable<number>,time:number)=>sent.push({bytes:Array.from(bytes),time})};
    const absent={...port,id:'removed-output',name:'Removed output'},access={inputs:new Map(),outputs:new Map([['steady-output',port],['removed-output',absent]]),onstatechange:null};
    Object.assign(window,{__outputReview:{port,access,sent}});Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>access});
  },{fallback});
  await page.goto('/');await flipPower(page);await settings(page);
  await page.getByRole('button',{name:'Connect MIDI',exact:true}).click();
  const output=page.getByRole('combobox',{name:'MIDI clock output',exact:true});
  await output.selectOption('steady-output');await page.getByRole('combobox',{name:'Send MIDI clock',exact:true}).selectOption('1');await page.getByRole('button',{name:'Play',exact:true}).click();
  const snapshot=()=>page.evaluate(()=>{const {port,sent}=(window as any).__outputReview;return{opens:port.opens,closes:port.closes,clears:port.clears,clocks:sent.filter((e:any)=>e.bytes[0]===0xf8).length,stops:sent.filter((e:any)=>e.bytes[0]===0xfc).length};});
  await expect.poll(async()=>(await snapshot()).clocks).toBeGreaterThan(24);
  const before=await snapshot();await output.selectOption('steady-output');
  await expect.poll(async()=>(await snapshot()).clocks).toBeGreaterThan(before.clocks+12);
  let after=await snapshot();expect(after.opens).toBe(before.opens);expect(after.closes).toBe(before.closes);expect(after.clears).toBe(before.clears);expect(after.stops).toBe(before.stops);
  await page.evaluate(()=>(window as any).__outputReview.access.outputs.delete('removed-output'));
  await output.selectOption('removed-output');await expect(page.getByRole('alert')).toContainText('no longer available');await expect(output).toHaveValue('steady-output');
  await expect.poll(async()=>(await snapshot()).clocks).toBeGreaterThan(after.clocks+12);
  after=await snapshot();expect(after.closes).toBe(before.closes);expect(after.clears).toBe(before.clears);expect(after.stops).toBe(before.stops);
  await output.selectOption('');await expect.poll(async()=>(await snapshot()).closes).toBe(before.closes+1);await expect.poll(async()=>(await snapshot()).stops).toBeGreaterThan(before.stops);
  await test.info().attach('midi-output-continuity.json',{body:JSON.stringify({fallback,before,after}),contentType:'application/json'});
});
