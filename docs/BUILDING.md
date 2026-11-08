# Build Foundation

Use Node.js 22.12 or later, Python 3.10 or later, CMake 3.24 or later, Ninja and a C++20 compiler. Local helper tools live in ignored .tools/; they are not installed system-wide.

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

Run npm run dev in one terminal; run npm run test:parity in another. The parity harness renders 44.1, 48, 96 and 192 kHz in headless Chromium and compares against native output rendered with 17-frame blocks. Keep renders/ local; the published listening files are copied to web/public/renders/.

On headless Linux, start PulseAudio with a null sink before browser tests. Firefox needs an output backend for its real AudioContext. The workflow records the setup commands. This is test infrastructure, not a simulated engine or a shipped dependency.

After dependency changes, run node tools/check-licenses.mjs --write and review both generated license files before committing. CI runs npm run licenses without writing.

The native CLI supports diagnostic tone renders:

```sh
mkdir -p renders/m0
build/native/natura-render --out renders/m0/foundation-220.wav --sr 48000 --seconds 2
build/native/natura-render --benchmark --seconds 60
```

Audio is stereo 32-bit float WAV. --raw writes the left channel as float32 for parity. This milestone does not parse presets, projects or MIDI yet.
