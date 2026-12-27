// SUMMARY of a batch, left against right, by the panel's rules
// (shared/plane/plane_sum.c; plane_sum.h says why each is as it is).  The
// host test plane_web holds this file to the C code, figure by figure
// (viewer/test/plane-sums.json).

import { POSITIONS, REST_MA } from '../gen/plane_tables.ts';
import type { Batch, Row } from './batchfile.ts';
import { sameGoals } from './lines.ts';
import type { Plane } from './planefile.ts';
import { type Shape, has, list, mate } from './shape.ts';

/** Whether a side's row counts (plane_mark_t). */
export type Mark = '' | 'NO_SERVO' | 'OLD_GOALS' | 'OTHER_SERVO';
/** What a side's currents are (plane_amps_t). */
export type Amps = 'RAIL' | 'ABOVE' | 'BUSY' | 'PORT';
/** Why there is no difference (plane_cmp_t); '' for one. */
export type Why = '' | 'ALONE' | 'NONE' | 'AXIS' | 'ABOUT' | 'WAY' | 'REST' | 'SUPPLY';
/** What is to be done first (plane_next_t), the most urgent one first. */
export const NEXT = ['RESTORE', 'FAILED', 'OPEN', 'BINDS', 'SKIPPED'] as const;
/** What is to be done first on a plane: one of NEXT, or empty when nothing. */
export type Next = '' | typeof NEXT[number];

/** A figure of a side: 0.1°, us, ms or mA; null where none was measured; `out` for a throw out of its tolerance. */
export interface Fig { v: number | null; out: boolean }
/** A side of a row; `at` is its position's place in POSITIONS. */
export interface Side {
  at: number; row: Row | null; state: string; mark: Mark; amps: Amps; axis: boolean; unsure: boolean; byPulse: boolean; figs: Fig[];
}
/** A difference, or why there is none. */
export interface Diff { why: Why; v: number }
/** A pair, left and right, or a single one. */
export interface SumRow { left: Side; right: Side | null; diffs: Diff[] }
/** The summary. */
export interface Sum {
  run: string; figs: number; rows: SumRow[]; total: number; count: Record<string, number>; apart: number; changed: boolean;
  next: Next; nextAt: number;
}

/** PULSE CENTER by the batch's pulses, us. */
const CENTER: Readonly<Record<string, number>> = { standard: 1500, narrow_760: 760, wide: 1500 };

/** Whether the run takes the position: RUDDER AUTO needs a hinge (plane_batch_takes()). */
const takes = (s: Shape, k: number, run: string): boolean => has(s, k) && (run !== 'rudder_auto' || POSITIONS[k]!.group !== '');

/** The figures of a side, by the kind of run. */
function figures(run: string, r: Row | null, amps: Amps): Fig[] {
  const fig = (v: number | null, out = false): Fig => ({ v, out });
  if (run === 'rudder_auto') {
    if (r === null || r.throws === null) return [fig(null), fig(null)];
    const v = [Math.max(...r.throws), -Math.min(...r.throws)];
    const goal = r.goals;
    return v.map((x, k) => fig(x, goal !== null && Math.abs(x - (k === 0 ? goal.up : goal.down)) > goal.tol));
  }
  if (run === 'limit_run') {
    if (r === null || r.ends === null) return [fig(null), fig(null)];
    return (r.way === 'down' ? [r.ends[1], r.ends[0]] : r.ends).map((x) => fig(x));
  }
  const rest = amps === 'ABOVE' ? r!.idle! : 0;
  const above = (ma: number): Fig => fig(ma === 0 ? null : Math.max(0, ma - rest));
  return r === null ? [fig(null), fig(null), fig(null)] : [fig(r.travel === 0 ? null : r.travel), above(r.hold), above(r.peak)];
}

/** How a position's row stands to the plane as it is (mark_of()). */
function markOf(r: Row | null, k: number, run: string, now: Plane | null): Mark {
  if (r === null) return 'NO_SERVO';
  if (now === null) return '';
  const pos = now.places.get(k);
  if (pos === undefined || pos.servo !== r.servo) return 'OTHER_SERVO';
  const goals = now.goals.get(POSITIONS[k]!.group);
  return run === 'rudder_auto' && r.goals !== null && (goals === undefined || !sameGoals(goals, r.goals)) ? 'OLD_GOALS' : '';
}

/** Fills a side (side_of()). */
function sideOf(b: Batch, k: number, now: Plane | null): Side {
  const r = b.rows.get(k) ?? null;
  const mark = markOf(r, k, b.run, now);
  const amps: Amps = r === null || (!r.own && r.idle === null) ? 'RAIL' : r.own ? 'PORT' : r.idle! > REST_MA ? 'BUSY' : 'ABOVE';
  const throws = b.run === 'rudder_auto' && r !== null && r.throws !== null;
  return {
    at: k, row: r, mark, amps, state: mark === 'OLD_GOALS' ? 'open' : r?.state ?? 'open',
    axis: throws && r.about === 'AXIS', unsure: throws && r.about === 'UNKNOWN', byPulse: b.run === 'limit_run' && (r?.way ?? '') === '',
    figs: figures(b.run, r, amps),
  };
}

