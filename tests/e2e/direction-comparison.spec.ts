import {test,expect,type Page} from '@playwright/test';

const directions=['Strata','Pollen','Abyss'] as const;
type Direction=typeof directions[number];
const button=(page:Page,name:string)=>page.getByRole('button',{name,exact:true});
const comparison=(page:Page)=>page.getByRole('group',{name:'Compare designs',exact:true});
const choice=(page:Page,name:Direction)=>comparison(page).getByRole('button',{name,exact:true});

async function expectDirection(page:Page,selected:Direction){
  const id=selected.toLowerCase();
  await expect(page).toHaveURL(url=>url.searchParams.get('compare')===id);
  await expect(page.locator('html')).toHaveAttribute('data-direction',id);
  for(const name of directions){
    await expect(choice(page,name)).toHaveAttribute('aria-pressed',String(name===selected));
  }
}

test('switching designs preserves the live demo and a dragged Cutoff in Perform and Design',async({page})=>{
  await page.goto('/?compare=pollen');
  const origin=await page.evaluate(()=>performance.timeOrigin);
  const position=page.getByRole('status',{name:'Transport position',exact:true});
  const frames=async()=>Number((await page.getByTestId('frames').textContent())?.replace(/\D/g,''));
  await button(page,'Play demo').click();
  await expect(position).toContainText('Playing');
  await expect(button(page,'Browse presets')).toHaveText('Night Pollinator');
  await expect.poll(async()=>Number(await page.getByTestId('peak').textContent())).toBeGreaterThan(0);

  const cutoff=page.getByRole('slider',{name:'Cutoff',exact:true});
  await cutoff.fill('.35');
  await cutoff.hover();
  const box=(await cutoff.boundingBox())!;
  await page.mouse.down();
  await page.mouse.move(box.x+box.width/2,box.y+box.height/2-24,{steps:6});
  await page.mouse.up();
  const readCutoff=async()=>Number(await cutoff.inputValue());
  await expect.poll(readCutoff).toBeGreaterThan(.35);
  const edited=await readCutoff();

  async function switchTo(name:Direction){
    const before=await frames();
    await choice(page,name).click();
    await expectDirection(page,name);
    expect(await page.evaluate(()=>performance.timeOrigin)).toBe(origin);
    await expect(position).toContainText('Playing');
    await expect.poll(frames).toBeGreaterThan(before);
    await expect.poll(readCutoff).toBeCloseTo(edited,2);
  }
  await switchTo('Abyss');
  await expect(button(page,'Design sound')).toBeVisible();
  await switchTo('Strata');
  await button(page,'Design sound').click();
  await switchTo('Pollen');
  await expect(button(page,'Perform sound')).toBeVisible();
  await button(page,'Stop').click();
  await expect(position).toContainText('Stopped');
});

test('comparison links open silently in Perform and leave the regular first visit intact',async({page})=>{
  const welcome=page.getByRole('dialog',{name:'Welcome to Natura',exact:true});
  for(const name of directions){
    await page.goto('/?compare='+name.toLowerCase());
    await expectDirection(page,name);
    await expect(welcome).not.toBeVisible();
    await expect(button(page,'Design sound')).toBeVisible();
    await expect(button(page,'Play demo')).toBeVisible();
    await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','false');
    await expect(page.getByTestId('frames')).toHaveText('0');
  }
  await button(page,'Design sound').click();
  await button(page,'Perform sound').click();
  await choice(page,'Pollen').click();
  await expectDirection(page,'Pollen');
  await page.goto('/');
  await expect(welcome).toBeVisible();
  await button(page,'Open instrument').click();
  await expect(comparison(page)).toHaveCount(0);
  await expect(button(page,'Perform sound')).toBeVisible();
  await expect(page.locator('html')).toHaveAttribute('data-theme','strata');
});

test('Pollen fader follows the pointer at fit zoom, and its value carries over to the rotary',async({page})=>{
  await page.setViewportSize({width:960,height:600});
  await page.goto('/?compare=pollen');
  const panel=page.getByTestId('instrument');
  const macro=panel.getByRole('slider',{name:'Macro 1',exact:true});
  await button(page,'Play demo').click();
  await expect(button(page,'Stop playback')).toBeVisible();
  await button(page,'Stop playback').click();
  await expect(button(page,'Play pattern')).toBeVisible();
  await expect.poll(async()=>Number(await macro.inputValue())).toBeCloseTo(.5,2);
  const {x,y,distance}=await macro.evaluate(el=>{
    const box=el.getBoundingClientRect();
    const travel=parseFloat(getComputedStyle(el).getPropertyValue('--fader-travel'));
    return {x:box.x+box.width/2,y:box.y+box.height/2,distance:travel*box.height/el.offsetHeight};
  });
  expect(distance).toBeGreaterThan(0);
  await page.mouse.move(x,y);
  await page.mouse.down();
  await page.mouse.move(x,y-distance*.3,{steps:5});
  await page.mouse.up();
  await expect.poll(async()=>Number(await macro.inputValue())).toBeCloseTo(.8,1);
  for(const name of directions){
    await choice(page,name).click();
    await expect.poll(async()=>Number(await macro.inputValue())).toBeCloseTo(.8,1);
    const box=(await panel.boundingBox())!;
    expect(box.y+box.height).toBeLessThanOrEqual(600);
    expect(box.x+box.width).toBeLessThanOrEqual(960);
  }
});
