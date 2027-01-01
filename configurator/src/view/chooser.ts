// The chooser: what needs no extra part, the extras grouped by the bench parts
// they need, what is always included, variants, owned parts, the warning before
// a part leaves, and the static list of what is in no release. Returns markup; main.ts owns the document.

import type {
  Catalogue, FunctionId, Lang, OptionKey, Options, Part, PartId, PowerSource, ResolvedFunction, ResolvedPart, Selection,
  Setup, SimSettings, Text,
} from '../../contract.ts';
import { FUNCTION_HELP, FUNCTION_PLAIN, alwaysOn, groups, removalEffect, removalIsPlain } from '../core.ts';
import type { Deselect, Group } from '../core.ts';
import { esc, t, tx } from '../i18n.ts';
import type { Key } from '../i18n.ts';
import { bubble, functionHelp, needLine, partHelp, plainName } from './help.ts';
import type { Help } from './help.ts';

/** The part whose removal waits for an answer, and the list that shows the question. */
export type Pending = { part: PartId; at: 'result' | 'own' };

/**
 * What the page shows: the language, the catalogue, the setup, the options, the selection, the
 * simulator values and the pending removal.
 */
export type View = {
  lang: Lang;
  catalogue: Catalogue;
  setup: Setup;
  /** Option values of the setup, after forced options. */
  options: Options;
  /** The visitor's own selection: the ticks the hash stores. */
  selection: Selection;
  /** The values of the motor simulator. The default when absent. */
  sim?: SimSettings;
  /** A removal that waits for "remove" or "keep". */
  pending?: Pending | null;
  /** The effect of the last function the visitor took out of the selection. */
  note?: Deselect | null;
  /** The row tokens of the "have it" ticks of the parts list. None when absent. */
  have?: readonly string[];
};

/** `hint`: a sentence under the label of the variant. */
type Variant = { key: OptionKey; label: Key; hint?: Key; values: ReadonlyArray<readonly [string, Key]> };

/** The variants the chooser offers, each with its option key, its label, its hint and its values. */
export const VARIANTS: readonly Variant[] = [
  { key: 'connection', label: 'vConn', hint: 'vConnHint', values: [['pads', 'vPads'], ['osoyoo', 'vOso']] },
  { key: 'ina228Board', label: 'vIna', values: [['matek', 'vMatek'], ['xt90', 'vXt']] },
  { key: 'inaSource', label: 'vInaSrc', hint: 'vInaSrcHint', values: [['wired', 'vInaWired'], ['node', 'vInaNode']] },
  {
    key: 'pnodeBoard', label: 'vPn',
    values: [['c6zero', 'vPnZero'], ['es3c28p', 'vPnDisp'], ['ws185', 'vPnRound'], ['ws169', 'vPnWs169']],
  },
  { key: 'anodeBoard', label: 'vAn', values: [['ws185a', 'vAnRound'], ['ws169a', 'vAnWs169']] },
  { key: 'escPower', label: 'vEscp', values: [['battery', 'vBatt'], ['pd', 'vPd']] },
  { key: 'servoPower', label: 'vServo', values: [['external', 'vSExt'], ['bench', 'vSBench']] },
  { key: 'stickBeep', label: 'vStick', values: [['tap', 'vStTap'], ['ina3221', 'vStIna']] },
  // Never visible: the function that programs a servo forces it. Its words
  // name the variant that function needs.
  { key: 'servoPort', label: 'vPort', values: [['outputs', 'vPortOut'], ['prog', 'vPortProg']] },
];

const tag = (lang: Lang, key: Key): string => ` <span class="tag">${esc(t(lang, key))}</span>`;

/** A variant value in few words: "A: the ESC's own battery" gives "ESC power A". */
export function variantShort(lang: Lang, key: OptionKey, value: string): string {
  const variant = VARIANTS.find((v) => v.key === key);
  const pair = variant?.values.find((v) => v[0] === value);
  if (!variant || !pair) return value;
  const text = t(lang, pair[1]);
  const colon = text.indexOf(':');
  return `${t(lang, variant.label)} ${colon > 0 && colon <= 2 ? text.slice(0, colon) : text}`;
}

