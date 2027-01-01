// The page against the build of build.sh: it loads from its own folder and
// keeps nothing, every address of its list opens its own screen, ARM takes a
// 2s hold, STOP acts on the press, the texts follow the language, and the
// panel fits the window after a turn of the phone.  The mouse wheel moves the
// list under the pointer and no value, and the web page where no list is.
//
// The bench is read through sim_state(), the screen through sim_where(); a
// touch goes the way of a finger, through the canvas.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';

/** What the page exposes of the panel's code. */
type Panel = { _sim_state(): number; _sim_where(): number; UTF8ToString(at: number): string };

const ARMED = 1;
const STOPPED = 2;
const SUPPLY = 4;

/** The center of STOP and of the footer's hold, in panel pixels. */
const STOP = { x: 924, y: 32 };
const HOLD = { x: 512, y: 527 };

/** Errors of the page and requests, collected from its first load on. */
type Watched = { errors: string[]; requests: string[] };

function watch(page: Page): Watched {
  const seen: Watched = { errors: [], requests: [] };
  page.on('pageerror', (error) => seen.errors.push(String(error)));
  page.on('console', (message) => {
    if (message.type() === 'error' || message.type() === 'warning') seen.errors.push(message.text());
  });
  page.on('request', (request) => seen.requests.push(request.url()));
  return seen;
}

const state = (page: Page): Promise<number> =>
  page.evaluate(() => (window as unknown as { Module: Panel }).Module._sim_state());

const where = (page: Page): Promise<string> =>
  page.evaluate(() => {
    const panel = (window as unknown as { Module: Panel }).Module;
    return panel._sim_where ? panel.UTF8ToString(panel._sim_where()) : '';
  });

/** Opens an address and waits for its screen. */
async function open(page: Page, address: string, screen: string): Promise<void> {
  await page.goto(address);
  await expect.poll(() => where(page), { timeout: 30_000 }).toBe(screen);
}

/** A point of the panel in window pixels. */
async function at(page: Page, point: { x: number; y: number }): Promise<{ x: number; y: number }> {
  const box = await page.locator('#panel').boundingBox();
  if (box === null) throw new Error('the panel is not shown');
  return { x: box.x + (point.x * box.width) / 1024, y: box.y + (point.y * box.height) / 600 };
}

async function press(page: Page, point: { x: number; y: number }): Promise<void> {
  const to = await at(page, point);
  await page.mouse.move(to.x, to.y);
  await page.mouse.down();
}

async function hold(page: Page, point: { x: number; y: number }, ms: number): Promise<void> {
  await press(page, point);
  await page.waitForTimeout(ms);
  await page.mouse.up();
}

/** The canvas ends inside the window, and nothing scrolls sideways. */
async function expectFits(page: Page): Promise<void> {
  await expect
    .poll(async () => {
      const size = page.viewportSize();
      const box = await page.locator('#panel').boundingBox();
      if (size === null || box === null) return 'not shown';
      if (box.x < 0 || box.y < 0 || box.x + box.width > size.width || box.y + box.height > size.height) return 'outside';
      if (Math.abs(box.width / box.height - 1024 / 600) > 0.02) return 'out of shape';
      const over = await page.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth);
      return over > 0 ? 'scrolls sideways' : 'fits';
    })
    .toBe('fits');
}

/** The line that names the values as calculated is in the window, unscrolled. */
async function expectNote(page: Page): Promise<void> {
  await expect(page.locator('#example')).toBeInViewport({ ratio: 1 });
}

const TEXTS = {
  en: { title: 'Try RCbench in the browser', what: 'nothing can break', example: 'Example:', panel: 'Panel only:', screen: 'RUDDER' },
  de: { title: 'RCbench im Browser ausprobieren', what: 'Kaputtgehen kann nichts', example: 'Beispiel:', panel: 'Nur das Panel:', screen: 'RUDER' },
} as const;

async function expectTexts(page: Page, lang: 'en' | 'de'): Promise<void> {
  const t = TEXTS[lang];
  await expect(page).toHaveTitle(t.title);
  await expect(page.locator('html')).toHaveAttribute('lang', lang);
  await expect(page.locator('h1')).toHaveText(t.title);
  await expect(page.locator('#what')).toContainText(t.what);
  await expect(page.locator(`#lang-${lang}`)).toHaveAttribute('aria-pressed', 'true');
}

