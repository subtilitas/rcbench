// The inlay creator on a phone with real touch input (DevTools protocol
// touch events and the touchscreen): the setup with its large steppers, the
// chips that put elements in the box, the rule "a tap chooses, a drag moves
// the chosen one", pinch and button zoom, the bottom sheet, the status in the
// top bar, and the STEP and STL downloads.  The projects of playwright.config.ts
// run it at 360, 390 and 412px wide in English and German, and in landscape.

import { expect, test } from '@playwright/test';
import type { CDPSession, Page } from '@playwright/test';

interface Pt { x: number; y: number }

async function center(page: Page, selector: string): Promise<Pt> {
  const box = await page.locator(selector).boundingBox();
  if (box === null) throw new Error(`${selector} is not drawn`);
  return { x: box.x + box.width / 2, y: box.y + box.height / 2 };
}

/** A point of the plan that neither the sheet nor the zoom buttons cover. */
async function freePoint(page: Page): Promise<Pt> {
  const b = (await page.locator('#plan').boundingBox())!;
  const sheet = await page.locator('#props').boundingBox();
  let right = b.x + b.width;
  let bottom = b.y + b.height;
  if (sheet !== null) {
    if (sheet.width >= page.viewportSize()!.width - 1) bottom = Math.min(bottom, sheet.y);
    else right = Math.min(right, sheet.x);
  }
  return { x: b.x + (right - b.x) * 0.58, y: b.y + (bottom - b.y) * 0.4 };
}

const elCenter = (page: Page, uid: number): Promise<Pt> => center(page, `#plan g.el[data-uid="${uid}"] polygon`);

/** The design of the link: one `kind,x,y,...` text per element. */
const designOf = (page: Page): string => new URL(page.url()).hash;

async function touches(cdp: CDPSession, type: 'touchStart' | 'touchMove' | 'touchEnd', points: Pt[]): Promise<void> {
  await cdp.send('Input.dispatchTouchEvent', { type, touchPoints: points.map((p, id) => ({ x: p.x, y: p.y, id })) });
}

/** One finger from `from` to `to`. */
async function swipe(cdp: CDPSession, from: Pt, to: Pt): Promise<void> {
  await touches(cdp, 'touchStart', [from]);
  for (let i = 1; i <= 8; i++) await touches(cdp, 'touchMove', [{ x: from.x + ((to.x - from.x) * i) / 8, y: from.y + ((to.y - from.y) * i) / 8 }]);
  await touches(cdp, 'touchEnd', []);
}

/** Two fingers around `c`, apart by `from` and then by `to` px. */
async function pinch(cdp: CDPSession, c: Pt, from: number, to: number): Promise<void> {
  const pair = (d: number): Pt[] => [{ x: c.x - d / 2, y: c.y }, { x: c.x + d / 2, y: c.y }];
  await touches(cdp, 'touchStart', pair(from));
  for (let i = 1; i <= 8; i++) await touches(cdp, 'touchMove', pair(from + ((to - from) * i) / 8));
  await touches(cdp, 'touchEnd', []);
}

const viewBoxWidth = async (page: Page): Promise<number> => Number((await page.locator('#plan').getAttribute('viewBox'))?.split(' ')[2]);
const inputValue = async (page: Page, id: string): Promise<number> => Number(await page.locator(id).inputValue());

/** The rectangles do not share an area. */
const apart = (a: { x: number; y: number; width: number; height: number }, b: { x: number; y: number; width: number; height: number }): boolean =>
  a.x + a.width <= b.x + 0.5 || b.x + b.width <= a.x + 0.5 || a.y + a.height <= b.y + 0.5 || b.y + b.height <= a.y + 0.5;

test.beforeEach(async ({ page }) => {
  await page.goto('./');
  await page.evaluate(() => localStorage.clear());
  await page.goto('./');
});

