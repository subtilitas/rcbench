// The files on the page: up to 4 runs of one kind, file 1 the reference.
// Each run is read whole (analysis, build of every numeric column, the XY
// marks, the figures' rows, the `info` cell); a view of them is the x
// each row stands at, the traces it is drawn in, the lanes shown and the
// scales every visible file shares.  Pure functions; the page and the
// canvas take their numbers from here.

import { LOG_MAX_COLUMNS, type PresetId } from './gen/tables.ts';
import { type Analysis, type Data, type Err, analyse, build } from './reader/csv.ts';
import { cellNum, cellOf, eachRow } from './reader/cells.ts';
import { fieldsFind } from './reader/fields.ts';
import { INFO_HEAD, INFO_KEYS, type Info, emptyInfo, infoClean, infoParse } from './reader/info.ts';
import { ieq, parseWith } from './reader/numbers.ts';
import { presetGet, presetMatch, presetPicks } from './reader/presets.ts';
import { FIG_ROWS, MARKS_ROWS, type Mark, type MarkSet, ROW_TICK, ROW_WARN, TRACE_NONE, marksRead, traceOf } from './plot/marks.ts';
import { type Sweep, sweepSplit } from './plot/sweep.ts';
import { type Window, WindowCache, gapMs, nextFloat, positiveMedianDt, stats, windowRows } from './plot/view.ts';
import { US, VOLT, unitFactor } from './reader/units.ts';

/** The most rows the viewer reads of one file. */
export const VIEWER_MAX_ROWS = 1_000_000;
/** The most files a comparison holds, the reference included. */
export const MAX_FILES = 4;
/** Set voltages further apart than this differ, V (LC_VOLT_APART). */
export const VOLT_APART = Math.fround(0.1);

/**
 * A file read for the page: its name and text, the analysis and data, the preset, the markers, the
 * `info`, the set voltage, the threshold, whether it is shown, the sweep and the window cache.
 */
export interface Run {
  name: string; text: string; an: Analysis; data: Data; preset: PresetId; picks: number;
  marks: Partial<Record<PresetId, MarkSet>>; info: Info; hasInfo: boolean;
  setV: number; threshold: number; visible: boolean;
  /** LIMIT, SERVO: the pulse range of the rows the figures use (log_fig_range()), in us; undefined until the figures' code is loaded, null without one. */
  figRange?: [number, number] | null;
  /** A SERVO run's direction split and period over its pulse (log_sweep.c); null for another kind. */
  sweep: Sweep | null;
  /** The time window's traces, gaps and statistics, kept while only the cursor moves. */
  cache: WindowCache;
}

/** The kind two files must share to be compared: RUDDER AUTO's two presets are one kind. */
export const kindOf = (p: PresetId): string => (p.startsWith('RUDDR') ? 'RUDDR' : p === 'SERVO_PULSE' ? 'SERVO' : p);

/** A file's first `set` in V (its unit by VOLT, as log_fig_read.c); NaN without one or in a unit that is no voltage. */
function firstSet(text: string, an: Analysis): number {
  const c = fieldsFind(an, 'set', true);
  let v = NaN;
  if (c < 0) return v;
  const k = an.columns[c]!.mixedUnits ? null : unitFactor(an.columns[c]!.unit, VOLT);
  if (k === null) return v;
  eachRow(text, an, (_, cells) => {
    const s0 = cellOf(cells, c);
    const p = s0 === '' ? null : parseWith(s0, an.convention);
    v = p === null ? NaN : Math.fround(p * k);
    return Number.isNaN(v);
  });
  return v;
}

/**
 * The `info` cell of the first data row; an AUTOMATIC TEST's `meter` and
 * `angle source` columns fill meter and angle where the cell has none, as
 * log_fig_read() does.
 */
