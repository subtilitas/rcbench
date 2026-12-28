# SERVO BEWEGEN in der Hitec-Programmierung

<sub>[English](HitecMove.md) · **Deutsch**</sub>

SERVO BEWEGEN fährt das Ruderhorn eines Servos der D-Serie auf die
bearbeitete Position, in der gehaltenen Sitzung, während der Prüfstand
SAFE bleibt, in der Sitzung der
[Servoprogrammierung für Hitec-Servos](HitecProgrammer-de.md). Es schreibt
nur Register 0x1E, das Ziel, ins RAM (Arbeitsspeicher) des Servos und
speichert nie: ein Wert erreicht den Speicher des Servos nur über
[n WERTE SCHREIBEN](HitecProgrammer-de.md#schreiben). Die Regel des Prüfstands für diese
Bewegung steht unter
[Ein Hitec-Servo bewegt sich bei SAFE](Safety-de.md#ein-hitec-servo-bewegt-sich-bei-safe).
Klassische Servos haben keine Zeile SERVO BEWEGEN.

Die Zeile steht unter DREHRICHTUNG auf WEG. Ein Tippen auf AUS öffnet die
Seite SERVO BEWEGEN: die Risiken, die Blockierschwelle der Stromgrenze der
Sitzung und die beiden Warnungen von ÄNDERUNG PRÜFEN, die das Halten
bestätigt. **2s HALTEN: BEWEGEN** schaltet es ein; ein Loslassen vor 2s
zeigt `Halte 2s, um das Servo zu bewegen.` im Alarmband und startet
nichts.

![Die Seite SERVO BEWEGEN](img/de/servo-hitec-move.png)

Es wird abgelehnt, und nichts wird gesendet:

| Bedingung | Zeile |
| --- | --- |
| Kein PD mini antwortet der HITEC-Seite mit eingeschaltetem Ausgang und einem Messwert. Das gilt auch für den rbmod-Carrier: seine festen 5V haben keinen Strommesswert, und das PD mini versorgt dort nicht die Ports | `SERVO BEWEGEN braucht einen PD mini am Servo, eingeschaltet: Tippe auf VERLASSEN, prüfe SUPPLY, dann VERBINDEN.` |
| DREHRICHTUNG ist im Servo oder im Entwurf nicht CW (im Uhrzeigersinn) | `Schreibe zuerst DREHRICHTUNG CW. SERVO BEWEGEN ist nur mit CW gemessen.` |
| ENDE LINKS, NEUTRAL und ENDE RECHTS sind nicht aufsteigend gespeichert | `SERVO BEWEGEN braucht die D-Serie, Enden in Reihenfolge: Schreibe ENDE LINKS < NEUTRAL < ENDE RECHTS.` |
| Ein ALLES AUSLESEN steht aus, ein Vermerk eines Schreibvorgangs steht, eine Anfrage an die Karte oder ein Lauf ist unterwegs, ein STOP ist gesetzt, der Port ist gestoppt | die Zeile des Grundes, wie beim Schreiben |

![Die Ablehnung ohne PD mini](img/de/servo-hitec-move-nopd.png)

Solange es an ist:

1. Der Start liest Register 0x0C, die Position, 0x1E, 0x50, 0x52 und
   0x56 sowie Richtung und Positionen 0x5E, 0xB0, 0xB2 und 0xC2. Eine
   Richtung oder Position, die nicht der des Auslesens entspricht, etwa
   von einem seither getauschten Servo, beendet es, ohne dass sich etwas
   bewegt hat, und verlangt ALLES AUSLESEN: `Drehrichtung oder Endpunkte
   des Servos weichen vom letzten Auslesen ab. Tippe auf ALLES AUSLESEN.` Eine Position mehr als 50
   Zählwerte außerhalb der Reichweite
   beendet es, ohne dass sich etwas bewegt hat:
   `Das Servo steht bei 2555, außerhalb: VERLASSEN, auf LIVE zentrieren, dann erneut VERBINDEN.`
2. Jeder Durchlauf schreibt 0x1E, wartet 20ms und liest 0x0C. Die
   kommandierte Position ist der Wert der verfolgten Zeile im Entwurf, zu
   Beginn NEUTRAL. Sie ändert sich je Durchlauf höchstens um 150
   Zählwerte (2.0°) und bleibt in der Reichweite: den Positionen der Ziele
   0 und 6000 über die gespeicherten Endlagen, 2606 bis 13743 bei einem
   D485HW im Werkszustand. Im Host-Modell dauert ein Durchlauf 106ms bei
   einem Frame von 16ms und 132ms bei einem von 33ms.
3. NEUTRAL, ENDE LINKS und ENDE RECHTS zeigen Tasten `-` und `+` mit
   56 x 48px um den Wert. Eine Taste ändert beim Drücken um 8 Zählwerte
   (0.11°), wiederholt nach 0.45s mit 8Hz und ab 2.25s mit 30Hz und macht
   ihre Zeile zur verfolgten; deren Name steht in der Akzentfarbe. Ein
   Tippen auf den Wert öffnet das Tastenfeld. Das Halten ist die
   Zustimmung, die ÄNDERUNG PRÜFEN verlangt: diese Änderungen öffnen keine
   Seite. Die Reihenfolge ENDE LINKS unter NEUTRAL unter ENDE RECHTS
   bleibt eine harte Regel. Die anderen Zeilen nehmen keine Änderung an.
4. Die Hinweise zeigen den Port mit seinem GPIO (General-Purpose
   Input/Output),
   `POSITION 3344 (-65.1°)` mit dem AS5600-Winkel, wo SERVO einen zeigt,
   und dem Strom des PD mini, die Reichweite, wo der verfolgte Wert
   außerhalb liegt, und bei einer Endlage
   `ENDE LINKS: Das Ruderhorn steht, wo 850us es hinstellt. Bei 1000us hält es bei 77% dieser Seite.`
   Der Port und die Positionszeile stehen auf der ersten Seite der
   Hinweise; der Rest blättert mit `1/2` rechts in der letzten
   Hinweiszeile und einem Tipp auf die Hinweise. Die unterste Zeile zeigt, solange die Schleife läuft, nur
   eine Warnung oder eine Gefahrenmeldung.

![SERVO BEWEGEN an, ENDE LINKS verfolgt](img/de/servo-hitec-move-on.png)
![ENDE LINKS außerhalb der Reichweite](img/de/servo-hitec-move-reach.png)

Ein Durchlauf wird beurteilt wie unter
[Sicherheit](Safety-de.md#ein-hitec-servo-bewegt-sich-bei-safe)
beschrieben. Eine Blockierung fährt das Ruderhorn auf die letzte freie
Position, 75 Zählwerte (1.0°) zur Neutralstellung hin, und beendet die
Schleife wie AUS. Eine Blockierung ist kein Fehler: die Versorgung bleibt
an.

| Blockierung | Zeile |
| --- | --- |
| Die Position hängt bei einem Kommando, das steht oder nach außen geht, 2 Durchläufe hintereinander mehr als 150 Zählwerte nach | `Servo bei 6000 blockiert, zurück auf 6167. Drücke STOP, bevor du das Ruderhorn anfasst.` |
| Der Strom des PD mini bleibt 400ms lang bei 80% der Stromgrenze der Sitzung oder darüber, 800mA bei den voreingestellten 1000mA | `0.4s lang 800mA oder mehr, zurück auf 6167. Drücke STOP, bevor du das Ruderhorn anfasst.` |
| Der AS5600-Winkel bewegt sich um weniger als die Hälfte einer kommandierten Änderung von 3° oder mehr | `Der AS5600-Winkel folgt nicht, zurück auf 6167. Drücke STOP, bevor du das Ruderhorn anfasst.` |

![Ein Ruderhorn an einem Anschlag](img/de/servo-hitec-move-blocked.png)

Das Ende, nach einem Druck auf EIN, einem Reiterwechsel, dem
Home-Feld, einem Bildschirmwechsel, einem ABBRECHEN oder einer Blockierung:
der laufende Durchlauf endet, 0x1E = 3000, das Servo startet neu
(0x46 = 1) mit 1000ms, die 21 Register und 0x1E, 0x50, 0x52 und 0x56
werden gelesen. Der Satz der Schleife, 0x1E, 0x50, 0x52, 0x54, 0x56,
0xB0, 0xB2 und 0xC2, und jedes Register, das ein Schreiben sendet,
zusammen 16, werden mit dem Start verglichen. Die Zeile zeigt währenddessen
WARTEN; das Ende dauert im Host-Modell 2.6s bei einem Frame von 16ms.
Gleich meldet
`SERVO BEWEGEN steht auf AUS. Die gespeicherten Werte sind unverändert zurückgelesen.`
Eine Abweichung meldet
`Servowerte haben sich bei SERVO BEWEGEN geändert. Tippe auf ALLES AUSLESEN.`,
schließt die Schreibfreigabe und lehnt ein Schreiben bis
ALLES AUSLESEN ab. Das Home-Feld verlässt die Programmierung erst nach
dem Ende: tippe es erneut.

Ein hartes Ende hat keine Endfolge. Es schließt die Schreibfreigabe, und
SERVO zeigt
`Nach SERVO BEWEGEN sind die Servowerte nicht bekannt. Tippe vor dem Schreiben auf ALLES AUSLESEN.`
bis ALLES AUSLESEN. Jedes harte Ende außer einem ABBRECHEN während des
Endes ist ein Fehler: alle Ausgänge gehen aus, die Versorgung des Servos
und mit ihr sein RAM eingeschlossen ([Sicherheit, Fehler](Safety-de.md#fehler)).

| Ereignis | Zeile |
| --- | --- |
| STOP, gedrückt oder vom Prüfstand selbst | `Gestoppt. Der Pin ist frei. Drücke STOP, dann halte ihn 2s.` |
| Ein Schalten auf SAFE am Prüfstand | `Gestoppt. Der Pin ist frei. Tippe auf LÖSEN zum Fortsetzen oder auf VERLASSEN.` |
| Die Verbindung verstummt | wie bei einer verlorenen Verbindung ([STOP, SAFE und eine verlorene Verbindung](HitecProgrammer-de.md#stop-safe-und-eine-verlorene-verbindung)) |
| Der Ausgang des PD mini liest aus oder liefert keinen Messwert | `Die Servoversorgung ging aus, SERVO BEWEGEN ist beendet: Schalte sie ein, dann VERBINDEN.` |
| Ein AS5600-Messwert vom Start fehlt | `Der AS5600 schweigt, SERVO BEWEGEN ist beendet: Prüfe seine Kabel und SENSORS.` |
| Ein Positionslesen scheitert in 3 Versuchen | `Das Servo antwortete bei 0x0C nicht: Prüfe den Stecker, dann ALLES AUSLESEN.` |
| ABBRECHEN während des Endes | `ABBRECHEN beendete diesen Schritt: Tippe zum Fortsetzen auf ALLES AUSLESEN.`, kein Fehler |

## ANSCHLAG SUCHEN

ANSCHLAG SUCHEN sucht den mechanischen Anschlag einer Seite und setzt
ENDE LINKS oder ENDE RECHTS im Entwurf. Es schreibt nichts ins Servo.

Solange die Schleife von SERVO BEWEGEN läuft, steht die Zeile ANSCHLAG
SUCHEN auf WEG an der Stelle von DREHRICHTUNG: DREHRICHTUNG ist während der
ganzen Schleife CW, denn sonst lehnt SERVO BEWEGEN ab. Die Zeile hat zwei
Tasten von 126 x 48px, ENDE LINKS und ENDE RECHTS.

1. Ein Tippen auf eine Taste startet die Suche nach dem laufenden
   Durchlauf. Die Taste wird in der Warnfarbe gezeichnet. Die andere
   Taste, die Tasten `-` und `+` und die Zifferntastatur nehmen bis zum
   Ende der Suche kein Tippen an.
2. Das Ruderhorn fährt mit 150 Zählwerten je Durchlauf auf NEUTRAL.
3. Ab NEUTRAL geht das Kommando alle 2 Durchläufe 37 Zählwerte (0.5°)
   nach außen, bis zum Rand der Reichweite: 2606 oder 13743 bei einem
   D485HW im Werkszustand. Jeder Durchlauf wird beurteilt wie ein
   Durchlauf von SERVO BEWEGEN. Von NEUTRAL bis zum linken Rand eines
   D485HW im Werkszustand sind das 151 Schritte, 32s bei 106ms je
   Durchlauf.
4. Der Hinweis zeigt
   `ANSCHLAG SUCHEN Richtung ENDE LINKS: 37 Zählwerte alle 2 Durchläufe ab NEUTRAL, höchstens 40s. Tippe erneut zum Anhalten.`

![ANSCHLAG SUCHEN links bei der Suche](img/de/servo-hitec-move-find.png)

Die Suche endet auf eine dieser Arten. Danach laufen die Durchläufe von
SERVO BEWEGEN weiter zur verfolgten Zeile.

| Ende | Entwurf | Zeile |
| --- | --- | --- |
| Eine Blockierung jenseits von NEUTRAL | ENDE LINKS oder ENDE RECHTS = die letzte freie Position, 75 Zählwerte (1.0°) zu NEUTRAL hin, mit `*`; diese Zeile wird verfolgt | `Anschlag bei 4840. ENDE LINKS in den Änderungen auf 4915 gesetzt.` |
| Eine Blockierung, deren Endlage nicht außerhalb von NEUTRAL läge | unverändert | `Anschlag bei 8152, zu nah an NEUTRAL, nichts geändert: Prüfe Ruderhorn und Gestänge.` |
| Der Rand der Reichweite ohne Blockierung | unverändert | `Kein Anschlag bis 2606 gefunden.` |
| 40s nach dem Tippen, der Weg zu NEUTRAL eingeschlossen | unverändert | `In 40s kein Anschlag gefunden. Die Suche endete bei 3100.` |
| Ein zweites Tippen auf die Taste | unverändert | `ANSCHLAG SUCHEN beendet. Die Änderungen sind unverändert.` |

![Ein Anschlag links gefunden](img/de/servo-hitec-move-found.png)

Die gefundene Endlage nimmt die Endlagen-Regel von ÄNDERUNG PRÜFEN wie ein
Bearbeiten mit `-` und `+`: das Halten von SERVO BEWEGEN hat sie
bestätigt. n WERTE SCHREIBEN schreibt sie nach AUS.

Eine Blockierung auf dem Weg zu NEUTRAL ist eine Blockierung von SERVO
BEWEGEN: das Ruderhorn fährt zurück, und die Schleife endet. Ein Druck
auf EIN, ein Reiterwechsel, das Home-Feld, ein
Bildschirmwechsel und ein ABBRECHEN beenden die Suche mit dem Ende der
Schleife. STOP, ein Schalten auf SAFE am Prüfstand, die Versorgung aus und
die anderen harten Enden bleiben harte Enden. Eine Blockierung der Suche
ist kein Fehler: die Versorgung bleibt an.

Ein Stopp wirkt beim Aufsetzen. Ein Finger, der auf EIN aufsetzt, beendet
die Schleife, und einer auf der Taste, deren Seite sucht, die Suche, bevor
er abhebt. Ein Finger, der vom Bedienelement rutscht, und ein Touch-Signal,
das unter dem Druck abreißt, haben bereits gestoppt; das Abheben startet
nichts wieder. Ein Stopp zählt, was auch immer andere Finger halten: Hält
ein Finger einen Druck im Overlay, eine Taste `-` oder `+` oder einen
Reiter, stoppt ein weiterer Finger auf einem der beiden Bedienelemente
beim Aufsetzen, und ein Finger, der auf einer der beiden Zeilen liegt,
verliert mit diesem Stopp sein Tippen.

## Bekannte Grenzen

- Die Strombeurteilung liest den Strom des PD mini, der etwa 0.3s
  nachläuft ([Servo](Servo-de.md)); die Fenster des INA3221 werden nicht
  verwendet.
- Die Zahlen der Schleife sind am Prüfstand nicht gemessen. Jede mit dem
  Prüfstandsschritt des Hitec-Plans, der sie misst:

| Zahl | Wert | Prüfstandsschritt |
| --- | --- | --- |
| Ziele 400, 3000, 5600 auf den gespeicherten Endlagen; die Linie darüber hinaus, die Reichweite 2606 bis 13743 | `HITEC_LIVE_D_T_MID` 3000, `HITEC_LIVE_D_T_HALF` 2600 | L0.1 |
| ein Neustart verwirft das Ziel im RAM und liest 0x1E = 3000 | der Neustart des Endes | L0.2 |
| die Dauer eines Durchlaufs am Prüfstand | 106ms bis 132ms im Host-Modell | L0.3 |
| die Beurteilung von Nachlauf, Strom und AS5600 an einem blockierten Ruderhorn | `HITEC_LIVE_LAG_FREE` 50, `HITEC_LIVE_LAG_BIND` 150, `HITEC_LIVE_LAG_PASSES` 2, `HITEC_LIVE_BACK` 75 Zählwerte; `HITEC_LIVE_STALL_PCT` 80%, `HITEC_LIVE_STALL_MS` 400ms; `HITEC_LIVE_ENC_MIN_CDEG` 3° | L0.4 |
| die Versorgung aus nach STOP während der Schleife | verlangt innerhalb 500ms | L0.5 |
| ob das Servo sein Ziel ohne Frames hält | | L0.6 |
| der Puls eines Ziels und mit ihm 850us, 2150us und 77% im Hinweis zur Endlage | `HITEC_LIVE_D_US_ZERO` 750us, `HITEC_LIVE_D_T_PER_US` 4 | L0.7 |
| die Abbildung eines CCW-Servos | abgelehnt | L0.8 |
| die Änderung je Durchlauf | `HITEC_LIVE_SLEW` 150 Zählwerte, gewählt | S-L3 |
| der Anschlag von ANSCHLAG SUCHEN innerhalb 0.5° eines festen Anschlags, sein Schritt und seine Grenze | `HITEC_LIVE_FIND_STEP` 37 Zählwerte, `HITEC_LIVE_FIND_PASSES` 2, `HITEC_LIVE_FIND_MS` 40000ms, gewählt | S-L6 |
