// A plane's batch in the browser: the card's folder, files picked together,
// a run and the way back, a newer format, a refused file.

import { expect, test } from '@playwright/test';
import { copyFileSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { fileURLToPath } from 'node:url';
import { BATCH_FORMAT } from '../src/gen/plane_tables.ts';

const CARD = fileURLToPath(new URL('../test/card', import.meta.url));
const DISCUS = `${CARD}/Planes/Discus`;
const RUN = `${CARD}/Servos/KST_X10-00001/rudder auto_003.csv`;

test.beforeEach(async ({ page }) => {
  await page.goto('./');
});

test('the card\'s folder shows the last batch, reads no other plane, and opens a run by a click', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  // Which files the page reads, by name.
  await page.evaluate(() => {
    const read: string[] = [];
    (window as unknown as { read: string[] }).read = read;
    const was = File.prototype.arrayBuffer;
    File.prototype.arrayBuffer = function (this: File) { read.push(this.name); return was.call(this); };
  });
  await page.locator('#folder').setInputFiles(CARD);
  await expect(page.locator('#plane .headline')).toHaveText(de ? 'RUDER AUTO: 4 VON 6 BESTANDEN, 1 NICHT BESTANDEN, 1 OFFEN' : 'RUDDER AUTO: 4 OF 6 PASSED, 1 FAILED, 1 OPEN');
  expect(await page.evaluate(() => (window as unknown as { read: string[] }).read)).toEqual(['plane.csv', 'batch_007.csv']);
  // One throw is out of its tolerance; the flaps have no difference.
  await expect(page.locator('#plane .sum .out')).toHaveCount(1);
  await expect(page.locator('#plane .sum')).toContainText(de ? 'ACHSE / SCHARNIERLINIE' : 'AXIS / HINGE LINE');
  // The values to restore are named, and nothing on the page does it.
  await expect(page.locator('#plane .note.warn')).toContainText('120 / 120');
  await expect(page.locator('#plane .note.warn')).toContainText(de ? 'ZURÜCKSPIELEN unter SERVO > KST' : 'RESTORE on SERVO > KST');
  await expect(page.locator('#plane button')).toHaveCount(2);
  await page.locator('#plane article button').first().click();
  await expect(page.locator('#summary')).toContainText('rudder auto_003.csv');
  await expect(page.locator('#plane')).toBeHidden();
  await page.locator('#to-plane').click();
  await expect(page.locator('#plane .headline')).toBeVisible();
  await expect(page.locator('#run')).toBeHidden();
  // Another batch, another plane.
  await page.locator('#plane select').nth(1).selectOption('1');
  await expect(page.locator('#plane .headline')).toContainText('LIMIT RUN');
  await page.locator('#plane select').first().selectOption('1');
  await expect(page.locator('#plane article')).toHaveCount(7);
});

test('files picked together find the run of the servo they name', async ({ page }, info) => {
  await page.locator('#file').setInputFiles([`${DISCUS}/plane.csv`, `${DISCUS}/batch_007.csv`, RUN]);
  await expect(page.locator('#plane article button')).toHaveCount(1);
  // The table fits the width of the page.
  const wide = await page.locator('#plane .figwrap').evaluate((e) => e.scrollWidth - e.clientWidth);
  expect(wide, info.project.name).toBeLessThanOrEqual(0);
  // The same file under the name another servo's run has is not offered for that one.
  await page.locator('#file').setInputFiles([
    { name: 'batch_007.csv', mimeType: 'text/csv', buffer: readFileSync(`${DISCUS}/batch_007.csv`) },
    { name: 'rudder auto_004.csv', mimeType: 'text/csv', buffer: readFileSync(RUN) },
  ]);
  await expect(page.locator('#plane .headline')).toBeVisible();
  await expect(page.locator('#plane article button')).toHaveCount(0);
});

test('a newer format and a changed file say so and show no table', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  const text = readFileSync(`${DISCUS}/batch_007.csv`, 'latin1');
  const pick = (to: string): Promise<void> => page.locator('#file').setInputFiles({ name: 'batch_007.csv', mimeType: 'text/csv', buffer: Buffer.from(to, 'latin1') });
  const newer = BATCH_FORMAT + 1;
  await pick(text.replace(/format \d+/, `format ${newer}`));
  await expect(page.locator('#plane .note.bad')).toContainText(`${de ? 'Format' : 'format'} ${newer}`);
  await pick(text.replace('20.2', '20.1'));
  await expect(page.locator('#plane .note.bad')).toContainText(de ? 'Prüfsumme' : 'checksum');
  await expect(page.locator('#plane .sum')).toHaveCount(0);
});

test('values to restore of a batch the plane has gone past are told as past', async ({ page }, info) => {
  const newer = readFileSync(`${DISCUS}/plane.csv`, 'latin1').replace('batch,007', 'batch,008').replace('batch,7', 'batch,8').replace(/checksum,.*\n/, '');
  await page.locator('#file').setInputFiles([
    { name: 'plane.csv', mimeType: 'text/csv', buffer: Buffer.from(newer, 'latin1') },
    { name: 'batch_007.csv', mimeType: 'text/csv', buffer: readFileSync(`${DISCUS}/batch_007.csv`) },
  ]);
  const note = page.locator('#plane .note', { hasText: '120 / 120' });
  await expect(note).toHaveCount(1);
  await expect(note).not.toHaveClass(/warn/);
  await expect(note).not.toContainText(info.project.name === 'phone' ? 'ZURÜCKSPIELEN' : 'RESTORE');
});

