// From a design to its solid, its checks and its files.

import { type Issue, type Placed, checkLayout } from './checks.ts';
import { type Face, type Pocket, buildSlab, pocketArea } from './solid.ts';
import { type State, depthOf, inBox, placedOutline } from './state.ts';
import { writeStep } from './step.ts';
import { writeStl } from './stl.ts';

/** The elements that sit in the box. */
export const placedElems = (s: State) => s.elems.filter(inBox);

/**
 * The faults of the design: elements outside the box, overlapping, or closer than the wall setting.
 */
export function layoutIssues(s: State): Issue[] {
  const items: Placed[] = placedElems(s).map((e) => ({ uid: e.uid, poly: placedOutline(e) }));
  return checkLayout(s.w, s.l, items, s.wall);
}

/** The pocket of each element in the box: its outline in the plan and its depth in mm. */
export function pockets(s: State): Pocket[] {
  return placedElems(s).map((e) => ({ poly: placedOutline(e), depth: depthOf(s, e) }));
}

/** The planar faces of the slab with its pockets, as the STEP and STL writers take them. */
export const faces = (s: State): Face[] => buildSlab(s.w, s.l, s.h, pockets(s));

/** Volume of the slab less its pockets, mm3. */
export const volume = (s: State): number => s.w * s.l * s.h - pockets(s).reduce((v, p) => v + pocketArea(p) * p.depth, 0);

/**
 * The design as the text of an ISO 10303-21 STEP file; `name` goes into the header and `time` is
 * the ISO 8601 time stamp without zone, now by default.
 */
export const stepFile = (s: State, name: string, time = new Date().toISOString().slice(0, 19)): string => writeStep(faces(s), { name, time });
/** The design as the bytes of a binary STL file, in mm. */
export const stlFile = (s: State): Uint8Array => writeStl(faces(s), 'rcbench inlay creator');
