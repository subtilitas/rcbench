// What a tick of the chooser needs, and its help bubble.
//
// The row of a function shows its purpose and the line "You need". The bubble
// of a function holds what the plain text says beyond the purpose, the variant
// the function sets and the technical data. The bubble of a part holds its
// role from the data file, what it needs and the wires of its supply. What an
// item needs comes from the resolver: the setup with the item alone against
// the base setup, both in the variants of the page, each part in the words of
// PART_PLAIN. Rule-added
// parts that a part of the bench makes unneeded carry that part. No list of
// parts is written twice.

import type { Cond, FunctionId, Lang, OptionKey, PartId, ResolvedPart, Selection, Setup } from '../../contract.ts';
import { FUNCTION_PLAIN, PART_PLAIN, alwaysOn, resolve } from '../core.ts';
import { esc, t, tx } from '../i18n.ts';
import { endName, splitRef } from '../names.ts';
import { variantShort } from './chooser.ts';
import { dataLine } from './data.ts';
import type { View } from './chooser.ts';

/**
 * A bubble in words: its first line says more about the item, then come the lines of `needs`. `data` is the
 * markup of the technical data of a function, the last line; empty for a part, whose role holds it. `need` is the
 * line "You need" of the row of a function; null for a part, whose bubble says what it needs.
 */
export type Help = { id: string; does: string; needs: string[]; data: string; need: string | null };

/** The id of the bubble of the function or the part `id`. */
export const helpId = (kind: 'f' | 'p', id: string): string => `hb-${kind}-${id}`;

/** The parts whose absence a condition asks for: the ids under an odd count of `not`. */
function without(cond: Cond | null, negated = false): PartId[] {
  if (cond === null) return [];
  if ('has' in cond) return negated ? [cond.has] : [];
  if ('opt' in cond) return [];
  if ('not' in cond) return without(cond.not, !negated);
  return ('all' in cond ? cond.all : cond.any).flatMap((c) => without(c, negated));
}

/** A part in everyday words: "PD mini (the power supply of RCbench)", its short name for a part without them. */
function plainPart(view: View, id: PartId): string {
  const text = PART_PLAIN[id] ?? view.catalogue.parts.find((p) => p.id === id)?.short;
  return text ? tx(view.lang, text) : id;
}

/** The name of a part in everyday words, without the brackets that say what it is: "INA3221 add-on board". */
export const plainName = (view: View, id: PartId): string => plainPart(view, id).split(' (')[0] as string;

/**
 * A part in everyday words. A part a rule alone adds carries the parts that make it unneeded: "2 resistors of
 * 2.2kΩ (on the wires of the measuring boards; not needed with the INA3221 add-on board)".
 */
function neededName(view: View, r: ResolvedPart): string {
  const name = plainPart(view, r.part.id);
  if (r.addedBy.some((reason) => reason.kind !== 'rule')) return name;
  const ids = new Set<PartId>();
  for (const reason of r.addedBy) {
    if (reason.kind !== 'rule') continue;
    const rule = view.catalogue.rules.find((x) => x.id === reason.id);
    for (const id of without(rule?.when ?? null)) ids.add(id);
  }
  if (ids.size === 0) return name;
  const spare = t(view.lang, 'hWithout', { x: [...ids].map((id) => plainName(view, id)).join(t(view.lang, 'or')) });
  return name.endsWith(')') ? `${name.slice(0, -1)}; ${spare})` : `${name} (${spare})`;
}

/** The setup of `selection` in the variants of the page, or null when the resolver throws. */
function setupOf(view: View, selection: Omit<Selection, 'options'>): Setup | null {
  try {
    return resolve(view.catalogue, { ...selection, options: { ...view.options } });
  } catch {
    return null;
  }
}

const BASE = new WeakMap<View['catalogue'], Map<string, ReadonlySet<PartId>>>();

/** The parts of the base setup in the variants of the page, resolved once per catalogue and set of variants. */
function baseOf(view: View): ReadonlySet<PartId> {
  let byOptions = BASE.get(view.catalogue);
  if (!byOptions) {
    byOptions = new Map();
    BASE.set(view.catalogue, byOptions);
  }
  const key = JSON.stringify(view.options);
  let ids = byOptions.get(key);
  if (!ids) {
    ids = new Set((setupOf(view, { functions: [], owned: [] })?.parts ?? []).map((r) => r.part.id));
    byOptions.set(key, ids);
  }
  return ids;
}

