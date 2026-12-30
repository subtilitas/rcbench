// The figures between two cursors (plot/span.ts), the placing and grabbing
// of the cursors (plot/pair.ts) and what the page writes of them
// (page/pair.ts), on files small enough to reckon by hand.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import type { FileScene, Scene } from '../src/plot/draw.ts';
import { type Tag, grabbed, rowInWindow, rowNear, secondRow } from '../src/plot/pair.ts';
import { charge, energy, measText, seriesSpan, spanHz, spanSeconds, valueAt, voltageOf } from '../src/plot/span.ts';
import { PAIR_KEYS, pairModel, pairStrings } from '../src/page/pair.ts';
import { layoutOf, readRun, type Run } from '../src/runs.ts';

const run = (text: string, name = 'x.csv'): Run => {
  const { err, run: r } = readRun(name, text);
  assert.equal(err, 'OK');
  return r!;
};
const near = (got: number, want: number, what = ''): void => assert.ok(Math.abs(got - want) <= 1e-6 * Math.max(1, Math.abs(want)), `${what} ${got} is not ${want}`);
const field = (r: Run, name: string): number => r.data.fields.findIndex((f) => f.name === name);

// 1A for 1s, then 3A for 2s, at 10V, a row every 0.5s.
const RUN = run(`time (s);current (A);voltage (V)\n${[1, 1, 1, 3, 3, 3, 3].map((a, i) => `${(i * 0.5).toFixed(1)};${a.toFixed(1)};10.0`).join('\n')}\n`);

test('values at A and B, their difference and the figures between them, both rows included', () => {
  const s = seriesSpan(RUN.data, field(RUN, 'current'), 0, 3, null, true);
  assert.deepEqual([s.a, s.b, s.diff, s.min, s.max, s.pp, s.n], [1, 3, 2, 1, 3, 2, 4]);
  near(s.mean, 1.5);
  near(s.slope, 2 / 1.5);
  near(spanSeconds(RUN.data, 0, 3), 1.5);
  near(spanHz(1.5), 1 / 1.5);
  assert.equal(measText(spanHz(1.5), 'Hz'), '0.67Hz');
});

test('A after B turns the difference and the distance round; slope, frequency and sums stay', () => {
  const k = field(RUN, 'current');
  const fwd = seriesSpan(RUN.data, k, 0, 3, null, true);
  const back = seriesSpan(RUN.data, k, 3, 0, null, true);
  assert.equal(back.diff, -fwd.diff);
  assert.equal(back.slope, fwd.slope);
  assert.equal(back.mean, fwd.mean);
  assert.equal(spanSeconds(RUN.data, 3, 0), -1.5);
  assert.equal(spanHz(-1.5), spanHz(1.5));
  assert.deepEqual(charge(RUN.data, k, 3, 0, RUN.threshold), charge(RUN.data, k, 0, 3, RUN.threshold));
});

test('no distance: no frequency, no slope, no charge', () => {
  const k = field(RUN, 'current');
  assert.ok(Number.isNaN(spanHz(0)));
  assert.ok(Number.isNaN(seriesSpan(RUN.data, k, 2, 2, null, true).slope));
  assert.equal(charge(RUN.data, k, 2, 2, RUN.threshold), null);
});

test('charge, energy and mean power are trapezoids over the time', () => {
  const k = field(RUN, 'current');
  // 1A x 1s + 2A x 0.5s + 3A x 1.5s = 6.5As.
  const q = charge(RUN.data, k, 0, 6, RUN.threshold)!;
  near(q.value, 6.5 / 3.6);
  assert.equal(q.gaps, false);
  const e = energy(RUN.data, k, 0, 6, RUN.threshold)!;
  near(e.value, 65 / 3600);
  near(e.watts, 65 / 3);
});

test('a negative current counts negative; mA and mV are read in A and V', () => {
  const r = run('time (s);ch1 current (mA);ch1 voltage (mV)\n0;-1000;5000\n0.5;-1000;5000\n1;1000;5000\n');
  const k = field(r, 'ch1 current');
  near(charge(r.data, k, 0, 1, r.threshold)!.value, -0.5 / 3.6);
  near(charge(r.data, k, 0, 2, r.threshold)!.value, -0.5 / 3.6);
  near(energy(r.data, k, 0, 1, r.threshold)!.watts, -5);
});

