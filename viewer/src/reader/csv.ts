// Reading a CSV log without knowing what wrote it: the analysis and the
// build of shared/logfile/log_csv.c, on a byte string.  Two passes over the
// rows (geometry and evidence, then the columns under the settled decimal
// convention), the time column picked by name, header and rise, and the
// chosen columns read into float arrays as the panel reads them.

import {
  COUNTER_NAMES, LOG_DEFAULT_MAX_ROWS, LOG_MAX_COLUMNS, LOG_MAX_SERIES, LOG_NAME_MAX, LOG_ROW_MAX,
  LOG_SAMPLE_MAX, LOG_SAMPLES, LOG_UNIT_MAX, TIME_NAMES,
} from '../gen/tables.ts';
import {
  type Ambig, type Conv, type Votes, UnitTally, addVote, ciContains, cut, ieq, isSpace, lowerAscii, newVotes,
  parseWith, splitValue, timeUnitScale, unitFromHeader, voteResult,
} from './numbers.ts';
import { RowReader, isBlank, sniffFile } from './rows.ts';
import { fieldGroup } from './fields.ts';

/**
 * Why a file cannot be read: a read error, no header, no rows, no numeric column or too many
 * columns.
 */
export type Err = 'OK' | 'READ' | 'NO_HEADER' | 'NO_ROWS' | 'NO_NUMERIC' | 'TOO_MANY_COLUMNS';

/**
 * A column of the analysis: its names, unit, sample cells, counts, whether it is numeric or
 * monotonic, and its range.
 */
export interface Column {
  rawHeader: string; name: string; unit: string; samples: string[];
  nonEmpty: number; parsed: number; bounds: number;
  unitFromValues: boolean; mixedUnits: boolean; numeric: boolean; monotonic: boolean;
  min: number; max: number; first: number; last: number;
}

/**
 * What the first pass finds in a file: the delimiter, the number convention with its votes, the
 * columns, the time column and the row counts.
 */
export interface Analysis {
  delimiter: string; convention: Conv; conventionConfident: boolean; conventionConflict: boolean;
  votes: Votes; columns: Column[]; timeIndex: number; timeUnit: string;
  rowCount: number; raggedRows: number; longRows: number; maxFields: number;
  truncated: boolean; cutRow: boolean;
}

/**
 * What a read may be told: the delimiter, the convention, how to read an ambiguous separator and
 * the most rows and columns.
 */
export interface Options {
  delimiter?: string; convention?: Conv; ambiguousAs?: Ambig; maxRows?: number; maxColumns?: number;
}

/**
 * A field of the data: its name, unit, group, column, range and whether it is constant or in mixed
 * units.
 */
export interface Field {
  name: string; unit: string; group: string; column: number;
  min: number; max: number; constant: boolean; mixedUnits: boolean;
}

/**
 * The numbers of a file: the row count, the time, the values of each field, the time name and unit,
 * the unparsed cells and the rate figures.  A cell without a number repeats the value before it;
 * `held` has a 1 at each such row of a field, null for a field with a number in every row.
 */
export interface Data {
  count: number; time: Float32Array; values: Float32Array[]; held: (Uint8Array | null)[]; fields: Field[];
  timeName: string; timeUnit: string; unparsedCells: number;
  durationS: number; medianDtS: number; maxGapS: number; rateHz: number;
}

/** trim(): C isspace() off both ends. */
export function trim(s: string): string {
  let a = 0;
  let b = s.length;
  while (a < b && isSpace(s[a])) a++;
  while (b > a && isSpace(s[b - 1])) b--;
  return a === 0 && b === s.length ? s : s.slice(a, b);
}

/**
 * The next row with content of the reader, the stored fields and the true field count; null at the
 * end.
 */
export function nextRow(r: RowReader, delimiter: string): { fields: string[]; total: number } | null {
  for (;;) {
    const row = r.row(delimiter, LOG_ROW_MAX, LOG_MAX_COLUMNS);
    if (row === null) return null;
    if (row.total > 1) return row;
    if (row.fields.length === 1 && trim(row.fields[0]!) !== '') return row;
  }
}

/** Tells whether any field of a row holds more than white space. */
export const hasContent = (fields: string[]): boolean => fields.some((f) => trim(f) !== '');
const timeName = (name: string): boolean => TIME_NAMES.some((n) => ieq(name, n));
const counterName = (name: string): boolean => COUNTER_NAMES.some((n) => ieq(name, n));

