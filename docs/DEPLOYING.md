# Preview deployment

Vercel is the selected host. All milestone URLs are previews. Do not use --prod.

The generated WASM binary is intentionally ignored by Git and lives in web/public/engine/. Both clean hosting builds and CI run tools/build-preview.sh to install the pinned toolchain locally, compile the C++ source into WASM and build the web bundle.

Prepare and deploy with the Vercel CLI:

```sh
vercel pull --yes --environment=preview
vercel build
vercel deploy --prebuilt
```

Vercel serves web/dist using the COOP same-origin and COEP require-corp headers in vercel.json. Keep fonts, WASM and worklet files on the same origin. Verify the HTML, WASM and worklet responses, then check crossOriginIsolated in the page.

An unlisted preview URL is allowed by SPEC.md section 2.2. It is not an authentication boundary. If project deployment protection is enabled, retain it. Never weaken protection to make a test pass.

GitHub Actions runs complete Foundation verification. The Vercel Git integration builds branch previews from the same source. No Vercel token is stored in GitHub Actions. Do not create a production deployment as part of milestone review.
