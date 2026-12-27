// TABLE: one column a file and one line a figure, as the panel's LOGS
// TABLE (log_table.c): first the conditions any file's `info` cell names,
// then the kind's figures (src/figures), each file's value and, from
// file 2 on, its difference to file 1.  A figure a file cannot give is
// `--`.  Another meter or angle source than file 1's is marked in the
// warning colour.

import { FIG_TEXT } from '../gen/fig_words.ts';
import { fill, pick } from '../../../web/shared/lang.ts';
import { type Lang, t as tp } from '../i18n.ts';
import { shown } from '../reader/bytes.ts';
import type { Info, InfoKey } from '../reader/info.ts';
import { type FigRun, TEST, figRead } from '../figures/fig.ts';
import { type FigLine, figFormat, figFormatDiff, figTable, fixed } from '../figures/table.ts';
import type { Run } from '../runs.ts';

/** The table's words, [English, German]: the panel's own (FIG_TEXT, from ui_text.def) and the page's. */
const S = {
  ...FIG_TEXT,
  figLabel: ['Figure', 'Kennzahl'],
  stepNo: ['STEP {n}', 'SCHRITT {n}'],
  stepTest: ['STEP TEST {v}V', 'STEP-TEST {v}V'],
  brownout: ['BROWN-OUT {v}V', 'BROWN-OUT {v}V'],
  otherTest: ['TEST {v}V', 'TEST {v}V'],
  fig_step: ['STEP', 'SCHRITT'],
} as const satisfies Record<string, readonly [string, string]>;

/** The key of a string of the figures table. */
export type Key = keyof typeof S;
/** Every key of the figures table, for the tests. */
export const TABLE_KEYS = Object.keys(S) as Key[];
/** The English and the German string of a key of the figures table. */
export const tableStrings = (key: Key): readonly [string, string] => S[key];

function t(lang: Lang, key: Key, vars: Record<string, string | number> = {}): string {
  return fill(pick(S[key], lang), vars);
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
  const v = fixed(l.step!.set, 2);
  return t(lang, l.step!.test === TEST.STEP ? 'stepTest' : l.step!.test === TEST.BROWNOUT ? 'brownout' : 'otherTest', { v });
}

/** The table's text: null when the files give no table (another kind, none). */
export function tableText(lang: Lang, files: readonly TableFile[]): TableText | null {
  const tab = figTable(files.map((f) => f.run));
  if (tab === null) return null;
  const info = (f: TableFile): Info => f.run.info;
  const out: TableText = {
    range: tab.kind === 'ATEST' ? '' : tab.matched !== null
      ? tp(lang, 'matched', { lo: fixed(tab.matched[0], 0), hi: `${fixed(tab.matched[1], 0)}us` }) : tp(lang, 'noMatched'),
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
