import {test,expect,type Locator} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
import {preparePanel,flipPower,settings,deck,closeOverlays} from './panel-helpers';

async function bounds(output:Locator){
  return output.evaluate(node=>{
    const box=node.getBoundingClientRect(),range=document.createRange();range.selectNodeContents(node);const text=range.getBoundingClientRect();
    return {x:box.x,y:box.y,width:box.width,height:box.height,textLeft:text.left,textRight:text.right,textTop:text.top,textBottom:text.bottom};
  });
}

for(const theme of ['strata','light','classic','night','highContrast'])for(const zoom of [1,2]){
  test(`transport text keeps its bounds through count-in, play and stop: ${theme} ${zoom*100}%`,async({page})=>{
    await preparePanel(page);await page.goto('/');await flipPower(page);await page.setViewportSize({width:1280*zoom,height:800*zoom});
    await settings(page);await page.getByRole('combobox',{name:'Theme',exact:true}).selectOption(theme);await page.getByRole('combobox',{name:'Panel zoom',exact:true}).selectOption(String(zoom));await closeOverlays(page);
    await deck(page,'FX');await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');await page.getByRole('button',{name:'Load effects study',exact:true}).click();
    const countIn=parameters.find(p=>p.id==='clock.countin')!,oneBar='options'in countIn?countIn.options.find(option=>option.value!==countIn.default):undefined;
    expect(oneBar).toBeDefined();await page.getByRole('combobox',{name:countIn.name,exact:true}).selectOption(String(oneBar!.value));
    const output=page.getByRole('status',{name:'Transport position',exact:true});await expect(output).toHaveAttribute('aria-live','off');
    await page.getByRole('button',{name:'Play',exact:true}).click();await expect(output).toContainText('Count-in');const first=await bounds(output);
    for(const state of ['Playing','Stopped']){
      if(state==='Stopped')await page.getByRole('button',{name:'Stop and hear tails',exact:true}).click();
      await expect(output).toContainText(state);const next=await bounds(output);
      for(const key of ['x','y','width','height'] as const)expect(Math.abs(next[key]-first[key])).toBeLessThan(.01);
      expect(next.textLeft).toBeGreaterThanOrEqual(next.x);expect(next.textRight).toBeLessThanOrEqual(next.x+next.width);expect(next.textTop).toBeGreaterThanOrEqual(next.y);expect(next.textBottom).toBeLessThanOrEqual(next.y+next.height);
    }
    expect(await output.evaluate(node=>{const range=document.createRange();range.selectNodeContents(node);const selection=getSelection()!;selection.removeAllRanges();selection.addRange(range);return selection.toString();})).toBe(await output.textContent());
  });
}
