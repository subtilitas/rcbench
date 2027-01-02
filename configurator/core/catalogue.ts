// The single data file of the bench configurator.
//
// Every part, pin, pad, wire, function, rule, check, stage, safety note and
// data string of the page is defined here and nowhere else. The page holds
// chrome strings only. tools/check.ts validates what the compiler cannot:
// ids, wire ends, text rules, source anchors and the facts that are read
// from the repository at the release tag.
//
// Each record names its source in `src`:
//   repo   a file and line at the release tag
//   guide  a section of the build guide of the release
//   photo  a print read from a photo of the part; such a fact also has a
//          check entry of kind "unknown"
//   page   a proposal or wording of this page; never a hardware fact

import { TAG, VERSION } from '../release.ts';
import { DE, EN, FRESH } from './panel_words.ts';
import type {
  Buy, Catalogue, Check, Cond, Fn, Pad, Part, Pin, PinDefault, PowerSource, Rule, SignalClass, Src, Stage, Text, Wire,
} from '../contract.ts';



function t(en: string, de: string): Text {
  return { en, de };
}

/** A string that reads the same in both languages: a print on a part, a pin name. */
function same(s: string): Text {
  return { en: s, de: s };
}

/** A text that a line of the repository holds at the release tag. */
export type AnchorText = { path: string; line: number; has: string };

const anchorTexts: AnchorText[] = [];

/**
 * A line of the repository at the release tag. `has` is a text of that line
 * which states the fact; `tools/check.ts` compares it with the tagged file.
 */
function repo(path: string, line: number, has: string): Src {
  anchorTexts.push(Object.freeze({ path, line, has }));
  return { kind: 'repo', path, line, tag: TAG };
}

function guide(section: string): Src {
  return { kind: 'guide', section };
}

function photo(file: string): Src {
  return { kind: 'photo', file };
}

const PAGE: Src = { kind: 'page' };

/** A document of a maker or a part maker: its title, address and the place in it. */
function doc(title: string, url: string, ref: string): Src {
  return { kind: 'doc', title, url, ref };
}

/** Schematic of the 1.69 node's board: its GPIO table, the charger and the I2C bus. */
const WS169_SCHEMATIC = doc(
  'Schematic of the Waveshare ESP32-S3-Touch-LCD-1.69, V2.1',
  'https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69',
  'GPIO table (IO10 SCL, IO11 SDA), charger ETA6098 with R25 82kΩ, pull-ups R1 and R2 2.2kΩ, pad row',
);
/** Schematic of the Osoyoo breakout board, REV 1.0, file dated 2024-12-03. */
const OSOYOO_SCHEMATIC = doc(
  'Schematic of the OSOYOO IO Breakout Board for Pico-series, REV 1.0, file dated 2024-12-03',
  'https://osoyoo.com/driver/OSOYOO_Breakout_Board_for_Pico/Schematic_OSOYOO-IO-Expansion-Board-for-Pico-series_2024-12-03.pdf',
  'sheet 1: header H3 (pins 1 3.3V, 2 VCC, 3 VOUT_5V), connectors U15 and U17 (VCC), converter U9, regulator U1, MOSFETs Q1 and Q3',
);
/** Product page of the Osoyoo breakout board. */
const OSOYOO_PAGE = doc(
  'OSOYOO Breakout Board for Pico series, product page, published 2024-12-02',
  'https://osoyoo.com/2024/12/02/osoyoo-breakout-board-for-pico-series/',
  'sections TECH SPECS, DIAGRAM (V selector) and Note',
);
/** Product photos of the board on the product page: the prints on the board. */
const OSOYOO_PHOTOS = doc(
  'OSOYOO Breakout Board for Pico series, product photos',
  'https://osoyoo.com/2024/12/02/osoyoo-breakout-board-for-pico-series/',
  'photos of the board: print DC:7~16V at the DC jack, print 100 uF 16 V on the capacitors C1 and C2',
);
/** Datasheet of the hex inverter, as the product page links it. */
const SN74HC04_DATASHEET = doc(
  'Texas Instruments SN74HC04, SN54HC04, hex inverters',
  'https://osoyoo.com/driver/OSOYOO_Breakout_Board_for_Nano/sn74hc04.pdf',
  'electrical characteristics: input leakage up to 1 uA, input capacitance 3 to 10 pF',
);
/** Datasheet of the converter, as the product page links it. */
const XL1509_DATASHEET = doc(
  'XLSEMI XL1509, 2A 150KHz 40V Buck DC to DC Converter, Rev 2.0',
  'https://osoyoo.com/driver/OSOYOO_Breakout_Board_for_Nano/XL1509.pdf',
  'page 6, table XL1509-5.0 (4.8 to 5.2 V from 7 to 40 V in, 0.2 to 2 A); page 7, DC parameters (150 kHz, current limit 4 A)',
);

/** Schematic of the panel board, page 1 (circuit). */
const P4_SCHEMATIC = doc(
  'Waveshare schematic ESP32-P4-WIFI6-Touch-LCD-7B, 2 pages, file dated 2025-09-25',
  'https://files.waveshare.com/wiki/ESP32-P4-WIFI6-Touch-LCD-7B/ESP32-P4-WIFI6-Touch-LCD-7B.pdf',
  'page 1: headers H11 and P3, resistor H5; page 2: prints',
);

/** A statement of the project owner, by its date. */
function owner(date: string): Src {
  return { kind: 'owner', date };
}

const OWNER = owner('2026-10-11');

/**
 * The values of the phase tap: 4.7kΩ in series, a 3.0V zener diode with its
 * cathode at the pin, and 8.2kΩ from the pin to GND. The pull-down follows
 * erratum RP2350-E9 of the RP2350 datasheet: with the internal pull-down on,
 * an undriven Bank 0 input of the A2 stepping latches at about 2.2V.
 */
const TAP_VALUES = owner('2026-11-10');

/**
 * A row of the parts list. `maker` null: a generic or modelled part, and
 * `order` is its spec. `page` is the product page of the maker.
 */
function buy(maker: string | null, order: Text, check: Text, more: Pick<Buy, 'id' | 'page' | 'qty' | 'only'> = {}): Buy {
  return { maker, order, check, ...more };
}

function pin(id: string, label: Text, src: Src, confirmed = true): Pin {
  return { id, label, confirmed, src };
}

const OUT_BIND = 'shared/outputs/out_bind.c';
const SETTINGS_SCHEMA = 'shared/settings/settings_schema.c';
const IOMCU_PINS = 'firmware/iomcu/include/iomcu_pins.h';
const PROG_PORT = 'shared/outputs/include/prog_port.h';
const PROGRAMMER = 'docs/ServoProgrammer.md';

// ---------------------------------------------------------------------------
// Parts. Catalogue order is display order.
//
// The servo and the ESC with its motor are test objects: a visitor connects
// and tests them, the bench needs neither. Every other part is hardware of
// the bench, the supplies and the motor simulator included.
// ---------------------------------------------------------------------------

