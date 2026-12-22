// The inlay creator in the browser at 1280px in English: the box and the
// elements chosen, the elements dragged from the tray into the box, the
// property pane and its typed values, the checks that block the export, the
// STEP and STL downloads, and the design in the link.

import { expect, test } from '@playwright/test';
import type { Page } from '@playwright/test';
import { existsSync, readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

/** The center of a plan element on the screen. */
async function centerOf(page: Page, uid: number): Promise<{ x: number; y: number }> {
  const box = await page.locator(`#plan g.el[data-uid="${uid}"] polygon`).boundingBox();
  if (box === null) throw new Error(`element ${uid} is not drawn`);
  return { x: box.x + box.width / 2, y: box.y + box.height / 2 };
}

async function dragTo(page: Page, uid: number, to: { x: number; y: number }): Promise<void> {
  const from = await centerOf(page, uid);
  await page.mouse.move(from.x, from.y);
  await page.mouse.down();
  await page.mouse.move((from.x + to.x) / 2, (from.y + to.y) / 2, { steps: 4 });
  await page.mouse.move(to.x, to.y, { steps: 4 });
  await page.mouse.up();
}

/** Screen position of plan coordinates (mm from the box's lower-left corner). */
async function screenOf(page: Page, x: number, y: number): Promise<{ x: number; y: number }> {
  const r = await page.locator('#plan .boxrect').boundingBox();
  const w = Number(await page.locator('#plan .boxrect').getAttribute('width'));
  const l = Number(await page.locator('#plan .boxrect').getAttribute('height'));
  if (r === null) throw new Error('no box');
  return { x: r.x + (x / w) * r.width, y: r.y + r.height - (y / l) * r.height };
}

test.beforeEach(async ({ page }) => {
  await page.goto('./');
  await page.evaluate(() => localStorage.clear());
  await page.goto('./');
});

test('the flow: box, elements, arrange by drag and typed values, export', async ({ page }) => {
  await expect(page.locator('#title')).toHaveText('rcbench inlay creator');
  await expect(page.locator('#go')).toBeDisabled();
  await page.locator('#in-w').fill('320');
  await page.locator('#in-l').fill('220');
  await page.locator('#in-h').fill('70');
  const bench = page.locator('#catalogue li[data-kind="bench"]');
  await bench.locator('button[data-d="1"]').click();
  const node = page.locator('#catalogue li[data-kind="balance_node"]');
  await node.locator('button[data-d="1"]').click();
  await node.locator('button[data-d="1"]').click();
  await page.locator('#catalogue li[data-kind="rect"] button[data-d="1"]').click();
  await expect(page.locator('#go-note')).toHaveText('4 elements');
  await page.locator('#go').click();

  // All wait in the tray; the export is off with nothing in the box.
  await expect(page.locator('#plan g.el')).toHaveCount(4);
  await expect(page.locator('#plan g.el[data-in-box="false"]')).toHaveCount(4);
  await expect(page.locator('#export-step')).toBeDisabled();
  await expect(page.locator('#prop-none')).toBeVisible();

  // Drag the bench into the box.
  await dragTo(page, 1, await screenOf(page, 100, 90));
  await expect(page.locator('#plan g.el[data-uid="1"]')).toHaveAttribute('data-in-box', 'true');
  await expect(page.locator('#prop-body')).toBeVisible();
  const x = Number(await page.locator('#p-x').inputValue());
  const y = Number(await page.locator('#p-y').inputValue());
  expect(Math.abs(x - 100)).toBeLessThan(8);
  expect(Math.abs(y - 90)).toBeLessThan(8);
  await expect(page.locator('#export-step')).toBeEnabled();

  // Typed values move the element at once.
  await page.locator('#p-x').fill('120');
  await page.locator('#p-y').fill('100.5');
  await page.locator('#p-rot').fill('90');
  await expect(page.locator('#plan g.el[data-uid="1"]')).toHaveAttribute('data-in-box', 'true');
  expect(page.url()).toContain('e=bench,120,100.5,90');

  // A second element dragged onto the first: an overlap, export off.
  await dragTo(page, 2, await screenOf(page, 120, 100));
  await expect(page.locator('#issues li.issue[data-kind="overlap"]')).toHaveCount(1);
  await expect(page.locator('#export-step')).toBeDisabled();
  await expect(page.locator('#export-stl')).toBeDisabled();

  // Moved clear of it by keys: a wall thinner than 3mm first, then thick enough.
  await page.locator('#p-x').fill('250');
  await page.locator('#p-y').fill('100');
  await expect(page.locator('#issues li.issue')).toHaveCount(0);
  await page.locator('#plan g.el[data-uid="2"]').click();
  await page.keyboard.press('ArrowRight');
  await expect(page.locator('#p-x')).toHaveValue('251');
  await page.keyboard.press('Shift+ArrowUp');
  await expect(page.locator('#p-y')).toHaveValue('110');
  await page.keyboard.press('r');
  await expect(page.locator('#p-rot')).toHaveValue('90');

  // Past the box edge: outside.
  await page.locator('#p-x').fill('318');
  await expect(page.locator('#issues li.issue[data-kind="outside"]')).toHaveCount(1);
  await expect(page.locator('#export-step')).toBeDisabled();
  await page.locator('#p-x').fill('250');
  await expect(page.locator('#export-step')).toBeEnabled();

  // The depth: the device's height, then a shallower one, then the reset.
  await page.locator('#plan g.el[data-uid="1"]').click();
  await expect(page.locator('#p-depth')).toHaveValue('36.8');
  await page.locator('#p-depth').fill('12');
  await expect(page.locator('#depth-hint')).toContainText('stands 24.8mm out');
  await page.locator('#depth-reset').click();
  await expect(page.locator('#p-depth')).toHaveValue('36.8');

  // Export: STEP and STL with the box size in the name.
  const stepDl = page.waitForEvent('download');
  await page.locator('#export-step').click();
  const step = await stepDl;
  expect(step.suggestedFilename()).toBe('inlay-320x220x70.step');
  const stepText = readFileSync((await step.path()) as string, 'utf8');
  expect(stepText.startsWith('ISO-10303-21;')).toBe(true);
  expect(stepText.match(/MANIFOLD_SOLID_BREP/g)).toHaveLength(1);
  const stlDl = page.waitForEvent('download');
  await page.locator('#export-stl').click();
  const stl = await stlDl;
  expect(stl.suggestedFilename()).toBe('inlay-320x220x70.stl');
  const bytes = readFileSync((await stl.path()) as string);
  expect(bytes.length).toBe(84 + 50 * bytes.readUInt32LE(80));
  expect(bytes.readUInt32LE(80)).toBeGreaterThan(100);

  // The design is in the link: a new page with the hash shows it again.
  const link = page.url();
  await page.evaluate(() => localStorage.clear());
  await page.goto('about:blank');
  await page.goto(link);
  await expect(page.locator('#arrange')).toBeVisible();
  await expect(page.locator('#plan g.el[data-in-box="true"]')).toHaveCount(2);
  await page.locator('#plan g.el[data-uid="1"]').click();
  await expect(page.locator('#p-x')).toHaveValue('120');
  await expect(page.locator('#p-rot')).toHaveValue('90');
});

test('a wall thinner than the least is reported with its width', async ({ page }) => {
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=rect,50,100,0,,60,40,20;rect,112.5,100,0,,60,40,20&a=1');
  await expect(page.locator('#issues li.issue[data-kind="wall"]')).toContainText('1.5mm');
  await expect(page.locator('#export-step')).toBeDisabled();
  await page.locator('#back').click();
  await page.locator('#in-wall').fill('1.5');
  await page.locator('#go').click();
  await expect(page.locator('#issues li.issue')).toHaveCount(0);
  await expect(page.locator('#export-stl')).toBeEnabled();
});

test('free shapes take their size in the pane; the page switches to German', async ({ page }) => {
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=circle,100,100,0,,,,&a=1');
  await page.locator('#plan g.el').click();
  await expect(page.locator('#free-fields')).toBeVisible();
  await page.locator('#p-fw').fill('60');
  await page.locator('#p-fh').fill('30');
  await expect(page.locator('#p-depth')).toHaveValue('30');
  await page.locator('#export-stl').isEnabled();
  await page.locator('.lang button[data-lang="de"]').click();
  await expect(page.locator('#h-checks')).toHaveText('Prüfungen');
  await expect(page.locator('#export-step')).toHaveText('STEP');
  await page.locator('#remove').click();
  await expect(page.locator('#setup')).toBeVisible();
  await expect(page.locator('#go')).toHaveText('ANORDNEN');
});

test('no request leaves the page', async ({ page }) => {
  const outside: string[] = [];
  page.on('request', (r) => { if (!r.url().startsWith('http://localhost') && !r.url().startsWith('data:') && !r.url().startsWith('blob:')) outside.push(r.url()); });
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=bench,100,100,0,,,,&a=1');
  await page.locator('#export-step').click();
  expect(outside).toEqual([]);
});

// dist-single/index.html (npm run single): the whole page in one file, opened
// from the disk with no server.
const single = fileURLToPath(new URL('../dist-single/index.html', import.meta.url));
test('the single file works from the disk', async ({ page }) => {
  test.skip(!existsSync(single), 'run `npm run single` first');
  const requests: string[] = [];
  page.on('request', (r) => requests.push(r.url()));
  await page.goto(`file://${single}#box=300,200,60&floor=3&wall=3&e=bench,100,100,0,,,,&a=1`);
  await expect(page.locator('#plan g.el[data-in-box="true"]')).toHaveCount(1);
  const dl = page.waitForEvent('download');
  await page.locator('#export-stl').click();
  expect((await dl).suggestedFilename()).toBe('inlay-300x200x60.stl');
  expect(requests.filter((u) => !u.startsWith('file:') && !u.startsWith('blob:') && !u.startsWith('data:'))).toEqual([]);
});

test('an exporter error is shown in the Checks panel and the buttons stay usable', async ({ page }) => {
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(e.message));
  await page.goto('./#box=300,300,60&floor=3&wall=3&e=rect,205,240,0,,20,20,10,0;rect,170,240,0,,20,20,10,0;rect,170,135,0,,20,20,10,0;rect,170,170,0,,20,20,10,0&a=1');
  // The aligned layout of an earlier report exports.
  const dl = page.waitForEvent('download');
  await page.locator('#export-stl').click();
  expect((await dl).suggestedFilename()).toBe('inlay-300x300x60.stl');
  // A failure while writing is shown, not thrown.
  await page.evaluate(() => { URL.createObjectURL = () => { throw new Error('disk is full'); }; });
  await page.locator('#export-step').click();
  await expect(page.locator('#issues li.issue[data-kind="export"]')).toContainText('disk is full');
  await expect(page.locator('#export-step')).toBeEnabled();
  expect(errors).toEqual([]);
  // A change of the design clears the message.
  await page.locator('#plan g.el').first().click();
  await page.keyboard.press('ArrowRight');
  await expect(page.locator('#issues li.issue[data-kind="export"]')).toHaveCount(0);
});

