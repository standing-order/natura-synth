import {expect,it} from 'vitest';
import presets from '../../web/public/presets/index.json';
import {baseCode,decode,evolved,forms,identity,inherit,pair,settled} from '../../web/src/ui/abyss/identity';

const traits=['span','curl','frill','branch'] as const;
const left=presets[0];
const right=presets.find(p=>decode(identity(p)).form!==decode(identity(left)).form)!;
const copy={id:'my-copy',name:'Afterglow',category:'User'};

function expectPortrait(code:string) {
  // Read it back under a different name and ID so a fallback can't mask data loss.
  expect(identity({...copy,organism:code})).toBe(code);
  const portrait=decode(code);
  expect(forms).toContain(portrait.form);
  expect(portrait.seed>>>0).toBe(portrait.seed);
  for(const key of traits){
    expect(portrait[key]).toBeGreaterThanOrEqual(0);
    expect(portrait[key]).toBeLessThanOrEqual(1);
  }
  for(const color of Object.values(portrait.ink))expect(color).toMatch(/^#[0-9a-f]{6}$/i);
  return portrait;
}

it('gives all 64 factory sounds distinct, repeatable portraits without depending on display names',()=>{
  const codes=presets.map(identity);
  expect(presets).toHaveLength(64);
  expect(new Set(codes).size).toBe(presets.length);
  presets.forEach((p,i)=>{
    expectPortrait(codes[i]);
    expect(identity({...p,name:'Renamed'})).toBe(codes[i]);
  });
});

it('falls back to the sound identity for malformed or unknown portrait records, including damaged parents',()=>{
  const single=identity(left),trio=evolved(copy,left,right);
  const brokenForm=(code:string,i:number)=>code.slice(0,i)+'ff'+code.slice(i+2);
  const invalid=[single.slice(0,-1),single+'0','99'+single.slice(2),single.slice(0,-1)+'g',
    brokenForm(single,2),trio.slice(0,-2),brokenForm(trio,single.length),brokenForm(trio,2*single.length-2)];
  for(const organism of invalid)expect(identity({...copy,organism})).toBe(identity(copy));
  expectPortrait(identity({...copy,category:'__proto__'}));
});

it('preserves the original and both captured organisms and interpolates their features during Evolve',()=>{
  const code=evolved(copy,left,right);
  const saved=JSON.parse(JSON.stringify({...copy,organism:code}));
  expect(identity(saved)).toBe(code);
  expect(baseCode(code)).toBe(identity(copy));
  expect(pair(code)).toEqual([identity(left),identity(right)]);
  expect(settled(code,0)).toBe(identity(left));
  expect(settled(code,1)).toBe(identity(right));
  const mid=settled(code,.5);
  expect(pair(mid)).toBeUndefined();
  expect(settled(mid,.9)).toBe(mid);
  const a=decode(identity(left)),b=decode(identity(right)),child=expectPortrait(mid);
  for(const key of traits)expect(Math.abs(child[key]-(a[key]+b[key])/2)).toBeLessThanOrEqual(1/255);
});

it('breeds eight distinct siblings with recognizable shapes and pigment from both parents',()=>{
  const a=decode(identity(left)),b=decode(identity(right));
  const litter=()=>Array.from({length:8},(_,i)=>inherit('offspring-'+i,left,right,.5,i));
  const codes=litter();
  expect(litter()).toEqual(codes);
  expect(new Set(codes).size).toBe(8);
  const children=codes.map(expectPortrait);
  expect(new Set(children.map(o=>o.form))).toEqual(new Set([a.form,b.form]));
  for(const child of children){
    expect(child.ink).not.toEqual(a.ink);
    expect(child.ink).not.toEqual(b.ink);
  }
  const kept={...copy,organism:codes[0]};
  expect(decode(inherit('next',kept,undefined,.5,0)).form).toBe(children[0].form);
});

it('mutates within the same family and scales visible variation with Amount',()=>{
  const original=identity(left),parent=decode(original);
  const mutation=(amount:number)=>inherit('variation',left,undefined,amount,0);
  const drift=(code:string)=>{
    const child=expectPortrait(code);
    expect(child.form).toBe(parent.form);
    return traits.reduce((sum,k)=>sum+Math.abs(child[k]-parent[k]),0);
  };
  expect(mutation(.1)).not.toBe(original);
  expect(drift(mutation(1))).toBeGreaterThan(drift(mutation(.1)));
  expect(identity(left)).toBe(original);
});
