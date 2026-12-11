// Advanced mode: the switch on Task, "Write a file of my own" over all 12
// boards, the release select, the local file and its .sig file, "Keep
// settings" off, the Core2350B with a local file, WRITE on a signature that
// does not match, and the hints on Check that point simple mode to Advanced.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';
import { makeEspImage } from '../test/fixtures.ts';
import {
  FILES, IMAGES, OLD, TAG, advancedOn, connectEsp, expectImage, expectStep, flashHash, label, pad4, pickFile, setup, sha, sigOf, walk, writeAndWait,
} from './helpers.ts';
import type { Fake } from './helpers.ts';

const panelSig = `${TAG}/${FILES.panel}.sig`;

/** The fake ESP after a write: the NVS bytes at 0xD000, the hash of the image range, the write and MD5 ranges. */
const espState = (page: Page, len: number) => page.evaluate(async (n) => {
  const x = (window as unknown as { __fake: Fake }).__fake;
  return {
    nvs: Array.from(new Set(x.espFlash.subarray(0xd000, 0x13000))),
    all: await x.flashHash('esp', 0, n),
    writes: x.espWrites, md5: x.espMd5, ops: x.espOps,
  };
}, len);

/** CONNECT on an RP2350 in BOOTSEL: the page moves to Check on its own. */
async function connectPico(page: Page): Promise<void> {
  await page.locator('#connect-pico').click();
  await expectStep(page, 'check');
}

/** BACK twice from Check: Connect, then Board. */
async function backToBoard(page: Page): Promise<void> {
  await page.locator('#back').click();
  await expectStep(page, 'connect');
  await page.locator('#back').click();
  await expectStep(page, 'board');
}

test('the Advanced switch adds "Write a file of my own" with all 15 boards, and the source and the checkbox on Check; off resets them', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } });
  await expect(page.locator('[data-task="file"]')).toHaveCount(0);
  await expect(page.locator('#adv')).not.toBeChecked();
  await advancedOn(page);
  await expect(page.locator('#log-box')).toHaveAttribute('open', '');
  await page.locator('[data-task="file"]').click();
  await expectStep(page, 'board');
  await expect(page.locator('[data-board]')).toHaveCount(15);
  await expect(page.locator('[data-board="core2350b"]')).toBeEnabled();
  await page.locator('#cancel').click();
  await expectStep(page, 'task');
  await expect(page.locator('#adv')).toBeChecked();
  await walk(page, 'panel');
  await connectEsp(page);
  await expectImage(page, FILES.panel, IMAGES.panel);
  await expect(page.locator('#tag')).toBeVisible();
  await expect(page.locator('#file')).toBeDisabled();
  await page.locator('#keep').uncheck();
  await page.locator('#cancel').click();
  await page.locator('#adv').uncheck();
  await expect(page.locator('[data-task="file"]')).toHaveCount(0);
  await expect(page).not.toHaveURL(/adv=1/);
  await walk(page, 'panel');
  await connectEsp(page);
  await expectImage(page, FILES.panel, IMAGES.panel);
  await expect(page.locator('#tag')).toHaveCount(0);
  await expect(page.locator('#file')).toHaveCount(0);
  await expect(page.locator('#keep')).toHaveCount(0);
  await expect(page.locator('#keep-list')).toContainText('0xD000');
});

test('the release select lists per board the releases that carry it, newest first, with kind; the release of the visit is selected', async ({ page }) => {
  await setup(page, { bootsel: true });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu');
  await connectPico(page);
  const opts = page.locator('#tag option');
  await expect(opts).toHaveCount(2);
  await expect(opts.nth(0)).toContainText(`${TAG}, ${label(page, 'testing', 'Testing')}`);
  await expect(opts.nth(1)).toContainText(`${OLD}, ${label(page, 'stable', 'Stable')}`);
  await expect(page.locator('#tag')).toHaveValue(TAG);
  await expectImage(page, FILES.iomcu, IMAGES.iomcu, TAG);
  // The rbmod carrier: no release carries it, so the local file is preselected.
  await backToBoard(page);
  await expect(page.locator('[data-board="iomcu-rbmod"]')).toBeEnabled();
  await page.locator('[data-board="iomcu-rbmod"]').click();
  await connectPico(page);
  await expect(page.locator('#tag option')).toHaveCount(0);
  await expect(page.locator('input[name="src"][value="release"]')).toBeDisabled();
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await expect(page.locator('#write')).toBeDisabled();
});

