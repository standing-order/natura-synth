import {chromium} from '@playwright/test';
import {createServer} from 'node:http';
import {mkdtemp, readFile, rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {extname, join, relative, resolve} from 'node:path';

const channel = process.env.DIAGNOSTIC_CHANNEL ?? 'chrome';
const headless = channel === 'bundled-chromium';
const launch = {headless, ...(headless ? {} : {channel}), args:['--mute-audio'], viewport:{width:1280,height:800}};
const worker = await readFile('web/dist/sw.js', 'utf8');
const root = resolve('web/dist');
const types = {'.html':'text/html','.css':'text/css','.js':'text/javascript','.json':'application/json',
  '.wasm':'application/wasm','.svg':'image/svg+xml','.woff2':'font/woff2','.pdf':'application/pdf',
  '.png':'image/png','.woff':'font/woff','.webmanifest':'application/manifest+json'};
const scopes = [0, 0, 0, 0, 0, 0, 1800, 1800];

for (const [trial, pauseMs] of scopes.entries()) {
  let revision = 0;
  const server = createServer(async (request, response) => {
    try {
      const url = new URL(request.url,'http://127.0.0.1');
      const path = url.pathname === '/' ? '/index.html' : url.pathname;
      const file = resolve(root, '.' + path);
      if (relative(root, file).startsWith('..')) return response.writeHead(403).end();
      const bytes = path === '/sw.js' ? worker.replace('natura-offline-', `natura-offline-test${revision}-`)
        : await readFile(file);
      response.writeHead(200, {'Content-Type':types[extname(path)] ?? 'application/octet-stream', 'Cache-Control':'no-cache',
        'Cross-Origin-Opener-Policy':'same-origin', 'Cross-Origin-Embedder-Policy':'require-corp'});
      response.end(bytes);
    } catch {
      response.writeHead(404).end();
    }
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  const origin = 'http://127.0.0.1:' + server.address().port;
  const profile = await mkdtemp(join(tmpdir(), 'natura-reopen-'));
  const report = {channel, headless, trial, pauseMs};
  let context;
  let browser;
  try {
    if (headless) {
      browser = await chromium.launch({headless,args:launch.args});
      context = await browser.newContext({viewport:launch.viewport});
    } else {
      context = await chromium.launchPersistentContext(profile, launch);
    }
    const page = await context.newPage();
    const cdp = await context.newCDPSession(page);
    report.browser = (await cdp.send('Browser.getVersion')).product;
    await cdp.detach();
    await context.addInitScript(() => localStorage.setItem('natura.ui.v1',JSON.stringify({welcomeDismissed:true})));
    await page.goto(origin);
    await page.getByRole('button',{name:'Settings',exact:true}).click();
    await page.getByTestId('offline-status').filter({hasText:'Ready offline'}).waitFor({timeout:60000});
    await page.getByRole('button',{name:'Close settings',exact:true}).click();
    const power = page.getByRole('switch',{name:'POWER',exact:true});
    await power.click();
    await page.waitForFunction(() => document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked') === 'true');
    revision++;
    await page.evaluate(async () => (await navigator.serviceWorker.getRegistration()).update().then(() => true));
    await page.waitForFunction(async () => !!(await navigator.serviceWorker.getRegistration())?.waiting);
    await page.getByRole('button',{name:'Settings',exact:true}).click();
    await page.getByText(/An update is ready/).waitFor();
    const audioState = page.getByTestId('audio-state');
    report.audioBeforeClose = await audioState.textContent();
    if (report.audioBeforeClose !== 'running') throw new Error('Audio worklet did not stay running while the update waited');
    await page.getByRole('button',{name:'Close settings',exact:true}).click();
    await power.click();
    await page.waitForFunction(() => document.querySelector('[aria-label=POWER]')?.getAttribute('aria-checked') === 'false');
    await page.close();
    const closedAt = Date.now();
    if (pauseMs) await new Promise(resolve => setTimeout(resolve, pauseMs));
    const reopened = await context.newPage();
    report.reopenMs = Date.now() - closedAt;
    await reopened.goto(origin, {waitUntil:'commit', timeout:12000});
    report.commitMs = Date.now() - closedAt;
    await reopened.getByRole('button',{name:'Settings',exact:true}).click({timeout:5000});
    await reopened.getByTestId('offline-status').filter({hasText:'Ready offline'}).waitFor({timeout:10000});
    report.worker = await reopened.evaluate(async () => {
      const registration = await navigator.serviceWorker.getRegistration();
      return {waiting:registration?.waiting?.state ?? null, caches:await caches.keys()};
    });
  } catch (error) {
    report.error = String(error).split('\n')[0];
  } finally {
    console.log(JSON.stringify(report));
    await context?.close();
    await browser?.close();
    await rm(profile, {recursive:true,force:true,maxRetries:3});
    server.closeAllConnections();
    await new Promise(resolve => server.close(resolve));
  }
}
