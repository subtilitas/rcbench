// The CSV reader's byte layer, as shared/logfile/log_reader.c: the row
// splitter with quotes, doubled quotes and CRLF, and the delimiter sniffer.
// The input is a byte string, the whole file in memory.

import { DELIMITERS } from '../gen/tables.ts';
import { isSpace } from './numbers.ts';

/** Space, tab, CR: the bytes after the last line feed that are no row. */
export const isBlank = (c: string): boolean => c === ' ' || c === '\t' || c === '\r';

/** A row of the reader: the stored fields and the true field count. */
export interface Row {
  /** The fields stored, at most maxFields. */
  fields: string[];
  /** The true field count. */
  total: number;
}

/** A row splitter over a byte string, as log_reader_t. */
export class RowReader {
  private pos = 0;
  /** The input ended inside a row, which was not returned. */
  cut = false;
  /** The last row did not fit the field store. */
  overflow = false;

  private readonly text: string;

  constructor(text: string) {
    this.text = text;
    if (text.length >= 3 && text.startsWith('\u00ef\u00bb\u00bf')) this.pos = 3;
  }

  /**
   * log_reader_row(): one row, or null at the end of input.  A field holds
   * at most storeSize - 1 bytes of the row with its terminators, as the C
   * field store: what does not fit is dropped, the fields after it read as
   * empty and overflow is set.  Runs of plain bytes are taken as slices.
   */
  row(delimiter: string, storeSize: number, maxFields: number): Row | null {
    const t = this.text;
    const n = t.length;
    const dc = delimiter.charCodeAt(0);
    let sp = 0;
    let cur = '';
    const fields: string[] = [];
    let tf = 0;
    let inQuotes = false;
    let sawContent = false;
    let full = false;
    let done = false;
    this.overflow = false;
    // Store bytes [a, b) of the text in the current field.
    const take = (a: number, b: number): void => {
      if (b <= a) return;
      const room = storeSize - 1 - sp;
      if (room >= b - a) {
        cur += t.slice(a, b);
        sp += b - a;
      } else {
        if (room > 0) {
          cur += t.slice(a, a + room);
          sp += room;
        }
        full = true;
      }
    };

    let p = this.pos;
    while (p < n) {
      if (inQuotes) {
        const q = t.indexOf('"', p);
        const end = q < 0 ? n : q;
        if (!sawContent) {
          for (let i = p; i < end; i++) if (!isBlank(t[i]!)) { sawContent = true; break; }
        }
        take(p, end);
        if (q < 0) {
          p = n;
          break;
        }
        sawContent = true;
        if (t.charCodeAt(q + 1) === 34) {
          take(q, q + 1);
          p = q + 2;
        } else {
          inQuotes = false;
          p = q + 1;
        }
        continue;
      }
      // A run of plain bytes up to the next special one.
      let i = p;
      for (; i < n; i++) {
        const c = t.charCodeAt(i);
        if (c === dc || c === 10 || c === 13 || c === 34) break;
        if (!sawContent && c !== 32 && c !== 9) sawContent = true;
      }
      take(p, i);
      if (i >= n) {
        p = n;
        break;
      }
      const c = t.charCodeAt(i);
      p = i + 1;
      if (c === 34) {
        sawContent = true;
        inQuotes = true;
      } else if (c === 13) {
        // handled by the line feed
      } else {
        sawContent = true;
        if (!full && sp + 1 <= storeSize) {
          if (fields.length < maxFields) fields.push(cur);
          sp++;
        } else if (fields.length < maxFields) {
          fields.push('');
        }
        cur = '';
        tf++;
        if (c === 10) {
          done = true;
          break;
        }
      }
    }
    this.pos = p;
    if (!done) {
      if (sawContent) this.cut = true;
      return null;
    }
    this.overflow = full;
    return { fields, total: tf };
  }
}

function countFields(line: string, delimiter: string): number {
  let n = 1;
  let q = false;
  for (let i = 0; i < line.length; i++) {
    const c = line[i];
    if (q) {
      if (c === '"') {
        if (line[i + 1] === '"') i++;
        else q = false;
      }
    } else if (c === '"') {
      q = true;
    } else if (c === delimiter) {
      n++;
    }
  }
  return n;
}

const SNIFF_LINES = 25;

/** log_csv_sniff(): the most consistent, widest split of a sample. */
export function sniff(sample: string): string {
  const lines: string[] = [];
  let i = 0;
  const len = sample.length;
  while (i < len && lines.length < SNIFF_LINES) {
    const start = i;
    while (i < len && sample[i] !== '\n') i++;
    let end = i;
    if (end > start && sample[end - 1] === '\r') end--;
    let blank = true;
    for (let k = start; k < end; k++) {
      if (!isSpace(sample[k])) {
        blank = false;
        break;
      }
    }
    if (!blank) lines.push(sample.slice(start, end));
    if (i < len) i++;
  }
  if (lines.length === 0) return ',';
  let best = ',';
  let bestScore = -1;
  for (const cand of DELIMITERS) {
    const first = countFields(lines[0]!, cand);
    if (first < 2) continue;
    let same = 0;
    for (const l of lines) if (countFields(l, cand) === first) same++;
    const score = (same / lines.length) * 100 + Math.min(first, 40);
    if (score > bestScore) {
      bestScore = score;
      best = cand;
    }
  }
  return best;
}

/** The sniffer's sample, as sniff_delimiter(): the first 2048 bytes, cut at their last line feed, without a byte order mark. */
export function sniffFile(text: string): string {
  const got = Math.min(text.length, 2048);
  let s = text.slice(0, got);
  let keep = got;
  while (keep > 0 && s[keep - 1] !== '\n') keep--;
  if (keep > 0) s = s.slice(0, keep);
  if (s.length >= 3 && s.startsWith('\u00ef\u00bb\u00bf')) s = s.slice(3);
  return sniff(s);
}
