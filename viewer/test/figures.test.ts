// The viewer's figures against the panel's: test/figures/log_fig.json is
// the host suite's test_log_fig output (shared/logfile/log_fig.c) for 6
// fixtures, each fixture's table as one run.  Every line's figure, step
// and value is compared at the JSON's 5 significant digits.  Where the
// host suite's own copy (test/host/fixtures/log_fig.json) is in the tree,
// the viewer's copy must equal it.  Then the table of several runs, the
// matched range, and the writing of values and differences.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { analyse } from '../src/reader/csv.ts';
import { byteString } from '../src/reader/bytes.ts';
import type { PresetId } from '../src/gen/tables.ts';
import { type FigRun, figMatched, figRead, figRange, figValue, sameSet } from '../src/figures/fig.ts';
import { figFormat, figFormatDiff, figTable, fixed } from '../src/figures/table.ts';

const HERE = fileURLToPath(new URL('./figures/', import.meta.url));
const HOST = fileURLToPath(new URL('../../test/host/fixtures/', import.meta.url));

interface Entry { key: string; test?: number; set?: number; value: number | null }
interface FileFigs { file: string; kind: PresetId; range?: [number, number]; figures: Entry[] }
const JSON_TEXT = readFileSync(`${HERE}log_fig.json`, 'utf8');
const FIGS = (JSON.parse(JSON_TEXT) as { files: FileFigs[] }).files;

function load(name: string, kind: PresetId): FigRun {
  const path = existsSync(`${HERE}${name}`) ? `${HERE}${name}` : `${HOST}${name}`;
  return loadText(byteString(readFileSync(path)), kind);
}

function loadText(text: string, kind: PresetId): FigRun {
  const { err, an } = analyse(text);
  assert.equal(err, 'OK');
  const run = figRead(text, an, kind);
  assert.ok(run !== null);
  return run;
}

/** %.5g of the JSON: equal to 5 significant digits. */
function close(got: number | null, want: number | null, what: string): void {
  if (want === null || got === null) {
    assert.equal(got, want, what);
    return;
  }
  const tol = Math.max(Math.abs(want) * 1e-5 * 5, 1e-9);
  assert.ok(Math.abs(got - want) <= tol, `${what}: ${got} against ${want}`);
}

test('the host suite\'s copy of the JSON, where present, equals the viewer\'s', () => {
  const host = `${HOST}log_fig.json`;
  if (existsSync(host)) assert.equal(readFileSync(host, 'utf8'), JSON_TEXT);
  for (const f of ['limit-two-sides.csv', 'atest-two-steps.csv', 'sweep-triangle.csv']) {
    if (existsSync(`${HOST}${f}`)) assert.equal(readFileSync(`${HOST}${f}`, 'utf8'), readFileSync(`${HERE}${f}`, 'utf8'));
  }
});

for (const f of FIGS) {
  test(`${f.file}: every figure equals the panel's`, () => {
    const run = load(f.file, f.kind);
    const t = figTable([run])!;
    assert.ok(t !== null);
    if (f.range !== undefined) {
      assert.ok(t.matched !== null);
      close(t.matched[0], f.range[0], 'range lo');
      close(t.matched[1], f.range[1], 'range hi');
    } else {
      assert.equal(t.matched, null);
    }
    assert.deepEqual(t.lines.map((l) => l.id), f.figures.map((e) => e.key));
    t.lines.forEach((l, i) => {
      const e = f.figures[i]!;
      if (e.test !== undefined) {
        assert.equal(l.step!.test, e.test);
        assert.equal(Number(l.step!.set.toFixed(2)), e.set);
      }
      close(l.v[0]!, e.value, `${f.file} ${e.key} ${e.set ?? ''}`);
    });
  });
}

test('the matched range is the part every run covers; none when two do not overlap', () => {
  const a = load('limit-two-sides.csv', 'LIMIT');
  assert.deepEqual(figRange(a), [1460, 1530]);
  const shifted = byteString(readFileSync(`${HERE}limit-two-sides.csv`)).replace(/;(1[45]\d0);/g, (_, p: string) => `;${Number(p) + 50};`);
  const b = loadText(shifted, 'LIMIT');
  assert.deepEqual(figRange(b), [1510, 1580]);
  assert.deepEqual(figMatched([a, b]), [1510, 1530]);
  const far = loadText(byteString(readFileSync(`${HERE}limit-two-sides.csv`)).replace(/;(1[45]\d0);/g, (_, p: string) => `;${Number(p) + 500};`), 'LIMIT');
  assert.equal(figMatched([a, far]), null);
  // An empty matched range leaves only the figures that need none.
  const t = figTable([a, far])!;
  assert.deepEqual(t.lines.map((l) => l.id), ['free_low', 'free_high', 'bound_low', 'end_low']);
  assert.equal(figValue(a, 'mean_cur', null, NaN, NaN), null);
});

test('a table of two runs: one column a run, mixed kinds refused, at most 4 runs', () => {
  const a = load('limit-two-sides.csv', 'LIMIT');
  const s = load('sweep-triangle.csv', 'SERVO');
  assert.equal(figTable([a, s]), null);
  assert.equal(figTable([]), null);
  assert.equal(figTable([a, a, a, a, a]), null);
  const t = figTable([a, a, a, a])!;
  assert.equal(t.files, 4);
  assert.ok(t.lines.every((l) => l.v.length === 4 && l.v.every((v) => v === l.v[0])));
});

