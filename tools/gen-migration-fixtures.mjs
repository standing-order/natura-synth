import {readFileSync,mkdirSync,writeFileSync} from 'node:fs';
const base=JSON.parse(readFileSync('web/public/presets/factory-00.natura','utf8'));
const snapshots=Object.fromEntries(['m1','m2','m3','m4','m7'].map(name=>[name,JSON.parse(readFileSync(`tests/fixtures/${name}-parameter-ids.json`,'utf8')).map(p=>p.id)]));
const versions={1:['test.frequency','master.volume','test.enabled'],2:snapshots.m1,3:snapshots.m2,4:snapshots.m3,5:snapshots.m3,6:snapshots.m7,7:snapshots.m7,8:Object.keys(base.parameters)};
mkdirSync('tests/fixtures/documents',{recursive:true});
for(const [version,ids] of Object.entries(versions)){
  const fixture=structuredClone(base);fixture.parameterSchemaVersion=Number(version);fixture.metadata.name=`Parameter migration ${version}`;fixture.parameters=Object.fromEntries(ids.map(id=>[id,base.parameters[id]]));fixture.modMatrix.routes=fixture.modMatrix.routes.map(()=>[0,'',0,0]);fixture.modMatrix.macros=fixture.modMatrix.macros.map(m=>m.map(()=>['',0,1,0]));
  writeFileSync(`tests/fixtures/documents/parameters-v${version}.natura`,JSON.stringify(fixture)+'\n');
  if(version==='1'){fixture.schemaVersion=0;fixture.values=Object.fromEntries(Object.entries(fixture.parameters).map(([id,p])=>[id,p.value]));delete fixture.parameters;writeFileSync('tests/fixtures/documents/document-v0.natura',JSON.stringify(fixture)+'\n');}
}
