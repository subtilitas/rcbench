// The help bubbles of the ticks in the chooser under `vite preview`: the
// keyboard focus of a tick, the pointer over its mark, a tap on the mark,
// Escape, the German text and the width of a phone.

import { expect, test } from '@playwright/test';
import type { Locator, Page } from '@playwright/test';
import { CATALOGUE, FUNCTION_PLAIN, alwaysOn } from '../src/core.ts';
import { FUNCTION_HELP } from '../core/help_data.ts';
import { t } from '../src/i18n.ts';
import { watchErrors as watch } from './lib/watch.ts';

const FUNCTIONS = CATALOGUE.functions.filter((f) => !alwaysOn(CATALOGUE, f)).map((f) => f.id);
const OWNED = CATALOGUE.parts.filter((p) => p.selectable).map((p) => p.id);
const role = (id: string, lang: 'en' | 'de'): string => CATALOGUE.parts.find((p) => p.id === id)!.role![lang];

async function open(page: Page, hash: string): Promise<void> {
  await page.goto('about:blank');
  await page.goto(`./${hash}`);
  await page.locator('svg.drawing').waitFor({ state: 'attached' });
}

const focused = (page: Page): Promise<string> => page.evaluate(() => document.activeElement?.id ?? '');

/** Moves the focus to the control `id` with the Tab key alone, from the top of the page. */
async function tabTo(page: Page, id: string): Promise<void> {
  await page.evaluate(() => {
    (document.activeElement as HTMLElement | null)?.blur();
    window.scrollTo(0, 0);
  });
  for (let i = 0; i < 400; i++) {
    await page.keyboard.press('Tab');
    if (await focused(page) === id) return;
  }
  throw new Error(`Tab does not reach #${id}`);
}

const mark = (page: Page, input: string): Locator => page.locator(`.row:has(#${input}) > .info`);

/**
 * The document is not wider than the viewport, the bubble lies inside it from left to right, and from top to
 * bottom between the top of the viewport and the top of the bar of the narrow layout, to the rounding of the
 * scroll position (under 1px).
 */
async function onScreen(page: Page, bubble: Locator): Promise<void> {
  const [scroll, width, barTop] = await page.evaluate(() => [
    document.documentElement.scrollWidth,
    window.innerWidth,
    document.getElementById('bar')!.getBoundingClientRect().top,
  ]);
  expect(scroll).toBeLessThanOrEqual(width);
  const box = await bubble.boundingBox();
  expect(box).not.toBeNull();
  expect(box!.x).toBeGreaterThanOrEqual(0);
  expect(box!.x + box!.width).toBeLessThanOrEqual(width);
  expect(box!.y).toBeGreaterThan(-1);
  expect(box!.y + box!.height).toBeLessThan(barTop + 1);
}

/**
 * How far the box of `bubble` reaches over the top and under the bottom of the part of the viewport that shows
 * it: the viewport, cut by the client box of #choose where #choose scrolls (1024px and wider).
 */
const cut = (bubble: Locator): Promise<{ top: number; bottom: number }> => bubble.evaluate((box) => {
  const choose = document.getElementById('choose')!;
  const b = box.getBoundingClientRect();
  let top = 0;
  let bottom = window.innerHeight;
  if (getComputedStyle(choose).overflowY !== 'visible') {
    const c = choose.getBoundingClientRect();
    top = Math.max(top, c.top + choose.clientTop);
    bottom = Math.min(bottom, c.top + choose.clientTop + choose.clientHeight);
  }
  return { top: Math.max(0, top - b.top), bottom: Math.max(0, b.bottom - bottom) };
});

/**
 * The sum of both parts of `cut`: 0 when the whole bubble shows. A scroll position is a whole number of pixels and
 * the height of a text is not: after a scroll up to 1px (not included) stays cut.
 */
const cutOff = async (bubble: Locator): Promise<number> => {
  const c = await cut(bubble);
  return c.top + c.bottom;
};

/**
 * Tabs from the top of the page through every tick, functions and the parts you own, and runs `each` on the
 * bubble of each tick as the focus reaches it.
 */
