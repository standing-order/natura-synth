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

Run npm run dev in one terminal; run npm run test:parity in another. The parity harness checks eight C++ patches at 44.1, 48, 96 and 192 kHz in both High and Ultra: 64 native/WASM pairs. Native uses 17-frame blocks and WASM uses 128.

On headless Linux, start PulseAudio with a null sink before browser tests. Firefox needs an output backend for its real AudioContext. The workflow records the commands. This is test infrastructure and is never shipped with Natura.

After dependency changes, run node tools/check-licenses.mjs --write and review the generated license files before committing. CI runs npm run licenses without writing.

```sh
build/native/natura-render --catalog
build/native/natura-render --patch 1 --demo --sr 48000 --quality ultra --seed 123 --out /tmp/deep-current.wav
build/native/natura-render --patch 0 --benchmark --seconds 60
node tools/generate-core-renders.mjs
```

The CLI renders C++ basic patches, scheduled demo phrases or held notes. --param accepts a generated ID and physical value, for example --param filter.cutoff=800. --diagnostic selects the old test tone. --raw writes mono float32 parity data; --out writes stereo float32 WAV. It does not yet parse preset/project files or MIDI. Keep renders/ local; the generated listening set is published under web/public/renders/m1/index.html.

The optional coefficient-design script requires NumPy 2.5.4 and SciPy 1.18.1 in a separate development environment; neither is a runtime or CI dependency.

## Repeatable core benchmark

With the native/WASM builds ready and npm run dev running:

```sh
BENCHMARK_CHROME=1 node tools/benchmark-core.mjs
```

This runs the same silent worker used by /benchmark.html, then measures native CPU separately. Default: eight patches, three trials, ten audio seconds of warm-up and sixty measured seconds per trial, 48 kHz High, 128-frame blocks. BENCHMARK_TRIALS accepts 1, 3 or 5. BENCHMARK_OUTPUT selects a JSON output path (default renders/m1/benchmark.json). BENCHMARK_CHROME=1 uses installed Chrome; otherwise the installed Playwright Chromium is used. PREVIEW_URL and PREVIEW_STORAGE_STATE support authenticated preview testing.

Keep the benchmark tab visible and avoid competing audio/CPU jobs while measuring. Timings from functional browser tests under parallel load must not be treated as acceptance measurements. The browser report includes its exact engine hash and raw trial times. Hardware must be verified separately; this does not establish the Apple M1 or physical-device requirements. The native CLI --warmup 10 option is valid with --benchmark and excludes warm-up from its measured duration.

For final browser verification, run TEST_STATIC=1 npm run test:e2e after npm run build. CI uses the built preview at port 5174; this prevents development reloads from interrupting a long worker measurement. The final local five-browser suite passes 25/25 checks.
