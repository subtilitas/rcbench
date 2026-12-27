// The page's own sentences around a plane's batch, English and German.  The
// panel's words are in gen/plane_words.ts.  Loaded with the first plane file.

import { WORDS } from '../gen/plane_words.ts';
import type { Words } from '../gen/plane_tables.ts';
import type { Lang } from '../i18n.ts';
import { fill } from '../../../web/shared/lang.ts';

const P = {
  toPlane: ['BACK TO THE BATCH', 'ZURÜCK ZUR SERIE'],
  plane: ['Plane', 'Modell'],
  batch: ['Batch', 'Serie'],
  none: [
    'No plane in these files: there is no plane.csv and no batch_NNN.csv. OPEN FILE opens a run.',
    'Kein Modell in diesen Dateien: Es gibt weder plane.csv noch batch_NNN.csv. DATEI ÖFFNEN öffnet einen Lauf.',
  ],
  noBatch: ['This plane has no batch yet.', 'Dieses Modell hat noch keine Serie.'],
  batchGone: [
    'The last batch of this plane, batch_{n}.csv, is not among the files opened. These are the results plane.csv holds.',
    'Die letzte Serie dieses Modells, batch_{n}.csv, ist nicht unter den geöffneten Dateien. Hier stehen die Ergebnisse aus plane.csv.',
  ],
  newer: [
    '{name} comes from a newer firmware: format {n}. This page reads up to format {max} and shows nothing of it.',
    '{name} kommt von einer neueren Firmware: Format {n}. Diese Seite liest bis Format {max} und zeigt nichts davon.',
  ],
  refused: ['{name} is refused. {why}', '{name} wird nicht gelesen. {why}'],
  needPlane: [
    '{name} is of format 1, which does not say what the plane was. Open plane.csv from the same folder with it.',
    '{name} hat Format 1 und sagt nicht, was für ein Modell es war. Öffne plane.csv aus demselben Ordner mit.',
  ],
  noPlane: [
    'Without plane.csv the page cannot mark a servo or an angle changed since this batch.',
    'Ohne plane.csv kann die Seite nicht zeigen, ob sich seit dieser Serie ein Servo oder ein Ausschlag geändert hat.',
  ],
  summaryCap: ['Left against right', 'Linke gegen rechte Seite'],
  surface: ['Surface', 'Ruder'],
  verdict: [
    'Red: the throw is further off the angle asked than the TOLERANCE of the run. No limit is set for anything else, so a difference stands without a verdict.',
    'Rot: Der Ausschlag liegt weiter vom Soll weg als die TOLERANZ des Laufs. Für alles andere gibt es keinen Grenzwert, deshalb steht ein Unterschied ohne Urteil da.',
  ],
  outOf: ['out of tolerance', 'außerhalb der Toleranz'],
  owedKst: [
    '{name}, {id}: this servo can still hold the values of a run that failed. Before that run they were {a} / {b}. At the panel, RESTORE on SERVO > {page} shows them before it writes them. When the panel offers no RESTORE, set {a} / {b} on that page by hand.',
    '{name}, {id}: In diesem Servo können noch die Werte eines Laufs stehen, der nicht bestanden hat. Vor diesem Lauf waren es {a} / {b}. Am Panel zeigt ZURÜCKSPIELEN unter SERVO > {page} sie an, bevor es sie schreibt. Bietet das Panel kein ZURÜCKSPIELEN an, stelle {a} / {b} dort von Hand ein.',
  ],
  owedHitec: [
    '{name}, {id}: this servo can still hold the values of a run that failed. Before that run they were {a} / {b}. At the panel, RESTORE on SERVO > {page} shows them before it writes them. When the panel offers no RESTORE, load the backup file of that run there under FILES and write it. The report of the run names the file.',
    '{name}, {id}: In diesem Servo können noch die Werte eines Laufs stehen, der nicht bestanden hat. Vor diesem Lauf waren es {a} / {b}. Am Panel zeigt ZURÜCKSPIELEN unter SERVO > {page} sie an, bevor es sie schreibt. Bietet das Panel kein ZURÜCKSPIELEN an, lade dort bei DATEIEN die Backup-Datei dieses Laufs und schreibe sie. Der Bericht des Laufs nennt die Datei.',
  ],
  owedThen: [
    '{name}, {id}: a run of this batch failed and left its values in the servo. Before that run they were {a} / {b}.',
    '{name}, {id}: Ein Lauf dieser Serie hat nicht bestanden und seine Werte im Servo gelassen. Vor diesem Lauf waren es {a} / {b}.',
  ],
  twice: [
    'Two files are {name}: they belong to two planes, or one is a copy. Open the files of one plane, each once.',
    'Zwei Dateien sind {name}: Sie gehören zu zwei Modellen, oder eine ist eine Kopie. Öffne die Dateien eines Modells, jede einmal.',
  ],
  first: ['First at the panel: {name}, {state}.', 'Zuerst am Panel: {name}, {state}.'],
  servosCap: ['Every servo', 'Jedes Servo'],
  noRun: ['{run} is not among the files opened.', '{run} ist nicht unter den geöffneten Dateien.'],
  noRunFolder: [
    'Some runs are not among the files opened. They are in the folder Servos of the card: open the whole card.',
    'Manche Läufe sind nicht unter den geöffneten Dateien. Sie liegen im Ordner Servos der Karte: Öffne die ganze Karte.',
  ],
  noRunPick: [
    'Some runs are not among the files opened. They are in the folder Servos of the card, one folder a servo: pick them together with the batch.',
    'Manche Läufe sind nicht unter den geöffneten Dateien. Sie liegen im Ordner Servos der Karte, ein Ordner je Servo: Wähle sie zusammen mit der Serie aus.',
  ],
  asked: ['Asked', 'Soll'],
  tol: ['tolerance {t}', 'Toleranz {t}'],
} as const satisfies Record<string, Words>;

/** The key of a sentence of the plane page. */
export type PlaneKey = keyof typeof P;
/** The key of a word of the panel that the plane page quotes. */
export type WordKey = keyof typeof WORDS;
/** The sentences of the plane page in English and German, for the tests. */
export const PLANE_TEXTS = P;

const at = (lang: Lang): 0 | 1 => (lang === 'de' ? 1 : 0);

/** A sentence of the page with its {placeholders} filled. */
export const p = (lang: Lang, key: PlaneKey, vars: Record<string, string | number> = {}): string =>
  fill(P[key][at(lang)], vars);

/** A word of the panel; its %s, %u, %03u and %.1f take the arguments in their order. */
export function w(lang: Lang, key: WordKey, ...args: (string | number)[]): string {
  let i = 0;
  return WORDS[key][at(lang)].replace(/%(?:s|0?(\d*)u|\.1f)/g, (f, pad: string | undefined) => {
    const v = args[i++] ?? '';
    return f === '%.1f' ? Number(v).toFixed(1) : String(v).padStart(Number(pad ?? 0), '0');
  });
}

/** One of a pair that is in neither table. */
export const pick = (lang: Lang, words: Words): string => words[at(lang)];
