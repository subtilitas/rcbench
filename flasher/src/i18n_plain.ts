// Strings of the short path in English and German: the first screen, and the
// panel and the IOmcu in simple mode. Everyday words for a reader who has
// never put software on a board; no name of a protocol, a file format or a
// chip register. The technical text of i18n.ts stands folded below them.

import type { Lang } from './i18n.ts';
import { fill, pick } from '../../web/shared/lang.ts';

const P = {
  intro1: [
    'Your RCbench gets its software here. You install nothing on the computer and you program nothing: plug in a cable, click, wait.',
    'Hier bekommt deine RCbench ihre Software. Am PC musst du nichts installieren, und programmieren musst du auch nichts: Kabel einstecken, anklicken, warten.',
  ],
  intro2: [
    'You do this once per board: first the panel, then the RP2350-CAN. Later the panel fetches new versions over Wi-Fi and passes the RP2350-CAN its part.',
    'Das machst du einmal für jede Platine: zuerst für das Panel, dann für das RP2350-CAN. Später holt sich das Panel neue Versionen über WLAN und gibt dem RP2350-CAN seinen Teil weiter.',
  ],
  intro3: [
    'You need a computer with Chrome or Edge and a USB-C cable that also carries data. Firefox and Safari cannot do it.',
    'Du brauchst einen Computer mit Chrome oder Edge und ein USB-C-Kabel, das auch Daten überträgt. Firefox und Safari können es nicht.',
  ],
  tech: ['Technical details', 'Technische Details'],
  noBrowser: [
    'This browser cannot put software on a board. Open this page in Chrome or Edge on a computer.',
    'Dieser Browser kann keine Software auf eine Platine spielen. Öffne diese Seite am Computer mit Chrome oder Edge.',
  ],

  // The IOmcu's board step: what the module sits on.
  qSits: ['What does your RP2350-CAN sit on?', 'Worauf sitzt dein RP2350-CAN?'],
  recommended: ['recommended', 'empfohlen'],
  'bsub_iomcu-rbmod': [
    'The carrier is the circuit board that you solder the modules of the RCbench onto. There is only this one choice for it.',
    'Der Carrier ist die Grundplatine, auf die du die Module der RCbench lötest. Für ihn gibt es nur diese eine Auswahl.',
  ],
  bsub_iomcu: [
    'You connected the RP2350-CAN with single wires, without a carrier.',
    'Du hast das RP2350-CAN mit einzelnen Drähten angeschlossen, ohne Carrier.',
  ],
  'bsub_iomcu-rsn9': [
    'A board of its own with a chip of its own. RCbench does not need it.',
    'Eine eigene Platine mit eigenem Chip. Die RCbench braucht sie nicht.',
  ],

  noneYet: ['This page has no software for this board yet.', 'Für diese Platine hat die Seite noch keine Software.'],

  // Connect.
  tConnect_panel: ['Connect the panel', 'Panel verbinden'],
  tConnect_iomcu: ['Connect the RP2350-CAN', 'RP2350-CAN verbinden'],
  panel1: [
    'Plug the USB cable into the panel and into the computer. The panel has 2 USB-C sockets and both work.',
    'Stecke das USB-Kabel in das Panel und in den Computer. Das Panel hat 2 USB-C-Buchsen, beide gehen.',
  ],
  panel2: [
    'Press CONNECT. The browser opens a small window and asks which device it may use.',
    'Drücke VERBINDEN. Der Browser öffnet ein kleines Fenster und fragt, welches Gerät er benutzen darf.',
  ],
  panel3: [
    'Click the entry of the panel there and confirm. If there are several, unplug the panel: the entry that disappears is the panel. Plug it in again and click that entry.',
    'Klicke dort den Eintrag des Panels an und bestätige. Stehen mehrere da, zieh das Kabel des Panels ab: Der Eintrag, der verschwindet, ist das Panel. Stecke es wieder ein und klicke diesen Eintrag an.',
  ],
  panelEmpty: [
    'Is the window empty? Take the other USB-C socket of the panel and a cable that also carries data. A cable that only charges does not work.',
    'Das Fenster ist leer? Nimm die andere USB-C-Buchse des Panels und ein Kabel, das auch Daten überträgt. Ein reines Ladekabel geht nicht.',
  ],
  'power_iomcu-rbmod': [
    'Unplug the charger and the panel from the carrier. The supply voltage now comes over the USB cable from the computer.',
    'Zieh das Ladegerät und das Panel vom Carrier ab. Die Versorgungsspannung kommt jetzt über das USB-Kabel vom Computer.',
  ],
  power_iomcu: [
    'Unplug the charger of the RCbench. The supply voltage now comes over the USB cable from the computer.',
    'Zieh das Ladegerät der RCbench ab. Die Versorgungsspannung kommt jetzt über das USB-Kabel vom Computer.',
  ],
  iomcu1: [
    'Find the buttons BOOT and RESET on the RP2350-CAN. Both sit near the USB-C socket, and the name is printed beside each.',
    'Suche auf dem RP2350-CAN die Tasten BOOT und RESET. Beide sitzen bei der USB-C-Buchse, und der Name steht daneben.',
  ],
  iomcu2: [
    'Plug the cable into the computer and fully into the RP2350-CAN. Then hold BOOT down, press RESET briefly and let go of BOOT. This way the board waits for its software. If a window with the drive RP2350 opens, close it.',
    'Stecke das Kabel in den Computer und ganz in das RP2350-CAN. Halte dann BOOT gedrückt, drücke kurz RESET und lass BOOT los. So wartet die Platine auf ihre Software. Geht ein Fenster mit dem Laufwerk RP2350 auf, schließe es.',
  ],
  iomcu3: [
    'Press CONNECT. If the browser asks in a small window which device it may use, click the entry with RP2350 and confirm.',
    'Drücke VERBINDEN. Fragt der Browser in einem kleinen Fenster, welches Gerät er benutzen darf, klicke den Eintrag mit RP2350 an und bestätige.',
  ],
  iomcuEmpty: [
    'Is the window empty? Then the board did not see the BOOT button. Leave the cable plugged in, hold BOOT down, press RESET briefly and let go of BOOT. If it stays empty, take a cable that also carries data.',
    'Das Fenster ist leer? Dann hat die Platine die BOOT-Taste nicht bemerkt. Lass das Kabel stecken, halte BOOT gedrückt, drücke kurz RESET und lass BOOT los. Bleibt es leer, nimm ein Kabel, das auch Daten überträgt.',
  ],
  linux: [
    'On Linux the browser needs access rights for this; Technical details names them.',
    'Unter Linux braucht der Browser dafür Zugriffsrechte; sie stehen unter Technische Details.',
  ],
  techLinuxSerial: [
    'Linux: a serial port needs the user in the group of the port, dialout on most distributions.',
    'Linux: Ein serieller Port braucht den Benutzer in der Gruppe des Ports, auf den meisten Distributionen dialout.',
  ],
  bootAlt: [
    'RP2350-CAN from above with 4 steps: 1 plug the cable fully into the USB-C socket, 2 hold the BOOT button, 3 press the RESET button briefly, 4 let go of BOOT.',
    'RP2350-CAN von oben mit 4 Schritten: 1 das Kabel ganz in die USB-C-Buchse stecken, 2 die BOOT-Taste halten, 3 die RESET-Taste kurz drücken, 4 BOOT loslassen.',
  ],
  connecting: ['Connecting. This takes a few seconds.', 'Die Verbindung wird aufgebaut. Das dauert einige Sekunden.'],
  connected: ['The board is connected.', 'Die Platine ist verbunden.'],

  // Check.
  loading: ['The software is loading.', 'Die Software wird geladen.'],
  ready_panel: ['The panel is connected.', 'Das Panel ist verbunden.'],
  ready_iomcu: ['The RP2350-CAN is connected.', 'Das RP2350-CAN ist verbunden.'],
  readyImage: ['The software is loaded and complete: version {tag}.', 'Die Software ist geladen und vollständig: Version {tag}.'],
  readySigned: ['It is genuine: the RCbench project signed it.', 'Sie ist echt: Das RCbench-Projekt hat sie unterschrieben.'],
  readyKept: ['Settings that the panel already has stay.', 'Einstellungen, die das Panel schon hat, bleiben erhalten.'],
  notKept: [
    'This version does not keep the settings of the panel: they can be lost.',
    'Diese Version behält die Einstellungen des Panels nicht: Sie können verloren gehen.',
  ],
  go_panel: [
    'Press WRITE. Allow 1 to 2 minutes, and leave the cable plugged in until Done shows.',
    'Drücke SCHREIBEN. Rechne mit 1 bis 2 Minuten, und lass das Kabel stecken, bis Fertig da steht.',
  ],
  go_iomcu: [
    'Press WRITE. Allow about 1 minute, and leave the cable plugged in until Done shows.',
    'Drücke SCHREIBEN. Rechne mit etwa 1 Minute, und lass das Kabel stecken, bis Fertig da steht.',
  ],

  // Write and Done.
  writing: [
    'The software goes onto the board. Leave the cable plugged in and the page open until Done shows.',
    'Die Software kommt auf die Platine. Lass das Kabel stecken und die Seite offen, bis Fertig da steht.',
  ],
  prepare: ['Prepare', 'Vorbereiten'],
  progress: ['{step}: {pct}%', '{step}: {pct}%'],
  done_panel: ['Done. The panel has its software and restarts by itself.', 'Fertig. Das Panel hat seine Software und startet von selbst neu.'],
  done_iomcu: ['Done. The RP2350-CAN has its software and restarts by itself.', 'Fertig. Das RP2350-CAN hat seine Software und startet von selbst neu.'],
  doneReset: [
    'Done. The software is on the board, only the restart is missing: unplug the USB cable and plug it in again.',
    'Fertig. Die Software ist auf der Platine, nur der Neustart fehlt: Zieh das USB-Kabel ab und stecke es wieder ein.',
  ],
  next_panel: [
    'Unplug the cable. Next is the RP2350-CAN; the panel calls it IOmcu. Until then the panel reports that no IOmcu answers. That is as it should be.',
    'Zieh das Kabel ab. Als Nächstes ist das RP2350-CAN dran; das Panel nennt es IOmcu. Bis dahin meldet das Panel, dass kein IOmcu antwortet. Das ist richtig so.',
  ],
  next_iomcu: [
    'Unplug the cable. When the panel has its software too, this part is finished, and you do not need this page again for either board. Go on with the wiring that the configurator draws:',
    'Zieh das Kabel ab. Hat auch das Panel seine Software, ist dieser Teil erledigt, und du brauchst diese Seite für beide Platinen nicht mehr. Weiter geht es mit der Verdrahtung, die der Konfigurator zeichnet:',
  ],
  'next_iomcu-rbmod': [
    'Unplug the cable. When the panel has its software too, this part is finished, and you do not need this page again for either board. Go on with the first power of the carrier:',
    'Zieh das Kabel ab. Hat auch das Panel seine Software, ist dieser Teil erledigt, und du brauchst diese Seite für beide Platinen nicht mehr. Weiter geht es mit dem ersten Einschalten des Carriers:',
  ],
  link_iomcu: ['Configurator', 'Konfigurator'],
  'link_iomcu-rbmod': ['Build the carrier: first power', 'Den Carrier aufbauen: Erstes Einschalten'],

  // Refusals and failures: what happened and what to do. The reason is folded below.
  badConnect_panel: [
    'The connection to the panel failed. Unplug the cable, take the other USB-C socket of the panel and press CONNECT again.',
    'Die Verbindung zum Panel hat nicht geklappt. Zieh das Kabel ab, nimm die andere USB-C-Buchse des Panels und drücke noch einmal VERBINDEN.',
  ],
  badConnect_iomcu: [
    'The browser did not reach the board. Push the cable all the way in, hold BOOT down, press RESET briefly, let go of BOOT and press CONNECT.',
    'Der Browser hat die Platine nicht erreicht. Stecke das Kabel ganz ein, halte BOOT gedrückt, drücke kurz RESET, lass BOOT los und drücke VERBINDEN.',
  ],
  badChip: [
    'A different board is on the cable, not the panel. Nothing was written. Plug in the panel and press CONNECT again.',
    'Am Kabel hängt eine andere Platine, nicht das Panel. Es wurde nichts geschrieben. Stecke das Panel an und drücke noch einmal VERBINDEN.',
  ],
  badBoard: [
    'The board on the cable is not the one you chose. Nothing was erased or written. Press CANCEL and choose the board that is on the cable.',
    'Am Kabel hängt eine andere Platine als die gewählte. Es wurde nichts gelöscht oder geschrieben. Drücke ABBRECHEN und wähle die Platine, die am Kabel hängt.',
  ],
  badList: [
    'The page cannot load the software right now. Nothing is written. Check the internet connection and reload the page.',
    'Die Seite kann die Software gerade nicht laden. Es wird nichts geschrieben. Prüfe die Internetverbindung und lade die Seite neu.',
  ],
  badFetch: [
    'The software did not load. Nothing is written. Check the internet connection and press RETRY.',
    'Die Software wurde nicht geladen. Es wird nichts geschrieben. Prüfe die Internetverbindung und drücke ERNEUT LADEN.',
  ],
  badHash: [
    'The software arrived damaged. Nothing is written. Press RETRY.',
    'Die Software ist beschädigt angekommen. Es wird nichts geschrieben. Drücke ERNEUT LADEN.',
  ],
  badImage: [
    'The loaded software does not fit this board. Nothing is written. Reload the page and try again.',
    'Die geladene Software passt nicht zu dieser Platine. Es wird nichts geschrieben. Lade die Seite neu und versuche es noch einmal.',
  ],
  badNone: [
    'This page has no software for this board yet. Nothing is written. Press BACK and choose another board.',
    'Für diese Platine hat die Seite noch keine Software. Es wird nichts geschrieben. Drücke ZURÜCK und wähle eine andere Platine.',
  ],
  badSig: [
    'The page cannot confirm that this software is genuine. Nothing is written. Reload the page and try again.',
    'Die Seite kann nicht bestätigen, dass diese Software echt ist. Es wird nichts geschrieben. Lade die Seite neu und versuche es noch einmal.',
  ],
  noSig: [
    'This version carries no proof that it is genuine. Old versions have none. You can still write it.',
    'Diese Version trägt keinen Nachweis, dass sie echt ist. Alte Versionen haben keinen. Du kannst sie trotzdem schreiben.',
  ],
  badKeep: [
    'The page cannot keep the settings of the panel safe with this software. Nothing is written. If your panel has no settings yet, use the advanced mode on the first screen.',
    'Mit dieser Software kann die Seite die Einstellungen des Panels nicht sicher behalten. Es wird nichts geschrieben. Hat dein Panel noch keine Einstellungen, nimm den erweiterten Modus auf der ersten Seite.',
  ],
  badTransfer: [
    'The writing stopped before the end. Take another USB cable or another USB socket of the computer and press CONNECT AGAIN. The board is ready for the next try.',
    'Das Schreiben ist vor dem Ende abgebrochen. Nimm ein anderes USB-Kabel oder eine andere USB-Buchse am Computer und drücke NEU VERBINDEN. Die Platine ist bereit für den nächsten Versuch.',
  ],
  badVerify: [
    'The check after the writing found a mistake. Press CONNECT AGAIN and write once more. If it comes back, take another USB cable.',
    'Die Prüfung nach dem Schreiben hat einen Fehler gefunden. Drücke NEU VERBINDEN und schreibe noch einmal. Kommt der Fehler wieder, nimm ein anderes USB-Kabel.',
  ],
  badRom: [
    'The board did not answer as expected. Unplug the cable, press CONNECT AGAIN and follow the steps with the BOOT button once more.',
    'Die Platine hat nicht wie erwartet geantwortet. Zieh das Kabel ab, drücke NEU VERBINDEN und mach die Schritte mit der BOOT-Taste noch einmal.',
  ],
} as const satisfies Record<string, readonly [string, string]>;

/** The key of a string of the short path. */
export type PlainKey = keyof typeof P;

/** The string of a key in a language, with each {name} replaced. */
export function tPlain(lang: Lang, key: PlainKey, vars: Record<string, string | number> = {}): string {
  return fill(pick(P[key], lang), vars);
}

/** Tells whether a text is the key of a string of the short path. */
export const isPlainKey = (key: string): key is PlainKey => key in P;
/** Every key with both strings, for the tests. */
export const PLAIN_KEYS = Object.keys(P) as PlainKey[];
/** The English and the German string of a key of the short path. */
export const plainStrings = (key: PlainKey): readonly [string, string] => P[key];
