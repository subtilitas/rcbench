// The XY graph's traces and markers (the rules of shared/logfile/log_marks.c)
// and the comparison's arithmetic: where each file's rows stand, the x
// range and the matched range of up to 4 files, one scale a lane over them
// all, the nearest row, the files that may join, and the conditions
// marked unlike file 1's.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { analyse } from '../src/reader/csv.ts';
import { byteString } from '../src/reader/bytes.ts';
import { SIDE_HIGH, SIDE_LOW, TRACE_NONE, marksRead, traceOf } from '../src/plot/marks.ts';
import { linkStart, linkStep, sweepSplit } from '../src/plot/sweep.ts';
import {
  type Run, differs, drawnRange, firstLanes, firstRow, joinRefusal, laneField, laneScale, layoutOf, minSpanOf, matchedRange, nearestRow, readRun,
  statsInView, stepRow, xRange,
} from '../src/runs.ts';

const CASES = fileURLToPath(new URL('./cases/', import.meta.url));
const FIGS = fileURLToPath(new URL('./figures/', import.meta.url));
const text = (path: string): string => byteString(readFileSync(path));
const LIMIT = text(`${CASES}LIMIT003.CSV`);
const RUDDR = text(`${CASES}RUDDR002.CSV`);

function run(name: string, t: string): Run {
  const { err, run: r } = readRun(name, t);
  assert.equal(err, 'OK');
  return r!;
}

const marksOf = (t: string, id: 'LIMIT' | 'RUDDR_SEARCH' | 'RUDDR_STEPS') => marksRead(t, analyse(t).an, id);

test('LIMIT: a trace a search and side, CENTER, BOUND and END POINT a side, FREE and THRESHOLD levels', () => {
  const mk = marksOf(LIMIT, 'LIMIT');
  assert.equal(mk.rows, 20);
  assert.deepEqual(mk.traces.map((t) => [t.search, t.side, t.dashed]), [[1, SIDE_LOW, false], [1, SIDE_HIGH, false]]);
  assert.equal(traceOf(mk, 0), 0);
  assert.equal(traceOf(mk, 19), 1);
  const lines = mk.marks.filter((m) => !m.level).map((m) => `${m.kind}@${m.at}`);
  assert.deepEqual(lines, ['CENTER@1500', 'BOUND@1140', 'END@1165', 'BOUND@1860', 'END@1835']);
  const levels = mk.marks.filter((m) => m.level).map((m) => [m.kind, Math.round(m.at * 1000), m.x0, m.x1]);
  assert.deepEqual(levels, [['FREE', 50, 1500, 1140], ['THRESHOLD', 200, 1500, 1140], ['FREE', 50, 1500, 1860], ['THRESHOLD', 200, 1500, 1860]]);
});

test('LIMIT: a later search is a dashed trace; a side that did not bind gets LAST at its outermost pulse', () => {
  const t = text(`${FIGS}limit-two-sides.csv`);
  const mk = marksOf(t, 'LIMIT');
  assert.deepEqual(mk.traces.map((x) => [x.search, x.side, x.dashed]), [[1, SIDE_LOW, false], [1, SIDE_HIGH, false], [2, SIDE_HIGH, true]]);
  const lines = mk.marks.filter((m) => !m.level).map((m) => `${m.kind}@${m.at}`);
  // The high side bound in search 2 at 1540us, its outermost pulse: no LAST.
  assert.deepEqual(lines, ['CENTER@1500', 'BOUND@1450', 'END@1475', 'BOUND@1540', 'END@1515']);
  const unbound = t.split('\n').filter((l) => !l.includes(';BOUND;')).join('\n');
  const um = marksOf(unbound, 'LIMIT');
  assert.deepEqual(um.marks.filter((m) => !m.level).map((m) => `${m.kind}@${m.at}`), ['CENTER@1500', 'LAST@1460', 'LAST@1530']);
});

test('RUDDR SEARCH: the SEARCH rows, CENTER at the first, one END POINT a side, LAST where a trace ends short of it', () => {
  const mk = marksOf(RUDDR, 'RUDDR_SEARCH');
  assert.equal(mk.traces.length, 1);
  assert.equal(mk.traces[0]!.side, SIDE_LOW);
  for (let i = 0; i < 10; i++) assert.equal(traceOf(mk, i), TRACE_NONE);
  for (let i = 10; i < 15; i++) assert.equal(traceOf(mk, i), 0);
  assert.deepEqual(mk.marks.map((m) => `${m.kind}@${m.at}`), ['CENTER@1180', 'END@1000', 'LAST@1160']);
  // A search that turns back starts a new trace on the other side.
  const back = `${RUDDR}16;1200;S;270;-26.0;;;;;SEARCH;1165;0.270;\n17;1200;S;300;-25.0;;;;;SEARCH;1170;0.300;\n`;
  const bm = marksOf(back, 'RUDDR_SEARCH');
  assert.deepEqual(bm.traces.map((t) => t.side), [SIDE_LOW, SIDE_HIGH]);
});

