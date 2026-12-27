// The result document: notices, summary, safety, parts, test objects, parts
// to buy, power sources, functions, wiring, checks, build order, footer.
// Returns markup; main.ts owns the document.

import type {
  Catalogue, Check, Lang, OptionKey, Options, Part, Picture, ResolvedPart,
} from '../../contract.ts';
import { PICTURES_MAX, SIM_PART } from '../core.ts';
import { benchParts, powerGroups, powerNumbers, testObjectsOf } from '../names.ts';
import { LEGEND, esc, safeBold, t, tx } from '../i18n.ts';
import type { Key } from '../i18n.ts';
import { drawing, sample } from '../draw/svg.ts';
import { PDF_STATUS } from '../export/button.ts';
import {
  powerLines, powerTitle, reasonText, removeControl, runsOnBase, statusText, usedByText,
} from './chooser.ts';
import type { View } from './chooser.ts';
import { orderStages } from './order.ts';
import { buyNote, lineName, partsList, qtyText } from './buy.ts';
import { simBlock } from './sim.ts';
import type { BuyLine } from './buy.ts';
import { wiresTable } from './table.ts';
import { picture as wiringPicture } from '../diagram/picture.ts';

/** View of the wiring: the picture of the parts, or the schematic. */
export type Mode = 'pic' | 'sch';

/** A message above the result: an error or a note, with its text. */
export type Notice = { kind: 'err' | 'note'; text: string };

const KIND: Record<Check['kind'], Key> = { measure: 'kM', unknown: 'kU', note: 'kN' };

/** "7 parts, 9 wires, 2 functions." The parts are bench hardware: a test object is not counted. */
export function summary(view: View): string {
  const f = view.setup.functions.filter((x) => x.enabled).length;
  return t(view.lang, f === 1 ? 'sum1' : 'sum', { p: benchParts(view.setup).length, w: view.setup.wires.length, f });
}

function head(lang: Lang, url: string, notices: Notice[]): string {
  return `<p class="printonly"><b>${esc(t(lang, 'printHead'))}</b><br>${esc(url)}</p>`
    + `<h2 id="h-result">${esc(t(lang, 'result'))}</h2>`
    + notices.map((n) => `<p class="msg ${n.kind}" role="alert">${esc(n.text)}</p>`).join('');
}

function safety(lang: Lang, catalogue: Catalogue): string {
  return `<div class="safety"><h3>${esc(t(lang, 'safety'))}</h3><ul>`
    + catalogue.safety.map((s) => `<li>${safeBold(tx(lang, s.text))}</li>`).join('')
    + '</ul></div>';
}

const button = (lang: Lang, id: string, key: Key): string =>
  `<button class="act" type="button" id="${id}">${esc(t(lang, key))}</button>`;

/** The trademark notice of the repository: the list of names behind the sentence in the footer. */
export const NOTICE_URL = 'https://github.com/subtilitas/rcbench/blob/main/NOTICE';

/** The panel's web help beside the page, in the language of the page. */
export const HELP_URL = { en: 'help/index.html', de: 'help/de/index.html' } as const;

/** The web flasher beside the page (flasher/ in the repository). */
export const FLASH_URL = 'flash/';

/** The models from users beside the page (contributions/ in the repository), in the language of the page. */
export const MODELS_URL = { en: 'contributions/index.html', de: 'contributions/de/index.html' } as const;

const footer = (lang: Lang): string =>
  `<footer><p id="dev-state">${esc(t(lang, 'devState'))}</p>`
  + `<p><a id="helplink" href="${HELP_URL[lang]}">${esc(t(lang, 'footHelp'))}</a></p>`
  + `<p><a id="flashlink" href="${FLASH_URL}">${esc(t(lang, 'footFlash'))}</a></p>`
  + `<p><a id="modelslink" href="${MODELS_URL[lang]}">${esc(t(lang, 'footModels'))}</a></p>`
  + `<p>${esc(t(lang, 'foot'))} <a id="noticelink" href="${NOTICE_URL}" rel="noopener noreferrer">${esc(t(lang, 'footNotice'))}</a></p></footer>`;

/** Folder of the picture files, relative to the page. */
export const PICTURES = 'pictures/';

