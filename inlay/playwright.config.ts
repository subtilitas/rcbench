import { defineConfig, devices } from '@playwright/test';

// One browser, Chromium. The server is `vite preview` on the built page, on
// port 4176 (E2E_PORT names another).
//
// desktop            1280 x 800px, mouse, English, light         e2e/inlay.spec.ts
// pixel-en           Pixel 7, 412 x 839px, touch, English, light  e2e/phone.spec.ts
// pixel-de           Pixel 7, touch, German, dark
// iphone-en          iPhone 13, 390 x 664px, touch, English, dark
// iphone-de          iPhone 13, touch, German, light
// pixel-landscape    Pixel 7 landscape, 863 x 360px, touch, English, light
// pixel-small        Pixel 7 at 360 x 640px, touch, German, light
//
// The phone profiles run in Chromium (the touch is real touch input through
// the DevTools protocol); the iPhone profile is its size, pixel ratio and
// user agent, not Safari's engine.

/** A device profile without its default browser, which `browserName` sets. */
const phone = (name: string): Record<string, unknown> => {
  const { defaultBrowserType: _unused, ...rest } = devices[name] as Record<string, unknown>;
  return rest;
};

const port = Number(process.env.E2E_PORT ?? 4176);
const base = `http://localhost:${port}/rcbench/inlay/`;

export default defineConfig({
  testDir: 'e2e',
  fullyParallel: true,
  workers: 4,
  retries: 0,
  forbidOnly: !!process.env.CI,
  reporter: process.env.CI ? [['list'], ['github']] : 'list',
  use: {
    baseURL: base,
    browserName: 'chromium',
    trace: 'retain-on-failure',
    screenshot: 'only-on-failure',
  },
  projects: [
    { name: 'desktop', testMatch: 'inlay.spec.ts', use: { viewport: { width: 1280, height: 800 }, locale: 'en-GB', colorScheme: 'light' } },
    { name: 'pixel-en', testMatch: 'phone.spec.ts', use: { ...phone('Pixel 7'), locale: 'en-GB', colorScheme: 'light' } },
    { name: 'pixel-de', testMatch: 'phone.spec.ts', use: { ...phone('Pixel 7'), locale: 'de-DE', colorScheme: 'dark' } },
    { name: 'iphone-en', testMatch: 'phone.spec.ts', use: { ...phone('iPhone 13'), locale: 'en-US', colorScheme: 'dark' } },
    { name: 'iphone-de', testMatch: 'phone.spec.ts', use: { ...phone('iPhone 13'), locale: 'de-DE', colorScheme: 'light' } },
    { name: 'pixel-small', testMatch: 'phone.spec.ts', use: { ...phone('Pixel 7'), viewport: { width: 360, height: 640 }, locale: 'de-DE', colorScheme: 'light' } },
    { name: 'pixel-landscape', testMatch: 'phone.spec.ts', use: { ...phone('Pixel 7 landscape'), locale: 'en-GB', colorScheme: 'light' } },
  ],
  webServer: {
    command: `"${process.execPath}" node_modules/vite/bin/vite.js preview --port ${port} --strictPort`,
    url: base,
    reuseExistingServer: !process.env.CI,
    timeout: 30_000,
  },
});
