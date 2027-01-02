// What a function is good for and what a part is, in plain words.
//
// FUNCTION_PLAIN says in everyday words what a person does with the function:
// one sentence for its row, a few more behind a tap. PART_PLAIN names each part
// the way the line "You need" does. The technical data of the functions is in
// help_data.ts, which the page loads after its first paint. The catalogue holds
// the name of a function and no description; a part has its `role`, which the
// bubble of a part reads. Which parts a function needs and the supply of a part
// are not written here: the page derives them from the catalogue and the
// resolver, so they cannot drift from the data.
//
// Every fact below restates a source the catalogue entry of the function
// names, or a check entry of the catalogue. `tools/check.ts` holds one entry
// per function or part in each table, no other, and applies the text rules of the data.

import type { FunctionId, PartId, Text } from '../contract.ts';

function t(en: string, de: string): Text {
  return { en, de };
}

/** What a function is good for, in everyday words. */
export type Plain = {
  /** One sentence of at most 110 characters: what a person does with it. The row of the function shows it. */
  purpose: Text;
  /** 1 to 4 short sentences more. They open with the row or with the mark beside it. */
  more: Text;
  /** What a function without a tick needs, where that is more than the base setup. */
  needs?: Text;
};

/**
 * What each function is good for, in English and German. The parts it needs are not named as a
 * list here: the page derives them from the resolver and PART_PLAIN.
 */
