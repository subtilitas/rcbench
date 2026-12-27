// Finger holes: round holes at the pocket's edge that make it easy to take
// the device out.  A hole's center lies on the device's outline, so half of
// it widens the pocket.  The pocket's opening is the union of the outline
// and the hole discs; every face stays planar.  The union is made by a
// small tracer of polygon edges (no geometry library).

import { type Poly, type Pt, area, bounds, inside, snap } from './geom.ts';

/**
 * The finger holes of an element: the number a new element gets, their diameter in mm and its
 * limits, and the segments of a hole's disc.
 */
export const FINGER = {
  /** The holes a new element gets. */
  count: 2,
  /** Their diameter, mm, and its limits. */
  dia: 20,
  diaLimits: [10, 40],
  /** The segments of a hole's disc. */
  segments: 48,
} as const;

const EPS = 1e-9;
const JOIN = 1e-6;

/** The farthest point where a ray from (0, 0) at `deg` leaves the polygon; the polygon's farthest vertex that way when the ray misses it. */
export function rayExit(poly: Poly, deg: number): Pt {
  const r = (deg * Math.PI) / 180;
  const dx = Math.cos(r);
  const dy = Math.sin(r);
  let best = -Infinity;
  for (let i = 0; i < poly.length; i++) {
    const a = poly[i] as Pt;
    const b = poly[(i + 1) % poly.length] as Pt;
    const ex = b[0] - a[0];
    const ey = b[1] - a[1];
    const den = dx * ey - dy * ex;
    if (Math.abs(den) < 1e-12) continue;
    const t = (a[0] * ey - a[1] * ex) / den;
    const u = (a[0] * dy - a[1] * dx) / den;
    if (t > 0 && u >= -1e-12 && u <= 1 + 1e-12 && t > best) best = t;
  }
  if (best === -Infinity) {
    for (const p of poly) best = Math.max(best, p[0] * dx + p[1] * dy);
    best = Math.max(best, 0);
  }
  return [snap(best * dx), snap(best * dy)];
}

/** Where the holes sit by default: the middle of the two long sides (90 and 270 degrees for a wide device, else 0 and 180; a round one at 0 and 180). */
export function defaultAngles(poly: Poly): [number, number] {
  const b = bounds(poly);
  return b.x1 - b.x0 > b.y1 - b.y0 + 1e-6 ? [90, 270] : [0, 180];
}

/** A disc as a polygon (counter-clockwise) whose edges lie outside the circle of radius r. */
export function disc(c: Pt, r: number, n: number = FINGER.segments): Pt[] {
  const rr = r / Math.cos(Math.PI / n);
  return Array.from({ length: n }, (_, i) => [snap(c[0] + rr * Math.cos((2 * Math.PI * i) / n)), snap(c[1] + rr * Math.sin((2 * Math.PI * i) / n))] as const);
}

const cross2 = (ax: number, ay: number, bx: number, by: number): number => ax * by - ay * bx;
const lerp = (a: Pt, b: Pt, t: number): Pt => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t];

/** The parts of the segment a-b, as parameter intervals, that lie outside the convex counter-clockwise polygon c. */
function outsideConvex(a: Pt, b: Pt, c: Poly): [number, number][] {
  let t0 = 0;
  let t1 = 1;
  for (let i = 0; i < c.length; i++) {
    const e0 = c[i] as Pt;
    const e1 = c[(i + 1) % c.length] as Pt;
    const ex = e1[0] - e0[0];
    const ey = e1[1] - e0[1];
    const fa = cross2(ex, ey, a[0] - e0[0], a[1] - e0[1]);
    const fb = cross2(ex, ey, b[0] - e0[0], b[1] - e0[1]);
    if (fa < 0 && fb < 0) return [[0, 1]];
    if (fa < 0 || fb < 0) {
      const t = fa / (fa - fb);
      if (fa < 0) t0 = Math.max(t0, t); else t1 = Math.min(t1, t);
    }
  }
  if (t0 >= t1 - EPS) return [[0, 1]];
  const out: [number, number][] = [];
  if (t0 > EPS) out.push([0, t0]);
  if (t1 < 1 - EPS) out.push([t1, 1]);
  return out;
}

