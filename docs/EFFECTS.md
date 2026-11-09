# Effects rack

Milestone 5 adds Drive, Ensemble, Phaser, Delay, Reverb, EQ and Comp. Start POWER, load an Effects study and press Play effects study. Stop and hear tails releases the notes without clearing delay or reverb. Loading a study restores its canonical effect order through the same smooth transition path. The ten studies are C++ engineering fixtures; full preset/project storage remains M8.

The first five cards can be reordered by their ↕ handles or accessible earlier/later buttons. Parameter controls keep their ordinary pointer gestures; the card body is not draggable. The engine owns the order and returns the acknowledged order. EQ and Comp stay last. Every module has On and Mix; FX Bypass fades new rack input while the existing tail chain continues. POWER fades the entire output and clears histories logically at the end of its ten-millisecond ramp. All notes off is the panic path and fades FX away in ten milliseconds.

Drive provides Tube, Transistor, Tape and Fuzz, four-times oversampled nonlinear processing, tone filtering, an output trim and twenty-millisecond RMS autogain. Ensemble has two chorus characters and three-phase Strings with filtered, input-gated clock noise. Phaser selects four, eight or twelve all-pass stages with interpolated modulation, optional tempo sync and stereo phase spread/quadrature.

Delay provides Tape, BBD and Digital, synced or millisecond times, ping-pong, loop high/low-pass filters, ducking and feedback up to 115%. The bounded nonlinear feedback loop permits sustained self-oscillation. Turn feedback down or use panic to end it. Tape has continuous moving-head wow/flutter and darkened, saturated repeats; retiming bends pitch. BBD and Digital use stationary read-head crossfades for time/tempo changes. Synced divisions span 1/32 to half notes, with triplet choices; the longest is six seconds at 20 BPM.

Spring uses two or three dispersive all-pass arms, damped feedback and a seeded downward chirp/noise kick on hard transients. Plate and Hall use eight- and sixteen-line orthogonal feedback networks. Size changes crossfade stationary delay heads. Predelay, decay, damping, stereo width and Mix are independent. EQ has low/high shelves, mid frequency/gain and high/low-pass limits. Its mid frequency is a typed field so six tone controls plus Mix fit the spec's six rotary-control limit. Comp is stereo linked with a six-decibel soft knee, attack/release, ratio and makeup gain.

All parameters and ranges originate in parameters.json; the 170 shipped M4 definitions retain every field. The 58 additions support MIDI learning and parameter locks; continuous controls are modulation destinations. Global effects use the existing reference-voice master-control policy, rather than summing unrelated per-voice LFOs. The final audio path is voices → existing oversampled Master Drive → FX → Master Volume → oversampled safety limiter/DC blocker. A transparent numerical headroom guard bounds extreme pre-limiter values below +12 dBFS. When no effect is audible, the exact M4 dry path remains available.

Enable/disable and topology changes use ten-millisecond transitions. A topology transition snapshots small filter/control states, shares fixed circular histories and stores only old-path writes in a preallocated ten-millisecond overlay. Both histories remain independent without copying megabytes on the audio thread. The latest pending mode/order is applied after the current transition. Delay/reverb bypass fades input, preserving stored wet energy. A bypassed tail finishes in its existing algorithm when a new mode is prepared; that mode takes effect on re-enable. A global bypass retains the downstream tail chain.

The audio WASM heap is fixed at 64 MiB with growth disabled; FX histories allocate and touch their pages only during prepare, before POWER. Reset/panic invalidate histories by frame origin instead of clearing large buffers. The separate device-clock adapter remains fixed at 64 KiB. No rendering allocation, locks, browser callbacks or new dependency are introduced.

Render an original study offline:

```sh
build/native/natura-render --fx 9 --quality ultra --sr 48000 --seed 123 --seconds 12 --stop-at 8 --fade-out --out /tmp/living-canopy.wav
node tools/render-effects.mjs
```

The listening files stop sequencer input at eight seconds and allow four seconds of release; the final ten milliseconds use POWER fade and end at zero. There is no normalization. Long Hall and above-unity feedback may continue beyond the audition's ending. Full factory loudness matching and the designed panel remain later milestones. Measured results and unresolved hardware/listening gates belong in PROGRESS.md; no browser or native host substitutes for the open M1 reference check.
