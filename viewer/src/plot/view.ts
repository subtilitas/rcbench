// The plot's window, cursor, scales and gaps: pure functions over a build,
// the arithmetic the canvas draws by.  The gap rule and the scale padding
// are those of the panel's graph (shared/ui/logs/log_graph_time.c).

import { LG_GAP_MEDIANS, LG_GAP_MIN_S } from '../gen/tables.ts';
import type { Data, Field } from '../reader/csv.ts';

/** The x range on screen, in the x column's unit (seconds, or rows). */
export interface Window { x0: number; x1: number }

/** The fewest rows a zoom shows. */
export const MIN_ROWS = 8;

/** The whole run; a run of one row, or one instant, 1 unit wide. */
export function fullWindow(d: Data): Window {
  const x0 = d.time[0] ?? 0;
  const x1 = d.time[d.count - 1] ?? 0;
  return x1 > x0 ? { x0, x1 } : { x0: x0 - 0.5, x1: x0 + 0.5 };
}

/** The narrowest window: MIN_ROWS rows at the median interval, or the whole run when it is shorter. */
export function minSpan(d: Data): number {
  const full = fullWindow(d);
  const step = d.timeName !== '' ? positiveMedianDt(d) : 1;
  const span = (MIN_ROWS - 1) * (step > 0 ? step : 1);
  return Math.min(span, full.x1 - full.x0);
}

const POSITIVE_MEDIAN = new WeakMap<Data, number>();

/**
 * The median of the run's intervals above zero, 0 when there are none.
 * Rows of equal time (a zero median) do not make the zoom floor 7 units:
 * the floor counts the steps in which time moves.  Kept per run.
 */
export function positiveMedianDt(d: Data): number {
  const kept = POSITIVE_MEDIAN.get(d);
  if (kept !== undefined) return kept;
  const dts: number[] = [];
  for (let k = 1; k < d.count; k++) {
    const dt = d.time[k]! - d.time[k - 1]!;
    if (dt > 0) dts.push(dt);
  }
  dts.sort((a, b) => a - b);
  const m = dts.length > 0 ? dts[(dts.length - 1) >> 1]! : 0;
  POSITIVE_MEDIAN.set(d, m);
  return m;
}

/** The x range a view may show: its whole range and its narrowest window. */
export interface Axis { full: Window; minSpan: number }

/** The axis of one file over its time (or row number). */
export const axisOf = (d: Data): Axis => ({ full: fullWindow(d), minSpan: minSpan(d) });

/** The window held inside the axis and no narrower than its narrowest window. */
export function clampTo(w: Window, a: Axis): Window {
  const { full } = a;
  const fullSpan = full.x1 - full.x0;
  let span = Math.max(Math.min(w.x1 - w.x0, fullSpan), a.minSpan);
  if (!(span > 0)) span = fullSpan;
  let x0 = w.x0;
  if (x0 < full.x0) x0 = full.x0;
  if (x0 + span > full.x1) x0 = full.x1 - span;
  return { x0, x1: x0 + span };
}

/** The window scaled by factor around x, which keeps its place on screen. */
export function zoomOn(w: Window, factor: number, x: number, a: Axis): Window {
  const span = w.x1 - w.x0;
  const at = span > 0 ? (x - w.x0) / span : 0.5;
  const next = Math.max(span * factor, a.minSpan);
  return clampTo({ x0: x - at * next, x1: x - at * next + next }, a);
}

/** The window moved so that x is on it. */
export function followX(w: Window, x: number, a: Axis): Window {
  const span = w.x1 - w.x0;
  if (x < w.x0) return clampTo({ x0: x, x1: x + span }, a);
  if (x > w.x1) return clampTo({ x0: x - span, x1: x }, a);
  return w;
}

/** The window held inside the run and no narrower than minSpan(). */
export const clampWindow = (w: Window, d: Data): Window => clampTo(w, axisOf(d));

/** The window scaled by factor around x, which keeps its place on screen. */
export const zoom = (w: Window, factor: number, x: number, d: Data): Window => zoomOn(w, factor, x, axisOf(d));

/** The window moved by dx. */
export const pan = (w: Window, dx: number, d: Data): Window => clampTo({ x0: w.x0 + dx, x1: w.x1 + dx }, axisOf(d));

