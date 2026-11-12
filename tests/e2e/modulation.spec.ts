import {preparePanel,flipPower,settings,deck,editor,closeOverlays,focusPanel} from './panel-helpers';
import {test,expect,type Page} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
import {readFile} from 'node:fs/promises';
const index=(id:string)=>String(parameters.findIndex(p=>p.id===id));
test.beforeEach(async({page})=>preparePanel(page));
async function power(page:Page){await page.goto('/');await flipPower(page);await expect(page.getByRole('switch',{name:'POWER'})).toHaveAttribute('aria-checked','true');await deck(page,'MOD');}
async function configure(page:Page,name:string){await page.getByRole('button',{name:'Configure '+name,exact:true}).click();await expect(page.getByRole('dialog')).toBeVisible();}
async function mockMidi(page:Page){await page.addInitScript(()=>{
  const input={id:'fixture',name:'MIDI fixture',state:'connected',onmidimessage:null,open:async()=>{},close:async()=>{}};Object.assign(window,{__modMidi:input});
  Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>({inputs:new Map([['fixture',input]]),onstatechange:null})});
});}
async function cc(page:Page,cc:number,value:number){await page.evaluate(({cc,value})=>(window as any).__modMidi.onmidimessage({data:new Uint8Array([0xb0,cc,value]),timeStamp:performance.now()}),{cc,value});}
test('source drop context menu curves via and live modulation travel through C++',async({page})=>{
  const errors:string[]=[];page.on('pageerror',e=>errors.push(e.message));await power(page);
  const data=await page.evaluateHandle(()=>{const data=new DataTransfer();data.setData('application/x-natura-source','1');return data;});
  const knob=page.getByRole('group',{name:'Cutoff control',exact:true});await knob.dispatchEvent('drop',{dataTransfer:data});
  await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');
  await expect(page.getByRole('combobox',{name:'Slot 1 destination',exact:true})).toHaveValue(index('filter.cutoff'));
  await page.getByRole('combobox',{name:'Slot 1 via',exact:true}).selectOption('11');await expect(page.getByRole('combobox',{name:'Slot 1 via',exact:true})).toHaveValue('11');
  await page.getByRole('combobox',{name:'Slot 1 curve',exact:true}).selectOption('2');await expect(page.getByRole('combobox',{name:'Slot 1 curve',exact:true})).toHaveValue('2');
  await configure(page,'OSC 1 pulse width');await page.getByRole('combobox',{name:'Modulate with',exact:true}).selectOption('2');await page.getByRole('button',{name:'Add modulation',exact:true}).click();
  await expect(page.getByRole('combobox',{name:'Slot 2 source',exact:true})).toHaveValue('2');
  await expect(page.getByRole('group',{name:'OSC 1 pulse width control',exact:true}).locator('.mod-live')).toHaveAttribute('visibility','visible');
  await page.getByRole('button',{name:'Clear slot 1',exact:true}).click();await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('0');
  await expect(page.getByRole('slider',{name:'Slot 1 amount',exact:true})).toHaveValue('0.5');
  await flipPower(page);
  await page.setViewportSize({width:960,height:600});
  const controlWidth=await page.evaluate(()=>parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--size-control')));
  for(const field of ['source','destination','via','curve'])expect(await page.getByRole('combobox',{name:'Slot 1 '+field,exact:true}).evaluate(n=>n.getBoundingClientRect().width)).toBeGreaterThanOrEqual(controlWidth);
  expect(errors).toEqual([]);
});
test('four macros retain UTF-8 labels and useful target ranges',async({page})=>{
  await power(page);await configure(page,'Cutoff');await page.getByRole('button',{name:'Assign to Macro 1',exact:true}).click();
  await page.getByText('Macro target ranges',{exact:true}).click();
  await expect(page.getByRole('combobox',{name:'Macro 1 target 1',exact:true})).toHaveValue(index('filter.cutoff'));
  await page.getByRole('textbox',{name:'Macro 1 label',exact:true}).fill('ÉCHO');await page.getByRole('textbox',{name:'Macro 1 label',exact:true}).press('Tab');
  await expect(page.getByRole('textbox',{name:'Macro 1 label',exact:true})).toHaveValue('ÉCHO');
  const low=page.getByRole('spinbutton',{name:'Macro 1 target 1 low',exact:true});await low.fill('100');await low.press('Tab');await expect(low).toHaveValue('100');
  const high=page.getByRole('spinbutton',{name:'Macro 1 target 1 high',exact:true});await high.fill('1000');await high.press('Tab');await expect(high).toHaveValue('1000');
  await page.getByRole('slider',{name:'Macro 1',exact:true}).fill('1');
  await page.getByRole('combobox',{name:'Basic patch'}).selectOption('12');await expect(page.getByRole('textbox',{name:'Macro 1 label',exact:true})).toHaveValue('GROWL');
  await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');await flipPower(page);
});
test('MIDI learn edits ranges persists across reload and imports an opaque backup',async({page})=>{
  await mockMidi(page);await power(page);await settings(page);await page.getByRole('button',{name:'Connect MIDI',exact:true}).click();await closeOverlays(page);
  await configure(page,'Cutoff');await page.getByRole('spinbutton',{name:'MIDI learn low range',exact:true}).fill('20');await page.getByRole('spinbutton',{name:'MIDI learn high range',exact:true}).fill('80');await page.getByRole('button',{name:'MIDI Learn',exact:true}).click();
  await expect(page.getByRole('button',{name:'Cancel MIDI learn',exact:true})).toBeVisible();await cc(page,20,127);
  await expect(page.getByRole('button',{name:'Remove mapping 0',exact:true})).toBeVisible();
  const high=page.getByRole('spinbutton',{name:'Mapping 0 high',exact:true});await high.fill('60');await page.getByRole('button',{name:'Save range',exact:true}).click();await expect(high).toHaveValue('60');
  await expect.poll(()=>page.evaluate(()=>localStorage.getItem('natura.midi.v1'))).toContain('filter.cutoff');
  const [download]=await Promise.all([page.waitForEvent('download'),page.getByRole('button',{name:'Export MIDI mappings',exact:true}).click()]);const text=await readFile((await download.path())!,'utf8');expect(text).toMatch(/^NATURA-MIDI-1\n/);
  await flipPower(page);await page.reload();await flipPower(page);await settings(page);await expect(page.getByRole('button',{name:'Remove mapping 0',exact:true})).toBeVisible();await expect(page.getByRole('spinbutton',{name:'Mapping 0 high',exact:true})).toHaveValue('60');
  await page.getByRole('button',{name:'Remove mapping 0',exact:true}).click();await expect(page.getByRole('button',{name:'Remove mapping 0',exact:true})).toHaveCount(0);
  await page.getByLabel('Import MIDI mappings',{exact:true}).setInputFiles({name:'backup.naturamidi',mimeType:'text/plain',buffer:Buffer.from(text)});await expect(page.getByRole('button',{name:'Remove mapping 0',exact:true})).toBeVisible();
  await page.getByLabel('Import MIDI mappings',{exact:true}).setInputFiles({name:'invalid.naturamidi',mimeType:'text/plain',buffer:Buffer.from('NATURA-MIDI-9\n')});await expect(page.getByRole('alert')).toContainText('Existing mappings were preserved');await expect(page.getByRole('button',{name:'Remove mapping 0',exact:true})).toBeVisible();await flipPower(page);
});
test('MessagePort fallback applies routing and macro labels',async({page})=>{
  await page.addInitScript(()=>Object.defineProperty(globalThis,'crossOriginIsolated',{value:false}));await power(page);
  await configure(page,'Cutoff');await page.getByRole('button',{name:'Add modulation',exact:true}).click();await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');
  await page.getByText('Macro target ranges',{exact:true}).click();await page.getByRole('textbox',{name:'Macro 2 label',exact:true}).fill('MOTION');await page.getByRole('textbox',{name:'Macro 2 label',exact:true}).press('Tab');await expect(page.getByRole('textbox',{name:'Macro 2 label',exact:true})).toHaveValue('MOTION');await flipPower(page);
});
test('six modulation renders decode and their downloads retain measured stereo bytes',async({page})=>{
  await page.goto('/renders/m3/index.html');await expect(page.getByRole('heading',{name:'Modulation listening room',exact:true})).toBeVisible();const players=page.locator('audio');await expect(players).toHaveCount(6);await expect.poll(()=>players.evaluateAll(nodes=>nodes.filter(n=>n.duration===6&&n.readyState>=1).length)).toBe(6);
  const metadata=await(await page.request.get('/renders/m3/metrics.json')).json();expect(metadata.results).toHaveLength(6);for(const item of metadata.results){const wav=await page.request.get('/renders/m3/'+item.file);expect(wav.ok()).toBe(true);const bytes=await wav.body();expect(bytes.length).toBe(2304044);expect(bytes.readUInt16LE(22)).toBe(2);expect(item.peakDbFS).toBeLessThan(0);}
});

test('rapid matrix edits retain every field until the C++ acknowledgment',async({page})=>{
  await power(page);
  await page.evaluate(({destination})=>{
    const select=(name:string,value:string)=>{const node=document.querySelector<HTMLSelectElement>('select[aria-label="'+name+'"]')!;node.value=value;node.dispatchEvent(new Event('change',{bubbles:true}));};
    select('Slot 1 source','1');select('Slot 1 destination',destination);select('Slot 1 via','11');select('Slot 1 curve','3');
  },{destination:index('filter.cutoff')});
  await page.waitForTimeout(150);
  await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');await expect(page.getByRole('combobox',{name:'Slot 1 destination',exact:true})).toHaveValue(index('filter.cutoff'));await expect(page.getByRole('combobox',{name:'Slot 1 via',exact:true})).toHaveValue('11');await expect(page.getByRole('combobox',{name:'Slot 1 curve',exact:true})).toHaveValue('3');
  await flipPower(page);
});
test('steady telemetry leaves static indicators unchanged and active graphics keep moving',async({page})=>{
  await power(page);const control=page.getByRole('group',{name:'Cutoff control',exact:true});
  // POWER can precede the first hardware callback, especially in hosted WebKit.
  // Anchor the steady-state observation to real rendered frames.
  await expect.poll(async()=>Number((await page.getByTestId('frames').textContent()??'0').replaceAll(',',''))).toBeGreaterThan(0);await page.waitForTimeout(500);
  const mutations=await control.evaluate(node=>new Promise<number>(resolve=>{let count=0;const observer=new MutationObserver(records=>{count+=records.filter(r=>(r.target as Element).matches('.mod-range,.mod-live')).length;});observer.observe(node,{subtree:true,attributes:true,attributeFilter:['d','visibility']});setTimeout(()=>{observer.disconnect();resolve(count);},250);}));
  expect(mutations).toBe(0);
  await configure(page,'Cutoff');await page.getByRole('button',{name:'Add modulation',exact:true}).click();
  const dot=control.locator('.mod-live');await expect(dot).toHaveAttribute('visibility','visible');await control.scrollIntoViewIfNeeded();const initial=await dot.evaluate(node=>(node as SVGElement).style.transform);await expect.poll(()=>dot.evaluate(node=>(node as SVGElement).style.transform)).not.toBe(initial);
  const scope=page.getByRole('img',{name:'Live voice waveform',exact:true});await scope.scrollIntoViewIfNeeded();await expect.poll(()=>scope.locator('..').locator('.scope-trace').evaluate(node=>{const canvas=node as HTMLCanvasElement;return canvas.getContext('2d')!.getImageData(0,0,canvas.width,canvas.height).data.some((v,i)=>i%4===3&&v>0);})).toBe(true);await flipPower(page);
});
