import {test, expect} from '@playwright/test';
import {deck, flipPower, preparePanel} from './panel-helpers';

test.beforeEach(async({page})=>{
  await preparePanel(page);
  await page.goto('/');
  await flipPower(page);
});

test('search works across fields, arrow navigation previews and Enter loads a sound',async({page})=>{
  await page.getByRole('button',{name:'Open preset browser',exact:true}).click();
  const search=page.getByRole('searchbox',{name:'Search sounds'});
  const matches=page.getByRole('listbox',{name:'Sounds and projects'}).getByRole('option');
  await expect(search).toBeFocused();
  await expect(matches).toHaveCount(64);
  await search.fill('Warm Pit Bass');
  await expect(matches).toHaveCount(1);
  await search.press('ArrowDown');
  await expect(matches.first()).toBeFocused();
  const name=page.getByLabel('Preset name',{exact:true});
  await expect(name).not.toHaveValue('Tar Pit');
  await matches.first().press('Enter');
  await expect(name).toHaveValue('Tar Pit');
  await search.fill('no-match-for-this-query');
  await expect(page.getByText('No matches.',{exact:false})).toBeInViewport();
  await page.getByRole('button',{name:'Clear filters',exact:true}).click();
  await expect(matches).toHaveCount(64);
  await page.getByLabel('Filter collection').selectOption('user');
  await expect(matches).toHaveCount(0);

  await page.getByRole('button',{name:'Open save and files',exact:true}).click();
  await expect(name).toBeInViewport({ratio:0.95});
  await expect(name).toBeFocused();
  await page.getByRole('button',{name:'Open compare',exact:true}).click();
  await expect(page.getByRole('button',{name:'Capture A',exact:true})).toBeInViewport({ratio:0.95});
  await page.getByRole('button',{name:'Open evolve',exact:true}).click();
  await expect(page.getByRole('slider',{name:'Evolve',exact:true})).toBeInViewport({ratio:0.95});
});

test('the entire sound generation stays reachable across Deck switches and arrow keys compare children',async({page})=>{
  test.setTimeout(90000);
  await deck(page,'BROWSER');
  await page.getByRole('listbox').getByRole('option',{name:/Tar Pit/}).click();
  await expect(page.getByLabel('Preset name',{exact:true})).toHaveValue('Tar Pit');
  await page.getByRole('button',{name:'Open mutate',exact:true}).click();
  await expect(page.getByRole('button',{name:'Mutate sound',exact:true})).toBeInViewport({ratio:0.95});
  await page.getByRole('button',{name:'Open breed',exact:true}).click();
  await page.getByRole('button',{name:'Browse for parent B',exact:true}).click();
  const search=page.getByRole('searchbox',{name:'Search sounds'});
  await search.fill('Solar Spine');
  await search.press('Enter');
  await expect(page.getByLabel('Sound breed parent B')).toBeInViewport({ratio:0.95});
  await expect(page.getByLabel('Sound breed parent B').locator('option:checked')).toHaveText('Solar Spine');
  await expect(page.getByLabel('Preset name',{exact:true})).toHaveValue('Tar Pit');
  await expect(search).toHaveValue('');
  await expect(page.getByRole('button',{name:'Breed sounds',exact:true})).toBeFocused();
  await page.getByRole('button',{name:'Breed sounds',exact:true}).click();
  const children=page.getByRole('button',{name:/Audition sound child \d/});
  await expect(children).toHaveCount(8,{timeout:60000});
  for(const child of await children.all())await expect(child).toBeInViewport({ratio:0.95});
  await children.first().click();
  await expect(children.first()).toHaveAttribute('aria-pressed','true');
  await children.first().press('ArrowDown');
  await expect(children.nth(4)).toHaveAttribute('aria-pressed','true');
  await expect(children.first()).toHaveAttribute('aria-pressed','false');
  await deck(page,'SEQ');
  await expect(children).toHaveCount(0);
  await page.getByRole('button',{name:'Open breed',exact:true}).click();
  await expect(children).toHaveCount(8);
  await expect(children.nth(4)).toHaveAttribute('aria-pressed','true');
  await expect(children.nth(4)).toBeInViewport({ratio:0.95});
});
