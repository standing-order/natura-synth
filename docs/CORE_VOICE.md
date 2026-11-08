# Core voice engineering measurements

Milestone 1, Embryo 0.1.0. Tests run at 48 kHz High (4x) unless stated. All DSP, note scheduling, glide and patch data are portable C++20 in engine/. The UI exposes 57 generated parameters through EngineBridge. It does not calculate sound or musical events.

## Sound checks

| Measurement | Result | Required limit |
| --- | --- | --- |
| Saw aliases near 1 / 4 / 8 kHz, High | -121.98 / -108.13 / -110.62 dB re fundamental | -70 / -55 / -40 dB |
| Narrow pulse aliases, High | -113.62 / -99.77 / -105.04 dB | Same |
| Saw aliases, Ultra | -149.15 / -140.34 / -135.41 dB | Better than High |
| Narrow pulse aliases, Ultra | -143.70 / -135.80 / -125.64 dB | Better than High |
| Hard sync / FM index 2 aliases near 1 kHz, High | -116.65 / -73.89 dB | At most -50 dB |
| Pitch C0–C8, worst error | 0.0028 cent | Within 0.5 cent |
| Self-oscillation, octave checkpoints C1–C6 | Worst 0.681 cent | Within 5 cents |
| Small-signal LP24 response error | Below 0.000006 dB | Within 0.5 dB |
| All four resonant pole mixes, maximum error | 0.05260 dB | Within 0.5 dB |
| Default bass compensation, 50 Hz, Emphasis 0 to 8 | Worst loss 1.887 dB across cutoffs 200/500/1600 Hz | No more than 3 dB |
| ADSR timing, Analog / Linear / Snappy, four rates | Within 5% | Within 5% |
| Note/release, patch change, cutoff step sweep, 8 kHz high-pass peak | -75.03 / -64.58 / -75.03 dBFS | Below -50 dBFS |
| Random audio-rate ladder modulation, 60 seconds at each supported rate | Finite, pre-limiter peak 3.2 (+10.1 dBFS), maximum DC 0.00001476 | Below +12 dBFS and DC below -40 dBFS |
| Native/WASM parity | 64/64 bit-identical, maximum sample difference 0 | Null below -90 dB |

Alias tests use 65,536-point Blackman–Harris FFTs. Coherent bins produce 999.756, 4001.22 and 8003.17 Hz; they avoid harmonic/alias collisions from commensurate exact frequencies. Harmonic main lobes are excluded. All six waveform detents pass. Ultra comparisons below the approximately -145 dB numerical floor are not used as evidence of further improvement.

The click check uses a low triangle fixture for complete note, patch and full-range 10 ms cutoff-step transitions. Its fourth-order Butterworth 8 kHz high-pass retains the real waveform harmonics, making the reported peak conservative. Voice stealing, pattern and FX transitions are not implemented in this milestone and are not claimed as tested.

## Safety and timing

- No allocations after prepare, including note, parameter, patch and rendering operations.
- Fixed 16 MiB WASM memory, growth disabled; no per-quantum objects or postMessage in the worklet process method.
- Absolute sample-offset events; bit-identical across blocks 1, 17, 64, 128, 512 and 4096 at 44.1/48/96/192 kHz.
- Fixed queue rejects malformed or overflow input, reports it and recovers through All notes off.
- Parameter smoothing, continuous drive/limiter blends, and adjacent ladder-mode morphs avoid switch branch jumps. Patches crossfade over 10 ms using preallocated voice snapshots.
- Note retriggers begin from the current envelope level. Legato-only glide tests held notes rather than lingering release tails.

## Scope and remaining verification

These eight basic patches are engineering fixtures, without effects or normalization. Factory loudness matching, the versioned preset format and category fitness arrive in Milestone 8. The live app uses High; Ultra is available to the render CLI and parity suite. User quality settings, MIDI, polyphony, DNA, feedback and external audio are Milestone 2 work.

On this Apple M3, the final 60-second High benchmark used 1.14472 CPU seconds (1.90787% of one core); wall time was 1.1477 seconds. Warmed Chromium WASM rendered 60 seconds in 1.20391 wall seconds (2.00652% wall/audio ratio), with fixed 16 MiB memory. The WASM figure is an offline elapsed-time proxy, not a real-time callback CPU or underrun measurement.

Apple M1 reference CPU, physical audio-device listening and Windows remain unverified. M3 measurements do not establish the M1 performance requirement. The full polyphonic ten-minute soak is Milestone 2; this milestone's 60-second modulation test is a DSP stability test, not a hardware underrun test.

Run the native suite for detailed measurement output. Parity writes renders/m1/parity.json. Generate the reproducible eight-WAV set and HTML listening page with node tools/generate-core-renders.mjs; published metrics contain SHA-256 hashes.

## Reproducible performance follow-up

The owner confirmed that no M1 is available and asked to keep that check open. The silent /benchmark.html page now runs the fixed C++ bank through EngineBridge in a worker. Reports include the engine hash, version, browser, optional hardware label, raw trial times and medians. Cancel terminates the worker; Download report saves the displayed JSON. It never opens an audio device.

An installed-Chrome run on this Apple M3 used three trials per patch, 10 audio seconds of warm-up and 60 measured audio seconds at 48 kHz High. Native process-CPU medians range from 1.976% to 2.063% across the eight patches. Browser worker elapsed/audio medians range from 2.048% to 2.165%. These broader warmed measurements use a different method from the single-case historical figure above; they do not establish an engine speed change or the M1 target. Raw evidence: [M3 benchmark report](measurements/m1-m3-2026-11-08.json).

Profile-driven candidate optimizations failed to show a reliable gain in alternating comparisons and were removed. The DSP source, 43,359-byte WASM engine and all eight listening renders remain identical. M1 reference performance, physical-device behavior and Windows stay unverified.