function shortName(view: View, id: PartId): string {
  const part = view.catalogue.parts.find((p) => p.id === id);
  return part ? tx(view.lang, part.short) : id;
}

function functionName(view: View, id: FunctionId): string {
  const fn = view.catalogue.functions.find((f) => f.id === id);
  return fn ? tx(view.lang, fn.name) : id;
}

const partList = (view: View, ids: PartId[]): string => ids.map((id) => shortName(view, id)).join(', ');

/** Whether the rule's condition is one bench part that is no test object: the rule brings a part along with a part. */
export function ruleFollowsPart(catalogue: View['catalogue'], ruleId: string): boolean {
  const rule = catalogue.rules.find((r) => r.id === ruleId);
  const when = rule?.when;
  if (!when || !('has' in when)) return false;
  return catalogue.parts.some((p) => p.id === when.has && p.testObject !== true);
}

/**
 * Why a part is in the setup, as one line: "Needed by: Servo. You own it."
 * A part a rule adds along with another bench part reads "Included with these
 * parts: PD mini."; any other rule reads "Needed by: " and its cause.
 */
export function reasonText(part: ResolvedPart, view: View): string {
  const { lang, catalogue } = view;
  const by: string[] = [];
  const included: string[] = [];
  let always = false;
  let own = false;
  for (const r of part.addedBy) {
    if (r.kind === 'always') always = true;
    else if (r.kind === 'owned') own = true;
    else if (r.kind === 'function') {
      const fn = catalogue.functions.find((f) => f.id === r.id);
      by.push(fn ? tx(lang, fn.name) : r.id);
    } else if (r.kind === 'rule') (ruleFollowsPart(catalogue, r.id) ? included : by).push(tx(lang, r.because));
    else by.push(variantShort(lang, r.key, r.value));
  }
  const out: string[] = [];
  if (always) out.push(t(lang, 'always'));
  if (by.length > 0) out.push(t(lang, 'neededBy') + [...new Set(by)].join(', '));
  if (included.length > 0) out.push(`${t(lang, 'stIncBy')}${[...new Set(included)].join(', ')}`);
  if (own) out.push(t(lang, 'youOwn'));
  return out.length > 0 ? `${out.join('. ')}.` : '';
}

/** "Used by: Move a servo, Test a servo automatically." The enabled functions that drive the test object. */
export function usedByText(view: View, r: ResolvedPart): string {
  const { lang, setup } = view;
  const names = setup.functions.filter((f) => f.enabled && f.fn.drives === r.part.id).map((f) => tx(lang, f.fn.name));
  return names.length > 0 ? `${t(lang, 'usedBy')}${names.join(', ')}.` : '';
}

/** The heading of the power sources of the logic or of a test object. */
export function powerTitle(view: View, feeds: PowerSource['feeds']): string {
  const { lang, catalogue } = view;
  if (feeds === 'logic') return t(lang, 'pwLogic');
  const part = catalogue.parts.find((p) => p.id === feeds);
  return t(lang, 'pwFor', { x: part ? tx(lang, part.short) : feeds });
}

/** The lines of a power source after its text: advantages, drawbacks, unknowns, each with its kind. */
export function powerLines(lang: Lang, source: PowerSource): Array<{ kind: string; text: string }> {
  return [
    ...source.pros.map((x) => ({ kind: t(lang, 'pwPro'), text: tx(lang, x) })),
    ...source.cons.map((x) => ({ kind: t(lang, 'pwCon'), text: tx(lang, x) })),
    ...source.unknowns.map((x) => ({ kind: t(lang, 'kU'), text: tx(lang, x) })),
  ];
}

const GROUPS = new WeakMap<Catalogue, Group[]>();

/** The groups of a catalogue, derived once per catalogue. */
function groupsOf(catalogue: Catalogue): Group[] {
  let list = GROUPS.get(catalogue);
  if (!list) {
    list = groups(catalogue);
    GROUPS.set(catalogue, list);
  }
  return list;
}

/** The id of a group's fieldset: "g-base", "g-pdmini", "g-sim-tap". */
export function groupId(group: Group): string {
  return group.parts.length === 0 ? 'g-base' : `g-${group.parts.join('-')}`;
}

