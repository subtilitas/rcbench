// The viewer in the browser: a file picked and a file dropped, the run's
// summary and lanes, the cursor by pointer and keys, zoom by keys, wheel
// and FIT, a column switched off, a SERVO run of 27 columns with its
// `event` column, and a file the reader refuses.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { attr, num, span, win } from './plot.ts';

const ROOT = fileURLToPath(new URL('../../', import.meta.url));
const MG90S = `${ROOT}test/host/fixtures/servo-mg90s.csv`;
const MOTOR = `${ROOT}viewer/test/cases/MOTOR042_kv1200.CSV`;
const WIDE = `${ROOT}viewer/test/cases/wide-65.csv`;
const SERVO27 = `${ROOT}viewer/test/cases/SERVO013.CSV`;

const cursor = (page: Page): Promise<number> => num(page, 'cursor');

/** The window of the whole run, once the graph is drawn. */
const fullWindow = async (page: Page): Promise<[number, number]> => {
  await expect.poll(() => span(page)).toBeGreaterThan(0);
  return win(page);
};

test.beforeEach(async ({ page }) => {
  await page.goto('./');
});

test('a picked file shows its summary, kind and preset columns', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(MG90S);
  const de = info.project.name === 'phone';
  await expect(page.locator('#summary')).toContainText(de ? '870 ZEILEN' : '870 ROWS');
  await expect(page.locator('#summary')).toContainText(de ? 'AUTOMATISCHER TEST' : 'AUTOMATIC TEST');
  // The ATEST preset: command, current, voltage (the file has no angle).
  await expect(page.locator('#table tbody tr')).toHaveCount(3);
  await expect(page.locator('#table tbody tr').first()).toContainText('command');
  await expect(page.locator('#table tbody tr').first()).toContainText('1500us');
  await expect.poll(() => cursor(page)).toBe(0);
  const [x0, x1] = await fullWindow(page);
  expect(x0).toBe(0);
  expect(x1).toBeGreaterThan(90);
});

test('a dropped file opens', async ({ page }) => {
  const bytes = readFileSync(MOTOR).toString('latin1');
  const handle = await page.evaluateHandle((text) => {
    const dt = new DataTransfer();
    const u8 = Uint8Array.from(text, (c) => c.charCodeAt(0));
    dt.items.add(new File([u8], 'MOTOR042_kv1200.CSV', { type: 'text/csv' }));
    return dt;
  }, bytes);
  await page.locator('#drop').dispatchEvent('drop', { dataTransfer: handle });
  await expect(page.locator('#summary')).toContainText('MOTOR042_kv1200.CSV');
  await expect(page.locator('#summary')).toContainText(/MOTOR RUN|MOTOR-LAUF/);
  await expect(page.locator('#table tbody tr')).toHaveCount(4);
  await expect(page.locator('#table tbody tr').nth(1)).toContainText('rpm');
});

test('the cursor follows the pointer and the arrow keys', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(MG90S);
  await page.locator('#plot').scrollIntoViewIfNeeded();
  const box = (await page.locator('#plot').boundingBox())!;
  if (info.project.name === 'desktop') {
    await page.mouse.move(box.x + box.width / 2, box.y + 40);
  } else {
    await page.touchscreen.tap(box.x + box.width / 2, box.y + 40);
  }
  await expect.poll(() => cursor(page)).toBeGreaterThan(300);
  const mid = await cursor(page);
  expect(mid).toBeGreaterThan(300);
  expect(mid).toBeLessThan(570);
  await page.locator('#plot').focus();
  await page.keyboard.press('ArrowRight');
  await expect.poll(() => cursor(page)).toBe(mid + 1);
  await page.keyboard.press('Shift+ArrowLeft');
  await expect.poll(() => cursor(page)).toBe(mid - 9);
  await page.locator('#k-left').click();
  await expect.poll(() => cursor(page)).toBe(mid - 10);
  await expect(page.locator('#where')).toContainText(`${mid - 9}`);
});

test('zoom halves and doubles the window around the cursor, FIT shows the run', async ({ page }) => {
  await page.locator('#file').setInputFiles(MG90S);
  const [f0, f1] = await fullWindow(page);
  await page.locator('#plot').focus();
  for (let i = 0; i < 300; i++) await page.keyboard.press('ArrowRight');
  await page.locator('#k-in').click();
  await expect.poll(() => span(page)).toBeCloseTo((f1 - f0) / 2, 3);
  await page.locator('#plot').focus();
  await page.keyboard.press('+');
  await expect.poll(() => span(page)).toBeCloseTo((f1 - f0) / 4, 3);
  await page.locator('#k-out').click();
  await expect.poll(() => span(page)).toBeCloseTo((f1 - f0) / 2, 3);
  // The zoom ends at 8 rows.
  await page.locator('#plot').focus();
  for (let i = 0; i < 20; i++) await page.keyboard.press('+');
  await expect.poll(() => span(page)).toBeLessThan(1.5);
  expect(await span(page)).toBeGreaterThan(0.3);
  await page.locator('#k-fit').click();
  await expect.poll(() => win(page)).toEqual([f0, f1]);
});

