// Groups of functions by the bench hardware they need, and the effect of
// taking a function or a part out of a selection.
//
// A test object is no part of a group and no part that leaves by a removal:
// it is in a setup while a chosen function drives it.
//
// Pure, like the resolver: no I/O, no clock, no random number, no global
// state. Every result is derived from the catalogue through `resolve`; no
// group and no effect is listed by hand. Output arrays are in catalogue order.

import type {
  Catalogue, Cond, Fn, FunctionId, OptionKey, Options, PartId, Selection, Setup,
} from '../contract.ts';
import { DEFAULT_OPTIONS, OPTION_KEYS, OPTION_VALUES, fnNeeds, resolve } from './resolve.ts';

/** A needed part that exists as one of several boards. */
export type GroupVariant = { part: PartId; option: OptionKey; values: string[] };

/**
 * The functions that need the same set of parts beyond the base setup.
 *
 * - `parts`: that set, bench hardware only. Empty for the functions that
 *   need no part beyond the base setup.
 * - `variants`: parts of the set that are one of several boards.
 * - `also`: parts the rules add to the set under every variant. No test object.
 *   The parts a function of the group takes by an option value (`needsBy`) are no extras.
 * - `oneOf`: parts the rules add under some variants only, one entry per
 *   distinct set. An empty entry is a variant that adds no part. Empty when
 *   every variant adds the same parts.
 */
export type Group = {
  key: string;
  parts: PartId[];
  functions: FunctionId[];
  variants: GroupVariant[];
  also: PartId[];
  oneOf: PartId[][];
};

/** A variant that takes another value: `from` and `to` are values of the option. */
export type OptionChange = { key: OptionKey; from: string; to: string };

/**
 * Why a part does not leave the setup:
 * - `unknown`: the catalogue holds no part of this id.
 * - `base`: the part belongs to the base setup.
 * - `absent`: the part is not in the setup of the selection.
 * - `testObject`: the part is a test object; it leaves when no chosen function drives it.
 * - `held`: a rule adds the part and no removal of a part and no other variant ends it.
 */
export type Refusal = 'unknown' | 'base' | 'testObject' | 'absent' | 'held';

/**
 * What removing one part does to a selection.
 *
 * - `selection`: the selection without the part. With a refusal it is the
 *   selection as given, reduced to known ids.
 * - `functionsOff`: functions the setup runs before and not after. `chosen`
 *   is true for a function of the visitor's own selection.
 * - `functionsOn`: functions the setup runs after and not before: a part the
 *   rules add, or a variant that changes, runs them.
 * - `partsOut`: other parts that leave with it.
 * - `partsIn`: parts the rules add once it is gone.
 * - `partsKept`: parts of a function that goes off which stay, as owned parts.
 * - `objectsOut`: test objects that leave: no function that drives them stays.
 * - `options`: variants of the setup that change.
 *
 * The part lists hold bench hardware only.
 */
export type Removal = {
  part: PartId;
  refused: Refusal | null;
  selection: Selection;
  functionsOff: Array<{ id: FunctionId; chosen: boolean }>;
  functionsOn: FunctionId[];
  partsOut: PartId[];
  partsIn: PartId[];
  partsKept: PartId[];
  objectsOut: PartId[];
  options: OptionChange[];
};

/**
 * What taking one function out of the visitor's own selection does.
 *
 * - `changed`: false when the function is not in the own selection.
 * - `stillOn`: the setup runs the function without the tick.
 * - `functionsOff`: other functions that go off with it.
 * - `partsOut`: parts that leave. `partsIn`: parts the rules add.
 * - `partsStay`: parts of the function that stay in the setup.
 * - `objectsOut`: test objects that leave.
 *
 * The part lists hold bench hardware only.
 */
export type Deselect = {
  fn: FunctionId;
  changed: boolean;
  selection: Selection;
  stillOn: boolean;
  functionsOff: FunctionId[];
  partsOut: PartId[];
  partsIn: PartId[];
  partsStay: PartId[];
  objectsOut: PartId[];
};