test('finger holes: the defaults, a typed angle, count and diameter, the link and the files', async ({ page }) => {
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=rect,150,100,0,,60,40,20&a=1');
  await page.locator('#plan g.el').click();
  // A wide rectangle: holes on its long sides, 90 and 270 degrees, 20mm across.
  await expect(page.locator('#p-fc')).toHaveValue('2');
  await expect(page.locator('#p-fd')).toHaveValue('20');
  await expect(page.locator('#p-fa1')).toHaveValue('90');
  await expect(page.locator('#p-fa2')).toHaveValue('270');
  await expect(page.locator('#plan circle.hole')).toHaveCount(2);
  const [cx, cy] = [Number(await page.locator('#plan circle.hole').first().getAttribute('cx')), Number(await page.locator('#plan circle.hole').first().getAttribute('cy'))];
  expect(cx).toBeCloseTo(150, 1);
  expect(cy).toBeCloseTo(-120.5, 1);
  expect(page.url()).not.toContain(',2,20');
  // An angle typed in its box moves the hole to the right side; the link holds it.
  await page.locator('#p-fa1').fill('0');
  await expect(page.locator('#plan circle.hole').first()).toHaveAttribute('cx', '180.5');
  expect(page.url()).toContain('rect,150,100,0,,60,40,20,2,20,0,');
  await page.locator('#p-fd').fill('30');
  await expect(page.locator('#plan circle.hole').first()).toHaveAttribute('r', '15');
  await page.locator('#p-fc').fill('1');
  await expect(page.locator('#plan circle.hole')).toHaveCount(1);
  await expect(page.locator('#p-fa2')).toBeDisabled();
  const dl = page.waitForEvent('download');
  await page.locator('#export-stl').click();
  const bytes = readFileSync(((await (await dl).path()) as string));
  expect(bytes.readUInt32LE(80)).toBeGreaterThan(100);
  // A hole that reaches past the box's wall is flagged: the element at y 170, its hole up.
  await page.locator('#p-fc').fill('2');
  await page.locator('#p-fa1').fill('90');
  await page.locator('#p-fd').fill('20');
  await page.locator('#p-y').fill('170');
  await expect(page.locator('#issues li.issue[data-kind="outside"]')).toHaveCount(1);
  await expect(page.locator('#export-step')).toBeDisabled();
  await page.locator('#finger-reset').click();
  await expect(page.locator('#p-fa1')).toHaveValue('90');
  await page.locator('#p-fc').fill('0');
  await expect(page.locator('#issues li.issue')).toHaveCount(0);
  await expect(page.locator('#plan circle.hole')).toHaveCount(0);
  await expect(page.locator('#export-step')).toBeEnabled();
  // An old link without holes gets the default ones.
  await page.goto('./#box=300,200,60&floor=3&wall=3&e=rect,150,100,0,,60,40,20&a=1');
  await expect(page.locator('#plan circle.hole')).toHaveCount(2);
});