/** The parts the item brings beyond the base setup, in everyday words. `self` is left out. Empty when there is none. */
function neededParts(view: View, setup: Setup, self: PartId | null): string {
  const before = baseOf(view);
  return setup.parts.filter((r) => !before.has(r.part.id) && r.part.id !== self).map((r) => neededName(view, r)).join(', ');
}

/** The line "You need" of a row. `parts` is the list in words; without one it says that nothing else is needed. */
export const needLine = (lang: Lang, parts: string): string => `${t(lang, 'need')}${parts || t(lang, 'needNone')}.`;

/** The first letter in upper case: "supply, 3.3V" gives "Supply, 3.3V". */
const upper = (lang: Lang, s: string): string => s.charAt(0).toLocaleUpperCase(lang) + s.slice(1);

/**
 * The supply wires of a part in the setup with it, each with its note: the logic supply ("Supply, 3.3V:
 * IOmcu 3V3 (pad 36).") and the power input ("PD in: T-plug OUT, USB-C socket."), the wires of class logic and power that
 * end on the part.
 */
function supplyLines(view: View, setup: Setup, id: PartId): string[] {
  const { lang, catalogue } = view;
  const ctx = { lang, catalogue, options: view.options };
  const out: string[] = [];
  for (const w of setup.wires) {
    if ((w.cls !== 'logic' && w.cls !== 'power') || w.b === null || splitRef(w.b)[0] !== id) continue;
    out.push(`${upper(lang, tx(lang, w.signal))}: ${endName(w.a, ctx)}.${w.note ? ` ${tx(lang, w.note)}` : ''}`);
  }
  return out;
}

/** The line of technical data of function `id`. `data.ts` fills it when the data loads after the page is drawn. */
export const dataRow = (id: FunctionId, text: string): string => `<p class="data" data-d="${esc(id)}">${esc(text)}</p>`;

/** The bubble of a function with a tick. Null for a function every setup runs and for an unknown id. */
export function functionHelp(view: View, id: FunctionId): Help | null {
  const fn = view.catalogue.functions.find((f) => f.id === id);
  if (!fn || alwaysOn(view.catalogue, fn)) return null;
  const plain = FUNCTION_PLAIN[id];
  const setup = setupOf(view, { functions: [id], owned: [] });
  if (!plain || !setup) return null;
  const { lang } = view;
  const variants = Object.entries(fn.forces ?? {}).map(([key, value]) => variantShort(lang, key as OptionKey, value));
  return {
    id: helpId('f', id),
    does: tx(lang, plain.more),
    needs: variants.length > 0 ? [t(lang, 'hVar', { x: variants.join(', ') })] : [],
    data: dataRow(id, dataLine(lang, id)),
    need: needLine(lang, neededParts(view, setup, null)),
  };
}

/** The bubble of a part under "Parts you own". Null for a part without a tick there and for an unknown id. */
export function partHelp(view: View, id: PartId): Help | null {
  const part = view.catalogue.parts.find((p) => p.id === id);
  if (!part || !part.selectable || part.testObject === true) return null;
  const setup = setupOf(view, { functions: [], owned: [id] });
  if (!setup) return null;
  const does = part.role ? tx(view.lang, part.role) : tx(view.lang, part.name);
  const parts = neededParts(view, setup, id);
  const first = parts ? `${t(view.lang, 'gNeeds')}${parts}.` : t(view.lang, 'hNone');
  return { id: helpId('p', id), does, needs: [first, ...supplyLines(view, setup, id)], data: '', need: null };
}

/** The bubble as markup. Hidden until its tick has the keyboard focus, or its mark the pointer or a tap. */
export function bubble(help: Help): string {
  return `<div class="bubble" id="${esc(help.id)}" role="tooltip">`
    + [help.does, ...help.needs].map((line) => `<p>${esc(line)}</p>`).join('')
    + help.data
    + '</div>';
}