const parts: Part[] = [
  {
    id: 'panel',
    name: t('7-inch ESP32-P4 display board from Waveshare', '7-Zoll-ESP32-P4-Displayplatine von Waveshare'),
    short: same('Panel'),
    role: t('Touchscreen, STOP button and heartbeat source.', 'Touchscreen, STOP-Taste und Heartbeat-Quelle.'),
    locked: true,
    selectable: false,
    release: 'released',
    slot: { column: 'L', order: 1, sub: t('ESP32-P4, 7 inch', 'ESP32-P4, 7 Zoll') },
    pins: [
      // The 4-pin CAN header H11 prints CAN with L, H, GND, 5V: pins 4 to 1.
      // Pin 1 (5V, the board's rail Core_5V) takes no wire: the panel runs
      // from its USB-C charger.
      pin('CANH', same('CAN H'), P4_SCHEMATIC),
      pin('CANL', same('CAN L'), P4_SCHEMATIC),
      pin('CANG', same('CAN GND'), P4_SCHEMATIC),
      // The heartbeat: IO28 of the 12-pin header P3, PANEL_HEARTBEAT_PIN in
      // board_pins.h.
      pin('HB', same('IO28'), P4_SCHEMATIC),
    ],
    buy: [
      buy('Waveshare', same('ESP32-P4-WIFI6-Touch-LCD-7B'), t('The 7-inch touch board with 1024 × 600 pixels and an ESP32-P4. Specify chip revision 3.2 in the order note; otherwise you may receive older stock.', 'Die 7-Zoll-Touch-Platine mit 1024 × 600 Pixeln und einem ESP32-P4. Gib in der Bestellnotiz Chip-Revision 3.2 an. Sonst erhältst du möglicherweise ältere Ware.'), { id: 'p47b', page: 'https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-7b.htm' }),
    ],
    src: owner('2026-10-21'),
  },
  {
    id: 'copro',
    name: t('Waveshare RP2350-CAN board', 'Waveshare-RP2350-CAN-Platine'),
    short: t('IOmcu', 'IOmcu'),
    role: t('IOmcu: drives outputs, reads sensors and controls the power supply.', 'IOmcu: steuert die Ausgänge, liest die Sensoren aus und steuert das Netzteil.'),
    locked: true,
    selectable: false,
    release: 'released',
    // Drawn in the center from `pads`, not as a column module.
    slot: { column: 'none', order: 0, sub: same('RP2350-CAN') },
    pins: [],
    variantName: {
      option: 'connection',
      names: {
        osoyoo: t('Osoyoo screw-terminal breakout board', 'Osoyoo-Schraubklemmen-Breakout-Platine'),
      },
    },
    pictures: [
      {
        kind: 'photo', file: '05-rp2350-can-breakout', width: 480, height: 436, only: { connection: 'osoyoo' },
        alt: t(
          'RP2350-CAN board plugged into the Osoyoo breakout board: green screw terminals on both long sides, the pin names GP0 to GP22 printed next to them, 2 jumper wires in the 3-pole terminal of the RP2350-CAN board.',
          'RP2350-CAN-Platine, gesteckt in die Osoyoo-Breakout-Platine: grüne Schraubklemmen an beiden Längsseiten, daneben aufgedruckt die Pin-Namen GP0 bis GP22, 2 Jumperkabel in der 3-poligen Klemme der RP2350-CAN-Platine.',
        ),
      },
      {
        kind: 'photo', file: '08-rp2350-can-b', width: 480, height: 233,
        alt: t(
          'RP2350-CAN board from above: pin headers on both long sides, a green 3-pole screw terminal with 2 jumper wires at the left end, the buttons BOOT and RESET, a USB-C socket at the right end.',
          'RP2350-CAN-Platine von oben: Stiftleisten an beiden Längsseiten, eine grüne 3-polige Schraubklemme mit 2 Jumperkabeln am linken Ende, die Taster BOOT und RESET, eine USB-C-Buchse am rechten Ende.',
        ),
      },
    ],
    buy: [
      buy('Waveshare', same('RP2350-CAN'), t(
        'The RP2350 board with the CAN controller XL2515 and a 3-pole CAN screw terminal. Not a Pico with a CAN add-on board.',
        'Die RP2350-Platine mit dem CAN-Controller XL2515 und einer 3-poligen CAN-Schraubklemme. Kein Pico mit CAN-Zusatzplatine.',
      ), { page: 'https://www.waveshare.com/rp2350-can.htm' }),
      buy('Osoyoo', same('Breakout Board for Pico series'), t('Only for RCbench wired by hand; the carrier does not need it. The board with a V Selector jumper and a DC jack. It has no microcontroller; the RP2350-CAN plugs into the Pico socket. The Nano and UNO versions are unsuitable.', 'Nur für die von Hand verdrahtete RCbench; der Carrier braucht sie nicht. Die Platine mit dem Jumper V Selector und einer DC-Buchse. Sie enthält keinen Mikrocontroller. Die RP2350-CAN wird in den Pico-Steckplatz eingesetzt. Die Varianten für Nano und UNO sind nicht geeignet.'), { id: 'osoyoo', page: 'https://osoyoo.com/2024/12/02/osoyoo-breakout-board-for-pico-series/', only: { connection: 'osoyoo' } }),
    ],
    src: guide('parts'),
  },
  {
    id: 'usb',
    name: t('2 USB-C cables with data lines, USB-C charger of at least 3A', '2 USB-C-Kabel mit Datenleitungen, USB-C-Steckernetzteil mit mindestens 3A'),
    short: t('USB-C cables', 'USB-C-Kabel'),
    role: t('Each board needs its own 5V supply. Connect the panel to the charger with a short cable.', 'Jede Platine benötigt eine eigene 5V-Versorgung. Verbinde das Panel über ein kurzes Kabel mit dem Steckernetzteil.'),
    locked: true,
    selectable: false,
    release: 'released',
    slot: { column: 'none', order: 1 },
    pins: [],
    buy: [
      buy(null, t('USB-C data cable', 'USB-C-Datenkabel'), t('Use a cable with data lines: both boards are flashed over USB.', 'Verwende ein Kabel mit Datenleitungen. Beide Platinen werden über USB geflasht.'), { id: 'cable', qty: 2 }),
      buy(null, t('USB-C charger, 5V, 3A', 'USB-C-Steckernetzteil, 5V, 3A'), t('At least 3A at 5V. It feeds the panel through a short cable.', 'Mindestens 3A bei 5V. Es speist das Panel über ein kurzes Kabel.'), { id: 'charger3a' }),
    ],
    src: guide('also-needed'),
  },
  {
    id: 'wire',
    name: t('Hook-up wire, multimeter', 'Schaltdraht, Multimeter'),
    short: t('Hook-up wire', 'Schaltdraht'),
    role: t(
      'A twisted pair for CAN, jumper leads for the heartbeat and the UART.',
      'Ein verdrilltes Paar für CAN, Steckbrücken für Heartbeat und UART.',
    ),
    locked: true,
    selectable: false,
    release: 'released',
    slot: { column: 'none', order: 2 },
    pins: [],
    buy: [
      buy(null, t('Hook-up wire', 'Schaltdraht'), t(
        'Twisted as a pair for CAN H and CAN L.',
        'Als verdrilltes Paar für CAN H und CAN L.',
      ), { id: 'pair' }),
      buy(null, t('Jumper wires', 'Jumperkabel'), t(
        'For the heartbeat and the UART.',
        'Für Heartbeat und UART.',
      ), { id: 'jumper' }),
      buy(null, t('Digital multimeter', 'Digitalmultimeter'), t('It needs a resistance range to check about 60Ω between CAN H and CAN L and near 0Ω along ground connections.', 'Es benötigt einen Widerstandsbereich für die Prüfung von etwa 60Ω zwischen CAN H und CAN L sowie nahe 0Ω auf Masseverbindungen.'), { id: 'dmm' }),
    ],
    src: guide('also-needed'),
  },
  {
    id: 'servo',
    name: t('Servo (yours)', 'Servo (eigenes)'),
    short: same('Servo'),
    role: t('Device under test.', 'Prüfling.'),
    locked: false,
    selectable: false,
    testObject: true,
    release: 'released',
    slot: { column: 'L', order: 4 },
    pins: [
      pin('SIG', t('signal', 'Signal'), guide('wires')),
      pin('POS', same('+'), guide('wires')),
      pin('NEG', same('−'), guide('wires')),
    ],
    yours: true,
    buy: [
      buy(null, t('Servo under test', 'Servo als Prüfling'), t('Its rated voltage must match the selected servo supply. See Power sources.', 'Seine Nennspannung muss zur gewählten Servoversorgung passen. Siehe Stromquellen.')),
    ],
    src: guide('also-needed'),
  },
  {
    id: 'ssup',
    name: t('Servo supply (yours)', 'Servoversorgung (eigene)'),
    short: t('Servo supply', 'Servoversorgung'),
    role: t('A 2S LiPo battery or another supply suitable for the servo. Keep the voltage within the servo rating.', 'Ein 2S-LiPo-Akku oder eine andere geeignete Versorgung für das Servo. Halte die Spannung innerhalb der zulässigen Werte des Servos.'),
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'L', order: 9 },
    pins: [
      pin('POS', same('+'), guide('stage-1')),
      pin('NEG', same('−'), guide('stage-1')),
    ],
    yours: true,
    buy: [
      buy(null, t('2S LiPo battery or another supply that matches the servo', '2S-LiPo-Akku oder eine andere Versorgung, die zum Servo passt'), t('Keep the supply voltage within the servo rating. A 2S LiPo battery reaches 8.4V.', 'Halte die Versorgungsspannung innerhalb der zulässigen Werte des Servos. Ein 2S-LiPo-Akku erreicht 8,4V.')),
    ],
    src: guide('stage-1'),
  },
  // The supply that position 5V of the jumper V Selector needs. No product is
  // chosen: the part states the range the board takes, so it is modelled.
  {
    id: 'dcsup',
    name: t('DC supply for the Osoyoo breakout board, 7 to 12V DC (yours)', 'DC-Versorgung für die Osoyoo-Breakout-Platine, 7 bis 12V DC (eigene)'),
    short: t('Osoyoo DC supply', 'Osoyoo-DC-Versorgung'),
    role: t('Feeds the XL1509 converter of the Osoyoo breakout board, which feeds the V pins while the jumper V Selector sits on 5V. 7 to 12V DC (vendor recommendation; print 7 to 16V, vendor limit 18V, capacitors rated 16V). Above 12V the gate-source voltage of the SI2302 (Q3) exceeds its rating of ±12V (datasheet linked on the product page) at every input: the gate sits at PWRIN through R7, with no clamp. The print of 16V and the vendor limit of 18V are above that. The supply connects at exactly 1 of these: the DC jack, the VIN terminal or the header H4 (pin 2 PWRIN, pin 1 VIN-). At the DC jack: plug 5.5 x 2.1mm, center positive. The product page names the socket DC005-2.1: the 2.1mm pin follows from that name; the 5.5mm outer diameter is the usual size of that socket family and is not stated by the vendor. The minus of the jack is GND of the board, with no reverse-polarity protection: the SI2302 (Q3) in the lead VIN- protects the VIN terminal and H4 only. The switch OFF/ON is on ON. Current it must deliver: not stated.', 'Speist den XL1509-Wandler der Osoyoo-Breakout-Platine, der die V-Pins speist, solange der Jumper V Selector auf 5V sitzt. 7 bis 12V DC (Herstellerempfehlung; Aufdruck 7 bis 16V, Herstellergrenze 18V, Kondensatoren mit 16V). Über 12V überschreitet die Gate-Source-Spannung des SI2302 (Q3) an jedem Eingang ihren Grenzwert von ±12V (Datenblatt, verlinkt auf der Produktseite): Das Gate liegt über R7 ohne Begrenzung an PWRIN. Der Aufdruck von 16V und die Herstellergrenze von 18V liegen darüber. Die Versorgung wird an genau einem dieser Anschlüsse angeschlossen: an der DC-Buchse, an der VIN-Klemme oder am Pfostenverbinder H4 (Pin 2 PWRIN, Pin 1 VIN-). An der DC-Buchse: Stecker 5,5 x 2,1mm, Mittelstift Plus. Die Produktseite nennt die Buchse DC005-2.1: Der Stift von 2,1mm folgt aus diesem Namen; der Außendurchmesser von 5,5mm ist das übliche Maß dieser Buchsenfamilie und vom Hersteller nicht angegeben. Das Minus der Buchse ist GND der Platine, ohne Verpolschutz: Der SI2302 (Q3) in der Leitung VIN- schützt nur die VIN-Klemme und H4. Der Schalter OFF/ON steht auf ON. Strom, den sie liefern muss: nicht angegeben.'),
    locked: false,
    selectable: false,
    modelled: true,
    release: 'released',
    slot: { column: 'L', order: 12, sub: t('7 to 12V DC', '7 bis 12V DC') },
    pins: [
      pin('POS', same('+'), OSOYOO_SCHEMATIC),
      pin('NEG', same('−'), OSOYOO_SCHEMATIC),
    ],
    buy: [
      buy(null, t('DC power supply 7 to 12V, plug 5.5 × 2.1mm, center positive', 'DC-Netzteil 7 bis 12V, Stecker 5,5 × 2,1mm, Mittelstift Plus'), t('Do not exceed 12V. The center pin is positive. The DC jack has no reverse-polarity protection. Required current: not stated.', 'Überschreite 12V nicht. Der Mittelstift ist Plus. Die DC-Buchse hat keinen Verpolschutz. Erforderlicher Strom: nicht angegeben.')),
    ],
    src: OSOYOO_PAGE,
  },
  {
    id: 'esc',
    name: t('ESC and motor (yours)', 'ESC und Motor (eigene)'),
    short: same('ESC'),
    role: t(
      'Device under test. ESC: electronic speed controller.',
      'Prüfling. ESC: elektronischer Drehzahlsteller.',
    ),
    locked: false,
    selectable: false,
    testObject: true,
    release: 'released',
    slot: { column: 'L', order: 5 },
    // Signal lead, power leads and phase wires form 3 groups.
    pins: [
      pin('SIG', t('signal', 'Signal'), guide('wires')),
      pin('SG', t('signal ground', 'Signalmasse'), guide('wires')),
      pin('BEC', t('center wire (BEC +)', 'Mittelader (BEC +)'), guide('wires')),
      pin('POS', same('+'), guide('wires')),
      pin('NEG', same('−'), guide('wires')),
      pin('A', t('phase A', 'Phase A'), guide('wires')),
      pin('B', t('phase B', 'Phase B'), guide('wires')),
      pin('C', t('phase C', 'Phase C'), guide('wires')),
    ],
    yours: true,
    buy: [
      buy(null, t('ESC and motor', 'ESC und Motor'), t('Connect only signal and ground to the bench. Leave the center wire (BEC +) disconnected.', 'Verbinde nur Signal und Masse mit der RCbench. Lass die Mittelader (BEC +) unbeschaltet.')),
    ],
    src: guide('also-needed'),
  },
  {
    id: 'batt',
    name: t('ESC battery (yours)', 'ESC-Akku (eigener)'),
    short: t('ESC battery', 'ESC-Akku'),
    role: t('Source A of the ESC.', 'Quelle A des ESC.'),
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'L', order: 10 },
    pins: [
      pin('POS', same('+'), guide('wires')),
      pin('NEG', same('−'), guide('wires')),
    ],
    yours: true,
    buy: [
      buy(null, t('Battery for the ESC', 'Akku für den ESC'), t(
        'Within the rating of the ESC. STOP does not switch it off.',
        'Innerhalb der Nennwerte des ESC. STOP schaltet ihn nicht ab.',
      )),
    ],
    src: guide('wires'),
  },
  {
    id: 'pdmini',
    name: t(
      'WeAct Studio PD Power Mini V1 Buck module',
      'WeAct-Studio-PD-Power-Mini-V1-Buck-Modul',
    ),
    short: same('PD mini'),
    role: t('Power supply controlled by the bench: 1 to 20V, 0.05 to 3A (vendor values, not measured).', 'Von der RCbench gesteuertes Netzteil: 1 bis 20V, 0,05 bis 3A (Herstellerangaben, nicht gemessen).'),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'L', order: 6, sub: t('UART through the T-plug', 'UART über den T-Stecker') },
    // The serial lines D+ and D− and their ground leave the USB-C socket
    // through the T-plug, the part `usbtap`.
    pins: [
      pin('USB', t('USB-C in', 'USB-C Eingang'), guide('wires')),
      pin('OP', same('OUT +'), guide('wires')),
      pin('ON', same('OUT −'), guide('wires')),
    ],
    pictures: [
      {
        kind: 'photo', file: '02-pd-mini', width: 480, height: 279,
        alt: t(
          'PD mini board, top side: USB-C socket, display, 4 buttons, a green 4-pole screw terminal and a 4-pin header. The left third of the photo is out of focus.',
          'PD-mini-Platine, Oberseite: USB-C-Buchse, Display, 4 Taster, eine grüne 4-polige Schraubklemme und eine 4-polige Stiftleiste. Das linke Drittel des Fotos ist unscharf.',
        ),
      },
    ],
    buy: [
      buy('WeAct Studio', same('PD Power Mini V1 Buck'), t('The Buck version: output 1 to 20V, 0.05 to 3A. The output stays at least 0.5V below the PD voltage the module requests (PD Vset, 8 to 24V, firmware V1.0.1.0 or later).', 'Die Buck-Version: Ausgang 1 bis 20V, 0,05 bis 3A. Der Ausgang bleibt mindestens 0,5V unter der PD-Spannung, die das Modul anfordert (PD Vset, 8 bis 24V, ab Firmware V1.0.1.0).'), { page: 'https://github.com/WeActStudio/WeActStudio.PDPowerMiniV1-Buck' }),
    ],
    src: guide('parts'),
  },
  {
    id: 'charger',
    name: t('USB-C PD charger', 'USB-C-Steckernetzteil mit PD'),
    short: t('PD charger', 'Steckernetzteil'),
    role: t('Feeds the PD mini. PD: USB Power Delivery.', 'Speist den PD mini. PD: USB Power Delivery.'),
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'L', order: 8 },
    pins: [pin('USB', same('USB-C'), guide('wires'))],
    buy: [
      buy(null, t('USB-C PD charger, 20V', 'USB-C-Steckernetzteil mit PD, 20V'), t('Choose a charger with a 20V profile. The PD mini output stays at least 0.7V below the charger voltage, so a charger without that profile reduces the available output range. A USB-C extension behind it, as in the case of RCbench, must be compatible with USB 3.1 or 3.2.', 'Wähle ein Steckernetzteil mit 20V-Profil. Der Ausgang des PD mini bleibt mindestens 0,7V unter der Spannung des Steckernetzteils. Ohne dieses Profil ist der verfügbare Ausgangsbereich kleiner. Eine USB-C-Verlängerung dahinter, wie im Gehäuse, muss zu USB 3.1 oder 3.2 kompatibel sein.')),
    ],
    src: guide('also-needed'),
  },
  {
    id: 'ina3221',
    name: t('DAOKAI INA3221 board, 3 channels', 'DAOKAI-INA3221-Platine, 3 Kanäle'),
    short: same('INA3221'),
    role: t('Servo current, 0 to 26V, up to 1.64A per channel. I2C 0x40 with the A0 bridge to GND. Header of 8 holes, from the square hole: VS, GND, SCL, SDA, PV, CRI, WAR, TC.', 'Servostrom, 0 bis 26V, bis 1,64A je Kanal. I2C 0x40 mit A0-Brücke nach GND. Leiste mit 8 Löchern, ab dem quadratischen Loch: VS, GND, SCL, SDA, PV, CRI, WAR, TC.'),
    locked: false,
    selectable: true,
    release: 'released',
    slot: {
      column: 'R',
      order: 14,
      sub: same('VS GND SCL SDA PV CRI WAR TC'),
    },
    // The board as the owner's photos of 2026-10-11 show it. Header of 8
    // holes, from the square hole: VS, GND, SCL, SDA, PV, CRI, WAR, TC. A0 is
    // no header pin: 4 solder bridges set it to GND, SDA, SCL or VS.
    pins: [
      pin('VS', same('VS'), OWNER),
      pin('GND', same('GND'), OWNER),
      pin('SCL', same('SCL'), OWNER),
      pin('SDA', same('SDA'), OWNER),
      pin('A0', t('A0 solder bridges', 'A0-Lötbrücken'), OWNER),
      // The back of the board prints VIN1+ and VIN1- at the 2 pads of CH1.
      // VIN1+ is the supply side of the shunt, VIN1- the side of the servo.
      pin('C1A', same('VIN1+'), OWNER),
      pin('C1B', same('VIN1-'), OWNER),
      // Both sides print GND, GND, VPU. What the pads do is not confirmed.
      pin('LP', t('GND, GND, VPU pads', 'Pads GND, GND, VPU'), OWNER, false),
    ],
    pictures: [
      {
        kind: 'photo', file: '16-ina3221-front', width: 480, height: 403,
        alt: t(
          'INA3221 board, component side: 8-hole header, A0 solder bridges GND, SDA, SCL, VS, 3 shunts R100 above the pad pairs CH1, CH2, CH3, 3 large pads GND, GND, VPU.',
          'INA3221-Platine, Bauteilseite: Leiste mit 8 Löchern, A0-Lötbrücken GND, SDA, SCL, VS, 3 Shunts R100 über den Pad-Paaren CH1, CH2, CH3, 3 große Pads GND, GND, VPU.',
        ),
      },
      {
        kind: 'photo', file: '17-ina3221-back', width: 480, height: 404,
        alt: t(
          'INA3221 board, back: pads VIN1-, VIN1+, VIN2-, VIN2+, VIN3-, VIN3+; header from the square hole VS, GND, SCL, SDA, PV, CRI, WAR, TC; large pads GND, GND, VPU.',
          'INA3221-Platine, Rückseite: Pads VIN1-, VIN1+, VIN2-, VIN2+, VIN3-, VIN3+; Leiste ab dem quadratischen Loch VS, GND, SCL, SDA, PV, CRI, WAR, TC; große Pads GND, GND, VPU.',
        ),
      },
    ],
    buy: [
      buy('DAOKAI', same('INA3221'), t('The board with 3 channels, R100 shunts (0.1Ω) and an 8-hole header from VS to TC. The bench rejects a device that reports die ID 0x1408 instead of 0x3220.', 'Die Platine mit 3 Kanälen, R100-Shunts (0,1Ω) und einer Leiste mit 8 Löchern von VS bis TC. Die RCbench lehnt ein Exemplar mit Die-ID 0x1408 statt 0x3220 ab.')),
    ],
    src: guide('parts'),
  },
  {
    id: 'as5600',
    name: t('AS5600 board with a diametrically magnetised magnet', 'AS5600-Platine mit diametral magnetisiertem Magneten'),
    short: same('AS5600'),
    role: t(
      'Angle of the servo horn, 12 bit. I2C 0x36, fixed.',
      'Winkel des Servohorns, 12 Bit. I2C 0x36, fest.',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'R', order: 15 },
    pins: [
      pin('VCC', same('VCC'), guide('stage-4')),
      pin('OUT', same('OUT'), guide('stage-4')),
      pin('GND', same('GND'), guide('stage-4')),
      // Tied to GND (wire 54). The print on the board is not confirmed.
      pin('GPO', same('GPO'), guide('stage-4'), false),
      pin('SDA', same('SDA'), guide('stage-4')),
      pin('SCL', same('SCL'), guide('stage-4')),
      pin('DIR', same('DIR'), guide('stage-4')),
    ],
    pictures: [
      {
        kind: 'photo', file: '10-as5600-b', width: 480, height: 407,
        alt: t(
          'AS5600 board, white, with the pad names VCC, OUT, GND, GPO, SDA, SCL and DIR. A yellow 7-pin header strip and a round magnet lie next to it.',
          'AS5600-Platine, weiß, mit den Pad-Namen VCC, OUT, GND, GPO, SDA, SCL und DIR. Daneben liegen eine gelbe 7-polige Stiftleiste und ein runder Magnet.',
        ),
      },
    ],
    buy: [
      buy(null, t('AS5600 magnetic encoder', 'AS5600-Magnetencoder'), t('A board with a diametrically magnetised magnet. An axially magnetised magnet gives no angle reading. The board has pads VCC, OUT, GND, GPO, SDA, SCL and DIR.', 'Eine Platine mit diametral magnetisiertem Magneten. Ein axial magnetisierter Magnet liefert keinen Winkelmesswert. Die Platine hat die Pads VCC, OUT, GND, GPO, SDA, SCL und DIR.')),
    ],
    src: guide('parts'),
  },
  {
    id: 'anode',
    name: t('Angle node (control surface angle over Bluetooth LE)', 'Winkelmodul (Ruderwinkel über Bluetooth LE)'),
    short: t('Angle node', 'Winkelmodul'),
    role: t(
      'Clamped flat to a control surface, it measures gravity with its QMI8658 accelerometer and sends the angles about its X and Y axes to the panel over Bluetooth LE: every 20ms, in 0.01° steps. It has no wire to the bench.',
      'Flach an ein Ruder geklemmt, misst es die Schwerkraft mit seinem Beschleunigungssensor QMI8658 und sendet die Winkel um seine X- und Y-Achse über Bluetooth LE an das Panel: alle 20ms, in Schritten von 0,01°. Es hat kein Kabel zur RCbench.',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'R', order: 17 },
    pins: [],
    variantName: {
      option: 'anodeBoard',
      names: {
        ws185a: t('Round node: Waveshare ESP32-S3-Touch-LCD-1.85', 'Rundes Modul: Waveshare ESP32-S3-Touch-LCD-1.85'),
        ws169a: t('1.69 node: Waveshare ESP32-S3-Touch-LCD-1.69', '1.69-Modul: Waveshare ESP32-S3-Touch-LCD-1.69'),
      },
    },
    buy: [
      buy('Waveshare', same('ESP32-S3-Touch-LCD-1.85'), t(
        `Rev2.1 in the docs: ESP32-S3R8, QMI8658 accelerometer, 360 × 360 round display, a one-cell LiPo behind a power latch. The image starts in the role ${FRESH.NS_TX_POWER}: set ${FRESH.DIAL_N_ROLE} to ${FRESH.NS_TX_R_ANGLE} in its SETUP. Image: rcbench-node-ws185.`,
        `In den Unterlagen Rev2.1: ESP32-S3R8, Beschleunigungssensor QMI8658, rundes Display mit 360 × 360 Pixeln, eine einzellige LiPo-Zelle hinter einem Power-Latch. Das Image startet in der Rolle ${FRESH.NS_TX_POWER}: Stelle ${FRESH.DIAL_N_ROLE} im SETUP des Moduls auf ${FRESH.NS_TX_R_ANGLE}. Image: rcbench-node-ws185.`,
      ), { id: 'ws185', only: { anodeBoard: 'ws185a' } }),
      buy(null, t('LiPo cell, 1S, type 102540', 'LiPo-Zelle, 1S, Typ 102540'), t(
        'The printed case lcd185_case takes this type.',
        'Das gedruckte Gehäuse lcd185_case nimmt diesen Typ auf.',
      ), { id: 'cell185', only: { anodeBoard: 'ws185a' } }),
      buy(null, t('Case lcd185_case, 3D print', 'Gehäuse lcd185_case, 3D-Druck'), t(
        'STEP and STL in hardware/mechanical/models/casing. 59.6 × 59.5 × 21.3mm, prints bottom down. The material is not stated.',
        'STEP und STL in hardware/mechanical/models/casing. 59,6 × 59,5 × 21,3mm, wird mit dem Boden nach unten gedruckt. Das Material ist nicht angegeben.',
      ), { id: 'case185', only: { anodeBoard: 'ws185a' } }),
      buy(null, t('Clips lcd185_clip and lcd185_clip_2_5, 3D print', 'Clips lcd185_clip und lcd185_clip_2_5, 3D-Druck'), t(
        'Clamp the case onto a control surface: lcd185_clip 5 to 9mm thick, lcd185_clip_2_5 2 to 5mm, under the nose. 55.4 × 24.0 × 17.2mm each, PETG, 100% infill, print on the side. Each needs a felt pad 14.0 × 8.0 × 1.0mm, an M3 × 6 countersunk screw and an insert RX-M3Sx4.0.',
        'Klemmen das Gehäuse an ein Ruder: lcd185_clip von 5 bis 9mm Dicke, lcd185_clip_2_5 von 2 bis 5mm, unter der Nase. Je 55,4 × 24,0 × 17,2mm, PETG, 100% Füllung, werden auf der Seite liegend gedruckt. Jeder braucht ein Filzpad 14,0 × 8,0 × 1,0mm, eine M3-x-6-Senkkopfschraube und einen Einsatz RX-M3Sx4.0.',
      ), { id: 'clip185', only: { anodeBoard: 'ws185a' } }),
      buy(null, t('Calibration plate lcd185_cal_plate, 3D print', 'Kalibrierplatte lcd185_cal_plate, 3D-Druck'), t(
        `Holds the node with either clip in the 6 positions of ${EN.DIAL_N_CALIBRATE}. 158.4 × 168.9 × 20.0mm, PETG, underside down, no support. Without a calibration the offset is up to 100mg and the scale up to 6% off.`,
        `Hält das Modul mit beiden Clips in den 6 Lagen von ${DE.DIAL_N_CALIBRATE}. 158,4 × 168,9 × 20,0mm, PETG, Unterseite nach unten, ohne Stützen. Ohne Kalibrierung liegt der Offset bei bis zu 100mg und die Skala bis zu 6% daneben.`,
      ), { id: 'plate185', only: { anodeBoard: 'ws185a' } }),
      buy('Waveshare', same('ESP32-S3-Touch-LCD-1.69'), t(
        'Board V2.x: ESP32-S3R8 with 16MB flash, QMI8658 accelerometer, 280 × 240 display with rounded corners, a one-cell LiPo charger. Image: rcbench-node-ws169.',
        'Board V2.x: ESP32-S3R8 mit 16MB Flash, Beschleunigungssensor QMI8658, Display mit 280 × 240 Pixeln und runden Ecken, Laderegler für eine LiPo-Zelle. Image: rcbench-node-ws169.',
      ), { id: 'ws169', page: 'https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69', only: { anodeBoard: 'ws169a' } }),
      buy(null, t('LiPo cell, 1S, type 702030', 'LiPo-Zelle, 1S, Typ 702030'), t(
        'The printed case takes this type (380mAh). It stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards.',
        'Das gedruckte Gehäuse nimmt diesen Typ auf (380mAh). Er bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards.',
      ), { id: 'cell169', only: { anodeBoard: 'ws169a' } }),
      buy(null, t('Case lcd169_case_back and lcd169_case_front, 3D print', 'Gehäuse lcd169_case_back und lcd169_case_front, 3D-Druck'), t(
        'STEP and STL in hardware/mechanical/models/casing. 47.1 × 39.1mm, PETG. 4 thread-forming screws 2.0 × 10.',
        'STEP und STL in hardware/mechanical/models/casing. 47,1 × 39,1mm, PETG. 4 gewindeformende Schrauben 2,0 × 10.',
      ), { id: 'case169', only: { anodeBoard: 'ws169a' } }),
      buy(null, t('Clips lcd169_clip and lcd169_clip_2_5, 3D print', 'Clips lcd169_clip und lcd169_clip_2_5, 3D-Druck'), t(
        'Clamp the case onto a control surface: lcd169_clip 5 to 9mm thick, lcd169_clip_2_5 2 to 5mm. 47.1 × 25.6 × 16.5mm each, PETG, 100% infill, print on the side.',
        'Klemmen das Gehäuse an ein Ruder: lcd169_clip von 5 bis 9mm Dicke, lcd169_clip_2_5 von 2 bis 5mm. Je 47,1 × 25,6 × 16,5mm, PETG, 100% Füllung, werden auf der Seite liegend gedruckt.',
      ), { id: 'clip169', only: { anodeBoard: 'ws169a' } }),
      buy(null, t('Calibration plate lcd169_cal_plate, 3D print', 'Kalibrierplatte lcd169_cal_plate, 3D-Druck'), t(
        `Holds the node with either clip in the 6 positions of ${EN.DIAL_N_CALIBRATE}. 142.7 × 153.4 × 20.0mm, PETG, underside down, no support. Without a calibration the offset is up to 100mg and the scale up to 6% off.`,
        `Hält das Modul mit beiden Clips in den 6 Lagen von ${DE.DIAL_N_CALIBRATE}. 142,7 × 153,4 × 20,0mm, PETG, Unterseite nach unten, ohne Stützen. Ohne Kalibrierung liegt der Offset bei bis zu 100mg und die Skala bis zu 6% daneben.`,
      ), { id: 'plate169', only: { anodeBoard: 'ws169a' } }),
    ],
    src: repo('docs/Nodes-angle.md', 78, 'clamped flat to a control surface'),
  },
  {
    id: 'pull',
    name: t('2 resistors, 2.2kΩ', '2 Widerstände, 2,2kΩ'),
    short: t('2 × 2.2kΩ', '2 × 2,2kΩ'),
    role: t('Pull-ups of the sensor bus.', 'Pull-ups des Sensorbusses.'),
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'R', order: 16, sub: t('one per bus line', 'je Busleitung einer') },
    pins: [
      pin('SDA', t('R1, to SDA', 'R1, nach SDA'), guide('wires')),
      pin('SCL', t('R2, to SCL', 'R2, nach SCL'), guide('wires')),
      pin('V', t('R1 and R2, to 3V3', 'R1 und R2, nach 3V3'), guide('wires')),
    ],
    buy: [
      buy(null, t('Resistor 2.2kΩ, 0.25W', 'Widerstand 2,2kΩ, 0,25W'), t('One from SDA and one from SCL to 3V3. 2.2kΩ, not 22kΩ.', 'Einer von SDA und einer von SCL nach 3V3. 2,2kΩ, nicht 22kΩ.'), { qty: 2 }),
    ],
    src: guide('wires'),
  },
  {
    id: 'ina228',
    name: t('INA228 battery current sensor', 'INA228-Akkustromsensor'),
    short: same('INA228'),
    role: t('ESC supply voltage and current.', 'Versorgungsspannung und Strom des ESC.'),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'R', order: 12 },
    // Pin names are those of the MATEK board. The header of the module with
    // XT90 plugs prints L A V G 5: L is SCL, A is SDA, V is the 3.3V supply
    // of the chip, G is GND. Hole 5 has no pin. The supply pin differs by
    // board; the check entry `ina228-xt90-pads` states the print.
    pins: [
      { ...pin('V5', same('5V'), guide('wires')), only: { ina228Board: 'matek' } },
      { ...pin('V3', same('V'), OWNER), only: { ina228Board: 'xt90' } },
      pin('G', same('G'), guide('wires')),
      pin('SDA', same('SDA'), guide('wires')),
      pin('SCL', same('SCL'), guide('wires')),
      pin('BAT', same('BAT+'), guide('wires')),
      pin('ESC', same('ESC+'), guide('wires')),
      // The minus poles of the 2 plugs. The shunt lies between them.
      { ...pin('BATN', same('BAT−'), OWNER), only: { ina228Board: 'xt90' } },
      { ...pin('ESCN', same('ESC−'), OWNER), only: { ina228Board: 'xt90' } },
    ],
    variantName: {
      option: 'ina228Board',
      names: {
        matek: t('MATEK I2C-INA-BM board', 'MATEK-I2C-INA-BM-Platine'),
        xt90: t(
          'INA228 module with XT90 plugs (print: BIFRC V1.1)',
          'INA228-Modul mit XT90-Steckern (Aufdruck: BIFRC V1.1)',
        ),
      },
    },
    pictures: [
      {
        kind: 'photo', file: '15-current-sensor-top', width: 480, height: 306, only: { ina228Board: 'xt90' },
        alt: t(
          'Current sensor board with the print BIFRC V1.1, from above: 2 yellow power plugs, the shunt between them, a 5-pin header with the print L, A, V, G, 5.',
          'Stromsensor-Platine mit dem Aufdruck BIFRC V1.1, von oben: 2 gelbe Leistungsstecker, dazwischen der Shunt, eine 5-polige Stiftleiste mit dem Aufdruck L, A, V, G, 5.',
        ),
      },
      {
        kind: 'photo', file: '14-current-sensor-oblique', width: 480, height: 356, only: { ina228Board: 'xt90' },
        alt: t(
          'The same current sensor board in its black frame, seen from an angle.',
          'Dieselbe Stromsensor-Platine in ihrem schwarzen Rahmen, schräg gesehen.',
        ),
      },
    ],
    buy: [
      buy('Matek', same('I2C-INA-BM'), t(
        'The board carries an INA228 or an INA238. The bench reads the INA228 only and refuses an INA238 (ID 0x238x).',
        'Die Platine trägt einen INA228 oder einen INA238. Die RCbench liest nur den INA228 und weist einen INA238 ab (ID 0x238x).',
      ), { id: 'matek', page: 'https://www.mateksys.com/?portfolio=i2c-ina-bm', only: { ina228Board: 'matek' } }),
      buy(null, t('INA228 module, XT90', 'INA228-Modul, XT90'), t('With 2 XT90 plugs, board print BIFRC V1.1, header print L A V G 5. Shunt 500µΩ (print 0m50). Where the software has the row Board, choose XT90 there: voltage and current are then right. Without that row, or with another board chosen, it shows a quarter of the real voltage and a load with a minus sign. The highest pack voltage it takes is not known. Its supply is 3.3V on V, not 5V. The maker is not known.', 'Mit 2 XT90-Steckern, Aufdruck der Platine BIFRC V1.1, Aufdruck der Leiste L A V G 5. Shunt 500µΩ (Aufdruck 0m50). Hat die Software die Zeile Platine, wähle dort XT90: Dann stimmen Spannung und Strom. Ohne diese Zeile oder mit einer anderen Platine in der Wahl zeigt es ein Viertel der echten Spannung und eine Last mit einem Minus. Die höchste Akkuspannung, die es verträgt, ist nicht bekannt. Die Versorgung ist 3,3V an V, nicht 5V. Der Hersteller ist nicht bekannt.'), { id: 'xt90', only: { ina228Board: 'xt90' } }),
    ],
    src: guide('parts'),
  },
  {
    id: 'pnode',
    name: t('Power node (INA228 over Bluetooth LE)', 'Leistungsmodul (INA228 über Bluetooth LE)'),
    short: t('Power node', 'Leistungsmodul'),
    role: t(
      'Reads the INA228 and sends voltage, current, charge and energy to the panel over Bluetooth LE. It is a measurement, not a protection: no limit or trip of the bench reads it.',
      'Liest den INA228 und sendet Spannung, Strom, Ladung und Energie über Bluetooth LE an das Panel. Es dient der Messung, nicht dem Schutz: Keine Grenze und keine Abschaltung der RCbench liest es.',
    ),
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'R', order: 11 },
    // The pins of each board carry the print or the GPIO of the board, as the
    // docs name them. The prefix names the board: Z the ESP32-C6-Zero, D the
    // display node, R the round node, W the 1.69 node.
    pins: [
      { ...pin('ZV5', same('5V'), repo('docs/Nodes.md', 183, 'MATEK 5V')), only: { pnodeBoard: 'c6zero' } },
      { ...pin('ZV3', same('3V3'), repo('docs/Nodes.md', 165, '2.2kΩ')), only: { pnodeBoard: 'c6zero' } },
      { ...pin('ZG', same('GND'), repo('docs/Nodes.md', 184, 'MATEK G')), only: { pnodeBoard: 'c6zero' } },
      { ...pin('ZSDA', same('GPIO19 (SDA)'), repo('docs/Nodes.md', 181, 'GPIO19')), only: { pnodeBoard: 'c6zero' } },
      { ...pin('ZSCL', same('GPIO18 (SCL)'), repo('docs/Nodes.md', 182, 'GPIO18')), only: { pnodeBoard: 'c6zero' } },
      { ...pin('DV5', t('Buck 5V', 'Buck 5V'), repo('docs/Nodes.md', 582, 'buck 5V')), only: { pnodeBoard: 'es3c28p' } },
      { ...pin('DVIN', t('Buck in: pack +', 'Buck-Eingang: Pack +'), repo('docs/Nodes.md', 550, 'before the shunt')), only: { pnodeBoard: 'es3c28p' } },
      // The pin order of the I2C socket comes from the schematic's text and is unconfirmed on a delivered board.
      { ...pin('DV3', t('Socket 1: 3V3', 'Buchse 1: 3V3'), repo('docs/Nodes.md', 573, 'pin 1 VCC3V3'), false), only: { pnodeBoard: 'es3c28p' } },
      { ...pin('DG', t('Socket 2: GND', 'Buchse 2: GND'), repo('docs/Nodes.md', 583, 'I2C socket pin 2'), false), only: { pnodeBoard: 'es3c28p' } },
      { ...pin('DSDA', t('Socket 4: SDA, IO16', 'Buchse 4: SDA, IO16'), repo('docs/Nodes.md', 584, 'IIC_SDA, IO16'), false), only: { pnodeBoard: 'es3c28p' } },
      { ...pin('DSCL', t('Socket 3: SCL, IO15', 'Buchse 3: SCL, IO15'), repo('docs/Nodes.md', 585, 'IIC_SCL, IO15'), false), only: { pnodeBoard: 'es3c28p' } },
      { ...pin('RSCL', t('J7 pin 1: SCL, IO10', 'J7 Pin 1: SCL, IO10'), repo('docs/Nodes-round.md', 46, 'pin 1 SCL IO10')), only: { pnodeBoard: 'ws185' } },
      { ...pin('RSDA', t('J7 pin 2: SDA, IO11', 'J7 Pin 2: SDA, IO11'), repo('docs/Nodes-round.md', 46, 'pin 2 SDA IO11')), only: { pnodeBoard: 'ws185' } },
      { ...pin('RV3', t('J7 pin 3: 3V3', 'J7 Pin 3: 3V3'), repo('docs/Nodes-round.md', 46, 'pin 3 3.3V')), only: { pnodeBoard: 'ws185' } },
      { ...pin('RG', t('J7 pin 4: GND', 'J7 Pin 4: GND'), repo('docs/Nodes-round.md', 46, 'pin 4 GND')), only: { pnodeBoard: 'ws185' } },
      { ...pin('WSCL', t('Pad SCL: IO10', 'Pad SCL: IO10'), WS169_SCHEMATIC), only: { pnodeBoard: 'ws169' } },
      { ...pin('WSDA', t('Pad SDA: IO11', 'Pad SDA: IO11'), WS169_SCHEMATIC), only: { pnodeBoard: 'ws169' } },
      { ...pin('WV3', t('Pad 3V3', 'Pad 3V3'), WS169_SCHEMATIC), only: { pnodeBoard: 'ws169' } },
      { ...pin('WG', t('Pad G: GND', 'Pad G: GND'), WS169_SCHEMATIC), only: { pnodeBoard: 'ws169' } },
    ],
    variantName: {
      option: 'pnodeBoard',
      names: {
        c6zero: t('ESP32-C6-Zero on its own LiPo cell', 'ESP32-C6-Zero an einer eigenen LiPo-Zelle'),
        es3c28p: t('Display node: LCDWIKI ES3C28P, powered from the pack', 'Anzeigemodul: LCDWIKI ES3C28P, aus dem Pack versorgt'),
        ws185: t('Round node: Waveshare ESP32-S3-Touch-LCD-1.85', 'Rundes Modul: Waveshare ESP32-S3-Touch-LCD-1.85'),
        ws169: t('1.69 node: Waveshare ESP32-S3-Touch-LCD-1.69', '1.69-Modul: Waveshare ESP32-S3-Touch-LCD-1.69'),
      },
    },
    buy: [
      buy('Waveshare', same('ESP32-C6-Zero'), t(
        'ESP32-C6FH4 with 4MB flash in the package and USB-C. The type of the LDO on delivered boards is not confirmed. Image: rcbench-node-pwr.',
        'ESP32-C6FH4 mit 4MB Flash im Gehäuse und USB-C. Der Typ des LDO auf gelieferten Platinen ist nicht bestätigt. Image: rcbench-node-pwr.',
      ), { id: 'c6zero', only: { pnodeBoard: 'c6zero' } }),
      buy('GERUI', t('CD42 charge and boost module, "5V 2A Laderegler"', 'CD42-Lade- und Boost-Modul, „5V 2A Laderegler“'), t(
        'Charges the cell from VIN (4.5V to 5V, source of 2A to 3A) and boosts it to 5V on OUT. Its light-load shutdown threshold is not known.',
        'Lädt die Zelle an VIN (4,5V bis 5V, Quelle mit 2A bis 3A) und hebt sie an OUT auf 5V an. Seine Abschaltschwelle bei geringer Last ist nicht bekannt.',
      ), { id: 'cd42', only: { pnodeBoard: 'c6zero' } }),
      buy(null, t('LiPo cell, 1S', 'LiPo-Zelle, 1S'), t(
        'On the terminals BAT of the CD42 module. Capacity: not stated.',
        'An den Klemmen BAT des CD42-Moduls. Kapazität: nicht angegeben.',
      ), { id: 'cell', only: { pnodeBoard: 'c6zero' } }),
      buy(null, t('Resistor 200kΩ', 'Widerstand 200kΩ'), t(
        'The battery divider: one from the cell plus to GPIO3, one from GPIO3 to GND. Rating: not stated.',
        'Der Akkuteiler: einer vom Pluspol der Zelle an GPIO3, einer von GPIO3 an GND. Belastbarkeit: nicht angegeben.',
      ), { id: 'r200k', qty: 2, only: { pnodeBoard: 'c6zero' } }),
      buy(null, t('Capacitor 100nF', 'Kondensator 100nF'), t(
        'From GPIO3 to GND, beside the lower divider resistor.',
        'Von GPIO3 an GND, neben dem unteren Teilerwiderstand.',
      ), { id: 'c100n', only: { pnodeBoard: 'c6zero' } }),
      buy(null, t('Resistor 2.2kΩ', 'Widerstand 2,2kΩ'), t(
        'I2C pull-ups on the node: one from SDA and one from SCL to 3V3. Rating: not stated.',
        'I2C-Pull-ups am Modul: einer von SDA und einer von SCL an 3V3. Belastbarkeit: nicht angegeben.',
      ), { id: 'pullup', qty: 2, only: { pnodeBoard: 'c6zero' } }),
      buy('LCDWIKI', same('ES3C28P'), t(
        'The 2.8" board with ESP32-S3R8, 16MB flash and capacitive touch (FT6336G), sold by Hosyond. A board with an ESP32-WROOM-32 or a resistive touch screen is another design and does not run the image. Image: rcbench-node-display.',
        'Die 2,8"-Platine mit ESP32-S3R8, 16MB Flash und kapazitivem Touch (FT6336G), verkauft von Hosyond. Eine Platine mit ESP32-WROOM-32 oder resistivem Touchscreen ist ein anderer Aufbau: Das Image läuft darauf nicht. Image: rcbench-node-display.',
      ), { id: 'es3c28p', only: { pnodeBoard: 'es3c28p' } }),
      buy(null, t('5V buck converter', '5V-Buck-Wandler'), t(
        'Fed from the pack at its connector, before the shunt. Model, input range and current are not stated; the current is not measured.',
        'Wird am Anschluss des Packs vor dem Shunt gespeist. Modell, Eingangsbereich und Strom sind nicht angegeben; der Strom ist nicht gemessen.',
      ), { id: 'buck', only: { pnodeBoard: 'es3c28p' } }),
      buy(null, t('USB-C pigtail', 'USB-C-Anschlusskabel mit offenem Ende'), t(
        'From the buck 5V and GND to the USB-C socket of the board.',
        'Vom 5V- und GND-Ausgang des Buck an die USB-C-Buchse der Platine.',
      ), { id: 'pigtail', only: { pnodeBoard: 'es3c28p' } }),
      buy('Waveshare', same('ESP32-S3-Touch-LCD-1.85'), t(
        `Rev2.1 in the docs: ESP32-S3R8, 360 × 360 round display, a one-cell LiPo behind a power latch. The connector of header J7 is not stated. Image: rcbench-node-ws185.`,
        'In den Unterlagen Rev2.1: ESP32-S3R8, rundes Display mit 360 × 360 Pixeln, eine einzellige LiPo-Zelle hinter einem Power-Latch. Der Steckertyp der Leiste J7 ist nicht angegeben. Image: rcbench-node-ws185.',
      ), { id: 'ws185', only: { pnodeBoard: 'ws185' } }),
      buy(null, t('LiPo cell, 1S, type 102540', 'LiPo-Zelle, 1S, Typ 102540'), t(
        'The printed case of the round node takes this type. The power role needs no case.',
        `Das gedruckte Gehäuse des runden Moduls nimmt diesen Typ auf. Die Rolle ${FRESH.NS_TX_POWER} braucht kein Gehäuse.`,
      ), { id: 'cell185', only: { pnodeBoard: 'ws185' } }),
      buy('Waveshare', same('ESP32-S3-Touch-LCD-1.69'), t(
        'Board V2.x: ESP32-S3R8 with 16MB flash, 280 × 240 display with rounded corners, a one-cell LiPo charger. Image: rcbench-node-ws169.',
        'Board V2.x: ESP32-S3R8 mit 16MB Flash, Display mit 280 × 240 Pixeln und runden Ecken, Laderegler für eine LiPo-Zelle. Image: rcbench-node-ws169.',
      ), { id: 'ws169', page: 'https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69', only: { pnodeBoard: 'ws169' } }),
      buy(null, t('LiPo cell, 1S, type 702030', 'LiPo-Zelle, 1S, Typ 702030'), t(
        'On the socket BAT. The printed case takes this type (380mAh). It stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards.',
        'An der Buchse BAT. Das gedruckte Gehäuse nimmt diesen Typ auf (380mAh). Er bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards.',
      ), { id: 'cell169', only: { pnodeBoard: 'ws169' } }),
    ],
    src: repo('docs/Nodes.md', 109, 'The power node is a measurement'),
  },
  {
    id: 'sd',
    name: t('microSD card, FAT', 'microSD-Karte, FAT'),
    short: t('microSD card', 'microSD-Karte'),
    role: t(
      'In the card slot of the panel. Tested card sizes: not stated.',
      'Im Kartenschacht des Panels. Getestete Kartengrößen: nicht angegeben.',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: {
      column: 'L',
      order: 2,
      sub: t('in the slot of the panel, no wires', 'im Schacht des Panels, keine Drähte'),
    },
    pins: [],
    buy: [
      buy(null, t('microSD card', 'microSD-Karte'), t(
        'Formatted FAT. Tested card sizes: not stated.',
        'Formatiert mit FAT. Getestete Kartengrößen: nicht angegeben.',
      )),
    ],
    src: guide('stage-5'),
  },
  {
    id: 'estop',
    name: t(
      'Emergency stop button, latching, 1 NO and 1 NC contact',
      'Not-Aus-Taster, rastend, 1 Schließer (NO) und 1 Öffner (NC)',
    ),
    short: t('Emergency stop', 'Not-Aus-Taster'),
    role: t(
      'Its NC (normally closed) contact opens the heartbeat wire. It breaks no power line; the IOmcu switches the bench to SAFE and the output of the PD mini off.',
      'Sein Öffner (NC) unterbricht den Heartbeat-Draht. Er trennt keine Versorgungsleitung; der IOmcu schaltet seine Ausgänge und den Ausgang des PD mini aus.',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'L', order: 3, sub: t('NC contact', 'Öffner (NC)') },
    // 3 tabs in a row: C, NO, NC, named from the wiring diagram of the
    // seller, not from a measurement. The 2 outer tabs C and NC form the NC
    // contact. The middle tab NO has no pin here and takes no wire.
    pins: [
      pin('NC1', t('C, outer tab', 'C, äußere Fahne'), OWNER),
      pin('NC2', t('NC, outer tab', 'NC, äußere Fahne'), OWNER),
    ],
    pictures: [
      {
        kind: 'photo', file: '11-estop-front', width: 480, height: 446,
        alt: t(
          'Red mushroom push button with the print STOP and 2 arrows, seen from the front.',
          'Roter Pilztaster mit dem Aufdruck STOP und 2 Pfeilen, von vorn gesehen.',
        ),
      },
      {
        kind: 'photo', file: '12-estop-side', width: 480, height: 341,
        alt: t(
          'The same push button from the side: the switch body with 3 solder tabs.',
          'Derselbe Taster von der Seite: der Schaltkörper mit 3 Lötfahnen.',
        ),
      },
    ],
    buy: [
      buy(null, t('Emergency stop button, latching, 1NO 1NC', 'Not-Aus-Taster, rastend, 1NO 1NC'), t(
        '1 normally open (NO) and 1 normally closed (NC) contact. The NC contact opens the heartbeat wire. A button with an NO contact alone does not fit.',
        '1 Schließer (NO) und 1 Öffner (NC). Der Öffner unterbricht den Heartbeat-Draht. Ein Taster nur mit Schließer (NO) passt nicht.',
      )),
    ],
    src: guide('parts'),
  },
  {
    id: 'sim',
    name: t('Motor simulator, self-built: 3 resistors in delta, 470Ω, 2W', 'Motorsimulator, selbst gebaut: 3 Widerstände im Dreieck, 470Ω, 2W'),
    short: t('Motor simulator', 'Motorsimulator'),
    role: t(
      'Stands in for the motor on the phase wires of the ESC.',
      'Ersetzt den Motor an den Phasenleitungen des ESC.',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'L', order: 11, sub: t('no ground wire', 'kein Massedraht') },
    pins: [
      pin('A', t('corner A', 'Ecke A'), guide('wires')),
      pin('B', t('corner B', 'Ecke B'), guide('wires')),
      pin('C', t('corner C', 'Ecke C'), guide('wires')),
    ],
    buy: [
      buy(null, t('Resistor 470Ω, 2W', 'Widerstand 470Ω, 2W'), t('Rated 2W each, not less.', 'Je 2W belastbar, nicht weniger.'), { qty: 3 }),
    ],
    src: guide('parts'),
  },
  {
    id: 'tap',
    name: t('Phase tap: resistor 4.7kΩ 0.25W, zener diode 3.0V, pull-down 8.2kΩ', 'Phasenabgriff: Widerstand 4,7kΩ 0,25W, Z-Diode 3,0V, Pull-down 8,2kΩ'),
    short: t('Phase tap', 'Phasenabgriff'),
    role: t(
      'Measures the pitch and duration of ESC beeps on phase A. The 4.7kΩ resistor runs from phase A to GPIO 22 (pad 29). The 3.0V zener diode and the 8.2kΩ pull-down run from the pad to GND (pad 28).',
      'Erfasst Tonhöhe und Dauer der ESC-Pieptöne an Phase A. Der Widerstand von 4,7kΩ führt von Phase A zu GPIO 22 (Pad 29). Die 3,0V-Z-Diode und der Pull-down von 8,2kΩ führen vom Pad nach GND (Pad 28).',
    ),
    locked: false,
    selectable: true,
    release: 'released',
    slot: { column: 'R', order: 13, sub: t('4.7kΩ, 0.25W', '4,7kΩ, 0,25W') },
    pins: [
      pin('IN', t('resistor, end 1', 'Widerstand, Ende 1'), guide('tap')),
      pin('OUT', t('resistor, end 2', 'Widerstand, Ende 2'), guide('tap')),
    ],
    buy: [
      buy(null, t('Resistor 4.7kΩ, 0.25W', 'Widerstand 4,7kΩ, 0,25W'), t(
        'In series from phase A to the tap pin. 4.7kΩ, not 47kΩ: bands yellow, violet, red. At 20V on the phase it carries 3.6mA and dissipates 62mW, at 25.2V 4.7mA and 105mW.',
        'In Reihe von Phase A zum Abgriff-Pin. 4,7kΩ, nicht 47kΩ: Ringe gelb, violett, rot. Bei 20V an der Phase führt er 3,6mA und setzt 62mW um, bei 25,2V 4,7mA und 105mW.',
      ), { id: 'resistor' }),
      buy(null, t('Zener diode 3.0V', 'Z-Diode 3,0V'), t(
        'Through-hole: BZX55C3V0 or BZX79-C3V0, DO-35, 500mW. SMD (surface mount): BZX84-C3V0, SOT-23. Not 4.7V: an RP2350 input takes up to 5.5V only while IOVDD is at 3.3V, about 3.6V with IOVDD off.',
        'Bedrahtet: BZX55C3V0 oder BZX79-C3V0, DO-35, 500mW. SMD (oberflächenmontiert): BZX84-C3V0, SOT-23. Nicht 4,7V: Ein RP2350-Eingang verträgt bis 5,5V nur, solange IOVDD an 3,3V liegt, ohne IOVDD etwa 3,6V.',
      ), { id: 'zener' }),
      buy(null, t('Resistor 8.2kΩ, 0.25W', 'Widerstand 8,2kΩ, 0,25W'), t(
        'Pull-down from the tap pin to GND, beside the zener diode. Bands grey, red, red. Erratum RP2350-E9: the internal pull-down does not hold an open pin low; the erratum asks for 8.2kΩ or less. With the 4.7kΩ resistor the pin reads high from about 3.1V on the phase.',
        'Pull-down vom Abgriff-Pin nach GND, neben der Z-Diode. Ringe grau, rot, rot. Erratum RP2350-E9: Der interne Pull-down hält einen offenen Pin nicht auf Low; das Erratum verlangt 8,2kΩ oder weniger. Mit dem Widerstand von 4,7kΩ liest der Pin ab etwa 3,1V an der Phase High.',
      ), { id: 'pulldown' }),
    ],
    src: TAP_VALUES,
  },
  {
    id: 'usbtap',
    name: t(
      'USB-C tap with 3-wire lead, the T-plug of the PD mini',
      'USB-C-Abgriff mit 3-adriger Leitung, der T-Stecker des PD mini',
    ),
    short: t('T-plug', 'T-Stecker'),
    role: t(
      'Sits between the USB-C PD charger and the PD mini: the charger on the socket IN, a USB-C cable from the socket OUT to the PD mini. Brings GND, D+ and D− to the IOmcu.',
      'Sitzt zwischen USB-C-Steckernetzteil mit PD und PD mini: das Steckernetzteil an der Buchse IN, ein USB-C-Kabel von der Buchse OUT zum PD mini. Führt GND, D+ und D− zum IOmcu.',
    ),
    between: ['charger', 'pdmini'],
    locked: false,
    selectable: false,
    release: 'released',
    slot: { column: 'L', order: 7, sub: t('UART of the PD mini', 'UART des PD mini') },
    pins: [
      // Both ends of the power path are USB-C sockets with the print IN and OUT.
      pin('OUT', t('OUT, USB-C socket', 'OUT, USB-C-Buchse'), OWNER),
      pin('IN', t('IN, USB-C socket', 'IN, USB-C-Buchse'), OWNER),
      pin('G', same('G'), OWNER),
      // D− is the receive line of the PD mini, D+ its transmit line.
      pin('DP', same('D+'), OWNER),
      pin('DM', same('D−'), OWNER),
      // No wire.
      pin('V', same('V'), OWNER),
    ],
    pictures: [
      {
        kind: 'photo', file: '04-usb-c-tap-closeup', width: 480, height: 530,
        alt: t(
          'USB-C tap, close-up: the sockets IN and OUT and 4 pads with the print G, D+, D-, V. A black wire on G, a red wire on D+, a white wire on D-, no wire on V.',
          'USB-C-Abgriff, Nahaufnahme: die Buchsen IN und OUT und 4 Pads mit dem Aufdruck G, D+, D-, V. Ein schwarzes Kabel an G, ein rotes an D+, ein weißes an D-, kein Kabel an V.',
        ),
      },
    ],
    buy: [
      buy(null, t('USB-C breakout board, female to female', 'USB-C-Breakout-Platine, Buchse auf Buchse'), t(
        '2 USB-C sockets, IN and OUT, and the pads G, D+, D−, V. A board without D+ and D− pads does not fit.',
        '2 USB-C-Buchsen, IN und OUT, und die Pads G, D+, D−, V. Eine Platine ohne Pads für D+ und D− passt nicht.',
      ), { id: 'board' }),
      buy(null, t('USB-C cable, USB-C at both ends', 'USB-C-Kabel, USB-C an beiden Enden'), t('From the socket OUT to the PD mini. Rated 3A or more.', 'Von der Buchse OUT zum PD mini. Für 3A oder mehr ausgelegt.'), { id: 'cable' }),
    ],
    src: OWNER,
  },
];

