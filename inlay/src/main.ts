// The page: the box's inner size, the elements to add, then the plan of the
// box with the elements beside it to arrange by pointer, keys or typed
// values, and the STEP and STL export.  Nothing leaves the browser.

import './style.css';
import { find, isFree } from './catalogue.ts';
import type { Issue } from './checks.ts';
import { layoutIssues, placedElems, stepFile, stlFile } from './design.ts';
import { type Box, type Poly, type Pt, bounds } from './geom.ts';
import { type Key, type Lang, browserLang, t } from './i18n.ts';
import { type Drag, type Scene, scene } from './scene.ts';
import { FINGER } from './fingers.ts';
import { planLabel } from './label.ts';
import { freeSpot } from './spot.ts';
import {
  type Elem, KINDS, LIMITS, MAX_ELEMENTS, type State, clamp, decodeDesign, droppedName, defaultState, depthOf, encode, fileStem, heightOf, inBox, maxDepth, newElem, fingerAngles, outlineOf, setCount,
} from './state.ts';
import { type Cam, camBox, clampedCam, fitCam, hit, panned, pinched, revealShift, TOUCH_REACH, zoomRange, zoomedAt } from './view.ts';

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

/** The kinds the start design or the last link dropped. The notice shows until the next save replaces the stored design. */
let gone: string[] = [];

