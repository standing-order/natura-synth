# Groove Guide

Natura Synth · five complete rhythm exercises

## Set up a safe workspace

Save and export your current project. These exercises replace pattern data. Turn POWER on, load Tar Pit or another bass with a short release, and open **Sequencer**. Turn **SEQ** on. Click a step number to toggle it. Choose a lane and drag a step value up or down. Open **Step editor** for detailed edits. Start at 120 BPM, internal clock, 4/4, straight swing and no arp. Stop between edits until you can hear one change clearly.

A division is the distance between sequencer steps. A gate is a note's held portion of that distance. A tie connects articulation; an outgoing slide connects pitch into the next note. An accent increases the force of an event. A ratchet repeats it within the step. A condition decides on which cycle it plays.

Use the numerical controls when you want exact settings. The piano roll helps you see pitch and duration. Notes here use MIDI numbers so octave-label conventions cannot move the recipe by twelve semitones. MIDI 36 is the low C used for the bass line.

After each exercise, export a `.naturaproj` and a WAV. The project keeps editable sound, notes, locks, lanes and song. A MIDI file keeps supported sequence notes before the arp; it cannot preserve the whole instrument.

<!-- page -->

## 1. Acid line: notes and articulation

Choose an empty pattern. Set Length to 16, Division to 1/16, Direction to Forward, Scale to Chromatic and root C. Enable steps 1, 3, 4, 5, 7, 9, 10, 11, 13, 15 and 16. Leave the other steps off. Set velocity 100 and gate 60 on enabled steps.

| Step | MIDI note | Outgoing Slide | Accent |
| --- | --- | --- | --- |
| 1 | 36 | Off | On |
| 3 | 36 | On | Off |
| 4 | 43 | Off | Off |
| 5 | 43 | Off | Off |
| 7 | 39 | Off | On |
| 9 | 36 | On | Off |
| 10 | 48 | Off | Off |
| 11 | 48 | Off | On |
| 13 | 43 | Off | Off |
| 15 | 39 | On | Off |
| 16 | 36 | Off | Off |

Press Play. Listen to the unmodified line first. Increase Sequencer slide time until the connected movement is clear, then reduce it until the destination arrives with purpose. A slide belongs to the outgoing step. Its next step must play: an empty step releases the connection. A tie alone keeps articulation connected without forcing the same pitch glide.

<!-- page -->

## Acid line: make the filter answer

Stop. Set Cutoff to a dark starting position, Emphasis to a moderate value and Filter contour amount high enough to hear each attack. Use the generated reference if you need exact ranges. Keep the mixer and Master volume low while increasing resonance.

Under **Steps > Step parameter locks**, choose step 7, a free Lock slot and Cutoff as its destination. Enter 900 Hz and Set step lock. Choose step 11 in the same slot, enter 1800 Hz and set it. Leave step 13 unlocked. Play and hear the two bright accents return to the base cutoff on the next unlocked step.

Now change the base cutoff while step 7 is locked. Its audible target stays locked. Step 13 uses the newly edited base. This is intentional: locks are temporary targets, not destructive replacements for the underlying sound.

Try swing above its straight value in small steps. Listen to the space around slides before increasing it further. Stop restores base targets with their normal smoothing. Save as Acid study 01, export the project and render two bars. Check that the last slide and tail do not hide the first attack when you play the file again.

<!-- page -->

## 2. Ratcheted techno bass

Copy the acid pattern into a spare slot. Keep the same pitch map, turn every Slide off, set gate 35 and velocity 96. Set Ratchet 2 on step 7 and Ratchet 3 on step 15. Use Always condition and Probability 100 while checking the rhythm.

Press Play. Each ratchet divides its step into repeated attacks. The sound needs a short enough contour to separate them. If the repeats blur, shorten loudness release and decay before raising tempo. A long reverb can also mask articulation.

Add Accent to the first hit of the phrase and a darker Cutoff lock on step 15. Then set step 15's condition to 2 of 2. Listen for two complete cycles: the busier ending should answer the plain ending. A condition can intentionally make a visible step silent on one cycle.

For a smaller variation, keep condition Always and lower only step 15 probability to 75. The engine uses seeded decisions. Save the project when you find a sequence you want to preserve, and export enough bars to capture the intended cycle. A single-bar file cannot demonstrate a two-cycle condition.

<!-- page -->

## 3. Polymeter: hear unequal lengths

Polymeter means layers repeat with different lengths. It differs from an irregular time signature: this exercise keeps the transport in 4/4. Start a new 16-step pattern at 1/16. Enable steps 1, 5, 9 and 13 with MIDI 48, velocity 96 and gate 80.

Set Lane 1 length to 5 and enter values 0.15, 0.8, 0.3, 0.65 and 0.4. Set Lane 2 length to 7 and enter 0.2, 0.35, 0.5, 0.65, 0.8, 0.6 and 0.4. Leave the note lane at 16.

In Modulation, route Seq Lane 1 to Cutoff at a modest depth. Route Seq Lane 2 to pan or another global destination at a gentle depth. Begin with stepped lanes so each boundary is obvious. Press Play and follow the four bass attacks while the filter and pan patterns move underneath.

The lengths 16, 5 and 7 realign after 560 sixteenth steps. You do not need to wait for that endpoint to hear the changing relationship. Export several bars and compare the beginning and end. Keep lane amounts small enough that the basic line remains recognizable.

