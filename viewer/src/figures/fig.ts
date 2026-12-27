// The figures of a LIMIT, ATEST or SERVO file, the panel's
// shared/logfile/log_fig.c line for line: the rows read once, each row's
// trace and direction, the matched range and each figure's value.  Row
// values are 32-bit floats and sums are doubles, as in the C code, so a
// figure equals the panel's to its last printed digit
// (test/figures.test.ts holds it to the host suite's JSON).
//
// | Kind | Rows used | Trace for the noise |
// | --- | --- | --- |
// | LIMIT | the first search's rows that are not BOUND | the side |
// | SERVO | every row after the pulse first moves; a row takes the direction of the last pulse change | a run of one direction |
// | ATEST | the rows of one step, keyed by `test` and `set (V)` | a run of one `phase` |

import type { PresetId } from '../gen/tables.ts';
import type { Analysis } from '../reader/csv.ts';
import { cellNum, cellOf, eachRow } from '../reader/cells.ts';
import { fieldsFind } from '../reader/fields.ts';
import { AMP, DEG, MS, US, type Units, VOLT } from '../reader/units.ts';
import { sweepSplit } from '../plot/sweep.ts';
import { FIG_ROWS } from '../plot/marks.ts';
import { INFO_HEAD, type Info, emptyInfo, infoClean, infoParse, INFO_KEYS } from '../reader/info.ts';
import { lowerAscii, parseWith, timeUnitScale } from '../reader/numbers.ts';

const f32 = Math.fround;

/** The rows the figures take of a file, 4096 (LOG_FIG_ROWS of log_fig.h). */
export { FIG_ROWS };
/** Width of a bin of the pulse histogram, in us (LOG_FIG_BIN_US). */
export const BIN_US = 10;
/** The most bins of the pulse histogram (LOG_FIG_BINS). */
export const BINS = 256;
/** The window of the noise figure, in rows centered on each row (LOG_FIG_NOISE_ROWS). */
export const NOISE_ROWS = 5;
/** The time in s after a reversal in which the reversal figure looks for the largest current (LOG_FIG_REVERSAL_S). */
export const REVERSAL_S = f32(0.2);
/** The least angle in degrees that a move spans to count for the speed figure (LOG_FIG_SPAN_MIN). */
export const SPAN_MIN = 1;
/** The most files the figures table compares (LOG_FIG_FILES). */
export const FIG_FILES = 4;
/** The most AUTOMATIC TEST steps the figures table lists (LOG_FIG_STEPS). */
export const FIG_STEPS = 16;

/** The phase of a row of an AUTOMATIC TEST: none, set, settle, idle, move or hold. */
export const PH = { NONE: 0, SET: 1, SETTLE: 2, IDLE: 3, MOVE: 4, HOLD: 5 } as const;
/** The test of a row of an AUTOMATIC TEST: none, step, brown-out or other. */
export const TEST = { NONE: 0, STEP: 1, BROWNOUT: 2, OTHER: 3 } as const;
/** The state of a row of a LIMIT run: none, base, free or bound. */
export const ST = { NONE: 0, BASE: 1, FREE: 2, BOUND: 3 } as const;
/** The direction of a row of a SERVO run: none, rising or falling. */
export const DIR = { NONE: 0, RISE: 1, FALL: 2 } as const;
const SIDE_LOW = 1;
const SIDE_HIGH = 2;

/** One row as the figures read it: NaN for an empty cell or a column the file lacks. */
export interface FigRow {
  t: number; pulse: number; cur: number; ang: number; volt: number; set: number; travel: number; travelAng: number;
  freeA: number; endUs: number; step: number; seg: number; phase: number; test: number; side: number; state: number;
  search: number; dir: number;
}

/** One file's rows for the figures and its description. */
export interface FigRun {
  kind: PresetId; rows: FigRow[]; cut: boolean; hasAngle: boolean; hasTime: boolean; hasInfo: boolean; info: Info;
}

/** Tells whether a kind of file has figures: LIMIT, AUTOMATIC TEST or SERVO. */
export const figKindOk = (kind: PresetId): boolean => kind === 'LIMIT' || kind === 'ATEST' || kind === 'SERVO';