/** The first row at or after x, by binary search; count when none. */
export function lowerBound(time: Float32Array, x: number): number {
  let lo = 0;
  let hi = time.length;
  while (lo < hi) {
    const mid = (lo + hi) >> 1;
    if (time[mid]! < x) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

/** The first row after x, by binary search; count when none.  Every row at x lies before it. */
export function upperBound(time: Float32Array, x: number): number {
  let lo = 0;
  let hi = time.length;
  while (lo < hi) {
    const mid = (lo + hi) >> 1;
    if (time[mid]! <= x) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

/** The row nearest x; the earlier of two equally near. */
export function rowAt(time: Float32Array, x: number): number {
  const i = lowerBound(time, x);
  if (i <= 0) return 0;
  if (i >= time.length) return time.length - 1;
  return x - time[i - 1]! <= time[i]! - x ? i - 1 : i;
}

/** The window moved so that row i is on it. */
export const follow = (w: Window, i: number, d: Data): Window => followX(w, d.time[i] ?? 0, axisOf(d));

/**
 * The gap threshold in whole milliseconds: the larger of LG_GAP_MEDIANS
 * median intervals and LG_GAP_MIN_S, as the panel rounds them.
 */
export function gapMs(d: Data): number {
  const medianMs = Math.round(d.medianDtS * 1000);
  const mediansMs = Math.round(LG_GAP_MEDIANS * medianMs);
  const minMs = Math.round(LG_GAP_MIN_S * 1000);
  return Math.max(mediansMs, minMs);
}

/** Rows are missing before row i: its step in time, in whole milliseconds, is over the threshold. */
export function gapBefore(d: Data, i: number, threshold: number): boolean {
  if (d.timeName === '' || i <= 0 || i >= d.count) return false;
  return Math.round((d.time[i]! - d.time[i - 1]!) * 1000) > threshold;
}

const F32 = new Float32Array(1);
const I32 = new Int32Array(F32.buffer);

/** The float32 next to finite v toward the sign of dir, as nextafterf(). */
export function nextFloat(v: number, dir: 1 | -1): number {
  if (v === 0) return dir * 1.401298464324817e-45;
  F32[0] = v;
  I32[0]! += (v > 0) === (dir > 0) ? 1 : -1;
  return F32[0]!;
}

/** A series' scale over the whole run: padded 6% each way, never across zero; a constant one 1 each way. */
export function scaleOf(f: Field): { lo: number; hi: number } {
  const { min, max } = f;
  if (!Number.isFinite(min) || !Number.isFinite(max)) return { lo: 0, hi: 1 };
  if (!(max > min)) {
    // Past 2^24 one either way rounds back to the value: the floats next to it keep a span.
    const lo = Math.fround(min - 1);
    const hi = Math.fround(max + 1);
    return hi > lo ? { lo, hi } : { lo: nextFloat(lo, -1), hi: nextFloat(hi, 1) };
  }
  const pad = Math.fround((max - min) * Math.fround(0.06));
  const lo = min >= 0 && Math.fround(min - pad) < 0 ? 0 : Math.fround(min - pad);
  const hi = max <= 0 && Math.fround(max + pad) > 0 ? 0 : Math.fround(max + pad);
  return { lo, hi };
}

/** About n round tick values from lo to hi. */
export function ticks(lo: number, hi: number, n: number): number[] {
  const span = hi - lo;
  if (!(span > 0) || n < 1) return [lo];
  const raw = span / n;
  const mag = 10 ** Math.floor(Math.log10(raw));
  const step = [1, 2, 5, 10].map((m) => m * mag).find((s) => s >= raw) ?? 10 * mag;
  const out: number[] = [];
  for (let v = Math.ceil(lo / step) * step; v <= hi + step * 1e-9; v += step) out.push(Math.abs(v) < step * 1e-9 ? 0 : v);
  return out;
}

/** Decimals that tell values a span apart: 3 significant digits of the span. */
export function decimals(span: number): number {
  if (!(span > 0) || !Number.isFinite(span)) return 3;
  return Math.max(0, Math.min(6, 2 - Math.floor(Math.log10(span))));
}

/** A value with its unit and no space: 1500us, 0.627A, 38.5°. */
export function formatValue(v: number, unit: string, span: number): string {
  if (!Number.isFinite(v)) return '--';
  const u = unit === 'deg' ? '\u00b0' : unit;
  const text = v.toFixed(decimals(span));
  // A value that rounds to zero reads 0, not -0.
  return (/^-0(\.0*)?$/.test(text) ? text.slice(1) : text) + u;
}

/** One pixel column of a trace: the rows on it and the range of their values. */
export interface Column { px: number; first: number; last: number; min: number; max: number; gap: boolean }

/**
 * A trace reduced to pixel columns: per column the first and last value of
 * its rows and their minimum and maximum, and whether rows are missing
 * before its first row.  Rows from just before x0 to just after x1, every row at x1 included, are
 * taken, so the lines run to the edges.  NaN values (empty cells before a
 * column's first number) are left out.
 */
export function traceColumns(d: Data, values: Float32Array, w: Window, width: number, threshold: number): Column[] {
  const out: Column[] = [];
  const span = w.x1 - w.x0;
  if (!(span > 0) || width < 1) return out;
  const i0 = Math.max(0, lowerBound(d.time, w.x0) - 1);
  const i1 = Math.min(d.count - 1, upperBound(d.time, w.x1));
  let cur: Column | null = null;
  let missing = false;
  for (let i = i0; i <= i1; i++) {
    if (gapBefore(d, i, threshold)) missing = true;
    const v = values[i]!;
    if (Number.isNaN(v)) continue;
    const px = Math.round(((d.time[i]! - w.x0) / span) * (width - 1));
    if (cur === null || px !== cur.px || missing) {
      cur = { px, first: v, last: v, min: v, max: v, gap: missing };
      out.push(cur);
      missing = false;
    } else {
      cur.last = v;
      if (v < cur.min) cur.min = v;
      if (v > cur.max) cur.max = v;
    }
  }
  return out;
}

/** The ranges of x where rows are missing, inside the window. */
export function gapRanges(d: Data, w: Window, threshold: number): Window[] {
  const out: Window[] = [];
  if (d.timeName === '') return out;
  const i0 = Math.max(1, lowerBound(d.time, w.x0));
  const i1 = Math.min(d.count - 1, upperBound(d.time, w.x1));
  for (let i = i0; i <= i1; i++) {
    if (gapBefore(d, i, threshold)) out.push({ x0: Math.max(w.x0, d.time[i - 1]!), x1: Math.min(w.x1, d.time[i]!) });
  }
  return out;
}

/** Minimum, maximum and mean of a series' rows from a to b, both included; NaN cells left out. */
export function stats(values: Float32Array, a: number, b: number): { min: number; max: number; mean: number; n: number } {
  let min = Infinity;
  let max = -Infinity;
  let sum = 0;
  let n = 0;
  for (let i = Math.min(a, b); i <= Math.max(a, b); i++) {
    const v = values[i];
    if (v === undefined || Number.isNaN(v)) continue;
    if (v < min) min = v;
    if (v > max) max = v;
    sum += v;
    n++;
  }
  return n > 0 ? { min, max, mean: sum / n, n } : { min: NaN, max: NaN, mean: NaN, n: 0 };
}

/** The first and last row inside the window, bounds included and rows of equal time all taken; null when none is. */
export function windowRows(time: Float32Array, w: Window): [number, number] | null {
  const a = lowerBound(time, w.x0);
  const b = upperBound(time, w.x1);
  return a <= b - 1 ? [a, b - 1] : null;
}

/** What a window of a run draws and lists: each lane's pixel columns and statistics, and the gaps. */
export interface WindowFigures {
  gaps: Window[];
  lanes: Map<number, { columns: Column[]; stats: ReturnType<typeof stats> }>;
}

/**
 * The window's figures, computed once for a run, window, width, gap
 * threshold and set of lanes and kept while only the cursor moves.
 * computed counts the computations.
 */
export class WindowCache {
  private key = '';
  private data: Data | null = null;
  private figs: WindowFigures | null = null;
  computed = 0;

  get(d: Data, w: Window, width: number, threshold: number, lanes: readonly number[]): WindowFigures {
    const key = `${w.x0}|${w.x1}|${width}|${threshold}|${lanes.join(',')}`;
    if (this.figs !== null && this.data === d && this.key === key) return this.figs;
    const rows = windowRows(d.time, w);
    const figs: WindowFigures = { gaps: gapRanges(d, w, threshold), lanes: new Map() };
    for (const k of lanes) {
      const values = d.values[k]!;
      figs.lanes.set(k, {
        columns: traceColumns(d, values, w, width, threshold),
        stats: rows === null ? { min: NaN, max: NaN, mean: NaN, n: 0 } : stats(values, rows[0], rows[1]),
      });
    }
    this.data = d;
    this.key = key;
    this.figs = figs;
    this.computed++;
    return figs;
  }
}

/** Hands out load numbers; only the newest load may change the page. */
export class Latest {
  private n = 0;
  begin(): number {
    return ++this.n;
  }
  isCurrent(token: number): boolean {
    return token === this.n;
  }
}
