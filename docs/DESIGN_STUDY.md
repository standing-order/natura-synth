# Strata oscillator design review

The owner selected Strata, requested dark/light appearances, then approved a design-agent revision after research into the published Pigments and Phase Plant interfaces. This is a Phase 1 revision of one oscillator section during M6 review. It does not close M6 or start M7/Phase 2.

## Current direction

One quiet etched surface replaces the separate cards, repeated crystal meshes, contour wallpaper and serial-looking vine. Its gently irregular edge and one original botanical detail carry the organic identity. Jade/charcoal and limestone/sage share the same layout and control shapes.

Five functional columns align across all three rows: Range, Tune, Shape, Width and FM/Sync/KBD. OSC 1's absent Tune position is intentionally empty. All fourteen controls remain available, with 48px rotaries and the existing native targets and gestures.

Base values use neutral pointers and inner arcs. Bipolar Tune has a metadata-derived zero reference; Range ticks derive from its actual options. Real modulation retains the distinct green outer arc and live dot. There are no arbitrary leaf thresholds or fabricated waveform animations.

Typography uses self-hosted Jost Medium 18px for the heading, Barlow 12px labels/waveform names and IBM Plex Mono 11px numbers. Static numeric readouts omit units and use up to two decimal places. Full accessible values, tooltips and the existing shared LCD remain unchanged; parameter names/ranges come from generated metadata. Abbreviations such as FM and KBD are retained.

## Appearance and interaction

Open `/?design=strata&appearance=dark` or `/?design=strata&appearance=light`. Use the DARK/LIGHT switch beside the heading or Settings → Strata appearance. The preference survives reloads; explicit appearance links override it. In-place review changes update the URL and preserve sound values and modulation. High Contrast remains a separate flat display mode.

The normal route retains the original panel. Canopy and Rhizome remain archived review concepts under their existing design routes and the Settings selector. Other panel sections have not been redesigned.

## Design review and validation

The design agent inspected the section at 100% and 200% in both modes. Its actual-size readout measurements were:

| Readout | Rendered width | Available column |
| --- | ---: | ---: |
| Narrow pulse | 68.26px | 76px |
| FM 3.99 | 26.41px | 64px |
| Tune -6.99 | 33px | 56px |

Browser checks additionally verify column alignment, long readout bounds, actual rendered label contrast, neutral value versus modulation strokes, native gestures/typed/reset/keyboard controls, concept/mode switching, saved preferences, explicit links, hit bounds, 75–200% Fit, High Contrast and reduced motion.

The unchanged palettes have text/background minima of 6.14375:1 dark and 4.81366:1 light. Palette unit checks also cover pointer/cap contrast. M1, physical-device and the prior UI CPU-budget gates remain open; no new performance acceptance is claimed.

## Reference lessons

- [Pigments' official overview](https://www.arturia.com/products/software-instruments/pigments/overview): visual priority for sound representations and coherent modulation-color identity.
- [Phase Plant's published documentation](https://kilohearts.com/docs/phase_plant): quiet repeated controls and clear functional organization. The inspected overview image labels itself v2.0.6; this was published-interface research, not an installed-release usability test.

These informed hierarchy and interaction clarity. No reference artwork, layout or branding was copied. The owner's earlier [directional reference](https://claude.ai/artifact/NVHYJVSQpt4nRvUjomAF7r) supplied organic/technical cues and was not adopted wholesale.

## Captures and scope

Seventeen captures and hashes live in `docs/screens/organic-study/index.json`. `strata-modes.png` shows the untouched dark/light pair. `strata-modulated-modes.png` shows a real engine-assigned LFO 1 → OSC 1 Width route and held C3; host audio is muted during capture. Regenerate with `node tools/capture-organic-study.mjs` against the built preview on port 5174.

All added visual values live in `brand/tokens.json`. No dependencies, C++ sound/clock/patch logic, parameter schema or animation loop changed. Existing M5 listening renders remain the sound reference. Wider visual rollout and full milestone acceptance await owner review.
