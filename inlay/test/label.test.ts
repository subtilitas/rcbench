// The plan's labels: every element shows its whole name, on the plan's scales.

import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { CATALOGUE } from '../src/catalogue.ts';
import { bounds } from '../src/geom.ts';
import { planLabel } from '../src/label.ts';

const words = (s: string): string => s.replace(/\s+/g, ' ').trim();

test('a wide pocket keeps the name on one line', () => {
  const l = planLabel(1, 'Bench with panel', 172.2, 134, 7.2, 4.8);
  assert.deepEqual(l.lines, ['1 Bench with panel']);
  assert.equal(l.rot, 0);
  assert.equal(l.size, 7.2);
});

test('the narrow XT60 display node box shows its whole name, wrapped, at 8px or more', () => {
  // 60.8 x 106.6mm at 0.6mm per px, as the plan on a 1280px screen draws it.
  const mm = 0.6;
  const l = planLabel(2, 'Display node box with XT60 seat', 60.8, 106.6, 12 * mm, 8 * mm);
  assert.equal(words(l.lines.join(' ')), '2 Display node box with XT60 seat');
  assert.ok(l.lines.length >= 2);
  assert.ok(l.size >= 8 * mm - 1e-9, `size ${l.size}`);
  // The lines lie inside the box (0.6 glyph width, 1.15 line height) in the way the label turns.
  const [bw, bh] = l.rot === 0 ? [60.8, 106.6] : [106.6, 60.8];
  assert.ok(Math.max(...l.lines.map((x) => x.length)) * 0.6 * l.size <= bw + 1e-9);
  assert.ok(l.lines.length * 1.15 * l.size <= bh + 1e-9);
});

test('a tall narrow pocket turns its label when the wrapped lines would be much smaller', () => {
  const l = planLabel(1, 'Display node box', 14, 100, 12, 1);
  assert.equal(l.rot, -90);
  assert.deepEqual(l.lines, ['1 Display node box']);
  const h = planLabel(1, 'Display node box', 100, 14, 12, 1);
  assert.equal(h.rot, 0);
  assert.deepEqual(h.lines, ['1 Display node box']);
});

test('every catalogue element keeps its whole name in both languages, at each zoom from 0.3 to 3mm per px', () => {
  for (const el of CATALOGUE.elements) {
    const b = bounds(el.outline);
    for (const lang of ['en', 'de'] as const) {
      for (const mm of [0.3, 0.6, 1, 2, 3]) {
        const l = planLabel(3, el.name[lang], b.x1 - b.x0, b.y1 - b.y0, 12 * mm, 8 * mm);
        assert.equal(words(l.lines.join(' ')), `3 ${el.name[lang]}`, `${el.id} ${lang} ${mm}`);
        assert.ok(l.size >= 8 * mm - 1e-9 && l.size <= 12 * mm + 1e-9);
      }
    }
  }
});

test('the name stays at the least size and overflows when the pocket is too small', () => {
  const l = planLabel(1, 'Balance sensor case', 5, 5, 7.2, 4.8);
  assert.equal(l.size, 4.8);
  assert.equal(words(l.lines.join(' ')), '1 Balance sensor case');
});
