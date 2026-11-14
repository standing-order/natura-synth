# M10 transport readout measurements · 2026-11-13

Frozen application `65766d1b4b0e7d29f4266594ff00251c280116fa`, branch `codex/m10-transport-readout`. Phase 1 only; visual design stays deferred. The existing output now occupies an absolute position inside a fixed flex slot. Its text can lay out locally without sizing the tab strip or invalidating the document root. Ordinary selectable text, output/status semantics, accessible name, typography/color, alignment, C++ values, formatting and update cadence remain. No DSP, EngineBridge, parameter, dependency or token changes.

The layout regression is fixed; a CPU speedup is **not established**. Two paired observations are slower and one is faster. Ranges overlap and the candidate median is 1.954% higher. FX still exceeds five percent in the eight-tab sweep. M1/physical CPU/display/output acceptance stays open.

## Causal checks and geometry

A corrected count-in/play/stop test first fails against the validated 937ec69 baseline with a **6-pixel** readout boundary shift. The fixed build passes six theme/zoom cases in installed Chrome and all thirty combinations across the five-browser sweep. Complete text stays inside its box and remains selectable; the original output/status name and aria-live=off remain verified. The initial test used Restart, which deliberately skips count-in; preserve that failed setup separately from the corrected baseline regression. No musical behavior changed to make the test pass.

In twelve diagnostic traced seconds, baseline transport text produces **101 document-root layouts / 27.830 ms**. The temporary CSS/DOM experiment produces 102 partial OUTPUT-root layouts / 11.323 ms. The actual built candidate produces **102 partial OUTPUT-root layouts / 10.683 ms**, with zero transport document-root layouts. Local glyph layout remains. Tracing adds overhead, durations overlap and its cadence sample includes trace shutdown; do not use diagnostic CPU/cadence as acceptance measurements.

All **90 local panel/FX/readout checks pass in 245.179327 seconds** across Chromium 158.0.8127.18, Chrome 157.0.8103.78, Edge 157.0.4341.42, Firefox 159.0 and WebKit 27.2, serially without retries/skips. This includes the six new readout cases in each browser, all seven FX Mix drags, offscreen 200% edits, keyboard, themes, reduced motion and tab access. All 38 unit tests, zero type errors/warnings, 120 licence checks and documentation checks pass locally. Documentation still covers 230 parameters, 64 recipes and seven PDFs / 105 pages.

Twelve static MOD/FX captures across three themes and 100/200% retain every selected control/section/scope/rack rectangle and scroll dimension. Actual text Range rectangles and computed font/line-height/color match the baseline in **all six theme/zoom combinations**. Output-slot dimensions intentionally become fixed; these are different from the old text-sized box. PNGs have small compositing/raster differences: maximum mean absolute channel difference **0.00686914 / 255**, maximum individual difference **148**. No final visual approval is inferred. See m10-transport-alignment.json and m10-transport-browser.json.

## CPU method

Use the unchanged tools/profile-ui.mjs: sequential fresh installed-Chrome contexts, Classic 1280 × 800, portable C++ full-FX fixture 9, 48 kHz High 4x, ten warm-up plus thirty observed seconds per tab. The musical fixture varies four to eight voices; it is not constant-held-eight. CPU is CDP main-thread ThreadTime / wall time, TaskDuration separate. Count RAF callbacks and actual completed scope strokes; RAF is not physical display delivery. Local builds/tests/renders/image analysis are paused during the accepted measurements; other user applications remain running.

Baseline files were copied from validated application 937ec69 before implementation (offline version 82c36d3f2d46e36bebf1). Candidate offline version is 6d46cbb748e0bfbc14c1. Actual build revision/directory, engine hash and offline version are separate from the profiling script revision. A fresh initial baseline measured **4.79020% FX / 5.46296% MOD**; it is not a paired effect size. See m10-transport-before.json.

Three MOD pairs alternate before/after, after/before, before/after. Positive change means a slower candidate. Preserve every result.

| Pair | Before CPU % | After CPU % | Relative change |
| --- | ---: | ---: | ---: |
| 1 | 4.64913 | 4.98997 | +7.331% |
| 2 | 4.74305 | 4.77106 | +0.591% |
| 3 | 5.25908 | 4.83575 | -8.049% |

Medians are **4.74305% baseline / 4.83575% candidate**, **1.954% higher**. Baseline range 4.64913–5.25908%; candidate range 4.77106–4.98997%. Every candidate pair is below five percent, but there is no consistent CPU improvement. Do not replace this comparison with the earlier unpaired 5.46296% baseline to claim a speedup. See m10-transport-paired-summary.json and all six raw reports.

## Eight-tab observation

