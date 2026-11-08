# Architecture

The browser sends controls through EngineBridge → WebEngineBridge → a command ring → AudioWorklet → the C ABI → engine/.

The portable C++20 Engine owns sound, parameter validation, per-sample smoothing, mono note priority, sample-offset events and basic patches. MonoVoice owns three band-limited oscillators, noise, nonlinear mixer, implicit ladder, two ADSRs, VCA, master drive, limiter, decimation and DC blocking. High runs the complete voice 4x; offline Ultra runs 8x. The two-channel output is currently the same mono voice.

The same Engine links into natura-render and Catch2. Emscripten compiles it to one standalone SIMD WASM module. No browser APIs appear in engine/. Native and WASM builds disable fast-math and floating-point contraction. Parameters and signal-flow group order are generated from params/parameters.json; shipped IDs remain stable.

EngineBridge receives the immutable C++ patch and audition-key catalogs at initialization. The UI presents those values; note numbers, demo timing, patch defaults and DSP remain in C++. UI slider normalization is presentation only. The later preset/project format and editable sequencer are not part of this bank.

Each worklet callback reuses fixed output and telemetry views. Meters and scope cross a second ring, then requestAnimationFrame paints the DOM/SVG imperatively. The fallback uses MessagePort commands on user events and UI-requested telemetry outside process(); musical events are never scheduled with browser timers.

All processing storage is fixed before POWER starts. The render callback contains no allocation, locks, exceptions, logging, system calls or messages. Tests count C++ allocations during notes, parameters, patch loading and rendering. Patch swaps reuse an old voice and values snapshot for a 10 ms crossfade; rapid swaps keep the latest pending request.
