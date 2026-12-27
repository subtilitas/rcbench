// The triangulation of an outline with holes: the number and the area of the triangles.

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

/** Directed edges of triangles that no triangle uses the other way round: the polygon's boundary. */
function openEdges(tris: readonly (readonly [Pt, Pt, Pt])[]): string[] {
  const seen = new Set<string>();
  for (const t of tris) for (let k = 0; k < 3; k++) seen.add(`${t[k]!.join(',')}>${t[(k + 1) % 3]!.join(',')}`);
  return [...seen].filter((e) => { const [a, b] = e.split('>'); return !seen.has(`${b}>${a}`); });
}

test('points on the line of their neighbours leave no triangle without area and no gap', () => {
  // Every other point of a diagonal run lies on one line, as on a raster outline's slope.
  const stair: Pt[] = [[0, 0], [10, 0], [10, 10], [9, 10], [8.5, 9.5], [8, 9.5], [7.5, 9], [7, 9], [6.5, 8.5], [6, 8.5], [5.5, 8], [0, 8]];
  const t = triangulate(stair);
  assert.ok(Math.abs(trianglesArea(t) - area(stair)) < 1e-9);
  for (const [a, b, c] of t) assert.ok(Math.abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) > 1e-9);
  assert.equal(openEdges(t).length, stair.length, 'the boundary is the polygon');
});
