// What plane.csv and batch_NNN.csv have in common, read as the panel reads
// them (shared/plane/plane_file.c, plane_batch_file.c): lines, cells, the
// format in line 1, the line `end` and the checksum behind it.  A file is
// read whole or refused with a reason and a line.  Every text here is a byte
// string (reader/bytes.ts).

/** Why a file is refused, plane_file_err_t without its prefix. */
export type FileError = 'OVERSIZED' | 'NOT_PLANE' | 'VERSION' | 'NEWER' | 'TRUNCATED' | 'CHECKSUM' | 'MALFORMED' | 'KEY' | 'TWICE'
  | 'VALUE' | 'MISSING' | 'RULE';

/** A refusal: thrown by the readers, caught by readWhole().  Line 0 is the whole file. */
export class Refused extends Error {
  readonly err: FileError;
  readonly line: number;
  readonly format: number;
  constructor(err: FileError, line = 0, format = 0) {
    super(err);
    this.err = err;
    this.line = line;
    this.format = format;
  }
}

const BOM = 'ï»¿';

/** CRC-32 of a byte string going on from another (base_crc32_fast()). */
export function crc32(crc: number, s: string): number {
  let c = ~crc;
  for (let i = 0; i < s.length; i++) {
    c ^= s.charCodeAt(i);
    for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (c & 1 ? 0xedb88320 : 0);
  }
  return ~c >>> 0;
}

/** A line without the commas a spreadsheet puts at its end. */
export const bare = (s: string): string => s.replace(/,+$/, '');

/** The file's lines, each without its line end. */
function linesOf(text: string): string[] {
  const body = text.startsWith(BOM) ? text.slice(BOM.length) : text;
  const out = body.split('\n');
  if (out.at(-1) === '') out.pop();
  // A last line without its LF keeps a CR, as on the panel.
  return out.map((l, i) => (l.endsWith('\r') && (i < out.length - 1 || body.endsWith('\n')) ? l.slice(0, -1) : l));
}

/** A whole number of up to `digits` digits, or null. */
export function whole(s: string, digits: number): number | null {
  return s.length > 0 && s.length <= digits && /^\d+$/.test(s) ? Number(s) : null;
}

/** The place of a word in a list of the file's words; refused when it is none. */
export function place(s: string, words: readonly string[], line: number, err: FileError = 'VALUE'): number {
  const k = words.indexOf(s);
  if (k < 0) throw new Refused(err, line);
  return k;
}

/** A row's cells; empty ones behind the last are taken. */
export function cellsOf(line: string, want: number, no: number): string[] {
  const c = line.split(',');
  if (c.length < want || c.slice(want).some((x) => x !== '')) throw new Refused('MALFORMED', no);
  return c.slice(0, want);
}

/** Whether cells are all filled; refused when some are. */
export function together(c: readonly string[], no: number, err: FileError): boolean {
  const have = c.filter((x) => x !== '').length;
  if (have !== 0 && have !== c.length) throw new Refused(err, no);
  return have > 0;
}

/** The servo's id as the panel writes it, upper case; '' for one that breaks its rules (servo_id_parse()). */
export function servoId(s: string): string {
  const m = /^([A-Z0-9\-_][A-Z0-9 \-_.]*)-[0-9A-Z]{5}$/.exec(s.toUpperCase());
  return m !== null && s.length <= SERVO_ID_MAX && !m[1]!.endsWith(' ') ? s.toUpperCase() : '';
}
/** SERVO_ID_MAX (servo_id.h): 17 of the prefix, the dash, 5 of the serial. */
const SERVO_ID_MAX = 23;

/** The goals of a group or of a run, tenths of a degree and %. */
export interface Goals { up: number; down: number; reserve: number; tol: number }

/** Whether goals are in their ranges (plane_goals_check()). */
export const goalsOk = (g: Goals): boolean => [g.up, g.down].every((v) => v >= 5 && v <= 900 && v > 2 * g.tol) && g.reserve <= 50
  && g.tol >= 1 && g.tol <= 50;

/** Whether two goals ask for the same (plane_batch_goals_stand()). */
export const sameGoals = (a: Goals, b: Goals): boolean => a.up === b.up && a.down === b.down && a.reserve === b.reserve && a.tol === b.tol;

/** A line that counts, with its number from 1. */
export interface Line { no: number; text: string }

/** Holds line 1, the size and the end of a file, and returns its format and the lines between that count. */
export function frame(text: string, head: string, newest: number, most: number, digits: number): { format: number; lines: Line[] } {
  if (text.length > most) throw new Refused('OVERSIZED');
  const all = linesOf(text);
  const first = all[0] ?? '';
  if (!first.startsWith(head)) throw new Refused('NOT_PLANE', 1);
  const format = whole(bare(first.slice(head.length)), digits);
  if (format === null || format === 0) throw new Refused('VERSION', 1);
  if (format > newest) throw new Refused('NEWER', 1, format);
  const end = all.findIndex((l) => bare(l) === 'end');
  if (end < 0) throw new Refused('TRUNCATED', all.length);
  let sum = 0;
  for (const l of all.slice(0, end + 1)) sum = crc32(sum, `${l}\n`);
  const want = `checksum,${sum.toString(16).toUpperCase().padStart(8, '0')}`;
  let summed = false;
  all.slice(end + 1).forEach((l, k) => {
    if (bare(l) === '') return;
    if (summed || bare(l) !== want) throw new Refused('CHECKSUM', end + 2 + k);
    summed = true;
  });
  const lines: Line[] = [];
  all.slice(1, end).forEach((l, k) => {
    if (bare(l) !== '' && !l.startsWith('#')) lines.push({ no: k + 2, text: l });
  });
  return { format, lines: [...lines, { no: end + 1, text: 'end' }] };
}

/** What a reader gives: the value, or why there is none. */
export type Result<T> = { ok: true; value: T } | { ok: false; err: FileError; line: number; format: number };

/** Runs a reader and catches its refusal. */
export function readWhole<T>(read: () => T): Result<T> {
  try {
    return { ok: true, value: read() };
  } catch (e) {
    if (e instanceof Refused) return { ok: false, err: e.err, line: e.line, format: e.format };
    throw e;
  }
}
