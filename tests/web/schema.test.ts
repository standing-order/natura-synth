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
