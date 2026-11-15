/* Generated manifest is an allowlist. No API, authentication or external responses enter the cache. */
const manifest=__OFFLINE_MANIFEST__;
const name=manifest.cacheName;
const homeFile='/index.html';
const hex=bytes=>Array.from(new Uint8Array(bytes),n=>n.toString(16).padStart(2,'0')).join('');
async function cacheEntry(cache,path,response){
  if(path===homeFile)await cache.put('/',response.clone());
  await cache.put(path,response);
}
self.addEventListener('install',event=>event.waitUntil((async()=>{
  const cache=await caches.open(name);
  try{
    // Let browsers that support static routes read the verified home page while
    // the outgoing worker is shutting down. Other requests use the fetch handler.
    if(typeof event.addRoutes==='function'&&typeof URLPattern==='function'){
      await event.addRoutes({
        condition:{urlPattern:new URLPattern({baseURL:self.location.origin,pathname:'/',search:''}),requestMethod:'GET',requestMode:'navigate'},
        source:{cacheName:name},
      });
    }
    // Four bounded download lanes; installation is atomic from the client's perspective.
    let next=0;
    await Promise.all(Array.from({length:4},async()=>{while(next<manifest.entries.length){const entry=manifest.entries[next++],response=await fetch(entry.url,{cache:'reload',credentials:'same-origin',redirect:'error'});if(!response.ok||response.type==='opaque'||response.redirected)throw Error('Offline file unavailable');const bytes=await response.clone().arrayBuffer();if(bytes.byteLength!==entry.bytes||hex(await crypto.subtle.digest('SHA-256',bytes))!==entry.sha256)throw Error('Offline file differs from release');await cacheEntry(cache,entry.url,response);}}));
  }catch(error){await caches.delete(name);throw error;}
  // Do not skipWaiting: an update cannot replace an instrument during playback.
})()));
self.addEventListener('activate',event=>event.waitUntil((async()=>{
  for(const key of await caches.keys())if(key.startsWith('natura-offline-')&&key!==name)await caches.delete(key);
  await self.clients.claim();
})()));
function resourcePath(request){const url=new URL(request.url);if(url.origin!==self.location.origin||request.method!=='GET')return null;
  let path=url.pathname;if(path==='/')path=homeFile;else if(path.endsWith('/'))path+='index.html';
  // Worker job identity parameters carry no content. All other query forms use the same release file.
  return manifest.entries.some(entry=>entry.url===path)?path:null;
}
self.addEventListener('fetch',event=>{const path=resourcePath(event.request);if(!path)return;event.respondWith((async()=>{const cache=await caches.open(name),response=await cache.match(path);return response??fetch(event.request);})());});
self.addEventListener('message',event=>{if(!['VERIFY_OFFLINE','REPAIR_OFFLINE'].includes(event.data?.type)||!event.ports[0])return;event.waitUntil((async()=>{
  const cache=await caches.open(name);let ready=true,bytes=0;
  for(const entry of manifest.entries){
    let present=!!(await cache.match(entry.url));
    if(present&&entry.url===homeFile)present=!!(await cache.match('/'));
    if(!present&&event.data.type==='REPAIR_OFFLINE'){
      try{
        const fresh=await fetch(entry.url,{cache:'reload',credentials:'same-origin',redirect:'error'});
        const data=await fresh.clone().arrayBuffer();
        if(fresh.ok&&!fresh.redirected&&fresh.type!=='opaque'&&data.byteLength===entry.bytes&&hex(await crypto.subtle.digest('SHA-256',data))===entry.sha256){
          await cacheEntry(cache,entry.url,fresh);
          present=true;
        }
      }catch{/* Keep incomplete; never report a network failure as offline readiness. */}
    }
    if(!present){ready=false;break;}
    bytes+=entry.bytes;
  }
  event.ports[0].postMessage({ready,bytes,version:manifest.version});
})());});
