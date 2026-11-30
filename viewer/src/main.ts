// The page: a file picked or dropped, read with the panel's reader rules,
// drawn as one lane a column on the run's time axis, with a cursor and
// zoom.  Nothing leaves the browser.

import './style.css';
import { LOG_MAX_COLUMNS, type PresetId } from './gen/tables.ts';
import { type Lang, browserLang, kindText, t } from './i18n.ts';
import { byteString, shown } from './reader/bytes.ts';
import { type Analysis, type Data, analyse, build } from './reader/csv.ts';
import { presetGet, presetMatch, presetPicks } from './reader/presets.ts';
import { LEFT, RIGHT, type Look, draw, sceneHeight, xValue } from './plot/draw.ts';
import {
  Latest, type Window, WindowCache, clampWindow, follow, fullWindow, gapMs, rowAt, zoom, formatValue, scaleOf,
  type WindowFigures,
} from './plot/view.ts';

/** The most rows the viewer reads of one file. */
export const VIEWER_MAX_ROWS = 1_000_000;

interface Run { name: string; an: Analysis; data: Data; preset: PresetId; shown: number[]; win: Window; cursor: number; threshold: number }

const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
let lang: Lang = browserLang(navigator.languages ?? [navigator.language]);
let run: Run | null = null;
let lastFile: { name: string; text: string } | null = null;
/** The window's traces, gaps and statistics, kept while only the cursor moves. */
const cache = new WindowCache();
/** Only the newest file opened may change the page. */
const loads = new Latest();
/** A paint asked for and not yet drawn: pointer moves paint once a frame. */
let frame = 0;

function look(): Look {
  const cs = getComputedStyle(document.documentElement);
  const v = (n: string): string => cs.getPropertyValue(n).trim();
  return {
    ink: v('--ink'), muted: v('--muted'), hair: v('--hair'), surface: v('--surface'), cursor: v('--cursor'),
    series: [1, 2, 3, 4, 5, 6, 7, 8].map((i) => v(`--s${i}`)),
  };
}

const laneH = (): number => (window.innerWidth < 600 ? 96 : 132);

function texts(): void {
  document.documentElement.lang = lang;
  for (const b of document.querySelectorAll<HTMLButtonElement>('.lang button')) b.setAttribute('aria-pressed', String(b.dataset.lang === lang));
  $('title').textContent = t(lang, 'title');
  document.title = t(lang, 'title');
  $('sub').textContent = t(lang, 'sub');
  $('open-text').textContent = t(lang, 'open');
  $('drop-text').textContent = t(lang, 'drop');
  $('local').textContent = t(lang, 'local');
  $('k-left').setAttribute('aria-label', t(lang, 'left'));
  $('k-right').setAttribute('aria-label', t(lang, 'right'));
  $('k-out').setAttribute('aria-label', t(lang, 'zoomOut'));
  $('k-in').setAttribute('aria-label', t(lang, 'zoomIn'));
  $('k-fit').textContent = t(lang, 'fit');
  $('plot').setAttribute('aria-label', t(lang, 'plotLabel'));
  $('help').textContent = t(lang, 'help');
  $('cols-sum').textContent = t(lang, 'series');
  $('table-cap').textContent = t(lang, 'cursor');
  $('th-name').textContent = t(lang, 'colName');
  $('th-value').textContent = t(lang, 'colValue');
  $('th-min').textContent = t(lang, 'colMin');
  $('th-max').textContent = t(lang, 'colMax');
  $('th-mean').textContent = t(lang, 'colMean');
  $('foot').textContent = t(lang, 'footer');
  if (run !== null) {
    header(run);
    columns(run);
  }
  paint();
}

function fmtDuration(s: number): string {
  return s >= 60 ? `${Math.floor(s / 60)}min${(s % 60).toFixed(0)}s` : `${s.toFixed(s >= 10 ? 1 : 2)}s`;
}