// ---------------------------------------------------------------------------
// Pads of the IOmcu. [pad, name, gpio, line in out_bind.c at the release tag]
// ---------------------------------------------------------------------------

const CAN_RESERVED: Text = t(
  'Used by the CAN controller of the board.',
  'Vom CAN-Controller der Platine belegt.',
);

/** Terminal prints of the Osoyoo breakout board that differ from the print of the pad. */
const BREAKOUT_LABELS: Record<number, string> = {
  31: '26 A0',
  32: '27 A1',
  34: '28 A2',
  35: 'ADC.REF',
  37: '3V3.EN',
};

const PAD_ROWS: Array<[number, string, number | null, number]> = [
  [1, 'GP0', 0, 47], [2, 'GP1', 1, 48], [3, 'GND', null, 97], [4, 'GP2', 2, 49],
  [5, 'GP3', 3, 50], [6, 'GP4', 4, 51], [7, 'GP5', 5, 52], [8, 'GND', null, 98],
  [9, 'GP6', 6, 53], [10, 'GP7', 7, 54], [11, 'GP8', 8, 55], [12, 'GP9', 9, 56],
  [13, 'GND', null, 99], [14, 'GP10', 10, 57], [15, 'GP11', 11, 58], [16, 'GP12', 12, 59],
  [17, 'GP13', 13, 60], [18, 'GND', null, 100], [19, 'GP14', 14, 61], [20, 'GP15', 15, 62],
  [21, 'GP16', 16, 63], [22, 'GP17', 17, 64], [23, 'GND', null, 101], [24, 'GP18', 18, 65],
  [25, 'GP19', 19, 66], [26, 'GP20', 20, 67], [27, 'GP21', 21, 68], [28, 'GND', null, 102],
  [29, 'GP22', 22, 69], [30, 'RUN', null, 103], [31, 'GP26', 26, 70], [32, 'GP27', 27, 71],
  [33, 'GND', null, 104], [34, 'GP28', 28, 72], [35, 'VREF', null, 105], [36, '3V3', null, 106],
  [37, '3V3_EN', null, 107], [38, 'GND', null, 108], [39, 'VSYS', null, 109], [40, 'VBUS', null, 110],
];

const pads: Pad[] = PAD_ROWS.map(([n, print, gpio, line]): Pad => {
  const pad: Pad = {
    n,
    // A GPIO pad is named "GPIO 13"; the second column of PAD_ROWS is the
    // print of the boards ("GP13"), which the Osoyoo breakout board keeps.
    name: gpio !== null ? `GPIO ${gpio}` : print,
    gpio,
    breakoutLabel: BREAKOUT_LABELS[n] ?? print,
    // The row of the firmware table opens with the GPIO and the pad, or with
    // the pad and its kind.
    src: repo(OUT_BIND, line, gpio !== null ? `{ ${gpio}, ${n},` : `{ ${n}, LINK_PAD_`),
  };
  // GPIO 8 to GPIO 12 are the interrupt and the SPI bus of the CAN controller.
  if (gpio !== null && gpio >= 8 && gpio <= 12) pad.reserved = CAN_RESERVED;
  return pad;
});

// ---------------------------------------------------------------------------
// Wires. A wire keeps its number in every selection.
//
// Nets: all GND pads are one net `gnd`. The servo's minus is on that net
// (wire 8), so the wires 10 and 21 carry it too. `pd_out` is the PD mini's
// OUT +, shared by the servo and the ESC when both run from it.
// ---------------------------------------------------------------------------

const V33_EN = '3.3V';
const V33_DE = '3,3V';

const PROPOSED = t('Pin proposed by this page.', 'Pin ist ein Vorschlag dieser Seite.');
const STATED = t(
  'Pin from an owner statement of 2026-10-11.',
  'Pin aus einer Angabe des Projektinhabers vom 2026-10-11.',
);
const EXAMPLE = t(
  "Pin from the build guide's example.",
  'Pin aus dem Beispiel der Bauanleitung.',
);

const HB = t(`heartbeat, ${V33_EN}`, `Heartbeat, ${V33_DE}`);
const GND = same('GND');
const SDA = t(`I2C SDA, ${V33_EN}`, `I2C SDA, ${V33_DE}`);
const SCL = t(`I2C SCL, ${V33_EN}`, `I2C SCL, ${V33_DE}`);
const SUPPLY_33 = t(`supply, ${V33_EN}`, `Versorgung, ${V33_DE}`);
const SERVO_POWER = t('servo power', 'Servoversorgung');
const ESC_POWER = t('ESC power', 'ESC-Versorgung');
const NONE = t('none', 'keines');
const NOTHING = t('nothing', 'nichts');
const SHUNT_SERVO = t(
  'The shunt sits in the plus wire of the servo.',
  'Der Shunt sitzt in der Plusleitung des Servos.',
);
// Holds for both INA228 boards: the shunt of the MATEK board is in this line,
// the module with XT90 plugs passes it from plug to plug.
const SENSOR_ESC = t('The positive ESC supply lead passes through the sensor board.', 'Die Plusleitung der ESC-Versorgung läuft durch die Sensorplatine.');
const SENSOR_ESC_NEG = t(
  'The shunt of this module sits in the minus line of the ESC.',
  'Der Shunt dieses Moduls sitzt in der Minusleitung des ESC.',
);
/** The INA228 module with XT90 plugs is in the setup: its shunt is in the minus line. */
const XT90_SHUNT: Cond = { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'xt90' }] };
/** All of the conditions hold. */
function all(...conds: Cond[]): Cond {
  return { all: conds };
}
/** The INA228 board is the MATEK board. */
const MATEK: Cond = { opt: 'ina228Board', is: 'matek' };
/** The INA228 board is the module with XT90 plugs. */
const XT90_BOARD: Cond = { opt: 'ina228Board', is: 'xt90' };
/** The INA228 is read by a power node: the rule `ina-node` adds the part. */
const PNODE: Cond = { has: 'pnode' };
const ANODE: Cond = { has: 'anode' };
const nodeBoard = (board: string): Cond => ({ all: [PNODE, { opt: 'pnodeBoard', is: board }] });
const ZERO = nodeBoard('c6zero');
const DISPLAY = nodeBoard('es3c28p');
const ROUND = nodeBoard('ws185');
const WS169 = nodeBoard('ws169');
/** A wire of the power node: the node end is `a`, the INA228 end `b`, in a right lane next to the INA228. */
function nodeWire(
  n: number, a: string, b: string, net: string, cls: SignalClass, signal: Text, note: Text | null, when: Cond, lane: number, src: Src,
): Wire {
  return { n, kind: 'wire', a, b, net, cls, signal, note, when, stage: 5, route: { kind: 'R', lane }, src };
}
const NODE_BUS_C6ZERO = t(
  'A 2.2kΩ resistor from SDA to 3V3 and one from SCL to 3V3 sit on the node. The lead is 10cm or shorter; the bus runs at 400kHz.',
  'Ein Widerstand von 2,2kΩ von SDA an 3V3 und einer von SCL an 3V3 sitzen am Modul. Die Leitung ist 10cm lang oder kürzer; der Bus läuft mit 400kHz.',
);
const NODE_BUS_NOPULL = t(
  'The docs name no pull-up of this bus on the board.',
  'Die Unterlagen nennen keinen Pull-up dieses Busses auf der Platine.',
);
const NODE_GROUND = t(
  'The node\'s GND joins G of the INA228 board; the node has no other ground wire. See the check entry on the ground rule.',
  'GND des Moduls liegt an G der INA228-Platine; das Modul hat keine andere Masseleitung. Siehe den Prüfhinweis zur Masseregel.',
);
const NODE_XT90_SUPPLY = t(
  'Use the pin labelled V. The module takes 3.3V, not 5V. Header hole 5 has no pin and must remain unwired.',
  'Verwende den Pin mit dem Aufdruck V. Das Modul braucht 3,3V, nicht 5V. Loch 5 der Leiste hat keinen Pin und bleibt unbeschaltet.',
);
const NODE_BUCK_IN = t(
  'Input of the 5V buck converter, taken from the pack at the plug before the shunt. Its current is not measured.',
  'Eingang des 5V-Buck-Wandlers, vom Pack am Stecker vor dem Shunt genommen. Sein Strom ist nicht gemessen.',
);
/** A servo without the PD mini: its plus comes from the visitor's supply or from the bench. */
const SERVO_NO_PD: Cond[] = [{ has: 'servo' }, { not: { has: 'pdmini' } }];
/** The servo signal on a pad bound under OUTPUTS. */
const SERVO_OUTPUTS: Cond = { all: [{ has: 'servo' }, { opt: 'servoPort', is: 'outputs' }] };
/** The servo signal on the programming port: the function that programs a servo. */
const SERVO_PROG: Cond = { all: [{ has: 'servo' }, { opt: 'servoPort', is: 'prog' }] };
const SERVO_EXTERNAL: Cond = { all: [...SERVO_NO_PD, { opt: 'servoPower', is: 'external' }] };
/** The bench itself feeds the servo: the 5V pin, or the V pin of a strip of the Osoyoo breakout board. */
const SERVO_BENCH: Cond = { all: [...SERVO_NO_PD, { opt: 'servoPower', is: 'bench' }] };
const SERVO_5V_PIN: Cond = { all: [SERVO_BENCH, { opt: 'connection', is: 'pads' }] };
const SERVO_STRIP: Cond = { all: [SERVO_BENCH, { opt: 'connection', is: 'osoyoo' }] };
const SERVO_BENCH_NOTE = t(
  'For a small servo. The servo draws its current from the supply that also powers the logic.',
  'Für ein kleines Servo. Das Servo zieht seinen Strom aus der Versorgung, die auch die Logik speist.',
);
const SERVO_STRIP_NOTE = t(
  'For a small servo. With the jumper V Selector on 5V the servo draws from the DC input of the board through the XL1509 converter, with the jumper on 3V3 from VSYS of the IOmcu board, the supply that also powers the logic.',
  'Für ein kleines Servo. Mit dem Jumper V Selector auf 5V zieht das Servo aus dem DC-Eingang der Platine über den XL1509-Wandler, mit dem Jumper auf 3V3 aus VSYS der IOmcu-Platine, der Versorgung, die auch die Logik speist.',
);
const STRIP_V = t(
  'V pin of the S V G strip at GPIO 2 (print GP2) of the Osoyoo breakout board',
  'V-Pin der S-V-G-Leiste an GPIO 2 (Aufdruck GP2) der Osoyoo-Breakout-Platine',
);
const DC_IN_POS = t(
  'plus of the DC input of the Osoyoo breakout board: the center pin of the DC jack, the VIN terminal or H4 pin 2 PWRIN, exactly 1 of them',
  'Plus des DC-Eingangs der Osoyoo-Breakout-Platine: Mittelstift der DC-Buchse, VIN-Klemme oder H4 Pin 2 PWRIN, genau einer davon',
);
const DC_IN_NEG = t(
  'minus of the same DC input of the Osoyoo breakout board: VIN- at the minus pole of the 2-pole VIN terminal or at H4 pin 1, GND at the outer contact of the DC jack',
  'Minus desselben DC-Eingangs der Osoyoo-Breakout-Platine: VIN- am Minuspol der 2-poligen VIN-Klemme oder an H4 Pin 1, GND am Außenkontakt der DC-Buchse',
);
const DC_IN_SIGNAL = t('DC input of the Osoyoo breakout board, 7 to 12V', 'DC-Eingang der Osoyoo-Breakout-Platine, 7 bis 12V');
const DC_IN_NOTE = t('Exactly 1 input: the DC jack, the VIN terminal or the header H4, never 2 of them. DC jack: type DC005-2.1 (product page), plug 5.5 x 2.1mm (2.1mm from the socket name, 5.5mm the usual size of that socket family, not stated by the vendor), center positive, no reverse-polarity protection; the SI2302 protects the VIN terminal and H4 only. The switch OFF/ON on ON. USB does not feed the V pins.', 'Genau 1 Eingang: DC-Buchse, VIN-Klemme oder Pfostenverbinder H4, nie 2 davon. DC-Buchse: Typ DC005-2.1 (Produktseite), Stecker 5,5 x 2,1mm (2,1mm aus dem Namen der Buchse, 5,5mm das übliche Maß dieser Buchsenfamilie, vom Hersteller nicht angegeben), Mittelstift Plus, ohne Verpolschutz; der SI2302 schützt nur die VIN-Klemme und H4. Der Schalter OFF/ON auf ON. USB speist die V-Pins nicht.');