function readInfo(text: string, an: Analysis, preset: PresetId): { ok: boolean; info: Info } {
  const c = fieldsFind(an, INFO_HEAD, false);
  const cm = preset === 'ATEST' ? fieldsFind(an, 'meter', false) : -1;
  const ca = preset === 'ATEST' ? fieldsFind(an, 'angle source', false) : -1;
  let out = { ok: false, info: emptyInfo() };
  let meter = '';
  let angle = '';
  eachRow(text, an, (row, cells) => {
    if (row === 0 && c >= 0) out = infoParse(cellOf(cells, c));
    if (meter === '' && cellOf(cells, cm) !== '') meter = infoClean(cellOf(cells, cm), INFO_KEYS.meter);
    if (angle === '' && cellOf(cells, ca) !== '') angle = infoClean(cellOf(cells, ca), INFO_KEYS.angle);
    return (cm >= 0 && meter === '') || (ca >= 0 && angle === '');
  });
  if (out.info.meter === '') out.info.meter = meter;
  if (out.info.angle === '') out.info.angle = angle;
  return out;
}

/** The kinds TABLE has figures for: LIMIT RUN, AUTOMATIC TEST, SERVO (log_fig_kind_ok()). */
export const tableKind = (p: PresetId): boolean => p === 'LIMIT' || p === 'ATEST' || p === 'SERVO';

/** Read one file: its analysis, every numeric column (the preset's first), marks, figures and info. */
export function readRun(name: string, text: string): { err: Err; run: Run | null } {
  const { err, an } = analyse(text, { maxRows: VIEWER_MAX_ROWS });
  if (err !== 'OK') return { err, run: null };
  const preset = presetMatch(an, name);
  const picks = presetPicks(preset, an, LOG_MAX_COLUMNS);
  const rest = an.columns.map((_, c) => c).filter((c) => !picks.includes(c));
  const { err: berr, data } = build(text, an, [...picks, ...rest], LOG_MAX_COLUMNS);
  if (data === null) return { err: berr, run: null };
  const marks: Partial<Record<PresetId, MarkSet>> = {};
  const ids: PresetId[] = preset === 'LIMIT' ? ['LIMIT'] : preset.startsWith('RUDDR') ? ['RUDDR_SEARCH', 'RUDDR_STEPS'] : [];
  for (const id of ids) marks[id] = marksRead(text, an, id);
  let sweep: Sweep | null = null;
  if (preset === 'SERVO') {
    // SERVO_PULSE: the rising rows trace 0, the falling ones trace 1, each reversal's row a turn.
    const pi = data.fields.findIndex((f) => ieq(f.name, 'pulse'));
    const row = new Uint8Array(data.count).fill(TRACE_NONE);
    // Classed from the cells as read: an empty cell is NaN, in no trace (the drawn series holds the value before).
    if (pi >= 0) {
      const col = data.fields[pi]!.column;
      const x = new Float32Array(data.count).fill(NaN);
      eachRow(text, an, (i, cells) => {
        if (i >= data.count) return false;
        x[i] = cellNum(an, cellOf(cells, col));
        return true;
      });
      sweep = sweepSplit(x, data.timeName !== '' ? data.time : null, data.count, row);
    }
    marks.SERVO_PULSE = {
      rows: data.count, cut: false, row, marks: [], dropped: 0,
      traces: [{ search: 0, side: 0, dashed: false, points: false }, { search: 0, side: 0, dashed: false, points: false }],
    };
  }
  const info = readInfo(text, an, preset);
  return {
    err: 'OK',
    run: {
      name, text, an, data, preset, picks: picks.filter((c) => an.columns[c]!.numeric && c !== an.timeIndex).length,
      marks, info: info.info, hasInfo: info.ok, setV: firstSet(text, an),
      threshold: gapMs(data), visible: true, cache: new WindowCache(), sweep,
    },
  };
}

/** A run's `pulse` unit: its factor to us (US, as log_fig_read.c), null for a unit that is no time; '' and 1 without the column. */
export function pulseUnit(r: Run): { unit: string; k: number | null } {
  const f = r.data.fields.find((x) => ieq(x.name, 'pulse'));
  if (f === undefined) return { unit: '', k: 1 };
  return { unit: f.unit, k: f.mixedUnits ? null : unitFactor(f.unit, US) };
}

