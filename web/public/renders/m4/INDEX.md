# Milestone 4 listening renders

Five original C++ sequencer test projects. 48 kHz, Ultra 8x, stereo float32 WAV, ten seconds, seed 123. No effects or normalization. Each audition ends with the engine’s 10 ms POWER fade.

| Project | Peak dBFS | RMS dBFS | Listen for |
| --- | ---: | ---: | --- |
| [Clockwork Seed](clockwork-seed.wav) | -14.42 | -21.50 | Steady straight sixteenths. Check the downbeat against the metronome and listen for clean note gaps. |
| [Moss Pocket](moss-pocket.wav) | -9.52 | -16.75 | At 92 BPM and 57% swing, listen for the pocket, accents, ties, outgoing slides and ratchets. |
| [Seven Stones](seven-stones.wav) | -11.37 | -21.20 | Count seven eighths. Does the minor phrase return cleanly to its downbeat? |
| [River Chords](river-chords.wav) | -9.73 | -24.74 | Four-note chords and probability, with 15-step cutoff and seven-step stereo lanes against sixteen notes. |
| [Prism Ladder](prism-ladder.wav) | -10.27 | -20.63 | Hear the sequencer chords feed the two-octave up/down arp. Check clear attacks and steady gate lengths. |

The native renderer supports --sequence INDEX and --midi-out FILE.mid. Full browser song/file workflows remain M7. Record owner feedback in docs/SOUND_REVIEW.md.
