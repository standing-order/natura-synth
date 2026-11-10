# Natura Synth

Survival of the Fattest. A private browser synthesizer by DJ Natural Selection.

Build Phase 1 only. SPEC.md is the source of truth; each milestone ends with human review.

Start with [PROGRESS.md](PROGRESS.md), [BUILDING](docs/BUILDING.md), [ARCHITECTURE](docs/ARCHITECTURE.md) and [DECISIONS.md](DECISIONS.md).

Milestone 6 adds the hardware panel, eight Deck tabs, compact sequencer, four-octave keyboard/Hold, SVG controls, themes, zoom and accessibility. [Play the private preview](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/) or [review all 48 visual baselines](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m6/index.html) in the owner's signed-in Chrome. [Panel guide](docs/PANEL.md), [accessibility checklist](docs/PANEL_ACCESSIBILITY.md), [effects](docs/EFFECTS.md), [sequencer](docs/SEQUENCER.md), [modulation](docs/MODULATION.md) and [MIDI](docs/MIDI.md) describe the working controls. The [listening room](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/renders/m5/index.html) and [silent speed check](https://natura-synth-git-codex-m6-panel-campus-chaos.vercel.app/benchmark.html) remain available.

[CI is green](https://github.com/standing-order/natura-synth/actions/runs/42724876176): 110 native cases, 29 unit tests, 120 Linux browser checks, 396 exact stereo pairs and the 600.192-second clock gate; all 200 five-browser local checks pass. M5 PCM and MIDI export bytes are unchanged. The M3 UI records roughly 60 RAF callbacks/s, 20 passive scope updates/s and 5.15698–6.77143% of one core; the five-percent/M1 reference is not accepted. Failed virtual-output observations, physical/device checks and complete hosted automation remain open. M6 awaits owner visual approval; M7 and Phase 2 have not started. See PROGRESS.md for source, measurements, evidence boundaries, render index and the review/listening checklist.
