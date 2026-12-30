// The figures between two cursors against the C code's: the host program
// test/host/cursor_figures.c writes viewer/test/cursor-figures.json from
// shared/logfile/log_meas.c, the CSV text of each case included, and the
// host suite fails when the file differs from what the C code gives.  Every
// double is compared exactly, every text and every reason too.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { analyse, build } from '../src/reader/csv.ts';
import { ampFactor, charge, energy, hasNumber, measText, seriesSpan, spanHz, spanSeconds, voltageOf } from '../src/plot/span.ts';
import { gapMs } from '../src/plot/view.ts';

type Num = number | null;
type Text = string | null;
interface Series {
  name: string; a: Num; b: Num; diff: Num; n: number; min: Num; max: Num; mean: Num; pp: Num;
  no_charge: string; no_energy: string; slope: Num; slope_text: Text; mah: Num; mah_text: Text; charge_gaps: boolean;
  voltage: Text; wh: Num; wh_text: Text; watt: Num; watt_text: Text; energy_gaps: boolean;
}
interface Case {
  name: string; csv: string; columns: number[]; timed: boolean; has_time: boolean; gap_ms: number; have: string[];
  pairs: { rows: [number, number]; dt: Num; hz: Num; hz_text: Text; series: Series[] }[];
}

const CASES = JSON.parse(readFileSync(new URL('./cursor-figures.json', import.meta.url), 'utf8')) as Case[];
const orNull = (v: number): Num => (Number.isNaN(v) ? null : v);
const text = (v: Num, unit: string): Text => (v === null ? null : measText(v, unit));

test('the file holds the cases of the specification', () => {
  const pairs = CASES.flatMap((c) => c.pairs.map((p) => ({ c, p })));
  assert.ok(CASES.length >= 16);
  assert.ok(CASES.some((c) => !c.has_time) && CASES.some((c) => !c.timed) && CASES.some((c) => c.columns.length === 4));
  assert.ok(pairs.some(({ p }) => p.rows[0] > p.rows[1]) && pairs.some(({ p }) => p.rows[0] === p.rows[1]));
  assert.ok(pairs.some(({ p }) => p.series.some((s) => s.charge_gaps)) && pairs.some(({ p }) => p.series.some((s) => (s.mah ?? 0) < 0)));
});

for (const c of CASES) {
  test(`${c.name}: the figures are the panel's`, () => {
    const { err, an } = analyse(c.csv);
    assert.equal(err, 'OK');
    const { data: d } = build(c.csv, an, c.columns);
    assert.ok(d !== null);
    const limit = gapMs(d);
    assert.equal(limit, c.gap_ms);
    assert.equal(d.timeName !== '', c.has_time);
    assert.deepEqual(d.fields.map((_, k) => Array.from({ length: d.count }, (_x, i) => (hasNumber(d, k, i) ? '1' : '0')).join('')), c.have);
    const timed = c.timed && c.has_time;
    for (const p of c.pairs) {
      const [a, b] = p.rows;
      const dt = spanSeconds(d, a, b);
      const hz = orNull(spanHz(dt));
      assert.deepEqual({ dt: orNull(dt), hz, hz_text: text(hz, 'Hz') }, { dt: p.dt, hz: p.hz, hz_text: p.hz_text }, `rows ${a} and ${b}`);
      const got: Series[] = d.fields.map((f, k): Series => {
        // An XY graph's x is the first column loaded.
        const s = seriesSpan(d, k, a, b, c.timed ? null : { x: d.values[0]!, use: () => true }, timed);
        const q = timed ? charge(d, k, a, b, limit) : null;
        const e = timed ? energy(d, k, a, b, limit) : null;
        const u = voltageOf(d, k);
        const none = ampFactor(d, k) === null ? 'NO_CURRENT' : !timed ? 'NO_TIME' : null;
        const [slope, mah, wh, watt] = [orNull(s.slope), q?.value ?? null, e?.value ?? null, e?.watts ?? null];
        return {
          name: f.name, a: orNull(s.a), b: orNull(s.b), diff: orNull(s.diff), n: s.n, min: orNull(s.min), max: orNull(s.max),
          mean: orNull(s.mean), pp: orNull(s.pp), no_charge: none ?? (q !== null ? 'OK' : 'NO_SPAN'),
          no_energy: none ?? (u === null ? 'NO_VOLTAGE' : e !== null ? 'OK' : 'NO_SPAN'),
          slope, slope_text: text(slope, `${f.unit}/s`), mah, mah_text: text(mah, 'mAh'), charge_gaps: q?.gaps ?? false,
          voltage: u === null ? null : d.fields[u.field]!.name, wh, wh_text: text(wh, 'Wh'), watt, watt_text: text(watt, 'W'),
          energy_gaps: e?.gaps ?? false,
        };
      });
      // Without a figure there is nothing a gap was left out of.
      const want = p.series.map((s) => ({ ...s, charge_gaps: s.charge_gaps && s.mah !== null, energy_gaps: s.energy_gaps && s.wh !== null }));
      assert.deepEqual(got, want, `rows ${a} and ${b}`);
    }
  });
}