test('a picked release stays when the next board has an image in it', async ({ page }) => {
  await setup(page, { bootsel: true });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu');
  await connectPico(page);
  await page.locator('#tag').selectOption(OLD);
  await expectImage(page, FILES.iomcu, IMAGES.iomcu, OLD);
  await backToBoard(page);
  await page.locator('[data-board="iomcu-rbmod"]').click();
  await connectPico(page);
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await backToBoard(page);
  await page.locator('[data-board="iomcu"]').click();
  await connectPico(page);
  await expect(page.locator('#tag')).toHaveValue(OLD);
  await expectImage(page, FILES.iomcu, IMAGES.iomcu, OLD);
});

test('a local file of the wrong chip is refused, one of the right chip is shown with its SHA-256 and written', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await pickFile(page, '#file', 'c6.bin', IMAGES['node-pwr']);
  await expect(page.locator('#image-note.bad')).toContainText('ESP32-C6');
  await expect(page.locator('#write')).toBeDisabled();
  await pickFile(page, '#file', 'app.bin', makeEspImage(9, { app: true }));
  await expect(page.locator('#image-note.bad')).toContainText('merged');
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  await expect(page.locator('#image')).toContainText(sha(IMAGES.dial));
  await expect(page.locator('#image')).toContainText('dial.bin');
  await expect(page.locator('#image')).toContainText(label(page, 'local file', 'lokale Datei'));
  await expect(page.locator('#image')).not.toContainText(TAG);
  await writeAndWait(page);
  await expect(page.locator('#result')).toContainText('dial.bin');
});

test('a local file picked while the release list loads stays when the list arrives', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } }, { indexDelayMs: 3000 });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await expect(page.locator('input[name="src"][value="release"]')).toBeDisabled();
  await pickFile(page, '#file', 'dial-local.bin', IMAGES.dial);
  await expect(page.locator('#image')).toContainText('dial-local.bin');
  // The list arrives after the file: the release radio comes to life, the file stays.
  await expect(page.locator('input[name="src"][value="release"]')).toBeEnabled({ timeout: 10_000 });
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await expect(page.locator('#image')).toContainText('dial-local.bin');
  await expect(page.locator('#image')).toContainText(sha(IMAGES.dial));
  await expect(page.locator('#write')).toBeEnabled();
});

test('panel: "Keep settings" off writes the whole image and erases the NVS bytes', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } });
  await advancedOn(page);
  await walk(page, 'panel');
  await page.evaluate(() => { (window as unknown as { __fake: Fake }).__fake.espFlash.fill(0x42, 0xd000, 0x13000); });
  await connectEsp(page);
  await expectImage(page, FILES.panel, IMAGES.panel);
  await expect(page.locator('#keep')).toBeChecked();
  await expect(page.locator('#keep-list')).toContainText('0xD000');
  await page.locator('#keep').uncheck();
  await expect(page.locator('#keep-note')).toContainText(label(page, 'erased', 'gelöscht'));
  await expect(page.locator('#keep-list')).toHaveCount(0);
  await writeAndWait(page);
  const len = IMAGES.panel.length;
  const f = await espState(page, len);
  expect(f.nvs).toEqual([0xff]);
  expect(f.all).toBe(sha(IMAGES.panel));
  expect(f.writes).toEqual([[0, pad4(len)]]);
  expect(f.md5).toEqual([[0, pad4(len)]]);
});

