# Soft Voltage

An original 48-bar Natura Synth study at 124 BPM with 53% swing. The pitched voices sit 46 cents above standard tuning. Preserve the tuning when recording individual layers.

## Play it

Unzip this pack first. In Natura, power on and open Save & files. Use Import preset, project or backup to load one document. Save As adds a copy to the library. Back up your current edits first.

- Each file in presets/ is an instrument with a four-bar demo. Check Load with pattern in the browser if you want to bring the phrase along. Start with 06-throat and 07-flare on F2. Sweep the modulation wheel to brighten the sound.
- Each file in projects/ contains one instrument and its entire 48-bar part. The opening silence on the drums is intentional. For example, the kick enters at bar 11. To hear each part right away, use the presets.
- The ZIP contains independent layers. Open one at a time in Natura. To rebuild the mix, export the whole song from each project at 48 kHz and line up every export at sample zero, including any opening rests. Leave the stereo channels as recorded, turn off normalization, and apply the fader gains below.
- For a tiled performance, start all nine pictures at bar 1. Leave the spacing in the final bar for the tails. The printed stems already include the fader gains and sum at unity.

## Mix sheet

Use 48 kHz, 24-bit stereo, Ultra 8x. The native renderer command is `build/native/natura-render --project projects/06-throat.naturaproj --offline --quality ultra --sr 48000 --out throat.wav`. Each raw export lasts 4,483,419 frames, including the tail. Gained WAV stems are rounded to signed 24-bit PCM before summing. There is no master compression, widening, extra reverb or sampling. The mix measures −14.6 LUFS integrated and −1.4 dBTP.

| Part | Gain (dB) | Stem peak (dBFS) |
| --- | ---: | ---: |
| 01-kiln | -0.210 | -8.22 |
| 02-undertow | -1.728 | -7.20 |
| 03-mica | -4.652 | -13.78 |
| 04-palm | -7.790 | -12.85 |
| 05-husk | -5.406 | -15.73 |
| 06-throat | +0.138 | -5.17 |
| 07-flare | +3.116 | -5.39 |
| 08-estuary | +9.096 | -12.57 |
| 09-silt | -6.978 | -14.78 |

The separate Voices print sums Undertow, Throat, Flare and Estuary at the same levels. The verification report lists the SHA-256 values of the raw native and WebAssembly exports before mixing. Both engines returned the same bytes on all 18 documents. The four-bar preset demos use a fresh start, so the oscillators and effect tails can differ from the middle of a full song.

## Listening map

- 0:00–0:19. Listen for the gap between the low swell and the reed, then the first brass answer around 0:08.
- 0:19–0:46. Check that the kick and bass remain distinct when the hats come in.
- 0:46–0:54. Follow the space between notes as the drums drop out.
- 0:54–1:17. Listen for the lower voice under the backbeat, especially around 1:06.
- 1:17–1:33. The air and wood parts take over as the other sounds leave.
