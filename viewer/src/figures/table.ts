// The table of figures of up to 4 runs of one kind, as the panel's
// shared/logfile/log_fig_kinds.c builds and writes it: each kind's figures
// in their order, a line kept where one run gives its figure, an AUTOMATIC
// TEST's lines a step, and a value and its difference to file 1 written
// with their units and no space: `0.182A  -31%`, `212ms  -48ms`.  The table
// judges nothing.

import type { PresetId } from '../gen/tables.ts';
import { FIG_FILES, FIG_STEPS, type FigId, type FigRun, type StepKey, figKindOk, figMatched, figValue, sameStep } from './fig.ts';

/** How a figure is written and compared: unit, digits after the point, a difference in % of the reference. */
export interface FigMeta { unit: string; decimals: number; pct: boolean }

const DEG = '°';
/** k_meta of log_fig_kinds.c. */
export const FIG_META: Readonly<Record<FigId, FigMeta>> = {
  free_low: { unit: 'A', decimals: 3, pct: true },
  free_high: { unit: 'A', decimals: 3, pct: true },
  mean_cur: { unit: 'A', decimals: 3, pct: true },
  peak_cur: { unit: 'A', decimals: 3, pct: true },
  mean_rise: { unit: 'A', decimals: 3, pct: true },
  mean_fall: { unit: 'A', decimals: 3, pct: true },
  peak_rise: { unit: 'A', decimals: 3, pct: true },
  peak_fall: { unit: 'A', decimals: 3, pct: true },
  noise: { unit: 'A', decimals: 4, pct: true },
  reversal: { unit: 'A', decimals: 3, pct: true },
  period: { unit: 's', decimals: 2, pct: false },
  bound_low: { unit: 'us', decimals: 0, pct: false },
  bound_high: { unit: 'us', decimals: 0, pct: false },
  end_low: { unit: 'us', decimals: 0, pct: false },
  end_high: { unit: 'us', decimals: 0, pct: false },
  gain: { unit: `${DEG}/100us`, decimals: 2, pct: true },
  gain_low: { unit: `${DEG}/100us`, decimals: 2, pct: true },
  gain_high: { unit: `${DEG}/100us`, decimals: 2, pct: true },
  center: { unit: DEG, decimals: 2, pct: false },
  dev_max: { unit: DEG, decimals: 2, pct: false },
  dev_rms: { unit: DEG, decimals: 2, pct: false },
  dev_max_pct: { unit: '%', decimals: 1, pct: false },
  dev_rms_pct: { unit: '%', decimals: 1, pct: false },
  hyst_mean: { unit: DEG, decimals: 2, pct: false },
  hyst_max: { unit: DEG, decimals: 2, pct: false },
  volt: { unit: 'V', decimals: 2, pct: false },
  step: { unit: '', decimals: 0, pct: false },
  idle_cur: { unit: 'A', decimals: 3, pct: true },
  idle_noise: { unit: 'A', decimals: 4, pct: true },
  move_cur: { unit: 'A', decimals: 3, pct: true },
  move_peak: { unit: 'A', decimals: 3, pct: true },
  hold_cur: { unit: 'A', decimals: 3, pct: true },
  travel_mean: { unit: 'ms', decimals: 0, pct: false },
  travel_max: { unit: 'ms', decimals: 0, pct: false },
  travel_ang: { unit: 'ms', decimals: 0, pct: false },
  speed: { unit: `s/60${DEG}`, decimals: 3, pct: false },
  untimed: { unit: '', decimals: 0, pct: false },
};

/** The figures of a LIMIT run, in the order of the table. */
export const LIMIT_FIGS: readonly FigId[] = [
  'free_low', 'free_high', 'mean_cur', 'peak_cur', 'noise', 'bound_low', 'end_low', 'bound_high', 'end_high', 'gain',
  'gain_low', 'gain_high', 'center', 'dev_max', 'dev_rms', 'dev_max_pct', 'dev_rms_pct', 'volt',
];
/** The figures of a SERVO run, in the order of the table. */
export const SERVO_FIGS: readonly FigId[] = [
  'period', 'mean_rise', 'mean_fall', 'peak_rise', 'peak_fall', 'noise', 'reversal', 'gain', 'center', 'dev_max', 'dev_rms',
  'dev_max_pct', 'dev_rms_pct', 'hyst_mean', 'hyst_max', 'volt',
];
/** The figures of an AUTOMATIC TEST, in the order of the table. */
export const ATEST_FIGS: readonly FigId[] = [
  'step', 'idle_cur', 'idle_noise', 'move_cur', 'move_peak', 'hold_cur', 'travel_mean', 'travel_max', 'travel_ang', 'speed',
  'untimed',
];

