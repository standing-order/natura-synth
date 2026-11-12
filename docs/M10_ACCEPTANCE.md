# Milestone 10 candidate acceptance

Milestone 10 is in progress. This is the Phase 1 bug-bash and tester candidate, not a release sign-off. The owner authorized this pass after M9 and kept visual design deferred. Do not start Phase 2.

## Evidence rules

Record the exact commit, engine hash, browser/version, operating system, device and observed result. A machine check cannot stand in for listening approval, a physical device, a different OS or reference hardware. Keep failed observations beside later results. The owner-selected headless engine-clock gate remains the CI gate; output underruns remain separately visible.

The starting application is M9 `6981d207cfc3c5ac55f90191845753cb84fa6abf`, with its report at `2c27769`. Its three CI jobs pass: 146 native cases, 225 browser checks, 38 unit tests, exact native/WASM parity and a 600.512-second clock soak. The virtual output failed with 18 underruns / 0.191985 seconds. Those are starting evidence, not fresh M10 results.

## SPEC 12.3 ledger

| Requirement | Current evidence | Acceptance still needed |
| --- | --- | --- |
| Current Chrome, Edge and Firefox on macOS and Windows; Safari without MIDI; zero output underruns | Automated macOS/CI coverage; M9 has zero missed engine quanta | Refresh candidate browser results; actual Windows/Safari and physical output; retain failed Linux virtual output |
| Every test in 11.2–11.4 passes in CI | M9 full CI green, including exact parity and headless clock | Exact candidate CI; visual baselines await owner approval; physical clock loopback remains separate |
| Sections 3–9 work, or have written deferral approval | Core sound, modulation, sequencing, FX, library, capture, Help and offline workflows have automated coverage | Scala `.scl`/`.kbm`, MTS-ESP and live AudioWorklet CPU remain absent prerequisites; do not infer approval to defer them from continuation |
| At least 64 fit factory presets, each approved by DJ Natural Selection | 64 recipes / 128 C3-and-demo fitness auditions pass | All 64 individual listening decisions in `SOUND_REVIEW.md` |
| Sequencer timing and groove approved | Native sample timing, MIDI and export checks | Explicit producer groove verdict |
| Projects save, load, back up and export WAV/MIDI | Native/browser/byte-parity coverage | Candidate browser regression and hands-on file round-trip |
| Phase 1 documentation complete, every parameter documented | Seven guides / 105 pages; 230/230 parameters and 64/64 preset entries | Recheck source/PDF hashes; tester clarity feedback |
| Engine portable, native/WASM parity, UI through EngineBridge | Fixed-memory standalone WASM and exact parity; C++ owns patch/sound/timing | Candidate boundary review; no Phase 2 host work |

## Performance pass

Run `tools/profile-ui.mjs` against a built preview with no concurrent builds, tests or renders. Defaults: installed Chrome, 1280 × 800, Classic, full-FX fixture 9, 48 kHz High 4x; fresh contexts, ten warm-up and thirty observed seconds per Deck tab. Save raw CDP ThreadTime and TaskDuration separately, actual scope mutations, RAF intervals, audio frames, watchdog/errors and output statistics. A sub-five-percent M3 observation does not close the unavailable M1 requirement or establish physical 60 fps.

M9's matched native M3 observations are 2.33193% mono / 20.5578% full FX, unchanged engine hash `563cbc5d1f93d20ba04a8cba9d2b632a513153f9fb91f7b8fca59bde49189032`. The musical full-FX fixture varies 4–8 voices. UI-only changes require proof that the engine and listening bytes are unchanged; do not rerun native CPU merely to replace these numbers.

## Twenty-minute tester round

Use your usual desktop browser and wired output at a comfortable level. Export an existing project/library backup before moving preview addresses. Do not clear site storage as part of this round.

1. **First note and navigation:** flip POWER, wait for ON, play a chord, change Deck tabs and drag Drive Mix continuously. The thumb follows you and the card stays put. Try one typed value and reset.
2. **Notes and Help:** hold a computer key, open Help and click Search. The note continues. Release the key inside Help; it stops. Search for Cutoff, follow its explanation and download a PDF.
3. **Groove:** load Tar Pit with its demo and run it. Compare straight timing with 57% swing at 92 BPM. Try an adjacent slide/accent, a ratchet and a Fill. Stop; listen to the tail. State whether the pocket feels convincing.
4. **State:** change a macro and one sequencer step. Save a project, export it, reopen the downloaded file, then compare the macro/step. Record audio and save its WAV; export MIDI separately. Reopen a library ZIP in a fresh test profile only if you choose.
5. **Offline:** wait for Settings → Ready offline. Disconnect, reload the same origin/profile and try a factory demo, Help and file export. Reconnect before changing addresses. The online listening archive is excluded from the offline download.
6. **Report:** choose Settings → Copy system info. Add exact steps, expected/actual behavior, browser/OS and the output/MIDI setup. A failed clipboard leaves selectable text. Share a project only when you choose. Never include sign-in data.

Record returned feedback in `SOUND_REVIEW.md`, with one issue per row: date, source, preset/pattern, setup, steps, observation, expected result, reproduction, measurement/regression, fix and retest. Only the named owner can approve the individual factory sounds and final groove. A tester report is not a visual redesign request.

## Stop conditions

M10 cannot be marked done while any SPEC 12.3 requirement above remains open. Finish all available engineering checks, deploy the concrete candidate, provide render links and invite the specific hands-on review. Keep the M1 check open as the owner requested. Obtain explicit written scope decisions for absent features; continuation alone is not a waiver. Visual work remains deferred until the owner returns to it.