async function tabSweep(page: Page, each: (id: string, bubble: Locator) => Promise<void>): Promise<void> {
  await page.locator('#own-summary').click();
  const ids = await page.locator('#choose .row input').evaluateAll((inputs) => inputs.map((i) => i.id));
  expect(ids).toEqual(expect.arrayContaining(['f-stick', `f-${FUNCTIONS.at(-1)}`, `p-${OWNED.at(-1)}`]));
  expect(ids).toHaveLength(FUNCTIONS.length + OWNED.length);
  // The page scrolls smoothly: a smooth scroll to the top would go on after the first Tab and undo its scroll.
  await page.evaluate(() => {
    (document.activeElement as HTMLElement | null)?.blur();
    window.scrollTo({ top: 0, behavior: 'instant' });
    document.getElementById('choose')!.scrollTop = 0;
  });
  const seen: string[] = [];
  for (let i = 0; i < 400 && seen.length < ids.length; i++) {
    await page.keyboard.press('Tab');
    const id = await focused(page);
    if (!ids.includes(id) || seen.includes(id)) continue;
    seen.push(id);
    const bubble = page.locator(`#hb-${id}`);
    await expect(bubble).toBeVisible();
    await each(id, bubble);
  }
  expect(seen.sort()).toEqual([...ids].sort());
}

