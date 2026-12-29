// Review findings on the comparison: a LIMIT file's markers in a pulse
// unit of ms, the graph's matched range by the figures' rule, the table's
// headings written as printf writes them, and an XY paint of 1,000,000
// rows thinned to its pixel columns.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { byteString } from '../src/reader/bytes.ts';
import { type Run, differs, layoutOf, matchedRange, readRun, rowsUsed, xRange } from '../src/runs.ts';
import { figRange, figRead } from '../src/figures/fig.ts';
import { tableText } from '../src/page/figtable.ts';
import { type Scene, draw } from '../src/plot/draw.ts';
import type { Layout } from '../src/runs.ts';
import { TRACE_NONE } from '../src/plot/marks.ts';

const CASES = fileURLToPath(new URL('./cases/', import.meta.url));
const FIGS = fileURLToPath(new URL('./figures/', import.meta.url));
const LIMIT = byteString(readFileSync(`${CASES}LIMIT003.CSV`));

function run(name: string, t: string): Run {
  const { err, run: r } = readRun(name, t);
  assert.equal(err, 'OK');
  return r!;
}

/** A run's figure range, as the page sets it once the figures' code is loaded. */
function withFig(r: Run): Run {
  const f = figRead(r.text, r.an, r.preset);
  r.figRange = f === null ? null : figRange(f);
  return r;
}

test('a LIMIT file with its pulse in ms has the same markers and x range as in us', () => {
  const ms = LIMIT.replace('pulse (us)', 'pulse (ms)').replace('end point (us)', 'end point (ms)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[3] = (Number(c[3]) / 1000).toFixed(3);
    if (c[10] !== '') c[10] = (Number(c[10]) / 1000).toFixed(3);
    return c.join(';');
  }).join('\n');
  const a = run('LIMIT003.CSV', LIMIT);
  const b = run('LIMIT004.CSV', ms);
  const la = layoutOf(a, { preset: 'LIMIT' });
  const lb = layoutOf(b, { preset: 'LIMIT' });
  const at = (l: Layout): string[] => l.marks.map((m) => `${m.kind}@${Math.round(m.at * 1000) / 1000}:${m.x0}:${m.x1}`);
  assert.deepEqual(at(lb), at(la));
  assert.deepEqual(xRange([b], [lb]), xRange([a], [la]));
});

test('the graph\'s matched range of LIMIT and SERVO files over the pulse is the figures\' (log_fig_matched())', () => {
  const a = withFig(run('LIMIT003.CSV', LIMIT));
  const b = withFig(run('LIMIT004.CSV', LIMIT));
  const mode = { preset: 'LIMIT' as const };
  // The figures leave the BOUND rows out: 1180 to 1820us, not the drawn 1140 to 1860us.
  assert.deepEqual(matchedRange([a, b], [layoutOf(a, mode), layoutOf(b, mode)], mode), [1180, 1820]);
  const s = withFig(run('sweep-triangle.csv', byteString(readFileSync(`${FIGS}sweep-triangle.csv`))));
  const p = { preset: 'SERVO_PULSE' as const };
  assert.deepEqual(matchedRange([s, s], [layoutOf(s, p), layoutOf(s, p)], p), [1500, 1550]);
  // Over the time a SERVO run's matched range is the time both cover.
  const tm = { preset: 'SERVO' as const };
  assert.deepEqual(matchedRange([s, s], [layoutOf(s, tm), layoutOf(s, tm)], tm), [0, 1.9500000476837158]);
});

test('the table writes a step heading and the range as printf: a tie to the even digit', () => {
  const at = byteString(readFileSync(`${FIGS}atest-two-steps.csv`)).replace(/;4\.80;/g, ';6.125;');
  const r = run('ATEST001.CSV', at);
  const f = figRead(r.text, r.an, r.preset)!;
  const tt = tableText('en', [{ index: 0, name: r.name, run: f, color: '#000' }])!;
  assert.ok(tt.lines.some((l) => l.label === 'STEP TEST 6.12V'), tt.lines.map((l) => l.label).join('|'));
  // A matched range of 1460.5 to 1530.5us reads 1460-1530us.
  const lim = byteString(readFileSync(`${FIGS}limit-two-sides.csv`)).replace(';1460;', ';1460.5;').replace(';1530;', ';1530.5;');
  const lr = run('LIMIT010.CSV', lim);
  const lf = figRead(lr.text, lr.an, lr.preset)!;
  const lt = tableText('en', [{ index: 0, name: lr.name, run: lf, color: '#000' }])!;
  assert.equal(lt.range, 'MATCHED RANGE 1460-1530us');
});