/** The parts of the base setup: every setup holds them. */
export function baseParts(catalogue: Catalogue): PartId[] {
  return catalogue.parts.filter((p) => p.locked).map((p) => p.id);
}

/** The test objects of a catalogue: what a visitor connects and tests. */
export function testObjects(catalogue: Catalogue): PartId[] {
  return catalogue.parts.filter((p) => p.testObject === true).map((p) => p.id);
}

/**
 * True for a function every setup runs: it needs no part beyond the base
 * setup and drives no test object. A selection does not hold such a function.
 */
export function alwaysOn(catalogue: Catalogue, fn: Fn): boolean {
  const base = baseParts(catalogue);
  return fn.drives === undefined && fn.needs.every((id) => base.includes(id));
}

/**
 * The function that drives test object `id`, needs no part beyond the base
 * setup and forces no option. A selection that holds it keeps the test object
 * connected and changes no variant.
 */
export function plainDrive(catalogue: Catalogue, id: PartId): FunctionId | null {
  const base = baseParts(catalogue);
  const fn = catalogue.functions.find((f) => f.drives === id && f.forces === undefined && f.needs.every((p) => base.includes(p)));
  return fn ? fn.id : null;
}

/**
 * The setups of function `fn` alone under every combination of the options the visitor can set. The walk starts
 * at the defaults and changes 1 visible option at a time: an option the setup does not show has no effect on it,
 * so a hidden option keeps its default. The walk visits the combinations of the visible options only.
 */
export function reachable(catalogue: Catalogue, fn: FunctionId): Setup[] {
  const out: Setup[] = [];
  const seen = new Set<string>();
  const queue: Options[] = [{ ...DEFAULT_OPTIONS }];
  while (queue.length > 0) {
    const options = queue.pop() as Options;
    const key = OPTION_KEYS.map((k) => options[k]).join(',');
    if (seen.has(key)) continue;
    seen.add(key);
    const setup = resolve(catalogue, { functions: [fn], owned: [], options });
    out.push(setup);
    for (const option of setup.options) {
      if (!option.visible) continue;
      for (const value of OPTION_VALUES[option.key] as ReadonlyArray<string>) {
        if (value !== options[option.key]) queue.push({ ...options, [option.key]: value } as Options);
      }
    }
  }
  return out;
}

function partIds(setup: Setup): PartId[] {
  return setup.parts.map((p) => p.part.id);
}

/**
 * The groups of a catalogue. Each function is in exactly one group. Order:
 * the group without a part first, then by the count of parts, then by the
 * catalogue position of the parts. A part id the catalogue does not hold
 * sorts after every known part.
 */