test('RUDDR STEPS: a trace a side (us), WARN where within is 0, TICK where write is above 0; a file without kind reads write', () => {
  const mk = marksOf(RUDDR, 'RUDDR_STEPS');
  assert.equal(mk.traces.length, 10);
  assert.ok((mk.row[0]! & 0x10) !== 0, 'row 1 is outside its tolerance');
  assert.ok((mk.row[0]! & 0x20) === 0, 'row 1 wrote nothing');
  assert.ok((mk.row[1]! & 0x30) === 0x30);
  assert.ok((mk.row[6]! & 0x10) === 0);
  assert.equal(traceOf(mk, 12), TRACE_NONE);
  assert.equal(mk.traces[0]!.side, SIDE_LOW);
  assert.equal(mk.traces[9]!.side, SIDE_HIGH);
  // Firmware 0.23.17 wrote no kind: S, V or a count in write.
  const old = RUDDR.split('\n').map((l) => l.split(';').slice(0, 9).join(';')).join('\n');
  const om = marksOf(old, 'RUDDR_STEPS');
  assert.equal(om.traces.length, 10);
  const verify = `${RUDDR}16;1000;V;;-30.0;-30.0;;;1;VERIFY;1000;;\n`;
  const vm = marksOf(verify, 'RUDDR_STEPS');
  assert.ok(vm.traces.at(-1)!.points);
});

test('a LIMIT file lays out over its pulse; the x range and the scales come from the drawn rows and the levels', () => {
  const r = run('LIMIT003.CSV', LIMIT);
  const l = layoutOf(r, { preset: 'LIMIT' });
  assert.equal(l.time, false);
  assert.deepEqual(drawnRange(l), [1140, 1860]);
  assert.deepEqual(xRange([r], [l]), { x0: 1140, x1: 1860 });
  const cur = laneScale([r], [l], r.data.fields.find((f) => f.name === 'current')!);
  // 0.05 to 0.45A padded 6% each way, held at zero.
  assert.ok(Math.abs(cur.lo - 0.026) < 1e-6 && Math.abs(cur.hi - 0.474) < 1e-6);
  assert.equal(firstRow(l), 0);
  assert.equal(nearestRow(l, 1830), 18);
  assert.equal(stepRow(l, 19, 1), 19);
  assert.equal(stepRow(l, 0, -1), 0);
  const st = statsInView(l, r.data.values[r.data.fields.findIndex((f) => f.name === 'current')]!, { x0: 1500, x1: 1900 });
  assert.equal(st.n, 11);
});

test('two LIMIT files: one x range over both, the matched range of what both cover, none when apart', () => {
  const a = run('LIMIT003.CSV', LIMIT);
  const shifted = LIMIT.replace(/;(1\d\d0);/g, (_, p: string) => `;${Number(p) + 100};`);
  const b = run('LIMIT004.CSV', shifted);
  const mode = { preset: 'LIMIT' as const };
  const lays = [layoutOf(a, mode), layoutOf(b, mode)];
  assert.deepEqual(xRange([a, b], lays), { x0: 1140, x1: 1960 });
  assert.deepEqual(matchedRange([a, b], lays), [1240, 1860]);
  b.visible = false;
  assert.deepEqual(matchedRange([a, b], lays), [1140, 1860]);
  assert.deepEqual(xRange([a, b], lays), { x0: 1140, x1: 1860 });
  b.visible = true;
  const far = run('LIMIT005.CSV', LIMIT.replace(/;(1\d\d0);/g, (_, p: string) => `;${Number(p) + 1000};`));
  assert.equal(matchedRange([a, far], [lays[0]!, layoutOf(far, mode)]), null);
});

