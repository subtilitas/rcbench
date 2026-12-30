// The card at the top of the page: what RCbench is, the 2 ways to build it,
// the carrier first, what this page draws, and the link to the beginner's glossary. Returns
// markup; main.ts owns the document.

import type { Lang } from '../../contract.ts';
import { esc, t } from '../i18n.ts';
import type { Key } from '../i18n.ts';

const WIKI = 'https://github.com/subtilitas/rcbench/wiki/';

/** The page on building the carrier, in the language of the page. */
export const CARRIER_URL = { en: `${WIKI}BuildCarrier`, de: `${WIKI}BuildCarrier-de` } as const;

/** The parts of the carrier on that page. */
export const CARRIER_PARTS_URL = { en: `${CARRIER_URL.en}#parts`, de: `${CARRIER_URL.de}#teile` } as const;

/** The words of RCbench for beginners, in the language of the page. */
export const GLOSSARY_URL = { en: `${WIKI}Glossary`, de: `${WIKI}Glossary-de` } as const;

/** A link that leaves the page: a new tab, no opener, no referrer. Nothing loads before a click. */
const away = (id: string, href: string, text: string): string =>
  `<a id="${id}" href="${esc(href)}" target="_blank" rel="noopener noreferrer">${esc(text)}</a>`;

/** The markup of the card. */
export function ways(lang: Lang): string {
  const s = (key: Key): string => esc(t(lang, key));
  return `<h2 id="h-ways">${s('ways')}</h2><p>${s('waysWhat')}</p><ul class="plain">`
    + `<li><b>${s('waysCarrier')}</b> ${s('waysCarrierText')} <span class="links">`
    + `${away('carrierlink', CARRIER_URL[lang], t(lang, 'waysBuild'))} ${away('carrierparts', CARRIER_PARTS_URL[lang], t(lang, 'waysParts'))}</span></li>`
    + `<li><b>${s('waysHand')}</b> ${s('waysHandText')}</li></ul>`
    + `<p>${s('waysNote')}</p>`
    + `<p>${s('waysWords')} <span class="links">${away('glossarylink', GLOSSARY_URL[lang], t(lang, 'waysGlossary'))}</span></p>`;
}
