// The page: up to 4 files picked or dropped, read with the panel's reader
// rules and drawn as one lane a quantity over one x axis: the run's time,
// or the pulse or step of a LIMIT RUN and a RUDDER AUTO file, with a
// cursor or two and zoom; the files' legend, GRAPH and TABLE, and the graph saved
// as a PNG file.  A plane's files show its batch instead (page/plane.ts),
// from where a run opens as a file does.  Nothing leaves the browser.

import './style.css';
import { FILE_COLORS, LOG_MAX_COLUMNS, type PresetId } from './gen/tables.ts';
import { type Lang, graphText, kindText, t } from './i18n.ts';
import { bindLang, browserStore, showLang, startLang, writeLang } from '../../web/shared/lang.ts';
import { byteString, shown } from './reader/bytes.ts';
import { type FileScene, LEFT, RIGHT, type Look, type Scene, draw, sceneHeight, xPixel, xValue } from './plot/draw.ts';
import { laneLook } from './plot/series.ts';
import { REACH_MOUSE, REACH_TOUCH, type Tag, grabbed, rowInWindow, rowNear, secondRow } from './plot/pair.ts';
import { type Axis, Latest, type Window, clampTo, followX, formatValue, zoomOn } from './plot/view.ts';
import {
  type Layout, type Run, type ViewMode, canPulse, fieldOf, firstLanes, firstRow, pulseUnit, laneField, joinRefusal, laneScale, layoutOf,
  matchedRange, minSpanOf, nearestRow, readRun, rowsUsed, statsInView, stepRow, tableKind, xName, xRange,
} from './runs.ts';
import { type Picked, dropped, pickedOf, takesFolder } from './plane/picked.ts';
import { renderLegend } from './page/legend.ts';

export { VIEWER_MAX_ROWS } from './runs.ts';

interface State {
  runs: Run[]; mode: ViewMode; lays: Layout[]; axis: Axis; shown: number[]; win: Window;
  /** The row of the cursor moved, the row of the other one (-1 with one cursor), and that the one moved is B. */
  cursor: number; other: number; movesB: boolean;
  tab: 'GRAPH' | 'TABLE'; refusals: string[];
}

const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const store = browserStore();
let lang: Lang = startLang(store);
let st: State | null = null;
let lastFiles: { name: string; text: string }[] = [];
/** Only the newest open may change the page. */
const loads = new Latest();
/** A plane is open: what a run opened from it goes back to. */
let plane = false;
/** The code of two cursors, loaded once the first file is open. */
let pairs: typeof import('./page/pair.ts') | null = null;
const loadPairs = async (): Promise<void> => { pairs ??= await import('./page/pair.ts'); };
/** A paint asked for and not yet drawn: pointer moves paint once a frame. */
let frame = 0;

const dark = (): boolean => window.matchMedia('(prefers-color-scheme: dark)').matches;

function look(): Look {
  const cs = getComputedStyle(document.documentElement);
  const v = (n: string): string => cs.getPropertyValue(n).trim();
  return {
    ink: v('--ink'), muted: v('--muted'), hair: v('--hair'), surface: v('--surface'), cursor: v('--ink'), ok: v('--ok'),
    warn: v('--warn'), danger: v('--danger'),
    files: FILE_COLORS[dark() ? 'dark' : 'light'],
  };
}

const movesButtons = (): NodeListOf<HTMLButtonElement> => document.querySelectorAll<HTMLButtonElement>('#moves button');
const laneH = (): number => (window.innerWidth < 600 ? 96 : 132);

function texts(): void {
  showLang(lang);
  const set = (id: string, key: Parameters<typeof t>[1]): void => { $(id).textContent = t(lang, key); };
  set('title', 'title');
  document.title = t(lang, 'title');
  set('sub', 'sub');
  set('open-text', 'open');
  set('add-text', 'add');
  set('drop-text', 'drop');
  set('local', 'local');
  set('add-hint', 'addHint');
  set('open-folder', 'openFolder');
  set('plane-hint', $('open-folder').hidden ? 'planeFiles' : 'planeFolder');
  if (plane) void drawPlane();
  $('k-left').setAttribute('aria-label', t(lang, 'left'));
  $('k-right').setAttribute('aria-label', t(lang, 'right'));
  $('k-out').setAttribute('aria-label', t(lang, 'zoomOut'));
  $('k-in').setAttribute('aria-label', t(lang, 'zoomIn'));
  set('k-fit', 'fit');
  set('k-png', 'savePng');
  set('moves-label', 'moves');
  for (const b of movesButtons()) b.setAttribute('aria-label', t(lang, 'moveOne', { c: b.dataset.c! }));
  $('plot').setAttribute('aria-label', t(lang, 'plotLabel'));
  set('cols-sum', 'series');
  set('table-cap', 'cursor');
  set('th-name', 'colName');
  set('th-value', 'colValue');
  set('th-min', 'colMin');
  set('th-max', 'colMax');
  set('th-mean', 'colMean');
  set('fig-cap', 'figCap');
  set('fig-note', 'figNote');
  set('xaxis-label', 'xAxis');
  set('foot', 'footer');
  const tab = (sel: string, text: string): void => { document.querySelector<HTMLButtonElement>(sel)!.textContent = text; };
  tab('#tabs [data-tab="GRAPH"]', t(lang, 'tabGraph'));
  tab('#tabs [data-tab="TABLE"]', t(lang, 'tabTable'));
  tab('#views [data-view="RUDDR_SEARCH"]', graphText(lang, 'SEARCH'));
  tab('#views [data-view="RUDDR_STEPS"]', graphText(lang, 'STEPS'));
  tab('#xaxis [data-x="TIME"]', t(lang, 'xTime'));
  tab('#xaxis [data-x="PULSE"]', t(lang, 'xPulse'));
  if (st !== null) {
    header(st);
    columns(st);
  }
  paint();
}

