# M10 UI rendering measurements · 2026-11-12

Application source: `f912e0234e17dada3c92272b1e1f8072434a32bd`. Normal Classic preview; visual redesign remains deferred. This pass changes rendering only. No engine, musical clock, parameter or dependency changes.

The current source does not meet the five-percent UI budget on the local M3. All eight final short observations exceed five percent. Keep M10, the unavailable M1 reference and physical frame/output acceptance open. The application preview is Ready; current-source CI was blocked before execution by GitHub account billing/spending settings, not by a passing or failing test result.

## Method and limits

`tools/profile-ui.mjs` uses sequential fresh installed-Chrome contexts, Classic at 1280 × 800, the portable C++ full-FX fixture 9, 48 kHz High 4x, ten warm-up and thirty observed seconds per tab. CPU is CDP main-thread ThreadTime divided by wall time; TaskDuration is separate. RAF callbacks are not physical display delivery. Completed canvas draws are counted after stroke; preserved baseline builds observe SVG point writes. The phrase varies between four and eight voices. This is not constant-held-eight, M1 or physical-output acceptance. Local builds/tests and screenshot analysis were paused during the final sweep and paired comparisons. Other user applications remained running; this is not an isolated reference machine.

The repeated FX comparison alternates three baseline and candidate trials: before/after, after/before, before/after. Baseline files were copied before implementation from the validated tuning package (offline version `f3db0a80c54da77a3f01`, application source `6ac72a6`; report source `703123d`). Each report records build directory/revision, offline version and engine hash separately from the profiling script revision. Preserve every observation and compare ranges as well as medians.

## Implementation and visual verification

The fixed scope frame retains its SVG background and center line. Canvas displays the same 32 C++ sample values at the existing 20 Hz telemetry cadence; this adds no signal processing. Backing resolution follows theme, viewport and panel zoom outside the paint loop. Live modulation circles occupy separate SVG roots and move through composited transforms. Knob rotation preserves the original circular path, including non-square viewports. Fixed panel/control bounds contain layout, readout text nodes are reused, and offscreen effects contents use browser-native content visibility. Static sections no longer request forced compositor layers. Animation, telemetry and text update rates are unchanged.

Twelve POWER-off comparisons cover Classic, Night and High Contrast, MOD and FX, at 100% and 200%. Control/section/scope/rack rectangles and scroll dimensions match exactly. Pixels do not match exactly: mean absolute channel difference is at most 0.04415 on the 0–255 scale, maximum individual difference 55. Changed compositing produces small raster differences; no visual approval is inferred. A live full-FX inspection confirms a nonempty scope and three visible modulation dots. See `m10-ui-layout.json`.

## Exploratory observations retained

These are single diagnostic observations under changing local load, not effect sizes or budget passes. Earlier standalone canvas/dot experiments differ from the final combined renderer. Two interrupted candidate sweeps retain their completed rows; they are not full sweeps. The first interrupted sweep overlapped screenshot difference analysis on its first tab and is not a controlled CPU comparison.

| Configuration | FX CPU % | TUNE CPU % | Evidence |
| --- | ---: | ---: | --- |
| Fresh tuning baseline | 6.43021 | 5.30154 | `m10-ui-before.json` |
| Scope frame and fixed knob bounds | 5.95855 | 4.83590 | `m10-ui-after-initial.json` |
| More fixed bounds and text-node reuse | 6.13503 | 4.77452 | `m10-ui-after-contained.json` |
| Canvas alone with earlier boundaries | 6.03193 | 4.64830 | `m10-ui-after-canvas.json` |
| Separate SVG dots without culling | 6.76339 | 5.31663 | `m10-ui-after-dot.json` |
| Injected removal of static promotions + strict FX cards | 5.60022 | — | `m10-ui-ablation-layers.json` |
| Same injection + content visibility | 4.47854 | — | `m10-ui-ablation-culling.json` |
| Culling with original nested SVG dots | 6.26811 | 5.63504 | `m10-ui-rejected-original-dot.json` |
| Combined canvas, separate dots and culling, pre-rotation refinement | 4.89520 | 5.02977 | `m10-ui-combined-profile.json` |
| Additional transport text containment, rejected | 5.81891 | 5.36035 | `m10-ui-readout-profile.json` |

