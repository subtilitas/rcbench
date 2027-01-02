# Das Servo Modul in den Bildschirmen des Prüfstands

<sub>[English](RemoteServo.md) · **Deutsch**</sub>

![SERVO MODUL auf dem Panel: die 9 Plätze S1 bis S9 mit Spannung und Strom](img/de/snode.png)

Das Servo Modul(9x) gibt dir 9 weitere Plätze für Servos, S1 bis S9, ohne Kabel
zur RCbench. Das lohnt sich, wenn viele Servos auf einmal angesteckt sind, zum
Beispiel die eines ganzen Modells. Es ist ein Extra: Für einzelne Servos genügen
J1 und J2.

## Was du brauchst

- **Das Servo Modul(9x)** mit eigener Versorgungsspannung. Das Panel und seine
  Netzteile dürfen es beim Verbinden nicht versorgen.
- **Passende Servos.** Alle 9 Plätze bekommen dieselbe Spannung, 0,8 bis 8,4V. Bei
  mehr als 4,0A an einem Platz schaltet das Modul alles ab.

Auf dem Modul und auf dem Panel heißt der gemeinsame Plusanschluss aller 9 Plätze
SCHIENE.

## Einmal verbinden

![SETUP > WIRELESS, links ist SERVO MODUL gewählt, rechts die Zeilen zum Suchen und Koppeln; hier läuft das Modul schon](img/de/setup-wireless-srv.png)

Zuerst findet das Panel das Modul:

1. Öffne am Panel im Menü SETUP > WIRELESS. Tippe links auf SERVO MODUL.
2. Stelle Servo Modul mit `>` auf EIN. Warte, bis links nicht länger BLUETOOTH
   STARTET steht.
3. Tippe auf Modul suchen, warte 10s, tippe auf dein Modul und auf BINDEN.
4. Tippe oben links auf SEARCH, dann auf SPEICHERN.

Dann koppelst du beide. Erst danach darf das Panel am Modul Servos einschalten:

![Der Startbildschirm des Moduls mit der Taste MENÜ](img/de/node-srv-splash.png)

1. Schalte das Modul aus und wieder ein. Tippe am Modul innerhalb von 10s auf MENÜ.
2. Tippe auf BOND und halte KOPPELN 2s.
3. Halte innerhalb von 30s am Panel Modul koppeln 2s.
4. Beide zeigen dieselbe Zahl. Halte am Modul GLEICHE ZAHL 2s und am Panel Gleiche
   Zahl 2s. Am Panel steht BONDED (gekoppelt).

## Das erste Servo bewegen

![SERVO MODUL, Reiter TEST](img/de/snode-test.png)

Der Test bewegt das Servo mit 4,8V und danach mit 6,0V. Nimm ein Servo, das 6,0V
verträgt.

1. Stecke das Servo an S1. Das Servohorn muss frei drehen können.
2. Öffne im Menü SERVO, dann SERVO MODUL. Tippe unter KANÄLE bei S1 auf die Quelle
   und wähle BENCH. Damit steuert das Panel diesen Platz, nicht ein Empfänger.
3. Öffne im Menü SETUP > OUTPUTS. Tippe links auf SERVO MODUL, wähle als Protokoll
   SERVO PWM und tippe auf S1. Warte auf GESCHRIEBEN.
4. Geh zurück zu SERVO > SERVO MODUL und tippe auf TEST.
5. Tippe auf KANÄLE und wähle nur S1.
6. Halte `2s HALTEN: SIGNAL + START`. Das Servo bewegt sich. Rechts steht danach, wie
   viel Strom es zieht und ob es bestanden hat.

STOP am Panel schaltet auch das Modul aus. Fragt das Modul auf seinem eigenen
Bildschirm nach, halte dort 2s.

## Was du damit noch machen kannst

- **Ein ganzes Modell einstellen:** SERVO > MODELL führt dich Servo für Servo
  durch: [Modelle](Planes-de.md).
