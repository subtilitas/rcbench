// The inlay as a solid with planar faces: a slab, and in its top face one
// straight-walled blind pocket for each placed element.  Both writers read
// this list of faces, so the STEP and STL files hold the same solid.

import { type Poly, type Pt, area, snap } from './geom.ts';
import { triangulate } from './triangulate.ts';

/** A point or a direction in space: x, y and z in mm. */
export type V3 = readonly [number, number, number];

/** A planar face: an outer loop that runs counter-clockwise seen from outside, then the inner loops clockwise. */
export interface Face {
  normal: V3;
  loops: V3[][];
}

/** A pocket of the slab: its outline in the plan and its depth below the top in mm. */
export interface Pocket {
  /** The pocket's outline in the slab's plan, counter-clockwise. */
  poly: Poly;
  /** Depth below the slab's top, mm. */
  depth: number;
}

/** A loop without doubled or collinear points, so that every face edge is one wall edge. */
export function cleanLoop(poly: Poly): Pt[] {
  let pts: Pt[] = [...poly];
  let changed = true;
  while (changed && pts.length > 3) {
    changed = false;
    for (let i = 0; i < pts.length; i++) {
      const a = pts[(i + pts.length - 1) % pts.length] as Pt;
      const b = pts[i] as Pt;
      const c = pts[(i + 1) % pts.length] as Pt;
      const k = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
      if ((a[0] === b[0] && a[1] === b[1]) || Math.abs(k) <= 1e-9) {
        pts = pts.filter((_, j) => j !== i);
        changed = true;
        break;
      }
    }
  }
  return pts;
}

const lift = (p: Pt, z: number): V3 => [p[0], p[1], z];

/**
 * The faces of a slab w x l x h with its pockets.  The slab stands on z = 0
 * with its lower-left corner at the origin; pockets open at z = h.
 */
export function buildSlab(w: number, l: number, h: number, pockets: readonly Pocket[]): Face[] {
  const faces: Face[] = [];
  const corners: Pt[] = [[0, 0], [w, 0], [w, l], [0, l]];
  const wallOf = (p0: Pt, p1: Pt, zlo: number, zhi: number, outward: boolean): V3[] => {
    const q = [lift(p0, zlo), lift(p1, zlo), lift(p1, zhi), lift(p0, zhi)];
    return outward ? q : [q[0] as V3, q[3] as V3, q[2] as V3, q[1] as V3];
  };
  const rightOf = (p0: Pt, p1: Pt): V3 => {
    const dx = p1[0] - p0[0];
    const dy = p1[1] - p0[1];
    const n = Math.hypot(dx, dy);
    return [dy / n + 0, -dx / n + 0, 0];
  };
  faces.push({ normal: [0, 0, -1], loops: [corners.map((c) => lift(c, 0)).reverse()] });
  for (let i = 0; i < 4; i++) {
    const p0 = corners[i] as Pt;
    const p1 = corners[(i + 1) % 4] as Pt;
    faces.push({ normal: rightOf(p0, p1), loops: [wallOf(p0, p1, 0, h, true)] });
  }
  const loops: Pt[][] = pockets.map((p) => cleanLoop(p.poly));
  faces.push({
    normal: [0, 0, 1],
    loops: [corners.map((c) => lift(c, h)), ...loops.map((lp) => [...lp].reverse().map((p) => lift(p, h)))],
  });
  pockets.forEach((pk, k) => {
    const lp = loops[k] as Pt[];
    const zf = snap(h - pk.depth);
    for (let i = 0; i < lp.length; i++) {
      const p0 = lp[i] as Pt;
      const p1 = lp[(i + 1) % lp.length] as Pt;
      const r = rightOf(p0, p1);
      faces.push({ normal: [-r[0] + 0, -r[1] + 0, 0], loops: [wallOf(p0, p1, zf, h, false)] });
    }
    faces.push({ normal: [0, 0, 1], loops: [lp.map((p) => lift(p, zf))] });
  });
  return faces;
}

/** A triangle of the surface by its three corners. */
export interface Tri { a: V3; b: V3; c: V3 }

/** Triangles of every face, counter-clockwise seen from outside. */
export function triangles(faces: readonly Face[]): Tri[] {
  const out: Tri[] = [];
  for (const f of faces) {
    const outer = f.loops[0] as V3[];
    if (f.normal[2] === 0) {
      const [p, q, r, s] = outer as [V3, V3, V3, V3];
      out.push({ a: p, b: q, c: r }, { a: p, b: r, c: s });
      continue;
    }
    // Project on the face's plane: x and y for a face seen from +z, and the mirror for -z.
    const flip = f.normal[2] < 0;
    const z = outer[0]?.[2] ?? 0;
    const to2 = (v: V3): Pt => (flip ? [v[0], -v[1]] : [v[0], v[1]]);
    const loops2 = f.loops.map((lp) => lp.map(to2));
    const tris = triangulate(loops2[0] as Pt[], loops2.slice(1));
    const back = new Map<string, V3>();
    for (const lp of f.loops) for (const v of lp) back.set(`${to2(v)[0]},${to2(v)[1]}`, v);
    const up = (p: Pt): V3 => back.get(`${p[0]},${p[1]}`) ?? [p[0], flip ? -p[1] : p[1], z];
    for (const [p, q, r] of tris) out.push({ a: up(p), b: up(q), c: up(r) });
  }
  return out;
}

/** Plan area of a pocket after cleaning, for the volume. */
export const pocketArea = (p: Pocket): number => area(cleanLoop(p.poly));
