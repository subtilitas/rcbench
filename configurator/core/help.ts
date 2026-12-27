// What a function with a tick does, in one or two sentences per language.
//
// The help bubble of a tick in the chooser opens with this text. The catalogue
// holds the name of a function and no description; a part has its `role`,
// which the bubble of a part reads instead. The parts a function needs and the
// supply of a part are not written here: the page derives them from the
// catalogue and the resolver, so they cannot drift from the data.
//
// Every fact below restates a source the catalogue entry of the function
// names, or a check entry of the catalogue. `tools/check.ts` holds one entry
// per function with a tick, no other, and applies the text rules of the data.

import type { FunctionId, Text } from '../contract.ts';
import { DE, EN, FRESH } from './panel_words.ts';

function t(en: string, de: string): Text {
  return { en, de };
}

/**
 * The help text of each function that has a tick in the chooser, in English and German; a function
 * without an entry has no bubble.
 */
export const FUNCTION_HELP: Readonly<Partial<Record<FunctionId, Text>>> = Object.freeze({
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
    'Erfasst den Winkel des Ruderhorns mit einem AS5600-Magnetsensor an der Abtriebswelle: 12 Bit Auflösung, 500 Messwerte pro Sekunde.',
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
