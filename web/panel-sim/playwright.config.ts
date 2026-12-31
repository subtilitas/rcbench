// One browser, Chromium, against the build of build.sh in out/. The server
// is e2e/serve.ts on port 4176 (E2E_PORT names another).
//
// desktop  1280 x 800px, English
// phone    360 x 740px, German, dark, touch

import { defineConfig } from '@playwright/test';

const port = Number(process.env.E2E_PORT ?? 4176);
const base = `http://127.0.0.1:${port}/rcbench/panel-sim/`;

export default defineConfig({
  testDir: 'e2e',
  fullyParallel: true,
  workers: 4,
  retries: 0,
  forbidOnly: !!process.env.CI,
  timeout: 90_000,
  reporter: process.env.CI ? [['list'], ['github']] : 'list',
  use: {
    baseURL: base,
    browserName: 'chromium',
    trace: 'retain-on-failure',
    screenshot: 'only-on-failure',
  },
  projects: [
    { name: 'desktop', use: { viewport: { width: 1280, height: 800 }, locale: 'en-GB', colorScheme: 'light' } },
    { name: 'phone', use: { viewport: { width: 360, height: 740 }, locale: 'de-DE', colorScheme: 'dark', hasTouch: true, isMobile: true } },
  ],
  webServer: {
    command: `"${process.execPath}" e2e/serve.ts ${port}`,
    url: base,
    reuseExistingServer: !process.env.CI,
    timeout: 30_000,
  },
});