/** A numeric column by its name; without it, the first numeric column whose name ends in ` <name>`. */
function numericCol(an: Analysis, name: string): number {
  const c = fieldsFind(an, name, true);
  if (c >= 0) return c;
  for (let k = 0; k < an.columns.length; k++) {
    const col = an.columns[k]!;
    const n = col.name;
    if (k !== an.timeIndex && col.numeric && n.length > name.length && n[n.length - name.length - 1] === ' '
      && lowerAscii(n.slice(n.length - name.length)) === lowerAscii(name)) return k;
  }
  return -1;
}

/** word_of(): 1 for the first word, 0 for none; the cell upper-cased. */
function wordOf(s: string, words: readonly string[]): number {
  const up = s.replace(/[a-z]/g, (ch) => ch.toUpperCase());
  const k = words.indexOf(up);
  return k + 1;
}

/** unit_of(): a column's factor to the figure's unit; the column left out (-1) for a unit not listed or mixed units. */
function unitOf(an: Analysis, col: number, units: Units): { col: number; k: number } {
  if (col < 0 || col >= an.columns.length) return { col, k: 1 };
  const c = an.columns[col]!;
  if (!c.mixedUnits) for (const [name, k] of units) if (c.unit === name) return { col, k };
  return { col: -1, k: 1 };
}

/** log_fig_same_set(): two set voltages name one step: 50mV or less apart, in whole millivolts. */
export function sameSet(a: number, b: number): boolean {
  if (!Number.isFinite(a) || !Number.isFinite(b) || Math.abs(a) > 1e6 || Math.abs(b) > 1e6) return false;
  // lroundf(): halves away from zero, of the float product.
  const r = (v: number): number => Math.sign(v) * Math.round(Math.abs(f32(f32(v) * 1000)));
  const mv = r(a) - r(b);
  return mv >= -50 && mv <= 50;
}