test('an XY paint of 1,000,000 rows issues lineTo calls in the order of the pixel width', () => {
  // A slow sweep: 1,000,000 rows, 1000 to 2000us and back twice.
  const n = 1_000_000;
  const rows = ['time (s);current (A);pulse (us);angle (deg);source'];
  for (let i = 0; i < n; i++) {
    const p = (i % 500_000) / 500_000;
    const pulse = p < 0.5 ? 1000 + 2000 * p : 3000 - 2000 * p;
    rows.push(`${(i * 0.001).toFixed(3)};${(0.2 + 0.05 * Math.sin(i / 37)).toFixed(3)};${pulse.toFixed(3)};0;bench`);
  }
  const r = run('SERVO040.CSV', `${rows.join('\n')}\n`);
  const mode = { preset: 'SERVO_PULSE' as const };
  const l = layoutOf(r, mode);
  const ci = r.data.fields.findIndex((f) => f.name === 'current');
  let lineTo = 0;
  const noop = (): void => undefined;
  const ctx = new Proxy({ measureText: () => ({ width: 10 }), lineTo: () => { lineTo++; } }, {
    get: (o, k) => (k in o ? (o as Record<string | symbol, unknown>)[k] : noop),
    set: () => true,
  }) as unknown as CanvasRenderingContext2D;
  const width = 1000;
  const s: Scene = {
    lanes: [{ name: 'current', unit: 'A', lo: 0, hi: 0.3 }], win: { x0: 1000, x1: 2000 }, cursorX: 1500, tags: [], compare: false,
    laneH: 132, gapText: '', xUnit: 'us', marks: [], markText: () => '', matched: null, matchedText: '', laneColumn: [ci], laneLook: [{ color: '#000', dash: [] }],
    look: { ink: '#000', muted: '#000', hair: '#000', surface: '#fff', cursor: '#000', ok: '#000', warn: '#000', danger: '#000', files: ['#000'] },
    files: [{ index: 0, layout: l, values: [r.data.values[ci]!], fields: [ci], data: r.data, threshold: r.threshold, cursor: 0, other: -1 }],
  };
  draw(ctx, width, s);
  // 4 passes over about 916 pixel columns, at most 4 lineTo a column, and the axes' and grid's lines.
  assert.ok(lineTo < 4 * 4 * width + 200, `${lineTo} lineTo calls`);
});

test('with only the pulse in ms, END POINT stays at its own column\'s us', () => {
  const ms = LIMIT.replace('pulse (us)', 'pulse (ms)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[3] = (Number(c[3]) / 1000).toFixed(3);
    return c.join(';');
  }).join('\n');
  const a = run('LIMIT003.CSV', LIMIT);
  const b = run('LIMIT005.CSV', ms);
  const la = layoutOf(a, { preset: 'LIMIT' });
  const lb = layoutOf(b, { preset: 'LIMIT' });
  const at = (l: Layout): string[] => l.marks.map((m) => `${m.kind}@${Math.round(m.at * 1000) / 1000}:${m.x0}:${m.x1}`);
  assert.deepEqual(at(lb), at(la));
  assert.deepEqual(xRange([b], [lb]), { x0: 1140, x1: 1860 });
  // RUDDER AUTO: the pulse in ms, its END POINT from `side (us)`.
  const ruddr = byteString(readFileSync(`${CASES}RUDDR002.CSV`));
  const rms = ruddr.replace('pulse (us)', 'pulse (ms)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[10] = (Number(c[10]) / 1000).toFixed(3);
    return c.join(';');
  }).join('\n');
  const ra = layoutOf(run('RUDDR002.CSV', ruddr), { preset: 'RUDDR_SEARCH' });
  const rb = layoutOf(run('RUDDR003.CSV', rms), { preset: 'RUDDR_SEARCH' });
  assert.deepEqual(at(rb), at(ra));
});

test('a SERVO row with an empty pulse cell is in no trace, as log_sweep.c classes it', () => {
  const base = byteString(readFileSync(`${FIGS}sweep-triangle.csv`));
  const lines = base.split('\n');
  const c = lines[5]!.split(';');
  c[3] = '';
  lines[5] = c.join(';');
  const r = run('sweep-gap.csv', lines.join('\n'));
  const mk = r.marks.SERVO_PULSE!;
  assert.equal(mk.row[4]! & TRACE_NONE, TRACE_NONE);
  assert.notEqual(mk.row[3]! & TRACE_NONE, TRACE_NONE);
});

test('RUDDER AUTO with the pulse in ms and `side (us)` places END POINT on both sides of the center', () => {
  const head = 'step;side (us);write;value;measured (deg);goal (deg);measured (mm);goal (mm);within;kind;pulse (us);current (A);info';
  const rows = [
    '1;1000;0;;-30.0;-30.0;;;1;STEP;1000;;', '2;2000;0;;30.0;30.0;;;1;STEP;2000;;',
    '3;1500;S;120;0.0;;;;;SEARCH;1500;0.120;', '4;1500;S;150;-1.0;;;;;SEARCH;1400;0.150;',
    '5;1500;S;180;-2.0;;;;;SEARCH;1300;0.180;', '6;1500;S;180;-2.0;;;;;SEARCH;1600;0.180;',
  ];
  const us = [head, ...rows, ''].join('\n');
  const ms = [head.replace('pulse (us)', 'pulse (ms)'), ...rows.map((l) => {
    const c = l.split(';');
    c[10] = (Number(c[10]) / 1000).toFixed(3);
    return c.join(';');
  }), ''].join('\n');
  const at = (l: Layout): string[] => l.marks.map((m) => `${m.kind}@${m.at}`).sort();
  const la = layoutOf(run('RUDDR010.CSV', us), { preset: 'RUDDR_SEARCH' });
  const lb = layoutOf(run('RUDDR011.CSV', ms), { preset: 'RUDDR_SEARCH' });
  assert.deepEqual(at(la).filter((s) => s.startsWith('END')), ['END@1000', 'END@2000']);
  assert.deepEqual(at(lb), at(la));
});

