# Das Servomodul in den Bildschirmen des Prüfstands

<sub>[English](RemoteServo.md) · **Deutsch**</sub>

Das Servomodul ergänzt den Prüfstand um 9 Servoports, S1 bis S9. Es ist
eine ES3C28P-Displayplatine neben einem zweiten IOmcu: Board 4, der
RP2354B des rsn9-Carriers, oder Board 3, der Core2350B. Das Panel erreicht
das Modul über Bluetooth LE (Low Energy); das Modul fragt seinen IOmcu
über einen UART (Universal Asynchronous Receiver-Transmitter) mit
1.000.000 Baud ab. Das Panel steuert damit zwei IOmcus: den eigenen über
CAN (Controller Area Network) und den des Moduls. Diese Seite nennt, wo
die Ports des Moduls in den Bildschirmen des Panels erscheinen und was
jeder Bildschirm mit ihnen tut. Die verlinkten Seiten enthalten die
Regeln:

| Seite | Was sie enthält |
| --- | --- |
| [Der Bildschirm des Servomoduls](Nodes-servo-de.md) | der eigene Bildschirm des Moduls, seine ARM- und ACCEPT-Karte, seine Schiene, die Verbindung zum Panel, der Seitentunnel |
| [Bildschirme](Screens-de.md) | WIRELESS, OUTPUTS, die PORT-Liste von SERVO und das Statusband |
| [Servo](Servo-de.md) | SERVO NODE und seine Reiter, LIVE, SWEEP und RUDDER an einem Modulport, die Programmierer an einem Modulport |
| [Sicherheit](Safety-de.md#zwei-iomcus-prüfstand-und-servomodul) | der eine Zustand des Prüfstands für beide IOmcus, was einen Lauf beendet, die Zeitgrenzen |

## Die Verbindung

SETUP > WIRELESS > SERVOMODUL bindet das Modul und schaltet die
Verbindung ein ([WIRELESS: das Servomodul](Screens-de.md#wireless-das-servomodul)).
Das Panel sendet alle 50ms ein KEEPALIVE; das Modul rastet 300ms nach dem
letzten PANEL LOST ein und schaltet jeden Ausgang aus. Panel und Modul
koppeln einmal (KOPPELN am BOND-Bildschirm des Moduls, dann `Modul
koppeln` am Panel, [Bonding](Nodes-servo-de.md#bonding)); bis der Link
gebunden ist, lehnt das Panel Modul scharf und jeden Lauf auf den
Ausgängen des Moduls ab.

Die Bildschirme des Prüfstands nehmen nur ein Modul mit Board 4. Ein
Modul mit Board 3 behält den Bildschirm SERVO NODE, SETUP > WIRELESS und
Modul scharf; seine Ports sind in der PORT-Liste von SERVO grau und seine
Ausgänge auf OUTPUTS grau.

## Namen der Ports

| Wo | Name |
| --- | --- |
| PORT-Taste, Fußleiste, PORT-Liste, Alarmband | `MODUL S3`, höchstens 8 Zeichen |
| voller Name (Zellen von OUTPUTS, Logs) | `SERVOMODUL S3 GPIO 18`, höchstens 21 Zeichen; der GPIO (General-Purpose Input/Output) aus dem Katalog der Modulplatine |

Kein Name eines lokalen Pins beginnt mit `MODUL`
([Bildschirme, Servo](Screens-de.md#servo)).

## Halten am Bildschirm des Moduls

Kein ARM und kein Tunnel eines Panels wirkt am Modul von selbst. Zwei
Karten auf seinem Bildschirm verlangen 2s Halten
([Die ARM-Karte](Nodes-servo-de.md#die-arm-karte)):

| Karte | Geöffnet von | Ihr 2s Halten |
| --- | --- | --- |
| ARM-Karte | jedem ARM des Moduls: Modul scharf, einem Lauf von SERVO an einem Modulport, einem TEST-Lauf von SERVO NODE | schaltet den IOmcu des Moduls für die angefragten Rollen ARMED, binnen 10s nach dem Öffnen der Karte |
| ACCEPT-Karte | dem Panel, sobald ein Bildschirm den Seitentunnel braucht ([Das ACCEPT des Panels](Nodes-servo-de.md#das-accept-des-panels)) | nimmt die Verbindung an und schaltet nichts ARMED |

Der Seitentunnel liest und schreibt die Seiten des IOmcu im Modul. Lesen
beantwortet er auf einer Verbindung, die auf einer der beiden Karten
gehalten wurde, bis die Verbindung endet. Seine Schreibzugriffe und jedes
EIN brauchen zudem den Latch des Moduls frei: Nach einem STOP oder PANEL
LOST beendet nur ein Halten auf einer Karte den Latch.

OUTPUTS, SERVO > KST und SERVO > HITEC an einem Modulport sowie die Seiten
ESC wire und YGE von MOTOR & ESC fordern die ACCEPT-Karte selbst an. SERVO
NODE sowie LIVE, SWEEP und RUDDER von SERVO fordern keine an: Sie lesen
die Bindungen des Moduls durch den Tunnel und finden sie daher nur auf
einer Verbindung gelesen, auf der vorher gehalten wurde, wie beim Binden
eines Ports auf OUTPUTS.

## Bildschirme mit Ports des Moduls

| Bildschirm | An einem Modulport | Regeln |
| --- | --- | --- |
| SERVO-Hub, neunte Kachel | öffnet SERVO NODE; grau mit `KEIN SERVOMODUL GEBUNDEN` | [Servo, SERVO NODE](Servo-de.md#servo-node-die-kanäle-des-servomoduls) |
| SERVO NODE | 7 Reiter: KANÄLE, PASS, POWER, GRAPH, LOG, TEST, BUS. Die Schiene, die Ports, die Quelle jedes Kanals, der Kanalstrom, das Log `RSRVnnn.CSV` | [Servo, SERVO NODE](Servo-de.md#servo-node-die-kanäle-des-servomoduls) |
| SERVO NODE > TEST | der automatische Test von bis zu 9 Servos in einem Lauf an der Schiene des Moduls; `NTESTnnn.CSV` und `.TXT` | [Servo, SERVO NODE](Servo-de.md#servo-node-die-kanäle-des-servomoduls) |
| SERVO NODE > BUS | was jede der 9 Leitungen trägt; öffnet die Programmierer an einem Port; `2s HALTEN: ALLE 9 LESEN` | [Servo, SERVO NODE](Servo-de.md#servo-node-die-kanäle-des-servomoduls) |
| PORT-Liste von SERVO | `MODUL S1` bis `MODUL S9`, solange Servomodul eingeschaltet ist | [Bildschirme, Servo](Screens-de.md#servo), [Servo](Servo-de.md#ports-des-servomoduls-als-ziel) |
| SERVO LIVE, SWEEP, RUDDER | treiben einen Modulport; ein Sweep mit höchstens 1.00Hz | [Servo](Servo-de.md#live-sweep-und-rudder-an-einem-modulport) |
| SERVO TEST, LIMIT RUN, RUDDER AUTO | lehnen ARM an einem Modulziel ab: `MODUL S3: DIESER BILDSCHIRM TREIBT NUR LOKALE PORTS, NIMM SERVOMODUL` | [Servo](Servo-de.md#ports-des-servomoduls-als-ziel) |
| SERVO > KST, SERVO > HITEC | Sitzungen an einem Modulport; nur Hitec D-Serie | [Servo](Servo-de.md#programmierer-an-einem-modulport), [Nodes-servo](Nodes-servo-de.md#programmierer-an-den-ports-des-moduls) |
| MOTOR & ESC > PROGRAM, ESC wire und YGE | programmieren einen ESC (Electronic Speed Controller) an einem Modulport | [Nodes-servo](Nodes-servo-de.md#esc-programmierung-an-den-ports-des-moduls) |
| OUTPUTS | Board-Schalter `BENCH-IOMCU`, `SERVOMODUL`; bindet S1 bis S9 | [Bildschirme, Outputs](Screens-de.md#zwei-boards-das-servomodul) |
| Statusband | `ARMED MODUL`, `ARMED MOTOR + MODUL`, `AM MODUL HALTEN`, `MODUL SCHIENE EIN`, `MODUL PORT EIN`, `MODUL WEG` | [Bildschirme, Das Statusband](Screens-de.md#das-statusband) |
| SETUP > WIRELESS > SERVOMODUL | Verbindung, Modul scharf (jede Rolle, das Durchreichen des Moduls), Modul sicher | [Bildschirme](Screens-de.md#wireless-das-servomodul) |

## Was eine Aufgabe braucht

| Aufgabe | Am Panel | Am Modul |
| --- | --- | --- |
| Einen Modulport binden | OUTPUTS, Segment `SERVOMODUL`, ein Tippen auf S1 bis S9, das Modul SAFE | das Halten der ACCEPT-Karte |
| LIVE, SWEEP oder RUDDER | Ziel `MODUL S3`; SOURCE BENCH für den Port (Tippen auf die Zeile PORT); Schiene und Port des Moduls ein (SERVO NODE > POWER, 2s Halten); 2s Halten von ARM | ein früheres Halten auf dieser Verbindung; das Halten der ARM-Karte binnen 10s |
| TEST von bis zu 9 Servos | SERVO NODE > TEST, `2s HALTEN: ARM + START` | ein früheres Halten auf dieser Verbindung; das Halten der ARM-Karte binnen 10s |
| Ein KST- oder Hitec-D-Servo lesen oder schreiben | Ziel `MODUL S3`, CONNECT | das Halten der ACCEPT-Karte |
| Einen ESC programmieren | Seite ESC wire oder YGE von PROGRAM, PORT `MODUL S3`, 2s Halten von CONNECT | das Halten der ACCEPT-Karte |
| Alle 9 Servos lesen | SERVO NODE > BUS, `2s HALTEN: ALLE 9 LESEN` | ein früheres Halten auf dieser Verbindung |
| Das Durchreichen des Moduls, Schiene und Ports von Hand | `2s HALTEN: ARM MODUL` auf SERVO NODE, oder Modul scharf in SETUP > WIRELESS > SERVOMODUL; dann die EIN von POWER, 2s Halten | das Halten der ARM-Karte binnen 10s |

Die EIN von SERVO NODE (SCHIENE EIN, das EIN eines Ports, das Anheben des
Sollwerts) gelten nur auf einer Verbindung, auf der die Karte des Moduls
gehalten wurde. ARM auf einem Bildschirm von SERVO schaltet weder die
Schiene noch einen Port des Moduls ein. Ein TEST-Lauf schaltet Schiene
und seine Ports ein, nachdem das Modul ARMED meldet.

## Sicherheit in Kürze

- Erst wird das Modul ARMED, dann der lokale Prüfstand. Ein Lauf, der das
  Modul braucht, während der lokale Prüfstand ARMED ist, wird abgelehnt:
  `ERST DISARM: DAS SERVOMODUL WIRD VOR DEM PRÜFSTAND ARMED`.
- STOP und jeder Fehler schalten beide IOmcus auf SAFE mit allen
  Ausgängen aus, ebenso DISARM und das Ende eines Laufs, der das Modul
  hält.
- Das Modul verloren bei aktivem Ausgang, seine Rahmen 500ms alt, sein
  Kanalstrom 300ms alt bei ARMED und eine Sitzung im Seitentunnel ohne
  Antwort für 1000ms sind Fehler des Panels.

[Sicherheit, Zwei IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servomodul)
enthält die Regeln und die Tabelle beider IOmcus nebeneinander.

## Aktuelle Einschränkungen

- Motorläufe an Ausgängen des Moduls (die Läufe von MOTOR & ESC, THROTTLE,
  ESC STICK) gibt es noch nicht.
- SERVO TEST, LIMIT RUN und RUDDER AUTO treiben nur lokale Ports.
- Klassische Hitec-Servos (HS-5xxx, HS-7xxx) werden nur an den eigenen
  Ports des Panels programmiert.
- Kein Bildschirm schaltet beide IOmcus in einem Lauf ARMED: Ein lokaler
  Lauf kommt zu einem Modul hinzu, das vorher mit Modul scharf ARMED
  wurde.
- Die Reiter TEST und BUS von SERVO NODE sowie LIVE, SWEEP und RUDDER von
  SERVO fordern keine ACCEPT-Karte an. Auf einer Verbindung, auf der die
  Karte des Moduls nicht gehalten wurde, gelten die Bindungen des Moduls
  als nicht gelesen: START von TEST und ALLE 9 LESEN werden abgelehnt, und
  ARM meldet `MODUL S3: AUSGÄNGE DES MODULS NOCH NICHT GELESEN`. Das
  Öffnen von OUTPUTS bei eingeschaltetem Modul fordert die Karte an.
- Nicht an Hardware gemessen: der Durchsatz des Funks bei 20
  Kanalpaketen pro Sekunde, die Dauer eines Auftrags im Seitentunnel, die
  Verzögerung eines Befehls an ein Servo am Modul (etwa 150ms nach einem
  lokalen bei 50ms Verbindungsintervall, berechnet).