test('every pocket shows its number and whole name, the narrow XT60 display node box inside its footprint', async ({ page }) => {
  await page.goto('./#box=420,280,60&floor=3&wall=3&e=bench,110,90,0,,,,;display_node_xt60,250,80,0,,,,;angle185,345,60,0,,,,;balance_node,345,150,0,,,,;power_node,250,215,0,,,,;rsn9,90,225,0,,,,&a=1');
  const want = ['1 Bench with panel', '2 Display node box with XT60 seat', '3 Angle node, 1.85in', '4 Balance node box', '5 Power node, INA228 case', '6 rsn9 servo node with display'];
  const texts = page.locator('#plan g.el text.lbl');
  await expect(texts).toHaveCount(6);
  for (let i = 0; i < want.length; i++) {
    const t = page.locator(`#plan g.el[data-uid="${i + 1}"] text.lbl`);
    expect((await t.textContent())!.replace(/\s+/g, '')).toBe(want[i]!.replace(/\s+/g, ''));
    const tb = (await t.boundingBox())!;
    const pb = (await page.locator(`#plan g.el[data-uid="${i + 1}"] polygon`).boundingBox())!;
    expect(tb.x).toBeGreaterThanOrEqual(pb.x - 1);
    expect(tb.y).toBeGreaterThanOrEqual(pb.y - 1);
    expect(tb.x + tb.width).toBeLessThanOrEqual(pb.x + pb.width + 1);
    expect(tb.y + tb.height).toBeLessThanOrEqual(pb.y + pb.height + 1);
  }
});

test('an element that left the catalogue is named once and the stored design stays until a change', async ({ page }) => {
  const stored = 'box=300,200,60&floor=3&wall=3&e=bench,,,0,,,,;c6147,,,0,,,,';
  await page.evaluate((v) => localStorage.setItem('rcbench-inlay', v), stored);
  await page.goto('./#');
  await page.reload();
  const note = page.locator('#gone');
  await expect(note).toHaveText('1 element is no longer in the catalogue and was left out: C6-1.47 node');
  await page.locator('.lang button[data-lang="de"]').click();
  await expect(note).toHaveText('1 Element ist nicht mehr im Katalog und wurde weggelassen: C6-1.47-Node');
  expect(await page.evaluate(() => localStorage.getItem('rcbench-inlay'))).toBe(stored);
  await page.locator('#catalogue li button[data-d="1"]').first().click();
  await expect(note).toBeHidden();
  expect(await page.evaluate(() => localStorage.getItem('rcbench-inlay'))).not.toContain('c6147');
});
