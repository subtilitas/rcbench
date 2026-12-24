# Modelle

<sub>[English](Planes.md) · **Deutsch**</sub>

SERVO > MODELL hält die Einrichtung eines Modells: den Typ, die Zahl der Ruder,
das Servo an jedem, den Port, an dem das Servo steckt, und die Ausschläge jeder
Gruppe von Rudern. Eine Einrichtung ist eine Datei auf der SD-Karte und nach
einem Neustart wieder da. [SERIE](#eine-serie) lässt die Servos eins
nach dem anderen laufen; keine andere Seite des Bildschirms steuert ein Servo.

## Die Liste

![Die Modelle auf der Karte](img/de/plane.png)

Die Kachel MODELL oben im [SERVO-Hub](Screens-de.md#servo) öffnet die Liste der
Modelle auf der Karte, nach Namen, 5 je Seite. Eine Zeile zeigt den Namen, den
Typ, wie viele Positionen ein Servo haben, und das Ziel. Tippen öffnet das
Modell. NEUES MODELL beginnt ein neues.

Eine Datei, die sich nicht lesen lässt, zeigt den Namen ihres Ordners, die Zeile
und den Grund in Rot. Sie öffnet nicht: Repariere oder lösche `plane.csv` in
FILES. Der Bildschirm benennt kein Modell um und löscht keins; FILES tut beides
am Ordner des Modells. Eine Datei von neuerer Firmware öffnet nach einem Update
des Panels. Ordner in `Planes` mit einem Namen, den kein Modell haben kann,
zählt eine Zeile unter NEUES MODELL. Ohne Karte sagt die Liste das, und eine
eingesteckte Karte wird sofort gelesen.

## Ein neues Modell

![Die Typen](img/de/plane-type.png)

![Die Fragen eines neuen Modells](img/de/plane-new.png)

1. Wähle den Typ: SEGLER, KUNSTFLUG, MOTORMODELL, DELTA, HELIKOPTER oder SERVOS
   OHNE MODELL für bis zu 4 Servos auf dem Tisch.
2. Tippe auf NAME und gib ihn ein. Der Name ist der Ordner des Modells auf der
   Karte: höchstens 23 Zeichen, ohne die Zeichen, die ein Dateiname auf der
   Karte nicht annimmt. Ä, Ö, Ü und ß zählen 2.
3. Wähle die Anzahlen. Die Zeichnung daneben folgt jedem Tippen.

   | Typ | Fragen |
   | --- | --- |
   | SEGLER | Querruder 1 oder 2 je Fläche, Klappen 0 bis 2 je Fläche, Störklappen 0 oder 1 je Fläche, Leitwerk Kreuz, T oder V, Extra-Servos 0 bis 4 |
   | MOTORMODELL | Querruder 1 oder 2 je Fläche, Klappen 0 bis 2 je Fläche, Leitwerk Kreuz, T oder V, Höhenruderservos 1 oder 2, Extra-Servos 0 bis 4 |
   | KUNSTFLUG | Querruder 1 oder 2 je Fläche, Höhenruderservos 1 oder 2, Seitenruderservos 1 oder 2, Extra-Servos 0 bis 4 |
   | DELTA | Elevons 1 oder 2 je Seite, Seitenruderservos 0 bis 2, Extra-Servos 0 bis 4 |
   | HELIKOPTER | Taumelscheibenservos 3 oder 4, Extra-Servos 0 bis 4; der Heckrotor hat ein Servo |
   | SERVOS OHNE MODELL | wie viele, 1 bis 4 |

4. Tippe auf SERVOS STECKEN AN und wähle den Prüfstand mit PROG-PORT 1 bis 4
   oder das gebundene [Servomodul](RemoteServo-de.md) mit S1 bis S9. Ohne
   gebundenes Modul öffnet SERVOMODUL BINDEN dessen Eintrag in WIRELESS; das
   Home-Feld führt zurück. Ein Modell hat ein Ziel.
5. ANLEGEN schreibt die Datei und öffnet die Zeichnung. Die Taste ist grau,
   solange der Name fehlt. Ein Name, den es auf der Karte schon gibt, wird
   abgelehnt, auch in anderer Groß- und Kleinschreibung. Solange die Datei
   geschrieben wird, lässt sich die Seite nicht ändern.

BEARBEITEN auf der Zeichnung öffnet dieselbe Seite für ein Modell auf der Karte.
Ein entferntes Ruder behält sein Servo bis zum Speichern und hat es wieder, wenn
es vorher zurückkommt. Die Datei hat dafür keinen Platz, deshalb fragt SPEICHERN
zuerst und nennt, wie viele Positionen und Gruppen mit Ausschlägen verloren
gehen: ZURÜCK oder OHNE SIE SPEICHERN. Ein Wechsel zwischen Prüfstand und
Servomodul leert die Ports; sind Ports gesetzt, fragt das Panel vorher.

## Servos und Ports

![Ein Segler mit seinen Servos](img/de/plane-edit.png)

Jede Position ist ein Punkt auf der Zeichnung. Tippen wählt sie; ein gelber Ring
und ihr gelbes Ruder zeigen die Wahl.

| Punkt | Bedeutung |
| --- | --- |
| `+`, grauer Ring | kein Servo |
| `--`, blauer Ring | ein Servo, kein Port |
| `P2` oder `S4`, blau gefüllt | ein Servo und sein Port |
| grün, gelb, rot | das Ergebnis in der Datei: bestanden oder frei, blockiert, nicht bestanden |

Die Karte rechts gehört zur gewählten Position:

- SCANNEN wartet auf den QR-Code auf dem
  [Etikett](Servo-de.md#gelabelte-servos-ablage) des Servos. Jedes gelesene
  Etikett geht an die gezeigte Position, danach ist die nächste ohne Servo
  gewählt, bis SCAN BEENDEN oder zur letzten Position. Dasselbe Etikett zählt
  innerhalb von 3s einmal. Solange SCANNEN an ist, ändert ein Etikett das aktive
  Servo nicht. SCANNEN braucht den Scanner, eingeschaltet in SETUP > SENSORS.
- AUSWÄHLEN listet die Servos, für die die Karte einen Ordner hat,
  `Servos/<id>`, die höchste Seriennummer zuerst, höchstens 96; hat die Karte
  mehr, sagt es die Liste. Die erste Zeile nimmt das Servo weg.
- EINGEBEN öffnet die Tastatur. Sie beginnt mit dem zuletzt getippten Präfix.
- PORT listet die Ports des Ziels mit der Position, die jeden hat.
- AUSSCHLAG öffnet die Ausschläge der Gruppe. Ein Servo, das kein Ruder bewegt,
  hat dort stattdessen einen Namen von bis zu 23 Zeichen; Ä, Ö, Ü und ß zählen
  2.
- WEITER springt zur nächsten Position ohne Servo oder ohne Port.

![SCANNEN wartet auf ein Etikett](img/de/plane-edit-scan.png)

![Die Ports des Servomoduls](img/de/plane-edit-port.png)

Eine Zeile unter dem Ziel nennt, was fehlt: ein Servomodul, das nicht das
gebundene ist, oder ein Port, den der Prüfstand nicht hat.

Eine ID und ein Port gehören immer nur zu einer Position. Ist sie oder er
vergeben, wird die Eingabe abgelehnt, und das Meldeband nennt die Position.

## Ausschläge je Gruppe

![Die Ausschläge jeder Gruppe](img/de/plane-edit-angles.png)

Eine Gruppe sind alle Querruder, alle Klappen, alle Störklappen, alle Elevons,
das V-Leitwerk, die Höhenruder oder die Seitenruder; links und rechts haben
dieselben Werte. Servos ohne Modell haben je einen eigenen Satz. Die Werte sind
die der [AUTO-Endpoints](Servo-de.md#auto-endpoints):

| Spalte | Bereich |
| --- | --- |
| OBEN und UNTEN, beim Seitenruder LINKS und RECHTS | 0.5° bis 90.0°, mehr als die doppelte Toleranz |
| TOLERANZ | 0.1° bis 5.0° |
| RESERVE | 0% bis 50% |
| LÄNGE | 10mm bis 500mm, 0 ist keine |

Der erste Ausschlag gilt zuerst für beide Richtungen. TOLERANZ und RESERVE
beginnen mit den Einstellungen von RUDER AUTO.

## Eine Serie

![Die Wahl des Laufs](img/de/plane-batch-runs.png)

SERIE in der Fußleiste der Zeichnung lässt jedes Servo eines gespeicherten
Modells laufen, eins nach dem anderen: an PROG-PORT 1 bis 4 für ein Modell, das
am Prüfstand steckt, an S1 bis S9 für eines
[am Servomodul](#ein-modell-am-servomodul).

Eine Art Lauf gilt für die ganze Serie:

| Lauf | Was er tut | Wer mitmacht |
| --- | --- | --- |
| RUDER AUTO | stellt die Endpunkte, bis jedes Ruder seinen Ausschlag hat ([AUTO-Endpoints](Servo-de.md#auto-endpoints)); misst mit dem [Winkelmodul](Nodes-angle-de.md) | die Ruder; ein Servo ohne Ruder entfällt mit Namen |
| LIMIT RUN | sucht, wo jedes Servo blockiert ([LIMIT RUN](Servo-de.md#eingebaute-mechanische-endlage)); NUR SUCHEN schreibt nichts, SEARCH+PROG schreibt die Endpunkte | jedes Servo |
| AUTOMATISCHER TEST | Stellzeit, Strom und Spannungsstufen | jedes Servo; nicht auf einem Carrier, dessen Ports fest 5V haben; am Servomodul mit den Pulsen STANDARD |

Eine Wahl der Pulse gilt für jedes Servo der Serie, egal was unter SERVO
eingestellt ist:

| Pulse | PULS MIN / CENTER / MAX | Für |
| --- | --- | --- |
| STANDARD | 1000/1500/2000us | analoge und digitale Servos, 50Hz |
| NARROW 760 | 660/760/860us | Heckservos mit der Mitte bei 760us |
| WIDE | 800/1500/2200us | Servos, deren Bereich über 1000 bis 2000us hinausgeht; ein Hitec-Servo braucht es für einen Lauf, der programmiert |

Die Wahl wird mit der Serie gespeichert. PULS nennt sie vor jedem Halten, in
Gelb, wenn es nicht STANDARD ist: Pulse für ein anderes Servo fahren dieses in
seinen Anschlag. RUDER AUTO fährt 1000 bis 2000us und geht nicht mit NARROW 760.
Hat ein Modell ein einzelnes schmales Heckservo, lass es mit einem Tippen auf
seinen Punkt aus. Danach läuft es in einer eigenen Serie mit LIMIT RUN oder
AUTOMATISCHER TEST und NARROW 760, in der die anderen ausgelassen sind. Die zwei Heli-Typen von SERVO
sind nicht in dieser Wahl.

NEUE SERIE STARTEN gibt der Serie die nächste Nummer, 001 bis 999. SERIE
FORTSETZEN macht mit der letzten dort weiter, wo sie stand.

### Vor dem ersten Servo

![Alle Servos zur Mitte](img/de/plane-batch-center.png)

Kein Winkelmodul ist angeklemmt, und jedes Ruder bewegt sich frei. Einmal 2s
Halten bringt die Servos über die langsame Rampe auf PULSE CENTER, einen Port
nach dem anderen, immer nur einen Puls; danach ist jeder Ausgang aus. PORT nennt
die Ports, für die das Halten gilt. Tippen auf einen Punkt lässt dieses Servo
aus, bevor es einen Puls bekommt; nochmal tippen nimmt es wieder dazu. Das geht
hier auch bei einem Servo ohne Port. NUR EIN SERVO und dann ein Tipp auf einen
Punkt lässt dieses Servo allein laufen, die anderen entfallen.

Der Ausschlag zählt von dort, wo das Ruder bei PULSE CENTER steht. Stelle dort
zuerst die Anlenkung ein.

Ein Servo, das auf dem ganzen Weg weniger als 20mA oder in Ruhe mehr als 150mA
zieht, wird genannt: WIEDERHOLEN, ÜBERSPRINGEN oder nach dem Prüfen weiter. Die
Servos danach warten auf ein neues Halten.

Steckte in der letzten Serie ein Servo an einem anderen Port, als das Modell
sagt, verlangt das Panel zuerst, es wie gezeichnet einzustecken. Es nennt die
Ports, die als Nächstes angesteuert werden, mit Position und Servo; einen anderen
nennt es, bevor er an der Reihe ist. Vor SIE STECKEN SO wird kein solcher Port
angesteuert. Bis dahin kommt die Frage wieder, auch in einer neuen Serie und bevor
ein Servo aus der Liste am Ende nochmal läuft. Ein Port zählt ab dem Moment, in dem
ihn das Panel zum Umstecken nennt; ein Stromausfall vor dem Bestätigen ist damit
abgedeckt. Fehlt die Datei der
letzten Serie oder ist sie nicht lesbar, nennt das Panel jeden Port, und die
Pulse müssen zuerst auf der Seite der Läufe gewählt werden.

Vom Halten bis zum letzten Port beendet eine verlorene Verbindung zwischen
Panel und IOmcu oder ein Fehler im Band die Reihe, sobald ein Bild des Panels es
zeigt. Ein Messgerät, das
zwischen zwei Ports länger als 120ms schweigt, beendet sie auch. Alle Ausgänge
gehen aus, und der Grund nennt die Verbindung, den Fehler oder das
Messgerät. Der Rest wartet auf ein neues Halten. Ein GO auf einem Port am Modul endet genauso, bis
zum ersten Puls. Ein Fehler oder eine fehlende Verbindung, die schon vor dem
Halten da war, beendet den ersten Start nicht. Die Steuerung des Panels zählt jeden
Verlust der Verbindung und jeden neuen Fehler. So beendet auch einer den Start,
der vor dem nächsten Bild des Panels vorbei ist. Die Verbindung wird alle 50ms
abgefragt, die Fehler werden alle 500ms gelesen, alle 50ms, solange das Band HWSTOP zeigt:
ein Fehler, der 500ms ansteht, wird gesehen, einer, der zwischen zwei
Lesungen kommt und geht, nicht. START auf dem eigenen
Tab SERVO NODE > TEST wird ebenso überwacht, bis Schiene und Ports
eingeschaltet sind.

### Servo für Servo

![Bereit für GO](img/de/plane-batch-ready.png)

Die Karte nennt das Ruder, das Servo und was der Lauf braucht. Klemme das
Winkelmodul an dieses Ruder, eine Kante parallel zum Scharnier, und halte GO 2s. Eine rote Zeile hält den Start
zurück; Tippen darauf sagt, warum.

![Wohin hat es sich bewegt](img/de/plane-batch-way.png)

- Der erste Lauf einer Position bewegt das Servo um höchstens 100us und fragt
  OBEN oder UNTEN, beim Seitenruder LINKS oder RECHTS, von hinten gesehen. Die
  Antwort wird beim Modell gespeichert, sobald der Lauf bestanden hat. Nach einem
  STOP, NICHT BESTANDEN oder einem Fehler fragt der nächste Lauf wieder. Ohne
  Antwort endet der Lauf nach 30s.
- RICHTUNG nennt die gespeicherte Antwort vor dem Halten, und BESTANDEN nennt,
  was das Ruder erreicht hat und wohin jeder Puls es bewegt. Stimmt das nicht,
  verwirft RICHTUNG NEU FRAGEN, oder RICHTUNG NEU vor dem Halten, die Antwort und
  das BESTANDEN, das mit ihr zustande kam. Beide erscheinen nur, solange eine
  Antwort gespeichert ist.
- Ein späterer Lauf vergleicht seine erste Bewegung damit. Hat sich das Ruder
  nicht bewegt, um die andere Achse des Moduls gedreht oder in die andere
  Richtung bewegt, endet der Lauf, bevor etwas geschrieben ist.
- Jeder Lauf findet die Scharnierlinie an der ersten Bewegung und liest ab da den
  Winkel um sie. Die Achse des Moduls daneben, X oder Y, wird mit der Antwort gespeichert. NODE AXIS und NODE SIGN in
  SETUP bleiben, wie sie sind.
- Zeigt die erste Bewegung keine brauchbare Linie, endet der Lauf, bevor etwas
  geschrieben ist, und sagt warum: [wie das Modul sitzt](#wie-das-modul-sitzt).
- Ist das gelesene Servo nicht das der letzten Serie oder nicht vom Hersteller,
  den sein Etikett nennt, fragt der Lauf vor dem ersten Schreiben; dabei ist
  jeder Ausgang aus.
- Nennt das Etikett keinen Hersteller, fragt ein Lauf, der schreibt, einmal
  danach: KST / CHASERVO, HITEC D-SERIE, ANDERES HITEC oder KEINS DAVON. Das
  letzte überspringt das Servo, weil der Prüfstand es nicht programmieren kann.
  Die nächsten Serien behalten die Antwort.
- LIMIT RUN mit SEARCH+PROG fragt, bevor es ein Ende unter 40% des Weges seiner Seite schreibt
  ([Verfahren](Servo-de.md#verfahren)), über der Zeichnung des Modells. Ein gelassenes Ende macht die
  Zeile NICHT BESTANDEN, `UNTERES ENDE NICHT GESCHRIEBEN, 21%`; das andere Ende wird nur geschrieben, wenn ein früherer
  fehlgeschlagener Lauf gefunden hat, welcher Wert welche Seite begrenzt.
  Ohne Antwort endet der Lauf nach 300s, und die Zeile bleibt offen.

![Ein Ende nahe der Mitte](img/de/plane-batch-near.png)

LAUF STOPPEN und STOP wirken beim Drücken. Ein STOP, NICHT BESTANDEN und
ein Fehler am Prüfstand schalten jeden Ausgang aus, und die Serie wartet. Das
Winkelmodul kommt ab, und das Servo fährt vor seinem nächsten GO nochmal zur
Mitte. Ohne 2s Halten startet nichts.

Endet ein Lauf, der schreibt, nach einem Schreiben mit NICHT BESTANDEN oder einem Fehler,
hält das Servo andere Werte als davor. Die Karte nennt sie, `LINKS 120>96  RECHTS 120>104`,
und wie sie zurückkommen: `VOR EINEM NEUEN LAUF IN KST ZURÜCKSPIELEN`. Ein späterer Lauf mit BESTANDEN beendet das.

![Bestanden, und wohin das Modul kommt](img/de/plane-batch-pass.png)

| Ergebnis | Bedeutung |
| --- | --- |
| BESTANDEN, grün | der Lauf hat bestanden |
| NICHT BESTANDEN, rot | das Servo oder seine Anlenkung hat nicht bestanden; die Karte sagt, was war und was zu prüfen ist |
| FREI, grün | NUR SUCHEN: kein Ende blockiert |
| BLOCKIERT, gelb | NUR SUCHEN: die Pulse, bei denen das Servo blockiert. Ein Servo, das höchstens 30us neben PULS MITTE blockiert, bekommt den Grund 321 und was zu prüfen ist: ein solches Ende ist kein Ende des Wegs |
| DURCH FEHLER BEENDET, rot | der Prüfstand hat den Lauf beendet; die Position kommt am Ende nochmal |
| GESTOPPT, NICHTS GESCHRIEBEN, gelb | kein Ergebnis; die Position kommt am Ende nochmal |

IN RUHE ist der Strom aller gesteckten Servos bei eingeschalteter Versorgung
ohne Puls, gemessen vor jedem Lauf. Über 200mA steht er in Gelb. Die 200mA sind
gewählt, nicht gemessen.

### Wie das Modul sitzt

Eine Serie liest immer das Winkelmodul, egal was WINKELQUELLE sagt. Das Modul misst
den Winkel über die Schwerkraft:

| Ruder | Modell | Modul |
| --- | --- | --- |
| Querruder, Klappe, Störklappe, Elevon, Höhenruder | aufrecht | flach auf dem Ruder, eine Kante parallel zum Scharnier, egal wie herum |
| V-Leitwerk | aufrecht, bis 60° zwischen Scharnierlinie und Waagerechter | ebenso |
| Seitenruder | auf der Seite; die Serie fragt einmal danach und nimmt die Seitenruder zuletzt | ebenso |

| Was die Karte sagt | Wann | Was zu tun ist |
| --- | --- | --- |
| `Das Ruder steht zu steil` (907) | die Fläche des Moduls steht mehr als 60° schräg: Die Zeile WINKEL zeigt ZU STEIL in Rot. Nach der ersten Bewegung: Die Scharnierlinie steht mehr als 60° schräg, oder der Weg des Laufs würde das Modul bis auf 4° an die Senkrechte drehen. Nach dem Auslesen des Servos: Der Pulsbereich, den der Lauf ihm gibt, würde es bis auf 3.4° heran drehen. Der Lauf endet, bevor etwas geschrieben ist | das Modell so legen, dass dieses Ruder waagerecht liegt |
| `Das Winkelmodul sitzt schief` (908) | die Scharnierlinie liegt 27° oder mehr neben jeder Kante des Moduls, gemessen an der ersten Bewegung, egal wie das Modell steht | das Modul drehen, bis eine Kante parallel zum Scharnier liegt |
| `Zu wenig Bewegung am Modul` (901) | das Ruder drehte sich unter 1.0° oder zu wenig, um die Scharnierlinie für einen Ausschlag auf 1% zu kennen | sitzt das Modul fest auf diesem Ruder, und bewegt das Servo es |

Ein Lauf liest den wahren Winkel des Ruders um sein Scharnier. Die erste Bewegung zeigt
die Scharnierlinie über die Schwerkraft davor und danach. Ab dann gelten die Suche, die
Ziele, die Prüfungen nach dem Schreiben, der angezeigte Winkel und die Dateien für den
Winkel um diese Linie. Jeder Lauf findet seine eigene Linie, auch wenn die Richtung
gespeichert ist. Ein Modul bis 27° neben der Linie und ein Scharnier bis 60° Schräge
bringen keinen eigenen Fehler. Bericht und CSV nennen die Linie in Grad ab der Achse des
Moduls, die daneben liegt.

| Was den Winkel begrenzt | Größe |
| --- | --- |
| das Rauschen der Linie, bei 95% | unter 1% des Ausschlags, sonst endet der Lauf (901): 20° Ausschlag an einem Scharnier mit 45° brauchen eine erste Bewegung von 0.9°, wenn das Ruder quer zum Scharnier waagerecht steht, und von 1.7°, wenn es dort 10° schräg steht (gerechnet) |
| die zwei Winkel des Moduls in Schritten von 0.01° | höchstens 0.02°, bis 4° vor der Senkrechten (gerechnet) |
| das Modul entlang der Scharnierlinie vom Ruder abgehoben | sieht der Lauf nicht: Am V-Leitwerk mit 45° ist ein Ausschlag bis 10% falsch, wenn das Modul 5° absteht, bis 23% bei 10°; an einem waagerechten Scharnier 0.4% und 1.4% (gerechnet). Das Modul muss flach auf dem Ruder liegen |

An welcher Stelle des Ruders das Modul liegt, ist egal: Jede Stelle dreht sich um
denselben Winkel.

### Mehr Servos als Ports

![Das nächste Servo einstecken](img/de/plane-batch-plug.png)

Positionen ohne Port kommen nach denen mit einem. Alles ist aus: Wähle den Port,
zieh das Servo dort ab und stecke das neue ein. Es fährt mit eigenem Halten zur
Mitte. Die Punkte zeigen den Port jedes Servos in der Serie; die Ports, die
beim Modell gespeichert sind, bleiben.

Bei RUDER AUTO kommen die Seitenruder zuletzt, das Modell liegt dann auf der
Seite: Das Winkelmodul misst über die Schwerkraft.

### Ein Modell am Servomodul

![Das Modul fragt zuerst](img/de/plane-batch-node-accept.png)

Die Serie läuft an dem RSN9, das beim Modell gespeichert ist. Nach jedem neuen
Verbinden und nach einem STOP fragt das Modul einmal auf seinem eigenen
Bildschirm: PANEL ANNEHMEN, dort 2s halten. Die Seite zeigt diese Frage so, wie
das Modul sie zeichnet; NOCHMAL FRAGEN öffnet sie nach ihren 10s neu. Dabei
wird nichts ARMED. Vorher kann das Panel die Ports des Moduls nicht lesen.

![Einmal Halten für die Ports des Moduls](img/de/plane-batch-node-center.png)

SCHIENE nennt alles, was das Halten einschaltet: die Schiene mit ihrer Spannung,
den Port und ARM. Die Schiene hat 5.00V, beim AUTOMATISCHEN TEST die
Versorgungsspannung der Position. Die 2s am Panel sind das eine Halten für ein
Servo. AUCH AM MODUL HALTEN: Danach fragt das Modul auf seinem Bildschirm ARM FÜR
EINEN LAUF, und vor den 2s dort bewegt sich nichts. Bei CENTER gelten ein Halten
und eine solche Frage für alle Ports der Reihe.

Das Panel richtet den Port nach dem Halten selbst ein: QUELLE BENCH, einen
Programmierport oder einen PWM-Platz auf dem Pin des Ports, die Spannung, die
Schiene, den Port. Nach dem Lauf, egal wie er endet, schaltet es Schiene und Port
aus, liest beide als aus und gibt zurück, was der Port vorher hatte.

| Ende, während der Port eingerichtet ist | Was das Panel tut |
| --- | --- |
| ein Ergebnis, LAUF STOPPEN, der Bildschirm verlassen | sofort aus, dann der Port wie vorher |
| STOP, ein Fehler am Prüfstand | sofort aus; der Port geht zurück, sobald STOP gelöst und am Modul ANNEHMEN gehalten ist |
| Verbindung zum Servomodul verloren | das Modul schaltet 300ms nach dem letzten KEEPALIVE selbst ab; der Port geht mit der nächsten Verbindung zurück, sobald am Modul ANNEHMEN gehalten ist |
| Winkelmodul verloren | ein Lauf, der den Winkel misst, endet, Schiene und Port aus; CENTER und ein LIMIT RUN ohne Winkelmodul laufen weiter |
| Panel neu gestartet | der Port geht zurück, sobald das Modul verbunden, angenommen, SAFE und aus ist; ein Hinweis sagt es |

Was vorher stand, liegt vor der ersten Änderung mit einer Prüfsumme im Flash des
Panels. Das Panel gibt es nur zurück, solange das Modul SAFE ist, Schiene und alle
Ports aus sind und kein anderer Lauf und kein Programmer das Modul benutzt.

- Das Ende des Laufs selbst stellt den Sollwert der Spannung vom letzten Schritt des
  Laufs aus zurück. Wird das nicht innerhalb von 3s übernommen oder geht der Port
  erst später zurück, nach einem STOP, einem Fehler, einer verlorenen Verbindung
  oder einem Neustart, dann erhöht das Panel den Sollwert nie: Er bleibt oder
  sinkt, und ein Hinweis nennt beide Werte.
- Ein Port, den jemand inzwischen geändert oder woanders gebunden hat, bleibt so,
  und ein Hinweis sagt es.
- Ein Port, dessen QUELLE AUS war, endet bei AUS, auch wenn jemand seitdem
  PASS-THROUGH gewählt hat; der Hinweis sagt dann QUELLE AUS. Einer, der mit freiem Pin auf
  BENCH stand, kann auf PASS-THROUGH enden: Das stellt das Modul nach einer
  verlorenen Verbindung oder einem STOP selbst ein.
- Lehnt das Modul die Rückgabe 3-mal im Abstand von 5s ab, bleibt der Port, wie er
  ist, und ein Hinweis sagt es. Keine Antwort ist keine Ablehnung: Das Panel
  versucht es dann alle 5s wieder.
- Ein Eintrag, der nicht lesbar ist, wird nie zurückgegeben. Die Seite sagt es,
  und vor PORT SO LASSEN startet kein Lauf. Sieh vorher bei AUSGÄNGE nach.

Solange ein Port zurückgeht, ist das Halten auf dieser Seite grau mit dem Grund
BESCHÄFTIGT, und SERVO lehnt eigene Läufe am Modul mit demselben Wort ab.

Nichts startet, mit dem Grund auf der Seite:

- wenn ein anderes Modul gebunden ist als das des Modells: Die Seite nennt beide.
  DIESES MODUL NEHMEN stellt das Modell um, sobald die Datei der Serie ausgelesen
  ist, danach ist jeder Port zu prüfen;
- wenn die Firmware des Moduls keinen Kanal-Stream hat oder sein Board kein RSN9
  ist;
- wenn der Port bei AUSGÄNGE einen Regler, PPM oder S.BUS oder an einem
  Programmierport DSHOT steuert oder ein BEC ihn speist: Das Panel nennt es und
  stellt es nicht um;
- wenn alle 4 Programmierports des Moduls mit etwas anderem als einem Servopuls
  belegt sind oder für einen AUTOMATISCHEN TEST kein Platz bei AUSGÄNGE frei ist;
- solange ein Port auf seine Rückgabe wartet. PORT SO LASSEN verwirft das
  Gespeicherte, und der Port bleibt, wie der Lauf ihn eingestellt hat.

### Das Ende

![Die Übersicht einer Serie](img/de/plane-sum.png)

ÜBERSICHT zeigt die Serie auf einen Blick: die Paare links gegen rechts, dann die
einzelnen Servos, zwei je Zeile. Die Überschrift nennt den Lauf und zählt, was bestanden
und nicht bestanden hat, entfallen und offen ist; Grün heißt, jedes Servo der Serie hat
sein Ergebnis und das Modell ist noch das der Serie; nach einer Änderung ist sie gelb. Eine
Position, die seither ein anderes Servo hat, zählt als offen. Sie sagt, was geprüft ist, und nicht, ob das Modell fliegt. Die Zeile unter
der Tabelle nennt den nächsten Schritt: Werte zurückspielen, ein Servo, das nicht
bestanden hat, eines, das blockiert, ein offenes oder ein entfallenes.

| Lauf | Linke und rechte Seite | Unterschied |
| --- | --- | --- |
| RUDER AUTO | die Ausschläge nach oben und unten, Seitenruder links und rechts, in ° | der Ausschläge |
| LIMIT RUN | die Enden, OBEN zuerst; `1084-1937us`, wo die Richtung nicht bekannt ist | der Abstände der Enden von der Impulsmitte, oben mit oben |
| AUTOMATISCHER TEST | Stellzeit, Haltestrom und höchster Strom | jedes der drei Werte |

Ein Wert wird bewertet: Ein Ausschlag ist rot, wenn er um mehr als die TOLERANZ seiner
[Gruppe](#ausschläge-je-gruppe) vom Sollwinkel abweicht. Es gilt die Toleranz, mit der der
Lauf lief. Für den Rest ist keine Grenze festgelegt, deshalb steht ein Unterschied ohne
Farbe da.

Ein Unterschied braucht auf beiden Seiten einen fertigen Lauf, mit dem Servo und den
Winkeln, die beim Modell stehen. Statt eines Unterschieds sagt die Zeile, warum keiner
da ist:

| Text | Bedeutung |
| --- | --- |
| ACHSE / SCHARNIERLINIE | ein Ausschlag geht um die [Scharnierlinie](#wie-das-modul-sitzt), der andere um die Achse des Moduls |
| ACHSE UNBEKANNT | ein Ausschlag kommt aus einer Datei mit Format 1, die nicht sagt, worum der Winkel geht |
| RICHTUNG UNBEKANNT | LIMIT RUN: Ob 1000us oben ist, ist aus RUDER AUTO bekannt, und eine Seite hatte keinen |
| ZWEI SPANNUNGEN | die beiden Tests liefen mit verschiedenen Versorgungsspannungen |
| RUHE HOCH, OHNE RUHE | ein Ruhestrom liegt über 200mA oder ist nicht gemessen; der Wert gilt für alle Servos und steht blass da |
| ANDERES SERVO, ALTE WINKEL | die Position hat seit dem Lauf ein anderes Servo, oder die Gruppe andere Winkel oder eine andere TOLERANZ |

Am Prüfstand ist der Strom im AUTOMATISCHEN TEST der aller Servos an der Versorgung. Der
Ruhestrom, vor dem Lauf bei stehenden Servos gemessen, ist abgezogen: ÜBER RUHE. An einem
Servomodul ist der Wert der des Ports, und nichts wird abgezogen. Ein Modul liefert keine
Stellzeit; die Spalte zeigt `-`.

![Ein Paar der Übersicht](img/de/plane-sum-one.png)

Eine Zeile mit ihrem `>` öffnet die Seite ihrer Servos: alle Werte, den Sollwinkel und
die Toleranz, woran der Strom gemessen ist, den Grund eines Laufs, der nicht bestanden
hat, und was zu tun ist. WIEDERHOLEN lässt dieses Servo nochmal laufen, LAUF ÖFFNEN öffnet
die CSV des Laufs in [LOGS](Screens-de.md#logs). Eine Wiederholung ersetzt die Zeile; die
Datei des früheren Laufs bleibt.

Ein Lauf, der nach einem Schreiben nicht besteht, lässt seine Werte im Servo. Die Zeile
behält die beiden Werte davor, `WERTE VORHER`, bis eines davon geschieht:

- ein späterer Lauf mit RUDER AUTO besteht, oder einer mit LIMIT RUN und SEARCH+PROG, der
  ein Ende setzt. AUTOMATISCHER TEST und NUR SUCHEN setzen nichts im Servo und lassen die
  Werte in der Zeile, ebenso ein SEARCH+PROG, das beide Enden frei findet;
- ZURÜCKSPIELEN auf der Seite KST oder HITEC bringt sie zurück;
- ein späterer Lauf der Position liest genau die alten Werte im Servo.

Ein Servo, das an eine andere Position des Modells kommt, nimmt seine Werte mit. Eine
Zeile mit solchen Werten zeigt unter ihrem Namen in Gelb `ZURÜCKSPIELEN`, ein Paar mit der
Seite.

Das Panel führt einen [Eintrag für das Servo](Servo-de.md#die-werte-vor-einem-fehlgeschlagenen-lauf)
mit der Kennung, die das Servo im fehlgeschlagenen Lauf hatte. Wird der Eintrag geschlossen, erfährt
es die Zeile, auch nach einem Neustart und mit anderen fehlgeschlagenen Läufen dazwischen. Gibt es
keinen Eintrag mehr, oder kamen die Werte von Hand oder aus einer Datei zurück, erfährt sie es mit
dem nächsten Lauf der Position.

ÜBERSICHT unter SERIE zeigt die letzte Serie wieder, und [LOGS](Screens-de.md#logs) unter
MODELLE jede. Dort ist sie nur zum Lesen und sagt, wenn es eine spätere Serie gibt. Sie
entsteht aus der Datei der Serie: Ein seither geändertes Modell zeigt seine Serie, wie sie
war, mit `MODELL SEITHER GEÄNDERT`, und blass die Zeilen, die veraltet sind.

![Die Liste am Ende](img/de/plane-batch-end.png)

LISTE nennt jede Position mit ihrem Ergebnis und ihren Ausschlägen, ihren
Enden oder ihrem Grund. WIEDERHOLEN lässt ein Servo nochmal laufen. Solange
Positionen offen sind, zählt die Seite sie in Gelb: LAUF ist für eine davon,
FORTSETZEN für die nächste.

Nach jedem Servo sind die Ergebnisse auf der Karte: `plane.csv` hält die Nummer
der Serie und das Ergebnis jeder Position, `batch_NNN.csv` daneben eine Zeile je
Servo mit den Zielen, den Ausschlägen, den Enden, den Strömen, dem Servo, wie
der Lauf es hinterließ, und dem Namen der Datei des Laufs. Höchstens 6.144
Bytes, mit einer Prüfsumme. Der nächste GO wartet, bis das letzte Ergebnis auf
der Karte ist. Ein Stromausfall kostet höchstens den laufenden Lauf.

Hat die Karte ein Ergebnis nicht angenommen, fragt das Verlassen der Serie: NEU
SPEICHERN, TROTZDEM VERLASSEN oder ZURÜCK. Nach TROTZDEM VERLASSEN bleibt das
Ergebnis mit dem Modell im Panel, und SPEICHERN in der Zeichnung schreibt beide
Dateien. Ein Neustart verliert es. Liegt auf der Karte ein anderes Modell dieses
Namens, wird vor 2s HALTEN: ÜBERSCHREIBEN nichts geschrieben.

`batch_NNN.csv` hat Format 2; das Panel liest auch Format 1, dessen Zeilen keine
Stellzeit, keinen Haltestrom und keinen Strom neben den Enden haben. Die Zeile `plane` hält
Art, Verdrahtung und Anzahlen des Modells, `plane,glider bench 2 2 1 0 1 1 0 0 0 0 4`.
Nach `run` hat eine Zeile von Format 2:

| Spalte | Wert |
| --- | --- |
| `line_deg` | die Scharnierlinie zur Achse des Moduls, °; leer bei einem Winkel um die Achse, `unknown` bei einer Zeile aus Format 1 |
| `travel_ms`, `hold_ma` | AUTOMATISCHER TEST: Stellzeit und Haltestrom |
| `free_1000us_ma`, `free_2000us_ma` | der Strom neben jedem Ende, das Ruder frei |
| `way_1000us` | was 1000us ergibt, `up` oder `down`; am Seitenruder ist `up` links; leer, wenn nicht bekannt |
| `current_of` | `rail` für alle Servos, `port` für den Port eines Servomoduls |
| `supply_v` | die Versorgungsspannung des Laufs |
| `restore_1`, `restore_2` | die beiden Werte vor einem Lauf, der schrieb und nicht bestand; leer, wenn nichts zurückzuspielen ist |
| `left_1000us_pct`, `left_2000us_pct` | LIMIT RUN: der Anteil am Weg, %, eines Endes, das ein Mensch nicht schreiben ließ; leer für keines |

Die Zeile `pulses` von `batch_NNN.csv` ist `standard`, `narrow_760` oder `wide`;
`narrow_760` mit `rudder_auto` wird abgelehnt. Die Zeile `check` nennt die Ports,
die vor dem ersten Ansteuern zu prüfen sind, `check,P1 P3`, oder `check,none`.
Eine Zeile einer Position, die das Modell nicht hat, entfällt.

Eine Zahl in der Spalte `reason` ist einer der
[Kennzahlen der Gründe](Servo-de.md#kennzahlen-der-gründe) oder einer der Serie:

| Code | Grund |
| --- | --- |
| 901 | die erste Bewegung war zu klein für das Winkelmodul oder seine Scharnierlinie |
| 902 | die erste Bewegung ging um die andere Achse des Moduls |
| 903 | die erste Bewegung ging in die andere Richtung |
| 904 | der Lauf übernahm die Scharnierlinie nicht, die die erste Bewegung zeigte |
| 905 | AUTOMATISCHER TEST: eine Fahrt zeigte im Strom keine Bewegung |
| 906 | der Prüfstand kann das Servo nicht programmieren |
| 907 | das Ruder steht zu steil für das Winkelmodul |
| 908 | das Winkelmodul sitzt schief auf dem Ruder |

## Speichern

SPEICHERN in der Fußleiste schreibt die Änderungen; bis dahin sind sie nur im
Panel, und die Kachel MODELL im Hub zeigt NICHT GESPEICHERT. Das Home-Feld fragt
bei ungespeicherten Änderungen: BLEIBEN, VERWERFEN oder SPEICHERN. Ein anderer
Weg vom Bildschirm lässt das Modell und seine Änderungen bis zum nächsten Besuch
im Panel; ein Neustart verliert sie.

![Die Frage bei ungespeicherten Änderungen](img/de/plane-edit-leave.png)

Steht die Datei auf der Karte, nennt das Meldeband das Modell 4s lang in Grün.

![Ein gespeichertes Modell: das Meldeband in Grün](img/de/plane-edit-saved.png)

- Eine gezogene Karte lässt das Modell im Panel. SPEICHERN schreibt es, sobald
  eine Karte steckt.
- Eine volle oder schreibgeschützte Karte nennt das Meldeband. Die Datei auf der
  Karte bleibt, wie sie war.
- Eine Datei, die seit dem Lesen auf der Karte geändert wurde, wird nicht sofort
  überschrieben: BLEIBEN, NEU LESEN oder 2s Halten auf ÜBERSCHREIBEN. Scheitert
  NEU LESEN, bleiben das Modell und seine Änderungen.

Die Datei ist `Planes/<Modell>/plane.csv`, höchstens 4.096 Bytes, mit einer
Prüfsumme in der letzten Zeile. Das Speichern schreibt die ganze Datei neu:
Kommentare, die jemand von Hand eingefügt hat, gehen verloren. Das Speichern
schreibt `plane.new` daneben, entfernt `plane.csv` und benennt die neue Datei
um. Verliert die Karte zwischen den letzten beiden Schritten den Strom, liegt
das Modell in `plane.new`, und das Panel liest es von dort.
