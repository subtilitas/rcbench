// What the arrange screen draws: the placed elements at their places and
// the tray's elements stacked in columns beside the box.

import { type Box, type Poly, type Pt, bounds, place } from './geom.ts';
import { type Elem, type State, inBox, outlineOf, placedHoles } from './state.ts';

/**
 * One element of the drawing: the element, its outline and reference point in plan coordinates,
 * whether it is in the box, and its finger holes.
 */
export interface Item {
  elem: Elem;
  /** The outline in plan coordinates (y up, the box's lower-left inner corner at the origin). */
  poly: Poly;
  /** The reference point, plan coordinates. */
  cx: number;
  cy: number;
  inBox: boolean;
  /** The finger holes' centers, plan coordinates. */
  holes: Pt[];
}

/** What the drawing shows: every item, the area it needs and the tray's frame. */
export interface Scene {
  items: Item[];
  /** The area the drawing needs, plan coordinates. */
  view: Box;
  /** The tray's frame, or null when nothing waits in it. */
  tray: Box | null;
}

/** The gap between the box and the tray, in mm of the plan. */
export const TRAY_GAP = 15;
/** The padding inside the tray's frame, in mm of the plan. */
export const TRAY_PAD = 6;
const MARGIN = 14;

/** An element being dragged shows at the pointer, wherever it belongs. */
export interface Drag {
  uid: number;
  x: number;
  y: number;
}

/** `withTray` false (phones): the waiting elements are not drawn, the page lists them as chips. */
export function scene(s: State, drag: Drag | null = null, withTray = true): Scene {
  const items: Item[] = [];
  const waiting: { e: Elem; w: number; h: number; local: Poly }[] = [];
  for (const e of s.elems) {
    if (drag !== null && drag.uid === e.uid) {
      items.push({ elem: e, poly: place(outlineOf(e), drag.x, drag.y, e.rot), cx: drag.x, cy: drag.y, inBox: inBox(e), holes: placedHoles(e, drag.x, drag.y) });
    } else if (inBox(e)) {
      items.push({ elem: e, poly: place(outlineOf(e), e.x as number, e.y as number, e.rot), cx: e.x as number, cy: e.y as number, inBox: true, holes: placedHoles(e, e.x as number, e.y as number) });
    } else if (withTray) {
      const local = place(outlineOf(e), 0, 0, e.rot);
      const b = bounds(local);
      waiting.push({ e, w: b.x1 - b.x0, h: b.y1 - b.y0, local });
    }
  }
  let tray: Box | null = null;
  let colX = s.w + TRAY_GAP + TRAY_PAD;
  let top = s.l - TRAY_PAD;
  let colW = 0;
  let lowest = s.l;
  for (const it of waiting) {
    if (top - it.h < TRAY_PAD && colW > 0) {
      colX += colW + TRAY_PAD;
      top = s.l - TRAY_PAD;
      colW = 0;
    }
    const b = bounds(it.local);
    const cx = colX - b.x0;
    const cy = top - b.y1;
    items.push({ elem: it.e, poly: place(outlineOf(it.e), cx, cy, it.e.rot), cx, cy, inBox: false, holes: placedHoles(it.e, cx, cy) });
    colW = Math.max(colW, it.w);
    lowest = Math.min(lowest, top - it.h);
    top -= it.h + TRAY_PAD;
  }
  if (waiting.length > 0) tray = { x0: s.w + TRAY_GAP, y0: Math.min(0, lowest - TRAY_PAD), x1: colX + colW + TRAY_PAD, y1: s.l };
  let { x0, y0, x1, y1 } = { x0: 0, y0: 0, x1: s.w, y1: s.l };
  if (tray !== null) ({ x0, y0, x1, y1 } = { x0, y0: Math.min(y0, tray.y0), x1: Math.max(x1, tray.x1), y1 });
  for (const it of items) {
    const b = bounds(it.poly);
    x0 = Math.min(x0, b.x0); x1 = Math.max(x1, b.x1); y0 = Math.min(y0, b.y0); y1 = Math.max(y1, b.y1);
  }
  return { items, view: { x0: x0 - MARGIN, y0: y0 - MARGIN, x1: x1 + MARGIN, y1: y1 + MARGIN * 1.6 }, tray };
}
