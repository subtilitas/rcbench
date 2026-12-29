// What a function is good for, in plain words, and its technical data.
//
// FUNCTION_PLAIN says in 1 to 3 short sentences, in everyday words, what a
// person does with the function. FUNCTION_HELP holds the figures, the pins and
// the names of the bench's controls; the page shows it below the plain text.
// The catalogue holds the name of a function and no description; a part has
// its `role`, which the bubble of a part reads instead. The parts a function needs and the
// supply of a part are not written here: the page derives them from the
// catalogue and the resolver, so they cannot drift from the data.
//
// Every fact below restates a source the catalogue entry of the function
// names, or a check entry of the catalogue. `tools/check.ts` holds one entry
// per function in both tables, no other, and applies the text rules of the data.

import type { FunctionId, Text } from '../contract.ts';
import { DE, EN, FRESH } from './panel_words.ts';

function t(en: string, de: string): Text {
  return { en, de };
}

/**
 * What each function is good for, in 1 to 3 short sentences of everyday words, in English and
 * German. The page shows it first.
 */
export const FUNCTION_PLAIN: Readonly<Partial<Record<FunctionId, Text>>> = Object.freeze({
  link: t(
    'The panel is the screen, the IOmcu is the second small computer. At every start the panel checks that the IOmcu answers without errors.',
    'Das Panel ist der Bildschirm, der IOmcu der zweite kleine Rechner. Bei jedem Start prüft das Panel, ob der IOmcu fehlerfrei antwortet.',
  ),
  interlock: t(
    'The signal for a servo or a motor and the PD mini, the supply of RCbench, come on only when you hold a key for 2s. A short press is enough to switch them off. If the IOmcu loses the connection to the panel, it switches its outputs off by itself.',
    'Das Signal für Servo oder Motor und das Netzteil PD mini gehen erst an, wenn du eine Taste 2s lang hältst. Zum Ausschalten genügt ein kurzer Druck. Verliert der IOmcu die Verbindung zum Panel, schaltet er seine Ausgänge selbst ab.',
  ),
  stop: t(
    'A press on STOP switches off all outputs and the PD mini at once. STOP stays set until you hold the key for 2s. A battery plugged into the speed controller stays connected: unplug it yourself.',
    'Ein Druck auf STOP schaltet sofort alle Ausgänge und den PD mini ab. STOP bleibt gesetzt, bis du die Taste 2s lang hältst. Ein Akku, der am Motorregler steckt, bleibt angeschlossen: Zieh ihn selbst ab.',
  ),
  bind: t(
    'On the panel you set which port has a servo and which has a speed controller. The IOmcu remembers it without power.',
    'Du legst am Panel fest, an welchem Anschluss ein Servo steckt und an welchem ein Motorregler. Der IOmcu merkt sich das auch ohne Strom.',
  ),
  signals: t(
    'RCbench speaks the two usual signals. PWM is for servos and speed controllers. DShot is a digital signal for speed controllers alone.',
    'RCbench spricht die beiden üblichen Signale. PWM ist für Servos und Motorregler. DShot ist ein digitales Signal nur für Motorregler.',
  ),
  sweep: t(
    'The servo moves back and forth without your doing. For digital servos RCbench can send the signal more often per second. Check in the data sheet first what your servo takes: too fast a signal can destroy it.',
    'Das Servo fährt ohne dein Zutun hin und her. Für Digitalservos kann der RCbench das Signal öfter pro Sekunde senden. Sieh vorher im Datenblatt nach, was dein Servo verträgt: Ein zu schnelles Signal kann es zerstören.',
  ),
  ppm: t(
    'Every servo usually has its own signal wire. PPM sends 8 channels one after the other over a single wire. It is for devices that understand PPM.',
    'Normalerweise hat jedes Servo seine eigene Signalleitung. PPM schickt 8 Kanäle nacheinander über eine einzige Leitung. Das ist für Geräte, die PPM verstehen.',
  ),
  settings: t(
    'SETUP is the page with the settings. What you save there the panel remembers without power.',
    'SETUP ist die Seite mit den Einstellungen. Was du dort speicherst, merkt sich das Panel auch ohne Strom.',
  ),
  language: t(
    'The screens are in English and in German. You change the language in the settings.',
    'Die Bildschirme gibt es auf Englisch und auf Deutsch. Du wechselst die Sprache in den Einstellungen.',
  ),
  profiles: t(
    'The panel holds a reference for 462 speed controllers. It lists the settings in the menu of each one. The data comes from the manuals of the makers.',
    'Im Panel steckt ein Nachschlagewerk für 462 Motorregler. Es nennt die Einstellungen im Menü jedes Reglers. Die Angaben stammen aus den Anleitungen der Hersteller.',
  ),
  wifi: t(
    'On a computer or a phone you open a page of RCbench in the browser. There you send new firmware, the software of a device, to the panel and fetch files from the memory card. The very first time, the firmware goes to the panel over a USB cable.',
    'Du öffnest am Computer oder Handy eine Seite des RCbench im Browser. Dort schickst du neue Firmware, die Software eines Geräts, an das Panel und holst Dateien von der Speicherkarte. Nur das allererste Mal kommt die Firmware über ein USB-Kabel auf das Panel.',
  ),
  canupdate: t(
    'The IOmcu has no Wi-Fi. The panel passes new firmware on to it over the wires between the two, and you replug nothing. The very first time, the firmware goes to the IOmcu over a USB cable.',
    'Der IOmcu hat kein WLAN. Das Panel gibt ihm neue Firmware über die Leitungen zwischen den beiden weiter, und du steckst nichts um. Nur das allererste Mal kommt sie über ein USB-Kabel auf den IOmcu.',
  ),
  servo: t(
    'You move a servo with your finger on the screen. There you also set its center, travel and direction. This changes the signal, not the servo itself.',
    'Du bewegst ein Servo mit dem Finger auf dem Bildschirm. Mitte, Weg und Drehrichtung stellst du dort auch ein. Das ändert das Signal, nicht das Servo selbst.',
  ),
  servotest: t(
    'RCbench moves the servo by itself and measures its current. From that it estimates how fast the servo is and below which voltage it stops moving.',
    'Der RCbench bewegt das Servo selbst und misst dabei seinen Strom. Daraus schätzt er, wie schnell das Servo ist und unter welcher Spannung es stehen bleibt.',
  ),
  servocur: t(
    'The add-on board INA3221 measures how much current the servo draws. You see from it whether the servo moves stiffly or is stuck. LIMIT RUN needs this measurement too: it finds how far a built-in servo can move.',
    'Die Erweiterungsplatine INA3221 misst, wie viel Strom das Servo zieht. Daran siehst du, ob es schwergängig ist oder klemmt. Auch LIMIT RUN braucht diese Messung: Er sucht, wie weit sich ein eingebautes Servo bewegen kann.',
  ),
  angle: t(
    'The add-on board AS5600 measures by how many degrees the servo really turns. The servo horn is the small lever on top of the servo. The board reads a magnet that turns with it.',
    'Die Erweiterungsplatine AS5600 misst, um wie viel Grad sich das Servo wirklich dreht. Das Servohorn ist der kleine Hebel oben auf dem Servo. Die Platine liest einen Magneten, der sich mitdreht.',
  ),
  anglenode: t(
    'You clamp a small device to the control surface of your model. It measures how far the surface moves and sends the angle to the panel by radio.',
    'Du klemmst ein kleines Gerät an das Ruder deines Modells. Es misst, wie weit das Ruder ausschlägt, und funkt den Winkel an das Panel.',
  ),
  servoprog: t(
    'RCbench reads the settings stored in the servo and writes new ones into it, such as center and end points. The servo keeps them when you build it into a model.',
    'Der RCbench liest die Einstellungen aus dem Servo und schreibt neue hinein, zum Beispiel Mitte und Endpunkte. Das Servo behält sie, wenn du es in ein Modell einbaust.',
  ),
  esc: t(
    'You work the throttle on the screen. The speed controller (ESC) sits between battery and motor and sets how fast the motor turns. Take the propeller off first.',
    'Du gibst am Bildschirm Gas. Der Motorregler (ESC) sitzt zwischen Akku und Motor und bestimmt, wie schnell der Motor dreht. Nimm vorher den Propeller ab.',
  ),
  escpow: t(
    'The power node is the better way: it measures by radio and keeps the high current of the motor, 100A for example, away from RCbench. The second way is the add-on board INA228 on RCbench. The panel shows voltage, current and the energy used.',
    'Besser misst du mit dem Leistungsmodul: Es funkt die Werte und hält den hohen Strom des Motors, zum Beispiel 100A, vom RCbench fern. Der zweite Weg ist die Erweiterungsplatine INA228 am RCbench. Das Panel zeigt Spannung, Strom und verbrauchte Energie.',
  ),
  stick: t(
    'Many speed controllers are set with the throttle stick and beeps. RCbench does this for you: it moves the throttle and counts the beeps. It can do so for some of the models.',
    'Viele Motorregler stellst du mit Gasknüppel und Pieptönen ein. Das übernimmt der RCbench: Er bewegt das Gas und zählt die Pieptöne. Das geht bei einem Teil der Modelle.',
  ),
  tap: t(
    'A small circuit you solder yourself lets RCbench hear the beeps of the speed controller. 3 resistors take the place of the motor.',
    'Mit einer kleinen Schaltung, die du selbst lötest, hört der RCbench die Pieptöne des Motorreglers mit. 3 Widerstände ersetzen dabei den Motor.',
  ),
  supply: t(
    'The PD mini is a small supply unit that RCbench controls. You set voltage and current limit on the screen. How high the voltage goes depends on your USB-C charger: up to 20V needs a charger that offers 20V on RCbench wired by hand, and on the carrier it is up to about 14V.',
    'Der PD mini ist ein kleines Netzteil, das der RCbench steuert. Du stellst Spannung und Stromgrenze am Bildschirm ein. Wie hoch die Spannung reicht, hängt von deinem USB-C-Ladegerät ab: Bis 20V brauchst du beim von Hand verdrahteten RCbench ein Ladegerät, das 20V anbietet, und auf dem Carrier sind es bis etwa 14V.',
  ),
  logs: t(
    'Stores what RCbench measures on a microSD card. You look at it later on the panel or on a computer.',
    'Speichert auf einer microSD-Karte, was der RCbench misst. Du siehst es dir später am Panel oder am Computer an.',
  ),
  estop: t(
    'A real red button. It switches off all outputs of RCbench and the PD mini. It does not disconnect a battery at the speed controller or a servo supply of your own: do that yourself.',
    'Ein echter roter Knopf. Er schaltet alle Ausgänge des RCbench und den PD mini ab. Einen Akku am Motorregler und eine eigene Servoversorgung trennt er nicht: Das machst du selbst.',
  ),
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
    '8 channels on 1 pin at 40Hz. PPM takes all 8 channels of the bench: no other pin gives a signal beside it.',
    '8 Kanäle an 1 Pin mit 40Hz. PPM belegt alle 8 Kanäle des Prüfstands: Kein anderer Pin gibt daneben ein Signal aus.',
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
    '74 families with 462 models, from 155 manuals. 2 families hold beep lengths measured on a bench; the manuals state none.',
    '74 Familien mit 462 Modellen, aus 155 Anleitungen. 2 Familien enthalten am Prüfstand gemessene Längen der Pieptöne; die Anleitungen nennen keine.',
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
    `Changes ESC settings through the throttle-stick menu; 26 of the 74 ESC profiles are runnable. The bench counts menu beeps from the phase tap, else from an INA3221 channel in the ESC supply set to ${EN['watch[13]']}. The PD mini powers the ESC. Use a resistive load or a securely mounted motor without a propeller.`,
    `Ändert ESC-Einstellungen über das Gasknüppelmenü; 26 der 74 ESC-Profile sind ausführbar. Der Prüfstand zählt die Menüpieptöne über den Phasenabgriff, sonst über einen INA3221-Kanal in der ESC-Versorgung, der auf ${DE['watch[13]']} steht. Der PD mini versorgt den ESC. Verwende Lastwiderstände oder einen fest montierten Motor ohne Propeller.`,
  ),
  tap: t(
    `Measures the pitch and duration of ESC beeps on phase A through the phase tap: a 4.7kΩ resistor from the phase to GPIO 22, and a 3.0V zener diode and an 8.2kΩ pull-down from GPIO 22 to GND. The motor simulator replaces the motor. The panel switches the tap on under SETUP → SENSORS → ${EN.SET_HD_TAP}.`,
    `Erfasst Tonhöhe und Dauer der ESC-Pieptöne an Phase A über den Phasenabgriff: ein Widerstand von 4,7kΩ von der Phase zu GPIO 22 sowie eine 3,0V-Z-Diode und ein Pull-down von 8,2kΩ von GPIO 22 nach GND. Der Motorsimulator ersetzt den Motor. Das Panel schaltet den Abgriff unter SETUP → SENSORS → ${DE.SET_HD_TAP} ein.`,
  ),
  supply: t(
    'The panel sets the PD mini output: 1 to 20V, 0.05 to 3A (vendor values, not measured). Output voltage must stay at least 0.7V below the module input voltage. The bench reads the module every 102 to 106ms.',
    'Das Panel stellt den Ausgang des PD mini ein: 1 bis 20V, 0,05 bis 3A (Herstellerangaben, nicht gemessen). Die Ausgangsspannung muss mindestens 0,7V unter der Eingangsspannung des Moduls bleiben. Der Prüfstand liest das Modul alle 102 bis 106ms aus.',
  ),
  logs: t(
    'Records runs on the microSD card in BENCH/LOGS while the bench is ARMED, or SAFE with the supply output on. Automatic servo tests and limit runs use USER/LOGS. The SD CARD tile in SETUP lets you disable each destination or choose another folder. The panel log viewer opens these files.',
    'Zeichnet Läufe auf der microSD-Karte in BENCH/LOGS auf, solange der Prüfstand ARMED ist oder bei SAFE der Netzteilausgang eingeschaltet ist. Automatische Servotests und Endlagenläufe verwenden USER/LOGS. Unter SETUP → SD CARD kannst du jedes Ziel abschalten oder einen anderen Ordner wählen. Die Aufzeichnungsansicht des Panels öffnet diese Dateien.',
  ),
  estop: t(
    'A latching button in the heartbeat wire. Pressing it opens the normally closed (NC) contact. After 150ms without a heartbeat edge, the IOmcu switches the bench to SAFE and turns off its outputs and the PD mini output. The button does not interrupt power: an ESC battery or separate servo supply stays connected.',
    'Ein rastender Taster in der Heartbeat-Leitung. Beim Drücken öffnet sein Öffnerkontakt (NC). Nach 150ms ohne Heartbeat-Flanke schaltet der IOmcu den Prüfstand auf SAFE und schaltet seine Ausgänge sowie den Ausgang des PD mini ab. Der Taster unterbricht keine Versorgung: Ein ESC-Akku oder eine separate Servoversorgung bleibt angeschlossen.',
  ),
});
