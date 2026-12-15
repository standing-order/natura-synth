import {test,expect,type Page} from '@playwright/test';
import {closeOverlays,flipPower,settings} from './panel-helpers';

const portrait=(page:Page)=>page.locator('.portrait .abyss-form');
const button=(page:Page,name:string)=>page.getByRole('button',{name,exact:true});
const code=(page:Page)=>portrait(page).getAttribute('data-organism');

async function start(page:Page,bass=false){
  await page.setViewportSize({width:1280,height:800});
  await page.goto('/');
  if(bass)await page.getByLabel('First sound',{exact:true}).selectOption('factory-00');
  await button(page,'Play a Demo').click();
  await expect(page.locator('html')).toHaveAttribute('data-direction','abyss');
  await expect(page.getByRole('heading',{level:2,name:bass?'Tar Pit':'Night Pollinator',exact:true})).toBeVisible();
  await expect(portrait(page)).toHaveAttribute('data-species',bass?'ray':'medusa');
  await expect(portrait(page)).toHaveAttribute('data-organism',/^[0-9a-f]{44}$/);
  if(bass)await button(page,'Stop').click();
}

async function load(page:Page,name:string){
  await button(page,'Open preset browser').click();
  await page.getByRole('searchbox',{name:'Search sounds'}).fill(name);
  const matches=page.getByRole('listbox',{name:'Sounds and projects'}).getByRole('option');
  await expect(matches).toHaveCount(1);
  await matches.click();
  await expect(page.getByRole('heading',{level:2,name,exact:true})).toBeVisible();
}

test('Abyss moves and responds to the demo, then freezes under Reduce Motion while audio continues',async({page})=>{
  await page.emulateMedia({reducedMotion:'no-preference'});
  await start(page);
  const canvas=portrait(page);
  const frame=async()=>Number(await canvas.getAttribute('data-frame'));
  const samples=async()=>Number((await page.getByTestId('frames').textContent())?.replace(/\D/g,''));
  const initial=await frame();
  await expect.poll(frame).toBeGreaterThan(initial);
  await expect.poll(async()=>Number(await canvas.getAttribute('data-pulse'))).toBeGreaterThan(0);

  await settings(page);
  await page.getByRole('checkbox',{name:'Reduce Motion',exact:true}).check();
  await closeOverlays(page);
  await expect(page.locator('html')).toHaveAttribute('data-reduce-motion','true');
  // Allow the renderer to settle on its still frame before measuring.
  const at=await samples();
  await expect.poll(samples).toBeGreaterThan(at);
  const still=await frame(),playing=await samples();
  await expect.poll(samples).toBeGreaterThan(playing+12000);
  expect(await frame()).toBe(still);
  await button(page,'Stop').click();
});

test('two species produce distinct siblings and keeping a child preserves its portrait after reload',async({page})=>{
  test.setTimeout(90000);
  await start(page,true);
  const parent=await code(page);
  await button(page,'Open breed').click();
  await page.getByLabel('Sound breed parent B').selectOption({label:'Solar Spine'});
  await button(page,'Breed sounds').click();
  const children=page.getByRole('button',{name:/Audition sound child \d/});
  await expect(children).toHaveCount(8,{timeout:60000});
  const species=new Set<string|null>();
  const ids=new Set([parent]);
  for(const number of [1,2]){
    const audition=button(page,'Audition sound child '+number);
    await audition.click();
    await expect(audition).toHaveAttribute('aria-pressed','true');
    await expect.poll(async()=>ids.has(await code(page))).toBe(false);
    await expect(portrait(page)).toHaveAttribute('data-organism',/^[0-9a-f]{44}$/);
    ids.add(await code(page));
    species.add(await portrait(page).getAttribute('data-species'));
  }
  expect([...species].sort()).toEqual(['ray','ribbon']);
  const child=(await code(page))!;
  const keep=button(page,'Keep sound child 2');
  await keep.click();
  await expect(keep).toHaveAttribute('aria-pressed','true');
  await page.reload();
  await flipPower(page);
  await load(page,'Generation 1 · Child 2');
  await expect(portrait(page)).toHaveAttribute('data-organism',child);
  await expect(page.locator('.sound-caption')).toContainText('Bred from Tar Pit × Solar Spine');
});

test('mutation changes the organism and one undo or redo restores the corresponding portrait',async({page})=>{
  test.setTimeout(90000);
  await start(page,true);
  const original=(await code(page))!;
  await button(page,'Open mutate').click();
  await button(page,'Mutate sound').click();
  await expect(page.getByLabel('Preset name',{exact:true})).toHaveValue(/variation/i,{timeout:60000});
  await expect(portrait(page)).not.toHaveAttribute('data-organism',original);
  await expect(portrait(page)).toHaveAttribute('data-organism',/^[0-9a-f]{44}$/);
  const variant=(await code(page))!;
  await button(page,'Undo edit').click();
  await expect(portrait(page)).toHaveAttribute('data-organism',original);
  await button(page,'Redo edit').click();
  await expect(portrait(page)).toHaveAttribute('data-organism',variant);
});

test('Evolve follows the two captured organisms and disabling it returns to the base sound',async({page})=>{
  await start(page,true);
  const a=(await code(page))!;
  await button(page,'Open evolve').click();
  await button(page,'Capture A').click();
  await expect(page.getByRole('button',{name:/Listen A .*Tar Pit/})).toBeEnabled();
  await load(page,'Solar Spine');
  await expect(portrait(page)).toHaveAttribute('data-species','ribbon');
  const b=(await code(page))!;
  expect(b).not.toBe(a);
  await button(page,'Open evolve').click();
  await button(page,'Capture B').click();
  await button(page,'Enable Evolve from A/B').click();
  const canvas=portrait(page);
  await expect(canvas).toHaveAttribute('data-parent-a',a);
  await expect(canvas).toHaveAttribute('data-parent-b',b);
  const blend=async()=>Number(await canvas.getAttribute('data-blend')??'NaN');
  const evolve=page.getByRole('slider',{name:'Evolve',exact:true});
  for(const amount of [0,.5,1]){
    await evolve.fill(String(amount));
    await expect.poll(blend).toBeCloseTo(amount,2);
  }
  await button(page,'Disable Evolve').click();
  await expect.poll(blend).toBe(-1);
  await expect(canvas).toHaveAttribute('data-organism',b);
  await button(page,'Enable Evolve from A/B').click();
  await evolve.fill('1');
  await expect.poll(blend).toBe(1);
  await page.getByRole('slider',{name:'Cutoff',exact:true}).fill('.63');
  await expect.poll(blend).toBe(-1);
  await expect(canvas).not.toHaveAttribute('data-parent-a',a);
  await expect(canvas).toHaveAttribute('data-organism',b);
  await load(page,'Mineral Bells');
  await expect(canvas).toHaveAttribute('data-species','nautilus');
  await button(page,'Undo edit').click();
  await expect(canvas).toHaveAttribute('data-organism',b);
  await expect(canvas).not.toHaveAttribute('data-parent-a',a);
  await button(page,'Undo edit').click();
  await expect(canvas).toHaveAttribute('data-parent-a',a);
  await expect.poll(blend).toBe(1);
});
