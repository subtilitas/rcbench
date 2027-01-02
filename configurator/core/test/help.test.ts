// The plain text and the technical data of the functions and the words of the
// parts: one entry per function or part in each table, none for another id, each under the text rules of
// the data.

import assert from 'node:assert/strict';
import { dirname } from 'node:path';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { CATALOGUE } from '../catalogue.ts';
import { alwaysOn } from '../groups.ts';
import { FUNCTION_HELP } from '../help_data.ts';
import { FUNCTION_PLAIN, PART_PLAIN } from '../help.ts';
import { RELEASE_TAG, checkAll, checkHelp, checkPartPlain, gitTree } from '../tools/check.ts';

const TICKED = CATALOGUE.functions.filter((fn) => !alwaysOn(CATALOGUE, fn)).map((fn) => fn.id);

/** One field of the plain texts as a table of its own. */
const field = (key: 'purpose' | 'more'): Record<string, { en: string; de: string }> =>
  Object.fromEntries(Object.entries(FUNCTION_PLAIN).map(([id, plain]) => [id, plain![key]]));
/** Every string a person reads in the plain tables, with the id of its entry. */
const PLAIN_TEXTS: Array<[string, { en: string; de: string }]> = [
  ...Object.entries(FUNCTION_PLAIN).flatMap(([id, plain]) => [plain!.purpose, plain!.more, ...(plain!.needs ? [plain!.needs] : [])]
    .map((text): [string, { en: string; de: string }] => [id, text])),
  ...Object.entries(PART_PLAIN).map(([id, text]): [string, { en: string; de: string }] => [id, text!]),
];

test('the plain text and the technical data cover every function and no other id', () => {
  assert.equal(TICKED.length, 13);
  const all = CATALOGUE.functions.map((fn) => fn.id).sort();
  assert.equal(all.length, 25);
  for (const table of [field('purpose'), field('more'), FUNCTION_HELP]) {
    assert.deepEqual(Object.keys(table).sort(), all);
    assert.deepEqual(checkHelp(CATALOGUE, table), []);
  }
  for (const table of [FUNCTION_PLAIN, FUNCTION_HELP, PART_PLAIN]) assert.ok(Object.isFrozen(table));
});

test('the words of the parts cover every part beyond the base setup and no other', () => {
  const parts = CATALOGUE.parts.filter((p) => !p.locked).map((p) => p.id);
  assert.deepEqual(Object.keys(PART_PLAIN).sort(), [...parts].sort());
  assert.deepEqual(checkPartPlain(CATALOGUE), []);
  for (const id of parts) {
    for (const said of [PART_PLAIN[id]!.en, PART_PLAIN[id]!.de]) {
      const words = said.split(/\s+/).length;
      assert.ok(words >= 2 && words <= 14, `${id}: ${words} words`);
      // At most one pair of brackets, at the end: the page adds its condition inside it. ESC and its motor have their own.
      if (id !== 'esc') assert.match(said, /^[^()]+(?: \([^()]+\))?$/, id);
    }
  }
  const { sd: _sd, ...missing } = PART_PLAIN;
  assert.deepEqual(checkPartPlain(CATALOGUE, { ...missing, panel: { en: 'x', de: 'x' } }).map((f) => f.id), ['part.sd', 'part.panel']);
});