test('a SERVO file against the pulse (SERVO_PULSE): rising trace 0, falling trace 1, a turn at each reversal (log_sweep.c)', () => {
  const s = run('sweep-triangle.csv', text(`${FIGS}sweep-triangle.csv`));
  const l = layoutOf(s, { preset: 'SERVO_PULSE' });
  // The rows before the first move take its direction; a reversal is its new direction's row with ROW_TURN.
  assert.deepEqual([...l.trace], [0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0]);
  assert.deepEqual([...l.bits!], [0, 0, 0, 0, 0, 0, 0, 0x41, 1, 1, 1, 1, 0x40, 0]);
  assert.deepEqual(drawnRange(l), [1500, 1550]);
  assert.deepEqual(l.traces.map((t) => t.thin), [false, true]);
  // log_link_step(): a turn joins from the last row drawn, so no line runs back across the plot.
  const lk = linkStart();
  const from = [...l.bits!].map((b, i) => linkStep(lk, i, b, true));
  assert.deepEqual(from, [-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]);
  // A turn without a value starts its trace afresh.
  const lk2 = linkStart();
  const bits = [0, 0, 0x41, 1, 0x40, 0];
  const vals = [true, true, false, true, true, true];
  assert.deepEqual(bits.map((b, i) => linkStep(lk2, i, b, vals[i]!)), [-1, 0, -1, -1, 3, 4]);
  const t = layoutOf(s, { preset: 'SERVO' });
  assert.equal(t.time, true);
  assert.equal(nearestRow(t, 0.31), 2);
});

test('a sweep that repeats has a period from its reversals; a LIVE drag has none (log_sweep.c)', () => {
  // A triangle of 1000 to 2000us, 2s a period, 20 rows a second.
  const n = 200;
  const x = Array.from({ length: n }, (_, i) => { const p = (i % 40) / 40; return Math.fround(p < 0.5 ? 1000 + 2000 * p : 3000 - 2000 * p); });
  const t = Array.from({ length: n }, (_, i) => Math.fround(i * 0.05));
  const sw = sweepSplit(x, t, n, null);
  assert.equal(sw.periodic, true);
  assert.ok(Math.abs(sw.periodS - 2) < 1e-5, `${sw.periodS}`);
  assert.equal(sw.reversals, 9);
  // Uneven ends: no period.
  const y = x.map((v, i) => (i === 20 ? 1500 : v));
  assert.equal(sweepSplit(y, t, n, null).periodic, false);
  // No time: no period.
  assert.equal(sweepSplit(x, null, n, null).periodic, false);
});

test('only files of the reference\'s kind join, at most 4; RUDDER AUTO\'s two views are one kind', () => {
  const a = run('LIMIT003.CSV', LIMIT);
  const s = run('SERVO011.CSV', text(`${CASES}SERVO011.CSV`));
  const r = run('RUDDR002.CSV', RUDDR);
  assert.equal(joinRefusal([], s), null);
  assert.equal(joinRefusal([a], s), 'KIND');
  assert.equal(joinRefusal([a], a), null);
  assert.equal(joinRefusal([a, a, a, a], a), 'FULL');
  assert.equal(joinRefusal([r], { ...r, preset: 'RUDDR_STEPS' }), null);
  const other = run('x.csv', 'a;b\n1;2\n3;4\n');
  assert.equal(joinRefusal([other], other), 'KIND');
});

test('the info cell names the servo; another meter, angle source or set voltage is marked', () => {
  const a = run('limit-two-sides.csv', text(`${FIGS}limit-two-sides.csv`));
  assert.equal(a.info.dut, 'MG90S');
  assert.equal(a.info.note, 'dry');
  assert.equal(a.hasInfo, true);
  const b = run('b.csv', text(`${FIGS}limit-two-sides.csv`).replace('meter=INA3221 0x41 CH2&angle=AS5600', 'meter=PD mini&angle=IMU'));
  assert.deepEqual(differs(a, b), ['METER', 'ANGLE']);
  assert.deepEqual(differs(a, a), []);
  // AUTOMATIC TEST: the meter from its column, the set voltage from its first row.
  const at = text(`${FIGS}atest-two-steps.csv`);
  const x = run('ATEST001.CSV', at);
  assert.equal(x.info.meter, 'INA3221');
  assert.equal(x.setV, Math.fround(4.8));
  const y = run('ATEST002.CSV', at.replace(/;4\.80;/g, ';5.00;'));
  assert.deepEqual(differs(x, y), ['VOLT']);
  const z = run('ATEST003.CSV', at.replace(/;4\.80;/g, ';4.90;'));
  assert.deepEqual(differs(x, z), []);
});