for (const [board, next, not] of [
  ['dial', ['Next: the Dial shows NOT BOUND', 'Weiter: Das Dial zeigt NOT BOUND'], ['keeps its settings', 'behält seine Einstellungen']],
  ['node-display', ['a node bound before stays bound', 'Ein schon gebundener Knoten bleibt gebunden'], ['', '']],
] as const) {
  test(`${board}: "Keep settings" off erases the NVS, and Done names the next step for an erased board`, async ({ page }) => {
    await setup(page, { esp: { chipId: 9 } });
    await advancedOn(page);
    await walk(page, 'wireless', board);
    await page.evaluate(() => { (window as unknown as { __fake: Fake }).__fake.espFlash.fill(0x42, 0x9000, 0xf000); });
    await connectEsp(page);
    await expectImage(page, FILES[board], IMAGES[board]);
    await page.locator('#keep').uncheck();
    await expect(page.locator('#keep-list')).toHaveCount(0);
    await writeAndWait(page);
    await expect(page.locator('#result')).not.toContainText('nvs 0x9000');
    await expect(page.locator('#next')).toHaveAttribute('data-kept', 'none');
    await expect(page.locator('#next')).toContainText(label(page, next[0], next[1]));
    if (not[0]) await expect(page.locator('#next')).not.toContainText(label(page, not[0], not[1]));
    expect(await flashHash(page, 'esp', 0, IMAGES[board].length)).toBe(sha(IMAGES[board]));
  });
}

test('a local image whose partition table is broken: "Keep settings" refuses, a full write stays possible', async ({ page }) => {
  const broken = Uint8Array.from(IMAGES.panel);
  broken[0xc000 + 8] ^= 0x01;
  await setup(page, { esp: { chipId: 18 } });
  await advancedOn(page);
  await walk(page, 'file', 'panel');
  await connectEsp(page);
  await pickFile(page, '#file', 'panel-broken.bin', broken);
  await expect(page.locator('#image')).toContainText('panel-broken.bin');
  await expect(page.locator('#keep-note.bad')).toContainText('MD5');
  await expect(page.locator('#keep-note.bad')).toContainText('0xC000');
  await expect(page.locator('#keep-note.bad')).toContainText(label(page, 'Untick it', 'Nimm den Haken weg'));
  await expect(page.locator('#hint-erase')).toHaveCount(0);
  await expect(page.locator('#write')).toBeDisabled();
  await expect(page.locator('#write')).toHaveAttribute('data-block', 'keep');
  await page.locator('#keep').uncheck();
  await writeAndWait(page);
  const len = broken.length;
  const f = await espState(page, len);
  expect(f.all).toBe(sha(broken));
  expect(f.writes).toEqual([[0, pad4(len)]]);
});

test('a local file: signature not checked without its .sig; with one signed, not matching (red, WRITE enabled) or none', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  const sig = page.locator('#sig-state');
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  await expect(sig).toHaveAttribute('data-state', 'unchecked');
  await expect(sig).toHaveClass(/\binfo\b/);
  await expect(page.locator('#write')).toBeEnabled();
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  await expect(sig).toHaveAttribute('data-state', 'signed');
  await expect(sig).toContainText('dial.bin.sig');
  await expect(page.locator('#sig-picked')).toHaveText('dial.bin.sig');
  await pickFile(page, '#sigfile', 'other.sig', sigOf(IMAGES.panel));
  await expect(sig).toHaveAttribute('data-state', 'mismatch');
  await expect(sig).toHaveClass(/\bbad\b/);
  await expect(page.locator('#write')).toBeEnabled();
  await pickFile(page, '#sigfile', 'empty.sig', new Uint8Array(0));
  await expect(sig).toHaveAttribute('data-state', 'none');
  await expect(page.locator('#write')).toBeEnabled();
});

