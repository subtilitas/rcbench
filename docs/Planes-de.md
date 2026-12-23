# Modelle

<sub>[English](Planes.md) · **Deutsch**</sub>

SERVO > MODELL hält die Einrichtung eines Modells: den Typ, die Zahl der Ruder,
das Servo an jedem, den Port, an dem das Servo steckt, und die Ausschläge jeder
Gruppe von Rudern. Eine Einrichtung ist eine Datei auf der SD-Karte und nach
einem Neustart wieder da. Der Bildschirm startet keinen Lauf und steuert kein
Servo.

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
| grün, rot | das Ergebnis in der Datei: bestanden, nicht bestanden |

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