function startState(): State {
  const fromHash = decodeDesign(location.hash);
  if (fromHash !== null) { gone = fromHash.dropped; return fromHash.state; }
  try {
    const fromStore = decodeDesign(localStorage.getItem(STORE) ?? '');
    if (fromStore !== null) { gone = fromStore.dropped; return fromStore.state; }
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

// --- phones ---------------------------------------------------------------

/** Narrow windows and landscape phones: the tray is a strip of chips, the pane a sheet, the plan zooms. */
const compactMq = window.matchMedia('(max-width: 900px), (pointer: coarse) and (max-height: 500px)');
const isCompact = (): boolean => compactMq.matches;
/** The camera chosen by zoom and pan; null shows the whole plan above the sheet. */
let cam: Cam | null = null;
/** The camera while an element is dragged: the scale must not change under the finger. */
let lockedCam: Cam | null = null;
/** An element was just chosen: pan a zoomed plan so that it shows above the sheet. */
let revealPending = false;
/** What the last drawing showed. */
let shown = { cam: { cx: 0, cy: 0, k: 1 } as Cam, w: 360, h: 480, vw: 360, vh: 480, content: { x0: 0, y0: 0, x1: 1, y1: 1 } as Box, range: [0.5, 5] as readonly [number, number] };
let chipsKey = '';
/** Which layout the finger holes' fold was last set for. */
let compactShown: boolean | null = null;

/** The name of an element in the page's language. */
function kindName(kind: string): string {
  if (isFree(kind)) return t(lang, kind).split(' (')[0] as string;
  return find(kind)?.name[lang] ?? kind;
}
const elemName = (e: Elem): string => `${state.elems.indexOf(e) + 1} ${kindName(e.kind)}`;
const colorOf = (kind: string): string => `var(--s${(KINDS.indexOf(kind) % 8) + 1})`;

/** The line about elements that left the catalogue; hidden when there are none. */
function showGone(): void {
  const el = $('gone');
  el.hidden = gone.length === 0;
  if (gone.length === 0) return;
  const names = [...new Set(gone.map((k) => droppedName(k, lang)))].join(', ');
  el.textContent = t(lang, gone.length === 1 ? 'goneOne' : 'goneMany', { n: gone.length, names });
}

function save(): void {
  gone = [];
  showGone();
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
  set('l-floor', 'floor'); set('l-wall', 'wall'); set('box-hint', 'boxHint'); set('h-els', 'elsHead'); set('els-hint', 'elsHint'); showGone();
  set('go', 'arrange'); set('back-t', 'back'); set('export-step', 'exportStep'); set('export-stl', 'exportStl'); set('h-tray', 'trayHead');
  set('h-prop', 'propHead'); set('prop-none', 'none'); set('l-x', 'x'); set('l-y', 'y'); set('l-rot', 'rot'); set('l-depth', 'depth');
  set('l-finger', 'fingerHead'); set('l-fc', 'fingerCount'); set('l-fdia', 'fingerDia'); set('l-fa1', 'fingerAngle1'); set('l-fa2', 'fingerAngle2'); set('finger-reset', 'fingerReset'); set('finger-hint', 'fingerHint');
  set('depth-reset', 'depthReset'); set('ref-hint', 'refHint'); set('remove', 'remove'); set('h-checks', 'checksHead'); set('foot', 'footer');
  $('turn-l').setAttribute('aria-label', t(lang, 'turnLeftLabel'));
  $('turn-r').setAttribute('aria-label', t(lang, 'turnRightLabel'));
  $('plan').setAttribute('aria-label', t(lang, 'plan'));
  $('foot').textContent = `${t(lang, 'local')} ${t(lang, 'footer')}`;
  $('l-fh').textContent = t(lang, 'fh');
  $('l-fl').textContent = t(lang, 'fl');
  $('zoom-in').setAttribute('aria-label', t(lang, 'zoomIn'));
  $('zoom-out').setAttribute('aria-label', t(lang, 'zoomOut'));
  $('zoom-fit').setAttribute('aria-label', t(lang, 'zoomFit'));
  $('sheet-close').setAttribute('aria-label', t(lang, 'sheetClose'));
  for (const b of document.querySelectorAll<HTMLButtonElement>('.stp')) {
    const name = ((document.getElementById(b.dataset.for as string) as HTMLInputElement | null)?.labels?.[0]?.textContent ?? '').trim();
    b.setAttribute('aria-label', t(lang, Number(b.dataset.d) < 0 ? 'stepDec' : 'stepInc', { name }));
  }
  chipsKey = '';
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
  return scene(state, drag === null ? null : { uid: drag.uid, x: drag.x, y: drag.y }, !isCompact());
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
  for (const it of drawOrder(sc)) {
    const e = it.elem;
    const cls = ['el', e.uid === selected ? 'sel' : '', bad.has(e.uid) && it.inBox ? 'bad' : '', e.uid === drag?.uid ? 'drag' : ''].filter(Boolean).join(' ');
    const pts = it.poly.map(([x, y]) => `${fmt(x, 3)},${fmt(-y, 3)}`).join(' ');
    const b = bounds(it.poly);
    // The number and the name, wrapped or turned to fit the footprint; never shortened.
    const lab = planLabel(state.elems.indexOf(e) + 1, kindName(e.kind), b.x1 - b.x0, b.y1 - b.y0, fs, 8 * mmPerPx);
    const lh = lab.size * 1.15;
    const spans = lab.lines.map((ln, i) => `<tspan x="${fmt(it.cx, 2)}" y="${fmt(-it.cy + (i - (lab.lines.length - 1) / 2) * lh, 2)}">${escapeHtml(ln)}</tspan>`).join('');
    const turn = lab.rot === 0 ? '' : ` transform="rotate(${lab.rot} ${fmt(it.cx, 2)} ${fmt(-it.cy, 2)})"`;
    out.push(`<g class="${cls}" data-uid="${e.uid}" data-in-box="${it.inBox}"><polygon points="${pts}" fill="${colorOf(e.kind)}" stroke="${colorOf(e.kind)}"/>`
      + `<text class="lbl" data-rot="${lab.rot}" font-size="${fmt(lab.size, 2)}"${turn}>${spans}</text></g>`);
    for (const h of it.holes) out.push(`<circle class="hole" cx="${fmt(h[0], 3)}" cy="${fmt(-h[1], 3)}" r="${fmt(e.fd / 2, 3)}" stroke="${colorOf(e.kind)}"/>`);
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

/** The drawing's order: the chosen element lies on top, a dragged one on top of it. */
const drawOrder = (sc: Scene) => [...sc.items].sort((a, b) => Number(a.elem.uid === selected) - Number(b.elem.uid === selected) || Number(a.elem.uid === drag?.uid) - Number(b.elem.uid === drag?.uid));

/** The plan's box in the SVG's coordinates (y down). */
const svgBox = (v: Box): Box => ({ x0: v.x0, y0: -v.y1, x1: v.x1, y1: -v.y0 });

/** The size of the drawing and the part of it the sheet leaves free, in px. */
function planSize(plan: Element): { w: number; h: number; vw: number; vh: number } {
  const r = plan.getBoundingClientRect();
  const w = r.width > 0 ? r.width : 360;
  const h = r.height > 0 ? r.height : 480;
  let vw = w;
  let vh = h;
  const props = $('props');
  if (isCompact() && props.classList.contains('has-sel') && getComputedStyle(props).position === 'fixed') {
    // The sheet's laid-out size, not its rectangle: the entry animation moves the rectangle.
    const docW = document.documentElement.clientWidth;
    const docH = document.documentElement.clientHeight;
    if (props.offsetWidth >= docW - 1) vh = Math.min(h, Math.max(140, docH - props.offsetHeight - r.top));
    else vw = Math.min(w, Math.max(160, docW - props.offsetWidth - r.left));
  }
  return { w, h, vw, vh };
}

/** The camera of a phone: the chosen one, else the whole plan fitted into the part the sheet leaves free. */
function phoneCam(sc: Scene, plan: Element): void {
  const px = planSize(plan);
  const content = svgBox(sc.view);
  const whole = fitCam(content, px.w, px.h);
  const f = fitCam(content, px.vw, px.vh);
  const fitted: Cam = { k: f.k, cx: f.cx + (px.w - px.vw) / (2 * f.k), cy: f.cy + (px.h - px.vh) / (2 * f.k) };
  shown = { ...px, cam: lockedCam ?? cam ?? fitted, content, range: zoomRange(whole) };
}

function drawStrip(): void {
  const waiting = state.elems.filter((e) => !inBox(e));
  const key = `${lang}:${waiting.map((e) => e.uid).join(',')}`;
  $('tray-empty').hidden = waiting.length > 0;
  $('tray-empty').textContent = t(lang, 'trayEmpty');
  if (key === chipsKey) return;
  chipsKey = key;
  $('chips').innerHTML = waiting.map((e) => {
    const name = elemName(e);
    return `<li><button type="button" class="chip" data-uid="${e.uid}" aria-label="${escapeHtml(t(lang, 'chipLabel', { name }))}">${thumb(outlineOf(e), colorOf(e.kind))}<span>${escapeHtml(name)}</span></button></li>`;
  }).join('');
}

function renderArrange(): void {
  const plan = $('plan') as unknown as SVGSVGElement;
  const compact = isCompact();
  document.documentElement.classList.toggle('compact', compact);
  $('stage-hint').textContent = t(lang, 'stage');
  $('touch-hint').textContent = t(lang, 'stageTouch');
  ($('touch-hint') as HTMLElement).hidden = placedElems(state).length > 0;
  renderProps();
  const sc = currentScene();
  let mmPerPx: number;
  if (compact) {
    plan.style.aspectRatio = '';
    phoneCam(sc, plan);
    const b = camBox(shown.cam, shown.w, shown.h);
    plan.setAttribute('viewBox', `${fmt(b.x0, 3)} ${fmt(b.y0, 3)} ${fmt(b.x1 - b.x0, 3)} ${fmt(b.y1 - b.y0, 3)}`);
    mmPerPx = 1 / shown.cam.k;
  } else {
    const v = lockedView ?? sc.view;
    const vw = v.x1 - v.x0;
    const vh = v.y1 - v.y0;
    plan.setAttribute('viewBox', `${fmt(v.x0, 2)} ${fmt(-v.y1, 2)} ${fmt(vw, 2)} ${fmt(vh, 2)}`);
    plan.style.aspectRatio = `${fmt(vw, 2)} / ${fmt(vh, 2)}`;
    mmPerPx = vw / (plan.clientWidth > 0 ? plan.clientWidth : 800);
  }
  const issues = layoutIssues(state);
  const bad = issuesByUid(issues);
  plan.innerHTML = planMarkup(sc, bad, mmPerPx);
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
  const status = $('status');
  const state3 = placed === 0 ? 'empty' : issues.length > 0 ? 'bad' : 'ok';
  const text = t(lang, state3 === 'empty' ? 'statusEmpty' : state3 === 'bad' ? (issues.length === 1 ? 'statusProblem' : 'statusProblems') : 'statusOk', { n: issues.length });
  status.textContent = text;
  status.dataset.state = state3;
  status.setAttribute('aria-label', t(lang, 'statusLabel', { s: text }));
  drawStrip();
  if (revealPending) {
    revealPending = false;
    if (compact && cam !== null && selected !== null) {
      const it = sc.items.find((i) => i.elem.uid === selected);
      if (it !== undefined) {
        const b = bounds(it.poly);
        const c = shown.cam;
        const px = (x: number): number => (x - c.cx) * c.k + shown.w / 2;
        const py = (y: number): number => (y - c.cy) * c.k + shown.h / 2;
        const { dx, dy } = revealShift({ x0: px(b.x0), y0: py(-b.y1), x1: px(b.x1), y1: py(-b.y0) }, { x0: 0, y0: 0, x1: shown.vw, y1: shown.vh }, 12);
        if (dx !== 0 || dy !== 0) {
          cam = clampedCam(panned(c, dx, dy), shown.content, shown.w, shown.h);
          renderArrange();
        }
      }
    }
  }
}

function renderProps(): void {
  const e = state.elems.find((x) => x.uid === selected);
  $('props').classList.toggle('has-sel', e !== undefined);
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
  for (const b of document.querySelectorAll<HTMLButtonElement>('.stp[data-for="p-x"], .stp[data-for="p-y"]')) b.disabled = !placed;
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
  const box = $('finger-box') as HTMLDetailsElement;
  if (compactShown !== isCompact()) { compactShown = isCompact(); box.open = !compactShown; }
  const angles = fingerAngles(e);
  setVal('p-fc', String(e.fc));
  setVal('p-fd', fmt(e.fd, 2));
  setVal('p-fa1', fmt(angles[0], 2));
  setVal('p-fa2', fmt(angles[1], 2));
  ($('p-fa1') as HTMLInputElement).disabled = e.fc < 1;
  ($('p-fa2') as HTMLInputElement).disabled = e.fc < 2;
  ($('p-fd') as HTMLInputElement).disabled = e.fc < 1;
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
  document.documentElement.classList.toggle('compact', isCompact());
  document.documentElement.classList.toggle('arranging', arranging);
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

/** A pointer's place in the drawing, px. */
function inPlan(ev: PointerEvent): Pt {
  const r = $('plan').getBoundingClientRect();
  return [ev.clientX - r.left, ev.clientY - r.top];
}

const round1 = (v: number): number => Math.round(v * 10) / 10;

function dropAt(e: Elem, x: number, y: number): void {
  if (x >= 0 && x <= state.w && y >= 0 && y <= state.l) { e.x = round1(x); e.y = round1(y); } else { e.x = null; e.y = null; }
}

/** The element a press at plan point p chooses: inside it, else within a finger's reach (8px for a mouse). */
function hitAt(p: { x: number; y: number }, pointerType: string): number | null {
  const sc = currentScene();
  const mmPerPx = isCompact() ? 1 / shown.cam.k : (sc.view.x1 - sc.view.x0) / Math.max(1, $('plan').clientWidth);
  const reach = pointerType === 'mouse' ? 8 : pointerType === 'pen' ? 12 : TOUCH_REACH;
  return hit(drawOrder(sc).map((i) => ({ uid: i.elem.uid, poly: i.poly })), [p.x, p.y], mmPerPx, reach);
}

/** Choose an element (null: none); a zoomed plan then pans it above the sheet. */
function choose(uid: number | null): void {
  selected = uid;
  revealPending = uid !== null;
  refresh();
}

type Gesture =
  | { kind: 'tap'; uid: number | null; sx: number; sy: number; moved: boolean; cam0: Cam; slop: number }
  | { kind: 'pinch'; cam0: Cam; a0: Pt; b0: Pt }
  | { kind: 'idle' };

/**
 * One finger or the mouse: a press on an element chooses it and, for the
 * mouse and for an element that is already chosen, drags it; a slide on
 * anything else pans a phone's plan; a tap on empty plan chooses nothing.
 * Two fingers pinch and pan the plan.
 */
function wirePlan(): void {
  const plan = $('plan');
  const pointers = new Map<number, Pt>();
  let gesture: Gesture | null = null;
  const setCam = (c: Cam): void => { cam = clampedCam(c, shown.content, shown.w, shown.h); renderArrange(); };
  const startDrag = (ev: PointerEvent, uid: number, p: { x: number; y: number }): void => {
    const it = currentScene().items.find((i) => i.elem.uid === uid);
    selected = uid;
    revealPending = false;
    lockedView = currentScene().view;
    lockedCam = isCompact() ? shown.cam : null;
    drag = { uid, x: it?.cx ?? 0, y: it?.cy ?? 0, dx: (it?.cx ?? 0) - p.x, dy: (it?.cy ?? 0) - p.y, sx: ev.clientX, sy: ev.clientY, moved: false };
    renderArrange();
  };
  const stopDrag = (): void => { drag = null; lockedView = null; lockedCam = null; };
  plan.addEventListener('pointerdown', (ev) => {
    // The keys act on the plan, not on a field the user left.
    (plan as unknown as HTMLElement).focus({ preventScroll: true });
    pointers.set(ev.pointerId, inPlan(ev));
    plan.setPointerCapture(ev.pointerId);
    ev.preventDefault();
    if (pointers.size === 2 && isCompact()) {
      const c = shown.cam;
      stopDrag();
      const [a0, b0] = [...pointers.values()] as [Pt, Pt];
      gesture = { kind: 'pinch', cam0: c, a0, b0 };
      renderArrange();
      return;
    }
    if (pointers.size > 1) return;
    const p = toPlan(ev);
    const uid = hitAt(p, ev.pointerType);
    const touch = ev.pointerType !== 'mouse';
    if (uid !== null && (!touch || uid === selected)) {
      gesture = null;
      startDrag(ev, uid, p);
      return;
    }
    gesture = { kind: 'tap', uid, sx: ev.clientX, sy: ev.clientY, moved: false, cam0: shown.cam, slop: touch ? 8 : 4 };
  });
  plan.addEventListener('pointermove', (ev) => {
    if (!pointers.has(ev.pointerId)) return;
    pointers.set(ev.pointerId, inPlan(ev));
    if (gesture?.kind === 'pinch') {
      if (pointers.size >= 2) {
        const [a1, b1] = [...pointers.values()] as [Pt, Pt];
        setCam(pinched(gesture.cam0, gesture.a0, gesture.b0, a1, b1, shown.w, shown.h, shown.range));
      }
      return;
    }
    if (drag !== null) {
      if (!drag.moved && Math.hypot(ev.clientX - drag.sx, ev.clientY - drag.sy) < (ev.pointerType === 'mouse' ? 4 : 8)) return;
      drag.moved = true;
      const p = toPlan(ev);
      drag.x = p.x + drag.dx;
      drag.y = p.y + drag.dy;
      renderArrange();
      return;
    }
    if (gesture?.kind === 'tap') {
      if (!gesture.moved && Math.hypot(ev.clientX - gesture.sx, ev.clientY - gesture.sy) < gesture.slop) return;
      gesture.moved = true;
      if (isCompact()) setCam(panned(gesture.cam0, ev.clientX - gesture.sx, ev.clientY - gesture.sy));
    }
  });
  const end = (ev: PointerEvent, cancel: boolean): void => {
    const known = pointers.delete(ev.pointerId);
    if (plan.hasPointerCapture(ev.pointerId)) plan.releasePointerCapture(ev.pointerId);
    if (!known) return;
    const g = gesture;
    if (g?.kind === 'pinch') {
      if (pointers.size < 2) gesture = pointers.size === 0 ? null : { kind: 'idle' };
      return;
    }
    if (g?.kind === 'idle') {
      if (pointers.size === 0) gesture = null;
      return;
    }
    if (drag !== null) {
      const d = drag;
      stopDrag();
      const e = state.elems.find((x) => x.uid === d.uid);
      if (e !== undefined && d.moved && !cancel) dropAt(e, d.x, d.y);
      changed();
      return;
    }
    gesture = null;
    if (g?.kind === 'tap' && !g.moved && !cancel) choose(g.uid);
  };
  plan.addEventListener('pointerup', (ev) => end(ev, false));
  plan.addEventListener('pointercancel', (ev) => end(ev, true));
  plan.addEventListener('wheel', (ev) => {
    if (!isCompact()) return;
    ev.preventDefault();
    const r = plan.getBoundingClientRect();
    setCam(zoomedAt(shown.cam, ev.deltaY < 0 ? 1.2 : 1 / 1.2, ev.clientX - r.left, ev.clientY - r.top, shown.w, shown.h, shown.range));
  }, { passive: false });
  const zoom = (factor: number): void => setCam(zoomedAt(shown.cam, factor, shown.vw / 2, shown.vh / 2, shown.w, shown.h, shown.range));
  $('zoom-in').addEventListener('click', () => zoom(1.5));
  $('zoom-out').addEventListener('click', () => zoom(1 / 1.5));
  $('zoom-fit').addEventListener('click', () => { cam = null; renderArrange(); });
}

/** A button of a field: one step at a press, more while it is held. */
function wireSteppers(): void {
  let held: HTMLButtonElement | null = null;
  let delay = 0;
  let every = 0;
  let n = 0;
  const step = (b: HTMLButtonElement): void => {
    const input = document.getElementById(b.dataset.for as string) as HTMLInputElement;
    if (input.disabled) return;
    const cur = input.valueAsNumber;
    const lo = input.min === '' ? -Infinity : Number(input.min);
    const hi = input.max === '' ? Infinity : Number(input.max);
    const next = Math.min(hi, Math.max(lo, Math.round(((Number.isFinite(cur) ? cur : 0) + Number(b.dataset.d) * (n > 12 ? 5 : 1)) * 1000) / 1000));
    input.value = String(next);
    input.dispatchEvent(new Event('input', { bubbles: true }));
  };
  const stop = (): void => {
    clearTimeout(delay);
    clearInterval(every);
    if (held !== null) (document.getElementById(held.dataset.for as string) as HTMLInputElement).dispatchEvent(new Event('change', { bubbles: true }));
    held = null;
  };
  document.addEventListener('pointerdown', (ev) => {
    const b = (ev.target as Element).closest<HTMLButtonElement>('.stp');
    if (b === null || b.disabled) return;
    ev.preventDefault();
    held = b;
    n = 0;
    step(b);
    delay = window.setTimeout(() => { every = window.setInterval(() => { n++; step(b); }, 70); }, 450);
  });
  document.addEventListener('pointerup', stop);
  document.addEventListener('pointercancel', stop);
  document.addEventListener('contextmenu', (ev) => { if ((ev.target as Element).closest('.stp') !== null) ev.preventDefault(); });
  // A key press on a focused button has no pointer.
  document.addEventListener('click', (ev) => {
    const b = (ev.target as Element).closest<HTMLButtonElement>('.stp');
    if (b === null || ev.detail !== 0) return;
    step(b);
    (document.getElementById(b.dataset.for as string) as HTMLInputElement).dispatchEvent(new Event('change', { bubbles: true }));
  });
}

/** The chips, the status button, the sheet's close button and the phone/desktop switch. */
function wirePhone(): void {
  $('chips').addEventListener('click', (ev) => {
    const b = (ev.target as Element).closest<HTMLButtonElement>('button[data-uid]');
    const e = state.elems.find((x) => x.uid === Number(b?.dataset.uid));
    if (e === undefined) return;
    const spot = freeSpot(state, e) ?? { x: state.w / 2, y: state.l / 2 };
    e.x = round1(spot.x);
    e.y = round1(spot.y);
    selected = e.uid;
    revealPending = true;
    changed();
  });
  const checks = $('checks');
  const setChecks = (open: boolean): void => {
    checks.classList.toggle('open', open);
    $('status').setAttribute('aria-expanded', String(open));
    if (open) checks.style.setProperty('--below', `${Math.max(0, Math.round($('arrange').querySelector('.topbar')!.getBoundingClientRect().bottom))}px`);
  };
  $('status').addEventListener('click', () => setChecks(!checks.classList.contains('open')));
  checks.addEventListener('click', () => setChecks(false));
  $('plan').addEventListener('pointerdown', () => setChecks(false));
  $('back').addEventListener('click', () => { setChecks(false); cam = null; });
  $('sheet-close').addEventListener('click', () => { choose(null); ($('plan') as unknown as HTMLElement).focus({ preventScroll: true }); });
  document.addEventListener('keydown', (ev) => {
    if (ev.key !== 'Escape' || !state.arrange) return;
    if (checks.classList.contains('open')) setChecks(false);
    else if (isCompact() && selected !== null) choose(null);
  });
  // The sheet's height changes with its fold, its fields and the fonts: the plan follows it and the chosen element is shown again.
  let sheetSize = '';
  new ResizeObserver(() => {
    const size = `${$('props').offsetWidth}x${$('props').offsetHeight}`;
    if (size === sheetSize) return;
    sheetSize = size;
    if (isCompact() && selected !== null && state.arrange) { revealPending = true; renderArrange(); }
  }).observe($('props'));
  compactMq.addEventListener('change', () => { chipsKey = ''; cam = null; refresh(); });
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
  num('p-fc', [0, 2], (e, v) => { e.fc = Math.round(v); });
  num('p-fd', LIMITS.finger, (e, v) => { e.fd = v; });
  num('p-fa1', wide, (e, v) => { e.fa[0] = v; });
  num('p-fa2', wide, (e, v) => { e.fa[1] = v; });
  $('finger-reset').addEventListener('click', () => {
    const e = selectedElem();
    if (e !== undefined) { e.fc = FINGER.count; e.fd = FINGER.dia; e.fa = [null, null]; changed(); }
  });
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
    if (inBox(e)) { e.x = null; e.y = null; if (isCompact()) selected = null; } else { e.x = round1(state.w / 2); e.y = round1(state.l / 2); }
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
    const next = decodeDesign(location.hash);
    if (next === null || (encode(next.state) === encode(state) && next.dropped.length === 0)) return;
    state = next.state;
    gone = next.dropped;
    selected = null;
    cam = null;
    texts();
    refresh();
  });
  window.addEventListener('resize', () => { if (state.arrange) renderArrange(); });
}

wireSetup();
wirePlan();
wireSteppers();
wirePhone();
wireProps();
wireKeys();
texts();
refresh();