test('a cell without a number gives no value and no difference, and leaves a gap', () => {
  const r = run('time (s);current (A);voltage (V)\n0;1;10\n0.5;;10\n1;2;10\n1.5;2;10\n2;2;10\n');
  const k = field(r, 'current');
  assert.ok(Number.isNaN(valueAt(r.data, k, 1)));
  const s = seriesSpan(r.data, k, 1, 4, null, true);
  assert.ok(Number.isNaN(s.a) && Number.isNaN(s.diff) && Number.isNaN(s.slope));
  assert.equal(s.n, 3);
  const q = charge(r.data, k, 0, 4, r.threshold)!;
  assert.equal(q.gaps, true);
  near(q.value, 2 / 3.6);
  near(energy(r.data, k, 0, 4, r.threshold)!.watts, 20);
});

test('a pause longer than the break in the line adds nothing', () => {
  const r = run('time (s);current (A)\n0;1\n0.1;1\n0.2;1\n5.2;1\n5.3;1\n');
  const q = charge(r.data, 0, 0, 4, r.threshold)!;
  assert.equal(q.gaps, true);
  near(q.value, Math.fround(0.3) / 3.6);
});

test('a voltage belongs to a current by its name; a file with other names gets no energy', () => {
  const r = run('time (s);ina current (A);voltage (V);out 2 current (A);out 1 voltage (V);out 2 voltage (V);motor amps (A);out 2 max (A)\n'
    + '0;1;1;1;1;1;1;1\n1;1;1;1;1;1;1;1\n');
  assert.equal(voltageOf(r.data, field(r, 'ina current')), null);
  assert.equal(voltageOf(r.data, field(r, 'out 2 current'))!.field, field(r, 'out 2 voltage'));
  assert.equal(voltageOf(r.data, field(r, 'motor amps')), null);
  assert.equal(energy(r.data, field(r, 'motor amps'), 0, 1, r.threshold), null);
  // A current of another name has its charge; a peak, a limit or a level has none.
  near(charge(r.data, field(r, 'motor amps'), 0, 1, 2000)!.value, 1 / 3.6);
  assert.equal(charge(r.data, field(r, 'out 2 max'), 0, 1, 2000), null);
});

test('a figure has the decimals its size needs', () => {
  for (const [v, text] of [[123.4, '123X'], [100.5, '100X'], [101.5, '102X'], [12.34, '12.3X'], [9.996, '10.0X'], [0.0999999, '0.10X'], [2.125, '2.12X'], [0.67, '0.67X'], [0.0134, '0.013X'],
    [0.00001234, '0.000012X'], [0, '0X'], [-0.0000001, '0.000000X'], [-1.5, '-1.50X'], [NaN, '---']] as const) {
    assert.equal(measText(v, 'X'), text, String(v));
  }
});

test('a file without a time column has values and no figure of time', () => {
  const r = run('a (A);current (A);voltage (V)\n5;1;2\n3;2;2\n4;3;2\n');
  assert.equal(r.data.timeName, '');
  const k = field(r, 'current');
  assert.ok(Number.isNaN(spanSeconds(r.data, 0, 2)));
  assert.equal(seriesSpan(r.data, k, 0, 2, null, true).diff, 2);
  assert.ok(Number.isNaN(seriesSpan(r.data, k, 0, 2, null, true).slope));
  assert.equal(charge(r.data, k, 0, 2, r.threshold), null);
});

test('the second cursor is set in the window, on another row than the first', () => {
  const l = layoutOf(RUN, { preset: 'NONE' });
  assert.equal(secondRow(l, 0, { x0: 0, x1: 3 }), 1);
  // No room to the right: a quarter to the left.
  assert.equal(secondRow(l, 6, { x0: 0, x1: 3 }), 4);
  // The first one is outside the window: the middle.
  assert.equal(secondRow(l, 0, { x0: 1, x1: 3 }), 4);
  // A quarter is less than a row's step: the next row all the same.
  assert.equal(secondRow(l, 2, { x0: 0.9, x1: 1.6 }), 3);
  assert.equal(secondRow(l, 2, { x0: 0.9, x1: 1.2 }), -1);
  assert.equal(secondRow(layoutOf(run('t;v\nx;1\n'), { preset: 'NONE' }), 0, { x0: -0.5, x1: 0.5 }), -1);
});

