// Two cursors: the line that names both, the table of each lane at A and B
// with the difference and the figures between them, and the charge, energy
// and mean power of each current shown.  One model holds the words and
// figures; the page's tables and the PNG file (page/export.ts) both write
// it.  Loaded once the first file is open.

import { fill, pick } from '../../../web/shared/lang.ts';
import type { Lang } from '../i18n.ts';
import { shown } from '../reader/bytes.ts';
import type { Data } from '../reader/csv.ts';
import type { FileScene, Scene } from '../plot/draw.ts';
import { TRACE_NONE } from '../plot/marks.ts';
import { type Area, type SeriesSpan, ampFactor, charge, energy, measText, seriesSpan, spanHz, voltageOf } from '../plot/span.ts';
import { formatValue } from '../plot/view.ts';

/** The words of the two cursors, [English, German]. */
const S = {
  cap: ['Between the cursors, both rows included', 'Zwischen den Cursorn, beide Zeilen eingeschlossen'],
  column: ['Column', 'Spalte'],
  mean: ['MEAN', 'MITTEL'],
  slope: ['SLOPE', 'STEIGUNG'],
  powerCap: ['Charge and energy between A and B', 'Ladung und Energie zwischen A und B'],
  charge: ['CHARGE', 'LADUNG'],
  energy: ['ENERGY', 'ENERGIE'],
  power: ['MEAN POWER', 'MITTLERE LEISTUNG'],
  gaps: ['GAPS', 'LÜCKEN'],
  noVolt: ['no voltage of this source', 'keine Spannung dieser Quelle'],
  row: ['ROW {n}', 'ZEILE {n}'],
  rows: ['{n} ROWS', '{n} ZEILEN'],
  signed: [
    'A negative current counts negative. GAPS: steps without a number or with rows missing add nothing.',
    'Ein negativer Strom zählt negativ. LÜCKEN: Schritte ohne Zahl oder mit fehlenden Zeilen zählen nicht mit.',
  ],
  offTime: [
    'No frequency, SLOPE, CHARGE and ENERGY: the file has no time column.',
    'Keine Frequenz, STEIGUNG, LADUNG und ENERGIE: Die Datei hat keine Zeitspalte.',
  ],
  offXY: [
    'No frequency, SLOPE, CHARGE and ENERGY on this graph: they need the time on the x axis.',
    'Keine Frequenz, STEIGUNG, LADUNG und ENERGIE in dieser Grafik: Sie brauchen die Zeit auf der x-Achse.',
  ],
  offCompare: [
    'Over the pulse or the step a comparison gives the values at A and B only: the rows between them are no single stretch in each file.',
    'Über dem Puls oder dem Schritt zeigt ein Vergleich nur die Werte bei A und B: Die Zeilen dazwischen sind nicht in jeder Datei ein einziges Stück.',
  ],
  nearest: [
    'Each file gives the row nearest to A and to B; `---` where it has no row or no number there.',
    'Jede Datei zeigt ihre Zeile, die A und B am nächsten liegt; `---`, wo sie keine Zeile oder keine Zahl hat.',
  ],
  help: [
    'Drag cursor A or B with the mouse, a finger or a pen. The filled letter is the one the arrow keys, < and > and a tap move; MOVES picks it. A drag elsewhere pans.',
    'Cursor A oder B mit der Maus, einem Finger oder einem Stift ziehen. Der gefüllte Buchstabe ist der, den Pfeiltasten, < und > und ein Tippen bewegen; BEWEGT wählt ihn. Ziehen daneben verschiebt.',
  ],
  say: ['Cursor {c} moves. {line}', 'Cursor {c} bewegt sich. {line}'],
} as const satisfies Record<string, readonly [string, string]>;

/** The key of a word of the two cursors. */
export type PairKey = keyof typeof S;
/** Every key of the two cursors' words, for the tests. */
export const PAIR_KEYS = Object.keys(S) as PairKey[];
/** The English and the German string of a key of the two cursors' words. */
export const pairStrings = (key: PairKey): readonly [string, string] => S[key];

const t = (lang: Lang, key: PairKey, vars: Record<string, string | number> = {}): string => fill(pick(S[key], lang), vars);