test('the purpose is one sentence of at most 110 characters, and a name fits one line and says Motorregler, not ESC alone', () => {
  for (const [id, plain] of Object.entries(FUNCTION_PLAIN)) {
    for (const lang of ['en', 'de'] as const) {
      const purpose = plain!.purpose[lang];
      assert.match(purpose, /^[^.]+\.$/, id);
      assert.ok(purpose.length <= 110, `${id}: ${purpose.length} characters`);
      const more = plain!.more[lang];
      const sentences = more.split(/(?<=[.])\s+/);
      assert.ok(sentences.length >= 1 && sentences.length <= 4, `${id}: ${sentences.length} sentences`);
      assert.match(more, /\.$/, id);
      assert.ok(more.length <= 270, `${id}: ${more.length} characters`);
      // What a function without a tick needs is a phrase: the page puts the full stop.
      assert.ok(plain!.needs === undefined || !plain!.needs[lang].endsWith('.'), id);
    }
    // A tick derives what it needs from the resolver; only a function without one names it.
    assert.ok(plain!.needs === undefined || !TICKED.includes(id), id);
  }
  for (const fn of CATALOGUE.functions) {
    assert.ok(fn.name.de.length <= 60 && fn.name.en.length <= 60, fn.id);
    // The name of the first tick that drives one carries the short form in brackets; the others say the word alone.
    assert.equal(/\bESC\b/.test(fn.name.de), fn.id === 'esc', fn.id);
    assert.equal(/\bESC\b/.test(fn.name.en), fn.id === 'esc', fn.id);
    assert.doesNotMatch(fn.name.de, /\bPads?\b/, fn.id);
  }
  // The word of the first tick that drives one is explained there too.
  assert.match(FUNCTION_PLAIN.esc!.more.de, /Motorregler \(ESC\)/);
  assert.match(FUNCTION_PLAIN.esc!.more.en, /speed controller \(ESC\)/);
});

test('the plain texts use one name per part and keep voltage and current apart', () => {
  for (const [id, text] of PLAIN_TEXTS) {
    assert.doesNotMatch(text.de, /\bPads?\b|Prüfling|Ruderhorn|GPIO|Heartbeat|Bildschirm|Display|Firmware|Ladegerät|Prüfstand|Funkgerät|funkt\b/, id);
    assert.doesNotMatch(text.de, /(?:ohne|unter) Strom\b/, id);
    assert.doesNotMatch(text.en, /\bpads?\b|GPIO|heartbeat|firmware|without power|test bench/i, id);
    // A board with a chip name carries an everyday word in front of it, or is named right after one.
    for (const m of text.de.matchAll(/(\S+) (?:INA\d+|AS\d+)/g)) assert.match(m[1]!, /^(?:Erweiterungsplatine|die)$/, `${id}: ${m[0]}`);
  }
  // The technical data of the functions and every other German text of the data name the bench RCbench.
  for (const text of Object.values(FUNCTION_HELP)) assert.doesNotMatch(text!.de, /Prüfstand|Ladegerät/);
  assert.doesNotMatch(JSON.stringify(CATALOGUE), /Prüfstand/);
  // A cell of a node is charged; every other power supply that plugs into the wall is a Steckernetzteil.
  assert.equal((JSON.stringify(CATALOGUE).match(/Ladegerät/g) ?? []).length, 1);
});

test('the supply states the voltage the PD mini can give: 0.7V below a 20V charger', () => {
  const { more } = FUNCTION_PLAIN.supply!;
  assert.match(more.en, /wired by hand up to about 19\.3V if your charger delivers 20V/);
  assert.match(more.de, /von Hand verdrahtet bis etwa 19,3V, wenn dein Steckernetzteil 20V liefert/);
  assert.match(more.en, /at least 0\.7V below the voltage of the charger/);
  assert.match(more.de, /mindestens 0,7V unter der Spannung des Steckernetzteils/);
});

test('a plain text that names a switch-off names what stays connected', () => {
  for (const id of ['stop', 'estop'] as const) {
    assert.match(FUNCTION_PLAIN[id]!.more.de, /Akku/, id);
    assert.match(FUNCTION_PLAIN[id]!.more.en, /battery/, id);
  }
});

