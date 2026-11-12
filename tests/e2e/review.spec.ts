import {test,expect} from '@playwright/test';
import {readFile} from 'node:fs/promises';

test('dial-in notes persist and export explicit individual verdicts without sending feedback',async({page})=>{
  const mutations:string[]=[],errors:string[]=[];page.on('request',r=>{if(r.method()!=='GET')mutations.push(r.method()+' '+r.url());});page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(()=>{const Native=AudioContext;Object.assign(window,{AudioContext:class extends Native{constructor(){throw Error('The review page must not open audio.');super();}}});});
  await page.goto('/renders/m10/');await expect(page.getByRole('heading',{name:'Dial-in review',exact:true})).toBeVisible();
  const download=page.getByRole('button',{name:'Download review JSON',exact:true});await expect(download).toBeEnabled();
  await page.getByLabel('Reviewer',{exact:true}).fill('Test reviewer');await page.getByLabel('Listening setup',{exact:true}).fill('Mac and wired headphones');await page.getByLabel('Groove notes',{exact:true}).fill('Swing needs another listen at 92 BPM.');
  await page.getByText('Review all 64 factory sounds',{exact:true}).click();await expect(page.locator('[data-preset]')).toHaveCount(64);await page.getByRole('combobox',{name:'Tar Pit verdict',exact:true}).selectOption('changes');await page.getByRole('textbox',{name:'Tar Pit notes',exact:true}).fill('Check the release at C1.');
  await page.reload();await expect(download).toBeEnabled();await page.getByText('Review all 64 factory sounds',{exact:true}).click();await expect(page.getByRole('combobox',{name:'Tar Pit verdict',exact:true})).toHaveValue('changes');await expect(page.getByLabel('Reviewer',{exact:true})).toHaveValue('Test reviewer');
  const pending=page.waitForEvent('download');await download.click();const doc=JSON.parse((await readFile((await (await pending).path())!)).toString());expect(doc.format).toBe('natura-listening-review');expect(doc.factory).toHaveLength(64);expect(doc.factory.filter((r:any)=>r.verdict==='pending')).toHaveLength(63);expect(doc.factory.find((r:any)=>r.name==='Tar Pit')).toMatchObject({verdict:'changes',notes:'Check the release at C1.'});expect(doc.grooveVerdict).toBe('pending');expect(doc.setup).toBe('Mac and wired headphones');expect(doc.engineSha256).toMatch(/^[a-f0-9]{64}$/);expect(doc.catalogSha256).toMatch(/^[a-f0-9]{64}$/);
  await expect(page.locator('audio')).toHaveCount(15);await expect.poll(()=>page.locator('audio').evaluateAll(nodes=>nodes.filter(n=>n.readyState>=1).length)).toBe(15);expect(mutations).toEqual([]);expect(errors).toEqual([]);
});