/** Whether a side's figures count: those of a finished run, of the servo and the goals of now (counts()). */
export const counts = (s: Side): boolean => s.mark === '' && s.state !== 'open' && s.state !== 'skipped';

/** Whether figure `f` of two sides may be compared (compare()). */
function compare(run: string, l: Side, r: Side | null, f: number): Why {
  if (r === null || !counts(l) || !counts(r)) return 'ALONE';
  if (l.figs[f]!.v === null || r.figs[f]!.v === null) return 'NONE';
  if (l.unsure !== r.unsure) return 'ABOUT';
  if (l.axis !== r.axis) return 'AXIS';
  if (l.byPulse || r.byPulse) return 'WAY';
  if (run !== 'test') return '';
  if (l.row!.supply !== r.row!.supply) return 'SUPPLY';
  return f === 0 || (l.amps === r.amps && (l.amps === 'ABOVE' || l.amps === 'PORT')) ? '' : 'REST';
}

/** The differences of a row (differ()): two ends by their way from PULSE CENTER. */
function differ(b: Batch, l: Side, r: Side | null): Diff[] {
  const mid = b.run === 'limit_run' ? CENTER[b.pulses]! : 0;
  return l.figs.map((x, f) => {
    const why = compare(b.run, l, r, f);
    return { why, v: why === '' ? Math.abs(Math.abs(x.v! - mid) - Math.abs(r!.figs[f]!.v! - mid)) : 0 };
  });
}

/** What is to be done on a side (next_of()). */
function nextOf(s: Side): Next {
  if (s.row !== null && (s.row.restore[0] !== 0 || s.row.restore[1] !== 0)) return 'RESTORE';
  const by: Readonly<Record<string, Next>> = { failed: 'FAILED', open: 'OPEN', binds: 'BINDS', skipped: 'SKIPPED' };
  return by[s.state] ?? '';
}

/** Counts a position, and takes it for what comes next (count_one()). */
function countOne(s: Sum, k: number, state: string, next: Next): void {
  s.total++;
  s.count[state] = (s.count[state] ?? 0) + 1;
  if (next !== '' && (s.next === '' || NEXT.indexOf(next) < NEXT.indexOf(s.next))) {
    s.next = next;
    s.nextAt = k;
  }
}

/** Whether the plane has other servos or surfaces than the batch's (other()). */
function other(b: Batch, then: Shape, now: Plane): boolean {
  return then.type !== now.shape.type || then.target !== now.shape.target || then.count.some((v, a) => v !== now.shape.count[a])
    || POSITIONS.some((_, k) => (now.places.get(k)?.servo ?? '') !== (b.rows.get(k)?.servo ?? ''));
}

/**
 * The summary of a batch (plane_sum_make()).
 * @param b    The batch.
 * @param then The plane as it was: the batch's own shape, or for format 1 that of plane.csv.
 * @param now  The plane as it is, for its last batch; null for an older one, whose rows stand as they were.
 */
export function sumOf(b: Batch, then: Shape, now: Plane | null): Sum {
  const s: Sum = {
    run: b.run, figs: b.run === 'test' ? 3 : 2, rows: [], total: 0, count: {}, apart: 0, changed: now !== null && other(b, then, now),
    next: '', nextAt: -1,
  };
  const countIn = (e: Side): void => {
    if (e.mark === '' || e.mark === 'OLD_GOALS') countOne(s, e.at, e.state, nextOf(e));
  };
  for (const k of list(then)) {
    if (!takes(then, k, b.run)) {
      s.apart += b.rows.has(k) ? 1 : 0;
      continue;
    }
    const m = mate(then, k);
    // The right one of a pair comes with its left one.
    if ((m >= 0 && POSITIONS[k]!.right) || (!b.rows.has(k) && !b.rows.has(m))) continue;
    const left = sideOf(b, k, now);
    const right = m >= 0 ? sideOf(b, m, now) : null;
    countIn(left);
    if (right !== null) countIn(right);
    s.rows.push({ left, right, diffs: differ(b, left, right) });
  }
  // A position whose servo has no result of this batch is open.
  for (const k of now !== null ? list(now.shape) : []) {
    const id = now!.places.get(k)?.servo ?? '';
    if (id !== '' && id !== (b.rows.get(k)?.servo ?? '') && takes(now!.shape, k, b.run)) countOne(s, k, 'open', 'OPEN');
  }
  return s;
}
