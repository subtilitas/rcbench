// The XY graphs, the comparison of up to 4 files, TABLE and SAVE PNG in
// the browser: a LIMIT RUN over its pulse with its markers, RUDDER AUTO's
// SEARCH and STEPS, a SERVO run against the pulse, files added, refused,
// switched off and removed, the figures of two files, and the PNG file's
// size.

import { expect, test } from '@playwright/test';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { attr, num } from './plot.ts';

const ROOT = fileURLToPath(new URL('../../', import.meta.url));
const LIMIT = `${ROOT}viewer/test/cases/LIMIT003.CSV`;
const RUDDR = `${ROOT}viewer/test/cases/RUDDR002.CSV`;
const SERVO = `${ROOT}viewer/test/cases/SERVO011.CSV`;
const SWEEP = `${ROOT}viewer/test/figures/sweep-triangle.csv`;
const TWO_SIDES = `${ROOT}viewer/test/figures/limit-two-sides.csv`;

const limitText = readFileSync(LIMIT, 'latin1');
/** A LIMIT file with its pulses moved by d us and its current scaled by k. */
const limitVariant = (name: string, d: number, k = 1): { name: string; mimeType: string; buffer: Buffer } => ({
  name, mimeType: 'text/csv',
  buffer: Buffer.from(limitText.split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[3] = String(Number(c[3]) + d);
    c[4] = (Number(c[4]) * k).toFixed(3);
    return c.join(';');
  }).join('\n'), 'latin1'),
});

test.beforeEach(async ({ page }) => {
  await page.goto('./');
});

test('a LIMIT RUN is drawn over its pulse with its markers', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(LIMIT);
  await expect(page.locator('#summary')).toContainText('LIMIT RUN');
  await expect.poll(() => num(page, 'x0')).toBe(1140);
  await expect.poll(() => num(page, 'x1')).toBe(1860);
  await expect.poll(() => attr(page, 'marks')).toBe('CENTER@1500 BOUND@1140 END@1165 BOUND@1860 END@1835');
  // Lanes current and angle; the pulse is the x axis.
  await expect(page.locator('#table tbody tr')).toHaveCount(2);
  await expect(page.locator('#table tbody tr').first()).toContainText('current');
  await expect(page.locator('#cols input[data-k="0"]')).toHaveCount(0);
  await expect(page.locator('#where')).toContainText('1500us');
  await page.locator('#plot').focus();
  await page.keyboard.press('ArrowRight');
  await expect(page.locator('#where')).toContainText('1460us');
  await expect(page.locator('#files .chip')).toHaveCount(1);
  await expect(page.locator('#tabs')).toBeVisible();
  await expect(page.locator('#views')).toBeHidden();
  const de = info.project.name === 'phone';
  await expect(page.locator('#k-png')).toHaveText(de ? 'PNG SPEICHERN' : 'SAVE PNG');
});

test('RUDDER AUTO: SEARCH over the pulse, STEPS over the step', async ({ page }, info) => {
  await page.locator('#file').setInputFiles(RUDDR);
  const de = info.project.name === 'phone';
  await expect(page.locator('#views [data-view="RUDDR_SEARCH"]')).toHaveText(de ? 'SUCHE' : 'SEARCH');
  await expect(page.locator('#tabs')).toBeHidden();
  await expect.poll(() => num(page, 'x0')).toBe(1000);
  await expect.poll(() => num(page, 'x1')).toBe(1180);
  await expect.poll(() => attr(page, 'marks')).toBe('CENTER@1180 END@1000 LAST@1160');
  await page.locator('#views [data-view="RUDDR_STEPS"]').click();
  await expect.poll(() => num(page, 'x0')).toBe(1);
  await expect.poll(() => num(page, 'x1')).toBe(10);
  await expect(page.locator('#table tbody tr')).toHaveCount(2);
  await expect(page.locator('#table tbody tr').nth(1)).toContainText('goal');
});