/**
 * The order of the page, the simple functions first. A function of a group that is not named here
 * stands after the named ones, in the order of the catalogue.
 */
export const ORDER: readonly FunctionId[] = [
  'servo', 'esc', 'servoprog', 'supply', 'servotest',
  'interlock', 'stop', 'bind', 'sweep', 'profiles', 'signals', 'ppm', 'settings', 'language', 'wifi', 'canupdate', 'link',
];

/** The functions of a group in the order of the page. */
function rowsOf(view: View, group: Group): ResolvedFunction[] {
  const rank = (f: ResolvedFunction): number => (ORDER.includes(f.fn.id) ? ORDER.indexOf(f.fn.id) : ORDER.length);
  return view.setup.functions.filter((f) => group.functions.includes(f.fn.id)).sort((a, b) => rank(a) - rank(b));
}

/** The heading of a group: the parts its functions need, in everyday words. */
function groupHead(view: View, group: Group): string {
  const { lang, setup } = view;
  const present = group.parts.every((id) => setup.parts.some((r) => r.part.id === id));
  return `<legend>${esc(t(lang, 'gNeeds') + group.parts.map((id) => plainName(view, id)).join(' + '))}${present ? tag(lang, 'gIn') : ''}</legend>`;
}

/**
 * What a variant changes in a group, as lines of the bubbles of its functions: a part that is one of
 * several boards, and the parts the rules add by variant. The line "You need" of a row names the parts
 * of the variants the page shows.
 */
function variantLines(view: View, group: Group): string[] {
  const { lang, catalogue } = view;
  const lines: string[] = [];
  for (const v of group.variants) {
    const names = catalogue.parts.find((p) => p.id === v.part)?.variantName?.names as Record<string, Text> | undefined;
    const boards = v.values.map((value) => (names?.[value] ? tx(lang, names[value]) : value));
    lines.push(t(lang, 'gVariant', { p: plainName(view, v.part), x: boards.join(t(lang, 'or')) }));
  }
  if (group.parts.length > 0 && group.oneOf.length > 0) {
    const alternatives = group.oneOf.map((ids) => (ids.length > 0 ? ids.map((id) => shortName(view, id)).join(' + ') : t(lang, 'noPart')));
    lines.push(t(lang, 'gOneOf', { x: alternatives.join(t(lang, 'or')) }));
  }
  return lines;
}

/** "own": in the visitor's selection. "inc": active by the parts of the setup. "off": not active. */
export function functionState(f: ResolvedFunction): 'own' | 'inc' | 'off' {
  return f.chosen ? 'own' : f.enabled ? 'inc' : 'off';
}

/** True for a function every setup runs: no part beyond the base setup, no test object. It takes no tick. */
export function runsOnBase(catalogue: Catalogue, f: ResolvedFunction): boolean {
  return alwaysOn(catalogue, f.fn);
}

/**
 * The state of a function with a tick, in words. Empty for a function that is off: its row names
 * what it needs. Only when the setup holds its parts and its test object does it name the variant it needs.
 */
export function statusText(view: View, f: ResolvedFunction): string {
  const { lang, options, setup } = view;
  if (f.chosen) return t(lang, 'stOwn');
  const object = f.fn.drives;
  if (f.enabled) return object !== undefined && f.fn.needs.length === 0 ? t(lang, 'stConn', { x: shortName(view, object) }) : t(lang, 'stInc');
  if (f.missing.length > 0 || (object !== undefined && !setup.parts.some((r) => r.part.id === object))) return '';
  const forced = (Object.entries(f.fn.forces ?? {}) as Array<[OptionKey, string]>)
    .filter(([key, value]) => options[key] !== value)
    .map(([key, value]) => variantShort(lang, key, value));
  return forced.length > 0 ? t(lang, 'stVar', { v: forced.join(', ') }) : '';
}

