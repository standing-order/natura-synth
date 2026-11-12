import {test,expect} from '@playwright/test';
import {readFile} from 'node:fs/promises';
import {preparePanel,flipPower,deck} from './panel-helpers';
const scale={name:'five-equal.scl',mimeType:'text/plain',buffer:Buffer.from('Natura original five equal divisions\n5\n240.0\n480.0\n720.0\n960.0\n2/1\n')};
const map={name:'gaps.kbm',mimeType:'text/plain',buffer:Buffer.from('3\n0\n127\n60\n60\n432\n5\n0\nx\n2\n')};
test.beforeEach(async({page})=>{await preparePanel(page);await page.goto('/');await flipPower(page);await deck(page,'TUNE');});
test('Scala and KBM import atomically survive project export and reset undo',async({page})=>{
  await page.getByLabel('Import scale / map').setInputFiles([map,scale]);await expect(page.getByRole('status').filter({hasText:'Tuning loaded'})).toBeVisible();await expect(page.getByText('5-degree Scala scale',{exact:false})).toContainText('60 mapped keys');await expect(page.getByText('Reference: MIDI 60 at 432 Hz.',{exact:false})).toBeVisible();
  await deck(page,'BROWSER');const download=page.waitForEvent('download');await page.getByRole('button',{name:'Export project',exact:true}).click();const bytes=await readFile((await (await download).path())!);const doc=JSON.parse(bytes.toString());expect(doc.schemaVersion).toBe(2);expect(doc.tuning.scale).toEqual([0,240,480,720,960,1200]);expect(doc.tuning.mapping.degrees).toEqual([0,null,2]);
  await deck(page,'TUNE');await page.getByRole('button',{name:'Reset to 12-TET',exact:true}).click();await expect(page.getByText('12-tone equal temperament',{exact:true})).toBeVisible();await page.keyboard.press('Control+z');await expect(page.getByText('5-degree Scala scale',{exact:false})).toBeVisible();
  await page.reload();await flipPower(page);await deck(page,'BROWSER');await page.getByLabel('Import Natura file',{exact:true}).setInputFiles({name:'tuned.naturaproj',mimeType:'application/json',buffer:bytes});await expect(page.getByLabel('Preset name',{exact:true})).toHaveValue(doc.metadata.name);await deck(page,'TUNE');await expect(page.getByText('5-degree Scala scale',{exact:false})).toContainText('60 mapped keys');
});
test('invalid paired files preserve tuning and selecting a scale clears its old map',async({page})=>{
  await page.getByLabel('Import scale / map').setInputFiles([scale,map]);await expect(page.getByRole('status').filter({hasText:'Tuning loaded'})).toBeVisible();await page.getByLabel('Import scale / map').setInputFiles([scale,{...map,buffer:Buffer.from('not a keyboard map')}]);await expect(page.getByRole('alert').filter({hasText:'Invalid KBM'})).toBeVisible();await expect(page.getByText('5-degree Scala scale',{exact:false})).toContainText('60 mapped keys');
  await page.getByLabel('Import scale / map').setInputFiles(scale);await expect(page.getByRole('status').filter({hasText:'Tuning loaded'})).toBeVisible();await expect(page.getByText('5-degree Scala scale',{exact:true})).toBeVisible();await expect(page.getByRole('alert')).toHaveCount(0);
});
