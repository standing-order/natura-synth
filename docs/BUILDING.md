# Build Natura Synth

Use Node.js 24, Python 3.10 or later, CMake 3.24 or later, Ninja and a C++20 compiler. Local helper tools live in ignored .tools/; they are not installed system-wide.

```sh
npm ci
npm run generate
cmake -S . -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

Install Emscripten SDK 4.0.23 and activate its environment, then:

```sh
emcmake cmake -S . -B build/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm
npm run check
npm test
npm run build
npx playwright install chromium firefox webkit
npm run test:e2e
```

Run npm run dev in one terminal; run npm run test:parity in another. The parity harness checks eighteen C++ patches plus five sequencer and ten effects fixtures at 44.1, 48, 96 and 192 kHz in Eco, High and Ultra: 396 stereo native/WASM pairs, plus five exact MIDI-file byte comparisons. SHA-256 compares the exact sample bytes; a mismatch also computes a null measurement. Native uses 17-frame blocks and WASM uses 128.

On headless Linux, start PulseAudio with a null sink before browser tests. Firefox needs an output backend for its real AudioContext. The workflow records the commands. This is test infrastructure and is never shipped with Natura.

After dependency changes, run node tools/check-licenses.mjs --write and review the generated license files before committing. CI runs npm run licenses without writing.

```sh
build/native/natura-render --catalog
build/native/natura-render --patch 1 --demo --sr 48000 --quality ultra --seed 123 --out /tmp/deep-current.wav
build/native/natura-render --patch 0 --benchmark --seconds 60
build/native/natura-render --sequence 1 --seed 123 --seconds 10 --fade-out --out /tmp/moss-pocket.wav
node tools/render-sequencer.mjs
```

The CLI renders C++ basic patches, scheduled demo phrases or held notes. --param accepts a generated ID and physical value, for example --param filter.cutoff=800. --diagnostic selects the old test tone. --raw writes mono float32 parity data; --out writes stereo float32 WAV. It also supports --sequence INDEX, --midi-in FILE.mid and --midi-out FILE.mid through bounded C++ MIDI primitives; see SEQUENCER.md for conversion limits. It does not yet parse full preset/project files. Keep renders/ local; the current listening set is published under web/public/renders/m5/index.html.

The optional coefficient-design script requires NumPy 2.5.4 and SciPy 1.18.1 in a separate development environment; neither is a runtime or CI dependency.

## Repeatable core benchmark

With the native/WASM builds ready and npm run dev running:

```sh
BENCHMARK_CHROME=1 BENCHMARK_OUTPUT=renders/m3/benchmark.json node tools/benchmark-core.mjs
```

This runs the same silent worker used by /benchmark.html, then measures native CPU separately. Current catalog: eighteen dry patches plus the full effects/sequencer fixture, three trials, ten audio seconds of warm-up and sixty measured seconds per trial, 48 kHz High, 128-frame blocks. BENCHMARK_TRIALS accepts 1, 3 or 5. BENCHMARK_OUTPUT selects a JSON output path (default renders/m1/benchmark.json). BENCHMARK_CHROME=1 uses installed Chrome; otherwise the installed Playwright Chromium is used. PREVIEW_URL and PREVIEW_STORAGE_STATE support authenticated preview testing.

Keep the benchmark tab visible and avoid competing audio/CPU jobs while measuring. Timings from functional browser tests under parallel load must not be treated as acceptance measurements. The browser report includes its exact engine hash and raw trial times. Hardware must be verified separately; this does not establish the Apple M1 or physical-device requirements. The native CLI --warmup 10 option is valid with --benchmark and excludes warm-up from its measured duration.

For final browser verification, run TEST_STATIC=1 npm run test:e2e after npm run build. CI uses the built preview at port 5174; this prevents development reloads from interrupting a long worker measurement. The Milestone 5 five-browser suite has 160 checks. Run timing-sensitive browser measurements without concurrent parity/CPU workloads. TEST_CHROME=1 enables installed Chrome; EDGE_PATH enables an explicitly selected Edge executable. The short benchmark profile is for functional checks; use the standard duration for performance reports.

For a real-time acceptance run against built assets, use PREVIEW_URL=http://127.0.0.1:5174 SOAK_SAMPLE_RATE=48000 npm run test:soak. SOAK_CHROME=1 selects installed Chrome; SOAK_OUTPUT selects the report path. The default is a ten-minute eight-voice High C++ audition loop. SOAK_SEQUENCE=3 instead runs the actual River Chords sequencer fixture; M5 CI uses SOAK_EFFECT=9 for eight voices, the sequencer and all seven effects. The report pins source, engine hash, hardware, sample rate, engine clocks and available browser playback statistics; observations are saved before acceptance assertions. Short SOAK_SECONDS runs and the separate heavy/light diagnostic are setup/profiling checks, not replacements for the ten-minute run.

Native tests run in a separate CI job with BUILD_TESTING=ON. Browser/parity CI uses BUILD_TESTING=OFF for its renderer build; both jobs must pass. The virtual PulseAudio server and sink both use 48 kHz. The owner selected SOAK_ACCEPTANCE=engine-clock for CI, matching SPEC 11.4: full duration, zero missed quanta, zero host-clock divergence, no event/page errors. CI uses the ordinary virtual host buffer. Browser playback statistics are retained separately as true/false/unknown observations and do not establish M1/device acceptance.

The CLI defaults to SOAK_ACCEPTANCE=playback, which also requires available zero-underrun observations. Use that mode for strict hardware playback testing; the M1 check remains open. SOAK_OUTPUT_BUFFER_FRAMES=512 or 1024 is an explicit diagnostic host-buffer option; worklet blocks remain 128 and actual base/output latencies are recorded. SOAK_PROFILE=1 records browser/process and main-thread CPU counters; SOAK_WARMUP_SECONDS is optional and defaults to zero. Short setup/profile runs are not ten-minute acceptance runs. Early watchdog failures save available observations before failing. Nine policy tests ensure clock failures, short durations, errors and unavailable strict-playback statistics never pass.

The optional --fade-out flag ends an audition using the engine's existing ten-millisecond POWER fade. It keeps the requested file duration and finishes at zero, preventing a hard file cut. It is rejected for benchmarks; default raw/parity rendering is unchanged. The M4/M5 render generators verify both final samples are zero and records endingFadeMs in its metadata.

The --fx INDEX option loads one of ten portable effects fixtures. --stop-at SECONDS stops sequencer input within the requested file duration, allowing retained tails to render. node tools/render-effects.mjs produces the M5 listening room. Native/WASM parity includes the same ten fixtures at every rate/quality. Audio WASM memory is fixed at 64 MiB; the separate clock adapter remains 64 KiB.

Device-clock regression coverage rejects positive but stale output anchors, verifies a bounded context fallback and preserves already-announced timestamps through large observation outliers. MIDI input selection is idempotent for the connected ID. These are I/O correlation and receiver lifecycle tests; they do not replace physical MIDI or the M1 check.

CI separates native, functional/parity and soak jobs. Download effects-native-results, effects-results and effects-soak-results to collect the complete report. The fresh soak job keeps the same 600-second, 48 kHz High, eight-voice full-FX fixture, default output buffer and engine-clock policy. Its report includes a fixed eight-event watchdog history: kind 1 is a between-callback discontinuity, kind 2 a host-frame change inside a callback. A repeated frame followed by catch-up still counts two errors. Event-history objects are requested outside process().

## M9 guides and PWA

`npm run build` regenerates params/tokens/help, builds Vite, then emits a SHA-256 offline manifest and service worker. Every help page, seven PDFs, all 64 factory sounds, fonts, workers and both WASM binaries must exist. Do not package a new worker from partial output. `npm run docs:check` checks all 230 parameter descriptions/tips, the 64-preset guide, current PDF/source hashes and required page lengths. It is part of CI.

PDFs are committed release artifacts. Reauthor with the permissive bundled ReportLab/pypdf runtime and existing OFL fonts as described in tools/docs/README.md, then render every page with Poppler. Vercel and ordinary CI need no Python document libraries. `node tools/render-documentation.mjs` validates the eight recipe documents through the native engine and creates the M9 listening archive. `node tools/parity-library.mjs` compares both document canonicalization and every guide WAV with the standalone WASM engine.

Use a production preview (`npm exec vite preview -- --config web/vite.config.ts --port 5174`) for offline testing. A development Vite server has no release service worker. After a release update, save, close every Natura window and reopen; this is deliberate lifecycle behavior, not a stalled build.


To prepare a custom-tuned document with the same C++ parser as the browser, run `build/native/natura-library tune input.natura scale.scl map.kbm > tuned.natura`; use `-` for an omitted scale or map. `node tools/parity-tuning.mjs` checks parser/canonical and stereo render parity across four sample rates and three qualities, including silent unmapped notes. Original fixtures are in tests/fixtures/tuning.
