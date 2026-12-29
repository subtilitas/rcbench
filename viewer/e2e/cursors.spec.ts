// Two cursors in the browser: CURSOR sets and removes B, mouse and finger
// drag either one, MOVES and the arrow keys, the figures between them, a
// comparison, an XY graph, a file without a time column, SAVE PNG, and the
// width of a phone.  At 1280px in English, at 360px in German with touch.

import { expect, test } from '@playwright/test';
import type { Locator, Page } from '@playwright/test';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { attr, num, win } from './plot.ts';

const ROOT = fileURLToPath(new URL('../../', import.meta.url));
const SUPPLY = `${ROOT}viewer/test/cases/SUPPL007.CSV`;
const LIMIT = `${ROOT}viewer/test/cases/LIMIT003.CSV`;

/** 201 rows, one each 50ms, 2A at 10V: 1Ah in 1800s, 10s hold 5.56mAh and 0.056Wh. */
const flat = (name: string, rows = 201): { name: string; mimeType: string; buffer: Buffer } => ({
  name, mimeType: 'text/csv',
  buffer: Buffer.from(`time (s);current (A);voltage (V)\n${Array.from({ length: rows }, (_, i) => `${(i * 0.05).toFixed(2)};2.00;10.00`).join('\n')}\n`),
});

const cursor = (page: Page): Promise<number> => num(page, 'cursor');
const other = (page: Page): Promise<number> => num(page, 'other');
const moves = (page: Page): Promise<string | null> => attr(page, 'moves');

/** The client x of a value of the x axis, and a y inside the first lane. */
async function at(page: Page, x: number): Promise<{ x: number; y: number }> {
  await page.locator('#plot').scrollIntoViewIfNeeded();
  const box = (await page.locator('#plot').boundingBox())!;
  const [x0, x1] = await win(page);
  return { x: box.x + 72 + ((x - x0) / (x1 - x0)) * (box.width - 72 - 12 - 1), y: box.y + 50 };
}

/** A drag from one value of the x axis to another, by mouse or by a finger's pointer events. */
async function drag(page: Page, from: number, to: number, kind: 'mouse' | 'touch' | 'pen', off = 0): Promise<void> {
  const a = await at(page, from);
  const b = await at(page, to);
  if (kind === 'mouse') {
    await page.mouse.move(a.x + off, a.y);
    await page.mouse.down();
    await page.mouse.move(b.x + off, b.y, { steps: 5 });
    await page.mouse.up();
    return;
  }
  const plot: Locator = page.locator('#plot');
  const send = (type: string, x: number): Promise<void> => plot.dispatchEvent(type, { pointerId: 1, pointerType: kind, isPrimary: true, clientX: x + off, clientY: a.y, bubbles: true });
  // A synthetic pointer has no capture to take.
  await plot.evaluate((c) => { c.setPointerCapture = () => undefined; });
  await send('pointerdown', a.x);
  for (let i = 1; i <= 5; i++) await send('pointermove', a.x + ((b.x - a.x) * i) / 5);
  await send('pointerup', b.x);
}

const pointer = (project: string): 'mouse' | 'touch' => (project === 'desktop' ? 'mouse' : 'touch');

test.beforeEach(async ({ page }) => {
  await page.goto('./');
});

test('CURSOR sets B inside the window, says what a tap does, and removes it', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  const key = page.locator('#k-cursor');
  await expect(key).toHaveText(de ? 'CURSOR: B SETZEN' : 'CURSOR: SET B');
  await expect(page.locator('#moves')).toBeHidden();
  await key.click();
  await expect(key).toHaveText(de ? 'CURSOR: B ENTFERNEN' : 'CURSOR: REMOVE B');
  await expect.poll(() => cursor(page)).toBe(50);
  expect(await other(page)).toBe(0);
  expect(await moves(page)).toBe('B');
  await expect(page.locator('#where')).toHaveText('A 0.000s   B 2.500s   B-A 2.500s   0.40Hz');
  await expect(page.locator('#moves [data-c="B"]')).toHaveAttribute('aria-pressed', 'true');
  await expect(page.locator('#say')).toContainText(de ? 'Cursor B bewegt sich.' : 'Cursor B moves.');
  await expect(page.locator('#table')).toBeHidden();
  await key.click();
  await expect(key).toHaveText(de ? 'CURSOR: B SETZEN' : 'CURSOR: SET B');
  // A stays where it was.
  expect(await cursor(page)).toBe(0);
  expect(await other(page)).toBe(-1);
  await expect(page.locator('#pair')).toBeHidden();
  await expect(page.locator('#table')).toBeVisible();
});