test('a release image whose signature does not match: Advanced shows the red warning and writes', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } }, { sigs: { [panelSig]: sigOf(IMAGES.dial) } });
  await advancedOn(page);
  await walk(page, 'panel');
  await connectEsp(page);
  const note = page.locator('#sig-state');
  await expect(note).toHaveAttribute('data-state', 'mismatch');
  await expect(note).toHaveClass(/\bbad\b/);
  await expect(note).toContainText(label(page, 'Advanced mode allows WRITE', 'erweiterte Modus erlaubt SCHREIBEN'));
  await writeAndWait(page);
});

test('Core2350B: absent in simple mode; in Advanced a local UF2 file only, written over PICOBOOT', async ({ page }) => {
  await setup(page, { bootsel: true });
  await page.locator('[data-task="iomcu"]').click();
  await expect(page.locator('[data-board="core2350b"]')).toHaveCount(0);
  await page.locator('#cancel').click();
  await advancedOn(page);
  await walk(page, 'iomcu', 'core2350b');
  await connectPico(page);
  await expect(page.locator('input[name="src"][value="release"]')).toBeDisabled();
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await pickFile(page, '#file', 'core.bin', IMAGES.iomcu);
  await expect(page.locator('#image-note.bad')).toContainText('.uf2');
  await pickFile(page, '#file', 'core.uf2', IMAGES.iomcu);
  await expect(page.locator('#image')).toContainText(sha(IMAGES.iomcu));
  // The install image writes slot A: slot B (0x1FF000+0x1FD000) is erased, as a release install erases it.
  await expect(page.locator('#image')).toContainText('0x1ff000+0x1fd000');
  // A newer image in slot B on the board: the fake flash holds 0x5A there.
  expect(await page.evaluate(() => (window as unknown as { __fake: Fake }).__fake.rpFlash[0x1ff000])).toBe(0x5a);
  await writeAndWait(page);
  const fake = await page.evaluate(async () => {
    const f = (window as unknown as { __fake: Fake }).__fake;
    return {
      image: await f.flashHash('rp', 0x2000, 40 * 256),
      slotB: f.rpFlash.subarray(0x1ff000, 0x1ff000 + 0x1fd000).every((x) => x === 0xff),
      store: f.rpFlash[0x3fc000],
    };
  });
  const payload = new Uint8Array(40 * 256);
  for (let i = 0; i < 40; i++) payload.set(IMAGES.iomcu.subarray((i + 1) * 512 + 32, (i + 1) * 512 + 288), i * 256);
  expect(fake.image).toBe(sha(payload));
  expect(fake.slotB).toBe(true);
  expect(fake.store).toBe(0x5a);
});

test('rsn9: a local install UF2 erases the 2MB table\'s slot B (0xff000+0xfd000) and nothing at or past 2MB', async ({ page }) => {
  await setup(page, { bootsel: true });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu-rsn9');
  await connectPico(page);
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await pickFile(page, '#file', 'rsn9.uf2', IMAGES.iomcu);
  await expect(page.locator('#image')).toContainText('0xff000+0xfd000');
  await expect(page.locator('#image')).not.toContainText('0x1ff000');
  await writeAndWait(page);
  const fake = await page.evaluate(() => {
    const f = (window as unknown as { __fake: Fake }).__fake;
    return {
      slotB: f.rpFlash.subarray(0xff000, 0xff000 + 0xfd000).every((x) => x === 0xff),
      past: f.rpFlash[0x1ff000],
    };
  });
  expect(fake.slotB).toBe(true);
  // 0x1ff000 is slot B of the 4MB table: on the rsn9 it is past slot B and stays.
  expect(fake.past).toBe(0x5a);
});