function fmtDuration(s: number): string {
  return s >= 60 ? `${Math.floor(s / 60)}min${(s % 60).toFixed(0)}s` : `${s.toFixed(s >= 10 ? 1 : 2)}s`;
}

const ref = (s: State): Run => s.runs[0]!;

function header(s: State): void {
  const r = ref(s);
  const d = r.data;
  const name = shown(r.name);
  const kind = kindText(lang, r.preset);
  if (s.runs.length > 1) {
    $('summary').textContent = t(lang, 'compareSummary', { name, files: s.runs.length, kind });
  } else {
    $('summary').textContent = (d.timeName !== ''
      ? t(lang, 'summary', { name, rows: d.count, dur: fmtDuration(d.durationS), rate: `${d.rateHz.toFixed(1)}Hz` })
      : t(lang, 'rowsOnly', { name, rows: d.count })) + `   ${kind}`;
    // A sweep that repeats: its period, as the panel's summary line (log_sweep.c).
    if (r.sweep !== null && r.sweep.periodic) {
      const p = r.sweep.periodS;
      $('summary').textContent += `   ${graphText(lang, 'PERIOD').replace('%s', p.toFixed(p < 10 ? 2 : 1))}`;
    }
  }
  const notes: [string, string][] = s.refusals.map((x) => ['warn', x]);
  const an = r.an;
  if (an.truncated) notes.push(['warn', t(lang, 'truncated', { n: an.rowCount })]);
  if (an.cutRow) notes.push(['warn', t(lang, 'cutRow')]);
  if (an.raggedRows > 0) notes.push(['warn', t(lang, 'ragged', { n: an.raggedRows })]);
  if (an.longRows > 0) notes.push(['warn', t(lang, 'longRows', { n: an.longRows })]);
  if (d.unparsedCells > 0) notes.push(['warn', t(lang, 'unparsed', { n: d.unparsedCells })]);
  if (an.conventionConflict) notes.push(['warn', t(lang, 'conflict', { conv: t(lang, an.convention === 'DE' ? 'convDE' : 'convEN') })]);
  if (an.timeIndex >= 0 && d.timeName === '') notes.push(['warn', t(lang, 'backwards')]);
  // The rows the panel's limits take: TABLE's figures 4096, the XY graph 2048 (log_fig.h, log_marks.h).
  for (const f of s.runs) {
    const u = rowsUsed(f, s.mode.preset);
    const who = s.runs.length > 1 ? `${shown(f.name)}: ` : '';
    if (u.figRows !== null) notes.push(['warn', who + t(lang, 'figRows', { used: u.figRows, n: u.rows })]);
    if (u.xyRows !== null) notes.push(['warn', who + t(lang, 'xyRows', { used: u.xyRows, n: u.rows })]);
  }
  const lr = r.marks.LIMIT?.levelRefused;
  if (lr !== undefined) notes.push(['warn', t(lang, 'levelUnit', { col: lr.column, unit: lr.unit === '' ? '-' : lr.unit })]);
  $('notes').replaceChildren(...notes.map(([cls, text]) => {
    const div = document.createElement('div');
    div.className = `note ${cls === 'warn' ? 'warn' : ''}`;
    div.textContent = text;
    return div;
  }));
  const tabsOn = tableKind(r.preset);
  $('tabs').hidden = !tabsOn;
  if (!tabsOn) s.tab = 'GRAPH';
  $('views').hidden = !r.preset.startsWith('RUDDR');
  $('xaxis').hidden = !canPulse(r.preset);
  const press = (sel: string, on: (b: HTMLButtonElement) => boolean): void => {
    for (const b of document.querySelectorAll<HTMLButtonElement>(sel)) b.setAttribute('aria-pressed', String(on(b)));
  };
  press('#tabs button', (b) => b.dataset.tab === s.tab);
  press('#views button', (b) => b.dataset.view === s.mode.preset);
  press('#xaxis button', (b) => (b.dataset.x === 'PULSE') === (s.mode.preset === 'SERVO_PULSE'));
  $('graph-part').hidden = s.tab !== 'GRAPH';
  $('table-part').hidden = s.tab !== 'TABLE';
  $('add-box').hidden = false;
  $('add-hint').hidden = false;
}

