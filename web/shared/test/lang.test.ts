// The language of the web apps: the stored choice, the keys of earlier versions, a store that refuses, and the switch.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import {
  LANG_KEY, type Store, bindLang, browserLang, fill, langOf, pick, readLang, showLang, startLang, writeLang,
} from '../lang.ts';

/** A store in memory. `items` is what it holds. */
function memory(first: Record<string, string> = {}): Store & { items: Map<string, string> } {
  const items = new Map<string, string>(Object.entries(first));
  return { items, getItem: (key) => items.get(key) ?? null, setItem: (key, value) => { items.set(key, value); } };
}
const json = (value: unknown): string => JSON.stringify(value);
const denied = (): never => { throw new DOMException('denied', 'SecurityError'); };

test('the browser language is German for a browser that prefers German', () => {
  assert.equal(browserLang(['de']), 'de');
  assert.equal(browserLang(['de-AT', 'en']), 'de');
  assert.equal(browserLang(['DE-ch']), 'de');
  assert.equal(browserLang(['en-GB', 'de']), 'en');
  assert.equal(browserLang(['fr']), 'en');
  assert.equal(browserLang(['']), 'en');
  assert.equal(browserLang([]), 'en');
});

test('a chosen language is stored under one key and read back', () => {
  const store = memory();
  assert.equal(readLang(store), null);
  assert.equal(writeLang(store, 'de'), true);
  assert.deepEqual([...store.items], [[LANG_KEY, 'de']]);
  assert.equal(readLang(store), 'de');
  assert.equal(writeLang(store, 'en'), true);
  assert.equal(readLang(store), 'en');
});

test('a stored value that is no language reads as none', () => {
  for (const raw of ['', 'fr', 'DE', 'de-DE', ' de', '"de"', '{"lang":"de"}', 'x'.repeat(5000)]) {
    assert.equal(readLang(memory({ [LANG_KEY]: raw })), null, raw.slice(0, 20));
  }
});

test('the language of the old key of each app is taken over and stored under the shared key', () => {
  const old: Array<[string, string, string]> = [
    ['configurator', 'rcbench.configurator', json({ v: 1, lang: 'de', setup: 'v=1&f=servo' })],
    ['flasher', 'rcbench.flasher', json({ v: 1, lang: 'de' })],
    ['inlay', 'rcbench-inlay-lang', 'de'],
  ];
  for (const [app, key, raw] of old) {
    const store = memory({ [key]: raw });
    assert.equal(readLang(store), 'de', app);
    assert.equal(store.items.get(LANG_KEY), 'de', app);
    // The old key stays as it was: an older page still reads it.
    assert.equal(store.items.get(key), raw, app);
  }
});

test('the shared key wins over every old key', () => {
  const store = memory({ [LANG_KEY]: 'en', 'rcbench.flasher': json({ lang: 'de' }), 'rcbench-inlay-lang': 'de' });
  assert.equal(readLang(store), 'en');
  assert.equal(readLang(store, 'inlay'), 'en');
});

test('with no shared key the app reads its own old key first', () => {
  const items = { 'rcbench.configurator': json({ v: 1, lang: 'en' }), 'rcbench.flasher': json({ lang: 'de' }), 'rcbench-inlay-lang': 'en' };
  assert.equal(readLang(memory(items), 'flasher'), 'de');
  assert.equal(readLang(memory(items), 'inlay'), 'en');
  assert.equal(readLang(memory(items), 'configurator'), 'en');
  // No app named: the configurator, the flasher, the inlay creator, in that order.
  assert.equal(readLang(memory({ ...items, 'rcbench.configurator': json({ v: 1, setup: 'v=1' }) })), 'de');
});

test('an old value that does not pass the check is skipped', () => {
  const none = ['', '{', 'null', '[]', '"de"', json({ lang: 'fr' }), json({ lang: 7 }), json({ lang: null }), json({ v: 1, lang: ['de'] })];
  for (const raw of none) {
    assert.equal(readLang(memory({ 'rcbench.flasher': raw })), null, raw);
    assert.equal(readLang(memory({ 'rcbench.configurator': raw })), null, raw);
  }
  // The configurator wrote its version with it: another version is not read.
  for (const v of [0, 2, '1', null]) assert.equal(readLang(memory({ 'rcbench.configurator': json({ v, lang: 'de' }) })), null, String(v));
  assert.equal(readLang(memory({ 'rcbench.configurator': json({ lang: 'de' }) })), null);
  assert.equal(readLang(memory({ 'rcbench-inlay-lang': 'fr' })), null);
  // A damaged old key does not hide the next one.
  assert.equal(readLang(memory({ 'rcbench.configurator': '{', 'rcbench.flasher': json({ lang: 'de' }) })), 'de');
  // A stored value of the largest length is read and 1 character more is not.
  const padded = (length: number): string => {
    const head = json({ v: 1, lang: 'de', pad: '' });
    return json({ v: 1, lang: 'de', pad: 'x'.repeat(length - head.length) });
  };
  assert.equal(padded(4096).length, 4096);
  assert.equal(readLang(memory({ 'rcbench.configurator': padded(4096) })), 'de');
  assert.equal(readLang(memory({ 'rcbench.configurator': padded(4097) })), null);
});

