// The plan's camera and the touch hit test.  Pure functions; the page keeps
// the camera.  Coordinates are those of the SVG (y down), the camera's unit
// is pixels per mm.

import { type Box, type Poly, type Pt, bounds, inside, pointSegment } from './geom.ts';

/**
 * The camera of the plan: the point at the middle of the drawing in mm and the scale in pixels per
 * mm.
 */
export interface Cam {
  /** The point of the plan at the middle of the drawing, mm. */
  cx: number;
  cy: number;
  /** Pixels per mm. */
  k: number;
}

/** The largest scale of the plan, in pixels per mm. */
export const ZOOM_MAX = 12;
/** The smallest scale of the plan, in pixels per mm. */
export const ZOOM_MIN = 0.8;

/** The camera that shows `content` whole in a drawing of w x h pixels. */
export function fitCam(content: Box, w: number, h: number): Cam {
  const cw = Math.max(content.x1 - content.x0, 1e-6);
  const ch = Math.max(content.y1 - content.y0, 1e-6);
  return { cx: (content.x0 + content.x1) / 2, cy: (content.y0 + content.y1) / 2, k: Math.max(1e-6, Math.min(w / cw, h / ch)) };
}

/** The area of the plan the camera shows. */
export function camBox(c: Cam, w: number, h: number): Box {
  return { x0: c.cx - w / (2 * c.k), y0: c.cy - h / (2 * c.k), x1: c.cx + w / (2 * c.k), y1: c.cy + h / (2 * c.k) };
}

/** Pixel (px, py) of the drawing as a point of the plan. */
export const toWorld = (c: Cam, px: number, py: number, w: number, h: number): Pt => [c.cx + (px - w / 2) / c.k, c.cy + (py - h / 2) / c.k];

/** The zoom range for a fit camera: from ZOOM_MIN to ZOOM_MAX times the fit scale. */
export const zoomRange = (fit: Cam): readonly [number, number] => [fit.k * ZOOM_MIN, fit.k * ZOOM_MAX];

/** The camera moved by (dx, dy) pixels of the drawing: the plan follows the finger. */
export const panned = (c: Cam, dx: number, dy: number): Cam => ({ ...c, cx: c.cx - dx / c.k, cy: c.cy - dy / c.k });

/** The camera zoomed by `factor` so that pixel (px, py) keeps its point of the plan. */
export function zoomedAt(c: Cam, factor: number, px: number, py: number, w: number, h: number, range: readonly [number, number]): Cam {
  const k = Math.min(range[1], Math.max(range[0], c.k * factor));
  const p = toWorld(c, px, py, w, h);
  return { cx: p[0] - (px - w / 2) / k, cy: p[1] - (py - h / 2) / k, k };
}

/**
 * The camera of a pinch: `start` was the camera when the two fingers were at
 * a0 and b0; they are at a1 and b1 now. The point under the first midpoint
 * follows the second midpoint (two-finger pan), the distance sets the zoom.
 */
export function pinched(start: Cam, a0: Pt, b0: Pt, a1: Pt, b1: Pt, w: number, h: number, range: readonly [number, number]): Cam {
  const d0 = Math.hypot(a0[0] - b0[0], a0[1] - b0[1]);
  const d1 = Math.hypot(a1[0] - b1[0], a1[1] - b1[1]);
  const k = Math.min(range[1], Math.max(range[0], start.k * (d0 < 1 ? 1 : d1 / d0)));
  const p = toWorld(start, (a0[0] + b0[0]) / 2, (a0[1] + b0[1]) / 2, w, h);
  return { cx: p[0] - ((a1[0] + b1[0]) / 2 - w / 2) / k, cy: p[1] - ((a1[1] + b1[1]) / 2 - h / 2) / k, k };
}

/** The camera kept within the content grown by half a screen, so that the plan cannot be pushed out of sight. */
export function clampedCam(c: Cam, content: Box, w: number, h: number): Cam {
  const hw = w / (2 * c.k);
  const hh = h / (2 * c.k);
  const lim = (v: number, lo: number, hi: number): number => Math.min(hi, Math.max(lo, v));
  return { ...c, cx: lim(c.cx, content.x0 - hw, content.x1 + hw), cy: lim(c.cy, content.y0 - hh, content.y1 + hh) };
}

/**
 * How far to move a box (pixels) so that it lies inside `rect` with `margin`;
 * a box larger than the rect is centered in that direction.
 */
export function revealShift(box: Box, rect: Box, margin: number): { dx: number; dy: number } {
  const one = (b0: number, b1: number, r0: number, r1: number): number => {
    if (b1 - b0 > r1 - r0 - 2 * margin) return (r0 + r1) / 2 - (b0 + b1) / 2;
    if (b0 < r0 + margin) return r0 + margin - b0;
    if (b1 > r1 - margin) return r1 - margin - b1;
    return 0;
  };
  return { dx: one(box.x0, box.x1, rect.x0, rect.x1), dy: one(box.y0, box.y1, rect.y0, rect.y1) };
}

/** An element a press can choose: its uid and its outline in plan coordinates. */
export interface Target {
  uid: number;
  poly: Poly;
}

/** Distance from a point to the outline of a polygon. */
export function outlineDistance(p: Pt, poly: Poly): number {
  let best = Infinity;
  for (let i = 0; i < poly.length; i++) best = Math.min(best, pointSegment(p, poly[i] as Pt, poly[(i + 1) % poly.length] as Pt));
  return best;
}

/** A finger's reach in px: 22px, more for an element smaller than 44px. */
export const TOUCH_REACH = 22;
/** The least size of a target a finger can choose, in px. */
export const MIN_TARGET = 44;

/**
 * The element a press at `p` (mm) chooses. `targets` run from the bottom to
 * the top of the drawing. A point inside an outline chooses the topmost
 * element there; else the nearest outline within `reachPx` pixels, and an
 * element smaller than 44px reaches half of what it lacks to 44px farther.
 */
export function hit(targets: readonly Target[], p: Pt, mmPerPx: number, reachPx: number): number | null {
  for (let i = targets.length - 1; i >= 0; i--) {
    if (inside(p, (targets[i] as Target).poly)) return (targets[i] as Target).uid;
  }
  let best: number | null = null;
  let bestD = Infinity;
  for (const t of targets) {
    const b = bounds(t.poly);
    const small = Math.min(b.x1 - b.x0, b.y1 - b.y0) / mmPerPx;
    const reach = (reachPx + Math.max(0, (MIN_TARGET - small) / 2)) * mmPerPx;
    const d = outlineDistance(p, t.poly);
    if (d <= reach && d <= bestD) { best = t.uid; bestD = d; }
  }
  return best;
}
