// batch_NNN.csv: a batch's results (shared/plane/plane_batch_file.c), formats
// 1 to 5.  Format 4 ends after `angles`, format 3 after `neutral_was_dus`, format 2 after `restore_2`.  Format 1 has neither the line `plane` nor the cells after `run`:
// what those say is not known then, neither what its throws were read about.

import {
  ASKS, ASK_RANGE, BATCH_CELLS, BATCH_COLUMNS, BATCH_FORMAT, BATCH_HEAD, BATCH_MAX, BOUND, CENTERS, MAKERS, POSITIONS, PULSES, RUNS, STATES,
  TARGETS, TYPES,
} from '../gen/plane_tables.ts';
import { type Goals, Refused, type Result, bare, cellsOf, frame, goalsOk, place, readWhole, servoId, together, whole } from './lines.ts';
import type { Plane } from './planefile.ts';
import type { Shape } from './shape.ts';

/** What a batch holds of a position (plane_row_t); null for what is not there. */
export interface Row {
  servo: string; port: string; state: string; code: number;
  goals: Goals | null;
  /** The throws at 1000us and 2000us, 0.1°, up and left positive. */
  throws: [number, number] | null;
  /** The ends toward 1000us and 2000us, us; which bind; the first pulse at which each binds, 0 for none. */
  ends: [number, number] | null; binds: string; bindUs: [number, number];
  /** Currents, mA; 0 for none but `idle`. */
  idle: number | null; peak: number; hold: number; free: [number, number];
  family: string; run: string;
  /** What the throws are about: the hinge line, NODE AXIS, or not known; the line's angle off the axis, 0.1°. */
  about: 'LINE' | 'AXIS' | 'UNKNOWN'; line: number;
  travel: number;
  /** What a pulse of 1000us gives; '' while nobody has said it. */
  way: '' | 'up' | 'down';
  /** The currents are this servo's port's, on a servo node. */
  own: boolean;
  supply: number;
  /** The two values before a run that failed after a write; 0 for none. */
  restore: [number, number];
  /** LIMIT RUN: the share of the travel, %, of an end a person chose not to write; null for none. */
  left: [number | null, number | null];
  /** FINE CENTER: '' while no person has said that the surface stands straight, else as it was or with a new center. */
  center: string;
  /** NEUTRAL before FINE CENTER's first write, 0.1us; 0 for none. */
  centerWas: number;
  /** LIMIT RUN, TEST: the angle source was on and did not answer at the start, so the run went without angles. */
  noAngles: boolean;
  /** RUDDER AUTO: the share of the servo's whole travel each goal uses, %; null for none. */
  used: [number, number] | null;
  /** The factor of the servo arm, or else of the rudder horn, that makes the travel fit, 0.1; 0 for none. */
  arm: number; horn: number;
}

/** A batch's file in memory. */
export interface Batch {
  format: number; number: number; run: string; writes: boolean; pulses: string;
  /** The plane as it was; null for format 1. */
  shape: Shape | null;
  /** Its target; for format 1 by the letter of the last port in the file, `check` included. */
  target: number;
  /** By the position's place in POSITIONS. */
  rows: Map<number, Row>;
}

/** A whole number up to 65535. */
function num(s: string, no: number): number {
  const v = whole(s, 5);
  if (v === null || v > 65535) throw new Refused('VALUE', no);
  return v;
}

/** A whole number, 0 for an empty cell. */
const numOr0 = (s: string, no: number): number => (s === '' ? 0 : num(s, no));

/** Degrees with one decimal at most, in tenths, 180° at most (deg()). */
function deg(s: string, no: number): number {
  const m = /^(-?)(\d{1,5})(?:\.(\d))?$/.exec(s);
  if (m === null || Number(m[2]) > 180) throw new Refused('VALUE', no);
  const v = Number(m[2]) * 10 + Number(m[3] ?? 0);
  return m[1] === '-' ? -v : v;
}

/** `plane,glider bench 2 2 1 ...`: the plane as it was. */
function readShape(s: string, no: number): Shape {
  const w = s.split(' ');
  if (w.length !== 2 + ASKS.length) throw new Refused('VALUE', no);
  const type = place(w[0]!, TYPES, no);
  const count = w.slice(2).map((v) => num(v, no));
  count.forEach((v, a) => {
    const r = ASK_RANGE[type]![a];
    if (v > 255 || (r !== null && r !== undefined && r[0] !== r[1] && (v < r[0] || v > r[1]))) throw new Refused('VALUE', no);
  });
  return { type, target: place(w[1]!, TARGETS, no), count };
}