test('the check finds a missing entry, an entry of no function and a text that breaks a rule', () => {
  const { servo: _servo, ...missing } = FUNCTION_HELP;
  assert.deepEqual(checkHelp(CATALOGUE, missing).map((f) => f.id), ['help.servo']);
  assert.deepEqual(checkHelp(CATALOGUE, missing, 'plain.more').map((f) => f.id), ['plain.more.servo']);
  assert.deepEqual(checkHelp(CATALOGUE, { ...FUNCTION_HELP, nosuch: { en: 'x', de: 'x' } }).map((f) => f.id), ['help.nosuch']);
  const bad = checkHelp(CATALOGUE, {
    ...FUNCTION_HELP,
    servo: { en: 'Drives a servo, easy.', de: '' },
    esc: { en: 'Drives an ESC!', de: 'Steuert einen ESC.' },
  });
  assert.deepEqual(bad.map((f) => f.id), ['help.servo.en', 'help.servo.de', 'help.esc.en']);
  assert.ok(bad.every((f) => f.level === 'error'));
});

test('the check of the data file runs the check of the help text', () => {
  const report = checkAll(CATALOGUE, null);
  assert.deepEqual(report.findings.filter((f) => /^(?:help|plain|part)\b/.test(f.id)), []);
});

const help = (id: string): { en: string; de: string } => FUNCTION_HELP[id as keyof typeof FUNCTION_HELP]!;

/** A `#define NAME value` of a C header, as a number, or null. */
function define(source: string, name: string): number | null {
  const m = new RegExp(`#define\\s+${name}\\s+(\\d+)u?\\b`).exec(source);
  return m ? Number(m[1]) : null;
}

/** Millivolts as the text writes them: "0.5V" in English, "0,5V" in German. */
const volts = (mv: number, lang: 'en' | 'de'): string => {
  const v = String(mv / 1000);
  return `${lang === 'de' ? v.replace('.', ',') : v}V`;
};

test('the wording of the texts: no pad, the German labels of the panel, SAFE and ARMED', () => {
  // The Osoyoo variant names terminals, not pads: the function text names the pin alone.
  assert.doesNotMatch(help('servoprog').en, /\bpad\b/i);
  assert.doesNotMatch(help('servoprog').de, /\bPad\b/);
  assert.match(help('servoprog').en, /programming port, GPIO 13\./);
  // The two states of the bench carry the names of the status band of the panel, SAFE and ARMED, in both
  // languages; no text names them in prose.
  assert.match(help('logs').en, /while RCbench is ARMED, or SAFE with the supply output on\./);
  assert.match(help('logs').de, /, solange die RCbench ARMED ist oder bei SAFE der Netzteilausgang eingeschaltet ist\./);
  // A state word in prose, any case but the band's ARMED; the German words of the glossary and their forms.
  const stateEn = /\b(?:un|dis)?armed\b|\bArmed\b|\bdisarm\w*|\bDisarm\w*|\bDISARM\w*/;
  const stateDe = /scharf|schärf|gesichert|entschärf|\bDISARM\w*|NICHT ARMED|\bnach ARM\b/i;
  for (const word of ['armed', 'Armed', 'unarmed', 'disarmed', 'Disarmed', 'DISARMED', 'disarms', 'DISARM']) {
    assert.match(`the bench is ${word}`, stateEn, word);
  }
  for (const word of ['scharf', 'unscharf', 'geschärft', 'schärfen', 'entschärft', 'gesichert', 'DISARMED', 'NICHT ARMED', 'nach ARM']) {
    assert.match(`der Prüfstand ist ${word}`, stateDe, word);
  }
  assert.doesNotMatch('while the bench is ARMED or SAFE', stateEn);
  assert.doesNotMatch('solange der Prüfstand ARMED oder SAFE ist', stateDe);
  const parts = CATALOGUE.parts.filter((p) => p.selectable && p.role).map((p) => p.role!);
  // The entry on switching on and off names the key DISARM.
  const { interlock: _keys, ...stated } = FUNCTION_HELP;
  for (const text of [...Object.values(stated).map((x) => x!), ...PLAIN_TEXTS.map(([, x]) => x), ...parts]) {
    assert.doesNotMatch(text.en, stateEn, text.en);
    assert.doesNotMatch(text.de, stateDe, text.de);
  }
  // German: one word per English term, as the glossary of docs/Language-de.md and the German docs name it: Log,
  // Netzteil, Piepton, Servohorn, Lastwiderstand, and Pulsrate for the frame rate, as the German panel shows it.
  const names = CATALOGUE.functions.map((fn) => fn.name.de);
  const plain = PLAIN_TEXTS.map(([, x]) => x.de);
  for (const text of [...Object.values(FUNCTION_HELP).map((x) => x!.de), ...plain, ...parts.map((x) => x.de), ...names]) {
    assert.doesNotMatch(text, /Protokoll|Ausgang der Versorgung|Töne|Ruderhorn|Widerstandslast|Frame[- ]Rate/, text);
  }
  assert.doesNotMatch(help('esc').de, /Leistung/);
  // The emergency stop breaks no power line, and the IOmcu switches the PD mini off.
  const estopPart = CATALOGUE.parts.find((p) => p.id === 'estop')!;
  for (const text of [help('estop').en, estopPart.role!.en]) {
    assert.doesNotMatch(text, /switches off no supply/);
    assert.match(text, /(?:breaks no power line|does not interrupt power)/);
    assert.match(text, /(?:output of the PD mini off|turns off its outputs and the PD mini output)/);
  }
  for (const text of [help('estop').de, estopPart.role!.de]) {
    assert.doesNotMatch(text, /schaltet keine Versorgung ab/);
    assert.match(text, /(?:trennt keine Versorgungsleitung|unterbricht keine Versorgung)/);
    assert.match(text, /Ausgang des PD mini (?:aus|ab)/);
  }
  // Both name the bench switching to SAFE, not the PD mini alone.
  assert.match(estopPart.role!.en, /the IOmcu switches the bench to SAFE and the output of the PD mini off\./);
  assert.match(estopPart.role!.de, /der IOmcu schaltet die RCbench auf SAFE und den Ausgang des PD mini aus\./);
  assert.match(help('estop').en, /the IOmcu switches RCbench to SAFE and turns off its outputs and the PD mini output\./);
  assert.match(help('estop').de, /schaltet der IOmcu die RCbench auf SAFE und schaltet seine Ausgänge sowie den Ausgang des PD mini ab\./);
  assert.match(help('estop').en, /an ESC battery or separate servo supply stays connected/);
});