function header(r: Run): void {
  const d = r.data;
  const name = shown(r.name);
  const kind = kindText(lang, r.preset);
  $('summary').textContent = (d.timeName !== ''
    ? t(lang, 'summary', { name, rows: d.count, dur: fmtDuration(d.durationS), rate: `${d.rateHz.toFixed(1)}Hz` })
    : t(lang, 'rowsOnly', { name, rows: d.count })) + `   ${kind}`;
  const notes: [string, string][] = [];
  const p = presetGet(r.preset);
  if (p !== null && p.plot === 'XY') notes.push(['note', t(lang, 'xyRows', { kind })]);
  if (r.an.truncated) notes.push(['warn', t(lang, 'truncated', { n: r.an.rowCount })]);
  if (r.an.cutRow) notes.push(['warn', t(lang, 'cutRow')]);
  if (r.an.raggedRows > 0) notes.push(['warn', t(lang, 'ragged', { n: r.an.raggedRows })]);
  if (r.an.longRows > 0) notes.push(['warn', t(lang, 'longRows', { n: r.an.longRows })]);
  if (d.unparsedCells > 0) notes.push(['warn', t(lang, 'unparsed', { n: d.unparsedCells })]);
  if (r.an.conventionConflict) notes.push(['warn', t(lang, 'conflict', { conv: t(lang, r.an.convention === 'DE' ? 'convDE' : 'convEN') })]);
  if (r.an.timeIndex >= 0 && d.timeName === '') notes.push(['warn', t(lang, 'backwards')]);
  const box = $('notes');
  box.replaceChildren(...notes.map(([cls, text]) => {
    const div = document.createElement('div');
    div.className = `note ${cls === 'warn' ? 'warn' : ''}`;
    div.textContent = text;
    return div;
  }));
}

function columns(r: Run): void {
  const box = $('cols');
  const colors = look().series;
  box.replaceChildren(...r.data.fields.map((f, k) => {
    const label = document.createElement('label');
    const input = document.createElement('input');
    input.type = 'checkbox';
    input.checked = r.shown.includes(k);
    input.dataset.k = String(k);
    input.addEventListener('change', () => {
      r.shown = r.data.fields.map((_, j) => j).filter((j) => j === k ? input.checked : r.shown.includes(j));
      paint();
    });
    const sw = document.createElement('span');
    sw.className = 'swatch';
    sw.style.background = colors[k % colors.length]!;
    const unit = shown(f.unit);
    label.append(input, sw, `${shown(f.name)}${unit !== '' ? ` (${unit})` : ''}`);
    return label;
  }));
}

function readout(r: Run, figs: WindowFigures): void {
  const d = r.data;
  const i = r.cursor;
  const x = d.time[i]!;
  const xText = d.timeName !== '' ? `${x.toFixed(3)}s` : '';
  $('where').textContent = `${t(lang, 'row', { n: i + 1 })}${xText !== '' ? `   ${xText}` : ''}`;
  const body = ($('table') as HTMLTableElement).tBodies[0]!;
  body.replaceChildren(...r.shown.map((k) => {
    const f = d.fields[k]!;
    const { lo, hi } = scaleOf(f);
    const unit = shown(f.unit);
    const st = figs.lanes.get(k)!.stats;
    const tr = document.createElement('tr');
    for (const text of [shown(f.name), formatValue(d.values[k]![i]!, unit, hi - lo), formatValue(st.min, unit, hi - lo),
      formatValue(st.max, unit, hi - lo), formatValue(st.mean, unit, hi - lo)]) {
      const td = document.createElement('td');
      td.textContent = text;
      tr.append(td);
    }
    tr.dataset.k = String(k);
    return tr;
  }));
}

/** Paint at the next animation frame; several asks in one frame paint once. */
function paintSoon(): void {
  if (frame !== 0) return;
  frame = requestAnimationFrame(() => {
    frame = 0;
    paint();
  });
}