/** The reference's columns that can be a lane: every column of numbers but the x column. */
function laneFields(s: State): number[] {
  const x = xName(s.mode);
  return ref(s).data.fields.map((_, k) => k).filter((k) => x === '' || ref(s).data.fields[k]!.name.toLowerCase() !== x);
}

function columns(s: State): void {
  const d = ref(s).data;
  $('cols').replaceChildren(...laneFields(s).map((k) => {
    const f = d.fields[k]!;
    const label = document.createElement('label');
    const input = document.createElement('input');
    input.type = 'checkbox';
    input.checked = s.shown.includes(k);
    input.dataset.k = String(k);
    input.addEventListener('change', () => {
      s.shown = d.fields.map((_, j) => j).filter((j) => (j === k ? input.checked : s.shown.includes(j)));
      paint();
    });
    const sw = document.createElement('span');
    sw.className = 'swatch';
    sw.style.background = laneLook(f, dark()).color;
    const unit = shown(f.unit);
    label.append(input, sw, `${shown(f.name)}${unit !== '' ? ` (${unit})` : ''}`);
    return label;
  }));
}

/** The lanes a view shows first (firstLanes()), of the columns that can be a lane. */
function defaultLanes(s: State): number[] {
  const lanes = laneFields(s);
  return firstLanes(ref(s), s.mode.preset).filter((k) => lanes.includes(k));
}

/** Lay every file out for the view, and hold the window inside its new range. */
function relayout(s: State, reset: boolean): void {
  s.lays = s.runs.map((r) => layoutOf(r, s.mode));
  const full = xRange(s.runs, s.lays);
  s.axis = { full, minSpan: minSpanOf(ref(s), s.lays[0]!, full) };
  if (reset) {
    s.win = full;
    s.cursor = firstRow(s.lays[0]!);
    s.other = -1;
    s.movesB = false;
    s.shown = defaultLanes(s);
  } else {
    s.win = clampTo(s.win, s.axis);
    if (s.cursor < 0 || s.lays[0]!.trace[s.cursor] === 0x0f) s.cursor = firstRow(s.lays[0]!);
  }
}

const xUnitOf = (s: State): string => {
  const x = xName(s.mode);
  if (x === '') return ref(s).data.timeName !== '' ? 's' : '';
  // A pulse in a unit of time is drawn in us (layoutOf()).
  if (x === 'pulse' && pulseUnit(ref(s)).k !== null && fieldOf(ref(s), x) >= 0) return 'us';
  const k = fieldOf(ref(s), x);
  return k >= 0 ? ref(s).data.fields[k]!.unit : '';
};

function xText(s: State, v: number): string {
  const u = xUnitOf(s);
  if (!Number.isFinite(v)) return '--';
  return u === 's' ? `${v.toFixed(3)}s` : `${v.toFixed(u === 'us' ? 0 : 2)}${u === 'deg' ? '°' : u}`;
}

/** Cursors A and B as the plot names them; empty with one cursor. */
function tagsOf(s: State): Tag[] {
  if (s.other < 0) return [];
  const [moved, other] = [s.lays[0]!.x[s.cursor]!, s.lays[0]!.x[s.other]!];
  return [{ letter: 'A', x: s.movesB ? other : moved, moved: !s.movesB }, { letter: 'B', x: s.movesB ? moved : other, moved: s.movesB }];
}

