// The help bubble of each tick in the chooser: one per function with a tick
// and per part under "Parts you own", in both languages, none for anything
// else; the line "You need" of a row and the needs of a part restate the resolver.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import type { Catalogue, Lang, Options, Selection } from '../contract.ts';
import { CATALOGUE, DEFAULT_OPTIONS, FUNCTION_PLAIN, PART_PLAIN, alwaysOn, resolve } from '../src/core.ts';
import { FUNCTION_HELP } from '../core/help_data.ts';
import { t } from '../src/i18n.ts';
import { optionsOf } from '../src/names.ts';
import { ORDER, chooser, variantShort } from '../src/view/chooser.ts';
import type { View } from '../src/view/chooser.ts';
import { dataLine, fillData, loadData } from '../src/view/data.ts';
import { functionHelp, helpId, needLine, partHelp } from '../src/view/help.ts';

const LANGS: Lang[] = ['en', 'de'];
const TICKED = CATALOGUE.functions.filter((f) => !alwaysOn(CATALOGUE, f)).map((f) => f.id);
const ON_BASE = CATALOGUE.functions.filter((f) => alwaysOn(CATALOGUE, f)).map((f) => f.id);
const OWNABLE = CATALOGUE.parts.filter((p) => p.selectable).map((p) => p.id);

function view(part: Partial<Selection>, lang: Lang = 'en', catalogue: Catalogue = CATALOGUE): View {
  const selection: Selection = { functions: [], owned: [], options: { ...DEFAULT_OPTIONS }, ...part };
  const setup = resolve(catalogue, selection);
  return { lang, catalogue, setup, options: optionsOf(setup), selection };
}

