// Cursors A and B on the plot: where the second one is set, which one a
// press takes, the row a dragged one stands on, and the row of another
// file at a cursor's x.  Pure functions over a layout.

import { type Layout, nearestRow } from '../runs.ts';
import { xPixel } from './draw.ts';
import { TRACE_NONE } from './marks.ts';
import type { Window } from './view.ts';

/** How near a finger or a pen takes a cursor, px to each side. */
export const REACH_TOUCH = 24;
/** How near the mouse takes a cursor, px to each side. */
export const REACH_MOUSE = 10;

/** A cursor as the plot names it: its letter, its x, and whether keys and a press elsewhere move it. */
export interface Tag { letter: 'A' | 'B'; x: number; moved: boolean }

/** The drawn row nearest x whose x lies in the window, `not` left out; -1 without one. */
export function rowInWindow(l: Layout, x: number, w: Window, not = -1): number {
  const at = nearestRow(l, x);
  if (at < 0 || (at !== not && l.x[at]! >= w.x0 && l.x[at]! <= w.x1)) return at;
  let best = -1;
  for (let i = 0; i < l.x.length; i++) {
    const v = l.x[i]!;
    if (i === not || l.trace[i] === TRACE_NONE || !(v >= w.x0 && v <= w.x1)) continue;
    if (best < 0 || Math.abs(v - x) < Math.abs(l.x[best]! - x)) best = i;
  }
  return best;
}

/**
 * The row the second cursor is set on: a quarter of the window from the first one, to its right
 * where that is in the window, else to its left; the middle of the window when the first one is
 * outside it.  Never the first one's row; -1 when the window draws no other row.
 */
export function secondRow(l: Layout, first: number, w: Window): number {
  const x = first >= 0 ? l.x[first]! : NaN;
  const quarter = (w.x1 - w.x0) / 4;
  if (!(x >= w.x0 && x <= w.x1)) return rowInWindow(l, w.x0 + 2 * quarter, w, first);
  return rowInWindow(l, x + quarter <= w.x1 ? x + quarter : x - quarter, w, first);
}

/**
 * The cursor a press at pixel px takes: the nearer of those within reach px, the moved one of two
 * equally near, and only one the window shows.  Null when none is in reach.
 */
export function grabbed(px: number, tags: readonly Tag[], w: Window, width: number, reach: number): Tag | null {
  let hit: Tag | null = null;
  let dist = reach;
  for (const t of tags) {
    if (!(t.x >= w.x0 && t.x <= w.x1)) continue;
    const d = Math.abs(xPixel(t.x, w, width) - px);
    if (d < dist || (d === dist && (hit === null || t.moved))) {
      hit = t;
      dist = d;
    }
  }
  return hit;
}

/**
 * The row of a file at x: the nearest drawn one, -1 when it is further than `limit` from x, so a
 * file that has ended or has rows missing there gives no value.
 */
export function rowNear(l: Layout, x: number, limit: number): number {
  const i = Number.isFinite(x) ? nearestRow(l, x) : -1;
  return i >= 0 && Math.abs(l.x[i]! - x) <= limit ? i : -1;
}
