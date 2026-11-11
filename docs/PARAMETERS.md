# Parameter reference

Generated from params/parameters.json. Every implemented parameter has a name, stored range, default, description and tip. Choice labels include their stored values.

### OSC 1 range · osc1.range

Oscillator 1 | Range: 0 to 4 | Default: 2.

Selects oscillator footage; each step changes one octave.

Tip: 8′ follows the played note without an octave shift.

Choices: 0 = 32′; 1 = 16′; 2 = 8′; 3 = 4′; 4 = 2′.

### OSC 1 shape · osc1.shape

Oscillator 1 | Range: 0 to 5 | Default: 2.

Morphs between six waveform detents.

Tip: At pulse-width centre, the last three detents are 50%, 30% and 10% duty.

### OSC 1 pulse width · osc1.width

Oscillator 1 | Range: 0.05 to 0.95 | Default: 0.5.

Sweeps pulse duty around the shape detent; centre preserves its nominal width.

Tip: Both ends reach 5% and 95% duty in every pulse shape.

### OSC 1 through-zero FM · osc1.fm

Oscillator 1 | Range: 0 to 4 index | Default: 0 index.

Applies linear frequency modulation from oscillator three, including negative instantaneous frequency.

Tip: An index above one crosses through zero frequency.

### OSC 2 range · osc2.range

Oscillator 2 | Range: 0 to 4 | Default: 2.

Selects oscillator footage; each step changes one octave.

Tip: 8′ follows the played note without an octave shift.

Choices: 0 = 32′; 1 = 16′; 2 = 8′; 3 = 4′; 4 = 2′.

### OSC 2 shape · osc2.shape

Oscillator 2 | Range: 0 to 5 | Default: 2.

Morphs between six waveform detents.

Tip: At pulse-width centre, the last three detents are 50%, 30% and 10% duty.

### OSC 2 pulse width · osc2.width

Oscillator 2 | Range: 0.05 to 0.95 | Default: 0.5.

Sweeps pulse duty around the shape detent; centre preserves its nominal width.

Tip: Both ends reach 5% and 95% duty in every pulse shape.


<!-- page -->

### OSC 2 frequency · osc2.tune

Oscillator 2 | Range: -7 to 7 st | Default: 0 st.

Offsets this oscillator by up to seven semitones in either direction.

Tip: Small fractional offsets add beating between oscillators.

### OSC 2 hard sync · osc2.sync

Oscillator 2 | Range: 0 to 1 | Default: 0.

Resets oscillator two at the exact fractional wrap time of oscillator one.

Tip: Raise OSC 2 frequency while holding a note for sync harmonics.

### OSC 3 range · osc3.range

Oscillator 3 | Range: 0 to 5 | Default: 2.

Selects oscillator footage; each step changes one octave.

Tip: LO uses the separate low-rate control.

Choices: 0 = 32′; 1 = 16′; 2 = 8′; 3 = 4′; 4 = 2′; 5 = LO.

### OSC 3 shape · osc3.shape

Oscillator 3 | Range: 0 to 5 | Default: 0.

Morphs between six waveform detents.

Tip: At pulse-width centre, the last three detents are 50%, 30% and 10% duty.

### OSC 3 pulse width · osc3.width

Oscillator 3 | Range: 0.05 to 0.95 | Default: 0.5.

Sweeps pulse duty around the shape detent; centre preserves its nominal width.

Tip: Both ends reach 5% and 95% duty in every pulse shape.

### OSC 3 frequency · osc3.tune

Oscillator 3 | Range: -7 to 7 st | Default: 0 st.

Offsets this oscillator by up to seven semitones in either direction.

Tip: Small fractional offsets add beating between oscillators.

### OSC 3 keyboard · osc3.keyboard

Oscillator 3 | Range: 0 to 1 | Default: 1.

Lets oscillator three follow played notes; off holds its pitch at the tuning reference.

Tip: Turn it off for a fixed-pitch modulation source.


<!-- page -->

### OSC 3 low rate · osc3.lowrate

Oscillator 3 | Range: 0.1 to 30 Hz | Default: 3 Hz.

Sets oscillator three frequency when its range is LO.

Tip: Choose LO in OSC 3 range before adjusting this rate.

### Mixer OSC 1 · mixer.osc1

Mixer | Range: 0 to 10 | Default: 4.

Sets this source level from zero to ten before mixer saturation.

Tip: Levels around four are restrained; higher settings add drive.

### OSC 1 on · mixer.osc1.enabled

Mixer | Range: 0 to 1 | Default: 1.

Enables this source in the saturating mixer.

Tip: Its level is smoothed to keep switching quiet.

### Mixer OSC 2 · mixer.osc2

Mixer | Range: 0 to 10 | Default: 0.

Sets this source level from zero to ten before mixer saturation.

Tip: Levels around four are restrained; higher settings add drive.

### OSC 2 on · mixer.osc2.enabled

Mixer | Range: 0 to 1 | Default: 1.

Enables this source in the saturating mixer.

Tip: Its level is smoothed to keep switching quiet.

### Mixer OSC 3 · mixer.osc3

Mixer | Range: 0 to 10 | Default: 0.

Sets this source level from zero to ten before mixer saturation.

Tip: Levels around four are restrained; higher settings add drive.

### OSC 3 on · mixer.osc3.enabled

Mixer | Range: 0 to 1 | Default: 1.

Enables this source in the saturating mixer.

Tip: Its level is smoothed to keep switching quiet.


<!-- page -->

### Mixer Noise · mixer.noise

Mixer | Range: 0 to 10 | Default: 0.

Sets this source level from zero to ten before mixer saturation.

Tip: Levels around four are restrained; higher settings add drive.

### Noise on · mixer.noise.enabled

Mixer | Range: 0 to 1 | Default: 0.

Enables this source in the saturating mixer.

Tip: Its level is smoothed to keep switching quiet.

### Noise color · noise.color

Mixer | Range: 0 to 1 | Default: 0.

Chooses broadband white noise or a darker three-band pink-noise approximation.

Tip: Enable the Noise mixer channel to hear it.

Choices: 0 = White; 1 = Pink.

### Feedback / input level · mixer.fifth

Mixer | Range: 0 to 10 | Default: 0.

Sets the fifth mixer channel level before saturation.

Tip: Use headphones for external audio and increase feedback slowly.

### Feedback / input on · mixer.fifth.enabled

Mixer | Range: 0 to 1 | Default: 0.

Enables the fifth mixer channel.

Tip: Enable the path and raise its level; either control alone can leave it silent.

### Cutoff · filter.cutoff

Ladder filter | Range: 20 to 20000 Hz | Default: 1600 Hz.

Sets the four-pole ladder pole frequency on a logarithmic control.

Tip: Use the contour amount to open it during each note.

### Emphasis · filter.emphasis

Ladder filter | Range: 0 to 10 | Default: 1.

