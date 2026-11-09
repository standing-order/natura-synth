# Natura Synth progress

## Milestone 4 · Transport and sequencer core · In progress

Owner authorized continuation with "continue". Branch codex/m4-transport-sequencer, based on completed M3. Phase 1 only.

Plan: portable integer clock and fixed patterns; sequencer/arp/voice integration; EngineBridge transport and editing plus timestamped Web MIDI clock; native timing and parity measurements; original test-project renders; private Vercel preview; CI and final listening report. Stop after M4.

Initial native checks: eight new cases, 484,975 assertions pass. The subsequent complete local suite passes 81 cases in 370.46 seconds; additional focused checks cover step-entry cleanup, audible lane routing and host-clock mapping. Ten-minute onset tests at 60/120/174 BPM and 44.1/48/96/192 kHz report zero sample error. Swing, micro-timing, ratchets, ties, fixed-seed probability, tempo jumps/ramps, boundary switching, scales, conditions, locks, polymeter, six arp modes and jittered incoming-clock acquisition are covered. These standalone core results do not yet establish full engine/browser integration or milestone completion.

All M3 reference/device/CPU limitations remain open as recorded below. M1 remains unavailable by owner instruction. M4 is not deployed or complete yet.


## Milestone 3 · Modulation · Ready for listening; reference checks open