const wires: Wire[] = [
  {
    n: 1, kind: 'wire', a: 'panel.CANH', b: 'can.H', net: 'canh', cls: 'canh',
    signal: same('CAN H'),
    note: t('Twist CAN H and CAN L together. Keep each branch shorter than 30cm and the bus shorter than 5m.', 'Verdrille CAN H und CAN L miteinander. Halte jede Stichleitung kürzer als 30cm und den Bus kürzer als 5m.'),
    when: null, stage: 1, route: { kind: 'L', lane: 0 }, src: guide('wires'),
  },
  {
    n: 2, kind: 'wire', a: 'panel.CANL', b: 'can.L', net: 'canl', cls: 'canl',
    signal: same('CAN L'),
    note: t('Enable the 120Ω termination at both ends. The firmware sets the rate to 1Mbit/s.', 'Aktiviere den 120Ω-Abschluss an beiden Enden. Die Firmware stellt 1Mbit/s ein.'),
    when: null, stage: 1, route: { kind: 'L', lane: 1 }, src: guide('wires'),
  },
  {
    n: 3, kind: 'wire', a: 'panel.CANG', b: 'pad.3', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: t('Common ground.', 'Gemeinsame Masse.'),
    when: null, stage: 1, route: { kind: 'L', lane: 2 }, src: guide('wires'),
  },
  {
    n: 4, kind: 'wire', a: 'panel.HB', b: 'pad.5', net: 'hb', cls: 'hb',
    signal: HB,
    note: t('Heartbeat interlock. Without it, the IOmcu refuses to enter ARMED.', 'Heartbeat-Verriegelung. Ohne sie lässt der IOmcu Servo und Motor nicht einschalten.'),
    when: { not: { has: 'estop' } }, stage: 1, route: { kind: 'L', lane: 3 }, pin: 'fixed',
    src: guide('wires'),
  },
  {
    n: 5, kind: 'wire', a: 'panel.HB', b: 'estop.NC1', net: 'hb', cls: 'hb',
    signal: HB,
    note: t('Replaces wire 4. Use the 2 outer tabs, C and NC. Leave the middle NO tab disconnected.', 'Ersetzt Draht 4. Verwende die 2 äußeren Fahnen C und NC. Lass die mittlere Fahne NO unbeschaltet.'),
    when: { has: 'estop' }, stage: 5, route: { kind: 'L', lane: 3 }, src: guide('wires'),
  },
  {
    n: 6, kind: 'wire', a: 'estop.NC2', b: 'pad.5', net: 'hb_in', cls: 'hb',
    signal: HB,
    note: t('Optional: 10kΩ from GPIO 3 to GND on a long lead.', 'Optional: 10kΩ von GPIO 3 nach GND bei langer Leitung.'),
    when: { has: 'estop' }, stage: 5, route: { kind: 'L', lane: 4 }, pin: 'fixed',
    src: guide('wires'),
  },
  {
    n: 7, kind: 'wire', a: 'pad.4', b: 'servo.SIG', net: 'servo_sig', cls: 'out',
    signal: t(`SERVO PWM, ${V33_EN}`, `SERVO PWM, ${V33_DE}`),
    note: t(
      `${PROPOSED.en} Assign it to SERVO PWM under SETUP → OUTPUTS.`,
      `${PROPOSED.de} Ordne ihm unter SETUP → OUTPUTS die Funktion SERVO PWM zu.`,
    ),
    when: SERVO_OUTPUTS, stage: 1, route: { kind: 'L', lane: 5 }, pin: 'proposal',
    src: PAGE,
  },
  {
    n: 8, kind: 'wire', a: 'pad.8', b: 'servo.NEG', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: t(
      'Servo − also goes to IOmcu GND.',
      'Servo − geht auch an GND des IOmcu.',
    ),
    when: { has: 'servo' }, stage: 1, route: { kind: 'L', lane: 6 }, src: guide('wires'),
  },
  {
    n: 9, kind: 'wire', a: 'ssup.POS', b: 'servo.POS', net: 'servo_v', cls: 'power',
    signal: SERVO_POWER,
    note: t(
      'Within the rated voltage of the servo.',
      'Innerhalb der Nennspannung des Servos.',
    ),
    when: { all: [SERVO_EXTERNAL, { not: { has: 'ina3221' } }] },
    stage: 1, route: { kind: 'O', lane: 0 }, src: guide('stage-1'),
  },
  {
    n: 10, kind: 'wire', a: 'ssup.NEG', b: 'servo.NEG', net: 'gnd', cls: 'power',
    signal: SERVO_POWER,
    note: null,
    when: SERVO_EXTERNAL,
    stage: 1, route: { kind: 'O', lane: 1 }, src: guide('stage-1'),
  },
  {
    n: 11, kind: 'wire', a: 'pad.7', b: 'esc.SIG', net: 'esc_sig', cls: 'out',
    signal: t(`MOTOR PWM or DShot, ${V33_EN}`, `MOTOR PWM oder DShot, ${V33_DE}`),
    note: EXAMPLE,
    when: { has: 'esc' }, stage: 1, route: { kind: 'L', lane: 7 }, pin: 'example',
    src: guide('wires'),
  },
  {
    n: 12, kind: 'wire', a: 'pad.13', b: 'esc.SG', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: t(
      'Ground wire of the signal lead of the ESC.',
      'Massedraht des ESC-Signalkabels.',
    ),
    when: { has: 'esc' }, stage: 1, route: { kind: 'L', lane: 8 }, src: guide('wires'),
  },
  {
    n: 13, kind: 'stub', a: 'esc.BEC', b: null, to: NOTHING, net: 'esc_bec', cls: 'nc',
    signal: NONE,
    note: t('Connected nowhere.', 'Wird nirgends angeschlossen.'),
    when: { has: 'esc' }, stage: 1, route: { kind: 'S' }, src: guide('wires'),
  },
  {
    n: 14, kind: 'wire', a: 'batt.POS', b: 'esc.POS', net: 'batt_pos', cls: 'power',
    signal: ESC_POWER,
    note: null,
    when: {
      all: [{ has: 'esc' }, { opt: 'escPower', is: 'battery' }, { not: { has: 'ina228' } }],
    },
    stage: 1, route: { kind: 'O', lane: 2 }, src: guide('wires'),
  },
  {
    n: 15, kind: 'wire', a: 'batt.NEG', b: 'esc.NEG', net: 'esc_neg', cls: 'power',
    signal: ESC_POWER,
    note: null,
    when: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'battery' }, { not: XT90_SHUNT }] },
    stage: 1, route: { kind: 'O', lane: 3 }, src: guide('wires'),
  },
  {
    n: 16, kind: 'wire', a: 'pad.10', b: 'usbtap.DM', net: 'pd_tx', cls: 'uart',
    signal: t(`UART TX, ${V33_EN}`, `UART TX, ${V33_DE}`),
    note: t(
      `Named from the IOmcu: its TX goes to D− of the T-plug. ${STATED.en} Optional 1 kΩ in series.`,
      `Vom IOmcu aus benannt: sein TX geht an D− des T-Steckers. ${STATED.de} Optional 1 kΩ in Reihe.`,
    ),
    when: { has: 'pdmini' }, stage: 2, route: { kind: 'L', lane: 9 }, pin: 'proposal',
    src: OWNER,
  },
  {
    n: 17, kind: 'wire', a: 'usbtap.DP', b: 'pad.9', net: 'pd_rx', cls: 'uart',
    signal: t(`UART RX, ${V33_EN}`, `UART RX, ${V33_DE}`),
    note: t(
      `${STATED.en} Optional 1 kΩ in series.`,
      `${STATED.de} Optional 1 kΩ in Reihe.`,
    ),
    when: { has: 'pdmini' }, stage: 2, route: { kind: 'L', lane: 10 }, pin: 'proposal',
    src: OWNER,
  },
  {
    n: 18, kind: 'wire', a: 'pad.18', b: 'usbtap.G', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: null,
    when: { has: 'pdmini' }, stage: 2, route: { kind: 'L', lane: 11 }, src: OWNER,
  },
  {
    n: 19, kind: 'wire', a: 'charger.USB', b: 'usbtap.IN', net: 'pd_in', cls: 'power',
    signal: t('PD in', 'PD-Eingang'),
    note: t(
      'USB-C cable of the charger, plugged into the socket IN.',
      'USB-C-Kabel des Steckernetzteils, in die Buchse IN gesteckt.',
    ),
    when: { has: 'pdmini' }, stage: 2, route: { kind: 'O', lane: 4 }, src: OWNER,
  },
  {
    n: 20, kind: 'wire', a: 'pdmini.OP', b: 'servo.POS', net: 'pd_out', cls: 'power',
    signal: t('servo power, 1 to 20V', 'Servoversorgung, 1 bis 20V'),
    note: null,
    when: { all: [{ has: 'servo' }, { has: 'pdmini' }, { not: { has: 'ina3221' } }] },
    stage: 2, route: { kind: 'O', lane: 0 }, src: guide('wires'),
  },
  {
    n: 21, kind: 'wire', a: 'pdmini.ON', b: 'servo.NEG', net: 'gnd', cls: 'power',
    signal: SERVO_POWER,
    note: null,
    when: { all: [{ has: 'servo' }, { has: 'pdmini' }] },
    stage: 2, route: { kind: 'O', lane: 1 }, src: guide('wires'),
  },
  {
    n: 22, kind: 'wire', a: 'pdmini.OP', b: 'esc.POS', net: 'pd_out', cls: 'power',
    signal: t('ESC power, 1 to 20V', 'ESC-Versorgung, 1 bis 20V'),
    note: t('Up to 3A.', 'Bis 3A.'),
    when: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'pd' }, { not: { has: 'ina228' } }] },
    stage: 2, route: { kind: 'O', lane: 2 }, src: guide('wires'),
  },
  {
    n: 23, kind: 'wire', a: 'pdmini.ON', b: 'esc.NEG', net: 'gnd', cls: 'power',
    signal: ESC_POWER,
    note: null,
    when: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'pd' }, { not: XT90_SHUNT }] },
    stage: 2, route: { kind: 'O', lane: 3 }, src: guide('wires'),
  },
  {
    n: 24, kind: 'wire', a: 'pad.36', b: 'ina3221.VS', net: '3v3', cls: 'logic',
    signal: SUPPLY_33,
    note: null,
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'R', lane: 5 }, src: guide('wires'),
  },
  {
    n: 25, kind: 'wire', a: 'pad.23', b: 'ina3221.GND', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: null,
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'R', lane: 6 }, src: guide('wires'),
  },
  {
    n: 26, kind: 'wire', a: 'pad.21', b: 'ina3221.SDA', net: 'sda', cls: 'sda',
    signal: SDA,
    note: t('One bus for all sensors, 400kHz. No output on GPIO 16 or GPIO 17.', 'Ein Bus für alle Sensoren, 400kHz. Kein Ausgang auf GPIO 16 oder GPIO 17.'),
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'R', lane: 7 }, pin: 'default',
    src: repo('docs/FirstRun.md', 728, '| SDA | GPIO 16 (pad 21) |'),
  },
  {
    n: 27, kind: 'wire', a: 'pad.22', b: 'ina3221.SCL', net: 'scl', cls: 'scl',
    signal: SCL,
    note: null,
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'R', lane: 8 }, pin: 'default',
    src: repo('docs/FirstRun.md', 729, '| SCL | GPIO 17 (pad 22) |'),
  },
  {
    n: 28, kind: 'wire', a: 'pdmini.OP', b: 'ina3221.C1A', net: 'pd_out', cls: 'power',
    signal: t('servo power, 1 to 20V', 'Servoversorgung, 1 bis 20V'),
    note: SHUNT_SERVO,
    when: { all: [{ has: 'servo' }, { has: 'pdmini' }, { has: 'ina3221' }] },
    stage: 3, route: { kind: 'X', left: 12, right: 16, channel: 0 }, src: guide('wires'),
  },
  {
    n: 29, kind: 'wire', a: 'ssup.POS', b: 'ina3221.C1A', net: 'servo_v', cls: 'power',
    signal: t('servo power, up to 26V', 'Servoversorgung, bis 26V'),
    note: SHUNT_SERVO,
    when: { all: [SERVO_EXTERNAL, { has: 'ina3221' }] },
    stage: 3, route: { kind: 'X', left: 12, right: 16, channel: 0 }, src: guide('wires'),
  },
  {
    n: 30, kind: 'wire', a: 'servo.POS', b: 'ina3221.C1B', net: 'servo_shunt', cls: 'power',
    signal: SERVO_POWER,
    note: t('The back of the board labels the 2 CH1 pads VIN1+ and VIN1-. Connect the supply to VIN1+ and the servo to VIN1-.', 'Auf der Rückseite sind die 2 Pads von CH1 mit VIN1+ und VIN1- beschriftet. Verbinde die Versorgung mit VIN1+ und das Servo mit VIN1-.'),
    when: { all: [{ has: 'servo' }, { has: 'ina3221' }] },
    stage: 3, route: { kind: 'X', left: 13, right: 17, channel: 1 }, src: OWNER,
  },
  {
    n: 31, kind: 'stub', a: 'ina3221.A0', b: null,
    to: t('GND, solder bridge on the board', 'GND, Lötbrücke auf der Platine'),
    net: 'ina3221_a0', cls: 'nc',
    signal: t('address strap', 'Adressbrücke'),
    note: t('Address 0x40. No wire.', 'Adresse 0x40. Kein Draht.'),
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'S' }, src: guide('wires'),
  },
  {
    n: 32, kind: 'stub', a: 'ina3221.LP', b: null, to: NOTHING, net: 'ina3221_lp', cls: 'nc',
    signal: NONE,
    note: t(
      'Not connected. Both sides of the board print GND, GND, VPU. What the pads do is not confirmed.',
      'Nicht angeschlossen. Beide Seiten der Platine nennen GND, GND, VPU. Die Funktion der Pads ist nicht bestätigt.',
    ),
    when: { has: 'ina3221' }, stage: 3, route: { kind: 'S' }, src: guide('wires'),
  },
  {
    n: 33, kind: 'wire', a: 'pad.36', b: 'as5600.VCC', net: '3v3', cls: 'logic',
    signal: SUPPLY_33,
    note: t('This board on 3.3V: not measured.', 'Diese Platine an 3,3V: nicht gemessen.'),
    when: { has: 'as5600' }, stage: 4, route: { kind: 'R', lane: 9 }, src: guide('stage-4'),
  },
  {
    n: 34, kind: 'wire', a: 'pad.23', b: 'as5600.GND', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: null,
    when: { has: 'as5600' }, stage: 4, route: { kind: 'R', lane: 10 }, src: guide('stage-4'),
  },
  {
    n: 35, kind: 'wire', a: 'pad.21', b: 'as5600.SDA', net: 'sda', cls: 'sda',
    signal: SDA,
    note: t('Address 0x36, fixed.', 'Adresse 0x36, fest.'),
    when: { has: 'as5600' }, stage: 4, route: { kind: 'R', lane: 11 }, pin: 'default',
    src: guide('stage-4'),
  },
  {
    n: 36, kind: 'wire', a: 'pad.22', b: 'as5600.SCL', net: 'scl', cls: 'scl',
    signal: SCL,
    note: null,
    when: { has: 'as5600' }, stage: 4, route: { kind: 'R', lane: 12 }, pin: 'default',
    src: guide('stage-4'),
  },
  {
    n: 37, kind: 'stub', a: 'as5600.DIR', b: null,
    to: t('GND or VCC, on the board', 'GND oder VCC, auf der Platine'),
    net: 'as5600_dir', cls: 'nc',
    signal: t('direction strap', 'Richtungsbrücke'),
    note: t('Always connect DIR to GND or VCC. No wire goes to the IOmcu.', 'Verbinde DIR immer mit GND oder VCC. Zum IOmcu führt keine Leitung.'),
    when: { has: 'as5600' }, stage: 4, route: { kind: 'S' }, src: guide('stage-4'),
  },
  {
    n: 38, kind: 'wire', a: 'pad.21', b: 'pull.SDA', net: 'sda', cls: 'sda',
    signal: same('I2C SDA'),
    note: t('2.2kΩ from SDA to 3V3.', '2,2kΩ von SDA nach 3V3.'),
    when: { has: 'pull' }, stage: 4, route: { kind: 'R', lane: 13 }, pin: 'default',
    src: guide('wires'),
  },
  {
    n: 39, kind: 'wire', a: 'pad.22', b: 'pull.SCL', net: 'scl', cls: 'scl',
    signal: same('I2C SCL'),
    note: t('2.2kΩ from SCL to 3V3.', '2,2kΩ von SCL nach 3V3.'),
    when: { has: 'pull' }, stage: 4, route: { kind: 'R', lane: 14 }, pin: 'default',
    src: guide('wires'),
  },
  {
    n: 40, kind: 'wire', a: 'pad.36', b: 'pull.V', net: '3v3', cls: 'logic',
    signal: SUPPLY_33,
    note: null,
    when: { has: 'pull' }, stage: 4, route: { kind: 'R', lane: 15 }, src: guide('wires'),
  },
  {
    n: 41, kind: 'wire', a: 'pad.40', b: 'ina228.V5', net: 'vbus', cls: 'logic',
    signal: t('supply, 5V', 'Versorgung, 5V'),
    note: t('The MATEK board needs 4 to 9V.', 'Die MATEK-Platine braucht 4 bis 9V.'),
    when: { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'matek' }, { opt: 'inaSource', is: 'wired' }] },
    stage: 5, route: { kind: 'R', lane: 0 }, src: guide('wires'),
  },
  {
    n: 42, kind: 'wire', a: 'pad.38', b: 'ina228.G', net: 'gnd', cls: 'gnd',
    signal: GND,
    note: null,
    when: { all: [{ has: 'ina228' }, { opt: 'inaSource', is: 'wired' }] },
    stage: 5, route: { kind: 'R', lane: 1 }, src: guide('wires'),
  },
  {
    n: 43, kind: 'wire', a: 'pad.21', b: 'ina228.SDA', net: 'sda', cls: 'sda',
    signal: SDA,
    note: null,
    when: { all: [{ has: 'ina228' }, { opt: 'inaSource', is: 'wired' }] }, stage: 5, route: { kind: 'R', lane: 2 }, pin: 'default',
    src: guide('wires'),
  },
  {
    n: 44, kind: 'wire', a: 'pad.22', b: 'ina228.SCL', net: 'scl', cls: 'scl',
    signal: SCL,
    note: null,
    when: { all: [{ has: 'ina228' }, { opt: 'inaSource', is: 'wired' }] }, stage: 5, route: { kind: 'R', lane: 3 }, pin: 'default',
    src: guide('wires'),
  },
  {
    n: 45, kind: 'wire', a: 'batt.POS', b: 'ina228.BAT', net: 'batt_pos', cls: 'power',
    signal: ESC_POWER,
    note: SENSOR_ESC,
    when: { all: [{ has: 'esc' }, { has: 'ina228' }, { opt: 'escPower', is: 'battery' }] },
    stage: 5, route: { kind: 'X', left: 14, right: 18, channel: 2 }, src: guide('wires'),
  },
  {
    n: 46, kind: 'wire', a: 'pdmini.OP', b: 'ina228.BAT', net: 'pd_out', cls: 'power',
    signal: t('ESC power, 1 to 20V', 'ESC-Versorgung, 1 bis 20V'),
    note: SENSOR_ESC,
    when: { all: [{ has: 'esc' }, { has: 'ina228' }, { opt: 'escPower', is: 'pd' }] },
    stage: 5, route: { kind: 'X', left: 14, right: 18, channel: 2 }, src: guide('wires'),
  },
  {
    n: 47, kind: 'wire', a: 'esc.POS', b: 'ina228.ESC', net: 'esc_shunt', cls: 'power',
    signal: ESC_POWER,
    note: null,
    when: { all: [{ has: 'esc' }, { has: 'ina228' }] },
    stage: 5, route: { kind: 'X', left: 15, right: 19, channel: 3 }, src: guide('wires'),
  },
  {
    n: 48, kind: 'wire', a: 'esc.A', b: 'sim.A', net: 'phase_a', cls: 'phase',
    signal: t('motor phase', 'Motorphase'),
    note: t('Connect each phase wire to a corner; the order does not matter. The tap connects to corner A.', 'Verbinde jede Phasenleitung mit einer Ecke. Die Reihenfolge spielt keine Rolle. Der Abgriff wird an Ecke A angeschlossen.'),
    when: { all: [{ has: 'esc' }, { has: 'sim' }] },
    stage: 5, route: { kind: 'O', lane: 5 }, src: guide('wires'),
  },
  {
    n: 49, kind: 'wire', a: 'esc.B', b: 'sim.B', net: 'phase_b', cls: 'phase',
    signal: t('motor phase', 'Motorphase'),
    note: null,
    when: { all: [{ has: 'esc' }, { has: 'sim' }] },
    stage: 5, route: { kind: 'O', lane: 6 }, src: guide('wires'),
  },
  {
    n: 50, kind: 'wire', a: 'esc.C', b: 'sim.C', net: 'phase_c', cls: 'phase',
    signal: t('motor phase', 'Motorphase'),
    note: null,
    when: { all: [{ has: 'esc' }, { has: 'sim' }] },
    stage: 5, route: { kind: 'O', lane: 7 }, src: guide('wires'),
  },
  {
    n: 51, kind: 'wire', a: 'sim.A', b: 'tap.IN', net: 'phase_a', cls: 'phase',
    signal: t('phase A, up to 25.2V', 'Phase A, bis 25,2V'),
    note: t('The resistor sits at the corner.', 'Der Widerstand sitzt an der Ecke.'),
    when: { all: [{ has: 'sim' }, { has: 'tap' }] },
    stage: 5, route: { kind: 'X', left: 16, right: 20, channel: 4 }, src: guide('wires'),
  },
  {
    n: 52, kind: 'wire', a: 'pad.29', b: 'tap.OUT', net: 'tap', cls: 'phase',
    signal: t('tap signal, held at 3.0V by the zener diode', 'Abgriffsignal, von der Z-Diode auf 3,0V gehalten'),
    note: t('Keep the lead shorter than 30cm. GPIO 22 must not drive an output while the tap is enabled.', 'Halte die Leitung kürzer als 30cm. GPIO 22 darf keinen Ausgang treiben, solange der Abgriff eingeschaltet ist.'),
    when: { has: 'tap' }, stage: 5, route: { kind: 'R', lane: 4 }, pin: 'default',
    src: repo(SETTINGS_SCHEMA, 176, 'the pin GP22 (pad 29)'),
  },
  {
    n: 53, kind: 'component', a: 'pad.29', b: 'pad.28', net: 'tap', netB: 'gnd', cls: 'phase',
    signal: t('zener clamp', 'Z-Dioden-Klemme'),
    note: t(
      '3.0V Zener diode across the two adjacent pads, band (cathode) to GPIO 22, anode to GND. The 8.2kΩ pull-down of the phase tap runs across the same 2 pads.',
      '3,0V-Z-Diode über die zwei benachbarten Pads, Ring (Kathode) an GPIO 22, Anode an GND. Der Pull-down von 8,2kΩ des Phasenabgriffs liegt über denselben 2 Pads.',
    ),
    when: { has: 'tap' }, stage: 5, route: { kind: 'Z' }, pin: 'default',
    src: TAP_VALUES,
  },
  {
    n: 54, kind: 'stub', a: 'as5600.GPO', b: null,
    to: t('GND, on the board', 'GND, auf der Platine'),
    net: 'gnd', cls: 'gnd',
    signal: t('GPO strap', 'GPO-Brücke'),
    note: t(
      'No wire to the IOmcu.',
      'Kein Draht zum IOmcu.',
    ),
    when: { has: 'as5600' }, stage: 4, route: { kind: 'S' }, src: guide('stage-4'),
  },
  {
    n: 55, kind: 'wire', a: 'pad.36', b: 'ina228.V3', net: '3v3', cls: 'logic',
    signal: SUPPLY_33,
    note: t('Use the pin labelled V. Header hole 5 has no pin and must remain unwired.', 'Verwende den Pin mit dem Aufdruck V. Loch 5 der Leiste hat keinen Pin und bleibt unbeschaltet.'),
    when: { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'xt90' }, { opt: 'inaSource', is: 'wired' }] },
    stage: 5, route: { kind: 'R', lane: 0 }, src: OWNER,
  },
  // The module with XT90 plugs carries its shunt in the minus line. The minus
  // of the ESC runs through the module; the wires 15 and 23 are not drawn.
  {
    n: 56, kind: 'wire', a: 'batt.NEG', b: 'ina228.BATN', net: 'batt_neg', cls: 'power',
    signal: ESC_POWER,
    note: SENSOR_ESC_NEG,
    when: { all: [{ has: 'esc' }, XT90_SHUNT, { opt: 'escPower', is: 'battery' }] },
    stage: 5, route: { kind: 'X', left: 17, right: 21, channel: 5 }, src: OWNER,
  },
  {
    n: 57, kind: 'wire', a: 'pdmini.ON', b: 'ina228.BATN', net: 'gnd', cls: 'power',
    signal: ESC_POWER,
    note: SENSOR_ESC_NEG,
    when: { all: [{ has: 'esc' }, XT90_SHUNT, { opt: 'escPower', is: 'pd' }] },
    stage: 5, route: { kind: 'X', left: 17, right: 21, channel: 5 }, src: OWNER,
  },
  {
    n: 58, kind: 'wire', a: 'esc.NEG', b: 'ina228.ESCN', net: 'esc_neg', cls: 'power',
    signal: ESC_POWER,
    note: null,
    when: { all: [{ has: 'esc' }, XT90_SHUNT] },
    stage: 5, route: { kind: 'X', left: 18, right: 22, channel: 6 }, src: OWNER,
  },
  // The servo fed by the bench itself. Wires 59 and 60: the 5V pin of the
  // IOmcu board. Wires 61 and 62: the V pin of the strip at the servo
  // pin of the Osoyoo breakout board; the strip is no pad of the IOmcu,
  // so the wire ends in the drawing as a stub with its target in words.
  {
    n: 59, kind: 'wire', a: 'servo.POS', b: 'pad.40', net: 'vbus', cls: 'power',
    signal: t('servo power, 5V from USB', 'Servoversorgung, 5V von USB'),
    note: SERVO_BENCH_NOTE,
    when: { all: [SERVO_5V_PIN, { not: { has: 'ina3221' } }] },
    stage: 1, route: { kind: 'X', left: 12, right: 16, channel: 0 }, src: OWNER,
  },
  {
    n: 60, kind: 'wire', a: 'pad.40', b: 'ina3221.C1A', net: 'vbus', cls: 'power',
    signal: t('servo power, 5V from USB', 'Servoversorgung, 5V von USB'),
    note: SERVO_BENCH_NOTE,
    when: { all: [SERVO_5V_PIN, { has: 'ina3221' }] },
    stage: 3, route: { kind: 'R', lane: 16 }, src: OWNER,
  },
  {
    n: 61, kind: 'stub', a: 'servo.POS', b: null, to: STRIP_V, net: 'strip_v', cls: 'power',
    signal: t('servo power, 3.3V or 5V by the jumper', 'Servoversorgung, 3,3V oder 5V je nach Jumper'),
    note: SERVO_STRIP_NOTE,
    when: { all: [SERVO_STRIP, { not: { has: 'ina3221' } }] },
    stage: 1, route: { kind: 'S' }, src: OWNER,
  },
  {
    n: 62, kind: 'stub', a: 'ina3221.C1A', b: null, to: STRIP_V, net: 'strip_v', cls: 'power',
    signal: t('servo power, 3.3V or 5V by the jumper', 'Servoversorgung, 3,3V oder 5V je nach Jumper'),
    note: SERVO_STRIP_NOTE,
    when: { all: [SERVO_STRIP, { has: 'ina3221' }] },
    stage: 3, route: { kind: 'S' }, src: OWNER,
  },
  // The second half of the power path of the PD mini. Wire 19 is the first:
  // charger to the socket IN of the T-plug.
  {
    n: 63, kind: 'wire', a: 'usbtap.OUT', b: 'pdmini.USB', net: 'pd_in', cls: 'power',
    signal: t('PD in', 'PD-Eingang'),
    note: t('USB-C cable, plugged into the socket OUT and into the USB-C socket of the PD mini. The current rating the cable needs is not stated. Output of the PD mini is at least 0.7V below the input voltage.', 'USB-C-Kabel, in die Buchse OUT und in die USB-C-Buchse des PD mini gesteckt. Die nötige Strombelastbarkeit des Kabels ist nicht angegeben. Ausgang des PD mini mindestens 0,7V unter der Eingangsspannung.'),
    when: { has: 'pdmini' }, stage: 2, route: { kind: 'O', lane: 4 }, src: OWNER,
  },
  // The servo on the programming port of the IOmcu, in place of wire 7.
  {
    n: 64, kind: 'wire', a: 'pad.17', b: 'servo.SIG', net: 'servo_sig', cls: 'out',
    signal: t(`servo signal: PWM and programming, ${V33_EN}`, `Servosignal: PWM und Programmierung, ${V33_DE}`),
    note: t(`Replaces wire 7. Port 1 uses this pin when the IOmcu has no stored pin assignment. In the ${EN.OUT_PROG_PORT} 1 entry under SETUP → OUTPUTS, set ${EN.OUT_PORT_TESTER} to PORT 1.`, `Ersetzt Draht 7. Port 1 verwendet diesen Pin, wenn im IOmcu keine Pin-Zuordnung gespeichert ist. Stelle unter SETUP → OUTPUTS im Eintrag ${DE.OUT_PROG_PORT} 1 den ${DE.OUT_PORT_TESTER} auf PORT 1.`),
    when: SERVO_PROG, stage: 1, route: { kind: 'L', lane: 5 }, pin: 'default',
    src: repo(PROG_PORT, 87, '#define PROG_PORT_DEFAULT_PIN 13u'),
  },
  // The DC supply of the Osoyoo breakout board, for the jumper on 5V. The DC
  // input is no pad of the IOmcu, so both leads end as stubs with their
  // target in words. The converter U9 joins this input to the V pins.
  {
    n: 65, kind: 'stub', a: 'dcsup.POS', b: null, to: DC_IN_POS, net: 'osoyoo_vin', cls: 'power',
    signal: DC_IN_SIGNAL,
    note: DC_IN_NOTE,
    when: SERVO_STRIP, stage: 1, route: { kind: 'S' }, src: OSOYOO_SCHEMATIC,
  },
  {
    n: 66, kind: 'stub', a: 'dcsup.NEG', b: null, to: DC_IN_NEG, net: 'osoyoo_vin_neg', cls: 'power',
    signal: DC_IN_SIGNAL,
    note: DC_IN_NOTE,
    when: SERVO_STRIP, stage: 1, route: { kind: 'S' }, src: OSOYOO_SCHEMATIC,
  },
  // The power node reads the INA228 in place of the IOmcu: wires 41 to 44 and
  // 55 stand for the setup with INA228 source WIRED, these for NODE. Wires 67
  // to 71 belong to the ESP32-C6-Zero, 72 to 78 to the display node, 79 to 82
  // to the round node, 83 to 86 to the 1.69 node. The node end is `a`.
  // The boards of the round node and the 1.69 node have no documented 5V
  // supply for the MATEK board, so no wire is drawn for it; see the check
  // entry `node-matek-supply`.
  nodeWire(67, 'pnode.ZSDA', 'ina228.SDA', 'sda', 'sda', SDA, NODE_BUS_C6ZERO, ZERO, 2, repo('docs/Nodes.md', 181, 'ESP32-C6-Zero GPIO19')),
  nodeWire(68, 'pnode.ZSCL', 'ina228.SCL', 'scl', 'scl', SCL, null, ZERO, 3, repo('docs/Nodes.md', 182, 'ESP32-C6-Zero GPIO18')),
  nodeWire(69, 'pnode.ZG', 'ina228.G', 'gnd', 'gnd', GND, NODE_GROUND, ZERO, 1, repo('docs/Nodes.md', 184, 'ESP32-C6-Zero GND')),
  nodeWire(70, 'pnode.ZV5', 'ina228.V5', 'node_5v', 'logic', t('supply, 5V', 'Versorgung, 5V'), t(
    'The 5V pin of the board, fed from OUT of the CD42 module. The MATEK board needs 4 to 9V.',
    'Der 5V-Pin der Platine, gespeist von OUT des CD42-Moduls. Die MATEK-Platine braucht 4 bis 9V.',
  ), all(ZERO, MATEK), 0, repo('docs/Nodes.md', 183, 'ESP32-C6-Zero 5V')),
  nodeWire(71, 'pnode.ZV3', 'ina228.V3', '3v3', 'logic', SUPPLY_33, NODE_XT90_SUPPLY, all(ZERO, XT90_BOARD), 0, OWNER),
  nodeWire(72, 'pnode.DSDA', 'ina228.SDA', 'sda', 'sda', SDA, t(
    'The node has no pull-up of its own here: the board pulls SDA and SCL to 3.3V with 4.7kΩ (R29, R30). The pin order of the socket is unconfirmed.',
    'Das Modul hat hier keinen eigenen Pull-up: Die Platine zieht SDA und SCL mit 4,7kΩ (R29, R30) auf 3,3V. Die Pinbelegung der Buchse ist nicht bestätigt.',
  ), DISPLAY, 2, repo('docs/Nodes.md', 584, 'IIC_SDA, IO16')),
  nodeWire(73, 'pnode.DSCL', 'ina228.SCL', 'scl', 'scl', SCL, null, DISPLAY, 3, repo('docs/Nodes.md', 585, 'IIC_SCL, IO15')),
  nodeWire(74, 'pnode.DG', 'ina228.G', 'gnd', 'gnd', GND, NODE_GROUND, DISPLAY, 1, repo('docs/Nodes.md', 583, 'I2C socket pin 2')),
  nodeWire(75, 'pnode.DV5', 'ina228.V5', 'node_5v', 'logic', t('supply, 5V', 'Versorgung, 5V'), t(
    'The buck converter feeds the MATEK 5V pin and, through a USB-C pigtail, the USB-C socket of the board. The MATEK board needs 4 to 9V.',
    'Der Buck-Wandler speist den 5V-Pin der MATEK-Platine und über ein USB-C-Anschlusskabel die USB-C-Buchse der Platine. Die MATEK-Platine braucht 4 bis 9V.',
  ), all(DISPLAY, MATEK), 0, repo('docs/Nodes.md', 582, 'buck 5V | MATEK 5V')),
  nodeWire(76, 'pnode.DV3', 'ina228.V3', '3v3', 'logic', SUPPLY_33, NODE_XT90_SUPPLY, all(DISPLAY, XT90_BOARD), 0, OWNER),
  nodeWire(77, 'pnode.DVIN', 'ina228.BAT', 'batt_pos', 'logic', ESC_POWER, NODE_BUCK_IN, all({ has: 'esc' }, DISPLAY, { opt: 'escPower', is: 'battery' }), 18, repo('docs/Nodes.md', 550, 'fed from the pack at its connector, before the shunt')),
  nodeWire(78, 'pnode.DVIN', 'ina228.BAT', 'pd_out', 'logic', t('ESC power, 1 to 20V', 'ESC-Versorgung, 1 bis 20V'), NODE_BUCK_IN, all({ has: 'esc' }, DISPLAY, { opt: 'escPower', is: 'pd' }), 18, repo('docs/Nodes.md', 550, 'fed from the pack at its connector, before the shunt')),
  nodeWire(79, 'pnode.RSDA', 'ina228.SDA', 'sda', 'sda', SDA, NODE_BUS_NOPULL, ROUND, 2, repo('docs/Nodes-round.md', 46, 'pin 2 SDA IO11')),
  nodeWire(80, 'pnode.RSCL', 'ina228.SCL', 'scl', 'scl', SCL, null, ROUND, 3, repo('docs/Nodes-round.md', 46, 'pin 1 SCL IO10')),
  nodeWire(81, 'pnode.RG', 'ina228.G', 'gnd', 'gnd', GND, NODE_GROUND, ROUND, 1, repo('docs/Nodes-round.md', 46, 'pin 4 GND')),
  nodeWire(82, 'pnode.RV3', 'ina228.V3', '3v3', 'logic', SUPPLY_33, NODE_XT90_SUPPLY, all(ROUND, XT90_BOARD), 0, repo('docs/Nodes-round.md', 46, 'pin 3 3.3V')),
  nodeWire(83, 'pnode.WSDA', 'ina228.SDA', 'sda', 'sda', SDA, t(
    'The board pulls SDA and SCL to 3.3V with 2.2kΩ (R1, R2). The node adds none.',
    'Die Platine zieht SDA und SCL mit 2,2kΩ (R1, R2) auf 3,3V. Das Modul fügt keine hinzu.',
  ), WS169, 2, WS169_SCHEMATIC),
  nodeWire(84, 'pnode.WSCL', 'ina228.SCL', 'scl', 'scl', SCL, null, WS169, 3, WS169_SCHEMATIC),
  nodeWire(85, 'pnode.WG', 'ina228.G', 'gnd', 'gnd', GND, NODE_GROUND, WS169, 1, WS169_SCHEMATIC),
  nodeWire(86, 'pnode.WV3', 'ina228.V3', '3v3', 'logic', SUPPLY_33, NODE_XT90_SUPPLY, all(WS169, XT90_BOARD), 0, WS169_SCHEMATIC),
];