test('the page opens the example bench from its own folder, without an error, and keeps nothing', async ({ page, context }, info) => {
  const seen = watch(page);
  await open(page, './', 'menu');
  await expectTexts(page, info.project.name === 'phone' ? 'de' : 'en');
  await expect(page.locator('#mode-example')).toHaveAttribute('aria-pressed', 'true');
  await expect(page.locator('#example')).toContainText(info.project.name === 'phone' ? TEXTS.de.example : TEXTS.en.example);
  await expectFits(page);
  await expectNote(page);
  expect(seen.errors).toEqual([]);
  const folder = new URL('./', info.project.use.baseURL).href;
  expect(seen.requests.length).toBeGreaterThanOrEqual(3);
  expect(seen.requests.filter((url) => !url.startsWith(folder) && !url.startsWith('data:'))).toEqual([]);
  expect(await context.cookies()).toEqual([]);
  expect(await page.evaluate(async () => [localStorage.length, sessionStorage.length, (await indexedDB.databases()).length, (await caches.keys()).length])).toEqual([0, 0, 0, 0]);
});

test('every address of the list opens its own screen, by the link and by the address', async ({ page }) => {
  const seen = watch(page);
  await open(page, './#menu', 'menu');
  await page.locator('#screens').evaluate((e) => ((e as HTMLDetailsElement).open = true));
  const names = await page.locator('#list a').evaluateAll((links) => links.map((a) => (a.getAttribute('href') ?? '').slice(1)));
  expect(names.length).toBeGreaterThan(20);
  expect(new Set(names).size).toBe(names.length);
  const pictures = new Map<string, string>();
  for (const name of names) {
    await page.locator(`#list a[href="#${name}"]`).click();
    await expect.poll(() => where(page)).toBe(name);
    expect(new URL(page.url()).hash).toBe(`#${name}`);
    const picture = await page.locator('#panel').evaluate((c) => (c as HTMLCanvasElement).toDataURL());
    expect(pictures.get(picture), `${name} looks like another screen`).toBeUndefined();
    pictures.set(picture, name);
  }
  for (const [i, name] of names.entries()) {
    // The number makes it a load of the page and not a step within it.
    await open(page, `./?load=${i}#${name}`, name);
    expect(new URL(page.url()).hash).toBe(`#${name}`);
  }
  expect(seen.errors).toEqual([]);
});

test('an address that is none leads to the menu, whatever it holds', async ({ page }) => {
  const seen = watch(page);
  await open(page, './?lang=xx&mode=%3Cb%3E#servo/live?lang=de&x=<img src=x onerror=alert(1)>', 'menu');
  expect(new URL(page.url()).hash).toBe('#menu');
  // Longer than the 1MB stack of the panel's code.
  await page.evaluate(() => { location.hash = 'x'.repeat(1_500_000); });
  await expect.poll(() => new URL(page.url()).hash).toBe('#menu');
  await page.evaluate(() => { location.hash = 'servo/live'; });
  await expect.poll(() => where(page)).toBe('servo/live');
  expect(seen.errors).toEqual([]);
});

test('ARM takes a 2s hold, STOP acts on the press, and its own 2s hold resets it', async ({ page }) => {
  await open(page, './#servo/live', 'servo/live');
  await hold(page, HOLD, 1200);
  await page.waitForTimeout(500);
  expect(await state(page)).toBe(0);
  await hold(page, HOLD, 2600);
  await expect.poll(() => state(page)).toBe(ARMED | SUPPLY);
  await press(page, STOP);
  await expect.poll(() => state(page), { timeout: 1000 }).toBe(STOPPED);
  await page.mouse.up();
  await hold(page, HOLD, 2600);
  expect(await state(page)).toBe(STOPPED);
  await hold(page, STOP, 2600);
  await expect.poll(() => state(page)).toBe(0);
});

test('a window that loses the focus takes the finger off the hold', async ({ page }) => {
  await open(page, './#servo/live', 'servo/live');
  await press(page, HOLD);
  await page.waitForTimeout(500);
  await page.evaluate(() => { window.dispatchEvent(new Event('blur')); });
  await page.waitForTimeout(2500);
  expect(await state(page)).toBe(0);
  await page.mouse.up();
});

test('the other language is one click away and reaches the panel', async ({ page }) => {
  for (const lang of ['de', 'en', 'de'] as const) {
    if (lang === 'de' && page.url() === 'about:blank') await open(page, './?lang=en#menu', 'menu');
    await page.locator(`#lang-${lang}`).click();
    await expectTexts(page, lang);
    await expect(page.locator('#list')).toContainText(TEXTS[lang].screen);
    expect(new URL(page.url()).searchParams.get('lang')).toBe(lang);
  }
});

