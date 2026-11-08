# Engineering decisions

## 2026-11-07 · Milestone 0

- Scope: Foundation only. Implement a diagnostic sine, POWER, parameter control and telemetry. The playable voice starts in Milestone 1. Phase 2 remains gated.
- Environment: isolated Codex-managed worktree, branch codex/m0-foundation, based on main at 8ed1b7bfe9acad515171e35c87efd847e4ee929b. Managed worktrees keep development separate from the primary checkout ([official OpenAI documentation](https://learn.chatgpt.com/docs/environments/git-worktrees)).
- Host: Vercel, selected by the owner. Use preview deployments only; an unlisted URL satisfies the spec's preview access option. Do not create a production release.
- Audio host: a hand-written AudioWorkletProcessor with a standalone Emscripten WASM module. Compile the module on the main thread, instantiate and preallocate views before processing, and keep process() free of allocations and messages.
- Audio ABI: C functions around one static Engine. Fixed 16 MiB WASM memory, memory growth disabled, 64 KiB stack, 128-frame worklet views. Native engine supports blocks 0 to 4096 (zero is a safe no-op), 44.1 to 192 kHz. No fast-math; floating-point contraction disabled.
- Diagnostic sine: range-reduced polynomial evaluated identically natively and in WASM. This is an audio-path fixture, not the later band-limited oscillator implementation.
- Queues: one bounded SPSC SharedArrayBuffer ring in each direction. Payload publication precedes atomic write-index publication. Full command queues reject changes with a visible error; telemetry may drop old observations by refusing a full queue. No audio depends on telemetry delivery.
- Fallback: MessagePort control messages only on user events; telemetry requested at at most 20 Hz outside process(). A warning explains that control latency is less predictable. No messages are sent by process().
- POWER: audio context created only from a user gesture. A C++ 10 ms gain ramp precedes suspension. The JavaScript lifecycle wait does not schedule musical events.
- Parameters: define only implemented controls now. Stable IDs test.frequency and master.volume are generated to C++, TypeScript and docs. Future parameters are added with their implementation; no fake controls.
- EngineBridge: expose implemented capabilities only, grow the typed contract as features arrive. beginGesture/endGesture track UI gesture lifecycle; browser-host automation is not yet available.
- Design: a plain diagnostic UI using a small subset of the specified tokens and self-hosted fonts. Final knob art, wordmark, full token generator, themes and panel remain Milestone 6.
- Dependencies: Svelte 5 (MIT), Vite and its official Svelte plugin (MIT), TypeScript 6 (Apache-2.0), svelte-check (MIT), Vitest (MIT), Playwright (Apache-2.0), Node types (MIT), and Fontsource font packages (SIL OFL-1.1). Exact versions are locked in package-lock.json. TypeScript 6 matches svelte-check's supported peer range.
- Native tests use Catch2 v3.8.1 (BSL-1.0). CMake (BSD-3-Clause), Ninja (Apache-2.0), Python (PSF-2.0), Node.js (MIT with bundled third-party notices), Emscripten 4.0.23 (MIT/NCSA plus LLVM notices), and Vercel CLI (Apache-2.0) are development tools.
- License ambiguity: the spec explicitly requires Playwright and TypeScript, both Apache-2.0. Treat its parenthesized license list as examples of permissive licenses; accept Apache-2.0 and permissive toolchain licenses. Disallow copyleft dependencies. Record locked transitive packages and their notices automatically in THIRD_PARTY.md and docs/licenses/npm-notices.txt; check this in CI.
- Render CLI starts with diagnostic --sr, --seconds, --block, --raw, --out and --benchmark flags. Preset, project and MIDI input are introduced with their engine implementations.
- Dependency audit adjustment: Vite 8 brought an MPL-2.0 CSS tool. Pin Vite 7.3.7 and its compatible Svelte plugin 6.2.4 to keep the lock inventory permissive. A low-severity deepmerge development-tool advisory has no upstream fix; the tool handles trusted local config and is absent from the runtime app.
- Vercel linking connected the private GitHub repository. Preview builds compile WASM from source with tools/build-preview.sh; no engine binary is committed and no personal Vercel token is added to GitHub Actions. Branch pushes trigger the hosting preview build alongside Foundation CI.