test('on a phone: setup, chips, tap and drag, zoom, sheet, checks, export', async ({ page }, info) => {
  const de = info.project.name.endsWith('-de') || info.project.name === 'pixel-small';
  const cdp = await page.context().newCDPSession(page);
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(e.message));
  await expect(page.locator('#title')).toBeVisible();
  expect(await page.evaluate(() => document.documentElement.lang)).toBe(de ? 'de' : 'en');
  const noSideScroll = (): Promise<boolean> => page.evaluate(() => document.documentElement.scrollWidth <= window.innerWidth);
  expect(await noSideScroll()).toBe(true);

  // Setup: steppers of 48px and more change the box; a held button repeats.
  const widthStep = page.locator('.stp[data-for="in-w"][data-d="10"]');
  const stepBox = (await widthStep.boundingBox())!;
  expect(stepBox.width).toBeGreaterThanOrEqual(44);
  expect(stepBox.height).toBeGreaterThanOrEqual(44);
  await widthStep.tap();
  await expect(page.locator('#in-w')).toHaveValue('310');
  await page.locator('.stp[data-for="in-wall"][data-d="-0.5"]').tap();
  await expect(page.locator('#in-wall')).toHaveValue('2.5');
  await page.locator('.stp[data-for="in-wall"][data-d="0.5"]').tap();
  const hold = await center(page, '.stp[data-for="in-l"][data-d="10"]');
  await touches(cdp, 'touchStart', [hold]);
  await page.waitForTimeout(1300);
  await touches(cdp, 'touchEnd', []);
  expect(await inputValue(page, '#in-l')).toBeGreaterThanOrEqual(240);
  await page.locator('#in-l').fill('220');
  await page.locator('#in-h').fill('70');
  expect(await noSideScroll()).toBe(true);
  for (const [kind, n] of [['bench', 1], ['balance_sensor', 2], ['rect', 1]] as const) {
    const plus = page.locator(`#catalogue li[data-kind="${kind}"] button[data-d="1"]`);
    for (let i = 0; i < n; i++) await plus.tap();
  }
  await expect(page.locator('#go-note')).toHaveText(de ? '4 Elemente' : '4 elements');
  // The ARRANGE button stays in view while the list is scrolled.
  const go = page.locator('#go');
  const gobox = (await go.boundingBox())!;
  expect(gobox.y + gobox.height).toBeLessThanOrEqual(page.viewportSize()!.height);
  await go.tap();

  // Arrange: the whole screen is the plan, the chips and the bar.
  await expect(page.locator('#arrange')).toBeVisible();
  await expect(page.locator('#chips button')).toHaveCount(4);
  const vp = page.viewportSize()!;
  for (const sel of ['#export-step', '#export-stl', '#status', '#chips button', '#zoom-in', '#zoom-out', '#zoom-fit']) {
    const b = (await page.locator(sel).first().boundingBox())!;
    expect(b.height, sel).toBeGreaterThanOrEqual(44);
    expect(b.y + b.height, sel).toBeLessThanOrEqual(vp.height);
  }
  expect(await page.evaluate(() => window.scrollY)).toBe(0);
  const planBox = (await page.locator('#plan').boundingBox())!;
  expect(planBox.width).toBeGreaterThan(vp.width * (vp.width > vp.height ? 0.9 : 0.9));
  if (vp.height > vp.width) expect(planBox.height).toBeGreaterThan(vp.height * 0.4);
  await expect(page.locator('#status')).toHaveAttribute('data-state', 'empty');
  await expect(page.locator('#export-step')).toBeDisabled();
  expect(await noSideScroll()).toBe(true);

  // A chip puts its element at a free place and chooses it; the sheet opens
  // without covering it.
  await page.locator('#chips button').first().tap();
  await expect(page.locator('#plan g.el[data-in-box="true"]')).toHaveCount(1);
  await expect(page.locator('#props')).toBeVisible();
  await expect(page.locator('#chips button')).toHaveCount(3);
  await expect(page.locator('#status')).toHaveAttribute('data-state', 'ok');
  await expect(page.locator('#export-step')).toBeEnabled();
  expect(Math.abs((await inputValue(page, '#p-x')) - 155)).toBeLessThan(10);
  expect(Math.abs((await inputValue(page, '#p-y')) - 110)).toBeLessThan(10);
  const sheet = (await page.locator('#props').boundingBox())!;
  if (vp.height > vp.width) expect(sheet.height).toBeLessThan(vp.height * 0.55);
  await expect.poll(async () => apart((await page.locator('#plan g.el[data-uid="1"] polygon').boundingBox())!, (await page.locator('#props').boundingBox())!)).toBe(true);
  for (const sel of ['#p-x', '#p-y', '#p-rot', '#p-depth']) {
    const fs = await page.locator(sel).evaluate((el) => getComputedStyle(el).fontSize);
    expect(Number.parseFloat(fs), sel).toBeGreaterThanOrEqual(16);
    expect(await page.locator(sel).getAttribute('inputmode'), sel).toBe('decimal');
  }

  // The second chip lands clear of the first, whatever the sheet covers.
  await page.locator('#chips button').first().tap();
  await expect(page.locator('#plan g.el[data-in-box="true"]')).toHaveCount(2);
  await expect(page.locator('#status')).toHaveAttribute('data-state', 'ok');
  await expect(page.locator('#issues li.issue')).toHaveCount(0);
  // uid 2 is chosen now; choose 1 again by a tap on it.
  await page.touchscreen.tap((await elCenter(page, 1)).x, (await elCenter(page, 1)).y);
  await expect(page.locator('#prop-name')).toContainText('1 ');

  // A slide that starts on an element that is not chosen does not move it.
  const before = designOf(page);
  const two = await elCenter(page, 2);
  await swipe(cdp, two, { x: two.x - 30, y: two.y + 20 });
  expect(designOf(page)).toBe(before);
  await expect(page.locator('#prop-name')).toContainText('1 ');

  // A tap chooses it, and then a drag moves it.
  const moved = await elCenter(page, 2);
  await page.touchscreen.tap(moved.x, moved.y);
  await expect(page.locator('#prop-name')).toContainText('2 ');
  const x0 = await inputValue(page, '#p-x');
  const y0 = await inputValue(page, '#p-y');
  const at = await elCenter(page, 2);
  await swipe(cdp, at, { x: at.x + 40, y: at.y - 25 });
  const x1 = await inputValue(page, '#p-x');
  const y1 = await inputValue(page, '#p-y');
  expect(x1).toBeGreaterThan(x0 + 5);
  expect(y1).toBeGreaterThan(y0 + 2);
  expect(await page.evaluate(() => window.scrollY)).toBe(0);

  // Typed values and steppers.
  await page.locator('#p-x').fill('200');
  await page.locator('#p-y').fill('100');
  await page.locator('.stp[data-for="p-x"][data-d="1"]').tap();
  await expect(page.locator('#p-x')).toHaveValue('201');
  await page.locator('.stp[data-for="p-y"][data-d="-1"]').tap();
  await expect(page.locator('#p-y')).toHaveValue('99');
  await page.locator('#p-rot').fill('30');
  await page.locator('#turn-r').tap();
  await expect(page.locator('#p-rot')).toHaveValue('120');
  await page.locator('#turn-l').tap();
  await page.locator('#turn-l').tap();
  await expect(page.locator('#p-rot')).toHaveValue('300');
  expect(designOf(page)).toContain('e=bench');

  // Finger holes: the fold is shut on a phone; open, an angle is typed in its box.
  await expect(page.locator('#finger-box')).not.toHaveAttribute('open', '');
  await page.locator('#l-finger').tap();
  await expect(page.locator('#p-fa1')).toBeVisible();
  await expect(page.locator('#p-fc')).toHaveValue('2');
  await page.locator('#p-fa1').fill('45');
  expect(designOf(page)).toContain(',2,20,45,');
  await expect(page.locator('#plan circle.hole')).toHaveCount(4);
  await page.locator('#l-finger').tap();

  // Zoom: buttons and a pinch; the plan scale follows; fit returns.
  const wide = await viewBoxWidth(page);
  await page.locator('#zoom-in').tap();
  const zoomed = await viewBoxWidth(page);
  expect(zoomed).toBeLessThan(wide * 0.8);
  await pinch(cdp, await freePoint(page), 60, 160);
  const pinched = await viewBoxWidth(page);
  expect(pinched).toBeLessThan(zoomed * 0.6);
  await pinch(cdp, await freePoint(page), 160, 60);
  expect(await viewBoxWidth(page)).toBeGreaterThan(pinched * 1.5);
  await page.locator('#zoom-fit').tap();
  expect(await viewBoxWidth(page)).toBeCloseTo(wide, 0);
  // Zoomed in, an empty slide pans and moves no element.
  await page.locator('#zoom-in').tap();
  await page.locator('#zoom-in').tap();
  const panFrom = await viewBoxOrigin(page);
  const designBefore = designOf(page);
  const planAt = await freePoint(page);
  await swipe(cdp, { x: planAt.x - 20, y: planAt.y + 20 }, { x: planAt.x + 40, y: planAt.y + 50 });
  expect(await viewBoxOrigin(page)).not.toEqual(panFrom);
  expect(designOf(page)).toBe(designBefore);
  await page.locator('#zoom-fit').tap();

  // The status names a problem and opens the list; the export is off.
  await page.locator('#p-x').fill('155');
  await page.locator('#p-y').fill('110');
  await expect(page.locator('#status')).toHaveAttribute('data-state', 'bad');
  await expect(page.locator('#export-step')).toBeDisabled();
  await page.locator('#status').tap();
  await expect(page.locator('#checks')).toBeVisible();
  await expect(page.locator('#issues li.issue').first()).toBeVisible();
  await page.locator('#status').tap();
  await expect(page.locator('#checks')).toBeHidden();
  await page.locator('#p-rot').fill('90');
  await page.locator('#p-x').fill('275');
  await expect(page.locator('#status')).toHaveAttribute('data-state', 'ok');

  // The sheet closes; a tap on empty plan chooses nothing; the element goes back to the chips.
  await page.locator('#sheet-close').tap();
  await expect(page.locator('#props')).toBeHidden();
  await page.touchscreen.tap(planBox.x + 8, planBox.y + planBox.height - 8);
  await expect(page.locator('#props')).toBeHidden();

  // Export by touch.
  const stepDl = page.waitForEvent('download');
  await page.locator('#export-step').tap();
  expect((await stepDl).suggestedFilename()).toBe('inlay-310x220x70.step');
  const stlDl = page.waitForEvent('download');
  await page.locator('#export-stl').tap();
  expect((await stlDl).suggestedFilename()).toBe('inlay-310x220x70.stl');
  expect(await noSideScroll()).toBe(true);
  expect(errors).toEqual([]);
});

