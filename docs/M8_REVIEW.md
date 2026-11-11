# M8 producer review

Open the normal preview URL without a design query. Visual design remains deferred. The Browser Deck contains the new workflows; POWER starts the live instrument.

1. In BROWSER, search Tar Pit, load it and press Play demo. Check that its low notes have weight without fuzz or clicks. Previous/next in the LCD follows the library after loading a library sound.
2. Try Apex Predator, Primordial Soup, Missing Link, Fossil Brass, Mycelium Strings, Cambrian Burst, Volcanic Drum, Electric Spores and Deep Time. All 64 presets have a description, four macros and a demo. They are marked **needs listening review** until individually approved.
3. With a groove running, load another sound with Load with pattern off. Your groove should continue. Turn it on to explicitly replace the selected pattern with the preset demo. Play demo explicitly enables and restarts the sequencer.
4. Save As a named user sound. Export a project, change the sound/pattern and import the file. Reopen the app, start POWER and load the saved project or sound from the browser. Factory files stay read-only; Save on a factory sound creates a user copy.
5. Capture A, change or load a sound, then Capture B. Listen to each slot. Enable Evolve from A/B and move EVOLVE slowly. Continuous values move between the parents; discrete genes switch at halfway with a 10 ms transition. Different matrix routes and macro targets fade between parents. EVOLVE accepts modulation and step locks. Editing another sound control commits the current blend with the nearer parent's routing/order; Undo restores the morph. Disable Evolve restores the base sound.
6. Protect Oscillators and Filter, then Mutate sound. Protected controls must stay fixed. Each mutation is one Undo action. Breed the current sound with another library sound or the captured A/B slots. All eight children must appear together after their checks. Audition, Keep and Discard; Next sound generation uses the kept children. A kept child has a family tree with its parents and available grandparents.
7. Favorite and rate sounds, search/filter by category/tag/author, use Recently used, and navigate the sound list with arrows and Enter. Export a rated sound and confirm its metadata is retained.
8. Back up library exports an ordinary uncompressed ZIP. Import restores all included user sounds/projects after validating every file. ZIP tools can extract the JSON documents independently. Restore accepts Natura's stored ZIP form; re-compressing it with Deflate is not supported. Browser storage can be cleared, so keep an independent backup. Protect browser storage requests persistent storage when the browser offers it.

## Listening renders

The About dialog links to `/renders/m8/`. Hear the sound parents first, then eight Crown Crossing offspring. Compare body, contour and motion at the same playback level. Then compare the two pattern parents and eight Rhythm Branch offspring for inherited notes, accents, slides and rhythm. Evolve Habitat uses sixteen EVOLVE locks over two bars. All files are original C++ stereo PCM24 at 48 kHz, Ultra 8x, seed 123, with natural tails and no post-render normalization. Saved C++ loudness trims are part of the sounds.

Fitness matching is measured with a one-second C3/velocity-100 audition for sounds and two bars for patterns. It is a technical gate, not a listening verdict. Record the browser, output device, preset/render name and exact observation in SOUND_REVIEW.md. M1/reference CPU, physical audio/MIDI and final visual approval remain open.

## File boundary

Public files use document schema 1, with parameter schema 8. They contain stable parameter IDs and real values with units; project files also preserve all sixteen patterns, song, clock/time signature, mapping registry/scope and Evolve parents. Parameter schemas 1–7 migrate through generated defaults while retaining shipped IDs. The internal numeric worker checkpoint is a separate format. Files are bounded at 2 MiB; unknown schemas/IDs, wrong units, out-of-range state, invalid UTF-8, duplicate JSON keys and malformed backups are rejected before applying a state. External live input requires master recording; an offline job rejects an external source in either Evolve parent.
