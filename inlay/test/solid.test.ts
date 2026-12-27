// The solid of a design: planar faces, a closed shell, the STEP file, the STL volume and the loop cleaner.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { checkLayout } from '../src/checks.ts';
import { area } from '../src/geom.ts';
import { type Pocket, buildSlab, cleanLoop, pocketArea, triangles } from '../src/solid.ts';
import { writeStep } from '../src/step.ts';
import { writeStl } from '../src/stl.ts';
import { parseStep, pocketOf } from './helpers.ts';

const W = 300, L = 210, H = 60;
const pockets: Pocket[] = [
  pocketOf('bench', 100, 70, 0, 36.8),
  pocketOf('angle185', 245, 60, 33, 21.3),
  pocketOf('balance_node', 230, 150, 90, 18.3),
  pocketOf('rsn9', 70, 171, 0, 30),
];
assert.deepEqual(checkLayout(W, L, pockets.map((p, i) => ({ uid: i, poly: p.poly })), 3), [], 'the layout of the test is valid');
const faces = buildSlab(W, L, H, pockets);
const slabVolume = W * L * H - pockets.reduce((s, p) => s + pocketArea(p) * p.depth, 0);

test('the STEP file holds one solid of planar faces', () => {
  const text = writeStep(faces, { name: 'inlay.step', time: '2026-01-01T00:00:00' });
  assert.match(text, /^ISO-10303-21;\nHEADER;/);
  assert.match(text, /END-ISO-10303-21;\n$/);
  const p = parseStep(text);
  assert.equal(p.counts.get('MANIFOLD_SOLID_BREP'), 1);
  assert.equal(p.counts.get('CLOSED_SHELL'), 1);
  assert.equal(p.counts.get('ADVANCED_FACE'), faces.length);
  assert.equal(p.counts.get('PLANE'), faces.length);
  assert.equal(p.counts.get('FACE_BOUND'), pockets.length);
  assert.equal(p.counts.get('FACE_OUTER_BOUND'), faces.length);
  assert.equal(p.counts.get('EDGE_CURVE'), p.edges);
  // Every face is planar: all its vertices lie in its plane.
  for (const f of p.faces) {
    const pl = p.planes.get(f.plane)!;
    assert.ok(Math.abs(Math.hypot(...pl.normal) - 1) < 1e-9);
    for (const loop of f.loops) {
      for (const v of loop) {
        const q = p.points.get(p.vertexPoint.get(v)!)!;
        const d = (q[0] - pl.origin[0]) * pl.normal[0] + (q[1] - pl.origin[1]) * pl.normal[1] + (q[2] - pl.origin[2]) * pl.normal[2];
        assert.ok(Math.abs(d) < 1e-6, `vertex off its plane by ${d}`);
      }
    }
  }
});

test('the shell is closed: every edge is used twice, once each way', () => {
  const p = parseStep(writeStep(faces, { name: 'x', time: 'x' }));
  const seen = new Map<string, number>();
  for (const d of p.directed) seen.set(d, (seen.get(d) ?? 0) + 1);
  for (const [d, n] of seen) {
    assert.equal(n, 1, `directed edge ${d} used ${n} times`);
    const [a, b] = d.split('>');
    assert.equal(seen.get(`${b}>${a}`), 1, `edge ${d} has no opposite`);
  }
  assert.equal(p.directed.length, 2 * p.edges);
  // Euler: V - E + F - (inner loops) = 2 for a solid without handles.
  assert.equal(p.vertices - p.edges + p.faces.length - pockets.length, 2);
});

test('every face of a pocket is a face of the solid with the outward normal', () => {
  for (const f of faces) {
    const loop = f.loops[0]!;
    // Newell's normal of the outer loop points along the face's normal.
    let nx = 0, ny = 0, nz = 0;
    for (let i = 0; i < loop.length; i++) {
      const a = loop[i]!, b = loop[(i + 1) % loop.length]!;
      nx += (a[1] - b[1]) * (a[2] + b[2]);
      ny += (a[2] - b[2]) * (a[0] + b[0]);
      nz += (a[0] - b[0]) * (a[1] + b[1]);
    }
    const dot = nx * f.normal[0] + ny * f.normal[1] + nz * f.normal[2];
    assert.ok(dot > 0, 'outer loop turns against the normal');
  }
});

/** The vertices of the STL file as 32-bit floats, per triangle. */
function readStl(bytes: Uint8Array): number[][] {
  const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const n = v.getUint32(80, true);
  assert.equal(bytes.length, 84 + 50 * n);
  const out: number[][] = [];
  for (let i = 0; i < n; i++) {
    const t: number[] = [];
    for (let k = 0; k < 9; k++) t.push(v.getFloat32(84 + 50 * i + 12 + 4 * k, true));
    out.push(t);
  }
  return out;
}

test('the STL is watertight and holds the slab volume less the pockets within 0.1%', () => {
  const tris = readStl(writeStl(faces, 'inlay'));
  const key = (t: number[], k: number): string => `${t[3 * k]},${t[3 * k + 1]},${t[3 * k + 2]}`;
  const edges = new Map<string, number>();
  let vol = 0;
  for (const t of tris) {
    for (let k = 0; k < 3; k++) {
      const e = `${key(t, k)}>${key(t, (k + 1) % 3)}`;
      edges.set(e, (edges.get(e) ?? 0) + 1);
    }
    const [ax, ay, az, bx, by, bz, cx, cy, cz] = t as [number, number, number, number, number, number, number, number, number];
    vol += (ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx)) / 6;
  }
  for (const [e, n] of edges) {
    assert.equal(n, 1, `edge used ${n} times`);
    const [a, b] = e.split('>');
    assert.equal(edges.get(`${b}>${a}`), 1, 'edge without an opposite');
  }
  assert.ok(Math.abs(vol - slabVolume) / slabVolume < 0.001, `volume ${vol} against ${slabVolume}`);
});

test('triangles cover each face once', () => {
  const tris = triangles(faces);
  const sum = tris.reduce((s, t) => s + Math.abs(area([[t.a[0], t.a[1]], [t.b[0], t.b[1]], [t.c[0], t.c[1]]])), 0);
  // The two horizontal views: the top (slab less the pocket mouths), the floors and the bottom.
  const mouths = pockets.reduce((s, p) => s + pocketArea(p), 0);
  assert.ok(Math.abs(sum - (W * L - mouths + mouths + W * L)) < 1e-3 * W * L);
});

test('a slab without pockets is a box of 6 faces and 12 triangles', () => {
  const f = buildSlab(100, 80, 40, []);
  assert.equal(f.length, 6);
  assert.equal(triangles(f).length, 12);
});

test('cleanLoop drops doubled and collinear points', () => {
  const c = cleanLoop([[0, 0], [1, 0], [2, 0], [2, 0], [2, 2], [0, 2]]);
  assert.deepEqual(c, [[0, 0], [2, 0], [2, 2], [0, 2]]);
});
