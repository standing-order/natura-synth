# Panel UI

## Phase 1 instrument candidate

On a first visit, choose a sound and click **Play a Demo** to hear its pattern in Perform. **Browse Presets** works before power. **Power & load** loads the selection. Open instrument goes to the panel without starting audio or asking for MIDI access. Tips opened again from Settings audition the current patch without replacing it.

**Design** and **Perform** share one engine and keep the keyboard, transport, output and eight Deck tabs in place. The view button names the view it opens. Perform brings the four named macros, cutoff, emphasis, filter contour and DNA under large dials. The illustration varies by sound family. The trace uses the most recent 32 engine samples, with automatic scaling for visibility. Read level on the separate meter. In Design, the contour diagrams show the positions of the envelope controls.

The 1280 × 800 canvas retains the 48-pixel top bar, 36-pixel transport, 380-pixel panel, 244-pixel Deck and 92-pixel keyboard. The engraved rails are 36 pixels wide. Design follows the signal from Controllers through the Oscillator Bank, Mixer and Modifiers to Output. Keyboard labels come from the engine mapping. Hold and a physical sustain pedal coexist in C++. Panic and power off clear Hold.

Drag a knob vertically or horizontally. Shift-drag or right-drag adjusts at one tenth speed. Wheel changes its value; double-click restores the schema default. Cmd/Ctrl-click opens numeric entry in physical units. Set/Cancel/Escape return focus, and a click elsewhere dismisses the draft. Hover for 600 ms to see the full name, value/unit and explanation. Right-click or the configure button opens existing modulation, macro, MIDI-learn and lock actions. The full names, ranges and defaults come from parameters.json; shortened legends are display metadata only.

The sequencer shows sixteen steps per page. Edit pitch and lanes directly, then open the selected step to adjust locks. The effects strip shows the complete order. Select a processor to bring it into view. Reorder with its grip or arrows. A Mix thumb keeps its native drag. In Modulation, drag a source onto a control or pick the destination from a jack. The full matrix remains available.

**Sounds** opens a searchable library with 64 factory presets. Arrow keys move between results. Enter loads the selected sound when powered. The Browser keeps its search, second parent and generated variations while another Deck tab is in use. The heart marks a library item as a favorite. Use Save & files to keep edits.

Settings offers Strata, Strata Light, Classic, Night and High Contrast, Fit and 75–200% manual zoom, Fullscreen and Reduce Motion. Display choices persist locally. At 960 × 600 the panel fits at 75%. Narrower screens show a larger-screen notice. Reduced motion suppresses scope and lamp animation. High Contrast removes illustrated textures.

Sound, timing, note names/banks, held-note state and all patch decisions stay in C++. The UI communicates only through EngineBridge. Four fixed held-note masks append to telemetry without moving existing offsets. One RAF loop updates cached canvas/SVG/DOM nodes without layout reads; static values change only when telemetry changes.

## Review artifacts

Run `CAPTURE_CHANNEL=chrome npm run capture:panel` against the local built preview on port 5174. The muted capture checks the package version and panel dimensions. It writes 90 review images and their hashes to `renders/m10/instrument/`. Each theme has all eight Design tabs and Perform at 100% and 200%. Historical M6 screens remain in `docs/screens/m6/`. Only the explicit `--icons` option regenerates app icons.

## Scope and remaining acceptance

The updated screenshots are for owner review. The [acceptance ledger](M10_ACCEPTANCE.md) tracks approval, accessibility checks, reference CPU, real output and MIDI work. The earlier measurements below belong to the builds described in each section.

## Rendering cadence and evidence limits

Controls, held-key/voice indicators and playheads share one RAF with a 60 Hz ceiling. Passive scope, modulation dots, source bars and peak graphics have a 20 Hz ceiling inside that loop. The fixed hardware regions cache separately; static knob SVG art and shadows are separate from live overlays. Source meters use compositor transforms. Under a modal dialog the background graphics pause, while telemetry, MIDI I/O, clock calibration and the foreground editor/diagnostics continue. A powered-on regression checks frozen background scope with advancing engine frames; the first-run no-audio case continues to require zero AudioContexts and MIDI requests.

The eight-tab M3 report records approximately 60 RAF callbacks and 20 scope updates per second, with **5.15698–6.77143%** main-thread CPU. Every measured CPU value is above five percent; no reference CPU pass is claimed. The owner explicitly kept unavailable M1 testing open. Headless callback cadence does not establish physical display delivery. The report retains raw CDP ThreadTime CPU separately from TaskDuration wall time, sampled musical voice counts and the independent audio-clock/output observations. See `docs/measurements/m6-ui-profile-2026-11-09.json`.

## M10 rendering and focus pass · 2026-11-12

The scope now draws the same C++ samples on a contained canvas over its static SVG frame. Canvas resolution follows theme, viewport and panel zoom outside the RAF loop. Separate SVG roots carry the live modulation circles, with knob rotation around the viewport center. Fixed region bounds, text-node reuse, browser-native offscreen FX content visibility and fewer forced static layers reduce rendering work. The 60 Hz animation and 20 Hz passive-graphics ceilings are unchanged. The guide frame checks whole-document focus before panic; returning to the Close button preserves held MIDI, while actual window blur still stops voices.

The final renderer's eight-tab M3 sweep is 5.02720–6.49112% CPU; all eight exceed five percent. Three alternating FX pairs have medians 6.51236% before / 5.90649% after (9.303% lower), with every pair improving. These are local headless observations, not M1 or physical frame acceptance. Twelve theme/zoom/tab comparisons preserve geometry exactly but retain small raster differences; visual approval remains deferred. See [measurements](measurements/M10_UI_PERFORMANCE.md), [focus regression](measurements/m10-ui-help-focus.json) and [current progress](../PROGRESS.md).