/** The parts of the segment a-b, as parameter intervals, that lie outside the polygon p. */
function outsidePoly(a: Pt, b: Pt, p: Poly): [number, number][] {
  const ts = [0, 1];
  const dx = b[0] - a[0];
  const dy = b[1] - a[1];
  for (let i = 0; i < p.length; i++) {
    const c = p[i] as Pt;
    const d = p[(i + 1) % p.length] as Pt;
    const ex = d[0] - c[0];
    const ey = d[1] - c[1];
    const den = cross2(dx, dy, ex, ey);
    if (Math.abs(den) < 1e-12) continue;
    const t = cross2(c[0] - a[0], c[1] - a[1], ex, ey) / den;
    const u = cross2(c[0] - a[0], c[1] - a[1], dx, dy) / den;
    if (t > 0 && t < 1 && u >= -1e-9 && u <= 1 + 1e-9) ts.push(t);
  }
  ts.sort((x, y) => x - y);
  const out: [number, number][] = [];
  for (let i = 0; i + 1 < ts.length; i++) {
    const s = ts[i] as number;
    const e = ts[i + 1] as number;
    if (e - s <= EPS) continue;
    if (inside(lerp(a, b, (s + e) / 2), p)) continue;
    const last = out[out.length - 1];
    if (last !== undefined && s - last[1] <= EPS) last[1] = e; else out.push([s, e]);
  }
  return out;
}

/**
 * The union of a simple counter-clockwise polygon and a convex
 * counter-clockwise one, as one polygon: the pieces of each boundary that
 * lie outside the other, joined end to end. Voids the union encloses are
 * filled: the pocket has no island. The polygon is returned unchanged when
 * the pieces do not join.
 */
export function unionConvex(p: Poly, c: Poly): Poly {
  const segs: [Pt, Pt][] = [];
  for (let i = 0; i < p.length; i++) {
    const a = p[i] as Pt;
    const b = p[(i + 1) % p.length] as Pt;
    for (const [s, e] of outsideConvex(a, b, c)) segs.push([lerp(a, b, s), lerp(a, b, e)]);
  }
  for (let i = 0; i < c.length; i++) {
    const a = c[i] as Pt;
    const b = c[(i + 1) % c.length] as Pt;
    for (const [s, e] of outsidePoly(a, b, p)) segs.push([lerp(a, b, s), lerp(a, b, e)]);
  }
  const used = new Array<boolean>(segs.length).fill(false);
  const near = (a: Pt, b: Pt): number => Math.hypot(a[0] - b[0], a[1] - b[1]);
  let best: Pt[] | null = null;
  let bestArea = 0;
  for (let first = 0; first < segs.length; first++) {
    if (used[first] === true) continue;
    const loop: Pt[] = [];
    let cur = first;
    let closed = false;
    for (let guard = 0; guard <= segs.length; guard++) {
      used[cur] = true;
      const [s, e] = segs[cur] as [Pt, Pt];
      loop.push(s);
      if (near(e, (segs[first] as [Pt, Pt])[0]) < JOIN) { closed = true; break; }
      let next = -1;
      let nd = Infinity;
      for (let k = 0; k < segs.length; k++) {
        if (used[k] === true) continue;
        const d = near((segs[k] as [Pt, Pt])[0], e);
        if (d < JOIN && d < nd) { next = k; nd = d; }
      }
      if (next < 0) break;
      cur = next;
    }
    if (!closed) continue;
    const pts = loop.map((q) => [snap(q[0]), snap(q[1])] as const).filter((q, i, all) => i === 0 || near(q, all[i - 1] as Pt) > JOIN);
    const a = area(pts);
    if (a > bestArea) { best = pts; bestArea = a; }
  }
  return best ?? p;
}

/** The outline with a disc of diameter `dia` at each center joined to it. */
export function withHoles(outline: Poly, centers: readonly Pt[], dia: number): Poly {
  let poly = outline;
  for (const c of centers) poly = unionConvex(poly, disc(c, dia / 2));
  return poly;
}
