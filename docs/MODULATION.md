# Modulation in Milestone 3

The C++ engine owns all modulation, mapping and timing. EngineBridge transports commands and observations. No new dependency is used.

Two seeded LFOs provide the generated shapes and controls. Free keeps each voice’s oscillator running; Key restarts its phase and fade on a note; Global shares the bank phase across voices while keeping a per-note fade. Dotted and triplet divisions use the C++ tempo and meter reference. Transport and external clock arrive in Milestone 4. The Mod Env loops through attack, decay and release while held, and releases normally on note-off.

Sixteen routes add their signed offsets in musical normalized space: logarithmic controls move in octaves and linear controls move linearly. The generated pitch span gives a useful musical depth. Via None means unity. Exponential and Logarithmic curves preserve sign; Stepped quantizes to eighths. A route may be prepared with its destination unassigned. Clearing it also zeros its amount.

OSC3 and noise routes into pitch, either cutoff or FM update at every internal oversampled sample. OSC3 into its own pitch uses the preceding internal sample to keep feedback causal. Other routes refresh every sixteen base samples and interpolate linearly between values. Envelope and expression snapshots have one base sample of causal latency. Global destinations follow the most recently played voice. Oscillator-three pitch also applies in LO mode.

Drag a source jack onto a continuous control or open its ••• menu. Potential spans use conservative source bounds, including analog waveform variation, and include the base value. Dots show the current effective value of the reference voice. The designed panel is Milestone 6.

Four macros each have eight target slots. Low and High are physical endpoints; logarithmic targets interpolate geometrically. Targets add their displacement from the assignment-time base. Multiple routes and targets sum, then clamp at the generated parameter bounds. Manual base changes offset the assigned range. Labels accept up to the generated Unicode-codepoint and byte limits. The six new C++ basic patches have four useful labeled targets each. They remain audition fixtures; the full factory library and editable preset/project persistence arrive in Milestone 8.

CC1 follows ordinary MIDI channels and the MPE zone manager. The screen wheel provides an audition value until that channel receives CC1. Wheel depth is smoothed over five milliseconds. OSC3/noise Mod Mix feeds classic oscillator and filter modulation through the wheel.

MIDI Learn captures the next CC, with global scope by default and an optional current-preset scope. All channels is optional. Save range edits after capture; reversed ranges are allowed. A learned CC replaces its default action. Per-preset bindings replace global bindings for the same control, including when they use another CC. The bounded C++ registry is exported as opaque versioned preferences; the browser stores those bytes locally. A bad import preserves active mappings. Export a backup to carry mappings between preview origins. Full preset/project state remains Milestone 8.

Sequencer modulation sources and effects destinations appear with their implementations in Milestones 7 and 5 respectively. No silent stand-in controls are exposed.

Release velocity updates at physical key-up even under sustain. Screen/computer releases use the engine’s nominal release velocity. Random per Note belongs to the held note and is shared by its unison members; Voice Index follows the physical voice-card slot, and Unison Spread follows its stack position.
