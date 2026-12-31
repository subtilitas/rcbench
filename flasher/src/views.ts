// One render function per step of the wizard: Task, Board, Prepare,
// Connect, Check, Write, Done. Each returns the HTML of the step's section;
// main.ts puts it in place and wires the buttons by id and data attributes.
// The parts of Advanced mode come from advanced.ts through `st.adv`, which
// the page loads before it turns Advanced on. The everyday text of the panel
// and the IOmcu in simple mode comes from plain.ts, which folds the technical
// text of this file below it.

import { boardById, chipLabel, linkOf } from './boards.ts';
import type { Board } from './boards.ts';
import { hasKey, nextKey } from './i18n.ts';
import type { Key } from './i18n.ts';
import { hex } from './partitions.ts';
import type { PlanVerdict } from './partitions.ts';
import { boardHasRelease, espPlan, phaseName, phasesOf, progressView } from './actions.ts';
import { boardSub, fold, isPlain, plainNote, plainTitle, renderConnectPlain, renderIntro, renderKeepPlain, renderNextPlain, renderReady, renderSigPlain, tp } from './plain.ts';
import { board, esc, fmtBytes, hasSerial, hasUsb, st, tr } from './state.ts';
import type { Note } from './state.ts';
import type { AdvKey } from './i18n_adv.ts';
import { boardUsable, boardsFor, tasksFor, tileState } from './tasks.ts';
import type { TaskId } from './tasks.ts';
import { checkGate, sigStateOf, stepNumber } from './wizard.ts';
import type { Gate, Step } from './wizard.ts';

const NOTICE_URL = 'https://github.com/subtilitas/rcbench/blob/main/NOTICE';
const LINKS = { serial: hasSerial, usb: hasUsb };
const API = { serial: 'Web Serial', picoboot: 'WebUSB' } as const;

const btn = (id: string, key: Key, on: boolean, cls = 'act', vars?: Record<string, string>): string =>
  `<button type="button" class="${cls}" id="${id}"${on ? '' : ' disabled'}>${esc(tr(key, vars))}</button>`;

/** The markup of a note with the element id `id`, its technical text folded; empty for no note. */
export function renderNote(n: Note | null, id: string): string {
  if (!n) return '';
  return `<div class="note ${n.kind}" id="${id}" role="${n.kind === 'bad' ? 'alert' : 'status'}"><p>${esc(n.text)}</p>`
    + `${n.hint ? `<p>${esc(n.hint)}</p>` : ''}${n.tech ? fold(`${id}-tech`, `<p>${esc(n.tech)}</p>`) : ''}</div>`;
}

const boardName = (b: Board): string => tr(`b_${b.id}` as Key);

/** An Advanced string; Advanced is on only once its code is in (`st.adv`). */
const ta = (key: AdvKey, vars?: Record<string, string | number>): string => st.adv?.ta(key, vars) ?? '';
const advanced = (): boolean => st.wiz.advanced && !!st.adv;

const TITLE: Record<Step, Key> = {
  task: 'sTask', board: 'sBoard', prepare: 'sPrepare', connect: 'sConnect', check: 'sCheck', write: 'sWrite', done: 'sDone',
};

/** The heading of the current step: "Step n of m: <title>", the bare title on Task. */
export function stepTitle(): string {
  const w = st.wiz;
  if (w.step === 'task') return tr('sTask');
  const { n, m } = stepNumber(w);
  return tr('stepOf', { n, m, title: plainTitle() ?? tr(TITLE[w.step]) });
}

/** BACK and CANCEL, inert while a connect or a write runs. */
function bar(): string {
  const on = !st.busy;
  return `<div class="bar">${btn('back', 'back', on)}${btn('cancel', 'cancel', on)}</div>`;
}

// ---- Task ----

const TASK_CHIP: Record<TaskId, string> = {
  panel: 'ESP32-P4', iomcu: 'RP2350', wireless: 'ESP32-S3/-C6', c6: 'ESP32-C6', file: '',
};

