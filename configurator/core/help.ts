// What a function is good for, in plain words, and its technical data.
//
// FUNCTION_PLAIN says in everyday words what a person does with the function:
// one sentence for its row, a few more behind a tap. FUNCTION_HELP holds the
// figures, the pins and the names of the controls; the page shows it below the
// plain text. PART_PLAIN names each part the way the line "You need" does. The
// catalogue holds the name of a function and no description; a part has its
// `role`, which the bubble of a part reads. Which parts a function needs and
// the supply of a part are not written here: the page derives them from the
// catalogue and the resolver, so they cannot drift from the data.
//
// Every fact below restates a source the catalogue entry of the function
// names, or a check entry of the catalogue. `tools/check.ts` holds one entry
// per function or part in each table, no other, and applies the text rules of the data.

import type { FunctionId, PartId, Text } from '../contract.ts';
import { DE, EN, FRESH } from './panel_words.ts';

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

/**
 * The technical data of each function, in English and German: figures, pins and the names of the
 * controls. The page shows it below the plain text.
 */
export const FUNCTION_HELP: Readonly<Partial<Record<FunctionId, Text>>> = Object.freeze({
  link: t(
    'CAN at 1Mbit/s over CAN H, CAN L and GND, and a fourth wire for the heartbeat. The panel runs an echo self-test on the bus at every start.',
    'CAN mit 1Mbit/s über CAN H, CAN L und GND, dazu eine vierte Leitung für den Heartbeat. Das Panel macht bei jedem Start einen Echo-Selbsttest auf dem Bus.',
  ),
  interlock: t(
    'ARM is a 2s hold, DISARM acts on the press. The IOmcu switches its outputs off after 150ms without a heartbeat edge or 200ms without a message on the CAN link.',
    'ARM hältst du 2s, DISARM wirkt beim Druck. Der IOmcu schaltet seine Ausgänge nach 150ms ohne Heartbeat-Flanke oder 200ms ohne Nachricht auf der CAN-Verbindung ab.',
  ),
  stop: t(
    'STOP acts when the finger lands. The panel stops the heartbeat and sends a STOP command over the CAN link.',
    'STOP wirkt, sobald der Finger aufsetzt. Das Panel stoppt den Heartbeat und sendet einen STOP-Befehl über die CAN-Verbindung.',
  ),
  bind: t(
    'The screen OUTPUTS in SETUP assigns a signal to each pin of the IOmcu, up to 8 channels in total. The IOmcu keeps the assignment in its flash.',
    'Die Seite OUTPUTS in SETUP ordnet jedem Pin des IOmcu ein Signal zu, zusammen bis zu 8 Kanäle. Der IOmcu speichert die Zuordnung in seinem Flash.',
  ),
  signals: t(
    'PWM, DShot and bidirectional DShot on the pins assigned on OUTPUTS.',
    'PWM, DShot und bidirektionales DShot an den Pins, die auf OUTPUTS zugeordnet sind.',
  ),
  sweep: t(
    'Sweep as square, sine or triangle. The default frame rate is 50Hz; a rate above 60Hz asks for a warning held for 2s.',
    'Sweep als Rechteck, Sinus oder Dreieck. Die voreingestellte Pulsrate beträgt 50Hz; eine Rate über 60Hz verlangt eine Warnung, die du 2s hältst.',
  ),
  ppm: t(
    '8 channels on 1 pin at 40Hz. PPM takes all 8 channels of RCbench: no other pin gives a signal beside it.',
    '8 Kanäle an 1 Pin mit 40Hz. PPM belegt alle 8 Kanäle der RCbench: Kein anderer Pin gibt daneben ein Signal aus.',
  ),
  settings: t(
    'The screen SETUP; the settings are in the flash of the panel. A backup file can go to the microSD card.',
    'Die Seite SETUP; die Einstellungen liegen im Flash des Panels. Eine Sicherungsdatei kann auf die microSD-Karte.',
  ),
  language: t(
    'The entry Language in SETUP. It takes effect at once, without a restart.',
    'Der Eintrag Sprache in SETUP. Die Wahl wirkt sofort, ohne Neustart.',
  ),
  profiles: t(
    '74 families with 462 models, from 155 manuals. 2 families hold measured beep lengths; the manuals state none.',
    '74 Familien mit 462 Modellen, aus 155 Anleitungen. 2 Familien enthalten gemessene Längen der Pieptöne; die Anleitungen nennen keine.',
  ),
  wifi: t(
    'The panel opens its own Wi-Fi network or joins yours. An upload installs after a 2s hold on the panel. In your network the panel also loads a release from GitHub. Wi-Fi is off at every start and goes off after 10min without a request.',
    'Das Panel öffnet ein eigenes WLAN oder meldet sich in deinem an. Eine hochgeladene Firmware installiert es nach 2s Halten am Panel. In deinem Netz lädt es ein Release auch von GitHub. Das WLAN ist nach jedem Start aus und geht nach 10min ohne Anfrage aus.',
  ),
  canupdate: t(
    'The firmware of the panel carries the image of the IOmcu and sends it over CAN. A new IOmcu, or one with release 0.18.0 or older, needs the USB cable once.',
    'Die Firmware des Panels enthält das Image des IOmcu und sendet es über CAN. Ein neuer IOmcu oder einer mit Release 0.18.0 oder älter braucht einmal das USB-Kabel.',
  ),
  servo: t(
    'Sends a PWM signal to a servo from the SERVO screen, with controls for pulse width, trim, travel and reverse. The default frame rate is 50Hz.',
    `Gibt auf der Seite SERVO ein PWM-Signal an ein Servo aus. Du kannst Pulsbreite, ${DE.SV_ROW_TRIM}, ${DE.SV_ROW_TRAVEL} und ${DE.SV_ROW_REVERSE} einstellen. Die voreingestellte Pulsrate beträgt 50Hz.`,
  ),
  servotest: t(
    `Measures servo current at rest, during movement and at each end position, travel time between the ends, and the voltage below which motion stops. The PD mini sets 4.8V and 6.0V; with ${EN.SV_ROW_HV} on, it also sets 7.4V and 8.4V.`,
    `Misst den Servostrom in Ruhe, während der Bewegung und an jeder Endlage, die Stellzeit zwischen den Endlagen und die Spannung, unter der die Bewegung aussetzt. Der PD mini stellt 4,8V und 6,0V ein, bei ${DE.SV_ROW_HV} auf ${DE.ON} auch 7,4V und 8,4V.`,
  ),
  servocur: t(
    'Measures servo current on channel 1 of the INA3221 at 1000 samples per second over the 400kHz sensor bus.',
    'Erfasst den Servostrom an Kanal 1 des INA3221 mit 1000 Abtastwerten pro Sekunde über den 400kHz-Sensorbus.',
  ),
  angle: t(
    'Measures the servo horn angle with an AS5600 magnetic sensor on the output shaft: 12-bit resolution, 500 readings per second.',
    'Erfasst den Winkel des Servohorns mit einem AS5600-Magnetsensor an der Abtriebswelle: 12 Bit Auflösung, 500 Messwerte pro Sekunde.',
  ),
  anglenode: t(
    `Reads the angle of a control surface from an angle node over Bluetooth LE: a Waveshare ESP32-S3-Touch-LCD-1.85 or ESP32-S3-Touch-LCD-1.69 in the ${FRESH.NS_TX_R_ANGLE} role, clamped flat to the surface. It sends the angles about its X and Y axes every 20ms, in 0.01° steps. With ${EN.SVL_ANGLE_SOURCE} NODE the servo test, the LIMIT RUN, ${EN.SVH_RUDDER}, ${EN.SVH_RAUTO} and LIVE read it.`,
    `Liest den Winkel eines Ruders über Bluetooth LE von einem Winkelmodul: ein Waveshare ESP32-S3-Touch-LCD-1.85 oder ESP32-S3-Touch-LCD-1.69 in der Rolle ${FRESH.NS_TX_R_ANGLE}, flach an das Ruder geklemmt. Es sendet die Winkel um seine X- und Y-Achse alle 20ms in Schritten von 0,01°. Mit ${DE.SVL_ANGLE_SOURCE} NODE lesen es der Servotest, der LIMIT RUN, ${DE.SVH_RUDDER}, ${DE.SVH_RAUTO} und LIVE.`,
  ),
  servoprog: t(
    'Reads the 32 registers of a KST or Chaservo servo over its signal wire, displays their settings and writes changes back. The setup routes the servo signal to the programming port, GPIO 13.',
    'Liest die 32 Register eines KST- oder Chaservo-Servos über dessen Signalleitung aus, zeigt die Einstellungen an und schreibt Änderungen zurück. Der Aufbau führt das Servosignal zum Programmierport an GPIO 13.',
  ),
  esc: t(
    'Sends a PWM or DShot throttle signal to an ESC over signal and GND. The ESC takes its power from its own battery (ESC power A) or from the PD mini (ESC power B).',
    'Gibt ein PWM- oder DShot-Gassignal über Signal und GND an einen ESC aus. Der ESC wird aus seinem eigenen Akku (ESC-Versorgung A) oder vom PD mini (ESC-Versorgung B) versorgt.',
  ),
  escpow: t(
    'Measures ESC supply voltage and current with the INA228 at 500 readings per second each, and accumulates the energy used. The INA228 is read over the sensor bus of the IOmcu, or by a power node over Bluetooth LE (variant INA228 read by).',
    'Erfasst Versorgungsspannung und Strom des ESC mit dem INA228 mit jeweils 500 Messwerten pro Sekunde und summiert die verbrauchte Energie. Der INA228 wird über den Sensorbus des IOmcu gelesen oder von einem Leistungsmodul über Bluetooth LE (Variante INA228 gelesen von).',
  ),
  stick: t(
    `Changes ESC settings through the throttle-stick menu; 26 of the 74 ESC profiles are runnable. RCbench counts menu beeps from the phase tap, else from an INA3221 channel in the ESC supply set to ${EN['watch[13]']}. The PD mini powers the ESC. Use a resistive load or a securely mounted motor without a propeller.`,
    `Ändert ESC-Einstellungen über das Gasknüppelmenü; 26 der 74 ESC-Profile sind ausführbar. Die RCbench zählt die Menüpieptöne über den Phasenabgriff, sonst über einen INA3221-Kanal in der ESC-Versorgung, der auf ${DE['watch[13]']} steht. Der PD mini versorgt den ESC. Verwende Lastwiderstände oder einen fest montierten Motor ohne Propeller.`,
  ),
  tap: t(
    `Measures the pitch and duration of ESC beeps on phase A through the phase tap: a 4.7kΩ resistor from the phase to GPIO 22, and a 3.0V zener diode and an 8.2kΩ pull-down from GPIO 22 to GND. The motor simulator replaces the motor. The panel switches the tap on under SETUP → SENSORS → ${EN.SET_HD_TAP}.`,
    `Erfasst Tonhöhe und Dauer der ESC-Pieptöne an Phase A über den Phasenabgriff: ein Widerstand von 4,7kΩ von der Phase zu GPIO 22 sowie eine 3,0V-Z-Diode und ein Pull-down von 8,2kΩ von GPIO 22 nach GND. Der Motorsimulator ersetzt den Motor. Das Panel schaltet den Abgriff unter SETUP → SENSORS → ${DE.SET_HD_TAP} ein.`,
  ),
  supply: t(
    'The panel sets the PD mini output: 1 to 20V, 0.05 to 3A (vendor values, not measured). Output voltage must stay at least 0.7V below the module input voltage. RCbench reads the module every 102 to 106ms.',
    'Das Panel stellt den Ausgang des PD mini ein: 1 bis 20V, 0,05 bis 3A (Herstellerangaben, nicht gemessen). Die Ausgangsspannung muss mindestens 0,7V unter der Eingangsspannung des Moduls bleiben. Die RCbench liest das Modul alle 102 bis 106ms aus.',
  ),
  logs: t(
    'Records runs on the microSD card in BENCH/LOGS while RCbench is ARMED, or SAFE with the supply output on. Automatic servo tests and limit runs use USER/LOGS. The SD CARD tile in SETUP lets you disable each destination or choose another folder. The panel log viewer opens these files.',
    'Zeichnet Läufe auf der microSD-Karte in BENCH/LOGS auf, solange die RCbench ARMED ist oder bei SAFE der Netzteilausgang eingeschaltet ist. Automatische Servotests und Endlagenläufe verwenden USER/LOGS. Unter SETUP → SD CARD kannst du jedes Ziel abschalten oder einen anderen Ordner wählen. Die Aufzeichnungsansicht des Panels öffnet diese Dateien.',
  ),
  estop: t(
    'A latching button in the heartbeat wire. Pressing it opens the normally closed (NC) contact. After 150ms without a heartbeat edge, the IOmcu switches RCbench to SAFE and turns off its outputs and the PD mini output. The button does not interrupt power: an ESC battery or separate servo supply stays connected.',
    'Ein rastender Taster in der Heartbeat-Leitung. Beim Drücken öffnet sein Öffnerkontakt (NC). Nach 150ms ohne Heartbeat-Flanke schaltet der IOmcu die RCbench auf SAFE und schaltet seine Ausgänge sowie den Ausgang des PD mini ab. Der Taster unterbricht keine Versorgung: Ein ESC-Akku oder eine separate Servoversorgung bleibt angeschlossen.',
  ),
});