test('a sweep that repeats shows its period, over the time and over the pulse', async ({ page }, info) => {
  // A triangle of 1000 to 2000us, 2s a period, 20 rows a second.
  const rows = ['time (s);current (A);pulse (us);angle (deg);source'];
  for (let i = 0; i < 200; i++) {
    const p = (i % 40) / 40;
    const pulse = p < 0.5 ? 1000 + 2000 * p : 3000 - 2000 * p;
    rows.push(`${(i * 0.05).toFixed(2)};0.200;${pulse.toFixed(0)};${((pulse - 1500) / 10).toFixed(1)};bench`);
  }
  await page.locator('#file').setInputFiles({ name: 'SERVO020.CSV', mimeType: 'text/csv', buffer: Buffer.from(`${rows.join('\n')}\n`) });
  const per = info.project.name === 'phone' ? 'PERIODE 2.00s' : 'PERIOD 2.00s';
  await expect(page.locator('#summary')).toContainText(per);
  await page.locator('#xaxis [data-x="PULSE"]').click();
  await expect(page.locator('#summary')).toContainText(per);
  await expect.poll(() => num(page, 'x0')).toBe(1000);
  await expect.poll(() => num(page, 'x1')).toBe(2000);
});

test('a SERVO run against the pulse, and back to the time', async ({ page }) => {
  await page.locator('#file').setInputFiles(SWEEP);
  await expect(page.locator('#xaxis')).toBeVisible();
  await expect.poll(() => num(page, 'x1')).toBeCloseTo(1.95, 3);
  await page.locator('#xaxis [data-x="PULSE"]').click();
  await expect.poll(() => num(page, 'x0')).toBe(1500);
  await expect.poll(() => num(page, 'x1')).toBe(1550);
  // The pulse is the x axis, no lane.
  await expect(page.locator('#cols input[data-k="0"]')).toHaveCount(0);
  await page.locator('#xaxis [data-x="TIME"]').click();
  await expect.poll(() => num(page, 'x1')).toBeCloseTo(1.95, 3);
});

test('up to 4 files of one kind compare; another kind and a fifth file are refused', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  await page.locator('#file').setInputFiles(LIMIT);
  await expect(page.locator('#files .chip')).toHaveCount(1);
  await page.locator('#add').setInputFiles([limitVariant('LIMIT004.CSV', 100, 1.5), limitVariant('LIMIT005.CSV', -40)]);
  await expect(page.locator('#files .chip')).toHaveCount(3);
  await expect(page.locator('#summary')).toContainText(de ? '3 DATEIEN' : '3 FILES');
  await expect.poll(() => num(page, 'files')).toBe(3);
  await expect.poll(() => num(page, 'x0')).toBe(1100);
  await expect.poll(() => num(page, 'x1')).toBe(1960);
  // The figures' matched range (log_fig_matched()): the rows the figures use, the BOUND rows left out.
  await expect.poll(() => attr(page, 'matched')).toBe('1280,1780');
  // On compare no markers are drawn; the legend names the reference.
  await expect.poll(() => attr(page, 'marks')).toBe('');
  await expect(page.locator('#files .chip').first()).toContainText(de ? 'DATEI 1, REFERENZ' : 'FILE 1, REFERENCE');
  // One row a lane and a file.
  await expect(page.locator('#table tbody tr')).toHaveCount(6);
  // Another kind of run, then a fifth file.
  const servo = { name: 'SERVO011.CSV', mimeType: 'text/csv', buffer: readFileSync(SERVO) };
  await page.locator('#add').setInputFiles([servo, limitVariant('LIMIT006.CSV', 10), limitVariant('LIMIT007.CSV', 20)]);
  await expect(page.locator('#notes')).toContainText(de ? 'SERVO011.CSV enthält eine andere Art von Lauf.' : 'SERVO011.CSV holds another kind of run.');
  await expect(page.locator('#notes')).toContainText(de ? 'LIMIT007.CSV kommt nicht dazu' : 'LIMIT007.CSV is not added');
  await expect(page.locator('#files .chip')).toHaveCount(4);
  // A file switched off leaves the graph and the scales; on again, it is back.
  await page.locator('#files .chip[data-file="2"] button.toggle').click();
  await expect(page.locator('#files .chip[data-file="2"]')).toHaveClass(/off/);
  await expect.poll(() => num(page, 'files')).toBe(3);
  await expect.poll(() => num(page, 'x1')).toBe(1870);
  await page.locator('#files .chip[data-file="2"] button.toggle').click();
  await expect.poll(() => num(page, 'files')).toBe(4);
  // Removed: file 4 goes, and with file 1 removed file 2 is the reference.
  await page.locator('#files .chip[data-file="4"] button.rm').click();
  await expect(page.locator('#files .chip')).toHaveCount(3);
  await page.locator('#files .chip[data-file="1"] button.rm').click();
  await expect(page.locator('#files .chip')).toHaveCount(2);
  await expect(page.locator('#summary')).toContainText('LIMIT004.CSV');
  const over = await page.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth);
  expect(over).toBeLessThanOrEqual(0);
});