function paint(): void {
  if (frame !== 0) {
    cancelAnimationFrame(frame);
    frame = 0;
  }
  const canvas = $<HTMLCanvasElement>('plot');
  if (run === null) return;
  const width = canvas.clientWidth || 800;
  const lanes = run.shown.length;
  const h = sceneHeight(lanes, laneH());
  const dpr = window.devicePixelRatio || 1;
  canvas.style.height = `${h}px`;
  canvas.width = Math.round(width * dpr);
  canvas.height = Math.round(h * dpr);
  const ctx = canvas.getContext('2d');
  if (ctx === null) return;
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  const figs = cache.get(run.data, run.win, width - LEFT - RIGHT, run.threshold, run.shown);
  draw(ctx, width, {
    data: run.data, shown: run.shown, win: run.win, cursor: run.cursor, threshold: run.threshold, laneH: laneH(),
    look: look(), gapText: t(lang, 'gap'), xUnit: run.data.timeName !== '' ? 's' : '', figs,
  });
  canvas.dataset.computed = String(cache.computed);
  canvas.dataset.x0 = String(run.win.x0);
  canvas.dataset.x1 = String(run.win.x1);
  canvas.dataset.cursor = String(run.cursor);
  readout(run, figs);
  $('cols').hidden = false;
  if (lanes === 0) $('where').textContent = t(lang, 'noneChosen');
}

function fail(text: string): void {
  $('error').textContent = text;
  $('error').hidden = false;
  $('status').hidden = true;
}

/** Read a file's bytes and show it. */
export function show(name: string, text: string): void {
  lastFile = { name, text };
  $('error').hidden = true;
  const { err, an } = analyse(text, { maxRows: VIEWER_MAX_ROWS });
  if (err !== 'OK') {
    fail(t(lang, `err_${err}`, { n: LOG_MAX_COLUMNS }));
    $('run').hidden = true;
    run = null;
    return;
  }
  const preset = presetMatch(an, name);
  const picks = presetPicks(preset, an, LOG_MAX_COLUMNS);
  const rest = an.columns.map((_, c) => c).filter((c) => !picks.includes(c));
  const { err: berr, data } = build(text, an, [...picks, ...rest], LOG_MAX_COLUMNS);
  if (data === null) {
    fail(t(lang, `err_${berr}`, { n: LOG_MAX_COLUMNS }));
    $('run').hidden = true;
    run = null;
    return;
  }
  const first = picks.length > 0 ? picks.length : Math.min(4, data.fields.length);
  run = {
    name, an, data, preset, shown: data.fields.map((_, k) => k).slice(0, first), win: fullWindow(data), cursor: 0,
    threshold: gapMs(data),
  };
  $('status').hidden = true;
  $('run').hidden = false;
  header(run);
  columns(run);
  paint();
}

async function openFile(file: File): Promise<void> {
  const token = loads.begin();
  $('status').textContent = t(lang, 'reading', { name: file.name });
  $('status').hidden = false;
  await new Promise((r) => setTimeout(r, 0));
  let bytes: Uint8Array;
  try {
    bytes = new Uint8Array(await file.arrayBuffer());
  } catch {
    if (loads.isCurrent(token)) fail(t(lang, 'err_READ'));
    return;
  }
  // A file opened after this one has the page.
  if (!loads.isCurrent(token)) return;
  show(byteString(new TextEncoder().encode(file.name)), byteString(bytes));
}

function setCursor(i: number): void {
  if (run === null) return;
  run.cursor = Math.max(0, Math.min(run.data.count - 1, i));
  run.win = follow(run.win, run.cursor, run.data);
  paint();
}

function zoomBy(factor: number, x?: number): void {
  if (run === null) return;
  run.win = zoom(run.win, factor, x ?? run.data.time[run.cursor]!, run.data);
  paint();
}

function fit(): void {
  if (run === null) return;
  run.win = fullWindow(run.data);
  paint();
}