/** The scene the canvas draws: on screen or into the PNG file. */
function scene(s: State, lh: number, width: number): Scene {
  const lanes = s.shown.map((k) => {
    const f = ref(s).data.fields[k]!;
    const sc = laneScale(s.runs, s.lays, f);
    return { name: shown(f.name), unit: shown(f.unit), lo: sc.lo, hi: sc.hi };
  });
  const cursorX = s.cursor >= 0 ? s.lays[0]!.x[s.cursor]! : NaN;
  const files: FileScene[] = [];
  s.runs.forEach((r, k) => {
    if (!r.visible) return;
    const lay = s.lays[k]!;
    // Another file's row at a cursor: none past the step that breaks its line, or past a row's step on an XY graph.
    const limit = !lay.time ? minSpanOf(r, lay, { x0: -Infinity, x1: Infinity }) / 7 : r.data.timeName !== '' ? r.threshold / 1000 : 0.5;
    // File 1 draws the field chosen; the others the field of its name and unit.
    const fields = s.shown.map((j) => (k === 0 ? j : laneField(r, ref(s).data.fields[j]!)));
    files.push({
      index: k, layout: lay, data: r.data, threshold: r.threshold, fields,
      cursor: k === 0 ? s.cursor : rowNear(lay, cursorX, limit),
      other: k === 0 || s.other < 0 ? s.other : rowNear(lay, s.lays[0]!.x[s.other]!, limit),
      values: fields.map((i) => (i >= 0 ? r.data.values[i]! : null)),
      figs: lay.time ? r.cache.get(r.data, s.win, width - LEFT - RIGHT, r.threshold, fields.filter((i) => i >= 0)) : undefined,
    });
  });
  const compare = s.runs.length > 1;
  const m = matchedRange(s.runs, s.lays, s.mode);
  if (s.mode.preset === 'LIMIT' || s.mode.preset === 'SERVO_PULSE') void loadFigRanges(s);
  return {
    lanes, files, win: s.win, cursorX, tags: tagsOf(s), compare, laneH: lh, look: look(), gapText: t(lang, 'gap'), xUnit: shown(xUnitOf(s)),
    marks: compare ? [] : s.lays[0]!.marks, markText: (kind) => graphText(lang, kind),
    matched: m, matchedText: m !== null ? t(lang, 'matched', { lo: xText(s, m[0]).replace(/[^0-9.\-]+$/, ''), hi: xText(s, m[1]) }) : t(lang, 'noMatched'),
    laneColumn: s.shown.map((k) => ref(s).data.fields[k]!.column), laneLook: s.shown.map((k) => laneLook(ref(s).data.fields[k]!, dark())),
  };
}

/** What two cursors show, for the page and the PNG file; null with one cursor. */
function pairOf(s: State, sc: Scene): import('./page/pair.ts').PairModel | null {
  if (pairs === null || sc.tags.length === 0) return null;
  const [a, b] = s.movesB ? [s.other, s.cursor] : [s.cursor, s.other];
  return pairs.pairModel({ lang, scene: sc, timed: s.lays[0]!.time, xText: (v) => xText(s, v) }, a, b);
}

function readout(s: State, sc: Scene): void {
  const pair = pairOf(s, sc);
  $('table').hidden = pair !== null;
  $('pair').hidden = pair === null;
  $('moves').hidden = pair === null;
  $('k-cursor').textContent = `CURSOR: ${t(lang, pair === null ? 'setB' : 'removeB')}`;
  for (const b of movesButtons()) b.setAttribute('aria-pressed', String((b.dataset.c === 'B') === s.movesB));
  $('help').textContent = pair === null ? t(lang, 'help') : pairs!.pairHelp(lang);
  const r = ref(s);
  const x = sc.cursorX;
  if (pair !== null) pairs!.renderPair($('pair'), pair);
  $('where').textContent = pair !== null ? pair.line : s.cursor >= 0 ? `${t(lang, 'row', { n: s.cursor + 1 })}${(r.data.timeName !== '' || xName(s.mode) !== '') ? `   ${xText(s, x)}` : ''}` : '';
  const body = ($('table') as HTMLTableElement).tBodies[0]!;
  const rows: HTMLTableRowElement[] = [];
  sc.lanes.forEach((lane, k) => {
    for (const f of sc.files) {
      const v = f.values[k];
      if (v === null || v === undefined) continue;
      const span = lane.hi - lane.lo;
      const stt = f.figs?.lanes.get(f.fields[k]!)?.stats ?? statsInView(f.layout, v, s.win);
      const tr = document.createElement('tr');
      const name = sc.compare ? `${lane.name}  ${f.index + 1}` : lane.name;
      for (const text of [name, formatValue(f.cursor >= 0 ? v[f.cursor]! : NaN, lane.unit, span), formatValue(stt.min, lane.unit, span),
        formatValue(stt.max, lane.unit, span), formatValue(stt.mean, lane.unit, span)]) {
        const td = document.createElement('td');
        td.textContent = text;
        tr.append(td);
      }
      tr.dataset.k = String(s.shown[k]);
      tr.dataset.file = String(f.index + 1);
      rows.push(tr);
    }
  });
  body.replaceChildren(...rows);
  // The legend's value: each file's first lane at the cursor.
  const first = sc.lanes[0];
  const values = s.runs.map((_, k) => {
    const f = sc.files.find((g) => g.index === k);
    const v = f?.values[0];
    return first === undefined || f === undefined || v === null || v === undefined || f.cursor < 0
      ? '' : `${first.name} ${formatValue(v[f.cursor]!, first.unit, first.hi - first.lo)}`;
  });
  const colors = look().files;
  renderLegend(lang, $('files'), s.runs, colors, values, { toggle: toggleFile, remove: removeFile });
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
  if (st === null) return;
  const s = st;
  if (s.tab === 'TABLE') void paintTable(s);
  const canvas = $<HTMLCanvasElement>('plot');
  const width = canvas.clientWidth || 800;
  const sc = scene(s, laneH(), width);
  const h = sceneHeight(sc.lanes.length, sc.laneH, sc.compare);
  const dpr = window.devicePixelRatio || 1;
  canvas.style.height = `${h}px`;
  canvas.width = Math.round(width * dpr);
  canvas.height = Math.round(h * dpr);
  const ctx = canvas.getContext('2d');
  if (ctx !== null) {
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    if (s.tab === 'GRAPH') draw(ctx, width, sc);
  }
  canvas.dataset.computed = String(s.runs.reduce((n, r) => n + r.cache.computed, 0));
  canvas.dataset.x0 = String(s.win.x0);
  canvas.dataset.x1 = String(s.win.x1);
  canvas.dataset.cursor = String(s.cursor);
  canvas.dataset.other = String(s.other);
  canvas.dataset.moves = s.other < 0 ? '' : s.movesB ? 'B' : 'A';
  canvas.dataset.files = String(sc.files.length);
  canvas.dataset.matched = sc.matched !== null ? `${sc.matched[0]},${sc.matched[1]}` : '';
  canvas.dataset.marks = sc.marks.filter((m) => !m.level).map((m) => `${m.kind}@${m.at}`).join(' ');
  readout(s, sc);
  if (sc.lanes.length === 0) $('where').textContent = t(lang, 'noneChosen');
}

