# Changelog

Notable changes are grouped by release using Added, Changed and Fixed. Preview releases remain Phase 1 engineering builds.

## M10 offline reopen · 2026-11-15

- Serve the verified offline home page directly from Cache Storage in browsers with static service worker routes. The browser can reopen Natura while its previous worker is shutting down. Repair offline files also restores this cached page. [Private preview](https://natura-synth-26r90d3g1-campus-chaos.vercel.app/).

## M10 Help loading fix · 2026-11-15

- Wait for the guide data before enabling the guide picker and search. You can close Help while it loads. If loading fails, Help tells you how to retry. [Private preview](https://natura-synth-d0yupn6vu-campus-chaos.vercel.app/).

## M10 FX verification · 2026-11-13

- Keep application 65766d1 unchanged after three CSS probes fail to establish useful layer-cost reductions; no sound or design change.
- Fresh eight-tab UI CPU is 4.00240–5.13549%, FX above five. Ten-minute FX UI average is 4.70554%; no code-improvement claim.
- Retain the new local Mac output failure: two underruns / 0.04625 seconds despite a 600.512-second clock pass. Preserve all older failed observations.
- Freshly verify 190 local files against the existing CI artifact; reuse exact-runtime CI/earlier functional checks, with no new test-run claim. Feature deferrals remain pending written approval. [Report](docs/measurements/M10_FX_IDLE.md).

## M10 transport readout candidate · 2026-11-13

- Isolate transport text in its fixed output slot: no transport document-root layouts in the diagnostic trace; preserve ordinary selectable/status text, typography, alignment and update rates.
- Add six count-in/play/stop theme/zoom regressions. All 90 focused checks pass in five local browsers; exact-source CI passes 153 native, 261 browser and 38 unit checks, parity and clock gate. All 190 selected package files match.
- CPU gain is not established: paired MOD median 4.74305% to 4.83575%, 1.954% higher. Sustained MOD-view UI CPU is 4.36534%; the short FX observation remains above five percent.
- Local 600.298667-second run has zero reported headless underruns; retain the separate CI Linux output failure (98 / 1.045265 seconds) beside its successful clock gate and all earlier failures.
- [Ready private preview](https://natura-synth-piber6aeo-campus-chaos.vercel.app/) requires normal Vercel sign-in; hosted UI remains unverified. Sound, 17 historical WAVs and visual design are unchanged. M10 acceptance stays open; no Phase 2 work. [Report](docs/measurements/M10_TRANSPORT_READOUT.md).

## M10 live-graphics layer candidate · 2026-11-13

- Let the browser choose layers for the scope, modulation dots, source/output meters and lamp. Preserve drawing/update rates and sound; reject the inconclusive transport-containment experiment.
- Three alternating M3 FX pairs improve median UI CPU 6.26824% to 5.30823%, 15.315% lower. The sustained local observation is 4.77349%; three short tab observations remain above five percent.
- All 60 focused checks pass in five local browsers, plus 38 unit tests and the 600.234667-second local clock gate. All three exact-source CI jobs pass: 153 native cases, 243 Linux browser checks, exact parity and clock gate. All 190 compared local/CI release files match the SHA-verified artifact.
- [Ready private preview](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/) retains sign-in; hosted UI check was interrupted and stays open. Keep the new Linux output failure (15 / 0.15999 seconds), previous failures and all M10 reference/listening/visual gates visible.
- Engine/native renderer and all 17 WAV hashes are unchanged. No Phase 2 or visual redesign work. [Measured report](docs/measurements/M10_UI_LAYERS.md).

## M10 UI performance and focus candidate · 2026-11-12

- Contain the waveform/layout work, composite live modulation separately and skip offscreen FX contents without lowering graphics/text update rates.
- Fix guide-frame blur incorrectly cutting held MIDI when focus returns to Close. Preserve actual window-blur panic and keyboard release.
- Preserve the 404/405 initial sweep; final source passes 145 focused checks in five browsers, 38 unit tests and the 600.363-second headless clock gate.
- Repeated local FX UI medians improve 6.51236% to 5.90649%; the final long-run UI observation is 5.57506%. The five-percent budget remains open.
- [Immutable private preview](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/); signed-in Chrome confirms panel, Help and Ready offline. [CI attempt 2](https://github.com/standing-order/natura-synth/actions/runs/43175594531/attempts/2) passes all three jobs after billing was cleared: 153 native, 243 Linux browser, 38 unit checks and exact native/WASM parity; all 190 selected release files match.
- Preserve the new Linux virtual-output failure (12 underruns / 0.12799 seconds) beside the passing 600.469333-second engine-clock gate and all historical failures.
- Engine, parameters, dependency lock and all 17 listening WAVs are unchanged. UI CPU, visual design, M1, physical/browser and listening/groove acceptance remain open; no Phase 2 work.

## M10 tuning candidate · 2026-11-11

- Add Scala and KBM import in C++, atomic paired-file validation, silent gaps, tuned keytracking, portable tuning persistence and one-gesture 12-TET/reference/master-tune reset with undo.
- Add the TUNE import panel, 60 native/WASM tuning comparisons, browser save/reset/undo tests, two original listening comparisons and refreshed manual guidance.
- Keep all existing Phase 1 listening, hardware, MTS-ESP, live CPU and visual acceptance items open. No Phase 2 work.

[Frozen tuning preview](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/) · [tuning listening comparisons](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/renders/m10-tuning/) · [exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43155160184). CI and local functional checks pass; UI CPU, failed Linux output diagnostics and all owner/hardware acceptance items remain open. See PROGRESS.md for measured results and evidence boundaries.

## Unreleased · M10 dial-in candidate · 2026-11-11

### Fixed

- Reselecting the active MIDI clock output keeps its connection, pending timestamps and running transport. A removed/disconnected picker choice is rejected before the working port is changed, and the visible selection is restored.

### Added

- A Mac tester/listening page with fifteen unchanged hash-checked original reference clips, individual verdicts for all 64 factory sounds, groove/issue notes, local draft persistence and an explicit review JSON download. Nothing is transmitted or approved automatically.
- A reproducible eight-tab UI profiler with raw CPU/frame/audio observations, an explicit SPEC 12.3 acceptance ledger and updated manual-check boundaries.

### Preview deployments

- [744912f immutable M10 candidate](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/) · [listening and tester round](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/renders/m10/), Ready / Preview, 2026-11-11. Normal signed-in Chrome confirms the panel, Help and Ready offline; anonymous access retains Vercel sign-in. Final report-only updates preserve this application.

Exact-source CI is green: 146 native / 234 browser / 38 unit checks, exact parity and zero missed clock quanta over 600.405333 seconds. Preserve local 389/390, the isolated WebKit late pulse, six M3 tabs above five percent and the failed 136-underrun Linux output diagnostic.

M10 remains open for its acceptance ledger, including UI CPU, missing tuning/live-CPU prerequisites, physical/reference-device checks and explicit owner sound/groove/visual review. No Phase 2 work and no audio/DSP/dependency change.

## [0.9.0] - 2026-11-11 - Docs and offline preview

### Added

- Searchable built-in help and seven Markdown/PDF guides: Quick Start, User Manual with all 230 parameters, Sound Design, Groove, all 64 presets, MIDI chart and Tester Guide.
- Eight original native sound-design recipe renders and downloadable source presets.
- Installable PWA with a verified static cache, disconnected playback/help/files/benchmark, cache repair and updates that wait for all sessions to close.
- Settings for measured base/output latency, device rate and capability-based audio input/output selection, silent offline CPU observations and privacy-conscious Copy system info.
- IndexedDB display-preference storage with migration and a startup mirror.

### Changed

- Replace 148 generic parameter descriptions/tips with practical text in the single parameter source. Preserve every sound identity/range/default and all non-prose metadata.
- Extend native/WASM parity and browser coverage to guide recipes, failed installs, cache eviction/repair and safe worker updates.
- Keep final visual design, M1 reference and physical-device/listening approval open.

### Preview deployments

- Validated release: [6981d20 immutable preview](https://natura-synth-a1la4vzjr-campus-chaos.vercel.app/), 2026-11-11. All three exact-source CI jobs pass; 146 native, 225 browser and 38 unit tests. Final report-only changes preserve these application bytes.
- Initial M9 candidate: [660d4f6 preview](https://natura-synth-5qzj9a9dj-campus-chaos.vercel.app/), 2026-11-11.
- Complete-reference candidate: [M9 branch preview](https://natura-synth-git-codex-m9-docs-offline-campus-chaos.vercel.app/), 2026-11-11. Replaces all remaining label-only descriptions and repeated tips; no sound or timing change.
- Help-focus correction: the same branch preview, 2026-11-11. Prevents the embedded guide from triggering global panic while retaining app-blur safety.
- Recipe-accuracy candidate: the same branch preview, 2026-11-11. Clarifies protected preset clock/quality and corrects held-chord, adjacent-slide and lock-region instructions against the existing sequencer.

### Fixed

- Entering Help preserves held MIDI/computer notes; key releases inside the guide reach the engine and genuine app blur retains panic behavior.
- Load with pattern restores the demo's sequencer-enable state; ordinary sound loading still keeps the active rhythm.
- Guide selector labels and Escape handling remain usable inside the Help dialog.

## [0.1.0] performance follow-up · 2026-11-08

- Silent eight-patch worker benchmark, cancellation/retry and downloadable reports with exact engine hashes.
- Reusable browser/native benchmark tool with matching warm-up and raw trial times.
- Engine audio is unchanged. The owner kept M1 reference performance open because no M1 is available.

## [0.1.0] · 2026-11-08 · Embryo Core voice preview

- Three quartic BLEP/BLAMP oscillators, morphing waves, hard sync and through-zero FM.
- Saturating mixer, four-mode nonlinear ladder, bass compensation, two ADSRs with three curves and VCA.
- Sample-scheduled mono notes, priorities, glide, panic and 10 ms patch crossfades.
- Generated controls, C++ patch bank, eight original listening renders and browser listening page.
- Measured spectral, envelope, stability, allocation, block and parity checks; see docs/CORE_VOICE.md.

## [0.0.0] · 2026-11-08 · Embryo Foundation preview

### Added

- Foundation C++/WASM diagnostic engine, generated parameters and plain Svelte control UI.
- POWER-gated AudioWorklet, shared queues, fallback transport and live diagnostics.
- Native, browser, parity and license validation harnesses.

### Validation

- Native/WASM output is bit-identical at 44.1, 48, 96 and 192 kHz.
- Linux CI passes; ten hosted browser checks pass.
- Private authenticated Vercel preview and diagnostic listening WAV are available.