test.describe('1280 px, keyboard and pointer', () => {
  test.use({ viewport: { width: 1280, height: 800 }, locale: 'en-GB' });

  test('the focus of a tick opens its bubble, Escape and the next Tab close it, the Tab order stays', async ({ page }) => {
    const seen = watch(page);
    await open(page, '#v=1');
    const bubble = page.locator('#hb-f-servo');
    await expect(page.locator('#f-servo')).toHaveAttribute('aria-describedby', 'w-servo hb-f-servo');
    await expect(bubble).toHaveAttribute('role', 'tooltip');
    await expect(bubble).toBeHidden();
    // Neither the mark nor the bubble takes the focus: the next stop after a tick is the next tick.
    await expect(page.locator('#choose .info[tabindex], #choose .bubble [tabindex], #choose .bubble a, #choose .bubble button')).toHaveCount(0);
    await tabTo(page, 'f-servo');
    await expect(bubble).toBeVisible();
    await expect(bubble.locator('p').first()).toHaveText(FUNCTION_PLAIN.servo!.more.en);
    await expect(bubble.locator('p').last()).toHaveText(t('en', 'hData') + FUNCTION_HELP.servo!.en);
    // The purpose and the line "You need" stand in the row, without a tap.
    await expect(page.locator('#w-servo')).toContainText(`${FUNCTION_PLAIN.servo!.purpose.en}You need: your servo, `);
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(1);

    // Escape closes it; the focus and the tick stay.
    await page.keyboard.press('Escape');
    await expect(bubble).toBeHidden();
    await expect(page.locator('#f-servo')).toBeFocused();
    await expect(page.locator('#f-servo')).not.toBeChecked();

    // The next Tab moves on to the next tick and its bubble; back with Shift+Tab, the first opens again.
    await page.keyboard.press('Tab');
    await expect(page.locator('#f-esc')).toBeFocused();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await expect(bubble).toBeHidden();
    await page.keyboard.press('Shift+Tab');
    await expect(bubble).toBeVisible();

    // Space ticks the function; the page draws the chooser again and the bubble of the focused tick stays.
    await page.keyboard.press('Space');
    await expect(page.locator('#f-servo')).toBeChecked();
    await expect(page.locator('#f-servo')).toBeFocused();
    await expect(page.locator('#hb-f-servo')).toBeVisible();

    // A blur closes it.
    await page.evaluate(() => (document.activeElement as HTMLElement | null)?.blur());
    await expect(page.locator('#hb-f-servo')).toBeHidden();
    expect(seen).toEqual({ foreign: [], errors: [] });
  });

  test('the pointer over the mark opens the bubble, the bubble holds it open, Escape closes it', async ({ page }) => {
    await open(page, '#v=1');
    const bubble = page.locator('#hb-f-esc');
    await mark(page, 'f-esc').hover();
    await expect(bubble).toBeVisible();
    await expect(bubble).toContainText(FUNCTION_PLAIN.esc!.more.en);
    // The pointer moves from the mark into the bubble: it stays open.
    const box = (await bubble.boundingBox())!;
    await page.mouse.move(box.x + box.width - 10, box.y + 6, { steps: 4 });
    await expect(bubble).toBeVisible();
    await page.mouse.move(box.x + 20, box.y + box.height - 4, { steps: 4 });
    await expect(bubble).toBeVisible();
    // Off the bubble and off the mark it closes.
    await page.locator('#h-choose').hover();
    await expect(bubble).toBeHidden();
    // Escape closes it while the pointer rests on the mark; the pointer entering the mark again opens it.
    await mark(page, 'f-esc').hover();
    await expect(bubble).toBeVisible();
    await page.keyboard.press('Escape');
    await expect(bubble).toBeHidden();
    await page.locator('#h-choose').hover();
    await mark(page, 'f-esc').hover();
    await expect(bubble).toBeVisible();
    // The pointer over the label alone opens nothing.
    await page.locator('#h-choose').hover();
    await page.locator('label:has(#f-servo)').hover();
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(0);
  });

  test('a click on the mark opens the bubble and leaves the tick, a click elsewhere closes it', async ({ page }) => {
    await open(page, '#v=1');
    const hash = new URL(page.url()).hash;
    await mark(page, 'f-esc').click();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await expect(page.locator('#f-esc')).not.toBeChecked();
    await page.locator('#h-choose').click();
    await expect(page.locator('#hb-f-esc')).toBeHidden();
    expect(new URL(page.url()).hash).toBe(hash);
  });

  test('a bubble opened by a click gives way to the focus and the pointer: one bubble at a time', async ({ page }) => {
    await open(page, '#v=1');
    const shown = page.locator('#choose .bubble:visible');
    // A click opens the bubble of f-esc; with the pointer elsewhere, Tab moves the focus to the next tick and
    // shows its bubble alone.
    await mark(page, 'f-esc').click();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await page.locator('#h-choose').hover();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await page.keyboard.press('Tab');
    const next = await focused(page);
    expect(next).toMatch(/^f-/);
    expect(next).not.toBe('f-esc');
    await expect(page.locator(`#hb-${next}`)).toBeVisible();
    await expect(shown).toHaveCount(1);

    // A click opens the bubble of f-esc; the pointer entering the mark of f-servo shows that bubble alone.
    await page.evaluate(() => (document.activeElement as HTMLElement | null)?.blur());
    await mark(page, 'f-esc').click();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await mark(page, 'f-servo').hover();
    await expect(page.locator('#hb-f-servo')).toBeVisible();
    await expect(shown).toHaveCount(1);
  });

  test('the focus of one tick and the pointer on the mark of another show one bubble, the latest', async ({ page }) => {
    // High enough for 2 rows, the bubble of the second and a third row with its mark clear of both bubbles.
    await page.setViewportSize({ width: 1280, height: 1100 });
    await open(page, '#v=1');
    const shown = page.locator('#choose .bubble:visible');
    await tabTo(page, 'f-servo');
    // The row of f-servo at the top of the chooser. The second mark is the first one that stands clear of the
    // bubbles of f-servo and f-esc and whole in the part of the chooser that shows: which row that is
    // depends on the length of the texts and on the fonts. Nothing scrolls while the pointer rests on it.
    await page.locator('.row:has(#f-servo)').evaluate((row) => {
      const c = document.getElementById('choose')!;
      c.scrollTop += row.getBoundingClientRect().top - (c.getBoundingClientRect().top + c.clientTop);
      // The chooser at its sticky place, whole in the viewport.
      window.scrollBy({ top: c.getBoundingClientRect().top - 8, behavior: 'instant' });
    });
    const chooseTop = (): Promise<number> => page.evaluate(() => document.getElementById('choose')!.scrollTop);
    const top = await chooseTop();
    const { far, clearOf, showsTo } = await page.evaluate(() => {
      const bottomOf = (id: string): number => {
        const box = document.getElementById(id)!;
        box.style.setProperty('display', 'block', 'important');
        const { bottom } = box.getBoundingClientRect();
        box.style.removeProperty('display');
        return bottom;
      };
      const clearOf = Math.max(bottomOf('hb-f-servo'), bottomOf('hb-f-esc'));
      const c = document.getElementById('choose')!;
      const showsTo = Math.min(window.innerHeight, c.getBoundingClientRect().top + c.clientTop + c.clientHeight);
      const input = [...c.querySelectorAll<HTMLElement>('.row:has(> .info) input')].find((el) => {
        const m = el.closest('.row')!.querySelector('.info')!.getBoundingClientRect();
        return m.height > 0 && m.top > clearOf && m.bottom < showsTo;
      });
      return { far: input?.id ?? '', clearOf, showsTo };
    });
    expect(far, `a mark between ${clearOf} px and ${showsTo} px`).toMatch(/^f-/);
    const markBox = (await mark(page, far).boundingBox())!;
    expect(markBox.y).toBeGreaterThan(clearOf);
    expect(markBox.y + markBox.height).toBeLessThan(showsTo);
    await expect(page.locator('#hb-f-servo')).toBeVisible();

    // Focus first, then the pointer: the bubble of the mark under the pointer shows alone.
    await page.mouse.move(markBox.x + markBox.width / 2, markBox.y + markBox.height / 2);
    await expect(page.locator(`#hb-${far}`)).toBeVisible();
    await expect(shown).toHaveCount(1);
    // Pointer first, then the focus: Tab moves the focus while the pointer rests on the second mark, and the
    // bubble of the newly focused tick shows alone.
    await page.keyboard.press('Tab');
    await expect(page.locator('#f-esc')).toBeFocused();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await expect(shown).toHaveCount(1);
    expect(await chooseTop()).toBe(top);
    // The pointer entering the mark again makes it the latest trigger. The pointer leaves to the result column,
    // which scrolls nothing.
    await page.mouse.move(900, 400);
    await page.mouse.move(markBox.x + markBox.width / 2, markBox.y + markBox.height / 2);
    await expect(page.locator(`#hb-${far}`)).toBeVisible();
    await expect(shown).toHaveCount(1);
    // Shift+Tab back to f-servo: its bubble shows again, alone.
    await page.keyboard.press('Shift+Tab');
    await expect(page.locator('#hb-f-servo')).toBeVisible();
    await expect(shown).toHaveCount(1);
  });

  test('a second click on the mark closes the bubble while the pointer rests on the mark', async ({ page }) => {
    await open(page, '#v=1');
    const bubble = page.locator('#hb-f-esc');
    await mark(page, 'f-esc').click();
    await expect(bubble).toBeVisible();
    await mark(page, 'f-esc').click();
    await expect(bubble).toBeHidden();
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(0);
    // The pointer leaving the mark and entering it again opens the bubble; the tick stays as it is.
    await page.locator('#h-choose').hover();
    await mark(page, 'f-esc').hover();
    await expect(bubble).toBeVisible();
    await expect(page.locator('#f-esc')).not.toBeChecked();
    // The focus of the tick still opens a bubble a click closed.
    await mark(page, 'f-esc').click();
    await mark(page, 'f-esc').click();
    await page.locator('#h-choose').hover();
    await tabTo(page, 'f-esc');
    await expect(bubble).toBeVisible();
  });

  test('the question before a removal hides the bubble, and one Escape answers it', async ({ page }) => {
    await open(page, '#v=1&p=sd');
    await page.locator('#own-summary').click();
    await tabTo(page, 'p-sd');
    await expect(page.locator('#hb-p-sd')).toBeVisible();
    await page.keyboard.press('Space');
    // The focus moves to "Keep": the bubble closes and leaves the question under the row free.
    await expect(page.locator('.row:has(#p-sd) + #rmwarn')).toHaveCount(1);
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(0);
    await page.keyboard.press('Escape');
    await expect(page.locator('#rmwarn')).toHaveCount(0);
    await expect(page.locator('#p-sd')).toBeFocused();
    await expect(page.locator('#p-sd')).toBeChecked();
    await expect(page.locator('#hb-p-sd')).toBeVisible();
  });

  test('the bubbles in German', async ({ page }) => {
    await open(page, '#v=1&l=de');
    await tabTo(page, 'f-esc');
    const bubble = page.locator('#hb-f-esc');
    await expect(bubble).toBeVisible();
    await expect(bubble.locator('p').first()).toHaveText(FUNCTION_PLAIN.esc!.more.de);
    await expect(bubble).toContainText(FUNCTION_HELP.esc!.de);
    await expect(page.locator('#w-esc')).toContainText('Du brauchst: deinen Motorregler (ESC) mit Motor, ESC-Akku (für den Motorregler).');
    await page.locator('#own-summary').click();
    await mark(page, 'p-ina228').hover();
    await expect(page.locator('#hb-p-ina228')).toContainText(role('ina228', 'de'));
    await expect(page.locator('#hb-p-ina228')).toContainText('Versorgung, 5V: IOmcu VBUS (Pad 40).');
  });

  test('a tick Tab reaches during a smooth scroll stays in view with its bubble', async ({ page }) => {
    // The page scrolls smoothly. A scroll still running when the focus comes to a tick that is in view at that
    // moment would carry the tick away: the focus stops it. The scroll here runs to the top of the page, where
    // the row of #f-stick lies under the lower edge of the window.
    await open(page, '#v=1&l=en');
    await page.locator('#own-summary').click();
    await tabTo(page, 'f-servotest');
    const row = page.locator('.row:has(#f-stick)');
    const below = await row.evaluate((r) => r.getBoundingClientRect().bottom + window.scrollY - window.innerHeight);
    expect(below).toBeGreaterThan(0);
    await row.evaluate((r) => {
      window.scrollTo({ top: r.getBoundingClientRect().top + window.scrollY - 200, behavior: 'instant' });
      document.querySelector('h1')!.scrollIntoView({ behavior: 'smooth' });
    });
    await page.keyboard.press('Tab');
    expect(await focused(page)).toBe('f-stick');
    await page.waitForTimeout(1500);
    const bubble = page.locator('#hb-f-stick');
    await expect(bubble).toBeVisible();
    expect(await cutOff(bubble)).toBeLessThan(1);
    expect(await row.evaluate((r) => r.getBoundingClientRect().bottom)).toBeLessThanOrEqual(800);
  });

  for (const lang of ['en', 'de'] as const) {
    test(`the bubble of every tick shows whole when Tab reaches it, ${lang}`, async ({ page }) => {
      // #choose scrolls at this width and clips its content: a bubble under a row at the lower edge opens over it.
      await open(page, `#v=1&l=${lang}`);
      await tabSweep(page, async (id, bubble) => {
        await expect.poll(() => cutOff(bubble), { message: `the bubble of #${id} is cut off` }).toBeLessThan(1);
      });
    });
  }

  test('the pointer over the mark of a row at the lower edge of the chooser opens a bubble that shows whole', async ({ page }) => {
    await open(page, '#v=1&l=de');
    await page.locator('#own-summary').click();
    const last = `p-${OWNED.at(-1)}`;
    // The chooser sticks at the top of the viewport; the row of the last part sits on its lower edge.
    await page.evaluate(() => window.scrollTo({ top: 400, behavior: 'instant' }));
    const gap = await page.locator(`.row:has(#${last})`).evaluate((row) => {
      const c = document.getElementById('choose')!;
      c.scrollTop += row.getBoundingClientRect().bottom - (c.getBoundingClientRect().top + c.clientTop + c.clientHeight);
      return c.getBoundingClientRect().top + c.clientTop + c.clientHeight - row.getBoundingClientRect().bottom;
    });
    expect(Math.abs(gap)).toBeLessThan(2);
    await mark(page, last).hover();
    const bubble = page.locator(`#hb-${last}`);
    await expect(bubble).toBeVisible();
    await expect.poll(() => cutOff(bubble)).toBeLessThan(1);
  });
});

