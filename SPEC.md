# Natura Synth: Product Spec

Spec version: 2026-11-07. Owner: DJ Natural Selection.

This file is the single source of truth for building Natura Synth. Build Phase 1 only (sections 1 to 12). Do not start section 13 until the owner writes "Start Phase 2".

## 1. Mission, phases and product

You are the lead engineer, DSP designer and UI developer for **Natura Synth**, a virtual-analog synthesizer by **DJ Natural Selection**. Build it in two phases:

- **Phase 1 (sections 1 to 12):** a fully featured standalone synth with a built-in step sequencer, running in the browser. It must be complete enough that a producer can write, perform and record a track with it alone.
- **Phase 2 (section 13):** the commercial plugin. It reuses the Phase 1 engine unchanged and the Phase 1 UI where possible. Do not start it until the user says "Start Phase 2".

Every Phase 1 decision must keep Phase 2 cheap. Anything that affects sound lives in portable C++.

**Pitch:** A warm, heavy 1970s-style analog synth with a step sequencer built in. Its panel reads in signal-flow order, and an evolution engine breeds new sounds and patterns from the ones you love.

**Tagline:** Survival of the Fattest.

### What "sounds awesome" means here

- **Bass with real weight.** Low end stays full as resonance rises (ladder filter with bass compensation, overdriven mixer).
- **Leads that cut.** Hard sync, cross-modulation, glide and drive that snarls without fizz.
- **Pads that breathe.** Per-voice drift and mismatch, slow analog-shaped envelopes, ensemble chorus and spring reverb.
- **Grooves that feel alive.** A rock-solid sample-accurate clock, real swing, slides, accents, ratchets and per-step parameter changes.
- **No digital artifacts.** No audible aliasing, zipper noise, clicks, timing jitter, dropouts or harsh clipping.

### Non-negotiables, in priority order

When two of these conflict, the higher one wins.

1. **Stability and sound quality.** No audio dropouts, glitches or crashes.
2. **Clarity.** Every control is labeled, grouped by signal flow, and readable at 100% scale on a 13-inch laptop.
3. **Real-time safety.** Follow the rules in section 2 without exception.
4. **Phase 2 portability.** Never put sound-affecting logic in TypeScript.
5. **Feature breadth.** Cut a feature before you compromise 1 to 4.
6. **Originality.** The look evokes 1970s American monosynth and modular design: walnut end cheeks, black panel, cream legends, big knurled knobs, amber pilot lamp. It must not copy any manufacturer's name, logo, wordmark, panel layout or knob design. Never write "Moog", "Minimoog" or any other synth maker's trademark in code, UI, presets, docs or metadata.

### Product facts

| Field | Phase 1: dial-in app | Phase 2: sellable plugin |
| --- | --- | --- |
| Product name | Natura Synth | Natura Synth |
| Panel name | NATURA | NATURA |
| Vendor | DJ Natural Selection | DJ Natural Selection |
| Version | 0.x previews, code name "Embryo" | 1.0.0, code name "Origin" |
| Runs on | Current Chrome and Edge on macOS, Windows, Linux and ChromeOS; Firefox supported; Safari best effort (no MIDI) | macOS 12 or later (Universal), Windows 10 and 11 (x64) |
| Delivered as | A private web app, installable as a PWA that works offline | VST3, AU (v2), CLAP and a desktop Standalone app |
| Bundle and CLAP ID | n/a | com.djnaturalselection.naturasynth |
| Manufacturer and plugin codes | n/a | DjNs, NtrS |
| Sold? | No: private testing only | Yes |

## 2. Stack, architecture and real-time rules

The engine is portable C++. It compiles to WebAssembly for Phase 1 and natively for tests, the render tool and Phase 2. The browser app is a thin shell around it: UI, storage, files and device I/O.

### 2.1 The portability rule

Anything that affects sound or musical data lives in `engine/` as C++20. That covers DSP, voices, modulation, arp, sequencer, transport and clock, preset and project parsing and migration, and the Mutate, Breed and Evolve logic. TypeScript never computes audio, timing or patch data. The UI talks to the engine only through one `EngineBridge` interface (section 2.4), so Phase 2 can swap the browser plumbing for JUCE without touching the UI or the engine.

### 2.2 Stack

- **Engine:** C++20 with no JUCE and no browser APIs. It is built two ways from one CMake project:
  - natively, for Catch2 tests, benchmarks, `natura-render` and Phase 2;
  - with Emscripten to WebAssembly with SIMD (`-msimd128`).
- **Floating point:** no fast-math in either build, so native and WASM output match (section 11).
- **Audio host:** an AudioWorklet runs the WASM engine. Use Emscripten's Wasm Audio Worklets or a hand-written `AudioWorkletProcessor` that instantiates the module, and record the choice in `DECISIONS.md`. Create the `AudioContext` with `latencyHint: "interactive"` at the device's sample rate.
- **Engine to UI messaging:** lock-free ring buffers on a `SharedArrayBuffer` carry parameter changes, MIDI events, transport commands, meters, scope data, voice LEDs and the sequencer playhead. This needs cross-origin isolation (COOP `same-origin` and COEP `require-corp` headers). If the page is not isolated, fall back to `MessagePort` and show a warning.
- **MIDI:** the Web MIDI API, for notes, CC, MPE, clock in and out, and Start, Stop and Continue. Timestamp incoming events and schedule them sample-accurately into the next render quanta.
- **UI:** TypeScript, Vite and Svelte 5. Draw controls as SVG. The scope, meters, LEDs, modulation rings and playhead update imperatively on `requestAnimationFrame` from the ring buffers, never through framework state.
- **Storage:** IndexedDB for the user library and settings. Import and export `.natura` and `.naturaproj` files. Where the File System Access API exists (Chrome, Edge), offer "Save to folder". Call `navigator.storage.persist()` and remind users to back up.
- **Audio files:** WAV recording and export, encoded in a Web Worker.
- **Offline renders:** a second WASM engine instance in a Web Worker, for loop export and Natural Selection fitness checks (section 7). It runs faster than real time.
- **App shell:** an installable PWA with a service worker, so it works offline after the first visit.
- **Hosting:** a static build on Cloudflare Pages, Netlify or Vercel with the COOP and COEP headers set. Every milestone gets a private preview deploy behind a password or an unlisted URL.
- **Tests:** Catch2 (engine, native), Vitest (TypeScript), Playwright (Chromium, Firefox and WebKit end-to-end tests and screenshots), and a WASM-versus-native parity test.
- **CI:** GitHub Actions on Linux for the native engine, the WASM build, web tests and preview deploys. Phase 2 adds macOS and Windows runners.
- **Dependencies:** permissive licences only (MIT, BSD, ISC, zlib, Boost, CC0, and SIL OFL for fonts). No GPL or LGPL code. Every new dependency gets an entry in `DECISIONS.md` and `THIRD_PARTY.md`.

### 2.3 Repo layout

```
natura-synth/
  AGENTS.md  SPEC.md  DECISIONS.md  PROGRESS.md  THIRD_PARTY.md
  CMakeLists.txt            native and WASM builds of the engine
  params/parameters.json    single source of truth for every parameter
  engine/                   portable C++20 (no JUCE, no browser APIs)
    dsp/                    oscillators, mixer, filters, envelopes, fx
    voice/                  voices, allocation, DNA
    mod/                    LFOs, matrix, macros
    seq/                    transport, clock, arp, sequencer, song chain
    patch/                  preset and project JSON, migrations
    selection/              Mutate, Breed, Evolve, fitness scoring
  engine-wasm/              Emscripten bindings and the AudioWorklet processor
  web/                      Vite + Svelte 5 + TypeScript app
    src/bridge/             EngineBridge interface + WebEngineBridge
    src/ui/                 panel, deck, sequencer, transport, components
    src/audio/              AudioContext, ring buffers, Web MIDI, recording
    src/store/              IndexedDB library, file import and export
    public/                 fonts, icons, manifest, factory presets
  tools/
    natura-render/          native CLI: preset or project + MIDI -> WAV
    gen-params/             parameters.json -> C++ header, TS module, docs table
    gen-tokens/             brand/tokens.json -> CSS variables, TS (and C++ in Phase 2)
  tests/                    engine/, web/, e2e/, midi/, fixtures/
  brand/   docs/   renders/ (git-ignored)
  plugin/                   empty until Phase 2
```

### 2.4 EngineBridge

One TypeScript interface covers everything the UI needs: set a parameter, begin and end a gesture, send a note, run transport commands, edit patterns, load and save patches, subscribe to meters, scope, voices and the playhead, and run Natural Selection jobs. Phase 1 implements it as `WebEngineBridge` (AudioWorklet plus workers). Phase 2 adds `JuceEngineBridge` (JUCE WebView native functions and events). The UI must not know which one it has.

### 2.5 Parameters

- Define every parameter exactly once in `params/parameters.json`. Each entry has a stable string ID, full name, short name (8 characters or fewer), range, skew, default, unit, display format, automatable flag, smoothing time, and mutation rules (section 7).
- `tools/gen-params` generates the C++ header, the TypeScript module and the docs reference. Nothing hard-codes a range.
- IDs are permanent once the first preview ships to testers. Any change needs a versioned migration and a test fixture.
- Smooth parameters per sample over 5 to 20 ms, chosen per parameter. Cutoff, pitch and amplitude must never step audibly.

### 2.6 Real-time rules

- **No allocation after start.** The engine preallocates every voice, buffer and delay line at start-up for the maximum sample rate. In WASM, size the heap up front and never grow memory while audio runs.
- **Nothing that blocks or collects garbage on the audio path.** No locks, logging, exceptions or system calls in the render callback. The worklet's `process()` reuses typed arrays, creates no JS objects, and never calls `postMessage` per quantum.
- **Clicks:** preset and pattern changes are prepared off the audio thread, swapped in atomically, and crossfaded over 10 ms.
- **Numeric safety:** flush denormals and guard every feedback path against NaN.
- **Sample-accurate timing:** the clock, sequencer and arp run inside the engine on the audio thread. Never use JS timers for musical timing.
- **Sample rates and blocks:** support 44.1 to 192 kHz. Natively, support any block size from 1 to 4096; the worklet uses 128-frame quanta.
- **Determinism:** the same state, seed and MIDI render bit-identical audio natively. Seed all drift and noise from the saved state.

