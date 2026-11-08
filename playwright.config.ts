import { defineConfig, devices } from '@playwright/test';
const localURL = process.env.TEST_STATIC ? 'http://127.0.0.1:5174' : 'http://127.0.0.1:5173';
export default defineConfig({
  testDir: './tests/e2e', timeout: 30000, fullyParallel: false,
  use: { baseURL: process.env.PREVIEW_URL || localURL, storageState: process.env.PREVIEW_STORAGE_STATE || undefined, trace: 'retain-on-failure' },
  webServer: process.env.PREVIEW_URL ? undefined : { command: process.env.TEST_STATIC ? 'npm exec vite preview -- --config web/vite.config.ts --port 5174' : 'npm run dev', url: localURL, reuseExistingServer: !process.env.CI },
  projects: [
    { name: 'chromium', use: { ...devices['Desktop Chrome'], launchOptions: { args: ['--autoplay-policy=no-user-gesture-required'] } } },
    { name: 'firefox', use: { ...devices['Desktop Firefox'] } },
    { name: 'webkit', use: { ...devices['Desktop Safari'] } },
    ...(process.env.TEST_CHROME ? [{ name: 'chrome', use: { ...devices['Desktop Chrome'], channel: 'chrome' } }] : []),
    ...(process.env.EDGE_PATH ? [{ name: 'edge-portable', use: { ...devices['Desktop Edge'], launchOptions: { executablePath: process.env.EDGE_PATH } } }] : []),
    ...(process.env.TEST_EDGE ? [{ name: 'edge', use: { ...devices['Desktop Edge'], channel: 'msedge' } }] : []),
  ],
});
