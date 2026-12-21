// Ear clipping of a polygon with holes.  The holes are joined to the outer
// loop by bridges, then ears are cut one at a time.  No other library.

import { type Pt, area, segmentsCross } from './geom.ts';

type Loop = readonly Pt[];

const cross = (o: Pt, a: Pt, b: Pt): number => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]);
const same = (a: Pt, b: Pt): boolean => a[0] === b[0] && a[1] === b[1];

/**
 * A triangle is flat when its doubled area (the cross product of two edges)
 * is at most this, in mm2.  The loops' points lie on a 0.001mm grid, so a
 * triangle that is not flat has a doubled area of at least 1e-6mm2 and the
 * noise of collinear points (about 1e-13) is far below this.
 */
export const FLAT = 1e-9;

/** p lies in the closed triangle abc (counter-clockwise). */
function inTriangle(a: Pt, b: Pt, c: Pt, p: Pt): boolean {
  return cross(a, b, p) >= 0 && cross(b, c, p) >= 0 && cross(c, a, p) >= 0;
}

/** The direction from the vertex v (neighbours p and n, the polygon on the left of p to v to n) to h points into the polygon. */
function leavesInto(p: Pt, v: Pt, n: Pt, h: Pt): boolean {
  if (cross(p, v, n) > 0) return cross(p, v, h) > 0 && cross(v, n, h) > 0;
  return cross(p, v, h) > 0 || cross(v, n, h) > 0;
}

/** A point lies on the closed segment ab. */
function onSegment(a: Pt, b: Pt, p: Pt): boolean {
  if (cross(a, b, p) !== 0) return false;
  return p[0] >= Math.min(a[0], b[0]) && p[0] <= Math.max(a[0], b[0]) && p[1] >= Math.min(a[1], b[1]) && p[1] <= Math.max(a[1], b[1]);
}

/**
 * A bridge from r to h may not cross an edge and may not pass through or
 * touch any other point of any loop: aligned holes put vertices on the line
 * of a bridge, and a bridge through one makes the polygon touch itself.
 */
function bridgeIsClear(r: Pt, h: Pt, loops: readonly Loop[]): boolean {
  for (const loop of loops) {
    for (let k = 0; k < loop.length; k++) {
      const e0 = loop[k] as Pt;
      const e1 = loop[(k + 1) % loop.length] as Pt;
      if (!same(e0, r) && !same(e0, h) && onSegment(r, h, e0)) return false;
      if (same(e0, r) || same(e1, r) || same(e0, h) || same(e1, h)) continue;
      if (segmentsCross(r, h, e0, e1)) return false;
    }
  }
  return true;
}

/** Join each hole (clockwise) to the outer loop (counter-clockwise) by a bridge; one loop results. */
function bridge(outer: Loop, holes: readonly Loop[]): Pt[] {
  let ring: Pt[] = [...outer];
  const order = holes.map((h) => ({ h, x: Math.max(...h.map((p) => p[0])) })).sort((a, b) => b.x - a.x);
  const pending = order.map((o) => o.h);
  while (pending.length > 0) {
    const hole = pending.shift() as Loop;
    // The hole's rightmost point against the ring's points, nearest first.
    let hi = 0;
    hole.forEach((p, i) => { if (p[0] > (hole[hi] as Pt)[0]) hi = i; });
    const hp = hole[hi] as Pt;
    const others: Loop[] = [ring, hole, ...pending];
    const cand = ring.map((p, i) => ({ i, d: Math.hypot(p[0] - hp[0], p[1] - hp[1]) })).sort((a, b) => a.d - b.d);
    let pick = -1;
    const hole0 = hole[(hi + hole.length - 1) % hole.length] as Pt;
    const hole1 = hole[(hi + 1) % hole.length] as Pt;
    for (const c of cand) {
      const rp = ring[c.i] as Pt;
      // A doubled vertex (an earlier bridge) has one wedge for each copy: the bridge must leave into the right one.
      if (!leavesInto(ring[(c.i + ring.length - 1) % ring.length] as Pt, rp, ring[(c.i + 1) % ring.length] as Pt, hp)) continue;
      if (!leavesInto(hole0, hp, hole1, rp)) continue;
      if (!bridgeIsClear(rp, hp, others)) continue;
      pick = c.i;
      break;
    }
    if (pick < 0) throw new Error('triangulate: no bridge to a hole');
    const rp = ring[pick] as Pt;
    const hs = [...hole.slice(hi), ...hole.slice(0, hi), hp];
    ring = [...ring.slice(0, pick + 1), ...hs, rp, ...ring.slice(pick + 1)];
  }
  return ring;
}