test('a lane is its column\'s name and unit: RUDDER AUTO\'s measured (mm) is not measured (deg)', () => {
  // A run with len_mm above 0 writes both units: mm is the degree value x 2.
  const mm = RUDDR.split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    if (c[4] !== '') c[6] = (Number(c[4]) * 2).toFixed(1);
    return c.join(';');
  }).join('\n');
  const r = run('RUDDR003.CSV', mm);
  const l = layoutOf(r, { preset: 'RUDDR_SEARCH' });
  const k = r.data.fields.findIndex((f) => f.name === 'measured' && f.unit === 'mm');
  assert.ok(k >= 0);
  assert.equal(laneField(r, r.data.fields[k]!), k);
  const deg = r.data.fields.findIndex((f) => f.name === 'measured' && f.unit === 'deg');
  assert.equal(laneField(r, r.data.fields[deg]!), deg);
  // SEARCH rows: -31deg to -27deg, -62mm to -54mm.
  const s = laneScale([r], [l], r.data.fields[k]!);
  assert.ok(s.lo < -62 && s.hi > -54 && s.hi < -50, `${s.lo} ${s.hi}`);
  // A file without the mm column has no such lane.
  const other = run('RUDDR002.CSV', RUDDR);
  assert.equal(laneField(other, r.data.fields[k]!), -1);
});

test('PULSE keeps the preset\'s lanes through the channel columns (ch1 current, ch1 voltage), as the time view', () => {
  const s = run('SERVO011.CSV', text(`${CASES}SERVO011.CSV`));
  const names = firstLanes(s, 'SERVO_PULSE').map((k) => s.data.fields[k]!.name);
  assert.deepEqual(names, ['ch1 current', 'angle', 'ch1 voltage']);
  const t = firstLanes(s, 'SERVO').map((k) => s.data.fields[k]!.name);
  assert.ok(t.includes('ch1 current') && t.includes('pulse'));
});

test('a constant lane far from zero keeps a scale of nonzero span', () => {
  const r = run('c.csv', 'time (s);big (V)\n0;1000000000\n1;1000000000\n2;1000000000\n');
  const l = layoutOf(r, { preset: r.preset });
  const s = laneScale([r], [l], r.data.fields[0]!);
  assert.ok(s.hi > s.lo, `${s.lo} ${s.hi}`);
  // XY: a constant current at 1e9.
  const big = LIMIT.split('\n').map((line, i) => (i === 0 || line === '' ? line : line.split(';').map((c, j) => (j === 4 ? '1000000000' : c)).join(';'))).join('\n');
  const b = run('LIMIT008.CSV', big);
  const bs = laneScale([b], [layoutOf(b, { preset: 'LIMIT' })], b.data.fields.find((f) => f.name === 'current')!);
  assert.ok(bs.hi > bs.lo, `${bs.lo} ${bs.hi}`);
});

test('the zoom floor of a time run counts the intervals in which time moves', () => {
  // 3 rows at each of 20 times, 0.1s apart.
  const rows = ['time (s);v (V)'];
  for (let i = 0; i < 60; i++) rows.push(`${(Math.floor(i / 3) * 0.1).toFixed(1)};${i}`);
  const r = run('rep.csv', `${rows.join('\n')}\n`);
  const l = layoutOf(r, { preset: r.preset });
  const full = xRange([r], [l]);
  assert.ok(Math.abs(minSpanOf(r, l, full) - 0.7) < 1e-5, `${minSpanOf(r, l, full)}`);
});

test('a pulse in ms is drawn in us; a pulse in a unit that is no time does not join', () => {
  const sweep = text(`${FIGS}sweep-triangle.csv`);
  const a = run('SERVO030.CSV', sweep);
  const ms = sweep.replace('pulse (us)', 'pulse (ms)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[3] = (Number(c[3]) / 1000).toFixed(3);
    return c.join(';');
  }).join('\n');
  const b = run('SERVO031.CSV', ms);
  const mode = { preset: 'SERVO_PULSE' as const };
  assert.deepEqual(drawnRange(layoutOf(b, mode)), drawnRange(layoutOf(a, mode)));
  assert.deepEqual(matchedRange([a, b], [layoutOf(a, mode), layoutOf(b, mode)]), [1500, 1550]);
  assert.equal(joinRefusal([a], b), null);
  const odd = run('SERVO032.CSV', sweep.replace('pulse (us)', 'pulse (V)'));
  assert.equal(joinRefusal([a], odd), 'UNIT');
  assert.equal(joinRefusal([odd], a), 'UNIT');
});
