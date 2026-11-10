# Human listening review

## Milestone 6 · Panel review pending

The owner approved the deployed Drive Mix correction and authorized M6 with "ok great. continue to the next step!" on 2026-11-09. The new [panel](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/) and [48-view gallery](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m6/index.html) await visual approval. All 396 native/WASM PCM hashes and five MIDI-file hashes match M5, so its ten WAVs remain the listening reference; no new M6 audio render is substituted.

Review Classic/Night/High Contrast, all tabs and both zoom sizes. Then try knob drag/fine/type/reset, the keyboard/Hold and Drive Mix. Start quietly, load Living Canopy in FX, play, vary Mix and stop to hear tails. Confirm stable stereo and no clicks on the usual output device; record browser, device and exact settings/observation. General prior positive feedback does not close detailed physical listening, clock-loopback or reference acceptance. M3 UI CPU remains above five percent; M1 and device testing stay open as requested. Stop for owner approval/"continue" before M7. No Phase 2 work.

## Milestone 5 · Positive owner feedback; interaction correction

The owner authorized M5 with "ok, continue" on 2026-11-09, then confirmed "the synth is up" after normal Vercel sign-in. After the listening checklist, the owner reported "ok it's good" and a specific interaction defect: dragging Drive Mix picked up the whole Drive card, while clicking its track adjusted the value. The screenshot shows Living Canopy selected and an HTML drag ghost of the Drive card. Browser, audio device and a study-by-study listening assessment were not supplied; the general positive feedback does not close those detailed or hardware checks.

The browser regression reproduces the thumb stopping at 0.525870 instead of following a drag beyond 0.7. The card's draggable ancestor steals the native range gesture. Reordering now begins only on the dedicated ↕ button; a new regression drags all seven effects' Mix thumbs in both directions, checks that no card drag starts and preserves the engine's effect order. Existing tests retain handle dragging, keyboard reordering and fixed EQ/Comp positions.

The M5 room has ten original twelve-second studies; sequencer input stops at eight seconds, then tails release. Start quietly on the usual interface or wired headphones. Detailed listening checks remain:

- Four Embers: compare Tube, Transistor, Tape and Fuzz four-step blocks; does autogain keep their level usable?
- Fern Choir / Turning Fronds: are the chorus and stage changes smooth, with a clear stereo centre?
- Echo Species: can Tape, BBD and Digital repeats be distinguished; do echoes continue after Stop?
- Coiled Rain / Copper Pool / Canopy Hall: do spring drip, Plate density and Hall decay sound natural?
- Carved Bark / Soft Gravity: do tone shaping and linked compression help without harshness or stereo pumping?
- Living Canopy: do eight voices, lanes and the full rack stay clear and steady?
- Live: check reorder, on/off, FX Bypass, tempo changes and POWER for clicks; compare dry/wet levels.

Record browser, device, study/settings and exact observation. M1, physical output/MIDI and UI CPU acceptance stay open.

## Milestone 4 · Awaiting producer listening

- Clockwork Seed: do the sixteenths sit solidly against the metronome, with clear gaps?
- Moss Pocket: does 57% swing at 92 BPM feel right; do accents bite and slides connect naturally?
- Seven Stones: can you count seven eighths and hear the phrase land cleanly on its downbeat?
- River Chords: do the cutoff and stereo lanes evolve naturally around the chords? In live playback, the complete 16/15/7 alignment takes 210 seconds at 120 BPM.
- Prism Ladder: do the sequencer chords feed a clear, steady two-octave arp?
- On the owner's normal interface, check Play/Stop, pattern switches, patch changes and POWER for clicks, then try clock lead/follow with the actual drum machine or DAW.

The five ten-second auditions use seed 123, Ultra quality, no FX/normalization and the engine's 10 ms ending fade. No M4 listening approval has been supplied. M1 and physical-device acceptance remain open.

## Milestone 3 · Awaiting producer listening

- Canopy Motion: does the chord breathe gently while the stereo image remains stable?
- Pollen Pulse: does pulse-width movement stay hollow and smooth, with a regular looping contour?
- Tidal Steps: do dotted filter steps, random pitch drift and wheel depth feel useful together?
- Glass Orbit: is the key restart clear, with a natural fade into the triangle cloud?
- Copper Circuit: does classic wheel vibrato and filter movement preserve the bass centre?
- Wild Current: is the audio-rate edge textured and controlled, with a useful second-filter motion?
- On the playable preview: do source drops, macro ranges and learned controllers feel clear and free of clicks on the owner's normal device?

No Milestone 3 listening approval has been supplied. Record the browser, output device, patch and settings with observations. Apple M1 and physical-device checks remain open at the owner's prior instruction.

## Milestone 2 · Continuation authorized; reference check open

- Forest Choir: can you hear the chord notes clearly, with useful width and a smooth tail?
- Orbit: does the unison feel wide and alive without losing its centre?
- Understory: does feedback add growl while the bass stays solid through legato notes?
- Cross Current: do the separate bends, pressure and timbre movements stay clear through Filter 2?
- On your normal audio device, are stealing, quality changes, patch changes and All notes off free of clicks?
- With your controller, do sustain and MPE release tails behave naturally?

The owner authorized implementation with "ok continue". On 2026-11-08 the owner wrote "sounds good! continue", authorizing Milestone 3. No specific listening observations were supplied. Record each observation with browser, audio device, patch and settings; turn complaints into measurements and fixes.

## Milestone 1 · Continuation authorized; reference check open

2026-11-08: the owner wrote "continue" after the core voice report, then answered "No—keep the M1 check open" when asked about reference hardware. The performance follow-up preserves the engine and all eight listening files byte for byte.

- Deep Current: does the bass stay heavy as Emphasis rises toward 8?
- Copper Pulse: is the hollow pulse tone smooth rather than brittle?
- Hard Sun: do the overlapping notes and glide move through sync harmonics cleanly?
- Zero Crossing: does the FM edge sound useful without fizz or crackles?
- Slow Tide: does the long note bloom and release naturally?
- Do POWER, patch changes and All notes off stay quiet on your normal interface?

Record browser, audio device, sound name and settings with each complaint. Pair it with a measurement or regression test and a fix. No specific listening comments were supplied at this continuation.

## Milestone 0 · Approved by DJ Natural Selection

2026-11-08: "ok sounds good. continue". The protected preview was opened directly in the owner's Chrome session after a reported link-opening issue.
