# Milestone 5 listening renders

Ten original C++ effects studies. 48 kHz, Ultra 8x, stereo float32 WAV, twelve seconds, seed 123. Sequencer input stops at eight seconds; the last four seconds reveal tails. No normalization. Each audition ends with the engine’s 10 ms POWER fade.

| Project | Peak dBFS | RMS dBFS | Listen for |
| --- | ---: | ---: | --- |
| [Four Embers](four-embers.wav) | -3.74 | -14.35 | Compare four-step blocks of Tube, Transistor, Tape and Fuzz. Does autogain keep the phrase usable? |
| [Fern Choir](fern-choir.wav) | -3.85 | -20.89 | Hear Chorus I, Chorus II and Strings change every few steps. Is the stereo motion smooth? |
| [Turning Fronds](turning-fronds.wav) | -4.12 | -17.19 | Compare four, eight and twelve stages. Do notches move smoothly without a click on each mode change? |
| [Echo Species](echo-species.wav) | -7.99 | -18.00 | Compare Tape, BBD and Digital repeats. Stop arrives at eight seconds; follow the remaining echoes. |
| [Coiled Rain](coiled-rain.wav) | -7.41 | -17.63 | Listen for the spring drip on attacks and the dispersive, metallic tail after eight seconds. |
| [Copper Pool](copper-pool.wav) | -4.75 | -20.86 | Does Plate build a dense but clear space around the chords, with a smooth release? |
| [Canopy Hall](canopy-hall.wav) | -5.01 | -20.79 | Can you hear a wide Hall decay after the notes stop, without flutter or a metallic pitch? |
| [Carved Bark](carved-bark.wav) | -4.31 | -15.10 | Does the mid cut leave the phrase clear while shelves and band limits shape its body? |
| [Soft Gravity](soft-gravity.wav) | -6.02 | -26.60 | Are note attacks controlled without obvious stereo pumping? Compare with FX Bypass live. |
| [Living Canopy](living-canopy.wav) | -13.82 | -31.27 | Eight voices, independent lanes and all seven effects. Listen for timing, clarity and the released tail. |

The native renderer supports --fx INDEX --stop-at 8 --seconds 12 --fade-out. Full browser song/file workflows remain M7. Record owner feedback in docs/SOUND_REVIEW.md.
