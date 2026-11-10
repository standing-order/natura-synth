import { it, expect } from 'vitest';
import { tokens } from '../../web/src/generated/tokens';
function luminance(hex: string) {
  const rgb = [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16) / 255).map(v => v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4);
  return rgb[0] * 0.2126 + rgb[1] * 0.7152 + rgb[2] * 0.0722;
}
it('every panel text/background pairing exceeds 4.5:1 in all three themes', () => {
  for(const c of [tokens.color,...Object.values(tokens.themes).map(theme=>({...tokens.color,...theme}))]){
  for (const text of [c.text, c.muted, c.active, c.alert,c.mod,c.time]) for (const bg of [c.panel, c.raised,c.lcd]) {
    const a = luminance(text), b = luminance(bg);
    expect((Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05)).toBeGreaterThanOrEqual(4.5);
  }
  const text=luminance(c.text),wood=luminance(c.wood);
  expect((Math.max(text,wood)+.05)/(Math.min(text,wood)+.05)).toBeGreaterThanOrEqual(4.5);
  }
});
it('panel regions preserve the specified 1280 by 800 canvas and hit targets',()=>{
  const n=(v:string)=>parseFloat(v),l=tokens.layout;
  expect(n(l['top-height'])+n(l['transport-height'])+n(l['main-height'])+n(l['deck-height'])+n(l['keyboard-height'])).toBe(n(l['panel-height']));
  expect(['controllers','oscillators','mixer','modifiers','output'].reduce((sum,key)=>sum+n(l[(key+'-width') as keyof typeof l]),0)+2*n(l.cheek)).toBe(n(l['panel-width']));
  expect(n(tokens.size.hit)).toBeGreaterThanOrEqual(24);
});

it('the organic oscillator study keeps its text and stone pointer above 4.5:1',()=>{
  const contrast=(a:string,b:string)=>(Math.max(luminance(a),luminance(b))+.05)/(Math.min(luminance(a),luminance(b))+.05);
  for(const palette of [tokens.organic,tokens.rhizome,tokens.strata,tokens.strataLight]){
  const o={...tokens.organic,...palette};
  for(const text of [o.ink,o.muted,o.signal])for(const bg of [o.ground,o.surface,o['pod-light'],o.atmosphere])expect(contrast(text,bg)).toBeGreaterThanOrEqual(4.5);
  for(const stone of [o['stone-light'],o['stone-dark']])expect(contrast(o.ink,stone)).toBeGreaterThanOrEqual(4.5);
  expect(contrast(o['hc-ink'],o['hc-ground'])).toBeGreaterThanOrEqual(4.5);
  expect(contrast(o['hc-signal'],o['hc-ground'])).toBeGreaterThanOrEqual(4.5);
  }
});

import {visualFrameSlot} from '../../web/src/ui/geometry';
it('visual updates stay within 60 slots per second on high-refresh displays',()=>{
  for(const refresh of [60,120,144,240]){const slots=Array.from({length:refresh},(_,i)=>visualFrameSlot(i*1000/refresh+.001));expect(new Set(slots).size).toBe(60);}
  expect(new Set(Array.from({length:120},(_,i)=>visualFrameSlot(i*1000/120+.001,tokens.motion['telemetry-hz']))).size).toBe(tokens.motion['telemetry-hz']);
  expect(tokens.motion['visual-hz']).toBe(60);
  expect(tokens.motion['telemetry-hz']).toBeLessThanOrEqual(tokens.motion['visual-hz']);
  expect(visualFrameSlot(200)).toBe(12); // A late callback skips visual slots rather than replaying them.
});
