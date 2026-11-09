import {test,expect,type Page} from '@playwright/test';
async function power(page:Page){await page.goto('/');await page.getByRole('switch',{name:'POWER',exact:true}).click();await expect(page.getByRole('combobox',{name:'Effects study',exact:true}).locator('option')).toHaveCount(10);}
test('effects order is authoritative, keyboard accessible and fixed after space',async({page})=>{
  const errors:string[]=[];page.on('pageerror',e=>errors.push(e.message));await power(page);const rack=page.getByRole('list',{name:'Effects signal flow'}),cards=rack.locator(':scope > li');
  await expect(cards).toHaveCount(7);await page.getByRole('button',{name:'Move Drive later',exact:true}).click();await expect(cards.nth(0)).toHaveAttribute('data-effect','ensemble');await expect(cards.nth(1)).toHaveAttribute('data-effect','drive');
  const earlier=page.getByRole('button',{name:'Move Drive earlier',exact:true});await earlier.focus();await earlier.press('Enter');await expect(cards.nth(0)).toHaveAttribute('data-effect','drive');
  await cards.nth(0).dragTo(cards.nth(3));await expect(cards.nth(3)).toHaveAttribute('data-effect','drive');await expect(cards.nth(5)).toHaveAttribute('data-effect','eq');await expect(cards.nth(6)).toHaveAttribute('data-effect','comp');await expect(page.getByRole('button',{name:/Move EQ|Move Comp/})).toHaveCount(0);
  const frequency=page.getByRole('spinbutton',{name:'EQ mid frequency',exact:true});await frequency.fill('1234');await frequency.press('Tab');await expect(frequency).toHaveValue('1234');expect(errors).toEqual([]);
});
test('full effects study plays eight voices and retains tails after Stop and bypass',async({page})=>{
  await power(page);await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');await page.getByRole('button',{name:'Load effects study',exact:true}).click();await page.getByRole('button',{name:'Play effects study',exact:true}).click();await expect.poll(()=>page.getByTestId('active-voices').textContent()).toBe('8');await expect.poll(()=>Number(page.getByTestId('peak').textContent())).toBeGreaterThan(.001);
  await page.waitForTimeout(700);await page.getByRole('button',{name:'Stop and hear tails',exact:true}).click();await page.waitForTimeout(500);await expect.poll(()=>Number(page.getByTestId('peak').textContent())).toBeGreaterThan(.00001);
  await page.getByRole('checkbox',{name:'FX Bypass',exact:true}).check();await expect(page.getByRole('checkbox',{name:'FX Bypass',exact:true})).toBeChecked();await expect.poll(()=>Number(page.getByTestId('peak').textContent())).toBeGreaterThan(0);
  await page.getByRole('switch',{name:'POWER',exact:true}).click();await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','false');
});
test('ten effects listening studies have valid measured stereo WAVs and released endings',async({page})=>{
  await page.goto('/renders/m5/index.html');await expect(page.getByRole('heading',{name:'Effects listening room',exact:true})).toBeVisible();const players=page.locator('audio');await expect(players).toHaveCount(10);await expect.poll(()=>players.evaluateAll(nodes=>nodes.filter(n=>n.duration===12&&n.readyState>=1).length)).toBe(10);
  const metadata=await(await page.request.get('/renders/m5/metrics.json')).json();expect(metadata.effects).toBe(true);expect(metadata.stopAtSeconds).toBe(8);expect(metadata.normalization).toBe(false);
  for(const item of metadata.results){const response=await page.request.get('/renders/m5/'+item.file);expect(response.ok()).toBe(true);const bytes=await response.body();expect(bytes.length).toBe(4608044);expect(bytes.readUInt16LE(20)).toBe(3);expect(bytes.readUInt16LE(22)).toBe(2);expect(bytes.readUInt32LE(24)).toBe(48000);expect(bytes.readFloatLE(bytes.length-8)).toBe(0);expect(bytes.readFloatLE(bytes.length-4)).toBe(0);expect(item.peakDbFS).toBeLessThan(0);expect(Math.abs(item.dc)).toBeLessThan(.001);}
});