Feeds the ladder output back into its input; self-oscillation begins near 8.5.

Tip: Bass compensation restores weight as resonance rises.


<!-- page -->

### Filter contour amount · filter.contour

Ladder filter | Range: -8 to 8 oct | Default: 2 oct.

Sets bipolar depth of the filter contour in octaves.

Tip: Negative values close the filter during the attack.

### Filter key track · filter.keytrack

Ladder filter | Range: 0 to 1 | Default: 0.

Moves filter pitch with played notes, anchored at A4.

Tip: Full tracking with Cutoff at the A4 reference follows the keyboard.

Choices: 0 = Off; 0.3333333333333333 = 1/3; 0.6666666666666666 = 2/3; 1 = Full.

### Filter drive · filter.drive

Ladder filter | Range: 0 to 10 | Default: 0.

Raises input level into the nonlinear ladder stages.

Tip: Higher settings add compression and harmonics.

### Bass compensation · filter.basscomp

Ladder filter | Range: 0 to 1 | Default: 0.5.

Restores the ladder low-end gain lost to resonance; 0.5 is fifty percent compensation.

Tip: Raise it for a heavier resonant bass.

### Ladder mode · filter.mode

Ladder filter | Range: 0 to 3 | Default: 0.

Selects four-pole lowpass, two-pole lowpass, bandpass or highpass pole mixing.

Tip: LP24 is the classic core sound.

Choices: 0 = LP24; 1 = LP12; 2 = BP; 3 = HP.

### Filter 2 cutoff · filter2.cutoff

Filter 2 | Range: 20 to 20000 Hz | Default: 1800 Hz.

Sets the secondary filter frequency.

Tip: Audition Filter 2 alone where possible before combining it with the ladder.

### Filter 2 resonance · filter2.resonance

Filter 2 | Range: 0 to 10 | Default: 0.

Raises the secondary filter resonance.

Tip: Increase slowly and compare the emphasized band with the unfiltered body.


<!-- page -->

### Filter 2 key track · filter2.keytrack

Filter 2 | Range: 0 to 1 | Default: 0.

Sets secondary filter keyboard tracking, anchored at A4.

Tip: Use octave-spaced notes to judge how much the secondary filter follows pitch.

### Filter 2 mode · filter2.mode

Filter 2 | Range: 0 to 3 | Default: 0.

Chooses the secondary state-variable filter response.

Tip: Choose the response before fine-tuning cutoff and resonance.

Choices: 0 = LP; 1 = BP; 2 = HP; 3 = Notch.

### Filter 2 routing · filter2.routing

Filter 2 | Range: 0 to 2 | Default: 0.

Places Filter 2 after the ladder or blends its parallel path equally with the ladder.

Tip: Series applies Filter 2 after the ladder; Parallel blends their outputs equally.

Choices: 0 = Off; 1 = Series; 2 = Parallel.

### Filter contour Attack · filterenv.attack

Filter contour | Range: 0.0005 to 10 s | Default: 0.01 s.

Sets the RC-shaped rise to full contour level.

Tip: Shapes cutoff through Filter contour amount.

### Filter contour Decay · filterenv.decay

Filter contour | Range: 0.001 to 20 s | Default: 0.25 s.

Sets the exponential fall from the peak to sustain.

Tip: Shapes cutoff through Filter contour amount.

### Filter contour Release · filterenv.release

Filter contour | Range: 0.001 to 20 s | Default: 0.25 s.

Sets the exponential fall to silence after note-off.

Tip: Shapes cutoff through Filter contour amount.

### Filter contour Sustain · filterenv.sustain

Filter contour | Range: 0 to 1 | Default: 0.3.

Sets the held contour level from zero to one.

Tip: Set zero for a one-shot pluck.


<!-- page -->

### Filter contour R = D · filterenv.releasetie

Filter contour | Range: 0 to 1 | Default: 0.

Uses Decay time for Release while enabled.

Tip: Useful for a simple pluck with matching decay and tail.

### Filter contour Velocity · filterenv.velocity

Filter contour | Range: 0 to 1 | Default: 0.

Scales contour depth with note velocity from zero to full sensitivity.

Tip: Shapes cutoff through Filter contour amount.

### Loudness contour Attack · ampenv.attack

Loudness contour | Range: 0.0005 to 10 s | Default: 0.01 s.

Sets the RC-shaped rise to full contour level.

Tip: Shapes the note loudness.

### Loudness contour Decay · ampenv.decay

Loudness contour | Range: 0.001 to 20 s | Default: 0.25 s.

Sets the exponential fall from the peak to sustain.

Tip: Shapes the note loudness.

### Loudness contour Release · ampenv.release

Loudness contour | Range: 0.001 to 20 s | Default: 0.25 s.

Sets the exponential fall to silence after note-off.

Tip: Shapes the note loudness.

### Loudness contour Sustain · ampenv.sustain

Loudness contour | Range: 0 to 1 | Default: 0.8.

Sets the held contour level from zero to one.

Tip: Set zero for a one-shot pluck.

### Loudness contour R = D · ampenv.releasetie

Loudness contour | Range: 0 to 1 | Default: 0.

Uses Decay time for Release while enabled.

Tip: Useful for a simple pluck with matching decay and tail.


<!-- page -->

### Loudness contour Velocity · ampenv.velocity

Loudness contour | Range: 0 to 1 | Default: 0.6.

Scales contour depth with note velocity from zero to full sensitivity.

Tip: Shapes the note loudness.

### Reset oscillator phase · osc.reset

Voice | Range: 0 to 1 | Default: 0.

Restarts oscillator phases on non-legato note-on.

Tip: Leave off for free-running phase relationships.

### Note priority · voice.priority

Voice | Range: 0 to 2 | Default: 0.

Chooses the most recent, lowest or highest held note in the mono voice.

Tip: Vintage gives the lowest note priority.

Choices: 0 = Last; 1 = Vintage (Low); 2 = High.

### Glide mode · voice.glidemode

Voice | Range: 0 to 1 | Default: 0.

Chooses fixed glide duration or duration proportional to pitch distance.

Tip: Constant rate uses the Glide time per octave.

Choices: 0 = Constant time; 1 = Constant rate.

### Legato-only glide · voice.glidelegato

Voice | Range: 0 to 1 | Default: 0.

Applies glide only when another note is already held.

Tip: Use overlapping notes for connected lines.

### Contour trigger · voice.retrigger

Voice | Range: 0 to 1 | Default: 0.

Chooses retriggering on each selected note or connected legato contours.

Tip: Legato keeps the envelope open while notes overlap.

Choices: 0 = Multi; 1 = Legato.

### A4 reference · master.reference

Voice | Range: 415 to 466 Hz | Default: 440 Hz.

Sets the reference frequency of note A4.

Tip: The default reference is 440 Hz.


<!-- page -->

### Contour curve · voice.curve

