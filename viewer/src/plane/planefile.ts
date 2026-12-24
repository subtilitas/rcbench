// plane.csv: the plane as it is now (shared/plane/plane_file.c).  The page
// shows the servos, ports, angles and results; the node's address, the
// supply and the directions learned are held to their number of cells and
// not read.

import {
  ASKS, ASK_RANGE, GROUP_COLUMNS, PLANE_COLUMNS, PLANE_FORMAT, PLANE_HEAD, PLANE_MAX, POSITIONS, RUNS, STATES, TAILS, TARGETS, TYPES,
} from '../gen/plane_tables.ts';
import { type Goals, type Line, Refused, type Result, bare, cellsOf, frame, goalsOk, place, readWhole, servoId, together, whole } from './lines.ts';
import { type Shape, freshCounts, has, list } from './shape.ts';

/** A position of the plane. */
export interface Place { name: string; servo: string; port: string; state: string; run: string }

/** A plane's file in memory. */
export interface Plane {
  shape: Shape;
  /** The kind of its last batch, 'none' for no batch, and that batch's number. */
  run: string; batch: number;
  goals: Map<string, Goals>;
  /** By the position's place in POSITIONS. */
  places: Map<number, Place>;
}

/** Degrees with one decimal at most, in tenths (tenths()). */
function tenths(s: string, no: number): number {
  if (!/^\d{1,3}(\.\d)?$/.test(s)) throw new Refused('VALUE', no);
  return Math.round(Number(s) * 10);
}

/** Holds what a value has to be. */
function need(ok: boolean, no: number, err: 'VALUE' | 'RULE' | 'MISSING' | 'KEY' | 'TWICE'): void {
  if (!ok) throw new Refused(err, no);
}

/** The lines before the groups: `type`, the counts, the target, `run` and `batch`. */
function readItems(lines: readonly Line[], end: Line): { shape: Shape; run: string; batch: number } {
  const seen = new Set<string>();
  const shape: Shape = { type: -1, target: 0, count: [] };
  let run = '';
  let batch = 0;
  for (const { no, text } of lines) {
    const comma = text.indexOf(',');
    if (comma < 0) throw new Refused('MALFORMED', no);
    const key = text.slice(0, comma);
    const value = bare(text.slice(comma + 1));
    if (value.includes(',')) throw new Refused('MALFORMED', no);
    need(key === 'type' || shape.type >= 0, no, 'MISSING');
    const ask = (ASKS as readonly string[]).indexOf(key);
    const node = key === 'node_address' || key === 'node_name';
    need(['type', 'run', 'batch', 'target'].includes(key) || (node && TARGETS[shape.target] === 'node')
      || (ask >= 0 && (ASK_RANGE[shape.type]![ask]?.[0] ?? 0) !== (ASK_RANGE[shape.type]![ask]?.[1] ?? 0)), no, 'KEY');
    need(!seen.has(key), no, 'TWICE');
    seen.add(key);
    if (key === 'type') {
      shape.type = place(value, TYPES, no);
      shape.count = freshCounts(shape.type);
    } else if (key === 'target') {
      shape.target = place(value, TARGETS, no);
    } else if (key === 'run') {
      run = RUNS[place(value, RUNS, no)]!;
    } else if (key === 'batch') {
      need(run !== '', no, 'MISSING');
      batch = run === 'none' ? place(value, ['none'], no) : whole(value, 3) ?? -1;
      need(batch >= 0, no, 'VALUE');
    } else if (ask >= 0) {
      const v = key === 'tail' ? place(value, TAILS, no) : whole(value, 3) ?? -1;
      need(v >= 0, no, 'VALUE');
      const r = ASK_RANGE[shape.type]![ask]!;
      need(v >= r[0] && v <= r[1], no, 'RULE');
      shape.count[ask] = v;
    }
  }
  const asked = ASKS.filter((_, a) => { const r = ASK_RANGE[shape.type]?.[a]; return r !== null && r !== undefined && r[0] !== r[1]; });
  const nodes = TARGETS[shape.target] === 'node' ? ['node_address', 'node_name'] : [];
  need(['type', 'target', 'batch', ...nodes, ...asked].every((k) => seen.has(k)), end.no, 'MISSING');
  return { shape, run, batch };
}

