// Contract between the core (data, resolver, checks) and the UI (page, drawing, workflow).
// Types only. Changing this file is a change to the specification.

/** A language of the page: English or German. */
export type Lang = 'en' | 'de';
/** A text in both languages. */
export type Text = { en: string; de: string };

/**
 * Where a fact comes from: a line of the repository at a tag, a section of the build guide, a
 * photo, a statement of the owner on a date, a document of a maker, or the page itself.
 */
export type Src =
  | { kind: 'repo'; path: string; line: number; tag: string }
  | { kind: 'guide'; section: string }
  | { kind: 'photo'; file: string }
  | { kind: 'owner'; date: string }
  | { kind: 'doc'; title: string; url: string; ref: string }
  | { kind: 'page' };

/** How far a part or function has come: in a release, on main only, or planned. */
export type Release = 'released' | 'main' | 'planned';

/** The id of a part: lowercase letters and digits. */
export type PartId = string;
/** The id of a function the bench offers. */
export type FunctionId = string;
/** The id of a pin of a part: capital letters and digits. */
export type PinId = string;

/**
 * The variants a setup chooses, one value each: connection, INA228 board, ESC power, servo power,
 * beep source, servo port, INA source and the boards of the two nodes.
 */
export type Options = {
  connection: 'pads' | 'osoyoo';
  ina228Board: 'matek' | 'xt90';
  escPower: 'battery' | 'pd';
  /** Plus of the servo: a supply of the visitor, or the bench itself. */
  servoPower: 'external' | 'bench';
  /**
   * What counts the beeps of ESC STICK programming: the phase tap, or a
   * channel of an INA3221 in the ESC supply line. Read by the function that
   * needs a beep source.
   */
  stickBeep: 'tap' | 'ina3221';
  /**
   * The pin of the servo signal: a pad bound under OUTPUTS, or the
   * programming port of the IOmcu. No visitor choice and no hash
   * token: the function that programs a servo forces it.
   */
  servoPort: 'outputs' | 'prog';
  /**
   * Where the INA228 is read: over the sensor bus of the IOmcu, or by a power
   * node over Bluetooth LE. The part `ina228` stays in the ESC path either way.
   */
  inaSource: 'wired' | 'node';
  /** The board of the power node, which the rule `ina-node` adds under `inaSource: node`. */
  pnodeBoard: 'c6zero' | 'es3c28p' | 'ws185' | 'ws169';
  /** The board of the angle node. Its values differ from those of `pnodeBoard`, as a drawing is picked by value. */
  anodeBoard: 'ws185a' | 'ws169a';
};
/** The name of a variant: a key of `Options`. */
export type OptionKey = keyof Options;

/**
 * A pin of a part: its id, its label, whether the label and position are confirmed, the options it
 * exists under, and its source.
 */
export type Pin = {
  id: PinId;
  label: Text;
  confirmed: boolean;
  only?: Partial<Options>;
  src: Src;
};

/**
 * A picture of a part in the picture folder of the page.
 *
 * - photo: `<file>.webp` and `<file>-thumb.webp`, the thumb 480px wide.
 * - drawing: `<file>.svg`.
 *
 * `width` and `height` are the pixel size of the file a part card shows: the
 * thumb of a photo, the file of a drawing. `only` limits the picture to the
 * options it names.
 */
export type Picture = {
  kind: 'photo' | 'drawing';
  file: string;
  alt: Text;
  width: number;
  height: number;
  only?: Partial<Options>;
};

/**
 * One row of the parts list: what to order, or what the visitor brings.
 *
 * - `maker`: the maker's name, as the trademark notice lists it. `null` for a
 *   generic part and for a modelled part: `order` then states the spec.
 * - `order`: the ordering name or model as the maker writes it, else the spec.
 * - `check`: what to check when buying, the variant traps. One short line.
 * - `page`: the maker's product page, https. Absent when no stable maker page
 *   exists. No shop, no tracking parameter.
 * - `qty`: pieces, 1 when absent.
 * - `only`: the options the row applies to.
 * - `id`: the name of the row within its part, 1 to 12 lowercase letters and
 *   digits. The "have it" tick of the row stands in the link as
 *   `<part>.<id>`, or as `<part>` for the row without an id. A part has at
 *   most 1 row without an id; an id is unique within its part.
 */
export type Buy = {
  id?: string;
  maker: string | null;
  order: Text;
  check: Text;
  page?: string;
  qty?: number;
  only?: Partial<Options>;
};

/**
 * A part of the bench, or a test object.
 *
 * A test object (`testObject: true`) is the device a visitor connects and
 * tests: the bench needs none. It is in a setup when a chosen function
 * drives it, never as a part a function needs, never as an owned part. It
 * keeps a slot and pins, because its wires end on it.
 */