/** log_fig_read(): the rows a file's figures use; null for another kind or no rows. */
export function figRead(text: string, an: Analysis, kind: PresetId): FigRun | null {
  if (!figKindOk(kind) || an.rowCount <= 0) return null;
  const atest = kind === 'ATEST';
  const limit = kind === 'LIMIT';
  const find = (name: string, numeric: boolean, on: boolean): number => (on ? fieldsFind(an, name, numeric) : -1);
  const c = {
    pulse: numericCol(an, atest ? 'command' : 'pulse'), cur: numericCol(an, 'current'), ang: fieldsFind(an, 'angle', true),
    volt: numericCol(an, 'voltage'), set: find('set', true, atest), travel: find('travel', true, atest),
    travelAng: find('travel angle', true, atest), freeA: find('free', true, limit), endUs: find('end point', true, limit),
    step: find('step', false, atest), phase: find('phase', false, atest), test: find('test', false, atest),
    side: find('side', false, limit), state: find('state', false, limit), search: find('search', false, limit),
    meter: find('meter', false, atest), angleSrc: find('angle source', false, atest), info: fieldsFind(an, INFO_HEAD, false),
  };
  const scale = (key: 'pulse' | 'cur' | 'ang' | 'volt' | 'set' | 'travel' | 'travelAng' | 'freeA' | 'endUs', units: Units): number => {
    const u = unitOf(an, c[key], units);
    c[key] = u.col;
    return u.k;
  };
  const k = {
    pulse: scale('pulse', US), cur: scale('cur', AMP), ang: scale('ang', DEG), volt: scale('volt', VOLT), set: scale('set', VOLT),
    travel: scale('travel', MS), travelAng: scale('travelAng', MS), freeA: scale('freeA', AMP), endUs: scale('endUs', US),
  };
  const run: FigRun = {
    kind, rows: [], cut: false, hasAngle: c.ang >= 0, hasTime: !limit && an.timeIndex >= 0, hasInfo: false, info: emptyInfo(),
  };
  const sc = run.hasTime ? timeUnitScale(an.timeUnit) : 1;
  const tScale = sc > 0 ? sc : 1;
  let t0 = 0;
  let t0Set = false;
  let meter = '';
  let angle = '';
  const num = (cells: string[], col: number): number => cellNum(an, cellOf(cells, col));
  /** num_d() times the unit's factor, to float: the double the C code multiplies. */
  const scaled = (cells: string[], col: number, f: number): number => {
    const s0 = cellOf(cells, col);
    const v = s0 === '' ? null : parseWith(s0, an.convention);
    return v === null ? NaN : f32(v * f);
  };
  eachRow(text, an, (row, cells) => {
    if (row >= FIG_ROWS) {
      run.cut = true;
      return false;
    }
    if (row === 0 && c.info >= 0) {
      const p = infoParse(cellOf(cells, c.info));
      run.hasInfo = p.ok;
      run.info = p.info;
    }
    let t = NaN;
    if (run.hasTime) {
      // In double until the first row's time is taken off.
      const s0 = cellOf(cells, an.timeIndex);
      const p0 = s0 === '' ? null : parseWith(s0, an.convention);
      const v = p0 === null ? NaN : p0;
      if (Number.isFinite(v)) {
        if (!t0Set) {
          t0 = v * tScale;
          t0Set = true;
        }
        t = f32(v * tScale - t0);
      }
    }
    const step = num(cells, c.step);
    const search = num(cells, c.search);
    const testCell = cellOf(cells, c.test);
    const tw = wordOf(testCell, ['STEP', 'BROWN-OUT']);
    if (meter === '' && cellOf(cells, c.meter) !== '') meter = infoClean(cellOf(cells, c.meter), INFO_KEYS.meter);
    if (angle === '' && cellOf(cells, c.angleSrc) !== '') angle = infoClean(cellOf(cells, c.angleSrc), INFO_KEYS.angle);
    run.rows.push({
      t, pulse: scaled(cells, c.pulse, k.pulse), cur: scaled(cells, c.cur, k.cur), ang: scaled(cells, c.ang, k.ang),
      volt: scaled(cells, c.volt, k.volt), set: scaled(cells, c.set, k.set), travel: scaled(cells, c.travel, k.travel),
      travelAng: scaled(cells, c.travelAng, k.travelAng), freeA: scaled(cells, c.freeA, k.freeA), endUs: scaled(cells, c.endUs, k.endUs), step: Number.isFinite(step) && step >= 1 && step < 32767 ? Math.trunc(step) : 0,
      search: Number.isFinite(search) && search >= 1 && search < 255 ? Math.trunc(search) : 0,
      phase: wordOf(cellOf(cells, c.phase), ['SET', 'SETTLE', 'IDLE', 'MOVE', 'HOLD']),
      state: wordOf(cellOf(cells, c.state), ['BASE', 'FREE', 'BOUND']), side: wordOf(cellOf(cells, c.side), ['LOW', 'HIGH']),
      test: tw !== 0 ? tw : testCell !== '' ? TEST.OTHER : 0, seg: -1, dir: DIR.NONE,
    });
    return true;
  });
  // A time column that steps back is no time axis (log_time_runs_back()).
  if (run.hasTime) {
    let last = NaN;
    for (const o of run.rows) {
      if (!Number.isFinite(o.t)) continue;
      if (Number.isFinite(last) && o.t < last) {
        run.hasTime = false;
        break;
      }
      last = o.t;
    }
  }
  if (run.info.meter === '') run.info.meter = meter;
  if (run.info.angle === '') run.info.angle = angle;
  if (limit) segsLimit(run);
  else if (atest) segsAtest(run);
  else segsServo(run);
  return run;
}

function segsLimit(r: FigRun): void {
  let s0 = 256;
  for (const o of r.rows) if (o.search > 0 && o.search < s0) s0 = o.search;
  for (const o of r.rows) {
    const first = s0 === 256 || o.search === s0;
    if (first && o.state !== ST.BOUND && Number.isFinite(o.pulse)) o.seg = o.side;
  }
}

function segsServo(r: FigRun): void {
  let dir: number = DIR.NONE;
  let seg = -1;
  let last = NaN;
  for (const o of r.rows) {
    if (Number.isFinite(o.pulse)) {
      if (Number.isFinite(last) && o.pulse !== last) {
        const d = o.pulse > last ? DIR.RISE : DIR.FALL;
        if (d !== dir && seg < 32767) seg++;
        dir = d;
      }
      last = o.pulse;
    }
    o.dir = dir;
    o.seg = dir !== DIR.NONE ? seg : -1;
  }
}

function segsAtest(r: FigRun): void {
  let seg = -1;
  r.rows.forEach((o, i) => {
    const prev = r.rows[i - 1];
    if (prev === undefined || o.phase !== prev.phase || o.step !== prev.step) seg = seg < 32767 ? seg + 1 : seg;
    o.seg = o.step > 0 ? seg : -1;
  });
}

