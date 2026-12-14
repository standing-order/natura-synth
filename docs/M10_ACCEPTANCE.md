# Milestone 10 candidate acceptance

Milestone 10 is in progress. This is the Phase 1 bug-bash and tester candidate, not a release sign-off. The owner reopened visual design on December 14. The Perform and Design views are candidates for review. The November evidence below describes earlier builds. Do not start Phase 2.

## December 14 instrument candidate

[Play the preview](https://natura-synth-exriiog6w-campus-chaos.vercel.app/) · [Review the views](INSTRUMENT_REVIEW.md) · [Measurements](measurements/m10-instrument.json) · [CI](https://github.com/standing-order/natura-synth/actions/runs/49239387197)

Source `02f479f` adds Perform and Design, both Strata finishes, the new Deck and an engine fix for editing a stopped song. The recordings and presets retain their original audio. The local browser, native, document and parity checks pass. The UI still exceeds 5% of one core in every observed M3 view. The engine clock passes 600.427 seconds. The Linux virtual output records 125 underruns and the job fails on GitHub artifact storage. Keep visual and sound review, physical devices, the M1 measurement and CI open. The previous CI and device results below describe earlier revisions.

## Evidence rules

Record the exact commit, engine hash, browser/version, operating system, device and observed result. A machine check cannot stand in for listening approval, a physical device, a different OS or reference hardware. Keep failed observations beside later results. The owner-selected headless engine-clock gate remains the CI gate; output underruns remain separately visible.

The starting application is M9 `6981d207cfc3c5ac55f90191845753cb84fa6abf`, with its report at `2c27769`. Its three CI jobs pass: 146 native cases, 225 browser checks, 38 unit tests, exact native/WASM parity and a 600.512-second clock soak. The virtual output failed with 18 underruns / 0.191985 seconds. Those are starting evidence, not fresh M10 results.

## Help loading fix and offline reopen

The Help picker and search enable after guide data arrives. The delayed-data test reproduces the earlier failure and passes in five local browser projects and in Windows Chrome and Edge. Both Windows browsers also pass the cached Help workflow. The Help build exposed the rapid reopen stall. Closing all Natura windows and pausing briefly allowed the update to activate in that comparison. [Browser evidence](measurements/m10-help-offline-review.json) · [Help preview](https://natura-synth-d0yupn6vu-campus-chaos.vercel.app/).

The Help build passes 156 native checks, 3 relay checks and the assigned Linux engine-clock gate. Its first Linux browser run passes 275/276, with a Firefox WAV timeout. The retry passes all 276 browser checks before the verify job reaches its 45-minute limit during parity. Its 198 sampled release files match the local build byte for byte. [Linux CI retry](https://github.com/standing-order/natura-synth/actions/runs/43695611873/attempts/2) · [Clock report](measurements/m10-help-ci-soak.json) · [Release hashes](measurements/m10-help-build-parity.json).

The standalone job passes parity and both native CPU benchmarks against the same browser artifact. All 396 stereo comparisons and all MIDI, document, export and tuning comparisons are bit-identical. The combined Help CI run remains cancelled at its time limit. [Standalone parity CI](https://github.com/standing-order/natura-synth/actions/runs/43702232122) · [Measured results](measurements/m10-help-ci-parity.json).

Normal signed-in Chrome opens the private Help preview, reports active isolation and Ready offline, selects the User Manual and completes the silent engine benchmark. Installed Safari 26.4 downloads a non-silent 24-bit offline WAV, standard MIDI and a project. It reimports and re-exports the 16-pattern project byte for byte. The installed Safari file checks are complete for the verified package. [Release verification](measurements/m10-release-verification.json).

The offline reopen candidate serves the home page directly from the verified cache in browsers that support the route. Chrome and Edge pass all 36 Windows Server reopen trials, including 12 immediate offline trials. Six traces confirm direct cache delivery. The signed-in private deployment reports Ready offline, advances the audio frame count with the transport stopped, and serves the exact manifest. Installed Safari confirms Ready offline and reimports the project. [Private preview](https://natura-synth-26r90d3g1-campus-chaos.vercel.app/) · [Windows verification](https://github.com/standing-order/natura-synth/actions/runs/43749907080) · [Evidence](measurements/m10-release-verification.json).

All three CI jobs pass for the offline reopen candidate. The checks cover 156 native cases, 276 browser tests and exact native and WASM parity. The headless engine clock passes over 600.448 seconds with zero missed blocks. The Linux virtual output reports three underruns. [Full CI](https://github.com/standing-order/natura-synth/actions/runs/43749822165) · [Measured results](measurements/m10-release-verification.json).

## Windows Server browser review

The verified latency package passes 32 of 33 functional tests in installed Chrome and 31 of 33 in installed Edge. Both ten-minute engine and browser-counter checks pass with zero reported underruns. Both browsers timed out on the offline update's first reopen. Edge also missed a Help selection made before its data arrived. Playwright Firefox passes six of 33 checks and stalls at POWER. The follow-up VM has zero audio endpoints and reproduces the stall in plain Web Audio. Firefox desktop playback with an endpoint and physical output remain open. [Windows results](measurements/m10-windows-review.json).

## Live Settings latency candidate

The unchanged build passes all 13 focused Edge checks on an awake Mac. The earlier six timeouts and their repeats overlapped clamshell and maintenance sleep. The installed Windows matrix and physical output checks remain open. [Edge retest](measurements/m10-edge-retest.json).

The 48 kHz High Edge soak on the M3 passes 601.515 seconds with all effects active, zero missed blocks and zero reported headless output underruns. Main-thread CPU is 4.71% in the FX view. [Edge soak](measurements/m10-edge-soak.json).

Safari 26.4 on macOS 15.7.5 played Tar Pit without MIDI, advanced the master capture timer and opened the Cutoff guide. Safari requested site permission at WAV save, leaving installed-browser downloads and reimport unverified. The revised Settings reports the live total from both components. The installed-Safari retest shows 30.79 ms total at 48 kHz and zero observed quantum gaps before power-off. All five browser projects pass the targeted latency regression. Six portable Edge timeouts recur across both builds. [Browser evidence](measurements/m10-latency-browser.json) · [Private preview](https://natura-synth-hfmutc4eg-campus-chaos.vercel.app/).

All three CI jobs pass for the latency build, including 273 browser checks and native/WASM parity. All 198 compared files match the verified artifact. The Linux engine-clock gate passes over 600.384 seconds, while its virtual output reports 119 underruns totaling 1.269 seconds. [CI summary](measurements/m10-latency-ci.json) · [Linux soak](measurements/m10-latency-ci-soak.json).

Two 30-second M3 Chrome FX observations measure 5.96% and 5.54% main-thread CPU, with a 5.32% baseline between them. Each exceeds the five-percent target. All three have startup underruns and zero additional underruns in the measured windows. [FX profiles](measurements/m10-latency-fx-profile.json).

## Header CPU meter candidate

The header CPU meter is deployed at `2de313399302050651b9e277d1b8c53b2d3d21c7` and shares the Settings sampler. The 45 focused checks pass across five browsers. In the matched M3 Chrome FX tests, median main-thread CPU is 4.96% before and 4.77% after with about 60 animation callbacks per second. [Preview](https://natura-synth-2q2p7f00y-campus-chaos.vercel.app/) · [measurements](measurements/m10-top-bar-profile.json) · [progress](../PROGRESS.md).

All three CI jobs pass with 156 native tests, three MTS relay tests, 270 Linux browser checks, 38 unit tests and bit-identical native/WASM output. All 198 selected files match the CI package, including the listening renders. [CI summary](measurements/m10-top-bar-ci.json) · [Build comparison](measurements/m10-top-bar-build-parity.json).

Both ten-minute engine-clock runs pass with zero missed render blocks. Local M3 Chrome reports zero headless output underruns over 600.320 seconds. Linux reports 121 virtual-output underruns totaling 1.291 seconds over 600.405 seconds. Keep both output results and the earlier failures in the record. [Local soak](measurements/m10-top-bar-soak.json) · [Linux soak](measurements/m10-top-bar-ci-soak.json).

## Live CPU and MTS-ESP candidate

Application `b678e660ccaff7bd635491173049c4c8f5fed3c3` adds sampled engine render load in Settings and follows an MTS-ESP master through an optional local relay built with the official client. It applies global and channel-specific tuning and note filters, retains the last tuning when the master disappears, and saves all 17 tables with the project. The owner requested implementation of both features after rejecting the [earlier deferral proposal](M10_FEATURE_DEFERRALS_PROPOSAL.md). [Setup](MTS_ESP.md) · [private preview](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/) · [CI](https://github.com/standing-order/natura-synth/actions/runs/43557315738).

The preview is Ready and requires Vercel sign-in. The corrected local build passes the three feature checks in each of five browsers, including a fresh Edge session after a browser page-creation timeout. The simulated public HTTPS test confirms Chrome follows the isolated master when loopback access is granted and reports an error when denied. The real DAW master, signed-in hosted playback, reference hardware, listening and visual checks remain open. [Browser observations](measurements/m10-live-browser.json) · [loopback observations](measurements/m10-mts-public-loopback.json) · [listening renders](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/renders/m10-mts/).

All three CI jobs pass. Linux passes 156 native cases, three relay checks, 270 browser checks, 38 unit tests and native/WASM parity. The two ten-minute runs report zero clock misses and zero underruns on their headless outputs. The local FX view averages 4.62% main-thread CPU and 60 animation callbacks per second. The 198 compared release files match the CI artifact. [CI summary](measurements/m10-live-ci.json) · [packaged files](measurements/m10-live-build-parity.json) · [local soak](measurements/m10-live-soak.json) · [Linux soak](measurements/m10-live-ci-soak.json).

## Previous FX observation

Application remains 65766d1 at the same [Ready private preview](https://natura-synth-piber6aeo-campus-chaos.vercel.app/). No code change ships; three CSS probes were rejected. Fresh identity checks still match all 190 release files to the original CI artifact, so the 153 native / 261 browser / 38 unit and earlier 90 local functional results are explicitly reused, not newly run.

Fresh eight-tab UI CPU is 4.00240–5.13549%, **FX above five**; sustained FX UI CPU is 4.70554%. The local **600.512-second** clock check has zero clock/event/control/page/watchdog errors, but **Mac output diagnostic fails two / 0.04625 seconds**. No cause is established. Keep it with all prior Linux failures, zero-underrun local runs and the unrelated WebKit late pulse. M1/physical/display and every remaining acceptance gate stay open. [Report](measurements/M10_FX_IDLE.md) · [new raw output diagnostic](measurements/m10-fx-idle-soak.json).

## Previous transport readout candidate

Application `65766d1b4b0e7d29f4266594ff00251c280116fa` is Ready at the [private preview](https://natura-synth-piber6aeo-campus-chaos.vercel.app/). Output text now lays out locally, with zero transport document-root layouts in the diagnostic. Semantics, selection, text alignment/typography and rates remain. All **90/90 focused local checks / 245.179327 seconds** pass across five browsers. [Exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43534393397) passes **153 native cases / 844.46 seconds**, **261 Linux browser checks / 27.4 minutes**, 38 unit checks, parity and clock gate. All **190 selected local/CI release files match** the SHA-verified artifact.

CPU improvement is not established: paired MOD median is **4.74305% before / 4.83575% after**, 1.954% higher. The local sustained MOD-view observation is **4.36534%** over **600.298667 seconds**, zero clock/errors/reported headless underruns; **FX is still 5.05219%** in the eight-tab sweep. M1/physical delivery remains open. CI clock passes **600.469333 seconds**, while Linux virtual output **fails 98 / 1.045265 seconds**, retained beside every earlier failure. The background browser reaches normal Vercel authentication; signed-in hosted UI/full matrix/asset bytes remain open, without bypass or auth extraction. Native/engine/WAV bytes are unchanged. [Measured report](measurements/M10_TRANSPORT_READOUT.md) · [CI](measurements/m10-transport-ci.json) · [progress/listening checklist](../PROGRESS.md).

## Previous live-graphics layer candidate

Application `937ec692334e82b1a6e04cbbf58f5f2a262c98b8` is Ready at the [private preview](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/). The frozen CSS-only change preserves graphics/text rates, sound and design. Local checks pass 60/60 in five browsers, 38 unit tests, type/licence/generation/docs checks and a **600.234667-second** clock run with zero reported headless underruns. [All three CI jobs pass](https://github.com/standing-order/natura-synth/actions/runs/43389226791): **153 native cases / 545.64 seconds**, **243 Linux browser checks / 24.9 minutes**, 38 unit tests, exact native/WASM parity and clock gate. All **190 selected local/CI release files match** the SHA-verified artifact. [CI evidence](measurements/m10-layers-ci.json).

Paired M3 FX medians improve **6.26824% to 5.30823%**, but all six observations exceed five percent. MOD/VOICE/FX exceed five in the eight-tab sweep; sustained UI CPU is **4.77349%**. Keep CPU/layout, M1/physical and all other acceptance gates open. CI's separate Linux output diagnostic fails **15 underruns / 0.15999 seconds** despite a passing **600.490667-second** clock gate. Preserve older failures. The native renderer, both WASM modules and 17 reference WAVs are unchanged. Normal hosted UI verification was interrupted when the user changed Chrome; current hosted UI/full matrix/asset bytes remain open. No bypass or authentication extraction. [Full measured report](measurements/M10_UI_LAYERS.md) · [progress](../PROGRESS.md).

## Previous UI rendering and Help-focus candidate

Application `fe9fce5bd8d48ffedfe76cdc749199e4398812e8` is deployed to the [private preview](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/). The initial five-browser sweep retains 404/405 passes and one WebKit Help-focus failure. The corrected source passes 145/145 focused checks across all five browsers and 38 unit tests, with no type errors or warnings. Controlled probes reproduce the same held-MIDI cutoff in the prior tuning package and confirm that the fix preserves internal focus while keeping window-blur safety.

[Current-source CI attempt 2](https://github.com/standing-order/natura-synth/actions/runs/43175594531/attempts/2) is green after the owner cleared billing: 153 native cases / 694.22 seconds, 243 Linux browser checks / 25.3 minutes, 38 unit tests, exact native/WASM parity, fixed 64 MiB memory and zero imports. All 190 selected local/CI release files match from the SHA-verified artifact. The original billing-blocked attempt and all earlier failures remain preserved. Local rendering observations still exceed five percent; M1, physical/browser/listening/visual acceptance remain open.

The final-package local clock gate retains 600.362667 seconds with zero reported headless underruns. The new CI clock gate passes 600.469333 seconds with zero missed quanta, divergence, event/control/page errors or watchdog records; its separate Linux virtual output fails with 12 underruns / 0.12799 seconds. Keep it beside all earlier Linux failures and the unrelated WebKit late pulse. Normal existing signed-in Chrome now confirms the query-free panel, Quick Start Help, Classic/Fit and Ready offline (7.3 MiB), POWER left off. Full hosted automation, authenticated hosted asset bytes and physical output remain open. [CI evidence](measurements/m10-ui-ci.json) · [build identity](measurements/m10-ui-build-parity.json) · [CI parity](measurements/m10-ui-ci-parity.json) · [CI soak](measurements/m10-ui-ci-soak.json) · [preview](measurements/m10-ui-preview.json).

## Previous tuning candidate

Frozen source `6ac72a629a910e92df6d21bd30c924e819c21ee7` has green exact-source CI: 153 native cases, 240 Linux browser checks, 38 unit checks and exact native/WASM parity, including 60 new tuning cases and two published tuned/default PCM24 exports. The final package passes 60 focused checks in five local browsers. The earlier initial package separately passes 400 full checks. [Current preview](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/) · [full measured report](../PROGRESS.md).

The 600.256-second engine-clock gate passes with zero misses/divergence/errors. Retain the failed 406-underrun / 4.330395-second Linux output diagnostic. New TUNE UI CPU is 5.55930% on M3 and exceeds five percent. Older Linux/WebKit failures, unavailable M1 and physical/browser/listening/visual acceptance remain open. Scala and KBM now work; MTS-ESP and live engine CPU remain open without a written waiver.

## Prior candidate verification

Frozen application `744912f7741f1fa11df468d9c776a88468dfa5a1` has [all three CI jobs green](https://github.com/standing-order/natura-synth/actions/runs/43133393379): 146 native cases, 234 Linux browser checks, 38 unit tests and exact parity. The 600.405333-second clock gate has zero misses/divergence/errors; the separate virtual output fails with 136 underruns / 1.450575 seconds. All 182 compared local/CI release files are identical. Normal signed-in Chrome confirms panel/Help/Ready offline on the [immutable preview](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/).

Keep the local **389/390** result and isolated WebKit **8.974501 ms late pulse**. Twelve unchanged focused repeats pass; they do not erase the failure. Six M3 UI tabs still exceed five percent. No new owner sound/groove verdicts or unavailable-hardware acceptance has been received. Use the [Mac review page](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/renders/m10/) to return specific observations. M10 remains in progress.

## SPEC 12.3 ledger

| Requirement | Current evidence | Acceptance still needed |
| --- | --- | --- |
| Current Chrome, Edge and Firefox on macOS and Windows, Safari without MIDI, zero output underruns | Installed Safari starts playback without MIDI and completes offline WAV, MIDI and project file checks. The Mac Edge soak and Windows Server Chrome and Edge soaks pass the browser counters. Windows Server Chrome and Edge pass the Help and rapid reopen checks. Windows Server Firefox stalls before the soak on the endpoint-free VM. Linux virtual-output failures remain in the record. | Desktop Windows and physical output. |
| Every test in 11.2–11.4 passes in CI | All three jobs pass for the deployed offline reopen build, including native, browser, parity and the owner-selected engine-clock gate. | Reference hardware, physical output, visual and physical clock-loopback acceptance. |
| Sections 3–9 work, or have written deferral approval | Core sound, modulation, sequencing, FX, library, capture, Help and offline workflows have automated coverage. The live integration candidate includes MTS-ESP and sampled AudioWorklet render load. | Real DAW master interoperability and signed-in hosted loopback remain open. M1 reference performance remains open. |
| At least 64 fit factory presets, each approved by DJ Natural Selection | 64 recipes / 128 C3-and-demo fitness auditions pass | All 64 individual listening decisions in `SOUND_REVIEW.md` |
| Sequencer timing and groove approved | Native sample timing, MIDI and export checks | Explicit producer groove verdict |
| Projects save, load, back up and export WAV/MIDI | Native/browser/byte-parity coverage | Candidate browser file checks pass; hands-on file round-trip remains open |
| Phase 1 documentation complete, every parameter documented | Seven guides / 105 pages; 230/230 parameters and 64/64 preset entries | Source/PDF hashes pass; tester clarity feedback remains open |
| Engine portable, native/WASM parity, UI through EngineBridge | Fixed-memory standalone WASM and exact parity; C++ owns patch/sound/timing | Candidate boundary review; no Phase 2 host work |

## Performance pass

Run `tools/profile-ui.mjs` against a built preview with no concurrent builds, tests or renders. Defaults: installed Chrome, 1280 × 800, Strata Design, full-FX fixture 9, 48 kHz High 4x; fresh contexts, ten warm-up and thirty observed seconds per Deck tab. Save raw CDP ThreadTime and TaskDuration separately, actual scope mutations, RAF intervals, audio frames, watchdog/errors and output statistics. A sub-five-percent M3 observation does not close the unavailable M1 requirement or establish physical 60 fps.

Historical M9 matched native M3 observations are 2.33193% mono / 20.5578% full FX, unchanged engine hash `563cbc5d1f93d20ba04a8cba9d2b632a513153f9fb91f7b8fca59bde49189032`. The musical full-FX fixture varies 4–8 voices. UI-only changes require proof that the engine and listening bytes are unchanged; do not rerun native CPU merely to replace these numbers.

The live integration candidate measures 2.51219% mono and 21.86830% full FX in the M3 native benchmark, up 0.89% and 0.12% from the paired baseline. The native benchmark uses process CPU and the live meter samples elapsed render occupancy. These native results apply to the byte-identical renderer in the header meter candidate. M1 and physical playback acceptance remain open. [Native CPU](measurements/m10-live-native.json) · [Chrome load](measurements/m10-live-engine-observation.json) · [earlier FX observations](measurements/M10_FX_IDLE.md).

## Twenty-minute tester round

Use your usual desktop browser and wired output at a comfortable level. Export an existing project/library backup before moving preview addresses. Do not clear site storage as part of this round.

1. **First note and navigation:** flip POWER, wait for ON, play a chord, change Deck tabs and drag Drive Mix continuously. The thumb follows you and the card stays put. Try one typed value and reset.
2. **Notes and Help:** hold a computer key, open Help and click Search. The note continues. Release the key inside Help; it stops. Search for Cutoff, follow its explanation and download a PDF.
3. **Groove:** load Tar Pit with its demo and run it. Compare straight timing with 57% swing at 92 BPM. Try an adjacent slide/accent, a ratchet and a Fill. Stop; listen to the tail. State whether the pocket feels convincing.
4. **State:** change a macro and one sequencer step. Save a project, export it, reopen the downloaded file, then compare the macro/step. Record audio and save its WAV; export MIDI separately. Reopen a library ZIP in a fresh test profile only if you choose.
5. **Offline:** wait for Settings → Ready offline. Disconnect, reload the same origin/profile and try a factory demo, Help and file export. Reconnect before changing addresses. The online listening archive is excluded from the offline download.
6. **Report:** choose Settings → Copy system info. Add exact steps, expected/actual behavior, browser/OS and the output/MIDI setup. A failed clipboard leaves selectable text. Share a project only when you choose. Never include sign-in data.
7. **Live load and tuning:** open Settings during a demo and check that Engine CPU updates. Compare the two Warm Pad renders for the lower pitch and missing note 60. With a real MTS-ESP master and the local relay, hold a note while changing master tuning, listen for a smooth transition and confirm a saved project keeps its tuning after disconnect. [Renders](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/renders/m10-mts/) · [relay setup](MTS_ESP.md).

Record returned feedback in `SOUND_REVIEW.md`, with one issue per row: date, source, preset/pattern, setup, steps, observation, expected result, reproduction, measurement/regression, fix and retest. Only the named owner can approve the individual factory sounds and final groove. A tester report is not a visual redesign request.

## Stop conditions

M10 cannot be marked done while any SPEC 12.3 requirement above remains open. Finish all available engineering checks, deploy the concrete candidate, provide render links and invite the specific hands-on review. Keep the M1 check open as the owner requested. Obtain explicit written scope decisions for absent features; continuation alone is not a waiver. Visual work remains deferred until the owner returns to it.
