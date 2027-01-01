// A plane's batch on the page: which plane and which batch, the headline, the
// pairs left against right, and a card for every servo with its figures and
// its run.  The rules are the panel's (plane/sum.ts); the page reads and
// changes nothing.

import css from './plane.css?inline';
import { BATCH_FORMAT, BATCH_MAX, CHECKS, PLANE_FORMAT, PLANE_MAX, POSITIONS, REST_MA, WHY } from '../gen/plane_tables.ts';
import type { Lang } from '../i18n.ts';
import { byteString, shown } from '../reader/bytes.ts';
import { readRun } from '../runs.ts';
import { type Batch, type Row, readBatch, thenOf } from '../plane/batchfile.ts';
import { type Found, baseName, planesIn, runFiles, standing } from '../plane/folder.ts';
import type { Picked } from '../plane/picked.ts';
import type { Result } from '../plane/lines.ts';
import { type Plane, type Place, readPlane } from '../plane/planefile.ts';
import { type Shape, list, nameOf, pairName, sideways } from '../plane/shape.ts';
import { type Side, type Sum, type SumRow, type Why, counts, sumOf } from '../plane/sum.ts';
import { type WordKey, p, pick, w } from './plane_texts.ts';

/** What is on the page: the files, which plane and batch are chosen, and what was read of them. */
interface View {
  files: Picked[]; folder: boolean; planes: Found[]; plane: number; batch: number;
  now: Result<Plane> | null; read: Result<Batch> | null; runs: Map<number, Picked>;
}

// The styles come with this code: as a file of their own the first load would carry the loader for it.
document.head.append(el('style', '', css));

let view: View | null = null;
/** The newest choice; an earlier one's files come too late. */
let turn = 0;

const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;

/** An element with a class and its children, texts or elements. */
function el(tag: string, cls: string, ...kids: (string | Node)[]): HTMLElement {
  const e = document.createElement(tag);
  if (cls !== '') e.className = cls;
  e.append(...kids);
  return e;
}

/** Says that a file could not be read: the card is out, or the file is gone. */
const unread = (): void => { $('plane').dispatchEvent(new Event('unread')); };

const textOf = async (f: Picked): Promise<string> => byteString(new Uint8Array(await (await f.get()).arrayBuffer()));

/** Reads one of a plane's files; one longer than the panel writes is refused by its size, before its bytes. */
async function readFile<T>(f: Picked, most: number, read: (text: string) => Result<T>): Promise<Result<T>> {
  return (await f.get()).size > most ? { ok: false, err: 'OVERSIZED', line: 0, format: 0 } : read(await textOf(f));
}

/* ------------------------------------------------------------ the words */

/** Degrees, us, ms or mA of a figure (fig_text()). */
function figText(run: string, f: number, v: number | null): string {
  if (v === null) return '-';
  if (run === 'rudder_auto') return `${(v / 10).toFixed(1)}°`;
  return `${v}${run === 'limit_run' ? 'us' : f === 0 ? 'ms' : 'mA'}`;
}

/** A figure's name (fig_name()). */
function figName(lang: Lang, run: string, f: number, side: boolean): string {
  const keys: WordKey[] = run === 'test' ? ['time', 'hold', 'peak'] : side ? ['left', 'right'] : ['up', 'down'];
  return w(lang, keys[f]!);
}

/** A result in a word, and the class of its colour (side_word()). */
function stateOf(lang: Lang, s: { mark: string; state: string }): [string, string] {
  const marks: Record<string, WordKey> = { NO_SERVO: 'noServo', OTHER_SERVO: 'otherServo', OLD_GOALS: 'oldAngles' };
  if (s.mark !== '') return [w(lang, marks[s.mark]!), 'faint'];
  const states: Record<string, [WordKey, string]> = {
    passed: ['passed', 'ok'], free: ['freeEnd', 'ok'], binds: ['binds', 'warn'], failed: ['failed', 'bad'], skipped: ['skipped', 'faint'],
    open: ['open', 'warn'],
  };
  const [key, cls] = states[s.state]!;
  return [w(lang, key), cls];
}

