// The strings of the page, of Advanced mode and of the board check: both languages, the same placeholders, a name for each board and the start language.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { ALL_KEYS, browserLang, hasKey, nextKey, strings, t } from '../src/i18n.ts';
import { DE } from '../src/panel_words.ts';
import { ADV_KEYS, advStrings, tAdv } from '../src/i18n_adv.ts';
import { PLAIN_KEYS, isPlainKey, plainStrings, tPlain } from '../src/i18n_plain.ts';
import { BOARDS } from '../src/boards.ts';
import { INST_KEYS, instStrings, tInst } from '../src/installed_read.ts';

const vars = (s: string): string[] => [...s.matchAll(/\{(\w+)\}/g)].map((m) => m[1]!).sort();

test('every string has an English and a German text with the same placeholders', () => {
  for (const key of ALL_KEYS) {
    const [en, de] = strings(key);
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
    assert.doesNotMatch(en + de, /!/, `${key} carries an exclamation mark`);
  }
});

test('every Advanced string has an English and a German text with the same placeholders', () => {
  for (const key of ADV_KEYS) {
    const [en, de] = advStrings(key);
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
    assert.doesNotMatch(en + de, /!/, `${key} carries an exclamation mark`);
  }
  assert.match(tAdv('de', 'sigMismatch', { file: 'a.sig' }), /a\.sig/);
});

test('every string of the board check has an English and a German text with the same placeholders', () => {
  for (const key of INST_KEYS) {
    const [en, de] = instStrings(key);
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
    assert.doesNotMatch(en + de, /!/, `${key} carries an exclamation mark`);
  }
  for (const b of BOARDS) if (b.chip !== 'rp2350') assert.ok(INST_KEYS.includes(`n_${b.id}` as never), b.id);
  assert.match(tInst('de', 'u_unread', { x: 'timeout' }), /timeout/);
});

/** Words that the short path leaves to the technical details. */
const TECHNICAL = /BOOTSEL|PICOBOOT|SHA|manifest|\bslot|offset|partition|baud|firmware|flash|release|image\b|WebUSB|Web Serial|UF2|NVS|0x/i;

test('the short path has both languages, the same placeholders and none of the technical words', () => {
  for (const key of PLAIN_KEYS) {
    const [en, de] = plainStrings(key);
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
    assert.doesNotMatch(en + de, /!/, `${key} carries an exclamation mark`);
    if (key !== 'bootAlt') assert.doesNotMatch(en + de, TECHNICAL, key);
    // One name per part, and current only where current is meant.
    assert.doesNotMatch(de, /Bildschirm|Display|Touchpad|Strom/, key);
  }
  assert.equal(tPlain('de', 'progress', { step: 'Schreiben', pct: 40 }), 'Schreiben: 40%');
});

test('every refusal of the short path says that nothing is written, or what to press next', () => {
  for (const key of PLAIN_KEYS.filter((k) => k.startsWith('bad'))) {
    assert.match(plainStrings(key)[0], /[Nn]othing (is|was) |CONNECT|WRITE/, key);
    assert.match(plainStrings(key)[1], /nichts ge|VERBINDEN|SCHREIBEN/, key);
  }
});

test('the short path names the buttons as the page does, and has every text of its boards', () => {
  for (const [key, button] of [['panel2', 'connectEsp'], ['iomcu3', 'connectPico'], ['go_panel', 'write'], ['badFetch', 'retry'],
    ['badTransfer', 'connectAgain'], ['badBoard', 'cancel'], ['badNone', 'back']] as const) {
    for (const i of [0, 1] as const) assert.ok(plainStrings(key)[i].includes(strings(button)[i]), `${key} ${button}`);
  }
  for (const i of [0, 1] as const) assert.ok(plainStrings('go_panel')[i].includes(strings('sDone')[i]), 'go_panel names Done');
  for (const id of ['panel', 'iomcu', 'iomcu-rbmod']) assert.ok(isPlainKey(`next_${id}`), id);
  for (const id of ['iomcu', 'iomcu-rbmod']) for (const k of ['power', 'bsub', 'link']) assert.ok(isPlainKey(`${k}_${id}`), `${k} ${id}`);
});

