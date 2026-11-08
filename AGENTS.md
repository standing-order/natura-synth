# Natura Synth working rules

Source: SPEC.md section 12.1. Read SPEC.md before milestone work.

1. Reread the relevant SPEC.md sections before each milestone. The spec beats your assumptions. Where it is ambiguous, choose what best serves sound quality, clarity and Phase 2 portability, record the choice in `DECISIONS.md`, and keep going.
2. Build Phase 1 only. Never start section 13 until the user writes "Start Phase 2".
3. Work on one milestone at a time. A milestone is done only when CI is green, all tests pass, the preview is deployed, the renders exist, and `PROGRESS.md` is updated.
4. End every milestone with a report: what was built, the preview link, test results with measured numbers, CPU figures, known issues, the render index and a listening checklist. Then stop and wait for "continue".
5. Make small commits with clear messages. Never commit secrets, tokens or keys.
6. A milestone marked done contains no stubs or TODOs in its shipped code paths. If something must wait, list it under "Deferred" in `PROGRESS.md`.
7. Sound, timing and patch logic live in C++ `engine/`. TypeScript never computes them. The UI reaches the engine only through `EngineBridge`.
8. Define every parameter once in `parameters.json`. Never duplicate ranges or names elsewhere.
9. Measure, don't guess. Every DSP or timing change comes with a new or updated test or measurement.
10. The real-time rules and performance targets in section 2 are hard requirements, not goals.
11. Use only design tokens in the UI. No ad-hoc colors, fonts or sizes.
12. Add no dependency without a permissive licence and a `DECISIONS.md` entry. Never use another company's trademarks or anyone's copyrighted audio, artwork or code.