const SHORT: Partial<Record<Why, WordKey>> = { AXIS: 'noAxis', ABOUT: 'noAbout', WAY: 'noWay', SUPPLY: 'noSupply' };
const LONG: Partial<Record<Why, WordKey>> = { AXIS: 'xAxis', ABOUT: 'xAbout', WAY: 'xWay', SUPPLY: 'xSupply', REST: 'xRest', ALONE: 'xAlone' };

/** Why a figure has no difference, in a word (diff_word()); '' for nothing to say. */
function whyShort(lang: Lang, r: SumRow, why: Why): string {
  const sides = [r.left, r.right];
  if (why === 'REST') return w(lang, sides.some((s) => s?.amps === 'BUSY') ? 'highRest' : 'noRest');
  if (why === 'ALONE') {
    return sides.some((s) => s?.mark === 'OLD_GOALS') ? w(lang, 'oldAngles') : sides.some((s) => s?.mark === 'OTHER_SERVO') ? w(lang, 'otherServo') : '';
  }
  const key = SHORT[why];
  return key === undefined ? '' : w(lang, key);
}

/** The run's name as the panel writes it. */
const runName = (lang: Lang, b: Batch): string => (b.run === 'limit_run' ? `LIMIT RUN, ${w(lang, b.writes ? 'searchProg' : 'search')}`
  : w(lang, b.run as WordKey));

/** A position's name: a person's own while its servo is the same, else the panel's. */
function placeName(lang: Lang, shape: Shape, k: number, servo: string, now: Plane | null): string {
  const own = now?.places.get(k);
  return own !== undefined && own.name !== '' && own.servo === servo ? shown(own.name) : pick(lang, nameOf(shape, k));
}

/** What was checked and how it stands, never more than the batch's own run (head_text()). */
function headline(lang: Lang, b: Batch, s: Sum): [string, string] {
  const search = b.run === 'limit_run' && !b.writes;
  const good = s.count[search ? 'free' : 'passed'] ?? 0;
  const name = b.run === 'limit_run' ? 'LIMIT RUN' : runName(lang, b);
  if (s.total > 0 && good === s.total) return [w(lang, search ? 'allFree' : 'allOk', name, good), s.changed ? 'warn' : 'ok'];
  const rest: [string, WordKey][] = [['failed', 'nFailed'], ['binds', 'nBind'], ['open', 'nOpen'], ['skipped', 'nSkipped']];
  const parts = rest.filter(([k]) => (s.count[k] ?? 0) > 0).map(([k, key]) => w(lang, key, s.count[k]!));
  return [[w(lang, search ? 'someFree' : 'someOk', name, good, s.total), ...parts].join(', '), (s.count.failed ?? 0) > 0 ? 'bad' : 'warn'];
}

/* ------------------------------------------------------------- the table */

/** One side's figures, a line each, under its result. */
function sideCell(lang: Lang, run: string, e: Side | null): HTMLElement {
  const td = el('td', '');
  if (e === null) return td;
  const [word, cls] = stateOf(lang, e);
  td.append(el('span', `state ${cls}`, word));
  if (e.figs.every((f) => f.v === null)) return td;
  if (!counts(e)) td.classList.add('old');
  if (e.byPulse) {
    td.append(el('div', 'fig', `${e.figs[0]!.v}-${e.figs[1]!.v}us`));
    return td;
  }
  e.figs.forEach((f, k) => {
    const all = run === 'test' && k > 0 && (e.amps === 'RAIL' || e.amps === 'BUSY');
    const line = el('div', `fig${f.out && counts(e) ? ' out' : all ? ' old' : ''}`, el('span', 'fn', figName(lang, run, k, sideways(e.at))),
      figText(run, k, f.v));
    if (f.out && counts(e)) line.append(el('span', 'note-out', p(lang, 'outOf')));
    td.append(line);
  });
  return td;
}

/** The differences of a pair, a line each; one word for all from the first that has none. */
function diffCell(lang: Lang, s: Sum, r: SumRow): HTMLElement {
  const td = el('td', '');
  for (const [k, d] of r.diffs.entries()) {
    if (d.why !== '') {
      const why = whyShort(lang, r, d.why);
      td.append(el('div', why === '' ? 'fig' : '', why === '' ? '-' : why));
      if (why !== '') break;
      continue;
    }
    td.append(el('div', 'fig', el('span', 'fn', figName(lang, s.run, k, sideways(r.left.at))), figText(s.run, k, d.v)));
  }
  return td;
}

