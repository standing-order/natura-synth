# M10 live-graphics layer measurements · 2026-11-13

Frozen application `937ec692334e82b1a6e04cbbf58f5f2a262c98b8`, branch `codex/m10-live-layers`. Phase 1 only; visual design stays deferred. Remove five explicit compositor hints from scope, modulation dots, source/output meters and pilot lamp. The browser chooses their layers. Drawing, animation, telemetry and text rates, canvas content, transforms, engine, EngineBridge, parameters, dependencies and tokens are unchanged.

UI CPU acceptance remains open. All six paired FX observations exceed five percent; MOD, VOICE and FX exceed five percent in the final eight-tab sweep. Neither M3 measurements nor RAF callbacks establish the unavailable M1 or physical frame/output acceptance.

## Method

Use the unchanged `tools/profile-ui.mjs`: fresh installed-Chrome 157.0.8103.78 contexts, Classic 1280 × 800, portable C++ full-FX fixture 9, 48 kHz High 4x, ten warm-up plus thirty observed seconds. The musical fixture varies four to eight voices; it is not constant-held-eight stress. CPU is CDP main-thread ThreadTime divided by wall time, with TaskDuration separate. Count actual completed scope draws and RAF callbacks. No concurrent local build, test, render or image-analysis job during profiling; other user applications remain running.

Baseline files were preserved from the validated `fe9fce5` application, offline version `31e764a8844f04989492`, before changing source. Three pairs alternate before/after, after/before, before/after. Each raw report records the script revision separately from the actual build revision, engine hash and offline version. Candidate offline version is `82c36d3f2d46e36bebf1`. Preserve every trial.

## Exploratory observations retained

These are separate single observations, not controlled effect sizes or reference passes. The strict transport-readout experiment reduced deck paint in a trace but retained 100 document-root layouts in twelve seconds; reject it. The frozen candidate keeps the previous readout rule. Tracing adds overhead; its CPU/cadence metrics are diagnostic only.

| Configuration | FX CPU % | MOD CPU % | Evidence |
| --- | ---: | ---: | --- |
| Fresh previous renderer | 5.32897 | 5.85832 | m10-readout-before.json |
| Strict-size transport readout, rejected | 5.48593 | 5.76383 | m10-readout-after.json |
| Temporary removal of hints on that readout experiment | 4.44328 | 4.81132 | m10-readout-no-promotions.json |

The last row uses injected CSS on the readout experiment and is not the standalone frozen layer change. Do not treat those sub-five-percent observations as its acceptance result. The earlier rendering experiments and failures remain in M10_UI_PERFORMANCE.md.

## Frozen FX pairs

| Pair | Before CPU % | After CPU % | Reduction |
| --- | ---: | ---: | ---: |
| 1 | 5.43777 | 5.30823 | 2.382% |
| 2 | 6.26824 | 5.18481 | 17.284% |
| 3 | 6.31476 | 5.40707 | 14.374% |

Medians are **6.26824% before / 5.30823% after**, **15.315% lower**. Every pair improves, but every observation exceeds five percent. Baseline range 5.43777–6.31476%; candidate range 5.18481–5.40707%. Local load varies; do not generalize this effect size to M1, another browser/OS or physical output. See m10-layers-paired-summary.json and all six raw reports.

## Eight-tab observation

| Tab | UI CPU % | RAF callbacks/s | Scope draws/s |
| --- | ---: | ---: | ---: |
| MOD | 5.40113 | 60.024 | 20.030 |
| LFO | 4.74285 | 59.989 | 19.996 |
| SEQ | 4.87583 | 59.959 | 19.998 |
| ARP | 4.85680 | 60.023 | 20.030 |
| VOICE | 5.21682 | 59.990 | 19.997 |
| FX | 5.56167 | 60.023 | 19.997 |
| TUNE | 4.68484 | 60.021 | 19.996 |
| BROWSER | 4.47907 | 60.020 | 20.029 |

All eight have zero missed quanta, event/control/page errors and reported output underruns. The scope cadence remains approximately 20 Hz while RAF is approximately 60 Hz. Five tabs are below five percent in this short observation; MOD, VOICE and FX are above it. See m10-layers-profile.json.

## Geometry, interaction and sound identity

Twelve POWER-off comparisons cover Classic, Night and High Contrast, MOD/FX, at 100% and 200%. All selected control/section/scope/rack rectangles and scroll dimensions match exactly. Pixels differ slightly: maximum mean absolute channel difference 0.03992074 on the 0–255 scale, maximum individual difference 39. The captures were compared before profiling. No final visual approval is inferred. See m10-layers-layout.json.

