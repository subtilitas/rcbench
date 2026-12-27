// The drawing's scene: the tray beside the box, a dragged element and the area the drawing needs.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { bounds } from '../src/geom.ts';
import { scene } from '../src/scene.ts';
import { defaultState, setCount } from '../src/state.ts';

test('tray elements stand right of the box and do not overlap each other', () => {
  const s = defaultState();
  setCount(s, 'bench', 1);
  setCount(s, 'balance_node', 3);
  setCount(s, 'rect', 2);
  const sc = scene(s);
  assert.equal(sc.items.length, 6);
  const boxes = sc.items.map((i) => bounds(i.poly));
  for (const b of boxes) assert.ok(b.x0 >= s.w, 'inside the box area');
  for (let i = 0; i < boxes.length; i++) {
    for (let j = i + 1; j < boxes.length; j++) {
      const a = boxes[i]!, b = boxes[j]!;
      assert.ok(a.x1 <= b.x0 || b.x1 <= a.x0 || a.y1 <= b.y0 || b.y1 <= a.y0, `${i} and ${j} overlap`);
    }
  }
  assert.ok(sc.tray !== null && sc.view.x1 >= sc.tray.x1);
});

test('a placed element keeps its place and a dragged one follows the pointer', () => {
  const s = defaultState();
  setCount(s, 'angle185', 2);
  s.elems[0]!.x = 100; s.elems[0]!.y = 80;
  const sc = scene(s, { uid: 2, x: 150, y: 90 });
  assert.deepEqual([sc.items[0]!.cx, sc.items[0]!.cy, sc.items[0]!.inBox], [100, 80, true]);
  assert.deepEqual([sc.items[1]!.cx, sc.items[1]!.cy, sc.items[1]!.inBox], [150, 90, false]);
  assert.equal(sc.tray, null);
});

test('no tray without waiting elements', () => {
  const s = defaultState();
  assert.equal(scene(s).tray, null);
});