test('the files of two planes picked together are refused by name', async ({ page }) => {
  await page.locator('#file').setInputFiles([
    { name: 'plane.csv', mimeType: 'text/csv', buffer: readFileSync(`${DISCUS}/plane.csv`) },
    { name: 'plane (1).csv', mimeType: 'text/csv', buffer: readFileSync(`${CARD}/Planes/Extra/plane.csv`) },
    { name: 'batch_007.csv', mimeType: 'text/csv', buffer: readFileSync(`${DISCUS}/batch_007.csv`) },
  ]);
  await expect(page.locator('#plane .note.bad')).toContainText('plane.csv');
  await expect(page.locator('#plane .sum')).toHaveCount(0);
});

test('a plane that cannot be read leaves the one shown, in the list too; a huge file is not read', async ({ page }, info) => {
  await page.locator('#folder').setInputFiles(CARD);
  await expect(page.locator('#plane .headline')).toBeVisible();
  await page.evaluate(() => { File.prototype.arrayBuffer = () => Promise.reject(new Error('the card is out')); });
  await page.locator('#plane select').first().selectOption('1');
  await expect(page.locator('#error')).toBeVisible();
  await expect(page.locator('#plane select').first()).toHaveValue('0');
  await page.locator('#file').setInputFiles({ name: 'plane.csv', mimeType: 'text/csv',
    buffer: Buffer.concat([readFileSync(`${DISCUS}/plane.csv`), Buffer.alloc(4097, '#')]) });
  await expect(page.locator('#plane .note.bad')).toContainText(info.project.name === 'phone' ? 'zu groß' : 'too large');
});

test('a dropped folder without a plane, or one that does not open, says so', async ({ page }, info) => {
  const drop = (fails: boolean): Promise<void> => page.evaluate((bad) => {
    const dir = { isDirectory: true, createReader: () => ({ readEntries: (ok: (e: unknown[]) => void, no: (e: Error) => void) => (bad ? no(new Error('gone')) : ok([])) }) };
    const e = new Event('drop', { bubbles: true, cancelable: true });
    Object.defineProperty(e, 'dataTransfer', { value: { items: [{ webkitGetAsEntry: () => dir }], files: [] } });
    document.body.dispatchEvent(e);
  }, fails);
  await drop(false);
  await expect(page.locator('#plane .note.bad')).toContainText(info.project.name === 'phone' ? 'Kein Modell' : 'No plane');
  await drop(true);
  await expect(page.locator('#error')).toBeVisible();
});

test('a folder read late does not replace the newer one', async ({ page }, info) => {
  const de = info.project.name === 'phone';
  // An old folder whose plane.ren is read late: its marker read waits until the test lets it go.
  const dir = mkdtempSync(`${tmpdir()}/viewer-late-`);
  try {
    mkdirSync(`${dir}/Old`);
    copyFileSync(`${CARD}/Planes/Extra/plane.csv`, `${dir}/Old/plane.csv`);
    writeFileSync(`${dir}/Old/plane.ren`, 'LATE');
    await page.evaluate(() => {
      const w = window as unknown as { held: number; release: () => void };
      const gate = new Promise<void>((go) => { w.release = go; });
      w.held = 0;
      const was = Blob.prototype.text;
      Blob.prototype.text = async function (this: Blob) {
        const text = await was.call(this);
        if (text === 'LATE') { w.held++; await gate; }
        return text;
      };
    });
    await page.locator('#folder').setInputFiles(`${dir}/Old`);
    await page.waitForFunction(() => (window as unknown as { held: number }).held === 1);
    await page.locator('#folder').setInputFiles(CARD);
    const headline = page.locator('#plane .headline');
    const newer = de ? 'RUDER AUTO: 4 VON 6 BESTANDEN, 1 NICHT BESTANDEN, 1 OFFEN' : 'RUDDER AUTO: 4 OF 6 PASSED, 1 FAILED, 1 OPEN';
    await expect(headline).toHaveText(newer);
    await page.evaluate(async () => {
      (window as unknown as { release: () => void }).release();
      await new Promise((r) => setTimeout(r, 300));
    });
    await expect(headline).toHaveText(newer);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test('a run opened by itself leaves the plane', async ({ page }) => {
  await page.locator('#file').setInputFiles(`${DISCUS}/batch_007.csv`);
  await expect(page.locator('#plane .headline')).toBeVisible();
  await page.locator('#file').setInputFiles(RUN);
  await expect(page.locator('#summary')).toContainText('rudder auto_003.csv');
  await expect(page.locator('#plane')).toBeHidden();
  await expect(page.locator('#to-plane')).toBeHidden();
});

test.describe('on a phone', () => {
  test.use({ viewport: { width: 360, height: 740 }, hasTouch: true, isMobile: true });
  test('there is no OPEN FOLDER, and the page says what to pick instead', async ({ page }, info) => {
    await expect(page.locator('#open-folder')).toBeHidden();
    await expect(page.locator('#plane-hint')).toContainText(info.project.name === 'phone' ? 'DATEI ÖFFNEN' : 'OPEN FILE');
    await expect(page.locator('#plane-hint')).toContainText('batch_NNN.csv');
  });
});
