// The document model of the PDF export, over every distinct setup of the
// sweep in both languages, and at its limits.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import type { Catalogue, Lang, Selection } from '../../contract.ts';
import { CATALOGUE, FUNCTION_PLAIN, resolve, alwaysOn } from '../../src/core.ts';
import { missing } from '../../src/export/font.ts';
import { SECTION_ORDER, boldRuns, documentModel, fileName, isoDate, shortHash, strings } from '../../src/export/model.ts';
import type { Block, Doc } from '../../src/export/model.ts';
import { LINE_WORDS, PDF_STRINGS } from '../../src/export/text.ts';
import { LEGEND, STRINGS, t, tx } from '../../src/i18n.ts';
import { describe } from '../geometry.ts';
import { EMPTY, LANGS, LARGEST, NOW, SAMPLES, SMALLEST, fonts, urlOf, viewOf } from './helpers.ts';

type Kind = Block['kind'];
const blocks = (doc: Doc, id: string): Block[] => doc.sections.find((s) => s.id === id)?.blocks ?? [];
const one = <K extends Kind>(doc: Doc, id: string, kind: K): Extract<Block, { kind: K }> => {
  const found = blocks(doc, id).filter((b) => b.kind === kind);
  assert.equal(found.length, 1, `${id} holds ${found.length} ${kind} blocks`);
  return found[0] as Extract<Block, { kind: K }>;
};
const lists = (doc: Doc, id: string): Array<Extract<Block, { kind: 'list' }>> =>
  blocks(doc, id).filter((b) => b.kind === 'list') as Array<Extract<Block, { kind: 'list' }>>;
const plain = (text: string): string => text.replace(/<\/?b>/g, '');
const model = (lang: Lang, sample = LARGEST, catalogue: Catalogue = CATALOGUE): Doc => {
  const view = viewOf(sample.selection, sample.setup, lang, catalogue);
  return documentModel(view, urlOf(view), NOW);
};

test('the sweep holds setups from the base setup to the full bench', () => {
  assert.ok(SAMPLES.length > 1000);
  assert.ok(SMALLEST.setup.wires.length < LARGEST.setup.wires.length);
});