export function groups(catalogue: Catalogue): Group[] {
  const base = new Set(baseParts(catalogue));
  const position = new Map<PartId, number>();
  for (const part of catalogue.parts) position.set(part.id, position.size);
  for (const fn of catalogue.functions) {
    for (const id of fn.needs) if (!position.has(id)) position.set(id, position.size);
  }
  const at = (id: PartId): number => position.get(id) as number;

  const byKey = new Map<string, Group>();
  for (const fn of catalogue.functions) {
    const parts = [...new Set(fn.needs)].filter((id) => !base.has(id)).sort((a, b) => at(a) - at(b));
    const key = parts.join('+');
    const group = byKey.get(key);
    if (group) group.functions.push(fn.id);
    else byKey.set(key, { key, parts, functions: [fn.id], variants: [], also: [], oneOf: [] });
  }

  for (const group of byKey.values()) {
    for (const id of group.parts) {
      const part = catalogue.parts.find((p) => p.id === id);
      const values = part?.variantName ? Object.keys(part.variantName.names) : [];
      if (part?.variantName && values.length > 1) group.variants.push({ part: id, option: part.variantName.option, values });
    }
    // What the rules add: the setup of each function alone, under every
    // combination of variants, without the base parts, the group's parts and
    // the test objects.
    // The parts a function takes by the value of an option (`needsBy`) are its own, not what a rule adds.
    const byOption = catalogue.functions.filter((f) => group.functions.includes(f.id)).flatMap((f) => Object.values(f.needsBy?.parts ?? {}).flat());
    const named = new Set([...group.parts, ...testObjects(catalogue), ...byOption]);
    const extras = new Map<string, PartId[]>();
    for (const fn of group.functions) {
      for (const setup of reachable(catalogue, fn)) {
        const extra = partIds(setup).filter((id) => !base.has(id) && !named.has(id));
        extras.set(extra.join('+'), extra);
      }
    }
    const all = [...extras.values()];
    group.also = (all[0] as PartId[]).filter((id) => all.every((extra) => extra.includes(id)));
    if (all.length > 1) group.oneOf = all.map((extra) => extra.filter((id) => !group.also.includes(id)));
  }

  return [...byKey.values()].sort((a, b) => {
    if (a.parts.length !== b.parts.length) return a.parts.length - b.parts.length;
    return a.parts.reduce((d, id, i) => d || at(id) - at(b.parts[i] as PartId), 0);
  });
}

/** The selection reduced to what the resolver accepts: known ids in catalogue order, valid option values. */
function own(catalogue: Catalogue, selection: Selection, setup: Setup): Selection {
  const options: Record<string, string> = { ...DEFAULT_OPTIONS };
  const given: unknown = typeof selection === 'object' && selection !== null ? selection.options : undefined;
  if (typeof given === 'object' && given !== null) {
    for (const key of OPTION_KEYS) {
      const value = (given as Record<string, unknown>)[key];
      if ((OPTION_VALUES[key] as ReadonlyArray<unknown>).includes(value)) options[key] = value as string;
    }
  }
  return {
    functions: setup.functions.filter((f) => f.chosen).map((f) => f.fn.id),
    owned: catalogue.parts.filter((p) => setup.parts.some((r) => r.ownedTick && r.part.id === p.id)).map((p) => p.id),
    options: options as Options,
  };
}

function enabled(setup: Setup): Set<FunctionId> {
  return new Set(setup.functions.filter((f) => f.enabled).map((f) => f.fn.id));
}

/** Variants that both setups show and that differ. */
function optionChanges(before: Setup, after: Setup): OptionChange[] {
  const out: OptionChange[] = [];
  for (const a of after.options) {
    const b = before.options.find((o) => o.key === a.key);
    if (b && a.visible && b.visible && a.value !== b.value) out.push({ key: a.key, from: b.value, to: a.value });
  }
  return out;
}

/** The parts and the variants a condition reads, at any depth. */
function atoms(cond: Cond, parts: Set<PartId>, keys: Set<OptionKey>): void {
  if ('has' in cond) parts.add(cond.has);
  else if ('opt' in cond) keys.add(cond.opt);
  else if ('not' in cond) atoms(cond.not, parts, keys);
  else for (const member of 'all' in cond ? cond.all : cond.any) atoms(member, parts, keys);
}

/**
 * The effect of removing part `partId` from the setup of `selection`.
 *
 * The part leaves the owned parts. Every chosen function that needs it leaves
 * the selection; the other parts of such a function stay as owned parts where
 * the catalogue lets a visitor own them, and its test object stays connected
 * through the function that drives it without a further part. A test object
 * itself is refused. Where a rule still adds the part,
 * the smallest change of what the rule reads releases it: another value of a
 * variant, else the removal of a part. A variant that a function forces
 * changes with a part of that function. No part comes in except by a rule,
 * so a rule on the absence of a part holds its part.
 *
 * Adding the part and the selectable parts of `partsOut` back as owned parts,
 * with the variants of the setup before, gives the functions of that setup
 * when every part a function needs is selectable.
 */