/** The pairs and the single servos. */
function table(lang: Lang, b: Batch, shape: Shape, s: Sum, now: Plane | null): HTMLElement {
  const head = el('tr', '', ...[p(lang, 'surface'), w(lang, 'left'), w(lang, 'right'), w(lang, 'diff')].map((x) => el('th', '', x)));
  const rows = s.rows.map((r) => {
    const two = r.right !== null;
    const name = two ? pick(lang, pairName(shape, r.left.at)) : placeName(lang, shape, r.left.at, r.left.row?.servo ?? '', now);
    const first = sideCell(lang, b.run, r.left);
    if (!two) first.setAttribute('colspan', '3');
    const th = el('th', '', name);
    th.setAttribute('scope', 'row');
    return el('tr', '', th, first, ...(two ? [sideCell(lang, b.run, r.right), diffCell(lang, s, r)] : []));
  });
  // Each reason once, with the pairs it holds for.
  const whys = new Map<string, string[]>();
  for (const r of s.rows) {
    const why = r.right !== null ? r.diffs.find((d) => whyShort(lang, r, d.why) !== '')?.why : undefined;
    if (why === undefined) continue;
    const text = w(lang, LONG[why]!, REST_MA);
    whys.set(text, [...(whys.get(text) ?? []), pick(lang, pairName(shape, r.left.at))]);
  }
  return el('div', '', el('div', 'figwrap', el('table', 'sum', el('caption', '', p(lang, 'summaryCap')), el('thead', '', head), el('tbody', '', ...rows))),
    ...[...whys].map(([x, names]) => el('p', 'small', `${names.join(', ')}: ${x}`)), ...(b.run === 'rudder_auto' ? [el('p', 'small muted', p(lang, 'verdict'))] : []));
}

/* ------------------------------------------------------------- the cards */

/** A line of a card: what it is, and its figure. */
const line = (dl: HTMLElement, label: string, value: string, cls = ''): void => {
  dl.append(el('dt', '', label), el('dd', cls, value));
};

/** RUDDER AUTO's throws with what was asked, and what they are about (put_throws()). */
function putThrows(lang: Lang, dl: HTMLElement, e: Side, r: Row): void {
  if (r.throws === null) return;
  e.figs.forEach((f, k) => {
    const v = figText('rudder_auto', k, f.v);
    const g = r.goals;
    line(dl, figName(lang, 'rudder_auto', k, sideways(e.at)), g === null ? v : w(lang, 'asked', v, (k === 0 ? g.up : g.down) / 10, g.tol / 10),
      f.out ? 'out' : '');
  });
  line(dl, w(lang, 'about'), r.about === 'LINE' ? w(lang, 'line', Math.abs(r.line) / 10) : w(lang, r.about === 'AXIS' ? 'axis' : 'unknown'));
}

/** The share of the servo's travel the goals use, and the levers (put_linkage()). */
function putLinkage(lang: Lang, dl: HTMLElement, r: Row): void {
  if (r.used === null) return;
  const used = Math.max(...r.used);
  const word: WordKey = used > 100 ? 'travelShort' : used < 80 ? 'travelLittle' : 'travelGood';
  line(dl, w(lang, 'travelUsed'), `${used}% ${w(lang, word)}`, word === 'travelGood' ? 'ok' : 'warn');
  const x = (v: number): string => `${(v / 10).toFixed(1)}x`;
  const [shorter, longer] = used < 80 ? ['shorter', 'longer'] as const : ['longer', 'shorter'] as const;
  const arm = r.arm > 0 ? w(lang, 'arm', x(r.arm), w(lang, shorter)) : '';
  const horn = r.horn > 0 ? w(lang, 'horn', x(r.horn), w(lang, longer)) : '';
  const text = arm !== '' && horn !== '' ? `${arm}; ${w(lang, 'orLever', horn)}` : arm + horn;
  if (text !== '') line(dl, w(lang, 'changeLever'), text);
}