test('TABLE holds the panel\'s figures and the differences to file 1', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  const two = readFileSync(TWO_SIDES, 'latin1');
  await page.locator('#file').setInputFiles(TWO_SIDES);
  await expect(page.locator('#files .chip')).toHaveCount(1);
  await page.locator('#add').setInputFiles([{
    name: 'LIMIT009.CSV', mimeType: 'text/csv',
    buffer: Buffer.from(two.replace('note=dry', 'note=greased').replace(/;0\.070;/, ';0.050;'), 'latin1'),
  }]);
  await page.locator('#tabs [data-tab="TABLE"]').click();
  await expect(page.locator('#graph-part')).toBeHidden();
  const rows = page.locator('#figs tbody tr');
  await expect(rows.first()).toContainText(de ? 'NAME' : 'NAME');
  await expect(page.locator('#figs thead')).toContainText('MG90S greased');
  await expect(page.locator('#fig-range')).toContainText('1460-1530us');
  // The panel's figures of limit-two-sides.csv (test/figures/log_fig.json): mean current 0.05875A.
  const mean = rows.filter({ hasText: de ? 'MITTLERER STROM' : 'MEAN CURRENT' });
  await expect(mean.locator('td').nth(1)).toHaveText('0.059A');
  // File 2 holds 0.050A for 0.070A at 1470us: (0.47 - 0.02) / 8 bins = 0.05625A, 4.3% less.
  await expect(mean.locator('td').nth(2)).toHaveText('0.056A  -4%');
  const gain = rows.filter({ hasText: de ? 'STEIGUNG UNTEN' : 'GAIN LOW' });
  await expect(gain.locator('td').nth(1)).toHaveText('10.00°/100us');
  await expect(gain.locator('td').nth(2)).toHaveText('10.00°/100us  0%');
  await page.locator('#tabs [data-tab="GRAPH"]').click();
  await expect(page.locator('#graph-part')).toBeVisible();
});

test('SAVE PNG writes the graph as a PNG file 1280px wide', async ({ page }) => {
  await page.locator('#file').setInputFiles(LIMIT);
  const [one] = await Promise.all([page.waitForEvent('download'), page.locator('#k-png').click()]);
  expect(one.suggestedFilename()).toBe('LIMIT003.png');
  const png = readFileSync((await one.path())!);
  expect(png.subarray(0, 8).toString('hex')).toBe('89504e470d0a1a0a');
  // IHDR: 12px of title and 22px a line, a line a file, 8px, then 2 lanes of 132px: 6 + 2 x 142 + 30.
  expect(png.readUInt32BE(16)).toBe(1280);
  expect(png.readUInt32BE(20)).toBe(12 + 22 + 22 + 8 + 320);
  await page.locator('#add').setInputFiles([limitVariant('LIMIT004.CSV', 50)]);
  await expect(page.locator('#files .chip')).toHaveCount(2);
  const [two] = await Promise.all([page.waitForEvent('download'), page.locator('#k-png').click()]);
  expect(two.suggestedFilename()).toBe('LIMIT003-compare.png');
  const png2 = readFileSync((await two.path())!);
  // A line more for file 2, and the matched range's 18px under the axis.
  expect(png2.readUInt32BE(20)).toBe(12 + 22 + 2 * 22 + 8 + 320 + 18);
});