/** The room a bubble shows in, as helpRoom() of src/main.ts takes it: over the bar, and inside #choose where that scrolls. */
const shownIn = (bubble: Locator): Promise<{ cut: number; row: number; box: number; room: number; nameFree: boolean; lifted: boolean }> =>
  bubble.evaluate((box) => {
    const row = box.parentElement!;
    const choose = document.getElementById('choose')!;
    const bar = document.getElementById('bar')!;
    let top = 0;
    let bottom = getComputedStyle(bar).display === 'none' ? window.innerHeight : bar.getBoundingClientRect().top;
    if (getComputedStyle(choose).overflowY !== 'visible') {
      const c = choose.getBoundingClientRect();
      top = Math.max(top, c.top + choose.clientTop);
      bottom = Math.min(bottom, c.top + choose.clientTop + choose.clientHeight);
    }
    const b = box.getBoundingClientRect();
    const r = row.getBoundingClientRect();
    const name = row.querySelector('b')!.getBoundingClientRect();
    return {
      cut: Math.max(0, top - b.top) + Math.max(0, b.bottom - bottom), row: r.height, box: b.height, room: bottom - top,
      nameFree: (b.top >= name.bottom || b.bottom <= name.top) && name.top > top - 1 && name.bottom < bottom + 1,
      lifted: b.top < r.bottom - 2 && b.bottom > r.bottom,
    };
  });

