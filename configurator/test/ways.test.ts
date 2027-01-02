// The card at the top of the page: the carrier first and recommended, wiring
// by hand second, what the page draws, the links, and the Osoyoo board as a
// part of the way by hand only.

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import type { Lang } from '../contract.ts';
import { CATALOGUE, DEFAULT_OPTIONS, FUNCTION_PLAIN, resolve } from '../src/core.ts';
import { STRINGS } from '../src/i18n.ts';
import { optionsOf } from '../src/names.ts';
import { chooser } from '../src/view/chooser.ts';
import { CARRIER_PARTS_URL, CARRIER_URL, GLOSSARY_URL, ways } from '../src/view/ways.ts';

const LANGS: Lang[] = ['en', 'de'];
/** The pages of docs/ the card links to; tools/pages_changes.py lists the same files. */
const PAGES: Record<string, string> = {
  BuildCarrier: '../../docs/BuildCarrier.md',
  'BuildCarrier-de': '../../docs/BuildCarrier-de.md',
  Glossary: '../../docs/Glossary.md',
  'Glossary-de': '../../docs/Glossary-de.md',
};
const page = (name: string): string => {
  const path = PAGES[name];
  assert.ok(path, `${name} is not a page of PAGES`);
  return readFileSync(new URL(path, import.meta.url), 'utf8');
};

test('the carrier comes first and is recommended, and the page says that it draws the other way', () => {
  for (const lang of LANGS) {
    const html = ways(lang);
    const col = lang === 'en' ? 0 : 1;
    const at = (['waysWhat', 'waysCarrier', 'waysHand', 'waysNote', 'waysWords'] as const).map((key) => html.indexOf(STRINGS[key][col]));
    assert.ok(at.every((x) => x > 0), at.join());
    assert.deepEqual([...at].sort((a, b) => a - b), at);
  }
  assert.match(STRINGS.waysCarrier[0], /recommended/);
  assert.match(STRINGS.waysCarrier[1], /empfohlen/);
});

test('the page says once what RCbench is for and calls it RCbench throughout, in both languages', () => {
  // waysWhat says what RCbench is for; no chrome text says "Prüfstand" or "bench" for it.
  for (const [key, [en, de]] of Object.entries(STRINGS)) {
    if (key === 'waysWhat') {
      assert.match(en, /^With RCbench you check the electronics in RC models and set them up\.$/);
      assert.match(de, /^Mit der RCbench prüfst du die Elektronik in RC-Modellen und stellst sie ein\.$/);
    }
    assert.doesNotMatch(en, /\bbench\b/i, key);
    assert.doesNotMatch(de, /Prüfstand/, key);
  }
});

test('each link of the card opens a page of docs/ in the language of the page, in a new tab', () => {
  for (const lang of LANGS) {
    const html = ways(lang);
    for (const url of [CARRIER_URL[lang], CARRIER_PARTS_URL[lang], GLOSSARY_URL[lang]]) {
      assert.ok(html.includes(`href="${url}" target="_blank" rel="noopener noreferrer"`), url);
      const [name, anchor] = url.split('/wiki/')[1]!.split('#');
      assert.equal(name!.endsWith('-de'), lang === 'de');
      const text = page(name!);
      if (anchor) assert.match(text, new RegExp(`^## ${anchor}$`, 'im'), url);
    }
  }
});

test('the power node is recommended where the voltage and the current of a speed controller are measured', () => {
  for (const lang of LANGS) {
    const selection = { functions: ['escpow'], owned: [], options: { ...DEFAULT_OPTIONS } };
    const setup = resolve(CATALOGUE, selection);
    const html = chooser({ lang, catalogue: CATALOGUE, setup, options: optionsOf(setup), selection }, false);
    assert.ok(html.includes(STRINGS.vInaSrcHint[lang === 'en' ? 0 : 1]));
    // Both ways stay on offer, and the plain text names the power node first.
    for (const value of ['wired', 'node']) assert.ok(html.includes(`id="o-inaSource-${value}"`), value);
    const plain = FUNCTION_PLAIN.escpow!.more[lang];
    assert.ok(plain.indexOf(lang === 'en' ? 'power node' : 'Leistungsmodul') < plain.indexOf('INA228'));
  }
});

test('the Osoyoo board is offered with the words that it belongs to the way by hand', () => {
  for (const lang of LANGS) {
    const setup = resolve(CATALOGUE, { functions: [], owned: [], options: { ...DEFAULT_OPTIONS } });
    const html = chooser({ lang, catalogue: CATALOGUE, setup, options: optionsOf(setup), selection: { functions: [], owned: [], options: DEFAULT_OPTIONS } }, false);
    assert.ok(html.includes(STRINGS.vConnHint[lang === 'en' ? 0 : 1]));
  }
  const row = CATALOGUE.parts.find((p) => p.id === 'copro')!.buy!.find((b) => b.id === 'osoyoo')!;
  assert.match(row.check.en, /^Only for RCbench wired by hand/);
  assert.match(row.check.de, /^Nur für die von Hand verdrahtete RCbench/);
});
