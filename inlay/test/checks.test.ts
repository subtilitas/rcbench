// The layout checks: the distance of two outlines, and the outside, overlap, wall and edge faults of a layout.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { checkLayout } from '../src/checks.ts';
import { distance, place, rectangle } from '../src/geom.ts';

const rect = (w: number, l: number, x: number, y: number, deg = 0) => place(rectangle(w, l), x, y, deg);

test('the distance of two rectangles is the gap between their edges', () => {
  assert.equal(distance(rect(10, 10, 5, 5), rect(10, 10, 25, 5)), 10);
  assert.equal(distance(rect(10, 10, 5, 5), rect(10, 10, 15, 5)), 0);
  assert.ok(Math.abs(distance(rect(10, 10, 5, 5), rect(10, 10, 25, 25)) - Math.hypot(10, 10)) < 1e-9);
});

test('a polygon inside another is at distance 0', () => {
  assert.equal(distance(rect(40, 40, 20, 20), rect(10, 10, 20, 20)), 0);
});

test('a turned rectangle: the corner reaches over', () => {
  const d = distance(rect(20, 20, 10, 10, 45), rect(10, 10, 30, 10));
  assert.ok(Math.abs(d - (25 - 10 - 10 * Math.SQRT2)) < 1e-3);
});

test('a distance beyond the limit is not searched', () => {
  assert.equal(distance(rect(10, 10, 5, 5), rect(10, 10, 500, 5), 3), Infinity);
});

const A = { uid: 1, poly: rect(40, 40, 30, 30) };

test('a layout inside the box with thick walls has no issue', () => {
  assert.deepEqual(checkLayout(200, 100, [A, { uid: 2, poly: rect(40, 40, 90, 30) }], 3), []);
});

test('an element outside the box is reported once', () => {
  const out = checkLayout(200, 100, [{ uid: 1, poly: rect(40, 40, 190, 30) }], 3);
  assert.deepEqual(out, [{ kind: 'outside', a: 1 }]);
});

test('two pockets that overlap, touch or hold each other are overlaps', () => {
  for (const x of [60, 50, 40]) assert.deepEqual(checkLayout(200, 100, [A, { uid: 2, poly: rect(40, 40, x, 30) }], 3).map((i) => i.kind), ['overlap']);
  assert.deepEqual(checkLayout(200, 100, [A, { uid: 2, poly: rect(10, 10, 30, 30) }], 3).map((i) => i.kind), ['overlap']);
});

test('a wall thinner than the minimum is reported with its width', () => {
  const out = checkLayout(200, 100, [A, { uid: 2, poly: rect(40, 40, 71.5, 30) }], 3);
  assert.equal(out.length, 1);
  assert.equal(out[0]?.kind, 'wall');
  assert.ok(Math.abs((out[0] as { mm: number }).mm - 1.5) < 1e-9);
});

test('a wall of exactly the minimum passes', () => {
  assert.deepEqual(checkLayout(200, 100, [A, { uid: 2, poly: rect(40, 40, 73, 30) }], 3), []);
});

test('the wall to the box edge is checked', () => {
  const out = checkLayout(200, 100, [{ uid: 1, poly: rect(40, 40, 22, 30) }], 3);
  assert.equal(out[0]?.kind, 'edge');
  assert.ok(Math.abs((out[0] as { mm: number }).mm - 2) < 1e-9);
});