test('every setup of the sweep gives the sections in order, every part, every wire and every safety note, in both languages', () => {
  const glyphs = { regular: fonts().regular.font, bold: fonts().bold.font };
  const texts = new Set<string>();
  const findings: string[] = [];
  const stub = (): string => '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1 1"/>';
  for (const sample of SAMPLES) {
    for (const lang of LANGS) {
      const { setup } = sample;
      const view = viewOf(sample.selection, setup, lang);
      const doc = documentModel(view, urlOf(view), NOW, stub);
      const say = (what: string): void => {
        findings.push(`${describe(sample.selection)} ${lang}: ${what}`);
      };
      const want = SECTION_ORDER.filter((id) => id !== 'other' || CATALOGUE.notOnPage.length > 0);
      if (doc.sections.map((s) => s.id).join() !== want.join()) say(`sections ${doc.sections.map((s) => s.id).join()}`);

      const first = blocks(doc, 'title');
      if (first[0]?.kind !== 'title') say('the document does not start with its title');
      if (!first.some((b) => b.kind === 'link' && b.url === urlOf(view))) say('no share link');
      if (!first.some((b) => b.kind === 'para' && b.runs[0]?.text.includes(CATALOGUE.release))) say('no release');
      if (!first.some((b) => b.kind === 'para' && b.runs[0]?.text.includes('2026-03-04'))) say('no date');

      const safety = blocks(doc, 'safety')[0];
      if (safety?.kind !== 'safety' || blocks(doc, 'safety').length !== 1) say('the safety section is not one safety block');
      else {
        const got = safety.notes.map((n) => n.map((r) => r.text).join(''));
        const full = CATALOGUE.safety.map((s) => plain(tx(lang, s.text)));
        if (got.join('\n') !== full.join('\n')) say('the safety notes differ from the catalogue');
      }

      // The parts list holds the bench hardware; a test object stands under its own heading.
      const bench = setup.parts.filter((r) => r.part.testObject !== true);
      const objects = setup.parts.filter((r) => r.part.testObject === true);
      const tested = lists(doc, 'tested')[0]?.items ?? [];
      if (tested.map((i) => i.runs[0]?.text).join('|') !== objects.map((r) => tx(lang, r.part.name)).join('|')) say('the test objects differ from the setup');
      objects.forEach((r, i) => {
        const users = setup.functions.filter((f) => f.enabled && f.fn.drives === r.part.id);
        if (users.length === 0) say(`test object ${r.part.id} without a function`);
        const lines = tested[i]?.lines.map((l) => l.text).join('\n') ?? '';
        for (const f of users) if (!lines.includes(tx(lang, f.fn.name))) say(`test object ${r.part.id} does not name ${f.fn.id}`);
      });
      if ((objects.length === 0) !== blocks(doc, 'tested').some((b) => b.kind === 'para' && b.runs[0]?.text === t(lang, 'testedNone'))) say('the sentence for no test object does not follow the setup');

      // The power sources follow the data: every source of the setup, in its order, with every line of the catalogue.
      const power = lists(doc, 'power').flatMap((l) => l.items);
      if (power.length !== setup.power.length || setup.power.length === 0) say('the power sources differ from the setup');
      else {
        setup.power.forEach((entry, i) => {
          const item = power[i];
          const s = entry.source;
          if (item?.runs[0]?.text !== tx(lang, s.label)) say(`power source ${s.id} is out of place`);
          if ((item?.tags.join() ?? '') !== (entry.used ? t(lang, s.choice === undefined ? 'gIn' : 'gInOne') : '')) say(`power source ${s.id} carries the wrong mark`);
          const lines = item?.lines.map((l) => l.text) ?? [];
          if (!lines.includes(tx(lang, s.text))) say(`power source ${s.id} lacks its text`);
          for (const line of [...s.pros, ...s.cons, ...s.unknowns]) {
            if (!lines.some((l) => l.endsWith(`: ${tx(lang, line)}`))) say(`power source ${s.id} lacks a line`);
          }
          if (lines.length !== 1 + (s.volts || s.amps ? 1 : 0) + s.pros.length + s.cons.length + s.unknowns.length) say(`power source ${s.id} holds a line the data does not`);
        });
      }
      const feeds = [...new Set(setup.power.map((e) => e.source.feeds))];
      if (blocks(doc, 'power').filter((b) => b.kind === 'heading' && b.level === 3).length !== feeds.length) say('the headings of the power sources differ from the setup');
      for (const r of objects) if (!feeds.some((f) => f === r.part.id)) say(`test object ${r.part.id} has no power source`);
      // A servo on a supply pin of the bench: the warning is in the checks of the document.
      const fed = setup.wires.some((w) => [59, 60, 61, 62].includes(w.n));
      const warned = (lists(doc, 'order')[1]?.items ?? []).some((i) => i.runs.some((r) => r.text === tx(lang, CATALOGUE.checks.find((c) => c.id === 'servo-bench-supply')!.text)));
      if (fed !== warned) say('the warning of the servo on the logic supply does not follow the wires');

      // The state of the project stands once, on the first page; the footer of every page does not repeat it.
      if (strings(doc).filter((s) => s === t(lang, 'devState')).length !== 1) say('the state of the project is not stated once');
      if (!first.some((b) => b.kind === 'para' && b.runs[0]?.text === t(lang, 'devState'))) say('the state of the project is not on the first page');
      if (doc.footer.includes(t(lang, 'devState'))) say('the footer repeats the state of the project');

      const parts = lists(doc, 'parts')[0];
      if (!parts || parts.items.length !== bench.length) say('the parts list does not hold every part');
      else {
        bench.forEach((r, i) => {
          const item = parts.items[i];
          if (!item?.runs[0]?.text.startsWith(tx(lang, r.part.name))) say(`part ${r.part.id} is out of place`);
          // A part carries a mark only for a reason: not in a release, or modelled.
          const marks = [...(r.part.release !== 'released' ? [t(lang, 'nir')] : []), ...(r.part.modelled ? [t(lang, 'modelled')] : [])];
          if (JSON.stringify(item?.tags ?? []) !== JSON.stringify(marks)) say(`part ${r.part.id} carries the marks ${JSON.stringify(item?.tags)}`);
        });
      }

      // One list per group with a member: the functions that need no part, the
      // functions the parts enable, the functions that are not enabled. Each
      // function stands in one list, once, with its mark.
      const fn = lists(doc, 'functions');
      const groups = [
        setup.functions.filter((f) => f.enabled && alwaysOn(CATALOGUE, f.fn)),
        setup.functions.filter((f) => f.enabled && !alwaysOn(CATALOGUE, f.fn)),
        setup.functions.filter((f) => !f.enabled),
      ];
      const filled = groups.filter((g) => g.length > 0);
      if (fn.length !== filled.length) say(`${fn.length} lists of functions for ${filled.length} groups`);
      else {
        filled.forEach((group, g) => {
          const items = fn[g]?.items ?? [];
          if (items.map((i) => i.runs[0]?.text).join('|') !== group.map((f) => tx(lang, f.fn.name)).join('|')) say(`function list ${g + 1} differs from the setup`);
          group.forEach((f, i) => {
            if ((items[i]?.tags.length ?? 0) > 0) say(`function ${f.fn.id} carries a mark`);
            // An enabled function states its purpose under its name, in small grey type.
            const line = items[i]?.lines ?? [];
            if (f.enabled && (line.length !== 1 || !line[0]?.muted || line[0].text !== FUNCTION_PLAIN[f.fn.id]?.purpose[lang])) say(`function ${f.fn.id} does not state its purpose`);
            if (!f.enabled && items[i]?.lines.length === 0) say(`function ${f.fn.id} is not enabled and names nothing that is missing`);
          });
        });
      }
      const fnText = blocks(doc, 'functions').flatMap((b) => (b.kind === 'list' ? b.items.map((i) => i.runs[0]?.text) : []));
      if (fnText.length !== setup.functions.length || new Set(fnText).size !== fnText.length) say('a function is listed twice or not at all');
      // The heading of the functions that need no part is a heading, not an entry.
      if (fnText.includes(tx(lang, CATALOGUE.baseFunction))) say('the heading of the base functions is a list entry');
      const heads = blocks(doc, 'functions').filter((b) => b.kind === 'heading').map((b) => (b.kind === 'heading' ? b.text : ''));
      if (heads.includes(tx(lang, CATALOGUE.baseFunction)) !== ((groups[0]?.length ?? 0) > 0)) say('the heading of the base functions does not follow the data');
      if (heads.includes(t(lang, 'withParts')) !== ((groups[1]?.length ?? 0) > 0)) say('the heading of the functions with parts does not follow the data');

      const wiring = blocks(doc, 'wiring');
      const kinds = wiring.map((b) => b.kind).join();
      if (kinds !== (setup.wires.length > 0 ? 'heading,legend,drawing,para,table' : 'heading,legend,drawing,para,para')) say(`wiring blocks ${kinds}`);
      const table = wiring.find((b) => b.kind === 'table');
      if (table?.kind === 'table') {
        const numbers = [...setup.wires].map((w) => w.n).sort((a, b) => a - b);
        if (table.rows.map((r) => r.n).join() !== numbers.join()) say('the table rows differ from the wires');
        if (new Set(numbers).size !== numbers.length) say('a wire number repeats');
        if (table.head.length !== 6) say('the table head has not 6 columns');
        for (const row of table.rows) {
          if (row.from === '' || row.to === '' || row.net === '' || row.line !== LINE_WORDS[row.cls][lang === 'de' ? 1 : 0]) say(`row ${row.n} lacks a cell`);
        }
      }

      const order = lists(doc, 'order');
      const staged = new Set<number>();
      for (const item of order[0]?.items ?? []) {
        for (const line of item.lines) {
          if (line.text.startsWith(t(lang, 'wiresN'))) line.text.slice(t(lang, 'wiresN').length).split(', ').forEach((n) => staged.add(Number(n)));
        }
      }
      if (staged.size !== setup.wires.length || setup.wires.some((w) => !staged.has(w.n))) say('the stages do not hold every wire once');
      if (setup.checks.length > 0 && order[1]?.items.length !== setup.checks.length) say('the checks differ');

      if (doc.fileName !== fileName(view) || !/^rcbench-setup-[0-9a-f]{8}-(en|de)\.pdf$/.test(doc.fileName)) say(`file name ${doc.fileName}`);
      for (const s of strings(doc)) texts.add(s);
    }
  }
  assert.deepEqual(findings.slice(0, 10), []);
  // Every character of every document has a glyph in both font files.
  const all = [...texts].join('');
  assert.deepEqual(missing(glyphs.regular, all), []);
  assert.deepEqual(missing(glyphs.bold, all), []);
});