/** A part as the line "You need" names it. */
const words = (id: string, lang: Lang = 'en'): string => PART_PLAIN[id]![lang];
const text = (html: string): string => html.replace(/<[^>]+>/g, ' ').replace(/&quot;/g, '"').replace(/&#39;/g, "'")
  .replace(/&amp;/g, '&').replace(/\s+/g, ' ').trim();

/** The text of the bubble `id` in chooser markup, or null without one. */
function bubbleText(html: string, id: string): string | null {
  const start = html.indexOf(`<div class="bubble" id="${id}"`);
  if (start < 0) return null;
  return text(html.slice(start, html.indexOf('</div>', start)));
}

/** The parts a selection adds to the base setup, straight from the resolver: bench parts and test objects. */
function added(selection: Pick<Selection, 'functions' | 'owned'>, options: Options, self: string | null = null) {
  const base = new Set(resolve(CATALOGUE, { functions: [], owned: [], options }).parts.map((r) => r.part.id));
  const parts = resolve(CATALOGUE, { ...selection, options }).parts.filter((r) => !base.has(r.part.id) && r.part.id !== self);
  return {
    bench: parts.filter((r) => r.part.testObject !== true).map((r) => r.part.id),
    objects: parts.filter((r) => r.part.testObject === true).map((r) => r.part.id),
  };
}

test('a row and a bubble hold an empty line for the technical data until it is loaded, and say so when it does not load', async () => {
  const lines = (lang: Lang): string[] => [...chooser(view({}, lang), true).matchAll(/<p class="data" data-d="([^"]+)">([^<]*)<\/p>/g)].map((m) => m[2]!);
  const warn = console.warn;
  console.warn = () => {};
  try {
    for (const lang of LANGS) assert.deepEqual(lines(lang), CATALOGUE.functions.map(() => ''), lang);
    const broken = (): Promise<never> => Promise.reject(new Error('offline'));
    assert.equal(await loadData(broken), false);
    for (const lang of LANGS) assert.deepEqual([...new Set(lines(lang))], [t(lang, 'hData') + t(lang, 'hDataFail')], lang);
    // A table without the function gives no line. The page writes the lines into what it has drawn.
    assert.equal(await loadData(async () => ({ servo: { en: 'a <b>', de: 'b' } })), true);
    assert.equal(dataLine('en', 'esc'), '');
    const drawn = ['servo', 'esc'].map((d) => ({ dataset: { d }, textContent: 'old' }));
    fillData({ querySelectorAll: (selector: string) => (selector === '[data-d]' ? drawn : []) } as unknown as ParentNode, 'en');
    assert.deepEqual(drawn.map((line) => line.textContent), ['Technical data: a <b>', '']);
    // The real data, as the page loads it. A later failure leaves it in place.
    assert.equal(await loadData(), true);
    assert.equal(await loadData(broken), false);
    assert.equal(dataLine('de', 'servo'), t('de', 'hData') + FUNCTION_HELP.servo!.de);
  } finally {
    console.warn = warn;
  }
});

test('every function with a tick and every part under "Parts you own" has a bubble in English and German', () => {
  assert.equal(TICKED.length, 13);
  for (const connection of ['pads', 'osoyoo'] as const) {
    for (const lang of LANGS) {
      const v = view({ options: { ...DEFAULT_OPTIONS, connection } }, lang);
      const html = chooser(v, true);
      for (const id of TICKED) {
        const said = bubbleText(html, helpId('f', id));
        assert.ok(said !== null && said.length > 40, `${lang} ${id}: ${said}`);
        // The plain text beyond the purpose opens the bubble, the technical data closes it. The purpose stands in the row.
        assert.ok(said.startsWith(text(FUNCTION_PLAIN[id]!.more[lang])), `${lang} ${id}`);
        assert.ok(!said.includes(text(FUNCTION_PLAIN[id]!.purpose[lang])), `${lang} ${id}`);
        assert.ok(said.endsWith(text(t(lang, 'hData') + FUNCTION_HELP[id]![lang])), `${lang} ${id}`);
        assert.match(html, new RegExp(`<input aria-describedby="w-${id} ${helpId('f', id)}" type="checkbox" id="f-${id}"`));
      }
      for (const id of OWNABLE) {
        const part = CATALOGUE.parts.find((p) => p.id === id)!;
        const said = bubbleText(html, helpId('p', id));
        assert.ok(said !== null && said.length > 20, `${lang} ${id}: ${said}`);
        // The first line is the role of the data file, not a copy of it.
        assert.ok(part.role !== null, id);
        assert.ok(said.startsWith(text(part.role[lang])), `${lang} ${id}`);
        assert.match(html, new RegExp(`<input aria-describedby="${helpId('p', id)}" type="checkbox" id="p-${id}"`));
      }
      // A function of the base setup opens to the plain text and the technical data below it.
      for (const id of ON_BASE) {
        const start = html.indexOf(`<details data-b="${id}">`);
        assert.ok(start >= 0, id);
        const said = text(html.slice(start, html.indexOf('</details>', start)));
        const name = CATALOGUE.functions.find((f) => f.id === id)!.name[lang];
        assert.equal(said, text(`${name} ${FUNCTION_PLAIN[id]!.purpose[lang]} ${needLine(lang, FUNCTION_PLAIN[id]!.needs?.[lang] ?? '')} ${FUNCTION_PLAIN[id]!.more[lang]} ${t(lang, 'hData')}${FUNCTION_HELP[id]![lang]}`), `${lang} ${id}`);
      }
      // One bubble per tick, no other.
      assert.equal((html.match(/<div class="bubble"/g) ?? []).length, TICKED.length + OWNABLE.length);
      assert.equal((html.match(/<span class="info" aria-hidden="true"><\/span>/g) ?? []).length, TICKED.length + OWNABLE.length);
    }
  }
});

test('the functions of the base setup, the test objects and the parts without a tick have no bubble', () => {
  for (const lang of LANGS) {
    const v = view({ functions: [...TICKED], owned: [...OWNABLE] }, lang);
    const html = chooser(v, true);
    for (const id of ON_BASE) {
      assert.equal(functionHelp(v, id), null, id);
      assert.ok(!html.includes(`id="${helpId('f', id)}"`), id);
    }
    for (const part of CATALOGUE.parts.filter((p) => !p.selectable)) {
      assert.equal(partHelp(v, part.id), null, part.id);
      assert.ok(!html.includes(`id="${helpId('p', part.id)}"`), part.id);
    }
    assert.equal(functionHelp(v, 'nosuch'), null);
    assert.equal(partHelp(v, 'nosuch'), null);
  }
  // A part that leaves "Parts you own" loses its bubble: the T-plug without a tick.
  const withoutTick: Catalogue = { ...CATALOGUE, parts: CATALOGUE.parts.map((p) => (p.id === 'usbtap' ? { ...p, selectable: false } : p)) };
  const v = view({}, 'en', withoutTick);
  assert.equal(partHelp(v, 'usbtap'), null);
  assert.ok(!chooser(v, true).includes(helpId('p', 'usbtap')));
});

test('the needs of a function are the parts the resolver adds to the base setup for it alone', () => {
  const samples: Array<[string, Options]> = [
    ['servotest', DEFAULT_OPTIONS],
    ['angle', DEFAULT_OPTIONS],
    ['escpow', DEFAULT_OPTIONS],
    ['escpow', { ...DEFAULT_OPTIONS, escPower: 'pd' }],
    ['tap', DEFAULT_OPTIONS],
    ['servo', { ...DEFAULT_OPTIONS, servoPower: 'bench' }],
    ['logs', DEFAULT_OPTIONS],
  ];
  for (const [id, options] of samples) {
    for (const lang of LANGS) {
      const help = functionHelp(view({ options }, lang), id)!;
      const { bench, objects } = added({ functions: [id], owned: [] }, options);
      // Every part in catalogue order, each in its plain words, with its condition in the brackets where a rule adds it.
      const all = CATALOGUE.parts.map((p) => p.id).filter((p) => bench.includes(p) || objects.includes(p));
      const plain = help.need!.replace(new RegExp(`; ${t(lang, 'hWithout', { x: '[^)]*' })}`, 'g'), '');
      assert.equal(plain, `${t(lang, 'need')}${all.map((p) => words(p, lang)).join(', ')}.`, `${id} ${lang}`);
      assert.deepEqual(help.needs, []);
    }
  }
  // The words, once in full.
  const en = (id: string, options: Options = DEFAULT_OPTIONS): string => functionHelp(view({ options }), id)!.need!;
  assert.equal(en('servotest'), 'You need: your servo, PD mini (the power supply), PD charger (USB-C, 20V is best), T-plug (between charger and PD mini).');
  assert.equal(en('servo'), 'You need: your servo, servo supply (to suit the servo, a 2S LiPo battery for example; not needed with the PD mini).');
  assert.equal(en('servo', { ...DEFAULT_OPTIONS, servoPower: 'bench' }), 'You need: your servo.');
  assert.equal(en('logs'), 'You need: microSD card (goes into the panel).');
  assert.equal(functionHelp(view({}, 'de'), 'escpow')!.need, 'Du brauchst: deinen Motorregler (ESC) mit Motor, ESC-Akku (für den Motorregler), 2 Widerstände mit 2,2kΩ (für die Messplatinen; nicht nötig mit Erweiterungsplatine INA3221), Erweiterungsplatine INA228 (misst Spannung und Strom am Motorregler).');
  // A row that needs nothing beyond the base setup says so.
  assert.equal(needLine('en', ''), 'You need: nothing else.');
  assert.equal(needLine('de', ''), 'Du brauchst: nichts weiter.');
});

test('every row shows its purpose and what it needs outside the bubble, and the page starts with the simple functions', () => {
  for (const lang of LANGS) {
    const v = view({}, lang);
    const html = chooser(v, false);
    for (const id of TICKED) {
      const at = html.indexOf(`id="f-${id}"`);
      const label = text(html.slice(at, html.indexOf('</label>', at)).replace(/^[^>]*>/, ''));
      const name = CATALOGUE.functions.find((f) => f.id === id)!.name[lang];
      assert.equal(label, text(`${name} ${FUNCTION_PLAIN[id]!.purpose[lang]} ${functionHelp(v, id)!.need}`), `${lang} ${id}`);
      assert.match(html, new RegExp(`id="f-${id}"[^>]* aria-labelledby="n-${id}"`));
    }
    const heads = [...html.matchAll(/<h3 id="(h-[a-z]+)">([^<]+)</g)].map((m) => [m[1], m[2]]);
    assert.deepEqual(heads, [['h-start', t(lang, 'secStart')], ['h-extras', t(lang, 'secExtra')], ['h-always', t(lang, 'secAlways')]]);
    const between = (from: string, to: string): string[] =>
      [...html.slice(html.indexOf(`id="${from}"`), html.indexOf(to)).matchAll(/ data-[fb]="([^"]+)"/g)].map((m) => m[1]!);
    assert.deepEqual(between('h-start', 'id="h-extras"'), ['servo', 'esc', 'servoprog']);
    assert.deepEqual(between('h-extras', 'id="h-always"'), ['supply', 'servotest', 'stick', 'servocur', 'angle', 'anglenode', 'escpow', 'logs', 'estop', 'tap']);
    assert.deepEqual(between('h-always', 'id="v-connection"'), ORDER.filter((id) => ON_BASE.includes(id)));
  }
  // The order names each function once, every function of the base setup among them, and no other id.
  assert.equal(new Set(ORDER).size, ORDER.length);
  assert.ok(ORDER.every((id) => CATALOGUE.functions.some((f) => f.id === id)));
  assert.ok(ON_BASE.every((id) => ORDER.includes(id)));
});

test('a part without plain words falls back to its short name, and a catalogue without functions has no heading', () => {
  const sd = { ...CATALOGUE.parts.find((p) => p.id === 'sd')!, id: 'sd2', selectable: true };
  const logs = CATALOGUE.functions.find((f) => f.id === 'logs')!;
  const c: Catalogue = { ...CATALOGUE, parts: [...CATALOGUE.parts, sd], functions: [{ ...logs, needs: ['sd2'] }] };
  assert.equal(functionHelp(view({}, 'en', c), 'logs')!.need, 'You need: microSD card.');
  const html = chooser(view({}, 'en', c), false);
  assert.ok(html.includes('id="h-extras"') && !html.includes('id="h-start"') && !html.includes('id="h-always"'));
  assert.ok(!chooser(view({}, 'en', { ...CATALOGUE, functions: [] }), false).includes('<h3 id='));
});

test('a function that sets a variant names it', () => {
  for (const lang of LANGS) {
    for (const fn of CATALOGUE.functions.filter((f) => TICKED.includes(f.id))) {
      const help = functionHelp(view({}, lang), fn.id)!;
      const forced = Object.entries(fn.forces ?? {}).map(([key, value]) => variantShort(lang, key as keyof Options, value as string));
      const line = help.needs.filter((x) => x.startsWith(t(lang, 'hVar', { x: '' }).slice(0, -1)));
      assert.deepEqual(line, forced.length > 0 ? [t(lang, 'hVar', { x: forced.join(', ') })] : [], fn.id);
    }
  }
  assert.ok(functionHelp(view({}), 'stick')!.needs.includes('Variant: ESC power B.'));
  assert.ok(functionHelp(view({}), 'servoprog')!.needs.includes('Variant: Servo signal on the programming port, GPIO 13.'));
  assert.ok(functionHelp(view({}, 'de'), 'stick')!.needs.includes('Variante: ESC-Versorgung B.'));
});

test('the needs of a part are the parts it brings and the wires of its supply in the variant of the page', () => {
  for (const lang of LANGS) {
    for (const id of OWNABLE) {
      const help = partHelp(view({}, lang), id)!;
      const { bench } = added({ functions: [], owned: [id] }, DEFAULT_OPTIONS, id);
      if (bench.length === 0) assert.equal(help.needs[0], t(lang, 'hNone'), id);
      else assert.ok(help.needs[0]!.startsWith(t(lang, 'gNeeds')), id);
    }
  }
  const needs = (id: string, options: Options = DEFAULT_OPTIONS, lang: Lang = 'en'): string[] => partHelp(view({ options }, lang), id)!.needs;
  // The power input of the PD mini is a supply wire too: the USB-C cable from the T-plug.
  assert.deepEqual(needs('pdmini'), [
    'Needs: PD charger (USB-C, 20V is best), T-plug (between charger and PD mini).',
    'PD in: T-plug OUT, USB-C socket. USB-C cable, plugged into the socket OUT and into the USB-C socket of the PD mini. The current rating the cable needs is not stated. Output of the PD mini is at least 0.7V below the input voltage.',
  ]);
  assert.match(needs('pdmini', DEFAULT_OPTIONS, 'de')[1]!, /^PD-Eingang: T-Stecker OUT, USB-C-Buchse\. USB-C-Kabel, /);
  assert.deepEqual(needs('sd'), ['Needs no further part of RCbench.']);
  assert.deepEqual(needs('ina3221'), ['Needs no further part of RCbench.', 'Supply, 3.3V: IOmcu 3V3 (pad 36).']);
  // The INA228 board decides the supply: 5V from VBUS for the MATEK board, 3.3V for the XT90 board.
  assert.equal(needs('ina228')[1], 'Supply, 5V: IOmcu VBUS (pad 40). The MATEK board needs 4 to 9V.');
  assert.match(needs('ina228', { ...DEFAULT_OPTIONS, ina228Board: 'xt90' })[1]!, /^Supply, 3\.3V: IOmcu 3V3 \(pad 36\)\. /);
  assert.match(needs('ina228', { ...DEFAULT_OPTIONS, ina228Board: 'xt90' }, 'de')[1]!, /^Versorgung, 3,3V: IOmcu 3V3 \(Pad 36\)\. /);
  // On the Osoyoo breakout board the supply is a terminal.
  assert.equal(needs('ina3221', { ...DEFAULT_OPTIONS, connection: 'osoyoo' })[1], 'Supply, 3.3V: terminal 3V3.');
});

test('a part names every wire of its supply, logic and power, that ends on it, in every variant', () => {
  // Each wire of class logic or power that ends on the part in the setup with it alone is one line of its
  // bubble, after the lines of the needs; no other wire is. The PD mini is the one part with a power input.
  const variants: Partial<Options>[] = [{}, { connection: 'osoyoo' }, { ina228Board: 'xt90' }, { escPower: 'pd' }, { servoPower: 'bench' }];
  const withPower = new Set<string>();
  for (const lang of LANGS) {
    for (const v of variants) {
      const options = { ...DEFAULT_OPTIONS, ...v };
      for (const id of OWNABLE) {
        const help = partHelp(view({ options }, lang), id);
        if (!help) continue;
        const setup = resolve(CATALOGUE, { functions: [], owned: [id], options });
        const supply = setup.wires.filter((w) => (w.cls === 'logic' || w.cls === 'power') && w.b !== null && w.b.split('.')[0] === id);
        if (supply.some((w) => w.cls === 'power')) withPower.add(id);
        const lines = help.needs.slice(help.needs.length - supply.length);
        assert.equal(lines.length, supply.length, `${lang} ${id}`);
        supply.forEach((w, i) => {
          assert.ok(w.note === null || lines[i]!.endsWith(` ${w.note[lang]}`), `${lang} ${id} wire ${w.n}: ${lines[i]}`);
        });
        const before = help.needs.slice(0, help.needs.length - supply.length);
        assert.ok(before.length >= 1 && before.every((l) => !l.includes(': ') || /^(?:Needs|Braucht): /.test(l)), `${lang} ${id}: ${help.needs.join(' | ')}`);
      }
    }
  }
  assert.deepEqual([...withPower], ['pdmini']);
});

test('the bubble follows the variants of the page, after the variants a function sets', () => {
  // "Run a speed controller and motor" with the tick of the ESC stick menu: the ESC takes the PD mini, no battery.
  const v = view({ functions: ['esc', 'stick'] });
  assert.equal(v.options.escPower, 'pd');
  assert.equal(functionHelp(v, 'esc')!.need, `You need: ${['esc', 'pdmini', 'charger', 'usbtap'].map((id) => words(id)).join(', ')}.`);
  assert.equal(functionHelp(view({ functions: ['esc'] }), 'esc')!.need, `You need: ${words('esc')}, ${words('batt')}.`);
});
