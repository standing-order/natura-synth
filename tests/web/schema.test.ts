import { it, expect } from 'vitest';
import { readFileSync } from 'node:fs';
import { parameters } from '../../web/src/generated/parameters';
const panelLabels=JSON.parse(readFileSync('tests/fixtures/m6-short-labels.json','utf8'));
const panelVersion=(old:Record<string,unknown>)=>{const label=panelLabels[old.id as string];if(!label)return old;expect(old.shortName).toBe(label.before);return {...old,shortName:label.after};};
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

it('preserves M4 fields except the explicit schema-7 short-label transition and appends FX identities',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m4-parameter-ids.json','utf8'));
  for(let index=0;index<previous.length;index++)expect(parameters[index]).toEqual(panelVersion(previous[index]));
  expect(parameters.length).toBe(228);expect(parameters[previous.length].id).toBe('fx.bypass');
});

it('schema 7 changes only declared panel labels, retaining full names and sound metadata',()=>{
  const current=JSON.parse(readFileSync('params/parameters.json','utf8'));expect(current.schemaVersion).toBe(7);
  for(const [id,label] of Object.entries(panelLabels) as [string,{before:string;after:string}][]){const p=parameters.find(p=>p.id===id)!;expect(p.shortName).toBe(label.after);expect(p.shortName.length).toBeLessThanOrEqual(8);expect(label.before).not.toBe(label.after);}
});
