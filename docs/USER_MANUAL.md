# User Manual

Natura Synth · Embryo 0.9 · Phase 1 browser instrument

## 1. Welcome and reading map

You play an original three-oscillator instrument with a saturating mixer, two filters, envelopes, modulation, an arpeggiator, a sequencer and seven effects. A voice is one sounding note and its signal path. Polyphony lets several voices sound together.

Start with the Quick Start. Use the Sound Design Guide for eight sound recipes and the Groove Guide for complete rhythmic exercises. The generated Preset Guide describes every factory entry. The parameter reference in the second half of this manual supplies every implemented control's exact range, default, choices, description and tip.

Choose **Perform** for four large macros and the main tone controls. A macro moves several sound settings together. Try holding a chord and slowly turning a single macro. Choose **Design** when you want to trace the sound through the oscillators, mixer, filters and contours. Switching views keeps your sound and phrase.

Open **?** without starting audio. Choose a guide, jump to a section or search by control name. Download a PDF for printing. All seven guides work after Settings reports **Ready offline**. For online files referenced in a PDF, open the same guide in Help if an older preview link expires.

![Perform brings the large macros, filter and DNA controls together while the pattern stays editable.](guide-assets/perform.png)

<!-- page -->

## 2. Start, stop and recover

Flip **POWER** to open the audio device after a deliberate click. Wait for readiness before using the library or exports. POWER resumes the audio context and brings the engine up through a smoothed gain ramp. Turning it off suspends audio and disconnects MIDI and external input. Stop and save an active recording first.

Use **Play** for the selected pattern. **Stop** releases its notes and retains position; **Continue** resumes. **Restart**, or Shift-Space outside an editor, returns to the beginning. **All notes off** clears stuck notes without requiring you to close the page. HOLD and sustain can intentionally extend notes, so release both when checking silence.

Begin at a quiet Master volume. A limiter controls output peaks, but it cannot make headphones safe at every interface setting. If the browser suspends audio after sleep or a device change, turn POWER off and on. Save a project before reloading.

At first launch choose **First sound** and **Play a Demo** to hear a factory pattern in Perform. **Open instrument** starts quietly. **Browse Presets** opens the library with audio off. **Connect MIDI** turns on audio and asks for permission. After you dismiss the welcome screen, reopening its tips offers a phrase using your current sound, preserving your pattern.

The sun and moon above Output switch between **Strata** and **Strata Light**. **Settings > Theme** also offers Classic, Night and High Contrast. Your view, theme, zoom and Reduce Motion preference carry over to your next session in this browser.

<!-- page -->

## 3. Panel tour: main signal flow

Read the panel from left to right. Controllers shape how your playing reaches the sound. The three oscillators generate periodic waves. The mixer combines their levels with noise and feedback or external input. Modifiers filter the spectrum and shape the note contours. Output sets level and shows activity.

1. **Controllers** shape glide, bends and performance modulation.
2. **Oscillators** set pitch range, waveform, pulse width, tuning and sync.
3. **Mixer** combines the sources. Higher levels add saturation.
4. **Modifiers** shape the filter and loudness contours.
5. **Output** holds Master volume, POWER, the meter and the waveform.
6. The **Deck** opens the deeper editors.
7. The **Keyboard** has pitch and modulation wheels, Hold and octave controls.

Choose **Design** when the large macros are showing. Hover over a knob for its full name, value and tip. Drag vertically or horizontally to adjust it. Hold Shift for a finer change, double-click to reset, or Cmd/Ctrl-click to enter a value.

![Numbered panel regions](guide-assets/panel-tour.png)

<!-- page -->

## 4. Deck tour and editing focus

Choose a Deck tab to change what you edit. **Modulation** contains the matrix and macros. **LFO** opens two repeating modulation sources and the Mod Envelope. **Sequencer** edits patterns. **Arpeggiator** repeats held notes. **Voice** sets note allocation and DNA. **Effects** opens the rack. **Tuning** contains reference pitch and MPE. **Browser** stores sounds, projects and selection experiments.

Use Left/Right while a tab has focus to choose its neighbors. Home and End reach the first and last tab. The keyboard strip remains available below the Deck. At small desktop sizes, Fit window scales the instrument; Settings also offers explicit zoom choices.