/** The pictures a part card shows for the options of the setup, the main one first. */
export function picturesOf(part: Part, options: Options): Picture[] {
  return (part.pictures ?? [])
    .filter((p) => Object.entries(p.only ?? {}).every(([key, value]) => options[key as OptionKey] === value))
    .slice(0, PICTURES_MAX);
}

/**
 * One picture of a card: the 480px thumb of a photo or the drawing, as a link
 * to the full file. The browser loads the file when the card comes near the
 * viewport.
 */
function picture(p: Picture, lang: Lang): string {
  const shown = p.kind === 'photo' ? `${p.file}-thumb.webp` : `${p.file}.svg`;
  const full = p.kind === 'photo' ? `${p.file}.webp` : `${p.file}.svg`;
  return `<a href="${PICTURES}${esc(full)}"><img src="${PICTURES}${esc(shown)}" width="${p.width}" height="${p.height}"`
    + ` loading="lazy" decoding="async" alt="${esc(tx(lang, p.alt))}"></a>`;
}

/** One card: name, role, the line `why`, the remove control where the part has one, pictures. */
function card(view: View, r: ResolvedPart, why: string): string {
  const { lang, options } = view;
  const p = r.part;
  let name = tx(lang, p.name);
  const variant = p.variantName ? p.variantName.names[options[p.variantName.option]] : undefined;
  if (variant) name += `, ${tx(lang, variant)}`;
  const shown = picturesOf(p, options);
  return `<li${shown.length > 0 ? ' class="pic"' : ''}><div><b>${esc(name)}</b>`
    + (p.modelled ? ` <span class="tag">${esc(t(lang, 'modelled'))}</span>` : '')
    + `<small>${esc(p.role ? tx(lang, p.role) : '')}</small>`
    + `<span class="why">${esc(why)}</span>${removeControl(view, p)}${p.id === SIM_PART ? simBlock(view) : ''}</div>`
    + (shown.length > 0 ? `<div class="pics">${shown.map((x) => picture(x, lang)).join('')}</div>` : '')
    + '</li>';
}

/** The bench hardware of the setup. A test object is no part of this list. */
function parts(view: View): string {
  const { lang, setup } = view;
  return `<h3 id="h-parts" tabindex="-1">${esc(t(lang, 'parts'))}</h3><ul class="parts">`
    + benchParts(setup).map((r) => card(view, r, reasonText(r, view))).join('')
    + '</ul>';
}

/** The test objects of the setup under their own heading, each with the functions that use it. */
function tested(view: View): string {
  const { lang, setup } = view;
  const objects = testObjectsOf(setup);
  return `<h3 id="h-tested">${esc(t(lang, 'tested'))}</h3><p class="hint">${esc(t(lang, 'testedHint'))}</p>`
    + (objects.length === 0
      ? `<p id="tested-none">${esc(t(lang, 'testedNone'))}</p>`
      : `<ul class="parts" id="tested">${objects.map((r) => card(view, r, usedByText(view, r))).join('')}</ul>`);
}

/** A link that leaves the page: a new tab, no opener, no referrer. Nothing loads before a click. */
const away = (href: string, text: string, name: string, cls: string): string =>
  `<a class="${cls}" href="${esc(href)}" target="_blank" rel="noopener noreferrer" aria-label="${esc(`${text}: ${name}`)}">${esc(text)}</a>`;

/** The id of the "have it" tick of a row: `have-` and the token, its dot a hyphen. */
export const haveId = (token: string): string => `have-${token.replace('.', '-')}`;

/** The "have it" tick of a row: a checkbox with its label, named with the row for a screen reader. */
function haveTick(lang: Lang, l: BuyLine, on: boolean): string {
  return `<label class="tick"><input type="checkbox" id="${esc(haveId(l.token))}" data-h="${esc(l.token)}"`
    + ` aria-label="${esc(t(lang, 'haveName', { x: lineName(l) }))}"${on ? ' checked' : ''}>`
    + `<span>${esc(t(lang, 'haveIt'))}</span></label>`;
}

