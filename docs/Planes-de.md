# Modelle

<sub>[English](Planes.md) · **Deutsch**</sub>

![Ein Segler auf dem Panel: jedes Servo ist ein Punkt an seinem Ruder](img/de/plane-edit.png)

Ein Modell hat bis zu 16 Servos. Jedes muss sein Ruder um den richtigen Winkel
drehen und darf nicht gegen einen Anschlag drücken. MODELL erledigt das für das
ganze Modell: Es merkt sich, welches Servo wo sitzt, lässt die Servos eins nach
dem anderen laufen, schreibt ihnen die Endpunkte und zeigt am Ende die linke gegen
die rechte Seite.

**Was du brauchst:**

- die RCbench mit einer SD-Speicherkarte im Panel;
- das Modell mit eingebauten Servos. Sie stecken am Programmierport (J1), 4 auf
  einmal. Dort sind es immer 5V;
- nur wenn du Winkel einstellen willst: das [Winkelmodul](Nodes-angle-de.md), ein
  kleines Zusatzgerät, das auf dem Ruder liegt und misst, wie weit es sich dreht.

Endpunkte schreibt die RCbench in Servos von KST, Chaservo und Hitec. Die Anschläge
findet sie bei jedem Servo. Als Extra nimmt ein
[Servo Modul(9x)](RemoteServo-de.md) 9 Servos auf einmal.

Bevor du ein Servo einsteckst:

- Zieh den Akku des Modells ab und nimm die Luftschraube ab, oder trenne den Regler
  vom Motor.
- Zieh die Servokabel aus dem Empfänger. Nur die RCbench versorgt und bewegt die
  Servos.