/** The groups' rows. */
function readGroups(lines: readonly Line[], shape: Shape, end: Line): Map<string, Goals> {
  const groups = [...new Set(list(shape).map((k) => POSITIONS[k]!.group))].filter((g) => g !== '');
  const seen = new Set<string>();
  const goals = new Map<string, Goals>();
  for (const { no, text } of lines) {
    const c = cellsOf(text, GROUP_COLUMNS.split(',').length, no);
    need(groups.includes(c[0]!), no, 'KEY');
    need(!seen.has(c[0]!), no, 'TWICE');
    seen.add(c[0]!);
    if (!together(c.slice(1, 5), no, 'MALFORMED')) {
      if (c[5] !== '') throw new Refused('MALFORMED', no);
      continue;
    }
    const reserve = whole(c[3]!, 3);
    const mm = c[5] === '' ? 0 : whole(c[5]!, 3);
    if (reserve === null || mm === null || (c[5] !== '' && mm === 0)) throw new Refused('VALUE', no);
    const g = { up: tenths(c[1]!, no), down: tenths(c[2]!, no), reserve, tol: tenths(c[4]!, no) };
    need(goalsOk(g) && (mm === 0 || (mm >= 10 && mm <= 500)), no, 'RULE');
    goals.set(c[0]!, g);
  }
  need(groups.every((g) => seen.has(g)), end.no, 'MISSING');
  return goals;
}

/** The positions' rows. */
function readPlaces(lines: readonly Line[], shape: Shape, run: string, end: Line): Map<number, Place> {
  const places = new Map<number, Place>();
  for (const { no, text } of lines) {
    const c = cellsOf(text, PLANE_COLUMNS.split(',').length, no);
    const k = POSITIONS.findIndex((p) => p.key === c[0]);
    need(has(shape, k), no, 'KEY');
    need(!places.has(k), no, 'TWICE');
    const servo = servoId(c[2]!);
    need(c[2] === '' || servo !== '', no, 'RULE');
    const node = TARGETS[shape.target] === 'node';
    need(c[3] === '' || (node ? /^S[1-9]$/ : /^P[1-9]$/).test(c[3]!), no, 'VALUE');
    need(node || c[3] === '' || c[3]! <= 'P4', no, 'RULE');
    const others = [...places.values()];
    need(servo === '' || !others.some((o) => o.servo === servo), no, 'RULE');
    need(c[3] === '' || !others.some((o) => o.port === c[3]), no, 'RULE');
    together(c.slice(5, 8), no, 'MALFORMED');
    const state = STATES[place(c[8]!, STATES, no)]!;
    const ended = state !== 'open' && state !== 'skipped';
    need((servo !== '' || (c[9] === '' && !ended)) && !(ended && run === 'none'), no, 'RULE');
    places.set(k, { name: c[1]!, servo, port: c[3]!, state, run: c[9]! });
  }
  need(list(shape).every((k) => places.has(k)), end.no, 'MISSING');
  return places;
}

/** Whether a file is a plane's, by its line 1. */
export const isPlane = (text: string): boolean => text.replace(/^ï»¿/, '').startsWith(PLANE_HEAD);

/** Reads plane.csv (plane_file_parse()). */
export const readPlane = (text: string): Result<Plane> => readWhole(() => {
  const { lines } = frame(text, PLANE_HEAD, PLANE_FORMAT, PLANE_MAX, 3);
  const end = lines.at(-1)!;
  const at = (head: string): number => lines.findIndex((l) => bare(l.text) === head);
  const g = at(GROUP_COLUMNS);
  const p = at(PLANE_COLUMNS);
  const items = readItems(lines.slice(0, g >= 0 ? g : p >= 0 ? p : -1), lines[g >= 0 ? g : p] ?? end);
  if (g < 0 || p < g) throw new Refused('MISSING', (lines[p] ?? end).no);
  const goals = readGroups(lines.slice(g + 1, p), items.shape, lines[p]!);
  return { ...items, goals, places: readPlaces(lines.slice(p + 1, -1), items.shape, items.run, end) };
});
