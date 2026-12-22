// The legend's file names (page/legend.ts): the start and the end a narrow
// chip keeps, and the middle it cuts.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { nameParts } from '../src/page/legend.ts';

test('names that differ in the number at the end keep it whatever the width', () => {
  assert.deepEqual(nameParts('limit run_000.csv'), ['', 'limit run_', '000.csv']);
  assert.deepEqual(nameParts('limit run_001.csv'), ['', 'limit run_', '001.csv']);
  assert.deepEqual(nameParts('limit run_002.csv'), ['', 'limit run_', '002.csv']);
});

test('a run keeps its prefix, its number and its extension', () => {
  assert.deepEqual(nameParts('MOTOR042_kv1200.CSV'), ['MOTOR042', '_kv1200', '.CSV']);
  assert.deepEqual(nameParts('MOTOR043_kv1200.CSV'), ['MOTOR043', '_kv1200', '.CSV']);
  assert.deepEqual(nameParts('ATEST001_right side.CSV'), ['ATEST001', '_right side', '.CSV']);
  assert.deepEqual(nameParts('esc007.txt'), ['esc007', '', '.txt']);
  assert.deepEqual(nameParts('MOTOR042-kv1200.CSV'), ['MOTOR042', '-kv1200', '.CSV']);
  assert.deepEqual(nameParts('servo2000us wide.csv'), ['servo2000', 'us wide', '.csv']);
  assert.deepEqual(nameParts('RSRV003'), ['RSRV003', '', '']);
  assert.deepEqual(nameParts('MOTOR4 left.csv'), ['', 'MOTOR', '4 left.csv']);
});

test('a name without a number near its end keeps its last 8 characters', () => {
  assert.deepEqual(nameParts('a renamed run.csv'), ['', 'a renamed', ' run.csv']);
  assert.deepEqual(nameParts('7 on the long rudder of the glider.csv'), ['', '7 on the long rudder of the gl', 'ider.csv']);
  assert.deepEqual(nameParts('run.csv'), ['', '', 'run.csv']);
  assert.deepEqual(nameParts('song of a servo.mp3'), ['', 'song of a s', 'ervo.mp3']);
});
