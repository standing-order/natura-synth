import {preparePanel,flipPower,settings,deck,editor,closeOverlays,focusPanel} from './panel-helpers';
import {test,expect,type Page} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
test.beforeEach(async({page})=>preparePanel(page));
async function power(page:Page){await page.goto('/');await flipPower(page);await deck(page,'FX');await expect(page.getByRole('combobox',{name:'Effects study',exact:true}).locator('option')).toHaveCount(10);}
test('effects order is authoritative, keyboard accessible and fixed after space',async({page})=>{
  await page.setViewportSize({width:1440,height:1000});const errors:string[]=[];page.on('pageerror',e=>errors.push(e.message));await power(page);const rack=page.getByRole('list',{name:'Effects signal flow'}),cards=rack.locator(':scope > li');
  await expect(cards).toHaveCount(7);await page.getByRole('button',{name:'Move Drive later',exact:true}).click();await expect(cards.nth(0)).toHaveAttribute('data-effect','ensemble');await expect(cards.nth(1)).toHaveAttribute('data-effect','drive');
  const earlier=page.getByRole('button',{name:'Move Drive earlier',exact:true});await earlier.focus();await earlier.press('Enter');await expect(cards.nth(0)).toHaveAttribute('data-effect','drive');
  await page.getByRole('button',{name:'Drag Drive',exact:true}).dragTo(cards.nth(1),{targetPosition:{x:20,y:20}});await expect(cards.nth(1)).toHaveAttribute('data-effect','drive');for(let position=2;position<=4;position++){await page.getByRole('button',{name:'Move Drive later',exact:true}).click();await expect(cards.nth(position)).toHaveAttribute('data-effect','drive');}await expect(page.getByRole('button',{name:'Move Drive later',exact:true})).toBeDisabled();await expect(cards.nth(5)).toHaveAttribute('data-effect','eq');await expect(cards.nth(6)).toHaveAttribute('data-effect','comp');await expect(page.getByRole('button',{name:/Move EQ|Move Comp/})).toHaveCount(0);
  await page.setViewportSize({width:1440,height:1000});const frequency=page.getByRole('spinbutton',{name:'EQ mid frequency',exact:true});await frequency.fill('1234');await frequency.press('Tab');await expect(frequency).toHaveValue('1234');await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');await page.getByRole('button',{name:'Load effects study',exact:true}).click();await expect(cards.nth(0)).toHaveAttribute('data-effect','drive');await expect(cards.nth(1)).toHaveAttribute('data-effect','ensemble');await expect(frequency).toHaveValue('1000');expect(errors).toEqual([]);
});
test('effects mix thumbs drag continuously without picking up their cards',async({page})=>{
  await page.setViewportSize({width:1440,height:1000});await power(page);
  const rack=page.getByRole('list',{name:'Effects signal flow'}),cards=rack.locator(':scope > li');
  const original=await cards.evaluateAll(nodes=>nodes.map(node=>node.getAttribute('data-effect')));
  await rack.evaluate(node=>{Object.assign(window,{__fxCardDragStarts:0});node.addEventListener('dragstart',()=>{(window as any).__fxCardDragStarts++;});});
  for(const parameter of parameters.filter(p=>p.id.startsWith('fx.')&&p.id.endsWith('.mix'))){
    const slider=page.getByRole('slider',{name:parameter.name,exact:true});await slider.fill('0.5');await slider.scrollIntoViewIfNeeded();await expect(slider).toHaveValue('0.5');
    // Require the actual thumb hit target after scrolling, including overlay-scrollbar hosts.
    await expect.poll(()=>slider.evaluate(node=>{const r=node.getBoundingClientRect();return document.elementFromPoint(r.x+r.width/2,r.y+r.height/2)===node;})).toBe(true);
    const box=(await slider.boundingBox())!;
    await page.mouse.move(box.x+box.width*.5,box.y+box.height*.5);await page.mouse.down();
    try{
      await page.mouse.move(box.x+box.width*.8,box.y+box.height*.5,{steps:12});await expect.poll(()=>slider.inputValue().then(Number)).toBeGreaterThan(.7);
      await page.mouse.move(box.x+box.width*.2,box.y+box.height*.5,{steps:12});await expect.poll(()=>slider.inputValue().then(Number)).toBeLessThan(.3);
    }finally{await page.mouse.up();}
  }
  expect(await page.evaluate(()=>(window as any).__fxCardDragStarts)).toBe(0);expect(await cards.evaluateAll(nodes=>nodes.map(node=>node.getAttribute('data-effect')))).toEqual(original);
});
test('offscreen effects remain focusable and retain edits at 200 percent zoom',async({page})=>{
  await power(page);await settings(page);await page.getByRole('combobox',{name:'Panel zoom',exact:true}).selectOption('2');await closeOverlays(page);
  const rack=page.getByRole('list',{name:'Effects signal flow'}),threshold=page.getByRole('slider',{name:parameters.find(p=>p.id==='fx.comp.threshold')!.name,exact:true});
  await expect.poll(()=>rack.evaluate(node=>node.scrollLeft)).toBe(0);
  await threshold.focus();await expect(threshold).toBeFocused();await expect.poll(()=>rack.evaluate(node=>node.scrollLeft)).toBeGreaterThan(0);
  await threshold.fill('0.6');await threshold.press('Tab');await expect(threshold).toHaveValue('0.6');
  const drive=page.getByRole('slider',{name:parameters.find(p=>p.id==='fx.drive.mix')!.name,exact:true});await drive.focus();await expect(drive).toBeFocused();
  await expect.poll(()=>rack.evaluate(node=>node.scrollLeft)).toBe(0);await drive.press('ArrowRight');
  await deck(page,'MOD');await deck(page,'FX');await threshold.focus();await expect(threshold).toHaveValue('0.6');
  await flipPower(page);
});
test('full effects study plays eight voices and retains tails after Stop and bypass',async({page})=>{
  await power(page);await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');await page.getByRole('button',{name:'Load effects study',exact:true}).click();await page.getByRole('button',{name:'Play effects study',exact:true}).click();for(const p of parameters.filter(p=>p.id.startsWith('fx.')&&p.id.endsWith('.enabled')))await expect(page.getByRole('checkbox',{name:p.name,exact:true})).toBeChecked();await expect.poll(()=>page.getByTestId('active-voices').textContent()).toBe('8');await expect.poll(async()=>Number(await page.getByTestId('peak').textContent())).toBeGreaterThan(.001);
  await page.waitForTimeout(700);await page.getByRole('button',{name:'Stop and hear tails',exact:true}).click();await page.waitForTimeout(500);await expect.poll(async()=>Number(await page.getByTestId('peak').textContent())).toBeGreaterThan(.00001);
  await page.getByRole('checkbox',{name:'FX Bypass',exact:true}).check();await expect(page.getByRole('checkbox',{name:'FX Bypass',exact:true})).toBeChecked();await expect.poll(async()=>Number(await page.getByTestId('peak').textContent())).toBeGreaterThan(0);
  await flipPower(page);await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','false');
});
test('ten effects listening studies have valid measured stereo WAVs and released endings',async({page})=>{
  await page.goto('/renders/m5/index.html');await expect(page.getByRole('heading',{name:'Effects listening room',exact:true})).toBeVisible();const players=page.locator('audio');await expect(players).toHaveCount(10);await expect.poll(()=>players.evaluateAll(nodes=>nodes.filter(n=>n.duration===12&&n.readyState>=1).length)).toBe(10);
  const metadata=await(await page.request.get('/renders/m5/metrics.json')).json();expect(metadata.effects).toBe(true);expect(metadata.stopAtSeconds).toBe(8);expect(metadata.normalization).toBe(false);
  for(const item of metadata.results){const response=await page.request.get('/renders/m5/'+item.file);expect(response.ok()).toBe(true);const bytes=await response.body();expect(bytes.length).toBe(4608044);expect(bytes.readUInt16LE(20)).toBe(3);expect(bytes.readUInt16LE(22)).toBe(2);expect(bytes.readUInt32LE(24)).toBe(48000);expect(bytes.readFloatLE(bytes.length-8)).toBe(0);expect(bytes.readFloatLE(bytes.length-4)).toBe(0);expect(item.peakDbFS).toBeLessThan(0);expect(Math.abs(item.dc)).toBeLessThan(.001);}
});