### 2.7 Performance targets (current Chrome, Apple M1, 48 kHz, High quality)

| Case | Target |
| --- | --- |
| One voice, three oscillators, 4x filter oversampling | 2% or less of one core |
| Eight-voice poly patch, full FX rack, sequencer running | 20% or less of one core |
| 10-minute soak test of that patch | Zero audio underruns |
| UI main thread while playing | 60 fps, 5% or less of one core when idle |
| Low-end check: a 2020 Intel Core i5 laptop in Eco quality | 8 voices with FX, zero underruns |

Show the measured output latency (`baseLatency` plus `outputLatency`) and the engine's CPU load in Settings.

### 2.8 State

A project (`.naturaproj`) is versioned JSON. It holds every parameter, mod matrix, all patterns, the song chain, tempo, swing, tuning, macro labels and MIDI mappings. Phase 2 stores exactly this JSON as the plugin state, so a project made in the browser opens in the plugin.

## 3. Sound engine

The engine models a classic three-oscillator analog monosynth: oscillators into a saturating mixer, then a transistor ladder filter, then a VCA. It is extended with polyphony, a second filter and per-voice analog variance. Every nonlinear stage is oversampled, and every waveform is band-limited.

### Signal flow, per voice

```
OSC 1 --+
OSC 2 --+                                   +--> FILTER 2 (series or parallel, optional)
OSC 3 --+--> MIXER (saturating sum) --> LADDER FILTER --> VCA --> voice pan
NOISE --+          ^                                    |
FEEDBACK / EXT IN -+------------ feedback tap ----------+

voices summed --> MASTER DRIVE --> FX RACK --> MASTER VOLUME --> safety limiter + DC blocker --> stereo out
```

### 3.1 Oscillators (three)

- **Range:** a stepped switch with footage labels: 32', 16', 8', 4', 2'. OSC 3 adds an LO position, which turns it into a low-frequency modulation source (0.1 to 30 Hz).
- **Shape:** one continuous knob with six labeled detents: Triangle, Tri-Saw, Saw, Square, Wide Pulse (30%) and Narrow Pulse (10%). It morphs smoothly between neighboring detents.
- **Pulse width:** 5% to 95%, active when Shape is in the pulse region. PWM comes from the mod matrix.
- **Frequency:** OSC 2 and OSC 3 have ±7 semitones, with soft detents at 0, ±5 and ±7. Shift-drag gives fine control, and a right-click option snaps to semitones. OSC 1 follows Master Tune.
- **Sync:** a switch that hard-syncs OSC 2 to OSC 1.
- **FM:** an OSC 1 knob for linear through-zero FM from OSC 3.
- **KBD:** an OSC 3 switch. When off, OSC 3 ignores the keyboard and works as a drone or a modulation source.
- **Band-limiting:** saw and pulse edges use polyBLEP of 4th order or higher, and triangle corners use polyBLAMP. Run the oscillator section 2x oversampled whenever sync or FM is active. Measured targets are in section 11.
- **Analog behavior:** oscillators free-run by default (phase is not reset on note-on), with a Voice-tab option to reset. Add a slight waveform asymmetry and an optional saw curvature (capacitor droop). Scale both by DNA.

### 3.2 Mixer

- **Five channels:** OSC 1, OSC 2, OSC 3, NOISE (White or Pink switch) and FEEDBACK / EXT. Each has a 0 to 10 level knob and an on/off rocker.
- **Saturation:** the summing stage models a transistor or op-amp stage that soft-clips. Levels up to about 4 stay clean. Past 5, harmonics and gentle compression build up, which is the classic trick of overdriving the mixer for fatter tones. Use a smooth, slightly asymmetric curve, 4x oversampled.
- **Feedback:** routes the voice's post-filter signal back into the mixer through a one-sample delay with its own gain and saturation. It adds growl and thickness and must stay stable at maximum.
- **External input:** a switch replaces feedback with the computer's audio input (microphone or line in, summed to mono) once the browser grants permission. In Phase 2 it also takes the plugin's sidechain input. This lets users run drums or vocals through the filter.

### 3.3 Ladder filter, the heart of the sound

- **Model:** a four-pole transistor ladder lowpass at 24 dB per octave. Use a zero-delay-feedback topology with a nonlinearity in every stage and in the feedback path. Solve it implicitly (Newton-Raphson, 1 to 3 iterations) or with a proven equivalent. It must be stable at every setting and sample rate.
- **Oversampling:** 2x, 4x or 8x through low-latency polyphase IIR halfband filters, set by the Quality setting: Eco = 2x, High = 4x (default), Ultra = 8x. Offline renders default to Ultra.
- **Cutoff:** 20 Hz to 20 kHz on a log scale, displayed in Hz or kHz. Cutoff modulation must work at audio rate (for example OSC 3 into cutoff for growls).
- **Emphasis:** resonance on a 0 to 10 scale. Self-oscillation starts at about 8.5 and gives a clean, near-sine tone.
- **Contour amount:** bipolar filter envelope depth.
- **Key track:** a switch for Off, 1/3, 2/3 or Full, plus a continuous destination in the mod matrix. At Full, self-oscillation must track the keyboard within ±5 cents from C1 to C6.
- **Drive:** input level into the ladder, 0 to 10.
- **Bass comp:** restores the low-end gain the ladder loses as resonance rises. 0 to 100%, default 50%. This is a big part of the "fat" sound.
- **Mode:** LP24, LP12, BP and HP, made by mixing the ladder's pole outputs.
- **Tuning:** prewarp and compensate so the displayed cutoff matches the measured response (section 11).

### 3.4 Filter 2

A 12 dB per octave state-variable filter (LP, BP, HP, Notch) with Cutoff, Resonance, Key track and Routing (Off, Series after the ladder, or Parallel with it). It lives in the Voice tab so the main panel stays classic and uncluttered. It defaults to Off.

### 3.5 Envelopes (contours)

- **Filter Contour and Loudness Contour:** ADSR each. Attack runs from 0.5 ms to 10 s, Decay and Release from 1 ms to 20 s, all with a log taper.
- **Curves:** shaped like analog RC circuits. Attack charges toward an overshoot target of about 1.3 and stops at 1.0, which gives the punchy analog attack. Decay and Release are exponential. A Voice-tab Curve option offers Analog (default), Linear and Snappy.
- **R = D switch:** a panel switch that ties Release to Decay, for classic behavior and one-knob plucks.
- **Velocity:** 0 to 100% sensitivity per envelope.
- **Retrigger:** Multi or Legato, set in the Voice tab.
- **Resolution:** envelopes run per sample. The amp envelope never starts from a discontinuity; the minimum ramp is 0.3 ms, so attacks are fast but click-free.
- **Mod Env:** a third envelope (ADSR with a loop option), available in the mod matrix.

### 3.6 Amplifier and output

- Each voice's VCA has a subtle saturation at high levels.
- The voice sum goes to Master Drive (a 2x oversampled transistor stage), then the FX rack, Master Volume, a safety soft-clip limiter (ceiling −0.3 dBFS, can be turned off) and a DC blocker.
- The output is stereo. Poly and unison voices spread across the stereo field with a Spread control.

### 3.7 Voices and DNA

- **Voice modes:** Mono, Legato, Poly (1 to 16 voices, default 8) and Unison (1 to 8 stacked voices per note). Unison can combine with Poly up to 32 total voices.
- **Note priority** in Mono and Legato: Last (default), Low (labeled "Vintage") or High.
- **Glide:** 0 to 10 s, Constant Time or Constant Rate, an optional Legato-only switch, and an exponential (analog) curve.
- **Unison:** Detune (0 to 50 cents, nonlinear spread), Stereo Spread, voice count, and random start phase.
- **Voice stealing:** take the oldest released voice first, then the quietest. Fade the stolen voice over 2 to 5 ms.
- **DNA (0 to 100%, default 35%):** one knob for global analog variance. It scales per-voice oscillator tuning offsets, slow pitch drift (a random walk of about ±3 cents at 50%), filter cutoff offset, envelope time variance and VCA gain variance. At 0% the synth is digitally perfect. Each voice has stable "genes" seeded by its voice index, so voice 3 always sounds like voice 3, like a polysynth with slightly mismatched voice cards.
- **Master tune:** ±100 cents. The reference pitch for A4 is set in Settings (415 to 466 Hz, default 440).

## 4. Modulation and performance

Classic modulation sits on the front panel and takes one click. Deep modulation lives in the Deck and works by drag and drop.

### 4.1 Controllers section (far left of the panel)

- **Tune:** master tune, ±100 cents.
- **Glide:** glide time.
- **Mod Mix:** blends OSC 3 and Noise as the classic modulation source.
- **Osc Mod and Filter Mod switches:** send that source to oscillator pitch (vibrato) and to cutoff. The mod wheel sets the depth.
- **Bend range:** separate up and down ranges, 0 to 24 semitones, shown as small knobs.

### 4.2 LFOs (two)

- **Shapes:** Sine, Triangle, Saw Up, Saw Down, Square, Sample and Hold, Smooth Random.
- **Rate:** 0.01 to 50 Hz free-running, or tempo-synced from 1/64 to 8 bars, including dotted and triplet values.
- **Options:** Fade-in (0 to 10 s), Phase, Unipolar or Bipolar, and a trigger mode: Free, Key (restart per note) or Global (one LFO shared by all voices).

### 4.3 Mod matrix (16 slots)