The expanded sequencer is a dialog with Steps, Piano roll, Song, Pattern selection and Recording & export views. Close step editor returns you to the panel without clearing the project. Background visualizations pause under dialogs to avoid repainting an inaccessible panel. Engine playback and the independent MIDI service continue.

Open a guide from Help while audio plays if you need a reference. Help does not save your edits. Export a project before switching preview addresses or clearing site data.

![Sequencer. Set the lane above the grid and edit the selected step below it.](guide-assets/seq-deck.png)

<!-- page -->

## 5. Oscillators: pitch and color

An oscillator repeats a waveform. The waveform determines its harmonic spectrum; the filter removes or emphasizes parts of that spectrum. Start with one source so you can hear the effect of each change.

**OSC 1 range** selects footage, an octave-based pitch register. Choose its waveform with **OSC 1 shape**. **OSC 1 pulse width** changes a pulse wave's duty cycle; it does not reshape every wave. Match the corresponding controls on OSC 2 and OSC 3 to compare timbres. Detune OSC 2 or 3 slightly for slow beating, the rise and fall caused by nearby frequencies.

Hard sync resets one oscillator from another. Enable **OSC 2 hard sync**, then vary the slave tuning to change harmonic color while the master holds the fundamental. Frequency modulation changes pitch at audio rate; begin with a small amount because large values create broad sidebands.

OSC 3 can leave keyboard tracking for low-frequency use. Check its tracking switch and low-rate setting if it no longer follows the keyboard. Phase reset provides repeatable attacks; free-running phase gives successive notes a different starting relationship. DNA can add further variation, so reduce it when comparing exact settings.

<!-- page -->

## 6. Mixer, noise and external input

The mixer is a tone stage as well as a summer. A source must be enabled and have a nonzero level to contribute. Lower all sources, enable OSC 1, then raise its level. Add OSC 2 and compare the sound before and after reducing Master volume to match loudness.

Raising source levels drives the saturating mixer. This changes harmonic balance and can make the filter react differently. Master volume changes the final output level; it is not a substitute for mixer drive. Noise adds a nonperiodic signal. White and pink colors distribute energy differently; filter them for wind, surf and percussion.

The fifth mixer path uses feedback or external audio. Select External, connect an input explicitly in Settings, enable that mixer path, raise its level and hold a note to open the contours. Use headphones to avoid an acoustic feedback loop. Disconnect stops all acquired tracks; POWER off also closes them.

Record audio captures external input as part of the master. Offline Export WAV rejects external-input projects, including either parent of an Evolve sound, because it cannot recreate a live source. Switch to a self-contained patch or record the performance instead.

<!-- page -->

## 7. Ladder filter and Filter 2

Cutoff is the frequency around which a filter changes the spectrum. **Cutoff** moves that boundary. Emphasis means resonance: it boosts energy near cutoff. At high emphasis, the ladder can oscillate without an oscillator input. Start quietly when exploring that region.

**Filter contour amount** moves cutoff in octaves using the filter envelope. Positive contour opens the filter during the note; negative contour moves it in the opposite direction. Key tracking moves the filter with played pitch. Bass compensation changes the low-frequency balance as resonance increases. Drive changes the nonlinear response and can alter both level and timbre.

Choose the ladder mode before making a detailed patch. Filter 2 supplies a second state-variable filtering stage with its own mode, cutoff, resonance and routing behavior. Listen with one stage at a time, then combine them. A bright source followed by two restrictive filters may become nearly silent.

For a kick, remove pitched mixer sources, raise ladder emphasis into self-oscillation and use a fast downward cutoff contour. The Sound Design Guide supplies a saved, measured recipe. A numerical setting is a starting point; judge attack, low end and tail at a comfortable playback level.

<!-- page -->

## 8. Contours and note articulation

An envelope changes a value over a note's lifetime. ADSR means attack, decay, sustain and release. Attack rises after note-on. Decay moves to the sustain level. Sustain holds while the key remains down. Release begins after note-off.

The filter contour drives the filter's contour amount. The loudness contour opens the VCA, the amplifier that shapes output level. A short filter decay with a longer loudness sustain creates a bright attack and darker body. A slow loudness attack softens the onset even if the filter moves immediately.