/** The ends a run found (put_ends()). */
function putEnds(lang: Lang, dl: HTMLElement, k: number, r: Row): void {
  if (r.ends === null) return;
  const us = (v: number): string => (v === 0 ? '-' : `${v}us`);
  line(dl, w(lang, 'ends'), `${r.ends[0]}us / ${r.ends[1]}us`);
  if (r.bindUs[0] !== 0 || r.bindUs[1] !== 0) line(dl, w(lang, 'bindsAt'), `${us(r.bindUs[0])} / ${us(r.bindUs[1])}`, 'warn');
  if (r.way !== '') line(dl, '1000us', figName(lang, 'limit_run', r.way === 'up' ? 0 : 1, sideways(k)));
  if (r.free[0] !== 0 || r.free[1] !== 0) line(dl, w(lang, 'free'), `${r.free[0]}mA / ${r.free[1]}mA`);
}

/** AUTOMATIC TEST's figures, each current by what it is (put_test()). */
function putTest(lang: Lang, dl: HTMLElement, e: Side, r: Row): void {
  const of: WordKey = e.amps === 'PORT' ? 'ofPort' : e.amps === 'ABOVE' ? 'ofAbove' : 'ofRail';
  e.figs.forEach((f, k) => {
    if (f.v !== null) line(dl, figName(lang, 'test', k, false), k === 0 ? figText('test', k, f.v) : w(lang, of, figText('test', k, f.v)));
  });
  if (r.supply !== 0) line(dl, w(lang, 'supply'), `${(r.supply / 10).toFixed(1)}V`);
}

/** A servo with all of its figures and its run. */
function card(lang: Lang, v: View, b: Batch, shape: Shape, e: Side, now: Plane | null, open: (run: Picked) => void): HTMLElement {
  const r = e.row!;
  const [word, cls] = stateOf(lang, e);
  const box = el('article', 'servo', el('h4', '', placeName(lang, shape, e.at, r.servo, now)), el('span', `state ${cls}`, word),
    el('p', 'mono spaced', `${r.servo}  ${r.port}`));
  const why = WHY[r.code];
  if (why !== undefined) box.append(el('p', '', `${pick(lang, why[0])}. ${pick(lang, CHECKS[why[1]]!)}`));
  const dl = el('dl', '');
  if (b.run === 'rudder_auto') {
    putThrows(lang, dl, e, r);
    putLinkage(lang, dl, r);
  }
  if (b.run === 'test') putTest(lang, dl, e, r);
  else putEnds(lang, dl, e.at, r);
  if (r.noAngles) line(dl, w(lang, 'angle'), w(lang, 'noAngles'), 'warn');
  if (r.idle !== null) line(dl, w(lang, 'rest'), w(lang, 'restAll', r.idle), r.idle > REST_MA ? 'warn' : '');
  if (r.restore[0] !== 0 || r.restore[1] !== 0) line(dl, w(lang, 'before'), `${r.restore[0]} / ${r.restore[1]}`, 'warn');
  box.append(dl);
  const run = v.runs.get(e.at);
  if (run !== undefined) {
    const button = el('button', 'act', `${w(lang, 'openRun')}: ${r.run}`) as HTMLButtonElement;
    button.type = 'button';
    button.addEventListener('click', () => open(run));
    box.append(button);
  } else if (r.run !== '') {
    box.append(el('p', 'small muted', p(lang, 'noRun', { run: r.run })));
  }
  return box;
}

/** A position of plane.csv without a batch: its servo, its port, the angles asked. */
function placeCard(lang: Lang, plane: Plane, k: number, at: Place): HTMLElement {
  const [word, cls] = stateOf(lang, { mark: at.servo === '' ? 'NO_SERVO' : '', state: at.state });
  const box = el('article', 'servo', el('h4', '', placeName(lang, plane.shape, k, at.servo, plane)), el('span', `state ${cls}`, word),
    el('p', 'mono spaced', `${at.servo}  ${at.port}`));
  const g = plane.goals.get(POSITIONS[k]!.group);
  if (g !== undefined) {
    const side = sideways(k);
    const deg = (v: number): string => `${(v / 10).toFixed(1)}°`;
    const dl = el('dl', '');
    line(dl, p(lang, 'asked'), `${figName(lang, 'rudder_auto', 0, side)} ${deg(g.up)}, ${figName(lang, 'rudder_auto', 1, side)} ${deg(g.down)}, `
      + p(lang, 'tol', { t: deg(g.tol) }));
    box.append(dl);
  }
  return box;
}