- **Each slot:** Source, Destination, Amount (bipolar), Via (a second source that scales the amount) and Curve (Linear, Exponential, Logarithmic, Stepped).
- **Sources:** LFO 1, LFO 2, OSC 3 (audio rate), Noise, Filter Env, Amp Env, Mod Env, Velocity, Release Velocity, Note (key track), Mod Wheel, Pitch Bend, Channel Aftertouch, Poly Pressure and MPE Pressure, MPE Slide (CC74), Macros 1 to 4, Sequencer Mod Lane, Random per Note, Voice Index, Unison Spread and Constant.
- **Destinations:** every continuous sound parameter, including oscillator pitch, shape, pulse width, levels and FM, cutoff, emphasis, drive, bass comp, Filter 2, envelope times, LFO rate and depth, pan, amp, glide and FX parameters.
- **Rates:** audio-rate sources (OSC 3, Noise) modulate pitch, cutoff and FM every sample. Other modulation may run on a 16-sample control rate with linear interpolation, provided tests show no stepping.
- **UI:** every source has a small jack icon. Drag a jack onto any knob to create a slot. Modulated knobs show a moss-green arc for the range and a moving dot for the live value. Right-click any knob for "Modulate with…".

### 4.4 Macros

Four macro knobs in the top bar, each with up to 8 targets and its own range per target. Presets store the macro labels (for example GROWL, SPACE, BITE, MOTION) so every factory preset has four useful performance controls.

### 4.5 MIDI, MPE and expression

- **MPE:** full support through Web MIDI (Chrome, Edge and Firefox), using the lower zone by default, with a configurable per-note bend range (default 48 semitones). Poly aftertouch works too.
- **CLAP (Phase 2):** per-note modulation and note expressions where the format allows.
- **MIDI learn:** right-click any control, choose MIDI Learn, then set its range. Mappings are global by default, with an option to save them per preset.
- **Also:** sustain pedal; velocity curves (Soft, Linear, Hard, Fixed); and a default CC map documented in the manual.

### 4.6 Arpeggiator and chord memory

- **Arp modes:** Up, Down, Up/Down, As Played, Random and Chord. 1 to 4 octaves, Rate synced to the transport, Gate, Swing (follows the global swing by default), and Latch.
- **Chord memory:** hold a chord, press Capture, then play it from one key. Up to 6 notes.
- **With the sequencer:** the step sequencer has its own section (section 5). When both are on, the sequencer's notes feed the arp.

### 4.7 Tuning

