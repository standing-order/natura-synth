# Panel accessibility checklist

Milestone 6 implementation: SPEC 8.10–8.13 and 12.2. Automated checks are run against the built preview; they do not establish a manual screen-reader or physical-device pass.

| Check | Evidence and boundary |
| --- | --- |
| Accessible name, role and value | Native ranges/selects/checkboxes/buttons retain full schema names; ranges provide physical-unit aria-valuetext. Read-only scope/clip, source meters and held piano keys expose named states. Decorative duplicate values are aria-hidden and transport output disables repeated live announcements; native controls retain their full values. The parameter audit finds all 228 schema controls across the panel, eight tabs and Settings/Diagnostics; none are lost. |
| Keyboard operation | Deck tabs support arrows/Home/End; all control inputs retain native keyboard adjustment. Computer note entry excludes text fields. Context configuration and the detailed step editor retain existing keyboard paths. |
| Numeric entry | Cmd/Ctrl-click, physical-unit bounds, Set/Cancel/Escape, outside dismissal and returned focus pass in Chromium, Firefox and WebKit, including after modulation dragging and at the right-edge Volume control. |
| Focus and dialogs | Two-pixel amber token outline. Settings, first-run, About, shortcuts and step editor use native dialogs with explicit Tab trapping. Underlying content is aria-hidden while a modal is active. Closing nested first-run tips returns to Settings. Background animation pauses while the modal is active, and the engine-frame counter keeps advancing. |
| Target size | The automated base-canvas check requires visible panel buttons, inputs and selects to be at least 24 × 24 logical pixels at 100%, including black piano-key hit boxes. This does not promise that size after a manual 75% scale. |
| Tooltips | Full name/value/unit and explanation after 600 ms. Manual popover escapes panel clipping and clamps to the viewport; no musical behavior depends on hovering. |
| Color and state | All text/semantic color pairs on panel, raised and LCD backgrounds pass 4.5:1. Lowest measured tested pair: Classic 5.21323:1 (alert/raised), Night 5.56838:1 (alert/raised), High Contrast 11.46213:1 (active/black). Wood uses primary text only. Active controls also use position, outline, text or pressed state. |
| Reduced motion | Both system preference and saved Reduce Motion toggle disable scope/lamp motion. High Contrast uses flat black cheeks and removes brushed/grain textures. |
| Zoom and window | Exact 1280 × 800 and 960 × 600 fit; 75–200% manual zoom with reachable scroll bounds. Theme/zoom/motion preferences survive reload. Phone layout shows a larger-screen message and a sound-off action if audio was already on. |
| No unsolicited permissions | Initial page/tips create no AudioContext and request no MIDI. POWER / Play Demo / Connect MIDI are explicit actions. |
| Pointer and alternatives | Horizontal/vertical/fine/right drag, wheel, double-click reset, typed values, source dragging and context copy/paste are exercised. All seven Mix sliders retain continuous native drags; rack handles and earlier/later buttons provide reorder alternatives. |

Still open: owner visual approval of the 48 baselines; manual VoiceOver/NVDA reading order and audible announcements; physical MIDI/MPE/audio interfaces and target M1/Windows hardware. No conformance certification is claimed. Remaining future-feature shortcuts are not advertised as working actions.
