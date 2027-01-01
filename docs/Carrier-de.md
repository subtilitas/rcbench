[English](Carrier.md) | **Deutsch**

# Der rbmod-Carrier

Der rbmod-Carrier trägt das Waveshare-Modul RP2350-CAN und verbindet
jede Leitung mit einem festen GPIO (General-Purpose Input/Output).
Diese Pin-Zuordnung lässt sich am Panel nicht ändern. Der IOmcu auf dem
Carrier verwendet das eigene Image `rcbench-iomcu-rbmod` und meldet
Board 2 in Register 5 von IDENTITY
([Link: Boards mit verlöteten Pins](Link-de.md#boards-mit-verlöteten-pins)).
Löten, Durchmessen und Einschalten: [Den Carrier aufbauen](BuildCarrier-de.md).
Schaltplan, Platine und Fertigungsdaten:
[hardware/carrier](../hardware/carrier/README.md).

Die Platine gibt es als Rev 1 (V1) und Rev 2 (V2). Sie unterscheiden sich in
der Reihenfolge der Pins an J1 und in den Reihen von J1 und J2
([Die Stecker J1 und J2](#die-stecker-j1-und-j2)). Ein Image dient beiden: Die
Version wählst du am Panel ([V1 oder V2](#v1-oder-v2)).

## Pins

| Signal | GPIO | Stecker |
| --- | --- | --- |
| PROGP01, PROGP02, PROGP03, PROGP04, V2 | 0, 13, 14, 15 | J1 |
| PROGP01, PROGP02, PROGP03, PROGP04, V1 | 15, 0, 13, 14 | J1 |
| PWM01, PWM02, PWM03, PWM04 | 5, 4, 2, 1 | J2 |
| SDA01 / SCL01, der Sensorbus (I2C0) | 16 / 17 | J5 |
| SDA02 / SCL02 (I2C1) | 18 / 19 | J4 |
| PDMINI TX / RX | 7 / 6 | J6 |
| TAP | 22 | J9 |
| PROGP_5V_EN, der Enable der 5V der Programmierports | 21 | keiner |
| HEARTBEAT | 3 | J3 |
| CAN (Controller Area Network) | 8 bis 12 | auf dem Modul |
| unbenutzt, reserviert | 20, 26, 27, 28 | keiner |

Diese Nummern gelten ab Link-Protokoll 4.48 (erster Pre-Release
`v0.24.1-rc1`). Release 0.24.0 und jedes Tag vor `v0.24.1-rc1` benennen die
Ports anders: PROGP01 bis PROGP04 sind GPIO 13, 14, 15, 0 und PWM01 bis PWM04
sind GPIO 2, 4, 5, 1. Die Tabelle unter [Die Stecker J1 und
J2](#die-stecker-j1-und-j2) nennt die Namen nach Position. Das Protokoll, die
Einstellungen und die Modelldateien nummerieren Ports und Ausgänge in dieser
Reihenfolge: PROGP0n ist Port n, PWM0n ist Ausgang n.

GPIO 26 bis GPIO 28 sind ADC-Pins (Analog-Digital-Wandler) und nicht 5V-fest.
Keine Servoleitung liegt auf ihnen.

Der zweite I2C-Bus (Inter-Integrated Circuit) auf J4 wird in diesem Release
nicht betrieben.

## Die Stecker J1 und J2

Jede Position hat die Anschlüsse Signal, + und GND. In jeder
Signalleitung liegt ein Serienwiderstand von 120Ω. Die Reihen, von vorn
gesehen, das Display zu dir:

| Reihe | V1 | V2 |
| --- | --- | --- |
| oben | GND | Signal |
| Mitte | + | + |
| unten | Signal | GND |

Bei V2 steckst du ein Servo mit der Signalleitung nach oben, bei V1 mit der
Signalleitung nach unten.

Die Positionen zählen in derselben Ansicht 1, 2, 3, 4 von links nach rechts.

| J1 Position | Signal | GPIO bei V2 | GPIO bei V1 | Schiene + |
| --- | --- | --- | --- | --- |
| 1 | PROGP04 | 15 | 14 | VCC_PROGPORT |
| 2 | PROGP03 | 14 | 13 | VCC_PROGPORT |
| 3 | PROGP02 | 13 | 0 | VCC_PROGPORT |
| 4 | PROGP01 | 0 | 15, nach der [Nacharbeit Rev 1](#nacharbeit-rev-1) | VCC_PROGPORT |

J2 ist bei beiden gleich.

| J2 Position | Signal | GPIO | Schiene + |
| --- | --- | --- | --- |
| 1 | PWM04 | 1 | VCC_SERVOPORT_A |
| 2 | PWM03 | 2 | VCC_SERVOPORT_A |
| 3 | PWM02 | 4 | VCC_SERVOPORT_B |
| 4 | PWM01 | 5 | VCC_SERVOPORT_B |

Das Panel nennt die Positionen selbst, `J1-1` bis `J1-4` und `J2-1` bis `J2-4`
([Bildschirme: Portnamen](Screens-bench-de.md#portnamen)). SCHIENE A speist
J2-1 und J2-2, SCHIENE B J2-3 und J2-4. Ein Port oder Ausgang des Protokolls zählt
andersherum: Port n ist J1 Position 5 - n, Ausgang n ist J2 Position 5 - n.

Ältere Images geben denselben Steckplätzen andere Namen. Lies den Namen, den
dein Panel zeigt, in der Spalte seiner Version; der GPIO ist in jeder Version
dieselbe Leitung. Die Tabelle gilt für V2:

| Position von links | GPIO von J1 | J1, `v0.24.1-rc1` bis `v0.24.2-rc2` | J1, 0.24.0 und älter | GPIO von J2 | J2, `v0.24.1-rc1` bis `v0.24.2-rc2` | J2, 0.24.0 und älter |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 15 | Position 4 | PROG-PORT 3 | 1 | Position 4 | Ausgang 4 |
| 2 | 14 | Position 3 | PROG-PORT 2 | 2 | Position 3 | Ausgang 1 |
| 3 | 13 | Position 2 | PROG-PORT 1 | 4 | Position 2 | Ausgang 2 |
| 4 | 0 | Position 1 | PROG-PORT 4 | 5 | Position 1 | Ausgang 3 |

Ein Panel, das seine Einstellungen von einem älteren Image behalten hat, sagt
es einmal im Band: `J1 und J2 zählen jetzt von links 1 bis 4. Keine Einstellung
geändert.` Jede gespeicherte Wahl bleibt auf ihrem GPIO und zeigt den Namen
ihrer Position. Der Hinweis gilt nach seinen 4s oder einem Tipp darauf als
gezeigt. Beendet ihn eine Meldung, ein STOP oder ein Einschalten, kommt er wieder, sobald
das Band frei und der Prüfstand mit SERVO, MOTOR und allen Ausgängen aus ist,
spätestens nach dem nächsten Start. Der Schlüssel `rbmod_left` hält fest, dass der Hinweis gezeigt
wurde; er steht in keiner Einstellungsdatei, und ein Zurücksetzen der
Einstellungen lässt ihn stehen.

Die Netznamen im Schaltplan benennen die Pins anders (GPIO 0 PROGP04, GPIO 13
bis 15 PROGP01 bis PROGP03, GPIO 2 PWM01, GPIO 5 PWM03). Das quadratische Pad
jeder Stiftleiste ist ihr Pin 1, das ist Position 4.

Von vorn gesehen, das Display zu dir, sitzen J1 und J2 in der unteren Wand
des Bankgehäuses, rechts. Von links nach rechts: XT60, USB-C-Eingang, J2
Positionen 1, 2, 3, 4, dann J1 Positionen 1, 2, 3, 4.

### V1 oder V2

SETUP > LAYOUT hat die Wahl CARRIER, V1 oder V2. Der IOmcu speichert sie in
seinem Flash, sie bleibt also bei der Platine; bis V1 gewählt ist, gilt V2.
`J1-n` auf dem Panel ist bei beiden J1 Position n, der Port 5 - n des Protokolls:
Der Puls, die Programmer für KST, Hitec und ESC (Motorregler), die
Empfängerleitung und die Messzuordnungen dieses Ports nehmen alle den GPIO der
Position.

| Regel | Wert |
| --- | --- |
| Angenommen | bei SERVO und MOTOR AUS, mit dem Ausgang des PD mini und PROG 5V aus, ohne Programmer und ohne Empfängerleitung auf einem Port, ohne laufendes IOmcu-Update |
| Sonst | die Wahl ist grau, und ein Tipp nennt den Grund; der IOmcu lehnt ein Schreiben mit BUSY ab |
| Angezeigt | die Version, die aus dem IOmcu ausgelesen wird, nicht die angetippte |
| IOmcu | Protokoll 4.61 oder neuer ([BOARD](Link-de.md#board)). Ein älterer nummeriert seine Ports wie V2, und die Wahl ist grau |
| Das LA-Image (Logic Analyser) | bedient die Version nicht; das Panel benennt die Pins nach der zuletzt gelesenen |
| Nach einem Wechsel | FUNC jedes Ports ist NONE, bis das Panel den gewählten Port erneut anfordert |

Die Leitungen wandern mit der Wahl nicht, jeder gespeicherte Wert bleibt also
auf seinem GPIO. PORT n ist die Nummer, die das Protokoll, die Einstellungen und der
Flash speichern:

| Was gespeichert ist | V2 nach V1 | V1 nach V2 |
| --- | --- | --- |
| Slew und Endpunkte der Ports und die Messzuordnungen auf PORT n, im IOmcu; SERVO-TESTER PORT n (`srv_target`), die Zeilen MISST von SENSORS auf PORT n und der Port von RECEIVER (`rx_port`), im Panel | PORT 1, 2, 3, 4 werden PORT 2, 3, 4, 1 | PORT 1, 2, 3, 4 werden PORT 4, 1, 2, 3 |
| Zuordnung, Kanaleinstellungen und Schienen von J2 | unverändert | unverändert |
| Die Datensätze eines unterbrochenen Schreibens an ein KST- oder Hitec-Servo | unverändert: Jeder nennt den GPIO seines Schreibens und zählt für den Port an diesem GPIO, gleich welche Nummer er hat. Ein Datensatz ohne GPIO, von Version 1, zählt für den Port seiner Nummer | unverändert |
| Die Ports P1 bis P4 eines Flugzeugs auf der Karte (SERVO > MODELL) | unverändert: P n ist J1 Position 5 - n | unverändert |

Ein Servo in Position 1 eines V1, für das unter V2 J1-1 gewählt ist,
bekommt die 5V und keinen Puls. Nach dem Wechsel auf V1 zeigt das Panel
J1-4, denselben GPIO wie zuvor; wähle für dieses Servo J1-1.

Der Schlüssel `rbmod_rev` des Panels sagt, zu welcher Version seine Nummern
gehören, 2 ohne den Schlüssel. Seine Nummern gehen einmal weiter, wenn der
IOmcu eine andere Version meldet: bei der Wahl, beim Verbindungsaufbau oder
nach dem Laden einer Einstellungsdatei der anderen Version. Solange eine
KST-Sitzung oder ein Lauf SERVO-TESTER hält, warten sie auf dessen Ende, und
eine Datei der anderen Version wird dann ohne ihre Port- und Ausgangsnummern
geladen; die Liste der nicht übernommenen Zeilen nennt sie. Gehen die Nummern
ohne einen Tipp auf CARRIER weiter, sagt ein Hinweis `Die Portnummern folgen
jetzt Carrier V1, jede auf ihrem GPIO.` Das ist so, wenn der Datensatz des
IOmcu verloren ist, sein Image älter als 4.61 ist, das Panel an einem anderen
Prüfstand hängt oder eine Einstellungsdatei der anderen Version oder ohne den
Schlüssel geladen wurde. Ein Stromausfall während des Speicherns verschiebt
keine Nummer zweimal: Der nächste Start speichert erneut. Startet vor diesem
Speichern ein älteres Panel-Image, ersetzen die Portnummern des abgebrochenen
Speicherns die dort gewählten beim nächsten Start eines Images ab 4.61. Ein Zurücksetzen
der Einstellungen lässt die Version stehen. Auf einem Panel ohne gespeicherte
Einstellungen beginnt RECEIVER auf dem Port, den der Standard bei dieser
Version nennt, PORT 1. Ein IOmcu, der auf ein Image vor 4.61 zurückgeht, ist
wieder V2, und seine Messzuordnungen auf PORT n liegen um einen Port daneben,
bis sie neu gesetzt sind.

### PWM-Slices

J2-3 (GPIO 4) und J2-4 (GPIO 5) teilen sich einen PWM-Slice
(Pulsweitenmodulation) und verwenden dieselbe Pulsrate. J2-1 (GPIO 1) teilt
Slice 0 mit GPIO 0, bei V2 J1-4, bei V1 J1-3. GPIO 14 und GPIO 15 teilen
Slice 7: bei V2 J1-2 und J1-1, bei V1 J1-1 und J1-4. Ab
Protokoll 4.48 treibt der Servotester den Puls des gewählten
Programmierports ([Der Programmierport](#der-programmierport)). Die
Zuordnung von J2 hat Vorrang: Ein PWM-Ausgang auf J2-1
setzt den Port auf GPIO 0 auf FUNC NONE zurück. Solange J2-1 einen
PWM-Ausgang trägt, gibt dieser Port keinen Puls aus. Nur der gewählte Port
läuft als SERVO PWM, die zwei Ports von Slice 7 pulsen also nie zusammen.

### Gespeicherte Portnummern

Das ist der Umzug von einem Image vor Link-Protokoll 4.48; der zwischen V1
und V2 steht unter [V1 oder V2](#v1-oder-v2). Die Nummern folgen dem Stecker
ab 4.48, dem von V2, bis V1 gewählt ist. Ein
Carrier, der ein älteres Image lief, behält nach dem Update seine
Zuordnung, seine Kanaleinstellungen, seine Messzuordnungen und seine
Porteinstellungen auf demselben GPIO:

| Was bleibt | Gespeichert als | Auf dem Carrier nach dem Update |
| --- | --- | --- |
| Die Zuordnung der Ausgänge (OUTPUTS) | Slots im Flash des IOmcu, vor 4.48 in der Reihenfolge GPIO 2, 4, 5, 1 | Beim Start sortiert der IOmcu die Slots in die Reihenfolge PWM01 bis PWM04 (GPIO 5, 4, 2, 1) und nummeriert die Kanäle in dieser Reihenfolge ab 0. Jedes Protokoll bleibt auf seinem Pin, und das Panel liest die Zuordnung ohne Fehler. Der Datensatz wird neu gespeichert. |
| Rolle, Slew und Endpunkte jedes Kanals (CHAN_CFG) | nach Kanal im Flash des IOmcu | mit dem Kanal ihres Slots verschoben, sie bleiben also beim Pin |
| Ein Wert MISST des IOmcu auf OUT n oder PORT n | nach Kanal- und Portnummer im Flash des IOmcu | OUT n folgt seinem Kanal. PORT n geht einmal auf die Nummer, die seinen GPIO behält: ein Datensatz ab 4.48 trägt `order` 1, bei V1 `order` 2, und wird nicht erneut verschoben. |
| Slew und Endpunkte der Ports | nach Portnummer im Flash des IOmcu | einmal mit den Portnummern verschoben |
| SERVO-TESTER PORT n (`srv_target`) | eine Portnummer in den Einstellungen des Panels | Ein Speicher oder eine geladene Datei ohne den Schlüssel `rbmod_ports` hält die Nummern, bei denen PORT 1 GPIO 13 ist. Auf dem Carrier verschiebt das Panel PORT 1, 2, 3, 4 auf PORT 2, 3, 4, 1, derselbe GPIO, setzt `rbmod_ports` auf 1 und speichert: bei der ersten Verbindung zu einem IOmcu ab 4.48 und im Frame nach Einstellungen laden oder dem Wiederherstellen einer solchen Datei. Neben einem IOmcu mit 4.36 bis 4.47, der seine Ports in der alten Reihenfolge nummeriert, bleiben die Nummern, sodass ZIEL und die Messzuordnungen, die das Panel sendet, denselben GPIO nennen. Auf einem anderen Board bleiben die Nummern, und der Schlüssel geht auf 2. |
| Eine Zeile MISST von SENSORS auf PORT 1 bis PORT 4 | eine Portnummer in den Einstellungen des Panels | mit SERVO-TESTER verschoben, auf denselben GPIO |
| Eine Zeile MISST von SENSORS auf OUT 1 bis OUT 8 | ein Ausgangskanal in den Einstellungen des Panels | Mit `rbmod_ports` auf 1 und der Zuordnung des Carriers von einem IOmcu ab 4.48 gelesen geht die Zeile auf den Kanal, den ihre Leitung in der neuen Reihenfolge hat, und der Schlüssel auf 2 |

Ein Panel, das auf einen Build vor 4.48 zurückgesetzt wird, liest das
gespeicherte PORT n in der Reihenfolge, in der PORT 1 GPIO 13 ist. Ein
Panel ab 4.48 neben einem IOmcu vor 4.48 liest eine Zuordnung mit zwei
oder mehr von GPIO 5, 4 und 2 als `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU`,
bis der IOmcu das Image läuft, das das Panel trägt.

## Der Programmierport

Die Servoprogrammierung für KST und Hitec teilt sich einen
Programmierport mit dem Servotester. Das Panel speichert die Auswahl
über Neustarts hinweg in SERVO-TESTER (SET_SERVO_TARGET): 1 bis 4 wählen
PROGP01 bis PROGP04, J1-4 bis J1-1, 0 wählt die Servoausgänge. Wähle den Port an einer
dieser Stellen:

- in der Zeile PORT der Programmer, vor VERBINDEN: ein Tipp auf die
  Beschriftung der Zeile öffnet `J1-1 PROG-PORT` bis `J1-4 PROG-PORT`
  ([Servo-Programmer: Der Port auf dem rbmod-Carrier](ServoProgrammer-de.md#der-port-auf-dem-rbmod-carrier));
- mit der Taste PORT auf jeder Funktionsseite von SERVO: ein Tipp öffnet
  `J2 SERVOAUSGÄNGE` und `J1-1 PROG-PORT` bis `J1-4 PROG-PORT` über der linken Karte
  ([Bildschirme: SERVO](Screens-bench-de.md#servo));
- in einem Eintrag `J1-n PROG-PORT` auf SETUP > OUTPUTS, SERVO-TESTER `J1-n`
  ([Bildschirme: Auf dem rbmod-Carrier](Screens-setup-de.md#auf-dem-rbmod-carrier)).

| Regel | Wert |
| --- | --- |
| Protokoll des IOmcu | 4.48 oder neuer. Ein Carrier von 4.36 bis 4.47 nummeriert seine Ports GPIO 13, 14, 15, 0, und einer älter als 4.36 hält jede FUNC auf NONE; keinem von beiden bietet das Panel eine Wahl an |
| FUNC des gewählten Ports | SERVO PWM, vom Panel erbeten; die anderen drei NONE |
| FUNC, die der IOmcu nimmt | NONE oder SERVO PWM; DShot wird mit BAD_VALUE abgelehnt |
| FUNC beim Start des IOmcu | NONE auf jedem Port; das Panel bittet erneut um SERVO PWM |
| Gesperrt | SERVO oder MOTOR EIN oder ein Einschalten angefordert, ein Test, ein Sweep oder ein Endlagenlauf, ein Programmer, der einen Port hält |
| J1-4 bei V2, J1-3 bei V1 | nicht angeboten, solange J2-1 einen PWM-Ausgang trägt: `J1-4 TEILT PWM-SLICE 0 MIT J2-1 (GPIO 1)`, bei V1 mit J1-3. Ein Lauf auf dem schon gewählten Port wird mit demselben Text abgelehnt, SERVO EIN ebenso |
| Puls | nur solange PROG 5V EIN zeigt. PORT-PWM EIN wird bei ausgeschaltetem PROG 5V angenommen, und OUTPUTS zeigt `PORT-PWM EIN: SERVO EIN SCHALTET PROG 5V UND SIGNAL EIN`; AUSGANG in den Einstellungen von SERVO zeigt `PROG 5V AUS: SERVO EIN SCHALTET SIE MIT EIN`, und die Karte BEREIT eines Servotests, von RUDER AUTO und eines Endlagenlaufs zeigt `PROG 5V AUS: START SCHALTET SIE EIN` |
| Versorgung | die festen 5V von M7 an GPIO 21; die Spannungsstufen eines Servotests erreichen die Servoschienen, nicht den Port, ein Test dort wird also mit `PROG-PORTS LAUFEN MIT FESTEN 5V: KEINE STUFEN` abgelehnt |
| Strom | INA3221 0x40 CH3 misst alle vier Ports zusammen |

Ein Puls auf einem Programmierport läuft nur, solange die Bank eingeschaltet ist.
Jeder Fehler, ein STOP und ein stiller Link schalten die Bank ab, und der
nächste Frame des Ports ist 0 (`test_outputs_hw_ports`). Jeder Fehler, ein
verlorener Heartbeat und ein stiller Link schalten außerdem GPIO 21 aus.
Ein PROG 5V AUS von Hand beendet den Puls ebenso: das Panel fordert den
Puls nur an, solange das Feld EIN zeigt.

Das Panel schaltet den Puls des Ports nur bei SERVO und MOTOR AUS ein, wie auf jedem
Board; aus schaltet es ihn sofort. Ein bei SERVO oder MOTOR EIN eingeschaltetes PROG 5V
lässt den Puls bis zum nächsten Ausschalten weg: der Endlagenlauf zeigt dann
`PORT-PWM EIN, WARTET: ERST SERVO AUS, DANN SERVO EIN`.

PORT-PWM liegt auf OUTPUTS. Das Feld PROG 5V liegt auf SUPPLY; SERVO
schaltet die 5V über SERVO EIN und SERVO EIN + START
([Das Feld PROG 5V](#das-feld-prog-5v)). Ein von SERVO eingeschaltetes
PROG 5V bleibt von einer SERVO-Seite zur nächsten an, den Hub
eingeschlossen. Das Verlassen von SERVO schaltet es aus, auch nach einer
Sitzung der Servoprogrammierung, die es aus- und eingeschaltet hat.

Auf LIVE, SWEEP und RUDER tragen die Zeilen PORT und PROG 5V der Karte
BEREIT bei SERVO AUS mit PORT-PWM oder PROG 5V aus einen grünen Pfeil: PORT
zeigt `J1-4 PWM AUS`, PROG 5V `GEHT MIT SERVO AN`. Das 2s-Halten von SERVO EIN schaltet dann PORT-PWM EIN und PROG 5V EIN,
wartet bis zu 1000ms auf ihre Rückmeldung, schaltet das Servosignal ein
und wartet bis zu 500ms auf seine Bestätigung. Ein Schritt, der scheitert, nennt sich im
Alarmband und schaltet alle Ausgänge aus. SERVO AUS schaltet das Servosignal
und PROG 5V aus
([Servo: SERVO EIN schaltet die Versorgung](Servo-de.md#servo-ein-schaltet-die-versorgung-auf-live-sweep-und-ruder)).

RUDER AUTO und LIMIT RUN brauchen keinen Schritt von Hand: ihr 2s
HALTEN: SERVO EIN + START schaltet bei SERVO AUS PORT-PWM EIN, dann PROG 5V EIN,
wartet bis zu 1000ms auf die Rückmeldung EIN von PROG 5V, das PWM-Bit des
Ports (vor dem Einschalten gesetzt) und ein INA3221-Messfenster, das nach beiden
begann, schaltet SERVO ein, wartet bis zu 500ms auf SERVO EIN und startet den Lauf.
Der Puls läuft ab dem Einschalten ([Servo: AUTO-Endpoints](Servo-de.md#auto-endpoints),
[Servo: Starten](Servo-de.md#starten)). Ihre Karte BEREIT zeigt bei SERVO AUS
`START SCHALTET EIN` auf den Zeilen PROG 5V und PORT-PWM. Ein
fehlgeschlagener Schritt nennt sich im Alarmband und endet mit SERVO
AUS, PROG 5V aus.

## S.BUS-Servos an J2

Eine J2-Position trägt eine S.BUS-Leitung: OUTPUTS belegt J2-1 bis J2-4 als
S.BUS oder S.BUS FAST, und der Signalpin ist die Leitung, 100.000 Baud, 8 Bit,
gerade Parität, 2 Stoppbits, invertiert, im Ruhezustand low, über den 120Ω
Widerstand der Position ([S.BUS-Ausgang](Link-de.md#sbus-ausgang)). Bis zu 8
S.BUS-Servos hängen an diesem einen Pin, jedes auf seinen eigenen Kanal 1 bis 8
eingestellt (an dem Servo selbst oder mit seinem Programmiergerät); die
Signaldrähte der Servos sind an einem Punkt oder an einem Hub verbunden, und +
und GND gehen an die Schiene der Position (J2-Positionen 1 und 2
VCC_SERVOPORT_A, 3 und 4 VCC_SERVOPORT_B), die das PD mini speist. Die
anderen drei J2-Positionen führen keinen eigenen PWM-Ausgang, solange der
S.BUS-Slot belegt ist: der Slot nimmt alle 8 Kanäle der Bank, wie PPM. Eine
Position lässt sich stattdessen als COPY S.BUS belegen: Ihr PWM-Pin trägt dann
den Puls eines Kanals der Leitung, CH 1 bis CH 8 nach der Liste von OUTPUTS, für
ein Servo an einer PWM-Leitung neben den S.BUS-Servos
([Screens](Screens-setup-de.md#outputs)). Die Leitung und bis zu 3 Kopien füllen die
4 Positionen. Ein S.BUS-Servo braucht
die PWM-Pulsrate nicht; PULSRATE der Seite SERVO gilt nur für PWM-Ausgänge.

Wie viele Servos eine Schiene trägt, bestimmen die Strombegrenzung des PD mini
und der Strom jedes Servos; es wird hier nicht berechnet. Eine Schiene zeigt
ihren Strom auf SCHIENE A oder B ([Der Strommonitor](#der-strommonitor)).
Der Anschluss des S.BUS-Signaldrahts eines Servos an einen 3,3V-Logikpin über
den 120Ω-Widerstand ist mit keinem Servo gemessen; der Eingangspegel der
S.BUS-Servos und die Länge einer Daisy-Chain, die sie annehmen, sind nicht
gemessen.

## Versorgung

| Teil | Eingang | Ausgang | Geschaltet von |
| --- | --- | --- | --- |
| M6, USB-C-PD-Trigger (Power Delivery) | USB-C | das Netz +15V | sein DIP-Schalter stellt 5V, 9V, 12V, 15V oder 20V |
| M7, Buck | das Netz +15V | 5V, VCC_PROGPORT_DCDC: die Programmierports an J1 | EN an GPIO 21, mit einem Pull-down an EN |
| M8, Buck | das Netz +15V | +5V: VBUS des Moduls und J7 | immer an |
| PD mini, an J8 | sein eigener Eingang | VCC_PDMINI: die Servoschienen A und B an J2 | die SUPPLY-Page: NETZTEIL EIN auf SUPPLY, SERVO EIN auf SERVO, das Feld der Servoversorgung auf RECEIVER ([Empfänger](Receivers-de.md#die-servoversorgung)) |

M7 versorgt die Programmierports mit festen 5V, unabhängig vom PD mini.
Während einer KST- oder Hitec-Sitzung kannst du den PD mini weiter
bedienen: SUPPLY nimmt NETZTEIL EIN und
Sollwerte an, die es während einer Sitzung auf anderen Platinen
ablehnt. KST- und Chaservo-Servos werden mit 5V programmiert. Auf dem
Carrier kann die Servoprogrammierung die Spannung der Programmierports
nicht ändern. Ihre Liste WEITERES zeigt
`PROGRAMMIERSPANNUNG: 5V FEST, GPIO 21` und bietet keine Einstellung für
Spannung oder Strom an.

Die Servoprogrammierung für KST und Hitec schaltet GPIO 21 während einer
Sitzung über die Page PROG_SUPPLY ein und aus (Link 4.32). Manuell
schaltest du sie im Feld PROG 5V unter LIVE auf SUPPLY oder auf RECEIVER: Halte PROG 5V EIN für 2s oder drücke
PROG 5V AUS, das beim Aufsetzen wirkt. Das ist bei SERVO und MOTOR AUS oder EIN möglich, wie NETZTEIL EIN
des PD mini. Das Feld nennt den Pin,
`PROG-PORTS 5V, GPIO 21: AUS` (auf RECEIVER mit dem schmaleren Feld stehen
`PROG-PORTS 5V: EIN` und `UNBEKANNT` ohne ihn), und zeigt das letzte Fenster von 50ms an
0x40 CH3 mit seiner Leistung, `5.02V  0.120A  0.60W`, und rechts davon
eine Grafik der Fenster von 72 x 20px
([Der Strommonitor](#der-strommonitor)). Solange
die Sitzung eines Programmers die 5V hält, nimmt das Feld keinen Druck an
und zeigt `BELEGT VON J1-n PROG-PORT`. SUPPLY zeigt den Zustand auch unter
OUTPUT: `PROG-PORTS 5V, GPIO 21: EIN` oder `AUS`. Jeder Fehler, ein verlorener
Heartbeat und ein stummer Link schalten sie aus; ein Schreiben in den
Speicher des Servos hält sie an, bis es endet, höchstens 10000ms
([Sicherheit, Die 5V der Programmierports auf dem Carrier](Safety-de.md#die-5v-der-programmierports-auf-dem-carrier)).

Der IOmcu treibt GPIO 21 ab der ersten Anweisung von `main()` low. Solange
der IOmcu GPIO 21 nicht treibt (im Reset, im BOOTSEL, ohne Versorgung),
hält der Pull-down an EN M7 aus.

### Die Eingangsversorgung

Der DIP-Schalter von M6 steht auf dem Carrier auf 15V. M7 macht die 5V der
Programmierports aus dem Netz +15V, also lässt eine Eingangsquelle, die
stattdessen 5V liefert, M7 unter 5V: ein VERBINDEN von KST oder Hitec
findet dann kein Servo.

Der PD mini an J8 läuft aus demselben Eingang und meldet seine
Eingangsspannung. Der IOmcu liest sie alle 500ms, solange der PD mini
aktiviert ist und antwortet, mit seinem Ausgang ein oder aus; das Panel
liest die Page SUPPLY alle 100ms. Solange dieser Messwert unter 13,5V liegt
(`PROG5V_INPUT_MIN_MV`: 15V weniger 10%, Raum für den Messwert und den
Spannungsabfall im Kabel), warnt das Panel und lehnt ab:

| Wo | Was es zeigt oder tut |
| --- | --- |
| Das Warnband, einmal, sobald der Messwert unter 13,5V fällt, zurückgenommen bei 13,5V oder mehr | `EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN` |
| Die Kopfzeile von SUPPLY, rot | `PD MINI TX GPIO 7 RX GPIO 6   EINGANG 5.1V < 15V` |
| Die zweite Zeile des Felds PROG 5V, rot | `EINGANG 5.1V: BENÖTIGT 15V` |
| PROG 5V EIN | Nimmt kein Halten an; das Warnband nennt den Eingang. Ein Eingang, der während der 2s Halten niedrig wird, beendet es ebenso, und der Steuer-Task lehnt ein ON ab, das ihn bei niedrigem Eingang erreicht, und schreibt nichts. |
| Die Zeile PROG 5V der Karte BEREIT auf KST, HITEC, LIMIT RUN und RUDER AUTO, rot | `EINGANG 5.1V < 15V`; ein Tippen nennt den Eingang im Warnband. |
| VERBINDEN auf KST und HITEC | Nimmt kein Halten an; das Warnband nennt den Eingang. Ein Eingang, der während der 2s Halten niedrig wird, beendet es ebenso. Die Sitzung bleibt in PWM, die 5V aus. |
| SERVO EIN + START auf LIMIT RUN und RUDER AUTO | Abgelehnt mit `PROG 5V: EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN`; kein Ausgang wird geschaltet. |
| Die Schritte von SERVO EIN und SERVO EIN + START, die PROG 5V schalten, auf jeder SERVO-Ansicht | Ein Eingang, der nach dem Halten niedrig wird, bis zum und im Rücklesen, beendet sie sofort: alle Ausgänge aus, die Fehlerzeile nennt den Eingang. |
| Das VERBINDEN eines Endlagenlaufs oder von RUDER AUTO nach START | Abgelehnt, solange der Eingang niedrig ist; der Lauf endet. |

Die Volt stehen in Zehnteln, abgerundet: 13,49V liest `13.4V`. Ohne
Messwert des PD mini warnt der Eingang nicht: PD mini deaktiviert, nicht
bestückt, ohne Antwort oder das letzte Lesen seiner Page durch das Panel
älter als 1500ms. Diesen Fall
deckt die Prüfung nach PROG 5V EIN ab
([PROG 5V fehlt oder ausgefallen](#prog-5v-fehlt-oder-ausgefallen)). V1
hat keinen anderen Messwert des Eingangs ([Nacharbeit Rev 1](#nacharbeit-rev-1)).

![SUPPLY mit dem Eingang bei 5,1V](img/de/supply-rbmod-input.png)

![KST mit dem Eingang bei 5,1V: VERBINDEN abgelehnt](img/de/servo-kst-rbmod-input.png)

| Ein ON, das nicht greift | Warnung |
| --- | --- |
| kein lebender Heartbeat, FEHLER 10 (NOT_ARMED) | `PROG 5V bleibt aus: kein Heartbeat am IOmcu. Prüfe STOP-Taster und Heartbeat-Leitung.` |
| der Failsafe des IOmcu, FEHLER 01 (NOT_ARMED) | `PROG 5V bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.` |
| ein Port hält die 5V (BAD_VALUE) | `PROG 5V bleibt aus: Eine Programmierung belegt einen Port. Tippe dort auf VERLASSEN.` |
| keine Antwort; das OFF folgt | `PROG 5V EIN wurde nicht bestätigt. Prüfe das CAN-Kabel, dann versuche es neu.` |
| über verlorene Touch-Ereignisse hinweg; SERVO und MOTOR gehen aus | `Beim Einschalten ging eine Berührung verloren, PROG 5V bleibt aus. Halte die Taste erneut.` |
| ein Druck, solange ein Port die 5V hält oder die Page UNBEKANNT liest | `Eine Programmierung belegt einen PROG-Port und dessen 5V. Tippe dort auf VERLASSEN.` |

### Ein 4S-LiPo als Eingang

Ein 4S-LiPo-Akku (Lithium-Polymer) kann den Prüfstand am USB-C-Eingang
anstelle des 15V-Ladegeräts versorgen. Voll hat er 16,8V. Das Panel kann
einen Akku an der Spannung nicht von einem Ladegerät unterscheiden, deshalb
sagt SETUP > PANEL > 4S-LiPo-Wächter, was angeschlossen ist. Der Wächter ist
standardmäßig AUS. Mit AUS erwartet das Panel das 15V-Ladegerät. Schließe
nie Ladegerät und Akku gleichzeitig an.

So schließt du ihn an:

1. Nimm einen Akku mit 4 Zellen (4S), nie einen mit mehr: Ein voller 5S hat 21V.
   Die USB-C-Platine reicht die Akkuspannung unverändert durch, egal was ihr
   DIP-Schalter sagt, und die Wandler dahinter vertragen bis 20V.
2. Du brauchst ein Kabel vom USB-C-Stecker auf XT30 oder XT60, passend zum
   Stecker deines Akkus. Miss vor dem ersten Gebrauch die Polung am Stecker:
   Plus gehört auf VBUS, Minus auf GND. Setze eine 5A-Sicherung in die
   Plusleitung, nah am Akku.
3. Stelle SETUP > PANEL > 4S-LiPo-Wächter auf EIN, solange der Prüfstand noch
   am Ladegerät hängt, und tippe auf SPEICHERN. Er warnt bei 3,0V pro Zelle und
   schaltet nichts ab. Er braucht den PD mini, eingeschaltet unter SUPPLY >
   OPTIONEN > PD MINI.
4. Ziehe das Ladegerät ab und stecke das Kabel mit dem Akku in den
   USB-C-Eingang des Prüfstands. Die XT60-Buchse des Prüfstands ist ein
   Ausgang: Dort kommt nie ein Akku hinein.
5. Stecke den Akku nach dem Gebrauch ab. Der Prüfstand zieht weiter Strom
   daraus, auch wenn alles aus ist.

Mit dem Wächter auf EIN liest das Panel die Spannung des Akkus alle 500ms vom
PD mini und warnt. Es schaltet nichts ab und lehnt kein Einschalten ab.

| Eingang | Was das Panel zeigt |
| --- | --- |
| über 12,0V, bis 17,0V | `AKKU 15.2V 3.80V/ZELLE` in der Kopfzeile von SUPPLY und auf der Kachel SUPPLY im Menü |
| 12,0V oder weniger für 3s, 3,00V pro Zelle | dieselbe Zeile in Rot, der rote Chip AKKU LEER im Band und der Alarm `Akku bei 11.9V, 2.97V pro Zelle: zu niedrig. Stecke den Akku ab.` |
| unter 10,0V für 3s | wie oben, der Alarm lautet `Eingang 9.9V: kein 4S-Akku oder zu tief entladen. Stecke den Akku ab.` |
| über 17,0V für 3s | der rote Chip KEIN 4S und der Alarm `Eingang 20.0V: zu hoch für einen 4S-Akku. Stecke ihn ab, ein voller hat 16.8V.` |
| kein Messwert | `AKKU NICHT ÜBERWACHT` in Bernstein, und nach 10s einmal der Alarm `4S-Akku nicht überwacht: Messwert des PD mini fehlt. Prüfe den PD mini auf SUPPLY.` |

- 3s sind sechs Messwerte des PD mini. Ein kürzerer Einbruch, etwa beim
  Anlaufen eines Servos, löst keine Warnung aus.
- AKKU LEER verschwindet, wenn der Akku 3s lang 12,4V oder mehr hat, 3,10V
  pro Zelle. KEIN 4S verschwindet bei 16,9V oder weniger.
- Ein Alarm steht 30s im Band oder bis zu einem Tippen. Solange der Akku
  niedrig bleibt, kommt er 30s später wieder. Ein Alarm oder Hinweis mit
  anderer Ursache steht erst seine Zeit: Der des Akkus folgt, sobald jener
  geht, und der rote Chip steht so lange schon da.
- AKKU LEER und KEIN 4S halten den Bildschirm hell
  ([Dimmen nach](Screens-setup-de.md#panel-dimmen-nach)). Sie bleiben stehen, wenn
  der Messwert ausfällt: Der letzte lag außerhalb der Grenze.
- Die Regeln aus [Die Eingangsversorgung](#die-eingangsversorgung) gehen nach
  dem letzten Messwert, solange der PD mini antwortet, auch nach einem, der
  älter als 1500ms ist. Sie gelten bei 6,0V statt 13,5V, und ihre Texte
  nennen 6V: `EINGANG 5.1V: BENÖTIGT 6V.
  VERSORGUNGSSPANNUNG PRÜFEN`. M7 macht seine 5V aus 6V bis 20V. Die Warnung
  des Bands vor einem niedrigen Eingang ist dann die des Wächters.
- Der PD mini gibt höchstens seinen Eingang weniger 0,7V ab: 11,3V aus einem
  Akku bei 12,0V.

Aktuelle Einschränkungen:

- Der Wächter trennt den Akku nicht. Das Panel, der IOmcu und die Wandler
  ziehen weiter Strom daraus, bis du ihn absteckst.
- Er liest die Spannung des ganzen Akkus, nicht die einzelner Zellen. Eine
  Zelle kann unter 3,00V liegen, während der Akku mehr als 12,0V hat.
- Er braucht einen PD mini, der eingeschaltet ist und antwortet. Ohne ihn
  ist der Akku nicht überwacht. Ein Messwert, der älter als 1500ms ist, zählt
  als keiner. Ein IOmcu-Image, das das Alter des Messwerts nicht meldet
  (Flag-Bit 12 der [Page SUPPLY](Link-de.md)), lässt die letzte Spannung
  stehen, solange der PD mini auf alles außer der Eingangsabfrage antwortet;
  aktualisiere den IOmcu zusammen mit dem Panel. Die Firmware liest den
  Teiler der V2 an GPIO 26 nicht: Der IOmcu hält eine V1, deren Version nie gewählt wurde, für
  eine V2.
- Der Fehler der Eingangsmessung des PD mini ist nicht gemessen. Ein Fehler
  von 0,1V am Eingang sind 0,025V pro Zelle.
- Ein 15V-Ladegerät mit dem Wächter auf EIN zeigt sich als Akku mit 3,75V pro
  Zelle. Ein Akku mit dem Wächter auf AUS bekommt bei 12,0V keine Warnung,
  und unter 13,5V verlangt das Panel 15V.
- Ein 4S-Akku aus LiHV-Zellen, bis 4,35V pro Zelle geladen, hat 17,4V und
  zeigt KEIN 4S, bis er 16,9V erreicht.

![SUPPLY mit einem 4S-Akku bei 15,2V](img/de/supply-rbmod-pack.png)

![SUPPLY mit dem Akku bei 11,9V: AKKU LEER und sein Alarm](img/de/supply-rbmod-pack-low.png)

![SUPPLY ohne Messwert des Akkus](img/de/supply-rbmod-pack-blind.png)

### Das Feld PROG 5V

Das Feld PROG 5V auf SUPPLY und auf RECEIVER schaltet die 5V von Hand: PROG 5V EIN ist ein
Halten von 2s, PROG 5V AUS wirkt beim Aufsetzen. SERVO hat kein Feld: SERVO EIN auf LIVE,
SWEEP und RUDER und SERVO EIN + START auf LIMIT RUN und RUDER AUTO schalten
die 5V ein, und auf KST und HITEC schaltet ein Druck auf die Zeile der
Versorgung in der Karte BEREIT sie aus. Das Panel beurteilt das ON,
wie es NETZTEIL EIN des PD mini beurteilt:

- Es gilt bei SERVO und MOTOR AUS oder EIN; SERVO oder MOTOR muss dafür nicht an sein.
- Es verfällt, wenn nach dem vollendeten Halten ein STOP, ein AUS oder ein
  Touch-Verlust kam, und solange ein Port die 5V hält. Ein Fehler, ein AUS
  oder ein Neustart des Links nach Beginn des Haltens lehnt es ebenfalls
  ab, auch wenn dieses OFF schon geschrieben ist (`prog_supply_link_cuts()`).
- Es wird einmal als OUTPUT 1 geschrieben und nicht wiederholt. Der IOmcu
  lehnt es ohne lebenden Heartbeat ab (NOT_ARMED) und solange ein Port die
  5V hält (BAD_VALUE); beides und keine Antwort melden eine Warnung
  (die Tabelle oben). Im Failsafe des IOmcu (FEHLER 01) löst das Panel ihn
  zuerst ([Arm-Latch](Safety-de.md#arm-latch)). Ein ON ohne Antwort
  zieht ein OFF nach: der IOmcu kann es genommen haben.
- Ein ON über verlorene Touch-Ereignisse hinweg ist ein Fehler: das Signal und die
  5V aus.
- Ein Fehler, PROG 5V AUS und das Verlassen der Ansicht, deren Feld sie
  einschaltete, schreiben OFF, Letzteres auch bei einem ON unterwegs. Ein
  Fehler verwirft ein ungeschriebenes ON. Das OFF ist auch ein Flag, wie
  NETZTEIL AUS: eine volle Warteschlange verliert es nicht.
- Die 5V bleiben über den Versorgungszyklus einer Servoprogrammierung die
  von SERVO oder SUPPLY, und ein VERBINDEN, das sie einschaltet, macht sie zu
  denen von SERVO. Die Zuordnung endet mit einem angeforderten AUS oder einem
  AUS, das ohne haltenden Port gelesen wird.
- Hält ein Port die 5V, steht beim Verlassen der Ansicht das OFF aus: es wird
  mit der Portfreigabe geschrieben. In der Auszeit eines Versorgungszyklus
  und bei einem laufenden VERBINDEN, das abgebrochen wird, wird es sofort
  geschrieben, und der IOmcu lehnt das ON des Ports dann bis zur Freigabe ab.
  Das Panel liest die Page alle 200ms; die Auszeit beträgt 1000ms bei KST und
  500ms bei der klassischen Hitec-Serie. Die wieder geöffnete Ansicht nimmt
  ein noch nicht geschriebenes OFF zurück.
- Solange ein Port die 5V hält, nimmt das Feld keinen Druck an.
- Firmware-Installation, IOmcu-Update, Flash-Schreiben und WLAN zählen das
  ON ab dem Einreihen in die Warteschlange (`supplies_live_or_coming()`).

### PROG 5V fehlt oder ausgefallen

INA3221 0x40 CH3 misst VCC_PROGPORT_DCDC, den Ausgang von M7. Das Panel
überwacht ihn bei jedem ON, das die Page PROG_SUPPLY liest: dem des
Felds PROG 5V, dem ON von SERVO EIN und von SERVO EIN + START und dem einer KST- oder
Hitec-Sitzung. Die Page muss GPIO 21 als eingeschaltet melden oder das ON
des Panels bestätigt haben, und der Heartbeat muss laufen. Die
Überwachung beurteilt jedes Fenster von 50ms nach seiner mittleren
Busspannung:

- **Fehlt:** kein Fenster mit 4750mV oder mehr bis 200ms nach dem ON
  (`PROG5V_MIN_MV`, 5V weniger 5%, die Untergrenze der 5V von USB;
  `PROG5V_REACH_MS`, die Leseperiode der Page). Das erste neue Fenster,
  das bei oder nach 200ms gelesen wird, entscheidet. Aus einem Eingang von
  5V kann M7 keine 5V machen; was er dann liefert, ist nicht gemessen.
- **Ausgefallen:** nachdem ein Fenster 4750mV oder mehr gelesen hat, zwei
  aufeinanderfolgende neue Fenster unter 3000mV (`PROG5V_LOST_MV`), beide
  frühestens 500ms nach dem ON gelesen.

Nur der Start muss 4750mV erreichen. Unter der Last eines Servos ziehen
der Shunt und die Lastregelung von M7 den Messwert gegen 4750mV, und ein
Lauf wird dafür nicht gestoppt. 3000mV liegen unter der
Unterspannungsabschaltung von M7 bei 3,25V: ein abgeschalteter Ausgang
fällt auf nahe 0V.

Der Regler von M7, am ehesten ein JoulWatt JW5068A (am Modul nicht
bestätigt), schaltet seinen Ausgang bei Überspannung (über 6,0V für 20us)
oder Unterspannung (unter 3,25V für 200us) ab und hält ihn aus. Er startet
erst wieder, wenn EN umschaltet. Die bekannte Ursache auf dem Carrier ist
die Abschaltung bei Überspannung: ein Servo an einem Programmierport, das
bremst, speist Energie in die 5V zurück, die M7 nicht aufnehmen kann. Eine
Z-Diode an der Schiene nimmt sie auf einer nachgearbeiteten Platine auf
([Nacharbeit Rev 1](#nacharbeit-rev-1), Punkt 3). Die Page PROG_SUPPLY
meldet GPIO 21 dabei weiterhin als eingeschaltet.

Beides ist ein Prüfstandsfehler:

- SERVO und MOTOR aus, alle Ausgänge aus und das OFF der Page
  ([Sicherheit, Fehler](Safety-de.md#fehler)). Das nächste PROG 5V EIN
  schaltet EN um und hebt die Abschaltung von M7 auf.
- Das Band, fehlt: `PROG 5V FEHLT: 3.1V NACH 200ms. VERSORGUNGSSPANNUNG PRÜFEN`;
  ausgefallen: `PROG 5V brach ein (INA3221 0x40 CH3: 0.12V), alles aus. Prüfe Servo und Kabel.`
- Die Konsole, englisch: `PROG 5V missing: INA3221 0x40 CH3 read 3.10V
  200ms after ON. All outputs off.` oder `PROG 5V lost: INA3221 0x40 CH3
  read 0.12V, 0.08V in 2 windows, 640ms after ON. All outputs off.`
- Ein Fehler je ON: keiner mehr, bis die 5V aus und wieder ein waren.

Die 200ms zählen ab dem Moment, in dem das Panel das ON sieht: dem
bestätigten Schreiben des ON aus dem Feld oder dem ersten Lesen der Page,
das das ON einer Sitzung zeigt. Ein Fenster dauert 50ms, und das Panel
liest alle 40ms eines, also werden in 200ms mindestens zwei ganze Fenster
nach dem ON gelesen. Zwei Fenster für einen Ausfall halten das Absinken
eines belasteten Ports vom Auslösen ab. Jedes Fenster zählt einmal, nach
seiner Nummer. Ein verlangtes AUS, von Hand oder durch einen Fehler,
startet die 500ms neu und hält ein fehlendes 5V bis dahin zurück: die
Page liest die 5V bis zu ihrem nächsten Lesen als ein, höchstens 200ms.

Eine KST- oder Hitec-Sitzung schaltet die 5V selbst aus und ein: ein
Schienenzyklus von KST hält sie 1000ms aus, der Einstieg eines klassischen
Hitec 500ms. Das Panel sieht GPIO 21 nur bei seinen Lesungen der Page, alle
200ms. Solange eine Sitzung die 5V hält, wartet ein Befund auf ein Lesen
der Page nach ihm, das GPIO 21 noch als ein liest; ein Lesen, das sie als
aus zeigt, oder ein Fenster, das nicht niedrig ist (4750mV oder mehr,
bevor die 5V kamen, 3000mV oder mehr danach), verwirft ihn. Das Fenster
wird zuerst beurteilt: das Panel liest in einem Durchlauf PROG_SUPPLY vor
den Fenstern, also verwirft ein wieder gutes Fenster den Befund auch im
selben Durchlauf wie das Lesen der Page, das ihn bestätigen würde. Der
Fehler einer Sitzung kommt deshalb bis zu 200ms später als der des Felds.

Die Regel ist `shared/safety/prog5v_lost.c` unter `test_prog5v_lost`;
`test_prog5v_wire` treibt sie mit den Pages wie das Panel.

Aktuelle Einschränkungen:

- Die Überwachung benötigt einen INA3221-Kanal für PROG 5V und
  ausgelesene Fenster dieses Kanals. Sie fehlt bei ungültiger Map,
  fehlender Kanalzuordnung oder ausbleibenden Fenstern, etwa weil das
  Bauteil offline oder der Link unterbrochen ist. Auf einer Platine
  ohne Schalter PROG_SUPPLY fehlt die Überwachung von PROG 5V ebenfalls.
- Eine Sitzung, die die 5V zwischen zwei Lesungen der Page (unter 200ms)
  aus- und wieder einschaltet und sie über das Lesen nach einem Befund
  aus lässt, löst die Überwachung aus. Keine Sitzung der Firmware
  schaltet sie kürzer als 500ms aus, außer dem Einstieg eines Hitec der
  D-Serie mit einer Auszeit von 0ms.
- Eine Last, die die 5V zwei Fenster lang unter 3000mV hält, etwa ein
  blockiertes Servo über der Stromgrenze von M7, ist ein Ausfall. Die
  Stromgrenze von M7 ist nicht gemessen.
- Die Erkennungszeit auf der Hardware ist nicht gemessen. Nach der Regel
  sind es für fehlende 5V 200ms bis etwa 240ms nach dem ON und für einen
  Ausfall 2 neue Fenster nach dem Ausfall, etwa 100ms, dazu die 500ms
  nach dem ON; unter einer Sitzung bis zu 200ms mehr.

![SUPPLY auf dem Carrier](img/de/supply-rbmod.png)

![LIVE auf dem Carrier: PORT und PROG 5V mit grünem Pfeil, SERVO EIN schaltet sie ein](img/de/servo-rbmod.png)

![Der KST-Programmer hält die 5V](img/de/servo-kst-rbmod.png)

## Der Strommonitor

Ein INA3221 (M5) am Sensorbus auf Adresse 0x40 überwacht die drei
Versorgungen. Sein VS liegt an +3,3V. Sein VPU hat auf dem Carrier kein Netz. Die
I2C-Pull-ups des Moduls sind die Pull-ups von Bus 1:
die Firmware betreibt Bus 1 (GPIO 16 SDA, GPIO 17 SCL) mit abgeschalteten
Pad-Pulls des RP2350.

| Kanal | Von | Nach |
| --- | --- | --- |
| CH1 | VCC_PDMINI | VCC_SERVOPORT_B, J2 Positionen 3 und 4 |
| CH2 | VCC_PDMINI | VCC_SERVOPORT_A, J2 Positionen 1 und 2 |
| CH3 | VCC_PROGPORT_DCDC (M7) | VCC_PROGPORT, J1 |

Bauteil und Kanalzuordnungen sind fest. Auf SENSE_MAP hält der IOmcu
das Bauteil als bestückt markiert und jeden Kanal seiner Schiene
zugeordnet. Er lehnt Maps ab, die eine dieser Zuordnungen ändern
([Link, Boards mit verlöteten Pins](Link-de.md#boards-mit-verlöteten-pins)).
SETUP > SENSORS zeigt diese Zeilen ohne Tasten zum Bearbeiten:

| Zeile | Zeigt |
| --- | --- |
| 0x40 bestückt | EIN |
| 0x40 CH1 misst | SCHIENE B (J2-3, J2-4) |
| 0x40 CH2 misst | SCHIENE A (J2-1, J2-2) |
| 0x40 CH3 misst | PROG PORTS 5V (J1-1 bis J1-4) |

![SENSORS auf dem Carrier](img/de/setup-sensors-rbmod.png)

- Shunts und Grenzen lassen sich wie an jedem Prüfstand einstellen: Shunt
  AUS oder 5,0 bis 1000,0mΩ, Vorgabe 100,0mΩ; Grenze AUS oder 10 bis
  32767mA ([Bildschirme: SENSORS](Screens-setup-de.md#sensors-die-ina3221-bausteine)).
  M5 ist das DAOKAI-Modul mit Shunts von 0,1Ω, 100,0mΩ, der Vorgabe.
- 0x41 bis 0x43 sind frei für Bausteine an J5.
- Der Kanal, der mit 1kHz gelesen wird und den der Servotest und der
  Bildschirm SERVO lesen, ist die Schiene des niedrigsten GPIO, den der
  Servotester als SERVO PWM treibt: CH2 für GPIO 1 oder GPIO 2, CH1 für
  GPIO 4 oder GPIO 5. Mit SERVO PWM auf beiden Schienen liest er nur die
  Schiene des niedrigsten GPIO. Mit einem Programmierport als Ziel des
  Testers ist es CH3.
- Mit PORT auf den Ausgängen des Prüfstands und keinem als SERVO PWM
  zugeordneten Ausgang überwacht kein Kanal das Ziel, und keiner wird mit
  1kHz gelesen. Der Endlagenlauf meldet dann `KEIN SERVO-PWM-PIN` und RUDER
  AUTO `AUTO PROGRAMMIERT EIN SERVO AM PROG-PORT`, jeweils vor jeder
  Zeile zum INA3221 ([Servo](Servo-de.md#auto-endpoints)).
- SERVO benennt das Messgerät nach seiner Schiene: `INA SCHIENE A` in der
  Schienenzeile unter jeder BEREIT-Karte und über dem Plot der Schiene,
  `INA3221 SCHIENE A` in der Zeile MESSGERÄT der Karten TEST, LIMIT RUN
  und RUDER AUTO.
  Das Band nennt die Schiene eines Kanals über seiner Grenze:
  `INA3221 0x40 CH2 (SCHIENE A) ging über seine Grenze von 0.80A. Prüfe die Last.`. Die Zeile
  ÜBERWACHT VON jedes Programmierports nennt CH3, `INA3221 PROG 5V`. Die
  Spalten der Laufaufzeichnung heißen `rail b`, `rail a` und `prog 5v`.
- Ein IOmcu-Image älter als Protokoll 4.33 lehnt die Map des Carriers ab:
  0x40 zeigt `VOM IOMCU ABGELEHNT`, bis der IOmcu das Image des
  Panels fährt.

### Vollausschlag der Schienenkanäle

Der INA3221 liest ±163,84mV über einem Shunt in Schritten von 40µV. Mit den
Shunts von 0,1Ω des Moduls ist der Vollausschlag 1,64A und ein Schritt
0,4mA. Ein Strom über 1,64A zeigt 1,64A. Der IOmcu liest den Kanal der
Servoschiene, CH1 oder CH2, mit 1kHz. Hochvolt-Servos ziehen bei Bewegungen
Spitzen von wenigen ms über 1,64A. Gemessen mit einem KST X10 an 8,2V in
einem Sweep von 388s: der Mittelwert der 50ms-Fenster von Schiene A lief
von 0,13A bis 0,47A, die Fensterspitze stand in 2805 von 7777 Fenstern am
Vollausschlag von 1,638A, und die Schiene fiel auf 7,93V. Jede neue Übersteuerung löst auf
dem Band `INA3221 0x40 CH2 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.` aus. Die Meldung schaltet nichts ab.

Die Änderung, die die Grenze verschiebt, sind 0,05Ω statt 0,1Ω an CH1 und
CH2. Zwei Wege führen dorthin:

- Den bestückten R100 durch 0,05Ω (R050) ersetzen, gleiche Bauform.
- Ohne Auslöten: einen zweiten R100 (0,1Ω, gleiche Bauform) auf den
  bestückten löten. Beide parallel sind 0,05Ω.

Dann `0x40 CH1 Shunt` und `0x40 CH2 Shunt` unter SETUP > SENSORS auf
50,0mΩ setzen. Der Vollausschlag ist dann 3,28A und ein Schritt 0,8mA. Die
Shunt-Zeilen müssen das bestückte Bauteil nennen: mit 0,05Ω bestückt und
100,0mΩ eingestellt sind die Messwerte halb so hoch wie der Strom. CH3, die
Programmierports, behält 100,0mΩ. Ob 3,28A alle Spitzen eines größeren
Servos abdeckt, ist nicht gemessen.

Der Schalter `Messbereichswarnung` unter SETUP > SENSORS > SENSORBUS (ab
Werk EIN) blendet diese Meldung und die Messbereichsmeldung des INA228 auf
dem Band aus. AUS ändert sonst nichts: Messwerte, die ÜBERSTEUERT-Markierungen
in Plots und Lauf-Logs und die Zähler übersteuerter Messungen bleiben. Der
Schalter hebt die Grenze nicht an.

## Das Image

| Build | Dateien | Release-Asset |
| --- | --- | --- |
| `cmake -S firmware/iomcu -B firmware/iomcu/build-rbmod -DIOMCU_BOARD=rbmod` | `rcbench-iomcu-rbmod-install.uf2`, `rcbench-iomcu-rbmod.uf2`, `rcbench-iomcu-rbmod-pt.uf2`, `rcbench-iomcu-rbmod.bin`, `rcbench-iomcu-rbmod.elf` und das Logic-Analyser-Image `rcbench-iomcu-rbmod-la.uf2`, `.bin` und `.elf` | `rcbench-iomcu-rbmod-vX.Y.Z.zip` |

Verwende für die erste Installation die Install-UF2 (USB Flashing
Format) über USB, wie unter
[Erster Lauf](FirstRun-de.md#aus-den-release-assets) beschrieben. Danach
bietet das Panel jedem IOmcu das Image für dessen gemeldetes Board an.

## Das generische Image auf dem Carrier

Das generische Image, `rcbench-iomcu`, meldet auch auf dem Carrier Board 1
(das von Hand verdrahtete Modul). Dieses Image kennt die Pins des Carriers
nicht: J1 und J2 haben am Panel keine Namen, PD mini TX und RX zeigen -1, bis
sie eingestellt sind, und 0x40 ist in den Einstellungen nicht bestückt. Das
Panel bietet das Image des Carriers, `rcbench-iomcu-rbmod`, in zwei Fällen
an: Du beantwortest seine Frage mit JA, oder zwei feste Teile des Carriers
antworten dem generischen Image.

### Die Frage

Bei der ersten Verbindung mit einem IOmcu auf dem generischen Image fragt das
Panel `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?`. Dafür ist keine Einstellung
nötig.

![Die Frage nach dem rbmod-Carrier](img/de/board-ask.png)

| Antwort | Was folgt |
| --- | --- |
| JA | UPDATES öffnet, und Schritt 2 IOMCU bietet `rcbench-iomcu-rbmod` an. Vor den 2s Halten dort wird nichts installiert. JA wird gespeichert (Schlüssel `rbmod_said`), bis ein IOmcu Board 2 meldet; das Angebot steht deshalb auch nach einem Neustart des Panels. |
| NEIN | Die Antwort wird gespeichert (derselbe Schlüssel), und die Frage kommt nicht wieder. SETUP > IOMCU zeigt sie unter RBMOD-CARRIER; ERNEUT FRAGEN öffnet dort die Frage. |
| X oder das HOME-Schild | Die Frage schließt und kommt beim nächsten Start des Panels wieder. |

- Das Image ist Teil der Panel-Firmware: Der Schritt braucht kein WLAN, kein
  Release von GitHub und keine SD-Karte. Er ist grau, solange SERVO oder
  MOTOR EIN ist, der Netzteilausgang an ist, das WLAN des Panels an ist oder
  das Panel installiert, und nennt den Grund.
- Ist ein neueres Panel-Release bekannt, kommt zuerst Schritt 1 PANEL. Seine
  Karte sagt `Danach installiert Schritt 2 IOMCU das Carrier-Image. SCHRITT
  ÜBERSPRINGEN führt direkt dorthin.` Nach der Installation startet das
  Panel neu, und Schritt 2 bietet dann das Image des Carriers an: JA ist
  gespeichert.
- Das Panel fragt nur nach einem IOmcu, der Board 1 mit seinem normalen Image
  meldet, nach einer Build-Prüfung, die denselben oder einen anderen Build
  fand, und nur, wenn der Panel-Build `rcbench-iomcu-rbmod` enthält. Ein
  IOmcu, der ein anderes Board meldet oder mit dem Logic-Analyser-Image läuft,
  löst nie eine Frage aus, ebenso einer, der kein Update über CAN annimmt:
  Lade dort `rcbench-iomcu-rbmod-install.uf2` über USB.
- Die Frage öffnet im Menü (OVERVIEW), 3s nach dieser Prüfung. Sie wartet,
  solange SERVO, MOTOR oder das Modulsignal EIN ist, ein Ausgang, ein Lauf
  oder eine Sitzung an ist, ein Update läuft, ein STOP gesetzt ist oder
  ein FAULT oder ein Alarm ansteht, und bis 1s lang niemand das Panel berührt
  hat. In den ersten 700ms sind ihre Tasten grau und nehmen nichts an. Kommt
  eines davon, während die Frage offen ist, nimmt sie keine Antwort an,
  schließt, sobald kein Finger auf dem Panel liegt, und kommt danach im Menü
  wieder. Mit gespeichertem NEIN kommt eine mit ERNEUT FRAGEN geöffnete Frage
  nicht wieder: Tippe noch einmal auf ERNEUT FRAGEN.
  FAULT 01 (LINK SILENT) allein hält sie nicht zurück: Der IOmcu meldet ihn
  nach einem Neustart des Panels bis zum nächsten Einschalten.
- Band und STOP wirken, während die Frage offen ist. Die Frage sendet nichts
  an den IOmcu, treibt keinen Pin und schaltet keinen Ausgang.
- Das Angebot des generischen Images wartet, bis die Frage beantwortet oder
  geschlossen ist, auch solange die offene Frage unterbrochen ist und
  wiederkommt.
- Eine Antwort gilt für jeden IOmcu, der an diesem Panel Board 1 meldet, auch
  für ein später eingesetztes Modul: IDENTITY enthält keine Seriennummer.
  Tippe nach NEIN und einem Umzug auf den Carrier auf ERNEUT FRAGEN. Die zwei
  Signale unten geben das Angebot auch bei gespeichertem NEIN. Einem IOmcu
  eines anderen Boards wird das Image des Carriers nie angeboten.
- Um JA zurückzunehmen, tippe auf ERNEUT FRAGEN und antworte mit NEIN: Das
  Angebot des Carrier-Images entfällt, und der Build wird wieder gegen das
  generische Image geprüft.
- Eine Einstellungsdatei bringt die Antwort auf das Panel, das sie lädt.
    ZURÜCKSETZEN auf einer SETUP-Liste ändert sie nicht.

### Die zwei Signale

Ohne Antwort bietet das Panel das Image an, wenn beide Teile antworten:

| Signal | Was das Panel über den Link liest |
| --- | --- |
| Der Strommonitor | SENSE hält SDA GPIO 16 und SCL GPIO 17 und den INA3221 an 0x40; FLAGS hat ONLINE und ID_OK und nicht ID_WRONG; die Die-ID ist 0x3220 |
| Der PD mini | SUPPLY hält TX GPIO 7 und RX GPIO 6, und das Modul antwortet (FLAGS Bit 0) |

- Beide Signale sind nötig. Eines allein gibt keine Warnung und kein
  Angebot: Ein INA3221-Modul an 0x40 auf GPIO 16/17 ist die
  Standardverdrahtung eines von Hand gebauten Prüfstands, und ein PD mini
  auf GPIO 7/6 ist eine Pinwahl, die jedem Prüfstand offensteht.
- Jedes Signal braucht die Einstellungen des Panels für das Teil: unter
  SENSORS den Sensorbus auf GPIO 16 / 17 (Standard) und 0x40 bestückt, in
  den PD-mini-Einstellungen von SUPPLY den PD mini aktiv auf TX GPIO 7 und
  RX GPIO 6. Fehlt eines davon, erkennt das Panel den Carrier nicht von
  selbst. Es tastet die Pins nicht ab.
- Die Schienen sind kein Signal: Mit ausgeschaltetem Ausgang des PD mini
  und nicht getriebenem GPIO 21 lesen CH1 bis CH3 auf jedem Board fast 0V.
- Kein Angebot, solange der IOmcu das Logic-Analyser-Image verwendet, und
  keines an ein anderes Board als 1.
- Das Panel prüft nach der Build-Prüfung jedes Verbindungsaufbaus, die
  denselben oder einen anderen Build fand. Das Angebot ist das normale IOmcu-Angebot mit dem
  Image des Carriers: Das Band nennt das Image, der Schritt IOMCU von
  UPDATES nennt den Grund, und 2s Halten installiert es mit denselben
  Sperren (SERVO und MOTOR AUS, Netzteilausgang aus, WLAN aus, keine Panel-Installation)
  ([Bildschirme: IOmcu-Update](Screens-setup-de.md#iomcu-update)). Der Panel-Build
  enthält das Image nur, wenn er `rcbench-iomcu-rbmod` einbettet
  (RCBENCH_IOMCU_RBMOD_BIN); jeder Release-Panel-Build tut das.
- Nach der Installation meldet der IOmcu Board 2 und nimmt den normalen
  Weg: Sein Build wird gegen `rcbench-iomcu-rbmod` geprüft.

## Am Panel

Das Panel liest Board 2 vom IOmcu und zeigt die Pins des Carriers als
fest:

- SETUP > OUTPUTS zeigt J2-1 bis J2-4 als die vier Zellen des Rasters.
  Ein Flächen- und ein Gasprotokoll auf J2-3 und J2-4 zusammen werden
  mit Namen abgelehnt. Die Einträge `J1-1 PROG-PORT` bis `J1-4 PROG-PORT`
  nennen ihren GPIO, bieten keinen Pin und keine Funktion an und bieten ab
  Protokoll 4.48 SERVO-TESTER und PORT-PWM an
  ([Der Programmierport](#der-programmierport);
  [Bildschirme: Auf dem rbmod-Carrier](Screens-setup-de.md#auf-dem-rbmod-carrier)).
- SETUP > SENSORS zeigt Sensor SDA und SCL sowie Tap pin auf den Pins des
  Carriers, ohne Tasten und ohne Tastenfeld, der Eintrag SENSORBUS lautet
  `GPIO 16 / 17 VERLÖTET`, und 0x40 ist bestückt mit seinen drei Kanälen auf
  den Schienen, ohne Tasten ([Der Strommonitor](#der-strommonitor)).
- Der Abschnitt PD MINI der SUPPLY-Optionen zeigt PD mini TX und RX auf den Pins des Carriers, ohne
  Tasten und ohne Tastenfeld.
- Eine Kachel LAYOUT öffnet LAYOUT: J2, dann J1, Positionen 1 bis 4 von
  links nach rechts, wie die untere Wand sie zeigt, mit Rolle, GPIO, Netz
  am + und dem gebundenen Protokoll jeder Position, die weiteren Stecker,
  die Wahl CARRIER, V1 oder V2, und die untere Wand maßstäblich mit 5,6px/mm
  ([Bildschirme: Layout](Screens-setup-de.md#layout)).
- Die Bildschirme, die einen verlöteten Pin einstellen oder wählen,
  zeichnen die Ports des Gehäuses daneben: OUTPUTS das Paar J2 und J1 mit
  der unteren Wand rechts vom Raster, die Positionen des gewählten
  Protokolls oder des gezeigten PROG-PORT hervorgehoben; die PORT-Liste
  von SERVO und die PORT-Listen von KST und HITEC J1 und J2 rechts der
  Einträge; die Zeilen PD mini TX und RX von SUPPLY J6, die Zeilen Sensor
  SDA und SCL von SENSORS J5 und die Zeilen von 0x40 auf einer
  Servoschiene J2 mit den zwei Positionen der Schiene umrahmt.

![SETUP auf dem Carrier, LAYOUT die letzte Kachel](img/de/setup-rbmod.png)

![LAYOUT bei V2](img/de/layout-rbmod.png)

![LAYOUT bei V1](img/de/layout-rbmod-v1.png)

## Nacharbeit Rev 1

Jede Platine V1 benötigt drei manuelle Änderungen. Das
Carrier-Image setzt voraus, dass die Punkte 1 und 2 umgesetzt sind;
Punkt 3 setzt es nicht voraus. Bei V2 sind die Punkte 1 und 2 im
Platinenlayout enthalten, Punkt 3 als D2, eine Z-Diode 5,6V im Gehäuse
SMB von VCC_PROGPORT_DCDC (Ausgang von M7) nach GND. D2 ist eine onsemi
1SMB5919BT3G ([SMD-Teile](BuildCarrier-de.md#smd-teile)).

V2 ergänzt außerdem einen Spannungsteiler vom Netz +15V an
GPIO 26 (ADC0, auf dem Carrier seit Punkt 1 unbenutzt): 100kΩ oben, 10kΩ
unten und 100nF am Pin. Er liest 1,36V bei 15V, 1,82V bei 20V (die höchste
DIP-Einstellung von M6) und 0,45V bei 5V, alles unter den 3,3V des Pins.
Damit kann das Panel ab dem Einschalten vor einer niedrigen
Eingangsversorgung warnen, auch ohne bestückten PD mini. V1 hat keinen
solchen Teiler, und die Firmware liest GPIO 26 nicht: auf V1 kommt die
Warnung aus dem Eingangsmesswert des PD mini
([Die Eingangsversorgung](#die-eingangsversorgung)).

| # | Änderung | Grund | Die Firmware verlässt sich darauf |
| --- | --- | --- | --- |
| 1 | J1 Position 4, über R1, wechselt von GPIO 26 auf GPIO 15: die Leiterbahn wird unter dem Serienwiderstand R1 getrennt, und ein Fädeldraht läuft von R1 zu GPIO 15. Bis dahin kommt nichts in Position 4, das 5V auf sein Signal legt. | GPIO 26 ist ein ADC-Pin und nicht 5V-fest. Ein Pull-up von Hitec oder KST legt die Servoversorgung auf die Programmierleitung. | J1-4 ist bei V1 GPIO 15. GPIO 26 bleibt unbenutzt. |
| 2 | Ein Pull-down von 2kΩ bis 5kΩ von EN an M7 (das Netz von GPIO 21) nach GND. | EN des Buck-Moduls liest offen als an. Ohne den Pull-down sind die 5V der Programmierports an, solange der IOmcu im Reset, im BOOTSEL oder ohne Versorgung ist. | Die Versorgung der Programmierports ist aus, solange GPIO 21 nicht high getrieben wird. |
| 3 | Eine Z-Diode 5,6V mit 2W oder 5W vom Ausgang von M7 (VCC_PROGPORT_DCDC) nach GND, Kathode an der Schiene, zum Beispiel SMBJ5339B-TP (5,6V 5W, Gehäuse SMB). | Ein bremsendes Servo speist Energie in PROG 5V zurück. M7 kann keinen Strom aufnehmen und schaltet ab, wenn sein Ausgang etwa 6,0V für 20us überschreitet. Die Z-Diode nimmt die Rückspeisung auf. V2 trägt sie als D2. | Nein. Der Fehler PROG 5V ausgefallen ([PROG 5V fehlt oder ausgefallen](#prog-5v-fehlt-oder-ausgefallen)) meldet ein abgeschaltetes M7 mit oder ohne die Z-Diode. |

Grenzen von Punkt 3:

- Die Überspannungsschwelle von M7 liegt bei 115% bis 125% des Ausgangs,
  5,75V bis 6,25V bei 5,00V. Eine Z-Diode 5,6V mit ±5% leitet bei 5,32V
  bis 5,88V.
- Die Klemmspannung steigt mit dem rückgespeisten Strom um den
  dynamischen Widerstand der Z-Diode. Typische Datenblattwerte beim
  Prüfstrom sind etwa 1Ω für eine 5W-Z-Diode und etwa 5Ω für eine
  1W-Z-Diode. Je 100mA über dem Prüfstrom kommen bei der 5W-Z-Diode etwa
  0,1V hinzu, bei der 1W-Z-Diode etwa 0,5V; die Klemmspannung der
  5W-Z-Diode bleibt also bei höherer Rückspeisung niedriger. Bei einer
  2W-Z-Diode hängt der Wert vom Teil ab; hier ist kein 2W-Teil genannt.
- Rückspeisung von mehreren hundert mA ist nicht gemessen. Ob ein
  größeres Servo M7 mit einer der beiden Z-Dioden weiter abschaltet, ist
  nicht gemessen.

## Lizenz

Diese Seite beschreibt eine Platine. Wie alles in `hardware/` steht sie unter
CC BY-NC-SA 4.0 (Creative Commons Namensnennung - Nicht kommerziell -
Weitergabe unter gleichen Bedingungen 4.0 International): nicht kommerzielle
Nutzung, mit Namensnennung und unter derselben Lizenz. Eine kommerzielle
Nutzung braucht eine eigene Lizenz des Rechteinhabers. Bedingungen:
[hardware/LICENSE](../hardware/LICENSE). Das Image `rcbench-iomcu-rbmod` ist
Software und steht wie die übrige Software von rcbench unter der MIT-Lizenz.
