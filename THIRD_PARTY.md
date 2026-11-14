# Third-party software

Generated from the exact package-lock.json inventory. Run node tools/check-licenses.mjs --write after dependency review.

Full portable npm license/copyright notices are bundled in docs/licenses/npm-notices.txt. OS-specific optional build binaries are inventoried below; they are not distributed with the app.

## Native and development tools

| Component | Version | License / notice |
| --- | --- | --- |
| Catch2 | 3.8.1 | BSL-1.0; Copyright Catch2 authors; docs/licenses/Catch2.txt |
| MTS-ESP client (optional native tuning relay) | f214739b8832e7f297cb9970d0c0efbf783f1462 | 0BSD; Copyright 2021 ODDSound Ltd.; original notices in third_party/mts-esp/libMTSClient.h and .cpp |
| Emscripten | 4.0.23 | MIT / NCSA; Copyright Emscripten authors; compiler includes LLVM Apache-2.0 with LLVM exception |
| CMake | 4.4.4 locally, >=3.24 supported | BSD-3-Clause; Copyright Kitware and contributors |
| Ninja | 1.13.2 locally | Apache-2.0; Copyright Google and contributors |
| ReportLab (PDF authoring only) | 4.4.9 | BSD-3-Clause; Copyright ReportLab Inc.; upstream license in bundled runtime |
| pdfplumber (PDF geometry only) | 0.11.9 | MIT; Copyright pdfplumber contributors; bundled verification tool |
| pypdf (PDF verification only) | 6.10.0 | BSD-3-Clause; Copyright pypdf contributors; bundled authoring tool |
| Sharp (icon/screenshot authoring only) | 0.35.5 | Apache-2.0; Copyright Sharp contributors; bundled authoring tool |
| fontTools (font conversion only) | 4.60.2 | MIT; Copyright fontTools authors; existing OFL fonts retain their original notices |
| Python | >=3.10 | PSF-2.0; Copyright Python Software Foundation |
| NumPy (offline filter design only) | 2.5.4 | BSD-3-Clause; Copyright NumPy Developers |
| SciPy (offline filter design only) | 1.18.1 | BSD-3-Clause; Copyright SciPy Developers |
| Node.js | >=22.12 | MIT and bundled third-party notices; Copyright Node.js contributors |
| Vercel CLI | 65.12.1 | Apache-2.0; Copyright Vercel |
| GitHub checkout / setup-node / upload-artifact actions | v4 | MIT; Copyright GitHub |

These development tools retain their upstream notices in their installations and are not shipped as application assets. The original test tone and all application code are authored for this project. No third-party audio is used.

## Locked npm packages

Every dependency, including transitive and optional packages, has an entry.

