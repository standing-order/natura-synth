import {test,expect} from '@playwright/test';
import {readFile} from 'node:fs/promises';
import {preparePanel,flipPower,settings,closeOverlays,deck,editor} from './panel-helpers';
import {parameters} from '../../web/src/generated/parameters';
test.beforeEach(async({page})=>{await preparePanel(page);});

test('Help accepts a guide choice as soon as its data is ready', async ({page}) => {
  let releaseGuides!: () => void;
  const guideDelay = new Promise<void>(resolve => { releaseGuides = resolve; });
  await page.route('**/help/documents.json', async route => {
    await guideDelay;
    await route.continue();
  });
  await page.goto('/help/', {waitUntil: 'commit'});
  const chooser = page.getByRole('combobox', {name: 'Guide', exact: true});
  try {
    await expect(chooser).toBeDisabled();
    await expect(page.getByRole('searchbox')).toBeDisabled();
  } finally {
    releaseGuides();
  }
  await chooser.selectOption('user-manual');
  await expect(page.getByRole('heading', {name: 'User Manual', exact: true})).toBeVisible();
});

test('help searches every generated parameter and serves seven real PDFs without opening audio',async({page})=>{
 const errors:string[]=[];page.on('pageerror',error=>errors.push(error.message));await page.goto('/');await page.getByRole('button',{name:'Help',exact:true}).click();
 const help=page.frameLocator('iframe[title="Natura user guides"]');await expect(help.getByRole('heading',{name:'Quick Start',exact:true})).toBeVisible();
 for(const [id,title] of [['user-manual','User Manual'],['sound-design-guide','Sound Design Guide'],['groove-guide','Groove Guide'],['preset-guide','Preset Guide'],['midi-implementation','MIDI Implementation Chart'],['tester-guide','Tester Guide'],['quick-start','Quick Start']]){
  await help.getByLabel('Guide',{exact:true}).selectOption(id);await expect(help.getByRole('heading',{name:title,exact:true})).toBeVisible();
  const response=await page.request.get('/help/pdf/'+id+'.pdf');expect(response.ok()).toBe(true);expect((await response.body()).subarray(0,5).toString()).toBe('%PDF-');
 }
 await help.getByRole('searchbox',{name:'Search all guides'}).fill('filter.cutoff');await help.locator('#results a').first().click();await expect(help.getByRole('heading',{name:/Cutoff · filter.cutoff/})).toBeVisible();
 const content=await help.locator('#content').innerText();for(const parameter of parameters)expect(content).toContain(parameter.id);
 await help.getByRole('searchbox').press('Escape');await expect(page.getByRole('dialog',{name:'Natura help',exact:true})).not.toBeVisible();await expect(page.getByRole('switch',{name:'POWER'})).toHaveAttribute('aria-checked','false');expect(errors).toEqual([]);
});

test('Settings reports actual latency and private selectable system info when clipboard is denied',async({page})=>{
 await page.addInitScript(()=>{Object.defineProperty(navigator,'clipboard',{value:{writeText:async()=>{throw Error('denied');}},configurable:true});});
 await page.goto('/');await settings(page);await expect(page.getByTestId('base-latency')).toHaveText('Not reported');await page.getByRole('button',{name:'Copy system info',exact:true}).click();let info=JSON.parse(await page.getByRole('textbox',{name:'System info',exact:true}).inputValue());expect(info.audio.sampleRate).toBe(0);expect(info.parameterSchema).toBe(8);expect(info.audio.outputId).toBeUndefined();
 await flipPower(page);await settings(page);await expect(page.getByTestId('audio-state')).toHaveText('running');await expect(page.getByTestId('base-latency')).toHaveText(/^[0-9.]+ ms$/);await page.getByRole('button',{name:'Copy system info',exact:true}).click();info=JSON.parse(await page.getByRole('textbox',{name:'System info',exact:true}).inputValue());expect(info.audio.sampleRate).toBeGreaterThan(0);expect(info.audio.frames).toBeGreaterThan(0);expect(info.audio.baseLatencyMs).toBeGreaterThanOrEqual(0);expect(info.audio.quantumGaps).toBe(0);expect(JSON.stringify(info)).not.toMatch(/deviceId|access_token|cookie|project|outputId/);await expect(page.getByText('Clipboard unavailable. Select and copy the system info below.',{exact:true})).toBeVisible();
});

