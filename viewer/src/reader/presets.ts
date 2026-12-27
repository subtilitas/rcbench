// Which kind of run a file is and which columns it shows first: the rules
// of shared/logfile/log_preset.c and log_name.c, with the tables
// tools/gen_log_presets.py copies from the C sources.

import {
  BY_PREFIX, LOG_LABEL_SEP, LOG_RUN_FIRST, LOG_RUN_LAST, OLD_BENCH, PRESETS, PREFIXES, SIGS,
  type Preset, type PresetId,
} from '../gen/tables.ts';
import { ieq, lowerAscii } from './numbers.ts';
import { fieldsFind } from './fields.ts';
import type { Analysis } from './csv.ts';

const SUFFIX_LEN = 4;
const RUN_DIGITS = 3;

/** numbered(): the run number of a name under a suffix and its prefix's index, or null. */
function numbered(name: string, suffix: string): { n: number; prefix: number } | null {
  const len = name.length;
  for (let k = 0; k < PREFIXES.length; k++) {
    const pre = PREFIXES[k]!;
    const plain = pre.length + RUN_DIGITS + SUFFIX_LEN;
    if (len < plain || lowerAscii(name.slice(0, pre.length)) !== lowerAscii(pre)) continue;
    let v = 0;
    for (let i = 0; i < RUN_DIGITS; i++) {
      const c = name[pre.length + i]!;
      if (c < '0' || c > '9') return null;
      v = v * 10 + (c.charCodeAt(0) - 48);
    }
    if (v < LOG_RUN_FIRST || v > LOG_RUN_LAST) return null;
    const labelled = len > plain + 1 && name[pre.length + RUN_DIGITS] === LOG_LABEL_SEP;
    if ((len !== plain && !labelled) || !ieq(name.slice(len - SUFFIX_LEN), suffix)) return null;
    return { n: v, prefix: k };
  }
  return null;
}

/** log_name_parse(): a run log's or a report's prefix and number. */
export function nameParse(name: string): { n: number; prefix: string; report: boolean } | null {
  let r = numbered(name, '.CSV');
  let report = false;
  if (r === null) {
    r = numbered(name, '.TXT');
    report = true;
  }
  return r === null ? null : { n: r.n, prefix: PREFIXES[r.prefix]!, report };
}

/** log_name_head(): how many characters name a run, a prefix and three digits or more; 0 without. */
export function nameHead(name: string): number {
  const pre = PREFIXES.find((p) => ieq(name.slice(0, p.length), p));
  const digits = pre === undefined ? '' : /^\d*/.exec(name.slice(pre.length))![0];
  return pre !== undefined && digits.length >= RUN_DIGITS ? pre.length + digits.length : 0;
}

/** The preset with the id, or null. */
export const presetGet = (id: PresetId): Preset | null => PRESETS.find((p) => p.id === id) ?? null;

const holdsAll = (an: Analysis, cols: readonly string[]): boolean => cols.every((c) => fieldsFind(an, c, false) >= 0);

/** log_preset_by_header(). */
export function presetByHeader(an: Analysis): PresetId {
  for (const sig of SIGS) if (holdsAll(an, sig.cols)) return sig.id;
  return 'NONE';
}

/** log_preset_by_name(). */
export function presetByName(name: string): PresetId {
  const p = nameParse(name);
  if (p === null || p.report) return 'NONE';
  return BY_PREFIX[PREFIXES.indexOf(p.prefix)] ?? 'NONE';
}

/** log_preset_match(): by the header, else by the name, else an old bench header is a MOTOR run. */
export function presetMatch(an: Analysis | null, name: string | null): PresetId {
  const byHeader = an !== null ? presetByHeader(an) : 'NONE';
  if (byHeader !== 'NONE') return byHeader;
  const byName = name !== null ? presetByName(name) : 'NONE';
  if (byName !== 'NONE') return byName;
  return an !== null && holdsAll(an, OLD_BENCH) ? 'MOTOR' : 'NONE';
}

function endsIn(col: string, word: string): boolean {
  const nc = col.length;
  const nw = word.length;
  if (nc <= nw || col[nc - nw - 1] !== ' ') return false;
  return lowerAscii(col.slice(nc - nw)) === lowerAscii(word);
}

/** log_preset_picks(): the columns a preset plots, an XY preset's x column first. */
export function presetPicks(id: PresetId, an: Analysis, max: number): number[] {
  const p = presetGet(id);
  if (p === null) return [];
  const time = p.plot === 'TIME';
  // A SERVO run over its pulse takes its series as over its time: an empty
  // `current` gives `ch1 current`.
  const alike = time || id === 'SERVO_PULSE';
  const out: number[] = [];
  const pick = (name: string, onTime: boolean): void => {
    let c = fieldsFind(an, name, true);
    for (let k = 0; c < 0 && onTime && k < an.columns.length; k++) {
      const col = an.columns[k]!;
      if (k !== an.timeIndex && col.numeric && !out.includes(k) && endsIn(col.name, name)) c = k;
    }
    if (c >= 0) out.push(c);
  };
  if (!time && out.length < max) pick(p.x, false);
  for (const s of p.series) if (out.length < max) pick(s, alike);
  return out;
}
