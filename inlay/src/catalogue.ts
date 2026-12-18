// The element catalogue: the devices of tools/inlay_catalogue.py, read from
// src/catalogue.json, and the two free shapes.

import data from './catalogue.json' with { type: 'json' };
import type { Poly } from './geom.ts';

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

export interface CatalogueFile {
  version: number;
  clearance: number;
  elements: CatalogueElement[];
}

export const CATALOGUE = data as unknown as CatalogueFile;
/** The clearance the outlines carry, mm; free shapes get the same. */
export const CLEARANCE = CATALOGUE.clearance;
export const FREE_KINDS = ['rect', 'circle'] as const;
export type FreeKind = (typeof FREE_KINDS)[number];
export const isFree = (kind: string): kind is FreeKind => (FREE_KINDS as readonly string[]).includes(kind);

export const find = (id: string): CatalogueElement | undefined => CATALOGUE.elements.find((e) => e.id === id);
export const outlineOf = (id: string): Poly => (find(id)?.outline ?? []) as Poly;
