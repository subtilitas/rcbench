// TABLE: one column a file and one line a figure, as the panel's LOGS
// TABLE (log_table.c): first the conditions any file's `info` cell names,
// then the kind's figures (src/figures), each file's value and, from
// file 2 on, its difference to file 1.  A figure a file cannot give is
// `--`.  Another meter or angle source than file 1's is marked in the
// warning colour.

import { type Lang, t as tp } from '../i18n.ts';
import { shown } from '../reader/bytes.ts';
import type { Info, InfoKey } from '../reader/info.ts';
import { type FigRun, TEST, figRead } from '../figures/fig.ts';
import { type FigLine, figFormat, figFormatDiff, figTable } from '../figures/table.ts';
import type { Run } from '../runs.ts';

/** The table's words, [English, German]: the panel's own (ui_text.def, LOG_FIG_*). */
const S = {
  figNone: ['NO FIGURE FOR THIS FILE', 'KEINE KENNZAHL FÜR DIESE DATEI'],
  figLabel: ['Figure', 'Kennzahl'],
  stepNo: ['STEP {n}', 'SCHRITT {n}'],
  stepTest: ['STEP TEST {v}V', 'STEP-TEST {v}V'],
  brownout: ['BROWN-OUT {v}V', 'BROWN-OUT {v}V'],
  otherTest: ['TEST {v}V', 'TEST {v}V'],
  condDut: ['NAME', 'NAME'],
  condNote: ['NOTE', 'NOTIZ'],
  condDate: ['DATE', 'DATUM'],
  condFw: ['FIRMWARE', 'FIRMWARE'],
  condServo: ['SERVO', 'SERVO'],
  condMeter: ['METER', 'MESSGERÄT'],
  condAngle: ['ANGLE SOURCE', 'WINKELQUELLE'],
  fig_free_low: ['FREE CURRENT LOW', 'FREIER STROM UNTEN'],
  fig_free_high: ['FREE CURRENT HIGH', 'FREIER STROM OBEN'],
  fig_mean_cur: ['MEAN CURRENT', 'MITTLERER STROM'],
  fig_peak_cur: ['PEAK CURRENT', 'SPITZENSTROM'],
  fig_mean_rise: ['MEAN CURRENT RISING', 'MITTL. STROM STEIGEND'],
  fig_mean_fall: ['MEAN CURRENT FALLING', 'MITTL. STROM FALLEND'],
  fig_peak_rise: ['PEAK CURRENT RISING', 'SPITZENSTROM STEIGEND'],
  fig_peak_fall: ['PEAK CURRENT FALLING', 'SPITZENSTROM FALLEND'],
  fig_noise: ['CURRENT NOISE', 'STROMRAUSCHEN'],
  fig_reversal: ['REVERSAL PEAK', 'SPITZE NACH UMKEHR'],
  fig_period: ['SWEEP PERIOD', 'SWEEP-PERIODE'],
  fig_bound_low: ['BOUND PULSE LOW', 'ANSCHLAGPULS UNTEN'],
  fig_bound_high: ['BOUND PULSE HIGH', 'ANSCHLAGPULS OBEN'],
  fig_end_low: ['END POINT LOW', 'ENDPUNKT UNTEN'],
  fig_end_high: ['END POINT HIGH', 'ENDPUNKT OBEN'],
  fig_gain: ['GAIN', 'STEIGUNG'],
  fig_gain_low: ['GAIN LOW', 'STEIGUNG UNTEN'],
  fig_gain_high: ['GAIN HIGH', 'STEIGUNG OBEN'],
  fig_center: ['CENTER OFFSET', 'MITTENVERSATZ'],
  fig_dev_max: ['LARGEST DEVIATION', 'GRÖSSTE ABWEICHUNG'],
  fig_dev_rms: ['RMS DEVIATION', 'RMS-ABWEICHUNG'],
  fig_dev_max_pct: ['LARGEST DEV. OF SPAN', 'GRÖSSTE ABW. VOM HUB'],
  fig_dev_rms_pct: ['RMS DEV. OF SPAN', 'RMS-ABW. VOM HUB'],
  fig_hyst_mean: ['MEAN HYSTERESIS', 'MITTLERE HYSTERESE'],
  fig_hyst_max: ['LARGEST HYSTERESIS', 'GRÖSSTE HYSTERESE'],
  fig_volt: ['MEAN VOLTAGE', 'MITTLERE SPANNUNG'],
  fig_step: ['STEP', 'SCHRITT'],
  fig_idle_cur: ['IDLE CURRENT', 'RUHESTROM'],
  fig_idle_noise: ['IDLE NOISE', 'RUHERAUSCHEN'],
  fig_move_cur: ['MOVE CURRENT', 'STROM IN BEWEGUNG'],
  fig_move_peak: ['MOVE PEAK', 'SPITZE IN BEWEGUNG'],
  fig_hold_cur: ['HOLD CURRENT', 'HALTESTROM'],
  fig_travel_mean: ['MEAN TRAVEL TIME', 'MITTLERE STELLZEIT'],
  fig_travel_max: ['LONGEST TRAVEL TIME', 'LÄNGSTE STELLZEIT'],
  fig_travel_ang: ['TRAVEL TIME, ANGLE', 'STELLZEIT, WINKEL'],
  fig_speed: ['SPEED', 'GESCHWINDIGKEIT'],
  fig_untimed: ['MOVES WITHOUT TIME', 'BEWEGUNGEN OHNE ZEIT'],
} as const satisfies Record<string, readonly [string, string]>;

