import {test,expect} from '@playwright/test';
import {preparePanel,flipPower,deck,editor} from './panel-helpers';

test.beforeEach(async({page})=>{
  await preparePanel(page);
  await page.goto('/');
  await flipPower(page);
  await deck(page,'SEQ');
});

test('compact steps edit pitch and lanes directly and open the lock inspector on the same step',async({page})=>{
  const seq=page.getByRole('tabpanel');
  const output=seq.getByRole('switch',{name:'Sequencer',exact:true});
  await output.click();
  await expect(output).toHaveAttribute('aria-checked','true');
  const gate=seq.getByRole('button',{name:'Enable step 2',exact:true});
  await gate.click();
  await expect(gate).toHaveAttribute('aria-pressed','true');
  const step=seq.getByRole('button',{name:'Select step 2',exact:true});
  const note=seq.getByRole('combobox',{name:'Step note and octave'});
  const before=Number(await note.inputValue());
  const box=(await step.boundingBox())!;
  const x=box.x+box.width/2,y=box.y+box.height/2;
  await page.mouse.move(x,y);
  await page.mouse.down();
  await page.mouse.move(x,y-32,{steps:5});
  await page.mouse.up();
  await expect.poll(async()=>Number(await note.inputValue())).toBeGreaterThan(before);
  await step.press('ArrowRight');
  await expect(seq.getByRole('button',{name:'Select step 3',exact:true})).toBeFocused();
  await seq.getByRole('combobox',{name:'Sequencer lane'}).selectOption('mod1');
  const lane=seq.getByRole('spinbutton',{name:'Step mod lane 1'});
  await lane.fill('0.75');await lane.press('Tab');
  await expect(lane).toHaveValue('0.75');
  const locks=seq.getByRole('checkbox',{name:'Lock selected step with panel knobs'});
  await locks.check();
  await page.getByRole('slider',{name:'Cutoff',exact:true}).fill('0.4');
  await locks.uncheck();
  await seq.getByRole('combobox',{name:'Sequencer lane'}).selectOption('locks');
  const third=seq.getByRole('button',{name:'Select step 3',exact:true});
  await expect(third).toContainText('1 LOCK');
  await third.click({button:'right'});
  await expect(third).toContainText('0 LOCK');
  expect(await seq.evaluate(el=>el.scrollHeight<=el.clientHeight&&el.scrollWidth<=el.clientWidth)).toBe(true);
  await seq.getByRole('button',{name:'Edit locks'}).click();
  const panel=page.getByRole('dialog',{name:'Step editor'});
  await expect(panel.getByRole('button',{name:'Select step 3',exact:true})).toHaveAttribute('aria-pressed','true');
  await expect(panel.getByRole('combobox',{name:'Step lock slot'})).toBeVisible();
});

test('song reordering moves a complete entry and one undo restores the chain',async({page})=>{
  await editor(page);
  const panel=page.getByRole('dialog',{name:'Step editor'});
  await panel.getByRole('button',{name:'Song',exact:true}).click();
  await panel.getByRole('button',{name:'Load song study',exact:true}).click();
  const entry=(index:number)=>panel.getByRole('combobox',{name:'Song entry '+index+' pattern'});
  await expect(entry(3)).toHaveValue('2');
  await expect(entry(3)).toBeEnabled();
  await expect(panel.getByRole('status',{name:'Transport position'})).toContainText('Stopped');
  const transpose=await panel.getByRole('spinbutton',{name:'Song entry 3 transpose'}).inputValue();
  await panel.getByRole('button',{name:'Move entry 3 earlier'}).click();
  await expect(entry(2)).toHaveValue('2');
  await expect(panel.getByRole('spinbutton',{name:'Song entry 2 transpose'})).toHaveValue(transpose);
  await expect(entry(3)).toHaveValue('1');
  await panel.getByRole('button',{name:'Undo',exact:true}).click();
  await expect(entry(3)).toHaveValue('2');
  await expect(entry(2)).toHaveValue('1');
});
