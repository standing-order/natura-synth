import {chromium} from '@playwright/test';
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {resolve, extname} from 'node:path';
import {mkdir, rm} from 'node:fs/promises';

const mime = {
  '.html':'text/html','.js':'text/javascript','.json':'application/json',
  '.wasm':'application/wasm','.css':'text/css','.svg':'image/svg+xml',
  '.woff2':'font/woff2','.woff':'font/woff','.png':'image/png','.pdf':'application/pdf',
};
const worker = await readFile('web/dist/sw.js', 'utf8');
const root = resolve('web/dist');
const modes = ['original', 'blank-tab', 'after-one-second', 'after-three-seconds', 'new-profile-window'];
const channel = process.env.DIAGNOSTIC_CHANNEL ?? 'chrome';
const launch = {channel,args:['--mute-audio']};
const browser = await chromium.launch(launch);
try {
  for (const mode of modes) {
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
    const profile = resolve('.tools','persistent-offline-profile');
    if (mode === 'new-profile-window') await mkdir(profile,{recursive:true});
    let context = mode === 'new-profile-window'
      ? await chromium.launchPersistentContext(profile,{...launch,viewport})
      : await browser.newContext({viewport});
    const settings = page => page.getByRole('button',{name:'Settings',exact:true});
    const close = page => page.getByRole('button',{name:'Close settings',exact:true});
    const power = page => page.getByRole('switch',{name:'POWER',exact:true});
    const ready = page => page.getByTestId('offline-status').filter({hasText:'Ready offline'}).waitFor({timeout:60000});
    await context.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
    const report = {browser:browser.version(),mode,reopened:false,events};
    try {
      const page = await context.newPage();
      await page.goto(origin);
      await settings(page).click(); await ready(page); await close(page).click();
      await power(page).click();
      await page.waitForFunction(()=>document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked')==='true');
      record('power','on');
      revision++;
      await page.evaluate(async()=>{await (await navigator.serviceWorker.getRegistration()).update();});
      await page.waitForFunction(async()=>!!(await navigator.serviceWorker.getRegistration())?.waiting);
      await settings(page).click();
      await page.getByText(/An update is ready/).waitFor();
      record('worker','waiting');
      await close(page).click(); await power(page).click();
      await page.waitForFunction(()=>document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked')==='false');
      const blank = mode === 'blank-tab' ? await context.newPage() : undefined;
      await page.close();
      record('client','closed');
      if (mode === 'new-profile-window') {
        await context.close();
        context = await chromium.launchPersistentContext(profile,{...launch,viewport});
        await context.addInitScript(()=>localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
      }
      const delay = mode === 'after-one-second' ? 1300 : mode === 'after-three-seconds' ? 3000 : 0;
      if (delay) await new Promise(resolve => setTimeout(resolve,delay));
      const reopened = blank ?? await context.newPage();
      record('client','reopening');
      await reopened.goto(origin, {timeout:12000});
      report.reopened = true;
      await settings(reopened).click(); await ready(reopened);
      const state = () => reopened.evaluate(async()=>{
        const registration = await navigator.serviceWorker.getRegistration();
        return {caches:await caches.keys(), active:registration?.active?.state ?? null, waiting:registration?.waiting?.state ?? null};
      });
      report.firstWorkerState=await state();
      await new Promise(resolve=>setTimeout(resolve,2000));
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
