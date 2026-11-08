# Foundation measurements

The diagnostic tone is a C++ range-reduced sine polynomial, default 220 Hz at gain 0.2. It has a 10 ms POWER ramp. Frequency and level smoothing come from generated parameter metadata.

## Local results · 2026-11-07

Environment: macOS, Apple M3, AppleClang 15, Release build, Emscripten 4.0.23, no fast-math or floating-point contraction.

| Check | Result |
| --- | --- |
| Native/WASM audio parity at 44.1 / 48 / 96 / 192 kHz | Bit-identical; maximum sample difference 0 at each rate |
| Native block sizes 1 / 17 / 64 / 128 / 512 / 4096 | Bit-identical at all four sample rates |
| Allocations during 1024 render quanta plus control changes | 0 |
| Default tone steady-state peak | -13.9794 dBFS |
| Default tone steady-state RMS | -16.9897 dBFS |
| Default tone DC mean | -5.12e-15 linear |
| Default tone maximum adjacent-sample change | 0.0057594 linear at 48 kHz |
| 60 seconds native diagnostic audio | 0.0127978 seconds wall time; 0.02133% of one core estimated by elapsed/audio time |
| WASM memory | 16 MiB, growth disabled |
| Linux CI diagnostic render (2026-11-08) | 60 audio seconds in 0.0155175 seconds; 0.0258625% estimated core load |

Measurements exclude the first 100 ms of the two-second render for steady-state peak/RMS/DC. Parity compares native 17-frame blocks with browser WASM 128-frame blocks (and a final partial block when necessary). The native render writes the same samples to both channels.

Foundation CPU figures measure the diagnostic engine only; they do not establish the full synth targets in SPEC.md section 2.7. Browser real-time CPU, the full-synth 10-minute soak and hardware audio quality await later milestones and human testing.

The Linux CI run at commit 95474ed also produced bit-identical native/WASM output at all four rates. The final authenticated preview passed ten browser checks, including the shared and fallback transports in Chrome, Edge, Firefox, Chromium and WebKit.
