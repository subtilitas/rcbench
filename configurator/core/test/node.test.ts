// The power node and the angle node: the INA228 source, the 4 boards of the
// power node, the 2 boards of the angle node, their wires, checks and rows.

import assert from 'node:assert/strict';
import { test } from 'node:test';

import type { Options, Selection, Setup } from '../../contract.ts';
import { buyRows } from '../buy.ts';
import { CATALOGUE, DEFAULT_OPTIONS, resolve } from '../index.ts';
import { groups, removalEffect } from '../groups.ts';
import { FUNCTION_HELP } from '../help_data.ts';

const BOARDS = ['c6zero', 'es3c28p', 'ws185', 'ws169'] as const;

function select(functions: string[] = [], owned: string[] = [], options: Partial<Options> = {}): Selection {
  return { functions, owned, options: { ...DEFAULT_OPTIONS, ...options } };
}
const ids = (setup: Setup): string[] => setup.parts.map((p) => p.part.id);
const wires = (setup: Setup): number[] => setup.wires.map((w) => w.n);
const checks = (setup: Setup): string[] => setup.checks.map((c) => c.id);
const option = (setup: Setup, key: string) => setup.options.find((o) => o.key === key)!;

/** The wires of the INA228 to the IOmcu: 41 to 44 and 55. */
const IOMCU_WIRES = [41, 42, 43, 44, 55];

test('INA228 source WIRED is the setup without a node: wires 41 to 44, the pull-ups, no node part', () => {
  const setup = resolve(CATALOGUE, select(['escpow']));
  assert.ok(!ids(setup).includes('pnode'));
  assert.deepEqual(wires(setup).filter((n) => n >= 41 && n <= 44), [41, 42, 43, 44]);
  assert.ok(ids(setup).includes('pull'));
  assert.ok(checks(setup).includes('matek-pullup'));
  assert.ok(wires(setup).every((n) => n < 67));
  assert.equal(option(setup, 'inaSource').visible, true);
  assert.equal(option(setup, 'pnodeBoard').visible, false);
});

test('INA228 source NODE adds the power node by a rule and takes the INA228 wires off the IOmcu', () => {
  const setup = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node' }));
  const node = setup.parts.find((p) => p.part.id === 'pnode')!;
  assert.deepEqual(node.addedBy.map((r) => r.kind === 'rule' ? r.id : r.kind), ['ina-node']);
  assert.equal(node.part.selectable, false);
  assert.ok(ids(setup).includes('ina228'));
  // The INA228 keeps its place in the ESC path: wires 45 and 47.
  assert.ok([45, 47].every((n) => wires(setup).includes(n)));
  for (const n of IOMCU_WIRES) assert.ok(!wires(setup).includes(n), `wire ${n}`);
  // The pull-ups of the bus sit on the node, not on the IOmcu.
  assert.ok(!ids(setup).includes('pull'));
  assert.ok(!checks(setup).includes('matek-pullup'));
  for (const id of ['node-measure', 'node-bind', 'node-matek-shunt', 'node-matek-rail']) assert.ok(checks(setup).includes(id), id);
  assert.equal(option(setup, 'pnodeBoard').visible, true);
  // No INA228 in the setup: no node, whatever the source says.
  assert.ok(!ids(resolve(CATALOGUE, select(['servo'], [], { inaSource: 'node' }))).includes('pnode'));
  // The AS5600 still brings its own pull-ups.
  assert.ok(ids(resolve(CATALOGUE, select(['escpow', 'angle'], [], { inaSource: 'node' }))).includes('pull'));
});

test('the wires of each board of the power node, with the MATEK board and with the XT90 module', () => {
  const expected: Record<string, { matek: number[]; xt90: number[] }> = {
    c6zero: { matek: [67, 68, 69, 70], xt90: [67, 68, 69, 71] },
    es3c28p: { matek: [72, 73, 74, 75, 77], xt90: [72, 73, 74, 76, 77] },
    ws185: { matek: [79, 80, 81], xt90: [79, 80, 81, 82] },
    ws169: { matek: [83, 84, 85], xt90: [83, 84, 85, 86] },
  };
  for (const board of BOARDS) {
    for (const ina228Board of ['matek', 'xt90'] as const) {
      const setup = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', pnodeBoard: board, ina228Board }));
      const node = wires(setup).filter((n) => n >= 67);
      assert.deepEqual(node, expected[board]![ina228Board], `${board} ${ina228Board}`);
      for (const w of setup.wires.filter((x) => x.n >= 67)) {
        assert.equal(w.b?.startsWith('ina228.'), true);
        assert.ok(w.a.startsWith('pnode.'));
        assert.ok(w.kind === 'wire' && w.route.kind === 'R');
      }
    }
  }
});

