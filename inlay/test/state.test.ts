// The design state: the hash round trip, clamped values, element counts, pocket depth and outlines.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { CATALOGUE } from '../src/catalogue.ts';
import { area } from '../src/geom.ts';
import { type Elem, KINDS, MAX_ELEMENTS, decode, decodeDesign, defaultState, droppedName, depthOf, encode, fileStem, heightOf, newElem, outlineOf, placedOutline, setCount } from '../src/state.ts';

test('the design survives the hash', () => {
  const s = defaultState();
  s.w = 412.5; s.l = 280; s.h = 75; s.floor = 4; s.wall = 2.5;
  setCount(s, 'bench', 1);
  setCount(s, 'rect', 2);
  setCount(s, 'circle', 1);
  const [b, r1, r2, c] = s.elems as [Elem, Elem, Elem, Elem];
  b.x = 120.25; b.y = 80; b.rot = 90; b.depth = 20.5;
  r1.x = 300; r1.y = 200; r1.rot = 33.333; r1.w = 70; r1.l = 55; r1.h = 12;
  void r2;
  c.w = 25; c.l = 25; c.h = 8;
  s.arrange = true;
  const back = decode(encode(s));
  assert.deepEqual(back, s);
  assert.equal(encode(back!), encode(s));
});

test('a hash without a box is no design', () => {
  assert.equal(decode(''), null);
  assert.equal(decode('#floor=3'), null);
  assert.equal(decode('#box=300,x,60'), null);
});

test('values are clamped and unknown elements dropped', () => {
  const s = decode('#box=5,5000,60&floor=99&wall=0&e=nothing,1,1,0,,,,;c6147,60,60,0,,,,;rect,10,10,0,,1,9999,0;circle,,,5,,,,;bench,1,')!;
  assert.deepEqual([s.w, s.l, s.h, s.floor, s.wall], [50, 1000, 60, 20, 1]);
  assert.deepEqual(s.elems.map((e) => e.kind), ['rect', 'circle', 'bench']);
  assert.equal(s.elems[0]?.w, 5);
  assert.equal(s.elems[0]?.l, 500);
  assert.equal(s.elems[1]?.x, null);
  assert.equal(s.elems[2]?.x, null);
  assert.equal(s.arrange, false);
});

test('an element count change keeps placed elements and removes tray ones first', () => {
  const s = defaultState();
  setCount(s, 'balance_node', 3);
  s.elems[0]!.x = 50; s.elems[0]!.y = 50;
  setCount(s, 'balance_node', 1);
  assert.equal(s.elems.length, 1);
  assert.equal(s.elems[0]?.x, 50);
  setCount(s, 'balance_node', 0);
  assert.equal(s.elems.length, 0);
});

test('depth follows the device and is clamped to the slab less the floor', () => {
  const s = defaultState();
  const e = newElem(1, 'bench');
  assert.equal(heightOf(e), 36.8);
  assert.equal(depthOf(s, e), 36.8);
  s.h = 50;
  assert.equal(depthOf(s, e), 36.8);
  s.h = 38;
  assert.equal(depthOf(s, e), 35);
  e.depth = 10;
  assert.equal(depthOf(s, e), 10);
  e.depth = 99;
  assert.equal(depthOf(s, e), 35);
});

test('free shapes carry the clearance', () => {
  const r = newElem(1, 'rect');
  r.w = 50; r.l = 30; r.fc = 0;
  assert.ok(Math.abs(area(outlineOf(r)) - 51 * 31) < 1e-9);
  const c = newElem(2, 'circle');
  c.w = 40; c.fc = 0;
  const a = area(outlineOf(c));
  assert.ok(a > Math.PI * 20.5 ** 2 && a < Math.PI * 20.6 ** 2, `${a}`);
});

test('a placed outline is the outline moved and turned', () => {
  const e = newElem(1, 'rect');
  e.w = 20; e.l = 10; e.x = 100; e.y = 50; e.rot = 90; e.fc = 0;
  const xs = placedOutline(e).map((p) => p[0]);
  const ys = placedOutline(e).map((p) => p[1]);
  assert.deepEqual([Math.min(...xs), Math.max(...xs), Math.min(...ys), Math.max(...ys)], [94.5, 105.5, 39.5, 60.5]);
});

test('the file name holds the box size', () => {
  assert.equal(fileStem({ w: 300, l: 200.5, h: 60 }), 'inlay-300x200.5x60');
});

test('the catalogue: every outline is a counter-clockwise polygon of at most 200 points around its bounding box center', () => {
  assert.equal(CATALOGUE.elements.length, KINDS.length - 2);
  for (const e of CATALOGUE.elements) {
    assert.ok(e.name.en !== '' && e.name.de !== '', e.id);
    assert.ok((e.files.length > 0 || e.source === 'private-stl') && e.height > 0, e.id);
    assert.ok(e.outline.length >= 4 && e.outline.length <= 200, `${e.id}: ${e.outline.length} points`);
    assert.ok(area(e.outline) > 0, `${e.id} is clockwise`);
    const xs = e.outline.map((p) => p[0]);
    const ys = e.outline.map((p) => p[1]);
    assert.ok(Math.abs(Math.min(...xs) + Math.max(...xs)) < 0.011 && Math.abs(Math.min(...ys) + Math.max(...ys)) < 0.011, e.id);
    assert.ok(Math.abs(Math.max(...xs) - Math.min(...xs) - e.size[0]) < 0.011, e.id);
  }
});

test('an element whose kind left the catalogue is listed, one entry per element', () => {
  const d = decodeDesign('#box=300,200,60&e=bench,10,10,0,,,,;c6147,60,60,0,,,,;nothing,1,1,0,,,,;c6147,,,0,,,,;rect,10,10,0,,5,9,3')!;
  assert.deepEqual(d.dropped, ['c6147', 'nothing', 'c6147']);
  assert.deepEqual(d.state.elems.map((e) => e.kind), ['bench', 'rect']);
  assert.deepEqual(decode('#box=300,200,60&e=bench,10,10,0,,,,;c6147,60,60,0,,,,'), decodeDesign('#box=300,200,60&e=bench,10,10,0,,,,;c6147,60,60,0,,,,')!.state);
});

test('a design without a gone kind lists nothing, also with an empty or missing element list', () => {
  assert.deepEqual(decodeDesign('#box=300,200,60&e=bench,10,10,0,,,,;rect,10,10,0,,5,9,3')!.dropped, []);
  assert.deepEqual(decodeDesign('#box=300,200,60&e=')!.dropped, []);
  assert.deepEqual(decodeDesign('#box=300,200,60')!.dropped, []);
  assert.deepEqual(decodeDesign('#box=300,200,60&e=bench,,,0,,,,;;rect,,,0,,5,9,3;')!.dropped, []);
  assert.equal(decodeDesign('#floor=3'), null);
});

test('elements past the limit are not listed as dropped', () => {
  const many = Array.from({ length: MAX_ELEMENTS }, () => 'rect,,,0,,5,9,3').join(';');
  const d = decodeDesign(`#box=300,200,60&e=${many};c6147,,,0,,,,`)!;
  assert.equal(d.state.elems.length, MAX_ELEMENTS);
  assert.deepEqual(d.dropped, []);
});

test('a dropped kind is named in both languages, an unknown one by its id', () => {
  assert.equal(droppedName('c6147', 'en'), 'C6-1.47 node');
  assert.equal(droppedName('c6147', 'de'), 'C6-1.47-Modul');
  assert.equal(droppedName('nothing', 'en'), 'nothing');
  assert.equal(droppedName('x'.repeat(100), 'de').length, 40);
});
