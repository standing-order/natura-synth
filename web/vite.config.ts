import { defineConfig } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { fileURLToPath } from 'node:url';
const isolatedHeaders = { 'Cross-Origin-Opener-Policy': 'same-origin', 'Cross-Origin-Embedder-Policy': 'require-corp' };
export default defineConfig({
  root: 'web', plugins: [svelte()], worker: { format: 'es' },
  server: { host: '127.0.0.1', port: 5173, strictPort: true, headers: isolatedHeaders },
  preview: { host: '127.0.0.1', port: 4173, strictPort: true, headers: isolatedHeaders },
  build: { target: 'es2022', rollupOptions: { input: { main: fileURLToPath(new URL('./index.html', import.meta.url)), benchmark: fileURLToPath(new URL('./benchmark.html', import.meta.url)) } } },
});
