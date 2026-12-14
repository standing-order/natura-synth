# Sound Design Guide

Natura Synth · eight tonal studies and a breeding exercise

## Listen before you edit

You build a sound by choosing a source, shaping its spectrum and controlling its lifetime. Start quietly. Save a project before a recipe so your existing patterns stay safe. Each downloadable recipe restores its sound, routes and macros. Enable Load with pattern for its demo; your clock, meter and quality remain current. The printed tables highlight the controls that matter; the file is the complete reproducible source.

In **Sounds**, turn on **Load with pattern** if you want the demo. Open **Save & files**, import the recipe and press **Play**. You can also reproduce the table from its named factory parent. Use Cmd/Ctrl-click to type exact values. A stored normalized value can be displayed as a percentage; follow the unit in the parameter reference. Stop between comparisons and use the same listening volume.

A waveform is a repeating shape. Cutoff changes the filter boundary. Emphasis is resonance near cutoff. A contour changes a target over a note. Saturation adds harmonics as the mixer is driven. Detuning creates beating between nearby pitches. These definitions explain most of the recipes without requiring a DSP background.

The native listening room presents eight Ultra-quality stereo renders. They are original project sounds, not third-party samples. They are engineering listening aids, not a claim of final artistic approval.

<!-- page -->

## 1. Fat bass: establish the body

Import Fat bass, derived from Tar Pit. Play low, separated notes. Keep the lower octave from the saved range settings. Begin with OSC 1 alone, then bring in OSC 2 at its saved level. Listen to the beating without raising Master volume.

The mixer level adds saturation before the filter. Turn the level down and back to hear how harmonic weight changes. Open Cutoff a little, then return to the exact setting. The filter contour makes the initial bite brighter than the held body.

<!-- include:recipes/fat-bass.md -->

<!-- page -->

## Fat bass: make it fit a phrase

Play its demo at a quiet level. Compare a short note with an overlapping pair. The loudness release should leave space between attacks. If the low end clouds the next note, shorten Loudness contour Release rather than raising cutoff first.

Turn Timbre from minimum to maximum, then return it to center. Contour changes the opening motion; Motion changes rate; Tail changes release. These labels come from the saved macro targets. A broad macro sweep may be useful live even when the static sound is already right.

Keep the bass stable while you experiment: capture A, make one edit, capture B and compare. For more weight, try less detune before adding another low oscillator. For a sharper line, reduce the sustain and make the filter decay faster. Save the result under a name that describes its role, then export a project with the phrase.

Checkpoint: you hear a solid fundamental, clear attacks and no clipping. The sound should remain useful at a lower output volume. If you hear random pitch motion during comparison, reduce DNA before judging tuning.

<!-- page -->

## 2. Sync lead: color from reset

Import Sync lead, derived from Apex Predator. The recipe enables OSC 2 sync and raises its tuning. Hard sync resets a slave oscillator to the master's cycle, creating additional harmonic edges. Keep the master register stable while you vary the slave.

Type the saved tuning first. Slowly sweep OSC 2 tune and listen for bright moving formants. A formant is a concentration of spectral energy that resembles a vowel. Lower the filter cutoff if the edge overwhelms the root. Avoid changing every oscillator at once.

<!-- include:recipes/sync-lead.md -->

<!-- page -->

## Sync lead: perform the contour

Compare detached notes with a legato phrase. Choose glide deliberately: a sync timbre can feel vocal with a small connected pitch movement, but too much glide can obscure the melody. Listen to both the onset and the held sound.

Capture the current state in A. Reduce OSC 2 level, then capture B. The quieter slave version should retain a clear root while losing some sync edge. Compare at matched loudness. Keep the version that leaves room for the rest of your arrangement.

For wheel-controlled movement, open Modulation and use the wheel as Via for a modest LFO-to-cutoff route. At zero wheel the lead remains stable; raising the wheel introduces motion. Do not confuse this route with learned CC1 actions. Save the route with the sound, then test zero and full wheel after reloading.

Checkpoint: the root is easy to sing, the bright edge changes smoothly and the release does not hang over the next phrase. A correct sync implementation can still make an unsuitable patch; select by musical function.

<!-- page -->

## 3. Brass: coordinate the two contours

Import Brass, derived from Fossil Brass. Play a short chord, then a single held note. The loudness contour gives the note a small swell; the filter contour opens the upper harmonics. Their timing relationship creates the gesture.

Enter the table's settings before changing attack. Listen for a bright opening followed by a less aggressive body. If the onset seems muted, shorten the loudness attack a little. If it clicks, lengthen it. Keep velocity consistent while comparing.

<!-- include:recipes/brass.md -->

<!-- page -->

## Brass: voice it like an instrument

Play three-note chords with gaps between them. Dense low voicings can sound muddy even when each note is healthy. Move an inner note up an octave before adding treble or increasing drive.

Use velocity for emphasis. Check the loudness and filter velocity responses, then play a quiet/loud pair. If fixed velocity is active, turn it off before judging your controller. Pressure can add motion through a matrix route without changing the programmed attack.

Try a small amount of ensemble and compare bypass at matched level. A wide effect can make the patch impressive alone yet less focused in a mix. Keep the unprocessed version in A, the widened version in B and choose by the role of the part.

