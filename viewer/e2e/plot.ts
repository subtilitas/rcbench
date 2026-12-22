// Reads of the graph's data-* attributes. The page writes them when it
// paints, so before the first paint an attribute is absent: a missing
// attribute reads as null (attr) or NaN (num, win, cursor), never as 0 or ''.
// Wait for a value with expect.poll(() => num(page, 'x0')).toBe(1000).

import type { Page } from '@playwright/test';

export const attr = (page: Page, name: string): Promise<string | null> => page.locator('#plot').getAttribute(`data-${name}`);

export const num = async (page: Page, name: string): Promise<number> => {
  const v = await attr(page, name);
  return v === null ? NaN : Number(v);
};

/** The window x0, x1 from one paint: both attributes are read in one task. */
export const win = (page: Page): Promise<[number, number]> => page.locator('#plot').evaluate((c) => {
  const n = (k: string): number => (c.getAttribute(k) === null ? NaN : Number(c.getAttribute(k)));
  return [n('data-x0'), n('data-x1')];
});

/** The window's width x1 - x0, NaN before the first paint. */
export const span = async (page: Page): Promise<number> => {
  const [x0, x1] = await win(page);
  return x1 - x0;
};