/** The figures' ranges of LIMIT and SERVO files, for the matched range over the pulse: loaded with the figures' code, then painted again. */
async function loadFigRanges(s: State): Promise<void> {
  const todo = s.runs.filter((r) => r.figRange === undefined);
  if (todo.length === 0) return;
  const f = await import('./figures/fig.ts');
  for (const r of todo) {
    if (r.figRange !== undefined) continue;
    const run = f.figRead(r.text, r.an, r.preset);
    r.figRange = run === null ? null : f.figRange(run);
  }
  if (st === s) paint();
}

/** TABLE: its code and the figures' are loaded when it is first shown. */
async function paintTable(s: State): Promise<void> {
  const m = await import('./page/figtable.ts');
  if (st !== s || s.tab !== 'TABLE') return;
  m.renderTable(lang, m.tableFiles(s.runs, look().files), $('figs') as HTMLTableElement, $('fig-range'));
  $('table-part').dataset.ready = String(s.runs.length);
}

function fail(text: string): void {
  $('error').textContent = text;
  $('error').hidden = false;
  $('status').hidden = true;
}

const readError = (err: string): string => t(lang, `err_${err}` as Parameters<typeof t>[1], { n: LOG_MAX_COLUMNS });

/** Show files: replace (a new reference and what follows it) or add to the comparison. */
export function showFiles(files: readonly { name: string; text: string }[], add: boolean): void {
  $('error').hidden = true;
  const runs = add && st !== null ? [...st.runs] : [];
  const refusals: string[] = [];
  let firstErr = '';
  for (const f of files) {
    const { err, run } = readRun(f.name, f.text);
    if (run === null) {
      // Each refused file stays named; a pick that is all refused shows the first reason alone.
      if (firstErr === '') firstErr = readError(err);
      refusals.push(t(lang, 'refuseRead', { name: shown(f.name), why: readError(err) }));
      continue;
    }
    const why = joinRefusal(runs, run);
    if (why === null) runs.push(run);
    else if (why === 'FULL') refusals.push(t(lang, 'refuseFull', { name: shown(f.name) }));
    else if (why === 'UNIT') {
      refusals.push(t(lang, 'refuseUnit', { name: shown(f.name), unit: shown(pulseUnit(run).unit), ref: shown(pulseUnit(runs[0]!).unit) }));
    }
    else refusals.push(t(lang, kindOfRef(runs) === 'NONE' ? 'refuseOther' : 'refuseKind', { name: shown(f.name) }));
  }
  if (runs.length === 0) {
    fail(firstErr !== '' && refusals.length === files.length && files.length === 1 ? firstErr : refusals.join(' ') || firstErr || readError('READ'));
    $('run').hidden = true;
    st = null;
    return;
  }
  const sameRef = add && st !== null && st.runs[0] === runs[0];
  const r0 = runs[0]!;
  const mode: ViewMode = sameRef ? st!.mode : { preset: r0.preset };
  const s: State = sameRef
    ? { ...st!, runs, refusals }
    : { runs, mode, lays: [], axis: { full: { x0: 0, x1: 1 }, minSpan: 0 }, shown: [], win: { x0: 0, x1: 1 }, cursor: 0, other: -1, movesB: false, tab: 'GRAPH', refusals };
  st = s;
  // A file added keeps the lanes and the cursor; the window becomes the new whole range.
  relayout(s, !sameRef);
  if (sameRef) s.win = s.axis.full;
  $('status').hidden = true;
  $('run').hidden = false;
  header(s);
  columns(s);
  paint();
  // Ahead of the press on CURSOR, which without the network finds it here; a failure is met by that press again.
  loadPairs().catch(() => undefined);
}

const kindOfRef = (runs: readonly Run[]): string => (runs.length > 0 ? runs[0]!.preset : 'NONE');