R = D links release behavior to decay where enabled. Velocity response changes how strongly your playing affects the contour. If every note sounds identical, check fixed velocity, the velocity curve and the contour's response depth before changing your controller.

Legato, sustain, ties and slides can preserve a contour across notes. To compare envelope settings, release all held notes and trigger isolated notes first. Long releases increase the number of simultaneously active voices in poly mode. If you hear voice stealing, shorten the tail or reduce the number of held notes. Save a project before changing a phrase whose locks also target contour controls.

<!-- page -->

## 9. Voice modes, glide and DNA

Mono allocates one voice. Poly allocates multiple independent voices. Unison stacks voices for one played note. Legato determines whether connected notes retrigger contours. Note priority selects which held note wins in mono playing; try last-note priority for melodic lines.

Glide moves pitch between notes rather than jumping immediately. Its behavior depends on mode, held-note overlap and the glide controls. Sequencer slides use their own outgoing slide flag and Sequencer slide time. A tie extends articulation without forcing the same glide behavior.

DNA introduces controlled analog variation. Drift is slow variation over time; per-voice offsets make simultaneous notes differ. A saved seed makes seeded operations reproducible. Do not confuse a seed with a promise that physical MIDI performances have identical timestamps.

Start with DNA reduced when tuning intervals or measuring a patch. Add variation gradually and compare at matched loudness. Unison, high quality and long poly releases cost more CPU. The reference M1 CPU test remains open; the native M3 figures in the engineering reports are observations on another machine. Use Settings' offline benchmark to compare your own machine while playback is stopped.

<!-- page -->

## 10. Controllers, MPE and tuning

A controller is a changing performance signal such as wheel, pressure or velocity. Route these signals to destinations in Modulation, or use the traditional controller mix. The on-screen wheel is a fallback until a channel receives a physical CC1 message.

MPE means MIDI Polyphonic Expression: notes use separate member channels so bend, pressure and slide can differ by finger. Enable MPE mode and match the lower or upper zone to your controller. The lower zone uses manager channel 1; the upper uses manager 16. RPN configuration can change zones and bend sensitivity. A zone change releases previous notes safely.

CC74 is slide in MPE. Conventional CC74 controls ladder cutoff unless a learned binding replaces it. Manager expression applies to its zone; member expression follows that note, including a released tail when the channel is reused.

Tuning imports a Scala .scl scale and an optional .kbm keyboard map. Choose both together, or load the map after its scale. A new scale clears the old map; unmapped keys are silent. Presets and projects retain tuning. A4 reference scales imported frequencies relative to 440 Hz. Reset to 12-TET restores equal temperament, A4 440 Hz and master tune zero in one undo gesture. Finish recording first. Physical-controller feel still needs hands-on testing.

MTS-ESP follows a master on the same computer through the optional local Natura tuning relay. Build and start the relay using the setup instructions linked in Tuning, pair its exact synth origin, then paste its temporary key and Connect. Browser local-network permission may be required. MIDI channels use their master channel tables; the panel keyboard, sequencer and arp use the global table. Leave A4 at 440 Hz and master tune at zero for exact master frequencies. Live updates pause during recording. Disconnect or master loss retains the last applied tuning; saved files retain all tables without reconnecting. Live changes add no undo steps and remain authoritative while connected. Disconnect before editing or undoing tuning; Scala import or Reset disconnects. The relay handles tuning only and requires a source build. Real-master and physical-controller interoperability remain hands-on checks.

<!-- page -->

## 11. LFO and modulation envelope

An LFO is a low-frequency oscillator used as a modulation source. Choose its waveform, free rate or clock division, phase and retrigger behavior. A synchronized division follows the engine transport; a free rate is measured in hertz. Phase sets the start position of the cycle.

Start with a slow triangle into cutoff. Increase depth until the motion is clear, then reduce it to fit the sound. A square wave jumps between regions; a smooth wave sweeps continuously. Random sources give seeded variation. The Mod Envelope is a separate contour for motion that follows a note or trigger rather than repeating continuously.

