# M10 FX performance verification · 2026-11-13

**No application change ships from this pass.** The validated application remains `65766d1b4b0e7d29f4266594ff00251c280116fa`, private preview https://natura-synth-piber6aeo-campus-chaos.vercel.app/. Sound, timing, UI design, tokens, parameters, dependencies and update rates are unchanged. Three temporary CSS probes did not establish a useful reduction in measured layer work and were rejected.

UI CPU and output acceptance remain open. The fresh short FX result is **5.13549%**, above the five-percent limit. The continuous local FX engine clock passes, but Chrome's output diagnostic **fails with two underruns / 0.04625 seconds**. Neither the sustained CPU average below five nor seven passing short tabs erases those failures or establishes M1/physical acceptance.

## Diagnostic probes, not shipped changes

Installed Chrome 157.0.8103.78, Classic 1280 × 800, C++ full-FX fixture 9, 48 kHz High 4x. Each trace has ten warm-up and twelve traced seconds. Trace durations overlap, tracing adds overhead and CPU/cadence are not acceptance measurements. Filter to renderer main thread by Layout pid/tid.

| Probe | Layerize ms | Paint ms | Layout ms |
| --- | ---: | ---: | ---: |
| before | 176.608 | 54.764 | 12.301 |
| dots | 182.424 | 53.632 | 11.333 |
| empty | 171.984 | 54.016 | 12.190 |
| controls | 179.094 | 53.406 | 12.616 |

`dots` sets display:none only on inactive live SVGs. `empty` also skips empty knob-range overlays. `controls` retains size containment but removes per-control layout/paint containment. All CSS is temporary. A post-measurement application check confirms that the first two probes skip 82 inactive dots and, for empty, 45 empty ranges; all three active dots remain drawn in every probe. The containment probe actually applies contain:size. These small, mixed single observations do not establish a CPU gain. Keep the original implementation. See m10-fx-idle-probes.json and m10-fx-idle-trace-summary.json.

## Fresh unchanged-build observations

Use the unchanged tools/profile-ui.mjs: sequential fresh Chrome contexts, Classic 1280 × 800, the musical C++ full-FX fixture 9 at 48 kHz High 4x, ten warm-up plus thirty observed seconds. The phrase varies four to eight voices, not constant-held-eight. Main CPU is CDP ThreadTime / wall time, TaskDuration separate. RAF callbacks are not physical display delivery. Local build/test/render/image-analysis work was paused during accepted profiles and soak; other user apps remain running.

The first isolated FX baseline is **4.38717%**, below five. The later eight-tab sweep records FX at **5.13549%**, above five. Do not pick the favorable run or infer a cause for the variation. Both observations are from the same unchanged application.

| Tab | UI CPU % | RAF callbacks/s | Scope draws/s |
| --- | ---: | ---: | ---: |
| MOD | 4.77375 | 60.042 | 19.992 |
| LFO | 4.00240 | 60.054 | 19.996 |
| SEQ | 4.51811 | 60.023 | 19.997 |
| ARP | 4.21266 | 60.025 | 20.031 |
| VOICE | 4.55737 | 60.003 | 19.990 |
| FX | 5.13549 | 60.020 | 19.996 |
| TUNE | 4.95842 | 60.021 | 20.029 |
| BROWSER | 4.75027 | 60.055 | 20.029 |

Range **4.00240–5.13549%**, seven short observations below five and FX above. All eight have zero clock/event/control/page errors. See m10-fx-idle-before.json and m10-fx-idle-profile.json. No causal before/after effect size exists because no candidate was accepted.

## Ten-minute FX run

Fresh installed-Chrome context, Apple M3, FX view, 48 kHz High full FX, ten warm-up seconds. Engine clock passes **600.512 seconds / 225,192 quanta / 28,824,576 frames**, zero missed quanta, clock divergence, event/control/page errors and watchdog records. UI CPU is **4.70554%**, **60.00540 RAF callbacks/s / 20.00180 scope draws/s**.

**Output diagnostic fails: two underruns / 0.04625 seconds.** First reported at context time 170.960 seconds (one event / 0.01058 seconds), second by context time 601.280 seconds (two / 0.04625 cumulative). No cause is established. Preserve this Mac observation beside all Linux failures and prior zero-underrun local runs; it is not physical playback acceptance. Clock gate and output diagnostic remain separate under the owner's selected policy. See m10-fx-idle-soak.json.

## Identity and reused validation

All runtime source paths match application 65766d1, with no working runtime edits. All **190 selected local release files still match** the original SHA-verified CI artifact, including 160 offline entries, manifest/worker, guides, review material and 17 historical listening WAVs. Offline version **6d46cbb748e0bfbc14c1**, **7,615,032 bytes**. The audio/clock WASM and native renderer hashes are unchanged. See m10-fx-idle-identity.json and m10-fx-idle-build-parity.json.

Reuse the exact-runtime [green CI run 43534393397](https://github.com/standing-order/natura-synth/actions/runs/43534393397): **153 native cases / 844.46 seconds**, **261 Linux browser checks / 27.4 minutes**, **38 unit tests**, type/licence/generation/docs checks and exact native/WASM parity. **This pass does not claim a fresh CI run or functional test sweep.** Native M3 CPU remains the reused tuning medians **2.38177% mono / 20.9483% FX**, bound to the identical executable. Reused CI CPU is **3.56187% mono / 34.1582% FX**; verify hardware unrecorded, not inferred from the separate soak host. Original CI clock passes 600.469333 seconds but Linux output fails 98 / 1.045265 seconds. All previous Linux failures and the unrelated WebKit 8.974501 ms late pulse remain.

M10 remains open for UI/M1/low-end/physical/browser/hosted requirements, all individual sound/groove and visual approvals, and MTS-ESP/live AudioWorklet CPU. The explicit feature-deferral proposal is pending owner approval; neither feature has been silently waived and no Phase 2 work starts. Existing render indexes and the listening checklist remain in PROGRESS.md.