All 60 existing panel/FX interaction checks pass serially in five browsers, 172.447817 seconds, with no retries/skips. This includes knob/slider input, all seven FX Mix drags, offscreen editing/focus at 200%, keyboard telemetry, themes, reduced motion and tab access. All 38 unit tests, zero type errors/warnings, 120 licence checks and documentation checks pass. Documentation still covers 230 parameters, 64 recipes and seven PDFs / 105 pages.

Both WASM modules, the local native renderer and all 17 listening WAVs are unchanged by SHA-256. Reuse the bound tuning M3 native medians **2.38177% mono / 20.9483% full FX**; these are not new native trials or M1 acceptance. See m10-layers-identity.json. No new sound is claimed or normalized. The historical fifteen-reference and two-tuning render indexes remain authoritative.

## Diagnostic trace

In twelve traced seconds, main-thread Layerize duration fell from 193.526 ms to 157.589 ms; event counts were 721 and 720. Paint totals were 101.683 ms and 96.172 ms. These events overlap and tracing adds overhead; do not add them into a CPU estimate or use them as acceptance metrics. The transport still triggers document-root layout: 100 baseline and 101 candidate text-change invalidations. The earlier strict readout retained 100 as well, which is why it was rejected. That layout work remains an engineering issue. See m10-layers-trace-summary.json.

A fresh live MOD-view check confirms a nonempty scope canvas (135 nontransparent pixels), three visible modulation dots and the complete Playing transport text within its bounds. No graphic was hidden to obtain the CPU result. See m10-layers-live-graphics.json.

## Sustained local observation

The frozen application passes **600.234667 seconds**, **225,088 quanta / 28,811,264 frames**, with zero missed quanta, clock divergence, event/control/page errors, watchdog records or reported headless-output underruns. It observes **4.77349% main-thread CPU**, **60.00227 RAF callbacks/s / 19.99853 scope draws/s**, after ten warm-up seconds in installed Chrome on M3, 48 kHz High full FX. Other local build/test/render/image-analysis work was paused until completion. This one sustained sub-five-percent observation does not erase the three above-budget tabs or establish M1/physical acceptance. See m10-layers-soak.json.

## Final CI, package and preview

[Run 43389226791, attempt 1](https://github.com/standing-order/natura-synth/actions/runs/43389226791) passes all three jobs on frozen source 937ec69: **153 native cases / 545.64 seconds**, **243 Linux browser checks / 24.9 minutes**, **38 unit tests**, zero type errors/warnings, 120 licences and current generation/docs checks. Exact parity covers **396 stereo comparisons, five MIDI files, two advanced exports, 102 canonical documents, 29 library PCM24 renders, 60 tuning/canonical cases and both tuning exports**; fixed 67,108,864-byte memory, no imports. Fresh CI native observations are **3.55923% mono / 34.3531% full FX**, ten warm-up plus sixty audio seconds, High 4x. That verify-runner model is unrecorded; do not infer it from the separate soak host. See m10-layers-ci.json and m10-layers-ci-parity.json.

The CI clock gate passes **600.490667 seconds / 225,184 quanta / 28,823,552 frames**, zero missed quanta, divergence, event/control/page errors or watchdog records. Its separate Linux virtual-output diagnostic **fails: 15 underruns / 0.15999 seconds**, AMD EPYC 9V74 80-Core. The owner-selected engine-clock policy leaves that failure visible without changing the automated gate. Preserve every earlier Linux failure and the unrelated 8.974501 ms WebKit late pulse. See m10-layers-ci-soak.json.

The downloaded 109,680,761-byte panel-results artifact matches GitHub SHA-256 `5e83a2afe90114fe5a3df2e6b2faf36efc4867ba4969553f0b6bebadfb790237`. All **190 compared release files are byte-identical** locally and in CI, including all 160 offline entries, manifest/worker, review files, historical references and tuning-listening files. Offline package is **7,614,823 bytes**. See m10-layers-build-parity.json. This comparison does not claim authenticated hosted asset identity.

[Private preview](https://natura-synth-np2p6dre3-campus-chaos.vercel.app/) is Ready / Preview, deployment `dpl_EtSAWnT96SzR5BKbfoebbjnG3aF5`. Anonymous HTTP stays 302 to normal sign-in. Native hosted verification stopped when the user changed Chrome during navigation; current visible hosted UI, full hosted automation and authenticated hosted bytes remain open. No bypass credential, saved authentication, cookie/profile extraction or protection change. See m10-layers-preview.json.

M10 remains open for CPU/layout, M1/low-end/physical/browser/hosted acceptance, all individual sounds/groove, MTS-ESP/live AudioWorklet CPU and final visual identity. No Phase 2 or visual redesign work. The fifteen original references and two tuning comparisons retain their bytes and historical source identities; use PROGRESS.md for render links and the listening checklist.
