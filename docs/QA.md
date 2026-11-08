# Natura Synth QA

## Milestone 2 validation

The engine passes 39 native cases with 53,912,685 assertions, including sixty seconds of randomized eight-voice feedback/external input at each of four sample rates. Both stereo channels match bit for bit in all 144 native/WASM combinations: 12 basic patches, four sample rates and Eco/High/Ultra. The five-browser built-preview suite passed 45 checks before adding the deterministic startup-race regression; the expanded final counts are recorded in PROGRESS.md. These checks include keyboard chords, held-note quality changes, MPE/sustain, explicit device requests, stream cleanup on disconnect and connection failure, and the four new stereo WAVs. Ring tests also prove that a panic request survives a full command queue.

Numerical measurements include a worst transition residual of -64.5448 dBFS, worst maximum-DNA waveform alias spur of -99.7659 dB, and input-resampling passband error below 0.000335 dB at the tested 100 Hz, 1 kHz and 15 kHz points. Extreme feedback/external values remain finite in twelve rate/quality combinations. The five-second watchdog smoke test records zero missed quanta, zero host-clock divergence and zero browser playback underruns. The final ten-minute report and performance figures are recorded in PROGRESS.md after the gates complete.

See MIDI.md for the implemented CC map, zones, computer keys and input connections. Physical Apple M1, Intel i5, Windows, MIDI/MPE hardware and audio-interface checks remain open. Full effects and the editable sequencer are later milestones, so their combined performance and soak are release gates rather than claims of this milestone.


## Milestone 1 local validation

2026-11-08: 23 native cases pass (2,374,576 assertions); 3 Vitest tests pass; Svelte/TypeScript reports zero errors and warnings. All 64 native/WASM combinations are bit-identical. The full local browser suite passes 25/25 checks in Chromium, installed Google Chrome, extracted Microsoft Edge 157, Playwright Firefox 159 and WebKit.

Browser checks cover POWER, mute, resume, diagnostic controls, SharedArrayBuffer isolation, MessagePort fallback, C++ patch catalog, held notes, demo phrase, panic, and eight decodable six-second WAVs. Desktop and 390 px mobile screens were inspected; the page has no horizontal overflow at 390 px. The audition keyboard scrolls horizontally within its own region.

The exact protected preview in PROGRESS.md passes 25/25 hosted checks with no page errors. All eight WAV hashes and the WASM bytes match local output. Linux CI is green: 23 native cases, 3 Vitest tests, 15 browser checks and 64 bit-identical parity pairs. Automated WebKit does not establish Safari hardware behavior. Apple M1 reference performance and Windows testing remain open; never infer these from this M3 host.

## Manual browser and device matrix

| Surface | Status |
| --- | --- |
| Chrome on macOS | Automated core voice tests pass; owner listening pending |
| Edge 157.0.4341.42 on macOS | Automated tests pass using an officially signed browser extracted inside .tools/ |
| Firefox on macOS | Automated tests pass in Playwright Firefox 159; physical-device listening pending |
| Chrome / Edge / Firefox on Windows | Unverified |
| Safari on macOS | Best effort; WebKit automation passes |
| Apple M1, current Chrome, 48 kHz High | Reference CPU requirement unverified |
| USB MIDI, MPE, clock loopback, Bluetooth, offline PWA | Later milestones |

For this milestone, begin at a low interface level. Flip POWER, choose a basic patch and use Play phrase or hold an on-screen note. Check patch changes, glide and note releases for clicks; use All notes off. Check the eight listening-room examples in your everyday browser. Record feedback in SOUND_REVIEW.md.

Milestone 0 had 10/10 hosted and 6/6 Linux CI browser checks. The owner approved its diagnostic sound on 2026-11-08.

## Offline benchmark checks

The follow-up browser test cancels an in-flight worker, starts another run, validates eight non-silent fixed-memory results and checks the downloaded JSON against the displayed report. AudioContext construction is made to throw during this test, proving the offline page does not open an audio device. Performance values from parallel functional tests are not acceptance results. Final hosted counts are recorded in PROGRESS.md.

For final browser verification, run TEST_STATIC=1 npm run test:e2e after npm run build. CI uses the built preview at port 5174; this prevents development reloads from interrupting a long worker measurement. The final local five-browser suite passes 25/25 checks.

Final follow-up preview: https://natura-synth-nhnxv433z-campus-chaos.vercel.app/benchmark.html. GitHub Actions run 42466280150 passes all gates for b83b1d9. All 25 hosted checks pass, including early cancellation/restart in WebKit under COEP and exact downloaded JSON contents. The original engine and eight render hashes match. Reference M1, physical-device and Windows checks stay open.