test('a dragged cursor stays on a row of the window', () => {
  const l = layoutOf(RUN, { preset: 'NONE' });
  assert.equal(rowInWindow(l, 0.7, { x0: 0.7, x1: 2.2 }), 2);
  assert.equal(rowInWindow(l, 2.3, { x0: 0.7, x1: 2.3 }), 4);
});

test('a press takes the nearer cursor in reach, the moved one of two equally near', () => {
  const w = { x0: 0, x1: 100 };
  const width = 72 + 12 + 1 + 100;
  const tags = (a: number, b: number, moved: 'A' | 'B'): Tag[] => [{ letter: 'A', x: a, moved: moved === 'A' }, { letter: 'B', x: b, moved: moved === 'B' }];
  assert.equal(grabbed(72 + 30, tags(20, 45, 'B'), w, width, 24)?.letter, 'A');
  assert.equal(grabbed(72 + 30, tags(20, 40, 'B'), w, width, 24)?.letter, 'B');
  assert.equal(grabbed(72 + 30, tags(20, 40, 'A'), w, width, 24)?.letter, 'A');
  assert.equal(grabbed(72 + 44, tags(20, 90, 'A'), w, width, 24)?.letter, 'A');
  assert.equal(grabbed(72 + 45, tags(20, 90, 'A'), w, width, 24), null);
  // Outside the window nothing can be taken.
  assert.equal(grabbed(72 + 2, tags(-1, 90, 'A'), w, width, 24), null);
});

/** A scene of the runs' currents with cursors on rows a and b of the first. */
function scene(runs: Run[], a: number, b: number, lane = 'current'): Scene {
  const lays = runs.map((r) => layoutOf(r, { preset: 'NONE' }));
  const [xa, xb] = [lays[0]!.x[a]!, lays[0]!.x[b]!];
  const files: FileScene[] = runs.map((r, k) => {
    const f = field(r, lane);
    const at = (x: number): number => rowNear(lays[k]!, x, r.threshold / 1000);
    return { index: k, layout: lays[k]!, values: [r.data.values[f]!], fields: [f], data: r.data, threshold: r.threshold, cursor: k === 0 ? b : at(xb), other: k === 0 ? a : at(xa) };
  });
  return {
    lanes: [{ name: lane, unit: 'A', lo: 0, hi: 4 }], files, win: { x0: 0, x1: 3 }, cursorX: xb, compare: runs.length > 1,
    tags: [{ letter: 'A', x: xa, moved: false }, { letter: 'B', x: xb, moved: true }],
  } as unknown as Scene;
}
const xText = (v: number): string => `${v.toFixed(3)}s`;

test('the page names both cursors, the values and the sums', () => {
  const m = pairModel({ lang: 'en', scene: scene([RUN], 0, 3), timed: true, xText }, 0, 3);
  assert.equal(m.line, 'A 0.000s   B 1.500s   B-A 1.500s   0.67Hz');
  assert.deepEqual(m.values.head.slice(1, 4), ['A', 'B', 'B-A']);
  assert.deepEqual(m.values.lines[0]!.cells, ['1.00A', '3.00A', '2.00A', '1.00A', '3.00A', '1.50A', '2.00A', '1.33A/s']);
  assert.equal(m.power!.lines[0]!.name, 'current x voltage');
  assert.deepEqual(m.power!.lines[0]!.cells, ['0.56mAh', '0.0056Wh', '13.3W']);
});

test('a figure that left a gap out says so', () => {
  const r = run('time (s);current (A);voltage (V)\n0;1;10\n0.5;1;\n1;2;10\n1.5;2;10\n');
  const m = pairModel({ lang: 'de', scene: scene([r], 0, 3), timed: true, xText }, 0, 3);
  // The voltage alone is missing: the charge is whole, the energy is not.
  assert.deepEqual(m.power!.lines[0]!.cells, ['0.62mAh', '0.0028Wh LÜCKEN', '20.0W LÜCKEN']);
});

test('a file that has ended gives no value at the cursor', () => {
  const short = run('time (s);current (A)\n0;1\n0.5;2\n1;2\n');
  const m = pairModel({ lang: 'de', scene: scene([RUN, short], 0, 6), timed: true, xText }, 0, 6);
  assert.deepEqual(m.values.lines[1]!.cells, ['1.00A', ...Array(7).fill('---')]);
  assert.equal(m.power!.lines[1]!.cells[0], '---');
});

