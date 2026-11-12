# Panel UI

The instrument follows the 1280 × 800 logical canvas in SPEC 8: a 48-pixel top bar, 36-pixel transport, 380-pixel main panel, 244-pixel Deck and 92-pixel keyboard. Walnut cheeks are 36 pixels each. The main signal path reads left to right: Controllers, Oscillator Bank, Mixer, Modifiers, Output.

Flip POWER to open audio. A new visit shows three tips once; MIDI permission is requested only through an explicit connection. The keyboard spans four octaves, lights all held notes from C++ telemetry and includes pitch/mod wheels, octave shift and Hold. Hold and a physical sustain pedal coexist in C++; panic and POWER clear Hold.

Drag a knob vertically or horizontally. Shift-drag or right-drag adjusts at one tenth speed. Wheel changes its value; double-click restores the schema default. Cmd/Ctrl-click opens numeric entry in physical units. Set/Cancel/Escape return focus, and a click elsewhere dismisses the draft. Hover for 600 ms to see the full name, value/unit and explanation. Right-click or the configure button opens existing modulation, macro, MIDI-learn and lock actions. The full names, ranges and defaults come from parameters.json; shortened legends are display metadata only.

The eight Deck tabs expose existing engine features. Dense views scroll within the Deck. SEQ has sixteen cells per page, lane choice, slide/accent/tie and the existing detailed step editor. FX cards scroll horizontally, with controls inside each card scrolling vertically; reorder starts on the ↕ handle and also works with the earlier/later buttons. A Mix thumb keeps its native drag. MOD retains the complete sixteen-slot matrix and macro ranges. BROWSER exposes eighteen original sounds and the listening studies.

Settings offers Classic, Night and High Contrast, Fit and 75–200% manual zoom, Fullscreen and Reduce Motion. Display choices persist locally. At 960 × 600 the panel fits at 75%; narrower phone screens show a larger-screen card. Reduced motion suppresses scope/lamp animation. High Contrast removes wood/brushed textures. A keyboard-focus outline uses the amber two-pixel token; Deck tabs support Left/Right/Home/End.

Sound, timing, note names/banks, held-note state and all patch decisions stay in C++. The UI communicates only through EngineBridge. Four fixed held-note masks append to telemetry without moving existing offsets. One RAF loop updates cached canvas/SVG/DOM nodes without layout reads; static values change only when telemetry changes.

## Review artifacts

`docs/screens/m6/index.json` records 48 exact image hashes, source and engine provenance: three themes × eight tabs × 100%/200%. Run `npm run capture:panel` against the built local preview to refresh them. The capture loads full-FX fixture 9, stops/panics, powers the panel and enables reduced motion for stable views. The private preview packages the same image bytes into `/renders/m6/`; no image is simulated. The two-times Classic SEQ capture is the panel hero source. Phase 1 SVG/favicon and 192/512/maskable PNG identity assets are original code-authored art; Phase 2 ICNS/ICO are not started.

Audio references remain the ten M5 WAVs and index at `/renders/m5/`. M6 does not introduce a new sound design or audio render. Native/WASM parity and comparison to M5 hashes determine whether the panel changed the reference PCM.

## Scope and remaining acceptance

Visual approval belongs to the owner and is required by SPEC 12.2. Accessibility automation is recorded in PANEL_ACCESSIBILITY.md; a screen-reader/hardware review is not claimed. M1 and physical output/MIDI acceptance remain open. Recording, expanded/song editing and audio export are M7; preset/project persistence, A/B, undo and Natural Selection are M8. Full Settings/PWA distribution and complete marketing/help are M9. TUNE exposes A4/MPE controls and the C++ Scala/KBM import/reset panel. Tuning is saved with presets/projects; MTS-ESP remains open. The top bar shows actual peak output, and Settings links to the existing silent offline CPU benchmark; there is no invented live audio CPU percentage.

## Rendering cadence and evidence limits

Controls, held-key/voice indicators and playheads share one RAF with a 60 Hz ceiling. Passive scope, modulation dots, source bars and peak graphics have a 20 Hz ceiling inside that loop. The fixed hardware regions cache separately; static knob SVG art and shadows are separate from live overlays. Source meters use compositor transforms. Under a modal dialog the background graphics pause, while telemetry, MIDI I/O, clock calibration and the foreground editor/diagnostics continue. A powered-on regression checks frozen background scope with advancing engine frames; the first-run no-audio case continues to require zero AudioContexts and MIDI requests.

The eight-tab M3 report records approximately 60 RAF callbacks and 20 scope updates per second, with **5.15698–6.77143%** main-thread CPU. Every measured CPU value is above five percent; no reference CPU pass is claimed. The owner explicitly kept unavailable M1 testing open. Headless callback cadence does not establish physical display delivery. The report retains raw CDP ThreadTime CPU separately from TaskDuration wall time, sampled musical voice counts and the independent audio-clock/output observations. See `docs/measurements/m6-ui-profile-2026-11-09.json`.

## M10 rendering and focus pass · 2026-11-12

The scope now draws the same C++ samples on a contained canvas over its static SVG frame. Canvas resolution follows theme, viewport and panel zoom outside the RAF loop. Separate SVG roots carry the live modulation circles, with knob rotation around the viewport center. Fixed region bounds, text-node reuse, browser-native offscreen FX content visibility and fewer forced static layers reduce rendering work. The 60 Hz animation and 20 Hz passive-graphics ceilings are unchanged. The guide frame checks whole-document focus before panic; returning to the Close button preserves held MIDI, while actual window blur still stops voices.

The final renderer's eight-tab M3 sweep is 5.02720–6.49112% CPU; all eight exceed five percent. Three alternating FX pairs have medians 6.51236% before / 5.90649% after (9.303% lower), with every pair improving. These are local headless observations, not M1 or physical frame acceptance. Twelve theme/zoom/tab comparisons preserve geometry exactly but retain small raster differences; visual approval remains deferred. See [measurements](measurements/M10_UI_PERFORMANCE.md), [focus regression](measurements/m10-ui-help-focus.json) and [current progress](../PROGRESS.md).
