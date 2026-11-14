# Natura Synth progress

## Milestone 10 · Live CPU and MTS-ESP · Deployed, CI green, acceptance open

The owner requested implementation of both features on 2026-11-13. The candidate at `b678e660ccaff7bd635491173049c4c8f5fed3c3` adds approximate live render load in Settings and an optional local MTS-ESP relay built with the official client. The engine follows global and 16 MIDI channel tables, applies note filters, retains tuning on disconnect and saves all 17 tables in portable snapshots. [Setup](docs/MTS_ESP.md) · [decision](DECISIONS.md).

The [private Vercel preview](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/) is Ready at this commit. An anonymous request redirects to normal Vercel sign-in. The isolated public HTTPS test on Chrome followed the fixture master with loopback permission and reported a connection error when denied. Signed-in hosted playback, hosted asset verification and interoperability with a real DAW master remain open. [Deployment](docs/measurements/m10-live-preview.json) · [loopback test](docs/measurements/m10-mts-public-loopback.json).

The corrected build passes all 15 focused integration checks across Chromium, Firefox, WebKit, Chrome and Edge. The first corrected run passes 12, times out before Edge creates a test page and leaves two unrun. A fresh Edge session passes all three. The earlier build passed 100/100 browser checks before the GCC and loopback changes. The earlier CI run failed compilation under GCC and the corrected conditional passed both Linux builds. [Browser runs](docs/measurements/m10-live-browser.json) · [earlier CI](https://github.com/standing-order/natura-synth/actions/runs/43556974978) · [corrected CI](https://github.com/standing-order/natura-synth/actions/runs/43557315738).

The corrected Linux native job passes 156 cases in 693.13 seconds and three relay checks. Local focused native tests pass 97,237 assertions in 11 cases, including zero render allocations, 240 pitch checks and −76.5723 dB click residual. The 240 MTS and 60 Scala native/WASM cases match bit for bit, as do two tuned/default PCM24 exports. WASM has 67,108,864 fixed bytes and zero imports. The external handoff uses 43,295 of 44,000 doubles. The first extended allocation-test setup requested Reset during a live fixture and was rejected. The corrected test isolates live apply/render, and dedicated MTS reset/undo and browser checks exercise Reset.

All three CI jobs pass for the deployed commit. Linux passes 270 browser checks in 27.7 minutes, 38 unit tests, and type, license, generation and documentation checks. Native/WASM parity also matches 396 stereo renders, five MIDI files, two advanced PCM24 exports, 102 canonical documents and 29 library/document PCM24 renders. All 198 selected local release files match the SHA-verified CI artifact, including 162 offline entries and the MTS listening files. The offline package is `8eb1d1d91db8487fb6b9`, 7,648,639 bytes. [CI summary](docs/measurements/m10-live-ci.json) · [parity](docs/measurements/m10-live-ci-parity.json) · [packaged files](docs/measurements/m10-live-build-parity.json).

The Linux virtual-output soak passes 600.448 seconds and 225,168 render blocks with zero misses, event errors or reported underruns. Keep earlier virtual-output failures in the record. [CI soak](docs/measurements/m10-live-ci-soak.json).

The local Apple M3 Chrome soak passes 600.469 seconds and 225,176 render blocks with zero misses, clock drift, event errors or reported headless underruns. The FX view averages 4.62% of one core on the main thread, 60.00 animation callbacks per second and 20.00 scope updates per second. The run used the corrected application build with a report edit in the working tree. [Local soak](docs/measurements/m10-live-soak.json).

The meter estimates the share of elapsed time spent in the sampled render region. In three Apple M3 Chrome runs with full FX, it reports 37.73–41.28%. The paired total renderer CPU differences with Settings open are +0.56, −0.01 and −1.85 percentage points. Those readings include dialog and browser work, so the sampler's overhead remains unisolated. All six short runs reported zero output underruns. Synthetic integrated traces measured 0.62%, 28.90% and 67.10% across the full callback. The meter sampled 0%, 27.95% and 64.14% across the render region. The earlier instantaneous DevTools comparison could not validate an average. [Chrome measurements](docs/measurements/m10-live-engine-observation.json) · [tracing comparison](docs/measurements/m10-live-load-sampler.json) · [initial comparison](docs/measurements/m10-live-load-instantaneous.json).

Matched Apple M3 native medians are 2.49004% → 2.51219% mono and 21.84210% → 21.86830% full FX, changes of +0.89% and +0.12%. All 72 default audio comparisons are byte-identical to the previous application. The CI verify runner measures 3.64597% mono and 34.02730% full FX. That runner's hardware model was unrecorded. The native benchmark measures process CPU against audio time, while the browser meter estimates elapsed render occupancy. The M1 reference, top-bar meter layout and physical playback acceptance remain open. [Native measurements](docs/measurements/m10-live-native.json) · [CI CPU figures](docs/measurements/m10-live-ci-parity.json).

The [listening renders](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/renders/m10-mts/) contain two original Warm Pad clips rendered at 48 kHz, Ultra 8x and stereo PCM24 with seed 123 and original levels. Both run 2.6441875 seconds, with peaks of −4.90053 and −4.98059 dBFS, zero event errors and DC below 0.0000014. Listen for the slightly lower pitch and missing note 60 in the second clip. In the synth, play a demo and open **Settings → Engine CPU**. With a DAW master and the relay, hold a note while changing the master tuning and listen for a smooth pitch transition. Disconnect, save and reopen a project to confirm it keeps the last tuning. [Render index](web/public/renders/m10-mts/INDEX.md) · [Mac review](https://natura-synth-4gzy8omzi-campus-chaos.vercel.app/renders/m10/).

M10 remains open for M1 and low-end reference performance, physical output, Windows and Safari hardware, signed-in hosted interoperability, all individual sound approvals, groove sign-off and final visual design. Phase 2 requires explicit authorization.

## Milestone 10 · FX verification · Runtime unchanged; acceptance open

Branch `codex/m10-fx-idle`; application stays `65766d1b4b0e7d29f4266594ff00251c280116fa`. **No application change ships.** Three temporary CSS probes (inactive dots, empty range overlays, per-control containment) did not establish a useful reduction in measured layer work and were rejected. All active graphics remained drawn in the probe checks. Sound, timing, UI design, tokens, parameters, dependencies and update rates remain unchanged. Phase 1 only; visual design and unavailable M1 testing stay open.

**Preview:** retain the same [private synth](https://natura-synth-piber6aeo-campus-chaos.vercel.app/), Ready / Preview with anonymous 302 to normal Vercel SSO. No new origin is needed. Signed-in hosted UI/full matrix/authenticated assets remain open; no bypass, saved authentication, profile/cookie extraction or access-setting change. [Current preview metadata](docs/measurements/m10-fx-idle-preview.json).

**Fresh CPU observations:** isolated FX is **4.38717%**; the subsequent eight-tab sweep is **4.00240–5.13549%**, with seven observations below five and **FX above five**. Do not choose only the favorable run or infer a cause for variation. All short runs have zero clock/event/control/page errors. The continuous FX run measures **4.70554% UI CPU**, **60.00540 RAF callbacks/s / 20.00180 scope draws/s**. It is the same unchanged runtime, not a before/after improvement or an M1/physical-display pass. [Measured report](docs/measurements/M10_FX_IDLE.md) · [eight tabs](docs/measurements/m10-fx-idle-profile.json) · [rejected probes](docs/measurements/m10-fx-idle-trace-summary.json).

**Fresh local FX clock/output:** engine clock passes **600.512 seconds / 225,192 quanta / 28,824,576 frames**, zero missed quanta, divergence, event/control/page errors or watchdog records. **Chrome's Mac output diagnostic fails: two underruns / 0.04625 seconds**, first reported by context time 170.960 seconds and second by 601.280 seconds. No cause is established. Keep this beside older zero-underrun local runs and all Linux failures; do not call it physical-output acceptance. [Raw local observation](docs/measurements/m10-fx-idle-soak.json).

**Reused validation and fresh byte check:** all runtime source paths and all **190 selected local release files** match the validated application/previous SHA-verified CI artifact, including 160 offline entries, manifest/worker, guides, review material and 17 historical WAVs. Native executable hash also matches. Offline version **6d46cbb748e0bfbc14c1**, **7,615,032 bytes**. Reuse [green exact-runtime CI](https://github.com/standing-order/natura-synth/actions/runs/43534393397): **153 native cases / 844.46 seconds**, **261 browser checks / 27.4 minutes**, **38 unit tests**, type/licence/generation/docs checks and exact native/WASM parity. **No fresh CI run or functional sweep is claimed.** The preceding 90/90 local interaction checks remain a separate earlier result. [Identity/provenance](docs/measurements/m10-fx-idle-identity.json) · [fresh local/CI byte comparison](docs/measurements/m10-fx-idle-build-parity.json).

Native M3 CPU remains reused **2.38177% mono / 20.9483% full FX**. Reused CI observations are **3.56187% / 34.1582%**, verify hardware unrecorded; do not borrow the soak host or claim M1 acceptance. The unchanged musical fixture varies four to eight voices. The prior CI clock passes **600.469333 seconds**, with separate Linux output failure **98 / 1.045265 seconds**. Both WASM modules and 17 listening WAVs retain their bytes; no sound is newly rendered, normalized or approved.

**Known issues / Deferred:** FX UI CPU above five in the fresh short sweep; new local Mac output failure two / 0.04625; all earlier Linux failures and WebKit **8.974501 ms** late delivery; M1/low-end, physical audio/MIDI/MPE/clock/display/screen-reader, actual Windows/Safari and hosted checks; all 64 owner sound verdicts, groove and visual identity. MTS-ESP and live AudioWorklet CPU are **still required/open**. The [explicit Phase 1 deferral proposal](docs/M10_FEATURE_DEFERRALS_PROPOSAL.md) is pending owner approval; neither is silently waived. M10 is not complete and Phase 2 has not started.

**Render index:** unchanged [15 original references](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10/INDEX.md) · [two tuning clips](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10-tuning/INDEX.md) · [64-verdict review form](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10/). Original bytes, levels and historical source identities remain.

**Listening checklist:** on the owner's Mac and usual headphones/speakers, play Living Canopy continuously, drag Drive Mix and switch tabs. Listen for clicks/dropouts and note exact timing/setup if any occur. Check Count-in → main Play → Stop readability and MIDI held notes through Help/Close. Continue individual sound/groove verdicts. These hands-on results are still needed; the headless clock pass does not replace them.

## Milestone 10 · Transport readout boundary · Deployed; CI green; acceptance open

Branch `codex/m10-transport-readout`, frozen application `65766d1b4b0e7d29f4266594ff00251c280116fa`. Phase 1 only; visual design stays deferred and unavailable M1 testing stays open. The existing transport output sits absolutely inside a fixed flex slot, so text metrics no longer size the tab strip/document root. Ordinary selectable text, output/status semantics, name, typography/color/alignment, C++ values, formatting and update rates remain. No DSP, EngineBridge, parameter, dependency or token change.

**Preview:** [immutable private candidate](https://natura-synth-piber6aeo-campus-chaos.vercel.app/) is Ready / Preview. Anonymous HTTP is 302 to Vercel SSO. A normal background browser reaches Authentication Required / Log in to Campus Chaos; current signed-in hosted UI/full matrix/authenticated asset bytes remain open. No bypass, saved authentication, cookie/profile extraction or access-setting change. [Hosted evidence](docs/measurements/m10-transport-preview.json).

**Validation:** **90/90 focused checks / 245.179327 seconds** pass across five local browser projects, without retries/skips. This includes all thirty theme/zoom transport cases, existing input/keyboard/FX Mix dragging/offscreen edits and tab access. The corrected regression first fails on the unchanged baseline with a 6-pixel output-boundary shift; the initial Restart/count-in test setup failure is retained separately. All **38 unit tests**, zero type errors/warnings, 120 licence checks and documentation checks pass locally. Docs cover 230 parameters, 64 recipes and seven PDFs / 105 pages. [Exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43534393397) passes all three jobs: **153 native cases / 844.46 seconds**, **261 Linux browser checks / 27.4 minutes**, **38 unit tests**, type/licence/generation/docs checks, exact parity and clock gate. [CI evidence](docs/measurements/m10-transport-ci.json). [Local tests](docs/measurements/m10-transport-browser.json) · [regression evidence](docs/measurements/m10-transport-regression.json).

**Layout and appearance:** baseline has **101 document-root layouts / 27.830 ms** in twelve traced seconds; the built candidate has **102 partial OUTPUT-root layouts / 10.683 ms**, zero transport document-root layouts. Local glyph layout remains; tracing is diagnostic, not CPU acceptance. Twelve static views preserve all selected control rectangles/scroll dimensions. Actual text rectangles and computed font/line-height/color match in all six theme/zoom combinations. Raster differences remain small (maximum mean **0.00686914/255**, maximum pixel difference **148**). Live inspection confirms the waveform, three dots, keyboard indicators and complete Playing text. No visual approval is inferred. [Trace](docs/measurements/m10-transport-trace-summary.json) · [geometry](docs/measurements/m10-transport-layout.json) · [text alignment](docs/measurements/m10-transport-alignment.json).

**CPU:** no consistent speedup is established. Three alternating MOD pairs have medians **4.74305% baseline / 4.83575% candidate**, **1.954% higher**; two pairs are slower, one faster, ranges overlap. All three candidate paired observations are below five percent. The eight-tab sweep is **4.00550–5.05219%**, seven tabs below five, **FX above five**. The final ten-minute MOD-view observation is **4.36534%**, **60.00493 RAF callbacks/s / 20.00053 scope draws/s**. Keep these separate; do not use the earlier unpaired 5.46296% MOD baseline to claim a speedup or compare this sustained MOD run directly with the preceding FX run. No M1/physical display pass. [Measured report](docs/measurements/M10_TRANSPORT_READOUT.md) · [all pairs](docs/measurements/m10-transport-paired-summary.json) · [eight tabs](docs/measurements/m10-transport-profile.json).

Native M3 figures remain reused tuning medians **2.38177% mono / 20.9483% full FX**, bound to the same executable. Fresh CI native observations are **3.56187% mono / 34.1582% FX**, ten warm-up plus sixty audio seconds, High 4x. The verify-runner model is unrecorded; do not borrow the separate soak host identity. Both WASM modules and all **17 historical listening WAVs** are byte-identical to the prior layer package. Offline version `6d46cbb748e0bfbc14c1` contains **160 files / 7,615,032 bytes**. No sound is newly rendered, normalized or approved. [Identity](docs/measurements/m10-transport-identity.json).

**Package verification:** all **190 selected local/CI release files match** the SHA-verified **109,719,675-byte** artifact: all 160 offline entries, manifest/worker, review files, historical references and tuning-listening files. Exact native/WASM parity covers **396 stereo comparisons, five MIDI exports, two advanced exports, 102 canonical documents, 29 library PCM24 exports, 60 tuning/canonical cases and both tuning exports**. Memory is fixed at **67,108,864 bytes**, zero imports. [Build identity](docs/measurements/m10-transport-build-parity.json) · [parity](docs/measurements/m10-transport-ci-parity.json).

**Soak:** local Chrome / M3 in MOD view passes **600.298667 seconds / 225,112 quanta / 28,814,336 frames**, zero misses, divergence, event/control/page errors, watchdog records or reported headless-output underruns. CI clock passes **600.469333 seconds / 225,176 quanta / 28,822,528 frames**, zero corresponding errors; separate Linux virtual output **fails: 98 underruns / 1.045265 seconds**, AMD EPYC 7763 64-Core. Preserve it under the owner's unchanged headless engine-clock policy. Musical full FX varies four to eight voices, not constant-held-eight stress. [Local soak](docs/measurements/m10-transport-soak.json) · [SHA-verified CI soak](docs/measurements/m10-transport-ci-soak.json).

**Known issues / Deferred:** UI CPU (FX short observation above five percent), unavailable M1/low-end checks, physical audio/MIDI/MPE/clock loopback/display/screen-reader and actual Windows/Safari checks, normal signed-in hosted UI/full matrix/asset bytes, all 64 owner sound verdicts, groove and final visual identity. MTS-ESP and live AudioWorklet CPU remain absent prerequisites without a written waiver. Preserve every Linux output failure, including **98 / 1.045265**, 15 / 0.15999, 12 / 0.12799, 406 / 4.330395, 136 / 1.450575 and older observations, plus the unrelated WebKit **8.974501 ms** late pulse. M10 remains in progress; no Phase 1 completion or Phase 2 work.

**Render index:** [15 original references](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10/INDEX.md) · [two tuning comparisons](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10-tuning/INDEX.md) · [64-verdict review form](https://natura-synth-piber6aeo-campus-chaos.vercel.app/renders/m10/). Original bytes, levels and historical source identities remain.

**Listening checklist:** on the owner's Mac/usual output, play Living Canopy, drag Drive Mix and switch tabs; check for clicks/dropouts and a stationary FX card. Try Count-in → Play → Stop and confirm the readout stays readable. With MIDI, hold a note through Help/Close. Continue individual sound and groove verdicts in the review form.

## Milestone 10 · Live-graphics layers · Deployed; CI green; acceptance open

Branch `codex/m10-live-layers`, frozen application `937ec692334e82b1a6e04cbbf58f5f2a262c98b8`. Phase 1 only; visual design remains deferred and M1 testing stays open. Remove explicit compositor hints from scope, modulation dots, source/output meters and pilot lamp. The browser chooses their layers. No graphics/text rate, drawing, transform, DSP, EngineBridge, parameter, dependency or token change. Reject the separate inconclusive transport containment experiment; its previous rule is retained.

**Preview:** [immutable private candidate](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/) is Ready / Preview. Anonymous HTTP remains 302 to normal sign-in. Native hosted verification was stopped when the user changed Chrome during navigation; no confirmed hosted Natura UI or authenticated asset bytes are claimed for this package. No bypass, authentication extraction or protection change. [Hosted evidence](docs/measurements/m10-layers-preview.json).

**Validation:** all **60/60** existing panel/FX checks pass in five local browsers, **172.447817 seconds**, no retries/skips, including seven Mix drags, offscreen edits at 200%, keyboard telemetry, themes and tab access. All **38 unit tests**, zero type errors/warnings, **120 licence checks**, 230 documented parameters, 64 recipes and seven PDFs / 105 pages pass locally. [Exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43389226791) passes all three jobs: **153 native cases / 545.64 seconds**, **243 Linux browser checks / 24.9 minutes**, **38 unit tests**, type/licence/generation/docs checks, exact parity and the clock gate. [CI evidence](docs/measurements/m10-layers-ci.json). [Local tests](docs/measurements/m10-layers-browser.json).

**CPU:** all three alternating M3 FX pairs improve: medians **6.26824% before / 5.30823% after**, **15.315% lower**, but all six observations exceed five percent. The eight-tab sweep is **4.47907–5.56167%**; MOD, VOICE and FX exceed five percent. The final local ten-minute FX run observes **4.77349%**, **60.00227 RAF callbacks/s / 19.99853 scope draws/s**. One sustained observation below five percent does not erase the shorter failures or establish unavailable M1/physical display acceptance. The musical fixture varies four to eight voices. [Measured report](docs/measurements/M10_UI_LAYERS.md) · [all pairs](docs/measurements/m10-layers-paired-summary.json) · [eight tabs](docs/measurements/m10-layers-profile.json).

Native M3 CPU remains the reused tuning medians **2.38177% mono / 20.9483% full FX**, bound to the identical executable hash; no new native local trial or M1 pass. Fresh CI native observations are **3.55923% mono / 34.3531% FX**, ten warm-up plus sixty audio seconds, High 4x; the verify-runner model was not recorded and is not inferred from the separate soak host. The audio/clock WASM modules and all **17 historical listening WAVs** are unchanged by SHA-256. Offline version `82c36d3f2d46e36bebf1` contains **160 files / 7,614,823 bytes**. Twelve static theme/zoom comparisons preserve all selected rectangles and scroll dimensions; maximum mean channel difference is 0.03992074/255, maximum individual difference 39. Live inspection confirms the nonempty scope, three visible modulation dots and complete transport text. [Identity](docs/measurements/m10-layers-identity.json) · [geometry](docs/measurements/m10-layers-layout.json) · [live graphics](docs/measurements/m10-layers-live-graphics.json).

**Package verification:** all **190 selected local/CI release files match**, from the SHA-verified 109,680,761-byte artifact. This includes all 160 offline entries, manifest/worker, review material and 17 historical references. Exact native/WASM parity: **396 stereo comparisons, five MIDI files, two advanced exports, 102 canonical documents, 29 library PCM24 exports, 60 tuning/canonical cases and two tuning exports**; fixed **67,108,864-byte memory**, zero imports. [Build identity](docs/measurements/m10-layers-build-parity.json) · [parity](docs/measurements/m10-layers-ci-parity.json).

**Soak:** local Chrome / M3 passes **600.234667 seconds**, **225,088 quanta / 28,811,264 frames**, with zero misses, clock divergence, event/control/page errors, watchdog records or reported headless-output underruns. CI's clock gate passes **600.490667 seconds**, **225,184 quanta / 28,823,552 frames**, zero clock/event/control/page/watchdog errors. Its separate Linux virtual-output diagnostic **fails: 15 underruns / 0.15999 seconds**, on AMD EPYC 9V74 80-Core. Keep that failure under the owner's chosen engine-clock gate. These are not physical output or constant-held-eight acceptance. [Local soak](docs/measurements/m10-layers-soak.json) · [SHA-verified CI soak](docs/measurements/m10-layers-ci-soak.json).

**Known issues / Deferred:** UI CPU and document-root layout from transport text; unavailable M1/low-end checks; actual Windows/Safari, physical output/MIDI/MPE/clock loopback/display and screen-reader review; current normal hosted UI and full hosted matrix/asset bytes; all 64 owner sound verdicts, groove and final visual identity. MTS-ESP and live AudioWorklet CPU remain absent prerequisites without a written waiver. Preserve the prior WebKit **8.974501 ms** late pulse and every Linux output failure, now including **15 / 0.15999**, 12 / 0.12799, 406 / 4.330395, 136 / 1.450575 and earlier observations. M10 remains in progress; no Phase 1 completion or Phase 2 work.

**Render index:** [15 original references](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/renders/m10/INDEX.md) · [two tuning comparisons](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/renders/m10-tuning/INDEX.md) · [64-verdict review form](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/renders/m10/). Original bytes, levels and historical source identities are retained.

**Listening checklist:** on the owner's Mac and usual output, play Living Canopy, drag Drive Mix continuously and switch Deck tabs. Check for clicks/dropouts and confirm the card stays still. If using MIDI, hold a note while entering Help, focus Close and close the guide; it should continue. Continue specific sound/groove verdicts in the review form.

## Milestone 10 · UI rendering and Help focus · Deployed; CI green; acceptance open

Branch codex/m10-ui-performance; frozen application fe9fce5bd8d48ffedfe76cdc749199e4398812e8. Continue Phase 1 only. The owner kept visual design deferred and unavailable M1 testing open. No engine, musical clock, parameter, dependency or Phase 2 host change.

**Built:** fixed bounds isolate scope/control/panel layout; a canvas draws C++ waveform samples over the original static SVG frame, separate live modulation graphics use compositor transforms, and the browser can skip offscreen FX contents. Animation, telemetry and text rates are retained. The guide-frame focus correction prevents a held-MIDI cutoff when focus returns to Close; the bug was reproduced in both the prior tuning and rendering builds. Window-blur panic and computer-key release remain verified.

**Preview:** [immutable private candidate](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/) · [deployment and hosted evidence](docs/measurements/m10-ui-preview.json). Vercel remains Ready / Preview for frozen application fe9fce5. Normal existing signed-in Chrome now confirms the query-free panel, Classic/Fit display, Quick Start Help and Ready offline (7.3 MiB); POWER is left off. The earlier computer-control failure is retained in the evidence. No authentication bypass, saved authentication, profile/cookie extraction or access-setting change was used. Authenticated hosted asset-byte identity and full hosted automation remain open.

**Validation:** [exact-source CI attempt 2](https://github.com/standing-order/natura-synth/actions/runs/43175594531/attempts/2) is green: **153 native cases / 694.22 seconds**, **243 Linux browser checks / 25.3 minutes**, **38 unit tests**, zero Svelte errors/warnings, 120 locked package licences, 230/230 documented parameters, 64/64 recipes and seven PDFs / 105 pages. The initial local full five-browser sweep retains **404/405** passes in **1,077.268301 seconds**, one WebKit Help-focus failure, no retries/skips. The corrected local source separately passes **145/145 focused checks / 343.090047 seconds** in five browsers. These remain distinct source/coverage records; no second complete 405-case Mac sweep is claimed. [Initial sweep](docs/measurements/m10-ui-browser.json) · [local focused checks](docs/measurements/m10-ui-focused-final.json) · [focus regression](docs/measurements/m10-ui-help-focus.json) · [CI record](docs/measurements/m10-ui-ci.json).

**CPU:** three alternating local M3 FX pairs give medians **6.51236% before / 5.90649% after**, a **9.303%** reduction. Every pair improves, but every observation exceeds five percent. The renderer's eight-tab sweep is **5.02720–6.49112%**, all above budget, with approximately 60 RAF callbacks and 20 actual scope draws per second. These short measurements cover rendering source f912e02; the later Help fix is outside the paint loop. The final-package ten-minute FX observation is **5.57506% UI CPU**, **60.00500 RAF callbacks/s / 20.00167 scope draws/s**. It too exceeds five percent. RAF cadence is not physical display delivery. Preserve all unsuccessful experiments. [Measured report](docs/measurements/M10_UI_PERFORMANCE.md) · [paired results](docs/measurements/m10-ui-paired-summary.json) · [eight tabs](docs/measurements/m10-ui-final-profile.json).

Native M3 CPU remains the **reused tuning measurement: 2.38177% mono / 20.9483% full-FX sequence**, bound by the identical local native executable hash. Fresh CI verify-runner observations are **3.60599% mono / 34.1743% full FX**, ten warm-up plus sixty measured audio seconds. That runner model was not recorded; do not borrow the separate soak machine identity. Neither establishes M1 acceptance. The musical fixture varies four to eight voices; it is not constant-held-eight.

**Soak:** final-source local Chrome 157 / M3 passes **600.362667 seconds**, **225,136 quanta / 28,817,408 frames**, with zero misses, divergence, event/control/page errors, watchdog records or reported headless-output underruns. The fresh CI clock gate passes **600.469333 seconds**, **225,176 quanta / 28,822,528 frames**, with zero misses, divergence, event/control/page errors and watchdog records. Its separate Linux virtual-output diagnostic **fails: 12 underruns / 0.12799 seconds**, on AMD EPYC 9V45. The owner-selected engine-clock policy keeps that failure visible without changing the automated gate. Neither run establishes physical-output/M1 acceptance. [Local soak](docs/measurements/m10-ui-soak.json) · [CI soak](docs/measurements/m10-ui-ci-soak.json).

**Identity and geometry:** all **190 selected CI/local release files are byte-identical**, from the SHA-verified 109,714,764-byte panel-results artifact. This includes all 160 offline entries, manifest/worker, review files, historical references and tuning-listening files. The audio/clock WASM modules and 17 reused WAVs also match the prior green artifact; the local native renderer retains its validated M3 hash. Offline version remains 31e764a8844f04989492, **160 files / 7,614,973 bytes**. Native/WASM parity is exact: **396 stereo, 5 MIDI, 2 advanced exports, 102 canonical documents, 29 library PCM24 renders, 60 tuning cases and 2 tuning exports**; 60 canonical tuning comparisons, fixed **67,108,864-byte memory**, zero imports. Twelve layout comparisons preserve rectangles/scroll dimensions, with small retained raster differences. [Current build identity](docs/measurements/m10-ui-build-parity.json) · [CI parity](docs/measurements/m10-ui-ci-parity.json) · [prior identity](docs/measurements/m10-ui-identity.json) · [layout](docs/measurements/m10-ui-layout.json).

**CI green:** after the owner cleared billing, [attempt 2](https://github.com/standing-order/natura-synth/actions/runs/43175594531/attempts/2) passes native, verify and soak on frozen source fe9fce5bd8d48ffedfe76cdc749199e4398812e8. [Attempt 1](https://github.com/standing-order/natura-synth/actions/runs/43175594531/attempts/1) ran zero steps because of account billing/spending settings; its annotations and earlier blocked runs remain in [CI evidence](docs/measurements/m10-ui-ci.json). This closes the current automated CI gate, not the remaining M10 acceptance gates.

**Known issues / Deferred:** UI CPU budget; unavailable M1 and low-end reference checks; actual Windows/Safari, physical audio/MIDI/MPE/clock loopback and display delivery; full hosted automation and authenticated hosted asset bytes; all 64 individual factory verdicts, groove approval and final visual identity. Preserve the earlier WebKit 8.974501 ms late pulse and every Linux virtual-output failure, including the new **12 / 0.12799 seconds**, 406 / 4.330395, 136 / 1.450575 and 18 / 0.191985. MTS-ESP and live AudioWorklet CPU remain absent prerequisites without a written waiver. No milestone/Phase 1 completion or new listening approval is inferred.

**Render index:** [15 existing M10 references](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/renders/m10/INDEX.md) · [two tuning comparisons](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/renders/m10-tuning/INDEX.md) · [64-verdict review form](https://natura-synth-g6rm5c6pa-campus-chaos.vercel.app/renders/m10/). Original bytes and historical source identities are retained; no new audio conversion or normalisation.

**Listening checklist:** on the owner's Mac and usual headphones/speakers, load and play Living Canopy, drag Drive Mix continuously and confirm that the FX card stays still. Switch Deck tabs while listening for clicks/dropouts. If a MIDI keyboard is available, hold a note while entering Help, focus Close and close the guide; the note should continue. Return specific sound/groove observations through the review form. M10 remains in progress; wait for owner review and the remaining CPU/reference/physical checks before claiming acceptance.

## Milestone 10 · Portable tuning candidate · Deployed; acceptance open

Branch `codex/m10-tuning`, frozen application `6ac72a629a910e92df6d21bd30c924e819c21ee7`. The owner authorized continued Phase 1 work; visual design remains deferred and the unavailable M1 check stays open. No Phase 2 host, parameter or dependency was added.

[Private synth](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/) · [tuning comparison and file downloads](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/renders/m10-tuning/) · [Mac listening/review form](https://natura-synth-dhpe7ij8p-campus-chaos.vercel.app/renders/m10/) · [green exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43155160184) · [render index](web/public/renders/m10-tuning/INDEX.md) · [acceptance ledger](docs/M10_ACCEPTANCE.md).

Built: C++ Scala `.scl` and `.kbm` import with atomic paired-file validation, ratio/cents and attached pitch-label support, explicit silent gaps, tuned oscillator/filter keytracking, preset/project persistence and one-gesture reset of 12-TET, A4 reference and master tune with undo. The TUNE panel reaches the engine only through EngineBridge. Import preserves transport/pattern position and is refused during recording or a pending transition. Mutation/breeding inherit parent A's tuning; Evolve retains current tuning. Private snapshots advance to version 6; older snapshots default to 12-TET. Custom public files use schema 2, while default files remain byte-compatible schema 1. [Decisions and bounds](DECISIONS.md).

All three exact-source CI jobs pass: **153 native cases / 554.06 seconds**, **240 Linux browser checks**, **38 unit tests**, zero type errors/warnings, **120 licence/notice checks** and documentation/generation checks. The initial serial Mac sweep passes **400/400 / 1,259.544 seconds**, no retries/skips, on the earlier `5c12063` application before the parser-label/MIDI-chart follow-ups. The final frozen package separately passes **60/60 / 148.771 seconds** across Chromium, Firefox, WebKit, installed Chrome and extracted Edge, covering tuning save/reset/undo, Help, all offline tests and review downloads. These are automated checks; physical Windows/Safari/device acceptance remains open. Retain the prior M10 WebKit late pulse and Linux output failures. [Initial Mac sweep](docs/measurements/m10-tuning-browser-initial.json) · [final-package checks](docs/measurements/m10-tuning-browser-final.json) · [CI](docs/measurements/m10-tuning-ci.json).

New tuning verification passes **7 native cases / 48,439 assertions**, including 12 rate/quality pitch configurations with **zero observed oscillator-frequency error** for the five-equal fixture, glide/keytracking and allocation-free tuning/reset/undo. The held-note tuning/unmap transition measures **-76.5723 dB** high-pass click residual against the **-50 dB** gate. Snapshots use **38,942 of 44,000 doubles**. **60 native/WASM parser/canonical/stereo cases and two published PCM24 exports** match byte-for-byte, including unmapped silence, negative degrees and zero-degree scales. The usual **396 stereo pairs, 5 MIDI exports, 2 advanced PCM24 exports, 102 canonical documents and 29 library PCM24 exports** also match. Standalone WASM has no imports and fixed **67,108,864-byte memory**. All **190 selected local/CI release files** match. [DSP measurements](docs/measurements/m10-tuning-engine.json) · [tuning parity](docs/measurements/m10-tuning-parity.json) · [build identity](docs/measurements/m10-tuning-build-parity.json).

Default playback remains byte-identical to the previous engine in **72 matched stereo configurations**. Fresh alternating, sequential M3 native CPU trials measure medians **2.38177% mono / 20.9483% full-FX sequence**, versus **2.37659% / 20.7222%** before; three trials per case, 10 warm-up + 60 observed audio seconds, 48 kHz High. Ranges overlap; no M1 pass is inferred. The new TUNE UI profile measures **5.55930% main-thread CPU**, **60.04461 RAF callbacks/s / 20.02598 scope updates/s**, 10 warm-up + 30 observed seconds in installed Chrome 157 on M3. **It exceeds 5%; UI CPU acceptance stays open.** Zero short-run clock/event/control/page/output errors do not establish ten-minute physical playback. CI native observations are **2.94461% mono / 27.2063% full FX**; that verify runner CPU model was not recorded and is not inferred from the separate soak host. [Native before/after](docs/measurements/m10-tuning-native.json) · [UI profile](docs/measurements/m10-tuning-ui-profile.json).

The final clock gate passes **600.256 seconds / 225,096 quanta / 28,812,288 frames**, zero missed quanta, clock divergence, event/control/page errors. The separate Linux virtual-output check **fails: 406 underruns / 4.330395 seconds**, AMD EPYC 7763. Keep this and earlier failed observations under the owner's selected engine-clock policy; this does not close physical output acceptance. Full FX is the musical 4–8-voice fixture, not constant-held-eight stress. [Raw soak](docs/measurements/m10-tuning-soak.json).

The immutable Vercel deployment is Ready / Preview. Normal signed-in Chrome confirms the Classic root panel, TUNE import/reset controls and Settings → Ready offline (**7.3 MiB**). POWER is left off. Anonymous requests still return **302** to sign-in; no bypass, cookie export or access-setting change was used. Deployed asset bytes were not fetched through authentication; the exact comparison above is local versus CI. [Hosted observation](docs/measurements/m10-tuning-hosted.json).

Two original **2.6441875-second**, 48 kHz / Ultra 8x / stereo PCM24 Warm Pad comparisons have natural tails and no normalization. Peaks are **-4.90053 dBFS** (12-TET) and **-7.05732 dBFS** (just major); DC is at most **0.000001282**, with zero event errors. Current native/WASM exports match both published WAVs exactly. The previous fifteen reference WAVs remain unchanged and retain historical source identities; the review form binds to the current engine. Manual page 10 and MIDI chart page 1 now describe tuning/import/export; five other PDFs are unchanged. Documentation still covers **230/230 parameters, 64/64 presets, seven PDFs / 105 pages**. Rendered pages and both changed pages were inspected without overflow. [Render measurements](web/public/renders/m10-tuning/metrics.json) · [PDF review](docs/measurements/m10-tuning-pdf.json).

### Deferred and listening checklist

M10 is **in progress**. MTS-ESP browser integration and live AudioWorklet CPU remain absent/open, with no written deferral inferred. MTS's OS-native client and browser capability findings are recorded in DECISIONS and the capability report; no native bridge was shipped. M1, physical output/MIDI/loopback and Windows/Safari, the prior WebKit late delivery, UI CPU, all 64 owner sound approvals, groove and final visual design remain open. Nothing is automatically transmitted or approved by the listening form.

1. Compare the 12-TET and just-major clips for chord beating and interval color; their measured levels differ and are not normalized.
2. In TUNE, import the supplied `.scl` and `.kbm` together. White keys sound; black keys are silent. Save/reopen a project, Reset to 12-TET and Undo.
3. Continue the Mac tester/review form for physical playback, individual factory sounds and groove. Export the review JSON when ready.

## Previous M10 candidate · Mac review available; acceptance open

Branch `codex/m10-dial-in`, validated application source `744912f7741f1fa11df468d9c776a88468dfa5a1`, starting from the M9 handoff `2c27769`. The owner authorized continuation and selected a Mac with usual headphones/speakers for the hands-on round. Visual work remains deferred; the unavailable M1 check stays open. No Phase 2 work. Subsequent report-only changes preserve this application.

[Private synth](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/) · [Mac listening and tester round](https://natura-synth-934tqwlhb-campus-chaos.vercel.app/renders/m10/) · [green exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43133393379) · [render index](web/public/renders/m10/INDEX.md) · [acceptance ledger](docs/M10_ACCEPTANCE.md) · [measured CI report](docs/measurements/m10-ci.json).

Built: MIDI-output continuity on same-port selection and rejected stale choices; a reusable raw UI profiler; a SPEC 12.3 acceptance ledger and refreshed QA/architecture notes; and a token-styled Mac listening/tester page with fifteen unchanged, hash-verified reference WAVs, 64 initially pending factory verdicts, groove/issue notes, local draft persistence and an explicit JSON download. Nothing is transmitted or approved automatically, and the form cannot change the instrument library. No C++ engine/clock-mapper/parameter-source, native executable, audio/clock WASM or listening-audio byte change; no dependency added. [Engine identity](docs/measurements/m10-engine-identity.json).

The MIDI regression first fails against M9 in both transports: expected one output open, observed two. The fix validates a connected requested port before changing the working port; selecting the active object performs no close, queue clear, Stop or epoch reset. Rejection restores the visible working selection. Initial focused verification passes **12/12 across four browsers in 36.4 seconds**. In the full five-browser sweep, all **ten new MIDI continuity checks and five review-page checks** pass. [Before/after](docs/measurements/m10-midi-output.json).

All three CI jobs succeed: **146 native cases / 843.01 seconds**, **234 Linux browser checks / 28.7 minutes**, **38 unit tests**, zero Svelte/TypeScript errors or warnings, **120 locked license/notice checks**, current guides/PDF hashes and generation consistency. Documentation still covers **230/230 parameters, 64/64 presets and seven PDFs / 105 pages**. Final parity proves **396 stereo pairs**, **five MIDI exports**, **two advanced PCM24 exports**, **102 canonical documents and 29 PCM24 library exports**, including the separate eight-guide subset, byte-identical. Standalone WASM has no host imports and fixed **67,108,864-byte memory**. All **182 compared local/CI files** match: 160 offline assets, worker/manifest, five review files and fifteen reference WAVs. The downloaded artifact matches GitHub's SHA-256. [Build/parity evidence](docs/measurements/m10-build-parity.json).

The serial local sweep retains **389/390 passes in 17.5 minutes** across Chromium, installed Chrome, extracted Edge 157.0.4341.42, Firefox and WebKit. WebKit's paused-paint MessagePort startup-epoch case contains one pulse delivered **8.974501 ms late**; its timestamp interval error is **0.002844387 ms**. All twenty full-sweep timing cases remain in the report (overall maximum interval error **0.081886 ms**). Three preselected, unchanged focused repeats of all four WebKit cases pass **12/12 in 51.7 seconds**, minimum lead **57.311452 ms**, maximum interval error **0.050 ms**. Keep the original failure/trace and unresolved delivery observation; no cause is established, no assertion is relaxed, and the full sweep is not relabeled all-pass. [Browser observations](docs/measurements/m10-browser.json) · [raw late-pulse data](docs/measurements/m10-webkit-late-pulse.json).

The final CI engine-clock gate passes **600.405333 seconds / 225,152 quanta / 28,819,456 frames**, with **zero** missed quanta, clock divergence, event/control/page errors. The separate virtual-output diagnostic **fails: 136 underruns / 1.450575 seconds**, AMD EPYC 7763. This follows the owner's selected headless clock policy; it does not close physical playback acceptance. Preserve M9's 18/17-underrun observations and every older Linux failure. Full FX is the musical 4–8-voice sequence, not constant-held-eight stress. [Raw soak](docs/measurements/m10-soak.json).

The fresh eight-tab installed-Chrome 157.0.8103.78 / Apple M3 profile measures **4.73906–6.35638% main-thread CPU**, roughly **60 RAF callbacks/s / 20 scope mutations/s**. Ten warm-up plus thirty observed seconds per tab, sequential fresh contexts, 48 kHz High 4x and all FX; no concurrent local build/test/render job. Six tabs exceed five percent: **UI CPU acceptance remains open**. All eight short runs have zero missed quanta/divergence/event/control/page errors or reported output underruns; they are not a continuous ten-minute or physical-frame pass. The initial profiler's obsolete control/running-field decoder is retained as an invalid instrumentation result, not an engine failure. [Raw profile](docs/measurements/m10-ui-profile.json) · [retained tool result](docs/measurements/m10-ui-baseline-invalid-layout.json).

The unchanged native executable retains the explicitly labeled M9 matched M3 observations **2.33193% mono / 20.5578% full FX**; these are not new M10 trials. Final CI native CPU observations are **4.42888% mono / 42.3877% full FX**, ten warm-up plus sixty measured audio seconds, High 4x. The verify runner's CPU model was not captured; do not borrow the separate soak host identity. Neither runner nor M3 observations establish the unavailable M1 target.

Deployment `dpl_4YAqBNRFYdb5XrbU5VXq7kFq33rT` is **Ready / Preview**, associated with the validated source by successful Vercel status. Immutable and branch URLs retain anonymous **302 sign-in**. Normal signed-in hosted Chrome now confirms the panel with POWER off, built-in Help and **Settings → Ready offline / 7.2 MiB**. Native AX/screenshot control works around the CUA tab API's timeoutMs error; no authentication extraction, bypass or protection change was used. Full authenticated multi-browser/audio/device interaction remains open. [Sanitized hosted observation](docs/measurements/m10-hosted.json).

Offline version `6ade2909f8ebe0f1cea6` has **160 verified files / 7,572,553 bytes**. The online listening/review archive is excluded. Its fifteen original references remain at their original URLs, without conversion or normalization: two M4 stereo-float32 examples with an explicit ending fade, and thirteen M7–M9 stereo-PCM24 examples with natural tails; all 48 kHz / Ultra 8x. Each factory verdict and the groove verdict begins pending. No new owner listening feedback or individual approval has been received.

### Open requirements and Mac review

**M10 is not done.** Keep the UI budget, isolated WebKit delivery observation, Linux output failures, M1/low-end/Windows and physical audio/MIDI/clock checks, screen-reader/OS-install/full hosted matrix, final visual approval, all 64 individual sound verdicts and final groove review open. Scala `.scl`/`.kbm`, MTS-ESP and live engine CPU reporting remain unimplemented prerequisites. Continuation does not supply written deferral approval for absent features. No shipped stubs or TODOs and no Phase 2 work.

1. Export an existing project/library backup before moving preview origins. Use the linked Mac tester round for notes/Help, Drive Mix dragging, project/WAV/MIDI files and offline playback.
2. Compare Clockwork Seed with Moss Pocket: does 57% swing feel right at 92 BPM? Check the four-pattern song's joins and the polymeter's steady pulse.
3. Compare Tar Pit, Apex Predator and Evolve: does the blend keep its body and root? Then compare the guide bass/lead, brass/pad/pluck attacks, filter-kick punch, Wind/Surf textures and complete tails at a comfortable fixed level.
4. In BROWSER, judge each factory sound and its demo individually. Save notes locally in the review page, download the JSON and attach it in the project chat when ready. Only explicit owner verdicts close sound/groove approval.

Stop at this candidate for the owner's hands-on round. Continue M10 engineering against the open ledger; do not advance to Phase 2.

## Milestone 9 · Docs and polish · Engineering review; reference checks open

Version **0.9.0**, branch `codex/m9-docs-offline`, validated application source `6981d207cfc3c5ac55f90191845753cb84fa6abf`. Phase 1 only. The owner authorized M9 and deferred visual design; normal preview URLs have no design query. [Private preview](https://natura-synth-a1la4vzjr-campus-chaos.vercel.app/) · [green exact-source CI](https://github.com/standing-order/natura-synth/actions/runs/43113623998) · [listening room](https://natura-synth-a1la4vzjr-campus-chaos.vercel.app/renders/m9/) · [render index](web/public/renders/m9/INDEX.md) · [final measurements](docs/measurements/m9-ci.json). Subsequent report-only changes do not alter the validated application or its deployed bytes.

Built: searchable built-in Help from **?**, seven Markdown/token-styled PDF guides, generated complete parameter and 64-preset references, exact sound-design recipe files, PWA installation/offline verification/repair and safe waiting updates, measured latency/device capabilities, silent offline CPU observations and opt-in private system info. Display preferences use IndexedDB with startup-mirror migration/recovery. The C++ preset merge restores the saved sequencer enable when Load with pattern is requested; ordinary sound loading preserves the active rhythm. No oscillator/filter/FX/scheduler algorithm changed. An explicit before/after fixture reviews 148 existing descriptions/tips and preserves every other parameter field. CI rejects empty, label-only or repeated/default reference text.

Entering the embedded guide originally triggered the window-blur panic and cut held computer notes. The final host recognizes internal frame focus, relays key releases through an origin/source-checked path and EngineBridge, and preserves panic on genuine app blur. Resource links open separately so they cannot replace the guide. The regression and existing input checks pass **60/60 across four browsers in 2.0 minutes**. [Before/after evidence](docs/measurements/m9-help-focus.json).

Documentation: **230/230 parameters**, **64/64 presets**, **seven PDFs / 105 pages** (Quick Start 2, manual 62, sound design 15, groove 10, preset guide 14, MIDI chart 1, tester guide 1). All pages render, contain text and have **zero out-of-bounds words**. Tables, screenshots, dense references and the latest recipe instructions were visually inspected. [PDF hashes](docs/measurements/m9-documents.json) · [page geometry](docs/measurements/m9-pdf-geometry.json). Source/PDF hash checks, **38 unit tests**, zero Svelte/TypeScript errors/warnings and **120 license/notice checks** pass. No application dependency was added; permissive authoring tools and existing OFL fonts are inventoried.

The complete local release sweep passes **300/300 browser checks in 11.1 minutes** across Chromium, installed Chrome, Firefox and WebKit. Its source is `b947664`; the only later application changes are resource-link target attributes and readable placeholder token CSS. Exact-source CI covers the final `6981d20` implementation: **225/225 browser checks in 20.1 minutes**, plus **146/146 native cases in 814.94 seconds**. The two M9 native regressions cover **1,542,059 assertions**. All three CI jobs (verify, native, soak) conclude **success**. Cases cover guides/PDFs/search, measured latency, denied-clipboard selectable/private system info, offline isolated reload/playback/project round-trip/non-silent PCM24 capture/help/benchmark, exact device selection without implicit permission, cache eviction/repair, failed hashes with no partial cache, waiting updates and IndexedDB preference recovery. The 16 local MIDI cases measure maximum **0.050 ms** interval error and leads **76.725–145.335 ms**, against unchanged assertions. [Local browser observations](docs/measurements/m9-browser.json).

Final CI parity proves **396 stereo pairs**, **five MIDI exports**, **two advanced PCM24 exports**, **102 canonical documents and 29 PCM24 library exports** byte-identical between native and WASM. The library totals include all **eight** published guide recipes; the separate guide subset also passes. Maximum difference/null RMS are zero; standalone WASM has no host imports and fixed **67,108,864-byte memory**. All **170** compared local/CI distribution files match byte for byte: 160 allowlisted offline assets, the worker and manifest, and eight listening WAVs. The downloaded artifact's SHA-256 matches GitHub's digest. [Build parity](docs/measurements/m9-build-parity.json) · [guide parity](docs/measurements/m9-document-parity.json).

The final-source ten-minute CI engine-clock gate passes **600.512 seconds / 225,192 quanta / 28,824,576 frames**, with **zero** missed quanta, clock divergence, event errors or page errors. Full FX is observed on the AMD EPYC 9V74 runner. Retain the separate **failed** virtual-output diagnostic: **18 underruns / 0.191985 seconds**. The earlier `cafd33b` run's **17 underruns / 0.181320 seconds** are preserved separately. This follows the owner's explicit headless engine-clock policy and preserves previous Linux playback failures; it is not physical output acceptance. [Final raw soak](docs/measurements/m9-soak.json) · [prior raw observation](docs/measurements/m9-soak-reference.json).

Fresh matched M3/arm64 native process-CPU/audio trials alternate M8 and M9, three trials each, 48 kHz High 4x, seed 123, ten warm-up plus sixty measured seconds. Medians: **2.33193% mono / 20.5578% full-FX musical sequence**, versus **2.32869% / 20.7296% M8**, changes **+0.139% / -0.829%**. No concurrent local build/test/render job ran during measurement. Full FX varies 4–8 voices. These are not constant-held-eight, AudioWorklet, M1 or UI acceptance. The native executable and WASM hashes bind the unchanged engine to the final application. [All M3 trials](docs/measurements/m9-native-cpu.json). Final CI runner observations are **2.89383% mono / 26.5147% full FX**; they are retained as runner observations, not reference-hardware acceptance.

Deployment `dpl_BDx56Pt431MmZb25LNmfdGTv8CbW` is **Ready / Preview**, associated with `6981d20` by GitHub's successful Vercel status. [Immutable preview](https://natura-synth-a1la4vzjr-campus-chaos.vercel.app/) · [branch preview](https://natura-synth-git-codex-m9-docs-offline-campus-chaos.vercel.app/). Both URLs retain normal anonymous **302 Vercel sign-in**. The offline package has **160 verified files / 7,572,198 bytes**, version `1c0cbed5fcd30a421c27`, including both engines, workers, fonts, factory library, guides and PDFs. The listening archive stays online only. Updates wait for every old client to close; Repair verifies missing files without touching projects. Normal authenticated hosted interaction remains open: Chrome CUA tab creation fails with the timeoutMs error. No bypass, saved authentication or access-setting change was used.

Eight original **48 kHz / Ultra 8x / stereo PCM24** guide renders have natural tails, no post-render normalization, no clipping and no event errors. Each is bound to its exact preset file and native/WASM export. [Measured levels/hashes](web/public/renders/m9/metrics.json). The self-oscillating kick has every mixer source at zero. Wind/Surf use tied held demos so their slower attacks can develop; saved engine-level trim supplies audition gain. M8 retains sound/pattern breeding and Evolve comparisons; M7 retains the song chain.

Failed development traces and superseded CI runs remain diagnostic history. In particular, `cafd33b` passed its native/clock gates and 222 browser checks, but its overall run was canceled before parity when the Help focus fix superseded it. It is not relabeled green; final acceptance uses `6981d20` and run 43113623998. No assertion or timing threshold was relaxed.

### Deferred and review checklist

M1 and low-end reference hardware, previous UI CPU budget misses, physical output/MIDI/MPE/clock loopback, complete authenticated hosted interaction, OS installation/permission pickers/screen-reader checks, Scala/MTS prerequisites, final visual approval, individual factory/guide listening approval and final groove review remain open. No approval is inferred from a general positive response. No shipped stubs or TODOs; no Phase 2 work.

1. Open **?**, find a parameter and download a PDF. Follow a guide while a held note continues; release the key inside Help and check it stops.
2. Export your M8 project/library ZIP before moving origins; import it here. Wait for **Settings > Ready offline**, disconnect, reload the same address/profile and try POWER, a factory demo, help and a file export. The online listening archive is not in the offline package.
3. In the M9 listening room, does Fat Bass keep its weight, does Sync Lead retain a clear root under the edge, and do brass/pad/pluck attacks feel distinct? Check the filter kick's punch and whether Wind and Surf read as different textures. Hear every complete tail at a comfortable fixed level, listening for clicks or abrupt cuts.
4. Try Copy system info, then save/export your project and recording before closing all windows for an update.

Stop here for the owner's “continue”; M10 and Phase 2 are not started.

## Milestone 8 · Presets, projects and Natural Selection · Engineering review; reference checks open

Version **0.8.0**, branch `codex/m8-presets-selection`. The owner authorized continuation and deferred visual design. The normal preview has **no experimental design query**. [Private preview](https://natura-synth-git-codex-m8-presets-selection-campus-chaos.vercel.app/) · [branch checks](https://github.com/standing-order/natura-synth/actions?query=branch%3Acodex%2Fm8-presets-selection).

[![M8 CI](https://github.com/standing-order/natura-synth/actions/workflows/foundation.yml/badge.svg?branch=codex%2Fm8-presets-selection)](https://github.com/standing-order/natura-synth/actions?query=branch%3Acodex%2Fm8-presets-selection)

Built: portable preset/project JSON and versioned migrations; all sixteen patterns, song, clock/time signature, macro labels, full MIDI registry/scope and Evolve parents; bounded UTF-8 parsing and canonical validation in the worker; IndexedDB user library and read-only factory files; search/category/tag/author/favorites/ratings/recent filters and keyboard browsing; Save/Save As and shortcuts, file import/export/drop, folder saving where supported, weekly backup reminders, persistence request and ordinary ZIP backup/restore; A/B and the shared 50-step history; sound Mutate/Breed/Next Generation with six gene locks, group/per-parameter crossover, C++ fitness/loudness matching and saved lineage; automatable/modulatable/lockable EVOLVE with continuous interpolation, discrete transitions and unequal-route crossfades. New-note, glide, pedal, priority and arp paths use the projected sound. No dependency was added. UI additions use the existing tokens and Browser Deck while final design remains deferred.

**64 original factory recipes** cover all eleven categories, each with four working labeled macros and a demo. All **128 C3/demo auditions** pass: minimum peak **−11.99428 dBFS**, maximum pre-limiter peak **−1.50000 dBFS**, maximum mean DC **0.00234733 FS**, maximum category deviation **2.74281 LU**. The stereo 48 kHz BS.1770-5 meter uses 400 ms blocks, 75% overlap and both gates; a known-level sine check is included. [Raw factory fitness](web/public/presets/fitness.json). Every preset remains **needs listening review**, with an individual row in SOUND_REVIEW.md; no human approval is inferred.

Local engine boundary checks pass **120,872 assertions / 20 cases**, including no callback allocation, every committed migration fixture, gene protection, real preset mapping scopes, external input in morph parents, clock-source restoration, matrix/macro EVOLVE control and glide/arp behavior. EVOLVE filter switching measures **−70.2628 dBFS** above 8 kHz against the −50 dBFS limit; maximum-trim pre-limiter input remains **3.95 FS** against the +12 dBFS ceiling. An earlier full local gate passes **141/141 in 187.55 s**; the final inventory is **144 cases**, covered by the current branch CI gate. **35 unit tests**, zero type errors/warnings and **120 license/notice checks** pass. The initial six Chromium library workflows pass **6/6 in 7.5 s**; the release gate expands these across browsers. Failed intermediate startup, clone-boundary and hidden-feedback observations remain in local diagnostic traces; their product fixes retain the assertions.

**94 canonical native/WASM documents** and **21 stereo PCM24 exports** are **byte-identical**, maximum difference and null RMS zero. Linear memory stays fixed at **67,108,864 bytes**, with a preallocated 1 MiB stack and no host imports. [Library parity](docs/measurements/m8-library-parity.json). The existing broad stereo/MIDI parity and ten-minute owner-selected headless engine-clock gate remain in CI; playback-output observations are separate diagnostics and retain every earlier Linux failure.

Fresh Apple M3/arm64 native CPU trials alternate the saved M7 renderer and current source, three trials per fixture, 48 kHz High 4x, seed 123, ten warm-up plus sixty measured audio seconds, with no concurrent local build/test/render jobs. Medians: **2.45241% mono**, **21.79180% full-FX musical sequence**; matched changes **2.953% / 0.570%**, below the ten-percent regression allowance. EVOLVE's new mono-parent lock study is **3.56681%**. The full-FX fixture varies 4–8 voices. These are native M3 observations, not constant-held-eight, AudioWorklet, M1 or UI acceptance. [All CPU trials](docs/measurements/m8-native-cpu.json).

The **21 original 48 kHz / Ultra 8x / stereo PCM24 renders** contain two sound parents/eight offspring, two pattern parents/eight offspring, and the locked Evolve Habitat study. Native exports include natural tails and no post-render normalization; saved C++ loudness trims are part of each sound. [Listening room](web/public/renders/m8/index.html) · [render index](web/public/renders/m8/INDEX.md) · [hashes and levels](web/public/renders/m8/metrics.json). [Review steps](docs/M8_REVIEW.md) cover save/reopen, A/B, protected mutation, kept lineage and backup restore.

Open/inherited: M1 and low-end reference hardware; prior UI CPU observations above five percent; physical audio/MIDI/MPE/clock-loopback and display checks; full authenticated hosted automation; Scala/MTS prerequisites; final visual and individual sound approval. Preserve all earlier Linux virtual-output failures; the accepted automated gate is the headless engine clock. Files are bounded at 2 MiB, library ZIP restore accepts Natura's uncompressed STORE form, and the 64-mapping registry refuses overflow. External input requires master recording; offline jobs reject either external morph parent. M9 retains complete documentation/PWA/Settings and final visual work remains deferred to the finishing stages. No shipped stubs or TODOs; no Phase 2 work.

### Deferred

Final host-MIDI review adds two startup-epoch cases, bringing the browser inventory to **66 per browser** (198 CI; 264 with installed Chrome). Keep both Linux **191/192** attempts: the first comparison completed all assertions at 30.518 s but missed its 30 s harness deadline; the second exposed 525.664 ms MessagePort output leads. Fresh calibration before a port's first timestamp and painting-independent device observations correct the stale-epoch failure without moving musical timing out of C++. All **16 local MIDI cases** pass with at most **0.067007 ms** interval error and **73.482–102.618 ms** stale/low-latency leads. The first every-poll observation variant's 2.897 ms local miss is retained. The final observer uses a 32 ms host-observation cadence and the existing 8 ms delivery loop. Overlay-close discovery is batched without changing close order, assertions or deadlines. Audio binaries, renders and native CPU evidence remain unchanged. [MIDI measurements](docs/measurements/m8-midi-epoch.json). The final exact-source gates cover these host/harness corrections.

The subsequent complete local sweep passed **255/256** and exposed a stale Step Entry checkbox when recording was armed before the entry acknowledgement painted. A synchronous two-intent regression reproduced it on demand. Both sequencer views now bind the checkbox through local input state that follows engine acknowledgements; the engine still owns the mode. The unchanged regression passes **12/12 repeated checks across four browsers in 47.2 s**. Audio binaries and measurements are unchanged; the final exact-source CI and local Chrome gates cover the UI correction.

Save and Save As preserve the loaded document's preset/project kind; imported projects retain their patterns and settings when saved to the browser library. The final library review covers all six workflows in Chromium, Firefox, WebKit and installed Chrome. The initial full local sweep retained **249/256 passes**, followed by **18/24** in the focused review: startup import probes acted before POWER readiness, WebKit reused failed worker URLs across reloads, and two failures came from overlapping test commands sharing an output directory. The host now gives document workers a fresh page-lifecycle identity; actions wait for actual POWER completion and subsequent runs use separate output directories. Failure logs/traces remain in ignored local diagnostics. The exact-source CI and final local sweep establish the release result; no assertion or timing threshold was relaxed.

The reference hardware, physical-device, hosted-automation and human approval items above remain open. M9 owns complete documentation, PWA and Settings; final visual work remains deferred to the finishing stages. The first Linux CI attempt rejected four misleading-indentation warnings; braces/line breaks correct them with **identical native and WASM executable hashes**, so the measured audio and CPU evidence is unchanged. The next exact-source CI run is the release gate.

Stop after the milestone report and wait for the owner's next “continue”.

## Milestone 7 · Advanced sequencer and capture

M7's technical scope is implemented on `codex/m7-advanced-sequencer`, starting from `607b773`. The owner explicitly deferred final visual design to M9/M10. All current visual treatments remain provisional; no Phase 2 work.

[![Live M7 CI](https://github.com/standing-order/natura-synth/actions/workflows/foundation.yml/badge.svg?branch=codex%2Fm7-advanced-sequencer)](https://github.com/standing-order/natura-synth/actions?query=branch%3Acodex%2Fm7-advanced-sequencer)

Use the linked CI status for the branch's current acceptance gates. [Open the private preview](https://natura-synth-git-codex-m7-advanced-sequencer-campus-chaos.vercel.app/) (normal Vercel sign-in required). The immutable deployment URL and completed-run counters are reported with the milestone handoff. No preview-bypass credential, saved authentication file or access-setting change was used. Browser control failed before a normal signed-in hosted check could run; full hosted interaction remains open.

Built: C++ live note/velocity/gate/lock recording and quantization; 50-action preallocated shared history; step/page/pattern editing tools; the expanded piano roll and stacked lanes; bounded 64-entry song chains with repeats, transpose, loop and exact engine boundaries; seeded pattern mutation/breeding with five gene locks, eight checked children and Next Generation from kept children; first-note-track MIDI import and pattern/song SMF export; master PCM24 recording; and offline Ultra loop/song WAV export with tails. Existing locks, conditions, fills, polymeter and arp foundations are reused. Sound, timing, editing, fitness decisions and encoding remain portable C++; EngineBridge carries UI intent and host/file delivery.

Final local checks: **40/40 focused browser checks** across Chromium, installed Chrome, Firefox and WebKit (**2.4 min**), including recording from a fresh project, step-entry mode exit, automatic song completion, held-knob locks/capacity errors, eight checked children, shared/fallback PCM24 capture, MIDI/WAV files and listening-file decoding. Additional start/completion checks passed **8/8** (**30.1 s**); expanded-grid/playhead checks passed **4/4** (**17.8 s**). **32 unit tests**, zero type errors/warnings and **120 locked licence/notice checks** pass. The latest targeted native run passes **7,061 assertions in 16 cases**, including the portable fitness host, first reverse/random-step entry, queued-tempo Undo/Redo, long SMF timing, oversized-WAV rejection and no-allocation guard. The final native inventory contains **125 cases**.

The preceding source `f842a1b` passed [all three CI jobs](https://github.com/standing-order/natura-synth/actions/runs/42763726502): **123 native cases**, **171 Linux browser checks** (**14.3 min**), **396/396 bit-identical stereo pairs**, five MIDI parity cases and both new PCM24 export parity cases. Its engine-clock soak completed **600.533333 s / 225,200 quanta**, with **zero** missed quanta or clock divergence. The final additions have dedicated local regression checks and are covered by the live branch gate above. Preserve the earlier 213/216 local browser pass and its three startup failures in `.tools/m7-first-browser/`; restored MIDI mapping controls are now disabled until POWER readiness. Assertions and timing thresholds were not relaxed.

Two original **48 kHz stereo PCM24 / Ultra 8x** studies are in [the listening room](web/public/renders/m7/index.html) and [render index](web/public/renders/m7/INDEX.md). Native and WASM WAVs are **byte-identical**, with zero maximum difference/null RMS, at **810,696 song frames** (751,304 content) and **432,768 loop frames** (384,000 content), using 128-frame blocks. The 4,096-frame native null test includes a slightly longer quiet pad and also nulls exactly against its seeded realtime reference. [Parity measurements](docs/measurements/m7-export-parity.json) and render metadata record exact source/binary hashes. Functional screenshots in `docs/screens/m7/` have zero page errors; they are not a final design approval.

Three sequential Apple M3/arm64 native process-CPU/audio trials, **48 kHz / High 4x**, seed 123, ten warm-up plus sixty measured audio seconds: median **2.40204% mono**, **21.60120% full-FX musical sequence**. The latter samples 4–8 voices and is not constant-held-eight or M1 acceptance. [Raw CPU trials](docs/measurements/m7-native-cpu.json) retain the method and executable hash.

Listen/review: load the Song study and hear continuous pattern changes, octave repeats, sparse notes and ratchets; check release/effect tails; make a live take and undo it as one action; then record/export WAV and round-trip MIDI. [Detailed review steps](docs/M7_REVIEW.md) describe each workflow and its bounds.

Open/inherited: M1 reference acceptance, prior UI CPU values above five percent, physical audio/MIDI/MPE and display checks, full authenticated hosted automation, and final visual approval. Preserve all earlier Linux virtual-output failures; only the owner-selected headless engine-clock gate establishes the current automated clock result. MIDI import retains the 64 KiB/first-64-step/four-note/shared-gate limits. External input requires master recording, capture overflow invalidates a take, and oversized RIFF or nonsettling 60-second tails fail explicitly. Deferred to M8: projects/presets, persistence/A-B/backups and sound selection/lineage; final visual work remains M9/M10. No shipped stubs or TODOs.

## Organic oscillator study · Owner design review

### Design-agent revision · Deployed for owner review; full CI open

- [Open revised Strata dark](https://natura-synth-k0m0by5fi-campus-chaos.vercel.app/?design=strata&appearance=dark) · [Open revised Strata light](https://natura-synth-k0m0by5fi-campus-chaos.vercel.app/?design=strata&appearance=light) — Vercel sign-in required. Deployment `dpl_FasWHPC1EGxEaEGHoEaHhB3XqpVV` is Ready / Preview at UI source `56e8d78eefe782af896d8e39e810de6115401a0f`; anonymous HTTPS retains SSO (302). No bypass credential or access-setting change was used. Full authenticated hosted automation remains open.
- Full [branch CI](https://github.com/standing-order/natura-synth/actions?query=branch%3Acodex%2Forganic-oscillator-study) remains open. Source 56e8d78 launched run [42752033633](https://github.com/standing-order/natura-synth/actions/runs/42752033633); the subsequent test-only engine-echo baseline correction launches a new run. No milestone-completion claim is made.

The owner approved the specialist review brief with "ok, go for it". The agent rebuilt Strata as one continuous etched surface in both modes: a deliberate irregular edge, two quiet divisions and one original botanical detail replace the repeated crystal meshes, contour wallpaper and serial-looking vine. All 14 controls remain; Range/Tune/Shape/Width/auxiliary columns align across rows, with OSC 1 Tune intentionally empty. Range detents and zero-centered Tune geometry derive from source metadata. Neutral base indicators and the real green modulation overlay are separate.

The agent reviewed 100%/200% and long values: Narrow pulse is **68.26px in 76px**, FM 3.99 is **26.41px in 64px**, and Tune -6.99 is **33px in 56px**. Heading/labels/numbers use self-hosted Jost 18px / Barlow 12px / IBM Plex Mono 11px. Static numbers omit units and use up to two decimals; full accessible/tooltip/LCD formatting remains. Mode persistence and explicit links are retained. Other concepts and panel sections keep their prior treatment.

Final local verification: **36/36 browser checks** across Chromium, installed Chrome, Firefox and WebKit (**2.1 minutes**), **30 unit checks**, zero Svelte/TypeScript errors or warnings, successful production build and whitespace checks. The nine-case Chromium preflight also passed. The first full browser run retains **35/36** successes and the startup-readiness failure described in DECISIONS; its trace/context are preserved. An explicit POWER-ready precondition was added to the test and capture tool without changing application startup or assertion thresholds. The successful final pass ran separately from capture.

The preceding source 6057eb5 [CI run](https://github.com/standing-order/natura-synth/actions/runs/42742060566) ended with native/soak success and **146/147** browser checks passing: Firefox compared optimistic normalized `0.35` with the engine float32 echo `0.35000001059638136`. Await two advancing engine-fed diagnostic snapshots before reading that preservation baseline, and retain exact equality across mode changes. All **4/4** focused rechecks pass across the same four browsers (**21.7 seconds**). Only test synchronization changed; the deployed UI is identical. Generation consistency also passes.

Seventeen final captures and hashes exist in `docs/screens/organic-study/index.json`, with zero page errors. `strata-modes.png` shows base states; `strata-modulated-modes.png` uses an actual engine LFO 1 → OSC 1 Width assignment and held C3, with host audio muted. New browser assertions cover semantic column centers, long readout bounds and distinct base/modulation strokes in addition to existing behavior/contrast/mode checks. See `docs/DESIGN_STUDY.md` for the current brief and research sources.

No dependency, C++, clock, audio, parameter-schema or animation-loop change. Audio/clock WASM hashes remain `d4b89dda37af4bf6aca91f847de1963f54479a8798afb9e2b2127a2d580f82a1` / `30b260b729d9f87148aa3202534ab24845447c6c6fe35660d392c2c236f2d6d4`. No new CPU acceptance is claimed. M1, prior UI-budget, physical-device and full hosted gates remain open. This is not full M6 visual acceptance or M7/Phase 2 work.

### Strata selected · Dark and light appearances deployed for review

- [Open Strata light](https://natura-synth-4lr9meyt9-campus-chaos.vercel.app/?design=strata&appearance=light) · [Open Strata dark](https://natura-synth-4lr9meyt9-campus-chaos.vercel.app/?design=strata&appearance=dark) — Vercel sign-in required. Deployment `dpl_6qkBxq6XQACP6MAshb1JT2oVVaUy` is Ready / Preview at source `6057eb542190f59c773c719b054096ac1f835f88`; its exact-source Vercel status succeeds. Anonymous HTTPS retains SSO (302); authenticated hosted automation remains open. No bypass credential or access-setting change was used.
- [Current full CI](https://github.com/standing-order/natura-synth/actions/runs/42742060566) is running. Previous source 824a2a6's run ended canceled; its native and soak jobs had passed, while verify had not completed. The new run and local checks are distinct from full milestone acceptance.

The owner chose Strata and requested a light mode. Keep its faceted controls, contours, mineral veins and all 14 controls in both palettes. The light appearance uses limestone/sage surfaces, forest ink and darker active strokes. A keyboard-operable **DARK/LIGHT** switch sits on the section; **Settings → Strata appearance** stays synchronized. Appearance persists in UI preferences, explicit `appearance=dark` / `appearance=light` links override it, and in-place review changes update the URL. Sound values and modulation remain intact. Scope remains the oscillator section; M6-wide visual acceptance, M7 and Phase 2 are not inferred.

Final local checks: **36/36 browser checks** across Chromium, installed Chrome, Firefox and WebKit (2.0 minutes), **30 unit checks**, zero Svelte/TypeScript errors or warnings, and a successful production build. Coverage includes native gestures/keyboard/typed/reset, modulation, cross-concept and dark/light switching, saved preferences and explicit links, actual label contrast, hit bounds, 75–200% Fit, High Contrast and reduced motion. Light palette text/background minimum: **4.81366:1**. Twelve captures and hashes exist in `docs/screens/organic-study/`, including `strata-modes.png`; capture has zero page errors.

No dependency, C++, clock, audio, parameter-schema or animation-loop change. Audio/clock WASM hashes remain `d4b89dda37af4bf6aca91f847de1963f54479a8798afb9e2b2127a2d580f82a1` / `30b260b729d9f87148aa3202534ab24845447c6c6fe35660d392c2c236f2d6d4`. Generation consistency passes. No new CPU acceptance is claimed; M1, prior UI-budget and physical/hosted gates remain open.

### Two more options · Ready for owner design review; full CI open

- [Try Rhizome](https://natura-synth-g06vrn9ii-campus-chaos.vercel.app/?design=rhizome) · [Try Strata](https://natura-synth-g06vrn9ii-campus-chaos.vercel.app/?design=strata) — Vercel sign-in required. Deployment `dpl_9Wz6Ye3FVqFeW7Wcf5ajZRTL7Jak` is Ready / Preview at source `824a2a6a01d56463fba4aa0094a6d54f12fb206e`, with successful Vercel status for that source. Anonymous HTTPS retains the normal SSO redirect. Full authenticated hosted automation remains open; no bypass credential or access-setting change was used.
- The [preceding full CI](https://github.com/standing-order/natura-synth/actions/runs/42739718991) ended canceled before verify completed; native and soak had passed. The new Strata-mode run is linked above. No full-CI or milestone-completion claim is made.

The owner requested two further directions. **Rhizome** uses warm bone/forest ink, exposed roots and seed caps; **Strata** uses dark jade, mineral facets and topographic contours. The original Canopy concept stays selectable. Direct routes are `/?design=rhizome` and `/?design=strata`; review Settings switches all three designs and the original without resetting parameters or modulation. No DSP, clock, parameter-schema or dependency change. All 14 controls remain available.

Final local verification: **24/24 browser checks** across Chromium, installed Chrome, Firefox and WebKit; **30 unit checks**, production build and zero Svelte/TypeScript errors or warnings. Browser checks measure actual rendered label contrast, gestures, typed/reset/keyboard control, shared-engine modulation, cross-concept switching, hit bounds, 75–200% Fit, High Contrast and reduced motion. Lowest tested text/background palette contrast is **5.45523:1 Rhizome / 6.14375:1 Strata**. Nine captures and hashes exist in `docs/screens/organic-study/`, including `two-options.png`; capture has zero page errors. No new CPU acceptance is claimed; M1 and the existing UI-performance gates remain open.

The preceding f82c34c [CI run](https://github.com/standing-order/natura-synth/actions/runs/42736185930) finished after its earlier report: native and soak pass, verify retains one WebKit paused-UI MIDI lead failure (**505.79882 ms**, limit **252.90249 ms**), with **125/126** browser checks passing. Its failure remains recorded; no threshold is relaxed. Current visual approval and full CI acceptance remain open.

On 2026-11-09 the owner supplied an external design direction, clarified that it should be used selectively, and authorized one section. Branch: `codex/organic-oscillator-study`. This is part of M6 visual review; it does not close M6 or start M7/Phase 2.

- [Open the design study](https://natura-synth-r14htm38m-campus-chaos.vercel.app/?design=organic) — deployment `dpl_Cy62sCnbff51neGKEBn71hDqakVB`, Ready / Preview at source `f82c34ca0e3bb52124ac2796ec0f101f8ab4e89d`. GitHub's Vercel status succeeds for that exact source. Anonymous HTTPS reaches the existing Vercel SSO gate (302); full authenticated hosted browser automation is still open. No bypass credential, saved authentication or access-setting change was used.
- The [initial branch CI](https://github.com/standing-order/natura-synth/actions/runs/42736185930) was running at its first report; its final 125/126 browser result and retained MIDI failure are recorded above. Do not treat this study as a completed milestone.

The optional `/?design=organic` route changes the oscillator bank alone: three irregular pods, an original SVG branching stem, pebble caps, seed switches and leaf growth along value arcs. All fourteen controls retain native gestures/keyboard input, shared LCD, numeric entry, context tools and EngineBridge modulation. Settings can switch the bank back to the original during playback. Existing fonts and plain technical labels remain. Palette, geometry and sizes are tokenized; High Contrast is flat and reduced motion adds no decorative animation. No dependency, C++, parameter or audio change.

- Final local verification: **30 unit checks**, zero Svelte/TypeScript errors or warnings, production build and diff whitespace checks pass. The initial focused panel suite passes **36/36** across Chromium, installed Chrome, Firefox and WebKit. After the readout-width refinement, all **8/8 final organic checks** pass across those four browsers, including native drag, keyboard/typed/reset, modulation through C++, in-place original comparison, 75–200% Fit, hit bounds, High Contrast and reduced motion.
- The lowest tested study text/background contrast is **6.27846:1**. Pointer/stone text contrast also exceeds 4.5:1. Four original/study captures and their hashes exist in `docs/screens/organic-study/index.json`; capture has zero page errors. See `docs/DESIGN_STUDY.md` for the review brief.
- The audio WASM remains `d4b89dda37af4bf6aca91f847de1963f54479a8798afb9e2b2127a2d580f82a1`; clock WASM remains `30b260b729d9f87148aa3202534ab24845447c6c6fe35660d392c2c236f2d6d4`. Existing M5 listening renders are unchanged. No new CPU result or reference-performance acceptance is claimed; the M6/M1/physical-device gates below remain open.

Review the section at actual size and enlarged: does it feel naturally grown and elegant, are its controls immediately clear, and does the restrained lime retain a technical edge? Owner visual feedback is the next step before any wider redesign.

## Milestone 6 · Panel UI · Awaiting owner visual approval; reference checks open

Owner authorized M6 on 2026-11-09 with "ok great. continue to the next step!". Phase 1 only, branch `codex/m6-panel`. Verified source: `afca1066b7fa19c3beb49e185584f3dc028e9b66`; application rendering source `ba715ee7d1f4cedd2fe607c751e27cc7103be5b7`. Subsequent report changes are documentation only. No M7 or Phase 2 work has started.

- [Play the panel](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/) · [48-view visual gallery](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m6/index.html) — open directly in the owner's normally signed-in Chrome; Vercel sign-in is required.
- [Green CI, attempt 2](https://github.com/standing-order/natura-synth/actions/runs/42724876176) · [raw CI measurements](docs/measurements/m6-ci-2026-11-09.json) · [local evidence](docs/measurements/m6-local-2026-11-09.json) · [per-tab UI measurements](docs/measurements/m6-ui-profile-2026-11-09.json).
- [Panel guide](docs/PANEL.md) · [accessibility checklist](docs/PANEL_ACCESSIBILITY.md) · [capture manifest](docs/screens/m6/index.json) · [unchanged audio render index](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m5/INDEX.md).

### Built

The 1280 × 800 hardware panel follows the specified 48/36/380/244/92-pixel regions, 36-pixel walnut cheeks and five signal-flow columns. It exposes 52 main parameters plus POWER, all 228 schema parameters across the application, eight lazy-mounted Deck tabs, a compact sixteen-cell sequencer plus the existing detailed editor, four playable octaves, wheels, Hold, POWER, first-run guidance, zoom/Fit/Fullscreen and Classic/Night/High Contrast. Original SVG identity, favicon and Phase 1 PWA icon assets are included. Jost 5.3.0 is added under OFL-1.1; all four font families are self-hosted and actual notices are bundled. No other dependency was added.

Controls support horizontal/vertical drag, Shift/right fine drag, wheel, double-click reset, Cmd/Ctrl numeric entry, keyboard operation and 600 ms viewport-clamped tooltips. Rack reordering starts only on its dedicated handle, with keyboard alternatives; all seven Mix thumbs retain native continuous dragging. Separate rack scroll space prevents overlay scrollbars covering lower controls. Native dialogs trap focus and return it correctly. Every tested text/background pair exceeds 4.5:1; the lowest tested Classic/Night/High Contrast pairs are 5.21323 / 5.56838 / 11.46213:1. Base targets are at least 24 × 24 pixels at 100%; reduced motion and flat High Contrast textures are implemented.

C++ supplies keyboard-bank metadata and four held-note masks appended without shifting existing telemetry offsets. Panel Hold is independent of learned CC64 and coexists with a physical pedal/MPE reconfiguration; panic/POWER clear it. Schema 7 makes twelve explicit short-label changes and preserves all IDs, indices, ranges, defaults and full names. Sound, patch and timing decisions remain in C++; EngineBridge owns all UI communication.

### Verification

- **110 native cases / 189,253,783 assertions**, 818.99 seconds; **29 unit tests**; zero type errors/warnings; generation/build and **120 locked licence checks** pass. The focused held-mask/Hold/allocation run passes three cases / 105 assertions.
- **200/200 serial built-preview checks**, 8.8 minutes, across Chromium, installed Chrome, extracted Edge, Firefox and WebKit. **120/120 Linux CI browser checks**, 10.4 minutes, pass on the fresh attempt with unchanged assertions. The initial attempt's WebKit page.goto load timeout (119/120, before functional assertions) is preserved; only the failed verify job was rerun. Earlier scrollbar, misplaced-test and concurrent 2.666819 ms MIDI observations are retained in DECISIONS/local evidence.
- **396/396 stereo native/WASM pairs** and five MIDI exports are bit-identical. All 396 PCM hashes and all five MIDI-file hashes also match M5. Both channels, four rates and Eco/High/Ultra are covered. The metadata-expanded audio WASM is `d4b89dda37af4bf6aca91f847de1963f54479a8798afb9e2b2127a2d580f82a1`; clock WASM remains `30b260b729d9f87148aa3202534ab24845447c6c6fe35660d392c2c236f2d6d4`. All **171 CI build files** match the local build byte for byte.
- Full-FX High 4x CI clock gate: **600.192000 seconds / 225,072 quanta**, zero missed quanta, host-clock divergence, event/control/page errors. Sparse active-voice samples range **4–8**, with eight-voice capacity; this is not a constant held-eight stress test. Preserve the separate failed virtual-output diagnostic: **622 underruns / 6.634255 seconds** on AMD EPYC 7763. The owner's engine-clock acceptance policy is unchanged.
- All **48 screenshots** exist at 1280 × 800 and 2560 × 1600: three themes × eight tabs × 100%/200%. Their manifest hashes and packaged preview bytes match, gallery fonts load locally and its page has no errors. Visual approval is still the owner's action.

### CPU and frame observations

Native verify-runner High 4x CPU: **3.60989% mono / 33.95060% full FX**, sixty measured audio seconds after ten warm-up seconds. Its CPU model was not captured; this is not M1 acceptance. These are separate from the M3 UI figures below.

Installed Chrome on Apple M3, 1280 × 800, full-FX musical fixture 9, High 4x / 48 kHz, ten-second warm-up and at least thirty measured audio seconds per tab, with fresh sequential contexts. Controls/key indicators/playheads retain a 60 Hz ceiling. Passive scope/modulation/peak graphics use 20 Hz; background graphics pause under modals while the engine and MIDI I/O continue. Static regions/art and animated overlays are cached separately. CPU uses raw CDP main-thread ThreadTime; TaskDuration and process counters are retained separately. RAF cadence is not physical display presentation.

| Tab | Main thread, % one core | RAF callbacks/s | Scope updates/s |
| --- | ---: | ---: | ---: |
| MOD | 6.36678 | 60.04996 | 20.01665 |
| LFO | 5.48566 | 60.00133 | 19.98934 |
| SEQ | 5.81596 | 60.02865 | 20.02065 |
| ARP | 5.15698 | 60.02465 | 20.01932 |
| VOICE | 5.79099 | 60.01465 | 20.01599 |
| FX | 6.77143 | 60.01266 | 20.01532 |
| TUNE | 5.20393 | 60.02065 | 19.98468 |
| BROWSER | 5.21744 | 60.02529 | 20.03061 |

All measured M3 CPU values exceed five percent; **no UI CPU-budget pass is claimed**. The unavailable M1 reference and physical frame delivery remain open by the owner's instruction. All eight short runs have zero clock/event/page errors and reported output underruns. Voice counts are sparse musical samples, not constant held-eight processing. Preliminary low-frame-rate/high-CPU results remain documented.

### Known limits and Deferred

Normal signed-in Chrome runtime access was confirmed for the preceding panel source 21997d9. The final branch deployment is Ready through GitHub/Vercel status and its DNS/TLS resolves to normal Vercel SSO; owner browser activity interrupted the final manual visit. Complete authenticated five-browser hosted automation remains open. No rejected preview-bypass credential, saved authentication, or site-access change was used.

M1, Intel i5/Eco, Windows, physical MIDI/MPE/audio interfaces and manual screen-reader review remain open. Preserve the Linux virtual-output failure, first-attempt load timeout and concurrent timing observation; final serial tests do not erase them. The live top bar shows actual output, and Settings offers the working silent CPU benchmark rather than an invented engine CPU number.

Deferred by ownership: M7 recording/song/expanded editing/audio export; M8 preset/project state, A/B/undo and Natural Selection; M9 complete Settings/PWA distribution, full help and marketing. Scala parsing and live engine CPU remain explicit engine/host prerequisites. No fake actions, shipped stubs or TODOs are introduced. No Phase 2 work.

### Review and listening checklist — stop here

1. Review each theme/tab at 100% and 200% in the gallery; check labels, knob visibility, Deck scrolling, focus and contrast. SPEC 12.2 requires "Visual baselines approved" before M6 closes.
2. In the panel, try a knob drag, Shift/right fine drag, wheel, reset and typed entry. Verify Drive Mix follows its thumb and the rack moves only from its handle; try keyboard Hold and pitch return.
3. Start quietly. Load Living Canopy in FX, Play effects study, adjust Mix, then Stop and hear tails. Compare the [M5 listening room](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m5/index.html); its ten original WAVs are unchanged. Check for clicks, stable stereo and clear tails on the usual interface.
4. Record browser/device and any exact issue. Owner visual/listening feedback is pending. Wait for "continue" before M7; reference/hardware acceptance stays open.

## Milestone 5 · Effects · Accepted for continuation; reference checks open

Owner authorized M5 with "ok, continue". Phase 1 only. Branch [codex/m5-effects](https://github.com/standing-order/natura-synth/tree/codex/m5-effects). Verified baseline implementation source: `b8640d55b146a6aaf406e844bc7ae5ea838d01da`. The slider correction below is a UI-only follow-up.

- [Playable synth](https://natura-synth-dx6i729pu-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Ten original listening studies](https://natura-synth-dx6i729pu-campus-chaos.vercel.app/renders/m5/index.html) and [render index](https://natura-synth-dx6i729pu-campus-chaos.vercel.app/renders/m5/INDEX.md).
- [Slider correction CI — passed](https://github.com/standing-order/natura-synth/actions/runs/42699763449); [baseline implementation CI — passed](https://github.com/standing-order/natura-synth/actions/runs/42611943047).
- [Effects behavior](docs/EFFECTS.md), [DSP measurements](docs/DSP_NOTES.md), [raw CI report](docs/measurements/m5-ci-2026-11-09.json).

### Owner feedback and slider correction · 2026-11-09

The owner confirmed normal preview access, gave general positive sound feedback ("ok it's good") and reported that dragging Drive Mix lifted the whole Drive card. The draggable card ancestor reproduced the defect: the thumb stalled at 0.525870 during a drag expected beyond 0.7. Drag initiation now belongs only to the existing ↕ handle; card drop targets and accessible earlier/later controls remain.

All **20 effects browser checks** pass locally across Chromium, Chrome, Edge, Firefox and WebKit. The new check drags all seven Mix thumbs continuously in both directions, observes **zero card drag starts**, and preserves the engine rack order. Handle dragging, keyboard reorder, fixed EQ/Comp slots, playback/tails and all ten WAVs also pass. **25 unit tests**, generated-file consistency, **119 locked licence checks**, build and zero type errors/warnings pass. The correction is deployed at source `cd851601076447855be840d1092fa2227f572b22`: Vercel displays Ready / Preview and the exact commit. The synth loads in the owner's normally signed-in Chrome; anonymous access remains a 302 to Vercel SSO. Full five-browser hosted automation remains pending, and the owner resumed browser interaction before a manual hosted thumb-drag check. All three CI jobs pass: **108 native cases / 189,253,682 assertions** (664.78 seconds), **25 unit tests**, **99 Linux browser checks** and **396/396 bit-identical stereo pairs**. The new 48 kHz High full-FX musical soak completes **600.000000 seconds / 225,000 quanta**, with zero missed quanta, divergence, event/control/page errors and an empty watchdog history. Sampled active voices range from **4–8**; this is not constant held-eight-voice CPU acceptance. Preserve its separate failed playback diagnostic: **646 virtual-output underruns / 6.890235 seconds** on AMD EPYC 7763. The owner-selected engine-clock policy is unchanged. The verify-job native CPU observation is **2.91993% mono / 27.06010% full FX**, sixty audio seconds after ten warm-up seconds; its CPU model was not captured and it is not M1 acceptance. [Correction measurements](docs/measurements/m5-slider-drag-2026-11-09.json) preserve the regression, preview proof and CI provenance. DSP and listening renders are unchanged; prior measured CPU and hardware limitations below still apply. Detailed listening feedback is recorded in SOUND_REVIEW.md.

### Built

Seven original portable C++ modules: four-character 4x Drive with autogain; two chorus characters and three-phase Strings; 4/8/12-stage Phaser; Tape/BBD/Digital Delay with sync, loop filters, ducking and safe above-unity feedback; dispersive 2/3-arm Spring, eight-line Plate and sixteen-line Hall; six-control EQ plus Mix; stereo-linked soft-knee Comp. The first five reorder, with EQ/Comp fixed last. Every module has On/Mix and whole-rack bypass. Ten-millisecond transitions and retained tails use fixed shared histories and a small old-write overlay. Bypassed tails retain their existing algorithm while a new mode is prepared. Spring topology changes do not invent transient excitation.

FX sit after Master Drive and before master volume, oversampled safety limiting/DC and the final ceiling. The numerical guard/meter cover actual intersample peaks. The inactive rack retains exact M4 audio. Schema 6 appends 58 controls while preserving every field of all 170 M4 definitions. Continuous FX destinations use the existing reference-voice policy; MIDI learn, macros and locks reach the C++ audio path. EngineBridge owns all UI communication. Canonical study loading restores order through the ordinary transition path.

Device I/O rejects stale positive timestamp epochs, waits for actual worklet progress and never rebases already-announced MIDI timestamps on a large outlier. A connected input can be reselected without closing its receiver. MIDI delivery polls prepared events independently of UI painting in shared and MIDI-only MessagePort transports, while selected outputs retain their established anchor cadence. Audio-only meters no longer query device timestamps. Bounded watchdog records preserve the first events and latest overflow, with unchanged duplicate/catch-up error counting. CI runs the full gate in its own fresh job. No dependency or Phase 2 work is added. The audio heap is fixed at 64 MiB, clock adapter at 64 KiB; prepare allocates/touches histories before POWER, and rendering/transitions/fixture loads allocate zero memory.

### Baseline measurements · b8640d5

- Native CI: **108 cases / 189,253,682 assertions**, 822.11 test seconds. Generated metadata and all 119 locked permissive licences pass. No shipped stub/TODO.
- Web: **25 Vitest tests**, zero type errors/warnings, **96 Linux** checks and **160 local** checks across Chromium, Chrome, Edge, Firefox and WebKit. Hosted automation at baseline b8640d5 awaits access approval. That baseline private Vercel preview is READY at its exact source; the UI-correction deployment is recorded above. The earlier 150-check hosted run and matching binary/WAV/header/layout proof use source `4a92fcce39241f8c7915bf0b29a1015d6716762b`, before the MIDI delivery changes, and remain separate evidence. No final-source hosted pass is claimed.
- **396/396** stereo native/WASM pairs are bit-identical across eighteen dry patches, five sequencers, ten effects studies, four rates and three qualities. **276** legacy pairs match the saved final M4 PCM; five MIDI exports match byte for byte. All ten FX studies are deterministic at 1/17/64/128/512/4,096-frame blocks.
- Four-rate rack switching residuals are **−80.36 to −90.45 dBFS**. Integrated constant-sine switching/panic/POWER is **−86.34 to −88.79 dBFS**; the original factory-replacement variant now measures **−83.80 dBFS or lower**, with the unchanged −50 dBFS limit. Delay retiming is −95.67 dBFS. Tail comparisons, including bypass plus a new mode selection, have **zero sample difference**.
- Sixty seconds of full-rack extreme changes at every rate: no NaN/Inf or event errors, actual pre-limiter maximum **3.95 FS**, final peak **0.966051 FS**, DC below −40 dBFS. Delay at 115% feedback remains finite and self-oscillates; largest wet peak 1.46545 FS. EQ transfer, linked compression, Drive autogain and stereo reverb decay measurements are in DSP_NOTES.
- Real macOS CoreMIDI virtual ports: outgoing interval error at most **0.107184 ms**, reference/running errors at most **0.305599% / 0.344828%** after two bars; frame-derived rate error at most 0.318287%. Both pages have zero watchdog gaps and the follower stops. The redundant-selection sequence retains reception after the fix. This does not establish physical wire jitter.
- Final CI full-rack soak: **600.362667 audio seconds / 225,136 quanta**, 48 kHz High, the eight-voice polyphonic patch, sequencer and all seven enabled nonzero mixes. The musical sequence samples contain 6–8 active voices; this is not a constant held-eight-voice stress measurement. **Zero missed quanta, clock divergence, event/control/page errors.** Separate playback diagnostic **failed: 244 virtual-output underruns / 2.602505 seconds**. Host: AMD EPYC 9V74 80-Core Processor. The owner's engine-clock acceptance policy is unchanged; strict playback remains the CLI default.

The independent final Mac run of the same musical fixture completes **600.277333 audio seconds / 225,104 quanta**, with zero missed quanta, divergence, event/page errors or reported playback underruns and an empty clock-event history. This is muted headless M3 output, not physical or M1 acceptance.

Three alternating matched native trials on Apple M3/arm64, 48 kHz High, seed 123, warm-up ten and measurement sixty audio seconds; process CPU/audio:

| Fixture | Final M4 reference | M5 | Relative change |
| --- | ---: | ---: | ---: |
| First Light, mono | 2.24141% | 2.27553% | +1.52226% |
| Canopy Motion, eight voices | 16.54380% | 16.52160% | -0.13419% |
| Living Canopy, full FX + sequencer | — | 21.09470% | New workload |

Both unchanged-workload regressions meet ten percent. Raw trials and earlier development measurements are retained in docs/measurements. These M3 measurements do not establish M1's mono/full-rack budgets.

The latest short Mac profile completes **30.016000 seconds / 11,256 quanta**, with zero gaps, divergence, event errors or reported output underruns. Main-thread CPU is **6.23890%** and RAF cadence **59.99933/s**. The five-percent UI budget is **not met** on this M3 observation; the designed-panel performance pass remains M6. This short profile does not replace the 600-second or physical-reference gates.

### Known issues and Deferred

- **Full hosted automation is pending; normal signed-in Chrome loads the correction.** Automatic approval review rejected extracting the existing Vercel preview-bypass credential and saving temporary browser authentication without mechanism-specific authorization. The owner has been asked to allow temporary test access or use normal sign-in. No site access settings have changed. M5 is not complete until the hosted gate is checked.
- **M1 acceptance remains open at the owner's request.** Full-rack CPU on M3 is not a substitute for the required reference. UI CPU remains above five percent. Windows, Intel i5 Eco, physical MIDI/MPE/clock and USB/Bluetooth/interface behavior remain unverified. General positive owner listening feedback is recorded above; detailed study/device listening remains open.
- Preserve the current playback result above and all prior output/clock failures. The M4 CI diagnostic had 201 underruns / 2.143865 seconds; all six M3 Linux failures and both Mac watchdog failures remain recorded. Successful short or virtual observations never erase those failures or close physical acceptance.
- The M5 initial hosted 139/140 startup failure, Linux WebKit stale-epoch failure, native receiver reselection failure and original factory-replacement click failure remain in separate measurement files. The earlier M5 CI soak at source 4a92fcc failed at 20.032 seconds with two missed quanta, zero total frame divergence and zero output underruns; its complete timeline is retained. Its unchanged-code confirmation stopped on late initial MIDI packets, which then received the independent-delivery fix. A separate Mac full-FX soak at that earlier source failed at 260.138667 seconds with two watchdog discontinuities, zero total divergence and zero reported output underruns. Its full timeline is also retained, and the short clean profile above does not supersede it. The over-frequent anchor-correlation probe and first corrected-run follower watchdog failure are also retained; the unchanged final loopback confirmation passes.  The later 64554fd CI run failed at 60.010667 seconds with two discontinuities and 30 underruns / 0.319980 seconds. Detailed 5d2a29d runs failed at 90.026667 seconds on M3 and 40.021333 seconds on fresh Intel CI; each recorded a repeated host frame followed by a 256-frame catch-up, with no within-callback change. All full timelines remain separate evidence. The owner-selected clock policy was not weakened.
- The current panel is the working core UI. M6 retains designed controls and UI performance; M7 retains advanced sequencer editing/recording/song/file workflows; M8 retains complete project/preset persistence, factory library and loudness fitness. No Phase 2 work.

### Render index and producer listening gate

Ten original twelve-second, 48 kHz Ultra stereo float32 WAVs, seed 123, no normalization. Sequencer input stops at eight seconds; the remaining four seconds reveal releases/tails. The final ten milliseconds use POWER fade and end at zero. These are engineering studies, not factory loudness-fitness claims. [Listening room](https://natura-synth-dx6i729pu-campus-chaos.vercel.app/renders/m5/index.html).

- **Four Embers:** compare the four drive characters and usable autogain.
- **Fern Choir / Turning Fronds:** check stereo motion and smooth chorus/stage changes.
- **Echo Species:** compare Tape/BBD/Digital repeats and listen after Stop.
- **Coiled Rain / Copper Pool / Canopy Hall:** check Spring drip, Plate density and Hall decay.
- **Carved Bark / Soft Gravity:** check tone shaping and linked dynamics without harshness or pumping.
- **Living Canopy:** check clarity and timing with eight voices, lanes and the full rack.
- Live: check reorder, On/Off, FX Bypass, patch changes and POWER. A bypassed tail should finish in its existing space, even if the next mode is prepared.

Record browser, device, study/settings and observations in SOUND_REVIEW.md. **Owner approved continuation to M6 after reviewing the slider correction. Full hosted automation and reference/device acceptance remain open; no Phase 2 work.**

## Milestone 4 · Transport and sequencer core · Ready for listening; reference checks open

Phase 1 only. The owner authorized M4 with "continue" and explicitly chose locks, polymeter and MIDI-file round trips now, with advanced editing left for M7. Branch [codex/m4-transport-sequencer](https://github.com/standing-order/natura-synth/tree/codex/m4-transport-sequencer). Runtime source: `c06b3913edd2cf1445f984d87b974b5ab20dc085`. Subsequent report/evidence commits are documentation only.

- [Playable synth](https://natura-synth-92zv7gwgy-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Five original listening renders](https://natura-synth-92zv7gwgy-campus-chaos.vercel.app/renders/m4/index.html) and [render index](https://natura-synth-92zv7gwgy-campus-chaos.vercel.app/renders/m4/INDEX.md).
- [Final implementation CI](https://github.com/standing-order/natura-synth/actions/runs/42566156188) — both jobs passed. The earlier pre-phase-fix green run remains separate evidence.
- [Behavior and limits](docs/SEQUENCER.md), [DSP measurements](docs/DSP_NOTES.md), [raw final CI report](docs/measurements/m4-ci-2026-11-09.json).

### Built

A portable integer clock provides tempo, tap, swing, five meters, metronome and count-in. Sixteen patterns expose all step fields, four-note Poly, five directions, ten scales/root, keyboard transpose/latch, entry, copy/clear and exact boundary switching. Eight lock slots preserve ordinary base edits and patch changes; two audible modulation lanes have independent lengths. The six-mode arp includes sustain, latch and captured six-note chord memory; sequencer notes feed it. Web MIDI clock leads/follows with Start/Stop/Continue/SPP. Both tempo estimation and phase detection use original device timestamps, compensating delayed delivery. Fixed-memory C++ MIDI-file primitives support exact raw round trips and bounded quantized pattern conversion. The UI is the working core editor; all musical logic stays behind EngineBridge in C++.

### Verified results

- Native CI: **87 cases / 110,867,128 assertions**, 594.44 test seconds. Zero render allocations with sequencer/clock output active. Generated metadata and all 119 locked permissive licences pass.
- Web: **20 Vitest tests**, zero type errors/warnings, **75 Linux** checks and **125 hosted** checks across Chromium, installed Chrome, Edge, Firefox and WebKit. A deliberately slow module load and POWER-resume clock probe protect device initialization. Both deployed WASM files and five WAV hashes match local output. Authenticated 200 / anonymous 302, correct isolation/nosniff headers, no feedback script, no overflow at 390/720/1440 px.
- Twelve 600-second onset scenarios at 60/120/174 BPM and four rates have **zero sample error**. Swing/micro, tempo changes, ties/slides and switches pass. Seeded probability is **5,109/10,000 (51.09%)**; 16/15/7 lanes realign after **1,680 steps**. Locks start on their sample and smooth normally.
- **276/276** stereo native/WASM pairs are bit-identical across eighteen patches plus five sequencers, four rates and three qualities. All **216** legacy comparisons match final M3 PCM. Five MIDI exports also match byte for byte; raw MIDI note/velocity/gate round trips cover 1,024 notes.
- Actual macOS virtual-port clock, 48 kHz: maximum observed output interval error **0.107184 ms**; reference-BPM error **0.305094%** and actual running-rate error **0.344828%** after two bars. Both pages have zero watchdog gaps. The phase-rate test now checks actual speed, not only the displayed estimate. This is virtual scheduling, not physical wire jitter.
- Final CI soak: **600.320000 audio seconds / 225,120 quanta**, 48 kHz High, eight voices and River Chords running. **Zero missed quanta, host-clock divergence, event/control/page errors.** Playback diagnostic **failed**: 201 virtual-output underruns / 2.143865 seconds; available=True. Default virtual host buffer; final reported base/output latency 10.667/40.000 ms. Host: AMD EPYC 7763 64-Core Processor. Acceptance is the owner's selected engine-clock policy; strict playback remains the CLI default.

Three alternating matched native trials on Apple M3/arm64, 48 kHz High, seed 123, warm-up ten and measurement sixty audio seconds; process CPU/audio:

| Fixture | Final M3 reference | M4 | Relative change |
| --- | ---: | ---: | ---: |
| First Light, mono | 2.17897% | 2.24134% | +2.86236% |
| Canopy Motion, eight voices | 16.88710% | 16.67190% | -1.27435% |
| River Chords, sequencer and lanes | — | 16.99930% | New fixture |

Both matched changes meet the ten-percent regression allowance. Unmatched CI probes on AMD EPYC 7763 64-Core Processor are 4.28130% mono and 33.72860% River Chords. Full FX are not present and these hosts do not establish M1 targets. Full trials: docs/measurements/m4-native-cpu-2026-11-09.json.

### Known issues and Deferred

- The final Linux virtual-output diagnostic reports **201 underruns / 2.143865 seconds** despite the clean engine clock. Preserve it as a failed output observation. The owner-selected headless clock gate passes; physical/default-device output acceptance remains open.
- **M1 acceptance stays open at the owner's request.** Windows, Intel i5 Eco, physical MIDI/MPE/clock equipment, interfaces and producer listening remain unverified. Virtual-port success does not close those gates.
- The latest short Mac UI diagnostic fails after 10.005333 measured seconds with **2 quantum discontinuities**, zero clock divergence and zero reported output underruns. Main-thread CPU is **13.05207%** in that partial observation. The earlier complete thirty-second profile is 11.81868%, with zero gaps/underruns. Both remain recorded; the five-percent UI/reference budget stays open for the designed panel/performance work. No cause is attributed and no failed observation is relabeled as a pass.
- Preserve all six M3 Linux output failures and both M3 Mac watchdog failures below. M4 also retains its first clock startup failures, earlier two-page Mac gaps, the initial UI failure and the pre-fix 2.83334% running-rate failure. The corrected phase gate, current CI and earlier runs have separate reports.
- M7 retains advanced editing, smoothed lanes, live recording, song chain, shared Undo/Redo, breeding/mutation, full browser MIDI workflows and audio/loop export. Current MIDI scratch is 64 KiB / 4,096 notes; pattern conversion takes the first 64 steps and rejects incompatible shared chord velocity/gate. CLI import does not apply file tempo/meter automatically.
- M6 retains the designed panel and UI performance pass; M8 retains full project/preset persistence and the complete factory library. No M5 or Phase 2 work has started. No shipped M4 path contains a stub/TODO and no dependency was added.

### Render index and producer listening gate

Five original ten-second, 48 kHz Ultra stereo float32 WAVs, seed 123, no effects/normalization. Each ends at zero using the existing 10 ms POWER fade; the earlier hard-cut ending is corrected. The phase fix preserves all five WAV bytes. The listening room links players, downloads, exact metrics and INDEX.md.

- **Clockwork Seed:** do the sixteenths sit solidly against the metronome, with clear gaps?
- **Moss Pocket:** does 57% swing at 92 BPM feel right; do accents bite and slides connect?
- **Seven Stones:** can you count seven eighths and hear the phrase land cleanly?
- **River Chords:** do cutoff and stereo lanes evolve naturally around the chords? Full live 16/15/7 alignment takes 210 seconds at 120 BPM.
- **Prism Ladder:** do the sequencer chords feed a clear, steady two-octave arp?

On the owner's normal device, also check pattern switches, patch changes and POWER for clicks, then lead/follow the actual drum machine or DAW. Record observations in SOUND_REVIEW.md. **Stop at M4 and wait for "continue" before M5.**

## Milestone 3 · Modulation · Ready for listening; reference checks open

Owner authorized continuation with "sounds good! continue" on 2026-11-08. Phase 1 only, branch [codex/m3-modulation](https://github.com/standing-order/natura-synth/tree/codex/m3-modulation). Application implementation: 32796a346497afa353ee38bf727bcf120fd1cc68; adopted acceptance harness: c0b647260f2ef4bb60f42b9866a0a6d75566be52. The UI preserves snapshot identity and caches static SVG attributes; the engine bytes remain unchanged. The C++ cache optimization is baa3b1c88581e9c4ba4ef99d39a11173f74750c5; packed telemetry remains in place. Cache/native-WASM comparisons preserve exact PCM.

- [Playable synth](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Six new listening renders](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/renders/m3/index.html) — stereo WAV players and downloads.
- [Silent speed check](https://natura-synth-2r4b4n8lq-campus-chaos.vercel.app/benchmark.html).
- [Implementation CI](https://github.com/standing-order/natura-synth/actions/runs/42538451607) — passed: both jobs, 60 native cases, 16 Vitest tests, 51 Linux browser checks, 216 exact stereo comparisons and the ten-minute headless engine-clock gate. Output observations remain separate diagnostics, per the owner’s explicit instruction. Subsequent report/evidence commits are documentation only.

### Built

Two seeded LFOs have all seven shapes, free or meter-aware tempo divisions with dotted/triplet variants, phase, polarity, depth, fade and Free/Key/Global behavior. A looping Mod Env joins the amp/filter contours. Sixteen fixed C++ matrix slots support signed amounts, via sources and four curves. OSC3/noise into pitch, either cutoff and FM run at every internal sample; other routes interpolate over sixteen base samples. Modulators continue while unassigned; oscillator-three pitch works in LO mode. Moving PWM boundaries receive edge correction.

Four macros each have eight ranged targets and validated UTF-8 labels. The six new C++ audition patches have four useful labeled controls. Source jacks, drop assignment, context menus, potential-range spans and live dots are available on the generated UI. Rapid edits retain their sequence until C++ acknowledges validation. The narrow-screen Via selector has a specific five-browser regression.

Classic Mod Mix blends OSC3/noise into oscillator and filter modulation through a five-millisecond-smoothed wheel. CC1 follows ordinary MIDI channels and MPE zone managers. Release velocity updates at key-up even under sustain. MIDI Learn captures CCs, supports global/per-preset scope and channel capture, edits reversed or forward ranges, and exports/imports opaque C++ preferences. Bad imports preserve existing mappings. Browser storage only transports those preferences; C++ owns mapping and precedence.

The schema has 149 implemented parameters and preserves all 91 prior IDs, ranges, defaults and indices. Eighteen original basic patches are present. No dependency was added. Tempo/meter controls are LFO references; transport and sequencer are later milestones. See docs/MODULATION.md and docs/MIDI.md.

### Validation and measurements

- Native: all 60 cases, 109,954,392 assertions, passed in final Linux CI. Includes allocation counting, all supported rates/qualities, timing, sources, curves/via, every eligible destination, macro limits/ranges, mapping scope/round trip, block independence and queued edits. The targeted final modulation suite passes locally: 20 cases, 9,380,731 assertions.
- Stability: the M3 fixture runs sixty seconds per sample rate, with eight voices, audio-rate modulation and feedback. No NaN/Inf or event errors. Largest pre-limiter peak 0.692488; worst absolute mean DC 0.0000430066. M3 low-band transition fixtures measure -93.9472 dBFS above 8 kHz. Moving PWM boundary step is 0.916667 versus 1.96 without that correction. Existing oscillator, filter and transition measurements also pass.
- Native/WASM: all 216 stereo pairs are bit-identical across eighteen patches, four rates and three qualities. The twelve earlier patches retain identical stereo bytes against the saved M2 engine at 48 kHz High, seed 123. WASM: 187,212 bytes, SHA-256 7ec74d1df02f4bdf7257502c08a52b466ad7750ad8aac0909076aafdcf02e21d; fixed 16 MiB memory.
- Web: 16 Vitest tests; zero type errors/warnings; all 119 locked package licences verified. All 85 hosted checks pass in Chromium, installed Chrome, Edge, Firefox and WebKit. Exact deployed engine and six WAV hashes match local output. Authenticated 200 responses have COOP same-origin, COEP require-corp and nosniff; anonymous requests redirect to Vercel sign-in. No feedback script is injected. Desktop, 720 px and 390 px layouts have no horizontal overflow; all phone matrix fields are 134 px wide.
- Previous engine-build local real-time soak: actual Chrome on Apple M3, 48 kHz High, eight-voice Canopy Motion loop. 600.320000 audio seconds, 225,120 quanta, zero missed quanta, zero host-clock/frame divergence, zero event errors and zero browser-reported playback underruns. Muted headless output; physical-device acceptance is separate. The two fresh UI-fixed local runs are retained as failed diagnostics below. Report: docs/measurements/m3-m3-soak-2026-11-08.json.

The separate repeating-audition native probe measures 16.1818% of one core over three trials (warm-up ten, measurement sixty audio seconds, seed 1); it includes note releases/restarts. See docs/measurements/m3-looping-native-cpu-2026-11-08.json.

Three-trial performance on Apple M3 / arm64, 48 kHz High, seed 123, ten audio seconds warm-up and sixty measured seconds. Native figures are process CPU/audio; browser figures are offline elapsed/audio proxies.

| Fixture | Native one-core percent | Chrome proxy percent |
| --- | ---: | ---: |
| First Light, mono | 2.31952 | 2.69723 |
| Forest Choir, eight voices | 14.94210 | 16.86815 |
| Cross Current, eight voices + Filter 2 | 17.79510 | 18.60875 |
| Canopy Motion, eight voices + modulation | 17.29450 | 19.92940 |
| Wild Current, mono audio-rate modulation | 4.55647 | 5.23337 |

Full eighteen-patch data: docs/measurements/m3-m3-2026-11-08.json. Matched alternating comparisons to the saved M2 native executable are below the ten-percent regression allowance: First Light 2.19012% → 2.25761% (3.08157%, five trials), Forest Choir 13.9339% → 14.8802% (6.79135%, three trials), Cross Current 16.5264% → 17.7973% (7.69012%, three trials). See m3-mono-regression-2026-11-08.json and m3-poly-regression-2026-11-08.json. Three matched pre-cache/current Canopy trials reduce CPU from 19.8391% to 17.3404% (12.5948%) with identical PCM; m3-cache-cpu-2026-11-08.json retains all trials. Historical unmatched percentages do not establish a regression.

Final CI headless clock run: 600.426667 audio seconds at 48 kHz High, 225,160 quanta, zero missed quanta, zero host-clock divergence, zero event/page errors. Playback diagnostic: 0 virtual-output underruns totaling 0.000000 seconds; that observation passes for this run. Default virtual host buffer, 128-frame worklet. Runner: AMD EPYC 9V45 96-Core Processor. Reported final base/output latency: 10.667/32.000 ms. The engine hash equals the protected preview. Warmed native CI probes: 2.67708% mono and 20.2514% Canopy Motion on this different host. These do not establish M1 acceptance. Full report: docs/measurements/m3-ci-2026-11-08.json.

### Known issues and Deferred

- The two UI-fixed default-output Chrome runs stopped around 300.4 and 280.34 context seconds, each with two watchdog quantum discontinuities and zero browser-reported playback underruns. Available snapshots/progress are retained in docs/measurements/m3-ui-local-first-failure-2026-11-08.json and m3-ui-local-second-failure-2026-11-08.json; missing samples are not reconstructed. No cause is attributed. The earlier successful engine-build run remains separate; default-device/reference validation stays open.
- Six earlier Linux virtual-output checks reported 16, 32, 25, 1,082, 463 and two playback underruns; every engine-clock watchdog stayed continuous. The last used a 1024-frame virtual host buffer and measured two output underruns/0.042665 s over 600.490667 audio seconds. All six source/hardware reports remain under docs/measurements/m3-ci-*-failure-2026-11-08.json. No cause is attributed.
- The separate controls retain default-rate/heavy, 48 kHz/heavy, light and buffer comparisons. After the UI fix, the short aligned-server probe records three default-buffer/heavy, zero 1024-buffer/heavy and zero light/default-buffer underruns. Full reports: m3-ci-controls-2026-11-08.json, m3-ci-cached-controls-2026-11-08.json, m3-ci-server48-controls-2026-11-08.json and m3-ci-ui-controls-2026-11-08.json.
- The owner explicitly selected SPEC 11.4 headless engine-clock acceptance, preserving output diagnostics and keeping M1 reference acceptance open. Duration, missed quanta, clock divergence and event/page errors remain blocking in every mode. Strict playback stays the CLI default and also requires available zero-underrun statistics; CI uses the engine-clock mode and ordinary virtual host buffer. This does not turn failed default-device observations into passes.
- The short M3 UI profile improves from 17.8458% to 9.52018% main-thread CPU; a warm comparison is 18.2090% to 9.95185%. This still exceeds the five-percent reference budget on this host. Keep the UI budget open for the designed panel/performance pass and M1 testing. Full profile: docs/measurements/m3-ui-profile-2026-11-08.json.
- Apple M1 reference CPU acceptance remains open at the owner's instruction. M3 and hosted-runner results do not establish it. Windows, physical USB/MPE controllers, microphones/interfaces and owner listening remain unverified.
- Full-effects/sequencer CPU and soak targets await those implementations. Sequencer modulation lanes and FX destinations appear with their modules. The designed panel is Milestone 6; library, full preset/project state and the 64-preset bank are Milestone 8. No Phase 2 work has started.
- MIDI preferences are stored per browser origin. Export a backup to carry them to another preview. The current patches are engineering auditions, not the loudness-matched factory library.

### Listening checklist

1. Canopy Motion: smooth shared filter breathing, clear chord notes and stable stereo motion.
2. Pollen Pulse: hollow PWM and a steady looping contour, without chatter or clicks.
3. Tidal Steps: useful dotted steps, gentle random drift and responsive wheel depth.
4. Glass Orbit: clear key restarts, natural fade-in and a coherent unison centre.
5. Copper Circuit: classic vibrato/filter motion with bass weight through feedback.
6. Wild Current: controlled audio-rate texture through the second filter. On your normal device, also try macro ranges, source drops and a learned controller.

Render index: web/public/renders/m3/INDEX.md. Listening observations belong in docs/SOUND_REVIEW.md. Stop after the final milestone report and wait for the owner's "continue" before Milestone 4.

## Milestone 2 · Polyphony, analog and input · Ready for listening; reference hardware open

Owner authorized continuation on 2026-11-08 and explicitly kept Apple M1 reference testing open. Phase 1 only, on [codex/m2-polyphony-input](https://github.com/standing-order/natura-synth/tree/codex/m2-polyphony-input). Implementation SHA: 55dfce6121ac154ca1a8e8f2e95648ca10c3dfb8. Subsequent report changes are documentation only.

- [Open the playable synth](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Four new listening renders](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/renders/m2/index.html) — stereo WAV players and downloads.
- [Silent engine speed check](https://natura-synth-7sf4m76kb-campus-chaos.vercel.app/benchmark.html).
- [Implementation CI](https://github.com/standing-order/natura-synth/actions/runs/42506211953) — passed: 39 native cases, 5 Vitest tests, 30 Linux browser checks, 144 bit-identical stereo parity cases and the ten-minute soak.

### Built

Mono, Legato, Poly and Unison share a preallocated 32-voice playable bank. Released voices are stolen oldest first; held voices are ranked by envelope and VCA gain, including velocity. A stolen slot fades for 3 ms before reuse. Poly unison is capped by the total voice budget. Topology, quality and patch changes crossfade through a prepared 10 ms snapshot.

Added seeded voice genes and drift, waveform asymmetry/curvature, stereo spread, bounded feedback, browser audio input, a four-mode state-variable Filter 2 with Off/Series/Parallel routing, and Eco/High/Ultra quality. C++ owns MIDI parsing and timestamp conversion, lower/upper MPE zones, RPN bend ranges, sustain, pressure/slide, velocity curves, default CCs, program changes and computer-keyboard mapping. EngineBridge transports device input. Real device permissions occur only on explicit Connect actions; streams stop on disconnect, POWER off or connection failure.

The generated schema exposes 91 implemented parameters and preserves the first 57 shipped IDs, ranges, defaults and positions. Twelve original C++ basic patches are available, including Forest Choir, Orbit, Understory and Cross Current. These remain engineering patches rather than the later factory library. No runtime dependency was added.

### Validation and measurements

- Native: 39 cases, 53,912,685 assertions, all passing locally. Includes zero allocation, note timing, priority, stealing, sustain, MPE, keyboard release, all rates/qualities and sixty seconds of randomized eight-voice feedback/external input at each sample rate. Worst randomized peak with the limiter deliberately disabled: 4.47637; worst absolute mean DC: 0.00010387. The separate extreme-input matrix stays at or below the enabled limiter's 0.966051 ceiling.
- DSP: worst tested M2 transition residual -64.5448 dBFS against the -50 dBFS limit; worst maximum-DNA alias spur -99.7659 dB; tested input-resampling passband error below 0.000335 dB.
- Native/WASM: all 144 stereo comparisons are bit-identical across twelve patches, four rates and three qualities. Engine: 132,649 bytes, SHA-256 6d7e479b1c1e7fbdc16993371d5477e5052427632829ee0499b9981a4558428e; fixed 16 MiB memory.
- Web: 5 Vitest tests pass, types have zero errors/warnings, generated files and all 119 dependency licences check cleanly. All 50 built-preview browser checks pass in Chromium, installed Chrome, extracted Edge, Firefox and WebKit. All 50 hosted checks pass against the exact protected preview, including the startup race, permission boundaries, cleanup, benchmark cancellation/retry and downloads.
- M3 real-time soak: 600.341333 seconds, 225,128 render quanta, zero missed quanta, zero host-clock divergence, zero event errors and zero browser-reported playback underruns. Muted headless Chrome, eight-voice C++ looping fixture, High 4x. Report: docs/measurements/m2-m3-soak-2026-11-08.json.
- M3 performance: three trials per patch, seed 123, 48 kHz, High 4x, ten audio seconds of warm-up and sixty measured seconds. First Light: native 2.11605%, browser elapsed/audio 2.29379%. Forest Choir, eight voices: 13.7159% / 14.1966%. Cross Current, eight voices with Filter 2: 16.1433% / 16.4789%. The browser figure is an offline proxy, not AudioWorklet CPU. Full data: docs/measurements/m2-m3-2026-11-08.json. A matched-control comparison to the Milestone 1 implementation on this M3 measures a 9.678% increase, within the ten-percent regression allowance; see m2-mono-regression-2026-11-08.json. The earlier full benchmark is retained separately. Linux CI also records 3.87469% for one voice and 26.9991% for eight voices on its different runner; those are informational rather than M1 acceptance figures. CI soak: 600.398367 seconds at 44.1 kHz, 206,856 quanta, zero missed quanta and zero clock divergence. Summary: docs/measurements/m2-ci-2026-11-08.json.

The protected preview returns authenticated 200 responses with COOP same-origin and COEP require-corp; anonymous access redirects to Vercel sign-in. Hosted engine bytes and all four WAV hashes match local output. No Vercel feedback script is injected. Desktop, 390 px and 720 px layouts have no horizontal overflow. The owner's desktop Chrome could not be opened because the Mac was locked; no physical-device claim is inferred from headless tests.

### Known issues and Deferred

- Apple M1 one-voice and full-system CPU acceptance stays open at the owner's request. M3 results do not substitute for it.
- Windows, the Intel i5 Eco check, physical MIDI/MPE controllers, microphones/interfaces and listening on the owner's device remain unverified.
- The full-effects/sequencer soak and performance target remain release gates for Milestones 4/5. The current soak uses the fixed C++ audition fixture.
- Mod-wheel routing and MIDI learn are Milestone 3; clock/transport is Milestone 4; the designed panel and full library are later milestones. No Phase 2 work has started.

### Listening checklist

1. Forest Choir: can you hear every chord note clearly, with useful stereo width and a smooth tail?
2. Orbit: does the unison feel wide and alive while keeping its centre?
3. Understory: does feedback add growl while the bass stays solid through legato notes?
4. Cross Current: do the independent bends and timbre movements stay clear through Filter 2?
5. On your normal device, are stealing, quality/patch changes and All notes off quiet? With your controller, do sustain and MPE tails feel natural?

Render index: web/public/renders/m2/INDEX.md. Listening feedback belongs in docs/SOUND_REVIEW.md. Stop after this report and wait for the owner's "continue" before Milestone 3.

## Milestone 1 · Core voice · Ready for listening; reference performance open

Owner approved Foundation and wrote "continue" on 2026-11-08. Branch: [codex/m1-core-voice](https://github.com/standing-order/natura-synth/tree/codex/m1-core-voice). Phase 1 only.

- [Open the playable core voice](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/) — Vercel sign-in required.
- [Run the silent engine speed check](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/benchmark.html) — cancellable, with downloadable JSON.
- [Listen to the eight renders](https://natura-synth-nhnxv433z-campus-chaos.vercel.app/renders/m1/index.html) — in-browser players and WAV downloads.
- [Core voice CI — passed](https://github.com/standing-order/natura-synth/actions/runs/42466280150). Implementation/preview SHA: b83b1d9f6ee2519ead0910284860cf2b99da2b79. Later report changes are documentation only.

Implemented three morphing band-limited oscillators, sync and through-zero FM, saturating mixer, four-mode implicit nonlinear ladder with bass compensation, two ADSRs with three curves, VCA/output, mono priorities, sample-offset notes, glide and 10 ms patch changes. The generated UI exposes 57 parameters through EngineBridge and eight original C++ basic patches.

### Performance follow-up · Verified and deployed; M1 reference open

The owner wrote "continue" and answered "No—keep the M1 check open" on 2026-11-08. Added a silent worker benchmark through EngineBridge, cancellation/retry, downloadable reports with engine hash, and a matching native warm-up option. Candidate DSP/compiler optimizations did not establish a reliable gain and were removed. The engine binary and listening audio remain unchanged. The installed-Chrome, three-trial M3 report records native medians of 1.976–2.063% and browser worker elapsed/audio medians of 2.048–2.165% across the eight patches. The engine SHA-256 remains 518977a7b4bd6cc355134614494afd0053fde61ef22d2c4de423e2899c4234ea. Raw measurements: docs/measurements/m1-m3-2026-11-08.json. All 25 built-preview browser checks pass, including the WebKit cancellation/restart regression and exact downloaded report contents. Types have zero errors/warnings, generation/licenses/build pass, and all 64 parity pairs remain bit-identical. Final protected preview: 25/25 hosted checks pass, including Chrome, Edge, Firefox, Chromium and WebKit. CI run 42466280150 is green: 23 native cases, 3 Vitest tests, 15 built-preview browser checks and 64 bit-identical parity pairs. Benchmark cancellation/retry and downloaded report contents pass; no audio device opens. Placeholder contrast uses the muted token. All eight hosted WAV hashes and the 43,359-byte engine hash match the originals. Anonymous visits redirect to Vercel sign-in; COOP/COEP stay enabled. Implementation SHA is b83b1d9; subsequent report updates are documentation only.

### Initial core-voice sound measurements

- Native: 23/23 cases, 2,374,576 assertions. CTest 100% pass. Three Vitest tests pass. Types: zero errors/warnings. Production build and permissive-license inventory pass.
- Native/WASM: 64/64 bit-identical (8 patches × 4 rates × High/Ultra); maximum difference 0.
- Five-browser local suite: 25/25 pass, including eight WAV decoders and core musical controls.
- Worst saw/narrow-pulse High alias: -99.77 dB re fundamental; sync/FM: -116.65/-73.89 dB. All exceed the required rejection.
- Pitch worst 0.0028 cent; self-oscillation octave checkpoints worst 0.681 cent; all ladder modes within 0.05260 dB of the small-signal reference.
- Default bass compensation: worst 50 Hz loss 1.887 dB. All three envelope curves within 5% timing at four rates.
- Note/release, patch and cutoff-step click residual peaks: -75.03/-64.58/-75.03 dBFS through an 8 kHz high-pass, below -50 dBFS.
- Random audio-rate ladder modulation: 60 seconds each at 44.1/48/96/192 kHz, no NaN/Inf, maximum pre-limiter peak 3.2 (+10.1 dBFS), maximum DC 0.00001476. No rendering allocations; sample offsets and block independence pass.
- Apple M3 native CPU: 60 audio seconds / 1.14472 CPU seconds = 1.90787% of one core. Chromium WASM: 1.20391 wall seconds = 2.00652% wall/audio proxy; fixed 16 MiB. This does not verify the Apple M1 hard target.
- Eight six-second, 48 kHz Ultra stereo WAVs exist in renders/m1 and web/public/renders/m1, with an HTML listening page, INDEX.md and SHA-256 metrics. No normalization or effects.

### Hosted and CI verification

- GitHub Linux CI is green: 23 native cases, 3 Vitest tests, 15 browser checks, types/build, generated metadata, license check and 64 bit-identical native/WASM pairs.
- Exact protected preview above: 25/25 checks pass across Chromium, installed Chrome, extracted Edge 157, Firefox 159 and WebKit. All eight six-second WAVs decode. Their SHA-256 hashes match the published metrics; hosted WASM is byte-identical to the locally tested build (43,359 bytes).
- Authenticated page/assets return 200; anonymous page requests redirect with 302 to Vercel sign-in. COOP is same-origin; COEP is require-corp; crossOriginIsolated is true. No feedback toolbar is injected. This is a preview, with no production target.
- Linux runner CPU: after 10 audio seconds of warm-up, 60 seconds rendered in 1.93619 CPU seconds, 3.22699% of one core. This is a different host, not the M1 reference target.
- Local evidence: renders/m1-native-tests.txt, renders/m1/parity.json, renders/m1-native-cpu.json, renders/m1-wasm-cpu.json and hosted screenshots. CI artifacts include the CTest log, parity JSON, warmed native CPU JSON, browser results/report attachments and web build.

See docs/CORE_VOICE.md for methods and limits.

### Open verification and human review

Apple M1/current Chrome reference performance and Windows/physical-device tests remain unverified. The M3 browser measurement is close to 2%; performance sign-off remains open. M1 is not marked done while this hard requirement is unverified. The owner authorized continuation; no specific listening comments were supplied. See docs/SOUND_REVIEW.md. The owner has since requested continuation into Milestone 2; keep the reference-device requirement open.

### Deferred by milestone order

Milestone 2: poly/unison/legato modes, DNA, feedback/external input, Filter 2, user quality settings, Web MIDI/MPE and full computer-keyboard playing. Later: modulation matrix, editable sequencer/transport, effects, designed panel, versioned preset/project storage, factory fitness/loudness matching and PWA. The current phrase is a fixed C++ test fixture. No section 13 work. The existing three low-severity development-only npm advisories remain unchanged.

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

Technical Foundation exit criteria pass. Stop here and wait for "continue", as required by SPEC.md section 12.1 rule 4. At this Foundation gate, Milestone 1 had not started.

Listen with your usual interface or wired headphones:

- Is the 220 Hz tone steady and free of crackles?
- Does POWER fade quietly to and from silence?
- Do the frequency sweep and master-volume changes sound smooth?

Record feedback in docs/SOUND_REVIEW.md. Windows and physical audio-device checks remain unperformed; automated WebKit is not a claim of Safari hardware verification.

### Known issues

- Three low-severity npm audit entries derive from development-tool deepmerge use; no upstream fix is offered. No high or critical findings. This code is not in the shipped runtime.
- The preview contains a diagnostic sine only. The production sound engine and complete hardware QA matrix are not yet implemented.
