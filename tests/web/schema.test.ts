import { it, expect } from 'vitest';
import { readFileSync } from 'node:fs';
import { parameters } from '../../web/src/generated/parameters';
const documentation=JSON.parse(readFileSync('tests/fixtures/m9-documentation.json','utf8'));
const documented=(old:Record<string,unknown>)=>{const edit=documentation[old.id as string];if(!edit)return old;expect(old.description).toBe(edit.before.description);expect(old.tip).toBe(edit.before.tip);return {...old,...edit.after};};
const panelLabels=JSON.parse(readFileSync('tests/fixtures/m6-short-labels.json','utf8'));
const panelVersion=(old:Record<string,unknown>)=>{old=documented(old);const label=panelLabels[old.id as string];if(!label)return old;expect(old.shortName).toBe(label.before);return {...old,shortName:label.after};};
it('preserves every shipped M1 parameter ID range default and index',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m1-parameter-ids.json','utf8'));
  for(let index=0;index<previous.length;index++)for(const key of ['id','min','max','default'] as const)expect(parameters[index][key]).toEqual(previous[index][key]);
});

it("preserves every shipped M2 parameter ID range default and index",()=>{
  const previous=JSON.parse(readFileSync("tests/fixtures/m2-parameter-ids.json","utf8"));
  for(let index=0;index<previous.length;index++)for(const key of ["id","min","max","default"] as const)expect(parameters[index][key]).toEqual(previous[index][key]);
});

it('preserves M3 identities and makes the schema-5 configuration metadata transition explicit',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m3-parameter-ids.json','utf8'));
  const changed=['clock.tempo','clock.numerator','clock.denominator','midi.mpe','midi.members','midi.uppermembers'];
  for(let index=0;index<previous.length;index++){
    for(const key of ['id','min','max','default','name','shortName'] as const)expect(parameters[index][key]).toEqual(panelVersion(previous[index])[key]);
    expect(parameters[index].learnable).toBe(previous[index].automatable);
    expect(parameters[index].automatable).toBe(changed.includes(previous[index].id)?false:previous[index].automatable);
  }
});

it('preserves M4 non-prose fields and applies only declared label and documentation transitions',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m4-parameter-ids.json','utf8'));
  for(let index=0;index<previous.length;index++){const current={...parameters[index],mutation:previous[index].mutation};expect(current).toEqual(panelVersion(previous[index]));}
  expect(parameters[previous.length].id).toBe('fx.bypass');
});

it('schema 7 changes only declared panel labels, retaining full names and sound metadata',()=>{
  const current=JSON.parse(readFileSync('params/parameters.json','utf8'));expect(current.schemaVersion).toBe(8);
  for(const [id,label] of Object.entries(panelLabels) as [string,{before:string;after:string}][]){const p=parameters.find(p=>p.id===id)!;expect(p.shortName).toBe(label.after);expect(p.shortName.length).toBeLessThanOrEqual(8);expect(label.before).not.toBe(label.after);}
});

it('schema 8 preserves all shipped sound identities and explicitly adds genetics metadata and Evolve',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m7-parameter-ids.json','utf8'));
  for(let i=0;i<previous.length;i++){const current={...parameters[i],mutation:previous[i].mutation};expect(current).toEqual(documented(previous[i]));expect(parameters[i].mutation.enabled).toBe(previous[i].id.match(/^osc[123]\.range$/)?true:previous[i].mutation.enabled);}
  expect(parameters.length).toBe(230);expect(parameters[228].id).toBe('selection.evolve');expect(parameters[229].id).toBe('selection.gain');
});

it('M9 replaces only the explicitly reviewed descriptions and tips',()=>{expect(Object.keys(documentation)).toHaveLength(148);for(const [id,edit] of Object.entries(documentation) as [string,{after:{description:string;tip:string}}][]){const p=parameters.find(p=>p.id===id)!;expect(p.description).toBe(edit.after.description);expect(p.tip).toBe(edit.after.tip);expect(p.description.length).toBeGreaterThan(30);}});
