# Milestone 7 review

Visual design remains provisional until the final Phase 1 review. This milestone adds the advanced sequencer, recording, pattern selection and file workflows.

1. Turn POWER on, open SEQ → Step editor → Song, and load the song study. Play from the start. Listen for the acid phrase, octave-up repeat, sparse low section and ratchet passage, with continuous changes and natural effect tails.
2. Open Piano roll. Drag to draw or erase; test Mono and Poly, the scale and the stacked lanes. The teal playhead follows engine timing. Shift-select steps for range edits. Check Copy/Paste steps/pages, Shift, Reverse, Double, Randomize and Undo/Redo.
3. Arm Record sequence (which enables the sequencer and exits step entry), choose Quantize, then Play and use the computer or MIDI keyboard. Notes, velocity, gates and knob moves are recorded. Stop, disarm and Undo to remove the take as one action. Onset quantization preserves performed release positions; poly steps share velocity and gate.
4. In the main SEQ deck, hold a step while adjusting a panel knob, or enable LOCK KNOBS for mouse use. The base value stays intact. Exact locks and multi-step locks can also be edited in the expanded Step parameter locks section.
5. In Pattern selection, protect genes, then Mutate or Breed. Eight children appear only after two-bar safety and loudness checks. Load/play children, keep favorites, then generate the next litter. Loading a child is undoable. A parent that fails the safety checks needs lower output/feedback or another pattern.
6. In Recording & export, record master audio and Stop and save WAV. Check the elapsed timer and audible output. WAV is stereo PCM24 at the device sample rate.
7. Export a pattern loop or the whole song as an Ultra WAV, including tails. Export MIDI, then import its first note track into a pattern. MIDI import supports the existing 64 KiB bound and first 64 steps, with four notes and a shared gate/velocity per step. Incompatible data is rejected without replacing the pattern.

Original listening files and measured levels: [render index](../web/public/renders/m7/INDEX.md). The private preview serves the listening room at `/renders/m7/`.

Shortcuts: Shift+R arms sequencer recording; Cmd/Ctrl+E opens the piano roll; Cmd/Ctrl+Z and Shift+Cmd/Ctrl+Z undo/redo. Text fields keep their native editing shortcuts.

M1 reference-device acceptance, the existing UI CPU budget, physical audio/MIDI/MPE checks, full hosted browser automation and final visual approval remain open. External input requires master recording; it cannot be reconstructed offline. A tail that exceeds 60 seconds produces an error; oversized 4 GB RIFF/WAV exports are rejected before rendering. Recording delivery overflow invalidates the take.
