# MIDI Implementation Chart

Natura Synth · Embryo 0.9 · Phase 1

## Notes and expression

| Message | Behavior |
| --- | --- |
| Note on / off | MIDI 0–127; zero-velocity note-on is note-off |
| Pitch bend | Separate up/down ranges; MPE member bend uses its per-note range |
| Channel / poly pressure | Performance sources; poly pressure addresses its note |
| CC1 | Mod wheel source; learned mappings may replace default actions |
| CC5 | Glide time through the generated taper |
| CC7 / CC11 / CC10 | Channel volume / expression / pan |
| CC64 | Sustain; MPE manager applies to its zone |
| CC71 | Emphasis |
| CC72 / CC73 | Loudness contour Release / Attack |
| CC74 | Cutoff in conventional MIDI; slide in MPE |
| CC100 / 101, CC6 / 38 | RPN select and data entry |
| CC120 / 123 / 121 | Sound off / notes off / reset controllers and sustain |

## MPE and synchronization

MPE lower zone uses manager 1 with members 2–16 by default; an upper zone can use manager 16. RPN 6 configures zones; RPN 0 sets bend sensitivity. Member bend defaults to ±48 semitones. Manager bend/pressure/slide combine with member expression. Released tails retain member expression when a channel is reused. A zone change releases old notes.

Receive/send Clock (24 pulses per quarter), Start, Stop and Continue; receive Song Position Pointer. Select clock source/input/output explicitly. Clock output uses advance timestamps; transport/tempo edits take effect 120 ms ahead. Missing input clock stops after two seconds. Physical loopback timing remains unverified.

## Learn and files

Learn up to 64 bindings. Per-preset mappings override global mappings for the same control. Low/High and channel/scope are saved; learned CCs replace defaults. Export `.naturamidi` to transfer mappings. SMF import accepts formats 0/1, first note track, into up to 64 steps; export writes format 0 before arp processing. Projects retain sound/locks; WAV retains the audible result. Scala/KBM loads in Tuning. MTS-ESP uses the optional local tuning relay, with global and 16 channel tables/filters. Saved snapshots work without the master. MIDI files/output retain raw note numbers and do not encode tuning. SysEx tuning input is unavailable. Web MIDI requires browser support and explicit permission.