- **Ein Servo von Hand bewegen:** S1 bis S9 stehen auf SERVO in derselben Liste PORT
  wie J1 und J2. Was du vorher einschalten musst:
  [Was eine Aufgabe braucht](#was-eine-aufgabe-braucht).
- **Servos programmieren:** KST, Chaservo und Hitec gehen auch an S1 bis S9.

## Extras

- **Der Bildschirm am Modul** zeigt Strom und Spannung jedes Platzes:
  [Der Bildschirm des Servo Moduls](Nodes-servo-de.md).
- **Mit Empfänger:** Das Modul kann die Signale deines Empfängers an die Servos
  weitergeben, solange das Modulsignal EIN ist. Auf dem Panel heißt diese
  Quelle PASS-THROUGH.

## Genauer

Das Servo Modul ist
eine ES3C28P-Displayplatine neben einem zweiten IOmcu: Board 4, der
RP2354B des Servo Modul(9x), oder Board 3, der Core2350B. Das Panel erreicht
das Modul über Bluetooth LE (Low Energy); das Modul fragt seinen IOmcu
über einen UART (Universal Asynchronous Receiver-Transmitter) mit
1.000.000 Baud ab. Das Panel steuert damit zwei IOmcus: den eigenen über
CAN (Controller Area Network) und den des Moduls. Diese Seite nennt, wo
die Ports des Moduls in den Bildschirmen des Panels erscheinen und was
jeder Bildschirm mit ihnen tut. Die verlinkten Seiten enthalten die
Regeln:

| Seite | Was sie enthält |
| --- | --- |
| [Der Bildschirm des Servo Moduls](Nodes-servo-de.md) | der eigene Bildschirm des Moduls, seine Einschalt- und ANNEHMEN-Karte, seine Schiene, die Verbindung zum Panel, der Seitentunnel |
| [Bildschirme](Screens-de.md) | WIRELESS, OUTPUTS, die PORT-Liste von SERVO und das Statusband |
| [Servo](Servo-de.md) | SERVO MODUL und seine Reiter, LIVE, SWEEP und RUDER an einem Modulport, die Programmierer an einem Modulport |
| [Sicherheit](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul) | der eine Zustand des Prüfstands für beide IOmcus, was einen Lauf beendet, die Zeitgrenzen |

## Die Verbindung

SETUP > WIRELESS > SERVO MODUL bindet das Modul und schaltet die
Verbindung ein ([WIRELESS: das Servo Modul](Screens-setup-de.md#wireless-das-servo-modul)).
Das Panel sendet alle 50ms ein KEEPALIVE; das Modul rastet 300ms nach dem
letzten PANEL LOST ein und schaltet jeden Ausgang aus. Panel und Modul
koppeln einmal (KOPPELN am BOND-Bildschirm des Moduls, dann `Modul
koppeln` am Panel, [Bonding](Nodes-servo-de.md#bonding)); bis der Link
gebunden ist, lehnt das Panel Modulsignal EIN und jeden Lauf auf den
Ausgängen des Moduls ab.

Die Bildschirme des Prüfstands nehmen nur ein Modul mit Board 4. Ein
Modul mit Board 3 behält den Bildschirm SERVO MODUL, SETUP > WIRELESS und
Modulsignal EIN; seine Ports sind in der PORT-Liste von SERVO grau und seine
Ausgänge auf OUTPUTS grau.

## Namen der Ports

| Wo | Name |
| --- | --- |
| PORT-Taste, Fußleiste, PORT-Liste, Alarmband | `MODUL S3`, höchstens 8 Zeichen |
| voller Name (Zellen von OUTPUTS, Logs) | `SERVO MODUL S3 GPIO 18`, höchstens 21 Zeichen; der GPIO (General-Purpose Input/Output) aus dem Katalog der Modulplatine |

Kein Name eines lokalen Pins beginnt mit `MODUL`
([Bildschirme, Servo](Screens-bench-de.md#servo)).

## Halten am Bildschirm des Moduls

Die Karten des Moduls verlangen 2s Halten auf seinem Bildschirm, bevor
ein Einschalten oder der Tunnel eines Panels wirkt
([Die Einschaltkarte](Nodes-servo-de.md#die-einschaltkarte)). Eine Ausnahme: Ist am
Modul APP MODE an, schaltet das Einschalten eines gebundenen Panels oder der gebundenen App
das Signal sofort ein, ohne die Einschaltkarte.

| Karte | Geöffnet von | Ihr 2s Halten |
| --- | --- | --- |
| Einschaltkarte | jedem Einschalten des Moduls außerhalb eines LIMIT RUN oder RUDER AUTO, außer von einer gebundenen Verbindung bei APP MODE an: Modulsignal EIN, LIVE, SWEEP oder RUDER an einem Modulport, einem TEST-Lauf von SERVO MODUL | schaltet den IOmcu des Moduls für die angefragten Rollen ein, binnen 10s nach dem Öffnen der Karte |
| RUN-Karte, `LAUF EINSCHALTEN?` | dem ersten Einschalten eines LIMIT RUN oder RUDER AUTO an einem Modulport (SRV_RUN) ohne [die Freigabe des Panels](Nodes-servo-de.md#die-freigabe-des-panels) | schaltet das Signal ein wie die Einschaltkarte und gibt den Lauf frei: Jedes spätere Einschalten des Laufs, nach jeder Sitzung des Programmierers, braucht keine Karte ([Die Laufreigabe](Nodes-servo-de.md#die-laufreigabe)) |
| ANNEHMEN-Karte | dem Panel, sobald ein Bildschirm den Seitentunnel braucht ([Das ACCEPT des Panels](Nodes-servo-de.md#das-accept-des-panels)) | nimmt die Verbindung an und schaltet kein Signal ein |

Der Seitentunnel liest und schreibt die Seiten des IOmcu im Modul. Lesen
beantwortet er auf einer angenommenen Verbindung, bis die Verbindung
endet. Seine Schreibzugriffe und jedes
EIN brauchen zudem den Latch des Moduls frei.

Ein Servo Modul(9x) nimmt ein gekoppeltes Panel bei APP MODE ein von selbst an, auf einer
neuen Verbindung und nach einem STOP, sobald der STOP des Panels zurückgesetzt
ist. Bei APP MODE aus und an einem älteren Modul nimmt 2s Halten auf der
ANNEHMEN-Karte des Moduls die Verbindung an und beendet den Latch. Das Annehmen
schaltet nichts ein.

OUTPUTS, jeder Funktionsbildschirm von SERVO an einem Modulport (LIVE,
SWEEP, RUDER, TEST, LIMIT RUN, RUDER AUTO, KST, HITEC), die Tabs TEST
und BUS von SERVO MODUL sowie die Seiten ESC wire und YGE von MOTOR & ESC
fordern ACCEPT selbst an, eine Anfrage, solange der Bildschirm
das Modul braucht. Die übrigen Tabs von SERVO MODUL fordern keine an.

## Bildschirme mit Ports des Moduls

| Bildschirm | An einem Modulport | Regeln |
| --- | --- | --- |
| SERVO-Hub, letzte Kachel | öffnet SERVO MODUL; grau mit `KEIN SERVO MODUL GEBUNDEN` | [Servo, SERVO MODUL](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls) |
| SERVO MODUL | 7 Reiter: KANÄLE, PASS, VERSORGUNG, GRAFIK, LOG, TEST, BUS. Die Schiene, die Ports, die Quelle jedes Kanals, der Kanalstrom, das Log `RSRVnnn.CSV` | [Servo, SERVO MODUL](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls) |
| SERVO MODUL > TEST | der automatische Test von bis zu 9 Servos in einem Lauf an der Schiene des Moduls; `NTESTnnn.CSV` und `.TXT` | [Servo, SERVO MODUL](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls) |
| SERVO MODUL > BUS | was jede der 9 Leitungen trägt; öffnet die Programmierer an einem Port; `2s HALTEN: ALLE 9 LESEN` | [Servo, SERVO MODUL](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls) |
| PORT-Liste von SERVO | `MODUL S1` bis `MODUL S9`, solange Servo Modul eingeschaltet ist | [Bildschirme, Servo](Screens-bench-de.md#servo), [Servo](Servo-de.md#ports-des-servo-moduls-als-ziel) |
| SERVO LIVE, SWEEP, RUDER | treiben einen Modulport; ein Sweep mit höchstens 1.00Hz | [Servo](Servo-de.md#live-sweep-und-rudder-an-einem-modulport) |
| SERVO LIMIT RUN, RUDER AUTO | laufen an einem Modulport: Die Fenster des Ports im Kanalstrom sind der Messer, die Blockierregel des Moduls 1.00A für 400ms, ein 2s-Halten am Panel für den ganzen Lauf, dazu eines auf der RUN-Karte, wo die Zeile SIGNAL es sagt; die Stellzeit wird nicht bewertet | [Servo](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport) |
| SERVO TEST | sein `2s HALTEN: SERVO EIN + START` an einem Modulziel startet SERVO MODUL > TEST an diesem Port | [Servo](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport) |
| SERVO > MODELL | ein an S1 bis S9 eingerichtetes Modell und seine Serie: ein Test nach dem anderen an den Ports des Moduls | [Modelle, Ein Modell am Servo Modul](Planes-de.md#ein-modell-am-servo-modul) |
| SERVO > KST, SERVO > HITEC | Sitzungen an einem Modulport; classic-Hitec ab einem IOmcu des Moduls mit Link-Protokoll 4.47 | [Servo](Servo-de.md#programmierer-an-einem-modulport), [Nodes-servo](Nodes-servo-de.md#programmierer-an-den-ports-des-moduls) |
| MOTOR & ESC > PROGRAMMIEREN, ESC wire und YGE | programmieren einen ESC (Electronic Speed Controller) an einem Modulport | [Nodes-servo](Nodes-servo-de.md#esc-programmierung-an-den-ports-des-moduls) |
| OUTPUTS | Board-Schalter `BENCH-IOMCU`, `SERVO MODUL`; bindet S1 bis S9 an ein Protokoll oder einen Programmierport | [Bildschirme, Outputs](Screens-setup-de.md#zwei-boards-das-servo-modul) |
| Statusband | `MODULSIGNAL EIN`, `MOTOR EIN + MODUL`, `AM MODUL HALTEN`, `MODUL SCHIENE EIN`, `MODUL PORT EIN`, `MODUL VERLOREN` | [Bildschirme, Das Statusband](Screens-de.md#das-statusband) |
| SETUP > WIRELESS > SERVO MODUL | Verbindung, Signal einschalten (jede Rolle, das Durchreichen des Moduls), Signal ausschalten | [Bildschirme](Screens-setup-de.md#wireless-das-servo-modul) |

## Was eine Aufgabe braucht

| Aufgabe | Am Panel | Am Modul |
| --- | --- | --- |
| Einen Modulport binden | OUTPUTS, Segment `SERVO MODUL`, ein Tippen auf S1 bis S9, das Modulsignal AUS | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul |
| LIVE, SWEEP oder RUDER | Ziel `MODUL S3`; QUELLE BENCH für den Port (Tippen auf die Zeile PORT); Schiene und Port des Moduls ein (SERVO MODUL > VERSORGUNG, 2s Halten); 2s Halten von SERVO EIN | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul, wenn die Verbindung keine hält; das Halten der Einschaltkarte binnen 10s |
| LIMIT RUN oder RUDER AUTO | Ziel `MODUL S3`; QUELLE BENCH für den Port (SERVO MODUL > KANÄLE); `PROG-PORT` für den Port angehakt statt SERVO PWM (OUTPUTS, Segment `SERVO MODUL`); die Schiene des Moduls bei 4.90 bis 5.10V (SERVO MODUL > VERSORGUNG); `2s HALTEN: SERVO EIN + START` | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul, wenn die Verbindung keine hält; ein Halten der RUN-Karte für den ganzen Lauf, wo die Zeile SIGNAL `2s HIER, 2s AM MODUL` zeigt |
| TEST von bis zu 9 Servos | SERVO MODUL > TEST, `2s HALTEN: SIGNAL + START` | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul, wenn die Verbindung keine hält; das Halten der Einschaltkarte binnen 10s |
| Ein KST- oder Hitec-Servo lesen oder schreiben | `PROG-PORT` für den Port angehakt (OUTPUTS, Segment `SERVO MODUL`); Ziel `MODUL S3`, VERBINDEN | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul |
| Einen ESC programmieren | Seite ESC wire oder YGE von PROGRAMMIEREN, PORT `MODUL S3`, 2s Halten von VERBINDEN | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul |
| Alle 9 Servos lesen | SERVO MODUL > BUS, `2s HALTEN: ALLE 9 LESEN` | das Halten der ANNEHMEN-Karte bei APP MODE aus oder an einem älteren Modul, wenn die Verbindung keine hält |
| Das Durchreichen des Moduls, Schiene und Ports von Hand | `2s HALTEN: MODULSIGNAL EIN` auf SERVO MODUL, oder Signal einschalten in SETUP > WIRELESS > SERVO MODUL; dann die EIN von VERSORGUNG, 2s Halten | das Halten der Einschaltkarte binnen 10s |

Die EIN von SERVO MODUL (SCHIENE EIN, das EIN eines Ports, das Anheben des
Sollwerts) gelten nur auf einer Verbindung, auf der die Karte des Moduls
gehalten wurde. SERVO EIN auf einem Bildschirm von SERVO schaltet weder die
Schiene noch einen Port des Moduls ein, und auch LIMIT RUN und RUDER
AUTO schalten keins davon. Ein TEST-Lauf schaltet Schiene und seine
Ports ein, nachdem das Modul Signal EIN meldet.

## Sicherheit in Kürze

- Erst geht das Modulsignal an, dann der lokale Prüfstand. Ein Lauf, der das
  Modul braucht, während am Prüfstand SERVO oder MOTOR EIN ist, wird abgelehnt:
  `SCHALTE ERST AUS: DAS MODULSIGNAL GEHT VOR DEM PRÜFSTAND AN`.
- STOP und jeder Fehler schalten an beiden IOmcus das Signal und
  alle Ausgänge aus, ebenso SERVO AUS, MOTOR AUS und das Ende eines Laufs, der das Modul
  hält.
- Das Modul verloren bei aktivem Ausgang, seine Rahmen 500ms alt, sein
  Kanalstrom 300ms alt bei Signal EIN und eine Sitzung im Seitentunnel ohne
  Antwort für 1000ms sind Fehler des Panels.
- Ein AUS, das das Modul 1000ms nicht annimmt, ist ebenfalls ein Fehler:
  Trenne die Versorgung des Moduls. Kein Einschalten wird angenommen, bis das Modul
  das AUS annimmt oder seine Verbindung endet.

[Sicherheit, Zwei IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)
enthält die Regeln und die Tabelle beider IOmcus nebeneinander.

## Aktuelle Einschränkungen

- LIMIT RUN und RUDER AUTO brauchen einen Programmierport am Ausgang, LIVE,
  SWEEP, RUDER und TEST einen SERVO-PWM-Slot: der IOmcu gibt einen Pin an
  einen von beiden, OUTPUTS wird also dazwischen geändert. Er hat 4
  Programmierports, höchstens 4 Ausgänge sind also zugleich für Läufe
  eingerichtet. Die Pulse eines Laufs gehen mit 50Hz.
- Motorläufe an Ausgängen des Moduls (die Läufe von MOTOR & ESC, THROTTLE,
  ESC STICK) gibt es noch nicht.
- An einem Modulport bewertet kein Lauf die Stellzeit: Die 50ms-Messfenster
  des Moduls messen keine Bewegung zeitlich.
- Die Freigabe der RUN-Karte endet nach 30000ms Signal AUS; eine Sitzung des
  Programmierers, die länger dauert, braucht ein zweites Halten auf der
  RUN-Karte.
- Klassische Hitec-Servos (HS-5xxx, HS-7xxx) werden an einem Modulport nur
  programmiert, wenn der IOmcu des Moduls Link-Protokoll 4.47 oder neuer
  spricht; ein älterer weist sie ab.
- Kein Bildschirm schaltet beide IOmcus in einem Lauf ein: Ein lokaler
  Lauf kommt zu einem Modul hinzu, das vorher mit Modulsignal EIN
  eingeschaltet wurde.
- Nicht an Hardware gemessen: der Durchsatz des Funks bei 20
  Kanalpaketen pro Sekunde, die Dauer eines Auftrags im Seitentunnel, die
  Verzögerung eines Befehls an ein Servo am Modul (etwa 150ms nach einem
  lokalen bei 50ms Verbindungsintervall, berechnet).