Checkpoint: you hear a controlled swell, a recognizable harmonic body and an intentional release. Save a project with the chord demo. The patch is a synthetic brass gesture rather than an imitation of a particular recorded instrument.

<!-- page -->

## 4. Warm pad: design the whole tail

Import Warm pad, derived from Primordial Soup. Hold a chord long enough for the attack to develop. The slow contour means a short tap can sound much quieter than a sustained note. Polyphonic releases overlap, so judge a sequence of chords too.

Use small detuning and gentle movement. If the sound wavers too much, reduce DNA and modulation before retuning the oscillators. Keep reverb and ensemble restrained until the dry sustained body is right.

<!-- include:recipes/warm-pad.md -->

<!-- page -->

## Warm pad: make space for changes

Play one chord, release, and count how long it remains audible. Start the next chord while the tail is present. Listen for bass accumulation and voice stealing. Shorten release or use fewer low notes if the transition becomes crowded.

For evolving color, capture this pad as A and another related pad as B. Enable Evolve, visit both endpoints, then hold a chord while moving EVOLVE slowly. Continuous values interpolate, while discrete choices can change around halfway. A smooth numerical move is not automatically a balanced musical transition.

Add a parameter lock to EVOLVE on a sparse pattern only after checking the held chord. The Groove Guide supplies a repeatable exercise. Export the full project to keep both parents and every pattern. If either parent uses external audio, use Record audio instead of an offline job.

Checkpoint: the onset has a purpose, the middle holds interest and the tail leaves room for the next harmony. Do not use more release as a substitute for harmonic movement.

<!-- page -->

## 5. Pluck: separate bite and body

Import Pluck, derived from Galapagos Pluck. The short filter contour creates an initial brightness that decays faster than the note's body. The loudness contour controls how much of that body survives.

Play repeated notes at two velocities. Start from the exact table. Shorten filter decay for a tighter strike; lengthen it for a more open articulation. Keep sustain and release under control before adding delay. A delay repeat is a new audible echo, not a longer envelope.

<!-- include:recipes/pluck.md -->

<!-- page -->

## Pluck: add rhythmic air

Add delay only after the dry articulation fits the phrase. Choose a synchronized division and a small wet mix, then listen through Stop. The last repeat should belong to the phrase rather than accidentally extend it by several beats.

Set a lower cutoff on one step with a parameter lock. On the next unlocked step the current base returns. This is useful for an answering note. Save a project so the lock survives; a sound-only export is not the full phrase.

Compare a long gate and short gate using the same pitch and velocity. If the pluck's decay has already reached silence, the longer gate may barely change it. If the sustain is audible, gate changes matter. This distinction helps you avoid editing the wrong control.

Checkpoint: the strike is clear, the decay speaks and the release does not chatter. Listen quietly as well as at performance level. Save a dry version before expanding the effect chain.

<!-- page -->

## 6. Kick: let the filter oscillate

Import Self-oscillating filter kick. Every mixer source is at zero. High ladder Emphasis generates the pitched body without an oscillator source. Cutoff sets its low destination; the fast filter contour drops toward it.

Begin quietly. Make the attack almost immediate, keep sustain at zero and use a short decay. Lengthen decay for a longer falling pitch, then restore the table. The loudness contour determines how much of that fall you hear. Keep FX bypassed while you compare body and click.

<!-- include:recipes/filter-kick.md -->

<!-- page -->

## 7. Wind and surf: sculpt noise

Import Wind first. Oscillators are silent; white noise feeds a moderately resonant low-pass shape. Hold a note so the slow loudness contour can rise. Lower cutoff to remove hiss, then return to the recipe. Noise does not require a stable musical root.

Import Surf for the darker comparison. Pink noise and a slower rise create a broader wash. The filter contour adds a swell without turning it into a melody. Compare one held note at a time. For a performance, record the master while shaping cutoff and level slowly.

<!-- include:recipes/wind.md -->

<!-- page -->

## Surf: control the swell

Use the supplied Surf file for its complete sound state. Hold through the attack, release, then wait for the tail. If the texture sounds pitched, inspect matrix routes and emphasis before adding more noise. A resonant filter can imprint pitch even when every oscillator is off.

<!-- include:recipes/surf.md -->

<!-- page -->

## 8. Breed a new bass from two parents

Save your current project. Load Tar Pit, choose **A/B > Capture A**, then load Survival Bass and capture B. Choose **Breed** above the panel. Set **Second parent** to **A/B compare slots**. Begin with a low mutation amount and protect pitch/register genes if your line must stay in place.

Choose **Breed sounds**. Audition the two parents first, then each child with the same phrase and playback level. Fitness rejects technical failures and matches audition level; you decide whether a sound is useful. Listen for low-end weight, contour, articulation and how the tail meets the next note.

Keep two promising children and try **Next sound generation**. Compare the kept result against the original A before committing. Save As with a useful name, description and tags, then export the sound and a project containing its phrase. Saved lineage records its parents.

For an exact listening comparison, open the M8 Natural Selection room's two sound parents and eight children. That native seeded crossover is preserved with its source files and measurements. A new interactive generation is a new creative result, not a promise to reproduce those exact children without their saved seed/state.

Final checklist: no silence or clipping; a useful root; controlled attack and tail; expressive macro endpoints; saved/reopened project; a downloaded backup. Individual artistic approval stays with you.