- Import Scala `.scl` and `.kbm` files.
- Act as an MTS-ESP client (record the library's licence in `THIRD_PARTY.md`).
- Set the A4 reference pitch, and let Tune reset to 12-TET with one click.

## 5. Step sequencer and transport

Natura has its own clock and a deep step sequencer, so it is a complete instrument with no DAW: press Play and it grooves. Think classic analog step sequencer crossed with a modern groovebox. The clock and sequencer run inside the C++ engine on the audio thread, sample-accurate, so Phase 2 inherits them unchanged.

### 5.1 Transport and clock

- **Controls:** Play, Stop, Record (live recording into the sequencer), Tempo (20 to 300 BPM in 0.1 steps), Tap Tempo, and Swing (50% to 75%, applied to 16ths or 8ths).
- **Time signatures:** 4/4, 3/4, 5/4, 6/8 and 7/8.
- **Metronome:** on/off, level, and a one-bar count-in for recording.
- **MIDI clock:** send and receive MIDI clock and Start, Stop and Continue through Web MIDI, so Natura can lead or follow drum machines and other gear. Receive Song Position Pointer. When following external clock, smooth the incoming tempo so timing stays steady.
- **Phase 2:** the plugin follows the host transport by default, with the internal clock as an option.

### 5.2 Patterns

- **Slots and length:** 16 pattern slots per project. Each pattern has 1 to 64 steps, shown as four pages of 16.
- **Step length:** 1/32, 1/16 (default), 1/8, 1/4, or triplet values, with an optional swing override per pattern.
- **Mono or Poly pattern:** Mono plays one note per step and follows the voice mode (the classic). Poly allows up to 4 notes per step for chords.
- **Per-step settings:**
  - On/Off, Note and octave, Velocity
  - Gate (0 to 100%, or Tie)
  - Slide (glides into the next note)
  - Accent (raises velocity and filter contour by the global Accent amount)
  - Ratchet (1 to 4 repeats)
  - Probability (0 to 100%)
  - Condition (play on loop 1 of 2, 2 of 2, 1 of 4 and so on, or Fill and Not Fill)
  - Micro-timing (±50% of a step)
- **Parameter locks:** any automatable parameter can take its own value on any step. Hold a step and turn a knob to lock it. A pattern can lock up to 8 parameters. Locked steps show a moss dot.
- **Mod lanes:** two lanes per pattern, one value per step, stepped or smoothed. They are mod-matrix sources (Seq Lane 1 and 2).
- **Polymeter:** the note lane and each mod lane can have their own length, so patterns evolve over many bars.
- **Play direction:** Forward, Reverse, Ping-Pong, Random or Brownian (a random walk).
- **Keyboard transpose:** play a key to transpose the running pattern, with a Latch option.
- **Scale and root:** entered and generated notes snap to the chosen scale: Chromatic, Major, Minor, Dorian, Phrygian, Mixolydian, Harmonic Minor, Major and Minor Pentatonic, or Blues.

### 5.3 Entering and editing steps

- **Step entry:** click steps on the grid. Select a step and play a note (MIDI keyboard, on-screen keys or the computer keyboard) to set its pitch. Shift-click selects several steps.
- **Live record:** Record plus Play records notes, velocity, gate and knob moves (as parameter locks). Quantize from 0 to 100%.
- **Tools:** copy and paste steps, pages and patterns; Clear; Shift left and right; Reverse; Double length; Randomize (scale-aware, with an Amount control). Undo and Redo are shared with the synth.
- **Natural Selection for patterns:**
  - Mutate Pattern varies notes, rhythm, accents and slides within the scale. Gene locks protect Notes, Rhythm, Accents and Slides, and Parameter Locks.
  - Breed Patterns crosses two patterns into a litter of 8 children, using the same grid as sound breeding (section 7).

### 5.4 Song mode and live play

- **Chain:** arrange up to 64 entries. Each entry has a pattern, a repeat count (1 to 16) and a transpose. The chain can loop.
- **Pattern switching:** click a pattern pad during playback to queue it. The pad blinks until the switch, which happens at the end of the current pattern by default. Bar, beat or immediate switching are options.
- **Fill:** hold FILL to play steps that have the Fill condition.

### 5.5 Capture and export

Phase 1 has no DAW, so recording is built in:

- **Record Audio:** records the master output to a 24-bit WAV at the device's sample rate until stopped. A timer shows the length.
- **Export Loop:** renders N bars of the current pattern or the whole song offline, faster than real time, in Ultra quality, including effect tails. Uses the worker engine.
- **MIDI files:** export a pattern or the song as a Standard MIDI File, and import a MIDI file into a pattern (first track, quantized to steps).
- **Projects:** a `.naturaproj` file saves the sound, all patterns, the chain, tempo, swing and settings together.

The sequencer UI is specified in section 8, and its timing tests are in section 11.

## 6. Effects rack

Seven vintage-voiced effects run in a reorderable chain after the voices. Each module has an on/off switch, Mix, and no more than six knobs, so the FX tab stays readable.

Default order: Drive, Ensemble, Phaser, Delay, Reverb, EQ, Comp. The first five can be dragged into any order. EQ and Comp stay fixed at the end.

| Module | Modes | Controls | Notes |
| --- | --- | --- | --- |
| Drive | Tube, Transistor, Tape, Fuzz | Drive, Tone, Mix, Output | 4x oversampled; output is auto-gain-compensated |
| Ensemble | Chorus I, Chorus II, Strings (3-phase BBD) | Rate, Depth, Width, Mix | Bucket-brigade (BBD) character with gentle clock noise; the Strings mode is the lush classic string-machine shimmer |
| Phaser | 4, 8 or 12 stages | Rate (or synced), Depth, Feedback, Spread, Mix | Stereo quadrature option |
| Delay | Tape, BBD, Digital | Time (ms or synced), Feedback, Ping-Pong, HP/LP in the loop, Ducking, Mix | Tape mode adds wow, flutter and saturation that darkens each repeat. Feedback above 100% self-oscillates safely through a limiter in the loop. |
| Reverb | Spring, Plate, Hall | Size or Tension, Decay, Pre-delay, Damping, Width, Mix | Spring is the signature: a dispersive allpass model with the drip chirp, 2 or 3 springs, and a "kick" crash on hard transients. Hall uses an 8 to 16 line FDN. |
| EQ | Fixed | Low shelf, Mid peak (freq and gain), High shelf, HP, LP | Gentle analog-style curves |
| Comp | Glue | Threshold, Ratio, Attack, Release, Makeup | Feeds the final safety limiter |

Requirements for every module:

- Enabling, disabling or reordering a module crossfades over 10 ms, so it never clicks.
- Delay and reverb tails keep ringing after notes stop and when a module is bypassed mid-tail (bypass fades the input, not the tail).
- One FX Bypass button in the FX tab header bypasses the whole rack.
- Synced times follow tempo changes smoothly without pitch jumps (Tape mode may pitch-bend, which is authentic).

## 7. Presets, projects and the Natural Selection engine

The Natural Selection engine is the feature that sets Natura apart and fits the artist's name. The synth breeds and mutates sounds and patterns, and the user is the selection pressure who keeps the fittest. Build it as a real interactive genetic algorithm, not a random-patch button. Its logic lives in `engine/selection/` (C++), so Phase 2 reuses it.

### 7.1 Files and storage

- **Preset (`.natura`):** one sound as UTF-8 JSON with a `schemaVersion`. It holds name, author, category, tags, description, macro labels, parameters (real values with units, keyed by stable ID), mod matrix, tuning, rating, `parentIds` (lineage), `createdAt`, and an optional demo pattern.
- **Project (`.naturaproj`):** one sound plus all 16 patterns, the song chain, tempo, swing, time signature and MIDI mappings.
- **Migration:** a migration function for every schema version, each with a test fixture.
- **Phase 1 storage:** factory presets ship as read-only JSON inside the app. The user library lives in IndexedDB. Import and Export buttons handle files, and dragging a `.natura` or `.naturaproj` onto the window loads it. "Back up library" exports everything as one zip. A banner reminds users once a week that browser storage can be cleared.
- **Phase 2 storage:** the same JSON files on disk in `Documents/DJ Natural Selection/Natura Synth/`. Expansion packs are called Specimen Packs.

### 7.2 Top bar and browser

- **Top bar:** an LCD showing the preset name (click it to open the browser), previous and next arrows, Save, Save As, A/B compare, Init, and Undo and Redo (50 steps, including Mutate and Breed).
- **Browser:** opens in the Deck area. It has search, category chips, tag chips, author, favorites, a 1 to 5 star rating, Recently Used, and full keyboard navigation (arrows to move, Enter to load).
- **Auditioning:** "Play demo" runs the preset's demo pattern so users hear it in context. Loading a preset while the sequencer runs changes the sound but keeps the current pattern, unless "Load with pattern" is on.
- **Categories:** Bass, Lead, Pad, Keys, Pluck, Brass, Strings, Sequence, Percussion, FX, Drone.
- **Tags:** Warm, Dark, Bright, Aggressive, Clean, Mono, Poly, Mod Wheel, Aftertouch, MPE.
- **Init:** a useful starting patch, not silence: one saw, filter at 60% with a little contour, a fast amp envelope.

### 7.3 Mutate

- Makes a variation of the current sound. The Amount knob runs from 1 to 100%.
- **Gene locks:** toggle buttons that protect groups from change: Oscillators, Mixer, Filter, Envelopes, Modulation, FX.
- **Musical constraints:** each parameter defines its mutation range and rules in `parameters.json`. Mutate never touches master volume, tuning or bend range. Oscillator Range moves at most one octave. Levels are normalized so a mutation lands within ±3 dB of the original's loudness.
- Every press is one undo step. Pattern mutation is in section 5.3.

### 7.4 Breed

- Choose two parents: the current sound and another preset, or the A and B compare slots.
- Breed makes a "litter" of 8 offspring in a 2 × 4 grid. Each child mixes the parents' genes (group-level crossover by default, with a per-parameter option) plus a small mutation.
- Click a child to load and audition it instantly, playing the current pattern if the sequencer is running. A heart keeps it; an X discards it.
- **Next Generation** breeds a new litter from the kept children. Repeat as often as the user likes.
- A kept child saves with its `parentIds`. The browser shows a small family tree for bred presets (parents and grandparents).

### 7.5 Evolve

- One automatable EVOLVE knob morphs smoothly from Parent A (0%) to Parent B (100%).
- Continuous parameters interpolate. Discrete parameters switch at 50%. Mod-matrix amounts interpolate when source and destination match. Otherwise slots crossfade.
- EVOLVE can be parameter-locked per step and is a mod-matrix destination, so a pattern can morph a pluck into a pad over 16 bars.

### 7.6 Fitness check

Before any mutated or bred sound or pattern reaches the user, render it for 1 second (sounds) or 2 bars (patterns) in the worker engine. Never render on the audio thread. Reject and regenerate it if any of these is true:

- It is silent (peak below −60 dBFS).
- Its peak goes above −1 dBFS before the limiter.
- It shows DC offset or runaway feedback.

Gain-match survivors to the parent's loudness so the user compares sounds, not volume.

### 7.7 Factory library

- Build 64 recipe-based presets that cover every category. Each has a description, four labeled macros and a demo pattern that shows it off. Mark every one as "needs listening review" until DJ Natural Selection approves it (section 11).
- The target library for the Phase 2 launch is 200 or more presets. The rest will come from human sound designers, so the preset tools must be easy to use and batch-render.
- Names follow the evolution theme. They should be short, evocative and searchable, for example: Apex Predator (lead), Primordial Soup (pad), Tar Pit (bass), Cambrian Burst (sequence), Galapagos Pluck, Missing Link (keys), Fossil Brass, Survival Bass, Deep Time (drone), Natural Born Groove (sequence).
- Never put another company's trademark or an artist's name in a preset name. Style words such as "acid", "funk" or "G-funk" are fine.

## 8. Panel layout and interaction

The main panel reads left to right in signal-flow order, like a classic monosynth: Controllers, Oscillators, Mixer, Modifiers, Output. A producer should understand any patch by reading the panel once. A transport bar above the panel makes the sequencer always one click away. Everything beyond the classic panel lives in a tabbed Deck below.

### 8.1 Layout rules

- Each control does one job. No core sound control hides behind a menu.
- No more than about 60 controls are visible on the main panel.
- Legends are plain English in capitals (CUTOFF, EMPHASIS, GLIDE). Brand names are kept for the signature features only: DNA, MUTATE/BREED/EVOLVE, and the NATURA wordmark.
- Units appear while hovering or dragging, never as clutter on the panel.
- Each section's title sits on a legend strip along its bottom edge, with a thin rule above, as on vintage hardware.

### 8.2 Canvas and window

- **Base size:** 1280 × 800 logical pixels. The app scales the whole panel to fit the browser window with a locked aspect ratio. Manual zoom runs from 75% to 200%, and a Fullscreen button is available. The smallest supported window is 960 × 600 (75%).
- **Rendering:** vector graphics everywhere, sharp on HiDPI screens. Remember the zoom per user.
- **Screens:** Phase 1 targets desktop and laptop screens. On phones, show a friendly "Natura needs a bigger screen" card. Tablets are best effort.

```
+----------------------------------------------------------------+  y = 0
| TOP BAR (48 px): brand, preset, Natural Selection, macros      |
+----------------------------------------------------------------+  y = 48
| TRANSPORT BAR (36 px): play, tempo, swing, patterns, record    |
+------+--------------------------------------------------+------+  y = 84
|  W   | MAIN PANEL (380 px)                              |  W   |
|  A   | CONTROLLERS > OSCILLATORS > MIXER >              |  A   |
|  L   | MODIFIERS > OUTPUT                               |  L   |
|  N   +--------------------------------------------------+  N   |  y = 464
|  U   | DECK (244 px)                                    |  U   |
|  T   | [MOD][LFO][SEQ][ARP][VOICE][FX][TUNE][BROWSER]   |  T   |
+------+--------------------------------------------------+------+  y = 708
| KEYBOARD STRIP (92 px): wheels | 4 octaves | octave | hold     |
+----------------------------------------------------------------+  y = 800

Walnut end cheeks: 36 px wide on each side, beside the main panel and the Deck.
Inner width between the cheeks: 1208 px.
```

### 8.3 Power switch and first run

- **Power switch:** browsers start audio only after a user gesture. The app therefore opens with the panel visible and the POWER rocker in the Output section switched off. Flipping it on starts the audio engine and lights the pilot lamp.
- **First-run card:** shown once, with three tips ("Signal flows left to right", "Drag any green jack onto a knob to modulate it", "Press Play, then BREED to evolve a sound"). It has three buttons: Browse Presets, Play a Demo and Connect MIDI. Settings can turn it back on.
- **MIDI permission:** ask only when the user clicks Connect MIDI or opens MIDI settings, never on page load.

### 8.4 Top bar (48 px)

From left to right:

1. The NATURA wordmark, which opens About when clicked.
2. The preset LCD (280 × 32) with previous and next arrows. While a control is being dragged, the LCD shows its name and value, for example "CUTOFF 1.24 kHz".
3. Save, A/B, Undo and Redo.
4. MUTATE, BREED and EVOLVE.
5. Macros 1 to 4 as small knobs with their labels.
6. The DNA knob.
7. A CPU meter, then the Settings gear.

### 8.5 Transport bar (36 px)

From left to right:

1. Play, Stop and Record (sequencer recording).
2. The Tempo LCD (drag to change, click to type) with TAP.
3. A small Swing knob and the time signature.
4. Metronome and count-in toggles.
5. 16 pattern pads, showing whether each is playing (amber), queued (blinking), filled (Bone outline) or empty.
6. SONG (play the chain) and FILL (hold).
7. REC AUDIO with an elapsed-time readout, and EXPORT (loop or song as WAV, pattern or song as MIDI).
8. MIDI status: the input device, plus clock-in and clock-out LEDs.

### 8.6 Main panel sections (380 px tall)

| Section | Width | Controls |
| --- | --- | --- |
| Controllers | 160 px | Tune, Glide and Mod Mix knobs. Osc Mod and Filter Mod rockers. Bend Up and Bend Down small knobs. |
| Oscillator Bank | 360 px | Three rows, one per oscillator. OSC 1: Range, Shape, PW, FM. OSC 2: Range, Frequency, Shape, PW, Sync. OSC 3: Range, Frequency, Shape, PW, KBD. |
| Mixer | 180 px | Five rows, each a level knob plus an on/off rocker: OSC 1, OSC 2, OSC 3, NOISE (with a White/Pink switch), FEEDBACK/EXT (with a source switch). |
| Modifiers | 388 px | Filter row: Cutoff (large knob), Emphasis, Contour Amount, Drive, Bass Comp, Mode, Key Track. Filter Contour row: A, D, S, R. Loudness Contour row: A, D, S, R, plus the R = D switch. |
| Output | 120 px | Volume (large knob), Master Drive, a 100 × 64 amber oscilloscope, 8 voice LEDs, a peak meter with a clip LED, the POWER rocker and the pilot lamp. |

The widths add up to the 1208 px inner width.

### 8.7 Deck tabs (244 px)

| Tab | Contents |
| --- | --- |
| MOD | The 16-slot matrix as a table, plus macro target lists |
| LFO | LFO 1, LFO 2 and Mod Env, side by side |
| SEQ | The compact sequencer (section 8.8) |
| ARP | Arp controls and chord memory |
| VOICE | Voice mode, polyphony, unison, priority, glide mode, envelope curve, velocity, retrigger, DNA detail sliders, Filter 2 |
| FX | The rack, one card per module, drag to reorder |
| TUNE | Scala import, A4 reference, MPE settings, bend ranges |
| BROWSER | The preset and project browser (section 7.2). The Breed grid opens here too. |

### 8.8 Sequencer views

- **SEQ tab (compact):**
  - A row of 16 step cells for the current page, with page buttons 1 to 4 and a moving playhead.
  - A lane selector: Note, Velocity, Gate, Probability, Ratchet, Micro-timing, Condition, Mod 1, Mod 2 or Parameter Locks. The chosen lane draws as bars or values above the steps.
  - A toggle row for Slide, Accent and Tie on each step.
  - Pattern settings: Length, Step Length, Direction, Scale, Root, Swing override, Mono or Poly.
  - Tools: Copy, Paste, Clear, Shift, Reverse, Double, Randomize, MUTATE PATTERN and BREED PATTERNS.
- **Expanded view:** EXPAND opens the full sequencer over the Deck and keyboard (336 px). It shows a note grid (pitch rows over two scrollable octaves, by all 64 steps), every lane stacked below, and a SONG sub-tab with the chain editor (drag pattern blocks; set repeat and transpose per entry). Esc or EXPAND closes it.
- **Parameter locks:** hold a step, or select several, and move any knob. The knob shows a moss ring at the locked value, and the LCD shows, for example, "LOCK STEP 5: CUTOFF 2.1 kHz". Right-click a locked step to clear its locks.

### 8.9 Keyboard strip (92 px)

- Pitch and mod wheels; 4 playable octaves that light held notes in amber; octave shift; and Hold.
- **Computer keyboard:** the keys A W S E D F T G Y H U J K play C up to the next C. Z and X shift the octave; C and V change velocity. Letter keys play notes only when no text field has focus.
- In step-entry mode, playing any note sets the selected step.

### 8.10 Control behavior

- **Knob sizes:** Large 64 px (Cutoff, Volume), Medium 48 px (most controls), Small 34 px (the Deck, top bar and transport bar).
- **Drag:** vertical or horizontal drag changes the value. Shift-drag or right-drag gives fine control at 0.1×. The scroll wheel also works.
- **Shortcuts:** double-click resets to default. Cmd-click or Ctrl-click lets the user type a value.
- **Right-click menu:** MIDI Learn, Modulate with…, Lock to Selected Steps, Reset, Copy and Paste value, and Exclude from Mutate.
- **Tooltips:** after 600 ms of hover, show the name, the value with its unit, and a one-line explanation.
- **Switches:** Range switches are stepped rotaries with their labels printed around them. On/off rockers light amber when on. The pilot lamp glows softly with the output level.

### 8.11 Keyboard shortcuts

| Keys | Action |
| --- | --- |
| Space | Play or Stop |
| Shift + Space | Restart from bar 1 |
| Shift + R | Toggle sequencer recording |
| Cmd/Ctrl + Z, then Shift + Cmd/Ctrl + Z | Undo, then Redo |
| Cmd/Ctrl + S | Save preset or project |
| Cmd/Ctrl + E | Export |
| Left and Right arrows (sequencer focused) | Move the step selection |
| ? | Show all shortcuts |
| Esc | Close an overlay or the expanded sequencer |

### 8.12 Accessibility

- Every control has an accessible name, value and role (ARIA slider, switch, button and grid roles).
- Keyboard focus follows signal-flow order. Arrow keys adjust the focused control. The focus ring is 2 px amber.
- Text contrast is at least 4.5:1 in every theme (section 9 lists the measured ratios). Color never carries meaning alone: switch state also shows through position and the ON label, and step state also shows through fill and shape.
- Hit targets are at least 24 × 24 px at 100% zoom.
- Respect the operating system's reduced-motion setting and offer a Reduce Motion toggle. It turns off the scope, lamp glow and Breed grid animations.

### 8.13 UI performance

Render the static panel (wood, textures, legends) once per zoom level. Update only what changes, at no more than 60 fps. Read meter, scope, LED and playhead data from the ring buffers inside one `requestAnimationFrame` loop. Never trigger layout from that loop.

## 9. Brand and design system

The brand is "Evolved Analog": 1970s studio hardware warmth, plus the idea that only the fittest sounds survive. Implement every value below as a token in `brand/tokens.json`. `tools/gen-tokens` generates `source/ui/Tokens.h` for Phase 2, plus the CSS variables and a TypeScript module that the web app, docs and website use now. The UI uses tokens only: no ad-hoc colors, fonts or sizes.

### 9.1 Brand platform

- **Idea:** Natura is the synth where sounds evolve. DJ Natural Selection is the selector. The synth makes the variations, and you keep the fittest.
- **Personality:** warm, confident, playful, unpretentious. Pro studio gear with a wink.
- **Tagline:** Survival of the Fattest.
- **Supporting lines:** "Evolved analog." "Only the strongest sounds survive." "Breed your next hit."
- **Voice in the UI:** plain and literal ("Save preset", "Cutoff"). Puns are for marketing, preset names and the first-run card only, with at most one per screen.
- **Error messages:** say what happened and what to do next. They never blame the user.
- **Naming:** the full name is Natura Synth, and the panel says NATURA. The byline is "by DJ Natural Selection". Never shorten either to "NS".

### 9.2 Logo

- **Wordmark:** a custom lowercase "natura" based on Jost Bold, tracked at −2%. The crossbar of the "t" extends into a single sine cycle that ends in a leaf tip, and both "a"s are single-story. It must not resemble any existing synth maker's logo.
- **Symbol, the Seed Knob:** a circle (a knob seen from above) whose pointer line is a sprouting stem with one leaf. It must stay legible at 16 px. Use it for the app icon, plugin icon, favicon and installer.
- **Lockup:** the symbol, the wordmark, and "by DJ Natural Selection" set in Barlow Condensed below.
- **Clear space and size:** keep clear space equal to the height of the "n" on every side. The wordmark is never narrower than 80 px on screen or 20 mm in print.
- **Colorways:** Bone on Tar (primary), Tar on Bone, Pilot Amber on Tar (accent only), and one-color white.
- **Deliverables in `brand/logo/`:** SVGs of the wordmark, symbol and lockup in every colorway; a macOS `.icns` (1024 down to 16 px); and a Windows `.ico` (256 down to 16 px) for Phase 2, plus PWA icons (192 px, 512 px and maskable) and a favicon for Phase 1.

### 9.3 Color tokens (Classic theme, the default)

Contrast ratios were calculated with the WCAG 2.1 formula against Tar (#121110) and Basalt (#1C1A18).

| Token | Name | Hex | Use | On Tar | On Basalt |
| --- | --- | --- | --- | --- | --- |
| `bg.panel` | Tar | #121110 | Main panel background | n/a | n/a |
| `bg.raised` | Basalt | #1C1A18 | Deck, cards, tooltips | n/a | n/a |
| `line` | Graphite | #3A3631 | Section rules and dividers (decorative only) | 1.6:1 | 1.4:1 |
| `text.primary` | Bone | #EFE6CF | Legends, values, knob pointers, white keys | 15.2:1 | 14.0:1 |
| `text.muted` | Ash | #A8A090 | Units, scale numbers, inactive tabs | 7.3:1 | 6.7:1 |
| `wood.base` | Walnut | #5B3A21 | End cheeks (Bone text on Walnut: 8.2:1) | n/a | n/a |
| `wood.grain` | Walnut Light | #7A5131 | Grain highlights | n/a | n/a |
| `metal` | Aluminum | #C8C5BD | Knob caps, top trim strip | 10.9:1 | 10.1:1 |
| `accent.active` | Pilot Amber | #FF9F1C | On states, lamp, LCD text, focus ring, sequencer steps | 9.2:1 | 8.5:1 |
| `accent.mod` | Moss | #8DB255 | Modulation arcs, jacks, Natural Selection features | 7.8:1 | 7.1:1 |
| `accent.time` | Patina | #5FA8A0 | LFO and sequencer secondary color | 6.8:1 | 6.3:1 |
| `alert` | Ember | #F25A3F | Clip LED, destructive actions | 5.7:1 | 5.2:1 |
| `lcd.bg` | Night LCD | #1A1206 | LCD and scope background | n/a | n/a |

Rules: never set Ash text on Walnut (3.9:1). Text on an amber button uses Tar (9.2:1).

### 9.4 Themes

| Theme | Background | Text | Muted | Accent | Lowest text contrast |
| --- | --- | --- | --- | --- | --- |
| Classic (default) | #121110 | #EFE6CF | #A8A090 | #FF9F1C | 6.7:1 |
| Night (dim studio) | #0B0A09 | #D9CFB6 | #9A927F | #E08A12 | 6.0:1 |
| High Contrast | #000000 | #FFFFFF | #D0D0D0 | #FFB000 | 11.5:1 |

In High Contrast, the wood cheeks become flat black and textures turn off.

### 9.5 Typography

All fonts are under the SIL Open Font License. Self-host them as WOFF2 files in the web app (and embed them in the binary in Phase 2), never rely on system fonts, and include the licence text in `THIRD_PARTY.md`.

| Role | Font | Weight | Sizes at 100% | Notes |
| --- | --- | --- | --- | --- |
| Wordmark and display | Jost | Bold, Medium | 28 px wordmark; 20 px Deck headings | Geometric, 1970s modern |
| Panel legends and UI | Barlow Condensed | SemiBold | 10 px scale numbers, 11 px legends, 13 px section titles and tabs | All caps, letter-spacing +6% |
| LCD, values and numbers | IBM Plex Mono | Medium | 12 px values, 16 px preset name | Tabular figures |
| Docs and website body | Barlow | Regular, SemiBold | 12, 14, 18, 24, 32, 48 px | Same family as the panel |

### 9.6 Spacing, shape and materials

- **Grid:** 4 px base unit. Spacing steps are 4, 8, 12, 16 and 24 px. Section padding is 16 px. Sections are separated by a 1 px Graphite rule with 12 px of space on each side.
- **Radii:** 0 for the panel (hardware is square), 3 px for buttons, 4 px for the LCD, 6 px for Deck cards.
- **Wood:** vector or procedural walnut grain at low contrast, or a texture under 300 KB with 2x and 3x versions.
- **Panel:** near-invisible brushed noise at 2% opacity, a 6 px Aluminum trim strip along the top edge, and four small hex screws in the corners.
- **Light:** the light source is top-left at 45 degrees. Knobs cast a soft 2 px shadow down and to the right. The lamp has an 8 px amber glow at 40% when lit.
- **Motion:** knob values respond instantly with no easing. Tabs and panels ease out over 150 ms. The lamp fades over 80 ms. Breed children fade in staggered by 30 ms each. Reduce Motion turns all of these off.

### 9.7 Components

| Component | Size at 100% | States | Notes |
| --- | --- | --- | --- |
| Knob | 64, 48 or 34 px | Default, hover (cap 6% lighter), drag (amber value ring), modulated (moss arc plus live dot), disabled (40% opacity), focus (2 px amber ring) | Black knurled skirt, Aluminum cap, Bone pointer line |
| Stepped switch | 48 px | Default, focus | Detent labels in Ash; the active label in Bone |
| Rocker | 28 × 16 px | Off (dark face), on (amber-lit face), focus | Shows an ON label as well as the color |
| Text button | 28 px tall | Default (Basalt, Bone text), hover, pressed, toggled (amber text with a 2 px underline), destructive (Ember) | Barlow Condensed SemiBold, 11 px caps |
| LCD | 280 × 32 px | Idle (preset name), live value, demo badge | Amber text on Night LCD with 4% scanlines |
| Deck tab | 32 px tall | Active (2 px amber top border, Bone text), inactive (Ash) |  |
| Mod jack | 14 px | Idle, dragging, connected | Moss ring; the drag shows a cable line |
| Matrix row | 32 px tall | Default, active, muted | Source chips colored by type: LFO Patina, envelope Moss, MIDI Bone |
| Step cell | 28 × 56 px | Off, on (amber), accent (Ember dot), slide (Moss connector), playhead |  |
| LED | 6 px | Off, on | Voice LEDs in amber |
| Meter | 6 px wide |  | Moss below −6 dBFS, amber from −6 to −1 dBFS, Ember above −1 dBFS |
| Tooltip | max 280 px wide |  | Basalt background, Bone text, 1 px Graphite border |
| Keyboard | 92 px strip | Idle, held (amber tint) | Bone white keys, Tar black keys |
| Breed child card | 120 × 72 px | Idle, auditioning (amber border), kept (moss heart), discarded | Shows a mini waveform of its 1-second fitness render |

Transport and sequencer components:

| Component | Size at 100% | States | Notes |
| --- | --- | --- | --- |
| Transport button | 28 × 24 px | Idle, active (Play lit amber, Record lit Ember), focus | Icon plus text label for screen readers |
| Tempo LCD | 72 × 24 px | Idle, dragging, typing, external clock (shows EXT) | IBM Plex Mono, amber on Night LCD |
| Pattern pad | 24 × 24 px | Empty, filled (Bone outline), playing (amber fill), queued (blinking at 2 Hz) | Number 1 to 16 inside |
| Lane bar | Step width × up to 80 px | Default, editing, locked | Patina for mod lanes, amber for velocity and gate |
| Parameter-lock dot | 5 px | Present, selected | Moss, top-right of the step cell |
| Note grid cell | 18 × 14 px | Off, on, slide link, selected | The expanded view; row labels show note names, with C rows tinted |

### 9.8 Tokens file

Start `brand/tokens.json` from this shape and extend it:

```json
{
  "color": {
    "classic": {
      "bg.panel": "#121110", "bg.raised": "#1C1A18", "line": "#3A3631",
      "text.primary": "#EFE6CF", "text.muted": "#A8A090",
      "wood.base": "#5B3A21", "wood.grain": "#7A5131", "metal": "#C8C5BD",
      "accent.active": "#FF9F1C", "accent.mod": "#8DB255", "accent.time": "#5FA8A0",
      "alert": "#F25A3F", "lcd.bg": "#1A1206"
    },
    "night": { "bg.panel": "#0B0A09", "bg.raised": "#151311", "text.primary": "#D9CFB6", "text.muted": "#9A927F", "accent.active": "#E08A12" },
    "highContrast": { "bg.panel": "#000000", "text.primary": "#FFFFFF", "text.muted": "#D0D0D0", "accent.active": "#FFB000" }
  },
  "font": {
    "display": "Jost", "legend": "Barlow Condensed", "mono": "IBM Plex Mono", "body": "Barlow"
  },
  "size": { "knob.l": 64, "knob.m": 48, "knob.s": 34, "hit.min": 24 },
  "space": [4, 8, 12, 16, 24],
  "radius": { "panel": 0, "button": 3, "lcd": 4, "card": 6 },
  "motion": { "tab.ms": 150, "lamp.ms": 80, "breed.stagger.ms": 30 }
}
```

A unit test recomputes every text and background pair from the tokens and fails if any drops below 4.5:1.

### 9.9 Marketing assets

- Add a Playwright script that captures the app at 2x for each theme and each Deck tab into `docs/screens/`. The manual and website use these images.
- Produce a hero image (the panel at 2x on a dark background), six feature tiles (Ladder Filter, DNA, Breed, Sequencer, FX, MPE) and square social templates with the tagline.
- Write a demo-track brief in `docs/demo-brief.md`: a list of 8 short audio demos to produce (bass, lead, pad, sequence, Breed session), each with its preset names, tempo and what it shows off.

## 10. Documentation

Write all user docs as Markdown in `docs/`. Phase 1 publishes them as built-in HTML help inside the app (opened from a ? button) and as branded PDFs styled from the tokens. Generate the parameter reference from `parameters.json`, so the docs cannot drift from the code. A CI check fails if any parameter lacks a description.

### Deliverables

| Document | Length | Contents |
| --- | --- | --- |
| Quick Start | 2 pages | Open the link, flip POWER, connect MIDI, play five presets, press Play on a demo pattern, record a WAV, save a project |
| User Manual | 50 to 70 pages | Introduction; a tour of each panel section with an annotated screenshot; the full parameter reference (generated); mod matrix; macros; arp; the step sequencer, parameter locks and song mode; transport and MIDI clock; FX; presets, projects and backups; Natural Selection for sounds and patterns; MPE and tuning; recording and export; quality settings, latency and CPU; MIDI learn and CC chart; keyboard shortcuts; troubleshooting (no sound, no MIDI, crackles); FAQ; credits and licences |
| Sound Design Guide | about 15 pages | Step-by-step recipes with exact settings: fat bass, sync lead, brass, warm pad, pluck, kick drum from filter self-oscillation, wind and surf from noise, and breeding a new bass from two parents |
| Groove Guide | about 10 pages | Sequencer recipes: acid-style line with slides and accents, ratcheted techno bass, polymeter arp, evolving pad with parameter locks and EVOLVE, a fill and a song chain |
| Preset Guide | generated | Every factory preset by category, with a one-line description, macro labels and its demo pattern |
| MIDI Implementation Chart | 1 page | Default CC map, MPE behavior, clock in and out |
| Tester Guide | 1 page | How to open the preview, what to try, and how to report a problem (Settings > Copy system info) |
| CHANGELOG.md | ongoing | Keep a Changelog format; every preview deploy gets an entry |
| Developer docs |  | ARCHITECTURE.md, BUILDING.md, DSP\_NOTES.md (models used, references, measured results), DEPLOYING.md, QA.md |

Site copy and press material are written in Phase 2 (section 13).

### Writing style

- Second person, present tense, short sentences.
- Define every technical term in one line the first time it appears (for example, "Emphasis: resonance, which boosts frequencies around the cutoff").
- Write control names in small caps that match the panel exactly.
- Show a screenshot or diagram wherever one saves a paragraph.
- Every parameter entry lists its name, range, default, what it does, and one tip.

### Phase 1 requirements to publish

Current Chrome or Edge on macOS, Windows, Linux or ChromeOS is recommended. Firefox is supported. Safari plays with the mouse and computer keyboard but cannot use MIDI devices. Use a laptop or desktop from 2019 or later, and wired headphones or an audio interface for the lowest latency.

## 11. Quality, testing and sound validation

You cannot listen, so make sound and timing measurable, and give the human a preview and renders after every milestone. Record every measured value in `docs/DSP_NOTES.md`. When you beat a target, the measured value becomes the new floor, and later changes must not regress it.

### 11.1 The natura-render tool

A native command-line build of the engine. It renders the same audio as the browser, because the code is the same.

```
natura-render --preset presets/Tar_Pit.natura --midi tests/midi/bassline.mid \
              --sr 48000 --quality ultra --seed 1 --out renders/m2/Tar_Pit_bassline.wav
natura-render --project tests/fixtures/acid_demo.naturaproj --bars 8 --out renders/m4/acid.wav
natura-render --init --param filter.cutoff=0.35 --param filter.emphasis=0.8 ...
```

- **Test phrases in `tests/midi/`:** a bassline from C1 to C3, a lead melody with legato, bends and mod wheel, a sustained chord pad, a fast arp, a velocity ramp, a glide test, and a slow cutoff and emphasis sweep.
- **Test projects in `tests/fixtures/`:** an acid-style line with slides and accents, a ratcheted techno bass, a polymeter arp, a pad with parameter locks and EVOLVE, and a 4-pattern song chain.
- **After every milestone:** render the relevant presets, phrases and projects into `renders/<milestone>/`. Write `renders/<milestone>/INDEX.md` listing each file and what to listen for, and link it from the preview's About screen.
- **Breed demo:** render two parents and one generation of 8 children, for sounds and for patterns.

### 11.2 Automated sound tests (Catch2, native)

Run all measurements at 48 kHz in High quality unless the test says otherwise. Use 65,536-point FFTs with a Blackman-Harris window.

| Test | Method | Pass criteria |
| --- | --- | --- |
| Oscillator aliasing | Saw and narrow pulse at 1, 4 and 8 kHz. Measure non-harmonic components below 20 kHz. | Largest alias at most −70 dB re the fundamental at 1 kHz, −55 dB at 4 kHz, −40 dB at 8 kHz. Ultra must beat High. |
| Sync and FM aliasing | Hard sync sweep and FM at index 2 | Largest alias at most −50 dB at 1 kHz |
| Pitch accuracy | DNA at 0, C0 to C8 | Within ±0.5 cent |
| Filter response | Small signal, Emphasis 0, LP24 | Within ±0.5 dB of the ideal 4-pole ladder response below 0.4 × Nyquist (at the oversampled rate) |
| Self-oscillation tracking | Emphasis 10, Key track Full, C1 to C6 | Within ±5 cents after calibration |
| Bass comp | Emphasis 0 vs 8 at Bass comp 50% | 50 Hz level drop no more than 3 dB |
| Stability | 60 s of random audio-rate modulation on every filter and feedback parameter, at 44.1, 48, 96 and 192 kHz | No NaN or Inf; no peak above +12 dBFS before the limiter; DC after the blocker below −40 dBFS |
| Clicks | Note on and off, voice steal, preset change, pattern switch, FX enable and disable, on a sine patch | High-passed (8 kHz) residual peak below −50 dBFS |
| Zipper noise | Cutoff swept full range in 10 ms steps, and by parameter locks on every step | Same residual test as clicks |
| Envelope timing | Measure attack, decay and release | Within ±5% of the displayed time |
| Determinism | Render twice with the same seed | Bit-identical |
| Block-size independence | Block sizes 1, 17, 64, 128, 512, 4096 | Differences below −100 dB |
| Sample-rate independence | The same patch at 44.1, 96 and 192 kHz | Spectral envelope within ±1 dB below 15 kHz |
| State round trip | Save then load presets and projects; load every schema fixture | Every value identical |
| Preset fitness | Every factory preset at C3, velocity 100, and its demo pattern | Peak between −12 and −1 dBFS; loudness within ±3 LU of the category target; no DC; not silent |
| CPU | Native benchmarks matching section 2.7 | No regression above 10% |

### 11.3 Sequencer and timing tests (Catch2, native)

| Test | Method | Pass criteria |
| --- | --- | --- |
| Step timing | 10 minutes at 60, 120 and 174 BPM | Every note onset on its exact ideal sample: zero drift, zero jitter |
| Swing and micro-timing | Measure the onset offsets | Within 1 sample of the set value |
| Tempo changes | Ramps and jumps mid-pattern | No drift, no double or missed triggers |
| Ratchets and probability | 10,000 steps at 50% probability with a fixed seed | 48% to 52% played; identical result on every run |
| Parameter locks | A lock on every step of a 16-step pattern | Each value lands at its step's start sample, then smooths per its parameter rules |
| Pattern switching | Queue switches at pattern, bar and beat boundaries | The switch happens exactly at the boundary |
| Polymeter | Lane lengths 16, 15 and 7 | Realigns after the expected number of steps |
| Export | Exported loop compared with a seeded real-time render | Null below −90 dB |
| MIDI files | Export a song, then import it | Notes, velocities and gates identical |

### 11.4 Browser tests

- **WASM parity:** render the same project in the native build and the WASM build (in headless Chromium). They must null below −90 dB, and bit-identical output is the goal.
- **Real-time soak:** 10 minutes in headless Chromium with the 8-voice patch and the sequencer running. A watchdog counts render quanta against the audio clock, and the pass criterion is zero missed quanta.
- **MIDI clock:** with a loopback (virtual MIDI port), clock out has 24 pulses per quarter note with jitter of 1 ms or less. Clock in locks to within 0.5% of the source tempo within 2 bars and stays stable.
- **End-to-end (Playwright):** flip POWER; load a preset; play notes from the computer keyboard; run a demo pattern; record audio and check the WAV is not silent; save, reload and reopen a project; Breed and confirm 8 children; export MIDI.
- **Visual regression:** screenshots of every theme and Deck tab at 100% and 200% zoom, compared with approved baselines.
- **Contrast:** every text and background pair in the tokens is at least 4.5:1.
- **Manual matrix (`docs/QA.md`):** Chrome, Edge and Firefox on macOS and Windows, plus Safari best effort. Check a USB MIDI keyboard, an MPE controller if available, MIDI clock with a drum machine or a DAW, an audio interface, Bluetooth headphones (latency warning), and the installed PWA offline.

### 11.5 Human listening and groove review

- End every milestone report with a listening checklist for DJ Natural Selection, written in producer language. For example: "Tar Pit at C1: does the low end stay full as Emphasis goes to 7?", "Acid demo: do slides and accents bite?" or "Does 57% swing feel right at 92 BPM?"
- Log feedback in `docs/SOUND_REVIEW.md`. Turn every complaint into a measurement or a test plus a fix, and note which one.
- Describe sound targets in words only. Never use or commit copyrighted recordings or samples.

## 12. Phase 1 milestones, working rules and definition of done

Phase 1 is built in 11 milestones. Each ends with a working preview link, passing tests and a stop for human review. Sound and timing come before looks: the engine and sequencer are proven with a plain auto-generated UI before the designed panel is built.

### 12.1 Working rules (copy into AGENTS.md in Milestone 0)

1. Reread the relevant SPEC.md sections before each milestone. The spec beats your assumptions. Where it is ambiguous, choose what best serves sound quality, clarity and Phase 2 portability, record the choice in `DECISIONS.md`, and keep going.
2. Build Phase 1 only. Never start section 13 until the user writes "Start Phase 2".
3. Work on one milestone at a time. A milestone is done only when CI is green, all tests pass, the preview is deployed, the renders exist, and `PROGRESS.md` is updated.
4. End every milestone with a report: what was built, the preview link, test results with measured numbers, CPU figures, known issues, the render index and a listening checklist. Then stop and wait for "continue".
5. Make small commits with clear messages. Never commit secrets, tokens or keys.
6. A milestone marked done contains no stubs or TODOs in its shipped code paths. If something must wait, list it under "Deferred" in `PROGRESS.md`.
7. Sound, timing and patch logic live in C++ `engine/`. TypeScript never computes them. The UI reaches the engine only through `EngineBridge`.
8. Define every parameter once in `parameters.json`. Never duplicate ranges or names elsewhere.
9. Measure, don't guess. Every DSP or timing change comes with a new or updated test or measurement.
10. The real-time rules and performance targets in section 2 are hard requirements, not goals.
11. Use only design tokens in the UI. No ad-hoc colors, fonts or sizes.
12. Add no dependency without a permissive licence and a `DECISIONS.md` entry. Never use another company's trademarks or anyone's copyrighted audio, artwork or code.

### 12.2 Milestones

| # | Name | Scope | Exit criteria |
| --- | --- | --- | --- |
| 0 | Foundation | Repo; CMake native and WASM builds; the Vite app; an AudioWorklet playing a WASM test tone behind the POWER switch; ring buffers; `EngineBridge`; gen-params; CI; private preview deploy with COOP and COEP headers; parity and Playwright harnesses | The tone plays in Chrome, Edge and Firefox; the page reports cross-origin isolation; CI is green; the preview link works |
| 1 | Core voice | Three oscillators with every wave and band-limiting, the saturating mixer, the ladder filter with all controls, two ADSR contours, the VCA, one mono voice with glide and note priority, and an auto-generated control UI | Oscillator, filter and envelope tests pass; WASM parity passes; renders of 8 basic patches |
| 2 | Polyphony, analog and input | Poly, Unison and Legato modes, voice stealing, DNA, feedback and audio input, filter modes, Filter 2, quality settings, Web MIDI and MPE, computer-keyboard playing | Stability, determinism, click and CPU tests pass; zero underruns in the soak test |
| 3 | Modulation | LFOs, Mod Env, the 16-slot matrix, macros, the Controllers section, MIDI learn | Matrix and rate tests pass; renders of modulation-heavy patches |
| 4 | Transport and sequencer core | Clock, tempo, swing, time signatures, metronome, 16 patterns, every per-step setting, scales, keyboard transpose, the arp, MIDI clock in and out | Every test in section 11.3 except export passes; renders of the test projects |
| 5 | Effects | The full FX rack with reordering and tails | FX click and tail tests pass; CPU within target |
| 6 | Panel UI | Tokens and the generator, embedded fonts, every component, the main panel, transport bar, Deck, compact sequencer, keyboard strip, zoom, themes, accessibility, power switch and first run | Visual baselines approved; accessibility checklist done; contrast test passes; 60 fps while playing |
| 7 | Sequencer, advanced | Parameter locks, mod lanes, polymeter, conditions, live recording, the expanded view, song chain, fills, Mutate Pattern, Breed Patterns, MIDI import and export, Record Audio, Export Loop | All of section 11.3 passes; a song-chain render |
| 8 | Presets, projects and Natural Selection | Preset and project formats with migrations, IndexedDB library, browser, A/B, undo, backups, Mutate, Breed and Evolve with the fitness check, and 64 factory presets with demo patterns | Every preset passes fitness; Breed demo renders for sounds and patterns |
| 9 | Docs and polish | Built-in help, the Quick Start, User Manual, Sound Design Guide, Groove Guide, Preset Guide, MIDI chart and Tester Guide; PWA offline install; Settings (latency, CPU, audio and MIDI devices, system info) | Every parameter documented (CI check); the PWA works offline |
| 10 | Dial-in candidate | Bug bash, the manual browser matrix, a performance pass, a tester round with feedback logged, and the final listening and groove review | Every item in 12.3 is checked |

### 12.3 Phase 1 definition of done: "dialed in"

- [ ] Runs in current Chrome, Edge and Firefox on macOS and Windows with zero underruns in the soak test; Safari works without MIDI
- [ ] Every test in sections 11.2 to 11.4 passes in CI
- [ ] Every feature in sections 3 to 9 works, or is listed as deferred with the user's written approval
- [ ] 64 or more factory presets with demo patterns pass fitness, and DJ Natural Selection has approved each one in `SOUND_REVIEW.md`
- [ ] DJ Natural Selection has signed off the sequencer's timing and groove
- [ ] Projects save, load, back up and export as WAV and MIDI
- [ ] All Phase 1 docs are complete, with every parameter documented
- [ ] The engine passes native and WASM parity, and `EngineBridge` is the only path between UI and engine, ready for Phase 2

## 13. Phase 2: the sellable plugin

Start this section only when the user writes "Start Phase 2". Phase 2 wraps the dialed-in Phase 1 engine for DAWs and makes Natura sellable. The engine and the patch format do not change, so a project made in the browser opens and sounds identical in the plugin.

### 13.1 Formats and stack

- **Formats:** VST3, AU (v2), CLAP and a desktop Standalone app, for macOS 12 or later (Universal) and Windows 10 and 11 (x64).
- **Framework:** JUCE 9.x pinned as a git submodule, built with CMake. `plugin/` wraps `engine/` without changing it.
- **CLAP:** use JUCE's native CLAP target if the pinned version has one; otherwise use `free-audio/clap-juce-extensions` (MIT). Support polyphonic modulation and note expressions where possible.
- **UI:** host the Phase 1 web UI inside the plugin with JUCE's WebView support (JUCE 8 and later). [JUCE 8 WebView UIs](https://rekkerd.org/?p=268316) Bundle the built web assets into the binary, serve them with a resource provider, and implement `JuceEngineBridge` with JUCE native functions and events.
- **WebView2:** Windows needs the WebView2 runtime. It is preinstalled on Windows 11, and the installer adds it on Windows 10.
- **Fallback:** if the WebView UI misses 60 fps or its CPU budget in any target DAW, rebuild the panel in native JUCE components from the same tokens, and record the decision.
- **Windows Standalone audio:** WASAPI by default. Use ASIO only if Steinberg's proprietary ASIO licence has been signed and recorded in `DECISIONS.md` (the ASIO SDK is otherwise GPLv3).

### 13.2 Host integration

- **Transport:** follow the host's tempo, position and play state by default, with the internal clock as an option. Patterns stay locked to host bars.
- **Parameters:** every automatable parameter in `parameters.json` is host-automatable under its stable ID, with begin and end gestures for touch automation.
- **State:** the plugin saves the project JSON from section 2.8.
- **MIDI:** notes come from the host. Where the format allows, the sequencer can also send its notes out as MIDI, so users can record a pattern into their DAW.
- **Sidechain:** the External input uses the plugin's sidechain bus.
- **Real time:** the rules in section 2.6 apply to `processBlock`. Support any block size from 1 to 4096 and variable sizes, offline bounces, and correct latency reporting (0 samples unless a lookahead limiter is on).

Native performance targets (Apple M1, 48 kHz, High quality):

| Case | Target CPU (one core) |
| --- | --- |
| One voice, three oscillators, 4x filter oversampling | 1.5% or less |
| Eight-voice poly patch, full FX rack, sequencer running | 12% or less |
| Full FX rack alone | 3% or less |
| Editor open and idle | 3% or less (UI thread) |

### 13.3 Validation

- CI on macOS and Windows runs pluginval at strictness 10 (VST3 and AU), `auval -v aumu NtrS DjNs`, and `clap-validator`.
- An offline bounce and a real-time render of the same seeded project must null to below −90 dB.
- Keep a DAW checklist in `docs/QA.md`. For each of Ableton Live, Logic Pro, FL Studio, Bitwig Studio, Reaper, Cubase and Studio One, check: load, play, automate cutoff, sequencer synced to the host, save and reopen the project, offline versus real-time bounce, UI resizing, MPE and CLAP where supported, and opening a project made in the browser.

### 13.4 Licences for what we use

- `THIRD_PARTY.md` lists every dependency, font and SDK with its licence and copyright notice. A CI script fails if a dependency in the build has no entry. The About screen shows the same list.
- **JUCE:** distribute under the tier that matches revenue. Starter is free up to $20,000 a year from JUCE products, Indie covers up to $300,000, and Pro has no limit. [JUCE licence tiers](https://forum.juce.com/t/important-changes-to-the-juce-end-user-licence-agreement-for-juce-8/61265)
- **VST3 SDK:** MIT-licensed since version 3.8, so include its MIT notice. [Steinberg forum: VST 3 SDK licence](https://forums.steinberg.net/t/vst-3-sdk-license/201637) VST is a Steinberg trademark, so follow Steinberg's logo guidelines if the VST logo appears anywhere.
- **Others:** CLAP and clap-juce-extensions are MIT, and the fonts are SIL OFL.

### 13.5 Activation and demo mode

- **Licence file:** an offline licence signed with Ed25519, using Monocypher or libsodium. It holds the owner's name, a hash of their email, the product, the allowed version range and the issue date. Embed the public key. Validate at startup on a background thread, never on the audio thread.
- **No phoning home:** activation works offline, by dragging the licence file onto the plugin or pasting a key.
- **Demo mode:** every feature works and the LCD shows a DEMO badge. Saving presets is disabled (host projects still save and restore normally, so a demo user never loses work), and every 60 seconds the output fades out for 1.5 seconds.
- **Isolation:** keep licensing in one module behind one interface, so it can be swapped for a commercial licensing service later.
- **Fail-safe:** a licensed user must never be silenced or lose work because of a licensing error. If a check fails unexpectedly, keep working and show a notice.
- **Licence generator:** a small `tools/license-gen` command-line tool, never shipped, creates licence files from the private key. The private key is never committed.

### 13.6 Signing and installers

- **macOS:** sign with Developer ID Application and Developer ID Installer certificates, enable the hardened runtime, notarize, and staple. The `.pkg` has selectable components (AU, VST3, CLAP, Standalone, Factory Presets, Manual) and installs to the standard `/Library/Audio/Plug-Ins/` folders and `/Applications`.
- **Windows:** sign every binary and the installer with an Authenticode certificate or a cloud signing service. Inno Setup installs to `C:\Program Files\Common Files\VST3`, `C:\Program Files\Common Files\CLAP` and `C:\Program Files\DJ Natural Selection\Natura Synth`.
- **Uninstall** removes the binaries but keeps user presets and settings.
- **Secrets:** signing scripts read credentials from CI environment variables. Never commit certificates, passwords or keys.

### 13.7 Privacy, updates and support

- No telemetry and no network calls by default. An opt-in "Check for updates" reads a static JSON file over HTTPS. Crash logs stay on the user's machine.
- **About screen:** version, build hash, licence owner, the third-party licences, and "Copy system info" (OS, host, format, sample rate, block size, quality).
- **Help menu:** opens the bundled PDF manual offline.
- **Versioning:** use semantic versioning. Presets, projects and plugin state load in every later 1.x release, and every release gets a CHANGELOG entry.

### 13.8 Legal and launch material

- **Legal templates, each marked "Needs lawyer review":** EULA (one licence per person, up to 3 machines), privacy policy, refund policy, and a trademark checklist (search "Natura Synth" and "DJ Natural Selection" in the US, EU and UK before launch).
- **Site copy (`docs/site-copy.md`):** hero headline and subhead, six feature blocks, specs, system requirements, FAQ, pricing placeholder, press blurbs at 50, 100 and 250 words, and an artist bio marked \[TO FILL\].
- **Manual update:** add installation, activation, DAW use and host sync chapters.
- **Assets:** screenshots of the plugin in a DAW, six feature tiles, and the demo-track brief from section 9.9.

### 13.9 The browser app after launch (ask the user first)

Option: keep the browser app as a free "Try Natura in your browser" demo on the product site, with the full sound and sequencer, saving and export disabled, and a Buy button. Do not build this unless the user approves it.

### 13.10 Phase 2 milestones

| # | Name | Scope | Exit criteria |
| --- | --- | --- | --- |
| P0 | Plugin shell | JUCE wrapper around the engine, a generic editor, every format building, CI on macOS and Windows | pluginval, auval and clap-validator pass |
| P1 | Host integration | Transport sync, automation, state, sidechain, MIDI out | Native CPU targets met; bounce null test passes |
| P2 | WebView UI | `JuceEngineBridge`, bundled UI, resizing, HiDPI | 60 fps in every DAW on the checklist, or the native fallback decision recorded |
| P3 | Commercial | Activation and demo mode, license-gen, installers, signing, notarization, update check, About | Clean install and uninstall on fresh macOS and Windows virtual machines; notarization dry run passes |
| P4 | Launch docs | Manual update, site copy, press material, screenshots, feature tiles | PDFs build; every parameter documented |
| P5 | Release candidate | Bug bash, the DAW checklist, a performance pass, final listening review | Every item in 13.11 is checked |

### 13.11 Definition of done for 1.0

- [ ] Signed and notarized builds for macOS (Universal) and Windows (x64) in VST3, AU, CLAP and Standalone
- [ ] pluginval at strictness 10, auval and clap-validator all pass
- [ ] Every Phase 1 engine test still passes, and the native CPU targets are met
- [ ] The DAW checklist passes in all seven hosts
- [ ] 200 or more factory presets, each approved by DJ Natural Selection in `SOUND_REVIEW.md`
- [ ] The manual, guides and site copy are complete, with every parameter documented
- [ ] Brand assets are delivered: logos, icons, tokens, screenshots, feature tiles
- [ ] `THIRD_PARTY.md` is complete, and the legal templates are marked for lawyer review
- [ ] Projects made in the browser app open and sound identical in the plugin

### 13.12 After 1.0 (do not build now)

AAX, Linux, iOS AUv3, MIDI 2.0 profiles, preset sharing, a full family-tree view, Specimen Packs (expansion libraries), and a hardware-controller template.