test('Settings keeps total latency in sync with the live browser readings', async ({page}) => {
  await page.addInitScript(() => {
    const reading: {base: number; output?: number} = {base: 0.003, output: 0.273};
    const NativeContext = AudioContext;
    Object.defineProperty(window, 'AudioContext', {value: class extends NativeContext {
      get baseLatency() { return reading.base; }
      get outputLatency() { return reading.output!; }
    }});
    Object.assign(window, {setTestOutputLatency: (value?: number) => { reading.output = value; }});
  });
  await page.goto('/');
  const total = page.getByTestId('total-latency');
  await flipPower(page);
  await settings(page);
  await expect(page.getByTestId('output-latency')).toHaveText('273.00 ms');

  const setOutput = (value?: number) => page.evaluate(value => {
    (window as Window & {setTestOutputLatency?: (value?: number) => void}).setTestOutputLatency!(value);
  }, value);
  await setOutput(0.028);
  await expect(page.getByTestId('output-latency')).toHaveText('28.00 ms');
  await expect(page.getByText('276.0 ms reported output latency', {exact: false})).toHaveCount(0);
  await expect(total).toHaveText('31.00 ms');

  await setOutput(0);
  await expect(total).toHaveText('3.00 ms');
  await setOutput();
  await expect(page.getByTestId('output-latency')).toHaveText('Not reported');
  await expect(total).toHaveText('Not reported');
  await flipPower(page);
  await settings(page);
  await expect(page.getByTestId('audio-state')).toHaveText('suspended');
  await expect(total).toHaveText('Not reported');
});

test('a verified release reloads offline with isolated playback, factory projects, audio capture and help',async({page,context})=>{
 test.setTimeout(120000);await page.goto('/');await settings(page);await expect(page.getByTestId('offline-status')).toContainText('Ready offline',{timeout:60000});await closeOverlays(page);
 await context.setOffline(true);await page.reload();await expect(page.getByTestId('isolation')).toHaveText('Active');await flipPower(page);await deck(page,'BROWSER');await expect(page.getByRole('listbox').getByRole('option')).toHaveCount(64);
 await page.getByRole('checkbox',{name:'Load with pattern',exact:true}).check();await page.getByRole('listbox').getByRole('option',{name:/Tar Pit/}).click();await expect(page.getByLabel('Preset name',{exact:true})).toHaveValue('Tar Pit');
 let download=page.waitForEvent('download');await page.getByRole('button',{name:'Export project',exact:true}).click();let file=await download,bytes=await readFile((await file.path())!);expect(JSON.parse(bytes.toString()).patterns).toHaveLength(16);
 await page.getByLabel('Import Natura file',{exact:true}).setInputFiles({name:'offline.naturaproj',mimeType:'application/json',buffer:bytes});await expect(page.getByRole('status').filter({hasText:'Imported into the instrument.'})).toBeVisible();
 await editor(page);const dialog=page.getByRole('dialog',{name:'Step editor',exact:true});await dialog.getByRole('button',{name:'Play',exact:true}).click();await dialog.getByRole('button',{name:'Recording & export',exact:true}).click();await dialog.getByRole('button',{name:'Record audio',exact:true}).click();await expect(dialog.getByRole('status',{name:'Audio recording length'})).toHaveText('0:01',{timeout:10000});download=page.waitForEvent('download');await dialog.getByRole('button',{name:'Stop and save WAV',exact:true}).click();file=await download;bytes=await readFile((await file.path())!);expect(bytes.subarray(0,4).toString()).toBe('RIFF');expect(bytes.readUInt16LE(34)).toBe(24);expect(bytes.subarray(44).some(n=>n!==0)).toBe(true);
 await dialog.getByRole('button',{name:'Stop',exact:true}).click();await closeOverlays(page);await page.getByRole('button',{name:'Help',exact:true}).click();const help=page.frameLocator('iframe');await help.getByLabel('Guide',{exact:true}).selectOption('user-manual');await expect(help.getByRole('heading',{name:'User Manual',exact:true})).toBeVisible();const pdf=await page.evaluate(async()=>{const response=await fetch('/help/pdf/quick-start.pdf');return [response.status,(await response.text()).slice(0,5)];});expect(pdf).toEqual([200,'%PDF-']);
 await closeOverlays(page);await flipPower(page);await settings(page);await page.getByRole('button',{name:'Measure offline CPU',exact:true}).click();await expect(page.getByText('Measurement complete',{exact:true})).toBeVisible({timeout:40000});await expect(page.getByText('48 kHz · High 4x · 2 seconds per fixture · one quick trial',{exact:true})).toBeVisible();await context.setOffline(false);
});

