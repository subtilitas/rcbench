// The finder of a free place: the middle of the box, clear of the walls and of the other elements.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { layoutIssues } from '../src/design.ts';
import { freeSpot } from '../src/spot.ts';
import { defaultState, setCount } from '../src/state.ts';

test('the first element goes to the middle of the box, clear of the walls', () => {
  const s = defaultState();
  setCount(s, 'bench', 1);
  const e = s.elems[0]!;
  const p = freeSpot(s, e)!;
  assert.ok(Math.abs(p.x - s.w / 2) <= 5 && Math.abs(p.y - s.l / 2) <= 5, JSON.stringify(p));
  e.x = p.x; e.y = p.y;
  assert.deepEqual(layoutIssues(s), []);
});

test('every element placed by the finder passes the export checks', () => {
  const s = defaultState();
  s.w = 420; s.l = 300;
  setCount(s, 'bench', 1);
  setCount(s, 'balance_sensor', 3);
  setCount(s, 'balance_node', 2);
  setCount(s, 'rect', 2);
  for (const e of s.elems) {
    const p = freeSpot(s, e);
    assert.ok(p !== null, `${e.kind} found no place`);
    e.x = p.x; e.y = p.y;
    assert.deepEqual(layoutIssues(s), [], `after ${e.kind}`);
  }
});

test('a turned element is placed by its turned outline', () => {
  const s = defaultState();
  s.w = 100; s.l = 200;
  setCount(s, 'balance_sensor', 1);
  const e = s.elems[0]!;
  e.rot = 90;
  const p = freeSpot(s, e)!;
  e.x = p.x; e.y = p.y;
  assert.deepEqual(layoutIssues(s), []);
});

test('a box that is full gives no place', () => {
  const s = defaultState();
  s.w = 100; s.l = 100;
  setCount(s, 'bench', 1);
  assert.equal(freeSpot(s, s.elems[0]!), null);
});

test('a crowded box still finds the gap that is there', () => {
  const s = defaultState();
  s.w = 300; s.l = 200;
  setCount(s, 'rect', 2);
  const [a, b] = s.elems as [typeof s.elems[0], typeof s.elems[0]];
  a.w = 120; a.l = 190; b.w = 120; b.l = 150; a.fc = 0; b.fc = 0;
  a.x = 64; a.y = 100;
  const p = freeSpot(s, b)!;
  assert.ok(p !== null);
  b.x = p.x; b.y = p.y;
  assert.deepEqual(layoutIssues(s), []);
});

test('the element itself and elements in the tray do not block', () => {
  const s = defaultState();
  setCount(s, 'bench', 2);
  const [a, b] = s.elems as [typeof s.elems[0], typeof s.elems[0]];
  a.x = 100; a.y = 100;
  const p = freeSpot(s, a)!;
  assert.ok(Math.abs(p.x - s.w / 2) <= 5);
  // b waits in the tray: asking for a's place ignores b.
  assert.ok(b.x === null);
});