Voice | Range: 0 to 2 | Default: 0.

Chooses the shape of both ADSR contours without changing their displayed duration.

Tip: Analog is rounded; Linear uses straight ramps; Snappy has a sharper front and faster early decay.

Choices: 0 = Analog; 1 = Linear; 2 = Snappy.

### Voice mode · voice.mode

Voice | Range: 0 to 3 | Default: 0.

Chooses one priority voice, legato contours, polyphonic notes or a mono unison stack.

Tip: Compare Mono and Legato with overlapping notes before trying chords in Poly.

Choices: 0 = Mono; 1 = Legato; 2 = Poly; 3 = Unison.

### Polyphony · voice.polyphony

Voice | Range: 1 to 16 notes | Default: 8 notes.

Sets the note capacity in Poly; enabled stacks share a maximum of 32 physical voices.

Tip: Shorten long releases if new chords steal notes before their tails finish.

Choices: 1 = 1; 2 = 2; 3 = 3; 4 = 4; 5 = 5; 6 = 6; 7 = 7; 8 = 8; 9 = 9; 10 = 10; 11 = 11; 12 = 12; 13 = 13; 14 = 14; 15 = 15; 16 = 16.

### Poly unison · unison.enabled

Voice | Range: 0 to 1 | Default: 0.

Adds a unison stack to every Poly note. Unison mode always uses the stack.

Tip: Use fewer unison voices when you also need dense polyphonic chords.

### Unison voices · unison.count

Voice | Range: 1 to 8 voices | Default: 4 voices.

Chooses the number of oscillating voices per stacked note.

Tip: Add voices one at a time and compare at matched loudness.

Choices: 1 = 1; 2 = 2; 3 = 3; 4 = 4; 5 = 5; 6 = 6; 7 = 7; 8 = 8.

### Unison detune · unison.detune

Voice | Range: 0 to 50 cents | Default: 12 cents.

Spreads stacked pitches around the played note with a curved distribution.

Tip: Begin with a small detune so the musical root stays clear.

### Stereo spread · voice.spread

Voice | Range: 0 to 1 | Default: 0.5.

Spreads poly and unison voices across the stereo field.

Tip: Compare a wide setting in mono to check how the voices combine.


<!-- page -->

### Voice pan · voice.pan

Voice | Range: -1 to 1 | Default: 0.

Places the individual voice between the left and right output channels.

Tip: Try a slow bipolar source for motion around the center position.

### DNA · voice.dna

DNA | Range: 0 to 1 | Default: 0.35.

Scales seeded tuning mismatch, slow drift, filter, contour and amplifier differences.

Tip: Reduce DNA when making exact pitch comparisons, then add variation gradually.

### Tuning mismatch · dna.tuning

DNA | Range: 0 to 1 | Default: 1.

Scales this part of the global DNA amount.

Tip: Use a held chord to hear fixed voice-to-voice tuning differences.

### Slow drift · dna.drift

DNA | Range: 0 to 1 | Default: 1.

Scales this part of the global DNA amount.

Tip: Listen over several seconds; slow drift is not an immediate pitch jump.

### Filter mismatch · dna.filter

DNA | Range: 0 to 1 | Default: 1.

Scales this part of the global DNA amount.

Tip: Hold the same note on different voices to hear cutoff mismatch.

### Contour mismatch · dna.envelope

DNA | Range: 0 to 1 | Default: 1.

Scales this part of the global DNA amount.

Tip: Compare repeated chords to hear the slight differences in contour timing.

### VCA mismatch · dna.vca

DNA | Range: 0 to 1 | Default: 1.

Scales this part of the global DNA amount.

Tip: Use a sustained chord to judge balance between individual voice levels.


<!-- page -->

### Wave asymmetry · dna.asymmetry

DNA | Range: 0 to 1 | Default: 0.5.

Adds a slight waveform asymmetry, scaled by DNA.

Tip: Keep this subtle when you want a clean, balanced waveform.

### Saw curvature · dna.curvature

DNA | Range: 0 to 1 | Default: 0.

Adds capacitor-like saw droop, scaled by DNA.

Tip: Compare a single saw at matched level before adding other sources.

### MPE mode · midi.mpe

MIDI | Range: 0 to 1 | Default: 0.

Enables MPE zones. The lower zone defaults to fifteen member channels; the upper zone is optional.

Tip: Uses channel 1 as the zone master and following channels for independent note expression.

### MPE member channels · midi.members

MIDI | Range: 0 to 15 | Default: 15.

Sets the lower-zone member channel count.

Tip: Match the lower-zone member count to the MPE controller before playing.

Choices: 0 = 0; 1 = 1; 2 = 2; 3 = 3; 4 = 4; 5 = 5; 6 = 6; 7 = 7; 8 = 8; 9 = 9; 10 = 10; 11 = 11; 12 = 12; 13 = 13; 14 = 14; 15 = 15.

### MPE note bend · midi.mpebend

MIDI | Range: 0 to 96 st | Default: 48 st.

Sets the default per-member pitch range; MIDI RPN 0 can override it.

Tip: Match the member bend range to the MPE controller to avoid exaggerated pitch changes.

### Pressure response · midi.pressure

MIDI | Range: 0 to 1 | Default: 0.5.

Scales pressure-driven amplifier expression for each note.

Tip: Begin with a modest response and compare soft and firm held notes.

### MPE slide depth · midi.slide

MIDI | Range: 0 to 4 oct | Default: 2 oct.

Sets per-note CC74 cutoff movement around its neutral centre.

Tip: CC74 rests around its neutral center; test both directions on one held member note.


<!-- page -->

### Velocity curve · midi.velocitycurve

MIDI | Range: 0 to 3 | Default: 1.

Shapes incoming MIDI velocity in the engine.

Tip: Play quiet and loud pairs to choose a curve that suits your keyboard.

Choices: 0 = Soft; 1 = Linear; 2 = Hard; 3 = Fixed.

### Fixed velocity · midi.fixedvelocity

MIDI | Range: 1 to 127 | Default: 100.

Sets the Fixed velocity curve value.

Tip: This setting matters when the velocity curve uses its Fixed choice.

### Upper MPE members · midi.uppermembers

MIDI | Range: 0 to 15 | Default: 0.

Number of upper-zone MPE member channels below manager channel 16. Zero disables the upper zone.

Tip: The lower zone defaults to fifteen members. Zones never overlap.

Choices: 0 = 0; 1 = 1; 2 = 2; 3 = 3; 4 = 4; 5 = 5; 6 = 6; 7 = 7; 8 = 8; 9 = 9; 10 = 10; 11 = 11; 12 = 12; 13 = 13; 14 = 14; 15 = 15.

### Fifth channel source · input.source

Input | Range: 0 to 1 | Default: 0.

Selects a bounded post-filter feedback tap or connected external audio.

Tip: Select External only after explicitly connecting an input in Settings.