test('a local file picked in the input that was on screen before the board check rendered Check again: the pick lands', async ({ page }) => {
  await setup(page, { bootsel: true });
  // The board check's code is held: its two renders of Check come after the file dialog opened.
  let release: () => void = () => undefined;
  const held = new Promise<void>((res) => { release = res; });
  await page.route('**/rcbench/flash/assets/installed_read-*.js', async (route) => { await held; await route.fallback(); });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu-rsn9');
  await connectPico(page);
  const input = await page.locator('#file').elementHandle();
  release();
  await expect(page.locator('#installed')).toHaveAttribute('data-verdict', 'unknown');
  await input!.setInputFiles({ name: 'rsn9.uf2', mimeType: 'application/octet-stream', buffer: Buffer.from(IMAGES.iomcu) });
  await expect(page.locator('#image')).toContainText('rsn9.uf2');
  await expect(page.locator('#image')).toContainText('0xff000+0xfd000');
});

test('an RP2354 with 2MB on the cable and the RP2350-CAN chosen: the write stops before the first erase, the flash untouched', async ({ page }) => {
  await setup(page, { bootsel: true, rpSize2MB: true });
  await walk(page, 'iomcu', 'iomcu');
  await connectPico(page);
  await page.locator('#write').click();
  await expect(page.locator('#result.bad')).toContainText(label(page, 'Flash size', 'Flash-Größe'));
  await expect(page.locator('#result.bad')).toContainText(label(page, 'choose the board that is on the cable', 'Wähle das Board, das am Kabel hängt'));
  const fake = await page.evaluate(() => {
    const f = (window as unknown as { __fake: Fake }).__fake;
    return { cmds: [...new Set(f.rpCmds)], head: Array.from(f.rpFlash.subarray(0, 512)) };
  });
  expect(fake.cmds).not.toContain(0x03);
  expect(fake.cmds).not.toContain(0x05);
  expect(fake.head).toEqual(Array.from({ length: 512 }, (_, i) => (i & 0xff) ^ (i >= 256 ? 0xa5 : 0)));
});

test('an RP2354 with 2MB on the cable and the rsn9 carrier chosen: the local install writes', async ({ page }) => {
  await setup(page, { bootsel: true, rpSize2MB: true });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu-rsn9');
  await connectPico(page);
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked();
  await pickFile(page, '#file', 'rsn9.uf2', IMAGES.iomcu);
  await expect(page.locator('#image')).toContainText('0xff000+0xfd000');
  await writeAndWait(page);
});

test('a 2MB devinfo in OTP and the RP2350-CAN chosen: refused by FLASH_DEVINFO alone, a blank start or not', async ({ page }) => {
  await setup(page, { bootsel: true, rpDevinfo: 0x0900 });
  await walk(page, 'iomcu', 'iomcu');
  await connectPico(page);
  await page.locator('#write').click();
  await expect(page.locator('#result.bad')).toContainText('FLASH_DEVINFO');
  const cmds = await page.evaluate(() => (window as unknown as { __fake: Fake }).__fake.rpCmds);
  expect(cmds).not.toContain(0x03);
});

test('simple mode points to Advanced when the release list fails; Advanced writes a local file then', async ({ page }) => {
  await setup(page, { esp: { chipId: 18 } }, { missing: ['index.json'] });
  await walk(page, 'panel');
  await connectEsp(page);
  await expect(page.locator('#releases-note')).toContainText('HTTP 404');
  await expect(page.locator('#hint-file')).toContainText(label(page, 'writes a local file', 'schreibt eine lokale Datei'));
  await expect(page.locator('#write')).toBeDisabled();
  await page.locator('#cancel').click();
  await advancedOn(page);
  await walk(page, 'panel');
  await connectEsp(page);
  await expect(page.locator('#hint-file')).toHaveCount(0);
  await expect(page.locator('#write')).toHaveAttribute('data-block', 'releases');
  await page.locator('input[name="src"][value="file"]').check();
  await pickFile(page, '#file', 'panel.bin', IMAGES.panel);
  await expect(page.locator('#image')).toContainText(sha(IMAGES.panel));
  await expect(page.locator('#write')).toBeEnabled();
});