// The fonts of the visitor decide how high a row and its bubble are. So the height of the window is taken from the
// highest pair, 60px less than both need: on every machine the 2 do not fit one under the other.
for (const width of [360, 1280]) {
  for (const lang of ['en', 'de'] as const) {
    test(`a bubble shows whole with the name of its row when both are higher than the window, ${width} px, ${lang}`, async ({ page }) => {
      await page.setViewportSize({ width, height: 800 });
      await open(page, `#v=1&l=${lang}`);
      await expect(page.locator('#hb-f-escpow .data')).not.toBeEmpty();
      await page.locator('#own-summary').click();
      const need = await page.locator('#choose .row').evaluateAll((list) => Math.max(...list.map((row) => {
        const box = row.querySelector<HTMLElement>('.bubble')!;
        box.style.setProperty('display', 'block', 'important');
        const height = row.getBoundingClientRect().height + box.offsetHeight;
        box.style.removeProperty('display');
        return height;
      })));
      await page.locator('#own-summary').click();
      // At the top of its scroll the chooser, or the page, has its full height: what it takes beside the room is fixed.
      await page.evaluate(() => window.scrollTo({ top: 600, behavior: 'instant' }));
      const { room } = await shownIn(page.locator('#hb-f-servo'));
      await page.setViewportSize({ width, height: Math.ceil(need) - 60 + Math.round(800 - room) });
      let lifted = 0;
      await tabSweep(page, async (id, bubble) => {
        await expect.poll(async () => (await shownIn(bubble)).cut, { message: `the bubble of #${id} is cut off` }).toBeLessThan(1);
        const at = await shownIn(bubble);
        expect(at.nameFree, `the bubble of #${id} covers the name of its row, or the name is out of view`).toBe(true);
        if (at.lifted) {
          lifted++;
          expect(at.row + at.box).toBeGreaterThan(at.room);
        }
      });
      expect(lifted).toBeGreaterThan(0);
    });
  }
}

