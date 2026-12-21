// Random arrangements of the catalogue's elements: whatever the layout, a
// layout without issues gives a closed STEP shell and a watertight STL of
// the right volume.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { KINDS, type State, decode, defaultState, newElem } from '../src/state.ts';
import { faces, layoutIssues, stepFile, stlFile, volume } from '../src/design.ts';
import { parseStep, readStlTriangles, stlProblems } from './helpers.ts';

/** A small deterministic generator (mulberry32). */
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

function randomDesign(seed: number): State {
  const r = rng(seed);
  const s = defaultState();
  s.w = 300 + Math.round(r() * 300);
  s.l = 200 + Math.round(r() * 200);
  s.h = 50 + Math.round(r() * 50);
  s.floor = 2 + Math.round(r() * 4);
  s.wall = 2 + Math.round(r() * 3);
  let uid = 1;
  for (let tries = 0; tries < 60 && s.elems.length < 10; tries++) {
    const e = newElem(uid, KINDS[Math.floor(r() * KINDS.length)] as string);
    e.x = Math.round(r() * s.w * 10) / 10;
    e.y = Math.round(r() * s.l * 10) / 10;
    e.rot = r() < 0.5 ? Math.floor(r() * 4) * 90 : Math.round(r() * 3600) / 10;
    if (e.kind === 'rect' || e.kind === 'circle') { e.w = 15 + Math.round(r() * 80); e.l = e.kind === 'circle' ? e.w : 15 + Math.round(r() * 80); e.h = 5 + Math.round(r() * 40); }
    if (r() < 0.3) e.depth = 5 + Math.round(r() * 30);
    s.elems.push(e);
    if (layoutIssues(s).length > 0) s.elems.pop(); else uid++;
  }
  return s;
}

/** The STEP shell is closed and the STL is watertight and holds the volume. */
function verify(s: State): void {
  assert.equal(layoutIssues(s).length, 0);
  const n = s.elems.length;
  const p = parseStep(stepFile(s, 'r.step', 't'));
  const seen = new Map<string, number>();
  for (const d of p.directed) seen.set(d, (seen.get(d) ?? 0) + 1);
  for (const [d, c] of seen) {
    const [a, b] = d.split('>');
    assert.equal(c, 1);
    assert.equal(seen.get(`${b}>${a}`), 1, `edge ${d} has no opposite`);
  }
  assert.equal(p.vertices - p.edges + p.faces.length - n, 2);
  const bytes = stlFile(s);
  const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const count = v.getUint32(80, true);
  assert.equal(bytes.length, 84 + 50 * count);
  const edges = new Map<string, number>();
  let vol = 0;
  const at = (i: number, k: number): number[] => [0, 1, 2].map((c) => v.getFloat32(84 + 50 * i + 12 + 12 * k + 4 * c, true));
  for (let i = 0; i < count; i++) {
    const [a, b, c] = [at(i, 0), at(i, 1), at(i, 2)] as [number[], number[], number[]];
    for (const [p0, p1] of [[a, b], [b, c], [c, a]] as const) {
      const key = `${p0.join(',')}>${p1.join(',')}`;
      edges.set(key, (edges.get(key) ?? 0) + 1);
    }
    vol += (a[0]! * (b[1]! * c[2]! - b[2]! * c[1]!) - a[1]! * (b[0]! * c[2]! - b[2]! * c[0]!) + a[2]! * (b[0]! * c[1]! - b[1]! * c[0]!)) / 6;
  }
  for (const [e, c] of edges) {
    const [a, b] = e.split('>');
    assert.equal(c, 1);
    assert.equal(edges.get(`${b}>${a}`), 1, 'STL edge without an opposite');
  }
  assert.ok(Math.abs(vol - volume(s)) / volume(s) < 0.001, `${vol} against ${volume(s)}`);
  assert.ok(faces(s).length >= 6);
  assert.deepEqual(stlProblems(readStlTriangles(bytes)), []);
}

for (let seed = 1; seed <= 40; seed++) {
  test(`random layout ${seed}: closed STEP shell, watertight STL, the volume`, () => {
    verify(randomDesign(seed));
  });
}

/** Rectangles on a 5mm grid with sizes that are multiples of 5mm: many share an x or a y, and their edges and corners line up. */
function gridDesign(seed: number): State {
  const r = rng(1000 + seed);
  const s = defaultState();
  s.w = 100 + 50 * Math.floor(r() * 5);
  s.l = 100 + 50 * Math.floor(r() * 5);
  s.h = 60;
  let uid = 1;
  for (let tries = 0; tries < 80 && s.elems.length < 12; tries++) {
    const e = newElem(uid, 'rect');
    e.w = 5 * (2 + Math.floor(r() * 6));
    e.l = 5 * (2 + Math.floor(r() * 6));
    e.h = 10;
    e.fc = 0;
    e.x = 5 * Math.floor((r() * s.w) / 5);
    e.y = 5 * Math.floor((r() * s.l) / 5);
    e.rot = r() < 0.5 ? 0 : 90;
    s.elems.push(e);
    if (layoutIssues(s).length > 0) s.elems.pop(); else uid++;
  }
  return s;
}

test('four aligned 20 x 20mm rectangles of a reported layout export', () => {
  const s = decode('box=300,300,60&floor=3&wall=3&e=rect,205,240,0,,20,20,10,0;rect,170,240,0,,20,20,10,0;rect,170,135,0,,20,20,10,0;rect,170,170,0,,20,20,10,0');
  assert.ok(s !== null);
  assert.equal(layoutIssues(s).length, 0);
  verify(s);
});

for (let seed = 1; seed <= 150; seed++) {
  test(`grid layout ${seed}: closed STEP shell, watertight STL, the volume`, () => {
    const s = gridDesign(seed);
    assert.ok(s.elems.length >= 2, 'the layout holds several rectangles');
    verify(s);
  });
}

/** Layouts of catalogue elements and shapes with 0 to 2 finger holes of random diameter and angle. */
function fingerDesign(seed: number): State {
  const r = rng(5000 + seed);
  const s = defaultState();
  s.w = 400 + Math.round(r() * 200);
  s.l = 300 + Math.round(r() * 200);
  s.h = 60 + Math.round(r() * 40);
  let uid = 1;
  for (let tries = 0; tries < 80 && s.elems.length < 10; tries++) {
    const e = newElem(uid, KINDS[Math.floor(r() * KINDS.length)] as string);
    e.x = Math.round(r() * s.w * 10) / 10;
    e.y = Math.round(r() * s.l * 10) / 10;
    e.rot = Math.round(r() * 3600) / 10;
    e.fc = Math.floor(r() * 3);
    e.fd = 10 + Math.round(r() * 30);
    e.fa = [r() < 0.5 ? null : Math.round(r() * 7200) / 10 - 360, r() < 0.5 ? null : Math.round(r() * 3600) / 10];
    if (e.kind === 'rect' || e.kind === 'circle') { e.w = 15 + Math.round(r() * 80); e.l = e.kind === 'circle' ? e.w : 15 + Math.round(r() * 80); e.h = 5 + Math.round(r() * 40); }
    s.elems.push(e);
    if (layoutIssues(s).length > 0) s.elems.pop(); else uid++;
  }
  return s;
}

for (let seed = 1; seed <= 60; seed++) {
  test(`finger holes ${seed}: closed STEP shell, watertight STL, the volume`, () => {
    const s = fingerDesign(seed);
    assert.ok(s.elems.length >= 2, 'the layout holds several elements');
    verify(s);
  });
}
