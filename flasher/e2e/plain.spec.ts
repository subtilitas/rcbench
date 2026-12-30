// The short path of simple mode: the words a beginner sees for the panel and
// the IOmcu, the technical text folded and complete below them, the picture
// of the BOOT button, the refusals, and the way from the panel to the IOmcu.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';
import { FILES, IMAGES, TAG, advancedOn, connectEsp, expectStep, label, setup, sha, sigOf, walk, writeAndWait } from './helpers.ts';

const TECHNICAL = /BOOTSEL|PICOBOOT|SHA-256|manifest|slot|offset|partition|baud|0x/i;

/** What the step shows with its folds closed: no technical word, and no wider than the screen. */
async function expectPlain(page: Page): Promise<void> {
  expect(await page.locator('#step').innerText()).not.toMatch(TECHNICAL);
  expect(await page.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth)).toBeLessThanOrEqual(0);
}

test('the first screen says what happens here, and the panel comes first', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } });
  await expect(page.locator('#intro')).toContainText(label(page, 'you program nothing', 'programmieren musst du auch nichts'));
  await expect(page.locator('#intro')).toContainText('Chrome');
  await expect(page.locator('[data-task="panel"]')).toContainText(label(page, 'start with it', 'damit fängst du an'));
  await expectPlain(page);
});

test('panel: plain words on every step, the technical details folded, and on Done the way to the IOmcu', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } }, { sigs: { [`${TAG}/${FILES.panel}.sig`]: sigOf(IMAGES.panel) } });
  await walk(page, 'panel');
  await expect(page.locator('#conn-lines li')).toHaveCount(3);
  await expectPlain(page);
  await expect(page.locator('#conn-tech')).not.toHaveAttribute('open');
  await page.locator('#conn-tech > summary').click();
  await expect(page.locator('#conn-tech')).toContainText('CH343');
  await expect(page.locator('#conn-tech')).toContainText('dialout');
  await connectEsp(page);
  await expect(page.locator('#ready li')).toHaveCount(4);
  await expectPlain(page);
  await page.locator('#check-tech > summary').click();
  await expect(page.locator('#image')).toBeVisible();
  await expect(page.locator('#image')).toContainText(sha(IMAGES.panel));
  await expect(page.locator('#keep-list')).toBeVisible();
  await writeAndWait(page);
  await expectPlain(page);
  await page.locator('#result-tech > summary').click();
  await expect(page.locator('#result-tech')).toContainText(FILES.panel);
  await page.locator('#next-task').click();
  await expectStep(page, 'board');
  await expect(page).toHaveURL(/#t=iomcu&s=board$/);
  await page.locator('#back').click();
  await expectStep(page, 'task');
});

test('IOmcu: the carrier first and recommended, the BOOT picture in the language of the page, then Done', async ({ page }) => {
  await setup(page, { bootsel: true });
  await page.locator('[data-task="iomcu"]').click();
  await expect(page.locator('#step-title')).toContainText(label(page, 'What does your RP2350-CAN sit on?', 'Worauf sitzt dein RP2350-CAN?'));
  const ids = await page.locator('[data-board]').evaluateAll((els) => els.map((e) => (e as HTMLElement).dataset.board));
  expect(ids).toEqual(['iomcu-rbmod', 'iomcu', 'iomcu-rsn9']);
  await expect(page.locator('.badge')).toHaveCount(1);
  await expect(page.locator('[data-board="iomcu-rbmod"] .badge')).toHaveText(label(page, 'recommended', 'empfohlen'));
  await page.locator('[data-board="iomcu"]').click();
  await expect(page.locator('#conn-lines li')).toHaveCount(4);
  const pic = page.locator('#boot-pic');
  await expect(pic).toHaveAttribute('src', new RegExp(`boot-${label(page, 'en', 'de')}\\.webp$`));
  await expect(pic).toHaveAttribute('alt', /BOOT/);
  await expect.poll(() => pic.evaluate((e) => (e as HTMLImageElement).naturalWidth)).toBe(760);
  await expectPlain(page);
  await page.locator('#connect-pico').click();
  await expectStep(page, 'check');
  await expect(page.locator('#write')).toBeEnabled();
  await expectPlain(page);
  await writeAndWait(page);
  await expectPlain(page);
  await expect(page.locator('#next-link')).toHaveAttribute('href', '../');
});

test('a refusal is one plain sentence with the reason folded below it', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } }, { badSha: 'panel' });
  await walk(page, 'panel');
  await connectEsp(page);
  const note = page.locator('#image-note.bad');
  await expect(note).toContainText(label(page, 'arrived damaged. Nothing is written', 'beschädigt angekommen. Es wird nichts geschrieben'));
  await expect(page.locator('#write')).toBeDisabled();
  await expect(page.locator('#ready')).toHaveCount(0);
  await expectPlain(page);
  await page.locator('#image-note-tech > summary').click();
  await expect(page.locator('#image-note-tech p')).toBeVisible();
  await expect(page.locator('#image-note-tech')).toContainText('SHA-256');
});

test('a signature that does not match holds WRITE on the short path too', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } }, { sigs: { [`${TAG}/${FILES.panel}.sig`]: sigOf(IMAGES.dial) } });
  await walk(page, 'panel');
  await connectEsp(page);
  await expect(page.locator('#sig-state')).toHaveAttribute('data-state', 'mismatch');
  await expect(page.locator('#sig-state')).toHaveClass(/\bbad\b/);
  await expect(page.locator('#write')).toBeDisabled();
  await expect(page.locator('#write')).toHaveAttribute('data-block', 'sig-mismatch');
  await expectPlain(page);
  await expect(page.locator('#sig-tech')).toContainText(`${FILES.panel}.sig`);
});

test('a chip other than the panel\'s: plain on Connect, both chips in the fold', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await walk(page, 'panel');
  await page.locator('#connect-esp').click();
  await expect(page.locator('#conn-note.bad')).toContainText(label(page, 'A different board is on the cable', 'Am Kabel hängt eine andere Platine'));
  await expect(page.locator('#conn-note-tech')).toContainText('ESP32-S3');
  await expect(page.locator('#conn-note-tech')).toContainText('ESP32-P4');
  await expect(page.locator('#other-board')).toBeVisible();
});

test('Advanced and a Bluetooth device keep the technical text in the open', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } });
  await advancedOn(page);
  await walk(page, 'panel');
  await expect(page.locator('#conn-tech')).toHaveCount(0);
  await connectEsp(page);
  await expect(page.locator('#image')).toBeVisible();
  await expect(page.locator('#image')).toContainText(sha(IMAGES.panel));
  await expect(page.locator('#check-tech')).toHaveCount(0);
});