export const FUNCTION_PLAIN: Readonly<Partial<Record<FunctionId, Plain>>> = Object.freeze({
  link: {
    purpose: t(
      'At every start the panel checks that the second board answers.',
      'Bei jedem Start prüft das Panel, ob die zweite Platine antwortet.',
    ),
    more: t(
      'The second board is the RP2350-CAN; the panel calls it IOmcu. Servo, speed controller and sensors connect to it.',
      'Die zweite Platine heißt RP2350-CAN, am Panel steht IOmcu. An ihr hängen Servo, Motorregler und Sensoren.',
    ),
  },
  interlock: {
    purpose: t(
      'A servo or motor starts only when you hold a key for 2s.',
      'Ein Servo oder Motor läuft erst los, wenn du eine Taste 2s lang hältst.',
    ),
    more: t(
      'A short press is enough to switch off. The PD mini needs the 2s too. If the connection to the panel breaks, RCbench switches off by itself.',
      'Zum Ausschalten reicht ein kurzer Druck. Auch der PD mini braucht die 2s. Reißt die Verbindung zum Panel ab, schaltet die RCbench von selbst aus.',
    ),
  },
  stop: {
    purpose: t(
      'One press on STOP switches off all outputs and the PD mini at once.',
      'Ein Druck auf STOP schaltet sofort alle Ausgänge und den PD mini ab.',
    ),
    more: t(
      'To go on, hold STOP for 2s. A battery on the speed controller stays connected: unplug it yourself.',
      'Zum Weitermachen hältst du STOP 2s lang. Ein Akku am Motorregler bleibt angeschlossen: Zieh ihn selbst ab.',
    ),
  },
  bind: {
    purpose: t(
      'You tell RCbench which port has a servo and which has a speed controller.',
      'Du sagst der RCbench, an welchem Anschluss ein Servo steckt und an welchem ein Motorregler.',
    ),
    more: t(
      'You do this once. RCbench remembers it after you switch it off.',
      'Das machst du einmal. Die RCbench merkt es sich auch nach dem Ausschalten.',
    ),
  },
  signals: {
    purpose: t(
      'RCbench sends the two signals that servos and speed controllers understand: PWM and DShot.',
      'Die RCbench sendet die beiden Signale, die Servos und Motorregler verstehen: PWM und DShot.',
    ),
    more: t(
      'PWM is for servos and speed controllers. DShot is a digital signal for speed controllers only.',
      'PWM ist für Servos und Motorregler. DShot ist ein digitales Signal nur für Motorregler.',
    ),
  },
  sweep: {
    purpose: t(
      'The servo moves back and forth by itself while you watch.',
      'Das Servo fährt von allein hin und her, und du kannst in Ruhe zusehen.',
    ),
    more: t(
      'For digital servos RCbench can send the signal more often per second. Check the data sheet first to see what your servo can take: a signal that is too fast can destroy it.',
      'Für Digitalservos kann die RCbench das Signal öfter pro Sekunde senden. Sieh vorher im Datenblatt nach, was dein Servo verträgt: Ein zu schnelles Signal kann es zerstören.',
    ),
    needs: t('your servo', 'dein Servo'),
  },
  ppm: {
    purpose: t(
      'RCbench sends 8 channels one after the other over a single wire.',
      'Die RCbench schickt 8 Kanäle nacheinander über eine einzige Leitung.',
    ),
    more: t(
      'Normally every servo has its own wire. You need PPM only for devices that understand it.',
      'Normalerweise hat jedes Servo seine eigene Leitung. Du brauchst PPM nur für Geräte, die es verstehen.',
    ),
  },
  settings: {
    purpose: t(
      'What you set on the SETUP page stays saved after you switch off.',
      'Was du auf der Seite SETUP einstellst, bleibt auch nach dem Ausschalten gespeichert.',
    ),
    more: t('SETUP is the page with the settings.', 'SETUP ist die Seite mit den Einstellungen.'),
  },
  language: {
    purpose: t('You choose the language the panel speaks.', 'Du wählst, in welcher Sprache das Panel mit dir spricht.'),
    more: t('You change the language on the SETUP page.', 'Die Sprache wechselst du auf der Seite SETUP.'),
  },
  profiles: {
    purpose: t(
      'You look up your speed controller and see what can be set on it.',
      'Du suchst deinen Motorregler und siehst, was man an ihm einstellen kann.',
    ),
    more: t(
      'The data comes from the makers\' manuals.',
      'Die Angaben stammen aus den Anleitungen der Hersteller.',
    ),
  },
  wifi: {
    purpose: t(
      'You put new software on the panel without a cable and fetch measurement files from the microSD card.',
      'Du spielst neue Software ohne Kabel auf das Panel und holst Messdateien von der microSD-Karte.',
    ),
    more: t(
      'To do so, you open a page of RCbench in the browser of a computer or phone. Only the very first time does the software reach the panel over a USB cable.',
      'Dafür öffnest du am Computer oder Handy eine Seite der RCbench im Browser. Nur das allererste Mal kommt die Software über ein USB-Kabel auf das Panel.',
    ),
    needs: t('a Wi-Fi device with a browser, your phone for example', 'ein WLAN-Gerät mit Browser, zum Beispiel dein Handy'),
  },
  canupdate: {
    purpose: t(
      'The panel passes new software on to the second board, and you replug nothing.',
      'Das Panel gibt neue Software an die zweite Platine weiter, und du steckst nichts um.',
    ),
    more: t(
      'The second board is the RP2350-CAN; the panel calls it IOmcu. Only the very first time does its software come over a USB cable.',
      'Die zweite Platine heißt RP2350-CAN, am Panel steht IOmcu. Nur das allererste Mal kommt ihre Software über ein USB-Kabel.',
    ),
  },
  servo: {
    purpose: t(
      'You plug in a servo and move it with your finger on the panel.',
      'Du steckst ein Servo an und bewegst es mit dem Finger auf dem Panel.',
    ),
    more: t(
      'You also set its center, travel and direction there. That changes only the signal, not the servo itself.',
      'Mitte, Weg und Drehrichtung stellst du dort auch ein. Das ändert nur das Signal, nicht das Servo selbst.',
    ),
  },
  servotest: {
    purpose: t(
      'RCbench moves the servo by itself and measures how fast it is and how much current it draws.',
      'Die RCbench bewegt das Servo selbst und misst, wie schnell es ist und wie viel Strom es zieht.',
    ),
    more: t(
      'It also finds the voltage below which the servo stops moving. So you can compare two servos, or the same servo before and after a gear change.',
      'Die RCbench findet auch die Spannung, unter der das Servo stehen bleibt. So kannst du zwei Servos vergleichen oder dasselbe Servo vor und nach einem Getriebetausch.',
    ),
  },
  servocur: {
    purpose: t('You see how much current the servo is drawing.', 'Du siehst, wie viel Strom das Servo gerade zieht.'),
    more: t(
      'It tells you whether the servo is stiff or jammed. Finding the end stop of a servo built into a model needs this measurement too.',
      'Daran erkennst du, ob das Servo schwergängig ist oder klemmt. Auch die Suche nach dem Anschlag eines eingebauten Servos braucht diese Messung.',
    ),
  },
  angle: {
    purpose: t('You measure how many degrees the servo really turns.', 'Du misst, um wie viel Grad sich das Servo wirklich dreht.'),
    more: t(
      'The servo horn is the small lever on top of the servo. The board reads a magnet that turns with it.',
      'Das Servohorn ist der kleine Hebel oben auf dem Servo. Die Platine liest einen Magneten, der sich mitdreht.',
    ),
  },
  anglenode: {
    purpose: t('You measure on the model how far a control surface moves.', 'Du misst am Modell, wie weit ein Ruder ausschlägt.'),
    more: t(
      'You clamp the angle node to the control surface. It sends the angle to the panel over Bluetooth.',
      'Dafür klemmst du das Winkelmodul an das Ruder. Es schickt den Winkel per Bluetooth an das Panel.',
    ),
  },
  servoprog: {
    purpose: t(
      'You change the settings stored in the servo, its center and end points for example.',
      'Du änderst die Einstellungen, die im Servo gespeichert sind, zum Beispiel Mitte und Endpunkte.',
    ),
    more: t(
      'The servo keeps the settings when you build it into a model later.',
      'Das Servo behält die Einstellungen, auch wenn du es danach in ein Modell einbaust.',
    ),
  },
  esc: {
    purpose: t(
      'You work the throttle on the panel and see whether speed controller and motor run.',
      'Du gibst am Panel Gas und siehst, ob Motorregler und Motor laufen.',
    ),
    more: t(
      'The speed controller (ESC) sits between battery and motor and sets how fast the motor turns. Take the propeller off first.',
      'Der Motorregler (ESC) sitzt zwischen Akku und Motor und bestimmt, wie schnell der Motor dreht. Nimm vorher den Propeller ab.',
    ),
  },
  escpow: {
    purpose: t(
      'You see what the speed controller takes from the battery: voltage, current and energy used.',
      'Du siehst, was der Motorregler aus dem Akku zieht: Spannung, Strom und verbrauchte Energie.',
    ),
    more: t(
      'The power node is the better way: it measures right at the speed controller and sends the values over Bluetooth. That keeps the high current, 100A for example, away from RCbench. Without it, RCbench reads the INA228 add-on board over wires.',
      'Empfohlen ist das Leistungsmodul. Es misst direkt am Motorregler und schickt die Werte per Bluetooth. So bleibt der hohe Strom, zum Beispiel 100A, von der RCbench fern. Ohne das Modul liest die RCbench die Erweiterungsplatine INA228 über Kabel.',
    ),
  },
  stick: {
    purpose: t(
      'Many speed controllers are set with the throttle stick and beeps: RCbench does this for you.',
      'Viele Motorregler stellt man mit Gasknüppel und Pieptönen ein: Das übernimmt die RCbench für dich.',
    ),
    more: t(
      'RCbench moves the throttle and counts the beeps. This works for 26 of the 74 families of speed controllers. Take the propeller off first.',
      'Die RCbench bewegt das Gas und zählt die Pieptöne. Das funktioniert bei 26 der 74 Familien von Motorreglern. Nimm vorher den Propeller ab.',
    ),
  },
  tap: {
    purpose: t(
      'RCbench listens to the beeps of the speed controller and counts them.',
      'Die RCbench hört die Pieptöne des Motorreglers mit und zählt sie.',
    ),
    more: t(
      'You solder the circuit for it yourself. 3 resistors take the place of the motor.',
      'Die Schaltung dafür lötest du selbst. 3 Widerstände ersetzen dabei den Motor.',
    ),
  },
  supply: {
    purpose: t(
      'You set on the panel which voltage your servo or speed controller gets.',
      'Du stellst am Panel ein, mit welcher Spannung dein Servo oder Motorregler läuft.',
    ),
    more: t(
      'You also set the highest current. With the carrier you get up to about 14V, wired by hand up to about 19.3V if your charger delivers 20V. The PD mini always stays at least 0.7V below the voltage of the charger.',
      'Auch den höchsten Strom legst du fest. Mit dem Carrier bekommst du bis etwa 14V, von Hand verdrahtet bis etwa 19,3V, wenn dein Steckernetzteil 20V liefert. Der PD mini bleibt immer mindestens 0,7V unter der Spannung des Steckernetzteils.',
    ),
  },
  logs: {
    purpose: t(
      'RCbench saves what it measures, and you look at it later.',
      'Die RCbench speichert, was sie misst, und du siehst es dir später an.',
    ),
    more: t(
      'The panel shows it as a curve of the values. The files are CSV files: you open them on a computer, with Excel for example.',
      'Am Panel siehst du es als Werte-Kurve. Die Dateien sind CSV-Dateien: Du öffnest sie am Computer, zum Beispiel mit Excel.',
    ),
  },
  estop: {
    purpose: t(
      'A real red button switches off all outputs of RCbench and the PD mini.',
      'Ein echter roter Taster schaltet alle Ausgänge der RCbench und den PD mini ab.',
    ),
    more: t(
      'The button does not disconnect a battery on the speed controller or a servo supply of your own: unplug them yourself.',
      'Einen Akku am Motorregler und eine eigene Servoversorgung trennt der Taster nicht: Zieh sie selbst ab.',
    ),
  },
});

