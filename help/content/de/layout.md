---
screen: LAYOUT
title: Layout
order: 63
---

# Layout

LAYOUT zeigt die Stecker und verlöteten Pins des [rbmod-Carriers](https://github.com/subtilitas/rcbench/wiki/Carrier-de). Öffne die Seite über die Kachel LAYOUT auf [SETUP](setup.md). Die Kachel ist verfügbar, solange der IOmcu diese Platine meldet, und zeigt `STECKER UND PINS`. Das Home-Feld führt zurück zu SETUP. Die Ansicht steuert keine Ausgänge an; ihr einziges Bedienelement ist CARRIER, V1 oder V2. Die Pins sind verlötet; ordne jedem Servoausgang sein Protokoll unter [OUTPUTS](outputs.md) zu.

![LAYOUT auf dem Carrier](view:layout-rbmod)

## J1 und J2

Der Bildschirm zeigt die untere Wand des Gehäuses, wie du sie von vorn siehst, das Display zu dir: J2, dann J1, Positionen 1 bis 4 von links nach rechts. Beim Carrier V2 hat jede Position oben das Signal (Displayseite), in der Mitte + und unten GND. Beim V1 liegt GND oben und das Signal unten. Jeder Name trägt seine Position: J2-1 ist J2 Position 1, J1-1 ist J1 Position 1. Eine Karte zeigt Position, Name, GPIO (General-Purpose Input/Output) und was sie trägt; eine rote Klammer unter den Karten nennt das Netz an +.

| Position | J1, Programmierports | J2, Servoausgänge |
|---|---|---|
| 1 | J1-1, GPIO 15 (V1: GPIO 14), VCC_PROGPORT | J2-1, GPIO 1, VCC_SERVOPORT_A |
| 2 | J1-2, GPIO 14 (V1: GPIO 13), VCC_PROGPORT | J2-2, GPIO 2, VCC_SERVOPORT_A |
| 3 | J1-3, GPIO 13 (V1: GPIO 0), VCC_PROGPORT | J2-3, GPIO 4, VCC_SERVOPORT_B |
| 4 | J1-4, GPIO 0 (V1: GPIO 15), VCC_PROGPORT | J2-4, GPIO 5, VCC_SERVOPORT_B |

Ein Image `v0.24.2-rc2` oder älter zählt von rechts. Nach einem Update davon sagt das Band einmal `J1 und J2 zählen jetzt von links 1 bis 4. Keine Einstellung geändert.` Jede Wahl, die du getroffen hast, bleibt an ihrem Steckplatz und zeigt die neue Nummer.

Jede J1-Karte zeigt `PROGRAMMIERUNG`: Diese Ports dienen der KST- und Hitec-Programmierung. Jede J2-Karte zeigt das zugeordnete Ausgangsprotokoll, `AUS` ohne Zuordnung oder `NICHT AUSGELESEN`, bis die Zuordnung dieser Platine ausgelesen ist. Änderungen unter OUTPUTS erscheinen hier im nächsten Frame.

## Weitere Stecker

J3 HEARTBEAT liegt auf GPIO 3, J5 SENSOR I2C auf GPIO 16 und 17, J4 I2C 2 auf GPIO 18 und 19 (`NICHT ANGESTEUERT`), J6 PD MINI auf GPIO 7 und 6 und J9 TAP auf GPIO 22. PROG 5V EN liegt auf GPIO 21 und ist auf keinen Stecker geführt.

## Die untere Wand

Unter den Karten steht die untere Wand maßstäblich, 4mm bis 23mm hinter dem Glas: XT60, `USB-C EINGANG`, J2 und J1 mit ihren Positionsnummern und den Reihen S, + und -. Dieselbe Ansicht steht neben den Pins auf OUTPUTS, in den PORT-Listen von SERVO, KST und HITEC und in den Zeilen von SUPPLY und SENSORS, die einen verlöteten Pin nennen.

## V1 oder V2

CARRIER sagt, welche Version der Platine das ist: V1 ist Rev 1, V2 ist Rev 2. Der IOmcu speichert sie, und bis du V1 wählst, gilt V2. `J1-1 PROG-PORT` ist bei beiden J1 Position 1, überall, wo ein Port genannt wird. Solange der IOmcu seine Version nicht genannt hat, heißt ein Port von J1 stattdessen nach seinem GPIO, `GPIO 15 PROG-PORT 4`. Hat ein Servo an J1 Spannung und bekommt keinen Puls, prüfe zuerst diese Wahl.

1. Stelle den Prüfstand auf SAFE und schalte den PD mini und PROG 5V aus.
2. Tippe auf V1 oder V2. Die Zeile daneben zeigt `WIRD IN DEN IOMCU GESCHRIEBEN`, bis die Version aus dem IOmcu ausgelesen ist.
3. Wähle den Port der Position deines Servos erneut.

Schritt 3 ist nötig, weil die Leitungen mit der Wahl nicht wandern: Ein vorher gewählter Port behält seinen GPIO und zeigt seine neue Position. Von V2 nach V1 werden J1-1, 2, 3, 4 zu J1-4, 1, 2, 3. Die Messzuordnungen auf SENSORS und der Port von RECEIVER folgen ebenso; die Ports eines Flugzeugs behalten ihre Nummern.

Solange die Wahl grau ist, nennt ein Tipp den Grund: Der Prüfstand ist nicht SAFE oder eine Versorgung ist an, der IOmcu ist älter als Protokoll 4.61, oder er antwortet nicht. Eine gedimmt gezeichnete Version ist nicht aus dem IOmcu ausgelesen; die Zeile daneben nennt den Grund. `NICHT GEÄNDERT` nennt, was dem IOmcu im Weg stand. Folgen die Portnummern einer Version, die du nicht gewählt hast, sagt das ein Hinweis: Sieh hier nach, ob es die deiner Platine ist. Ein Zurücksetzen der Einstellungen lässt die Version stehen.

## Platinen Rev 1

Mit V1 zeigt die Zeile `V1 BRAUCHT DREI ÄNDERUNGEN VON HAND. DIE HILFE NENNT SIE.` [Carrier: Nacharbeit Rev 1](https://github.com/subtilitas/rcbench/wiki/Carrier-de#nacharbeit-rev-1) beschreibt alle drei Änderungen: J1 Position 4, über R1, von GPIO 26 auf GPIO 15 verlegen; die 5V der Programmierports durch einen Pull-down ausgeschaltet halten, solange GPIO 21 nicht angesteuert ist; und eine Z-Diode mit 5,6V und 2W oder 5W vom Ausgang von M7 nach GND ergänzen, um Ausfälle durch ein bremsendes Servo zu verhindern. GPIO 26 ist nicht 5V-fest, vor der ersten Änderung kommt also nichts in Position 4, das 5V auf sein Signal legt. Die Firmware setzt die dritte Änderung nicht voraus. V2 hat alle drei.

## Verwandte Seiten

- [Ausgänge](outputs.md): die Protokolle auf J2-1 bis J2-4.
- [SETUP](setup.md)
