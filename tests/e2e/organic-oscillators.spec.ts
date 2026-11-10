import {test,expect} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
import {preparePanel,flipPower,settings,closeOverlays,deck} from './panel-helpers';
import {oscillatorStudies} from '../../web/src/ui/oscillator-studies';

const cases=[...oscillatorStudies.map(study=>({...study,appearance:'dark'})),{id:'strata',name:'Strata light',appearance:'light'}];
for(const {id:design,appearance} of cases)test.describe(design+' '+appearance,()=>{

test('organic controls keep native gestures, engine values and modulation during comparison',async({page})=>{
  await preparePanel(page);await page.goto('/?design='+design+'&appearance='+appearance);await flipPower(page);
  const bank=page.getByRole('region',{name:'Oscillator bank',exact:true});
  const width=bank.locator('[data-parameter="osc1.width"] input[type="range"]');
  const errors:string[]=[];page.on('pageerror',error=>errors.push(error.message));
  await width.fill('.2');const box=(await width.boundingBox())!;
  await page.mouse.move(box.x+box.width/2,box.y+box.height/2);await page.mouse.down();
  await page.mouse.move(box.x+box.width/2+40,box.y+box.height/2,{steps:10});await page.mouse.up();
  await expect.poll(()=>width.inputValue().then(Number)).toBeCloseTo(.45,2);
  await width.focus();await width.press('ArrowUp');await expect.poll(()=>width.inputValue().then(Number)).toBeGreaterThan(.45);
  await width.click({modifiers:['ControlOrMeta']});const definition=parameters.find(p=>p.id==='osc1.width')!;
  await page.getByRole('spinbutton',{name:'Type '+definition.name,exact:true}).fill('.33');await page.getByRole('button',{name:'Set',exact:true}).click();
  await expect(width).toHaveAttribute('aria-valuetext','0.33');
  await width.dblclick();await expect(width).toHaveAttribute('aria-valuetext',String(definition.default));
  await deck(page,'MOD');await page.getByRole('button',{name:'LFO 1 source jack',exact:true}).dragTo(width);
  await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');
  await expect(bank.locator('[data-parameter="osc1.width"] .mod-live')).toHaveAttribute('visibility','visible');
  const before=await width.inputValue();await settings(page);await page.getByRole('checkbox',{name:'Organic oscillator study',exact:true}).uncheck();await closeOverlays(page);
  await expect(bank).not.toHaveClass(/organic-oscillators/);await expect(width).toHaveValue(before);
  await settings(page);await page.getByRole('checkbox',{name:'Organic oscillator study',exact:true}).check();await closeOverlays(page);
  await expect(bank.locator('[data-parameter="osc1.width"] .mod-live')).toHaveAttribute('visibility','visible');
  for(const {id} of oscillatorStudies){
    await settings(page);await page.getByRole('combobox',{name:'Oscillator design',exact:true}).selectOption(id);await closeOverlays(page);
    await expect(bank).toHaveAttribute('data-study',id);await expect(width).toHaveValue(before);
    await expect(bank.locator('[data-parameter="osc1.width"] .mod-live')).toHaveAttribute('visibility','visible');
  }
  expect(errors).toEqual([]);
});

test('organic controls fit the section at supported zooms and remain legible in high contrast',async({page})=>{
  await preparePanel(page);await page.goto('/?design='+design+'&appearance='+appearance);
  await expect(page.locator('.organic-oscillators .parameter')).toHaveCount(14);
  const labelContrasts=await page.locator('.organic-oscillators').evaluate(bank=>{
    const luminance=(color:string)=>{
      const values=color.match(/[\d.]+/g)!.slice(0,3).map(Number).map(v=>v/255).map(v=>v<=.04045?v/12.92:((v+.055)/1.055)**2.4);
      return values[0]*.2126+values[1]*.7152+values[2]*.0722;
    };
    const bg=luminance(getComputedStyle(bank).backgroundColor);
    return Array.from(bank.querySelectorAll('.hardware label>span')).map(node=>{const fg=luminance(getComputedStyle(node).color);return(Math.max(fg,bg)+.05)/(Math.min(fg,bg)+.05);});
  });
  expect(Math.min(...labelContrasts)).toBeGreaterThanOrEqual(4.5);
  for(const viewport of [{width:960,height:600},{width:1280,height:800},{width:2560,height:1600}]){
    await page.setViewportSize(viewport);
    await expect.poll(async()=>(await page.getByTestId('instrument').boundingBox())!.width).toBe(viewport.width);
    const issues=await page.locator('.organic-oscillators').evaluate(bank=>{
      const bounds=bank.getBoundingClientRect(),scale=bounds.width/360;
      return Array.from(bank.querySelectorAll('input,select,.appearance-switch')).flatMap(node=>{
        const r=node.getBoundingClientRect();return r.width<24*scale-.1||r.height<24*scale-.1||r.left<bounds.left-.1||r.right>bounds.right+.1||r.top<bounds.top-.1||r.bottom>bounds.bottom+.1?[node.getAttribute('aria-label')]:[];
      });
    });expect(issues).toEqual([]);
  }
  await page.setViewportSize({width:1280,height:800});await settings(page);
  await page.getByRole('combobox',{name:'Theme',exact:true}).selectOption('highContrast');
  await page.getByRole('checkbox',{name:'Reduce Motion',exact:true}).check();await closeOverlays(page);
  expect(await page.locator('.organic-oscillators').evaluate(node=>getComputedStyle(node).backgroundColor)).toBe('rgb(0, 0, 0)');
  const motion=await page.locator('.organic-oscillators *').evaluateAll(nodes=>nodes.filter(node=>getComputedStyle(node).animationName!=='none').length);expect(motion).toBe(0);
});
});

test('Strata light mode preserves live controls and modulation, persists, and honors explicit links',async({page})=>{
  await preparePanel(page);await page.goto('/?design=strata&appearance=dark');await flipPower(page);
  const bank=page.getByRole('region',{name:'Oscillator bank',exact:true});
  const mode=bank.getByRole('switch',{name:'Strata light mode',exact:true});
  const width=bank.locator('[data-parameter="osc1.width"] input[type="range"]');
  await width.fill('.35');await deck(page,'MOD');
  await page.getByRole('button',{name:'LFO 1 source jack',exact:true}).dragTo(width);
  const value=await width.inputValue();
  await mode.click();await expect(mode).toHaveAttribute('aria-checked','true');
  await expect(bank).toHaveAttribute('data-appearance','light');await expect(width).toHaveValue(value);
  await expect(bank.locator('[data-parameter="osc1.width"] .mod-live')).toHaveAttribute('visibility','visible');
  await expect(page).toHaveURL(/appearance=light/);
  await settings(page);await page.getByRole('combobox',{name:'Strata appearance',exact:true}).selectOption('dark');await closeOverlays(page);
  await expect(mode).toHaveAttribute('aria-checked','false');await expect(width).toHaveValue(value);
  await mode.focus();await mode.press('Space');await expect(mode).toHaveAttribute('aria-checked','true');
  await page.goto('/?design=strata');await expect(mode).toHaveAttribute('aria-checked','true');
  await page.reload();await expect(mode).toHaveAttribute('aria-checked','true');
  await page.goto('/?design=strata&appearance=dark');await expect(mode).toHaveAttribute('aria-checked','false');
  await page.goto('/?design=strata&appearance=light');await expect(mode).toHaveAttribute('aria-checked','true');
});
