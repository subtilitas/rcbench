// The element catalogue: the devices of tools/inlay_catalogue.py, read from
// src/catalogue.json, and the two free shapes.

import data from './catalogue.json' with { type: 'json' };
import type { Poly } from './geom.ts';

/**
 * One device of the catalogue: its id, names, source files, outline and size in mm, and the notes
 * the page shows.
 */
export interface CatalogueElement {
  id: string;
  name: { en: string; de: string };
  files: string[];
  /** The parts the element's outline and height include. */
  includes: string[];
  source: string;
  height: number;
  size: [number, number];
  notes: string[];
  outline: [number, number][];
}

/**
 * The shape of `catalogue.json`: the format version, the clearance in mm that every outline
 * carries, and the elements.
 */
export interface CatalogueFile {
  version: number;
  clearance: number;
  elements: CatalogueElement[];
}

/**
 * The catalogue file `catalogue.json`, written by tools/inlay_catalogue.py from the CAD models: the
 * clearance and the elements.
 */
export const CATALOGUE = data as unknown as CatalogueFile;
/** The clearance the outlines carry, mm; free shapes get the same. */
export const CLEARANCE = CATALOGUE.clearance;
/** The kinds of a free shape, which the user sizes: a rectangle or a circle. */
export const FREE_KINDS = ['rect', 'circle'] as const;
/** A kind of a free shape: `rect` or `circle`. */
export type FreeKind = (typeof FREE_KINDS)[number];
/** Tells whether an element kind is a free shape and not a catalogue device. */
export const isFree = (kind: string): kind is FreeKind => (FREE_KINDS as readonly string[]).includes(kind);

/** The catalogue element with `id`, or undefined when the catalogue holds none. */
export const find = (id: string): CatalogueElement | undefined => CATALOGUE.elements.find((e) => e.id === id);
/**
 * The outline of the catalogue element `id`, in mm around its reference point; empty when the id is
 * unknown.
 */
export const outlineOf = (id: string): Poly => (find(id)?.outline ?? []) as Poly;
