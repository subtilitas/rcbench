// A series' colour and line (src/plot/series.ts): the quantity's in any
// place, the measured position solid beside its dashed command.

import assert from 'node:assert/strict';
import { test } from 'node:test';

import { MEASURED, SERIES_COLORS } from '../src/gen/tables.ts';
import { COMMAND_DASH, laneLook, seriesRole } from '../src/plot/series.ts';

test('a column has the colour of its quantity in any place', () => {
  for (const column of [0, 1, 5, 9]) {
    for (const [unit, role] of [['V', 'VOLT'], ['mA', 'CURR'], ['W', 'POWER'], ['rpm', 'RPM'], ['%', 'ACCENT']] as const) {
      assert.equal(laneLook({ name: 'x', unit, column }, true).color, SERIES_COLORS.dark[role]);
      assert.equal(laneLook({ name: 'x', unit, column }, false).color, SERIES_COLORS.light[role]);
    }
  }
  assert.notEqual(seriesRole('window', 'n', 0), seriesRole('window', 'n', 1));
  assert.equal(seriesRole('toString', 'toString', 0), 'LILAC');
});

test('a measured position is solid in a colour of its own, its command dashed', () => {
  assert.deepEqual([...MEASURED], ['angle', 'measured']);
  for (const dark of [true, false]) {
    const pulse = laneLook({ name: 'pulse', unit: 'us', column: 1 }, dark);
    const goal = laneLook({ name: 'goal', unit: 'deg', column: 3 }, dark);
    const angle = laneLook({ name: 'Angle', unit: 'deg', column: 2 }, dark);
    assert.deepEqual(pulse.dash, COMMAND_DASH);
    assert.equal(goal.color, pulse.color);
    assert.deepEqual(angle.dash, []);
    assert.notEqual(angle.color, pulse.color);
  }
});