async function viewBoxOrigin(page: Page): Promise<string> {
  return ((await page.locator('#plan').getAttribute('viewBox')) ?? '').split(' ').slice(0, 2).join(' ');
}

test('a small element is chosen by a tap within 22px of it, and one far away is not', async ({ page }) => {
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=rect,150,100,0,,10,10,10&a=1');
  const c = await elCenter(page, 1);
  const r = (await page.locator('#plan g.el polygon').boundingBox())!;
  await page.touchscreen.tap(c.x + r.width / 2 + 18, c.y);
  await expect(page.locator('#prop-name')).toContainText('1 ');
  await page.locator('#sheet-close').tap();
  await page.touchscreen.tap(c.x + r.width / 2 + 60, c.y);
  await expect(page.locator('#props')).toBeHidden();
});

test('the sheet lets the selection show on a zoomed plan', async ({ page }) => {
  await page.goto('./#box=420,300,60&floor=3&wall=3&e=rect,60,40,0,,30,20,10;rect,360,260,0,,30,20,10&a=1');
  const cdp = await page.context().newCDPSession(page);
  await page.locator('#zoom-in').tap();
  await page.locator('#zoom-in').tap();
  // Pan until the lower-left element is near the bottom of the plan, where the sheet will lie.
  const pb = (await page.locator('#plan').boundingBox())!;
  const want = { x: pb.x + pb.width / 2, y: pb.y + pb.height - 30 };
  for (let i = 0; i < 4; i++) {
    const at = await elCenter(page, 1);
    const dx = Math.max(-pb.width * 0.4, Math.min(pb.width * 0.4, want.x - at.x));
    const dy = Math.max(-pb.height * 0.4, Math.min(pb.height * 0.4, want.y - at.y));
    const from = { x: pb.x + pb.width / 2 - dx / 2 + 40, y: pb.y + pb.height / 2 - dy / 2 };
    await swipe(cdp, from, { x: from.x + dx, y: from.y + dy });
  }
  const now = await elCenter(page, 1);
  await page.touchscreen.tap(now.x, now.y);
  await expect(page.locator('#props')).toBeVisible();
  // The sheet slides in: compare the settled rectangles.
  await expect.poll(async () => apart((await page.locator('#plan g.el[data-uid="1"] polygon').boundingBox())!, (await page.locator('#props').boundingBox())!)).toBe(true);
  const el = (await page.locator('#plan g.el[data-uid="1"] polygon').boundingBox())!;
  expect(el.x).toBeGreaterThanOrEqual(pb.x - 1);
  expect(el.y).toBeGreaterThanOrEqual(pb.y - 1);
});

test('a narrow pocket shows its name on the phone plan, not only its number', async ({ page }) => {
  await page.goto('./#box=420,280,60&floor=3&wall=3&e=bench,110,90,0,,,,;display_node_xt60,250,80,0,,,,;angle185,345,60,0,,,,&a=1');
  const t = page.locator('#plan g.el[data-uid="2"] text.lbl');
  const text = ((await t.textContent()) ?? '').replace(/\s+/g, '');
  expect(text).toMatch(/^2(Display|Anzeigemodul)/);
  expect(text).toContain('XT60');
  expect(text.length).toBeGreaterThan(12);
  // The type is at least 8px on the screen.
  const px = await t.evaluate((el) => el.getBoundingClientRect().height / Math.max(1, el.querySelectorAll('tspan').length));
  expect(px).toBeGreaterThanOrEqual(8);
});