/** log_fig_range(): the pulse range of the rows a run's figures use; null for ATEST or no such row. */
export function figRange(run: FigRun): [number, number] | null {
  if (run.kind === 'ATEST') return null;
  let lo = 0;
  let hi = 0;
  let any = false;
  for (const o of run.rows) {
    if (o.seg < 0 || !Number.isFinite(o.pulse)) continue;
    if (!any || o.pulse < lo) lo = o.pulse;
    if (!any || o.pulse > hi) hi = o.pulse;
    any = true;
  }
  return any ? [lo, hi] : null;
}

/** log_fig_matched(): the pulses every run covers; null when they do not overlap or a run has none. */
export function figMatched(runs: readonly FigRun[]): [number, number] | null {
  if (runs.length < 1 || runs.length > FIG_FILES) return null;
  let lo = 0;
  let hi = 0;
  for (let k = 0; k < runs.length; k++) {
    const r = figRange(runs[k]!);
    if (r === null) return null;
    lo = k === 0 || r[0] > lo ? r[0] : lo;
    hi = k === 0 || r[1] < hi ? r[1] : hi;
  }
  return lo <= hi ? [lo, hi] : null;
}

/** Which rows a figure takes. */
interface Sel { run: FigRun; lo: number; hi: number; side: number; dir: number; step: number; phase: number }
const sel = (run: FigRun, lo = NaN, hi = NaN): Sel => ({ run, lo, hi, side: 0, dir: 0, step: 0, phase: 0 });

function picked(s: Sel, i: number): boolean {
  const o = s.run.rows[i]!;
  if (s.step > 0) return o.step === s.step && (s.phase === 0 || o.phase === s.phase);
  return o.seg >= 0 && o.pulse >= s.lo && o.pulse <= s.hi && (s.side === 0 || o.side === s.side) && (s.dir === 0 || o.dir === s.dir);
}

type Val = 'cur' | 'ang' | 'volt';

/** The mean or the largest value of a selection's rows; null without one. */
function stat(s: Sel, v: Val, peak: boolean): number | null {
  let sum = 0;
  let best = 0;
  let n = 0;
  s.run.rows.forEach((o, i) => {
    const x = o[v];
    if (!picked(s, i) || !Number.isFinite(x)) return;
    best = n === 0 || x > best ? x : best;
    sum += x;
    n++;
  });
  if (n === 0) return null;
  return peak ? best : f32(sum / n);
}

/** bins_of(): BIN_US wide, at most BINS. */
function binsOf(lo: number, hi: number): { w: number; n: number } {
  // In double, held below BINS before it becomes a count.
  const q = (hi - lo) / BIN_US;
  if (q >= 0 && q < BINS - 1) return { w: BIN_US, n: Math.floor(q) + 1 };
  const w = (hi - lo) / (BINS - 1);
  return { w: w > 0 && w < 3e38 ? f32(w) : Infinity, n: BINS };
}

/** bin_of(): the bin of pulse x, held to 0 to n - 1; a quotient that is no number takes bin 0. */
function binOf(x: number, lo: number, b: { w: number; n: number }): number {
  const q = (x - lo) / b.w;
  if (!(q >= 0)) return 0;
  if (q >= b.n - 1) return b.n - 1;
  return Math.trunc(q);
}

function binFill(s: Sel, v: Val, b: { w: number; n: number }): { sum: Float64Array; cnt: Int32Array } {
  const sum = new Float64Array(b.n);
  const cnt = new Int32Array(b.n);
  s.run.rows.forEach((o, i) => {
    const x = o[v];
    if (!picked(s, i) || !Number.isFinite(x)) return;
    const j = binOf(o.pulse, s.lo, b);
    sum[j]! += x;
    cnt[j]!++;
  });
  return { sum, cnt };
}

/** The mean of the bins' means. */
function binMean(s: Sel, v: Val): number | null {
  const b = binsOf(s.lo, s.hi);
  const { sum, cnt } = binFill(s, v, b);
  let total = 0;
  let n = 0;
  for (let j = 0; j < b.n; j++) {
    if (cnt[j]! > 0) {
      total += sum[j]! / cnt[j]!;
      n++;
    }
  }
  return n === 0 ? null : f32(total / n);
}