function renderTask(): string {
  const none = !hasSerial && !hasUsb;
  const tiles = tasksFor(st.wiz.advanced).map((x) => {
    const s = tileState(x.id, st.wiz.advanced, LINKS);
    const why = none ? '' : s.usable ? '' : tr('unsupported', { api: s.missing.map((l) => API[l]).join(', ') });
    const sub = hasKey(`tsub_${x.id}`) ? tr(`tsub_${x.id}` as Key) : '';
    return `<button type="button" class="tile" data-task="${x.id}"${s.usable && !none ? '' : ' disabled'}>`
      + `<span><b>${esc(tr(`task_${x.id}` as Key))}</b>${sub ? `<small>${esc(sub)}</small>` : ''}`
      + `${why ? `<small class="why">${esc(why)}</small>` : ''}</span><span class="chip">${TASK_CHIP[x.id]}</span></button>`;
  }).join('');
  return `${renderIntro()}<div class="tiles" id="tiles">${tiles}</div><p class="muted small">${esc(tr('tasksNote'))}</p>`
    + `<label class="opt"><input type="checkbox" id="adv"${st.wiz.advanced ? ' checked' : ''}${none ? ' disabled' : ''}>`
    + `<span>${esc(tr('advSwitch'))}</span></label>`;
}

// ---- Board ----

function renderBoard(): string {
  const task = st.wiz.task;
  if (!task) return '';
  // Advanced writes a local file to a board no release carries; simple mode greys it.
  const adv = advanced();
  const tiles = boardsFor(task, st.wiz.advanced).map((b) => {
    const why = !boardUsable(b, LINKS) ? tr('unsupported', { api: API[linkOf(b.chip)] })
      : !boardHasRelease(b.id) && !adv ? (isPlain(b) ? tp('noneYet') : tr('noRelease')) : '';
    const own = boardSub(b);
    const sub = why ? '' : own.sub ? own.sub : b.planned ? ta('planned') : adv && !boardHasRelease(b.id) ? ta('noReleaseFile') : '';
    return `<button type="button" class="tile" data-board="${b.id}"${why ? ' disabled' : ''}>`
      + `<span><b>${esc(boardName(b))}</b>${own.badge}${why ? `<small class="why">${esc(why)}</small>` : ''}`
      + `${sub ? `<small>${esc(sub)}</small>` : ''}</span>`
      + `<span class="chip">${chipLabel(b.chip)}</span></button>`;
  }).join('');
  return `<div class="tiles" id="boards">${tiles}</div>${bar()}`;
}

// ---- Prepare (C6 radio) ----

// Header H4 with the adapter's wires and IO9 tied to GND. The order of the
// pins is not recorded: the drawing names the signals, the board's
// silkscreen gives the order.
const H4_SVG = '<svg class="h4" viewBox="0 0 220 96" role="img" aria-hidden="true">'
  + '<rect x="4" y="4" width="92" height="88" rx="4" fill="none" stroke="currentColor" stroke-width="2"/>'
  + '<text x="50" y="18" font-size="10" text-anchor="middle" fill="currentColor">H4</text>'
  + ['TXD0', 'RXD0', 'GND', 'IO9'].map((s, i) => `<circle cx="84" cy="${32 + i * 17}" r="4" fill="currentColor"/>`
    + `<text x="74" y="${36 + i * 17}" font-size="10" text-anchor="end" fill="currentColor">${s}</text>`).join('')
  + '<rect x="150" y="20" width="66" height="60" rx="4" fill="none" stroke="currentColor" stroke-width="2"/>'
  + ['RX', 'TX', 'GND'].map((s, i) => `<text x="190" y="${36 + i * 17}" font-size="10" fill="currentColor">${s}</text>`
    + `<path d="M88 ${32 + i * 17}H150" stroke="currentColor" stroke-width="2"/>`).join('')
  + '<path d="M84 83h20V66H88" fill="none" stroke="currentColor" stroke-width="2" stroke-dasharray="3 2"/>'
  + '</svg>';

function renderPrepare(): string {
  const steps = (['c6_1', 'c6_2', 'c6_3'] as const).map((k) => `<li>${esc(tr(k))}</li>`).join('');
  return `<ol class="prep" id="prepare">${steps}</ol><div class="manual">${H4_SVG}<p class="small">${esc(tr('c6Pins'))}</p></div>`
    + `${btn('next', 'next', true, 'act primary')}${bar()}`;
}

// ---- Connect ----

// A board with its cable (1), its BOOT button (2) and its RESET button (3), numbered in the order of use.
const BOOT_SVG = '<svg class="boot" viewBox="0 0 120 56" role="img" aria-hidden="true">'
  + '<rect x="2" y="8" width="84" height="40" rx="4" fill="none" stroke="currentColor" stroke-width="2"/>'
  + '<rect x="86" y="20" width="14" height="16" fill="none" stroke="currentColor" stroke-width="2"/>'
  + '<path d="M100 28h18" stroke="currentColor" stroke-width="3"/>'
  + '<g font-size="9" text-anchor="middle" fill="currentColor"><text x="110" y="23">1</text>'
  + '<circle cx="24" cy="28" r="6"/><text x="24" y="19">2</text><text x="24" y="44">BOOT</text>'
  + '<circle cx="62" cy="28" r="6"/><text x="62" y="19">3</text><text x="62" y="44">RESET</text></g>'
  + '</svg>';