Choices: 0 = Feedback; 1 = External audio.

### Master volume · master.volume

Output | Range: 0 to 1 | Default: 0.2.

Sets the output level from silence to unity gain.

Tip: Start quietly and raise your interface level gradually.

### Master drive · master.drive

Output | Range: 0 to 10 | Default: 0.

Drives an oversampled output saturation stage before master volume.

Tip: Use it to thicken the complete voice.

### Safety limiter · master.limiter

Output | Range: 0 to 1 | Default: 1.

Enables the oversampled soft safety limiter and final -0.3 dBFS guard.

Tip: Leave it enabled for normal listening.


<!-- page -->

### Quality · quality.mode

Output | Range: 0 to 2 | Default: 1.

Chooses whole-voice oversampling; a 10 ms transition preserves held notes.

Tip: Use Eco for less CPU, High for normal playing and Ultra for critical offline comparison.

Choices: 0 = Eco · 2x; 1 = High · 4x; 2 = Ultra · 8x.

### Voice amplitude · amp.level

Output | Range: 0 to 1 | Default: 1.

Scales the individual voice amplitude before it joins the shared output.

Tip: Use a modest route depth for tremolo so the note does not vanish unexpectedly.

### Test frequency · test.frequency

Diagnostics | Range: 20 to 2000 Hz | Default: 220 Hz.

Sets the foundation diagnostic sine tone frequency.

Tip: Use 220 Hz to check the audio path before testing other pitches.

### Diagnostic tone · test.enabled

Diagnostics | Range: 0 to 1 | Default: 0.

Switches the diagnostic sine into the output through a smoothed crossfade.

Tip: Turn this off to hear the mono voice.

### Loop demo phrase · audition.loop

Diagnostics | Range: 0 to 1 | Default: 0.

Repeats the fixed C++ audition phrase; All notes off stops it.

Tip: Turn this off when you want the original demo phrase to end after one pass.

### Glide · voice.glide

Controllers | Range: 0 to 10 s | Default: 0 s.

Sets the duration of the curved pitch transition to a new note.

Tip: At zero the note changes immediately.

### Master tune · master.tune

Controllers | Range: -100 to 100 cents | Default: 0 cents.

Offsets all oscillator pitches in cents.

Tip: One hundred cents is one semitone.


<!-- page -->

### Pitch bend up · midi.bendup

Controllers | Range: 0 to 24 st | Default: 2 st.

Sets the global pitch-wheel range.

Tip: Match the upward range to your controller or intended melodic interval.

### Pitch bend down · midi.benddown

Controllers | Range: 0 to 24 st | Default: 2 st.

Sets the global pitch-wheel range.

Tip: Set this independently when downward bends should travel a different interval.

### Mod Mix · controllers.mix

Controllers | Range: 0 to 1 | Default: 0.

Blends oscillator three into noise for classic wheel-controlled modulation.

Tip: Start at the oscillator end for regular motion, then add noise for a less periodic result.

### Oscillator modulation · controllers.osc

Controllers | Range: 0 to 1 | Default: 0.

Enables the wheel-scaled classic oscillator/noise source on oscillator pitch.

Tip: Raise the wheel and Classic pitch depth as well as enabling this destination.

### Filter modulation · controllers.filter

Controllers | Range: 0 to 1 | Default: 0.

Enables the wheel-scaled classic oscillator/noise source on ladder cutoff.

Tip: Raise the wheel and Classic filter depth to hear the traditional filter movement.

### Classic pitch depth · controllers.pitchdepth

Controllers | Range: 0 to 12 st | Default: 2 st.

Sets the pitch excursion of classic wheel-controlled modulation.

Tip: Begin with a small depth; the wheel controls how much of it you hear.

### Classic filter depth · controllers.filterdepth

Controllers | Range: 0 to 4 oct | Default: 2 oct.

Sets the cutoff excursion of classic wheel-controlled modulation.

Tip: Choose a modest depth before trying the oscillator/noise mixture at full wheel.


<!-- page -->

### Mod wheel · controllers.wheel

Controllers | Range: 0 to 1 | Default: 0.

Sets the screen-wheel fallback for the smoothed classic and matrix wheel source.

Tip: A received physical CC1 message takes over from the screen-wheel fallback.

### LFO 1 rate · lfo1.rate

LFO 1 | Range: 0.01 to 50 Hz | Default: 1 Hz.

Sets the free-running LFO cycle rate when tempo sync is off.

Tip: Start slowly so you can follow a complete modulation cycle.

### LFO 1 shape · lfo1.shape

LFO 1 | Range: 0 to 6 | Default: 0.

Chooses the periodic or seeded random shape of the LFO source.

Tip: Compare a smooth wave with a square wave at the same route depth.

Choices: 0 = Sine; 1 = Triangle; 2 = Saw Up; 3 = Saw Down; 4 = Square; 5 = Sample and Hold; 6 = Smooth Random.

### LFO 1 tempo sync · lfo1.sync

LFO 1 | Range: 0 to 1 | Default: 0.

Makes the LFO follow a clock division instead of its free rate.

Tip: Enable sync before choosing the musical division.

### LFO 1 division · lfo1.division

LFO 1 | Range: 0 to 29 | Default: 15.

Chooses the musical duration of a synchronized LFO cycle.

Tip: Listen across several bars when selecting a slow division.

Choices: 0 = 8 bars; 1 = 8 bars dotted; 2 = 8 bars triplet; 3 = 4 bars; 4 = 4 bars dotted; 5 = 4 bars triplet; 6 = 2 bars; 7 = 2 bars dotted; 8 = 2 bars triplet; 9 = 1 bar; 10 = 1 bar dotted; 11 = 1 bar triplet; 12 = 1/2; 13 = 1/2 dotted; 14 = 1/2 triplet; 15 = 1/4; 16 = 1/4 dotted; 17 = 1/4 triplet; 18 = 1/8; 19 = 1/8 dotted; 20 = 1/8 triplet; 21 = 1/16; 22 = 1/16 dotted; 23 = 1/16 triplet; 24 = 1/32; 25 = 1/32 dotted; 26 = 1/32 triplet; 27 = 1/64; 28 = 1/64 dotted; 29 = 1/64 triplet.

### LFO 1 fade-in · lfo1.fade

LFO 1 | Range: 0 to 10 s | Default: 0 s.

Sets how long a retriggered LFO takes to reach its full depth.

Tip: Use a fade to keep the attack steady before vibrato or filter motion develops.

### LFO 1 phase · lfo1.phase

LFO 1 | Range: 0 to 1 | Default: 0.

Offsets the start position of the LFO waveform within its cycle.

Tip: Compare the first movement after a retrigger with a short repeated note.


<!-- page -->

### LFO 1 bipolar · lfo1.bipolar

LFO 1 | Range: 0 to 1 | Default: 1.

Chooses motion around zero instead of a unipolar source above zero.