test('no store, a store that throws and a store that returns no string read as no choice', () => {
  assert.equal(readLang(null), null);
  assert.equal(readLang({ getItem: denied, setItem: denied }), null);
  for (const value of [undefined, 1, {}, []]) {
    assert.equal(readLang({ getItem: () => value as unknown as string, setItem: () => undefined }), null);
  }
});

test('a store that refuses the write keeps the page at work', () => {
  const full = (): never => { throw new DOMException('full', 'QuotaExceededError'); };
  assert.equal(writeLang(null, 'de'), false);
  assert.equal(writeLang({ getItem: () => null, setItem: denied }, 'de'), false);
  // An old key is still read when the shared key cannot be written.
  const store = memory({ 'rcbench.flasher': json({ lang: 'de' }) });
  assert.equal(readLang({ getItem: store.getItem, setItem: full }), 'de');
  assert.equal(store.items.has(LANG_KEY), false);
  // The value from before a refused write stays.
  const kept = memory({ [LANG_KEY]: 'en' });
  assert.equal(writeLang({ getItem: kept.getItem, setItem: full }, 'de'), false);
  assert.equal(readLang(kept), 'en');
});

test('the start language is the chosen one, else the browser language', () => {
  assert.equal(startLang(memory(), ['de-DE']), 'de');
  assert.equal(startLang(memory({ [LANG_KEY]: 'en' }), ['de-DE']), 'en');
  assert.equal(startLang(null, ['de-DE']), 'de');
  assert.equal(startLang({ getItem: denied, setItem: denied }, ['en-GB']), 'en');
  assert.equal(startLang(memory({ 'rcbench-inlay-lang': 'de' }), ['en-GB'], 'inlay'), 'de');
});

test('a string pair gives the string of the language and a template takes its values', () => {
  assert.equal(pick(['Yes', 'Ja'], 'en'), 'Yes');
  assert.equal(pick(['Yes', 'Ja'], 'de'), 'Ja');
  assert.equal(fill('{n} of {m}', { n: 1, m: 'x' }), '1 of x');
  assert.equal(fill('{a}{a}', { a: 'b' }), 'bb');
  assert.equal(fill('{missing} stays', {}), '{missing} stays');
  assert.equal(fill('no names'), 'no names');
  // A value that holds a name is not filled again.
  assert.equal(fill('{a} {b}', { a: '{b}', b: 'x' }), '{b} x');
  assert.equal(fill('{a}', { a: 0 }), '0');
});

/** A button of the switch with the part of the DOM the module uses. */
function button(lang: string): HTMLElement & { fire: () => void; pressed: string | null } {
  const handlers: Array<() => void> = [];
  const b = {
    dataset: { lang },
    pressed: null as string | null,
    setAttribute(name: string, value: string) { if (name === 'aria-pressed') this.pressed = value; },
    addEventListener(_type: string, h: () => void) { handlers.push(h); },
    fire() { for (const h of handlers) h(); },
  };
  return b as unknown as HTMLElement & { fire: () => void; pressed: string | null };
}

test('the switch marks the language in the document and reports a click', () => {
  const buttons = [button('en'), button('de')];
  const doc = { documentElement: { lang: 'en' }, querySelectorAll: () => buttons } as unknown as Document;
  showLang('de', doc);
  assert.equal(doc.documentElement.lang, 'de');
  assert.deepEqual(buttons.map((b) => b.pressed), ['false', 'true']);
  const picked: string[] = [];
  bindLang((lang) => picked.push(lang), doc);
  buttons[1]!.fire();
  buttons[0]!.fire();
  assert.deepEqual(picked, ['de', 'en']);
  assert.equal(langOf(buttons[0]!), 'en');
  assert.equal(langOf(null), null);
  assert.equal(langOf({ dataset: { lang: 'fr' } } as unknown as Element), null);
  assert.equal(langOf({ dataset: {} } as unknown as Element), null);
});