const connectBtn = (b: Board): string => (linkOf(b.chip) === 'serial'
  ? btn('connect-esp', 'connectEsp', !st.busy, 'act primary') : btn('connect-pico', 'connectPico', !st.busy, 'act primary'));

const otherBoard = (): string => (st.chipRefused ? btn('other-board', 'chooseOther', !st.busy) : '');

/** The restart of a running IOmcu into BOOTSEL, and the way with BOOT and RESET. */
function bootselPart(): string {
  return `<p class="muted">${esc(tr('bootselHint'))}</p>${btn('bootsel', 'bootselBtn', !st.busy && hasSerial)}`
    + `${renderNote(st.bootselNote, 'bootsel-note')}<div class="manual">${BOOT_SVG}<p>${esc(tr('bootselManual'))}</p></div>`;
}

/** The technical text of Connect that the short path folds. */
function connectTech(b: Board): string {
  const line = `cn_${b.id}`;
  return linkOf(b.chip) === 'serial'
    ? `${hasKey(line) ? `<p>${esc(tr(line))}</p>` : ''}<p>${esc(tr('connectEspHint'))}</p><p>${esc(tr('try_connect_serial'))}</p>`
    : `${bootselPart()}<p>${esc(tr('try_connect_pico'))}</p>`;
}

function renderConnect(b: Board): string {
  const on = !st.busy;
  let html = '';
  if (st.conn) {
    html += `<p class="note ok" id="conn-state" role="status">${esc(isPlain(b) ? tp('connected') : tr('connected', { x: st.connLabel }))}</p>`;
    html += btn('next', 'next', on, 'act primary') + btn('disconnect', 'disconnect', on);
    return html + bar();
  }
  if (isPlain(b)) return renderConnectPlain(b, connectBtn(b), renderNote(st.connNote, 'conn-note') + otherBoard(), connectTech(b)) + bar();
  const line = `cn_${b.id}`;
  if (hasKey(line)) html += `<p id="conn-lines">${esc(tr(line))}</p>`;
  if (linkOf(b.chip) === 'serial') {
    if (b.id !== 'c6') html += `<p class="muted">${esc(tr('connectEspHint'))}</p>`;
  } else html += bootselPart();
  html += connectBtn(b) + renderNote(st.connNote, 'conn-note') + otherBoard();
  return html + bar();
}

// ---- Check ----

function releaseLabel(tag: string): string {
  const r = st.releases?.find((x) => x.tag === tag);
  return r ? `${r.tag}, ${tr(r.kind)}, ${r.published.slice(0, 10)}` : tag;
}

/**
 * "Keep settings": in simple mode always on, shown as the list of what stays
 * on the board; in Advanced the checkbox first, and off writes the whole
 * image (the plan names no table then).
 */
function renderKeep(v: PlanVerdict): string {
  const adv = advanced();
  const box = adv ? st.adv!.keepBox() : '';
  if (!v.ok) {
    return `${box}<div class="note bad" id="keep-note" role="alert"><p>${esc(tr(`keep_${v.reason}` as Key, { x: v.detail }))}</p>`
      + `<p>${esc(adv ? ta('keepRefused') : tr('keepRefused'))}</p></div>`;
  }
  const { plan } = v;
  if (plan.table === null) return `${box}<p class="note warn" id="keep-note">${esc(ta('keepOff'))}</p>`;
  const table = hex(plan.table);
  if (!plan.kept.length) return `${box}<p class="note info" id="keep-note">${esc(tr('keepNone', { x: table }))}</p>`;
  const items = plan.kept.map((k) => `<li>${esc(tr('keepItem', { name: k.name, sub: k.subtype, offset: hex(k.offset), n: fmtBytes(k.size) }))}</li>`).join('');
  return `${box}<div class="note info" id="keep-note"><p>${esc(tr('keepList', { x: table }))}</p>`
    + `<ul id="keep-list">${items}</ul><p>${esc(tr('keepOta'))}</p></div>`;
}

/** The technical text of a "Keep settings" that refuses the image or keeps nothing, as markup. */
const keepText = (v: PlanVerdict): string => (v.ok
  ? `<p>${esc(tr('keepNone', { x: v.plan.table === null ? '' : hex(v.plan.table) }))}</p>`
  : `<p>${esc(tr(`keep_${v.reason}` as Key, { x: v.detail }))}</p><p>${esc(tr('keepRefused'))}</p>`);