// ---------------------------------------------------------------------------
// Functions. `src` is the statement of the function in the docs of the release.
//
// A function with `needs: []` runs on the panel and the IOmcu alone. It
// is enabled in every setup and the page offers no tick for it.
// ---------------------------------------------------------------------------

const functions: Fn[] = [
  {
    id: 'link', group: 'bench',
    name: t('Check the connection between the two boards', 'Verbindung der beiden Platinen prüfen'),
    needs: [], src: repo('docs/Link.md', 13, 'TWAI controller on GPIO21 (RX) and GPIO22 (TX)'),
  },
  {
    id: 'interlock', group: 'bench',
    name: t('Switch on and off safely', 'Sicher ein- und ausschalten'),
    // Arming works on the bring-up bench. The decision to arm is tested on
    // the host only.
    needs: [], src: repo('docs/Link.md', 1724, 'is `shared/safety/safety_gate.c`'),
  },
  {
    id: 'stop', group: 'bench',
    name: t('Stop with the STOP key', 'Mit der STOP-Taste anhalten'),
    needs: [], src: repo('README.md', 142, 'receives a STOP command'),
  },
  {
    id: 'bind', group: 'bench',
    name: t('Choose the ports for servos and speed controllers', 'Anschlüsse für Servo und Motorregler festlegen'),
    needs: [], src: repo('STATUS.md', 123, 'Output binding in the IOmcu\'s flash'),
  },
  {
    id: 'signals', group: 'bench',
    name: t('Send signals to servos and speed controllers', 'Signale an Servos und Motorregler senden'),
    needs: [], src: repo('STATUS.md', 77, 'Output drivers (PWM, PPM, DShot, bidirectional DShot)'),
  },
  {
    id: 'sweep', group: 'bench',
    name: t('Let a servo move back and forth by itself', 'Servo von allein hin und her fahren lassen'),
    needs: [],
    src: repo('docs/Screens-bench.md', 1784, 'sets CURVE (square, sine or triangle) and SPEED'),
  },
  {
    id: 'ppm', group: 'bench',
    name: t('Send 8 channels over 1 wire (PPM)', '8 Kanäle über 1 Leitung senden (PPM)'),
    needs: [], src: repo('STATUS.md', 77, 'Output drivers (PWM, PPM, DShot, bidirectional DShot)'),
  },
  {
    id: 'settings', group: 'bench',
    name: t('Save your settings', 'Einstellungen speichern'),
    needs: [],
    src: repo('STATUS.md', 134, '[Settings and their backup]'),
  },
  {
    id: 'language', group: 'bench',
    name: t('Choose English or German', 'Deutsch oder Englisch wählen'),
    needs: [], src: repo('STATUS.md', 129, 'Screens in English and German'),
  },
  {
    id: 'profiles', group: 'bench',
    name: t('Look up the settings of 462 speed controllers', 'Einstellungen von 462 Motorreglern nachschlagen'),
    // No statement of a run of the list on a panel.
    needs: [], src: repo('STATUS.md', 80, '74 families, 462 models, from 155 manuals'),
  },
  {
    id: 'wifi', group: 'bench',
    name: t('Update the panel and fetch files over Wi-Fi', 'Panel über WLAN aktualisieren und Dateien holen'),
    // The WI-FI screen. The upload works with no card; the file
    // list then says the card is missing (docs/Screens-setup.md, "Wi-Fi").
    needs: [], src: repo('STATUS.md', 146, 'card files and panel image in a browser'),
  },
  {
    id: 'canupdate', group: 'bench',
    name: t('Update the second board from the panel', 'Die zweite Platine vom Panel aus aktualisieren'),
    needs: [], src: repo('STATUS.md', 148, 'IOmcu firmware update over CAN'),
  },
  {
    id: 'servo', group: 'servo',
    name: t('Move a servo', 'Servo bewegen'),
    needs: [], drives: 'servo', src: repo('STATUS.md', 77, 'Output drivers (PWM, PPM, DShot, bidirectional DShot)'),
  },
  {
    id: 'servotest', group: 'servo',
    name: t('Test a servo automatically', 'Servo automatisch testen'),
    // The test reads the current of the PD mini (docs/Servo.md, line 606).
    needs: ['pdmini'], drives: 'servo', src: repo('docs/Servo.md', 1114, 'the supply feeding the servo: the PD mini'),
  },
  {
    id: 'servocur', group: 'servo',
    name: t('Measure the current of a servo', 'Strom eines Servos messen'),
    needs: ['ina3221'], drives: 'servo', src: repo('STATUS.md', 107, 'Current monitors (INA228, INA3221)'),
  },
  {
    id: 'angle', group: 'servo',
    name: t('Measure the angle of the servo horn', 'Winkel des Servohorns messen'),
    needs: ['as5600'], drives: 'servo', src: repo('STATUS.md', 108, 'Output encoder (AS5600)'),
  },
  {
    // The angle node replaces the AS5600 as the source of the angle: the servo
    // test, the LIMIT RUN, RUDDER, RUDDER AUTO and LIVE read it with ANGLE SOURCE NODE.
    id: 'anglenode', group: 'servo',
    name: t('Measure the angle of a control surface', 'Winkel eines Ruders messen'),
    needs: ['anode'], drives: 'servo',
    src: repo('docs/Nodes-angle.md', 103, 'With ANGLE SOURCE NODE the servo test'),
  },
  {
    id: 'servoprog', group: 'servo',
    name: t('Program a KST or Chaservo servo', 'KST- oder Chaservo-Servo programmieren'),
    // The panel and the IOmcu suffice. The servo is on the programming
    // port. Its supply is the PD mini, where one is there, and CONNECT sets
    // it; else the supply the variant "Servo power" names. SERVO TESTER on
    // SETUP > OUTPUTS is PORT 1, so the other servo functions drive the same pin.
    needs: [], drives: 'servo', forces: { servoPort: 'prog' },
    src: repo(PROGRAMMER, 63, "Connect the servo to one of the IOmcu's programming ports, PROG PORT 1"),
  },
  {
    id: 'esc', group: 'esc',
    name: t('Run a speed controller (ESC) and motor', 'Motorregler (ESC) und Motor ansteuern'),
    needs: [], drives: 'esc', src: repo('STATUS.md', 77, 'Output drivers (PWM, PPM, DShot, bidirectional DShot)'),
  },
  {
    id: 'escpow', group: 'esc',
    name: t('Measure the voltage and current of a speed controller', 'Spannung und Strom eines Motorreglers messen'),
    needs: ['ina228'], drives: 'esc', src: repo('STATUS.md', 107, 'Current monitors (INA228, INA3221)'),
  },
  {
    id: 'stick', group: 'esc',
    name: t('Program a speed controller with throttle stick and beeps', 'Motorregler mit Gasknüppel und Pieptönen programmieren'),
    // The bench powers the ESC from the PD mini. It counts the beeps from the
    // phase tap while the tap's capture runs, else from an INA3221 channel
    // set to SUPPLY in the ESC supply line, and refuses a run with neither.
    // The PD mini current is no beep source: it is read every 100 to 152ms
    // (docs/StickProgramming.md, "Where the beeps come from"). The variant
    // "ESC STICK beeps" names the source and with it the parts.
    needs: ['pdmini'], needsBy: { option: 'stickBeep', parts: { tap: ['sim', 'tap'], ina3221: ['ina3221'] } },
    drives: 'esc', forces: { escPower: 'pd' },
    src: repo('docs/StickProgramming.md', 809, '26 of the 74 profiles are of a kind the engine runs'),
  },
  {
    id: 'tap', group: 'esc',
    name: t('Listen to the beeps of a speed controller', 'Pieptöne eines Motorreglers mithören'),
    needs: ['sim', 'tap'], drives: 'esc', src: repo('STATUS.md', 82, 'Phase tap (ESC tones)'),
  },
  {
    id: 'supply', group: 'bench',
    name: t('Set the supply voltage on the panel', 'Versorgungsspannung am Panel einstellen'),
    needs: ['pdmini'], src: repo('STATUS.md', 106, '[SUPPLY](docs/Screens-bench.md#supply) with the PD mini'),
  },
  {
    id: 'logs', group: 'bench',
    name: t('Save measurements on a card', 'Messungen auf einer Karte speichern'),
    needs: ['sd'], src: repo('STATUS.md', 132, '[LOGS and the logger]'),
  },
  {
    id: 'estop', group: 'bench',
    name: t('Stop with the emergency stop button', 'Mit dem Not-Aus-Taster anhalten'),
    // The docs of the release hold no statement of a run with the button.
    needs: ['estop'], src: guide('stage-5'),
  },
];

// ---------------------------------------------------------------------------
// Rules that add a part. Evaluated in array order, once. A rule reads only
// parts that earlier steps add, so one pass is complete.
// ---------------------------------------------------------------------------

const rules: Rule[] = [
  {
    id: 'esc-pd',
    when: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'pd' }] },
    adds: 'pdmini',
    because: t('ESC power B', 'ESC-Versorgung B'),
    src: guide('wires'),
  },
  {
    id: 'ina-node',
    when: { all: [{ has: 'ina228' }, { opt: 'inaSource', is: 'node' }] },
    adds: 'pnode',
    because: t(`${EN.SET_I228_SRC} NODE`, `${DE.SET_I228_SRC} NODE`),
    src: repo('docs/Screens-setup.md', 1218, 'INA228 source | WIRED, NODE, SERVO NODE | WIRED'),
  },
  {
    id: 'pd-charger',
    when: { has: 'pdmini' },
    adds: 'charger',
    because: same('PD mini'),
    src: guide('also-needed'),
  },
  {
    id: 'pd-tplug',
    when: { has: 'pdmini' },
    adds: 'usbtap',
    because: same('PD mini'),
    src: OWNER,
  },
  {
    id: 'servo-supply',
    when: SERVO_EXTERNAL,
    adds: 'ssup',
    because: same('Servo'),
    src: guide('stage-1'),
  },
  {
    id: 'esc-battery',
    when: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'battery' }] },
    adds: 'batt',
    because: same('ESC'),
    src: guide('wires'),
  },
  {
    id: 'bus-pullups',
    // The pull-ups of an INA228 read by a node sit on the node.
    when: { all: [{ any: [{ all: [{ has: 'ina228' }, { opt: 'inaSource', is: 'wired' }] }, { has: 'as5600' }] }, { not: { has: 'ina3221' } }] },
    adds: 'pull',
    because: t('sensor bus without the INA3221', 'Sensorbus ohne den INA3221'),
    src: guide('wires'),
  },
  {
    // The servo on the V pin of a strip: the jumper V Selector goes to 5V,
    // which feeds the V pins only from the DC input.
    id: 'osoyoo-dc',
    when: SERVO_STRIP,
    adds: 'dcsup',
    because: t('servo on the V pin, jumper on 5V', 'Servo am V-Pin, Jumper auf 5V'),
    src: OSOYOO_SCHEMATIC,
  },
];

// ---------------------------------------------------------------------------
// Checks. Kind 'unknown' states what is not known and what the page does.
// ---------------------------------------------------------------------------

