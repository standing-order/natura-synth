# Documentation release tooling

Markdown in docs is authoritative. `npm run generate` expands bounded includes, regenerates every parameter entry and the 64-preset guide, and emits searchable static help. All names/ranges/defaults come from params/parameters.json. Exact recipe tables and downloadable documents are generated together; the C++ loader and renderer validate them. Generated files are committed so deployments do not need Python.

`npm run docs:check` rejects missing descriptions/tips, absent or duplicate parameter entries, stale preset labels, PDF/source hash drift, missing illustrations and wrong required page counts. CI runs it after the build. The original full notices are copied into Help > Credits and licenses.

For PDF authoring, use ReportLab 4.4.9 (BSD-3-Clause) and pypdf 6.10.0 (BSD-3-Clause) from the bundled authoring Python. Convert the existing OFL WOFF fonts to .tools/docs-fonts/{Body,Bold,Legend,Mono,Display}.ttf with fontTools 4.60.2 (MIT). Sources are Barlow 400/600, Barlow Condensed 600, IBM Plex Mono 500 and Jost 500; their dependency notices stay bundled. These are authoring tools, not application dependencies.

Run `npm run generate`, then `python3 tools/docs/build-pdfs.py` in that runtime. The seven PDFs use tokens, embedded existing fonts, outlines and deterministic timestamps. Render every page with Poppler, inspect the contact sheets and dense pages at full size, and check text/geometry before delivery. Keep review images in ignored .tools/m9-pdf-review. The metadata in docs/measurements/m9-documents.json binds each PDF to the complete source and token hash.

Illustrations use only this repository's normal Classic screenshots. The numbered panel tour labels the signal flow; it is explicitly provisional, as final design is deferred. PNG app icons are rasterized from the existing original Seed Knob SVG with safe maskable padding. Sharp 0.35.5 (Apache-2.0, bundled authoring tool) performs that conversion. Revisit illustrations after final UI approval rather than silently labeling them final.

`node tools/render-documentation.mjs` loads the eight supplied recipes through natura-render, writes 48 kHz / Ultra 8x / stereo PCM24 with natural tails, and checks non-silence, no clipping, event errors, DC and document/audio hashes. No post-render normalization or JavaScript synthesis is used. M8 retains the seeded bass-breeding and Evolve demonstrations.

`node tools/package-offline.mjs` runs after Vite. It hashes the final own-origin static files, emits offline-manifest.json and a versioned service worker. Listening WAV archives and UI-review archives remain online only. The install is atomic; redirect/opaque/hash failures discard the partial cache. Existing releases wait for every client to close. An explicit Repair offline files action re-fetches and verifies missing entries without touching user projects or IndexedDB. The help, engine workers, factory library and PDFs are all in the offline allowlist.
