# Preview deployment

Vercel is the selected host. All milestone URLs are previews. Do not use --prod.

The generated WASM binary is intentionally ignored by Git and lives in web/public/engine/. Both clean hosting builds and CI run tools/build-preview.sh to install the pinned toolchain locally, compile the C++ source into WASM and build the web bundle.

Prepare and deploy with the Vercel CLI:

```sh
vercel pull --yes --environment=preview
vercel build
vercel deploy --prebuilt --environment=preview
```

Vercel serves web/dist using the COOP same-origin and COEP require-corp headers in vercel.json. Keep fonts, WASM and worklet files on the same origin. Verify the HTML, WASM and worklet responses, then check crossOriginIsolated in the page.

Disable the project's preview feedback toolbar. Its external injection conflicts with COEP in WebKit; the app itself loads every runtime asset from its own origin.

An unlisted preview URL is allowed by SPEC.md section 2.2. It is not an authentication boundary. If project deployment protection is enabled, retain it. Never weaken protection to make a test pass.

GitHub Actions runs complete Foundation verification. The Vercel Git integration builds branch previews from the same source. No Vercel token is stored in GitHub Actions. Do not create a production deployment as part of milestone review.

Vercel automatically assigned the project's first deployment to production despite its preview build. That initial deployment was removed after an explicit preview replacement was verified. The project retains Vercel Authentication protection. Use an explicit preview environment, and inspect the returned environment before reporting a link.

For authenticated browser checks, use normal Vercel sign-in through an available interactive browser. Earlier automation-bypass and saved-authentication attempts were rejected by automatic approval review; do not retry them without explicit authorization. Keep site protection unchanged. Until normal hosted interaction can be checked, report that limitation separately from local automation and deployment metadata.

## M9 offline release behavior

Deploy the complete build, including `sw.js`, `offline-manifest.json`, `manifest.webmanifest`, icons and `help/`. Retain the existing COOP/COEP headers. The worker copies original verified responses so offline navigation keeps cross-origin isolation. Its manifest changes with release bytes. Auth redirects and opaque/hash-mismatched responses fail installation and remove the partial cache; do not cache the Vercel sign-in page.

A private preview requires a normal online sign-in on its first visit. Ready offline applies to the same address, browser and profile's local copy; a new deployment origin needs another complete download. This feature does not modify site access settings or authorize preview-bypass credentials. Continue normal CLI deployment/metadata checks only. Full authenticated hosted interaction automation remains open.

An updated worker waits for every existing Natura client to close. Tell testers to save their project and recording, turn POWER off, close all app/tab windows and reopen. Never force a reload in a playing session. Settings > Repair offline files re-downloads missing cached assets with exact release-hash checks; it preserves projects. Browser/library ZIP exports remain essential because site storage may be cleared or evicted. Every preview deployment gets a CHANGELOG entry; keep failed CI/output observations in the engineering evidence.

For the Windows Chrome and Edge 156 update test, close every Natura window and pause a few seconds before reopening. The update activated after a pause and after a full browser restart. An immediate reopen can keep the old worker in control or stall the first navigation. [Windows activation observations](measurements/m10-help-offline-review.json).
