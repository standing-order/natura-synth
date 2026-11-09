import {chromium} from '@playwright/test';
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const tabs=['MOD','LFO','SEQ','ARP','VOICE','FX','TUNE','BROWSER'];
const directory='docs/screens/m6';mkdirSync(directory,{recursive:true});
const browser=await chromium.launch();
const revision=execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim();
const dirty=execFileSync('git',['status','--porcelain'],{encoding:'utf8'}).trim().length>0;
const captures=[];
const engineSha256=createHash('sha256').update(readFileSync('web/public/engine/natura-wasm.wasm')).digest('hex');
try{
  for(const theme of ['classic','night','highContrast'])for(const zoom of [1,2]){
    const page=await browser.newPage({viewport:{width:1280*zoom,height:800*zoom},deviceScaleFactor:1});
    const errors=[];page.on('pageerror',error=>errors.push(error.message));
    await page.addInitScript(({theme,zoom})=>localStorage.setItem('natura.ui.v1',JSON.stringify({theme,zoom:String(zoom),reduceMotion:true,welcomeDismissed:true})),{theme,zoom});
    await page.goto(process.env.PREVIEW_URL||'http://127.0.0.1:5174');
    await page.getByRole('switch',{name:'POWER',exact:true}).click();
    await page.getByRole('tab',{name:'FX',exact:true}).click();
    await page.getByRole('combobox',{name:'Effects study',exact:true}).selectOption('9');
    await page.getByRole('button',{name:'Load effects study',exact:true}).click();
    await page.getByRole('button',{name:'Settings',exact:true}).click();
    await page.getByRole('button',{name:'Stop',exact:true}).click();
    await page.getByRole('button',{name:'All notes off',exact:true}).click();
    await page.getByRole('button',{name:'Close settings',exact:true}).click();
    await page.evaluate(()=>document.fonts.ready);
    for(const tab of tabs){
      await page.getByRole('tab',{name:tab,exact:true}).click();await page.mouse.move(0,0);await page.waitForTimeout(750);
      const file=`${theme}-${tab.toLowerCase()}-${zoom*100}.png`,bounds=await page.getByTestId('instrument').boundingBox();
      if(!bounds||bounds.width!==1280*zoom||bounds.height!==800*zoom||bounds.x!==0||bounds.y!==0)throw Error('Panel geometry differs: '+JSON.stringify(bounds));
      await page.screenshot({path:directory+'/'+file,animations:'disabled'});
      captures.push({theme,tab,zoom,bounds,file,sha256:createHash('sha256').update(readFileSync(directory+'/'+file)).digest('hex')});
    }
    if(errors.length)throw Error(errors.join('\n'));await page.close();
  }
  // Rasterize the original generated SVG, preserving vector originals as the source.
  const page=await browser.newPage({viewport:{width:512,height:512},deviceScaleFactor:1});
  const symbol=readFileSync('web/public/brand/symbol-bone.svg','utf8');
  const tokens=JSON.parse(readFileSync('brand/tokens.json','utf8'));
  for(const [file,size,maskable] of [['icon-192.png',192,false],['icon-512.png',512,false],['icon-maskable-512.png',512,true]]){
    await page.setViewportSize({width:size,height:size});
    await page.setContent(`<style>html,body{margin:0;background:${tokens.color.panel};width:100%;height:100%;display:grid;place-items:center}img{width:${maskable?60:82}%;height:auto}</style><img src="data:image/svg+xml;base64,${Buffer.from(symbol).toString('base64')}">`);
    await page.locator('img').evaluate(image=>image.decode());
    await page.screenshot({path:'web/public/brand/'+file});
  }
  await page.close();
}finally{await browser.close();}
writeFileSync(directory+'/index.json',JSON.stringify({date:new Date().toISOString(),revision,workingTreeDirty:dirty,engineSha256,method:'Chromium, DPR 1. Full-FX fixture 9 loaded, stopped, panic, POWER on; reduced motion; fonts ready; all three themes and eight tabs at 100% / 200%. Visual approval remains with the owner.',captures},null,2)+'\n');
console.log(JSON.stringify({captures:captures.length,directory}));
