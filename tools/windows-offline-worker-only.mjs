import {chromium} from '@playwright/test';
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {resolve, extname} from 'node:path';

const root = resolve('web/dist');
const worker = await readFile(resolve(root,'sw.js'), 'utf8');
const mime = {'.html':'text/html','.js':'text/javascript','.json':'application/json','.wasm':'application/wasm',
  '.css':'text/css','.svg':'image/svg+xml','.woff2':'font/woff2','.woff':'font/woff','.png':'image/png','.pdf':'application/pdf'};
for (const channel of ['chrome','msedge']) {
  const browser = await chromium.launch({channel,args:['--mute-audio']});
  try {
    for (const pauseMs of [0,0,1500]) {
      let revision = 0;
      const server = createServer(async (req,res) => {
        const url = new URL(req.url, 'http://127.0.0.1');
        const path = url.pathname === '/' ? '/index.html' : url.pathname;
        try {
          const body = path === '/sw.js' ? worker.replace('natura-offline-','natura-offline-test'+revision+'-')
            : path === '/probe-client.html' ? '<h1>Offline worker probe</h1>' : await readFile(resolve(root,'.'+path));
          res.writeHead(200, {'Content-Type':mime[extname(path)] ?? 'application/octet-stream',
            'Cache-Control':'no-cache','Cross-Origin-Opener-Policy':'same-origin','Cross-Origin-Embedder-Policy':'require-corp'});
          res.end(body);
        } catch {res.writeHead(404).end();}
      });
      await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
      const origin = 'http://127.0.0.1:'+server.address().port;
      const context = await browser.newContext();
      await context.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
      const outcome = {channel,version:browser.version(),pauseMs};
      try {
        const page=await context.newPage();
        await page.goto(origin+'/probe-client.html');
        await page.evaluate(()=>navigator.serviceWorker.register('/sw.js',{updateViaCache:'none'}).then(()=>true));
        await page.waitForFunction(()=>navigator.serviceWorker.controller?.state==='activated');
        revision=1;
        await page.evaluate(async()=>{await (await navigator.serviceWorker.getRegistration()).update();});
        await page.waitForFunction(async()=>!!(await navigator.serviceWorker.getRegistration())?.waiting);
        await page.close();
        const closedAt = Date.now();
        if (pauseMs) await new Promise(resolve=>setTimeout(resolve,pauseMs));
        const reopened = await context.newPage();
        outcome.reopenedAfterMs = Date.now()-closedAt;
        await reopened.goto(origin,{timeout:12000});
        await reopened.getByRole('switch',{name:'POWER',exact:true}).waitFor({timeout:5000});
        outcome.worker = await reopened.evaluate(async()=>{
          const registration = await navigator.serviceWorker.getRegistration();
          return {active:registration?.active?.state, waiting:registration?.waiting?.state, caches:await caches.keys()};
        });
      } catch (error) {
        outcome.error = String(error).split('\n')[0];
      } finally {
        await context.close();
        server.closeAllConnections();
        await new Promise(resolve=>server.close(resolve));
        console.log(JSON.stringify(outcome));
      }
    }
  } finally {
    await browser.close();
  }
}