Owner authorized continuation with "sounds good! continue" on 2026-11-08. Phase 1 only, branch [codex/m3-modulation](https://github.com/standing-order/natura-synth/tree/codex/m3-modulation). Application implementation: 32796a346497afa353ee38bf727bcf120fd1cc68; adopted acceptance harness: c0b647260f2ef4bb60f42b9866a0a6d75566be52. The UI preserves snapshot identity and caches static SVG attributes; the engine bytes remain unchanged. The C++ cache optimization is baa3b1c88581e9c4ba4ef99d39a11173f74750c5; packed telemetry remains in place. Cache/native-WASM comparisons preserve exact PCM.

- [Playable synth](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Six new listening renders](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/renders/m3/index.html) — stereo WAV players and downloads.
- [Silent speed check](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/benchmark.html).
- [Implementation CI](https://github.com/standing-order/natura-synth/actions/runs/42538451607) — passed: both jobs, 60 native cases, 16 Vitest tests, 51 Linux browser checks, 216 exact stereo comparisons and the ten-minute headless engine-clock gate. Output observations remain separate diagnostics, per the owner’s explicit instruction. Subsequent report/evidence commits are documentation only.

### Built

Two seeded LFOs have all seven shapes, free or meter-aware tempo divisions with dotted/triplet variants, phase, polarity, depth, fade and Free/Key/Global behavior. A looping Mod Env joins the amp/filter contours. Sixteen fixed C++ matrix slots support signed amounts, via sources and four curves. OSC3/noise into pitch, either cutoff and FM run at every internal sample; other routes interpolate over sixteen base samples. Modulators continue while unassigned; oscillator-three pitch works in LO mode. Moving PWM boundaries receive edge correction.

Four macros each have eight ranged targets and validated UTF-8 labels. The six new C++ audition patches have four useful labeled controls. Source jacks, drop assignment, context menus, potential-range spans and live dots are available on the generated UI. Rapid edits retain their sequence until C++ acknowledges validation. The narrow-screen Via selector has a specific five-browser regression.

Classic Mod Mix blends OSC3/noise into oscillator and filter modulation through a five-millisecond-smoothed wheel. CC1 follows ordinary MIDI channels and MPE zone managers. Release velocity updates at key-up even under sustain. MIDI Learn captures CCs, supports global/per-preset scope and channel capture, edits reversed or forward ranges, and exports/imports opaque C++ preferences. Bad imports preserve existing mappings. Browser storage only transports those preferences; C++ owns mapping and precedence.

The schema has 149 implemented parameters and preserves all 91 prior IDs, ranges, defaults and indices. Eighteen original basic patches are present. No dependency was added. Tempo/meter controls are LFO references; transport and sequencer are later milestones. See docs/MODULATION.md and docs/MIDI.md.

### Validation and measurements

- Native: all 60 cases, 109,954,392 assertions, passed in final Linux CI. Includes allocation counting, all supported rates/qualities, timing, sources, curves/via, every eligible destination, macro limits/ranges, mapping scope/round trip, block independence and queued edits. The targeted final modulation suite passes locally: 20 cases, 9,380,731 assertions.
- Stability: the M3 fixture runs sixty seconds per sample rate, with eight voices, audio-rate modulation and feedback. No NaN/Inf or event errors. Largest pre-limiter peak 0.692488; worst absolute mean DC 0.0000430066. M3 low-band transition fixtures measure -93.9472 dBFS above 8 kHz. Moving PWM boundary step is 0.916667 versus 1.96 without that correction. Existing oscillator, filter and transition measurements also pass.
- Native/WASM: all 216 stereo pairs are bit-identical across eighteen patches, four rates and three qualities. The twelve earlier patches retain identical stereo bytes against the saved M2 engine at 48 kHz High, seed 123. WASM: 187,212 bytes, SHA-256 7ec74d1df02f4bdf7257502c08a52b466ad7750ad8aac0909076aafdcf02e21d; fixed 16 MiB memory.
- Web: 16 Vitest tests; zero type errors/warnings; all 119 locked package licences verified. All 85 hosted checks pass in Chromium, installed Chrome, Edge, Firefox and WebKit. Exact deployed engine and six WAV hashes match local output. Authenticated 200 responses have COOP same-origin, COEP require-corp and nosniff; anonymous requests redirect to Vercel sign-in. No feedback script is injected. Desktop, 720 px and 390 px layouts have no horizontal overflow; all phone matrix fields are 134 px wide.
- Previous engine-build local real-time soak: actual Chrome on Apple M3, 48 kHz High, eight-voice Canopy Motion loop. 600.320000 audio seconds, 225,120 quanta, zero missed quanta, zero host-clock/frame divergence, zero event errors and zero browser-reported playback underruns. Muted headless output; physical-device acceptance is separate. The two fresh UI-fixed local runs are retained as failed diagnostics below. Report: docs/measurements/m3-m3-soak-2026-11-08.json.

The separate repeating-audition native probe measures 16.1818% of one core over three trials (warm-up ten, measurement sixty audio seconds, seed 1); it includes note releases/restarts. See docs/measurements/m3-looping-native-cpu-2026-11-08.json.

Three-trial performance on Apple M3 / arm64, 48 kHz High, seed 123, ten audio seconds warm-up and sixty measured seconds. Native figures are process CPU/audio; browser figures are offline elapsed/audio proxies.

| Fixture | Native one-core percent | Chrome proxy percent |
| --- | ---: | ---: |
| First Light, mono | 2.31952 | 2.69723 |
| Forest Choir, eight voices | 14.94210 | 16.86815 |
| Cross Current, eight voices + Filter 2 | 17.79510 | 18.60875 |
| Canopy Motion, eight voices + modulation | 17.29450 | 19.92940 |
| Wild Current, mono audio-rate modulation | 4.55647 | 5.23337 |

Full eighteen-patch data: docs/measurements/m3-m3-2026-11-08.json. Matched alternating comparisons to the saved M2 native executable are below the ten-percent regression allowance: First Light 2.19012% → 2.25761% (3.08157%, five trials), Forest Choir 13.9339% → 14.8802% (6.79135%, three trials), Cross Current 16.5264% → 17.7973% (7.69012%, three trials). See m3-mono-regression-2026-11-08.json and m3-poly-regression-2026-11-08.json. Three matched pre-cache/current Canopy trials reduce CPU from 19.8391% to 17.3404% (12.5948%) with identical PCM; m3-cache-cpu-2026-11-08.json retains all trials. Historical unmatched percentages do not establish a regression.

Final CI headless clock run: 600.426667 audio seconds at 48 kHz High, 225,160 quanta, zero missed quanta, zero host-clock divergence, zero event/page errors. Playback diagnostic: 0 virtual-output underruns totaling 0.000000 seconds; that observation passes for this run. Default virtual host buffer, 128-frame worklet. Runner: AMD EPYC 9V45 96-Core Processor. Reported final base/output latency: 10.667/32.000 ms. The engine hash equals the protected preview. Warmed native CI probes: 2.67708% mono and 20.2514% Canopy Motion on this different host. These do not establish M1 acceptance. Full report: docs/measurements/m3-ci-2026-11-08.json.

### Known issues and Deferred

- The two UI-fixed default-output Chrome runs stopped around 300.4 and 280.34 context seconds, each with two watchdog quantum discontinuities and zero browser-reported playback underruns. Available snapshots/progress are retained in docs/measurements/m3-ui-local-first-failure-2026-11-08.json and m3-ui-local-second-failure-2026-11-08.json; missing samples are not reconstructed. No cause is attributed. The earlier successful engine-build run remains separate; default-device/reference validation stays open.
- Six earlier Linux virtual-output checks reported 16, 32, 25, 1,082, 463 and two playback underruns; every engine-clock watchdog stayed continuous. The last used a 1024-frame virtual host buffer and measured two output underruns/0.042665 s over 600.490667 audio seconds. All six source/hardware reports remain under docs/measurements/m3-ci-*-failure-2026-11-08.json. No cause is attributed.
- The separate controls retain default-rate/heavy, 48 kHz/heavy, light and buffer comparisons. After the UI fix, the short aligned-server probe records three default-buffer/heavy, zero 1024-buffer/heavy and zero light/default-buffer underruns. Full reports: m3-ci-controls-2026-11-08.json, m3-ci-cached-controls-2026-11-08.json, m3-ci-server48-controls-2026-11-08.json and m3-ci-ui-controls-2026-11-08.json.
- The owner explicitly selected SPEC 11.4 headless engine-clock acceptance, preserving output diagnostics and keeping M1 reference acceptance open. Duration, missed quanta, clock divergence and event/page errors remain blocking in every mode. Strict playback stays the CLI default and also requires available zero-underrun statistics; CI uses the engine-clock mode and ordinary virtual host buffer. This does not turn failed default-device observations into passes.
- The short M3 UI profile improves from 17.8458% to 9.52018% main-thread CPU; a warm comparison is 18.2090% to 9.95185%. This still exceeds the five-percent reference budget on this host. Keep the UI budget open for the designed panel/performance pass and M1 testing. Full profile: docs/measurements/m3-ui-profile-2026-11-08.json.
- Apple M1 reference CPU acceptance remains open at the owner's instruction. M3 and hosted-runner results do not establish it. Windows, physical USB/MPE controllers, microphones/interfaces and owner listening remain unverified.
- Full-effects/sequencer CPU and soak targets await those implementations. Sequencer modulation lanes and FX destinations appear with their modules. The designed panel is Milestone 6; library, full preset/project state and the 64-preset bank are Milestone 8. No Phase 2 work has started.
- MIDI preferences are stored per browser origin. Export a backup to carry them to another preview. The current patches are engineering auditions, not the loudness-matched factory library.

### Listening checklist

1. Canopy Motion: smooth shared filter breathing, clear chord notes and stable stereo motion.
2. Pollen Pulse: hollow PWM and a steady looping contour, without chatter or clicks.
3. Tidal Steps: useful dotted steps, gentle random drift and responsive wheel depth.
4. Glass Orbit: clear key restarts, natural fade-in and a coherent unison centre.
5. Copper Circuit: classic vibrato/filter motion with bass weight through feedback.
6. Wild Current: controlled audio-rate texture through the second filter. On your normal device, also try macro ranges, source drops and a learned controller.

Render index: web/public/renders/m3/INDEX.md. Listening observations belong in docs/SOUND_REVIEW.md. Stop after the final milestone report and wait for the owner's "continue" before Milestone 4.

## Milestone 2 · Polyphony, analog and input · Ready for listening; reference hardware open

Owner authorized continuation on 2026-11-08 and explicitly kept Apple M1 reference testing open. Phase 1 only, on [codex/m2-polyphony-input](https://github.com/standing-order/natura-synth/tree/codex/m2-polyphony-input). Implementation SHA: 55dfce6121ac154ca1a8e8f2e95648ca10c3dfb8. Subsequent report changes are documentation only.

- [Open the playable synth](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Four new listening renders](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/renders/m2/index.html) — stereo WAV players and downloads.
- [Silent engine speed check](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/benchmark.html).
- [Implementation CI](https://github.com/standing-order/natura-synth/actions/runs/42506211953) — passed: 39 native cases, 5 Vitest tests, 30 Linux browser checks, 144 bit-identical stereo parity cases and the ten-minute soak.

### Built

Mono, Legato, Poly and Unison share a preallocated 32-voice playable bank. Released voices are stolen oldest first; held voices are ranked by envelope and VCA gain, including velocity. A stolen slot fades for 3 ms before reuse. Poly unison is capped by the total voice budget. Topology, quality and patch changes crossfade through a prepared 10 ms snapshot.

Added seeded voice genes and drift, waveform asymmetry/curvature, stereo spread, bounded feedback, browser audio input, a four-mode state-variable Filter 2 with Off/Series/Parallel routing, and Eco/High/Ultra quality. C++ owns MIDI parsing and timestamp conversion, lower/upper MPE zones, RPN bend ranges, sustain, pressure/slide, velocity curves, default CCs, program changes and computer-keyboard mapping. EngineBridge transports device input. Real device permissions occur only on explicit Connect actions; streams stop on disconnect, POWER off or connection failure.

The generated schema exposes 91 implemented parameters and preserves the first 57 shipped IDs, ranges, defaults and positions. Twelve original C++ basic patches are available, including Forest Choir, Orbit, Understory and Cross Current. These remain engineering patches rather than the later factory library. No runtime dependency was added.

### Validation and measurements

- Native: 39 cases, 53,912,685 assertions, all passing locally. Includes zero allocation, note timing, priority, stealing, sustain, MPE, keyboard release, all rates/qualities and sixty seconds of randomized eight-voice feedback/external input at each sample rate. Worst randomized peak with the limiter deliberately disabled: 4.47637; worst absolute mean DC: 0.00010387. The separate extreme-input matrix stays at or below the enabled limiter's 0.966051 ceiling.
- DSP: worst tested M2 transition residual -64.5448 dBFS against the -50 dBFS limit; worst maximum-DNA alias spur -99.7659 dB; tested input-resampling passband error below 0.000335 dB.
- Native/WASM: all 144 stereo comparisons are bit-identical across twelve patches, four rates and three qualities. Engine: 132,649 bytes, SHA-256 6d7e479b1c1e7fbdc16993371d5477e5052427632829ee0499b9981a4558428e; fixed 16 MiB memory.
- Web: 5 Vitest tests pass, types have zero errors/warnings, generated files and all 119 dependency licences check cleanly. All 50 built-preview browser checks pass in Chromium, installed Chrome, extracted Edge, Firefox and WebKit. All 50 hosted checks pass against the exact protected preview, including the startup race, permission boundaries, cleanup, benchmark cancellation/retry and downloads.
- M3 real-time soak: 600.341333 seconds, 225,128 render quanta, zero missed quanta, zero host-clock divergence, zero event errors and zero browser-reported playback underruns. Muted headless Chrome, eight-voice C++ looping fixture, High 4x. Report: docs/measurements/m2-m3-soak-2026-11-08.json.
- M3 performance: three trials per patch, seed 123, 48 kHz, High 4x, ten audio seconds of warm-up and sixty measured seconds. First Light: native 2.11605%, browser elapsed/audio 2.29379%. Forest Choir, eight voices: 13.7159% / 14.1966%. Cross Current, eight voices with Filter 2: 16.1433% / 16.4789%. The browser figure is an offline proxy, not AudioWorklet CPU. Full data: docs/measurements/m2-m3-2026-11-08.json. A matched-control comparison to the Milestone 1 implementation on this M3 measures a 9.678% increase, within the ten-percent regression allowance; see m2-mono-regression-2026-11-08.json. The earlier full benchmark is retained separately. Linux CI also records 3.87469% for one voice and 26.9991% for eight voices on its different runner; those are informational rather than M1 acceptance figures. CI soak: 600.398367 seconds at 44.1 kHz, 206,856 quanta, zero missed quanta and zero clock divergence. Summary: docs/measurements/m2-ci-2026-11-08.json.

The protected preview returns authenticated 200 responses with COOP same-origin and COEP require-corp; anonymous access redirects to Vercel sign-in. Hosted engine bytes and all four WAV hashes match local output. No Vercel feedback script is injected. Desktop, 390 px and 720 px layouts have no horizontal overflow. The owner's desktop Chrome could not be opened because the Mac was locked; no physical-device claim is inferred from headless tests.

### Known issues and Deferred

- Apple M1 one-voice and full-system CPU acceptance stays open at the owner's request. M3 results do not substitute for it.
- Windows, the Intel i5 Eco check, physical MIDI/MPE controllers, microphones/interfaces and listening on the owner's device remain unverified.
- The full-effects/sequencer soak and performance target remain release gates for Milestones 4/5. The current soak uses the fixed C++ audition fixture.
- Mod-wheel routing and MIDI learn are Milestone 3; clock/transport is Milestone 4; the designed panel and full library are later milestones. No Phase 2 work has started.

### Listening checklist

1. Forest Choir: can you hear every chord note clearly, with useful stereo width and a smooth tail?
2. Orbit: does the unison feel wide and alive while keeping its centre?
3. Understory: does feedback add growl while the bass stays solid through legato notes?
4. Cross Current: do the independent bends and timbre movements stay clear through Filter 2?
5. On your normal device, are stealing, quality/patch changes and All notes off quiet? With your controller, do sustain and MPE tails feel natural?

Render index: web/public/renders/m2/INDEX.md. Listening feedback belongs in docs/SOUND_REVIEW.md. Stop after this report and wait for the owner's "continue" before Milestone 3.

## Milestone 1 · Core voice · Ready for listening; reference performance open

Owner approved Foundation and wrote "continue" on 2026-11-08. Branch: [codex/m1-core-voice](https://github.com/standing-order/natura-synth/tree/codex/m1-core-voice). Phase 1 only.

- [Open the playable core voice](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Run the silent engine speed check](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/benchmark.html) — cancellable, with downloadable JSON.
- [Listen to the eight renders](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/renders/m1/index.html) — in-browser players and WAV downloads.
- [Core voice CI — passed](https://github.com/standing-order/natura-synth/actions/runs/42466280150). Implementation/preview SHA: b83b1d9f6ee2519ead0910284860cf2b99da2b79. Later report changes are documentation only.

Implemented three morphing band-limited oscillators, sync and through-zero FM, saturating mixer, four-mode implicit nonlinear ladder with bass compensation, two ADSRs with three curves, VCA/output, mono priorities, sample-offset notes, glide and 10 ms patch changes. The generated UI exposes 57 parameters through EngineBridge and eight original C++ basic patches.

### Performance follow-up · Verified and deployed; M1 reference open

The owner wrote "continue" and answered "No—keep the M1 check open" on 2026-11-08. Added a silent worker benchmark through EngineBridge, cancellation/retry, downloadable reports with engine hash, and a matching native warm-up option. Candidate DSP/compiler optimizations did not establish a reliable gain and were removed. The engine binary and listening audio remain unchanged. The installed-Chrome, three-trial M3 report records native medians of 1.976–2.063% and browser worker elapsed/audio medians of 2.048–2.165% across the eight patches. The engine SHA-256 remains 518977a7b4bd6cc355134614494afd0053fde61ef22d2c4de423e2899c4234ea. Raw measurements: docs/measurements/m1-m3-2026-11-08.json. All 25 built-preview browser checks pass, including the WebKit cancellation/restart regression and exact downloaded report contents. Types have zero errors/warnings, generation/licenses/build pass, and all 64 parity pairs remain bit-identical. Final protected preview: 25/25 hosted checks pass, including Chrome, Edge, Firefox, Chromium and WebKit. CI run 42466280150 is green: 23 native cases, 3 Vitest tests, 15 built-preview browser checks and 64 bit-identical parity pairs. Benchmark cancellation/retry and downloaded report contents pass; no audio device opens. Placeholder contrast uses the muted token. All eight hosted WAV hashes and the 43,359-byte engine hash match the originals. Anonymous visits redirect to Vercel sign-in; COOP/COEP stay enabled. Implementation SHA is b83b1d9; subsequent report updates are documentation only.

### Initial core-voice sound measurements

- Native: 23/23 cases, 2,374,576 assertions. CTest 100% pass. Three Vitest tests pass. Types: zero errors/warnings. Production build and permissive-license inventory pass.
- Native/WASM: 64/64 bit-identical (8 patches × 4 rates × High/Ultra); maximum difference 0.
- Five-browser local suite: 25/25 pass, including eight WAV decoders and core musical controls.
- Worst saw/narrow-pulse High alias: -99.77 dB re fundamental; sync/FM: -116.65/-73.89 dB. All exceed the required rejection.
- Pitch worst 0.0028 cent; self-oscillation octave checkpoints worst 0.681 cent; all ladder modes within 0.05260 dB of the small-signal reference.
- Default bass compensation: worst 50 Hz loss 1.887 dB. All three envelope curves within 5% timing at four rates.
- Note/release, patch and cutoff-step click residual peaks: -75.03/-64.58/-75.03 dBFS through an 8 kHz high-pass, below -50 dBFS.
- Random audio-rate ladder modulation: 60 seconds each at 44.1/48/96/192 kHz, no NaN/Inf, maximum pre-limiter peak 3.2 (+10.1 dBFS), maximum DC 0.00001476. No rendering allocations; sample offsets and block independence pass.
- Apple M3 native CPU: 60 audio seconds / 1.14472 CPU seconds = 1.90787% of one core. Chromium WASM: 1.20391 wall seconds = 2.00652% wall/audio proxy; fixed 16 MiB. This does not verify the Apple M1 hard target.
- Eight six-second, 48 kHz Ultra stereo WAVs exist in renders/m1 and web/public/renders/m1, with an HTML listening page, INDEX.md and SHA-256 metrics. No normalization or effects.

### Hosted and CI verification

- GitHub Linux CI is green: 23 native cases, 3 Vitest tests, 15 browser checks, types/build, generated metadata, license check and 64 bit-identical native/WASM pairs.
- Exact protected preview above: 25/25 checks pass across Chromium, installed Chrome, extracted Edge 157, Firefox 159 and WebKit. All eight six-second WAVs decode. Their SHA-256 hashes match the published metrics; hosted WASM is byte-identical to the locally tested build (43,359 bytes).
- Authenticated page/assets return 200; anonymous page requests redirect with 302 to Vercel sign-in. COOP is same-origin; COEP is require-corp; crossOriginIsolated is true. No feedback toolbar is injected. This is a preview, with no production target.
- Linux runner CPU: after 10 audio seconds of warm-up, 60 seconds rendered in 1.93619 CPU seconds, 3.22699% of one core. This is a different host, not the M1 reference target.
- Local evidence: renders/m1-native-tests.txt, renders/m1/parity.json, renders/m1-native-cpu.json, renders/m1-wasm-cpu.json and hosted screenshots. CI artifacts include the CTest log, parity JSON, warmed native CPU JSON, browser results/report attachments and web build.

See docs/CORE_VOICE.md for methods and limits.

### Open verification and human review

Apple M1/current Chrome reference performance and Windows/physical-device tests remain unverified. The M3 browser measurement is close to 2%; performance sign-off remains open. M1 is not marked done while this hard requirement is unverified. The owner authorized continuation; no specific listening comments were supplied. See docs/SOUND_REVIEW.md. The owner has since requested continuation into Milestone 2; keep the reference-device requirement open.

### Deferred by milestone order

Milestone 2: poly/unison/legato modes, DNA, feedback/external input, Filter 2, user quality settings, Web MIDI/MPE and full computer-keyboard playing. Later: modulation matrix, editable sequencer/transport, effects, designed panel, versioned preset/project storage, factory fitness/loudness matching and PWA. The current phrase is a fixed C++ test fixture. No section 13 work. The existing three low-severity development-only npm advisories remain unchanged.

## Milestone 0 · Foundation · Ready for human review

Owner: DJ Natural Selection. Phase 1 only. Stop for human review when this milestone passes.

Validated 2026-11-08. Implementation commit: 95474ede9047c0e5a026920bc1d8b3f6fab295d9. Subsequent milestone-report changes are documentation only.

- Environment: /Users/tdc/.codex/worktrees/natura-foundation/Natura Synth
- Branch: [codex/m0-foundation](https://github.com/standing-order/natura-synth/tree/codex/m0-foundation)
- Private preview: [Open Foundation](https://natura-synth-m8xo2cln6-campus-chaos.vercel.app) (Vercel sign-in required)
- CI: [Foundation run 42449524669 — passed](https://github.com/standing-order/natura-synth/actions/runs/42449524669)
- Render index: [Foundation listening render](https://natura-synth-m8xo2cln6-campus-chaos.vercel.app/renders/m0/INDEX.md)

### Plan

1. Connect the private GitHub repo and create an isolated environment.
2. Build the C++20 diagnostic engine natively and as fixed-memory SIMD WASM.
3. Generate parameter metadata; connect the Svelte UI solely through EngineBridge.
4. Add a POWER-gated AudioWorklet, SPSC rings, fallback warning and live diagnostics.
5. Validate native behavior, browser behavior, native/WASM parity and licenses.
6. Configure GitHub Actions, prepare an unlisted Vercel preview and render index.
7. Report measured results and wait for "continue" before Milestone 1.

### Deferred by milestone order

Oscillators, filters, envelopes, voices, musical timing, MIDI, sequencer, FX, patches, selection, storage and PWA are not Foundation scope. Final panel and visual baselines start at Milestone 6. No section 13 work.

### Review gate

Do not mark complete until the native/WASM/browser checks pass, CI is green, the preview works, listening renders exist and this file contains measured results.

### Verified results

- Native Catch2: 4 cases pass, including zero rendering allocations and block independence at all four sample rates.
- Vitest: 3 tests pass (queue wraparound/overflow, malformed queue, text contrast).
- Svelte/TypeScript: zero errors and warnings. Web production build passes.
- Hosted browser checks: 10 pass in Chromium, installed Google Chrome, officially extracted Microsoft Edge 157, Playwright Firefox 159 and WebKit. POWER, mute, resume, controls and MessagePort fallback are exercised against the exact preview above, with no page errors.
- Linux CI: 4 native cases, 3 Vitest tests, 6 browser tests, generated metadata, types, production build and all four parity rates pass. Firefox uses a real PulseAudio null-sink backend.
- Native/WASM parity: bit-identical at 44.1, 48, 96 and 192 kHz (0 sample difference).
- Diagnostic CPU: 60 seconds rendered in 0.0127978 seconds on Apple M3, approximately 0.02133% of one core by elapsed/audio time. Full synth CPU is not yet measurable.
- Linux CI diagnostic CPU: 60 seconds rendered in 0.0155175 seconds, approximately 0.02586% of one core on that runner. Compare figures only on matching hardware.
- License inventory: all 119 locked npm entries have approved permissive licenses and portable notices.
- Listening render: renders/m0/foundation-220.wav and INDEX.md; a published copy is in web/public/renders/m0/.
- Hosted HTML, render index and WAV return 200 with authentication. WAV is a valid RIFF file, 768044 bytes. COOP is same-origin; COEP is require-corp; crossOriginIsolated is true. Anonymous visits redirect to authentication. No Vercel feedback script is injected.
- The initial automatically promoted deployment was removed. Existing deployments are previews; main is unchanged.

### Human review gate

Technical Foundation exit criteria pass. Stop here and wait for "continue", as required by SPEC.md section 12.1 rule 4. At this Foundation gate, Milestone 1 had not started.

Listen with your usual interface or wired headphones:

- Is the 220 Hz tone steady and free of crackles?
- Does POWER fade quietly to and from silence?
- Do the frequency sweep and master-volume changes sound smooth?

Record feedback in docs/SOUND_REVIEW.md. Windows and physical audio-device checks remain unperformed; automated WebKit is not a claim of Safari hardware verification.

### Known issues

- Three low-severity npm audit entries derive from development-tool deepmerge use; no upstream fix is offered. No high or critical findings. This code is not in the shipped runtime.
- The preview contains a diagnostic sine only. The production sound engine and complete hardware QA matrix are not yet implemented.
