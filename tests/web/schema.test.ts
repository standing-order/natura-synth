import { it, expect } from 'vitest';
import { readFileSync } from 'node:fs';
import { parameters } from '../../web/src/generated/parameters';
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
    for(const key of ['id','min','max','default','name','shortName'] as const)expect(parameters[index][key]).toEqual(previous[index][key]);
    expect(parameters[index].learnable).toBe(previous[index].automatable);
    expect(parameters[index].automatable).toBe(changed.includes(previous[index].id)?false:previous[index].automatable);
  }
});

it('preserves every shipped M4 parameter field and appends FX identities',()=>{
  const previous=JSON.parse(readFileSync('tests/fixtures/m4-parameter-ids.json','utf8'));
  for(let index=0;index<previous.length;index++)expect(parameters[index]).toEqual(previous[index]);
  expect(parameters.length).toBe(228);expect(parameters[previous.length].id).toBe('fx.bypass');
});
