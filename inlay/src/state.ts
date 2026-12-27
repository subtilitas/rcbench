// The design: the box, the minimums and the elements, with the rules that
// give an element its outline, its height and its depth, and the text form
// that goes into the URL hash and into localStorage.

import { CATALOGUE, CLEARANCE, type FreeKind, find, isFree } from './catalogue.ts';
import { FINGER, defaultAngles, rayExit, withHoles } from './fingers.ts';
import { type Poly, type Pt, circle, place, rectangle } from './geom.ts';

/**
 * The ranges of the inputs in mm: the box, the floor, the wall, the size of a free shape, the
 * finger hole diameter, the height of a free shape and a pocket's depth.
 */
export const LIMITS = {
  box: [50, 1000],
  floor: [1, 20],
  wall: [1, 20],
  free: [5, 500],
  finger: FINGER.diaLimits,
  freeHeight: [1, 300],
  depth: [1, 1000],
} as const;
/** The most elements a design holds; a link with more is cut at this number. */
export const MAX_ELEMENTS = 40;

/**
 * An element of the design: its kind, its place (null while it waits in the tray), its rotation,
 * its depth, the size of a free shape and its finger holes.
 */
export interface Elem {
  uid: number;
  kind: string;
  /** The reference point (the center of the footprint) from the box's lower-left inner corner; null while in the tray. */
  x: number | null;
  y: number | null;
  /** Degrees, counter-clockwise seen from above. */
  rot: number;
  /** Pocket depth in mm; null: as deep as the device is tall. */
  depth: number | null;
  /** Free shapes: width (diameter of a circle), length, height in mm. */
  w: number;
  l: number;
  h: number;
  /** Finger holes: how many (0 to 2), their diameter in mm, and the angle of each in degrees in the element's own frame (null: the default place). */
  fc: number;
  fd: number;
  fa: [number | null, number | null];
}

/**
 * The design: the box's inner size, the least floor and wall in mm, the elements and whether the
 * arrange screen is open.
 */
export interface State {
  w: number;
  l: number;
  h: number;
  floor: number;
  wall: number;
  elems: Elem[];
  /** The arrange screen is open. */
  arrange: boolean;
}

/** Limits `v` to the range `[lo, hi]`. */
export const clamp = (v: number, [lo, hi]: readonly [number, number] | readonly number[]): number =>
  Math.min(hi as number, Math.max(lo as number, v));

const FREE_DEFAULT: Record<FreeKind, { w: number; l: number; h: number }> = {
  rect: { w: 60, l: 40, h: 20 },
  circle: { w: 40, l: 40, h: 20 },
};

/** The design of a new visit: a box of 300 x 200 x 60mm, floor and wall 3mm, no element. */
export function defaultState(): State {
  return { w: 300, l: 200, h: 60, floor: 3, wall: 3, elems: [], arrange: false };
}

/**
 * A new element of `kind` with the uid `uid`: in the tray, not turned, as deep as the device, with
 * the default size of a free shape and the default finger holes.
 */
export function newElem(uid: number, kind: string): Elem {
  const d = isFree(kind) ? FREE_DEFAULT[kind] : { w: 0, l: 0, h: 0 };
  return { uid, kind, x: null, y: null, rot: 0, depth: null, ...d, fc: FINGER.count, fd: FINGER.dia, fa: [null, null] };
}

/** The device's outline around the reference point (0, 0), clearance included, without finger holes. */
export function baseOutline(e: Elem): Poly {
  if (e.kind === 'rect') return rectangle(e.w + 2 * CLEARANCE, e.l + 2 * CLEARANCE);
  if (e.kind === 'circle') return circle(e.w / 2 + CLEARANCE);
  return (find(e.kind)?.outline ?? []) as Poly;
}

/** The angle of each of the element's finger holes, degrees in its own frame: the typed one or the default. */
export function fingerAngles(e: Elem): [number, number] {
  const d = defaultAngles(baseOutline(e));
  return [e.fa[0] ?? d[0], e.fa[1] ?? d[1]];
}

