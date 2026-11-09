# Transport, patterns and arpeggiator

Milestone 4 implements the Phase 1 core. Use POWER, choose one of five Test projects, Load test project, then Play. Space toggles Play/Stop; Shift-Space restarts when focus is outside an editable control. Stop releases voices and retains position; Continue resumes on the next grid division; Restart returns to the beginning. With Count-in enabled, Play rehearses one bar of clicks before notes begin. Live recording arrives in M7.

## Clock and MIDI

Tempo spans 20–300 BPM in 0.1 BPM steps. Swing spans 50–75%, on sixteenths or eighths. Meter supports 4/4, 3/4, 5/4, 6/8 and 7/8. An unpaired final eighth in 7/8 stays straight so the downbeat remains fixed. Tap Tempo, metronome level and one-bar count-in use the same portable C++ clock.

Connect MIDI explicitly. To lead, choose MIDI clock output, enable Send MIDI clock and Play. A separate C++ clock announces pulses 100 ms ahead. In this mode transport and tempo edits take effect 120 ms ahead; ordinary notes remain immediate. The lead avoids relying on unsupported browser queue cancellation. All notes off/POWER-off stops local voices immediately and stops the receiver both immediately and at any already-submitted future Start/Continue timestamp. Data already submitted to a browser may persist briefly after changing its output port.

To follow, select the MIDI clock source. Tempo and clock-send controls become read-only. Incoming Clock, Start, Stop, Continue and Song Position Pointer pass through EngineBridge to the C++ engine. A 24-pulse tempo window and bounded phase correction acquire the reference without moving musical position backwards. Both use original device timestamps; phase detection compensates variable callback delivery. Missing clock stops playback after two seconds. Device timestamps pass through a separate fixed-memory C++ clock-correlation adapter; JavaScript never computes beats or schedules notes. Browser support and physical output timing still require device QA.

## Pattern core

Each project has sixteen fixed-capacity patterns, each with 1–64 steps in four pages. Select a step; Shift-click selects a contiguous range. Step entry sends computer, on-screen or MIDI notes into the selected step. Pitches snap to the selected root and scale. Mono uses one pitch; Poly permits four. The pattern follows the synth's voice allocation mode.

Every step exposes On, Note/octave, Velocity, Gate, Tie, outgoing Slide, Accent, Ratchet, Probability, Condition and Micro-timing. Slide holds the outgoing note and glides into the next using Sequencer slide time; Tie preserves the envelope without forcing glide. Accent raises velocity and adds up to one filter-contour octave. Ratchets repeat 1–4 times. Micro-timing spans half a division in either direction; a first negative event cannot precede the pattern start. Probability and random traversal are seeded in C++.

Directions are Forward, Reverse, Ping-Pong, Random and Brownian. A Ping-Pong loop includes both directions (2N−2 steps, or one for length one). Queue pattern changes at pattern end, bar, beat or immediately. The engine releases prior notes and removes future events at the boundary. A live division edit starts a fresh cycle at the current musical position. Copy into current and Clear pattern act on complete pattern data. Fill is held while auditioning Fill/Not Fill conditions.

## Locks and modulation lanes

There are eight lock slots per pattern. Each slot names one automatable parameter across the pattern; assigning a different parameter clears that slot's old step locks. Clearing a single step leaves other steps intact. Global transport and MPE zone configuration are not lock destinations; MIDI learn still supports their existing mappings.

Locks set the effective target at the exact step boundary and follow the parameter's generated smoothing. Ordinary knob/MIDI edits and sound-patch loads update a separate C++ base value while a lock remains audible. The next unlocked step or Stop restores the new base with its normal smoothing. Multiple slots can target the same parameter; later slots win for that step.

Two lanes are Seq Lane 1 and Seq Lane 2 mod-matrix sources. Their lengths are independent of the note lane; 16/15/7 realigns after 1,680 steps. The basic editor supplies stepped values. Smoothed lanes and the designed expanded editing workflow remain M7. River Chords routes the lanes to cutoff and pan so both are audible.

## Arp and chord memory

Modes are Up, Down, Up/Down, As Played, Random and Chord, with 1–4 octaves, synced rate, gate, global or personal swing and latch. Capture remembers up to six held notes as intervals from the lowest note. Chord memory plays that shape from one key. When sequencer and arp are enabled, sequencer notes feed the arp. Sustain holds arp keys until pedal release. Sequencer slides, ties and accents survive this routing. Physical MPE controllers and per-finger expression through the arp remain unverified; direct MPE coverage from M3 is retained.

## Portable MIDI-file primitives

The C++ reader accepts Standard MIDI File formats 0/1, the first note track, running status, and tempo/meter metadata. The writer emits format 0 at 24,000 PPQ. File scratch is bounded to 64 KiB and 4,096 notes; malformed or oversized data is rejected. Raw note/velocity/gate round trips are exact, including zero gates.

Pattern import quantizes the first 64 steps, expands long gates into ties and rejects chords whose shared velocity/gate cannot be represented. Notes beyond the pattern's 64-step window are outside this conversion; the raw reader retains its full bounded note list. Pattern export renders one seeded traversal before the arp, including swing, probability, conditions, ratchets and accent velocity. Slide contours, sound and effects belong to audio/project state. Full song arrangements, larger file handling and the browser import/export workflow arrive in M7.

```sh
build/native/natura-render --sequence 1 --seed 123 --quality ultra --out /tmp/moss-pocket.wav
build/native/natura-render --sequence 1 --seed 123 --midi-out /tmp/moss-pocket.mid
build/native/natura-render --midi-in /tmp/moss-pocket.mid --out /tmp/imported-pattern.wav
```

The CLI imports note data into the current clock; it does not automatically apply the file's tempo/meter. Supply the appropriate clock parameters when matching file playback. Browser file workflows will own those choices in M7.

These original named fixtures are engineering projects, not the complete `.naturaproj` format or factory library. Full project persistence remains M8. Record Audio, Export Loop, live recording, song chain, pattern breeding/mutation, advanced selection and shared Undo/Redo remain later milestone work. No Phase 2 implementation is included.
