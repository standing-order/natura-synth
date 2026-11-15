import {chromium} from '@playwright/test';
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {resolve, extname} from 'node:path';

const mime = {
  '.html':'text/html','.js':'text/javascript','.json':'application/json',
  '.wasm':'application/wasm','.css':'text/css','.svg':'image/svg+xml',
  '.woff2':'font/woff2','.woff':'font/woff','.png':'image/png','.pdf':'application/pdf',
};
const worker = await readFile('web/dist/sw.js', 'utf8');
const root = resolve('web/dist');
const modes = ['original', 'no-audio', 'no-claim', 'no-activation-work'];
const repeats = Number(process.env.DIAGNOSTIC_REPEATS ?? 6);
const channel = process.env.DIAGNOSTIC_CHANNEL ?? 'chrome';
const launch = {channel,args:['--mute-audio']};
const browser = await chromium.launch(launch);
try {
  for (let trial = 0; trial < repeats; trial++) for (const mode of modes) {
    let revision = 0;
    const start = Date.now();
    const events = [];
    const record = (stage, detail) => events.push({ms: Date.now()-start, stage, detail});
    const server = createServer(async (request, response) => {
      try {
        const url = new URL(request.url, 'http://127.0.0.1');
        if (url.pathname === '/_activation_probe') {
          record('worker', url.searchParams.get('stage'));
          response.writeHead(204).end();
          return;
        }
        const file = url.pathname.endsWith('/') ? url.pathname+'index.html' : url.pathname;
        if (url.pathname === '/' || url.pathname === '/sw.js') record('network', file);
        let bytes = await readFile(resolve(root, '.' + file));
        if (file === '/sw.js') {
          let source = worker.replace(/natura-offline-/, 'natura-offline-test'+revision+'-');
          if (revision && mode === 'no-claim') {
            if (!source.includes('await self.clients.claim();')) throw new Error('Missing activate claim');
            source = source.replace('await self.clients.claim();', '');
          }
          if (revision && mode === 'no-activation-work') {
            const start = source.indexOf("self.addEventListener('activate'");
            const end = source.indexOf('function resourcePath', start);
            if (start < 0 || end < 0) throw new Error('Missing activate handler');
            source = source.slice(0, start) + source.slice(end);
          }
          bytes = Buffer.from(source);
        }
        response.writeHead(200, {'Content-Type':mime[extname(file)] ?? 'application/octet-stream',
          'Cache-Control':'no-cache','Cross-Origin-Opener-Policy':'same-origin','Cross-Origin-Embedder-Policy':'require-corp'});
        response.end(bytes);
      } catch { response.writeHead(404).end(); }
    });
    await new Promise(resolve => server.listen(0,'127.0.0.1',resolve));
    const origin = 'http://127.0.0.1:'+server.address().port;
    const viewport = {width:1280,height:800};
    const context = await browser.newContext({viewport});
    const settings = page => page.getByRole('button',{name:'Settings',exact:true});
    const close = page => page.getByRole('button',{name:'Close settings',exact:true});
    const power = page => page.getByRole('switch',{name:'POWER',exact:true});
    const ready = page => page.getByTestId('offline-status').filter({hasText:'Ready offline'}).waitFor({timeout:60000});
    await context.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
    const report = {browser:browser.version(),trial,mode,reopened:false,events};
    try {
      const page = await context.newPage();
      await page.goto(origin);
      await settings(page).click(); await ready(page); await close(page).click();
      if (mode !== 'no-audio') {
        await power(page).click();
        await page.waitForFunction(()=>document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked')==='true');
        record('power','on');
      }
      revision++;
      await page.evaluate(async()=>{await (await navigator.serviceWorker.getRegistration()).update();});
      await page.waitForFunction(async()=>!!(await navigator.serviceWorker.getRegistration())?.waiting);
      await settings(page).click();
      await page.getByText(/An update is ready/).waitFor();
      record('worker','waiting');
      await close(page).click();
      if (mode !== 'no-audio') {
        await power(page).click();
        await page.waitForFunction(()=>document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked')==='false');
      }
      await page.close();
      record('client','closed');
      const reopened = await context.newPage();
      reopened.on('request', request => {if (request.isNavigationRequest()) record('navigation', 'requested');});
      reopened.on('response', response => {if (response.request().isNavigationRequest()) record('navigation', `response:${response.status()}:${response.fromServiceWorker()}`);});
      reopened.on('domcontentloaded', () => record('navigation', 'domcontentloaded'));
      reopened.on('load', () => record('navigation', 'load'));
      record('client','reopening');
      await reopened.goto(origin, {timeout:12000,waitUntil:'commit'});
      record('client','committed');
      await reopened.waitForLoadState('load', {timeout:5000});
      report.reopened = true;
      await settings(reopened).click({timeout:5000});
      await ready(reopened);
      const state = () => reopened.evaluate(async()=>{
        const registration = await navigator.serviceWorker.getRegistration();
        return {caches:await caches.keys(), active:registration?.active?.state ?? null, waiting:registration?.waiting?.state ?? null};
      });
      report.firstWorkerState=await state();
      await new Promise(resolve=>setTimeout(resolve,1500));
      report.laterWorkerState=await state();
    } catch (error) {
      report.error = String(error).split('\n')[0];
    } finally {
      await context.close();
      if (mode === 'new-profile-window') await rm(profile,{recursive:true,force:true});
      server.closeAllConnections();
      await new Promise(resolve=>server.close(resolve));
      console.log(JSON.stringify(report));
    }
  }
} finally {
  await browser.close();
}
