# Parameter reference

Generated from params/parameters.json. Only implemented controls are exposed. Group order follows the signal flow; shipped IDs remain stable.

| ID | Name | Range | Default | Description and tip |
| --- | --- | --- | --- | --- |
| test.frequency | Test frequency | 20 to 2000 Hz | 220 | Sets the foundation diagnostic sine tone frequency. Use 220 Hz to check the audio path before testing other pitches. |
| master.volume | Master volume | 0 to 1  | 0.2 | Sets the output level from silence to unity gain. Start quietly and raise your interface level gradually. |
| test.enabled | Diagnostic tone | 0 to 1  | 0 | Switches the diagnostic sine into the output through a smoothed crossfade. Turn this off to hear the mono voice. |
| osc1.range | OSC 1 range | 0 to 4  | 2 | Selects oscillator footage; each step changes one octave. 8′ follows the played note without an octave shift. |
| osc1.shape | OSC 1 shape | 0 to 5  | 2 | Morphs between six waveform detents. At pulse-width centre, the last three detents are 50%, 30% and 10% duty. |
| osc1.width | OSC 1 pulse width | 0.05 to 0.95  | 0.5 | Sweeps pulse duty around the shape detent; centre preserves its nominal width. Both ends reach 5% and 95% duty in every pulse shape. |
| osc2.range | OSC 2 range | 0 to 4  | 2 | Selects oscillator footage; each step changes one octave. 8′ follows the played note without an octave shift. |
| osc2.shape | OSC 2 shape | 0 to 5  | 2 | Morphs between six waveform detents. At pulse-width centre, the last three detents are 50%, 30% and 10% duty. |
| osc2.width | OSC 2 pulse width | 0.05 to 0.95  | 0.5 | Sweeps pulse duty around the shape detent; centre preserves its nominal width. Both ends reach 5% and 95% duty in every pulse shape. |
| osc2.tune | OSC 2 frequency | -7 to 7 st | 0 | Offsets this oscillator by up to seven semitones in either direction. Small fractional offsets add beating between oscillators. |
| osc3.range | OSC 3 range | 0 to 5  | 2 | Selects oscillator footage; each step changes one octave. LO uses the separate low-rate control. |
| osc3.shape | OSC 3 shape | 0 to 5  | 0 | Morphs between six waveform detents. At pulse-width centre, the last three detents are 50%, 30% and 10% duty. |
| osc3.width | OSC 3 pulse width | 0.05 to 0.95  | 0.5 | Sweeps pulse duty around the shape detent; centre preserves its nominal width. Both ends reach 5% and 95% duty in every pulse shape. |
| osc3.tune | OSC 3 frequency | -7 to 7 st | 0 | Offsets this oscillator by up to seven semitones in either direction. Small fractional offsets add beating between oscillators. |
| osc2.sync | OSC 2 hard sync | 0 to 1  | 0 | Resets oscillator two at the exact fractional wrap time of oscillator one. Raise OSC 2 frequency while holding a note for sync harmonics. |
| osc1.fm | OSC 1 through-zero FM | 0 to 4 index | 0 | Applies linear frequency modulation from oscillator three, including negative instantaneous frequency. An index above one crosses through zero frequency. |
| osc3.keyboard | OSC 3 keyboard | 0 to 1  | 1 | Lets oscillator three follow played notes; off holds its pitch at the tuning reference. Turn it off for a fixed-pitch modulation source. |
| osc3.lowrate | OSC 3 low rate | 0.1 to 30 Hz | 3 | Sets oscillator three frequency when its range is LO. Choose LO in OSC 3 range before adjusting this rate. |
| osc.reset | Reset oscillator phase | 0 to 1  | 0 | Restarts oscillator phases on non-legato note-on. Leave off for free-running phase relationships. |
| mixer.osc1 | Mixer OSC 1 | 0 to 10  | 4 | Sets this source level from zero to ten before mixer saturation. Levels around four are restrained; higher settings add drive. |
| mixer.osc1.enabled | OSC 1 on | 0 to 1  | 1 | Enables this source in the saturating mixer. Its level is smoothed to keep switching quiet. |
| mixer.osc2 | Mixer OSC 2 | 0 to 10  | 0 | Sets this source level from zero to ten before mixer saturation. Levels around four are restrained; higher settings add drive. |
| mixer.osc2.enabled | OSC 2 on | 0 to 1  | 1 | Enables this source in the saturating mixer. Its level is smoothed to keep switching quiet. |
| mixer.osc3 | Mixer OSC 3 | 0 to 10  | 0 | Sets this source level from zero to ten before mixer saturation. Levels around four are restrained; higher settings add drive. |
| mixer.osc3.enabled | OSC 3 on | 0 to 1  | 1 | Enables this source in the saturating mixer. Its level is smoothed to keep switching quiet. |
| mixer.noise | Mixer Noise | 0 to 10  | 0 | Sets this source level from zero to ten before mixer saturation. Levels around four are restrained; higher settings add drive. |
| mixer.noise.enabled | Noise on | 0 to 1  | 0 | Enables this source in the saturating mixer. Its level is smoothed to keep switching quiet. |
| noise.color | Noise color | 0 to 1  | 0 | Chooses broadband white noise or a darker three-band pink-noise approximation. Enable the Noise mixer channel to hear it. |
| filter.cutoff | Cutoff | 20 to 20000 Hz | 1600 | Sets the four-pole ladder pole frequency on a logarithmic control. Use the contour amount to open it during each note. |
| filter.emphasis | Emphasis | 0 to 10  | 1 | Feeds the ladder output back into its input; self-oscillation begins near 8.5. Bass compensation restores weight as resonance rises. |
| filter.contour | Filter contour amount | -8 to 8 oct | 2 | Sets bipolar depth of the filter contour in octaves. Negative values close the filter during the attack. |
| filter.keytrack | Filter key track | 0 to 1  | 0 | Moves filter pitch with played notes, anchored at A4. Full tracking with Cutoff at the A4 reference follows the keyboard. |
| filter.drive | Filter drive | 0 to 10  | 0 | Raises input level into the nonlinear ladder stages. Higher settings add compression and harmonics. |
| filter.basscomp | Bass compensation | 0 to 1  | 0.5 | Restores the ladder low-end gain lost to resonance; 0.5 is fifty percent compensation. Raise it for a heavier resonant bass. |
| filter.mode | Ladder mode | 0 to 3  | 0 | Selects four-pole lowpass, two-pole lowpass, bandpass or highpass pole mixing. LP24 is the classic core sound. |
| filterenv.attack | Filter contour Attack | 0.0005 to 10 s | 0.01 | Sets the RC-shaped rise to full contour level. Shapes cutoff through Filter contour amount. |
| filterenv.decay | Filter contour Decay | 0.001 to 20 s | 0.25 | Sets the exponential fall from the peak to sustain. Shapes cutoff through Filter contour amount. |
| filterenv.release | Filter contour Release | 0.001 to 20 s | 0.25 | Sets the exponential fall to silence after note-off. Shapes cutoff through Filter contour amount. |
| filterenv.sustain | Filter contour Sustain | 0 to 1  | 0.3 | Sets the held contour level from zero to one. Set zero for a one-shot pluck. |
| filterenv.releasetie | Filter contour R = D | 0 to 1  | 0 | Uses Decay time for Release while enabled. Useful for a simple pluck with matching decay and tail. |
| filterenv.velocity | Filter contour Velocity | 0 to 1  | 0 | Scales contour depth with note velocity from zero to full sensitivity. Shapes cutoff through Filter contour amount. |
| ampenv.attack | Loudness contour Attack | 0.0005 to 10 s | 0.01 | Sets the RC-shaped rise to full contour level. Shapes the note loudness. |
| ampenv.decay | Loudness contour Decay | 0.001 to 20 s | 0.25 | Sets the exponential fall from the peak to sustain. Shapes the note loudness. |
| ampenv.release | Loudness contour Release | 0.001 to 20 s | 0.25 | Sets the exponential fall to silence after note-off. Shapes the note loudness. |
| ampenv.sustain | Loudness contour Sustain | 0 to 1  | 0.8 | Sets the held contour level from zero to one. Set zero for a one-shot pluck. |
| ampenv.releasetie | Loudness contour R = D | 0 to 1  | 0 | Uses Decay time for Release while enabled. Useful for a simple pluck with matching decay and tail. |
| ampenv.velocity | Loudness contour Velocity | 0 to 1  | 0.6 | Scales contour depth with note velocity from zero to full sensitivity. Shapes the note loudness. |
| voice.priority | Note priority | 0 to 2  | 0 | Chooses the most recent, lowest or highest held note in the mono voice. Vintage gives the lowest note priority. |
| voice.glide | Glide | 0 to 10 s | 0 | Sets the duration of the curved pitch transition to a new note. At zero the note changes immediately. |
| voice.glidemode | Glide mode | 0 to 1  | 0 | Chooses fixed glide duration or duration proportional to pitch distance. Constant rate uses the Glide time per octave. |
| voice.glidelegato | Legato-only glide | 0 to 1  | 0 | Applies glide only when another note is already held. Use overlapping notes for connected lines. |
| voice.retrigger | Contour trigger | 0 to 1  | 0 | Chooses retriggering on each selected note or connected legato contours. Legato keeps the envelope open while notes overlap. |
| master.tune | Master tune | -100 to 100 cents | 0 | Offsets all oscillator pitches in cents. One hundred cents is one semitone. |
| master.reference | A4 reference | 415 to 466 Hz | 440 | Sets the reference frequency of note A4. The default reference is 440 Hz. |
| master.drive | Master drive | 0 to 10  | 0 | Drives an oversampled output saturation stage before master volume. Use it to thicken the complete voice. |
| master.limiter | Safety limiter | 0 to 1  | 1 | Enables the oversampled soft safety limiter and final -0.3 dBFS guard. Leave it enabled for normal listening. |
| voice.curve | Contour curve | 0 to 2  | 0 | Chooses the shape of both ADSR contours without changing their displayed duration. Analog is rounded; Linear uses straight ramps; Snappy has a sharper front and faster early decay. |
| voice.mode | Voice mode | 0 to 3  | 0 | Chooses one priority voice, legato contours, polyphonic notes or a mono unison stack. Chooses one priority voice, legato contours, polyphonic notes or a mono unison stack. |
| voice.polyphony | Polyphony | 1 to 16 notes | 8 | Sets the note capacity in Poly; enabled stacks share a maximum of 32 physical voices. Sets the note capacity in Poly; enabled stacks share a maximum of 32 physical voices. |
| unison.enabled | Poly unison | 0 to 1  | 0 | Adds a unison stack to every Poly note. Unison mode always uses the stack. Adds a unison stack to every Poly note. Unison mode always uses the stack. |
| unison.count | Unison voices | 1 to 8 voices | 4 | Chooses the number of oscillating voices per stacked note. Chooses the number of oscillating voices per stacked note. |
| unison.detune | Unison detune | 0 to 50 cents | 12 | Spreads stacked pitches around the played note with a curved distribution. Spreads stacked pitches around the played note with a curved distribution. |
| voice.spread | Stereo spread | 0 to 1  | 0.5 | Spreads poly and unison voices across the stereo field. Spreads poly and unison voices across the stereo field. |
| voice.dna | DNA | 0 to 1  | 0.35 | Scales seeded tuning mismatch, slow drift, filter, contour and amplifier differences. Scales seeded tuning mismatch, slow drift, filter, contour and amplifier differences. |
| dna.tuning | Tuning mismatch | 0 to 1  | 1 | Scales this part of the global DNA amount. Scales this part of the global DNA amount. |
| dna.drift | Slow drift | 0 to 1  | 1 | Scales this part of the global DNA amount. Scales this part of the global DNA amount. |
| dna.filter | Filter mismatch | 0 to 1  | 1 | Scales this part of the global DNA amount. Scales this part of the global DNA amount. |
| dna.envelope | Contour mismatch | 0 to 1  | 1 | Scales this part of the global DNA amount. Scales this part of the global DNA amount. |
| dna.vca | VCA mismatch | 0 to 1  | 1 | Scales this part of the global DNA amount. Scales this part of the global DNA amount. |
| dna.asymmetry | Wave asymmetry | 0 to 1  | 0.5 | Adds a slight waveform asymmetry, scaled by DNA. Adds a slight waveform asymmetry, scaled by DNA. |
| dna.curvature | Saw curvature | 0 to 1  | 0 | Adds capacitor-like saw droop, scaled by DNA. Adds capacitor-like saw droop, scaled by DNA. |
| quality.mode | Quality | 0 to 2  | 1 | Chooses whole-voice oversampling; a 10 ms transition preserves held notes. Chooses whole-voice oversampling; a 10 ms transition preserves held notes. |
| mixer.fifth | Feedback / input level | 0 to 10  | 0 | Sets the fifth mixer channel level before saturation. Sets the fifth mixer channel level before saturation. |
| mixer.fifth.enabled | Feedback / input on | 0 to 1  | 0 | Enables the fifth mixer channel. Enables the fifth mixer channel. |
| input.source | Fifth channel source | 0 to 1  | 0 | Selects a bounded post-filter feedback tap or connected external audio. Selects a bounded post-filter feedback tap or connected external audio. |
| filter2.cutoff | Filter 2 cutoff | 20 to 20000 Hz | 1800 | Sets the secondary filter frequency. Sets the secondary filter frequency. |
| filter2.resonance | Filter 2 resonance | 0 to 10  | 0 | Raises the secondary filter resonance. Raises the secondary filter resonance. |
| filter2.keytrack | Filter 2 key track | 0 to 1  | 0 | Sets secondary filter keyboard tracking, anchored at A4. Sets secondary filter keyboard tracking, anchored at A4. |
| filter2.mode | Filter 2 mode | 0 to 3  | 0 | Chooses the secondary state-variable filter response. Chooses the secondary state-variable filter response. |
| filter2.routing | Filter 2 routing | 0 to 2  | 0 | Places Filter 2 after the ladder or blends its parallel path equally with the ladder. Places Filter 2 after the ladder or blends its parallel path equally with the ladder. |
| midi.mpe | MPE mode | 0 to 1  | 0 | Enables MPE zones. The lower zone defaults to fifteen member channels; the upper zone is optional. Uses channel 1 as the zone master and following channels for independent note expression. |
| midi.members | MPE member channels | 0 to 15  | 15 | Sets the lower-zone member channel count. Sets the lower-zone member channel count. |
| midi.bendup | Pitch bend up | 0 to 24 st | 2 | Sets the global pitch-wheel range. Sets the global pitch-wheel range. |
| midi.benddown | Pitch bend down | 0 to 24 st | 2 | Sets the global pitch-wheel range. Sets the global pitch-wheel range. |
| midi.mpebend | MPE note bend | 0 to 96 st | 48 | Sets the default per-member pitch range; MIDI RPN 0 can override it. Sets the default per-member pitch range; MIDI RPN 0 can override it. |
| midi.pressure | Pressure response | 0 to 1  | 0.5 | Scales pressure-driven amplifier expression for each note. Scales pressure-driven amplifier expression for each note. |
| midi.slide | MPE slide depth | 0 to 4 oct | 2 | Sets per-note CC74 cutoff movement around its neutral centre. Sets per-note CC74 cutoff movement around its neutral centre. |
| midi.velocitycurve | Velocity curve | 0 to 3  | 1 | Shapes incoming MIDI velocity in the engine. Shapes incoming MIDI velocity in the engine. |
| midi.fixedvelocity | Fixed velocity | 1 to 127  | 100 | Sets the Fixed velocity curve value. Sets the Fixed velocity curve value. |
| audition.loop | Loop demo phrase | 0 to 1  | 0 | Repeats the fixed C++ audition phrase; All notes off stops it. Repeats the fixed C++ audition phrase; All notes off stops it. |
| midi.uppermembers | Upper MPE members | 0 to 15  | 0 | Number of upper-zone MPE member channels below manager channel 16. Zero disables the upper zone. The lower zone defaults to fifteen members. Zones never overlap. |
| osc1.pitch | Oscillator 1 pitch | -48 to 48 st | 0 | Oscillator 1 pitch. Double-click to restore the default. |
| osc2.pitch | Oscillator 2 pitch | -48 to 48 st | 0 | Oscillator 2 pitch. Double-click to restore the default. |
| osc3.pitch | Oscillator 3 pitch | -48 to 48 st | 0 | Oscillator 3 pitch. Double-click to restore the default. |
| amp.level | Voice amplitude | 0 to 1  | 1 | Voice amplitude. Double-click to restore the default. |
| voice.pan | Voice pan | -1 to 1  | 0 | Voice pan. Double-click to restore the default. |
| lfo1.rate | LFO 1 rate | 0.01 to 50 Hz | 1 | LFO 1 rate. Double-click to restore the default. |
| lfo1.shape | LFO 1 shape | 0 to 6  | 0 | LFO 1 shape. Double-click to restore the default. |
| lfo1.sync | LFO 1 tempo sync | 0 to 1  | 0 | LFO 1 tempo sync. Double-click to restore the default. |
| lfo1.division | LFO 1 division | 0 to 29  | 15 | LFO 1 division. Double-click to restore the default. |
| lfo1.fade | LFO 1 fade-in | 0 to 10 s | 0 | LFO 1 fade-in. Double-click to restore the default. |
| lfo1.phase | LFO 1 phase | 0 to 1  | 0 | LFO 1 phase. Double-click to restore the default. |
| lfo1.bipolar | LFO 1 bipolar | 0 to 1  | 1 | LFO 1 bipolar. Double-click to restore the default. |
| lfo1.trigger | LFO 1 trigger | 0 to 2  | 2 | LFO 1 trigger. Double-click to restore the default. |
| lfo1.depth | LFO 1 depth | 0 to 1  | 1 | LFO 1 depth. Double-click to restore the default. |
| lfo2.rate | LFO 2 rate | 0.01 to 50 Hz | 1 | LFO 2 rate. Double-click to restore the default. |
| lfo2.shape | LFO 2 shape | 0 to 6  | 0 | LFO 2 shape. Double-click to restore the default. |
| lfo2.sync | LFO 2 tempo sync | 0 to 1  | 0 | LFO 2 tempo sync. Double-click to restore the default. |
| lfo2.division | LFO 2 division | 0 to 29  | 15 | LFO 2 division. Double-click to restore the default. |
| lfo2.fade | LFO 2 fade-in | 0 to 10 s | 0 | LFO 2 fade-in. Double-click to restore the default. |
| lfo2.phase | LFO 2 phase | 0 to 1  | 0 | LFO 2 phase. Double-click to restore the default. |
| lfo2.bipolar | LFO 2 bipolar | 0 to 1  | 1 | LFO 2 bipolar. Double-click to restore the default. |
| lfo2.trigger | LFO 2 trigger | 0 to 2  | 2 | LFO 2 trigger. Double-click to restore the default. |
| lfo2.depth | LFO 2 depth | 0 to 1  | 1 | LFO 2 depth. Double-click to restore the default. |
| modenv.attack | Mod envelope attack | 0.001 to 10 s | 0.01 | Mod envelope attack. Double-click to restore the default. |
| modenv.decay | Mod envelope decay | 0.001 to 10 s | 0.2 | Mod envelope decay. Double-click to restore the default. |
| modenv.sustain | Mod envelope sustain | 0 to 1  | 0.5 | Mod envelope sustain. Double-click to restore the default. |
| modenv.release | Mod envelope release | 0.001 to 10 s | 0.2 | Mod envelope release. Double-click to restore the default. |
| modenv.loop | Mod envelope loop | 0 to 1  | 0 | Mod envelope loop. Double-click to restore the default. |
| modenv.curve | Mod envelope curve | 0 to 2  | 0 | Mod envelope curve. Double-click to restore the default. |
| controllers.mix | Mod Mix | 0 to 1  | 0 | Blends oscillator three into noise for classic wheel-controlled modulation. Double-click to restore the default. |
| controllers.osc | Oscillator modulation | 0 to 1  | 0 | Oscillator modulation. Double-click to restore the default. |
| controllers.filter | Filter modulation | 0 to 1  | 0 | Filter modulation. Double-click to restore the default. |
| controllers.pitchdepth | Classic pitch depth | 0 to 12 st | 2 | Classic pitch depth. Double-click to restore the default. |
| controllers.filterdepth | Classic filter depth | 0 to 4 oct | 2 | Classic filter depth. Double-click to restore the default. |
| controllers.wheel | Mod wheel | 0 to 1  | 0 | Mod wheel. Double-click to restore the default. |
| macro1.value | Macro 1 | 0 to 1  | 0 | Macro 1. Double-click to restore the default. |
| macro2.value | Macro 2 | 0 to 1  | 0 | Macro 2. Double-click to restore the default. |
| macro3.value | Macro 3 | 0 to 1  | 0 | Macro 3. Double-click to restore the default. |
| macro4.value | Macro 4 | 0 to 1  | 0 | Macro 4. Double-click to restore the default. |
| matrix1.amount | Slot 1 amount | -1 to 1  | 0 | Slot 1 amount. Double-click to restore the default. |
| matrix2.amount | Slot 2 amount | -1 to 1  | 0 | Slot 2 amount. Double-click to restore the default. |
| matrix3.amount | Slot 3 amount | -1 to 1  | 0 | Slot 3 amount. Double-click to restore the default. |
| matrix4.amount | Slot 4 amount | -1 to 1  | 0 | Slot 4 amount. Double-click to restore the default. |
| matrix5.amount | Slot 5 amount | -1 to 1  | 0 | Slot 5 amount. Double-click to restore the default. |
| matrix6.amount | Slot 6 amount | -1 to 1  | 0 | Slot 6 amount. Double-click to restore the default. |
| matrix7.amount | Slot 7 amount | -1 to 1  | 0 | Slot 7 amount. Double-click to restore the default. |
| matrix8.amount | Slot 8 amount | -1 to 1  | 0 | Slot 8 amount. Double-click to restore the default. |
| matrix9.amount | Slot 9 amount | -1 to 1  | 0 | Slot 9 amount. Double-click to restore the default. |
| matrix10.amount | Slot 10 amount | -1 to 1  | 0 | Slot 10 amount. Double-click to restore the default. |
| matrix11.amount | Slot 11 amount | -1 to 1  | 0 | Slot 11 amount. Double-click to restore the default. |
| matrix12.amount | Slot 12 amount | -1 to 1  | 0 | Slot 12 amount. Double-click to restore the default. |
| matrix13.amount | Slot 13 amount | -1 to 1  | 0 | Slot 13 amount. Double-click to restore the default. |
| matrix14.amount | Slot 14 amount | -1 to 1  | 0 | Slot 14 amount. Double-click to restore the default. |
| matrix15.amount | Slot 15 amount | -1 to 1  | 0 | Slot 15 amount. Double-click to restore the default. |
| matrix16.amount | Slot 16 amount | -1 to 1  | 0 | Slot 16 amount. Double-click to restore the default. |
| clock.tempo | Tempo reference | 20 to 300 BPM | 120 | Tempo reference. Double-click to restore the default. |
| clock.numerator | Meter numerator | 1 to 16  | 4 | Meter numerator. Double-click to restore the default. |
| clock.denominator | Meter denominator | 0 to 3  | 1 | Meter denominator. Double-click to restore the default. |
| clock.swing | Swing | 50 to 75  | 50 | Delays alternate swing subdivisions, preserving each pair. Adjust while the transport plays to hear the result. |
| clock.swingdivision | Swing subdivision | 0 to 1  | 0 | Chooses sixteenth or eighth swing. Adjust while the transport plays to hear the result. |
| clock.metronome | Metronome | 0 to 1  | 0 | Enables the synthesized beat click. Adjust while the transport plays to hear the result. |
| clock.clicklevel | Metronome level | 0 to 1  | 0.2 | Sets the synthesized metronome level. Adjust while the transport plays to hear the result. |
| clock.countin | Count-in | 0 to 1  | 0 | Previews one bar of count-in clicks before the pattern starts. Adjust while the transport plays to hear the result. |
| clock.source | Clock source | 0 to 1  | 0 | Selects the internal clock or incoming MIDI clock. Adjust while the transport plays to hear the result. |
| clock.send | Send MIDI clock | 0 to 1  | 0 | Sends 24 clock pulses per quarter and transport messages. Adjust while the transport plays to hear the result. |
| seq.enabled | Sequencer | 0 to 1  | 0 | Routes the playing pattern to the voices or arpeggiator. Adjust while the transport plays to hear the result. |
| seq.accent | Accent amount | 0 to 1  | 0.3 | Raises accented velocity and filter contour. Adjust while the transport plays to hear the result. |
| seq.transpose | Keyboard transpose | 0 to 1  | 0 | Uses held keys to transpose relative to C3. Adjust while the transport plays to hear the result. |
| seq.latch | Transpose latch | 0 to 1  | 0 | Retains keyboard transposition after release. Adjust while the transport plays to hear the result. |
| arp.enabled | Arpeggiator | 0 to 1  | 0 | Arpeggiates held notes or sequencer chords. Adjust while the transport plays to hear the result. |
| arp.mode | Arpeggiator mode | 0 to 5  | 0 | Selects note traversal. Adjust while the transport plays to hear the result. |
| arp.octaves | Arpeggiator octaves | 1 to 4  | 1 | Repeats the held notes across octaves. Adjust while the transport plays to hear the result. |
| arp.division | Arpeggiator rate | 0 to 8  | 2 | Selects a synchronized note division. Adjust while the transport plays to hear the result. |
| arp.gate | Arpeggiator gate | 0 to 100  | 65 | Sets the note duration as a percentage of the arp step. Adjust while the transport plays to hear the result. |
| arp.latch | Arpeggiator latch | 0 to 1  | 0 | Keeps the last chord after releasing its keys. Adjust while the transport plays to hear the result. |
| arp.swing | Arpeggiator swing | 50 to 75  | 50 | Sets the arp swing when global following is disabled. Adjust while the transport plays to hear the result. |
| arp.globalswing | Follow global swing | 0 to 1  | 1 | Uses the transport swing for the arpeggiator. Adjust while the transport plays to hear the result. |
| arp.chordmemory | Chord memory | 0 to 1  | 0 | Transposes the captured chord from a single key. Adjust while the transport plays to hear the result. |
| seq.slidetime | Sequencer slide time | 5 to 500 ms | 80 | Sets per-step slide duration without changing the voice glide control. Adjust while the transport plays to hear the result. |
| fx.bypass | FX Bypass | 0 to 1  | 0 | FX Bypass. Changes are smoothed in the portable engine. |
| fx.drive.enabled | Drive enabled | 0 to 1  | 0 | Drive enabled. Changes are smoothed in the portable engine. |
| fx.drive.mode | Drive character | 0 to 3  | 0 | Drive character. Changes are smoothed in the portable engine. |
| fx.drive.amount | Drive amount | 0 to 24 dB | 6 | Drive amount. Changes are smoothed in the portable engine. |
| fx.drive.tone | Drive tone | 0 to 100 % | 60 | Drive tone. Changes are smoothed in the portable engine. |
| fx.drive.mix | Drive mix | 0 to 100 % | 100 | Drive mix. Changes are smoothed in the portable engine. |
| fx.drive.output | Drive output | -18 to 12 dB | 0 | Drive output. Changes are smoothed in the portable engine. |
| fx.ensemble.enabled | Ensemble enabled | 0 to 1  | 0 | Ensemble enabled. Changes are smoothed in the portable engine. |
| fx.ensemble.mode | Ensemble character | 0 to 2  | 2 | Ensemble character. Changes are smoothed in the portable engine. |
| fx.ensemble.rate | Ensemble rate | 0.05 to 5 Hz | 0.6 | Ensemble rate. Changes are smoothed in the portable engine. |
| fx.ensemble.depth | Ensemble depth | 0 to 100 % | 50 | Ensemble depth. Changes are smoothed in the portable engine. |
| fx.ensemble.width | Ensemble width | 0 to 100 % | 80 | Ensemble width. Changes are smoothed in the portable engine. |
| fx.ensemble.mix | Ensemble mix | 0 to 100 % | 35 | Ensemble mix. Changes are smoothed in the portable engine. |
| fx.phaser.enabled | Phaser enabled | 0 to 1  | 0 | Phaser enabled. Changes are smoothed in the portable engine. |
| fx.phaser.stages | Phaser stages | 0 to 2  | 1 | Phaser stages. Changes are smoothed in the portable engine. |
| fx.phaser.rate | Phaser rate | 0.03 to 8 Hz | 0.3 | Phaser rate. Changes are smoothed in the portable engine. |
| fx.phaser.sync | Phaser sync | 0 to 1  | 0 | Phaser sync. Changes are smoothed in the portable engine. |
| fx.phaser.division | Phaser division | 0 to 8  | 6 | Phaser division. Changes are smoothed in the portable engine. |
| fx.phaser.depth | Phaser depth | 0 to 100 % | 70 | Phaser depth. Changes are smoothed in the portable engine. |
| fx.phaser.feedback | Phaser feedback | -90 to 90 % | 20 | Phaser feedback. Changes are smoothed in the portable engine. |
| fx.phaser.spread | Phaser spread | 0 to 180 deg | 45 | Phaser spread. Changes are smoothed in the portable engine. |
| fx.phaser.quadrature | Phaser quadrature | 0 to 1  | 1 | Phaser quadrature. Changes are smoothed in the portable engine. |
| fx.phaser.mix | Phaser mix | 0 to 100 % | 35 | Phaser mix. Changes are smoothed in the portable engine. |
| fx.delay.enabled | Delay enabled | 0 to 1  | 0 | Delay enabled. Changes are smoothed in the portable engine. |
| fx.delay.mode | Delay character | 0 to 2  | 0 | Delay character. Changes are smoothed in the portable engine. |
| fx.delay.time | Delay time | 5 to 2000 ms | 375 | Delay time. Changes are smoothed in the portable engine. |
| fx.delay.sync | Delay sync | 0 to 1  | 0 | Delay sync. Changes are smoothed in the portable engine. |
| fx.delay.division | Delay division | 0 to 8  | 6 | Delay division. Changes are smoothed in the portable engine. |
| fx.delay.feedback | Delay feedback | 0 to 115 % | 40 | Delay feedback. Changes are smoothed in the portable engine. |
| fx.delay.pingpong | Delay ping-pong | 0 to 1  | 1 | Delay ping-pong. Changes are smoothed in the portable engine. |
| fx.delay.highpass | Delay loop high-pass | 10 to 2000 Hz | 80 | Delay loop high-pass. Changes are smoothed in the portable engine. |
| fx.delay.lowpass | Delay loop low-pass | 500 to 20000 Hz | 8000 | Delay loop low-pass. Changes are smoothed in the portable engine. |
| fx.delay.duck | Delay ducking | 0 to 100 % | 20 | Delay ducking. Changes are smoothed in the portable engine. |
| fx.delay.mix | Delay mix | 0 to 100 % | 25 | Delay mix. Changes are smoothed in the portable engine. |
| fx.reverb.enabled | Reverb enabled | 0 to 1  | 0 | Reverb enabled. Changes are smoothed in the portable engine. |
| fx.reverb.mode | Reverb character | 0 to 2  | 0 | Reverb character. Changes are smoothed in the portable engine. |
| fx.reverb.springs | Reverb spring count | 2 to 3  | 3 | Reverb spring count. Changes are smoothed in the portable engine. |
| fx.reverb.size | Reverb size / tension | 0 to 100 % | 50 | Reverb size / tension. Changes are smoothed in the portable engine. |
| fx.reverb.decay | Reverb decay | 0.2 to 20 s | 2.5 | Reverb decay. Changes are smoothed in the portable engine. |
| fx.reverb.predelay | Reverb pre-delay | 0 to 250 ms | 20 | Reverb pre-delay. Changes are smoothed in the portable engine. |
| fx.reverb.damping | Reverb damping | 0 to 100 % | 50 | Reverb damping. Changes are smoothed in the portable engine. |
| fx.reverb.width | Reverb width | 0 to 100 % | 80 | Reverb width. Changes are smoothed in the portable engine. |
| fx.reverb.mix | Reverb mix | 0 to 100 % | 20 | Reverb mix. Changes are smoothed in the portable engine. |
| fx.eq.enabled | EQ enabled | 0 to 1  | 0 | EQ enabled. Changes are smoothed in the portable engine. |
| fx.eq.low | EQ low shelf | -12 to 12 dB | 0 | EQ low shelf. Changes are smoothed in the portable engine. |
| fx.eq.midfreq | EQ mid frequency | 150 to 8000 Hz | 1000 | EQ mid frequency. Changes are smoothed in the portable engine. |
| fx.eq.mid | EQ mid gain | -12 to 12 dB | 0 | EQ mid gain. Changes are smoothed in the portable engine. |
| fx.eq.high | EQ high shelf | -12 to 12 dB | 0 | EQ high shelf. Changes are smoothed in the portable engine. |
| fx.eq.highpass | EQ high-pass | 10 to 1000 Hz | 20 | EQ high-pass. Changes are smoothed in the portable engine. |
| fx.eq.lowpass | EQ low-pass | 2000 to 20000 Hz | 20000 | EQ low-pass. Changes are smoothed in the portable engine. |
| fx.eq.mix | EQ mix | 0 to 100 % | 100 | EQ mix. Changes are smoothed in the portable engine. |
| fx.comp.enabled | Comp enabled | 0 to 1  | 0 | Comp enabled. Changes are smoothed in the portable engine. |
| fx.comp.threshold | Comp threshold | -60 to 0 dB | -18 | Comp threshold. Changes are smoothed in the portable engine. |
| fx.comp.ratio | Comp ratio | 1 to 20 :1 | 3 | Comp ratio. Changes are smoothed in the portable engine. |
| fx.comp.attack | Comp attack | 0.1 to 100 ms | 10 | Comp attack. Changes are smoothed in the portable engine. |
| fx.comp.release | Comp release | 10 to 1000 ms | 120 | Comp release. Changes are smoothed in the portable engine. |
| fx.comp.makeup | Comp makeup | -12 to 18 dB | 0 | Comp makeup. Changes are smoothed in the portable engine. |
| fx.comp.mix | Comp mix | 0 to 100 % | 100 | Comp mix. Changes are smoothed in the portable engine. |
| selection.evolve | Evolve | 0 to 100 % | 0 | Morphs from the captured Parent A to Parent B, including continuous values and modulation routes. Capture A and B, enable Evolve, then lock this control per step or assign modulation. |
| selection.gain | Selection level trim | 0.03125 to 8  | 1 | Stores the portable loudness match for a selected sound without changing master volume. Set automatically by the offline sound fitness check. |
