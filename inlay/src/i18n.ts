// Strings of the page in English and German.  The start language follows the
// browser; the buttons EN and DE switch it.

import { type Lang, fill, pick } from '../../web/shared/lang.ts';

export { type Lang, browserLang } from '../../web/shared/lang.ts';

const S = {
  title: ['rcbench inlay creator', 'rcbench-Inlay-Creator'],
  sub: [
    'Designs the inlay of a transport box for the bench and its nodes: a slab of foam or TPU with a pocket for each device. Exports STEP and STL.',
    'Entwirft die Einlage einer Transportbox für den Bench und seine Module: eine Platte aus Schaumstoff oder TPU mit einer Tasche je Gerät. Exportiert STEP und STL.',
  ],
  langGroup: ['Language / Sprache', 'Language / Sprache'],
  local: [
    'The design stays in this browser and in the link. The page uploads nothing.',
    'Der Entwurf bleibt in diesem Browser und im Link. Die Seite lädt nichts hoch.',
  ],
  boxHead: ['1. Box inner size', '1. Innenmaß der Box'],
  width: ['Width (mm)', 'Breite (mm)'],
  length: ['Length (mm)', 'Länge (mm)'],
  height: ['Height (mm)', 'Höhe (mm)'],
  floor: ['Pocket floor, least (mm)', 'Taschenboden, mindestens (mm)'],
  wall: ['Wall, least (mm)', 'Steg, mindestens (mm)'],
  boxHint: [
    'The slab is as high as the box. A pocket is as deep as its device is tall and leaves at least the floor. The wall is the least material between two pockets and between a pocket and the box edge.',
    'Die Platte ist so hoch wie die Box. Eine Tasche ist so tief wie ihr Gerät hoch ist und lässt mindestens den Boden stehen. Der Steg ist das Mindestmaterial zwischen zwei Taschen und zwischen Tasche und Boxrand.',
  ],
  elsHead: ['2. Elements', '2. Elemente'],
  elsHint: [
    'Choose how many of each element the inlay holds. A pocket follows the device\'s outline from above, 0.5mm wider on every side.',
    'Wähle, wie viele von jedem Element die Einlage aufnimmt. Eine Tasche folgt der Umrisslinie des Geräts von oben, an jeder Seite 0,5mm weiter.',
  ],
  goneOne: ['1 element is no longer in the catalogue and was left out: {names}', '1 Element ist nicht mehr im Katalog und wurde weggelassen: {names}'],
  goneMany: ['{n} elements are no longer in the catalogue and were left out: {names}', '{n} Elemente sind nicht mehr im Katalog und wurden weggelassen: {names}'],
  less: ['One less {name}', 'Ein {name} weniger'],
  more: ['One more {name}', 'Ein {name} mehr'],
  count: ['Count of {name}', 'Anzahl {name}'],
  sizeLine: ['{w} x {l} x {h}mm', '{w} x {l} x {h}mm'],
  source: ['Includes and source', 'Enthält und Quelle'],
  freeLine: ['size is set when arranging', 'Maß wird beim Anordnen gesetzt'],
  rect: ['Rectangle (charger, servo, cable)', 'Rechteck (Lader, Servo, Kabel)'],
  circle: ['Circle (round part)', 'Kreis (rundes Teil)'],
  arrange: ['ARRANGE', 'ANORDNEN'],
  needOne: ['Choose at least one element.', 'Wähle mindestens ein Element.'],
  total: ['{n} elements', '{n} Elemente'],
  back: ['BACK TO SETUP', 'ZURÜCK ZUM ANFANG'],
  exportStep: ['STEP', 'STEP'],
  exportStl: ['STL', 'STL'],
  stage: ['Top view of the box and the tray of elements. Drag an element into the box; the arrow keys move the chosen one by 1mm, with Shift by 10mm; R turns it by 90 degrees.', 'Draufsicht auf die Box und die Ablage der Elemente. Zieh ein Element in die Box; die Pfeiltasten bewegen das gewählte um 1mm, mit Umschalt um 10mm; R dreht es um 90 Grad.'],
  tray: ['TRAY', 'ABLAGE'],
  boxLabel: ['{w} x {l}mm', '{w} x {l}mm'],
  propHead: ['Element', 'Element'],
  none: ['Choose an element: click or tap it.', 'Wähle ein Element: anklicken oder antippen.'],
  inTray: ['In the tray: drag it into the box or place it.', 'In der Ablage: zieh es in die Box oder setz es ein.'],
  place: ['PLACE IN BOX', 'IN DIE BOX SETZEN'],
  toTray: ['BACK TO TRAY', 'ZURÜCK IN DIE ABLAGE'],
  x: ['X (mm)', 'X (mm)'],
  y: ['Y (mm)', 'Y (mm)'],
  rot: ['Rotation (degrees)', 'Drehung (Grad)'],
  turnLeft: ['-90', '-90'],
  turnRight: ['+90', '+90'],
  turnLeftLabel: ['Turn by -90 degrees', 'Um -90 Grad drehen'],
  turnRightLabel: ['Turn by +90 degrees', 'Um +90 Grad drehen'],
  depth: ['Depth (mm)', 'Tiefe (mm)'],
  depthHint: [
    'Device height {h}mm; at most {max}mm (box height less the floor).',
    'Gerätehöhe {h}mm; höchstens {max}mm (Boxhöhe abzüglich Boden).',
  ],
  depthShallow: ['The device stands {d}mm out of the pocket.', 'Das Gerät ragt {d}mm aus der Tasche.'],
  depthReset: ['AS DEEP AS THE DEVICE', 'SO TIEF WIE DAS GERÄT'],
  refHint: [
    'X and Y are the center of the footprint, from the box\'s lower-left inner corner. The element turns about it.',
    'X und Y sind die Mitte der Grundfläche, von der linken unteren Innenecke der Box. Das Element dreht sich darum.',
  ],
  fw: ['Width (mm)', 'Breite (mm)'],
  fd: ['Diameter (mm)', 'Durchmesser (mm)'],
  fl: ['Length (mm)', 'Länge (mm)'],
  fh: ['Height (mm)', 'Höhe (mm)'],
  remove: ['REMOVE', 'ENTFERNEN'],
  checksHead: ['Checks', 'Prüfungen'],
  noElements: ['No element is in the box: nothing to export.', 'Kein Element liegt in der Box: nichts zu exportieren.'],
  tooTall: ['A pocket is deeper than the box allows: it is cut to {max}mm.', 'Eine Tasche ist tiefer als die Box erlaubt: sie wird auf {max}mm gekürzt.'],
  allGood: ['{n} pockets in the box. No problem found.', '{n} Taschen in der Box. Kein Problem gefunden.'],
  inTrayLeft: ['{n} elements wait in the tray and are not exported.', '{n} Elemente warten in der Ablage und werden nicht exportiert.'],
  issueOutside: ['{a} reaches outside the box.', '{a} ragt aus der Box heraus.'],
  issueOverlap: ['{a} and {b} overlap.', '{a} und {b} überlappen sich.'],
  issueWall: ['The wall between {a} and {b} is {mm}mm; the least is {min}mm.', 'Der Steg zwischen {a} und {b} ist {mm}mm; mindestens {min}mm.'],
  issueEdge: ['The wall between {a} and the box edge is {mm}mm; the least is {min}mm.', 'Der Steg zwischen {a} und dem Boxrand ist {mm}mm; mindestens {min}mm.'],
  exportFailed: ['The {kind} file could not be written: {why}', 'Die {kind}-Datei konnte nicht geschrieben werden: {why}'],
  exportBlocked: ['Export is off until the problems are solved.', 'Der Export ist gesperrt, bis die Probleme gelöst sind.'],
  plan: ['Plan of the box with its elements', 'Plan der Box mit ihren Elementen'],
  element: ['Element {n}: {name}', 'Element {n}: {name}'],
  stageTouch: [
    'Tap an element to choose it, then drag it. Drag the empty plan or use two fingers to move the plan; pinch to zoom.',
    'Tippe ein Element an, um es zu wählen, und zieh es dann. Zieh den leeren Plan oder nimm zwei Finger, um den Plan zu verschieben; spreize zum Zoomen.',
  ],
  trayHead: ['Elements waiting in the tray', 'Elemente in der Ablage'],
  chipLabel: ['Put {name} in the box', '{name} in die Box legen'],
  trayEmpty: ['All elements are in the box.', 'Alle Elemente liegen in der Box.'],
  zoomIn: ['Zoom in', 'Vergrößern'],
  zoomOut: ['Zoom out', 'Verkleinern'],
  zoomFit: ['Show the whole box', 'Ganze Box zeigen'],
  sheetClose: ['Close the element pane', 'Elementfenster schließen'],
  stepDec: ['Decrease {name}', '{name} verringern'],
  stepInc: ['Increase {name}', '{name} erhöhen'],
  statusOk: ['OK', 'OK'],
  statusEmpty: ['Empty', 'Leer'],
  statusProblems: ['{n} problems', '{n} Probleme'],
  statusProblem: ['1 problem', '1 Problem'],
  statusLabel: ['Checks: {s}. Show the list.', 'Prüfungen: {s}. Liste zeigen.'],
  fingerHead: ['Finger holes', 'Griffmulden'],
  fingerCount: ['Holes (0 to 2)', 'Anzahl (0 bis 2)'],
  fingerDia: ['Hole diameter (mm)', 'Durchmesser (mm)'],
  fingerAngle1: ['Hole 1 angle (degrees)', 'Mulde 1, Winkel (Grad)'],
  fingerAngle2: ['Hole 2 angle (degrees)', 'Mulde 2, Winkel (Grad)'],
  fingerReset: ['DEFAULT FINGER HOLES', 'STANDARD-GRIFFMULDEN'],
  fingerHint: [
    'A hole is round, as deep as the pocket, with its center on the device outline. The angle runs counter-clockwise from the right side of the element, in its own frame; the holes turn with it. Default: the middle of the two long sides.',
    'Eine Mulde ist rund, so tief wie die Tasche, ihre Mitte liegt auf dem Umriss des Geräts. Der Winkel läuft gegen den Uhrzeigersinn von der rechten Seite des Elements, in dessen eigenem Bezug; die Mulden drehen sich mit. Standard: die Mitte der beiden langen Seiten.',
  ],
  footer: [
    'Pocket outlines come from the CAD models of the repository; the files are written in the browser. STEP: one solid of planar faces, AP214, mm. STL: binary, mm.',
    'Die Taschenumrisse stammen aus den CAD-Modellen des Repositories; die Dateien werden im Browser geschrieben. STEP: ein Körper aus ebenen Flächen, AP214, mm. STL: binär, mm.',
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