Tip: Use bipolar motion for movement around a base value; use unipolar for one-sided travel.

### LFO 1 trigger · lfo1.trigger

LFO 1 | Range: 0 to 2 | Default: 2.

Selects free-running, mono-retrigger or poly-retrigger LFO behavior.

Tip: Compare isolated notes and overlapping chords to hear which voices restart the cycle.

Choices: 0 = Free; 1 = Key; 2 = Global.

### LFO 1 depth · lfo1.depth

LFO 1 | Range: 0 to 1 | Default: 1.

Scales the LFO source before it reaches its matrix routes.

Tip: If all routes from this LFO are too strong, reduce source depth before editing each amount.

### LFO 2 rate · lfo2.rate

LFO 2 | Range: 0.01 to 50 Hz | Default: 1 Hz.

Sets the free-running LFO cycle rate when tempo sync is off.

Tip: Start slowly so you can follow a complete modulation cycle.

### LFO 2 shape · lfo2.shape

LFO 2 | Range: 0 to 6 | Default: 0.

Chooses the periodic or seeded random shape of the LFO source.

Tip: Compare a smooth wave with a square wave at the same route depth.

Choices: 0 = Sine; 1 = Triangle; 2 = Saw Up; 3 = Saw Down; 4 = Square; 5 = Sample and Hold; 6 = Smooth Random.

### LFO 2 tempo sync · lfo2.sync

LFO 2 | Range: 0 to 1 | Default: 0.

Makes the LFO follow a clock division instead of its free rate.

Tip: Enable sync before choosing the musical division.

### LFO 2 division · lfo2.division

LFO 2 | Range: 0 to 29 | Default: 15.

Chooses the musical duration of a synchronized LFO cycle.

Tip: Listen across several bars when selecting a slow division.

Choices: 0 = 8 bars; 1 = 8 bars dotted; 2 = 8 bars triplet; 3 = 4 bars; 4 = 4 bars dotted; 5 = 4 bars triplet; 6 = 2 bars; 7 = 2 bars dotted; 8 = 2 bars triplet; 9 = 1 bar; 10 = 1 bar dotted; 11 = 1 bar triplet; 12 = 1/2; 13 = 1/2 dotted; 14 = 1/2 triplet; 15 = 1/4; 16 = 1/4 dotted; 17 = 1/4 triplet; 18 = 1/8; 19 = 1/8 dotted; 20 = 1/8 triplet; 21 = 1/16; 22 = 1/16 dotted; 23 = 1/16 triplet; 24 = 1/32; 25 = 1/32 dotted; 26 = 1/32 triplet; 27 = 1/64; 28 = 1/64 dotted; 29 = 1/64 triplet.


<!-- page -->

### LFO 2 fade-in · lfo2.fade

LFO 2 | Range: 0 to 10 s | Default: 0 s.

Sets how long a retriggered LFO takes to reach its full depth.

Tip: Use a fade to keep the attack steady before vibrato or filter motion develops.

### LFO 2 phase · lfo2.phase

LFO 2 | Range: 0 to 1 | Default: 0.

Offsets the start position of the LFO waveform within its cycle.

Tip: Compare the first movement after a retrigger with a short repeated note.

### LFO 2 bipolar · lfo2.bipolar

LFO 2 | Range: 0 to 1 | Default: 1.

Chooses motion around zero instead of a unipolar source above zero.

Tip: Use bipolar motion for movement around a base value; use unipolar for one-sided travel.

### LFO 2 trigger · lfo2.trigger

LFO 2 | Range: 0 to 2 | Default: 2.

Selects free-running, mono-retrigger or poly-retrigger LFO behavior.

Tip: Compare isolated notes and overlapping chords to hear which voices restart the cycle.

Choices: 0 = Free; 1 = Key; 2 = Global.

### LFO 2 depth · lfo2.depth

LFO 2 | Range: 0 to 1 | Default: 1.

Scales the LFO source before it reaches its matrix routes.

Tip: If all routes from this LFO are too strong, reduce source depth before editing each amount.

### Mod envelope attack · modenv.attack

Mod Envelope | Range: 0.001 to 10 s | Default: 0.01 s.

Sets the Mod Envelope rise time after its trigger.

Tip: Use a slow attack for a movement that develops after the loudness onset.

### Mod envelope decay · modenv.decay

Mod Envelope | Range: 0.001 to 10 s | Default: 0.2 s.

Sets the Mod Envelope travel time from its peak to sustain.

Tip: Shorten decay for an initial filter gesture without shortening the loudness body.


<!-- page -->

### Mod envelope sustain · modenv.sustain

Mod Envelope | Range: 0 to 1 | Default: 0.5.

Sets the held level of the Mod Envelope after decay.

Tip: Compare zero sustain with a held level while a note remains down.

### Mod envelope release · modenv.release

Mod Envelope | Range: 0.001 to 10 s | Default: 0.2 s.

Sets how long the Mod Envelope returns to zero after release.

Tip: Check both the modulation tail and the separate loudness release.

### Mod envelope loop · modenv.loop

Mod Envelope | Range: 0 to 1 | Default: 0.

Repeats the Mod Envelope attack, decay and release while its gate remains held.

Tip: Set a short release for a compact repeating gesture; the loop does not hold sustain.

### Mod envelope curve · modenv.curve

Mod Envelope | Range: 0 to 2 | Default: 0.

Selects the shape of the Mod Envelope time segments.

Tip: Compare curve choices with the same durations before changing timing.

Choices: 0 = Exponential; 1 = Linear; 2 = Snappy.

### Macro 1 · macro1.value

Macros | Range: 0 to 1 | Default: 0.

Sets Macro 1, which moves its assigned destinations between their saved endpoints.

Tip: Name the macro for what it changes and audition every target at both endpoints.

### Macro 2 · macro2.value

Macros | Range: 0 to 1 | Default: 0.

Sets Macro 2, which moves its assigned destinations between their saved endpoints.

Tip: Name the macro for what it changes and audition every target at both endpoints.

### Macro 3 · macro3.value

Macros | Range: 0 to 1 | Default: 0.

Sets Macro 3, which moves its assigned destinations between their saved endpoints.

Tip: Name the macro for what it changes and audition every target at both endpoints.


<!-- page -->

### Macro 4 · macro4.value

Macros | Range: 0 to 1 | Default: 0.

Sets Macro 4, which moves its assigned destinations between their saved endpoints.

Tip: Name the macro for what it changes and audition every target at both endpoints.

### Slot 1 amount · matrix1.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 1 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 2 amount · matrix2.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 2 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 3 amount · matrix3.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 3 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 4 amount · matrix4.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 4 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 5 amount · matrix5.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 5 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 6 amount · matrix6.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 6 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.


<!-- page -->