/** What taking a function out of the selection did, in sentences. */
export function deselectText(view: View, effect: Deselect): string {
  const { lang } = view;
  const out = [t(lang, effect.stillOn ? 'dsOn' : 'dsOff', { f: functionName(view, effect.fn) })];
  const object = view.catalogue.functions.find((f) => f.id === effect.fn)?.drives;
  if (effect.stillOn && object !== undefined) out.push(t(lang, 'dsConn', { x: shortName(view, object) }));
  else if (effect.stillOn && effect.partsStay.length === 0) out.push(t(lang, 'dsBase'));
  if (effect.partsStay.length > 0) out.push(t(lang, 'dsStay', { x: partList(view, effect.partsStay) }));
  if (effect.objectsOut.length > 0) out.push(t(lang, 'outObjects', { x: partList(view, effect.objectsOut) }));
  if (effect.partsOut.length > 0) out.push(t(lang, 'outParts', { x: partList(view, effect.partsOut) }));
  if (effect.partsIn.length > 0) out.push(t(lang, 'inParts', { x: partList(view, effect.partsIn) }));
  if (effect.functionsOff.length > 0) {
    out.push(t(lang, 'offFns', { x: effect.functionsOff.map((id) => functionName(view, id)).join(', ') }));
  }
  return out.join(' ');
}

/** The purpose of a function and its line "You need", for its row. */
const purpose = (lang: Lang, id: FunctionId, need: string): string => {
  const plain = FUNCTION_PLAIN[id];
  return `${plain ? `<span>${esc(tx(lang, plain.purpose))}</span>` : ''}<span class="need">${esc(need)}</span>`;
};

/**
 * The functions every setup runs. A row has no tick: it opens to the rest of the plain text and the
 * technical data below it.
 */
function baseRows(view: View, fixed: ResolvedFunction[]): string {
  const { lang } = view;
  const items = fixed.map(({ fn: { id, name } }) => {
    const plain = FUNCTION_PLAIN[id];
    const data = FUNCTION_HELP[id];
    return `<li id="b-${esc(id)}"><details data-b="${esc(id)}"><summary id="s-${esc(id)}"><span class="say"><b>${esc(tx(lang, name))}</b>`
      + `${purpose(lang, id, needLine(lang, plain?.needs ? tx(lang, plain.needs) : ''))}</span></summary>`
      + `${plain ? `<p>${esc(tx(lang, plain.more))}</p>` : ''}`
      + `${data ? `<p class="data">${esc(t(lang, 'hData') + tx(lang, data))}</p>` : ''}</details></li>`;
  });
  return `<ul class="base">${items.join('')}</ul>`;
}

/**
 * A tick row with its help bubble: the label, the mark that opens the bubble
 * by pointer or tap, and the bubble. The mark stands outside the label, so a
 * tap on it never changes the tick; it takes no focus, so the Tab order stays.
 * The tick names the bubble as its description, after the ids of `said`.
 */
function tickRow(label: string, help: Help | null, said = ''): string {
  if (!help) return label;
  const described = label.replace(/<input /, `<input aria-describedby="${said}${esc(help.id)}" `);
  return `<div class="row">${described}<span class="info" aria-hidden="true"></span>${bubble(help)}</div>`;
}

/** One tick row per function: its name, its purpose, what it needs and its state. */
function tickRows(view: View, rows: ResolvedFunction[], lines: string[]): string {
  const { lang, note } = view;
  let h = '';
  for (const f of rows) {
    const id = esc(f.fn.id);
    const status = statusText(view, f);
    const help = functionHelp(view, f.fn.id);
    h += tickRow(`<label class="opt" data-state="${functionState(f)}"><input type="checkbox" id="f-${id}" data-f="${id}" aria-labelledby="n-${id}${status ? ` t-${id}` : ''}"${f.chosen ? ' checked' : ''}>`
      + `<span class="say"><b id="n-${id}">${esc(tx(lang, f.fn.name))}</b><span id="w-${id}">${purpose(lang, f.fn.id, help?.need ?? '')}`
      + `${status ? `<small id="t-${id}">${esc(status)}</small>` : ''}</span></span></label>`, help && { ...help, needs: [...help.needs, ...lines] }, `w-${id} `);
    if (note && note.changed && note.fn === f.fn.id && !f.chosen) {
      h += `<p class="msg" id="note" role="status">${esc(deselectText(view, note))}</p>`;
    }
  }
  return h;
}

/**
 * The functions under 3 headings: the ticks that need no part beyond the base setup, one group per
 * set of parts, and the functions every setup runs, with what the base setup holds.
 */