test('the panel alone is one click away, and the way back', async ({ page }) => {
  await open(page, './?lang=en#servo/live', 'servo/live');
  await page.locator('#mode-panel').click();
  await expect(page.locator('#example')).toContainText(TEXTS.en.panel);
  await expect.poll(() => where(page)).toBe('servo/live');
  expect(new URL(page.url()).searchParams.get('mode')).toBe('panel');
  await page.locator('#mode-example').click();
  await expect(page.locator('#example')).toContainText(TEXTS.en.example);
  expect(new URL(page.url()).searchParams.get('mode')).toBeNull();
});

test('the panel fits after a turn of the phone, both ways', async ({ page }) => {
  await page.setViewportSize({ width: 740, height: 360 });
  await open(page, './?lang=de#menu', 'menu');
  await expectFits(page);
  await expectNote(page);
  await page.setViewportSize({ width: 360, height: 740 });
  await expectFits(page);
  await expectNote(page);
  const box = await page.locator('#panel').boundingBox();
  expect(box?.width).toBeGreaterThan(330);
  for (const size of [{ width: 740, height: 360 }, { width: 320, height: 568 }, { width: 568, height: 320 }]) {
    await page.setViewportSize(size);
    await expectFits(page);
    await expectNote(page);
  }
});

test('the header says SIM and no watermark lies over the screen, in both modes', async ({ page }) => {
  for (const mode of ['', 'mode=panel&']) {
    await open(page, `./?${mode}lang=en#setup/about`, 'setup/about');
    // The white letters of the SIM chip, and the watermark's raster: lit pixels with none beside them.
    const seen = await page.locator('#panel').evaluate((c) => {
      const { data } = ((c as HTMLCanvasElement).getContext('2d') as CanvasRenderingContext2D).getImageData(0, 0, 1024, 600);
      const lit = (x: number, y: number): boolean => (data[(y * 1024 + x) * 4] ?? 0) > 200;
      let letters = 0;
      for (let y = 20; y < 44; y++) for (let x = 684; x < 720; x++) if (lit(x, y)) letters++;
      let raster = 0;
      for (let y = 61; y < 599; y++) {
        for (let x = 1; x < 1023; x++) {
          let around = 0;
          for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) if (lit(x + dx, y + dy)) around++;
          if (lit(x, y) && around === 1) raster++;
        }
      }
      return { letters, raster };
    });
    expect(seen.letters).toBeGreaterThan(50);
    expect(seen.raster).toBeLessThan(50);
  }
});

/** The panel's picture, or the part of it from `from` to `to`, as one string, once two frames have drawn. */
const picture = (page: Page, from = { x: 0, y: 0 }, to = { x: 1024, y: 600 }): Promise<string> =>
  page.locator('#panel').evaluate(
    async (c, [a, b]) => {
      for (let i = 0; i < 2; i++) await new Promise((done) => requestAnimationFrame(done));
      const { data } = ((c as HTMLCanvasElement).getContext('2d') as CanvasRenderingContext2D).getImageData(a.x, a.y, b.x - a.x, b.y - a.y);
      let hash = 2166136261;
      for (const byte of data) hash = Math.imul(hash ^ byte, 16777619);
      return String(hash >>> 0);
    },
    [from, to] as const,
  );

/** Turns the wheel over a point of the panel; true when the panel took the turn from the web page. */
async function wheel(page: Page, point: { x: number; y: number }, dy: number, mode = 0): Promise<boolean> {
  const to = await at(page, point);
  return page.locator('#panel').evaluate(
    (c, [x, y, deltaY, deltaMode]) =>
      !c.dispatchEvent(new WheelEvent('wheel', { clientX: x, clientY: y, deltaY, deltaMode, bubbles: true, cancelable: true })),
    [to.x, to.y, dy, mode] as const,
  );
}

/** OPTIONS in the footer, the middle of a list, and the voltage's slider. */
const OPTIONS = { x: 868, y: 527 };
const LIST = { x: 400, y: 250 };
const SLIDER = { x: 260, y: 380 };

