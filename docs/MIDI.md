# MIDI and performance inputs

Turn POWER on, then choose Connect MIDI and approve the browser request. No MIDI permission or SysEx access is requested at page load. Choose an input from the list. Disconnect MIDI or All notes off clears held notes. Disconnecting a controller, leaving the page or switching POWER off also releases notes. Chrome, Edge and Firefox are the Web MIDI targets; Safari is best effort.

Choose Poly for chords. Polyphony is 1–16 notes. Poly unison stacks 1–8 voices per note, sharing a 32-voice budget: for example, eight-note polyphony with four unison voices uses all 32. Unison mode by itself follows the mono note priority. A stolen voice fades for 3 ms before its slot starts the new note, so allocation can add up to 3 ms under a full bank.

## MPE

Enable MPE mode, or choose Cross Current. The lower zone defaults to manager channel 1 with members 2–16, and per-note bend defaults to ±48 semitones. Upper MPE members optionally creates a zone below manager channel 16. The most recently edited zone wins any overlap. RPN 6 can configure either or both zones; a zone change safely stops the previous notes and resets its controller state.

RPN 0 overrides the bend sensitivity for a manager or all members of its zone. MIDI channel pitch bend and channel pressure combine with the zone manager. CC74 moves each member's timbre; manager CC74 supplies a global offset. Member pitch, pressure and slide are retained on a released tail when the controller reuses that channel for a new note. Manager expression remains live. Polyphonic key pressure works on conventional channels. MIDI note-on velocity zero is a note-off.

Manager-channel sustain holds its members. Per-note expression is smoothed over 5 ms; expression already present before a new note opens is applied immediately. Soft, Linear, Hard and Fixed velocity curves are available in the MIDI controls.

## Default CC map

| Message | Behavior |
| --- | --- |
| Pitch bend | Separate up/down ranges; MPE members use their per-note range |
| Channel pressure / poly pressure | VCA response, controlled by Pressure response |
| CC5 | Glide time, using the generated parameter taper |
| CC7 / CC11 | Channel volume / expression |
| CC10 | Channel pan |
| CC64 | Sustain; MPE manager applies to its zone |
| CC71 | Ladder emphasis |
| CC72 / CC73 | Loudness release / attack |
| CC74 | Ladder cutoff in conventional MIDI; member/manager slide in MPE |
| CC100 / CC101, CC6 / CC38 | RPN selection and data entry |
| CC120 / CC123 | Channel or zone sound-off / note-off |
| CC121 | Reset controllers and release sustain |
| Program change | Select an implemented basic patch by zero-based index |

MPE member channels accept their expressive controllers and RPN messages; zone-wide controllers belong on the manager. CC1 drives the wheel modulation source. Learned mappings can replace default CC actions; see the learn section below. Clock, Start, Stop, Continue and Song Position Pointer use the portable transport described in SEQUENCER.md.

## Computer keyboard

A W S E D F T G Y H U J K play the chromatic notes C through the next C. Z/X move the octave; C/V lower/raise velocity. A held key releases its original note even if the octave changes. Typing in text fields and selecting menus does not play notes. On-screen keys, the computer keyboard and MIDI have separate note sources. All notes off, window blur and document hiding clear held computer keys.

## Audio input

Connect audio input requests microphone or line input only after a click. Browser echo cancellation, automatic gain and noise suppression are disabled in the request. Choose External as the fifth mixer source, enable Feedback / input on, raise its level and hold a note to open the VCA. Use headphones to avoid acoustic feedback. C++ sums the input to mono and runs it through each active voice. Feedback uses a bounded post-filter signal instead of the external source.

Disconnect audio input and POWER off stop every acquired track. If connection fails, acquired tracks are stopped as well. Physical MIDI/MPE controllers, microphones and interfaces remain on the manual QA list; simulated-device tests establish the browser/engine connection and cleanup behavior.


## Milestone 3 learn and modulation

CC1 now drives the channel wheel; MPE members use their zone manager. The on-screen wheel is an audition fallback until a channel receives CC1. Classic Mod Mix and the matrix share the smoothed wheel. Open any control’s ••• menu to learn a CC and choose scope/channel capture. Edit Low/High percentages in the mapping row and Save range. Export/import `.naturamidi` backups to move mappings between preview origins. Invalid imports preserve current mappings. Per-preset bindings override a global binding for that control; learned CCs replace the default action. Full behavior and modulation rates are in MODULATION.md.

## Milestone 4 clock and arp

Select an explicit MIDI clock output to lead, or choose the MIDI clock source to follow. Internal clock-send transport/tempo controls take effect 120 ms ahead; note input remains immediate. The engine forecasts timestamped 24-PPQ clock, and a portable C++ adapter correlates device timestamps. POWER setup waits for the connected audio graph before calibrating that adapter. Tempo/send are read-only when following. Sustain and captured six-note chord memory work with the arp; sequencer notes feed it when both modules are enabled. See SEQUENCER.md for boundary, latch and file limits.

The corrected Apple M3/Chrome virtual-port measurement at 48 kHz records worst outgoing interval error **0.107184 ms**, incoming reference error **0.305095%** and actual running-tempo error **0.344828%** after two bars at 120/174 BPM. Both pages have zero watchdog gaps. The prior phase detector met the displayed reference-BPM limit but moved the running clock by up to 2.83334%; that failed gate is explicitly retained. Original device timestamps now drive both tempo estimation and phase detection, compensating variable browser delivery. Virtual timestamps do not establish physical wire jitter, physical-controller acceptance or the M1 reference.