function wire(): void {
  for (const b of document.querySelectorAll<HTMLButtonElement>('.lang button')) {
    b.addEventListener('click', () => {
      lang = b.dataset.lang === 'de' ? 'de' : 'en';
      texts();
      if (run === null && lastFile !== null && !$('error').hidden) show(lastFile.name, lastFile.text);
    });
  }
  // A real button opens the hidden input, so the keyboard reaches it.
  $('open').addEventListener('click', () => $<HTMLInputElement>('file').click());
  $<HTMLInputElement>('file').addEventListener('change', (e) => {
    const f = (e.target as HTMLInputElement).files?.[0];
    if (f !== undefined) void openFile(f);
  });
  const drop = $('drop');
  for (const target of [drop, document.body]) {
    target.addEventListener('dragover', (e) => {
      e.preventDefault();
      drop.classList.add('over');
    });
    target.addEventListener('dragleave', () => drop.classList.remove('over'));
    target.addEventListener('drop', (e) => {
      e.preventDefault();
      e.stopPropagation();
      drop.classList.remove('over');
      const f = (e as DragEvent).dataTransfer?.files[0];
      if (f !== undefined) void openFile(f);
    });
  }
  $('k-left').addEventListener('click', () => run && setCursor(run.cursor - 1));
  $('k-right').addEventListener('click', () => run && setCursor(run.cursor + 1));
  $('k-out').addEventListener('click', () => zoomBy(2));
  $('k-in').addEventListener('click', () => zoomBy(0.5));
  $('k-fit').addEventListener('click', fit);

  const canvas = $<HTMLCanvasElement>('plot');
  const xAt = (e: PointerEvent | WheelEvent): number => {
    const rect = canvas.getBoundingClientRect();
    return xValue(e.clientX - rect.left, run!.win, rect.width);
  };
  let drag: { x: number; win: Window; moved: boolean } | null = null;
  canvas.addEventListener('pointerdown', (e) => {
    if (run === null) return;
    canvas.setPointerCapture(e.pointerId);
    drag = { x: e.clientX, win: run.win, moved: false };
  });
  canvas.addEventListener('pointermove', (e) => {
    if (run === null) return;
    if (drag !== null) {
      const dxPx = e.clientX - drag.x;
      if (Math.abs(dxPx) > 4) drag.moved = true;
      if (drag.moved) {
        const rect = canvas.getBoundingClientRect();
        const perPx = (drag.win.x1 - drag.win.x0) / Math.max(1, rect.width - LEFT - RIGHT);
        run.win = clampWindow({ x0: drag.win.x0 - dxPx * perPx, x1: drag.win.x1 - dxPx * perPx }, run.data);
        paintSoon();
      }
      return;
    }
    if (e.pointerType === 'mouse') {
      run.cursor = rowAt(run.data.time, xAt(e));
      paintSoon();
    }
  });
  canvas.addEventListener('pointerup', (e) => {
    if (run !== null && drag !== null && !drag.moved) {
      run.cursor = rowAt(run.data.time, xAt(e));
      paint();
    }
    drag = null;
  });
  canvas.addEventListener('pointercancel', () => { drag = null; });
  canvas.addEventListener('wheel', (e) => {
    if (run === null) return;
    e.preventDefault();
    zoomBy(e.deltaY > 0 ? 1.25 : 0.8, xAt(e));
  }, { passive: false });
  canvas.addEventListener('keydown', (e) => {
    if (run === null) return;
    const step = e.shiftKey ? 10 : 1;
    if (e.key === 'ArrowLeft') setCursor(run.cursor - step);
    else if (e.key === 'ArrowRight') setCursor(run.cursor + step);
    else if (e.key === '+' || e.key === '=') zoomBy(0.5);
    else if (e.key === '-') zoomBy(2);
    else if (e.key === '0' || e.key === 'Home') fit();
    else return;
    e.preventDefault();
  });
  window.addEventListener('resize', paint);
  window.matchMedia('(prefers-color-scheme: dark)').addEventListener('change', () => run && (columns(run), paint()));
}

wire();
texts();