export type Key = keyof typeof S;
export const TABLE_KEYS = Object.keys(S) as Key[];
export const tableStrings = (key: Key): readonly [string, string] => S[key];

function t(lang: Lang, key: Key, vars: Record<string, string | number> = {}): string {
  return S[key][lang === 'de' ? 1 : 0].replace(/\{(\w+)\}/g, (_, k: string) => String(vars[k] ?? `{${k}}`));
}

const CONDS: readonly [InfoKey, Key][] = [
  ['dut', 'condDut'], ['note', 'condNote'], ['date', 'condDate'], ['fw', 'condFw'], ['servo', 'condServo'],
  ['meter', 'condMeter'], ['angle', 'condAngle'],
];

/** One file of the table: its number on the page, its name, its rows for the figures. */
export interface TableFile { index: number; name: string; run: FigRun; color: string }

const read = new WeakMap<Run, FigRun | null>();

/** A file's rows for the figures, read once; null for a kind without figures. */
export function figOf(r: Run): FigRun | null {
  if (!read.has(r)) read.set(r, figRead(r.text, r.an, r.preset));
  return read.get(r) ?? null;
}

/** The page's files as the table takes them: those with figures, in their order. */
export function tableFiles(runs: readonly Run[], colors: readonly string[]): TableFile[] {
  const out: TableFile[] = [];
  runs.forEach((r, k) => {
    const run = figOf(r);
    if (run !== null) out.push({ index: k, name: r.name, run, color: colors[k]! });
  });
  return out;
}

/** The cells of the table as text, for the page and the tests: a header, then label and one cell a file per line. */
export interface TableText { range: string; head: string[]; lines: { label: string; cells: string[]; head: boolean; sub: boolean; unlike: boolean[] }[] }

function stepHead(lang: Lang, l: FigLine): string {
  const v = l.step!.set.toFixed(2);
  return t(lang, l.step!.test === TEST.STEP ? 'stepTest' : l.step!.test === TEST.BROWNOUT ? 'brownout' : 'otherTest', { v });
}

/** The table's text: null when the files give no table (another kind, none). */
export function tableText(lang: Lang, files: readonly TableFile[]): TableText | null {
  const tab = figTable(files.map((f) => f.run));
  if (tab === null) return null;
  const info = (f: TableFile): Info => f.run.info;
  const out: TableText = {
    range: tab.kind === 'ATEST' ? '' : tab.matched !== null
      ? tp(lang, 'matched', { lo: `${tab.matched[0].toFixed(0)}`, hi: `${tab.matched[1].toFixed(0)}us` }) : tp(lang, 'noMatched'),
    head: files.map((f) => {
      const i = info(f);
      return `${f.index + 1} ${i.dut !== '' ? shown(i.dut + (i.note !== '' ? ` ${i.note}` : '')) : shown(f.name)}`;
    }),
    lines: [],
  };
  for (const [key, label] of CONDS) {
    if (!files.some((f) => info(f)[key] !== '')) continue;
    const ref = info(files[0]!)[key];
    out.lines.push({
      label: t(lang, label), head: false, sub: false, cells: files.map((f) => shown(info(f)[key])),
      unlike: files.map((f, k) => k > 0 && (key === 'meter' || key === 'angle') && ref !== '' && info(f)[key] !== '' && info(f)[key] !== ref),
    });
  }
  for (const l of tab.lines) {
    const head = l.id === 'step';
    const cells = l.v.map((v, k) => {
      if (v === null) return '--';
      if (head) return t(lang, 'stepNo', { n: v });
      const diff = k > 0 ? figFormatDiff(l.id, v, l.v[0] ?? null) : '';
      return diff !== '' ? `${figFormat(l.id, v)}  ${diff}` : figFormat(l.id, v);
    });
    out.lines.push({
      label: head ? stepHead(lang, l) : t(lang, `fig_${l.id}` as Key), cells, head, sub: tab.kind === 'ATEST' && !head,
      unlike: cells.map(() => false),
    });
  }
  return out;
}

/** Fill the page's TABLE part; false when the files give no table. */
export function renderTable(lang: Lang, files: readonly TableFile[], table: HTMLTableElement, range: HTMLElement): boolean {
  const tt = tableText(lang, files);
  const thead = table.tHead!;
  const body = table.tBodies[0]!;
  if (tt === null) {
    thead.replaceChildren();
    body.replaceChildren();
    range.textContent = t(lang, 'figNone');
    return false;
  }
  range.textContent = tt.range;
  const hr = document.createElement('tr');
  const h0 = document.createElement('th');
  h0.textContent = t(lang, 'figLabel');
  hr.append(h0);
  files.forEach((f, k) => {
    const th = document.createElement('th');
    th.style.setProperty('--fc', f.color);
    const sw = document.createElement('span');
    sw.className = 'sw';
    th.append(sw, tt.head[k]!);
    hr.append(th);
  });
  thead.replaceChildren(hr);
  body.replaceChildren(...tt.lines.map((l) => {
    const tr = document.createElement('tr');
    if (l.head) tr.className = 'head';
    else if (l.sub) tr.className = 'sub';
    const td = document.createElement('td');
    td.textContent = l.label;
    tr.append(td);
    l.cells.forEach((c, k) => {
      const cell = document.createElement('td');
      cell.textContent = c;
      if (l.unlike[k]) cell.className = 'unlike';
      tr.append(cell);
    });
    return tr;
  }));
  if (tt.lines.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = files.length + 1;
    td.textContent = t(lang, 'figNone');
    tr.append(td);
    body.append(tr);
  }
  return true;
}