/** The centers of the finger holes on the device's outline, in the element's own frame. */
export function fingerCenters(e: Elem): Pt[] {
  const base = baseOutline(e);
  const a = fingerAngles(e);
  const n = Math.max(0, Math.min(2, Math.round(e.fc)));
  return a.slice(0, n).map((deg) => rayExit(base, deg));
}

const outlines = new Map<string, Poly>();

/** The pocket's opening around the reference point (0, 0): the outline and its finger holes. */
export function outlineOf(e: Elem): Poly {
  const base = baseOutline(e);
  if (e.fc <= 0) return base;
  const key = `${e.kind}|${e.w}|${e.l}|${e.fc}|${e.fd}|${fingerAngles(e).join(',')}`;
  let out = outlines.get(key);
  if (out === undefined) {
    out = withHoles(base, fingerCenters(e), e.fd);
    if (outlines.size > 400) outlines.clear();
    outlines.set(key, out);
  }
  return out;
}

/**
 * The height of the device in mm: the size set for a free shape, the catalogue's for a device; 0
 * for an unknown kind.
 */
export const heightOf = (e: Elem): number => (isFree(e.kind) ? e.h : (find(e.kind)?.height ?? 0));

/** The pocket's depth: the set one, else the device's height; at most the slab less the floor. */
export function depthOf(s: Pick<State, 'h' | 'floor'>, e: Elem): number {
  const max = s.h - s.floor;
  return Math.max(Math.min(e.depth ?? heightOf(e), max), Math.min(LIMITS.depth[0], max));
}

/** The deepest a pocket goes in mm: the slab's height less the floor. */
export const maxDepth = (s: Pick<State, 'h' | 'floor'>): number => s.h - s.floor;

/** The outline in the box's plan; the outline at the origin while the element is in the tray. */
export const placedOutline = (e: Elem): Poly => place(outlineOf(e), e.x ?? 0, e.y ?? 0, e.rot);

/** The finger holes' centers in the plan, for the drawing. */
export const placedHoles = (e: Elem, x: number, y: number): Pt[] => place(fingerCenters(e), x, y, e.rot);

/** Tells whether the element has a place in the box and is not in the tray. */
export const inBox = (e: Elem): boolean => e.x !== null && e.y !== null;

// --- text form -----------------------------------------------------------

const n3 = (v: number): string => String(Math.round(v * 1000) / 1000);

/** The design as the hash's text: `box=300,200,60&floor=3&wall=3&e=kind,x,y,rot,depth,w,l,h;...`. */
export function encode(s: State): string {
  const els = s.elems.map((e) => {
    const f = isFree(e.kind);
    const fields = [e.kind, e.x === null ? '' : n3(e.x), e.y === null ? '' : n3(e.y), n3(e.rot), e.depth === null ? '' : n3(e.depth), f ? n3(e.w) : '', f ? n3(e.l) : '', f ? n3(e.h) : ''];
    // The finger holes follow only when they are not the default: count, diameter, the two angles.
    if (e.fc !== FINGER.count || e.fd !== FINGER.dia || e.fa[0] !== null || e.fa[1] !== null) fields.push(String(e.fc), n3(e.fd), e.fa[0] === null ? '' : n3(e.fa[0]), e.fa[1] === null ? '' : n3(e.fa[1]));
    return fields.join(',');
  });
  return `box=${n3(s.w)},${n3(s.l)},${n3(s.h)}&floor=${n3(s.floor)}&wall=${n3(s.wall)}&e=${els.join(';')}${s.arrange ? '&a=1' : ''}`;
}

const num = (t: string | undefined): number | null => {
  if (t === undefined || t.trim() === '') return null;
  const v = Number(t);
  return Number.isFinite(v) ? v : null;
};

/** The names of kinds that left the catalogue, in English and German. A dropped kind outside this table shows as its id. */
const RETIRED: Readonly<Record<string, readonly [string, string]>> = { c6147: ['C6-1.47 node', 'C6-1.47-Modul'] };

/** The name of a dropped kind in a language, for the notice. */
export function droppedName(kind: string, lang: 'en' | 'de'): string {
  return RETIRED[kind]?.[lang === 'de' ? 1 : 0] ?? kind.slice(0, 40);
}

