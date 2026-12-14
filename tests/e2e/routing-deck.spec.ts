import {test,expect} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
import {preparePanel,flipPower,deck} from './panel-helpers';

test.beforeEach(async({page})=>{
  await preparePanel(page);
  await page.goto('/');
  await flipPower(page);
});

test('the jack picker cancels without a patch edit and routes directly to the first empty slot',async({page})=>{
  await deck(page,'MOD');
  const jack=page.getByRole('button',{name:'LFO 1 source jack',exact:true});
  const target=page.getByRole('combobox',{name:'Route LFO 1 to',exact:true});
  const source=page.getByRole('combobox',{name:'Slot 1 source',exact:true});
  await jack.click();
  await expect(target).toBeFocused();
  await target.press('Escape');
  await expect(jack).toBeFocused();
  await expect(source).toHaveValue('0');
  await jack.click();
  const cutoff=String(parameters.findIndex(p=>p.id==='filter.cutoff'));
  await target.selectOption(cutoff);
  await expect(source).toHaveValue('1');
  await expect(page.getByRole('combobox',{name:'Slot 1 destination',exact:true})).toHaveValue(cutoff);
  await page.getByRole('button',{name:'13–16',exact:true}).click();
  await expect(page.getByRole('combobox',{name:'Slot 13 source',exact:true})).toBeFocused();
  await expect(page.getByRole('combobox',{name:'Slot 16 source',exact:true})).toBeInViewport();
  await page.getByText('Macro target ranges',{exact:true}).click();
  await page.getByRole('button',{name:'Edit Macro 3 targets',exact:true}).click();
  const third=page.getByRole('combobox',{name:'Macro 3 target 1',exact:true});
  await third.selectOption(cutoff);
  await expect(page.getByRole('spinbutton',{name:'Macro 3 target 1 high',exact:true})).toBeVisible();
  await page.getByRole('button',{name:'Edit Macro 1 targets',exact:true}).click();
  await expect(page.getByRole('combobox',{name:'Macro 1 target 1',exact:true})).not.toHaveValue(cutoff);
  await page.getByRole('button',{name:'Edit Macro 3 targets',exact:true}).click();
  await expect(third).toHaveValue(cutoff);
});

test('the signal strip jumps to the last processor and accepts cross-rack drag from the grip',async({page})=>{
  await deck(page,'FX');
  const rack=page.getByRole('list',{name:'Effects signal flow'});
  const processors=rack.locator(':scope > li');
  await page.getByRole('button',{name:/^Show Comp /}).click();
  await expect(processors.nth(6)).toBeInViewport({ratio:0.98});
  const power=page.getByRole('checkbox',{name:'Comp enabled',exact:true});
  await power.check();
  await expect(page.getByRole('button',{name:'Show Comp on',exact:true})).toBeVisible();
  await page.getByRole('button',{name:/^Show Drive /}).click();
  await page.getByRole('button',{name:'Drag Drive',exact:true}).dragTo(page.getByRole('button',{name:/^Show Reverb /}));
  await expect(processors.nth(4)).toHaveAttribute('data-effect','drive');
  await expect(processors.nth(4)).toBeInViewport({ratio:0.98});
  await expect(processors.nth(5)).toHaveAttribute('data-effect','eq');
});