The original FX/TUNE timeline traces were diagnostic and include profiler overhead. They showed repeated SVG layout invalidations and substantial layer-tree work. They are not acceptance CPU measurements. No CPU target, test timeout or assertion was relaxed to make the candidate pass.

## Frozen-source observations

| Tab | UI CPU % | RAF callbacks/s | Scope draws/s |
| --- | ---: | ---: | ---: |
| MOD | 6.14117 | 60.094 | 20.043 |
| LFO | 5.21426 | 60.023 | 20.030 |
| SEQ | 6.02622 | 60.014 | 19.993 |
| ARP | 5.02720 | 60.009 | 19.992 |
| VOICE | 5.90069 | 60.023 | 19.996 |
| FX | 6.49112 | 59.988 | 19.996 |
| TUNE | 5.24977 | 60.023 | 19.997 |
| BROWSER | 5.69602 | 60.016 | 20.028 |

All eight are above five percent. All have zero observed missed quanta, event/control errors and page errors during their short windows. These are not ten-minute physical-output results. See `m10-ui-final-profile.json`.

The three alternating FX pairs give medians **6.51236% before / 5.90649% after**, a **9.303%** reduction. Baseline range **6.37329–6.56247%**, candidate **5.57796–6.00523%**. Every pair improves, but every paired observation also exceeds five percent. The separate eight-tab FX observation is 6.49112% and is retained; no guaranteed speedup on other machines or budget acceptance is inferred. See `m10-ui-paired-summary.json` and all six raw reports.

## Subsequent focus correction and regression coverage

The rendering measurements above cover source f912e02. The final application fe9fce5 adds only a guide-focus safety correction outside the paint loop; do not present the earlier short CPU sweep as a newly measured final-package sweep. Its final-package ten-minute FX clock/UI observation is recorded separately in m10-ui-soak.json.

The full initial sweep is 404/405 in 1,077.268301 seconds with no retries or skips. Its sole WebKit failure released a MIDI note while closing Help. The trace is retained and hashed in m10-ui-help-focus.json. A real focus-transfer probe reproduces the cutoff in both Chromium and WebKit, also on the previous validated tuning build. Before correction, focusing Close changes one held voice to zero while the document still has focus. After correction, it remains one through focus and close; explicit window blur still reduces voices to zero.

The final source passes all 145 focused checks across Chromium 158.0.8127.18, Firefox 159.0, WebKit 27.2, installed Chrome 157.0.8103.78 and Edge 157.0.4341.42: all docs/offline, panel, modulation and input cases, one worker, no retries/skips, 343.090047 seconds. It also passes 38 unit tests, with zero Svelte errors/warnings. These focused checks are not a second full 405-case sweep. The initial full-sweep failure remains visible. See m10-ui-browser.json, m10-ui-focused-final.json and m10-ui-versions.json.

The new offscreen FX regression initially selected a spinbutton instead of the actual threshold slider. That preflight run had four passes and one selector timeout; the corrected selector passes without changing the product or its timeout. The subsequent complete sweep exercises the corrected test in all five browsers.

Current-source CI did not run any tests. All three jobs stopped before their first step because of GitHub account payments/spending settings. No current CI pass or waiver is inferred; see m10-ui-ci.json. The engine, clock module, native renderer and all 17 reused listening WAVs retain their prior validated hashes; every current offline entry hash was checked locally. See m10-ui-identity.json.

## Final-package long-run observation

Source fe9fce5bd8d48ffedfe76cdc749199e4398812e8, installed Chrome 157.0.8103.78 / Apple M3, Classic FX, 48 kHz High, ten-second warm-up and 600.362667 observed audio seconds. The clock gate passes with 225,136 quanta and zero missed quanta, divergence, event/control/page errors or watchdog records. Reported muted headless playback has zero underruns / zero duration; do not substitute it for physical output or erase earlier Linux failures.

UI ThreadTime / wall is **5.57506%** (TaskDuration / wall **5.43715%**), **60.00500 RAF callbacks/s**, **20.00167 completed canvas draws/s**. This is above five percent. The host script records its SHA and clean tracked source; unrelated untracked local files make the general working-tree flag dirty. See m10-ui-soak.json.
