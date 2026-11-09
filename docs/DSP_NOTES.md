# Natura Synth DSP measurements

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

## Milestone 3 measurements · 2026-11-08

Two seeded LFOs, looping Mod Env, sixteen matrix routes, four eight-target macros, classic wheel modulation and MIDI learn run in C++. Audio-rate OSC3/noise into pitch, cutoffs and FM is evaluated at every internal sample. Other routes interpolate over sixteen base samples. Static logarithmic spans and unchanged destination conversions are cached; base-value revisions invalidate copies on every smoothing sample and patch replacement. Route swaps invalidate copies explicitly.

- All 216 stereo native/WASM cases (eighteen patches, four rates, three qualities) are bit-identical, maximum difference zero. The cache also retains bit-identical PCM against the previous M3 engine in all 216 cases. Four-rate cached/uncached value tests cover automation, route changes/removal, patch-like replacements, audio-rate restoration and idle/resume. The twelve pre-modulation patches retain identical stereo bytes against the M2 reference at 48 kHz High, seed 123.
- Sixty seconds of the eight-voice randomized modulation/feedback fixture at each sample rate remains finite. At 44.1/48/96/192 kHz, output peaks are 0.613810/0.632417/0.637700/0.620227; pre-limiter peaks are 0.692488/0.683642/0.666520/0.657131; mean DC is -0.0000345901/+0.00000932589/+0.0000430066/+0.0000339615. These are fixture measurements, not guarantees for arbitrary future patches.
- M3 low-band route/macro/wheel/LFO transition fixtures have a worst residual of -93.9472 dBFS above 8 kHz. Moving PWM boundary correction reduces the measured maximum adjacent step from 1.96 to 0.916667. Existing oscillator, filter and earlier transition fixtures remain enforced separately.
- The six six-second 48 kHz Ultra stereo WAVs are original C++ outputs, with no normalization or effects. Peak/RMS dBFS: Canopy Motion -9.62/-25.91; Pollen Pulse -14.18/-23.28; Tidal Steps -11.56/-22.33; Glass Orbit -10.71/-22.47; Copper Circuit -9.91/-18.45; Wild Current -14.93/-22.87. The index and precise SHA-256 metrics are in web/public/renders/m3/.
- Three alternating matched Canopy Motion trials on Apple M3/arm64, seed 123, 48 kHz High, ten audio seconds warm-up and sixty measured seconds, reduce native process CPU/audio from 19.8391% to 17.3404% of one core (12.5948%). Samples remain identical. Raw trials: measurements/m3-cache-cpu-2026-11-08.json. Full final benchmark and soak results are recorded in PROGRESS.md and the linked measurement files.

Apple M1 reference CPU acceptance remains open at the owner's request. Mac headless, Linux virtual output and offline worker timings do not establish that hardware target. Browser elapsed/audio is an offline proxy, not measured AudioWorklet CPU. Preserve failed Linux playback reports alongside successful engine-clock and local playback measurements; never infer a cause from continuous engine clocks alone. Full FX/sequencer and physical-device checks await their actual fixtures and hardware.

The earlier cache-only engine-build local playback run uses actual Chrome on Apple M3, 48 kHz High, eight-voice Canopy Motion: 600.32 audio seconds, 28,815,360 frames, 225,120 quanta, zero missed quanta, zero host-clock divergence, zero event errors and zero browser-reported playback underruns. Browser playback statistics are available. This is muted headless output, not physical-device listening. Raw timeline: measurements/m3-m3-soak-2026-11-08.json.

UI main-thread CPU is measured separately from engine CPU. Sequential thirty-second actual-Chrome profiles use cumulative ThreadTime CPU counters with timeTicks instrumentation: 17.8458% before and 9.52018% after preserving snapshot identity and caching static SVG attributes. A ten-second warm-up comparison is 18.2090% versus 9.95185%. Raw counters, wall times and process data are in measurements/m3-ui-profile-2026-11-08.json. This remains above the five-percent reference budget on this M3 and does not close the M1 UI gate. The separate native looping-audition fixture (three trials, warm ten and measure sixty audio seconds, seed 1) is 16.1818% of one core; measurements/m3-looping-native-cpu-2026-11-08.json.

Virtual-output controls remain separate from acceptance: the corrected-server, previous-UI run recorded 26 default-buffer/heavy, one 1024-buffer/heavy and zero light/default-buffer underruns. The UI-fixed run recorded three, zero and zero respectively. Both use 180-second heavy and sixty-second light observations. These are different runner instances; no sole causal attribution is made. The default-buffer Linux limitation remains open, and a buffered result never closes physical/default-device acceptance. Reports: measurements/m3-ci-server48-controls-2026-11-08.json and measurements/m3-ci-ui-controls-2026-11-08.json.

The two UI-fixed default-output Mac diagnostics failed their clock watchdog around 300.4 and 280.34 context seconds, each with two quantum discontinuities and zero browser output underruns. Snapshots/progress are in measurements/m3-ui-local-first-failure-2026-11-08.json and m3-ui-local-second-failure-2026-11-08.json. On the owner’s explicit instruction, CI adopts SPEC 11.4 engine-clock acceptance and retains non-reference output statistics as diagnostics; M1 strict playback remains open. This decision does not turn those Mac clock failures into passes. The CLI’s strict playback mode still requires both a clean clock and available zero-underrun observations.

Final implementation CI passes 60 native cases/109,954,392 assertions, 16 Vitest tests, 51 browser checks and 216 exact stereo comparisons. The headless engine-clock gate covers 600.426667 audio seconds, 225,160 quanta and zero missed quanta/divergence/event/page errors. Playback remains a separate observation: 0 virtual-output underruns totaling 0.000000 seconds, not a hardware-reference pass. Default virtual buffer; reported final base/output latency is 10.667/32.000 ms. Native probes on AMD EPYC 9V45 96-Core Processor: 2.67708% mono and 20.2514% Canopy Motion. Full report: measurements/m3-ci-2026-11-08.json.
