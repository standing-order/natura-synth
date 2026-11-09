import {expect,type Page} from '@playwright/test';
export async function preparePanel(page:Page){await page.setViewportSize({width:1280,height:800});await page.addInitScript(()=>{if(!localStorage.getItem('natura.ui.v1'))localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true}));});}
export async function closeOverlays(page:Page){for(let pass=0;pass<3;pass++){let closed=false;for(const name of ['Close control menu','Close step editor','Close settings','Close shortcuts','Close About','Close first-run tips']){const button=page.getByRole('button',{name,exact:true});if(await button.isVisible()){await button.click();closed=true;}}if(!closed)break;}}
export async function flipPower(page:Page){await closeOverlays(page);await page.getByRole('switch',{name:'POWER',exact:true}).click();}
export async function settings(page:Page){await closeOverlays(page);await page.getByRole('button',{name:'Settings',exact:true}).click();await expect(page.getByRole('dialog',{name:'Settings',exact:true})).toBeVisible();}
export async function deck(page:Page,name:string){await closeOverlays(page);await page.getByRole('tab',{name,exact:true}).click();}
export async function editor(page:Page){await deck(page,'SEQ');await page.getByRole('button',{name:'Step editor',exact:true}).click();await expect(page.getByRole('dialog',{name:'Step editor',exact:true})).toBeVisible();}
export async function focusPanel(page:Page){await closeOverlays(page);await page.getByRole('heading',{name:'CONTROLLERS',exact:true}).click();}