export type Part = {
  id: PartId;
  name: Text;
  short: Text;
  role: Text | null;
  locked: boolean;
  selectable: boolean;
  testObject?: true;
  /**
   * A modelled part: the catalogue states what the part has to do, not which
   * product does it. Its name gives the required range and its role the
   * values a source states; no maker, model or picture is chosen.
   */
  modelled?: true;
  /** The part sits in the path between these 2 parts: a wire joins it to each of them. */
  between?: [PartId, PartId];
  release: Release;
  slot: { column: 'L' | 'R' | 'none'; order: number; dashed?: boolean; sub?: Text };
  pins: Pin[];
  variantName?: { option: OptionKey; names: Record<string, Text> };
  /** Pictures of the part, the main one first. At most 2 apply to one set of options. */
  pictures?: Picture[];
  /**
   * The visitor brings the part: its spec follows the test object, so the
   * page names no product. A test object is always brought.
   */
  yours?: true;
  /** The rows of the parts list. Every part has at least 1 for each set of options. */
  buy: Buy[];
  src: Src;
};

/**
 * A pad of the IOmcu board header: its number 1 to 40, its name, its GPIO (null when it is no
 * GPIO), its label on the Osoyoo breakout board, the note when it is reserved, and its source.
 */
export type Pad = {
  n: number;
  name: string;
  gpio: number | null;
  breakoutLabel: string;
  reserved?: Text;
  src: Src;
};

/** The kind of signal a wire carries, which sets its line style and its color class. */
export type SignalClass =
  | 'canh' | 'canl' | 'gnd' | 'hb' | 'out' | 'uart' | 'sda' | 'scl' | 'logic' | 'power' | 'phase' | 'nc';

/** "panel.CANH", "pad.21", "can.H", "can.L" */
export type EndRef = string;

/**
 * A condition on a setup: a part is in it, an option has a value, or a negation, a conjunction or a
 * disjunction of conditions.
 */
export type Cond =
  | { has: PartId }
  | { opt: OptionKey; is: string }
  | { not: Cond }
  | { all: Cond[] }
  | { any: Cond[] };

/**
 * How a wire runs in the picture: a lane on the left, right or outside, a crossing with a lane on
 * each side and a channel, a zener, or a stub.
 */
export type Route =
  | { kind: 'L' | 'R' | 'O'; lane: number }
  | { kind: 'X'; left: number; right: number; channel: number }
  | { kind: 'Z' }
  | { kind: 'S' };

/** How firm a default pin is: fixed by the firmware, a default, an example or a proposal. */
export type PinChoice = 'fixed' | 'default' | 'example' | 'proposal';

/**
 * A wire of the wiring table: its number, its kind (wire, component or stub), both ends, its nets,
 * its signal class and name, a note, the condition it exists under, its build stage, its route in
 * the picture and its source.
 */
export type Wire = {
  n: number;
  kind: 'wire' | 'component' | 'stub';
  a: EndRef;
  b: EndRef | null;
  to?: Text;
  net: string;
  netB?: string;
  cls: SignalClass;
  signal: Text;
  note: Text | null;
  when: Cond | null;
  stage: 1 | 2 | 3 | 4 | 5;
  route: Route;
  pin?: PinChoice;
  src: Src;
};

/**
 * A function of the bench.
 *
 * - `needs`: the bench hardware it needs. No test object.
 * - `needsBy`: further hardware it needs, by the value of one option.
 * - `drives`: the test object it acts on. A chosen function brings that test
 *   object and its wires into the setup.
 */
export type Fn = {
  id: FunctionId;
  group: 'servo' | 'esc' | 'bench';
  name: Text;
  needs: PartId[];
  needsBy?: { option: OptionKey; parts: Record<string, PartId[]> };
  drives?: PartId;
  forces?: Partial<Options>;
  src: Src;
};

/** A rule that adds a part to a setup when its condition holds, with the reason it gives. */
export type Rule = { id: string; when: Cond; adds: PartId; because: Text; src: Src };
/**
 * A check the builder makes on the bench: a measurement, an open question or a note, in both
 * languages, with the condition it applies under.
 */
export type Check = { id: string; kind: 'measure' | 'unknown' | 'note'; text: Text; when: Cond | null; src: Src };
/** A stage of the build, numbered 1 to 5, with its title. */
export type Stage = { n: 1 | 2 | 3 | 4 | 5; title: Text; src: Src };

