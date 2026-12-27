// What the text and flag columns of an XY file add to its graph: the trace
// each row belongs to, the rows drawn in the warning colour or with a
// write's tick, and the vertical and horizontal markers.  The XY part of
// shared/logfile/log_marks.c, row for row:
//
// | Preset | Traces | Markers |
// | --- | --- | --- |
// | LIMIT | one a pair of `search` (1 to 3) and `side`; search 1 solid, 2 and 3 dashed | CENTER, BOUND, END POINT, LAST; FREE and THRESHOLD levels of `current` |
// | RUDDR_SEARCH | the SEARCH rows, a new trace where the pulse turns back | CENTER, END POINT a side, LAST |
// | RUDDR_STEPS | the STEP rows a trace a `side (us)`; the VERIFY rows one trace of points | none; WARN where `within` is 0, TICK where `write` is above 0 |

import type { PresetId } from '../gen/tables.ts';
import type { Analysis } from '../reader/csv.ts';
import { cellNum, cellOf, eachRow } from '../reader/cells.ts';
import { fieldsFind } from '../reader/fields.ts';
import { presetGet } from '../reader/presets.ts';
import { AMP, US, type Units, unitFactor } from '../reader/units.ts';

/** The most markers of a file; more are counted in `dropped` (LOG_MARKS_MAX). */
export const MARKS_MAX = 256;
/** The most traces of a file; a row beyond them joins none (LOG_TRACES_MAX). */
export const TRACES_MAX = 14;
/** The most rows the markers read of a file; later rows are cut (LOG_MARKS_ROWS). */
export const MARKS_ROWS = 2048;
/** LOG_FIG_ROWS: the rows TABLE's figures take (log_fig.h); here so the page names them without the figures' code. */
export const FIG_ROWS = 4096;
/** A row in no trace. */
export const TRACE_NONE = 0x0f;
/** The row bit of a row whose `within` cell is 0. */
export const ROW_WARN = 0x10;
/** The row bit of a row whose `write` cell is above 0. */
export const ROW_TICK = 0x20;
/** A SERVO run's row that reverses: joined from the last row drawn of any trace (log_sweep.c). */
export const ROW_TURN = 0x40;

/** The kind of a marker: center, bound, end, last, free or threshold. */
export type MarkKind = 'CENTER' | 'BOUND' | 'END' | 'LAST' | 'FREE' | 'THRESHOLD';
/** The side of a LIMIT search: none, low or high. */
export type Side = 0 | 1 | 2;
/** The side of a search that runs from the low end. */
export const SIDE_LOW: Side = 1;
/** The side of a search that runs from the high end. */
export const SIDE_HIGH: Side = 2;

/** One marker: a vertical line at `at`, or a level of value `at` from x0 to x1 in column `column`. */
export interface Mark { kind: MarkKind; level: boolean; column: number; at: number; x0: number; x1: number }
/**
 * A trace of a file: the search it belongs to, its side, whether it is drawn dashed and whether it
 * is drawn as points.
 */
export interface Trace { search: number; side: Side; dashed: boolean; points: boolean }
/**
 * levelRefused: the `free` or `threshold` column whose unit does not convert
 * to `current`'s; FREE and THRESHOLD are then left out.
 */
export interface MarkSet {
  rows: number; cut: boolean; row: Uint8Array; traces: Trace[]; marks: Mark[]; dropped: number;
  levelRefused?: { column: string; unit: string };
}

interface SideState { any: boolean; ext: number; bound: boolean; bpulse: number; haveEnd: boolean; end: number; level: boolean; freeA: number; thrA: number }
const newSide = (): SideState => ({ any: false, ext: 0, bound: false, bpulse: 0, haveEnd: false, end: 0, level: false, freeA: 0, thrA: 0 });

type RowKind = 'OTHER' | 'STEP' | 'VERIFY' | 'SEARCH';

