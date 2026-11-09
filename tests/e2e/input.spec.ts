import {preparePanel,flipPower,settings,deck,editor,closeOverlays,focusPanel} from './panel-helpers';
import { test, expect } from '@playwright/test';
import { parameters } from '../../web/src/generated/parameters';
test.beforeEach(async({page})=>preparePanel(page));
const number = async (page: import('@playwright/test').Page, id: string) => Number((await page.getByTestId(id).innerText()).replaceAll(',', ''));
test('Computer chords, octave changes, quality changes and blur release all voices', async ({ page }) => {
  await page.goto('/');await flipPower(page);
  await page.getByRole('combobox',{name:'Basic patch'}).selectOption('8');
  await focusPanel(page);
  await page.keyboard.down('a');await page.keyboard.down('d');await page.keyboard.down('g');
  await expect.poll(()=>number(page,'active-voices')).toBe(3);
  await page.keyboard.press('x');await expect(page.getByTestId('keyboard')).toContainText('C4');
  await settings(page);await page.getByRole('combobox',{name:'Quality',exact:true}).selectOption('0');
  await expect.poll(()=>number(page,'active-voices')).toBe(3);
  await page.keyboard.up('a');await page.keyboard.up('d');await page.keyboard.up('g');
  await expect.poll(()=>number(page,'active-voices')).toBe(0);
  await focusPanel(page);await page.keyboard.down('k');
  await expect(page.getByTestId('note')).toHaveText('72');
  await page.evaluate(()=>window.dispatchEvent(new Event('blur')));
  await expect.poll(()=>number(page,'active-voices')).toBe(0);await page.keyboard.up('k');
  await expect(page.getByTestId('quantum-gaps')).toHaveText('0');
  await flipPower(page);
});
test('Web MIDI requests permission only on Connect and transports MPE notes and sustain', async ({ page }) => {
  await page.addInitScript(()=>{
    const input={id:'fixture',name:'MIDI fixture',state:'connected',onmidimessage:null,open:async()=>{},close:async()=>{}};
    const fixture={requests:0,input};Object.assign(window,{__midiFixture:fixture});
    Object.defineProperty(navigator,'requestMIDIAccess',{value:async(options: MIDIOptions)=>{if(options.sysex)throw Error('SysEx must stay off');fixture.requests++;return {inputs:new Map([['fixture',input]]),onstatechange:null};}});
  });
  await page.goto('/');expect(await page.evaluate(()=>(window as any).__midiFixture.requests)).toBe(0);
  await flipPower(page);await page.getByRole('combobox',{name:'Basic patch'}).selectOption('11');
  expect(await page.evaluate(()=>(window as any).__midiFixture.requests)).toBe(0);
  await settings(page);await page.getByRole('button',{name:'Connect MIDI',exact:true}).click();await expect(page.getByTestId('midi-status')).toHaveText('MIDI connected');
  expect(await page.evaluate(()=>(window as any).__midiFixture.requests)).toBe(1);
  await page.evaluate(()=>{const send=(...data:number[])=>(window as any).__midiFixture.input.onmidimessage({data:new Uint8Array(data),timeStamp:performance.now()});send(0x91,60,100);send(0x92,64,110);send(0xe1,0,72);send(0xd2,100);send(0xb2,74,100);});
  await expect.poll(()=>number(page,'active-voices')).toBe(2);await expect.poll(()=>number(page,'peak')).toBeGreaterThan(.001);
  await page.evaluate(()=>{const send=(...data:number[])=>(window as any).__midiFixture.input.onmidimessage({data:new Uint8Array(data),timeStamp:performance.now()});send(0xb0,64,127);send(0x81,60,0);send(0x82,64,0);});
  await page.waitForTimeout(600);await expect.poll(()=>number(page,'active-voices')).toBe(2);
  await page.evaluate(()=>(window as any).__midiFixture.input.onmidimessage({data:new Uint8Array([0xb0,64,0]),timeStamp:performance.now()}));
  await expect.poll(()=>number(page,'active-voices')).toBe(0);
  await page.evaluate(()=>(window as any).__midiFixture.input.onmidimessage({data:new Uint8Array([0xc0,8]),timeStamp:performance.now()}));
  await closeOverlays(page);await expect(page.getByRole('combobox',{name:'Basic patch'})).toHaveValue('8');await settings(page);
  await page.getByRole('button',{name:'Disconnect MIDI',exact:true}).click();await flipPower(page);
});
test('External input uses an explicit connection and stops its stream on disconnect', async ({ page }) => {
  await page.addInitScript(()=>{
    const NativeContext=AudioContext;const fixture={requests:0,stream:null as MediaStream|null,context:null as AudioContext|null};Object.assign(window,{__inputFixture:fixture,AudioContext:class extends NativeContext {constructor(options?:AudioContextOptions){super(options);fixture.context=this;}}});
    Object.defineProperty(navigator,'mediaDevices',{value:{getUserMedia:async(options:MediaStreamConstraints)=>{
      fixture.requests++;if(options.video!==false)throw Error('Video must stay off');
      const context=fixture.context!;
      const oscillator=context.createOscillator(),destination=context.createMediaStreamDestination();oscillator.frequency.value=220;oscillator.connect(destination);oscillator.start();fixture.stream=destination.stream;return destination.stream;
    }}});
  });
  await page.goto('/');await flipPower(page);
  expect(await page.evaluate(()=>(window as any).__inputFixture.requests)).toBe(0);
  await settings(page);await page.getByRole('button',{name:'Connect audio input',exact:true}).click();
  await expect(page.getByRole('button',{name:'Disconnect audio input',exact:true})).toBeVisible();
  await closeOverlays(page);await page.getByRole('combobox',{name:'Fifth channel source',exact:true}).selectOption('1');
  await page.getByRole('checkbox',{name:'Feedback / input on',exact:true}).check();
  await page.getByRole('slider',{name:'Feedback / input level',exact:true}).fill('0.5');
  for(const name of ['OSC 1 on','OSC 2 on','OSC 3 on'])await page.getByRole('checkbox',{name,exact:true}).uncheck();
  await focusPanel(page);await page.keyboard.down('a');await expect.poll(()=>number(page,'peak')).toBeGreaterThan(.005);
  await settings(page);await page.getByRole('button',{name:'Disconnect audio input',exact:true}).click();
  await expect.poll(()=>number(page,'peak')).toBe(0);
  expect(await page.evaluate(()=>(window as any).__inputFixture.stream.getTracks().every((track:MediaStreamTrack)=>track.readyState==='ended'))).toBe(true);
  await page.evaluate(()=>{(window as any).__inputFixture.context.createMediaStreamSource=()=>{throw new Error('Input fixture connection rejected');};});
  await page.getByRole('button',{name:'Connect audio input',exact:true}).click();await expect(page.getByRole('alert')).toHaveText('Input fixture connection rejected');
  expect(await page.evaluate(()=>(window as any).__inputFixture.stream.getTracks().every((track:MediaStreamTrack)=>track.readyState==='ended'))).toBe(true);
  await page.keyboard.up('a');await flipPower(page);

});
test('Milestone two listening room delivers four current stereo renders', async ({ page }) => {
  await page.goto('/renders/m2/index.html');await expect(page.getByRole('heading',{name:'Polyphony listening room',exact:true})).toBeVisible();
  const players=page.locator('audio');await expect(players).toHaveCount(4);
  await expect.poll(()=>players.evaluateAll(nodes=>nodes.filter(n=>n.duration===6&&n.readyState>=1).length)).toBe(4);
  const metadata=await(await page.request.get('/renders/m2/metrics.json')).json();expect(metadata.results).toHaveLength(4);
  const wav=await page.request.get('/renders/m2/'+metadata.results[0].file),bytes=await wav.body();expect(bytes.length).toBe(2304044);
  let different=false;for(let at=44;at<bytes.length;at+=8)if(bytes.readFloatLE(at)!==bytes.readFloatLE(at+4)){different=true;break;}
  expect(different).toBe(true);
});