/* -------------------------------------------------------------- the page */

const note = (cls: string, text: string): HTMLElement => el('div', `note ${cls}`, text);

/** Why a file is not shown. */
function refusal(lang: Lang, r: Extract<Result<unknown>, { ok: false }>, name: string, max: number): string {
  if (r.err === 'NEWER') return p(lang, 'newer', { name, n: r.format, max });
  const why = w(lang, r.err as WordKey);
  return p(lang, 'refused', { name, why: r.line > 0 ? w(lang, 'atLine', r.line, why) : why });
}

/** The two lists, plane and batch; a list with one entry is a line of text. */
function choices(lang: Lang, v: View): HTMLElement {
  const pickOne = (label: string, names: string[], at: number, change: (k: number) => void): HTMLElement => {
    const select = el('select', '') as HTMLSelectElement;
    names.forEach((n, k) => select.append(new Option(n, String(k), false, k === at)));
    select.addEventListener('change', () => change(Number(select.value)));
    return el('label', 'choice', label, select);
  };
  const found = v.planes[v.plane]!;
  const bar = el('div', 'bar');
  if (v.planes.length > 1) bar.append(pickOne(p(lang, 'plane'), v.planes.map((x) => x.name), v.plane, (k) => { choose(k, 0).catch(unread); }));
  if (found.batches.length > 1) {
    bar.append(pickOne(p(lang, 'batch'), found.batches.map((x) => String(x.number).padStart(3, '0')), v.batch, (k) => { choose(v.plane, k).catch(unread); }));
  }
  return bar;
}

/** The batch: its headline, the table, the cards. */
function batchPart(lang: Lang, v: View, b: Batch, plane: Plane | null, open: (run: Picked) => void): HTMLElement[] {
  const shape = thenOf(b, plane);
  if (shape === undefined) return [note('warn', p(lang, 'needPlane', { name: `batch_${String(b.number).padStart(3, '0')}.csv` }))];
  const last = plane !== null && plane.run === b.run && plane.batch === b.number;
  const now = last ? plane : null;
  const s = sumOf(b, shape, now);
  const [head, cls] = headline(lang, b, s);
  const sub = [w(lang, 'batch', b.number), runName(lang, b), s.changed ? w(lang, 'changed') : w(lang, b.pulses as WordKey),
    ...(b.run === 'test' ? [w(lang, b.target === 1 ? 'portAmps' : 'above')] : []), ...(s.apart > 0 ? [w(lang, 'apart', s.apart)] : [])];
  const out: HTMLElement[] = [el('p', `headline ${cls}`, head), el('p', 'muted spaced', sub.join('   '))];
  if (plane === null) out.push(note('', p(lang, 'noPlane')));
  else if (plane.batch > b.number) out.push(note('', w(lang, 'older', plane.batch)));
  const nameAt = (k: number): string => placeName(lang, now?.shape ?? shape, k, b.rows.get(k)?.servo ?? '', plane);
  for (const [k, r] of b.rows) {
    if (r.restore[0] === 0 && r.restore[1] === 0) continue;
    // Only the plane's last batch, with the same servo still on the surface, says what the servo holds now.
    const holds = now !== null && now.places.get(k)?.servo === r.servo;
    const kst = r.family === 'kst';
    out.push(note(holds ? 'warn' : '', p(lang, !holds ? 'owedThen' : kst ? 'owedKst' : 'owedHitec',
      { name: nameAt(k), id: r.servo, a: r.restore[0], b: r.restore[1], page: w(lang, kst ? 'kst' : 'hitec') })));
  }
  if (last && s.next !== '' && s.next !== 'RESTORE') {
    const words: Record<string, WordKey> = { FAILED: 'failed', OPEN: 'open', BINDS: 'binds', SKIPPED: 'skipped' };
    out.push(el('p', '', p(lang, 'first', { name: nameAt(s.nextAt), state: w(lang, words[s.next]!) })));
  }
  out.push(table(lang, b, shape, s, plane), el('h3', '', p(lang, 'servosCap')));
  if ([...b.rows].some(([k, r]) => r.run !== '' && !v.runs.has(k))) out.push(note('', p(lang, v.folder ? 'noRunFolder' : 'noRunPick')));
  const sides = s.rows.flatMap((r) => [r.left, ...(r.right !== null ? [r.right] : [])]).filter((e) => e.row !== null);
  out.push(el('div', 'servos', ...sides.map((e) => card(lang, v, b, shape, e, plane, open))));
  return out;
}

