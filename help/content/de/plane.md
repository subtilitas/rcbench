---
screen: PLANE
title: Modelle
order: 24
---

# Modelle

SERVO > MODELL stellt alle Servos eines Modells ein. Es merkt sich, welches Servo an welchem Ruder sitzt, lässt die Servos eins nach dem anderen laufen, schreibt ihnen die Endpunkte und zeigt am Ende die linke gegen die rechte Seite. Ein Modell hat bis zu 16 Servos.

Für die Ausschläge brauchst du das Winkelmodul, ein kleines Display mit Funk, das auf dem Ruder liegt und misst, wie weit es sich dreht.

## 1. Das Modell anlegen

![Die Modelle auf der Karte](view:plane)

NEUES MODELL fragt, was es ist, dann nach Namen und Rudern. Für Servos auf dem Tisch gibt es SERVOS OHNE MODELL.

![Die Fragen eines neuen Modells](view:plane-new)

SERVOS STECKEN AN ist der Prüfstand oder ein [Servo Modul](servo_node.md). ANLEGEN schreibt das Modell auf die Karte.

BEARBEITEN auf der Zeichnung öffnet diese Fragen noch einmal. UMBENENNEN gibt dem Modell dort einen anderen Namen; seine Serien bleiben bei ihm. MODELL LÖSCHEN nimmt das Modell und seine Serien nach 2s Halten von der Karte; die Läufe der Servos bleiben. Beides geht nur, wenn alle Ausgänge aus sind. Meldet das Panel, dass sich zwei Ordner die Dateien teilen, hat ein Stromausfall ein UMBENENNEN unterbrochen: Kopiere den Ordner auf einen Computer, bevor du eine Reparatur der Karte annimmst, und lösche dann beide Namen auf der Karte. Geht der zweite nicht weg, lass zuerst die Karte prüfen und lösche ihn danach. Kopiere den Ordner unter einem Namen zurück, `plane.csv` zuerst.

## 2. Jedem Ruder sein Servo geben

![Ein Segler mit seinen Servos](view:plane-edit)

Tippe auf einen Punkt der Zeichnung und nenne sein Servo: SCANNEN liest das Etikett, AUSWÄHLEN zeigt die Servos, die die Karte kennt, und gibt einem Servo ohne Etikett eine NEUE ID, EINGEBEN öffnet die Tastatur. PORT sagt, wo es steckt: `J1-2` am rbmod-Carrier, `S4` an einem Servo Modul. An einem Board mit wählbaren Pins ist `P2` der PROG-PORT 2; seinen GPIO zeigt [OUTPUTS](outputs.md). Gibt es mehr Servos als Ports, lass die übrigen ohne.

| Punkt | Bedeutung |
| --- | --- |
| `+`, grauer Ring | kein Servo |
| `--`, blauer Ring | ein Servo, kein Port |
| `J1-2`, `S4` oder `P2`, blau gefüllt | ein Servo und sein Port |
| grün mit Haken, gelb mit Dreieck, rot mit Kreuz | bestanden oder frei, blockiert, nicht bestanden |

## 3. Die Ausschläge einstellen

![Die Ausschläge jeder Gruppe](view:plane-edit-angles)

AUSSCHLAG legt fest, wie weit sich die Ruder drehen. Beide Seiten haben dieselben Werte. TOLERANZ ist, wie weit ein Ruder daneben liegen darf und trotzdem besteht, RESERVE und LÄNGE sind die der [AUTO-Endpoints](servo-rudder.md). SPEICHERN schreibt das Modell auf die Karte.

## 4. Den Lauf wählen

![Die Wahl des Laufs](view:plane-batch-runs)
![LIMIT RUN gewählt, mit NUR SUCHEN](view:plane-batch-runs-limit)

SERIE ist ein Lauf für jedes Servo.

| Lauf | Was er tut |
| --- | --- |
| RUDER AUTO | stellt die Endpunkte, bis jedes Ruder seinen Ausschlag erreicht; braucht das Winkelmodul |
| LIMIT RUN, NUR SUCHEN | sucht, ob eine Anlenkung gegen einen Anschlag drückt, und ändert nichts; für jedes Servo, mit oder ohne Programmierung |
| LIMIT RUN, SUCHEN+PROG | schreibt Endpunkte kurz vor den Anschlägen |
| AUTOMATISCHER TEST | misst Stellzeit und Strom |

RUDER AUTO und SUCHEN+PROG schreiben die Endpunkte in das Servo. Lass die Pulse auf STANDARD, aber nimm NARROW 760 für ein Heckservo mit der Mitte bei 760us, das STANDARD in seinen Anschlag fährt, und WIDE für ein Hitec-Servo und einen Lauf, der schreibt.

