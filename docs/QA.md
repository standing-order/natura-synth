# Foundation QA

Automated browser checks cover POWER defaults, nonzero WASM output, parameter changes, mute, suspend/resume, cross-origin isolation, and MessagePort fallback. Native/WASM parity runs in headless Chromium.

## Manual browser and device matrix

| Surface | Status |
| --- | --- |
| Chrome on macOS, actual audio device | Awaiting human listening |
| Edge on macOS | Awaiting installed browser check |
| Firefox on macOS, actual audio device | Awaiting human listening |
| Chrome / Edge / Firefox on Windows | Not tested on this host |
| Safari on macOS | Best effort; automated WebKit is not Safari hardware verification |
| USB MIDI, MPE, clock loopback, interface, Bluetooth, offline PWA | Later milestones |

For Foundation, flip POWER, change the test frequency and level, then switch off and on. Listen for a steady tone, a quiet transition and silence while off. Confirm there are no console errors.