/** The rising less the falling mean angle of each bin that holds both: the mean or the largest. */
function hysteresis(s0: Sel, peak: boolean): number | null {
  const b = binsOf(s0.lo, s0.hi);
  const rise = binFill({ ...s0, dir: DIR.RISE }, 'ang', b);
  const fall = binFill({ ...s0, dir: DIR.FALL }, 'ang', b);
  let sum = 0;
  let best = 0;
  let n = 0;
  for (let j = 0; j < b.n; j++) {
    if (rise.cnt[j]! > 0 && fall.cnt[j]! > 0) {
      const d = Math.abs(f32(rise.sum[j]! / rise.cnt[j]! - fall.sum[j]! / fall.cnt[j]!));
      best = d > best ? d : best;
      sum += d;
      n++;
    }
  }
  if (n === 0) return null;
  return peak ? best : f32(sum / n);
}

/** The RMS of each row's current less the mean of the NOISE_ROWS rows centered on it, all in one trace. */
function noise(s: Sel): number | null {
  const h = NOISE_ROWS >> 1;
  const row = s.run.rows;
  let sum = 0;
  let n = 0;
  for (let i = h; i + h < row.length; i++) {
    const o = row[i]!;
    if (!picked(s, i) || o.seg < 0 || !Number.isFinite(o.cur)) continue;
    let m = 0;
    let whole = true;
    for (let k = i - h; k <= i + h && whole; k++) {
      whole = row[k]!.seg === o.seg && Number.isFinite(row[k]!.cur);
      m += row[k]!.cur;
    }
    if (whole) {
      const r = o.cur - m / NOISE_ROWS;
      sum += r * r;
      n++;
    }
  }
  return n === 0 ? null : f32(Math.sqrt(sum / n));
}

/** The least-squares line of the angle over the pulse: slope g (degrees a us), angle a at pulse 0, its angle span. */
function line(s: Sel): { g: number; a: number; span: number } | null {
  let n = 0;
  let sx = 0;
  let sy = 0;
  let sxx = 0;
  let sxy = 0;
  let xlo = 0;
  let xhi = 0;
  s.run.rows.forEach((o, i) => {
    if (!picked(s, i) || !Number.isFinite(o.ang)) return;
    xlo = n === 0 || o.pulse < xlo ? o.pulse : xlo;
    xhi = n === 0 || o.pulse > xhi ? o.pulse : xhi;
    n += 1;
    sx += o.pulse;
    sy += o.ang;
    sxx += o.pulse * o.pulse;
    sxy += o.pulse * o.ang;
  });
  const d = n * sxx - sx * sx;
  if (n < 2 || !(xhi > xlo) || d <= 0) return null;
  const g = (n * sxy - sx * sy) / d;
  const a = (sy - g * sx) / n;
  return { g, a, span: Math.abs(g * (xhi - xlo)) };
}

/** The largest or the RMS deviation from the line, in degrees or in % of the span. */
function deviation(s: Sel, rms: boolean, pct: boolean): number | null {
  const l = line(s);
  if (l === null || (pct && !(l.span > 0))) return null;
  let sum = 0;
  let best = 0;
  let n = 0;
  s.run.rows.forEach((o, i) => {
    if (!picked(s, i) || !Number.isFinite(o.ang)) return;
    const r = Math.abs(o.ang - (l.a + l.g * o.pulse));
    best = r > best ? r : best;
    sum += r * r;
    n++;
  });
  const v = rms ? Math.sqrt(sum / n) : best;
  return f32(pct ? (100 * v) / l.span : v);
}

/** free_of() and bound_of()'s first search: the smallest search above 0, as the C loop finds it. */
function firstSearch(r: FigRun): number {
  let s0 = 0;
  for (const o of r.rows) s0 = s0 === 0 || (o.search > 0 && o.search < s0) ? o.search : s0;
  return s0;
}

/** A LIMIT side's free current: its last `free (A)` in the first search. */
function freeOf(r: FigRun, side: number): number | null {
  const s0 = firstSearch(r);
  let out: number | null = null;
  for (const o of r.rows) if (o.side === side && o.search === s0 && Number.isFinite(o.freeA)) out = o.freeA;
  return out;
}

/** A LIMIT side's first BOUND row of its first search; -1 when the side did not bind. */
function boundOf(r: FigRun, side: number): number {
  const s0 = firstSearch(r);
  return r.rows.findIndex((o) => o.side === side && o.search === s0 && o.state === ST.BOUND && Number.isFinite(o.pulse));
}