test('simple mode points to Advanced when "Keep settings" refuses the image', async ({ page }) => {
  const broken = Uint8Array.from(IMAGES.panel);
  broken[0xc000 + 8] ^= 0x01;
  await setup(page, { esp: { chipId: 18 } }, { images: { panel: broken } });
  await walk(page, 'panel');
  await connectEsp(page);
  await expect(page.locator('#keep-note.bad')).toContainText('MD5');
  await expect(page.locator('#hint-erase')).toContainText(label(page, 'writes the whole image', 'schreibt das ganze Image'));
  await expect(page.locator('#write')).toBeDisabled();
});

test('a board no release carries, picked while the release list loads, turns to the local file when the list arrives', async ({ page }) => {
  await setup(page, { bootsel: true }, { indexDelayMs: 3000 });
  await advancedOn(page);
  await walk(page, 'iomcu', 'iomcu-rbmod');
  await connectPico(page);
  await expect(page.locator('input[name="src"][value="release"]')).toBeChecked();
  // The list arrives: no release carries the rbmod carrier, the page shows the local file without a tap.
  await expect(page.locator('input[name="src"][value="file"]')).toBeChecked({ timeout: 10_000 });
  await expect(page.locator('#file')).toBeEnabled();
  await expect(page.locator('#tag option')).toHaveCount(0);
});

test('two .sig files picked one after the other: the later one wins, whichever check ends first', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  await expect(page.locator('#sig-state')).toHaveAttribute('data-state', 'unchecked');
  // Signature checks answer late by the given milliseconds, in call order.
  const delays = (ms: number[]): Promise<void> => page.evaluate((list) => {
    const w = window as unknown as { __verify?: SubtleCrypto['verify']; __calls: number };
    w.__verify ??= SubtleCrypto.prototype.verify;
    const verify = w.__verify;
    w.__calls = 0;
    SubtleCrypto.prototype.verify = function (this: SubtleCrypto, ...args: Parameters<SubtleCrypto['verify']>) {
      const r = verify.apply(this, args);
      const ms = list[w.__calls++] ?? 0;
      return new Promise((res) => setTimeout(() => res(r), ms));
    } as SubtleCrypto['verify'];
  }, ms);
  const calls = (n: number): Promise<unknown> => page.waitForFunction((k) => (window as unknown as { __calls: number }).__calls >= k, n);
  const sigState = page.locator('#sig-state');
  // The earlier check ends last: its late result is dropped.
  await delays([1500, 0]);
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  await calls(1);
  await pickFile(page, '#sigfile', 'other.sig', sigOf(IMAGES.panel));
  await expect(sigState).toHaveAttribute('data-state', 'mismatch');
  await page.waitForTimeout(2000);
  await expect(sigState).toHaveAttribute('data-state', 'mismatch');
  await expect(page.locator('#sig-picked')).toHaveText('other.sig');
  // The earlier check ends while the later one runs: the later result still lands.
  await delays([300, 1500]);
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  await calls(1);
  await pickFile(page, '#sigfile', 'other.sig', sigOf(IMAGES.panel));
  await calls(2);
  await page.waitForTimeout(2000);
  await expect(sigState).toHaveAttribute('data-state', 'mismatch');
  await expect(sigState).toContainText('other.sig');
  await expect(page.locator('#sig-picked')).toHaveText('other.sig');
});

