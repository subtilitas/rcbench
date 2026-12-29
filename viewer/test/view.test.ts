// The plot's arithmetic: the window's limits, the zoom down to 8 rows, the
// nearest row, the gap rule at its threshold, the scales and the columns
// a trace is reduced to.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import type { Data } from '../src/reader/csv.ts';
import {
  Latest, WindowCache, nextFloat, positiveMedianDt, upperBound, windowRows, MIN_ROWS, clampWindow, decimals, follow, formatValue, fullWindow, gapBefore, gapMs, gapRanges, minSpan, pan, rowAt,
  scaleOf, stats, ticks, traceColumns, zoom,
} from '../src/plot/view.ts';

function data(times: number[], values: number[], timeName = 'time'): Data {
  const time = Float32Array.from(times);
  const dts = times.slice(1).map((t, i) => Math.fround(t - times[i]!)).sort((a, b) => a - b);
  return {
    count: times.length, time, values: [Float32Array.from(values)], held: [null], fields: [{
      name: 'v', unit: 'A', group: 'Unit A', column: 1, min: Math.min(...values), max: Math.max(...values),
      constant: false, mixedUnits: false,
    }],
    timeName, timeUnit: 's', unparsedCells: 0, durationS: times.at(-1)! - times[0]!,
    medianDtS: dts[(times.length - 1) >> 1] ?? 0, maxGapS: 0, rateHz: 0,
  };
}

const ramp = (n: number, dt: number): number[] => Array.from({ length: n }, (_, i) => Math.fround(i * dt));

test('the whole run is the window; a run of one row is 1 unit wide', () => {
  assert.deepEqual(fullWindow(data([0, 1, 2], [1, 2, 3])), { x0: 0, x1: 2 });
  assert.deepEqual(fullWindow(data([5], [1])), { x0: 4.5, x1: 5.5 });
});

test('the zoom stops at 8 rows and at the whole run', () => {
  const d = data(ramp(100, 0.1), ramp(100, 1));
  assert.equal(MIN_ROWS, 8);
  assert.ok(Math.abs(minSpan(d) - 0.7) < 1e-6);
  let w = fullWindow(d);
  for (let i = 0; i < 20; i++) w = zoom(w, 0.5, 5, d);
  assert.ok(Math.abs(w.x1 - w.x0 - 0.7) < 1e-6);
  for (let i = 0; i < 20; i++) w = zoom(w, 2, 5, d);
  assert.deepEqual(w, fullWindow(d));
  // A run shorter than 8 rows zooms no further than itself.
  const short = data([0, 1, 2], [1, 2, 3]);
  assert.deepEqual(zoom(fullWindow(short), 0.5, 1, short), { x0: 0, x1: 2 });
});

test('a zoom keeps the point under the pointer in its place', () => {
  const d = data(ramp(101, 0.1), ramp(101, 1));
  const w = zoom({ x0: 0, x1: 10 }, 0.5, 7.5, d);
  assert.ok(Math.abs((7.5 - w.x0) / (w.x1 - w.x0) - 0.75) < 1e-9);
  assert.ok(Math.abs(w.x1 - w.x0 - 5) < 1e-9);
});

test('pan and clamp hold the window inside the run', () => {
  const d = data(ramp(101, 0.1), ramp(101, 1));
  assert.deepEqual(pan({ x0: 2, x1: 4 }, -5, d), { x0: 0, x1: 2 });
  const end = pan({ x0: 2, x1: 4 }, 50, d);
  assert.ok(Math.abs(end.x1 - 10) < 1e-6 && Math.abs(end.x1 - end.x0 - 2) < 1e-6);
  assert.deepEqual(clampWindow({ x0: -5, x1: 50 }, d), fullWindow(d));
  assert.deepEqual(follow({ x0: 0, x1: 2 }, 50, d).x1, d.time[50]);
  assert.deepEqual(follow({ x0: 4, x1: 6 }, 10, d).x0, d.time[10]);
  assert.deepEqual(follow({ x0: 0, x1: 2 }, 5, d), { x0: 0, x1: 2 });
});

test('the nearest row: ends, between two rows, equal times', () => {
  const time = Float32Array.from([0, 1, 2, 2, 4]);
  assert.equal(rowAt(time, -3), 0);
  assert.equal(rowAt(time, 9), 4);
  assert.equal(rowAt(time, 0.5), 0);
  assert.equal(rowAt(time, 0.51), 1);
  assert.equal(rowAt(time, 2), 2);
  assert.equal(rowAt(time, 3.1), 4);
});

