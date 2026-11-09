# Natura Synth DSP measurements

The diagnostic tone is a C++ range-reduced sine polynomial, default 220 Hz at gain 0.2. It has a 10 ms POWER ramp. Frequency and level smoothing come from generated parameter metadata.

## Milestone 4 measurements · 2026-11-08 to 2026-11-09

Runtime `c06b3913edd2cf1445f984d87b974b5ab20dc085`. Audio WASM **266,221 bytes**, SHA-256 `2494733b3273f9ed481fe1d85c04f61db60ddc778a2fe2deab7f4003955694b1`, fixed 16 MiB / 64 KiB stack, no growth. Device ClockMapper WASM **747 bytes**, fixed 64 KiB, SHA-256 `fcb9562f3c3b472617727efa1a69d4c2c79101d31f97341bfd1181dc173f4c44`. Schema 5 has 170 parameters; prior identities/ranges/defaults/names/indices remain fixed, with six explicit configuration automation-flag changes and preserved MIDI learning. No dependency added.

- Twelve exact-onset scenarios: **600 seconds each**, 60/120/174 BPM, 44.1/48/96/192 kHz, **zero sample error**. Onset counts 2,400/4,800/6,960. At 48 kHz/120 BPM/57% swing, the micro/ratchet onset reference is 0/5,640/12,000/13,710/15,420/17,130/18,840; gate ends at 12,855. Tie releases at 9,900 without retrigger. Pattern/bar switches land at 96,000, beat at 24,000 and immediate at 7,000 samples in that fixture. Tempo ramps/jumps and the odd-meter downbeat pass.
- Seed 42 plays **5,109/10,000 steps (51.09%)** twice identically; hash 3666020726356399874. Polymeter 16/15/7 realigns at **1,680 steps**. Locks emit at each step boundary, then use generated smoothing; base edits, patch changes and single-step clearing pass. Five count-in/meter cases are exact. Full Accent adds a measured **2× filter-contour ratio**. Rendering with sequencer/clock output active allocates **zero** times.
- Native input jitter ±0.5 ms: maximum clock-rate error after two bars is 0/0/0.108696/0.166667/0.172414/0% at 20/60/92/120/174/300 BPM. Delayed callback delivery at 60/120/174/300 now has **zero actual running-rate error** and reference error below 3.45e-13%. Outgoing native clock has 34 pulses/two tempo edits and maximum **0.413793 sample** error. Noisy host-anchor mapping has maximum **0.05 ms interval variation** and **−0.108984 ms** final offset error.
- Actual Chrome/macOS CoreMIDI virtual ports, 48 kHz, twelve seconds per tempo: **582/842 pulses** at 120/174 BPM. Output maximum observed interval errors **0.100667/0.107184 ms**; reference errors after two bars **0.303289/0.305094%**; actual running-rate errors **0.333333/0.344828%**. Stable actual/reference acquisition occurs by quarter **0.138427/3.629880**. Both followers stop; both pages have zero watchdog gaps. Raw data and reproducible helper source: measurements/m4-midi-clock-2026-11-09.json. These are virtual scheduled timestamps, not physical wire jitter. The distinction between actual rate and the filtered estimate is part of the gate.
- The earlier reference-only check looked below 0.300% but missed actual running-rate excursions **2.83334%/2.47127%**. That is explicitly failed evidence in m4-midi-loopback-final-2026-11-08.json. Earlier phase/host-startup failures, a **319.9666 ms** Chrome interval failure, Firefox negative leads and separate Edge page/context setup timeouts remain in m4-clock-first-failures-2026-11-08.json and m4-clock-startup-2026-11-08.json. Device priming waits for the connected graph and keeps one anchor domain per POWER session. No late timestamp is hidden by clamping.
- Final POWER-resume sink: **61/60 pulses**, minimum submitted leads **81.2210/370.5889 ms**, maximum interval errors **0.105669/0.017201 ms**, a 100 ms off wait. These verify lifecycle timestamps, not physical MIDI; m4-midi-resume-2026-11-09.json. The previous passing resume probe is retained separately.
- **276/276** stereo native/WASM comparisons have zero sample difference: eighteen patches plus five sequences, four rates, three qualities. All **216** legacy pairs match saved final M3 PCM, and the current CI hashes match the saved local set. Five MIDI exports are byte-identical (**200/218/110/516/585 bytes**); raw reader/writer tests preserve 1,024 notes/velocities/gates including zero gates. Invalid/oversized input and incompatible pattern chords are rejected. MIDI export is pre-arp; song/browser workflows remain M7. Raw parity/CI: measurements/m4-ci-2026-11-09.json; legacy reference: m4-legacy-pcm-2026-11-08.json.

