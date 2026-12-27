// The finger holes: where a ray leaves an outline, the default holes, and the union of an outline with its discs.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { CATALOGUE } from '../src/catalogue.ts';
import { FINGER, defaultAngles, disc, rayExit, unionConvex, withHoles } from '../src/fingers.ts';
import { type Poly, type Pt, area, inside, pointSegment, rectangle, segmentsCross } from '../src/geom.ts';
import { decode, defaultState, encode, fingerAngles, fingerCenters, newElem, outlineOf, setCount } from '../src/state.ts';

function rng(seed: number): () => number {
  let a = seed >>> 0;
  return () => {
    a = (a + 0x6d2b79f5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

const edgeDistance = (p: Pt, poly: Poly): number => Math.min(...poly.map((a, i) => pointSegment(p, a, poly[(i + 1) % poly.length] as Pt)));

/** No two edges cross each other's interior. */
function simple(poly: Poly): boolean {
  for (let i = 0; i < poly.length; i++) {
    for (let j = i + 2; j < poly.length; j++) {
      if (i === 0 && j === poly.length - 1) continue;
      if (segmentsCross(poly[i] as Pt, poly[(i + 1) % poly.length] as Pt, poly[j] as Pt, poly[(j + 1) % poly.length] as Pt)) return false;
    }
  }
  return true;
}

/** The union polygon holds exactly the points of either operand, away from the edges. */
function sameAsUnion(u: Poly, p: Poly, c: Poly, r: () => number, samples = 600, more: Poly[] = []): void {
  const all = [p, c, ...more];
  const xs = all.flat().map((q) => q[0]);
  const ys = all.flat().map((q) => q[1]);
  const x0 = Math.min(...xs), x1 = Math.max(...xs), y0 = Math.min(...ys), y1 = Math.max(...ys);
  for (let i = 0; i < samples; i++) {
    const q: Pt = [x0 + r() * (x1 - x0), y0 + r() * (y1 - y0)];
    if (edgeDistance(q, u) < 0.02 || all.some((o) => edgeDistance(q, o) < 0.02)) continue;
    assert.equal(inside(q, u), all.some((o) => inside(q, o)), `point ${q}`);
  }
}

test('a ray from the center leaves a rectangle at the middle of its side', () => {
  const rect = rectangle(60, 40);
  assert.deepEqual(rayExit(rect, 0), [30, 0]);
  assert.deepEqual(rayExit(rect, 90), [0, 20]);
  assert.deepEqual(rayExit(rect, 180), [-30, 0]);
  assert.deepEqual(rayExit(rect, 270), [0, -20]);
  assert.deepEqual(rayExit(rect, 45), [20, 20]);
});

test('the default holes sit at the middle of the long sides', () => {
  assert.deepEqual(defaultAngles(rectangle(60, 40)), [90, 270]);
  assert.deepEqual(defaultAngles(rectangle(40, 60)), [0, 180]);
  assert.deepEqual(defaultAngles(rectangle(40, 40)), [0, 180]);
  const round = newElem(1, 'circle');
  assert.deepEqual(fingerAngles(round), [0, 180]);
});

test('the union of a rectangle and a disc on its side is one polygon of the right area', () => {
  const rect = rectangle(60, 40);
  const u = unionConvex(rect, disc([0, 20], 10));
  assert.ok(area(u) > 0);
  assert.ok(simple(u));
  // The disc's half outside the rectangle, as a polygon of 48 sides: about pi r2 / 2.
  const half = area(u) - area(rect);
  assert.ok(Math.abs(half - (Math.PI * 100) / 2) < 3, `${half}`);
  sameAsUnion(u, rect, disc([0, 20], 10), rng(1));
});

test('a disc inside a concave notch joins both walls of it', () => {
  // An L shape; the disc at the inner corner.
  const l: Poly = [[0, 0], [60, 0], [60, 20], [20, 20], [20, 60], [0, 60]];
  const c = disc([20, 20], 12);
  const u = unionConvex(l, c);
  assert.ok(simple(u));
  sameAsUnion(u, l, c, rng(2));
  assert.ok(area(u) >= area(l) - 1e-6);
});

test('a disc that closes a narrow mouth leaves no island', () => {
  // A C shape whose mouth the disc covers: the enclosed void is filled.
  const cshape: Poly = [[0, 0], [60, 0], [60, 60], [0, 60], [0, 35], [40, 35], [40, 25], [0, 25]];
  const c = disc([0, 30], 12);
  const u = unionConvex(cshape, c);
  assert.ok(simple(u));
  assert.ok(area(u) > 0);
  assert.ok(inside([20, 30], u), 'the notch is part of the pocket');
});

test('two discs that touch each other and the outline give one polygon', () => {
  const rect = rectangle(60, 40);
  const u = withHoles(rect, [[0, 20], [8, 20]], 10);
  assert.ok(simple(u));
  assert.ok(area(u) > area(rect));
  sameAsUnion(u, rect, disc([0, 20], 5), rng(3), 600, [disc([8, 20], 5)]);
});

test('the union with a disc at a corner keeps the corner', () => {
  const rect = rectangle(60, 40);
  const u = unionConvex(rect, disc([30, 20], 8));
  assert.ok(simple(u));
  assert.ok(inside([29, 19], u) && inside([33, 23], u));
});

test('random outlines of the catalogue with random holes: one simple polygon of the union', () => {
  const r = rng(7);
  for (let k = 0; k < 120; k++) {
    const el = CATALOGUE.elements[Math.floor(r() * CATALOGUE.elements.length)]!;
    const poly = el.outline as Poly;
    const deg = r() * 360;
    const c = rayExit(poly, deg);
    const dia = 10 + r() * 30;
    const disc1 = disc(c, dia / 2);
    const u = unionConvex(poly, disc1);
    assert.ok(area(u) > 0, `${el.id} ${deg}`);
    assert.ok(area(u) >= area(poly) - 0.01, `${el.id} ${deg}`);
    assert.ok(simple(u), `${el.id} ${deg}: self-crossing`);
    sameAsUnion(u, poly, disc1, r, 200);
    // Every vertex of the outline and of the disc lies in the union or on its boundary.
    for (const q of [...poly, ...disc1]) assert.ok(inside(q, u) || edgeDistance(q, u) < 1e-3, `${el.id} ${deg}: ${q}`);
  }
});

test('two random holes on every catalogue outline', () => {
  const r = rng(11);
  for (const el of CATALOGUE.elements) {
    for (let k = 0; k < 12; k++) {
      const poly = el.outline as Poly;
      const a = r() * 360;
      const b = k % 3 === 0 ? a + 5 : r() * 360;
      const u = withHoles(poly, [rayExit(poly, a), rayExit(poly, b)], 10 + r() * 30);
      assert.ok(simple(u), `${el.id} ${a} ${b}`);
      assert.ok(area(u) >= area(poly) - 0.01);
    }
  }
});

test('an element with the default holes has two bumps and holes that turn with it', () => {
  const e = newElem(1, 'rect');
  e.w = 60; e.l = 40;
  const centers = fingerCenters(e);
  assert.equal(centers.length, 2);
  assert.deepEqual(centers, [[0, 20.5], [0, -20.5]]);
  const u = outlineOf(e);
  assert.ok(inside([0, 29], u) && inside([0, -29], u));
  assert.ok(!inside([0, 32], u));
  e.fc = 1;
  assert.equal(fingerCenters(e).length, 1);
  e.fc = 0;
  assert.equal(outlineOf(e).length, 4);
});

test('the hash keeps finger holes and an old link gets the defaults', () => {
  const old = decode('box=300,200,60&floor=3&wall=3&e=rect,100,100,0,,60,40,20;bench,200,100,0,,,,')!;
  for (const e of old.elems) assert.deepEqual([e.fc, e.fd, e.fa], [FINGER.count, FINGER.dia, [null, null]]);
  assert.ok(!encode(old).includes(',2,20'), 'the default holes are not written');
  const s = defaultState();
  setCount(s, 'rect', 2);
  s.elems[0]!.x = 80; s.elems[0]!.y = 80;
  Object.assign(s.elems[0]!, { fc: 1, fd: 15.5, fa: [45, null] });
  Object.assign(s.elems[1]!, { fc: 0 });
  const back = decode(encode(s))!;
  assert.deepEqual([back.elems[0]!.fc, back.elems[0]!.fd, back.elems[0]!.fa], [1, 15.5, [45, null]]);
  assert.deepEqual([back.elems[1]!.fc, back.elems[1]!.fd, back.elems[1]!.fa], [0, 20, [null, null]]);
});

test('the hash clamps the hole count and diameter', () => {
  const s = decode('box=300,200,60&e=rect,100,100,0,,60,40,20,7,99,,;rect,200,100,0,,60,40,20,-1,2,,')!;
  assert.deepEqual([s.elems[0]!.fc, s.elems[0]!.fd], [2, 40]);
  assert.deepEqual([s.elems[1]!.fc, s.elems[1]!.fd], [0, 10]);
});
