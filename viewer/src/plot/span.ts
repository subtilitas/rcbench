// The figures between two cursors, both rows included: a series' values at
// A and B and their difference, its minimum, maximum, mean, peak to peak
// and slope, a current's charge and, with the voltage of its source, the
// energy and the mean power.  Every rule stands here alone and is the
// panel's (shared/logfile/log_meas.c); the page and the PNG file only
// write the figures down.  Pure functions over a build.

import { METER_SOURCES, NO_CHARGE } from '../gen/tables.ts';
import type { Data } from '../reader/csv.ts';
import { ieq } from '../reader/numbers.ts';
import { AMP, VOLT, type Units, unitFactor } from '../reader/units.ts';
import { gapBefore } from './view.ts';

/** Whether a row counts. */
export type Use = (row: number) => boolean;

/** An XY graph's rows: each row's x, and the rows it draws. */
export interface Drawn { x: Float32Array; use: Use }

/** A series between the cursors; NaN is a figure that does not exist. */
export interface SeriesSpan {
  a: number; b: number; diff: number;
  min: number; max: number; mean: number; pp: number;
  /** (B-A)/(tB-tA), in the series' unit a second. */
  slope: number;
  /** Rows with a number. */
  n: number;
}

/** A sum of trapezoids: the figure, the time it covers in s, and whether a gap was left out. */
export interface Area { value: number; seconds: number; gaps: boolean }

/** A row of a field holds a number of its own: not the one before it repeated for a cell without one. */
export const hasNumber = (d: Data, field: number, row: number): boolean =>
  row >= 0 && row < d.count && d.held[field]?.[row] !== 1 && Number.isFinite(d.values[field]![row]!);

/** The value of a field at a row; NaN where its cell has no number. */
export const valueAt = (d: Data, field: number, row: number): number =>
  hasNumber(d, field, row) ? d.values[field]![row]! : NaN;

/** B less A in seconds; NaN for a file without a time column. */
export const spanSeconds = (d: Data, a: number, b: number): number =>
  d.timeName !== '' && a >= 0 && b >= 0 ? d.time[b]! - d.time[a]! : NaN;

/** The reciprocal of a distance in time, Hz; NaN at a distance of 0 and without a time. */
export const spanHz = (seconds: number): number => (seconds !== 0 && Number.isFinite(seconds) ? 1 / Math.abs(seconds) : NaN);

/**
 * A field's figures between rows a and b, whichever comes first.  Over the time the rows between
 * are those of the file's order; on an XY graph (`xy`) every row drawn whose x lies from A's to
 * B's, both included, wherever it stands in the file.  `timed` false gives no slope.
 */
export function seriesSpan(d: Data, field: number, a: number, b: number, xy: Drawn | null, timed: boolean): SeriesSpan {
  const va = valueAt(d, field, a);
  const vb = valueAt(d, field, b);
  let min = Infinity;
  let max = -Infinity;
  let sum = 0;
  let n = 0;
  if (a >= 0 && b >= 0) {
    const [x0, x1] = xy === null ? [0, 0] : [Math.min(xy.x[a]!, xy.x[b]!), Math.max(xy.x[a]!, xy.x[b]!)];
    const last = xy === null ? Math.max(a, b) : d.count - 1;
    for (let i = xy === null ? Math.min(a, b) : 0; i <= last; i++) {
      if ((xy !== null && !(xy.x[i]! >= x0 && xy.x[i]! <= x1 && xy.use(i))) || !hasNumber(d, field, i)) continue;
      const v = d.values[field]![i]!;
      if (v < min) min = v;
      if (v > max) max = v;
      sum += v;
      n++;
    }
  }
  const dt = timed ? spanSeconds(d, a, b) : NaN;
  const some = n > 0;
  return {
    a: va, b: vb, diff: vb - va,
    min: some ? min : NaN, max: some ? max : NaN, mean: some ? sum / n : NaN, pp: some ? max - min : NaN,
    slope: dt !== 0 ? (vb - va) / dt : NaN, n,
  };
}

/**
 * The trapezoids of fn(row) over the time from row a to row b, in fn's unit times seconds.
 * Rows of one time are one instant.  A trapezoid joins one number to the next;
 * it is left out where an instant between the two holds no number and where the step in time
 * breaks the graph's line: that is a gap.  Null when nothing is covered or the file has no time.
 */
