import {writeFileSync} from 'node:fs';
import {chromium,expect} from '@playwright/test';

// This is an editorial capture. Never replace approved visual baselines here.
const browser=await chromium.launch({channel:'chrome',args:['--mute-audio']});
const assets=new Map();
try{
  const page=await browser.newPage({viewport:{width:1280,height:800}});
  const errors=[];
  page.on('pageerror',error=>errors.push(error.message));
  await page.goto('http://127.0.0.1:5173/');
  const button=name=>page.getByRole('button',{name,exact:true});
  const panel=page.getByTestId('instrument');
  async function capture(name,area){
    await page.mouse.move(0,0);
    await page.evaluate(()=>document.fonts.ready);
    assets.set(name,await area.screenshot({animations:'disabled'}));
  }
  await page.getByLabel('First sound',{exact:true}).selectOption('factory-47');
  await button('Play a Demo').click();
  await expect(page.locator('.sound-caption h2')).toHaveText('Night Pollinator');
  await expect(button('Play')).toHaveAttribute('aria-pressed','true');
  await capture('perform',panel);
  await button('Stop').click();
  await button('Design sound').click();
  await expect(button('Play')).toHaveAttribute('aria-pressed','false');
  await page.addStyleTag({content:'.tour-pin{position:absolute;z-index:8;display:grid;place-content:center;width:var(--size-heading);height:var(--size-heading);border-radius:50%;font:500 var(--size-preset) var(--font-mono);background:var(--color-mod);color:var(--color-panel);pointer-events:none;}'});
  await panel.evaluate(root=>{
    const pin=(node,x,y,n)=>{
      const el=document.createElement('span');
      el.className='tour-pin';el.style.left=x;el.style.top=y;el.textContent=n;
      node.append(el);
    };
    root.querySelectorAll('.main-panel .hardware-section>h2').forEach((heading,i)=>pin(heading,'calc(-1 * var(--space-sm))','var(--space-xs)',String(i+1)));
    pin(root,'var(--space-xs)','calc(var(--layout-top-height) + var(--layout-transport-height) + var(--layout-main-height) + var(--space-xs))','6');
    pin(root.querySelector('.keyboard-strip'),'var(--space-xs)','var(--space-xl)','7');
  });
  await expect(page.locator('.tour-pin')).toHaveCount(7);
  await capture('panel-tour',panel);
  await page.evaluate(()=>document.querySelectorAll('.tour-pin').forEach(pin=>pin.remove()));
  for(const tab of ['SEQ','ARP','LFO','MOD','FX','BROWSER']){
    await page.getByRole('tab',{name:tab,exact:true}).click();
    if(tab==='BROWSER'){
      await page.getByRole('searchbox',{name:'Search sounds'}).fill('Sequence');
      await expect(page.getByRole('listbox').getByRole('option').first()).toBeVisible();
    }
    await capture(tab.toLowerCase()+'-deck',page.locator('.deck'));
  }
  if(errors.length)throw new Error(errors.join('\n'));
}finally{
  await browser.close();
}
for(const [name,bytes] of assets)writeFileSync('docs/guide-assets/'+name+'.png',bytes);
console.log('Captured '+assets.size+' muted Strata instrument illustrations.');