/** sweep_period(): the period the graph shows over the pulse (log_sweep.c), so the table and the summary agree. */
function sweepPeriod(r: FigRun): number | null {
  if (!r.hasTime || r.rows.length <= 0) return null;
  const sw = sweepSplit(r.rows.map((o) => o.pulse), r.rows.map((o) => o.t), r.rows.length, null);
  return sw.periodic ? sw.periodS : null;
}

/** reversal_peak(): the mean over the reversals of the largest current within REVERSAL_S after each; a reversal with none is left out. */
function reversalPeak(r: FigRun): number | null {
  if (!r.hasTime) return null;
  let peaks = 0;
  let sum = 0;
  const rows = r.rows;
  for (let i = 1; i < rows.length; i++) {
    const o = rows[i]!;
    if (rows[i - 1]!.dir === DIR.NONE || o.dir === rows[i - 1]!.dir || !Number.isFinite(o.t)) continue;
    let best = NaN;
    for (let k = i; k < rows.length; k++) {
      const tk = rows[k]!.t;
      if (!Number.isFinite(tk)) continue;
      if (tk >= o.t + REVERSAL_S) break;
      const c = rows[k]!.cur;
      best = Number.isFinite(c) && !(c <= best) ? c : best;
    }
    if (Number.isFinite(best)) {
      sum += best;
      peaks++;
    }
  }
  return peaks === 0 ? null : f32(sum / peaks);
}

interface Moves { moves: number; timed: number; travel: number; longest: number; angled: number; angleMs: number; sped: number; speed: number }

/** The moves of one step: a run of MOVE rows and the HOLD rows after it. */
function movesOf(r: FigRun, step: number): Moves {
  const m: Moves = { moves: 0, timed: 0, travel: 0, longest: 0, angled: 0, angleMs: 0, sped: 0, speed: 0 };
  const rows = r.rows;
  let before = NaN;
  let i = 0;
  while (i < rows.length) {
    const o = rows[i]!;
    if (o.step !== step || o.phase !== PH.MOVE) {
      before = Number.isFinite(o.ang) ? o.ang : before;
      i++;
      continue;
    }
    let travel = NaN;
    let tang = NaN;
    let end = NaN;
    let held = false;
    for (; i < rows.length && rows[i]!.step === step; i++) {
      const q = rows[i]!;
      if (q.phase === PH.HOLD) held = true;
      else if (q.phase !== PH.MOVE || held) break;
      travel = Number.isFinite(travel) ? travel : q.travel;
      tang = Number.isFinite(tang) ? tang : q.travelAng;
      end = Number.isFinite(q.ang) ? q.ang : end;
    }
    m.moves++;
    if (Number.isFinite(travel)) {
      m.timed++;
      m.travel += travel;
      m.longest = travel > m.longest ? travel : m.longest;
    }
    if (Number.isFinite(tang)) {
      m.angled++;
      m.angleMs += tang;
      const span = Math.abs(f32(end - before));
      if (Number.isFinite(span) && span >= SPAN_MIN) {
        m.sped++;
        m.speed += ((tang / 1000) * 60) / span;
      }
    }
    before = end;
  }
  return m;
}

/** An AUTOMATIC TEST step: its `test` word and its set voltage; within 0.05V matches. */
export interface StepKey { test: number; set: number }
/**
 * Tells whether two keys are one AUTOMATIC TEST step: the same test and set voltages within 0.05V.
 */
export const sameStep = (a: StepKey, b: StepKey): boolean => a.test === b.test && sameSet(a.set, b.set);

/** step_of(): the step number of the first row of the key's test and voltage; 0 for none. */
function stepOf(r: FigRun, key: StepKey | null): number {
  if (key === null) return 0;
  const o = r.rows.find((q) => q.step > 0 && Number.isFinite(q.set) && sameStep({ test: q.test, set: q.set }, key));
  return o?.step ?? 0;
}

/** The figures, in log_fig_id_t order. */
export const FIG_IDS = [
  'free_low', 'free_high', 'mean_cur', 'peak_cur', 'mean_rise', 'mean_fall', 'peak_rise', 'peak_fall', 'noise', 'reversal',
  'period', 'bound_low', 'bound_high', 'end_low', 'end_high', 'gain', 'gain_low', 'gain_high', 'center', 'dev_max', 'dev_rms',
  'dev_max_pct', 'dev_rms_pct', 'hyst_mean', 'hyst_max', 'volt', 'step', 'idle_cur', 'idle_noise', 'move_cur', 'move_peak',
  'hold_cur', 'travel_mean', 'travel_max', 'travel_ang', 'speed', 'untimed',
] as const;
/** The id of a figure, in the order of log_fig_id_t. */
export type FigId = (typeof FIG_IDS)[number];

