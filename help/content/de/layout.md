---
screen: LAYOUT
title: Layout
order: 63
---

# Layout

LAYOUT zeigt die Stecker und verlöteten Pins des [rbmod-Carriers](https://github.com/subtilitas/rcbench/wiki/Carrier-de). Öffne die Seite über die Kachel LAYOUT auf [SETUP](setup.md). Die Kachel ist verfügbar, solange der IOmcu diese Platine meldet, und zeigt `STECKER UND PINS`. Das Home-Feld führt zurück zu SETUP. Die Ansicht steuert keine Ausgänge an und reagiert nicht auf Antippen. Die Pins sind verlötet; ordne jedem Servoausgang sein Protokoll unter [OUTPUTS](outputs.md) zu.

![LAYOUT auf dem Carrier](view:layout-rbmod)

## J1 und J2

Der Bildschirm zeigt die untere Wand des Gehäuses, wie du sie von vorn siehst, das Display zu dir: J2, dann J1, Positionen 4 bis 1 von links nach rechts. Jede Position hat oben das Signal (Displayseite), in der Mitte + und unten GND. Jeder Name trägt seine Position: PWM0n ist J2 Position n, PROGP0n ist J1 Position n. Eine Karte zeigt Position, Funktion, GPIO (General-Purpose Input/Output) und was sie trägt; eine rote Klammer unter den Karten nennt das Netz an +.

| Position | J1, Programmierports | J2, Servoausgänge |
|---|---|---|
| 1 | PROGP01, GPIO 0, VCC_PROGPORT | PWM01, GPIO 5, VCC_SERVOPORT_B |
| 2 | PROGP02, GPIO 13, VCC_PROGPORT | PWM02, GPIO 4, VCC_SERVOPORT_B |
| 3 | PROGP03, GPIO 14, VCC_PROGPORT | PWM03, GPIO 2, VCC_SERVOPORT_A |
| 4 | PROGP04, GPIO 15, VCC_PROGPORT | PWM04, GPIO 1, VCC_SERVOPORT_A |

Jede J1-Karte zeigt `PROGRAMMIERUNG`: Diese Ports dienen der KST- und Hitec-Programmierung. Jede J2-Karte zeigt das zugeordnete Ausgangsprotokoll, `AUS` ohne Zuordnung oder `NICHT AUSGELESEN`, bis die Zuordnung dieser Platine ausgelesen ist. Änderungen unter OUTPUTS erscheinen hier im nächsten Frame.

## Weitere Stecker

J3 HEARTBEAT liegt auf GPIO 3, J5 SENSOR I2C auf GPIO 16 und 17, J4 I2C 2 auf GPIO 18 und 19 (`NICHT ANGESTEUERT`), J6 PD MINI auf GPIO 7 und 6 und J9 TAP auf GPIO 22. PROG 5V EN liegt auf GPIO 21 und ist auf keinen Stecker geführt.

## Die untere Wand

Unter den Karten steht die untere Wand maßstäblich, 4mm bis 23mm hinter dem Glas: XT60, `USB-C EINGANG`, J2 und J1 mit ihren Positionsnummern und den Reihen S, + und -. Dieselbe Ansicht steht neben den Pins auf OUTPUTS, in den PORT-Listen von SERVO, KST und HITEC und in den Zeilen von SUPPLY und SENSORS, die einen verlöteten Pin nennen.

## Platinen Rev 1

Unter den weiteren Steckern steht `PLATINE REV 1: DREI ÄNDERUNGEN VON HAND. DIE HILFE NENNT SIE.` [Carrier: Nacharbeit Rev 1](https://github.com/subtilitas/rcbench/wiki/Carrier-de#nacharbeit-rev-1) beschreibt alle drei Änderungen: PROGP04 von GPIO 26 auf GPIO 15 verlegen; die 5V der Programmierports durch einen Pull-down ausgeschaltet halten, solange GPIO 21 nicht angesteuert ist; und eine Z-Diode mit 5,6V und 2W oder 5W vom Ausgang von M7 nach GND ergänzen, um Ausfälle durch ein bremsendes Servo zu verhindern. Die Firmware setzt die dritte Änderung nicht voraus. Bei Rev 2 sind die ersten zwei im Platinenlayout umgesetzt; die dritte bleibt eine offene Designfrage.

## Verwandte Seiten

- [Ausgänge](outputs.md): die Protokolle auf PWM01 bis PWM04.
- [SETUP](setup.md)
