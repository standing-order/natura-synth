import {chromium} from '@playwright/test';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {oscillatorStudies} from '../web/src/ui/oscillator-studies.ts';
const directory='docs/screens/organic-study';mkdirSync(directory,{recursive:true});
const browser=await chromium.launch();
const captures=[],errors=[];
try{
  const page=await browser.newPage({viewport:{width:1280,height:800},deviceScaleFactor:1});
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({theme:'classic',zoom:'fit',reduceMotion:true,welcomeDismissed:true,oscillatorAppearance:'dark'})));
  await page.goto(new URL('/?design=organic',process.env.PREVIEW_URL||'http://127.0.0.1:5174').href);
  await page.getByRole('switch',{name:'POWER',exact:true}).click();
  await page.evaluate(()=>document.fonts.ready);
  const bank=page.getByRole('region',{name:'Oscillator bank',exact:true});
  async function capture(file,section=false){
    await page.mouse.move(0,0);await page.waitForTimeout(100);
    if(section)await bank.screenshot({path:directory+'/'+file,animations:'disabled'});
    else await page.screenshot({path:directory+'/'+file,animations:'disabled'});
    captures.push({file,sha256:createHash('sha256').update(readFileSync(directory+'/'+file)).digest('hex')});
  }
  for(const {id} of oscillatorStudies){
    await page.getByRole('button',{name:'Settings',exact:true}).click();
    await page.getByRole('combobox',{name:'Oscillator design',exact:true}).selectOption(id);
    await page.getByRole('button',{name:'Close settings',exact:true}).click();
    await capture(id+'-context-100.png');
    await page.setViewportSize({width:2560,height:1600});await capture(id+'-section-200.png',true);
    await page.setViewportSize({width:1280,height:800});
  }
  await page.getByRole('switch',{name:'Strata light mode',exact:true}).click();
  await capture('strata-light-context-100.png');
  await page.setViewportSize({width:2560,height:1600});await capture('strata-light-section-200.png',true);
  await page.setViewportSize({width:1280,height:800});
  await page.getByRole('button',{name:'Settings',exact:true}).click();
  await page.getByRole('checkbox',{name:'Organic oscillator study',exact:true}).uncheck();
  await page.getByRole('button',{name:'Close settings',exact:true}).click();
  await capture('original-context-100.png');
  await page.setViewportSize({width:2560,height:1600});await capture('original-section-200.png',true);
  async function compare(names,file){
    const files=names.map(name=>readFileSync(directory+'/'+name));
    const comparison=await browser.newPage({viewport:{width:files[0].readUInt32BE(16)*2,height:files[0].readUInt32BE(20)},deviceScaleFactor:1});
    await comparison.setContent('<style>body{display:flex;margin:0}img{display:block}</style>'+files.map(buffer=>'<img alt="Oscillator design" src="data:image/png;base64,'+buffer.toString('base64')+'">').join(''));
    await comparison.locator('img').evaluateAll(images=>Promise.all(images.map(image=>image.decode())));
    await comparison.screenshot({path:directory+'/'+file});
    captures.push({file,sha256:createHash('sha256').update(readFileSync(directory+'/'+file)).digest('hex')});await comparison.close();
  }
  await compare(['rhizome-section-200.png','strata-section-200.png'],'two-options.png');
  await compare(['strata-section-200.png','strata-light-section-200.png'],'strata-modes.png');
  if(errors.length)throw Error(errors.join('\n'));
}finally{await browser.close();}
writeFileSync(directory+'/index.json',JSON.stringify({date:new Date().toISOString(),method:'Built local preview, Chromium, DPR 1, fonts loaded; First Light, POWER on and no held notes; original, three studies and Strata light share the same engine state. Five full-panel 100% captures, five 200% section captures, Rhizome/Strata comparison, and Strata dark/light comparison. Strata is the selected direction; light-mode visual review is pending.',engineSha256:createHash('sha256').update(readFileSync('web/public/engine/natura-wasm.wasm')).digest('hex'),captures},null,2)+'\n');
console.log(JSON.stringify({captures:captures.length,directory,errors}));