const checks: Check[] = [
  {
    id: 'can-60', kind: 'measure',
    text: t('With all power disconnected, measure between CAN H and CAN L: expect about 60Ω. A reading of 120Ω means that one termination is missing.', 'Trenne alle Versorgungen und miss zwischen CAN H und CAN L. Erwartet werden etwa 60Ω. Ein Messwert von 120Ω bedeutet, dass ein Abschluss fehlt.'),
    when: null, src: guide('notes'),
  },
  {
    id: 'panel-terminals', kind: 'note',
    text: t('Panel: the 4-pin CAN header H11 has the print CAN with L, H, GND and 5V. CAN H, CAN L and GND take wires 1 to 3. The pin 5V is the 5V rail of the board and takes no wire: the panel runs from its USB-C charger. The heartbeat is the pin IO28 of the 12-pin header P3. The 120Ω termination is the resistor H5, soldered at the factory: nothing to set. The slide switch at the print ON OFF sits on ON.', 'Panel: Die 4-polige CAN-Buchse H11 trägt den Aufdruck CAN mit L, H, GND und 5V. CAN H, CAN L und GND bekommen die Drähte 1 bis 3. Der Pin 5V ist die 5-V-Schiene der Platine und bekommt keinen Draht: Das Panel läuft an seinem USB-C-Steckernetzteil. Der Heartbeat ist der Pin IO28 der 12-poligen Buchse P3. Der 120-Ω-Abschluss ist der Widerstand H5, ab Werk eingelötet: nichts einzustellen. Der Schiebeschalter am Aufdruck ON OFF steht auf ON.'),
    when: null, src: P4_SCHEMATIC,
  },
  {
    id: 'same-release', kind: 'note',
    text: t(
      `Both boards run the same release. With different protocol versions the panel shows "${EN.ALERT_MISMATCH}"`,
      `Beide Platinen laufen mit demselben Release. Bei verschiedenen Protokollversionen zeigt das Panel „${DE.ALERT_MISMATCH}“`,
    ),
    when: null, src: repo('docs/Link.md', 168, 'Panel and IOmcu have firmware that does not fit, ARMED is blocked. Update on UPDATES.'),
  },
  {
    id: 'servo-pin', kind: 'note',
    text: t(
      'GPIO 2 for the servo is a proposal of this page. The example of the build guide is GPIO 0. GPIO 0 and GPIO 16 share a compare register, and GPIO 16 carries the sensor bus. Whether the firmware refuses that pair: not stated.',
      'GPIO 2 für das Servo ist ein Vorschlag dieser Seite. Das Beispiel der Bauanleitung ist GPIO 0. GPIO 0 und GPIO 16 teilen sich ein Vergleichsregister, und GPIO 16 trägt den Sensorbus. Ob die Firmware dieses Paar ablehnt: nicht angegeben.',
    ),
    when: SERVO_OUTPUTS, src: repo('docs/DShot.md', 141, 'Six of those pairs are both free on the header the IOmcu offers: GPIO 0 and'),
  },
  {
    id: 'pd-pins', kind: 'note',
    text: t('GPIO 7 (PD mini TX) and GPIO 6 (PD mini RX) come from an owner statement dated 2026-10-11. The firmware default is −1, meaning unwired. Set both pins under SUPPLY → PD MINI.', 'GPIO 7 (PD mini TX) und GPIO 6 (PD mini RX) stammen aus einer Angabe des Projektinhabers vom 2026-10-11. Die Firmware-Vorgabe ist −1 für nicht verdrahtet. Stelle beide Pins unter SUPPLY → PD MINI ein.'),
    when: { has: 'pdmini' }, src: OWNER,
  },
  {
    id: 'pd-shared', kind: 'unknown',
    text: t(
      'Servo and ESC on the one PD mini output at the same time: not stated in the build guide.',
      'Servo und ESC gleichzeitig an dem einen Ausgang des PD mini: in der Bauanleitung nicht angegeben.',
    ),
    when: { all: [{ has: 'servo' }, { has: 'esc' }, { opt: 'escPower', is: 'pd' }] },
    src: PAGE,
  },
  {
    id: 'ina3221-a0', kind: 'note',
    text: t('The INA3221 board is delivered with all A0 bridges open, so its address changes between 0x40 and 0x41. Connect A0 to GND with a solder bridge.', 'Bei der gelieferten INA3221-Platine sind alle A0-Brücken offen. Dadurch wechselt die Adresse zwischen 0x40 und 0x41. Verbinde A0 über eine Lötbrücke mit GND.'),
    when: { has: 'ina3221' }, src: guide('wires'),
  },
  {
    id: 'ina3221-pullups', kind: 'unknown',
    text: t('Pull-ups with the INA3221 on the bus: the sources disagree. The build guide lists none, because the INA3221 board carries 10kΩ pull-ups. docs/FirstRun.md lists 2.2kΩ from SDA and from SCL to 3V3 (pad 36) as well. The drawing follows the build guide. No measurement of the bus at 400kHz is stated.', 'Pull-ups mit dem INA3221 am Bus: Die Quellen widersprechen sich. Die Bauanleitung nennt keine, weil die INA3221-Platine 10-kΩ-Pull-ups trägt. docs/FirstRun.md nennt zusätzlich je 2,2kΩ von SDA und SCL nach 3V3 (Pad 36). Die Zeichnung folgt der Bauanleitung. Eine Messung des Busses bei 400kHz ist nicht angegeben.'),
    when: { has: 'ina3221' }, src: repo('docs/FirstRun.md', 730, '| Pull-ups | 2.2kΩ from SDA and from SCL | 3V3 (pad 36) |'),
  },
  {
    id: 'matek-pullup', kind: 'measure',
    text: t('MATEK board: the pull-up supply is unknown. Power the board with the IOmcu disconnected, then check SDA and SCL against GND. Both must read 3.3V or less.', 'MATEK-Platine: Die Versorgung der Pull-ups ist unbekannt. Versorge die Platine bei getrenntem IOmcu und miss SDA und SCL gegen GND. Beide müssen bei höchstens 3,3V liegen.'),
    when: { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'matek' }, { opt: 'inaSource', is: 'wired' }] },
    src: guide('wires'),
  },
  {
    id: 'ina228-xt90', kind: 'note',
    text: t('INA228 module with XT90 plugs: GND, SDA and SCL on the sensor bus as on the MATEK I2C-INA-BM board, and the same I2C address. The supply is 3.3V from 3V3 (pad 36), not 5V from VBUS (pad 40). This comes from an owner statement of 2026-10-11.', 'INA228-Modul mit XT90-Steckern: GND, SDA und SCL am Sensorbus wie bei der MATEK-I2C-INA-BM-Platine, dieselbe I2C-Adresse. Die Versorgung ist 3,3V von 3V3 (Pad 36), nicht 5V von VBUS (Pad 40). Das stammt aus einer Angabe des Projektinhabers vom 2026-10-11.'),
    when: { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'xt90' }, { opt: 'inaSource', is: 'wired' }] },
    src: OWNER,
  },
  {
    id: 'ina228-xt90-pads', kind: 'note',
    text: t('INA228 module with XT90 plugs: the header has 5 holes with the print L A V G 5. L is SCL, A is SDA, V is the 3.3V supply of the INA228, G is GND. Hole 5 is the 5V output of a regulator that is not fitted: it has no pin and takes no wire. Seen with the header at the bottom, the left plug (shrouded, male pins) is the battery side and the right plug (female) is the ESC side. The upper rail is plus, the lower rail with the shunt is minus, and G connects to the ESC end of the shunt. Plus and minus of the ESC both run through the 2 plugs: no wire joins the minus of the source and the minus of the ESC past the module.', 'INA228-Modul mit XT90-Steckern: Die Leiste hat 5 Löcher mit dem Aufdruck L A V G 5. L ist SCL, A ist SDA, V ist die 3,3-V-Versorgung des INA228, G ist GND. Loch 5 ist der 5-V-Ausgang eines nicht bestückten Reglers: Es hat keinen Pin und bekommt keinen Draht. Mit der Leiste unten gesehen ist der linke Stecker (mit Kragen, Stifte) die Akkuseite und der rechte Stecker (Buchsen) die ESC-Seite. Die obere Schiene ist Plus, die untere Schiene mit dem Shunt ist Minus, und G liegt am ESC-Ende des Shunts. Plus und Minus des ESC laufen beide durch die 2 Stecker: Kein Draht verbindet das Minus der Quelle und das Minus des ESC am Modul vorbei.'),
    when: { all: [{ has: 'ina228' }, { opt: 'ina228Board', is: 'xt90' }] },
    src: OWNER,
  },
  {
    id: 'ina228-xt90-pd', kind: 'unknown',
    text: t(
      'INA228 module with XT90 plugs and ESC power B: G of the module is the ESC end of the shunt and is wired to GND of the IOmcu. A connection between the minus output of the PD mini and GND of the IOmcu is a second path beside the shunt. The share of the ESC current that the sensor reads in this setup is not measured.',
      'INA228-Modul mit XT90-Steckern und ESC-Versorgung B: G des Moduls ist das ESC-Ende des Shunts und liegt an GND des IOmcu. Eine Verbindung zwischen dem Minus-Ausgang des PD mini und GND des IOmcu ist ein zweiter Pfad neben dem Shunt. Der Anteil des ESC-Stroms, den der Sensor in diesem Aufbau misst, ist nicht gemessen.',
    ),
    when: { all: [{ has: 'esc' }, XT90_SHUNT, { opt: 'escPower', is: 'pd' }, { opt: 'inaSource', is: 'wired' }] },
    src: OWNER,
  },
  {
    id: 'as5600-board', kind: 'unknown',
    text: t(
      'AS5600 board: pull-ups on the board are not known. The print of the pin GPO is not confirmed. It is tied to GND.',
      'AS5600-Platine: Die Pull-ups auf der Platine sind nicht bekannt. Der Aufdruck des Pins GPO ist nicht bestätigt. Er liegt an GND.',
    ),
    when: { has: 'as5600' }, src: guide('stage-4'),
  },
  {
    id: 'tap-ground', kind: 'measure',
    text: t('Phase tap: disconnect all power, then measure between ESC supply negative and IOmcu GND (pad 28). Expect near 0Ω. The tap cannot read an opto-isolated ESC input.', 'Phasenabgriff: Trenne alle Versorgungen und miss zwischen dem Minus der ESC-Versorgung und GND des IOmcu (Pad 28). Erwartet werden nahe 0Ω. Bei einem optisch getrennten ESC-Eingang liefert der Abgriff keinen Messwert.'),
    when: { has: 'tap' }, src: guide('tap'),
  },
  {
    id: 'sim-ground', kind: 'note',
    text: t('Do not connect a ground wire from the simulator to the IOmcu. It would form a parallel path to ESC ground and could carry motor current.', 'Verbinde den Simulator nicht über eine Masseleitung mit dem IOmcu. Sie würde einen Parallelpfad zur ESC-Masse bilden und könnte Motorstrom führen.'),
    when: { has: 'sim' }, src: guide('tap'),
  },
  {
    id: 'estop-tabs', kind: 'measure',
    text: t('Emergency stop: 3 tabs in a row, C, NO, NC. The names come from the wiring diagram of the seller, not from a measurement. The 2 outer tabs C and NC conduct while the button is released and open when it is pressed. The middle tab NO stays unconnected. Before use, C to NC reads near 0Ω with the button released and open with the button pressed. No run with the button is stated in the docs.', 'Not-Aus: 3 Lötfahnen in einer Reihe, C, NO, NC. Die Namen stammen aus dem Anschlussbild des Verkäufers, nicht aus einer Messung. Die 2 äußeren Fahnen C und NC leiten, solange der Taster nicht gedrückt ist, und öffnen, wenn er gedrückt wird. Die mittlere Fahne NO bleibt unbeschaltet. Vor dem Einsatz liest C gegen NC nahe 0Ω bei nicht gedrücktem Taster und offen bei gedrücktem Taster. Die Dokumente nennen keinen Lauf mit dem Taster.'),
    when: { has: 'estop' }, src: OWNER,
  },
  {
    id: 'usbtap-v', kind: 'note',
    text: t(
      'T-plug: the V pad carries no wire.',
      'T-Stecker: Das Pad V bekommt keinen Draht.',
    ),
    when: { has: 'usbtap' }, src: OWNER,
  },
  {
    id: 'osoyoo-labels', kind: 'unknown',
    text: t(
      'Osoyoo breakout board: the terminal labels are read from one photo and partly legible. The board is not in the build guide.',
      'Osoyoo-Breakout-Platine: Die Klemmenbeschriftung stammt von einem Foto und ist teilweise lesbar. Die Platine steht nicht in der Bauanleitung.',
    ),
    when: { opt: 'connection', is: 'osoyoo' }, src: photo('05'),
  },
  {
    id: 'osoyoo-terminals', kind: 'note',
    text: t('Osoyoo breakout board: every IO has a strip of 3 pins. From the terminal inward: S, V, G. S joins the pin of the Pico board directly. All V pins of both sides are 1 net. The 3-pin jumper V Selector (print 5V and 3V3) feeds that net from the 5V converter of the DC input or from the 3.3V regulator. An ESC lead goes to S and G only: the V pin in the middle stays free.', 'Osoyoo-Breakout-Platine: Jeder IO hat eine Leiste mit 3 Pins. Von der Klemme nach innen: S, V, G. S liegt direkt am Pin der Pico-Platine. Alle V-Pins beider Seiten sind 1 Netz. Der 3-polige Jumper V Selector (Aufdruck 5V und 3V3) speist dieses Netz aus dem 5-V-Wandler des DC-Eingangs oder aus dem 3,3-V-Regler. Ein ESC-Kabel geht nur an S und G: Der V-Pin in der Mitte bleibt frei.'),
    when: { opt: 'connection', is: 'osoyoo' }, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'strip-esc', kind: 'note',
    text: t(
      'Osoyoo breakout board: the ESC lead uses the S and G pins of the strip at GPIO 5 (print GP5) only. The V pin in the middle carries the voltage of the jumper V Selector and stays free: the plus wire of the ESC lead is connected nowhere.',
      'Osoyoo-Breakout-Platine: Das ESC-Kabel nutzt nur die Pins S und G der Leiste an GPIO 5 (Aufdruck GP5). Der V-Pin in der Mitte führt die Spannung des Jumpers V Selector und bleibt frei: Die Plusader des ESC-Kabels wird nirgends angeschlossen.',
    ),
    when: { all: [{ has: 'esc' }, { opt: 'connection', is: 'osoyoo' }] }, src: OWNER,
  },
  {
    id: 'strip-servo-plus', kind: 'note',
    text: t('Osoyoo breakout board, servo supply other than the strip: the servo lead connects only its signal and GND to the board, at the S pin of the strip at GPIO 2 (print GP2; GPIO 13 with the servo programmer) and a G pin. Its plus wire goes to the servo supply, the external supply or the PD mini, as the drawing shows; with the INA3221 board in the setup it goes to VIN1- of that board, and the supply to VIN1+. The V pin of the strip stays free. All 40 pins labelled V share 1 net fed through the jumper V Selector: a supply on one V pin reaches every strip and the output of the converter or the regulator.', 'Osoyoo-Breakout-Platine, Servoversorgung nicht über die Leiste: Das Servokabel verbindet nur Signal und GND mit der Platine, am S-Pin der Leiste an GPIO 2 (Aufdruck GP2; GPIO 13 mit der Servoprogrammierung) und an einem G-Pin. Seine Plusader geht an die Servoversorgung, die externe Versorgung oder den PD mini, wie die Zeichnung zeigt; mit der INA3221-Platine im Aufbau geht sie an VIN1- dieser Platine und die Versorgung an VIN1+. Der V-Pin der Leiste bleibt frei. Alle 40 mit V beschrifteten Pins bilden 1 Netz, gespeist über den Jumper V Selector: Eine Versorgung an einem V-Pin erreicht jede Leiste und den Ausgang des Wandlers oder des Reglers.'),
    when: { all: [{ has: 'servo' }, { opt: 'connection', is: 'osoyoo' }, { any: [{ has: 'pdmini' }, { opt: 'servoPower', is: 'external' }] }] },
    src: OWNER,
  },
  {
    id: 'servo-external', kind: 'note',
    text: t(
      'Servo supply: a 2S LiPo battery or another external supply that matches the servo. A small servo can run from the bench itself: variant "Servo power", B.',
      'Servoversorgung: ein 2S-LiPo-Akku oder eine andere externe Versorgung, die zum Servo passt. Ein kleines Servo kann von der RCbench selbst laufen: Variante „Servoversorgung“, B.',
    ),
    when: SERVO_EXTERNAL, src: OWNER,
  },
  {
    id: 'prog-target', kind: 'note',
    text: t(`Servo programmer: the servo is on the programming port, GPIO 13 (pad 17), unless another pin is stored for port 1. On the ${EN.OUT_PROG_PORT} 1 entry of SETUP → OUTPUTS, set ${EN.OUT_PORT_TESTER} to PORT 1: with OUTPUTS as target the programmer is locked. The sweep, ${EN.SV_CENTER_BTN}, ${EN.SV_RELEASE}, the hold and the automatic test then drive the same pin when ${EN.OUT_PORT_PWM} on that entry is ${EN.ON}; with ${EN.RDY_TAG_PWM_OFF} the port sends no pulse. A slot of OUTPUTS on GPIO 13 leaves the port without a pin.`, `Servoprogrammierung: Das Servo hängt am Programmierport, GPIO 13 (Pad 17), sofern für Port 1 kein anderer Pin gespeichert ist. Auf dem Eintrag ${DE.OUT_PROG_PORT} 1 von SETUP → OUTPUTS ${DE.OUT_PORT_TESTER} auf PORT 1 stellen: Mit OUTPUTS als Ziel ist der Programmierer gesperrt. Sweep, ${DE.SV_CENTER_BTN}, ${DE.SV_RELEASE}, das Halten und der automatische Test treiben dann denselben Pin, wenn ${DE.OUT_PORT_PWM} auf diesem Eintrag auf ${DE.ON} steht; mit ${DE.RDY_TAG_PWM_OFF} sendet der Port keinen Puls. Ein Slot von OUTPUTS auf GPIO 13 lässt den Port ohne Pin.`),
    when: SERVO_PROG, src: repo(PROGRAMMER, 119, "| SERVO TESTER | **OUTPUTS**, **PORT n** (the entry's port);"),
  },
  {
    id: 'prog-supply-pd', kind: 'note',
    text: t(`Servo programmer with the PD mini: ${EN.KP_CONNECT} switches an output that is off on at the programming voltage, 4.8 to 6.0V in steps of 0.1V, up to 8.4V with ${EN.SV_ROW_HV} on, and at the current limit, 50 to 3000mA. The defaults are 5.0V and 1000mA. An output that is already on runs at the lower of its voltage and the programming voltage and at the lower of the two current limits; ${EN.KP_CONNECT} raises neither. An output that is on under 4.8V is not programmed until it is raised. STOP switches the supply off.`, `Servoprogrammierung mit dem PD mini: ${DE.KP_CONNECT} schaltet einen ausgeschalteten Ausgang mit der Programmierspannung ein, 4,8 bis 6,0V in Schritten von 0,1V, bis 8,4V mit ${DE.SV_ROW_HV} auf ${DE.ON}, und mit der Strombegrenzung, 50 bis 3000mA. Voreingestellt sind 5,0V und 1000mA. Ein Ausgang, der schon an ist, läuft mit der kleineren der beiden Spannungen und der kleineren der beiden Strombegrenzungen; ${DE.KP_CONNECT} erhöht keinen der beiden Werte. Ein Ausgang, der unter 4,8V an ist, wird erst programmiert, wenn er erhöht ist. STOP schaltet die Versorgung ab.`),
    when: { all: [SERVO_PROG, { has: 'pdmini' }] },
    src: repo(PROGRAMMER, 384, '4.8 to 6.0V in 0.1V; up to 8.4V with HV SERVO on'),
  },
  {
    id: 'prog-supply-own', kind: 'note',
    text: t('Servo programmer without the PD mini: the programming voltage and the current limit are stored and not applied. The servo runs from the supply of the variant "Servo power". STOP switches no supply.', 'Servoprogrammierung ohne den PD mini: Programmierspannung und Strombegrenzung werden gespeichert und nicht angewendet. Das Servo läuft an der Versorgung der Variante „Servoversorgung“. STOP schaltet keine Versorgung.'),
    when: { all: [SERVO_PROG, { not: { has: 'pdmini' } }] },
    src: repo(PROGRAMMER, 499, 'Without a PD mini the voltage and the current limit are stored and not'),
  },
  {
    id: 'prog-level', kind: 'unknown',
    text: t('Servo reply level on GPIO 13: not measured; at most 5V and typically 3.3V. GPIO 13 is rated for 5.5V while the IOmcu is powered and 3.63V while unpowered. Power the IOmcu before the servo supply.', 'Pegel der Servoantwort an GPIO 13: nicht gemessen; höchstens 5V und typisch 3,3V. GPIO 13 ist bei versorgtem IOmcu für 5,5V und ohne Versorgung für 3,63V ausgelegt. Schalte den IOmcu vor der Servoversorgung ein.'),
    when: SERVO_PROG, src: repo(PROGRAMMER, 361, 'The level is not measured. GPIO 13 is rated 5.5V while the'),
  },
  {
    id: 'servo-bench-supply', kind: 'note',
    text: t('The bench itself feeds the servo. At the 5V pin of the IOmcu board the servo then draws its current from the supply that also powers the logic. This is prone to problems. At the V pin of the Osoyoo breakout board the source depends on the jumper V Selector. For anything but a small servo use a 2S LiPo battery or another external supply that matches the servo.', 'Die RCbench selbst speist das Servo. Am 5-V-Pin der IOmcu-Platine zieht das Servo seinen Strom dann aus der Versorgung, die auch die Logik speist. Das ist störanfällig. Am V-Pin der Osoyoo-Breakout-Platine hängt die Quelle vom Jumper V Selector ab. Verwende für alle außer kleinen Servos einen 2S-LiPo-Akku oder eine andere externe Versorgung, die zum Servo passt.'),
    when: SERVO_BENCH, src: OWNER,
  },
  {
    id: 'servo-5v-pin', kind: 'unknown',
    text: t('Current limit of the IOmcu 5V pin (VBUS, pad 40): not stated. The maximum current meant by "small servo" is also not stated.', 'Strombelastbarkeit des 5V-Pins der IOmcu-Platine (VBUS, Pad 40): nicht angegeben. Auch der maximale Strom für die Bezeichnung „kleines Servo“ ist nicht angegeben.'),
    when: SERVO_5V_PIN, src: OWNER,
  },
  {
    id: 'strip-jumper', kind: 'note',
    text: t('Osoyoo breakout board, warning: the jumper V Selector sets the voltage of every V pin. Check it before a servo is plugged in. Position 5V gives 5V, but only while a DC supply is connected and the OFF/ON switch is on ON; without it the V pins carry 0V. Position 3V3 feeds the V pins from the 3.3V regulator, which gives 3.3V where the regulator is powered; whether USB alone powers it is not resolved. Set the jumper to 5V for the servo.', 'Osoyoo-Breakout-Platine, Warnung: Der Jumper V Selector stellt die Spannung aller V-Pins. Vor dem Einstecken eines Servos prüfen. Stellung 5V gibt 5V, aber nur, solange eine DC-Versorgung angeschlossen ist und der Schalter OFF/ON auf ON steht; ohne sie führen die V-Pins 0V. Stellung 3V3 speist die V-Pins aus dem 3,3-V-Regler und gibt 3,3V, wo der Regler versorgt ist; ob USB allein ihn versorgt, ist nicht geklärt. Den Jumper für das Servo auf 5V setzen.'),
    when: SERVO_STRIP, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'strip-dc', kind: 'note',
    text: t('Osoyoo breakout board, DC supply: connect exactly 1 supply: at the DC jack, at the VIN terminal or at the 2-pin header H4 (PWRIN and VIN-), never at 2 of them. The vendor states not to use the DC jack and the screw terminal together. The vendor recommends 7 to 12V.', 'Osoyoo-Breakout-Platine, DC-Versorgung: Genau 1 Versorgung anschließen: an der DC-Buchse, an der VIN-Klemme oder am 2-poligen Pfostenverbinder H4 (PWRIN und VIN-), nie an 2 davon. Der Hersteller gibt an, die DC-Buchse und die Schraubklemme nicht zusammen zu verwenden. Der Hersteller empfiehlt 7 bis 12V.'),
    when: SERVO_STRIP, src: OSOYOO_PAGE,
  },
  {
    id: 'strip-measure', kind: 'measure',
    text: t('Osoyoo breakout board, output check: measure the V pin of the strip at GPIO 2 (print GP2) to the G pin of the same strip before the servo is plugged in. Expected per position of the jumper V Selector: 5V with a DC supply connected and the switch on ON, the output of the converter, 5V nominal (its range is in the converter entry); 5V without a DC supply or with the switch on OFF, 0V; 3V3, 3.3V where the regulator is powered (whether USB alone powers it is not resolved).', 'Osoyoo-Breakout-Platine, Ausgangsprüfung: Vor dem Einstecken des Servos den V-Pin der Leiste an GPIO 2 (Aufdruck GP2) gegen den G-Pin derselben Leiste messen. Erwartet je Stellung des Jumpers V Selector: 5V mit angeschlossener DC-Versorgung und Schalter auf ON der Ausgang des Wandlers, 5V nominal (sein Bereich steht im Wandler-Eintrag); 5V ohne DC-Versorgung oder mit Schalter auf OFF 0V; 3V3 3,3V, wo der Regler versorgt ist (ob USB allein ihn versorgt, ist nicht geklärt).'),
    when: SERVO_STRIP, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'strip-feed', kind: 'note',
    text: t('Osoyoo breakout board, feed of the V pins: the jumper V Selector is the 3-pin header H3. Pin 1 is the net 3.3V from the regulator U1, pin 2 is the net VCC, pin 3 is the net VOUT_5V from the converter U9. VCC is the V pin of all 40 strips. The regulator takes its input from VSYS of the Pico board. The converter takes its input from the DC jack, the VIN terminal or the 2-pin header H4 (pin 2 PWRIN, pin 1 VIN-) through the OFF/ON switch. No part joins VOUT_5V to the V pins when the jumper is on 3V3, and none joins VBUS to them when it is on 5V: with the jumper on 5V and no DC supply the V pins carry 0V.', 'Osoyoo-Breakout-Platine, Speisung der V-Pins: Der Jumper V Selector ist der 3-polige Pfostenverbinder H3. Pin 1 ist das Netz 3.3V vom Regler U1, Pin 2 ist das Netz VCC, Pin 3 ist das Netz VOUT_5V vom Wandler U9. VCC ist der V-Pin aller 40 Leisten. Der Regler bezieht seinen Eingang aus VSYS der Pico-Platine. Der Wandler bezieht seinen Eingang aus der DC-Buchse, der VIN-Klemme oder dem 2-poligen Pfostenverbinder H4 (Pin 2 PWRIN, Pin 1 VIN-) über den Schalter OFF/ON. Kein Bauteil verbindet VOUT_5V mit den V-Pins, wenn der Jumper auf 3V3 steht, und keines verbindet VBUS mit ihnen, wenn er auf 5V steht: Mit dem Jumper auf 5V und ohne DC-Versorgung führen die V-Pins 0V.'),
    when: SERVO_STRIP, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'strip-converter', kind: 'note',
    text: t('Osoyoo breakout board, converter chip XL1509, datasheet values of the 5.0V version: input 7 to 40V, output 4.8 to 5.2V at 0.2 to 2A, switching frequency 150kHz (127 to 173kHz), switch current limit 4A, efficiency 82% typical at 12V in and 2A.', 'Osoyoo-Breakout-Platine, Wandler-Chip XL1509, Datenblattwerte der 5,0-V-Version: Eingang 7 bis 40V, Ausgang 4,8 bis 5,2V bei 0,2 bis 2A, Schaltfrequenz 150kHz (127 bis 173kHz), Schaltstromgrenze 4A, Wirkungsgrad typisch 82% bei 12V Eingang und 2A.'),
    when: SERVO_STRIP, src: XL1509_DATASHEET,
  },
  {
    id: 'strip-input', kind: 'note',
    text: t('Osoyoo breakout board, DC input: the input range is set by the board, not by the converter chip. The vendor recommends 7 to 12V and limits the input voltage to 7 to 18V. The vendor rates the output of the board at 5V and 2A, or 3.3V and 500mA.', 'Osoyoo-Breakout-Platine, DC-Eingang: Der Eingangsbereich wird von der Platine bestimmt, nicht vom Wandler-Chip. Der Hersteller empfiehlt 7 bis 12V und begrenzt die Eingangsspannung auf 7 bis 18V. Der Hersteller gibt den Ausgang der Platine mit 5V und 2A oder 3,3V und 500mA an.'),
    when: SERVO_STRIP, src: OSOYOO_PAGE,
  },
  {
    id: 'strip-print', kind: 'note',
    text: t('Osoyoo breakout board, prints: the DC jack reads 7 to 16V and the 2 electrolytic capacitors beside the converter are printed 100uF 16V. A supply above 16V is outside the print and the capacitor rating.', 'Osoyoo-Breakout-Platine, Aufdrucke: Die DC-Buchse trägt den Aufdruck 7 bis 16V, und die 2 Elektrolytkondensatoren neben dem Wandler sind mit 100uF 16V bedruckt. Eine Versorgung über 16V liegt außerhalb des Aufdrucks und der Kondensatorangabe.'),
    when: SERVO_STRIP, src: OSOYOO_PHOTOS,
  },
  {
    id: 'strip-regulator', kind: 'note',
    text: t('Osoyoo breakout board, 3.3V position: the jumper cap sits on the 3V3 side as delivered (osoyoo.com page; osoyoo.store: not stated). The regulator is an ME6210A33M3G according to the vendor. The vendor rates it at 3.3V and 500mA. A servo on the V pin in this position draws from VSYS of the IOmcu board, the supply that also powers the logic, so a servo that draws more than 0.5A is outside the rating of the regulator. For USB alone with no voltage on the V pins, the vendor names a workaround: a Dupont cable from the S pin of the 3.3V row to a V pin. Do not use it for the servo. The S pin of the 3.3V row is the 3V3 pin of the IOmcu board (pad 36), the 3.3V supply of its logic; its current limit is not stated. With the cable in place and the jumper cap on 5V, the 5V of the converter reaches that supply. A cable already in place comes off before the jumper cap goes back on any position.', 'Osoyoo-Breakout-Platine, Stellung 3,3V: Die Jumperkappe sitzt im Lieferzustand auf der Seite 3V3 (Seite osoyoo.com; osoyoo.store: nicht angegeben). Der Regler ist laut Hersteller ein ME6210A33M3G. Der Hersteller gibt ihn mit 3,3V und 500mA an. Ein Servo am V-Pin in dieser Stellung zieht aus VSYS der IOmcu-Platine, der Versorgung, die auch die Logik speist; ein Servo mit mehr als 0,5A liegt damit außerhalb der Angabe des Reglers. Bei USB allein ohne Spannung an den V-Pins nennt der Hersteller als Abhilfe ein Dupont-Kabel vom S-Pin der 3,3-V-Reihe zu einem V-Pin. Für das Servo nicht verwenden. Der S-Pin der 3,3-V-Reihe ist der 3V3-Pin der IOmcu-Platine (Pad 36), die 3,3-V-Versorgung ihrer Logik; seine Strombelastbarkeit ist nicht angegeben. Mit gestecktem Kabel und der Jumperkappe auf 5V erreichen die 5V des Wandlers diese Versorgung. Ein schon gestecktes Kabel kommt ab, bevor die Jumperkappe wieder auf eine Stellung gesteckt wird.'),
    when: SERVO_STRIP, src: OSOYOO_PAGE,
  },
  {
    id: 'strip-parts', kind: 'note',
    text: t(
      'Osoyoo breakout board, other chips: the 5 SN74HC04 hex inverters take the Pico pins as inputs and drive only the LEDs of the IO pins, with their supply at VSYS. They sit neither on the V net nor in the path from S to the terminal: S joins the Pico pin directly and nothing is level-shifted or inverted. The SI2302 (Q3) is an N-channel MOSFET in the lead VIN- of the VIN terminal and of H4 and protects the terminal and H4 only against reverse polarity. The minus of the DC jack is GND directly: the jack has no reverse-polarity protection. A second MOSFET Q1 joins VOUT_5V to VSYS, its gate at VBUS: it passes the converter to VSYS only while no USB voltage is present.',
      'Osoyoo-Breakout-Platine, weitere Chips: Die 5 Sechsfach-Inverter SN74HC04 nehmen die Pico-Pins als Eingänge und treiben nur die LEDs der IO-Pins, ihre Versorgung liegt an VSYS. Sie liegen weder am V-Netz noch im Weg von S zur Klemme: S liegt direkt am Pico-Pin, nichts wird im Pegel gewandelt oder invertiert. Der SI2302 (Q3) ist ein N-Kanal-MOSFET in der Leitung VIN- der VIN-Klemme und von H4 und schützt nur die Klemme und H4 gegen Verpolung. Das Minus der DC-Buchse liegt direkt an GND: Die Buchse hat keinen Verpolschutz. Ein zweiter MOSFET Q1 verbindet VOUT_5V mit VSYS, sein Gate liegt an VBUS: Er gibt den Wandler nur auf VSYS, solange keine USB-Spannung anliegt.',
    ),
    when: { opt: 'connection', is: 'osoyoo' }, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'strip-load', kind: 'note',
    text: t('Osoyoo breakout board, load on a signal pin: each pin carries 1 inverter input of an SN74HC04 as load, leakage up to 1uA and 3 to 10pF (datasheet).', 'Osoyoo-Breakout-Platine, Last an einem Signalpin: Jeder Pin trägt 1 Inverter-Eingang eines SN74HC04 als Last, Leckstrom bis 1uA und 3 bis 10pF (Datenblatt).'),
    when: { opt: 'connection', is: 'osoyoo' }, src: SN74HC04_DATASHEET,
  },
  {
    id: 'strip-level', kind: 'note',
    text: t('Osoyoo breakout board, signal level: the vendor states that the Pico accepts 3.3V I/O only. S of a strip joins the Pico pin directly, so a signal above 3.3V at S reaches the pin. In position 5V the V pin carries 5V, and a device fed from it can drive S above 3.3V.', 'Osoyoo-Breakout-Platine, Signalpegel: Der Hersteller gibt an, dass der Pico nur 3,3-V-Ein- und Ausgänge verträgt. S einer Leiste liegt direkt am Pico-Pin, ein Signal über 3,3V an S erreicht also den Pin. In Stellung 5V führt der V-Pin 5V, und ein davon gespeistes Gerät kann S über 3,3V treiben.'),
    when: { opt: 'connection', is: 'osoyoo' }, src: OSOYOO_PAGE,
  },
  {
    id: 'strip-plug', kind: 'note',
    text: t(
      'Osoyoo breakout board: the servo lead plugs onto the strip at GPIO 2 (print GP2). S carries the signal of wire 7, V the plus of wire 61 and G the GND of wire 8. The plug replaces these 3 wires.',
      'Osoyoo-Breakout-Platine: Das Servokabel steckt auf der Leiste an GPIO 2 (Aufdruck GP2). S führt das Signal von Draht 7, V das Plus von Draht 61 und G das GND von Draht 8. Der Stecker ersetzt diese 3 Drähte.',
    ),
    when: { all: [SERVO_STRIP, SERVO_OUTPUTS, { not: { has: 'ina3221' } }] }, src: OWNER,
  },
  {
    id: 'strip-prog', kind: 'note',
    text: t('Osoyoo breakout board with the servo programmer: the servo lead does not plug onto the strip at GPIO 2 (print GP2) as a whole. S of the lead goes to GPIO 13 by wire 64, the plus and GND go where the drawing shows them. The S pin of the strip at GPIO 2 stays free.', 'Osoyoo-Breakout-Platine mit der Servoprogrammierung: Das Servokabel steckt nicht als Ganzes auf der Leiste an GPIO 2 (Aufdruck GP2). S des Kabels geht über Draht 64 an GPIO 13, Plus und GND gehen dorthin, wo die Zeichnung sie zeigt. Der S-Pin der Leiste an GPIO 2 bleibt frei.'),
    when: { all: [SERVO_STRIP, SERVO_PROG] }, src: OWNER,
  },
  {
    id: 'strip-supply', kind: 'unknown',
    text: t('Osoyoo breakout board: the currents of 2A at 5V and 500mA at 3.3V are vendor values, not measured. The marking of the converter chip is not stated in the schematic; the feedback pin joins the output directly, which fits the fixed 5V version XL1509-5.0. The part number of the MOSFET Q1 is not stated. With USB alone and the jumper on 3V3 the schematic feeds the 3.3V regulator from VSYS, while the product page says the V pins carry no voltage with USB alone and a jumper cap on the selector; which holds is not measured. The stall current of the servo is not stated.', 'Osoyoo-Breakout-Platine: Die Ströme von 2A bei 5V und 500mA bei 3,3V sind Herstellerangaben, nicht gemessen. Die Kennzeichnung des Wandler-Chips steht nicht im Schaltplan; der Feedback-Pin liegt direkt am Ausgang, was zur festen 5-V-Version XL1509-5.0 passt. Die Teilenummer des MOSFET Q1 ist nicht angegeben. Mit USB allein und dem Jumper auf 3V3 speist der Schaltplan den 3,3-V-Regler aus VSYS, während die Produktseite sagt, dass die V-Pins mit USB allein und einer Jumperkappe am Selector keine Spannung führen; was gilt, ist nicht gemessen. Der Blockierstrom des Servos ist nicht angegeben.'),
    when: SERVO_STRIP, src: OSOYOO_PAGE,
  },
  {
    id: 'esc-programming-power', kind: 'unknown',
    text: t(
      `ESC programming: an owner statement of 2026-10-11 says it needs no power source of the bench. docs/StickProgramming.md of release ${VERSION} powers the ESC from the PD mini and counts the beeps from the phase tap or from an INA3221 channel in the ESC supply line, not from the PD mini current. The page follows the document: ESC STICK programming needs the PD mini and one of the two beep sources. What powers an ESC during other programming: not stated.`,
      `ESC-Programmierung: Eine Angabe des Projektinhabers vom 2026-10-11 nennt keine Stromquelle der RCbench als nötig. docs/StickProgramming.md von Release ${VERSION} versorgt den ESC aus dem PD mini und zählt die Pieptöne am Phasenabgriff oder an einem INA3221-Kanal in der ESC-Versorgungsleitung, nicht am Strom des PD mini. Die Seite folgt dem Dokument: Die ESC-STICK-Programmierung braucht den PD mini und eine der beiden Pieptonquellen. Was einen ESC bei anderer Programmierung versorgt: nicht angegeben.`,
    ),
    when: { all: [{ has: 'esc' }, { has: 'pdmini' }, { opt: 'escPower', is: 'pd' }] },
    src: repo('docs/StickProgramming.md', 252, 'it powers the ESC from the supply and'),
  },
  {
    id: 'stick-ina3221', kind: 'note',
    text: t(
      `ESC STICK programming with an INA3221 as the beep source: put the shunt of one channel in the plus line from the PD mini output to the ESC and set the row of that channel to ${EN['watch[13]']} under SETUP → SENSORS. The wiring drawing shows no wire for this. A run without the phase tap or such a channel is refused.`,
      `ESC-STICK-Programmierung mit einem INA3221 als Pieptonquelle: Setze den Shunt eines Kanals in die Plusleitung vom Ausgang des PD mini zum ESC und stelle die Zeile dieses Kanals unter SETUP → SENSORS auf ${DE['watch[13]']}. Die Verdrahtungszeichnung zeigt dafür keinen Draht. Ein Lauf ohne den Phasenabgriff oder einen solchen Kanal wird abgewiesen.`,
    ),
    when: { all: [{ has: 'esc' }, { has: 'pdmini' }, { has: 'ina3221' }, { opt: 'escPower', is: 'pd' }, { opt: 'stickBeep', is: 'ina3221' }] },
    src: repo('docs/StickProgramming.md', 85, 'put the shunt of an INA3221'),
  },
  {
    id: 'node-measure', kind: 'note',
    text: t(
      `The power node is a measurement, not a protection: no limit or trip of the bench reads it, as none reads the wired INA228. With ${EN.SET_I228_SRC} NODE, a run of MOTOR & ESC or ESC STICK ends on the node's dropouts: a gap of up to 300ms without a reading rides, once in 10s; a longer one, or a second one that starts within 10s of the first, switches the bench to SAFE with every output off. The panel refuses ARMED on these screens while no reading came in the last 100ms.`,
      `Das Leistungsmodul dient der Messung, nicht dem Schutz: Keine Grenze und keine Abschaltung der RCbench liest es, so wie keine den verkabelten INA228 liest. Mit ${DE.SET_I228_SRC} NODE endet ein Lauf von MOTOR & ESC oder ESC STICK an den Aussetzern des Moduls: Eine Lücke von bis zu 300ms ohne Messwert wird überbrückt, einmal in 10s; eine längere oder eine zweite, die innerhalb von 10s nach der ersten beginnt, schaltet alle Ausgänge ab. Das Panel verweigert auf diesen Seiten ${DE.BAND_ARMED_MOTOR}, solange in den letzten 100ms kein Messwert kam.`,
    ),
    when: PNODE, src: repo('docs/Nodes.md', 109, 'The power node is a measurement'),
  },
  {
    id: 'node-bind', kind: 'note',
    text: t(
      `On the panel: SETUP > WIRELESS > ${EN.PNODE_ENTRY}. Set ${EN.SET_PNODE_EN} to ${EN.ON} and ${EN.SET_I228_SRC} to NODE, tap ${EN.PNODE_ROW_SCAN} (10s), tap the node and answer ${EN.WLS_BIND}. ${EN.SET_I228_SRC} changes on a SAFE bench only.`,
      `Am Panel: SETUP > WIRELESS > ${DE.PNODE_ENTRY}. Stelle ${DE.SET_PNODE_EN} auf ${DE.ON} und ${DE.SET_I228_SRC} auf NODE, tippe ${DE.PNODE_ROW_SCAN} (10s), tippe das Modul an und antworte mit ${DE.WLS_BIND}. ${DE.SET_I228_SRC} ändert sich nur, wenn Servo und Motor ausgeschaltet sind.`,
    ),
    when: PNODE, src: repo('docs/Screens-setup.md', 1218, 'INA228 source | WIRED, NODE, SERVO NODE | WIRED'),
  },
  {
    id: 'node-matek-shunt', kind: 'note',
    text: t(
      `MATEK board on the node: INA228 with a 200µΩ shunt at address 0x45. ${EN.SET_PNODE_UOHM} on the panel is 200µΩ by default, so the default values fit the board.`,
      `MATEK-Platine am Modul: INA228 mit 200µΩ-Shunt auf Adresse 0x45. ${DE.SET_PNODE_UOHM} am Panel steht werkseitig auf 200µΩ, die Voreinstellung passt also zur Platine.`,
    ),
    when: all(PNODE, MATEK), src: repo('docs/Nodes.md', 163, 'address 0x45'),
  },
  {
    id: 'node-xt90-shunt', kind: 'note',
    text: t(
      `INA228 module with XT90 plugs on a node: the module has the I2C address of the MATEK board (owner statement) and the shunt print 0m50. Set ${EN.SET_PNODE_UOHM} (50 to 10,000µΩ, 200µΩ by default) to 500µΩ on the panel or in the SETUP of the node. Where the software has the row Board, choose XT90 there: voltage and current are then right. Without that row, or with another board chosen, this board shows a quarter of the real voltage and a load with a minus sign. The highest pack voltage it takes is not known. ${EN.NS_TX_ADDR} is AUTO by default and finds 0x40 to 0x4F.`,
      `INA228-Modul mit XT90-Steckern an einem Modul: Das Modul hat dieselbe I2C-Adresse wie die MATEK-Platine (Angabe des Projektinhabers) und den Shunt-Aufdruck 0m50. Stelle ${DE.SET_PNODE_UOHM} (50 bis 10.000µΩ, werkseitig 200µΩ) am Panel oder im SETUP des Moduls auf 500µΩ. Hat die Software die Zeile Platine, wähle dort XT90: Dann stimmen Spannung und Strom. Ohne diese Zeile oder mit einer anderen Platine in der Wahl zeigt diese ein Viertel der echten Spannung und eine Last mit einem Minus. Die höchste Akkuspannung, die sie verträgt, ist nicht bekannt. ${DE.NS_TX_ADDR} steht werkseitig auf AUTO und findet 0x40 bis 0x4F.`,
    ),
    when: all(PNODE, XT90_BOARD), src: OWNER,
  },
  {
    id: 'node-xt90-supply', kind: 'unknown',
    text: t(
      `INA228 module with XT90 plugs on a node: V takes 3.3V from the 3V3 pin of the node's board. The docs name that pin as 3.3V and give no current for it; they state the MATEK board's supply only, and the owner statement gives the module's 3.3V. Header hole 5 has no pin and stays unwired.`,
      `INA228-Modul mit XT90-Steckern an einem Modul: V bekommt 3,3V vom 3V3-Pin der Platine des Moduls. Die Unterlagen nennen diesen Pin als 3,3V und geben keinen Strom an; sie nennen nur die Versorgung der MATEK-Platine, und die Angabe des Projektinhabers nennt die 3,3V des Moduls. Loch 5 der Leiste hat keinen Pin und bleibt unbeschaltet.`,
    ),
    when: all(PNODE, XT90_BOARD), src: OWNER,
  },
  {
    id: 'node-xt90-ground', kind: 'unknown',
    text: t(
      `INA228 module with XT90 plugs on a node: G of the module is the ESC end of the shunt. The docs state the node's GND as G of the MATEK board, the pack's negative, and no GND point for this module. The drawing joins the node's GND to G of the module. Any further link from the pack's negative to the node's GND is a second path beside the shunt; the share of the ESC current the sensor reads then is not measured.`,
      `INA228-Modul mit XT90-Steckern an einem Modul: G des Moduls ist das ESC-Ende des Shunts. Die Unterlagen nennen GND des Moduls als G der MATEK-Platine, das Minus des Packs, und für dieses Modul keinen GND-Punkt. Die Zeichnung legt GND des Moduls an G des Moduls. Jede weitere Verbindung vom Minus des Packs zu GND des Moduls ist ein zweiter Pfad neben dem Shunt; der Anteil des ESC-Stroms, den der Sensor dann misst, ist nicht gemessen.`,
    ),
    when: all(PNODE, XT90_BOARD), src: OWNER,
  },
  {
    id: 'node-matek-rail', kind: 'measure',
    text: t(
      'MATEK board on a node: the supply of its I2C pull-ups is not known. Before the first connect, power the MATEK board alone from 5V, leave SDA and SCL open and measure each against G. Both must read 3.3V or less. A higher reading needs a level shifter: the pins of the node take 3.3V.',
      'MATEK-Platine an einem Modul: Die Versorgung ihrer I2C-Pull-ups ist nicht bekannt. Versorge die MATEK-Platine vor dem ersten Anschluss allein mit 5V, lass SDA und SCL offen und miss beide gegen G. Beide müssen bei höchstens 3,3V liegen. Ein höherer Wert braucht einen Pegelwandler: Die Pins des Moduls vertragen 3,3V.',
    ),
    when: all(PNODE, MATEK), src: repo('docs/Nodes.md', 193, 'Before the first connect'),
  },
  {
    id: 'node-ground', kind: 'note',
    text: t(
      'Ground rule: the node\'s GND is G of the INA228 board, and G is the pack\'s negative. The node has no other wire to the bench. No USB cable on the node while a pack is connected: the cable\'s ground is then the pack\'s negative, and a laptop or the panel on the same USB tree closes a loop through the ESC\'s return. Charge the node with the pack unplugged, or from a power bank with nothing else on it.',
      'Masseregel: GND des Moduls ist G der INA228-Platine, und G ist das Minus des Packs. Das Modul hat keine andere Leitung zur RCbench. Kein USB-Kabel am Modul, solange ein Pack angeschlossen ist: Die Masse des Kabels ist dann das Minus des Packs, und ein Laptop oder das Panel am selben USB-Baum schließt eine Schleife über die Rückleitung des ESC. Lade das Modul bei abgestecktem Pack oder an einer Powerbank, an der sonst nichts hängt.',
    ),
    when: all(PNODE, { any: [ZERO, DISPLAY] }), src: repo('docs/Nodes.md', 204, 'No USB cable on the node'),
  },
  {
    id: 'node-ground-round', kind: 'unknown',
    text: t(
      'The ground rule of the power node is written for the ESP32-C6-Zero and the display node. For this board the docs state none; its GND joins G of the INA228 board as on those two, so the same loop through a USB cable is possible. The board is not named as safe on a USB cable with a pack connected.',
      'Die Masseregel des Leistungsmoduls ist für den ESP32-C6-Zero und das Anzeigemodul geschrieben. Für diese Platine nennen die Unterlagen keine; ihr GND liegt wie bei jenen beiden an G der INA228-Platine, die gleiche Schleife über ein USB-Kabel ist also möglich. Die Platine ist nicht als sicher an einem USB-Kabel mit angeschlossenem Pack genannt.',
    ),
    when: all(PNODE, { any: [ROUND, WS169] }), src: repo('docs/Nodes.md', 204, 'No USB cable on the node'),
  },
  {
    id: 'node-c6zero-bus', kind: 'note',
    text: t(
      'ESP32-C6-Zero: 2.2kΩ from SDA to 3V3 and from SCL to 3V3 sit on the node; the firmware switches the pads\' own pull-ups off. The lead to the INA228 board is 10cm or shorter and the bus runs at 400kHz. SDA is GPIO19, SCL is GPIO18.',
      'ESP32-C6-Zero: 2,2kΩ von SDA an 3V3 und von SCL an 3V3 sitzen am Modul; die Firmware schaltet die eigenen Pull-ups der Pads ab. Die Leitung zur INA228-Platine ist 10cm lang oder kürzer, der Bus läuft mit 400kHz. SDA ist GPIO19, SCL ist GPIO18.',
    ),
    when: all(PNODE, ZERO), src: repo('docs/Nodes.md', 186, 'The lead to the MATEK is 10cm or shorter'),
  },
  {
    id: 'node-c6zero-power', kind: 'note',
    text: t(
      'ESP32-C6-Zero: the cell sits on BAT of the CD42 module, OUT of the module feeds the 5V pin and GND of the board, and the battery divider (200kΩ to GPIO3, 200kΩ and 100nF from GPIO3 to GND) reads the cell. The divider draws 10.5µA at 4.2V, also while the node sleeps. With OUT on the 5V pin nothing feeds back into a USB cable.',
      'ESP32-C6-Zero: Die Zelle liegt an BAT des CD42-Moduls, OUT des Moduls speist den 5V-Pin und GND der Platine, und der Akkuteiler (200kΩ an GPIO3, 200kΩ und 100nF von GPIO3 an GND) liest die Zelle. Der Teiler zieht 10,5µA bei 4,2V, auch während das Modul schläft. Mit OUT am 5V-Pin fließt nichts in ein USB-Kabel zurück.',
    ),
    when: all(PNODE, ZERO), src: repo('docs/Nodes.md', 190, 'The divider draws 10.5µA'),
  },
  {
    id: 'node-cd42', kind: 'unknown',
    text: t(
      'GERUI CD42 module: the light-load shutdown threshold, the quiescent current at the cell and whether KEY or a load starts the boost are not known, and the node\'s sleep load on OUT is not measured. If the module switches OUT off under that load, the node goes dark at its first sleep and only KEY or a charger on VIN, not known which, brings it back.',
      'GERUI-CD42-Modul: Die Abschaltschwelle bei geringer Last, der Ruhestrom an der Zelle und ob KEY oder eine Last den Boost startet sind nicht bekannt, und die Schlaflast des Moduls an OUT ist nicht gemessen. Schaltet das Modul OUT unter dieser Last ab, wird das Modul bei seinem ersten Schlaf dunkel, und nur KEY oder ein Ladegerät an VIN, nicht bekannt welches, holt es zurück.',
    ),
    when: all(PNODE, ZERO), src: repo('docs/Nodes.md', 225, 'light-load auto-shutdown threshold'),
  },
  {
    id: 'node-display-bus', kind: 'note',
    text: t(
      'Display node: touch, the I2C socket and the audio codec share one I2C bus. The board pulls SDA and SCL to 3.3V with 4.7kΩ (R29, R30); the node adds none. SDA is IO16 (socket pin 4), SCL is IO15 (socket pin 3), GND is socket pin 2.',
      'Anzeigemodul: Touch, die I2C-Buchse und der Audio-Codec teilen sich einen I2C-Bus. Die Platine zieht SDA und SCL mit 4,7kΩ (R29, R30) auf 3,3V; das Modul fügt keine hinzu. SDA ist IO16 (Buchsenpin 4), SCL ist IO15 (Buchsenpin 3), GND ist Buchsenpin 2.',
    ),
    when: all(PNODE, DISPLAY), src: repo('docs/Nodes.md', 571, 'The board pulls SDA and SCL to 3.3V with 4.7kΩ'),
  },
  {
    id: 'node-display-socket', kind: 'measure',
    text: t(
      'Display node: the pin order of the I2C socket comes from the schematic\'s text and is unconfirmed on a delivered board (pin 1 VCC3V3, pin 2 GND, pin 3 IIC_SCL, pin 4 IIC_SDA). Before the first connect, measure 3.3V between pins 1 and 2 of the socket.',
      'Anzeigemodul: Die Pinbelegung der I2C-Buchse stammt aus dem Text des Schaltplans und ist auf einer gelieferten Platine nicht bestätigt (Pin 1 VCC3V3, Pin 2 GND, Pin 3 IIC_SCL, Pin 4 IIC_SDA). Miss vor dem ersten Anschluss 3,3V zwischen Pin 1 und 2 der Buchse.',
    ),
    when: all(PNODE, DISPLAY), src: repo('docs/Nodes.md', 587, 'Measure 3.3V between pins 1 and 2'),
  },
  {
    id: 'node-display-power', kind: 'unknown',
    text: t(
      'Display node: a 5V buck converter takes the pack at its connector, before the shunt, and feeds the USB-C socket of the board and the MATEK 5V pin. The model, the input range and the current of the converter are not stated, and its current is not measured. The drawing takes the input from BAT+ of the INA228 board, where the pack plugs in; with no ESC in the setup no pack is drawn and the input has no wire. The node never sleeps and refuses SLEEP; OFF switches it off until RESET or a power cycle.',
      'Anzeigemodul: Ein 5V-Buck-Wandler nimmt das Pack am Anschluss vor dem Shunt und speist die USB-C-Buchse der Platine und den 5V-Pin der MATEK-Platine. Modell, Eingangsbereich und Strom des Wandlers sind nicht angegeben, und sein Strom ist nicht gemessen. Die Zeichnung nimmt den Eingang von BAT+ der INA228-Platine, wo das Pack eingesteckt wird; ohne ESC im Aufbau ist kein Pack gezeichnet, und der Eingang hat keine Leitung. Das Modul schläft nie und verweigert SLEEP; OFF schaltet es bis RESET oder einem Neustart der Versorgung ab.',
    ),
    when: all(PNODE, DISPLAY), src: repo('docs/Nodes.md', 550, 'a 5V buck converter'),
  },
  {
    id: 'node-round-bus', kind: 'unknown',
    text: t(
      `Round node: the INA228 sits on header J7 (pin 1 SCL IO10, pin 2 SDA IO11, pin 3 3.3V, pin 4 GND). The docs name no pull-up of this bus, and the pull-up supply of the INA228 board is checked as for the other boards. The node's ${EN.NS_TX_SCAN} lists the answering addresses of 0x08 to 0x77.`,
      `Rundes Modul: Der INA228 sitzt an der Leiste J7 (Pin 1 SCL IO10, Pin 2 SDA IO11, Pin 3 3,3V, Pin 4 GND). Die Unterlagen nennen keinen Pull-up dieses Busses, und die Versorgung der Pull-ups der INA228-Platine wird wie bei den anderen Platinen geprüft. Der ${DE.NS_TX_SCAN} des Moduls listet die antwortenden Adressen von 0x08 bis 0x77.`,
    ),
    when: all(PNODE, ROUND), src: repo('docs/Nodes-round.md', 46, 'J7 (pin 1 SCL IO10'),
  },
  {
    id: 'node-ws169-bus', kind: 'note',
    text: t(
      '1.69 node: the INA228 shares the I2C bus of the touch controller and the IMU (400kHz) on the pads SCL (IO10) and SDA (IO11). The board pulls both to 3V3 with 2.2kΩ (R1, R2). The pad G is GND.',
      '1.69-Modul: Der INA228 teilt sich den I2C-Bus mit dem Touch-Controller und dem IMU (400kHz) an den Pads SCL (IO10) und SDA (IO11). Die Platine zieht beide mit 2,2kΩ (R1, R2) auf 3V3. Das Pad G ist GND.',
    ),
    when: all(PNODE, WS169), src: WS169_SCHEMATIC,
  },
  {
    id: 'node-matek-supply', kind: 'unknown',
    text: t(
      'MATEK board on the round node or the 1.69 node: the MATEK board needs 4 to 9V, and the docs give these boards a 3.3V pin on the header and no 5V supply for the INA228 board. The drawing holds no wire for the MATEK 5V pin. How the board is supplied on this node is not stated.',
      'MATEK-Platine am runden Modul oder am 1.69-Modul: Die MATEK-Platine braucht 4 bis 9V, und die Unterlagen geben diesen Platinen einen 3,3V-Pin an der Leiste und keine 5V-Versorgung für die INA228-Platine. Die Zeichnung enthält keine Leitung zum 5V-Pin der MATEK-Platine. Wie die Platine an diesem Modul versorgt wird, ist nicht angegeben.',
    ),
    when: all(PNODE, MATEK, { any: [ROUND, WS169] }), src: repo('docs/Nodes-round.md', 46, 'pin 3 3.3V'),
  },
  {
    id: 'node-ws169-charger', kind: 'note',
    text: t(
      `1.69 node: the LiPo cell, type 702030 (380mAh), is on the socket BAT. It stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards; no firmware changes the current. SETUP > ${FRESH.DIAL_N_TILE_BATT} on the node shows the cell in mV.`,
      `1.69-Modul: Die LiPo-Zelle, Typ 702030 (380mAh), sitzt an der Buchse BAT. Sie bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards; keine Firmware ändert den Strom. SETUP > ${FRESH.DIAL_N_TILE_BATT} am Modul zeigt die Zelle in mV.`,
    ),
    when: all(PNODE, WS169), src: WS169_SCHEMATIC,
  },
  {
    id: 'node-role-ws169', kind: 'note',
    text: t(
      `1.69 node: the image starts in the role ${FRESH.NS_TX_R_ANGLE}. Set ${FRESH.DIAL_N_ROLE} to ${FRESH.NS_TX_POWER} in the node's SETUP (${FRESH.DIAL_N_TILE_NODE} tile), or role pwr on its console; the node restarts in the new role.`,
      `1.69-Modul: Das Image startet in der Rolle ${FRESH.NS_TX_R_ANGLE}. Stelle ${FRESH.DIAL_N_ROLE} im SETUP des Moduls (Kachel ${FRESH.DIAL_N_TILE_NODE}) auf ${FRESH.NS_TX_POWER} oder gib role pwr an seiner Konsole ein; das Modul startet in der neuen Rolle neu.`,
    ),
    when: all(PNODE, WS169), src: repo('docs/Nodes.md', 806, 'with the console\'s `role pwr` and'),
  },
  {
    id: 'node-image-c6zero', kind: 'note',
    text: t(
      `Firmware of the ESP32-C6-Zero: rcbench-node-pwr-merged-${VERSION}.bin goes to 0x0 over USB with the pack off the XT60; rcbench-node-pwr-${VERSION}.bin (update kind 2) goes over Bluetooth LE from the panel's ${EN.UPD_PNODE_HEAD} row, with the BOOT key (GPIO9) held 1s on the node.`,
      `Firmware des ESP32-C6-Zero: rcbench-node-pwr-merged-${VERSION}.bin geht über USB nach 0x0, bei abgestecktem Pack am XT60; rcbench-node-pwr-${VERSION}.bin (Update-Art 2) geht über Bluetooth LE von der Zeile ${DE.UPD_PNODE_HEAD} des Panels, mit 1s gehaltener BOOT-Taste (GPIO9) am Modul.`,
    ),
    when: all(PNODE, ZERO), src: repo('docs/Nodes.md', 1028, '| 1, ESP32-C6-Zero |'),
  },
  {
    id: 'node-image-display', kind: 'note',
    text: t(
      `Firmware of the display node: rcbench-node-display-merged-${VERSION}.bin goes to 0x0 over USB with the pack off the XT60; rcbench-node-display-${VERSION}.bin (update kind 4) goes over Bluetooth LE from the panel's ${EN.UPD_DNODE_HEAD} row, with the BOOT key (IO0) held 1s on the node.`,
      `Firmware des Anzeigemoduls: rcbench-node-display-merged-${VERSION}.bin geht über USB nach 0x0, bei abgestecktem Pack am XT60; rcbench-node-display-${VERSION}.bin (Update-Art 4) geht über Bluetooth LE von der Zeile ${DE.UPD_DNODE_HEAD} des Panels, mit 1s gehaltener BOOT-Taste (IO0) am Modul.`,
    ),
    when: all(PNODE, DISPLAY), src: repo('docs/Nodes.md', 1029, '| 2, ES3C28P |'),
  },
  {
    id: 'node-image-round', kind: 'note',
    text: t(
      `Firmware of the round node: rcbench-node-ws185-merged-${VERSION}.bin goes to 0x0 over USB; rcbench-node-ws185-${VERSION}.bin (update kind 6) goes over Bluetooth LE from the panel's ${EN.UPD_WS185_HEAD} row. The image starts in the role ${FRESH.NS_TX_POWER}.`,
      `Firmware des runden Moduls: rcbench-node-ws185-merged-${VERSION}.bin geht über USB nach 0x0; rcbench-node-ws185-${VERSION}.bin (Update-Art 6) geht über Bluetooth LE von der Zeile ${DE.UPD_WS185_HEAD} des Panels. Das Image startet in der Rolle ${FRESH.NS_TX_POWER}.`,
    ),
    when: all(PNODE, ROUND), src: repo('docs/Nodes.md', 1030, '| 3, 1.85 round node |'),
  },
  {
    id: 'node-image-ws169', kind: 'note',
    text: t(
      `Firmware of the 1.69 node: rcbench-node-ws169-merged-${VERSION}.bin goes to 0x0 over USB; rcbench-node-ws169-${VERSION}.bin (update kind 8) goes over Bluetooth LE from the panel's ${EN.UPD_WS169_HEAD} row.`,
      `Firmware des 1.69-Moduls: rcbench-node-ws169-merged-${VERSION}.bin geht über USB nach 0x0; rcbench-node-ws169-${VERSION}.bin (Update-Art 8) geht über Bluetooth LE von der Zeile ${DE.UPD_WS169_HEAD} des Panels.`,
    ),
    when: all(PNODE, WS169), src: repo('docs/Nodes.md', 1135, '`rcbench-node-<build>-merged-<version>.bin`, which'),
  },
  {
    id: 'node-angle-bind', kind: 'note',
    text: t(
      `On the panel: SETUP > WIRELESS > ${EN.ANODE_ENTRY}. Set ${EN.SET_ANODE_EN} to ${EN.ON}, tap ${EN.PNODE_ROW_SCAN} (10s) and bind the node. In the servo functions set ${EN.SVL_ANGLE_SOURCE} to NODE and ${EN.SET_NOD_AXIS} to X or Y. ${EN.RDY_ZERO} is the panel's and is never saved. A run ends as an error with ${EN.SERVO_STR_AB_NODE_SILENT} after 300ms without a frame, and with ${EN.SERVO_STR_AB_NODE_GAPS} on a second gap within 10s.`,
      `Am Panel: SETUP > WIRELESS > ${DE.ANODE_ENTRY}. Stelle ${DE.SET_ANODE_EN} auf ${DE.ON}, tippe ${DE.PNODE_ROW_SCAN} (10s) und binde das Modul. Stelle in den Servofunktionen ${DE.SVL_ANGLE_SOURCE} auf NODE und ${DE.SET_NOD_AXIS} auf X oder Y. ${DE.RDY_ZERO} ist der des Panels und wird nie gespeichert. Ein Lauf endet als Fehler mit ${DE.SERVO_STR_AB_NODE_SILENT} nach 300ms ohne Frame und mit ${DE.SERVO_STR_AB_NODE_GAPS} bei einer zweiten Lücke innerhalb von 10s.`,
    ),
    when: ANODE, src: repo('docs/Nodes-angle.md', 112, 'NODE not answering'),
  },
  {
    id: 'node-angle-mount', kind: 'note',
    text: t(
      'Mounting: the board sits in the printed case with its cell, and the clip holds the case flat on a control surface 2 to 9mm thick (2 to 5mm: lcd185_clip_2_5, 5 to 9mm: lcd185_clip). The angle is wrong while the surface moves and right once it stops; the size of the error is not measured. Under 0.50g of gravity in the plane of an axis (q) the node reads no angle about that axis.',
      'Montage: Die Platine sitzt mit ihrer Zelle im gedruckten Gehäuse, und der Clip hält das Gehäuse flach auf einem Ruder von 2 bis 9mm Dicke (2 bis 5mm: lcd185_clip_2_5, 5 bis 9mm: lcd185_clip). Der Winkel ist falsch, solange sich das Ruder bewegt, und stimmt, sobald es steht; die Größe des Fehlers ist nicht gemessen. Bei weniger als 0,50g Schwerkraft in der Ebene einer Achse (q) liest das Modul um diese Achse keinen Winkel.',
    ),
    when: ANODE, src: repo('docs/Nodes-angle.md', 95, 'a surface moving'),
  },
  {
    id: 'node-angle-calibrate', kind: 'note',
    text: t(
      `${EN.DIAL_N_CALIBRATE} on the node's own screen takes 6 positions of 2s each: ${EN.DIAL_N_FACE_SCREEN_UP}, ${EN.DIAL_N_FACE_SCREEN_DOWN}, ${EN.DIAL_N_FACE_USB_UP}, ${EN.DIAL_N_FACE_USB_DOWN}, ${EN.DIAL_N_FACE_LEFT_UP}, ${EN.DIAL_N_FACE_RIGHT_UP}. The printed calibration plate holds the node, case and clip in each position. The node warms up after power-up: ${EN.DIAL_N_ZERO} waits until the die temperature moves 0.2°C/min or less, at most 10min.`,
      `${DE.DIAL_N_CALIBRATE} auf dem eigenen Bildschirm des Moduls nimmt 6 Lagen von je 2s auf: ${DE.DIAL_N_FACE_SCREEN_UP}, ${DE.DIAL_N_FACE_SCREEN_DOWN}, ${DE.DIAL_N_FACE_USB_UP}, ${DE.DIAL_N_FACE_USB_DOWN}, ${DE.DIAL_N_FACE_LEFT_UP}, ${DE.DIAL_N_FACE_RIGHT_UP}. Die gedruckte Kalibrierplatte hält Modul, Gehäuse und Clip in jeder Lage. Das Modul wärmt sich nach dem Einschalten auf: ${DE.DIAL_N_ZERO} wartet, bis sich die Chiptemperatur höchstens 0,2°C/min ändert, längstens 10min.`,
    ),
    when: ANODE, src: repo('docs/Nodes-round.md', 344, 'CALIBRATE'),
  },
  {
    id: 'node-angle-role', kind: 'note',
    text: t(
      `Round node as angle node: the image starts in the role ${FRESH.NS_TX_POWER}. Set ${FRESH.DIAL_N_ROLE} to ${FRESH.NS_TX_R_ANGLE} in the node's SETUP (${FRESH.DIAL_N_TILE_NODE} tile), or role ang on its console; the node restarts in the new role. Its update image is rcbench-node-ws185-${VERSION}.bin (kind 6), merged image rcbench-node-ws185-merged-${VERSION}.bin for USB; the angle node has no update control on the panel.`,
      `Rundes Modul als Winkelmodul: Das Image startet in der Rolle ${FRESH.NS_TX_POWER}. Stelle ${FRESH.DIAL_N_ROLE} im SETUP des Moduls (Kachel ${FRESH.DIAL_N_TILE_NODE}) auf ${FRESH.NS_TX_R_ANGLE} oder gib role ang an seiner Konsole ein; das Modul startet in der neuen Rolle neu. Sein Update-Image ist rcbench-node-ws185-${VERSION}.bin (Art 6), das Merged-Image rcbench-node-ws185-merged-${VERSION}.bin gilt für USB; für das Winkelmodul hat das Panel keine Update-Taste.`,
    ),
    when: all(ANODE, { opt: 'anodeBoard', is: 'ws185a' }), src: repo('docs/Nodes.md', 811, 'rcbench-node-ws185-<version>.bin'),
  },
  {
    id: 'node-angle-ws169', kind: 'note',
    text: t(
      `1.69 node as angle node: the image starts in the role ${FRESH.NS_TX_R_ANGLE}. The screen lies in landscape, upright with USB-C at the bottom. Its update image is rcbench-node-ws169-${VERSION}.bin (kind 8), merged image rcbench-node-ws169-merged-${VERSION}.bin for USB. The angles are signed for the board's clip; the panel applies ${EN.SET_NOD_SIGN} only.`,
      `1.69-Modul als Winkelmodul: Das Image startet in der Rolle ${FRESH.NS_TX_R_ANGLE}. Der Bildschirm liegt quer, aufrecht mit USB-C unten. Sein Update-Image ist rcbench-node-ws169-${VERSION}.bin (Art 8), das Merged-Image rcbench-node-ws169-merged-${VERSION}.bin gilt für USB. Die Winkel sind für den Clip der Platine vorzeichenbehaftet; das Panel wendet nur ${DE.SET_NOD_SIGN} an.`,
    ),
    when: all(ANODE, { opt: 'anodeBoard', is: 'ws169a' }), src: repo('docs/Nodes-angle.md', 83, 'node\'s mount: '),
  },
  {
    id: 'node-angle-charger', kind: 'note',
    text: t(
      `1.69 node: the LiPo cell, type 702030 (380mAh), is on the socket BAT. It stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards; no firmware changes the current. SETUP > ${FRESH.DIAL_N_TILE_BATT} on the node shows the cell in mV.`,
      `1.69-Modul: Die LiPo-Zelle, Typ 702030 (380mAh), sitzt an der Buchse BAT. Sie bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards; keine Firmware ändert den Strom. SETUP > ${FRESH.DIAL_N_TILE_BATT} am Modul zeigt die Zelle in mV.`,
    ),
    when: all(ANODE, { opt: 'anodeBoard', is: 'ws169a' }), src: WS169_SCHEMATIC,
  },
];

