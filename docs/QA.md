# Natura Synth QA

## Milestone 10 candidate · in progress

The owner authorized this pass after the fully green M9 gate and can test a Mac with usual headphones/speakers. Use [the acceptance ledger](M10_ACCEPTANCE.md) for SPEC 12.3, the Mac tester round and open requirements. Visual design stays deferred; no Phase 2 work. Historical results below remain historical and do not close current hardware or listening gates.

The new MIDI-output regression first fails against the M9 build in both shared-memory and MessagePort modes: selecting the active output closes/reopens it, clears its queue and sends Stop. Validate a requested connected port before changing the working one; keep same-object selection idempotent and restore a rejected picker choice. The corrected regression and the local review export/persistence checks pass 12/12 across Chromium, installed Chrome, Firefox and WebKit (36.4 seconds). No C++ DSP, clock mapper, musical timestamps or audio binaries change.

The M10 review page curates fifteen existing, hash-verified reference WAVs and provides 64 initially pending individual factory verdicts, groove notes and an explicit JSON download. Notes stay local; no feedback is transmitted and no owner approval is inferred. Its artifact and instrument pages are separate; the review form cannot modify the library. The review archive is online only.

M9 starting evidence: [green CI](https://github.com/standing-order/natura-synth/actions/runs/43113623998), 146 native cases, 225 browser checks, 38 unit tests, all native/WASM parity and the 600.512-second headless clock gate. Retain the failed 18-underrun virtual-output observation. The M10 exact-source release gates and final measurements will be recorded before handoff.

## Milestone 6 validation

[Final CI](https://github.com/standing-order/natura-synth/actions/runs/42724876176), source `afca1066b7fa19c3beb49e185584f3dc028e9b66`, passes all three jobs after rerunning only a first-attempt WebKit navigation timeout. The original 119/120 browser result remains recorded. Final results: 110 native cases / 189,253,783 assertions / 818.99 seconds; 29 unit tests; 120 Linux browser checks; 200 serial five-browser local checks; zero type errors/warnings and 120 locked licence checks. All 396 native/WASM stereo pairs and five MIDI exports are exact and also retain M5's hashes. All 171 CI build files match locally.

The 600.192-second full-FX High clock run renders 225,072 quanta with zero missed quanta, divergence or event/control/page errors. Its separate virtual-output statistic fails at 622 underruns / 6.634255 seconds; preserve it under the unchanged owner-selected engine-clock policy. Samples show 4–8 active voices, not constant held-eight stress. Native verify CPU is 3.60989% mono / 33.95060% full FX on an uncaptured CPU model. M3 UI CPU ranges 5.15698–6.77143% with approximately 60 RAF callbacks/s and 20 scope updates/s. No five-percent/M1 or physical-display acceptance is claimed.

All 48 theme/tab/zoom screenshots exist and match the private gallery's packaged bytes. All 228 schema controls remain exposed. Contrast, 24-pixel base hit targets, keyboard tabs, focus trapping, first-run permission behavior, continuous FX thumb drags, fine/right/wheel/type/reset gestures, engine-held chord lighting, panel/physical sustain coexistence and opaque MIDI backups are covered. Background graphics freeze under modals while engine frames advance. See PANEL_ACCESSIBILITY.md for the automated checklist and manual review limits. Owner visual approval, full hosted automation and physical reference checks remain open. Raw reports: measurements/m6-ci-2026-11-09.json, m6-local-2026-11-09.json and m6-ui-profile-2026-11-09.json.

## Milestone 5 validation

UI correction `cd851601076447855be840d1092fa2227f572b22` moves effect drag initiation onto the ↕ handle. The pre-fix Mix-thumb regression fails at 0.525870 instead of exceeding 0.7. All **20 effects checks** pass on macOS across Chromium, Chrome, Edge, Firefox and WebKit, including continuous bidirectional thumb drags for all seven Mix controls, zero card drag starts, unchanged rack order, handle/keyboard reorder and fixed EQ/Comp slots. Build, 25 unit tests, type/generation/licence checks pass. The exact private preview is Ready and loads through normal signed-in Chrome; anonymous access remains a 302 to SSO. The owner resumed interacting before a manual hosted drag check. [Correction CI](https://github.com/standing-order/natura-synth/actions/runs/42699763449) passes all three jobs: 108 native cases / 189,253,682 assertions, 25 unit tests, 99 Linux browser checks, 396 exact stereo pairs and the 600.000000-second / 225,000-quantum clock gate with zero clock/event/control/page errors. The musical snapshots range from 4–8 active voices. Retain the separate failed virtual-output diagnostic: 646 underruns / 6.890235 seconds on AMD EPYC 7763. Full hosted automation remains pending. Raw follow-up results are in measurements/m5-slider-drag-2026-11-09.json and m5-slider-ci-soak-2026-11-09.json. No DSP, binary or WAV change. The results below are the preserved baseline.

Source `b8640d55b146a6aaf406e844bc7ae5ea838d01da` passes 108 native cases / 189,253,682 assertions, 25 Vitest tests, 96 Linux checks, 160 local checks, 396 exact stereo pairs and five exact MIDI byte comparisons. All 276 legacy PCM pairs retain final M4 output. The full-FX sequencer clock gate completes 600.362667 seconds / 225,136 quanta with zero gaps/divergence/event/page errors. Its separate playback result is failed: 244 virtual-output underruns / 2.602505 seconds. [CI](https://github.com/standing-order/natura-synth/actions/runs/42611943047).

FX-specific coverage includes all characters/rates, finite above-unity feedback, real intersample headroom, tail identity including mode selection while bypassed, cold snapshots, six block sizes, macro audibility, static/dynamic response and constant-sine plus original factory-replacement clicks. Device regressions reject stale positive epochs and retain announced MIDI timing; real CoreMIDI loopback and input reselection are measured. Initial failures remain in their own files.

The baseline private preview is READY at its exact source above. Its authenticated verification awaits access approval after automatic review rejected the existing bypass credential and temporary browser state. The prior 150-check hosted proof at source 4a92fcc retains matching binaries/WAVs, required headers and responsive layouts; it is not a final-source hosted pass. The latest short M3 profile reports 6.23890% main-thread CPU at 59.99933 RAF/s; the five-percent budget is open. M1, physical devices, Windows, i5 Eco remain unverified; general positive owner listening feedback and the slider complaint are recorded in SOUND_REVIEW.md, with detailed study/device listening still open. Older Linux/Mac failures are not superseded by these observations. Full details and listening checks are in PROGRESS.md.

## Milestone 4 validation

Current source `c06b3913edd2cf1445f984d87b974b5ab20dc085` passes **87 native cases / 110,867,128 assertions**, **20 Vitest tests**, **75 Linux browser checks**, **125 hosted checks**, all **276 exact native/WASM stereo pairs** and five exact MIDI byte comparisons. Types/generation/licences pass. All 216 legacy pairs retain final M3 PCM. The ten-minute actual-sequencer headless gate completes **600.320000 seconds / 225,120 quanta** with zero missed quanta/divergence/event/page errors. The separate playback diagnostic **failed** under the owner's explicit reporting policy: 201 virtual-output underruns / 2.143865 seconds; available=True. [CI](https://github.com/standing-order/natura-synth/actions/runs/42566156188); full raw results: measurements/m4-ci-2026-11-09.json.

Coverage includes integer timing, swing/micro, tempo ramps/jumps, seeded probability, conditions, all step fields, locks/base ownership/smoothing, 16/15/7 polymeter, queued boundaries, entry/transpose, six arp modes, captured chord memory, sustain, clock transport/SPP and bounded MIDI round trips. A slow module-load regression and POWER-resume probe protect device-clock startup. The delayed-input native case checks actual running clock rate. The earlier displayed-BPM-only measurement was insufficient; the real virtual-port gate now distinguishes reference and actual transport speed, both within 0.5% after two bars. See SEQUENCER.md for file and workflow limits.

The exact private preview passes binary/WAV hashes, authenticated 200/anonymous 302, COOP/COEP/nosniff, no injected feedback script and no horizontal overflow at 390/720/1440 px. Desktop, phone and listening-room images were inspected. These core controls precede the M6 designed panel/visual baselines. Current-source Mac profile failures and all earlier clock/output failures remain in their measurement files; UI budget, M1, Windows, physical MIDI/MPE/clock, interface/Bluetooth, i5 Eco and producer-listening acceptance remain open. A virtual-port result never closes physical wire timing.

## Milestone 3 validation

The final source passes all 85 hosted checks in Chromium, installed Chrome, Edge, Firefox and WebKit. Checks cover source drops and context menus, curve/via settings, four macro ranges and UTF-8 labels, MIDI capture and editable ranges, preference restore, opaque backup import/export, invalid-import preservation, MessagePort fallback and rapid edits before engine acknowledgment. Every mobile matrix selector meets the generated control-width token at 390 pixels; the earlier Via placement failure is covered by that regression. Layouts at 390, 720 and 1440 pixels have no horizontal overflow.

All 216 stereo native/WASM comparisons are bit-identical: eighteen basic patches, four sample rates, three quality modes. The twelve earlier patches retain identical stereo bytes against the saved Milestone 2 native executable at 48 kHz High, seed 123. Six new 48 kHz Ultra stereo WAVs are decoded and hash-checked on the protected preview. The exact engine and all render hashes match local output. Authenticated responses have COOP same-origin, COEP require-corp and nosniff; no preview feedback script is injected.

The native modulation checks cover all shapes and meter-aware divisions, fades/triggers, looping Mod Env, all eligible destinations, signed curves and via, 16 slots, 4×8 macro targets, UTF-8 validation, global/per-preset controller precedence, mapping round trip, packed telemetry equality, live release velocity under sustain, MIDI-channel/MPE-manager wheel routing, LO pitch modulation, free-running modulators with no destinations, moving PWM edge correction, block independence and queued patch edits. Static modulation indicators remain unchanged under steady telemetry; active graphics keep moving after scrolling. Final CI passes 60 native cases/109,954,392 assertions, 16 Vitest tests, 51 browser checks, all 216 exact stereo comparisons and the ten-minute engine-clock gate with zero missed quanta/divergence. Output diagnostics are retained separately under the owner-approved policy; physical/M1 acceptance stays open. Full measurements are in PROGRESS.md. M1, Windows and physical-device gates remain open.

## Milestone 2 validation

The engine passes 39 native cases with 53,912,685 assertions, including sixty seconds of randomized eight-voice feedback/external input at each of four sample rates. Both stereo channels match bit for bit in all 144 native/WASM combinations: 12 basic patches, four sample rates and Eco/High/Ultra. All 50 five-browser built-preview checks pass, including the deterministic early-telemetry startup regression. Checks cover keyboard chords, held-note quality changes, MPE/sustain, explicit device requests, stream cleanup on disconnect and connection failure, and the four new stereo WAVs. Ring tests also prove that a panic request survives a full command queue.

Numerical measurements include a worst transition residual of -64.5448 dBFS, worst maximum-DNA waveform alias spur of -99.7659 dB, and input-resampling passband error below 0.000335 dB at the tested 100 Hz, 1 kHz and 15 kHz points. Extreme feedback/external values remain finite in twelve rate/quality combinations. The final M3 soak covers 600.341333 audio seconds and 225,128 quanta: zero missed quanta, zero host-clock divergence and zero browser playback underruns. The report pins the starting source revision and exact engine hash. All 50 hosted checks also pass against the protected preview. CI run 42506211953 is green: 39 native cases, 5 Vitest tests, 30 browser checks, 144 bit-identical stereo comparisons, and a 600.398367-second 44.1 kHz soak with 206,856 quanta and zero missed quanta or clock divergence. Performance figures are recorded in PROGRESS.md.

See MIDI.md for the implemented CC map, zones, computer keys and input connections. Physical Apple M1, Intel i5, Windows, MIDI/MPE hardware and audio-interface checks remain open. Full effects and the editable sequencer are later milestones, so their combined performance and soak are release gates rather than claims of this milestone.


## Milestone 1 local validation

2026-11-08: 23 native cases pass (2,374,576 assertions); 3 Vitest tests pass; Svelte/TypeScript reports zero errors and warnings. All 64 native/WASM combinations are bit-identical. The full local browser suite passes 25/25 checks in Chromium, installed Google Chrome, extracted Microsoft Edge 157, Playwright Firefox 159 and WebKit.

Browser checks cover POWER, mute, resume, diagnostic controls, SharedArrayBuffer isolation, MessagePort fallback, C++ patch catalog, held notes, demo phrase, panic, and eight decodable six-second WAVs. Desktop and 390 px mobile screens were inspected; the page has no horizontal overflow at 390 px. The audition keyboard scrolls horizontally within its own region.

The exact protected preview in PROGRESS.md passes 25/25 hosted checks with no page errors. All eight WAV hashes and the WASM bytes match local output. Linux CI is green: 23 native cases, 3 Vitest tests, 15 browser checks and 64 bit-identical parity pairs. Automated WebKit does not establish Safari hardware behavior. Apple M1 reference performance and Windows testing remain open; never infer these from this M3 host.

## Manual browser and device matrix

| Surface | Status |
| --- | --- |
| Chrome on macOS | M9 complete local suite passes; M10 refresh and owner Mac round in progress |
| Edge 157.0.4341.42 on macOS | Historical automated checks pass using a signed extracted browser; M10 refresh pending |
| Firefox on macOS | Automated Playwright coverage; M10 refresh pending; usual-output listening remains manual |
| Chrome / Edge / Firefox on Windows | Unverified |
| Safari on macOS | Best effort; WebKit automation passes |
| Apple M1, current Chrome, 48 kHz High | Reference CPU requirement unverified |
| macOS CoreMIDI virtual clock loopback, 48 kHz | Clock-out ≤0.108 ms; actual clock-in running-rate error ≤0.345% after two bars in the final repeat; virtual timestamps only |
| Physical USB MIDI/MPE, drum-machine clock, interfaces and Bluetooth | Unverified; physical-device acceptance remains open |
| Installed PWA offline | M9 disconnected reload/playback/help/files/cache lifecycle passes; actual OS install picker remains manual |

For this milestone, begin at a low interface level. Flip POWER, choose a basic patch and use Play phrase or hold an on-screen note. Check patch changes, glide and note releases for clicks; use All notes off. Check the eight listening-room examples in your everyday browser. Record feedback in SOUND_REVIEW.md.

Milestone 0 had 10/10 hosted and 6/6 Linux CI browser checks. The owner approved its diagnostic sound on 2026-11-08.

## Offline benchmark checks

The follow-up browser test cancels an in-flight worker, starts another run, validates eight non-silent fixed-memory results and checks the downloaded JSON against the displayed report. AudioContext construction is made to throw during this test, proving the offline page does not open an audio device. Performance values from parallel functional tests are not acceptance results. Final hosted counts are recorded in PROGRESS.md.

For final browser verification, run TEST_STATIC=1 npm run test:e2e after npm run build. CI uses the built preview at port 5174; this prevents development reloads from interrupting a long worker measurement. The final local five-browser suite passes 25/25 checks.

Final follow-up preview: https://natura-synth-nhnxv433z-campus-chaos.vercel.app/benchmark.html. GitHub Actions run 42466280150 passes all gates for b83b1d9. All 25 hosted checks pass, including early cancellation/restart in WebKit under COEP and exact downloaded JSON contents. The original engine and eight render hashes match. Reference M1, physical-device and Windows checks stay open.

Earlier Linux output failures and the current-source diagnostic are preserved in PROGRESS.md and the raw measurement reports. The owner explicitly selected the SPEC 11.4 headless engine-clock gate for CI: High quality, eight voices, ten minutes, zero missed quanta/divergence and no event/page errors. Output underrun observations remain in the reports; M1 strict-playback acceptance stays open. A diagnostic workflow conclusion alone never establishes acceptance when its individual fixtures retain errors.

Two default-output UI-fixed Mac diagnostics stopped near 300.4 and 280.34 context seconds with two quantum discontinuities each and zero reported output underruns. Their snapshots/progress remain available; missing timeline data is not reconstructed. These failures are not relabeled as passes by the CI policy decision. The previous successful cache-only engine-build run remains separate.

## M9 documentation, device and offline matrix

Run `npm run docs:check`, type checking, unit tests and the complete existing native/browser/parity/clock gates. The dedicated docs-offline browser suite covers all seven PDFs and generated parameter IDs, Help search/Escape without opening audio, actual context latencies, denied-clipboard selectable system info and privacy, offline reload with COOP/COEP isolation, factory demo load, project round-trip, non-silent PCM24 master capture, offline help/PDF and CPU worker, missing-file detection/repair, explicit input/output capabilities and permissions, IndexedDB preference recovery, an update waiting through playback and a failed hash leaving no partial cache. Lifecycle tests use a local same-origin release server with real service workers, not a mocked navigator.serviceWorker.

Inspect every final PDF via Poppler contact sheets, then dense parameter pages, tables and the small references at readable resolution. Check page counts (Quick Start 2, manual 50–70, sound guide about 15, groove guide about 10, MIDI/tester 1 each), embedded fonts, text geometry, glyphs, source/PDF hashes and link targets. Recipe/native/WASM audio must be byte-identical; measure peaks, RMS, DC and tail length. Save screenshots of normal panel, Help and Settings. Do not reopen experimental oscillator visuals for this milestone.

Manual gates remain: actual Chrome/Edge/Firefox/Safari devices and macOS/Windows/Linux/ChromeOS matrix, installed-app OS integration, permission pickers, screen-reader/frame navigation, acoustic latency, physical MIDI/MPE/clock loopback, reference M1/low-end CPU, final visual approval and each factory preset's listening decision. Automated WebKit is not physical Safari acceptance. Preserve Linux virtual-output failures separately from the owner-selected headless engine-clock gate. M9 does not start Phase 2 or close these inherited gates.

The Help focus regression holds one MIDI and one computer note, clicks into the real iframe search input, checks that both stay active, releases the computer key inside the frame and checks that only the MIDI note remains. Closing Help preserves it; a parent app blur still releases it. Run this with the existing input/blur cases in all browsers. Internal frame navigation must not call global panic.
