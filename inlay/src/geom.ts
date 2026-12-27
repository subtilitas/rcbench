// Plane geometry of the inlay: polygons in mm, counter-clockwise, y up.

/** A point in the plan: x and y in mm. */
export type Pt = readonly [number, number];
/** A polygon in the plan: its points in mm, counter-clockwise, y up. */
export type Poly = readonly Pt[];
/**
 * An axis-aligned rectangle in mm: the lower-left corner (x0, y0) and the upper-right corner (x1,
 * y1).
 */
export interface Box { x0: number; y0: number; x1: number; y1: number }

/** Coordinates are kept on a 0.001mm grid so that an exported point is the point that was checked. */
export const snap = (v: number): number => Math.round(v * 1000) / 1000 + 0;

/** A polygon turned by `deg` degrees about (0, 0) (counter-clockwise, y up), then moved by (x, y). */
export function place(poly: Poly, x: number, y: number, deg: number): Pt[] {
  const r = (deg * Math.PI) / 180;
  const c = Math.cos(r);
  const s = Math.sin(r);
  return poly.map(([px, py]) => [snap(x + px * c - py * s), snap(y + px * s + py * c)] as const);
}

/** Signed area; positive for a counter-clockwise polygon. */
export function area(poly: Poly): number {
  let a = 0;
  for (let i = 0; i < poly.length; i++) {
    const p = poly[i] as Pt;
    const q = poly[(i + 1) % poly.length] as Pt;
    a += p[0] * q[1] - q[0] * p[1];
  }
  return a / 2;
}

/** The smallest axis-aligned box that holds the polygon; infinite corners for an empty polygon. */
export function bounds(poly: Poly): Box {
  let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity;
  for (const [x, y] of poly) {
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
  }
  return { x0, y0, x1, y1 };
}

/** Distance between two boxes; 0 when they touch or overlap. */
export function boxGap(a: Box, b: Box): number {
  const dx = Math.max(a.x0 - b.x1, b.x0 - a.x1, 0);
  const dy = Math.max(a.y0 - b.y1, b.y0 - a.y1, 0);
  return Math.hypot(dx, dy);
}

/** Point inside a polygon (even-odd rule); a point on the boundary may be either. */
export function inside(p: Pt, poly: Poly): boolean {
  let in_ = false;
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
    const a = poly[i] as Pt;
    const b = poly[j] as Pt;
    if ((a[1] > p[1]) !== (b[1] > p[1]) && p[0] < ((b[0] - a[0]) * (p[1] - a[1])) / (b[1] - a[1]) + a[0]) in_ = !in_;
  }
  return in_;
}

const cross = (o: Pt, a: Pt, b: Pt): number => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]);

/** The two closed segments share a point. */
export function segmentsMeet(a: Pt, b: Pt, c: Pt, d: Pt): boolean {
  const d1 = cross(c, d, a);
  const d2 = cross(c, d, b);
  const d3 = cross(a, b, c);
  const d4 = cross(a, b, d);
  if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) return true;
  const on = (p: Pt, q: Pt, r: Pt): boolean =>
    cross(p, q, r) === 0 && Math.min(p[0], q[0]) <= r[0] && r[0] <= Math.max(p[0], q[0]) && Math.min(p[1], q[1]) <= r[1] && r[1] <= Math.max(p[1], q[1]);
  return on(c, d, a) || on(c, d, b) || on(a, b, c) || on(a, b, d);
}

/** The two segments cross each other's interior (a shared end point does not count). */
export function segmentsCross(a: Pt, b: Pt, c: Pt, d: Pt): boolean {
  const d1 = cross(c, d, a);
  const d2 = cross(c, d, b);
  const d3 = cross(a, b, c);
  const d4 = cross(a, b, d);
  return ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0));
}

/** The distance in mm from the point `p` to the segment from `a` to `b`. */
export function pointSegment(p: Pt, a: Pt, b: Pt): number {
  const dx = b[0] - a[0];
  const dy = b[1] - a[1];
  const n = dx * dx + dy * dy;
  const t = n === 0 ? 0 : Math.max(0, Math.min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / n));
  return Math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy);
}

/**
 * The least distance in mm between the segment `a`-`b` and the segment `c`-`d`; 0 when they meet.
 */
export function segmentSegment(a: Pt, b: Pt, c: Pt, d: Pt): number {
  if (segmentsMeet(a, b, c, d)) return 0;
  return Math.min(pointSegment(a, c, d), pointSegment(b, c, d), pointSegment(c, a, b), pointSegment(d, a, b));
}

/**
 * Distance between two polygons: 0 when they overlap, one holds the other
 * or they touch, else the shortest distance between their outlines.
 * `limit` ends the search: a larger distance is reported as Infinity.
 */
export function distance(a: Poly, b: Poly, limit = Infinity): number {
  if (boxGap(bounds(a), bounds(b)) > limit) return Infinity;
  let best = Infinity;
  for (let i = 0; i < a.length; i++) {
    const a0 = a[i] as Pt;
    const a1 = a[(i + 1) % a.length] as Pt;
    for (let j = 0; j < b.length; j++) {
      const d = segmentSegment(a0, a1, b[j] as Pt, b[(j + 1) % b.length] as Pt);
      if (d < best) {
        best = d;
        if (best === 0) return 0;
      }
    }
  }
  if (inside(a[0] as Pt, b) || inside(b[0] as Pt, a)) return 0;
  return best > limit ? Infinity : best;
}

/** A circle as a polygon of `n` points whose edges lie outside the circle of radius r. */
export function circle(r: number, n = 72): Pt[] {
  const rr = r / Math.cos(Math.PI / n);
  return Array.from({ length: n }, (_, i) => [rr * Math.cos((2 * Math.PI * i) / n), rr * Math.sin((2 * Math.PI * i) / n)] as const);
}

/** A rectangle of width `w` and length `l` in mm, centered on the origin, counter-clockwise. */
export function rectangle(w: number, l: number): Pt[] {
  return [[-w / 2, -l / 2], [w / 2, -l / 2], [w / 2, l / 2], [-w / 2, l / 2]];
}