// ---------------------------------------------------------------------------
// Stages, safety notes, the list of what this page does not plan. Build guide wording.
// ---------------------------------------------------------------------------

const stages: Stage[] = [
  { n: 1, title: t('Stage 1: panel and IOmcu', 'Stufe 1: Panel und IOmcu'), src: guide('stage-1') },
  {
    n: 2,
    title: t('Stage 2: PD mini, the bench-controlled power supply', 'Stufe 2: PD mini, das von der RCbench gesteuerte Netzteil'),
    src: guide('stage-2'),
  },
  {
    n: 3,
    title: t('Stage 3: INA3221, servo current from 1ms samples', 'Stufe 3: INA3221, Servostrom aus 1-ms-Abtastwerten'),
    src: guide('stage-3'),
  },
  {
    n: 4,
    title: t(
      "Stage 4: AS5600, the angle of the servo's horn",
      'Stufe 4: AS5600, der Winkel des Servohorns',
    ),
    src: guide('stage-4'),
  },
  { n: 5, title: t('Stage 5: the remaining parts', 'Stufe 5: die übrigen Teile'), src: guide('stage-5') },
];

const safety: Catalogue['safety'] = [
  {
    text: t('<b>Remove the propeller.</b> Screw the motor down or replace it with the motor simulator (stage 5).', '<b>Entferne den Propeller.</b> Schraube den Motor fest oder schließe stattdessen den Motorsimulator an (Stufe 5).'),
    src: guide('safety'),
  },
  {
    text: t('<b>Use one of these ESC power sources:</b> A, the ESC battery, or B, the PD mini output within its limits: 1 to 20V, up to 3A, and at least 0.7V below its input voltage. A set point above the input voltage puts the module into ERR until it is power cycled.', '<b>Verwende eine dieser ESC-Versorgungen:</b> A, den ESC-Akku, oder B, den Ausgang des PD mini innerhalb seiner Grenzen: 1 bis 20V, bis 3A und mindestens 0,7V unter seiner Eingangsspannung. Ein Sollwert über der Eingangsspannung versetzt das Modul in ERR, bis es aus- und wieder eingeschaltet wird.'),
    src: guide('safety'),
  },
  {
    text: t('<b>Never power the ESC from the panel or IOmcu.</b> Keep their 5V and 3.3V pins disconnected from the ESC.', '<b>Versorge den ESC niemals über Panel oder IOmcu.</b> Lass ihre 5V- und 3,3V-Pins vom ESC getrennt.'),
    src: guide('safety'),
  },
  {
    text: t('<b>Connect only signal and ground</b> from the ESC lead to the IOmcu. Leave the center wire (BEC +) disconnected.', '<b>Verbinde nur Signal und Masse</b> des ESC-Kabels mit dem IOmcu. Lass die Mittelader (BEC +) unbeschaltet.'),
    src: guide('safety'),
  },
  {
    text: t(
      '<b>STOP</b> switches the bench to SAFE and every output off, the PD mini output and the carrier\'s 5V for the programming ports included, and latches. A 2s hold on STOP resets it; ARM then takes its own 2s hold. A restart of the panel clears the latch. Leaving MOTOR & ESC or SERVO also switches to SAFE.',
      '<b>STOP</b> schaltet jeden Ausgang ab, auch PD mini und Programmier-5V des Carriers. STOP bleibt gesetzt, bis du STOP 2s hältst; '
      + `${DE.BAND_ARMED_SERVO} und ${DE.BAND_ARMED_MOTOR} brauchen danach ihr eigenes 2s-Halten. Auch ein Panel-Neustart löst STOP. Verlassen von MOTOR & ESC oder SERVO schaltet Motor und Servo ebenfalls aus.`,
    ),
    src: repo('docs/Stop.md', 24, 'OUTPUT ON, PROG 5V ON, a test or a limit run start are refused'),
  },
  {
    text: t(
      '<b>The heartbeat wire is the interlock.</b> Without an edge from the panel for 150ms the IOmcu switches to SAFE. If the IOmcu itself hangs, its watchdog resets it after 500ms. Until then PWM outputs repeat their last pulse, and the PD mini output can stay on for up to 3.5s after the reset when its wiring is saved. No hardware monostable backs this on the bench boards.',
      '<b>Der Heartbeat-Draht ist die Verriegelung.</b> Bleibt die Flanke vom Panel 150ms aus, schaltet der IOmcu alle Ausgänge ab. Hängt der IOmcu, setzt ihn sein Watchdog nach 500ms zurück. Bis dahin wiederholen PWM-Ausgänge ihren letzten Puls; der PD-mini-Ausgang kann danach bis zu 3,5s an bleiben, wenn seine Anschlüsse gespeichert sind. An der RCbench sichert das kein Monoflop ab.',
    ),
    src: repo('docs/Safety.md', 648, 'The monostable is on the carriers of the servo node'),
  },
  {
    text: t(
      '<b>ARM drives the outputs of its screen:</b> MOTOR & ESC the throttle outputs, SERVO the servo outputs. Every pin of an armed role is driven, also without a command. A pin on SERVO PWM rests at 1500µs, which an ESC can take as about half throttle. Assign an ESC only to MOTOR PWM or DShot.',
      `<b>${DE.BAND_ARMED_MOTOR} und ${DE.BAND_ARMED_SERVO} treiben die Ausgänge ihrer Seite:</b> MOTOR & ESC die Gas-Ausgänge, SERVO die Servo-Ausgänge. Jeder Pin einer eingeschalteten Rolle wird getrieben, auch ohne Kommando. Ein Pin mit SERVO PWM ruht bei 1500µs; ein ESC kann das als Halbgas deuten. Ordne einem ESC nur MOTOR PWM oder DShot zu.`,
    ),
    src: repo('docs/Safety.md', 1527, 'A bench in ARMED drives every bound pin of the roles it armed'),
  },
];

