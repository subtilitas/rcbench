// The size check: the first load with its static imports, the budgets, a folder outside the budget and a forbidden folder.

import assert from 'node:assert/strict';
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { test } from 'node:test';
import { initialFiles, kb, measure } from '../size.ts';

/** A build in a folder of its own: `files` maps a path below dist/ to its size in bytes or its text. */
function build(files: Record<string, number | string>): { dist: string; done: () => void } {
  const dist = mkdtempSync(join(tmpdir(), 'size-test-'));
  for (const [name, content] of Object.entries(files)) {
    mkdirSync(join(dist, name, '..'), { recursive: true });
    writeFileSync(join(dist, name), typeof content === 'number' ? 'x'.repeat(content) : content);
  }
  return { dist, done: () => rmSync(dist, { recursive: true, force: true }) };
}

const BASE = '/rcbench/x/';
const PAGE = `<script type="module" src="${BASE}assets/main.js"></script><link rel="stylesheet" href="${BASE}assets/main.css">`;

test('a size is written in kilobytes with one decimal', () => {
  assert.equal(kb(0), '0.0 kB');
  assert.equal(kb(1_449), '1.4 kB');
  assert.equal(kb(120_000), '120.0 kB');
});

test('the first load holds the page, what it names and the static imports of its scripts', () => {
  const b = build({
    'index.html': PAGE,
    'assets/main.js': `import{a}from"./dep.js";const lazy=()=>import("./later.js");export{a}`,
    'assets/dep.js': `export{b}from"./deeper.js"`,
    'assets/deeper.js': 'x',
    'assets/later.js': 'x'.repeat(50),
    'assets/main.css': 'x',
  });
  try {
    const names = [...initialFiles(b.dist, BASE, PAGE)].map((p) => p.slice(b.dist.length + 1)).sort();
    assert.deepEqual(names, ['assets/deeper.js', 'assets/dep.js', 'assets/main.css', 'assets/main.js', 'index.html'].sort());
  } finally { b.done(); }
});

test('the figures are the sums of the files and a build within its budgets passes', () => {
  const b = build({ 'index.html': PAGE, 'assets/main.js': 100, 'assets/main.css': 10, 'assets/other.js': 40 });
  try {
    const r = measure({ dist: b.dist, base: BASE, initial: PAGE.length + 110, total: PAGE.length + 150 });
    assert.equal(r.initial, PAGE.length + 110);
    assert.equal(r.total, PAGE.length + 150);
    assert.deepEqual(r.errors, []);
    assert.ok(r.lines.some((l) => l.includes('assets/other.js')));
  } finally { b.done(); }
});

test('1 byte over the initial budget or over the total budget fails', () => {
  const b = build({ 'index.html': PAGE, 'assets/main.js': 100, 'assets/main.css': 10, 'assets/other.js': 40 });
  try {
    const initial = PAGE.length + 110;
    const total = PAGE.length + 150;
    assert.deepEqual(measure({ dist: b.dist, base: BASE, initial: initial - 1, total }).errors, ['The build exceeds its size budget.']);
    assert.deepEqual(measure({ dist: b.dist, base: BASE, initial, total: total - 1 }).errors, ['The build exceeds its size budget.']);
  } finally { b.done(); }
});

test('a folder outside the budget is reported, left out of the total and may not be in the first load', () => {
  const b = build({ 'index.html': PAGE, 'assets/main.js': 100, 'assets/main.css': 10, 'pictures/a.webp': 500, 'pictures/b.webp': 500 });
  try {
    const o = { dist: b.dist, base: BASE, initial: 1_000_000, total: PAGE.length + 110, unbudgeted: ['pictures'] };
    const r = measure(o);
    assert.deepEqual(r.errors, []);
    assert.equal(r.total, PAGE.length + 110);
    assert.ok(r.lines.includes('pictures 1.0 kB in 2 files'));
  } finally { b.done(); }
  const named = `${PAGE}<img src="${BASE}pictures/a.webp">`;
  const c = build({ 'index.html': named, 'assets/main.js': 1, 'assets/main.css': 1, 'pictures/a.webp': 5 });
  try {
    const r = measure({ dist: c.dist, base: BASE, initial: 1_000_000, total: 1_000_000, unbudgeted: ['pictures'] });
    assert.equal(r.errors.length, 1);
    assert.match(r.errors[0] as string, /first load holds files of pictures\/: pictures\/a\.webp/);
  } finally { c.done(); }
});

test('a folder a build may not hold fails with its reason', () => {
  const b = build({ 'index.html': PAGE, 'assets/main.js': 1, 'assets/main.css': 1, 'fw/a.bin': 1 });
  try {
    const r = measure({ dist: b.dist, base: BASE, initial: 1_000_000, total: 1_000_000, forbidden: { fw: 'from the deploy.' } });
    assert.deepEqual(r.errors, ['dist/ holds a fw/ folder: from the deploy.']);
  } finally { b.done(); }
});

test('a build without index.html throws', () => {
  const b = build({ 'assets/main.js': 1 });
  try {
    assert.throws(() => measure({ dist: b.dist, base: BASE, initial: 1, total: 1 }));
  } finally { b.done(); }
});