/** One line: one figure of every file, null where a file cannot give it. */
export interface FigLine { id: FigId; step: StepKey | null; v: (number | null)[] }
/**
 * The figures table of a comparison: the kind, the number of files, the matched range, the number
 * of steps and the lines.
 */
export interface FigTable { kind: PresetId; files: number; matched: [number, number] | null; steps: number; lines: FigLine[] }

/** steps_of(): the runs' steps, the first run's first, at most FIG_STEPS. */
function stepsOf(runs: readonly FigRun[]): StepKey[] {
  const keys: StepKey[] = [];
  for (const r of runs) {
    let last = 0;
    for (const o of r.rows) {
      if (keys.length >= FIG_STEPS) break;
      if (o.step <= 0 || o.step === last || !Number.isFinite(o.set)) continue;
      last = o.step;
      const key = { test: o.test, set: o.set };
      if (!keys.some((k) => sameStep(k, key))) keys.push(key);
    }
  }
  return keys;
}

/** log_fig_table(): null for no run, more than FIG_FILES, or runs of two kinds or of a kind without figures. */
export function figTable(runs: readonly FigRun[]): FigTable | null {
  if (runs.length < 1 || runs.length > FIG_FILES) return null;
  const kind = runs[0]!.kind;
  if (runs.some((r) => r.kind !== kind || !figKindOk(r.kind))) return null;
  const t: FigTable = { kind, files: runs.length, matched: null, steps: 0, lines: [] };
  const add = (id: FigId, step: StepKey | null): void => {
    const [lo, hi] = t.matched ?? [NaN, NaN];
    const v = runs.map((r) => figValue(r, id, step, lo, hi));
    if (v.some((x) => x !== null) || id === 'step') t.lines.push({ id, step, v });
  };
  if (kind === 'ATEST') {
    const keys = stepsOf(runs);
    t.steps = keys.length;
    for (const k of keys) for (const id of ATEST_FIGS) add(id, k);
    return t;
  }
  t.matched = figMatched(runs);
  for (const id of kind === 'LIMIT' ? LIMIT_FIGS : SERVO_FIGS) add(id, null);
  return t;
}

/** C's %.Nf: the nearest, a tie to the even digit (JavaScript's toFixed takes the larger). */
export function fixed(v: number, dec: number): string {
  const q = 10 ** dec;
  const s = v * q;
  if (Math.abs(s) < 2 ** 52 && Math.abs(s - Math.trunc(s)) === 0.5) {
    const lo = Math.trunc(s);
    const even = lo % 2 === 0 ? lo : lo + Math.sign(s);
    return (even / q).toFixed(dec);
  }
  return v.toFixed(dec);
}

/** log_fig_format(): `0.182A`; "" for no value. */
export function figFormat(id: FigId, v: number | null): string {
  if (v === null || !Number.isFinite(v)) return '';
  const m = FIG_META[id];
  return fixed(v, m.decimals) + m.unit;
}

/** log_fig_format_diff(): `-31%` for a figure compared in %, `-48ms` for another; "" for a heading or a % of 0. */
export function figFormatDiff(id: FigId, v: number | null, ref: number | null): string {
  const m = FIG_META[id];
  if (id === 'step' || v === null || ref === null || !Number.isFinite(v) || !Number.isFinite(ref) || (m.pct && ref === 0)) return '';
  let d = m.pct ? (100 * (v - ref)) / Math.abs(ref) : v - ref;
  const dec = m.pct ? 0 : m.decimals;
  const q = 10 ** dec;
  // C's round(): halves away from zero.
  d = (Math.sign(d) * Math.round(Math.abs(d * q))) / q;
  const unit = m.pct ? '%' : m.unit;
  if (d === 0) return fixed(0, dec) + unit;
  return (d > 0 ? '+' : '') + fixed(d, dec) + unit;
}