/** Read one file's bytes and show it (one file, a new reference). */
export function show(name: string, text: string): void {
  lastFiles = [{ name, text }];
  showFiles(lastFiles, false);
}

/** Shows the plane's part or the run's; with a run of the plane, the way back to it. */
function showPart(part: 'plane' | 'run'): void {
  $('plane').hidden = part !== 'plane';
  $('to-plane').hidden = !plane;
  if (part === 'plane') {
    $('run').hidden = true;
    $('add-box').hidden = true;
    $('add-hint').hidden = true;
  }
}

/** Draws the plane chosen; its code is loaded with the first one. */
async function drawPlane(): Promise<void> {
  const m = await import('./page/plane.ts');
  m.drawPlane(lang, (name, text) => {
    show(name, text);
    // A run the reader refuses leaves the plane on the page, under the reason.
    if (st === null) return;
    showPart('run');
    $('to-plane').focus();
  });
}

/** Shows the planes of a folder, or of files picked together. */
async function openPlane(files: Picked[], folder: boolean, token: number): Promise<void> {
  const m = await import('./page/plane.ts');
  await m.openPlanes(files, folder, () => loads.isCurrent(token));
  if (!loads.isCurrent(token)) return;
  plane = true;
  st = null;
  lastFiles = [];
  $('error').hidden = true;
  $('status').hidden = true;
  await drawPlane();
  if (!loads.isCurrent(token)) return;
  showPart('plane');
}

async function openFiles(list: readonly Picked[], add: boolean, folder = false): Promise<void> {
  if (list.length === 0 && !folder) return;
  const token = loads.begin();
  $('status').textContent = t(lang, 'reading', { name: folder ? list[0]?.path.split('/')[0] ?? '' : list.map((f) => f.path).join(', ') });
  $('status').hidden = false;
  await new Promise((r) => setTimeout(r, 0));
  let files: { name: string; text: string }[];
  try {
    if (folder) return await openPlane([...list], true, token);
    // By the first lines, whatever a computer renamed a file to: `batch_007 (1).csv` is batch_007.csv.  No file is read whole for it.
    const known = await Promise.all(list.map(async (f) => {
      const m = /^\ufeff?rcbench (plane|batch), format [^]*?(?:\nbatch,(\d{1,3})\D|$)/.exec(await (await f.get()).slice(0, 512).text());
      return m === null ? f : { ...f, path: m[1] === 'plane' ? 'plane.csv' : `batch_${(m[2] ?? '').padStart(3, '0')}.csv` };
    }));
    if (known.some((f, k) => f !== list[k])) return await openPlane(known, false, token);
    files = await Promise.all(list.map(async (f) => ({
      name: byteString(new TextEncoder().encode(f.path)), text: byteString(new Uint8Array(await (await f.get()).arrayBuffer())),
    })));
  } catch {
    if (loads.isCurrent(token)) fail(t(lang, 'err_READ'));
    return;
  }
  // Files opened after these have the page.
  if (!loads.isCurrent(token)) return;
  if (!add) plane = false;
  lastFiles = add ? [...lastFiles, ...files] : files;
  showFiles(files, add);
  showPart('run');
}

function toggleFile(k: number): void {
  if (st === null) return;
  const r = st.runs[k];
  if (r === undefined) return;
  r.visible = !r.visible;
  relayout(st, false);
  paint();
}

function removeFile(k: number): void {
  if (st === null) return;
  const runs = st.runs.filter((_, j) => j !== k);
  lastFiles = lastFiles.filter((f) => runs.some((r) => r.name === f.name && r.text === f.text));
  if (runs.length === 0) {
    st = null;
    $('run').hidden = true;
    $('add-box').hidden = true;
    $('add-hint').hidden = true;
    // The last file is gone with the focus on its chip: OPEN FILE takes it.
    $('open').focus();
    if (plane) showPart('plane');
    return;
  }
  const newRef = k === 0;
  st.runs = runs;
  st.refusals = [];
  if (newRef) st.mode = { preset: runs[0]!.preset };
  relayout(st, newRef);
  header(st);
  columns(st);
  paint();
}

function setMode(m: Partial<ViewMode>): void {
  if (st === null) return;
  st.mode = { ...st.mode, ...m };
  relayout(st, true);
  header(st);
  columns(st);
  paint();
}

function setCursor(i: number): void {
  if (st === null || i < 0) return;
  st.cursor = i;
  st.win = followX(st.win, st.lays[0]!.x[i]!, st.axis);
  paint();
}

const moveCursor = (dir: number, count: number): void => {
  if (st === null) return;
  setCursor(stepRow(st.lays[0]!, st.cursor, dir, count));
  say();
};

/** Tells a screen reader where the cursor stands, after a key or a button; the pointer's moves are not told. */
function say(): void {
  if (st === null) return;
  const line = $('where').textContent ?? '';
  $('say').textContent = pairs !== null && st.other >= 0 ? pairs.pairSay(lang, st.movesB ? 'B' : 'A', line) : line;
}

