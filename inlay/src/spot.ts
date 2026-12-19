// A free place for an element in the box: where a tap on a tray chip puts it.

import { type Poly, bounds, distance, place } from './geom.ts';
import { type Elem, type State, inBox, outlineOf, placedOutline } from './state.ts';

const STEP = 5;

/**
 * The reference point nearest the box's center at which the element keeps
 * the wall to every pocket and to the box's edge, in mm; null when there is
 * none. The first pass compares bounding boxes; the second compares the
 * outlines, on a coarser grid, for a crowded box.
 */
export function freeSpot(s: Pick<State, 'w' | 'l' | 'wall' | 'elems'>, e: Elem): { x: number; y: number } | null {
  const local = place(outlineOf(e), 0, 0, e.rot);
  const b = bounds(local);
  const others: Poly[] = s.elems.filter((o) => o !== e && inBox(o)).map(placedOutline);
  const obs = others.map(bounds);
  const wall = s.wall;
  const up = (v: number): number => Math.ceil(v * 10 - 1e-9) / 10;
  const down = (v: number): number => Math.floor(v * 10 + 1e-9) / 10;
  const x0 = up(wall - b.x0);
  const x1 = down(s.w - wall - b.x1);
  const y0 = up(wall - b.y0);
  const y1 = down(s.l - wall - b.y1);
  if (x1 < x0 || y1 < y0) return null;
  const mid = { x: s.w / 2, y: s.l / 2 };
  const near = (step: number): { x: number; y: number }[] => {
    const out: { x: number; y: number }[] = [];
    const nx = Math.floor((x1 - x0) / step);
    const ny = Math.floor((y1 - y0) / step);
    for (let i = 0; i <= nx; i++) for (let j = 0; j <= ny; j++) out.push({ x: Math.round((x0 + i * step + (x1 - x0 - nx * step) / 2) * 10) / 10, y: Math.round((y0 + j * step + (y1 - y0 - ny * step) / 2) * 10) / 10 });
    return out.sort((p, q) => Math.hypot(p.x - mid.x, p.y - mid.y) - Math.hypot(q.x - mid.x, q.y - mid.y));
  };
  const clear = (p: { x: number; y: number }, exact: boolean): boolean => {
    const bb = { x0: b.x0 + p.x - wall, y0: b.y0 + p.y - wall, x1: b.x1 + p.x + wall, y1: b.y1 + p.y + wall };
    for (let i = 0; i < obs.length; i++) {
      const o = obs[i] as typeof bb;
      if (bb.x1 <= o.x0 || o.x1 <= bb.x0 || bb.y1 <= o.y0 || o.y1 <= bb.y0) continue;
      if (!exact) return false;
      if (distance(place(outlineOf(e), p.x, p.y, e.rot), others[i] as Poly, wall) < wall) return false;
    }
    return true;
  };
  for (const p of near(STEP)) if (clear(p, false)) return p;
  for (const p of near(2 * STEP)) if (clear(p, true)) return p;
  return null;
}