test('Pre-POWER edits survive telemetry arriving before the engine is ready', async ({ page }) => {
  await page.addInitScript(({defaults})=>{
    const NativeNode=AudioWorkletNode;
    Object.assign(window,{AudioWorkletNode:class extends NativeNode{
      constructor(context:BaseAudioContext,name:string,options:AudioWorkletNodeOptions){
        super(context,name,options);
        const telemetry=options.processorOptions.telemetry as SharedArrayBuffer;
        const data=new Float64Array(telemetry,16,80+defaults.length);
        for(let i=0;i<defaults.length;i++)data[80+i]=defaults[i];
        Atomics.store(new Int32Array(telemetry,0,4),0,1);
        const port=this.port;
        port.addEventListener('message',event=>{if(event.data.type==='ready'){event.stopImmediatePropagation();setTimeout(()=>port.onmessage?.call(port,event),250);}});
      }
    }});
  },{defaults:parameters.map(p=>Number(p.default))});
  await page.goto('/');await settings(page);await page.getByText('Diagnostics',{exact:true}).click();
  const diagnostic=page.getByRole('checkbox',{name:'Diagnostic tone',exact:true});await diagnostic.check();
  await flipPower(page);await expect(page.getByRole('switch',{name:'POWER'})).toHaveAttribute('aria-checked','true');
  await settings(page);await expect(diagnostic).toBeChecked();await expect.poll(()=>number(page,'peak')).toBeGreaterThan(.1);
  await flipPower(page);
});

test('reselecting the connected MIDI input preserves its receiver',async({page})=>{
  await page.addInitScript(()=>{const input={id:'same-input',name:'Same input',state:'connected',opens:0,closes:0,onmidimessage:null as any,open:async()=>{input.opens++;},close:async()=>{input.closes++;}};Object.assign(window,{__sameInput:input});Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>({inputs:new Map([['same-input',input]]),outputs:new Map(),onstatechange:null})});});
  await page.goto('/');await flipPower(page);await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','true');await settings(page);await page.getByRole('button',{name:'Connect MIDI',exact:true}).click();await page.getByRole('combobox',{name:'MIDI input',exact:true}).selectOption('same-input');
  expect(await page.evaluate(()=>(window as any).__sameInput.closes)).toBe(0);await page.evaluate(()=>(window as any).__sameInput.onmidimessage({data:new Uint8Array([0x90,60,100]),timeStamp:performance.now()}));await expect(page.getByTestId('note')).toHaveText('60');await expect.poll(async()=>Number(await page.getByTestId('active-voices').textContent())).toBeGreaterThan(0);
});