/** One row of the parts list: quantity and name, tag, check line, the links, the "have it" tick of a row to buy. */
function buyItem(lang: Lang, l: BuyLine, bring: boolean): string {
  const tag = l.part.modelled ? t(lang, 'modelled') : l.maker === null && !bring ? t(lang, 'buyAny') : '';
  const name = bring ? l.order : lineName(l);
  // The tick follows the links on their line.
  const links = [
    l.page === null ? '' : away(l.page, t(lang, 'buyPage'), name, 'maker'),
    l.search === null ? '' : away(l.search, t(lang, 'buySearch'), name, 'websearch'),
    bring ? '' : haveTick(lang, l, false),
  ].filter((x) => x !== '');
  return `<li data-part="${esc(l.part.id)}"><div><b><span class="qty">${esc(qtyText(l))}</span> ${esc(name)}</b>`
    + (tag ? ` <span class="tag">${esc(tag)}</span>` : '')
    + `<small>${esc(t(lang, 'buyCheck') + l.check)}</small>`
    + (links.length > 0 ? `<span class="links">${links.join(' ')}</span>` : '')
    + '</div></li>';
}

/** One row under "You have": quantity, name and the tick that returns it to the rows to buy. */
function haveItem(lang: Lang, l: BuyLine): string {
  return `<li data-part="${esc(l.part.id)}"><div><b><span class="qty">${esc(qtyText(l))}</span> ${esc(lineName(l))}</b>`
    + `${haveTick(lang, l, true)}</div></li>`;
}

/** What to order for the setup, what the visitor has, the copy buttons, and what the visitor brings. */
function buy(view: View): string {
  const { lang } = view;
  const list = partsList(view);
  return `<h3 id="h-buy">${esc(t(lang, 'buy'))}</h3>`
    + `<p class="hint" id="buy-note">${esc(buyNote(view))}</p>`
    + `<p class="hint">${esc(t(lang, 'buyHint'))}</p>`
    + (list.buy.length === 0
      ? `<p id="buy-none">${esc(t(lang, 'buyNone'))}</p>`
      : `<ul class="parts buy" id="buy">${list.buy.map((l) => buyItem(lang, l, false)).join('')}</ul>`)
    + (list.have.length === 0 ? ''
      : `<h4 id="h-have">${esc(t(lang, 'have'))}</h4><ul class="parts buy" id="have">${list.have.map((l) => haveItem(lang, l)).join('')}</ul>`)
    + `<div class="sum">${button(lang, 'b-copy-text', 'copyText')}${button(lang, 'b-copy-csv', 'copyCsv')}</div>`
    + `<p class="linkbox" id="buybox" hidden><label for="buyfield">${esc(t(lang, 'buyField'))}</label> <textarea id="buyfield" rows="8" readonly></textarea></p>`
    + (list.bring.length === 0 ? ''
      : `<h4 id="h-bring">${esc(t(lang, 'bring'))}</h4><p class="hint">${esc(t(lang, 'bringHint'))}</p>`
        + `<ul class="parts buy" id="bring">${list.bring.map((l) => buyItem(lang, l, true)).join('')}</ul>`);
}

/** The power sources of the logic and of each connected test object. */
function power(view: View): string {
  const { lang, setup } = view;
  let h = `<h3 id="h-power">${esc(t(lang, 'power'))}</h3><p class="hint">${esc(t(lang, 'powerHint'))}</p>`;
  for (const group of powerGroups(setup)) {
    h += `<h4>${esc(powerTitle(view, group.feeds))}</h4><ul class="parts power" id="power-${group.feeds}">`;
    for (const { source, used } of group.sources) {
      const numbers = powerNumbers(lang, source);
      h += `<li id="pw-${esc(source.id)}"><div><b>${esc(tx(lang, source.label))}</b>${used ? ` <span class="tag">${esc(t(lang, source.choice === undefined ? 'gIn' : 'gInOne'))}</span>` : ''}`
        + `${numbers ? `<small>${esc(numbers)}</small>` : ''}`
        + `<span class="why">${esc(tx(lang, source.text))}</span>`
        + `<ul class="plain">${powerLines(lang, source).map((x) => `<li><span class="kind">${esc(x.kind)}:</span> ${esc(x.text)}</li>`).join('')}</ul>`
        + '</div></li>';
    }
    h += '</ul>';
  }
  return h;
}

