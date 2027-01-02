// SUMMARY of a plane's batch against the panel: plane-sums.json is written by
// the host program plane_web out of the C readers and plane_sum_make().

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { POSITIONS, STATES } from '../src/gen/plane_tables.ts';
import { readBatch, thenOf } from '../src/plane/batchfile.ts';
import { readPlane } from '../src/plane/planefile.ts';
import { planesIn, runFiles, standing } from '../src/plane/folder.ts';
import type { Picked } from '../src/plane/picked.ts';
import { PLANE_TEXTS, p, w } from '../src/page/plane_texts.ts';
import { NEXT, type Side, type Sum, sumOf } from '../src/plane/sum.ts';

const DATA = JSON.parse(readFileSync(fileURLToPath(new URL('./plane-sums.json', import.meta.url)), 'utf8')) as {
  cases: { last: number; plane: string; batch: string; sum: unknown }[];
  base: { batch: string; plane: string };
  edits: { of: 'batch' | 'plane'; from: string; to: string; err: number; line: number }[];
};
const MARKS = ['', 'NO_SERVO', 'OLD_GOALS', 'OTHER_SERVO'];
const AMPS = ['RAIL', 'ABOVE', 'BUSY', 'PORT'];
const WHYS = ['', 'ALONE', 'NONE', 'AXIS', 'ABOUT', 'WAY', 'REST', 'SUPPLY'];
// plane_file_err_t by its numbers.
const ERRORS = ['OK', 'ARG', 'OVERSIZED', 'NOT_PLANE', 'VERSION', 'NEWER', 'TRUNCATED', 'CHECKSUM', 'MALFORMED', 'KEY', 'TWICE', 'VALUE',
  'MISSING', 'RULE'];

/** A side as plane_web writes it. */
const side = (e: Side): unknown => ({
  key: POSITIONS[e.at]!.key, state: STATES.indexOf(e.state as typeof STATES[number]), mark: MARKS.indexOf(e.mark), amps: AMPS.indexOf(e.amps),
  axis: Number(e.axis), unsure: Number(e.unsure), byPulse: Number(e.byPulse),
  figs: e.figs.map((f) => (f.v === null ? null : [f.v, Number(f.out)])),
});

/** A summary as plane_web writes it. */
const plain = (s: Sum): unknown => ({
  figs: s.figs, total: s.total, apart: s.apart, changed: Number(s.changed), next: s.next === '' ? 0 : NEXT.indexOf(s.next) + 1,
  nextKey: POSITIONS[s.nextAt]?.key ?? '', count: STATES.map((x) => s.count[x] ?? 0),
  rows: s.rows.map((r) => [side(r.left), r.right === null ? null : side(r.right), ...r.diffs.map((d) => [WHYS.indexOf(d.why), d.v])]),
});

test('every batch is summed up as on the panel', () => {
  assert.equal(DATA.cases.length, 51);
  DATA.cases.forEach((c, i) => {
    const plane = readPlane(c.plane);
    const batch = readBatch(c.batch);
    assert.ok(plane.ok && batch.ok, `case ${i}`);
    const s = sumOf(batch.value, thenOf(batch.value, plane.value)!, c.last ? plane.value : null);
    assert.deepEqual(plain(s), c.sum, `case ${i}, ${batch.value.run}`);
  });
});

test('the cases hold each mark, each kind of current and each reason for no difference', () => {
  const text = JSON.stringify(DATA.cases.map((c) => c.sum));
  for (const k of [0, 1, 2, 3]) {
    assert.ok(text.includes(`"mark":${k}`), `mark ${k}`);
    assert.ok(text.includes(`"amps":${k}`), `amps ${k}`);
  }
  WHYS.forEach((w, k) => assert.ok(new RegExp(`,\\[${k},\\d+\\]`).test(text), `why ${w}`));
  NEXT.forEach((n, k) => assert.ok(text.includes(`"next":${k + 1}`), `next ${n}`));
});

test('the linkage check of a row is read, and is none in an older file', () => {
  const rows = DATA.cases.flatMap((c) => {
    const b = readBatch(c.batch);
    return b.ok && b.value.run === 'rudder_auto' ? [...b.value.rows.values()] : [];
  });
  assert.ok(rows.some((r) => r.used !== null && r.used[0] === 27 && r.used[1] === 13 && r.arm === 5 && r.horn === 20));
  assert.ok(rows.some((r) => r.used !== null && r.used[0] > 100 && r.arm === 0 && r.horn === 9));
  const old = DATA.base.batch.replace('format 5', 'format 4').replace(',used_1000us_pct,used_2000us_pct,arm_x,horn_x', '')
    .replace(/,,,,$/gm, '');
  const b = readBatch(old);
  assert.ok(b.ok);
  assert.ok([...b.value.rows.values()].every((r) => r.used === null && r.arm === 0 && r.horn === 0));
});

test('a file the panel refuses is refused with its reason and its line', () => {
  for (const e of DATA.edits) {
    const text = DATA.base[e.of].replace(e.from, () => e.to);
    const r = e.of === 'batch' ? readBatch(text) : readPlane(text);
    assert.deepEqual([e.of, e.from, e.to, r.ok ? 'OK' : r.err, r.ok ? 0 : r.line], [e.of, e.from, e.to, ERRORS[e.err], e.line]);
  }
});

test('line ends of Windows, a byte order mark and commas behind a line change nothing', () => {
  const c = DATA.cases[0]!;
  const crlf = `ï»¿${c.batch.replaceAll('\n', '\r\n')}`;
  assert.deepEqual(readBatch(crlf), readBatch(c.batch));
  const wide = c.batch.replace(/checksum,.*\n/, '').split('\n').map((l) => (l === '' ? l : `${l},,`)).join('\n');
  assert.deepEqual(readBatch(wide), readBatch(c.batch));
});

