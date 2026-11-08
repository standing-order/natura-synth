# Milestone 0 listening renders

Foundation diagnostic audio only. No synth voice or musical pattern is implemented yet.

- [foundation-220.wav](foundation-220.wav): 2 seconds, 220 Hz, stereo float32 WAV at 48 kHz, peak about -14 dBFS. Listen for a steady, quiet tone without crackles. The start uses the same C++ POWER ramp as the browser.

In the preview, flip POWER and try the test frequency and master volume. Listen for a quiet fade in/out, silence at zero volume, and a smooth frequency sweep.

Native/WASM parity is bit-identical at 44.1, 48, 96 and 192 kHz on the local macOS build. Full synth performance and listening review belong to later milestones.