function sections(view: View): string {
  const { lang, catalogue } = view;
  const head = (id: string, title: Key, hints: Key[]): string => `<h3 id="${id}">${esc(t(lang, title))}</h3>`
    + hints.map((key) => `<p class="hint">${esc(t(lang, key))}</p>`).join('');
  let start = '';
  let extras = '';
  const fixed: ResolvedFunction[] = [];
  for (const group of groupsOf(catalogue)) {
    const rows = rowsOf(view, group);
    fixed.push(...rows.filter((f) => runsOnBase(catalogue, f)));
    const ticks = tickRows(view, rows.filter((f) => !runsOnBase(catalogue, f)), variantLines(view, group));
    if (ticks === '') continue;
    if (group.parts.length === 0) start = `<fieldset class="grp" id="${groupId(group)}" aria-labelledby="h-start">${ticks}</fieldset>`;
    else extras += `<fieldset class="grp" id="${esc(groupId(group))}">${groupHead(view, group)}${ticks}</fieldset>`;
  }
  return (start && head('h-start', 'secStart', ['secStartHint']) + start)
    + (extras && head('h-extras', 'secExtra', ['secExtraHint']) + extras)
    + (fixed.length > 0 ? head('h-always', 'secAlways', ['secAlwaysHint', 'baseIn', 'baseOut']) + baseRows(view, fixed) : '');
}

function variantGroups(view: View): string {
  const { lang, catalogue, setup } = view;
  let h = '';
  for (const v of VARIANTS) {
    const o = setup.options.find((x) => x.key === v.key);
    if (!o || !o.visible) continue;
    const forcing = o.forcedBy === null ? null : catalogue.functions.find((f) => f.id === o.forcedBy);
    const forcedName = forcing ? tx(lang, forcing.name) : o.forcedBy;
    h += `<div class="radios" role="radiogroup" aria-labelledby="v-${v.key}"><p class="hint" id="v-${v.key}">${esc(t(lang, v.label))}</p>`
      + (v.hint ? `<p class="about">${esc(t(lang, v.hint))}</p>` : '');
    for (const [value, label] of v.values) {
      const checked = o.value === value;
      const locked = forcedName !== null && !checked;
      let sub = '';
      if (forcedName !== null) sub = checked ? `${t(lang, 'neededBy')}${forcedName}.` : t(lang, 'optLocked', { f: forcedName });
      h += `<label class="opt"${locked ? ' data-locked' : ''}><input type="radio" name="${v.key}" id="o-${v.key}-${value}" data-o="${v.key}" value="${value}"`
        + `${checked ? ' checked' : ''}${locked ? ' aria-disabled="true"' : ''}>`
        + `<span>${esc(t(lang, label))}</span>`
        + `${sub ? `<small>${esc(sub)}</small>` : ''}</label>`;
    }
    h += '</div>';
  }
  return h;
}

/**
 * The question before a part leaves: the functions that go off, the parts
 * that leave or come in with it, and the 2 answers. An inline region, not a
 * modal one: the rest of the page stays reachable. Empty without a pending
 * removal and for a part that is not in the setup.
 */
