# Architecture

The browser sends controls through EngineBridge → WebEngineBridge → a command ring → AudioWorklet → the C ABI → engine/.

The portable C++20 Engine owns sound, parameter validation and per-sample smoothing. It writes preallocated stereo buffers. The worklet copies those buffers into the browser's output. It publishes meters and scope samples to a second ring; requestAnimationFrame reads that ring and paints the DOM/SVG directly.

The same Engine links into natura-render and the Catch2 suite. Emscripten compiles it into one standalone WASM module; no browser API appears in engine/. Native and WASM builds disable fast-math and contraction.

The fallback replaces ring transport with MessagePort commands and UI-requested telemetry. Musical scheduling is never implemented with browser timers. Foundation commands land at quantum boundaries; sample-offset note and transport events arrive with later milestones.

All processing storage is fixed before POWER starts. The render callback contains no allocation, locks, exceptions, logging, system calls or messages. The C++ engine is tested with an allocation counter. The worklet callback is inspected and exercised in browser tests.
