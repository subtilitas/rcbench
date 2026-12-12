// The names and presets of the panel (log_name.c, log_preset.c) and the
// reader's number rules at their edges.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { analyse, timeRunsBack } from '../src/reader/csv.ts';
import { nameParse, presetByName, presetMatch, presetPicks } from '../src/reader/presets.ts';
import { evidenceOf, parseWith, splitValue, unitFromHeader, wellFormed } from '../src/reader/numbers.ts';
import { sniff } from '../src/reader/rows.ts';
import { PRESETS, KIND_TEXT } from '../src/gen/tables.ts';
import { ALL_KEYS, kindText, strings, t, browserLang } from '../src/i18n.ts';

test('run names: plain, labelled, any case, reports, out of range', () => {
  assert.deepEqual(nameParse('MOTOR042.CSV'), { n: 42, prefix: 'MOTOR', report: false });
  assert.deepEqual(nameParse('motor042_kv1200.csv'), { n: 42, prefix: 'MOTOR', report: false });
  assert.deepEqual(nameParse('LIMIT004.TXT'), { n: 4, prefix: 'LIMIT', report: true });
  assert.deepEqual(nameParse('ESC001.CSV'), { n: 1, prefix: 'ESC', report: false });
  assert.equal(nameParse('MOTOR000.CSV'), null);
  assert.equal(nameParse('MOTOR42.CSV'), null);
  assert.equal(nameParse('MOTOR042_.CSV'), null);
  assert.equal(nameParse('MOTOR042x.CSV'), null);
  assert.equal(nameParse('MOTOR042.CSV.bak'), null);
  assert.equal(presetByName('SUPPL999.CSV'), 'SUPPL');
  assert.equal(presetByName('RUDDR001.CSV'), 'RUDDR_SEARCH');
  assert.equal(presetByName('BENCH001.CSV'), 'SERVO');
  assert.equal(presetByName('ATEST001.TXT'), 'NONE');
  assert.equal(presetByName('data.csv'), 'NONE');
});

test('a header decides before the name; a foreign CSV matches none', () => {
  const motor = analyse('time (s);rpm (rpm);throttle (%)\n0;1;2\n1;2;3\n').an;
  assert.equal(presetMatch(motor, 'SERVO001.CSV'), 'MOTOR');
  const foreign = analyse('a,b\n1,2\n3,4\n').an;
  assert.equal(presetMatch(foreign, 'notes.csv'), 'NONE');
  assert.equal(presetMatch(foreign, 'SUPPL002.CSV'), 'SUPPL');
  assert.equal(presetMatch(null, null), 'NONE');
});

test('a preset column the file lacks is left out; a time series takes its channel', () => {
  const an = analyse('time (s);current (A);ch2 current (A);voltage (V)\n0;;1;5\n1;;2;5\n').an;
  // current is empty: not numeric; ch2 current takes its place.
  assert.deepEqual(presetPicks('MOTOR', an, 4), [2, 3]);
  assert.deepEqual(presetPicks('NONE', an, 4), []);
  // SERVO PULSE takes the channel too, its pulse first (log_preset.c).
  const servo = analyse('time (s);pulse (us);current (A);ch1 current (A);angle (deg);source\n0;1500;;1;2;m\n1;1600;;2;3;m\n').an;
  assert.deepEqual(presetPicks('SERVO_PULSE', servo, 4), [1, 3, 4]);
  assert.equal(presetMatch(servo, 'SERVO001.CSV'), 'SERVO');
});

test('the generated presets carry the panel\'s eight kinds and their words', () => {
  assert.deepEqual(PRESETS.map((p) => p.id), ['LIMIT', 'RUDDR_SEARCH', 'RUDDR_STEPS', 'ATEST', 'SERVO', 'MOTOR', 'SUPPL', 'SERVO_PULSE', 'RSRV']);
  assert.equal(Object.keys(KIND_TEXT).length, 7);
  assert.equal(kindText('en', 'RSRV'), 'SERVO NODE LOG');
  assert.equal(kindText('en', 'RUDDR_STEPS'), 'RUDDER AUTO');
  assert.equal(kindText('de', 'SUPPL'), 'NETZTEIL-LAUF');
  assert.equal(kindText('en', 'NONE'), 'CSV FILE');
});

test('cells at the edges of the number rules', () => {
  assert.equal(evidenceOf('1,234'), 'AMBIGUOUS');
  assert.equal(evidenceOf('0,234'), 'DE');
  assert.equal(evidenceOf('1234,567'), 'DE');
  assert.equal(evidenceOf('192.168.0.1'), 'NONE');
  assert.equal(evidenceOf('1.234.567'), 'DE');
  assert.equal(parseWith('1.234,5', 'DE'), 1234.5);
  assert.equal(parseWith('1.234,5', 'EN'), null);
  assert.equal(parseWith('>65535', 'EN'), 65535);
  assert.equal(parseWith('1e400', 'EN'), null);
  assert.equal(parseWith('- 3', 'EN'), -3);
  assert.equal(parseWith('2024-01-15T10:00', 'EN'), null);
  assert.equal(parseWith('12:30', 'EN'), null);
  assert.equal(parseWith('1\u00c2\u00a0234,5V', 'DE'), 1234.5);
  // 39 digits are a number; 40 are not.
  assert.notEqual(splitValue('1'.repeat(39)), null);
  assert.equal(splitValue('1'.repeat(40)), null);
  assert.equal(wellFormed('12,34,567', 'EN'), false);
  assert.deepEqual(unitFromHeader('voltage (V)', 28), { name: 'voltage', unit: 'V' });
  assert.deepEqual(unitFromHeader('gyroADC[0]', 28), { name: 'gyroADC[0]', unit: '' });
  assert.deepEqual(unitFromHeader('altitude m', 28), { name: 'altitude', unit: 'm' });
  assert.deepEqual(unitFromHeader('power output', 28), { name: 'power output', unit: '' });
});

test('the sniffer takes the consistent split over the wide one', () => {
  assert.equal(sniff('a;b;c\n1,5;2;3\n4;5,5;6\n'), ';');
  assert.equal(sniff('a\tb\n1\t2\n'), '\t');
  assert.equal(sniff(''), ',');
  assert.equal(sniff('one column\n1\n'), ',');
});

test('every string has an English and a German text with the same placeholders', () => {
  const vars = (s: string): string[] => [...s.matchAll(/\{(\w+)\}/g)].map((m) => m[1]!).sort();
  for (const key of ALL_KEYS) {
    const [en, de] = strings(key);
    if (key === 'err_OK') continue;
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
    assert.doesNotMatch(en + de, /!/, key);
  }
  assert.equal(t('de', 'row', { n: 7 }), 'ZEILE 7');
  assert.equal(browserLang(['de-AT', 'en']), 'de');
  assert.equal(browserLang(['fr']), 'en');
  assert.equal(browserLang([]), 'en');
});

test('a time runs back below the last finite time before it', () => {
  assert.equal(timeRunsBack([0, 1, 1, 2]), false);
  assert.equal(timeRunsBack([0, 2, 1]), true);
  assert.equal(timeRunsBack([0, NaN, 2, NaN, 3]), false);
  assert.equal(timeRunsBack([0, 3, NaN, 2]), true);
  assert.equal(timeRunsBack([]), false);
});