test('the wheel zooms around the pointer and a drag pans', async ({ page }, info) => {
  test.skip(info.project.name !== 'desktop', 'mouse only');
  await page.locator('#file').setInputFiles(MG90S);
  const [f0, f1] = await fullWindow(page);
  const box = (await page.locator('#plot').boundingBox())!;
  await page.mouse.move(box.x + box.width * 0.75, box.y + 40);
  await page.mouse.wheel(0, -100);
  await expect.poll(() => span(page)).toBeCloseTo((f1 - f0) * 0.8, 3);
  const [a0, a1] = await win(page);
  expect(a0).toBeGreaterThan(f0);
  await page.mouse.down();
  await page.mouse.move(box.x + box.width * 0.75 + 200, box.y + 40, { steps: 4 });
  await page.mouse.up();
  await expect.poll(async () => (await win(page))[0]).toBeLessThan(a0);
  expect(await span(page)).toBeCloseTo(a1 - a0, 3);
});

test('a column switched off leaves its lane and its row', async ({ page }) => {
  await page.locator('#file').setInputFiles(MG90S);
  await expect.poll(() => attr(page, 'files')).toBe('1');
  const h0 = (await page.locator('#plot').boundingBox())!.height;
  await page.locator('#cols input[data-k="1"]').uncheck();
  await expect(page.locator('#table tbody tr')).toHaveCount(2);
  await expect.poll(async () => (await page.locator('#plot').boundingBox())!.height).toBeLessThan(h0);
  await page.locator('#cols input[data-k="5"]').check();
  await expect(page.locator('#table tbody tr')).toHaveCount(3);
});

test('a SERVO run of 27 columns with its event column opens as on the panel', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(SERVO27);
  const de = info.project.name === 'phone';
  await expect(page.locator('#error')).toBeHidden();
  await expect(page.locator('#summary')).toContainText(de ? '35 ZEILEN' : '35 ROWS');
  await expect(page.locator('#summary')).toContainText(de ? 'SERVO-LAUF' : 'SERVO RUN');
  await expect(page.locator('#table tbody tr').first()).toContainText('pulse');
});

test('a file with 65 columns is refused with the reason', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(WIDE);
  await expect(page.locator('#error')).toContainText(info.project.name === 'phone' ? 'mehr als 64 Spalten' : 'more than 64 columns');
  await expect(page.locator('#run')).toBeHidden();
});

test('the page has no horizontal scroll', async ({ page }) => {
  await page.locator('#file').setInputFiles(MOTOR);
  await expect(page.locator('#summary')).toBeVisible();
  const over = await page.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth);
  expect(over).toBeLessThanOrEqual(0);
});

test('the keyboard opens the file picker', async ({ page }) => {
  await page.locator('#open').focus();
  for (const key of ['Enter', ' ']) {
    const chooser = page.waitForEvent('filechooser');
    await page.keyboard.press(key);
    await (await chooser).setFiles(MG90S);
    await expect(page.locator('#summary')).toContainText('servo-mg90s.csv');
    await page.locator('#open').focus();
  }
});

test('a file opened later wins over a slower read opened before it', async ({ page }) => {
  // The first file's read finishes 1.5s after the second's.
  await page.evaluate(() => {
    const orig = File.prototype.arrayBuffer;
    File.prototype.arrayBuffer = function (this: File) {
      const p = orig.call(this);
      return this.name.startsWith('servo-') ? p.then((b) => new Promise((r) => setTimeout(() => r(b), 1500))) : p;
    };
  });
  await page.locator('#file').setInputFiles(MG90S);
  await page.locator('#file').setInputFiles(MOTOR);
  await expect(page.locator('#summary')).toContainText('MOTOR042_kv1200.CSV');
  await page.waitForTimeout(2000);
  await expect(page.locator('#summary')).toContainText('MOTOR042_kv1200.CSV');
});

test('a cursor move computes no window figures again', async ({ page }, info) => {
  test.skip(info.project.name !== 'desktop', 'mouse only');
  await page.locator('#file').setInputFiles(MG90S);
  const box = (await page.locator('#plot').boundingBox())!;
  await page.mouse.move(box.x + box.width / 3, box.y + 40);
  await expect.poll(() => cursor(page)).toBeGreaterThan(100);
  await expect.poll(() => num(page, 'computed')).toBeGreaterThan(0);
  const before = await num(page, 'computed');
  for (let i = 0; i < 10; i++) await page.mouse.move(box.x + box.width / 3 + i * 20, box.y + 40);
  await expect.poll(() => cursor(page)).toBeGreaterThan(300);
  expect(await num(page, 'computed')).toBe(before);
  await page.locator('#k-in').click();
  await expect.poll(() => num(page, 'computed')).toBe(before + 1);
});