## 5. Alle Servos zur Mitte

![Alle Servos zur Mitte](view:plane-batch-center)

Lass das Winkelmodul noch weg. Einmal 2s Halten bringt die Servos eins nach dem anderen zur Mitte, jedes mit seiner vollen Geschwindigkeit: Der Prüfstand kann nicht wissen, wo ein Servo steht. Halte Hände und Werkzeug weg. Prüfe die Anlenkungen: Der Ausschlag zählt von hier. Nimm eine Anlenkung vorher ab, wenn sie in der Mitte des Servos gegen einen Anschlag drücken würde. SPANNUNG nennt, was das Halten einschaltet. Ein Tipp auf einen Punkt lässt dieses Servo aus.

## 6. Servo für Servo

![Bereit für GO](view:plane-batch-ready)

Die Karte nennt das Ruder. Bei RUDER AUTO klemmst du das Winkelmodul flach darauf, eine Kante parallel zum Scharnier. Eine rote Zeile sagt, was fehlt; tippe darauf für den Grund ([Die Zeichen von BEREIT](servo.md#die-zeichen-von-bereit)). WINKEL zählt ab der Stellung, die das Modul beim Öffnen der Seite hatte, nicht ab der Waagerechten. `WIRD EINGESTELLT` am Messgerät endet von selbst, höchstens 3s. Halte GO 2s, dann Hände weg.

![Wohin hat es sich bewegt](view:plane-batch-way)

Beim ersten RUDER AUTO eines Ruders sagst du, wohin es gegangen ist, von hinten gesehen. STOP schaltet jeden Ausgang sofort aus. Ein Lauf, der schreibt und dann nicht besteht, lässt andere Werte im Servo: ZURÜCKSPIELEN unter SERVO > KST oder SERVO > HITEC bringt die alten zurück.

Bei einem Servo Modul, das mit diesem Panel gekoppelt ist und APP MODE ein hat, hältst du nur hier; sieh vorher nach dem Modell. Ohne Portschalter am Modul bekommt jedes eingesteckte Servo die Spannung. STOP am Modul beendet den Lauf und setzt auch hier STOP. Mit APP MODE aus oder älterer Firmware hältst du auch am Modul 2s: einmal PANEL ANNEHMEN, ARM FÜR EINEN LAUF nach jedem Halten hier.

![NUR SUCHEN: Beide Enden dieses Servos blockieren](view:plane-batch-search-binds)

![Das nächste Servo einstecken](view:plane-batch-plug)

Sind noch Servos ohne Port übrig, sagt die Karte, welches du einstecken sollst. Tippe auf EINGESTECKT, nimm das Winkelmodul ab und halte 2s für die Mitte des neuen. Bei RUDER AUTO kommen die Seitenruder zuletzt, das Modell liegt dann auf der Seite.

## 7. Die Übersicht

![Die Übersicht einer Serie](view:plane-sum-rauto-fail)

ÜBERSICHT stellt die linke gegen die rechte Seite. Ein Winkel in Rot liegt um mehr als die TOLERANZ daneben; sonst wird nichts bewertet. Tippe auf eine Zeile für ihre Werte und den Grund, WIEDERHOLEN lässt dort das Servo nochmal laufen. ZURÜCKSPIELEN unter einem Namen heißt, dass ein nicht bestandener Lauf seine Werte im Servo gelassen hat, OHNE WINKEL, dass die Winkelquelle beim Start von LIMIT RUN oder AUTOMATISCHEM TEST nicht antwortete.

Die Übersicht sagt, was die Serie geprüft hat. Sie sagt nicht, dass das Modell fliegen darf.

## Später

Nach jedem Servo liegt alles auf der Karte. SERIE FORTSETZEN macht mit einer abgebrochenen weiter, [LOGS](logs.md) zeigt jede Serie unter MODELLE. Am Computer zeigt der Log-Viewer dieselbe Übersicht im Browser: Öffne dort die SD-Karte mit ORDNER ÖFFNEN.

## Ungespeicherte Änderungen

![Die Frage bei ungespeicherten Änderungen](view:plane-edit-leave)

Bis zum Speichern sind Änderungen nur im Panel, und ein Neustart verliert sie. Das Home-Feld fragt: BLEIBEN, VERWERFEN oder SPEICHERN. Eine Datei, die seit dem Lesen auf der Karte geändert wurde, überschreibt nur ein Halten von 2s.