export function removalEffect(catalogue: Catalogue, selection: Selection, partId: PartId): Removal {
  const before = resolve(catalogue, selection);
  const start = own(catalogue, selection, before);
  const refuse = (refused: Refusal): Removal => ({
    part: partId, refused, selection: start, functionsOff: [], functionsOn: [], partsOut: [], partsIn: [],
    partsKept: [], objectsOut: [], options: [],
  });
  const part = catalogue.parts.find((p) => p.id === partId);
  if (!part) return refuse('unknown');
  if (part.locked) return refuse('base');
  if (part.testObject === true) return refuse('testObject');
  if (!before.parts.some((r) => r.part.id === partId)) return refuse('absent');

  const locked = new Set(baseParts(catalogue));
  const selectable = new Set(catalogue.parts.filter((p) => p.selectable).map((p) => p.id));
  const fns = new Map(catalogue.functions.map((f) => [f.id, f]));
  /** The parts function `id` needs under `options`. */
  const needsOf = (id: FunctionId, options: Record<OptionKey, string>): PartId[] => fnNeeds(fns.get(id) as Fn, options);
  const drives = new Map(catalogue.functions.map((f) => [f.id, f.drives]));
  const objects = new Set(testObjects(catalogue));
  /** The selection without the parts of `gone`, under `options`. */
  const without = (gone: Set<PartId>, options: Record<OptionKey, string>): Selection => {
    const stay = new Set(start.functions.filter((id) => !needsOf(id, options).some((p) => gone.has(p))));
    const kept = new Set(start.owned);
    const freed = new Set<PartId>();
    for (const id of start.functions) {
      if (stay.has(id)) continue;
      for (const p of needsOf(id, options)) if (selectable.has(p)) kept.add(p);
      const object = drives.get(id);
      if (object !== undefined) freed.add(object);
    }
    // The test object of a function that goes off stays connected: by a
    // function that stays and drives it, else by the tick of its plain drive.
    for (const object of freed) {
      if ([...stay].some((id) => drives.get(id) === object)) continue;
      const plain = plainDrive(catalogue, object);
      if (plain !== null) stay.add(plain);
    }
    return {
      functions: catalogue.functions.map((f) => f.id).filter((id) => stay.has(id)),
      owned: catalogue.parts.map((p) => p.id).filter((id) => kept.has(id) && !gone.has(id)),
      options: { ...options } as Options,
    };
  };

  // A part of `gone` that is still present is there by a rule. The search
  // changes what the rules of such parts read: a variant gets another value,
  // or a part leaves. The resolver decides whether a change releases the
  // part. The search is breadth first, variants before parts, so the result
  // is a smallest set of changes. A state is tried once; the states are the
  // sets of parts times the values of the variants, so the search ends.
  type State = { gone: Set<PartId>; options: Record<OptionKey, string> };
  const stateKey = (state: State): string => `${[...state.gone].sort().join(',')}|${OPTION_KEYS.map((k) => state.options[k]).join(',')}`;
  const first: State = { gone: new Set([partId]), options: { ...start.options } };
  const queue: State[] = [first];
  const seen = new Set<string>([stateKey(first)]);
  const enqueue = (state: State): void => {
    const key = stateKey(state);
    if (seen.has(key)) return;
    seen.add(key);
    queue.push(state);
  };
  let next: Selection | null = null;
  for (let state = queue.shift(); state !== undefined && next === null; state = queue.shift()) {
    const { gone, options } = state;
    const candidate = without(gone, options);
    const setup = resolve(catalogue, candidate);
    const stuck = setup.parts.filter((r) => gone.has(r.part.id));
    if (stuck.length === 0) {
      next = candidate;
      break;
    }
    const parts = new Set<PartId>();
    const keys = new Set<OptionKey>();
    for (const held of stuck) {
      for (const reason of held.addedBy) {
        const rule = reason.kind === 'rule' ? catalogue.rules.find((r) => r.id === reason.id) : undefined;
        if (rule) atoms(rule.when, parts, keys);
      }
    }
    for (const key of keys) {
      const option = setup.options.find((o) => o.key === key) as Setup['options'][number];
      if (option.forcedBy !== null) {
        // A variant a function forces changes when that function goes off with one of its parts.
        for (const id of needsOf(option.forcedBy, options)) parts.add(id);
        continue;
      }
      for (const value of OPTION_VALUES[key] as ReadonlyArray<string>) {
        if (value !== option.value) enqueue({ gone, options: { ...options, [key]: value } });
      }
    }
    for (const id of parts) {
      if (!locked.has(id) && !objects.has(id) && !gone.has(id) && setup.parts.some((r) => r.part.id === id)) {
        enqueue({ gone: new Set([...gone, id]), options });
      }
    }
  }
  if (next === null) return refuse('held');
  const after = resolve(catalogue, next);

  const was = partIds(before);
  const is = partIds(after);
  const on = enabled(after);
  const ran = enabled(before);
  return {
    part: partId,
    refused: null,
    selection: next,
    functionsOff: before.functions.filter((f) => f.enabled && !on.has(f.fn.id)).map((f) => ({ id: f.fn.id, chosen: f.chosen })),
    functionsOn: after.functions.filter((f) => f.enabled && !ran.has(f.fn.id)).map((f) => f.fn.id),
    partsOut: was.filter((id) => id !== partId && !is.includes(id) && !objects.has(id)),
    partsIn: is.filter((id) => !was.includes(id)),
    partsKept: next.owned.filter((id) => !start.owned.includes(id)),
    objectsOut: was.filter((id) => !is.includes(id) && objects.has(id)),
    options: optionChanges(before, after),
  };
}