test('the fonts hold the unit signs and symbols of the catalogue texts', () => {
  const signs = 'ÄÖÜäöüßΩµ°−±→←↔×·≤≥≈–—„“”‚‘’…€²';
  assert.deepEqual(missing(fonts().regular.font, signs), []);
  assert.deepEqual(missing(fonts().bold.font, signs), []);
});

test('the drawing of the model is the drawing module output', () => {
  const marker = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10"><rect width="10" height="10"/></svg>';
  const view = viewOf(LARGEST.selection, LARGEST.setup, 'en');
  const swapped = documentModel(view, urlOf(view), NOW, () => marker);
  assert.equal(one(swapped, 'wiring', 'drawing').svg, marker);
  assert.ok(one(model('en'), 'wiring', 'drawing').svg.includes('class="drawing"'));
});

test('the legend names every signal class with a colour and a pattern in words', () => {
  for (const lang of LANGS) {
    const legend = one(model(lang), 'wiring', 'legend');
    assert.deepEqual(legend.entries.map((e) => e.cls), LEGEND.map((l) => l[0]));
    for (const e of legend.entries) {
      assert.ok(e.label.length > 0);
      assert.ok(e.line.includes(','), `${e.cls}: ${e.line}`);
    }
  }
  const words = Object.values(LINE_WORDS);
  assert.equal(new Set(words.map((w) => w[0])).size, words.length, 'two signal classes share their English words');
  assert.equal(new Set(words.map((w) => w[1])).size, words.length, 'two signal classes share their German words');
});

