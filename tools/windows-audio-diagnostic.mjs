import {chromium, firefox} from '@playwright/test';

for (const name of ['chrome', 'msedge', 'firefox']) {
  const browser = name === 'firefox'
    ? await firefox.launch({firefoxUserPrefs: {'media.volume_scale': '0.0'}})
    : await chromium.launch({channel: name});
  try {
    for (const connectFirst of [false, true]) {
      const page = await browser.newPage();
      await page.route('http://127.0.0.1:5174/', route => route.fulfill({
        contentType: 'text/html',
        body: '<button>Start audio check</button>',
      }));
      await page.goto('http://127.0.0.1:5174/');
      await page.getByRole('button').evaluate((button, connectFirst) => {
        button.addEventListener('click', async () => {
          const ctx = new AudioContext({latencyHint: 'interactive'});
          const result = {startState: ctx.state, sampleRate: ctx.sampleRate, activation: navigator.userActivation.isActive};
          const connectSilentGraph = () => {
            const tone = ctx.createOscillator();
            const mute = ctx.createGain();
            mute.gain.value = 0;
            tone.connect(mute).connect(ctx.destination);
            tone.start();
          };
          if (connectFirst) connectSilentGraph();
          const timeout = new Promise(resolve => setTimeout(() => resolve('timeout'), 4000));
          result.resume = await Promise.race([ctx.resume().then(() => 'resolved', error => error.name), timeout]);
          if (result.resume === 'resolved' && !connectFirst) connectSilentGraph();
          await new Promise(resolve => setTimeout(resolve, 500));
          result.endState = ctx.state;
          result.clockSeconds = ctx.currentTime;
          result.outputKinds = await navigator.mediaDevices.enumerateDevices().then(devices =>
            devices.filter(device => device.kind === 'audiooutput').length, error => error.name);
          window.result = result;
        }, {once:true});
      }, connectFirst);
      await page.getByRole('button').click();
      await page.waitForFunction(() => window.result !== undefined);
      console.log(JSON.stringify({browser: name, version: browser.version(), connectFirst, ...(await page.evaluate(() => window.result))}));
      await page.close();
    }
  } finally {
    await browser.close();
  }
}
