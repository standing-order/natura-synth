# Foundation QA

Automated browser checks cover POWER defaults, nonzero WASM output, parameter changes, mute, suspend/resume, cross-origin isolation, and MessagePort fallback. Native/WASM parity runs in headless Chromium.

Final hosted build: 10/10 tests pass on 2026-11-08, with no page errors. Linux CI: 6/6 browser tests pass with PulseAudio. The listening WAV and index return 200; anonymous requests redirect to Vercel authentication. Hardware listening remains pending.

## Manual browser and device matrix

| Surface | Status |
| --- | --- |
| Google Chrome on macOS | Both automated audio-path tests pass; physical-device listening pending |
| Microsoft Edge 157.0.4341.42 on macOS | Both tests pass using an officially signed browser extracted inside .tools/; no system install |
| Firefox on macOS | Both tests pass in Playwright Firefox 159; physical-device listening pending |
| Chrome / Edge / Firefox on Windows | Not tested on this host |
| Safari on macOS | Best effort; automated WebKit is not Safari hardware verification |
| USB MIDI, MPE, clock loopback, interface, Bluetooth, offline PWA | Later milestones |

For Foundation, flip POWER, change the test frequency and level, then switch off and on. Listen for a steady tone, a quiet transition and silence while off. Confirm there are no console errors.