/** A decoded design and the kinds of the elements the text named that the catalogue does not hold, one entry per element. */
export interface Decoded { state: State; dropped: string[] }

/** The design from the hash's text, or null when it holds no box. Values are clamped, unknown elements dropped. */
export function decode(text: string): State | null {
  return decodeDesign(text)?.state ?? null;
}

/** `decode` with the kinds it dropped because the catalogue does not hold them. Elements past the limit are not listed. */
export function decodeDesign(text: string): Decoded | null {
  const params = new Map<string, string>();
  for (const part of text.replace(/^#/, '').split('&')) {
    const i = part.indexOf('=');
    if (i > 0) params.set(part.slice(0, i), part.slice(i + 1));
  }
  const box = (params.get('box') ?? '').split(',').map(num);
  if (box.length !== 3 || box.some((v) => v === null)) return null;
  const d = defaultState();
  const s: State = {
    ...d,
    w: clamp(box[0] as number, LIMITS.box),
    l: clamp(box[1] as number, LIMITS.box),
    h: clamp(box[2] as number, LIMITS.box),
    floor: clamp(num(params.get('floor')) ?? d.floor, LIMITS.floor),
    wall: clamp(num(params.get('wall')) ?? d.wall, LIMITS.wall),
    arrange: params.get('a') === '1',
  };
  let uid = 1;
  const dropped: string[] = [];
  for (const item of (params.get('e') ?? '').split(';')) {
    if (s.elems.length >= MAX_ELEMENTS) break;
    if (item === '') continue;
    const f = item.split(',');
    const kind = f[0] ?? '';
    if (!isFree(kind) && find(kind) === undefined) { dropped.push(kind); continue; }
    const e = newElem(uid++, kind);
    const x = num(f[1]);
    const y = num(f[2]);
    if (x !== null && y !== null) { e.x = x; e.y = y; }
    e.rot = num(f[3]) ?? 0;
    const depth = num(f[4]);
    e.depth = depth === null ? null : clamp(depth, LIMITS.depth);
    if (isFree(kind)) {
      e.w = clamp(num(f[5]) ?? e.w, LIMITS.free);
      e.l = kind === 'circle' ? e.w : clamp(num(f[6]) ?? e.l, LIMITS.free);
      e.h = clamp(num(f[7]) ?? e.h, LIMITS.freeHeight);
    }
    const fc = num(f[8]);
    if (fc !== null) e.fc = Math.max(0, Math.min(2, Math.round(fc)));
    e.fd = clamp(num(f[9]) ?? FINGER.dia, LIMITS.finger);
    e.fa = [num(f[10]), num(f[11])];
    s.elems.push(e);
  }
  if (s.elems.length === 0) s.arrange = false;
  return { state: s, dropped };
}

/** Every kind a design may hold: the catalogue ids and the two free shapes. */
export const KINDS: readonly string[] = [...CATALOGUE.elements.map((e) => e.id), 'rect', 'circle'];

/** Set how many elements of a kind the design holds: new ones wait in the tray, removed ones are the tray's first, then the last added. */
export function setCount(s: State, kind: string, n: number): void {
  const mine = s.elems.filter((e) => e.kind === kind);
  const total = s.elems.length - mine.length;
  const want = Math.max(0, Math.min(n, MAX_ELEMENTS - total));
  let next = s.elems.reduce((m, e) => Math.max(m, e.uid), 0) + 1;
  while (mine.length < want) {
    const e = newElem(next++, kind);
    s.elems.push(e);
    mine.push(e);
  }
  while (mine.length > want) {
    const pick = [...mine].reverse().find((e) => !inBox(e)) ?? (mine[mine.length - 1] as Elem);
    s.elems = s.elems.filter((e) => e !== pick);
    mine.splice(mine.indexOf(pick), 1);
  }
}

/** The file name stem of an export: `inlay-300x200x60`. */
export const fileStem = (s: Pick<State, 'w' | 'l' | 'h'>): string => `inlay-${n3(s.w)}x${n3(s.l)}x${n3(s.h)}`;
