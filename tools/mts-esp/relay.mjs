// Optional local tuning transport. No audio, plugin hosting or installation.
import http from 'node:http';
import {randomBytes,timingSafeEqual} from 'node:crypto';
import {spawn} from 'node:child_process';
import {fileURLToPath,pathToFileURL} from 'node:url';
import {resolve} from 'node:path';

export function validateSnapshot(value){
  if(!value||value.schema!==1||typeof value.master!=='boolean'||typeof value.libraryUpdate!=='boolean'||typeof value.name!=='string'||value.name.length>255||!Array.isArray(value.values)||value.values.length!==(value.master?4352:0))throw Error('Invalid native tuning snapshot.');
  for(let i=0;i<value.values.length;i+=2){const f=value.values[i],mapped=value.values[i+1];if(!Number.isFinite(f)||f<0||f>1000000||(mapped!==0&&mapped!==1)||(mapped&&f===0))throw Error('Invalid native tuning value.');}
  return value;
}
export function createRelay({origin,token,snapshot}){
  const url=new URL(origin);
  if(url.origin!==origin||(url.protocol!=='https:'&&!(url.protocol==='http:'&&['127.0.0.1','localhost'].includes(url.hostname))))throw Error('Choose the exact HTTPS synth origin, or a local development origin.');
  if(!/^[A-Za-z0-9_-]{43}$/.test(token))throw Error('Pairing key must contain 256 random bits.');
  const expected=Buffer.from(`Bearer ${token}`);
  const server=http.createServer({maxHeaderSize:4096},(req,res)=>{
    res.setHeader('Cache-Control','no-store');res.setHeader('X-Content-Type-Options','nosniff');
    // A browser must supply the exact paired origin. Host validation also
    // prevents DNS rebinding to the loopback service. Never reflect origins.
    if(req.headers.host!==`127.0.0.1:${server.address().port}`||req.headers.origin!==origin){res.writeHead(403);res.end();return;}
    res.setHeader('Access-Control-Allow-Origin',origin);res.setHeader('Vary','Origin');
    if(req.url!=='/v1/tuning'){res.writeHead(404);res.end();return;}
    if(req.method==='OPTIONS'){
      if(req.headers['access-control-request-method']!=='GET'||req.headers['access-control-request-headers']?.toLowerCase()!=='authorization'){res.writeHead(403);res.end();return;}
      res.setHeader('Access-Control-Allow-Methods','GET');res.setHeader('Access-Control-Allow-Headers','Authorization');res.setHeader('Access-Control-Allow-Private-Network','true');res.setHeader('Access-Control-Max-Age','0');res.writeHead(204);res.end();return;
    }
    const actual=Buffer.from(req.headers.authorization??'');
    if(req.method!=='GET'||actual.length!==expected.length||!timingSafeEqual(actual,expected)){res.writeHead(403);res.end();return;}
    const current=snapshot();if(!current){res.writeHead(503);res.end();return;}
    res.setHeader('Content-Type','application/json');res.setHeader('Cross-Origin-Resource-Policy','cross-origin');res.end(JSON.stringify(current));
  });
  server.requestTimeout=2000;server.headersTimeout=2000;server.keepAliveTimeout=1000;server.maxConnections=8;
  return server;
}
async function main(){
  const args=process.argv.slice(2);if(args.length!==2||args[0]!=='--origin')throw Error('Usage: node tools/mts-esp/relay.mjs --origin https://your-synth-preview.vercel.app');
  const origin=args[1],token=randomBytes(32).toString('base64url');let current,updated=0,buffer='';
  const binary=fileURLToPath(new URL(`../../build/native/natura-mts-esp${process.platform==='win32'?'.exe':''}`,import.meta.url));
  const server=createRelay({origin,token,snapshot:()=>Date.now()-updated<1500?current:undefined});
  const child=spawn(binary,[],{stdio:['ignore','pipe','inherit'],windowsHide:true});
  child.stdout.setEncoding('utf8');child.stdout.on('data',chunk=>{
    buffer+=chunk;if(buffer.length>524288){child.kill();return;}
    let at;while((at=buffer.indexOf('\n'))>=0){const line=buffer.slice(0,at);buffer=buffer.slice(at+1);try{current=validateSnapshot(JSON.parse(line));updated=Date.now();}catch{current=undefined;}}
  });
  const close=()=>{server.close();child.kill();};process.once('SIGINT',close);process.once('SIGTERM',close);
  child.once('error',()=>{console.error('Build the native tuning relay first. See docs/MTS_ESP.md.');close();process.exitCode=1;});
  child.once('exit',()=>{current=undefined;server.close();});
  await new Promise((resolve,reject)=>{server.once('error',reject);server.listen(32179,'127.0.0.1',resolve);}).catch(error=>{child.kill();throw error;});
  console.log(`Natura tuning relay paired only with ${origin}\nPaste this temporary key into TUNE → MTS-ESP: ${token}\nKeep this terminal open. Ctrl-C stops the relay. The key is never saved.`);
}
if(process.argv[1]&&import.meta.url===pathToFileURL(resolve(process.argv[1])).href)main().catch(error=>{console.error(error.message);process.exitCode=1;});
