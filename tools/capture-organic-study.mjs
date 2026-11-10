import {chromium,expect} from '@playwright/test';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {oscillatorStudies} from '../web/src/ui/oscillator-studies.ts';
const directory='docs/screens/organic-study';mkdirSync(directory,{recursive:true});
const browser=await chromium.launch({args:['--mute-audio']});
const captures=[],errors=[];
try{
  const page=await browser.newPage({viewport:{width:1280,height:800},deviceScaleFactor:1});
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({theme:'classic',zoom:'fit',reduceMotion:true,welcomeDismissed:true,oscillatorAppearance:'dark'})));
  await page.goto(new URL('/?design=organic',process.env.PREVIEW_URL||'http://127.0.0.1:5174').href);
  await page.getByRole('switch',{name:'POWER',exact:true}).click();
  await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','true');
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
  await page.getByRole('tab',{name:'MOD',exact:true}).click();
  await page.getByRole('button',{name:'LFO 1 source jack',exact:true}).dragTo(bank.locator('[data-parameter="osc1.width"] input[type="range"]'));
  await page.getByRole('tab',{name:'SEQ',exact:true}).click();
  await page.getByRole('heading',{name:'CONTROLLERS',exact:true}).click();
  await page.keyboard.down('a');
  await capture('strata-light-modulated-context-100.png');
  await page.setViewportSize({width:2560,height:1600});await capture('strata-light-modulated-section-200.png',true);
  await page.setViewportSize({width:1280,height:800});
  await page.getByRole('switch',{name:'Strata light mode',exact:true}).click();
  await capture('strata-modulated-context-100.png');
  await page.setViewportSize({width:2560,height:1600});await capture('strata-modulated-section-200.png',true);
  await page.setViewportSize({width:1280,height:800});
  await page.keyboard.up('a');
  await page.getByRole('tab',{name:'MOD',exact:true}).click();
  await page.getByRole('combobox',{name:'Slot 1 source',exact:true}).selectOption('0');
  await page.getByRole('tab',{name:'SEQ',exact:true}).click();
  await page.getByRole('button',{name:'Settings',exact:true}).click();
  await page.getByRole('button',{name:'All notes off',exact:true}).click();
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
  await compare(['strata-modulated-section-200.png','strata-light-modulated-section-200.png'],'strata-modulated-modes.png');
  if(errors.length)throw Error(errors.join('\n'));
}finally{await browser.close();}
writeFileSync(directory+'/index.json',JSON.stringify({date:new Date().toISOString(),method:'Built local preview, Chromium, DPR 1, fonts loaded, host audio muted; First Light, POWER on. Base concepts/modes have no held note; additional Strata dark/light captures use a real LFO 1→OSC 1 Width assignment and an engine-held C3 note. Original control capture clears that assignment and releases the note. Seven full-panel 100% captures, seven 200% section captures, Rhizome/Strata comparison, Strata base dark/light comparison, and Strata modulated dark/light comparison. Owner visual approval pending.',engineSha256:createHash('sha256').update(readFileSync('web/public/engine/natura-wasm.wasm')).digest('hex'),captures},null,2)+'\n');
console.log(JSON.stringify({captures:captures.length,directory,errors}));