test('ATEST steps match by test and voltage, not by number', () => {
  const a = load('atest-two-steps.csv', 'ATEST');
  // The same run with its steps numbered 7 and 8 and the 6.00V step first.
  const text = byteString(readFileSync(`${HERE}atest-two-steps.csv`)).split('\n');
  const head = text[0]!;
  const rows = text.slice(1).filter((l) => l !== '');
  const s1 = rows.filter((l) => l.includes(';STEP;1;')).map((l) => l.replace(';STEP;1;', ';STEP;8;'));
  const s2 = rows.filter((l) => l.includes(';STEP;2;')).map((l) => l.replace(';STEP;2;', ';STEP;7;'));
  const b = loadText([head, ...s2, ...s1, ''].join('\n'), 'ATEST');
  const t = figTable([a, b])!;
  assert.equal(t.steps, 2);
  const step = t.lines.filter((l) => l.id === 'step');
  assert.deepEqual(step.map((l) => l.v), [[1, 8], [2, 7]]);
  const travel = t.lines.filter((l) => l.id === 'travel_mean');
  assert.deepEqual(travel.map((l) => l.v), [[210, 210], [150, 150]]);
});

test('an aborted run\'s last row, its time and end= alone, changes no figure', () => {
  const text = byteString(readFileSync(`${HERE}atest-two-steps.csv`));
  const a = figTable([loadText(text, 'ATEST')])!;
  const b = figTable([loadText(`${text}1.8;;;;;;;;;;;;;;end=ERROR LIMIT\n`, 'ATEST')])!;
  assert.deepEqual(b, a);
});

test('a file with no angle leaves the angle figures out; one row gives what one row can', () => {
  const noAngle = byteString(readFileSync(`${HERE}limit-two-sides.csv`)).replace('angle (deg)', 'other (x)');
  const r = loadText(noAngle, 'LIMIT');
  assert.equal(r.hasAngle, false);
  const t = figTable([r])!;
  for (const id of ['gain', 'center', 'dev_max'] as const) assert.ok(!t.lines.some((l) => l.id === id));
  const one = 'row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;free (A);threshold (A);end point (us)\n1;1;LOW;1500;0.050;5.00;0.00;BASE;0.050;;\n';
  const o = loadText(one, 'LIMIT');
  assert.deepEqual(figRange(o), [1500, 1500]);
  assert.equal(figValue(o, 'gain', null, 1500, 1500), null);
  assert.equal(figValue(o, 'peak_cur', null, 1500, 1500), Math.fround(0.05));
  assert.equal(figValue(o, 'noise', null, 1500, 1500), null);
});

test('values and differences are written with their units and no space', () => {
  assert.equal(figFormat('mean_cur', 0.182), '0.182A');
  assert.equal(figFormat('travel_mean', 212), '212ms');
  assert.equal(figFormat('gain', 10.3263), '10.33°/100us');
  assert.equal(figFormat('mean_cur', null), '');
  assert.equal(figFormatDiff('mean_cur', 0.182, 0.2637), '-31%');
  assert.equal(figFormatDiff('travel_mean', 212, 260), '-48ms');
  assert.equal(figFormatDiff('travel_mean', 260, 212), '+48ms');
  assert.equal(figFormatDiff('center', 0.001, 0.002), '0.00°');
  assert.equal(figFormatDiff('mean_cur', 0.1, 0), '');
  assert.equal(figFormatDiff('step', 2, 1), '');
  // %.Nf takes a tie to the even digit, as printf does.
  assert.equal(fixed(2.5, 0), '2');
  assert.equal(fixed(3.5, 0), '4');
  assert.equal(fixed(-2.5, 0), '-2');
  assert.equal(fixed(0.125, 2), '0.12');
  assert.equal(fixed(1.005, 2), (1.005).toFixed(2));
});

test('a column in another unit is read in the figure\'s unit; an unknown unit is left out (log_fig_read.c)', () => {
  const base = byteString(readFileSync(`${HERE}limit-two-sides.csv`));
  const a = loadText(base, 'LIMIT');
  // current in mA: every current figure as in A.
  const ma = base.replace('current (A)', 'current (mA)').split('\n').map((line, i) => {
    if (i === 0 || line === '') return line;
    const c = line.split(';');
    c[4] = (Number(c[4]) * 1000).toFixed(0);
    return c.join(';');
  }).join('\n');
  const b = loadText(ma, 'LIMIT');
  const [lo, hi] = figRange(a)!;
  for (const id of ['mean_cur', 'peak_cur', 'noise'] as const) {
    close(figValue(b, id, null, lo, hi), figValue(a, id, null, lo, hi), id);
  }
  // A current in a unit no figure knows (W) gives no current figure.
  const w = loadText(base.replace('current (A)', 'current (W)'), 'LIMIT');
  assert.equal(figValue(w, 'peak_cur', null, lo, hi), null);
});

test('set voltages 50mV apart are one step, 51mV apart two (log_fig_same_set)', () => {
  assert.equal(sameSet(6.0, 6.05), true);
  assert.equal(sameSet(6.0, 6.051), false);
  assert.equal(sameSet(4.8, 4.75), true);
  assert.equal(sameSet(NaN, 4.8), false);
  assert.equal(sameSet(2e6, 2e6), false);
});

test('a time column that steps back gives no period and no reversal peak', () => {
  const base = byteString(readFileSync(`${HERE}sweep-triangle.csv`));
  const back = base.replace('\n0.60;', '\n0.20;');
  const r = loadText(back, 'SERVO');
  assert.equal(r.hasTime, false);
  assert.equal(figValue(r, 'reversal', null, 1500, 1550), null);
});