test('LIMIT FREE and THRESHOLD in A stand in `current (mA)`; a unit that does not convert leaves them out', () => {
  const ma = LIMIT.replace('current (A)', 'current (mA)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[4] = String(Math.round(Number(c[4]) * 1000));
    return c.join(';');
  }).join('\n');
  const lv = (r: Run): string[] => r.marks.LIMIT!.marks.filter((m) => m.level).map((m) => `${m.kind}@${m.at}`);
  const a = lv(run('LIMIT003.CSV', LIMIT));
  assert.ok(a.length > 0);
  assert.deepEqual(lv(run('LIMIT006.CSV', ma)), a.map((s) => s.replace(/@(.*)$/, (_, v: string) => `@${Math.round(Number(v) * 1000)}`)));
  const deg = run('LIMIT007.CSV', LIMIT.replace('free (A)', 'free (deg)'));
  assert.deepEqual(lv(deg), []);
  assert.deepEqual(deg.marks.LIMIT!.levelRefused, { column: 'free', unit: 'deg' });
});

test('a LIMIT file of 5000 rows names the rows its figures and its XY graph take: the panel\'s 4096 and 2048', () => {
  const lines = LIMIT.split('\n').filter((l) => l !== '');
  const body = lines.slice(1);
  const rows = Array.from({ length: 5000 }, (_, i) => body[i % body.length]!);
  const r = run('LIMIT008.CSV', `${[lines[0], ...rows].join('\n')}\n`);
  assert.deepEqual(rowsUsed(r, 'LIMIT'), { rows: 5000, figRows: 4096, xyRows: 2048 });
  assert.deepEqual(rowsUsed(run('LIMIT003.CSV', LIMIT), 'LIMIT'), { rows: body.length, figRows: null, xyRows: null });
});

test('AUTOMATIC TEST files with `set (V)` 4.80 and `set (mV)` 4800 are at one set voltage', () => {
  const v = byteString(readFileSync(`${FIGS}atest-two-steps.csv`));
  const mv = v.replace('set (V)', 'set (mV)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[5] = String(Math.round(Number(c[5]) * 1000));
    return c.join(';');
  }).join('\n');
  const a = run('ATEST001.CSV', v);
  const b = run('ATEST002.CSV', mv);
  assert.deepEqual(differs(a, b), []);
  assert.equal(b.setV, a.setV);
});

test('an XY paint zoomed to 10us of 1,000,000 rows builds no path for the rows outside the window', () => {
  const n = 1_000_000;
  const rows = ['time (s);current (A);pulse (us);angle (deg);source'];
  for (let i = 0; i < n; i++) {
    const p = (i % 500_000) / 500_000;
    const pulse = p < 0.5 ? 1000 + 2000 * p : 3000 - 2000 * p;
    rows.push(`${(i * 0.001).toFixed(3)};${(0.2 + 0.05 * Math.sin(i / 37)).toFixed(3)};${pulse.toFixed(3)};0;bench`);
  }
  const r = run('SERVO041.CSV', `${rows.join('\n')}\n`);
  const l = layoutOf(r, { preset: 'SERVO_PULSE' });
  const ci = r.data.fields.findIndex((f) => f.name === 'current');
  let calls = 0;
  const noop = (): void => undefined;
  const ctx = new Proxy({ measureText: () => ({ width: 10 }), lineTo: () => { calls++; }, moveTo: () => { calls++; } }, {
    get: (o, k) => (k in o ? (o as Record<string | symbol, unknown>)[k] : noop),
    set: () => true,
  }) as unknown as CanvasRenderingContext2D;
  const width = 1000;
  const s: Scene = {
    lanes: [{ name: 'current', unit: 'A', lo: 0, hi: 0.3 }], win: { x0: 1400, x1: 1410 }, cursorX: 1405, tags: [], compare: false,
    laneH: 132, gapText: '', xUnit: 'us', marks: [], markText: () => '', matched: null, matchedText: '', laneColumn: [ci], laneLook: [{ color: '#000', dash: [] }],
    look: { ink: '#000', muted: '#000', hair: '#000', surface: '#fff', cursor: '#000', ok: '#000', warn: '#000', danger: '#000', files: ['#000'] },
    files: [{ index: 0, layout: l, values: [r.data.values[ci]!], fields: [ci], data: r.data, threshold: r.threshold, cursor: 0, other: -1 }],
  };
  draw(ctx, width, s);
  // The 10,000 rows inside the window, thinned to their pixel columns; the rows outside add no call.
  assert.ok(calls < 4 * 4 * width + 400, `${calls} path calls`);
});
