import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { type Pt, area, circle, rectangle } from '../src/geom.ts';
import { triangulate, trianglesArea } from '../src/triangulate.ts';

const ccw = (p: readonly Pt[]): Pt[] => [...p];
const cw = (p: readonly Pt[]): Pt[] => [...p].reverse();
const move = (p: readonly Pt[], dx: number, dy: number): Pt[] => p.map(([x, y]) => [x + dx, y + dy] as const);

test('a square gives 2 triangles', () => {
  const t = triangulate(ccw(rectangle(10, 10)));
  assert.equal(t.length, 2);
  assert.equal(trianglesArea(t), 100);
});

test('a concave polygon is cut into n - 2 triangles of its area', () => {
  const l: Pt[] = [[0, 0], [10, 0], [10, 4], [4, 4], [4, 10], [0, 10]];
  const t = triangulate(l);
  assert.equal(t.length, 4);
  assert.ok(Math.abs(trianglesArea(t) - area(l)) < 1e-9);
});

test('a rectangle with 3 holes keeps the holes empty', () => {
  const outer = move(rectangle(300, 200), 150, 100);
  const holes = [cw(move(circle(30, 40), 60, 100)), cw(move(rectangle(50, 40), 150, 60)), cw(move(circle(20, 24), 240, 130))];
  const t = triangulate(outer, holes);
  const want = area(outer) + holes.reduce((s, h) => s + area(h), 0);
  assert.ok(Math.abs(trianglesArea(t) - want) < 1e-6, `${trianglesArea(t)} against ${want}`);
  for (const [a, b, c] of t) assert.ok(area([a, b, c]) > 0);
});

test('many holes in a row triangulate', () => {
  const outer = move(rectangle(500, 100), 250, 50);
  const holes = Array.from({ length: 8 }, (_, i) => cw(move(circle(18, 16), 40 + i * 60, 50)));
  const t = triangulate(outer, holes);
  const want = area(outer) + holes.reduce((s, h) => s + area(h), 0);
  assert.ok(Math.abs(trianglesArea(t) - want) < 1e-6);
});
