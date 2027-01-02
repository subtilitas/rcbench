// The power node and the angle node on the built page: the variant "INA228 read by", the boards of the
// power node, the angle node with its function, their rows in the parts list, the link tokens and the
// help bubble of the function.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';
import { CATALOGUE } from '../src/core.ts';
import { FUNCTION_HELP } from '../core/help_data.ts';
import { expectLoaded, watchErrors as watch } from './lib/watch.ts';

const SIZES = [{ width: 360, height: 800 }, { width: 1280, height: 800 }];

const hashOf = (page: Page): Promise<string> => page.evaluate(() => location.hash);

async function open(page: Page, hash: string): Promise<void> {
  await page.goto('about:blank');
  await page.goto(`./${hash}`);
  await page.locator('#h-buy').waitFor();
}

const radios = (page: Page, key: string): Promise<string[]> =>
  page.locator(`input[name="${key}"]`).evaluateAll((all) => all.map((x) => (x as HTMLInputElement).value));

const buyRow = (page: Page, part: string): ReturnType<Page['locator']> => page.locator(`#buy > li[data-part="${part}"]`);

for (const size of SIZES) {
  test.describe(`${size.width} px`, () => {
    test.use({ viewport: size, locale: 'en-GB' });

    test('INA228 read by the IOmcu is the default and has no node', async ({ page }) => {
      const seen = watch(page);
      await open(page, '#v=1&f=escpow');
      await expectLoaded(page);
      expect(await radios(page, 'inaSource')).toEqual(['wired', 'node']);
      await expect(page.locator('#o-inaSource-wired')).toBeChecked();
      expect(await radios(page, 'pnodeBoard')).toEqual([]);
      await expect(buyRow(page, 'pnode')).toHaveCount(0);
      await expect(buyRow(page, 'ina228')).not.toHaveCount(0);
      expect(await hashOf(page)).toBe('#v=1&f=escpow');
      expect(seen.errors).toEqual([]);
    });

    test('INA228 source NODE adds the power node with its board, its row and its link token', async ({ page }) => {
      const seen = watch(page);
      await open(page, '#v=1&f=escpow');
      await page.locator('#o-inaSource-node').check();
      await expect.poll(() => hashOf(page)).toBe('#v=1&f=escpow&o=inanode');
      expect(await radios(page, 'pnodeBoard')).toEqual(['c6zero', 'es3c28p', 'ws185', 'ws169']);
      await expect(page.locator('#o-pnodeBoard-c6zero')).toBeChecked();
      await expect(buyRow(page, 'pnode')).not.toHaveCount(0);
      await expect(buyRow(page, 'pnode').filter({ hasText: 'ESP32-C6-Zero' }).first()).toBeAttached();
      const boards: Array<[string, string, string]> = [
        ['es3c28p', 'pndisplay', 'ES3C28P'],
        ['ws185', 'pnround', 'ESP32-S3-Touch-LCD-1.85'],
        ['ws169', 'pnws169', 'ESP32-S3-Touch-LCD-1.69'],
      ];
      for (const [value, token, text] of boards) {
        await page.locator(`#o-pnodeBoard-${value}`).check();
        await expect.poll(() => hashOf(page)).toBe(`#v=1&f=escpow&o=inanode,${token}`);
        await expect(buyRow(page, 'pnode').filter({ hasText: text }).first()).toBeAttached();
      }
      // The link opens the same setup, and the source WIRED removes the node.
      await open(page, '#v=1&f=escpow&o=inanode,pnround');
      await expect(page.locator('#o-inaSource-node')).toBeChecked();
      await expect(page.locator('#o-pnodeBoard-ws185')).toBeChecked();
      await expect(buyRow(page, 'pnode').filter({ hasText: 'ESP32-S3-Touch-LCD-1.85' }).first()).toBeAttached();
      await page.locator('#o-inaSource-wired').check();
      // The board stays chosen while it is hidden: the source NODE brings it back.
      await expect.poll(() => hashOf(page)).toBe('#v=1&f=escpow&o=pnround');
      await expect(buyRow(page, 'pnode')).toHaveCount(0);
      expect(await radios(page, 'pnodeBoard')).toEqual([]);
      expect(seen.errors).toEqual([]);
    });

    test('the angle node is a function with a part and 2 boards', async ({ page }) => {
      const seen = watch(page);
      await open(page, '#v=1');
      await page.locator('#f-anglenode').check();
      await expect.poll(() => hashOf(page)).toBe('#v=1&f=anglenode');
      await expect(buyRow(page, 'anode')).not.toHaveCount(0);
      expect(await radios(page, 'anodeBoard')).toEqual(['ws185a', 'ws169a']);
      await page.locator('#o-anodeBoard-ws169a').check();
      await expect.poll(() => hashOf(page)).toBe('#v=1&f=anglenode&o=anws169');
      await expect(buyRow(page, 'anode').filter({ hasText: 'ESP32-S3-Touch-LCD-1.69' }).first()).toBeAttached();
      await open(page, '#v=1&f=anglenode&o=anws169');
      await expect(page.locator('#o-anodeBoard-ws169a')).toBeChecked();
      expect(seen.errors).toEqual([]);
    });

    test('the function help names what the angle node does, in English and German', async ({ page }) => {
      await open(page, '#v=1&l=en');
      await expect(page.locator('#hb-f-anglenode')).toContainText(FUNCTION_HELP.anglenode!.en.slice(0, 40));
      await open(page, '#v=1&l=de');
      await expect(page.locator('#hb-f-anglenode')).toContainText(FUNCTION_HELP.anglenode!.de.slice(0, 40));
      expect(CATALOGUE.functions.some((f) => f.id === 'anglenode')).toBe(true);
    });
  });
}
