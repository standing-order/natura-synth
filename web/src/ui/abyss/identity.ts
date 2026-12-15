// Presentation only. No settings, sample values or RNG state are written to the engine.
import {tokens} from '../../generated/tokens';
import type {SoundMetadata} from '../../store/library';

export const forms=['medusa','ray','ribbon','bloom','nautilus','shoal','prism'] as const;
export type Form=typeof forms[number];
type Ink=Record<'ground'|'white'|'violet'|'ice'|'lilac'|'flare',string>;
export interface Organism {form:Form;seed:number;span:number;curl:number;frill:number;branch:number;ink:Ink}
type Sound=Pick<SoundMetadata,'id'|'category'|'name'|'organism'>;
const t=tokens.abyss;
function ink(violet:string,ice:string,lilac:string,flare:string):Ink {
  return {ground:t.ground,white:t.white,violet,ice,lilac,flare};
}
const inks=[
  ink(t.violet,t.ice,t.lilac,t.flare),ink(t.copper,t.amber,t.pearl,t.coral),
  ink(t.blue,t.ice,t.frost,t.orchid),ink(t.orchid,t.flare,t.rose,t.ice),
  ink(t.lagoon,t.citrine,t.foam,t.frost),ink(t.coral,t.flare,t.rose,t.amber),
  ink(t.kelp,t.ice,t.foam,t.amber),ink(t.blue,t.glow,t.lilac,t.flare),
  ink(t.violet,t.rose,t.lilac,t.amber),ink(t.lagoon,t.frost,t.ice,t.coral),
];
const families:Record<string,Form>={
  Bass:'ray',Lead:'ribbon',Pad:'medusa',Keys:'nautilus',Pluck:'bloom',Brass:'nautilus',
  Strings:'ribbon',Sequence:'shoal',Percussion:'prism',FX:'bloom',Drone:'ray'
};
export function hash(text:string){
  let code=2166136261;
  for(let i=0;i<text.length;i++)code=Math.imul(code^text.charCodeAt(i),16777619);
  return (code^(code>>>16))>>>0;
}
export function generator(seed:number){
  return ()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296;};
}
const bound=(v:number)=>Math.max(0,Math.min(1,v));
const byte=(v:number)=>Math.round(v).toString(16).padStart(2,'0');
const mix=(a:number,b:number,k:number)=>a+(b-a)*k;
function color(a:string,b:string,k:number){
  return '#'+[1,3,5].map(i=>byte(mix(parseInt(a.slice(i,i+2),16),parseInt(b.slice(i,i+2),16),k))).join('');
}
// The prefix distinguishes a single portrait (01) from base + captured A/B (02).
// Each 21-byte record stores form, seed, four continuous features and four RGB inks.
function pack(o:Organism){
  return byte(forms.indexOf(o.form))+o.seed.toString(16).padStart(8,'0')+
    [o.span,o.curl,o.frill,o.branch].map(v=>byte(bound(v)*255)).join('')+
    [o.ink.violet,o.ink.ice,o.ink.lilac,o.ink.flare].map(c=>c.slice(1).toLowerCase()).join('');
}
function unpack(s:string):Organism{
  const v=(i:number)=>parseInt(s.slice(i,i+2),16)/255;
  const c=(i:number)=>'#'+s.slice(i,i+6);
  return {form:forms[parseInt(s.slice(0,2),16)],seed:parseInt(s.slice(2,10),16),
    span:v(10),curl:v(12),frill:v(14),branch:v(16),ink:ink(c(18),c(24),c(30),c(36))};
}
function valid(s:string){
  return ((s.length===44&&s.startsWith('01'))||(s.length===128&&s.startsWith('02'))) &&
    /^[a-f0-9]+$/.test(s)&&[2,44,86].every(i=>s.length<=i||parseInt(s.slice(i,i+2),16)<forms.length);
}
export function identity(meta:Sound):string{
  if(meta.organism&&valid(meta.organism))return meta.organism;
  const key=meta.id||'basic/'+meta.name;
  // Keep Night Pollinator's original silhouette for the first audition.
  if(key==='factory-47')return '01'+pack({form:'medusa',seed:3168,span:.5,curl:.5,frill:.5,branch:.5,ink:inks[0]});
  const seed=hash(key),rand=generator(seed);
  const number=/^factory-\d{2}$/.test(key)?Number(key.slice(8)):seed;
  const species=meta.id&&Object.hasOwn(families,meta.category)?families[meta.category]:forms[seed%forms.length];
  return '01'+pack({form:species,seed,ink:inks[(number*3+1)%inks.length],
    span:rand(),curl:rand(),frill:rand(),branch:rand()});
}
export const baseCode=(code:string)=>'01'+code.slice(2,44);
export const decode=(code:string)=>unpack(code.slice(2,44));
export const pair=(code:string)=>code.length===128?['01'+code.slice(44,86),'01'+code.slice(86)]:undefined;
export function evolved(base:Sound,a:Sound,b:Sound){
  return '02'+[base,a,b].map(m=>identity(m).slice(2,44)).join('');
}
function cross(a:Organism,b:Organism,k:number):Organism{
  const {form,seed}=k<.5?a:b;
  return {form,seed,span:mix(a.span,b.span,k),curl:mix(a.curl,b.curl,k),frill:mix(a.frill,b.frill,k),branch:mix(a.branch,b.branch,k),
    ink:ink(color(a.ink.violet,b.ink.violet,k),color(a.ink.ice,b.ink.ice,k),color(a.ink.lilac,b.ink.lilac,k),color(a.ink.flare,b.ink.flare,k))};
}
export function settled(code:string,k:number){
  const ends=pair(code);
  return ends?'01'+pack(cross(decode(ends[0]),decode(ends[1]),bound(k))):code;
}
// Variation is visual, keyed by the new document's own id. Breeding swaps
// silhouette and light independently, so even siblings with one shape can differ.
export function inherit(id:string,left:Sound,right:Sound|undefined,amount:number,number:number){
  const seed=hash(id),rand=generator(seed);
  const a=decode(identity(left)),b=right?decode(identity(right)):a;
  const shape=right&&number%2?b:a;
  const k=right ? .16+rand()*.68:0;
  const o=cross(a,b,k);
  o.form=shape.form;o.seed=seed;
  const strength=right ? .13:.07+.48*bound(amount);
  const drift=(x:number)=>bound(x+(rand()-.5)*2*strength);
  o.span=drift(o.span);o.curl=drift(o.curl);o.branch=drift(o.branch);o.frill=drift(o.frill);
  if(right){
    const accent=number%2?a.ink:b.ink;
    o.ink.ice=color(accent.ice,shape.ink.flare,rand()*.5);
    o.ink.flare=shape.ink.flare;
    o.ink.violet=color(shape.ink.violet,accent.violet,.08+rand()*.75);
  }else{
    const pigment=inks[seed%inks.length];
    o.ink.ice=color(o.ink.ice,pigment.flare,strength);
    o.ink.violet=color(o.ink.violet,pigment.violet,strength);
  }
  return '01'+pack(o);
}