export function removalWarning(view: View): string {
  const { lang, catalogue, selection, pending } = view;
  if (!pending) return '';
  const effect = removalEffect(catalogue, selection, pending.part);
  if (effect.refused !== null && effect.refused !== 'held') return '';
  const lines: string[] = [];
  let yes = '';
  if (effect.refused === 'held') lines.push(`<p>${esc(t(lang, 'lockRule'))}</p>`);
  else {
    if (removalIsPlain(effect)) lines.push(`<p>${esc(t(lang, 'rmPlain'))}</p>`);
    else if (effect.functionsOff.length === 0) lines.push(`<p>${esc(t(lang, 'rmNone'))}</p>`);
    else {
      const items = effect.functionsOff.map((f) =>
        `<li>${esc(functionName(view, f.id))} <small>${esc(t(lang, f.chosen ? 'stOwn' : 'stInc'))}</small></li>`);
      lines.push(`<p>${esc(t(lang, 'rmOff'))}</p><ul>${items.join('')}</ul>`);
    }
    const line = (key: Key, x: string): void => {
      lines.push(`<p>${esc(t(lang, key, { x }))}</p>`);
    };
    if (effect.partsOut.length > 0) line('outParts', partList(view, effect.partsOut));
    if (effect.objectsOut.length > 0) line('outObjects', partList(view, effect.objectsOut));
    if (effect.options.length > 0) line('rmVar', effect.options.map((o) => variantShort(lang, o.key, o.to)).join(', '));
    if (effect.partsIn.length > 0) line('inParts', partList(view, effect.partsIn));
    if (effect.functionsOn.length > 0) line('onFns', effect.functionsOn.map((id) => functionName(view, id)).join(', '));
    if (effect.partsKept.length > 0) line('rmKept', partList(view, effect.partsKept));
    yes = `<button class="act" type="button" id="rm-yes">${esc(t(lang, effect.functionsOff.length > 0 ? 'rmYes' : 'rmYesPlain'))}</button>`;
  }
  return '<div class="warn" id="rmwarn" role="alertdialog" aria-labelledby="rmwarn-h" aria-describedby="rmwarn-d">'
    + `<p id="rmwarn-h"><b>${esc(t(lang, 'rmAsk', { p: shortName(view, pending.part) }))}</b></p>`
    + `<div id="rmwarn-d">${lines.join('')}</div>`
    + `<div class="acts">${yes}<button class="act" type="button" id="rm-no">${esc(t(lang, 'rmNo'))}</button></div></div>`;
}

/**
 * The remove control of a part in the parts list, with the question under it
 * while that removal is pending. Empty for a part of the base setup and for
 * a test object.
 */
export function removeControl(view: View, part: Part): string {
  if (part.locked || part.testObject === true) return '';
  const { lang, pending } = view;
  const open = pending?.at === 'result' && pending.part === part.id;
  return `<button class="act rm" type="button" id="rm-${esc(part.id)}" data-rm="${esc(part.id)}" aria-expanded="${open}"`
    + ` aria-label="${esc(t(lang, 'rmName', { p: tx(lang, part.short) }))}">${esc(t(lang, 'rm'))}</button>`
    + (open ? removalWarning(view) : '');
}

function ownedRows(view: View): string {
  const { lang, catalogue, setup, pending } = view;
  let h = '';
  for (const part of catalogue.parts) {
    if (!part.selectable) continue;
    const r = setup.parts.find((x) => x.part.id === part.id);
    // A part the setup holds without a tick of its own: the row states why.
    const sub = r !== undefined && !r.ownedTick ? reasonText(r, view) : part.role ? tx(lang, part.role) : '';
    h += tickRow(`<label class="opt"><input type="checkbox" id="p-${esc(part.id)}" data-p="${esc(part.id)}"${r ? ' checked' : ''}>`
      + `<span><b>${esc(tx(lang, part.name))}</b></span><small>${esc(sub)}</small></label>`, partHelp(view, part.id));
    if (pending?.at === 'own' && pending.part === part.id) h += removalWarning(view);
  }
  return h;
}

/**
 * The markup of the chooser: the functions by group, the variants and the parts the visitor owns.
 */
export function chooser(view: View, ownOpen: boolean): string {
  const { lang, catalogue, setup } = view;
  let h = `<h2 id="h-choose">${esc(t(lang, 'choose'))}</h2><p class="hint">${esc(t(lang, 'chooseHint'))}</p>`;
  h += sections(view);
  h += `<fieldset><legend>${esc(t(lang, 'variants'))}</legend>${variantGroups(view)}</fieldset>`;
  const ticked = setup.parts.filter((p) => p.part.selectable).length;
  h += `<details class="own" id="own"${ownOpen ? ' open' : ''}><summary id="own-summary">${esc(t(lang, 'own'))} `
    + `<span class="tag">${esc(t(lang, 'ownN', { n: ticked }))}</span></summary>`
    + `<p class="hint">${esc(t(lang, 'ownHint'))}</p>${ownedRows(view)}</details>`;
  h += `<div class="nir"><h3>${esc(t(lang, 'nir'))}</h3><ul>`
    + catalogue.notInRelease.map((n) => `<li>${esc(tx(lang, n.text))}</li>`).join('')
    + '</ul></div>';
  return h;
}