test('the legend keeps the keyboard focus when a file is switched or removed', async ({ page }) => {
  await page.locator('#file').setInputFiles(LIMIT);
  await expect(page.locator('#files .chip')).toHaveCount(1);
  await page.locator('#add').setInputFiles([limitVariant('LIMIT004.CSV', 100), limitVariant('LIMIT005.CSV', -40)]);
  await expect(page.locator('#files .chip')).toHaveCount(3);
  const focused = (): Promise<string> => page.evaluate(() => {
    const a = document.activeElement as HTMLElement | null;
    return `${a?.closest('.chip')?.getAttribute('data-file') ?? '-'} ${a?.className ?? ''}`;
  });
  await page.locator('#files .chip[data-file="2"] button.toggle').focus();
  await page.keyboard.press('Enter');
  await expect.poll(() => num(page, 'files')).toBe(2);
  expect(await focused()).toBe('2 toggle');
  await page.keyboard.press('Space');
  await expect.poll(() => num(page, 'files')).toBe(3);
  expect(await focused()).toBe('2 toggle');
  // Removed: the focus goes to the chip that takes its place.
  await page.locator('#files .chip[data-file="2"] button.rm').focus();
  await page.keyboard.press('Enter');
  await expect(page.locator('#files .chip')).toHaveCount(2);
  expect(await focused()).toBe('2 rm');
  await page.keyboard.press('Enter');
  await expect(page.locator('#files .chip')).toHaveCount(1);
  expect(await focused()).toBe('1 rm');
  await page.keyboard.press('Enter');
  await expect(page.locator('#run')).toBeHidden();
  await expect(page.locator('#open')).toBeFocused();
});

test('a file the reader refuses stays named when a later file of the same pick opens', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  await page.locator('#file').setInputFiles([`${ROOT}viewer/test/cases/header-only.csv`, LIMIT]);
  await expect(page.locator('#summary')).toContainText('LIMIT003.CSV');
  await expect(page.locator('#notes')).toContainText(de ? 'header-only.csv: Die Datei hat keine Datenzeilen' : 'header-only.csv: The file has no data rows');
  // A pick that is all refused shows the error alone.
  await page.locator('#file').setInputFiles([`${ROOT}viewer/test/cases/header-only.csv`]);
  await expect(page.locator('#error')).toContainText(de ? 'keine Datenzeilen' : 'no data rows');
});

test('a chip too narrow for a file\'s name cuts its middle and shows its number', async ({ page }) => {
  const long = (n: string): string => `limit run of the left aileron servo with the long horn_${n}.csv`;
  const run = (n: string): string => `LIMIT${n}_the left aileron servo with the long horn, dry.CSV`;
  const names = [long('000'), long('001'), run('002'), run('003')];
  await page.locator('#file').setInputFiles(names.map((n, k) => limitVariant(n, 40 * k)));
  await expect(page.locator('#files .chip')).toHaveCount(4);
  const kept = [['', '000.csv'], ['', '001.csv'], ['LIMIT002', '.CSV'], ['LIMIT003', '.CSV']];
  for (const [k, [start, end]] of kept.entries()) {
    const line = page.locator(`#files .chip[data-file="${k + 1}"] .l2.file`).last();
    const read = () => line.evaluate((e) => {
      const s = [...e.children] as HTMLElement[];
      return {
        start: s[0]!.textContent, end: s[2]!.textContent, cut: s[1]!.scrollWidth > s[1]!.clientWidth,
        over: s[2]!.getBoundingClientRect().right - e.getBoundingClientRect().right,
      };
    });
    // The widths settle after the four chips are there.
    await expect.poll(async () => (await read()).cut).toBe(true);
    const got = await read();
    expect(got.start).toBe(start);
    expect(got.end?.startsWith(end!)).toBe(true);
    expect(got.over).toBeLessThanOrEqual(1);
  }
});