/** True when the removal changes nothing but the part itself. */
export function removalIsPlain(effect: Removal): boolean {
  return effect.refused === null && effect.functionsOff.length === 0 && effect.functionsOn.length === 0
    && effect.partsOut.length === 0 && effect.objectsOut.length === 0
    && effect.partsIn.length === 0 && effect.partsKept.length === 0 && effect.options.length === 0;
}

/**
 * The effect of taking function `fnId` out of the visitor's own selection.
 * Its parts stay where another chosen function, an owned part or a rule
 * still brings them. Its test object stays while another chosen function
 * drives it.
 */
export function deselectEffect(catalogue: Catalogue, selection: Selection, fnId: FunctionId): Deselect {
  const before = resolve(catalogue, selection);
  const start = own(catalogue, selection, before);
  const fn = catalogue.functions.find((f) => f.id === fnId);
  if (!fn || !start.functions.includes(fnId)) {
    return {
      fn: fnId, changed: false, selection: start, stillOn: false, functionsOff: [], partsOut: [], partsIn: [], partsStay: [],
      objectsOut: [],
    };
  }
  const next: Selection = { ...start, functions: start.functions.filter((id) => id !== fnId) };
  const after = resolve(catalogue, next);
  const was = partIds(before);
  const is = partIds(after);
  const on = enabled(after);
  const base = new Set(baseParts(catalogue));
  const objects = new Set(testObjects(catalogue));
  const needed = fnNeeds(fn, Object.fromEntries(before.options.map((o) => [o.key, o.value])) as Options);
  return {
    fn: fnId,
    changed: true,
    selection: next,
    stillOn: on.has(fnId),
    functionsOff: before.functions.filter((f) => f.enabled && f.fn.id !== fnId && !on.has(f.fn.id)).map((f) => f.fn.id),
    partsOut: was.filter((id) => !is.includes(id) && !objects.has(id)),
    partsIn: is.filter((id) => !was.includes(id)),
    partsStay: is.filter((id) => needed.includes(id) && !base.has(id)),
    objectsOut: was.filter((id) => !is.includes(id) && objects.has(id)),
  };
}