const notOnPage: Catalogue['notOnPage'] = [
  {
    id: 'knob',
    text: t(
      'Rotary knob on the panel: the panel reads an MT6701 angle sensor on IO30 (SDA) and IO31 (SCL) of the 12-pin header P3, with 3V3 and GND from the same header.',
      'Drehknopf am Panel: Das Panel liest einen Winkelsensor MT6701 an IO30 (SDA) und IO31 (SCL) der 12-poligen Buchse P3, dazu 3V3 und GND von derselben Buchse.',
    ),
    src: repo('STATUS.md', 139, 'Rotary knob MT6701'),
  },
  {
    id: 'receivers',
    text: t(
      'Receiver: the RECEIVER page of the panel shows the channels of S.BUS, SUMD, CRSF, EX Bus and PPM. Of iBUS and SRXL2 it shows the raw data alone.',
      'Empfänger: Die Seite RECEIVER am Panel zeigt die Kanäle von S.BUS, SUMD, CRSF, EX Bus und PPM. Von iBUS und SRXL2 zeigt sie nur die Rohdaten.',
    ),
    src: repo('STATUS.md', 117, '[RECEIVER](docs/Receivers.md): S.BUS, SUMD, PPM'),
  },
];

// ---------------------------------------------------------------------------
// Pins. The visitor does not choose pins; the data states one per signal.
//
// allowed: the values the firmware offers. 'catalogue' is any GPIO of the
// output catalogue in out_bind.c that is not reserved.
// ---------------------------------------------------------------------------

const pinDefaults: PinDefault[] = [
  { signal: 'heartbeat', gpio: 3, pad: 5, choice: 'fixed', role: 'input', allowed: [3], src: repo(IOMCU_PINS, 96, '#define IOMCU_HEARTBEAT_PIN 3') },
  {
    signal: 'sda', gpio: 16, pad: 21, choice: 'default', role: 'bus',
    // settings_sense_sda_valid(): −1 and the SDA pins whose pair is free.
    allowed: [-1, 0, 4, 6, 14, 16, 18, 20, 26],
    src: repo(SETTINGS_SCHEMA, 146, '[SET_SENSE_SDA] = {'),
  },
  {
    signal: 'scl', gpio: 17, pad: 22, choice: 'default', role: 'bus',
    // SCL follows SDA: the GPIO after it.
    allowed: [-1, 1, 5, 7, 15, 17, 19, 21, 27],
    src: repo(SETTINGS_SCHEMA, 149, '[SET_SENSE_SCL] = {'),
  },
  { signal: 'tap', gpio: 22, pad: 29, choice: 'default', role: 'input', allowed: 'catalogue', src: repo(SETTINGS_SCHEMA, 184, '[SET_TONE_PIN] = {') },
  { signal: 'esc', gpio: 5, pad: 7, choice: 'example', role: 'output', allowed: 'catalogue', src: guide('wires') },
  { signal: 'servo', gpio: 2, pad: 4, choice: 'proposal', role: 'output', allowed: 'catalogue', src: PAGE },
  { signal: 'prog', gpio: 13, pad: 17, choice: 'default', role: 'output', allowed: 'catalogue', src: repo(PROG_PORT, 87, '#define PROG_PORT_DEFAULT_PIN 13u') },
  { signal: 'pd_tx', gpio: 7, pad: 10, choice: 'proposal', role: 'uart', allowed: 'catalogue', src: OWNER },
  { signal: 'pd_rx', gpio: 6, pad: 9, choice: 'proposal', role: 'uart', allowed: 'catalogue', src: OWNER },
];

// ---------------------------------------------------------------------------
// Power sources: what feeds a test object and the logic, with advantages,
// drawbacks and unknowns. `label` is the short name; `text` stands on its
// own. Every other line is one sentence.
//
// The numbers of the PD mini are vendor values. No source states a current
// for the 5V pin or for the V pins of the Osoyoo breakout board.
// ---------------------------------------------------------------------------

const VENDOR = t('Vendor values, not measured.', 'Herstellerangaben, nicht gemessen.');
const OWN_SUPPLY_TEXT = t(
  'GND joins the GND of the bench. The signal comes from the bench. Plus goes to the servo only, through channel 1 of the INA3221 when it is fitted.',
  'GND liegt an GND der RCbench. Das Signal kommt von der RCbench. Plus geht nur an das Servo, über Kanal 1 des INA3221, wenn er eingebaut ist.',
);
const NOT_SET = t('The bench cannot adjust this voltage.', 'Die RCbench kann diese Spannung nicht einstellen.');
const LOGIC_DRAW = t(
  'It draws from the supply that also powers the logic.',
  'Sie zieht aus der Versorgung, die auch die Logik speist.',
);
const LOGIC_PEAK = t(
  'A current peak of the servo can drop the logic voltage and reset the boards.',
  'Eine Stromspitze des Servos kann die Logikspannung einbrechen lassen und die Platinen zurücksetzen.',
);
const ESC_SIGNAL_ONLY = t(
  'The bench gives the ESC signal and ground only.',
  'Die RCbench gibt dem ESC nur Signal und Masse.',
);

const powerSources: PowerSource[] = [
  {
    id: 'usb', feeds: 'logic',
    label: t('USB, 5V, one supply per board', 'USB, 5V, je Platine eine Versorgung'),
    text: t('The panel and the IOmcu each run from their own USB-C cable. The panel is on a charger of at least 3A with a short cable.', 'Panel und IOmcu laufen je an einem eigenen USB-C-Kabel. Das Panel hängt mit kurzem Kabel an einem Steckernetzteil mit mindestens 3A.'),
    volts: { min: 5, max: 5 }, amps: null, basis: null,
    pros: [t('Each board has its own supply.', 'Jede Platine hat ihre eigene Versorgung.')],
    cons: [t('A servo connected to the 5V pin also draws from this supply. The same applies to an Osoyoo V pin with the jumper on 3V3.', 'Ein Servo am 5V-Pin bezieht seinen Strom ebenfalls aus dieser Versorgung. Das gilt auch für einen Osoyoo-V-Pin mit dem Jumper auf 3V3.')],
    unknowns: [
      t('Current the IOmcu board draws: not stated.', 'Strom, den die IOmcu-Platine zieht: nicht angegeben.'),
      t('Current the panel draws: not measured. Waveshare states 3A as the maximum.', 'Strom, den das Panel zieht: nicht gemessen. Waveshare nennt 3A als Maximum.'),
    ],
    when: null, used: { has: 'usb' }, src: guide('also-needed'),
  },
  {
    id: 'copro-5v', feeds: 'servo',
    label: t('5V pin of the IOmcu board (VBUS, pad 40)', '5-V-Pin der IOmcu-Platine (VBUS, Pad 40)'),
    text: t('For a small servo. The plus of the servo goes to VBUS, the 5V of the USB cable of the IOmcu. Signal and GND come from the pads of the IOmcu.', 'Für ein kleines Servo. Das Plus des Servos geht an VBUS, die 5V des USB-Kabels des IOmcu. Signal und GND kommen von den Pads des IOmcu.'),
    volts: { min: 5, max: 5 }, amps: null, basis: null,
    pros: [t('It needs no further part.', 'Sie braucht kein weiteres Teil.')],
    cons: [
      LOGIC_DRAW,
      LOGIC_PEAK,
      t('The voltage is fixed at 5V.', 'Die Spannung liegt fest bei 5V.'),
      t('The bench does not limit the current.', 'Die RCbench begrenzt den Strom nicht.'),
    ],
    unknowns: [t('Current limit of the 5V pin: not stated.', 'Strombelastbarkeit des 5-V-Pins: nicht angegeben.')],
    when: { opt: 'connection', is: 'pads' }, used: SERVO_5V_PIN, src: OWNER,
  },
  {
    id: 'strip-v', feeds: 'servo',
    label: t('V pin of the S V G strip of the Osoyoo breakout board', 'V-Pin der S-V-G-Leiste der Osoyoo-Breakout-Platine'),
    text: t('For a small servo. Every IO of the board has a strip with the pins S, V and G. All V pins are 1 net. The jumper V Selector sets it: position 5V feeds it from the XL1509 converter of the DC input, position 3V3 from the 3.3V regulator. The servo lead plugs onto the strip of its pin.', 'Für ein kleines Servo. Jeder IO der Platine hat eine Leiste mit den Pins S, V und G. Alle V-Pins sind 1 Netz. Der Jumper V Selector stellt es: Stellung 5V speist es aus dem XL1509-Wandler des DC-Eingangs, Stellung 3V3 aus dem 3,3-V-Regler. Das Servokabel steckt auf der Leiste seines Pins.'),
    volts: { min: 3.3, max: 5, steps: [3.3, 5] }, amps: null, basis: VENDOR,
    pros: [
      t('Without the servo programmer and without the INA3221 current sensor the servo plugs straight in.', 'Ohne die Servoprogrammierung und ohne den Stromsensor INA3221 wird das Servo direkt eingesteckt.'),
      t('It needs no soldering.', 'Sie braucht kein Löten.'),
      t('In position 5V the servo draws from the DC input through a converter rated 2A. With USB connected this is not the supply of the logic; without USB voltage the converter also feeds VSYS of the Pico board, and the servo and the logic share the 2A.', 'In Stellung 5V zieht das Servo aus dem DC-Eingang über einen Wandler mit 2A. Mit angeschlossenem USB ist das nicht die Versorgung der Logik; ohne USB-Spannung speist der Wandler auch VSYS der Pico-Platine, und Servo und Logik teilen sich die 2A.'),
    ],
    cons: [
      t('Warning: the jumper needs a check before a servo is plugged in. In position 3V3 the servo gets 3.3V where the regulator is powered; whether USB alone powers it is not resolved.', 'Warnung: Der Jumper muss vor dem Einstecken eines Servos geprüft werden. In Stellung 3V3 bekommt das Servo 3,3V, wo der Regler versorgt ist; ob USB allein ihn versorgt, ist nicht geklärt.'),
      t('As delivered the jumper cap sits on the 3V3 side (osoyoo.com page), so position 5V is a change. Position 5V needs a DC supply of 7 to 12V at the DC jack, the VIN terminal or the header H4, exactly 1 of the three (vendor recommendation; print 7 to 16V, vendor limit 18V, capacitors rated 16V) and the switch on ON; USB does not feed it. Without it the V pins carry 0V. The supply is in the parts list as a modelled part.', 'Im Lieferzustand sitzt die Jumperkappe auf der Seite 3V3 (Seite osoyoo.com), Stellung 5V ist also eine Änderung. Stellung 5V braucht eine DC-Versorgung von 7 bis 12V an der DC-Buchse, der VIN-Klemme oder dem Pfostenverbinder H4, an genau einem der drei Anschlüsse (Herstellerempfehlung; Aufdruck 7 bis 16V, Herstellergrenze 18V, Kondensatoren mit 16V) und den Schalter auf ON; USB speist sie nicht. Ohne sie führen die V-Pins 0V. Die Versorgung steht als modelliertes Teil in der Teileliste.'),
      t('The rating is 2A at 5V and 500mA at 3.3V (vendor values). A stalled servo draws more than that where its stall current is higher; the stall current of the servo is not stated here.', 'Die Angabe lautet 2A bei 5V und 500mA bei 3,3V (Herstellerwerte). Ein blockiertes Servo zieht mehr, wenn sein Blockierstrom höher liegt; der Blockierstrom des Servos steht hier nicht.'),
      t(
        'In position 3V3 the servo draws from VSYS of the IOmcu board, the supply that also powers the logic. A current peak can drop it and reset the boards.',
        'In Stellung 3V3 zieht das Servo aus VSYS der IOmcu-Platine, der Versorgung, die auch die Logik speist. Eine Stromspitze kann sie einbrechen lassen und die Platinen zurücksetzen.',
      ),
      t('The bench does not limit the current.', 'Die RCbench begrenzt den Strom nicht.'),
    ],
    unknowns: [
      t('Available board current: not measured. The 2A and 500mA ratings are vendor values.', 'Verfügbarer Platinenstrom: nicht gemessen. Die Angaben 2A und 500mA stammen vom Hersteller.'),
      t('Whether position 3V3 works with USB alone: the schematic and the product page disagree, not measured.', 'Ob Stellung 3V3 mit USB allein arbeitet: Schaltplan und Produktseite widersprechen sich, nicht gemessen.'),
      t('Stall current of the servo: not stated.', 'Blockierstrom des Servos: nicht angegeben.'),
    ],
    when: { opt: 'connection', is: 'osoyoo' }, used: SERVO_STRIP, src: OSOYOO_SCHEMATIC,
  },
  {
    id: 'pd-servo', feeds: 'servo',
    label: t('PD mini from a USB-C PD charger', 'PD mini an einem USB-C-Steckernetzteil mit PD'),
    text: t('The bench sets the output of the PD mini over a UART. The output stays at least 0.7V below the input voltage. PD: USB Power Delivery.', 'Die RCbench stellt den Ausgang des PD mini über einen UART. Der Ausgang bleibt mindestens 0,7V unter der Eingangsspannung. PD: USB Power Delivery.'),
    volts: { min: 1, max: 20 }, amps: { min: 0.05, max: 3 }, basis: VENDOR,
    pros: [
      t('The bench sets voltage and current limit.', 'Die RCbench stellt Spannung und Strombegrenzung ein.'),
      t('It is separate from the supply of the logic.', 'Sie ist von der Versorgung der Logik getrennt.'),
      t('The automatic servo test reads its current.', 'Der automatische Servotest liest ihren Strom.'),
    ],
    cons: [
      t('Maximum current: 3A.', 'Maximaler Strom: 3A.'),
      t('An incorrect voltage setting can exceed the servo rating.', 'Eine falsch eingestellte Spannung kann den zulässigen Wert des Servos überschreiten.'),
      t('It needs a USB-C PD charger, the T-plug and 3 UART wires.', 'Sie braucht ein USB-C-Steckernetzteil mit PD, den T-Stecker und 3 UART-Drähte.'),
    ],
    unknowns: [],
    when: null, used: { all: [{ has: 'servo' }, { has: 'pdmini' }] }, src: guide('wires'),
  },
  {
    id: 'lipo-2s', feeds: 'servo',
    label: t('2S LiPo battery', '2S-LiPo-Akku'),
    text: t(
      `For a power servo that is rated for it. ${OWN_SUPPLY_TEXT.en}`,
      `Für ein starkes Servo, das dafür ausgelegt ist. ${OWN_SUPPLY_TEXT.de}`,
    ),
    volts: { min: 6, max: 8.4 }, amps: null, basis: null,
    pros: [t('It delivers the stall current of a servo.', 'Er liefert den Blockierstrom eines Servos.')],
    cons: [
      t('It has no current limit: a fuse is advised.', 'Er hat keine Strombegrenzung: Eine Sicherung ist ratsam.'),
      t('It fits only a servo rated for 8.4V.', 'Er passt nur zu einem Servo, das für 8,4V ausgelegt ist.'),
      t('The voltage changes with the state of charge.', 'Die Spannung ändert sich mit dem Ladezustand.'),
      NOT_SET,
    ],
    unknowns: [],
    when: null, used: SERVO_EXTERNAL, choice: 'servo-supply', src: OWNER,
  },
  {
    id: 'own-supply', feeds: 'servo',
    label: t('External supply that matches the servo', 'Externe Versorgung, die zum Servo passt'),
    text: t(
      `A bench supply or a BEC. BEC: battery eliminator circuit. ${OWN_SUPPLY_TEXT.en}`,
      `Ein Labornetzteil oder ein BEC. BEC: Battery Eliminator Circuit. ${OWN_SUPPLY_TEXT.de}`,
    ),
    volts: null, amps: null, basis: null,
    pros: [t('Choose voltage and current limit to suit the servo.', 'Wähle Spannung und Strombegrenzung passend zum Servo.')],
    cons: [t('It is a further device.', 'Sie ist ein weiteres Gerät.'), NOT_SET],
    unknowns: [],
    when: null, used: SERVO_EXTERNAL, choice: 'servo-supply', src: OWNER,
  },
  {
    id: 'esc-battery', feeds: 'esc',
    label: t("A: the ESC's own battery", 'A: eigener Akku des ESC'),
    text: t(
      `${ESC_SIGNAL_ONLY.en} The battery feeds the ESC, through the INA228 when it is fitted.`,
      `${ESC_SIGNAL_ONLY.de} Der Akku speist den ESC, über den INA228, wenn er eingebaut ist.`,
    ),
    volts: null, amps: null, basis: null,
    pros: [t('It delivers the current of a running motor.', 'Er liefert den Strom eines laufenden Motors.')],
    cons: [
      t('The bench controls neither voltage nor current limit.', 'Die RCbench stellt weder Spannung noch Strombegrenzung ein.'),
      t('STOP does not switch it off.', 'STOP schaltet ihn nicht ab.'),
    ],
    unknowns: [],
    when: null, used: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'battery' }] }, src: guide('safety'),
  },
  {
    id: 'pd-esc', feeds: 'esc',
    label: t('B: PD mini from a USB-C PD charger', 'B: PD mini an einem USB-C-Steckernetzteil mit PD'),
    text: t(
      `${ESC_SIGNAL_ONLY.en} The PD mini feeds the ESC. Its output stays at least 0.7V below the input voltage.`,
      `${ESC_SIGNAL_ONLY.de} Der PD mini speist den ESC. Sein Ausgang bleibt mindestens 0,7V unter der Eingangsspannung.`,
    ),
    volts: { min: 1, max: 20 }, amps: { min: 0.05, max: 3 }, basis: VENDOR,
    pros: [
      t('The bench sets voltage and current limit.', 'Die RCbench stellt Spannung und Strombegrenzung ein.'),
      t('STOP switches its output off.', 'STOP schaltet seinen Ausgang ab.'),
      t('ESC STICK programming runs on its output.', 'Die ESC-STICK-Programmierung läuft an seinem Ausgang.'),
    ],
    cons: [
      t('Maximum current: 3A.', 'Maximaler Strom: 3A.'),
    ],
    unknowns: [t(
      'Servo and ESC on the one output at the same time: not stated.',
      'Servo und ESC gleichzeitig an dem einen Ausgang: nicht angegeben.',
    )],
    when: null, used: { all: [{ has: 'esc' }, { opt: 'escPower', is: 'pd' }] }, src: guide('safety'),
  },
];

/** The text each repository anchor of this file names, in the order of the anchors. */
export const ANCHOR_TEXTS: ReadonlyArray<AnchorText> = Object.freeze(anchorTexts);

/** Freezes a value and everything it holds. */
function deepFreeze<T>(value: T): T {
  if (typeof value === 'object' && value !== null && !Object.isFrozen(value)) {
    Object.freeze(value);
    for (const item of Object.values(value)) deepFreeze(item);
  }
  return value;
}

// Frozen: a setup holds records of the catalogue by reference, so a write to
// a setup or to the catalogue throws instead of changing later setups.
/**
 * The data of the bench: parts, pads, wires, functions, checks and safety notes in both languages.
 * Deeply frozen: a write to it throws.
 */
export const CATALOGUE: Catalogue = deepFreeze({
  release: VERSION,
  hashVersion: 1,
  parts,
  pads,
  wires,
  functions,
  rules,
  checks,
  stages,
  safety,
  notOnPage,
  // The heading of the functions that need no part.
  baseFunction: t(
    'No further hardware: panel and IOmcu alone',
    'Ohne weitere Hardware: Panel und IOmcu allein',
  ),
  pinDefaults,
  powerSources,
});
