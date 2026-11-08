# Natura Synth progress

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

Technical Foundation exit criteria pass. Stop here and wait for "continue", as required by SPEC.md section 12.1 rule 4. Milestone 1 has not started.

Listen with your usual interface or wired headphones:

- Is the 220 Hz tone steady and free of crackles?
- Does POWER fade quietly to and from silence?
- Do the frequency sweep and master-volume changes sound smooth?

Record feedback in docs/SOUND_REVIEW.md. Windows and physical audio-device checks remain unperformed; automated WebKit is not a claim of Safari hardware verification.

### Known issues

- Three low-severity npm audit entries derive from development-tool deepmerge use; no upstream fix is offered. No high or critical findings. This code is not in the shipped runtime.
- The preview contains a diagnostic sine only. The production sound engine and complete hardware QA matrix are not yet implemented.