test('the empty selection gives a full document', () => {
  const setup = resolve(CATALOGUE, EMPTY);
  for (const lang of LANGS) {
    const view = viewOf(EMPTY, setup, lang);
    const doc = documentModel(view, urlOf(view), NOW);
    assert.equal(one(doc, 'safety', 'safety').notes.length, CATALOGUE.safety.length);
    // The functions that need no part are enabled, each with its mark; every
    // other function is listed as not enabled. No other list of functions.
    const base = CATALOGUE.functions.filter((f) => alwaysOn(CATALOGUE, f));
    const rest = CATALOGUE.functions.filter((f) => !alwaysOn(CATALOGUE, f));
    assert.ok(base.length > 0 && rest.length > 0);
    const fn = lists(doc, 'functions');
    assert.equal(fn.length, 2);
    assert.deepEqual(fn[0]?.items.map((i) => i.runs[0]?.text), base.map((f) => tx(lang, f.name)));
    assert.deepEqual(
      fn[0]?.items.map((i) => i.tags),
      base.map(() => []),
    );
    assert.deepEqual(fn[1]?.items.map((i) => i.runs[0]?.text), rest.map((f) => tx(lang, f.name)));
    const heads = blocks(doc, 'functions').filter((b) => b.kind === 'heading').map((b) => (b.kind === 'heading' ? b.text : ''));
    assert.deepEqual(heads, [t(lang, 'does'), tx(lang, CATALOGUE.baseFunction), PDF_STRINGS.notEnabled[lang === 'de' ? 1 : 0]]);
    // The checks of the setup are in the document.
    const checks = lists(doc, 'order')[1]?.items.map((i) => i.runs[1]?.text) ?? [];
    for (const c of setup.checks) assert.ok(checks.includes(tx(lang, c.text)), c.id);
    assert.ok(setup.checks.length > 0);
    assert.equal(lists(doc, 'parts')[0]?.items.length, setup.parts.length);
    // No test object: the section says so, and the power sources are those of the logic.
    assert.equal(lists(doc, 'tested').length, 0);
    assert.ok(strings(doc).includes(t(lang, 'testedNone')));
    assert.deepEqual(setup.power.map((e) => e.source.feeds), ['logic']);
    assert.equal(lists(doc, 'power').flatMap((l) => l.items).length, 1);
  }
});

test('a setup without a part, a wire or a check says so and invents nothing', () => {
  const bare = { ...LARGEST.setup, parts: [], wires: [], checks: [] };
  for (const lang of LANGS) {
    const view = viewOf(LARGEST.selection, bare, lang);
    const doc = documentModel(view, urlOf(view), NOW);
    const texts = strings(doc);
    assert.ok(texts.includes(PDF_STRINGS.noParts[lang === 'de' ? 1 : 0]));
    assert.ok(texts.includes(PDF_STRINGS.noChecks[lang === 'de' ? 1 : 0]));
    assert.ok(texts.includes(t(lang, 'noWires')));
    assert.equal(blocks(doc, 'wiring').some((b) => b.kind === 'table'), false);
    assert.equal(lists(doc, 'parts').length, 0);
  }
});