/** Gives the keys and the taps the other cursor. */
function swapCursors(s: State): void {
  [s.cursor, s.other] = [s.other, s.cursor];
  s.movesB = !s.movesB;
}

/** CURSOR: sets cursor B inside the window, or takes it away; A stays. */
async function toggleCursor(): Promise<void> {
  if (st === null) return;
  const s = st;
  if (s.other >= 0) {
    if (s.movesB) swapCursors(s);
    s.other = -1;
  } else {
    const row = secondRow(s.lays[0]!, s.cursor, s.win);
    if (row < 0) {
      $('say').textContent = $('where').textContent = t(lang, 'noSecond');
      return;
    }
    await loadPairs();
    // Another file, another view or a second press while the code was loaded.
    if (st !== s || s.other >= 0) return;
    s.other = secondRow(s.lays[0]!, s.cursor, s.win);
    if (s.other < 0) return;
    swapCursors(s);
  }
  paint();
  say();
}

function zoomBy(factor: number, x?: number): void {
  if (st === null) return;
  const cx = st.cursor >= 0 ? st.lays[0]!.x[st.cursor]! : (st.win.x0 + st.win.x1) / 2;
  st.win = zoomOn(st.win, factor, x ?? cx, st.axis);
  paint();
}

function fit(): void {
  if (st === null) return;
  st.win = st.axis.full;
  paint();
}

/** SAVE PNG: the export's code is loaded on the first press. */
async function savePng(): Promise<void> {
  if (st === null) return;
  const s = st;
  const { PNG_WIDTH, exportPng } = await import('./page/export.ts');
  const header = s.runs.length > 1 ? t(lang, 'compareSummary', { name: shown(ref(s).name), files: s.runs.length, kind: kindText(lang, ref(s).preset) })
    : $('summary').textContent ?? '';
  const sc = scene(s, 132, PNG_WIDTH);
  exportPng(sc, pairOf(s, sc), header, s.runs, look(), `${shown(ref(s).name).replace(/\.[^.]*$/, '')}${s.runs.length > 1 ? '-compare' : ''}.png`);
}