Die nächsten zehn Schritte führen vom Modell zu Servos, die eingestellt sind.
Dahinter stehen unter [Im Einzelnen](#im-einzelnen) jede Regel, jede Grenze und
jede Datei.

## Vom Modell zu eingestellten Servos

### 1. Das Modell anlegen

![Die Typen](img/de/plane-type.png)

SERVO > MODELL zeigt die Modelle auf der Karte. Tippe auf NEUES MODELL und wähle,
was es ist. Für Servos auf dem Tisch gibt es SERVOS OHNE MODELL.

![Die Fragen eines neuen Modells](img/de/plane-new.png)

Tippe auf NAME und gib ihn ein. Sag, wie viele Querruder, Klappen und so weiter es
hat: Die Zeichnung folgt jedem Tippen. Unter SERVOS STECKEN AN bleibt AM PRÜFSTAND
stehen, das ist die RCbench; mit einem Servo Modul wählst du dort das Modul. ANLEGEN schreibt das Modell auf die Karte und
öffnet seine Zeichnung.

### 2. Jedem Ruder sein Servo geben

![Ein Segler mit seinen Servos](img/de/plane-edit.png)

Jedes Servo ist ein Punkt auf der Zeichnung. Tippe auf einen Punkt und nenne das
Servo, das dort sitzt. Dafür gibt es drei Wege:

- SCANNEN liest den QR-Code auf dem
  [Etikett](Servo-de.md#gelabelte-servos-ablage) des Servos. Danach ist von selbst
  der nächste Punkt ohne Servo gewählt, so gehst du Etikett für Etikett durch das
  Modell.
- AUSWÄHLEN zeigt die Servos, die die Karte kennt. Die Zeile NEUE ID gibt einem Servo ohne Etikett die
  nächste ID.
- EINGEBEN öffnet die Tastatur.

![SCANNEN wartet auf ein Etikett](img/de/plane-edit-scan.png)

An der ID findet die RCbench die früheren Läufe des Servos wieder. WEITER springt
zum nächsten Punkt, dem etwas fehlt.

### 3. Sagen, wo jedes Servo steckt

PORT gibt dem gewählten Servo seinen Platz: J1-1 bis J1-4 am Programmierport, von
links nach rechts, oder S1 bis S9 am Servo Modul. Der Punkt zeigt ihn dann. Ist auf
[OUTPUTS](Screens-setup-de.md#outputs) der Platz J2-1 angemeldet, geht J1-4 nicht.
Gibt es mehr Servos als Plätze, lass die übrigen ohne: Die RCbench fragt später
danach, in Schritt 8. Eine RCbench ohne Carrier nennt die Plätze `P1` bis `P4`.

### 4. Die Ausschläge einstellen

![Die Ausschläge jeder Gruppe](img/de/plane-edit-angles.png)

AUSSCHLAG legt fest, wie weit sich die Ruder drehen sollen. Beide Seiten haben
dieselben Werte, die zwei Querruder also dieselben Winkel. Gib den Winkel nach oben
und den nach unten ein, beim Seitenruder nach links und nach rechts. TOLERANZ ist,
wie weit ein Ruder daneben liegen darf und trotzdem besteht. SPEICHERN schreibt das
Modell auf die Karte.

### 5. Wählen, was geschehen soll

![Die Wahl des Laufs](img/de/plane-batch-runs.png)

Tippe auf SERIE. Eine Serie ist ein Lauf für jedes Servo des Modells.

| Du willst | Wähle |
| --- | --- |
| dass jedes Ruder seinen Ausschlag erreicht | RUDER AUTO, mit dem Winkelmodul |
| wissen, ob eine Anlenkung gegen einen Anschlag drückt, und nichts ändern | LIMIT RUN, NUR SUCHEN |
| Endpunkte kurz vor den Anschlägen, ohne Winkelmodul | LIMIT RUN, SUCHEN+PROG |
| Stellzeit und Strom jedes Servos | AUTOMATISCHER TEST; nicht an J1, weil dort fest 5V anliegen |

RUDER AUTO und SUCHEN+PROG schreiben die Endpunkte in das Servo selbst. Die anderen zwei
schreiben nichts.

Für die Mitte, RUDER AUTO und LIMIT RUN stellst du keine Spannung ein: Sie versorgen
jedes Servo mit 5.0V, auch eines für Hochvolt. Der AUTOMATISCHE TEST läuft mit 4.8V und
6.0V und danach von 5.0V abwärts, am Servo Modul und an einer RCbench ohne Carrier, und
jedes Servo, das dort steckt, bekommt das. Verträgt eines davon keine 6.0V, schalte vor dem Start unter
SERVO > TEST > OPTIONEN `Stufe 6.0V` aus, oder lass das Servo abgezogen und ohne PORT.

Lass die Pulse auf STANDARD, außer bei zwei Arten von Servos. Ein Heckservo mit der
Mitte bei 760us braucht NARROW 760: STANDARD fährt es in seinen Anschlag. Ein
Hitec-Servo braucht WIDE für einen Lauf, der schreibt. Eine Serie hat eine Wahl für alle
ihre Servos ([Läufe und Pulse](#eine-serie)). Tippe dann auf NEUE SERIE STARTEN.

### 6. Jedes Servo zur Mitte bringen

![Alle Servos zur Mitte](img/de/plane-batch-center.png)

Lass das Winkelmodul noch weg und sieh nach, ob sich jedes Ruder bewegen kann. Halte
die Taste 2s. Die Servos fahren eins nach dem anderen zur Mitte, jedes mit seiner vollen
Geschwindigkeit: Die RCbench kann nicht wissen, wo ein Servo steht, und deshalb nicht
langsam anfangen. Halte Hände und Werkzeug von allen Rudern weg. Prüfe danach die
Anlenkungen: Der Ausschlag zählt von dort, wo das Ruder hier steht.

Nimm eine Anlenkung vorher vom Servoarm ab, wenn das Ruder in der Mitte des Servos gegen
einen Anschlag drücken würde. Häng sie wieder ein, wenn das Servo dort steht.

SPANNUNG nennt, was das Halten einschaltet, hier 5.0V. Bei einem Servo Modul(9x), das mit dem Panel
gekoppelt ist und APP MODE ein hat, ist das das einzige Halten, hier und in den Schritten 7
und 8. Die Servos bewegen sich dann, auch wenn niemand daneben steht: Sieh vor jedem Halten
nach dem Modell. Mit APP MODE aus oder älterer Firmware fragt das Modul auch auf seinem
eigenen Bildschirm ([Ein Modell am Servo Modul](#ein-modell-am-servo-modul)).

### 7. Servo für Servo laufen lassen

![Bereit für GO](img/de/plane-batch-ready.png)

Die Karte nennt das Ruder, das dran ist. Bei RUDER AUTO klemmst du das Winkelmodul flach
darauf, eine Kante parallel zum Scharnier. Eine rote Zeile sagt, was fehlt; tippe darauf
für den Grund. Ist keine rot, halte GO 2s, dann Hände weg. Vor einem AUTOMATISCHEN TEST
nennt SPANNUNG jede Spannung des Laufs.

![Wohin hat es sich bewegt](img/de/plane-batch-way.png)

Beim ersten RUDER AUTO eines Ruders bewegt die RCbench es ein wenig und fragt, wohin es
gegangen ist. Antworte so, wie du es von hinten siehst.

![Bestanden, und wohin das Modul kommt](img/de/plane-batch-pass.png)

Das Ergebnis heißt BESTANDEN, oder es sagt, was war und was zu prüfen ist. Steht
ein Fehler der RCbench dahinter, nennt eine Zeile dazwischen seinen Ort,
`ERROR LINK`; die Datei der Serie behält nur die Kennzahl des Grundes. Dann nennt
die Karte das Ruder, auf das das Modul als Nächstes kommt. Darunter sagt WEG GENUTZT, wie viel vom Servoweg
die Winkel dieses Ruders nutzen. Unter 80% nennt die Karte zwei Auswege: ein kürzeres
Servohorn oder ein längeres Ruderhorn, jedes mit seinem Faktor. Ändere eins davon und
tippe dann auf WIEDERHOLEN ([Weg genutzt](Servo-de.md#weg-genutzt)). STOP schaltet jeden Ausgang
sofort aus, egal wann du es drückst. Ein Lauf, der schreibt und dann nicht besteht,
lässt andere Werte im Servo: Die Karte sagt es. ZURÜCKSPIELEN unter SERVO > KST, bei einem
Hitec-Servo unter SERVO > HITEC, bringt die alten zurück.

### 8. Die nächsten Servos einstecken

![Das nächste Servo einstecken](img/de/plane-batch-plug.png)

Sind noch Servos ohne Port übrig, ist alles aus, und die Karte sagt, welches Servo du
einstecken sollst. Für ein Servo ohne Port ist der erste markiert: J1-1 auf dem
rbmod-Carrier, `P1` auf einem anderen Board. Wähle den Port, zieh das Servo dort ab, stecke das neue ein und tippe
auf EINGESTECKT. Nimm das Winkelmodul ab: Das neue Servo fährt mit einem eigenen Halten
von 2s zur Mitte. Danach geht es weiter wie in Schritt 7. Bei RUDER AUTO kommen die
Seitenruder zuletzt: Lege das Modell dafür auf die Seite, wie es die Karte sagt.

### 9. Die Übersicht lesen

![Die Übersicht einer Serie](img/de/plane-sum.png)

ÜBERSICHT stellt die linke gegen die rechte Seite. Die Überschrift ist grün, wenn jedes
Servo bestanden hat oder nach NUR SUCHEN frei ist. Ein Winkel in Rot liegt um mehr als
die TOLERANZ daneben. Ein Servo, in dem noch die Werte eines nicht bestandenen Laufs
stehen, hat ZURÜCKSPIELEN unter seinem Namen; eines, dessen Winkelquelle nicht
antwortete, hat OHNE WINKEL. Die Zeile unten nennt, was als Nächstes zu
tun ist. Tippe auf eine Zeile für alle ihre Werte; WIEDERHOLEN lässt dort dieses Servo
nochmal laufen.

Die Übersicht sagt, was die Serie geprüft hat. Sie sagt nicht, dass das Modell fliegen
darf: Probiere die Ruder vorher mit deinem Sender.

### 10. Später nachsehen

Nach jedem Servo liegt alles auf der Karte. Eine abgebrochene Serie geht mit SERIE
FORTSETZEN weiter. LOGS am Panel zeigt jede Serie unter MODELLE.

Am Computer öffnest du den [Log-Viewer](https://subtilitas.github.io/rcbench/logs/)
im Browser, klickst auf ORDNER ÖFFNEN und wählst die SD-Karte. Er zeigt dieselbe
Übersicht und mit einem Klick den Lauf jedes Servos. Am Handy wählst du mit DATEI
ÖFFNEN `plane.csv`, `batch_NNN.csv` und die Lauf-Dateien zusammen aus. Die Dateien
bleiben auf deinem Gerät.

## Im Einzelnen

Die Teile ab hier halten die Regeln hinter den Schritten fest.

## Die Liste

![Die Modelle auf der Karte](img/de/plane.png)

Die Kachel MODELL oben im [SERVO-Hub](Screens-bench-de.md#servo) öffnet die Liste der
Modelle auf der Karte, nach Namen, 5 je Seite. Eine Zeile zeigt den Namen, den
Typ, wie viele Positionen ein Servo haben, und das Ziel. Tippen öffnet das
Modell. NEUES MODELL beginnt ein neues.

Eine Datei, die sich nicht lesen lässt, zeigt den Namen ihres Ordners, die Zeile
und den Grund in Rot. Sie öffnet nicht: Repariere oder lösche `plane.csv` in
FILES. Eine Datei von neuerer Firmware öffnet nach einem Update
des Panels. Ordner in `Planes` mit einem Namen, den kein Modell haben kann,
zählt eine Zeile unter NEUES MODELL. Ohne Karte sagt die Liste das, und eine
eingesteckte Karte wird sofort gelesen.

## Ein neues Modell

| Typ | Fragen |
| --- | --- |
| SEGLER | Querruder 1 oder 2 je Fläche, Klappen 0 bis 2 je Fläche, Störklappen 0 oder 1 je Fläche, Leitwerk Kreuz, T oder V, Extra-Servos 0 bis 4 |
| MOTORMODELL | Querruder 1 oder 2 je Fläche, Klappen 0 bis 2 je Fläche, Leitwerk Kreuz, T oder V, Höhenruderservos 1 oder 2, Extra-Servos 0 bis 4 |
| KUNSTFLUG | Querruder 1 oder 2 je Fläche, Höhenruderservos 1 oder 2, Seitenruderservos 1 oder 2, Extra-Servos 0 bis 4 |
| DELTA | Elevons 1 oder 2 je Seite, Seitenruderservos 0 bis 2, Extra-Servos 0 bis 4 |
| HELIKOPTER | Taumelscheibenservos 3 oder 4, Extra-Servos 0 bis 4; der Heckrotor hat ein Servo |
| SERVOS OHNE MODELL | wie viele, 1 bis 4 |

![Ein Motormodell mit allen Rudern, die es haben kann](img/de/plane-motor.png)
![Ein Kunstflugmodell](img/de/plane-aero.png)
![Ein Delta](img/de/plane-delta.png)
![Ein Helikopter](img/de/plane-heli.png)
![Servos auf dem Tisch](img/de/plane-table.png)

- **Der Name** ist der Ordner des Modells auf der Karte: höchstens 23 Zeichen, ohne
  die Zeichen, die ein Dateiname auf der Karte nicht annimmt. Ä, Ö, Ü und ß zählen
  2. Solange er fehlt, ist ANLEGEN grau. Ein Name, den es auf der Karte schon gibt,
  wird abgelehnt, auch in anderer Groß- und Kleinschreibung.
- **SERVOS STECKEN AN** gibt dem Modell ein Ziel: den Prüfstand oder das gebundene
  [Servo Modul](RemoteServo-de.md). Ohne gebundenes Modul öffnet SERVO MODUL BINDEN
  dessen Eintrag in WIRELESS; das Home-Feld führt zurück.
- Solange die Datei geschrieben wird, lässt sich die Seite nicht ändern.

BEARBEITEN auf der Zeichnung öffnet dieselbe Seite für ein Modell auf der Karte.
Ein entferntes Ruder behält sein Servo bis zum Speichern und hat es wieder, wenn
es vorher zurückkommt. Die Datei hat dafür keinen Platz, deshalb fragt SPEICHERN
zuerst und nennt, wie viele Positionen und Gruppen mit Ausschlägen verloren
gehen: ABBRECHEN oder OHNE SIE SPEICHERN. Ein Wechsel zwischen Prüfstand und
Servo Modul leert die Ports; sind Ports gesetzt, fragt das Panel vorher.

![BEARBEITEN bei einem Modell auf der Karte](img/de/plane-edit-page.png)

### Ein anderer Name, und weg von der Karte

- **UMBENENNEN** öffnet die Tastatur mit dem Namen des Modells. Es gelten die Regeln
  eines neuen Modells: Ein Name, den es auf der Karte schon gibt, wird abgelehnt,
  egal ob groß oder klein geschrieben. Das Modell behält seine Serien, und LOGS
  zeigt sie unter dem neuen Namen. Änderungen müssen vorher gespeichert sein.
- **MODELL LÖSCHEN** fragt auf einer Karte, die das Modell nennt, und will dort
  2s Halten. `plane.csv` und alle Serien des Modells sind dann endgültig weg. Die
  Ordner der Servos und ihre Läufe bleiben. Eine Datei, die jemand selbst in den
  Ordner des Modells gelegt hat, bleibt auch, und mit ihr der Ordner.

![Die Frage, bevor ein Modell verschwindet](img/de/plane-edit-page-delete.png)

Beides wird abgelehnt, solange SERVO, MOTOR oder ein Ausgang an ist und
solange das Ergebnis einer Serie noch nicht auf der Karte ist. Liegt auf der Karte
ein anderes Modell mit demselben Namen, bleibt es dort: Öffne es zuerst aus der
Liste. Auch FILES benennt den Ordner eines Modells um und löscht ihn.

## Servos und Ports

Ein Ring und ein Ruder in Cyan zeigen die gewählte Position.

| Punkt | Bedeutung |
| --- | --- |
| `+`, grauer Ring | kein Servo |
| `--`, blauer Ring | ein Servo, kein Port |
| `P2` oder `S4`, blau gefüllt | ein Servo und sein Port |
| grün mit Haken, gelb mit Dreieck, rot mit Kreuz | das Ergebnis in der Datei: bestanden oder frei, blockiert, nicht bestanden |

Die Karte rechts gehört zur gewählten Position:

- SCANNEN läuft bis SCAN BEENDEN oder zur letzten Position. Dasselbe Etikett zählt
  innerhalb von 3s einmal. Solange SCANNEN an ist, ändert ein Etikett das aktive
  Servo nicht. SCANNEN braucht den Scanner, eingeschaltet in SETUP > SENSORS.
- AUSWÄHLEN listet die Servos, für die die Karte einen Ordner hat,
  `Servos/<id>`, die höchste Seriennummer zuerst, höchstens 96; hat die Karte
  mehr, sagt es die Liste. Die erste Zeile nimmt das Servo weg.
- NEUE ID, die zweite Zeile dieser Liste, gibt der gewählten Position die nächste ID. Ihr Präfix ist der
  ID-PRÄFIX von SERVO, ihre Nummer eins über der höchsten, die ein Ordner in `Servos` oder ein Servo
  dieses Modells hat, wie [NEUE ID von SERVO](Servo-de.md#gelabelte-servos-ablage) zählt. Das Tippen
  schreibt den leeren Ordner `Servos/<ID>`, und SERIE ist grau, bis die Karte antwortet; SPEICHERN schreibt
  die ID in das Modell. Das aktive Servo bleibt, welches es war.
- EINGEBEN beginnt mit dem zuletzt getippten Präfix. OK schreibt den leeren Ordner `Servos/<ID>`, wo keiner
  ist: ab dann steht die ID in AUSWÄHLEN, und keine NEUE ID wiederholt sie. Eine gescannte ID bekommt
  ihren Ordner genauso.
- PORT listet die Ports des Ziels mit der Position, die jeden hat.
- Beide Listen stehen über der Hälfte der Zeichnung, in der die gewählte Position nicht liegt: Ihr Punkt
  bleibt zu sehen.
- AUSSCHLAG öffnet die Ausschläge der Gruppe. Ein Servo, das kein Ruder bewegt,
  hat dort stattdessen einen Namen von bis zu 23 Zeichen; Ä, Ö, Ü und ß zählen
  2.
- WEITER hält an einer Position ohne Servo oder ohne Port. Ist nur noch die gezeigte offen, ist der
  Knopf grau und sagt `NUR NOCH DIESES IST OFFEN`.

![Die Ports des Servo Moduls](img/de/plane-edit-port.png)

Die Liste des Prüfstands schreibt einen Namen bis 20 Zellen in 10 x 20. Steht ein längerer
in der Liste, `QUERRUDER RECHTS AUSSEN` hat 23, stehen alle ihre Namen in 8 x 16 neben
ihren Ports.

Eine Zeile unter dem Ziel nennt, was fehlt: ein Servo Modul, das nicht das
gebundene ist, oder ein Port, den der Prüfstand nicht hat.

Ein Port heißt an einem Servo Modul `S4` und am rbmod-Carrier `J1-2`. An einem
Board mit wählbaren Pins heißt er `P2`: PROG-PORT 2, sein GPIO steht auf
[OUTPUTS](Screens-bench-de.md#portnamen). Solange die Version des Carriers
nicht ausgelesen ist, heißen seine Ports wie auf jedem Bildschirm nach ihrer Leitung, `GPIO 13`. Die Datei des Modells enthält immer die Nummer des Protokolls, `P1` bis `P4`: Am Carrier ist
P n J1-(5 - n), `P1` also J1-4 ([Carrier: Die Stecker J1 und J2](Carrier-de.md#die-stecker-j1-und-j2)).

Eine ID und ein Port gehören immer nur zu einer Position. Ist sie oder er
vergeben, wird die Eingabe abgelehnt, und das Meldeband nennt die Position.

Gibt ein Port des Prüfstands gerade keinen Puls, steht der Grund in Gelb darunter. Er
lässt sich trotzdem wählen: Das Modell wird gespeichert, und eine Serie läuft auf diesem
Port nicht. Auf dem rbmod-Carrier steht an J1-4 `PWM-SLICE BELEGT`, solange J2-1 einen
PWM-Ausgang trägt, und mit einem IOmcu älter als Protokoll 4.48 an jedem Port
`IOMCU ZU ALT`. Auf einem von Hand verdrahteten Board steht an einem Port `PORT OHNE PIN`
oder `NICHT SERVO PWM`.

## Ausschläge je Gruppe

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

SERIE in der Fußleiste der Zeichnung lässt jedes Servo eines gespeicherten
Modells laufen, eins nach dem anderen: an PROG-PORT 1 bis 4 für ein Modell, das
am Prüfstand steckt, an S1 bis S9 für eines
[am Servo Modul](#ein-modell-am-servo-modul).

Eine Art Lauf gilt für die ganze Serie:

| Lauf | Was er tut | Wer mitmacht |
| --- | --- | --- |
| RUDER AUTO | stellt die Endpunkte, bis jedes Ruder seinen Ausschlag hat ([AUTO-Endpoints](Servo-de.md#auto-endpoints)); misst mit dem [Winkelmodul](Nodes-angle-de.md) | die Ruder; ein Servo ohne Ruder entfällt mit Namen |
| LIMIT RUN | sucht, wo jedes Servo blockiert ([LIMIT RUN](Servo-de.md#eingebaute-mechanische-endlage)); NUR SUCHEN schreibt nichts, SUCHEN+PROG schreibt die Endpunkte | NUR SUCHEN: jedes Servo; eines, das auf keine Programmierung antwortet, wird von PULS MIN bis PULS MAX gesucht. SUCHEN+PROG: KST, Chaservo und Hitec |
| AUTOMATISCHER TEST | Stellzeit, Strom und Spannungsstufen | jedes Servo; nicht auf einem Carrier, dessen Ports fest 5V haben; am Servo Modul mit den Pulsen STANDARD |

![LIMIT RUN gewählt, mit NUR SUCHEN](img/de/plane-batch-runs-limit.png)

Eine Wahl der Pulse gilt für jedes Servo der Serie, egal was unter SERVO
eingestellt ist:

| Pulse | PULS MIN / CENTER / MAX | Für |
| --- | --- | --- |
| STANDARD | 1000/1500/2000us | analoge und digitale Servos, 50Hz |
| NARROW 760 | 660/760/860us | Heckservos mit der Mitte bei 760us |
| WIDE | 800/1500/2200us | Servos, deren Bereich über 1000 bis 2000us hinausgeht; ein Hitec-Servo braucht es für einen Lauf, der programmiert |

Die Wahl wird mit der Serie gespeichert. PULS nennt sie vor jedem Halten, in Gelb, wenn
es nicht STANDARD ist: Pulse für ein anderes Servo fahren dieses in seinen Anschlag.
RUDER AUTO fährt 1000 bis 2000us und geht nicht mit NARROW 760. Hat ein Modell ein
einzelnes schmales Heckservo, lass es mit einem Tippen auf seinen Punkt aus. Danach
läuft es in einer eigenen Serie mit LIMIT RUN oder AUTOMATISCHER TEST und NARROW 760, in
der die anderen ausgelassen sind. Die zwei Heli-Typen von SERVO sind nicht in dieser
Wahl.

NEUE SERIE STARTEN gibt ihr die nächste Nummer, 001 bis 999. SERIE
FORTSETZEN macht mit der letzten dort weiter, wo sie stand.

### Vor dem ersten Servo

Einmal 2s Halten bringt die Servos auf PULS MITTE, einen Port nach dem anderen, immer
nur einen Puls; danach ist jeder Ausgang aus. Der erste Puls ist schon PULS MITTE, weil
der Prüfstand nicht erfährt, wo das Servo steht: Das Servo fährt mit seiner eigenen
Geschwindigkeit dorthin. Die Rampe der Läufe beginnt erst dort. PORT nennt die
Ports, für die das Halten gilt, und SPANNUNG, was es einschaltet: 5.0V, oder die
Schiene, wie sie gemessen ist, wo der Prüfstand keine Versorgung schaltet. Tippen auf
einen Punkt lässt dieses Servo aus, bevor es einen Puls bekommt; nochmal tippen nimmt es
wieder dazu. Das geht hier auch bei einem Servo ohne Port. NUR EIN SERVO und dann ein
Tipp auf einen Punkt lässt dieses Servo allein laufen, die anderen entfallen. Ist noch ein
Servo übrig, fehlt der Knopf; ein Tipp auf einen anderen Punkt nimmt dessen
Servo wieder dazu. PORT schreibt die Ports eines Steckers des Carriers als `J1-1/2/3/4`.

PORT ist rot und das Halten grau, solange einer seiner Ports keinen Puls gibt: J2-1 des
Carriers teilt sich PWM-Slice 0 mit J1-4, der IOmcu ist älter als Protokoll 4.48, oder
auf einem von Hand verdrahteten Board hat der Port keinen Pin oder steht nicht auf SERVO PWM.
Nach einem Wechsel des Ports steht in der Zeile des Messgeräts höchstens 3s lang
`WIRD EINGESTELLT` in Rot, solange der Kanal des INA3221 dafür eingestellt wird; bis
dahin ist das Halten grau.

Ein Servo, das auf dem ganzen Weg weniger als 20mA oder in Ruhe mehr als 150mA
zieht, wird genannt: WIEDERHOLEN, ÜBERSPRINGEN oder nach dem Prüfen weiter. Die
Servos danach warten auf ein neues Halten. Auf dem Carrier liegen die 5V an jedem
Steckplatz von J1 und der Puls an einem, deshalb fragt die Karte zuerst nach dem Platz:
`Steckt das Servo am richtigen Platz, J1-1, und richtig herum?`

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
Tab SERVO MODUL > TEST wird ebenso überwacht, bis Schiene und Ports
eingeschaltet sind.

### Die Mitte von Hand einstellen

FINE CENTER ist in den Images des Panels nicht enthalten: In welche Richtung ein Servo von KST oder
Chaservo dreht, wenn sich sein NEUTRAL ändert, ist nicht gemessen. `SERVO_FINE_KST_SIGN` in
`servo_fine.h` sperrt es, und keine Serie zeigt den Schritt. Mit bekannter Richtung arbeitet es so:

Nach dem Zentrieren aller Servos hat jedes Ruder den Schritt direkt vor seinem eigenen RUDER AUTO: FINE
CENTER ohne Winkelmodul, dann das Modul an das Ruder und der Lauf, dann das Modul ab und das nächste
Ruder. Beim Seitenruder liegt das Modell dabei auf der Seite. Den Schritt gibt es für jedes Servo von KST
oder Chaservo an einem Programmierport des Prüfstands oder an einem Port des Servo Moduls des Modells. Er
braucht Pulse nach STANDARD und am Prüfstand eine Versorgung, die der Prüfstand schaltet. Ein später eingestecktes Servo hat ihn anstelle des Zentrierens.

1. Alles ist aus. STEHT GERADE lässt das Servo, wie es ist. 2s Halten schaltet die Versorgung für
   jedes eingesteckte Servo ein, an einem Modul mit Portschaltern nur für dieses, und fährt dieses mit
   vollem Tempo auf PULS MITTE.
2. Das Servo hält. Stelle die Anlenkung von Hand ein und den Rest mit `-` und `+`: 2us je Tippen, 8
   Schritte je Sekunde beim Halten, höchstens 40us in jede Richtung.
3. 2s Halten schreibt den Puls als neue Mitte in das Servo und liest sie zurück. Hände weg: Der Strom
   des Servos geht zweimal aus und wieder an.
4. Das Servo hält PULS MITTE mit der neuen Mitte. STEHT GERADE geht weiter, NACHSTELLEN führt zurück
   zu `-` und `+`, und 2s Halten holt die alte Mitte zurück: die zuerst in diesem Lauf gelesene, nicht
   die zuletzt geschriebene. In einem neu gestarteten Lauf ist das die Mitte, die der Lauf davor hinterließ.

Bei jedem Ende gehen alle Ausgänge aus, auch nach STEHT GERADE. Die Seite sagt
dann SCHALTET AUS, und ALLES IST AUS, sobald das gelesen ist. An einem Servo
Modul heißt das: das Modulsignal AUS, die Schiene aus und unter 3.0V, kein Port
an. Was nach 2s noch an ist, steht mit STROM IST AN da, und was zu tun ist; nach
einem Abriss der Verbindung steht STROM NICHT AUSGELESEN da, und das Modul
schaltet selbst ab.

Von selbst endet der Schritt: nach 10min ohne Berührung, die letzten 60s werden gezählt; bei mehr
als 1.0A für 1500ms; bei 3.0A in einem Messwert; bei einem Puls, den der IOmcu 300ms lang nicht
annimmt, an einem Servo Modul 400ms; und bei allem, was jeden Lauf beendet.

An einem Servo Modul, das mit dem Panel gekoppelt ist, ist das Halten am Panel das einzige. Der Start gilt,
solange der Lauf geht: Das Panel bestätigt ihn alle 5s, ohne das schaltet das Modul nach 30s ab. Der
Blockierschutz des Moduls steht für diesen Lauf auf 3.0A für 400ms statt 1.0A für 400ms, denn hier drückt
eine Person an der Anlenkung; die 1.0A für 1500ms prüft das Panel.

Ein Schreiben, das zwischen den zwei Registern der Mitte abbricht, hinterlässt einen unbekannten Wert.
FINE CENTER und das Zentrieren einer Serie starten an diesem Port dann nicht, gleich welches Servo daran steckt.
Auf SERVO, Reiter KST: ALLES AUSLESEN, dann ZURÜCKSPIELEN oder den Vermerk verwerfen
([Ein unterbrochenes Schreiben](ServoProgrammer-de.md#ein-unterbrochenes-schreiben)).

Ein Lauf, der nach seinem Schreiben gestoppt wird, lässt die neue Mitte im Servo. ZURÜCKSPIELEN auf SERVO, Reiter
KST, holt die alte zurück, und die Serie zählt das Servo dann als unverändert. Eine neue Mitte öffnet ein BESTANDEN dieses Ruders wieder.

RUDER AUTO ändert den Stellweg und damit die Stellung eines Servos, dessen Mitte neben PULS MITTE
liegt. In der Simulation scheitert seine letzte Prüfung ab etwa 16us, mit Grund 316, bei Zielen von 20°
und 18° und einer Toleranz von 0.5°; an einem Servo ist das nicht gemessen. WIEDERHOLEN öffnet diesen Schritt dann wieder.

### Servo für Servo

- SPANNUNG nennt, was das Halten einschaltet, und zwar für jedes eingesteckte Servo,
  denn sie teilen sich die Versorgung. Beim AUTOMATISCHEN TEST stehen dort seine
  Spannungen in der Folge des Laufs: `4.8/6.0/5.0-3.0V` sind die Stufen 4.8V und 6.0V
  und dann der Brown-out-Test von 5.0V abwärts. Eine Position mit eigener `supply_v` in
  `plane.csv` läuft mit dieser einen Spannung. Ändern sich die Spannungen unter dem
  Finger, endet das Halten.
- Ist die Versorgung schon mit einer anderen Spannung an, steht das in Gelb da, `5.0V
  (7.4V AN)`: Das Halten stellt sie auf die erste Spannung des Laufs. Wo der Prüfstand
  keine Versorgung schaltet, zeigt SPANNUNG die Schiene, wie sie gemessen ist.
- Hat ein eingestecktes Servo eine eigene `supply_v`, die niedriger ist als die höchste
  Spannung eines AUTOMATISCHEN TESTS, und liegt diese über 5.0V, ist SPANNUNG rot mit
  seinem Port, und GO startet nicht. Ein ausgelassenes Servo, das noch steckt, zählt
  mit. Es gibt drei Auswege: das Servo abziehen, seinen PORT löschen und mit SERIE
  FORTSETZEN weitermachen; seine `supply_v` ändern; oder `Stufe 6.0V` ausschalten.
- Über 6.0V ist SPANNUNG gelb und nennt die Ports aller eingesteckten Servos: Das
  vertragen nur Servos für Hochvolt (HV).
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
- Jeder Lauf findet die Scharnierlinie an der ersten Bewegung und liest ab da den Winkel
  um sie. Die Achse des Moduls daneben, X oder Y, wird mit der Antwort gespeichert. NODE
  AXIS und NODE SIGN in SETUP bleiben, wie sie sind.
- Zeigt die erste Bewegung keine brauchbare Linie, endet der Lauf, bevor etwas
  geschrieben ist, und sagt warum: [wie das Modul sitzt](#wie-das-modul-sitzt).
- WINKEL auf der Karte vor dem Lauf zählt ab der Stellung, die das Modul beim Öffnen der Seite
  hatte, nicht ab der Waagerechten: `-1.0° AB START`, ab 10° ohne Nachkommastelle. Der Lauf nimmt bei
  PULS MITTE seinen eigenen Nullpunkt.
- LIMIT RUN und AUTOMATISCHER TEST messen keine Winkel, wenn die Winkelquelle von SERVO, etwa ein
  AS5600, eingeschaltet ist und beim Start eines Servos nicht antwortet. Die Karte vor dem Lauf hat
  dann die Zeile WINKEL in Gelb, `KEIN MESSWERT`; der Lauf, sein Ergebnis und die ÜBERSICHT zeigen
  `OHNE WINKEL`. Für jedes Servo gilt der Stand bei seinem Start. Eine Quelle, die während eines Laufs
  ausfällt, beendet ihn ([Servo](Servo-de.md#eine-stumme-winkelquelle)). RUDER AUTO startet dann
  nicht.
- Ist das gelesene Servo nicht das der letzten Serie oder nicht vom Hersteller,
  den sein Etikett nennt, fragt der Lauf vor dem ersten Schreiben; dabei ist
  jeder Ausgang aus.
- Nennt das Etikett keinen Hersteller, fragt ein Lauf, der schreibt, einmal
  danach: KST / CHASERVO, HITEC D-SERIE, ANDERES HITEC oder KEINS DAVON. Das
  letzte überspringt das Servo, weil der Prüfstand es nicht programmieren kann.
  Die nächsten Serien behalten die Antwort.
- LIMIT RUN mit SUCHEN+PROG fragt, bevor es ein Ende unter 40% des Weges seiner Seite schreibt
  ([Verfahren](Servo-de.md#verfahren)), über der Zeichnung des Modells. Ein gelassenes Ende macht die
  Zeile NICHT BESTANDEN, `UNTERES ENDE NICHT GESCHRIEBEN, 21%`; das andere Ende wird nur geschrieben, wenn ein früherer
  fehlgeschlagener Lauf gefunden hat, welcher Wert welche Seite begrenzt.
  Ohne Antwort endet der Lauf nach 300s, und die Zeile bleibt offen.

![Ein Ende nahe der Mitte](img/de/plane-batch-near.png)

Vom Ende eines Laufs an, auch von ZUR MITTE, bis sein Port zurück ist, sagt die Karte SCHALTET AUS und
ALLES IST AUS wie bei [der Mitte von Hand](#die-mitte-von-hand-einstellen), und LAUF STOPPEN entfällt. Solange ein weiteres
Servo der Reihe ohne neues Halten folgt, bleiben HÄNDE WEG und LAUF STOPPEN darunter stehen.

LAUF STOPPEN und STOP wirken beim Drücken. Ein STOP, NICHT BESTANDEN und
ein Fehler am Prüfstand schalten jeden Ausgang aus, und die Serie wartet. Das
Winkelmodul kommt ab, und das Servo fährt vor seinem nächsten GO nochmal zur
Mitte. Ohne 2s Halten startet nichts.

Endet ein Lauf, der schreibt, nach einem Schreiben mit NICHT BESTANDEN oder einem Fehler,
hält das Servo andere Werte als davor. Die Karte nennt sie, `LINKS 120>96  RECHTS 120>104`,
und wie sie zurückkommen: `VOR EINEM NEUEN LAUF IN KST ZURÜCKSPIELEN`. Ein späterer Lauf mit BESTANDEN beendet das.

| Ergebnis | Bedeutung |
| --- | --- |
| BESTANDEN, grün | der Lauf hat bestanden |
| NICHT BESTANDEN, rot | das Servo oder seine Anlenkung hat nicht bestanden; die Karte sagt, was war und was zu prüfen ist |
| FREI, grün | NUR SUCHEN: kein Ende blockiert |
| BLOCKIERT, gelb | NUR SUCHEN: die Pulse, bei denen das Servo blockiert. Ein Servo, das höchstens 30us neben PULS MITTE blockiert, bekommt den Grund 321 und was zu prüfen ist: ein solches Ende ist kein Ende des Wegs |
| DURCH FEHLER BEENDET, rot | der Prüfstand hat den Lauf beendet; die Position kommt am Ende nochmal |
| GESTOPPT, NICHTS GESCHRIEBEN, gelb | kein Ergebnis; die Position kommt am Ende nochmal |

![LIMIT RUN vor GO](img/de/plane-batch-limit-ready.png)
![Die Suche läuft](img/de/plane-batch-limit-running.png)
![NUR SUCHEN: Beide Enden dieses Servos blockieren](img/de/plane-batch-search-binds.png)

Nach NUR SUCHEN sagt die Karte bei einem Servo ohne Programmierung `Werte des Servos nicht ausgelesen: Prüfe Kabel und Strom.`, und in der ÜBERSICHT steht SERVOWERTE mit
`NICHT AUSGELESEN`. In `batch_NNN.csv` sind seine Zellen `family` und `model` leer. Die
gefundenen Enden gelten trotzdem.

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
| `Zu wenig Bewegung am Modul` (901) | das Ruder drehte sich unter 1.0° oder zu wenig, um die Scharnierlinie für einen Ausschlag auf 1% zu kennen | sitzt das Modul fest auf diesem Ruder, und bewegt das Servo es; auf dem Carrier zuerst: steckt das Servo an dem Platz von J1, den die Karte nennt |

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

Positionen ohne Port kommen nach denen mit einem. Ein später eingestecktes Servo fährt
mit eigenem Halten zur Mitte. Die Punkte zeigen den Port jedes Servos in der Serie; die
Ports, die beim Modell gespeichert sind, bleiben.

Bei RUDER AUTO kommen die Seitenruder zuletzt, das Modell liegt dann auf der
Seite: Das Winkelmodul misst über die Schwerkraft.

### Ein Modell am Servo Modul

![Einmal Halten für die Ports des Moduls](img/de/plane-batch-node-center.png)

Die Serie läuft an dem Servo Modul(9x), das beim Modell gespeichert ist. SCHIENE
nennt alles, was das Halten einschaltet: die Schiene mit ihrer Spannung, den
Port und das Signal. Die Schiene hat 5.00V; die Spannungen eines AUTOMATISCHEN
TESTS stehen in SPANNUNG.

| Das Modul | Halten für 2s |
| --- | --- |
| mit dem Panel gekoppelt, APP MODE ein | nur am Panel. Es gilt für einen Lauf mit dem Servo an seinem Port und den genannten Spannungen; bei CENTER für alle Ports der Reihe |
| APP MODE aus, oder ältere Firmware | PANEL ANNEHMEN am Modul nach jedem neuen Verbinden und nach einem STOP, dann das Halten am Panel und LAUF EINSCHALTEN? am Modul für jeden Lauf, bei CENTER einmal für die Reihe. Die Seite sagt AUCH AM MODUL HALTEN, und vor dem Halten dort bewegt sich nichts |

An einem Träger ohne Portschalter bekommt jedes eingesteckte Servo die Spannung, nicht nur
das des Laufs: SPANNUNG sagt es, und das Modul zeigt ALLE PORTS EIN. Zieh ab, was sie nicht
bekommen darf.

Solange ein Lauf läuft, zeigt das Modul den Port, den Namen des Panels, was Spannung hat, und
STOP. Ein STOP am
Modul oder eine verlorene Verbindung beendet den Lauf, das Einrichten und die Reihe von CENTER
sofort. Ein STOP an einem Modul, das wie oben gekoppelt ist, setzt auch den STOP des Panels:
Halte STOP am Panel 2s, dann halte für den Lauf neu. Von selbst geht nichts weiter. Ein zweites
Panel kann das Modul nicht übernehmen: `EIN ANDERES PANEL ODER TELEFON HAT DAS SERVO MODUL`.

![Das Modul fragt zuerst](img/de/plane-batch-node-accept.png)

Die Seite zeigt PANEL ANNEHMEN so, wie das Modul es zeichnet; NOCHMAL FRAGEN
öffnet es nach seinen 10s neu. Dabei wird nichts eingeschaltet. Vorher kann das
Panel die Ports des Moduls nicht lesen.

Das Panel richtet den Port nach dem Halten selbst ein: QUELLE BENCH, einen
Programmierport oder einen PWM-Platz auf dem Pin des Ports, die Spannung, die
Schiene, den Port. Nach dem Lauf, egal wie er endet, schaltet es Schiene und Port
aus, liest beide als aus und gibt zurück, was der Port vorher hatte.

| Ende, während der Port eingerichtet ist | Was das Panel tut |
| --- | --- |
| ein Ergebnis, LAUF STOPPEN, der Bildschirm verlassen | sofort aus, dann der Port wie vorher |
| STOP, ein Fehler am Prüfstand | sofort aus; der Port geht zurück, sobald STOP gelöst ist und das Modul das Panel angenommen hat, von selbst oder durch Halten dort |
| Verbindung zum Servo Modul verloren | das Modul schaltet 300ms nach dem letzten KEEPALIVE selbst ab; der Port geht mit der nächsten Verbindung zurück, sobald das Modul das Panel angenommen hat, von selbst oder durch Halten dort |
| Winkelmodul verloren | ein Lauf, der den Winkel misst, endet, Schiene und Port aus; CENTER und ein LIMIT RUN ohne Winkelmodul laufen weiter |
| Panel neu gestartet | der Port geht zurück, sobald das Modul verbunden, angenommen und samt Signal, Schiene und Ports aus ist; ein Hinweis sagt es |

Was vorher stand, liegt vor der ersten Änderung mit einer Prüfsumme im Flash des
Panels. Das Panel gibt es nur zurück, solange das Modulsignal, die Schiene und
alle Ports aus sind und kein anderer Lauf und kein Programmer das Modul benutzt.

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
- wenn die Firmware des Moduls keinen Kanal-Stream hat oder es kein Servo Modul(9x)
  ist;
- wenn der Port bei AUSGÄNGE einen Regler, PPM oder S.BUS oder an einem
  Programmierport DSHOT steuert oder ein BEC ihn speist: Das Panel nennt es und
  stellt es nicht um;
- wenn alle 4 Programmierports des Moduls mit etwas anderem als einem Servopuls
  belegt sind oder für einen AUTOMATISCHEN TEST kein Platz bei AUSGÄNGE frei ist;
- solange ein Port auf seine Rückgabe wartet. PORT SO LASSEN verwirft das
  Gespeicherte, und der Port bleibt, wie der Lauf ihn eingestellt hat.

### Das Ende

Zuerst stehen die Paare, dann die einzelnen Servos, zwei je Zeile. Die Überschrift
nennt den Lauf und zählt, was bestanden und nicht bestanden hat, entfallen und offen
ist. Grün heißt auch, dass das Modell noch das der Serie ist; nach einer Änderung ist
sie gelb. Eine Position, die seither ein anderes Servo hat, zählt als offen. Die Zeile
unter der Tabelle nennt den dringendsten Schritt: Werte zurückspielen, ein Servo, das
nicht bestanden hat, eines, das blockiert, ein offenes oder ein entfallenes.

| Lauf | Linke und rechte Seite | Unterschied |
| --- | --- | --- |
| RUDER AUTO | die Ausschläge nach oben und unten, Seitenruder links und rechts, in ° | der Ausschläge |
| LIMIT RUN | die Enden, OBEN zuerst; `1084-1937us`, wo die Richtung nicht bekannt ist | der Abstände der Enden von der Impulsmitte, oben mit oben |
| AUTOMATISCHER TEST | Stellzeit, Haltestrom und höchster Strom | jedes der drei Werte |

![Eine Serie LIMIT RUN: Ein Ende blockiert](img/de/plane-sum-limit-binds.png)

Ein Wert wird bewertet: Ein Ausschlag ist rot, wenn er um mehr als die TOLERANZ seiner
[Gruppe](#ausschläge-je-gruppe) vom Sollwinkel abweicht. Es gilt die Toleranz, mit der der
Lauf lief. Für den Rest ist keine Grenze festgelegt, deshalb steht ein Unterschied ohne
Farbe da.

Die Seite eines Paars, die ein Tippen auf seine Zeile öffnet, ergänzt bei RUDER AUTO WEG
GENUTZT und ÄNDERN: den Anteil der Seite, die mehr vom Servoweg nutzt, und den
Faktor für das Servohorn oder das Ruderhorn.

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
Servo Modul ist der Wert der des Ports, und nichts wird abgezogen. Ein Modul liefert keine
Stellzeit; die Spalte zeigt `-`.

![Ein Paar der Übersicht](img/de/plane-sum-one.png)

Eine Zeile mit ihrem `>` öffnet die Seite ihrer Servos: alle Werte, den Sollwinkel und
die Toleranz, woran der Strom gemessen ist, den Grund eines Laufs, der nicht bestanden
hat, und was zu tun ist. WIEDERHOLEN lässt dieses Servo nochmal laufen, LAUF ÖFFNEN öffnet
die CSV des Laufs in [LOGS](Screens-bench-de.md#logs). Eine Wiederholung ersetzt die Zeile; die
Datei des früheren Laufs bleibt.

Ein Lauf, der nach einem Schreiben nicht besteht, lässt seine Werte im Servo. Die Zeile
behält die beiden Werte davor, `WERTE VORHER`, bis eines davon geschieht:

- ein späterer Lauf mit RUDER AUTO besteht, oder einer mit LIMIT RUN und SUCHEN+PROG, der
  ein Ende setzt. AUTOMATISCHER TEST und NUR SUCHEN setzen nichts im Servo und lassen die
  Werte in der Zeile, ebenso ein SUCHEN+PROG, das beide Enden frei findet;
- ZURÜCKSPIELEN auf der Seite KST oder HITEC bringt sie zurück;
- ein späterer Lauf der Position liest genau die alten Werte im Servo.

Ein Servo, das an eine andere Position des Modells kommt, nimmt seine Werte mit. Eines,
das du für eine Serie vom Modell nimmst und später wieder zuordnest, kommt ohne sie zurück:
ZURÜCKSPIELEN auf seiner Seite hat sie, für die letzten 8 fehlgeschlagenen Läufe. Eine Zeile
mit solchen Werten zeigt unter ihrem Namen in Gelb `ZURÜCKSPIELEN`, ein Paar mit der Seite.

Das Panel führt einen [Eintrag für das Servo](Servo-de.md#die-werte-vor-einem-fehlgeschlagenen-lauf)
mit der Kennung, die das Servo im fehlgeschlagenen Lauf hatte. Wird der Eintrag geschlossen, erfährt
es die Zeile, auch nach einem Neustart und mit anderen fehlgeschlagenen Läufen dazwischen. Gibt es
keinen Eintrag mehr, oder kamen die Werte von Hand oder aus einer Datei zurück, erfährt sie es mit
dem nächsten Lauf der Position.

ÜBERSICHT unter SERIE zeigt die letzte Serie wieder, und [LOGS](Screens-bench-de.md#logs) unter
MODELLE jede. Dort ist sie nur zum Lesen und sagt, wenn es eine spätere Serie gibt. Sie
entsteht aus der Datei der Serie: Ein seither geändertes Modell zeigt seine Serie, wie sie
war, mit `MODELL SEITHER GEÄNDERT`, und blass die Zeilen, die veraltet sind.

![Die Liste am Ende](img/de/plane-batch-end.png)

LISTE nennt jede Position mit ihrem Ergebnis und ihren Ausschlägen, ihren
Enden oder ihrem Grund. WIEDERHOLEN lässt ein Servo nochmal laufen. Solange
Positionen offen sind, zählt die Seite sie in Gelb: LAUF ist für eine davon,
FORTSETZEN für die nächste.

Hat die Karte ein Ergebnis nicht angenommen, fragt das Verlassen der Serie: NEU
SPEICHERN, TROTZDEM VERLASSEN oder BLEIBEN. Nach TROTZDEM VERLASSEN bleibt das
Ergebnis mit dem Modell im Panel, und SPEICHERN in der Zeichnung schreibt beide
Dateien. Ein Neustart verliert es. Liegt auf der Karte ein anderes Modell dieses
Namens, wird vor 2s HALTEN: ÜBERSCHREIBEN nichts geschrieben.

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
  überschrieben: ABBRECHEN, NEU LESEN oder 2s Halten auf ÜBERSCHREIBEN. Scheitert
  NEU LESEN, bleiben das Modell und seine Änderungen.

## Die Dateien

Die Einrichtung ist `Planes/<Modell>/plane.csv`, höchstens 4.096 Bytes, mit einer
Prüfsumme in der letzten Zeile. Das Speichern schreibt die ganze Datei neu:
Kommentare, die jemand von Hand eingefügt hat, gehen verloren. Das Speichern
schreibt `plane.new` daneben, entfernt `plane.csv` und benennt die neue Datei
um. Verliert die Karte zwischen den letzten beiden Schritten den Strom, liegt
das Modell in `plane.new`, und das Panel liest es von dort.

Ein Stromausfall oder eine gezogene Karte während UMBENENNEN oder MODELL LÖSCHEN
lässt das Modell, wie es war, oder den neuen Zustand:

- MODELL LÖSCHEN schreibt zuerst eine leere `plane.del` in den Ordner, dann entfernt
  es `plane.csv`. Bis diese Datei weg ist, ist das Modell ganz, danach gibt es dort
  keins mehr. Als Nächstes gehen die Serien, je 16 auf einmal, zuletzt `plane.del` und
  der Ordner. Nach einem Stromausfall dazwischen nimmt die nächste Liste den Rest
  weg. Ein leerer Ordner kann bleiben: Die Liste zeigt ihn nicht, und ein neues Modell
  oder UMBENENNEN kann seinen Namen nehmen.
- Ein Modell, das du aus einer Sicherung in seinen Ordner zurückkopierst, ist sicher:
  Mit `plane.csv` daneben bedeutet `plane.del` nichts. Kopiere `plane.csv` zuerst:
  Neben einer `plane.del` ohne sie sind Serien der Rest eines gelöschten Modells, und
  eine Liste entfernt sie.
- UMBENENNEN gibt dem Ordner seinen neuen Namen. Solange liegt `plane.ren` mit beiden
  Namen darin. Ein Stromausfall in diesem Moment kann einen Ordner unter beiden Namen
  hinterlassen, der alte vielleicht kurz, etwa `DISCUS~1`. Beide führen zu denselben
  Dateien. Die Liste zeigt dann nur den neuen Namen, und UMBENENNEN und MODELL
  LÖSCHEN werden abgelehnt. Ließ der Stromausfall einen Namen übrig, nimmt die Liste
  `plane.ren` heraus: Das Umbenennen ist fertig oder fand nicht statt.
- FILES und die WLAN-Seite des Panels lehnen LÖSCHEN, UMBENENNEN und VERSCHIEBEN eines solchen Ordners
  und der Dateien darin ab, solange beide Namen auf der Karte sind: Eine unter dem einen Namen
  gelöschte Datei fehlt auch unter dem anderen, und mit einem geänderten Namen wären es zwei Modelle
  mit denselben Dateien. Ist ein Name übrig, nehmen sie `plane.ren` heraus und tun, was verlangt ist,
  auch in einem Ordner ohne `plane.csv`.

Bei zwei Namen für einen Ordner entferne nicht einen davon: Damit sind die Dateien
von beiden weg. Kopiere den Ordner zuerst auf einen Computer, bevor du eine
Reparatur der Karte annimmst, die der Computer anbietet: Sie kann einen der beiden
Namen leeren. Lösche dann dort beide Namen auf der Karte. Geht der zweite nicht weg,
lass zuerst die Karte prüfen und lösche ihn danach. Lass den Computer die Karte auf
Fehler prüfen, lösche `plane.ren` in der Kopie und kopiere den Ordner unter nur einem
Namen zurück. Kopierst du beide Namen mit `plane.ren` darin zurück, sind es zwei
Ordner, die das Panel ablehnt wie zuvor.

Eine Reparatur ohne diese Kopie kann das Modell unter dem kurzen Namen allein lassen.
Die Liste zählt diesen Ordner zu denen, die kein Modell sein können: Gib ihm in FILES
einen Namen, und das Modell steht wieder in der Liste. Der andere Name führt dann
vielleicht zu keinem eigenen Ordner. UMBENENNEN, ein neues Modell und MODELL LÖSCHEN
werden für ihn abgelehnt: „DER ORDNER DIESES NAMENS IST BESCHÄDIGT“. Entferne diesen
Namen an einem Computer.

Eine Datei eines gelöschten Modells, die nicht weggeht, etwa weil sie
schreibgeschützt ist, meldet das Band. Das Modell ist trotzdem gelöscht, und FILES
zeigt die Datei in seinem Ordner.

Nach jedem Servo sind die Ergebnisse auf der Karte: `plane.csv` hält die Nummer
der Serie und das Ergebnis jeder Position, `batch_NNN.csv` daneben eine Zeile je
Servo mit den Zielen, den Ausschlägen, den Enden, den Strömen, dem Servo, wie
der Lauf es hinterließ, und dem Namen der Datei des Laufs. Höchstens 8.192
Bytes, mit einer Prüfsumme. Der nächste GO wartet, bis das letzte Ergebnis auf
der Karte ist. Ein Stromausfall kostet höchstens den laufenden Lauf. Neben den
Läufen einer Serie, ZUR MITTE eingeschlossen, schreibt der Prüfstand keine
Auto-Aufzeichnung ([Servo](Servo-de.md#gelabelte-servos-ablage)).

`batch_NNN.csv` hat Format 5; das Panel liest auch Format 1 bis 4. Eine Zeile von Format 4 endet
nach `angles`, eine von Format 3 nach `neutral_was_dus`, eine von Format 2 nach `restore_2`; eine von Format 1 hat keine
Stellzeit, keinen Haltestrom und keinen Strom neben den Enden. Die Zeile `plane` hält
Art, Verdrahtung und Anzahlen des Modells, `plane,glider bench 2 2 1 0 1 1 0 0 0 0 4`.
Nach `run` hat eine Zeile von Format 5:

| Spalte | Wert |
| --- | --- |
| `line_deg` | die Scharnierlinie zur Achse des Moduls, °; leer bei einem Winkel um die Achse, `unknown` bei einer Zeile aus Format 1 |
| `travel_ms`, `hold_ma` | AUTOMATISCHER TEST: Stellzeit und Haltestrom |
| `free_1000us_ma`, `free_2000us_ma` | der Strom neben jedem Ende, das Ruder frei |
| `way_1000us` | was 1000us ergibt, `up` oder `down`; am Seitenruder ist `up` links; leer, wenn nicht bekannt |
| `current_of` | `rail` für alle Servos, `port` für den Port eines Servo Moduls |
| `supply_v` | die Versorgungsspannung des Laufs |
| `restore_1`, `restore_2` | die beiden Werte vor einem Lauf, der schrieb und nicht bestand; leer, wenn nichts zurückzuspielen ist |
| `left_1000us_pct`, `left_2000us_pct` | LIMIT RUN: der Anteil am Weg, %, eines Endes, das ein Mensch nicht schreiben ließ; leer für keines |
| `center` | die von Hand eingestellte Mitte: `straight` wie sie war, `set` mit einer neu geschriebenen; leer, solange niemand gesagt hat, dass das Ruder gerade steht |
| `neutral_was_dus` | NEUTRAL des Servos vor der ersten neuen Mitte, 0.1us; leer für keine |
| `angles` | LIMIT RUN, AUTOMATISCHER TEST: das Wort none für einen Lauf, dessen Winkelquelle eingeschaltet war und beim Start nicht antwortete; sonst leer |
| `used_1000us_pct`, `used_2000us_pct` | RUDER AUTO: der Anteil am ganzen Servoweg, den jeder Winkel nutzt, 1 bis 999%; leer für keinen |
| `arm_x`, `horn_x` | RUDER AUTO: der Faktor für das Servohorn oder statt dessen für das Ruderhorn, mit dem der Weg passt, 0.1 bis 9.9; leer für keinen Rat |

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