test('a .sig file picked while a new local image is checked: the image lands with the verdict of that .sig file', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  await expect(page.locator('#sig-picked')).toHaveText('dial.bin.sig');
  // The image's check against dial.bin.sig answers 1500ms late; other.sig is picked meanwhile.
  await page.evaluate(() => {
    const w = window as unknown as { __calls: number };
    const verify = SubtleCrypto.prototype.verify;
    w.__calls = 0;
    SubtleCrypto.prototype.verify = function (this: SubtleCrypto, ...args: Parameters<SubtleCrypto['verify']>) {
      const r = verify.apply(this, args);
      const ms = w.__calls++ === 0 ? 1500 : 0;
      return new Promise((res) => setTimeout(() => res(r), ms));
    } as SubtleCrypto['verify'];
  });
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  await page.waitForFunction(() => (window as unknown as { __calls: number }).__calls >= 1);
  await pickFile(page, '#sigfile', 'other.sig', sigOf(IMAGES.panel));
  await expect(page.locator('#image')).toContainText('dial.bin');
  await expect(page.locator('#sig-state')).toHaveAttribute('data-state', 'mismatch');
  await expect(page.locator('#sig-state')).toContainText('other.sig');
  await page.waitForTimeout(1000);
  await expect(page.locator('#sig-state')).toHaveAttribute('data-state', 'mismatch');
  await expect(page.locator('#sig-picked')).toHaveText('other.sig');
});

test('a second .sig file for a local image: "checking" and WRITE disabled until its verdict lands', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  const sig = page.locator('#sig-state');
  const write = page.locator('#write');
  await expect(sig).toHaveAttribute('data-state', 'signed');
  await expect(write).toBeEnabled();
  // The next signature check answers 1500ms late.
  await page.evaluate(() => {
    const verify = SubtleCrypto.prototype.verify;
    SubtleCrypto.prototype.verify = function (this: SubtleCrypto, ...args: Parameters<SubtleCrypto['verify']>) {
      const r = verify.apply(this, args);
      return new Promise((res) => setTimeout(() => res(r), 1500));
    } as SubtleCrypto['verify'];
  });
  await pickFile(page, '#sigfile', 'other.sig', sigOf(IMAGES.panel));
  await expect(sig).toHaveAttribute('data-state', 'pending');
  await expect(sig).toContainText('other.sig');
  await expect(sig).toContainText(label(page, 'checking', 'wird geprüft'));
  await expect(write).toBeDisabled();
  await expect(write).toHaveAttribute('data-block', 'sig-pending');
  await expect(sig).toHaveAttribute('data-state', 'mismatch');
  await expect(sig).toContainText('other.sig');
  await expect(write).toBeEnabled();
});

test('the first .sig file for a local image: "checking" and WRITE disabled at once, until its verdict lands', async ({ page }) => {
  await setup(page, { esp: { chipId: 9 } });
  await advancedOn(page);
  await walk(page, 'file', 'dial');
  await connectEsp(page);
  await pickFile(page, '#file', 'dial.bin', IMAGES.dial);
  const sig = page.locator('#sig-state');
  const write = page.locator('#write');
  await expect(sig).toHaveAttribute('data-state', 'unchecked');
  await expect(write).toBeEnabled();
  // The check of the first .sig file answers 1500ms late; WRITE is disabled from the pick on.
  await page.evaluate(() => {
    const w = window as unknown as { __writeSeen: boolean[] };
    w.__writeSeen = [];
    const verify = SubtleCrypto.prototype.verify;
    SubtleCrypto.prototype.verify = function (this: SubtleCrypto, ...args: Parameters<SubtleCrypto['verify']>) {
      const r = verify.apply(this, args);
      return new Promise((res) => setTimeout(() => res(r), 1500));
    } as SubtleCrypto['verify'];
    document.addEventListener('change', (e) => {
      if ((e.target as HTMLElement).id !== 'sigfile') return;
      // After the page's own handler: the state the pick leaves before any await.
      queueMicrotask(() => w.__writeSeen.push((document.getElementById('write') as HTMLButtonElement).disabled));
    });
  });
  await pickFile(page, '#sigfile', 'dial.bin.sig', sigOf(IMAGES.dial));
  await expect(sig).toHaveAttribute('data-state', 'pending');
  await expect(write).toBeDisabled();
  await expect(write).toHaveAttribute('data-block', 'sig-pending');
  expect(await page.evaluate(() => (window as unknown as { __writeSeen: boolean[] }).__writeSeen)).toEqual([true]);
  await expect(sig).toHaveAttribute('data-state', 'signed');
  await expect(write).toBeEnabled();
});
