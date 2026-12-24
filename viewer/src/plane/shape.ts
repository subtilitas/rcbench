// A plane's positions as the panel lists them (shared/plane/plane.c): which
// ones the counts of its type show, their counterparts and their names.

import { ASKS, ASK_RANGE, POSITIONS, type Position, type Words } from '../gen/plane_tables.ts';

/** What a plane is: its type and its target, each a place in its list, and its counts by ASKS. */
export interface Shape { type: number; target: number; count: number[] }

const TAIL = ASKS.indexOf('tail');
const TAIL_V = 2;
const TAIL_HIDES = [ASKS.indexOf('elevators'), ASKS.indexOf('rudders')];

/** Whether the plane has position `k` of POSITIONS (shown()): a V tail takes the place of elevators and rudders. */
export function has(s: Shape, k: number): boolean {
  const d = POSITIONS[k];
  return d !== undefined && s.count[d.ask]! >= d.nth && !(s.count[TAIL] === TAIL_V && TAIL_HIDES.includes(d.ask));
}

/** The positions of a plane, in the panel's order. */
export const list = (s: Shape): number[] => POSITIONS.map((_, k) => k).filter((k) => has(s, k));

/** The counterpart that is there, -1 for none. */
export function mate(s: Shape, k: number): number {
  const m = POSITIONS[k]!.mate;
  return m >= 0 && has(s, m) ? m : -1;
}

/** A type's counts before any is read: those with one value have it. */
export const freshCounts = (type: number): number[] => ASK_RANGE[type]!.map((r) => r?.[0] ?? 0);

const many = (s: Shape, d: Position): boolean => s.count[d.ask]! > 1;

/** A position's own name (pl_pos_name() without a person's). */
export const nameOf = (s: Shape, k: number): Words => (many(s, POSITIONS[k]!) ? POSITIONS[k]!.many : POSITIONS[k]!.one);

/** A pair's name (pl_pair_name()). */
export const pairName = (s: Shape, k: number): Words => POSITIONS[k]!.pair![many(s, POSITIONS[k]!) ? 1 : 0];

/** Whether a rudder's throws are left and right. */
export const sideways = (k: number): boolean => POSITIONS[k]!.group === 'rudders';
