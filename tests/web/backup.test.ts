import {it,expect} from 'vitest';
import {mkdtempSync,writeFileSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {execFileSync} from 'node:child_process';
import {zip,unzip} from '../../web/src/store/backup';
it('exports Unicode library files that a standard ZIP reader extracts and verifies',async()=>{
  const files=[{name:'sound.natura',text:'{"name":"Earth 🌱"}'},{name:'annotations.json',text:'{}'}],bytes=new Uint8Array(await zip(files).arrayBuffer());expect(unzip(bytes)).toEqual(files);const directory=mkdtempSync(join(tmpdir(),'natura-backup-'));try{const path=join(directory,'library.zip');writeFileSync(path,bytes);const result=execFileSync('python3',['-c','import zipfile,json,sys; z=zipfile.ZipFile(sys.argv[1]); assert z.testzip() is None; print(json.dumps({n:z.read(n).decode("utf-8") for n in z.namelist()}))',path],{encoding:'utf8'});expect(JSON.parse(result)).toEqual(Object.fromEntries(files.map(file=>[file.name,file.text])));}finally{rmSync(directory,{recursive:true,force:true});}
});
it('rejects corrupted data unsafe paths and a truncated or inconsistent directory',async()=>{
  const bytes=new Uint8Array(await zip([{name:'sound.natura',text:'original'}]).arrayBuffer());const corrupt=bytes.slice();corrupt[42]^=1;expect(()=>unzip(corrupt)).toThrow(/checksum/);expect(()=>unzip(bytes.subarray(0,bytes.length-1))).toThrow();const directory=bytes.slice();new DataView(directory.buffer).setUint32(directory.length-6,123,true);expect(()=>unzip(directory)).toThrow(/end record/);expect(()=>zip([{name:'../sound.natura',text:'bad'}]).arrayBuffer()).not.toThrow();const unsafe=new Uint8Array(await zip([{name:'../sound.natura',text:'bad'}]).arrayBuffer());expect(()=>unzip(unsafe)).toThrow(/unsafe/);
});
