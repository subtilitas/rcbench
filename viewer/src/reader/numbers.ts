// A cell turned into a number, when "1,024" might be either: the rules of
// shared/logfile/log_numbers.c, on byte strings (one character a byte).
// The decimal convention is decided per file from every cell; a cell alone
// is evidence for German, for English, ambiguous or none.

import { BARE_UNITS, LOG_DIGITS_MAX, LOG_UNIT_MAX, LOG_UNIT_SLOTS, TIME_UNITS } from '../gen/tables.ts';

/** A number convention: German (comma decimal) or English (point decimal). */
export type Conv = 'DE' | 'EN';
/** How an ambiguous separator is read: as a thousands separator or as a decimal separator. */
export type Ambig = 'THOUSANDS' | 'DECIMAL';
/** What the votes of a column say: none, ambiguous, German or English. */
export type Evidence = 'NONE' | 'AMBIGUOUS' | 'DE' | 'EN';

/** A number as the reader parses it: its digits, unit, sign, exponent and whether it is a bound. */
export interface Value { digits: string; unit: string; sign: number; exp: number; bound: boolean }
/**
 * The votes for a convention: the cells that read only German, only English or both, and the
 * separator of the ambiguous ones.
 */
export interface Votes { de: number; en: number; ambiguous: number; ambiguousSep: string }

const isDigit = (c: string | undefined): boolean => c !== undefined && c >= '0' && c <= '9';
/** C isspace() in the C locale: space, \t, \n, \v, \f, \r. */
export const isSpace = (c: string | undefined): boolean =>
  c === ' ' || c === '\t' || c === '\n' || c === '\v' || c === '\f' || c === '\r';