test('a pin of the power node belongs to one board, and every wire ends on a pin of the board of the setup', () => {
  const node = CATALOGUE.parts.find((p) => p.id === 'pnode')!;
  const pinBoard = new Map(node.pins.map((p) => [`pnode.${p.id}`, p.only?.pnodeBoard]));
  for (const board of BOARDS) {
    const setup = resolve(CATALOGUE, select(['escpow', 'esc'], [], { inaSource: 'node', pnodeBoard: board }));
    for (const w of setup.wires.filter((x) => x.a.startsWith('pnode.'))) assert.equal(pinBoard.get(w.a), board, `wire ${w.n}`);
  }
});

test('the display node takes the input of its buck converter from the pack before the shunt', () => {
  const battery = resolve(CATALOGUE, select(['escpow', 'esc'], [], { inaSource: 'node', pnodeBoard: 'es3c28p' }));
  const w77 = battery.wires.find((w) => w.n === 77)!;
  assert.deepEqual([w77.a, w77.b, w77.net, w77.cls], ['pnode.DVIN', 'ina228.BAT', 'batt_pos', 'logic']);
  assert.ok(!wires(battery).includes(78));
  const pd = resolve(CATALOGUE, select(['escpow', 'esc'], [], { inaSource: 'node', pnodeBoard: 'es3c28p', escPower: 'pd' }));
  const w78 = pd.wires.find((w) => w.n === 78)!;
  assert.equal(w78.net, 'pd_out');
  assert.ok(!wires(pd).includes(77));
  // The wire of the pack and the input of the buck are one net at the pin BAT.
  assert.equal(battery.wires.find((w) => w.n === 45)!.net, w77.net);
  // Without an ESC no pack is in the setup and the input has no wire.
  const bare = resolve(CATALOGUE, select([], ['ina228'], { inaSource: 'node', pnodeBoard: 'es3c28p' }));
  assert.ok(!wires(bare).includes(77) && !wires(bare).includes(78));
  assert.ok(checks(bare).includes('node-display-power'));
});

test('the round node and the 1.69 node: no 5V wire for the MATEK board, an unknown instead', () => {
  for (const board of ['ws185', 'ws169'] as const) {
    const matek = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', pnodeBoard: board }));
    assert.ok(matek.unknown.some((u) => u.id === 'node-matek-supply'), board);
    assert.ok(!matek.wires.some((w) => w.b === 'ina228.V5'));
    const xt90 = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', pnodeBoard: board, ina228Board: 'xt90' }));
    assert.ok(!xt90.unknown.some((u) => u.id === 'node-matek-supply'), board);
    assert.ok(xt90.wires.some((w) => w.b === 'ina228.V3' && w.a.startsWith('pnode.')));
    assert.ok(checks(xt90).includes('node-xt90-shunt'));
  }
  for (const board of ['c6zero', 'es3c28p'] as const) {
    const matek = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', pnodeBoard: board }));
    assert.ok(matek.wires.some((w) => w.b === 'ina228.V5' && w.net === 'node_5v'), board);
    assert.ok(!matek.unknown.some((u) => u.id === 'node-matek-supply'));
  }
});