const pick = (...paths: string[]): Picked[] => paths.map((path) => ({ path, get: () => Promise.reject(new Error('read')) }));

test('a card gives its planes with their batches, the last one first', () => {
  const found = planesIn(pick('CARD/Planes/Discus/batch_002.csv', 'CARD/Planes/Discus/batch_010.csv', 'CARD/Planes/Discus/plane.csv',
    'CARD/Planes/Extra/plane.csv', 'CARD/USER/LOGS/LIMIT007.CSV', 'CARD/Planes/Discus/notes.csv'));
  assert.deepEqual(found.map((p) => [p.name, p.plane !== null, p.batches.map((b) => b.number)]), [['Discus', true, [10, 2]], ['Extra', true, []]]);
});

test('what is left of a deleted plane is no plane, one the panel did not get to delete is', async () => {
  const names = async (...paths: string[]): Promise<string[]> => planesIn(await standing(pick(...paths))).map((p) => p.name);
  assert.deepEqual(await names('C/Planes/A/plane.del', 'C/Planes/A/batch_007.csv', 'C/Planes/B/plane.csv'), ['B']);
  assert.deepEqual(await names('C/Planes/A/PLANE.DEL', 'C/Planes/A/plane.csv', 'C/Planes/A/batch_007.csv'), ['A']);
  assert.deepEqual(await names('C/Planes/A/plane.del', 'C/Planes/A/plane.new', 'C/Planes/A/batch_007.csv'), ['A']);
});

test('one folder under two names is one plane, by its new name', async () => {
  const card = (note: string, ...dirs: string[]): Picked[] => dirs.flatMap((d) => [
    { path: `C/Planes/${d}/plane.csv`, get: () => Promise.reject(new Error('read')) },
    { path: `C/Planes/${d}/plane.ren`, get: () => Promise.resolve(new File([note], 'plane.ren')) },
  ]);
  const names = async (files: Picked[]): Promise<string[]> => planesIn(await standing(files)).map((p) => p.name);
  assert.deepEqual(await names(card('Discus\nVentus\n', 'Discus', 'Ventus')), ['Ventus']);
  assert.deepEqual(await names(card('Discus 330\nVentus\n', 'DISCUS~1', 'VENTUS')), ['VENTUS']);
  // A change of case alone.
  assert.deepEqual(await names(card('discus\nDiscus\n', 'discus', 'Discus')), ['Discus']);
  // The rename was cut before or after both names stood: one is there.
  assert.deepEqual(await names(card('Discus\nVentus\n', 'Discus')), ['Discus']);
  // Another rename's note, or a piece of one, hides nothing.
  assert.deepEqual(await names([...card('Discus\nVentus\n', 'Discus'), ...card('Extra\nVentus\n', 'Ventus')]), ['Discus', 'Ventus']);
  assert.deepEqual(await names(card('Discus\nVen', 'Discus', 'Ventus')), ['Discus', 'Ventus']);
});

test('two planes picked together are told by the file that is there twice', () => {
  const twice = (...paths: string[]): string[] => planesIn(pick(...paths)).map((p) => p.twice);
  assert.deepEqual(twice('plane.csv', 'batch_007.csv', 'plane.csv'), ['plane.csv']);
  assert.deepEqual(twice('plane.csv', 'batch_007.csv', 'batch_008.csv', 'batch_007.csv'), ['batch_007.csv']);
  assert.deepEqual(twice('C/Planes/A/plane.csv', 'C/Planes/A/batch_007.csv', 'C/Planes/B/plane.csv', 'C/Planes/B/batch_007.csv'), ['', '']);
});

test('a run is found in its servo\'s folder, not by its bare name in another one', () => {
  const files = pick('CARD/Servos/KST_X10-0000B/limit run_007.csv', 'CARD/Servos/KST_X10-0000A/LIMIT RUN_007.CSV', 'CARD/USER/LOGS/LIMIT007.CSV',
    'limit run_007.csv');
  assert.deepEqual(runFiles(files, 'KST_X10-0000A', 'limit run_007.csv').map((r) => [r.file.path, r.sure]),
    [['CARD/Servos/KST_X10-0000A/LIMIT RUN_007.CSV', true], ['limit run_007.csv', false]]);
  assert.deepEqual(runFiles(files, 'KST_X10-0000A', 'LIMIT007.CSV').map((r) => r.file.path), ['CARD/USER/LOGS/LIMIT007.CSV']);
  assert.deepEqual(runFiles(files.slice(0, 1), 'KST_X10-0000A', 'limit run_007.csv'), []);
  assert.deepEqual(runFiles(files, 'KST_X10-0000A', ''), []);
});

test('the sentences around a batch stand in both languages with the same placeholders', () => {
  const vars = (s: string): string[] => [...s.matchAll(/\{(\w+)\}/g)].map((m) => m[1]!).sort();
  for (const [key, [en, de]] of Object.entries(PLANE_TEXTS)) {
    assert.ok(en.length > 0 && de.length > 0, key);
    assert.deepEqual(vars(en), vars(de), key);
  }
  assert.equal(p('de', 'noRun', { run: 'limit run_007.csv' }), 'limit run_007.csv ist nicht unter den geöffneten Dateien.');
});

test('a word of the panel takes its arguments in order, padded as there', () => {
  assert.equal(w('en', 'batch', 7), 'BATCH 007');
  assert.equal(w('de', 'someOk', 'RUDER AUTO', 4, 6), 'RUDER AUTO: 4 VON 6 BESTANDEN');
  assert.equal(w('en', 'asked', '20.3°', 20, 0.5), '20.3° (ASKED 20.0°, TOL. 0.5°)');
});