### Slot 7 amount · matrix7.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 7 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 8 amount · matrix8.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 8 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 9 amount · matrix9.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 9 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 10 amount · matrix10.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 10 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 11 amount · matrix11.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 11 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 12 amount · matrix12.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 12 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 13 amount · matrix13.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 13 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.


<!-- page -->

### Slot 14 amount · matrix14.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 14 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 15 amount · matrix15.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 15 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Slot 16 amount · matrix16.amount

Matrix | Range: -1 to 1 | Default: 0.

Scales the signed modulation depth of matrix slot 16 after its source, Via and curve.

Tip: Negative depth reverses the movement; check the source and Via if the route seems silent.

### Tempo reference · clock.tempo

Clock Reference | Range: 20 to 300 BPM | Default: 120 BPM.

Sets the internal transport tempo in beats per minute.

Tip: Choose Internal clock before editing the tempo; MIDI-follow mode supplies it externally.

### Meter numerator · clock.numerator

Clock Reference | Range: 1 to 16 | Default: 4.

Sets how many denominator beat units form one transport bar.

Tip: Use the count-in and metronome to hear the new bar grouping.

### Meter denominator · clock.denominator

Clock Reference | Range: 0 to 3 | Default: 1.

Selects the note value used as the transport meter beat unit.

Tip: Changing the beat unit changes the bar length; check a complete pattern cycle.

Choices: 0 = 2; 1 = 4; 2 = 8; 3 = 16.

### Oscillator 1 pitch · osc1.pitch

Oscillators | Range: -48 to 48 st | Default: 0 st.

Offsets OSC 1 pitch in semitones as an additional modulation destination.

Tip: Use a small matrix amount for vibrato rather than moving the base register.


<!-- page -->

### Oscillator 2 pitch · osc2.pitch

Oscillators | Range: -48 to 48 st | Default: 0 st.

Offsets OSC 2 pitch in semitones in addition to its range and frequency controls.

Tip: Combine a slow pitch route with a small depth before trying audio-rate movement.

### Oscillator 3 pitch · osc3.pitch

Oscillators | Range: -48 to 48 st | Default: 0 st.

Offsets OSC 3 pitch in semitones as an additional modulation destination.

Tip: Check OSC 3 keyboard tracking when using this destination for pitched movement.

### Swing · clock.swing

Transport | Range: 50 to 75 | Default: 50.

Delays alternate swing subdivisions, preserving each pair.

Tip: Adjust while the transport plays to hear the result.

### Swing subdivision · clock.swingdivision

Transport | Range: 0 to 1 | Default: 0.

Chooses sixteenth or eighth swing.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Sixteenths; 1 = Eighths.

### Metronome · clock.metronome

Transport | Range: 0 to 1 | Default: 0.

Enables the synthesized beat click.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Metronome level · clock.clicklevel

Transport | Range: 0 to 1 | Default: 0.2.

Sets the synthesized metronome level.

Tip: Adjust while the transport plays to hear the result.

### Count-in · clock.countin

Transport | Range: 0 to 1 | Default: 0.

Previews one bar of count-in clicks before the pattern starts.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = One bar.


<!-- page -->

### Clock source · clock.source

Transport | Range: 0 to 1 | Default: 0.

Selects the internal clock or incoming MIDI clock.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Internal; 1 = MIDI.

### Send MIDI clock · clock.send

Transport | Range: 0 to 1 | Default: 0.

Sends 24 clock pulses per quarter and transport messages.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Sequencer · seq.enabled

Transport | Range: 0 to 1 | Default: 0.

Routes the playing pattern to the voices or arpeggiator.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Accent amount · seq.accent

Transport | Range: 0 to 1 | Default: 0.3.

Raises accented velocity and filter contour.

Tip: Adjust while the transport plays to hear the result.

### Keyboard transpose · seq.transpose

Transport | Range: 0 to 1 | Default: 0.

Uses held keys to transpose relative to C3.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Transpose latch · seq.latch

Transport | Range: 0 to 1 | Default: 0.

Retains keyboard transposition after release.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Sequencer slide time · seq.slidetime

Transport | Range: 5 to 500 ms | Default: 80 ms.

Sets per-step slide duration without changing the voice glide control.

Tip: Adjust while the transport plays to hear the result.


<!-- page -->

### Arpeggiator · arp.enabled

Arpeggiator | Range: 0 to 1 | Default: 0.

Arpeggiates held notes or sequencer chords.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Arpeggiator mode · arp.mode

Arpeggiator | Range: 0 to 5 | Default: 0.

Selects note traversal.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Up; 1 = Down; 2 = Up/Down; 3 = As Played; 4 = Random; 5 = Chord.

### Arpeggiator octaves · arp.octaves

Arpeggiator | Range: 1 to 4 | Default: 1.

Repeats the held notes across octaves.

Tip: Adjust while the transport plays to hear the result.

### Arpeggiator rate · arp.division

Arpeggiator | Range: 0 to 8 | Default: 2.

Selects a synchronized note division.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = 1/32; 1 = 1/32 T; 2 = 1/16; 3 = 1/16 T; 4 = 1/8; 5 = 1/8 T; 6 = 1/4; 7 = 1/4 T; 8 = 1/2.

### Arpeggiator gate · arp.gate

Arpeggiator | Range: 0 to 100 | Default: 65.

Sets the note duration as a percentage of the arp step.

Tip: Adjust while the transport plays to hear the result.

### Arpeggiator latch · arp.latch

Arpeggiator | Range: 0 to 1 | Default: 0.

Keeps the last chord after releasing its keys.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Arpeggiator swing · arp.swing

Arpeggiator | Range: 50 to 75 | Default: 50.

Sets the arp swing when global following is disabled.

Tip: Adjust while the transport plays to hear the result.


<!-- page -->

### Follow global swing · arp.globalswing

Arpeggiator | Range: 0 to 1 | Default: 1.

Uses the transport swing for the arpeggiator.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### Chord memory · arp.chordmemory

Arpeggiator | Range: 0 to 1 | Default: 0.

Transposes the captured chord from a single key.

Tip: Adjust while the transport plays to hear the result.

Choices: 0 = Off; 1 = On.

### FX Bypass · fx.bypass

FX Rack | Range: 0 to 1 | Default: 0.

Fades new input around the effects rack while existing delay and reverb tails finish.

Tip: Compare the chain at matched loudness; use POWER or All notes off to end a runaway tail.

### Drive enabled · fx.drive.enabled

FX Drive | Range: 0 to 1 | Default: 0.

Enables Drive through a smoothed transition.

Tip: Compare Drive at matched level; existing stored tails can continue after disabling a time-based effect.

### Drive character · fx.drive.mode

FX Drive | Range: 0 to 3 | Default: 0.

Selects the Tube, Transistor, Tape or Fuzz nonlinear drive character.

Tip: Choose a character first, then set Amount and match the output level.

Choices: 0 = Tube; 1 = Transistor; 2 = Tape; 3 = Fuzz.

