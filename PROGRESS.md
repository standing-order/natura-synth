# Natura Synth progress

## Milestone 0 · Foundation · In progress

Owner: DJ Natural Selection. Phase 1 only. Stop for human review when this milestone passes.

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

### Verified locally

- Native Catch2: 4 cases pass, including zero rendering allocations and block independence at all four sample rates.
- Vitest: 3 tests pass (queue wraparound/overflow, malformed queue, text contrast).
- Svelte/TypeScript: zero errors and warnings. Web production build passes.
- Browser: 6 Playwright checks pass in Chromium, Firefox and WebKit; 2 more pass in installed Google Chrome. POWER, mute, resume, controls and MessagePort fallback are exercised.
- Native/WASM parity: bit-identical at 44.1, 48, 96 and 192 kHz (0 sample difference).
- Diagnostic CPU: 60 seconds rendered in 0.0127978 seconds on Apple M3, approximately 0.02133% of one core by elapsed/audio time. Full synth CPU is not yet measurable.
- License inventory: all 119 locked npm entries have approved permissive licenses and portable notices.
- Listening render: renders/m0/foundation-220.wav and INDEX.md; a published copy is in web/public/renders/m0/.

### Pending before milestone completion

- Edge browser validation, remote GitHub Actions result and working Vercel preview URL.
- Human listening feedback. Windows and physical audio-device checks have not been performed.

### Known issues

- Three low-severity npm audit entries derive from development-tool deepmerge use; no upstream fix is offered. No high or critical findings. This code is not in the shipped runtime.
- The preview contains a diagnostic sine only. The production sound engine and complete hardware QA matrix are not yet implemented.