test('repair restores a missing cached engine or home page',async({page,context})=>{
 test.setTimeout(90000);
 await page.goto('/');await settings(page);
 await expect(page.getByTestId('offline-status')).toContainText('Ready offline',{timeout:60000});
 for(const path of ['/engine/natura-wasm.wasm','/']){
  await page.evaluate(async path=>{
   for(const name of await caches.keys())if(name.startsWith('natura-offline-'))await (await caches.open(name)).delete(path);
  },path);
  await closeOverlays(page);await settings(page);
  await expect(page.getByTestId('offline-status')).toContainText('Offline files are incomplete');
  await page.getByRole('button',{name:'Repair offline files',exact:true}).click();
  await expect(page.getByTestId('offline-status')).toContainText('Ready offline');
 }
 await context.setOffline(true);
 await page.goto('/');
 await expect(page.getByRole('switch',{name:'POWER',exact:true})).toBeVisible();
});

test('audio device listing asks no permission, output changes wait for POWER off, and chosen input is exact',async({page})=>{
 await page.addInitScript(()=>{
  const Native=AudioContext;Object.assign(window,{__selectedOutput:'',__inputRequests:[] as unknown[]});
  Object.assign(window,{AudioContext:class extends Native{private selected='';get sinkId(){return this.selected;}async setSinkId(id:string){this.selected=id;(window as any).__selectedOutput=id;}}});
  Object.defineProperty(navigator,'mediaDevices',{value:{enumerateDevices:async()=>[{kind:'audioinput',deviceId:'private-input-id',label:'Private microphone'},{kind:'audiooutput',deviceId:'private-output-id',label:'Private speakers'}],getUserMedia:async(options:unknown)=>{(window as any).__inputRequests.push(options);const context=new Native();const stream=context.createMediaStreamDestination().stream;Object.defineProperty(stream.getAudioTracks()[0],'label',{value:'Selected input stream'});return stream;}}});
 });
 await page.goto('/');await flipPower(page);await settings(page);await page.getByRole('button',{name:'Refresh audio devices',exact:true}).click();await expect(page.getByRole('combobox',{name:'Audio input device',exact:true})).toBeVisible();expect(await page.evaluate(()=>(window as any).__inputRequests.length)).toBe(0);await expect(page.getByRole('combobox',{name:'Audio output',exact:true})).toBeDisabled();
 await flipPower(page);await settings(page);await page.getByRole('combobox',{name:'Audio output',exact:true}).selectOption('private-output-id');await expect.poll(()=>page.evaluate(()=>(window as any).__selectedOutput)).toBe('private-output-id');
 await flipPower(page);await settings(page);await page.getByRole('combobox',{name:'Audio input device',exact:true}).selectOption('private-input-id');await page.getByRole('button',{name:'Connect selected input',exact:true}).click();await expect(page.getByTestId('input-status')).toHaveText('Selected input stream');expect(await page.evaluate(()=>(window as any).__inputRequests[0].audio.deviceId)).toEqual({exact:'private-input-id'});await page.getByRole('button',{name:'Copy system info',exact:true}).click();const info=await page.getByRole('textbox',{name:'System info',exact:true}).inputValue();expect(info).not.toContain('private-input-id');expect(info).not.toContain('Private microphone');expect(info).not.toContain('private-output-id');
});