function wire(): void {
  bindLang((picked) => {
    lang = picked;
    writeLang(store, lang);
    texts();
    if (st === null && lastFiles.length > 0 && !$('error').hidden) showFiles(lastFiles, false);
  });
  // Real buttons open the hidden inputs, so the keyboard reaches them.
  $('open').addEventListener('click', () => $<HTMLInputElement>('file').click());
  $('add-box').addEventListener('click', () => $<HTMLInputElement>('add').click());
  $('open-folder').addEventListener('click', () => $<HTMLInputElement>('folder').click());
  $('to-plane').addEventListener('click', () => {
    st = null;
    lastFiles = [];
    $('error').hidden = true;
    showPart('plane');
    $('plane').querySelector<HTMLElement>('.act, select')?.focus();
  });
  $('plane').addEventListener('chosen', () => {
    $('error').hidden = true;
    void drawPlane();
  });
  // The plane drawn again takes its list back to what is shown.
  $('plane').addEventListener('unread', () => void drawPlane().then(() => fail(t(lang, 'err_READ'))));
  for (const id of ['file', 'folder', 'add']) {
    $<HTMLInputElement>(id).addEventListener('change', (e) => {
      const input = e.target as HTMLInputElement;
      void openFiles(pickedOf([...(input.files ?? [])]), id === 'add', id === 'folder');
      input.value = '';
    });
  }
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
      // A drop with a file open adds to the comparison; with none it opens.
      dropped((e as DragEvent).dataTransfer).then(({ files, folder }) => openFiles(files, st !== null && !folder, folder))
        .catch(() => fail(t(lang, 'err_READ')));
    });
  }
  for (const b of document.querySelectorAll<HTMLButtonElement>('#tabs button')) {
    b.addEventListener('click', () => {
      if (st === null) return;
      st.tab = b.dataset.tab === 'TABLE' ? 'TABLE' : 'GRAPH';
      header(st);
      paint();
    });
  }
  for (const b of document.querySelectorAll<HTMLButtonElement>('#views button')) {
    b.addEventListener('click', () => setMode({ preset: (b.dataset.view ?? 'RUDDR_SEARCH') as PresetId }));
  }
  for (const b of document.querySelectorAll<HTMLButtonElement>('#xaxis button')) {
    b.addEventListener('click', () => setMode({ preset: b.dataset.x === 'PULSE' ? 'SERVO_PULSE' : 'SERVO' }));
  }
  $('k-left').addEventListener('click', () => moveCursor(-1, 1));
  $('k-right').addEventListener('click', () => moveCursor(1, 1));
  $('k-out').addEventListener('click', () => zoomBy(2));
  $('k-in').addEventListener('click', () => zoomBy(0.5));
  $('k-fit').addEventListener('click', fit);
  $('k-png').addEventListener('click', () => void savePng());
  $('k-cursor').addEventListener('click', () => void toggleCursor());
  for (const b of movesButtons()) {
    b.addEventListener('click', () => {
      if (st === null || st.other < 0) return;
      if ((b.dataset.c === 'B') !== st.movesB) swapCursors(st);
      paint();
      say();
    });
  }

  const canvas = $<HTMLCanvasElement>('plot');
  const xAt = (e: PointerEvent | WheelEvent): number => {
    const rect = canvas.getBoundingClientRect();
    return xValue(e.clientX - rect.left, st!.win, rect.width);
  };
  const pointAt = (e: PointerEvent): void => {
    if (st === null) return;
    const i = nearestRow(st.lays[0]!, xAt(e));
    if (i >= 0) st.cursor = i;
    paintSoon();
  };
  /** The cursor a press here takes.  One cursor follows the mouse, so the mouse grabs only one of two. */
  const inReach = (e: PointerEvent): Tag | null => {
    const mouse = e.pointerType === 'mouse';
    const s = st!;
    if (s.cursor < 0 || (mouse && s.other < 0)) return null;
    const rect = canvas.getBoundingClientRect();
    const tags = s.other >= 0 ? tagsOf(s) : [{ letter: 'A' as const, x: s.lays[0]!.x[s.cursor]!, moved: true }];
    return grabbed(e.clientX - rect.left, tags, s.win, rect.width, mouse ? REACH_MOUSE : REACH_TOUCH);
  };
  /** The press held: a pan, or the cursor taken with its distance from the pointer in px. */
  let drag: { id: number; x: number; win: Window; moved: boolean; held: number | null } | null = null;
  canvas.addEventListener('pointerdown', (e) => {
    if (st === null || drag !== null || e.button > 0) return;
    canvas.setPointerCapture(e.pointerId);
    const tag = inReach(e);
    let held: number | null = null;
    if (tag !== null) {
      const rect = canvas.getBoundingClientRect();
      held = xPixel(tag.x, st.win, rect.width) - (e.clientX - rect.left);
      if (!tag.moved) swapCursors(st);
      paintSoon();
    }
    drag = { id: e.pointerId, x: e.clientX, win: st.win, moved: false, held };
  });
  canvas.addEventListener('pointermove', (e) => {
    if (st === null) return;
    if (drag === null) {
      const tag = inReach(e);
      canvas.style.cursor = tag !== null ? 'ew-resize' : '';
      // One cursor follows the mouse; of two each stays where it was put.
      if (e.pointerType === 'mouse' && st.other < 0) pointAt(e);
      return;
    }
    if (e.pointerId !== drag.id) return;
    const dxPx = e.clientX - drag.x;
    if (Math.abs(dxPx) > 4) drag.moved = true;
    if (!drag.moved) return;
    const rect = canvas.getBoundingClientRect();
    if (drag.held !== null) {
      const x = xValue(e.clientX - rect.left + drag.held, st.win, rect.width);
      const i = rowInWindow(st.lays[0]!, Math.max(st.win.x0, Math.min(st.win.x1, x)), st.win);
      if (i >= 0) st.cursor = i;
    } else {
      const perPx = (drag.win.x1 - drag.win.x0) / Math.max(1, rect.width - LEFT - RIGHT);
      st.win = clampTo({ x0: drag.win.x0 - dxPx * perPx, x1: drag.win.x1 - dxPx * perPx }, st.axis);
    }
    paintSoon();
  });
  canvas.addEventListener('pointerup', (e) => {
    if (drag === null || e.pointerId !== drag.id) return;
    // A tap on a cursor takes it and leaves it where it stands.
    if (st !== null && !drag.moved && drag.held === null) {
      pointAt(e);
      paint();
    }
    drag = null;
  });
  canvas.addEventListener('pointercancel', (e) => { if (drag?.id === e.pointerId) drag = null; });
  canvas.addEventListener('wheel', (e) => {
    if (st === null) return;
    e.preventDefault();
    zoomBy(e.deltaY > 0 ? 1.25 : 0.8, xAt(e));
  }, { passive: false });
  canvas.addEventListener('keydown', (e) => {
    if (st === null) return;
    const step = e.shiftKey ? 10 : 1;
    if (e.key === 'ArrowLeft') moveCursor(-1, step);
    else if (e.key === 'ArrowRight') moveCursor(1, step);
    else if (e.key === '+' || e.key === '=') zoomBy(0.5);
    else if (e.key === '-') zoomBy(2);
    else if (e.key === '0' || e.key === 'Home') fit();
    else return;
    e.preventDefault();
  });
  window.addEventListener('resize', paint);
  window.matchMedia('(prefers-color-scheme: dark)').addEventListener('change', () => st && (columns(st), paint()));
}

wire();
$('open-folder').hidden = !takesFolder($<HTMLInputElement>('folder'), window.matchMedia('(hover: none) and (pointer: coarse)').matches);
texts();
