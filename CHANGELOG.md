# Changelog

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