/** The goals' cells. */
function readGoals(c: Record<string, string>, no: number): Goals | null {
  const cells = [c.up_left_deg!, c.down_right_deg!, c.reserve_pct!, c.tolerance_deg!];
  if (!together(cells, no, 'VALUE')) return null;
  const g = { up: deg(cells[0]!, no), down: deg(cells[1]!, no), reserve: num(cells[2]!, no), tol: deg(cells[3]!, no) };
  if (!goalsOk(g)) throw new Refused('VALUE', no);
  return g;
}

/** Two cells that are filled or empty together. */
function two(a: string, b: string, no: number, read: (s: string, no: number) => number): [number, number] | null {
  return together([a, b], no, 'VALUE') ? [read(a, no), read(b, no)] : null;
}

/** The servo as the run left it: its family's word; the rest is held to its cells. */
function readFamily(c: Record<string, string>, no: number): string {
  const family = MAKERS.slice(0, 4)[place(c.family!, MAKERS.slice(0, 4), no)]!;
  const values = [c.value_1!, c.value_2!, c.neutral_dus!, c.lower_dus!, c.upper_dus!];
  if (family === '') {
    if ([c.model!, c.serial!, ...values, c.reversed!, c.drive!].some((x) => x !== '')) throw new Refused('VALUE', no);
    return '';
  }
  if (num(c.drive!, no) > 2) throw new Refused('VALUE', no);
  if (together([...values, c.reversed!], no, 'VALUE')) {
    for (const v of values) num(v, no);
    place(c.reversed!, ['no', 'yes'], no);
  }
  return family;
}

/** A share, 0 to 99%; null for an empty cell (read_left()). */
function share(s: string, no: number): number | null {
  const v = s === '' ? null : num(s, no);
  if (v !== null && v > 99) throw new Refused('VALUE', no);
  return v;
}

/** A lever's factor, 0.1 to 9.9, in tenths; 0 for an empty cell (read_lever()). */
function lever(s: string, no: number): number {
  const v = s === '' ? 0 : deg(s, no);
  if (s !== '' && (v < 1 || v > 99)) throw new Refused('VALUE', no);
  return v;
}

/** The linkage check's cells (read_linkage()). */
function readLinkage(c: Record<string, string>, no: number): Pick<Row, 'used' | 'arm' | 'horn'> {
  const used = two(c.used_1000us_pct ?? '', c.used_2000us_pct ?? '', no, num);
  const [arm, horn] = [lever(c.arm_x ?? '', no), lever(c.horn_x ?? '', no)];
  if (used === null ? arm + horn > 0 : used.some((v) => v < 1 || v > 999)) throw new Refused('VALUE', no);
  return { used, arm, horn };
}

/** The cells since format 2; for format 1 what they say is not known. */
function readMore(c: Record<string, string>, no: number, format: number, throws: boolean): Pick<Row, 'about' | 'line' | 'travel' | 'hold' | 'free' | 'way' | 'own' | 'supply' | 'restore' | 'left' | 'center' | 'centerWas' | 'noAngles' | 'used' | 'arm' | 'horn'> {
  if (format < 2) {
    return { about: throws ? 'UNKNOWN' : 'AXIS', line: 0, travel: 0, hold: 0, free: [0, 0], way: '', own: false, supply: 0, restore: [0, 0], left: [null, null], center: '', centerWas: 0, noAngles: false, used: null, arm: 0, horn: 0 };
  }
  const about = c.line_deg === 'unknown' ? 'UNKNOWN' : c.line_deg === '' ? 'AXIS' : 'LINE';
  const supply = c.supply_v === '' ? 0 : deg(c.supply_v!, no);
  if (supply < 0 || supply > 255) throw new Refused('VALUE', no);
  return {
    about, line: about === 'LINE' ? deg(c.line_deg!, no) : 0, travel: numOr0(c.travel_ms!, no), hold: numOr0(c.hold_ma!, no),
    free: [numOr0(c.free_1000us_ma!, no), numOr0(c.free_2000us_ma!, no)],
    way: (['', 'up', 'down'] as const)[place(c.way_1000us!, ['', 'up', 'down'], no)]!,
    own: place(c.current_of!, ['rail', 'port'], no) === 1, supply, restore: [numOr0(c.restore_1!, no), numOr0(c.restore_2!, no)],
    left: [share(c.left_1000us_pct ?? '', no), share(c.left_2000us_pct ?? '', no)],
    center: CENTERS[place(c.center ?? '', CENTERS, no)]!, centerWas: numOr0(c.neutral_was_dus ?? '', no),
    noAngles: place(c.angles ?? '', ['', 'none'], no) === 1, ...readLinkage(c, no),
  };
}

