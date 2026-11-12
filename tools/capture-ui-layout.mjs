import {chromium} from '@playwright/test';
import {mkdirSync,writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
const directory=process.env.UI_LAYOUT_OUTPUT??'renders/m10-ui/layout';mkdirSync(directory,{recursive:true});
const browser=await chromium.launch({channel:'chrome'}),results=[];
try{
 for(const theme of ['classic','night','highContrast'])for(const zoom of [1,2]){
  const page=await browser.newPage({viewport:{width:1280*zoom,height:800*zoom},deviceScaleFactor:1});
  await page.addInitScript(({theme,zoom})=>localStorage.setItem('natura.ui.v1',JSON.stringify({theme,zoom:String(zoom),welcomeDismissed:true,reduceMotion:true})),{theme,zoom});
  await page.goto(process.env.PREVIEW_URL??'http://127.0.0.1:5174');await page.evaluate(()=>document.fonts.ready);await page.mouse.move(0,0);
  for(const tab of ['MOD','FX']){
   await page.getByRole('tab',{name:tab,exact:true}).click();await page.mouse.move(0,0);
   const file=`${theme}-${zoom}-${tab}.png`,bytes=await page.screenshot({path:directory+'/'+file,animations:'disabled'});
   const geometry=await page.locator('.hardware-section,.panel-scope,.knob-control,.rotary-select,.fx-rack,.fx-card').evaluateAll(nodes=>nodes.map(n=>{const r=n.getBoundingClientRect();return {class:n.getAttribute('class'),x:r.x,y:r.y,width:r.width,height:r.height,scrollWidth:n.scrollWidth,scrollHeight:n.scrollHeight};}));
   results.push({theme,zoom,tab,file,sha256:createHash('sha256').update(bytes).digest('hex'),geometry});
  }
  await page.close();
 }
}finally{await browser.close();}
writeFileSync(directory+'/layout.json',JSON.stringify(results,null,2)+'\n');console.log(`${results.length} static theme/zoom captures; POWER off.`);