test('the gap threshold is 3 medians or 0.5s, in whole milliseconds', () => {
  // Median 0.1s: 3 medians are 300ms, under 500ms.
  const d = data([0, 0.1, 0.2, 0.7, 1.2, 1.3, 1.4], [0, 0, 0, 0, 0, 0, 0]);
  assert.equal(gapMs(d), 500);
  // 0.2 to 0.7 is 500ms: the threshold itself, no gap; 0.7 to 1.2 reads
  // 0.50000006s as a float and is no gap either.
  assert.equal(gapBefore(d, 3, 500), false);
  assert.equal(gapBefore(d, 4, 500), false);
  // One more millisecond is a gap.
  const e = data([0, 0.1, 0.2, 0.701, 0.8, 0.9, 1.0], [0, 0, 0, 0, 0, 0, 0]);
  assert.equal(gapBefore(e, 3, gapMs(e)), true);
  assert.deepEqual(gapRanges(e, fullWindow(e), gapMs(e)).length, 1);
  // A median of 0.25s: 750ms.
  assert.equal(gapMs(data(ramp(9, 0.25), ramp(9, 1))), 750);
  // Rows numbered (no time column) have no gaps; nor have the ends.
  const rows = data([0, 1, 9], [0, 0, 0], '');
  assert.equal(gapBefore(rows, 2, 0), false);
  assert.equal(gapBefore(e, 0, 0), false);
  assert.equal(gapBefore(e, e.count, 0), false);
});

test('the scale pads 6%, never across zero; a constant one 1 each way', () => {
  const f = data([0, 1], [10, 20]).fields[0]!;
  const s = scaleOf(f);
  assert.ok(Math.abs(s.lo - 9.4) < 1e-5 && Math.abs(s.hi - 20.6) < 1e-5);
  assert.equal(scaleOf({ ...f, min: 0.1, max: 10 }).lo, 0);
  assert.equal(scaleOf({ ...f, min: -10, max: -0.1 }).hi, 0);
  assert.deepEqual(scaleOf({ ...f, min: 3, max: 3 }), { lo: 2, hi: 4 });
  assert.deepEqual(scaleOf({ ...f, min: NaN, max: NaN }), { lo: 0, hi: 1 });
});

test('ticks, decimals and values with their unit and no space', () => {
  assert.deepEqual(ticks(0, 10, 5), [0, 2, 4, 6, 8, 10]);
  assert.deepEqual(ticks(-1, 1, 2), [-1, 0, 1]);
  assert.deepEqual(ticks(3, 3, 4), [3]);
  assert.equal(decimals(1000), 0);
  assert.equal(decimals(1), 2);
  assert.equal(decimals(0.01), 4);
  assert.equal(formatValue(1500, 'us', 600), '1500us');
  assert.equal(formatValue(0.6271, 'A', 1), '0.63A');
  assert.equal(formatValue(38.5, 'deg', 90), '38.5\u00b0');
  assert.equal(formatValue(-0.001, 'A', 1), '0.00A');
  assert.equal(formatValue(NaN, 'A', 1), '--');
});

test('a trace reduced to pixel columns keeps each column\'s span and breaks at a gap', () => {
  // 1000 rows on 100px: 10 rows a column.
  const n = 1000;
  const d = data(ramp(n, 0.01), Array.from({ length: n }, (_, i) => (i % 10 === 3 ? 5 : 1)));
  const cols = traceColumns(d, d.values[0]!, fullWindow(d), 100, gapMs(d));
  assert.ok(cols.length >= 99 && cols.length <= 101);
  assert.ok(cols.every((c) => c.max === 5 || c.px === 99 || c.px === 0));
  assert.ok(cols.every((c) => !c.gap));
  // A gap of 2s breaks the trace at its first row after it.
  const t = [...ramp(10, 0.1), ...ramp(10, 0.1).map((x) => Math.fround(x + 3))];
  const g = data(t, t.map(() => 1));
  const gc = traceColumns(g, g.values[0]!, fullWindow(g), 200, gapMs(g));
  assert.equal(gc.filter((c) => c.gap).length, 1);
  // NaN cells before a column's first number are left out.
  const nan = data([0, 1, 2], [NaN, NaN, 4]);
  assert.equal(traceColumns(nan, nan.values[0]!, fullWindow(nan), 10, 500).length, 1);
  assert.deepEqual(traceColumns(nan, nan.values[0]!, { x0: 1, x1: 1 }, 10, 500), []);
});

test('the statistics between two rows against a direct sum', () => {
  const v = Float32Array.from([1, 2, NaN, 4, 8]);
  assert.deepEqual(stats(v, 0, 4), { min: 1, max: 8, mean: 15 / 4, n: 4 });
  assert.deepEqual(stats(v, 4, 3), { min: 4, max: 8, mean: 6, n: 2 });
  assert.equal(stats(v, 2, 2).n, 0);
});