test('the functions section follows the functions of the setup at its limits', () => {
  const key = (lang: Lang, k: keyof typeof PDF_STRINGS): string => PDF_STRINGS[k][lang === 'de' ? 1 : 0];
  const all = LARGEST.setup.functions;
  const base = all.filter((f) => alwaysOn(CATALOGUE, f.fn));
  const rest = all.filter((f) => !alwaysOn(CATALOGUE, f.fn));
  assert.ok(base.length > 0 && rest.length > 0);
  const on = (f: (typeof all)[number]) => ({ ...f, enabled: true, missing: [] });
  for (const lang of LANGS) {
    const heads = (functions: typeof all): string[] => {
      const view = viewOf(LARGEST.selection, { ...LARGEST.setup, functions }, lang);
      const doc = documentModel(view, urlOf(view), NOW);
      assert.equal(lists(doc, 'functions').reduce((n, l) => n + l.items.length, 0), functions.length);
      return blocks(doc, 'functions').map((b) => (b.kind === 'heading' ? b.text : b.kind === 'para' ? b.runs[0]?.text ?? '' : b.kind));
    };
    const does = t(lang, 'does');
    const baseHead = tx(lang, CATALOGUE.baseFunction);
    // No function at all: one sentence, no list, no second heading.
    assert.deepEqual(heads([]), [does, key(lang, 'noneEnabled')]);
    // Every function enabled: both groups, then the sentence in place of the list.
    assert.deepEqual(heads(all.map(on)), [does, baseHead, 'list', t(lang, 'withParts'), 'list', key(lang, 'notEnabled'), key(lang, 'allEnabled')]);
    // Only functions that need a part, all enabled: no heading for the other group.
    assert.deepEqual(heads(rest.map(on)), [does, t(lang, 'withParts'), 'list', key(lang, 'notEnabled'), key(lang, 'allEnabled')]);
    // Only functions that need a part, none enabled.
    assert.deepEqual(heads(rest.map((f) => ({ ...f, enabled: false }))), [does, key(lang, 'noneEnabled'), key(lang, 'notEnabled'), 'list']);
    // 1 function that needs no part and nothing else.
    assert.deepEqual(heads(base.slice(0, 1)), [does, baseHead, 'list', key(lang, 'notEnabled'), key(lang, 'allEnabled')]);
  }
});

test('a part that is in no release carries the mark of the page', () => {
  const sample = LARGEST;
  const target = sample.setup.parts[2]?.part.id as string;
  const catalogue: Catalogue = { ...CATALOGUE, parts: CATALOGUE.parts.map((part) => (part.id === target ? { ...part, release: 'main' } : part)) };
  const setup = resolve(catalogue, sample.selection);
  for (const lang of LANGS) {
    const view = viewOf(sample.selection, setup, lang, catalogue);
    const items = lists(documentModel(view, urlOf(view), NOW), 'parts')[0]?.items ?? [];
    const marked = items.filter((item) => item.tags.includes(STRINGS.nir[lang === 'de' ? 1 : 0]));
    assert.equal(marked.length, 1);
    assert.equal(items.indexOf(marked[0] as (typeof items)[number]), setup.parts.findIndex((r) => r.part.id === target));
    // The released catalogue marks no part.
    assert.equal(lists(model(lang), 'parts')[0]?.items.some((item) => item.tags.includes(STRINGS.nir[lang === 'de' ? 1 : 0])), false);
  }
});

test('the DC supply of the Osoyoo breakout board carries the mark of a modelled part, no other part does', () => {
  const strip: Selection = { ...EMPTY, functions: ['servo'], options: { ...EMPTY.options, servoPower: 'bench', connection: 'osoyoo' } };
  const pin: Selection = { ...strip, options: { ...strip.options, connection: 'pads' } };
  for (const lang of LANGS) {
    const mark = lang === 'en' ? 'Modelled part: no product chosen' : 'Modelliertes Teil: kein Produkt gewählt';
    assert.equal(t(lang, 'modelled'), mark);
    const marked = (selection: Selection): string[] => {
      const setup = resolve(CATALOGUE, selection);
      const view = viewOf(selection, setup, lang);
      const items = lists(documentModel(view, urlOf(view), NOW), 'parts')[0]?.items ?? [];
      return items.filter((item) => item.tags.includes(mark)).map((item) => item.runs.map((r) => r.text).join(''));
    };
    const name = CATALOGUE.parts.find((p) => p.id === 'dcsup')!.name[lang];
    const got = marked(strip);
    assert.equal(got.length, 1, JSON.stringify(got));
    assert.ok(got[0]!.includes(name), got[0]);
    assert.deepEqual(marked(pin), []);
  }
});

