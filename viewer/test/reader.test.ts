// The viewer's reader against the C reader's figures of the same files:
// viewer/test/reader-figures.json is written by test/host/log_figures.c,
// and the host suite fails when the file differs from what the C reader
// reads.  Every figure is compared exactly; a sample array by the FNV-1a
// hash of its floats' bytes.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { analyse, build } from '../src/reader/csv.ts';
import { byteString } from '../src/reader/bytes.ts';
import { presetMatch, presetPicks } from '../src/reader/presets.ts';
import { LOG_MAX_SERIES } from '../src/gen/tables.ts';

const ROOT = fileURLToPath(new URL('../../', import.meta.url));

interface Series { hash: number; head: (number | null)[] }
// The JSON's field names are the C structs'.
interface Fig {
  file: string; analyse: string; cut_row: boolean; delimiter?: string; convention?: string; confident?: boolean;
  conflict?: boolean; votes?: number[]; time_index?: number; time_unit?: string; row_count?: number;
  ragged_rows?: number; long_rows?: number; max_fields?: number; truncated?: boolean;
  columns?: { raw: string; name: string; unit: string; samples: string[]; non_empty: number; parsed: number;
    bounds: number; unit_from_values: boolean; mixed_units: boolean; numeric: boolean; monotonic: boolean;
    min: number; max: number; first: number; last: number }[];
  preset?: string; picks?: number[]; build?: string; count?: number; time_name?: string; build_time_unit?: string;
  unparsed_cells?: number; duration_s?: number; median_dt_s?: number; max_gap_s?: number; rate_hz?: number;
  time?: Series;
  fields?: { name: string; unit: string; group: string; column: number; min: number; max: number;
    constant: boolean; mixed_units: boolean; values: Series }[];
}

const FIGS = JSON.parse(readFileSync(new URL('./reader-figures.json', import.meta.url), 'utf8')) as Fig[];

function series(v: Float32Array): Series {
  const bytes = new Uint8Array(v.buffer, v.byteOffset, v.byteLength);
  let h = 2166136261;
  for (const b of bytes) h = Math.imul(h ^ b, 16777619) >>> 0;
  return { hash: h, head: [...v.subarray(0, 3)].map((x) => (Number.isFinite(x) ? x : null)) };
}

const f32 = (x: number): number => Math.fround(x);

test('the corpus holds the fixtures and the viewer cases', () => {
  assert.ok(FIGS.length >= 25, `${FIGS.length} files`);
  assert.ok(FIGS.some((f) => f.file.startsWith('test/host/fixtures/')));
  assert.ok(FIGS.some((f) => f.analyse === 'TOO_MANY_COLUMNS'));
  assert.ok(FIGS.some((f) => f.analyse === 'NO_ROWS'));
});

for (const fig of FIGS) {
  test(`${fig.file} reads as the C reader reads it`, () => {
    const text = byteString(readFileSync(ROOT + fig.file));
    const name = fig.file.slice(fig.file.lastIndexOf('/') + 1);
    const { err, an } = analyse(text);
    assert.equal(err, fig.analyse);
    if (err !== 'OK') {
      assert.equal(an.cutRow, fig.cut_row);
      return;
    }
    assert.equal(an.delimiter, fig.delimiter);
    assert.equal(an.convention, fig.convention);
    assert.equal(an.conventionConfident, fig.confident);
    assert.equal(an.conventionConflict, fig.conflict);
    assert.deepEqual([an.votes.de, an.votes.en, an.votes.ambiguous], fig.votes);
    assert.equal(an.timeIndex, fig.time_index);
    assert.equal(an.timeUnit, fig.time_unit);
    assert.equal(an.rowCount, fig.row_count);
    assert.equal(an.raggedRows, fig.ragged_rows);
    assert.equal(an.longRows, fig.long_rows);
    assert.equal(an.maxFields, fig.max_fields);
    assert.equal(an.truncated, fig.truncated);
    assert.equal(an.cutRow, fig.cut_row);
    assert.equal(an.columns.length, fig.columns!.length);
    an.columns.forEach((col, c) => {
      const want = fig.columns![c]!;
      assert.deepEqual({
        raw: col.rawHeader, name: col.name, unit: col.unit, samples: col.samples, non_empty: col.nonEmpty,
        parsed: col.parsed, bounds: col.bounds, unit_from_values: col.unitFromValues, mixed_units: col.mixedUnits,
        numeric: col.numeric, monotonic: col.monotonic, min: col.min, max: col.max, first: col.first, last: col.last,
      }, want, `column ${c}`);
    });
    const preset = presetMatch(an, name);
    assert.equal(preset, fig.preset);
    const picks = presetPicks(preset, an, LOG_MAX_SERIES);
    assert.deepEqual(picks, fig.picks);
    const { err: berr, data } = build(text, an, picks.length > 0 ? picks : null);
    assert.equal(berr, fig.build);
    if (data === null) return;
    assert.equal(data.count, fig.count);
    assert.equal(data.timeName, fig.time_name);
    assert.equal(data.timeUnit, fig.build_time_unit);
    assert.equal(data.unparsedCells, fig.unparsed_cells);
    assert.equal(data.durationS, fig.duration_s);
    assert.equal(data.medianDtS, fig.median_dt_s);
    assert.equal(data.maxGapS, fig.max_gap_s);
    assert.equal(data.rateHz, fig.rate_hz);
    const t = series(data.time);
    assert.equal(t.hash, fig.time!.hash, 'time');
    assert.deepEqual(t.head, fig.time!.head.map((x) => (x === null ? null : f32(x))));
    assert.equal(data.fields.length, fig.fields!.length);
    data.fields.forEach((f, k) => {
      const want = fig.fields![k]!;
      assert.deepEqual({
        name: f.name, unit: f.unit, group: f.group, column: f.column, min: f.min, max: f.max,
        constant: f.constant, mixed_units: f.mixedUnits,
      }, {
        name: want.name, unit: want.unit, group: want.group, column: want.column, min: f32(want.min),
        max: f32(want.max), constant: want.constant, mixed_units: want.mixed_units,
      }, `field ${k}`);
      const got = series(data.values[k]!);
      assert.equal(got.hash, want.values.hash, `field ${k} values`);
      assert.deepEqual(got.head, want.values.head.map((x) => (x === null ? null : f32(x))));
    });
  });
}