/** Why a run cannot join a comparison: null when it can; UNIT for a pulse whose unit does not convert to file 1's. */
export function joinRefusal(runs: readonly Run[], r: Run): 'FULL' | 'KIND' | 'UNIT' | null {
  if (runs.length === 0) return null;
  if (runs.length >= MAX_FILES) return 'FULL';
  const k = kindOf(runs[0]!.preset);
  if (k === 'NONE' || kindOf(r.preset) !== k) return 'KIND';
  const a = pulseUnit(runs[0]!);
  const b = pulseUnit(r);
  // Both in a unit of time (us, ms) convert; two equal units of another kind compare as they are.
  return (a.k !== null && b.k !== null) || a.unit === b.unit ? null : 'UNIT';
}

/** The lanes a view shows first: an XY preset's series by log_preset_picks() (channel columns as `ch1 current` included), else a time file's preset columns or its first 4. */
export function firstLanes(r: Run, preset: PresetId): number[] {
  const p = presetGet(preset);
  const x = p !== null && p.plot === 'XY' ? p.x : '';
  const notX = (k: number): boolean => x === '' || !ieq(r.data.fields[k]!.name, x);
  if (p !== null && p.plot === 'XY') {
    const cols = presetPicks(preset, r.an, LOG_MAX_COLUMNS);
    const out = cols.map((c) => r.data.fields.findIndex((f) => f.column === c)).filter((k) => k >= 0 && notX(k));
    if (out.length > 0) return out;
  }
  const first = r.picks > 0 ? r.picks : Math.min(4, r.data.fields.length);
  return r.data.fields.map((_, k) => k).slice(0, first).filter(notX);
}

/** What a comparison marks on a file unlike the reference: another meter, angle source, set voltage. */
export function differs(ref: Run, r: Run): ('METER' | 'ANGLE' | 'VOLT')[] {
  const out: ('METER' | 'ANGLE' | 'VOLT')[] = [];
  const a = ref.info;
  const b = r.info;
  if (a.meter !== '' && b.meter !== '' && a.meter !== b.meter) out.push('METER');
  if (a.angle !== '' && b.angle !== '' && a.angle !== b.angle) out.push('ANGLE');
  if (Number.isFinite(ref.setV) && Number.isFinite(r.setV) && Math.abs(Math.fround(ref.setV - r.setV)) > VOLT_APART) out.push('VOLT');
  return out;
}

/** How the files are drawn: the view preset (a RUDDER AUTO tab; SERVO_PULSE for a SERVO file's X AXIS PULSE). */
export interface ViewMode { preset: PresetId }

/** The view preset is an XY plot over its x column. */
export const isXY = (m: ViewMode): boolean => presetGet(m.preset)?.plot === 'XY';
/** A SERVO file's x axis may be the pulse (X AXIS): the SERVO_PULSE preset. */
export const canPulse = (p: PresetId): boolean => p === 'SERVO' || p === 'SERVO_PULSE';

/** A field of a run by its name, case folded; -1 without. */
export const fieldOf = (r: Run, name: string): number => r.data.fields.findIndex((f) => ieq(f.name, name));

/**
 * A lane's field in a run: the column of the same name, case folded, and
 * the same unit; -1 without.  RUDDER AUTO writes `measured (deg)` and
 * `measured (mm)`: each unit is a lane of its own.
 */
export const laneField = (r: Run, lane: { name: string; unit: string }): number =>
  r.data.fields.findIndex((f) => ieq(f.name, lane.name) && f.unit === lane.unit);

/** The x column's name of a view, '' for time. */
export function xName(m: ViewMode): string {
  return isXY(m) ? presetGet(m.preset)!.x : '';
}

/** One run's rows as a view draws them: x of each row, its trace (TRACE_NONE: not drawn), the traces' looks. */
export interface Layout {
  x: Float32Array; trace: Uint8Array;
  /** An XY view's row bits (trace, ROW_WARN, ROW_TICK, ROW_TURN) that log_link_step() joins rows by; null on a time view. */
  bits: Uint8Array | null;
  /** Each trace: dashed (LIMIT's later searches), points (RUDDER AUTO's verifies), thin (a SERVO run's falling rows). */
  traces: { dashed: boolean; points: boolean; thin: boolean }[];
  marks: Mark[]; warn: Uint8Array | null; tick: Uint8Array | null; time: boolean;
}

