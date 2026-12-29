// Strings of the page in English and German. The start language follows the
// browser; the buttons EN and DE switch it.  The kind of a run is the
// panel's own text (KIND_TEXT, generated from ui_text.def).

import { PAGE_TEXT } from './gen/page_words.ts';
import { GRAPH_TEXT, KIND_TEXT } from './gen/tables.ts';
import { shown } from './reader/bytes.ts';
import { type Lang, fill, pick } from '../../web/shared/lang.ts';

export { type Lang, browserLang } from '../../web/shared/lang.ts';

const S = {
  ...PAGE_TEXT,
  title: ['rcbench log viewer', 'rcbench-Log-Viewer'],
  sub: [
    'Plots a run file of the bench, or compares up to 4 of one kind: LIMIT RUN, RUDDER AUTO, AUTOMATIC TEST, SERVO, MOTOR, SUPPLY and any other CSV file.',
    'Zeigt eine Lauf-Datei des Prüfstands als Grafik oder vergleicht bis zu 4 einer Art: LIMIT RUN, RUDDER AUTO, AUTOMATISCHER TEST, SERVO, MOTOR, SUPPLY und jede andere CSV-Datei.',
  ],
  langGroup: ['Language / Sprache', 'Language / Sprache'],
  open: ['OPEN FILE', 'DATEI ÖFFNEN'],
  drop: ['or drop files or a folder here', 'oder Dateien oder einen Ordner hier ablegen'],
  openFolder: ['OPEN FOLDER', 'ORDNER ÖFFNEN'],
  planeFolder: [
    'A plane with its batch: OPEN FOLDER, best the whole SD card. Only the files you look at are read.',
    'Ein Modell mit seiner Serie: ORDNER ÖFFNEN, am besten die ganze SD-Karte. Gelesen wird nur, was du ansiehst.',
  ],
  planeFiles: [
    'A plane with its batch: with OPEN FILE, pick plane.csv, batch_NNN.csv and the run files together.',
    'Ein Modell mit seiner Serie: mit DATEI ÖFFNEN plane.csv, batch_NNN.csv und die Lauf-Dateien zusammen wählen.',
  ],
  add: ['ADD FILE', 'DATEI DAZU'],
  addHint: [
    'ADD FILE and a drop with a file open compare: up to 4 files of one kind, file 1 the reference.',
    'DATEI DAZU und Ablegen bei offener Datei vergleichen: bis zu 4 Dateien einer Art, Datei 1 die Referenz.',
  ],
  files: ['Files', 'Dateien'],
  fileRef: ['FILE 1, REFERENCE', 'DATEI 1, REFERENZ'],
  fileN: ['FILE {n}', 'DATEI {n}'],
  toggle: ['Show or hide file {n}', 'Datei {n} zeigen oder ausblenden'],
  remove: ['Remove file {n}', 'Datei {n} entfernen'],
  hidden: ['HIDDEN', 'AUSGEBLENDET'],
  refuseFull: ['A comparison holds 4 files: {name} is not added.', 'Ein Vergleich fasst 4 Dateien: {name} kommt nicht dazu.'],
  refuseKind: ['{name} holds another kind of run.', '{name} enthält eine andere Art von Lauf.'],
  refuseOther: [
    'Only run files of the bench compare: {name} is not added.',
    'Nur Lauf-Dateien des Prüfstands lassen sich vergleichen: {name} kommt nicht dazu.',
  ],
  refuseRead: ['{name}: {why}', '{name}: {why}'],
  refuseUnit: [
    '{name} holds its pulse in {unit}, file 1 in {ref}: the two do not convert.',
    '{name} hat seinen Puls in {unit}, Datei 1 in {ref}: die beiden lassen sich nicht umrechnen.',
  ],
  compareSummary: ['{name}   {files} FILES   {kind}', '{name}   {files} DATEIEN   {kind}'],
  xAxis: ['X AXIS', 'X-ACHSE'],
  xPulse: ['PULSE', 'PULS'],
  matched: ['MATCHED RANGE {lo}-{hi}', 'GEMEINSAMER BEREICH {lo}-{hi}'],
  savePng: ['SAVE PNG', 'PNG SPEICHERN'],
  figCap: ['Figures', 'Kennzahlen'],
  figNote: [
    'Column 1 is the reference; columns 2 to 4 hold the value and its difference to file 1. The table judges nothing.',
    'Spalte 1 ist die Referenz; Spalten 2 bis 4 zeigen den Wert und seinen Unterschied zu Datei 1. Die Tabelle bewertet nichts.',
  ],
  local: [
    'The file is read in this browser. The page uploads nothing.',
    'Die Datei wird in diesem Browser gelesen. Die Seite lädt nichts hoch.',
  ],
  reading: ['Reading {name}', 'Lese {name}'],
  summary: ['{name}   {rows} ROWS   {dur}   {rate}', '{name}   {rows} ZEILEN   {dur}   {rate}'],
  rowsOnly: ['{name}   {rows} ROWS', '{name}   {rows} ZEILEN'],
  otherCsv: ['CSV FILE', 'CSV-DATEI'],
  series: ['Columns', 'Spalten'],
  cursor: ['Cursor', 'Cursor'],
  colName: ['Column', 'Spalte'],
  colValue: ['At the cursor', 'Am Cursor'],
  colMin: ['Min in view', 'Min im Bild'],
  colMax: ['Max in view', 'Max im Bild'],
  colMean: ['Mean in view', 'Mittel im Bild'],
  row: ['ROW {n}', 'ZEILE {n}'],
  left: ['Cursor one row back', 'Cursor eine Zeile zurück'],
  right: ['Cursor one row on', 'Cursor eine Zeile weiter'],
  cursorSet: ['CURSOR: SET B', 'CURSOR: B SETZEN'],
  cursorOff: ['CURSOR: REMOVE B', 'CURSOR: B ENTFERNEN'],
  noSecond: ['The window shows no second row for cursor B.', 'Das Bild zeigt keine zweite Zeile für Cursor B.'],
  moves: ['MOVES', 'BEWEGT'],
  moveOne: ['Move cursor {c}', 'Cursor {c} bewegen'],
  zoomOut: ['Show twice the time', 'Doppelte Zeit zeigen'],
  zoomIn: ['Show half the time', 'Halbe Zeit zeigen'],
  plotLabel: [
    'Graph of the run. Arrow keys move the cursor, + and - zoom, 0 shows the whole run.',
    'Grafik des Laufs. Pfeiltasten bewegen den Cursor, + und - zoomen, 0 zeigt den ganzen Lauf.',
  ],
  help: [
    'Point at or tap the graph for the cursor; drag to pan; the mouse wheel zooms around the pointer. A tap on a file switches it off and on.',
    'Auf die Grafik zeigen oder tippen setzt den Cursor; Ziehen verschiebt; das Mausrad zoomt um den Zeiger. Ein Tippen auf eine Datei blendet sie aus und ein.',
  ],
  noneChosen: ['No column chosen.', 'Keine Spalte gewählt.'],
  truncated: ['The file holds more than {n} rows; the first {n} are shown.', 'Die Datei hat mehr als {n} Zeilen; die ersten {n} werden gezeigt.'],
  cutRow: [
    'The file ends inside a row: that last row is left out.',
    'Die Datei endet mitten in einer Zeile: diese letzte Zeile fehlt.',
  ],
  figRows: ['TABLE takes its figures from rows 1-{used} of {n}, as the panel does.', 'TABLE berechnet seine Kennwerte aus den Zeilen 1-{used} von {n}, wie das Panel.'],
  xyRows: ['The XY graph draws rows 1-{used} of {n}; the rows after them are in no trace.', 'Die XY-Grafik zeichnet die Zeilen 1-{used} von {n}; die Zeilen danach liegen in keiner Spur.'],
  levelUnit: [
    'FREE and THRESHOLD are left out: `{col}` is in {unit}, and `current`, `free` and `threshold` do not convert to one unit.',
    'FREE und THRESHOLD fehlen: `{col}` steht in {unit}, und `current`, `free` und `threshold` lassen sich nicht in eine Einheit umrechnen.',
  ],
  ragged: ['{n} rows have another number of cells than the header.', '{n} Zeilen haben eine andere Zahl Zellen als die Kopfzeile.'],
  longRows: ['{n} rows are longer than 1024 bytes; their cells after the cut read as empty.', '{n} Zeilen sind länger als 1024 Byte; ihre Zellen nach dem Schnitt gelten als leer.'],
  unparsed: ['{n} cells are no number; each shows the value of the row before.', '{n} Zellen sind keine Zahl; jede zeigt den Wert der Zeile davor.'],
  conflict: [
    'The file writes numbers in both the German and the English form; it is read as {conv}.',
    'Die Datei schreibt Zahlen in deutscher und englischer Form; sie wird als {conv} gelesen.',
  ],
  backwards: ['The time column runs backwards: rows are plotted by their number.', 'Die Zeitspalte läuft rückwärts: Zeilen werden nach ihrer Nummer gezeichnet.'],
  convDE: ['German (1.234,5)', 'deutsch (1.234,5)'],
  convEN: ['English (1,234.5)', 'englisch (1,234.5)'],
  err_READ: ['The file cannot be read.', 'Die Datei kann nicht gelesen werden.'],
  err_NO_HEADER: ['The file has no header line.', 'Die Datei hat keine Kopfzeile.'],
  err_NO_ROWS: ['The file has no data rows below the header.', 'Die Datei hat keine Datenzeilen unter der Kopfzeile.'],
  err_NO_NUMERIC: ['The file has no column of numbers.', 'Die Datei hat keine Spalte mit Zahlen.'],
  err_TOO_MANY_COLUMNS: ['The file has more than {n} columns.', 'Die Datei hat mehr als {n} Spalten.'],
  err_OK: ['', ''],
  footer: [
    'The reader follows the panel\'s LOGS: the delimiter, the decimal form and the time column are read from the file.',
    'Der Leser folgt LOGS des Panels: Trennzeichen, Dezimalform und Zeitspalte werden aus der Datei gelesen.',
  ],
} as const satisfies Record<string, readonly [string, string]>;

/** The key of a string of the page. */
export type Key = keyof typeof S;
/** Every string key, for the tests that hold both languages to the same placeholders. */
export const ALL_KEYS = Object.keys(S) as Key[];
/** The English and the German string of a key. */
export const strings = (key: Key): readonly [string, string] => S[key];

/** A string with its {placeholders} filled. */
export function t(lang: Lang, key: Key, vars: Record<string, string | number> = {}): string {
  return fill(pick(S[key], lang), vars);
}

/** The kind of a run in words, from its preset. */
export function kindText(lang: Lang, preset: string): string {
  const k = preset.startsWith('RUDDR') ? 'RUDDR' : preset;
  const pair = KIND_TEXT[k];
  return pair === undefined ? t(lang, 'otherCsv') : shown(pair[lang === 'de' ? 1 : 0]);
}

/** A marker's word or a RUDDER AUTO tab's name, the panel's own text. */
export const graphText = (lang: Lang, key: string): string => shown(GRAPH_TEXT[key]?.[lang === 'de' ? 1 : 0] ?? key);