<!-- page -->

## Polymeter arp: add a second grid

Keep the unequal modulation lanes. Enable pattern Poly. Enter MIDI 48, 52 and 55 on all sixteen steps, with gate 100. Turn Tie on for steps 1–15 and leave step 16 untied. This sustains the chord long enough for the slower arp to develop. Enable the arp, choose Up, an eighth-note division, gate 55 and two octaves. Keep latch off for the first comparison.

The sequencer's held notes feed the arp. The arp does not rewrite the stored note lane. Listen to how its slower attacks cross the five- and seven-step movements. Try As Played or Down while keeping the same notes. Change one ordering rule at a time.

Now make Lane 1 smoothed. A smoothed lane moves between values; a stepped lane holds and jumps. Compare whether the filter feels like repeated articulation or continuous motion. Both are useful, but neither changes where the engine schedules the notes.

Save as Polymeter arp 01. Export a WAV to preserve what you hear. Export MIDI as a separate study if you want the programmed pre-arp notes. Do not expect that MIDI file to carry the audible arpeggiated performance or modulation. Record the master if you want live wheel changes as well.

<!-- page -->

## 4. Evolving pad: capture two parents

Save the rhythm study before replacing its sound. Load Primordial Soup and choose **A/B > Capture A**. Load Fern Cathedral and choose **A/B > Capture B**. Choose Enable Evolve from A/B. At EVOLVE minimum you hear A; at maximum you hear B. Hold one chord while you move between them.

Listen near the middle. Continuous parameters interpolate, while switches change at halfway. Different matrix routes fade between the parents. If a region becomes too loud or too dark, choose parents with closer levels and roles before trying to fix it with many locks.

Use a fresh 16-step pattern and enable Poly. Enter the same chord on every step: MIDI 48, 55 and 60, gate 100. Turn Tie on for steps 1–15 and leave step 16 untied so the pad sustains through the phrase. A slow attack may hide short notes; check the chord with a long held screen-key audition first.

Keep both parents in the saved project. A sound-only file or an exported WAV is not a replacement for the complete editable morph. This exercise uses self-contained parents so an offline export can render it. If you use external audio in either parent, choose Record audio instead.

<!-- page -->

## Evolving pad: lock the journey

Assign a free lock slot to EVOLVE. Use Shift-click to select steps 1–4 and set their lock to 0%. Set steps 5–8 to 33%, steps 9–12 to 67% and steps 13–16 to 100%. Lock every step in each region; an unlocked step immediately returns to the base. Keep the tied chord from the previous page. Confirm the displayed parameter's units before typing; EVOLVE is stored as a percentage.

Press Play and listen to each target transition. Parameter smoothing removes abrupt numerical jumps, but large musical changes can still be audible. Add more intermediate locks if the phrase needs smaller steps, or use a smoothed modulation lane for a continuous journey.

Now clear the lock on step 16 and listen to the return to the base. This is useful when you want the next cycle to start from a known point. Stop also restores the base. Avoid an ordinary sound-knob edit while evaluating the morph: it commits the current projected sound. Undo can restore the Evolve state.

Export two bars as WAV with its natural tail and save the project. Compare held texture, attack and release. The M8 Evolve Habitat study offers a preserved native reference; your new parent combination remains a separate creative judgment.

<!-- page -->

## 5. Fill: create an intentional answer

Return to a short bass project. Copy the main pattern into a second slot. Add one extra note on step 16, MIDI 48, velocity 110, gate 25, Ratchet 3 and condition Fill. Set the original last note to Not Fill if you want the busier ending to replace it.

Start playback and hold Fill during the last beat. Release it for the next cycle. A Fill condition responds to the current held fill state, so press before the step is due. Try a 4 of 4 condition instead if you want the variation to arrive without a performance gesture.

Keep the final note's release short enough to reveal the next downbeat. If it masks the return, reduce release or effect feedback. Do not shift the next pattern to compensate for an overly long tail until you know that is the musical result you want.

Save both patterns in the same project. Play four cycles with and without Fill, then Record audio to retain the exact performance choice. A deterministic offline export follows its saved condition/state; it cannot guess when you intended to press a live Fill button.

<!-- page -->

## Song chain: finish a short arrangement

Open **Sequencer > Step editor > Song**. Add pattern 1 with repeat count 2 and transpose 0. Add pattern 2 with repeat count 1 and transpose 0. Add pattern 1 once more, with a transpose that suits your line, or leave it at zero for a clean return. Enable song mode. Choose whether Song loop repeats the whole arrangement.

Restart from the beginning. Listen across every boundary, especially the last ratchet and first returning bass note. Check that conditions occur on the intended cycles. Try Stop and Continue so you know whether you want a resumed position or a complete restart during performance.

Choose Recording & export > Whole song > Export WAV. Keep the tail. Export MIDI as an event reference and Export project as the editable source. Open the downloaded project in a separate saved workspace and confirm all sixteen patterns, chain entries, sound and Evolve parents restore.

Your listening checklist: stable pulse, clear first downbeat, intentional slide destination, audible ratchets, recognizable lane movement, balanced morph and a controlled final tail. Note any problem with its step/bar number and use Settings > Copy system info for a reproducible report. Physical MIDI clock feel and final groove approval remain listening tasks.