/** time_suffix(): "s", "ms", "us" or "ns" after a header's last underscore, and the stem before it. */
function timeSuffix(header: string): { unit: string; stem: string } | null {
  let h = 0;
  while (isSpace(header[h])) h++;
  const s = header.slice(h);
  const bar = s.lastIndexOf('_');
  if (bar <= 0) return null;
  let len = s.length - bar - 1;
  while (len > 0 && isSpace(s[bar + len])) len--;
  for (const u of ['s', 'ms', 'us', 'ns']) {
    if (u.length !== len) continue;
    if (lowerAscii(s.slice(bar + 1, bar + 1 + len)) !== u) continue;
    return { unit: u, stem: s.slice(0, Math.min(bar, LOG_NAME_MAX - 1)) };
  }
  return null;
}

function guessTimeUnit(col: Column): string {
  let u = '';
  for (const c of col.unit) {
    if (u.length + 1 >= LOG_UNIT_MAX) break;
    if (c === '(' || c === ')' || c === '[' || c === ']') continue;
    u += lowerAscii(c);
  }
  if (timeUnitScale(u) > 0) return u;
  const suffix = timeSuffix(col.rawHeader);
  if (suffix !== null) return suffix.unit;
  if (ciContains(col.rawHeader, 'millis')) return 'ms';
  if (ciContains(col.rawHeader, 'micros')) return 'us';
  if (col.parsed < 2) return 's';
  const span = col.last - col.first;
  return span > 5e6 ? 'us' : span > 5e3 ? 'ms' : 's';
}

/** tail_cut(): 1 when the file ends inside a row, 0 when not, -1 when its last 4096 bytes are blanks. */
function tailCut(text: string): number {
  let end = text.length;
  let scanned = 0;
  while (end > 0) {
    if (scanned >= 4096) return -1;
    const n = Math.min(end, 256);
    for (let i = end; i > end - n; i--) {
      const c = text[i - 1]!;
      if (!isBlank(c)) return c !== '\n' ? 1 : 0;
    }
    end -= n;
    scanned += n;
  }
  return 0;
}

const emptyColumn = (): Column => ({
  rawHeader: '', name: '', unit: '', samples: [], nonEmpty: 0, parsed: 0, bounds: 0,
  unitFromValues: false, mixedUnits: false, numeric: false, monotonic: true, min: 0, max: 0, first: 0, last: 0,
});

