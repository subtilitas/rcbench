---
screen: OVERVIEW
title: Menü
order: 1
---

# Menü

![Die Startseite mit ihren 7 Kacheln](view:overview)

Das Menü ist die Startseite der RCbench. Tippe auf eine Kachel, um ihre Seite zu öffnen. Das Feld links oben führt immer eine Seite zurück, bis du wieder hier bist.

## Was du wo machst

| Kachel | Das machst du dort |
|---|---|
| [SERVO](servo.md) | ein Servo bewegen, prüfen oder einstellen |
| [SUPPLY](supply.md) | das eingebaute Netzteil einstellen, das die Servos versorgt |
| [MOTOR & ESC](motor.md) | einen Motor laufen lassen oder seinen Motorregler einstellen |
| [RECEIVER](analyser.md) | sehen, was dein Empfänger ausgibt |
| [LOGS](logs.md) | aufgezeichnete Messungen ansehen; dafür brauchst du eine SD-Speicherkarte |
| [SETUP](setup.md) | Sprache, Anschlüsse und WLAN einstellen |
| [BALANCE](balance.md) | einen Propeller auswuchten; dafür brauchst du ein Zusatzgerät |

## Was oben steht

- **SICHER**: Alles ist aus, auch das Netzteil.
- **SIGNAL AUS**: Kein Servo und kein Motor bekommt ein Signal. Das Netzteil kann noch an sein.
- **SERVO EIN** oder **MOTOR EIN**: Servo oder Motor können sich bewegen.
- **STOP**: Ein Druck schaltet sofort alles aus. Danach hältst du STOP 2 Sekunden, dann geht es weiter.
- **?**: erklärt die Seite, auf der du bist.

