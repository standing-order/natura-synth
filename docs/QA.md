# Natura Synth QA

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