test('each board states its image, its bus and, where the docs do, its ground rule', () => {
  const want: Record<string, string[]> = {
    c6zero: ['node-image-c6zero', 'node-c6zero-bus', 'node-c6zero-power', 'node-ground', 'node-cd42'],
    es3c28p: ['node-image-display', 'node-display-bus', 'node-display-socket', 'node-ground', 'node-display-power'],
    ws185: ['node-image-round', 'node-round-bus', 'node-ground-round'],
    ws169: ['node-image-ws169', 'node-ws169-bus', 'node-ground-round', 'node-role-ws169'],
  };
  for (const board of BOARDS) {
    const got = checks(resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', pnodeBoard: board })));
    for (const id of want[board]!) assert.ok(got.includes(id), `${board} ${id}`);
    // A check of another board is not in the setup.
    const others = Object.entries(want).filter(([b]) => b !== board).flatMap(([, list]) => list).filter((id) => !want[board]!.includes(id));
    for (const id of others) assert.ok(!got.includes(id), `${board} has ${id}`);
  }
  for (const [id, name] of [['node-image-c6zero', 'rcbench-node-pwr'], ['node-image-display', 'rcbench-node-display'],
    ['node-image-round', 'rcbench-node-ws185'], ['node-image-ws169', 'rcbench-node-ws169']] as const) {
    const text = CATALOGUE.checks.find((c) => c.id === id)!.text;
    for (const lang of ['en', 'de'] as const) {
      assert.match(text[lang], new RegExp(`${name}-merged-`));
      assert.match(text[lang], new RegExp(`${name}-0\\.`));
    }
  }
});

test('the XT90 module on a node: the shunt is 500µΩ, the ground point is unknown, the address is the MATEK board', () => {
  const setup = resolve(CATALOGUE, select(['escpow'], [], { inaSource: 'node', ina228Board: 'xt90' }));
  for (const id of ['node-xt90-supply', 'node-xt90-ground']) {
    assert.equal(setup.checks.find((c) => c.id === id)?.kind, 'unknown', id);
  }
  // The checks of the wired module do not apply: its G is not wired to the IOmcu.
  for (const id of ['ina228-xt90', 'ina228-xt90-pd']) assert.ok(!checks(setup).includes(id), id);
  assert.ok(checks(setup).includes('ina228-xt90-pads'));
  const text = CATALOGUE.checks.find((c) => c.id === 'node-xt90-shunt')!.text;
  for (const lang of ['en', 'de'] as const) assert.match(text[lang], /0m50.* 500µΩ/);
  assert.match(text.en, /Choose XT90 in the row Board.*it sets .* to 500µΩ.*a quarter of the real voltage and a load with a minus sign/);
  assert.match(text.de, /Wähle .* in der Zeile Platine XT90.*auf 500µΩ.*ein Viertel der echten Spannung und eine Last mit einem Minus/);
  // No figure for the pack voltage the board takes: none is known.
  assert.match(text.en, /The highest pack voltage it takes is not known/);
  assert.match(text.de, /Die höchste Akkuspannung, die sie verträgt, ist nicht bekannt/);
  assert.match(text.en, /50 to 10,000µΩ/);
  assert.match(text.en, /0x40 to 0x4F/);
});

test('removing the power node switches the source back to WIRED', () => {
  const selection = select(['escpow'], [], { inaSource: 'node', pnodeBoard: 'ws185' });
  const effect = removalEffect(CATALOGUE, selection, 'pnode');
  assert.equal(effect.refused, null);
  assert.deepEqual(effect.options, [{ key: 'inaSource', from: 'node', to: 'wired' }]);
  assert.equal(effect.selection.options.inaSource, 'wired');
  assert.deepEqual(effect.functionsOff, []);
  assert.deepEqual(effect.partsIn, ['pull']);
});

test('the power node has a row to buy for every board, with maker and name from the docs', () => {
  const node = CATALOGUE.parts.find((p) => p.id === 'pnode')!;
  const rows = (board: Options['pnodeBoard']) => buyRows(node, { ...DEFAULT_OPTIONS, pnodeBoard: board });
  assert.deepEqual(rows('c6zero').map((r) => [r.maker, r.order.en]), [
    ['Waveshare', 'ESP32-C6-Zero'], ['GERUI', 'CD42 charge and boost module, "5V 2A Laderegler"'], [null, 'LiPo cell, 1S'],
    [null, 'Resistor 200kΩ'], [null, 'Capacitor 100nF'], [null, 'Resistor 2.2kΩ'],
  ]);
  assert.deepEqual(rows('c6zero').map((r) => r.qty ?? 1), [1, 1, 1, 2, 1, 2]);
  assert.deepEqual(rows('es3c28p').map((r) => [r.maker, r.order.en]), [['LCDWIKI', 'ES3C28P'], [null, '5V buck converter'], [null, 'USB-C pigtail']]);
  assert.deepEqual(rows('ws185').map((r) => [r.maker, r.order.en]), [['Waveshare', 'ESP32-S3-Touch-LCD-1.85'], [null, 'LiPo cell, 1S, type 102540']]);
  assert.deepEqual(rows('ws169').map((r) => [r.maker, r.order.en]), [['Waveshare', 'ESP32-S3-Touch-LCD-1.69'], [null, 'LiPo cell, 1S, type 702030']]);
  assert.match(rows('es3c28p')[0]!.check.en, /Hosyond/);
  assert.ok(rows('ws169')[0]!.page?.startsWith('https://docs.waveshare.com/'));
});

test('the angle node: a function with its own group, a selectable part, no wire to the bench, 2 boards', () => {
  const fn = CATALOGUE.functions.find((f) => f.id === 'anglenode')!;
  assert.deepEqual([fn.group, fn.needs, fn.drives, fn.forces], ['servo', ['anode'], 'servo', undefined]);
  assert.ok(FUNCTION_HELP['anglenode']);
  const group = groups(CATALOGUE).find((g) => g.functions.includes('anglenode'))!;
  assert.deepEqual([group.parts, group.functions, group.variants.map((v) => [v.part, v.option, v.values])],
    [['anode'], ['anglenode'], [['anode', 'anodeBoard', ['ws185a', 'ws169a']]]]);

  const setup = resolve(CATALOGUE, select(['anglenode']));
  assert.deepEqual(ids(setup).filter((id) => ['anode', 'as5600', 'servo'].includes(id)), ['servo', 'anode']);
  assert.equal(setup.functions.find((f) => f.fn.id === 'anglenode')!.enabled, true);
  assert.equal(setup.functions.find((f) => f.fn.id === 'angle')!.enabled, false);
  assert.ok(!setup.wires.some((w) => w.a.startsWith('anode.') || w.b?.startsWith('anode.')));
  assert.ok(!ids(setup).includes('pull'));
  assert.equal(option(setup, 'anodeBoard').visible, true);
  assert.deepEqual(wires(setup), wires(resolve(CATALOGUE, select(['servo']))));
  // The AS5600 function is unchanged.
  assert.deepEqual(wires(resolve(CATALOGUE, select(['angle']))).filter((n) => n >= 33 && n <= 40), [33, 34, 35, 36, 37, 38, 39, 40]);

  const node = CATALOGUE.parts.find((p) => p.id === 'anode')!;
  const rows = (board: Options['anodeBoard']) => buyRows(node, { ...DEFAULT_OPTIONS, anodeBoard: board }).map((r) => r.order.en);
  assert.deepEqual(rows('ws185a'), ['ESP32-S3-Touch-LCD-1.85', 'LiPo cell, 1S, type 102540', 'Case lcd185_case, 3D print', 'Clips lcd185_clip and lcd185_clip_2_5, 3D print', 'Calibration plate lcd185_cal_plate, 3D print']);
  assert.deepEqual(rows('ws169a'), ['ESP32-S3-Touch-LCD-1.69', 'LiPo cell, 1S, type 702030', 'Case lcd169_case_back and lcd169_case_front, 3D print', 'Clips lcd169_clip and lcd169_clip_2_5, 3D print', 'Calibration plate lcd169_cal_plate, 3D print']);
  for (const board of ['ws185a', 'ws169a'] as const) {
    const got = checks(resolve(CATALOGUE, select(['anglenode'], [], { anodeBoard: board })));
    for (const id of ['node-angle-bind', 'node-angle-mount', 'node-angle-calibrate']) assert.ok(got.includes(id), id);
  }
  assert.ok(checks(resolve(CATALOGUE, select(['anglenode'], [], { anodeBoard: 'ws185a' }))).includes('node-angle-role'));
  assert.ok(checks(resolve(CATALOGUE, select(['anglenode'], [], { anodeBoard: 'ws169a' }))).includes('node-angle-ws169'));
  assert.ok(checks(resolve(CATALOGUE, select(['anglenode'], [], { anodeBoard: 'ws169a' }))).includes('node-angle-charger'));
  assert.ok(!checks(resolve(CATALOGUE, select(['anglenode'], [], { anodeBoard: 'ws185a' }))).includes('node-angle-charger'));
});

test('the power node and the angle node are 2 parts: both boards can stand in one setup', () => {
  const setup = resolve(CATALOGUE, select(['escpow', 'anglenode'], [], { inaSource: 'node', pnodeBoard: 'ws185', anodeBoard: 'ws185a' }));
  assert.ok(ids(setup).includes('pnode') && ids(setup).includes('anode'));
});

test('values of the node options outside the type fall back to the default', () => {
  const setup = resolve(CATALOGUE, { functions: ['escpow'], owned: [], options: { inaSource: 'bus', pnodeBoard: 'esp32', anodeBoard: 'c6zero' } } as unknown as Selection);
  assert.deepEqual(setup.options.slice(-3).map((o) => o.value), ['wired', 'c6zero', 'ws185a']);
  assert.deepEqual(setup.ignored, ['bus', 'c6zero', 'esp32']);
});