function atestValue(r: FigRun, id: FigId, key: StepKey | null): number | null {
  const s = sel(r);
  s.step = stepOf(r, key);
  if (s.step === 0) return null;
  switch (id) {
    case 'step': return s.step;
    case 'idle_cur': s.phase = PH.IDLE; return stat(s, 'cur', false);
    case 'idle_noise': s.phase = PH.IDLE; return noise(s);
    case 'move_cur': s.phase = PH.MOVE; return stat(s, 'cur', false);
    case 'move_peak': s.phase = PH.MOVE; return stat(s, 'cur', true);
    case 'hold_cur': s.phase = PH.HOLD; return stat(s, 'cur', false);
    default: break;
  }
  const m = movesOf(r, s.step);
  switch (id) {
    case 'travel_mean': return m.timed > 0 ? f32(m.travel / m.timed) : null;
    case 'travel_max': return m.timed > 0 ? m.longest : null;
    case 'travel_ang': return m.angled > 0 ? f32(m.angleMs / m.angled) : null;
    case 'speed': return m.sped > 0 ? f32(m.speed / m.sped) : null;
    case 'untimed': return m.moves > 0 ? m.moves - m.timed : null;
    default: return null;
  }
}

/**
 * log_fig_value(): one figure of one run; null when the run cannot give
 * it.  lo and hi are the matched range (NaN for none); step is an
 * AUTOMATIC TEST's step, null for the other kinds.
 */
export function figValue(run: FigRun, id: FigId, step: StepKey | null, lo: number, hi: number): number | null {
  if (run.rows.length <= 0) return null;
  if (run.kind === 'ATEST') return atestValue(run, id, step);
  const limit = run.kind === 'LIMIT';
  const s = sel(run, lo, hi);
  switch (id) {
    case 'free_low': case 'free_high':
      return limit ? freeOf(run, id === 'free_low' ? SIDE_LOW : SIDE_HIGH) : null;
    case 'bound_low': case 'bound_high': case 'end_low': case 'end_high': {
      if (!limit) return null;
      const b = boundOf(run, id === 'bound_low' || id === 'end_low' ? SIDE_LOW : SIDE_HIGH);
      if (b < 0) return null;
      const v = id === 'bound_low' || id === 'bound_high' ? run.rows[b]!.pulse : run.rows[b]!.endUs;
      return Number.isFinite(v) ? v : null;
    }
    case 'reversal': case 'period':
      if (limit) return null;
      return id === 'reversal' ? reversalPeak(run) : sweepPeriod(run);
    default: break;
  }
  if (!(lo <= hi)) return null;
  switch (id) {
    case 'mean_cur': return limit ? binMean(s, 'cur') : null;
    case 'peak_cur': return limit ? stat(s, 'cur', true) : null;
    case 'mean_rise': case 'mean_fall': case 'peak_rise': case 'peak_fall':
      if (limit) return null;
      s.dir = id === 'mean_rise' || id === 'peak_rise' ? DIR.RISE : DIR.FALL;
      return id === 'mean_rise' || id === 'mean_fall' ? binMean(s, 'cur') : stat(s, 'cur', true);
    case 'noise': return noise(s);
    case 'gain': case 'gain_low': case 'gain_high': {
      if (!limit && id !== 'gain') return null;
      s.side = id === 'gain_low' ? SIDE_LOW : id === 'gain_high' ? SIDE_HIGH : 0;
      const l = line(s);
      return l === null ? null : f32(l.g * 100);
    }
    case 'center': {
      const l = line(s);
      if (l === null) return null;
      const v = f32(l.a + l.g * (limit ? run.rows[0]!.pulse : (lo + hi) / 2));
      return Number.isFinite(v) ? v : null;
    }
    case 'dev_max': case 'dev_rms': case 'dev_max_pct': case 'dev_rms_pct':
      return deviation(s, id === 'dev_rms' || id === 'dev_rms_pct', id === 'dev_max_pct' || id === 'dev_rms_pct');
    case 'hyst_mean': case 'hyst_max':
      return limit ? null : hysteresis(s, id === 'hyst_max');
    case 'volt': return stat(s, 'volt', false);
    default: return null;
  }
}