| Package | Version | License | Use |
| --- | --- | --- | --- |
| @esbuild/aix-ppc64 | 0.28.2 | MIT | Development |
| @esbuild/android-arm | 0.28.2 | MIT | Development |
| @esbuild/android-arm64 | 0.28.2 | MIT | Development |
| @esbuild/android-x64 | 0.28.2 | MIT | Development |
| @esbuild/darwin-arm64 | 0.28.2 | MIT | Development |
| @esbuild/darwin-x64 | 0.28.2 | MIT | Development |
| @esbuild/freebsd-arm64 | 0.28.2 | MIT | Development |
| @esbuild/freebsd-x64 | 0.28.2 | MIT | Development |
| @esbuild/linux-arm | 0.28.2 | MIT | Development |
| @esbuild/linux-arm64 | 0.28.2 | MIT | Development |
| @esbuild/linux-ia32 | 0.28.2 | MIT | Development |
| @esbuild/linux-loong64 | 0.28.2 | MIT | Development |
| @esbuild/linux-mips64el | 0.28.2 | MIT | Development |
| @esbuild/linux-ppc64 | 0.28.2 | MIT | Development |
| @esbuild/linux-riscv64 | 0.28.2 | MIT | Development |
| @esbuild/linux-s390x | 0.28.2 | MIT | Development |
| @esbuild/linux-x64 | 0.28.2 | MIT | Development |
| @esbuild/netbsd-arm64 | 0.28.2 | MIT | Development |
| @esbuild/netbsd-x64 | 0.28.2 | MIT | Development |
| @esbuild/openbsd-arm64 | 0.28.2 | MIT | Development |
| @esbuild/openbsd-x64 | 0.28.2 | MIT | Development |
| @esbuild/openharmony-arm64 | 0.28.2 | MIT | Development |
| @esbuild/sunos-x64 | 0.28.2 | MIT | Development |
| @esbuild/win32-arm64 | 0.28.2 | MIT | Development |
| @esbuild/win32-ia32 | 0.28.2 | MIT | Development |
| @esbuild/win32-x64 | 0.28.2 | MIT | Development |
| @fontsource/barlow | 5.3.0 | OFL-1.1 | Runtime/assets |
| @fontsource/barlow-condensed | 5.3.0 | OFL-1.1 | Runtime/assets |
| @fontsource/ibm-plex-mono | 5.3.0 | OFL-1.1 | Runtime/assets |
| @fontsource/jost | 5.3.0 | OFL-1.1 | Runtime/assets |
| @jridgewell/gen-mapping | 0.3.13 | MIT | Runtime/assets |
| @jridgewell/remapping | 2.3.5 | MIT | Runtime/assets |
| @jridgewell/resolve-uri | 3.1.2 | MIT | Runtime/assets |
| @jridgewell/sourcemap-codec | 1.6.0 | MIT | Runtime/assets |
| @jridgewell/trace-mapping | 0.3.31 | MIT | Runtime/assets |
| @playwright/test | 1.65.0 | Apache-2.0 | Development |
| @rollup/rollup-android-arm-eabi | 4.68.0 | MIT | Development |
| @rollup/rollup-android-arm64 | 4.68.0 | MIT | Development |
| @rollup/rollup-android-x64 | 4.68.0 | MIT | Development |
| @rollup/rollup-darwin-arm64 | 4.68.0 | MIT | Development |
| @rollup/rollup-darwin-x64 | 4.68.0 | MIT | Development |
| @rollup/rollup-freebsd-arm64 | 4.68.0 | MIT | Development |
| @rollup/rollup-freebsd-x64 | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-arm-gnueabihf | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-arm-musleabihf | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-arm64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-arm64-musl | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-loong64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-loong64-musl | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-ppc64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-ppc64-musl | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-riscv64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-riscv64-musl | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-s390x-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-x64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-linux-x64-musl | 4.68.0 | MIT | Development |
| @rollup/rollup-openbsd-x64 | 4.68.0 | MIT | Development |
| @rollup/rollup-openharmony-arm64 | 4.68.0 | MIT | Development |
| @rollup/rollup-win32-arm64-msvc | 4.68.0 | MIT | Development |
| @rollup/rollup-win32-ia32-msvc | 4.68.0 | MIT | Development |
| @rollup/rollup-win32-x64-gnu | 4.68.0 | MIT | Development |
| @rollup/rollup-win32-x64-msvc | 4.68.0 | MIT | Development |
| @sveltejs/acorn-typescript | 1.0.13 | MIT | Runtime/assets |
| @sveltejs/load-config | 0.2.3 | MIT | Development |
| @sveltejs/vite-plugin-svelte | 6.2.4 | MIT | Development |
| @sveltejs/vite-plugin-svelte-inspector | 5.0.2 | MIT | Development |
| @types/chai | 5.2.3 | MIT | Development |
| @types/deep-eql | 4.0.2 | MIT | Development |
| @types/estree | 1.0.10 | MIT | Runtime/assets |
| @types/node | 24.10.0 | MIT | Development |
| @vitest/mocker | 5.1.0 | MIT | Development |
| magic-string | 1.4.5 | MIT | Development |
| @vitest/spy | 5.1.0 | MIT | Development |
| acorn | 8.19.0 | MIT | Runtime/assets |
| aria-query | 5.3.1 | Apache-2.0 | Runtime/assets |
| assertion-error | 2.0.1 | MIT | Development |
| axobject-query | 4.1.0 | Apache-2.0 | Runtime/assets |
| chai | 6.3.0 | MIT | Development |
| chokidar | 4.0.3 | MIT | Development |
| clsx | 2.1.1 | MIT | Runtime/assets |
| deepmerge | 4.3.1 | MIT | Development |
| devalue | 5.9.4 | MIT | Runtime/assets |
| es-module-lexer | 2.3.2 | MIT | Development |
| esbuild | 0.28.2 | MIT | Development |
| esm-env | 1.2.2 | MIT | Runtime/assets |
| esrap | 2.4.0 | MIT | Runtime/assets |
| estree-walker | 3.0.3 | MIT | Development |
| expect-type | 1.4.0 | Apache-2.0 | Development |
| fdir | 6.5.0 | MIT | Development |
| fsevents | 2.3.3 | MIT | Development |
| is-reference | 3.0.3 | MIT | Runtime/assets |
| locate-character | 3.0.0 | MIT | Runtime/assets |
| magic-string | 0.30.21 | MIT | Runtime/assets |
| mri | 1.2.0 | MIT | Development |
| nanoid | 3.3.20 | MIT | Development |
| obug | 2.2.1 | MIT | Development |
| picocolors | 1.1.1 | ISC | Development |
| picomatch | 4.0.7 | MIT | Development |
| playwright | 1.65.0 | Apache-2.0 | Development |
| playwright-core | 1.65.0 | Apache-2.0 | Development |
| postcss | 8.5.32 | MIT | Development |
| readdirp | 4.1.2 | MIT | Development |
| rollup | 4.68.0 | MIT | Development |
| sade | 1.8.1 | MIT | Development |
| source-map-js | 1.2.2 | BSD-3-Clause | Development |
| std-env | 4.3.0 | MIT | Development |
| svelte | 5.57.3 | MIT | Runtime/assets |
| svelte-check | 4.7.8 | MIT | Development |
| tinybench | 6.2.3 | MIT | Development |
| tinyexec | 1.3.1 | MIT | Development |
| tinyglobby | 0.2.17 | MIT | Development |
| typescript | 6.0.3 | Apache-2.0 | Development |
| undici-types | 7.16.0 | MIT | Development |
| vite | 7.3.7 | MIT | Development |
| vitefu | 1.1.3 | MIT | Development |
| vitest | 5.1.0 | MIT | Development |
| magic-string | 1.4.5 | MIT | Development |
| obug | 3.0.0 | MIT | Development |
| why-is-node-running | 3.2.1 | MIT | Development |
| zimmerframe | 1.1.5 | MIT | Runtime/assets |
