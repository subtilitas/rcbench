// A SERVO run against its pulse, as shared/logfile/log_sweep.c: each row's
// direction of travel, a new line at each reversal (ROW_TURN), the sweep's
// period from its reversals, and the row a line joins from when a series
// is drawn row by row (log_link_step()).
//
// A row's direction is the sign of the step in `pulse` from the row before
// it with a number; a step of 0 keeps the direction in force, and the rows
// before the first move take its direction.  Rising rows are trace 0,
// falling rows trace 1.  The period is the mean of the top-to-top and
// bottom-to-bottom times that agree within 10% of their median, from 2
// periods on, at least 2 in 3 agreeing, and every reversal's end within 2%
// of the pulse's span of its kind's median end.

import { ROW_TURN, TRACE_NONE } from './marks.ts';

/** The most reversals of a SERVO run the sweep records. */
export const SWEEP_TURNS_MAX = 256;
/** The fewest periods between reversals a SERVO run needs for its period to be judged. */
export const SWEEP_MIN_PERIODS = 2;
const TIME_TOL = Math.fround(0.1);
const END_TOL = Math.fround(0.02);
const TR_RISE = 0;
const TR_FALL = 1;
const f32 = Math.fround;

/**
 * The sweep of a SERVO run: its reversals, its periods, how many agree, whether it is periodic and
 * its period in s.
 */
export interface Sweep { reversals: number; periods: number; agree: number; periodic: boolean; periodS: number }

/** median(): of floats, the mean of the two middle ones for an even count, in float. */
function median(v: readonly number[]): number {
  const s = [...v].sort((a, b) => a - b);
  const n = s.length;
  return n % 2 !== 0 ? s[n >> 1]! : f32(0.5 * f32(s[n / 2 - 1]! + s[n / 2]!));
}

/**
 * log_sweep_split(): x the pulse per row (NaN: in no trace), t the time per
 * row or null; rows, when given, takes each row's trace and ROW_TURN.
 */
export function sweepSplit(x: ArrayLike<number>, t: ArrayLike<number> | null, n: number, rows: Uint8Array | null): Sweep {
  const out: Sweep = { reversals: 0, periods: 0, agree: 0, periodic: false, periodS: 0 };
  const set = (i: number, bits: number): void => {
    if (rows !== null && i < rows.length) rows[i] = (rows[i]! & ~(TRACE_NONE | ROW_TURN)) | bits;
  };
  let dir = 0;
  let prev = -1;
  let first = -1;
  let lo = 0;
  let hi = 0;
  const turnT: number[] = [];
  const turnX: number[] = [];
  const turnTop: boolean[] = [];
  for (let i = 0; i < n; i++) {
    const xi = x[i]!;
    if (!Number.isFinite(xi)) {
      set(i, TRACE_NONE);
      continue;
    }
    if (first < 0) {
      first = i;
      lo = xi;
      hi = xi;
    }
    lo = xi < lo ? xi : lo;
    hi = xi > hi ? xi : hi;
    const step = prev < 0 || xi === x[prev]! ? 0 : xi > x[prev]! ? 1 : -1;
    if (step !== 0 && dir === 0) {
      for (let j = first; j < i; j++) if (Number.isFinite(x[j]!)) set(j, step > 0 ? TR_RISE : TR_FALL);
      dir = step;
    } else if (step !== 0 && step !== dir) {
      dir = step;
      out.reversals++;
      set(i, (dir > 0 ? TR_RISE : TR_FALL) | ROW_TURN);
      if (turnT.length < SWEEP_TURNS_MAX && t !== null) {
        turnT.push(t[i]!);
        turnX.push(x[prev]!);
        turnTop.push(dir < 0);
      }
      prev = i;
      continue;
    }
    set(i, dir < 0 ? TR_FALL : TR_RISE);
    prev = i;
  }
  if (t !== null) periodOf(turnT, turnX, turnTop, f32(hi - lo), out);
  return out;
}

function endsAgree(turnX: number[], turnTop: boolean[], top: boolean, tol: number): boolean {
  const ends = turnX.filter((_, i) => turnTop[i] === top);
  if (ends.length === 0) return true;
  const mid = median(ends);
  return ends.every((e) => Math.abs(f32(e - mid)) <= tol);
}

function periodOf(turnT: number[], turnX: number[], turnTop: boolean[], span: number, out: Sweep): void {
  const p: number[] = [];
  for (let i = 0; i + 2 < turnT.length; i++) {
    const d = f32(turnT[i + 2]! - turnT[i]!);
    if (Number.isFinite(d) && d > 0) p.push(d);
  }
  out.periods = p.length;
  if (p.length < SWEEP_MIN_PERIODS) return;
  const mid = median(p);
  let sum = 0;
  let agree = 0;
  for (const v of p) {
    if (Math.abs(f32(v - mid)) <= f32(TIME_TOL * mid)) {
      sum = f32(sum + v);
      agree++;
    }
  }
  out.agree = agree;
  const tol = f32(END_TOL * span);
  if (agree < SWEEP_MIN_PERIODS || 3 * agree < 2 * p.length || !endsAgree(turnX, turnTop, true, tol) || !endsAgree(turnX, turnTop, false, tol)) return;
  out.periodic = true;
  out.periodS = f32(sum / agree);
}

/** Where each trace's line stands while one series is drawn row by row. */
export interface Link { prev: number[]; last: number }

/** The start of a link: no previous points and no last row. */
export const linkStart = (): Link => ({ prev: [], last: -1 });

/**
 * log_link_step(): the row that row i joins from; -1 for none, and for a
 * row in no trace or without a value.  A row joins from its trace's last
 * row drawn; a row that turns from the last row drawn of any trace; a turn
 * without a value starts its trace afresh.
 */
export function linkStep(lk: Link, i: number, bits: number, value: boolean): number {
  const t = bits & TRACE_NONE;
  if (t === TRACE_NONE) return -1;
  const turn = (bits & ROW_TURN) !== 0;
  if (!value) {
    if (turn) lk.prev[t] = -1;
    return -1;
  }
  const from = turn ? lk.last : lk.prev[t] ?? -1;
  lk.prev[t] = i;
  lk.last = i;
  return from;
}