/** log_csv_analyse(): the file's delimiter, convention, columns and time column. */
export function analyse(text: string, opts: Options = {}): { err: Err; an: Analysis } {
  const maxRows = opts.maxRows !== undefined && opts.maxRows > 0 ? opts.maxRows : LOG_DEFAULT_MAX_ROWS;
  const ambiguousAs: Ambig = opts.ambiguousAs ?? 'THOUSANDS';
  const delimiter = opts.delimiter ?? sniffFile(text);
  const an: Analysis = {
    delimiter, convention: 'EN', conventionConfident: false, conventionConflict: false, votes: newVotes(),
    columns: [], timeIndex: -1, timeUnit: '', rowCount: 0, raggedRows: 0, longRows: 0, maxFields: 0,
    truncated: false, cutRow: false,
  };

  // Pass one: geometry and the evidence for the convention.
  const tail = tailCut(text);
  let r = new RowReader(text);
  let row = nextRow(r, delimiter);
  if (row === null) {
    an.cutRow = r.cut;
    return { err: 'NO_HEADER', an };
  }
  const mc = opts.maxColumns ?? LOG_MAX_COLUMNS;
  const ceiling = mc > 0 && mc < LOG_MAX_COLUMNS ? mc : LOG_MAX_COLUMNS;
  if (row.total > ceiling) return { err: 'TOO_MANY_COLUMNS', an };
  const nColumns = row.total;
  an.maxFields = row.total;
  for (let c = 0; c < nColumns; c++) {
    const col = emptyColumn();
    if (c < row.fields.length) col.rawHeader = cut(trim(row.fields[c]!), LOG_NAME_MAX);
    an.columns.push(col);
  }
  const votes = newVotes();
  while (an.rowCount < maxRows && (row = nextRow(r, delimiter)) !== null) {
    if (!hasContent(row.fields)) continue;
    if (row.total !== nColumns) an.raggedRows++;
    if (r.overflow) an.longRows++;
    if (row.total > an.maxFields) an.maxFields = row.total;
    for (let c = 0; c < row.fields.length && c < nColumns; c++) {
      const cell = trim(row.fields[c]!);
      if (cell !== '') addVote(votes, cell);
    }
    an.rowCount++;
  }
  let cutRow: boolean;
  if (an.rowCount >= maxRows) {
    let atEnd = true;
    cutRow = false;
    while ((row = nextRow(r, delimiter)) !== null) {
      if (hasContent(row.fields)) {
        an.truncated = true;
        if (tail >= 0) {
          cutRow = tail === 1;
          atEnd = false;
          break;
        }
      }
    }
    if (atEnd) cutRow = r.cut;
  } else {
    cutRow = r.cut;
  }
  an.cutRow = cutRow;
  if (an.rowCount === 0) return { err: 'NO_ROWS', an };
  an.votes = votes;
  const res = voteResult(votes, ambiguousAs);
  an.conventionConfident = res.confident;
  an.conventionConflict = res.conflict;
  an.convention = opts.convention ?? res.conv;

  // Pass two: each column under the convention.
  r = new RowReader(text);
  nextRow(r, delimiter);
  const tallies = an.columns.map(() => new UnitTally());
  let seen = 0;
  while (seen < an.rowCount && (row = nextRow(r, delimiter)) !== null) {
    if (!hasContent(row.fields)) continue;
    for (let c = 0; c < nColumns; c++) {
      const col = an.columns[c]!;
      const cell = c < row.fields.length ? trim(row.fields[c]!) : '';
      if (seen < LOG_SAMPLES) col.samples.push(cut(cell, LOG_SAMPLE_MAX));
      if (cell === '') continue;
      col.nonEmpty++;
      const parts = splitValue(cell);
      if (parts !== null) tallies[c]!.add(parts.unit);
      const v = parseWith(cell, an.convention);
      if (v !== null) {
        if (parts !== null && parts.bound) col.bounds++;
        if (col.parsed === 0) {
          col.first = v;
          col.min = v;
          col.max = v;
        } else {
          if (v < col.min) col.min = v;
          if (v > col.max) col.max = v;
          if (v < col.last) col.monotonic = false;
        }
        col.last = v;
        col.parsed++;
      }
    }
    seen++;
  }
  an.columns.forEach((col, c) => {
    const hu = unitFromHeader(col.rawHeader, LOG_NAME_MAX);
    col.name = cut(hu.name === '' ? `column ${c + 1}` : hu.name, LOG_NAME_MAX);
    const dom = tallies[c]!.dominant();
    col.mixedUnits = dom.mixed;
    col.unitFromValues = dom.unit !== '';
    col.unit = cut(col.unitFromValues ? dom.unit : hu.unit, LOG_UNIT_MAX);
    col.numeric = col.nonEmpty > 0 && col.parsed * 5 >= col.nonEmpty * 4;
    col.monotonic = col.monotonic && col.parsed > 1;
  });

  // The time column: named, then headed like one, then a first column that rises.
  const cols = an.columns;
  for (let c = 0; c < cols.length && an.timeIndex < 0; c++) {
    if (!cols[c]!.numeric) continue;
    const suffix = timeSuffix(cols[c]!.rawHeader);
    if (timeName(cols[c]!.name) || (suffix !== null && timeName(suffix.stem))) an.timeIndex = c;
  }
  for (let c = 0; c < cols.length && an.timeIndex < 0; c++) {
    const h = cols[c]!.rawHeader;
    if (cols[c]!.numeric && (ciContains(h, 'time') || ciContains(h, 'zeit') || ciContains(h, 'elapsed') || ciContains(h, 'timestamp'))) {
      an.timeIndex = c;
    }
  }
  if (an.timeIndex < 0 && cols.length > 0 && cols[0]!.numeric && cols[0]!.monotonic && !counterName(cols[0]!.name)) {
    an.timeIndex = 0;
  }
  an.timeUnit = an.timeIndex >= 0 ? cut(guessTimeUnit(cols[an.timeIndex]!), LOG_UNIT_MAX) : 's';
  return { err: 'OK', an };
}

/** log_time_runs_back(): a time below the last finite one before it; values that are not finite are skipped. */
export function timeRunsBack(t: ArrayLike<number>): boolean {
  let last = NaN;
  for (let k = 0; k < t.length; k++) {
    const v = t[k]!;
    if (!Number.isFinite(v)) continue;
    if (Number.isFinite(last) && v < last) return true;
    last = v;
  }
  return false;
}

/**
 * log_csv_build(): the time axis and the chosen columns as float arrays.
 * columns null takes every numeric column that is not the time axis;
 * maxSeries is LOG_MAX_SERIES on the panel and larger in the viewer.
 */
