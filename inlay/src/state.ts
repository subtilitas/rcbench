// The design: the box, the minimums and the elements, with the rules that
// give an element its outline, its height and its depth, and the text form
// that goes into the URL hash and into localStorage.

import { CATALOGUE, CLEARANCE, type FreeKind, find, isFree } from './catalogue.ts';
import { type Poly, circle, place, rectangle } from './geom.ts';

export const LIMITS = {
  box: [50, 1000],
  floor: [1, 20],
  wall: [1, 20],
  free: [5, 500],
  freeHeight: [1, 300],
  depth: [1, 1000],
} as const;
export const MAX_ELEMENTS = 40;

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
}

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

export const clamp = (v: number, [lo, hi]: readonly [number, number] | readonly number[]): number =>
  Math.min(hi as number, Math.max(lo as number, v));

const FREE_DEFAULT: Record<FreeKind, { w: number; l: number; h: number }> = {
  rect: { w: 60, l: 40, h: 20 },
  circle: { w: 40, l: 40, h: 20 },
};

export function defaultState(): State {
  return { w: 300, l: 200, h: 60, floor: 3, wall: 3, elems: [], arrange: false };
}

export function newElem(uid: number, kind: string): Elem {
  const d = isFree(kind) ? FREE_DEFAULT[kind] : { w: 0, l: 0, h: 0 };
  return { uid, kind, x: null, y: null, rot: 0, depth: null, ...d };
}

/** The pocket outline around the reference point (0, 0), clearance included. */
export function outlineOf(e: Elem): Poly {
  if (e.kind === 'rect') return rectangle(e.w + 2 * CLEARANCE, e.l + 2 * CLEARANCE);
  if (e.kind === 'circle') return circle(e.w / 2 + CLEARANCE);
  return (find(e.kind)?.outline ?? []) as Poly;
}

export const heightOf = (e: Elem): number => (isFree(e.kind) ? e.h : (find(e.kind)?.height ?? 0));

/** The pocket's depth: the set one, else the device's height; at most the slab less the floor. */
export function depthOf(s: Pick<State, 'h' | 'floor'>, e: Elem): number {
  const max = s.h - s.floor;
  return Math.max(Math.min(e.depth ?? heightOf(e), max), Math.min(LIMITS.depth[0], max));
}

export const maxDepth = (s: Pick<State, 'h' | 'floor'>): number => s.h - s.floor;

/** The outline in the box's plan; the outline at the origin while the element is in the tray. */
export const placedOutline = (e: Elem): Poly => place(outlineOf(e), e.x ?? 0, e.y ?? 0, e.rot);

export const inBox = (e: Elem): boolean => e.x !== null && e.y !== null;

// --- text form -----------------------------------------------------------

const n3 = (v: number): string => String(Math.round(v * 1000) / 1000);

/** The design as the hash's text: `box=300,200,60&floor=3&wall=3&e=kind,x,y,rot,depth,w,l,h;...`. */
export function encode(s: State): string {
  const els = s.elems.map((e) => {
    const f = isFree(e.kind);
    return [e.kind, e.x === null ? '' : n3(e.x), e.y === null ? '' : n3(e.y), n3(e.rot), e.depth === null ? '' : n3(e.depth), f ? n3(e.w) : '', f ? n3(e.l) : '', f ? n3(e.h) : ''].join(',');
  });
  return `box=${n3(s.w)},${n3(s.l)},${n3(s.h)}&floor=${n3(s.floor)}&wall=${n3(s.wall)}&e=${els.join(';')}${s.arrange ? '&a=1' : ''}`;
}

const num = (t: string | undefined): number | null => {
  if (t === undefined || t.trim() === '') return null;
  const v = Number(t);
  return Number.isFinite(v) ? v : null;
};

/** The design from the hash's text, or null when it holds no box. Values are clamped, unknown elements dropped. */
export function decode(text: string): State | null {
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
  for (const item of (params.get('e') ?? '').split(';')) {
    if (s.elems.length >= MAX_ELEMENTS) break;
    const f = item.split(',');
    const kind = f[0] ?? '';
    if (!isFree(kind) && find(kind) === undefined) continue;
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
    s.elems.push(e);
  }
  if (s.elems.length === 0) s.arrange = false;
  return s;
}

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