test('a drag takes the cursor it starts on, and a tap elsewhere moves the one taken last', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  await page.locator('#k-cursor').click();
  await expect.poll(() => other(page)).toBe(0);
  const kind = pointer(info.project.name);
  const full = await win(page);
  // B stands at 2.5s; 6px beside its line still takes it, and it does not jump.
  await drag(page, 2.5, 7.5, kind, 6);
  await expect.poll(() => cursor(page)).toBe(150);
  expect(await moves(page)).toBe('B');
  // A is taken and becomes the one moved; they pass each other and keep their names.
  await drag(page, 0, 9, kind, 4);
  await expect.poll(() => moves(page)).toBe('A');
  await expect.poll(() => cursor(page)).toBe(180);
  expect(await other(page)).toBe(150);
  await expect(page.locator('#where')).toContainText('A 9.000s   B 7.500s   B-A -1.500s   0.67Hz');
  expect(await win(page)).toEqual(full);
  // A tap far from both moves the moved one.
  const p = await at(page, 4);
  if (kind === 'mouse') await page.mouse.click(p.x, p.y);
  else await page.touchscreen.tap(p.x, p.y);
  await expect.poll(async () => Math.abs((await cursor(page)) - 80)).toBeLessThanOrEqual(1);
  expect(await other(page)).toBe(150);
});

test('a pen drags a cursor, and a drag elsewhere pans', async ({ page }) => {
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  await page.locator('#k-cursor').click();
  await expect.poll(() => cursor(page)).toBe(50);
  await drag(page, 2.5, 5, 'pen');
  await expect.poll(() => cursor(page)).toBe(100);
  await page.locator('#k-in').click();
  const [x0, x1] = await win(page);
  await drag(page, x0 + (x1 - x0) * 0.8, x0 + (x1 - x0) * 0.6, 'pen');
  await expect.poll(async () => (await win(page))[0]).toBeGreaterThan(x0);
  expect(await cursor(page)).toBe(100);
});

test('MOVES and the arrow keys: the letter marked moves, the other stays', async ({ page }) => {
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  await page.locator('#k-cursor').focus();
  await page.keyboard.press('Enter');
  await expect.poll(() => cursor(page)).toBe(50);
  await page.locator('#plot').focus();
  await page.keyboard.press('ArrowRight');
  await expect.poll(() => cursor(page)).toBe(51);
  const a = page.locator('#moves [data-c="A"]');
  await a.focus();
  await page.keyboard.press('Space');
  await expect(a).toHaveAttribute('aria-pressed', 'true');
  await expect(a).toBeFocused();
  await page.locator('#plot').focus();
  await page.keyboard.press('Shift+ArrowRight');
  await expect.poll(() => cursor(page)).toBe(10);
  expect(await other(page)).toBe(51);
  expect(await moves(page)).toBe('A');
  await expect(page.locator('#say')).toContainText('A 0.500s');
});

test('the mouse over the graph leaves two cursors where they are', async ({ page }, info) => {
  test.skip(info.project.name !== 'desktop', 'mouse only');
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  await page.locator('#k-cursor').click();
  await expect.poll(() => cursor(page)).toBe(50);
  const p = await at(page, 8);
  await page.mouse.move(p.x, p.y);
  await expect(page.locator('#plot')).toHaveCSS('cursor', 'crosshair');
  const b = await at(page, 2.5);
  await page.mouse.move(b.x + 3, b.y);
  await expect(page.locator('#plot')).toHaveCSS('cursor', 'ew-resize');
  expect(await cursor(page)).toBe(50);
});

