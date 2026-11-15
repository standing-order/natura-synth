import {chromium} from '@playwright/test';
import {createServer} from 'node:http';

for (const channel of ['chrome','msedge']) {
  const browser = await chromium.launch({channel,args:['--mute-audio']});
  try {
    for (const pauseMs of [0,0,1500]) {
      let release = 0;
      const server = createServer((req,res) => {
        res.setHeader('Cache-Control','no-store');
        if (req.url === '/sw.js') {
          res.setHeader('Content-Type','text/javascript');
          res.end(`self.addEventListener('activate',e=>e.waitUntil(self.clients.claim()));
            self.addEventListener('fetch',e=>{
              if (e.request.mode==='navigate') e.respondWith(new Response('<h1>Release ${release}</h1>',{headers:{'Content-Type':'text/html'}}));
            });`);
          return;
        }
        res.setHeader('Content-Type','text/html');
        res.end('<h1>Network</h1>');
      });
      await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
      const origin = 'http://127.0.0.1:'+server.address().port;
      const context = await browser.newContext();
      const outcome = {channel,version:browser.version(),pauseMs};
      try {
        const page=await context.newPage();
        await page.goto(origin);
        await page.evaluate(()=>navigator.serviceWorker.register('/sw.js').then(()=>true));
        await page.waitForFunction(()=>navigator.serviceWorker.controller?.state==='activated');
        release=1;
        await page.evaluate(async()=>{await (await navigator.serviceWorker.getRegistration()).update();});
        await page.waitForFunction(async()=>!!(await navigator.serviceWorker.getRegistration())?.waiting);
        await page.close();
        const closedAt = Date.now();
        if (pauseMs) await new Promise(resolve=>setTimeout(resolve,pauseMs));
        const reopened = await context.newPage();
        outcome.reopenedAfterMs = Date.now()-closedAt;
        await reopened.goto(origin,{timeout:6000});
        outcome.heading = await reopened.locator('h1').textContent();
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
