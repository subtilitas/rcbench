// The page: the box's inner size, the elements to add, then the plan of the
// box with the elements beside it to arrange by pointer, keys or typed
// values, and the STEP and STL export.  Nothing leaves the browser.

import './style.css';
import { find, isFree } from './catalogue.ts';
import type { Issue } from './checks.ts';
import { layoutIssues, placedElems, stepFile, stlFile } from './design.ts';
import { type Box, type Poly, bounds } from './geom.ts';
import { type Key, type Lang, browserLang, t } from './i18n.ts';
import { type Drag, type Scene, scene } from './scene.ts';
import {
  type Elem, KINDS, LIMITS, MAX_ELEMENTS, type State, clamp, decode, defaultState, depthOf, encode, fileStem, heightOf, inBox, maxDepth, newElem, outlineOf, setCount,
} from './state.ts';

const STORE = 'rcbench-inlay';
const STORE_LANG = 'rcbench-inlay-lang';

const escapeHtml = (s: string): string => s.replace(/[&<>"]/g, (c) => `&#${c.charCodeAt(0)};`);
const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const fmt = (v: number, digits = 1): string => String(Math.round(v * 10 ** digits) / 10 ** digits);

function storedLang(): Lang {
  try {
    const v = localStorage.getItem(STORE_LANG);
    if (v === 'en' || v === 'de') return v;
  } catch { /* storage may be off */ }
  return browserLang(navigator.languages ?? [navigator.language]);
}

function startState(): State {
  const fromHash = decode(location.hash);
  if (fromHash !== null) return fromHash;
  try {
    const fromStore = decode(localStorage.getItem(STORE) ?? '');
    if (fromStore !== null) return fromStore;
  } catch { /* storage may be off */ }
  return defaultState();
}

let lang: Lang = storedLang();
let state: State = startState();
let selected: number | null = null;
/** The text of the last export that failed; the Checks panel shows it until the design changes. */
let exportError: string | null = null;
/** The drawing's area while an element is dragged: the scale must not change under the pointer. */
let lockedView: Box | null = null;
let drag: (Drag & { dx: number; dy: number; sx: number; sy: number; moved: boolean }) | null = null;

/** The name of an element in the page's language. */
function kindName(kind: string): string {
  if (isFree(kind)) return t(lang, kind).split(' (')[0] as string;
  return find(kind)?.name[lang] ?? kind;
}
const elemName = (e: Elem): string => `${state.elems.indexOf(e) + 1} ${kindName(e.kind)}`;
const colorOf = (kind: string): string => `var(--s${(KINDS.indexOf(kind) % 8) + 1})`;

function save(): void {
  const text = encode(state);
  try { localStorage.setItem(STORE, text); } catch { /* storage may be off */ }
  history.replaceState(null, '', `#${text}`);
}

// --- texts ----------------------------------------------------------------

function texts(): void {
  document.documentElement.lang = lang;
  for (const b of document.querySelectorAll<HTMLButtonElement>('.lang button')) b.setAttribute('aria-pressed', String(b.dataset.lang === lang));
  document.title = t(lang, 'title');
  const set = (id: string, key: Key, vars: Record<string, string | number> = {}): void => { $(id).textContent = t(lang, key, vars); };
  set('title', 'title'); set('sub', 'sub'); set('h-box', 'boxHead'); set('l-w', 'width'); set('l-l', 'length'); set('l-h', 'height');
  set('l-floor', 'floor'); set('l-wall', 'wall'); set('box-hint', 'boxHint'); set('h-els', 'elsHead'); set('els-hint', 'elsHint');
  set('go', 'arrange'); set('back', 'back'); set('export-step', 'exportStep'); set('export-stl', 'exportStl'); set('stage-hint', 'stage');
  set('h-prop', 'propHead'); set('prop-none', 'none'); set('l-x', 'x'); set('l-y', 'y'); set('l-rot', 'rot'); set('l-depth', 'depth');
  set('depth-reset', 'depthReset'); set('ref-hint', 'refHint'); set('remove', 'remove'); set('h-checks', 'checksHead'); set('foot', 'footer');
  $('turn-l').setAttribute('aria-label', t(lang, 'turnLeftLabel'));
  $('turn-r').setAttribute('aria-label', t(lang, 'turnRightLabel'));
  $('plan').setAttribute('aria-label', t(lang, 'plan'));
  $('foot').textContent = `${t(lang, 'local')} ${t(lang, 'footer')}`;
  $('l-fh').textContent = t(lang, 'fh');
  $('l-fl').textContent = t(lang, 'fl');
  buildCatalogue();
}

// --- setup screen ---------------------------------------------------------

/** A number field that applies a valid value at once and shows an invalid one. */
function bindNumber(input: HTMLInputElement, lim: readonly [number, number], apply: (v: number) => void, after: () => void): void {
  input.addEventListener('input', () => {
    const v = input.valueAsNumber;
    const ok = Number.isFinite(v) && v >= lim[0] && v <= lim[1];
    input.setAttribute('aria-invalid', String(!ok));
    if (ok) { apply(v); save(); after(); }
  });
  input.addEventListener('change', () => {
    const v = input.valueAsNumber;
    if (Number.isFinite(v)) { apply(clamp(v, lim)); save(); }
    input.removeAttribute('aria-invalid');
    after();
    refresh();
  });
}

function thumb(poly: Poly, color: string): string {
  const b = bounds(poly);
  const w = b.x1 - b.x0;
  const h = b.y1 - b.y0;
  const pts = poly.map(([x, y]) => `${fmt(x - b.x0, 2)},${fmt(b.y1 - y, 2)}`).join(' ');
  return `<svg viewBox="-2 -2 ${fmt(w + 4, 2)} ${fmt(h + 4, 2)}" aria-hidden="true"><polygon points="${pts}" fill="${color}" fill-opacity="0.35" stroke="${color}" stroke-width="1.5" vector-effect="non-scaling-stroke"/></svg>`;
}

const countOf = (kind: string): number => state.elems.filter((e) => e.kind === kind).length;

function buildCatalogue(): void {
  const ul = $('catalogue');
  const rows = KINDS.map((kind) => {
    const el = find(kind);
    const free = isFree(kind);
    const poly = free ? outlineOf(newElem(0, kind)) : (el?.outline as Poly);
    const name = kindName(kind);
    const line = free ? t(lang, 'freeLine') : t(lang, 'sizeLine', { w: fmt(el!.size[0]), l: fmt(el!.size[1]), h: fmt(el!.height) });
    const source = free || el === undefined ? '' : `<details><summary>${lang === 'de' ? 'Enthält und Quelle' : 'Includes and source'}</summary>${escapeHtml(el.includes.join('; '))}. ${escapeHtml(el.files.join(', '))}. ${escapeHtml(el.notes.join(' '))}</details>`;
    return `<li data-kind="${kind}"><span>${thumb(poly, colorOf(kind))}</span><span><span class="name">${name}</span><small>${line}</small></span>`
      + `<span class="stepper"><button type="button" data-d="-1" aria-label="${t(lang, 'less', { name })}">-</button>`
      + `<input type="number" min="0" max="${MAX_ELEMENTS}" step="1" inputmode="numeric" aria-label="${t(lang, 'count', { name })}">`
      + `<button type="button" data-d="1" aria-label="${t(lang, 'more', { name })}">+</button></span>${source}</li>`;
  });
  ul.innerHTML = rows.join('');
  updateCounts();
}

function updateCounts(): void {
  const total = state.elems.length;
  for (const li of $('catalogue').querySelectorAll<HTMLLIElement>('li')) {
    const kind = li.dataset.kind as string;
    const n = countOf(kind);
    const input = li.querySelector('input') as HTMLInputElement;
    if (document.activeElement !== input) input.value = String(n);
    li.classList.toggle('on', n > 0);
    (li.querySelector('[data-d="-1"]') as HTMLButtonElement).disabled = n === 0;
    (li.querySelector('[data-d="1"]') as HTMLButtonElement).disabled = total >= MAX_ELEMENTS;
  }
  ($('go') as HTMLButtonElement).disabled = total === 0;
  $('go-note').textContent = total === 0 ? t(lang, 'needOne') : t(lang, 'total', { n: total });
}

function setupInputs(): void {
  const set = (id: string, v: number): void => {
    const input = $(id) as HTMLInputElement;
    if (document.activeElement !== input) input.value = String(v);
  };
  set('in-w', state.w); set('in-l', state.l); set('in-h', state.h); set('in-floor', state.floor); set('in-wall', state.wall);
}

// --- arrange screen -------------------------------------------------------

const issuesByUid = (issues: Issue[]): Map<number, Issue[]> => {
  const m = new Map<number, Issue[]>();
  for (const i of issues) for (const u of 'b' in i ? [i.a, i.b] : [i.a]) m.set(u, [...(m.get(u) ?? []), i]);
  return m;
};

function currentScene(): Scene {
  return scene(state, drag === null ? null : { uid: drag.uid, x: drag.x, y: drag.y });
}

/** The plan as SVG markup; plan y is drawn upwards, so y is negated. */
function planMarkup(sc: Scene, bad: Map<number, Issue[]>, mmPerPx: number): string {
  const { w, l } = state;
  const out: string[] = [];
  const stepMm = [10, 20, 50, 100, 200].find((g) => g / mmPerPx >= 36) ?? 200;
  let grid = '';
  for (let x = stepMm; x < w; x += stepMm) grid += `M${x} 0V${-l}`;
  for (let y = stepMm; y < l; y += stepMm) grid += `M0 ${-y}H${w}`;
  out.push(`<rect class="boxrect" x="0" y="${-l}" width="${w}" height="${l}"/><path class="grid" d="${grid}"/>`);
  const fs = 12 * mmPerPx;
  out.push(`<text x="${w / 2}" y="${fmt(-l - 4 * mmPerPx, 2)}" font-size="${fmt(fs, 2)}" text-anchor="middle">${t(lang, 'boxLabel', { w: fmt(w), l: fmt(l) })}</text>`);
  if (sc.tray !== null) {
    const tr = sc.tray;
    out.push(`<rect class="trayrect" x="${tr.x0}" y="${-tr.y1}" width="${tr.x1 - tr.x0}" height="${tr.y1 - tr.y0}"/>`);
    out.push(`<text x="${tr.x0 + 4 * mmPerPx}" y="${fmt(-tr.y1 - 4 * mmPerPx, 2)}" font-size="${fmt(fs, 2)}">${t(lang, 'tray')}</text>`);
  }
  // Selected last so that it lies on top, a dragged one on top of it.
  const order = [...sc.items].sort((a, b) => Number(a.elem.uid === selected) - Number(b.elem.uid === selected) || Number(a.elem.uid === drag?.uid) - Number(b.elem.uid === drag?.uid));
  for (const it of order) {
    const e = it.elem;
    const cls = ['el', e.uid === selected ? 'sel' : '', bad.has(e.uid) && it.inBox ? 'bad' : '', e.uid === drag?.uid ? 'drag' : ''].filter(Boolean).join(' ');
    const pts = it.poly.map(([x, y]) => `${fmt(x, 3)},${fmt(-y, 3)}`).join(' ');
    const b = bounds(it.poly);
    const label = elemName(e);
    // The name when it fits at 8px or more across the footprint, else the element's number.
    const fit = (0.9 * (b.x1 - b.x0)) / (0.58 * label.length);
    const named = fit >= 8 * mmPerPx;
    const lfs = named ? Math.min(fs, fit) : fs;
    out.push(`<g class="${cls}" data-uid="${e.uid}" data-in-box="${it.inBox}"><polygon points="${pts}" fill="${colorOf(e.kind)}" stroke="${colorOf(e.kind)}"/>`
      + `<text x="${fmt(it.cx, 2)}" y="${fmt(-it.cy, 2)}" font-size="${fmt(lfs, 2)}">${named ? label : String(state.elems.indexOf(e) + 1)}</text></g>`);
    if (e.uid === selected) {
      const r = 4 * mmPerPx;
      out.push(`<path class="cross" d="M${fmt(it.cx - r, 2)} ${fmt(-it.cy, 2)}H${fmt(it.cx + r, 2)}M${fmt(it.cx, 2)} ${fmt(-it.cy - r, 2)}V${fmt(-it.cy + r, 2)}"/>`);
    }
  }
  return out.join('');
}

function issueText(i: Issue): string {
  const name = (uid: number): string => {
    const e = state.elems.find((x) => x.uid === uid);
    return e === undefined ? '?' : elemName(e);
  };
  switch (i.kind) {
    case 'outside': return t(lang, 'issueOutside', { a: name(i.a) });
    case 'overlap': return t(lang, 'issueOverlap', { a: name(i.a), b: name(i.b) });
    case 'wall': return t(lang, 'issueWall', { a: name(i.a), b: name(i.b), mm: fmt(i.mm, 2), min: fmt(state.wall) });
    case 'edge': return t(lang, 'issueEdge', { a: name(i.a), mm: fmt(i.mm, 2), min: fmt(state.wall) });
  }
}

function renderArrange(): void {
  const plan = $('plan') as unknown as SVGSVGElement;
  const sc = currentScene();
  const v = lockedView ?? sc.view;
  const vw = v.x1 - v.x0;
  const vh = v.y1 - v.y0;
  plan.setAttribute('viewBox', `${fmt(v.x0, 2)} ${fmt(-v.y1, 2)} ${fmt(vw, 2)} ${fmt(vh, 2)}`);
  plan.style.aspectRatio = `${fmt(vw, 2)} / ${fmt(vh, 2)}`;
  const issues = layoutIssues(state);
  const bad = issuesByUid(issues);
  const px = plan.clientWidth > 0 ? plan.clientWidth : 800;
  plan.innerHTML = planMarkup(sc, bad, vw / px);
  plan.dataset.count = String(sc.items.length);

  const placed = placedElems(state).length;
  const waiting = state.elems.length - placed;
  $('summary').textContent = `${fmt(state.w)} x ${fmt(state.l)} x ${fmt(state.h)}mm   ${t(lang, 'total', { n: state.elems.length })}`;
  const list = $('issues');
  const rows: string[] = issues.map((i) => `<li class="issue" data-kind="${i.kind}">${issueText(i)}</li>`);
  if (placed === 0) rows.push(`<li class="info">${t(lang, 'noElements')}</li>`);
  else if (issues.length === 0) rows.push(`<li class="ok">${t(lang, 'allGood', { n: placed })}</li>`);
  if (waiting > 0) rows.push(`<li class="info">${t(lang, 'inTrayLeft', { n: waiting })}</li>`);
  if (issues.length > 0) rows.push(`<li class="info">${t(lang, 'exportBlocked')}</li>`);
  if (exportError !== null) rows.push(`<li class="issue" data-kind="export">${escapeHtml(exportError)}</li>`);
  list.innerHTML = rows.join('');
  const blocked = issues.length > 0 || placed === 0;
  for (const id of ['export-step', 'export-stl']) {
    const b = $(id) as HTMLButtonElement;
    b.disabled = blocked;
    b.title = blocked ? t(lang, placed === 0 ? 'noElements' : 'exportBlocked') : '';
  }
  renderProps();
}

function renderProps(): void {
  const e = state.elems.find((x) => x.uid === selected);
  $('prop-none').hidden = e !== undefined;
  $('prop-body').hidden = e === undefined;
  if (e === undefined) return;
  const setVal = (id: string, v: string): void => {
    const input = $(id) as HTMLInputElement;
    if (document.activeElement !== input) input.value = v;
    input.removeAttribute('aria-invalid');
  };
  const placed = inBox(e);
  $('prop-name').textContent = `${elemName(e)}`;
  $('prop-state').textContent = placed ? '' : t(lang, 'inTray');
  for (const id of ['p-x', 'p-y']) ($(id) as HTMLInputElement).disabled = !placed;
  setVal('p-x', placed ? fmt(e.x as number, 2) : '');
  setVal('p-y', placed ? fmt(e.y as number, 2) : '');
  setVal('p-rot', fmt(e.rot, 3));
  const place = $('place') as HTMLButtonElement;
  place.textContent = t(lang, placed ? 'toTray' : 'place');
  const depth = depthOf(state, e);
  setVal('p-depth', fmt(depth, 2));
  const height = heightOf(e);
  const text = t(lang, 'depthHint', { h: fmt(height, 2), max: fmt(maxDepth(state), 2) });
  $('depth-hint').textContent = depth < height - 0.005 ? `${text} ${t(lang, 'depthShallow', { d: fmt(height - depth, 2) })}` : text;
  ($('depth-reset') as HTMLButtonElement).disabled = e.depth === null;
  const free = isFree(e.kind);
  $('free-fields').hidden = !free;
  if (free) {
    $('l-fw').textContent = t(lang, e.kind === 'circle' ? 'fd' : 'fw');
    $('row-fl').hidden = e.kind === 'circle';
    setVal('p-fw', fmt(e.w, 2)); setVal('p-fl', fmt(e.l, 2)); setVal('p-fh', fmt(e.h, 2));
  }
}

// --- one place that changes the design ------------------------------------

function refresh(): void {
  const arranging = state.arrange && state.elems.length > 0;
  $('setup').hidden = arranging;
  $('arrange').hidden = !arranging;
  setupInputs();
  updateCounts();
  if (arranging) renderArrange();
}

function changed(): void {
  exportError = null;
  save();
  refresh();
}

const selectedElem = (): Elem | undefined => state.elems.find((e) => e.uid === selected);

function toPlan(ev: PointerEvent): { x: number; y: number } {
  const plan = $('plan') as unknown as SVGSVGElement;
  const m = plan.getScreenCTM();
  if (m === null) return { x: 0, y: 0 };
  const p = new DOMPoint(ev.clientX, ev.clientY).matrixTransform(m.inverse());
  return { x: p.x, y: -p.y };
}

const round1 = (v: number): number => Math.round(v * 10) / 10;

function dropAt(e: Elem, x: number, y: number): void {
  if (x >= 0 && x <= state.w && y >= 0 && y <= state.l) { e.x = round1(x); e.y = round1(y); } else { e.x = null; e.y = null; }
}

function wirePlan(): void {
  const plan = $('plan');
  plan.addEventListener('pointerdown', (ev) => {
    // The keys act on the plan, not on a field the user left.
    (plan as unknown as HTMLElement).focus({ preventScroll: true });
    const g = (ev.target as Element).closest<SVGGElement>('.el');
    if (g === null) {
      selected = null;
      refresh();
      return;
    }
    const uid = Number(g.dataset.uid);
    const e = state.elems.find((x) => x.uid === uid);
    if (e === undefined) return;
    const it = currentScene().items.find((i) => i.elem.uid === uid);
    const p = toPlan(ev);
    selected = uid;
    lockedView = currentScene().view;
    drag = { uid, x: it?.cx ?? 0, y: it?.cy ?? 0, dx: (it?.cx ?? 0) - p.x, dy: (it?.cy ?? 0) - p.y, sx: ev.clientX, sy: ev.clientY, moved: false };
    plan.setPointerCapture(ev.pointerId);
    ev.preventDefault();
    renderArrange();
  });
  plan.addEventListener('pointermove', (ev) => {
    if (drag === null) return;
    if (!drag.moved && Math.hypot(ev.clientX - drag.sx, ev.clientY - drag.sy) < 4) return;
    drag.moved = true;
    const p = toPlan(ev);
    drag.x = p.x + drag.dx;
    drag.y = p.y + drag.dy;
    renderArrange();
  });
  const end = (ev: PointerEvent, cancel: boolean): void => {
    if (drag === null) return;
    const d = drag;
    drag = null;
    lockedView = null;
    if (plan.hasPointerCapture(ev.pointerId)) plan.releasePointerCapture(ev.pointerId);
    const e = state.elems.find((x) => x.uid === d.uid);
    if (e !== undefined && d.moved && !cancel) dropAt(e, d.x, d.y);
    changed();
  };
  plan.addEventListener('pointerup', (ev) => end(ev, false));
  plan.addEventListener('pointercancel', (ev) => end(ev, true));
}

function wireProps(): void {
  const num = (id: string, lim: readonly [number, number], apply: (e: Elem, v: number) => void): void => {
    const input = $(id) as HTMLInputElement;
    input.addEventListener('input', () => {
      const e = selectedElem();
      const v = input.valueAsNumber;
      const ok = e !== undefined && Number.isFinite(v) && v >= lim[0] && v <= lim[1];
      input.setAttribute('aria-invalid', String(!ok));
      if (ok) { apply(e, v); save(); renderArrange(); }
    });
    input.addEventListener('change', () => { input.removeAttribute('aria-invalid'); renderProps(); });
  };
  const wide = [-1e5, 1e5] as const;
  num('p-x', wide, (e, v) => { e.x = v; });
  num('p-y', wide, (e, v) => { e.y = v; });
  num('p-rot', wide, (e, v) => { e.rot = v; });
  num('p-depth', [LIMITS.depth[0], LIMITS.depth[1]], (e, v) => { e.depth = Math.min(v, maxDepth(state)); });
  num('p-fw', LIMITS.free, (e, v) => { e.w = v; if (e.kind === 'circle') e.l = v; });
  num('p-fl', LIMITS.free, (e, v) => { e.l = v; });
  num('p-fh', LIMITS.freeHeight, (e, v) => { e.h = v; });
  const turn = (by: number): void => {
    const e = selectedElem();
    if (e === undefined) return;
    e.rot = Math.round((((e.rot + by) % 360) + 360) % 360 * 1000) / 1000;
    changed();
  };
  $('turn-l').addEventListener('click', () => turn(-90));
  $('turn-r').addEventListener('click', () => turn(90));
  $('place').addEventListener('click', () => {
    const e = selectedElem();
    if (e === undefined) return;
    if (inBox(e)) { e.x = null; e.y = null; } else { e.x = round1(state.w / 2); e.y = round1(state.l / 2); }
    changed();
  });
  $('depth-reset').addEventListener('click', () => {
    const e = selectedElem();
    if (e !== undefined) { e.depth = null; changed(); }
  });
  $('remove').addEventListener('click', () => {
    const e = selectedElem();
    if (e === undefined) return;
    state.elems = state.elems.filter((x) => x !== e);
    selected = null;
    if (state.elems.length === 0) state.arrange = false;
    changed();
  });
}

function wireKeys(): void {
  document.addEventListener('keydown', (ev) => {
    if (!state.arrange || ev.ctrlKey || ev.metaKey || ev.altKey) return;
    const tag = (ev.target as HTMLElement).tagName;
    if (tag === 'INPUT' || tag === 'SELECT' || tag === 'TEXTAREA') return;
    const e = selectedElem();
    if (e === undefined) return;
    const step = ev.shiftKey ? 10 : 1;
    const arrows: Record<string, [number, number]> = { ArrowLeft: [-step, 0], ArrowRight: [step, 0], ArrowUp: [0, step], ArrowDown: [0, -step] };
    const a = arrows[ev.key];
    if (a !== undefined) {
      ev.preventDefault();
      if (inBox(e)) { e.x = Math.round(((e.x as number) + a[0]) * 1000) / 1000; e.y = Math.round(((e.y as number) + a[1]) * 1000) / 1000; changed(); }
    } else if (ev.key === 'r' || ev.key === 'R') {
      ev.preventDefault();
      e.rot = (((e.rot + (ev.shiftKey ? -90 : 90)) % 360) + 360) % 360;
      changed();
    } else if (ev.key === 'Delete') {
      ev.preventDefault();
      $('remove').click();
    }
  });
}

function download(name: string, data: BlobPart, type: string): void {
  const url = URL.createObjectURL(new Blob([data], { type }));
  const a = document.createElement('a');
  a.href = url;
  a.download = name;
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 2000);
}

function wireSetup(): void {
  bindNumber($('in-w') as HTMLInputElement, LIMITS.box, (v) => { state.w = v; }, () => { updateCounts(); });
  bindNumber($('in-l') as HTMLInputElement, LIMITS.box, (v) => { state.l = v; }, () => { updateCounts(); });
  bindNumber($('in-h') as HTMLInputElement, LIMITS.box, (v) => { state.h = v; }, () => { updateCounts(); });
  bindNumber($('in-floor') as HTMLInputElement, LIMITS.floor, (v) => { state.floor = v; }, () => { updateCounts(); });
  bindNumber($('in-wall') as HTMLInputElement, LIMITS.wall, (v) => { state.wall = v; }, () => { updateCounts(); });
  const ul = $('catalogue');
  ul.addEventListener('click', (ev) => {
    const b = (ev.target as Element).closest<HTMLButtonElement>('button[data-d]');
    const li = b?.closest<HTMLLIElement>('li');
    if (b === null || b === undefined || li === null || li === undefined) return;
    const kind = li.dataset.kind as string;
    setCount(state, kind, countOf(kind) + Number(b.dataset.d));
    changed();
  });
  ul.addEventListener('input', (ev) => {
    const input = ev.target as HTMLInputElement;
    const li = input.closest<HTMLLIElement>('li');
    if (li === null || input.type !== 'number') return;
    const v = input.valueAsNumber;
    if (!Number.isFinite(v)) return;
    setCount(state, li.dataset.kind as string, Math.max(0, Math.round(v)));
    save();
    updateCounts();
  });
  ul.addEventListener('change', () => { refresh(); });
  $('go').addEventListener('click', () => {
    if (state.elems.length === 0) return;
    state.arrange = true;
    selected = null;
    changed();
  });
  $('back').addEventListener('click', () => {
    state.arrange = false;
    changed();
  });
  const exportFile = (kind: 'STEP' | 'STL'): void => {
    if (layoutIssues(state).length > 0) return;
    try {
      const stem = fileStem(state);
      if (kind === 'STEP') download(`${stem}.step`, stepFile(state, `${stem}.step`), 'model/step');
      else download(`${stem}.stl`, stlFile(state) as BlobPart, 'model/stl');
      exportError = null;
    } catch (err) {
      exportError = t(lang, 'exportFailed', { kind, why: err instanceof Error ? err.message : String(err) });
    }
    renderArrange();
  };
  $('export-step').addEventListener('click', () => exportFile('STEP'));
  $('export-stl').addEventListener('click', () => exportFile('STL'));
  for (const b of document.querySelectorAll<HTMLButtonElement>('.lang button')) {
    b.addEventListener('click', () => {
      lang = b.dataset.lang === 'de' ? 'de' : 'en';
      try { localStorage.setItem(STORE_LANG, lang); } catch { /* storage may be off */ }
      texts();
      refresh();
    });
  }
  window.addEventListener('hashchange', () => {
    const next = decode(location.hash);
    if (next === null || encode(next) === encode(state)) return;
    state = next;
    selected = null;
    texts();
    refresh();
  });
  window.addEventListener('resize', () => { if (state.arrange) renderArrange(); });
}

wireSetup();
wirePlan();
wireProps();
wireKeys();
texts();
refresh();