/** The enabled functions: those that need no part first, then those of the parts of the setup. */
function does(view: View): string {
  const { lang, catalogue, setup } = view;
  // A function with parts states how it is in the setup; the heading states it for the others.
  const list = (base: boolean): string => setup.functions
    .filter((f) => f.enabled && runsOnBase(catalogue, f) === base)
    .map((f) => `<li>${esc(tx(lang, f.fn.name))}`
      + `${base ? '' : ` <small>${esc(statusText(view, f))}</small>`}</li>`)
    .join('');
  const [base, rest] = [list(true), list(false)];
  return `<h3>${esc(t(lang, 'does'))}</h3>`
    + (base ? `<h4>${esc(tx(lang, catalogue.baseFunction))}</h4><ul class="plain" id="does-base">${base}</ul>` : '')
    + (rest ? `<h4>${esc(t(lang, 'withParts'))}</h4><ul class="plain" id="does-parts">${rest}</ul>` : '');
}

function wiring(view: View, mode: Mode): string {
  const { lang, catalogue, setup } = view;
  const choice = (id: Mode, key: Key): string =>
    `<button type="button" class="seg" id="v-${id}" aria-pressed="${mode === id}">${esc(t(lang, key))}</button>`;
  const legend = LEGEND.map(([cls, key]) => `<li>${sample(cls)}${esc(t(lang, key))}</li>`).join('');
  return `<h3 id="wiring">${esc(t(lang, 'wiring'))}</h3>`
    + `<div class="views" role="group" aria-label="${esc(t(lang, 'viewGroup'))}">${choice('pic', 'vPic')}${choice('sch', 'vSch')}</div>`
    + `<div class="view" id="view-pic"${mode === 'pic' ? '' : ' hidden'}>${wiringPicture(view)}</div>`
    + `<div class="view" id="view-sch"${mode === 'sch' ? '' : ' hidden'}>`
    + `<ul class="legend" aria-label="${esc(t(lang, 'legend'))}">${legend}</ul>`
    + `<p class="hint pan-hint" id="panhint" hidden>${esc(t(lang, 'panHint'))}</p>`
    + `<div class="pan" id="pan" tabindex="0" role="group" aria-label="${esc(t(lang, 'wiring'))}">${drawing(setup, catalogue, lang)}</div>`
    + `<p class="hint">${esc(t(lang, 'padCap'))}</p>`
    + '</div>'
    + wiresTable(view);
}

function checks(view: View): string {
  const { lang, setup } = view;
  return `<h3>${esc(t(lang, 'checks'))}</h3><ul class="plain">`
    + setup.checks.map((c) => `<li><span class="kind">${esc(t(lang, KIND[c.kind]))}:</span> ${esc(tx(lang, c.text))}</li>`).join('')
    + '</ul>';
}

function order(view: View): string {
  const { lang } = view;
  let h = `<h3>${esc(t(lang, 'order'))}</h3>`;
  for (const stage of orderStages(view)) {
    const lines: string[] = [];
    if (stage.numbers.length > 0) lines.push(esc(t(lang, 'wiresN') + stage.numbers.join(', ')));
    if (stage.names.length > 0) lines.push(esc(t(lang, 'stageParts') + stage.names.join(', ')));
    if (lines.length === 0) lines.push(esc(t(lang, 'noWires')));
    h += `<div class="stage"><b>${esc(tx(lang, stage.title))}</b><br>${lines.join('<br>')}</div>`;
  }
  return h;
}

/**
 * The markup of the result: parts, wires, checks and the picture in the mode, with the notices and
 * the link.
 */
export function result(view: View, url: string, notices: Notice[], mode: Mode = 'pic'): string {
  const { lang, catalogue } = view;
  return head(lang, url, notices)
    + `<div class="sum"><p>${esc(summary(view))}</p>${button(lang, 'b-copy', 'copy')}${button(lang, 'b-print', 'print')}${button(lang, 'b-pdf', 'pdf')}${button(lang, 'b-reset', 'reset')}</div>`
    + `<p class="linkbox" id="linkbox" hidden><label for="linkfield">${esc(t(lang, 'linkField'))}</label> <input id="linkfield" type="text" readonly></p>`
    + PDF_STATUS
    + safety(lang, catalogue)
    + parts(view)
    + tested(view)
    + buy(view)
    + power(view)
    + does(view)
    + wiring(view, mode)
    + checks(view)
    + order(view)
    + footer(lang);
}

/** The result section when the resolver throws: the error, "Start over", and the safety notes. */
export function resultError(lang: Lang, catalogue: Catalogue, url: string): string {
  return head(lang, url, [{ kind: 'err', text: t(lang, 'resolverError') }])
    + `<div class="sum">${button(lang, 'b-reset', 'reset')}</div>`
    + safety(lang, catalogue)
    + footer(lang);
}