### Drive amount · fx.drive.amount

FX Drive | Range: 0 to 24 dB | Default: 6 dB.

Raises the signal driven into the oversampled nonlinear stage.

Tip: Use small amounts for body and larger amounts for pronounced saturation.

### Drive tone · fx.drive.tone

FX Drive | Range: 0 to 100 % | Default: 60 %.

Shapes the brightness of the driven signal.

Tip: Darken the tone if additional harmonics mask the fundamental.


<!-- page -->

### Drive mix · fx.drive.mix

FX Drive | Range: 0 to 100 % | Default: 100 %.

Blends the Drive processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Drive output · fx.drive.output

FX Drive | Range: -18 to 12 dB | Default: 0 dB.

Trims the level leaving Drive after its automatic gain compensation.

Tip: Match bypass loudness before judging the added color.

### Ensemble enabled · fx.ensemble.enabled

FX Ensemble | Range: 0 to 1 | Default: 0.

Enables Ensemble through a smoothed transition.

Tip: Compare Ensemble at matched level; existing stored tails can continue after disabling a time-based effect.

### Ensemble character · fx.ensemble.mode

FX Ensemble | Range: 0 to 2 | Default: 2.

Selects the chorus or three-phase Strings ensemble character.

Tip: Use Strings for a broad sustained texture and compare it on a held chord.

Choices: 0 = Chorus I; 1 = Chorus II; 2 = Strings.

### Ensemble rate · fx.ensemble.rate

FX Ensemble | Range: 0.05 to 5 Hz | Default: 0.6 Hz.

Sets the speed of the ensemble delay modulation.

Tip: Slow rates give a broad drift; fast rates make the movement more obvious.

### Ensemble depth · fx.ensemble.depth

FX Ensemble | Range: 0 to 100 % | Default: 50 %.

Sets the excursion of the ensemble modulated delay lines.

Tip: Reduce depth if the pitch movement obscures the chord.

### Ensemble width · fx.ensemble.width

FX Ensemble | Range: 0 to 100 % | Default: 80 %.

Sets the stereo spread of the ensemble voices.

Tip: Check the sound in mono when using a wide setting.


<!-- page -->

### Ensemble mix · fx.ensemble.mix

FX Ensemble | Range: 0 to 100 % | Default: 35 %.

Blends the Ensemble processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Phaser enabled · fx.phaser.enabled

FX Phaser | Range: 0 to 1 | Default: 0.

Enables Phaser through a smoothed transition.

Tip: Compare Phaser at matched level; existing stored tails can continue after disabling a time-based effect.

### Phaser stages · fx.phaser.stages

FX Phaser | Range: 0 to 2 | Default: 1.

Selects how many all-pass stages produce the phaser notches.

Tip: More stages give a denser set of moving cancellations.

Choices: 0 = 4 stages; 1 = 8 stages; 2 = 12 stages.

### Phaser rate · fx.phaser.rate

FX Phaser | Range: 0.03 to 8 Hz | Default: 0.3 Hz.

Sets the phaser sweep speed when tempo sync is off.

Tip: Use a slow sweep to hear the full motion across a sustained note.

### Phaser sync · fx.phaser.sync

FX Phaser | Range: 0 to 1 | Default: 0.

Locks the phaser sweep to the engine clock instead of its free rate.

Tip: Select a division after enabling sync and compare several complete bars.

### Phaser division · fx.phaser.division

FX Phaser | Range: 0 to 8 | Default: 6.

Chooses the musical duration of the synchronized phaser cycle.

Tip: This setting controls sweep speed only when Phaser sync is enabled.

Choices: 0 = 1/32; 1 = 1/32 triplet; 2 = 1/16; 3 = 1/16 triplet; 4 = 1/8; 5 = 1/8 triplet; 6 = 1/4; 7 = 1/4 triplet; 8 = 1/2.

### Phaser depth · fx.phaser.depth

FX Phaser | Range: 0 to 100 % | Default: 70 %.

Sets how far the phaser sweeps its filter frequencies.

Tip: Begin with moderate depth so the dry note stays recognizable.


<!-- page -->

### Phaser feedback · fx.phaser.feedback

FX Phaser | Range: -90 to 90 % | Default: 20 %.

Feeds part of the phaser output back into its stage network.

Tip: Raise slowly; feedback emphasizes the moving peaks.

### Phaser spread · fx.phaser.spread

FX Phaser | Range: 0 to 180 deg | Default: 45 deg.

Offsets the stereo phaser sweep phases.

Tip: A larger spread widens the motion; compare with a narrow setting.

### Phaser quadrature · fx.phaser.quadrature

FX Phaser | Range: 0 to 1 | Default: 1.

Enables the phaser stereo quadrature phase relationship.

Tip: Compare with the switch off while holding the same chord.

### Phaser mix · fx.phaser.mix

FX Phaser | Range: 0 to 100 % | Default: 35 %.

Blends the Phaser processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Delay enabled · fx.delay.enabled

FX Delay | Range: 0 to 1 | Default: 0.

Enables Delay through a smoothed transition.

Tip: Compare Delay at matched level; existing stored tails can continue after disabling a time-based effect.

### Delay character · fx.delay.mode

FX Delay | Range: 0 to 2 | Default: 0.

Selects Tape, BBD or Digital delay character and retiming behavior.

Tip: Tape retiming bends pitch; BBD and Digital crossfade stationary read heads.

Choices: 0 = Tape; 1 = BBD; 2 = Digital.

### Delay time · fx.delay.time

FX Delay | Range: 5 to 2000 ms | Default: 375 ms.

Sets the free delay time when delay sync is disabled.

Tip: Use tempo sync when repeats must follow the musical grid.


<!-- page -->

### Delay sync · fx.delay.sync

FX Delay | Range: 0 to 1 | Default: 0.

Makes the delay time follow the clock and selected division.

Tip: Turn sync off before editing free milliseconds.

### Delay division · fx.delay.division

FX Delay | Range: 0 to 8 | Default: 6.

Selects the repeat interval as a musical clock division.

Tip: Triplet divisions create a different relationship to a straight sixteenth pattern.

Choices: 0 = 1/32; 1 = 1/32 triplet; 2 = 1/16; 3 = 1/16 triplet; 4 = 1/8; 5 = 1/8 triplet; 6 = 1/4; 7 = 1/4 triplet; 8 = 1/2.

### Delay feedback · fx.delay.feedback

FX Delay | Range: 0 to 115 % | Default: 40 %.

Returns delayed signal to the bounded nonlinear feedback loop.

Tip: Values above unity can sustain oscillation; reduce feedback or use All notes off to stop it.

### Delay ping-pong · fx.delay.pingpong

FX Delay | Range: 0 to 1 | Default: 1.

Alternates delayed repeats between the stereo channels.

Tip: Use a stereo monitoring path to judge the left-right movement.

### Delay loop high-pass · fx.delay.highpass