test('the section of what the page does not plan repeats the catalogue list and goes when the list is empty', () => {
  for (const lang of LANGS) {
    const items = lists(model(lang), 'other')[0]?.items ?? [];
    assert.deepEqual(items.map((i) => i.runs[0]?.text), CATALOGUE.notOnPage.map((n) => tx(lang, n.text)));
    const none = model(lang, LARGEST, { ...CATALOGUE, notOnPage: [] });
    assert.deepEqual(none.sections.map((s) => s.id), SECTION_ORDER.filter((id) => id !== 'other'));
  }
});

test('the file name follows the selection and the language', () => {
  const en = viewOf(LARGEST.selection, LARGEST.setup, 'en');
  const de = viewOf(LARGEST.selection, LARGEST.setup, 'de');
  const hash = (name: string): string => name.slice('rcbench-setup-'.length, 'rcbench-setup-'.length + 8);
  assert.equal(hash(fileName(en)), hash(fileName(de)));
  assert.ok(fileName(en).endsWith('-en.pdf'));
  assert.ok(fileName(de).endsWith('-de.pdf'));
  assert.notEqual(hash(fileName(en)), hash(fileName(viewOf(SMALLEST.selection, SMALLEST.setup, 'en'))));
  assert.equal(shortHash(''), '811c9dc5');
  assert.equal(shortHash('a'), 'e40c292c');
});

test('the date is the local calendar date, padded', () => {
  assert.equal(isoDate(new Date(2026, 0, 5, 23, 59)), '2026-01-05');
  assert.equal(isoDate(new Date(2026, 11, 31, 0, 0)), '2026-12-31');
  assert.equal(isoDate(new Date(987, 5, 1)), '0987-06-01');
});

test('bold runs follow the tags of a safety text', () => {
  assert.deepEqual(boldRuns('a <b>b</b> c'), [{ text: 'a ' }, { text: 'b', bold: true }, { text: ' c' }]);
  assert.deepEqual(boldRuns('<b>x</b>'), [{ text: 'x', bold: true }]);
  assert.deepEqual(boldRuns(''), []);
  assert.deepEqual(boldRuns('1 < 2'), [{ text: '1 < 2' }]);
});

test('the strings of the export hold the writing rules', () => {
  const banned = /!|\b(powerful|seamless|robust|blazing|comprehensive|simply|just|easy|nahtlos|mächtig)\b/i;
  const holes = (s: string): string[] => (s.match(/\{[a-z]+\}/g) ?? []).sort();
  for (const [key, pair] of [...Object.entries(PDF_STRINGS), ...Object.entries(LINE_WORDS)]) {
    assert.equal(pair.length, 2, key);
    for (const s of pair) {
      assert.ok(s.trim().length > 0, key);
      assert.ok(!banned.test(s), `${key}: ${s}`);
    }
    assert.deepEqual(holes(pair[1]), holes(pair[0]), key);
  }
});

for (const lang of LANGS) {
  test(`${lang}: the PDF lists the rows with a "have it" tick under "You have", not among the rows to buy`, () => {
    const base = viewOf(SMALLEST.selection, SMALLEST.setup, lang);
    const view = { ...base, have: ['wire.dmm'] };
    const doc = documentModel(view, urlOf(view), NOW);
    const before = documentModel(base, urlOf(base), NOW);
    const text = (b: Extract<Block, { kind: 'list' }>): string[] => b.items.map((i) => i.runs.map((r) => r.text).join(''));
    const [buy, have] = lists(doc, 'buy');
    assert.ok(buy && have);
    assert.deepEqual(text(have), [lang === 'de' ? '1 × Digitalmultimeter' : '1 × Digital multimeter']);
    assert.ok(!text(buy).some((x) => /multimeter/i.test(x)));
    assert.equal(buy.items.length, (lists(before, 'buy')[0]?.items.length ?? 0) - 1);
    assert.ok(blocks(doc, 'buy').some((b) => b.kind === 'heading' && JSON.stringify(b).includes(t(lang, 'have'))));
    assert.ok(!blocks(before, 'buy').some((b) => b.kind === 'heading' && JSON.stringify(b).includes(t(lang, 'have'))));
    // The file name names the ticks.
    assert.notEqual(fileName(view), fileName(base));
  });
}