Three alternating matched native trials, Apple M3/arm64, 48 kHz High, seed 123, warm ten / measure sixty audio seconds, process CPU/audio: mono **2.17897 → 2.24134%** (+2.86236% relative); Canopy Motion **16.88710 → 16.67190%** (-1.27435%). River Chords median **16.99930%**. Both matched changes meet the ten-percent regression allowance; the negative matched figure is an observation, not an attributed speedup from cold external-clock code. All trials and binary hashes: m4-native-cpu-2026-11-09.json. Earlier controls remain separate files. Full FX are not implemented and M1 acceptance stays open.

The latest Mac UI diagnostic fails after **10.005333 seconds**, **2 quantum discontinuities**, zero host-clock divergence/event errors and zero reported playback underruns. Partial-observation main-thread CPU **13.05207%**; m4-ui-profile-2026-11-09.json. The earlier completed profile covers **30.037333 seconds / 11,264 quanta**, zero gaps/divergence/event errors/underruns, **11.81868%** main-thread CPU (11.66869% TaskDuration/wall); m4-ui-profile-final-2026-11-08.json. The first failed profile remains m4-ui-profile-2026-11-08.json. Do not turn these failed non-reference diagnostics into passes. The five-percent UI/reference budget and physical-device/M1 gates remain open.

Current CI: **87 native / 110,867,128 assertions**, **20 Vitest**, **75 Linux browser** checks, zero type errors/warnings, 119 approved package licences. **125 hosted** checks pass against the exact preview, both binaries and five render hashes match, isolation headers pass, and responsive layouts have no overflow at 390/720/1440 px. Current headless soak **600.320000 seconds / 225,120 quanta**, 48 kHz High, eight voices, actual River Chords sequencer. **Zero missed quanta/divergence/event/control/page errors.** Playback diagnostic **failed**: 201 virtual-output underruns / 2.143865 seconds; available=True. Reported final base/output latency **10.667/40.000 ms**. Host **AMD EPYC 7763 64-Core Processor**; native probes **4.28130% mono / 33.72860% River Chords**. Owner-selected engine-clock acceptance; strict playback stays the CLI default. Neither host establishes M1 conformance. [Final CI](https://github.com/standing-order/natura-synth/actions/runs/42566156188); measurements/m4-ci-2026-11-09.json. The earlier green pre-phase run remains m4-ci-before-midi-phase-2026-11-09.json.

Five original ten-second 48 kHz Ultra stereo float32 WAVs, seed 123, **3,840,044 bytes each**, no normalization/effects. Both final samples are exactly zero after the engine's disclosed **10 ms POWER fade**; the earlier hard cut reached about **0.185** full scale. The corrected external phase engine retains all five audition bytes.

| Project | Peak dBFS | RMS dBFS | Mean DC |
| --- | ---: | ---: | ---: |
| Clockwork Seed | -14.41768 | -21.50461 | +0.000005611 |
| Moss Pocket | -9.52196 | -16.75092 | +0.000065369 |
| Seven Stones | -11.36825 | -21.19898 | +0.000027494 |
| River Chords | -9.72593 | -24.73814 | +0.000006682 |
| Prism Ladder | -10.27148 | -20.63463 | -0.000017845 |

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
