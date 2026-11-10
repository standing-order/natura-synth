import {test,expect} from '@playwright/test';
import {parameters} from '../../web/src/generated/parameters';
import {preparePanel,flipPower,settings,closeOverlays,deck} from './panel-helpers';
import {oscillatorStudies} from '../../web/src/ui/oscillator-studies';

const cases=[...oscillatorStudies.map(study=>({...study,appearance:'dark'})),{id:'strata',name:'Strata light',appearance:'light'}];
for(const {id:design,appearance} of cases)test.describe(design+' '+appearance,()=>{

test('organic controls keep native gestures, engine values and modulation during comparison',async({page})=>{
  await preparePanel(page);await page.goto('/?design='+design+'&appearance='+appearance);await flipPower(page);
  await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','true');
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
  if(design==='strata'){
    const shape=bank.locator('[data-parameter="osc1.shape"] input[type="range"]'),beforeShape=await shape.inputValue();
    await shape.fill('1');
    const shapeDefinition=parameters.find(p=>p.id==='osc1.shape')!;
    if('marks' in shapeDefinition)await expect(bank.locator('[data-parameter="osc1.shape"] .control-value')).toHaveText(shapeDefinition.marks.at(-1)!);
    const fm=bank.locator('[data-parameter="osc1.fm"] input[type="range"]'),beforeFm=await fm.inputValue();
    await fm.fill('.123456');
    const fmDefinition=parameters.find(p=>p.id==='osc1.fm')!;
    expect(await fm.getAttribute('aria-valuetext')).toContain(fmDefinition.unit);
    expect(await bank.locator('[data-parameter="osc1.fm"] .control-value').textContent()).not.toContain(fmDefinition.unit);
    for(const id of ['osc1.shape','osc1.fm']){
      const fits=await bank.locator('[data-parameter="'+id+'"]').evaluate(node=>{
        const outer=node.getBoundingClientRect(),output=node.querySelector('.control-value')!.getBoundingClientRect();
        return output.left>=outer.left-.5&&output.right<=outer.right+.5;
      });expect(fits).toBe(true);
    }
    await shape.fill(beforeShape);await fm.fill(beforeFm);
  }
  await deck(page,'MOD');await page.getByRole('button',{name:'LFO 1 source jack',exact:true}).dragTo(width);
  await expect(page.getByRole('combobox',{name:'Slot 1 source',exact:true})).toHaveValue('1');
  await expect(bank.locator('[data-parameter="osc1.width"] .mod-live')).toHaveAttribute('visibility','visible');
  if(design==='strata'){
    const channels=await bank.locator('[data-parameter="osc1.width"]').evaluate(node=>{
      const base=node.querySelector('.value-arc')??node.querySelector('.seed-pointer');
      const modulation=node.querySelector('.mod-range');
      return {base:base?getComputedStyle(base).stroke:null,modulation:modulation?getComputedStyle(modulation).stroke:null};
    });
    expect(channels.base).not.toBeNull();expect(channels.modulation).not.toBeNull();expect(channels.base).not.toBe(channels.modulation);
  }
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
    const ground=bank.querySelector('.strata-ground');
    const bg=luminance(ground?getComputedStyle(ground).fill:getComputedStyle(bank).backgroundColor);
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
    if(design==='strata'){
      const columns=await page.locator('.organic-oscillators').evaluate(bank=>{
        const center=(id:string)=>{
          const node=bank.querySelector('[data-parameter="'+id+'"]');
          const art=node?.querySelector('.knob-control,.rotary-select,.switch-art');
          if(!art)throw Error('Missing visible control '+id);
          const r=art.getBoundingClientRect();return r.x+r.width/2;
        };
        return [
          [center('osc1.range'),center('osc2.range'),center('osc3.range')],
          [center('osc2.tune'),center('osc3.tune')],
          [center('osc1.shape'),center('osc2.shape'),center('osc3.shape')],
          [center('osc1.width'),center('osc2.width'),center('osc3.width')],
          [center('osc1.fm'),center('osc2.sync'),center('osc3.keyboard')],
        ];
      });
      for(const column of columns)expect(Math.max(...column)-Math.min(...column)).toBeLessThanOrEqual(.5);
      await expect(page.locator('.organic-oscillators [data-parameter="osc1.tune"]')).toHaveCount(0);
    }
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
  await expect(page.getByRole('switch',{name:'POWER',exact:true})).toHaveAttribute('aria-checked','true');
  const bank=page.getByRole('region',{name:'Oscillator bank',exact:true});
  const mode=bank.getByRole('switch',{name:'Strata light mode',exact:true});
  const width=bank.locator('[data-parameter="osc1.width"] input[type="range"]');
  const frameCount=async()=>Number((await page.getByTestId('frames').textContent()??'0').replaceAll(',',''));
  let previousFrame=await frameCount();await width.fill('.35');
  // Use an engine-echoed baseline, rather than the optimistic JS value before float32 round-trip.
  for(let snapshot=0;snapshot<2;snapshot++){await expect.poll(frameCount).toBeGreaterThan(previousFrame);previousFrame=await frameCount();}
  await deck(page,'MOD');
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