const lower = (c: string): string => (c >= 'A' && c <= 'Z' ? String.fromCharCode(c.charCodeAt(0) + 32) : c);
/** Tells whether two strings are equal, ASCII letters in any case. */
export const ieq = (a: string, b: string): boolean => {
  if (a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (lower(a[i]!) !== lower(b[i]!)) return false;
  return true;
};
/** The string with its ASCII capitals in lower case. */
export const lowerAscii = (s: string): string => [...s].map(lower).join('');
/** Tells whether `hay` holds `needle`, ASCII letters in any case. */
export const ciContains = (hay: string, needle: string): boolean => lowerAscii(hay).includes(lowerAscii(needle));

/** Bytes of a grouping-only character at i: space, apostrophe, U+00A0, U+202F. */
function groupingLen(s: string, i: number): number {
  const c = s[i];
  if (c === ' ' || c === "'") return 1;
  if (c === '\u00c2' && s[i + 1] === '\u00a0') return 2;
  if (c === '\u00e2' && s[i + 1] === '\u0080' && s[i + 2] === '\u00af') return 3;
  return 0;
}

/** Bytes of a white-space character at i, U+00A0 and U+202F included. */
function spaceLen(s: string, i: number): number {
  const c = s[i];
  if (c !== undefined && c !== "'" && isSpace(c)) return 1;
  if (c === '\u00c2' && s[i + 1] === '\u00a0') return 2;
  if (c === '\u00e2' && s[i + 1] === '\u0080' && s[i + 2] === '\u00af') return 3;
  return 0;
}

function skipSpace(s: string, i: number): number {
  let n: number;
  while ((n = spaceLen(s, i)) > 0) i += n;
  return i;
}

const isCont = (c: string | undefined): boolean => c !== undefined && (c.charCodeAt(0) & 0xc0) === 0x80;

/** Cut to size - 1 bytes without splitting a UTF-8 sequence, as copy_str(). */
export function cut(s: string, size: number): string {
  if (s.length < size) return s;
  let n = size - 1;
  while (n > 0 && isCont(s[n])) n--;
  return s.slice(0, n);
}

/** [begin, end) without white space at its ends, cut to size, as copy_trimmed(). */
function copyTrimmed(s: string, begin: number, end: number, size: number): string {
  while (begin < end && spaceLen(s, begin) > 0) begin += spaceLen(s, begin);
  while (end > begin) {
    let q = end - 1;
    while (q > begin && isCont(s[q])) q--;
    const n = spaceLen(s, q);
    if (n > 0 && q + n === end) end = q;
    else break;
  }
  return cut(s.slice(begin, end), size);
}

function unitPlausible(s: string): boolean {
  for (let i = 0; i < s.length; i++) {
    if (s[i] === ':') return false;
    if ((s[i] === '-' || s[i] === '+') && isDigit(s[i + 1])) return false;
  }
  return true;
}

/** A cell of a sign, digits and at most one decimal point, nothing else. */
const PLAIN = /^[+-]?[0-9]+(?:\.[0-9]+)?$/;
/** Such a cell without a point. */
const INTEGER = /^[+-]?[0-9]+$/;

/** log_split_value(): the numeric body, exponent, unit and bound of a cell. */
export function splitValue(raw: string): Value | null {
  // The bench's own cells: a sign, digits and a decimal point at most.
  if (PLAIN.test(raw)) {
    const neg = raw.charCodeAt(0) === 45;
    const body = neg || raw.charCodeAt(0) === 43 ? raw.slice(1) : raw;
    if (body.length >= LOG_DIGITS_MAX) return null;
    return { digits: body, unit: '', sign: neg ? -1 : 1, exp: 0, bound: false };
  }
  const out: Value = { digits: '', unit: '', sign: 1, exp: 0, bound: false };
  let p = skipSpace(raw, 0);
  if (raw[p] === '>') {
    out.bound = true;
    p = skipSpace(raw, p + 1);
  }
  if (raw[p] === '+' || raw[p] === '-') {
    out.sign = raw[p] === '-' ? -1 : 1;
    p = skipSpace(raw, p + 1);
  }
  if (!isDigit(raw[p])) return null;
  const begin = p;
  let lastDigit = p;
  for (;;) {
    let g: number;
    if (isDigit(raw[p])) lastDigit = ++p;
    else if (raw[p] === '.' || raw[p] === ',') p++;
    else if ((g = groupingLen(raw, p)) > 0) p += g;
    else break;
  }
  let digits = '';
  for (let i = begin; i < lastDigit;) {
    const g = groupingLen(raw, i);
    if (g > 0) {
      i += g;
      continue;
    }
    if (digits.length + 1 >= LOG_DIGITS_MAX) return null;
    digits += raw[i++];
  }
  if (digits.length === 0) return null;
  out.digits = digits;
  p = skipSpace(raw, lastDigit);
  if (raw[p] === 'e' || raw[p] === 'E') {
    let q = p + 1;
    let sign = 1;
    if (raw[q] === '+' || raw[q] === '-') {
      sign = raw[q] === '-' ? -1 : 1;
      q++;
    }
    if (isDigit(raw[q])) {
      let exp = 0;
      while (isDigit(raw[q])) {
        if (exp >= 10000) return null;
        exp = exp * 10 + (raw.charCodeAt(q) - 48);
        q++;
      }
      out.exp = sign * exp;
      p = skipSpace(raw, q);
    }
  }
  while (raw[p] === '.' || raw[p] === ',') p++;
  const rest = raw.slice(p);
  if (!unitPlausible(rest)) return null;
  out.unit = copyTrimmed(rest, 0, rest.length, LOG_UNIT_MAX);
  return out;
}

function leadingGroupLegal(digits: string, sep: string): boolean {
  const end = digits.indexOf(sep);
  const len = end >= 0 ? end : digits.length;
  if (len === 0 || len > 3) return false;
  return digits[0] !== '0';
}

function groupingLegal(digits: string, sep: string): boolean {
  if (!leadingGroupLegal(digits, sep)) return false;
  let p = digits.indexOf(sep);
  while (p >= 0) {
    let q = p + 1;
    let len = 0;
    while (isDigit(digits[q])) {
      q++;
      len++;
    }
    if (len !== 3 || (q < digits.length && digits[q] !== sep)) return false;
    p = digits[q] === sep ? q : -1;
  }
  return true;
}

/** log_evidence_of(). */
export function evidenceOf(digits: string): Evidence {
  const dot = digits.lastIndexOf('.');
  const comma = digits.lastIndexOf(',');
  if (dot >= 0 && comma >= 0) return comma > dot ? 'DE' : 'EN';
  const sep = dot >= 0 ? '.' : comma >= 0 ? ',' : '';
  if (sep === '') return 'NONE';
  let count = 0;
  for (const c of digits) if (c === sep) count++;
  if (count > 1) return groupingLegal(digits, sep) ? (sep === '.' ? 'DE' : 'EN') : 'NONE';
  const tail = digits.slice((dot >= 0 ? dot : comma) + 1);
  if (tail.length !== 3) return sep === ',' ? 'DE' : 'EN';
  if (!leadingGroupLegal(digits, sep)) return sep === ',' ? 'DE' : 'EN';
  return 'AMBIGUOUS';
}

/** Votes with no vote yet. */
export const newVotes = (): Votes => ({ de: 0, en: 0, ambiguous: 0, ambiguousSep: '' });

/** log_votes_add(). */
export function addVote(v: Votes, raw: string): void {
  const parts = splitValue(raw);
  if (parts === null) return;
  switch (evidenceOf(parts.digits)) {
    case 'DE': v.de++; break;
    case 'EN': v.en++; break;
    case 'AMBIGUOUS':
      v.ambiguous++;
      if (v.ambiguousSep === '') v.ambiguousSep = parts.digits.includes(',') ? ',' : '.';
      break;
    default: break;
  }
}

/** log_votes_result(). */
export function voteResult(v: Votes, fallback: Ambig): { conv: Conv; confident: boolean; conflict: boolean } {
  if (v.de > 0 || v.en > 0) {
    return { conv: v.de >= v.en ? 'DE' : 'EN', confident: true, conflict: v.de > 0 && v.en > 0 };
  }
  let conv: Conv = 'EN';
  if (v.ambiguousSep === ',') conv = fallback === 'THOUSANDS' ? 'EN' : 'DE';
  else if (v.ambiguousSep === '.') conv = fallback === 'THOUSANDS' ? 'DE' : 'EN';
  return { conv, confident: false, conflict: false };
}

const allDigits = (s: string): boolean => s.length > 0 && [...s].every(isDigit);

/** log_is_well_formed(). */
export function wellFormed(digits: string, conv: Conv): boolean {
  const dec = conv === 'DE' ? ',' : '.';
  const grp = conv === 'DE' ? '.' : ',';
  const firstDec = digits.indexOf(dec);
  if (firstDec >= 0 && digits.indexOf(dec, firstDec + 1) >= 0) return false;
  const intPart = firstDec >= 0 ? digits.slice(0, firstDec) : digits;
  if (firstDec >= 0 && !allDigits(digits.slice(firstDec + 1))) return false;
  if (intPart.includes(grp)) {
    const groups = intPart.split(grp);
    for (let k = 0; k < groups.length; k++) {
      const g = groups[k]!;
      if (!allDigits(g)) return false;
      if (k === 0 ? g.length > 3 : g.length !== 3) return false;
    }
  } else if (intPart.length > 0 && !allDigits(intPart)) {
    return false;
  }
  return [...digits].some(isDigit);
}

/** 10 to the power exp, as the decimal literal 1e<exp> reads. */
const pow10 = (exp: number): number => Number(`1e${exp}`);

/** log_parse_with(): the number of a cell under a known convention, or null. */
export function parseWith(raw: string, conv: Conv): number | null {
  // A plain cell reads the same under both conventions when it has no
  // point, and as written under English; Number() is strtod()'s rounding.
  if ((conv === 'EN' && PLAIN.test(raw)) || INTEGER.test(raw)) {
    const body = raw.charCodeAt(0) === 45 || raw.charCodeAt(0) === 43 ? raw.length - 1 : raw.length;
    if (body < LOG_DIGITS_MAX) return Number(raw);
  }
  const parts = splitValue(raw);
  if (parts === null || !wellFormed(parts.digits, conv)) return null;
  const dec = conv === 'DE' ? ',' : '.';
  const grp = conv === 'DE' ? '.' : ',';
  let plain = '';
  for (const c of parts.digits) {
    if (c === grp) continue;
    plain += c === dec ? '.' : c;
  }
  let v = Number(plain);
  if (Number.isNaN(v)) return null;
  if (parts.exp !== 0) v *= pow10(parts.exp);
  v = parts.sign * v;
  return Number.isFinite(v) ? v : null;
}

/** A column's unit suffixes in first-seen order, as log_unit_tally_t. */
export class UnitTally {
  units: string[] = [];
  counts: number[] = [];
  overflowed = false;
  add(unit: string): void {
    if (unit === '') return;
    const i = this.units.indexOf(unit);
    if (i >= 0) {
      this.counts[i]!++;
      return;
    }
    if (this.units.length >= LOG_UNIT_SLOTS) {
      this.overflowed = true;
      return;
    }
    this.units.push(cut(unit, LOG_UNIT_MAX));
    this.counts.push(1);
  }
  dominant(): { unit: string; mixed: boolean } {
    if (this.units.length === 0) return { unit: '', mixed: false };
    let best = 0;
    for (let i = 1; i < this.units.length; i++) if (this.counts[i]! > this.counts[best]!) best = i;
    return { unit: this.units[best]!, mixed: this.units.length > 1 || this.overflowed };
  }
}

const isBareUnit = (s: string): boolean => BARE_UNITS.some((u) => ieq(s, u));

/** log_unit_from_header(): "voltage (V)" is voltage in V; "gyroADC[0]" keeps its index. */
export function unitFromHeader(header: string, nameSize: number): { name: string; unit: string } {
  const s = skipSpace(header, 0);
  let e = header.length;
  while (e > s) {
    let q = e - 1;
    while (q > s && isCont(header[q])) q--;
    const n = spaceLen(header, q);
    if (n > 0 && q + n === e) e = q;
    else break;
  }
  if (e > s) {
    const close = header[e - 1];
    if (close === ')' || close === ']' || close === '}') {
      let open = -1;
      for (let p = e - 2; p >= s; p--) {
        const c = header[p];
        if (c === '(' || c === '[' || c === '{') {
          open = p;
          break;
        }
        if (c === ')' || c === ']' || c === '}') break;
      }
      if (open >= 0) {
        const inner = copyTrimmed(header, open + 1, e - 1, LOG_UNIT_MAX * 2);
        let nameEnd = open;
        while (nameEnd > s && (spaceLen(header, nameEnd - 1) > 0 || header[nameEnd - 1] === '_')) nameEnd--;
        const numericIndex = inner !== '' && allDigits(inner);
        if (nameEnd > s && inner !== '' && !numericIndex) {
          return { name: cut(header.slice(s, nameEnd), nameSize), unit: cut(inner, LOG_UNIT_MAX) };
        }
      }
    }
  }
  let last = e;
  while (last > s && spaceLen(header, last - 1) === 0) last--;
  if (last > s && last < e) {
    const cand = cut(header.slice(last, e), LOG_UNIT_MAX);
    if (isBareUnit(cand)) {
      let nameEnd = last;
      while (nameEnd > s && spaceLen(header, nameEnd - 1) > 0) nameEnd--;
      if (nameEnd > s) {
        return { name: cut(header.slice(s, nameEnd), nameSize), unit: cut(header.slice(last, e), LOG_UNIT_MAX) };
      }
    }
  }
  return { name: cut(header.slice(s, e), nameSize), unit: '' };
}

/** log_time_unit_scale(): seconds per unit, 0 for a name that is no time unit. */
export function timeUnitScale(unit: string): number {
  if (unit === '') return 0;
  for (const [name, scale] of TIME_UNITS) if (ieq(unit, name)) return scale;
  return 0;
}