test('the wheel moves the options of SUPPLY and back, in every unit, and holds at both ends', async ({ page }) => {
  await open(page, './#supply', 'supply');
  await hold(page, OPTIONS, 100);
  const list = await at(page, LIST);
  await page.mouse.move(list.x, list.y);
  const top = await picture(page);
  await page.mouse.wheel(0, 120);
  await expect.poll(() => picture(page)).not.toBe(top);
  await page.mouse.wheel(0, -120);
  await expect.poll(() => picture(page)).toBe(top);
  // 3 lines, then a page.
  for (const [dy, mode] of [[3, 1], [1, 2]] as const) {
    expect(await wheel(page, LIST, dy, mode)).toBe(true);
    expect(await picture(page)).not.toBe(top);
    expect(await wheel(page, LIST, -dy, mode)).toBe(true);
    expect(await picture(page)).toBe(top);
  }
  expect(await wheel(page, LIST, 5000)).toBe(true);
  const end = await picture(page);
  expect(await wheel(page, LIST, 5000)).toBe(true);
  expect(await picture(page)).toBe(end);
  expect(await wheel(page, LIST, -5000)).toBe(true);
  expect(await picture(page)).toBe(top);
  // A finger on the list holds it still.
  await press(page, LIST);
  const held = await picture(page);
  expect(await wheel(page, LIST, 120)).toBe(true);
  expect(await picture(page)).toBe(held);
  await page.mouse.up();
});

test('the wheel moves SETUP, FILES and the guide', async ({ page }) => {
  for (const name of ['setup/sd-card', 'setup/panel', 'setup/about', 'logs/files']) {
    await open(page, `./?load=${name.replace('/', '-')}#${name}`, name);
    await page.waitForTimeout(300);
    const before = await picture(page);
    expect(await wheel(page, LIST, 400), name).toBe(true);
    expect(await picture(page), name).not.toBe(before);
  }
  await open(page, './?load=guide#supply', 'supply');
  await hold(page, { x: 820, y: 32 }, 100);
  const first = await picture(page);
  expect(await wheel(page, LIST, 120)).toBe(true);
  expect(await picture(page)).not.toBe(first);
});

test('the wheel over the voltage slider and the horn changes no value', async ({ page }) => {
  const set = [{ x: 0, y: 310 }, { x: 640, y: 505 }] as const;
  await open(page, './#supply', 'supply');
  const before = await picture(page, ...set);
  for (const dy of [120, 120, -360]) {
    expect(await wheel(page, SLIDER, dy)).toBe(false);
    expect(await picture(page, ...set)).toBe(before);
  }
  // The same place takes a drag: the picture shows a value that moves.
  await press(page, SLIDER);
  await page.mouse.up();
  await expect.poll(() => picture(page, ...set)).not.toBe(before);
  await page.evaluate(() => { location.hash = 'servo/live'; });
  await expect.poll(() => where(page)).toBe('servo/live');
  await page.waitForTimeout(300);
  for (let x = 100; x < 1000; x += 100) expect(await wheel(page, { x, y: 250 }, 120)).toBe(false);
  expect(await state(page)).toBe(0);
});

test('where the panel has no list the wheel scrolls the web page', async ({ page }) => {
  for (const size of [{ width: 420, height: 480 }, { width: 800, height: 400 }]) {
    await page.setViewportSize(size);
    await open(page, `./?load=${size.width}#supply`, 'supply');
    await page.locator('#screens').evaluate((e) => ((e as HTMLDetailsElement).open = true));
    const scrolled = (): Promise<number> => page.locator('#side').evaluate((e) => e.scrollTop);
    const over = await at(page, SLIDER);
    await page.mouse.move(over.x, over.y);
    await page.mouse.wheel(0, 60);
    await expect.poll(scrolled).toBeGreaterThan(0);
    await page.mouse.wheel(0, -60);
    await expect.poll(scrolled).toBe(0);
    // Over a list the page stands still.
    await hold(page, OPTIONS, 100);
    const top = await picture(page);
    const list = await at(page, LIST);
    await page.mouse.move(list.x, list.y);
    await page.mouse.wheel(0, 60);
    await expect.poll(() => picture(page)).not.toBe(top);
    expect(await scrolled()).toBe(0);
  }
});

test('a line tells mouse users how to scroll, in both languages', async ({ page }) => {
  await open(page, './?lang=en#menu', 'menu');
  await expect(page.locator('#mouse')).toContainText('scroll a list with the wheel');
  await page.locator('#lang-de').click();
  await expect(page.locator('#mouse')).toContainText('mit dem Mausrad scrollen');
});

test('a simulation that does not load says so', async ({ page }) => {
  await page.route('**/sim.wasm', (route) => route.fulfill({ status: 404 }));
  await page.goto('./?lang=de');
  await expect(page.locator('#err')).toHaveText('Die Simulation ist nicht geladen. Lade die Seite neu.');
});
