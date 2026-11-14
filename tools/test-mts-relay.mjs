import {test} from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {randomBytes} from 'node:crypto';
import {createRelay,validateSnapshot} from './mts-esp/relay.mjs';
import http from 'node:http';
test('official native client reads isolated global and all 16 channel tables',()=>{
 const packet=validateSnapshot(JSON.parse(execFileSync('build/native/natura-mts-test-client',['--once'],{encoding:'utf8'})));
 assert.equal(packet.master,true);assert.equal(packet.libraryUpdate,false);assert.equal(packet.name,'Natura isolated test master');
 assert.equal(packet.values[69*2],432);assert.equal(packet.values[60*2+1],0);
 for(let c=0;c<16;c++){assert.equal(packet.values[((c+1)*128+69)*2],444+c);assert.equal(packet.values[((c+1)*128)*2],(444+c)*2**(-69/12));assert.equal(packet.values[((c+1)*128+61)*2+1],c===1?0:1);}
});
test('read-only relay enforces host, exact origin, key and preflight',async()=>{
 const origin='https://natura.example',token=randomBytes(32).toString('base64url');let snapshot={schema:1,master:false,name:'',libraryUpdate:false,values:[]};
 const server=createRelay({origin,token,snapshot:()=>snapshot});await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));const port=server.address().port;
 const request=(headers={},method='GET',path='/v1/tuning')=>new Promise((resolve,reject)=>{const req=http.request({host:'127.0.0.1',port,path,method,headers:{Origin:origin,Authorization:`Bearer ${token}`,...headers}},res=>{let text='';res.on('data',c=>text+=c);res.on('end',()=>resolve({status:res.statusCode,headers:res.headers,text}));});req.on('error',reject);req.end();});
 try {
  let r=await request();assert.equal(r.status,200);assert.deepEqual(JSON.parse(r.text),snapshot);assert.equal(r.headers['cache-control'],'no-store');assert.equal(r.headers['access-control-allow-origin'],origin);
  for(const headers of [{Origin:'https://attacker.example'},{Origin:'null'},{Origin:''},{Host:`evil.example:${port}`},{Authorization:''},{Authorization:`Bearer ${'x'.repeat(43)}`}])assert.equal((await request(headers)).status,403);
  assert.equal((await request({},'POST')).status,403);assert.equal((await request({},'GET','/admin')).status,404);
  r=await request({'Access-Control-Request-Method':'GET','Access-Control-Request-Headers':'authorization'},'OPTIONS');assert.equal(r.status,204);assert.equal(r.headers['access-control-allow-private-network'],'true');
  assert.equal((await request({'Access-Control-Request-Method':'POST','Access-Control-Request-Headers':'authorization'},'OPTIONS')).status,403);
  snapshot=undefined;assert.equal((await request()).status,503);
 }finally{await new Promise(resolve=>server.close(resolve));}
});
test('invalid origin and malformed snapshots are rejected',()=>{
 assert.throws(()=>createRelay({origin:'http://remote.example',token:'x'.repeat(43),snapshot:()=>null}));
 for(const packet of [{schema:1,master:true,name:'',libraryUpdate:false,values:[]},{schema:1,master:false,name:'x'.repeat(256),libraryUpdate:false,values:[]}])assert.throws(()=>validateSnapshot(packet));
});
