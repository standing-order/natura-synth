import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {resolve,extname,relative} from 'node:path';
// Independent same-origin release server to exercise a real worker update and failed install.
export async function releaseServer(){
 let revision=0,corrupt=false;const root=resolve('web/dist');
 const server=createServer(async(req,res)=>{try{
  const url=new URL(req.url??'/','http://127.0.0.1'),path=resolve(root,'.'+decodeURIComponent(url.pathname.endsWith('/')?url.pathname+'index.html':url.pathname));
  if(relative(root,path).startsWith('..')){res.writeHead(403).end();return;}
  let bytes=await readFile(path);if(url.pathname==='/sw.js'){
   let worker=bytes.toString().replace(/natura-offline-/,'natura-offline-test'+revision+'-');if(corrupt)worker=worker.replace(/"sha256":"[0-9a-f]{64}"/,'"sha256":"'+('0'.repeat(64))+'"');bytes=Buffer.from(worker);
  }
  const mime:Record<string,string>={'.html':'text/html','.js':'text/javascript','.json':'application/json','.wasm':'application/wasm','.css':'text/css','.svg':'image/svg+xml','.woff2':'font/woff2','.woff':'font/woff','.png':'image/png','.pdf':'application/pdf','.webmanifest':'application/manifest+json'};
  res.writeHead(200,{'Content-Type':mime[extname(path)]??'application/octet-stream','Cache-Control':'no-cache','Cross-Origin-Opener-Policy':'same-origin','Cross-Origin-Embedder-Policy':'require-corp'});res.end(bytes);
 }catch{res.writeHead(404).end();}});
 await new Promise<void>((done,error)=>{server.once('error',error);server.listen(0,'127.0.0.1',done);});
 const address=server.address();if(!address||typeof address==='string')throw Error('Missing test port');
 return {url:'http://127.0.0.1:'+address.port,next(){revision++;},corrupt(){corrupt=true;},async close(){server.closeAllConnections();await new Promise<void>(done=>server.close(()=>done()));}};
}