test.describe('the technical data loads after the first paint', () => {
  test.use({ viewport: { width: 360, height: 800 }, locale: 'de-DE' });
  const CHUNK = '**/help_data-*.js';
  /** The top and the height of every row of the chooser, in page px. */
  const rows = (page: Page): Promise<number[][]> => page.locator('#choose .grp .row, #choose ul.base > li').evaluateAll((list) => list.map((el) => {
    const b = el.getBoundingClientRect();
    return [b.top + window.scrollY, b.height];
  }));

  test('the rows are whole before it is there and do not move when it comes, also under an open bubble', async ({ page }) => {
    const seen = watch(page);
    let release = (): void => {};
    const held = new Promise<void>((done) => { release = done; });
    await page.route(CHUNK, async (route) => {
      await held;
      await route.continue();
    });
    await open(page, '#v=1&l=de');
    await expect(page.locator('#w-servo')).toContainText('Du brauchst: dein Servo');
    await mark(page, 'f-servo').click();
    const line = page.locator('#hb-f-servo .data');
    await expect(page.locator('#hb-f-servo')).toBeVisible();
    await expect(line).toBeHidden();
    const before = await rows(page);
    expect(before).toHaveLength(CATALOGUE.functions.length);
    release();
    await expect(line).toHaveText(t('de', 'hData') + FUNCTION_HELP.servo!.de);
    await expect(line).toBeVisible();
    await expect(page.locator('.row:has(#f-servo)')).toHaveAttribute('data-open', '');
    expect(await rows(page)).toEqual(before);
    expect(seen).toEqual({ foreign: [], errors: [] });
    // Every function has its line, and a page that goes offline now keeps it through a change of the language.
    await page.context().setOffline(true);
    for (const lang of ['en', 'de'] as const) {
      await page.locator(`button[data-lang="${lang}"]`).click();
      await expect(page.locator('#choose [data-d]')).toHaveText(
        await page.locator('#choose [data-d]').evaluateAll((list) => list.map((el) => (el as HTMLElement).dataset.d!))
          .then((ids) => ids.map((id) => t(lang, 'hData') + FUNCTION_HELP[id]![lang])),
      );
    }
    // The pictures of the parts that were not in view are all the page misses offline.
    expect(seen.errors.filter((e) => !/ERR_INTERNET_DISCONNECTED/.test(e))).toEqual([]);
  });

  for (const width of [360, 1280]) {
    for (const way of ['keyboard', 'click'] as const) {
      test(`a bubble that shows when it comes grows and stays whole, ${width} px, ${way}`, async ({ page }) => {
        // 10px more than the row and its whole bubble need: under the row there is room, over it there is none.
        await page.setViewportSize({ width, height: 800 });
        await open(page, '#v=1&l=de');
        await expect(page.locator('#hb-f-tap .data')).not.toBeEmpty();
        await page.evaluate(() => window.scrollTo({ top: 600, behavior: 'instant' }));
        const { room } = await shownIn(page.locator('#hb-f-tap'));
        const need = await page.locator('#hb-f-tap').evaluate((box: HTMLElement) => {
          box.style.setProperty('display', 'block', 'important');
          return box.parentElement!.getBoundingClientRect().height + box.offsetHeight;
        });
        await page.setViewportSize({ width, height: Math.ceil(need) + 10 + Math.round(800 - room) });
        await page.goto('about:blank');
        let release = (): void => {};
        const held = new Promise<void>((done) => { release = done; });
        await page.route(CHUNK, async (route) => {
          await held;
          await route.continue();
        });
        await open(page, '#v=1&l=de');
        const bubble = page.locator('#hb-f-tap');
        if (way === 'keyboard') await tabTo(page, 'f-tap');
        else await mark(page, 'f-tap').click();
        await expect.poll(async () => (await shownIn(bubble)).cut).toBeLessThan(1);
        const before = (await shownIn(bubble)).box;
        release();
        await expect(bubble.locator('.data')).toBeVisible();
        expect((await shownIn(bubble)).box).toBeGreaterThan(before + 20);
        await expect.poll(async () => (await shownIn(bubble)).cut).toBeLessThan(1);
      });
    }
  }

  test('a load that fails says so in the line, and the data comes when the browser is online again', async ({ page }) => {
    await page.route(CHUNK, (route) => route.abort());
    await open(page, '#v=1&l=de');
    await mark(page, 'f-esc').click();
    const line = page.locator('#hb-f-esc .data');
    await expect(line).toHaveText('Technische Daten: nicht geladen. Lade die Seite neu.');
    await page.unroute(CHUNK);
    await page.evaluate(() => window.dispatchEvent(new Event('online')));
    await expect(line).toHaveText(t('de', 'hData') + FUNCTION_HELP.esc!.de);
  });
});