Modulation can run per voice or globally according to the source and destination. A polyphonic note's pressure should affect that note where the destination permits it; a global effect control changes the shared output. The generated reference identifies each exposed parameter, while the matrix presents only valid destinations.

If you hear no modulation, inspect the source, destination, depth and any Via source. A Via source multiplies the route: a wheel at zero can intentionally silence its modulation. Clear one route at a time when diagnosing a complex sound.

![LFO 1, LFO 2 and the modulation envelope.](guide-assets/lfo-deck.png)

<!-- page -->

## 12. The modulation matrix

A route connects a source to a destination. In **Modulation**, drag a source jack onto a knob. You can also click a jack and choose the destination from the menu above the routes. This fills the first empty slot. Escape cancels the picker. The numbered buttons jump between groups of four slots.

Set a modest positive amount first. Negative amounts reverse the effect. A curve changes how the source traverses its range. Via multiplies depth by another source, which is useful for bringing vibrato in with the wheel. Select a valid destination rather than typing an unsupported parameter ID.

The control's modulation arc shows the reachable range. Its live indicator is a visual observation, not a second copy of the control value. A stored base value remains available under step locks and modulation. Changing the knob updates that base; an active lock may continue to determine the audible target until the next unlocked step.

For a focused experiment, load one sound, clear unrelated routes and route LFO 1 to ladder cutoff. Then use wheel as Via. Compare zero and full wheel. Save the sound, reload it and confirm the route returns. Use a project if you also want the pattern, locks and lane values restored.

![Modulation source jacks and route slots.](guide-assets/mod-deck.png)

<!-- page -->

## 13. Macros and MIDI learn

Open **Modulation > Macro target ranges**. Select a macro number and edit its label. Choose up to eight destinations. Each row sets the target's low and high values. Reverse the endpoints to move a target downward as the macro rises. The label follows the knob in both Design and Perform.

Factory macro labels are generated in the Preset Guide. They describe each saved sound rather than renaming the parameter registry. Use a macro to make an expressive range, not merely to duplicate a knob. Compare all four endpoints before saving.

Open a control's **•••** menu to arm MIDI learn. Choose global or per-preset scope and channel capture, then move a physical CC. Edit its Low/High percentages and save the range. Per-preset bindings take precedence over global bindings for that control. Learned CCs replace their default actions. The registry accepts up to 64 bindings and refuses overflow.

Export and import `.naturamidi` files to move mapping setups between preview origins. Invalid imports preserve the working mappings. The MIDI chart lists default messages, MPE and clock. A learned control may intentionally respond differently from that default chart. Remove the mapping when you want its original CC action back.

<!-- page -->

## 14. Transport, tempo and clock

The transport owns musical position. Tempo is beats per minute; the beat follows the clock reference and meter. Swing delays alternate grid positions. Choose eighth- or sixteenth-based swing, then begin near the straight midpoint and listen to the pair of long and short intervals.

With internal clock, Play starts the pattern, Stop releases it, Continue resumes and Restart returns to its beginning. Count-in gives one bar before recording begins. Tap tempo is a playing aid. Clock and all musical scheduling stay in C++; visual animation does not schedule notes.

To follow a device, connect MIDI and select MIDI clock source. Tempo and clock-send controls become read-only. Incoming Clock, Start, Stop, Continue and Song Position Pointer steer the engine. Missing clock stops playback after two seconds.

To lead another device, choose MIDI clock output and enable Send MIDI clock. The engine announces clock pulses ahead of their due time. Transport and tempo edits in this mode take effect 120 ms ahead; local live notes remain immediate. Already submitted browser output can persist briefly after a port change. Physical loopback and device timing remain manual checks. Save a project before changing your sync setup.

<!-- page -->

## 15. Sequencer steps and entry

A project holds sixteen patterns of up to 64 steps each. Open **Sequencer**, switch **SEQ** on and choose a pattern and page. Click a step number to toggle it. Choose a lane and drag a value up or down. The arrow keys move between steps horizontally and change the value vertically. The **S**, **A** and **T** buttons control slide, accent and tie.

**Step entry** sends screen, computer or MIDI notes into the selected step. Poly steps hold up to four notes with a shared velocity and gate. Use **Lock knobs** to write knob turns to the selected step. Turn it off before changing the base sound. Right-click a locked step's value to clear its locks.