Auf einer Kachel steht SIMULIERT? Dann rechnet die Seite mit Beispielwerten, weil ein Teil fehlt oder ausgeschaltet ist. Bei SUPPLY schaltest du dafür das Netzteil frei: [Servo anschließen und testen](https://github.com/subtilitas/rcbench/wiki/FirstServo-de#einstellen) zeigt es mit Bildern.

## Genauer

Das Menü öffnet sich nach dem Splash und enthält eine Kachel für jede Prüfstandsseite. Das Home-Feld oben links führt eine Ebene zurück: von einer Hauptseite zu diesem Menü, von einer SETUP-Seite oder Liste zu den SETUP-Kacheln.

## Die Kacheln

![Das Menü bei bestehender Verbindung](view:overview)

Sieben Kacheln in 2 Reihen: die Werkbänke MOTOR & ESC, SERVO und SUPPLY in der ersten Reihe, die Instrumente RECEIVER und BALANCE in der zweiten, LOGS über SETUP in der letzten Spalte.

| Kachel | Zeile unter dem Namen | Seite |
|---|---|---|
| MOTOR & ESC | Antrieb, V/A, Drehzahl | [Motor und ESC](motor.md) |
| SERVO | Weg, Strom, Programmierung | [Servo](servo.md) |
| SUPPLY | V/A einstellen, aufzeichnen | [Netzteil](supply.md) |
| LOGS | Läufe, Dateien | [Logs](logs.md) |
| RECEIVER | S.BUS, PPM, Frames | [Receiver](analyser.md) |
| BALANCE | Vibration, Phase | [Wuchten](balance.md) |
| SETUP | Panel, Pins, Karte, WLAN | [Setup](setup.md) |

Die Programmierung hat keine eigene Kachel. Elektronische Drehzahlregler (ESCs): [PROGRAMMIEREN](motor.md#programmieren) auf MOTOR & ESC. Servos: die Kacheln KST und HITEC auf [SERVO](servo-programmer.md).

Eine Kachel öffnet sich, wenn du den Finger auf derselben Kachel anhebst, auf die du gedrückt hast. Ziehst du den Finger von der Kachel weg, wird der Tipp verworfen.

## Die Marke SIMULIERT

Die Markierung SIMULIERT bedeutet, dass der IOmcu für diese Seite keine Fähigkeit meldet oder dass ihr Sensor deaktiviert ist. Für MOTOR & ESC zählt auch das Leistungsmodul als Sensor des Akkus ([Wireless](setup-wireless.md#das-leistungsmodul)). Sie beschreibt nicht jeden angezeigten Wert. SERVO kann ohne Markierung erscheinen und dennoch das Netzteilmodell des Panels als Quelle für die Servoschiene verwenden, wenn weder ein PD mini noch ein INA3221 aktiviert ist. Jede Seite nennt die Quelle ihrer Messwerte.

Die Markierung richtet sich nach den Fähigkeits-Bits, die der IOmcu beim Verbindungsaufbau meldet:

| Kachel | Ohne Marke, wenn |
|---|---|
| MOTOR & ESC | der IOmcu ESCs ansteuert und entweder eine INA228-Einstellung hält, die unter SETUP, SENSORS eingeschaltet ist, oder das Leistungsmodul die Quelle des Akkus ist: Leistungsmodul EIN, INA228-Quelle NODE und ein Modul gebunden |
| SERVO | der IOmcu Servo-PWM-Ausgänge (Pulsweitenmodulation) ansteuert |
| SUPPLY | der PD mini im Abschnitt PD MINI der SUPPLY-Optionen eingeschaltet ist |
| RECEIVER | der IOmcu die Empfänger-Pages bedient: das Modul RP2350-CAN, von Hand verdrahtet oder auf dem rbmod-Carrier, ab Link-Protokoll 4.51 |
| BALANCE | Auswuchtmodul EIN ist und ein Modul unter SETUP, WIRELESS gebunden |
| LOGS, SETUP | nie markiert: sie enthalten keine Messung |

Ein Sensor des Akkus zählt, wie er eingestellt ist, ob er antwortet oder nicht: Ein eingeschalteter INA228 ohne Antwort oder ein gebundenes Modul ohne Verbindung lässt MOTOR & ESC ohne Marke. Wenn kein IOmcu antwortet, tragen auch MOTOR & ESC, SERVO und RECEIVER die Markierung. Bei SUPPLY hängt sie allein von der Einstellung PD mini ab, unabhängig von der Verbindung.

## Das helle Design

![Das Menü im hellen Design](view:overview-light)

SETUP, PANEL, Design schaltet zwischen DUNKEL und HELL. Die Änderung gilt ab dem nächsten Frame.

## Ein Alarm am unteren Rand

![Ein Alarm am unteren Rand des Menüs](view:overview-alert)

Ein Fehler, den die geöffnete Seite nicht zeigt, erscheint in einem roten Band am unteren Rand jeder Seite mit Statusband. Das Alarmband ist 44px hoch. Ein Alarm verschwindet nach 30s oder wenn du auf das Band tippst. Die Seite [Statusband](band.md#das-alarmband) beschreibt die Einzelheiten.

## Beim Start: der Splash

![Der Splash, während die Teilsysteme sich melden](view:splash)

Beim Einschalten zeigt der Splash den Start der Teilsysteme: PLATINE, DISPLAY, TOUCH, SPEICHER, EINSTELLUNGEN, VERBINDUNG und IOMCU. Die Zeile PLATINE zeigt die Firmware-Version des Panels. Die Zeile IOMCU zeigt die vom IOmcu gemeldete Protokoll- und Firmware-Version.

- Eine fehlende SD-Karte (Secure Digital) oder ein unbrauchbarer NVS (nichtflüchtiger Speicher) führt zu einer Warnung.
- Ein Touch-Controller, der nicht antwortet, oder ein IOmcu mit einer anderen Hauptversion des Protokolls führt zu einem Fehler. SERVO und MOTOR gehen dann nicht an.
- Sobald alle Schritte abgeschlossen sind, öffnet sich nach 1,6s das Menü. Tippe auf die Anzeige, um die Wartezeit zu überspringen.
- Bei jedem Start führt das Panel 1200ms lang einen CAN-Selbsttest (Controller Area Network) aus. Besteht der Bus diesen Test nicht, öffnet sich statt des Menüs die [Busfehler-Seite](busfault.md).

## Verwandte Seiten

- [Statusband und STOP](band.md)
- [IOmcu-Update](coproc_update.md): das Angebot, das UPDATES beim Schritt des IOmcu öffnet, wenn der IOmcu einen anderen Build verwendet, und der Fortschritt des Updates.