test('a new offline release waits for every playing window to close',async({page,context})=>{
 test.setTimeout(90000);const {releaseServer}=await import('./offline-server');const server=await releaseServer();try{
  await page.goto(server.url);await settings(page);await expect(page.getByTestId('offline-status')).toContainText('Ready offline',{timeout:60000});await flipPower(page);const before=await page.evaluate(async()=>{const r=await navigator.serviceWorker.ready;return r.active?.scriptURL;});expect(before).toBe(server.url+'/sw.js');
  server.next();await page.evaluate(async()=>{await (await navigator.serviceWorker.getRegistration())!.update();});await expect.poll(()=>page.evaluate(async()=>!!(await navigator.serviceWorker.getRegistration())?.waiting)).toBe(true);await settings(page);await expect(page.getByText(/An update is ready/)).toBeVisible();await expect(page.getByTestId('audio-state')).toHaveText('running');const frames=await page.getByTestId('frames').textContent();await expect(page.getByTestId('frames')).not.toHaveText(frames!);
  const activeCache=await page.evaluate(async()=>{const r=await navigator.serviceWorker.getRegistration();return {active:r?.active?.state,waiting:r?.waiting?.state};});expect(activeCache).toEqual({active:'activated',waiting:'installed'});
  await closeOverlays(page);await flipPower(page);await page.close();const reopened=await context.newPage();await preparePanel(reopened);await reopened.goto(server.url);await settings(reopened);await expect(reopened.getByTestId('offline-status')).toContainText('Ready offline');await expect.poll(()=>reopened.evaluate(()=>caches.keys())).toEqual([expect.stringMatching(/^natura-offline-test1-/)]);await reopened.close();
 }finally{await server.close();}
});

test('a failed release hash cannot report offline readiness or retain a partial cache',async({page})=>{
 test.setTimeout(90000);const {releaseServer}=await import('./offline-server');const server=await releaseServer();server.corrupt();try{await page.goto(server.url);await settings(page);await expect(page.getByTestId('offline-status')).toContainText('Offline download failed',{timeout:60000});expect(await page.evaluate(()=>caches.keys())).toEqual([]);}finally{await server.close();}
});


test('display settings survive through IndexedDB when the startup mirror is absent',async({page})=>{
 await page.goto('/');await settings(page);await page.getByRole('combobox',{name:'Theme',exact:true}).selectOption('night');await expect.poll(()=>page.evaluate(()=>new Promise(resolve=>{const open=indexedDB.open('natura-library');open.onsuccess=()=>{const read=open.result.transaction('settings').objectStore('settings').get('ui.v1');read.onsuccess=()=>resolve(read.result?.theme);};}))).toBe('night');
 await page.evaluate(()=>localStorage.removeItem('natura.ui.v1'));const restored=await page.context().newPage();await restored.setViewportSize({width:1280,height:800});await restored.goto('/');await settings(restored);await expect(restored.getByRole('combobox',{name:'Theme',exact:true})).toHaveValue('night');await restored.close();
});


test('help focus preserves held MIDI and releases computer keys inside the frame',async({page})=>{
 await page.addInitScript(()=>{const input={id:'help-midi',name:'Help MIDI',state:'connected',onmidimessage:null,open:async()=>{},close:async()=>{}};Object.assign(window,{__helpMidi:input});Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>({inputs:new Map([['help-midi',input]]),onstatechange:null})});});
 await page.goto('/');await flipPower(page);await page.getByRole('combobox',{name:'Basic patch',exact:true}).selectOption('8');await settings(page);await page.getByRole('button',{name:'Connect MIDI',exact:true}).click();await expect(page.getByTestId('midi-status')).toHaveText('MIDI connected');await closeOverlays(page);
 await page.evaluate(()=>(window as any).__helpMidi.onmidimessage({data:new Uint8Array([0x90,60,100]),timeStamp:performance.now()}));await expect(page.getByTestId('active-voices')).toHaveText('1');await page.getByRole('heading',{name:'CONTROLLERS',exact:true}).click();await page.keyboard.down('a');await expect(page.getByTestId('active-voices')).toHaveText('2');
 await page.getByRole('button',{name:'Help',exact:true}).click();const input=page.frameLocator('iframe').getByRole('searchbox');await input.click();await page.waitForTimeout(300);await expect(page.getByTestId('active-voices')).toHaveText('2');await page.keyboard.up('a');await expect(page.getByTestId('active-voices')).toHaveText('1');
 await input.fill('cutoff');await expect(page.getByTestId('active-voices')).toHaveText('1');const close=page.getByRole('button',{name:'Close help',exact:true});await close.focus();await expect(close).toBeFocused();await page.waitForTimeout(300);await expect(page.getByTestId('active-voices')).toHaveText('1');await close.click();await expect(page.getByTestId('active-voices')).toHaveText('1');await page.evaluate(()=>window.dispatchEvent(new Event('blur')));await expect(page.getByTestId('active-voices')).toHaveText('0');
});
