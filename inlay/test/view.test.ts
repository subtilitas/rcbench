// The camera of the plan: fit, zoom, pan, pinch, the limits and the choice of an element by a press.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { rectangle } from '../src/geom.ts';
import { type Cam, camBox, clampedCam, fitCam, hit, panned, pinched, revealShift, toWorld, zoomRange, zoomedAt } from '../src/view.ts';

const near = (a: number, b: number, eps = 1e-9): void => assert.ok(Math.abs(a - b) <= eps, `${a} vs ${b}`);
const W = 360;
const H = 480;

test('the fit camera shows the whole content, centered', () => {
  const c = fitCam({ x0: 0, y0: 0, x1: 420, y1: 300 }, W, H);
  near(c.k, W / 420);
  near(c.cx, 210);
  near(c.cy, 150);
  const b = camBox(c, W, H);
  assert.ok(b.x0 <= 0 + 1e-9 && b.x1 >= 420 - 1e-9 && b.y0 <= 0 && b.y1 >= 300);
});

test('a zoom keeps the plan point under the finger', () => {
  const c = fitCam({ x0: 0, y0: 0, x1: 420, y1: 300 }, W, H);
  const range = zoomRange(c);
  const p0 = toWorld(c, 100, 200, W, H);
  const z = zoomedAt(c, 3, 100, 200, W, H, range);
  near(z.k, c.k * 3);
  const p1 = toWorld(z, 100, 200, W, H);
  near(p0[0], p1[0]);
  near(p0[1], p1[1]);
});

test('the zoom stays within 0.8 and 12 times the fit scale', () => {
  const c = fitCam({ x0: 0, y0: 0, x1: 420, y1: 300 }, W, H);
  const range = zoomRange(c);
  assert.equal(zoomedAt(c, 1000, 0, 0, W, H, range).k, c.k * 12);
  assert.equal(zoomedAt(c, 0.001, 0, 0, W, H, range).k, c.k * 0.8);
});

test('a pan moves the plan with the finger', () => {
  const c: Cam = { cx: 100, cy: 100, k: 2 };
  const p = panned(c, 20, -10);
  const before = toWorld(c, 50, 50, W, H);
  const after = toWorld(p, 70, 40, W, H);
  near(before[0], after[0]);
  near(before[1], after[1]);
});

test('a pinch zooms by the finger distance and follows the midpoint', () => {
  const c = fitCam({ x0: 0, y0: 0, x1: 420, y1: 300 }, W, H);
  const range = zoomRange(c);
  const a0 = [100, 200] as const;
  const b0 = [160, 200] as const;
  const a1 = [90, 210] as const;
  const b1 = [210, 210] as const;
  const z = pinched(c, a0, b0, a1, b1, W, H, range);
  near(z.k, c.k * 2);
  const under = toWorld(c, 130, 200, W, H);
  const now = toWorld(z, 150, 210, W, H);
  near(under[0], now[0]);
  near(under[1], now[1]);
  // Fingers on one point do not divide by zero.
  const same = pinched(c, [50, 50], [50, 50], [60, 60], [90, 90], W, H, range);
  near(same.k, c.k);
});

test('the camera cannot leave the content by more than half a screen', () => {
  const content = { x0: 0, y0: 0, x1: 420, y1: 300 };
  const c: Cam = { cx: 5000, cy: -5000, k: 1 };
  const k = clampedCam(c, content, W, H);
  near(k.cx, 420 + W / 2);
  near(k.cy, -H / 2);
});

test('a box is moved into the free rect, or centered when it is larger', () => {
  const rect = { x0: 0, y0: 0, x1: 300, y1: 200 };
  assert.deepEqual(revealShift({ x0: 50, y0: 50, x1: 100, y1: 100 }, rect, 10), { dx: 0, dy: 0 });
  assert.deepEqual(revealShift({ x0: 50, y0: 150, x1: 100, y1: 260 }, rect, 10), { dx: 0, dy: -70 });
  assert.deepEqual(revealShift({ x0: -30, y0: 50, x1: 20, y1: 100 }, rect, 10), { dx: 40, dy: 0 });
  assert.deepEqual(revealShift({ x0: -50, y0: 50, x1: 400, y1: 100 }, rect, 10), { dx: -25, dy: 0 });
});

const bench = { uid: 1, poly: rectangle(100, 60).map(([x, y]) => [x + 100, y + 100] as const) };
const small = { uid: 2, poly: rectangle(4, 4).map(([x, y]) => [x + 300, y + 100] as const) };

test('a point inside an outline chooses it, the topmost of overlapping ones', () => {
  assert.equal(hit([bench], [100, 100], 1, 22), 1);
  const over = { uid: 3, poly: rectangle(40, 40).map(([x, y]) => [x + 100, y + 100] as const) };
  assert.equal(hit([bench, over], [100, 100], 1, 22), 3);
  assert.equal(hit([over, bench], [100, 100], 1, 22), 1);
});

test('a point within the reach of an outline chooses it, a farther one does not', () => {
  // The bench's right edge is at x 150; 1px is 1mm here.
  assert.equal(hit([bench], [170, 100], 1, 22), 1);
  assert.equal(hit([bench], [175, 100], 1, 22), null);
  // At 0.5mm per pixel the same 22px reach is 11mm.
  assert.equal(hit([bench], [165, 100], 0.5, 22), null);
  assert.equal(hit([bench], [158, 100], 0.5, 22), 1);
});

test('an element smaller than 44px reaches farther than one of 44px', () => {
  // 4mm at 1mm per pixel: 22px + (44 - 4) / 2 = 42px of reach.
  assert.equal(hit([small], [302 + 40, 100], 1, 22), 2);
  assert.equal(hit([small], [302 + 45, 100], 1, 22), null);
  assert.equal(hit([bench], [150 + 22, 100], 1, 22), 1);
});

test('between two elements in reach the nearer one is chosen', () => {
  const a = { uid: 5, poly: rectangle(20, 20).map(([x, y]) => [x + 50, y + 50] as const) };
  const b = { uid: 6, poly: rectangle(20, 20).map(([x, y]) => [x + 100, y + 50] as const) };
  assert.equal(hit([a, b], [74, 50], 1, 22), 5);
  assert.equal(hit([a, b], [86, 50], 1, 22), 6);
});