/** log_marks_read() for an XY preset; a time preset leaves every row in trace 0 and sets no marker. */
export function marksRead(text: string, an: Analysis, id: PresetId): MarkSet {
  const mk: MarkSet = { rows: 0, cut: false, row: new Uint8Array(Math.min(an.rowCount, MARKS_ROWS)), traces: [], marks: [], dropped: 0 };
  const p = presetGet(id);
  const find = (name: string, numeric = false): number => fieldsFind(an, name, numeric);
  const c = {
    x: p !== null ? find(p.x) : -1, search: find('search'), side: find('side'), state: find('state'), free: find('free'),
    thr: find('threshold'), end: find('end point'), cur: find('current', true), kind: find('kind'), write: find('write'),
    within: find('within'),
  };
  const add = (m: Mark): void => {
    if (mk.marks.length >= MARKS_MAX) mk.dropped++;
    else mk.marks.push(m);
  };
  const line = (kind: MarkKind, x: number): void => add({ kind, level: false, column: -1, at: x, x0: x, x1: x });
  const addTrace = (t: Trace): number => {
    if (mk.traces.length >= TRACES_MAX) return TRACE_NONE;
    mk.traces.push(t);
    return mk.traces.length - 1;
  };
  const num = (s: string): number => cellNum(an, s);
  // A column's values in another column's unit (log_fig_read.c's tables): null when either unit is
  // not in the table; 1 for a column the file lacks.  A file in the panel's units takes factor 1.
  const unitK = (col: number, units: Units): number | null => {
    if (col < 0) return 1;
    const cl = an.columns[col]!;
    return cl.mixedUnits ? null : unitFactor(cl.unit, units);
  };
  const ratio = (from: number, to: number, units: Units): number | null => {
    const a = unitK(from, units);
    const b = unitK(to, units);
    return a === null || b === null ? null : a / b;
  };
  const conv = (v: number, k: number): number => (k === 1 || Number.isNaN(v) ? v : Math.fround(Number((v * k).toPrecision(7))));
  // END POINT (`end point`, RUDDER AUTO's `side`) in the pulse's unit, so it compares with the center.
  const kEnd = ratio(id === 'LIMIT' ? c.end : c.side, c.x, US) ?? 1;
  // FREE and THRESHOLD in `current`'s unit, the column they are drawn in.
  const kFree = ratio(c.free, c.cur, AMP);
  const kThr = ratio(c.thr, c.cur, AMP);
  if (id === 'LIMIT' && c.cur >= 0 && (kFree === null || kThr === null)) {
    const bad = unitK(c.cur, AMP) === null ? c.cur : kFree === null ? c.free : c.thr;
    mk.levelRefused = { column: an.columns[bad]!.name, unit: an.columns[bad]!.unit };
  }
  if (p === null || p.plot === 'TIME') {
    eachRow(text, an, (row) => {
      if (row < mk.row.length) mk.row[row] = 0;
      mk.rows = row + 1;
      return true;
    });
    if (mk.rows > 0) mk.traces.push({ search: 0, side: 0, dashed: false, points: false });
    return mk;
  }

  let haveCenter = false;
  let center = 0;
  const sides = [newSide(), newSide()];
  let cur = -1;
  let prevX = 0;
  let dir = 0;
  const lastX: number[] = [];
  const key: number[] = [];
  const ends: number[] = [];
  let verify = -1;

  const limitRow = (x: number, cells: string[]): number => {
    const v = num(cellOf(cells, c.search));
    const search = v >= 1 && v <= 3 ? Math.trunc(v) : 1;
    const sd = cellOf(cells, c.side);
    const side: Side = sd === 'HIGH' ? SIDE_HIGH : sd === 'LOW' ? SIDE_LOW : 0;
    let t = -1;
    mk.traces.forEach((tr, k) => { if (tr.search === search && tr.side === side) t = k; });
    if (t < 0) t = addTrace({ search, side, dashed: search !== 1, points: false });
    if (side === 0) return t;
    const s = sides[side === SIDE_HIGH ? 1 : 0]!;
    if (!s.any || (side === SIDE_HIGH ? x > s.ext : x < s.ext)) s.ext = x;
    s.any = true;
    if (cellOf(cells, c.state) === 'BOUND') {
      s.bound = true;
      s.bpulse = x;
      s.end = conv(num(cellOf(cells, c.end)), kEnd);
      s.haveEnd = !Number.isNaN(s.end);
    }
    const th = num(cellOf(cells, c.thr));
    const fa = num(cellOf(cells, c.free));
    if (!Number.isNaN(th) && !Number.isNaN(fa) && kFree !== null && kThr !== null) {
      s.level = true;
      s.freeA = conv(fa, kFree);
      s.thrA = conv(th, kThr);
    }
    return t;
  };
  const ruddrKind = (cells: string[]): RowKind => {
    const k = cellOf(cells, c.kind);
    if (k !== '') return k === 'SEARCH' ? 'SEARCH' : k === 'VERIFY' ? 'VERIFY' : k === 'STEP' ? 'STEP' : 'OTHER';
    const wr = cellOf(cells, c.write);
    return wr === 'S' ? 'SEARCH' : wr === 'V' ? 'VERIFY' : !Number.isNaN(num(wr)) ? 'STEP' : 'OTHER';
  };
  const noteEnd = (cells: string[]): void => {
    const v = conv(num(cellOf(cells, c.side)), kEnd);
    if (Number.isNaN(v) || ends.includes(v)) return;
    if (ends.length < 2) ends.push(v);
  };
  const searchRow = (x: number): number => {
    if (!haveCenter) {
      haveCenter = true;
      center = x;
    }
    const d = x > prevX ? 1 : x < prevX ? -1 : 0;
    if (cur < 0 || (d !== 0 && dir !== 0 && d !== dir)) {
      cur = addTrace({ search: 0, side: 0, dashed: false, points: false });
      dir = 0;
      if (cur === TRACE_NONE) {
        cur = -1;
        return TRACE_NONE;
      }
    } else if (dir === 0 && d !== 0) {
      dir = d;
      mk.traces[cur]!.side = d < 0 ? SIDE_LOW : SIDE_HIGH;
    }
    prevX = x;
    lastX[cur] = x;
    return cur;
  };
  const stepsRow = (rk: RowKind, cells: string[]): number => {
    let t = TRACE_NONE;
    if (rk === 'VERIFY') {
      if (verify < 0) verify = addTrace({ search: 0, side: 0, dashed: false, points: true });
      t = verify;
    } else {
      const kv = num(cellOf(cells, c.side));
      const k0 = Number.isNaN(kv) ? 0 : kv;
      mk.traces.forEach((tr, k) => { if (!tr.points && key[k] === k0) t = k; });
      if (t === TRACE_NONE) {
        t = addTrace({ search: 0, side: 0, dashed: false, points: false });
        if (t !== TRACE_NONE) key[t] = k0;
      }
      const wr = num(cellOf(cells, c.write));
      if (wr > 0) t |= ROW_TICK;
    }
    const within = num(cellOf(cells, c.within));
    if (within === 0) t |= ROW_WARN;
    return t;
  };

  eachRow(text, an, (row, cells) => {
    if (row >= MARKS_ROWS) {
      mk.cut = true;
      return false;
    }
    mk.rows = row + 1;
    let t = TRACE_NONE;
    const x = num(cellOf(cells, c.x));
    const placed = !Number.isNaN(x);
    if (id === 'LIMIT') {
      if (placed) {
        if (!haveCenter) {
          haveCenter = true;
          center = x;
        }
        t = limitRow(x, cells);
      }
    } else {
      const rk = ruddrKind(cells);
      if (rk === 'STEP') noteEnd(cells);
      if (!placed) t = TRACE_NONE;
      else if (id === 'RUDDR_SEARCH') t = rk === 'SEARCH' ? searchRow(x) : TRACE_NONE;
      else if (rk === 'STEP' || rk === 'VERIFY') t = stepsRow(rk, cells);
    }
    mk.row[row] = t & 0xff;
    return true;
  });

  if (id === 'LIMIT') {
    if (!haveCenter) return mk;
    line('CENTER', center);
    for (const s of sides) {
      if (!s.any) continue;
      if (s.bound) {
        line('BOUND', s.bpulse);
        if (s.haveEnd) line('END', s.end);
      }
      if (!s.bound || s.ext !== s.bpulse) line('LAST', s.ext);
      if (s.level && c.cur >= 0) {
        add({ kind: 'FREE', level: true, column: c.cur, at: s.freeA, x0: center, x1: s.ext });
        add({ kind: 'THRESHOLD', level: true, column: c.cur, at: s.thrA, x0: center, x1: s.ext });
      }
    }
    return mk;
  }
  if (id === 'RUDDR_STEPS') {
    // Of two sides the lower `side (us)` is the 1000us side.
    const keys = mk.traces.map((tr, k) => (tr.points ? null : key[k]!)).filter((k): k is number => k !== null);
    if (keys.length > 1) {
      const lo = Math.min(...keys);
      const hi = Math.max(...keys);
      mk.traces.forEach((tr, k) => {
        if (!tr.points) tr.side = key[k] === lo ? SIDE_LOW : key[k] === hi ? SIDE_HIGH : 0;
      });
    }
    return mk;
  }
  if (!haveCenter) return mk;
  line('CENTER', center);
  const done = [false, false];
  for (const e of ends) {
    const sd = e < center ? 0 : 1;
    if (e !== center && !done[sd]) {
      done[sd] = true;
      line('END', e);
    }
  }
  mk.traces.forEach((_, k) => {
    if (!ends.includes(lastX[k]!)) line('LAST', lastX[k]!);
  });
  return mk;
}

/** The trace of row i, TRACE_NONE past the rows classified. */
export const traceOf = (mk: MarkSet, i: number): number => (i < mk.row.length ? mk.row[i]! & TRACE_NONE : TRACE_NONE);
