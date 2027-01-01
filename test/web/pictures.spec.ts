import { expect, test } from '@playwright/test';
import { join } from 'node:path';

// The picture of the Wi-Fi page that docs/FirstLogs.md shows with numbers on
// it (hardware/carrier/menu_first_pictures.py): docs/img/web-logs.png and
// docs/img/de/web-logs.png, 1024 x 600 pixels, the size of a panel screen.
// WEB_PICTURES names the folder docs/img; without it nothing is written and
// the test is skipped.

const out = process.env.WEB_PICTURES;

for (const lang of ['en', 'de'] as const) {
  test(`the picture of the card page, ${lang}`, async ({ page, request }) => {
    test.skip(!out, 'WEB_PICTURES names no folder');
    await page.setViewportSize({ width: 1024, height: 600 });
    expect((await request.post('/__mock/reset', { data: { lang, logs: 0 } })).ok()).toBe(true);
    const names = ['MOTOR001', 'MOTOR002', 'SUPPL003', 'SERVO004', 'SERVO005', 'SUPPL006', 'SERVO007', 'SERVO008'];
    for (const [k, name] of names.entries()) {
      const text = 't_ms,current\n'.padEnd(61000 + 9000 * k, '0,0.120\n');
      const r = await request.post('/__mock/put', { data: { path: `BENCH/LOGS/${name}.CSV`, text } });
      expect(r.ok()).toBe(true);
    }
    await page.goto('/');
    await expect(page.locator('#fm .pane').first().locator('tr.sel .n')).toHaveText('SERVO008.CSV');
    await expect(page.locator('#fm .pane').nth(1).locator('tr.sel')).toHaveCount(1);
    // The panes at the top, with room below the buttons for a number.
    await page.addStyleTag({ content: 'body { padding-bottom: 600px }' });
    await page.locator('#fm .panes').evaluate((el) => scrollBy(0, el.getBoundingClientRect().top - 8));
    await page.screenshot({ path: join(out!, lang === 'de' ? 'de' : '', 'web-logs.png') });
  });
}