FX Delay | Range: 10 to 2000 Hz | Default: 80 Hz.

Removes low frequencies from the delay feedback loop.

Tip: Raise it to keep repeating bass energy from accumulating.

### Delay loop low-pass · fx.delay.lowpass

FX Delay | Range: 500 to 20000 Hz | Default: 8000 Hz.

Removes high frequencies from the delay feedback loop.

Tip: Lower it for progressively darker repeats.

### Delay ducking · fx.delay.duck

FX Delay | Range: 0 to 100 % | Default: 20 %.

Reduces the delayed signal while the incoming sound is active.

Tip: Add ducking to keep fresh attacks clear without removing the later repeats.


<!-- page -->

### Delay mix · fx.delay.mix

FX Delay | Range: 0 to 100 % | Default: 25 %.

Blends the Delay processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Reverb enabled · fx.reverb.enabled

FX Reverb | Range: 0 to 1 | Default: 0.

Enables Reverb through a smoothed transition.

Tip: Compare Reverb at matched level; existing stored tails can continue after disabling a time-based effect.

### Reverb character · fx.reverb.mode

FX Reverb | Range: 0 to 2 | Default: 0.

Chooses Spring, Plate or Hall reverb topology.

Tip: Compare each on a short dry note before adjusting its decay.

Choices: 0 = Spring; 1 = Plate; 2 = Hall.

### Reverb spring count · fx.reverb.springs

FX Reverb | Range: 2 to 3 | Default: 3.

Selects the number of dispersive arms in Spring mode.

Tip: This choice affects Spring; choose that character before comparing it.

Choices: 2 = 2 springs; 3 = 3 springs.

### Reverb size / tension · fx.reverb.size

FX Reverb | Range: 0 to 100 % | Default: 50 %.

Changes the reverb geometry or the spring tension character.

Tip: Listen to the density and color as well as the apparent room size.

### Reverb decay · fx.reverb.decay

FX Reverb | Range: 0.2 to 20 s | Default: 2.5 s.

Sets how long the reverb energy takes to decay.

Tip: Check the final tail after Stop before recording the next phrase.

### Reverb pre-delay · fx.reverb.predelay

FX Reverb | Range: 0 to 250 ms | Default: 20 ms.

Delays the reverb onset relative to the dry sound.

Tip: A short gap can separate the original attack from the diffuse tail.


<!-- page -->

### Reverb damping · fx.reverb.damping

FX Reverb | Range: 0 to 100 % | Default: 50 %.

Controls high-frequency loss inside the reverberating network.

Tip: Use more damping for a darker tail that leaves room for bright notes.

### Reverb width · fx.reverb.width

FX Reverb | Range: 0 to 100 % | Default: 80 %.

Sets the stereo width of the reverberated signal.

Tip: Compare a wide tail in mono before saving a performance sound.

### Reverb mix · fx.reverb.mix

FX Reverb | Range: 0 to 100 % | Default: 20 %.

Blends the Reverb processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### EQ enabled · fx.eq.enabled

FX EQ | Range: 0 to 1 | Default: 0.

Enables EQ through a smoothed transition.

Tip: Compare EQ at matched level; existing stored tails can continue after disabling a time-based effect.

### EQ low shelf · fx.eq.low

FX EQ | Range: -12 to 12 dB | Default: 0 dB.

Boosts or cuts the low-frequency shelf.

Tip: Cut overlapping bass energy before compensating with extra treble.

### EQ mid frequency · fx.eq.midfreq

FX EQ | Range: 150 to 8000 Hz | Default: 1000 Hz.

Sets the center frequency of the mid-band EQ.

Tip: Sweep the frequency with a modest cut to locate an unwanted resonance.

### EQ mid gain · fx.eq.mid

FX EQ | Range: -12 to 12 dB | Default: 0 dB.

Boosts or cuts the EQ mid band at its selected frequency.

Tip: Match output loudness when comparing a boost.


<!-- page -->

### EQ high shelf · fx.eq.high

FX EQ | Range: -12 to 12 dB | Default: 0 dB.

Boosts or cuts the high-frequency shelf.

Tip: Use a small lift for air and compare against excessive hiss.

### EQ high-pass · fx.eq.highpass

FX EQ | Range: 10 to 1000 Hz | Default: 20 Hz.

Removes frequencies below the output EQ high-pass cutoff.

Tip: Raise it gently when low-frequency material has no role in the arrangement.

### EQ low-pass · fx.eq.lowpass

FX EQ | Range: 2000 to 20000 Hz | Default: 20000 Hz.

Removes frequencies above the output EQ low-pass cutoff.

Tip: Use it to soften a bright chain after the other effects.

### EQ mix · fx.eq.mix

FX EQ | Range: 0 to 100 % | Default: 100 %.

Blends the EQ processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Comp enabled · fx.comp.enabled

FX Comp | Range: 0 to 1 | Default: 0.

Enables Comp through a smoothed transition.

Tip: Compare Comp at matched level; existing stored tails can continue after disabling a time-based effect.

### Comp threshold · fx.comp.threshold

FX Comp | Range: -60 to 0 dB | Default: -18 dB.

Sets the level above which the stereo-linked compressor reduces gain.

Tip: Lower the threshold until compression becomes audible, then ease it back.

### Comp ratio · fx.comp.ratio

FX Comp | Range: 1 to 20 :1 | Default: 3 :1.

Sets the strength of gain reduction above the compressor threshold.

Tip: Use a gentle ratio for level control before trying a stronger effect.


<!-- page -->

### Comp attack · fx.comp.attack

FX Comp | Range: 0.1 to 100 ms | Default: 10 ms.

Sets how quickly compressor gain reduction responds to rising level.

Tip: A slower attack preserves more of the initial transient.

### Comp release · fx.comp.release

FX Comp | Range: 10 to 1000 ms | Default: 120 ms.

Sets how quickly compressor gain reduction recovers after a peak.

Tip: Listen for unwanted pumping between notes.

### Comp makeup · fx.comp.makeup

FX Comp | Range: -12 to 18 dB | Default: 0 dB.

Adds output gain after compression.

Tip: Match the bypass loudness so extra level does not bias the comparison.

### Comp mix · fx.comp.mix

FX Comp | Range: 0 to 100 % | Default: 100 %.

Blends the Comp processed signal with its input.

Tip: Start with a low wet mix and compare the full phrase before increasing it.

### Evolve · selection.evolve

Natural Selection | Range: 0 to 100 % | Default: 0 %.

Morphs from the captured Parent A to Parent B, including continuous values and modulation routes.

Tip: Capture A and B, enable Evolve, then lock this control per step or assign modulation.

### Selection level trim · selection.gain

Natural Selection | Range: 0.03125 to 8 | Default: 1.

Stores the portable loudness match for a selected sound without changing master volume.

Tip: Set automatically by the offline sound fitness check.
