// Strings of the page in English and German. The start language follows the
// browser; the buttons EN and DE switch it.  The kind of a run is the
// panel's own text (KIND_TEXT, generated from ui_text.def).

import { KIND_TEXT } from './gen/tables.ts';
import { shown } from './reader/bytes.ts';

export type Lang = 'en' | 'de';

const S = {
  title: ['rcbench log viewer', 'rcbench-Log-Viewer'],
  sub: [
    'Plots a run file of the bench: MOTOR, SERVO, SUPPLY, AUTOMATIC TEST and any other CSV file.',
    'Zeigt eine Lauf-Datei des Prüfstands als Grafik: MOTOR, SERVO, SUPPLY, AUTOMATISCHER TEST und jede andere CSV-Datei.',
  ],
  langGroup: ['Language / Sprache', 'Language / Sprache'],
  open: ['OPEN FILE', 'DATEI ÖFFNEN'],
  drop: ['or drop a .CSV file here', 'oder eine .CSV-Datei hier ablegen'],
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
  zoomOut: ['Show twice the time', 'Doppelte Zeit zeigen'],
  zoomIn: ['Show half the time', 'Halbe Zeit zeigen'],
  fit: ['FIT', 'ALLES'],
  plotLabel: [
    'Graph of the run. Arrow keys move the cursor, + and - zoom, 0 shows the whole run.',
    'Grafik des Laufs. Pfeiltasten bewegen den Cursor, + und - zoomen, 0 zeigt den ganzen Lauf.',
  ],
  help: [
    'Point at or tap the graph for the cursor; drag to pan; the mouse wheel zooms around the pointer.',
    'Auf die Grafik zeigen oder tippen setzt den Cursor; Ziehen verschiebt; das Mausrad zoomt um den Zeiger.',
  ],
  gap: ['ROWS MISSING', 'ZEILEN FEHLEN'],
  rowAxis: ['row', 'Zeile'],
  noneChosen: ['No column chosen.', 'Keine Spalte gewählt.'],
  xyRows: [
    'A {kind} file is drawn over its row number: one row a judged position.',
    'Eine {kind}-Datei wird über ihrer Zeilennummer gezeichnet: eine Zeile je gemessener Position.',
  ],
  truncated: ['The file holds more than {n} rows; the first {n} are shown.', 'Die Datei hat mehr als {n} Zeilen; die ersten {n} werden gezeigt.'],
  cutRow: [
    'The file ends inside a row: that last row is left out.',
    'Die Datei endet mitten in einer Zeile: diese letzte Zeile fehlt.',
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

export type Key = keyof typeof S;
export const ALL_KEYS = Object.keys(S) as Key[];
export const strings = (key: Key): readonly [string, string] => S[key];

/** A string with its {placeholders} filled. */
export function t(lang: Lang, key: Key, vars: Record<string, string | number> = {}): string {
  const s = S[key][lang === 'de' ? 1 : 0];
  return s.replace(/\{(\w+)\}/g, (_, k: string) => String(vars[k] ?? `{${k}}`));
}

/** The kind of a run in words, from its preset. */
export function kindText(lang: Lang, preset: string): string {
  const k = preset.startsWith('RUDDR') ? 'RUDDR' : preset;
  const pair = KIND_TEXT[k];
  return pair === undefined ? t(lang, 'otherCsv') : shown(pair[lang === 'de' ? 1 : 0]);
}

/** The page's start language: German for a German browser, else English. */
export const browserLang = (langs: readonly string[]): Lang => (langs[0]?.toLowerCase().startsWith('de') ? 'de' : 'en');