/** Draws what is chosen, in the page's language. */
export function drawPlane(lang: Lang, open: (name: string, text: string) => void): void {
  const box = $('plane');
  if (view === null) return;
  $('to-plane').textContent = p(lang, 'toPlane');
  const v = view;
  if (v.planes.length === 0) {
    box.replaceChildren(note('bad', p(lang, 'none')));
    return;
  }
  const found = v.planes[v.plane]!;
  if (found.twice !== '') {
    box.replaceChildren(note('bad', p(lang, 'twice', { name: found.twice })));
    return;
  }
  const file = found.batches[v.batch]?.file;
  const plane = v.now !== null && v.now.ok ? v.now.value : null;
  const title = [found.name, ...(plane !== null ? [w(lang, ['glider', 'aerobatics', 'motor', 'delta', 'helicopter', 'servos'][plane.shape.type] as WordKey),
    w(lang, plane.shape.target === 1 ? 'node' : 'bench')] : [])].filter((x) => x !== '').join('   ');
  const parts: HTMLElement[] = [el('h2', '', title === '' ? w(lang, 'summary') : title), choices(lang, v)];
  if (v.now !== null && !v.now.ok) parts.push(note('bad', refusal(lang, v.now, 'plane.csv', PLANE_FORMAT)));
  const openPicked = (run: Picked): void => {
    textOf(run).then((text) => open(byteString(new TextEncoder().encode(baseName(run.path))), text)).catch(unread);
  };
  if (v.read !== null && !v.read.ok) parts.push(note('bad', refusal(lang, v.read, baseName(file!.path), BATCH_FORMAT)));
  else if (v.read !== null) parts.push(...batchPart(lang, v, v.read.value, plane, openPicked));
  else if (plane !== null) {
    parts.push(note('', plane.run === 'none' ? p(lang, 'noBatch') : p(lang, 'batchGone', { n: String(plane.batch).padStart(3, '0') })),
      el('div', 'servos', ...list(plane.shape).map((k) => placeCard(lang, plane, k, plane.places.get(k)!))));
  }
  box.replaceChildren(...parts);
}

/** The run of a row: in the folder by its path; a file picked by hand only when its `info` cell names this servo. */
async function runOf(files: readonly Picked[], r: Row): Promise<Picked | null> {
  for (const { file, sure } of runFiles(files, r.servo, r.run)) {
    if (sure) return file;
    const { run } = readRun(r.run, await textOf(file));
    if (run !== null && run.info.id.toUpperCase() === r.servo) return file;
  }
  return null;
}

/** Reads the plane and the batch chosen, no other file.  `current` says whether the load that asked is still the newest. */
async function choose(plane: number, batch: number, current: () => boolean = () => true): Promise<void> {
  if (view === null) return;
  const mine = ++turn;
  const v = view;
  const found = v.planes[plane]?.twice === '' ? v.planes[plane] : undefined;
  const file = found?.batches[batch]?.file;
  const now = found?.plane ? await readFile(found.plane, PLANE_MAX, readPlane) : null;
  const read = file !== undefined ? await readFile(file, BATCH_MAX, readBatch) : null;
  const runs = new Map<number, Picked>();
  if (read !== null && read.ok) {
    for (const [k, r] of read.value.rows) {
      const run = await runOf(v.files, r);
      if (run !== null) runs.set(k, run);
    }
  }
  if (mine !== turn || !current()) return;
  view = { ...v, plane, batch, now, read, runs };
  $('plane').dispatchEvent(new Event('chosen'));
}

/**
 * Shows the planes of the files; `folder` for a folder's.  `current` says whether this load is still the newest: one that is
 * not changes nothing, whatever it has read by then.
 */
export async function openPlanes(files: Picked[], folder: boolean, current: () => boolean = () => true): Promise<void> {
  const planes = planesIn(await standing(files));
  if (!current()) return;
  view = { files, folder, planes, plane: 0, batch: 0, now: null, read: null, runs: new Map() };
  await choose(0, 0, current);
}