test('the window statistics take the rows inside the window, equal last times included', () => {
  const time = Float32Array.from([0, 1, 2, 2]);
  assert.deepEqual(windowRows(time, { x0: 0, x1: 2 }), [0, 3]);
  const d = data([0, 1, 2, 2], [1, 2, 3, 99]);
  const all = new WindowCache().get(d, fullWindow(d), 100, 500, [0]).lanes.get(0)!.stats;
  assert.deepEqual(all, { min: 1, max: 99, mean: 26.25, n: 4 });
  // Bounds between rows take no row outside them.
  assert.deepEqual(windowRows(time, { x0: 0.6, x1: 1.4 }), [1, 1]);
  assert.deepEqual(windowRows(time, { x0: 0.2, x1: 0.8 }), null);
  const none = new WindowCache().get(d, { x0: 0.2, x1: 0.8 }, 100, 500, [0]).lanes.get(0)!.stats;
  assert.equal(none.n, 0);
});

test('the window figures are computed once while only the cursor moves', () => {
  const d = data(ramp(1000, 0.01), ramp(1000, 1));
  const c = new WindowCache();
  const w = fullWindow(d);
  const a = c.get(d, w, 500, 500, [0]);
  assert.equal(c.get(d, { ...w }, 500, 500, [0]), a);
  assert.equal(c.computed, 1);
  c.get(d, zoom(w, 0.5, 5, d), 500, 500, [0]);
  c.get(d, zoom(w, 0.5, 5, d), 400, 500, [0]);
  c.get(d, zoom(w, 0.5, 5, d), 400, 500, []);
  c.get(data(ramp(1000, 0.01), ramp(1000, 1)), zoom(w, 0.5, 5, d), 400, 500, []);
  assert.equal(c.computed, 5);
});

test('only the newest load is current', () => {
  const l = new Latest();
  const first = l.begin();
  const second = l.begin();
  assert.equal(l.isCurrent(first), false);
  assert.equal(l.isCurrent(second), true);
});

test('a trace takes every row at the window\'s last time', () => {
  // Rows 2 and 3 share the last time; the spike of row 3 is drawn at FIT.
  const d = data([0, 1, 2, 2], [1, 2, 3, 99]);
  const cols = traceColumns(d, d.values[0]!, fullWindow(d), 100, 500);
  assert.equal(cols.at(-1)!.max, 99);
  assert.equal(cols.at(-1)!.last, 99);
  // Inside a longer run: rows at x1 and the first row after it.
  const e = data([0, 1, 2, 2, 3], [1, 2, 3, 99, 4]);
  const ec = traceColumns(e, e.values[0]!, { x0: 0, x1: 2 }, 100, 500);
  assert.ok(ec.some((c) => c.max === 99));
  assert.equal(ec.at(-1)!.last, 4);
  assert.equal(upperBound(Float32Array.from([0, 2, 2, 3]), 2), 3);
  assert.equal(upperBound(Float32Array.from([0, 2, 2, 3]), 5), 4);
  // A gap that ends after a row of equal time at x1 is still found.
  const g = data([0, 0.1, 0.2, 0.2, 3], [0, 0, 0, 0, 0]);
  assert.equal(gapRanges(g, { x0: 0, x1: g.time[2]! }, gapMs(g)).length, 1);
});

test('a constant series of 1e9 keeps a scale of the floats next to it', () => {
  const f = data([0, 1], [1e9, 1e9]).fields[0]!;
  const s = scaleOf(f);
  assert.ok(s.hi > s.lo);
  assert.equal(s.lo, Math.fround(1e9) - 64);
  assert.equal(s.hi, Math.fround(1e9) + 64);
  assert.equal(nextFloat(-1e9, 1), Math.fround(-1e9) + 64);
  assert.equal(nextFloat(0, -1), -1.401298464324817e-45);
  assert.equal(nextFloat(1, 1), 1 + 2 ** -23);
  // One either way still works where it can.
  assert.deepEqual(scaleOf({ ...f, min: 1e6, max: 1e6 }), { lo: 999999, hi: 1000001 });
});

test('rows of equal time take the median of the intervals in which time moves for the zoom floor', () => {
  // Pairs of rows at one time, 0.1s apart: the median of all intervals is 0.
  const times = Array.from({ length: 40 }, (_, i) => Math.fround(Math.floor(i / 2) * 0.1));
  const d = data(times, times.map(() => 1));
  assert.equal(d.medianDtS, 0);
  assert.ok(Math.abs(positiveMedianDt(d) - 0.1) < 1e-6);
  assert.ok(Math.abs(minSpan(d) - 0.7) < 1e-6, `${minSpan(d)}`);
  let w = fullWindow(d);
  for (let i = 0; i < 20; i++) w = zoom(w, 0.5, 1, d);
  assert.ok(w.x1 - w.x0 < 1, `${w.x1 - w.x0}`);
  // All rows at one time: no interval moves, the window is the run's 1 unit.
  const flat = data([2, 2, 2], [1, 2, 3]);
  assert.equal(positiveMedianDt(flat), 0);
  assert.equal(minSpan(flat), 1);
});