/** A port: P1 to P4 or S1 to S9, of the plane's target where it is known. */
function readPort(s: string, no: number): string {
  if (s !== '' && !/^(P[1-4]|S[1-9])$/.test(s)) throw new Refused('VALUE', no);
  return s;
}

/** A position's row. */
function readRow(names: readonly string[], text: string, no: number, format: number): Row {
  const c = Object.fromEntries(cellsOf(text, names.length, no).map((x, i) => [names[i]!, x]));
  const servo = servoId(c.servo!);
  if (servo === '' || !/^[ -~]{0,31}$/.test(c.run!)) throw new Refused('VALUE', no);
  const throws = two(c.throw_1000us_deg!, c.throw_2000us_deg!, no, deg);
  const ends = two(c.end_1000us_us!, c.end_2000us_us!, no, num);
  const binds = BOUND[place(c.binds!, BOUND, no)]!;
  if ((binds !== '') !== (ends !== null)) throw new Refused('VALUE', no);
  place(c.maker!, MAKERS, no);
  return {
    servo, port: readPort(c.port!, no), state: STATES[place(c.state!, STATES, no)]!, code: num(c.reason!, no), goals: readGoals(c, no),
    throws, ends, binds, bindUs: [numOr0(c.bind_1000us_us!, no), numOr0(c.bind_2000us_us!, no)],
    idle: c.idle_ma === '' ? null : num(c.idle_ma!, no), peak: numOr0(c.peak_ma!, no), family: readFamily(c, no), run: c.run!,
    ...readMore(c, no, format, throws !== null),
  };
}

/**
 * The plane as it was (plane_batch_then()): the batch's own shape; for format 1 the counts of plane.csv with the target its ports
 * say.  Undefined for format 1 without a plane.csv.
 */
export const thenOf = (b: Batch, now: Plane | null): Shape | undefined => b.shape ?? (now === null ? undefined : { ...now.shape, target: b.target });

/** Reads batch_NNN.csv (plane_batch_parse() without a plane). */
export const readBatch = (text: string): Result<Batch> => readWhole(() => {
  const { format, lines } = frame(text, BATCH_HEAD, BATCH_FORMAT, BATCH_MAX, 5);
  const columns = BATCH_COLUMNS.split(',').slice(0, BATCH_CELLS[format - 1]).join(',');
  const keys = ['batch', 'run', 'writes', 'pulses', 'check', ...(format >= 2 ? ['plane'] : [])];
  const end = lines.pop()!;
  const values = keys.map((key, i) => {
    const l = lines[i] ?? end;
    if (!l.text.startsWith(`${key},`)) throw new Refused('MISSING', l.no);
    return { no: l.no, v: bare(l.text).slice(key.length + 1) };
  });
  const [number, run, writes, pulses, check, plane] = values as [typeof values[0], ...typeof values];
  const b: Batch = {
    format, number: num(number!.v, number!.no), run: RUNS[place(run!.v, RUNS, run!.no)]!,
    writes: place(writes!.v, ['no', 'yes'], writes!.no) === 1, pulses: PULSES[place(pulses!.v, PULSES, pulses!.no)]!,
    shape: plane !== undefined ? readShape(plane.v, plane.no) : null, target: 0, rows: new Map(),
  };
  if (b.number > 999) throw new Refused('VALUE', number!.no);
  if (b.run === 'none') throw new Refused('VALUE', run!.no);
  if (b.run === 'rudder_auto' && b.pulses === 'narrow_760') throw new Refused('VALUE', pulses!.no);
  const ports = check!.v === 'none' ? [] : check!.v.split(' ').map((p) => { if (p === '') throw new Refused('VALUE', check!.no); return readPort(p, check!.no); });
  const head = lines[keys.length] ?? end;
  if (bare(head.text) !== columns) throw new Refused('MISSING', head.no);
  const names = columns.split(',');
  for (const { no, text } of lines.slice(keys.length + 1)) {
    const cells = cellsOf(text, names.length, no);
    const k = POSITIONS.findIndex((p) => p.key === cells[0]);
    if (k < 0) throw new Refused('KEY', no);
    if (b.rows.has(k)) throw new Refused('TWICE', no);
    b.rows.set(k, readRow(names, text, no, format));
  }
  ports.push(...[...b.rows.values()].map((r) => r.port));
  b.target = b.shape?.target ?? (ports.filter((x) => x !== '').at(-1)?.startsWith('S') ? 1 : 0);
  return b;
});
