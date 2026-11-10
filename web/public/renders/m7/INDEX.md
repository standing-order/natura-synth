# Milestone 7 listening renders

48 kHz, stereo PCM24, Ultra 8x, seed 123, no normalization. Offline engine boundaries and naturally decaying tails.

| Study | Duration | Tail | Peak dBFS | RMS dBFS | Listen for |
| --- | ---: | ---: | ---: | ---: | --- |
| [Four-pattern song](four-pattern-song.wav) | 16.890 s | 1.237 s | -9.48 | -17.56 | Hear the acid phrase, its octave-up repeat, a sparse low passage, and the ratcheted final section. Changes should feel continuous; the delay and reverb should decay naturally after the song stops. |
| [Polymeter loop](polymeter-loop.wav) | 9.016 s | 1.016 s | -10.28 | -25.23 | Four-note chords and probability run against the independent 15-step and 7-step modulation lanes. Listen for a stable pulse while the cutoff and stereo position evolve. |

Native CLI: `--song --offline --out FILE.wav` or `--sequence 3 --offline --out FILE.wav`. The browser exposes loop/song export, master recording and MIDI files through EngineBridge.
