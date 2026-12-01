// The rows of a file as trimmed cells, in the order log_csv_build() takes
// them (log_csv_each_row() of shared/logfile/log_csv.c), and a cell read
// as a number the way the marks and the figures read one.

import { RowReader } from './rows.ts';
import { type Analysis, hasContent, nextRow, trim } from './csv.ts';
import { parseWith } from './numbers.ts';

/**
 * log_csv_each_row(): fn for every row the build takes, blank rows
 * skipped, at most an.rowCount; fn returning false ends the walk.
 */
export function eachRow(text: string, an: Analysis, fn: (row: number, cells: string[]) => boolean): void {
  const r = new RowReader(text);
  if (nextRow(r, an.delimiter) === null) return;
  let i = 0;
  let row;
  while (i < an.rowCount && (row = nextRow(r, an.delimiter)) !== null) {
    if (!hasContent(row.fields)) continue;
    if (!fn(i, row.fields.map(trim))) break;
    i++;
  }
}

/** Cell c of a row, "" for a column the row or the file lacks. */
export const cellOf = (cells: readonly string[], c: number): string => (c >= 0 && c < cells.length ? cells[c]! : '');

/** A cell as a 32-bit float in the file's convention; NaN for an empty cell or one that is no number. */
export function cellNum(an: Analysis, s: string): number {
  if (s === '') return NaN;
  const v = parseWith(s, an.convention);
  return v === null ? NaN : Math.fround(v);
}