Gate is the fraction of a step for which the note stays held. Velocity is attack strength. Tie connects articulation. Outgoing Slide holds and glides into the next note. Accent strengthens velocity and adds filter contour. Ratchet repeats a step. Probability is the seeded chance that it plays. Condition chooses a cycle or Fill rule. Micro-timing offsets the step within the allowed half-division window.

Open **Step editor > Steps** and Shift-click for a contiguous selection. Copy/Paste, Clear selected, Shift, Reverse, Double pattern and Randomize operate on the selected region according to their controls. A pattern direction can be Forward, Reverse, Ping-Pong, Random or Brownian.

Queue pattern changes immediately or at beat, bar or pattern boundaries. The engine handles note cleanup and future events at that boundary. With an empty pattern, Play is correctly silent. Load a factory sound with its demo or a Test project to start from a working phrase.

![Sequencer. Set the lane above the grid and edit the selected step below it.](guide-assets/seq-deck.png)

<!-- page -->

## 16. Piano roll and live sequence recording

Open **Sequencer > Step editor**, then **Piano roll** for pitch and duration editing. Select notes, move or resize them, and use the editor's explicit tools for the current selection. The numerical step controls remain useful for precise values and accessible editing.

**Record sequence** captures notes, velocity, gates and knob gestures into the pattern. It is separate from Record audio. Choose Recording quantize, enable count-in if wanted, arm recording, then Play. Stop recording before using the shared Undo history. The most recent note release determines a poly step's shared gate.

Capacity is finite: four notes per poly step and eight lock destinations per pattern. An overflow report means events exceeded that capacity. Stop, inspect the affected steps and simplify or record another pass. The engine does not silently allocate a larger real-time buffer.

Keep a project copy before recording over an idea. After a take, review the phrase slowly and inspect ties, gates and locks. Record sequence preserves editable events. Record audio preserves what you heard, including live controllers and external input. You often want both files. Offline MIDI export represents note events before the arp; it does not carry the sound, filter motion or effect tails.

<!-- page -->

## 17. Parameter locks and polymeter

A parameter lock assigns an exact target to one step. Each pattern has eight destination slots. Under **Step editor > Steps > Step parameter locks**, choose Lock slot and its destination, enter Lock value and choose Set step lock. Clear step lock removes that step's assignment. Reassigning a slot's destination clears its previous locks across the pattern.

The engine applies locks at the step boundary using the parameter's normal smoothing. Knob and MIDI edits update the base underneath. The next unlocked step or Stop restores that updated base. Transport and MPE zone configuration are excluded from lock destinations. If two slots target the same parameter, the later slot wins on that step.

Two modulation lanes supply Seq Lane 1 and Seq Lane 2 to the matrix. Each has an independent length and stepped or smoothed behavior. Polymeter means layers of unequal lengths repeat against one another. A 16-step note lane with 15- and 7-step modulation lanes takes 1,680 steps to realign.

Start with shorter unequal lengths so you can follow the movement. Route a lane to cutoff at low depth. Save a full project: a sound preset alone does not preserve your entire arrangement. The Groove Guide walks through a smaller, audible polymeter experiment.

<!-- page -->

## 18. Arpeggiator and chord memory

An arpeggiator turns held notes into a repeating ordered pattern. Choose Up, Down, Up/Down, As Played, Random or Chord. Set its synchronized rate, gate, octave span and swing. Latch holds the input notes after you lift your fingers; disable it to return to ordinary held-note behavior.

Capture chord remembers up to six held notes as intervals from the lowest note. Enable Chord memory to play that shape from a single key. Release previous held notes before capturing another shape if you want a clean comparison.

When sequencer and arp are enabled together, sequencer notes feed the arp. Ties, slides and accents survive that routing. This can make the audible output denser than the note lane suggests. Begin with a simple chord step and a slow arp division, then add movement.

Sustain can retain the arp keys until pedal release. If notes appear stuck, inspect latch, HOLD, sustain and transport before changing envelopes. All notes off is the recovery action. Direct MPE behavior has automated coverage, but per-finger expression through physical arp performance remains a manual check. MIDI export captures the programmed sequence before arp processing; choose WAV to preserve the actual arpeggiated result.

