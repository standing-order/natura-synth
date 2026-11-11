# Milestone 8 listening renders

48 kHz, stereo PCM24, Ultra 8x, seed 123, no normalization. Offline engine boundaries and naturally decaying tails.

| Study | Duration | Tail | Peak dBFS | RMS dBFS | Listen for |
| --- | ---: | ---: | ---: | ---: | --- |
| [Tar Pit](sound-parent-a.wav) | 2.814 s | 0.507 s | -10.10 | -21.34 | Hear this parent first, then compare the offspring at the same playback level. |
| [Apex Predator](sound-parent-b.wav) | 2.644 s | 0.501 s | -11.70 | -23.58 | Hear this parent first, then compare the offspring at the same playback level. |
| [Crown Crossing 1](sound-child-1.wav) | 2.814 s | 0.507 s | -10.10 | -21.34 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 2](sound-child-2.wav) | 2.809 s | 0.501 s | -10.28 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 3](sound-child-3.wav) | 2.809 s | 0.501 s | -10.25 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 4](sound-child-4.wav) | 2.809 s | 0.501 s | -10.28 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 5](sound-child-5.wav) | 2.814 s | 0.507 s | -10.10 | -21.34 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 6](sound-child-6.wav) | 2.809 s | 0.501 s | -10.28 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 7](sound-child-7.wav) | 2.809 s | 0.501 s | -10.30 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Crown Crossing 8](sound-child-8.wav) | 2.809 s | 0.501 s | -10.28 | -21.83 | Compare body, brightness, contour and movement with the two parents. The fitness check matched the one-second C3 audition; judge the musical demo yourself. |
| [Pattern Parent A](pattern-parent-a.wav) | 3.342 s | 0.733 s | -9.52 | -17.81 | Hear this parent first, then compare the offspring at the same playback level. |
| [Pattern Parent B](pattern-parent-b.wav) | 3.390 s | 0.781 s | -9.70 | -18.25 | Hear this parent first, then compare the offspring at the same playback level. |
| [Rhythm Branch 1](pattern-child-1.wav) | 3.355 s | 0.747 s | -9.34 | -17.88 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 2](pattern-child-2.wav) | 3.390 s | 0.781 s | -9.58 | -17.87 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 3](pattern-child-3.wav) | 3.358 s | 0.749 s | -9.27 | -17.91 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 4](pattern-child-4.wav) | 3.387 s | 0.779 s | -9.51 | -17.92 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 5](pattern-child-5.wav) | 3.355 s | 0.747 s | -9.58 | -17.94 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 6](pattern-child-6.wav) | 3.353 s | 0.744 s | -9.55 | -18.01 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 7](pattern-child-7.wav) | 3.353 s | 0.744 s | -9.62 | -18.01 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Rhythm Branch 8](pattern-child-8.wav) | 3.339 s | 0.731 s | -9.77 | -18.00 | Listen for inherited notes, accents, slides and rhythm. Check that the pulse stays steady while the melodic and rhythmic genes change. |
| [Evolve Habitat](evolve-habitat.wav) | 5.911 s | 0.693 s | -9.54 | -19.33 | Sixteen parameter locks morph Tar Pit into Apex Predator. Listen for a continuous change in tone and a clean halfway switch in the discrete genes. |

Native CLI: `--preset FILE.natura --offline --bars 1 --out FILE.wav` or `--project FILE.naturaproj --offline --bars 1 --out FILE.wav`. Original seeded crossover and mutation are checked in C++ before rendering. No post-render normalization is used; saved selection trims are part of each patch.