function area(d: Data, a: number, b: number, threshold: number, holds: Use, fn: (row: number) => number): Area | null {
  if (d.timeName === '' || a < 0 || b < 0) return null;
  const t = d.time;
  const [lo, hi] = [Math.min(a, b), Math.max(a, b)];
  let value = 0;
  let seconds = 0;
  let gaps = false;
  let prev = -1;
  for (let i = lo; i <= hi; i++) {
    if (i > lo && gapBefore(d, i, threshold)) {
      gaps = true;
      prev = -1;
    }
    if (i === lo || t[i]! > t[i - 1]!) {
      // A new instant: a number in any of its rows is enough.
      let any = false;
      for (let j = i; j <= hi && !any && !(t[j]! > t[i]!); j++) any = holds(j);
      if (!any) {
        gaps = true;
        prev = -1;
      }
    }
    if (!holds(i)) continue;
    if (prev >= 0) {
      const dt = t[i]! - t[prev]!;
      value += 0.5 * (fn(prev) + fn(i)) * dt;
      seconds += dt;
    }
    prev = i;
  }
  return seconds > 0 ? { value, seconds, gaps } : null;
}

/** The sources whose current and voltage the firmware writes as a pair, `<source>current` and `<source>voltage`. */
const SOURCE_RE = new RegExp(`^(${METER_SOURCES.map((s) => s.replaceAll('#', '\\d+').replaceAll('@', '[0-9a-f]')).join('|')})current$`, 'i');
const NO_CHARGE_RE = new RegExp(`^(${NO_CHARGE.map((s) => s.replace('*', '.+')).join('|')})$`, 'i');

/** The factor of a field's unit; null for a unit not in the table, for none and for cells in several. */
const factorOf = (d: Data, field: number, units: Units): number | null => {
  const f = d.fields[field]!;
  return f.mixedUnits || f.unit === '' ? null : unitFactor(f.unit, units);
};

/** A field's factor to A when a charge comes from it: a unit of current and no name of NO_CHARGE; else null. */
export const ampFactor = (d: Data, field: number): number | null =>
  (NO_CHARGE_RE.test(d.fields[field]!.name) ? null : factorOf(d, field, AMP));

/** The field of the voltage of a current's source, with its factor to V; null for a name not in METER_SOURCES or without that voltage. */
export function voltageOf(d: Data, field: number): { field: number; k: number } | null {
  const source = ampFactor(d, field) === null ? null : SOURCE_RE.exec(d.fields[field]!.name);
  if (source === null) return null;
  for (let j = 0; j < d.fields.length; j++) {
    const k = ieq(d.fields[j]!.name, `${source[1]!}voltage`) ? factorOf(d, j, VOLT) : null;
    if (k !== null) return { field: j, k };
  }
  return null;
}

/** The charge of a current from row a to row b, in mAh; a negative current counts negative. */
export function charge(d: Data, field: number, a: number, b: number, threshold: number): Area | null {
  const k = ampFactor(d, field);
  const v = d.values[field]!;
  const s = k === null ? null : area(d, a, b, threshold, (i) => hasNumber(d, field, i), (i) => v[i]!);
  return s === null ? null : { ...s, value: (s.value * k!) / 3.6 };
}

/** The energy in Wh and the mean power in W of a current and its source's voltage, over the time that holds both; null without that voltage. */
export function energy(d: Data, field: number, a: number, b: number, threshold: number): (Area & { watts: number }) | null {
  const k = ampFactor(d, field);
  const u = voltageOf(d, field);
  if (k === null || u === null) return null;
  const [amp, volt] = [d.values[field]!, d.values[u.field]!];
  const s = area(d, a, b, threshold, (i) => hasNumber(d, field, i) && hasNumber(d, u.field, i), (i) => volt[i]! * amp[i]!);
  if (s === null) return null;
  const joule = s.value * k * u.k;
  return { ...s, value: joule / 3600, watts: joule / s.seconds };
}

// Half a last digit under each power of ten: 9.996 reads 10.0.
const UNDER = [99.95, 9.995, 0.0995, 0.00995, 0.000995, 0.0000995];

/**
 * A measured figure in the decimals its size needs (log_meas_text()): none from 100 on, 1 from 10,
 * 2 from 0.1, one more for each further power of ten, 6 at most, by the size it reads
 * as; `---` for none.
 */
export function measText(v: number, unit: string): string {
  if (!Number.isFinite(v)) return '---';
  const size = Math.abs(v);
  let d = 0;
  while (size > 0 && d < 6 && size < UNDER[d]!) d++;
  let text = size.toFixed(d);
  // C rounds an exact half to the even digit, toFixed() up.
  if (/^50*$/.test(size.toFixed(d + 40).slice(d === 0 ? text.length + 1 : text.length)) && /[13579]$/.test(text)) {
    text = (Number(text) - 10 ** -d).toFixed(d);
  }
  return (v < 0 && Number(text) !== 0 ? '-' : '') + text + unit;
}