![Arpeggiator and chord capture.](guide-assets/arp-deck.png)

<!-- page -->

## 19. Song chains, conditions and fills

A song chain orders patterns with repeat counts and transposition. Open Song, add entries, choose their pattern/repeats/transpose, then enable song mode. Song loop repeats the arrangement; without it, playback completes the chain. Reordering entries changes the arrangement rather than copying note data.

Fill is a held performance state. A step with Fill condition plays while Fill is active; Not Fill does the opposite. Cycle conditions such as 1 of 2 or 4 of 4 create predictable variation. Probability adds seeded chance within the condition. Begin with Always while diagnosing a missing note.

Make a stable A phrase and a busier B phrase, then chain A twice and B once. Add a Fill-only ratchet to the last beat. Listen at the transition for notes carried too long or a release that masks the first attack. The engine cancels future events at pattern boundaries; your chosen sound's release and delay can still overlap musically.

Export Whole song as WAV to include the arrangement and tails. Export project to retain editable entries, all patterns and sound state. The Groove Guide provides a short fill-and-chain exercise, and the M7 listening room retains the original song-chain reference render.

<!-- page -->

## 20. Effects rack and tails

The top strip shows all seven effects in signal order. Click a symbol to bring its controls into view. Turn the switch beside the processor name on or off. Move the first five effects with their arrows or drag the dotted grip onto another processor in the strip. EQ and Comp stay last. Drag the Mix slider to adjust the blend.

Enable one effect at a time. Mix blends the effect with its input. Drive adds nonlinear color. Ensemble makes detuned layers. Phaser moves notches through the spectrum. Delay repeats sound; Reverb extends a diffuse tail. EQ shapes frequency bands. Comp controls dynamics.

Try Delay before Drive, then switch their order and listen to the attacks of the echoes. Keep Master volume low with high feedback. **Bypass** lets you compare the chain. Save before loading an **Effects study** because it replaces the sound and pattern.

Stop releases notes and lets effect tails decay. Offline exports append the engine's bounded natural tail; their duration can exceed the requested musical bars. Record audio ends when you stop and save, so wait for the tail if you want it in the take. If you hear clipping, reduce source levels, drive, feedback or wet mix rather than relying only on the final limiter.

![Effects. The strip shows the complete chain above the two visible processors.](guide-assets/fx-deck.png)

<!-- page -->

## 21. Presets, projects and your library

A `.natura` preset stores a sound and optional demo. A `.naturaproj` project stores all sixteen patterns, the song chain, clock/meter, macro labels, MIDI scope and Evolve parents as well as the sound. Stable parameter IDs and versioned C++ migrations protect compatible older files.

Open **Sounds**. Type a name, tone or tag, then use Up and Down to inspect the matches. Enter or a click loads the highlighted sound. Click its heart to add it to **Favorites**. **Recently used** sorts by last use. Use **All collections** to narrow the list to Factory, My library or Projects. **Clear filters** brings the full collection back.

Enable **Load with pattern** to replace your phrase on load. **Play demo** always starts the chosen preset's own pattern. To hear an edited patch without replacing the sequence, use **Perform > Audition phrase**.

The save icon opens **Save & files**. **Save As** makes a new library entry. Factory originals stay intact. **Save project to library** keeps the whole workspace. **Export preset** and **Export project** download files. Drop a Natura file onto the instrument to import it, then choose **Save As** to keep a copy.

Files are bounded at 2 MiB. A malformed or unsupported document is rejected before replacing the active work. Keep the original file if a migration fails and include its format/schema numbers in a report without sharing private musical content unnecessarily. Use project export before any browser-storage maintenance.

![Browser filters, results and sound details. Use the tabs above them to compare, breed or save.](guide-assets/browser-deck.png)

<!-- page -->

## 22. Backups, A/B and history

Browser storage is local to an origin and profile. A new private preview address has a different library. Clearing site data, private browsing or storage eviction can remove it. **Back up library** downloads an ordinary uncompressed STORE ZIP of your user documents. Restore accepts Natura's bounded backup form, validates entries and restores documents through the engine boundary.