test('the link after the carrier leads to a heading of the guide in both languages', () => {
  const read = (f: string): string => readFileSync(new URL(f, import.meta.url), 'utf8');
  assert.match(read('../../docs/BuildCarrier.md'), /^## First power$/m);
  assert.match(read('../../docs/BuildCarrier-de.md'), /^## Erstes Einschalten$/m);
});

test('every board has a name in both languages', () => {
  for (const b of BOARDS) assert.ok(hasKey(`b_${b.id}`), b.id);
});

test('every ESP32 board has its name in the installed-firmware texts, and a connect hint', () => {
  for (const b of BOARDS.filter((x) => x.chip !== 'rp2350')) {
    assert.ok(INST_KEYS.includes(`n_${b.id}` as never), b.id);
    assert.ok(hasKey(`cn_${b.id}`), b.id);
  }
});

test('the K518 hint names its BOOT key, the cable and the plug orientation; the 1.85 hint its socket', () => {
  assert.match(strings('cn_dial-k518')[0], /BOOT \(GPIO0.*pinhole.*USB-C to USB-C too.*turn the plug over/s);
  assert.match(strings('cn_dial-k518')[1], /BOOT \(GPIO0.*auch USB-C auf USB-C.*Stecker um/s);
  assert.match(strings('cn_node-ws185')[0], /J3.*BOOT \(IO0\)/s);
  assert.match(strings('cn_node-srv')[0], /XT60.*BOOT \(IO0\)/s);
});

test('Done names both roles of the 1.85 node and of the 1.69 node', () => {
  for (const k of ['nx_node-ws185', 'nx_node-ws169'] as const) {
    assert.match(strings(k)[0], /stays bound.*never bound: bind it.*ANGLE NODE.*POWER NODE/s);
    assert.match(strings(k)[1], new RegExp(`bleibt gebunden.*${DE.ANODE_ENTRY}.*${DE.PNODE_ENTRY}`, 's'));
  }
});

test('the 1.69 hint keeps the cell on the board and names BOOT', () => {
  assert.match(strings('cn_node-ws169')[0], /^The cell stays on the board\..*hold BOOT \(IO0\), press and release RST/s);
  assert.match(strings('cn_node-ws169')[1], /^Der Akku bleibt am Board\..*halte BOOT \(IO0\), drücke und lass RST los/s);
});

test('no text holds BOOT while the cable goes in, but for the K518, whose reset key is not known', () => {
  const plugIn = /hold[^.]*(while you plug|, plug (in )?the)|[Hh]alte[^.]*(während du|, stecke)/;
  for (const key of ALL_KEYS.filter((k) => k !== 'cn_dial-k518')) {
    // The hint for every serial board names the K518 as the exception.
    const [en, de] = strings(key).map((s) => s.replace(/(Only the K518|Nur beim K518):[^.]*\./, ''));
    assert.doesNotMatch(en, plugIn, key);
    assert.doesNotMatch(de, plugIn, key);
  }
  for (const key of PLAIN_KEYS) for (const s of plainStrings(key)) assert.doesNotMatch(s, plugIn, key);
  for (const s of [...strings('bootselManual'), ...plainStrings('iomcu2')]) assert.match(s, /BOOT.*RESET.*BOOT/s);
});

test('the discontinued C6-1.47 node has a name for the board check and no other text', () => {
  assert.deepEqual(instStrings('n_node-c6147'), ['C6-1.47 node (discontinued)', 'C6-1.47-Modul (eingestellt)']);
  for (const k of ['b_', 'cn_', 'nx_']) assert.equal(hasKey(`${k}node-c6147`), false, k);
});

test('the start language follows the browser', () => {
  assert.equal(browserLang(['de-DE', 'en']), 'de');
  assert.equal(browserLang(['en-GB', 'de']), 'en');
  assert.equal(browserLang(['fr']), 'en');
  assert.equal(browserLang([]), 'en');
});

test('placeholders are filled, unknown ones stay', () => {
  assert.equal(t('en', 'noImage', { tag: 'v0.23.15' }), 'Release v0.23.15 carries no image for this board.');
  assert.match(t('de', 'connected', {}), /\{x\}/);
});

test('Done: the Dial names its kept binding after a write that kept the NVS, and asks to bind after one that did not', () => {
  assert.equal(nextKey('dial', false), 'nx_dial');
  assert.equal(nextKey('dial', true), 'nk_dial');
  assert.match(strings('nx_dial')[0], /shows NOT BOUND/);
  assert.match(strings('nk_dial')[0], /keeps its settings and its binding/);
  assert.match(strings('nk_dial')[1], /behält seine Einstellungen und seine Bindung/);
  // A node is bound by its address on the panel: the same line either way, naming both cases.
  for (const id of ['node-display', 'node-pwr', 'node-bal', 'node-ws185', 'node-ws169']) {
    assert.equal(nextKey(id, true), `nx_${id}`, id);
    assert.equal(nextKey(id, false), `nx_${id}`, id);
    assert.match(strings(`nx_${id}` as never)[0], /stays bound.*never bound: bind it/, id);
  }
  for (const id of ['panel', 'iomcu', 'iomcu-rbmod', 'c6']) {
    assert.equal(nextKey(id, true), `nx_${id}`, id);
    assert.equal(nextKey(id, false), `nx_${id}`, id);
  }
  // The servo node's line names the advertising name, the role, both IOmcu boards and the panel entry that binds it.
  assert.equal(nextKey('node-srv', true), 'nx_node-srv');
  assert.match(strings('nx_node-srv')[0], /rcbench-srv-XXXX.*servo role.*Core2350B.*servo node\(9x\).*SETUP > WIRELESS > SERVO NODE/);
  assert.match(strings('nx_node-srv')[1], /rcbench-srv-XXXX.*Servo-Rolle.*Core2350B.*Servo Modul\(9x\).*SETUP > WIRELESS > SERVO MODUL/);
  assert.equal(nextKey('dial-k518', false), 'nx_dial-k518');
  assert.equal(nextKey('dial-k518', true), 'nk_dial-k518');
  assert.match(strings('nx_dial-k518')[0], /K518 shows NOT BOUND/);
  assert.match(strings('nk_dial-k518')[1], /behält seine Einstellungen und seine Bindung/);
  assert.equal(nextKey('core2350b', true), null);
});

test('German device names follow the panel: Auswuchtmodul, Leistungsmodul, C6-Funk', () => {
  for (const key of ALL_KEYS) assert.doesNotMatch(strings(key)[1], /Balance-Modul|Funkchip|Funkgerät/, key);
  assert.equal(t('de', 'b_node-bal'), 'Auswuchtmodul');
  assert.equal(t('de', 'b_node-pwr'), 'Leistungsmodul');
});