/** A figure that does not exist. */
const NONE = '---';

/** One line of a table: the lane (its place among the lanes), the file (0 the reference), the first cell and the figures. */
export interface PairLine { lane: number; file: number; name: string; cells: string[] }
/** A table: its caption, the head of each column and the lines; a column in `off` is not offered and gray. */
export interface PairTable { cap: string; head: string[]; lines: PairLine[]; off: readonly number[] }
/** What two cursors show: the line that names them, the table of values, the one of charge and energy (null without a current), the notes. */
export interface PairModel { line: string; values: PairTable; power: PairTable | null; notes: string[] }

/** What the model is made of beside the scene: the lanes' fields, the x axis' texts, and whether it is a time view. */
export interface PairInput { lang: Lang; scene: Scene; timed: boolean; xText: (v: number) => string }

const none = (text: string, off: boolean): string => (off || text === '--' ? NONE : text);
const rowA = (s: Scene, f: FileScene): number => (s.tags[0]!.moved ? f.cursor : f.other);
const rowB = (s: Scene, f: FileScene): number => (s.tags[1]!.moved ? f.cursor : f.other);

/** The line that names both cursors: `A 0.500s   B 2.000s   B-A 1.500s   0.67Hz`, rows for a file without a time column. */
function cursorLine(p: PairInput, ref: FileScene | undefined, a: number, b: number): string {
  const { scene: s, lang } = p;
  if (p.timed && ref !== undefined && ref.data.timeName === '') {
    return `A ${t(lang, 'row', { n: a + 1 })}   B ${t(lang, 'row', { n: b + 1 })}   B-A ${t(lang, 'rows', { n: b - a })}`;
  }
  const [xa, xb] = [s.tags[0]!.x, s.tags[1]!.x];
  const hz = p.timed ? spanHz(xb - xa) : NaN;
  return `A ${p.xText(xa)}   B ${p.xText(xb)}   B-A ${p.xText(xb - xa)}${Number.isFinite(hz) ? `   ${measText(hz, 'Hz')}` : ''}`;
}

/** A lane's figures between two rows. */
interface Figures { series: SeriesSpan; charge: Area | null; energy: ReturnType<typeof energy> }

/** The figures over the time of each file's last pair of rows, by field: a zoom or a pan reads no row again. */
const kept = new WeakMap<Data, { rows: string; fields: Map<number, Figures> }>();

function figures(f: FileScene, field: number, a: number, b: number, timed: boolean): Figures {
  const d = f.data;
  const read = (): Figures => ({
    series: seriesSpan(d, field, a, b, timed ? null : (i) => f.layout.trace[i] !== TRACE_NONE, timed),
    charge: timed ? charge(d, field, a, b, f.threshold) : null,
    energy: timed ? energy(d, field, a, b, f.threshold) : null,
  });
  if (!timed) return read();
  const rows = `${a} ${b}`;
  let k = kept.get(d);
  if (k?.rows !== rows) kept.set(d, k = { rows, fields: new Map() });
  let out = k.fields.get(field);
  if (out === undefined) k.fields.set(field, out = read());
  return out;
}

