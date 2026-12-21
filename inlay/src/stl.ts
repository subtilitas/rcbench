// Binary STL of the inlay: 80 header bytes, a 32-bit triangle count, then
// per triangle a normal and 3 vertices as 32-bit floats and a 16-bit 0.

import { type Face, type V3, triangles } from './solid.ts';
import { FLAT } from './triangulate.ts';

/** The unit normal of a triangle, or null when it is flat (a doubled area of 1e-9mm2 or less). */
function unitNormal(a: V3, b: V3, c: V3): V3 | null {
  const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]] as const;
  const v = [c[0] - a[0], c[1] - a[1], c[2] - a[2]] as const;
  const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]] as const;
  const m = Math.hypot(n[0], n[1], n[2]);
  return m <= FLAT ? null : [n[0] / m, n[1] / m, n[2] / m];
}

/** The file holds no triangle without area and no normal of length 0. */
export function writeStl(faces: readonly Face[], title: string): Uint8Array {
  const tris = triangles(faces).flatMap((t) => {
    const n = unitNormal(t.a, t.b, t.c);
    return n === null ? [] : [{ ...t, n }];
  });
  const buf = new ArrayBuffer(84 + 50 * tris.length);
  const view = new DataView(buf);
  const head = new TextEncoder().encode(title.slice(0, 79));
  new Uint8Array(buf, 0, 80).set(head);
  view.setUint32(80, tris.length, true);
  let at = 84;
  for (const { a, b, c, n } of tris) {
    for (const k of [0, 1, 2]) view.setFloat32(at + 4 * k, n[k] as number, true);
    at += 12;
    for (const p of [a, b, c]) for (const k of [0, 1, 2]) { view.setFloat32(at, p[k] as number, true); at += 4; }
    view.setUint16(at, 0, true);
    at += 2;
  }
  return new Uint8Array(buf);
}
