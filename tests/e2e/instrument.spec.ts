import {test,expect,type Page} from '@playwright/test';
import {preparePanel,flipPower,deck} from './panel-helpers';

function button(page:Page,name:string){
  return page.getByRole('button',{name,exact:true});
}

test('a chosen demo plays its own pattern and switching views keeps edits and transport',async({page})=>{
  await page.setViewportSize({width:1280,height:800});
  await page.goto('/');
  const errors:string[]=[];
  page.on('pageerror',e=>errors.push(e.message));
  await page.getByLabel('First sound',{exact:true}).selectOption('factory-00');
  await button(page,'Play a Demo').click();
  const position=page.getByRole('status',{name:'Transport position',exact:true});
  await expect(position).toContainText('Playing');
  await expect(page.getByRole('heading',{name:'Tar Pit',exact:true})).toBeVisible();
  await expect.poll(()=>page.getByTestId('peak').textContent()).not.toBe('0.0000');
  const sequence=page.getByRole('switch',{name:'Sequencer',exact:true});
  await expect(sequence).toHaveAttribute('aria-checked','true');
  await sequence.click();
  await button(page,'SEQ off · Enable pattern').click();
  await expect(sequence).toHaveAttribute('aria-checked','true');
  const cutoff=page.getByRole('slider',{name:'Cutoff',exact:true});
  await cutoff.fill('.64');
  await button(page,'Favorite current preset').click();
  await expect(button(page,'Favorite current preset')).toHaveAttribute('aria-pressed','true');
  await button(page,'Design sound').click();
  await expect(position).toContainText('Playing');
  await expect.poll(async()=>Number(await cutoff.inputValue())).toBeCloseTo(.64,2);
  await page.keyboard.press('Space');
  await expect(position).toContainText('Stopped');
  await button(page,'Switch to light theme').click();
  await button(page,'Perform sound').click();
  await page.reload();
  await expect(page.locator('html')).toHaveAttribute('data-theme','light');
  await expect(button(page,'Design sound')).toBeVisible();
  await expect(page.getByRole('switch',{name:'POWER'})).toHaveAttribute('aria-checked','false');
  await deck(page,'BROWSER');
  await page.getByLabel('Favorites',{exact:true}).check();
  await expect(page.getByRole('listbox').getByRole('option',{name:/Tar Pit/})).toBeVisible();
  expect(errors).toEqual([]);
});

test('cold browsing stays silent until explicit power and search hands the keys back after Enter',async({page})=>{
  await page.goto('/');
  await button(page,'Browse Presets').click();
  const search=page.getByRole('searchbox',{name:'Search sounds'});
  await search.fill('Tar Pit');
  await expect(button(page,'Power & load')).toBeEnabled();
  await expect(page.getByTestId('frames')).toHaveText('0');
  await button(page,'Power & load').click();
  await expect(button(page,'Browse presets')).toHaveText('Tar Pit');
  await search.fill('Ancient Rain');
  await search.press('Enter');
  await expect(button(page,'Browse presets')).toHaveText('Ancient Rain');
  await page.keyboard.down('a');
  await expect(button(page,'Play C3')).toHaveAttribute('data-playing','true');
  await page.keyboard.up('a');
  await expect(search).toHaveValue('Ancient Rain');
  await deck(page,'SEQ');
  await button(page,'Play').click();
  await expect(button(page,'Play')).toHaveAttribute('aria-pressed','true');
  await page.keyboard.press('Space');
  await expect(button(page,'Play')).toHaveAttribute('aria-pressed','false');
});

test('reading a guide above the editor preserves focus and blocks background edits',async({page})=>{
  await preparePanel(page);
  await page.goto('/');
  await flipPower(page);
  await button(page,'About Natura Synth').click();
  await page.keyboard.press('Control+s');
  await page.keyboard.press('Shift+r');
  await page.keyboard.press('Control+e');
  await button(page,'Close About').click();
  await expect(button(page,'Record sequence')).toHaveAttribute('aria-pressed','false');
  await expect(page.getByRole('tab',{name:'SEQ',exact:true})).toHaveAttribute('aria-selected','true');
  await button(page,'Step editor').click();
  const editor=page.getByRole('dialog',{name:'Step editor',exact:true});
  const close=button(page,'Close step editor');
  await close.focus();
  await page.keyboard.press('?');
  const guide=page.frameLocator('iframe[title="Natura user guides"]');
  await expect(guide.getByRole('heading',{name:'Quick Start',exact:true})).toBeVisible();
  await expect(editor).toHaveCount(0);
  await guide.getByRole('searchbox').press('Escape');
  await expect(editor).toBeVisible();
  await expect(close).toBeFocused();
  await close.click();
  await expect(button(page,'Step editor')).toBeVisible();
});

test('the instrument and both header layouts fit all supported canvas extremes',async({page})=>{
  await preparePanel(page);
  await page.goto('/');
  await flipPower(page);
  for(const width of [960,1280,2560]){
    await page.setViewportSize({width,height:width*5/8});
    for(const mode of ['Perform sound','Design sound']){
      await button(page,mode).click();
      await expect(button(page,'Settings')).toBeInViewport({ratio:.98});
      const collisions=await page.locator('.top-bar,.main-panel,.transport-bar').evaluateAll(panels=>panels.flatMap(panel=>{
        return Array.from(panel.querySelectorAll<HTMLElement>('button:not(.configure-control),input,select')).flatMap(node=>{
          const b=node.getBoundingClientRect();
          if(!b.width||!b.height)return [];
          const hit=document.elementFromPoint(b.x+b.width/2,b.y+b.height/2);
          return node.contains(hit)?[]:[node.getAttribute('aria-label')||node.textContent];
        });
      }));
      expect(collisions).toEqual([]);
      const middleC=button(page,'Play C3');
      await expect(middleC.locator('kbd')).toHaveText('A');
      const keyGap=await middleC.evaluate(node=>
        node.querySelector('kbd')!.getBoundingClientRect().top-node.querySelector('span')!.getBoundingClientRect().bottom);
      expect(keyGap).toBeGreaterThanOrEqual(0);
    }
  }
  await page.setViewportSize({width:1280,height:800});
  for(const name of ['LFO','ARP','VOICE','SEQ','TUNE']){
    await deck(page,name);
    const overflow=await page.getByRole('tabpanel').evaluate(node=>[node.scrollHeight-node.clientHeight,node.scrollWidth-node.clientWidth]);
    expect(overflow,name).toEqual([0,0]);
  }
});