/** The index of the rising trace of a SERVO run. */
export const RISE = 0;
/** The index of the falling trace of a SERVO run. */
export const FALL = 1;

/** A pulse to us by factor k; 7 digits, a float's, keep 1.55ms at 1550us. */
const toUs = (v: number, k: number): number => Math.fround(Number((v * k).toPrecision(7)));

/** layoutOf(): where each row of a run stands in a view. */
export function layoutOf(r: Run, m: ViewMode): Layout {
  const n = r.data.count;
  const trace = new Uint8Array(n);
  if (isXY(m)) {
    // SERVO_PULSE is a SERVO file's view: its marks are read with the file.
    const mk = r.marks[m.preset];
    const xi = fieldOf(r, presetGet(m.preset)!.x);
    let x = xi >= 0 ? r.data.values[xi]! : new Float32Array(n).fill(NaN);
    // A pulse in ms is drawn in us, as the figures read it; 7 digits, a float's, keep 1.55ms at 1550us.
    const k = presetGet(m.preset)!.x === 'pulse' ? pulseUnit(r).k : 1;
    if (k !== null && k !== 1) x = x.map((v) => toUs(v, k));
    const bits = new Uint8Array(n);
    const warn = new Uint8Array(n);
    const tick = new Uint8Array(n);
    for (let i = 0; i < n; i++) {
      // A row whose x cell is empty is in no trace; the build repeats the cell before it.
      trace[i] = mk !== undefined ? traceOf(mk, i) : TRACE_NONE;
      bits[i] = mk !== undefined && i < mk.row.length ? mk.row[i]! : TRACE_NONE;
      warn[i] = bits[i]! & ROW_WARN ? 1 : 0;
      tick[i] = bits[i]! & ROW_TICK ? 1 : 0;
    }
    const pulse = m.preset === 'SERVO_PULSE';
    return {
      x, trace, bits,
      traces: (mk?.traces ?? []).map((t, k) => ({ dashed: t.dashed, points: t.points, thin: pulse && k === FALL })),
      // The markers stand on the same axis: a pulse in ms moves them to us too.
      // marksRead() gives END POINT in the pulse's unit: every vertical marker and a level's ends take its factor.
      marks: (mk?.marks ?? []).map((mm) => (k === null || k === 1 ? mm
        : { ...mm, at: mm.level ? mm.at : toUs(mm.at, k), x0: toUs(mm.x0, k), x1: toUs(mm.x1, k) })),
      warn, tick, time: false,
    };
  }
  return { x: r.data.time, trace, bits: null, traces: [{ dashed: false, points: false, thin: false }], marks: [], warn: null, tick: null, time: true };
}