export function build(text: string, a: Analysis, columns: readonly number[] | null, maxSeries = LOG_MAX_SERIES): { err: Err; data: Data | null } {
  const pick: number[] = [];
  const ok = (c: number): boolean => c >= 0 && c < a.columns.length && c !== a.timeIndex && a.columns[c]!.numeric;
  if (columns !== null) {
    for (const c of columns) if (pick.length < maxSeries && ok(c)) pick.push(c);
  } else {
    for (let c = 0; c < a.columns.length && pick.length < maxSeries; c++) if (ok(c)) pick.push(c);
  }
  if (pick.length === 0) return { err: 'NO_NUMERIC', data: null };

  const count = a.rowCount;
  const time = new Float32Array(count);
  const values = pick.map(() => new Float32Array(count));
  const held: (Uint8Array | null)[] = pick.map(() => null);
  const vmin = pick.map(() => 0);
  const vmax = pick.map(() => 0);
  const any = pick.map(() => false);
  let timeScale = 1;
  let tName = '';
  let tUnit = '';
  if (a.timeIndex >= 0) {
    const s = timeUnitScale(a.timeUnit);
    timeScale = s > 0 ? s : 1;
    tName = a.columns[a.timeIndex]!.name;
    tUnit = a.timeUnit;
  }
  const r = new RowReader(text);
  if (nextRow(r, a.delimiter) === null) return { err: 'NO_HEADER', data: null };
  let unparsed = 0;
  let t0 = 0;
  let haveT0 = false;
  let tLast = 0;
  let i = 0;
  let row;
  while (i < count && (row = nextRow(r, a.delimiter)) !== null) {
    if (!hasContent(row.fields)) continue;
    for (let k = 0; k < pick.length; k++) {
      const c = pick[k]!;
      const cell = c < row.fields.length ? trim(row.fields[c]!) : '';
      const v = cell !== '' ? parseWith(cell, a.convention) : null;
      const arr = values[k]!;
      if (v !== null) {
        arr[i] = v;
        if (!any[k]) {
          vmin[k] = v;
          vmax[k] = v;
          any[k] = true;
        } else {
          if (v < vmin[k]!) vmin[k] = v;
          if (v > vmax[k]!) vmax[k] = v;
        }
      } else {
        arr[i] = i > 0 ? arr[i - 1]! : NaN;
        (held[k] ??= new Uint8Array(count))[i] = 1;
        if (cell !== '') unparsed++;
      }
    }
    if (a.timeIndex >= 0) {
      const cell = a.timeIndex < row.fields.length ? trim(row.fields[a.timeIndex]!) : '';
      const p = cell !== '' ? parseWith(cell, a.convention) : null;
      const v = p !== null ? p * timeScale : tLast;
      if (!haveT0) {
        t0 = v;
        haveT0 = true;
      }
      tLast = v;
      time[i] = v - t0;
    } else {
      time[i] = i;
    }
    i++;
  }
  if (i === 0) return { err: 'NO_ROWS', data: null };
  const n = i;
  const data: Data = {
    count: n, time: time.subarray(0, n), values: values.map((v) => v.subarray(0, n)), held, fields: [],
    timeName: tName, timeUnit: tUnit, unparsedCells: unparsed, durationS: 0, medianDtS: 0, maxGapS: 0, rateHz: 0,
  };
  data.fields = pick.map((c, k) => {
    const col = a.columns[c]!;
    return {
      name: col.name, unit: col.unit, group: fieldGroup(col.name, col.unit), column: c,
      min: Math.fround(vmin[k]!), max: Math.fround(vmax[k]!), constant: vmin[k] === vmax[k], mixedUnits: col.mixedUnits,
    };
  });
  // A time axis that runs backwards was the wrong column: rows are numbered instead.
  if (a.timeIndex >= 0 && timeRunsBack(data.time)) {
    for (let j = 0; j < n; j++) data.time[j] = j;
    data.timeName = '';
    data.timeUnit = '';
  }
  if (n > 1) {
    data.durationS = data.time[n - 1]! - data.time[0]!;
    const dts = new Float32Array(n - 1);
    for (let k = 1; k < n; k++) {
      const dt = data.time[k]! - data.time[k - 1]!;
      if (dt > data.maxGapS) data.maxGapS = dt;
      dts[k - 1] = dt;
    }
    dts.sort();
    data.medianDtS = dts[(n - 1) >> 1]!;
    data.rateHz = data.medianDtS > 0 ? 1 / data.medianDtS : 0;
  }
  return { err: 'OK', data };
}
