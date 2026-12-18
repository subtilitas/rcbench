// From a design to its solid, its checks and its files.

import { type Issue, type Placed, checkLayout } from './checks.ts';
import { type Face, type Pocket, buildSlab, pocketArea } from './solid.ts';
import { type State, depthOf, inBox, placedOutline } from './state.ts';
import { writeStep } from './step.ts';
import { writeStl } from './stl.ts';

/** The elements that sit in the box. */
export const placedElems = (s: State) => s.elems.filter(inBox);

export function layoutIssues(s: State): Issue[] {
  const items: Placed[] = placedElems(s).map((e) => ({ uid: e.uid, poly: placedOutline(e) }));
  return checkLayout(s.w, s.l, items, s.wall);
}

export function pockets(s: State): Pocket[] {
  return placedElems(s).map((e) => ({ poly: placedOutline(e), depth: depthOf(s, e) }));
}

export const faces = (s: State): Face[] => buildSlab(s.w, s.l, s.h, pockets(s));

/** Volume of the slab less its pockets, mm3. */
export const volume = (s: State): number => s.w * s.l * s.h - pockets(s).reduce((v, p) => v + pocketArea(p) * p.depth, 0);

export const stepFile = (s: State, name: string, time = new Date().toISOString().slice(0, 19)): string => writeStep(faces(s), { name, time });
export const stlFile = (s: State): Uint8Array => writeStl(faces(s), 'rcbench inlay creator');