/**
 * Remove the flat triangles.  A flat triangle's vertices lie on one line,
 * and the triangles beside it have an edge along that line that skips some
 * of them.  Each such edge is cut at the vertices of the flat triangles that
 * lie on it, so that every edge a flat triangle had is used again and the
 * mesh stays closed.
 */
function repairFlat(tris: readonly [Pt, Pt, Pt][]): [Pt, Pt, Pt][] {
  const flat = (t: readonly [Pt, Pt, Pt]): boolean => Math.abs(cross(t[0], t[1], t[2])) <= FLAT;
  if (!tris.some(flat)) return [...tris];
  const keep = tris.filter((t) => !flat(t));
  const on = new Map<string, Pt>();
  for (const t of tris) if (flat(t)) for (const p of t) on.set(`${p[0]},${p[1]}`, p);
  const pool = [...on.values()];
  /** The pool's points, other than the triangle's corners, strictly inside the segment a-b and on its line, from a to b. */
  const inner = (a: Pt, b: Pt, c: Pt): Pt[] => {
    const dx = b[0] - a[0];
    const dy = b[1] - a[1];
    const len = Math.hypot(dx, dy);
    if (len === 0) return [];
    const found: { p: Pt; u: number }[] = [];
    for (const p of pool) {
      if (same(p, a) || same(p, b) || same(p, c)) continue;
      const u = ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (len * len);
      if (u <= 0 || u >= 1) continue;
      if (Math.abs(dx * (p[1] - a[1]) - dy * (p[0] - a[0])) <= FLAT) found.push({ p, u });
    }
    return found.sort((x, y) => x.u - y.u).map((f) => f.p);
  };
  const out: [Pt, Pt, Pt][] = [];
  const queue = [...keep];
  for (let t = queue.pop(); t !== undefined; t = queue.pop()) {
    let cut = false;
    for (let r = 0; r < 3 && !cut; r++) {
      const a = t[r] as Pt;
      const b = t[(r + 1) % 3] as Pt;
      const c = t[(r + 2) % 3] as Pt;
      const m = inner(a, b, c);
      if (m.length === 0) continue;
      const chain = [a, ...m, b];
      for (let i = 0; i + 1 < chain.length; i++) queue.push([chain[i] as Pt, chain[i + 1] as Pt, c]);
      cut = true;
    }
    if (!cut) out.push(t);
  }
  return out;
}

/**
 * Triangles of a polygon with holes: the outer loop counter-clockwise, the
 * holes clockwise.  Each triangle is counter-clockwise, as 3 points, and the
 * triangles use only the loops' points.
 */
export function triangulate(outer: Loop, holes: readonly Loop[] = []): [Pt, Pt, Pt][] {
  const ring = holes.length > 0 ? bridge(outer, holes) : [...outer];
  const out: [Pt, Pt, Pt][] = [];
  let n = ring.length;
  let i = 0;
  let miss = 0;
  // A first pass cuts only ears with an area.  When none is left, a vertex
  // on the line of its neighbours is cut as a triangle without area, and
  // `repairFlat` below removes it again and cuts the edges beside it: the
  // mesh stays closed.
  let flat = false;
  while (n > 3) {
    const a = ring[(i + n - 1) % n] as Pt;
    const b = ring[i % n] as Pt;
    const c = ring[(i + 1) % n] as Pt;
    const k = cross(a, b, c);
    let ear = flat ? Math.abs(k) <= FLAT : k > FLAT;
    if (ear && !flat) {
      for (let j = 0; j < n && ear; j++) {
        const p = ring[j] as Pt;
        if (same(p, a) || same(p, b) || same(p, c)) continue;
        if (inTriangle(a, b, c, p)) ear = false;
      }
    }
    if (ear) {
      out.push([a, b, c]);
      ring.splice(i % n, 1);
      n--;
      miss = 0;
      flat = false;
      i = (i + n - 1) % n;
    } else {
      i = (i + 1) % n;
      miss++;
      if (miss > n) {
        if (flat) throw new Error('triangulate: no ear found');
        flat = true;
        miss = 0;
      }
    }
  }
  if (n === 3) out.push([ring[0] as Pt, ring[1] as Pt, ring[2] as Pt]);
  return repairFlat(out);
}

/** The area the triangles cover, for a check against the polygon's. */
export const trianglesArea = (tris: readonly [Pt, Pt, Pt][]): number => tris.reduce((s, t) => s + area(t), 0);
