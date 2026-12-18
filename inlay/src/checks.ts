// The checks of an arrangement: an element outside the box, two pockets that
// overlap, and a wall between two pockets or between a pocket and the box's
// edge that is thinner than the minimum.  All on the pockets' outlines, which
// carry the clearance.

import { type Poly, bounds, distance } from './geom.ts';

export interface Placed {
  uid: number;
  poly: Poly;
}

export type Issue =
  | { kind: 'outside'; a: number }
  | { kind: 'overlap'; a: number; b: number }
  | { kind: 'wall'; a: number; b: number; mm: number }
  | { kind: 'edge'; a: number; mm: number };

const EPS = 1e-6;

export function checkLayout(w: number, l: number, items: readonly Placed[], minWall: number): Issue[] {
  const out: Issue[] = [];
  const box = items.map((it) => bounds(it.poly));
  items.forEach((it, i) => {
    const b = box[i]!;
    if (b.x0 < -EPS || b.y0 < -EPS || b.x1 > w + EPS || b.y1 > l + EPS) {
      out.push({ kind: 'outside', a: it.uid });
      return;
    }
    const gap = Math.min(b.x0, b.y0, w - b.x1, l - b.y1);
    if (gap < minWall - EPS) out.push({ kind: 'edge', a: it.uid, mm: Math.max(gap, 0) });
  });
  for (let i = 0; i < items.length; i++) {
    for (let j = i + 1; j < items.length; j++) {
      const d = distance(items[i]!.poly, items[j]!.poly, minWall);
      if (d <= EPS) out.push({ kind: 'overlap', a: items[i]!.uid, b: items[j]!.uid });
      else if (d < minWall - EPS) out.push({ kind: 'wall', a: items[i]!.uid, b: items[j]!.uid, mm: d });
    }
  }
  return out;
}