// A window too short for the tallest bubbles: the bubble of a row in the middle fits neither under nor over the
// row. It opens under the row, where #choose scrolls down to its end; its top is never cut off.
for (const viewport of [{ width: 1100, height: 450 }, { width: 1024, height: 500 }]) {
  test.describe(`${viewport.width} x ${viewport.height} px, keyboard`, () => {
    test.use({ viewport, locale: 'en-GB' });

    for (const lang of ['en', 'de'] as const) {
      test(`the top of every bubble shows when Tab reaches it, and #choose scrolls to its end, ${lang}`, async ({ page }) => {
        await open(page, `#v=1&l=${lang}`);
        let tall = 0;
        await tabSweep(page, async (id, bubble) => {
          await expect.poll(async () => (await cut(bubble)).top, { message: `the top of the bubble of #${id} is cut off` }).toBeLessThan(1);
          // A bubble taller than half the room #choose shows: under a row in the middle of that room it fits
          // neither under nor over the row.
          if (await bubble.evaluate((box) => {
            const c = document.getElementById('choose')!.getBoundingClientRect();
            const room = Math.min(c.bottom, window.innerHeight) - Math.max(c.top, 0);
            return 2 * (box as HTMLElement).offsetHeight > room;
          })) tall++;
          // Scrolled into view, the whole bubble shows, to the rounding of the scroll position (under 1px); of one
          // taller than the room of #choose, as much as the room holds. The scroll repeats on each poll: a smooth
          // scroll that the focus started can still run and move the row.
          await expect.poll(async () => {
            const over = await bubble.evaluate((box) => {
              box.scrollIntoView({ block: 'nearest', behavior: 'instant' });
              const c = document.getElementById('choose')!;
              const top = c.getBoundingClientRect().top + c.clientTop;
              const room = Math.min(top + c.clientHeight, window.innerHeight) - Math.max(top, 0);
              return Math.max(0, box.getBoundingClientRect().height - room);
            });
            return await cutOff(bubble) - over;
          }, { message: `the bubble of #${id} is cut off after a scroll` }).toBeLessThan(1);
        });
        // The case this window is for: at least one bubble that fits neither way under a row in the middle.
        if (lang === 'de') expect(tall).toBeGreaterThan(0);
      });
    }
  });
}