Request persistent storage when the browser offers it, but keep downloaded backups. The weekly reminder is a prompt to export, not an automatic cloud backup. Save to folder is available only where the browser exposes the directory picker and you grant access.

Capture A and Capture B keep two sound states for comparison. Listen A/B lets you return to either while evaluating a change. The shared history holds up to fifty undoable edits. Cmd/Ctrl-Z undoes and Shift-Cmd/Ctrl-Z redoes when focus is outside an active text editor and sequence recording is stopped.

History and A/B are session tools; they do not replace saved projects. A reload is not guaranteed to preserve unsaved edits. Before a selection experiment, capture a parent, save a project and export it. After choosing an offspring, save the kept result under a useful name and description.

<!-- page -->

## 23. Natural Selection: mutate and breed

Choose **Mutate** or **Breed** above the panel. In **Mutate & Breed**, protect the sound groups you want to keep. Select **Mutate sound** to make one variation. For a cross, choose a second parent or use **Browse** to find one without changing the current sound. **Breed sounds** generates eight children.

The engine makes bounded candidates using a saved seed. Fitness rejects silence, runaway peaks and unacceptable DC, then matches audition loudness within the category rules. A fitness pass is a technical filter; it is not a musical approval. Compare bass weight, transient, movement and tail at the same playback volume.

With a pattern playing, click **Audition** and use the arrow keys to compare children. **Keep** saves a sound and its parent history in your library. Choose **Next sound generation** to breed from the survivors. The pattern tools in **Step editor > Pattern selection** operate on rhythm and notes.

Start with two related bass sounds. Lock pitch/register if you want a stable line, vary tone and contour, then compare eight offspring. Save the chosen sound and a project containing the phrase. The M8 listening room has original parent/offspring examples; the Sound Design Guide gives a reproducible bass exercise. Every factory entry still awaits its individual human listening approval.

<!-- page -->

## 24. Evolve: motion between parents

Evolve projects two captured sounds into one playable instrument. Open **A/B** above the panel, capture A, load a second sound and capture B. Choose **Enable Evolve from A/B**. Move **EVOLVE** to travel between them. Continuous values interpolate; discrete switches change around halfway. Different matrix routes fade between parents rather than pretending to be the same route.

A knob edit commits the current blend as an ordinary sound; Undo restores the morph. Disable Evolve restores the base sound. Keep both parents in a saved project when you want the morph to survive reopening.

You can assign a macro, modulation route or step lock to EVOLVE. A slow lane can move a sustained pad while notes follow another length. Begin at the endpoints, then inspect the middle with repeated short notes and a held chord. Listen for level changes and a discrete switch that changes the musical role.

Fitness measurements describe fixed auditions, not every possible continuous performance. External input in either parent prevents offline export because the engine cannot reproduce that live stream. Use Record audio instead. The locked Evolve Habitat render is a technical listening example; it does not replace your own approval of an expressive patch.

<!-- page -->

## 25. Record, export and interchange

Record audio captures the master at the device sample rate as stereo 24-bit WAV. It includes live notes, controllers, effects and external input. Open **Export / Rec**, choose **Record audio**, perform, then choose Stop and save WAV. An overflow is a failed take; stop and reduce background work before trying again.

Export WAV renders the numbered pattern for Loop bars, or Whole song, in a silent worker using Ultra quality. It includes release and effect tails. Choose WAV when you need the arp, parameter locks, modulation and sound exactly as audio. Jobs can be canceled without replacing the active project.

Export MIDI writes a Standard MIDI File representing the sequence's note events before the arp. It preserves supported note timing, swing, conditions, ratchets and accent velocity, but does not encode the synth sound, slide contour or effects. Import MIDI reads format 0/1, takes the first note track, quantizes into the current pattern and omits material beyond 64 steps. Over-capacity or unrepresentable shared poly gates are rejected.

Keep the `.naturaproj` alongside WAV and MIDI. It is the editable source for the whole Natura arrangement. Test an exported file by reopening it in a separate saved workspace rather than overwriting your only copy.

<!-- page -->

## 26. Settings, troubleshooting and credits

Settings separates Base latency from Output latency. Both are browser reports, not acoustic round-trip measurements. The audio context requests interactive latency at the device rate. Refresh audio devices lists permitted inputs/outputs without requesting a microphone. Connect audio input explicitly asks for access. Output selection requires POWER off and a browser that exposes it; otherwise use operating system audio settings.