/** The gate of WRITE from the page's state. */
export function gate(): Gate {
  const plan = espPlan();
  const rel = st.source === 'release';
  const shown = st.image?.sig.state;
  return checkGate({
    advanced: advanced(),
    conn: !!st.conn,
    busy: st.busy,
    releasesFailed: rel && !!st.releasesError,
    loading: st.loading || (rel && st.releases === null && !st.releasesError),
    imageOk: !!st.image,
    keepRefused: !!plan && !plan.ok,
    sig: st.image ? sigStateOf(st.source, !!st.localSig, shown === 'unchecked' || shown === undefined ? null : shown) : null,
  });
}

const HINT: Record<string, [string, Key]> = { 'advanced-file': ['hint-file', 'hintFile'], 'advanced-erase': ['hint-erase', 'hintErase'] };

/** The signature of the image in hand: a row when signed, else a note; a mismatch is red. */
function renderSig(img: NonNullable<typeof st.image>): string {
  const state = img.sig.state;
  if (state === 'signed') return '';
  const bad = state === 'mismatch';
  const text = state === 'pending' ? ta('sigChecking', { file: img.sig.file })
    : state === 'unchecked' ? ta('sigLocal')
    : bad ? (advanced() ? ta('sigMismatch', { file: img.sig.file }) : tr('sigMismatch', { file: img.sig.file }))
      : tr('sigNone', { file: img.sig.file });
  if (isPlain()) return renderSigPlain(state, text);
  return `<div class="note ${bad ? 'bad' : 'info'}" id="sig-state" data-state="${state}" role="${bad ? 'alert' : 'status'}">`
    + `<p>${esc(text)}</p></div>`;
}

function renderCheck(b: Board): string {
  const img = st.image;
  const rows: [Key, string, string?][] = [['rowBoard', boardName(b)], ['rowConn', st.connLabel || '—']];
  if (img) {
    if (img.tag) rows.push(['imgTag', releaseLabel(img.tag)]);
    rows.push(
      ['imgFile', img.name],
      ['imgSize', `${tr('bytes', { n: fmtBytes(img.bytes.length) })} (${(img.bytes.length / 1048576).toFixed(2)}MB)`],
      ['imgSha', img.sha256, 'mono'],
      ['imgCheck', img.entry ? tr('imgOk') : ta('imgLocal')],
    );
    for (const e of img.erase) rows.push(['imgErase', tr('imgEraseB', { x: `0x${e.offset.toString(16)}+0x${e.size.toString(16)}` })]);
  }
  const plain = isPlain(b);
  const plan = espPlan();
  const g = gate();
  let html = advanced() ? st.adv!.renderSource(b) : '';
  // The short path folds the rows, the hints and what WRITE does; the notes that hold WRITE stay outside.
  let tech = `<dl class="img" id="image">${rows.map(([k, v, cls]) => `<dt>${esc(tr(k))}</dt><dd${cls ? ` class="${cls}"` : ''}>${esc(v)}</dd>`).join('')}`;
  if (img?.sig.state === 'signed') {
    tech += `<dt>${esc(tr('rowSig'))}</dt><dd id="sig-state" data-state="signed">${esc(tr('sigSigned', { file: img.sig.file }))}</dd>`;
  }
  if (st.inst) tech += st.inst.row();
  tech += '</dl>';
  if (plain) { if (img && plan?.ok && plan.plan.kept.length) tech += renderKeep(plan); } else html += tech;
  if (st.inst) html += st.inst.note(b);
  if (img) html += renderSig(img);
  if (img && b.chip === 'rp2350' && img.format === 'bin') html += `<p class="note info" id="bin-warn">${esc(ta('binWarn'))}</p>`;
  if (plan) html += plain ? renderKeepPlain(plan, keepText(plan)) : renderKeep(plan);
  const rel = st.source === 'release';
  if (st.releasesError && rel) html += renderNote(plainNote({ kind: 'bad', text: tr('noReleases', { x: st.releasesError }) }, 'badList'), 'releases-note');
  else if (!img && !st.imageNote && (rel || st.loading)) html += `<p class="muted" id="image-wait">${esc(plain ? tp('loading') : tr('loading'))}</p>`;
  html += renderNote(st.imageNote, 'image-note');
  if (st.imageNote?.retry && rel) html += btn('retry', 'retry', !st.loading);
  let hints = '';
  for (const n of g.notes) {
    const h = HINT[n];
    if (h) hints += `<p class="note info" id="${h[0]}">${esc(tr(h[1]))}</p>`;
  }
  hints += `<p class="muted">${esc(tr('writeHint'))}</p>`;
  if (!plain) html += hints;
  else if (g.write && img) html += renderReady(b, img, plan);
  html += `<button type="button" class="act primary" id="write" data-block="${g.block ?? ''}"${g.write ? '' : ' disabled'}>${esc(tr('write'))}</button>`;
  if (plain) html += fold('check-tech', tech + hints);
  return html + bar();
}

