// The files' legend: a chip a file with its number, a sample of its colour
// and line pattern, the servo's name and the run's note from its `info`
// cell (or the file's name without one), the file's name, the conditions
// unlike file 1's, and the value at the cursor.  A tap on a chip switches
// the file off and on; a chip that is off is dim.  × removes the file.

import { type Lang, t } from '../i18n.ts';
import { shown } from '../reader/bytes.ts';
import { nameHead } from '../reader/presets.ts';
import { PATTERNS, fileWidth } from '../plot/draw.ts';
import { type Run, differs } from '../runs.ts';

/** What the legend calls when a file is toggled or removed: both take the index of the file. */
export interface LegendHooks { toggle: (k: number) => void; remove: (k: number) => void }

/** A file's name in the legend: `MG90S greased`, or its file name without an `info` cell. */
export function legendName(r: Run): string {
  const i = r.info;
  return i.dut !== '' ? shown(i.dut + (i.note !== '' ? ` ${i.note}` : '')) : shown(r.name);
}

/** The most characters of a name's end that a narrow chip keeps. */
const END_MAX = 12;

/**
 * A file's name in three: what a narrow chip keeps of its start, what it
 * cuts, and the end it keeps, so that the files of a series stay apart.  A
 * name that opens with a prefix of the logger and a run's number keeps
 * `MOTOR042` and its last 4, the extension.  Any other name keeps its end from the last number before the
 * extension on, `000.csv` of `limit run_000.csv`; without a number, or with
 * one more than END_MAX characters from the end, its last 8.
 */
export function nameParts(name: string): [string, string, string] {
  const run = nameHead(name);
  if (run > 0) {
    const end = Math.max(run, name.length - 4);
    return [name.slice(0, run), name.slice(run, end), name.slice(end)];
  }
  const at = name.replace(/\.[^.]*$/, '').search(/\d+\D*$/);
  const cut = at >= 0 && name.length - at <= END_MAX ? at : Math.max(0, name.length - 8);
  return ['', name.slice(0, cut), name.slice(cut)];
}

/** Fill a chip's line with a file's name, cut in its middle where the chip is narrow, and `after` it. */
function fillName(line: HTMLElement, name: string, after: string): void {
  const [start, cut, end] = nameParts(name);
  line.classList.add('file');
  line.append(...[start, cut, end + after].map((text) => {
    const s = document.createElement('span');
    s.textContent = text;
    return s;
  }));
}

/** A 32 x 12px sample of file k's line. */
function swatch(color: string, k: number): HTMLCanvasElement {
  const c = document.createElement('canvas');
  const dpr = window.devicePixelRatio || 1;
  c.width = 32 * dpr;
  c.height = 12 * dpr;
  c.style.width = '32px';
  c.style.height = '12px';
  c.style.alignSelf = 'center';
  const ctx = c.getContext('2d');
  if (ctx !== null) {
    ctx.scale(dpr, dpr);
    ctx.strokeStyle = color;
    ctx.lineWidth = fileWidth(k);
    ctx.setLineDash([...PATTERNS[k]!]);
    ctx.beginPath();
    ctx.moveTo(0, 6);
    ctx.lineTo(32, 6);
    ctx.stroke();
  }
  return c;
}

/** Fill the legend; values[k] is file k's text at the cursor. */
export function renderLegend(lang: Lang, box: HTMLElement, runs: readonly Run[], colors: readonly string[], values: readonly string[], hooks: LegendHooks): void {
  // A control of the legend with the keyboard focus: the same control of the chip in its place keeps it.
  const had = document.activeElement instanceof HTMLElement && box.contains(document.activeElement) ? document.activeElement : null;
  const focusFile = had !== null ? Number(had.closest<HTMLElement>('.chip')?.dataset.file ?? 0) : 0;
  const focusRole = had?.classList.contains('rm') === true ? 'rm' : 'toggle';
  box.replaceChildren(...runs.map((r, k) => {
    const chip = document.createElement('div');
    chip.className = `chip${r.visible ? '' : ' off'}`;
    chip.dataset.file = String(k + 1);
    chip.style.setProperty('--fc', colors[k]!);
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'toggle';
    b.setAttribute('aria-pressed', String(r.visible));
    b.setAttribute('aria-label', t(lang, 'toggle', { n: k + 1 }));
    const l1 = document.createElement('span');
    l1.className = 'l1';
    const num = document.createElement('span');
    num.textContent = k === 0 ? t(lang, 'fileRef') : t(lang, 'fileN', { n: k + 1 });
    l1.append(num, swatch(colors[k]!, k));
    const name = document.createElement('span');
    name.className = 'l2 name';
    if (r.info.dut !== '') name.textContent = legendName(r);
    else fillName(name, shown(r.name), '');
    const l2 = document.createElement('span');
    l2.className = 'l2';
    fillName(l2, shown(r.name), `   ${r.visible ? values[k] ?? '' : t(lang, 'hidden')}`);
    b.append(l1, name, l2);
    const un = k > 0 ? differs(runs[0]!, r) : [];
    if (un.length > 0) {
      const tag = document.createElement('span');
      tag.className = 'tag';
      tag.textContent = `${t(lang, 'unlike')} ${un.map((u) => t(lang, `unlike${u}`)).join(', ')}`;
      b.append(tag);
    }
    b.addEventListener('click', () => hooks.toggle(k));
    const rm = document.createElement('button');
    rm.type = 'button';
    rm.className = 'rm';
    rm.textContent = '×';
    rm.setAttribute('aria-label', t(lang, 'remove', { n: k + 1 }));
    rm.addEventListener('click', () => hooks.remove(k));
    chip.append(b, rm);
    return chip;
  }));
  if (focusFile > 0 && runs.length > 0) {
    const f = Math.min(focusFile, runs.length);
    box.querySelector<HTMLElement>(`.chip[data-file="${f}"] button.${focusRole}`)?.focus();
  }
}