| Tab | UI CPU % | RAF callbacks/s | Scope draws/s |
| --- | ---: | ---: | ---: |
| MOD | 4.77385 | 59.991 | 19.997 |
| LFO | 4.22568 | 60.018 | 19.995 |
| SEQ | 4.65157 | 60.024 | 20.030 |
| ARP | 4.22422 | 60.024 | 19.997 |
| VOICE | 4.06642 | 59.995 | 19.998 |
| FX | 5.05219 | 59.991 | 20.030 |
| TUNE | 4.00550 | 60.024 | 19.997 |
| BROWSER | 4.83919 | 60.022 | 20.030 |

Seven tabs are below five percent in this short observation. **FX is 5.05219%, above budget**. All eight have zero missed quanta, event/control/page errors and reported output underruns. Rates remain approximately 60 RAF callbacks / 20 scope draws per second. This is not M1, physical display or continuous ten-minute acceptance. See m10-transport-profile.json.

## Sound identity

Both WASM modules, the local native renderer and all seventeen historical listening WAVs remain byte-identical to the prior validated layer candidate. Reuse the bound tuning M3 native medians **2.38177% mono / 20.9483% full FX**; these are not fresh native trials or an M1 pass. Offline version 6d46cbb748e0bfbc14c1 contains **160 files / 7,615,032 bytes**. No sound is rerendered, normalized or newly approved. See m10-transport-identity.json.

## Sustained local observation

Installed Chrome 157 / Apple M3, MOD view, full-FX fixture 9, 48 kHz High 4x, ten warm-up seconds: **600.298667 seconds / 225,112 quanta / 28,814,336 frames**, with zero missed quanta, clock divergence, event/control/page errors, watchdog records or reported headless-output underruns. Sustained UI CPU is **4.36534%**, **60.00493 RAF callbacks/s / 20.00053 scope draws/s**. Other local builds/tests/renders/image analysis remained paused through completion. This MOD observation is distinct from the preceding candidate's FX-view run and is not a paired effect size or an M1/physical pass. See m10-transport-soak.json.

Fresh live inspection confirms a nonempty canvas (138 nontransparent pixels), three visible modulation dots, keyboard activity and complete Playing text within the fixed output bounds. No graphic or text was hidden to obtain the result. See m10-transport-live-graphics.json.

## CI clock and private preview

The current CI native job passes **153 cases / 844.46 seconds**. Its engine-clock gate passes **600.469333 seconds / 225,176 quanta / 28,822,528 frames**, zero misses/divergence/event/control/page errors or watchdog records. The separate Linux virtual-output diagnostic **fails: 98 underruns / 1.045265 seconds**, AMD EPYC 7763 64-Core. Keep this and every previous failure under the owner's selected engine-clock policy; it is not physical-output acceptance. See m10-transport-ci-soak.json.

[Private preview](https://natura-synth-piber6aeo-campus-chaos.vercel.app/) is Ready / Preview, deployment dpl_B9proN7ZRJNM8NMBcueptmECotVA. Anonymous HTTP is 302 to Vercel SSO. A normal background browser reaches Authentication Required / Log in to Campus Chaos; the synth is not verified through that unsigned-in session. No bypass credential, saved authentication, cookie/profile extraction or access-setting change. Normal signed-in hosted UI/full matrix/authenticated asset bytes remain open. See m10-transport-preview.json.

## Final CI and package identity

[Run 43534393397, attempt 1](https://github.com/standing-order/natura-synth/actions/runs/43534393397) passes all three jobs on source 65766d1: **153 native cases / 844.46 seconds**, **261 Linux browser checks / 27.4 minutes**, **38 unit tests**, zero type errors/warnings, 120 licence checks and current generation/docs checks. Exact parity covers **396 stereo comparisons, five MIDI exports, two advanced exports, 102 canonical documents, 29 library PCM24 exports, 60 tuning/canonical cases and both tuning exports**; fixed **67,108,864-byte memory**, zero imports. Fresh CI native CPU is **3.56187% mono / 34.1582% FX**, ten warm-up plus sixty audio seconds, High 4x. Verify-runner model is unrecorded; do not infer it from the separate soak host or treat it as M1 acceptance. See m10-transport-ci.json and m10-transport-ci-parity.json.

The 109,719,675-byte panel-results artifact matches GitHub SHA-256 **9cdd2ead3aaa82e80eacc5aaab94799c869c6afc1380915853c98707d1ef8645**. All **190 selected local/CI release files match**, including all 160 offline entries, manifest/worker, review files, historical references and tuning-listening files. This does not establish authenticated hosted asset bytes. See m10-transport-build-parity.json.

M10 remains open for UI/reference/physical/browser/hosted acceptance, all individual sound/groove decisions, MTS-ESP/live AudioWorklet CPU and final visual identity. Preserve every previous failed observation, including the WebKit 8.974501 ms late pulse and all Linux virtual-output failures. No Phase 1 sign-off, Phase 2 or visual redesign work. Render indexes and the listening checklist are in PROGRESS.md.