// ---- Write ----

function renderWrite(): string {
  const p = st.progress;
  const phases = phasesOf(st.conn?.kind === 'pico' || board()?.chip === 'rp2350' ? 'pico' : 'esp');
  const at = p ? phases.indexOf(p.step) : -1;
  const failed = st.outcome === 'failed';
  const failAt = failed && st.failedStep && phases.includes(st.failedStep) ? phases.indexOf(st.failedStep) : at;
  const stateOf = (i: number): string => {
    if (failed) return i < failAt ? 'done' : i === failAt ? 'failed' : 'todo';
    if (!st.writing) return 'done';
    return i < at ? 'done' : i === at ? 'now' : 'todo';
  };
  const items = phases.map((ph, i) => {
    const state = stateOf(i);
    return `<li data-state="${state}">${esc(phaseName(ph))}</li>`;
  }).join('');
  const view = progressView();
  const plain = isPlain();
  let html = failed && plain ? '' : `<p>${esc(plain ? tp('writing') : tr('writeKeep'))}</p>`;
  html += `<ol class="phases" id="phases">${items}</ol>`;
  html += `<div class="prog" id="prog-wrap"${st.writing ? '' : ' hidden'}><progress id="prog" max="100" value="${view.pct}"></progress>`
    + `${plain ? `<p id="prog-short" aria-live="polite">${esc(view.short)}</p>${fold('prog-tech', `<p id="prog-text">${esc(view.text)}</p>`)}`
      : `<p id="prog-text" aria-live="polite">${esc(view.text)}</p>`}</div>`;
  html += renderNote(st.result, 'result');
  if (failed) html += btn('connect-again', 'connectAgain', !st.busy, 'act primary');
  return html + bar();
}

// ---- Done ----

function nextNote(b: Board, text: string): string {
  const kept = st.keptNvs ? 'nvs' : 'none';
  return isPlain(b) ? `<div class="note info" id="next" data-kept="${kept}">${renderNextPlain(b, text)}</div>`
    : `<p class="note info" id="next" data-kept="${kept}">${esc(text)}</p>`;
}

function renderDone(b: Board): string {
  const next = nextKey(b.id, st.keptNvs);
  const toIomcu = isPlain(b) && b.id === 'panel' && hasUsb;
  return renderNote(st.result, 'result')
    + (next ? nextNote(b, tr(next)) : '')
    // After the panel the IOmcu is next: its task is one press away while the browser can write it.
    + (toIomcu ? `<button type="button" class="act primary" id="next-task" data-task="iomcu">${esc(tr('task_iomcu'))}</button>` : '')
    + `<div class="bar">${btn('again', 'writeAnother', true, 'act', { board: boardName(b) })}${btn('over', 'startOver', true, isPlain(b) ? 'act' : 'act primary')}</div>`;
}

/** The body of the current step. */
export function renderStep(): string {
  const w = st.wiz;
  const b = w.board ? boardById(w.board) : undefined;
  switch (w.step) {
    case 'task': return renderTask();
    case 'board': return renderBoard();
    case 'prepare': return renderPrepare();
    case 'connect': return b ? renderConnect(b) : '';
    case 'check': return b ? renderCheck(b) : '';
    case 'write': return renderWrite();
    case 'done': return b ? renderDone(b) : '';
  }
}

/**
 * The markup of the footer: the notes on development and data, and the links to the configurator,
 * the licences and the trademark notice.
 */
export function renderFooter(): string {
  return `<p>${esc(tr('footDev'))}</p><p>${esc(tr('footNoData'))}</p>`
    + `<p><a id="cfglink" href="../">${esc(tr('footConfigurator'))}</a> · `
    + `<a id="liclink" href="licenses.txt">${esc(tr('footLicences'))}</a></p>`
    + `<p>${esc(tr('footNames'))} <a id="noticelink" href="${NOTICE_URL}" rel="noopener noreferrer">${esc(tr('footNotice'))}</a></p>`;
}
