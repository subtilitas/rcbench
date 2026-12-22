// The legend's file names (page/legend.ts): the start a narrow chip cuts and
// the end it keeps.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { nameParts } from '../src/page/legend.ts';

test('names that differ in the number at the end keep it whatever the width', () => {
  assert.deepEqual(nameParts('limit run_000.csv'), ['limit run_', '000.csv']);
  assert.deepEqual(nameParts('limit run_001.csv'), ['limit run_', '001.csv']);
  assert.deepEqual(nameParts('limit run_002.csv'), ['limit run_', '002.csv']);
  assert.deepEqual(nameParts('ATEST042_dry.CSV'), ['ATEST', '042_dry.CSV']);
});

test('a name without a number near its end keeps its last 8 characters', () => {
  assert.deepEqual(nameParts('a renamed run.csv'), ['a renamed', ' run.csv']);
  assert.deepEqual(nameParts('7 on the long rudder of the glider.csv'), ['7 on the long rudder of the gl', 'ider.csv']);
  assert.deepEqual(nameParts('run.csv'), ['', 'run.csv']);
  assert.deepEqual(nameParts('song of a servo.mp3'), ['song of a s', 'ervo.mp3']);
});