test('the numbers of the texts match the sources at the release tag', (t) => {
  const tree = gitTree(dirname(fileURLToPath(import.meta.url)));
  if (tree === null) {
    t.skip(`git or the tag ${RELEASE_TAG} is absent`);
    return;
  }
  const read = (path: string): string => {
    const text = tree.read(path);
    assert.ok(text !== null, `${path} at ${RELEASE_TAG}`);
    return text;
  };

  // estop: the heartbeat ceiling, and SUPPLY switches the output off when the heartbeat is lost.
  const gap = define(read('shared/safety/include/heartbeat.h'), 'HEARTBEAT_MAX_GAP_MS');
  assert.equal(gap, 150);
  assert.match(help('estop').en, new RegExp(`After ${gap}ms without a heartbeat edge`));
  assert.match(help('estop').de, new RegExp(`Nach ${gap}ms ohne Heartbeat-Flanke`));
  assert.match(read('shared/outputs/supply_page.c'), /if \(!beat_alive\)/);

  // supply: the range of the module and the cap of the set point under its input. The cap is
  // PDMINI_CAP_MV where the header defines it, PDMINI_HEADROOM_MV before that.
  const pd = read('protocols/pdmini/include/pdmini.h');
  const cap = define(pd, 'PDMINI_CAP_MV') ?? define(pd, 'PDMINI_HEADROOM_MV');
  assert.ok(cap !== null);
  const vMin = define(pd, 'PDMINI_V_MIN_MV')!;
  const vMax = define(pd, 'PDMINI_V_MAX_MV')!;
  const iMin = define(pd, 'PDMINI_I_MIN_MA')!;
  const iMax = define(pd, 'PDMINI_I_MAX_MA')!;
  assert.match(help('supply').en, new RegExp(`${vMin / 1000} to ${vMax / 1000}V, ${iMin / 1000} to ${iMax / 1000}A`));
  // Every text that states the cap, the bubble of the supply among them, states it in one form: at least
  // the cap below the input, and the same number.
  assert.match(help('supply').en, /Output voltage must stay at least \d+(?:\.\d+)?V below the module input voltage/);
  assert.match(help('supply').de, /Die Ausgangsspannung muss mindestens \d+(?:,\d+)?V unter der Eingangsspannung des Moduls bleiben/);
  const texts = [
    help('supply'),
    ...CATALOGUE.safety.map((s) => s.text),
    ...CATALOGUE.wires.flatMap((w) => (w.note ? [w.note] : [])),
    ...CATALOGUE.powerSources.map((p) => p.text),
  ];
  const stated = texts.flatMap((x) => [
    ...[...x.en.matchAll(/at least (\d+(?:\.\d+)?)V below/g)].map((m) => `${m[1]}V`),
    ...[...x.de.matchAll(/mindestens (\d+(?:,\d+)?)V unter/g)].map((m) => `${m[1]}V`),
  ]);
  assert.ok(stated.length >= 10, `${stated.length} statements of the cap`);
  // The cap is never stated as "at most N V under the input", which reads as "within N V of the input", and
  // no text keeps the form "input less N V" next to the stated one.
  for (const x of texts) {
    assert.doesNotMatch(x.en, /at most \d+(?:\.\d+)?V (?:under|below)/, x.en);
    assert.doesNotMatch(x.de, /höchstens \d+(?:,\d+)?V unter/, x.de);
    assert.doesNotMatch(x.en, /\bless \d+(?:\.\d+)?V/, x.en);
    assert.doesNotMatch(x.de, /\bminus \d+(?:,\d+)?V/, x.de);
  }
  assert.deepEqual([...new Set(stated)].sort(), [volts(cap, 'de'), volts(cap, 'en')].sort());

  // stick: the share of the ESC profiles the ESC STICK class runs.
  const runs = /runs (\d+) of the (\d+) profiles/.exec(read('STATUS.md'));
  assert.ok(runs !== null);
  assert.match(help('stick').en, new RegExp(`; ${runs[1]} of the ${runs[2]} ESC profiles are runnable\\.`));
  assert.match(help('stick').de, new RegExp(`; ${runs[1]} der ${runs[2]} ESC-Profile sind ausführbar\\.`));

  assert.match(FUNCTION_PLAIN.stick!.more.en, new RegExp(`for ${runs[1]} of the ${runs[2]} families`));
  assert.match(FUNCTION_PLAIN.stick!.more.de, new RegExp(`bei ${runs[1]} der ${runs[2]} Familien von Motorreglern`));

  // servo, German: the controls carry the labels of the German panel.
  // The German of a screen string: an entry of the one text table, its English then its German, or, in a
  // release before that table, an entry of the German table.
  const table = tree.read('shared/text/include/ui_text.def');
  const label = table !== null
    ? (key: string): string =>
      new RegExp(`UI_TEXT\\(${key},\\s*\\d+,\\s*"[^"]*",\\s*"([^"]+)"\\)`).exec(table)![1]!
    : (key: string): string =>
      new RegExp(`\\[TX_${key}\\]\\s*=\\s*"([^"]+)"`).exec(read('shared/ui/ui_text_de.c'))![1]!;
  const controls = ['SV_ROW_TRIM', 'SV_ROW_TRAVEL', 'SV_ROW_REVERSE'].map(label);
  assert.deepEqual(controls, ['TRIMMUNG', 'WEG', 'UMKEHREN']);
  assert.match(help('servo').de, new RegExp(`Pulsbreite, ${controls[0]}, ${controls[1]} und ${controls[2]} einstellen\\.`));
});