test.describe('360 px, touch', () => {
  test.use({ viewport: { width: 360, height: 740 }, hasTouch: true, isMobile: true, locale: 'en-GB' });

  test('a tap on the mark opens the bubble and never changes the tick; the bubble stays on screen', async ({ page }) => {
    const seen = watch(page);
    await open(page, '#v=1');
    const hash = new URL(page.url()).hash;
    for (const id of FUNCTIONS) {
      const bubble = page.locator(`#hb-f-${id}`);
      await mark(page, `f-${id}`).tap();
      await expect(bubble).toBeVisible();
      await expect(page.locator('#choose .bubble:visible')).toHaveCount(1);
      await expect(page.locator(`#f-${id}`)).not.toBeChecked();
      await onScreen(page, bubble);
      // A second tap on the mark closes the bubble: it covers the rows under it.
      await mark(page, `f-${id}`).tap();
      await expect(bubble).toBeHidden();
    }
    expect(new URL(page.url()).hash).toBe(hash);
    // A tap on the open bubble closes it too.
    await mark(page, 'f-esc').tap();
    await page.locator('#hb-f-esc').tap();
    await expect(page.locator('#hb-f-esc')).toBeHidden();
    await expect(page.locator('#f-esc')).not.toBeChecked();

    // The parts you own, in the widest setup.
    await open(page, `#v=1&f=${FUNCTIONS.join(',')}&p=${OWNED.join(',')}&o=osoyoo,xt90,pd&l=de`);
    await page.locator('#own-summary').tap();
    for (const id of OWNED) {
      const bubble = page.locator(`#hb-p-${id}`);
      await mark(page, `p-${id}`).tap();
      await expect(bubble).toBeVisible();
      await expect(bubble).toContainText(role(id, 'de'));
      await expect(page.locator(`#p-${id}`)).toBeChecked();
      await expect(page.locator('#rmwarn')).toHaveCount(0);
      await onScreen(page, bubble);
      await mark(page, `p-${id}`).tap();
      await expect(bubble).toBeHidden();
    }
    // A tap elsewhere closes it; a tap on the label still changes the tick.
    await mark(page, 'p-sd').tap();
    await expect(page.locator('#hb-p-sd')).toBeVisible();
    await page.locator('#h-choose').tap();
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(0);
    await page.locator('label:has(#f-servo)').tap();
    await expect(page.locator('#f-servo')).not.toBeChecked();
    await expect(page.locator('#choose .bubble:visible')).toHaveCount(0);
    expect(seen).toEqual({ foreign: [], errors: [] });
  });

  test('the mark has a pointer cursor, and a pointerdown elsewhere closes the bubble without a click', async ({ page }) => {
    // iOS Safari sends a click to a document listener only for a target with cursor: pointer or a handler of its
    // own; it sends pointerdown for every tap.
    await open(page, '#v=1');
    await expect(mark(page, 'f-esc')).toHaveCSS('cursor', 'pointer');
    await mark(page, 'f-esc').tap();
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await page.locator('#h-choose').dispatchEvent('pointerdown', { bubbles: true, pointerType: 'touch' });
    await expect(page.locator('#hb-f-esc')).toBeHidden();
    // A pointerdown on the mark of the open bubble leaves it to the click that follows.
    await mark(page, 'f-esc').tap();
    await mark(page, 'f-esc').dispatchEvent('pointerdown', { bubbles: true, pointerType: 'touch' });
    await expect(page.locator('#hb-f-esc')).toBeVisible();
    await expect(page.locator('#f-esc')).not.toBeChecked();
  });
});