The header CPU meter shows approximate engine render load during playback. Open Settings for the sample count and duration. One worker samples time spent in the WASM render call over up to five seconds for both readouts. The estimate can vary with browser scheduling. Sampling pauses when the page is hidden or audio stops. The header shows a dash while sampling starts or when the browser cannot provide a reading.

Measure offline CPU runs a quick silent observation with POWER off. It measures elapsed render time divided by audio duration. Use the full warmed-up benchmark for a more stable offline comparison. Crackles: save, stop recording, reduce quality/polyphony/release/FX, close heavy tabs and check interface settings. No sound: check POWER, Master volume, mixer enables, contours, HOLD and output. No MIDI: use a supported secure browser, connect explicitly and choose the input. A virtual-output failure remains distinct from engine-clock acceptance.

Copy system info exposes selectable text if clipboard access fails. It omits device IDs, labels, projects and authentication. Add exact reproduction steps, expected/actual results, sound/project name and whether the problem occurs offline. Do not send secrets.

Natura's original code, sounds and artwork are by DJ Natural Selection and project contributors. Svelte is MIT; the embedded Barlow, Barlow Condensed, IBM Plex Mono and Jost fonts are OFL-1.1. Open Credits and licenses in Help for the complete locked notices. Final visual, M1, physical-device and individual sound reviews remain open.

<!-- page -->

## 27. Keyboard and control gestures

| Gesture | Action |
| --- | --- |
| Cmd/Ctrl-S | Save the current user sound/project |
| Shift-Cmd/Ctrl-S | Save As |
| Cmd/Ctrl-Z / Shift-Cmd/Ctrl-Z | Undo / Redo outside text editing and sequence recording |
| Space / Shift-Space | Play or Stop / Restart outside editable controls |
| Cmd/Ctrl-E | Expanded piano roll |
| Shift-R | Arm or stop sequence recording |
| A W S E D F T G Y H U J K | Chromatic note keyboard |
| Z / X | Octave down / up |
| C / V | Velocity down / up |
| Shift-drag / right-drag | Fine adjustment |
| Cmd/Ctrl-click / double-click | Type exact value / reset default |
| Arrow keys / wheel | Adjust the focused control |
| ? / Escape | Open Help / close an overlay |

Tab follows the panel order. Enter or Space activates a focused button. Deck tabs use Left/Right, Home and End. Native dialogs contain focus and return you to the opener. Text fields keep normal typing and editing shortcuts. Key-up releases held computer notes even after focus changes; blur and visibility changes use the recovery path. Settings > Keyboard shortcuts is a compact reminder.

<!-- page -->

## 28. Frequently asked questions

**Why is Play silent?** Switch SEQ on and check that at least one step is enabled. Try Sounds > Play demo to load a pattern and play it. Check POWER and try a screen key before changing MIDI settings.

**Why did a preset change my phrase?** Load with pattern was enabled. Turn it off to keep the current pattern. A project intentionally restores the complete workspace.

**Why does a knob seem ignored?** An active step lock may own the audible target. The edit changes the base underneath. Stop or reach an unlocked step. Also inspect macro and modulation routes.

**Does Install back up my library?** No. It changes how you open the same origin. Export a project and a library ZIP. Another preview address, browser or profile has separate storage.

**Can I work offline immediately?** Wait for Ready offline in Settings. Private preview sign-in needs an online first visit. If storage is evicted, reconnect and choose Repair offline files in Settings. Listening archives are online only.

**Why does MIDI export sound different elsewhere?** It contains supported note events before the arp, without Natura sound, effects or slide contours. WAV captures the audible result. Keep the project for editing.

**Is this the final design or a plugin?** This is the Phase 1 browser preview. Visual identity and hardware/listening acceptance remain open. No Phase 2 plugin work is included.

<!-- page -->

## Generated parameter reference

Read names, range, default, description and tip here. Choice labels show their stored values. Displayed percentages can be normalized in the panel while the stored unit remains explicit. Diagnostics are engineering controls, not extra musical voices.

<!-- include:PARAMETERS.md -->