test('without a time column the line counts rows and the note says what is not offered', () => {
  const r = run('a (A);current (A)\n5;1\n3;2\n4;3\n');
  const m = pairModel({ lang: 'en', scene: scene([r], 2, 0), timed: true, xText }, 2, 0);
  assert.equal(m.line, 'A ROW 3   B ROW 1   B-A -2 ROWS');
  assert.equal(m.power, null);
  assert.deepEqual(m.values.off, [8]);
  assert.match(m.notes.join(' '), /no time column/);
});

test('every word of the two cursors is in both languages with the same places', () => {
  const places = (s: string): string[] => (s.match(/\{\w+\}/g) ?? []).sort();
  for (const k of PAIR_KEYS) {
    const [en, de] = pairStrings(k);
    assert.ok(en !== '' && de !== '', k);
    assert.deepEqual(places(en), places(de), k);
  }
});

test('SAVE PNG writes the line, both tables and the notes below the graph, each cell in its own column', async () => {
  const { exportCanvas, pngHeight } = await import('../src/page/export.ts');
  const texts: { text: string; x: number; y: number; align: string }[] = [];
  let shift = 0;
  const state: Record<string | symbol, unknown> = {};
  const ctx = new Proxy({}, {
    get: (_, k) => {
      if (k === 'fillText') return (text: string, x: number, y: number) => texts.push({ text, x, y: y + shift, align: String(state.textAlign) });
      if (k === 'measureText') return (s: string) => ({ width: s.length * 7 });
      if (k === 'translate') return (_x: number, y: number) => { shift = y; };
      if (k === 'restore') return () => { shift = 0; };
      return k in state ? state[k] : () => undefined;
    },
    set: (_, k, v) => { state[k] = v; return true; },
  });
  const canvas = { width: 0, height: 0, getContext: () => ctx };
  const g = globalThis as { document?: unknown };
  g.document = { createElement: () => canvas };
  try {
    const s = { ...scene([RUN], 0, 3), laneH: 132, gapText: '', xUnit: 's', marks: [], markText: () => '', matched: null, matchedText: '', laneColumn: [1],
      laneLook: [{ color: '#000', dash: [] }],
      look: { ink: '#000', muted: '#777', hair: '#ccc', surface: '#fff', cursor: '#000', ok: '#000', warn: '#000', danger: '#000', files: ['#000'] } } as unknown as Scene;
    const m = pairModel({ lang: 'en', scene: s, timed: true, xText }, 0, 3);
    exportCanvas(s, m, 'RUN', [RUN], s.look);
    const top = pngHeight(s, 1);
    assert.equal(canvas.height, pngHeight(s, 1, m));
    const below = texts.filter((t) => t.y > top);
    for (const text of [m.line, ...m.values.head, ...m.values.lines[0]!.cells, ...m.power!.head, ...m.power!.lines[0]!.cells, ...m.notes]) {
      assert.ok(below.some((t) => t.text === text), text);
    }
    assert.ok(below.every((t) => t.y < canvas.height && t.x >= 16 && t.x <= 1264));
    // The tags of both cursors stand on the graph.
    assert.deepEqual(texts.filter((t) => t.y < top && (t.text === 'A' || t.text === 'B')).map((t) => t.text), ['A', 'B']);
  } finally {
    delete g.document;
  }
});

test('an XY graph takes the rows drawn between the two lines, wherever they stand in the file', () => {
  const r = run('row;pulse (us);current (A)\n1;1500;1\n2;1400;5\n3;1450;2\n4;1500;3\n5;1480;9\n6;1460;4\n');
  const [x, c] = [field(r, 'pulse'), field(r, 'current')];
  // From 1450us to 1500us; row 5 stands in no trace, row 2 beyond the lines but between them in the file.
  const s = seriesSpan(r.data, c, 2, 0, { x: r.data.values[x]!, use: (i) => i !== 4 }, false);
  assert.deepEqual([s.diff, s.n, s.min, s.max, s.mean], [-1, 4, 1, 4, 2.5]);
  assert.ok(Number.isNaN(s.slope));
});