test('the figures between the cursors stand under the graph and fit the page', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  await page.locator('#file').setInputFiles(flat('FLAT.CSV'));
  await page.locator('#k-cursor').click();
  await expect(page.locator('#pair')).toBeVisible();
  await page.locator('#plot').focus();
  for (let i = 0; i < 15; i++) await page.keyboard.press('Shift+ArrowRight');
  await expect.poll(() => cursor(page)).toBe(200);
  const cells = page.locator('#pair-values tbody tr').first().locator('td');
  await expect(cells).toHaveText(['2.00A', '2.00A', '0.00A', '2.00A', '2.00A', '2.00A', '0.00A', '0A/s']);
  const power = page.locator('#pair-power tbody tr');
  await expect(power).toHaveCount(1);
  await expect(power.locator('th')).toHaveText('current x voltage');
  await expect(power.locator('td')).toHaveText(['5.56mAh', '0.056Wh', '20.0W']);
  await expect(page.locator('#pair')).toContainText(de ? 'Ein negativer Strom zählt negativ.' : 'A negative current counts negative.');
  // Every figure stands inside the page's width.
  const over = await page.evaluate(() => {
    const w = document.documentElement.clientWidth;
    const cut = [...document.querySelectorAll<HTMLElement>('#pair td, #pair tbody th, #pair caption, #where, .tools button')]
      .filter((e) => e.offsetWidth > 1 && (e.getBoundingClientRect().right > w || e.scrollWidth > e.clientWidth + 1)).map((e) => e.textContent);
    return { scroll: document.documentElement.scrollWidth - w, cut };
  });
  expect(over).toEqual({ scroll: 0, cut: [] });
  if (de) {
    // On the phone each figure stands under its word.
    expect(await cells.first().evaluate((e) => getComputedStyle(e, '::before').content)).toBe('"A"');
  }
  await expect(page.locator('#pair-values')).toHaveRole('table');
  await expect(cells.first()).toHaveRole('cell');
  // The language switch keeps the cursors.
  await page.locator(`[data-lang="${de ? 'en' : 'de'}"]`).click();
  await expect(page.locator('#k-cursor')).toHaveText(de ? 'CURSOR: REMOVE B' : 'CURSOR: B ENTFERNEN');
  expect(await cursor(page)).toBe(200);
});

test('a comparison gives each file its own values, and none past its end', async ({ page }) => {
  await page.locator('#file').setInputFiles([flat('LONG.CSV'), flat('SHORT.CSV', 101)]);
  // Files of no known kind do not compare: two SUPPLY runs do.
  await expect(page.locator('#files .chip')).toHaveCount(1);
  const text = readFileSync(SUPPLY, 'latin1').split('\n');
  await page.locator('#file').setInputFiles([
    { name: 'SUPPL001.CSV', mimeType: 'text/csv', buffer: Buffer.from(text.join('\n'), 'latin1') },
    { name: 'SUPPL002.CSV', mimeType: 'text/csv', buffer: Buffer.from(`${text.slice(0, 6).join('\n')}\n`, 'latin1') },
  ]);
  await expect(page.locator('#files .chip')).toHaveCount(2);
  await page.locator('#k-cursor').click();
  await expect(page.locator('#pair')).toBeVisible();
  await page.locator('#plot').focus();
  for (let i = 0; i < 5; i++) await page.keyboard.press('Shift+ArrowRight');
  const second = page.locator('#pair-values tbody tr[data-file="2"]').first().locator('td');
  await expect(second.nth(0)).not.toHaveText('---');
  // SUPPL002 ends 1.25s before B: no value, no difference, no figure between.
  await expect(second.nth(1)).toHaveText('---');
  await expect(second.nth(2)).toHaveText('---');
  await expect(second.nth(5)).toHaveText('---');
  await expect(page.locator('#pair-power tbody tr[data-file="1"] td').first()).toContainText('mAh');
});

test('an XY graph gives values and figures of the rows, and names what needs the time', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(LIMIT);
  await page.locator('#k-cursor').click();
  await expect(page.locator('#where')).toContainText('B-A');
  await expect(page.locator('#where')).toContainText('us');
  await expect(page.locator('#where')).not.toContainText('Hz');
  const row = page.locator('#pair-values tbody tr').first().locator('td');
  await expect(row.nth(0)).toContainText('A');
  await expect(row.nth(7)).toHaveText('---');
  await expect(row.nth(7)).toHaveClass(/off/);
  await expect(page.locator('#pair-power')).toHaveCount(0);
  await expect(page.locator('#pair')).toContainText(info.project.name === 'phone' ? 'brauchen die Zeit' : 'need the time');
});

test('SAVE PNG holds both cursors and their figures', async ({ page }, info) => {
  const height = async (): Promise<number> => {
    const wait = page.waitForEvent('download');
    await page.locator('#k-png').click();
    const file = await (await wait).path();
    const png = readFileSync(file);
    expect(png.readUInt32BE(16)).toBe(1280);
    return png.readUInt32BE(20);
  };
  await page.locator('#file').setInputFiles(SUPPLY);
  await expect.poll(() => cursor(page)).toBe(0);
  const one = await height();
  await page.locator('#k-cursor').click();
  await expect(page.locator('#pair')).toBeVisible();
  const two = await height();
  // The line of both, 4 lanes with caption, head and a line between, 1 current likewise, 1 note.
  expect(two - one).toBe(22 * (1 + 7 + 4 + 1) + 8);
  expect(info.errors).toEqual([]);
});