/**
 * Each part beyond the base setup as the line "You need" names it, in English and German: its
 * name, then in brackets what it is. The words before the bracket are its name alone.
 */
export const PART_PLAIN: Readonly<Partial<Record<PartId, Text>>> = Object.freeze({
  servo: t('your servo', 'dein Servo'),
  ssup: t('servo supply (to suit the servo, a 2S LiPo battery for example)', 'Servoversorgung (passend zum Servo, zum Beispiel ein 2S-LiPo-Akku)'),
  dcsup: t('Osoyoo DC supply (7 to 12V for the Osoyoo board)', 'Osoyoo-DC-Versorgung (7 bis 12V für die Osoyoo-Platine)'),
  esc: t('your speed controller (ESC) with motor', 'deinen Motorregler (ESC) mit Motor'),
  batt: t('ESC battery (for the speed controller)', 'ESC-Akku (für den Motorregler)'),
  pdmini: t('PD mini (the power supply)', 'PD mini (das Netzteil)'),
  charger: t('PD charger (USB-C, 20V is best)', 'USB-C-Steckernetzteil (am besten eines mit 20V)'),
  ina3221: t('INA3221 add-on board (measures how much current flows)', 'Erweiterungsplatine INA3221 (misst, wie viel Strom fließt)'),
  as5600: t('AS5600 add-on board (measures the angle of the servo horn, with a magnet)', 'Erweiterungsplatine AS5600 (misst den Winkel des Servohorns, mit einem Magneten)'),
  anode: t('angle node (measures the angle of a control surface, over Bluetooth)', 'Winkelmodul (misst den Winkel eines Ruders, per Bluetooth)'),
  pull: t('2 resistors of 2.2kΩ (for the measuring boards)', '2 Widerstände mit 2,2kΩ (für die Messplatinen)'),
  ina228: t('INA228 add-on board (measures voltage and current at the speed controller)', 'Erweiterungsplatine INA228 (misst Spannung und Strom am Motorregler)'),
  pnode: t('power node (reads the INA228 and sends the values over Bluetooth)', 'Leistungsmodul (liest die INA228 und schickt die Werte per Bluetooth)'),
  sd: t('microSD card (goes into the panel)', 'microSD-Karte (steckt im Panel)'),
  estop: t('emergency stop button (red, stays pressed, normally closed, NC)', 'Not-Aus-Taster (rot, rastet ein, mit Öffner NC)'),
  sim: t('motor simulator (3 resistors in place of the motor)', 'Motorsimulator (3 Widerstände statt des Motors)'),
  tap: t('phase tap (a small circuit you solder yourself)', 'Phasenabgriff (kleine Schaltung zum Selberlöten)'),
  usbtap: t('T-plug (between charger and PD mini)', 'T-Stecker (zwischen Steckernetzteil und PD mini)'),
});