/** What two cursors show of a scene with both tags; rows a and b are the reference's. */
export function pairModel(p: PairInput, a: number, b: number): PairModel {
  const { scene: s, lang, timed } = p;
  const ref = s.files.find((f) => f.index === 0) ?? s.files[0];
  const hasTime = timed && s.files.every((f) => f.data.timeName !== '');
  const xyCompare = !timed && s.compare;
  const lines: PairLine[] = [];
  const power: PairLine[] = [];
  s.lanes.forEach((lane, k) => {
    const span = lane.hi - lane.lo;
    for (const f of s.files) {
      const field = f.fields[k]!;
      if (field < 0) continue;
      const [ra, rb] = [rowA(s, f), rowB(s, f)];
      const { series: v, charge: q, energy: e } = figures(f, field, ra, rb, timed);
      const val = (x: number, off = false): string => none(formatValue(x, lane.unit, span), off);
      const name = s.compare ? `${lane.name}  ${f.index + 1}` : lane.name;
      lines.push({
        lane: k, file: f.index, name,
        cells: [val(v.a), val(v.b), val(v.diff), val(v.min, xyCompare), val(v.max, xyCompare), val(v.mean, xyCompare),
          val(v.pp, xyCompare), measText(v.slope, `${lane.unit === 'deg' ? '°' : lane.unit}/s`)],
      });
      if (!hasTime || ampFactor(f.data, field) === null) continue;
      const u = voltageOf(f.data, field);
      const gaps = (x: { gaps: boolean } | null): string => (x?.gaps === true ? ` ${t(lang, 'gaps')}` : '');
      power.push({
        lane: k, file: f.index, name: u === null ? name : `${name} x ${shown(f.data.fields[u.field]!.name)}`,
        cells: [measText(q?.value ?? NaN, 'mAh') + gaps(q),
          u === null ? t(lang, 'noVolt') : measText(e?.value ?? NaN, 'Wh') + gaps(e), measText(e?.watts ?? NaN, 'W') + gaps(e)],
      });
    }
  });
  const notes: string[] = [];
  if (s.compare) notes.push(t(lang, 'nearest'));
  if (xyCompare) notes.push(t(lang, 'offCompare'));
  if (!hasTime) notes.push(t(lang, timed ? 'offTime' : 'offXY'));
  if (power.length > 0) notes.push(t(lang, 'signed'));
  return {
    line: cursorLine(p, ref, a, b),
    values: {
      cap: t(lang, 'cap'), lines, head: [t(lang, 'column'), 'A', 'B', 'B-A', 'MIN', 'MAX', t(lang, 'mean'), 'P-P', t(lang, 'slope')],
      off: xyCompare ? [4, 5, 6, 7, 8] : hasTime ? [] : [8],
    },
    power: power.length === 0 ? null
      : { cap: t(lang, 'powerCap'), lines: power, head: [t(lang, 'column'), t(lang, 'charge'), t(lang, 'energy'), t(lang, 'power')], off: [] },
    notes,
  };
}

/** What a screen reader says after a key or a button: which cursor moves, and the line of both. */
export const pairSay = (lang: Lang, letter: string, line: string): string => t(lang, 'say', { c: letter, line });

/** The help under the plot with two cursors. */
export const pairHelp = (lang: Lang): string => t(lang, 'help');

/** An element with its ARIA role: the narrow page shows a row as a grid, which would take the table's own roles away. */
function el(tag: string, role: string, text = ''): HTMLElement {
  const e = document.createElement(tag);
  e.setAttribute('role', role);
  e.textContent = text;
  return e;
}

function table(m: PairTable, id: string): HTMLElement {
  const tab = el('table', 'table');
  tab.id = id;
  tab.className = 'readout pair';
  const cap = document.createElement('caption');
  cap.textContent = m.cap;
  const head = el('thead', 'rowgroup');
  const hr = el('tr', 'row');
  m.head.forEach((h, c) => {
    const th = el('th', 'columnheader', h);
    th.classList.toggle('off', m.off.includes(c));
    hr.append(th);
  });
  head.append(hr);
  const body = el('tbody', 'rowgroup');
  for (const line of m.lines) {
    const tr = el('tr', 'row');
    tr.dataset.k = String(line.lane);
    tr.dataset.file = String(line.file + 1);
    const th = el('th', 'rowheader', line.name);
    tr.append(th);
    line.cells.forEach((text, c) => {
      const td = el('td', 'cell', text);
      td.dataset.l = m.head[c + 1]!;
      td.classList.toggle('off', m.off.includes(c + 1));
      tr.append(td);
    });
    body.append(tr);
  }
  tab.append(cap, head, body);
  return tab;
}

/** Writes the tables and the notes into the page's part for two cursors. */
export function renderPair(into: HTMLElement, m: PairModel): void {
  const out: HTMLElement[] = [table(m.values, 'pair-values')];
  if (m.power !== null) out.push(table(m.power, 'pair-power'));
  for (const n of m.notes) {
    const p = document.createElement('p');
    p.className = 'small muted';
    p.textContent = n;
    out.push(p);
  }
  into.replaceChildren(...out);
}
