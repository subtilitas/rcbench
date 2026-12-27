// The strings of the page: both languages, the same placeholders, the writing rules and the start language.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { ALL_KEYS, browserLang, strings, t } from '../src/i18n.ts';

const holes = (s: string): string[] => [...s.matchAll(/\{(\w+)\}/g)].map((m) => m[1] as string).sort();

test('every string has an English and a German text with the same placeholders', () => {
  for (const key of ALL_KEYS) {
    const [en, de] = strings(key);
    assert.ok(en !== '' && de !== '', key);
    assert.deepEqual(holes(en), holes(de), key);
  }
});

test('a number and mm are written without a space', () => {
  for (const key of ALL_KEYS) for (const text of strings(key)) assert.ok(!/\d mm\b/.test(text), `${key}: ${text}`);
});

test('placeholders are filled', () => {
  assert.equal(t('en', 'issueOutside', { a: 'x' }), 'x reaches outside the box.');
  assert.equal(t('de', 'issueOutside', { a: 'x' }), 'x ragt aus der Box heraus.');
});

test('the start language follows the browser', () => {
  assert.equal(browserLang(['de-AT', 'en']), 'de');
  assert.equal(browserLang(['en-GB']), 'en');
  assert.equal(browserLang([]), 'en');
});

test('the notice about elements that left the catalogue names their count and kinds', () => {
  assert.equal(t('en', 'goneOne', { names: 'C6-1.47 node' }), '1 element is no longer in the catalogue and was left out: C6-1.47 node');
  assert.equal(t('de', 'goneOne', { names: 'C6-1.47-Modul' }), '1 Element ist nicht mehr im Katalog und wurde weggelassen: C6-1.47-Modul');
  assert.equal(t('en', 'goneMany', { n: 3, names: 'a, b' }), '3 elements are no longer in the catalogue and were left out: a, b');
  assert.equal(t('de', 'goneMany', { n: 3, names: 'a, b' }), '3 Elemente sind nicht mehr im Katalog und wurden weggelassen: a, b');
});