/**
 * A source of power for a test object or for the logic of the bench.
 *
 * - `label`: the name of the source, a few words.
 * - `text`: what the source is and how it connects. It stands on its own, so
 *   it moves into a help text without a change of wording.
 * - `volts`, `amps`: numbers a source states, else `null`. `steps` lists the
 *   values of a source that has no range. `basis` states where they come from.
 * - `pros`, `cons`, `unknowns`: one short sentence each.
 * - `when`: the setups that offer the source. `null`: every setup.
 * - `used`: the setups whose wires use the source.
 * - `choice`: sources with the same value stand for one part of the wiring.
 *   The setup uses one of them and does not state which.
 */
export type PowerSource = {
  id: string;
  feeds: 'servo' | 'esc' | 'logic';
  label: Text;
  text: Text;
  volts: { min: number; max: number; steps?: number[] } | null;
  amps: { min: number | null; max: number } | null;
  basis: Text | null;
  pros: Text[];
  cons: Text[];
  unknowns: Text[];
  when: Cond | null;
  used: Cond;
  choice?: string;
  src: Src;
};

/**
 * The default GPIO of a signal of the IOmcu: the GPIO and pad, how firm the choice is, the role,
 * the GPIOs the firmware allows and the source.
 */
export type PinDefault = {
  signal: 'heartbeat' | 'sda' | 'scl' | 'tap' | 'esc' | 'servo' | 'prog' | 'pd_tx' | 'pd_rx';
  gpio: number;
  pad: number;
  choice: PinChoice;
  role: 'input' | 'output' | 'bus' | 'uart';
  allowed: number[] | 'catalogue';
  src: Src;
};

/**
 * The data of the bench: parts, pads, wires, functions, rules, checks, stages, safety notes, pin
 * defaults and power sources, with the release and the hash version.
 */
export type Catalogue = {
  release: string;
  hashVersion: 1;
  parts: Part[];
  pads: Pad[];
  wires: Wire[];
  functions: Fn[];
  rules: Rule[];
  checks: Check[];
  stages: Stage[];
  safety: Array<{ text: Text; src: Src }>;
  /** What the release can do and this page does not plan. */
  notOnPage: Array<{ id: string; text: Text; src: Src }>;
  baseFunction: Text;
  pinDefaults: PinDefault[];
  powerSources: PowerSource[];
};

/** What the visitor chose: the functions, the parts they own and the values of the variants. */
export type Selection = {
  functions: FunctionId[];
  owned: PartId[];
  options: Options;
};

/**
 * The values the visitor chooses on the motor simulator: the LiPo cell count
 * of the ESC pack (4.2V per cell), the resistance in Ω and the power rating
 * in W of each of the 3 resistors, and how they are joined. They name the
 * part and its row of the parts list and give the heat per resistor. They
 * change no wire and no function.
 */
export type SimSettings = {
  cells: number;
  ohms: number;
  watts: number;
  wiring: 'delta' | 'star';
};

/**
 * Why a part is in a setup: always, for a function, owned by the visitor, by a rule, or by an
 * option.
 */
export type Reason =
  | { kind: 'always' }
  | { kind: 'function'; id: FunctionId }
  | { kind: 'owned' }
  | { kind: 'rule'; id: string; because: Text }
  | { kind: 'option'; key: OptionKey; value: string };

/**
 * A part of a setup: the part, the reasons it is in, whether it is derived and whether it has an
 * owned tick.
 */
export type ResolvedPart = { part: Part; addedBy: Reason[]; derived: boolean; ownedTick: boolean };
/**
 * A function of a setup: whether the visitor chose it, whether the setup enables it and the parts
 * it is missing.
 */
export type ResolvedFunction = { fn: Fn; chosen: boolean; enabled: boolean; missing: PartId[] };
/**
 * A variant of a setup: its value, whether the chooser shows it and the function that forces it, if
 * any.
 */
export type ResolvedOption = { key: OptionKey; value: string; visible: boolean; forcedBy: FunctionId | null };
/** An open question the setup carries: its id and text. */
export type Unknown = { id: string; text: Text };
/** A power source the setup offers. `used`: the wires of the setup use it. */
export type ResolvedPower = { source: PowerSource; used: boolean };

/**
 * What a selection resolves to: the parts, functions, options, wires, checks, open questions, power
 * sources and the ids that were ignored.
 */
export type Setup = {
  parts: ResolvedPart[];
  functions: ResolvedFunction[];
  options: ResolvedOption[];
  wires: Wire[];
  checks: Check[];
  unknown: Unknown[];
  /** The power sources of the logic and of each test object in the setup, in catalogue order. */
  power: ResolvedPower[];
  ignored: string[];
};

/** What `configurator/core/index.ts` and the stub both export. */
export type Core = {
  CATALOGUE: Catalogue;
  /** Pure and total. Never throws. Output arrays are in catalogue order. */
  resolve: (catalogue: Catalogue, selection: Selection) => Setup;
  /** Default options: pads, matek, battery, external, tap, outputs. */
  DEFAULT_OPTIONS: Options;
};