/** The x range of a layout's drawn rows; null without one. */
export function drawnRange(l: Layout): [number, number] | null {
  if (l.time) {
    const n = l.x.length;
    return n > 0 ? [l.x[0]!, l.x[n - 1]!] : null;
  }
  let lo = Infinity;
  let hi = -Infinity;
  for (let i = 0; i < l.x.length; i++) {
    const v = l.x[i]!;
    if (l.trace[i] === TRACE_NONE || !Number.isFinite(v)) continue;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  return lo <= hi ? [lo, hi] : null;
}

/** settle() of log_graph_xy.c: a value alone 1 each way; padded 6% each way, never across zero. */
export function settle(lo: number, hi: number, pad: boolean): { lo: number; hi: number } {
  if (!(lo <= hi)) return { lo: 0, hi: 1 };
  if (!(hi > lo)) {
    // Past 2^24 one either way rounds back to the value: the floats next to it keep a span.
    const a = Math.fround(lo - 1);
    const b = Math.fround(hi + 1);
    return b > a ? { lo: a, hi: b } : { lo: nextFloat(a, -1), hi: nextFloat(b, 1) };
  }
  if (!pad) return { lo, hi };
  const p = Math.fround(Math.fround(hi - lo) * Math.fround(0.06));
  return {
    lo: lo >= 0 && Math.fround(lo - p) < 0 ? 0 : Math.fround(lo - p),
    hi: hi <= 0 && Math.fround(hi + p) > 0 ? 0 : Math.fround(hi + p),
  };
}

/** The x range of the view: the union of the visible files' drawn rows and, with one file open, its vertical marks. */
export function xRange(runs: readonly Run[], lays: readonly Layout[]): Window {
  let lo = Infinity;
  let hi = -Infinity;
  const single = runs.length === 1;
  runs.forEach((r, k) => {
    if (!r.visible) return;
    const d = drawnRange(lays[k]!);
    if (d !== null) {
      lo = Math.min(lo, d[0]);
      hi = Math.max(hi, d[1]);
    }
    if (single) for (const mk of lays[k]!.marks) if (!mk.level) { lo = Math.min(lo, mk.at); hi = Math.max(hi, mk.at); }
  });
  if (!(lo <= hi)) return { x0: 0, x1: 1 };
  if (!(hi > lo)) return { x0: lo - 0.5, x1: lo + 0.5 };
  return { x0: lo, x1: hi };
}

/** The matched range: the x every visible file covers; null when they do not overlap. */
export function matchedRange(runs: readonly Run[], lays: readonly Layout[], m?: ViewMode): [number, number] | null {
  // Over the pulse of LIMIT and SERVO files the range is the figures' (log_fig_matched()): the rows they use.
  if (m !== undefined && (m.preset === 'LIMIT' || m.preset === 'SERVO_PULSE')) {
    const shown = runs.filter((r) => r.visible);
    if (shown.length > 0 && shown.every((r) => r.figRange !== undefined)) {
      let lo = -Infinity;
      let hi = Infinity;
      for (const r of shown) {
        if (r.figRange === null || r.figRange === undefined) return null;
        lo = Math.max(lo, r.figRange[0]);
        hi = Math.min(hi, r.figRange[1]);
      }
      return lo <= hi ? [lo, hi] : null;
    }
  }
  let lo = -Infinity;
  let hi = Infinity;
  let n = 0;
  runs.forEach((r, k) => {
    if (!r.visible) return;
    const d = drawnRange(lays[k]!);
    if (d === null) {
      lo = Infinity;
      return;
    }
    lo = Math.max(lo, d[0]);
    hi = Math.min(hi, d[1]);
    n++;
  });
  return n > 0 && lo <= hi ? [lo, hi] : null;
}

/** The narrowest window: 8 rows of the reference at its median step in x, or the whole range when narrower. */
export function minSpanOf(r: Run, l: Layout, full: Window): number {
  const steps: number[] = [];
  for (let i = 1; i < l.x.length && steps.length < 4096; i++) {
    if (l.trace[i] === TRACE_NONE || l.trace[i] !== l.trace[i - 1]) continue;
    const d = Math.abs(l.x[i]! - l.x[i - 1]!);
    if (d > 0 && Number.isFinite(d)) steps.push(d);
  }
  steps.sort((a, b) => a - b);
  // A time run's median over the intervals in which time moves (positiveMedianDt()), as G1's zoom floor.
  const med = l.time ? (r.data.timeName !== '' ? positiveMedianDt(r.data) : 1) : steps[(steps.length - 1) >> 1] ?? 0;
  const span = 7 * (med > 0 ? med : 1);
  return Math.min(span, full.x1 - full.x0);
}

/** A lane's scale over every visible file: drawn rows only on an XY view, and with one file open its levels. */
export function laneScale(runs: readonly Run[], lays: readonly Layout[], lane: { name: string; unit: string }): { lo: number; hi: number } {
  let lo = Infinity;
  let hi = -Infinity;
  const single = runs.length === 1;
  runs.forEach((r, k) => {
    if (!r.visible) return;
    const f = laneField(r, lane);
    if (f < 0) return;
    const l = lays[k]!;
    if (l.time) {
      const fd = r.data.fields[f]!;
      if (Number.isFinite(fd.min)) lo = Math.min(lo, fd.min);
      if (Number.isFinite(fd.max)) hi = Math.max(hi, fd.max);
    } else {
      const v = r.data.values[f]!;
      for (let i = 0; i < v.length; i++) {
        const y = v[i]!;
        if (l.trace[i] === TRACE_NONE || !Number.isFinite(y)) continue;
        if (y < lo) lo = y;
        if (y > hi) hi = y;
      }
    }
    if (single) {
      for (const mk of l.marks) {
        if (mk.level && mk.column === r.data.fields[f]!.column) {
          lo = Math.min(lo, mk.at);
          hi = Math.max(hi, mk.at);
        }
      }
    }
  });
  return settle(lo, hi, true);
}

/** The row of a layout nearest x among its drawn rows; -1 without one.  Time rows are sorted; XY rows are searched. */
export function nearestRow(l: Layout, x: number): number {
  if (l.time) {
    const t = l.x;
    if (t.length === 0) return -1;
    let lo = 0;
    let hi = t.length;
    while (lo < hi) {
      const mid = (lo + hi) >> 1;
      if (t[mid]! < x) lo = mid + 1;
      else hi = mid;
    }
    if (lo <= 0) return 0;
    if (lo >= t.length) return t.length - 1;
    return x - t[lo - 1]! <= t[lo]! - x ? lo - 1 : lo;
  }
  let best = -1;
  let bd = Infinity;
  for (let i = 0; i < l.x.length; i++) {
    if (l.trace[i] === TRACE_NONE || !Number.isFinite(l.x[i]!)) continue;
    const d = Math.abs(l.x[i]! - x);
    if (d < bd) {
      bd = d;
      best = i;
    }
  }
  return best;
}

/** The next drawn row from i in direction dir (+1 or -1), i itself at an end; -1 without a drawn row. */
export function stepRow(l: Layout, i: number, dir: number, count = 1): number {
  let at = i;
  for (let s = 0; s < count; s++) {
    let j = at + dir;
    while (j >= 0 && j < l.x.length && (l.trace[j] === TRACE_NONE || !Number.isFinite(l.x[j]!))) j += dir;
    if (j < 0 || j >= l.x.length) break;
    at = j;
  }
  return at;
}

/** The first drawn row; -1 without one. */
export const firstRow = (l: Layout): number => stepRow(l, -1, 1);

/** Minimum, maximum and mean of a lane's values over the drawn rows in the window, both ends included. */
export function statsInView(l: Layout, values: Float32Array, w: Window): { min: number; max: number; mean: number; n: number } {
  if (l.time) {
    const rows = windowRows(l.x, w);
    return rows === null ? { min: NaN, max: NaN, mean: NaN, n: 0 } : stats(values, rows[0], rows[1]);
  }
  let min = Infinity;
  let max = -Infinity;
  let sum = 0;
  let n = 0;
  for (let i = 0; i < l.x.length; i++) {
    const x = l.x[i]!;
    const v = values[i]!;
    if (l.trace[i] === TRACE_NONE || !(x >= w.x0 && x <= w.x1) || Number.isNaN(v)) continue;
    if (v < min) min = v;
    if (v > max) max = v;
    sum += v;
    n++;
  }
  return n > 0 ? { min, max, mean: sum / n, n } : { min: NaN, max: NaN, mean: NaN, n: 0 };
}
/**
 * The rows a file's figures and its XY graph take, as the panel takes them:
 * TABLE's figures the first LOG_FIG_ROWS (4096), the XY traces and markers
 * the first LOG_MARKS_ROWS (2048); null where the file is within the limit.
 */
export function rowsUsed(r: Run, p: PresetId): { rows: number; figRows: number | null; xyRows: number | null } {
  const rows = r.an.rowCount;
  return {
    rows,
    figRows: tableKind(r.preset) && rows > FIG_ROWS ? FIG_ROWS : null,
    xyRows: r.marks[p]?.cut === true ? MARKS_ROWS : null,
  };
}
