# Bildschirme

<sub>[English](Screens.md) · **Deutsch**</sub>

Bedienung, Anzeigen und Menümarkierungen auf jeder Seite.

## Das Statusband

Das Statusband ist auf allen Seiten gleich. Von rechts nach links zeigt es
STOP, "?" auf einer Seite mit [Hilfe](#die-bildschirmhilfe), die Laufzeituhr
(in ARMED oder nach einem Lauf), den Arm-Chip, einen gemeldeten FEHLER-Code
oder [HWSTOP](#hwstop), den Modus und VERBINDUNG oder KEINE VERBINDUNG.

BENCH bedeutet: Die Verbindung steht und das Panel steuert die Ausgänge
des IOmcu. In SIM antwortet kein IOmcu; das Panel berechnet eigene Modelle.
In LA läuft auf dem IOmcu das Image des [Logikanalysators](LogicAnalyser-de.md).
INJECT ersetzt den Modus, solange ein Touch-Injector an der I2C-Adresse
0x14 (Inter-Integrated Circuit) antwortet. Das Panel sucht einmal beim
Start nach einem Injector.

Der Arm-Chip nennt die Ausgänge, die beim Wechsel auf ARMED aktiv werden:

| Chip | Angesteuerte Ausgänge |
| --- | --- |
| SAFE | keine |
| SAFE PROG 2 (bernsteinfarben) | der Programmierport, den eine KST-, HITEC-, YGE- oder ESC-Leitungssitzung belegt, PROG-PORT 1 bis 4; `SAFE PROG`, solange eine Sitzung den Pin eines Ausgangs, einen Port des Servo Moduls oder einen Port ohne bekannte Nummer belegt. Der Pin bleibt belegt, wenn der Bildschirm der Sitzung verlassen wird, und ARM ist bis VERLASSEN oder PIN ZURÜCK auf der Seite der Sitzung gesperrt; ein von einem anderen Schreiber belegter Pin hat dort PORT FREIGEBEN oder PIN FREIGEBEN |
| SAFE MOVE (roter Rand, Blitz) | das Servo, das SERVO BEWEGEN auf der HITEC-Seite am belegten Port bewegt, während der Prüfstand SAFE ist ([SERVO BEWEGEN](HitecMove-de.md)) |
| ARMED MOTOR | die Gas-Ausgänge, durch ARM auf MOTOR & ESC oder einen Stick-Lauf unter PROGRAMMIEREN; kein Ruder und kein Programmierport |
| ARMED SERVO | die Ruder und ein pulsender PROG-PORT, aktiviert auf SERVO; kein Gas-Ausgang |
| ARMED | alle zugeordneten Ausgänge, bei einem IOmcu älter als Protokoll 4.18 |
| ARMED MOTOR + MODUL | die lokalen Ausgänge wie oben und die des Servo Moduls: sein Rahmen meldet ARMED oder den Wechsel dorthin |
| ARMED MODUL | nur die Ausgänge des Servo Moduls: ARM MODUL, der lokale Prüfstand SAFE |
| AM MODUL HALTEN (gelb) | noch keine: die Karte des Servo Moduls wartet auf ihr 2s Halten, und weder seine Schiene noch eine Bewegung ist an |
| MODUL VERLOREN | statt STOP, wenn der gesetzte STOP ein Fehler des Servo Moduls ist |
| MODUL SCHIENE EIN (roter Rand, Blitz) | der Prüfstand SAFE und die Schiene des Servo Moduls eingeschaltet |
| MODUL PORT EIN (gelb) | der Prüfstand SAFE, ein Port des Servo Moduls eingeschaltet und seine Schiene aus: am Port liegt keine Spannung an, bis die Schiene kommt |

Auf dem Chip steht ein Wort. Bei SAFE steht vorn, was an ist, in dieser
Reihenfolge: ARMED MODUL, MODUL SCHIENE EIN, SAFE MOVE, AM MODUL HALTEN,
MODUL PORT EIN, SAFE PROG, SAFE.

STOP wirkt auf jeder Seite. Ein Druck schaltet den Prüfstand auf SAFE und
bleibt gesetzt. STOP zeigt dann `GESTOPPT` über
`2s HALTEN ZUM LÖSEN` in einem hellen Rahmen (dunkel im
hellen Thema), der Arm-Chip zeigt STOP.
ARM und jedes Einschalten werden abgelehnt.

Ein Seitenwechsel, das Ende eines Hinweises, die Rückkehr der Verbindung
oder ARM löst den Stopp nicht. Halte STOP 2s, um ihn zu lösen. Das Panel
wartet dabei auf die Meldung des IOmcu, dass alles ausgeschaltet ist
([STOP: anhalten und lösen](Stop-de.md)). Der Prüfstand bleibt nach dem Lösen SAFE.

ARM steht unten auf einer Prüfstandsseite; STOP steht oben im Statusband.

Eine Berührung bleibt bis zum Abheben dem Bereich zugeordnet, in dem sie
begonnen hat. Das Statusband belegt die oberen 60px des Panels.

- Eine auf dem Band begonnene Berührung bleibt dem Band zugeordnet. Ziehst
  du den Finger nach unten in die Seite, bewegt er dort nichts. Auch das
  Abheben löst dort keine Bedienung aus.
- Eine auf der Seite begonnene Berührung, die ins Band gleitet, gilt an der
  letzten Position innerhalb der Seite als losgelassen. Ein Schieberegler
  oder das SERVO-Zifferblatt behält den Wert dieser Position. Die Bewegung
  im Band zählt nicht mit. Eine Haltegeste auf ARM oder AUSGANG EIN wird
  abgebrochen. Eine Schaltfläche, Taste, Kachel, Registerkarte oder
  Listenzeile unter der letzten Position reagiert nicht: Das Panel hat das
  Loslassen ausgelöst, nicht der Finger. Zwei Bedienelemente reagieren
  dennoch, weil sie etwas anhalten: DISARM und AUSGANG AUS. TEST BEENDEN
  in der Fußleiste von TEST wirkt schon beim Aufsetzen. Die Berührung wird nicht wieder
  aufgenommen, wenn der Finger in die Seite zurückgleitet. Hebe ihn ab und
  setze ihn erneut auf.
- Liegt ein Kontakt mehr als 120px von der zuletzt gemeldeten Position
  entfernt (x- und y-Abstand addiert), gilt er dort als losgelassen und an
  der neuen Position als aufgesetzt. Der Touch-Controller wird alle 10ms
  ausgelesen; sein Meldeintervall am Panel ist nicht gemessen. Auch dieses
  Loslassen löst nichts aus, mit denselben drei Ausnahmen und STOP. Das
  neue Aufsetzen wirkt wie eine normale Berührung. Auf einem Eintrag der
  SETUP-Liste scrollt es jedoch nur und ändert keinen Wert.
- STOP und das Home-Feld reagieren auf einen Druck, der auf ihnen beginnt.
  Ein Finger, der von der Seite auf STOP gleitet, löst keinen Stopp aus.
- Ein zweiter Finger auf STOP, dem Home-Feld oder dem Alarmband wirkt auch,
  während der erste Finger zieht. Nach einem Druck auf das Home-Feld bewegt
  der auf dem Glas gebliebene Finger auf der geöffneten Seite nichts.

STOP ist 168 x 48px groß und beginnt am rechten Ende des Bands bei x 850.
Seine Berührungsfläche reicht bis an die Ränder des Glases: 174 x 54px,
x 850 bis 1023 und y 0 bis 53. Sein Wort steht in der Schrift 16 x 28px, 2,9mm hoch.
"?" ist 40 x 44px groß und liegt 8px links von STOP, von x 802 bis 842.
Auf Seiten ohne Hilfe bleibt dieser Platz frei, damit die anderen Chips
beim Seitenwechsel ihre Position behalten. Die Chips stehen links von
"?" mit je 4px Abstand. Jeder Chip ist 44px hoch; seine Beschriftung steht
in der Schrift 10 x 20px in der Mitte des Chips, der Punkt von VERBINDUNG
und der Blitz dessen, was ein ist, mitgezählt. Die Berührungsfläche umfasst die Höhe des Bands und reicht an beiden Seiten
2px über den Chip hinaus.

Die breiteste Reihe zeigt eine Laufzeituhr von 10 Stunden, ARMED MOTOR,
einen FEHLER-Code, BENCH und VERBINDUNG auf Deutsch. Sie ist 528px breit
und beginnt bei x 270.

Das Home-Feld ist 44px hoch und beginnt bei x 8, y 8. Sein Name steht in
der Schrift 20 x 36px. Es endet auf MOTOR & ESC bei x 268, auf anderen
Seiten spätestens bei x 248. Keine Chip-Reihe überlappt das Home-Feld;
selbst bei der breitesten Reihe bleiben 2px Abstand zum Verbindungschip.

### Hilfe zu den Chips

Tippe auf einen Status-Chip, um sein Hilfefeld zu öffnen: VERBINDUNG oder
KEINE VERBINDUNG, Modus, FEHLER, HWSTOP, Arm-Chip oder Laufzeituhr. Das Feld erklärt
den aktuellen Zustand und was du tun kannst. Es beginnt 4px unter dem Band
an der linken Kante des Chips. Falls nötig, wird es nach links verschoben,
damit es mindestens 8px vom Panelrand entfernt bleibt.

Das Feld ist 640px breit und fasst 60 Zeichen pro Zeile in der Schrift
10 x 20px bei 21px Zeilenabstand. Die Felder von FEHLER und HWSTOP sind
1008px breit und fassen 97 Zeichen pro Zeile, mit einem Absatz je gesetztem Bit. Kein Feld
überlappt das Statusband oder das Alarmband; STOP bleibt sichtbar.

- Drücke auf einen Chip und hebe den Finger dort ab, um sein Hilfefeld zu
  öffnen. Gleitest du vor dem Abheben vom Chip, bleibt das Feld geschlossen.
- Der Text folgt dem aktuellen Zustand. Neue Fehler erscheinen sofort,
  gelöschte verschwinden. Verschiebt die Laufzeituhr die Chips, folgt das
  Hilfefeld seinem Chip.
- Verschwindet ein Chip, schließt sich auch sein Feld: etwa FEHLER nach dem
  Löschen aller Fehler, HWSTOP nach dem Löschen des Heartbeat-Bits oder die
  ausgeblendete Laufzeituhr.
- Ein Tipp auf einen anderen Chip wechselt zu dessen Hilfefeld. Gleitest
  du vor dem Loslassen von diesem Chip, schließt sich nur das offene Feld.
- Jeder andere Tipp schließt das Feld ohne weitere Wirkung: auf seinen
  eigenen Chip, das Band neben den Chips, das Home-Feld oder die Seite.
  Darunterliegende Kacheln, Schaltflächen und das Alarmband reagieren nicht.
- Halte den leeren Teil des Bands 1000ms für einen [Screenshot](#screenshot).
  Das Hilfefeld bleibt für die Aufnahme sichtbar und schließt sich danach.
- STOP schließt das Feld und stoppt sofort, wie bei geschlossenem Hilfefeld.
- Auch Bedienelemente zum Anhalten wirken mit demselben Druck: DISARM,
  AUSGANG AUS, PROG 5V AUS, ABBRECHEN eines Stick-Laufs und der ESC-, KST-
  und HITEC-Sitzung, TEST BEENDEN, LAUF BEENDEN, 2s HALTEN: ARM + START auf RUDER AUTO, TEST und
  LIMIT RUN während seiner Startschritte oder seines Laufs sowie auf
  HITEC EIN von SERVO BEWEGEN und die Taste von ANSCHLAG SUCHEN, deren
  Seite sucht.
  ARM und AUSGANG EIN schließen dagegen nur das Feld; die Haltegeste beginnt
  nicht.
- Ein Seitenwechsel schließt das Hilfefeld.
- Öffnet ein zweiter Finger das Hilfefeld, endet die Ziehbewegung des ersten
  Fingers auf der Seite wie an der Kante des Statusbands.

Solange die Verbindung steht und der IOmcu Verbindungsframes abgelehnt
hat, zeigt das Hilfefeld von VERBINDUNG am Ende deren Anzahl:
`Abgelehnte Verbindungsframes: 37`. Dieselbe Zeile steht auf MOTOR & ESC
unter der LIVE-Leiste ([Abgelehnte Frames](Link-de.md#abgelehnte-frames)).
Die Anzahl wird bei geöffnetem Feld aktualisiert. Bei Verbindungsverlust
verschwindet die Zeile.

Das Hilfefeld von FEHLER nennt jedes Bit, seinen Code und seine Bedeutung:

| Code | Bit | Von diesem Release gesetzt |
| --- | --- | --- |
| 01 | LINK_SILENT | der IOmcu hat 200ms keine Anfrage empfangen; bleibt bis zum nächsten ARM, bis FAILSAFE LÖSEN von ARM oder ARM + START auf SERVO, bis zum 2s-Halten von EIN einer Versorgung auf SUPPLY oder RECEIVER, bis zum Lösen von STOP oder bis zum nächsten Start des IOmcu |
| 02 | OVERCURRENT | nie |
| 04 | OVERTEMP | nie |
| 08 | STALL | nie |
| 10 | HEARTBEAT | die Sicherheitsleitung vom Panel steht, obwohl das Panel sie treibt: bei gedrücktem Not-Aus oder offener Heartbeat-Leitung; ein gesetzter STOP zeigt stattdessen STOP |
| 20 | VERSION | nie |
| 40 | STORE_OFF | der IOmcu kann bis zu seinem nächsten Start nicht in seinen Flash schreiben, oder sein letztes Speichern las sich 3-mal falsch zurück; Einstellungen laufen aus dem RAM |
| 80 | WATCHDOG | der Watchdog des IOmcu hat ihn neu gestartet, nachdem seine Hauptschleife 500ms stand; seine Ausgänge sind aus; das Alarmband zeigt `DER IOMCU HING UND STARTETE NEU. HALTE ARM ZUM WEITERMACHEN; KOMMT ES WIEDER, MELDE ES`; bleibt bis zum nächsten ARM, bis FAILSAFE LÖSEN von ARM + START oder bis zum Lösen von STOP |

Bei einem Bit, das dieses Release nicht setzt oder das dem Panel unbekannt
ist, fordert das Hilfefeld dazu auf, beide Platinen mit demselben Release
zu flashen.

![Der Kasten von FEHLER mit LINK_SILENT, HEARTBEAT und STORE_OFF](img/de/band-fault.png)

![Der Kasten von VERBINDUNG](img/de/band-link.png)

![Der Kasten von VERBINDUNG mit 37 abgelehnten Link-Frames](img/de/band-link-refused.png)

![Der Kasten von SAFE](img/de/band-safe.png)

![SAFE PROG 2 und sein Kasten](img/de/band-safe-prog.png)

![Der Kasten von ARMED MOTOR](img/de/band-armed.png)

![Der Kasten von ARMED SERVO](img/de/band-armed-servo.png)

![ARMED MOTOR + MODUL: Prüfstand und Servo Modul sind ARMED](img/de/band-node.png)

![AM MODUL HALTEN: Die Karte des Moduls wartet auf das Halten](img/de/band-node-confirm.png)

![MODUL VERLOREN: ein STOP durch einen Fehler des Servo Moduls](img/de/band-node-lost.png)

### HWSTOP

![HWSTOP an der Stelle von FEHLER und sein Kasten](img/de/band-hwstop.png)

Mit SETUP > PANEL > Hardware-STOP auf EIN zeigt das Band das Heartbeat-Bit
(10) als roten Chip HWSTOP an der Stelle von FEHLER, für einen Prüfstand mit
STOP-Taster in der Heartbeat-Leitung ([STOP-Taster am
Prüfstand](Safety-de.md#stop-taster-am-prüfstand)). Ein gedrückter Taster
und ein unterbrochenes Kabel zeigen beide HWSTOP. Die Einstellung ist
standardmäßig AUS, und mit AUS zeigt das Band FEHLER 10.

- HWSTOP nimmt den Platz von FEHLER ein, die Chipreihe wird also nicht
  breiter: HWSTOP hat 6 Zeichen, `FEHLER 7F` 9. Weitere gleichzeitig
  gesetzte Bits stehen im Kasten von HWSTOP nach dessen zwei Absätzen und
  erscheinen wieder als FEHLER-Code, sobald HWSTOP verschwindet.
- Der Chip hat das Rot des Badges eines gesetzten STOP, seine Schrift
  ist im dunklen Thema dunkel, im hellen weiß.
- Solange er steht, liest das Panel STATUS bei jeder 50ms-Abfrage statt
  alle 500ms. Er verschwindet mit dem ersten Band, das aus einem STATUS ohne
  das Bit gezeichnet wird, 80 bis etwa 180ms nachdem die Leitung schließt,
  ohne ARM.
- Solange der eigene STOP des Panels gesetzt ist, während sein Lösen
  läuft und 1000ms danach lässt das Band Bit 10 weg, als HWSTOP und als
  FEHLER 10.

### Chip RX>PWM

![Der Kasten RX>PWM](img/de/band-rxpwm.png)

Steuert der IOmcu PWM-Ausgänge aus dem Empfänger und ist der Zustand LIVE
oder HALTEN, zeigt das Band RX>PWM zwischen dem
Servo-Chip und LINK: schlicht, solange der Prüfstand SAFE ist, in Rot mit einem Blitz
in einem roten Rand, sobald die Servo-Rolle ARMED ist und die Pulse ausgehen. Sein Kasten sagt, dass die Kanäle des Empfängers die
zugeordneten Ausgänge setzen und dass RECEIVER, STOP, ein verlorener Link und
eine ausfallende Empfängerleitung die Durchleitung ausschalten. Der Chip
entfällt, wo er rechts von x 272 nicht passt. WARTEN, FAILSAFE, SILENT und AUS
zeigen keinen Chip.

### Versorgungs-Chip

![Der Versorgungs-Chip und seine Hilfe](img/de/band-supply.png)

![Zwei Ausgänge an: der von SUPPLY und die 5V der Programmierports](img/de/band-supply-two.png)

![Ein Ausgang, der nicht antwortet](img/de/band-supply-lost.png)

Solange ein Versorgungsausgang eingeschaltet ist, zeigt ihn die Leiste auf
jedem Bildschirm links vom Arm-Chip: ein Blitz und `7.4V EIN` in Rot in
einem roten Rand. Die vollen roten Flächen gehören ARMED und STOP. Ein
Ausgang, der nicht antwortet, liest `--V ?` auf gelber Fläche; neben einem anderen, der ein ist,
bleibt der Chip rot mit seinem Blitz und endet mit einem gelben `?`. Er folgt dem, was
der IOmcu meldet, nicht dem, was das Panel verlangt hat.

| Chip | Bedeutung |
| --- | --- |
| `7.4V EIN` | ein Ausgang ist ein; die Spannung ist gemessen, in Schritten von 0,1V |
| `7.4V+5V EIN` | zwei sind ein. Die `5V` der Programmierports sind die feste Spannung des Wandlers, kein Messwert |
| `--V EIN` | ein, ohne Spannungswert: die Messwerte bleiben aus, oder die Platine des Servo Moduls misst ihre Schiene nicht |
| `--V ?` | ein Ausgang antwortet nicht; er kann ein sein |

- Die Ausgänge sind der des PD mini, die 5V der Programmierports auf dem
  rbmod-Carrier und die Schiene des Servo Moduls. Der Ausgang des Modells von
  SUPPLY erscheint nur in SIM.
- Eine Lesung, die älter als ihre Grenze ist, zeigt `?`, nie aus: 1500ms beim
  PD mini und bei den 5V der Ports, und ein Servo Modul ohne Rahmen. Nach
  einer verlorenen Verbindung bleibt das `?`, bis eine Lesung den Ausgang aus
  zeigt.
- Ein Servo Modul, dessen Rahmen ausbleiben oder das seinen IOmcu verloren
  hat, zeigt `?`, wenn seine Schiene ein war, und nichts, wenn sie es nie war.
  Das Modul schaltet die Schiene 300ms nach dem letzten KEEPALIVE des Panels
  selbst aus und sofort, wenn die Verbindung endet; ohne seinen Heartbeat tut
  es sein IOmcu. Die Hilfe sagt das anstelle einer Taste.
- Schaltet eine Programmierung die Versorgung aus und wieder ein, bleibt der
  Chip stehen, höchstens 13s. Kam in der Sitzung ein STOP, ein Fehler oder ein
  AUS, verschwindet er mit der ersten Lesung, die den Ausgang aus zeigt, auch
  in der Auszeit eines VERBINDEN: Der IOmcu schaltet den Ausgang nicht wieder
  ein.
- Die Spannung ändert sich, sobald der Messwert 70mV oder mehr von der
  gezeigten abweicht.
- Die Hilfe hat eine Zeile je Ausgang: was ein ist, seine Spannung und was
  ihn ausschaltet: AUSGANG AUS oder PROG 5V AUS auf SUPPLY, SCHIENE AUS
  auf SERVO MODUL. Solange diese Taste keinen Druck annimmt, nennt die Zeile
  STOP. Das gilt für PROG 5V AUS von VERBINDEN bis zum Ende von VERLASSEN, für
  AUSGANG AUS, solange eine Sitzung den Ausgang kurz ausgeschaltet hat, und
  für einen Ausgang, der nicht antwortet.
- Reicht der Platz rechts von x 272 nicht, weicht zuerst die Laufuhr. Dann
  wird der Servo-Chip gekürzt, danach entfallen RX>PWM, der Servo-Chip und
  BENCH oder SIM. Zuletzt lässt der Chip das Wort EIN weg und dann jede
  Spannung außer der höchsten: `20.0V+`. STOP, der Arm-Chip, FEHLER oder
  HWSTOP, LINK und die höchste Spannung bleiben immer stehen.

### Servo-Chip

![Der Chip eines gescannten Servos und sein Kasten](img/de/band-servo.png)

![Der Chip während eines SERVO-Laufs und der Hinweis, der ein anderes Etikett ablehnt](img/de/band-servo-run.png)

Solange ein Servo aktiv ist, zeigt das Band seine ID in einem Chip links
der anderen: das beschriftete Servo, unter dem der nächste Lauf abgelegt
wird. Ein Scan seines Etiketts, NEUE ID, eine Wahl aus den letzten IDs oder
seine ID, getippt auf der Tastatur von SERVO-ID (Servo-de.md, Zeilen
SERVO-ETIKETT), setzt es; ein Neustart löscht es. Ohne aktives Servo gibt es keinen Chip,
und das Band ist wie ohne ihn.

- Der Chip zeigt die ganze ID, höchstens 23 Zeichen. Wo die Reihe rechts
  von x 272 (dem Ende des breitesten Home-Felds) keinen Platz hat, zeigt er
  den Bindestrich und die 5 Zeichen danach: `-0000A`. Wo auch das nicht
  passt, weicht der Chip BENCH oder SIM; VERBINDUNG unterscheidet die
  beiden weiterhin. In der breitesten Reihe überhaupt, einer Laufzeituhr ab
  10 Stunden, ARMED SERVO, FEHLER und VERBINDUNG auf Deutsch, fehlt der
  Chip.
- Solange ein Lauf aktiv ist (ein Servotest, ein Limit-Lauf, RUDER AUTO,
  die Startsequenz eines davon oder der Prüfstand ARMED auf SERVO), hat der Chip die Akzentfarbe als
  Fläche: das Servo des Laufs, fest bis zu seinem Ende.
- Sein Kasten sagt, wie das Servo gesetzt wurde (Scan, NEUE ID, Wahl oder
  getippt),
  dass ein Lauf es hält und wie es wieder geht.

Eine gescannte Zeile, vom Scanner oder vom `scan <text>` der
Debug-Konsole, bewirkt eines davon, mit ihrem Hinweis im Alarmband:

| Zeile | Ergebnis | Hinweis |
| --- | --- | --- |
| eine ID, kein Lauf aktiv | die ID ist das aktive Servo; keine Seite wechselt | `SERVO KST_X10-0000A`; mit der Antwort der Karte: sein Name, `NEU AUF DIESER KARTE` oder `KEINE KARTE: LEGE EINE EIN, UM LÄUFE ABZULEGEN` |
| die ID des aktiven Servos nach 3,0s | nichts ändert sich | `SERVO KST_X10-0000A  BEREITS AKTIV` |
| die letzte Zeile erneut innerhalb 3,0s, ohne Wechsel des Servos dazwischen | verworfen | keiner |
| eine andere ID während eines Laufs | abgelehnt; der Lauf behält sein Servo | `LAUF AKTIV: ER BLEIBT BEI KST_X10-0000A. NACH DEM LAUF SCANNEN.`, ohne Servo `LAUF AKTIV: NACH DEM LAUF SCANNEN.` |
| die eigene ID des Laufs während des Laufs | verworfen | keiner |
| eine Zeile, die nicht genau eine ID ist (Kleinbuchstaben, ein Leerzeichen, kein Bindestrich, 4 oder 6 Zeichen danach, eine Webadresse) | abgelehnt | `KEINE SERVO-ID: ` und die ersten 24 Zeichen der Zeile |
| eine Zeile über 64 Byte | abgelehnt | `KEINE SERVO-ID, DER CODE IST ZU LANG: SCANNE EIN SERVO-ETIKETT` |

Der Startbildschirm und die beiden Update-Seiten nehmen keine Zeile an. Ein
Lauf zählt vom Halten auf START oder ARM bis zu seiner letzten geschriebenen
Datei: Ein Scan während einer Startsequenz wird abgelehnt.

Die Antwort der Karte kommt vom Logger-Task, einige Frames nach dem Scan.
Der Hinweis nennt zuerst nur die ID, dann ersetzt ihn die Antwort:

| Die Karte | Hinweis | DUT NAME |
| --- | --- | --- |
| keine Karte eingebunden, beim Scan oder bei der Suche | `KEINE KARTE: LEGE EINE EIN, UM LÄUFE ABZULEGEN` | bleibt |
| kein Ordner `Servos/<id>`, oder ein Ordner ohne CSV eines Laufs | `NEU AUF DIESER KARTE` | bleibt |
| Läufe mit gleichen Namen | der Name | der Name |
| Läufe mit verschiedenen Namen, jeder Stempel ein echtes Datum | der Name des neuesten Stempels | dieser Name |
| Läufe mit verschiedenen Namen, ein Stempel aus 1980 oder zwei gleiche neueste Stempel | nur die ID | bleibt |
| Läufe ohne Wert `dut`, oder eine erste Datenzeile über 2.048 Byte | nur die ID | bleibt |
| ein Ordner, der sich nicht lesen lässt | nur die ID | bleibt |

Der Name eines Laufs ist der Wert `dut` der Zelle `info` in seiner ersten
Datenzeile. Die Suche liest den Ordner einmal und von jeder Art die höchste
Nummer (LIMIT RUN, RUDER AUTO, AUTOMATISCHER TEST, SERVO-Lauf): bis zu 4
Lesevorgänge von 2.048 Byte. Die Nummern zählen je Art, und ein
FAT-Zeitstempel (File Allocation Table) ist keine Reihenfolge: Eine Datei,
geschrieben bevor die Uhr gestellt ist, trägt 1980. Eine Art, deren Lauf
keinen Namen trägt, bleibt außen vor. Ein falscher Name ist schlechter als
keiner, daher geben verschiedene Namen ohne echte Daten keinen.

Eine Antwort wird verworfen, wenn seitdem eine andere ID gesetzt wurde oder
ein Lauf begonnen hat. Ein seit dem Scan getippter DUT NAME bleibt, und der
Hinweis nennt nur die ID. Der Logger-Task bindet eine seit dem Start
eingesteckte Karte ein, bevor er antwortet.

### Ein ARM, das der IOmcu ablehnt

Der Alarm eines abgelehnten oder aufgegebenen Schaltens entsteht aus den
Fehlerbits des IOmcu zum Zeitpunkt der Ablehnung (`ui_band_arm_refused()`):
das Heartbeat-Bit aus dem letzten Lesen der Leitung dieses Versuchs, die
anderen Bits so, wie das Band sie zeigt.

| Bits | Alarm |
| --- | --- |
| HEARTBEAT, Hardware-STOP AUS | `ARM abgelehnt: IOmcu ohne Heartbeat. Prüfe Leitung IO28-GPIO 3 oder STOP-Taster (FEHLER 10).` |
| HEARTBEAT, Hardware-STOP EIN | `ARM abgelehnt: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung, IO28 zu GPIO 3.` |
| ein anderes Bit | `Der IOmcu ging nicht auf ARMED. Tippe für den Grund im Statusband auf FEHLER.` |
| keines | `Der IOmcu ging nicht auf ARMED. Halte ARM noch einmal.` |

## Die Bildschirmhilfe

"?" im Statusband öffnet die Hilfe zur aktuellen Seite. Nummerierte Marken
kennzeichnen die Bedienelemente; ein Hilfefeld erklärt ihre Funktion.
Das Menü, MOTOR & ESC mit ESC STICK, SUPPLY, SERVO mit KST und HITEC,
RECEIVER, SERVO MODUL, OUTPUTS, SETUP, LOGS, FILES, IMU, WI-FI und UPDATES haben eine Hilfe, die anderen Seiten haben kein "?". Auch Tastenfelder, Tastaturen, offene
Listen, Boxen, Warnungen und Bestätigungsdialoge zeigen kein "?".

![Die Hilfe des Menüs auf Seite 1](img/de/help-overview.png)

| Teil | Maß |
| --- | --- |
| Hilfefeld | 480 x 488px, 8px vom linken oder rechten Rand des Panels, y 64 bis 552; die Hilfeseite bestimmt die Position |
| Freie Hälfte | die übrigen 528px des Inhalts; die Seite bleibt dort sichtbar und läuft weiter |
| Kopfzeile | der Titel der Seite und "Seite / Seiten" |
| Eintrag | seine Nummer in einer 28px-Marke, der Name des Bedienelements in der Akzentfarbe, dann seine Funktion, in der Schrift 10 x 20px, 41 Zeichen pro Zeile, höchstens 3 Zeilen, umbrochen an einem Leerzeichen; eine Zeile endet vor SD CARD, PD MINI, MOTOR & ESC, ESC STICK, LIMIT RUN, RUDER AUTO, RUDER AUTO oder PANEL UPDATE statt darin (`ui_help_row_len()`) |
| Einträge pro Seite | höchstens 5 |
| Web-Zeile | `Mehr: subtilitas.github.io/rcbench/help/de/`, auf Englisch die Adresse ohne `de/` |
| VORIGE und NÄCHSTE | 124 x 48px, 8px auseinander, im Band von x 8 bis 264, y 6 bis 54, an der Stelle des Home-Felds, auf jeder Seite dieselbe |
| SCHLIESSEN | 140 x 48px, mittig am unteren Rand des Hilfefelds, y 496 bis 544 |
| Marken | eine 28px-Marke mit der Nummer des Eintrags: eine Scheibe von 24px in Akzentfarbe in einem dunklen Ring von 2px, so dass sie auch auf einer leuchtenden Taste in Akzentfarbe sichtbar ist; Winkel von 2px an den Ecken des Bedienelements, 3px außerhalb |

Eine Marke verdeckt keinen Text der Seite. Sie nimmt den ersten von 11
Plätzen, 4px vom Bedienelement entfernt, der in der freien Hälfte liegt,
2px Abstand zu den Marken mit kleinerer Nummer hält, kein anderes
markiertes Bedienelement von außen verdeckt und keinen Text verdeckt:
innerhalb der oberen linken Ecke, innerhalb der oberen rechten Ecke, links
und rechts vom Bedienelement, innerhalb der unteren Ecken, in der Mitte,
auf der linken Kante, über und unter dem linken Ende und auf der oberen
linken Ecke. Ein Bedienelement unter 56px Höhe oder Breite versucht zuerst
den Platz links davon; eines, dessen eigener Text an seiner linken Kante
beginnt, zuerst die obere rechte Ecke. Gezählt wird der Text, den die
Seite seit dem Öffnen der Hilfeseite zeichnet; erscheint später Text unter
einer Marke, wandert sie, und die Seite wird neu gezeichnet. Verdeckt jeder
Platz Text, nimmt die Marke den ersten Platz, den die übrigen Regeln
lassen; lassen sie keinen, den ersten Platz in der freien Hälfte. Ein
Platz auf der Kante oder Ecke des Bedienelements zählt als außerhalb. Die
Hilfe vergisst den Text beim Öffnen, beim Schließen und beim Wechsel der
Seite.

Bei einem Bedienelement im Statusband steht die Nummernmarke darunter,
unter seiner linken Kante, sonst unter seiner rechten Kante, seiner Mitte,
links oder rechts davon. Das Hilfefeld endet 4px über dem Alarmband,
sodass ein Alarm nichts davon verdeckt. Ein Bedienelement, das über die
freie Hälfte hinausreicht, wird bis zu ihrem Rand markiert; Text der Seite
endet dort an diesem Rand.

VORIGE und NÄCHSTE bleiben an derselben Stelle, wenn das Hilfefeld die
Seite wechselt. Wiederholtes Tippen auf dieselbe Position blättert weiter.
Die Tasten stehen im Statusband, das keine Hilfeseite markiert. Im Menü
füllen Kacheln den Inhalt; jede wird auf einer der Hilfeseiten markiert.

Die Tasten ersetzen das Home-Feld, das bei geöffneter Hilfe inaktiv ist.
Die Status-Chips beginnen frühestens bei x 270. Die Tasten verdecken daher
weder Chips noch "?" oder STOP. Nach dem Schließen erscheint das Home-Feld
wieder.

- Tippe auf "?", um Hilfeseite 1 zu öffnen. Gleitest du vor dem Loslassen
  von "?", öffnet sich nichts.
- VORIGE und NÄCHSTE blättern beim Loslassen auf derselben Taste. VORIGE auf
  der ersten und NÄCHSTE auf der letzten Seite sind abgeblendet und inaktiv.
- SCHLIESSEN oder ein Druck auf "?" schließt die Hilfe.
- Ein Druck auf das Hilfefeld oder eine Nummernmarke hat keine Wirkung.
- Ein Druck an anderer Stelle schließt die Hilfe ohne weitere Wirkung:
  auf der freien Hälfte, im Band neben den Chips oder auf dem Alarmband.
- Halte den leeren Teil des Bands 1000ms für einen [Screenshot](#screenshot).
  Die Hilfe bleibt für die Aufnahme sichtbar und schließt sich danach.
- STOP schließt die Hilfe und stoppt sofort. Ein Druck auf einen Chip
  schließt die Hilfe und öffnet beim Loslassen dessen Hilfefeld.
- DISARM, AUSGANG AUS, ABBRECHEN, TEST BEENDEN und LAUF BEENDEN wirken mit
  demselben Druck, der die Hilfe schließt.
- Beim Öffnen der Hilfe endet eine Ziehbewegung an der aktuellen Position.
  Eine Haltegeste auf ARM wird abgebrochen.
- Der Drehknopf bewegt bei geöffneter Hilfe nichts und schließt sie nicht.
- Das Verlassen der Seite oder ein Wechsel ihrer Hilfeseiten schließt die
  Hilfe: eine andere Aufgabe oder ein anderer Tab, und auf SUPPLY, SERVO und
  MOTOR & ESC der Wechsel zwischen SAFE und ARMED, das Ein- oder Ausschalten des
  Netzteilausgangs und der Start eines Laufs. Verbindungsverlust und
  Rückkehr der Verbindung lassen sie offen. Ihre Beschriftungen folgen dem
  Zustand.
- In ARMED zeigt die Hilfe nur Seiten, deren Hilfefeld weder ein
  Bedienelement zum Anhalten noch eine ZIEL-Zeile verdeckt. Hilfeseite 1
  weist darauf hin. Im Menü bleiben alle Hilfeseiten auch in ARMED sichtbar.

Die Hilfe des Menüs hat vier Seiten:

1. Die linken beiden Kachelspalten, mit dem Hilfefeld rechts.
2. Die rechten beiden Kachelspalten, mit dem Hilfefeld links.
3. STOP, Arm-Chip, "?" und SIMULIERT, mit dem Hilfefeld links.
4. Die leere Stelle im Band für die Screenshot-Haltegeste, mit dem Hilfefeld
   rechts.

Die Hilfen von OUTPUTS, SETUP, LOGS, FILES, WI-FI und UPDATES haben eigene Seiten für jeden Zustand
ihrer Seite. Auf Hilfeseite 1 steht das Hilfefeld rechts, auf der letzten
links; ein
Bedienelement, das das Hilfefeld zum Teil verdeckt, wird markiert, wo es
sichtbar ist. Keine dieser Seiten steuert einen Ausgang an, daher bleiben
alle ihre Hilfeseiten auch in ARMED sichtbar.

| Seite, Zustand | Hilfeseiten | Markiert |
| --- | --- | --- |
| SETUP, Kacheln | 2 | PANEL, SENSORS, SD CARD, WI-FI, UPDATES; OUTPUTS, WIRELESS, IOMCU, LAYOUT auf dem Träger, SPEICHERN |
| SETUP, eine Liste | 2 | die erste ganze Zeile, der Name der Liste, ZURÜCKSETZEN; von den ganz sichtbaren Zeilen die erste, deren Wert das Ziffernfeld öffnet, sonst die erste mit Tasten: ihr `-` oder `<`, der Wert, `+` oder `>`; SPEICHERN |
| SETUP, SENSORS und WIRELESS | 2 | wie eine Liste, zuerst der gewählte Eintrag |
| OUTPUTS, Platinenansicht | 2 | die Fläche der Protokollliste, LETZTER SCHREIBVORGANG, PINS, die linke Taste; BELEGT, die Haltetaste zum Löschen aller Pin-Zuordnungen, wenn angeboten, die rechte Taste |
| OUTPUTS, Eintrag PROG PORT | 2 | die Fläche des Eintrags, PIN, FUNKTION, SERVO-TESTER, PORT-PWM; dann BELEGT und eine Taste, in der Platinenansicht |
| OUTPUTS, Rasteransicht | 1 | die Fläche der Protokollliste, das erste Feld, LETZTER SCHREIBVORGANG; bei einem Eintrag PROG PORT seine Fläche und Zeilen |
| LOGS, Dateiliste | 2 | die Ordner-Tabs, eine Zeile, AKTUALISIEREN, WI-FI; FILES, VORIGE und NÄCHSTE bei mehreren Seiten, die Scrollleiste, LÖSCHEN, ÖFFNEN |
| LOGS, Importansicht | 2 | ERKANNT, TRENNZ., ZAHLEN; die Spalten, ZURÜCK, GRAFIK |
| LOGS, Grafik | 2 | ein Reihen-Chip, die Grafik, ZURÜCK, `<` und `>`, `-` und `+` (nicht bei einer XY-Grafik); MEHR, ALLES (nicht bei einer XY-Grafik), A\|B |
| FILES, Spalten | 3 | LOGS, Ordner, Zeile und Scrollleiste der linken Spalte; AKTUALISIEREN, KOPIEREN, VERSCHIEBEN, UMBENENNEN; die rechte Spalte, LÖSCHEN, NEU, INFO, ÖFFNEN |
| WI-FI, WLAN aus | 3 | WLAN-HOTSPOT, MIT HEIMNETZ VERBINDEN, HEIMNETZ WÄHLEN, HEIMNETZ LÖSCHEN, ZUGANGSCODE EIN oder AUS; HOTSPOT-PASSWORT und ZUGANGSCODE, ZUFALL oder FEST; die Karte |
| WI-FI, WLAN an | 1, 2 mit der Taste für Browser-Schreibzugriffe | die Zeilen, solange die Seite erreichbar ist, die Zeilen darunter, WLAN AUS; die Taste für Browser-Schreibzugriffe |
| UPDATES | 2 | NACH UPDATES SUCHEN oder ABBRECHEN, die Schritte; die Karte, die Haltetaste des aktuellen Schritts oder WI-FI ÖFFNEN, SCHRITT ÜBERSPRINGEN oder ÜBERSPRUNGENE SCHRITTE ZEIGEN, UPDATE ABBRECHEN, solange ein abbrechbares Update läuft, OPTIONEN |
| UPDATES, OPTIONEN | 2 | wie eine Optionsliste |
| UPDATES, EINZELNE UPDATES | 2 | der Abschnitt IOMCU, seine Haltetaste, der Eintrag FUNKGERÄTE; die Überschrift, die Haltetaste des C6-Funks, ZURÜCK |
| UPDATES, die Seite der Funkgeräte | 1 | die drei Gerätezeilen, UPDATE ABBRECHEN während eines Updates, ZURÜCK |
| SEARCH | 2 | die Fundliste; die Karte, AKTUALISIEREN |

![Die Hilfe von SETUP auf Seite 1](img/de/help-setup.png)

![Die Hilfe von OUTPUTS auf Seite 1](img/de/help-outputs.png)

Solange die [Frage-Karte](#einen-pin-zwischen-protokollen-verschieben) von
OUTPUTS offen ist, zeigt die Hilfe keine Seite, wie bei einer offenen Liste.

![Die Hilfe von LOGS auf Seite 1](img/de/help-logs.png)

![Die Hilfe von FILES auf Seite 1](img/de/help-files.png)

![Die Hilfe von WI-FI auf Seite 1](img/de/help-wifi.png)

![Die Hilfe von UPDATES auf Seite 1](img/de/help-updates.png)

Die Netzliste von WI-FI, eine Tastatur, die Ansicht eines festen Werts
und die Rückfrage zu einem hochgeladenen Image zeigen keine Hilfeseite.

### Die Hilfe von RECEIVER und SERVO MODUL

![Die Hilfe von RECEIVER auf Seite 1](img/de/help-receiver.png)

![Die Hilfe von SERVO MODUL auf Seite 1](img/de/help-servo-node.png)

| Bildschirm, Zustand | Seiten | Markiert |
| --- | --- | --- |
| RECEIVER | 2 | ZUORDNEN, solange ein anderer Reiter offen ist, der Bus, der Inhalt des Reiters, PROG 5V auf einer Platine, die es schaltet; der Port oder ARM, der Zustand, die Zähler, SERVOVERSORGUNG, DURCHLEITUNG |
| SERVO MODUL, jeder Reiter | 2 | die Bedienelemente der linken Hälfte, dann die der rechten mit ARM MODUL |
| SERVO MODUL, TEST nach einem Lauf | 3 | dazu SCHIENE EIN, GRAFIK und BERICHT |
| SERVO MODUL, ein Kanal | 2 | die Quelle, die Messwerte, die Tasten zu den Kanälen daneben, SPITZEN NULLEN; die letzten 10s, ZURÜCK ZU KANÄLEN, der Schalter des Ports, ARM MODUL |

Eine Seite fehlt, solange ihr Hilfefeld ein Bedienelement verdeckt, das
stoppt: DISARM, DURCHLEITUNG AUS, SCHIENE AUS oder das AUS eines Ports oder
einer Versorgung. ALLE PORTS AUS auf VERSORGUNG von SERVO MODUL liegt unter
dem Hilfefeld beider Seiten. VERSORGUNG hat daher nur dann eine Hilfe, wenn
bekannt ist, dass die Schiene und jeder Port aus sind: Der IOmcu des Moduls
antwortet, die Schiene meldet den Zustand AUS, kein Port ist ein oder
angefordert, und kein Ein- oder Ausschalten steht aus. Was nicht bekannt ist,
zählt als ein. Ein Modul mit Platine 3 oder einem IOmcu vor Protokoll 4.44
meldet keinen Zustand der Schiene und hat auf VERSORGUNG keine Hilfe. Ein Druck
auf den sichtbaren Teil von ALLE PORTS AUS schließt die Hilfe und schaltet aus;
ein Druck auf den Hilfetext darüber bewirkt nichts.

### Die Hilfe von SERVO und SUPPLY

![Die Hilfe von SERVO auf Seite 1 in LIVE](img/de/help-servo.png)

![Die Hilfe von KST auf Seite 1](img/de/help-servo-kst.png)

Eine Hilfeseite zur linken Karte hat das Hilfefeld rechts. Die Hilfeseiten
zur rechten Karte, der Karte BEREIT von SERVO und den Messwerten und der
Karte STEUERUNG von SUPPLY, haben es links; nur sie erscheinen in ARMED.
Die Aufgabe auf der linken Karte bestimmt die ersten Hilfeseiten:

| Seite und Aufgabe | Hilfeseiten, Einträge |
| --- | --- |
| SERVO Hub | die Kacheln LIVE, LIMIT RUN, RUDER und KST und die Portzeile (5); MODELL, eine Kachel und OPTIONEN (3) |
| MODELL | die Liste (1 oder 2), die Typen (1), die Einrichtung eines Modells (3) mit ANLEGEN (1), die Karte des gewählten Servos (5), die Zeichnung (2), die Ausschläge (1), die Wahl des Laufs einer Serie (1), ihre Schritte (2) und ihr Ende (1) |
| SERVO LIVE und SWEEP | der Winkel des Ruderhorns, die Skala und die Messwerte (3) |
| SERVO TEST | das Feld AUTOMATISCHER TEST, die Grenzen, der Verlauf und GRAFIK im Feld des Laufs (3 oder 4); PORT, BEREIT, die Schienenzeile, ARM + START und OPTIONEN (5) |
| SERVO LIMIT RUN | UNTERES ENDE mit OBERES ENDE, die Zustandszeilen und GRAFIK nach einem Lauf (2 oder 3); PORT, BEREIT, die Schienenzeile, ARM + START und OPTIONEN (5) |
| SERVO RUDER | LÄNGE, die Fahrtasten, NULLPUNKT, MAX LÖSCHEN und ohne antwortenden Drehknopf -10us und +10us (4 oder 5); AUSSCHLAG, HINTERKANTE und die Statuszeilen (3) |
| SERVO RUDER AUTO | die Sollwerte, RESERVE und TOLERANZ, NULLPUNKT und GRAFIK nach einem Lauf (3 oder 4); AUSSCHLAG und HINTERKANTE (2); PORT, BEREIT, die Schienenzeile, ARM + START und OPTIONEN (5) |
| SERVO LIVE, SWEEP und RUDER, SAFE | PORT, BEREIT, die Schienenzeile, ARM und OPTIONEN (5); SET V, die Grafik, TEMPO, Typ und die Tasten auf LIVE und SWEEP (5), SET V, die Grafik, Typ und Seitenansicht auf RUDER (4); SET V nicht am Programmierport des rbmod-Carriers |
| SERVO KST und HITEC, Reiter SERVO | die Reiter, VERBINDEN, ALLES AUSLESEN, der Platz daneben (TYP auf KST, SERIE auf HITEC, NACH STOP, solange HITEC den Port hält), die Hinweise (5); DATEIEN, WEITERES, ZURÜCKSPIELEN, n WERTE SCHREIBEN (4); PORT, BEREIT, die Schienenzeile, SCHREIBEN und OPTIONEN (5) |
| SERVO KST und HITEC, ein anderer Reiter | die Reiter, der erste Wert des Reiters, sein `-` und `+` in einer KST-Zeile mit Schritten, SERVO BEWEGEN auf TRAVEL der D-Serie von HITEC, die Hinweise (2 bis 4); PORT, BEREIT, die Schienenzeile, SCHREIBEN und OPTIONEN (5) |
| die Listen von SERVO (Hub, SWEEP, RUDER, RUDER AUTO, HITEC) | wie eine Optionsliste |
| SUPPLY LIVE | GRAFIK und TABELLE, SPANNUNG und STROMBEGRENZUNG (3) |
| SUPPLY LIVE, die rechte Spalte | der Bereich und die vier Messwertkarten (5); die Sollwerte, SPITZENWERTE ZURÜCKSETZEN, GRAFIK nach einem Lauf, AUSGANG EIN und OPTIONEN (4 oder 5) |
| eine Optionsliste (MOTOR & ESC, ESC STICK, SUPPLY, SERVO) | eine Zeile, der Name der Leiste und Name ZURÜCKSETZEN (3); `-`, Wert und `+` einer Zeile und SPEICHERN (4) |

Eine Hilfeseite, deren Hilfefeld ein Bedienelement zum Anhalten eines
Ausgangs verdecken würde, fehlt, solange dieses Element sichtbar ist:

- SERVO hat kein AUSGANG AUS. Auf KST und HITEC schaltet die Zeile der
  Versorgung in der Karte BEREIT einen eingeschalteten Ausgang aus; ihre
  Hilfeseite zu BEREIT dockt links an, neben der Karte. Die Hilfeseiten
  der Sitzung docken rechts an, über der Karte: Sie fehlen, solange die
  Zeile der Versorgung EIN zeigt, der Ausgang der Versorgung oder PROG 5V
  eingeschaltet ist. Auf HITEC gibt es keine Hilfeseite, solange SERVO
  BEWEGEN das Ruderhorn fährt: Sein EIN, x 468 bis 618, liegt ab x 536
  unter dem rechten Hilfefeld und mit 20px unter dem linken. LIVE, SWEEP und RUDER
  bieten ihre Hilfeseiten auch bei eingeschaltetem Ausgang, aber keine,
  solange die Schritte von ARM laufen. AUSGANG AUS von SUPPLY, das mittlere Feld
  der Fußleiste, liegt unter jedem Hilfefeld; SUPPLY bietet dann keine
  Hilfeseite.
- Die Funktionsbildschirme von SERVO bieten bei ARMED keine Hilfeseite:
  jedes Hilfefeld verdeckt einen Teil von DISARM im mittleren Feld der
  Fußleiste. Ein Lauf des automatischen Tests, ein Endlagenlauf oder AUTO
  ist ARMED; das Band zeigt dann kein "?".
- SERVO bietet keine Hilfeseite über einem Tastenfeld, einer Tastatur,
  einer Warnung, einer Rückfrage, einer Servoprogrammierung oder den
  Optionen eines Laufs; über einer Liste bietet es die Seiten der
  Optionsliste. Eine Liste, ein Tastenfeld,
  eine Seite oder eine Tastatur der Sitzung von KST oder HITEC lässt nur
  die Hilfeseite zu BEREIT. SUPPLY bietet keine über seinem Tastenfeld oder der
  Rückfrage zu einem aktiven Ausgang.

### Die Hilfe von MOTOR & ESC, ESC STICK und IMU

![Die Hilfe von MOTOR & ESC auf Seite 1 in LIVE](img/de/help-motor.png)

Die erste Hilfeseite von MOTOR & ESC markiert die linke Spalte, mit dem
Hilfefeld rechts; die zweite markiert die rechte Spalte, mit dem
Hilfefeld links, und lässt ZIEL sichtbar. Die Hilfeseiten von ESC STICK
ersetzen sie, solange die Sitzung offen ist
(`shared/ui/prog_esc/esc_stick_guide.c`). IMU steuert keinen Ausgang an, daher
erscheinen beide Hilfeseiten auch bei ARMED.

| Seite und Zustand | Hilfeseiten, Einträge |
| --- | --- |
| MOTOR & ESC LIVE, SAFE | LIVE und PROGRAMMIEREN, die Telemetriekarte, GAS, LOG UMBENENNEN und GRAFIK nach einem Lauf (4 oder 5); ZIEL, die Messwerte, SPITZENWERTE ZURÜCKSETZEN, ARM und OPTIONEN (5) |
| MOTOR & ESC, Liste von PROGRAMMIEREN, SAFE | LIVE und PROGRAMMIEREN, die beiden Zeilen, LOG UMBENENNEN und GRAFIK nach einem Lauf (4 oder 5); die rechte Spalte wie bei LIVE (5) |
| ESC STICK, Hersteller oder Modelle | ZURÜCK und die erste Zeile (2); SUCHE, `^` und `v` und die Anzahl unter den Zeilen (3) |
| ESC STICK, ein Profil | ZURÜCK, der erste Punkt und der Hinweis unter der Karte (3); `-` und `+` des ersten Punkts, `^` und `v` der Seitenspalte, MANUELLER EINGRIFF NÖTIG bei einem Profil mit Handgriffen, START und OPTIONEN (4 oder 5) |
| OPTIONEN von ESC STICK | wie eine Optionsliste |
| IMU | Sensor suchen, Nullpunkt und Nullpunkt löschen (3); die Zeilen des Sensors, X Y Z, die Zeile RATE, 2s HALTEN: KALIBRIEREN und OPTIONEN (5) |

![Die Hilfe von ESC STICK auf Seite 1 bei einem Profil](img/de/help-motor-stick.png)

Der Hinweis unter der Karte eines Profils nennt, warum START nicht geht:
kein Gas-Pin, die Zuordnung nicht gelesen, das Modell des Netzteils im
Panel, keine Pieptonquelle, das Netzteil an oder nicht als aus gelesen,
ein Grenzwert des Modells, eine Servoprogrammierung, die einen Port hält
([ESC STICK](#esc-stick)). Der Eintrag der Hilfe dafür steht da, ob ein
Grund vorliegt oder nicht.

Jedes Hilfefeld verdeckt einen Teil des mittleren Felds der Fußleiste,
x 348 bis 676:

- MOTOR & ESC bietet Hilfeseiten nur bei SAFE, wie die Seite ihn sieht:
  nicht ARMED, kein unbeantwortetes ARM, kein unbeantwortetes DISARM.
  Dort ist das Feld DISARM.
- ESC STICK bietet keine Hilfeseite zu einem Profil bei ARMED, während
  eines Laufs oder solange sein Ergebnis steht, denn das Feld ist dann
  ABBRECHEN oder OK. Die Hilfeseiten der Liste verdecken kein
  Bedienelement zum Anhalten und erscheinen auch bei ARMED.
- Keine Hilfeseite über der Tastatur von LOG UMBENENNEN, der Sitzung über
  die Signalleitung, der Tastatur der Suche, der Warnung vor dem Start
  oder den Handgriffen von ESC STICK.

## Screenshot

Halte die leere Stelle im Statusband 1000ms, um die Anzeige samt Band
aufzunehmen. Die Stelle ist unmarkiert; die Menühilfe und die Web-Hilfe
erklären ihre Lage.

![Das Popup des Screenshots](img/de/shot-popup.png)

| Teil | Wert |
| --- | --- |
| Wo | die ganze Höhe des Bands, von 8px rechts des Home-Felds bis 8px links des Chips ganz links, aus den Rechtecken berechnet, die das Band zeichnet. Die schmalste Lücke über alle Seiten mit Band, Englisch und Deutsch: 176px in SAFE ohne FEHLER-Chip, 106px in ARMED MOTOR |
| Das Halten | 1000ms, über die Frames addiert; ein verspäteter Frame zählt höchstens 100ms, wie bei einer Halte-Taste. Bei 999ms keine Aufnahme |
| Was es beendet | ein Gleiten aus der Lücke, ein Chip, der unter dem Kontakt erscheint, jedes Ereignis eines anderen Kontakts, ein verlorenes Touch-Ereignis, ein Seitenwechsel. Das Loslassen tut nichts |
| Über dem Hilfefeld eines Chips oder der Hilfe | sie bleiben für das Bild stehen und schließen, wenn das Halten endet, mit Bild oder ohne. Ein Loslassen vor 1000ms schließt sie und nimmt nichts auf. Ein zweiter Kontakt beendet das Halten und trifft sie nach ihren eigenen Regeln: sein Druck schließt sie |
| Was es nicht ist | ein Druck auf einen Chip, das Home-Feld, "?" oder STOP. Keine Seite erhält den Kontakt |
| Antwort bei 1000ms | das Band, keine Füllung während des Haltens: `Screenshot aufgenommen.` in Grün oder die Mitteilung `Screenshot aufgenommen. Die Vorschau öffnet sich, sobald der Prüfstand ruht.` in Bernstein |
| Speicher | 1.305.600B PSRAM (pseudo-statisches RAM), 1.228.800B fürs Bild und 76.800B für die Vorschau, von der Aufnahme bis ABBRECHEN oder zum erfolgreichen Speichern. Ein Neustart verwirft das Bild |
| Kein Speicher | das Band sagt `Kein Screenshot: zu wenig Speicher frei. Schließe ein Log, dann versuche es neu.`, sonst ändert sich nichts |
| Halten bei wartendem Bild | ersetzt es im selben Speicherbereich: `Neuer Screenshot aufgenommen. Er ersetzt den wartenden.` |
| Halten, während ein abgebrochenes Speichern endet | kein Bild: `Kein Screenshot: Der letzte wird noch geschrieben. Warte kurz.`, höchstens eine PNG-Zeile lang |
| Ein fest gespeicherter Wert in der Anzeige | kein Bild: `Kein Screenshot: Hier steht ein Passwort oder Code. Wechsle auf eine andere Seite.` WI-FI lehnt ab, solange es ein festes [HOTSPOT-PASSWORT oder einen festen ZUGANGSCODE](#hotspot-passwort-und-zugangscode) zeigt: in der Ansicht dieses Werts, auf seiner Tastatur und in den Zeilen eines laufenden Funks mit einem der beiden fest. Ein Bild auf der Karte ist vom Browser lesbar. Ein ZUFALL-Passwort und ein ZUFALL-Code werden aufgenommen, denn sie enden mit der Sitzung |
| Seiten ohne diese Haltegeste | SPLASH, der Busfehler-Seite, PANEL UPDATE und der Fortschritt des IOmcu-Updates: Sie haben kein Band. Die Release-Erinnerung: Sie kann nicht sagen, ob ein Dialog sie verdeckt, und das Popup würde sich erst öffnen, nachdem sie geschlossen wurde. MOTOR & ESC, der längste Titel, hat mit ARMED MOTOR und einem langen FEHLER-Chip keine Lücke |

Die Render-Task nimmt den aktuellen Frame sofort auf, unabhängig vom
Zustand des Prüfstands. Die Aufnahme liest und ändert keinen Ausgang;
STOP, DISARM und die übrigen Bedienelemente bleiben aktiv. Das Bild
entspricht der sichtbaren Anzeige, einschließlich offener Felder, Listen
oder Tastenfelder und der Einstellung `Bilddrehung` 180°. Der Frame wird
aufrecht gezeichnet und auf dem Weg zum Panel gedreht. Die Mitteilung zur
Aufnahme erscheint einen Frame später und ist nicht im Bild.

### Das Popup

Das Popup öffnet sich, wenn der Prüfstand ruht, die aktuelle Seite ein
Statusband hat, kein anderer Dialog offen ist und kein Finger das Glas
berührt. Es nimmt nur einen neuen Druck an. Die Berührung, die den
Prüfstand auf SAFE schaltet oder einen Dialog bestätigt, kann es daher
nicht bedienen.

| Teil | Wert |
| --- | --- |
| Vorschau | 256 x 150px, jedes Pixel der Mittelwert von 4 x 4, oben links im Inhalt |
| Ordner und Name | `screenshots/` und der Name mit `.PNG`, unter der Vorschau |
| Tastatur | die Dateinamen-Tastatur mit ihrem Cursor ([Die Tastatur für Namen](#die-tastatur-für-namen)), x 280 bis zum Panelrand, Tasten von 67 x 74px. OK heißt `SPEICH.` Die Wörter stehen in 16 x 28, auf Deutsch in 12 x 24: `ABBRECHEN` hat 2 Spalten von 140px |
| Band | STOP und die Chips bleiben aktiv. Home-Feld und Drehknopf sind inaktiv, "?" ist ausgeblendet |

Entfällt eine der folgenden Bedingungen, schließt sich das Popup. Das Bild
und der eingegebene Name warten, bis die Bedingungen wieder erfüllt sind.
Erst ABBRECHEN oder erfolgreiches Speichern verwirft das wartende Bild.

| Der Prüfstand ruht, wenn | Gelesen aus |
| --- | --- |
| der Link antwortet oder der Prüfstand simuliert ist | `link_up` des Snapshots, das Flag des Modells |
| SAFE, keine ARM-Anfrage wartet | `armed`, `arm_wanted` des Snapshots |
| keine STOP-Anforderung wartet | `s_stop_request` |
| das Netzteil aus ist, keine Einschaltanforderung unterwegs | `supply.output` des Snapshots, der Ausgang des neuesten Samples, `supply_live_or_coming()` |
| PROG 5V aus ist, keine Einschaltanforderung unterwegs | `prog5v_box_on()`, `supplies_live_or_coming()` |
| nichts am Servo Modul an ist, angefragt ist oder läuft | `panel_pair_chip()`, `srv_node_frame_live()`, `panel_srv_off_late()`, `panel_srv_test_watched()`, `panel_rio_prog_held()`, `servo_node_runs_scope()`, `servo_node_runs_running()` |
| kein Port gehalten wird | `supply_screen_port_held()`, `kst_panel_holds_port()`, `hitec_panel_holds_port()`, die Holds der HITEC-Seite in `s_drive` |
| keine Programmiersitzung offen ist | `kst_panel_is_open()`, `hitec_panel_is_open()`, `esc_stick_panel_stage()` |
| kein Kartenauftrag einer Servoprogrammierung läuft | die Datei- und Karten-Zähler von KST und Hitec |
| kein Sweep und keine Pause | `servo_screen_sweeping()`, `servo_screen_paused()` |
| kein automatischer Test und kein Endlagenlauf | `servo_screen_testing()`, `servo_screen_limit_running()`, `s_servo_testing` |
| kein ESC-STICK-Lauf | `esc_stick_panel_profile()` |
| kein Update, keine Installation, kein Download | `cu.active` des Snapshots, `s_cu_busy`, `s_fw_installing`, Flag und Abruf des Downloads |
| kein FEHLER-Bit gesetzt ist | `faults` des Snapshots |
| keine Fehleraufzeichnung geschrieben wird | `log_fault_busy()` |
| kein Aufzeichnungslauf, keine Testdatei, keine Aufzeichnung offen ist | `panel_run_open()` |

Ausgänge werden nur in ARMED angesteuert; SAFE schließt damit auch Pulse
an einem Pin aus. Ein gesetztes FEHLER-Bit verhindert das Popup, bis es
gelöscht ist. Auch offene Tastenfelder, Tastaturen, Listen, Felder oder
Bestätigungsdialoge verzögern das Popup.

### Sichern

SPEICH. schreibt `screenshots/<Name>.PNG` und legt den Ordner bei Bedarf an.
Der Ordner ist nicht FIXED: Der Prüfstand liest nichts daraus. FILES und
die WLAN-Seite können ihn wie jeden anderen Ordner umbenennen oder löschen.
Ein FILES-Fenster mit diesem Ordner zeigt die neue Datei beim nächsten
Aktualisieren.

| Teil | Wert |
| --- | --- |
| Format | PNG (Portable Network Graphics), 1024 x 600, 8 Bit RGB, jeder RGB565-Wert mit seinen oberen Bits in den unteren wiederholt |
| Standardname | `SHOT` und 4 Ziffern, eins über dem höchsten solchen Namen im Ordner; höchstens `SHOT9999` |
| Name | bis 55 Bytes vor `.PNG`, die Regeln der Namen von FILES (`fm_name.h`) |
| Ein vergebener Name | abgelehnt: `Dieser Name ist vergeben. Gib einen anderen ein.` Nichts wird überschrieben |
| Größe | 38.388 bis 77.840B auf der Karte, 8 Dateien; die Seite OUTPUTS mit der Platinenzeichnung ergab die größte Datei |
| Zeit | 5,3 bis 6,3s allein; 0,40 bis 1,00s mit einem Schreibvorgang der WLAN-Seite, der auf die Sperre der Karte wartet. Die Ursache des Unterschieds ist nicht untersucht. Die Konsole schreibt die Dauer jedes Speicherns und jeder Kopie |
| Speicher beim Speichern | 36.928B PSRAM für den Encoder, 16.384B internes RAM für den Kartenpuffer und 7.168B internes RAM für den Stack der Task, am Ende freigegeben |
| Task | `shot`, Priorität 0 auf Kern 0, unter der Render-Schleife. Control-Task und Heartbeat sind nicht beteiligt |
| Stack von `shot` | niedrigster Stand 5.116B unbenutzt von 7.168B |
| Läufe auf einem Panel | 30 Screenshots hintereinander: kein Fehler, kein Neustart. Kein FLIP TIMEOUT und keine Watchdog-Zeile. `FM_ERR_BUSY` trat in 3 Läufen mit überlappendem Speichern und Schreibvorgang der WLAN-Seite nicht auf: Beide Vorgänge warten und werden abgeschlossen |
| Zweiter Kontakt auf einem Panel | 6 von 6 Prüfungen bestanden: Ein zweiter Kontakt während des Haltens nimmt kein Bild auf, und sein Druck wirkt; ein schon liegender Kontakt beginnt kein Halten; STOP während eines Haltens wirkt; ein Halten über der Hilfe mit einem zweiten Kontakt nimmt keins auf; das Popup wartet, bis alle Kontakte abgehoben sind, und drückt keine Taste; 5 gleichzeitige Kontakte auf einer Liste hinterlassen keinen hängenden Druck |

Beim Speichern entsteht zuerst `<Name>.PNG.NEW`; danach wird die Datei
umbenannt. Ein Abbruch oder das Entfernen der Karte hinterlässt keine
Datei mit dem gewünschten Namen. Bei Stromausfall bleibt die `.NEW`-Datei
liegen. Das nächste Speichern unter demselben Namen löscht sie.

![Ein laufender Speichervorgang](img/de/shot-saving.png)

![Eine volle Karte](img/de/shot-full.png)

| Beim Speichern oder danach | Anzeige im Popup |
| --- | --- |
| währenddessen | `Speichere 42%` und ein Balken. Nur ABBRECHEN reagiert |
| erfolgreiches Speichern | schließt sich; das Band: `Gespeichert: screenshots/SHOT0007.PNG` |
| keine Karte, Karte weg | `Keine Karte. Setze eine ein und tippe erneut auf SPEICH.` |
| volle Karte | `Die Karte ist voll: Lösche Dateien, dann tippe erneut auf SPEICH.` |
| schreibgeschützt | `Die Karte ist schreibgeschützt: Schiebe den Riegel an ihrer Seite, lege sie neu ein.` |
| Schreiben fehlgeschlagen | `Schreiben fehlgeschlagen. Das Bild bleibt. Tippe erneut auf SPEICH.` |
| kein Speicher für Encoder oder Puffer | `Screenshot nicht geschrieben: zu wenig Speicher. Schließe ein Log, dann versuche es neu.` |
| ein anderer Kartenauftrag länger als 2000ms | `Die Karte ist beschäftigt. Tippe gleich erneut auf SPEICH.` |
| der Prüfstand war während des Speicherns nicht durchgehend in Ruhe | beim nächsten Öffnen: `Der Prüfstand war beschäftigt. Nichts gespeichert. Tippe erneut auf SPEICH.` |

Bei einem Fehler bleibt das Bild erhalten und das Popup zeigt die Meldung.
Das Speichern teilt die Kartensperre mit FILES und der WLAN-Seite; jeweils
nur ein Kartenauftrag läuft. Schreibvorgänge der WLAN-Seite warten bis zu
2000ms auf einen Speichervorgang und antworten danach mit `PANEL_BUSY`.

ABBRECHEN stoppt das Schreiben an der nächsten Zeile und verwirft das Bild,
sobald das Schreiben beendet ist. Ist der Prüfstand nicht länger in Ruhe,
endet das Schreiben auf dieselbe Weise, das Bild bleibt jedoch erhalten.
Die Meldung über diesen Abbruch oder einen Fehler bei geschlossenem Popup
erscheint beim nächsten Öffnen. Eine neue Aufnahme oder ABBRECHEN löscht
die Meldung.

Die Render-Task kopiert alle 1.228.800B in einem Frame. Eine Verteilung auf
mehrere Frames würde deren Inhalte mischen, da sich die Bildpuffer mit
jedem Frame ändern. Die Kopie dauert auf dem Build-Rechner 0,1ms, auf dem
Panel 25,8 bis 31,6ms, mit einem Median von 28,3ms über 54 Kopien. Die
Konsole protokolliert jede Dauer.

Im Lauf wurde mindestens 1 Panel-Frame verpasst. Bei einem Sweep liegt die
Bildrate bei 30 bis 37fps; der über 5s gemessene Wert bleibt während der
Haltegeste unverändert. Die Dauer des einzelnen Frames mit der Kopie ist
nicht gemessen. Die Control-Task auf dem anderen Kern wartet nicht darauf.
Die Frame-Überwachung erlaubt 1000ms.

## Das Alarmband

Eine Störung, die die aktuelle Seite nicht anzeigt, erscheint als rotes
Alarmband am unteren Rand jeder Seite mit Statusband. Das Band ist 44px
hoch und zeigt bis zu 2 Zeilen mit je 97 Zeichen in der Schrift 10 x 20px.
Solange es sichtbar ist, verdeckt es die unteren 44px. ARM und alle
Bedienelemente zum Anhalten des Prüfstands enden darüber.

- Ein Alarm verschwindet 30s nach dem Frame, in dem er eintraf. Ein neuer
  Alarm startet diese Zeit erneut, auch bei gleichem Text. Der [Hinweis
  einer Halte-Taste](#halte-tasten) erscheint dagegen 4s lang in
  Bernsteinfarbe und weicht einem Alarm.
- Dass etwas Verlangtes geklappt hat, steht 4s lang in Grün
  (`UI_C_OK`) mit der Schriftfarbe einer Füllung: ein [gespeichertes
  Modell](Planes-de.md#speichern), ein SCANNEN auf MODELL, das jeder Position
  ihr Servo gegeben hat, ein umbenanntes Log, ein aufgenommener oder
  gespeicherter Screenshot, der kalibrierte Beschleunigungssensor des IMU, die
  Druckerdateien eines Release, wenn keine gescheitert oder abgelehnt ist, ein
  Servo Modul mit Bond. Ein Alarm und eine Mitteilung gehen vor: Solange eines
  davon steht, wartet die grüne Meldung, höchstens 30s. Ein neuerer Alarm und
  eine neuere Mitteilung verwerfen sie, ob sie wartet oder steht; Grün folgt
  also nie auf eine neuere Ablehnung. Was eine [Mitteilung](#halte-tasten)
  löscht, löscht auch sie, STOP schon beim Druck.
- Das Ende eines gelungenen Updates, vom IOmcu, vom C6-Funk oder von einem
  Funkgerät, steht 30s lang in Grün oder bis zu einem Tipp auf das Band. STOP,
  ein Fehlerbit und ein Seitenwechsel lassen es stehen. Eine Mitteilung
  verdeckt es für ihre 4s, danach steht es für den Rest seiner Zeit. Ein
  neuerer Alarm verwirft es.
- Tippe auf das Band, um den Alarm früher zu löschen: Drücke auf das Band
  und lasse dort los. Am rechten Rand steht ein `x`. Die darunterliegende
  Seite erhält weder diesen Tipp noch die Berührung eines zweiten Fingers
  auf dem Band. Nur das Loslassen des ersten Fingers löscht den Alarm.
- Trifft ein Alarm ein, während ein Finger auf dem Band liegt, löscht das
  anschließende Loslassen ihn nicht.
- Die Bedienelemente zum Anhalten enden oberhalb des Bands, das von Panel-y
  556 bis 599 reicht: DISARM, AUSGANG AUS, ABBRECHEN eines Stick-Laufs
  (y 496 bis 551), ABBRECHEN bei einem Handgriff (y 444 bis 491), TEST
  BEENDEN und LAUF BEENDEN. Sie reagieren bei sichtbarem Alarm; der Alarm
  bleibt. Ein Bedienelement zum Anhalten, das unter dem Band liegt, wirkt
  beim ersten Druck und löscht zugleich den Alarm. ARM und AUSGANG EIN
  unter dem Band reagieren dagegen nicht: Der Tipp löscht nur den Alarm,
  ohne eine Haltegeste zu beginnen.
- Trifft ein Alarm ein, während ein Finger auf einem Bedienelement liegt,
  bleibt die Berührung diesem zugeordnet. Das Loslassen wirkt wie ohne Alarm.
- Die Startmeldung "Der Touchscreen antwortet nicht, ARMED ist gesperrt. Schalte das Panel aus und ein."
  bleibt bis zum Neustart und hat kein `x`, da keine Touch-Bedienung möglich
  ist. Spätere Alarme überlagern sie; nach deren Ende erscheint sie wieder.
- "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (PANIC)." erscheint nach
  dem Startbildschirm, wenn der letzte Reset des Panels ein Fehler seiner
  Firmware war: PANIC, INT_WATCHDOG, TASK_WATCHDOG, WATCHDOG oder CPU_LOCKUP.
  "Panel neu gestartet: Versorgungsspannung eingebrochen (BROWNOUT). Prüfe
  Kabel und Netzteil." erscheint bei BROWNOUT und POWER_GLITCH. Ein Alarm,
  der während des Startbildschirms kam, steht zuerst da; diese Meldung folgt,
  sobald er geschlossen ist. Nach einem
  Update, das zurückging, zeigt das Band an ihrer Stelle die Zeile des
  Updates. Der Prüfstand startet wie bei jedem Start in SAFE. Der Grund jedes
  Starts steht im [Fehlerprotokoll](#ein-start-im-fehlerprotokoll).

## Halte-Tasten

Eine Halte-Taste wirkt nach 2s Berührung (`UI_HOLD_S`). Jede Taste, die
eine Spannung, eine Versorgung oder einen Ausgang einschaltet, ist eine
Halte-Taste; eine, die anhält, was der Prüfstand treibt, etwa AUSGANG AUS,
PROG 5V AUS, PORT-PWM AUS, DISARM, STOP oder ABBRECHEN, wirkt beim
Aufsetzen: Der Befehl geht, sobald der Finger aufsetzt, und ein Finger,
der abrutscht, oder ein verlorenes Touch-Signal hat bereits gestoppt. Ab
dem Moment, in dem ein Halten EIN oder ARM angefragt hat, zeigt die Taste
AUSGANG AUS, PROG 5V AUS oder DISARM, bevor Netzteil, Port oder Prüfstand
antworten: Ein Druck in dieser Zeit nimmt das EIN oder das ARM zurück.
Loslassen einer Halte-Taste vor 2s
sendet keinen Befehl. Stattdessen erscheint ihr Hinweis für 4s im Alarmband:
in Bernsteinfarbe (`UI_C_WARN`) mit dunkler Schrift statt der
Gefahrenfarbe. Tippe auf das Band, um ihn früher zu löschen. Der Hinweis
passt in eine Zeile mit höchstens 97 Zeichen.

Ein kurzer Tipp ist keine Störung; der Hinweis ist deshalb eine Mitteilung.
Alarme haben Vorrang: Solange ein Alarm sichtbar ist, wartet eine
Mitteilung, die jüngste, und erscheint für ihre eigenen 4s, sobald der Alarm
gelöscht ist. Eine Mitteilung, die 30s gewartet hat (`UI_NOTICE_WAIT_S`),
entfällt, ebenso eine wartende bei einem Wechsel des Bildschirms. Ein
eintreffender Alarm ersetzt einen sichtbaren Hinweis.

- Der Hinweis erscheint nur, wenn du den Finger auf der Taste loslässt.
  Er erscheint nicht nach dem Herausgleiten, bei verlorener Berührung,
  bei einem Loslassen ohne Tipp (`TOUCH_FLAG_NO_TAP`), bei einer Berührung
  mit einem zweiten Finger oder auf einer Seite ohne Statusband.
- Bei 2s oder später hat die Haltegeste bereits gewirkt. Das Loslassen
  zeigt dann keinen Hinweis.
- STOP löscht den Hinweis im selben Frame. Dasselbe gilt bei einem neuen
  Fehlerbit im FEHLER-Chip oder einem Wechsel von ARMED auf SAFE, auch
  durch einen Fehler. Ein Alarm bleibt dabei sichtbar.
- Die Busfehler-Seite hat kein Statusband. Ihre Haltetaste zeigt den
  Hinweis anstelle ihres Balkens von 64px, bernsteinfarben mit dunkler
  Schrift, für 4s. Ein Tipp auf den Balken schließt ihn.
- `TIPPEN ZUM FORTFAHREN` auf der Busfehler-Seite, wenn kein IOmcu
  geantwortet hat, ist ein Tippen: Es führt ins Menü in der Simulation und
  zeigt keinen Hinweis.

Die Beschriftung nennt die Geste, wo Platz ist, als `2s HALTEN: ` und was das
Halten tut: 2s HALTEN: ARM, 2s HALTEN: AUSGANG EIN, 2s HALTEN: VERBINDEN, 2s
HALTEN: ARM + START. Bestätigungen, die nichts einschalten, lauten
`2s HALTEN ZUM` und ein Verb. Eine Taste ohne Platz dafür behält ihren kurzen
Namen, und ihr Hinweis nennt die Geste nach einem Tipp: PROG 5V EIN und
`6.00V EIN` auf SUPPLY und RECEIVER (136px) und n WERTE SCHREIBEN der
Programmierungen; auf SERVO MODUL lauten die schmalen `2s: SCHIENE EIN` und
`2s HALT: EIN`. Eine Taste, deren Druck wirkt, etwa DISARM, AUSGANG AUS oder
ein VERBINDEN, das keine Versorgung schaltet, trägt es nie.

| Taste | Hinweis |
| --- | --- |
| ARM auf MOTOR & ESC und SERVO | `Halte 2s, um auf ARMED zu schalten.` |
| ARM auf LIVE, SWEEP und RUDER, wenn es PORT-PWM oder die Versorgung einschaltet | `Halte 2s: Port und Versorgung gehen an, dann ARM.` |
| AUSGANG EIN auf SUPPLY, `6.00V EIN` im Feld der Servoversorgung von RECEIVER | `Halte 2s, um den Ausgang einzuschalten.` |
| PROG 5V EIN im Feld PROG 5V auf SUPPLY und RECEIVER, rbmod-Carrier | `Halte 2s, um die 5V der Programmierports einzuschalten.` |
| VERBINDEN in den Programmierern für KST und HITEC, wo die Sitzung die Servoversorgung schaltet | `Halte 2s, um zu verbinden und die Versorgung des Ports einzuschalten.` |
| Das Halten in den Warnungen zu HV, Pulsrate und weichen Grenzen von SERVO, KST und Chaservo und auf den Hitec-Seiten | `Halte 2s, um zu übernehmen.` |
| 2s HALTEN: ARM + START auf TEST | `Halte 2s, um auf ARMED zu schalten und den Test zu starten.` |
| 2s HALTEN: ARM + START auf LIMIT RUN | `Halte 2s, um Port und Versorgung einzuschalten, ARM und den Endlagenlauf zu starten.` |
| 2s HALTEN ZUM SCHREIBEN, und n WERTE SCHREIBEN in den Programmierern für KST und HITEC | `Halte 2s, um zu schreiben.` |
| 2s HALTEN ZUM ZURÜCKSPIELEN | `Halte 2s, um zurückzuspielen.` |
| 2s HALTEN ZUM FORTFAHREN | `Halte 2s, um fortzufahren.` |
| 2s HALTEN ZUM VERLASSEN | `Halte 2s, um die Sitzung zu verlassen.` |
| 2s HALTEN: OHNE SCHREIBEN VERLASSEN in den Programmierern für KST und HITEC | `Halte 2s, um ohne Schreiben der Änderungen zu verlassen.` |
| 2s HALTEN: BEWEGEN auf der Seite SERVO BEWEGEN der Hitec-Programmierung | `Halte 2s, um das Servo zu bewegen.` |
| 2s HALTEN ZUM LADEN | `Halte 2s, um zu laden.` |
| 2s HALTEN ZUM FREIGEBEN auf PORT FREIGEBEN | `Halte 2s, um den Port freizugeben.` |
| 2s HALTEN ZUM REPARIEREN | `Halte 2s, um zu reparieren.` |
| 2s HALTEN: STARTEN in der Warnung eines Stick-Laufs | `Halte 2s, um zu starten.` |
| ERLEDIGT eines Schritts vor einem Einschalten im Stick-Lauf | `Halte 2s, um den Schritt vor dem Einschalten der Versorgung zu bestätigen.` |
| 2s HALTEN ZUM INSTALLIEREN auf WI-FI | `Halte 2s, um zu installieren.` |
| 2s HALTEN: LADEN & INSTALLIEREN auf UPDATES und in der Update-Erinnerung | `Halte 2s, um zu laden und zu installieren.` |
| 2s HALTEN ZUM IOMCU-UPDATE in Schritt 2 von UPDATES und auf EINZELNE UPDATES | `Halte 2s, um den IOmcu zu aktualisieren.` |
| 2s HALTEN ZUM C6-FUNK-UPDATE auf EINZELNE UPDATES | `Halte 2s, um den C6-Funk zu aktualisieren. Das WLAN bleibt bis zum Ende aus.` |
| 2s HALTEN: C6-FUNK NEU INSTALLIEREN auf EINZELNE UPDATES | `Halte 2s, um die C6-Firmware dieses Release neu zu installieren. WLAN bleibt beim Senden aus.` |
| 2s HALTEN ZUM DIAL-UPDATE auf EINZELNE UPDATES | `Halte 2s, um das Dial zu aktualisieren. Der Drehknopf ruht bis zur neuen Verbindung.` |
| 2s HALTEN: DIAL-FIRMWARE NEU INSTALLIEREN auf EINZELNE UPDATES | `Halte 2s, um die Dial-Firmware dieses Release neu zu installieren.` |
| 2s HALTEN ZUM LEISTUNGSMODUL-UPDATE auf EINZELNE UPDATES | `Halte 2s, um das Modul zu aktualisieren. Messwerte ruhen bis zur neuen Verbindung.` |
| 2s HALTEN: LEISTUNGSMODUL NEU INSTALLIEREN auf EINZELNE UPDATES | `Halte 2s, um die Modul-Firmware dieses Release neu zu installieren.` |
| 2s HALTEN ZUM AUSWUCHTMODUL-UPDATE auf EINZELNE UPDATES | `Halte 2s, um das Auswuchtmodul zu aktualisieren. Messungen ruhen bis zur neuen Verbindung.` |
| 2s HALTEN: AUSWUCHTMODUL NEU INSTALLIEREN auf EINZELNE UPDATES | `Halte 2s, um die Auswuchtmodul-Firmware dieses Release neu zu installieren.` |
| 2s HALTEN ZUM LÖSCHEN ALLER PIN-ZUORDNUNGEN auf OUTPUTS | `Halte 2s, um alle Pin-Zuordnungen zu löschen.` |
| ÜBERSCHREIBEN im Bestätigungsdialog des FILES-Editors | `Halte 2s, um zu überschreiben.` |
| 2s HALTEN ZUM BESTÄTIGEN auf der Busfehler-Seite | `Halte 2s, um zu bestätigen.` |
| 2s HALTEN ZUM NEUVERBINDEN auf der Busfehler-Seite | `Halte 2s, um neu zu verbinden.` |

### Das Aufblitzen

Jede Halte-Taste blitzt in dem Frame auf, in dem ihr Halten vollständig
ist: die ganze Taste weiß, schwarz, dann in ihrer neuen Farbe, zweimal,
50ms je Phase (`UI_HOLD_FLASH_PHASE_MS`), 300ms insgesamt
(`UI_HOLD_FLASH_MS`). Bei 60 Frames pro Sekunde dauert eine Phase 3 Frames.
Ein langsamerer Frame beendet nur die Phase, in die er fällt; so wird
jede Phase bei jeder Bildrate gezeichnet. Die neue Farbe ist die,
zu der das Halten überblendet: Gefahrenrot bei ARM, AUSGANG EIN, PROG 5V
EIN, VERBINDEN der Servo- und ESC-Programmierungen, 2s HALTEN: STARTEN eines
Stick-Laufs und sein ERLEDIGT vor einem Einschalten; Bernstein bei 2s HALTEN:
ARM + START, dessen Folge vor dem Lauf auf ARMED und ihre Rückmeldungen
wartet, und bei 2s HALTEN: ARM MODUL, das auf das Halten am Modul wartet.

- Das Aufblitzen beginnt mit dem Halten, nicht mit der Antwort. ARMED, der
  Ausgang oder der Lauf, die innerhalb der 300ms eintreffen, starten es
  nicht neu; ein Druck blitzt einmal.
- Eine Taste, die mit ihrem Halten verschwindet, etwa 2s HALTEN ZUM
  ÜBERNEHMEN einer Warnung, die Halte-Taste einer Programmier-Seite, 2s
  HALTEN: STARTEN eines Stick-Laufs und ÜBERSCHREIBEN, blitzt dort, wo
  sie gezeichnet war.
  Danach wird die Seite darunter neu gezeichnet.
- Ein Zustand, der ohne Druck eintrifft, etwa ARMED von einer anderen
  Seite, lässt die Taste einmal aufblitzen.
- Das Halten zum Lösen von STOP blitzt ebenso, im Rahmen von
  STOP.
- Die Bildrate auf dem Panel während des Aufblitzens ist nicht gemessen.

### Formen

Eine geschnittene Ecke sagt etwas; eine runde Ecke nimmt einen Finger.

| Form | Was sie hat |
| --- | --- |
| Titel-Tag, 20px hoch, cyan, oben links an einer Karte, die letzte Ecke geschnitten | der Name der Karte: BEREIT, ROTOR, AUTOMATISCHER TEST. In einer Karte steht kein Titel in Cyan |
| Karte, die Ecke oben links und die unten rechts um 10px geschnitten | Messwerte, eine Grafik, eine Liste von Angaben, ein Bild, ein Tastenfeld, eine Seite, die fragt |
| Kasten in einer Karte, beide Ecken um 5px geschnitten | eine Zahl, eine Zeile, die keinen Druck nimmt |
| Taste, alle Ecken mit 8px gerundet, eine feine Kante | eine Schaltfläche, eine Kachel, ein Wertefeld, ein Feld mit Liste, eine Zeile, die öffnet oder verstellt |
| flache Zeile, eine feine Linie darunter | eine Zeile, die keinen Druck nimmt: die einer Tabelle, eine abgeleitete oder gehaltene Einstellung |
| Wanne mit erhabenen Teilen | eine Wahl aus wenigen: die Reiter, 2 LÄUFE bis 4 LÄUFE, PROPELLER und EDF, die Anzahlen, Läufe, Ports und Pulse auf MODELL, der Prüfstand oder das Servo Modul auf OUTPUTS |

- STOP ist rund. Das Home-Feld ist geschnitten und nimmt einen Druck: Es ist die eine Ausnahme.
- Im hellen Thema hat jede neutrale Taste die feine Kante; ihre Füllung liegt nahe an der der Karte.
- Der gewählte Teil einer Wanne hat sein Wort in Cyan. In einer Liste ist die gewählte Zeile cyan. Eine Taste, die auf ihrer ganzen
  Fläche cyan ist, ist die Hauptaktion der Seite.
- Die Teile einer Wanne nehmen einen Druck bis zur Mitte des Spalts zwischen ihnen.
- `-` und `+` sind auf jedem Bildschirm neutrale Tasten.
- Vor einem Wert, der geändert und noch nicht geschrieben oder gespeichert ist, steht ein `*` in Cyan: auf KST, HITEC,
  YGE, ESC-Leitung und ESC STICK, in einer Einstellungsliste, im Editor vor dem Namen der Datei und vor dem eines
  Modells. Der Wert behält seine Farbe.
- Eine Zeile, deren Wert ein Servo zerstören kann, hat den roten Rand und das Warnzeichen wie das Tag dieses Werts.
- Das Wort einer Taste steht in 10 x 20, wo es mit 6px auf jeder Seite passt, sonst in 8 x 16.
- Die Linie einer Grafik ist 2px breit, die steigende eines SERVO-Laufs über seinem Puls 3px. VERGLEICH und RECEIVER zeichnen 1px.
- Der Balken, der eine gewählte Zeile markiert, steht in der Zeile, 3px von ihrem Rand und 4px breit.

`shared/ui/controls/ui_shapes.c` zeichnet diese Teile. `tools/check_shapes.py --check`
schlägt bei einem Bildschirm fehl, der eine Ecke selbst zeichnet und nicht in der
Liste der Bilder des Tools steht: Symbole, Platinen, Stecker, ein Servo. Es
schlägt auch beim Rand einer Taste fehl, deren Druck kein Eintrag nennt.

### Tastenfarben

Die Füllung einer Taste sagt, was ein Druck mit einem Ausgang macht. Eine
voll rote Taste macht beim Druck etwas sicher: sie stoppt, schaltet
auf SAFE, schaltet aus oder bricht ab. Keine voll rote Taste startet, speichert,
löscht, verlässt oder bestätigt.

| Klasse | Tasten | Verfügbar | Aktiv | Wartend | Abgelehnt |
| --- | --- | --- | --- | --- | --- |
| Ausgangsaktion: schaltet einen Ausgang ein, schaltet auf ARMED, startet einen Lauf, schreibt ein Servo | ARM, AUSGANG EIN, PROG 5V EIN, 2s HALTEN: ARM + START auf TEST, RUDER AUTO und LIMIT RUN, ZENTRIEREN auf LIVE, SWEEP auf SWEEP, 1000us, ZENTRIEREN, 2000us, -10us und +10us auf RUDER, VERBINDEN, n WERTE SCHREIBEN und SERVO BEWEGEN der Servo- und ESC-Programmierungen, 2s HALTEN: STARTEN eines Stick-Laufs, DURCHLEITUNG EIN auf RECEIVER; auf SERVO MODUL ARM MODUL, SCHIENE EIN, das EIN eines Ports, AKTIVE PORTS EIN, ein höherer Sollwert bei eingeschalteter Schiene, ALLE 9 LESEN und ARM + START | grün (`UI_C_OK`) | rot (`UI_C_DANGER`): ein Ausgang ist ein, ARMED, ein Schreiben läuft, das Servo wird angesteuert; die Beschriftung sagt, was ein Druck anhält (DISARM, AUSGANG AUS, DURCHLEITUNG AUS, SCHIENE AUS, LAUF BEENDEN, PAUSE, ABBRECHEN; nur SERVO BEWEGEN zeigt EIN) | bernstein (`UI_C_WARN`): PAUSIERT, WARTEN, der Schritt von ARM + START und von ARM auf LIVE, SWEEP und RUDER und von n WERTE SCHREIBEN der Programmierungen; ARM MODUL bis zum Halten am Modul | grau (`ui_button_off_fill()`), blasse Beschriftung |
| Notfall | STOP | rot | rot, blitzt beim Druck | - | nie |
| Bearbeiten | `-` `+`, Wertfelder, MAX LÖSCHEN und NULLPUNKT auf RUDER, KATEGORIE ZURÜCKSETZEN auf SETUP, VERWERFEN, NEU LESEN | neutral (`UI_C_PANEL_HI`) | - | - | grau |
| SPEICHERN auf SETUP | SPEICHERN, GESPEICHERT, BEI STILLSTAND, NICHT GESPEICHERT | cyan (`UI_C_ACCENT`), solange etwas ungespeichert ist oder FEHLER 40 ansteht (SPEICHERN) | - | bernstein (BEI STILLSTAND) | neutral mit roter Beschriftung (NICHT GESPEICHERT); GESPEICHERT ist neutral |
| Nächster Schritt: schaltet nichts ein | ANLEGEN, SPEICHERN, WEITER und FERTIG auf MODELL, BINDEN auf WIRELESS | cyan (`UI_C_ACCENT`) | - | - | grau |
| Navigation | Kacheln, Reiter, ÖFFNEN, GRAFIK, SCHLIESSEN, Öffner | neutral; das Wort eines gewählten Reiters cyan (`UI_C_ACCENT`) | - | - | grau |
| Löschen | LÖSCHEN auf FILES, LOGS und bei der Datei eines Modells | neutral, die Beschriftung rot | - | - | grau |
| Rückfrage | das Halten einer Seite, die fragt: ÜBERNEHMEN, SCHREIBEN, AUSLESEN, ZURÜCKSPIELEN, VERLASSEN, FREIGEBEN, ÜBERSCHREIBEN, LÖSCHEN; 2s HALTEN ZUM BESTÄTIGEN und 2s HALTEN ZUM NEUVERBINDEN auf der Busfehler-Seite | neutral oder versenkt; beim Halten blendet sie zu Cyan, zu Rot, wo das Halten etwas ausschaltet, Daten löscht oder eine anliegende Spannung erhöht (ÜBERNEHMEN von NUR HV-SERVOS bei eingeschaltetem Ausgang, mit dem Blitz vor seinem Wort; VERLASSEN, FREIGEBEN, ÜBERSCHREIBEN, LÖSCHEN, LÖSEN, ein Auslesen oder Verlassen, das Änderungen verwirft), BESTÄTIGEN und NEUVERBINDEN zu Grün | - | - | grau |
| Öffnet eine Rückfrage | START n auf ESC STICK | cyan (`UI_C_ACCENT`): es folgt eine Seite mit eigenem 2s Halten | ABBRECHEN, rot | - | neutral |
| Öffnet eine Rückfrage | n WERTE SCHREIBEN und BACKUP ZURÜCKSPIELEN der ESC-Leitung | neutral (`UI_C_PANEL_HI`) | - | - | grau |
| Handgriff | MANUELLER EINGRIFF NÖTIG und das Schild MANUELL auf ESC STICK, ALLE HANDGRIFFE vor einem Lauf, bis sie gelesen sind | bernstein (`UI_C_WARN_FILL`): am ESC ist Handarbeit nötig | - | - | - |
| Zurückgeben | VERLASSEN einer Servo- oder ESC-Programmierung, einer Sitzung auf BUS von SERVO MODUL und von ALLE 9 LESEN | neutral: es gibt den Port zurück, und die Pulse kommen wieder; es macht nichts sicher, das tun STOP und ABBRECHEN | - | - | grau |
| Log | LOG STARTEN und LOG STOPPEN auf SERVO MODUL | neutral: ein Log steuert keinen Ausgang an | - | - | grau |
| Auswahl | das Halten von HV-SERVO im TEST von SERVO MODUL, KST EXPERT MODE | neutral; vor einem START folgt kein Ausgang | - | - | grau |

Beide Themen nutzen dieselben Rollen; das helle Thema, das für Sonnenlicht,
hat eigene Farben (`shared/theme/ui_theme.c`). `tools/check_palette.py
--check` hält ihren Kontrast: 4,5 zu 1 für jedes Wort, 7 zu 1 für Text,
Beschriftungen und Hinweise des hellen Themas. `tools/ui_contrast.py --check`
misst ihn auf jeder Ansicht. Die Module und die Dials zeichnen mit den
Rollen des dunklen Themas, die Webseiten mit denen beider Themen
(`tools/gen_web_tokens.py`): Eine Tabelle hält die Farben für alle.

Ein Messwert hat auf jedem Bildschirm, in LOGS, auf den Dials und auf den
Modulen die Farbe seiner Größe:

| Größe | Dunkles Thema | Helles Thema |
| --- | --- | --- |
| Volt | Gelb | Dunkelgelb |
| Ampere | Rosa | dunkles Rosa |
| Watt | Blau | Blau |
| rpm | Blattgrün | Dunkelgrün |
| Temperatur | Kupfer | dunkles Kupfer |
| Puls, Ziel, Gas; ein Winkel außerhalb eines Plots | Cyan | dunkles Cyan |
| eine gemessene Stellung, neben ihrem Kommando im Plot und auf dem Servo-Dial | Weiß | fast Schwarz |

Die Einheit steht neben jedem Wert, kein Messwert braucht also seine Farbe.
Die Überblendung beim Halten läuft vom verfügbaren Grün zur Farbe, die die
Taste danach hält.

Eine Funktion zeichnet jedes Halten der Klasse Ausgangsaktion,
`ui_action_hold()` (`shared/ui/controls/ui_widgets.c`). `tools/check_holds.py --check`
schlägt fehl bei einem Halten mit eigener Füllung, das seine Liste nicht nach
Datei, Funktion und Zahl der Zeichenaufrufe mit dem nennt, was das Halten
stattdessen tut. Es schlägt auch fehl bei einem Bildschirm, der ein Halten
selbst zählt, überblendet oder blitzen lässt, statt `ui_hold_t` zu nutzen.

Ein Halten, das nichts täte, ist grau: Eine Funktion je Taste gibt den Grund
an die Zeichnung und an den Druck, der ihn zeigt und kein Halten beginnt. Ein
Grund, der unter dem Finger auftritt, beendet das Halten.

Ein Wort, das einen eingeschalteten Ausgang nennt, hat dasselbe Rot wie seine
AUS-Taste: `SCHIENE EIN 6.02V` und das `EIN` eines Ports auf SERVO MODUL,
`PROG 5V EIN 5.02V 0.120A` auf dem Hub von SERVO, `EIN` im Feld PROG 5V, in
der Versorgungszeile von RECEIVER, die Chips der Versorgung und RX>PWM im Band, die
Spannung auf SUPPLY, die Zeile des Servo Moduls in SETUP und die Stromzeile nach einem Servolauf. Der Blitz steht davor, wo die Zeile Platz hat;
das Wort sagt es überall. Bernstein heißt sieh nach, nie ein: Ein Port, den
ein Programmierer ohne Spannung hält, ist bernsteinfarben.

Ein Tipp auf ein graues 2s HALTEN: ARM + START zeigt die erste rote Zeile
der Karte BEREIT im Alarmband als Mitteilung, 4s in Bernstein, wie der
Hinweis einer Halte-Taste: `PORT: AUTO PROGRAMMIERT EIN SERVO AM PROG-PORT`
auf RUDER AUTO, `STUFEN: KEINE STUFE GEWÄHLT` auf TEST, `MESSGERÄT: KEIN SERVOSTROMMESSER: RICHTE DEN INA3221 AUF SENSORS EIN` auf LIMIT RUN; die
Zustandszeile der Karte sagt dasselbe.

Zwei weitere Tasten sind grau, solange ihre erste Prüfung fehlschlägt. So
endet kein grünes Halten in einer Ablehnung, die das Panel vorher kannte.
Ein Tippen zeigt den Grund als dieselbe Mitteilung im Alarmband:

| Taste | Grau, solange |
| --- | --- |
| AUSGANG EIN auf SUPPLY | die Kopfzeile `ANTWORTET NICHT` zeigt oder ein Programmierport die Versorgung hält |
| VERBINDEN auf KST und HITEC | OUTPUTS das Ziel ist, STOP gesetzt ist, der Prüfstand ARMED ist, der Port keinen Pin oder eine andere Funktion als SERVO PWM hat oder auf eine wartet, PROGRAMMIERSPANNUNG oder STROMBEGRENZUNG über den SUPPLY-Grenzen liegt, der Eingang des Carriers zu niedrig ist oder der Port eines Servo Moduls keine Sitzung annimmt. KST auch bei eingeschaltetem Ausgang unter 4.8V; HITEC auch mit einem KLASSISCH-Servo ohne eine Versorgung, die der Prüfstand schaltet, und mit einem Empfangsmodus der D-Serie, den der IOmcu nicht übernommen hat |

AUSGANG AUS, VERLASSEN und ABBRECHEN sind deswegen nie grau. Ein Grund, der
während des Haltens auftritt, beendet es, und das Band nennt ihn. Solange das
Panel die Ports des IOmcu nicht gelesen hat, auch nach einem Lesen ohne
Antwort, ist VERBINDEN grau, und ein Tippen nennt nichts. Ein laufendes
Halten geht dann weiter; an seinem Ende werden die Ports erneut geprüft, und
sind sie noch ungelesen, sagt das Band `PORTS NOCH NICHT AUSGELESEN: WARTE KURZ`.

### Eine Seite verlassen

Jedes Wort hat eine Bedeutung, außer ABBRECHEN: Es steht für zwei englische Tasten, CANCEL und ABORT. Die Farbe unterscheidet sie.

| Taste | Ein Druck |
| --- | --- |
| ZURÜCK | geht einen Schritt zurück; nichts geht verloren, nichts ändert sich |
| SCHLIESSEN | schließt, was über einer Seite liegt: eine Hilfe, das INFO einer Datei, eine Liste, das Feld VERGLEICH. Was darin gewählt ist, bleibt |
| ABBRECHEN | verwirft eine Eingabe oder beantwortet eine Frage mit Nein: nichts wird übernommen, geschrieben oder gelöscht |
| VERLASSEN | beendet eine Sitzung mit einem Servo oder ESC und gibt den Pin zurück |
| FERTIG | beendet eine Eingabe und behält sie: eine Tastatur, eine Seite von MODELL |
| BLEIBEN | beantwortet eine Frage nach dem Verlassen mit Nein: PROGRAMMIERMODUS VERLASSEN, ungesicherte Änderungen |
| ABBRECHEN in Rot (ABORT auf Englisch) | stoppt beim Aufsetzen, was läuft |

ZURÜCK steht dort, wo die Seite Platz dafür hat:

| Seite | ZURÜCK |
| --- | --- |
| Importansicht, Grafik und Tabelle von LOGS, ABOUT | unten links |
| EINZELNE UPDATES und die Seite der Funkgeräte von UPDATES, BACKUP, SETUP CODE | unten rechts: Der linke Platz der Fußleiste trägt den Namen der Seite, die rechte Spalte ihre Tasten |
| ESC STICK, ESC-Signalleitung, YGE | oben links, vor dem Namen der Seite oder ihren Reitern |
| der Kanal von SERVO MODUL | im rechten Feld, ZURÜCK ZU KANÄLEN |

Jede andere Seite hat nur das Home-Tag, das eine Ebene höher führt.

### Berührungsflächen

Ein Bedienelement nimmt seinen Druck auf mindestens 48px in jeder Richtung an
(`UI_TAP_MIN`, 7.2mm). Reiter von 40px und weniger nehmen ihn auf 48px über
dem freien Platz um sie an: die von SERVO MODUL, LOGS und FILES und GRAFIK und
TABELLE auf SUPPLY. Diese haben weniger:

| Bedienelement | Kürzere Seite | Grund |
| --- | --- | --- |
| die BEREIT-Zeilen von SERVO | 30px | bis zu 10 Zeilen; daneben getippt öffnet sich die Liste der Nachbarzeile, nichts wird angesteuert |
| die Zeilen von KANÄLE, PASS, TEST und BUS auf SERVO MODUL | 35, 29, 30 und 27px | 9 Kanäle zugleich; auf PASS öffnet eine Zeile die Quellenliste von ihrem linken Ende bis x 262, der linken Kante dieser Liste; ein zweites Tippen wählt darin also nichts. Auf KANÄLE öffnet sie die Quelle, der Rest der Zeile den Kanal |
| GRAFIK und TABELLE eines Laufs mit 4 Chips, auf der Grafik und auf der Tabelle | 28px | der vierte Chip steht auf der Grafik darunter; mit weniger Chips nehmen sie 48px |
| "?" im Band | 44px breit | es nimmt die ganze Höhe des Bands von 60px, zwischen STOP und der Laufzeituhr |
| die Chips einer Grafik | 44px | 4 Chips über der Grafik |
| LIVE und PROGRAMMIEREN auf MOTOR & ESC | 46px | die Zeile über den Feldern |
| die Tempozeile von SERVO, GRAFIK, TABELLE und AUSWUCHTEN und LOG UMBENENNEN auf MOTOR & ESC | 40px | die Höhe des Felds |
| die Zeile des Profils auf dem Ausgangsfeld von SERVO | 32px | eine Zeile des Felds |

`test_help_*` halten jedes Bedienelement, das eine Hilfe markiert, an diese
Liste, `test_srvn_screen` jedes von SERVO MODUL.

## Marken im Menü

![Das Funktionsmenü](img/de/overview.png)

Das Menü hat 7 Kacheln in 2 Reihen, 255px hoch und 243px breit, mit 10px
Rand; RECEIVER nimmt zwei Spalten ein, 496px. Jede Kachel zeigt ein 40px-Symbol, ihren Namen in der Schrift
20 x 36px und eine Beschreibung in 10 x 20px. In der ersten Reihe stehen
die Prüfstandsseiten MOTOR & ESC, SERVO und SUPPLY, in der zweiten die
Instrumente RECEIVER und BALANCE. Die letzte Spalte enthält LOGS
über SETUP.

Eine vierte Prüfstandsseite oder ein viertes Instrument lässt den Build
für dieses Raster mit 4 Spalten scheitern (`shared/ui/frame/overview_screen.c`).
Die Programmierung hat keine eigene Kachel. ESCs: MOTOR & ESC >
PROGRAMMIEREN. Servos: die Kacheln KST und HITEC auf SERVO.

Unter jedem Kachelnamen steht eine Beschreibung mit bis zu 2 Zeilen von
je 22 Zeichen und 8px Abstand zu den Seitenrändern:

| Kachel | Zeile |
| --- | --- |
| MOTOR & ESC | Antrieb, V/A, Drehzahl |
| SERVO | Weg, Strom, Programmierung |
| SUPPLY | V/A einstellen, aufzeichnen |
| LOGS | Läufe, Dateien |
| RECEIVER | S.BUS, PPM, Frames |
| BALANCE | Vibration, Phase |
| SETUP | Panel, Pins, Karte, WLAN |

SIMULIERT markiert eine Kachel, wenn der Prüfstand die Datenquelle der
Seite nicht meldet: Entweder fehlt die Fähigkeit im IOmcu, oder der Sensor
ist unter SETUP > SENSORS ausgeschaltet. Für MOTOR & ESC zählt auch das
Leistungsmodul als Sensor des Akkus (SETUP > WIRELESS,
[Modul](Nodes-de.md#das-panel)). Für BALANCE zählt das Auswuchtmodul
als Vibrationssensor. Die Seite öffnet sich trotzdem und verwendet ihr
Modell.

Die Markierung beschreibt die Seite insgesamt, nicht jeden einzelnen
Messwert. SERVO
kann ohne Markierung erscheinen und dennoch die berechneten Werte des
Versorgungsmodells anzeigen, wenn weder ein PD mini noch ein INA3221
aktiviert ist. Jede Seite nennt die Quelle ihrer Messwerte.

| Kachel | Ohne Marke, wenn |
| --- | --- |
| MOTOR & ESC | der IOmcu ESCs ansteuert und entweder eine INA228-Konfiguration hat, die unter SETUP, SENSORS eingeschaltet ist, oder das Leistungsmodul die Quelle des Akkus ist: Leistungsmodul EIN, INA228-Quelle NODE und ein Modul gebunden |
| SERVO | der IOmcu Servo-PWM-Ausgänge ansteuert |
| SUPPLY | der PD mini im Abschnitt PD MINI der SUPPLY-Optionen eingeschaltet ist, unabhängig davon, was der IOmcu meldet; sonst rechnet das Panel mit seinem eigenen Netzteilmodell |
| BALANCE | der IOmcu Vibrationsmessung meldet, oder Auswuchtmodul EIN ist und ein Modul gebunden ([Balance](Balance-de.md)), ob seine Verbindung steht oder abgerissen ist: die Kachel trägt die Marke genau dann, wenn die Seite BALANCE SIMULIERT zeigt |
| RECEIVER | der IOmcu die Empfänger-Pages bedient: Boards 1 und 2 ab Link-Protokoll 4.51 |

Der IOmcu meldet seine Capability-Bits beim Start. Antwortet kein IOmcu,
tragen MOTOR & ESC, SERVO und RECEIVER ebenfalls die Markierung.

Beide Quellen der Akkumessung zählen, wie sie eingestellt sind, ob sie
antworten oder nicht. Ein eingeschalteter INA228, der nicht
antwortet, oder ein gebundenes Modul ohne Verbindung lässt MOTOR & ESC
ohne Marke. SETUP > WIRELESS zeigt die Verbindung des Moduls, und ein ARM
von MOTOR & ESC mit INA228-Quelle NODE wird abgelehnt, solange in den
letzten 100ms kein Messwert des Moduls kam.

Das Menü mit ausgeschaltetem INA228 des IOmcu und dem Leistungsmodul als
Quelle des Akkus:

![Das Menü mit dem Leistungsmodul als Quelle des Akkus](img/de/overview-pnode.png)

Das Menü im hellen Design:

![Das Menü im hellen Design](img/de/overview-light.png)

## Tastenfeld, Tastatur und die gemeinsamen Bedienelemente

Tastenfelder, Tastaturen, Auswahllisten, Registerkarten und ZIEL-Zeilen
sehen auf jeder Seite gleich aus. Die Seite weist ihnen eine Fläche oder
Zeile zu; das gemeinsame Bedienelement bestimmt Schrift und innere Abstände.

- **Tastenfeld.** Eine Titelzeile von 32px, die Eingabe von 60px, dann
  4 x 4 Tasten mit 8px Abstand, 8px vom Rand der Fläche; die Tasten enden
  spätestens 4px über dem Alarmband (unten). Auf SERVO ist eine Taste
  145 x 88px groß (21,8 x 13,2mm), auf SUPPLY 145 x 76px.
  Titel und Bereich stehen in der Schrift 10 x 20, oder in 8 x 16, wo beide nicht
  nebeneinander passen. Die Eingabe steht in den Ziffern 32 x 44 mit der
  Einheit in 12 x 24; eine Eingabe, die nicht passt, nimmt die Ziffern
  24 x 30 mit der Einheit in 10 x 20. Ziffern und Punkt stehen in der größten Schrift
  von 20 x 36, 16 x 28, 12 x 24 und 10 x 20, deren Zeichenzelle mit 6px Rand je
  Seite auf eine Zifferntaste passt, sonst in 8 x 16; 20 x 36 braucht
  eine Taste von 32 x 48px und ist die Schrift jedes Tastenfelds, das das
  Panel öffnet. DEL, CLR, ABBRECHEN, OK und `+/-` teilen eine Schrift: die
  größte dieser Schriften, höchstens so groß wie die Ziffernschrift, in der alle
  mit 6px Rand je Seite auf ihre Taste passen. Das englische Wort für
  ABBRECHEN braucht für 20 x 36 eine Taste von 132px. `ABBRECHEN` braucht bei 20 x 36 eine Taste von 192px,
  bei 16 x 28 eine von 156px, bei 12 x 24 eine von 120px und bei 10 x 20 eine von 102px; die
  deutschen Tastenfelder von SERVO, SUPPLY und den OPTIONEN von
  MOTOR & ESC zeigen ihre Wörter darum in 12 x 24.
- **Tastatur.** Eine Titelzeile von 32px, das Textfeld von 52px, dann 5
  Tastenreihen mit 6px Abstand. Titel und Zähler stehen in 10 x 20, oder
  in 8 x 16, wo beide nicht nebeneinander passen. Der Text steht in der Schrift
  20 x 36, wenn 23 Zeichen und die Schreibmarke ins Feld passen, sonst in
  16 x 28. Buchstaben, Ziffern und Zeichen stehen in der größten Schrift von 20 x 36,
  16 x 28, 12 x 24 und 10 x 20, deren Zeichenzelle mit 4px Rand je Seite auf
  eine Zeichentaste passt, sonst in 8 x 16; 20 x 36 braucht eine Taste
  von 28 x 44px und ist die Schrift jeder Tastatur, die das Panel öffnet.
  Die Worttasten (die untere Reihe, DEL, `ABC`, `abc`, `#+=`) teilen
  eine Schrift: die größte derselben Schriften, höchstens so groß wie die
  Zeichenschrift, in der alle mit 4px Rand je Seite auf ihre Taste passen;
  VERBERGEN zählt dabei wie ANZEIGEN, so ändert ein Tippen die Schrift
  nicht. Auf WI-FI nimmt die Tastatur den Inhalt über dem Alarmband,
  1008 x 484px, mit Tasten von 93 x 71px (14,0 x 10,7mm) und jedem Wort
  in 20 x 36; die Wörter der Passworttastatur stehen auf Deutsch in
  16 x 28, da `LEERZEICHEN` zwei Tasten von 192px hat. Die
  Namenstastaturen von SERVO, Tasten von 55 x 72px, zeigen ihre Wörter
  in 12 x 24, die Suchtastatur von ESC STICK, Tasten von 59 x 57px, in
  16 x 28. Die Namenstastatur von FILES, Tasten von 93 x 72px, zeigt
  jedes Wort in 20 x 36, die des Screenshot-Popups, Tasten von
  67 x 74px, in 16 x 28, auf Deutsch in 12 x 24. Beide haben einen
  Cursor und `<-` und `->` ([Die Tastatur für Namen](#die-tastatur-für-namen)).
  Die Tastatur des Texteditors hat keine Titelzeile, kein Feld
  und keine Ziffernreihe: 4 Tastenreihen, Tasten von 93 x 56px, alle
  Wörter in 20 x 36, `123` als weitere Worttaste
  ([Der Texteditor](#der-texteditor)).
- **Auswahlliste.** Ein Feld oder eine Zeile ab 56px Höhe zeigt den Text
  in der Schrift 20 x 36, 12px eingerückt, mit einem 11px breiten Winkel 28px
  vor dem rechten Rand. Ein niedrigeres zeigt ihn in 16 x 28, 10px
  eingerückt, mit einem 7px breiten Winkel 22px vor dem Rand. Ein Text,
  der in 20 x 36 nicht vor den Winkel passt, steht in 16 x 28:
  `DSHOT600 BIDIR` auf einem Feld von 292px. Jedes Feld und jede Zeile
  wählt für sich, die Zeilen einer Liste können sich also unterscheiden.
  Die Felder auf OUTPUTS sind niedriger als 56px.
- **Registerkarten.** Eine Registerkartenleiste ab 32px Höhe zeigt ihre Beschriftungen in der
  Schrift 10 x 20, wenn jede in der gezeigten Sprache mit 6px Rand je Seite
  auf ihre Registerkarte passt; sonst in 8 x 16. STAMM, USER, BENCH und
  MODELLE auf LOGS und die Segmente des PROG-PORT-Eintrags auf OUTPUTS stehen in 10 x 20. Die
  Streifen von SERVO und MOTOR & ESC sind 40px hoch und zeigen 10 x 20;
  der von SUPPLY ist 24px hoch und bleibt bei 8 x 16. Die Registerkarten von
  RECEIVER und BALANCE sind 150 x 48px groß und zeigen 10 x 20.
- **ZIEL-Zeile.** Eine Zeile ab 40px Höhe zeigt Beschriftung und Wert in
  10 x 20, mit 88px für die Beschriftung, und zählt die genannten Pins in
  Zellen von 10px. Eine niedrigere zeigt sie in 8 x 16 mit 64px für die
  Beschriftung und zählt in Zellen von 8px. SERVO und MOTOR & ESC zeichnen
  ihre 48px hoch.
- **Grafik.** Eine Grafik hält 1.024 Werte je Datenreihe, einen je Pixelspalte
  einer Grafik in Panelbreite: 51,2s bei 20 Werten je Sekunde.

Tastenraster enden auf jeder Seite 4px über dem Alarmband, bei y 492 des
Inhalts. Reicht die Fläche eines Tastenfelds oder einer Tastatur weiter,
füllt ihr Hintergrund die gesamte Fläche, die Tasten enden aber an dieser
Grenze. So verdeckt ein Alarm keine Taste.

Auf SERVO sind Tastenfeldtasten 145 x 88px und Tastaturtasten 55 x 72px
groß; auf SUPPLY sind Tastenfeldtasten 145 x 76px groß. Die Suchtastatur
von ESC STICK verwendet 59 x 57px, das Tastenfeld unter OPTIONEN auf
MOTOR & ESC 145 x 89px und das Tastenfeld der Blattzahl auf BALANCE und
auf MOTOR & ESC > WUCHTEN 242 x 72px.

## Die Fußleiste und die Optionsliste

Die Seiten unten enden in derselben Fußleiste: drei Felder von
328 x 48px bei x 10, 348 und 686, y 444 bis 492 des Inhalts (y 504 bis
552 des Panels), 4px über dem Alarmband bei y 556. Die Felder sind die
Spalten der SETUP-Leiste. Eine Seite mit Fußleiste hält ihre eigenen
Bedienelemente über y 436 des Inhalts.

| Seite | Mittleres Feld | OPTIONEN öffnet |
| --- | --- | --- |
| MOTOR & ESC | ARM / DISARM | die Liste der 8 Einstellungen für Motor, Akku und Gasausgang |
| SUPPLY | AUSGANG EIN / AUS | die Liste der Grenzen des Netzteils und der Anschlüsse des PD mini |
| ESC STICK, auf der Seite eines Profils, seinem Lauf und seinem Ergebnis | START n / ABBRECHEN / OK | die Liste des Netzteils und der 12 Timing-Einstellungen |
| IMU | 2s HALTEN: KALIBRIEREN | die Liste WIRELESS von SETUP beim Eintrag IMU |
| SERVO, ein Funktionsbildschirm | ARM / DISARM, 2s HALTEN: ARM + START / das Beenden des Laufs, oder n WERTE SCHREIBEN | die Liste der Funktion; leer auf einem Bildschirm ohne eine ([Einstellungen](#einstellungen)) |
| UPDATES | leer; UPDATE ABBRECHEN, solange ein abbrechbares Update läuft | die Liste mit Erinnerung, Versionen und Einzelne Updates |
| LOGS, auf der Dateiliste | leer | die Liste SD CARD von SETUP |
| FILES, auf den Bereichen | leer | die Liste SD CARD von SETUP |
| RECEIVER | der Zustand der Durchleitung; ARM / DISARM, solange sie ein ist | nichts: im Feld steht DURCHLEITUNG EIN / AUS |
| BALANCE | leer | nichts: das Feld bleibt leer |

Eine Liste aus SENSORS oder SD CARD von SETUP ist die von SETUP; ihr
Home-Feld führt zur Seite zurück, die sie geöffnet hat. WI-FI und
OUTPUTS haben keine Fußleiste.

| Feld | Inhalt |
| --- | --- |
| links | der Name der Seite in 12 x 24 und darunter in 10 x 20, was sie gerade ansteuert: `GPIO 0 DSHOT300`, `PD MINI TX GPIO 19 RX GPIO 18`, `SIMULIERT`; in der Warnfarbe, solange sie nichts ansteuert, `KEIN MOTOR-PIN` |
| Mitte | die eine 2s-Haltetaste der Seite: ARM / DISARM, AUSGANG EIN / AUS ([Halte-Tasten](#halte-tasten)) |
| rechts | OPTIONEN, eine neutrale Taste mit dem Schieberegler-Symbol von SETUP |

OPTIONEN öffnet die Optionsliste der Seite über dem ganzen Inhalt. Die
Kachel SETUP im Menü enthält die Einstellungen des ganzen Prüfstands,
OPTIONEN die eigenen dieser Seite. Die Liste öffnet nur, solange die Seite nichts ansteuert. MOTOR & ESC braucht einen
Prüfstand in SAFE ohne gehaltenes ARM, SUPPLY einen ausgeschalteten Ausgang
ohne unterwegs befindliches EIN, ESC STICK einen Prüfstand in SAFE ohne
Lauf, UPDATES keine laufende Suche, keinen laufenden Download und kein
laufendes Update. Sonst ist die Taste grau, und ein Tippen zeigt
`OPTIONEN nur bei SAFE. Schalte zuerst auf SAFE.`,
`OPTIONEN nur bei Ausgang aus. Schalte ihn zuerst aus.` oder
`OPTIONEN nur ohne laufende Suche, Download oder Update.` im Alarmband.
Wird ein Ausgang unter der offenen Liste aktiv, schließt sie.

Die Liste ist die Kategorieliste von SETUP ([Tasten und Liste](#tasten-und-liste)):

- Zeilen von 64px im Abstand von 70px; eine Überschrift von 34px im
  Abstand von 40px, ihr Name in der Akzentfarbe, daneben eine Zeile, wo
  die Seite eine liefert.
- `-` und `+` von 56 x 48px bei x 704 und 926; `<` und `>` bei einem
  Schalter und einer Auswahl. Eine Taste wirkt beim Loslassen. Gehalten
  wiederholt sie nach 0,45s mit 8 Schritten je Sekunde und 1,8s später mit
  30 je Sekunde.
- Ein Tippen auf den Wert einer Zahl öffnet das Tastenfeld über dem
  Inhalt, 1004 x 482px. OK übernimmt einen Wert im Bereich; die Seite kann
  den Bereich enger fassen, den Wert runden oder ihn mit Grund ablehnen.
- Ein Ziehen um mehr als 8px rollt und verstellt nichts. Die Rollleiste
  ist 12px breit bei x 1002.
- Eine Zeile, die die Seite sperrt, zeigt keine Tasten und nennt die
  Sperre in ihrer Hilfezeile in der Warnfarbe. Ein Druck darauf nennt die
  Sperre im Alarmband.

Die Leiste der Liste nimmt den Platz der Fußleiste ein:
`[Name] [Name ZURÜCKSETZEN] [SPEICHERN]`. Das linke Feld behält Name und
Ansteuerung der Seite, so bleibt der aktive Ausgang sichtbar. Name
ZURÜCKSETZEN setzt die Einstellungen der Liste auf ihre Vorgaben, keine
anderen. SPEICHERN fordert das Schreiben des ganzen Speichers an, wie auf
SETUP; die Liste selbst schreibt nichts.

| SPEICHERN zeigt | Farbe | Stand |
| --- | --- | --- |
| `GESPEICHERT` | neutral, ohne Wirkung | nichts ist ungeschrieben |
| `SPEICHERN` | cyan | eine Änderung ist ungeschrieben, oder FEHLER 40 (`STORE_OFF`) steht an; ein Tippen fordert das Schreiben an |
| `BEI STILLSTAND` | gelb | Schreiben ist angefordert und wartet auf einen Prüfstand in SAFE |
| `NICHT GESPEICHERT` | rote Schrift auf neutral | das letzte Schreiben wurde abgelehnt |

Das Home-Feld schließt zuerst das Tastenfeld, dann eine Auswahlliste,
dann die Liste. Ist eine Änderung ungeschrieben und kein Schreiben
angefordert, zeigt es zuerst die Warnung beim Verlassen
([Mit ungespeicherten Werten verlassen](#mit-ungespeicherten-werten-verlassen)):
BLEIBEN, VERWERFEN und SPEICHERN. VERWERFEN nimmt in ARMED keinen Druck
an. Ein Tippen auf das Home-Feld bei offener Warnung schließt die Warnung.

## Splash

![Der Splash](img/de/splash.png)

Der Splash füllt das Panel ohne Statusband. Der Name `rcbench` steht oben
mittig in der Schrift 20 x 36px bei doppelter Größe, auf einem 88px hohen
Feld in Akzentfarbe. Darunter steht die Unterzeile in 12 x 24px. Ab y 200
hat jeder Startschritt eine 40px hohe Zeile mit Name, Status (`OK`, `--`,
`!!` oder `..` während des Schritts) und Detail, alles in 12 x 24px.
Das Detail beginnt bei x 432 und wird nach 47 Zeichen abgeschnitten,
24px vor dem rechten Rand.

Jedes Subsystem meldet sein Startergebnis: Platine, Anzeige, Touch,
SD-Karte, Einstellungen, Verbindung und IOmcu. Die Platinenzeile zeigt die
Firmware-Version des Panels. Die IOmcu-Zeile zeigt dessen gemeldete
Protokoll- und Firmware-Version. Damit lassen sich Builds unterscheiden,
die dasselbe Protokoll verwenden.

Eine fehlende Karte oder ein unbrauchbarer NVS (nichtflüchtiger Speicher)
ist eine Warnung. Die SD-Kartenzeile zeigt `keine Karte`, `nicht FAT32/exFAT`
(FAT: File Allocation Table) oder `nicht lesbar`
([Das Format der SD-Karte](#das-format-der-sd-karte)). Ein nicht antwortender
Touch-Controller oder ein IOmcu mit anderer Major-Version des Protokolls
ist ein Fehler; der Prüfstand schaltet dann nicht auf ARMED.

Sobald alle Schritte ihr Ergebnis gemeldet haben, wartet der Splash 1,6s
und öffnet dann das Menü. Tippe, um die Wartezeit zu überspringen.

## Motor & ESC

![Motor und ESC](img/de/motor-plot.png)

MOTOR & ESC hat oben zwei Aufgaben: LIVE und PROGRAMMIEREN. Jede
Registerkarte ist 150 x 40px groß und beginnt bei y 8 des Inhalts; die
Seite darunter beginnt bei y 56. Die Menükachel öffnet immer LIVE. Tippe
auf eine Registerkarte, um die Aufgabe zu wechseln. Das fügt keine
Navigationsebene hinzu und lässt die gewählte LIVE-Ansicht GRAFIK oder
TABELLE unverändert. LOG UMBENENNEN steht auf LIVE und auf der Liste von
PROGRAMMIEREN in derselben Zeile, 180 x 40px von x 449 bis zum Rand der
linken Spalte bei x 629 ([LOG UMBENENNEN](#log-umbenennen)). GRAFIK,
110 x 40px ab x 331, steht links davon, sobald seit dem Einschalten ein
MOTOR-Log geschlossen wurde
([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)).

| Aufgabe | Die linke Spalte, 620px |
| --- | --- |
| LIVE | die Grafik oder die Tabelle über dem Gas |
| PROGRAMMIEREN | die Liste der ESC-Programmierverfahren; eine Zeile öffnet ihre Sitzung über den gesamten Inhalt ([Programmieren](#programmieren)) |

Die Fußleiste zeigt `[MOTOR & ESC] [ARM / DISARM] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)).
Ihr linkes Feld nennt Protokoll und Pins von ZIEL; OPTIONEN öffnet die 8
ESC-Einstellungen ([MOTOR & ESC, Optionen](#motor--esc-optionen)).

MOTOR & ESC hat wie SERVO zwei Spalten: links den 620px breiten
Aufgabenbereich, rechts eine 380px breite Leiste. So bleiben die Messwerte
von der Gasbedienung getrennt. Die Leiste zeigt von oben nach unten die
drei Temperaturen in einer Zeile bei y 12 des Inhalts,
`ESC 44°C  MOT --  MCU 38°C`, vier Messwertanzeigen (je 56px hoch mit
Ziffern in 32 x 44) und das Feld STEUERUNG. Es enthält eine Titelzeile mit
mAh und Wh des Laufs, die ZIEL-Zeile (48px) und SPITZENWERTE ZURÜCKSETZEN
(48px). Beide Spalten enden bei y 436 des Inhalts; die Gastasten enden
48px über ARM.

ARM belegt das mittlere Feld der Fußleiste, y 444 bis 492 des Inhalts,
x 348 bis 676. Es wirkt auf LIVE und auf der Liste von PROGRAMMIEREN. Eine
geöffnete Programmiersitzung verdeckt Leiste und Fußleiste. Der
eingeschaltete Drehknopf ändert auf LIVE das Gas
([der Knopf](#panel-der-drehknopf)). Auf PROGRAMMIEREN und über der
Optionsliste hat eine Drehung keine Wirkung.

Das Home-Feld führt eine Navigationsebene zurück:

| Von | Das Home-Feld führt zu |
| --- | --- |
| dem Tastenfeld über der Optionsliste | der Liste; der Wert bleibt unverändert |
| der Optionsliste | LIVE oder PROGRAMMIEREN, über die Warnung beim Verlassen, solange eine Änderung ungeschrieben ist |
| einer Sitzung auf PROGRAMMIEREN | eine Ebene höher in der Sitzung; von ihrer obersten Ebene zur Liste von PROGRAMMIEREN ([Programmieren](#programmieren)) |
| der Tastatur von LOG UMBENENNEN | LIVE oder der Liste von PROGRAMMIEREN; nichts wird umbenannt |
| LIVE oder der Liste von PROGRAMMIEREN | dem Menü; der Prüfstand schaltet auf SAFE |

### ZIEL nennt das Protokoll und die Pins

Das Feld STEUERUNG beginnt mit ZIEL: einer 88px breiten Beschriftung und
einem Wertefeld für 25 Zeichen. Es nennt Protokoll und Pins der
Gasansteuerung, etwa `GPIO 0 GPIO 1 DSHOT300`, auf dem rbmod-Carrier `J2-1,2 DSHOT300`. Diese Pins sind MOTOR PWM
oder einem DShot-Protokoll zugeordnet. Sie werden aus denselben Pages
unter SETUP > OUTPUTS ausgelesen, die die Gas-Rolle des IOmcu verwendet.
Die Pins erscheinen in ihrer Reihenfolge. Nicht passende Pins werden
gezählt: GPIO 0 bis GPIO 7 mit DSHOT300 ergeben
`GPIO 0 GPIO 1 +6 DSHOT300`.

Ein Programmierport mit FUNKTION DSHOT150, DSHOT300 oder DSHOT600 folgt
als `PORT n` auf die Pins und zählt mit, sofern der IOmcu seinen Pin hält.
Ein einzelner Port wird je nach Platz vollständig oder gekürzt angezeigt:
`GPIO 14 PROG-PORT 2 DSHOT300` (28 Zeichen), `GPIO 14 PORT 2 DSHOT300`
(23 Zeichen) im 25-Zeichen-Feld von STEUERUNG oder `PORT 2 DSHOT300` in
einem kürzeren Feld.

| ZIEL lautet | Bedingung |
| --- | --- |
| `GPIO 0 GPIO 1 DSHOT300` | ein Protokoll treibt jeden Gas-Pin |
| `GPIO 0 GPIO 4 GEMISCHT` | die Gas-Pins laufen mit zwei oder mehr Protokollen, oder einer davon mit einer Rate, die kein Protokoll von OUTPUTS hat |
| `GPIO 0 GPIO 1` | jeder Gas-Pin läuft mit einer Rate, die kein Protokoll von OUTPUTS hat |
| `KEIN MOTOR-PIN` | die Zuordnung ist ausgelesen und weder ein Pin noch ein Programmierport ist als Motor zugeordnet; Warnfarbe |
| `NICHT AUSGELESEN` | keine Zuordnung wurde ausgelesen: die Verbindung fehlt, die Pages ließen sich nicht lesen, oder für die Platine gibt es keine Pin-Belegung; Warnfarbe |

Mit DShot-Programmierports:

| ZIEL lautet | Bedingung |
| --- | --- |
| `GPIO 14 PORT 2 DSHOT300` | ein DSHOT300-Programmierport an GPIO 14 treibt das Gas, und kein Pin ist als Motor zugeordnet |
| `GPIO 0 PORT 2 DSHOT300` | GPIO 0 als DSHOT300 zugeordnet und ein DSHOT300-Port |
| `GPIO 0 PORT 2 GEMISCHT` | die Pins und die Ports laufen mit verschiedenen Raten, oder die Pins mit einer Rate, die kein Protokoll des Katalogs hat |

![ZIEL nennt PROG-PORT 2 als DSHOT300](img/de/motor-port.png)

Das Gas lässt sich auch in den beiden Warnzuständen bewegen. ARM schaltet
die gesamte Ausgangsgruppe auf ARMED, nicht nur die hier genannten Pins.

Tippe auf ZIEL, um [OUTPUTS](#outputs) zu öffnen. Die Seite zeigt das den
Gas-Pins zugeordnete Protokoll, den Eintrag PROG-PORT bei alleiniger
Gasansteuerung durch einen DShot-Programmierport oder die Übersicht bei
mehreren oder unbekannten Protokollen. Das Verlassen von MOTOR & ESC
schaltet den Prüfstand auf SAFE.

Das Home-Feld auf OUTPUTS führt zur Aufgabe zurück, auf der du ZIEL
angetippt hast. Öffnest du zwischendurch eine andere Seite, beginnt der
nächste Aufruf von MOTOR & ESC wie über die Menükachel auf LIVE. ZIEL ist
in folgenden Fällen grau und nimmt keinen Druck an:

| Bedingung | Grund |
| --- | --- |
| ARMED, eine unbeantwortete ARM- oder DISARM-Anfrage | eine Zuordnung ändert die angesteuerten Pins |
| ARM gehalten | der Druck gehört ARM |
| die [Servoprogrammierung](ServoProgrammer-de.md) hält einen Port | ARM ist aus demselben Grund gesperrt |

### MOTOR & ESC am Servo Modul

Motoren können an den Ausgängen S1 bis S9 eines Servo Modul(9x)
(Platine 4) laufen. Ordne sie auf [OUTPUTS](#outputs), Platine
`SERVO MODUL`, als DShot, bidirektionales DShot, MOTOR PWM oder einen
DShot-Programmierport zu. ZIEL nennt sie dann als `MODUL S3`, und ein
Tippen auf ZIEL öffnet OUTPUTS auf der Platine des Moduls. Die Gasausgänge
des Moduls liest das Panel aus den Pages OUTPUTS, CHAN_CFG und PROG seines
IOmcu nach den Regeln, die das Modul selbst anwendet: die Ausgänge, die
das Panel nennt, sind die, die das Modul nimmt.

| ZIEL lautet | Bedingung |
| --- | --- |
| `MODUL S3` | S3 des Moduls ist ein Gasausgang, und kein Pin und kein Port des IOmcu des Prüfstands |
| `MODUL S3 MODUL S5` | zwei Ausgänge des Moduls; so viele wie passen, dann `+N` |
| `GPIO 0 MODUL S3` in Warnfarbe | Gasausgänge auf beiden Platinen: ARM wird abgelehnt |

ARM schaltet zuerst das Modul auf ARMED, dann den IOmcu des Prüfstands, wie
jeder Lauf mit dem Modul ([Sicherheit, Zwei IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)):
das Band zeigt `AM MODUL HALTEN`, bei eingeschalteter Schiene des Moduls
`MODUL SCHIENE EIN`, bis die Karte des Moduls 2s auf seinem
Bildschirm gehalten wurde, binnen 10s, dann `ARMED MOTOR + MODUL`. Das
Modul ist nur für die Gasrolle ARMED, der IOmcu des Prüfstands für seine
Gasrolle wie in jedem Lauf von MOTOR & ESC. Schiene und Ports des Moduls
schaltet ARM nicht. Der IOmcu des Moduls bildet die Drehzahl aus
bidirektionalem DShot mit der Polzahl des Motors, wie der des Prüfstands:
das Panel schreibt sie über den Seitentunnel auf jeder Verbindung, bei
jeder Änderung, solange der Lauf nicht treibt, und erneut 1000ms nach
einem nicht bestätigten Write. Leerlauf- und Vollgaspuls schreibt es ebenso
in jeden Kanal mit Gasrolle der CHAN_CFG-Pages des Moduls, solange der
Snapshot einen zeigt, der sie nicht hält, erneut 1000ms nach seinem
letzten Write. Ein Neustart des IOmcu des Moduls bei stehender Verbindung
setzt seine Polzahl auf 0 zurück: das Panel liest alle 500ms die Laufzeit
des IOmcu, nimmt eine Laufzeit, die mehr als 500ms hinter der letzten plus
der Zeit zwischen den Lesungen liegt, als Neustart, schreibt dann die
Polzahl erneut und beurteilt die Endpunkte erst aus einem
Snapshot-Durchlauf, der danach begann. Der Endpunkt-Write und ein
Zuordnungs-Write von OUTPUTS laufen nie auf einer Lesung: solange der
Endpunkt-Write unterwegs ist, wird ein Tippen auf das Raster des Moduls
abgelehnt, und die Endpunkte werden nur aus einem Snapshot-Durchlauf
beurteilt und geschrieben, der nach dem Ende des letzten Zuordnungs-Writes
begann. ARM braucht eine Laufzeit-Lesung,
die jünger als 1000ms ist; ein Neustart in den letzten 500ms vor dem
Halten kann unbemerkt bleiben. ARM wird ohne einen Write aus diesen Gründen
abgelehnt, in dieser Reihenfolge:

| Bandzeile | Bedingung |
| --- | --- |
| `KEIN ARM: MOTORAUSGÄNGE SEIT DEM DRUCK GEÄNDERT. SIEH ZIEL AN, DANN HALTE ARM` | die geltenden Gasausgänge des Prüfstands oder des Moduls sind nicht die, die ZIEL beim Druck auf ARM zeigte; die des Moduls gelten als weg, wenn sein Snapshot 2500ms alt ist. Das ARM geht an keine Platine |
| `KEIN ARM: DER LINK ZUM SERVO MODUL HAT KEINEN BOND: KOPPLE ZUERST DAS SERVO MODUL` | der Link zum Modul hat keinen Bond ([Nodes-servo, Bonding](Nodes-servo-de.md#bonding)) |
| `KEIN ARM: MOTORPINS AM PRÜFSTAND UND AM SERVO MODUL. LASS AUF OUTPUTS NUR EINE PLATINE` | Gasausgänge am IOmcu des Prüfstands und am Modul |
| `KEIN ARM: DIESER LAUF BRAUCHT EIN SERVO MODUL(9x). BINDE EINS UNTER WIRELESS IM SETUP` | der IOmcu des Moduls ist nicht Platine 4 |
| `NOCH KEIN ARM: SERVO MODUL HAT DIE POLZAHL NICHT ÜBERNOMMEN. WARTE, DANN HALTE ARM` | der IOmcu des Moduls hat die Polzahl von MOTOR & ESC auf dieser Verbindung nicht bestätigt |
| `NOCH KEIN ARM: SERVO MODUL FEHLEN LEERLAUF- UND VOLLGASPULS. WARTE, DANN HALTE ARM` | der Snapshot zeigt einen Kanal mit Gasrolle im CHAN_CFG des Moduls (und CHAN_CFG_HI ab Protokoll 4.41), dessen Bereich nicht Leerlaufpuls bis Vollpuls ist |
| `NOCH KEIN ARM: SCHIENE DES SERVO MODULS NICHT AUSGELESEN. WARTE, DANN HALTE ARM` | kein Schienenpaket vom Modul binnen 500ms |
| `KEIN ARM: EIN BEC SPEIST EINEN MOTORAUSGANG DES SERVO MODULS. TRENNE DIE PLUSADER DES BEC` | das Schienenpaket meldet ein BEC an einem Ausgang des Laufs |
| `KEIN ARM: KEINE INA228-MESSWERTE VOM SERVO MODUL. PRÜFE DIE KABEL DES INA228 AM MODUL` | INA228-QUELLE ist SERVO MODUL, und die BENCH-Page des Moduls hat keine Spannungs- und Strommessung seines INA228 (`SENSED` gesetzt), die 99ms alt oder jünger ist, oder kein Übersteuerungsbit seines INA228 (SENSE-FLAGS), das 99ms alt oder jünger ist; die Telemetrie des ESC zählt nicht |

Vom angenommenen ARM bis zu seinem Ende behält der Lauf die Ausgänge, für
die es angenommen wurde: ZIEL zeigt sie, und ein veralteter Snapshot des
Moduls ändert sie nicht. Ab dem ARMED des Moduls sendet das Panel ihm alle
50ms ein Gas, 0 bis auch der Prüfstand ARMED ist
([Nodes-servo, Der Motorlauf des Panels](Nodes-servo-de.md#der-motorlauf-des-panels)).
Ein Lauf beginnt bei 0: das Gas zählt, sobald das Modul eine 0 genommen
hat, die erste BENCH-Page des Laufs kam und der Regler nach beidem auf 0%
stand. Ein Regler, der vorher angehoben wurde oder während 150ms lang kein
Gas das Modul erreichte, startet keinen Motor; das Band zeigt `DER MOTOR BLEIBT BEI 0: DAS SERVO MODUL FOLGTE NICHT. STELLE ZUERST DAS GAS AUF 0`. Die
Knüppelstellung von ESC STICK am Beginn des Laufs zählt ohne den Regler und
ohne die Page: sie folgt der 0 des Moduls, und die Versorgung des Laufs ist
noch aus. Nach einer Lücke von 150ms zeigt sein Band `ESC STICK: KNÜPPEL BLEIBT BEI 0, DAS SERVO MODUL FOLGTE NICHT: STARTE DEN LAUF NEU`. Ein
am Modul gedrücktes AUS, das den Ausgang des Motors betrifft, stellt das Gas bis
zum nächsten ARM auf 0 ([Ein AUS am Modul](Nodes-servo-de.md#ein-aus-am-modul)).

Diese Fälle beenden den Lauf als Fehler, STOP gesetzt und alle Ausgänge
aus, auch vor ARMED:

| Bandzeile | Bedingung |
| --- | --- |
| `MOTORPINS DES MODULS BEI ARM GEÄNDERT: PRÜFE OUTPUTS. DRÜCKE STOP, HALTE IHN 2s, DANN ARM` | vor der ersten BENCH-Page des Laufs: die Ausgänge des Moduls lesen sich anders als die des Laufs; oder sie werden nicht gelesen (der Snapshot 2500ms alt, oder eine Page davon fehlt), sofort, solange das Modul ARMED ist, nach 1500ms, solange seine Karte wartet |
| `SERVO MODUL LEHNTE DAS GAS AB: ALLES AUS. DRÜCKE STOP, HALTE IHN 2s, DANN ARM` | das Modul nennt ein abgelehntes SRV_THR des Laufs |

STOP sendet SRV_STOP und danach sofort THROTTLE 0. Ohne THROTTLE schreibt
das Modul bei 150ms 0 und hält es; das Panel nimmt das Halten als Fehler.
Ohne KEEPALIVE schaltet das Modul bei 300ms auf SAFE. Jeder Fehler beendet
den Lauf mit allen Ausgängen aus, auch denen des Moduls.

Gas und BENCH-Page gehen nur über einen Link mit Bond; das Modul lehnt
SRV_THR, SRV_SUB und SRV_STALL von einem Link ohne Bond ab. Endet der
Bond im Lauf, ab dem angenommenen ARM, ist das ein Fehler: ab diesem Durchlauf
geht kein THROTTLE mehr, der STOP des Panels wird gesetzt, SRV_STOP geht
und alle Ausgänge werden ausgeschaltet; das Band zeigt `BOND ZUM SERVO MODUL VERLOREN: ALLES AUS. DRÜCKE STOP, HALTE IHN 2s, DANN KOPPLE ES NEU`.
Die eigene Regel des Moduls schreibt 150ms nach dem letzten THROTTLE 0,
innerhalb der 300ms des KEEPALIVE.

Die BENCH-Page des Moduls kommt alle 50ms, solange die Motoren am Modul
liegen. Sie liefert die Drehzahl, ihre Spitze und die Temperaturen des
ESC; mit INA228-QUELLE `SERVO MODUL` (SETUP > WIRELESS, nur bei SAFE
einstellbar) auch Spannung, Strom und Leistung, und die Quellspalte des
Logs lautet `node`; ein Lauf am IOmcu des Prüfstands liest mit
SERVO MODUL dessen INA228. Eine Page, die 200ms alt ist, zeigt Drehzahl, Spannung
und Strom als `--`; ab 2000ms auch die Temperaturen. Mit QUELLE
SERVO MODUL ist CLIPPED das des INA228 des Moduls, aus seinen SENSE-FLAGS
alle 50ms; ohne dieses Bit, 199ms alt oder jünger, zeigen Spannung, Strom
und Leistung `--`. Während der Lauf
treibt, kommt die erste Page binnen 1000ms nach dem ARMED des Moduls; eine Lücke von
200ms wird einmal in 10s überbrückt; eine zweite Lücke binnen 10s oder
eine Lücke von 300ms beendet den Lauf als Fehler mit der Bandzeile
`MOTORMESSWERTE DES MODULS BLIEBEN AUS: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN ARM`.

[ESC STICK](#esc-stick) an einem Ausgang des Moduls zählt die Pieptöne des
ESC nur aus dem INA228 des Moduls, eine Strommessung je Page von 50ms;
RUN wird mit `KEINE PIEPTONQUELLE` abgelehnt, solange INA228-QUELLE nicht
SERVO MODUL ist oder binnen 200ms keine Page mit Spannung und Strom des
INA228 des Moduls (`SENSED` gesetzt) kam. Solange die ARM-Karte des
Moduls wartet, wartet ARMING auf die 11000ms des Paars; seine 3000ms
zählen ab der Antwort der Karte, und eine aufgegebene oder abgelehnte
Karte beendet den Lauf sofort mit `WEITERHIN SAFE`. Ob eine Page
von 50ms jeden Piepton von 128ms erfasst, ist nicht bekannt.

Aktuelle Einschränkungen: die Pages des Moduls werden nur auf einer
Verbindung gelesen, die einen Halt auf der Karte des Moduls nahm (ARM
oder seine Annahmekarte), und die BENCH-Page wird vorher abgelehnt: bis
dahin nennt ZIEL keinen Ausgang des Moduls, und die INA228-Messung, die
ARM mit QUELLE SERVO MODUL braucht, kann nicht kommen. Jeder Gasausgang des
Moduls bekommt das eine THROTTLE.

### Der Plot zeigt einen Lauf

![Motor und ESC, Telemetrie angehalten](img/de/motor-held.png)

Die Grafik zeichnet einen Lauf auf. Sie läuft nur in ARMED: Der Wechsel
auf ARMED löscht sie, der Wechsel auf SAFE hält sie an. Während der
Aufzeichnung steht `TELEMETRIE LIVE` über der Grafik, beim angehaltenen
Lauf `LETZTE TELEMETRIE`. Vor dem ersten ARM steht dort
`TELEMETRIE INAKTIV` und in der Grafik `Noch kein Lauf aufgezeichnet.`
Die rechte Achsenbeschriftung zeigt während der Aufzeichnung `JETZT`,
am Ende eines angehaltenen Laufs `ENDE`. Beide Zeitbeschriftungen, `JETZT`
oder `ENDE` und die Spanne links, liegen auf dem Hintergrund der Grafik,
2px um ihre Zeichen: Eine Kurve am unteren Rand läuft unter ihnen. Messwertanzeigen, TABELLE,
Summen und Temperaturleiste werden in ARMED und SAFE laufend aktualisiert.

Die Grafik ist 600 x 184px groß. Bei 20 Abtastungen pro Sekunde decken ihre
600 Spalten 30,0s ab. Bei längeren Läufen zeigt sie die letzten 30,0s;
der frühere Verlauf bleibt in der CSV-Datei.

Die Kurve endet beim Wechsel auf SAFE, auch wenn der Motor danach noch
ausläuft. SAFE fordert 0% Gas an. Das Auslaufen der Luftschraube ist in
den laufenden Messwertanzeigen sichtbar, nicht in der Grafik oder der
CSV-Datei; diese schließt ebenfalls beim Wechsel auf SAFE.

Der Wechsel auf ARMED löscht die Grafik. Das Lösen eines gesetzten
STOP lässt den Prüfstand SAFE; die Kurve des gestoppten Laufs bleibt daher
bis zum nächsten ARM erhalten. Jeder Wechsel auf ARMED beginnt eine
CSV-Datei, die LOGS darstellen kann.


Auf LIVE stehen unter dem Titel des Telemetriefelds GRAFIK, TABELLE und
WUCHTEN, drei Registerkarten in 254 x 40px. Daneben erscheinen Abfragerate und
CAN-Fehlerstand, `20Hz   CAN-FEHLERSTAND 0`: der Empfangs- und der
Sendefehlerzähler des CAN-Controllers im IOmcu zusammen, 0 bis 510. Fehlerhafte
Frames erhöhen ihn, gute senken ihn; er zählt also nicht die Fehler seit dem
Start. Hat der IOmcu seit dem Einschalten
Verbindungsframes abgelehnt, zeigt die Zeile darunter bei bestehender
Verbindung die Anzahl in 8 x 16: `Abgelehnte Verbindungsframes: 37`.
Ein IOmcu vor Protokoll 4.21 sendet keine Anzahl; die Zeile zeigt dann keine
([Abgelehnte Frames](Link-de.md#abgelehnte-frames)).

Die drei Temperaturen stehen bei jeder Aufgabe über der rechten Leiste.
ESC und MOT stammen von der BENCH-Page. MCU ist die Chiptemperatur des
ESP32-P4 auf der Displayplatine, nicht die Temperatur des IOmcu.

![MOTOR & ESC mit 37 abgelehnten Link-Frames](img/de/motor-refused.png)

Das Gas folgt der Strecke, die der Finger zurücklegt, ausgehend vom
aktuellen Wert. Ein Druck auf die Reglerbahn sendet keinen Befehl, auch
nicht an ihrem Ende. Eine Ziehbewegung über die gesamte Bahn fordert den
ganzen Bereich an; der Pin folgt ohne Rampe. `-1` und `+1` an den Enden
ändern das Gas um einen Prozentpunkt.

Das Gas lässt sich nur in ARMED ändern:

| Bedienelement | SAFE | ARMED |
| --- | --- | --- |
| Die Reglerbahn | abgelehnt: kein Befehl, Schieberegler und Anzeige bleiben; gedimmt gezeichnet | bewegt das Gas um den Weg des Fingers |
| `-1`, `+1` | abgelehnt; gedimmt gezeichnet | schalten um einen Prozentpunkt |
| Drehknopf | abgelehnt; die Drehung wird nicht gespeichert | bewegt das Gas von seinem Wert aus |
| ARM | schaltet nach seinem Halten von 2s die Gas-Ausgänge auf ARMED; gesperrt gezeichnet und ohne Wirkung, solange die [Servoprogrammierung](ServoProgrammer-de.md) einen Port hält | schaltet bei einem Tipp auf SAFE |
| SPITZENWERTE ZURÜCKSETZEN | setzt die Spitzen zurück | setzt die Spitzen zurück |
| GRAFIK, TABELLE | wechseln die Ansicht von LIVE | wechseln die Ansicht von LIVE |

In SAFE steht unter der Reglerbahn `ZUERST ARM`. Die Gasbedienung bleibt
gesperrt, bis der Prüfstand ARMED meldet, auch zwischen dem Ende der
ARM-Haltegeste und dieser Meldung. Die Sperre beginnt ebenfalls sofort,
wenn die Seite DISARM anfordert (durch Antippen oder Verlassen) oder STOP
bei ARMED gedrückt wird. Sie bleibt bestehen, solange die SAFE-Meldung
des Prüfstands aussteht.

Jeder Wechsel auf SAFE setzt das Gas auf 0%: DISARM, STOP,
Verbindungsverlust, ein nicht antwortender Touch-Controller oder das
Verlassen der Seite. Regler, Anzeige und `-1`/`+1` bleiben bis zum nächsten
ARM bei 0,0%. Das erste `+1` oder eine erste Knopfdrehung um 1% fordert
danach 1,0% an. Auch ein Stick-Lauf unter PROGRAMMIEREN beginnt bei 0%,
obwohl er ohne Halten der ARM-Taste auf ARMED schaltet.

Eine von der Seite angeforderte, aber beim Wechsel auf SAFE noch nicht
vom Panel gesendete Gasvorgabe wird verworfen. Liegt bei einem Wechsel
auf ARMED oder SAFE ein Finger auf der Reglerbahn, kann er nichts ändern.
Hebe ihn ab und setze ihn erneut auf.

Halte ARM 2s. Die Füllung wechselt dabei von Grün nach Gefahrenrot. Am Ende
des Farbwechsels schaltet der Prüfstand auf ARMED. Früheres Loslassen
bricht die Haltegeste ab; das Loslassen selbst schaltet nie auf ARMED.

Der Finger muss während der gesamten Haltegeste auf ARM bleiben.
Herausgleiten bricht sie ab; Zurückgleiten setzt sie nicht fort. Hebe den
Finger ab und drücke erneut, um eine neue Haltegeste zu beginnen. Ein
Wechsel auf SAFE beendet auch eine noch gehaltene Berührung. So kann die
zum Anhalten verwendete Berührung den Prüfstand nicht 2s später erneut
auf ARMED schalten.

Sobald das Halten vollständig ist, blitzt die ganze Taste zweimal in der
Folge Weiß, Schwarz, Rot auf, 50ms je Farbe ([Das Aufblitzen](#das-aufblitzen)). In ARMED bleibt
sie gefahrenrot und dient als DISARM. DISARM wirkt sofort beim Aufsetzen,
ohne Halten oder Warten auf das Loslassen. DISARM und STOP halten den
Ausgang ohne Rampe an. SPITZENWERTE ZURÜCKSETZEN löscht die Spitzenmarken
und lässt die laufenden Messwerte unverändert.

### WIRK. ist eine Schätzung

Die Kopfzeile des Telemetriefelds zeigt Nenn-kV, die gemessenen Umdrehungen
pro Minute und Volt sowie WIRK.: gemessene rpm/V geteilt durch Nenn-kV.

Die Klemmenspannung teilt sich in den ohmschen Spannungsabfall und die
Gegen-EMK (elektromotorische Kraft) auf. Unter Last entsprechen rpm/V der
Nenn-kV multipliziert mit dem Spannungsanteil an der Gegen-EMK. Dieser
Anteil entspricht auch dem Anteil der Eingangsleistung, der in mechanische
Leistung umgesetzt wird. Bei einem idealen Motor ist das Verhältnis daher
der Umsetzungswirkungsgrad.

Die angezeigte Zahl entspricht diesem idealen Wirkungsgrad aus drei
Gründen nicht. Deshalb heißt sie WIRK. und nicht Wirkungsgrad:

- Sie erfasst nur die Kupferverluste (I hoch 2 mal R). Eisenverluste, Reibung
  und Luftwiderstand fallen auf die mechanische Seite der Aufteilung, also ist
  die Zahl eine obere Schranke des Wellenwirkungsgrads und nicht sein Wert.
- Der Prüfstand misst die Akkuspannung, nicht die Klemmen des Motors, also
  stecken die Durchlass- und Schaltverluste des ESC in der Zahl. Sie
  beschreibt den Antriebsstrang; ein Vergleich mit einem Motordatenblatt
  vergleicht zwei verschiedene Dinge.
- Sie ist nur so gut wie die Nenn-kV. Ein Fehler dort geht direkt in den
  Prozentwert, und ein Wert über 100% bedeutet, dass die Nennangabe falsch
  ist; die Anzeige zeigt das, statt es zu verbergen, begrenzt auf 199%.

Es gilt die Einstellung `Nenn-kV` mit dem Standardwert null: kein ESC meldet
dem Prüfstand seine. Eine geschätzte kV kann einen plausiblen, aber
falschen Prozentwert ergeben. Ohne eingetragene kV bleibt das Feld leer
und zeigt keinen Prozentwert. Gemessene rpm/V erscheinen unabhängig davon,
weil sie nicht von der Nenn-kV abhängen.

SIMULATION steht quer über der Anzeige, solange kein IOmcu antwortet und
das Panel sein Modell berechnet. Sobald ein IOmcu antwortet, verschwindet
das Wasserzeichen. Die Anzeige verwendet dann dessen Messwerte: Drehzahl
über bidirektionales DShot und Sensorwerte, soweit Messhardware bestückt
ist. Für eine nicht gemessene Größe bleibt das Feld leer.

SETUP > PANEL > Demo-Modus, standardmäßig AUS, blendet das Wasserzeichen
SIMULATION aus und sonst nichts: Das Band zeigt weiter SIM, die Kacheln zeigen
weiter SIMULIERT, und jede andere Angabe, dass Werte simuliert sind, bleibt.
Die Änderung zeigt sich im nächsten Bild. Antwortet ein IOmcu, wird kein
Wasserzeichen gezeichnet; die Einstellung ändert an einem echten Prüfstand
also nichts.

### TABELLE, und was der ESC meldet

![Die TABELLE-Seite mit einem INA228 als Quelle](img/de/motor-table.png)

TABELLE zeigt vier Kanäle mit je einem Extremwert. Ein Kanal ohne Messwert
zeigt `--`.

Die Drehzahl reicht bis 65.535rpm, die Obergrenze des Registers im IOmcu.
Eine Drehzahl darüber steht als `>65535` auf der Karte und in TABELLE,
ebenso eine Spitze darüber. Eine Spitze von genau 65.535rpm steht als
65535. Ein IOmcu mit Link-Protokoll 4.39 oder älter (Firmware 0.23.15 oder
älter) markiert seine Spitze nicht: Eine Spitze über 65.535rpm steht als
65535. Der Plot zeichnet eine Drehzahl über der Obergrenze bei 65.535rpm.
rpm/V zeigt keine Drehzahl, solange sie über der Obergrenze liegt.
Derzeitige Einschränkungen: LIVE_MOTOR des Dial hat kein Bit für eine
Drehzahl über der Obergrenze, also zeigt das Dial keine Drehzahl, solange
sie über 65.535rpm liegt. Im Modus ohne Index nimmt das Auswuchtmodul die
Drehzahl des Prüfstands als RPM, 1 bis 60.000rpm: Solange die Drehzahl
über 65.535rpm liegt, sendet das Panel ihm 0, was das Modul zum Index
zurückbringt, und von 60.000 bis 65.535rpm sendet es 60.000.

Ist der INA228 unter SETUP > SENSORS eingeschaltet und antwortet er
(BENCH-Flag Bit 5), liefert er Spannung, Strom und Leistung. Angezeigt
werden die Mittelwerte des letzten 50ms-Fensters des IOmcu, ausgelesen mit
20Hz. Die Spitzen des Laufs stammen aus seinen Abtastungen mit 500Hz.
Die Kopfzeile nennt `INA228` und ergänzt `ÜBERSTEUERT`, wenn der Strom im
letzten Fenster oder seit ARM das Ende des Messbereichs erreicht hat.
Strom und Leistung beziehungsweise ihre Spitzen sind dann Grenzwerte,
keine genauen Messwerte.

Unter den Kanälen zeigt `ESC MELDET` Telemetriespannung und -strom des ESC
aus der SENSE-Page. `Abw.` ist der ESC-Wert minus INA228-Wert. Meldet ein
ESC einen Strom, den er nicht misst, kann die Abweichung so groß wie der
Messwert sein. Antwortet der INA228 während eines Laufs nicht weiter,
bleiben Spannung, Strom und Leistung bis zum Laufende leer. Die Anzeige
wechselt nicht zur ESC-Telemetrie. Die gemessenen Spitzen des Laufs bleiben
hier und in der rechten Leiste sichtbar. Ohne INA228 zeigen die Kanäle
ESC-Telemetrie; `ESC MELDET` ist ausgeblendet.

Solange BENCH-Flag Bit 6 gesetzt ist, stammen die mAh- und Wh-Summen im
Feld STEUERUNG vom INA228. Er summiert Ladung und Energie seit ARM bei
jeder Wandlung und meldet sie in Schritten von 0,01mAh und 0,01Wh. Beim
ARM entfernt der IOmcu die Summen des vorherigen Laufs und Bit 6 aus der
BENCH-Page. Das Panel berechnet außerdem die ersten 100ms selbst. Dadurch
kann eine vor ARM erstellte Page keine alten Summen in den neuen Lauf
übertragen.

Ohne Bit 6 berechnet das Panel beide Summen aus angezeigtem Strom und
angezeigter Leistung. Fällt der INA228 während des Laufs aus, zählt das
Panel ab seiner letzten Summe weiter, ohne sie zurückzusetzen.

Die CSV-Datei enthält Zeilen nur für Abtastungen des Panels:

- Bei bestehender Verbindung ist eine Abtastung eine beantwortete
  Leseanfrage der BENCH-Page. Das Panel fragt alle 50ms ab. Hinzu kommen
  der 5ms-Durchlauf der Control-Task, der die Freigabe prüft, und dessen
  Datenaustausch. Auf einem Prüfstand ergaben sich im Mittel 52,9ms,
  etwa 19 Zeilen pro Sekunde. Andere Prüfstände sind nicht gemessen.
- Ohne Verbindung ist eine Abtastung ein Modellschritt, alle 50ms.
- Jede Abtastung ergibt eine Zeile. Beim Auslesen des INA3221-Fensterrings
  (IOmcu-Protokoll 4.11, CH1 eingeschaltet) schreibt eine Abfrage mit
  mehreren 50ms-Fenstern je eine Zeile pro Fenster. Diese Zeilen tragen
  dieselbe `time`. Die eigentliche Abtastung steht in der letzten Zeile
  mit dem neuesten Fenster; vorherige Zeilen enthalten nur `window` und
  Kanalspalten. Bei einem Abfrageintervall von 53ms schreibt eine von
  17 Abfragen zwei Zeilen.
- Es gibt keine weitere Bedingung für eine Zeile. Nimmt die
  Kartenwarteschlange sie nicht auf, wird sie verworfen und gezählt.
  Das Band meldet verworfene Zeilen am Laufende (siehe [Logs](#logs)).

`time` ist die seit ARM verstrichene Zeit in Sekunden, geschrieben auf
1ms. Sie ist kein Zeilenzähler: Die erste Zeile beginnt nicht bei 0.
Fehlende Abtastungen oder verworfene Zeilen hinterlassen einen entsprechend
langen Zeitsprung. In den ersten 4,5h eines Laufs beträgt die Auflösung
1ms, bis 9,1h beträgt sie 2ms.

Eine Datei von Firmware 0.15.0 oder älter weicht in zwei Punkten ab. Nach
einem Servobefehl fehlen Zeilen über Strecken von bis zu 30s, und
`time` läuft nur mit einer geschriebenen Zeile weiter, endet also vor der
Länge des Laufs und zeigt keine Lücke. In einer solchen Datei geben die
`window`-Nummern im Abstand von 50ms den Abstand der Zeilen an, solange der
INA3221 eingeschaltet ist.


```
time (s);voltage (V);current (A);power (W);rpm (rpm);throttle (%);esc (C);motor (C);charge (mAh);energy (Wh);ina voltage (V);ina current (A);esc current (A);window;ch1 current (A);ch1 max (A);ch1 voltage (V);ch2 current (A);ch2 max (A);ch2 voltage (V);ch3 current (A);ch3 max (A);ch3 voltage (V);source;event;info
```

In MOTOR-Dateien entsprechen `voltage`, `current` und `power` der Anzeige
auf MOTOR & ESC.

`throttle` ist das Gas, das das Panel zum Zeitpunkt der Abtastung
vorgibt, 0 bis 100%, geschrieben auf 0,1%. Für PWM- und DShot-Ausgänge ist
es derselbe Wert:

- In einer `measured`-Zeile ist es das THROTTLE, das beim IOmcu gilt,
  als das Panel die Abtastung liest, in Schritten von 0,01%: das letzte,
  das der IOmcu bestätigt hat. Der IOmcu gibt es ohne Rampengrenze aus.
  Ein Gas, das das Panel nach diesem Lesen in derselben Abfrage schreibt,
  steht in der nächsten Zeile. Ein Schreiben, das der IOmcu ablehnt oder
  nicht beantwortet, ändert nichts. Ein Schreiben von ARM = 0, etwa nach
  STOP, setzt 0. Die Verzögerung vom Schreiben bis zum Pin ist nicht
  gemessen. Einen Failsafe, den der IOmcu ohne Schreiben selbst einnimmt,
  sieht das Panel nicht.
- In einer `model`-Zeile ist es das Gas, mit dem das Modell läuft: der
  Befehl nach der Rampengrenze.
- Solange der Motor nicht ARMED ist, steht 0.0 darin.
- Eine Zeile, die nur ein Fenster hält, hat die Zelle leer.

`rpm` enthält `>65535` in einer Zeile, deren Drehzahl über 65.535rpm liegt,
der Obergrenze des Registers im IOmcu. Die Datei behält die Markierung,
damit ein Leser außerhalb der Bench eine Grenze von einem Messwert
unterscheidet. LOGS liest eine Zelle, die mit `>` beginnt, als die Zahl
dahinter: Die Spalte bleibt eine Zahlenspalte, und die Kurve läuft in
diesen Zeilen bei 65.535rpm. LOGS zeichnet für solche Zeilen keine
Markierung an die Kurve oder in den Bereich der Spalte.

Eine MOTOR-Datei ohne `throttle` hat `esc` direkt nach `rpm`, und LOGS
liest sie. In beiden Formen wählt LOGS die ersten 4 Zahlenspalten. Mit
gemessener rpm sind das `voltage`, `current`, `power` und `rpm`. Ohne
rpm-Telemetrie, etwa von einem PWM-ESC, ist `throttle` in einer Datei mit
dieser Spalte die vierte.

Eine durch ARM auf SERVO begonnene SERVO-Datei hat keine Spalte
`throttle`: Dieses ARM schaltet keinen Motor. Vor `source` hat sie zwei
zusätzliche Spalten:

```
...;ch3 voltage (V);pulse (us);angle (deg);source;event;info
```

- `voltage`, `current`, `power`, `charge` und `energy` sind die des
  Messgeräts der Servoschiene ([das Messgerät](#servo)):
  - solange ein INA3221-Kanal das Messgerät ist, sein neuestes
    50ms-Fenster zum Zeitpunkt der Abtastung: die mittlere Busspannung, der mittlere Strom
    und ihr Produkt;
  - sonst der letzte Messwert des PD mini zum Zeitpunkt der Abtastung.
  - Spannung und Leistung stehen auf 0,01, Strom auf 0,001.
  - Ladung und Energie zählt das Panel aus diesen Messwerten seit dem ARM,
    auf 1mAh und 0,01Wh.
- `pulse` ist der Puls, den SOLL-PULSBREITE zeigt, in ganzen us. Leer, solange
  eine Programmiersitzung den Port hält.
- `angle` ist der unter GEMESSEN angezeigte Winkel der gewählten Quelle,
  AS5600, IMU oder Winkelmodul, auf 0,1°. Die Zelle ist leer, wenn die Quelle ausgeschaltet
  ist, keinen gültigen Messwert liefert oder die Verbindung fehlt.
- Eine Zelle ist leer, solange ihr Messgerät diesen Wert nicht geliefert
  hat.
- Eine Zeile nimmt einen Wert nur aus einer Quelle, die ihre `source` ist:
  - alle fünf Zellen des Messgeräts sind leer in einer `measured`-Zeile,
    solange das Netzteil das Modell des Panels ist (PD mini im Abschnitt PD MINI
    der SUPPLY-Optionen ausgeschaltet);
  - sie sind leer in einer `model`-Zeile, solange nach dem Verlust des Links
    noch der letzte Messwert des PD mini gezeigt wird;
  - eine `model`-Zeile hat keinen Wert des INA3221 und kein `angle`, da beide eine
    bestehende IOmcu-Verbindung voraussetzen. `pulse` ist der eigene Befehl des Panels und
    steht in Zeilen beider Quellen.
- Die Werte des Messgeräts, `pulse` und `angle` stehen in der letzten Zeile
  einer Abtastung. Die Zeilen davor in einem Poll halten nur das Fenster und
  die Kanalspalten.
- Die übrigen Spalten einer SERVO-Datei sind die einer MOTOR-Datei, ohne
  `throttle`.

`source` ist `measured` bei Zeilen mit Werten eines Messgeräts, `node` bei
Zeilen, deren INA228-Werte vom Leistungsmodul kommen (INA228-Quelle NODE,
[WIRELESS: das Leistungsmodul](#wireless-das-leistungsmodul)) oder vom
Servo Modul (INA228-Quelle SERVO MODUL), und bei Zeilen mit einem Fenster des
Servo Moduls ([Spalten des Servo Moduls](#spalten-des-servo-moduls-in-einer-laufdatei)),
und `model` bei Zeilen aus dem Panelmodell (Markierung SIMULIERT). Netzteildateien
haben dieselbe letzte Spalte, ohne `node`. Dateien ohne diese Spalte enden bei
`ch3 voltage` oder `energy`. LOGS und die Werkzeuge lesen beide Formen;
`source` ist eine Textspalte und wird nicht als Kurve dargestellt. Danach
sagt `event`, was dem Lauf an einer Zeile geschah
([Ereignisse](#ereignisse-in-einer-laufdatei)), und `info` hält die
Beschreibung des Laufs in der ersten Zeile: den Namen des Prüflings in
einer SERVO-Datei, die Notiz zum Lauf, das Datum und die Firmware
([Logs](#logs)).

#### Spalten des Servo Moduls in einer Laufdatei

Eine SERVO- oder MOTOR-Datei, deren Lauf ein Ziel am Servo Modul hat, trägt
vor `source` die Spalten des Moduls. Das Ziel ist der Port `MODUL S<k>` des
SERVO-Laufs oder die Gas-Ausgänge des MOTOR-&-ESC-Laufs am Modul. Die Datei
eines Laufs ohne Ziel am Modul hat keine dieser Spalten und das Format
oben.

```
...;angle (deg);node window;node s3 current (A);node s3 max (A);node s3 voltage (V);source;event;info
```

| Spalte | Einheit | Quelle | Inhalt |
| --- | --- | --- | --- |
| `node window` | Zähler | der Kanalstrom des Moduls, Paket RCNODE_T_SRV_WIN, Feld `swin` | die Nummer des Messfensters des IOmcu am Modul (SENSE_WIN_A WINDOW), eines alle 50ms, 0 bis 65535, läuft über |
| `node s<k> current (A)` | A, auf 0,001 | dasselbe Paket, Port S<k> | der mittlere Strom des Fensters |
| `node s<k> max (A)` | A, auf 0,001 | dasselbe Paket, Port S<k> | der höchste Strom des Fensters |
| `node s<k> voltage (V)` | V, auf 0,001 | dasselbe Paket, Port S<k> | die mittlere Portspannung des Fensters |

- Eine Spalte `node window`, dann drei Spalten je Port des Laufs am Modul,
  S1 zuerst. Ein MOTOR-Lauf mit Gas-Ausgängen an S1 und S4 hat 7 Spalten
  des Moduls, ein SERVO-Lauf an `MODUL S3` hat 4.
- Jedes Fenster des Moduls steht in nur einer Zeile, wie das `window` des
  INA3221: in der Zeile, die es zuerst trägt. Eine Zeile ohne Fenster hat
  jede Zelle des Moduls leer.
- Ein Durchlauf des Polls, der mehr Fenster des Moduls als des INA3221
  bringt, schreibt für jedes eine Zeile. Die Zeilen eines Durchlaufs tragen
  dieselbe `time`, und das neueste Fenster des Moduls steht in der Zeile
  mit der Abtastung. Ein Fenster des Moduls, das zwischen zwei Abtastungen
  ankommt, wartet auf die nächste Abtastung und steht in einer ihrer
  Zeilen.
- Solange ein solcher Lauf ARMED ist, sendet der Strom des Moduls 20
  Pakete in der Sekunde, eines je 50ms-Fenster. Ein Schritt von 1 in
  `node window` zwischen zwei Zeilen mit Fenster ist keine Lücke. Ein
  Schritt von 2 ist ein Fenster, das die Datei nicht hält: ein Paket, das
  der Funk verlor, ein Paket des Stroms ohne neues Fenster, oder ein
  Fenster, das der Ring des Panels aus 8 Paketen (400ms) verwarf. Ein
  Schritt von n sind n - 1 fehlende Fenster.
- Die Stromzellen sind leer bei einem Fenster ohne Strommesswerte, auch bei
  einem, dessen Messwerte alle an einem Ende des Messbereichs lagen
  (begrenzt). Die Spannungszelle ist leer bei einem Fenster ohne
  Spannungsmesswerte.
- Eine Zeile mit einem Fenster des Moduls hat `source` `node`, außer die
  Zeile ist das Modell des Panels: dann `model`.
- `voltage`, `current`, `power`, `charge`, `energy`, `pulse` und `angle`
  einer SERVO-Datei behalten ihre Bedeutung von oben: die eigenen
  Messgeräte und der eigene Befehl des Panels.
- Die vollste Datei, ein SERVO-Lauf mit 3 INA3221-Gruppen und allen 9 Ports
  des Moduls, hat 55 Spalten und eine Kopfzeile von höchstens 983 Bytes.
  LOGS liest bis zu 64 Spalten. Firmware 0.24.0 liest höchstens 32 und
  weist eine Datei mit den Spalten von 2 oder mehr Ports ab: 33 Spalten und
  mehr.

#### Ereignisse in einer Laufdatei

MOTOR-, SERVO- und SUPPL-Dateien tragen eine Spalte `event` zwischen
`source` und `info` (`shared/logfile/log_event.c`). Ihre Zelle ist in jeder
Zeile leer außer in diesen:

| Zelle | Zeile | Bedeutung |
| --- | --- | --- |
| `STOP` | die letzte des Laufs | ein STOP des Bedieners beendete den Lauf: der STOP des Panels oder der STOP-Taster am Prüfstand mit SETUP > PANEL > Hardware-STOP auf EIN |
| `ERROR <Stelle>` | die letzte des Laufs | ein Fehler schaltete die Ausgänge ab; die Stelle nennt ihn |
| `SAFE` | die letzte des Laufs | ein MOTOR- oder SERVO-Lauf endete mit dem Wechsel auf SAFE |
| `OFF` | die letzte des Laufs | ein Netzteillauf endete mit dem abgeschalteten Ausgang |
| `END` | die letzte des Laufs | der Lauf endete bei eingeschalteten Ausgängen: Auto logs ausgeschaltet, ein Wechsel auf ARMED übernahm die Aufzeichnung des Netzteillaufs, oder ein Lauf von SERVO oder MODELL begann |
| `CARD` | die erste Zeile nach einer Lücke | die Warteschlange des Loggers wies vor dieser Zeile eine oder mehr Zeilen ab |

Die Stellen:

| Stelle | Fehler |
| --- | --- |
| `LIMIT` | ein INA3221-Kanal über seiner Grenze |
| `PROG5V` | die 5V der Programmierports fehlen nach einem EIN oder brechen darunter weg |
| `WATCHDOG` | der IOmcu von seinem Watchdog neu gestartet |
| `TOUCH` | Touch verloren, während ein Wechsel auf ARMED, ein Netzteil-EIN oder ein PROG-5V-EIN übergeben wurde |
| `SUPPLY` | ein Ereignis der SUPPLY-Seite, das ein Fehler ist |
| `TRIP` | CURRENT TRIP oder VOLTAGE TRIP des Panels |
| `READING` | das Netzteil schweigt oder antwortet ohne Messwert |
| `CARD` | ein Schreiben auf die Karte schlug fehl |
| `PROG` | ein Sitzungsfehler eines Programmers |
| `DIAL` | das Dial bei ARMED verloren |
| `NODE` | die Messwerte des Leistungsmoduls verloren |
| `LINK` | der IOmcu lehnte den Wechsel auf ARMED oder das ARM eines Prüfstands bei ARMED ab, verstummte oder erschien unter einem Prüfstand bei ARMED; mit SETUP > PANEL > Hardware-STOP auf AUS auch der STOP-Taster am Prüfstand |
| `RENDER` | die Zeichenschleife des Panels stand 1000ms still, während ein Ausgang an war |

- Die letzte Zeile des Laufs ist eine eigene Zeile: ihre Zeit, das
  Ereignis, jede andere Zelle leer, so viele Zellen wie der Kopf. Ihre Zeit
  ist die Zeit des Laufs beim Wechsel auf SAFE oder beim Abschalten des
  Ausgangs, nach der Zeile der letzten Messung.
- Der erste STOP oder Fehler seit dem Start des Laufs ist das Endwort, wenn
  der Lauf mit abgeschalteten Ausgängen endet. Ein Fehler, der die Ausgänge
  an ließ, etwa bei einem Programmierport, der das Netzteil hält, ist das
  Endwort des Wechsels auf SAFE oder OFF, der ihm folgt.
- Der STOP-Taster am Prüfstand und ein unterbrochenes Heartbeat-Kabel
  öffnen beide die Heartbeat-Leitung, und das Panel kann sie nicht
  unterscheiden ([STOP-Taster am
  Prüfstand](Safety-de.md#stop-taster-am-prüfstand)). Mit SETUP > PANEL >
  Hardware-STOP auf EIN folgt auf ein abgelehntes ARM ein Lesen von STATUS,
  nachdem alle Ausgänge aus sind: FEHLER 10 ohne FEHLER 01 beendet den Lauf
  mit `STOP`, wie das Band für beide HWSTOP zeigt. FEHLER 10 zusammen mit
  FEHLER 01, eine Antwort ohne FEHLER 10 oder keine Antwort beendet ihn mit
  `ERROR LINK`: Ein IOmcu, der zusätzlich 200ms keine Anfrage hörte, hat
  einen Verbindungsfehler, den der Taster nicht erklärt. Mit AUS beenden
  beide den Lauf mit `ERROR LINK`, wie das Band FEHLER 10 zeigt. Nur das
  Wort unterscheidet sich: Alle Ausgänge gehen in beiden Fällen in
  derselben Reihenfolge aus (`shared/bench/far_stop.c`, auf dem Host
  getestet in `test_far_stop`).
- Ein Lauf, von dem keine Zeile die Warteschlange erreichte, hat keine Datei
  und keine Endzeile.
- Ein Lauf, der bei voller Warteschlange endet, verliert seine Endzeile mit
  seinen anderen abgewiesenen Zeilen. Das Band sagt `Die Karte war zu langsam: Die Aufzeichnung hat Lücken. Nimm eine andere Karte.`
- Eine Datei von Firmware 0.23.18 oder älter hat keine Spalte `event`.

`ina voltage` und `ina current` stammen vom INA228, dem des IOmcu oder dem
des Leistungsmoduls, und sind leer, wenn er nicht die Quelle ist. `esc current` ist der Telemetriestrom des ESC: aus
der SENSE-Page, wenn der INA228 die Quelle ist, sonst aus der BENCH-Page.
Die Zelle bleibt leer, wenn der ESC keinen Strom meldet oder das Panel den
Prüfstand simuliert. Jede nicht gemessene Größe bleibt leer.

`window` und die neun Kanalspalten beschreiben das 50ms-Fenster des INA3221:
je Kanal den mittleren und höchsten Strom sowie die niedrigste Busspannung.
Jedes Fenster steht einmal in der Datei, in der ersten Zeile nach dem
Auslesen durch das Panel, mit seiner Fensternummer. Ein Kanal ohne Messwerte
in diesem Fenster bleibt leer. Ebenso bleiben die Strom- oder
Spannungszellen von CH1 leer, wenn das Fenster keine Abtastung dieser
Größe enthält.

Mit IOmcu-Protokoll 4.11 und eingeschaltetem CH1 erreicht jedes CH1-Fenster
die Datei, solange aufeinanderfolgende Lesezugriffe höchstens 200ms
auseinanderliegen. Ein Sprung über mehr als 1 in `window` bedeutet ein
verlorenes Fenster oder eine vom IOmcu übersprungene Nummer. In SAFE
erfasste Fenster werden nicht geschrieben. CH1 berücksichtigt übersteuerte
Abtastungen am Ende des Bereichs, 1,638A am Shunt mit 0,1Ω, und bewahrt
das Vorzeichen negativer Ströme. CH2 und CH3 stehen in ihrer Fensterzeile,
wenn das Panel beide Pages innerhalb dieses Fensters liest. In nachgeholten
Zeilen bleiben sie leer.

Bei einem älteren IOmcu oder ausgeschaltetem CH1 enthalten die Spalten nur
das letzte Fenster jeder Abfrage. Abfrageintervalle über 50ms überspringen
Fenster: 1 von 17 bei 53ms. Übersteuerte Abtastungen werden ausgeschlossen.
LOGS gruppiert `ina voltage`, `ina current` und `esc current` unter INA228
und ESC, die Fensterspalten unter INA3221.

Bei einem IOmcu mit Protokoll 4.25 und ausgelesener Sensorzuordnung folgen
die Kanalspalten deren Stand beim Öffnen der Datei: je eine Gruppe von
drei Spalten pro Kanal, der ein Ziel überwacht, benannt nach diesem Ziel:

```
window;port 1 current (A);port 1 max (A);port 1 voltage (V);out 3 current (A);out 3 max (A);out 3 voltage (V);supply current (A);supply max (A);supply voltage (V);source;event;info
```

- Ein Kanal bekommt eine Gruppe, solange sein Baustein bestückt ist, sein
  Shunt nicht 0 ist und er einen Ausgang, einen Programmierport oder die
  Versorgung überwacht ([SENSORS](#sensors-die-ina3221-bausteine)).
- Der Kanal, der das Ziel des Servotesters überwacht, steht vorn, danach
  die anderen von 0x40 CH1 bis 0x43 CH3.
- Zwei Kanäle an einem Ziel tragen den Kanal im Namen:
  `out 3 0x41 ch2 current (A)`.
- Höchstens 3 Gruppen, 26 Spalten in einer MOTOR-Datei und 27 in einer
  SERVO-Datei, `event` und `info` mitgezählt: der vierte überwachende Kanal
  und alle weiteren stehen in keiner Datei. LOGS liest höchstens 64
  Spalten, Firmware 0.24.0 32, 0.23.18 26 und 0.23.17 und älter 25.
- Eine Datei mit weniger Gruppen endet früher mit `source`: 14 + 3 x
  Gruppen + 3 Spalten, in einer SERVO-Datei 1 mehr. Ohne überwachenden Kanal hat die
  Datei keine Kanalspalten.

Die Gruppe für den Kanal am Ziel des Servotesters stammt aus dem
Fensterring SERVO_WIN und steht in jeder Zeile mit `window`. Andere
Kanalgruppen kommen aus SENSE_WIN_A und SENSE_WIN_B
([Link](LinkSensors-de.md#sense_win_a-und-sense_win_b)). Diese Pages halten
nur das jeweils letzte Fenster. Das Panel liest sie nach SERVO_WIN bei
jeder Abfrage mit mindestens 40ms Abstand, solange ein Baustein der Page
bestückt ist.

Eine Gruppe steht in der Zeile ihres Fensters, wenn die letzte oder
vorletzte Abfrage ihrer Page diese Fensternummer enthält. Sonst bleibt
sie leer. Ein zwischen zwei Abfragen geschlossenes und bereits ersetztes
Fenster erreicht keine Zeile: bei 53ms Abfrageintervall etwa 1 von 17
Zeilen (`test_sense_win_link`).

Die Sensorzuordnung gilt, sobald der IOmcu sie als aktiv bestätigt. Bei
einer aus SENSE abgeleiteten Zuordnung behält die Datei `ch1` bis `ch3`.
Solange die Ausgangsgruppe angesteuert wird, lässt sich die Zuordnung
nicht schreiben; die Spalten bleiben daher über den gesamten Lauf gleich.
LOGS gruppiert `out`, `port` und `supply` unter INA3221.

### WUCHTEN, die Läufe des Auswuchtmoduls

![WUCHTEN mit beiden Läufen der Zwei-Lauf-Methode](img/de/motor-balance.png)

WUCHTEN nimmt die Läufe einer Auswuchtung mit dem Auswuchtmodul auf
([Auswuchten](Balance-de.md#messen-mit-dem-auswuchtmodul)) und nennt die
eine Handlung, die als Nächstes kommt. Das Feld unter den Registerkarten
misst 600 x 150px, von oben nach unten:

- Die Schrittzeile, 20px: die nächste Handlung in 10 x 20, in 8 x 16, wenn
  die Zeile breiter als 600px ist. Grün für den nächsten Schritt, Amber für
  das, was die Auswuchtung aufhält, Cyan für ihr Ende. Die Taste, die sie
  nennt, ist grün.
- Die Live-Zeile, 16px in 8 x 16: Betrag und Winkel der 1x-Komponente,
  Drehzahl und Gütewort des Moduls, rechts die Testmasse (Testmasse,
  SETUP > WIRELESS). Ein Bericht, der älter als 1000ms ist, oder ein
  gebundenes Modul ohne Verbindung zeigt `--`. Sind alle Läufe
  aufgenommen, steht dort die Zeile unter der Korrektur.
- Für jeden Lauf eine fingerhohe Taste, unter ihrer Beschriftung der
  Zustand des Laufs: REFERENZ und TEST 0° bei 2 LÄUFE, REFERENZ, TEST 0°,
  TEST 120° und TEST 240° bei 4 LÄUFE, OHNE, STREIFEN A und STREIFEN B bei
  3 LÄUFE. Ein Druck nimmt die nächsten 8 Berichte auf, 2s, während die
  anderen Tasten warten. Der Zustand: `LÄUFT n/8`, der Mittelwert
  (`0.42g 265°` bei zwei Läufen, der Betrag bei vier) oder der Grund des
  Abbruchs: `KEIN BERICHT` (1000ms ohne Bericht), `SENSORFEHLER`,
  `ÜBERSTEUERT`, `DREHZAHLBEREICH`, `INDEXFEHLER`, `MODUS GEÄNDERT` (ein
  Bericht, den das Modul als unbrauchbar kennzeichnet,
  [Auswuchten](Balance-de.md#messen-mit-dem-auswuchtmodul)),
  `DREHZAHL NÖTIG` (keine Drehzahl geschrieben, und zwei Spitzen sind die
  Harmonische der jeweils anderen), `KEINE UMDREHUNG`, `KEIN INDEX` (zwei
  Läufe brauchen den Index), `DREHZAHL GEÄNDERT` (mehr als 5% vom ersten
  Bericht des Laufs) oder, unter einem Testlauf, `ANDERE DREHZAHL` (seine
  mittlere Drehzahl mehr als 5% von der der Referenz). Bei Auswuchtmodul
  AUS oder ohne gebundenes Modul nimmt AUSWUCHTMODUL diese Reihe ein,
  600 x 48px: bei SAFE öffnet es SETUP > WIRELESS auf dem Eintrag
  AUSWUCHTMODUL, und das Home-Feld dort führt zurück zu MOTOR & ESC. Bei
  ARMED ist es grau, öffnet nichts, und das Band zeigt
  `ERST AUF SAFE SCHALTEN: AUSWUCHTMODUL ÖFFNET SETUP NUR BEI SAFE`.
- Die untere Reihe, Tasten 48px hoch in 8 x 16: 2 LÄUFE, 3 LÄUFE (nur bei
  BLÄTTER 2, [Auswuchten](Balance-de.md#drei-läufe-ohne-index)), 4 LÄUFE
  und LÖSCHEN, je 60px; `-` (48px), die Blattzahl (`2 BLÄTTER`, 88px) und
  `+` (48px); PROPELLER (84px) und EDF (50px). Blattzahl und Rotor sind die
  von BALANCE: eine Änderung auf einem der beiden Bildschirme zeigt der
  andere. `-` und `+` stellen beim Aufsetzen 2 bis 12 ein. Ein Tipp auf die
  Zahl öffnet bei SAFE ihr Tastenfeld, das von BALANCE (1008 x 428px ab
  Körper-y 64, Tasten 242 x 72px); bei ARMED zeigt das Band
  `FÜR DIE EINGABE DER BLÄTTER AUF SAFE SCHALTEN; - UND + GEHEN BEI ARMED`.
  Das Tastenfeld deckt DISARM ab, daher schließt es ein Wechsel auf ARMED;
  ABBRECHEN und das Home-Feld schließen es ohne Änderung.

Ein Wechsel der Methode löscht die Läufe, ebenso BLÄTTER, PROPELLER oder
EDF, Auswuchtmodul AUS oder EIN, ein anderes gebundenes Modul und ein
Neustart des Moduls
([Auswuchten](Balance-de.md#messen-mit-dem-auswuchtmodul)). Eine Änderung
von BLÄTTER oder des Rotors, auf diesem Feld oder auf BALANCE, die
aufgenommene Läufe leert, sagt das Band an: `BLÄTTER GEÄNDERT: DIE LÄUFE SIND GELÖSCHT` oder
`PROPELLER ODER EDF GEÄNDERT: DIE LÄUFE SIND GELÖSCHT`.

Die Schrittzeile, das Erste, was zutrifft, bei einer Testmasse von 0.50g:

| Zustand | Schrittzeile | Grüne Taste |
| --- | --- | --- |
| alle Läufe aufgenommen, eine Korrektur | `FERTIG: TESTMASSE AB, 0.35g HINZU ZWISCHEN 2 UND 1` (beim EDF `... 0.35g HINZU AUF DER NABE BEI 265°`); 3 LÄUFE: `FERTIG: STREIFEN AB, 1.23g HINZU AUF BLATT B (2.5x)` | keine |
| alle Läufe aufgenommen, 3 LÄUFE bei höchstens 0.03g | `FERTIG: UNTER ZIEL, NICHTS HINZUFÜGEN` | keine |
| alle Läufe aufgenommen, keine Korrektur | `OHNE WIRKUNG: NIMM EINE SCHWERERE TESTMASSE, LÖSCHE UND BEGINNE NEU`, `LÄUFE PASSEN ZU KEINEM ROTOR: LÖSCHEN UND NEU MESSEN`, `STREIFEN ZU LEICHT: NIMM EINEN SCHWEREREN, LÖSCHE UND BEGINNE NEU`, `LÄUFE PASSEN NICHT: LÖSCHEN UND NEU MESSEN`, `KEIN ERGEBNIS: LÖSCHEN UND LÄUFE NEU MESSEN` | LÖSCHEN |
| Auswuchtmodul AUS oder kein Modul gebunden | `KEIN AUSWUCHTMODUL: AUSWUCHTMODUL DRÜCKEN, EINSCHALTEN, SUCHEN, BINDEN` | AUSWUCHTMODUL |
| ein Lauf mittelt | `GAS RUHIG HALTEN: TEST 0° MISST 3/8` | keine |
| gebunden, kein frischer Bericht | `KEIN BERICHT VOM MODUL: ZELLE PRÜFEN, IN REICHWEITE HALTEN` | keine |
| der nächste Lauf brach ab | sein Grund und seine Taste noch einmal, etwa `ANDERE DREHZAHL: GAS WIE BEI REFERENZ, TEST 0° NOCHMAL DRÜCKEN`; `KEIN INDEX: INDEXSENSOR AUF DIE MARKE RICHTEN ODER 4 LÄUFE WÄHLEN` | die Taste des Laufs; 4 LÄUFE bei `KEIN INDEX` |
| 2 LÄUFE mit Berichten ohne Index | `KEIN INDEX IN DEN BERICHTEN: 2 LÄUFE BRAUCHEN DIE MARKE, 4 LÄUFE WÄHLEN` | 4 LÄUFE |
| nichts aufgenommen, keine Umdrehung gezählt | `1 BLÄTTER, PROPELLER/EDF WÄHLEN, MOTOR SELBST MIT FESTEM GAS LAUFEN LASSEN` | keine |
| die Referenz (Schritt 2) | `2 GAS RUHIG HALTEN, REFERENZ DRÜCKEN` (`OHNE` bei 3 LÄUFE) | REFERENZ |
| der Test bei 0° (Schritt 3) | `3 STOP, 0.50g AUF BLATT 1 KLEBEN, GLEICHES GAS, TEST 0° DRÜCKEN`; EDF: `... AUF DIE NABE BEI BLATT 1 ...`; 3 LÄUFE: `3 STOP, STREIFEN AUF EIN BLATT (= A), GLEICHES GAS, STREIFEN A DRÜCKEN` | TEST 0° |
| die Tests bei 120° und 240° (Schritte 4 und 5) | `4 STOP, MASSE AUF 120° AB BLATT 1, GLEICHES GAS, TEST 120° DRÜCKEN`; EDF: `4 STOP, NABENMASSE AUF 120° ...`; 3 LÄUFE: `4 STOP, STREIFEN AUF BLATT B, GLEICHES GAS, STREIFEN B DRÜCKEN` | dieser Test |

Läufe, die ein Entbinden behielt, behalten ihre Korrektur in der
Schrittzeile. Die übrigen Abbruchgründe lauten
`KEIN BERICHT: MODUL IN REICHWEITE HALTEN`,
`KEINE UMDREHUNG: MOTOR LAUFEN LASSEN`,
`DREHZAHL GEÄNDERT: GAS RUHIG HALTEN`,
`SENSORFEHLER: SENSORKABEL PRÜFEN`,
`ÜBERSTEUERT: VIBRATION ZU HOCH, WENIGER GAS`,
`DREHZAHLBEREICH: DREHZAHL DES ESC PRÜFEN`,
`INDEXFEHLER: MARKE UND SENSOR PRÜFEN`,
`DREHZAHL NÖTIG: DREHZAHL VOM ESC GEBEN` und `MODUS GEÄNDERT: 2s WARTEN`,
jeweils gefolgt von `, <Taste> NOCHMAL DRÜCKEN`.

| Kein Modul | Schritt 1 |
| --- | --- |
| ![WUCHTEN ohne Modul](img/de/motor-balance-nonode.png) | ![Schritt 1, der Rotor steht](img/de/motor-balance-step1.png) |
| **Referenz aufgenommen** | **Ein Test abgelehnt** |
| ![Schritt 3 nach der Referenz](img/de/motor-balance-ref.png) | ![ANDERE DREHZAHL auf TEST 0°](img/de/motor-balance-abort.png) |
| **Vier Läufe an einem EDF mit 11 Blättern** | **Das Tastenfeld der Blattzahl** |
| ![Schritt 4 an einem EDF](img/de/motor-balance-edf.png) | ![Das Tastenfeld über dem Körper](img/de/motor-balance-keypad.png) |

Die Tasten wirken beim Drücken und steuern keinen Ausgang, daher gehen sie
auch bei ARMED; AUSWUCHTMODUL und das Tastenfeld der Blattzahl brauchen
SAFE. Ohne frischen Bericht nimmt eine Lauftaste nichts auf, und das Band
zeigt `NICHTS VOM AUSWUCHTMODUL, NICHTS GEMESSEN: SCHALTE ES EIN`.

### LOG UMBENENNEN

![Die Tastatur von LOG UMBENENNEN](img/de/motor-logname.png)

LOG UMBENENNEN gibt dem MOTOR-Log, das dieser Prüfstand seit dem
Einschalten geschlossen hat, ein Label hinter seiner Nummer: Aus
`MOTOR042.CSV` wird `MOTOR042_kv1200.CSV`. Der Lauf behält Nummer, Art und
Platz unter [Logs](#logs), und der nächste Lauf erhält die Nummer darüber.

LOG UMBENENNEN ist ein Tipp, kein Halten: Umbenennen schaltet keinen
Ausgang. Der Knopf ist aktiv, solange alles davon gilt:

- der Prüfstand ist SAFE, und ARM wird nicht gehalten;
- keine Log-Datei ist offen: kein Lauf, keine CSV und kein Bericht eines Tests;
- seit dem Einschalten wurde ein MOTOR-Log geschlossen;
- die Karte, auf die das Log geschrieben wurde, ist noch eingebunden.

Sonst ist er gedimmt, und ein Tipp nennt den ersten Grund im Alarmband:

| Bedingung | Meldung |
| --- | --- |
| ARMED, oder ARM gehalten | `Der Prüfstand ist ARMED, die Karte nur lesbar: erst DISARM.` |
| eine Log-Datei offen | `Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.` |
| eine Umbenennung läuft | `Die Karte ist belegt. Benenne die Datei gleich noch einmal um.` |
| seit dem Einschalten kein MOTOR-Log | `Seit dem Start kein MOTOR-Log.`; bei Auto-Aufzeichnungen AUS `AUTO-AUFZEICHNUNGEN AUS unter SD CARD.` |
| die Karte seit dem Lauf entnommen oder getauscht | `MOTOR042.CSV ist nicht auf der Karte. Tippe in LOGS auf eine andere.` |

Die Meldung verschwindet, sobald der Knopf wieder aktiv ist, etwa wenn der
Prüfstand wieder SAFE ist, und wenn die Tastatur öffnet. Eine seither
gesetzte Meldung bleibt.

Ein Aus- und Einschalten vergisst das Log: Der Knopf bleibt gedimmt, bis
der nächste MOTOR-Lauf endet. Ältere Logs benennt [Files](#files) um.

Ein Tipp öffnet die [Tastatur für Namen](#die-tastatur-für-namen) über dem
Inhalt, mit dem einfachen Namen des Laufs im Titel: `NAME FÜR
MOTOR042.CSV`. Das Feld enthält nur das Label, höchstens 46 Bytes: die 59
Bytes eines Namens ohne `MOTOR042_` und `.CSV`. Es öffnet mit dem Label der
Datei oder leer, der Cursor an seinem Ende; `<-`, `->` und ein Tippen ins
Feld bewegen den Cursor wie bei einem Dateinamen. OK weist ein Label ab wie die Tastatur einen Namen, mit
dem Grund neben dem Titel: eines der Zeichen `" * / : < > ? \ |`, oder ein
Leerzeichen oder Punkt am Anfang oder Ende. OK bei leerem Feld gibt einem
Log mit Label den einfachen Namen zurück; bei einem Log ohne Label schließt
es die Tastatur ohne Änderung. ABBRECHEN und das Home-Feld schließen die
Tastatur ohne Änderung.

Die Tastatur verdeckt ARM und das Gas. Der Prüfstand bleibt SAFE, der
Drehknopf wirkt nicht, und ein Schalten auf ARMED von anderer Stelle
schließt die Tastatur. Das Band mit STOP bleibt sichtbar.

Die Logger-Task des Panels benennt die Datei unter der Auftragssperre der
Karte um, die FILES und die Schreibzugriffe des Browsers teilen, und wartet
höchstens 100ms darauf. Das Umbenennen ist ein Umbenennen von FILES: SAFE
ohne offene Log-Datei, die Namensregeln, und kein vorhandener Name wird
überschrieben. FatFs läuft auf diesem Panel ohne Dateisperre
(`CONFIG_FATFS_FS_LOCK` 0), und eine offen umbenannte Datei verlöre ihre
späteren Zeilen; die Sperre hält das Log geschlossen. Die Antwort erscheint
im Alarmband: ein Umbenennen als Erfolg, 4s in Grün, jedes andere
Ergebnis als rote Meldung für 30s.

| Ergebnis | Meldung |
| --- | --- |
| umbenannt | `Log umbenannt: MOTOR042_kv1200.CSV` |
| der Name ist belegt | `MOTOR042_kv1200.CSV gibt es dort schon: Wähle einen anderen Namen.` |
| die Datei anderswo umbenannt oder gelöscht, die Karte entnommen oder getauscht | `MOTOR042.CSV ist nicht auf der Karte. Tippe in LOGS auf eine andere.` |
| eine volle oder schreibgeschützte Karte | `Die Karte oder der Ordner ist voll: Lösche Dateien.` oder `Die Karte ist schreibgeschützt: Schiebe den Riegel an ihrer Seite, lege sie neu ein.` |
| die Auftragssperre länger als 100ms belegt | `Die Karte ist belegt. Benenne die Datei gleich noch einmal um.` |

Ein weiterer Tipp auf LOG UMBENENNEN ändert oder entfernt das Label.

### MOTOR & ESC, Optionen

![OPTIONEN](img/de/motor-settings.png)

OPTIONEN in der Fußleiste öffnet die 8 Einstellungen für Akku, Motor und
Gasausgang (`SET_CAT_ESC`) als Optionsliste, in Schemareihenfolge unter
drei Überschriften
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)):

| Überschrift | Einstellungen |
| --- | --- |
| AKKU | Zellen, Kapazität, Innenwiderstand |
| MOTOR | Motorpole, Nenn-kV |
| GASAUSGANG | Leerlaufpuls, Vollgaspuls, Rampengrenze |

Die Liste öffnet bei einem Prüfstand in SAFE ohne gehaltenes ARM und
schließt, sobald er SAFE verlässt. Ihre Leiste zeigt
`[MOTOR & ESC] [MOTOR & ESC ZURÜCKSETZEN] [SPEICHERN]`; unter dem Namen
stehen Protokoll und Pins von ZIEL.

Tippe auf einen Wert, um das Tastenfeld zu öffnen. Es verdeckt den Inhalt
über der Leiste (1004 x 482px). Das Tastenfeld zeigt Name, Bereich und
Einheit der Einstellung. OK übernimmt einen gültigen Wert und rundet auf
die Schrittweite, etwa 4321mAh auf 4300mAh. Bei Werten außerhalb des
Bereichs bleibt es offen und zeigt den Bereich in der Warnfarbe. ABBRECHEN
oder das Home-Feld schließt es ohne Wertänderung.

![Das Tastenfeld über OPTIONEN](img/de/motor-settings-keypad.png)

Leerlaufpuls muss mindestens 100us unter Vollgaspuls liegen
(`LINK_CC_THROTTLE_GAP_US`). Die Eingabebereiche überlappen: 800 bis 1600us
und 1400 bis 2400us. Verletzt ein Wert den Abstand, bleibt das Tastenfeld
offen und der bisherige Wert erhalten. Anstelle des Bereichs erscheint
in der Warnfarbe `Leerlaufpuls höchstens 1900us (100us unter Vollgaspuls)`
oder `Vollgaspuls mindestens 1100us (100us über Leerlaufpuls)`.

Das Panel prüft denselben Abstand vor dem Senden des Paars an den IOmcu.
Dessen eigene Schreibprüfung begrenzt jeden Puls auf 400 bis 2500us,
prüft aber nicht den Abstand.

Leerlaufpuls und Vollgaspuls ändern sich nur in SAFE. Der IOmcu
übernimmt die Endpunkte, solange der Prüfstand SAFE ist, 300ms nach der letzten
Änderung. Beim Wechsel auf ARMED werden keine Endpunkte gesendet. In ARMED
ist die Liste geschlossen; verlässt der Prüfstand SAFE bei offener Liste,
schließt sie, und ein offenes Endpunkt-Tastenfeld schließt mit ihr, ohne
die Eingabe zu übernehmen.

Die 2s-Haltegeste gibt einer zuvor eingegebenen Änderung Zeit, den IOmcu zu
erreichen. Ist bei bestehender Verbindung noch eine Übertragung offen,
wird ARM mit `Pulsbereich noch nicht an den IOmcu gesendet. Halte ARM erneut.`
abgelehnt; der Prüfstand bleibt SAFE. Lehnt der IOmcu das Paar ab oder
speichert er andere Werte, bleibt ARM gesperrt. Eine Meldung nennt die
nötige Änderung. Erst eine Änderung hier, eine Zuordnung auf OUTPUTS oder
eine wiederhergestellte Verbindung kann das Paar wirksam machen
([Ein Pulsbereich unterwegs](Safety-de.md#ein-pulsbereich-unterwegs)).
Die übrigen 6 Einstellungen lassen sich jederzeit ändern.

Alle Einstellungen nutzen einen gemeinsamen Speicher. Eine Änderung gilt
sofort; SPEICHERN fordert das Schreiben an. Das Panel schreibt den gesamten
Speicher im ersten Frame mit Prüfstand SAFE, Netzteilausgang aus und ohne
geladene oder gerade abgerufene Platinenzeichnung, derselbe Vorgang, den
SPEICHERN auf SETUP anfordert ([Werte behalten](#werte-behalten)).
Ungespeicherte SETUP-Änderungen werden mitgeschrieben. Wird das Schreiben
abgelehnt, bleiben alle Änderungen ungespeichert, und SPEICHERN zeigt
`NICHT GESPEICHERT`.

### Programmieren

![Die Liste von PROGRAMMIEREN](img/de/motor-program.png)

PROGRAMMIEREN zeigt drei Verfahren zur ESC-Programmierung aus derselben
Tabelle wie SERVO (`shared/ui/supply/prog_registry.c`,
[Programmierer](#programmierer)). Rechts in der Zeile
`ESCs per Gasknüppel` steht `GASAUSGANG >`: Das Verfahren verwendet die
Gas-Pins, keinen Programmierport, und benötigt keine Fähigkeit des IOmcu.
Die zweite Zeile öffnet die unten beschriebene Signalleitungs-Sitzung. Die
dritte, `YGE-ESCs`, öffnet die
[YGE-ESC-Programmierung](YgeProgramming-de.md); sie bleibt gedimmt, bis der
IOmcu `LINK_CAP_YGE` meldet.

Solange auf dem Prüfstand, wie er ist, kein Lauf starten kann, nennt die
Zeile den ersten Grund anstelle von `GASAUSGANG`, in der Warnfarbe, und
öffnet ESC STICK trotzdem: Seine Profile lesen sich ohne den Prüfstand. Die
Herstellerliste zeigt dasselbe Kennzeichen in ihrer Kopfzeile rechts von
`ESC STICK`. Die Reihenfolge ist die von START
([ESC STICK](#esc-stick)):

| Kennzeichen | Steht, solange |
| --- | --- |
| `START BRAUCHT PD MINI` | das Netzteil das Modell des Panels ist |
| `PIN NICHT AUSGELESEN` | die Ausgangszuordnung nicht ausgelesen ist |
| `KEIN GAS-PIN` | kein Pin als Gas zugeordnet ist |
| `KEINE PIEPTONQUELLE` | weder der Phasenabgriff läuft noch ein INA3221-Kanal auf NETZTEIL liest |

Gruppenüberschriften erscheinen erst bei mehr als 8 Zeilen. Das
Ausgangsfeld bleibt rechts neben der Liste sichtbar.

Tippe auf die Gasknüppel-Zeile, um ESC STICK eine Ebene tiefer zu öffnen.
Die Sitzung belegt die gesamte Breite und verdeckt Aufgabenbereich,
rechte Leiste und Registerkarten. ARM und Registerkarten können dadurch
keine Berührung erhalten. Beim Öffnen schaltet der Prüfstand bei Bedarf
auf SAFE, auch wenn ein anderer Finger DISARM hält. Anstelle der
Registerkarten erscheint ein Ausgangsstreifen mit einer Zeile in der
Schrift 10 x 20 ab x 12, y 4:

![ESC STICK unter dem Ausgangsstreifen](img/de/motor-stick.png)

```
ZIEL GPIO 0 GPIO 1 DSHOT300   NETZTEIL 7.60V  1.00A   SAFE
```

| Teil | Zeigt |
| --- | --- |
| `ZIEL` | das Protokoll und die zugeordneten Gas-Pins, wie sie die Zeile ZIEL des Felds STEUERUNG nennt, in höchstens 26 Zeichen; in der Warnfarbe, solange kein Pin zugeordnet oder die Zuordnung nicht ausgelesen ist |
| `NETZTEIL` | den gemeldeten Ausgangszustand des PD mini: `NETZTEIL 7.60V  1.00A`; `NETZTEIL EIN`, solange er eingeschaltet ist, aber Spannungs- und Stromwerte fehlen; `NETZTEIL AUS`; `NETZTEIL --`, solange das Netzteil nicht antwortet |
| `SAFE` oder `ARMED` | der Prüfstand; ARMED in der Gefahrenfarbe |

Der Streifen ist höchstens 100 Zeichen breit, 1000px, auf Englisch und auf
Deutsch. Er wird neu gezeichnet, wenn sich sein Text ändert. Seine Werte
stehen mit Dezimalpunkt, wie auf dem Panel.

In der Herstellerliste von ESC STICK schließt das Home-Feld die Sitzung
und führt zu PROGRAMMIEREN zurück, von dort zum Menü. Das Verlassen von
MOTOR & ESC auf jeder Ebene beendet einen Stick-Lauf, schaltet den von
ihm eingeschalteten Netzteilausgang aus, schaltet den Prüfstand auf SAFE
und schließt ESC STICK. Beim Zurückkehren zeigt PROGRAMMIEREN seine Liste.

Die Zeile `AM32, Bluejay, BLHeli_S, ESCape32`, rechts `SIGNALLEITUNG`, öffnet die Sitzung auf der Signalleitung: [ESC-Signalleitung](EscWire-de.md). Sie ist abgeblendet, bis der IOmcu `LINK_CAP_PROGRAM` meldet.

Der Prüfstand erkennt und steuert ESCs mit BLHeli_32-Firmware und sendet
DShot-Sonderbefehle. Ihre Parameter kann er nicht auslesen:
[Parameter von ESCs mit BLHeli_32-Firmware](BLHeli32-de.md).

### ESC STICK

ESC STICK programmiert einen ESC nach einem Profil über dessen
Gasknüppel-Menü. [Stick-Programmierung](StickProgramming-de.md) beschreibt
die Läufe.

Die Bedienelemente auf ESC STICK reagieren normalerweise auf einen Tipp:
Lasse innerhalb des gedrückten Elements los, höchstens 8px vom Aufsetzpunkt
entfernt auf jeder Achse. Herausgleiten oder Überqueren löst nichts aus.
Jedes Element nimmt eine Berührung mit einem Finger an. Vier Elemente
nutzen das Aufsetzen direkt:

- 2s HALTEN: STARTEN: Das Halten über 2s beginnt mit dem Aufsetzen.
- ERLEDIGT in der Aufforderung zu einem Handgriff vor einem Einschalten:
  Das Halten über 2s beginnt mit dem Aufsetzen, sobald ERLEDIGT aktiv ist.
- ABBRECHEN eines Stick-Laufs, auf der Seite des Laufs und in der Aufforderung
  zu einem Handgriff. Es hält einen Motor an, wartet deshalb nicht auf
  das Abheben und reagiert auch auf einen zweiten Finger.
- Die Tasten der Suchtastatur, die ihrem eigenen Aufsetzen und Abheben
  folgen.

ESC STICK belegt den Inhalt unter dem Ausgangsstreifen ab y 28.
Beschriftungen, Zeilen und Schaltflächen verwenden die Schrift 10 x 20:

| Teil | Ort und Größe |
| --- | --- |
| Pfadzeile | y 30 bis 78: ZURÜCK 120 x 48px, der Pfad in der Schrift 12 x 24 und rechts das Suchfeld (260px, sein X 48px) und `^` und `v` (je 56px) auf der Liste |
| Liste | 7 Zeilen je Seite, 48px hoch im Abstand von 56px ab y 84, 984px breit; der Name eines Modells in 30 Zeichen; die Fußzeile endet 4px über dem Alarmband |
| Seite eines Profils | links die Parameterfläche, 660px, y 84 bis 388: 5 Zeilen je Seite, 48px hoch im Abstand von 56px, jede mit ihrer Nummer, ihrem Namen (bis 23 Zeichen), ihrem Wert in einer 250px breiten Spalte und `-` und `+` von 48 x 48px, 8px zwischen je zweien; der Hinweis über die Breite auf bis zu 2 Zeilen ab y 396 |
| Seitenspalte | 340px rechts der Parameterfläche: ÄNDERN, die gezeigten Zeilen und `^` und `v` von 48 x 48px; MANUELLER EINGRIFF NÖTIG, 310 x 48px; darunter, wie das Menü des Profils arbeitet, Netzteil und Einstiegszeit, PIEPTON MIN, LANG und PAUSE MIN, wo das Profil seine Pieptonlängen nennt, und die Hilfe der gewählten Zeile, umbrochen auf 31 Zeichen je Zeile |
| Fußleiste | y 444 bis 492, 4px über dem Alarmband ([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)): `[ESC STICK] [START n / ABBRECHEN / OK] [OPTIONEN]` auf der Seite eines Profils, ihrem Lauf und ihrem Ergebnis |
| Lauf und Ergebnis | die Gerätekarte über die Breite ab y 84 mit ihren zwei Zeilen (die zweite: Netzteil, Einstiegszeit, PIEPTON MIN und LANG mit ihrer Herkunft), darunter von y 136 bis 388 die Karte des Laufs mit der Signalsäule rechts, zwei Hilfezeilen ab y 394 und die Fußleiste; MANUELLER EINGRIFF NÖTIG eines Ergebnisses, 330 x 48px, links der Signalsäule bei x 614 bis 944, y 244 bis 292; die Änderungszeilen daneben enden 12px links davon, die Zeilen ab der siebten laufen darunter |
| Warnung, Handgriffe, Abfrage | ein Feld über den Seiten und der Fußleiste ab y 28, sein Titel in der Schrift 20 x 36, seine Zeilen im Abstand von 22px, seine Schaltflächen 48px hoch und 4px über der Fußleiste endend, sodass ein zweites Tippen auf die Stelle von START keine davon trifft |

ZURÜCK und das Home-Feld führen jeweils eine Ebene zurück: vom
Stick-Profil zur Modellliste, von dort zur Herstellerliste und weiter zu
PROGRAMMIEREN. In der Warnung vor dem Lauf wirkt das Home-Feld als
ABBRECHEN, bei Handgriffen als OK. Während eines Stick-Laufs bricht es
den Lauf ab; das Ergebnis bleibt sichtbar.

Die Hersteller erscheinen alphabetisch, jeweils mit der Anzahl ihrer
Modelle mit ausführbarem Profil:

![Die Hersteller](img/de/motor-stick.png)

Wähle einen Hersteller, um seine Modelle anzuzeigen, je eines pro Zeile,
sortiert nach Strom, dann Spannung und Name. Jede Zeile nennt Familie und
Profilstatus oder den Grund, weshalb das Profil nicht ausführbar ist.
Wähle ein Modell, um das Profil seiner Familie zu öffnen:

![Die Modelle von Kontronik](img/de/motor-stick-hand-list.png)

SUCHE filtert die aktuelle Liste. Die Tastatur öffnet sich rechts und
verengt die Liste daneben; jede Eingabe aktualisiert die Treffer. Die
Suche prüft Hersteller plus Familienname oder Hersteller plus Modellname
als jeweils zusammenhängenden Text. Ein Hersteller erscheint, wenn eines
seiner Modelle passt. Groß- und Kleinschreibung spielen keine Rolle;
`*` steht für eine beliebige Zeichenfolge:

![Eine Suche wird getippt](img/de/motor-stick-find.png)

OK behält den Suchtext auf beiden Ebenen bei, X löscht ihn:

![Eine Suche angewendet, die Modelle von Hobbywing](img/de/motor-stick-found.png)

Alle Profilpunkte beginnen mit BEHALTEN. Wähle Werte mit den Minus- und
Plus-Tasten; START zeigt die Anzahl der gewählten Werte:

![Zwei Werte gewählt](img/de/motor-stick-items.png)

START öffnet die bildschirmfüllende Warnung PROPELLER AB? MOTOR GESICHERT?
Ein am ESC angeschlossener Motor muss fest montiert sein und darf keinen
Propeller tragen. Alternativ ersetzt ein Lastwiderstand den Motor. Halte
2s HALTEN: STARTEN für 2s, um den Lauf zu beginnen:

![Die Warnung](img/de/motor-stick-warning.png)

START öffnet nichts, wenn kein Gas-Pin zugeordnet ist, die
Ausgangszuordnung nicht ausgelesen wurde, das Netzteil aus dem
Panelmodell stammt oder der Lauf keine Pieptonquelle hat: weder läuft der
Phasenabgriff, noch liefert ein INA3221-Kanal, der NETZTEIL misst, Fenster
(`Keine Pieptonquelle. Schalte unter SENSORS den Phasenabgriff ein oder stelle einen INA3221-Kanal auf NETZTEIL.`).
Die Zeile daneben nennt den Grund. Jede dieser
Bedingungen schließt auch eine offene Warnung
([Vor einem Lauf](StickProgramming-de.md#vor-einem-lauf)).

Ein Profil mit nötigen Handgriffen am ESC, etwa Jumper stecken oder ziehen
oder einen Taster drücken, zeigt ein bernsteinfarbenes MANUELL in der Liste und die
bernsteinfarbene Taste MANUELLER EINGRIFF NÖTIG auf seiner Seite. Diese öffnet die
Schritte samt Zeitpunkt; dieselbe Liste erscheint beim ersten Öffnen des
Profils. Die Warnung nennt die Schritte vor dem Einschalten. Für spätere
Schritte pausiert der Lauf mit ERLEDIGT und ABBRECHEN und wartet höchstens
60s ([Handgriffe](StickProgramming-de.md#handgriffe)):

![Ein Profil mit Handgriffen](img/de/motor-stick-hand.png)

![Der Lauf wartet auf den Jumper](img/de/motor-stick-hand-prompt.png)

Manche Kontronik-ESCs sperren sich, wenn ihre Versorgung vor der Bestätigung
des gespeicherten Modus ausgeschaltet wird. Bei diesen ESCs lässt der Lauf
die Versorgung eingeschaltet und den Knüppel in der Speicherposition,
bis ERLEDIGT gedrückt wird:

![Der Lauf wartet auf die Bestätigung des ESCs](img/de/motor-stick-hand-end.png)

Während des Laufs zeigt die Seite Phase, Pieptöne der aktuellen Gruppe,
die letzte Gruppe und die Pieptonquelle: `PIEPTÖNE VOM PHASENABGRIFF`, oder
den INA3221-Kanal mit seinem Strom, seinem Grundwert und dem Abstand seiner
Fenster, `INA 0x40 CH2   STROM 750mA   GRUNDSTROM 150mA   ALLE 50ms`
([Woher die Pieptöne kommen](StickProgramming-de.md#woher-die-pieptöne-kommen)). ABBRECHEN, Home-Feld, STOP und Verlassen der Seite
beenden den Lauf: Gas auf MIN, Netzteil aus, Prüfstand SAFE. Grün an der
Signalsäule zeigt einen erkannten Piepton für mindestens 150ms:

![Ein Lauf](img/de/motor-stick-run.png)

Bei eingeschaltetem Phasenabgriff unter SETUP ergänzt die Laufseite eine
reine Anzeige unter der Stromzeile. Sie zeigt den Zustand des Abgriffs,
die Tonhöhe im letzten 8ms-Fenster, die Anzahl vom IOmcu verlorener und
vom Panel verpasster Pieptöne sowie die letzten vier Pieptöne mit Nummer,
Dauer in ms und mittlerer Tonhöhe in Hz. Ein Lauf, der startet, während
die Erfassung läuft, zählt diese Pieptöne; die Quelle bleibt die des Laufs
bis zu seinem Ende.

![Ein Lauf mit laufendem Phasenabgriff](img/de/motor-stick-tone.png)

| Zustand | Bedeutung |
| --- | --- |
| `LÄUFT` | die Aufnahme läuft |
| `ÜBERLAUF` | sie läuft, und der Aufnahmering oder die FIFO ist seit dem Einschalten des Abgriffs übergelaufen |
| `WARTET` | keine Verbindung, oder die TONE-Page hat in den letzten 500ms nicht geantwortet, oder ihre Flags sagen, dass der Abgriff läuft, und ihre Fensternummer hat sich 1,5s nicht bewegt, oder der Abgriff wurde ausgeschaltet, und die Page meldet ihn noch als eingeschaltet |
| `KEINE TONE-PAGE` | der IOmcu spricht ein Protokoll älter als 4.8 |
| `PIN BELEGT` | der IOmcu hält den Abgriff aus: sein Pin ist anderweitig zugeordnet, oder der IOmcu führt seit seinem Start keine Erfassung aus (Core 1 nicht gestartet), und seine gespeicherte Konfiguration aktiviert den Abgriff; das Zweite endet nur mit einem Neustart des IOmcu |
| `LÄUFT NICHT` | eingeschaltet, und die Page meldet den Abgriff als aus oder nicht laufend: die Einstellung wurde abgelehnt oder ist noch nicht geschrieben |

TONHÖHE und VERLOREN stammen aus der letzten Statusabfrage. Fehlt ein
Statuswert jünger als 500ms, zeigen sie `--` und blenden `ÜBERLAUF` aus:
bei `WARTET`, `KEINE TONE-PAGE` sowie bei `LÄUFT NICHT`, wenn die Page den
Abgriff als ausgeschaltet meldet. VERPASST und den Pieptonverlauf führt
das Panel selbst; beide bleiben sichtbar.

Das Ergebnis bleibt bis OK sichtbar. Die rote Leuchte kennzeichnet ein
unerwartetes Ende, einschließlich eines vom Prüfstand ausgelösten Stopps.
Bei FERTIG, gedrücktem STOP, ABBRECHEN, Home-Feld oder Verlassen der Seite
bleibt sie aus
([die Liste](StickProgramming-de.md#wie-ein-lauf-endet)):

![Fertig](img/de/motor-stick-done.png)

![Gestoppt](img/de/motor-stick-aborted.png)

![Vom Netzteil beendet](img/de/motor-stick-failed.png)

OPTIONEN in der Fußleiste öffnet die Optionsliste
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)):
Spannung und Strombegrenzung unter NETZTEIL, die Zeiten der Pieptöne unter
TIMING UND ERKENNUNG. Keine davon ist gemessen. OPTIONEN nimmt einen Druck
bei SAFE und ohne laufenden Lauf an; sonst ist es grau, und ein Tippen
zeigt `OPTIONEN nur bei SAFE. Schalte zuerst auf SAFE.` im Meldeband. Ein
Prüfstand, der unter der offenen Liste auf ARMED schaltet, schließt sie.

![Die Optionsliste](img/de/motor-stick-timing.png)

Die Liste bedeckt den ganzen Körper samt Ausgangsstreifen; ihre Leiste
lautet `[ESC STICK] [ESC STICK ZURÜCKSETZEN] [SPEICHERN]`. Ein Tippen auf
den Wert einer Zahl öffnet das Tastenfeld, 1004 x 482px. Es zeigt Name,
Bereich und Einheit. Die Zahl der Nachkommastellen folgt der Schrittweite:
eine bei 0,1V für Spannung, zwei bei 0,05A für Strombegrenzung. OK rundet
auf den nächsten Schritt, wie die Tasten: 1,23A wird 1,25A, und ein
Hinweis im Alarmband nennt den gespeicherten Wert und den Schritt. Eine Änderung
gilt sofort; SPEICHERN behält sie. ESC STICK ZURÜCKSETZEN setzt die 14
Einstellungen auf ihre Vorgaben und keine anderen. Spannung 0,0V nimmt die
Spannung aus der Zellenzahl des Profils. Profilpunkte verwenden Listen mit
ESC-Werten und öffnen kein Tastenfeld.

![Das Tastenfeld von Piepton min](img/de/motor-stick-timing-keypad.png)

## Servo

![Der SERVO-Hub](img/de/servo-hub.png)
![LIVE](img/de/servo.png)

SERVO öffnet auf seinem Hub: oben über die ganze Breite die Kachel MODELL,
1004 x 96px bei x 10 und y 10 des Bildschirms, darunter neun Kacheln von
328 x 96px bei x 10, 348 und 686 und y 116, 222 und 328, in der
Reihenfolge der Nutzung.

| Kachel | Bildschirm | Zeigt |
| --- | --- | --- |
| MODELL | MODELL | die Modelle auf der Karte, jedes mit Servos, Ports und Ausschlägen ([Modelle](Planes-de.md)) |
| LIVE | LIVE | das Zifferblatt, den Drehknopf, die Anzeigen SOLL-PULSBREITE, GEMESSEN und STROM; OPTIONEN öffnet das Servoprofil |
| SWEEP | SWEEP | das Zifferblatt mit dem Sweep; OPTIONEN öffnet KURVE, TEMPO, BEREICH und HALTEZEIT |
| TEST | TEST | das Feld AUTOMATISCHER TEST, die Grenzen von SUPPLY, der Verlauf und das Feld des Laufs, die Karte BEREIT an der Stelle des Ausgangsfelds, 2s HALTEN: ARM + START in der Fußleiste; OPTIONEN öffnet die Liste des automatischen Tests |
| LIMIT RUN | LIMIT RUN | Modus- und Ausgangszeile, UNTERES ENDE und OBERES ENDE und die Zustandszeilen auf der linken Karte, die Karte BEREIT statt des Ausgangsfelds, 2s HALTEN: ARM + START in der Fußleiste; OPTIONEN öffnet MODUS, SERVO, SERVOPULSE, STROM, Warten vor PWM, den Namen des Prüflings, die Notiz zum Lauf und die Testaufzeichnungen ([Starten](Servo-de.md#starten)) |
| RUDER | RUDER | Ausschlag in ° und mm, LÄNGE, 1000us, ZENTRIEREN, 2000us, NULLPUNKT und MAX LÖSCHEN, -10us und +10us ohne antwortenden Drehknopf ([Ruderausschlag](Servo-de.md#ruderausschlag)) |
| RUDER AUTO | RUDER AUTO | das Feld von AUTO statt LÄNGE und der Fahrtasten, GRAFIK rechts von TOLERANZ nach einem Lauf ([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)), die Karte BEREIT statt des Ausgangsfelds, 2s HALTEN: ARM + START in der Fußleiste ([AUTO-Endpoints](Servo-de.md#auto-endpoints)) |
| KST | KST | die Programmierung für KST und Chaservo über dem linken Feld, die Karte BEREIT statt des Ausgangsfelds, WERTE SCHREIBEN in der Fußleiste ([Programmierer](#programmierer)) |
| HITEC | HITEC | die Programmierung für Hitec über dem linken Feld, Karte und Fußleiste wie KST |

Jede Kachel zeigt ihren Namen und eine Zeile von höchstens 31 Zeichen in
10 x 20. Die Zeile von TEST nennt die Stufen, die der nächste Lauf von
TEST fährt, wie die Karte BEREIT von TEST: `4.8-6.0V, BROWN-OUT` mit
HV-SERVO aus, `4.8-8.4V, BROWN-OUT` mit HV-SERVO an, `KEINE STUFE GEWÄHLT`
ohne Stufe und ohne BROWN-OUT. Die Kacheln KST und HITEC sind grau, solange der IOmcu die
Fähigkeit ihres Ports nicht meldet oder eine andere Sitzung den Port hält;
ein Tippen auf eine graue Kachel nennt den Grund im Alarmband und öffnet
nichts. Die letzte Kachel ist SERVO MODUL
([Servo](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls)).

Mit den Ruder-Pins als S.BUS belegt enden die Listen von LIVE und SWEEP im
S.BUS-Block, und ein Kommando trägt das S.BUS-Servo, für das es gilt
([S.BUS-Servos](Servo-de.md#sbus-servos)).

Der Hub steuert nichts. Seine Fußleiste zeigt SERVO mit der Portzeile
darunter, einen leeren mittleren Platz und OPTIONEN, das die Liste des
Servoprofils öffnet. Solange die 5V der Programmierports EIN lesen, steht
im mittleren Platz `PROG 5V EIN 5.02V 0.120A` in Rot hinter einem Blitz, das
letzte Fenster des INA3221-Kanals, der die 5V überwacht, ohne Fenster
`PROG 5V EIN --V --A`: die 5V schalten nur die Funktionsbildschirme, und
sie bleiben von einem SERVO-Bildschirm zum nächsten an. Auf dem Hub ist der Prüfstand SAFE: jedes Verlassen
eines Funktionsbildschirms schaltet auf SAFE.

Das Home-Feld führt eine Ebene hinauf: vom Funktionsbildschirm zum Hub,
vom Hub ins Menü. Eine Liste, die Zeilen eines Laufs oder ein Feld darüber
schließt zuerst. Auf KST und HITEC ist das Home-Feld der Weg aus der
Sitzung: es beendet eine Sitzung, die keinen Port hält, und führt zum Hub
([Programmierer](#programmierer)).

Jeder Funktionsbildschirm hat denselben Rahmen. Das linke Feld ist 620px
breit und reicht von y 8 bis zum Feldboden bei y 436. Das rechte Feld, x
636 bis 1016, beginnt mit der Taste PORT (y 8 bis 56). Auf LIVE, SWEEP
und RUDER trägt es die Zeilen von BEREIT und die Bedienelemente darunter,
auf TEST, LIMIT RUN, RUDER AUTO, KST und HITEC die Karte BEREIT. Kein
Funktionsbildschirm hat AUSGANG EIN oder ein Feld PROG 5V: AUSGANG EIN
gehört zu SUPPLY, und das 2s-Halten von ARM schaltet die Versorgung ein.
TEST, LIMIT RUN und RUDER AUTO setzen SET A von SUPPLY über ihre
Zeile PD MINI. Die Fußleiste bei y
444 bis 492 hat drei Plätze von 328 x 48px: den Namen der Funktion mit
der Portzeile darunter, ARM oder DISARM (WERTE SCHREIBEN auf KST und
HITEC) und OPTIONEN.
OPTIONEN ist grau, solange der Prüfstand nicht SAFE ist oder ein Sweep
oder ein Lauf läuft, und nennt das beim Tippen im Alarmband. Auf LIVE
öffnet OPTIONEN das Servoprofil, die Liste des Hubs
([Einstellungen](#einstellungen)).

LIVE, SWEEP und RUDER zeigen BEREIT unter der Taste PORT: Zeilen von 30px
ab y 96, jede mit [Zeichen](#die-zeichen-einer-ready-zeile), Bezeichnung von 10 Zellen und Zustand von 20.
LIVE hat PORT, NULLPUNKT, VERSORGUNG und ARM; SWEEP hat PORT, VERSORGUNG
und ARM; RUDER hat PORT, WINKEL, NULLPUNKT, VERSORGUNG und ARM. 4px unter
der letzten Zeile folgt die SET-Zeile, y 220 bis 268 auf LIVE, y 190 bis
238 auf SWEEP und y 250 bis 298 auf RUDER: SET V und SET A, je 80 x 48px,
8px Abstand, und die Grafik bis zum Ende der Spalte, 180 x 48px.

| Element | LIVE | SWEEP | RUDER |
| --- | --- | --- | --- |
| TEMPO | Regler x 716 bis 1004, y 274 bis 314 (288 x 40px); TEMPO über seinem Wert in den 60px links davon | Bezeichnung bei y 244, Regler bei y 268 bis 308 über die ganze Spalte (356 x 40px) | keines |
| Typzeile, 356 x 32px | y 324 bis 356 | y 318 bis 350 | y 318 bis 350 |
| Tasten, je 174 x 48px | ZENTRIEREN und FREIGEBEN, y 360 bis 408 | SWEEP und FREIGEBEN, y 356 bis 404 | keine |

Ein Tippen auf die Typzeile öffnet das Servoprofil, die Liste des Hubs, an
der Stelle der OPTIONEN-Liste mit TYP im Blick; es öffnet nur bei SAFE und
nennt sonst die Ablehnung im Alarmband, wie OPTIONEN. Die Schienenzeile bei
y 412 nennt das Messgerät dessen, was das Servo speist, und zeigt seine
Volt und Ampere, `5.02V  0.120A`, ohne Messwert `--V  --A`; mit dem
Netzteilmodell des Panels folgt SIMULIERT auf den Namen.

SET V und SET A sind die Sollwerte von SUPPLY, keine Kopie. Tippen öffnet
das Tastenfeld von SUPPLY, SPANNUNG oder STROMBEGRENZUNG, in den Grenzen von
SUPPLY, eingeengt durch dessen AUSGANGSGRENZEN. Ein Wert, der bei
eingeschaltetem Ausgang eingegeben wird, wartet auf die Rückfrage von
SUPPLY, wo OPTIONEN, RÜCKFRAGE IM BETRIEB, TASTENFELD sie verlangt, bei ARMED
wie bei SAFE; eine Spannung über 6.0V wartet auf das 2s-Halten der
HV-Warnung. Solange ein Programmierport den PD mini hält, sind die Werte
blass, und Tippen nennt den Grund im Alarmband. Am Programmierport des
rbmod-Carriers läuft das Servo an den festen PROG 5V: die Zeile zeigt
`PROG 5V` über `5V FEST` und nimmt kein Tippen an. Die Grafik ist die,
die jeder Funktionsbildschirm zeigt, unten.

Jeder Funktionsbildschirm zeigt dieselbe Grafik dessen, was das Servo
speist:

| Bildschirm | Ort | Größe |
| --- | --- | --- |
| LIVE, SWEEP, RUDER | die SET-Zeile, rechts von SET A | 180 x 48px |
| KST, HITEC | die Karte BEREIT, 8px unter der letzten Zeile bis 8px über der Schienenzeile | 356 x 172px auf KST, 356 x 142px auf HITEC |
| TEST | das linke Feld unter den Grenzen von SUPPLY, neben dem Kasten des Laufs, solange er steht | 600 x 170px, 246 x 170px neben dem Kasten |
| LIMIT RUN | das linke Feld unter acht Zeilen Zustand, y 374 bis 432 | 600 x 58px |
| RUDER AUTO | das linke Feld rechts von NULLPUNKT und MAX LÖSCHEN, y 240 bis 288 | 260 x 48px |

Eine Legende über der Grafik zeigt Volt, Ampere und Watt,
`5.02V  0.120A  0.60W`, jeden Wert in der Farbe seiner Kurve, der von
VOLT, CURR und PWR auf SUPPLY. Der Name des Messgeräts steht links davon,
wo die Breite beides fasst. Unter 80px Höhe steht die Legende in der
Schrift 8 x 16 und die Grafik ohne Zeitachse. Ein Punkt je Messwert, 20 in
der Sekunde: eine Grafik zeigt die letzten Breite / 20 Sekunden, 9.0s auf
LIVE, 17.8s auf KST, 30.0s auf TEST und LIMIT RUN, 13.0s auf RUDER
AUTO. Jede Grafik skaliert über die letzten 600 Punkte, 30.0s. Ein neuer
Messwert zeichnet nur die Grafik und die Schienenzeile neu.

Am Programmierport des rbmod-Carriers lesen Grafik und Schienenzeile die
PROG 5V: den INA3221-Kanal, der sie überwacht, `INA PROG 5V`, wo die
Schiene des Carriers den Kanal benennt, `PROG 5V 0x40 CH3`, wo seine
Adresse es tut. Ohne Fenster dieses Kanals zeigt die Schienenzeile
`PROG 5V KEIN MESSWERT` und `--V  --A`, die Legende `--V  --A  --W`; die
Werte des PD mini stehen nie für die PROG 5V.

| Zeile | Haken, an: Blitz | Pfeil: ARM erledigt es | Dreieck oder Strich: ARM ist nicht gesperrt | Kreuz: ARM wird abgelehnt |
| --- | --- | --- | --- | --- |
| PORT | die Portzeile; auf einem Programmierport ist PORT-PWM an | auf einem Programmierport in SAFE mit PORT-PWM aus, `J1-1 PWM AUS` | PORT-PWM aus, und ARM schaltet es nicht ein, etwa solange eine Programmierung den Port hält; kein Ziel, oder seine Pins sind nicht ausgelesen | ein Port, der keinen Puls gibt, mit seinem Grund |
| WINKEL, RUDER | der Name der Winkelquelle | - | Dreieck, `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` | - |
| NULLPUNKT, LIVE | `GESETZT` | - | Strich, `NICHT GESETZT`: LIVE treibt auch ohne ihn; ein Tippen setzt den Nullpunkt, von dem GEMESSEN misst | - |
| NULLPUNKT, RUDER | `GESETZT` | - | Dreieck, `NICHT GESETZT`; ein Tippen setzt den Nullpunkt | - |
| VERSORGUNG | Blitz: `EIN` für PROG 5V, `EIN 6.00V` für den PD mini. Haken: die Schiene hat 3.0V oder mehr ohne PD mini, `FREMD GESPEIST` | in SAFE und aus, `ARM SCHALTET EIN` | Dreieck: eine Schiene mit 3.0V oder mehr bei PD mini aus, `FREMD GESPEIST`, und ARM lässt den PD mini aus; kein PD mini antwortet, `EXTERN`; ein Programmierport hält den PD mini. Strich: PROG 5V wartet auf einen Port mit Kreuz | ein Sollwert über 6.0V, `TIPPEN: HV-WARNUNG`; PROG 5V nicht ausgelesen oder von einem Programmierport belegt |
| ARM | Blitz, `ARMED` | `2s HALTEN`; `ARM ANGEFRAGT`, solange die Schritte des Haltens laufen, an einem Modulport `AM MODUL HALTEN` | Strich: eine andere Zeile nennt den Grund, aus dem ARM abgelehnt wird | eine Servoprogrammierung, ein Endlagenlauf oder ein automatischer Test, der ARM sperrt, mit Namen |

Die Bezeichnung der Zeile VERSORGUNG nennt die Quelle: PROG 5V am
Programmierport des rbmod-Carriers, PD MINI, wo ein PD mini antwortet,
VERSORGUNG, wo keiner antwortet. Ein Tippen auf eine Zeile nennt ihren
Zustand im Alarmband, zum Beispiel `VERSORGUNG: Kein PD mini antwortet: Schalte die Servoversorgung selbst. Oder richte einen auf SUPPLY ein.`, außer das Tippen
behebt ihn. PORT öffnet die Portliste, WINKEL die Liste WINKELQUELLE
([Servo](Servo-de.md#winkelquelle)), die rote Zeile VERSORGUNG über 6.0V die
HV-Warnung. Keine Zeile nimmt einen Druck an,
solange ein anderer Druck gehalten wird oder die Schritte von ARM laufen.
NULLPUNKT nimmt sein Tippen bei ARMED und bei SAFE: ein Nullpunkt treibt
nichts an, und das Ruder steht in Neutrallage, während das Servo
ZENTRIEREN hält.

NULLPUNKT auf LIVE ist der Nullpunkt, von dem GEMESSEN misst; nach dem
Tippen zeigt GEMESSEN an dieser Stellung +0.0°. Er gilt für jede Winkelquelle:

| WINKELQUELLE | Ein Tippen mit Messwert | Zeigt GESETZT |
| --- | --- | --- |
| AS5600 | nimmt den aktuellen Zählerstand, 0 bis 4095, als SENSOR-MITTE und fordert ein Speichern an: dieselbe Einstellung wie SENSOR-MITTE in den Listen von LIVE und RUDER und SETUP > SENSORS > AS5600-Mitte | SENSOR-MITTE ist nicht 0, ihre Vorgabe, oder seit dem Start des Panels wurde ein Zählerstand übernommen; eine Mitte von vor einem Neustart zeigt GESETZT |
| IMU | fordert den eigenen NULLPUNKT der IMU an, den von SETUP > WIRELESS > IMU: alle IMU-Winkel, Rollen, Nicken und Gieren, ab der aktuellen Stellung. Er verwirft den Nullpunkt und MAX von RUDER auf der IMU, wie jener NULLPUNKT | die IMU meldet ihren Nullpunkt gesetzt; der Nullpunkt der IMU gilt bis zum Neustart |
| NODE | fordert den eigenen NULLPUNKT des Winkelmoduls an; abgelehnt mit dem Grund im Alarmband, solange das Modul warmläuft | der Nullpunkt des Moduls ist gesetzt |

Ohne Messwert seit dem aktuellen Verbindungsaufbau, nach einem
Verbindungsverlust bis ein neuer Messwert eintrifft, solange der AS5600
keinen Magneten meldet oder ohne gültigen Messwert der IMU oder des Winkelmoduls nimmt ein Tippen
nichts und nennt den Zustand der Zeile im Alarmband: `SETZE DEN NULLPUNKT
MIT DEM RUDER IN NEUTRALLAGE`, oder `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` bei
einer Zeile, die GESETZT zeigt. NULLPUNKT auf RUDER ist der eigene
Ausschlag-Nullpunkt von RUDER ([Ruderausschlag](Servo-de.md#ruderausschlag))
und ändert keine SENSOR-MITTE. Aktuelle Einschränkung: ein Zählerstand 0,
als SENSOR-MITTE übernommen, zeigt bis zum Neustart GESETZT und danach
`NICHT GESETZT`.

Die Schritte von ARM prüfen die Schiene in jedem Frame neu, bis sie das
EIN des PD mini anfordern. Eine Schiene, die bis dahin von anderswo
gespeist wird, beendet sie abgelehnt, alle Ausgänge aus. Aktuelle
Einschränkung: vom EIN des PD mini bis zu seiner Rückmeldung, bis zu
1000ms, kann der INA3221 eine an die Schiene angeschlossene Versorgung
nicht vom Ausgang des PD mini unterscheiden. Eine in dieser Zeit
angeschlossene Versorgung speist die Schiene neben dem PD mini, und die
Schritte schalten ARMED.

![LIVE auf dem rbmod-Carrier: PORT-PWM und PROG 5V hinter Pfeilen, ARM schaltet sie ein](img/de/servo-rbmod.png)

RUDER AUTO und LIMIT RUN behalten die Taste PORT und zeigen eine Karte
BEREIT an der Stelle des Ausgangsfelds: Zeilen von 30px ab y 96, je zehn,
so viele, wie die Karte über der Schienenzeile bei y 404 fasst, jede mit einem
[Zeichen](#die-zeichen-einer-ready-zeile), einer Bezeichnung von 10 Zellen und
einem Zustand von 20. Jeder Zustand
steht auf einem erhabenen Schild von 24px Höhe, sein rechtes Ende um 30°
gegen die Senkrechte geschnitten, und die Schilder einer Karte teilen die
linke Kante, die der breiteste angezeigte Zustand braucht: sein Text, je
9px links und rechts und der Schnitt von 14px. Die Mitte
ihrer Fußleiste ist 2s HALTEN: ARM + START, das PORT-PWM und die
Versorgung einschaltet, auf ihre Rückmeldung wartet, ARM schaltet und den
Lauf in einem Halten startet
([Servo: AUTO-Endpoints](Servo-de.md#auto-endpoints),
[Servo: Starten](Servo-de.md#starten)). Nichts vom Ausgangsfeld nimmt auf
einem der beiden Bildschirme einen Druck an. Ein Tippen auf BEREICH, PULS
MIN bis PULS MAX, öffnet das Servoprofil mit PULS MIN im Blick. Die
Testaufzeichnungen haben auf keiner der beiden vollen Karten eine Zeile:
ihre OPTIONEN-Listen führen sie, neben dem Namen des Prüflings.

TEST zeigt an derselben Stelle eine Karte BEREIT: acht Zeilen ab y 96,
PORT, MESSGERÄT, WINKEL, PD MINI, STUFEN, BEREICH, ARM und LOG, und die
Schienenzeile bei y 404. WINKEL nennt die Winkelquelle, gelb, solange sie
eingeschaltet ist und nicht antwortet; sie verweigert nichts,
und ein Tippen darauf öffnet die Liste WINKELQUELLE
([Servo](Servo-de.md#winkelquelle)). Ein Tippen auf BEREICH öffnet die
OPTIONEN-Liste von TEST bei ihrer Zeile Bereich. LOG zeigt die
Testaufzeichnungen: `EIN`, oder `AUS` hinter einem Strich, dann schreibt ein Lauf
keine Datei. Ein Tippen schaltet sie um und speichert; während eines Laufs
oder seiner Startschritte wird es mit `LOG: Der Lauf behält seine
Einstellung. Schalte nach dem Lauf um.` abgelehnt, und die Zeile zeigt den
Stand vom Start des Laufs. LOG verweigert nichts. Die Mitte seiner Fußleiste ist 2s HALTEN: ARM + START, das
PORT-PWM einschaltet, wo der Port es braucht, ARM schaltet und den
automatischen Test in einem Halten startet; die Stufen des Laufs schalten
den PD mini bei der Spannung jeder Stufe. Während des Laufs lautet die
Taste TEST BEENDEN und beendet den Lauf beim Drücken. Die Grafik dessen,
was das Servo speist, steht im linken Feld unter den Grenzen von SUPPLY.

KST und HITEC behalten die Taste PORT und zeigen an der Stelle des
Ausgangsfelds eine Karte BEREIT: PORT, die Versorgung, die VERBINDEN der
Sitzung schaltet, und SERVO, das gelesene Servo; HITEC hat unter PORT
zusätzlich SERIE, D-SERIE oder KLASSISCH, deren Tippen die beiden über dem
linken Feld öffnet, solange die Sitzung keinen Port hält. Solange
die Versorgung EIN zeigt, schaltet ein Tippen auf ihre Zeile sie aus, auch
unter einem Feld über dem linken Feld. Die Mitte ihrer Fußleiste ist
WERTE SCHREIBEN der Sitzung; keiner der beiden Bildschirme hat ARM
([Programmierer](#programmierer)).

![RUDER AUTO auf dem rbmod-Carrier, die Folge ARM + START wartet auf die Rückmeldung von PROG 5V](img/de/servo-rudder-auto-start-rbmod.png)

PROG 5V, eingeschaltet von ARM auf LIVE, SWEEP oder RUDER oder von ARM +
START auf LIMIT RUN und RUDER AUTO, bleibt von einem SERVO-Bildschirm
zum nächsten an, auch auf dem Hub, und schaltet aus, sobald SERVO zu einem anderen Bildschirm
verlassen wird. Das Ende eines Laufs von LIMIT RUN oder RUDER AUTO schaltet es aus.

Tastenfeld, Tastatur, Liste, Warnung, Bestätigungsdialog oder
Servoprogrammierung verdecken das linke Feld bis zum Feldboden. Das
rechte Feld, die Taste PORT und die Fußleiste bleiben sichtbar.

LIVE zeigt oben links den Winkel des Ruderhorns, darunter in SAFE
`ZUERST ARM`, sowie das Servo-Zifferblatt mit 150px Radius. Am unteren
Rand stehen drei gleich breite Anzeigen: SOLL-PULSBREITE in Mikrosekunden,
GEMESSEN in Grad und STROM in Ampere. Name und Einheit stehen über 44px
hohen Ziffern; die Anzeigen enden 8px über dem Feldboden. +90 und -90
stehen links ihrer Skalenstriche.

Zahlen, die nicht in ihre 198px breite Spalte passen, etwa ein auf
`-1000000.00` begrenzter Strom, verwenden eine kleinere Schrift. Diese
Anzeigen erscheinen nur auf LIVE; die anderen Bildschirme zeigen den
Strom in der Zeile über der Grafik.

Das Ruderhorn wird mit Subpixelgenauigkeit gezeichnet. Seine Spitze liegt
98px von der Welle entfernt, bewegt sich 1,7px pro Grad und bleibt bei
jedem Schritt höchstens 0,1px von der berechneten Position entfernt.
Eine Bewegung zeichnet nur die umschließenden Rechtecke der alten und
neuen Position in jedem Bildpuffer neu, etwa 160px breit, sowie die
Ziffern für Winkel, SOLL-PULSBREITE und GEMESSEN. Die beiden Felder
werden nicht vollständig neu gezeichnet.

Ziehe bei ARMED auf dem Bogen des LIVE-Zifferblatts, um eine Position
vorzugeben. Der kräftige Arm zeigt die gemessene, der blasse die
angeforderte Position. Ihr Abstand entspricht der Verzögerung des Servos.
Ringe um die Spitze pulsieren, solange das Servo angesteuert wird.

Beim Abheben bleibt die Position gehalten: Die Seite wiederholt den
letzten Befehl alle SERVO_HOLD_MS. **FREIGEBEN** führt die Ruder in die
Mitte ihres Wegs zurück, lässt die Pins aber zugeordnet und pulsend.
Erst SAFE beendet die Pulsflanken; das Verlassen von SERVO schaltet
ebenfalls auf SAFE.

Der eingeschaltete Drehknopf bewegt das Ruderhorn auf LIVE, SWEEP, RUDER
und RUDER AUTO von seiner aktuellen Position aus
([der Knopf](#panel-der-drehknopf)). Auf dem Hub, TEST, LIMIT RUN, KST,
HITEC, in einer Liste und unter offenen Dialogen hat er keine Wirkung.
Auch eine Drehung im Frame, in dem ein Bildschirm wieder erscheint, wird
ignoriert; die nächste wirkt.

Nur ein Finger zieht das Zifferblatt. Ein zweiter Druck irgendwo auf der
Seite beendet die Ziehbewegung, ebenso wie bei TEMPO. Der Filter hält
beim erreichten Winkel an. Drücke erneut auf das Zifferblatt, um eine
neue Ziehbewegung zu beginnen.

Der erste Druck gibt den berührten Winkel sofort vor. Die anschließende
Ziehbewegung durchläuft einen einpoligen Filter mit 20ms Zeitkonstante
(`SV_DRAG_TAU_MS`), berechnet aus der Dauer jedes Frames. So verhält er
sich bei 30, 60 und 120 Frames pro Sekunde gleich. Das gezeichnete
Ruderhorn und der gesendete Puls folgen dem gefilterten Winkel; bei
90°/s Fingerbewegung liegen sie 1,8° zurück.

Der Filter gleicht die unterschiedlichen Intervalle der Touch-Abfragen
(10,5ms) und Frames (16,6ms) aus. Bei 90°/s bewegt sich das Ruderhorn
1,0° bis 1,8° pro Frame, ungefiltert wären es 0,5° bis 2,1°. Nach normalem
Loslassen läuft das Ziel bis zum letzten Fingerwinkel weiter und legt
99% des Restwegs in 100ms zurück.

Jeder andere Befehl beendet den Filter sofort: SAFE, DISARM, STOP,
FREIGEBEN, ZENTRIEREN, SWEEP oder eine Knopfdrehung, selbst wenn sie
denselben Puls wie der letzte Filterbefehl ergibt. Auch eine vorzeitige
Unterbrechung der Ziehbewegung beendet ihn: ein Finger auf dem Statusband,
STOP oder Alarmband, ein Druck mit der Track-ID des ziehenden Fingers,
nachdem dessen Abheben verloren ging, oder das Hineingleiten des ziehenden
Fingers ins Statusband. Ein zweiter Finger an anderer Stelle der Seite lässt
die Ziehbewegung weiterlaufen: Auf SPEED ändert er die Rate, und die
laufende Bewegung übernimmt sie. Ein zweiter Finger auf dem Zifferblatt
nimmt dem ersten nichts; ZENTRIEREN, SWEEP und FREIGEBEN unter einem
zweiten Finger beenden die Ziehbewegung und übernehmen das Ruderhorn. Der Filter stoppt am erreichten Winkel
und sendet keine weiteren Befehle. In SAFE bewegt er nichts. Das nächste
ARM beginnt in Ruhelage ohne verbleibende Zieheingabe.

SERVO steuert die der Rolle Ruder zugeordneten Kanäle. Pins und Protokolle
ergeben sich aus deren Zuordnung. Die acht PPM-Kanäle zählen ebenfalls
als Ruder; ein zugeordneter PPM-Ausgang folgt SERVO wie ein SERVO-PWM-Ausgang.
Ohne zugeordneten Ruderkanal sendet die Seite keinen Positionsbefehl und
kein Pin bewegt sich.

TEMPO begrenzt die Bewegung des Ausgangs in Grad pro Sekunde des
Ruderhornwegs. Bei 100% werden Befehle unmittelbar weitergegeben; das
Servo bewegt sich mit seinem eigenen Tempo. Unter 100% verändert der
Prüfstand den Sollwert entlang einer Rampe. Bei 30% dauert derselbe Weg
dreimal so lange wie bei 90%. Eine Änderung gilt sofort für eine gehaltene
Position. Ohne Rückmeldung folgt die Zeichnung demselben Tempo; bei 100%
springt sie direkt zur angeforderten Position.

**Vor jeder Servobewegung ARM.** ARM aktiviert die Ruderausgänge und einen
pulsenden PROG-PORT. Gas-Ausgänge senden dabei keinen Puls
([Ein Arm für eine Rolle](Link-de.md#ein-arm-für-eine-rolle)). Sind die
Ruderausgänge SAFE, schreibt der IOmcu Pulse der Länge null auf die
PWM-Pins und die Seite nimmt keine Position an. Die Sollposition ändert
sich nur, wenn das Servo ihr folgen kann.

ARM benötigt dieselbe 2s-Haltegeste und denselben Farbwechsel wie auf
MOTOR & ESC. In ARMED schaltet ein Druck auf SAFE. Auch das Verlassen von
SERVO schaltet auf SAFE und gibt den Pin frei. Eine unsichtbare Seite
kann so weder ein Servo halten noch den Prüfstand ARMED lassen.

Auf LIVE, SWEEP und RUDER schaltet ARM auch ein, was aus ist und was ARM
schalten kann: PORT-PWM auf einem Programmierport, dann PROG 5V auf dem
rbmod-Carrier oder den Ausgang des PD mini. Der Hinweis des Haltens lautet
`Halte 2s: Port und Versorgung gehen an, dann ARM.`, und die Taste blinkt
300ms, wenn das Halten auslöst. Das Halten führt dann die gemeinsamen
Schritte des Starts von RUDER AUTO aus: PORT-PWM, die Versorgung, ihre
Rückmeldung in 1000ms, ARM, ARMED in 500ms. Die Taste nennt jeden Schritt
in Gelb, `RÜCKMELDUNG ...`; ein Tippen darauf beendet
sie mit allem aus. Ein Schritt, der scheitert, schaltet alle Ausgänge aus
und nennt sich im Alarmband, zum Beispiel
`PROG 5V FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`; das Band geht, wenn
der Bildschirm verlassen wird. Ist nichts aus,
schaltet das Halten sofort auf ARMED.

Der IOmcu weist jedes ON einer Versorgung ab, solange sein Failsafe
ausgelöst ist (FEHLER 01, zum Beispiel nach einem Neustart nur des
Panels). Zeigt das Band beim Halten FEHLER 01 und kein FEHLER 10, beginnen
die Schritte mit FAILSAFE LÖSEN: Das Panel schreibt CLEAR, dasselbe
Schreiben wie vor dem Schalten auf ARMED, bei SAFE, und liest STATUS erneut.
FEHLER 01 muss innerhalb von 500ms erlöschen; sonst enden die Schritte mit
allem aus und `FAILSAFE LÖSEN FEHLGESCHLAGEN: NACH 500ms NOCH AUSGELÖST`.
FAILSAFE LÖSEN hebt nur auf, was das CLEAR von ARM aufhebt. FEHLER 10, ein
gedrückter STOP und ein Programmierer, der einen Port hält, bleiben. Bei
einem FEHLER 01, der erst nach dem ON der Versorgung gelesen wird, enden die
Schritte sofort mit `Das Netzteil bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.` und warten auf keine Rückmeldung. Bei FEHLER 10
enden sie sofort mit `Das Netzteil bleibt aus: kein Heartbeat (FEHLER 10). Prüfe STOP-Taster und Heartbeat-Leitung.`

AUSGANG EIN und PROG 5V EIN auf SUPPLY sowie die Servoversorgung und PROG 5V
EIN auf RECEIVER beginnen mit demselben FAILSAFE LÖSEN. Am Ende des 2s-Haltens
schreibt das Panel CLEAR, wenn der Prüfstand SAFE ist, FEHLER 01 als einziger
Fehler steht, kein STOP gesetzt ist, kein Port gehalten wird und der Link
steht. Das ON geht, sobald FEHLER 01 erloschen ist; vorher ist nichts an. Nach
500ms endet das Halten mit `FAILSAFE LÖSEN FEHLGESCHLAGEN: NACH 500ms NOCH
AUSGELÖST` und ohne ON. Ein STOP in der Wartezeit verwirft das ON
([Arm-Latch](Safety-de.md#arm-latch), `test_on_clear`).

Bei ARMED, einem gehaltenen Port oder einem weiteren Fehler neben FEHLER 01
wird das ON nicht gesendet, und das Alarmband sagt es. Weist das Panel oder
der IOmcu ein ON von AUSGANG auf SUPPLY oder der Servoversorgung auf RECEIVER
ab, erscheinen die zwei Warnungen von oben. Bei PROG 5V EIN lauten sie
`PROG 5V bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.` und `PROG 5V bleibt aus: kein Heartbeat am IOmcu. Prüfe STOP-Taster und Heartbeat-Leitung.` Das Lösen von STOP löscht FEHLER 01 auf jedem Bildschirm, FEHLER
10 nicht (`test_supply_refused`).

ARM lässt den PD mini aus, wenn sein Sollwert über 6.0V liegt: nur die
HV-Warnung von AUSGANG EIN schaltet ihn dann ein, und ein Tippen auf die
rote Zeile VERSORGUNG öffnet sie. ARM lässt ihn auch aus neben einer
Schiene, die ein INA3221 bei PD mini aus mit 3.0V oder mehr misst; ohne
INA3221-Fenster auf der Schiene misst sie nichts, und ARM schaltet den PD
mini ein. Eine rote Zeile lehnt das Halten ab und nennt sich im
Alarmband.

Auf diesen drei Bildschirmen schalten DISARM, STOP, ein Fehler und eine
verlorene Verbindung alle Ausgänge aus: den Prüfstand auf SAFE, PROG 5V
und den Ausgang des PD mini. Ein Verlassen schaltet auf SAFE und den PD
mini aus; PROG 5V bleibt zwischen den SERVO-Bildschirmen an.

Die Bedienelemente verhalten sich je nach Zustand so:

| Bedienelement | SAFE | ARMED |
| --- | --- | --- |
| Das Zifferblatt | abgelehnt: kein Befehl, Horn und SOLL-PULSBREITE bleiben | fordert die Stellung unter dem Finger an |
| Drehknopf | abgelehnt; die Drehung wird nicht gespeichert | bewegt das Horn vom befohlenen Wert aus |
| -10us, +10us auf RUDER, solange `Drehknopf` AUS ist oder der Knopf nicht antwortet | abgelehnt; gedimmt gezeichnet | verschiebt den Puls um 10us vom befohlenen Wert aus, Halten wiederholt; ein Halten endet an WEG oder an PULS MIN oder MAX, je nachdem, was zuerst kommt |
| ZENTRIEREN | abgelehnt; gedimmt gezeichnet | fordert PULS MITTE plus TRIMMUNG an |
| SWEEP, PAUSE, PAUSIERT | abgelehnt; gedimmt gezeichnet | startet, pausiert und setzt den Sweep fort |
| FREIGEBEN | sendet die Freigabe; der gezeigte Wert bleibt | zentriert die Ruderflächen; der gezeigte Wert wird zur Ruhelage |
| TEMPO | wird gesetzt; sendet nichts | wird gesetzt; eine gehaltene Stellung wird mit der neuen Rate erneut gesendet |
| Die Liste des Hubs: TYP, PULSRATE, PULS MIN, MITTE und MAX, TRIMMUNG, WEG, UMKEHREN | werden auf dem Hub gesetzt, wo der Prüfstand SAFE ist; das nächste ARM ruht unter ihnen | nicht erreichbar: das Verlassen eines Funktionsbildschirms zum Hub schaltet auf SAFE |
| PORT | ein Tippen öffnet die Liste mit OUTPUTS und den 4 Programmierports | gesperrt; nennt die Sperre im Alarmband |
| SET V, SET A auf LIVE, SWEEP und RUDER | ein Tippen öffnet das Tastenfeld | ein Tippen öffnet das Tastenfeld |
| Die Zeilen von BEREIT auf LIVE, SWEEP und RUDER | ein Tippen behebt die Zeile oder nennt ihren Zustand | kein Druck |
| 2s HALTEN: ARM + START auf TEST | schaltet ARMED und startet den Lauf nach der Haltegeste | startet den Lauf nach der Haltegeste |

In SAFE ist das Ruderhorn abgeblendet und LIVE zeigt `ZUERST ARM`.
Ruderhorn und SOLL-PULSBREITE behalten die zuletzt angesteuerte Position,
nach einem Neustart PULS MITTE. Eine in SAFE geänderte Pulsbreite ändert
die für diesen Winkel angezeigten Mikrosekunden; WEG begrenzt den Winkel
nicht.

Die Spalte SAFE gilt bereits, sobald die Seite DISARM anfordert, durch
Antippen oder Verlassen, oder STOP bei ARMED gedrückt wird, bevor die
SAFE-Meldung eintrifft. Sweep, Pause, gehaltene Position und automatischer
Test enden mit dieser Anforderung.

Bei ARM wird die Sollposition zur Ruhelage der Pins: der Mitte zwischen
den Kanalendpunkten, 1500us bei STANDARD PWM oder 760us bei NARROW 760,
ohne TRIMMUNG. Ohne Rückmeldung erscheint das Ruderhorn sofort dort.
Die erste Ziehbewegung oder Knopfdrehung beginnt bei diesem Wert,
unabhängig von der vorherigen Anzeige. Eine Drehung um 1% mit STANDARD
PWM fordert 1510us an. Eine Änderung von Typ oder Pulsbreite in ARMED
vor dem ersten Positionsbefehl verschiebt Ruhelage und Anzeige gemeinsam.

Liegt beim Wechsel auf ARMED oder SAFE oder bei einem Stopp ein Finger
auf dem Zifferblatt, kann er nichts ändern. Hebe ihn ab und drücke erneut.
Eine noch nicht gesendete Position, ein Sweep oder eine Pause wird beim
Wechsel auf SAFE oder beim Stopp verworfen. Eine Knopfdrehung in diesem
Zustand wird zurückgenommen; die Anzeige kehrt zum Wert davor zurück.

FREIGEBEN in ARMED stellt dieselbe Ruhelage wie ARM her: 1500us bei
STANDARD PWM oder 760us bei NARROW 760, ohne TRIMMUNG. Die Sollposition
folgt; das Ruderhorn wird mit TEMPO dorthin laufend gezeichnet. Eine
Ziehbewegung endet. Drücke auf das Zifferblatt, um wieder eine Position
vorzugeben. Die nächste Knopfdrehung beginnt an der Ruhelage: 1% mit
STANDARD PWM fordert 1510us an.

Dasselbe gilt für die Freigabe am Ende eines automatischen Tests oder
nach einer Änderung von Typ oder Pulsbreite bei ruhendem Ausgang. Pro
Frame wartet ein Befehl. Treffen Position und FREIGEBEN im selben Frame
ein, wird der spätere Befehl gesendet und angezeigt. Eine Knopfdrehung
wird verworfen, wenn in diesem Frame FREIGEBEN wartet.

Die Typzeile auf LIVE, SWEEP und RUDER zeigt den aktiven Typ, die
Pulsrate und den Pulsbereich. Einstellungen, die ein ungeeignetes Servo
zerstören können, haben einen roten Rand und das Warnzeichen. Die 32px hohe Typzeile
zeigt `STANDARD PWM  50Hz  1000-2000`: Typ, Pulsrate und PULS MIN bis
PULS MAX in Mikrosekunden, mit je zwei Leerzeichen. Die längste Zeile, ein
Typ mit 13 Zeichen bei 560Hz und zwei vierstelligen Endwerten, braucht 32
der 35 verfügbaren Zeichen. Deshalb trägt der Pulsbereich keine Einheit.
Eingetragene Pulsbreiten erscheinen sofort.

Die Schienenzeile der Karte BEREIT bei y 404, auf LIVE, SWEEP und RUDER
bei y 412, zeigt die Servoschiene, wie ihr Messgerät sie misst: den Namen
des Messgeräts, dann die Spannung in Hundertstel Volt und den Strom in
Tausendstel Ampere, `5.02V  0.120A`. STROM auf LIVE zeigt den Strom
zusätzlich in Hundertsteln. Die Legende über der Grafik jedes
Funktionsbildschirms zeigt die Leistung in Hundertstel Watt, `0.60W`.

| Messgerät der Servoschiene | Name in der Zeile | STROM auf LIVE, die Zeile und der Verlauf auf TEST zeigen |
| --- | --- | --- |
| ein INA3221-Kanal | `INA`, die Adresse seines Bausteins und der Kanal: `INA 0x41 CH2` | das letzte 50ms-Fenster des Kanals: den mittleren Strom, die mittlere Busspannung auf der Lastseite des Shunts und ihr Produkt. Ein Punkt in der Grafik je Fenster, 20 in der Sekunde |
| der PD mini | `PD MINI` | die letzte Abtastung des Netzteils. Ein Punkt je Abtastung |
| das Modell, solange kein IOmcu antwortet | `PD MINI` | die letzte Abtastung des Netzteils: die des Netzteilmodells unter dem SIMULATION-Wasserzeichen, und keinen Messwert, wenn der Abschnitt PD MINI der SUPPLY-Optionen den PD mini einschaltet, der ohne Verbindung nicht antwortet |

![Der INA3221 als Messgerät](img/de/servo-ina.png)

Der Name bleibt in beiden Sprachen `PD MINI`. Ist der PD mini im Abschnitt
PD MINI der SUPPLY-Optionen ausgeschaltet, verwendet das Panel sein
Netzteilmodell. Dann folgt SIMULIERT (englisch SIMULATED) in der
Warnfarbe ein Zeichen nach dem Namen in der Zeile. Es erscheint und
verschwindet mit dem Modell.

Bei einem INA3221-Messgerät nennt die Zeile den Kanal, `INA 0x40 CH1` bis
`INA 0x43 CH3`, und zeigt unabhängig vom Netzteilmodell kein SIMULIERT.
Es ist der Kanal, der das Ziel des Servotesters überwacht
([SENSORS](#sensors-die-ina3221-bausteine)). Vor IOmcu-Protokoll 4.25 ist
das CH1 des einzelnen über SENSE ausgelesenen Bausteins.

![Das Modell des Panels als Netzteil](img/de/servo-model.png)

Auf dem [rbmod-Carrier](Carrier-de.md#versorgung) zeigt kein
SERVO-Bildschirm das Feld PROG 5V. Auf LIVE, SWEEP und RUDER nennt die
Zeile VERSORGUNG PROG 5V, und ARM schaltet sie ein; auf LIMIT RUN und
RUDER AUTO tut es ARM + START. Auf KST und HITEC zeigt die Zeile der
Versorgung EIN, solange die 5V an sind, und ein Tippen schaltet sie aus.
Hält ein Programmierport die 5V, schaltet das Tippen nichts, und das
Alarmband meldet `Eine Programmierung belegt einen PROG-Port und dessen 5V. Tippe dort auf VERLASSEN.` Beim Verlassen von SERVO werden die von ARM, von ARM +
START oder von VERBINDEN der Servoprogrammierung eingeschalteten 5V
abgeschaltet, auch nach einer Sitzung, die sie aus- und eingeschaltet hat.
Solange eine Sitzung den Port hält, bleiben die 5V an und gehen mit der
Portfreigabe aus, außer SERVO wurde zuvor wieder geöffnet; wird SERVO in der
Auszeit des Versorgungszyklus der Sitzung verlassen, kommen die 5V nicht
wieder. Ein laufendes VERBINDEN wird abgebrochen, und seine 5V gehen aus.

SUPPLY zeigt das Feld PROG 5V ([Netzteil](#netzteil)); die Regeln stehen
unter [Carrier, Das Feld PROG 5V](Carrier-de.md#das-feld-prog-5v). Nach
jedem ON, dem des Felds, von ARM oder einer Sitzung, müssen die 5V
innerhalb von 200ms 4750mV oder mehr lesen; sonst SAFE, alle Ausgänge aus
und die Bandmeldung `PROG 5V FEHLT: 3.1V NACH 200ms. VERSORGUNGSSPANNUNG PRÜFEN`.
Zwei Fenster unter 3000mV danach lösen denselben Fehler aus, mit
`PROG 5V brach ein (INA3221 0x40 CH3: 0.12V), alles aus. Prüfe Servo und Kabel.`
([Carrier, PROG 5V fehlt oder ausgefallen](Carrier-de.md#prog-5v-fehlt-oder-ausgefallen)).
Solange der PD mini den Eingang des Carriers unter 13,5V liest, zeigt die
Zeile PROG 5V der Karte BEREIT auf KST, HITEC, LIMIT RUN und RUDER AUTO
`EINGANG 5.1V < 15V` in Rot, und VERBINDEN und ARM + START werden mit
`EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN` abgelehnt
([Carrier, Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)).

![KST mit dem Eingang bei 5,1V: VERBINDEN abgelehnt](img/de/servo-kst-rbmod-input.png)

![Die KST-Programmierung hält die 5V](img/de/servo-kst-rbmod.png)

Das Messgerät wird bei jeder Abfrage gewählt
([die Strommonitore](#sensors-die-strommonitore)). Der INA3221 übernimmt,
nachdem seine Bedingungen 1000ms lang erfüllt sind. Der PD mini übernimmt
ab der ersten Abfrage, in der eine Bedingung entfällt.

- Ein Strom hat ein Vorzeichen. STROM auf LIVE zeigt ihn in Hundertstel
  Ampere, `0.41A`, `-0.02A`, `-1.64A`; ein Messwert, der auf null rundet,
  ist `0.00A`. Die Schienenzeile zeigt ihn in Tausendsteln, `0.412A`,
  `-0.004A`.
- Ein Messwert, der nicht ankam, ist `---` in STROM auf LIVE, `--V` oder
  `--A` in der Zeile und eine Lücke im Verlauf auf TEST: noch keine
  Abtastung, ein Netzteil, das nicht antwortet, kein Fenster seit dem
  Verbindungsaufbau, ein Fenster ohne Messungen dieser Größe.
- Ein Fenster, in dem eine Messung das Ende des Messbereichs des INA3221
  erreicht hat, 1,638A oder -1,638A an einem Shunt von 0,1Ω, zeigt seinen
  Mittelwert, wie er ist, in der Warnfarbe in STROM auf LIVE. Die
  übersteuerten Messungen zählen in diesem Mittelwert mit dem Ende des
  Bereichs.

  ![Ein übersteuertes Fenster](img/de/servo-clipped.png)

- Verbindungsverlust löscht das letzte INA3221-Fenster. Die Anzeigen zeigen
  `---` und `--`, bis ein neues Fenster eintrifft oder das Messgerät wechselt.
- Der Wechsel zum INA3221 oder von ihm weg leert die Grafik. Ihre Kurve
  gehört immer zum genannten Messgerät. Jedes Fenster und jede
  Netzteilabtastung trägt das bei ihrer Abfrage gewählte Messgerät.
  Werte von vor dem Wechsel werden ausgeschlossen; kein späterer fehlt.
  Die Skala beginnt bei 0, negative Ströme liegen daher am unteren Rand.
- Ändern sich Ziffern oder Farbe von STROM auf LIVE, wird nur diese
  Zahlenanzeige neu gezeichnet.

Der automatische Test verwendet das beim Start des Laufs ausgewählte
Messgerät der Servoschiene: den INA3221-Kanal, wenn dieser die Schiene
misst und der PD mini das Netzteil ist; sonst den PD mini oder, bei
simuliertem Netzteil, das Modell
([Der Strommesser des Laufs](Servo-de.md#der-strommesser-des-laufs)).

GEMESSEN zeigt den Ruderhornwinkel aus der gewählten Quelle AS5600, IMU
oder Winkelmodul, in Zehntelgrad von -180,0° bis +179,9°. Der AS5600 wird 20-mal pro
Sekunde ausgelesen; sein Winkel bezieht sich auf den Mittenwert,
SENSOR-MITTE. Die Zeile NULLPUNKT auf LIVE setzt diese Mitte aus dem
aktuellen Zählerstand, bei WINKELQUELLE IMU den Nullpunkt der IMU, bei
NODE den des Winkelmoduls. Der AS5600 muss unter SETUP > SENSORS eingeschaltet sein, antworten und seinen Magneten
erkennen. Ohne Antwort oder Magnet (STATUS MD nicht gesetzt) erscheint
`---`; der Zählerstand ist dann kein gültiger Winkel. Ein zu schwacher
oder zu starker Magnet lässt den Winkel sichtbar; das Alarmband nennt
die Ursache.

Bei gewählter IMU oder gewähltem Winkelmodul verwendet GEMESSEN die
eingestellte Achse und das Vorzeichen. Ohne gültigen Wert der gewählten Quelle steht dort `---`.
Ist AS5600 gewählt, aber ausgeschaltet, liefert stattdessen eine vorhandene
Servorückmeldung den Winkel. SOLL-PULSBREITE daneben zeigt Mikrosekunden.

**Das Netzteil lässt sich auch hier einstellen.** Unter den Zeilen von BEREIT
auf LIVE, SWEEP und RUDER zeigen SET V und SET A Spannungssollwert und
Strombegrenzung von SUPPLY. Beide Seiten verwenden dieselben Werte; eine
Änderung gilt sofort auf beiden. Einen Ausgangsschalter gibt es hier nicht:
ARM schaltet das Netzteil ein, DISARM und STOP schalten es aus. Am
Programmierport des rbmod-Carriers steht dort PROG 5V mit festen 5V, ohne
Druck.

- Tippe auf einen Sollwert, um das Tastenfeld über dem linken Feld zu
  öffnen. Werte außerhalb der Grenzen werden wie auf SUPPLY begrenzt.
- Bei eingeschaltetem Ausgang wartet ein eingegebener Sollwert auf
  AUSGANG IST EINGESCHALTET mit ÜBERNEHMEN und ABBRECHEN. Ausgenommen ist
  ein ausgeschaltetes TASTENFELD unter SUPPLY > OPTIONEN > RÜCKFRAGE IM
  BETRIEB. Die Rückfrage schließt unbeantwortet bei ausgeschaltetem
  Ausgang oder STOP. ÜBERNEHMEN im selben Frame wie STOP ändert nichts,
  auch wenn das Netzteil erst eine Abtastung später AUS meldet.
- Eine Erhöhung von höchstens 6,0V auf mehr als 6,0V öffnet NUR HV-SERVOS.
  Standardservos sind für 4,8 bis 6,0V ausgelegt. Darüber darf nur ein für
  diese Spannung spezifiziertes HV-Servo (High Voltage) betrieben werden;
  ein Standardservo kann sofort zerstört werden. Halte 2s HALTEN ZUM
  ÜBERNEHMEN, um die Spannung anzuwenden. ABBRECHEN verwirft sie, STOP
  beendet das Halten. Bei eingeschaltetem Ausgang ersetzt diese Warnung
  die SUPPLY-Rückfrage und bleibt auch nach dem Ausschalten offen.
  Änderungen einer bereits über 6,0V liegenden Spannung oder eine Eingabe
  auf SUPPLY öffnen diese Warnung nicht.

  ![Die HV-Warnung](img/de/servo-hv.png)

- Lässt VERLASSEN einer KST- oder Hitec-Sitzung den Ausgang mit den
  Sitzungssollwerten eingeschaltet, fragt SERVO unter AUSGANG IST
  EINGESCHALTET nach deren Wiederherstellung:
  `Netzteil-Sollwerte 5.50V 2.00A am eingeschalteten Ausgang wiederherstellen?`
  mit JA und NEIN. JA behandelt die Werte wie eine Eingabe, einschließlich
  NUR HV-SERVOS. NEIN behält die Sitzungssollwerte bis zum nächsten AUS
  ([Servoprogrammierung, Die Versorgung](ServoProgrammer-de.md#die-versorgung)).
  Andere Arten der Portfreigabe lösen diese Rückfrage nicht aus.

- Über einem Spannungssollwert von 6,0V, unabhängig vom Eingabeort, schaltet
  ARM den PD mini nicht ein. Die Zeile VERSORGUNG hat dann ein Kreuz und zeigt
  `TIPPEN: HV-WARNUNG`; ein Tippen öffnet NUR HV-SERVOS mit der Spannung. Nur
  das vollständige 2s HALTEN: AUSGANG EIN dort schaltet ein; STOP beendet das
  Halten.
- Beim Verlassen schaltet SERVO einen Ausgang aus, den es über ARM,
  die HV-Warnung, einen Test oder VERBINDEN eingeschaltet hat. Hält eine
  Servoprogrammierung den Port, bleibt der Ausgang an, damit Sitzung und
  Schreibvorgang nicht unterbrochen werden. Er schaltet bei der
  Portfreigabe aus, außer SERVO wurde zuvor wieder geöffnet. In der Auszeit
  des Versorgungszyklus der Sitzung verlassen, kommt der Ausgang nicht
  wieder. Ein laufendes VERBINDEN wird abgebrochen, und sein Ausgang geht
  aus. Auch eine
  noch ausstehende Einschaltanforderung von SERVO zählt dazu, wenn der
  Port das Netzteil übernimmt. Ein von einer anderen Seite eingeschalteter
  Ausgang bleibt unverändert; einer, den keine Seite eingeschaltet hat, geht
  aus (siehe SUPPLY). Servoprogrammierung, Tastenfelder und Dialoge gehören zu
  SERVO; ihr Öffnen ist kein Verlassen.

**SWEEP führt eine Kurve auf dem IOmcu aus.** Ihr Timing hängt damit nicht
von der Verbindung ab. Die Liste von SWEEP bestimmt KURVE (Rechteck, Sinus
oder Dreieck) und TEMPO (0,05 bis 5 Zyklen pro Sekunde). HALTEZEIT des
automatischen Tests bestimmt die Pause an jedem Ende. Die Kurve liegt
um PULS MITTE. BEREICH ist ein Anteil des erlaubten Wegs, begrenzt durch
WEG und den näheren Wert von PULS MIN und MAX. TEMPO im rechten Feld
begrenzt die Bewegung wie eine Ziehbewegung; TRIMMUNG gilt nicht.

Das Panel berechnet dieselbe Kurve und richtet ihr Timing nach dem Start
des IOmcu aus. Erst nach dessen Bestätigung zeichnet es einen neuen oder
fortgesetzten Sweep; bis dahin bleibt das Ruderhorn an der Ausgangsposition.
Ohne Rückmeldung folgt es danach der Kurve mit TEMPO, ausgehend von der
Position beim IOmcu-Start. Zwei Tipps auf SWEEP im selben Frame heben
sich auf, wenn der erste Befehl noch nicht gesendet wurde. Es wird nichts
gesendet; der vorherige Sweep-Zustand bleibt bestehen.

**PAUSE hält die aktuelle Ausgangsposition.** Während eines Sweeps zeigt
die Taste PAUSE in Rot: der Sweep steuert den Ausgang. Ein Tipp hält den Ausgang dort, wo er
angekommen ist; durch TEMPO kann er hinter der Kurve liegen. Die Taste
zeigt anschließend PAUSIERT mit Füllung in Warnfarbe. Der IOmcu hält die
Position (HOLD des Links, SWEEP-Register 4), weil nur er sie genau kennt.
Ohne Rückmeldung zeichnet das Panel eine Schätzung. Es wiederholt HOLD
alle 100ms (`SERVO_HOLD_MS`) und hält die Pause so über die 500ms-Frist des
IOmcu hinaus aktiv. Die Pause wartet nicht hinter bereits gesendeten
Sweep-Schreibvorgängen.

Tippe auf PAUSIERT, um an der gespeicherten Kurvenphase fortzusetzen,
einschließlich des Fortschritts einer Haltezeit und bereits erreichter
Enden. Diese Phase stammt von der HOLD-Bestätigung des IOmcu, nicht vom
Tipp auf PAUSE. Während des Austauschs laufen IOmcu und Zeichnung mit
dem beim Tipp geltenden TEMPO weiter, höchstens 500ms. Ohne Rückmeldung
setzt das Panel das Ruderhorn dann auf die geschätzte Ausgangsposition
zum Bestätigungszeitpunkt, aus Kurve und Tempobegrenzung berechnet.
Eine inzwischen geänderte TEMPO-Einstellung erreicht den IOmcu erst beim
Fortsetzen.

Nach einem Tipp auf PAUSIERT bleibt das Ruderhorn stehen, bis das
Fortsetzen bestätigt ist. Das Panel fährt dann von der gespeicherten
Phase aus weiter, anhand der Zeitpunkte beider Bestätigungen. Das gilt
auch, wenn der Tipp vor der HOLD-Bestätigung eintrifft: Diese setzt das
Ruderhorn weiterhin auf die gehaltene Position; von dort geht es weiter.

Der IOmcu bewahrt die Phase beim Halten und setzt mit `LINK_SV_RESUME`
(Protokoll 4.6) fort. Der Ausgang nähert sich der Kurve mit TEMPO, bei
100% sofort; meist liegt er bereits darauf. Eine während der Pause
in der Liste von SWEEP geänderte KURVE beginnt stattdessen einen neuen Sweep.

Ein IOmcu vor Protokoll 4.6 oder ein wegen beendeten Haltens abgelehntes
Fortsetzen beginnt die Kurve neu: bei Sinus und Dreieck in der Mitte,
bei Rechteck am ersten Ende. Das Alarmband meldet
`Der IOmcu kann keinen Sweep fortsetzen, er beginnt von vorn. Aktualisiere den IOmcu.` oder
`IOmcu hat das Fortsetzen abgelehnt. Sweep beginnt von vorn.` Auch ein
Tipp auf PAUSIERT nach einem unbeantworteten HOLD beginnt neu, weil der
IOmcu halten oder noch laufen könnte:
`Pause wurde nicht bestätigt. Sweep beginnt von vorn.` Ein Tipp vor einem
HOLD, das das Panel anschließend aufgibt (siehe unten), startet nichts;
die Pause endet mit diesem HOLD.

![Ein angehaltener Sweep](img/de/servo-paused.png)

Wird HOLD 500ms lang nicht wiederholt, hat der IOmcu es freigegeben.
Das Panel gibt dann die Ruder zur Mitte frei und zeichnet das Ruderhorn
dort. Ebenso endet die Pause, wenn HOLD erst nach einer Wiederholung oder
mehr als 500ms beantwortet wird. Der IOmcu könnte freigegeben und an
anderer Stelle wieder gehalten haben; der Winkel ist dem Panel dann
unbekannt. Das Ende der Pause verhindert, dass eine spätere Profiländerung
diesen unsicheren Winkel anfordert.

Verbindungsverlust beendet Sweep und Pause und zeichnet das Ruderhorn in
Ruhelage. Der IOmcu setzt die Ruder 500ms nach dem letzten empfangenen
Schreiben in Ruhe. Nach Rückkehr der Verbindung werden keine alten Sweep-
oder Haltebefehle gesendet; der nächste Tipp startet einen neuen Sweep.

Zifferblatt, ZENTRIEREN, FREIGEBEN, STOP, ein Wechsel auf SAFE und das
Verlassen der Seite beenden laufende und pausierte Sweeps. Die Taste zeigt
wieder SWEEP. Änderungen von Typ, Pulsrate, Pulsbreite, TRIMMUNG, WEG oder
UMKEHREN beenden ebenfalls eine Pause und halten ihren Winkel als Position.
Mit Rückmeldung gilt der zuletzt gemeldete Winkel, dem sich das Servo nach
dem Tipp noch nähern kann; ohne Rückmeldung gilt die gezeichnete Schätzung
zum Bestätigungszeitpunkt. TEMPO ändert die Pause nicht und gilt beim
Fortsetzen. Verlorene Touch-Ereignisse pausieren einen laufenden Sweep
wie PAUSE.

Eine geänderte Einstellung startet einen laufenden Sweep mit neuer Kurve.
Bis zur IOmcu-Bestätigung zeichnet das Panel die alte Kurve mit ihren
ursprünglichen Pulsen und WEG weiter. Jede Bestätigung gehört zu ihrem
Befehl. Ändern sich TEMPO oder KURVE während eines ausstehenden Starts,
kann eine ältere Bestätigung daher nicht den neueren Befehl zeichnen.
Profil- und Pulsratenänderungen gelten sofort.

SWEEP ist in ARMED mit zugeordnetem Ruder, bestehender Verbindung und
IOmcu-Protokoll 4.2 verfügbar; sonst ist die Taste abgeblendet. Der IOmcu
stoppt einen 500ms lang nicht wiederholten Sweep und lässt jedes Ruder
an der erreichten Ausgangsposition.

**TEMPO BEGRENZT DEN SWEEP** steht in der Warnfarbe statt der Beschriftung
TEMPO im rechten Feld, solange TEMPO langsamer ist als die schnellste
Änderung, die die Kurve verlangt. Dann bestimmt TEMPO die Bewegung, nicht
KURVE: Rechteck, Sinus und Dreieck laufen alle als Rampen mit der Rate von
TEMPO und sehen gleich aus, und der Ausgang kann umkehren, bevor er ein Ende
erreicht. Die Zeile folgt den Einstellungen; sie erscheint also schon vor
dem Druck auf SWEEP und ebenso, während ein Sweep läuft. Erhöhe TEMPO im rechten Feld oder senke
TEMPO (die Rate in Hz) oder BEREICH in der Liste von SWEEP, um die Meldung
zu beseitigen. Ein Rechteck springt zwischen seinen Enden, daher erscheint
sie dort bei jedem TEMPO unter 100%. Mit den Vorgaben der Seite SWEEP
(Sinus, 0,5Hz, BEREICH 80%) und WEG +/-90° verschwindet sie
ab TEMPO 63%, beim Dreieck ab 40%.
[Servoverfahren](Servo-de.md#sweep-und-tempo) nennt die Regel.

![TEMPO begrenzt einen Sweep](img/de/servo-sweep.png)

**2s HALTEN: ARM + START beginnt den automatischen Test** in der
Fußleiste von TEST. Er fährt das Servo bei den gewählten
Netzteilspannungen, misst Strom in Ruhe, Bewegung und Halten sowie die
Stellzeit und sucht die Spannung, bei der die Bewegung endet.
[Servoverfahren](Servo-de.md#automatischer-test) beschreibt Methode und Dateien.

Das 600 x 136px große Feld AUTOMATISCHER TEST enthält Laufname, eine
Zusammenfassung wie `4.8V, 6.0V, BROWN-OUT, JE 60s` oder
`..., JE 20 BEWEGUNGEN`, Zustandszeile, letztes Ergebnis mit Dateien und
den Hinweis zur Blockierschwelle. Ein Ergebnis lautet etwa
`ZULETZT: BESTANDEN ATEST004.CSV + .TXT`; ein Abbruch zeigt den Grund in
Warnfarbe, etwa `ZULETZT: ABGEBROCHEN - ERROR LINK`.

Die Karte BEREIT nennt, was das Halten braucht, eine Zeile je Teil:

| Zeile | Haken, an: Blitz | Pfeil: das Halten erledigt es | Kreuz: das Halten wird abgelehnt |
| --- | --- | --- | --- |
| PORT | der Port, der das Servo ansteuert | PORT-PWM aus bei SAFE | ein Port, den eine Programmierung hält; PORT-PWM aus bei ARMED; ein Programmierport des rbmod-Carriers mit festen 5V: `PROG-PORTS LAUFEN MIT FESTEN 5V: KEINE STUFEN` |
| MESSGERÄT | das Messgerät der Servoschiene | - | - |
| PD MINI | der Ausgang und SET A von SUPPLY, die Strombegrenzung des Laufs: `EIN 2.00A` | `EIN BEI START 2.00A`: der PD mini aus, die Stufen des Laufs schalten ihn ein | kein Netzteil antwortet; der PD mini aus, während der INA3221 3.0V oder mehr auf der Schiene misst: `SCHIENE UNTER SPANNUNG BEI PD MINI AUS: FREMD GESPEIST` |
| STUFEN | die Stufen, `4.8-6.0V, BROWN-OUT` | eine Stufe über 6.0V, hinter einem Dreieck: ein Tipp öffnet NUR HV-SERVOS | keine Stufe gewählt; eine Stufe außerhalb der Spannungsgrenzen von SUPPLY |
| BEREICH | die beiden Enden in us | - | BEREICH und WEG legen beide Enden auf PULS MITTE |
| ARM | ARMED | SAFE: das Halten schaltet ARMED; `--` hinter einem Strich, solange ein anderer Grund das Halten sperrt | ein Endlagenlauf oder RUDER AUTO läuft; ein Bericht wird noch geschrieben |

Eine Zeile hat ein Kreuz, sobald einer ihrer Texte das Halten ablehnt; das
Halten ist dann grau. Ein Tipp auf PORT öffnet die Portliste, ein Tipp auf
STUFEN die Liste des automatischen Tests oder bei einer Stufe über 6.0V
NUR HV-SERVOS. Ein Tipp auf PD MINI ohne Kreuz öffnet das Tastenfeld
von SET A innerhalb der Grenzen von SUPPLY
([Servo: Die Strombegrenzung des Laufs](Servo-de.md#die-strombegrenzung-des-laufs)).
Ein Tipp auf MESSGERÄT, solange es PD MINI zeigt, öffnet SETUP > SENSORS
an dem INA3221, dessen Kanal das Ziel des Testers überwacht, sonst am
ersten bestückten, und der Home-Tag führt zu TEST zurück; zeigt es den
INA3221 oder das Modell des Panels, öffnet er nichts. Beide nehmen kein Tippen,
solange der Lauf oder seine Schritte laufen.
Ein roter Text, länger als die 20 Zellen der Zeile, zeigt eine Kurzform:
`5V FEST: OHNE STUFEN`, `ANTWORTET NICHT`, `FREMD GESPEIST`,
`AUSSERHALB GRENZEN`, `PORT-PWM AUS: DISARM`, `SERVOPROGRAMMIERUNG`,
`TEST LÄUFT`, `SCHREIBT BERICHT`. Das Alarmband nennt den ganzen Text
([Servo: AUTO-Endpoints](Servo-de.md#auto-endpoints)).

Der Hinweis zur Blockierschwelle nennt unerreichbare Schwellen:
`Blockierschwelle 2.00A: muss unter Strombegrenzung 2.00A`, wenn Blockierschwelle
mindestens so hoch wie SET A von SUPPLY ist. Andernfalls,
bei INA3221 als Messgerät und einer Schwelle mindestens in Höhe seines
Messbereichs, erscheint
`Blockierschwelle 2.00A: muss unter INA3221-Bereich 1.638A`. Der Werkswert,
1.50A, liegt unter 2.00A und unter 1.638A; mit den Werkswerten erscheint
keiner der beiden Hinweise. Der Hinweis lehnt das Halten nicht ab; siehe
[Blockieren und Konstantstrom](Servo-de.md#blockieren-und-konstantstrom).

Das Halten dauert 2s, weil es auf ARMED schaltet, das Netzteil einschaltet
und das Servo bewegt. Die Einstellungen werden gelesen, wenn das Halten
auslöst; eine Änderung danach gilt für den nächsten Lauf. Der Prüfstand hat
500ms, um ARMED zu melden; danach scheitert die Folge als `ARM: ...`, alle
Ausgänge aus und der Prüfstand SAFE. Bei eingeschaltetem HV-SERVO und einer
Stufe über 6.0V öffnet ein Tipp stattdessen NUR HV-SERVOS mit der höchsten
Stufe; dessen 2s HALTEN: ARM + START schaltet ARMED und startet. Jeder
Neustart schaltet HV-SERVO aus.

TEST bleibt beim Start sichtbar; die Zustandszeile nennt die aktuelle
Stufe. Ein 346px breites Lauffeld unter dem Feld, ab y 204, zeigt Stufe
und Phase sowie neben TEST BEENDEN das Messgerät: `PD mini`, einen
INA3221-Kanal wie `INA 0x41 CH2` oder `SIMULATION`. Der Lauf verwendet bis
zum Ende das beim Start gewählte Messgerät
([Der Strommesser des Laufs](Servo-de.md#der-strommesser-des-laufs)) und
steuert Servo, Sollwerte und Schalter von SUPPLY.

Jedes Ende des Laufs, BESTANDEN und TEST BEENDEN eingeschlossen, schaltet
den Prüfstand auf SAFE; der nächste Lauf schaltet mit seinem Halten wieder
ARMED. Der Lauf endet vorzeitig mit Ausgang aus und zur Mitte
freigegebenem Servo bei TEST BEENDEN (in der Fußleiste oder im Lauffeld),
STOP, SAFE, Verbindungsverlust,
Verlassen von SERVO, Berühren des Zifferblatts, ZENTRIEREN, SWEEP,
FREIGEBEN, Antippen eines Sollwerts, Änderungen von Typ, Pulsen, TRIMMUNG,
WEG, UMKEHREN oder TEMPO, verlorenen Touch-Ereignissen oder den
Netzteilbedingungen in [der Liste](Servo-de.md#was-einen-lauf-beendet).

Nach dem Lauf werden die vorherigen SUPPLY-Sollwerte wiederhergestellt,
unabhängig von der sichtbaren Seite. Das wartet auf den gesendeten
AUS-Befehl und einen danach erfassten Messwert, mit dem das Netzteil
selbst AUS bestätigt. Die Panelanforderung genügt nicht: Der PD mini folgt
erst einen Verbindungsaustausch und eine Modultransaktion später. Keine
Einschaltanforderung darf ausstehen, und AUSGANG EIN darf weder auf SUPPLY
noch auf der HV-Warnung von SERVO gehalten werden. Nach dem Laufende geänderte Sollwerte
bleiben unverändert.

![Ein Lauf](img/de/servo-run.png)

Das Ergebnis bleibt bis SCHLIESSEN im Feld des Laufs und bis zum nächsten Lauf
unter ZULETZT. Es zeigt BESTANDEN, NICHT BESTANDEN oder ABGEBROCHEN mit
Grund, die längste Stellzeit, den höchsten Haltestrom und die in
`USER/LOGS` gespeicherten Dateien: `ATESTnnn.CSV` und `+ .TXT`, sobald der
vollständige Bericht die Karte erreicht hat. Bei Testaufzeichnungen AUS
unter [Setup](#setup) > SD CARD steht `TESTAUFZEICHNUNGEN AUS`; es werden
keine Dateien geschrieben. GRAFIK in der Zeile der Datei im Feld öffnet
`ATESTnnn.CSV` als Grafik in LOGS
([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)).

![Ein Ergebnis](img/de/servo-result.png)

Ein Lauf mit INA3221-Fenstern nennt das Messgerät auch im Ergebnis, wie
in der Zeile über der Grafik:

![Ein Ergebnis am INA3221](img/de/servo-result-ina.png)

**2s HALTEN: ARM + START beginnt die Endlagensuche** auf LIMIT RUN.
Das Servo fährt in 10us-Schritten nach außen, bis der Strom ein
blockiertes Gestänge erkennen lässt. SUCHEN + PROGRAMMIEREN verringert
zusätzlich die Endwerte der gewählten Servofamilie, bis beide Enden frei
sind: LEFT ANGLE und RIGHT ANGLE bei KST und Chaservo, LEFT END und
RIGHT END bei Hitec.

An einem SERVO-PWM-Pin läuft die Suche von PULS MITTE bis PULS MIN und
MAX. An einem Programmierport beginnt sie mit einer Lesesitzung. Bei KST
und Chaservo verwendet sie NEUTRAL, PULSE LOWER und PULSE UPPER des Servos;
bei Hitec gilt das Pulsmodell der Familie. NUR SUCHEN mit SERVOPULSE BEHALTEN
braucht keine Antwort: Ohne sie geht die Suche von PULS MITTE bis PULS MIN
und MAX.
[Servoverfahren](Servo-de.md#eingebaute-mechanische-endlage) beschreibt
Methode, Schutzfunktionen und Bericht.

Die linke Karte, x 18 bis 618 des Inhalts:

| Teil | Ort | Zeigt |
| --- | --- | --- |
| Moduszeile | y 16, 10 x 20 | `NUR SUCHEN` oder `SUCHEN + PROGRAMMIEREN`, und SERVOPULSE, während der Lauf den Port ausliest |
| Ausgangszeile | y 40, 10 x 20 | Ausgang und Messgerät, etwa `AUSGANG GPIO 13 PROG-PORT 1, STROM INA3221 0x41 CH2` oder `AUSGANG GPIO 2 SERVO PWM, STROM INA3221 0x40 CH1`; `STROM INA3221` ohne überwachenden Kanal |
| UNTERES ENDE, OBERES ENDE | zwei Felder von 295 x 96px ab y 70, 10px Abstand | das Ende, das der letzte Lauf zuerst fand, in Ziffern von 32 x 44 mit `us`; `FREI` in Grün; `-` vor einem Lauf |
| Zustandszeilen | ab y 178, 24px Abstand, 10 x 20 | Titel und Schritt des Laufs; sonst die Startschritte, ein Fehler oder warum das Halten gesperrt ist; warum der Modus nicht angeboten wird; Urteil, Werte oder Grund, ZURÜCKSPIELEN, die Bereiche oder der Ausgang, die Datei des Berichts; der Hinweis des Modus |

Die zehn Zeilen der Karte BEREIT sind PORT, SERVO, MESSGERÄT, WINKEL,
SCHIENE, BEREICH, PROGRAMMER, die Versorgung (PROG 5V, PD MINI oder
VERSORGUNG), PORT-PWM und ARM. PROG 5V zeigt `EIN 5.0V`, PD
MINI mit SET A von SUPPLY `EIN 5.0V 2.00A`, und ein
Tipp auf PD MINI öffnet das Tastenfeld von SET A
([Servo: Die Strombegrenzung des Laufs](Servo-de.md#die-strombegrenzung-des-laufs)).
2s HALTEN: ARM + START stellt ein PD mini auf 5,0V, schaltet
PORT-PWM und die Versorgung ein, liest sie zurück, schaltet ARM und
startet den Lauf ([Servo: Die 5,0V des Laufs](Servo-de.md#die-50v-des-laufs)). Während des Laufs zeigt das Halten LAUF BEENDEN, und OPTIONEN ist
grau. Für jedes Schreiben schaltet der Lauf selbst auf SAFE und zurück auf
ARMED; die Zeile ARM zeigt SAFE, solange eine Sitzung den Prüfstand SAFE
hält. Nach dem letzten Befehl des Laufs schaltet der Prüfstand auf SAFE und
die Versorgung des Servos aus.
STOP, SAFE, Link-Verlust, das Verlassen des Bildschirms, ein Abbruchgrund
des automatischen Tests oder ein NICHT BESTANDEN beenden den Lauf mit
allen Ausgängen aus; nach einem NICHT BESTANDEN in einer Sitzung geht die
Versorgung aus, sobald das LEAVE den Port zurückgegeben hat. Der Lauf schreibt
`LIMITnnn.CSV`, eine Zeile je bewerteter Stellung, und den Bericht
`LIMITnnn.TXT`. Urteil, Werte oder Endlagen und `LIMITnnn.TXT`, bei ausgeschalteten
Testaufzeichnungen `TESTAUFZEICHNUNGEN AUS`, bleiben bis zum nächsten Lauf
auf den Zustandszeilen. GRAFIK neben der Zeile des Berichts öffnet
`LIMITnnn.CSV` als Grafik in LOGS
([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)).

Am Programmierport des rbmod-Carriers versorgt PROG 5V den Lauf und
übernimmt das Aus- und Einschalten anstelle des PD mini. Das Halten
schaltet es ein. Der PD mini an der Servoschiene wird bei diesem Lauf
weder verwendet noch überwacht; sein Umschalten beendet den Lauf nicht.
Ein Abbruch schaltet PROG 5V aus.

![Der Endlagenlauf, bereit](img/de/servo-limrun-ready.png)
![Der Endlagenlauf beim Programmieren](img/de/servo-limrun.png)
![Ein programmiertes Servo](img/de/servo-limrun-pass.png)
![Die Pulse des Servos außerhalb von PULS MIN und PULS MAX](img/de/servo-limrun-range.png)

### Die Zeichen einer READY-Zeile

Jede Karte BEREIT von SERVO und die Karte einer
[Serie von MODELL](Planes-de.md) zeigen den Zustand einer Zeile als Zeichen
links neben ihrer Bezeichnung. Jedes Zeichen hat eine eigene Form, die Zeile
ist also auch ohne Farbe lesbar. Eine Karte mit einem roten Kreuz nimmt
kein START an, eine ohne nimmt es an.

| Zeichen | Farbe | Zustand |
| --- | --- | --- |
| Haken | grün | erfüllt |
| Kreuz auf einer Scheibe | rot | fehlt: sperrt START, ARM oder VERBINDEN; ein Ausgang, der an ist, sagt es, `EIN: UNTER 4.8V` |
| Pfeil | grün | START, ARM oder VERBINDEN erledigt es selbst, `START SCHALTET EIN` |
| Blitz | rot, der Wert auch | Spannung oder Pulse sind über diese Zeile an, und eine Versorgung zeigt `EIN`: die Versorgung, der Puls, ARMED |
| Strich | grau | nicht nötig: wartet auf PORT, oder der Teil ist aus |
| Dreieck | gelb | sieh nach: es sperrt nichts; eine Schiene mit `KEIN MESSWERT` kann an sein; ein Port, den eine Sitzung hält: seine Spannung nennt die Zeile der Versorgung |

Die erste Zeile der Karte sagt, was als Nächstes kommt:

| Zeile | Bedeutung |
| --- | --- |
| `BEREIT` | START, ARM oder VERBINDEN nimmt einen Druck an |
| `1 FEHLT: MESSGERÄT ANTIPPEN` | ein Grund dagegen, und die Zeile, deren Tippen ihn beheben kann; bei mehreren die erste solche Zeile und die Anzahl, `2 FEHLEN: PORT ANTIPPEN` |
| `1 FEHLT: ARM` | kein Tippen auf der Karte behebt es; ein Tippen auf die Zeile nennt den Grund im Alarmband |
| `LÄUFT` | die Schritte des Starts, der Lauf oder ein Schritt der Sitzung laufen |
| `ARMED`, rot hinter einem Blitz | der Prüfstand ist ARMED |

Das Soll von RUDER AUTO hat keine Zeile. Liegt es innerhalb der doppelten
Toleranz, steht dort `1 FEHLT: TOLERANZ ANTIPPEN`, das Feld auf der linken
Karte. Eine Ursache ist ein Kreuz: Ist ein Servo Modul nicht verbunden,
steht es bei PORT, und die Zeilen, die daraus folgen, haben einen Strich.
Die Karte von MODELL hat die Zeichen und keine erste Zeile; ihr Halten wartet
auch ohne Kreuz auf den Punkt von NUR EIN SERVO und auf ANNEHMEN am Modul. Die
Tabelle der Zustände und Zeichen ist `shared/ui/servo_run/ready_sign.c`, die Zeile
`shared/ui/servo_run/servo_ready_line.c`.

### Programmierer

![Die Kacheln KST und HITEC bereit](img/de/servo-hub.png)
![Die Kacheln auf dem rbmod-Carrier](img/de/servo-hub-rbmod.png)
![Die Kacheln grau: dem IOmcu fehlt die Fähigkeit](img/de/servo-hub-nocap.png)
![Die Kacheln grau: eine Hitec-Sitzung der Konsole hält den Port](img/de/servo-hub-busy.png)

Die Kacheln KST und HITEC des Hubs öffnen die Programmierungen, jede auf
ihrem eigenen Bildschirm: KST und HITEC. Der Bildschirm öffnet die
Sitzung sofort über dem linken Feld; ein automatischer Test endet dabei.
Die Kachel der KST- und Chaservo-Programmierung zeigt
`KST- UND CHASERVO-SERVOS`, die der Hitec-Programmierung
`HITEC D UND CLASSIC`.

Eine Kachel ist grau, mit dem Grund statt ihrer Zeile; ein Tippen nennt
den Grund im Alarmband und öffnet nichts:

| Grund | Wann |
| --- | --- |
| `IOMCU OHNE SERVO PWM` | der IOmcu, die RP2350-Platine, meldet die nötige Fähigkeit nicht; ohne antwortenden IOmcu meldet er keine |
| `PORT BELEGT` | die Sitzung einer anderen Programmierung hält denselben Programmierport, auch eine HITEC-Sitzung der Prüfstandskonsole |

Das Panel fragt STATE der HITEC-Page alle 500ms ab. Eine HITEC-Sitzung
macht die Kachel HITEC selbst nicht grau: nachdem die Programmierung die
Page gelesen hat, öffnet ein von einer anderen Sitzung gehaltener Port
mit PORT FREIGEBEN.

Die Sitzungen haben kein SCHLIESSEN: das Home-Feld beendet eine Sitzung,
die keinen Port hält, und führt zum Hub. In Tastenfeld, Liste, Warnung
oder Tastatur einer Programmierung schließt das Home-Feld nur diese
Ebene.

Der Rahmen von KST und HITEC um die Sitzung:

| Teil | Zeigt |
| --- | --- |
| Taste PORT | was der Tester ansteuert; ein Tippen öffnet die Liste PORT, gesperrt, solange die Sitzung den Port hält |
| BEREIT, PORT | die Portzeile; rot mit `KEIN PROG-PORT` bei OUTPUTS und mit `PORT OHNE PIN` bei einem Port ohne Pin, ein Tippen öffnet die Liste PORT; das gelbe Dreieck, solange die Sitzung den Port hält |
| BEREIT, Versorgung | PROG 5V am rbmod-Carrier, PD MINI, wo einer antwortet, sonst VERSORGUNG. `EIN BEI VERBINDEN` hinter einem Pfeil, solange aus; `EIN` hinter einem Blitz, solange an, dann schaltet ein Druck sie aus wie AUSGANG AUS (PROG 5V nicht, solange ein Port sie hält). KST ohne Versorgung, die der Prüfstand schaltet: `AUS, EIN VON HAND` hinter einem Dreieck. Hitec D-Serie ohne: `UNVERÄNDERT`. KLASSISCH ohne: rot `BRAUCHT PD MINI`. Rot auch bei Grenzen von SUPPLY gegen die Sitzung, `ÜBER SUPPLY-GRENZE`, und unter 4.8V |
| BEREIT, SERVO | grau `NICHT VERBUNDEN` vor VERBINDEN, rot mit einem Grund gegen VERBINDEN, der weder am Port noch an der Versorgung liegt (`STOP GESETZT`, `PRÜFSTAND ARMED`, `KEINE VERBINDUNG`), `LÄUFT` hinter einem Pfeil, solange ein Schritt läuft, `NICHT AUSGELESEN` hinter einem Dreieck bei gehaltenem Port ohne gelesenes Servo, nach dem Lesen das Modell (Hitec) oder der Typ (KST, `V6?` für die Vermutung aus 20k_sel) |
| Schienenzeile | Volt und Ampere des Messgeräts, unter den Zeilen |
| Fußleiste, Mitte | WERTE SCHREIBEN der Sitzung, von jeder Registerkarte aus: dasselbe 2s-Halten wie auf der Taste der Sitzung, von Grün nach Bernstein; ein Tippen zeigt `Halte 2s, um zu schreiben.` und sendet nichts. Solange ein Finger darauf liegt, nimmt die Sitzung keinen Druck an: `Ein Finger hält noch ein anderes Element. Lass es erst los.` Grau, ein Tippen nennt den Grund: vor VERBINDEN und Lesen, ohne geänderten Wert, solange ein Schritt läuft und solange eine Seite der Sitzung oder von SERVO offen ist |
| Fußleiste, rechts | OPTIONEN: die Seite KST EXPERT MODE, bei HITEC Hitec-Serie und Hitec-D-Empfang; grau, solange die Sitzung den Port hält |

Ein Tippen auf eine nicht erfüllte Zeile von BEREIT nennt sie im
Alarmband, zum Beispiel `VERSORGUNG: Schalte die Servoversorgung aus und ein, nutze dann 1s später VERBINDEN.` Ein Finger auf einer Zeile von
BEREIT oder auf WERTE SCHREIBEN hält OPTIONEN und die Liste PORT zu, wie
jeder gehaltene Druck.

![KST vor VERBINDEN](img/de/servo-kst.png) Die Registry `shared/ui/supply/prog_registry.c` liefert die
Programmierungen und ihre Regeln. Modellierte Protokolle ohne
IOmcu-Transport haben keine Kachel.

Die KST- und Chaservo-Programmierung schaltet den Programmierport des
Testers von PWM (Pulsweitenmodulation) auf Lesen und Schreiben über die
Servosignalleitung um. PROG-PORT 1 verwendet standardmäßig GPIO 13,
Pad 17. Zum Verbinden muss die Taste PORT über dem Ausgangsfeld PROG-PORT 1, PROG-PORT 2,
PROG-PORT 3 oder PROG-PORT 4 nennen. Bei OUTPUTS bleibt VERBINDEN gesperrt; es erscheint
`Zum Programmieren muss das Servo am Programmierport angeschlossen sein.`
und `Tippe auf PORT und wähle einen PROG-PORT.`

Am rbmod-Carrier mit IOmcu-Protokoll ab 4.48 kannst du vor VERBINDEN auf
den Kopf des Reiters SERVO von KST (die Beschriftung PORT bei HITEC)
tippen und einen Programmierport wählen. Die Pins
sind fest: J1-1 GPIO 0, J1-2 GPIO 13, J1-3 GPIO 14, J1-4
GPIO 15, J1 Positionen 1 bis 4 bei V2; bei V1 GPIO 15, 0, 13 und 14
([Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)). Die Liste zeichnet J1 und J2 rechts ihrer
Einträge ([Die Ports neben einem Pin](#die-ports-neben-einem-pin)).
Die Wahl setzt SERVO-TESTER und fordert für diesen Port SERVO PWM, für
die anderen drei KEINE an. Der Tester wartet auf die Auslesebestätigung.

Solange ein Port gehalten wird, öffnet das Home-Feld
PROGRAMMIERMODUS VERLASSEN. Während des Wechsels in den Programmiermodus
oder zurück hat es keine Wirkung. Das Verlassen von SERVO erhält den
gehaltenen Port, und der Arm-Chip des Bands nennt ihn auf jeder Seite:
`SAFE PROG 2` in Bernsteinfarbe. Eine gehaltene Sitzung, die nicht sichtbar ist, öffnet
auf ihrem eigenen Bildschirm wieder: von einem anderen
SERVO-Funktionsbildschirm wechselt das Panel dorthin. KST und HITEC haben
kein ARM. Auf den anderen SERVO-Bildschirmen und auf MOTOR & ESC ist ARM
gesperrt.
Ein Druck zeigt `ARMED gesperrt: Die Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`
STOP bleibt überall aktiv, ZENTRIEREN und FREIGEBEN auf LIVE. SOLL-PULSBREITE zeigt `---`,
weil der Tester keine Pulse an den gehaltenen Port sendet.

Der Reiter SERVO von KST beginnt mit einem Kopf: Port und GPIO,
`GPIO 13 PROG-PORT 1` (ohne Port `KEIN PROG-PORT GESETZT` in der
Warnfarbe), über der Versorgung, die VERBINDEN stellt: `PD MINI  5.0V
1000mA` mit antwortendem PD mini, `5V FEST` am Carrier oder
`VERSORGUNG UNVERÄNDERT`. Während der
Portbelegung sind die Sollwerte und AUSGANG EIN auf SUPPLY und den anderen
SERVO-Bildschirmen gesperrt; AUSGANG AUS und ein Druck auf die Zeile PD
MINI von KST oder HITEC, solange sie EIN liest, bleiben aktiv. Am rbmod-Carrier haben die Ports
eigene 5V, deshalb bleiben diese Netzteilbedienelemente aktiv
([Carrier, Versorgung](Carrier-de.md#versorgung)). Das Verlassen des
Programmiermodus schaltet die Servoversorgung nicht aus und ein. Ob ein
KST-Servo im Programmiermodus PWM folgt, ist nicht gemessen.

Die Servoprogrammierung belegt das linke Feld von 620 x 428px.
Bedienelemente sind mindestens 48px hoch und enden 8px über dem Feldboden:

| Teil | Größe |
| --- | --- |
| Registerkarten | eine Zeile oben, 48px hoch: fünf Registerkarten von 120px, vier von 151px auf KST mit KST EXPERT MODE AUS |
| Zeilen | 48px hoch im Abstand von 56px, bis zu 5 je Registerkarte, in zwei Spalten von 295px; eine breite Zeile nimmt beide |
| Werte | 150px (15 Zeichen der Schrift 10 x 20); bei einer breiten Zeile 260px, darin ihre Tasten `-` und `+` von 56px |
| Kopf der Registerkarte SERVO | Zeile 0: links zwei Zeilen der Schrift 10 x 20, Port und Versorgung; rechts VERBINDEN, ABBRECHEN oder VERLASSEN mit 260 x 48px |
| Hinweise und Meldungen | ab 8px unter der letzten Zeile abwärts, Schrift 10 x 20, 60 Zeichen je Zeile, 20px je Zeile; die letzte Meldung in der untersten Zeile, ihre letzte Zeile 8px über dem Feldboden: 6 Zeilen unter der Registerkarte SERVO |
| Listen (DATEIEN, ZURÜCKSPIELEN, WEITERES, ein Faktor) | ein Titel, dann bis zu 7 Einträge, 48px hoch im Abstand von 56px, ABBRECHEN 150 x 48px am Fuß |
| Warnseiten | der Titel in der Schrift 20 x 36, bis zu 16 Zeilen in der Schrift 10 x 20 (in einem niedrigeren Bereich weniger: die Zeilen, die 8px über den Tasten Platz haben), die Halte-Taste 300 x 56px, 380 x 56px auf PROGRAMMIERMODUS VERLASSEN mit ungeschriebenen Änderungen, und ABBRECHEN, dort BLEIBEN, 180 x 56px am Fuß |

Passen alle Beschriftungen in ihre 95px breiten Registerkarten, verwenden
sie 10 x 20, wie im Englischen. Sonst verwenden sie 8 x 16, etwa für
`ABSTIMMEN`. Kein Hinweis, keine Meldung und kein Bedienelement liegt
über der Fußleiste. Eine Auswahlliste nimmt eine Spalte von 48px hohen
Zeilen im Abstand von 56px über ABBRECHEN. Kommen mehr Einträge, als eine
Spalte fasst, stehen je zwei in Spalten von 295px nebeneinander; ein
Eintrag, der breiter als eine Spalte ist, nimmt eine eigene Zeile.

Hinweise, die mehr Zeilen brauchen, als über der Meldung frei sind,
nehmen Seiten, deren letzte Zeile jeweils der Seitenzahl bleibt; ein
Hinweis, der in die freien Zeilen einer Seite nicht passt, beginnt
die nächste. Lässt die Meldung keine Zeile für einen Hinweis und die
Seitenzahl, erscheint kein Hinweis, bis sie geht. Weder Hinweis noch Meldung
reichen über die letzte Zeile der Registerkarte SERVO.

Eine Meldung belegt bis zu 5 Zeilen und steht ganz in den 6 Zeilen unter
der Registerkarte SERVO: auf Deutsch die Meldungen 137 und 143, und 44
und 45 mit einer fünfstelligen Zahl. Bekannte Einschränkung: eine
Meldung, die höher als 6 Zeilen ist, zeigt nur ihre ersten Zeilen. Ein
langer Dateiname in einer Meldung kann eine Zeile hinzufügen; dieser Fall
ist nicht gemessen.

[Servoprogrammierung für KST- und Chaservo-Servos](ServoProgrammer-de.md)
beschreibt das Verfahren.

#### Hitec-Programmierung

Die Hitec-Programmierung öffnet sich über die Kachel HITEC mit denselben
Maßen und demselben Rahmen: fünf Registerkarten (SERVO, BEWEGUNG, WEG,
SCHUTZ, INFO) von 120px, die Karte BEREIT und WERTE SCHREIBEN in der
Fußleiste, 48px hohe Zeilen mit 56px Abstand, Wertefelder von 150px oder
260px Breite sowie Hinweise in 10 x 20 bis 4px über dem Alarmband.
Bestätigungsseiten haben eine 300 x 56px große Halte-Taste und
ABBRECHEN mit 180 x 56px, PROGRAMMIERMODUS VERLASSEN mit ungeschriebenen
Änderungen eine 380 x 56px große Halte-Taste und BLEIBEN.

Sie zeichnet über den Rahmen der Servoprogrammierung, mit der Reihenfolge
des Reiters SERVO von KST: der Kopf, der Port, GPIO, Serie, Empfangsart und
die von VERBINDEN eingestellte Versorgung neben der 260px breiten Taste
VERBINDEN zeigt; SERVO: ALLES AUSLESEN neben SERIE (D-SERIE oder
KLASSISCH, vor VERBINDEN gewählt) oder, bei gehaltenem Port, NACH STOP;
DATEIEN und WEITERES; ZURÜCKSPIELEN und n WERTE SCHREIBEN, 220px breit,
das nach 2s Halten schreibt. Sie liest das Servo aus und schreibt
bearbeitete Werte zurück. Tippe auf einen schreibbaren Wert, um eine
Liste mit bis zu 7 Einträgen, ab 6 zu zweit in einer Zeile, oder das
Tastenfeld zu öffnen. Die Hinweise beginnen 8px unter den Zeilen;
brauchen sie mehr Platz, blättern sie mit `1/2` und einem Tipp.

Bei gehaltenem Port gelten dieselben Regeln für ARM und Netzteilbedienung
wie bei KST, einschließlich der getrennten 5V am Carrier. Ein gesperrtes
Netzteilelement meldet beim Antippen
`Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.`
DATEIEN nimmt bei gehaltenem Port einen Druck an und öffnet
`BENCH/HITEC/CONF`, mit 5 Dateien pro Seite, zu zweit in einer Zeile,
unter dem Speichereintrag. Ein neuer Name öffnet die Tastatur;
Dateien für andere Modelle oder außerhalb weicher Regeln öffnen
DIESE DATEI PRÜFEN.

ZURÜCKSPIELEN schreibt das Sitzungsbackup zurück; wo der Prüfstand nicht
prüfen kann, ob das Servo das des Backups ist, bestätigt sein 2s Halten das
Exemplar. WEITERES enthält für
klassische Servos WERKSEINSTELLUNG. Ein Port einer anderen HITEC-Sitzung
öffnet mit PORT FREIGEBEN; 2s Halten gibt ihn bei unveränderter Versorgung
an PWM zurück. [Servoprogrammierung für Hitec-Servos](HitecProgrammer-de.md)
beschreibt Zeilen, Ablauf und Meldungen.

SERVO BEWEGEN, die fünfte Zeile von WEG bei einem Servo der D-Serie,
fährt das Ruderhorn auf die bearbeitete Position, während der Prüfstand
SAFE bleibt ([SERVO BEWEGEN in der Hitec-Programmierung](HitecMove-de.md)). Ein
Tippen auf AUS öffnet seine Seite; 2s HALTEN: BEWEGEN schaltet es ein.
Solange es an ist, zeigen NEUTRAL, ENDE LINKS und ENDE RECHTS Tasten `-`
und `+` mit 56 x 48px um einen 140px breiten Wert; eine Taste ändert beim
Drücken um 8 Zählwerte und wiederholt nach 0.45s mit 8Hz, ab 2.25s mit
30Hz. Der Name der verfolgten Zeile steht in der Akzentfarbe. Die
Hinweise zeigen Port und GPIO, `POSITION 3344 (-65.1°)` mit dem
AS5600-Winkel und dem Versorgungsstrom, die Reichweite und den Hinweis zur
Endlage. Ein Druck auf EIN, ein Wechsel der Registerkarte und das
Home-Feld schalten es aus; die Taste zeigt WARTEN, bis das Servo neu
gestartet ist.

Solange die Schleife läuft, steht ANSCHLAG SUCHEN in der Zeile von
DREHRICHTUNG: zwei Tasten mit 126 x 48px, ENDE LINKS und ENDE RECHTS. Ein
Tippen startet die Suche auf dieser Seite, die Taste wird in der
Warnfarbe gezeichnet, und ein zweites Tippen beendet sie. Der Hinweis
zeigt
`ANSCHLAG SUCHEN Richtung ENDE LINKS: 37 Zählwerte alle 2 Durchläufe ab NEUTRAL, max. 40s. Erneut tippen hält an.`
Ein gefundener Anschlag setzt diese Endlage im Entwurf:
`Anschlag bei 4840. ENDE LINKS in den Änderungen auf 4915 gesetzt.`

![Die Hitec-Programmierung, der Tester hält den Port](img/de/servo-hitec.png)
![Ein D485HW gelesen](img/de/servo-hitec-read.png)
![Ein Port, den eine andere Sitzung hält](img/de/servo-hitec-other.png)
![Das Halten zum Schreiben nach 1s](img/de/servo-hitec-write.png)
![Die Hitec-Dateien auf der Karte](img/de/servo-hitec-files.png)
![ZURÜCKSPIELEN des Backups der Sitzung](img/de/servo-hitec-restore-page.png)
![Die Seite SERVO BEWEGEN](img/de/servo-hitec-move.png)
![SERVO BEWEGEN an, ENDE LINKS verfolgt](img/de/servo-hitec-move-on.png)
![ANSCHLAG SUCHEN links bei der Suche](img/de/servo-hitec-move-find.png)
![Ein Anschlag links gefunden](img/de/servo-hitec-move-found.png)

#### Rahmen der Servoprogrammierung

KST und HITEC zeichnen über einen Rahmen, `sprog`
(`shared/ui/include/prog_servo/sprog.h`, `sprog.c`, `sprog_draw.c`, `sprog_page.c`).
Der Rahmen besitzt das Layout, das Zeichnen, die Drücke, das 2s Halten,
das Tastenfeld, die Tastatur, die Listen und die Halteseiten. Eine Marke
besitzt ihr Modell, eine feste Tabelle der Registerkarten und Zeilen, eine
Ansichtsfüllung und ein `switch` über das Ergebnis, das der Rahmen
zurückgibt. Der Rahmen ruft keine Marke auf und hält keinen
Funktionszeiger. Er nutzt keinen Heap: sein Zustand, `sprog_t`, ist ein
Teil des statischen Zustands der Marke. Es ist immer nur eine Überlagerung
offen.

Jedes Ereignis, jeder Tick und jedes Zeichnen hat drei Schritte. Die Marke
füllt die Ansicht: Wert, Füllung, Druckart und Ablehnung jeder gezeigten
Zeile, die zwei Zeilen des Kopfs, die Hinweise und die untere Zeile. Sie
gibt das Ereignis oder den Tick an den Rahmen. Sie handelt nach dem
Ergebnis: ein Tipp, ein Schritt, ein Stopp, ein beendetes Halten, ein Wert
aus Tastenfeld, Liste oder Tastatur, eine angewendete oder abgebrochene
Seite, ein Wechsel der Registerkarte.

Bereiche, in Pixeln im linken Feld von 620 x 428px:

| Bereich | Wo | Enthält |
| --- | --- | --- |
| Registerkarten | x 8, y 8, 604 x 48px | bis zu 5 Registerkarten; eine Registerkarte, deren Anzeigebits aus sind, fällt weg und die übrigen rücken zusammen: 4 auf KST mit KST EXPERT MODE AUS |
| Zeilenraster | Zeilen bei y 64 + 56 x n, n 0 bis 4, 48px hoch | die Zeilen der Registerkarte in Tabellenfolge: eine breite Zeile nimmt eine Zeile, zwei schmale teilen sich eine. Spalte 0 bei x 10, Spalte 1 bei x 315, je 295px breit |
| Kopf | Zeile 0 des Reiters SERVO | Port und GPIO über der Versorgung, die VERBINDEN einstellt, bei x 10; Zeile 1 in der Warnfarbe, solange kein Port gebunden ist; VERBINDEN, ABBRECHEN oder VERLASSEN, 260 x 48px, rechts. Ein Tipp auf den Text öffnet die Liste PORT, wo die Marke sie anbietet |
| Hinweise | ab 8px unter der letzten Zeile bis zur unteren Zeile | die Hinweise der Marke, von oben nach unten, jeder in Text-, gedimmter, blasser, Akzent-, Warn- oder Gefahrenfarbe, 60 Zeichen je Zeile, 20px je Zeile; die Seitenzahl `1/2` am rechten Ende der letzten Zeile einer Seite; ein Tipp blättert |
| Untere Zeile | ihre letzte Zeile endet 8px über dem Boden des Felds oder über dem Alarmband, je nachdem, was höher liegt | die letzte Meldung, sonst die Kennzeile der Marke zum gelesenen Servo |
| Überlagerungen | das ganze Feld | Tastenfeld, Tastatur, Liste, Halteseite |

Der Reiter SERVO folgt der Reihenfolge der Arbeit, VERBINDEN, ALLES
AUSLESEN, ändern, SCHREIBEN:

| Zeile | Spalte 0 | Spalte 1 |
| --- | --- | --- |
| 0 | Kopf: Port und Versorgung | VERBINDEN, ABBRECHEN oder VERLASSEN |
| 1 | SERVO: ALLES AUSLESEN | der Platz der Marke: KST TYP; Hitec SERIE vor VERBINDEN, NACH STOP bei gehaltenem Port |
| 2 | DATEIEN: WÄHLEN | WEITERES: WÄHLEN |
| 3 | ZURÜCKSPIELEN: WÄHLEN | n WERTE SCHREIBEN, 220px, 2s Halten |

Eine Marke ohne eigene Zeile lässt den Platz leer. Ab Zeile 4 stehen die
Hinweise.

Zeilenarten, die der Rahmen zeichnet; die Ansicht kann die Art einer Zeile
je nach Zustand ändern, so werden NEUTRAL und die Endlagen bei Hitec zu
Schritten, solange SERVO BEWEGEN läuft:

| Art | Bedienelement | Druck |
| --- | --- | --- |
| Wert | der Wert, 150px, 260px in einer breiten Zeile; ein `*` in Cyan davor, wenn er vom Servo abweicht | ein Tipp öffnet den Editor der Marke |
| Schritt | `-`, der Wert, `+` | `-` und `+` wirken beim Drücken und wiederholen nach 0.45s mit 8Hz, ab 2.25s mit 30Hz; der Wert öffnet den Editor |
| Paar | zwei Tasten an der Stelle des Werts: ENDE LINKS und ENDE RECHTS von ANSCHLAG SUCHEN bei Hitec | je Taste: Tipp oder Stopp |
| Taste | die Beschriftung der Marke | Tipp, 2s Halten, Stopp beim Drücken oder aus |
| Anzeige | ein Wert ohne Druck: die Zeilen des Reiters GESPERRT bei KST | keiner |
| Lücke | ein frei gehaltener Platz | keiner |

Wie ein Bedienelement einen Druck nimmt:

| Druck | Wirkt |
| --- | --- |
| Tipp | beim Loslassen im Bedienelement |
| 2s Halten | im Tick nach dem beendeten Halten; ein Verlust der Berührung davor bricht es ab. VERBINDEN, das eine Versorgung einschaltet, n WERTE SCHREIBEN |
| Stopp | beim Aufsetzen, von jedem Kontakt, auch während ein anderer Druck gehalten wird: ABBRECHEN, der Stopp von SERVO BEWEGEN, ANSCHLAG SUCHEN |
| aus | aus gezeichnet; nimmt keinen Druck |

Ein Bedienelement, das die Marke ablehnt, trägt den Grund: ein Druck zeigt
ihn im Alarmband, startet kein Halten und bewirkt nichts.

Die Hinweise einer Werte-Registerkarte sind der Hinweis der Marke zu
dieser Registerkarte, dann der gemeinsame Hinweis, gedimmt:
`Tippe zum Ändern auf einen Wert. * markiert Änderungen. n WERTE SCHREIBEN schreibt sie.`

Die Listenregel: eine Liste hat bis zu 7 Einträge. Bis zu 5 nehmen eine
Spalte aus 48px hohen Zeilen mit 56px Abstand über ABBRECHEN. Mehr stehen
zu zweit in einer Zeile, in Spalten von 295px; ein Eintrag, der breiter
als eine Spalte ist, nimmt eine eigene Zeile. Der Eintrag mit dem
aktuellen Wert hat die Akzentfüllung. Eine Dateiliste füllt die 7 Einträge
mit `Speichere die Servowerte in einer neuen Datei.` in einer eigenen
Zeile, 5 Dateien je Seite, jede mit Name und Typ oder Modell, und
`Zeige weitere Dateien an.` als letztem Eintrag.

Eine neue Marke, zum Beispiel AGFRC, liefert diese Teile; Layout, Drücke,
Halten, Editoren und Seiten kommen vom Rahmen. Die Schätzung gilt für eine
Marke mit wenigen Zeilen; die gemessenen Zahlen von KST sind Codezeilen,
gezählt von `tools/check_sizes.py`:

| Teil | Wo | Schätzung, Zeilen | KST, Zeilen |
| --- | --- | ---: | ---: |
| das Protokoll und das Sitzungsmodell: verbinden, lesen, ändern mit Grenzen, schreiben mit Prüfung, Backup, Dateien | `protocols/<brand>/`, `shared/bench/` | außerhalb von `shared/ui` | außerhalb von `shared/ui` |
| die Tabellen der Registerkarten und Zeilen, die 18 Funktionen des Page-Sets, der Zustand, die Sitzung für Fußleiste und Karte BEREIT, eine Zeile im Register | `<brand>_panel.c`, `<brand>_panel_int.h`, `include/<brand>_panel.h`, `shared/ui/supply/prog_registry.c` | 140 bis 180 | 1.004 |
| die Ansichtsfüllung: Werte, Füllungen, Drücke, Ablehnungen, Kopf, Hinweise, untere Zeile | `<brand>_panel_draw.c` | 150 bis 250 | 528 |
| der Switch über das Ergebnis | `<brand>_panel_touch.c` | 150 bis 200 | 214 |
| die Werte der Editoren in den Entwurf, Dateien und Backup | `<brand>_panel_edit.c` | 150 bis 250 | 643 |
| Texte: Zeilen, Meldungen, Seitenzeilen | `<brand>_panel_text.c`; die Texte in `shared/text/include/ui_text.def` | 300 bis 500 | 552 |
| weiche Grenzen und ihre Seitenzeilen | `<brand>_panel_warn.c` | 150 bis 250 | 435 |
| Anschlüsse an LIMIT RUN und RUDER AUTO, wo gewünscht | `<brand>_panel_run.c` | etwa 200 | 259 |
| Referenzbilder EN und DE, eine Docs-Seite, eine Hilfeseite, die Hub-Kachel | `tools/render_ui.py`, `docs/`, `help/` | | |

In Summe 1.300 bis 1.600 Zeilen für eine Marke mit wenigen Zeilen; KST
braucht auf dem Rahmen 3.635 Zeilen und Hitec 4.123, mit SERVO BEWEGEN und
ANSCHLAG SUCHEN. `tools/stack_check.py` braucht die Funktion der Marke in
jedem der 18 Einträge von `PROG_CALLS`.

### Einstellungen

OPTIONEN in der Fußleiste öffnet die Liste des Bildschirms, auf dem es
steht, in der Listenform von SETUP: 48px hohe Zeilen, die Tasten `-` und
`+`, wo ein Wert schrittweise geht, ein `>`, wo ein Tippen eine Auswahl
öffnet, die Leiste mit dem Namen des Bildschirms, RESET und SPEICHERN.
Eine Änderung gilt bis SPEICHERN als nicht gespeichert.

| Bildschirm | OPTIONEN öffnet |
| --- | --- |
| der Hub | das Servoprofil: AUSGANG mit TYP, PULSRATE, PULS MIN, PULS MITTE, PULS MAX, TRIMMUNG, WEG, UMKEHREN und HV-SERVO; PRÜFLING mit NAME, Notiz zum Lauf und BERICHT; SERVO-ETIKETT mit ID-PRÄFIX, SERVO-ID, NEUE ID und DRUCKEN ([Servo](Servo-de.md#zeilen-servo-etikett)) |
| LIVE | das Servoprofil, die Liste des Hubs; darunter WINKEL mit SENSOR-MITTE |
| SWEEP | KURVE, TEMPO, Bereich und Haltezeit |
| TEST | SPANNUNGSSTUFEN: Stufe 4.8V, Stufe 6.0V, HV-SERVO, Stufe 7.4V, Stufe 8.4V; BROWN-OUT: Brown-out, Brown-out Mindestspannung, Brown-out-Schritt; GRENZWERTE: Blockierschwelle, Ruhestrom max, Haltestrom max, Stellzeit max; DAUER UND ZEITEN: Länge nach, Testzeit, Bewegungen, Haltezeit, Einschwingzeit; BEREICH: Bereich, AUSGANG; PRÜFLING: Name des Prüflings, Notiz zum Lauf, Bericht; SERVO-ETIKETT wie beim Hub |
| LIMIT RUN | MODUS, SERVO, Hitec-D-Empfang (mit SERVO auf HITEC D-SERIE), SERVOPULSE, STROM, Warten vor PWM, Name des Prüflings, Notiz zum Lauf, Testaufzeichnungen und SERVO-ETIKETT; ein Lauf programmiert mit 5,0V ([Servo](Servo-de.md#die-50v-des-laufs)). STROM ist SET A von SUPPLY, `SET A 2.00A`, ein Tipp sein Tastenfeld; `--` und gesperrt ohne PD mini ([Servo](Servo-de.md#die-strombegrenzung-des-laufs)) |
| RUDER | LÄNGE, SENSOR-MITTE und WINKELQUELLE |
| RUDER AUTO | die Ziele, RESERVE, TOLERANZ, SERVO, Hitec-D-Empfang (mit SERVO auf HITEC D-SERIE), SERVOPULSE, WINKELQUELLE, STROM, Warten vor PWM, Name des Prüflings, Notiz zum Lauf, Testaufzeichnungen und SERVO-ETIKETT; STROM wie bei LIMIT RUN |
| KST | KST EXPERT MODE, eine Ebene tiefer |
| HITEC | SERIE und EMPFANG |

Steht PORT auf OUTPUTS und ist ein S.BUS-Ausgang zugeordnet, enden die Listen
von LIVE und SWEEP mit S.BUS-Servo, S.BUS-Skala, S.BUS CH17 und S.BUS CH18.

Bereich und Haltezeit sind je eine Einstellung auf SWEEP und TEST, Name
des Prüflings, Notiz zum Lauf und Bericht die des Hubs, Testaufzeichnungen die von SETUP >
SD CARD: eine Änderung in einer Liste lesen alle anderen Listen, Karten
und Läufe.

Das Profil öffnet auch von einem Funktionsbildschirm, an der Stelle seiner
OPTIONEN-Liste: ein Tippen auf die Typzeile von LIVE, SWEEP und RUDER
öffnet es mit TYP im Blick, ein Tippen auf die Zeile BEREICH der Karten
BEREIT von LIMIT RUN und RUDER AUTO und auf die Zeile AUSGANG von TEST
mit PULS MIN im Blick. Seine Leiste nennt SERVO. Es folgt der Liste einer
Funktion: es öffnet nur bei SAFE und schließt, sobald der Prüfstand auf
ARMED schaltet. Das Home-Feld schließt es, und der Funktionsbildschirm erscheint
wieder.

Die Liste einer Funktion öffnet nur bei SAFE, ohne Sweep und ohne Lauf;
schaltet der Prüfstand darunter auf ARMED, schließt sie, ebenso die Seite von
KST. Die eigene OPTIONEN-Taste der Laufkarte folgt
derselben Regel und ist grau, solange sie ablehnt. Die Liste des Hubs
öffnet jederzeit: der Hub steuert nichts. Keine Liste öffnet, solange
eine Sitzung eines Programmers ihren Port hält
(`SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST`) oder ein Finger noch auf
einem anderen Bedienelement des Bildschirms liegt: einem Halten, einer
Taste, der Skala, TEMPO oder der Sitzung (`Ein Finger hält noch ein
anderes Element. Lass es erst los.`). Die Liste von PORT folgt der
zweiten Regel ebenso, beim Öffnen und bei der Wahl. Das Profil gilt für die
Sitzung: bei jedem Neustart STANDARD PWM mit 50Hz. Ein Tippen auf TYP
oder PULSRATE öffnet die Auswahl über dem linken Teil der Liste; ein Typ
oder eine Rate, die ein nicht dafür gebautes Servo zerstören kann, gilt
erst, nachdem ihre Warnung 2s gehalten wurde. Ein Tippen auf einen Puls,
TRIMMUNG oder WEG öffnet dort das Tastenfeld.

Die Kopfzeile von AUSGANG sagt, ob die Pulsrate die Pins erreicht hat, in
Warnfarbe, wenn nicht. Ein Tippen auf WINKELQUELLE schließt die
Liste und öffnet die Liste WINKELQUELLE ([Servo](Servo-de.md#winkelquelle)).

Die Seite KST EXPERT MODE hat ein eigenes Layout: ihr Name über einem
48px hohen, 193px breiten Wertefeld ab y 64, darunter ein Hinweis, und der
Speicherstatus unter dem Namen der Seite. SCHLIESSEN oben rechts oder das Home-Feld führt zur
Karte zurück.

Die Liste des automatischen Tests hat 26 Zeilen unter sieben Überschriften.
Die Zeile jeder Überschrift sagt, was ihre Zeilen gerade bewirken:
SPANNUNGSSTUFEN die Stufen eines Laufs oder `KEINE STUFE GEWÄHLT` in
Warnfarbe; BROWN-OUT den Lauf am geltenden Netzteil,
`Ab 5.00V abwärts in 0.20V-Schritten bis 3.30V, 10 Spannungen`; GRENZWERTE
eine Blockierschwelle, die kein Messwert erreicht, in Warnfarbe; BEREICH die
Enden des Laufs, `1100-1900us`, in Warnfarbe, solange sie nicht beiderseits
von PULS MITTE liegen. AUSGANG unter BEREICH zeigt das Profil wie die
Typzeile, `STANDARD PWM  50Hz  1000-2000`; ein Tippen öffnet das Profil.
Stufe 7.4V und
Stufe 8.4V nehmen bei HV-SERVO AUS keinen Druck an, Testzeit keinen bei
Länge nach BEWEGUNGEN, Bewegungen keinen bei ZEIT; jede nennt den Grund an
Stelle ihrer Hilfezeile, `Nur mit HV-SERVO EIN`. TEST ZURÜCKSETZEN setzt
jede Zeile auf ihre Vorgabe und HV-SERVO auf AUS. Die Liste öffnet nur bei
SAFE und schließt, sobald der Prüfstand ARMED schaltet oder ein Lauf
startet.

![Die Liste des automatischen Tests bei BROWN-OUT und GRENZWERTE](img/de/servo-brownout.png)

Auswahllisten haben zwei Spalten mit je fünf 48px hohen Einträgen bei
56px Abstand. Warnungen verwenden 12 x 24px mit 49 Zeichen pro Zeile.
Die 56px hohen Tasten 2s HALTEN ZUM ÜBERNEHMEN und ABBRECHEN enden 8px
über dem Feldboden.

![Die Einstellungen des Servos](img/de/servo-settings.png)
![Die Seite SWEEP](img/de/servo-sweep-page.png)

| Ort | Einstellung | Wirkung |
| --- | --- | --- |
| Liste des Hubs | TYP | das Servoprofil: STANDARD PWM, NARROW 760, WIDE, HELI CYCLIC oder HELI TAIL 760 |
| Liste des Hubs | PULSRATE | wie oft ein Impuls gesendet wird; die Liste des Typs oder EIGENE EINSTELLUNG über das Tastenfeld |
| Liste des Hubs | PULS MIN, PULS MITTE, PULS MAX | die Impulsbreiten, auf die der Weg abgebildet wird, 400 bis 2500us: -90° ist MIN, 0 ist MITTE, +90° ist MAX, und FREIGEBEN ruht auf MITTE. Ein Ende liegt nicht weiter von MITTE entfernt als MITTE von 400us oder 2500us |
| Liste des Hubs | TRIMMUNG | zur Mitte addiert, 5us je Schritt, bis 200us in jede Richtung; `-` und `+` stellen sie, ein Tipp auf den Wert öffnet das Tastenfeld mit Vorzeichen |
| Liste des Hubs | WEG | wie weit der Arm in jede Richtung darf, 10 bis 90° |
| Liste des Hubs | UMKEHREN | die Richtung, in der der Winkel auf den Impuls abgebildet wird |
| Liste von SWEEP | KURVE, TEMPO, BEREICH | die Bewegung von SWEEP: Rechteck, Sinus oder Dreieck, 0,05 bis 5Hz, 10 bis 100% des Wegs. Der automatische Test springt zwischen den Enden, die BEREICH ergibt |
| Liste von TEST, SPANNUNGSSTUFEN | Stufe 4.8V, Stufe 6.0V, Stufe 7.4V, Stufe 8.4V | die Spannungsstufen; 7.4V und 8.4V nehmen nur mit HV-SERVO EIN einen Druck an |
| Liste von TEST, SPANNUNGSSTUFEN | HV-SERVO | nimmt die Stufen 7.4V und 8.4V hinzu, vorgegeben aus und nach jedem Neustart aus; ein Lauf mit ihnen startet nur über NUR HV-SERVOS |
| Liste von TEST, BROWN-OUT | Brown-out, Brown-out Mindestspannung, Brown-out-Schritt | der Lauf ab 5.0V abwärts, an oder aus; seine Untergrenze, 2.0 bis 4.8V, vorgegeben 3.0V; sein Schritt, 0.1 bis 1.0V, vorgegeben 0.2V. Die Zeile der Überschrift nennt den Lauf am geltenden Netzteil und wie viele Spannungen er verlangt |
| Liste von TEST, GRENZWERTE | Blockierschwelle | über diesem Strom gilt das Servo als blockiert |
| Liste von TEST, GRENZWERTE | Ruhestrom max, Haltestrom max, Stellzeit max | Grenzen für bestanden/nicht bestanden; 0 wird nicht geprüft |
| Liste von TEST, DAUER UND ZEITEN | Länge nach, Testzeit, Bewegungen | wie lange jede Spannungsstufe läuft: eine Zeit oder eine Zahl von Bewegungen; Testzeit nimmt nur bei ZEIT einen Druck an, Bewegungen nur bei BEWEGUNGEN |
| Liste von TEST, DAUER UND ZEITEN | Haltezeit, Einschwingzeit | Haltezeit an jedem Ende, im Test und bei SWEEP; Wartezeit nach einer Spannungsstufe vor dem Messen |
| LIMIT RUN > OPTIONEN | MODUS | NUR SUCHEN oder SUCHEN + PROGRAMMIEREN; an den Ausgängen des Prüfstands gesperrt mit `Nur an einem PROG-PORT: wähle einen mit PORT`. Für die Sitzung |
| LIMIT RUN > OPTIONEN | SERVO | KST/CHASERVO, HITEC D-SERIE oder HITEC KLASSISCH; der Programmierer, an den die Sitzungen des Laufs gehen. Die eigene gespeicherte Einstellung des Endlagenlaufs, dieselbe wie die Zeile SERVO der Karte BEREIT |
| LIMIT RUN > OPTIONEN | SERVOPULSE | BEHALTEN oder 1000-2000; gesperrt, solange PORT nicht auf PROG-PORT oder SERVO auf HITEC steht. 1000-2000 schreibt PULSE LOWER und PULSE UPPER des Servos in der Lesesitzung des Laufs, vor der Suche, auf 1000,0 und 2000,0us. Vorgabe BEHALTEN; für die Sitzung |
| Liste des Hubs | NAME | der Prüfling, bis 23 Zeichen, für den Bericht |
| Liste des Hubs | Notiz zum Lauf | der Zustand des Laufs, bis 23 Zeichen, `greased` oder `200g on the horn`: steht in der Spalte `info` der Datei jedes Laufs, bis sie geändert wird ([Logs](#logs)); vorgegeben leer |
| Liste des Hubs | BERICHT | ein Textbericht neben der Aufzeichnung jedes Tests |
| Listen von LIVE und RUDER | SENSOR-MITTE | ein Tippen nimmt den aktuellen Zählerstand als Mitte, wenn das Servo in Neutral steht, und setzt nichts ohne einen Messwert seit dem aktuellen Verbindungsaufbau (keinen nach einem Verbindungsverlust, bis ein neuer eintrifft) und solange der Sensor keinen Magneten meldet; die Zeile zeigt den gespeicherten Zählerstand, 0 bis 4095, und ist bei ausgeschaltetem AS5600 gedimmt. Dieselbe Einstellung wie SETUP, SENSORS, AS5600-Mitte |
| KST > OPTIONEN | KST EXPERT MODE | ob der [Programmierer für KST- und Chaservo-Servos](ServoProgrammer-de.md#expertenmodus) DEAD BAND, BOOST, STRETCH, PAIRING LÖSEN und den Reiter GESPERRT zeigt; standardmäßig AUS, EIN nach 2s Halten (ein kürzerer Druck zeigt den Hinweis auf dem Band), AUS mit einem Tipp. Bleibt über einen Neustart erhalten |

TRIMMUNG ist das einzige Tastenfeld mit Vorzeichen. `+/-` zwischen Punkt
und OK setzt oder entfernt ein führendes Minus, vor oder nach der
Zifferneingabe. OK nimmt -200 bis +200us an und rundet auf den nächsten
5us-Schritt: 13 wird 15, -12 wird -10, -0 wird 0. Bei -201 bleibt das
Tastenfeld offen und zeigt den Bereich in Warnfarbe. Ein Vorzeichen ohne
Ziffern gilt als leere Eingabe. Andere Tastenfelder haben kein `+/-` und
behalten ihre Tastenpositionen.

![Das Tastenfeld der TRIMMUNG, -25us getippt](img/de/servo-trim-keypad.png)

Der Ausgangsencoder AS5600 wird nur unter SETUP > SENSORS ein- und
ausgeschaltet ([der Ausgangsencoder](#sensors-der-ausgangsencoder)). Der
Sensor ergänzt den Ruderhornwinkel unter GEMESSEN sowie in CSV und Bericht
eines Laufs ([Servo](Servo-de.md#der-ausgangsencoder)). SENSOR-MITTE in
den Listen von LIVE und RUDER und die Zeile NULLPUNKT auf LIVE übernehmen
den aktuellen Zählerstand als Mitte, mit dem Servo in Neutral; ohne
Messwert sagt die Listenzeile
`Kein AS5600-Wert: richte ihn unter SENSORS ein`.

![Die Liste von RUDER mit eingeschaltetem Ausgangsencoder](img/de/servo-encoder.png)

Die Spannungs- und Stromgrenzen von SUPPLY begrenzen Sollwerte und
Teststufen. Sie stehen auf einer 600 x 48px großen Taste unter dem Feld
von TEST: `GRENZEN 21.00V 5.00A: SUPPLY ÖFFNEN`. Tippe darauf, um die
Optionsliste von SUPPLY oben zu öffnen und sie einzustellen; bei
eingeschaltetem Netzteilausgang bleibt die Liste zu, und das Band nennt
den Grund. Das erste Home-Feld schließt die Liste, das nächste führt zu
TEST zurück. Das Verlassen von SERVO schaltet auf SAFE, beendet Sweep
oder Test und schaltet eine von SERVO eingeschaltete Versorgung aus;
daher teilt die Taste die Sperre der Taste PORT: ARMED, ein Sweep, ein
Lauf oder eine Programmierung, die den Port hält.

![Die Liste von PORT](img/de/servo-port.png)
![Die Liste von PORT auf dem Carrier, J1 und J2 daneben](img/de/servo-port-rbmod.png)

Die Taste PORT, x 636 bis 1016 und y 8 bis 56 über dem Ausgangsfeld, nennt
die angesteuerten Pins und ihr Protokoll. Ein Tippen öffnet die Liste der
SERVO-PWM-Pins (`OUTPUTS`, bis sie gelesen sind) und PROG-PORT 1 bis PROG-PORT 4 über dem linken Feld; eine Wahl setzt
SERVO-TESTER, die im NVS (nichtflüchtiger Speicher) gespeicherte
Einstellung ZIEL, wie es die Zeilen SERVO-TESTER von OUTPUTS tun, und
fordert das Speichern an. Ein Programmierport mit Pin steht mit ihm
in der Liste, `GPIO 13 PROG-PORT 1`. Auf dem rbmod-Carrier heißen die Einträge
`J2 SERVOAUSGÄNGE` und `J1-1 PROG-PORT` bis `J1-4 PROG-PORT`
([Portnamen](#portnamen)), und ein vom Carrier abgelehnter Port zeigt seine
Ablehnung und nimmt keine Wahl an. Die Einträge nehmen dort die linke
Spalte, J1 und J2 stehen in der rechten
([Die Ports neben einem Pin](#die-ports-neben-einem-pin)). Ohne Carrier, mit gelesener Bindung
und keinem als SERVO PWM gebundenen Ausgang, lautet der erste Eintrag
`OUTPUTS: KEIN PIN, OUTPUTS ÖFFNEN`: eine Wahl setzt OUTPUTS als Ziel und
öffnet OUTPUTS auf dem Protokoll SERVO PWM, wo dessen Pins gebunden
werden. Das Verlassen schaltet den Prüfstand auf SAFE wie jeder andere
Weg hinaus. Das Home-Feld dort führt zu dem SERVO-Bildschirm zurück, auf
dem die Liste geöffnet wurde: LIVE, SWEEP, TEST, LIMIT RUN, RUDER oder
RUDER AUTO. Die Taste folgt dem wirklich
angesteuerten Ziel, auch bei ausstehendem Schreibvorgang oder einem
angeforderten Port ohne Pin.

Die Taste PORT ist in ARMED oder bei angefordertem ARM, während
laufendem oder pausiertem Sweep, automatischem Test oder Endlagenlauf
und bei gehaltenem Programmierport gesperrt und abgeblendet; ein Tippen
nennt die Sperre im Alarmband und öffnet nichts. Sie nennt weiterhin das
Ziel. Das Ausgangsfeld bleibt neben Seiten, Tastenfeldern und
Servoprogrammierung sichtbar und zeigt den Pin auch bei verdecktem
linken Feld. Die Portzeile der Fußleiste wiederholt ihn auf jedem
SERVO-Bildschirm.

![Die Liste von PORT mit den Ports des Servo Moduls](img/de/servo-port-node.png)

Ist SERVO MODUL in SETUP > WIRELESS eingeschaltet, ergänzt die Liste die
Ports des Servo Moduls `MODUL S1` bis `MODUL S9` als 3 x 3 Tasten von
93 x 48px rechts der lokalen Einträge, die dann die linke Hälfte der
Liste einnehmen. Eine Wahl nimmt einen Modulport nur von einem Modul an,
dessen letzter Rahmen jünger als 500ms ist und dessen IOmcu Platine 4
ist (das Servo Modul(9x)). Sie setzt SERVO-TESTER auf MODUL S1 bis MODUL S9,
die Werte 5 bis 13 der Einstellung. Jede andere Modulport-Taste ist grau,
ihr Name in der Warnfarbe, und ein Tippen nennt den Grund im Alarmband:
`MODUL S3: KEIN SERVO MODUL VERBUNDEN. SCHALTE ES EIN ODER BINDE EINS UNTER WIRELESS` oder
`MODUL S3: NUR AM SERVO MODUL(9x), DIESES HAT PLATINE 3. NIMM EINEN PROG-PORT`. Ein
Modul mit Platine 3 behält den Bildschirm SERVO MODUL und SETUP >
WIRELESS.

Ein Modulziel bleibt das Ziel, was das Modul auch tut. Solange ARM darauf
abgelehnt wird, zeigen die Taste PORT und die Fußleiste `MODUL S3` in der
Warnfarbe, und der Grund steht im Alarmband und auf der READY-Karte. Bei
verbundenem Modul mit Platine 4 treiben LIVE, SWEEP und RUDDER den Port,
sobald er Befehle nimmt
([Servo](Servo-de.md#live-sweep-und-rudder-an-einem-modulport)), ebenso
LIMIT RUN und RUDER AUTO; das Halten von TEST startet SERVO MODUL > TEST
an dem Port
([Servo](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport)).
KST und HITEC führen ihre Sitzungen am Modulport aus und haben kein ARM.
Ein Modulziel fällt nie auf die lokalen Ausgänge zurück. Ein Panel ohne
Modulports liest ein gespeichertes MODUL S1 bis MODUL S9 als OUTPUTS.

#### Portnamen

Jeder Bildschirm, jede Liste, die Fußleiste, die Karten BEREIT und das Alarmband
nennen einen Port nach dem Platz, in den sein Stecker gehört, und danach, was
der Port tut:

| Platine | Servoausgänge | Programmierport | Sein Puls aus |
| --- | --- | --- | --- |
| rbmod-Carrier V1 und V2 | `J2-1,2,4 SERVO PWM` | `J1-1 PROG-PORT` | `J1-1 PROG-PORT PWM AUS` |
| rbmod-Carrier, Version nicht bekannt | `J2-1,2,4 SERVO PWM` | `GPIO 15 PROG-PORT 4` | `GPIO 15 PORT 4 PWM AUS` |
| ein Modul mit wählbaren Pins | `GPIO 2 GPIO 4 SERVO PWM` | `GPIO 13 PROG-PORT 1` | `GPIO 13 PORT 1 PWM AUS` |
| ein Modul, Pin nicht bekannt | `OUTPUTS` | `PROG-PORT 1` | `PROG-PORT 1 PWM AUS` |

`J1-1` ist Position 1 des Steckers, den die Platine mit J1 beschriftet. Port n
ist bei beiden Versionen J1 Position n; der GPIO dahinter folgt der Version, die
auf LAYOUT gewählt ist ([Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)). Eine
Textzeile nennt den Platz allein, `J1-1`, an einem Modul `PORT 1`. In die 20
Zeichen einer Karte BEREIT passen `J1-1 PWM AUS` und `PROG-PORT 1 PWM AUS`. Der
GPIO steht in den Zeichnungen von J1 und J2, auf LAYOUT und auf OUTPUTS.

Die Version ist bekannt, sobald das Panel sie aus einem IOmcu ab Link-Protokoll
4.61 gelesen hat. Ohne sie, also vor dem ersten Lesen und mit einem älteren
IOmcu, steht die Position eines Ports von J1 nicht fest: Das Panel nennt den
Port nach dem GPIO seiner Leitung, `GPIO 15 PROG-PORT 4`, in einer Textzeile
`GPIO 15`. Die Namen von J2 bleiben, denn J2 ist bei beiden Versionen gleich.
Die Zeichnungen auf SERVO, KST, HITEC und OUTPUTS heben dann keine Position von J1
hervor, nennen weder ihre GPIOs noch die Reihenfolge von S, + und - und melden
`VERSION NICHT AUSGELESEN: SIEHE LAYOUT`. Wird die Version gelesen, ändern sich die
Namen auf dem offenen Bildschirm, und eine offene Portliste schließt.

Die Version bleibt bekannt, wenn die Verbindung abreißt. So ändert sich kein Name,
während jemand mit dem Stecker in der Hand davorsteht. Unbekannt ist sie wieder,
wenn eine Verbindung zu einer anderen Platine, zu einem IOmcu vor Link-Protokoll
4.61 oder ohne ausgelesene Version zustande kommt.

Eine Sitzung mit KST, HITEC, ESC oder YGE an einem Servo Modul nennt in jeder
Zeile den Port des Moduls, `MODUL S3`. Der Eintrag eines unterbrochenen
HITEC-Schreibvorgangs enthält nur den GPIO, nicht, ob er zum Prüfstand oder zu
einem Modul gehört. Seine Zeilen nennen deshalb `GPIO 13`; ein KST-Eintrag aus
der Zeit vor der Modulzeile ebenso. Am Carrier ist ein anderer GPIO als 0, 13, 14
und 15 kein Programmierport des Prüfstands: Die Zeile lautet
`GPIO 18 des Servo Moduls`.

PORT n in einer Zeile „misst“ von SENSORS ist am Carrier J1-n; AUSGANG n dort und OUT n bei
ZUORDNEN ist der n-te belegte Ausgang, nicht J2-n.

Ein Modulport heißt `MODUL S3` (höchstens 8 Zeichen) auf der Taste PORT, in
der Fußleiste, in der Liste und im Alarmband, und
`SERVO MODUL S3 GPIO 18` (höchstens 21 Zeichen), wo sein voller Name
steht, mit dem GPIO aus dem Katalog der Modulplatine. `MODUL` beginnt nie
den Namen eines lokalen Pins. Eine Zeile mit beiden nennt zuerst die
lokalen Pins, dann die Modulports, dann `+N` für die, die nicht in ihre
25 Zeichen passen: `GPIO 2 MODUL S3`.

SERVO-TESTER wählt OUTPUTS oder PORT 1, PORT 2, PORT 3 oder PORT 4. Bei OUTPUTS nennt die Taste PORT
die der Rolle SERVO PWM zugeordneten GPIOs, etwa `GPIO 4 SERVO PWM` oder
`GPIO 2 GPIO 4 SERVO PWM`. Es nutzt 25 Zeichen und zählt weitere Pins mit
`+N`: 8 Pins ab GPIO 40 ergeben `GPIO 40 +7 SERVO PWM`. Der Wert
steht in Warnfarbe, wenn kein Pin zugeordnet ist (`KEIN SERVO-PWM-PIN`)
oder keine Zuordnung ausgelesen wurde (`PINS NICHT AUSGELESEN`).

Bei einem Programmierport nennt die Taste PORT als einfachen Text dessen Nummer und den
vom IOmcu gemeldeten GPIO, etwa `GPIO 13 PROG-PORT 1`. Testerbefehle
verändern dann die Standard-Servo-PWM-Ausgänge nicht. Diese halten bei
ARMED ihre Ruhepulse in der Mitte zwischen den Endpunkten.

Ein Port ohne nutzbaren Pin zeigt nur `PROG-PORT 1`; den Grund nennt
die Karte BEREIT in Rot. Das gilt ohne Pin, bei beim Start abgelehntem Pin, FUNKTION
KEINE oder einem im IOmcu fehlenden Port. Der IOmcu behält dann die
Standardausgänge als Ziel; der Tester sendet ihnen jedoch nur eine
Freigabe. SWEEP bleibt abgeblendet, bis der Port einen SERVO-PWM-Pin hat
oder SERVO-TESTER die Standardausgänge wählt. Bei PORT-PWM aus sendet der Port keinen
Puls, und die Taste PORT zeigt `GPIO 13 PORT 1 PWM AUS` (22 Zeichen bei zweistelligem
Pin) oder `PROG-PORT 1 PWM AUS`.

Zwei Warnzustände nennen kein Ziel und senden keine Testerbefehle:
`KEINE VERBINDUNG`, wenn kein IOmcu antwortet, und `UNBEKANNT`, wenn die
Programmierport-Page seit dem Verbindungsaufbau nicht gelesen wurde,
ein Schreiben unbestätigt blieb oder ein Lesen unbeantwortet war.
Bei gehaltenem Programmierport nennt die Taste PORT weiterhin das IOmcu-Ziel,
Port oder Ausgänge. Die Servoprogrammierung steuert den Port; der Tester
sendet nichts.

Die Page wird alle 500ms gelesen. Ein IOmcu vor Protokoll 4.13 hat sie
nicht und verwendet Standardausgänge. Die Taste PORT folgt dem bestätigten Zustand
des IOmcu. Änderungen von SERVO-TESTER warten auf einen ruhenden Prüfstand
und erscheinen nach der Übernahme. Der IOmcu startet mit Standardausgängen
und kehrt zu ihnen zurück, wenn eine Programmiersitzung ihren Port ohne
Pin lässt. In SAFE stellt das Panel den gewählten Port innerhalb einer
Page-Abfrage, 500ms, wieder her, ohne auf ARM zu warten.

![Die Taste PORT mit PROG-PORT](img/de/servo-target.png)

| Typ | Mitte | Weg | Pulsraten |
| --- | --- | --- | --- |
| STANDARD PWM | 1500us | 1000-2000us | 50, 60, 100, 150, 200, 250, 300, 333Hz |
| NARROW 760 | 760us | 660-860us | wie STANDARD PWM |
| WIDE | 1500us | 800-2200us | wie STANDARD PWM, bis 312Hz |
| HELI CYCLIC | 1520us | 820-2220us | 50, 120, 200, 333Hz |
| HELI TAIL 760 | 760us | 410-1110us | 200, 333, 560Hz |

Jeder Puls braucht eine Pause vor dem nächsten Frame. STANDARD PWM,
NARROW 760 und WIDE verlangen mindestens 1ms. Ihre höchste Rate ist daher
`1 / (längster Puls + 1ms)`, also 333Hz bei 2000us. Heli-Profile verwenden
Rotorflights Raten für digitale Taumelscheiben- und Schmalband-Heckservos
mit mindestens 0,5ms Pause.

Eine Pulsrate ohne die nötige Pause wird abgelehnt, ebenso ein für die
aktive Rate zu langer PULS MAX. Die Pause folgt dem längsten vom IOmcu
ausgebbaren Puls, dem oberen Ende des Befehlsbereichs. Das ist PULS MAX
oder ein längerer Puls, wenn PULS MITTE näher an MAX als an MIN liegt:
um die Differenz zwischen den Abständen MITTE–MIN und MITTE–MAX. Auch eine PULS MITTE,
die dieses obere Ende über die nötige Pause hinaus verschiebt, wird
abgelehnt.

**Ein Heli-Typ oder eine Pulsrate über 60Hz kann ein ungeeignetes Servo
zerstören.** Die Auswahl öffnet eine Warnung in Gefahrenfarbe. Sie nennt
Einstellung und Gefahr und übernimmt erst nach vollständigem Halten von
2s HALTEN ZUM ÜBERNEHMEN. ABBRECHEN, Herausgleiten, verlorene Berührung
oder Verlassen der Seite übernimmt nichts. Der aktive Typ und die Rate
behalten im rechten Feld einen roten Rand und das Warnzeichen. Jeder Neustart setzt STANDARD PWM mit 50Hz,
sodass ein anschließend angeschlossenes Servo keine für ein anderes
Servo gewählte Rate erhält.

![Die Warnung](img/de/servo-warning.png)

**Die Pulsrate erreicht die Pins** über die SERVO-Page des IOmcu
(Protokoll 4.1) und gilt für ZIEL. Bei OUTPUTS betrifft sie jeden
PWM-Ausgang, dessen erster Kanal die Rolle Ruder hat. PPM und S.BUS behalten
ihre eigenen Frames. Bei PROG-PORT betrifft sie dessen Pin; jeder Slot behält
seine eigene Rate (Protokoll 4.19). Andere Programmierports laufen mit 50Hz.

Teilt ein Programmierport seinen PWM-Slice mit einem weiteren
Programmierport, sind nur 50Hz möglich. Der RP2350 gibt beiden Pins einen
gemeinsamen Teiler und Wrap; höhere Raten werden abgelehnt. Ein ZIEL-Wechsel
setzt die Rate auf 0: Jeder Ausgang verwendet seine eigene Rate. Die Seite
sendet ihre Rate mit der nächsten und jeder gehaltenen Position erneut.
Ein Profilwechsel bei ARMED in Ruhelage sendet die Ruhelage mit der Rate
neu; ein Wechsel während ausstehendem ARM gilt für dieses ARM.

Eine höhere Rate wird erst gesendet, nachdem alle Pulsbreiten angekommen
sind. Jede andere Rate geht ihnen voraus; breitere Pulse warten auf ihre
Übernahme. So wird keine hohe Rate mit den breiteren Pulsen eines
langsameren Profils kombiniert. AUSGANG meldet das Ergebnis:

| Hinweis | Bedeutung |
| --- | --- |
| Aktiv | die Rate läuft auf dem Ziel, das der IOmcu hält, benannt nach seiner PROG-Page: `Aktiv: OUTPUTS laufen mit 330Hz.` (`J2 SERVOAUSGÄNGE` auf dem Carrier) oder `Aktiv: GPIO 13 PROG-PORT 1 läuft mit 330Hz.`, der Port mit der Nummer, die ZIEL nennt: PORT 1, PORT 2, PORT 3 oder PORT 4. Der Hinweis steht in der Warnfarbe, solange dieses Ziel vom gewählten ZIEL abweicht (zweite Zeile `Der gewählte PORT ist nicht aktiv.`; PROG-PORT ohne an den Port zugeordneten Pin lässt OUTPUTS das Ziel), solange das Port-Ziel keinen Pin hat, solange PORT-PWM AUS ist (`Keine Pulse: Schalte PORT-PWM EIN.`; auf dem rbmod-Carrier mit PORT-PWM EIN und PROG 5V aus `PROG 5V AUS: ARM SCHALTET ES EIN`, als Überschrift von AUSGANG) und solange das Ziel unbekannt ist. Mit einem IOmcu vor Protokoll 4.19 lautet der Hinweis "jedes PWM-Ruder läuft mit": ein solcher IOmcu fährt jede PWM-Ruder mit der Rate, gleich was ZIEL nennt. Ohne Verbindung lauten beide `Pulsrate unbekannt, kein IOmcu: Prüfe das CAN-Kabel.` in der Warnfarbe: ein IOmcu, der bei unterbrochener Verbindung neu startet, fährt jeden Pin wieder mit seiner eigenen Rate. Mit einem gewählten Port eines Servo Moduls steht dort `Aktiv: MODUL S1 läuft mit 50Hz.` und `Das Modul gibt die Rate vor, nicht PULSRATE.` oder `MODUL S1: seine Rate ist nicht bekannt.`, solange die Pages des Moduls keinen Ausgang am Pin des Ports enthalten |
| Die Pulsrate wird mit der nächsten Position | noch nicht geschrieben |
| ABGELEHNT | ein Puls des Ziels (eines Ruders, oder des Programmierports, solange sein Puls eingeschaltet ist) ist länger als der Frame bei dieser Rate, oder ein Pin des Ziels teilt sich einen PWM-Slice mit einem Ausgang auf einer anderen Rate; die Pins behalten ihre Rate |
| Dieser IOmcu nimmt keine Pulsrate | Protokoll 4.0: jeder PWM-Ausgang läuft mit den 50Hz seiner Zuordnung |

Ein IOmcu-Neustart oder eine auf OUTPUTS geschriebene Zuordnung setzt
jeden Slot auf seine eigene Rate zurück, bei Servos 50Hz. Die Seite
sendet ihre Rate mit der nächsten Position anhand der aktiven Zuordnung
erneut. Ein Zuordnungsschreibvorgang wartet, wenn das Zurücksetzen
unbeantwortet (`KEINE VERBINDUNG` auf OUTPUTS) oder abgelehnt (`ABGELEHNT`) ist.

ARM bleibt auf jeder Seite gesperrt, solange die Rate von ZIEL unbekannt
ist: `Pulsrate des Servos unbekannt. Halte ARM erneut.` Ein bei fehlender
Verbindung angefordertes ARM erreicht den IOmcu erst nach erfolgreichem
Zurücksetzen.

AUSGANG-Einstellungen, HV-SERVO, MODUS und SERVOPULSE des Endlagenlaufs gelten für
die Sitzung. SWEEP, automatischer Test, PRÜFLING und ZIEL werden im NVS
gespeichert. Eine Änderung in einer OPTIONEN-Liste gilt bis SPEICHERN in
der Leiste als nicht gespeichert. Eine Wahl unter PORT fordert das
Schreiben sofort an; es erfolgt im
ersten Frame bei ruhendem Prüfstand ([Werte behalten](#werte-behalten)).
Die Seite KST EXPERT MODE zeigt `GESPEICHERT`, `SPEICHERN AUSSTEHEND`,
`NICHT GESPEICHERT` oder `ÄNDERUNGEN IN SETUP NICHT GESPEICHERT` unter ihrem Namen.

![Das Feld von TEST](img/de/servo-test.png)
![Die Liste des automatischen Tests](img/de/servo-test-settings.png)
![Die Einstellungen des Endlagenlaufs](img/de/servo-limits.png)
![Der Name](img/de/servo-name.png)

Aktuelle Einschränkungen:

- Bis die Seite eine Stellung sendet, laufen die Pins mit der Rate, die die
  SERVO-Page hält; nach einem Neustart oder einer neuen Zuordnung sind das 50Hz.
- Am Netzteilmodell des Panels sind die Ströme des automatischen Tests die Last des Modells, nicht die
  des Servos: ein Lauf dort misst das Modell. [Was nicht gemessen ist](Servo-de.md#was-nicht-gemessen-ist).
- Das Netzteil auf der rechten Fläche ist das von SUPPLY: der PD mini, wenn
  der Abschnitt PD MINI der SUPPLY-Optionen ihn aktiviert, sonst das Modell des Panels, dessen Spannung, Strom
  und Leistung simuliert und nicht gemessen sind.

## Netzteil

![Netzteil](img/de/supply.png)

SUPPLY stellt den PD mini ein, schaltet ihn und zeichnet seine Messwerte
auf. Der PD mini ist ein programmierbares Netzteil und USB-PD-Trigger
(USB Power Delivery), gesteuert über UART (Universal Asynchronous
Receiver-Transmitter). Der IOmcu verwendet einen PIO-UART (Programmable
Input/Output) auf zwei Pins, über die SUPPLY-Link-Page (Protokoll 4.3).
Das Panel schreibt die Page und liest sie alle 100ms.

Ist der PD mini in der Optionsliste aktiviert, zeigt die
Kopfzeile Modul und UART-Pins, etwa `PD MINI TX GPIO 19 RX GPIO 18`, aus
den Einstellungen PD mini TX und PD mini RX. Ein fehlender Pin oder beide
Signale auf demselben GPIO ergeben `PD MINI OHNE PINS`. Bei deaktiviertem
Modul verwendet das Panel sein Netzteilmodell. Die Kopfzeile zeigt
`SIMULIERT: SCHALTE IN PD MINI EIN`; die Menükachel trägt SIMULIERT.

![SUPPLY mit abgeschaltetem PD mini: das Modell des Panels](img/de/supply-model.png)

Die Fußleiste zeigt `[SUPPLY] [AUSGANG EIN / AUS] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)).
Die Zeile unter SUPPLY nennt die Quelle: `PD MINI TX GPIO 19 RX GPIO 18`,
`PD MINI OHNE PINS` oder `SIMULIERT`, in der Warnfarbe ohne Pins oder
solange der PD mini nicht antwortet. OPTIONEN öffnet die 9 Einstellungen
des Netzteils und die Anschlüsse des PD mini als eine Liste
([Netzteil, Optionen](#netzteil-optionen)). Die Menükachel öffnet die Seite
mit geschlossener Liste.

Die Kopfzeile, y 8 bis 48 des Inhalts ab x 18, zeigt Modul, Pins und
ONLINE oder ANTWORTET NICHT in 10 x 20. Rechts steht in 8 x 16 der
zulässige Sollwertbereich, etwa `3.3-8.4V  0.50-5.00A`; die Liste
wiederholt ihn neben ihrer Überschrift AUSGANGSGRENZEN. Die Kopfzeile
bleibt unter Tastenfeld und Bestätigungsdialog sichtbar.

Die 380px breite rechte Leiste zeigt vier 64px hohe Messwertfelder
SPANN., STROM, LEIST. und MODUS, darunter STEUERUNG mit mAh und Wh des
Laufs in der Titelzeile und SPITZENWERTE ZURÜCKSETZEN (264 x 48px), rechts
davon GRAFIK (84 x 48px), sobald seit dem Einschalten ein SUPPL-Log
geschlossen wurde
([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)). AUSGANG EIN
/ AUS ist das mittlere Feld der Fußleiste, y 444 bis 492 des Inhalts,
x 348 bis 676, wo MOTOR & ESC ARM hat. Beide Spalten enden bei y 436 des
Inhalts.

Das Layout entspricht MOTOR & ESC. Links stehen das Ausgangsfeld mit
GRAFIK | TABELLE unter dem Titel und einer 78px hohen Grafik, darunter
SOLLWERTE. Jede
Sollwertzeile enthält Name, `-0.1` (72 x 48px), Reglerbahn (312 x 48px),
`+0.1` und ein Wertefeld von 120 x 48px.

Die Grafik zeigt Spannung, Strom und Leistung der letzten 30s. Rechts
stehen Messwerte, niedrigste Laufspannung sowie höchster Laufstrom und
höchste Leistung. MODUS nennt die Regelung: CV (Constant Voltage,
Konstantspannung) hält den Spannungssollwert, CC (Constant Current,
Konstantstrom) die Strombegrenzung. CC steht in Warnfarbe, weil das
Netzteil der Last dann nicht die eingestellte Spannung liefert.

SPANN. und STROM nennen den Sollwert in Klammern hinter ihrer Beschriftung.
Die Grafik zeichnet ihn gestrichelt in Farbe und Skala des jeweiligen
Messwerts; TABELLE zeigt beide. Der Klammerwert ist der vom Netzteil
bestätigte Sollwert. Antwortet es nicht, erscheint der auf dem Panel
gesetzte Wert.

| Sollwert | Modell | PD mini | Tasten |
| --- | --- | --- | --- |
| SPANNUNG | 3,3 bis 21V, Schritte von 20mV | 1 bis 20V, Schritte von 10mV | 0,1V |
| STROMBEGRENZUNG | 0,5 bis 5A, Schritte von 50mA | 0,05 bis 3A, Schritte von 10mA | 0,1A |

Das Modell verwendet das weiteste Profil einer USB-PD-PPS-Quelle
(Programmable Power Supply): 3,3 bis 21V bei bis zu 5A. Die PD-mini-Bereiche
stammen von der Herstellerseite und sind nicht gemessen. Als
Abwärtswandler kann er seine Eingangsspannung nicht übersteigen. Seine
zusätzliche Spannungsgrenze liegt 0,7V unter dem gemeldeten Eingang;
5V am Eingang erlauben daher höchstens 4,3V.

Unter 1,7V Eingangsspannung bleibt die angezeigte Grenze beim Mindestwert
1V. Unter 1,5V bleibt der Ausgang aus. Ohne Eingangsmesswert gilt 20V.
Ein Sollwert über der Eingangsspannung versetzt das Modul in ERR, bis es
aus- und wieder eingeschaltet wird. Der benötigte Abstand ist nicht gemessen.

Die Grenze liegt 0,2V über der Abschaltlinie (siehe unten). Damit darf die
Eingangsspannung unter Last um 0,2V sinken, bevor ein Sollwert an der Grenze
zur Abschaltung führt. Die Grenzen der Optionsliste engen beide Bereiche zusätzlich ein.
Die Regler folgen dem aktiven Netzteil. Tippe auf eine Reglerbahn, um den
Wert unter dem Finger zu setzen.

**Tippe auf SPANN., STROM oder ein Sollwertfeld, um das Tastenfeld zu
öffnen.** Es belegt die linke Spalte unter der Kopfzeile, 620 x 380px,
mit Tasten von 145 x 76px. Die Titelzeile zeigt den erlaubten Bereich; der aktuelle
Wert bleibt bis zur ersten Ziffer blass. OK übernimmt einen Wert im
Bereich und rundet auf die Schrittweite des Netzteils. Außerhalb des
Bereichs wird der Wert abgelehnt und der Bereich in Warnfarbe markiert.
OK ohne Eingabe oder ABBRECHEN behält den bisherigen Sollwert.

![Das Tastenfeld](img/de/supply-keypad.png)

**Änderungen bei eingeschaltetem Ausgang benötigen eine Bestätigung.**
Ein neuer Sollwert vom Regler, den Schritttasten oder dem Tastenfeld
öffnet eine Rückfrage mit der Änderung. ÜBERNEHMEN sendet sie an das
Netzteil. ABBRECHEN verwirft sie und setzt den Regler zurück. Eine
Ziehbewegung fragt einmal beim Loslassen; bis dahin bleibt der alte
Sollwert aktiv. Endet das Ziehen ohne Abheben des Fingers, etwa durch
einen zweiten Finger auf dem Home-Feld oder verlorenen Touch, erscheint
keine Rückfrage und der Regler kehrt zurück. Bei ausgeschaltetem Ausgang
ist keine Bestätigung nötig.

STOP schließt die Rückfrage unbeantwortet. ÜBERNEHMEN im selben Frame
wie STOP (etwa 50ms) ändert nichts. In der Optionsliste lässt sich die
Bestätigung für Regler und Tastenfeld getrennt ausschalten.

![Die Frage](img/de/supply-confirm.png)

**AUSGANG EIN benötigt 2s Halten**, mit derselben Geste und demselben
Farbwechsel wie ARM. Die Taste ist grau und nimmt kein Halten an, solange
die Kopfzeile `ANTWORTET NICHT` zeigt: Ein Tippen sagt `PD mini antwortet
nicht. Prüfe seine Pins in den OPTIONEN und die Kabel.` AUSGANG AUS wirkt beim Aufsetzen: Ein Finger, der
von der Taste rutscht, oder ein verlorenes Touch-Signal hat ausgeschaltet. STOP schaltet
den Ausgang auf jeder Seite aus. Dasselbe gilt für andere Stopps:
einen nicht antwortenden Touch-Controller, verlorene Touch-Ereignisse
beim Einschalten, bevor ein ganzer Frame EIN gesehen hat, einen IOmcu,
der ARMED nicht aufrechterhält, ein nicht antwortendes Netzteil oder
eine Abschaltung. Der Ausgang bleibt bis zum erneuten Einschalten aus.

Beim Verlassen schaltet SUPPLY einen von ihm eingeschalteten Ausgang
aus, einschließlich einer noch ausstehenden Einschaltanforderung.
SERVO, ESC STICK und RECEIVER behandeln ihre Ausgänge ebenso. Ausgenommen ist
SERVO bei gehaltenem Programmierport; dessen Ausgang bleibt bis zur
Portfreigabe an (siehe SERVO). Versorge ein Servo über SERVO und einen
ESC über ESC STICK. MOTOR & ESC schaltet keine Versorgung; seine
ESC-Läufe verwenden eine eigene Stromquelle.

Ein von einer anderen Seite eingeschalteter Ausgang bleibt beim
Verlassen von SUPPLY unverändert. Ein Ausgang, der an ist, ohne dass ihn
eine Seite eingeschaltet hat, etwa nach einem Neustart nur des Panels, geht
beim Verlassen von SUPPLY, SERVO, MOTOR & ESC (ESC STICK) oder RECEIVER aus, und das Band
sagt es; er bleibt an, solange ein Programmierport ihn hält, ein Lauf
arbeitet oder die DURCHLEITUNG an ist. PROG 5V auf einem Board, das es
schaltet, tut dasselbe beim Verlassen von SUPPLY, SERVO oder RECEIVER. Tastenfelder, Rückfragen und die
Optionsliste zählen nicht als Verlassen. VERBINDUNG VERLOREN,
das kein STOP hat, öffnet sich bei eingeschaltetem Ausgang nicht.

**Das Home-Feld führt eine Ebene zurück.** Das Schließen eines Dialogs
lässt den Ausgang unverändert; beim Rückweg ins Menü gilt die Abschaltregel:

| Von | Das Home-Feld führt zu |
| --- | --- |
| der Rückfrage | dem, was darunter liegt; die Änderung wird verworfen, wie ABBRECHEN sie verwirft |
| einem Tastenfeld | dem, was darunter liegt, LIVE oder der Optionsliste; der Wert bleibt unverändert |
| der Optionsliste | LIVE, über die Warnung beim Verlassen, solange eine Änderung ungeschrieben ist |
| LIVE | dem Menü; ein Ausgang, den SUPPLY eingeschaltet hat, geht aus |

**Beim PD mini** hat AUS Vorrang vor anderen ausstehenden Schreibvorgängen
an die SUPPLY-Page. Der IOmcu schaltet den Ausgang auch selbst ab, wenn
der Panel-Heartbeat ausbleibt. Bei aktiviertem PD mini bedeutet ANTWORTET
NICHT: Kein IOmcu mit Protokoll 4.3 antwortet, oder die Page-Messwerte sind
älter als 1500ms. Ein eingeschalteter Ausgang wird dann abgeschaltet.

Antwortet die Page, aber der Messwertzähler SAMPLES des Moduls bleibt
stehen, zeigt die Kopfzeile weiter ONLINE. Das kann bei fehlgeschlagenen
Anzeigelesungen trotz erfolgreicher anderer Abfragen auftreten. Nach
1500ms ohne neuen Messwert zeigen Spannung, Strom und Leistung Striche;
Abschaltungen, Spitzen und Summen verwenden keinen Messwert. Nach
3000ms (`SUPPLY_LINK_BLIND_MS`) schaltet der Ausgang mit
`Keine Werte vom Netzteil, es ist aus. Prüfe seine Kabel, dann schalte es ein.` ab.

Bei häufigen Sollwertänderungen, etwa Ziehen mit Rückfrage Regler AUS
und ungefähr einem Wert alle 50ms, priorisiert der Treiber
überfällige Abfragen. Eine 400ms verspätete Abfrage (`PDMINI_POLL_LATE_MS`)
kommt vor dem nächsten Sollwertschreiben. Solche Abfragen werden einzeln
mit einer anderen Transaktion dazwischen eingeplant. Zustandsabfragen und
Eingangsspannungsabfragen vor einem Schreiben dürfen auch unmittelbar
auf eine andere Abfrage folgen. Bei sofortigen Antworten liegen
Anzeigelesungen etwa 500ms und Zustandsabfragen etwa 900ms auseinander,
jeweils mit bis zu zwei zusätzlichen Transaktionen. Selbsttätiges
Umschalten des Moduls wird während des Ziehens erkannt. Die
Eingangsspannung wird vor Sollwertschreiben oder EIN nur bei ausstehendem
Auftrag gelesen, nie zwischen den Abfragen für EIN.

Das Host-Modell prüft 40 Startphasen mit Antworten bis 390ms Verspätung,
innerhalb der Wartefrist von 400ms:

| Vorgang | Dauer bei Antworten bis 390ms Verspätung |
| --- | --- |
| Ein Sollwert erreicht das Modul | innerhalb von 2,5s |
| EIN bei bereits geschriebenen Sollwerten | innerhalb von 3,6s |
| EIN direkt nach Sollwertänderung oder Ziehen | bis 7,5s |
| Modul schaltet seinen Ausgang beim Ziehen selbst | innerhalb von 2,1s erkannt |
| Modul schaltet trotz angefordertem AUS ein | innerhalb von 1,8s in Ruhe oder 2,1s beim Ziehen abgeschaltet; bei sofortigen Antworten etwa 500ms |

Die Antwortzeit des echten Moduls ist nicht gemessen. Verzögerte Antworten
verlängern die vorgesehenen 500ms für Zustands- und Eingangsspannungsabfragen,
weil jede Transaktion ihre Antwortzeit benötigt. In Ruhe liegen
Eingangsspannungsabfragen bei 100ms Verzögerung 850ms auseinander, bei
200ms 1,3s und bei 390ms 2,5s. Zustandsabfragen können 1,5s auseinanderliegen.

Beim Ziehen mit mindestens 279ms Antwortverzögerung wächst die Lücke
zwischen Anzeigelesungen auf 3,7 bis 5,0s (5,0s bei 390ms), über
`SUPPLY_LINK_BLIND_MS`. Der Ausgang schaltet mit
`Keine Werte vom Netzteil, es ist aus. Prüfe seine Kabel, dann schalte es ein.` ab. Die Page-Abfrage des
Panels alle 100ms verlängert die beobachtete Lücke um bis zu 100ms.
Ab 263ms Antwortverzögerung überschreitet die Treiberlücke 2,9s;
eine Abschaltung ist daher ab 263ms möglich. In Ruhe beträgt die Lücke
bei 390ms bis zu 2,5s. Ab 259ms überschreitet sie 1,4s, ab 279ms 1,5s;
die Anzeigen können daher ab etwa 260ms Striche zeigen.

Auch ein vom IOmcu abgelehntes EIN (kein Heartbeat) oder aufgegebenes EIN
(Heartbeat ausgefallen oder IOmcu neu gestartet) schaltet den Ausgang
mit Alarm ab. Schaltet das Modul über Überstromschutz oder Taste selbst
aus, bleibt es bis zu einer neuen Haltegeste aus. Weitere Alarme melden
abgelehnte Pins, fehlgeschlagenes Schalten oder nicht übernommene Sollwerte.
Änderungen von Pins oder Baudrate sowie Aktivieren oder Deaktivieren des
PD mini schalten den Ausgang aus.

**Eine zu niedrige Eingangsspannung schaltet den PD-mini-Ausgang ab.**
Bei eingeschaltetem Ausgang fragt der IOmcu die Eingangsspannung bei
sofortigen Antworten alle 500ms ab, bei verzögerten Antworten seltener
(siehe oben). Zwei aufeinanderfolgende Messwerte unter Sollwert plus 0,5V
schalten den Ausgang sofort ab. Das Band nennt beide Werte, etwa
`PD mini aus: Eingang 6.18V, nötig 6.00V + 0.5V. Senke die Spannung.`

Vom Einbruch bis zur Abschaltung dauert es bei sofortiger Antwort etwa
1,0s. Im Host-Modell sind es bei 100ms Antwortverzögerung 1,7s, bei 200ms
1,9s und bei bis zu 390ms bis zu 4,7s. Der Ausgang bleibt bis zu einer
neuen Haltegeste aus. Unter 1,5V Eingangsspannung ist der Mindest-Sollwert
1,0V nicht möglich. EIN wird daher nicht geschrieben; dieselbe Meldung
erscheint.

Ein einzelner niedriger Messwert schaltet nicht ab. Eine fehlgeschlagene
Abfrage erhöht oder löscht den Zähler nicht. Bei eingeschaltetem Ausgang
wird der Sollwert nicht an fallende Eingangsspannung angepasst. Diese
Regel hat keine Messung am Prüfstand: Ob das aktive Modul bei einem
Einbruch in ERR geht, ist nicht gemessen. Sie kann daher einen Lauf
beenden, der sonst weiterlaufen würde.

AUSGANG EIN und AUS, SPITZENWERTE ZURÜCKSETZEN und die Messwerte bleiben
unter Tastenfeld und Rückfrage aktiv. Die Optionsliste öffnet nur bei
ausgeschaltetem Ausgang, AUSGANG AUS liegt also nie darunter. Jeweils nur ein Finger
bedient die Seite: Hält einer ein Bedienelement, hat ein zweiter Finger
auf der Seite keine Wirkung, außer auf AUSGANG AUS und PROG 5V AUS: Ein
Stopp schaltet beim Aufsetzen jedes Fingers aus.

Auf dem [rbmod-Carrier](Carrier-de.md#versorgung) nennt eine Zeile am Fuß
von STEUERUNG die getrennten 5V der Programmierports:
`PROG-PORTS 5V, GPIO 21: EIN`, `AUS` oder nach unbeantworteter Abfrage
`UNBEKANNT`. EIN erscheint in Rot. KST- und Hitec-Programmierung
schalten diese Versorgung. PROG 5V rechts von GRAFIK und TABELLE
ermöglicht das manuelle Schalten und zeigt den INA3221-Messwert wie auf
[SERVO](#servo).
Beim Verlassen schaltet SUPPLY die von seinem Feld eingeschalteten 5V
aus; solange ein Port sie hält, mit der Portfreigabe. Platinen ohne Schalter
zeigen beides nicht.

![SUPPLY auf dem Carrier](img/de/supply-rbmod.png)

Der PD mini auf dem Carrier läuft aus demselben Eingang wie M7. Solange er
diesen Eingang unter 13,5V liest, nennt ihn die Kopfzeile in Rot nach den
Pins des PD mini, `EINGANG 5.1V < 15V` statt `ONLINE`, die zweite Zeile des
Felds lautet `EINGANG 5.1V: BENÖTIGT 15V` in Rot, und PROG 5V EIN ist grau und
nimmt kein Halten an: das Warnband zeigt `EINGANG 5.1V: BENÖTIGT 15V.
VERSORGUNGSSPANNUNG PRÜFEN`. Das Band zeigt diesen Text einmal, sobald der
Messwert niedrig wird, und nimmt ihn zurück, sobald er 13,5V oder mehr
beträgt ([Carrier, Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)).

![SUPPLY mit dem Eingang bei 5,1V](img/de/supply-rbmod-input.png)

### Netzteil, Optionen

OPTIONEN in der Fußleiste öffnet eine Optionsliste
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)):
die 9 Einstellungen des Netzteils unter AUSGANGSGRENZEN, NACH DEM NEUSTART,
ABSCHALTUNGEN und RÜCKFRAGE IM BETRIEB, dann die Anschlüsse des PD mini
unter PD MINI ([Die Zeilen des PD mini](#die-zeilen-des-pd-mini)) und, am
PD mini, PD MINI ZURÜCKSETZEN als letzte Zeile. Die Überschrift
AUSGANGSGRENZEN trägt den geltenden Sollwertbereich,
`3.3-8.4V  0.50-5.00A`. Die Leiste zeigt
`[SUPPLY] [SUPPLY ZURÜCKSETZEN] [SPEICHERN]`, die Quelle unter dem Namen.
Alle Einstellungen bleiben im NVS des Panels über Neustarts erhalten.

Die Liste öffnet bei ausgeschaltetem Ausgang ohne unterwegs befindliches
EIN und schließt, sobald der Ausgang darunter einschaltet, von dieser oder
einer anderen Seite. Sie verdeckt den ganzen Inhalt; AUSGANG EIN liegt
darunter, also schaltet nichts den Ausgang ein, solange sie offen ist.

Tippe auf den Wert einer Zahl für das Tastenfeld. Die Tastenfelder der
Grenzen nehmen den Bereich des Netzteils an, die der Startwerte den
Bereich der Sollwerte; ein Wert außerhalb wird abgelehnt. Eine Änderung
gilt sofort, SPEICHERN fordert das Schreiben an. Es wartet auf einen
Frame bei SAFE ohne ausstehendes ARM, Netzteilausgang aus ohne
ausstehendes EIN und ohne geladene oder gerade abgerufene
Platinenzeichnung. Ungespeicherte SETUP-Änderungen werden mitgeschrieben.
Flash-Schreiben hält beide Kerne einschließlich AUSGANG AUS und
Abschaltprüfung an und wartet deshalb auf diese Bedingungen.

SUPPLY ZURÜCKSETZEN setzt die Einstellungen der Liste auf ihre Vorgaben:
die 9 des Netzteils und die 4 des PD mini, solange deren Zeilen einen
Druck annehmen.

![Die Einstellungen des Netzteils](img/de/supply-settings.png)

| Einstellung | Bereich | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| SPANNUNG MAX | 3,3 bis 21V | 21,00V | die höchste Spannung, die ein Sollwert annimmt |
| STROM MAX | 0,5 bis 5A | 5,00A | die höchste Strombegrenzung, die ein Sollwert annimmt |
| STARTSPANNUNG | bis SPANNUNG MAX | 6,00V | der Spannungs-Sollwert nach einem Neustart |
| STARTSTROM | bis STROM MAX | 2,00A | die Strombegrenzung nach einem Neustart |
| ÜBERSTROM | 0 bis 5A | AUS | Ausgang aus, wenn der Strom ABSCHALTZEIT lang darüber lag |
| ÜBERSPANNUNG | 0 bis 21V | AUS | Ausgang aus, wenn die Spannung ABSCHALTZEIT lang darüber lag |
| ABSCHALTZEIT | 0 bis 5000ms | 100ms | wie lange ein Messwert über einer Abschaltschwelle liegt, bevor sie auslöst |
| Rückfrage Regler | EIN, AUS | EIN | fragen, bevor der Regler einen eingeschalteten Ausgang ändert |
| Rückfrage Tastenfeld | EIN, AUS | EIN | fragen, bevor das Tastenfeld einen eingeschalteten Ausgang ändert |

Sinkt eine Grenze unter einen Sollwert, werden dieser und sein Startwert
sofort gesenkt. Eingaben werden in der sichereren Richtung gerundet:
Grenzen nach unten, sodass 12,01V nur 12,00V erlauben; eine positive
Abschaltschwelle auf mindestens einen Schritt, nie auf AUS. Ein anders
als getippt gespeicherter Wert zeigt den Hinweis im Alarmband:
`Strom max: 1.00A gespeichert, Schritte von 0.05A.` nach 1.03. Eine
Schwelle von 0 ist ausgeschaltet.

VERWERFEN in der Warnung beim Verlassen, oder in der einer anderen Liste,
setzt eine gesenkte Grenze auf ihren gespeicherten Wert zurück und gibt
dem Sollwert, den sie gesenkt hat, seinen Wert von vor der Änderung
zurück, nie über der Grenze. Ein Sollwert wird nur bei ausgeschaltetem
Ausgang wieder angehoben. Bei eingeschaltetem Ausgang bleibt der
Sollwert, wo die Grenze ihn hingesetzt hat, bis zum nächsten AUS, und das
Alarmband sagt es in einer Zeile:
`Strombegrenzung bleibt bei 1.00A, bis der Ausgang aus ist.`, ebenso für
die Spannung oder für beide in einer Zeile. Solange ein Programmierport
das Netzteil hält oder ein EIN unterwegs ist, wartet der Sollwert ohne
Zeile, weil der Ausgang nicht eingeschaltet ist. Eine mit einem anderen
Wert gespeicherte Grenze oder ein seit dem Senken geänderter Sollwert,
vom Bediener, einem Port oder einem anderen Bildschirm, gibt nichts
zurück.

Die Zeit über einer Schwelle beginnt beim ersten Messwert darüber. Ein
Messwert darunter setzt den Zähler zurück; ein fehlender Messwert lässt
ihn unverändert. Bei Abschaltung geht der Ausgang aus. MODUS zeigt bis
zum nächsten Einschalten ABGESCHALTET, und das Band nennt die ausgelöste
Schwelle. In CC hält das Netzteil seine Strombegrenzung. ÜBERSTROM bei
oder über STROMBEGRENZUNG kann daher nicht auslösen. Setze die Schwelle
darunter, um eine zu lange zu viel Strom ziehende Last abzuschalten.

![Eine Abschaltung wegen Überstrom: 2.62A bei einer Schwelle von 2.50A](img/de/supply-trip-i.png)

![Eine Abschaltung wegen Überspannung: 6.72V bei einer Schwelle von 6.50V](img/de/supply-trip-v.png)

Nach einem Neustart ist der Ausgang aus, welche Startwerte auch gelten.

Bei aktivem PD mini endet die Liste mit PD MINI ZURÜCKSETZEN. Es sendet
SYSTEM_RESET. Ein Modul mit ERR nach einem zu hohen Sollwert kann so ohne
Abstecken neu starten. Bei eingeschaltetem Ausgang, an einem Programmierport,
der das Netzteil hält, und bei ARMED nimmt es keinen Druck an
([Die Zeilen des PD mini](#die-zeilen-des-pd-mini)). Etwa 1s später wird
seine Kennung erneut abgefragt. Ob dies jeden ERR löscht, ist nicht
gemessen. Vor IOmcu-Protokoll 4.4 ist der Modulneustart nicht verfügbar;
das Band meldet dies.

### Das Log

Ein Netzteillauf beginnt mit EIN und endet mit AUS. Die Grafik leert sich
beim Einschalten und hält nach dem Ausschalten den Verlauf. Die Summen
mAh und Wh in STEUERUNG integrieren die angezeigten Messwerte über den
Lauf, mit Zeitschritten von höchstens 1s. SPITZENWERTE ZURÜCKSETZEN
beginnt die Extremwerte erneut beim aktuellen Messwert.

Ein Lauf wird in eine eigene `SUPPLnnn.CSV` in `BENCH/LOGS` geschrieben,
eine Zeile alle 50ms, solange Auto-Aufzeichnungen unter [Setup](#setup) > SD CARD
auf EIN steht:

```
time (s);set (V);voltage (V);limit (A);current (A);power (W);mode;charge (mAh);energy (Wh);source;event;info
```

Fehlende Messwerte bleiben als Zellen leer. `mode` ist CV, CC oder OFF,
bei nicht antwortendem Netzteil leer. `source` ist `measured` für
PD-mini-Messwerte und `model` für das Panelmodell. `event` nennt eine Lücke
(`CARD`) und in der letzten Zeile des Laufs, was ihn beendete: `OFF`,
`STOP` oder ein `ERROR` mit seiner Stelle
([Ereignisse](#ereignisse-in-einer-laufdatei)). `info` hält die Notiz zum
Lauf, das Datum und die Firmware in der ersten Zeile ([Logs](#logs)).

Prüfstandsläufe haben Vorrang bei der Aufzeichnung: ARM während eines
Netzteillaufs schließt dessen Datei. Ist der Ausgang beim nächsten SAFE
noch an, beginnt eine neue Netzteildatei. Ihre Ladung und Energie zählen
wie die Anzeige ab den Summen seit EIN weiter; die erste Zeile muss
daher nicht bei 0 beginnen. Netzteilberechnung und Aufzeichnung behalten
ihren eigenen 50ms-Takt, während die Control-Task auf die Verbindung
wartet. Ein nicht antwortender IOmcu reduziert daher weder Grafikpunkte
noch Aufzeichnungszeilen.

Das Modell berechnet eine 6Ω-Last hinter 0,05Ω Quellwiderstand. Alle 3s
kommt für 0,6s eine Lastspitze von 1,4A hinzu. Bei den Startwerten 6,00V
und 2,00A führt sie in CC. Diese Werte sind berechnet; kein Gerät am
Prüfstand wird dadurch versorgt.

Die Einstellungen PD mini, PD mini TX, PD mini RX und PD mini Baud bilden
den letzten Abschnitt der Optionsliste ([Die Zeilen des PD mini](#die-zeilen-des-pd-mini)). TX und RX
sind IOmcu-GPIOs: TX verbindet mit DM des Moduls, RX mit DP. `-` und `+`
überspringen den GPIO des anderen Signals und stoppen am Bereichsende.
Bei RX auf GPIO 47 endet TX bei GPIO 46. Das Tastenfeld lehnt den anderen
GPIO mit `Der andere PD-mini-Pin hat diesen GPIO: Wähle einen anderen` statt der Bereichsangabe ab.

Eine gespeicherte Zuordnung beider Signale zum selben GPIO wird unverändert
geladen. Das Panel schreibt die Page deaktiviert, lässt den PD mini aus
und zeigt in beiden Zeilen `TX und RX auf einem Pin: Wähle neu.`,
bis ein Wert geändert wird. Der Schalter PD mini deaktiviert das Modul.

Der IOmcu lehnt reservierte Pins, Ausgangspins, Sensorbus- und
Phasenabgriff-Pins sowie den anderen PD-mini-Pin ab. Der Alarm lautet
`PD-mini-Pins abgelehnt. Prüfe sie in den OPTIONEN von SUPPLY.` Beispielsweise ist
RX auf GPIO 17 bei Sensor-SDA auf GPIO 16 belegt, weil SCL dann GPIO 17
verwendet. Der Alarm endet, sobald eine Abfrage die gewünschte Zuordnung
bestätigt; beim Zurückstellen auf den weiterhin aktiven Pin sofort.

Nachdem das Modul einmal geantwortet hat, wartet eine Anschlussänderung
auf eine danach gesendete Zustandsabfrage, höchstens etwa 1,2s. Diese muss
Ausgang AUS bestätigen. Das Modul kann sich zwischen zwei Abfragen über
seine Taste oder AUTO OUT selbst einschalten; neue Pins könnten dann den
Weg zum Ausschalten unterbrechen. Bei EIN oder fehlgeschlagener Abfrage
wird die Änderung abgelehnt:
`Der IOmcu nahm die neuen Pins nicht an, der PD mini ist evtl. noch an. Trenne ihn.`
Sie wird erst nach einer weiteren Anschlussänderung erneut gesendet.
Auch dieser Alarm endet, wenn die gewünschte Zuordnung bestätigt ist.

PD mini Baud entspricht der UART-Baudrate des Moduls: 9600, 19200 (ab Werk),
38400, 57600, 115200, 230400 oder 460800 Baud, oder AUTO. AUTO ist die
Vorgabe und probiert alle 7 Raten, eine pro Sekunde. Die Kopfzeile zeigt
die aktive Rate nach ONLINE, etwa `ONLINE 38400`, bei AUTO und fester Wahl.

![GPIO 18 von RX für PD mini TX abgelehnt](img/de/supply-pdmini-why.png)

#### Die Zeilen des PD mini

Unter der Überschrift PD MINI stehen die Anschlüsse, vier Zeilen der
Optionsliste.

| Zeile | Werte | Vorgabe | Ein Druck |
| --- | --- | --- | --- |
| PD mini | EIN, AUS | AUS | `<` und `>` schalten um |
| PD mini TX | GPIO -1 bis 47 | -1 | `-` und `+` ändern schrittweise, der Wert öffnet das Tastenfeld |
| PD mini RX | GPIO -1 bis 47 | -1 | `-` und `+` ändern schrittweise, der Wert öffnet das Tastenfeld |
| PD mini Baud | 9600, 19200, 38400, 57600, 115200, 230400, 460800, AUTO | AUTO | `<` und `>` gehen durch die 8 Werte |

Eine Änderung gilt sofort; SPEICHERN fordert das Schreiben an, wie bei den
übrigen Zeilen. Die gespeicherten Schlüssel sind `pdm_en`, `pdm_tx`,
`pdm_rx` und `pdm_baud`. PD MINI ZURÜCKSETZEN startet das Modul neu und
schreibt keine der vier Zeilen; die Sperren unten gelten auch dafür, der
Grund steht in seiner Hilfezeile.

Anschlussänderungen schalten einen aktiven Ausgang aus. In folgenden
Zuständen sind die Zeilen deshalb gesperrt:

| Zustand | Ein Druck auf eine Zeile | Hilfezeile und Band |
| --- | --- | --- |
| Ausgang an oder eine Einschaltanforderung unterwegs, von jeder Seite, am PD mini oder am Modell | ändert nichts; die Liste schließt im nächsten Frame | `Ausgang ein: schalte ihn zuerst aus` |
| ein Programmierport hält das Netzteil | ändert nichts | `Ein Programmierport belegt das Netzteil` |
| Prüfstand ARMED | ändert nichts; auch `settings_set()` und eine Rücksetzung lassen die Zeilen unverändert | `Nur bei SAFE einstellbar` |

Ein offenes Pin-Tastenfeld schließt bei Eintritt eines dieser Zustände,
ohne die Eingabe zu übernehmen. Auch eine laufende Berührung wird
abgebrochen; Loslassen ändert nichts. Bei SAFE und Ausgang aus erreichen
Aktivierung, Pins und Baudrate die SUPPLY-Page wie unter
[Netzteil](#netzteil) beschrieben, nach Prüfung des AUS-Zustands am Modul.
Erreicht eine Änderung dennoch einen aktiven Ausgang, etwa VERWERFEN nach
abgelehntem Speichern in der SETUP-Warnung, schaltet sie ihn aus und meldet
`Die Anschlüsse des PD mini änderten sich, er ist aus. Schalte ihn auf SUPPLY wieder ein.`

![Die Zeilen des PD mini](img/de/supply-pdmini.png)

Auf dem [rbmod-Carrier](Carrier-de.md) sind PD mini TX auf 7 und RX auf 6
festgelegt. Jede Zeile zeichnet J6 neben ihren Namen, ihr eigener Pin
umrahmt. Sie haben keine Schritttasten und kein Tastenfeld und zeigen
`Auf Platine verlötet. Hier nicht änderbar.` Gespeicherte Pinwerte bleiben
für ein von Hand verdrahtetes Modul erhalten. PD mini und PD mini Baud
lassen sich unter denselben drei Zustandsbeschränkungen oben ändern.

![Die Zeilen des PD mini auf dem Carrier](img/de/supply-pdmini-rbmod.png)

Bei aktivem Netzteilmodell dient der Quelltext in der Kopfzeile als Taste:
`SIMULIERT: SCHALTE IN PD MINI EIN`. Tippe darauf, um die Optionsliste bei
der Überschrift PD MINI zu öffnen. Ein offenes Tastenfeld schließt dabei.
Eine offene Rückfrage zum aktiven Ausgang musst du zuerst beantworten; bei
eingeschaltetem Ausgang öffnet die Liste nicht.

## Receiver

![Receiver](img/de/analyser.png)

### Durchleitung auf die PWM-Ausgänge

![ROHDATEN mit der Durchleitung LIVE](img/de/analyser-pass-rbmod.png)

![Die Durchleitung bei ARMED abgelehnt](img/de/analyser-pass-armed-rbmod.png)

Der rechte Platz der Fußleiste ist der Schalter DURCHLEITUNG, 328 x 48px, in
12 x 24. Wie AUSGANG EIN und AUS sagt er, was ein Druck tut: `DURCHLEITUNG
EIN` in Grün, grau, solange ein EIN abgelehnt würde, und `DURCHLEITUNG AUS` in
Rot, solange die Durchleitung ein ist. Er ist ein Tipp,
kein Halten: er schaltet keine Spannung und keine Versorgung (das tut das Feld der Servoversorgung), und ein Ausgang
pulst erst nach dem ARM der Oberflächen-Rolle, das dieser Bildschirm trägt
(unten). EIN wirkt beim Loslassen auf dem
Schalter, bei SAFE, mit einem IOmcu ab Link 4.55 und dem Bus S.BUS, SUMD, CRSF oder
PPM (PPM mit einem IOmcu ab Link 4.58, CRSF mit einem ab 4.60; bei AUTO der gefundene Bus); sonst nennt die Zeile unter dem Zustand
den Grund (`PRÜFSTAND ARMED: ERST SAFE`, `ERST UNTER ZUORDNEN WÄHLEN`, `AUSGÄNGE UNGELESEN: PRÜFE CAN`, `PINBELEGUNG DEFEKT: OUTPUTS`, `AB 4.55: AKTUALISIERE DEN IOMCU`, `PPM AB 4.58: AKTUALISIERE IOMCU`, `CRSF AB 4.60: AKTUALISIERE IHN`, `AUTO FAND NICHTS: WÄHLE BUS`, `KEIN IOMCU: PRÜFE DAS CAN-KABEL`; `NICHT ÜBERNOMMEN: NEU TIPPEN` nach einem EIN, das beim Lösen des Failsafe noch wartete), und der Tipp antwortet mit
`Durchleitung nur mit S.BUS, SUMD, CRSF, PPM: Wähle eines.`,
`Dieser IOmcu leitet PPM nicht: Aktualisiere ihn (4.58).`,
`Dieser IOmcu leitet CRSF nicht: Aktualisiere ihn (4.60).` oder
`AUTO fand keinen Bus: Empfänger einschalten oder Bus wählen.` AUS wirkt beim Drücken und wird nie
abgelehnt. Bei ausgeschalteter Durchleitung nennt der mittlere Platz den
Zustand (AUS, WARTEN, LIVE, HALTEN, FAILSAFE, SILENT) in 12 x 24 und darunter
den Grund in 10 x 20.

![ROHDATEN mit ARMED von RECEIVER aus](img/de/analyser-pass-disarm-rbmod.png)

Solange die Durchleitung freigegeben ist, ziehen der Zustand und sein Grund
unter den Namen RECEIVER im linken Platz um (das Zustandswort und der Grund,
höchstens 31 Zeichen), und der mittlere Platz, 328 x 48px, trägt wie auf jeder Seite 2s HALTEN: ARM: ein
Halten von 2s in den Farben jedes ARM (grün, das zu rot übergeht), `ARMING`
in Bernstein, solange der Prüfstand nicht geantwortet hat (höchstens 3s; danach geht ein DISARM, und das Band sagt `Keine Antwort auf ARM in 3s, der Prüfstand bleibt SAFE. Halte ARM neu.`; ein später eintreffendes ARM wird mit einem weiteren zurückgenommen), und
`DISARM` in Rot, sobald der Prüfstand ARMED ist; es wirkt beim Drücken und schaltet PROG 5V und den Ausgang des PD mini mit aus. ARM
setzt die Oberflächen-Rolle über den Arming-Dienst des Panels, mit dem
Pulsbereich des SERVO-Profils als den Grenzen, über die der Empfänger
skaliert wird, so dass ARMED, das Band, STOP und jeder Stopp-Weg wie bei jedem
ARM wirken. Es nimmt einen Druck nur bei SAFE und solange kein SERVO-Lauf die
Rolle hält (`Ein SERVO-Lauf hält die Ausgänge. Beende ihn zuerst.`). Ein Halten
endet, wenn der Finger den Platz verlässt, der Prüfstand auf ARMED schaltet oder die
Durchleitung ausgeht. Ein Halten gehört dem Kontakt, der es begonnen hat: seine
Bewegungen und sein Abheben erreichen es, was sonst offen oder gehalten ist,
und ein zweiter Finger anderswo lässt es weiterlaufen, wie beim ARM-Halten von
SERVO. AUS und DISARM wirken mit dem Druck, was auch darüber offen ist: die Liste von RECEIVER und die Hilfeblase oder die Anleitung des RX>PWM-Chips, die mit dem Druck schließen. Jedes Ende eines ARM beendet auch ein Halten, das noch nichts angefordert hat, so dass auf ein AUS kein ARM folgt. Die Steuerung wendet ein ARM der Durchleitung nur an, solange die Durchleitung an ist, und lehnt es sonst mit `Kein ARM: Die Durchleitung ist aus. Schalte DURCHLEITUNG EIN.` ab. Jedes Ende eines ARM (AUS, Verlassen, ein verlorener Touch, die 3s
Wartezeit, ein verlorener Link, die Durchleitung, die aus irgendeinem Grund
ausgeht) nimmt ein ARM zurück, das das Panel noch nicht abgeholt hat, und
sendet ein DISARM; der Teil verfolgt das ARM weiter, welcher Bildschirm auch
gezeigt wird, bis der Prüfstand SAFE gesehen wird, so dass ein spät
eintreffendes ARM zurückgenommen wird. Mit den Standard-Ausgängen als
SERVO-Ziel schreibt ARM die Bildrate und die Grenzen des Profils in der
Reihenfolge, die der IOmcu annimmt (zuerst die niedrigere Rate, wenn die Pulse
länger werden, zuerst die Grenzen, wenn die Rate steigt). ARM gilt für die Standard-Ausgänge, welches Ziel
SERVO auch hat: sein Pulsbereich und seine Geschwindigkeit gehen an die
Oberflächen der Bank, und ein Programmierport als SERVO-Ziel bekommt nichts.
Bevor der Prüfstand auf ARMED schaltet, bekommt jede Oberfläche der Bank unter diesem
Bereich den Befehl auf ihre Mitte, so dass eine Oberfläche, die die Zuordnung
auslässt, keinen Befehl aus der Zeit vor einem Neustart des Panels wieder
aufnimmt; ein Kanal, den der Empfänger speist, nimmt davon nichts. Ein Schritt der Vorbereitung, der abgelehnt oder nicht beantwortet wird (kein Link, die Bildrate, der Pulsbereich, das Zentrieren), oder ein Stopp dazwischen schaltet nichts auf ARMED und lehnt das ARM unter seinem Stempel ab, mit dem Grund im Band (`Kein ARM: Der IOmcu antwortet nicht. Prüfe Versorgung und CAN-Kabel.`, `Kein ARM: Ein Pin teilt den Takt mit anderer Pulsrate. Senke PULSRATE oder gleiche sie an.`, `Kein ARM: Der IOmcu nahm PULS MIN und MAX nicht an. Ändere sie in OPTIONEN.`, `Kein ARM: Der IOmcu zentrierte die Ausgänge nicht. Halte ARM noch einmal.`); der Bildschirm liest die Ablehnung und beendet das Eigentum. Die ARM-Nebenwirkungen des SERVO-Bildschirms (die Absicherung des
Profils, die Ruhe nach einer Profiländerung) wirken nicht auf ein ARM von
RECEIVER. ARM wartet, bis ein Lesen von RX_PASS zeigt, dass jeder MAP-Eintrag auf dem IOmcu der ist, den das Panel will (EIN wartet vor dem Freigeben auf dasselbe); weicht einer ab, etwa weil der IOmcu einen Map-Frame wegen eines ungültigen Eintrags ganz abgelehnt hat, wird ein Druck auf ARM abgelehnt und der erste abweichende Ausgang genannt (`Kein ARM: Der IOmcu hat einen anderen Kanal für GPIO 7. Schalte DURCHLEITUNG AUS und EIN.`); die Steuerung prüft dasselbe dort, wo das ARM angewendet wird. Eine Änderung in OUTPUTS und eine vom IOmcu gemeldete Belegung (ein Ersatzboard, eine Wiederherstellung), die einen Ausgang ohne PWM eines Servos zurücklässt, nimmt seinen Eintrag aus der Zuordnung, speichert das und sagt es im Band (`OUT03 ist kein Servo-PWM mehr und nicht mehr zugeordnet. Ordne ihn bei Bedarf neu zu.`). Die Arming-Logik hält fest, wer den geltenden Arm verlangt hat (MOTOR, SERVO, RECEIVER); RECEIVER liest DISARM, ARMED und das Ende des eigenen Arms nur an einem Arm, den es besitzt, und ein DISARM von RECEIVER beendet keinen Arm, den ein anderer Bildschirm verlangt hat. Jedes eigene Ende von RECEIVER (OFF, Verlassen, ein verlorener Touch, die 3s Wartezeit, ein Stopp) hebt eine Zahl über jedes bis dahin gesendete ARM. Die Zahl wächst nur und ist kein Eintrag einer Warteschlange. Ein ARM auf oder unter ihr wird überall abgelehnt, wo es wartet, und ein geltender Arm auf oder unter ihr wird disarmed und hält den Heartbeat sofort zurück, wie jedes DISARM, sodass ein blockierender Austausch die Ausgänge nicht weiter treibt. Ein Arm, der vor dem Eintreffen abgebrochen wird, lehnt seinen Stempel ab, was das Eigentum beendet. Ein DISARM von RECEIVER gibt die Standard-Ausgänge allein durch das Disarm frei: es fordert keine Freigabe des SERVO-Ziels an, so dass ein dort gewählter Programmierport kein Schreiben von Mitte, Bereich oder Rate bekommt. Ein ARM-Befehl behält seinen Stempel über die 3s Wartezeit hinaus, bis
der Prüfstand ihn annimmt oder ablehnt; eine späte Ablehnung beendet daher das
Eigentum.
AUS und DISARM wirken beim Drücken auch bei geöffneter Liste oder gehaltenem
anderem Bedienelement; EIN und ARM nicht. Verlässt man RECEIVER, während ein von dort gesendetes
ARM steht, beantwortet oder nicht, geht ein DISARM; das Eigentum an einem ARM
endet nur mit der Ablehnung des Prüfstands, einem hier gedrückten DISARM oder
wenn der Prüfstand ARMED und dann SAFE gesehen wird. Ein ARM von einem anderen
Bildschirm bleibt. Die
Durchleitung bleibt beim Verlassen freigegeben. Bei ARMED sind ENABLE und die
Zuordnung gesperrt, nach dem eigenen Arming-Zustand des Panels (ein bei ARMED verlorener Link lässt sie wieder frei, sobald das Panel SAFE ist); AUS wirkt und gibt die zugeordneten Ausgänge in Ruhe an
den Prüfstand zurück.

ROHDATEN listet jeden zugeordneten Ausgang rechts der Rohbytes, 8 Zeilen je
Spalte im Abstand von 24px: `J2-2 <- CH1 1512us`, bei einem umgekehrten mit
`REV` dahinter. Die Breite ist der Puls, den der IOmcu am Ausgang treibt. Eine
Zeile ohne Puls steht in der blassen Farbe und zeigt den Zustand (`AUS`,
`WARTEN`, `HALTEN`, `FAILSAFE`, `SILENT`), `SAFE` bei LIVE mit dem Prüfstand auf
SAFE oder `--` ([Empfänger auf PWM-Ausgängen](Receivers-de.md#empfänger-auf-pwm-ausgängen)). Die
Liste nimmt keinen Tipp; die Zuordnung wird auf dem Reiter ZUORDNEN bearbeitet.

![Der Reiter ZUORDNEN am Board RP2350-CAN](img/de/analyser-map.png)

ZUORDNEN zeigt jeden Servo-PWM-Ausgang der ersten 8 Bankkanäle als Feld von
348 x 48px, 2 je Zeile und in der Reihenfolge der Bankkanäle, auf jedem Board:
`GPIO 0 <- CH1`, auf dem rbmod-Carrier `J2-1 <- CH1` ([Portnamen](#portnamen)), bei einem umgekehrten mit `REV` dahinter, `GPIO 13 <- KEINER`
bei einem Ausgang, den der Prüfstand treibt. Die Felder kommen aus der Belegung,
die das Panel vom IOmcu gelesen hat, gleich welche Ansicht OUTPUTS hat. Ein Tipp
auf ein Feld öffnet die Liste `GPIO 1 VOM EMPFÄNGER`, dieselbe, die das Raster
von [OUTPUTS](#outputs) an einer Zelle öffnet: K 1 bis K 16, UMKEHREN und
ENTFERNEN. Eine Zeile schreibt die Zuordnung und schließt die Liste; ein Druck
daneben schließt sie. Die Liste steht in der Karte über den Versorgungen und
verdeckt weder deren AUS noch das AUS der Durchleitung und DISARM, die auch bei
offener Liste beim Drücken wirken. Die Felder, die sie erreicht, werden nicht
gezeichnet. Sie schließt, wenn RECEIVER verlassen wird
und wenn ihr Ausgang anders belegt wird.

| Zustand | ZUORDNEN zeigt |
| --- | --- |
| der Prüfstand ARMED | `ARMED: ZUM ÄNDERN ERST DISARM` in Bernsteinfarbe unter den Feldern; die Liste öffnet mit gedimmten Zeilen |
| vom Druck auf ARM, bis dieses ARM abgelehnt oder verworfen oder der Prüfstand wieder SAFE ist, ohne Antwort höchstens 6,5s nach dem Halten | `ARMING: ZUM ÄNDERN ERST DISARM` in Bernsteinfarbe; eine offene Liste schließt, ein Tipp auf ein Feld ändert nichts und nennt denselben Grund |
| kein Ausgang als SERVO PWM belegt | `Kein Ausgang steht auf SERVO PWM: Tippe auf OUTPUTS ÖFFNEN.` und die Taste `OUTPUTS ÖFFNEN`, 240 x 48px: ein Tipp öffnet OUTPUTS auf SERVO PWM, und das Home-Feld dort führt zurück zu RECEIVER |
| gelesene Pages, die keine Belegung beschreiben | `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU` und `OUTPUTS ÖFFNEN` |
| keine Belegung gelesen | `Ausgänge noch nicht ausgelesen: Prüfe die Verbindung zum IOmcu.` |

![Acht Ausgänge zugeordnet, der Prüfstand ARMED](img/de/analyser-map-full.png)

![Kein Ausgang auf SERVO PWM](img/de/analyser-map-none.png)

![Keine Belegung vom IOmcu gelesen](img/de/analyser-map-unread.png)

![Die Liste von GPIO 1 offen](img/de/analyser-map-list.png)

RECEIVER zeigt sechzehn Kanäle in zwei Spalten mit je acht 38px hohen
Spuren. Jede enthält Kanalname in 10 x 20, Verlauf, einen 56px breiten
Balken für den aktuellen Wert und Mikrosekunden in 8 x 16; bei S.BUS steht der Rohwert des Empfängers gedimmt in 8 x 16 unter den Mikrosekunden ([Skala](Receivers-de.md#skala)). Der Verlauf
fasst 200 Werte, einen pro Pixel: etwa 2,8s bei 71 Frames pro Sekunde,
also einem S.BUS-Frame alle 14ms. CH17 und CH18 sind die digitalen Kanäle von S.BUS. Ein Bus mit weniger als 16 Kanälen im Frame lässt die Spuren dahinter leer (`---`, keine Spur, kein Balken).
Ein Glitch erscheint als Spitze einer Spur. Ein Signalausfall setzt einen
Lückenwert in jede Spur: eine 1px breite Linie über die 24px hohe Mulde
der Spur, in allen sechzehn beim selben Wert, mit unterbrochener Spur auf
beiden Seiten.

RATE ist die Zahl der Frames eines Fensters von mindestens 1000ms geteilt
durch die Länge des Fensters, gerundet auf 1Hz; die Enden des Fensters sind die
Zeiten, zu denen das Panel den Frame-Zähler vom IOmcu las, RATE hängt also nicht
vom Durchlauf des Bildschirms ab. Das Fenster beginnt beim
ersten Frame und beim ersten Frame nach einer Stille; RATE zeigt `---`,
bis ein Fenster geschlossen ist. Bei KEIN SIGNAL bleiben Spuren, Balken
und Werte des letzten Frames in der blassen Farbe (`UI_C_TEXT_FAINT`)
stehen.

Das 260px breite Zustandsfeld rechts zeigt den Zustand in 20 x 36 und
bis zu drei Erklärungszeilen in 12 x 24. BUS, RATE, FRAMES, RESYNC,
BAD TAIL (BAD CRC bei einem Bus, dessen Frames mit einem CRC enden, BAD SLOT bei PPM) und LEITUNG stehen in 26px hohen Zeilen. Die 36px hohen Leuchten für
CH17 und CH18 stehen nebeneinander, zeigen gesetzte Digitalkanäle, sind
nicht antippbar und erscheinen nur bei S.BUS. KANÄLE,
ROHDATEN und ZUORDNEN sind 98 x 48px große Registerkarten im Abstand von 4px. ROHDATEN zeigt die
Bytes des letzten Frames, acht pro Zeile, bis zu 72 Bytes (bei PPM den Sync-Slot, die Mark mit ihrer Polarität und einen Eintrag `CHnn 1500us` je Slot, 8 je Spalte, 4 bis 16 Kanäle), sowie die Decoderzähler und die Leitungszähler (PARITY, FRAMING, LOST, DROPPED, BYTES, BURSTS; [ROHDATEN](Receivers-de.md#rohdaten)) in 8 x 16 und die Liste der Ausgänge, die der Empfänger steuert (unten). Die Felder enden bei Körper-y 436 auf der Fußleiste; sie nennt den Bildschirm und enthält den Zustand der Durchleitung oder ARM / DISARM und den Schalter DURCHLEITUNG, kein OPTIONEN ([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)).

Rechts der Reiter stehen zwei Auswahlfelder, 48px hoch: der Bus (eine Liste mit AUTO, S.BUS, SUMD, CRSF, EX125, EX250 und PPM) und der Programmierport,
benannt wie auf der Seite SERVO, `J1-2 PROG-PORT` (`GPIO 14 PROG-PORT 2` auf einem
Modul, `PROG-PORT 2`, solange dessen Pin nicht bekannt ist). Das Port-Feld öffnet eine
Liste der vier Ports; eine Zeile wählt den Port, ein Tipp daneben schließt die
Liste. Unter den Spuren stehen auf jedem Reiter die Versorgungen, 48px
hoch: am rbmod-Träger das Feld PROG 5V für den Empfänger an J1 und rechts davon
das Feld der Servoversorgung für die Servos an J2, je 356px; auf einem Board
ohne PROG 5V das Feld der Servoversorgung allein, 724px breit. Jedes hat zwei
Zeilen in 8 x 16 und einen Knopf von 136 x 48px: EIN ist ein 2s-Halten, AUS wirkt
beim Drücken jedes Fingers, auch neben einer offenen Liste. Das AUS der
Servoversorgung steht ganz über der S.BUS-Liste; ihr EIN wird nicht gezeichnet,
solange diese Liste bis dorthin reicht. Das Feld der
Servoversorgung zeigt bei ausgeschaltetem Ausgang des PD mini `SOLL 6.00V
GRENZE 2.00A` und `6.00V EIN`, bei eingeschaltetem die gemessenen `6.01V  0.420A
2.52W` und `6.00V AUS`, und ohne PD mini keinen Knopf. DISARM schaltet beide Versorgungen aus, egal welche
Seite sie eingeschaltet hat; beim Verlassen von RECEIVER
geht aus, was RECEIVER eingeschaltet hat
([Die Servoversorgung](Receivers-de.md#die-servoversorgung)). Die
Seite fordert die Leitung beim IOmcu an, wenn sie nach oben kommt, und gibt sie
zurück, wenn sie geht ([Empfängerbusse](Receivers-de.md)).

![Receiver am rbmod-Träger](img/de/analyser-rbmod.png)

![Die Servoversorgung allein, auf einem Board ohne PROG 5V](img/de/analyser-sup-off-safe-ch.png)

![Kein PD mini eingerichtet](img/de/analyser-sup-none-safe-ch-rbmod.png)

![Die Portliste](img/de/analyser-rbmod-ports.png)

Solange der gezeigte Bus S.BUS ist, hat die Busliste rechts neben den Bussen eine zweite Spalte von 170px mit den Zeilen FUTABA, FRSKY und RADIOLINK; ein Tipp auf eine Zeile setzt die S.BUS-Skala (`sbus_in_scale`) und schließt die Liste ([Skala](Receivers-de.md#skala)). Die Spuren, die die Liste bedeckt, werden nicht gezeichnet. Die Zeile BUS der Zustandskarte lautet `S.BUS RADIOLINK`; ihr Wertfeld ist 202px breit.

![Die Busliste von S.BUS mit der Skala](img/de/analyser-sbus-scale.png)

![Receiver mit SUMD](img/de/analyser-sumd.png)

Bei CRSF steht an der Stelle von CH17 und CH18 der Linkbericht des
Empfängers: RSSI in dBm, LQ (Linkqualität) in % und SNR in dB, `---`, solange
keiner frisch ist.

![Receiver mit CRSF](img/de/analyser-crsf.png)

Mit einem IOmcu vor Link 4.59 können bei SUMD und CRSF Frames verloren gehen. Die
Zeile unter LIVE lautet dann `Frames fehlen. IOmcu aktualisieren.` bis 3000ms
nach dem letzten verworfenen Record ([Raten](Receivers-de.md#raten)).

![Receiver mit CRSF und einem IOmcu, der Frames verwirft](img/de/analyser-crsf-old.png)

![Receiver mit EX Bus bei 250000 Baud](img/de/analyser-exbus.png)

Bei PPM (Pulse-Position Modulation) steht an der Stelle von CH17 und CH18 der
Zähler FRAMES VERLOREN, die Frames, die ein verlorener oder verworfener Record
von Flanken zerschnitten hat, `---`, solange die Leitung nicht hört. Die
Zustandszeile unter LIVE lautet `PPM kennt kein Failsafe-Flag.` PPM wird einem
IOmcu ab Link 4.57 angeboten. Bei einem älteren steht die PPM-Zeile der
Busliste abgesetzt in einer gedämpften Farbe, und ein Tipp darauf wählt nichts;
der Hinweis lautet `PPM braucht einen IOmcu ab Link 4.57. Den IOmcu updaten.`
([PPM](Receivers-de.md#ppm)). ROHDATEN bei PPM listet die Breiten des neuesten
Frames in us, nicht seine Bytes ([ROHDATEN](Receivers-de.md#rohdaten)).

![Receiver mit PPM](img/de/analyser-ppm.png)

![ROHDATEN bei PPM, 16 Kanäle](img/de/analyser-raw-ppm16.png)

![Die Busliste bei einem IOmcu vor Link 4.57](img/de/analyser-ppm-list.png)

![Receiver mit AUTO beim Prüfen von EX250](img/de/analyser-auto.png)

![Receiver mit AUTO auf dem gefundenen Bus](img/de/analyser-auto-found.png)

Solange die Leitung nicht hört, zeigt das Zustandsfeld KEIN SIGNAL, und seine
Zeile nennt den Grund: der IOmcu antwortet nicht, er hat keine Empfänger-Page,
die Leitung wird geöffnet, eine andere Page hält die Ports oder der Heartbeat
fehlt (Tippen für einen neuen Versuch), der Port hat keinen Pin, oder die
Leitung ist nach einem Stopp geparkt (Tippen zum erneuten Hören). Ein Tipp auf
das Zustandsfeld fragt die Leitung nach einem Stopp, einer Ablehnung oder einem
nicht zurückgegebenen Pin erneut an. LEITUNG zeigt `---`, bis die Leitung hört.

![Die Leitung nach einem Stopp geparkt](img/de/analyser-rbmod-stopped.png)

![Die Leitung für einen von einer anderen Page gehaltenen Port abgelehnt](img/de/analyser-rbmod-held.png)

Das Zustandsfeld zeigt KEIN SIGNAL, FAILSAFE, FRAME LOST oder LIVE mit
einer Erklärungszeile:

![Ein Empfänger im Failsafe](img/de/analyser-failsafe.png)

In FAILSAFE sendet der Empfänger formal gültige, selbst erzeugte Werte;
alle Spuren erscheinen rot. Behandle FAILSAFE als Stopp. Die sechzehn
Kanäle sind dann keine gültigen Steuereingaben.
[Empfängerbusse](Receivers-de.md) beschreibt die Zustände.

## Logs

![Der Dateibrowser](img/de/logs.png)

Öffne eine Datei auf der Karte. Eine Laufdatei des Prüfstands öffnet die
Grafik mit den Spalten ihrer Art; jede andere CSV öffnet zuerst die
Importansicht:

![Ein MOTOR-Lauf, wie er öffnet: throttle, rpm, current und voltage](img/de/logs-plot.png)
![Ein SERVO-Lauf, wie er öffnet: pulse, angle, current und voltage](img/de/logs-servo-plot.png)
![MEHR auf einem SERVO-Lauf: X-ACHSE: ZEIT, X-ACHSE: PULS und SPALTEN](img/de/logs-servo-more.png)
![Ein SERVO-Lauf über seinem Puls: steigend 3px, fallend 2px und gedämpft](img/de/logs-servo-pulse.png)
![Ein LIMIT RUN in der Grafik: current und angle über dem Puls](img/de/logs-limit-graph.png)
![Die Suche eines RUDER AUTO in der Grafik](img/de/logs-ruddr-search.png)
![Die Schritte eines RUDER AUTO in der Grafik](img/de/logs-ruddr-steps.png)
![Ein AUTOMATISCHER TEST über seiner Zeit: seine Schritte und seine Phasen, das Halten eingeschlossen](img/de/logs-atest-graph.png)
![Ein SUPPLY-Lauf über seiner Zeit: die Streifen CC und MODELL, eine Lücke von 2s mit CARD danach, der STOP, der ihn beendete](img/de/logs-supply-graph.png)
![Ein SERVO-Lauf aus INA3221-Fenstern über seiner Zeit](img/de/logs-windows-graph.png)
![Vier LIMIT RUNs eines Servos im Vergleich: trocken, gefettet, belastet und an einem anderen Messgerät](img/de/logs-compare-limit.png)
![MEHR > VERGLEICH: das Feld mit 4 Zeilen, die Dateiliste von Zeile 3 offen](img/de/logs-compare-pick.png)
![TABELLE eines LIMIT RUN: die Bedingungen und die Kennzahlen](img/de/logs-compare-table-limit.png)
![TABELLE eines AUTOMATISCHEN TESTS: eine Überschrift und die Kennzahlen je Schritt](img/de/logs-compare-table-atest.png)
![TABELLE eines SERVO-Laufs: die Kennzahlen des Sweeps über dem gemeinsamen Bereich](img/de/logs-compare-table-servo.png)
![TABELLE eines SERVO-Laufs von 4.200 Zeilen: seine Kennzahlen aus den Zeilen 1-4096](img/de/logs-table-cut.png)
![Ein LIMIT RUN von 2.100 Zeilen nach Zeilennummer: keine XY-Grafik über 2.048 Zeilen](img/de/logs-limit-cut.png)
![MEHR auf der Grafik: SPALTEN](img/de/logs-plot-more.png)
![Die Importansicht, über MEHR > SPALTEN erreicht](img/de/logs-import.png)

Das Home-Feld führt wie ZURÜCK eine Ebene zurück: von der Grafik dorthin,
woher sie kam (nach ÖFFNEN zur Dateiliste, nach GRAFIK zur Importansicht,
nach GRAFIK einer Ergebniskarte zu dieser Karte),
vom Import zur Dateiliste und von dort ins Menü. Über der Liste von MEHR
schließt es die Liste, über der Dateiliste des Vergleichs diese Liste,
über dem Feld VERGLEICH das Feld. In der LÖSCHEN-Rückfrage wirkt es als
ABBRECHEN.

Die Kachel LOGS öffnet eine gemeinsame Leiste für LOGS und FILES: zwei
499 x 40px große Registerkarten über die Inhaltsbreite, von y 5 bis 45.
Diese Seitentitel bleiben in jeder Sprache gleich. Tippe auf eine
Registerkarte, um die Seite zu öffnen. Auf oberster Ebene führt jedes
Home-Feld ins Menü, unabhängig vom Zugangsweg.

Die Leiste erscheint nur in der LOGS-Dateiliste und den FILES-Fenstern.
Import, Grafik, Dialoge, Tastaturen, Textbetrachter und Editor blenden
sie aus und nehmen keine Registerwechsel an. Ihr Home-Feld führt zuerst
eine Ebene zurück.

Die Dateiliste hat vier Bereiche. Oben öffnet die gemeinsame Leiste
[Files](#files). Die Kopfzeile von y 52 bis 100 enthält STAMM, USER,
BENCH und MODELLE (je 81 x 40px), Ordner- und Kartenname sowie VORIGE und
NÄCHSTE (140 x 48px) bei mehreren Seiten. Im Ordner eines Modells steht HOCH
(72 x 48px) vor dem Ordnernamen.

Die 1008px breite Liste zeigt fünf 44px hohe Zeilen bei 48px Abstand.
Jede reagiert über die vollen 48px. Name, Änderungsdatum und rechtsbündige
Größe stehen in 10 x 20. Namen verwenden bis zu 60 Zeichen; ein längerer
zeigt seinen Anfang, `..` und sein Ende. Ein Lauf behält, was auch folgt, sein
Präfix und seine Nummer: `MOTOR042_kv1200.CSV` ist in 14 Zeichen
`MOTOR042..CSV`. Bei jedem anderen Namen ist das Ende mindestens die halbe
Länge, und zwar ab der letzten Zahl des Namens, wo dem Anfang dann 3 Zeichen
bleiben; eine Zahl näher am Anfang bleibt bei diesem. So bleiben die Dateien einer Reihe unterscheidbar. DATEIEN, die Chips des Vergleichs, sein
Feld und seine Liste, die Kopfzeile von TABELLE und die Zeilen des
KST-Programmierers kürzen einen Dateinamen genauso: `limit run_000.csv` ist
in 12 Zeichen `lim..000.csv`. Die 160px breite Datumsspalte zeigt die auf der Karte
gespeicherte Änderungszeit wie INFO in [Files](#files), in der `Zeitzone`
unter SETUP > PANEL: `2026-12-21 09:41`. Ohne Zeitstempel oder bei 1980,
dem Datum einer ungestellten Uhr, bleibt sie leer
([PANEL: Zeitzone und Uhr](#panel-zeitzone-und-uhr)). Die Größe belegt
100px am Zeilenende. Dateityp und Laufdauer erscheinen nicht.

Die Tastenzeile von y 388 bis 436 endet auf der Fußleiste des
Bildschirms. Links stehen AKTUALISIEREN (140 x 48px) und WI-FI
(100 x 48px), rechts LÖSCHEN und ÖFFNEN (140 x 48px). WI-FI öffnet
[WLAN](#wlan) aus jedem Listenzustand; dessen Home-Feld führt hierher
zurück. In der LÖSCHEN-Rückfrage und in Dateiansichten fehlt WI-FI.
Dateimeldungen nutzen zwischen WI-FI und LÖSCHEN bis zu zwei Zeilen mit
37 Zeichen.

Unter der Dateiliste steht die Fußleiste `[LOGS] [ ] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)).
LOGS hat keine Halte-Taste in der Mitte. OPTIONEN öffnet die Liste
SD CARD von [Setup](#setup) mit den Aufzeichnungsschaltern und Ordnern;
deren Home-Feld führt hierher zurück. Importansicht, Grafik, Bericht und
LÖSCHEN-Rückfrage nutzen den ganzen Körper und zeigen keine Fußleiste.

Die Importansicht zeigt ERKANNT (400px) neben der Spaltenliste (600px,
7 Zeilen bei 48px Abstand), darunter vier Tasten von 246 x 52px.
Die Grafik ist 992 x 316px groß, mit vier Datenreihen-Chips von 240 x 44px
darüber. Darunter stehen die Zeitmarken mit der Cursorzeile rechtsbündig,
dann ZURÜCK (140 x 52px), `<`, `>`, `-`, `+`, ALLES und A|B (96 x 52px,
8px Abstand) und rechts MEHR (140 x 52px). MEHR öffnet
darüber eine Auswahlliste von 300px Breite, 8px über der Fußleiste, mit
Zeilen von 56px, die nach oben wachsen. SPALTEN bleibt MEHR am nächsten
und öffnet die Spaltenliste der Importansicht. Auf einem SERVO-Lauf
stehen X-ACHSE: ZEIT und X-ACHSE: PULS über SPALTEN, die gültige Achse
hervorgehoben. Auf einer Grafik steht VERGLEICH (das Feld aus
[Bis zu 4 Dateien vergleichen](#bis-zu-4-dateien-vergleichen)) ganz oben.
Die Liste ist mit SPALTEN allein 64px hoch, auf einer Grafik 120px und
auf der Grafik eines SERVO-Laufs mit X-ACHSE 232px; während ein Vergleich
zu sehen ist, fallen die Zeilen X-ACHSE weg.
Ein Druck neben die Liste schließt sie und löst nichts aus. Die LÖSCHEN-Rückfrage ist 700 x 280px
groß, mit ABBRECHEN und LÖSCHEN von je 300 x 56px.

Beschriftungen, Zeilen, Tasten und Importwarnungen verwenden 10 x 20.
Leere-Listen-Texte, Rückfragen, Erklärungsfelder und Dateimeldungen
verwenden 12 x 24. Zeitmarken und Wertebereiche der Spalten und Chips
stehen in 8 x 16.

ÖFFNEN ordnet eine Datei der Art von Lauf zu, die sie enthält: zuerst
nach den Spaltennamen ihrer Kopfzeile, dann nach ihrem Namen
(`shared/logfile/log_preset.c`). Ein Name mit Zusatz
(`MOTOR042_kv1200.CSV`), ein Name in Kleinbuchstaben und die Dateien ab
Firmware 0.21.0 werden ebenso erkannt. Eine erkannte Datei öffnet die
Grafik mit den Spalten ihrer Art, jede, soweit die Datei sie als Zahlen
enthält. Fehlt einer Zeitart (AUTOMATISCHER TEST, SUPPLY, MOTOR, SERVO) eine,
nimmt sie die erste Zahlenspalte, deren Name auf ein Leerzeichen und
diesen Namen endet: ein Lauf mit leeren Zellen in `current` und
`voltage` zeichnet `ch1 current` und `ch1 voltage` von INA3221-Kanal 1.
Jede andere fehlende Spalte entfällt, und keine andere rückt nach:

| Art | Kopfzeile enthält | Name | Gezeichnete Spalten |
| --- | --- | --- | --- |
| LIMIT RUN | `search`, `side`, `pulse`, `state` | `LIMITnnn` | `pulse`, `current`, `angle` |
| RUDER AUTO | `step`, `side`, `write`, `within` | `RUDDRnnn` | `pulse`, `current`, `measured` |
| AUTOMATISCHER TEST | `test`, `phase`, `command` | `ATESTnnn` | `command`, `current`, `voltage`, `angle` |
| SUPPLY-Lauf | `set`, `limit`, `mode` | `SUPPLnnn` | `set`, `voltage`, `limit`, `current` |
| MOTOR-Lauf | `rpm` und `throttle` | `MOTORnnn`, `ESCnnn` | `throttle`, `rpm`, `current`, `voltage` |
| SERVO-Lauf | `pulse`, `angle`, `source` | `SERVOnnn`, `BENCHnnn` | `pulse`, `angle`, `current`, `voltage` |
| Log von SERVO MODUL | `window`, `s1 source`, `s1 out` | `RSRVnnn` | `s1 current`, `s2 current`, `s3 current`, `s4 current` |

Eine LIMIT-RUN- und eine RUDDER-AUTO-Datei öffnen in der Grafik: ihre
Zeilen über dem Puls (bei RUDER AUTO auf SCHRITTE über dem Schritt), nicht
über der Zeilennummer. Die Grafik zeigt die ganze Datei mit bis zu 2.048
Zeilen; eine längere Datei und eine ohne Pulsspalte (RUDER AUTO der
Firmware 0.23.17) zeichnet LOGS wie eine Datei keiner Art nach
Zeilennummer. Die Zeile der Übersicht einer längeren Datei sagt es rechts:
`KEINE XY-GRAFIK: 2100 ZEILEN, HÖCHSTENS 2048`.
Eine Prüfstandsdatei der Firmware 0.21.0 nennt weder `throttle` noch `pulse`:
`ESCnnn.CSV` öffnet als MOTOR-Lauf, `BENCHnnn.CSV` und `SERVOnnn.CSV` als
SERVO-Lauf, und dieselbe Kopfzeile unter jedem anderen Namen als
MOTOR-Lauf. Eine Datei keiner Art, eine Datei mit dem Namen eines Laufs
ohne eine Spalte ihrer Art und eine Datei, die der Leser ablehnt, öffnen
die Importansicht.

Die Grafik (`shared/ui/logs/log_graph*.c`, `shared/logfile/log_marks.c`)
behält die Maße der Kurvenansicht: die Kopfzeile nennt Datei, Zeilen und
Art (`LIMIT006.CSV   116 ZEILEN   LIMIT RUN`); ein Chip von 240 x 44px je
Reihe; die Grafik 992 x 316px; darunter die x-Beschriftung in der Einheit
der x-Spalte; die Cursorzeile rechtsbündig daneben
(`pulse 1040us   Zeile 112 von 116`).

| Bild | x | Reihen | Eine Linie je | Markierungen |
| --- | --- | --- | --- | --- |
| LIMIT RUN | `pulse` | `current`, `angle` | Suche und Seite; Suche 1 durchgezogen, 2 (nach dem Überstellen) und 3 (die letzte Prüfung) gestrichelt | M Mitte (Puls der ersten Zeile); je Seite A Anschlag (ihre letzte BOUND-Zeile) und E Endpunkt (deren `end point`), L letzte Position am äußersten Puls der Seite, wo er nicht ihr Anschlag ist; F Freistrom und S Schwelle als Pegel von `current` von der Mitte bis zum äußersten Puls der Seite |
| RUDER AUTO, SUCHE | `pulse` | `current`, `measured` | Seite: eine neue Linie, wo der Puls umkehrt | M Mitte, E Endpunkt (`side` der Schritte), L die äußerste Position jeder Seite |
| RUDER AUTO, SCHRITTE | `step` | `measured`, `goal` | Seite; die 3 Prüfmessungen als Punkte | eine Messung außerhalb der Toleranz (`within` 0) in der Warnfarbe; ein Strich von 10px am Fuß der Grafik unter jeder Messung nach einem Schreiben |

- Die x-Skala reicht vom kleinsten x-Wert der gezeichneten Zeilen und
  der Markierungen bis zum größten, ohne Rand: diese beiden stehen auf der
  ersten und der letzten Pixelspalte der Grafik. Jede Reihe hat ihre
  eigene Skala, 6% Rand je Seite und nie über die Null hinweg.
- Das Schild einer Markierung trägt ihren Buchstaben, 14 x 18px, in zwei
  Reihen am oberen Rand der Grafik; die Chips, die die Reihen frei
  lassen, tragen die Legende der Buchstaben (Englisch: C, B, E, L, F, T).
  RUDER AUTO zeigt SUCHE und SCHRITTE als zwei Reiter von 115 x 38px am
  Platz des vierten Chips; ein Reiter lädt die Spalten seines Bilds.
- Ein Tippen auf einen Chip hebt seine Reihe hervor: 3px dick, Ober- und
  Unterende ihrer Skala am linken Rand der Grafik in ihrer Farbe. Ein
  zweites Tippen blendet sie aus, ein drittes holt sie hervorgehoben
  zurück.
- Ein Finger auf der Grafik setzt den Cursor auf die nächste gezeichnete
  Zeile: nächste in x, und von Zeilen in einer Spalte die, deren erste
  gezeigte Reihe dem Finger am nächsten liegt. `<` und `>` gehen zur
  nächsten Zeile, die das Bild zeichnet. Die Chips zeigen den Wert jeder
  Reihe am Cursor in den Nachkommastellen ihrer Skala.
- Eine Reihe hat die Farbe ihrer Größe ([Tastenfarben](#tastenfarben)), eine
  zweite derselben Größe im dunklen Thema einen helleren, im hellen einen
  dunkleren Ton. Ein Puls, ein Ziel oder Gas ist gestrichelt, wo
  es die Grafik mit Messwerten oder mit der gemessenen Stellung teilt: 8px
  von 12, eine zweite 4px von 12; die Marke links am Chip hat denselben
  Strich. Die gemessene Stellung (`angle`, `measured`) ist durchgezogen, im
  dunklen Theme weiß und im hellen fast schwarz (`UI_C_MEASURED`), und liegt
  über ihrem Kommando. Die Striche von LIMIT RUN sind seine
  Suchen 2 und 3.
- Zwei Finger zoomen die Grafik nicht, und `-`, `+` und ALLES sind grau:
  sie zeigt die ganze Datei. MEHR > SPALTEN führt zur Importansicht,
  deren GRAFIK die gewählten Spalten nach Zeilennummer zeichnet.

Ein AUTOMATISCHER TEST, ein SUPPLY-, ein MOTOR- und ein SERVO-Lauf öffnen in
der Grafik über ihrer Zeit (`shared/ui/logs/log_graph_time.c`). Die Kopfzeile
nennt nach Dauer und Rate die Art
(`ATEST012.CSV   1734 ZEILEN   186.20s   9Hz   AUTOMATISCHER TEST`); die
Chips gehören den vier Reihen, mit ihrem Wert am Cursor.

- Eine Zeile steht bei ihrer Zeit im Fenster: die erste Zeile des
  Fensters auf der ersten Pixelspalte der Grafik, die letzte auf der
  letzten. Eine Datei, deren Zeitspalte zurückspringt, liest LOGS nach
  Zeilennummer (der Leser verwirft ihre Zeitachse): ihre Zeilen stehen
  gleichmäßig, und die Kopfzeile zeigt keine Dauer.
- Ein Zeitschritt länger als das Größere aus 3 mittleren Zeilenabständen
  (Median) und 0.5s ist eine Lücke: die Linien brechen dort ab, und die
  Spalten zwischen den beiden Zeilen sind schraffiert, 1 Pixel von 8
  entlang jeder Diagonalen. `ZEILEN FEHLEN` steht in der breitesten
  Lücke, wo es hineinpasst. Ein Schritt von genau der Schwelle ist keine
  Lücke; Schritt und Schwelle werden in ganzen Millisekunden verglichen,
  0.7s bis 1.2s bei Zeilen von 0.1s ist also keine Lücke. Der AUTOMATIC
  TEST schreibt in jeder Phase, das Halten
  eingeschlossen, eine Zeile je Messwert; ein Halten erscheint darum als
  Zeilen, nicht als Lücke.
- Bis zu zwei Streifen von 6px stehen unter den Linien, jeder in einer
  Zeile von 18px mit seiner Beschriftung in 8 x 16 am linken Ende; die
  Linien nehmen die Höhe der Grafik weniger 18px je Streifen. PHASE
  (AUTOMATISCHER TEST) färbt jeden Namen von `phase` in der Reihenfolge seines
  Auftretens, und seine Beschriftung nennt die Phase am Cursor
  (`PHASE MOVE`); CC (AUTOMATISCHER TEST, SUPPLY) zeigt die Zeilen mit `mode`
  CC in der Warnfarbe; MODELL (SERVO, MOTOR, SUPPLY) die Zeilen mit
  `source` `model`. Ein Streifen erscheint nur, wo eine Zeile ihn setzt.
  In einer Pixelspalte nimmt der Streifen den Code ihrer ersten Zeile,
  hält ihn über Spalten ohne Zeile und endet an einer Lücke.
- Ein Schritt des AUTOMATISCHEN TESTS beginnt mit einer Linie über die Grafik
  und seiner Nummer auf einem Schild. Eine Folge von Zeilen mit einer
  Zelle, die mit `>` beginnt (eine Drehzahl über der Grenze ihres
  Registers, `>65535`), ist ein Balken von 4px am oberen Rand in der
  Warnfarbe mit dem Schild `>`; eine Folge von Zeilen mit `clipped` über 0
  einer in der Gefahrenfarbe mit `BEGRENZT`. Die Schilder stehen in zwei
  Reihen unter den Balken; ein Schild ohne Platz in beiden entfällt. Eine
  Datei setzt höchstens 256 Linien und Balken; weitere werden gezählt und
  nicht gezeichnet.
- Eine SERVO-, MOTOR- oder SUPPLY-Zeile mit einem Wort in `event`
  ([Ereignisse](#ereignisse-in-einer-laufdatei)) beginnt eine Linie durch
  die Kurven mit dem Wort in einem Schild: `STOP` und `ERROR` in der
  Gefahrenfarbe, `CARD` in der Warnfarbe, `SAFE`, `OFF` und `END` gedämpft.
  Die Grafik unterscheidet 16 Wörter einer Datei; die Linie eines 17.
  trägt `EREIGNIS`.
- Der Cursor geht zur Zeile, deren Zeit dem Finger am nächsten steht.
  Zwei Finger zoomen und verschieben in der Zeit: die Zeit zwischen den
  Fingern bleibt unter ihnen, und die Grafik zeigt die Zeilen, die den
  gewählten Bereich einschließen, ihre Linien bis an die Ränder. Der
  Bereich endet an der ersten und der letzten Zeit des Laufs und hält
  mindestens 8 Zeilen. Eine Datei ohne Zeitspalte zoomt nach Zeilen wie
  die Kurve nach Zeilen. `<` und `>` gehen eine Zeile weiter; über einen
  Rand hinaus wandert der Bereich, bis diese Zeile am Rand steht. Der
  Cursor bleibt auf einer Zeile, die die Grafik zeichnet. Ein Tippen auf einen Chip hebt seine Reihe hervor,
  blendet sie aus und holt sie zurück wie in der Grafik oben.

Ein SERVO-Lauf wird über seiner Zeit oder über seinem Puls gezeichnet:
MEHR > X-ACHSE: PULS und X-ACHSE: ZEIT schalten um
(`shared/logfile/log_sweep.c`). ÖFFNEN öffnet einen Lauf immer über
seiner Zeit. Über dem Puls ist er eine XY-Grafik von `current`, `angle`
und `voltage` über `pulse`; ein leeres `current` oder `voltage` nimmt das
von INA3221-Kanal 1, wie über der Zeit.

- Die Richtung einer Zeile ist das Vorzeichen des Schritts in `pulse` von
  der Zeile davor. Ein Schritt von 0 behält die Richtung, so bleiben ein
  Verweilen, eine Pause und die flache Stufe eines Rechtecks bei der
  Bewegung davor. Steigende Zeilen sind 3px breit (4px hervorgehoben) in
  der Farbe der Reihe gezeichnet, fallende 2px in ihrem gedämpften Ton,
  halbwegs zum Hintergrund der Grafik. Die Legende im freien Chip-Platz
  nennt STEIGEND und FALLEND.
- Eine Umkehr beginnt eine neue Linie ihrer Richtung, verbunden von der
  Zeile davor: die beiden Richtungen treffen sich an der Umkehr, und
  keine Linie läuft von einem Hub zum nächsten quer zurück.
- Die Kopfzeile fügt der Art die Periode an, über der Zeit und über dem
  Puls: `SERVO020.CSV   1133 ZEILEN   60.00s   19Hz   SERVO-LAUF   PERIODE 10.0s`.
  Die Periode ist die Zeit von einer Umkehr zur nächsten ihrer Art, oben
  zu oben und unten zu unten. Sie erscheint, wenn mindestens 2 solche
  Perioden gemessen sind (4 Umkehrungen), mindestens 2 davon und 2 von 3
  aller innerhalb von 10% ihres Medians liegen und jedes obere und jedes
  untere Ende innerhalb von 2% der Pulsspanne am Median der oberen oder
  unteren Enden liegt. Sie ist der Mittelwert der übereinstimmenden
  Perioden: ein Verweilen zählt mit, eine Pause nicht, solange 2 von 3
  Perioden die Pause nicht enthalten. Ein Lauf mit weniger Umkehrungen,
  LIVE-Ziehen und ein Sweep mit Umkehrungen zu ungleichen Zeiten oder
  Enden zeigen keine Periode. Bei 19 Zeilen je Sekunde ist eine Umkehr auf
  53ms genau gefunden: ein Sweep über etwa 1Hz zeigt keine. Die ersten 256
  Umkehrungen gehen in die Periode ein.
- X-ACHSE braucht eine Spalte `pulse` und höchstens 2.048 Zeilen (108s
  bei 19 Zeilen je Sekunde); ein längerer SERVO-Lauf und einer von
  Firmware 0.21.0 zeigen nur SPALTEN.

![Ein MOTOR-Lauf, mit + vergrößert, Cursor B 30 Zeilen vor A](img/de/logs-plot-cursors.png)
![Zwei Cursor auf einem LIMIT RUN](img/de/logs-limit-cursors.png)

Die Tasten der Grafik und ihre zwei Cursor (`shared/ui/logs/log_graph_events.c`,
`shared/ui/logs/log_cursors.c`, `shared/logfile/log_span.c`) wirken in jeder
Grafik: einem Lauf über seiner Zeit, einer Datei nach Zeilennummer und
einer XY-Grafik.

| Taste | Wirkung | Gehalten |
| --- | --- | --- |
| `<`, `>` | der Cursor eine Zeile zurück oder weiter; in einer XY-Grafik zur nächsten gezeichneten Zeile | wiederholt |
| `-` | doppeltes Fenster um den Cursor, bis zum ganzen Lauf | wiederholt |
| `+` | halbes Fenster um den Cursor, bis 8 Zeilen | wiederholt |
| ALLES | der ganze Lauf | keine Wiederholung |
| A\|B | das erste Tippen setzt Cursor B auf die Zeile des Cursors und bewegt von da an B; jedes weitere Tippen bewegt den anderen Cursor | keine Wiederholung |

- Ein Tippen wirkt beim Loslassen; ein Druck, der mehr als 8px gleitet,
  wirkt nicht. Eine gehaltene Taste wiederholt im Tastentakt des
  Prüfstands: die erste Wiederholung 0.45s nach dem Druck, dann 8 je
  Sekunde, ab 2.25s 30 je Sekunde. Eine Taste, die wiederholt hat, wirkt
  beim Loslassen nicht.
- `-` und `+` halten die Zeile des Cursors, in einer Zeitgrafik seine
  Zeit, an derselben Stelle der Grafik. Steht der Cursor außerhalb, bleibt
  die Mitte des Fensters stehen. Eine Zeitgrafik zoomt in der Zeit und
  hält mindestens 8 Zeilen; eine Datei nach Zeilennummer zoomt in Zeilen.
  `-` und ALLES sind grau, solange der ganze Lauf zu sehen ist, `+` bei
  8 Zeilen, alle drei in einer XY-Grafik.
- Eine Drehung des Drehknopfs oder des Dial bewegt den Cursor, den A|B
  ihnen gibt: eine Zeile je Raste des Dial, eine Zeile je 256 der 16384
  Schritte einer Umdrehung des Drehknopfs (64 Zeilen je Umdrehung), der
  Rest bleibt für die nächste Drehung. Der Cursor geht erst alle Zeilen
  der Drehung, dann folgt das Fenster einmal. Bei offener Liste von MEHR und
  außerhalb der Grafik bewegt eine Drehung nichts. LOGS treibt keinen
  Ausgang.
- Mit zwei Cursorn nennt die Zeile unter der Grafik beide und ihren
  Abstand, B weniger A: `A 15.950s  |  B 14.450s  |  B-A -1.500s` bei einem
  Lauf mit Zeitspalte, `A 1040us  |  B 1280us  |  B-A 240us` in einer
  XY-Grafik, `A Zeile 100  |  B Zeile 98  |  B-A -2 Zeilen` bei einer Datei
  ohne Zeitspalte. Die x-Beschriftungen, die die Zeile berühren würden,
  entfallen. Der ruhende Cursor ist eine gestrichelte
  Linie, der bewegte eine durchgezogene. Die Linien beider
  Cursor haben die Textfarbe, die keine Ereignislinie hat, und liegen über
  den Ereignislinien: ein Cursor auf einer Zeile `END` bleibt sichtbar; ein Schild A und ein
  Schild B stehen am Fuß der Linien, der bewegte Cursor in der
  Akzentfarbe, und ein Balken von 3px unter A oder B auf der Taste A|B
  zeigt es ebenso.
- Jeder Chip zeigt den Mittelwert seiner Reihe neben ihrem Namen und
  Minimum und Maximum darunter (`MITTEL 8.4A`, `MIN 8.4A  MAX 8.4A`), über
  die Zeilen von A bis B, beide eingeschlossen, in den Nachkommastellen
  ihres Werts. Eine Zelle ohne Zahl entfällt; eine XY-Grafik nimmt nur
  die Zeilen, die sie zeichnet. Die Werte kommen aus den geladenen
  Zeilen, also ergeben ein vergrößertes Fenster und der ganze Lauf für
  ein Cursorpaar dieselben Werte. Eine neue Datei oder der andere Reiter
  von RUDER AUTO beginnt mit einem Cursor.
- Die Zellen, die sich nicht als Zahl lesen (`3 ZELLEN UNLESBAR`), stehen
  rechtsbündig in der Kopfzeile in der Warnfarbe.
- Solange TABELLE zu sehen ist, sind `-`, `+`, ALLES und A|B grau; `<`,
  `>`, eine Raste des Dial und 256 Schritte des Drehknopfs rollen die
  Tabelle je um 14 Zeilen.

#### GRAFIK | TABELLE: die Kennzahlen eines Laufs

Ein LIMIT RUN, ein AUTOMATISCHER TEST und ein SERVO-Lauf zeigen am rechten
Ende der Kopfzeile zwei Reiter, GRAFIK und TABELLE, je 115 x 20px in 8 x 16, die Reihe von Body-x 779 bis 1013. Ein
Druck irgendwo in den 28px der Kopfzeile über einem Reiter wählt ihn.
TABELLE ersetzt Chips und Grafik durch die Kennzahlen des Laufs
(`shared/logfile/log_fig.c`, `log_fig_kinds.c`, `shared/ui/logs/log_table.c`):

- Eine Kopfreihe von 28px nennt jede Datei: ihre Nummer, ein Farbfeld von
  12 x 12px in ihrer Farbe und einen Namen von 14 Zeichen. Das ist das erste davon, was
  keine andere gezeigte Datei auch hat: der Name des Servos (DUT NAME) mit der Notiz des Laufs
  (RUN NOTE), die Notiz, die ID des Servos, der Dateiname ohne `.csv`. `SERVO` ohne Notiz
  zeigt sie nicht als Namen.
- 14 Zeilen von 24px auf einmal in 10 x 20: eine Spalte der
  Beschriftungen von 256px und eine Spalte von 184px je Datei. Zuerst
  kommen die Bedingungen, die die Zelle `info` einer Datei nennt (NAME,
  NOTIZ, DATUM, FIRMWARE, SERVO, MESSGERÄT, WINKELQUELLE), dann die
  Kennzahlen. Ziehen auf der Tabelle rollt sie eine Zeile je 24px; `<`
  und `>` rollen sie 14 Zeilen; die Zeile rechts unter der Tabelle nennt die gezeigten Zeilen
  (`ZEILEN 1-14 VON 21`). Ein Druck auf die Tabelle bewegt keinen Cursor
  der Grafik.
- Spalte 1 hält die Werte der Referenz. Die Spalten 2 bis 4 halten den
  Wert und den Unterschied zur Referenz: einen Strom oder eine Steigung in
  % des Werts der Referenz (`0.182A  -31%`), jede andere Kennzahl in
  ihrer Einheit (`212ms  -48ms`), 16px vor der nächsten Spalte. Eine Kennzahl, die eine Datei nicht
  liefert, ist `--`; eine Zeile, die keine Datei liefert, entfällt. Die
  Tabelle bewertet nichts: keine Farbe sagt besser oder schlechter. Ein
  MESSGERÄT oder eine WINKELQUELLE, die von der der Referenz abweicht,
  steht in der Warnfarbe.
- Die Kennzahlen lesen jede Spalte in der Einheit ihres Kopfs: Strom in
  A, mA oder uA, Spannung in V, mV oder kV, einen Puls in us oder ms, eine
  Laufzeit in s, us oder ms, einen Winkel in deg oder °; eine Spalte ohne
  Einheit gilt in A, V, us, ms oder °. Eine Spalte in einer anderen
  Einheit oder mit mehr als einer Einheit in ihren Zellen liefert keine
  Kennzahl: ihre Zeilen sind `--`.
- Kennzahlen von LIMIT und SERVO nehmen den gemeinsamen Bereich, die
  Pulse, die jede Datei abdeckt; die Zeile unter der Tabelle nennt ihn
  (`GEMEINSAMER BEREICH 960-2060us`), oder
  `KEIN PULSBEREICH, DEN ALLE DATEIEN ABDECKEN` in der Warnfarbe.
- Die Tabelle liest die Dateien neu, wenn sie nach einem Wechsel der
  Dateien zuerst erscheint: höchstens 4096 Zeilen je Datei. Eine längere
  Datei liefert die Kennzahlen ihrer ersten 4096 Zeilen, und die Zeile
  unter der Tabelle sagt es rechts: `KENNZAHLEN AUS ZEILEN 1-4096 VON
  4200`; in einem Vergleich nennt sie die erste solche Datei (`DATEI 2:
  KENNZAHLEN AUS ZEILEN 1-4096 VON 4200`).

| Kennzahl | Art | Bestimmung |
| --- | --- | --- |
| FREIER STROM UNTEN, OBEN | LIMIT | das letzte `free (A)` der Seite in ihrer ersten Suche |
| MITTLERER STROM | LIMIT | der Mittelwert der mittleren Ströme der Fächer über dem gemeinsamen Bereich; ein Fach ist 10us breit, die auf beiden Seiten gemessene Mitte zählt einmal |
| SPITZENSTROM | LIMIT | der größte Strom über dem gemeinsamen Bereich |
| MITTL. STROM, SPITZENSTROM STEIGEND, FALLEND | SERVO | wie bei LIMIT, aus den Zeilen, deren Puls steigt oder fällt |
| STROMRAUSCHEN | LIMIT, SERVO | der quadratische Mittelwert des Stroms einer Zeile weniger dem Mittel der 5 Zeilen um sie, die 5 in einer Linie: eine Seite (LIMIT), eine Richtung zwischen zwei Umkehrungen (SERVO) |
| SPITZE NACH UMKEHR | SERVO | das Mittel über die Umkehrungen des größten Stroms in den 200ms nach jeder; eine Umkehr ohne Strom in diesen 200ms entfällt |
| SWEEP-PERIODE | SERVO | die Periode, die die Kopfzeile über dem Puls zeigt (`log_sweep.c`, oben): oben zu oben und unten zu unten, ab 4 Umkehrungen zu gleichmäßigen Zeiten und Enden; wie SPITZE NACH UMKEHR nur bei einer Zeitspalte, die nie zurückspringt, nach der Regel, mit der die Grafik die Zeit liest |
| ANSCHLAGPULS, ENDPUNKT UNTEN, OBEN | LIMIT | Puls und `end point (us)` der ersten BOUND-Zeile der Seite in der ersten Suche |
| STEIGUNG, STEIGUNG UNTEN, OBEN | LIMIT, SERVO | die Steigung der Ausgleichsgeraden des Winkels über dem Puls, Grad je 100us, durch die freien Zeilen des gemeinsamen Bereichs (LIMIT: beide Seiten oder eine) |
| MITTENVERSATZ | LIMIT, SERVO | der Winkel der Geraden in der Mitte: der erste Puls bei LIMIT, die Mitte des gemeinsamen Bereichs bei SERVO |
| GRÖSSTE, RMS-ABWEICHUNG | LIMIT, SERVO | der Winkel einer Zeile weniger dem der Geraden, der größte und der quadratische Mittelwert, in Grad und in % des Hubs der Geraden |
| MITTLERE, GRÖSSTE HYSTERESE | SERVO | der steigende weniger dem fallenden mittleren Winkel jedes Fachs von 10us, das beide hält |
| MITTLERE SPANNUNG | LIMIT, SERVO | die mittlere Spannung über dem gemeinsamen Bereich |
| RUHESTROM, STROM IN BEWEGUNG, HALTESTROM; SPITZE IN BEWEGUNG; RUHERAUSCHEN | ATEST | die Zeilen eines Schritts in dieser `phase`; das Rauschen wie oben, über den IDLE-Zeilen |
| MITTLERE, LÄNGSTE STELLZEIT; STELLZEIT, WINKEL | ATEST | die Bewegungen eines Schritts: eine Folge von MOVE-Zeilen und die HOLD-Zeilen danach, ihr erstes `travel (ms)` oder `travel angle (ms)` |
| GESCHWINDIGKEIT | ATEST | das `travel angle (ms)` einer Bewegung, auf 60° ihres gedrehten Winkels umgerechnet, s/60°, ab einer Drehung von 1° |
| BEWEGUNGEN OHNE ZEIT | ATEST | die Bewegungen des Schritts ohne `travel (ms)` |

Ein AUTOMATISCHER TEST zeigt je Schritt eine Überschrift (`STEP-TEST 4.80V`,
darunter die Schrittnummer jeder Datei) und seine Kennzahlen. Dateien
werden nach Test und Sollspannung innerhalb 50mV, verglichen in ganzen Millivolt,
zugeordnet, nicht nach
Schrittnummer: zuerst die Schritte der ersten Datei, dann die Schritte,
die nur eine andere Datei hält, höchstens 16.

Die Streuung jeder Kennzahl über 3 Läufe desselben unberührten Servos ist
nicht bekannt. Ein Lauf an der Station misst sie: 3 LIMIT RUNs (nur
Suche), 3 AUTOMATIC TESTs und 3 langsame Dreieck-SWEEPs an einem Servo mit
Winkelquelle, dann je einer mit einem Gewicht am Horn. Bis diese Streuung
hier steht, ist ein Unterschied in der Tabelle ein Unterschied zweier
Läufe, nicht zweier Servos.

### Bis zu 4 Dateien vergleichen

MEHR > VERGLEICH auf der Grafik einer Datei legt bis zu 3 weitere Dateien
derselben Art aus demselben Ordner darüber (`shared/ui/logs/log_compare*.c`):
ein Servo vor und nach dem Fetten, belastet und frei, oder zwei Servos
nebeneinander. Die offene Datei ist Datei 1, die Referenz.

Das Feld VERGLEICH deckt die Chips und die Grafik ab, von y 28 bis 432.
Seine 4 Zeilen von 992 x 56px stehen im Abstand von 64px: Nummer der
Datei, ein Stück ihrer Linie, Name und Datum in der ersten Zeile, der Name
des Servos (DUT NAME) und die Notiz des Laufs (RUN NOTE) aus ihrer Zelle
`info` in der zweiten. Zeile 1 ist die Referenz und nimmt kein Tippen an.
Ein Tippen auf Zeile 2, 3 oder 4 öffnet eine Auswahlliste von 720px mit
Zeilen von 56px, 7 auf einmal, durch Ziehen verschoben:

- KEINE, leert die Zeile;
- NEUERE DATEIEN, wenn der Ordner vor dieser Seite eine Seite von 48
  Einträgen hat;
- die Dateien der Seite, deren Name die Art der Referenz nennt (LIMITnnn,
  RUDDRnnn, ATESTnnn, SERVOnnn oder BENCHnnn, MOTORnnn oder ESCnnn,
  SUPPLnnn oder BENCHnnn; im Ordner eines Servos `limit run_nnn`,
  `rudder auto_nnn`, `automatic test_nnn` oder `servo run_nnn`; ein BENCHnnn von Firmware 0.21.0 und älter ist
  ein SERVO- oder ein SUPPLY-Lauf, was sein Kopf beim Laden unterscheidet)
  und die CSV-Dateien, deren Name keine Art kennt (ein Lauf, der am Computer
  oder in FILES umbenannt wurde, etwa `MYTEST.CSV`; sein Kopf entscheidet
  beim Laden, und eine Datei einer anderen Art wird abgelehnt),
  neueste zuerst, jede mit ihrem Datum; die nummerierten Dateien stehen vor
  den umbenannten, die in Namensreihenfolge folgen; eine Datei, deren Name
  eine andere Art nennt, die Referenz und eine Datei einer anderen Zeile
  stehen nicht darin;
- ÄLTERE DATEIEN, wenn eine Seite folgt.

Die Seite ist die der Dateiliste: 48 Einträge des Ordners, Berichte und
andere Dateien eingeschlossen, also höchstens 48 Dateien und weniger, wo
Berichte neben den Läufen stehen. Eine Datei wird beim Tippen geladen, mit
den Spalten der Referenz nach Namen. Sie wird abgelehnt, und das Feld nennt
den Grund unter den Zeilen in der Warnfarbe, wenn ihr Kopf eine andere Art
von Lauf hält oder einer XY-Datei die x-Spalte fehlt (`LIMIT007.CSV enthält
eine andere Art von Lauf.`), wenn eine Spalte mit dem Namen einer Spalte
der Referenz andere Einheiten hat (`LIMIT014.CSV hat current in anderen
Einheiten als Datei 1.`: mA und A teilen keine Skala), wenn eine XY-Datei
mehr als 2.048 Zeilen hat
und wenn ihre Zeilen nicht in den Speicher passen (`Zu wenig Speicher für LIMIT004.CSV: Nimm erst eine andere Datei heraus.`). Eine abgelehnte Datei lässt
jede Zeile, wie sie war. SCHLIESSEN (140 x 52px) schließt das Feld.

Eine Zeile, deren Bedingungen von denen der Referenz abweichen, nennt sie
in der Warnfarbe (`ANDERS ALS 1: MESSGERÄT`): ein anderes Messgerät oder
eine andere Winkelquelle (`meter`, `angle` der Zelle `info`, wo beide
Dateien eines nennen), eine erste Sollspannung `set` mehr als 100mV
daneben, in ganzen Millivolt verglichen (SUPPLY- und AUTOMATIC-TEST-Läufe). Eine Datei ohne Zelle `info`,
von Firmware 0.23.17 und älter, nennt keine.

Mit einer Datei in Zeile 2, 3 oder 4 wird die Grafik zum Vergleich:

| Datei | Farbe | Linie |
| --- | --- | --- |
| 1, die Referenz | Weiß (dunkles Thema), Schwarz (helles) | durchgezogen, 2px |
| 2 | Blaugrün | gestrichelt, 8 Pixelspalten an, 4 aus, 1px |
| 3 | Violett | gepunktet, 2 an, 3 aus, 1px |
| 4 | Braun | Strich-Punkt, 8 an, 3 aus, 2 an, 3 aus, 1px |

- Die 4 Farben bleiben in beiden Themen unter Protanopie, Deuteranopie und
  Tritanopie mindestens 28 auseinander (CIE76-Farbabstand);
  `tools/check_palette.py --check` hält die Zahl in der CI. Das nächste
  Paar sind die Dateien 1 und 2, 31,4 für einen Protanopen im dunklen Thema.
- Die Kopfzeile zählt die Dateien: `LIMIT009.CSV   4 DATEIEN   LIMIT RUN`.
- Die 4 Chips sind die Legende der Dateien: Nummer, ein Stück der Linie,
  der Name wie in der Kopfreihe von TABELLE und, wo das nicht der Dateiname ist,
  darunter der Dateiname in 8 x 16, auf 12 Zeichen gekürzt
  (`lim..000.csv`), und der Wert am Cursor. Ein
  Schild `!` in der Warnfarbe kennzeichnet eine Datei mit abweichenden
  Bedingungen. Ein Tippen auf einen Chip schaltet die Linie seiner Datei
  aus, der Chip wird blass; ein zweites schaltet sie ein. Die Skalen
  bleiben.
- Es zeigt eine Größe auf einmal, auf einer y-Skala über alle Dateien, um
  6% je Seite erweitert und nie über null hinweg. Ihr Name und die Spitze
  der Skala stehen oben links in der Grafik, ihr Fuß unten links. GRÖSSE
  (200 x 52px, an der Stelle von `-` und `+`) schaltet durch die Spalten der Referenz:
  bei einem LIMIT RUN `current` und `angle`; `current` zeigt zuerst, wo die
  Datei sie hat.
- Die x-Skala umfasst alle Dateien: bei einer XY-Datei ihre x-Spalte, bei
  einer Zeitdatei die Zeit ab ihrer eigenen ersten Zeile, die Läufe stehen
  also an ihrer ersten Zeile übereinander, und eine Zeitdatei ohne
  Zeitspalte über ihren Zeilennummern (die Cursorzeile lautet dann
  `Zeile 13`). Ein Zeitschritt einer Zeitdatei länger als der größere Wert
  aus 3 mittleren Zeilenabständen und 0,5s unterbricht ihre Linie;
  Schritte und Schwelle werden in ganzen Millisekunden verglichen wie in
  der Grafik einer Datei.
- Der gemeinsame Bereich, das x, das jede Datei abdeckt, ist ein Balken
  von 4px in der Akzentfarbe unter der Grafik. Dateien ohne gemeinsamen
  Bereich zeigen `KEIN BEREICH, DEN ALLE DATEIEN ABDECKEN` am Fuß der
  Grafik.
- Jede Linie trägt an ihrem rechten Ende die Nummer ihrer Datei auf einem
  Feld in ihrer Farbe. Die Referenz wird zuletzt gezeichnet, obenauf.
- Ein Finger auf der Grafik setzt den Cursor auf die Zeile der Referenz,
  die in x am nächsten liegt; `<` und `>` gehen durch die Zeilen der
  Referenz. Der Chip jeder anderen Datei zeigt ihren Wert an ihrer Zeile,
  die dem x des Cursors am nächsten liegt, bei Gleichstand die erste. Der
  Drehknopf und der Dial bewegen denselben Cursor. Die Cursorzeile,
  rechtsbündig in der Beschriftungszeile unter der Grafik, nennt das x
  (`pulse 1040us`, `time 12.40s`). Der Cursor ist eine Linie von 1px in
  der gedämpften Textfarbe, abgesetzt von der weißen Linie der Datei 1.
  Ein zweiter Finger bewegt nichts; zwei Finger zoomen keinen Vergleich.
- Ein Vergleich hat einen Cursor und den ganzen x-Bereich: `-`, `+`,
  ALLES und A|B sind gedimmt und nehmen keinen Druck an. Ein zuvor gesetzter
  Cursor B bleibt verborgen und kehrt zurück, wenn der Vergleich endet.
- Der Vergleich zeichnet nur die Linien jeder Datei: Marken, Streifen und
  EVENT-Linien einer Datei zeigt ihre eigene Grafik, nicht ein Vergleich.
- Eine Datei mit Zellen, die nicht lesbar sind, steht in der Warnfarbe am
  rechten Ende der Kopfzeile, die erste solche Datei:
  `DATEI 2: 3 ZELLEN UNLESBAR`.
- Die Datei eines RUDER AUTO vergleicht bis zu 3 Dateien: ihre Register
  SUCHE und SCHRITTE halten den Platz des vierten Chips, und Zeile 4 des
  Felds nimmt kein Tippen an. Ein Register lädt jede Datei neu mit den
  Spalten seines Bildes.
- GRAFIK | TABELLE bleiben neben einem Vergleich: TABELLE zeigt die
  Kennzahlen seiner Dateien, jede in der Spalte ihrer Zeile, eine Spalte
  leer für eine leere Zeile; eine leere Zeile zählt nicht zum gemeinsamen
  Bereich. Ein SERVO-Lauf über seinem Puls vergleicht mit den SERVO-Läufen
  des Ordners; die Zeilen jeder Datei teilen sich in steigende und fallende
  Striche, verbunden wie auf der Grafik einer Datei, sodass keine Linie
  von einem Strich zum nächsten quer über die Grafik zurückläuft. Ein
  Registerwechsel beendet einen Druck, der auf einem Chip oder auf GRÖSSE
  gehalten wird.
- Eine andere Datei zu öffnen beendet den Vergleich. Eine verglichene
  Datei, die von der Karte gelöscht wird, während sie zu sehen ist, bleibt
  aus dem Speicher gezeichnet, und die Liste bietet sie nicht an; LÖSCHEN
  in der Liste von LOGS leert die Zeile, die sie hält.

Der CSV-Leser (Comma-Separated Values) nimmt Dezimalkomma und -punkt,
Einheitenzeilen und unterschiedlich lange Zeilen an. Die Importansicht
zeigt seine Erkennung vor dem Zeichnen. Über MEHR > SPALTEN erreicht,
behält sie die Spalten der Grafik gewählt. Für eine Datei keiner Art
wählt sie bis zu 4 Zahlenspalten: in einer Datei mit einer numerischen
Spalte `pulse` zuerst `pulse`, `angle`, `current` und `voltage`, dann
andere Zahlenspalten; in jeder anderen Datei die ersten 4 Zahlenspalten.

Jede Zahlenspalte zeigt Minimum und Maximum. Liegen beide unter 1000,
erscheint eine Nachkommastelle, sonst keine: `11.9..12.6V` oder
`2392..14639rpm`. Überschreitet der Bereich sein 17-Zeichen-Feld, entfallen
Nachkommastellen: `-999.9..-999.9mOhm` wird `-1000..-1000mOhm`.
Noch längerer Text wird am Feldrand abgeschnitten.

Eine Zeile endet mit LF (Zeilenvorschub, 0x0A). Text nach dem letzten LF
gilt als unvollständige Zeile, auch mit allen Feldern: Eine Zahl könnte
von `9554` auf `95` gekürzt sein. Diese Zeile fehlt in Zeilenzahl,
Kennwerten und Grafik. ZEILEN erscheint in Warnfarbe; der Import meldet
`LETZTE ZEILE UNVOLLSTÄNDIG. ÜBERSPRUNGEN.` Auch Dateien anderer Programme
verlieren so die letzte Zeile, wenn deren abschließendes LF fehlt.
Leerzeichen, Tabs und Wagenrückläufe (CR) nach dem letzten LF gelten
nicht als Zeile.

Der Prüfstand speichert Läufe in zwei Kartenordnern, mit einem Präfix
für die Laufart und einer Nummer von 001 bis 999. Fehlende Ordner legt
er beim ersten Schreiben Ebene für Ebene an. Die Tabelle zeigt die
Vorgaben. Andere Ordner wählst du unter [Setup](#setup) > SD CARD mit
Ordner Auto-Aufzeichnungen und Ordner Testaufzeichnungen:

| Ordner | Name | Lauf |
| --- | --- | --- |
| `BENCH/LOGS` | `SERVOnnn.CSV` | ein Schalten auf ARMED von LIVE, SWEEP oder RUDER auf SERVO; ein Lauf von SERVO oder MODELL beginnt keine ([Servo](Servo-de.md#gelabelte-servos-ablage)) |
| `BENCH/LOGS` | `MOTORnnn.CSV` | ein Schalten auf ARMED von ARM auf MOTOR & ESC oder einem Stick-Lauf auf dessen PROGRAMMIEREN |
| `BENCH/LOGS` | `SUPPLnnn.CSV` | ein Einschalten des SUPPLY-Ausgangs, solange der Prüfstand SAFE ist |
| `BENCH/LOGS` | `RSRVnnn.CSV` | eine ARMED-Zeit des Servo Moduls, eine Zeile je Fensterpaket, 57 Spalten ([Format](Servo-de.md#log)) |
| `USER/LOGS` | `ATESTnnn.CSV` | ein AUTOMATISCHER TEST; sein Bericht ist `ATESTnnn.TXT` |
| `USER/LOGS` | `LIMITnnn.CSV` | ein Lauf von LIMIT RUN, eine Zeile je bewerteter Stellung ([Format](Servo-de.md#eingebaute-mechanische-endlage)); sein Bericht ist `LIMITnnn.TXT`, allein bei einem Lauf, der keine Stellung bewertet hat, oder einem von Firmware 0.23.17 und älter |
| `USER/LOGS` | `RUDDRnnn.CSV` | ein Lauf von RUDER AUTO, eine Zeile je Messung, 13 Spalten, `info` die letzte (9 von Firmware 0.23.17 und älter); sein Bericht ist `RUDDRnnn.TXT` |
| `USER/LOGS` | `RSRVnnn.CSV` | ein manuelles Log von LOG auf SERVO MODUL, LOG STARTEN bis LOG STOPPEN |
| `USER/LOGS` | `NTESTnnn.CSV` | ein Lauf von TEST auf SERVO MODUL, eine Zeile je Fenster, 8 Spalten und 4 je Kanal ([Format](Servo-de.md#test)); sein Bericht ist `NTESTnnn.TXT` |

`RSRVnnn.CSV` und `NTESTnnn.CSV` haben keine Spalte `info`; Firmware
0.24.0 und älter liest keine `RSRVnnn.CSV` (57 Spalten, sie nimmt 32 oder
weniger). LOGS hat keine Voreinstellung für `NTESTnnn.CSV`: es öffnet sie
mit der Wahl der Importansicht. Jede der sechs anderen Arten
endet mit einer Textspalte `info`: der eigenen
Beschreibung des Laufs in der ersten Datenzeile, in jeder weiteren Zeile
leer. Sie hält Paare `key=value`, verbunden mit `&`, in der Reihenfolge der
Tabelle:

```text
dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.24.1-rc8
```

| Schlüssel | Wert | Dateien |
| --- | --- | --- |
| `dut` | Name des Prüflings aus den SERVO-Listen, bis 23 Zeichen | `SERVO`, `ATEST`, `LIMIT`, `RUDDR` |
| `note` | Notiz zum Lauf aus den SERVO-Listen, bis 23 Zeichen | alle sechs |
| `date` | das lokale Datum und die Uhrzeit des Panels beim Start des Laufs, `YYYY-MM-DDTHH:MM`; fehlt, solange die Uhr nicht gestellt ist | alle sechs |
| `fw` | die Firmwareversion des Panels | alle sechs |
| `servo` | der TYP des Profils | `ATEST`, `LIMIT`, `RUDDR` |
| `meter` | das Messgerät des Stroms: ein INA3221-Kanal, `PDMINI` oder `MODEL` | `ATEST`, `LIMIT`, `RUDDR` |
| `angle` | die Winkelquelle, `AS5600`, oder die IMU oder das Winkelmodul mit seiner Achse (`IMU X+`, `NODE Y-`) | `ATEST`, `LIMIT`, `RUDDR`, mit einer Winkelquelle |
| `id` | die ID des gelabelten Servos, bis 23 Zeichen ([Servo](Servo-de.md#gelabelte-servos-ablage)) | die Dateien im Ordner eines gelabelten Servos |
| `line` | der Winkel gilt um die Scharnierlinie, so viele Grad neben der Achse in `angle`, `-12.3` ([Modelle](Planes-de.md#wie-das-modul-sitzt)) | `RUDDR` aus der Serie eines Modells |

In der letzten Zeile eines abgebrochenen Laufs hält `info` den Schlüssel
`end`: den Grund aus dem Bericht auf Englisch, `end=STOP` für einen
gedrückten STOP und `end=ERROR LIMIT` für einen Fehler mit seinem Ort
([Ereignisse](#ereignisse-in-einer-laufdatei)). `ATEST`, `LIMIT` und `RUDDR`
haben ihn. Ist die Zeile auch die erste, steht er hinter der Beschreibung und
entfällt, wenn die Zelle über 207 Zeichen käme. LOGS, der Vergleich und der
Log-Viewer zeigen die Zelle in der Tabelle und lesen keinen Wert daraus, auch
die von Firmware 0.24.0 und älter. Ohne den Schlüssel ist die Datei eines
Laufs, der sein Ende erreichte oder als NICHT BESTANDEN endete, dessen Zelle
keinen Platz hatte, oder die einer solchen Firmware; den Ausgang nennt der
Bericht.

Ein Schlüssel mit leerem Wert fehlt. In einem Wert wird jedes `&`, `=`, `;`,
`"` und Steuerzeichen als `_` geschrieben: `MG90S "2"` liest sich zurück als
`MG90S _2_`. LOGS nimmt `info` als Textspalte und zeichnet nichts davon. Eine
Datei von Firmware 0.23.17 und älter hat keine Spalte `info`. LOGS von
Firmware 0.23.18 liest jede neue Datei außer einer SERVO-Datei mit drei
INA3221-Gruppen: 27 Spalten, eine mehr als die 26, die es nimmt. LOGS von
Firmware 0.23.17 nimmt 25 Spalten und weist auch die MOTOR-Datei mit drei
Gruppen ab.

Der Name folgt der Seite, die ARM angefordert hat: Gas-Ausgänge ergeben
`MOTORnnn`, Ruder `SERVOnnn`. Ein IOmcu vor Protokoll 4.18 aktiviert bei
jedem ARM auch die Gas-Ausgänge. ARM auf SERVO schreibt dennoch
`SERVOnnn.CSV`.

Ein Laufname darf hinter seiner Nummer ein Label tragen:
`MOTOR042_kv1200.CSV`. [LOG UMBENENNEN](#log-umbenennen) auf Motor & ESC
schreibt eines; FILES und ein PC können es auch. Das Label folgt auf ein `_` und hat 1 oder mehr
Bytes, auch Punkte und weitere `_`. Hinter einem Präfix aus fünf
Buchstaben hat es höchstens 46 Bytes, damit der ganze Name in die 59
Bytes passt, die FILES annimmt. Ein Name mit Label ist derselbe Lauf wie
der Name ohne: Er behält Nummer, Art und Platz in der Liste, und der
nächste Lauf erhält die Nummer darüber. `MOTOR042kv.CSV`, `MOTOR042_.CSV`
und `MOTOR0420_x.CSV` sind keine Läufe.

Zwei Schalter unter [Setup](#setup) > SD CARD bestimmen die Aufzeichnung.
Auto-Aufzeichnungen AUS verhindert Dateien in `BENCH/LOGS` und schließt
eine laufende Datei beim Ausschalten. Testaufzeichnungen AUS verhindert
Dateien in `USER/LOGS`; ein Test behält die Auswahl vom Start. Beide sind
standardmäßig EIN. Die Fehleraufzeichnung `BENCH/RCBENCH.LOG` wird
unabhängig davon geschrieben.

Ein geänderter Ordner unter [Setup](#setup) > SD CARD gilt für die nächste
Datei. Offene Läufe und Tests bleiben in ihrem ursprünglichen Ordner;
der nächste verwendet die Nummern des neuen Ordners. Beide Aufzeichnungsarten
dürfen einen Ordner und eine Nummernfolge über alle acht Präfixe teilen.

USER und BENCH listen die eingestellten Ordner. Dateien in zuvor
verwendeten Ordnern bleiben auf der Karte, erscheinen dort aber nicht.
Wähle den früheren Ordner wieder, um sie erneut zu sehen.

Firmware 0.21.0 und älter schrieb jeden Lauf ins Stammverzeichnis der Karte:
`BENCHnnn.CSV`, `ESCnnn.CSV`, `SERVOnnn.CSV` mit seiner `SERVOnnn.TXT` (ein
Servotest) und `SERVOnnn.TXT` allein (ein Endlagenlauf). Diese Dateien
bleiben, wo sie sind, und bleiben lesbar: Nichts verschiebt sie, und der Tab
STAMM listet sie.

Jeder Ordner hat eine Nummernfolge über alle Laufpräfixe. Der nächste
Lauf verwendet die höchste Nummer plus eins. Auf `SUPPL041.CSV` und
`SERVO042.CSV` in `BENCH/LOGS` folgen daher `MOTOR043.CSV` oder
`SUPPL043.CSV`. Nummern in CSV-, TXT- oder Ordnernamen sind belegt.
Das Panel durchsucht den Ordner beim ersten Schreiben nach dem Start und
merkt sich dann die nächste Nummer. Vor deren Nutzung prüft es alle
16 möglichen Namen (8 Präfixe mit CSV und TXT) und überspringt inzwischen
angelegte Dateien. Es überschreibt keine und füllt keine niedrigeren
Lücken nach Löschungen. Eine Nummer mit einem Namen, den die Karte
auch 100ms später nicht nachschlägt, wird übersprungen. Die dritte solche Nummer beendet den Versuch
mit `Karte nicht lesbar: Der Lauf wird nicht aufgezeichnet. Lege sie neu ein.`

Ein Ordner mit Nummer 999 nimmt keinen weiteren Lauf an, auch bei freien
niedrigeren Nummern. Das Band meldet
`Karte nimmt keine Datei an: Lauf nicht aufgezeichnet. Prüfe den Riegel oder lösche in FILES.` oder für
einen Test `Keine Karte: Der Servotest wird nicht aufgezeichnet. Lege eine ein, dann starte neu.`
Bei vorhandener, nicht einbindbarer Karte erscheint
`Karte ohne FAT32 oder exFAT: Test nicht aufgezeichnet. Formatiere sie am Computer.` oder
`Karte nicht lesbar: Der Servotest wird nicht aufgezeichnet. Lege sie neu ein.` Ist ein Ordnername
bereits durch eine Datei belegt oder die Karte voll oder schreibgeschützt,
erscheint `Kein Ordner BENCH/LOGS auf der Karte: Lauf nicht aufgezeichnet. Prüfe die Karte.`
Nach einem fehlgeschlagenen Lauf wird der Ordner beim nächsten Mal erneut
durchsucht. Eine gelöschte höchste Nummer kann dadurch wieder frei werden.

LOGS listet CSV-Läufe und erkannte Berichte. LÖSCHEN eines Laufs entfernt
auch seinen passenden Bericht. Ein Bericht ist eine `.TXT` mit Laufnamen,
erkannt durch `log_report_number()`, nach derselben Regel wie FILES.
Beispiele sind `ATESTnnn.TXT` mit oder ohne `ATESTnnn.CSV`, `LIMITnnn.TXT`
mit oder ohne `LIMITnnn.CSV` und `SERVOnnn.TXT` im Stammverzeichnis von
Firmware 0.21.0 oder
älter. Andere `.TXT`-Dateien fehlen in der Liste. CSV und Bericht sind
getrennte Zeilen, CSV zuerst. ÖFFNEN importiert die CSV oder öffnet den
Bericht im [Textbetrachter](#der-textbetrachter).

Die Reihenfolge folgt absteigenden Laufnummern über alle Präfixe,
Berichte nach ihrer eigenen Nummer: `LIMIT044.TXT`, `MOTOR043.CSV`,
`SERVO042.CSV`, `SERVO042.TXT`, dann `SUPPL041.CSV`.

![Der Bericht eines Laufs von LIMIT RUN, aus LOGS im Textbetrachter geöffnet](img/de/logs-report.png)

ÖFFNEN zeigt einen Bericht schreibgeschützt im
[Textbetrachter](#der-textbetrachter) von FILES. Das Statusband trägt FILES;
das Home-Feld führt zu LOGS mit erneut ausgewähltem Bericht zurück.
Berichte über 1MiB bleiben in der Liste, mit der Fußmeldung
`Über 1MB: zu groß. Lade die Datei über WLAN herunter.`

![Der Tab STAMM mit den Läufen einer älteren Firmware](img/de/logs-root.png)

Vier Registerkarten wählen den Ordner: STAMM für das Kartenstammverzeichnis,
USER für Ordner Testaufzeichnungen (Vorgabe `USER/LOGS`), BENCH für
Ordner Auto-Aufzeichnungen (Vorgabe `BENCH/LOGS`) und MODELLE für die
[Modelle](Planes-de.md). Ein Tipp lädt die erste
Seite. Ohne Karte wechselt die Auswahl ebenso. Das Feld zeigt
`Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.` samt
Erklärung der Registerkarte. Der Tipp sucht wie AKTUALISIEREN erneut nach
einer Karte. Bei nicht einbindbarer Karte erscheint stattdessen
`Karte ohne FAT32 oder exFAT. Formatiere sie am Computer.` oder
`Karte nicht lesbar. Prüfe sie am PC, dann tippe AKTUALISIEREN.`
([Das Format der SD-Karte](#das-format-der-sd-karte)).

Die Kopfzeile nennt den Ordner, etwa `BENCH/LOGS`, außer unter STAMM.
Der Kartenname, etwa `UNITEST`, steht rechtsbündig am Listenrand oder
links von VORIGE bei sichtbaren Blättertasten. Leere Ordner erklären den
Grund und die vorgesehenen Namen: `Keine .csv-Dateien in BENCH/LOGS.` oder
bei ausgeschalteter Aufzeichnung `AUTO-AUFZEICHNUNGEN AUS unter SD CARD.`
Die LÖSCHEN-Rückfrage blendet die Registerkarten aus. Eine geöffnete Datei
bleibt in Import und Grafik ihrem ursprünglichen Ordner zugeordnet,
unabhängig von späteren Registerwechseln.

![Die Serien eines Modells](img/de/logs-batches.png)

MODELLE listet je Modell einen Ordner, `Planes/<Modell>`. ÖFFNEN geht hinein; oben
stehen seine Serien, die letzte zuerst. ÖFFNEN auf `batch_NNN.csv` zeigt die
[Übersicht](Planes-de.md#das-ende) dieser Serie auf dem Bildschirm MODELL, ÖFFNEN auf
`plane.csv` das Modell; beides braucht den Prüfstand auf SAFE. Es geht auch bei
eingeschalteter Versorgung oder einem Servo Modul auf ARMED: Die Übersicht steuert nichts an.
Hält MODELL ein anderes
Modell mit ungespeicherten Änderungen, fragt es zuerst. HOCH, das Home-Feld oder eine
andere Registerkarte verlassen den Ordner. LÖSCHEN entfernt die Datei einer Serie; für
`plane.csv` und für einen Ordner gibt es das nicht.

LOGS lädt 48 Einträge pro Seite aus einem Ordner mit bis zu 999 Läufen.
Zuerst stehen nummerierte Läufe und Berichte, höchste Nummer zuerst,
dann die Läufe im Ordner eines Servos nach ihrer Art (`limit run`,
`rudder auto`, `automatic test`, `servo run`), je Art die höchste Nummer
zuerst, danach andere Dateien nach Namen. Innerhalb einer Seite steht der neueste
nummerierte Lauf oben.

„Neuester“ bezieht sich auf die Nummer im Dateinamen. Das Datum hängt von
der Paneluhr ab. Sie startet nach dem Einschalten ungestellt und wird im
Heimnetz über NTP (Network Time Protocol) gesetzt
([PANEL: Zeitzone und Uhr](#panel-zeitzone-und-uhr)). Zuvor geschriebene
Dateien tragen ein Datum von 1980.

![Eine volle Karte mit 999 Läufen und einer anderen Datei auf ihrer vierten Seite](img/de/logs-pages.png)

Bei mehr als 48 Dateien erscheinen VORIGE und NÄCHSTE in der Kopfzeile.
Die Listenüberschrift nennt den Bereich, etwa
`DATEIEN 145 BIS 192 VON 1000`, auf einer einzigen Seite die ganze Liste,
etwa `DATEIEN 1 BIS 7 VON 7`; ein leerer Ordner zeigt `DATEIEN`. VORIGE ist auf der ersten,
NÄCHSTE auf der letzten Seite gesperrt. Seiten werden von oben in Gruppen
zu 48 Einträgen gezählt. Liegen weniger als 48 Einträge vor der aktuellen
Seite, lädt VORIGE die erste Seite.

Während einer späteren Seite neu aufgezeichnete Läufe erscheinen auf
Seite 1. VORIGE ab Seite 3 überspringt auf dem Rückweg so viele Einträge,
wie hinzugekommen sind. NÄCHSTE von Seite 1 zeigt sie; die Bereichsnummern
machen die Verschiebung sichtbar.

Jedes Laden durchsucht den Ordner einmal, behält 48 Einträge und zählt
den Rest. Im Speicher liegt nur eine Seite. Das Lesen läuft auf der
Zeichen- und Touch-Task. Bei 999 Läufen dauert die Auswahl auf einem
x86-64-Rechner etwa 2ms (gemessen). Für das Panel sind 20 bis 40ms
geschätzt. Das Verzeichnislesen wird auf 63 Sektoren zu 512 Bytes,
etwa 25ms bei 20MHz SPI (Serial Peripheral Interface), geschätzt;
mit einem Bericht je Lauf auf 125 Sektoren und 50ms. Beide Panelschätzungen
sind ungemessen. Mit Berichten sind bis zu 1.998 Einträge möglich; deren
Auswahlzeit ist nicht gemessen. Die Dateigrößen stammen aus demselben
Verzeichnisdurchlauf.

Der Rollbalken rechts ist 56px breit, etwa 8,4mm bei angenommenen,
nicht gemessenen 0,150mm Pixelabstand. Sein Griff stellt die sichtbaren
Zeilen im Verhältnis zur aktuellen Seite dar und scrollt nur darin.
Tippe auf die Bahn, um den Griff unter dem Finger zu zentrieren, oder
ziehe den Griff.

LOGS liest die Karte bei jedem Öffnen aus dem Menü oder über seine
Registerkarte neu. Es lädt die erste Seite des gewählten Ordners und
wählt dessen neuesten Lauf. Während der Abwesenheit aufgezeichnete Läufe
erscheinen ohne AKTUALISIEREN. Hat das Panel seit dem letzten Besuch eine
Datei geschrieben, wählt LOGS deren Registerkarte. Sonst bleibt die
vorherige Auswahl, nach Neustart BENCH. Eine offen gelassene Import- oder
Grafikansicht bleibt offen, mit aktualisierter Liste dahinter.

AKTUALISIEREN liest die aktuelle Seite neu. Auf Seite 1 beginnt es oben
und nimmt neue Läufe auf. Auf späteren Seiten beginnt es beim ersten
Eintrag dieser Seite, auch wenn dessen Datei inzwischen gelöscht wurde.
Ist der Ordner kürzer als diese Position, erscheint die letzte Seite.
Die neu geladene Liste wählt den neuesten nummerierten Lauf oben,
ohne nummerierten Lauf nichts.

LÖSCHEN liest ebenso neu, behält aber die Scrollposition und löscht die
Auswahl. LÖSCHEN und ÖFFNEN bleiben abgeblendet, bis du eine Zeile wählst.
Das Löschen der einzigen Datei auf der letzten Seite zeigt die Seite davor.

Die Kopfzeile nennt die Karte mit ihrer Datenträgerbezeichnung, gelesen
einmal beim Einbinden der Karte. Eine Karte ohne Bezeichnung zeigt den
Produktnamen, den die Karte meldet (zum Beispiel `SC16G`), und eine Karte,
die keines von beiden meldet, zeigt `SD CARD`.

Einstecken, Entfernen oder Tauschen einer Karte wird beim nächsten
AKTUALISIEREN, Öffnen von LOGS, Seitenladen oder ÖFFNEN erkannt, ohne
Neustart ([Das Format der SD-Karte](#das-format-der-sd-karte)). Kopfzeile,
Liste und Leermeldungen beziehen sich dann auf die eingelegte Karte.
Eine neue Karte beginnt auf Seite 1; ohne Karte erscheint
`Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.`

ÖFFNEN und LÖSCHEN wirken nur auf der Karte, von der die Liste gelesen
wurde. Import und Grafik lesen ebenfalls nur ihre ursprüngliche Karte
erneut. Nach einem Tausch werden diese Vorgänge abgelehnt, ohne die neue
Karte zu verändern. Nach jedem Einbinden beginnt die Liste auf Seite 1.
Karten bleiben auch bei gleicher Bezeichnung unterscheidbar, ebenso
unbenannte Karten desselben Modells mit identischem Namen in der Kopfzeile.

Bediene die Grafik mit zwei Fingern: auseinanderziehen zum Vergrößern,
zusammenziehen zum Verkleinern, gemeinsam bewegen zum Verschieben.
Der Ausschnitt bleibt nach dem Loslassen bestehen; ein Balken darunter
zeigt seine Lage im Lauf. Der kleinste Ausschnitt umfasst 8 Werte, der
größte den ganzen Lauf. Ein Finger oder `<` und `>` bewegt den Cursor.
Wandert er über einen vergrößerten Rand, folgt der Ausschnitt. ZURÜCK
führt zur Dateiliste, oder zur Importansicht, wenn deren GRAFIK die
Grafik geöffnet hat.

Die Grafik verteilt Zeilen gleichmäßig nach Zeilennummer. Beschriftung
und Cursoranzeige verwenden die Zeitspalte relativ zur ersten Zeile.
Die Dauer in der Kopfzeile ist letzte minus erste Zeit. Fehlende Zeilen
ergeben Sprünge in den angezeigten Zeiten, keine breiteren Grafiklücken.
Aktuelle Dateien von ARMED-Läufen verwenden verstrichene Echtzeit.
Dateien aus Firmware 0.15.0 oder älter unterschätzen die Laufdauer
(siehe Motor & ESC, die CSV-Datei).

Die Zeitspalte ist eine als Zeit benannte Spalte, dann eine mit `time`,
`zeit` oder `elapsed` im Spaltenkopf, dann eine erste Spalte, die nur
steigt. Ihre Einheit ist die des Spaltenkopfs, in Klammern oder nach einem
Unterstrich (`time_ms`, `t_us`, `elapsed_s`), sonst eine Schätzung aus der
Spanne ihrer Werte. Eine steigende erste Spalte mit dem Namen eines Zählers
(`step`, `row`, `index`, `sample`, `count`, `n`, `#`) ist keine Zeitspalte:
`RUDDRnnn.CSV` beginnt mit `step`, wird über dem Zeilenindex gezeichnet,
und der Cursor zeigt die Zeile. Die Kopfzeile des Diagramms nennt Name,
Zeilen, Dauer und Abtastrate (`MOTOR001.CSV   400 ZEILEN   4.00s   100Hz`);
bei einer Datei ohne Zeitspalte nennt sie Name und Zeilen
(`RUDDR012.CSV   6 ZEILEN`).

SETUP > PANEL > Ein Finger schiebt ist standardmäßig aus. Eingeschaltet
erlaubt es das Verschieben vergrößerter Ausschnitte mit einem Finger.
Mehr als 10px Bewegung vom Aufsetzpunkt zieht den Ausschnitt seitlich;
der Messpunkt bleibt dabei unter dem Finger. Innerhalb von 10px wird
wie sonst ein Wert gewählt. Verschieben ändert den Cursor nicht.
Bei vollständig sichtbarem Lauf bewegt ein Finger stattdessen den Cursor.
Ein zweiter Finger beginnt das Zoomen.

Tasten und Zeilen auf LOGS reagieren beim Loslassen innerhalb des
gedrückten Elements, sofern der Finger auf keiner Achse mehr als 8px
vom Aufsetzpunkt entfernt war. Vertikales Ziehen über mehr als 8px scrollt
Datei- oder Spaltenliste und wählt nichts aus. Diese Ansichten nehmen
jeweils nur einen Finger an; ein zweiter hat keine Wirkung.

LÖSCHEN fragt vor dem Entfernen der gewählten Datei nach. Der Dialog nennt
Name und Größe. Erst Drücken und Loslassen von LÖSCHEN in diesem Dialog
bestätigt. ABBRECHEN oder Verlassen schließt ohne Löschung. Eine vom
Logger offene Datei kann nicht gelöscht werden. Solange der Prüfstand
ARMED ist oder ein Lauf aufgezeichnet wird, ist LÖSCHEN grau und löscht
nichts, wie jeder Schreibvorgang in FILES: Ein Tipp darauf zeigt in der
Fußzeile `Der Prüfstand ist ARMED, die Karte nur lesbar: erst DISARM.` oder
`Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.` Ein Wechsel auf
ARMED oder ein Lauf, der bei offenem Dialog startet, verweigert dessen
LÖSCHEN mit derselben Zeile. Eine gelöschte Datei
verschwindet auch aus offenen Import- und Grafikansichten.

Der Logger prüft die Nummern beim ersten Lauf nach dem Start und nach
einem nicht geöffneten Lauf, sonst zählt er seine gemerkte Folge weiter.
Eine gelöschte Nummer wird nur wieder frei, wenn sie bei diesem Durchlauf
höher als alle verbliebenen Laufnummern ist.

![Die LÖSCHEN-Rückfrage](img/de/logs-delete.png)

Läufe werden alle 20 Zeilen oder 1000ms fest auf die Karte geschrieben,
je nachdem, was zuerst eintritt. Ein Stromausfall verliert noch nicht
festgeschriebene und zwischen Control- und Karten-Task wartende Zeilen:
unter 1,0s bei nachkommender Karte oder 84 Zeilen (4,20s bei 20Hz), wenn
die Karte hängt und die Warteschlange voll ist. Der Rest bleibt lesbar.
Eine unvollständige letzte Zeile ohne LF wird beim Import übersprungen
(siehe [Logs](#logs)).

Die Karte hat eine eigene Schreib-Task. Eine SD-Karte (Secure Digital)
darf 250ms für einen Schreibvorgang benötigen, länger als die
150ms-Grenze der Sicherheits-Heartbeat-Task.

<a id="die-meldungen-der-karte-in-einem-lauf"></a>

Neun Meldungen im Alarmband beschreiben Fehler bei der Aufzeichnung:

| Meldung | Was passiert ist |
|---|---|
| `Keine Karte: Der Lauf wird nicht aufgezeichnet. Lege eine ein, dann halte ARM neu.` | keine Karte ist eingebunden, der Lauf wurde nie geöffnet |
| `Karte ohne FAT32 oder exFAT: Lauf nicht aufgezeichnet. Formatiere sie am Computer.` | die Karte im Steckplatz trägt kein FAT-Volume, keine Karte ist eingebunden ([Das Format der SD-Karte](#das-format-der-sd-karte)) |
| `Karte nicht lesbar: Der Lauf wird nicht aufgezeichnet. Lege sie neu ein.` | die Karte ließ sich nicht auflisten oder schlug einen Namen nicht nach, es war keine Laufnummer wählbar, oder die Karte im Steckplatz lässt sich nicht einbinden |
| `Karte nimmt keine Datei an: Lauf nicht aufgezeichnet. Prüfe den Riegel oder lösche in FILES.` | es ließ sich keine Laufnummer anlegen |
| `Die Karte ist zu langsam: Lauf nicht aufgezeichnet. Nimm eine andere Karte.` | jede Zeile wurde verworfen, es gibt für diesen Lauf gar keine Datei |
| `Die Karte war zu langsam: Die Aufzeichnung hat Lücken. Nimm eine andere Karte.` | einzelne Zeilen wurden verworfen; die Zeitspalte der Datei zeigt, wo |
| `Die Karte nimmt keine Daten mehr an: Die Aufzeichnung endet hier. Prüfe die Karte.` | ein Schreibvorgang ist mitten im Lauf fehlgeschlagen, jede weitere Zeile wird abgewiesen. Eine während des Laufs entnommene Karte wird bei diesem Fehler gefunden: Die Datei wird sofort geschlossen, der Lauf geht ohne Aufzeichnung weiter, und das Schließen des Laufs meldet nichts weiter |
| `Die Karte nahm keine Daten mehr an: Das Ende des Laufs fehlt. Prüfe die Karte.` | derselbe Fehler, beim Schließen des Laufs noch einmal gemeldet |
| `Kartenfehler beim letzten Schreiben: Das Ende der Aufzeichnung fehlt. Prüfe die Karte.` | das Schließen ist fehlgeschlagen, die Zeilen seit dem letzten Festschreiben fehlen in der Datei |

Die ersten fünf Meldungen bedeuten, dass keine Laufdatei angelegt wurde.
Bei den letzten vier existiert eine Datei mit fehlenden oder
unvollständigen Daten. Ein fehlgeschlagenes Schreiben oder Schließen
ist ein Fehler: Prüfstand SAFE, Netzteil aus
([Sicherheit, Fehler](Safety-de.md#fehler)).

LOGS listet keine Läufe, die noch geschrieben werden. Deren
Verzeichnisgröße kann bis zum Schließen nur den zuletzt festgeschriebenen
Stand zeigen. Ein offener Lauf könnte dadurch abgeschlossen wirken.

### GRAFIK auf den Ergebniskarten

![GRAFIK neben dem Bericht eines LIMIT RUN](img/de/servo-limrun-pass.png)
![GRAFIK rechts von TOLERANZ auf RUDER AUTO](img/de/servo-rudder-auto-graph-rbmod.png)
![GRAFIK links von LOG UMBENENNEN auf MOTOR & ESC](img/de/motor-graph.png)
![GRAFIK rechts von SPITZENWERTE ZURÜCKSETZEN auf SUPPLY](img/de/supply-graph.png)

GRAFIK öffnet LOGS mit der CSV des letzten Laufs als Grafik. Fünf Karten
tragen die Taste, für den letzten Lauf seit dem Einschalten:

| Karte | Wo | Die Datei |
| --- | --- | --- |
| LIMIT RUN | rechtsbündig neben der Zeile des Berichts, 96 x 40px; diese Zeile nimmt zwei Zeilen ein | `LIMITnnn.CSV` in `USER/LOGS` |
| RUDER AUTO | rechts von TOLERANZ in deren Zeile, 90 x 48px | `RUDDRnnn.CSV` in `USER/LOGS` |
| TEST | in der Zeile der Datei im Feld des Laufs, 96 x 36px, bis SCHLIESSEN | `ATESTnnn.CSV` in `USER/LOGS` |
| MOTOR & ESC | links von LOG UMBENENNEN, 110 x 40px ab x 331 | das zuletzt geschlossene MOTOR-Log |
| SUPPLY | rechts von SPITZENWERTE ZURÜCKSETZEN in STEUERUNG, 84 x 48px | das zuletzt geschlossene SUPPL-Log |

Die Taste fehlt vor dem ersten Lauf, bei einem Lauf, der mit
Testaufzeichnungen AUS begann, bei einem Lauf, für den die Karte keine
Datei nahm, und bei einem LIMIT RUN, der keine Stellung bewertet hat (nur
sein Bericht). Sie ist grau, solange der Prüfstand ARMED ist und solange
die Datei des Laufs noch offen ist: Der Lauf läuft, seine letzten Zeilen
oder sein Ende warten auf den Logger, oder auf MOTOR & ESC und SUPPLY ist
ein Log offen. Ein Tipp auf die graue Taste öffnet nichts und sagt warum:
in der ersten Zeile der Karte auf LIMIT RUN, RUDER AUTO und TEST, im
Alarmband auf MOTOR & ESC und SUPPLY.

Die Taste liest die Datei aus dem Ordner, in den sie geschrieben wurde.
Ein Ordner Testaufzeichnungen oder Ordner Auto-Aufzeichnungen, unter SETUP > SD CARD nach
dem Lauf geändert, gilt für den nächsten Lauf; die Taste dieses Laufs
öffnet die Datei weiter im alten Ordner. Die Liste hinter dieser Grafik
zeigt den neuen Ordner des Reiters.

| Text | Wann |
| --- | --- |
| `Prüfstand ARMED. Für die Grafik auf SAFE schalten.` | der Prüfstand ist ARMED |
| `Der Lauf wird noch geschrieben: Warte einen Moment.` | die Datei des Laufs ist noch offen |
| `LIMIT013.CSV ist nicht auf der Karte. Tippe in LOGS auf eine andere.` | die Karte im Slot ist nicht die, auf die der Lauf schrieb, oder die Datei ist umbenannt oder gelöscht |

Ein Tipp auf die aktive Taste verlässt die Karte zu LOGS, auf dem
Reiter der Datei mit der Datei offen, als Grafik bei einer Datei, die
eine Vorlage erkennt. Das Verlassen der Karte schaltet den Prüfstand auf
SAFE, wie jeder Weg aus einem Prüfstandsbildschirm. Das Home-Feld auf
dieser Grafik führt zurück zur Karte, deren Ergebnis weiter dasteht.
LOGS, später über seine Kachel geöffnet, zeigt seine Liste. Die Grafik
treibt keinen Ausgang und zeigt kein Ziel. Die Taste wirkt beim Loslassen
des Fingers, der sie gedrückt hat, über der Taste; ein zweiter Finger
anderswo und ein Loslassen, das aufs Band gerutscht ist, öffnen nichts.

### Das Format der SD-Karte

Das Panel bindet Karten mit FAT12, FAT16, FAT32 oder exFAT (extended File
Allocation Table) ein. Das Volume kann die ganze Karte belegen oder die
erste der 4 primären MBR-Partitionen (Master Boot Record) mit einem
unterstützten Format. Das Panel liest und schreibt lange Dateinamen mit
bis zu 255 Zeichen.

| Karte | Größe | Format ab Werk | Am Panel |
| --- | --- | --- | --- |
| SDSC (SD Standard Capacity) | bis 2GB | FAT12 oder FAT16 | wird eingebunden |
| SDHC (SD High Capacity) | 4GB bis 32GB | FAT32 | wird eingebunden |
| SDXC (SD eXtended Capacity) | 64GB bis 2TB | exFAT | wird eingebunden |
| SDUC (SD Ultra Capacity) | über 2TB | exFAT | wird nicht eingebunden |

Nicht unterstützt:

- eine Karte mit GPT-Partitionierung (GUID Partition Table; GUID: Globally
  Unique Identifier) statt MBR;
- ein Volume über 2TiB;
- NTFS (New Technology File System), ext4, HFS+ und APFS.

Eine Karte mit nicht unterstützter Partitionierung, Volumegröße oder
Dateisystem wird nicht eingebunden. Das Panel formatiert keine Karten.

Verwende zum Formatieren den SD Memory Card Formatter der SD Association.
Er verwendet eine MBR-Partitionstabelle, bis 32GB mit FAT32 und ab 64GB
mit exFAT. Alternativ:

- Wähle unter Windows im Formatieren-Dialog FAT32 oder exFAT.
- Wähle unter macOS im Festplattendienstprogramm „Löschen“, das Schema
  `Master Boot Record` und das Format `MS-DOS (FAT)` oder `ExFAT`.
- Verwende unter Linux `sudo mkfs.vfat -F 32 /dev/sdX1` oder
  `sudo mkfs.exfat /dev/sdX1` für die erste Kartenpartition unter
  `/dev/sdX1` auf einer Partitionstabelle `dos`.

Formatieren löscht die Karte. Das Panel prüft beim Start, bei
AKTUALISIEREN, beim Öffnen von LOGS, beim Wechsel der dortigen Seite oder
Registerkarte, bei ÖFFNEN und beim Start eines Laufs oder Servotests, ob
eine Karte vorhanden ist. Hinzu kommen die in
[Servoprogrammierung](ServoProgrammer-de.md) aufgeführten Aktionen. Die
Prüfung läuft nicht in jedem Frame.

Bei einer eingebundenen Karte sendet das Panel dazu einmal SEND_STATUS
(CMD13). Antwortet sie nicht, gilt sie als entnommen oder getauscht.
Das Panel gibt ihr Volume frei und bindet die Karte im Steckplatz ein.
Zuerst schließt es alle offenen Dateien der alten Karte, etwa eine
laufende Aufzeichnung oder einen WLAN-Download. Bis die letzte Datei
geschlossen ist, gilt der Steckplatz als leer.

Nach einem Lesefehler folgt derselbe Befehl. Antwortet die Karte, während
ihre Lesezugriffe fehlschlagen, gilt sie als nicht lesbar. Das Panel
versucht einmal je Prüfung, sie einzubinden, ohne Wiederholungsschleife.
Jede Seite, die eine Karte benötigt, zeigt den Zustand des Steckplatzes:

| Steckplatz | [Splash](#splash), Zeile SD-Karte | LOGS | Lauf im Band |
|---|---|---|---|
| leer | `keine Karte` | `Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.` | `Keine Karte: Der Lauf wird nicht aufgezeichnet. Lege eine ein, dann halte ARM neu.` |
| eine Karte ohne FAT- oder exFAT-Volume: NTFS, GPT oder nicht formatiert | `nicht FAT32/exFAT` | `Karte ohne FAT32 oder exFAT. Formatiere sie am Computer.` | `Karte ohne FAT32 oder exFAT: Lauf nicht aufgezeichnet. Formatiere sie am Computer.` |
| eine Karte, die sich aus anderem Grund nicht einbinden lässt oder trotz Antwort Lesefehler liefert, etwa bei einem Lesefehler oder unvollständigem Kartenstart | `nicht lesbar` | `Karte nicht lesbar. Prüfe sie am PC, dann tippe AKTUALISIEREN.` | `Karte nicht lesbar: Der Lauf wird nicht aufgezeichnet. Lege sie neu ein.` |

Die Panel-Konsole nennt das Ergebnis mit dem zugrunde liegenden
Fehlercode:

- `I storage: SK64G mounted, exFAT, 61002 MB` enthält das Format der
  eingebundenen Karte.
- `I storage: no card (ESP_ERR_TIMEOUT)` meldet einen leeren Steckplatz.
- `W storage: card holds no FAT volume (FatFs 13): format it FAT32 or exFAT`
  meldet ein nicht unterstütztes Dateisystem.
- `W storage: mount failed: FatFs <n>` oder
  `W storage: mount failed: <Name des ESP-IDF-Fehlers>` meldet einen
  anderen Fehler beim Einbinden.

Bei einer entnommenen oder getauschten Karte erscheint
`I storage: card gone (check: FatFs 3)` ohne E-Zeile von ESP-IDF. Die
nächste Zeile beschreibt die Karte im Steckplatz. Antwortet die Karte,
aber ein Lesezugriff schlägt fehl, erscheint
`W storage: card answers and does not read (walk: FatFs 1)`. Wird die
Karte während eines Laufs entnommen, erkennt der nächste fehlgeschlagene
Schreibzugriff dies. ESP-IDF protokolliert dessen E-Zeilen (`sdmmc_cmd`,
`diskio_sdmmc`) vor `I storage: card gone`.

Eine Karte, die startet, sich aber nicht einbinden lässt, wird ein zweites
Mal gestartet, um den FatFs-Fehler zu ermitteln. Das ergänzt jeden
fehlgeschlagenen Versuch um einen Kartenstart; dessen Dauer ist nicht
gemessen. Bei erfolgreichem Einbinden entfällt dieser zusätzliche Start.

Dateigrößen werden mit 64 Bit gelesen. Eine exFAT-Datei ab 4GiB erscheint
daher mit ihrer Größe, etwa `8.00GB`. ÖFFNEN liest Dateien bis 2GiB minus
1 Byte. Größere Dateien bleiben in der Liste, auch FAT32-Dateien von
2GiB bis 4GiB minus 1 Byte. ÖFFNEN meldet dann
`BENCH001.CSV hat 2GB oder mehr: Nimm einen PC.`

Die Größenangaben auf dem Panel und auf der WLAN-Seite verwenden binäre
Einheiten: 1kB sind 1024 Bytes, 1MB sind 1024kB und 1GB sind 1024MB. Das
gilt für die Größen in den Listen und für die Grenzen in den Meldungen:
`1MB` dort ist 1MiB (1.048.576 Bytes), `2GB` sind 2GiB und `4kB` sind 4KiB
(4.096 Bytes). [WLAN](#wlan) listet Dateien jeder
Größe, die die Karte unterstützt, und lädt sie herunter.

### Log-Viewer im Browser

Der [Log-Viewer](https://subtilitas.github.io/rcbench/logs/) ist eine
Webseite, die eine Lauf-Datei am Computer als Grafik zeigt: eine
`.CSV`-Datei, gewählt oder auf die Seite gezogen, im Browser gelesen und
nirgends hochgeladen. Er liest nach den Regeln des Panels
(`viewer/src/reader`): Trennzeichen, Dezimalform, Zeitspalte, Art des Laufs
und die zuerst gezeigten Spalten sind die von LOGS, und seine Unit-Tests
halten jede Zahl des Lesers für dieselben Dateien an die des C-Lesers.
Eine MOTOR-, SERVO-, SUPPLY- oder AUTOMATISCHER-TEST-Datei zeigt eine Spur
je Spalte über der Zeit des Laufs, jede Spur mit eigener Skala, mit Cursor,
Zoom bis auf 8 Zeilen und den Lücken, wo Zeilen fehlen; jede Spalte lässt
sich einschalten, und eine Tabelle nennt den Wert jeder Spalte am Cursor
und ihr Minimum, Maximum und Mittel im Bild. Er liest bis zu 1.000.000
Zeilen mit bis zu 64 Spalten. Eine LIMIT-RUN- und eine RUDDER-AUTO-Datei
werden über ihrem Puls gezeichnet (STEPS von RUDER AUTO über dem Schritt),
mit den Spuren und Markern des Panels, und ein SERVO-Lauf lässt sich über
seinem Puls zeigen (X-ACHSE). Bis zu 4 Dateien einer Art werden verglichen
wie am Panel: eine Farbe, ein Linienmuster und eine Nummer je Datei, ein
Legenden-Feld je Datei, das sie aus- und einblendet, eine Skala je Spur
über alle Dateien und der gemeinsame Bereich unter der x-Achse. TABELLE
zeigt die Kennzahlen von LIMIT-RUN-, AUTOMATISCHER-TEST- und SERVO-Dateien,
nach den Definitionen des Panels berechnet und von den Tests des Viewers an
die Zahlen der Host-Tests gehalten: der Wert jeder Datei und sein
Unterschied zu Datei 1. PNG SPEICHERN schreibt die Grafik als PNG-Datei mit
1280px Breite ([viewer/README.md](../viewer/README.md)). ORDNER ÖFFNEN zeigt
die [Serie](Planes-de.md#9-die-übersicht-lesen) eines Modells von der Karte und
von dort aus ihre Läufe.

## Files

FILES zeigt die SD-Karte (Secure Digital) in zwei Bereichen. Die Seite
kopiert, verschiebt, benennt um und löscht Dateien, legt Ordner und leere
Textdateien an und öffnet Dateien im [Textbetrachter](#der-textbetrachter).
Sie teilt sich eine Registerkartenleiste mit [LOGS](#logs). Das Home-Feld
schließt zuerst einen offenen Dialog oder die Tastatur und führt dann
zum Menü. FILES steuert keinen Ausgang.

Von den Dateibereichen aus öffnet eine Registerkarte sofort die andere
Seite. Während des Kopierens verdeckt der Fortschrittsdialog die
Registerkarten; tippe zuerst auf ABBRECHEN oder das Home-Feld.

![FILES](img/de/files.png)

Jeder 500px breite Bereich zeigt einen Ordner, bei x 8 oder x 516.
Links erscheint zunächst das Stammverzeichnis der Karte, rechts der
Ordner Testaufzeichnungen (Vorgabe `USER/LOGS`). Die Überschrift in
Akzentfarbe kennzeichnet den aktiven Bereich. ÖFFNEN, UMBENENNEN, LÖSCHEN,
NEU und INFO wirken dort; KOPIEREN und VERSCHIEBEN übertragen den
gewählten Eintrag in den Ordner des anderen Bereichs. Tippe auf eine
Zeile, um sie auszuwählen und ihren Bereich zu aktivieren. Ein weiterer
Tipp auf die gewählte Zeile öffnet sie.

Unter der Registerkartenleiste liegt die Kopfzeile jedes Bereichs, bei
Körper-y 52 bis 100. Ihre 312px breite Pfadtaste führt einen Ordner höher.
Im Stammverzeichnis zeigt sie den Volumennamen oder `SD CARD` und hat
keine Funktion. VORIGE und NÄCHSTE (88 x 48px) erscheinen rechts, wenn
der Ordner mehr als 48 Einträge enthält:

![Die zweite Seite eines Ordners mit 120 Einträgen](img/de/files-paged.png)

Die Überschrift zählt die Einträge: `6 EINTRÄGE` oder bei mehreren
Seiten `EINTRÄGE 49 BIS 96 VON 120`. Zusätzlich zählt sie ausgeblendete
Einträge, etwa `+ 1 NICHT GELISTET`: Namen mit einem Punkt am Anfang
(`.DS_Store`, `._RCBENCH.LOG`) und Namen mit mehr als 63 Bytes. Ein Ordner
mit ausschließlich ausgeblendeten Einträgen ist nicht leer; LÖSCHEN lehnt
ihn daher ab.

Die Liste zeigt 4 Zeilen mit je 44px Höhe im Abstand von 48px. Ziehe an
der Liste oder ihrem 56px breiten Rollbalken, um zu scrollen. Zuerst
stehen Ordner, dann Dateien; beide Gruppen sind nach Namen sortiert.
Jede Zeile zeigt ein Symbol, den Namen und rechtsbündig die Größe
(`512B`, `14kB`, `7.0MB`, `8.00GB`; binäre Einheiten mit 1024 Bytes je
1kB). Unter dem Namen stehen Art und Zustand des Eintrags:

| Art | Eintrag |
|---|---|
| ORDNER | ein Ordner |
| AUFZEICHNUNG | eine CSV-Datei im Ordner Auto-Aufzeichnungen oder Testaufzeichnungen, und ein Lauf im Ordner eines Servos: `limit run_000.csv` in `Servos/KST_X10-0000A` |
| BERICHT | ein `.TXT`-Bericht in einem der beiden Aufzeichnungsordner, und der Bericht eines Laufs im Ordner eines Servos: `limit run_000.txt` |
| SERVODATEI | eine Datei in `BENCH/KST/CONF` |
| ESC-PROFIL | eine `.JSON`-Datei in `BENCH/ESC/CONF` |
| FEHLERPROTOKOLL | `BENCH/RCBENCH.LOG` und seine älteren und vorläufigen Kopien |
| CSV, JSON, TEXT | eine `.CSV`-, `.JSON`- oder `.TXT`-Datei anderswo |
| DATEI | jede andere Datei |

| Zustand | Bedeutung |
|---|---|
| FEST | ein vom Prüfstand verwendeter Ordner: die beiden Aufzeichnungsordner, `BENCH/ESC/CONF`, `BENCH/KST/CONF`, `BENCH/HITEC/CONF`, `BENCH/ESCW/CONF`, `BENCH/YGE/CONF`, `BENCH/PRINTER/CONF`, `BENCH/BALANCE`, `BENCH/SETUP`, `BENCH/LA` und ihre übergeordneten Ordner, darunter `BENCH` und `USER`. UMBENENNEN und VERSCHIEBEN sind gesperrt, weil der Inhalt dadurch vom erwarteten Pfad verschoben würde. NEU kann diese Ordner anlegen; LÖSCHEN kann einen leeren entfernen. Jeder Schreiber legt seinen Ordner vor dem Schreiben erneut an. Leser behandeln einen fehlenden Ordner wie auf einer neuen Karte |
| FEST | `Servos` und jeder Servo-Ordner darin, benannt nach der ID des Servos (`Servos/KST_X10-0000A`, in jeder Schreibung). UMBENENNEN, VERSCHIEBEN und LÖSCHEN sind gesperrt, LÖSCHEN auch bei einem leeren Ordner: Der Ordnername ist die ID auf dem Etikett des Servos, und der höchste ID-Ordner ist der Zähler der vergebenen IDs. Ein Ordner in `Servos`, der keine ID ist (`Servos/notes`), und jede Datei in einem Servo-Ordner sind nicht FEST |
| GESPERRT | die Vermerke der Programmierungen, `BENCH/KST/CONF/KST.TXT`, `BENCH/HITEC/CONF/HITEC.TXT` und `BENCH/ESCW/CONF/ESCW.TXT`, sowie ihre Dateien `KST.NEW`, `HITEC.NEW` und `ESCW.NEW` während des Schreibens. Nur INFO ist verfügbar |
| WIRD GESCHRIEBEN | eine im Logger offene Datei. Nur INFO ist verfügbar |

Das Fehlerprotokoll erlaubt KOPIEREN und LÖSCHEN nur bei bestehender
IOmcu-Verbindung und ohne ausstehenden Schreibzugriff auf das Protokoll.
Ohne Verbindung schreibt das Panel alle 5s hinein.

Backups der ESC-Signaldraht-Sitzung in `BENCH/ESCW/CONF` heißen etwa
`ESCW001-AM32.TXT`, nach dem Muster `ESCWnnn-<Firmware>.TXT`
([Namen der Backups](EscWire-de.md#namen-der-backups)). FILES kann jedes
davon löschen. Die eigene DATEIEN-Liste der Programmiersitzung schützt
Backups, die während dieser Sitzung gespeichert wurden.

Die Tastenzeile liegt bei Körper-y 388 bis 436 und endet auf der
Fußleiste des Bildschirms. Links steht AKTUALISIEREN (140 x 48px), wie auf
[Logs](#logs). Darauf folgen KOPIEREN, VERSCHIEBEN, UMBENENNEN, LÖSCHEN,
NEU, INFO und ÖFFNEN mit je 118 x 48px. ÖFFNEN steht am rechten Rand;
zwischen den Tasten liegen 6px.

Unter den Bereichen steht die Fußleiste `[FILES] [ ] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)).
OPTIONEN öffnet die Liste SD CARD von [Setup](#setup); deren Home-Feld
führt hierher zurück. Textbetrachter, Editor, Tastatur, INFO und die
Rückfragen nutzen den ganzen Körper und zeigen keine Fußleiste.

Die Beschriftungen verwenden die Schrift 10 x 20 mit mindestens 4px Rand
je Seite. AKTUALISIEREN belegt 130px, VERSCHIEBEN 110px. Nicht verfügbare
Tasten sind gedimmt. Ein Tipp darauf nennt den Grund im zweizeiligen
Meldungsfeld über der Tastenzeile, in der Schrift 12 x 24.

| Taste | Funktion |
|---|---|
| AKTUALISIEREN | prüft den Steckplatz, liest die aktuelle Seite jedes Bereichs neu und wählt dort den neuesten Lauf; siehe [AKTUALISIEREN](#aktualisieren) |
| KOPIEREN | kopiert die gewählte Datei in den Ordner des anderen Bereichs; Ordner können nicht kopiert werden |
| VERSCHIEBEN | verschiebt die gewählte Datei oder den gewählten Ordner in den anderen Bereich |
| UMBENENNEN | öffnet die Tastatur mit dem Namen des Eintrags |
| LÖSCHEN | fragt nach Bestätigung; mit der CSV-Datei eines Laufs wird auch ihr Bericht gelöscht, auch im Ordner eines Servos; ein Ordner muss leer sein; nichts im Ordner eines Modells, den ein abgebrochenes UMBENENNEN unter zwei Namen ließ; auch dessen UMBENENNEN und VERSCHIEBEN werden abgelehnt ([Die Dateien](Planes-de.md#die-dateien)) |
| NEU | bietet ORDNER oder TEXTDATEI an, danach die Tastatur für den Namen; eine neue Textdatei ist leer |
| INFO | zeigt Name, Ordner, Art, Größe oder Anzahl der Einträge, Zeit und Regel |
| ÖFFNEN | öffnet einen Ordner, eine erkannte Aufzeichnungs-CSV in LOGS oder eine andere Datei im Textbetrachter; dabei gelten die folgenden Grenzen |

Eine CSV-Datei, die LOGS in einem seiner drei Ordner (STAMM, USER, BENCH)
listet, öffnet sich auf der zugehörigen Registerkarte von [Logs](#logs):
eine Laufdatei des Prüfstands in der Grafik, jede andere CSV in der
Importansicht. Eine CSV in jedem anderen Ordner, dem Ordner eines Servos
oder einem mit NEU angelegten, öffnet sich in LOGS, aus diesem Ordner
gelesen: `servo run_nnn.csv` eines ARMED-Laufs auf der Registerkarte
BENCH, jede andere CSV auf USER. Eine Laufdatei des Prüfstands öffnet sich
auch dort in der Grafik, jede andere CSV in der Importansicht. Der Pfad
des Ordners hat bis zu 31 Zeichen, `USER/LOGS/` und ein Name von 21; eine
CSV in einem längeren Pfad öffnet sich im Textbetrachter. Überschreitet sie 2GiB minus 1 Byte, zeigt LOGS
stattdessen die Dateiliste mit dem Grund. Wurde die Karte seit dem
Einlesen der FILES-Liste getauscht, öffnet sich nichts. Die Meldung lautet
`Die Karte wurde entnommen oder getauscht. Tippe auf AKTUALISIEREN.`

Andere Dateien, auch Berichte, öffnen sich im
[Textbetrachter](#der-textbetrachter). Über 1MiB ist ÖFFNEN grau und meldet
`Über 1MB: zu groß. Lade die Datei über WLAN herunter.` Auch während der
Logger eine Datei schreibt, ist ÖFFNEN grau, mit einer Meldung wie
`ATEST012.TXT wird gerade geschrieben.` Die Vermerke der
Servoprogrammierung erlauben nur INFO.

KOPIEREN, VERSCHIEBEN, UMBENENNEN und NEU überschreiben keinen
vorhandenen Namen. Sie melden etwa `NOTES.TXT gibt es dort schon: Wähle einen anderen Namen.`
Eine Kopie wird zunächst mit angehängtem `.NEW` geschrieben und erst
nach Abschluss umbenannt. Ein Abbruch hinterlässt daher keine
unvollständige Datei unter dem endgültigen Namen.

Nach jeder Operation liest der Logger seine Ordner neu ein, bevor er die
nächste Datei anlegt. Der nächste Lauf erhält dadurch eine höhere Nummer
als jede Aufzeichnung, die in einen Aufzeichnungsordner kopiert oder
umbenannt wurde. KOPIEREN und VERSCHIEBEN lehnen das Ziel ab, wenn es dem
aktuellen Ordner des Eintrags entspricht oder innerhalb des zu
verschiebenden Ordners liegt:
`Beide Seiten zeigen diesen Ordner, oder das Ziel liegt darin.`

### Der Textbetrachter

![Der Bericht eines Servotests im Textbetrachter](img/de/files-view.png)

Der Textbetrachter öffnet Kartendateien schreibgeschützt über ÖFFNEN in
FILES oder Berichte über ÖFFNEN in [Logs](#logs). Das Home-Feld führt zu
den Dateibereichen zurück, wenn FILES ihn geöffnet hat, oder zurück zu
LOGS, wenn LOGS ihn geöffnet hat. Auch beim Verlassen von FILES schließt
der Betrachter, sofern der [Editor](#der-texteditor) keinen
ungespeicherten Text enthält.

Dateien dürfen bis zu 1MiB (1.048.576 Bytes) und 65.536 Zeilenenden
enthalten. Die Kartenaufgabe lädt die gesamte Datei in 16KiB-Blöcken,
während die Anzeige `Karte wird gelesen.` meldet.

Die Kopfzeile bei Körper-y 4 bis 52 zeigt Ordner und Dateinamen, Größe
und NUR LESEN. Namen über 44 Zeichen werden vorne mit `..` gekürzt.
Rechts nennt `ZEILE 23 VON 57` die oberste sichtbare Zeile und die
Gesamtzahl der Zeilen. Ein abschließendes Zeilenende erzeugt keine
zusätzliche Leerzeile.

Der Text belegt 1008 x 372px ab Körper-y 60: 18 Zeilen zu 92 Zeichen in
der Schrift 10 x 20, im Abstand von 20px. BEARBEITEN, die zweite Taste
der Fußzeile, öffnet den [Editor](#der-texteditor). KLEIN links schaltet
auf die Schrift 8 x 16 um: 22 Zeilen zu 115 Zeichen im Abstand von 16px,
etwa für die Stufentabelle eines Berichts. Die Taste heißt dann NORMAL.
Die Wahl gilt für alle Dateien bis zum nächsten Panel-Start.

![Derselbe Bericht mit KLEIN, auf seinem zweiten Bildschirm](img/de/files-view-small.png)

Lange Zeilen werden in der nächsten Bildschirmzeile fortgesetzt, links
mit `..` markiert. Ein Tabulator rückt zum nächsten Vielfachen von
8 Zeichen vor, höchstens bis zum Zeilenende. Ungültige UTF-8-Bytes,
Steuerzeichen und NUL-Bytes nach den ersten 4KiB erscheinen jeweils als
ein `?`. Zeichen, die in der Schrift fehlen, erscheinen ebenfalls als
`?`. Eine UTF-8-Byte-Order-Mark am Dateianfang wird ausgeblendet.

LF, CR LF und ein einzelnes CR beenden jeweils eine Zeile. Verwendet eine
Datei mehrere Formen, zeigt die Fußzeile `GEMISCHTE ZEILENENDEN`.

Ziehe auf dem Text, um je 20px eine Zeile zu scrollen (16px mit KLEIN),
gemessen ab dem Aufsetzen. Bewegungen bis 8px zählen nicht als Ziehen.
Beim Ziehen am 56px breiten Rollbalken liegt der Schieber unter dem
Finger. Der Balken umfasst alle Dateizeilen und ihre umbrochenen
Bildschirmzeilen, von der ersten bis zur letzten Anzeigeseite. Das gilt
auch, wenn die letzte Seite innerhalb einer umbrochenen Zeile beginnt.
Ein Tipp auf den Balken neben dem Schieber setzt ihn an diese Stelle.

SEITE HOCH und SEITE RUNTER (140 x 52px rechts in der Fußzeile) scrollen
um eine Anzeigeseite mit 18 oder 22 Zeilen. Am jeweiligen Ende ist die
entsprechende Taste grau; passt der gesamte Text auf die Anzeige, sind
beide grau.

Die Hervorhebung richtet sich nach der Dateiendung: `.TXT` verwendet
die Begriffe der Prüfstandsberichte, `.JSON` die JSON-Syntax und `.CSV`
die CSV-Syntax. Andere Dateien erscheinen als einfacher Text.

| Klasse | In einer `.TXT`-Datei | Farbe |
|---|---|---|
| Überschrift | Zeile 1 und eine Zeile in Großbuchstaben wie `AKTIVE EINSTELLUNGEN` | Akzent |
| Bezeichnung | `Ergebnis:` oder `Neutral =` vom Zeilenanfang, innerhalb von 24 Zeichen | gedimmt |
| OK | BESTANDEN des Berichts, in jeder Sprache | OK-Grün |
| FEHLER | NICHT BESTANDEN des Berichts, in jeder Sprache | Gefahr-Rot |
| WARNUNG | ABGEBROCHEN, NICHT MESSBAR, nicht gemessen, nicht geprüft, nicht ausgeführt, verkürzt, `--`, `[not loaded]` | Warnfarbe |
| Zahl mit Einheit | `6.00V`, `0.210A`, `400ms`, `333Hz` | Farbe der Einheit: V und mV Spannung, A und mA Strom, W Leistung, rpm und Hz Drehzahl, andere Türkis |
| Kommentar | `#` bis zum Zeilenende | blass |
| Register | `00: 1A 2B ...`, `checksum 9F3A77C1`, `journal=...` | gedimmt |

Die Hervorhebung erkennt die englischen und deutschen Begriffe der
Berichte. Ein deutscher Bericht behält daher seine Farben auf einem
englisch eingestellten Panel.

![Eine Servodatei des KST-Programmierers](img/de/files-view-kst.png)
![Ein ESC-Profil](img/de/files-view-json.png)

Kann der Betrachter eine Datei nicht anzeigen, nennt er den Grund.
Dazu gehören `Das ist keine Textdatei: Öffne sie am Computer.`,
`Mehr als 65536 Zeilen: Lade die Datei herunter.`, ein Wachstum über 1MiB seit dem
Einlesen der Liste oder ein Kartenfehler wie
`Die Karte wurde entnommen oder getauscht. Tippe auf AKTUALISIEREN.`
Eine leere Datei zeigt `Die Datei ist leer.`

Der Betrachter verwendet einen Dateipuffer mit 1MiB und einen
Zeilenindex mit 256KiB, beide im PSRAM (Pseudo-Static Random-Access
Memory). Die Dauer zum Lesen von 1MiB von einer Panel-Karte ist nicht
gemessen.

### Der Texteditor

![Eine Zeile in einen Bericht getippt, die Tastatur offen](img/de/files-edit.png)

BEARBEITEN wechselt vom Betrachter zum Editor und öffnet die Tastatur.
Änderungen betreffen zunächst den Text im Panel-Speicher; SPEICHERN
schreibt ihn auf die Karte. Das Textfeld zeigt 8 Zeilen (10 mit KLEIN)
auf 1008 x 170px ab Körper-y 60. Die Tastatur reicht von Körper-y 236
bis zum Alarmband: 4 Reihen mit 10 Tasten, je 93 x 56px groß und 6px
voneinander entfernt. Es gibt keine eigene Ziffernreihe; die Buchstaben
beginnen oben.

Die 3 Zeichenreihen haben vier Ebenen: Kleinbuchstaben, Großbuchstaben
(`ABC`) und zwei Symbolseiten. `123` links von DEL öffnet die erste
Symbolseite mit 0 bis 9 in der obersten Reihe und den 17 Zeichen
`- / : ; ( ) = # " _ . , ? ! ' [ ]`. Dort öffnet `#+=` links von Z die
zweite Seite mit den übrigen 15 Zeichen: `$ % & * + < > @ \ ^` und
`` ` { | } ~ ``. `abc` führt von beiden Seiten zurück zu den Buchstaben.
Für eine Ziffer brauchst du 2 Tipps: `123`, dann die Ziffer. DEL entfernt
das Zeichen vor dem Cursor.

Die unterste Reihe enthält ENTER (2 Tasten breit), LEERZEICHEN (4), `<-`
und `->` (je 1) und FERTIG (2). Eine Taste wirkt, wenn der Kontakt, der
sie gedrückt hat, über derselben Taste losgelassen wird. Ein zweiter
Kontakt wird ignoriert, solange der erste besteht. Die Tastatur gibt
ASCII ein (0x20 bis 0x7E); Ä Ö Ü ä ö ü ß können angezeigt, aber nicht
eingegeben werden.

Der Cursor ist ein 2px breiter Balken in Akzentfarbe vor der
Einfügeposition. Tippe auf den Text, um ihn an die nächstgelegene
Zeichenposition dieser Zeile zu setzen. Hinter dem Zeilenende steht er
am Zeilenende, unter der letzten Zeile am Textende. `<-` und `->` bewegen
ihn um ein Zeichen; CR LF zählt als ein Zeilenende. Nach jeder Taste
scrollt der Text nur so weit, dass die Cursorzeile sichtbar bleibt.

Die Kopfzeile zeigt BEARBEITUNG, wenn der Text der Datei auf der Karte
entspricht, GEÄNDERT und ein `*` in Cyan vor dem Namen bei Abweichungen, und `ZEILE 3 VON 59`
für die Cursorzeile.

ENTER fügt CR LF ein, wenn die erste Dateizeile mit CR LF endet, sonst
LF, auch bei einer leeren Datei. Die Grenzen des Betrachters gelten
auch im Editor. Würde eine Taste 1MiB überschreiten, wird nichts
eingefügt und die Kopfzeile zeigt `Der Text hat 1MB, mehr passt nicht: Lösche etwas davon.` Bei
65.536 Zeilenenden bleibt ENTER ohne Wirkung und meldet
`Mehr als 65536 Zeilen: Lade die Datei herunter.`

FERTIG oder das Home-Feld schließt die Tastatur. Die Fußzeile zeigt dann
links SPEICHERN, VERWERFEN und TASTATUR, rechts SEITE HOCH und SEITE RUNTER
und dazwischen eine dreizeilige Meldung in der Schrift 8 x 16. TASTATUR
öffnet die Tastatur erneut.

SETUP > PANEL > Tastaturtransparenz bietet AUS (Vorgabe), 25% und 50%.
Bei 25% oder 50% reicht das Textfeld wie im Betrachter unter der Tastatur
bis Körper-y 432. Die Zeilen 9 bis 18 (11 bis 22 mit KLEIN) scheinen
durch. Jedes Pixel einer Taste oder eines Zwischenraums besteht zu 25%
oder 50% aus dem dahinterliegenden Text und zum übrigen Anteil aus der
Tasten- oder Feldfarbe. Beschriftungen, die obere Haarlinie jeder Taste
und der Tastaturrahmen bleiben deckend.

Cursor, Tipps auf den Text und SEITE HOCH/SEITE RUNTER verwenden weiterhin
die 8 Zeilen über der Tastatur. Die Einstellung gilt nur für die
Editor-Tastatur. Die Tastaturen für Namen, Ordner, Suche und WLAN haben
eigene Textfelder und bleiben deckend. Werte über 50% stehen nicht zur
Wahl, weil die Tastenränder dann im Text verschwimmen würden.

![Eine KST-Datei mit einem Kommentar gespeichert: ihre Prüfsummenzeile ist weg](img/de/files-edit-kst.png)

SPEICHERN schreibt `<Name>.NEW` im Dateiordner, in 16KiB-Blöcken über
die Kartenaufgabe. Danach löscht es `<Name>` und benennt die neue Datei
entsprechend um. Die Meldung lautet `<Name> gespeichert.`, die Kopfzeile
zeigt die geschriebene Größe.

Während des Speicherns bleibt der Text unverändert: Tasten fügen nichts
ein, VERWERFEN und das Home-Feld warten. Bei einer offenen Rückfrage zum
Öffnen einer anderen Datei ist VERWERFEN grau. Nach erfolgreichem
Speichern schließt diese Rückfrage und die gewünschte Datei öffnet sich.
Schlägt das Speichern fehl, bleibt die Rückfrage mit aktivem VERWERFEN
offen. Ohne Änderungen ist SPEICHERN grau; ein Tipp darauf meldet
`Keine Änderungen zu speichern.`

SPEICHERN ist gesperrt, solange der Prüfstand ARMED ist, ein Lauf
aufgezeichnet wird oder der Logger die Datei schreibt. Die Meldung nennt
den Grund, etwa `Der Prüfstand ist ARMED, die Karte nur lesbar: erst DISARM.`; die
Änderungen bleiben erhalten. Wechselt der Prüfstand während des
Speicherns auf ARMED oder beginnt ein Lauf, stoppt das Speichern vor dem
nächsten Block, entfernt `.NEW` und lässt die Originaldatei unverändert.
Die Meldung lautet `Gestoppt, der Prüfstand ist ARMED: Tippe auf DISARM, dann starte neu.` oder
`Gestoppt, ein Lauf wird aufgezeichnet: Warte auf sein Ende, dann starte neu.`

Wird die Karte während des Speicherns entnommen, bleiben die Änderungen
ungespeichert. Es erscheint
`Nicht gespeichert, die Karte war entnommen oder getauscht: Öffne die Datei neu, die Änderungen gehen verloren.` Geschieht
dies zwischen dem Löschen der alten Datei und dem Umbenennen der neuen,
liegt der vollständige Text als `<Name>.NEW` vor, ohne Datei `<Name>`.
Stelle den Namen mit UMBENENNEN in FILES wieder her.

SPEICHERN ersetzt nur die ursprünglich geöffnete Datei. Der Editor
behält ihre CRC-32-Prüfsumme (Cyclic Redundancy Check) nach dem Laden und
jedem erfolgreichen Speichern. Sie dient auch als ETag der
[Datei-API](#die-datei-api) der WLAN-Seite. Vor dem Öffnen von `.NEW` liest
derselbe Speicherauftrag die Kartendatei erneut und berechnet ihre
Prüfsumme. Für 1MiB zu speichernden Text werden daher zuerst 1MiB gelesen;
die Dauer dieses Lesens ist nicht gemessen. Im Schritt, der die alte Datei
entfernt, vergleicht der Auftrag ihre Größe mit den summierten Bytes: Eine
inzwischen gewachsene Datei, etwa `BALANCE.CSV` mit einer Zeile, die eine
Lösung der Auswuchtung angehängt hat, gilt als geändert, bleibt bestehen,
und `.NEW` wird entfernt.

Wurde die Datei inzwischen geändert oder entfernt, etwa durch den
WLAN-Editor oder einen Upload ([Schreiben per Browser](#schreiben-per-browser)),
lehnt SPEICHERN den Schreibzugriff ab. Die Meldung lautet
`<Name> wurde seit dem Lesen auf der Karte geändert.` Der Dialog
UNGESPEICHERTE ÄNDERUNGEN zeigt
`<Name> wurde auf der Karte geändert. NEU LESEN verwirft deine ungespeicherten Änderungen.`
über ABBRECHEN, NEU LESEN und ÜBERSCHREIBEN mit je 208 x 56px.

ABBRECHEN erhält die Änderungen; ein erneutes SPEICHERN wird wieder
abgelehnt. NEU LESEN verwirft sie und lädt die Kartendatei in den
Betrachter. Halte ÜBERSCHREIBEN 2s lang. Früheres Loslassen schreibt
nichts und zeigt `Halte 2s, um zu überschreiben.` im Alarmband.
Wegrutschen von der Taste, das Home-Feld oder ein Wechsel auf ARMED
brechen das Halten ohne Schreibzugriff ab.

Vollständiges Halten erlaubt einen Speicherzugriff auf die Dateiversion,
die beim abgelehnten SPEICHERN gefunden wurde. Deren Prüfsumme ersetzt
vorübergehend die erwartete Prüfsumme des Editors. Der Speicherauftrag
vergleicht sie vor dem Öffnen von `.NEW` erneut. Jede weitere Änderung,
auch während des Haltens, führt zu einer neuen Ablehnung und öffnet den
Dialog mit der zuletzt ermittelten Prüfsumme. Eine entfernte Datei hat
keine Prüfsumme: ÜBERSCHREIBEN ist gedimmt, nimmt kein Halten an und legt
die Datei nicht erneut an.

Schlägt das Schreiben der Ersatzdatei fehl, bleiben Originaldatei und
ungespeicherte Änderungen erhalten. Erneutes SPEICHERN wird abgelehnt,
bis das Halten vollständig ist. Eine bereits offene Rückfrage zum
Öffnen einer anderen Datei bleibt nach diesem fehlgeschlagenen
Speichern offen.

Der Betrachter öffnet nur Dateien ohne NUL-Byte in den ersten 4kB.
SPEICHERN prüft dieselbe Bedingung. Verschiebt eine Bearbeitung ein
späteres NUL-Byte in diesen Bereich, bleibt der Text ungespeichert und
die Meldung lautet
`Nicht gespeichert: Der Text enthält ein Zeichen, das kein Text ist (NUL). Lösche es zuerst.`
VERWERFEN stellt die geladene Datei ohne erneute Prüfung wieder her.

Auch bei mehr als 1MiB oder 65.536 Zeilenenden bleibt der Text unverändert,
mit derselben Grenzmeldung wie bei einer abgelehnten Taste. Eine von
FILES geöffnete Datei hält beide Grenzen bereits ein.

Eine KST-Datei beginnt mit `KST servo configuration, format` und einer
Zahl. Hat die Servoprogrammierung sie geschrieben, enthält sie eine
Prüfsummenzeile. Beim Speichern einer bearbeiteten KST-Datei entfernt
der Editor alle Zeilen, die der Leser der Servoprogrammierung als
Prüfsummenzeile erkennt: Nach etwaigen Leerzeichen oder Tabulatoren
lautet das erste Wort `checksum`, unabhängig von Groß- und
Kleinschreibung, gefolgt von Leerzeichen, Tabulator, `:`, `=` oder
Zeilenende.

Die Meldung lautet
`Ohne Prüfsummenzeile gespeichert. Die Servoprogrammierung liest sie als bearbeitet.`
Die Servoprogrammierung liest danach die Wertzeilen als manuelle
Bearbeitung, ohne Prüfsummenvergleich ([Programmierer](#programmierer)).
Beim unveränderten Speichern bleibt die Prüfsumme erhalten. Dateien in
`BENCH/ESC/CONF` mit der Endung `.json` und Dateien in `BENCH/PRINTER/CONF`
mit der Endung `.prn` liest das Panel beim Start.
Nach ihrem Speichern erscheint
`Gespeichert. Das Panel liest die Datei beim nächsten Start.`

![Die Frage vor ungespeicherten Änderungen](img/de/files-edit-unsaved.png)

Bei ungespeicherten Änderungen öffnet VERWERFEN oder das Home-Feld bei
geschlossener Tastatur den Dialog UNGESPEICHERTE ÄNDERUNGEN. Er bietet
BLEIBEN und VERWERFEN mit je 300 x 56px. BLEIBEN oder das Home-Feld bei
offenem Dialog erhält die Änderungen.

Nach der Taste VERWERFEN stellt die Bestätigung VERWERFEN den Text auf
den geladenen oder zuletzt gespeicherten Stand zurück und lässt den
Editor offen. Nach dem Home-Feld stellt sie denselben Stand wieder her
und zeigt den Betrachter. Ein weiterer Tipp auf das Home-Feld führt dann
wie im Betrachter zu den Dateibereichen oder zu LOGS. Ohne Änderungen
wechselt das Home-Feld ohne Rückfrage zum Betrachter.

Auch ÖFFNEN aus LOGS oder FILES fragt nach, bevor es ungespeicherten Text
ersetzt. VERWERFEN öffnet die gewünschte Datei; BLEIBEN erhält die
Änderungen und bricht dieses ÖFFNEN ab.

STOP hält den Prüfstand an, ohne den Editor zu schließen oder dessen
Text zu verwerfen. Für SPEICHERN gelten weiterhin die oben beschriebenen
Sperren bei ARMED und laufender Aufzeichnung. Verlässt du FILES auf einem
anderen Weg, bleibt ein Editor mit ungespeicherten Änderungen erhalten.
Bei der Rückkehr zu FILES erscheint er wieder.

Einzelne Tasten lassen sich nicht rückgängig machen; VERWERFEN stellt
die ganze Datei wieder her. Dafür hält der Editor die geladene Datei in
einem zweiten 1MiB-Puffer im PSRAM. Der Vermerk der Servoprogrammierung
`BENCH/KST/CONF/KST.TXT` lässt sich nicht öffnen. Das Fehlerprotokoll
`BENCH/RCBENCH.LOG` öffnet sich mit grauem BEARBEITEN; ein Tipp darauf
nennt den Grund. Die vom Panel unterstützte Tippgeschwindigkeit ist
nicht gemessen.

### AKTUALISIEREN

AKTUALISIEREN prüft den Steckplatz und liest danach die aktuelle
Ordnerseite jedes Bereichs neu, einen Bereich nach dem anderen. Die
erste Seite beginnt beim ersten Ordnereintrag. Ein neuer Eintrag, der
vor den anderen einsortiert wird, etwa `ATEST001.CSV` neben
`SERVO`-Aufzeichnungen, erscheint dadurch dort. Spätere Seiten beginnen
bei ihrem eigenen ersten Eintrag, wie bei VORIGE und NÄCHSTE. Neue
Einträge vor dieser Stelle gehören auf eine frühere Seite.

Danach wählt AKTUALISIEREN in jedem Bereich die neueste Datei, den
zuletzt geschriebenen Lauf:

- Die neueste Datei ist die Laufaufzeichnung oder der Bericht mit der
  höchsten Laufnummer (`MOTOR043.CSV` vor `SERVO042.CSV`, `LIMIT044.TXT`
  vor beiden), wie LOGS Läufe ordnet. Die Einträge tragen kein Datum: das
  Panel stempelt 1980, bis NTP seine Uhr stellt; die Nummer im Namen ist
  daher das Alter. Ein Name mit Zusatz wie `MOTOR042_kv1200.CSV` zählt als
  Lauf 42.
- Ein Lauf und sein Bericht teilen eine Nummer. Gewählt wird der erste
  nach Namen: `ATEST042.CSV` vor `ATEST042.TXT`.
- Ordner und Dateien ohne Laufnummer werden nie gewählt. Ein Bereich,
  dessen Ordner keine Laufaufzeichnung und keinen Bericht enthält,
  behält seine Auswahl.
- Die Zeilen bleiben in Namensreihenfolge. Die Liste scrollt so wenig
  wie nötig, bis die gewählte Zeile sichtbar ist.
- Liegt die neueste Datei auf einer anderen Seite, erscheint diese Seite:
  die Seite, die VORIGE oder NÄCHSTE von der gezeigten Seite aus
  erreicht, Seiten 48 Einträge auseinander. Eine Seite, die vor dem
  ersten Ordnereintrag begänne, ist die erste Seite. Das Lesen dieser
  Seite kostet zwei weitere Durchläufe durch den Ordner.

Bei der Rückkehr zu FILES werden beide Bereiche wie bei AKTUALISIEREN neu
gelesen, ohne die neueste Datei zu wählen. Jeder behält seine Position:

- Stand der erste Ordnereintrag oben, steht wieder der erste oben,
  einschließlich eines neu hinzugefügten Eintrags.
- Andernfalls bleibt der bisherige oberste Eintrag oben. Wurde er
  entfernt, tritt der Eintrag an seiner sortierten Position an seine
  Stelle.
- Bei der Rückkehr zu FILES und bei AKTUALISIEREN in einem Ordner ohne
  Läufe bleibt der gewählte Eintrag gewählt, wenn er weiterhin auf der
  Seite liegt. Wurde er entfernt oder auf eine andere Seite verschoben, ist
  wie nach LÖSCHEN nichts gewählt. VERSCHIEBEN und UMBENENNEN wirken ohne
  Rückfrage; deshalb wird die Auswahl nie automatisch auf einen anderen
  Eintrag übertragen. Tippe, um erneut auszuwählen.
- Ein entfernter erster Seiteneintrag bestimmt weiterhin die Startposition
  der Seite; sie beginnt beim nächsten Eintrag. Bleibt ab dieser Stelle
  nichts übrig, erscheint die letzte Ordnerseite.
- Hat eine Seite weniger Zeilen als zuvor, zeigt sie ihre letzten
  4 Zeilen ohne leere Zeile darunter.
- Ein am Computer entfernter Ordner zeigt
  `Dieser Ordner ist nicht auf der Karte: Tippe auf AKTUALISIEREN.` ohne Zeilen. Die Pfadtaste
  führt aus ihm heraus.
- Ohne Karte zeigen beide Bereiche
  `Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.` Eine
  danach eingesetzte Karte gilt als neu; die Bereiche beginnen wieder
  im Stammverzeichnis und im Ordner Testaufzeichnungen.

Neue Einträge erscheinen in sortierter Reihenfolge. AKTUALISIEREN
wartet auf eine laufende Listenabfrage, INFO oder einen anderen Auftrag.
Die Kartenaufgabe bearbeitet jeweils eine Anfrage.

### Die Schreibsperre

FILES schreibt nur, solange der Prüfstand SAFE ist und keine
Aufzeichnungsdatei offen ist. Bei ARMED oder laufender Aufzeichnung sind
KOPIEREN, VERSCHIEBEN, UMBENENNEN, LÖSCHEN und NEU gedimmt. Die Meldung
lautet `Der Prüfstand ist ARMED, die Karte nur lesbar: erst DISARM.` oder
`Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.` Durchsehen,
Lesen von Dateien, INFO und AKTUALISIEREN bleiben verfügbar. Dabei gelten
weiterhin die normalen Beschränkungen für gesperrte Dateien und Dateien,
die gerade geschrieben werden.

![FILES, während der Prüfstand ARMED ist](img/de/files-armed.png)
![FILES, während ein Test aufgezeichnet wird](img/de/files-logging.png)

Wechselt der Prüfstand während des Kopierens auf ARMED oder beginnt
eine Aufzeichnung, stoppt die Kopie vor dem nächsten 16KiB-Block.
Die unvollständige Kopie wird entfernt; die Meldung lautet
`Gestoppt, der Prüfstand ist ARMED: Tippe auf DISARM, dann starte neu.` oder
`Gestoppt, ein Lauf wird aufgezeichnet: Warte auf sein Ende, dann starte neu.`

### Die Boxen

![Die Rückfrage zu LÖSCHEN](img/de/files-delete.png)

Der LÖSCHEN-Dialog ist 700 x 280px groß und bietet ABBRECHEN und LÖSCHEN
mit je 300 x 56px. Er nennt den gewählten Eintrag und seine Größe. Bei
der CSV-Datei eines Laufs nennt er auch den Bericht derselben Nummer,
wenn die aktuelle Seite ihn listet. In Ordnern mit mehr als 48 Einträgen
nennt er auch einen möglichen Bericht auf einer anderen Seite, weil die
aktuelle Seite dessen Vorhandensein nicht bestätigen kann. LÖSCHEN
entfernt den passenden Bericht immer, wenn er auf der Karte vorhanden ist.

![Eine laufende Kopie](img/de/files-copy.png)

Dauert Kopieren, Verschieben, Umbenennen, Löschen oder Anlegen länger
als 0,25s, erscheint ein Fortschrittsdialog. Beim Kopieren zeigt er einen
Balken sowie die kopierten und gesamten Bytes. ABBRECHEN stoppt vor dem
nächsten Block und meldet `Abgebrochen.`

![INFO zu einer Datei](img/de/files-info.png)
![INFO zu einem Ordner](img/de/files-info-folder.png)

INFO öffnet einen Dialog von 800 x 420px mit SCHLIESSEN (300 x 56px).
Für eine Datei zeigt er Name, Ordner, Art, Größe, Änderungszeit und Regel.
Für einen Ordner zeigt er Einträge, Gesamtgröße der direkt enthaltenen
Dateien, ausgeblendete Einträge, Änderungszeit und Regel.

Die Zeit stammt von der Karte und erscheint in der Zeitzone unter
SETUP > PANEL, etwa `2026-12-17 20:03`. Ein Zeitstempel aus dem Jahr 1980
erscheint als `nicht bekannt`: FAT (File Allocation Table) verwendet
dieses Jahr bei nicht gestellter Uhr, und das Panel gibt es nicht als
bekanntes Datum aus ([PANEL: Zeitzone und Uhr](#panel-zeitzone-und-uhr)).

![Die Auswahl von NEU](img/de/files-new.png)

NEU öffnet über der Taste eine Auswahl aus ORDNER und TEXTDATEI mit je
56px hohen Zeilen. Drücke außerhalb der Liste, um sie zu schließen.

### Die Tastatur für Namen

![Die Tastatur für eine neue Textdatei](img/de/files-name.png)

UMBENENNEN und NEU verwenden die [WLAN](#wlan)-Tastatur über den gesamten
Körper, 1008 x 488px mit Tasten von 93 x 72px. Namen dürfen bis zu 59
Bytes enthalten; Ä Ö Ü ä ö ü ß belegen je 2 Bytes. OK lehnt ungültige
Namen ab und nennt den Grund neben dem Titel: ein leerer Name
(`Gib einen Namen ein.`), eines der Zeichen `" * / : < > ? \ |`, ein
Leerzeichen oder Punkt am Anfang oder Ende oder ein Gerätename wie
`CON`, `NUL` oder `COM1`, allein oder vor einem Punkt. Ein abgelehnter
Name behält Text und Cursor. ABBRECHEN schließt die Tastatur ohne
Änderungen. LOG UMBENENNEN auf Motor & ESC öffnet dieselbe Tastatur für
das Label eines Laufs ([LOG UMBENENNEN](#log-umbenennen)).

![UMBENENNEN von NOTES.TXT, " 2" vor der Endung eingegeben](img/de/files-rename-cursor.png)

Die Tastatur schreibt an einem Cursor, einem 2px breiten Strich in der
Akzentfarbe vor dem Zeichen, an dem er steht.

| Teil | Verhalten |
| --- | --- |
| Start | UMBENENNEN einer Datei: vor dem letzten Punkt, in `NOTES.TXT` vor `.TXT`. UMBENENNEN eines Ordners, eines Namens ohne Punkt oder mit seinem einzigen Punkt vorn, und NEU: am Ende |
| Eine Taste | schreibt am Cursor. Eine Taste, die den Namen über 59 Bytes brächte, schreibt nichts, und der Cursor bleibt |
| DEL | entfernt das ganze Zeichen vor dem Cursor; am Anfang nichts |
| CLR | leert den Namen, der Cursor am Anfang |
| `<-` `->` | bewegen den Cursor um ein Zeichen; Ä oder ß ist ein Zeichen. An beiden Enden nichts |
| Ein Tippen ins Textfeld | setzt den Cursor in die Lücke zwischen zwei Zeichen, die dem Tippen am nächsten liegt, eine halbe Zelle zu jeder Seite; rechts vom Text ans Ende |
| Ein langer Name | das Feld zeigt 48 Zeichen in 20 x 36. Ein längerer Name zeigt den Teil um den Cursor; der Teil rückt nur so weit, wie der Cursor es braucht, und zurück zum Anfang, solange das Feld nach dem Namen Platz hat |
| Untere Reihe | LEERZEICHEN 3 Spalten, CLR, `<-` und `->` je 1, ABBRECHEN und OK je 2 |

Jede Worttaste steht auf Englisch und auf Deutsch in 20 x 36:
`ABBRECHEN` braucht 188px der 192px von 2 Spalten.

### Keine Karte

![FILES ohne Karte](img/de/files-nocard.png)

Ohne Karte zeigen beide Bereiche
`Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.` Alle
Tasten außer AKTUALISIEREN sind gedimmt. Die nächste Anfrage oder
AKTUALISIEREN erkennt eine entnommene oder getauschte Karte. Beide
Bereiche kehren dann zum Stammverzeichnis und zum Ordner
Testaufzeichnungen der Karte im Steckplatz zurück.

### Die Kartenaufgabe

FILES übergibt alle Kartenzugriffe an die Aufgabe `cardjob`: Ordnerlisten,
INFO und Dateioperationen. Die Aufgabe startet bei der ersten Anfrage von
FILES mit Priorität 1 auf Kern 0, einem Stack von 6656B und einem
16KiB-Kopierpuffer im internen RAM. Die Anzeige wird weiter gezeichnet,
während die Karte arbeitet.

Nach jeder Kopie protokolliert das Panel deren Rate auf der Konsole:
`files: copy of <bytes>B in <time>ms: <rate>kB/s, done; cardjob stack <bytes>B unused`.
Eine abgebrochene Kopie meldet `not done`. Die Rate auf einer Karte ist
nicht gemessen.

## WLAN

![WI-FI, kein Heimnetz gespeichert](img/de/wifi.png)

WI-FI stellt zwei Browserfunktionen bereit: Dateien auf der Karte herunterladen
und im Rahmen von [Schreiben per Browser](#schreiben-per-browser) ändern sowie
ein Panel-Firmware-Image hochladen. Öffne den Bildschirm über seine Kachel auf
[SETUP](#setup), die Taste WI-FI auf [LOGS](#logs) oder die Taste auf
[UPDATES](#updates). Das Home-Feld führt zum Ausgangsbildschirm zurück.
Dasselbe gilt für SCHLIESSEN auf PANEL UPDATE, wenn die Installation eines
Uploads fehlschlägt. Über der
Netzwerkliste oder einer Tastatur führt das Home-Feld wie ABBRECHEN zunächst
eine Ebene zurück: von der Tastatur zur Liste, ohne die Eingabe zu übernehmen,
und von der Liste zu den Tasten. Bei der Rückfrage zu einem
hochgeladenen Image wirkt das Home-Feld wie ABBRECHEN: Es verwirft das Image
und schließt auch eine darunter geöffnete Liste oder Tastatur. WI-FI bleibt
geöffnet. Ein zweites Tippen, solange das Image noch da ist,
verlässt den Bildschirm. Der Funk läuft nur, solange dieser Bildschirm offen ist,
und für die Release-Suche und den Download unter [Updates](#updates). Er
ist bei jedem Start des Panels aus und geht aus, wenn der Bildschirm
verlassen wird, bevor eine Installation den Flash schreibt und nach 10min ohne
Anfrage. Beim Verlassen enden auch eine bestehende Browserverbindung und ein laufender
Upload. Das Öffnen des Bildschirms allein schaltet das WLAN nicht ein.

Jede Ansicht von WI-FI endet 4px über dem Alarmband, bei Körper-y 492,
damit ein Alarm keine Taste verdeckt. Zeilen, Tasten und Tastaturtasten
sind 48px hoch oder höher.

| Ansicht | Aufbau |
| --- | --- |
| Funk aus | ab Körper-y 16 sieben Tasten von 460 x 60px (69,0 x 9,0mm), 8px Abstand, links; rechts eine Karte von 524px mit Zeilen von 49 Zeichen in 10 x 20, 24px Abstand |
| Funk an | ab Körper-y 16 Zeilen von 56px: die Bezeichnung in 10 x 20 auf 240px, der Wert in 20 x 36 auf 740px, wo ein Netzwerkname von 32 Zeichen 640px braucht; die Zeilen darunter in 12 x 24, 28px Abstand; WLAN AUS 460 x 60px ab Körper-y 424, und mit Schreiben per Browser HALTEN die Taste des Schreibens gleich groß daneben ab Körper-x 548 |
| Netzwerkliste | zwei Spalten mit je acht Zeilen von 492 x 48px, 52px Abstand: der Name in 12 x 24 (32 Zeichen sind 384px), das Signal in 10 x 20; AKTUALISIEREN, VERSTECKTES NETZWERK und ABBRECHEN je 328 x 56px |
| Frage zu einem Image | eine Karte von 1008 x 484px: Titel und Versionen in 20 x 36, die Sätze in 12 x 24, umbrochen bei 80 Zeichen; ABBRECHEN und 2s HALTEN ZUM INSTALLIEREN 460 x 72px |
| Tastatur | 1008 x 484px, Tasten von 93 x 71px ([Tastatur](#tastenfeld-tastatur-und-die-gemeinsamen-bedienelemente)) |

Das WLAN startet nur, wenn der Prüfstand SAFE ist, der Netzteilausgang und
PROG 5V aus sind, kein Aufzeichnungslauf offen ist und kein Update des IOmcu
oder des C6-Funks läuft. Andernfalls sind die Starttasten grau.
Die Karte nennt die fehlende Bedingung:

![Der Funk darf nicht starten](img/de/wifi-blocked.png)

Das WLAN schaltet sich beim Wechsel auf ARMED, bei STOP, beim Einschalten
des Netzteilausgangs oder von PROG 5V, beim Beginn eines Aufzeichnungslaufs,
beim Start eines Updates des IOmcu oder des C6-Funks, nach 10min ohne
Anfrage oder nach 16 falschen Zugangscodes aus. Die Karte nennt den Grund: `WLAN ausgeschaltet: Prüfstand ARMED.`, `WLAN ausgeschaltet: STOP.`,
`WLAN ausgeschaltet: Eine Versorgung ging an.`, `WLAN ausgeschaltet: Aufzeichnungslauf gestartet.`,
`WLAN nach 10min ohne Anfrage ausgeschaltet.`,
`WLAN ist nach 16 falschen Zugangscodes aus. Schalte es wieder ein.`,
`WLAN ausgeschaltet: Update von IOmcu oder C6-Funk.`,
`WLAN konnte nicht starten. Versuche es neu oder starte das Panel neu.` oder
`WLAN konnte nicht starten, zu wenig Speicher ist frei. Starte das Panel neu.` Ein
STOP oder ein Schalten auf ARMED verwirft auch ein hochgeladenes Image, das
am Panel wartet. Solange der Funk läuft, laufen der Link zum IOmcu und
der Heartbeat wie auf jedem anderen Bildschirm.

Ließ sich das WLAN beim Start nicht einrichten (kein Speicher für seine
Sperre oder seine Puffer), sind alle Tasten grau, und die Karte sagt
`WLAN startete nicht mit dem Panel. Starte das Panel neu. Bleibt es so, melde es.` Der Rest des Panels läuft wie ohne WLAN.

### WLAN-HOTSPOT

WLAN-HOTSPOT startet das eigene Netz des Panels. Der Bildschirm zeigt die
Zugangsdaten für dein Telefon oder deinen Rechner:

![Der Access Point läuft](img/de/wifi-ap.png)

| | |
| --- | --- |
| Band und Kanal | 2,4GHz, Kanal 6 (`WIFI_ACCESS_AP_CHANNEL`) |
| Sicherheit | WPA2 (Wi-Fi Protected Access 2) Personal |
| Netzname | `rcbench-` und 4 Hex-Ziffern der MAC-Adresse (Media Access Control) des Panels, `rcbench-3F7A` |
| Passwort | ZUFALL: 8 Zeichen, bei jedem Start neu, aus `abcdefghjkmnpqrstuvwxyz23456789` (kein 0, 1, i, l oder o). Fest: die 8 bis 63 Zeichen von [HOTSPOT-PASSWORT](#hotspot-passwort-und-zugangscode) |
| Clients | 1 gleichzeitig |
| IP-Adresse | `http://192.168.4.1/` |
| Reichweite | nicht gemessen |

1. LOGS > WI-FI > WLAN-HOTSPOT.
2. Verbinde dein Telefon oder deinen Rechner mit dem angezeigten Netz.
   Verwende das Passwort auf dem Bildschirm.
3. Öffne `http://192.168.4.1/` und gib den angezeigten Zugangscode ein.

### HOTSPOT-PASSWORT und ZUGANGSCODE

![HOTSPOT-PASSWORT fest, ZUGANGSCODE Zufall](img/de/wifi-kept-buttons.png)
![Die Ansicht eines Werts auf Zufall](img/de/wifi-kept-pass.png)
![Die Ansicht eines festen Werts](img/de/wifi-kept-pass-set.png)
![Die Ansicht des Zugangscodes](img/de/wifi-kept-code.png)

HOTSPOT-PASSWORT legt das Passwort für das Netz von WLAN-HOTSPOT fest.
ZUGANGSCODE legt den Code für die Browserseite fest. Beide Werte können auf
ZUFALL stehen, der Vorgabe, oder fest eingegeben sein. Feste Werte bleiben
über Neustarts erhalten. Bei ausgeschaltetem WLAN zeigen die beiden Tasten
`HOTSPOT-PASSWORT: ZUFALL` oder `HOTSPOT-PASSWORT: FEST`, `ZUGANGSCODE: ZUFALL` oder
`ZUGANGSCODE: FEST`. Sie lassen sich in jedem Zustand des Prüfstands bedienen,
weil sie keine Funkaktion auslösen.

| Teil | Wert |
| --- | --- |
| Wert | 8 bis 63 Zeichen, 0x20 bis 0x7E: Buchstaben, Ziffern, Leerzeichen und Satzzeichen. Die Passphrase von WPA2 Personal nimmt denselben Bereich |
| WERT EINGEBEN | die WLAN-Tastatur: Ihre drei Ebenen tippen nur diesen Bereich, und ein 64. Zeichen nimmt sie nicht an |
| 7 Zeichen oder weniger | OK wird abgelehnt, mit `Gib mindestens 8 Zeichen ein.` in der Titelzeile der Tastatur |
| ZURÜCK AUF ZUFALL | ein Tippen, keine Eingabe, grau, solange der Wert ZUFALL ist |
| Wann es gilt | beim nächsten Start des Funks. Der Bildschirm sagt es: `Eine Änderung gilt ab dem nächsten WLAN-Start.` |
| Anzeige | in seiner eigenen Ansicht und bei laufendem Funk in den Zeilen, im Klartext wie ein Zufallspasswort. Die Tastatur maskiert ihn bis ANZEIGEN |
| Zeilen mit langem Wert | 20 x 36 für bis zu 37 Zeichen, 10 x 20 für bis zu 63. Die Ansicht nutzt 20 x 36 für bis zu 48 Zeichen, 12 x 24 für bis zu 63 |
| Gespeichert in | NVS, Namensraum `wifi`, Schlüssel `ap_pass` und `web_code`. Fehlt ein Schlüssel, gilt ZUFALL. Einstellungen eines Builds ohne diese Schlüssel behalten ihr Netz und ihren Schalterzustand. Ein ungültiger gespeicherter Wert wird ebenfalls als ZUFALL geladen |
| HEIMNETZ LÖSCHEN | behält beide Werte |
| Wiederherstellung | jede Ansicht zeigt ihren Wert am Panel, und ZURÜCK AUF ZUFALL braucht keinen Browser, in jedem Zustand des Prüfstands |

Die Änderung gilt ab dem nächsten WLAN-Start. Die Bedienelemente sind nur
bei ausgeschaltetem WLAN verfügbar, wenn keine Sitzung offen ist. Eine mit
dem alten Code geöffnete Sitzung kann die Änderung daher nicht überdauern:
Beim nächsten Start werden Cookies und Eingaben nur mit dem neuen Code verglichen.

Feste Werte werden weder protokolliert noch auf der Konsole oder in einer
Datei ausgegeben. Auch Antworten der Seite und der Datei-API enthalten sie nicht.
`tools/check_wifi_secrets.py` lässt den CI-Lauf scheitern, wenn ein Log-Aufruf
einen solchen Wert ausgibt oder der Wert außerhalb der dafür vorgesehenen
Quelldateien verwendet wird. Die Sicherung der Einstellungen lässt diese Werte aus ([Die Sicherung der Einstellungen](#sd-card-die-sicherung-der-einstellungen)). Die
Screenshot-Ablehnung oben deckt den einen Weg ab, auf dem ein Bild eines Werts
auf die Karte käme.

### Heimnetz

Das Panel kann sich auch mit einem vorhandenen Netz verbinden: WPA2 oder
WPA3 (Wi-Fi Protected Access 3) Personal. Enterprise-Netze und offene Netze
werden nicht angeboten.

HEIMNETZ WÄHLEN sucht höchstens 10s lang und zeigt bis zu 16 Netze mit ihrer
Signalstärke in dBm, das stärkste zuerst. Netze ohne Namen, offene Netze und
Enterprise-Netze fehlen in der Liste. Ein Netz mit mehreren Access Points
erscheint nur einmal.

![Suche](img/de/wifi-scanning.png)
![Die gefundenen Netze](img/de/wifi-scan.png)

Ein Tippen auf ein Netz öffnet die Tastatur für sein Passwort.
VERSTECKTES NETZWERK öffnet sie für den Namen eines Netzes, das sich nicht
ankündigt, und danach für das Passwort. AKTUALISIEREN sucht erneut; ABBRECHEN
geht zurück.

`Kein WPA2- oder WPA3-Netzwerk gefunden. Gehe näher, tippe auf AKTUALISIEREN.` bedeutet, dass die abgeschlossene
Suche kein geeignetes Netz gefunden hat. Meldet das Funkmodul eine
fehlgeschlagene Suche, wird sie wiederholt: höchstens 3 Suchen
(`WA_SCAN_TRIES`) innerhalb derselben 10s. Scheitert jede, lehnt das Funkmodul die Suche ab oder endet
sie nicht in den 10s, steht an der Stelle der Liste
`WLAN konnte nicht starten. Versuche es neu oder starte das Panel neu.`; ein STOP, ein Wechsel nach ARMED, der
eingeschaltete Netzteilausgang oder ein geöffneter Aufzeichnungslauf
hinterlässt dort seine eigene Zeile. AKTUALISIEREN versucht es erneut.
HEIMNETZ WÄHLEN ist nur bei ausgeschaltetem WLAN verfügbar. Bei laufendem
Access Point oder verbundenem Panel bietet der Bildschirm zunächst WLAN AUS an.

![Der Netzname](img/de/wifi-key-ssid.png)
![Kleinbuchstaben](img/de/wifi-key-lower.png)
![ABC: Großbuchstaben](img/de/wifi-key-upper.png)
![#+=: Zeichen](img/de/wifi-key-marks.png)

Die Tastatur hat drei Ebenen desselben Rasters: Kleinbuchstaben, `ABC` für
Großbuchstaben, `#+=` für die 32 druckbaren Zeichen von ASCII (American
Standard Code for Information Interchange), die keine Buchstaben oder
Ziffern sind. Jedes der 95 druckbaren ASCII-Zeichen liegt einmal auf einer
Ebene; LEERZEICHEN ist die breite Taste. Die Tastatur deckt den Körper über
dem Alarmband, 1008 x 484px, mit Tasten von 93 x 71px
([Tastenfeld, Tastatur und die gemeinsamen Bedienelemente](#tastenfeld-tastatur-und-die-gemeinsamen-bedienelemente)).
Ein Name hat 1 bis 32 Bytes. Bei einem leeren Namen lässt OK die Tastatur
offen und zeigt `Gib einen Netzwerknamen ein.` Ein Passwort hat 8 bis 63
Zeichen, wie bei WPA2 und WPA3 Personal. Das 64. Zeichen wird abgewiesen;
bei weniger als 8 Zeichen zeigt OK einen Hinweis.

![Das Passwort, verborgen](img/de/wifi-key-pass.png)
![ANZEIGEN](img/de/wifi-key-shown.png)
![Weniger als 8 Zeichen](img/de/wifi-key-short.png)

Das Passwort wird zunächst durch `*` maskiert. ANZEIGEN macht es lesbar,
VERBERGEN maskiert es wieder. OK speichert Name und Passwort im NVS
(Non-Volatile Storage). Danach bietet der Bildschirm MIT HEIMNETZ VERBINDEN an.

![Ein Heimnetz ist gespeichert](img/de/wifi-home.png)

![Verbinden](img/de/wifi-joining.png)
![Verbunden](img/de/wifi-joined.png)

Bei bestehender Verbindung zeigt der Bildschirm das Netz, die Adresse des
Panels und seinen Namen, `http://rcbench-3F7A.local/`, mit denselben
4 Hex-Ziffern wie der Name des Access Points. Der Name antwortet über mDNS (Multicast Domain Name
System) auf Rechnern, die `.local`-Namen auflösen; welche Telefone das tun,
ist nicht gemessen. Die Adresse funktioniert auf jedem. Startet der Namensdienst nicht
(keine Task, kein Socket, keine Multicast-Gruppe), folgen noch 3 Versuche im
Abstand von 5s (`WA_MDNS_RETRIES`, `WA_MDNS_RETRY_MS`). Danach bleibt der Name
bis zum nächsten Verbindungsaufbau unerreichbar; die Adresse funktioniert weiter.

Scheitert der Verbindungsaufbau, zeigt der Bildschirm den Grund und bietet
WLAN-HOTSPOT an. Dafür ist kein Heimnetz erforderlich:

| Zeile auf der Karte | Bedingung |
| --- | --- |
| `Nicht verbunden: Das Passwort ist falsch. Gib es neu ein.` | 3 Abbrüche der Authentifizierung in Folge innerhalb 20s (`WA_AUTH_TRIES`): Schlüssel abgelehnt, MIC-Fehler (Message Integrity Code) oder Schlüssel-Handshake ohne Antwort in der Zeit; oder keine Verbindung innerhalb 20s (`WA_JOIN_MS`) mit einem Abbruch der Authentifizierung als letztem Abbruch |
| `Nicht verbunden: Das Netzwerk wurde nicht gefunden. Gehe näher an den Router.` | keine Verbindung innerhalb 20s (`WA_JOIN_MS`), und der letzte Abbruch von anderer Art oder keiner |
| `Nicht verbunden: Der Router gab in 15s keine Adresse. Starte den Router neu.` | verbunden, aber keine Adresse per DHCP (Dynamic Host Configuration Protocol) innerhalb 15s (`WA_ADDRESS_MS`) |
| `Das Heimnetz ging verloren. Gehe näher an den Router, verbinde neu.` | verbunden, dann hat das Netz das Panel getrennt |

Nach einem Abbruch während des Verbindungsaufbaus folgt ein neuer Versuch.
Ein einzelner Authentifizierungsfehler beendet den Aufbau nicht: ESP-IDF
meldet ein falsches Passwort und einen verspäteten Schlüssel-Handshake mit
denselben Gründen, 15 und 204. Auch bei richtigem Passwort kann die Antwort
zu spät kommen, wenn Panel oder Router beschäftigt sind. Jeder andere Abbruch setzt die
Zählung auf 0 zurück. Jeder Abbruch steht als eine Zeile mit seiner
Grundnummer im seriellen Log (`wifi_err_reason_t` von ESP-IDF).

HEIMNETZ LÖSCHEN löscht Name und Passwort aus dem NVS und schaltet den
Zugangscode wieder ein. Die Werte von HOTSPOT-PASSWORT und ZUGANGSCODE bleiben
erhalten; ihre eigenen Ansichten bieten ZURÜCK AUF ZUFALL an.

Änderungen am gespeicherten Netz, HEIMNETZ LÖSCHEN und der Zugangscode-Schalter
wirken sofort. Sie werden im nächsten Frame, der Flash-Schreiben erlaubt,
im NVS gespeichert. Nach einem fehlgeschlagenen Schreiben folgen noch
3 Versuche im Abstand von 10s (`WA_PENDING_RETRIES`, `WA_PENDING_RETRY_MS`),
und die Karte sagt `Nicht gespeichert: Der Speicher des Panels nahm es nicht an. Versuche es neu. Die nächste Änderung speichert auch diese.`, bis eines gelingt. Die Änderung gilt in jedem
Fall bis zum Neustart des Panels; nur ein gelungenes Schreiben überdauert
ihn.

Aktuelle Einschränkungen:

- Der NVS ist nicht verschlüsselt. Das Passwort des Heimnetzes, ein festes
  HOTSPOT-PASSWORT und ein fester ZUGANGSCODE liegen im Klartext im Flash des
  Panels, wo sie jeder liest, der den Flash über USB (Universal Serial Bus)
  ausliest.
- Die Seite ist einfaches HTTP (Hypertext Transfer Protocol). Im Heimnetz
  gehen der Zugangscode und jede Datei unverschlüsselt durchs Netz. Der
  Bildschirm sagt es, solange das Panel verbunden ist.
- Ein hochgeladenes Image ohne gültige Release-Signatur lässt sich ebenfalls
  installieren. Die Rückfrage nennt die fehlende oder falsche Signatur
  ([Die Release-Signatur](#die-release-signatur)); jedes Image, das als
  `rcbench-panel` für den ESP32-P4 gebaut ist, wird nach 2s Halten
  installiert, und im Heimnetz kann ein Gerät zwischen Browser und Panel
  das Image unterwegs austauschen. Das
  IOmcu-Image, das ein Panel-Image mitbringt, kommt mit und wird dem
  IOmcu beim nächsten Link-up angeboten.
- Ein Gerät, das den Verkehr im Heimnetz mitliest, kann einen eigenen
  Schreibzugriff senden, solange Schreiben erlaubt ist: Zugangscode und
  Header gehen im Klartext.
- Der Editor des Browsers speichert eine Datei mit gemischten
  Zeilenenden mit LF; der Editor von FILES am Panel behält sie.
- Außer für Release-Suche und Download ist das Panel nur verbunden,
  solange dieser Bildschirm offen ist. Eine dauerhafte Verbindung bei
  einem Prüfstand in SAFE ist nicht implementiert.
- Die Seite kommt langsam an. In einem Heimnetz brauchte die Seite, 18,9kB
  mit ihrer Kartenliste, 4,54s, etwa 4,2kB/s, gegen 688-757kB/s eines
  Downloads. Die Ursache ist nicht gemessen. Die Seite mit der
  Dateiverwaltung hat 67.601 Bytes auf Englisch mit leerer Karte und keine
  Kartenliste; ihre Zeit ist nicht gemessen.

### Der Zugangscode

Bei eingeschaltetem Zugangscode fragt die Seite nach dem angezeigten Code,
bevor sie Dateien auflistet oder einen Upload annimmt. Der Browser behält ihn
für die Sitzung. Nach 16 falschen Codes schaltet sich das WLAN aus; das gilt
auch bei einem festen Code.

| Ein falscher Code | Zählt zu den 16 |
| --- | --- |
| In der Eingabe (`POST /code`) | jedes Mal, auch derselbe Wert noch einmal |
| Im Cookie, ein für diese Sitzung neuer Wert | einmal |
| Im Cookie, einer der letzten 4 Werte | nein. Die Anfrage bekommt das Formular oder die 403, und sonst ändert sich nichts |

Ein vor der Codeänderung geöffneter Tab oder mehrere Anfragen derselben Seite
können das WLAN damit nicht allein ausschalten: 100 Anfragen mit demselben
alten Cookie zählen 1. Eine Wiederholung verrät beim Raten nichts Neues,
und 16 verschiedene Werte schalten den Funk weiterhin aus. Gespeichert werden 4
Hashes von je 8 Bytes, berechnet mit SHA-256 und 16 zufälligen Bytes als
Schlüssel (`WA_STALE_KEPT`, `WA_STALE_KEY`), keine Codewerte. Ein geratener Wert lässt sich
nicht so wählen, dass er einen Hash trifft, denn der Schlüssel entsteht bei jedem
Start des Funks neu. Dieser Start leert den Speicher und die Zählung. Ein
richtiger Code in Cookie oder Eingabe wird über das ganze Feld in konstanter Zeit
verglichen, was auch immer der Speicher hält.

Aktuelle Einschränkung: Mehr als 4 verschiedene alte Cookies zugleich, etwa von 5
Browsern mit je einem eigenen, verdrängen einander, und jedes zählt wieder, wenn
es zurückkommt.

Mit ZUGANGSCODE auf ZUFALL, der Vorgabe, hat der Code 8 Zeichen und entsteht bei
jedem Start des Funks neu; ein Code aus einer früheren Sitzung öffnet nichts.

Ein fester ZUGANGSCODE hat 8 bis 63 Zeichen und bleibt über Sitzungen hinweg
gültig. Ein Browser, der ihn gespeichert hat, und jeder, der ihn kennt, kann
damit spätere Sitzungen öffnen. Eine Änderung ersetzt ihn beim nächsten
WLAN-Start. In einem Heimnetz geht er bei jeder Anfrage über
einfaches HTTP unverschlüsselt durchs Netz, im Cookie, wie ein Zufallscode, und
ein dort mitgelesener Wert bleibt gültig, bis er geändert wird, wo ein Zufallscode
mit der Sitzung endet. 16 falsche Codes beenden eine Funk-Sitzung; die Zählung
beginnt bei der nächsten neu.

Das Cookie trägt den Code prozentkodiert (`wa_code_cookie()`): höchstens 189
Bytes, wenn bei einem Code von 63 Zeichen jedes kodiert werden muss.

Der Schalter ZUGANGSCODE gilt für Hotspot und Heimnetz. Er ist auf einem
Panel ohne gespeicherte Werte und nach HEIMNETZ LÖSCHEN eingeschaltet; sein
Zustand wird im NVS gespeichert. Ist er ausgeschaltet, listet die Seite
Dateien auf, sendet sie und nimmt Uploads ohne Code an. Der Bildschirm zeigt
`Zugangscode aus. Jedes Gerät im Netzwerk kann die Seite öffnen.` Ein Upload
installiert trotzdem erst nach 2s Halten am Panel.

Vor der Codeprüfung wird jede Anfrage wie folgt geprüft, unabhängig vom
Zugangscode-Schalter (`shared/webaccess/include/wa_guard.h`):

| Prüfung | Abgelehnt mit |
| --- | --- |
| Der `Host`-Header nennt das Panel: `rcbench-3F7A.local`, `rcbench-3F7A` oder die Adresse, mit der sich der Browser verbunden hat (`192.168.4.1` als Access Point), in beliebiger Groß- und Kleinschreibung, ohne Port oder mit Port 80. Eine IPv6-Adresse wird abgelehnt. | 421 Misdirected Request |
| Eine Anfrage nach der Seite, einer Datei, dem ZIP oder der Datei-API hat keinen Body. | 400 Bad Request |
| Eine Code-Eingabe hat höchstens 200 Bytes Body, ein PUT der Datei-API höchstens 1.048.576 und ein Formular der Datei-API höchstens 1.024. | 413 Content Too Large |
| Code-Eingabe, Upload und jeder Schreibzugriff der Datei-API tragen einen `Origin`-Header aus `http://` und einem der Namen oben; ohne `Origin` einen `Referer`, der so beginnt. Keiner der beiden, `Origin: null` und jede andere Seite werden abgelehnt. | 403 Forbidden |
| Ein Upload und jeder Schreibzugriff der Datei-API tragen den Header `X-Rcbench-Upload: 1`, den das Skript der Seite selbst sendet. | 403 Forbidden |

Eine andere Webseite im selben Browser erreicht die Karte damit nicht
unter einem eigenen DNS-Namen (Domain Name System), sendet keine Codes, die
zu den 16 zählen, sendet kein Image und ändert die Karte nicht. Ein Browser sendet einen solchen eigenen
Header an eine andere Seite erst nach deren Zustimmung. Das Panel erteilt
diese Zustimmung nicht. Eine abgelehnte Anfrage
wird beantwortet, bevor ihr Body gelesen ist, und die Verbindung schließt
mit der Antwort. Weitere Daten des Clients werden gelesen und verworfen, bis der Body endet,
der Client schließt, 2s lang kein Byte eintrifft oder 10s vergangen sind.
So kann der Client die Antwort vor dem Verbindungsende lesen: Ungelesene
Bytes würden beim Schließen einen Verbindungsreset auslösen und die Antwort
verwerfen. Ein Body, der nach 10s noch ankommt, endet mit diesem
Zurücksetzen; 1MiB in 10s sind 105kB/s. Die Datei-API beantwortet die 421,
die 413, die 403 und die
400 in JSON wie ihre anderen Ablehnungen, mit `HOST`, `TOO_LARGE`,
`FORM_TOO_LARGE`, `ORIGIN` und `BODY` ([die Datei-API](#die-datei-api)); die
Seite, `/card/` und die ZIP-Datei beantworten sie ohne Body.

### Schreiben per Browser

![Schreiben per Browser HALTEN, vor dem Halten](img/de/wifi-writes-hold.png)
![Nach dem Halten, drei Schreibvorgänge](img/de/wifi-writes-allowed.png)

SETUP > SD CARD > Schreiben per Browser legt fest, was ein Browser braucht,
um die Karte über die Seite zu ändern: HOCHLADEN, NEUER ORDNER, NEUE
TEXTDATEI, UMBENENNEN, VERSCHIEBEN, LÖSCHEN und SPEICHERN im Editor
([die Seite](#die-seite)).
Die Einstellung wird mit den anderen gespeichert.

| Wert | Ein Schreibzugriff braucht |
| --- | --- |
| OFFEN (Vorgabe) | nur die Seite: den Zugangscode, solange ZUGANGSCODE an ist |
| ZUGANGSCODE | den Zugangscode dieser Sitzung, auch mit ZUGANGSCODE aus: Lesen braucht dann keinen Code, Schreiben schon, und die Seite fragt beim ersten Schreiben nach ihm |
| HALTEN | ein Halten von 2s auf 2s HALTEN: BROWSER DARF SCHREIBEN, einmal je Sitzung des Funkmoduls |
| AUS | kein Schreibzugriff wird angenommen |

Während du die Seite bedienst, zeigt ein Hinweis unter den Statuszeilen die
geltende Schreibberechtigung:
`Der Browser darf auf die Karte schreiben: bisher 3 Schreibvorgänge.`,
`Schreiben per Browser erfordert den Zugangscode r4tcw9pe.` (ZUGANGSCODE mit
ZUGANGSCODE aus), `Halte die Taste 2s, um dem Browser das Schreiben zu erlauben.` oder `Schreiben per Browser ist aus: SD CARD.` Gezählt
werden die Schreibvorgänge, die das Panel in dieser Sitzung des
Funkmoduls für die Seite ausgeführt hat.

Mit HALTEN steht 2s HALTEN: BROWSER DARF SCHREIBEN neben WLAN AUS,
460 x 60px ab Körper-x 548. Loslassen vor 2s erlaubt nichts und zeigt
`Halte 2s, um Schreiben per Browser zu erlauben.` im Warnband. Nach dem
Halten heißt die Taste BROWSER-SCHREIBEN AUS und reagiert auf einen Tipp.
Schreiben bleibt erlaubt, bis das Funkmodul abschaltet (WLAN AUS, der Bildschirm verlassen,
10min ohne Anfrage, ARM, STOP, der Netzteilausgang, ein aufgezeichneter
Lauf, 16 falsche Codes) oder du BROWSER-SCHREIBEN AUS antippst. Die nächste Sitzung beginnt ohne
Schreibberechtigung.

Jeder Schreibzugriff durchläuft folgende Schritte in dieser Reihenfolge
(`firmware/panel/components/wifi_access/wifi_write.c`):

1. die Prüfungen der Tabelle oben: `Origin` der Seite, Header des Skripts,
   höchstens 1.048.576 Bytes einer Datei oder 1.024 eines Formulars;
2. den Zugangscode, solange ZUGANGSCODE an ist, dann die Einstellung;
3. bei einem PUT die Prüfungen vor dem Empfang des Bodys, unter der
   Auftragssperre der Karte: die Regeln von FILES, `If-Match` gegen die Datei
   auf der Karte und `If-None-Match`. Dabei wird nichts geschrieben. Beim
   Ersetzen wird die alte Datei hier und in Schritt 6 gelesen;
4. den vollständigen Empfang des Bodys ins PSRAM, vor dem Kartenzugriff,
   in Stücken von 4.096B. Schaltet sich das WLAN aus, schließt die Verbindung
   oder kommt 30s lang kein Byte, endet die Anfrage ohne Schreibzugriff;
5. die Auftragssperre der Karte, die FILES am Panel hält, solange es einen
   Auftrag ausführt: Der Schreibzugriff wartet höchstens 2000ms auf sie und
   bekommt dann `PANEL_BUSY` mit `Retry-After: 2`; die Seite sendet ihn nach
   2s noch einmal, höchstens 3 Mal;
6. die Regeln und die Schreibsperre von FILES, wie für FILES selbst: SAFE,
   kein aufgezeichneter Lauf, die Ordner des Prüfstands, die Vermerke der
   Servoprogrammierung, die Dateien des Loggers, die Namen, die die
   Tastatur des Panels tippt. `If-Match` und `If-None-Match` eines PUT werden
   hier, direkt vor dem Schreiben, noch einmal verglichen, also wird eine
   Datei abgelehnt, die sich änderte, während der Body ankam. Die Schreibbedingungen werden vor jedem weiteren Stück von 16KiB geprüft.
   Ein Wechsel zu ARMED hält den Schreibzugriff deshalb am nächsten Stück an
   und entfernt seine `.NEW`-Datei.

Eine Ablehnung vor Schritt 4 schließt die Verbindung mit der Antwort: Der
Body erreicht keinen Puffer des Panels, die noch ankommenden Bytes werden wie
oben verworfen. Solange der Prüfstand ARMED ist, der Netzteilausgang
an ist oder ein Lauf aufgezeichnet wird, ist der Funk aus und die Seite gar
nicht erreichbar.

### Die Seite

Die HTML-Seite (Hypertext Markup Language) enthält alle Skripte und Stile
selbst. Sie funktioniert daher auch auf einem Telefon ohne weitere
Netzverbindung. Sie folgt der Sprache des Panels und hat zwei Teile.

**Panel-Firmware.** Die installierte Version, eine Dateiauswahl, Hochladen
mit Fortschrittsbalken und die Antwort des Panels als Textzeile. Die Datei
ist das Release-Asset `rcbench-panel-p4-vX.Y.Z.bin`. Eine Datei, die größer
als der Slot des Panels ist, 8.126.464 Bytes, wird abgewiesen, bevor ein
Byte gesendet ist. Vor der Installationsfrage prüft das Panel das vollständige Image:
den ESP-Image-Header für den ESP32-P4 (Chip-ID 0x0012), den Projektnamen `rcbench-panel`
der Anwendung, eine Version der Form MAJOR.MINOR.PATCH oder MAJOR.MINOR.PATCH-rcN und den angehängten
SHA-256 (Secure Hash Algorithm, 256 Bit). Solange ein Image wartet,
wird ein weiterer Upload abgewiesen. Verwirf das wartende Image mit ABBRECHEN
am Panel, bevor du ein anderes hochlädst. STOP,
ein ARM und das Verlassen von WI-FI verwerfen einen Upload und schalten das
WLAN aus. Einer, der noch ankommt, bekommt keine Antwort: Die Seite zeigt
`Der Upload wurde unterbrochen.` Einer in der Prüfung bekommt
`Der Upload wurde am Panel verworfen.` Eine zweite Dateiauswahl nimmt die
Release-Signatur des Images, `rcbench-panel-p4-vX.Y.Z.bin.sig`, 8 bis 72 Bytes;
eine andere Größe weist die Seite ab, bevor ein Byte gesendet ist (`Das ist keine Signaturdatei (8 bis 72 Bytes): Wähle die .sig-Datei des Release.`). Die Signatur ist optional.
Sie geht in derselben Anfrage wie das Image mit, und die Antwort des Panels
endet mit dem, was der Release-Schlüssel sagt
([Die Release-Signatur](#die-release-signatur)). Während ein Upload läuft,
zeigt der Bildschirm die empfangenen Bytes. Der Upload schreibt keinen
Flash: Das Panel hält die Datei im PSRAM (Pseudo-Static Random-Access
Memory), bis PANEL UPDATE sie schreibt. Das Panel
schreibt das Image erst nach dem Halten auf PANEL UPDATE in den Flash
([Installieren: PANEL UPDATE](#installieren-panel-update)). Während es
schreibt, tastet der DSI-Host (Display Serial Interface) die Framebuffer
weiter per DMA (Direct Memory Access) aus dem PSRAM ab, und sein Interrupt
läuft während jedes Flash-Löschens (`CONFIG_LCD_DSI_ISR_CACHE_SAFE=y` in
`firmware/panel/sdkconfig.defaults`). Was die Anzeige während des Löschens
zeigt, ist nicht gemessen.

**Dateien auf der Karte.** Die Karte in zwei Spalten, wie [FILES](#files)
sie zeigt, gelesen über [die Datei-API](#die-datei-api). Sie ändert die
Karte nur, so weit [Schreiben per Browser](#schreiben-per-browser) es
erlaubt. Jede
Spalte ist ein Ordner, bis zu 48 Einträge je Seite, Ordner zuerst, dann
Namen ohne Rücksicht auf Groß- und Kleinschreibung. Die linke Spalte öffnet
im Stammverzeichnis der Karte, die rechte im Ordner Testaufzeichnungen (vorgegeben
`USER/LOGS`). Der Browser merkt sich beide Ordner für seinen Tab, solange dieselbe Karte
im Slot steckt. Nach einem Kartenwechsel öffnen beide Spalten wieder an
diesen Ausgangsorten.

- Die oberste Zeile einer Spalte ist der Pfad ihres Ordners auf einer
  Taste, die einen Ordner höher geht; das Stammverzeichnis zeigt den
  Volumennamen der Karte oder `SD CARD`. VORIGE und NÄCHSTE stehen daneben,
  solange der Ordner mehr als 48 Einträge hat.
- Die Überschrift zählt die Einträge wie FILES, `6 EINTRÄGE` oder
  `EINTRÄGE 49 BIS 96 VON 120`, und danach die nicht gelisteten.
- Eine Zeile zeigt Namen, Größe (`512B`, `14kB`, `7.0MB`; 1kB sind 1.024
  Bytes), das Wort der Art und das Zustandswort von FILES
  (`WIRD GESCHRIEBEN`, `GESPERRT`, `FEST`).
- Ein Klick oder ein Tipp wählt eine Zeile und macht ihre Spalte zur
  aktiven, mit dem Akzentrahmen. Ein zweiter Tipp, ein Doppelklick oder
  Enter ist ÖFFNEN.
- AKTUALISIEREN, INFO, HERUNTERLADEN und ÖFFNEN, am Fuß des Fensters,
  wirken auf den gewählten Eintrag der aktiven Spalte. Eine Taste, die abgelehnt würde, ist
  gedimmt, und ein Tipp darauf sagt unter den Tasten, warum.

| Taste | Was sie tut |
|---|---|
| AKTUALISIEREN | fragt den Zustand des Panels neu und liest dann jede Spalte auf der Seite neu, die sie zeigt; jede Auswahl bleibt auf ihrem Eintrag. [AKTUALISIEREN](#aktualisieren) in FILES liest seine Seiten ebenso und wählt zusätzlich den neuesten Lauf. Eine seitdem getauschte Karte beginnt beide Spalten wieder im Stammverzeichnis und im Ordner Testaufzeichnungen |
| INFO | Name, Ordner, Art, Größe oder Einträge, Zeit und Regel des Eintrags wie der INFO-Kasten von FILES; die Zeit ist der Zeitstempel der Karte in der Zone von SETUP > PANEL, `Zeitzone`, `nicht bekannt` für einen Zeitstempel in 1980 |
| HERUNTERLADEN | die gewählte Datei über `/card/<Pfad>`; auf einem Ordner gedimmt |
| ÖFFNEN | geht in einen Ordner oder zeigt eine Datei im Betrachter über der Seite. Gedimmt auf einer Datei über 1.048.576 Bytes, einer Datei, die der Logger schreibt, und den Vermerken der Servoprogrammierung, die HERUNTERLADEN trotzdem sendet |

Die zweite Tastenreihe enthält die Schreibaktionen. Jede Aktion wartet auf
die Antwort des Panels. Nach einem erfolgreichen Schreibzugriff werden beide
Spalten neu eingelesen.

| Taste | Was sie tut |
|---|---|
| HOCHLADEN | sendet eine Datei bis 1.048.576 Bytes in den Ordner der aktiven Spalte, mit Fortschrittsbalken; eine größere wird abgelehnt, bevor ein Byte gesendet ist. Ein vergebener Name fragt `UP.TXT gibt es in diesem Ordner schon. Ersetzen?` mit ERSETZEN und ABBRECHEN. Vor der Frage fragt die Seite `/api/info` nach dem ETag der Datei dort, und ERSETZEN sendet `If-Match` mit ihm: Eine Änderung am Panel oder aus einem anderen Browser, während die Frage offen ist, wird mit `Die Daten auf der Karte haben sich seit dem Lesen geändert. Lies sie erneut ein.` abgelehnt. Eine Datei dort über 1.048.576 Bytes hat kein ETag und wird ohne den Vergleich ersetzt. Die Datei muss Text sein, wie der Betrachter ihn nimmt: kein NUL-Byte in den ersten 4.096 Bytes und höchstens 65.536 Zeilenenden |
| NEUER ORDNER | ein Ordner mit dem getippten Namen im Ordner der aktiven Spalte |
| NEUE TEXTDATEI | eine leere Datei mit dem getippten Namen dort; ein vergebener Name wird abgelehnt |
| UMBENENNEN | der gewählte Eintrag unter dem getippten Namen in seinem Ordner; nur eine andere Groß- und Kleinschreibung ist auch ein Umbenennen |
| VERSCHIEBEN | der gewählte Eintrag in den Ordner der anderen Spalte, unter seinem Namen; ein Ordner nur, wenn er leer ist |
| LÖSCHEN | fragt `VON KARTE LÖSCHEN` mit dem Namen, ob es die Datei oder den leeren Ordner löscht, den Bericht, den ein Lauf-Log mitnimmt, und dass es sich nicht rückgängig machen lässt; ein Ordner nur, wenn er leer ist; nichts im Ordner eines Modells, den ein abgebrochenes UMBENENNEN unter zwei Namen ließ; auch dessen UMBENENNEN und VERSCHIEBEN werden abgelehnt ([Die Dateien](Planes-de.md#die-dateien)) |

Ein getippter oder hochgeladener Name folgt der Tastatur des Panels ohne
die deutschen Buchstaben: 1 bis 59 Bytes ASCII (American Standard Code
for Information Interchange); Buchstaben, Ziffern, Leerzeichen und
Zeichen außer `" * / : < > ? \ |`; kein Punkt und kein Leerzeichen an
einem Ende. Ein Eintrag, dessen Pfad ein Zeichen außerhalb von ASCII
enthält, die deutschen Buchstaben eingeschlossen, wird nur auf FILES
umbenannt, verschoben und gelöscht. Eine Schreibtaste ist gedimmt, solange das Panel keinen
Schreibzugriff annimmt (die Einstellung, das Halten, ARMED, ein Lauf),
ohne Auswahl, UMBENENNEN und VERSCHIEBEN auf einem Ordner des Prüfstands, auf
den Vermerken der Servoprogrammierung und auf einer Datei, die der Logger schreibt; ein Tipp
darauf sagt, warum. Mit Schreiben per Browser ZUGANGSCODE und ZUGANGSCODE
aus fragt der erste Schreibzugriff in einem Kasten nach dem Code. CODE
SENDEN schickt ihn an `/code`, ohne die Seite zu verlassen, und der
Schreibzugriff, der gefragt hat, geht noch einmal hinaus. Trifft die Antwort erst nach ABBRECHEN des Dialogs ein, wird nichts gesendet.
Bei einem falschen Code erscheint die Eingabe erneut.

Der Betrachter zeigt die Datei nur lesend über der Seite: Pfad, Größe,
NUR LESEN, `ZEILE 23 VON 57` für die oberste Zeile, `GEMISCHTE ZEILENENDEN`
für eine Datei mit mehr als einer Art und SCHLIESSEN (oder Escape). Seine
Zeilen sind gefärbt, wie der [Textbetrachter](#der-textbetrachter) des
Panels sie färbt, mit denselben Regeln, denselben Urteilswörtern auf
Englisch und Deutsch und den Paletten des Panels: der hellen, oder der
dunklen, wenn der Browser ein dunkles Schema verlangt. Eine Bezeichnung
(`Result:`, `name =`) ist TEXT_DIM: #203444 in der hellen Palette,
#84acca in der dunklen, wie das Panel es in jedem Theme zeichnet. Die
ganze Seite folgt demselben Schema: Hintergrund, Text, Linien, Spalten,
Boxen und der Kopf des Betrachters nehmen die Theme-Farben des Panels,
PANEL, TEXT, TEXT_DIM, EDGE und ACCENT, hell oder dunkel. Eine Zeile wird
nicht umbrochen; der Text rollt seitwärts. Ein Tab reicht bis zum nächsten
Vielfachen von 8 Zellen. Ein Steuerzeichen und ein Byte, das keine
UTF-8-Folge beginnt, erscheinen als `?`. Lehnt die Datei-API eine Datei ab, zeigt der Betrachter den Grund.
Die Seite zeichnet die sichtbaren Zeilen und je 200 Zeilen darüber und darunter.

BEARBEITEN im Kopf des Betrachters öffnet die Datei im Editor des Browsers
(`shared/webaccess/web/edit.js`): ein Textfeld über denselben farbigen
Zeilen, in derselben Schrift von 13px mit 20px Zeilenabstand, sodass
Cursor, Auswahl, Rückgängig, Kopieren und Einfügen des Browsers und die
Tastatur eines Telefons darauf wirken. Einen Frame nach jeder Änderung oder Scrollbewegung werden die sichtbaren
Zeilen und je 200 darüber und darunter neu aufgeteilt und eingefärbt. Der Kopf zeigt dann BEARBEITUNG, oder
GEÄNDERT in der Warnfarbe, solange der Text von der Datei abweicht,
`ZEILE 3 VON 59` für die oberste Zeile, SPEICHERN und SCHLIESSEN; Strg+S
ist SPEICHERN. BEARBEITEN ist unter denselben Bedingungen gesperrt wie die Schreibtasten:
wenn das Panel keine Schreibzugriffe annimmt, bei Dateien, die der Logger
schreibt, bei Vermerken der Servoprogrammierung und beim Fehlerlog. Ein Tipp
auf die gesperrte Taste zeigt den Grund.

Der Editor erhält die Bytes der Datei. SPEICHERN stellt ihre Zeilenenden
(LF, CR LF oder CR) und ein vorhandenes BOM (Byte Order Mark) am Dateianfang
wieder her. Neu eingegebene Zeilen erhalten dieselbe Art von Zeilenende. Eine
Datei mit mehr als einer Art Zeilenende wird mit LF gespeichert;
BEARBEITEN sagt
`Gemischte Zeilenenden: SPEICHERN schreibt jedes Zeilenende als LF.`
Eine Datei lässt sich nicht im Editor öffnen, wenn sie kein UTF-8 enthält
oder das Textfeld ihre Bytes nicht unverändert wiedergeben könnte:
`Der Browser kann diese Datei nicht bytegenau erhalten (kein UTF-8). Bearbeite sie am Panel: FILES > BEARBEITEN.`
SPEICHERN prüft die Grenzen des Betrachters anhand der zu speichernden Bytes,
einschließlich BOM und CR LF: über 1.048.576 Bytes sendet
es nichts und sagt `Der Text hat 1MB, mehr passt nicht: Lösche etwas davon.`, über 65.536 Zeilenenden
`Mehr als 65536 Zeilen: Lade die Datei herunter.`

SPEICHERN sendet `PUT /api/file` mit `If-Match` und dem ETag vom letzten
Lesen oder erfolgreichen Speichern der Datei. Ohne dieses ETag sendet der
Editor keinen Schreibzugriff. Die Notiz sagt dann
`<Name> gespeichert.` Eine KST-Datei, erste Zeile
`KST servo configuration, format` und eine Zahl, verliert zuerst jede
Prüfsummenzeile, nach der Regel des Editors von FILES
([der Texteditor](#der-texteditor)), und die Notiz sagt
`Ohne Prüfsummenzeile gespeichert. Die Servoprogrammierung liest sie als bearbeitet.`
Ein ESC-Profil, das das Panel beim Start liest, sagt
`Gespeichert. Das Panel liest die Datei beim nächsten Start.` Eine Datei,
die seit dem Lesen auf der Karte geändert wurde, durch den Editor von
FILES, einen Upload oder einen anderen Browser, wird mit 412 `CHANGED`
abgelehnt. Der Kopf zeigt dann
`Die Daten auf der Karte haben sich seit dem Lesen geändert. Lies sie erneut ein.`, und das Feld
UNGESPEICHERTE ÄNDERUNGEN fragt
`<Name> wurde auf der Karte geändert. NEU LESEN verwirft deine ungespeicherten Änderungen.`
mit ABBRECHEN, NEU LESEN und ÜBERSCHREIBEN. ABBRECHEN behält den Text; NEU LESEN
verwirft ihn, liest die Datei neu von der Karte und zeigt sie. Halte ÜBERSCHREIBEN
2s lang gedrückt; eine Füllung zeigt den Fortschritt. Auch eine gehaltene
Leer- oder Eingabetaste zählt als Druck. Ein Loslassen vor 2s sendet
nichts und zeigt `Halte 2s, um zu überschreiben.` im Feld. Verlässt der Druck die Taste, drückst du Escape oder verliert die Taste den
Fokus, wird ohne Schreibzugriff abgebrochen. Nach vollständigem Halten sendet SPEICHERN `If-Match` mit dem ETag aus der
412-Antwort. Es bezeichnet den Dateistand zum Zeitpunkt dieser Ablehnung. Eine Datei, die
sich nach dieser Ablehnung ändert, auch während des Drucks, wird wieder mit
412 beantwortet, und das Feld fragt erneut mit dem ETag dieser Antwort. Bei einer
entfernten Datei kommt eine 412 ohne ETag zurück. ÜBERSCHREIBEN ist dann
gedimmt und sendet nichts. Ein Schreiben, das fehlschlägt, lässt die Datei, wie sie war, und
den Text ungespeichert, und das nächste SPEICHERN wird mit 412 abgelehnt. Mit Schreiben per Browser
ZUGANGSCODE und noch keinem Code fragt SPEICHERN im Feld des Editors nach
dem Code: CODE SENDEN schickt ihn an `/code`, ohne die Seite zu verlassen,
die Antwort des Panels setzt das Cookie, und SPEICHERN geht mit dem Text,
wie er steht, noch einmal hinaus; ein falscher Code sagt
`Falscher Zugangscode: Gib den ein, den WI-FI am Panel zeigt.` und fragt erneut. Eine Antwort, die nach ABBRECHEN im Feld
oder nach dem Schließen des Editors kommt, speichert nichts. Bei jeder anderen Ablehnung steht der Grund im Kopf; der eingegebene Text
bleibt erhalten. Während SPEICHERN läuft, ist der Text nicht bearbeitbar,
und SCHLIESSEN wartet auf das Ende des Vorgangs.

SCHLIESSEN oder Escape, solange der Text von der Datei abweicht, fragt
UNGESPEICHERTE ÄNDERUNGEN:
`<Name> ohne Speichern verlassen? Die Änderungen gehen verloren.` mit
BLEIBEN und VERWERFEN. Beim Verlassen oder Neuladen der Seite mit ungespeicherten Änderungen
erscheint der eigene Rückfragedialog des Browsers. Solange der
Betrachter zu sehen ist, nehmen die Spalten und Tasten dahinter keinen
Klick, keinen Fokus und keine Taste an, sodass sich keine Datei über dem
Text des Editors öffnet.

Die Seite sendet eine Anfrage nach der anderen. Eine Anfrage ohne Antwort
nach 2s zeigt
`Antwort vom Panel steht aus. Es bearbeitet eine Anfrage nach der anderen.`; ein
Download über `/card/` hält die nächste Anfrage bis zu seinem Ende auf. Ein
Browser ohne JavaScript zeigt `Die Dateiliste benötigt JavaScript.` und den
ZIP-Link.

**Alles als eine ZIP-Datei herunterladen** sendet die ganze Karte als eine
ZIP-Datei. Die Seite nennt vor dem Klick die Zahl der Dateien, ihre Bytes
und die Bytes der ZIP-Datei. Die Dateien werden unkomprimiert mit ihren Pfaden ab dem Stammverzeichnis
der Karte, UTF-8-Namen und den Zeitstempeln der Karte aufgenommen. ZIP
speichert Ortszeiten; dafür gilt SETUP > PANEL, `Zeitzone`. Eine Datei über 4GiB − 1B, ein Archiv über
4GiB − 1B und mehr als 65.535 Einträge nutzen ZIP64. Nichts wird dafür auf
die Karte geschrieben. Das Panel braucht 24 Bytes PSRAM je Eintrag. Das Archiv wird während des
Lesens gesendet und nicht vollständig im Speicher gehalten. Die Zahl der Einträge hat
keine eigene Grenze; eine Karte, deren Einträge nicht in den freien PSRAM
passen, bekommt 503 Service Unavailable.

Für den Download werden zuerst die Einträge gezählt und in einem weiteren
Durchgang ihre Größen ermittelt. Danach wird jeder Eintrag zweimal gelesen:
zuerst für seine Daten, am Ende für das Verzeichnis der ZIP-Datei.

Jede Datei wird in Stücken von 16KiB gelesen (`WA_ZIP_READ_BYTES`). Jedes
Stück beginnt an einem Dateiversatz, der ein Vielfaches von 16KiB ist, und
geht direkt von der Karte in einen an der Cache-Zeile ausgerichteten
16KiB-Puffer im PSRAM. Die Header vor der Datei ändern diese Ausrichtung
nicht, auch wenn sie die Position im Archiv verschieben. Der Puffer wird für den Download
belegt und an seinem Ende freigegeben. FatFs findet eine Datei in ihrem
Ordner, indem es den Ordner ab seinem ersten Eintrag liest, also kosten
die Öffnungen eines Ordners mit n Dateien etwa n x n / 2 gelesene
Einträge; die Zeit für einen Ordner mit 999 Dateien ist nicht gemessen.
Das Panel protokolliert das Ende jedes Downloads. Bei einem Fehler nennt
die Meldung auch Ursache und betroffenen Eintrag:

```text
I (…) wifi: zip: sent, <n> of <n> B in <t> ms
W (…) wifi: zip: card read failed at USER/LOGS/LOG00030.BFL, <n> of <n> B in <t> ms
```

Die Ursachen sind die des Archivs, `card read failed` und `no card`, oder
die des Sendens, `receiver gone`, `nothing taken for 30 s` und `radio going
off`. Ein Lesen oder Öffnen, das die Karte ablehnt, schreibt davor
`card: read of <n>B failed, errno <e>` oder `card: open of <path> failed,
errno <e>`.

- Bei einer Datei, die durch Anhängen wächst, etwa einer Aufzeichnung,
  werden nur die ersten Bytes bis zu ihrer Größe beim Downloadstart gesendet.
- Eine Datei, die an Ort und Stelle neu geschrieben wird, wird mit ihren
  ersten Bytes gesendet, wie der Download sie liest.
- Eine Datei oder ein Ordner, die während des Downloads hinzukommen, fehlen
  darin. Mehr als 16, die zwischen dem Zählen und dem zweiten Durchgang
  hinzukommen, bekommen 503 Service Unavailable.
- Eine Datei, die kürzer wird, bevor der Download sie liest, und eine Datei
  oder ein Ordner, die gelöscht oder umbenannt werden, bevor der Download
  zum letzten Mal an ihnen vorbeikommt, beenden den Download zu kurz; der
  Browser meldet ihn als fehlgeschlagen. Das Rotieren von
  `BENCH/RCBENCH.LOG` bei 1MiB ist ein Umbenennen.

In einem Heimnetz lief ein Download einer Datei von 16MiB mit 688-757kB/s,
Kartenlesen und Funk zusammen, nicht getrennt, und ein Upload eines Image
von 2,56MB über `/update` mit 556-599kB/s. Der Ping lag im Mittel bei
14,6ms; kein SDIO-Fehler (Secure Digital Input/Output) wurde gemeldet, und
das Panel zeichnete während der Downloads 60fps. Die Reichweite ist nicht
gemessen. [Performance](Performance-de.md#wlan-downloads) nennt, was die
Rate begrenzt, und die Schritte, sie zu messen. Ein Download von S Bytes
bei einer Rate von R Bytes pro Sekunde dauert S / R Sekunden: bei 700kB/s
braucht eine Karte mit 50MB etwa 71s. Die Seite beantwortet eine
Anfrage nach der anderen, also wartet eine Anfrage während eines Downloads
auf dessen Ende. Wird die Karte während des Downloads entnommen oder nimmt der Browser
30s lang keine Daten an, endet der Download unvollständig. Der Browser
meldet den Fehler; das Panel läuft weiter.

### Die Datei-API

Der Server der Seite beantwortet auch vier Lesezugriffe für ein Skript:
eine Seite eines Ordners, die Angaben zu einem Eintrag, eine Textdatei
ganz und den Zustand des Panels (`shared/webaccess/include/wa_api.h`,
`firmware/panel/components/wifi_access/wifi_files.c`); und vier
Schreibzugriffe (`shared/webaccess/wa_api_write.c`,
`firmware/panel/components/wifi_access/wifi_write.c`). Die Dateiverwaltung
der Browserseite verwendet diese API mit denselben Seiten, Regeln und
Ladevorgängen wie FILES. Jede Anfrage durchläuft die Prüfungen der Tabelle
oben. Wie beim Download ist bei eingeschaltetem Zugangscode ein gültiger
Code nötig; fehlt er, lautet die Antwort 403 mit `CODE`.

| Anfrage | Antwort |
| --- | --- |
| `GET /api/status` | JSON (JavaScript Object Notation): Name, Version und Sprache des Panels, `"writes"` `open` oder `closed` mit dem ersten Grund, aus dem ein Schreibzugriff zum Zeitpunkt der Anfrage abgelehnt wird, und seinem Text (`WRITES_OFF`; `ARMED` oder `LOGGING`, solange die Schreibsperre greift; `WRITES_HOLD`; leer, wenn offen) und `"mode"`, die Einstellung (`OPEN`, `CODE`, `HOLD`, `OFF`; bei `CODE` entscheidet der Code jedes Schreibzugriffs), Mount-Nummer, Name, Größe und freie Bytes der Karte, die Grenzen: 48 Einträge je Seite, 1.048.576 Bytes und 65.536 Zeilenenden je Datei, und der Ordner Testaufzeichnungen, den SETUP > SD CARD nennt (vorgegeben `USER/LOGS`) |
| `GET /api/list?path=P&go=G&key=N&key_dir=D` | JSON: bis zu 48 Einträge des Ordners `P`, Ordner zuerst, dann Namen ohne Rücksicht auf Groß- und Kleinschreibung, wie FILES sie listet. Jeder Eintrag hat Namen, ob er ein Ordner ist, Bytes, Art (`FOLDER`, `RUN`, `REPORT`, `KST`, `PROFILE`, `FAULT`, `CSV`, `JSON`, `TEXT`, `OTHER`), Platz (`FREE`, `FIXED`, `LOCKED`, `FAULT`, `SERVO` für `Servos` und den ID-Ordner eines Servos) und ob der Logger ihn schreibt. Dazu die Mount-Nummer, die Einträge vor der Seite, die Summe des Ordners, die nicht gelisteten Einträge und ob davor und danach eine Seite steht. `G` ist `first` (voreingestellt), `last`, `next`, `prev` oder `same`; die letzten drei nennen die Seite über den Eintrag `N` an ihrem Rand, `D` 1 für einen Ordner. |
| `GET /api/info?path=P&dir=D&mount=M&etag=1` | JSON: Größe und FAT-Zeitstempel von `P`, -1 für keinen, und diese Zeit, wie INFO sie zeigt, `2027-01-01 00:00` in der Zone von SETUP > PANEL, `Zeitzone`, leer für einen Zeitstempel in 1980 oder keinen; für einen Ordner (`D` 1) seine Einträge, deren Bytes und die nicht gelisteten Einträge. Mit `etag=1` hat eine Datei auch `"etag"`, die CRC-32, die `/api/file` als ETag gibt, beliebiger Bytes: Das Panel liest dafür die Karte, und die Datei geht nicht über das Netz. `""` für eine Datei über 1.048.576 Bytes, die nicht gelesen wird |
| `GET /api/file?path=P&mount=M` | die Bytes der Textdatei `P`, wie die Karte sie hält, BOM (Byte Order Mark) eingeschlossen, mit `ETag` (ihre CRC-32, Cyclic Redundancy Check), `X-Rcbench-Eol` (`lf`, `crlf`, `cr` oder `mixed`), `X-Rcbench-Lines` (die Zeilen, wie der Betrachter von FILES sie zählt: ein Zeilenende am Dateiende beginnt keine Zeile, also haben `a\nb\n` und `a\nb` 2 und eine leere Datei 0) und `X-Rcbench-Bom` (1 oder 0) |

Ein Pfad beginnt am Stammverzeichnis der Karte und ist prozentkodiert.
Als Trenner dient `/`; `%2F` wird abgelehnt, `+` bleibt ein Pluszeichen. Er hat höchstens 120 Bytes
und 16 Ordner, wie auf FILES. Mit `mount=M` wird INFO oder eine Datei von
einer anderen Karte als der gelisteten mit `CARD_GONE` abgelehnt.

Die Schreibzugriffe führen Aufträge von FILES aus, nach den Schritten von
[Schreiben per Browser](#schreiben-per-browser). Ein Formular ist ein Body
von höchstens 1.024 Bytes, gelesen wie ein Query-String.

| Anfrage | Was sie tut |
| --- | --- |
| `PUT /api/file?path=P&mount=M` | speichert den Body, höchstens 1.048.576 Bytes, als Textdatei `P` über `P.NEW`, wie der Editor von FILES speichert. Mit `If-Match: "<ETag>"` nur, solange die CRC-32 der Datei dieses ETag ist, sonst 412 `CHANGED`; mit `If-None-Match: *` nur, wo kein Eintrag den Namen hat, sonst 409 `EXISTS`; mit keinem von beiden legt es die Datei an oder ersetzt sie. Beide werden verglichen, bevor der Body gelesen ist, und noch einmal direkt vor dem Schreiben. Der Body folgt den Grenzen des Betrachters: 415 `NOT_TEXT`, 422 `TOO_MANY_LINES`. Antwortet 201 für eine angelegte und 200 für eine ersetzte Datei, mit `ETag` und `{"path":"P","created":true,"etag":"...","note":""}`; `note` ist `ESC_NEXT_START` für ein ESC-Profil (Electronic Speed Controller), das der nächste Start liest |
| `POST /api/mkdir` mit `path=P&mount=M` | legt den Ordner `P` an; 201 |
| `POST /api/rename` mit `from=P&to=Q&dir=D&mount=M` | `Q` im Ordner von `P` benennt den Eintrag um; `Q` mit demselben Namen in einem anderen Ordner verschiebt ihn dorthin, einen Ordner nur, wenn er leer ist; jedes andere `Q` ist 400 `REQUEST`; 200 |
| `POST /api/delete` mit `path=P&dir=D&mount=M` | löscht `P`, den Bericht eines Laufs mit, einen Ordner nur, wenn er leer ist; 200 |

Ein neuer Name folgt der Tastatur des Panels: 1 bis 59 Bytes, keines von
`" * / : < > ? \ |`, kein Punkt und kein Leerzeichen an einem Ende.
`If-Match` nimmt ein ETag, wie `/api/file` es liefert; ein schwaches
(`W/`) oder eine Liste ist 400 `REQUEST`. Jeder Pfad eines
Schreibzugriffs nennt jeden Eintrag nur auf eine Weise: ein Name mit
Leerzeichen am Anfang, Leerzeichen oder Punkt am Ende, `\`, `:`, einem
Steuerbyte, `~` vor einer Ziffer (ein 8.3-Kurzname wie
`LOG000~1.BFL`) oder einem Zeichen außerhalb von ASCII ist 400 `NAME`,
weil FatFs ihn als anderen Eintrag läse: Es faltet die Schreibung von
ganz Unicode, `ſ` (U+017F) ist für FatFs `S`. Groß- und Kleinschreibung
in ASCII wird nicht abgelehnt: Die Regeln vergleichen Namen ohne sie, wie
FatFs.

Eine Ablehnung enthält einen HTTP-Status und `{"error":"WORT","text":"..."}`.
Der Text folgt der Sprache des Panels:

| Wort | Status | Wann |
| --- | --- | --- |
| `NAME` | 400 | ein Pfad, den die Karte oder FILES nicht nimmt |
| `REQUEST` | 400 | ein Parameter außer den obigen, oder kein Pfad für INFO oder eine Datei |
| `ARG` | 400 | ein Ordner, als Datei angefragt |
| `BODY` | 400 | eine Leseanfrage mit Body (die Prüfung oben) |
| `CODE` | 403 | kein Zugangscode oder ein falscher, der zu den 16 zählt |
| `ORIGIN` | 403 | ein Schreibzugriff ohne den `Origin` der Seite oder den Header des Skripts (die Prüfung oben) |
| `WRITES_OFF`, `WRITES_HOLD`, `WRITES_CODE` | 403 | ein Schreibzugriff, den [Schreiben per Browser](#schreiben-per-browser) nicht erlaubt: AUS, HALTEN vor dem Halten, ZUGANGSCODE ohne den Code dieser Sitzung |
| `FIXED` | 403 | ein Ordner des Prüfstands oder das Fehlerlog, bei UMBENENNEN und VERSCHIEBEN |
| `DENIED` | 403 | eine schreibgeschützte Karte |
| `LOCKED` | 403 | die Vermerke der Servoprogrammierung, `KST.TXT` und `HITEC.TXT`: stattdessen herunterladen |
| `NOT_FOUND` | 404 | kein solcher Eintrag, oder einer anderer Art |
| `EXISTS`, `NOT_EMPTY`, `SAME` | 409 | ein vergebener Name; ein Ordner mit Einträgen; ein Verschieben in denselben Ordner oder in sich selbst |
| `TWO_NAMES` | 409 | ein DELETE, RENAME oder MOVE eines Modellordners, den ein abgebrochenes UMBENENNEN unter zwei Namen ließ, oder einer Datei dort |
| `ARMED`, `LOGGING` | 409 | der Prüfstand wechselte zu ARMED, oder ein Lauf wird aufgezeichnet: Die Karte ist nur lesbar |
| `CHANGED` | 412 | ein PUT mit `If-Match`, dessen Datei eine andere CRC-32 als das ETag hat oder fehlt. Das JSON ergänzt `"etag":"xxxxxxxx"`, die CRC-32 der gefundenen Datei; keins für eine fehlende Datei |
| `TOO_BIG` | 413 | eine Datei über 1.048.576 Bytes, abgelehnt, bevor ein Byte gelesen ist |
| `TOO_LARGE` | 413 | der Body eines PUT über 1.048.576 Bytes (die Prüfung oben) |
| `FORM_TOO_LARGE` | 413 | das Formular eines POST über 1.024 Bytes (die Prüfung oben) |
| `NOT_TEXT` | 415 | ein NUL-Byte in den ersten 4.096 Bytes |
| `HOST` | 421 | ein `Host`, der nicht das Panel ist (die Prüfung oben) |
| `TOO_MANY_LINES` | 422 | mehr als 65.536 Zeilenenden |
| `BUSY` | 423 | eine Datei, die der Logger schreibt, oder ein Aufruf in `BENCH/PRINTER/CONF`, während ein Laden der Druckerdateien darin arbeitet |
| `IO` | 500 | die Karte hat einen Lese- oder Schreibzugriff nicht ausgeführt |
| `NO_CARD`, `CARD_GONE`, `MEMORY`, `CANCELLED` | 503 | keine Karte; Karte entnommen oder getauscht; kein PSRAM für die Anfrage; der Funk geht aus |
| `PANEL_BUSY` | 503 | FILES am Panel hielt die Karte 2000ms lang; mit `Retry-After: 2` |
| `FULL` | 507 | die Karte oder der Ordner ist voll |

Die API belegt bei der ersten Anfrage etwa 22kB PSRAM. Bei der ersten
Datei kommen 1MiB für deren Bytes und 256KiB für den Zeilenindex hinzu.
Beim Abschalten des WLANs wird dieser Speicher freigegeben.
Jede Anfrage nach Liste, INFO und Datei schreibt ihre Antwort, ihre Bytes,
ihre Zeit und den ungenutzten Stack der Server-Task ins Log, als
`api: <request> <answer>, <n>B in <t>ms; httpd stack <n>B unused`; jeder
Schreibzugriff fügt den freien internen RAM an, als `api: put OK, 1048576B
in <t>ms; httpd stack <n>B unused, internal RAM <n>B free`. Der Body eines
Schreibzugriffs liegt in demselben 1MiB PSRAM; Formular und Header nutzen
den Puffer der Seite von 4.096B. Der Stack des Servers hat 8.192 Bytes;
ein Lese- oder Schreibzugriff darauf ist auf einem Panel nicht gemessen.

### Installieren: PANEL UPDATE

Nach dem Empfang eines Images fragt das Panel nach der Installation und
zeigt dabei beide Versionen:

![Ein neueres Image](img/de/wifi-question.png)

Auch eine ältere Version lässt sich installieren; die Rückfrage weist
darauf hin. Während eine Platinenzeichnung geladen oder gespeichert wird,
wartet die Installation:

![Ein älteres Image und eine Zeichnung, die gespeichert wird](img/de/wifi-older.png)

Dieselbe Version aus einem anderen Build wird als Neuinstallation
angeboten. Der Build, der schon läuft, wird nicht angeboten:

![Dieselbe Version, ein anderer Build](img/de/wifi-rebuild.png)
![Der Build, der läuft](img/de/wifi-installed.png)

#### Die Release-Signatur

Die Rückfrage sagt in einer Zeile unter den Versionen, was der
Release-Schlüssel zum Image sagt: `VOM RCBENCH-RELEASE-SCHLÜSSEL SIGNIERT` in
Grün, oder `NICHT VOM RCBENCH-RELEASE-SCHLÜSSEL SIGNIERT.` in Bernstein mit
dem Grund, `Nicht deine? Lade das Release.` oder `Signatur falsch: Lade das Release.`
Das ältere Image oben kam ohne seine `.sig`; der andere Build kam mit der
Signatur eines anderen Schlüssels. PANEL UPDATE wiederholt die Zeile beim
Schreiben:

![Schreiben eines Images ohne Signatur](img/de/panel-update-unsigned.png)

Das Panel prüft eine ECDSA-Signatur (Elliptic Curve Digital Signature
Algorithm) P-256 über das ganze Image gegen den öffentlichen Release-Schlüssel,
der in seiner Firmware steht ([Sicherheitsrichtlinie](../SECURITY.md#release-signatures)).
Bis zum stabilen Release, das die Signatur erzwingt, wird ein Image ohne
gültige Signatur mit dem einen Halten von 2s und dieser Warnung installiert.
Ein Build mit `RCBENCH_SIGN_ENFORCE=1` hält stattdessen nach dem Halten an:
PANEL UPDATE zeigt den Grund und ein zweites Halten von 2s, `2s HALTEN:
TROTZDEM INSTALLIEREN`. Vor dem Ende dieses Haltens wird nichts geschrieben;
ABBRECHEN, STOP, ARMED und das Verlassen des Bildschirms verwerfen das Image.

![Ein Build, der die Signatur erzwingt: das zweite Halten](img/de/panel-update-anyway.png)

Halte `2s HALTEN ZUM INSTALLIEREN` für 2s gedrückt. Die Installation lässt
sich nur am Panel starten. Dafür muss der Prüfstand SAFE, Netzteilausgang und PROG 5V
aus und jeder Aufzeichnungslauf beendet sein. Es darf weder eine
Platinenzeichnung geladen oder gespeichert werden noch ein IOmcu-Update laufen (`Installation wartet auf das Ende des IOmcu-Updates.`). ABBRECHEN verwirft das Image.

![Schreiben](img/de/panel-update.png)

Das Halten schaltet zuerst den Funk aus. Dann stoppt die Control-Task seine
Abfragen und hält den Heartbeat absichtlich zurück, sodass der IOmcu
seine Ausgänge im Failsafe hält, wie bei jedem Neustart des Panels.
PANEL UPDATE nimmt den ganzen Bildschirm, ohne Band und ohne STOP: Nichts
kann dahinter auf ARMED geschaltet werden. Ein Balken von 64px trägt den
Titel; die Bytes stehen in der Schrift 20 x 36px über einem Balken von
36px Höhe und 976px Breite, die Zeilen darunter in der Schrift
12 x 24px. Das Image wird in Stücken von 64KiB in den inaktiven Slot geschrieben.
Bytes und Prozentwert zeigen den Fortschritt. Die
Anzeige wird während jedes Flash-Löschens weiter abgetastet; was sie dann
zeigt, ist nicht gemessen. Danach wird der Slot
zurückgelesen und geprüft. Er wird als Startslot ausgewählt, und das Panel
startet neu.

![Geschrieben und geprüft](img/de/panel-update-done.png)

Der Splash zeigt die neue Version, und das Band sagt in Grün
`Panel-Firmware 0.24.2 installiert.`. Schlägt das Schreiben fehl, bleibt der bisherige Build als Startbuild
ausgewählt. Die Zeile unter `Schreiben fehlgeschlagen.` nennt in der Warnfarbe
den Grund, den die Konsolenzeile nennt: zum Beispiel `WLAN ging nicht in 20s aus: Starte das Panel neu.`, `Die Steuerung des Panels hielt nicht in 1500ms an: Versuche es neu.` oder `Der Flash des Panels nahm die Firmware nicht an: Versuche es neu.`. SCHLIESSEN führt zu dem
Bildschirm zurück, der WI-FI geöffnet hat; nach einem Download von GitHub
führt es dorthin, wo der Download begann.

![Das Schreiben schlug fehl](img/de/panel-update-failed.png)

Der erste Start eines neuen Builds ist ein Versuchsstart. Scheitert die
Touch-Einrichtung, startet das Panel an diesem Schritt mit dem vorherigen
Build neu: Ohne Touch lässt sich STOP nicht bedienen. Laufen Display und
Touch, wird der Build bestätigt, sobald das gesamte Panel läuft:

- die Karteneinrichtung wurde versucht; auch eine fehlende oder unlesbare Karte zählt;
- die Einstellungen sind geladen;
- die Control-Task und die Logger-Task sind je einen Durchlauf gelaufen;
- ein ganzes Bild hat das Display erreicht, und die Bildschirmschleife ist
  danach einmal gelaufen.

Auf den IOmcu wird nicht gewartet; auch ohne ihn kann der Build bestätigt
werden. Ab 30s nach dem Start genügt die laufende Bildschirmschleife,
unabhängig von den übrigen Bedingungen. Die Bestätigung schreibt otadata
und wartet deshalb auf einen zulässigen Flash-Schreibzeitpunkt. Dafür gelten
dieselben Regeln wie beim Speichern der Einstellungen: nicht, solange der Prüfstand ARMED ist oder ein
Schalten auf ARMED wartet, nicht bei eingeschaltetem Netzteilausgang oder PROG 5V und nicht,
solange eine Platinenzeichnung abgerufen oder gespeichert wird. Die Konsole
sagt, wie es ausging:

    I (…) rcbench: 0.24.2 on trial: kept once every task runs and a frame is on the display, or at 30s after the start with the screen loop running
    I (…) rcbench: 0.24.2 kept: every task runs and a frame is on the display, 4210ms after the start
    W (…) rcbench: 0.24.2 kept at the 30s bound with the screen loop running; not seen: logger task

Die 4210ms sind ein Beispiel; die Zeit ist nicht gemessen. Wird der Start vorher
durch einen Panic, einen Watchdog-Reset, einen Neustart oder einen
Stromausfall unterbrochen, startet der vorherige Build, der dann
`Panel-Firmware 0.24.2 startete nicht, 0.24.1 läuft wieder. Versuche das Update erneut.` im Band
zeigt. Ein gescheiterter Versuchsstart wird nicht bestätigt. Schlägt das Markieren
als ungültig fehl, startet das Panel mit unbestätigtem Versuch neu; der
Bootloader kehrt trotzdem zum vorherigen Build zurück. Scheitert die
Bestätigung eines erfolgreichen Starts, weil otadata nicht geschrieben
werden kann, zeigt das Band
`Panel-Firmware 0.24.2 wurde nicht übernommen: Nach dem Neustart läuft die Version davor. Installiere sie neu über UPDATES.`;
der Build läuft bis dahin.

Vor dem Neustart speichert die Installation die geschriebene Version im NVS
(Non-Volatile Storage): ein Eintrag von 40 Byte im Namensraum `fw_ota`,
Schlüssel `restart_note`, mit einem Magic Word und einem FNV-1a-Hash
(Fowler-Noll-Vo). Er bleibt bei Neustart, Panic und Stromausfall erhalten. Der nächste Start
liest ihn; hat der Bootloader den geschriebenen Slot als ungültig markiert,
ist dieser Start der Build davor, und das Band zeigt die Zeile `startete nicht`. Der
Eintrag wird nach jedem Start gelöscht außer nach einem Versuchsstart, der
zurückgeht, also erscheint die Zeile einmal. Bei falscher Größe, falschem Magic Word oder abweichendem Hash wird der
Eintrag wie eine fehlende Notiz behandelt. Der erste Start nach
einer Installation aus 0.23.2 oder älter findet keinen Eintrag, wie ein
Panel, das nie installiert hat: Diese Builds halten die Notiz im LP-RAM
(Low-Power), und einen Versuchsstart dieses Builds, der zurückgeht, meldet
der alte Build von dort. Die Konsole nennt die Prüfung jedes Starts in
einer Zeile:

    I (…) fw_ota: start check: note 0.24.1, last invalid slot ota_0, result ROLLED_BACK
    I (…) fw_ota: start check: note none, last invalid slot none, result NORMAL

Die Notiz ist die Version oder `none`, oder `unreadable` für einen Eintrag,
der als keine Notiz gilt; der Slot ist der letzte ungültige des Bootloaders
oder `none`; das Ergebnis ist `NORMAL`, `UPDATED`, `ROLLED_BACK`,
`UNCONFIRMED` oder `GOING_BACK`, Letzteres vor dem Neustart eines
Versuchsstarts, der zurückgeht.

Daneben hält das Panel die Laufnotiz: dass ein Update-Lauf nach einem
Neustart weitergeht. Ein 18-Byte-Eintrag, Namespace `fw_ota`, Schlüssel
`run_note`: ein Layout-Byte (0xB1), die Version, die der nächste Start
laufen soll, in 16 Bytes mit Nullen aufgefüllt, und die verbleibenden
Öffnungen, beim Schreiben 2. Die Installation schreibt ihn, sobald das
Image ganz geschrieben und geprüft ist, vor der Neustartnotiz. Das Update
des C6-Funks schreibt ihn bei Erfolg, mit der laufenden Version. Ein
Stromausfall vor dem Schreiben hinterlässt keinen Lauf. Ein Versionstext
über 16 Bytes wird nicht geschrieben, und eine bestehende Notiz wird
gelöscht. Was ein Lauf nach dem Neustart tut, steht in
[Updates: Nach einem Neustart](#nach-einem-neustart).

Jeder Start liest die Notiz einmal, nach seiner Startprüfung:

| Eintrag | Wirkung |
| --- | --- |
| keiner | kein Lauf |
| andere Größe, anderes Layout-Byte oder andere Öffnungszahl (1 bis 2), oder ein Text, der leer ist oder ein Byte außerhalb 0x21 bis 0x7E enthält | kein Lauf; gelöscht |
| eine andere Version als die laufende (ein Build, der zurückging) | kein Lauf; gelöscht |
| die laufende Version | der Lauf steht; eine Öffnung verbraucht: die Zahl minus 1 gespeichert, der Eintrag bei 0 gelöscht |
| die laufende Version, das Verbrauchen vom NVS abgelehnt | kein Lauf |

Die Konsole nennt jedes Schreiben und jeden gefundenen Eintrag:

    I (…) fw_ota: run note: 0.24.1, 2 openings
    I (…) fw_ota: run note: 0.24.1, an update run stands, openings left 1
    W (…) fw_ota: run note: 0.24.1 expected, 0.24.0 runs; the update run ends

Aktuelle Einschränkungen:

- Eine Installation, deren NVS-Schreiben scheitert, meldet das auf der
  Konsole (`restart note not kept`), und ein Start ihres Builds, der
  zurückgeht, zeigt keine Zeile im Band.
- Hängt ein Versuchsstart vor der Bildschirmschleife, etwa beim Einhängen
  der Karte, wird er weder bestätigt noch automatisch zurückgesetzt.
  Der Task-Watchdog meldet den Fehler, löst aber keinen Neustart aus
  (CONFIG_ESP_TASK_WDT_PANIC ist aus). Das Panel bleibt auf dem Splash.
  Erst ein Neustart oder Stromausfall führt zum vorherigen Build zurück.
- Wie lange Löschen und Schreiben dauern, ist nicht gemessen. Die dunkle
  Anzeige bei jedem Löschen ist auf 0.20.0 gemeldet und auf 0.21.x nicht
  gemessen.

Flashe das Panel vor dem ersten WLAN-Update einmal über USB, um das
Partitionslayout mit zwei Anwendungs-Slots einzurichten:
[Erster Start, §1](FirstRun-de.md#1-beide-platinen-flashen).

## Setup

Die SETUP-Kachel im Menü öffnet ein Raster aus 3 mal 3 Kacheln im selben
Stil wie das Menü. Jede Kachel ist 328 x 130px groß, mit 10px Rand: ein Symbol
von 36px mittig über ihrem Namen in der Schrift 12 x 24px, darunter eine
Zeile in der Schrift 10 x 20px.

![Setup](img/de/setup.png)

- PANEL, SENSORS, WIRELESS und SD CARD enthalten die Einstellungen für den
  gesamten Prüfstand. Die Zeile einer Kachel nennt, was dahinter steht:
  `DESIGN, SPRACHE, DREHKNOPF` auf PANEL, `STROM, WINKEL, PHASENABGRIFF` auf
  SENSORS, `IMU, DIAL, MODULE, DRUCKER` auf WIRELESS und
  `LOGS, BROWSER-SCHREIBEN, BACKUP` auf SD CARD. Ein Tippen öffnet die Liste der Kategorie. Die Einstellungen von Akku,
  Motor und Gasausgang stehen unter MOTOR & ESC > OPTIONEN
  ([MOTOR & ESC, Optionen](#motor--esc-optionen)).
- Vier eigene Bildschirme: OUTPUTS ([Outputs](#outputs)), WI-FI ([WLAN](#wlan)),
  UPDATES ([Updates](#updates)) und IOMCU ([IOMCU](#iomcu)). Das Band jedes
  Bildschirms nennt ihn wie seine Kachel, und das Band dieser Seite zeigt
  SETUP. Die Kacheln zeilenweise: PANEL, SENSORS, OUTPUTS; SD CARD, WI-FI,
  WIRELESS; UPDATES, IOMCU.
  Die Bluetooth-IMU hat keine Kachel: Sie ist der erste Eintrag von
  WIRELESS ([Die Bluetooth-IMU](#die-bluetooth-imu)). [Files](#files) ist ein
  Tab der Kachel [LOGS](#logs).
- LAYOUT ([Layout](#layout)) als letzte Kachel auf einem Board mit verlöteten
  Pins, dem [rbmod-Carrier](Carrier-de.md). Auf jedem anderen Board ist 1
  Platz frei, auf diesem keiner. Die Seite bietet 9 Plätze; ein zehnter
  Eintrag lässt den Build fehlschlagen.
- SPEICHERN, unten rechts, ist dieselbe Taste wie auf den Listen
  ([Werte behalten](#werte-behalten)). Eine ungespeicherte Änderung in
  einer beliebigen Kategorie zeigt sich auch hier:

![Die Kacheln mit einem ungespeicherten Wert](img/de/setup-hub-dirty.png)

Dieselbe Seite im hellen Design:

![Setup im hellen Design](img/de/setup-light.png)

Die Liste einer Kategorie beginnt am linken Rand des Panels und ist 984px
breit. Ihr sichtbarer Bereich ist 428px hoch und umfasst 6 ganze Zeilen.
Darunter steht eine 48px hohe Leiste mit drei Spalten: Kategoriename,
KATEGORIE ZURÜCKSETZEN und SPEICHERN. Eine
Zeile ist 64px hoch bei 70px Zeilenabstand: der Name der Einstellung in der
Schrift 20 x 36px, ihre Hilfezeile darunter in der Schrift 10 x 20px, ihr
Wert in der Schrift 12 x 24px. Für Werte, die nicht zwischen die Tasten passen, ist die Schrift
10 x 20px vorgesehen. Keine SETUP-Einstellung braucht sie, weder auf
Englisch noch auf Deutsch. Die Leiste endet bei y
552 des Panels, 4px über dem Alarmband ([Das Alarmband](#das-alarmband)).
Ein Alarm verdeckt deshalb weder Zeilen noch Tasten, auch nicht KATEGORIE
ZURÜCKSETZEN oder SPEICHERN. Das gilt für die Kacheln und die Listen.

![PANEL](img/de/setup-application.png)

![Dimmen nach: 7 getippt, 5min gespeichert, der Hinweis im Alarmband](img/de/setup-dim-stored.png)

Das Home-Feld führt eine Ebene nach der anderen zurück:

| Von | Das Home-Feld führt zu |
| --- | --- |
| der Liste einer Kategorie | den Kacheln; die Liste behält ihre Position |
| den Kacheln | dem Menü; mit einem ungespeicherten Wert zuerst der Warnung ([Mit ungespeicherten Werten verlassen](#mit-ungespeicherten-werten-verlassen)) |
| OUTPUTS, WI-FI, UPDATES, IOMCU | den Kacheln; OUTPUTS, aus MOTOR & ESC, SERVO oder RECEIVER geöffnet, dorthin zurück, WI-FI, von der Taste auf LOGS oder UPDATES geöffnet, ebenso. Eine Liste oder eine Tastatur, die auf einem davon offen ist, schließt zuerst ([Outputs](#outputs), [WLAN](#wlan)) |

Die SETUP-Kachel im Menü öffnet immer die Kachelübersicht. Beim Verlassen
von SETUP wird nichts gespeichert, weder aus der Übersicht noch aus einer Liste.

Sprache unter PANEL schaltet die ganze Oberfläche ab dem nächsten Bild
zwischen Englisch und Deutsch um, ohne Neustart. Was ihr folgt, was Englisch
bleibt und warum: [Sprache der Oberfläche](Language-de.md). Ein Finger
schiebt legt in derselben Kategorie fest, ob sich die vergrößerte
Aufzeichnungsgrafik mit einem Finger verschieben lässt. Die Einstellung ist
standardmäßig aus; Einzelheiten stehen unter [Logs](#logs). Tastaturtransparenz legt fest, wie viel des
Texts durch die Tastatur des Texteditors scheint: AUS, 25% oder 50%,
standardmäßig AUS; beschrieben unter [Der Texteditor](#der-texteditor).
Demo-Modus blendet das Wasserzeichen SIMULATION aus und lässt den SIM-Chip des
Bands stehen ([Das Statusband](#das-statusband)). Hardware-STOP,
standardmäßig AUS, zeigt den Heartbeat-Fehler als HWSTOP statt FEHLER 10
([HWSTOP](#hwstop)). Über rcbench öffnet ABOUT
([PANEL: Über rcbench](#panel-über-rcbench)).

![PANEL gescrollt: Hardware-STOP gespeichert EIN, Über rcbench, die Überschrift ERWEITERT](img/de/setup-hw-stop.png)

Diese Listen mit mehr als 12 Zeilen, also mehr als zwei Ansichten zu je 6,
enden mit ihren seltenen Zeilen unter einer 34px hohen Überschrift:

| Liste | Zeilen darüber | Überschrift | Zeilen darunter |
| --- | --- | --- | --- |
| PANEL | 10 | ERWEITERT | Kontrast, Ein Finger schiebt, Tastaturtransparenz, Demo-Modus |
| WIRELESS, IMU | 13, dazu Letzter Fehler, solange es einen gibt | ERWEITERT | Frames, C6-Version, IMU-Rate, IMU-Algorithmus, IMU-Filter, IMU-Einschwingzeit, IMU-Genauigkeit |
| WIRELESS, WINKELMODUL | 14 | ERWEITERT | Modul-Filter, Modul-Einschwingzeit, Modul-Genauigkeit |

SERVO MODUL auf WIRELESS hat 15 Zeilen und keine Überschrift: SAFE Modul wirkt
beim Drücken und steht zuletzt, damit kein Ziehen zu einer Zeile darunter auf
ihm beginnt. Jede andere Liste hat höchstens 12 Zeilen.

Sechs Einstellungen werden gespeichert, ohne den Firmwarebetrieb zu
beeinflussen. Zellen, Kapazität und Innenwiderstand erscheinen unter
MOTOR & ESC. Ein Schlüssel `units` im Speicher des Panels wird beim
nächsten Start gelöscht; eine Einstellungsdatei, die ihn enthält, lädt, und
die Zeile wird übersprungen. Vibration, Optischer Tacho und Tacho-Pin haben
gespeicherte Schlüssel, aber keinen Eintrag unter SENSORS. Rampengrenze
beeinflusst nur die Änderungsrate des simulierten Prüfstands.

### Tasten und Liste

Die Tasten `-` und `+` einer Zeile (`<` und `>` bei einem Schalter oder einer
Auswahl) ändern ihren Wert um einen Schritt. Ein geänderter Wert gilt sofort;
SPEICHERN entscheidet, ob er einen Neustart übersteht
([Werte behalten](#werte-behalten)). Eine Zahl bleibt an den Enden ihres
Bereichs stehen, ebenso die INA228-Adresse, die Tasten `-` und `+` hat: 0x40
bis 0x4F. Ein Shunt unter SENSORS nimmt 0 (AUS) oder 5,0 bis 1000,0mΩ:
`+` von AUS gibt 5,0 und `-` von 5,0 gibt AUS. Ein Schalter oder eine
Auswahl springt vom letzten Wert auf den ersten.

- **Tippen.** Beim Abheben ändert die Taste den Wert um einen Schritt.
  Das gilt nur für den Finger, der sie gedrückt hat: Er muss innerhalb der
  Taste liegen und darf in x und y höchstens 8px vom Aufsetzpunkt entfernt sein. Die Taste wird ab dem Aufsetzen gedrückt gezeichnet.
- **Halten.** Eine gehaltene Taste ändert den Wert erstmals 0,45s nach dem
  Aufsetzen, danach 8-mal pro Sekunde und ab 2,25s 30-mal pro Sekunde.
  Nach 1,00s sind es 5 Schritte, nach 3,00s 38. Beim Abheben kommt kein
  weiterer Schritt hinzu. Das Halten endet, wenn der
  Finger mehr als 8px vom Aufsetzpunkt entfernt oder außerhalb der Taste
  ist.
- **Scrollen.** Eine senkrechte Wischbewegung von mehr als 8px scrollt die
  Liste. Sie kann überall in der Liste beginnen, auch in den Tastenspalten,
  und ändert keinen Wert. Der Balken rechts der Liste, 12px breit, zeigt die
  Position und nimmt keine Berührung an. Eine Liste, die in ihre 428px
  passt, hat keinen Balken.
- Eine Taste ist 56 x 48px gezeichnet und nimmt ihre Spalte, 56px breit,
  über die 64px ihrer Zeile. Die 6px zwischen zwei Zeilen gehören zu keiner
  Taste.
- **Tastenfeld.** Ein Tipp auf den Wert einer Zahl, die 166px zwischen
  ihren Tasten `-` und `+`, öffnet das Tastenfeld über der Liste und der
  Leiste: 1004 x 482px, Tasten von 241 x 85px, sein Fuß 4px über dem
  Alarmband. Es nennt die Einstellung, ihren Bereich und ihre Einheit, zeigt
  den Wert blass, bis eine Ziffer getippt ist, und nimmt so viele Stellen
  nach dem Punkt, wie der Schritt hat: eine für die 0,1mΩ eines Shunts,
  keine für einen Pin. OK setzt den Wert, wie ein Schritt ihn setzt: Er gilt
  sofort, SPEICHERN behält ihn. Ein Wert zwischen zwei Schritten wird auf
  den näheren Schritt gesetzt: 73% Helligkeit sind 75%. Ein Hinweis im
  Alarmband nennt für 4s den gespeicherten Wert und den Schritt:
  `Dimmen nach: 5min gespeichert, Schritte von 5min.` nach 7 für Dimmen
  nach. Ein Wert außerhalb des Bereichs lässt das Tastenfeld offen und
  nennt den Bereich in der Warnfarbe. Ein Wert im Bereich, den die Tasten nie erreichen, lässt es
  ebenfalls offen und nennt statt des Bereichs den Grund in der Warnfarbe:
  `0 oder 5.0 bis 1000.0mΩ` für einen Shunt zwischen 0 und 5,0mΩ,
  `0 oder 10 bis 32767mA` für eine Stromgrenze zwischen 0 und 10mA,
  `Zulässige Bus-Pins: 0 4 6 14 16 18 20 26` für einen Pin für
  Sensor-SDA, den der Bus nicht haben kann, `Zulässige Abgriff-Pins: 0 1
  2 4 5 6 7 13 14 15 16 17 18 19 20 21 22` für einen Abgriff-Pin, den das
  Modul nicht herausführt, und `Der andere PD-mini-Pin hat diesen GPIO: Wähle einen anderen` für
  den GPIO, den der andere PD-mini-Pin hält. Die Pinlisten entstehen aus
  `settings_sense_sda_valid()` und `settings_tap_pin_valid()`, den
  Prüfungen, nach denen die Tasten der Zeilen gehen. Die nächste Eingabe zeigt wieder den Bereich. Das
  Tastenfeld eines
  Pins hat keine Taste `+/-`: -1, ein nicht gesetzter Pin, wird mit `-`
  gesetzt. Eine Zahl zeigt so viele Stellen nach dem Punkt, wie ihr Schritt
  hat, damit die Zeile zeigt, was das Tastenfeld nimmt: 1.25A, nicht
  1.2A.
  ABBRECHEN, OK ohne getippten Wert und das Home-Feld schließen es und ändern
  nichts; das Verlassen von SETUP schließt es ebenfalls. Nichts darunter
  nimmt einen Druck an. Schalter, Auswahlen, INA228-Adresse und Sensor-SCL öffnen kein Tastenfeld.
  Eine Wischbewegung, die auf einem Wert beginnt, scrollt die Liste und
  öffnet ebenfalls kein Tastenfeld. Der Zustand des Prüfstands sperrt das
  Tastenfeld nicht. Er sperrt die Tasten einer Zeile, `Bilddrehung`,
  solange der Prüfstand ARMED ist
  ([PANEL: Bilddrehung](#panel-bilddrehung)).
- Nur ein Finger gleichzeitig: Solange einer drückt oder scrollt, bewirkt
  ein zweiter Finger auf diesem Bildschirm nichts.

Zwei Grenzen:

- Bleibt ein Finger vor dem Scrollen mindestens 0,45s auf einer Taste,
  hat er bereits eine Wertänderung ausgelöst. Das zählt als Halten.
- Fehlt ein Kontakt in einem Report des Touch-Controllers, wird das als
  Abheben und erneutes Aufsetzen erkannt. Liegt der neue Kontakt auf einer
  Taste und hebt dort ohne Bewegung ab, zählt er als Tippen. Wie oft der
  GT911 einen bewegten Kontakt in einem Report auslässt, ist nicht gemessen.

### PANEL: Bilddrehung

`Bilddrehung` dreht Bild und Touch-Koordinaten um 180°, wenn das Panel
kopfüber eingebaut ist.

| Einstellung | Werte | Standard |
| --- | --- | --- |
| `Bilddrehung` | NORMAL, 180° | NORMAL |

![Bilddrehung auf 180°, während der Prüfstand ARMED ist: die Zeile hat keine Tasten](img/de/setup-rotation.png)

- Der Flush dreht das Bild. Bei 180° zeichnet jeder Bildschirm das aufrechte
  Bild in einen logischen Puffer, je einen neben den beiden Framebuffern
  (2 x 1.228.800 Byte PSRAM, Pseudo-Static RAM, beim Start in beiden
  Einstellungen belegt). Jeder Flip kopiert, was der Frame gezeichnet hat,
  als höchstens 8 Rechtecke aus 16-zeiligen Bändern in den Framebuffer,
  den das Panel abtastet, um 180° gedreht, über die PPA (Pixel-Processing
  Accelerator) des ESP32-P4. NORMAL zeichnet direkt in den Framebuffer und
  kopiert nichts. Die eigene Scanrichtung des EK79007 (DCS-Befehl 0x36,
  DCS: Display Command Set) kann das Bild auf diesem Board nicht drehen:
  Der Strap an seinem PINCTL-Pin hält die Scanrichtung fest, beim Start wie
  bei laufendem Video.
- Die Kopie läuft in der Render-Schleife, im Flip. Die Control-Task, der
  STOP gehört, wartet nie auf sie. Ihre Zeit je Flip ist der Wert `TURN`
  der Konsole. Auf SERVO LIVE beim Schwenken, ARMED, las ein Lauf am
  Prüfplatz TURN 3,8 bis 4,8ms und 30,2fps, gegen 39 bis 45fps bei NORMAL:
  mit der Kopie braucht jeder Frame zwei Panel-Frames
  ([Performance](Performance-de.md#auf-dem-board)). Auf dem Host kopiert
  SERVO LIVE beim Schwenken im Mittel 77.093px je Frame, MOTOR & ESC LIVE
  bei ARMED 192.911px, ein ruhender Bildschirm 0px (`test_gfx_turn`).
- Die Touch-Koordinaten werden mit dem Bild gedreht. Ein Kontakt am
  logischen Pixel (x, y) bei NORMAL liegt bei 180° an
  (1023 - x, 599 - y). Bild und Touch verwenden dasselbe Flag. Der Flip
  setzt es, sobald der gedrehte Frame auf dem Display erscheint. Jeder Bildschirm, das Band,
  STOP und die Sicherheitsregeln sehen in beiden Einstellungen logische
  Pixel.
- Kontakte des Touch-Injectors sind in beiden Einstellungen logische Pixel
  und drehen sich nicht. Station-Skripte und die Koordinaten im README des
  Injectors gelten in beiden.
- Eine Änderung wirkt ab dem nächsten Frame, ohne Neustart. Dazu wird
  vollständig neu gezeichnet und zweimal vollständig kopiert. SPEICHERN
  behält die Änderung; beim nächsten Start erscheint bereits der
  Startbildschirm gedreht.
- Ein Flip, dessen Kopien länger als 50ms brauchen oder den die PPA
  ablehnt, schickt seinen Frame ungedreht hinaus. Bild und Touch sind ab
  diesem Frame NORMAL, das Band sagt `Bilddrehung 180° gescheitert, NORMAL ist an. Starte das Panel für einen neuen Versuch neu.`, und die Konsole sagt `rotation 180 off: PPA
  timeout after <n> us` (oder `PPA error after <n> us`). Die gespeicherte Einstellung bleibt 180°, und
  der nächste Start dreht wieder. Beendet die PPA eine Kopie erst nach dem Timeout, schreibt sie deren
  Block nachträglich. Dieser Block bleibt gedreht, bis der Bildschirm ihn
  neu zeichnet.
- Die SRM-Einheit der PPA (Scale, Rotate, Mirror) läuft mit Espressifs
  Workaround für den Hardwarefehler DIG-734 bei jeder Kopie, so wie
  Espressifs esp_lvgl_adapter 0.6.4 ihn patcht
  (`firmware/panel/ppa_dig734.cmake`).
- Solange der Prüfstand ARMED ist, bleibt die Einstellung gesperrt. Die
  Zeile hat keine Tasten, ihre Hilfezeile und das Band bei einem Druck zeigen
  `Nur bei SAFE einstellbar`, und KATEGORIE ZURÜCKSETZEN und VERWERFEN ändern sie nicht. Eine Drehung
  bewegt jedes Bedienelement unter dem Finger weg, STOP eingeschlossen. Es gilt dieselbe Regel wie für Leerlaufpuls und Vollgaspuls unter
  MOTOR & ESC, OPTIONEN: Änderungen sind nur bei einem Prüfstand in SAFE erlaubt.

### PANEL: Zeitzone und Uhr

Die Panel-Platine trägt keinen RTC-Chip (Real-Time Clock). Ihre Uhr ist die
Systemzeit des ESP32-P4 ([Aufbau](Building-de.md#die-uhr-des-panels)).

| Einstellung | Werte | Vorgabe |
| --- | --- | --- |
| `Zeitzone` | UTC, LONDON, BERLIN, HELSINKI, NEW YORK, CHICAGO, DENVER, LOS ANGELES, TOKYO, SYDNEY | BERLIN |

![PANEL bis zur Zeitzone gescrollt, auf LOS ANGELES](img/de/setup-time-zone.png)

- `Zeitzone` legt fest, in welcher Zone Dateizeitstempel geschrieben und
  angezeigt werden: die FAT-Zeitstempel auf der Karte, FILES INFO, die Dateiliste der
  Wi-Fi-Seite und die ZIP-Datei. Eine Änderung wirkt ohne Neustart ab dem nächsten Zeitstempel und Frame.
  SPEICHERN behält sie. Beim nächsten Start wird die Zone gesetzt, bevor
  die Karte eingebunden wird. Die
  Sommerzeit folgt der Regel jeder Zone: Berlin hat MEZ (UTC+1) und MESZ
  (UTC+2) vom letzten Sonntag im März 01:00 UTC bis zum letzten Sonntag im
  Oktober 01:00 UTC. Die Regeln sind POSIX-TZ-Zeichenketten in
  `shared/clock/wall_clock.c`.
- FAT speichert die Zeit einer Datei als Ortszeit im Moment des Schreibens,
  ohne Zone (`get_fattime()` von ESP-IDF liest `localtime_r()`). Ein späterer Zonenwechsel verschiebt bestehende Dateizeitstempel nicht:
  Eine um 12:00 geschriebene Datei zeigt auch nach dem Wechsel in eine
  1h zurückliegende Zone weiterhin 12:00.
- Die Zeile ist bei ARMED nicht gesperrt: Sie bewegt kein Bedienelement.
- Bei jedem Einschalten startet die Uhr ungestellt, bei 1970-01-01 00:00:00
  UTC. Eine Datei, die dann geschrieben wird, trägt 1980-01-01 plus die Zeit
  seit dem Einschalten, `1980-01-02 06:54` einen Tag und 6h 54min danach:
  FAT kennt kein früheres Datum. FILES INFO liest einen solchen Zeitstempel
  als `nicht bekannt`, und die Dateiliste der Wi-Fi-Seite lässt seine Zeit
  leer.
- Ein Software-Neustart erhält die Uhrzeit, etwa nach einem Firmware-Update
  oder einem Fehler. ESP-IDF hält die Systemzeit im RTC-Timer des ESP32-P4,
  den nur das Einschalten zurücksetzt. Der Timer zählt den Quarz Y3 der
  Platine mit 32.768kHz, oder den internen RC-Oszillator, wenn der Quarz
  nicht anschwingt ([Aufbau](Building-de.md#der-langsame-rtc-takt)). Mit
  dem Quarz beträgt die Abweichung höchstens etwa 30ppm, gemessen über
  65min. Auf dem RC ist sie kein fester Wert: 584ppm über 2h04min in einem
  Lauf, unter 15ppm über 1h51min in einem anderen. Die Abweichung summiert
  sich nur über einen Hardware-Reset; ein Software-Neustart
  (`esp_restart`) setzt die Uhr bei der nächsten Verbindung wieder auf die
  NTP-Zeit.
- Jede Verbindung mit dem Heimnetz fragt `pool.ntp.org` einmal über SNTP
  (Simple Network Time Protocol): die Release-Prüfung beim Start, NACH
  UPDATES SUCHEN und der Download unter [Updates](#updates) und das
  Heimnetz von WI-FI ([WLAN](#wlan)). Die Anfrage geht hinaus, sobald das
  Panel seine Adresse hat. Sie endet mit der Antwort oder nach 30000ms
  ohne Antwort, was zuerst kommt.
- Endet eine Verbindung während einer offenen Anfrage, bleibt das
  Funkmodul bis zur Antwort oder höchstens 30000ms eingeschaltet. Das gilt
  beim regulären Ende der Release-Prüfung, bei AUS auf WI-FI, beim Verlassen
  von WI-FI und nach 10min Leerlauf. Die Konsole sagt `wifi: radio held for
  the NTP answer, 30000ms at most from the request`. ARM, auch ein angefordertes, das Einschalten der Versorgung, der Beginn
  eines Aufzeichnungslaufs, STOP, eine Installation, START eines IOmcu-Updates,
  ein Ausfall des Funkmoduls, ein verlorenes Netz, 16 falsche Zugangscodes
  und eine neue WI-FI- oder GitHub-Sitzung schalten das Funkmodul sofort aus.
  Die Anfrage endet dann ohne Antwort, und die Uhr bleibt bis zur nächsten
  Verbindung unverändert. Wie lange eine Antwort in einem echten Netz
  braucht, ist nicht gemessen; im Heimnetz des Prüfstands kam die Antwort 7,2s
  nach der Adresse.
- Eine GitHub-Anfrage, die noch auf ihre Namensauflösung wartet, hält das
  WLAN nicht weiter aktiv. Das Funkmodul wartet höchstens 1,5s auf die
  Anfrage und schaltet sich dann aus. Die Auflösung endet erst, wenn lwIP
  sie aufgibt. Bis dahin
  startet keine neue Suche und kein Download.
- Nach jeder Verbindung nennt die Konsole die DNS-Server (Domain Name
  System), die das Heimnetz vergeben hat, in der Reihenfolge, in der lwIP
  sie fragt, zum Beispiel `wifi: dns 192.0.2.53, 192.0.2.1`.
- Aktuelle Einschränkung: Ein erster DNS-Server, der nicht antwortet,
  verzögert nach einer Verbindung jede Namensauflösung um etwa 7s, die der
  NTP-Anfrage wie die der Release-Prüfung. lwIP fragt einen Server bei 0s,
  1s, 2s und 4s und den nächsten bei 7s; ESP-IDF v6.1 bietet keinen der
  beiden Werte in seiner Konfiguration an.
- Eine Antwort stellt die Uhr und schreibt eine Konsolenzeile: den Server,
  die gesetzte Zeit in UTC und wie weit sie die Uhr bewegt hat, zum Beispiel
  `ntp: pool.ntp.org set 2026-10-24 14:03:12 UTC, offset +1792739352.345s from the old clock`.
  Keine Antwort: `ntp: no answer from pool.ntp.org in 30000ms; clock unchanged`.
  Eine zuvor beendete Verbindung: `ntp: join ended before an answer from pool.ntp.org; clock unchanged`.
- Bei jedem Start nennt die Konsole den langsamen Takt, den der RTC-Timer
  zählt: `clock: rtc slow clock 32k crystal, 32768.012Hz calibrated`, oder
  als Warnung `clock: rtc slow clock internal RC, 136012.345Hz calibrated:
  the 32k crystal did not start`.
- Bei jedem Start meldet die Konsole den Zustand der Uhr: `clock: not set
  (...s since 1970); file dates read 1980 until an NTP answer` nach dem
  Einschalten, oder die über einen Neustart behaltene Zeit in UTC und in der
  Zone.
- Der Access Point (WI-FI ohne Heimnetz) hat keinen Weg nach draußen und
  fragt keinen Zeitserver. Ein Panel, das nur den Access Point nutzt, behält
  Dateizeitstempel im Jahr 1980.
- Die Uhr im Band (`04:17`) ist die Zeit des Laufs seit ARM, nicht die
  Uhrzeit. Laufaufzeichnungen zählen ihre Zeitspalte ab dem Start des Laufs, und die
  Berichte (ATESTnnn.TXT, LIMITnnn.TXT) tragen kein Datum: Der Zeitstempel
  der Datei ist ihr Datum.

### PANEL: Dimmen nach

`Dimmen nach` regelt die Hintergrundbeleuchtung herunter, wenn niemand das
Panel berührt und der Prüfstand ruht.

| Einstellung | Bereich | Vorgabe |
| --- | --- | --- |
| `Dimmen nach` | 0 bis 60min in Schritten von 5 | 0 |

- Nach den eingestellten Minuten ohne Touch-Ereignis sinkt das
  Tastverhältnis der PWM (Pulsweitenmodulation) der Beleuchtung an GPIO32
  von 100% auf 20%. 0 dimmt nie. Wie viel Licht 20% Tastverhältnis geben,
  ist nicht gemessen.
- Gedimmt wird nur, solange der Prüfstand ruht, nach denselben Bedingungen
  wie beim Popup des Screenshots ([Das Popup](#das-popup)): SAFE ohne
  wartendes ARM, Netzteil und PROG 5V aus, nichts am Servo Modul an, kein
  Port gehalten, keine
  Programmiersitzung, kein Kartenauftrag, kein Sweep, kein Test, kein
  LIMIT RUN, kein ESC-STICK-Lauf, kein Update, kein FAULT-Bit und keine
  offene Aufzeichnung. Ein Frame, der eine davon findet, setzt sofort 100%
  und startet die Minuten neu. Ein Prüfstand bei ARMED oder ein
  eingeschalteter Ausgang steht nie hinter einem gedimmten Bild.
- FAULT 01, LINK_SILENT, allein zählt nicht. Der IOmcu meldet es nach
  einem Neustart des Panels, und es steht bis zum nächsten ARM, bis zum
  2s-Halten von EIN einer Versorgung oder bis zum Lösen von STOP. Jedes
  andere FAULT-Bit hält das Bild hell, mit oder ohne Bit 01. Der Chip
  FAULT im Band zeigt Bit 01 weiter, und das Popup des Screenshots wartet
  weiter darauf.
- Eine Zeile auf dem Weg ins Fehlerprotokoll der Karte zählt nicht. Das
  Popup wartet auf sie, damit Screenshot und Zeile die Karte nicht
  gleichzeitig nutzen. Der Link-Bericht schreibt eine alle 5s, solange
  die Verbindung zum IOmcu fehlt.
- Jedes Touch-Ereignis setzt 100% und startet die Minuten neu.
- Der Druck, der auf einem gedimmten Bild aufsetzt, weckt es nur. Sein
  DOWN, seine MOVEs und sein UP erreichen keine Seite, er öffnet, stellt
  und schaltet also nichts. Ein zweiter Finger, der aufsetzt, während der
  erste liegt, ist ein normaler Druck.
- Ein Druck in einem Frame, der den Prüfstand nicht ruhend findet, wird nie
  zurückgehalten, auch wenn das Bild vom Frame davor noch gedimmt ist:
  AUSGANG AUS, DISARM oder ABBRECHEN wirkt beim ersten Druck.
- Ein Druck auf STOP zählt immer: Auf einem gedimmten Bild stoppt er den
  Prüfstand bei seinem DOWN wie auf einem hellen und weckt das Bild. Der
  Steuertask des Panels wendet ihn an, bevor die Render-Schleife ihn sieht.
- Ein Kontakt, der beim Dimmen auf dem Glas lag, behält seinen Besitzer:
  Sein nächstes MOVE oder UP weckt das Bild und erreicht die Seite, auf der
  er gedrückt hat.
- Eine Drehung des Drehknopfs weckt das Bild nicht.
- Eine Drehung, ein PRESS oder ein HOLD des M5Stack Dial weckt es und
  startet die Minuten neu. Auf einem ruhenden Prüfstand tut die Eingabe,
  die es geweckt hat, sonst nichts; auf einem Prüfstand, der nicht ruht,
  und bei einem HOLD auf MOTOR & ESC oder einem SERVO-Bildschirm wirkt sie
  auch ([Navigation und SET](Dial-de.md#navigation-und-set)).
- Die Regel ist `shared/ui/frame/screen_dim.c`, gehalten von `test_screen_dim`;
  die Render-Schleife setzt das Tastverhältnis mit
  `board_backlight_percent()`, wenn es sich ändert.
- Die Konsole gibt den Zustand der Regel alle 300 Frames aus, 5,0s bei
  60,4fps ([Leistung](Performance-de.md#auf-dem-board)):

  ```text
  I (…) rcbench: dim: after 5min awake, 37s since touch UP id 0x81 injector, PWM 100%
  ```

  Die Einstellung, gedimmt (`dim`) oder hell (`awake`), die ganzen
  Sekunden, seit die Minuten zuletzt neu starteten, was sie neu startete,
  und das zuletzt gesetzte Tastverhältnis. Die Ursache ist `start`,
  `touch <DOWN|MOVE|UP> id 0x<id> <glass|injector>`, `busy <Bedingung>`
  mit der ersten Bedingung des Popups, die nicht ruht (`armed`, `supply`,
  `recording` und die anderen), oder `off` bei 0 Minuten. Eine Track-ID
  mit gesetztem Bit 0x80 ist ein Kontakt des Touch-Injektors neben dem
  Glas.

### PANEL: der Drehknopf

Ein magnetischer Winkelsensor MT6701 unter 0x06 steuert den Regler des
aktiven Prüfstandsbildschirms: das Gas auf MOTOR & ESC oder das Horn auf
SERVO. Er liegt an einem eigenen Bus auf IO30 (SDA) und IO31 (SCL) des
Headers P3 (I2C: Inter-Integrated Circuit). Verdrahtung:
[Bauen](Building-de.md#verdrahtung-des-drehknopfs). Andere Bildschirme
ignorieren ihn.

| Einstellung | Bereich | Standard |
| --- | --- | --- |
| `Drehknopf` | AUS, EIN | AUS |
| `Drehknopfbereich` | 90 bis 720deg in Schritten von 10 | 270deg |

`Drehknopfbereich` ist der Knopfwinkel, der den Regler über seinen ganzen Weg
bewegt. Bei 270deg bewegt eine Vierteldrehung das Gas um 33,3 Punkte und das
Horn über ein Drittel seines Wegs von -Weg bis +Weg.

- Die Drehung verändert den Wert relativ; die absolute Knopfstellung gibt
  keinen Zielwert vor. Die Änderung wird zum Gas oder Hornwinkel addiert
  und bei 0 und 100% beziehungsweise an den Wegenden begrenzt. Drehst du
  über ein Ende hinaus und zurück, bewegt sich der Wert von diesem Ende aus.
- Der Knopf schaltet nicht auf ARMED. Dafür bleibt das Halten der ARM-Taste nötig.
- Die erste Messung nach dem Einschalten oder nach einem Sensorausfall
  setzt nur die Referenz. Sie bewegt den Regler nicht, auch wenn sich der
  Knopf während des Ausfalls gedreht hat.
- Der Sensor wird alle 10ms ausgelesen, bei fehlender Antwort alle 100ms. Eine Abfrage sind drei Lesezugriffe, 0x03, 0x04 und noch einmal
  0x03, jeder mit 5ms Bus-Timeout; ein NACK oder ein Timeout bei einem davon
  gilt als keine Antwort. Solange der Knopf keine Referenz hat, geht eine
  Adressprobe an 0x06 voraus (nur das Adressbyte), und die Lesezugriffe folgen
  nur, wenn sie bestätigt wird. Eine Abfrage, deren zwei 0x03-Bytes sich
  unterscheiden, bewegt nichts und behält die Referenz. Ein High-Byte, das sich
  zwischen den zwei 0x03-Lesezugriffen ändert und wieder zurückändert, wird
  angenommen; ein Schritt von bis zu 64 Zählern (0,52% des Wegs bei 270deg)
  an einem Reglerende bleibt also möglich; wie oft, ist nicht gemessen. Der Sensor meldet über I2C keinen
  Magnetstatus, also ist eine Antwort ein Messwert. Ein Sprung von mehr als 90deg zwischen zwei Messungen
  gilt als Störung und wird verworfen.
- Ein Finger auf dem Gas-Track oder dem SERVO-Zifferblatt hat Vorrang vor
  dem Knopf. Das gilt während der Berührung und für den gesamten Frame,
  in dem der Finger das Bedienelement berührt, auch wenn er darin abhebt. Auf SERVO übernimmt der Knopf die Hornsteuerung weder bei einem laufenden
  oder pausierten Sweep noch während eines Testlaufs oder bei geöffnetem
  Einstellungsfeld.
- Ein Frame, der Touch-Ereignisse verloren hat, verwirft die Bewegung des
  Knopfs zusammen mit den Gesten, ebenso ein Frame, in dem der Router
  überhaupt navigiert hat, auch weg vom Bildschirm und zurück. Das Kommando
  des Knopfs geht mit dem nächsten Frame hinaus; findet dieser Frame zuerst
  verlorene Touch-Ereignisse, wird das Kommando zurückgenommen, und der
  Regler kehrt auf seinen Wert vor dem Knopf zurück.
- Der Knopf ersetzt nur Gas- oder Hornpositionsbefehle. Wartet ein anderes
  Kommando auf den Frame, etwa ein gerade abgeschlossener Wechsel auf ARMED,
  ein Wechsel auf SAFE, das Zurücksetzen der Spitzen oder eine Freigabe,
  wird die Knopfbewegung dieses Frames verworfen und nicht nachgeholt.
- Auf SERVO hat eine Drehung in SAFE keine Wirkung und wird nicht
  nachgeholt. ARM setzt das Horn auf die Ruhelage; die nächste Drehung
  beginnt dort. Ein vorgemerkter, noch nicht gesendeter Drehbefehl wird beim
  Wechsel auf SAFE oder bei STOP zurückgenommen. Auch auf MOTOR & ESC
  bleiben Drehungen in SAFE ohne Wirkung. Der Wechsel auf SAFE setzt den
  Schieberegler auf 0%; die nächste Drehung nach ARM beginnt dort.
- Der Bus des Knopfs ist der zweite I2C-Controller des ESP32-P4, und nichts
  sonst von der Platine liegt an ihm. Das Panel legt weder den Knopf noch ein
  anderes selbst angeschlossenes Gerät auf 0x14 oder 0x5D, die beiden
  Adressen des Touch-Controllers GT911 am Touch-Bus, oder auf eine, die die
  I2C-Spezifikation reserviert, 0x00 bis 0x03 und 0x78 bis 0x7F.
  Ohne Sensor sendet `Drehknopf` EIN alle 100ms eine unbestätigte
  Adressprobe an 0x06. Im Busmodell der Host-Tests ändert das sonst nichts. Am Panel ist es
  nicht gemessen: 0x00 bis 0x07 sind auf dieser Platine nicht gescannt.
- Ohne antwortenden Knopf zeigt RUDER an seiner Stelle -10us und +10us:
  solange `Drehknopf` AUS ist oder EIN und die letzte Abfrage unbeantwortet
  blieb ([Ruderausschlag](Servo-de.md#ruderausschlag)). Ein Sensor, der
  ohne Magnet darüber antwortet, gilt als antwortend, da er keinen
  Magnetstatus meldet: die Tasten bleiben ausgeblendet, bis `Drehknopf` AUS
  ist.
- Der Knopf ist an Hardware nicht gemessen: seine Drehrichtung, sein Rauschen
  und sein Verhalten ohne Magnet darüber.

### PANEL: der Fokus des M5Stack Dial

Ein verbundenes M5Stack Dial navigiert das Menü, SETUP, die Kacheln von
SERVO und seine Liste OPTIONEN, die Platinenansicht von OUTPUTS, MODELL,
SUCHE von WIRELESS, die Auswahllisten und die Warnung beim Verlassen, solange der Prüfstand SAFE
ist ([Navigation und SET](Dial-de.md#navigation-und-set)). Ein 2px-Rahmen
in der Akzentfarbe markiert den Eintrag im Fokus; eine Rastung bewegt ihn
einen Eintrag weiter und läuft an beiden Enden um. PRESS tippt den Eintrag,
HOLD tut, was das Home-Tag tut. Eine Zahl, die das Ziffernfeld nimmt, wird
auf ihrem Ziffernfeld durch Drehen eingestellt: PRESS ist OK, HOLD ist
ABBRECHEN. Kein Rahmen erscheint, solange das Dial AUS oder nicht verbunden
ist, bei ARMED, bei offener Hilfe, offenem Screenshot-Popup oder offener
Tastatur und auf jedem anderen Bildschirm.

### PANEL: Über rcbench

![ABOUT oben](img/de/setup-about.png)

Über rcbench, die letzte Zeile von PANEL über ERWEITERT, öffnet ABOUT über
die ganze Breite. Seine Spalte zeigt 17 Zeilen zu 24px, von y 8 bis 416 im
Körper, und einen 56px breiten Scrollbalken bei x 960. Von oben:

| Teil | Zeilen |
| --- | --- |
| rcbench | die Version der Panel-Firmware, wie UPDATES sie zeigt; die der IOmcu-Firmware mit ihrem `-rcN`, sobald der IOmcu sie genannt hat, sonst `unbekannt: kein IOmcu hat geantwortet` |
| Der Designer | `Design: Julian Wingert`, `Implemented by Claude and Julian`, `Copyright 2026 Julian Wingert`, `RCBench@doesnt.fly` |
| LIZENZEN | Firmware und Software unter der MIT License, die Hardware-Entwürfe in `hardware/` unter CC BY-NC-SA 4.0 (`hardware/LICENSE`), das Repository `github.com/subtilitas/rcbench` |
| MARKEN | der Hinweis zur beschreibenden Nennung aus `NOTICE`: KST, CHASERVO, Hitec und jeder andere Name gehören ihren Inhabern und beschreiben nur die Kompatibilität |
| FREMDKOMPONENTEN: PANEL-FIRMWARE | 18 Komponenten: Name und Version, SPDX-Kennung, Copyright-Zeilen |
| FREMDKOMPONENTEN: IOMCU-FIRMWARE | 8 Komponenten; das Panel-Image enthält das IOmcu-Image |
| DESIGN- UND PROTOKOLLREFERENZEN | die LZMA-Spezifikation und heeen/supvan-cups; keine der Firmwares enthält Code daraus |
| LIZENZTEXTE UND HINWEISE | Copyright-Zeilen und Lizenztext jeder Komponente, die Apache License 2.0 einmal am Ende |

![ABOUT um 8 Zeilen gescrollt: die Lizenzen, der Markenhinweis, die erste Komponente](img/de/setup-about-licences.png)

[Lizenzen](Licenses-de.md#wo-die-lizenztexte-stehen) zählt die Zeilen,
die die Liste der Spalte gibt. Ziehen auf ihr verschiebt sie um
eine Zeile je 24px, ausgehend von der Lage beim Drücken. Ein Druck auf den
Balken setzt die Mitte des Griffs unter den Finger, ein Druck auf den Griff
nimmt ihn, wo er gehalten wird, und Ziehen bewegt ihn: der Weg des Balkens
umfasst die ganze Spalte. SEITE HOCH und SEITE RUNTER in der Fußzeile
bewegen 17 Zeilen und sind auf der ersten und der letzten Seite gedimmt.
ZURÜCK und das Home-Tag führen zur Liste von PANEL zurück, in der Lage, in
der sie verlassen wurde. Jedes Bedienelement wirkt beim Loslassen eines
Tippens innerhalb von 8px um den Druckpunkt.

![ABOUT am Ende: die letzten Zeilen der Apache License 2.0](img/de/setup-about-end.png)

Tabelle und Texte stehen in `shared/ui/setup/about_gen.c`, das
`tools/gen_licenses.py` aus einer Liste schreibt; [Lizenzen](Licenses-de.md)
enthält dieselbe Tabelle, und `tools/gen_licenses.py --check` schlägt fehl,
wenn die Zeilen des Bildschirms oder die Seite von dieser Liste abweichen.

### SENSORS: die geteilte Ansicht

SENSORS fasst die vom IOmcu ausgelesenen Geräte und den QR-Scanner des
Panels in einer geteilten Ansicht zusammen. Links stehen 9 Einträge; rechts erscheinen die Einstellungen des
gewählten Eintrags. Die Bluetooth-IMU des Panels steht unter WIRELESS
([WIRELESS: die IMU und das Dial](#wireless-die-imu-und-das-dial)), in einer
geteilten Ansicht derselben Art.

![SENSORS, zwei Bausteine bestückt](img/de/setup-sensors.png)

Die linke Liste hat von Body-y 8 bis 440, 4px über dem Streifen, Platz für 9
Einträge von 220 x 48px im Abstand von 48px. SENSORS belegt alle 9, von oben
nach unten SENSORBUS, INA228, INA3221 0x40 bis 0x43, AS5600, PHASENABGRIFF
und SCANNER. Ein Eintrag nimmt
Berührungen über seine 48px an und zeichnet seine Karte 1px innerhalb seiner
Ober- und Unterkante, 2px zwischen zwei Karten. Jeder Eintrag zeigt seinen Namen in der Schrift 12 x 24px und darunter
seinen Zustand in 8 x 16px. Der gewählte Eintrag hat die helle Füllung und
die Akzentkante; beim Start ist der erste Eintrag gewählt. Die rechte Liste beginnt bei x 240 und ist 754px breit. Tasten, Wertfeld,
Tastenfeld und Scrollbalken sind wie in den übrigen Listen angeordnet.
Name und Hilfe einer Zeile haben 438px Platz, entsprechend 43 Zellen der
Schrift 10 x 20px.

| Eintrag | Zustand im Betrieb | Zeilen |
| --- | --- | --- |
| SENSORBUS | `GPIO 16 / 17`, `KEINE PINS GESETZT`, `VOM IOMCU ABGELEHNT`, auf dem Carrier `GPIO 16 / 17 VERLÖTET` | 3, immer |
| INA228 | ein Zustand der Tabelle unten, oder `ADRESSE WIE INA3221` | 4 |
| INA3221 0x40 bis 0x43 | ein Zustand der Tabelle unter [SENSORS: die INA3221-Bausteine](#sensors-die-ina3221-bausteine) | 10 |
| AS5600 | `EIN`, `VOM IOMCU ABGELEHNT` | 2 |
| PHASENABGRIFF | `EIN`, `VOM IOMCU ABGELEHNT` | 7 |
| SCANNER | ein Zustand der Tabelle unter [SENSORS: der QR-Scanner](#sensors-der-qr-scanner) | 12; 2 im ausgeschalteten Zustand |

- Bei einem ausgeschalteten Eintrag mit Einschaltzeile erscheint nur diese
  Zeile; sein Zustand lautet `AUS`. EIN blendet die übrigen Zeilen ein.
- Ein Eintrag wird beim Loslassen gewählt, wenn der Finger auf ihm bleibt
  und höchstens 8px vom Aufsetzpunkt entfernt ist. Eine weitere Bewegung
  wählt und verschiebt nichts. Ein geöffnetes Tastenfeld sperrt die
  Bedienelemente darunter.
- Jeder Eintrag behält seine Scrollposition beim Wechsel zu anderen
  Einträgen, Kacheln oder Kategorien. Beim erneuten Öffnen wird sie auf den
  dann verfügbaren Zeilenbereich begrenzt.
- Beim Wechsel des Eintrags bleiben ungespeicherte Änderungen erhalten.
  SPEICHERN und die Warnung beim Verlassen berücksichtigen alle Einträge.
- Die Rücksetztaste nennt den Eintrag, etwa `INA228 ZURÜCKSETZEN`, und setzt
  alle seine Zeilen zurück, auch ausgeblendete. Sie steht an der Stelle
  von KATEGORIE ZURÜCKSETZEN. Eine Wischbewegung, die auf ihr endet, aktiviert
  sie nicht.
- Die erste Spalte des Streifens nennt die Kategorie, wie auf jeder Liste.

Vibration und Optischer Tacho haben gespeicherte Schlüssel in dieser
Kategorie, aber keinen sichtbaren Eintrag. Ihre Werte bleiben gespeichert,
beeinflussen den Firmwarebetrieb jedoch nicht.

Der Drehknopf tut auf SETUP nichts: das Panel gibt eine Drehung nur an
MOTOR & ESC und SERVO weiter.

### SENSORS: die Strommonitore

Der IOmcu liest I2C-Strommonitore (I2C: Inter-Integrated Circuit) an einem
Bus auf zwei seiner Pins: einen TI INA228 im Strompfad des ESC, hier
eingestellt, und bis zu vier TI INA3221
([SENSORS: die INA3221-Bausteine](#sensors-die-ina3221-bausteine)). Die Zeilen
der Einträge SENSORBUS und INA228:

![SENSORS auf dem INA228](img/de/setup-sensors-ina228.png)

Der Zustand von INA228 ergibt sich aus der bestätigten SENSE-Konfiguration
und ihren Messungen (`sense_map_link_i228()`). Er verwendet die Begriffe der
[Tabelle der Bausteine](#sensors-die-ina3221-bausteine): `ONLINE`,
`SUCHT DEN BAUSTEIN`, `ANTWORTET NICHT`, `ANDERE ID ANTWORTET`,
`NOCH NICHT GESCHRIEBEN`, `NOCH NICHT AUSGELESEN`, `VOM IOMCU ABGELEHNT` für einen
abgelehnten Frame, abgelehnte Pins oder einen IOmcu ohne die Page SENSE, und
`KEINE BUS-PINS`. `ADRESSE WIE INA3221` weist auf einen bestückten Baustein mit derselben
Adresse hin. Dann wird keiner von beiden ausgelesen.

| Einstellung | Bereich | Standard | |
| --- | --- | --- | --- |
| INA228 | EIN, AUS | AUS | der Monitor im Strompfad des ESC |
| INA228-Adresse | 0x40 bis 0x4F | 0x45 | der MATEK I2C-INA-BM ab Werk; seine Lötbrücken geben 0x44 oder 0x41 |
| INA228-Shunt | 50 bis 20000µΩ, Schritte von 1µΩ | 200 | der des MATEK |
| INA228-Höchststrom | 1,0 bis 300,0A, Schritte von 0,1A | 204,8 | der Strom, für den der Messbereich eingestellt wird: er wählt den ADC-Bereich (ADC: Analog-Digital-Wandler) und sonst nichts. 300A ist das Auslegungsmaximum des Prüfstands; mehr lehnt der IOmcu ab. Seine Ablehnung eines Bereichs über 2000A Vollausschlag bleibt, und 300A am kleinsten Shunt, 50µΩ, erreichen sie nicht. Bis 40,96mV über dem Shunt nimmt er ±40,96mV, 78,125nV je Schritt; bis 163,84mV ±163,84mV, 312,5nV je Schritt; darüber lehnt der IOmcu das Paar ab |
| Sensor-SDA | −1, 0, 4, 6, 14, 16, 18, 20, 26 | 16 | GPIO des IOmcu (GPIO: General-Purpose Input/Output). `-` und `+` gehen von einem dieser Werte zum nächsten und halten bei −1 und bei 26. −1: die Pins sind nicht gesetzt, und auf der Page ist kein Bauteil eingeschaltet |
| Sensor-SCL | SDA + 1 oder −1 | 17 | der GPIO nach Sensor-SDA, und −1 mit ihm. Die Zeile zeigt den Wert und hat keine Tasten |
| Messbereichswarnung | EIN, AUS | EIN | die Bandmeldungen `Mehr Strom, als der INA228 zeigen kann. Erhöhe INA228-Höchststrom auf SENSORS.` und `INA3221 0x40 CH1 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.` ([die Meldungen](#sensors-die-ina3221-bausteine)). AUS unterdrückt nur diese beiden Meldungen: die Messwerte, die ÜBERSTEUERT-Markierungen in Plots und Lauf-Logs und die Zähler übersteuerter Messungen bleiben unverändert. Der Schlüssel ist `sns_clip`; die Einstellung wirkt sofort, und ein Messbereichsende, das bei AUS erreicht wurde, wird beim Einschalten nicht nachgemeldet |

Die Hilfe der beiden Zeilen nennt jeweils den zulässigen Wert zur
Einstellung der anderen Zeile: `Bis 300.0A an 200uΩ (163.84mV)` bei INA228-Höchststrom, `Bis 800uΩ bei
204.8A (163.84mV)` bei INA228-Shunt. Shunt in µΩ mal Höchststrom in A ist
höchstens 163840. Jeder Shunt nimmt einen Höchststrom von mindestens 8,1A, bei
20000µΩ; bis 546µΩ nimmt er die vollen 300,0A. 201µΩ bei 204,8A sind 41,16mV
und nehmen den weiteren Bereich; 203,7A bringen ihn in den engeren zurück. Ein
Paar über 163,84mV ist auf beiden Zeilen markiert und steht im Band: `INA228 Shunt x Höchststrom über 163.84mV: an 1000uΩ bis 163.8A. Prüfe SENSORS.`.

SDA und SCL sind das Paar eines I2C-Blocks: die GPIO-Nummer von SDA ist
modulo 4 gleich 0 oder 2, die von SCL 1 oder 3 auf demselben Block
((GPIO / 2) modulo 2). Auf dem RP2350-CAN, dessen Pins SETUP wählt, ist
Sensor-SCL der GPIO nach Sensor-SDA, ein solches Paar. Ein Board mit
gelöteten Pins hält sein eigenes Paar, und die Zeilen zeigen es ohne
Tasten: Board 4 hält SDA GPIO 4 und SCL GPIO 1. Sensor-SDA nimmt nur
die Pins eines solchen Paars, die das RP2350-CAN herausführt und nicht
reserviert: GPIO 2 fehlt, weil GPIO 3 der Heartbeat ist, GPIO 8 bis GPIO 12 gehören dem
CAN-Controller, und GPIO 22, GPIO 24 und GPIO 28 fehlen, weil das Modul GPIO 23, GPIO 25 und
GPIO 29 nicht herausführt. Die Regel ist die, nach der die SENSE-Page des
IOmcu ein Schreiben beurteilt (`link_sn_pins_pair()`,
`settings_sense_sda_valid()`). Ein Pin, den ein Ausgang, der PD mini oder der
Phasenabgriff hält, wird trotzdem angeboten, und der IOmcu lehnt ihn
ab. Mit Sensor-SDA auf −1 schreibt das Panel ENABLE 0, SDA 0 und SCL 0 auf
die Page.

Das Tastenfeld lehnt unzulässige Pins ab und zeigt statt des Bereichs die
nach derselben Regel zulässigen Pins. Bei eingegebenem GPIO 5 erscheint `Zulässige Bus-Pins: 0 4 6 14 16 18 20 26`.

![GPIO 5 für Sensor-SDA abgelehnt](img/de/setup-sda-why.png)

Pins werden mit dem Präfix GPIO angezeigt, etwa `GPIO 1`: im Tastenfeld,
in der Einstellungszeile und in der Rückfrage beim Verlassen ohne Speichern.
Auch der Bereich im Kopf des Tastenfelds verwendet es: `GPIO -1 bis 47`.

![Das Tastenfeld von Sensor-SDA, GPIO 1 getippt](img/de/setup-sda-keypad.png)

Beim Laden der Einstellungen wird `sns_scl` nicht gelesen. Sensor-SCL wird
aus dem gespeicherten Sensor-SDA abgeleitet; beim Speichern erhält der
Schlüssel diesen abgeleiteten Wert. Ein gespeichertes
Sensor-SDA außerhalb der Werte oben lädt als 16, ohne Alarm und ohne die
Einstellungen als geändert zu markieren.

Der Bus läuft fest mit 400kHz. Der IOmcu nimmt keinen anderen Takt an. Ein Messwert am oberen Ende des Bereichs des INA3221, 163,8mV über dem
Shunt, wird als übersteuert gezeigt und nie als Wert.

Das Panel schreibt die Einstellung 500ms nach der letzten Änderung auf die
SENSE-Page des IOmcu (Protokoll 4.7), nur bei einem Prüfstand in SAFE,
und nur, was von dem abweicht, was die Page hält: der IOmcu lehnt eine
Änderung ab, solange er Ausgänge treibt, und legt jede Änderung im Flash ab.
Bei jedem Verbindungsaufbau liest das Panel die Page zunächst aus.
Bereits übernommene Einstellungen werden daher nicht erneut geschrieben. Ändern sich die eigenen Werte eines Monitors, während beide eingeschaltet
sind, werden zunächst beide auf der Page aus- und danach wieder eingeschaltet.
So liegen die Bauteile auch während der Änderung nicht auf derselben Adresse. Einem IOmcu älter als 4.7 wird nichts
gesendet. Nachdem ein Schreiben angenommen ist, liest das Panel die Identität
des IOmcu erneut: die Capability-Bits 3 und 4 folgen der Einstellung,
und mit eingeschaltetem INA228 verliert die Kachel MOTOR & ESC ihre Marke
`SIMULIERT`.

Solange ein Monitor eingeschaltet ist, liest das Panel die 14
Nur-Lese-Register der SENSE-Page alle 50ms; solange der INA3221
eingeschaltet ist, die Kanalfenster der SERVO_SENSE-Page alle 50ms, jedes 50ms-Fenster
einmal. Mit einem IOmcu mit Protokoll 4.11 und CH1 unter den Kanälen
des INA3221 liest es außerdem alle 50ms SERVO_WIN, das die letzten vier
Fenster des Messkanals hält, und SENSE bis Register 31
([Link](Link-de.md#der-fenster-ring)). Mit einem IOmcu mit Protokoll 4.25
liest es SENSE_WIN_A und SENSE_WIN_B in jedem Poll, nach SERVO_WIN und höchstens alle 40ms, solange ein Baustein der
Page bestückt ist, für die Spalten der Laufaufzeichnung
([TABELLE](#tabelle-und-was-der-esc-meldet)).

Die Servoschiene hat zu jeder Zeit ein Messgerät: der Kanal des INA3221,
der das Ziel des Servotesters misst ([SENSORS](#sensors-die-ina3221-bausteine))
-- bei einem IOmcu älter als 4.25 CH1 des einen Bausteins, den SENSE liest
--, solange ein bestückter Baustein diesen Kanal hat, der IOmcu Protokoll
4.11 spricht, der
IOmcu die Einstellung hält, das Bauteil als INA3221 an einem Bus
antwortet, der nicht hängt, in den letzten 200ms ein Fenster mit
Strommessungen geschlossen hat, sein Reset-Zähler steht und all das seit
1000ms gilt; sonst der PD mini. Die Zeile STROM, die Zeile über dem Plot
und der Plot des SERVO-Bildschirms zeigen den Messwert des Messgeräts
([Servo](#servo)); der Servotest liest den PD mini, welches es auch ist.

Das Band meldet die Zustände jeweils einmal, nacheinander und nach
Dringlichkeit. Zwischen zwei Meldungen liegen mindestens 5s, damit auch
bei gleichzeitig auftretenden Zuständen beide lesbar bleiben. Es gilt
folgende Reihenfolge:

| Meldung | Wann |
| --- | --- |
| `Dieser IOmcu kann die Stromsensoren noch nicht lesen. Aktualisiere ihn über UPDATES.` | ein Monitor ist eingeschaltet, und der IOmcu spricht ein Protokoll älter als 4.7; gesagt beim Link-Aufbau und wenn ein Monitor eingeschaltet wird, während er antwortet |
| `SDA oder SCL der Sensoren nicht festgelegt. Prüfe SENSORS.` | ein Monitor ist mit einem Pin auf −1 eingeschaltet; auf der Page ist keiner eingeschaltet |
| `INA228 und INA3221 nutzen beide 0x40. Prüfe SENSORS.` | der INA228 auf der Adresse eines bestückten INA3221; keiner wird gelesen |
| `Sensor-Pins GPIO 16/GPIO 17 abgelehnt. Prüfe SENSORS.` | der IOmcu hat die Pins abgelehnt: an einen Ausgang gebunden, vom PD mini oder vom Phasenabgriff belegt oder reserviert; beide Monitore bleiben aus. 30s lang gezeigt oder bis zum Antippen, einmal je Änderung |
| `INA228-Shunt oder Höchststrom abgelehnt. Prüfe SENSORS.` | die Spannung über dem Shunt beim Höchststrom übersteigt 163,84mV, oder der Messbereich, den er ergibt, übersteigt 2000A; der INA228 bleibt aus |
| `INA3221-Einstellungen abgelehnt. Prüfe SENSORS.` | der IOmcu hat die Einstellung der INA3221 abgelehnt: die Zuordnung auf SENSE_MAP, bei einem IOmcu älter als 4.25 den Frame des einen Bausteins; der IOmcu behält, was er hielt |
| `INA3221 0x41 hat alle Kanäle aus. Prüfe SENSORS.` | alle drei Shunts eines bestückten Bausteins stehen auf AUS; keine Zuordnung wird geschrieben, bis einer wieder an ist, und die Zeile verlässt dann das Band |
| `Sensorbus blockiert, das Panel versucht ihn zu lösen. Bleibt es dabei, prüfe die Sensorkabel.` | der IOmcu fand SDA oder SCL auf low gehalten und taktet den Bus frei. Eine Leitung, die low liest, ohne dass etwas sie hält (Pins ohne angeschlossenes Bauteil und ohne Pull-up), ist das nicht: sie steigt innerhalb von 50µs am eigenen Pad-Pull-up des IOmcu (32 bis 86kΩ), und die Monitore gelten als nicht antwortend |
| `INA228 antwortet nicht unter 0x45. Prüfe Kabel und SENSORS.` | eingeschaltet, und 2,5s nach Annahme seiner Einstellung keine Antwort, oder keine Antwort mehr, nachdem er geantwortet hat. `eines unter 0x44. Stelle diese Adresse auf SENSORS ein.` wird angefügt, wenn der Adress-Scan des IOmcu dort etwas gefunden hat, wo das Bauteil sein könnte |
| `Gerät an 0x40 (1408h) ist kein INA3221 und bleibt ungenutzt. Prüfe die Adresse auf SENSORS.` | an der Adresse des Bauteils antwortet etwas mit einer anderen Identität |
| `Mehr Strom, als der INA228 zeigen kann. Erhöhe INA228-Höchststrom auf SENSORS.` | der INA228 hat im letzten 50ms-Fenster oder seit dem Schalten auf ARMED das Ende seines Bereichs gelesen; bei Messbereichswarnung AUS nicht gemeldet |
| `INA3221 0x40 CH1 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.` | ein Kanal des Bausteins, den SERVO_SENSE liest, hat das obere Ende seines Bereichs erreicht; der Strom ist sein Vollausschlag; bei Messbereichswarnung AUS nicht gemeldet |
| `Der IOmcu kann nicht speichern, ein Neustart verwirft alles. Starte ihn neu, dann SPEICHERN.` | STATUS-Fehlerbit 6: der IOmcu speichert in diesem Boot nichts, die Einstellung, die Bindungen und die Verdrahtung des Netzteils sind bei seinem Neustart verloren; einmal je Link-Aufbau gesagt |
| `Der Servostrom kommt vom PD mini. Aktualisiere den IOmcu auf 0.16.0 für den INA3221.` | der INA3221 ist mit CH1 eingeschaltet, und der IOmcu spricht Protokoll 4.7 bis 4.10: er hat keinen Fenster-Ring, und der PD mini ist das Messgerät der Servoschiene. Gesagt beim Link-Aufbau und wenn der INA3221 eingeschaltet wird, während er antwortet |
| `INA3221 hat sich zurückgesetzt. Prüfe seine Stromversorgung.` | der IOmcu fand den INA3221 mit seiner Einschalt-Konfiguration und hat ihn 1000ms später neu eingestellt; einmal je Reset gesagt. Die Fenster dieser 1000ms halten keine Messungen |

Eine abgelehnte Einstellung wird erst wieder geschrieben, wenn sie sich unter
SETUP ändert. Pins, die das Paar eines I2C-Blocks sind und abgelehnt wurden,
weil ein Ausgang, der PD mini oder die Platine einen davon hält, werden alle
5s ohne weiteren Alarm erneut angeboten; einen Pin unter OUTPUTS oder
SUPPLY freizugeben macht den Bus daher verfügbar. Ein bloßer Antwortausfall eines Monitors schaltet den Prüfstand nicht
auf SAFE.
Davon getrennt können die konfigurierten INA3221-Stromgrenzen den Prüfstand
abschalten, wie unten beschrieben.

Ein Einstellungsalarm verschwindet, sobald seine Ursache behoben ist,
auch vor Ablauf der 30s: `SDA oder SCL der Sensoren nicht
festgelegt.` und `INA228 und INA3221 nutzen beide 0x40.` mit der Änderung,
die die Einstellung richtigstellt, und eine Ablehnung, sobald der IOmcu den
Frame wie verlangt hält: sofort, wenn der Wert auf den zurückgestellt
wird, den die Page noch hält, sonst wenn das Schreiben des neuen Werts
übernommen ist, 500ms nach der letzten Änderung und bei einem Prüfstand in
SAFE (`sense_link_event_stands()`). Wurde eine Meldung vor ihrer Anzeige verdrängt und ist ihre Ursache beim
nächsten Anzeigeversuch behoben, entfällt sie. Meldungen aus Messungen
(keine Antwort, andere Kennung, Bereichsgrenze, blockierter Bus) bleiben
30s lang oder bis zum Antippen stehen.

#### Eine Zeile, die der IOmcu nicht hält

![SENSORS, Pins, die der IOmcu nicht übernommen hat](img/de/setup-unheld.png)

Die Markierung auf Sensor-SDA, auf AS5600 und auf den Zeilen des Phasenabgriffs
stellt auch den Zustand des Eintrags auf `VOM IOMCU ABGELEHNT`.

Weicht der Wert einer Zeile vom bestätigten Wert der IOmcu-Page ab, werden
Rand und Wert in der Warnfarbe markiert. Die Hilfezeile lautet `Der IOmcu nahm es nicht an: Stelle neu ein.`. Das Panel
vergleicht die Einstellung, die es verlangt, mit der, die die Page zuletzt
bestätigt oder zurückgelesen hat (`sense_link_unheld()`,
`tone_link_unheld()`). Die Marke gilt für die Zeilen der Strommonitore, für
Sensor-SDA und Sensor-SCL (eine Marke, die Pins sind ein Frame), für AS5600
und für die Zeilen des Phasenabgriffs in zwei Gruppen: Phasenabgriff,
Abgriff-Pin und die zwei Töne, sowie Tonsprung, Abgriff-Pause und Min.
Perioden. SENSORS markiert seine Zeilen je Baustein
([SENSORS: die INA3221-Bausteine](#sensors-die-ina3221-bausteine)).

| Die Marke steht | Bis |
| --- | --- |
| ab einer Änderung | das Schreiben bestätigt ist: 500ms nach der letzten Änderung, und bei den Strommonitoren erst bei einem Prüfstand in SAFE |
| auf einem Wert, den der IOmcu abgelehnt hat | der Wert auf einen geändert ist, den er annimmt; bei anderswo belegten Pins, bis der Versuch alle 5s angenommen wird |
| auf INA228 oder AS5600 auf EIN, während die Page das Bauteil aus hat | die Ursache weg ist: ein abgelehnter Frame, Sensor-SDA auf −1, der INA228 auf der Adresse eines bestückten INA3221, ein IOmcu älter als das Bauteil |
| nach einem Neustart des IOmcu oder einem Link-Aufbau auf dem, was seine Page anders liest | das Panel es geschrieben hat |

Ohne antwortenden IOmcu oder vor dem ersten Auslesen der Page nach dem
Verbindungsaufbau fehlt der Vergleichswert. Dann wird keine Zeile markiert.
AS5600-Mitte ist eine Einstellung des Panels und wird nie markiert. Die
Meldung im Band ist davon unabhängig und bleibt wie oben beschrieben.

### SENSORS: die INA3221-Bausteine

Für jeden der bis zu vier TI INA3221 gibt es einen eigenen Eintrag. Diese
Dreikanal-Strommonitore liegen am Sensorbus auf 0x40 bis 0x43. Jeder Eintrag
legt auch fest, was die einzelnen Kanäle messen.

Auf dem [rbmod-Carrier](Carrier-de.md#der-strommonitor) ist ein INA3221 auf
0x40 verlötet: 0x40 BESTÜCKT zeigt EIN, und seine drei Zeilen MISST zeigen
SCHIENE B, SCHIENE A und PROG PORTS 5V. Diese Zeilen haben keine Tasten und
die Hilfezeile `Auf Platine verlötet. Hier nicht änderbar.`. Die drei Schienen lassen sich weder in einer anderen Zeile noch auf einem
anderen Prüfstand auswählen.

Die erste Zeile jedes Eintrags:

| Einstellung | Bereich | Standard | |
| --- | --- | --- | --- |
| 0x40 bestückt bis 0x43 bestückt | EIN, AUS | AUS | ein INA3221 an dieser Adresse. Das DAOKAI-Modul nimmt 0x40 mit geschlossener A0-Lötbrücke nach GND. Ab Werk sind alle vier A0-Brücken offen, und die Adresse schwankt zwischen 0x40 und 0x41 |

Bei einem bestückten Baustein erscheinen neun weitere Zeilen, drei je
Kanal. Bei einem unbestückten Baustein bleiben sie ausgeblendet.

| Einstellung | Bereich | Standard | |
| --- | --- | --- | --- |
| 0x40 CH1 misst | KEINE, AUSGANG 1 bis AUSGANG 8, PORT 1 bis 4, NETZTEIL | AUSGANG 1 für 0x40 CH1, KEINE für jeden anderen Kanal | worin der Shunt des Kanals liegt: ein Ausgangskanal, ein Programmierport oder die Versorgungsschiene |
| 0x40 CH1 Shunt | AUS, 5,0 bis 1000,0mΩ, Schritte von 0,1mΩ | 100,0 | AUS: der Kanal wird nicht gelesen. Der R100 des DAOKAI misst bis 1,64A |
| 0x40 CH1 Grenze | AUS, 10 bis 32767mA, Schritte von 10mA mit den Pfeilen | AUS | ein 50ms-Fenster, dessen höchster Strom sie überschreitet, wird auf dem Band gesagt, und der Prüfstand schaltet auf SAFE mit dem Ausgang des Netzteils aus ([Sicherheit, Fehler](Safety-de.md#fehler)). AUS: keine Grenze |

Der niedrigste Kanal eines bestückten Bausteins mit Shunt, der NETZTEIL
misst, ist die Pieptonquelle von ESC STICK, solange der Phasenabgriff nicht
läuft: sein Shunt muss in der Leitung vom Netzteil-Ausgang zum ESC liegen
([Stick-Programmierung](StickProgramming-de.md#woher-die-pieptöne-kommen)).

Ein Tipp auf den Wert eines Shunts öffnet das Tastenfeld
([Tasten und Liste](#tasten-und-liste)). 44,4mΩ vom Standardwert 100,0
sind fünf Tasten, `4`, `4`, `.`, `4` und OK, wo `-` 556 Schritte braucht.
0 ist AUS; 0,1 bis 4,9 wird abgelehnt, und das Tastenfeld zeigt bis zur
nächsten Taste `0 oder 5.0 bis 1000.0mΩ` statt des Bereichs.
Eine Zeile GRENZE nimmt 0 (AUS) oder 10 bis 32767mA an; 1 bis 9 wird mit
`0 oder 10 bis 32767mA` abgelehnt.

![Das Tastenfeld von 0x40 CH1 Shunt](img/de/setup-sensors-keypad.png)

![3mΩ abgelehnt, der Grund statt des Bereichs](img/de/setup-sensors-why.png)

Unter dem Namen jedes Bausteins steht sein aktueller Zustand:

| Zustand | Wann |
| --- | --- |
| `ONLINE` | der IOmcu liest den Baustein, der als INA3221 antwortet |
| `SUCHT DEN BAUSTEIN` | die Einstellung ist angenommen, und der IOmcu hat den Baustein noch nicht gefunden: die ersten 2,5s |
| `ANTWORTET NICHT` | an der Adresse des Bausteins antwortet 2,5s nach der angenommenen Einstellung nichts, oder der Baustein hört auf zu antworten |
| `ANDERE ID ANTWORTET` | an der Adresse antwortet etwas mit einer anderen Identität |
| `NOCH NICHT GESCHRIEBEN` | eine Änderung wartet: 500ms nach der letzten Änderung, und nur bei einem Prüfstand in SAFE |
| `NOCH NICHT AUSGELESEN` | kein IOmcu antwortet, oder seine Page ist seit dem Link-Aufbau nicht gelesen |
| `VOM IOMCU ABGELEHNT` | der IOmcu hat die Zuordnung abgelehnt; er behält die, die er hielt |
| `ALLE KANÄLE AUS` | alle drei Shunts des Bausteins stehen auf AUS: keine Zuordnung wird geschrieben |
| `INA228 AN DIESER ADRESSE` | der INA228 ist auf der Adresse des Bausteins eingeschaltet: der Baustein bleibt aus der Zuordnung und der INA228 aus |
| `UNGELESEN, IOMCU < 0.22.0` | ein IOmcu älter als Protokoll 4.25 liest nur einen Baustein, und nicht diesen |
| `KEINE BUS-PINS` | SENSORBUS hat keinen Pin für SDA oder SCL: kein Baustein ist eingeschaltet |

Wie bei anderen nicht übernommenen Einstellungen werden Rand und Wert in
der Warnfarbe markiert und die Hilfe durch einen Hinweis ersetzt. Das gilt
bei abgelehnten Bausteinen, vollständig ausgeschalteten Kanälen eines
Bausteins, einer mit dem INA228 geteilten Adresse, fehlendem Sensorbus oder
einem älteren IOmcu, der diesen Baustein nicht ausliest. Bei einem IOmcu vor
4.25 lautet der Hinweis `Nur CH1: Aktualisiere den IOmcu (0.22.0).`:

![SENSORS bei einem IOmcu älter als 4.25](img/de/setup-sensors-old.png)

Auch eine Zeile GRENZE wird markiert, solange der IOmcu ihren Wert nicht
übernommen hat: nach einer Änderung bis zur Schreibbestätigung sowie nach
einem abgelehnten Schreiben oder einer abgelehnten Page. Ihr Hinweis lautet
`Der IOmcu nahm es nicht an: Stelle neu ein.` Bei einem IOmcu vor 4.27 wird jede Grenze,
die nicht AUS ist, mit `Keine Grenze: Aktualisiere IOmcu (0.22.0).` markiert:

![Eine Grenze bei einem IOmcu älter als 4.27](img/de/setup-sensors-limit.png)

Das Panel schreibt die Grenzen in die Page SENSE_LIMIT des IOmcu
(Protokoll 4.27), in einem Schreiben von 12 Registern, LIMIT_MA in mA,
500ms nach der letzten Änderung. Das gilt in jedem Zustand des Prüfstands
und nur für abweichende Werte auf der Page. Bei jedem Verbindungsaufbau
liest das Panel die gesamte Page aus.
Solange die Page eine Grenze hält, die nicht AUS ist, liest es alle 200ms
OVER und OVER_COUNT, in ARMED wie in SAFE; dieses Lesen löscht OVER im
IOmcu. Der IOmcu prüft jedes 50ms-Fenster eines Kanals einmal, wenn es
schließt: darüber, wenn der höchste Strom des Fensters über der Grenze
liegt oder ein Messwert das Ende des Bereichs erreicht hat und dieses Ende
über ihr liegt ([Link](LinkSensors-de.md#sense_limit)). Bevor das Panel bestehende Grenzen ersetzt, liest es OVER einmal aus.
Ein noch gegen die alte Grenze geprüftes Fenster wird mit dieser alten
Grenze gemeldet.
Das Band meldet eine Überschreitung höchstens alle 5s und für denselben
Kanal höchstens alle 30s, solange sie anhält. Gleichzeitig betroffene
Kanäle werden reihum gemeldet, beginnend nach dem zuletzt gemeldeten.
Überschreiten alle 12 Kanäle ihre Grenze, erscheinen alle innerhalb von
12 Meldungen, also 60s.

| Band | Wann |
| --- | --- |
| `INA3221 0x41 CH2 (PORT 1) ging über seine Grenze von 0.80A. Prüfe die Last.` | ein Fenster des Kanals hat seit dem letzten Lesen seine Grenze überschritten; in Klammern, was der Kanal misst, nichts bei KEINE; die Grenze ist die, an der das Fenster geprüft wurde |
| `Ein INA3221-Kanal ging über seine Grenze, welcher ist unbekannt. Prüfe die Lasten.` | OVER_COUNT hat sich ohne OVER-Bit bewegt: die Antwort mit den Bits kam nicht an. Eine Antwort, die nicht ankommt, beendet den Link; das sagt also das Lesen beim nächsten Link-Aufbau. Ein Zähler von 0 dort ist ein neu gestarteter IOmcu und wird nicht gesagt |
| `INA3221-Grenzen abgelehnt. Prüfe SENSORS.` | der IOmcu hat das Schreiben abgelehnt; er behält die Grenzen, die er hielt, und das Panel schreibt erst wieder, wenn sich eine Grenze ändert. Ebenso ein IOmcu, der Protokoll 4.27 oder neuer nennt und die Page mit BAD_PAGE beantwortet: das Panel schickt der Page bis zum nächsten Link-Aufbau nichts mehr |

Bereits vor dem Verbindungsaufbau gesetzte OVER-Bits werden beim ersten
Auslesen mit ihrem Kanal gemeldet. Das gilt auch bei einem neu gestarteten IOmcu.

Ein gesetztes Bit beim Auslesen von OVER löst die Abschaltung aus:
Der Prüfstand wechselt auf SAFE, und jeder Ausgang geht aus
([Sicherheit](Safety-de.md#fehler)). Das Panel schreibt
außerdem eine INFO-Zeile je Kanal auf die Konsole, Tag `rcbench`, auf
Englisch:

```
I (123456) rcbench: INA3221 0x40 CH1 (PORT 1) over its limit of 0.010A: highest window read 0.153A
```

Der Messwert ist der höchste Strom aus den Kanalfenstern, die das Panel
seit dem Poll mit dem vorherigen OVER-Lesezugriff auf SENSE_WIN_A oder
SENSE_WIN_B gelesen hat. Es ist die vom IOmcu geprüfte Größe, mit einer
Auflösung von 0,001A. Die Grenze ist die, an
der die Auslösung geprüft wurde, auch wenn im selben Poll eine neue Grenze
geschrieben wird. Fenster, die erst nach dem letzten Auslesen ihrer Page schließen, fehlen
in diesem Wert. Er kann deshalb trotz Auslösung unter der Grenze liegen. `no window read` steht an seiner Stelle,
wo das Panel keines gelesen hat. Bei anhaltender Überschreitung wird die Zeile mit jedem OVER-Lesezugriff
alle 200ms ausgegeben; das Band meldet denselben Kanal nur alle 30s.

Das Panel schreibt die Zuordnung in die Page SENSE_MAP des IOmcu
(Protokoll 4.25), in einem Schreiben von 26 Registern: die bestückten
Bausteine, den Kanal, der mit 1kHz gelesen wird, die zwölf Shunts und was
jeder Kanal misst. Wie bei SENSE liest es die Page bei jedem Verbindungsaufbau zunächst aus.
Es schreibt nur abweichende Werte, 500ms nach der letzten Änderung und nur
bei einem Prüfstand in SAFE. Eine abgelehnte
Zuordnung wird erst wieder geschrieben, wenn sie sich ändert. Solange ein
Baustein bestückt ist, liest das Panel alle 500ms die IDs und Zustände der
Bausteine. Bleibt die Antwort eines Bausteins aus oder meldet er eine andere Identität,
zeigt das Band dies einmal, wie beim INA228. Für den unten beschriebenen
Baustein, über den SENSE berichtet, entstehen diese Meldungen aus den
SENSE-Lesezugriffen selbst.

Der Kanal, der mit 1kHz gelesen wird und dessen Fenster der Servotest und
der SERVO-Bildschirm nutzen, ist der niedrigste Kanal mit Shunt an einem
bestückten Baustein, der das Ziel des Servotesters misst: einen Ausgang,
AUSGANG 1 bis AUSGANG 8, solange das Ziel OUTPUTS ist, und PORT n, solange
es Programmierport n ist. Jeder andere Kanal mit Shunt wird reihum gelesen,
einer je Millisekunde: 90,9Hz je Kanal bei elf ([Link](Link-de.md)).

An einem IOmcu älter als 4.25 nehmen der Servotest und der
SERVO-Bildschirm den INA3221 nur als Messgerät der Servoschiene, solange
dieser Kanal CH1 seines Bausteins ist: dieser IOmcu liest CH1 mit 1kHz.
Liegt er auf CH2 oder CH3, ist das Messgerät dort der PD mini.

Ein IOmcu älter als 4.25 hat kein SENSE_MAP und liest einen INA3221 über
SENSE: den Baustein des Kanals, der mit 1kHz gelesen wird, sonst den
niedrigsten bestückten, mit seinem CH1-Shunt (oder dem ersten, der nicht AUS
ist) und den Kanälen auf diesem Shunt. SENSE trägt einen Shunt für alle
Kanäle, die er liest; ein Kanal auf einem anderen Shunt wird nicht gelesen.

Bei aktiver Zuordnung spiegelt der IOmcu Adresse, Shunt und Kanäle des
INA3221 auf SENSE. Das Panel schreibt diese Werte dort nicht.

Gespeicherte Einstellungen: Ein Panel, das von 0.21 aktualisiert wurde, hat
keine Schlüssel für SENSORS. Jeden, der fehlt, nimmt es beim Start aus den
vier INA3221-Einstellungen, die 0.21 hielt: der Baustein an der alten
Adresse bestückt, wenn der INA3221 EIN war, sein CH1 auf dem alten Shunt,
CH2 und CH3 darauf bei CH1+2+3 und AUS bei CH1, und sein CH1 misst PORT 1,
wenn das Ziel des Servotesters der Programmierport war, sonst AUSGANG 1;
jeder andere Kanal 100,0mΩ und KEINE; jede Grenze AUS. Die alten
Einstellungen bleiben
unverändert gespeichert, damit ein Panel, das auf 0.21 zurückgeht, seine
Einstellung findet. Das nächste SPEICHERN schreibt jeden Schlüssel von
SENSORS.

### SENSORS: der Ausgangsencoder

Ein magnetischer Winkelsensor AS5600 von ams OSRAM auf der Ausgangswelle des
Servos, am Sensorbus neben den Monitoren, an seiner festen Adresse 0x36
(Protokoll 4.9):

| Einstellung | Bereich | Standard | |
| --- | --- | --- | --- |
| AS5600 | EIN, AUS | AUS | der Ausgangsencoder; er nimmt SDA und SCL des Sensorbusses oben, beide Pins müssen gesetzt sein |
| AS5600-Mitte | 0 bis 4095, Schritt 1 | 0 | der 12-Bit-Zählerstand des Sensors, wenn das Servo in Neutral steht; 4096 Schritte je Umdrehung, 0,0879 Grad je Schritt. SENSOR-MITTE auf der Seite SERVO und NULLPUNKT auf LIVE setzen ihn aus dem aktuellen Wert |

Das Panel schreibt das Freigabe-Bit mit dem Rest des Bus-Frames, 500ms nach
der letzten Änderung und nur bei einem Prüfstand in SAFE, an einen IOmcu,
der Protokoll 4.9 nennt; einem älteren wird nichts gesendet. Solange der Encoder
freigegeben ist, liest es die Register 12 bis 31 von SENSE alle 40ms. Das Band
sagt, jeweils einmal und eins nach dem anderen wie bei den Monitoren:

| Meldung | Wann |
| --- | --- |
| `Dieser IOmcu kann den AS5600 noch nicht lesen. Aktualisiere ihn über UPDATES (ab 0.15.0).` | der Encoder ist eingeschaltet, und der IOmcu spricht ein Protokoll älter als 4.9; gesagt beim Link-Aufbau und wenn der Encoder eingeschaltet wird, während er antwortet |
| `Der AS5600 antwortet nicht unter 0x36. Prüfe die Kabel oder schalte ihn auf SENSORS aus.` | eingeschaltet, und 2,5s nach seiner Einstellung ohne Antwort, oder verstummt, nachdem er geantwortet hat; auch wenn etwas an 0x36 einen STATUS gibt, den kein AS5600 gibt, ML und MH zugleich. Das Band nimmt die Zeile mit dem ersten Lesen zurück, das den Baustein antwortend findet |
| `AS5600 erkennt keinen Magneten. Prüfe den Magneten an der Servoabtriebswelle.` | er antwortet, ein Winkel wurde gelesen, und STATUS MD (Magnet erkannt) ist nicht gesetzt. Der Zählerstand ist kein Winkel: GEMESSEN zeigt `---`, SENSOR-MITTE setzt nichts, und ein Lauf protokolliert und beurteilt keinen Winkel |
| `AS5600: Magnetfeld zu schwach. Bringe den Magneten näher heran.` | STATUS MD und ML sind gesetzt. Der Winkel wird verwendet; das Datenblatt des Sensors spezifiziert sein Rauschen nur für 30 bis 90 mT |
| `AS5600: Magnetfeld zu stark. Vergrößere den Abstand zum Magneten.` | STATUS MD und MH sind gesetzt. Der Winkel wird verwendet, wie bei ML |

Eine Magnetmeldung erscheint einmal, solange die STATUS-Bits MD, ML und MH
unverändert bleiben. Das gilt auch dann, wenn eine andere SENSORS-Zeile
geändert und dadurch die Konfiguration neu geschrieben wird. Die Meldung erscheint erneut, wenn sich ein Bit ändert, etwa wenn ein
schwacher Magnet verschwindet, schwach zurückkehrt oder ein zu starkes Feld
liefert. Sie erscheint auch nach einem zwischenzeitlich passenden Feld,
nach gemeldetem Antwortausfall, nach dem Ausschalten des Sensors und nach
einem Verbindungsaufbau erneut. Bei gelöschtem MD-Bit ist der Winkel ungültig; mit gesetztem Bit wird er
wieder verwendet. Der DIR-Pin
des Sensors bestimmt die Richtung, in der sein Zählerstand steigt; das Panel
nimmt an, dass er mit der Pulsbreite des Servos steigt.

### SENSORS: der Phasenabgriff

![SENSORS, der Phasenabgriff](img/de/setup-tap.png)

Der Phasenabgriff erfasst die Pieptöne eines ESC an einer Motorphase. Ein GPIO
des IOmcu liest die Phase über einen Vorwiderstand und eine
Zener-Klemme; der IOmcu misst die Zeiten der Flanken am Pin und meldet
Länge und Tonhöhe jedes Pieptons. Der
[Bench configurator](https://subtilitas.github.io/rcbench/#v=1&f=tap&l=de)
listet die Teile und zeichnet die Verdrahtung: 4,7kΩ in Reihe von der Phase
zum Pin, eine 3,0V-Z-Diode vom Pin nach GND, Kathode am Pin, und ein
Pull-down von 8,2kΩ vom Pin nach GND. Auf dem
[rbmod-Carrier](Carrier-de.md#pins) ist der Pin GPIO 22 an Stecker J9.
Der Abgriff ist ein Eingang: er treibt nichts, und der IOmcu nimmt eine
Änderung in ARMED wie in SAFE an. Seine Zeilen folgen den
Pins des Busses:

| Einstellung | Bereich | Standard | |
| --- | --- | --- | --- |
| Phasenabgriff | EIN, AUS | AUS | die Aufnahme läuft auf dem IOmcu |
| Abgriff-Pin | 0, 1, 2, 4 bis 7, 13 bis 22 | 22 | GPIO des IOmcu; GPIO 22 ist Pad 29. Das Tastenfeld und die Tasten bieten die Pins, die das RP2350-CAN herausführt und nicht belegt, ohne die ADC-Pins (ADC: Analog-Digital-Wandler) GPIO 26 bis GPIO 29: GPIO 3 ist der Heartbeat, GPIO 8 bis GPIO 12 gehören dem CAN-Controller, und das Modul führt GPIO 23 bis GPIO 25 und GPIO 29 nicht heraus. Vom IOmcu abgelehnt: ein Pin, der an einen Ausgang gebunden ist; ein Pin, den die SENSE- oder SUPPLY-Page hält |
| Tiefster Ton | 50 bis 2000Hz, Schritte von 10Hz | 400 | ein tieferer Ton ist kein Piepton |
| Höchster Ton | 100 bis 6900Hz, Schritte von 50Hz | 6500 | über dem tiefsten Ton |
| Tonsprung | 0 bis 50%, Schritte von 1% | 8 | ein Tonhöhensprung dieser Größe beginnt einen neuen Piepton ohne Stille dazwischen; 0 trennt nur an Stille |
| Abgriff-Pause | 1 bis 100ms | 3 | die Stille, die einen Piepton beendet; mindestens eine Periode des tiefsten Tons, bei 50Hz also 20ms |
| Min. Perioden | 1 bis 64 | 3 | die Tonperioden, die einen Piepton ergeben |

Das Panel schreibt die Einstellung 500ms nach der letzten Änderung auf die
TONE-Page des IOmcu (Protokoll 4.8), und nur, was von dem abweicht,
was die Page hält: der IOmcu legt jede Änderung im Flash ab. Bei jedem
Link-Aufbau liest es die Page zuerst. Die Einstellung wird in zwei Frames übertragen: Pin und Tonbereich sowie
Sprung, Pause und Perioden. Ändern sich beide, wird die Reihenfolge so
gewählt, dass die Page dazwischen gültig bleibt. Eine Pause kürzer als die
Periode des tiefsten Tons wird abgelehnt. Deshalb wird die Pause vor dem
Absenken und nach dem Anheben des tiefsten Tons geschrieben. Einem IOmcu älter als 4.8 wird nichts gesendet.

Solange die Page den Abgriff eingeschaltet hält, liest das Panel ihre 16
Leseregister alle 50ms: die Flags, die Tonhöhe des letzten 8ms-Fensters,
die Nummer des neuesten Pieptons und die Zähler der verlorenen Pieptöne und
der ignorierten Low-Phasen. Ein Lauf-Flag gilt nur zusammen mit einer
fortschreitenden Fensternummer als Nachweis einer laufenden Erfassung.
Der IOmcu schließt alle 8ms ein Fenster. Bleibt die Nummer 1,5s
(`TONE_LINK_WINDOW_STALE_MS`) unverändert, steht die Erfassung trotz
antwortender Page. Der Bildschirm zeigt dann `WARTET`, ebenso bei einem
mehr als 500ms alten Leseergebnis. Die Pieptöne holt es einzeln
nach Nummer. Der IOmcu hält die letzten 64 Pieptöne, nummeriert von 1 bis 65535 und
danach wieder ab 1. Lesen entfernt keinen Eintrag; eine verlorene Antwort
auf dem Link verliert deshalb noch keinen Piepton. Ein Piepton, der den Ring verlassen hat,
bevor er gelesen wurde, oder an dem der Ring vorbeizog, während das Panel
mehr als 64 zurücklag, wird als verpasst gezählt. Die letzten 8 Pieptöne
hält das Panel für den Bildschirm; die Laufseite von ESC STICK zeigt 4
davon ([ESC STICK](#esc-stick)).

Das Band sagt, was der Abgriff meldet, je einmal und eins nach dem anderen,
wie bei den Strommonitoren:

| Meldung | Wann |
| --- | --- |
| `Dieser IOmcu kann den Phasenabgriff noch nicht lesen. Aktualisiere ihn über UPDATES.` | der Abgriff ist eingeschaltet und der IOmcu spricht ein Protokoll älter als 4.8; gesagt beim Link-Aufbau und wenn der Abgriff eingeschaltet wird, während er antwortet |
| `Phasenabgriff an GPIO 22, 400 bis 6500Hz abgelehnt. Prüfe SENSORS.` | der IOmcu lehnte den ersten Frame ab: der Pin ist nicht erlaubt, der Tonbereich nicht einer, den er nimmt (der höchste Ton nicht über dem tiefsten, oder die Pause kürzer als die Periode des tiefsten Tons), oder er führt seit seinem Start keine Erfassung aus (Core 1 nicht gestartet). Ein Pin, den ein Ausgang, der Sensorbus, der PD mini oder ein Programmierport hält, wird als belegt abgelehnt (BUSY, Protokoll 4.17): alle 5s ohne weitere Meldung erneut angeboten, damit ein freigegebener Pin den Abgriff startet. Jede andere Ablehnung wird erst nach der nächsten Änderung unter SETUP SENSORS oder dem Link-Aufbau erneut geschrieben. Von einem IOmcu mit 4.16 oder älter, der für beides BAD_VALUE sagt, wird der Frame alle 5s erneut angeboten, wenn sein Tonbereich und seine Pause gültig sind ([Link](Link-de.md#ein-belegter-pin-am-phasenabgriff)) |
| `Phasenabgriff: Sprung, Pause oder Perioden abgelehnt. Prüfe SENSORS.` | der IOmcu lehnte den zweiten Frame ab; nicht erneut geschrieben, bis sich ein Wert ändert |
| `Der Phasenabgriff läuft nicht: GPIO 22 ist belegt. Wähle auf SENSORS einen Abgriff-Pin.` | der IOmcu meldet den Pin als abgelehnt, aus einem von zwei Gründen. Eine im Flash gehaltene Einstellung traf bei seinem Start auf eine Bindung: der erste Frame wird alle 5s ohne weitere Meldung erneut angeboten, damit ein freigegebener Pin den Abgriff startet. Der IOmcu führt seit seinem Start keine Erfassung aus (Core 1 nicht gestartet, Protokoll 4.17): kein Pin ist gebunden, und einen freizugeben ändert nichts. Das nächste Angebot des ersten Frames wird ohne weitere Meldung mit BAD_VALUE abgelehnt, und der Frame wird erst nach der nächsten Änderung unter SETUP SENSORS oder dem Link-Aufbau erneut angeboten; nur ein Neustart des IOmcu lässt den Abgriff laufen. Das Band sagt `Phasenabgriff an GPIO 22, 400 bis 6500Hz abgelehnt. Prüfe SENSORS.` nur für eine andere Einstellung als die, die der IOmcu behalten hat, geschrieben beim Link-Aufbau vor dem ersten Lesen des Status oder weniger als 5s, nachdem der Pin zuerst als nicht frei gemeldet oder zuletzt angeboten wurde; eine spätere Änderung geht als stilles Angebot hinaus |
| `Der Phasenabgriff bekam zu viele Flanken, Pieptöne fehlen. Prüfe Kabel und Abgriff-Pause.` | der Aufnahmering oder die FIFO (First in, first out: Warteschlange) des IOmcu ist seit dem Einschalten des Abgriffs übergelaufen; der laufende Piepton wurde abgeschnitten |

Die drei Einstellungsalarme (erster Frame abgelehnt, zweiter Frame abgelehnt,
Pin belegt) verschwinden, sobald ihre Ursache behoben ist, auch vor Ablauf
der 30s (`tone_link_event_stands()`): ein abgelehnter
Frame, sobald der IOmcu ihn wie verlangt hält, sofort, wenn der Wert auf den
zurückgestellt wird, den die Page noch hält, sonst wenn das Schreiben des
neuen Werts 500ms nach der letzten Änderung übernommen ist; ein belegter
Pin, sobald ein Statuslesen den Pin als genommen zeigt oder der Abgriff
ausgeschaltet ist und die Page ihn aus hält. Abgriff-Pause 2ms mit Tiefster
Ton 400Hz wird gewollt abgelehnt: die Pause muss mindestens eine Periode
des tiefsten Tons lang sein, 2,5ms bei 400Hz (`tone_init()`,
`protocols/phase_tap/tone.c`).

### SENSORS: der QR-Scanner

![SENSORS, der Scanner BEREIT mit einer genommenen Zeile](img/de/setup-scanner-ready.png)

SCANNER ist das GM861S-Modul an Header P3 des Panels: UART1 (UART:
universal asynchronous receiver-transmitter), TX IO4, RX IO5, 3V3 und GND
([Verdrahtung](Building-de.md#verdrahtung-des-qr-scanners)). Jede Funktion
geht ohne Scanner: Die Servo-ID wird in der Zeile SERVO-ID getippt. Die
Zeile `Ohne Scanner` sagt das, ob EIN oder AUS.

| Zeile | Art | Inhalt |
| --- | --- | --- |
| Scanner | Einstellung, EIN oder AUS, Standard AUS | AUS: UART1 ist nicht installiert, IO4 und IO5 bleiben Eingänge, und die Seite zeigt diese Zeile und `Ohne Scanner` |
| Lesemodus | Einstellung, SENSING oder CONTINUOUS | SENSING liest, wenn sich das Bild ändert; CONTINUOUS hält das Licht an und liest alle 1,0s. Wird sofort ins Modul geschrieben |
| Ohne Scanner | Text | die Servo-ID wird in SERVO-ID getippt |
| Zustand | Text | Zustand und Baudrate, `BEREIT 9600`; in KEINE ANTWORT nach einer abgelehnten Zone die Zone, `KEINE ANTWORT 0x000D` |
| Letzter Scan | Text | die letzte Zeile, ihre ersten 13 Zeichen, und ihr Alter in s |
| Genommen als | Text | `SERVO`, `KEINE SERVO-ID`, `CODE ZU LANG`, `ABGELEHNT: LAUF`; während TEST `TEST: OK`, `TEST: KEINE ID`, `TEST: ZU LANG`, `TEST: LAUF` |
| Zähler | Text | Zeilen, Störung, Teil, lang, CRC falsch (CRC: cyclic redundancy check) |
| Aktives Servo | Auswahlliste: KEINES | KEINES löscht das aktive Servo; während eines Laufs abgelehnt mit `LAUF AKTIV: DAS SERVO BLEIBT BIS ZUM ENDE DES LAUFS.` |
| Test | Taste | 30s, in denen eine gescannte Zeile auf dieser Seite erscheint und das aktive Servo bleibt, wie es ist; der Wert zählt die Sekunden herunter |
| Erneut prüfen | Taste | liest die Zonen des Moduls und schreibt zurück, was abweicht; beendet das Halten auf einer abgelehnten Zone |
| Einstellcode zeigen | Taste | öffnet SETUP CODE |
| Werkseinstellung | Taste | öffnet SETUP CODE, dessen 2s-Halten den Werksreset sendet |

| Zustand | Farbe | Bedeutung |
| --- | --- | --- |
| `AUS` | gedimmt | die Zeile Scanner ist AUS |
| `NICHT VERBUNDEN` | gedimmt | IO5 liest 200ms lang low gegen seinen Pull-down: kein Modul; alle 5s neu versucht |
| `KEINE ANTWORT` | gedimmt | IO5 ruht high und keine der 8 Baudraten antwortet; oder eine Zone liest nach 2 Durchgängen falsch zurück |
| `USB-AUSGABE` | gedimmt | das Modul antwortet und sendet als USB-Tastatur; der Bench schreibt serielle Ausgabe |
| `EINSTELLEN` | gedimmt | der Bench schreibt die abweichenden Zonen und speichert sie |
| `BEREIT` | grün | die Zonen lesen wie gewünscht zurück; alle 10s ein Heartbeat |
| `LOST` | gedimmt | 3 Heartbeats ohne Antwort; der Ablauf beginnt neu |

Kein Zustand ist ein Fehler: Keiner löst einen Alarm aus, setzt ein
Fehlerbit oder sperrt einen Bildschirm.

![SENSORS, nichts an Header P3](img/de/setup-scanner-not-connected.png)

![SENSORS, ein Modul, das auf keiner Baudrate antwortet](img/de/setup-scanner-no-answer.png)

SETUP CODE zeigt den Einstellcode "Serial Output" des Moduls, von Seite 15
des GM861-Handbuchs, mit 12px je Modul: 252px, mit 48px Weiß ringsum. Er
holt ein Modul, das als USB-Tastatur sendet, zurück auf seinen UART.
Daneben stehen 3 Schritte, der Zustand, `2s HALTEN: WERKSEINSTELLUNG` und
ZURÜCK. Das Halten nimmt einen Druck an, solange die Zeile Scanner EIN ist,
und sendet Zone 0x00D9 = 0x50; danach beginnt der Ablauf mit seiner
Suche. Loslassen vor 2s sendet nichts und zeigt `Halte 2s, um den Scanner
auf Werkseinstellung zu setzen.` ZURÜCK kehrt zu SENSORS auf SCANNER
zurück.

![SETUP CODE](img/de/setup-scanner-setup-code.png)

Eine ID ohne Scanner gibst du mit ID TIPPEN in der Zeile SERVO-ID auf SERVO ein;
die Liste von Aktives Servo bietet nur KEINES.

### Die Bluetooth-IMU

![WIRELESS auf dem IMU-Eintrag, verbunden mit 50Hz, NULLPUNKT gesetzt](img/de/setup-wireless-imu.png)

Der Winkelsensor WitMotion BWT901CL ist über Bluetooth LE durch den
ESP32-C6 des Boards mit dem Panel verbunden
([Die Bluetooth-IMU](IMU-de.md)); das erste IMU EIN startet Bluetooth LE.
Der IMU-Eintrag von SETUP > WIRELESS enthält alles: Suche und Bindung,
die aktuellen Werte, NULLPUNKT, NULLPUNKT LÖSCHEN, den 2s-Hold der
Kalibrierung und die Einstellungen. Bei ausgeschalteter IMU zeigt der
Eintrag IMU und WINKELQUELLE; eingeschaltet 18 Zeilen mehr, 19 mit
Letzter Fehler, und die Überschrift ERWEITERT über Frames, C6-Version und den
Einstellungen ab IMU-Rate:

| Zeile | Wert | Was sie tut |
| --- | --- | --- |
| Sensor suchen | `SUCHEN`, `BLUETOOTH STARTET`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und fordert eine Suche von 10s an. Startet Bluetooth LE noch, wartet die Suche und geht hinaus, sobald es läuft. Bei ARMED zeigt das Band `KEINE IMU-SUCHE BEI ARMED: ERST AUF SAFE SCHALTEN`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; ohne Bluetooth am C6 oder mit ausgefallenem C6 `KEINE SENSORSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`. SEARCH öffnet in jedem Fall |
| Gebundener Sensor | der Name des gebundenen Sensors, sonst seine Adresse, sonst `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Letzter Fehler | | nur, solange die letzte Suche, Verbindung oder ein Schreibzugriff fehlschlug: der Fehler in der Hilfezeile, in der Warnfarbe ([Die Bluetooth-IMU](IMU-de.md)) |
| Winkel X, Winkel Y, Winkel Z | `+12.30°`, `---` ohne Messwert | die Winkel ab dem Nullpunkt durch den IMU-Filter, 0,01°. Die Achse, die IMU-Achse nennt, heißt `Winkel X: für Läufe` |
| Sensorakku | `3.95V`, `---` über 6,0V oder ohne Wert | der Akku des Sensors aus Frame 0x52 |
| Nullpunkt | | Tippen übernimmt die aktuellen Winkel als Nullpunkt; ohne Messwert gesperrt, `NOCH KEIN WINKEL: WARTE ODER SCHALTE EIN` |
| Nullpunkt löschen | | Tippen vergisst den Nullpunkt; gesperrt, solange keiner gesetzt ist, `KEIN NULLPUNKT GESETZT: NICHTS ZU LÖSCHEN` |
| Kalibrieren | `2s HALTEN: KALIBRIEREN`, ein Knopf von 278 x 48px rechts in der Zeile | 2s Halten startet die Kalibrierung des Beschleunigungssensors von 3s; vor 2000ms losgelassen zeigt das Band `Halte 2s, um den Beschleunigungssensor zu kalibrieren.`. Gesperrt, solange der Sensor keine Frames sendet, `SENSOR SCHWEIGT: SCHALTE IHN AUS UND EIN`, und während sie läuft, `HALTE DEN SENSOR 3s STILL UND WAAGERECHT` mit dem Countdown. Das Band zeigt an ihrem Ende `BESCHLEUNIGUNGSSENSOR KALIBRIERT UND GESPEICHERT` oder den Alarm `KALIBRIERUNG OHNE FRAMES BEENDET. VERSUCHE ES ERNEUT` oder `KALIBRIERUNG NICHT IM SENSOR GESPEICHERT: KALIBRIERE ERNEUT` |
| Frames | `RATE 50.0Hz  ALTER 20ms`, `RATE 0.0Hz  KEIN WINKEL` | die Winkel-Frames der letzten Sekunde und das Alter des neuesten |
| C6-Version | `2.13.0`, `---` | die Firmware des ESP32-C6 |

Es folgen die Einstellungen: IMU-Achse (X, Y, Z), IMU-Vorzeichen (+, -),
IMU-Rate (10, 20, 50, 100 oder 200Hz, ab Werk 50Hz), IMU-Algorithmus
(6-AXIS oder 9-AXIS), IMU-Filter, IMU-Einschwingzeit und
IMU-Genauigkeit. NULLPUNKT und NULLPUNKT LÖSCHEN verwerfen den Nullpunkt
und MAX von RUDER auf der IMU. Der Messwert ist 300ms nach dem letzten
Winkel-Frame veraltet, die Aussetzer-Toleranz eines Laufs
([Servoverfahren](Servo-de.md)).

Ein neuer Messwert zeichnet das Wertfeld von Winkel X, Winkel Y, Winkel
Z, Frames und Sensorakku neu, dessen Text sich änderte, je 278 x 24px;
das Alter auf Frames zählt zwischen den Messwerten 10-mal pro Sekunde
weiter. Eine Änderung der Verbindung, der Suche, der Bindung oder der
Kalibrierung zeichnet die Liste neu, ebenso ein Messwert, der kommt
oder geht, und ein gesetzter oder gelöschter Nullpunkt, die NULLPUNKT
und NULLPUNKT LÖSCHEN sperren oder freigeben. Die Füllung des Holds von
KALIBRIEREN zeichnet nur seinen Knopf neu. Letzter Fehler verschiebt die
Zeilen darunter: Ein Druck, der beim Kommen oder Gehen auf einer Zeile
der Liste liegt, endet, ohne zu wirken, und eine offene Auswahlliste
schließt sich.

![Dasselbe bei NULLPUNKT, NULLPUNKT LÖSCHEN und KALIBRIEREN](img/de/setup-wireless-imu-cal.png)

![Die Zeilen unter ERWEITERT](img/de/setup-wireless-imu-adv.png)

![Kein Sensor gebunden nach einer Suche ohne Fund](img/de/setup-wireless-imu-error.png)

### WIRELESS: die IMU und das Dial

WIRELESS enthält die Bluetooth-LE-Geräte des Panels in einer geteilten
Ansicht wie SENSORS: links 7 Einträge, IMU, DIAL, AUSWUCHTMODUL,
DRUCKER, WINKELMODUL, SERVO MODUL und LEISTUNGSMODUL, jeder mit Namen und Zustand,
rechts die Zeilen des gewählten Eintrags. Das erste IMU EIN, Dial EIN,
Leistungsmodul EIN, Auswuchtmodul EIN, Winkelmodul EIN oder
Servo Modul EIN startet Bluetooth LE bis zum Neustart des Panels.

| Eintrag | Zustand im Betrieb | Zeilen |
| --- | --- | --- |
| IMU | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN SENSOR GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN`, `VERBUNDEN 50Hz`, `KEINE FRAMES` ([Die Bluetooth-IMU](#die-bluetooth-imu)) | 2 bei AUS: IMU und WINKELQUELLE; 20 bei EIN, 21 mit Letzter Fehler |
| DIAL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN DIAL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN: KEIN DIAL`, `VERBUNDEN, KEIN EREIGNIS`, `ANDERES PROTOKOLL n`, `VERBUNDEN`, `GESTÖRT`, `DIAL VERLOREN` | 1 bei AUS; 7 bei EIN |
| AUSWUCHTMODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN: KEIN MODUL`, `VERBUNDEN, LIEST INFO`, `ROLLE r, PROTOKOLL p`, `VERBUNDEN, KEIN BERICHT`, `BERICHTET` | 1 bei AUS; 7 bei EIN |
| DRUCKER | `NICHT GEBUNDEN`, im Leerlauf der Name des gebundenen Druckers, `SUCHE LÄUFT`, `VERBUNDEN`, die Phase einer Anfrage oder ihr Ergebnis ([WIRELESS: der Etikettendrucker](#wireless-der-etikettendrucker)) | 8 |
| WINKELMODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN: KEIN MODUL`, `VERBUNDEN, LIEST INFO`, `ROLLE r, PROTOKOLL p`, `PLATINE b: KEIN WINKEL`, `VERBUNDEN, KEIN WINKEL`, `SENDET WINKEL` ([WIRELESS: das Winkelmodul](#wireless-das-winkelmodul)) | 1 bei AUS; 17 bei EIN |
| SERVO MODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN: KEIN MODUL`, `VERBUNDEN, LIEST INFO`, `ROLLE r, PROTOKOLL p`, `PLATINE b: KEIN SERVO`, `VERBUNDEN, KEIN ZUSTAND`, `ARMED`, `SCHIENE EIN`, `PORTS EIN`, `VERBUNDEN`, `STANDALONE`, `PANEL WEG`, `STOP` ([WIRELESS: das Servo Modul](#wireless-das-servo-modul)) | 1 bei AUS; 15 bei EIN, 16, solange ein Koppeln seine Zahl zeigt |
| LEISTUNGSMODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `KEIN LEISTUNGSMODUL`, `VERBUNDEN, KEIN MESSWERT`, `ANDERES PROTOKOLL n`, `INA228-SETUP ABGELEHNT`, `KEIN INA228 AM MODUL`, `MODULWERT NICHT LESBAR`, `VERBUNDEN`, `300ms KEIN MESSWERT`, `MODUL VERLOREN` ([WIRELESS: das Leistungsmodul](#wireless-das-leistungsmodul)) | 2 bei AUS: Leistungsmodul und INA228-QUELLE; 11 bei EIN |

![WIRELESS auf dem DIAL-Eintrag](img/de/setup-wireless-dial.png)

![WIRELESS auf dem DIAL-Eintrag mit einem Guition K518 bei schwachem Akku](img/de/setup-wireless-dial-k518.png)

Die Zeilen des DIAL-Eintrags ([Das M5Stack Dial](Dial-de.md#das-panel)):

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Dial | EIN, AUS | AUS | die Verbindung zum gebundenen Dial; AUS beendet sie ohne Fehler |
| Dial suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang; das Schalten auf ARMED beendet die Suche; bei ARMED sucht es nicht, und das Band zeigt `KEINE DIAL-SUCHE BEI ARMED: SCHALTE ERST AUF SAFE`; während eine Suche läuft, startet Tippen keine, und das Band zeigt `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; bevor Bluetooth LE läuft, `KEINE DIAL-SUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`. SEARCH öffnet in jedem Fall |
| Gebundenes Dial | der Name des gebundenen Dials, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Dial-Modell | `M5STACK DIAL`, `GUITION K518`, `NICHT VERBUNDEN` | | das Board, das das INFO des verbundenen Dials nennt; nur lesbar |
| Dial-Akku | `3.92V`, `SCHWACH 3.45V` (STATUS Bit4), `LEER 3.33V` (Bit5), `USB`, `NICHT GEMESSEN`, `NICHT VERBUNDEN` | | die Zelle aus dem STATUS des Dials, gelesen nach INFO und alle 5s, solange es verbunden ist, alle 2s bei einem schwachen Akku; `USB`, solange USB es versorgt, `NICHT GEMESSEN` bei einem Dial ohne Messung (dem M5Stack Dial); nur lesbar |
| Dial-Schritt, Gas | 0.5%, 1%, 2%, 5% | 1% | das Gas, das eine Raste auf MOTOR & ESC verstellt |
| Dial-Schritt, Servo | 0.5°, 1°, 2°, 5° | 1° | der Hornwinkel, den eine Raste auf SERVO verstellt |

DIAL ZURÜCKSETZEN setzt Dial auf AUS und die Schritte auf 1% und 1° zurück;
das gebundene Dial bleibt. Das Band zeigt `500ms NICHTS VOM DIAL: HOLE ES NÄHER`, wenn
ein verbundenes Dial verstummt, `DIAL VERLOREN: SCHALTE ES EIN ODER HOLE ES NÄHER`, wenn es bei SAFE verloren
geht, und `DIAL BEI ARMED VERLOREN: SAFE, ALLES AUS. HOLE ES NÄHER, DANN HALTE ARM`
für den Fehler bei ARMED.

### WIRELESS: das Leistungsmodul

![WIRELESS auf dem LEISTUNGSMODUL-Eintrag](img/de/setup-wireless-pnode.png)

Der LEISTUNGSMODUL-Eintrag verbindet das INA228-Leistungsmodul
([Sensormodul](Nodes-de.md#das-panel)) und legt fest, wessen INA228
Spannung, Strom, Leistung und Summen von MOTOR & ESC liefert.

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Leistungsmodul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie ohne Fehler |
| INA228-Quelle | WIRED, NODE | WIRED | WIRED: der INA228 des IOmcu unter SENSORS; NODE: die Messwerte des Leistungsmoduls. Auch bei ausgeschaltetem Modul sichtbar, damit die Quelle ohne Einschalten des Moduls auf WIRED zurück kann |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Leistungsmodulen; das Schalten auf ARMED beendet die Suche; bei ARMED sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI ARMED: SCHALTE ERST AUF SAFE`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall. Ein Auswuchtmodul wird nicht gelistet |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SAFE zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SAFE die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
| Modulakku | `3.92V`, `SCHWACH 3.41V`, `KEINE ZELLE`, `LESEFEHLER`, `NICHT VERBUNDEN` | | die Zellspannung aus dem letzten STATUS des Moduls, alle 1000ms gesendet; `SCHWACH` unter 3.5V, `KEINE ZELLE` an USB allein |
| INA228 am Modul | `0x45, 200uΩ 204A`, `NICHT GEFUNDEN`, `SHUNT NICHT LESBAR`, `ADRESSE UNLESBAR`, `NICHT LESBAR` | | Adresse, Shunt und Vollausschlag des Bausteins, den das Modul liest |
| INA228-Adresse | `AUTO`, `0x40` bis `0x4F`, `NICHT LESBAR`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | `AUTO` | `<` und `>` schalten sie; jeder Schritt schreibt I228 bei SAFE zum Modul |
| Modul-Shunt | 50 bis 10000uΩ | 200uΩ | der Shunt des INA228 am Modul, abgeglichen mit dem eigenen Wert des Moduls ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Messbereich am Modul | `AUTO`, `FINE`, `COARSE`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | `AUTO` | der Messbereich des INA228, FINE 40.96mV oder COARSE 163.84mV; `<` und `>` schalten ihn bei SAFE ([Der INA228-Bereich](Nodes-setup-de.md#der-ina228-bereich)) |

LEISTUNGSMODUL ZURÜCKSETZEN setzt Leistungsmodul auf AUS, INA228-Quelle auf
WIRED und Modul-Shunt auf 200uΩ zurück; das gebundene Modul bleibt. Die
Signalstärke eines verbundenen Moduls wird nicht angezeigt: sein STATUS
trägt keine, und die dBm der Trefferliste stammen aus der Suche.

Mit INA228-Quelle auf NODE:

- Die Messwerte des Moduls ersetzen die INA228-Werte, solange die
  IOmcu-Verbindung steht: `ina voltage`, `ina current` und die Spalte
  `source` des Logs zeigen `node`. Die eigene Telemetrie des ESC bleibt
  daneben.
- Ein Messwert, der älter als 300ms ist, gilt als keiner: Spannung, Strom
  und Leistung erscheinen als nicht gemessen.
- Ein ARM von MOTOR & ESC oder ESC STICK wird abgelehnt, solange
  Leistungsmodul AUS ist oder in den letzten 100ms kein Messwert kam; das
  Band zeigt `Kein ARM: Leistungsmodul sendet nicht. Verbinde es oder stelle INA228-Quelle auf WIRED.`
  Kann das Modul seinen Shunt oder die Adresse seines INA228 nicht lesen, zeigt es `Kein ARM: Leistungsmodul liest einen Wert nicht. Stelle seine INA228-Adresse in WIRELESS neu.`
  und der Eintrag `MODULWERT NICHT LESBAR` ([Ein Shunt oder eine Adresse, die
  nicht lesbar
  sind](Nodes-setup-de.md#ein-shunt-oder-eine-adresse-die-nicht-lesbar-sind)). Die ARMs von SERVO und OUTPUTS lesen
  keinen INA228 und werden nicht abgelehnt.
- Ein Lauf von MOTOR & ESC oder ESC STICK zählt auf das Modul. Eine Lücke
  ohne Messwert von bis zu 300ms wird überbrückt, einmal in 10s. Eine
  längere Lücke oder eine zweite innerhalb von 10s nach dem Beginn der
  ersten ist ein Fehler: SAFE, alle Ausgänge aus, und das Band zeigt
  `LEISTUNGSMODUL BEI ARMED VERLOREN: SAFE, ALLES AUS. HOLE ES NÄHER, DANN HALTE ARM`.
  Ein SERVO- oder OUTPUTS-Lauf endet nicht am Modul.
- INA228-Quelle ändert sich bei ARMED nicht: ihre Zeile hat keine Tasten,
  und ein Druck darauf zeigt `Nur bei SAFE einstellbar` auf dem Band.
- Die Messwerte des Moduls speisen keine Schutzfunktion: das Stromlimit
  des IOmcu und die Abschaltungen des Panels lesen ihre eigenen Sensoren.

Das Band zeigt `LEISTUNGSMODUL, 300ms KEIN MESSWERT: HOLE ES NÄHER`, wenn ein verbundenes
Modul keine Messwerte mehr sendet, und `LEISTUNGSMODUL VERLOREN: SCHALTE ES EIN ODER HOLE ES NÄHER`, wenn die
Verbindung bei SAFE abbricht.

Ein Modul, dessen PWR-Taste 10s gehalten wird (das 1.85-Board in der
Rolle POWER), bittet darum, vergessen zu werden (`RCNODE_ST_UNBIND` in
seinem STATUS): das Panel löst es wie beim eigenen Lösen von Gebundenes
Modul und speichert die gelöste Bindung. Der Controller des
Auswuchtmoduls nimmt dasselbe Flag.

### WIRELESS: das Auswuchtmodul

![WIRELESS auf dem AUSWUCHTMODUL-Eintrag](img/de/setup-wireless-bal.png)

Die Zeilen des AUSWUCHTMODUL-Eintrags ([Auswuchten](Balance-de.md#messen-mit-dem-auswuchtmodul)):

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Auswuchtmodul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie, und sein Verlust ist kein Fehler: das Modul misst und steuert nichts |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Modulen, die die Rolle Auswuchten anzeigen; das Schalten auf ARMED beendet die Suche; bei ARMED sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI ARMED: SCHALTE ERST AUF SAFE`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SAFE zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SAFE die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
| Modulakku | `3.91V`, `3.40V NIEDRIG` (unter 3.50V), `KEIN WERT`, `--` | | die Zelle des Moduls aus dem STATUS, den es auf STREAM neben seinen Berichten sendet; `--` vor dem ersten auf einer Verbindung |
| Testmasse | 0.01g bis 20.00g in Schritten von 0.01g | 0.50g | die Masse, die für die Testläufe von MOTOR & ESC > WUCHTEN aufgeklebt wird |

AUSWUCHTMODUL ZURÜCKSETZEN setzt Auswuchtmodul auf AUS und Testmasse auf
0.50g zurück; das gebundene Modul bleibt. Ein Modul, dessen INFO eine
andere Rolle oder ein anderes Protokoll nennt, zeigt `ROLLE r, PROTOKOLL p`,
und seine Berichte werden nicht übernommen.

### WIRELESS: das Winkelmodul

![WIRELESS auf dem WINKELMODUL-Eintrag](img/de/setup-wireless-ang.png)

Der WINKELMODUL-Eintrag verbindet das Winkelmodul, ein Waveshare
ESP32-S3-Touch-LCD-1.85 oder ESP32-S3-Touch-LCD-1.69 in seiner Rolle ANGLE, das die Winkel eines Ruders um seine X- und Y-Achse aus
seinem Beschleunigungssensor alle 20ms sendet
([Sensormodul](Nodes-angle-de.md)). Der Eintrag zeigt die
Winkel; die Servoläufe lesen sie mit WINKELQUELLE NODE
([Servo-Abläufe](Servo-de.md#das-winkelmodul-als-winkelquelle)).

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Winkelmodul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie, und sein Verlust ist kein Fehler: das Modul misst und steuert nichts |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Modulen, die die Rolle Winkel (Rolle 4) anzeigen; das Schalten auf ARMED beendet die Suche; bei ARMED sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI ARMED: SCHALTE ERST AUF SAFE`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SAFE zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SAFE die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
| Winkel X, Winkel Y | `+12.34° q 0.98g`, `q 0.42g STEIL`, `--` | | der Winkel um die Achse ab dem Nullpunkt des Panels in Schritten von 0.01°, und q, die Schwerkraft in der Ebene, in der der Winkel gelesen wird: 1.00g bei waagerechter Achse; `STEIL` bei q unter 0.50g, wo das Modul um diese Achse keinen Winkel liest; `--` ohne Frame in den letzten 300ms |
| Modulakku | `3.87V`, `3.40V NIEDRIG` (unter 3.50V), `KEIN WERT`, `--` | | die Zelle des Moduls aus dem STATUS, den es auf STREAM neben seinen Frames sendet; `--` vor dem ersten auf einer Verbindung |
| Kalibrierung | `KALIBRIERT`, `NICHT KALIBRIERT`, `--` | | die Kalibrierung des Moduls in 6 Lagen, auf seinem eigenen Bildschirm; `NICHT KALIBRIERT` lässt einen Offset bis 100mg und einen Skalenfehler bis 6% |
| Aufwärmen | `WARTEN +0.4°C/min`, `WARTEN`, `FERTIG`, `--` | | das Aufwärmen des Moduls nach dem Einschalten ([Das Aufwärmen](Nodes-angle-de.md#das-aufwärmen)): `WARTEN` und die Rate der Chiptemperatur, solange das Modul `RCNODE_ANF_WARMING` setzt, `WARTEN` allein, bevor es eine Rate hat, `FERTIG` danach; `--` ohne Frame in den letzten 300ms |
| Nullpunkt | | | Tippen nimmt die aktuellen Winkel als 0° und schreibt ZERO zum Modul, dessen Bildschirm ab diesem Schreiben 0.00° zeigt; gesperrt mit `NOCH KEIN WINKEL: SCHALTE DAS MODUL EIN` ohne Frame in den letzten 300ms und mit `MODUL WÄRMT AUF`, solange sich das Modul aufwärmt. Der Nullpunkt gehört dem Panel und wird nie gespeichert. Ein Schreiben, das der Abbruch der Verbindung unterbrach, geht auf der nächsten Verbindung, eines mit Zeitüberschreitung geht erneut, 3 Schreibvorgänge insgesamt. Ein Modul, gebaut vor ZERO, lehnt es ab (ATT-Fehler 0x13): der Nullpunkt des Panels bleibt, das Band zeigt `NULLPUNKT NUR AM PANEL, DAS MODUL IST ZU ALT: AKTUALISIERE ES`, die Zeile `NUR PANEL`, und bis zu seiner nächsten Verbindung wird kein ZERO mehr zu diesem Modul geschrieben |
| Nullpunkt löschen | | | Tippen vergisst den Nullpunkt des Panels und ein noch ausstehendes ZERO; der Bildschirm des Moduls behält seinen. Gesperrt mit `KEIN NULLPUNKT GESETZT: NICHTS ZU LÖSCHEN`, solange keiner gesetzt ist |
| Modul-Achse | X, Y | X | die Achse, die WINKELQUELLE NODE liest: das Scharnier längs der X- oder Y-Achse des Moduls; das Modul hat kein Z. Das Panel sendet sie nicht: der eigene Bildschirm des Moduls zeigt dessen eigene MODULACHSE. Stelle beide auf dieselbe Achse ([Die zwei Einstellungen der Achse](Nodes-angle-de.md#die-zwei-einstellungen-der-achse)) |
| Modul-Vorzeichen | +, - | + | `-` kehrt das Vorzeichen um, das die Läufe lesen |
| Modul-Filter | 1 bis 50 | 1 | der Tiefpass des Panels auf den Winkeln des Moduls, Frames bis 63% eines Sprungs; 1 ist aus |
| Modul-Einschwingzeit | 0,5 bis 10,0s | 0,5s | die Einschwingregel von RUDER AUTO am Modul: das Fenster, über das der Winkel ruhig bleiben muss |
| Modul-Genauigkeit | 0,05 bis 1,00° | 0,10° | die größte Spanne des Winkels über dieses Fenster |

Modul-Filter, Modul-Einschwingzeit und Modul-Genauigkeit stehen unter der
Überschrift ERWEITERT.

![Dasselbe, bis NULLPUNKT und NULLPUNKT LÖSCHEN gezogen](img/de/setup-wireless-ang-zero.png)

WINKELMODUL ZURÜCKSETZEN setzt Winkelmodul auf AUS und die fünf
Einstellungen unter den Live-Zeilen auf ihre Vorgaben zurück; das gebundene
Modul bleibt. Binden, Lösen und Winkelmodul AUS vergessen den Nullpunkt.
Ein Modul, dessen INFO eine andere Rolle oder ein anderes Protokoll nennt,
zeigt `ROLLE r, PROTOKOLL p`, einer, der die Rolle Winkel auf einer anderen
Platine als der 1.85 (Platine 3), der 1.69 (Platine 5) oder dem eingestellten
C6-1.47 (Platine 4) nennt,
`PLATINE b: KEIN WINKEL`, und die Frames beider werden nicht übernommen.

Das Panel sendet die LÄNGE der RUDER-Aufgabe (10 bis 500mm) an das
verbundene Modul, einmal je Verbindung und wieder bei jeder Änderung,
damit die eigene Anzeige des Moduls den Weg der Hinterkante damit zeigt;
eine am Panel gelöschte LÄNGE geht einmal als 0 und gibt dem Modul seine
eigene LÄNGE zurück. Ein Modul von vor LÄNGE lehnt sie ab (ATT-Fehler
0x13) und bekommt auf dieser Verbindung keine mehr. Ein Modul, dessen
PWR-Taste 10s gehalten wird, bittet darum, vergessen zu werden
(`RCNODE_ST_UNBIND` in seinem STATUS): das Panel löst es wie beim eigenen
Lösen, Gebundenes Modul zeigt `KEINS`, und die gelöste Bindung wird
gespeichert ([Die Bildschirme des runden Moduls](Nodes-round-de.md#die-popups-der-selbsthaltung)).

Der Bluetooth-Host des Panels und das C6-Funkmodul halten 8 Verbindungen
(`CONFIG_BT_NIMBLE_MAX_CONNECTIONS=8`, `CONFIG_BT_LE_MAX_CONNECTIONS=8`),
eine je Client: IMU, Dial, Leistungs-, Auswucht-, Winkel- und
Servo Modul, Etikettendrucker und ein Geräte-Update. Ein C6-Funk-Image
für weniger Verbindungen (5 oder 6, aus früheren Releases) lehnt den
Verbindungsaufbau über seine Zahl hinaus ab (HCI 0x09): eine Druckanfrage
endet dann sofort mit `FUNK VOLL: SCHALTE EIN GERÄT AUS`, und der
Verbindungsaufbau eines Moduls wird nach seinem Backoff wiederholt. Das
Panel aktualisiert seinen C6 nicht selbst. Das Image mit 8 Verbindungen
meldet neben der esp_hosted-Version den rcbench-Build 1, die Images mit 5
und 6 Verbindungen melden keinen, also fragt Schritt 3 von UPDATES bei
einem C6 aus einem früheren Release nach dem Update
([Der C6-Funk](#der-c6-funk)).

### WIRELESS: das Servo Modul

![WIRELESS beim Eintrag SERVO MODUL: Board 4, ARMED, die Schiene ein](img/de/setup-wireless-srv.png)

Der Eintrag SERVO MODUL verbindet das Servo Modul, ein ES3C28P
neben seinem eigenen IOmcu
([Das Servo Modul](Nodes-de.md#das-servo-modul)). Das KEEPALIVE des
Panels über diese Verbindung lässt die Heartbeat-Leitung des Moduls
laufen: ohne verbundenes Panel lehnt sein IOmcu ARM, RAIL 1 und jedes
Port-EIN ab
([Das Panel und das Servo Modul](Nodes-servo-de.md#das-panel-und-das-servo-modul)).

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Servo Modul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie, und das Modul hält PANEL WEG 300ms nach dem letzten KEEPALIVE |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s nach Modulen, die die Servorolle (Rolle 3) senden; abgelehnt bei ARMED oder solange das Modul einen Ausgang ein zeigt |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Bond | `KEIN BOND`, `PRÜFT`, `BONDED`, `WEG: NEU KOPPELN`; während des Koppelns `KOPPELT`, die Zahl zum Vergleich mit ihren Sekunden, `WARTET AUF MODUL`, `FEHLGESCHLAGEN` | | die verschlüsselte, geprüfte Verbindung zum Modul; nur Anzeige |
| Modul koppeln | `2s HALTEN: KOPPELN`; `Gleiche Zahl` mit `2s HALTEN: GLEICH`, solange die Zahl zu sehen ist | | 2s Halten koppelt innerhalb der 30s, die KOPPELN am Modul öffnet ([Das Servo Modul](Nodes-servo-de.md)). Gesperrt, mit dem Grund in der Hilfezeile, ohne Verbindung, während eines Koppelns und solange das Modul ARMED ist oder seine Schiene oder ein Port ein ist. Ist der Prüfstand ARMED, eine Versorgung ein oder eine Programmierung aktiv, bewirkt das Halten nichts und das Band zeigt `KEIN KOPPELN, LÖSCHEN, LÖSEN: DISARM, SCHALTE NETZTEILE AUS, VERLASSE PROGRAMMIERUNGEN` |
| Nicht die gleiche Zahl | | | nur, solange die Zahl zu sehen ist: Tippen lehnt das Koppeln ab |
| Bond löschen | `2s HALTEN: LÖSCHEN` | | 2s Halten löscht den Schlüssel des Panels; gesperrt und abgelehnt wie Modul koppeln, ohne Verbindung aber nicht gesperrt |
| Modulverbindung | `VERBUNDEN, HB EIN`, `VERBUNDEN OHNE ARM`, `STANDALONE, HB AUS`, `PANEL WEG, HB AUS`, `STOP, HB AUS`, `--` | | die Sicht des Moduls auf das Panel und ob seine Heartbeat-Leitung läuft; `VERBUNDEN OHNE ARM`: das Modul nimmt die Verbindung erst mit einem auf seinem Bildschirm gehaltenen ARM an |
| IOmcu-Board | `4 SERVO MODUL(9x) 4.47`, `3 CORE2350B 4.45`, `KEINER`, `IOMCU VERLOREN`, `--` | | der IOmcu hinter dem Modul: Board 4 (das Servo Modul(9x)) oder 3 (der Core2350B), und sein Link-Protokoll; `KEINER` vor seiner IDENTITY, `IOMCU VERLOREN` nach 1000ms ohne Antwort |
| Modulzustand | `SAFE`, `AM MODUL HALTEN`, `ARM WARTET`, `ARM GESENDET`, `ARMED` | | das Schalten auf ARMED, wie das Modul es führt; `AM MODUL HALTEN`, solange die ARM-Karte des Moduls auf ihr 2s-Halten wartet |
| Schiene | `AUS`, `SCHIENE STARTET`, `EIN 6.02V`, `AUSGELÖST 0x1000` | | die Servoschiene laut POWER, mit ihrer Spannung (Board 4 RAIL_V_MV, Board 3 der Ausgang des PD mini); AUSGELÖST mit dem Register TRIPPED von POWER |
| Eingang | `14.95V`, `--` | | die Spannung, die die Schiene speist: Board 4 VIN, Board 3 der Eingang des PD mini |
| Ports ein | `S1 S3`, `KEINE` | | die Ports, die POWER als ein liest, S1 bis S9 |
| Fehler | `KEINE`, `0x0004` | | STATUS FAULTS des IOmcu |
| ARM Modul | `2s HALTEN: ARM`, `AM MODUL HALTEN` | | 2s Halten schreibt ARM an das Modul, das seine ARM-Karte öffnet ([Die ARM-Karte](Nodes-servo-de.md#die-arm-karte)); 2s Halten auf dem Bildschirm des Moduls binnen 10s schaltet seinen IOmcu nach den Regeln des Moduls auf ARMED und beendet damit einen gesetzten STOP oder PANEL WEG. Mit Bond und APP MODE des Moduls ein schaltet es sofort auf ARMED, ohne seine Karte. Das Band liest `AM SERVO MODUL BESTÄTIGEN: 2s AUF SEINEM BILDSCHIRM HALTEN, BINNEN 10s`, und `ARM AM SERVO MODUL NICHT BESTÄTIGT: ES BLEIBT SAFE. HALTE ARM, DANN 2s AM MODUL`, wenn die Karte ohne Halten schließt; gesperrt mit `NOCH NICHTS VOM MODUL: SCHALTE ES EIN` ohne Frame in den letzten 500ms und mit `GESTOPPT: DRÜCKE STOP, DANN HALTE IHN 2s`, solange der STOP des Panels gesetzt ist |
| SAFE Modul | | | Tippen schreibt SAFE: ARM 0 sofort, kein Halten |

Jede Live-Zeile liest `--` ohne Frame in den letzten 500ms. Das Wort des
Eintrags in der linken Liste nennt zuerst, was ein ist: `ARMED` (oder
`ARM WARTET`, `ARM GESENDET`) in Rot, dann `AM SERVO MODUL BESTÄTIGEN`,
`SCHIENE STARTET` in Gelb, `SCHIENE EIN` in Rot mit einem Blitz und
`PORTS EIN` in Gelb bei ausgeschalteter Schiene, dann die Sicht des Moduls auf das Panel: `VERBUNDEN` in Grün,
`STANDALONE`, `PANEL WEG` und `STOP` in Gelb. Die Wörter sind die
des Moduls auf seinem eigenen Bildschirm.

![Dasselbe Modul bei SAFE, gezogen bis ARM MODUL und SAFE MODUL](img/de/setup-wireless-srv-arm.png)

Ein am Panel abgelehntes ARM sagt im Band warum: `KEIN ARM DES SERVO MODULS, GESTOPPT: DRÜCKE STOP, HALTE IHN 2s, DANN ARM` ,
`KEIN ARM DES SERVO MODULS: ES SENDET NICHTS. SCHALTE ES EIN UND WARTE AUF DIE VERBINDUNG` oder
`KEIN ARM DES SERVO MODULS OHNE BOND: KOPPLE ZUERST DAS SERVO MODUL`. Ein Modul, das
verloren geht, während es einen Ausgang ein zeigte (ARMED oder das
Schalten dorthin, die Schiene ein oder im Start, ein Port ein), ist ein
Fehler des Panels: SAFE, alle Ausgänge aus, und das Band liest
`SERVO MODUL BEI AUSGANG EIN VERLOREN: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN ARM`; ein Modul, ARMED unter einem Lauf, das 450ms keine Befehle
annimmt oder dessen Bond verloren geht, liest `SERVO MODUL NAHM KEINE BEFEHLE AN: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN ARM`; ein Modul, das ein AUS ablehnt
und den Ausgang weiter ein zeigt, liest `SERVO MODUL LEHNTE EIN AUS AB: ALLES AUS. TRENNE SEINE VERSORGUNG, WENN NOCH EINER AN IST`; ein Modul, das ein AUS 1000ms nicht annimmt,
liest `SERVO MODUL: SCHIENE EVTL. NOCH EIN. MODUL
STROMLOS MACHEN. PRÜFSTAND-AUSGÄNGE AUS` oder nennt seine Ports, und ARM Modul zeigt `AUS NICHT GENOMMEN: TRENNE DIE VERSORGUNG`, bis es das AUS annimmt ([Ein AUS, das das
Modul nicht annimmt](Nodes-servo-de.md#ein-aus-das-das-modul-nicht-annimmt));
das Log des Laufs nennt es an der Stelle `NODE`. SERVO MODUL ZURÜCKSETZEN
setzt Servo Modul auf AUS zurück; das gebundene Modul bleibt. Ein Modul,
dessen INFO eine andere Rolle oder ein anderes Protokoll nennt, liest
`ROLLE r, PROTOKOLL p`, eines, das die Servorolle auf einer anderen
Platine als dem ES3C28P (Platine 2) nennt, `PLATINE b: KEIN SERVO`, und
keiner von beiden bekommt ein KEEPALIVE.

### WIRELESS: der Etikettendrucker

![WIRELESS auf dem DRUCKER-Eintrag, die Rolle gelesen](img/de/printer-idle.png)

Der DRUCKER-Eintrag bindet den Etikettendrucker, der die Servo-Etiketten
druckt (DRUCKEN im SERVO-ETIKETT, [Servo-de.md](Servo-de.md)), einen
Supvan T50M Pro über Bluetooth LE. Der Drucker hat keinen Schalter: das
Panel verbindet sich für eine Anfrage und beendet die Verbindung 30s
nach seiner letzten Antwort. Die Verbindung nutzt die freie Verbindung,
die auch ein Geräte-Update nutzt: eine Anfrage wird während eines Updates
abgelehnt, ein Update während einer Anfrage oder einer Druckersuche. Eine
Suche listet jedes Gerät, zu dem eine Druckerdatei passt
([Printers-de.md](Printers-de.md)), mit dem Namen der Datei neben dem des
Geräts; der T50M Pro zeigt keinen Dienst an, so listet seine eingebaute
Datei die Geräte, deren öffentliche Adresse mit `A4:93:40` beginnt, und
eine zufällige Adresse bindet nichts. Eine Suche, die Geräte gehört hat
und zu keinem eine Datei fand, zeigt `KEINE DRUCKERDATEI PASST (n GEHÖRT): SIEHE UPDATES`. Ein
verbundener Drucker zeigt sich nicht an: eine Suche innerhalb der 30s
beendet zuerst die Verbindung und startet, sobald die Trennung durch ist,
spätestens 2s danach; so steht auch der gebundene Drucker in der Liste.
Eine laufende Anfrage lehnt die Suche ab. BINDEN auf SEARCH liest die
Rolle bei SAFE sofort, so füllen sich Rolle und Etiketten übrig: für
einen neuen Drucker und für denselben nach BINDUNG LÖSEN. Eine laufende
Anfrage endet zuerst; der gebundene Drucker mit bekannter Rolle wird
nicht erneut gelesen. BINDUNG LÖSEN setzt Zustand auf `NICHT GEBUNDEN`
und Rolle und Etiketten übrig auf `--`, alle drei zusammen.
Das Binden einer anderen Adresse leert Rolle und Etiketten übrig auch
während einer Anfrage für den alten Drucker, und deren Ende lässt sie
leer. SEARCH markiert den gebundenen Drucker, gleich in welcher
Schreibweise SETUP seine Adresse hält.

Auf der Station (Station-Schritt H1, Rolle 40x30mm): die erste Verbindung
einer Sitzung dauerte 4.94s, spätere 0.1s bis 0.8s; die MTU war 240; das
Etikett entstand in 37ms bis 42ms zu einem Datenstrom von etwa 2.000 Byte;
ein Etikett dauerte 4.2s bis 6.7s von der Anfrage bis `GEDRUCKT`. Ein
Drucker, der ausgeht, wird nur bis zum Ende der 30s nach seiner letzten
Antwort gesucht.

| Zeile | Werte | Wirkung |
| --- | --- | --- |
| Drucker suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH ARM BEENDET` | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s nach Druckern; bei ARMED zeigt das Band `KEINE DRUCKERSUCHE BEI ARMED: SCHALTE ERST AUF SAFE`; während einer Anfrage `DRUCK LÄUFT: NACH DEM ENDE SUCHEN`; während eines Geräte-Updates `KEINE DRUCKERSUCHE WÄHREND EINES UPDATES: WARTE SEIN ENDE AB`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; ist Bluetooth LE 10s nach dem Tippen nicht bereit, `BLUETOOTH STARTET NOCH: WARTE, DANN SUCHE NEU`. Das Schalten auf ARMED beendet eine Suche. SEARCH öffnet in jedem Fall |
| Gebundener Drucker | der Name des gebundenen Druckers, sonst seine Adresse, sonst `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Treiber | `T50M PRO V1 EINGEBAUT`, `NIIMBOT B1 V2 KARTE`, `KEINE DRUCKERDATEI: SIEHE UPDATES`, `DATEIFEHLER E07 ZEILE 12` | die Druckerdatei, die den gebundenen Drucker treibt (`prn_drv`); Tippen öffnet die Treiberliste unten |
| Adresse | `A4:93:40:30:FA:71 P` oder `--` | die gebundene Adresse und ihr Typ |
| Zustand | `NICHT GEBUNDEN`, `BEREIT`, `VERBUNDEN`, `SUCHE LÄUFT`, `VERBINDET`, `LIEST ROLLE`, `BAUT ETIKETT`, `SENDET 3/5`, `DRUCKT`, `PRÜFT ZÄHLER`, `ROLLE GELESEN`, `GEDRUCKT, 293 ÜBRIG` oder der Fehler der letzten Anfrage | Verbindung und letzte Anfrage |
| Rolle | `40x30mm ABST. 3mm`, `KEIN ETIKETT: LEGE EINE ROLLE EIN`, `--` | Etikettengröße und Abstand, wie der Drucker sie meldet; bei einer Druckerdatei mit `roll source fixed` die gewählte Rolle: Tippen listet die Rollen der Datei, die angetippte bleibt in `prn_roll` |
| Etiketten übrig | `293`, `--` | der Zähler des Druckers für die Rolle |
| Drucker lesen | der Name des gebundenen Druckers | Tippen liest Rolle und übrige Etiketten; gesperrt ohne gebundenen Drucker (`KEIN DRUCKER GEBUNDEN: suche oben einen`), während einer Anfrage (`DRUCKER BELEGT: warte, bis die letzte Anfrage endet`) und während eines Updates (`UPDATE LÄUFT: nach dem Update drucken`) |
| Testetikett | der Name des gebundenen Druckers | Tippen druckt das Testetikett des Bench; die Sperren von Drucker lesen und `KEIN DRUCK BEI ARMED ODER IM LAUF: tippe erst auf DISARM` |

![Nichts gebunden](img/de/printer-none.png)

![Die Treiberliste](img/de/printer-driver.png)

Die Treiberliste hält höchstens 8 Zeilen, in dieser Reihenfolge:

1. die geltenden Dateien, die zur Adresse und zum Namen des gebundenen
   Druckers am besten passende zuerst; Tippen hält ihre ID in `prn_drv`
   und fordert Speichern an, die nächste Anfrage nutzt sie;
2. jede abgelehnte Kartendatei mit ID, Code und Zeile, etwa
   `niimbot-b1 E07 ZEILE 12`; Tippen zeigt `niimbot-b1.prn: DATEIFEHLER
   E07 ZEILE 12` im Band;
3. jede Kartendatei, die eine eingebaute Datei derselben ID übertrifft
   (gleiche oder höhere Version): `T50M P V1 UNGENUTZT`;
4. `E31: n UNGELESEN`, wenn der Ordner mehr als 16 Dateien hält;
5. `DATEIEN NEU LESEN`, immer zuletzt: Tippen liest `BENCH/PRINTER/CONF`
   neu und nimmt den Treiber neu.

Eine Zeile zeigt die ersten 10 Zeichen des Namens einer Datei (6 in der
Zeile einer übertroffenen Datei) und die ersten 10 der ID einer
abgelehnten Datei. Eine Liste über 8 Zeilen zeigt
ihre ersten 7 und `DATEIEN NEU LESEN`;
`print files` auf der Konsole listet jede Datei. Wahl und `DATEIEN NEU
LESEN` werden abgelehnt, während eine Anfrage oder eine Suche läuft
(`DRUCK ODER SUCHE LÄUFT: TREIBER NACH DEM ENDE ÄNDERN`) und während ein
Update läuft.

![Keine Druckerdatei passt](img/de/printer-nomatch.png)

![Ein Etikett in SENDET 3/5](img/de/printer-printing.png)

![Das Etikett gedruckt, 292 übrig](img/de/printer-done.png)

Der Eintrag, geöffnet mit gebundenem Drucker und noch nicht gelesener
Rolle, liest die Rolle einmal, bei SAFE. DRUCKER ZURÜCKSETZEN ändert
nichts: der Eintrag hält keine Einstellung, und die Bindung bleibt. Eine
Anfrage, die mit einem Fehler endet, zeigt seinen Text im Band:

| Text | Bedeutet |
| --- | --- |
| `KEIN DRUCKER GEBUNDEN` | keine Adresse gebunden |
| `KEINE DRUCKERDATEI: SIEHE UPDATES` | `prn_drv` nennt eine ID, zu der keine Druckerdatei lädt; keine Verbindung |
| `DRUCKERDATEI FEHLERHAFT: LADE NEU` | der Auftrag der Druckerdatei brach eine Regel der Engine: ein Wert zu groß für seine Kodierung, ein Bereich außerhalb seines Rahmens oder die Grenze von 120s je Auftrag |
| `NICHT DA: SCHALTE DEN DRUCKER EIN` | 10s nach der Anfrage keine Verbindung: der Drucker ist aus oder außer Reichweite |
| `FUNK VOLL: SCHALTE EIN GERÄT AUS` | das C6-Funkmodul lehnte den Verbindungsaufbau mit HCI 0x09 oder 0x07 ab: alle seine Verbindungen sind belegt, so bei einem C6-Image für 6 Verbindungen, während 6 Geräte verbunden sind; endet sofort, ohne die 10s zu warten |
| `BLUETOOTH NICHT BEREIT: WARTE KURZ` | Bluetooth LE kam nicht hoch |
| `KEIN ETIKETTENDRUCKER: BINDE ANDERS` | dem gebundenen Gerät fehlt der Dienst des Druckers |
| `DRUCKER PASST NICHT: NIMM ANDEREN` | die MTU der Verbindung liegt unter `mtu_min` der Druckerdatei: 131 Byte beim T50M Pro |
| `DECKEL OFFEN`, `KEIN ETIKETT: LEGE EINE ROLLE EIN`, `ETIKETTENFEHLER: LEGE ROLLE NEU EIN`, `DRUCKERAKKU SCHWACH`, `DRUCKKOPF HEISS` | der Status des Druckers |
| `DRUCKER BESCHÄFTIGT: WARTE KURZ` | der Drucker blieb 5s beschäftigt |
| `KEINE ANTWORT: SCHALTE AUS UND EIN` | die Antwort eines Schritts blieb aus |
| `ABGELEHNT: SCHALTE IHN AUS UND EIN` | die Verbindung lehnte ein Schreiben ab |
| `VERBINDUNG VERLOREN` | die Verbindung riss im Auftrag ab, ohne Ergebnis |
| `VERBINDUNG VERLOREN: DRUCKE NEU` | die Verbindung riss ab, kam wieder, und der Zähler blieb |
| `NICHT GEDRUCKT: VERSUCHE ES NEU` | der Etikettenzähler blieb bei 3 Lesungen gleich |
| `ROLLE GEWECHSELT` | die Rolle wechselte im Auftrag |
| `ZU KLEIN: NIMM EIN GRÖSSERES ETIKETT`, `ZU GROSS: NIMM KLEINERES ETIKETT` | die Rolle liegt außerhalb der Grenzen der Druckerdatei (15 x 20mm bis 48 x 100mm beim T50M Pro) oder unter den 75 Punkten mal 20mm des Layouts; zu groß auch für ein Etikett, dessen Block 131.072B überschreiten würde |
| `DRUCK GESTOPPT` | `print stop` auf der Konsole |
| `UPDATE LÄUFT` | ein Geräte-Update läuft |
| `KEIN SPEICHER: STARTE PANEL NEU` | der Block von 100kB für das Etikett wurde verweigert |
| `NICHT BEI ARMED: ERST DISARM` | der Bench ist ARMED |

### WIRELESS: SEARCH

![SEARCH beim Leistungsmodul, zwei Module gefunden](img/de/setup-wireless-search.png)

SEARCH findet und bindet die IMU, das Dial, Leistungs-, Auswucht-, Winkel-
und Servo Modul und den Etikettendrucker. Sensor suchen, Dial suchen,
Modul suchen und Drucker suchen öffnen es und fordern eine Suche von 10s
an; Gebundener Sensor, Gebundenes Dial, Gebundenes Modul und Gebundener
Drucker öffnen es mit der Liste der letzten Suche, ohne Suche. Eine Suche, die die Zeile ablehnt
(ARMED, eine laufende Suche, Bluetooth nicht bereit), nennt den Grund im
Band, und SEARCH öffnet mit der letzten Liste. Das Home-Feld
führt zurück zu SETUP > WIRELESS auf den Eintrag des Geräts.

| Teil | Wo, Koordinaten im Körper | Was er zeigt oder tut |
| --- | --- | --- |
| Zustandszeile | x 16, y 12 | `SUCHE LÄUFT: NOCH 7s` während einer Suche, von 10s abwärts gezählt; `n GEFUNDEN: ZUM BINDEN EINES ANTIPPEN`; `KEINS GEFUNDEN`; `DURCH ARM BEENDET`; `NOCH KEINE SUCHE: AKTUALISIEREN ANTIPPEN` |
| Fundliste | Zeilen von 640 x 48px im Abstand von 52px ab x 16, y 44 | die Geräte der letzten Suche, das stärkste zuerst, bis zu 8: der Name, sonst die Adresse, und der RSSI, `rcbench-pwr-3456  -58dBm`; das gebundene in der Akzentfarbe hervorgehoben. Der Controller leert die Liste beim Start einer Suche und füllt sie an ihrem Ende |
| Karte | x 680, 328px breit, y 12 bis 154 | die Art des Geräts, seine Verbindung wie in der linken Liste, `GEBUNDEN` und der Name des gebundenen Geräts, sonst seine Adresse, sonst `KEINS`; unter einem Namen seine Adresse mit ihrem Typ in der Schrift 8 x 16px bei y 138 |
| AKTUALISIEREN | 328 x 56px bei x 680, y 156 | eine neue Suche von 10s mit den Regeln von Dial suchen und Modul suchen; grau während einer Suche, dort zeigt Tippen `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s` |
| BINDUNG LÖSEN | 328 x 56px bei x 680, y 228 | `2s HALTEN: BINDUNG LÖSEN`, ein Halten von 2s, das das gebundene Gerät vergisst (unten); vor 2000ms losgelassen zeigt das Band `Halte 2s, um die Bindung zu lösen.`; grau, solange nichts gebunden ist, dort zeigt Tippen `NICHTS GEBUNDEN: KEINE BINDUNG ZU LÖSEN` |
| Ausgeblendete | x 680, y 300, Schrift 10 x 20px | nur bei der IMU: die Geräte, die die letzte Suche hörte und nicht listete, `4 ANDERE GERÄTE AUSGEBLENDET`; keine während einer Suche oder ohne solche |

![SEARCH bei der IMU, zwei Sensoren gefunden und vier ausgeblendet](img/de/setup-wireless-imu-search.png)

![Die Bindungsfrage von SEARCH](img/de/setup-wireless-search-bind.png)

Tippen auf ein gefundenes Gerät öffnet die Bindungsfrage anstelle der
Liste, 700 x 280px bei x 162, y 100: `LEISTUNGSMODUL BINDEN?`
(`IMU BINDEN?`, `DIAL BINDEN?`, `AUSWUCHTMODUL BINDEN?`), der Name des Geräts, seine
Adresse und sein RSSI, das gebundene Gerät, das es ersetzt,
`DIE BINDUNG WIRD BEI SAFE VON SELBST GESPEICHERT`, dann ABBRECHEN und
BINDEN, je 300 x 56px. ABBRECHEN und das Home-Feld schließen sie und binden
nichts. BINDEN fordert beim Controller die Bindung des Geräts an seinem
Platz in der Liste an; die Frage schließt, und SEARCH bleibt. Karte und
hervorgehobene Zeile folgen, sobald der Controller es gebunden hat, und
das Panel behält Adresse und Name in SETUP und speichert sie bei SAFE von
selbst, sonst, sobald der Prüfstand SAFE ist.

BINDEN bindet nichts, schließt die Frage und nennt den Grund im Band:

- während einer Suche: `SUCHE LÄUFT: DAS MODUL NACH DEM ENDE WÄHLEN`,
  beim Dial `SUCHE LÄUFT: DAS DIAL NACH DEM ENDE WÄHLEN`, bei der IMU
  `SUCHE LÄUFT: DEN SENSOR NACH DEM ENDE WÄHLEN`;
- wenn das angetippte Gerät nicht an seinem Platz in der Liste steht:
  `MODUL NICHT GEBUNDEN, LISTE GEÄNDERT: WÄHLE ES ERNEUT`, beim Dial
  `DIAL NICHT GEBUNDEN, LISTE GEÄNDERT: WÄHLE ES ERNEUT`, bei der IMU
  `SENSOR NICHT GEBUNDEN, LISTE GEÄNDERT: WÄHLE IHN ERNEUT`;
- bei der IMU, während ihre Kalibrierung läuft oder Bluetooth LE startet:
  `JETZT KEINE BINDUNG, KALIBRIERUNG LÄUFT ODER BLUETOOTH STARTET: WARTE`;
- beim Drucker während einer Anfrage: `DRUCK LÄUFT: BINDUNG NACH DEM ENDE
  ÄNDERN`; während eines Geräte-Updates: `UPDATE LÄUFT: BINDUNG DANACH
  ÄNDERN`. BINDUNG LÖSEN, 2000ms gehalten, wird mit denselben Texten
  abgelehnt.

Die Bindung des Druckers gehört keinem Controller: BINDEN schreibt
Adresse und Name in SETUP (`prn_ble`, `prn_name`) und fordert sofort
Speichern an, BINDUNG LÖSEN leert beide. Die nächste Anfrage verbindet
mit der neuen Adresse. BINDUNG LÖSEN der IMU leert ihre Adresse und
ihren Namen in SETUP (`imu_ble`, `imu_name`) und fordert Speichern an;
der Controller trennt die Verbindung, sobald er die leere Adresse
übernimmt.

Tippen auf ein Gerät während einer Suche öffnet keine Frage und zeigt den
Text der Suche. Eine Bindung, die der Controller nach BINDEN ablehnt, hinter
einer zuerst gestarteten Suche oder einer geänderten Liste, zeigt dieselben
Texte.

Eine Änderung der Sicht des Geräts, ein RSSI, die verbleibenden Sekunden
oder der Zustand der Verbindung, zeichnet SEARCH neu. Sie schließt keine
Frage und bricht kein Antippen ab.

BINDUNG LÖSEN, 2000ms gehalten, fordert beim Controller einmal an, das
gebundene Gerät zu vergessen. Der Controller trennt die Verbindung (ein
Disconnect, oder der laufende Connect wird abgebrochen) und verbindet sich
danach mit nichts. Das Panel behält eine leere Adresse und einen leeren
Namen in SETUP und fordert Speichern an, so bleibt das Gerät auch nach
einem Neustart ungebunden. Die Karte zeigt `KEINS`, die Zeile GEBUNDEN der
linken Liste zeigt `KEINS`, und BINDUNG LÖSEN wird grau. Eine Wahl auf
SEARCH bindet wieder ein Gerät. Ein Finger, der von BINDUNG LÖSEN
gleitet, oder ein gebundenes Gerät, das vor 2000ms wegfällt (eine andere
Bindung, das Gerät AUS), beendet das Halten ohne Lösen. Die Bindungsfrage
verdeckt BINDUNG LÖSEN, solange sie offen ist. BINDUNG LÖSEN gehört nicht
zu den Fokuselementen des Dial: Nichts, was das Dial sendet, schließt ein
Halten ab.

ARMED lehnt BINDUNG LÖSEN nur beim Servo Modul ab, ebenso eine
eingeschaltete Versorgung, eine Programmierung, die einen Port hält, und ein
Modul bei ARMED oder mit Schiene oder Port ein: Der Prüfstand muss ruhen,
während der Schlüssel des Moduls gelöscht wird. Zum Prüfstand zeigt das Band
`KEIN KOPPELN, LÖSCHEN, LÖSEN: DISARM, SCHALTE NETZTEILE AUS, VERLASSE PROGRAMMIERUNGEN`.
Bei den übrigen trifft das Lösen, was das Gerät nutzt, wie eine verlorene
Verbindung:

| Gerät | Während ein Lauf es nutzt |
| --- | --- |
| Dial | ein Dial in VERBUNDEN oder GESTÖRT ist sofort verloren; bei ARMED ist das ein Fehler: SAFE, jeder Ausgang aus |
| Leistungsmodul | die Messwerte enden; ein Lauf, der auf das Modul zählt (INA228-QUELLE NODE, ein Lauf, der BENCH liest), überbrückt den Ausfall bis 300ms und endet dann als Fehler, jeder Ausgang aus; ein ARM auf NODE wird abgelehnt, solange kein Messwert kommt |
| Auswuchtmodul | die Messwerte veralten; das Modul treibt keinen Ausgang, sonst geschieht nichts |
| Winkelmodul | ein Lauf, der seinen Winkel liest, überbrückt den Ausfall bis 300ms und endet dann |
| Drucker | abgelehnt, während eine Anfrage läuft; der Drucker treibt keinen Ausgang |

![SEARCH während einer Suche nach dem Dial](img/de/setup-wireless-search-scan.png)

### SD CARD: welche Logs geschrieben werden, und wohin

![SD CARD](img/de/setup-card.png)

| Einstellung | Bereich | Vorgabe | Schreibt |
| --- | --- | --- | --- |
| Auto-Aufzeichnungen | AUS, EIN | EIN | `SERVOnnn.CSV`, `MOTORnnn.CSV` und `SUPPLnnn.CSV` in Ordner Auto-Aufzeichnungen: eine Aufzeichnung je ARMED- und Netzteil-Lauf; `RSRVnnn.CSV` je ARMED-Zeit des Servo Moduls |
| Testaufzeichnungen | AUS, EIN | EIN | `ATESTnnn.CSV` mit seiner `ATESTnnn.TXT`, `LIMITnnn.CSV` mit seiner `LIMITnnn.TXT` und `RUDDRnnn.CSV` mit seiner `RUDDRnnn.TXT` in Ordner Testaufzeichnungen: den AUTOMATISCHEN TEST, LIMIT RUN und RUDER AUTO, jeweils wie die Einstellung beim Start des Laufs steht |
| Schreiben per Browser | OFFEN, ZUGANGSCODE, HALTEN, AUS | OFFEN | selbst nichts: was ein Browser braucht, um die Karte über die Seite von WI-FI zu ändern ([Schreiben per Browser](#schreiben-per-browser)) |
| Ordner Auto-Aufzeichnungen | ein Ordner, siehe unten | `BENCH/LOGS` | wohin Auto-Aufzeichnungen schreibt |
| Ordner Testaufzeichnungen | ein Ordner, siehe unten | `USER/LOGS` | wohin Testaufzeichnungen schreibt |

- Bei AUS werden weder Dateien geschrieben noch Nummern vergeben.
  Kartenmeldungen für diese Art von Lauf bleiben ebenfalls aus.
- Die Einstellung Auto-Aufzeichnungen wird bei jedem Durchlauf der Control-Task gelesen.
  Schaltest du während eines Laufs auf AUS, wird seine Datei geschlossen.
  Schaltest du während eines ARMED- oder Netzteil-Laufs auf EIN, beginnt
  eine neue Datei, aber keine, solange ein Lauf von SERVO oder MODELL den
  Prüfstand hält.
- Testaufzeichnungen wird gelesen, wenn 2s HALTEN: ARM + START auf TEST
  oder LIMIT RUN den Lauf startet.
  Der Test behält den Zustand vom Start. Bei AUS
  zeigen die Laufkarte und der Kasten auf LIVE `TESTAUFZEICHNUNGEN AUS` an der
  Stelle der Dateinamen.
- BERICHT unter PRÜFLING in den OPTIONEN des SERVO-Hubs entscheidet bei Testaufzeichnungen EIN,
  ob `ATESTnnn.TXT` geschrieben wird.
- Das Fehlerprotokoll, `BENCH/RCBENCH.LOG`, wird unabhängig von beiden
  geschrieben.
- [Logs](#logs) nennt die Namen und die Nummerierung.

Ein Tipp auf eine Ordnerzeile öffnet die Bildschirmtastatur über der Liste
mit dem aktuellen Ordner als Eingabe. Die Taste `.` schreibt dort `/`. OK
übernimmt den Ordner, in Großbuchstaben, als Änderung: SPEICHERN behält
ihn wie einen Wert, und die Warnung beim Verlassen von SETUP nennt ihn.
ABBRECHEN und das Home-Feld lassen den Ordner unverändert. Lehnt die Karte
den eingegebenen Ordner ab, bleibt die Tastatur nach OK offen. Der bisherige
Ordner gilt weiter; rechts vom Titel steht der Grund:

![Die Ordner-Tastatur mit einem abgelehnten Ordner von 9 Zeichen](img/de/setup-folder.png)

| Abgelehnt | Beispiel | Zeile |
| --- | --- | --- |
| ein leerer Ordnername: nichts getippt, oder ein `/` am Anfang, am Ende oder doppelt | `/LOGS`, `LOGS/`, `A//B` | `Ein Ordnername ist leer` |
| ein Ordnername mit mehr als 8 Zeichen | `BENCHLOGS` (`BENCHLOG` wird genommen) | `Höchstens 8 Zeichen je Ordner` |
| mehr als 2 Ordner | `A/B/C` (`A/B` wird genommen) | `Höchstens 2 Ordnerebenen` |
| ein Zeichen außer A-Z, 0-9, `_` und `-` | `MY LOGS` | `Nur A-Z, 0-9, _ und -` |
| ein Gerätename von Windows: CON, PRN, AUX, NUL, COM1 bis COM9, LPT1 bis LPT9 | `AUX/LOGS` | `Reservierter Name` |
| ein Ordner der eigenen Dateien des Prüfstands: `BENCH/ESC`, `BENCH/KST`, `BENCH/HITEC`, `BENCH/ESCW`, `BENCH/YGE`, `BENCH/PRINTER`, `BENCH/BALANCE`, `BENCH/SETUP`, `BENCH/LA` | `BENCH/KST` (`BENCH/KSTX` wird genommen) | `Für Prüfstand-Dateien reserviert` |

Jeder Ordnername, den das Panel nimmt, ist ein kurzer 8.3-Name von FAT (File
Allocation Table), auf jedem Computer derselbe. Der längste Ordner hat 17
Zeichen, `ABCDEFGH/12345678`. Ein ungültiger gespeicherter Ordner, etwa von einer anderen Firmware,
wird nicht verwendet. Die Aufzeichnungen gehen stattdessen in den
Vorgabeordner ihrer Art, und LOGS listet diesen Ordner.

### SD CARD: die Sicherung der Einstellungen

Das Panel hält seine Einstellungen im NVS (non-volatile storage) seines
eigenen Flash. Ein vollständiges Flashen des Panels löscht das NVS und mit
ihm die Bindungen von Dial, Modulen und IMU. Die Sicherung legt eine Kopie
auf die Karte.

![SD CARD am Ende der Liste: Einstellungen sichern geschrieben](img/de/setup-card-backup.png)

| Zeile | Antippen | Wert | Nimmt kein Antippen |
| --- | --- | --- | --- |
| Einstellungen sichern | schreibt die gespeicherten Einstellungen als `BENCH/SETUP/SETTINGS.TXT`; jedes Antippen ersetzt sie | `SCHREIBT`, `GESCHRIEBEN`, `KARTE VOLL` oder `FEHLER, CODE n` (Codes unten) | `Keine Karte: Lege eine ein`; `Änderungen nicht gespeichert: Tippe erst auf SPEICHERN`, solange SPEICHERN angeboten ist: Die Datei enthält, was der Speicher enthält, keine Änderung |
| Einstellungen laden | öffnet BACKUP | keiner | `Nicht bei ARMED: erst DISARM` |

**Die Dateien.** Alle liegen in `BENCH/SETUP`, einem FEST-Ordner von
[Files](#files):

| Datei | Geschrieben |
| --- | --- |
| `SETTINGS.TXT` | von Einstellungen sichern |
| `AUTO1.TXT` | bei jedem Schreiben der Einstellungen ins NVS mit eingesteckter Karte: die neueste Kopie |
| `AUTO2.TXT`, `AUTO3.TXT` | die Kopien davor; die nächste Kopie entfernt `AUTO3.TXT` |
| `AUTO.TMP`, `SETTINGS.TMP` | eine Datei, während sie geschrieben wird |

Eine Datei wird zuerst ganz unter ihrem `.TMP`-Namen geschrieben. Erst dann
rücken die Kopien weiter: `AUTO3.TXT` entfällt, `AUTO2.TXT` wird
`AUTO3.TXT`, `AUTO1.TXT` wird `AUTO2.TXT`, die neue Datei wird `AUTO1.TXT`.
Eine volle Karte oder ein fehlgeschlagenes Schreiben lässt die Kopien, wie
sie waren. Geschrieben wird in der Logger-Task neben den Logs; Seiten und
Control-Task warten nicht auf die Karte. Jeder Auftrag nimmt die
Auftragssperre der Karte, die FILES und die Schreibzugriffe der WLAN-Seite
teilen, und wartet nicht darauf: Solange einer von ihnen sie hält, wartet
der Auftrag auf den nächsten Durchgang der Logger-Task. So verschiebt eine
Kopie nie die Dateien, während eine Bearbeitung einer von ihnen
gespeichert wird.

**Die automatische Kopie.** Ein Speichern, das das NVS erreicht, während
eine Karte eingehängt ist, schuldet eine Kopie; ein Speichern ohne Karte
schreibt keine, und eine später eingesteckte Karte bekommt dafür keine.
Solange BACKUP zu sehen ist, wartet eine geschuldete Kopie und wird
geschrieben, sobald BACKUP verlassen wird; so behalten die gelisteten
Dateien Namen und Datum. Nach jeder Kopie wird die Liste neu gelesen.
Eine Kopie, die die Karte nicht erreicht, steht einmal im Meldeband:
`Die Kopie der Einstellungen fehlt: Die Karte ist voll. Lösche Dateien in FILES.` oder
`Die Kopie der Einstellungen wurde nicht geschrieben. Lege die Karte neu ein (Code n).` Der nächste Fehler
steht erst nach einer gelungenen Kopie wieder dort. Eine fehlgeschlagene
Kopie ist kein Fehler des Prüfstands: Ausgänge, Netzteil und ARMED bleiben,
wie sie sind. Sie kostet nichts, was der Prüfstand treibt, und die
Einstellungen selbst liegen im NVS.

**BACKUP.** Einstellungen laden öffnet die Seite, und sie liest den Ordner
jedes Mal neu:

![BACKUP: die Einstellungsdateien der Karte, die neueste gewählt](img/de/setup-backup.png)

- Links eine Karte je Datei: ihr Name, das Datum ihrer `Written:`-Zeile und
  die Panel-Version ihrer `Panel:`-Zeile, wie die ersten 256B der Datei
  sie geben: Eine Zeile dahinter zeigt `Datum unbekannt` oder `Panel
  unbekannt`, eine Zeile, die sie schneiden, ihren Teil darin. `Datum
  unbekannt` steht auch für eine
  Datei, die geschrieben wurde, als die Uhr des Panels nicht gestellt war:
  Das Panel hat keinen RTC-Baustein (real-time clock) und stellt seine Uhr
  nur über eine NTP-Antwort (Network Time Protocol). Eine Datei, die keine
  Einstellungsdatei ist, zeigt `Keine Einstellungsdatei, wähle eine andere (Code n)` (Datei-Codes
  unten).
- Antippen wählt eine Datei. Rechts stehen Name, Datum und Version der
  gewählten Datei.
- 2s HALTEN ZUM LADEN lädt die gewählte Datei: 2s halten, wie bei jeder
  Aktion, die viel ersetzt. Loslassen vor 2s zeigt `Halte 2s, um die
  Einstellungsdatei zu laden.` im Meldeband. Die Taste nimmt keinen Druck
  bei ARMED, ohne gewählte Datei und für eine Datei, die keine
  Einstellungsdatei ist; die Zeile darüber nennt den Grund.
- ZURÜCK oder das Home-Tag führt zurück zu SD CARD.
- Eine Karte, die gezogen oder getauscht wird, während BACKUP zu sehen ist,
  leert die Liste, die Wahl und ein laufendes Halten; die Liste zeigt
  `Keine Karte: Lege eine ein, dann öffne dies neu.`, und die nächste Karte wird neu gelistet.
- Die Liste liest jede Datei ganz, bis 32.768B, die größte Datei, die
  Laden nimmt; ein Lesen endet bei 32.769B, also liest eine Liste höchstens
  131.076B für die vier Dateien. Sie behält die CRC-32-Prüfsumme (Cyclic Redundancy Check)
  ihrer Bytes, die Summe, die der Editor von FILES und das ETag der
  WLAN-Seite verwenden. Laden prüft, dass die gelesene Datei die gelistete
  ist: dieselbe Größe und dieselbe CRC-32. Eine seither neu geschriebene
  Datei, durch einen Browser, FILES oder einen Computer, lädt nichts, auch
  wenn die Änderung die Größe und alle ersten Zeilen behält; das Meldeband
  zeigt `Einstellungsdatei auf der Karte geändert: neu wählen.`, und die
  Liste wird ohne Wahl neu gelesen. Ein Neuschreiben zu anderen Bytes mit
  derselben Größe und derselben CRC-32 wird nicht erkannt.

Laden ersetzt alle Einstellungen: durch den Wert der Datei, wo eine Zeile
einen gibt, sonst durch den Standardwert. Die Werte gelten sofort, wie eine
Änderung, und das Speichern ins NVS wird angefordert: Es geschieht, sobald
der Prüfstand ruht (siehe [Werte behalten](#werte-behalten)). Die Antwort
steht an der Stelle der Liste:

![Eine von Hand bearbeitete Datei geladen, drei Zeilen abgelehnt](img/de/setup-backup-loaded.png)

`<Datei> geladen: n geändert, m abgelehnt`, dann jede abgelehnte Zeile:
ihre Nummer, ihr Schlüssel, ihr Code und der Grund. Die ersten 16
abgelehnten Zeilen bleiben erhalten; eine Zeile darunter zählt den Rest.
Eine ganz abgelehnte Datei lädt nichts und zeigt `<Datei> ist defekt: Lade eine neue (n/m).` Eine Datei, deren Lesen in einem Frame endet, der den Prüfstand
ARMED sieht oder ein ARM, das wartet oder eingereiht ist, wird ebenfalls
nicht geladen, wie auch immer der Prüfstand beim
Halten stand: `<Datei> nicht geladen: ARMED. Tippe DISARM.`

**Das Angebot beim Start.** Ein Panel, das nur mit den Standardwerten
startet (das NVS hielt keine Einstellungen oder nach einem Löschen die
Standardwerte), liest beim ersten Einhängen der Karte deren neueste Datei.
Hält diese andere Einstellungen, öffnet BACKUP über dem Menü, sobald der
Prüfstand SAFE ist und das Menü zeigt:

![Das Angebot beim Start](img/de/setup-backup-offer.png)

Gewählt ist die neueste Datei: das späteste `Written:`-Datum, wo zwei
Dateien eines haben, sonst `AUTO1.TXT`, `AUTO2.TXT`, `AUTO3.TXT`,
`SETTINGS.TXT` in dieser Reihenfolge. 2s HALTEN ZUM LADEN lädt sie;
ÜBERSPRINGEN oder das Home-Tag führt zurück ins Menü. Das Angebot kommt
einmal je Start. Bis es beantwortet ist, wird keine automatische Kopie
geschrieben, damit eine Kopie der Standardwerte keine gute Kopie
weiterschiebt. Ein Speichern anderer Einstellungen, bevor das Angebot
erscheint, beendet es, ebenso eine Datei, die von Hand über
Einstellungen laden geladen wird. Wird die Karte gezogen oder getauscht,
bevor das Angebot beantwortet ist, beginnt es von vorn: Die nächste Karte
wird gelistet und ihre neueste Datei erneut gelesen; ein Angebot auf dem
Bildschirm zeigt bis dahin `Keine Karte: Lege eine ein, dann öffne dies neu.` und kommt mit der neuesten Datei
dieser Karte gewählt zurück.

**Was die Datei enthält.** Jede Einstellung des Schemas (die Listen von
SETUP, MOTOR & ESC > OPTIONEN, SUPPLY, SERVO, die vier INA3221-Schlüssel
von 0.21, die keine Liste zeigt) und jeden Text: den
DUT-Namen, die Laufnotiz, das Präfix der Servo-ID, die beiden
Aufzeichnungsordner, Treiber und Rolle des Druckers und die Bindungen von
IMU, Dial, Leistungs-, Auswucht-, Winkel- und Servo Modul und Drucker, je
eine Adresse und ein Name. Sensor
SCL wird nicht geschrieben: Er folgt Sensor-SDA.

**Was sie nicht enthält.** Das WLAN-Heimnetz und sein Passwort,
HOTSPOT-PASSWORT, ZUGANGSCODE und den Schalter des Zugangscodes. Sie liegen
in einem anderen NVS-Speicher und bleiben draußen: Eine Karte wird von
jedem Computer gelesen, in den sie kommt, und eine geladene Datei darf
weder den Zugangscode abschalten noch ein Netz nennen, dem das Panel
beitritt. BACKUP sagt das unter den Dateien. Nach einem vollständigen
Flashen werden sie auf [WLAN](#wlan) neu gesetzt. Die Notizen des Panels
zu einem Update (`fw_ota`) sind keine Einstellungen und bleiben ebenfalls
draußen.

**Das Format, Version 1.** Text, den ein Mensch liest und bearbeitet, eine
Zeile je Einstellung:

```
rcbench settings, format 1
Panel: 0.24.1
Written: 2026-12-28 14:05:33 UTC
# Not in this file: the Wi-Fi home network and its password,
# HOTSPOT PASSWORD and ACCESS CODE.
# One line a setting: <key> = <value>.  A setting without a line loads
# its default.  Keep the last line, end.
pack_cells = 6                  # Cells, 1 to 14S
theme = DARK                    # Theme: DARK, LIGHT
plot_pan1 = OFF                 # One finger pans: ON, OFF
srv_dut = "SERVO"               # Device under test, for the report
dial_ble = "D4:F9:8D:00:3A:10 R" # Bound Dial: BLE address and its type
end
```

- Der Schlüssel ist der NVS-Schlüssel der Einstellung; der Kommentar nach
  `#` nennt die Einstellung auf Englisch und ihren Bereich oder ihre
  Optionen.
- Eine Zahl hat so viele Nachkommastellen wie ihr Schritt; ein Schalter ist
  `ON` oder `OFF`; eine Auswahl der englische Text ihrer Option; ein Text
  steht in doppelten Anführungszeichen, `\"` und `\\` für ein
  Anführungszeichen und einen Backslash, höchstens 23 Bytes, das Präfix der
  Servo-ID `srv_pfx` höchstens 17.
- Schlüssel und die Wörter von Schalter und Auswahl werden ohne Rücksicht
  auf Groß- und Kleinschreibung gelesen. Leerzeichen und Tabs um Schlüssel
  und Wert, leere Zeilen, Kommentare, LF und CR LF sowie eine
  UTF-8-Bytereihenfolgemarke werden angenommen.
- Die letzte Zeile, die nicht leer und kein Kommentar ist, lautet `end`.
  Einer abgeschnittenen Datei fehlt sie, und sie wird ganz abgelehnt.
- Eine Datei hat höchstens 32.768 Bytes; eine vom Panel geschriebene etwa
  15.000.

| Datei-Code | Ganz abgelehnt |
| --- | --- |
| 2 | mehr als 32.768 Bytes |
| 3 | Zeile 1 ist nicht `rcbench settings, format n` |
| 4 | das Format ist keine Zahl von 1 bis 999 |
| 5 | ein Format über 1, von einem neueren Panel geschrieben |
| 6 | kein `end` als letzte Zeile: Die Datei ist abgeschnitten |

| Zeilen-Code | Grund | Die Zeile wird übersprungen, weil |
| --- | --- | --- |
| 1 | nicht Schlüssel = Wert | kein `=`, kein Schlüssel oder eine andere `<Wort>:`-Zeile |
| 2 | unbekannter Schlüssel | keine Einstellung diesen Schlüssel hat |
| 3 | Schlüssel doppelt | der Schlüssel schon eine Zeile hatte; die erste zählt |
| 4 | Wert nicht lesbar | keine Zahl, keine Option der Auswahl, nicht ON oder OFF, ein Text ohne Anführungszeichen |
| 5 | außerhalb des Bereichs | außerhalb des Bereichs, um einen halben Schritt oder mehr neben dem Raster, oder ein Pin, den die Zeile nicht nimmt |
| 6 | Text zu lang | ein Text über 23 Bytes, `srv_pfx` über 17 |
| 7 | folgt einer anderen | `sns_scl`, der Sensor-SDA folgt |
| 8 | belegt, bleibt | eine Task die Einstellung hält, etwa der Servo-Programmierer einen Pin seines Ports; die Einstellung behält ihren Wert |

| Karten-Code | Bedeutung |
| --- | --- |
| 1 | keine Karte |
| 2 | die Karte ist voll |
| 3 | die Karte nimmt keine Datei: schreibgeschützt, oder eine Datei trägt den Namen eines Ordners |
| 4 | Schreiben, Umbenennen oder Entfernen fehlgeschlagen |
| 5 | Lesen fehlgeschlagen |
| 6 | die Datei ist weg |
| 7 | die Datei hat mehr als 32.768 Bytes |
| 8 | eine Anfrage, die der Ordner nicht nimmt |

### Werte behalten

Ein geänderter Wert wirkt sofort und wird erst in den Flash geschrieben, wenn
SPEICHERN gedrückt wird. SPEICHERN, neben KATEGORIE ZURÜCKSETZEN auf einer
Liste und allein auf den Kacheln, nennt einen von vier Zuständen der Werte.
Die Einstellungen bilden einen gemeinsamen Satz. Deshalb zeigen die
Kacheln und alle Listen denselben Speicherzustand.

| Beschriftung | Bedeutung |
| --- | --- |
| `GESPEICHERT` | Nichts ist ungeschrieben. Die Taste ist inaktiv. |
| `SPEICHERN` | Etwas ist ungeschrieben. Ein Druck fordert das Schreiben an. Auch solange FEHLER 40 (`STORE_OFF`) ansteht: Ein Druck fordert vom IOmcu sein gescheitertes Speichern erneut an ([Ein Speichern, das scheitert](Link-de.md#ein-speichern-das-scheitert)). |
| `BEI STILLSTAND` | Das Schreiben ist angefordert und wartet auf einen Moment dafür. |
| `NICHT GESPEICHERT` | Das Speichern wurde abgelehnt. Der Bildschirm kann nicht bestimmen, welche Werte das Medium erreicht haben. Scheitert ein Schlüssel, bleiben vorherige Schlüssel gespeichert; der nächste Start kann deshalb neue und alte Werte laden. Ein Druck versucht das Speichern erneut. |

![Ein geänderter Wert, SPEICHERN angeboten](img/de/setup-dirty.png)

Ein Druck fordert das Speichern zunächst an. Das Schreiben der
Einstellungen bestätigt eine Page im NVS (Non-Volatile Storage). Dabei
schaltet die Flash-Operation des ESP32-P4 den Cache ab; währenddessen kann
keiner der beiden Kerne Code aus dem Flash ausführen. Geschrieben wird im ersten Frame, in dem der
Prüfstand SAFE ist und kein Schalten auf ARMED wartet, der Ausgang des Netzteils und PROG 5V aus sind und kein ON eingereiht ist und keine Zeichnung der Platine geholt
oder abgelegt wird. Auf
dem Einstellungs-Bildschirm ist das der nächste Frame, und die Beschriftung
steht auf `GESPEICHERT`. In ARMED steht die
Anforderung als `BEI STILLSTAND`, bis der Prüfstand auf SAFE schaltet.

Bei einem abgelehnten Schreibzugriff bleibt `NICHT GESPEICHERT` in der
Gefahrenfarbe auf einer neutralen Taste stehen, bis das Speichern gelingt oder eine weitere Änderung
vorgenommen wird. Eine Ablehnung nimmt bereits geschriebene Werte nicht zurück. Die
Schlüssel werden einzeln gesetzt; scheitert ein späterer, bleiben die
vorherigen gespeichert. Das Medium kann daher neue und alte Werte enthalten.
Welche davon gespeichert sind, kann der Bildschirm nicht bestimmen. Ein
Panel, dessen NVS gar nicht hochkam, lehnt jedes Schreiben der Sitzung ab,
schreibt nichts und sagt das zusätzlich einmal auf dem Splash als
`Speicher (NVS) nicht verfügbar`.

Ungespeicherte Werte gelten bis zum Ausschalten oder Neustart des Panels.
Das Verlassen des Bildschirms speichert sie nicht.

Stellst du einen Wert auf seinen gespeicherten Stand zurück, zählt er
nicht als Änderung. Die Beschriftung kehrt zu `GESPEICHERT` zurück, und ein
noch nicht ausgeführter Speicherauftrag entfällt. Eine Kommazahl, die weg- und
zurückgestellt ist, kann ihr gespeichertes Wort um eine Rundung verfehlen
und gilt als zurück, solange sie weniger als einen halben Schritt davon
entfernt ist. Die gespeicherten Werte
sind eine Kopie, die das Panel hält: die beim Start geladenen, die Vorgaben,
wo der Store keine hatte, oder die, die das letzte gelungene Speichern
geschrieben hat. Nach einem abgelehnten Speichern bleibt diese Kopie unverändert.
Ob sie weiterhin mit dem Inhalt des Mediums übereinstimmt, ist jedoch unbekannt. Die Beschriftung bleibt deshalb
bei `NICHT GESPEICHERT` oder `SPEICHERN`, bis ein Speichern gelingt, auch wenn
jeder Wert zurückgestellt ist.

### Mit ungespeicherten Werten verlassen

Das Home-Feld auf den Kacheln ist der einzige Weg von SETUP zum Menü.
Steht die Beschriftung auf `SPEICHERN` oder `NICHT GESPEICHERT`, öffnet es
zunächst eine Warnung über dem Inhalt: eine Karte von
1004 x 424px mit einem 3px breiten Rand in der Warnfarbe, über der Leiste.
Ihr Titel steht in der Schrift 20 x 36px, die zwei Zeilen dazu, was
ungespeichert heißt, und die Hinweise in der Schrift 12 x 24px.

![Ein ungespeicherter Wert, am Home-Feld](img/de/setup-leave.png)

Die Warnung nennt jeden von der gespeicherten Kopie abweichenden Wert oder
Text. Jede Änderung belegt eine 24px hohe Zeile in der Schrift 10 x 20px:
`Name: gespeichert -> jetzt`.
Ein Wert steht so da, wie die Liste ihn schreibt, mit Einheit; ein Text, der
Name des Prüflings (DUT, device under test), so, wie er ist. Auch Einstellungen anderer Bildschirme, etwa SERVO, ESC STICK oder
MOTOR & ESC, stehen in der Liste. Sie gehören zum selben Satz und werden
zusammen gespeichert. Eine Änderung unter MOTOR & ESC, OPTIONEN fordert dieses Speichern
selbst an. Die
Zeilen folgen der Reihenfolge des Schemas, die Texte nach den Werten. Bei
mehr als 10 Änderungen zeigen sich 9 Zeilen, und die zehnte lautet bei 12
`und 3 weitere`.

![Zwölf ungespeicherte Werte](img/de/setup-leave-many.png)

Die drei Spalten der Leiste bieten folgende Aktionen:

| Taste | Was sie tut |
| --- | --- |
| BLEIBEN | Schließt die Warnung. Die Kacheln zeigen sich wieder; eine Liste behält ihre Kategorie und ihre Scroll-Position. |
| VERWERFEN | Stellt jeden geänderten Wert auf dem Weg eines Schritts von Hand auf den gespeicherten zurück und öffnet dann das Menü. |
| SPEICHERN | Fordert das Schreiben an wie die Speichertaste und öffnet dann das Menü. Das Schreiben folgt derselben Regel: der erste ruhige Frame. |

VERWERFEN setzt jeden Wert mit demselben Aufruf wie eine Taste, in der
Reihenfolge des Schemas. Der IOmcu erfährt so jeden Pin und Port, der
sich bewegt, und Sprache, Theme, Helligkeit und Kontrast aus PANEL
gelten ab dem nächsten Frame. Eine zurückgestellte Verdrahtung des PD mini
schaltet den Netzteilausgang ab und meldet denselben Alarm wie eine Änderung
von Hand. PWM-Ziel und Port-PWM werden nicht zurückgestellt, solange die
Servoprogrammierung den Servo-Port belegt. Wie bei einer gesperrten Taste
bleiben diese Werte unverändert und ungespeichert. Nach einem abgelehnten Speicherauftrag fordert VERWERFEN zusätzlich das
Schreiben der zurückgestellten Werte an. Das Medium kann bereits einen
Teil des fehlgeschlagenen Auftrags enthalten, den ein Neustart sonst laden würde.

Bei ARMED ist VERWERFEN inaktiv gezeichnet, und die Zeile
`VERWERFEN wartet, bis der Prüfstand SAFE ist.` sagt warum. Mehrere Werte auf einmal
zurückzustellen, Pins darunter, ist auf einem laufenden Prüfstand eine
Änderung, die der Bediener in diesem Moment nicht vorgenommen hat. BLEIBEN
und SPEICHERN wirken bei ARMED; ein Speichern wartet als `BEI STILLSTAND` auf
SAFE. Nach einem abgelehnten Speichern steht die Zeile
`Speichern fehlgeschlagen. Tippe erneut auf SPEICHERN.` in der
Gefahrenfarbe.

Die Warnung betrifft nur das Verlassen über das Home-Feld:

- Nichts ungespeichert oder ein Speichern angefordert (`BEI STILLSTAND`):
  keine Warnung, das Menü öffnet.
- OUTPUTS, WI-FI und UPDATES öffnen von einer Kachel
  und kehren zu SETUP zurück: keine Warnung auf dem Hin- oder Rückweg.
- Das Home-Feld über der Warnung ist BLEIBEN.
- STOP stoppt den Prüfstand und lässt die Warnung, wie sie ist.
- Ein Bildschirm, den das Panel selbst öffnet, etwa der Bus-Fehler-Bildschirm
  nach einem Verbindungsverlust, schließt die Warnung sofort. Die Werte
  gelten weiter und bleiben ungespeichert.

## Bildschirme, die das Panel selbst öffnet

Ein Wechsel des Bildschirms verwirft jedes laufende Drücken. Ein Bildschirm,
den das Panel ohne Tippen oder Halten öffnet, wartet deshalb, bis kein Finger
auf dem Panel liegt. Eine Frage oder ein Angebot über dem Menü wartet auch,
bis ein gesetzter STOP gelöst ist. Der Wechsel kommt im ersten Frame, der
ihn zulässt, und gar nicht, wenn sein Grund entfallen ist.

- Das Warten hat ein Ende. Ein Kontakt, der seit 10s auf dem Panel liegt, etwa
  Wasser oder ein hängender Touchpunkt, hält nichts mehr auf. Solange STOP
  gedrückt oder gesetzt ist, hält jeder Kontakt den Wechsel weiter auf.
- UPDATES, die Erinnerung, BACKUP und die Frage nach dem rbmod-Carrier nehmen
  in den ersten 700ms nichts an, wenn sie von selbst öffnen: Ihre Tasten sind
  grau, und ein Tippen, das dem Menü galt, drückt nichts. STOP und das
  Home-Feld wirken sofort.
- Ein Druck auf STOP gehört dem Band. Zwischen zwei Bildschirmen mit Band geht
  das 2s Halten, das STOP löst, über den Wechsel weiter. Auf einem Bildschirm
  ohne Band endet es, und STOP bleibt gesetzt.

| Bildschirm | Wartet auf den Finger | Wartet auf das Lösen von STOP |
| --- | --- | --- |
| UPDATES, für ein [IOmcu-Angebot](#iomcu-update) oder einen [Update-Lauf](#nach-einem-neustart) | ja | ja |
| Die [Erinnerung](#die-erinnerung) an ein Release | ja | ja |
| BACKUP, für das [Angebot zur Wiederherstellung](#sd-card-die-sicherung-der-einstellungen) | ja | ja |
| Die [Frage nach dem rbmod-Carrier](Carrier-de.md#die-frage) | ja, 1s ohne Berührung | ja |
| Das Menü, wenn die Erinnerung oder diese Frage zurücktritt | ja; der Finger beantwortet solange nichts | nein |
| Der Fortschritt des IOmcu-Updates, bei einem Wechsel des Images auf [IOMCU](#iomcu) | auf den Finger, der ihn durch Halten gestartet hat, höchstens 1s; auf keinen anderen | nein |
| IOMCU, wenn das Logic-Analyser-Image unter einem Bildschirm startet, den es nicht bedient | ja | nein |
| UPDATES, am Ende des IOmcu-Updates | nein: Der Fortschritt hat kein STOP, UPDATES hat es | nein |
| Das Menü oder der Bus-Fehler-Bildschirm, nach dem Splash | nein: Der Splash hat kein STOP | nein |
| Der [Bus-Fehler-Bildschirm](#der-bus-fehler-bildschirm), nach 4000ms ohne Verbindung | nein: Der Prüfstand ist nicht steuerbar, und die Ausgänge werden zugleich abgeschaltet | nein |
| Der Hub von SERVO, wenn eine KST- oder HITEC-Sitzung endet | nein: Die Seite hat ihre Sitzung verloren | nein; das Halten auf STOP geht weiter |

Der Bus-Fehler-Bildschirm hat kein Band: Er beendet das Halten zum Lösen, und
der Finger, der STOP hielt, drückt dort nichts. Halte STOP noch einmal 2s,
sobald ein Bildschirm mit Band zurück ist.

## Der Bus-Fehler-Bildschirm

Bei jedem Start führt das Panel während des Splash 1200ms lang den
CAN-Echo-Selbsttest aus (Controller Area Network). Kommen nicht alle
Testframes unverändert zurück, erscheint dieser Bildschirm anstelle des Menüs.

![Frames kommen verändert an](img/de/busfault.png)

Auf anderen Bildschirmen lässt sich ein Busfehler nicht von einem fehlenden
IOmcu unterscheiden: In beiden Fällen fehlen Messwerte. Hier nennt die
Überschrift das Testergebnis, die Liste die Prüfungen in ihrer Reihenfolge
und die rechte Spalte die Zähler beider Enden.

Der Bildschirm füllt das Panel. Ein roter Balken von 64px trägt den Titel,
das Urteil steht darunter, beide in der Schrift 20 x 36px. Die linke
Spalte, 712px, trägt die Bedeutung in höchstens zwei Zeilen und die Liste
der Prüfungen in der Schrift 12 x 24px: 32px je Prüfung und 28px mehr
für jede Zeile, auf die eine Prüfung umbricht. Ab y 432 folgen die drei
Hinweise. Die rechte Spalte, 240px ab x 760, trägt die Zähler in der
Schrift 10 x 20px. `2s HALTEN ZUM BESTÄTIGEN` läuft 976 x 56px über den
Fuß, 16px über dem Rand des Panels.

Halte die Bestätigungstaste zwei Sekunden lang, um den Bildschirm zu
verlassen. Sie blendet dabei nach Grün. Die Bestätigung
behebt den Fehler nicht: Der Prüfstand läuft in Simulation, kein Ausgang
wird angesteuert, und beim nächsten Start läuft der Test erneut. Band und
STOP fehlen, weil der Prüfstand hinter diesem Bildschirm nicht ARMED sein kann.
Antwortet die Verbindung wieder, ist die Haltetaste stattdessen NEUVERBINDEN
([Eine Verbindung, die wieder antwortet](#eine-verbindung-die-wieder-antwortet)).

### Kein IOmcu hat geantwortet

Ein stiller Bus, auf dem kein IOmcu eine der beiden Statusanfragen
beantwortet hat, die vor dem Echo-Lauf oder die danach,
ist ein Panel allein: vor dem IOmcu eingeschaltet, oder der IOmcu ist noch
nicht verdrahtet. Der Bildschirm sagt das, statt einen Fehler zu nennen,
und ein Tippen verlässt ihn.

![Kein IOmcu hat geantwortet](img/de/busfault-silent.png)

- Der Balken ist bernsteinfarben und zeigt `KEIN IOMCU`.
- Die Überschrift lautet `Kein IOmcu hat geantwortet.`, die Bedeutung
  `Das Panel läuft in seiner Simulation. Kein Ausgang wird angesteuert.`
- Die Prüfungen des stillen Busses stehen unter `IST EIN IOMCU
  ANGESCHLOSSEN, PRÜFE IN DIESER REIHENFOLGE`.
- `TIPPEN ZUM FORTFAHREN` nimmt ein Tippen: Das Loslassen über der Taste
  führt ins Menü in der Simulation. Loslassen neben der Taste tut nichts.
- Der Startbildschirm markiert die CAN-Zeile mit `Kein IOmcu hat
  geantwortet.` als Warnung.
- NEUVERBINDEN, sobald die Verbindung 1000ms lang antwortet, ist wie bei
  jedem anderen Befund das Halten für 2s.

Frames, die verändert zurückkamen oder verloren gingen, und ein stiller
Echo-Lauf eines IOmcu, der eine Statusanfrage davor oder danach
beantwortet hat, behalten das
Halten für 2s: Sie weisen auf die Verdrahtung oder die Firmware.

### Ein Link, der abreißt

Derselbe Bildschirm erscheint, wenn eine zuvor bestehende Verbindung seit
4s ausgefallen ist. Die Überschrift nennt dann den aktuellen Zustand des
CAN-Controllers im Panel.

![Das Panel ist vom Bus](img/de/busfault-lost.png)
![Der Controller ist am Bus, und nichts antwortet](img/de/busfault-lost-running.png)

| Überschrift | Bedeutung |
| --- | --- |
| `Panel vom Bus getrennt.` | Übertragungsfehler haben den Controller in Bus-off versetzt; er sendet deshalb nicht |
| `Panel verbindet sich neu.` | die Bus-off-Erholung läuft; Abfrage- und Neustartfolge erlauben eine Rückkehr nach etwa 3s, sofern der Bus die Erholung zulässt |
| `CAN-Controller des Panels ist gestoppt.` | untätig und nicht neu gestartet: ein Fehler in der Firmware |
| `Verbindung antwortet nicht mehr.` | der Controller ist am Bus und niemand antwortet |
| `Controller-Zustand nicht auslesbar.` | der Treiber läuft nicht; es kann nichts gesendet werden |

Die Wartezeit von vier Sekunden verhindert, dass ein kurzer Ausfall für
einen einzelnen Poll sofort den gesamten Bildschirm ersetzt.

**Niemals bei einem Prüfstand in ARMED.** Der Bildschirm hat kein STOP, und einem
Prüfstand, an dem sich etwas dreht, darf keine Diagnose die Stopptaste
verdecken. In ARMED sagt das Alarmband, dass der Link weg ist, und der
Bildschirm wartet auf das Schalten auf SAFE.

Dieselben Zahlen gehen in `BENCH/RCBENCH.LOG` auf der SD-Karte, eine Zeile je
Report, solange die Verbindung unterbrochen ist, unabhängig von Auto-Aufzeichnungen unter
[Setup](#setup) > SD CARD. Die Datei hält höchstens 1MiB (1.048.576 Bytes):
Vor einer Zeile, die diese Grenze überschreiten würde, wird die Datei in
`BENCH/RCBENCH.OLD` umbenannt und eine vorhandene alte Datei ersetzt.
Danach beginnt eine neue `BENCH/RCBENCH.LOG`. Die Karte
hält höchstens 2MiB Fehlerprotokoll; bei 208 Bytes je Zeile alle 5s ist eine
Datei etwa 7 Stunden Link-Verlust. Während des Umbenennens heißt die alte
`RCBENCH.OLD` `BENCH/RCBENCH.TMP`, und ein gescheitertes Umbenennen gibt ihr
den Namen zurück. Eine `RCBENCH.TMP`, die bei einer Zeile noch auf der Karte
liegt, von einem Stromausfall oder einem Löschen, das die Karte abgelehnt hat,
wird zuerst gelöscht oder in `RCBENCH.OLD` umbenannt, wenn keine dort liegt.
Scheitert ein Umbenennen oder dieses Löschen oder lässt sich eine Größe nicht
lesen, wird die Zeile nicht geschrieben. Firmware 0.21.0 und älter schrieb `RCBENCH.LOG` ins
Stammverzeichnis; diese Datei bleibt und wird nicht erneut beschrieben:

    t=182s link=down for 47s  bus=OFF tx_err=248 rx_err=0 bus_err=1976 rejoins=44/44  polls=5323 replies=5279 timeouts=44 retried=0

Felder und Reihenfolge bleiben in jeder Zeile gleich. `rejoins` nennt die
Wiederverbindungen während dieses Ausfalls und die Gesamtzahl seit dem Start.
Lässt sich der Controller nicht auslesen, steht in seinen Spalten `?`.
So bleibt auch für fehlgeschlagene Abfragen ein Eintrag mit Zeitstempel erhalten.

Das Fehlerprotokoll auf der Karte erfasst auch Ausfälle, bei denen keine
Konsole angeschlossen ist. Die Konsole ist UART0 (Universal Asynchronous
Receiver-Transmitter 0) mit USB-Serial-JTAG (die eingebaute USB-Serial- und
Debug-Bridge des ESP32-P4) als zweiter Konsole, und welche der beiden
USB-C-Buchsen der Platine welche erreicht, ist nicht verfolgt. Das CAN des
Links ist das TWAI (Two-Wire Automotive Interface) des ESP32-P4 an GPIO21
(Empfang) und GPIO22 (Senden), zu einem Transceiver TJA1051T/3; keiner der
beiden Pins führt etwas anderes.

[Den Link in Betrieb nehmen](Link-de.md) erklärt die Testergebnisse und
ihre Bedeutung.

#### Ein Start im Fehlerprotokoll

Jeder Start des Panels schreibt eine Zeile mit seinem Reset-Grund, sobald die
erste Karte eingebunden ist:

    t=3s panel start: reset=PANIC firmware=0.25.0

`t` ist die Zeit vom Start bis zur Zeile, `firmware` die laufende
Version. Die Gründe sind POWER_ON, RESET_PIN, SOFTWARE (ein Neustart, den die
Firmware selbst auslöst, etwa nach einem Update), PANIC, INT_WATCHDOG,
TASK_WATCHDOG, WATCHDOG, CPU_LOCKUP, BROWNOUT, POWER_GLITCH, DEEP_SLEEP, USB,
JTAG, EFUSE und UNKNOWN. Auf UNKNOWN folgt der Grund des Boot-ROM,
`reset=UNKNOWN rom=0x1F`. Fällt der ESP32-C6 aus und startet das Panel
seinetwegen neu, bevor die Zeile auf einer Karte steht, behält sie den Grund
des Starts davor: `reset=PANIC then=RADIO_RESTART`. Die Zeile enthält nur den Grund, keinen Stack und
keinen Speicherauszug. Ohne Karte steht der Grund nur auf der Konsole; eine
später im selben Betrieb eingesetzte Karte bekommt die Zeile dann. Lehnt eine
Karte die Zeile ab, wird sie 3-mal versucht.

### Eine Verbindung, die wieder antwortet

Der Bildschirm folgt der Verbindung, solange er sichtbar ist. Seine rechte
Spalte bewegt sich mit: `getrennt` zählt die Sekunden seit der letzten
Antwort, `Anfragen` und `unbeantwortet` zählen die Anfragen, und die Zeilen
unter CONTROLLER zeigen Zustand und Fehlerzähler des Controllers. Ändert sich
eine Zahl, wird nur die Spalte neu gezeichnet.

Hat der IOmcu 1000ms lang jede Abfrage beantwortet (`BUSFAULT_BACK_MS`, das
LINK des Bands), bietet der Bildschirm NEUVERBINDEN an:

- Der Balken wird grün und zeigt `VERBINDUNG WIEDER DA`.
- Die Überschrift lautet `Die Verbindung antwortet wieder.`
- `verbunden` zählt anstelle von `getrennt` die Sekunden seit der ersten
  Antwort.
- Die Haltetaste am Fuß zeigt `2s HALTEN ZUM NEUVERBINDEN`. Sie öffnet das
  Menü am echten Prüfstand, SAFE.

![Die Verbindung antwortet wieder](img/de/busfault-back.png)

- Solange die Verbindung schweigt, gibt es kein NEUVERBINDEN. Die
  Haltetaste ist `2s HALTEN ZUM BESTÄTIGEN` und führt ins Menü in der
  Simulation.
- Eine einzige unbeantwortete Abfrage nimmt NEUVERBINDEN sofort zurück und
  bringt die Bestätigung zurück. Die nächsten 1000ms Antworten bieten es
  wieder an.
- Kommt oder geht NEUVERBINDEN, bricht ein laufendes Halten ab. Hebe den
  Finger und halte erneut.
- Die Seite des Starttests bietet NEUVERBINDEN unter derselben Bedingung an.
  Ihre rechte Spalte behält die Zähler des Tests.
- NEUVERBINDEN löscht nichts. Ein gesetzter STOP bleibt, ebenso der
  FEHLER-Chip. FEHLER 01 (`LINK_SILENT`: Der IOmcu hat 200ms keine Daten
  empfangen und selbst auf SAFE geschaltet) erlischt beim nächsten ARM,
  bei FAILSAFE LÖSEN, dem ersten der Schritte von ARM auf SERVO, beim
  2s-Halten von EIN einer Versorgung oder beim Lösen von STOP. Nach
  NEUVERBINDEN zeigt das Band SAFE, LINK und BENCH, dazu STOP oder FEHLER 01,
  wo eines davon besteht.
- Eine Bestätigung bei schweigender Verbindung beendet den Bildschirm für
  diesen Ausfall. Er öffnet erst wieder, wenn die Verbindung geantwortet hat
  und danach erneut 4s ausgefallen ist.

## IOMCU

Die SETUP-Kachel IOMCU wechselt den IOmcu zwischen seinem normalen Image
und seinem Logic-Analyser-Image und startet, stoppt und speichert unter
dem Logic-Analyser-Image einen Capture
([Das Panel](LogicAnalyser-de.md#das-panel)). Die linke Spalte, 560px
breit, enthält die Überschrift, das Image, mit dem der IOmcu läuft, was
der Logic Analyser tut, und unter dem Logic-Analyser-Image Zustand, Zahl,
Trigger und Ende des Captures und die Zeile des Speicherns. Die rechte
Spalte, 408px breit ab x 600, enthält die Bedienelemente.

![IOMCU mit dem normalen Image](img/de/iomcu.png)

Mit dem normalen Image enthält die rechte Spalte ein Bedienelement,
`2s HALTEN: LOGIC ANALYSER INSTALLIEREN`. Darunter nennt eine Ablehnung
ihren Grund in 2 Zeilen der Schrift 10 x 20px: ein laufendes Update, der
Prüfstand ARMED, ein ARM unterwegs (`Ein ARM ist unterwegs. Erst DISARM, dann wieder halten.`)
oder kein Logic-Analyser-Image für das Board. Der Hold
startet das IOmcu-Update mit dem Logic-Analyser-Image des Boards, das der
IOmcu meldet. Ein IOmcu mit dem Logic-Analyser-Image wird gegen dieses
Image geprüft: Es erscheint kein Update-Angebot zum normalen Image.

Bei einem IOmcu mit dem generischen Image enthält die linke Spalte auch
RBMOD-CARRIER: die Antwort auf `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?` und
ERNEUT FRAGEN, 408 x 56px, das die Frage über IOMCU öffnet
([Carrier: Die Frage](Carrier-de.md#die-frage)). ERNEUT FRAGEN ist grau,
solange der Prüfstand nicht SAFE und untätig ist, ein STOP gesetzt ist oder
ein Alarm ansteht, mit dem Grund darunter, und solange das Panel die Teile
des Carriers von selbst erkennt.

![IOMCU mit gespeichertem NEIN](img/de/iomcu-carrier.png)

![IOMCU mit dem Logic-Analyser-Image, ein Capture gespeichert](img/de/iomcu-la.png)

Mit dem Logic-Analyser-Image enthält die rechte Spalte von oben nach
unten: den Pin mit `-` und `+`, die Tabs EDGE und RAW 1MHz, ARM und STOP
nebeneinander, AUF KARTE SPEICHERN und unten
`2s HALTEN: ZURÜCK ZUM NORMALEN IMAGE`.

- ARM ist ein Tippen. STOP wirkt beim Drücken, wie jeder Stopp.
- AUF KARTE SPEICHERN ist abgelehnt, solange ein Speichern läuft.
- Solange das Logic-Analyser-Image antwortet, bleiben MOTOR & ESC, SERVO
  und seine Funktionsseiten, OUTPUTS, SUPPLY, RECEIVER und
  BALANCE zu: Ein Tippen auf ihre Kachel zeigt
  `IOmcu läuft mit dem Logic-Analyser-Image. IOMCU unter SETUP schaltet zurück.`
  im Alarmband. Eine davon, die offen ist, wenn das Image
  startet, wechselt zu IOMCU, sobald kein Finger auf dem Panel liegt. Der Modus-Chip im Band zeigt `LA`.
- Das Home-Tag führt zurück zu den Kacheln.

## IOmcu-Update

Enthält der Panel-Build ein IOmcu-Image, bietet er es an, sobald der
verbundene IOmcu einen anderen Build verwendet. Die Prüfung läuft bei jedem
Verbindungsaufbau und vergleicht SHA-256-Digests (Secure Hash Algorithm),
keine Versionsnummern. Ein anderer Build ist ein Angebot: Es öffnet
[Updates](#updates) mit Schritt 2 (IOMCU) als aktuellem Schritt, einmal je
Angebot, auf dem Menü, solange der Prüfstand SAFE ist, der Ausgang der Versorgung und PROG 5V aus, der Funk des Panels ganz aus und keine Installation eines
Panel-Images im Gang. Das Band sagt im selben Frame
`IOmcu nutzt einen anderen Build. Aktualisiere ihn auf UPDATES.`.

![UPDATES, von einem Angebot geöffnet](img/de/updates-offer.png)

Die Karte von Schritt 2 nennt die laufende IOmcu-Version und die im Panel
enthaltene Version ([Die Schritte](#die-schritte)), Release Candidate
eingeschlossen: `0.24.1-rc3` und `0.24.1-rc4` sind verschiedene Builds,
weil der IOmcu ab Protokoll 4.50 seinen rc in IDENTITY-Register 9 meldet.
Ein IOmcu vor 4.50 meldet keinen rc und zeigt `0.24.1-rc?`; ihm wird das
Image des Panels angeboten.
`2s HALTEN ZUM IOMCU-UPDATE` startet das Update: 2s Halten, die Taste
blendet dabei nach Grün. Ein älteres Image wird ebenfalls angeboten. Die
Karte sagt dann `Die Firmware auf diesem Panel ist älter.` in der
Warnfarbe, und das Halten ist dasselbe. Das Wort `älter` folgt der
Reihenfolge rc1 < rc2 < endgültiges Release derselben Nummer.

Solange etwas das Öffnen zurückhält, nennt der Alarm es anstelle von
`Aktualisiere ihn auf UPDATES.`. Er erscheint einmal je Angebot auf der
ersten Seite mit Band und erneut, wenn das Öffnen auf etwas anderes
wartet:

| Das Öffnen wartet auf | Alarm |
| --- | --- |
| SAFE, Netzteilausgang und PROG 5V aus | `IOmcu nutzt einen anderen Build. UPDATES öffnet bei SAFE, alle Versorgungen aus.` |
| das WLAN des Panels aus | `IOmcu nutzt einen anderen Build. UPDATES öffnet, sobald das WLAN des Panels aus ist.` |
| das Ende der Panel-Installation | `IOmcu nutzt einen anderen Build. UPDATES öffnet nach der Panel-Installation.` |

Die Frage `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?`
([Carrier: Die Frage](Carrier-de.md#die-frage)) kommt vor dem Angebot des
generischen Images: Bis sie beantwortet oder geschlossen ist, sagt dieses
Angebot nichts und öffnet UPDATES nicht. Sie ist ein Kasten von 860 x 388px
unter dem Band, mit JA und NEIN, je 398 x 72px, und X, 56 x 56px.

Dem generischen Image auf dem rbmod-Carrier wird statt des eigenen das
Image des Carriers angeboten, `rcbench-iomcu-rbmod`
([Carrier: Das generische Image auf dem Carrier](Carrier-de.md#das-generische-image-auf-dem-carrier)).
Das Angebot öffnet UPDATES unter denselben Bedingungen, und seine
Bandzeile ist
`Generisches IOmcu-Image auf dem rbmod-Carrier. Installiere rcbench-iomcu-rbmod auf UPDATES.`,
worauf das Öffnen auch wartet. Die Karte von Schritt 2 ergänzt
`Generisches Image auf dem rbmod-Carrier. 2s Halten installiert rcbench-iomcu-rbmod.`
in der Warnfarbe, auch bei gleicher Version auf beiden Seiten. Das Halten
und seine Sperren sind die des Updates. Ein Halten, das auf dem Angebot
des generischen Images endet, kurz bevor das rbmod-Angebot es ersetzt,
startet nichts: Das rbmod-Image installiert nur ein Halten, das auf seinem
eigenen Angebot beginnt und endet. Ein Wechsel des Angebots beendet jedes
laufende IOmcu-Halten ohne Wirkung, in Schritt 2 und auf EINZELNE UPDATES. Eine Ablehnung gilt bis zum Neustart des Panels, wie
bei jedem Angebot.

![Das rbmod-Image im Angebot](img/de/updates-rbmod.png)

Wartet nach einem Neustart ein Update-Lauf darauf, UPDATES zu öffnen
([Nach einem Neustart](#nach-einem-neustart)), trägt das Band die Zeile
des Laufs, und das Angebot sagt nichts: eine Zeile je Frame. Das Öffnen
durch den Lauf und das durch das Angebot sind ein Öffnen: UPDATES öffnet
einmal, wenn beide fällig sind, und ein Angebot, das kommt, während
UPDATES zu sehen ist, öffnet später nichts.

Zwei Handlungen lehnen das Angebot ab:

- SCHRITT ÜBERSPRINGEN in Schritt 2;
- das Home-Feld, das UPDATES verlässt. Über der OPTIONEN-Liste, EINZELNE
  UPDATES oder der Geräteseite schließt das Home-Feld zuerst diese und
  lehnt nichts ab.

Eine Ablehnung gilt für das Angebot, das UPDATES gezeigt hat. Bis zum
nächsten Neustart bietet das Panel diese IOmcu-Version nicht erneut an.
EINZELNE UPDATES startet das Update auch nach einer Ablehnung
([Der IOmcu](#der-iomcu)). Ein START bei noch aktivem WLAN oder laufender
Panel-Installation wird verworfen; das Angebot kommt erneut, und Schritt 2
nimmt es an, sobald beide Hindernisse entfallen.

Öffnet das Panel eine andere Seite über UPDATES, zählt das nicht als
Ablehnung. Das gilt für den Busfehler-Bildschirm nach 4000ms ohne
Verbindung und für den Download von PANEL UPDATE. Das Angebot bleibt
unbeantwortet; die Prüfung beim nächsten Verbindungsaufbau bietet es
erneut an. Ein neues Angebot öffnet UPDATES unter denselben Bedingungen
wie das erste, holt einen übersprungenen Schritt 2 zurück und beendet ein
laufendes Halten in Schritt 2, da sich seine Versionen geändert haben
können. Ein durch den Bildschirmwechsel abgebrochenes Halten löst kein
Update aus. STOP lehnt nichts ab.

Nach dem vollständigen Halten beginnt das Update. Die normale
Verbindung zum IOmcu wird unterbrochen, die Ausgänge sind aus, und der
IOmcu und das Panel lehnen ARM bis zum Ende des Updates ab. Die Fortschrittsanzeige füllt
den Bildschirm. Er hat kein Band und kein STOP, wie der Bus-Fehler-Bildschirm:
hinter ihm kann der Prüfstand nicht auf ARMED schalten. Bis zum Ende des
Updates lehnt das Panel auf jedem Bildschirm ARM (`ARMED gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.`), AUSGANG EIN des Netzteils, PROG 5V EIN und den Start
einer Programmierung ab, zum Beispiel mit `Netzteil bleibt aus: Das IOmcu-Update läuft. Warte, bis es fertig ist.` Das WLAN startet nicht: WI-FI meldet
`WLAN bleibt aus, das Update von IOmcu oder C6-Funk läuft: Warte auf sein Ende.`

![Der Fortschritt](img/de/coproc-update-progress.png)

Der Fortschritt hat einen Titelbalken von 64px, den Schritt in der Schrift
20 x 36px, darunter die Versionen, einen Balken von 36px Höhe und 976px
Breite ab y 180, die Blockzahl und drei Hinweise in der Schrift 12 x 24px,
28px auseinander.

| Schritt | Gezeigt, während |
| --- | --- |
| `Firmware wird vorbereitet.` | das Panel das Image hasht, 8KiB je Schritt |
| `Firmware wird gesendet.` | die Blöcke hinausgehen, je 64 Byte; der Balken und `Block 2709 von 5418, 50%` zählen sie |
| `IOmcu prüft die Firmware.` | der IOmcu den geschriebenen Slot hasht |
| `IOmcu startet die neue Firmware.` | er in den neuen Slot neu startet, auf Probe |
| `Neue Firmware wird dauerhaft übernommen.` | das Panel die Identität des neuen Images liest und BUY schreibt |

Der Bildschirm kehrt zu UPDATES zurück, wenn das Update endet. Das
Alarmband sagt dann, wie es endete, und die Karte von Schritt 2 behält die
Zeile eines Fehlschlags bis zum nächsten Versuch oder zum nächsten Start:

| Alarm | Bedeutung |
| --- | --- |
| `IOmcu auf 0.24.1 aktualisiert.` | grün: das neue Image läuft und bleibt |
| `IOmcu-Update abgebrochen: keine Antwort. Vorherige Firmware läuft.` | 4s lang hat nichts geantwortet |
| `IOmcu-Update abgebrochen: abgelehnt, Fehler 6. Vorherige Firmware läuft.` | der IOmcu hat einen Schritt abgelehnt; die Fehlernummern stehen in [Link](Link-de.md#die-pages) |
| `IOmcu-Update abgebrochen: kam beschädigt an, versuche es neu. Vorherige Firmware läuft.` | der SHA-256 des Slots ist nicht der des Images |
| `IOmcu-Update abgebrochen: Flash-Speicher blieb belegt. Vorherige Firmware läuft.` | die Sperre des Speichers blieb 10s zu |
| `IOmcu-Update abgebrochen: IOmcu 3-mal neu gestartet. Vorherige Firmware läuft.` | drei Anläufe ab Block 0 |
| `IOmcu-Update abgebrochen: startete nicht, versuche es neu. Vorherige Firmware läuft.` | keine Identität vom neuen Image innerhalb 12s; das Boot-ROM kehrt zum alten zurück |
| `IOmcu kann nicht über CAN aktualisiert werden. Installiere die Firmware einmal über USB.` | ein IOmcu ohne die Update-Pages oder ohne die Partitionstabelle ([Erster Lauf](FirstRun-de.md#die-partitionstabelle-des-iomcu)) |
| `Neue IOmcu-Firmware dauerhaft übernommen.` | ein beim Link-up gefundenes Image auf Probe wurde behalten |

Nach einem Ausschalten während des Updates startet der IOmcu sein altes
Image. Beim nächsten Verbindungsaufbau wird das Update erneut angeboten.
Geschrieben wird ausschließlich der inaktive Slot.
[Link](Link-de.md#firmware-update-über-den-link) beschreibt Übertragung,
Flash-Aufteilung und Grenzen. Die Dauer der Übertragung ist nicht
gemessen.

## Updates

UPDATES sucht auf GitHub nach dem neuesten Release der Panel-Firmware
und bietet dessen Installation an. Öffne den Bildschirm über die Kachel
UPDATES auf SETUP; das Home-Feld führt dorthin zurück. Die Erinnerung beim
Start führt dieselbe Suche einmal je Panel-Start aus. 0.22 ist das letzte Release für das ESP32-S3-Panel;
dem ESP32-P4-Panel wird jedes neuere Release angeboten
([Die Release-Linie](#die-release-linie)).

![UPDATES: die letzte Karte](img/de/updates.png)

UPDATES führt durch sechs Schritte in fester Reihe: PANEL, IOMCU, C6-FUNK,
DIAL, LEISTUNGSMODUL und AUSWUCHTMODUL. Das Panel-Image bringt die
IOmcu-Images mit; die Images des C6-Funks und der Funkgeräte sind Dateien
des Release, das das Panel ausführt, und das Halten ihres Schritts holt
sie ([Geräte-Images](#geräte-images)). Ein neueres Panel-Release bringt
neuere Images für jeden späteren Schritt, darum kommt PANEL zuerst. Der C6-Funk kommt vor den
Funkgeräten: Ihre Übertragung läuft über seinen Bluetooth-LE-Controller
(Low Energy), und sein Update startet das Panel neu. Nur der aktuelle
Schritt hat ein Bedienelement ([Die Schritte](#die-schritte)).

NACH UPDATES SUCHEN ist 460 x 56px bei y 16 im Körper, links. Darunter die
sechs Schrittzeilen, 460 x 48px ab y 88 im Körper, 56px auseinander: ein
Nummernfeld 48 x 48px, der Name des Schritts, die Version, die sein Ziel
ausführt, und sein Etikett rechtsbündig, in der Schrift 10 x 20px. Die
Zeilen nehmen keinen Druck an. Ein gebundenes Servo Modul oder Winkelmodul
fügt unter den sechs eine Zeile hinzu
([Das Servo Modul und das Winkelmodul](#das-servo-modul-und-das-winkelmodul)). Die Karte rechts, 532px breit von y 16 bis
436 im Körper, zeigt den aktuellen Schritt; ihr Text läuft in Zeilen von
41 Zeichen der Schrift 12 x 24px, 28px auseinander. Das Bedienelement des
aktuellen Schritts, 500 x 64px, steht bei y 292 im Körper, SCHRITT
ÜBERSPRINGEN, 500 x 56px, bei y 364, 16px über dem Fuß der Karte. Text, der
nicht über die Bedienelemente passt, weicht: zuerst die Zeilen dazu, was
ein Update tut, und die Hinweise auf der letzten Karte; Versionen, Gründe
und Ergebnisse bleiben. Die Fußleiste
([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste))
lautet `[UPDATES] [UPDATE ABBRECHEN] [OPTIONEN]`; der mittlere Platz
bleibt leer, außer während der Übertragung eines Geräts. Die Updates und
Neuinstallationen des IOmcu, des C6-Funks und der Funkgeräte außerhalb der
Reihe stehen auf EINZELNE UPDATES, einer Seite, die die Zeile Einzelne
Updates der OPTIONEN öffnet ([Einzelne Updates](#einzelne-updates)).

| Bedienelement | Wirkung |
| --- | --- |
| `NACH UPDATES SUCHEN` | Fragt GitHub einmal. `ABBRECHEN` auf derselben Taste, solange die Suche läuft. In der Akzentfarbe nur, solange kein Schritt aktuell ist. Grau, solange ein Update des IOmcu, des C6-Funks oder eines Funkgeräts läuft. |
| Das Bedienelement des aktuellen Schritts | 2s Halten startet das Update des Schritts ([Die Schritte](#die-schritte)). Grau, solange eine Sperre den Schritt hält; ein Druck beliebiger Länge zeigt dann den Grund im Meldeband. |
| `SCHRITT ÜBERSPRINGEN` | Ein Tippen übergeht den aktuellen Schritt bis zum Neustart des Panels; der nächste sperrende Schritt wird aktuell. |
| `ÜBERSPRUNGENE SCHRITTE ZEIGEN` | Auf der letzten Karte, solange ein Schritt übersprungen ist. Ein Tippen holt jeden übersprungenen Schritt zurück. |
| `NETZWERK SPEICHERN: WI-FI ÖFFNEN` | Auf der letzten Karte, am Platz des Bedienelements, solange kein Heimnetz gespeichert ist. Öffnet WI-FI. |
| `UPDATE ABBRECHEN` | In der Mitte der Fußleiste, während die Übertragung eines Geräts läuft. Ein Tippen beendet sie vor ihrem letzten Byte. Ab END installiert das Gerät: Die Taste ist grau, und ein Tippen zeigt `Das Gerät installiert das Update und hält jetzt nicht an: Warte auf das Ergebnis.` im Meldeband. |
| `OPTIONEN` | Öffnet die Liste mit Erinnerung beim Start, Releases und Einzelne Updates. Grau, solange eine Suche, ein Download oder das Update eines Schritts läuft oder ein Finger das Bedienelement des Schritts hält; ein Tippen zeigt dann `OPTIONEN nur ohne laufende Suche, Download oder Update.` im Meldeband. Eine Suche, die unter der offenen Liste startet, schließt sie. |

Ein Finger auf einmal: Liegt ein Finger auf einem Bedienelement, startet
ein zweiter Finger nichts. STOP im Band wird jederzeit angenommen.

![Die OPTIONEN von UPDATES](img/de/updates-settings.png)

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Erinnerung beim Start | AUS, EIN | EIN | die Suche beim Start und ihre Erinnerung |
| Releases | STABLE, TESTING | STABLE | welche Releases eine Suche liest ([Die Suche](#die-suche)); ein Wechsel blendet das Ergebnis der letzten Suche aus, und ein mit der anderen Einstellung gefundenes Release wird nicht angeboten |
| Einzelne Updates | - | - | ein Tippen schließt die Liste und öffnet EINZELNE UPDATES ([Einzelne Updates](#einzelne-updates)); ist ein Wert ungespeichert, kommt zuerst die Warnung beim Verlassen, und ihr SPEICHERN oder VERWERFEN öffnet die Seite |

Eine Änderung gilt sofort; SPEICHERN in der Leiste der Liste behält sie, wie
auf SETUP ([Werte behalten](#werte-behalten)).

Die Karte von PANEL und die letzte Karte nennen die laufende Version und
das gespeicherte Heimnetz. Suche und Download brauchen:

- ein auf WI-FI gespeichertes Heimnetz ([Heimnetz](#heimnetz)).
  Ohne eines sagt die Karte `Kein Heimnetz gespeichert: Tippe auf WI-FI auf HEIMNETZ WÄHLEN.`, die letzte Karte
  trägt die Taste `NETZWERK SPEICHERN: WI-FI ÖFFNEN` am Platz des
  Bedienelements, und NACH UPDATES SUCHEN ist grau. Die
  Taste öffnet WI-FI, dessen Home-Feld hierher zurückführt; der Funk geht dabei
  aus, wie auf jedem Weg von WI-FI weg. Eine Prüfung, die mangels
  Netz endete, sagt auf PANEL UPDATE `Speichere ein Netzwerk unter WI-FI.`;
- einen Prüfstand in SAFE, Netzteilausgang und PROG 5V ausgeschaltet und keinen
  offenen Aufzeichnungslauf.
  Sonst ist die Taste grau, und die Karte sagt
  `WLAN benötigt SAFE, Netzteilausgang aus.` und `Es darf kein Aufzeichnungslauf offen sein.`;
- kein laufendes Update des IOmcu, des C6-Funks oder eines Funkgeräts und
  keine Panel-Installation im Gang. Während der Übertragung eines Geräts
  ist die Taste grau, und die Karte sagt
  `Wartet auf das Ende des Funkgeräte-Updates.`; die Suche beim Start
  wartet ebenso, und eine laufende Suche endet, wenn ein solches Update
  startet. Die Zeile nennt das Update, das die Taste sperrt:
  `Wartet auf das Ende des IOmcu-Updates.`, solange der Schritt des IOmcu
  `UPDATE LÄUFT` zeigt, `Wartet auf das Ende des C6-Updates.` vom Start
  des C6-Updates bis zum Neustart danach, und
  `Eine andere Prüfung oder Installation läuft: Warte auf ihr Ende.`, wenn kein
  Schritt das sperrende Update zeigt.

Vom Ende eines C6-Updates bis zum Neustart danach (3.000ms bei SAFE und
ausgeschalteten Ausgängen, sonst bis dahin) zeigt C6-FUNK `WIRD GEPRÜFT` und ist
der aktuelle Schritt, auch auf der enthaltenen Version: Die letzte Karte
erscheint in dieser Zeit nicht.

Der Download braucht wie eine Installation außerdem, dass keine
Platinenzeichnung geladen oder gespeichert wird.

### Die Schritte

Aktuell ist der Schritt, dessen Update läuft; läuft kein Update, PANEL,
solange seine Suche läuft; sonst der Schritt mit der kleinsten Nummer, der
sperrt. Ein Update geht der Suche vor: Die Aufforderung eines Geräts und
UPDATE ABBRECHEN bleiben auf der Karte, was auch immer die Suche tut.
Schrittliste und Karte entstehen in
jedem Bild aus dem, was das Panel weiß: Keine Schrittposition wird
gespeichert, darum zeigen ein Neustart, eine verlorene Verbindung oder ein
fehlgeschlagener Schritt den richtigen Schritt ohne Wiederherstellung. Ein
neueres Panel-Release, das gefunden wird, während ein späterer Schritt
aktuell ist, macht PANEL wieder aktuell: Sein Image ersetzt die Images,
die die späteren Schritte senden.

| Schritt | Aktuell, solange | Bedienelement |
| --- | --- | --- |
| 1 PANEL | eine Suche ein neueres Release fand | `2s HALTEN: LADEN & INSTALLIEREN` ([Der Download](#der-download)); die Karte nennt das Release und sagt, dass das Panel damit neu startet |
| 2 IOMCU | der IOmcu einen anderen Build als den mitgebrachten ausführt | `2s HALTEN ZUM IOMCU-UPDATE` ([Der IOmcu](#der-iomcu)); `Die Firmware auf diesem Panel ist älter.` in der Warnfarbe für ein älteres Image |
| 3 C6-FUNK | der C6 eine andere Version als die des C6-Images des Release meldet, oder dieselbe ohne den rcbench-Build des Release | `2s HALTEN ZUM C6-FUNK-UPDATE` ([Der C6-Funk](#der-c6-funk)); die Karte sagt `Nach diesem Schritt startet das Panel neu.` |
| 4 DIAL | das verbundene Dial eine andere Version ausführt | `2s HALTEN ZUM DIAL-UPDATE` ([Das Dial](#das-dial)) |
| 5 LEISTUNGSMODUL | das verbundene Leistungsmodul eine andere Version ausführt | `2s HALTEN ZUM LEISTUNGSMODUL-UPDATE` ([Die Sensormodule](#die-sensormodule)) |
| 6 AUSWUCHTMODUL | das verbundene Auswuchtmodul eine andere Version ausführt | `2s HALTEN ZUM AUSWUCHTMODUL-UPDATE` |

Eine Suche, die nichts Neueres fand oder fehlschlug, sperrt nie; ebenso
wenig ein Download, der fehlschlug oder gestoppt wurde, oder ein Download,
dessen Installation fehlschlug. PANEL zeigt dann
`AKTUELL`, `NICHT GESUCHT` oder `FEHLGESCHLAGEN`, die Karte zeigt das
Ergebnis, und NACH UPDATES SUCHEN ist der Weg zurück. Nach einer
fehlgeschlagenen Installation sagt die Karte
`Installation fehlgeschlagen, das Panel behält seine Firmware: Versuche es neu.` und
`NACH UPDATES SUCHEN bietet das Release erneut an.`; OPTIONEN und die
Bedienelemente der späteren Schritte sind aktiv. Ein Schritt, dessen
Update seit dem Start des Panels lief und fehlschlug, bleibt aktuell:
Seine Zeile zeigt `FEHLGESCHLAGEN`, die Karte die Zeile der Meldung in der
Warnfarbe, und das Halten ist der neue Versuch.

Die Zeile eines Schritts nennt die Version, die sein Ziel ausführt. Eine
Version, die für den Platz links von ihrem Etikett zu breit ist, steht in
der Schrift 8 x 16 oder 6 x 12.

![Schritt 2: der IOmcu](img/de/updates-step-iomcu.png)

| Etikett | Bedeutung |
| --- | --- |
| `ALS NÄCHSTES` | der aktuelle Schritt: sein Bedienelement ist aktiv, oder grau mit dem Grund auf der Karte |
| `AKTUELL` | führt die mitgebrachte, die des Release oder die neueste Version aus; sein Nummernfeld ist in der OK-Farbe gefüllt |
| `SPÄTER` | ein Schritt nach dem aktuellen mit einer anderen Version; ist PANEL mit einem neueren Release aktuell, auch IOMCU und jedes verbundene Gerät: Das Release bringt neuere Images für sie mit |
| `UPDATE LÄUFT`, `WIRD GEPRÜFT` | sein Update läuft, oder sein Image wird geladen, von der SD-Karte gelesen oder geprüft ([Geräte-Images](#geräte-images)); oder eine kurze Wartezeit: die Build-Prüfung des IOmcu, der Start von Bluetooth LE, das Ende eines anderen Updates. Die Karte sagt welche; kein Bedienelement |
| `FEHLGESCHLAGEN` | sein letzter Versuch seit dem Start des Panels endete ohne Installation |
| `ÜBERSPRUNGEN` | SCHRITT ÜBERSPRINGEN wurde seit dem Start des Panels getippt |
| `NICHT GESUCHT` | PANEL: kein Suchergebnis seit diesem Start |
| `OHNE VERBINDUNG`, `NICHT VERBUNDEN` | kein IOmcu antwortet; ein gebundenes Gerät ist nicht verbunden |
| `NICHT GEBUNDEN` | kein Gerät der Art ist auf WIRELESS gebunden |
| `AUS` | ein Gerät ist gebunden, und sein Schalter auf WIRELESS steht auf AUS: Das Panel hält keine Verbindung zu ihm |
| `KEIN BLUETOOTH` | ein Gerät ist gebunden und EIN, und Bluetooth LE kann es nicht verbinden: Die Verbindung zum C6 schlug fehl, oder der Host hat keinen Sync mit dem C6 |
| `KEINE FIRMWARE`, `FIRMWARE DEFEKT`, `PRÜFFEHLER`, `NUR USB`, `KEINE ANTWORT`, `ZU WENIG RAM`, `NICHT GEMELDET` | nichts zu tun: Das Panel bringt kein IOmcu-Image mit, das mitgebrachte IOmcu-Image besteht seine Prüfung nicht, die Build-Prüfung des IOmcu gab keine Antwort, der IOmcu nimmt kein Update über CAN an, die Verbindung zum C6 schlug fehl, die Verbindung zum C6 fand zu wenig internen RAM, der C6 nannte keine Version |

Ein Schritt, bei dem nichts zu tun ist, wird übergangen. Steht nach einem
Neustart ein Update-Lauf, warten stattdessen der IOmcu ohne Verbindung und
ein gebundenes, nicht verbundenes Gerät: Die Karte sagt
`Wartet auf die Antwort des IOmcu.` oder
`Schalte das Dial ein und halte es in Reichweite.`, mit SCHRITT
ÜBERSPRINGEN, und der Schritt geht von selbst weiter, sobald sich das Ziel
verbindet. Außerhalb eines Laufs werden sie übergangen und auf der letzten
Karte genannt. Ein gebundenes Gerät, dessen Schalter auf WIRELESS auf AUS
steht, wartet nie, weder in einem Lauf noch außerhalb: Seine Zeile zeigt
`AUS`, und die letzte Karte nennt es. Ebenso wenig wartet ein gebundenes
Gerät, das EIN ist, solange Bluetooth LE es nicht verbinden kann: Seine
Zeile zeigt `KEIN BLUETOOTH`, und die letzte Karte nennt es. Während
Bluetooth LE startet, wartet ein gebundenes Gerät, das EIN ist, in einem
Lauf.

![Ein Schritt, gesperrt bei ARMED](img/de/updates-held.png)

Ein Schritt, dessen Sperre der Bediener aufheben kann, ist gesperrt:
ARMED, ein wartendes ARM, der Netzteilausgang oder PROG 5V an, ein offener
Aufzeichnungslauf, WLAN an, eine Platinenzeichnung, die geladen wird, eine
Programmierung, die einen Port hält, eine Panel-Installation. Das Bedienelement ist grau, die Karte nennt den Grund,
und ein Druck auf das Bedienelement nennt ihn im Meldeband. Ein laufendes
Halten endet ohne Auslösen, wenn sich sein Schritt unter dem Finger
ändert: Die Sperre greift, die Verbindung fällt weg, ein neueres Release
kommt herein. Es kehrt mit dem Zustand nicht zurück.

![Der Schritt des C6-Funks](img/de/updates-step-c6.png)
![Der Schritt des Dial](img/de/updates-step-dial.png)
![Der Schritt des Leistungsmoduls](img/de/updates-wiz-node.png)

Während die Übertragung eines Geräts läuft, zeigt das Bedienelement ihre
Phase wie die Zeile auf EINZELNE UPDATES: `DIAL-UPDATE: VERBINDET`,
`AM DIAL DRÜCKEN ZUM ANNEHMEN: 27s`, `DIAL-UPDATE 43%`. Die Karte sagt,
wie das Gerät annimmt: `Drücke die Taste am Dial zum Annehmen. 1s Halten lehnt ab.`
oder `Halte BOOT am Modul 1s zum Annehmen.` UPDATE ABBRECHEN steht in der
Fußleiste.

![Das Dial fragt nach seinem Druck](img/de/updates-step-dial-ask.png)
![Das Leistungsmodul fragt nach seiner BOOT-Taste](img/de/updates-wiz-node-ask.png)
![Das Dial nimmt das Image an: 42%](img/de/updates-wiz-dev-send.png)
![Der Schritt des Dial wartet in einem Lauf nach einem Neustart](img/de/updates-step-waiting.png)

SCHRITT ÜBERSPRINGEN setzt das Bit des Schritts in einer Maske im RAM
(Arbeitsspeicher), gelöscht beim Start des Panels und durch
ÜBERSPRUNGENE SCHRITTE ZEIGEN. Auf dem Schritt des IOmcu lehnt es
außerdem das Angebot des IOmcu ab, das UPDATES gezeigt hat: Weder das
Öffnen noch seine Bandzeile kommen für dieses Angebot wieder
([IOmcu-Update](#iomcu-update)). Ein neues Angebot holt den Schritt
zurück. Ein laufendes Update wird nie übersprungen.

Ist kein Schritt aktuell, zeigt die Karte eine von drei Überschriften:

| Überschrift | Gezeigt, solange |
| --- | --- |
| `Alle Firmware ist aktuell.` | PANEL nach einer Suche `AKTUELL` zeigt und jeder andere Schritt `AKTUELL` oder `NICHT GEBUNDEN` |
| `Nicht nach einem Panel-Release gesucht: Tippe auf NACH UPDATES SUCHEN.` | PANEL `NICHT GESUCHT` oder `FEHLGESCHLAGEN` zeigt und jeder andere Schritt `AKTUELL` oder `NICHT GEBUNDEN` |
| `Kein Schritt offen.` | ein Schritt übersprungen ist oder aus einem anderen Grund als `NICHT GEBUNDEN` nichts zu tun hat |

Unter der Überschrift stehen
die laufende Version, das Heimnetz, das Ergebnis der letzten Suche und
die übergangenen Schritte: `Nicht verbunden: LEISTUNGSMODUL.`,
`Kein Update hier: C6-FUNK. Die Liste nennt den Grund.` (darunter ein
Gerät, das `AUS` oder `KEIN BLUETOOTH` zeigt) und
`Übersprungen: DIAL.`, danach die Hinweise zur Erinnerung und zu
RELEASES. ÜBERSPRUNGENE SCHRITTE ZEIGEN steht darunter, solange ein
Schritt übersprungen ist. NACH UPDATES SUCHEN ist in der Akzentfarbe
gezeichnet.

![Die letzte Karte mit übersprungenem Dial](img/de/updates-done.png)

### Das Servo Modul und das Winkelmodul

UPDATES aktualisiert das Servo Modul und das Winkelmodul nicht. Jedes
gebundene Modul hat unter den sechs Schritten eine Zeile, die sagt, wie es
aktualisiert wird: per USB (Universal Serial Bus), mit dem Web-Flasher. Das
Update des Servo Moduls über Bluetooth LE wird nicht angeboten. Ein Modul
ist gebunden, sobald SETUP > WIRELESS seine Adresse hält, bei Schalter EIN oder
AUS; ein Modul, das nicht gebunden ist, hat keine Zeile.

Die Zeile hat ein Feld von 36 oder 42px mit `USB`, den Namen des Moduls, die
Version, die das Modul gemeldet hat, rechts das Etikett `PER USB` und unter dem
Namen, in der Schrift 6 x 12px, die Adresse
`Web-Flasher: subtilitas.github.io/rcbench/flash/`. Der Name ist `SERVO MODUL`,
oder `SERVO MODUL(9x)`, sobald das INFO des Moduls diese Platine nennt, und
`WINKELMODUL`. Die Version ist die Firmware des Moduls als
`MAJOR.MINOR.PATCH`, solange das Modul verbunden ist und seinen Status
gesendet hat, sonst `-`. Die Zeile ist eine Information: Sie nimmt keinen
Druck an und hat kein Bedienelement, sie ist kein Schritt, wird also nie
aktuell und sperrt nichts.

Bei einem gebundenen Modul stehen die sieben Zeilen 50px auseinander und sind
42px hoch; bei zwei die acht Zeilen 44px auseinander und 36px hoch; die letzte
Zeile endet über der Fußleiste. Ohne Modul behalten die sechs Zeilen 56px und
48px.

![UPDATES mit gebundenem Servo Modul(9x) und Winkelmodul](img/de/updates-usb.png)

### Nach einem Neustart

Ein Update-Lauf enthält zwei Neustarts: nach der Installation des Panels
und nach dem Update des C6-Funks. Die Laufnotiz im NVS (nichtflüchtiger
Speicher) hält fest, dass ein Lauf steht
([Installieren: PANEL UPDATE](#installieren-panel-update)); die Schritte
werden nach dem Neustart neu aus dem entschieden, was das Panel weiß.

Steht ein Lauf und ist ein Schritt offen, öffnet sich UPDATES einmal je
Start von selbst: im Menü,
nach dem Splash, bei SAFE, ohne wartendes ARM, mit Netzteilausgang und PROG 5V aus,
ganz ausgeschaltetem Funk des Panels und ohne laufende
Panel-Installation, also unter den Bedingungen, unter denen ein Angebot
des IOmcu es öffnet. UPDATES öffnet einmal, wenn beide fällig sind: Das
Öffnen durch den Lauf kommt im Frame zuerst, das Angebot gilt dort als
gezeigt, und ein in diesem Start schon gezeigtes UPDATES, von Hand oder
für ein Angebot geöffnet, verbraucht das Öffnen des Laufs. Ein Start mit
Lauf verbraucht eine der 2 Öffnungen der Notiz, also öffnet ein Lauf
UPDATES bei höchstens 2 Starts, ein Stromausfall dazwischen eingeschlossen.

![Schritt 2 nach dem Neustart des Panels](img/de/updates-run-iomcu.png)

Solange eine Bedingung das Öffnen zurückhält, nennt das Meldeband sie
einmal, und wieder, wenn sich der Grund ändert:

| Band | Bedingung |
| --- | --- |
| `Update-Lauf: UPDATES öffnet bei SAFE, alle Versorgungen aus.` | ARMED, ein wartendes ARM, oder Netzteilausgang oder PROG 5V an oder im Einschalten |
| `Update-Lauf: UPDATES öffnet, sobald das WLAN des Panels aus ist.` | eine Suche, ein Download oder der Bildschirm WI-FI hält den Funk an |
| `Update-Lauf: UPDATES öffnet nach der Panel-Installation.` | ein Download oder eine Installation des Panels läuft |

Auf einem anderen Bildschirm wartet es ohne Zeile. Die Suche beim Start
([Die Suche](#die-suche)) läuft während eines Laufs nicht, und auch nicht,
bevor der Start die Laufnotiz gelesen hat: Sie schaltet den Funk ein und
sperrt den Schritt des IOmcu.

Während eines Laufs warten der IOmcu ohne Verbindung und ein gebundenes,
nicht verbundenes Gerät ([Die Schritte](#die-schritte)). Der Lauf endet,
und die Notiz wird gelöscht, wenn:

- das Home-Tag UPDATES verlässt. Das Home-Tag über der
  Liste OPTIONEN, EINZELNE UPDATES oder der Seite der Funkgeräte schließt
  zuerst diese und beendet nichts;
- kein Schritt mehr sperrt, sobald der Bluetooth-LE-Client die Zeilen der
  Funkgeräte veröffentlicht hat: Vorher gilt jedes Gerät als nicht
  gebunden. Dieses Ende kommt vor dem Öffnen: Ein Start, der keinen
  offenen Schritt findet, beendet den Lauf, ohne UPDATES zu öffnen, etwa
  nach einer Neuinstallation des C6 mit allen Schritten aktuell.

Das Löschen ist ein Schreiben in den Flash, und ein Schreiben in den Flash
hält beide Kerne an, darunter die Steuer-Task mit Heartbeat und STOP. Ein
Lauf, der endet, während der Prüfstand ARMED ist, ein ARM wartet oder ein Netzteilausgang an ist oder angeht, behält seine Notiz,
bis der Prüfstand SAFE ist und die Ausgänge aus sind.

Beides beendet den Lauf nicht, solange ein C6-Update läuft oder sein
Neustart ansteht: Die Notiz, die dieses Update für den Start danach
geschrieben hat, bleibt. Ein Bildschirm, den das Panel über UPDATES
öffnet, beendet nichts: PANEL UPDATE, der Fortschritt des IOmcu, der
Busfehler-Bildschirm. Ein Build, der zurückging, findet eine Notiz mit
einer anderen Version und löscht sie; sein Start öffnet nichts, und das
Band behält die Zeile, dass der Start fehlschlug. Die Konsole nennt jedes
Öffnen und jedes Ende:

    I (…) rcbench: update run: UPDATES opened
    I (…) rcbench: update run: ends, UPDATES left by the home tag
    I (…) rcbench: update run: ends, no step left
    I (…) fw_ota: run note: erased; the update run ends

Aktuelle Einschränkungen:

- Ein Panel, dessen Bluetooth-LE-Client nicht eingerichtet ist,
  veröffentlicht keine Zeile eines Geräts und beendet keinen Lauf von
  selbst: Das Home-Tag beendet ihn, oder die Öffnung des zweiten Starts
  ist die letzte.
- Bei einem Versuchsstart wird die Notiz gelesen, sobald der Build
  bestätigt ist, bis zu 30s nach dem Start. Ein Angebot des IOmcu kann
  UPDATES vorher öffnen; der Lauf öffnet in diesem Start dann nichts,
  auch wenn das Home-Feld UPDATES vor dem Lesen der Notiz verlassen hat.
- Zeit vom Start des Panels bis zu einem verbundenen Dial oder Modul:
  nicht gemessen.

### Die Suche

Die Versionsnummer eines Releases kennzeichnet seine Art. Eine ungerade Minor-Nummer ist ein
Testing-Release, auf GitHub als Pre-Release veröffentlicht (0.21.x). Eine
gerade Minor-Nummer ist ein Stable-Release (0.22.x). Ein Release Candidate,
`vMAJOR.MINOR.PATCH-rcN` (0.24.0-rc1), ist ein Testing-Release, gleich
welche Minor-Nummer: `STABLE` bietet ihn nie an, `TESTING` bietet ihn an,
wenn er das höchste Release ist.

Das Panel verbindet sich mit dem Heimnetz, sendet eine HTTPS-Anfrage (HTTP
über Transport Layer Security) und liest den Tag des neuesten Releases aus
der Antwort. RELEASES legt die Anfrage fest:

| RELEASES | Anfrage | Was gelesen wird |
| --- | --- | --- |
| `STABLE` | `GET https://github.com/subtilitas/rcbench/releases/latest` | Der `Location`-Header des Redirects, der den Tag nennt (`.../releases/tag/v0.20.0`). Den Body liest das Panel nicht. Das Latest-Release von GitHub ist nie ein Pre-Release. Liegt dieses Release hinter der Release-Linie und ist neuer als der laufende Build, folgt einmal die Anfrage von `TESTING` ([Die Release-Linie](#die-release-linie)). |
| `TESTING` | `GET https://api.github.com/repos/subtilitas/rcbench/releases?per_page=5` mit `Accept: application/vnd.github+json` und `X-GitHub-Api-Version: 2022-11-28` | `tag_name` und `draft` jedes der 5 nach Datum neuesten Releases in der JSON-Antwort (JavaScript Object Notation), Testing oder Stable. Die höchste Version unter denen, die kein Entwurf sind, ist das neueste Release, gleich in welcher Reihenfolge; das höchste Release der Release-Linie unter ihnen wird daneben gehalten. Die Antwort wird in Stücken von 4096 Bytes bis zum Ende des 5. Release gelesen und nicht gespeichert. |

Verbindungsaufbau, Adressvergabe und Anfrage dauern zusammen höchstens 30s.
Danach schaltet sich das WLAN aus. Die Verbindung fragt auch einen
NTP-Server nach der Zeit. Steht diese Antwort noch aus, bleibt das WLAN
höchstens 30s ab der NTP-Anfrage eingeschaltet ([PANEL: Zeitzone und Uhr](#panel-zeitzone-und-uhr)). In beiden Einstellungen wird ein Release nur angeboten, wenn
es zur Release-Linie des Panels gehört und neuer als der laufende Build ist.
Die Linie des ESP32-P4-Panels enthält jedes Release
([Die Release-Linie](#die-release-linie)).

Aktuelle Einschränkung beider Einstellungen: Ein erster DNS-Server (Domain
Name System) des Heimnetzes, der nicht antwortet, verzögert jede
Namensauflösung um etwa 7s, von den 30s der Suche
([PANEL: Zeitzone und Uhr](#panel-zeitzone-und-uhr)).

Aktuelle Einschränkungen von `TESTING`: GitHub beantwortet ohne Konto 60
API-Anfragen pro Stunde und öffentlicher IP-Adresse (Internet Protocol), und
die Geräte hinter einer Adresse teilen sie sich. Jede Suche ist eine
Anfrage, und das Panel wiederholt keine. Ein Release, das nach Datum älter
als die 5 neuesten ist, sieht das Panel nicht, wie hoch seine Version auch
ist.

Aktuelle Einschränkung von Panels auf 0.21.0 bis 0.23.18, darunter 0.23.17
und 0.23.18: Ihre Suche unter `TESTING` fragt nach 10 Releases und lehnt
eine Antwort über 262.144 Bytes ab. Immer wenn GitHubs Antwort für die 10
neuesten Releases über 262.144 Bytes liegt, endet ihre Suche mit
`GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` und `Der Download ist zu groß für das
Panel.`. Am 2026-11-27 war diese Antwort 158.473 Bytes groß. `STABLE` liest
nur eine Weiterleitung und ist nicht betroffen. Ein solches Panel bekommt
das nächste Release dann einmal von Hand: die Release-Assets
`rcbench-panel-p4-vX.Y.Z.bin` und `rcbench-panel-p4-vX.Y.Z.bin.sig`, auf der
WLAN-Seite hochgeladen ([WLAN: Die Seite](#die-seite)), oder der
[Web-Flasher](https://subtilitas.github.io/rcbench/flash/) über USB
([FirstRun-de.md](FirstRun-de.md)). Für das Panel-Image gibt es keinen Weg
über die SD-Karte: `BENCH/UPDATES` der Karte hält nur Images der
Funkgeräte.

Aktuelle Einschränkung von Panels auf 0.23.18 und älter: Ihre Suche unter
`TESTING` verwirft die ganze Release-Liste, sobald ein Tag darin nicht
`vMAJOR.MINOR.PATCH` ist. Solange ein Release Candidate (`v0.24.0-rc1`)
unter den 5 neuesten Releases ist, zeigt ein solches Panel mit `TESTING`
`GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` und `Der Versionstext hat ein ungültiges
Format.` und bekommt kein Release angeboten. `STABLE` ist nicht betroffen.
Lade ein Release einmal von Hand, wie oben: Upload auf der WLAN-Seite oder
der Web-Flasher über USB. Ab den Release Candidates übergeht die Suche
einen Tag, den sie nicht liest.

![Eine laufende Suche](img/de/updates-checking.png)

Die Karte zeigt den aktuellen Schritt (`Verbindung mit Workshop 2.4 wird aufgebaut`,
`GitHub wird geprüft.`) und die Restzeit (`noch 26s`). Das Ergebnis bleibt
bis zur nächsten Suche stehen. Wurde die Suche für WI-FI abgebrochen,
verschwindet ihr Ergebnis nach Ende der WI-FI-Sitzung und Abschalten des WLANs:

![Ein neueres Release](img/de/updates-newer.png)
![Aktuell](img/de/updates-current.png)
![Ein Testing-Release, gefunden mit RELEASES auf TESTING](img/de/updates-testing.png)

| Karte | Bedeutung |
| --- | --- |
| `Version 0.24.2 ist verfügbar.` | Das neueste Release ist neuer als der laufende Build. Der Schritt PANEL wird mit dem Halten des Downloads aktuell. |
| `Aktuell. Panel-Version: 0.24.1.` und `Neuestes Release auf GitHub: 0.24.1.` | Das neueste Release ist die laufende Version oder älter. |
| `Kein neueres Release für das ESP32-S3-Panel. Panel-Version: 0.22.0.` und `Neuestes Release auf GitHub: 0.23.0.` | Nur auf einem Panel mit der Linie 0.22: Das neueste Release ist neuer als der laufende Build und liegt hinter der Release-Linie. Es wird nicht angeboten, und die Erinnerung beim Start öffnet sich dafür nicht. |
| `Nicht verbunden: Das Passwort ist falsch. Gib es neu ein.`, `Nicht verbunden: Das Netzwerk wurde nicht gefunden. Gehe näher an den Router.`, `Nicht verbunden: Der Router gab in 15s keine Adresse. Starte den Router neu.`, `Das Heimnetz ging verloren. Gehe näher an den Router, verbinde neu.` | Das Verbinden scheiterte, wie auf WI-FI. |
| `Keine Antwort in 30s. Prüfe die Internetverbindung, versuche es neu.` | Die 30s sind abgelaufen. |
| `Keine Verbindung zu GitHub. Prüfe die Internetverbindung.` | Namensauflösung, Verbindung oder Zertifikatsprüfung scheiterten. |
| `GitHub lehnte die Anfrage ab (HTTP 404): Versuche es später.` | Eine andere Antwort als ein Redirect (`STABLE`) oder als 200 (`TESTING`). |
| `GitHub-Anfragelimit erreicht: HTTP 403.` und `GitHub erlaubt 60 API-Anfragen pro Stunde und Adresse.` | `TESTING`: GitHub antwortete mit 403 oder 429, seinem Limit für Anfragen ohne Konto. |
| `Diese Firmware ist kein Release, daher kein Update: Lade ein Release von Hand.` und `Neuestes Release auf GitHub: 0.24.1.` | Die Version des laufenden Builds ist nicht lesbar. Kein Release wird angeboten. |
| `GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` | Der `Location`-Header (`STABLE`) oder die Antwort der API (`TESTING`) fehlt oder ist ungültig; eine zweite Zeile sagt, was (Tabellen unten). |
| `WLAN ausgeschaltet: Prüfstand ARMED.`, `...: Eine Versorgung ging an.`, `...: Aufzeichnungslauf gestartet.`, `...: STOP.` | Die Suche endete deshalb. |
| `Abgebrochen, WI-FI nutzt das WLAN: Tippe dort auf WLAN AUS.` | WI-FI wurde geöffnet. Die Zeile verschwindet, sobald die Sitzung von WI-FI geendet hat und das Funkteil aus ist. |
| `Abgebrochen, das IOmcu-Update läuft: Warte auf sein Ende, dann versuche es neu.` | Das Update des IOmcu begann. |
| `Abgebrochen.` | ABBRECHEN. |
| `WLAN konnte nicht starten. Versuche es neu oder starte das Panel neu.` | Der Funk kam nicht hoch. |
| `WLAN konnte nicht starten, zu wenig Speicher ist frei. Starte das Panel neu.` | Die Verbindung zum C6 konnte nicht starten: Das Panel hatte zu wenig DMA-fähigen internen RAM für den Start der SDIO-Karte ([Der Funk über den ESP32-C6: Fehler](C6-de.md#fehler)). |

![Eine Suche ohne Antwort](img/de/updates-failed.png)

Für den Versionstext gilt ein festes Format: `v`, dann MAJOR.MINOR.PATCH, nur
Ziffern, jede Zahl von 0 bis 65535 in höchstens 5 Ziffern und ohne führende
Null (`v0.20.0`, nicht `v0.020.0`), dann wahlweise `-rc` und N von 1 bis 255
ohne führende Null (`v0.24.0-rc1`, nicht `v0.24.0-rc01`, `v0.24.0-RC1` oder
`v0.24.0rc1`), und nichts danach. Ein Release ist neuer, wenn sein MAJOR
größer ist, oder MAJOR gleich und MINOR größer, oder beide gleich und PATCH
größer. Bei gleichem MAJOR.MINOR.PATCH ist das finale Release neuer als
jeder Release Candidate davon, und rcN+1 neuer als rcN:
0.24.0-rc1 < 0.24.0-rc2 < 0.24.0.

| Zweite Zeile | Bedeutung |
| --- | --- |
| `GitHub nannte das neueste Release nicht (kein Location).` | Der Redirect trägt keinen `Location`-Header. |
| `Die Adresse ist zu lang.` | Ein `Location` über 75 Bytes: die Tag-Adresse und 24 Bytes. |
| `Ein Byte ist kein druckbares ASCII-Zeichen.` | Ein Leerzeichen, ein Steuerzeichen oder ein Byte über 126. |
| `Die Adresse steht an einer unerwarteten Stelle.` | Nicht `https://github.com/subtilitas/rcbench/releases/tag/...`. |
| `Der Versionstext hat ein ungültiges Format.` | Der Tag verletzt die Regel oben. |

Die Antwort der API unter `TESTING` wird ebenso streng gelesen. Sie braucht
Status 200 und entweder eine `Content-Length` von 1 bis 1.310.720 Bytes
(5-mal 256KiB) oder die Chunked-Kodierung (`Transfer-Encoding: chunked`),
deren Releases innerhalb von 1.310.720 Bytes enden. Nichts davon wird
gespeichert: Sie läuft durch den 4096-Byte-Puffer des Abrufs im PSRAM. GitHub sendet die Chunked-Form, wenn
sein Cache die Anfrage nicht hält (`Cache-Control: max-age=60`), und die
Form mit `Content-Length` aus seinem Cache. Die 5 neuesten Releases am
2026-11-27, v0.21.1 bis v0.23.18, waren 95.618 Bytes, das größte, v0.23.18,
53.413 mit 26 Assets und 8.113 Bytes Notizen. Ein Asset belegt etwa 1.648 Bytes der
Antwort: 5 Releases mit je 152 Assets und 8.113 Bytes Notizen passen,
1.303.986 Bytes. 1.310.720 Bytes in den 30s der Suche zu lesen braucht mehr
als 44kB/s, da Einwahl und Adresse sich die 30s teilen; die
Übertragungsrate des Panels ist nicht gemessen. Aus jedem Release werden nur die eigenen Felder `tag_name` und `draft`
ausgewertet. Schlüssel in verschachtelten Objekten oder Strings werden
übergangen, ebenso Releases mit `draft` true. Ein `tag_name`-String, der
kein Tag der Form oben ist oder länger als 24 Bytes, ist ein Tag einer
Form, die dieser Build nicht liest: sein Release wird übergangen und zählt
zu den 5 gelesenen, so blockiert eine neue Tag-Form die Suche nie. Bleibt
kein lesbares Release, das kein Entwurf ist, endet die Suche mit `Der
Versionstext hat ein ungültiges Format.`, wenn ein solcher Tag übergangen
wurde. Ein Release außerhalb der JSON-Form macht die gesamte Antwort
ungültig, auch wenn es ein Entwurf ist. Dann wird nichts angeboten; die
zweite Zeile nennt den Grund. Ein 6. Release und alles nach dem 5. liest
das Panel nicht.

| Zweite Zeile | Bedeutung |
| --- | --- |
| `Die Antwort enthält keine Größenangabe.` | Weder eine `Content-Length` noch die Chunked-Kodierung. |
| `Die Antwort ist leer.` | Eine `Content-Length` von 0, oder eine Antwort mit Chunked-Kodierung ohne ein Byte. |
| `Der Download ist zu groß für das Panel.` | Eine `Content-Length` über 1.310.720 Bytes. |
| `Weniger Daten als angekündigt empfangen.` | Die Antwort endete vor ihrer `Content-Length`. |
| `Mehr Daten als angekündigt empfangen.` | Ein Lesen lieferte mehr Bytes als verlangt. |
| `GitHub nannte das Release nicht (kein tag_name).` | Ein Release hat keinen `tag_name`, es gibt nur Entwürfe, oder die Antwort endete vor ihrem Array oder ihrem 5. Release. |
| `Die Antwort hat nicht das erwartete JSON-Format.` | Kein Array von Objekten; ein `tag_name`, der kein einfacher String ist (ein Escape, ein Steuerzeichen, eine Zahl); ein `draft` anders als `true` oder `false`; ein Schlüssel zweimal in einem Release; ein Steuerzeichen in einem anderen String; eine Klammer, die die andere Art schließt; Verschachtelung tiefer als 32 Ebenen. |
| `Die Liste der Releases bei GitHub ist zu lang: Lade die Datei über WI-FI.` | Die eigene Grenze des Scans von 1.310.720 Bytes: eine Antwort mit Chunked-Kodierung, deren Array oder 5. Release nicht innerhalb davon endet. Eine Antwort innerhalb ihrer `Content-Length`-Grenze überschreitet sie nicht. |
| `Der Versionstext hat ein ungültiges Format.` | Jedes Release, das kein Entwurf ist, hat einen Tag einer Form, die dieser Build nicht liest. |

### Die Release-Linie

0.22 ist das letzte Release für das ESP32-S3-Panel. Spätere Releases sind für die 7-Zoll-Display-Platine mit ESP32-P4 von Waveshare.

Die Linie des ESP32-P4-Panels enthält jedes Release: Eine Suche bietet
jedes Release an, das neuer als der laufende Build ist, mit `STABLE` und mit
`TESTING` gleich (`FW_REL_LINE_CAPPED` 0 in
`shared/fwupdate/include/fw_release.h`). Am Fuß der Karte stehen drei Zeilen zur Erinnerung und zu RELEASES.
Die letzte lautet `TESTING bietet auch Release Candidates und ungerade Minor-Nummern.`.

| GitHub nennt | ESP32-P4-Panel mit 0.23.0 |
| --- | --- |
| `v0.24.0`, `v1.0.0` | angeboten: `Version 0.24.0 ist verfügbar.` |
| `v0.23.0` | `Aktuell. Panel-Version: 0.23.0.` |
| `v0.22.1` | `Aktuell. Panel-Version: 0.23.0.`: ein älteres Release wird nie angeboten |

Die Linie des ESP32-S3-Panels, 0.22 (Release 0.22.0; in diesem Baum
`fw_release_set_line_capped(true)`, das die Host-Suite setzt und der
ESP32-P4-Build nicht), bietet nur ein Release mit MAJOR 0 und MINOR 22 an,
das neuer als der laufende Build ist, mit `STABLE` und mit `TESTING` gleich
(`FW_REL_LINE_MAJOR` und `FW_REL_LINE_MINOR`). Der Fuß ihrer Karte sagt das
in seinen ersten Zeilen, `0.22 ist das letzte Release für das ESP32-S3-Panel. Spätere Releases sind für die 7-Zoll-Display-Platine mit ESP32-P4 von Waveshare.`, und seine letzte Zeile lautet `TESTING bietet auch Testversionen. Beide bieten nur 0.22.x an.`:

| GitHub nennt | Panel mit 0.22.0 | Panel mit 0.22.1 |
| --- | --- | --- |
| `v0.22.1` | angeboten: `Version 0.22.1 ist verfügbar.` | `Aktuell. Panel-Version: 0.22.1.` |
| `v0.22.0` | `Aktuell. Panel-Version: 0.22.0.` | `Aktuell. Panel-Version: 0.22.1.`: ein älteres Release wird nie angeboten |
| `v0.23.0`, `v0.24.0`, `v1.0.0` | `Kein neueres Release für das ESP32-S3-Panel. Panel-Version: 0.22.0.` | `Kein neueres Release für das ESP32-S3-Panel. Panel-Version: 0.22.1.` |
| mit `STABLE` ein ungültiger Tag, etwa `v0.22.1-beta1` | `GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` und `Der Versionstext hat ein ungültiges Format.` | dasselbe |

Liegt mit `TESTING` das höchste der 5 neuesten Releases hinter der Linie,
tritt das höchste Release der Linie unter ihnen an seine Stelle, sobald es
neuer als der laufende Build ist: neben einem Pre-Release 0.23.0 wird einem
Panel mit 0.22.0 das Release 0.22.1 angeboten. `STABLE` liest das
Latest-Release von GitHub; ein Stable-Release, das älter als ein
veröffentlichtes ist, wird nicht Latest
([Bauen: Releases](Building-de.md#releases)). Liegt das Latest-Release
hinter der Linie und ist neuer als der laufende Build, sendet `STABLE` zusätzlich dieselbe Anfrage wie `TESTING`. Es bietet das
neueste 0.22.x unter den 5 neuesten Releases an, sofern es neuer als der
laufende Build ist. Diese
Anfrage zählt gegen GitHubs Grenze von 60 API-Anfragen pro Stunde; scheitert
sie, lautet die Karte wie ohne sie: `Kein neueres Release für das
ESP32-S3-Panel.`. Ist auf der Linie nichts neuer als der laufende Build,
enden beide Einstellungen mit dieser Zeile und nennen das neueste Release.
Der IOmcu bekommt das Image, das dieses Panel mitbringt, aus demselben
Release ([Der IOmcu](#der-iomcu)).

Aktuelle Einschränkung der Linie 0.22: Die Liste enthält die 5 nach Datum
neuesten Releases (`per_page=5`). Ein Patch-Release 0.22.x, nach dem 5 oder mehr
Releases veröffentlicht wurden, wird in keiner Einstellung gefunden.

### Einzelne Updates

EINZELNE UPDATES startet ein Update oder eine Neuinstallation zur Zeit:
des IOmcu, des C6-Funks oder eines Funkgeräts. Die Seite öffnet über die
Zeile Einzelne Updates der OPTIONEN und bedeckt den Körper von UPDATES.
Jeder Start ist ein Halten von 2s.

![EINZELNE UPDATES](img/de/updates-single.png)

Der Platz der Karte, 532px breit von y 16 bis 336 im Körper, trägt die
Überschrift `Einzelne Updates und Neuinstallationen. Der normale Weg sind
die Schritte auf UPDATES.` und eine Zeile dazu, was eine Neuinstallation
tut. Die linke Spalte trägt den IOmcu-Abschnitt: seine Zeilen in der
Schrift 10 x 20px ab y 88 im Körper und sein Halten, 460 x 56px, bei
y 380 ([Der IOmcu](#der-iomcu)). Dazwischen der Eintrag FUNKGERÄTE: seine
Überschrift bei y 236 im Körper, seine Zeile bei y 260 und seine Taste,
460 x 56px, bei y 316 ([Die Funkgeräte](#die-funkgeräte)). Unter der
Überschrift die Zeile C6-FUNK: eine Zeile bei y 348 im Körper und ihr
Halten, 532 x 56px, neben dem des IOmcu ([Der C6-Funk](#der-c6-funk)).
Die Fußleiste lautet `[UPDATES] [ ] [ZURÜCK]`.

| Bedienelement | Wirkung |
| --- | --- |
| `2s HALTEN ZUM IOMCU-UPDATE` | Startet das Update des IOmcu aus dem Image, das dieses Panel mitbringt ([Der IOmcu](#der-iomcu)). |
| `2s HALTEN ZUM C6-FUNK-UPDATE` | Holt das Image des C6-Funks aus dem Release, das das Panel ausführt, und sendet es an den ESP32-C6 des Boards ([Der C6-Funk](#der-c6-funk), [Geräte-Images](#geräte-images)). |
| `2s HALTEN: C6-FUNK NEU INSTALLIEREN` | Dasselbe, solange der C6 Version und Build des Release meldet ([Der C6-Funk](#der-c6-funk)). |
| `FIRMWARE DER FUNKGERÄTE` | Öffnet über dieser Seite die Seite mit den Firmware-Zeilen des Dial und der Sensormodule ([Die Funkgeräte](#die-funkgeräte)). Während ein Update läuft, zeigt die Taste die Beschriftung dieser Zeile. |
| `ZURÜCK` | Schließt die Seite: UPDATES erscheint wieder. |

Ein Finger zur Zeit: Liegt ein Finger auf einem Halten, dem Eintrag oder
ZURÜCK, startet ein zweiter nichts. Das Home-Tag schließt zuerst die Seite
der Funkgeräte, dann diese Seite, dann verlässt es UPDATES. Das Verlassen
von UPDATES schließt die Seite, und ein laufendes Halten endet, ohne etwas
zu starten. Eine Suche oder ein Download, der startet, während die Seite
offen ist, schließt nichts; NACH UPDATES SUCHEN und das Halten zum Laden stehen nicht
auf der Seite.

### Der IOmcu

Auf EINZELNE UPDATES zeigt die linke Spalte den IOmcu-Abschnitt: die laufende Version
(`Läuft: 0.24.0`), die Version des enthaltenen Images
(`Auf diesem Panel: 0.24.1`), eine Statuszeile und
`2s HALTEN ZUM IOMCU-UPDATE`. Das Halten startet dasselbe Update mit
derselben Fortschrittsanzeige wie Schritt 2 auf UPDATES
([IOmcu-Update](#iomcu-update)), auch wenn das Angebot zuvor abgelehnt
wurde. Nach dem Update oder einem verworfenen
START ohne begonnenes Update kehrt der Bildschirm zu UPDATES zurück,
EINZELNE UPDATES geschlossen.

![Der IOmcu-Abschnitt mit einem anderen Build](img/de/updates-coproc.png)

Die Taste zum Halten ist nur im Zustand der letzten Tabellenzeile aktiv.
Andernfalls ist sie grau; die Statuszeile nennt den ersten zutreffenden
Grund in dieser Reihenfolge. Ein Tippen oder Halten auf die graue Taste
zeigt dieselbe Zeile auf dem Alarmband, wie die grauen Tasten des C6-Funks
und der Geräte:

| Zeile | Bedingung |
| --- | --- |
| `Dieses Panel hat keine IOmcu-Firmware: Installiere ein Panel-Release.` | Das Panel ist ohne das Image des IOmcu gebaut. `Auf diesem Panel: unbekannt`. |
| `Wartet auf das Ende des IOmcu-Updates.` | Ein Update läuft, ein Image auf Probe wird übernommen, oder ein START ist noch nicht angenommen. |
| `Kein IOmcu antwortet: Prüfe das CAN-Kabel.` | Keine Verbindung, und kein IOmcu einer anderen Protokoll-Hauptversion antwortet. `Läuft: unbekannt`. |
| `Wartet auf die Build-Prüfung des IOmcu.` | Ein IOmcu antwortet; sein Build ist noch nicht verglichen. |
| `Build des IOmcu wird geprüft.` | Der SHA-256-Vergleich läuft. |
| `Version nicht geprüft. Das Panel versucht es neu, sobald der IOmcu wieder da ist.` | Der Vergleich endete ohne Antwort. |
| `Kein Update über CAN. Installiere Firmware einmal über USB.` | Der IOmcu hat keine Update-Pages oder keine Partitionstabelle. |
| `Dieses Panel hat keine IOmcu-Firmware für diese Platine: Installiere ein Panel-Release.` | Der IOmcu meldet ein Board (IDENTITY-Register 5), für das dieser Panel-Build kein Image trägt. Kein Update wird angeboten: das Image eines anderen Boards brächte dessen Pinbelegung auf dieses. |
| `Der IOmcu nutzt den im Panel enthaltenen Build.` | Die Digests sind gleich: es gibt nichts zu senden. |
| `Das Update benötigt SAFE, Netzteilausgang aus.` | ARMED, ein wartendes Arm, oder Netzteilausgang oder PROG 5V ist an oder schaltet ein. Die Zeile nennt, was an ist: `Netzteilausgang`, `PROG 5V` oder `Netzteilausgang und PROG 5V`. |
| `Wartet, bis das WLAN des Panels aus ist.` | Eine Suche, ein Download oder der Bildschirm WI-FI hat den Funk an, oder er schaltet noch ab. |
| `Wartet: Die Installation der Panel-Firmware läuft.` | Eine Panel-Installation ist im Gang. |
| `Ausgänge bleiben aus. ARMED ist bis zum Ende des Updates gesperrt.` | Das Halten startet das Update. Bei einem älteren Image lautet die Zeile `Die Firmware auf diesem Panel ist älter.` in der Warnfarbe, bei gleicher Versionsnummer `Gleiche Versionsnummer, aber ein anderer Build.` |

Die Bedingungen sind die von Schritt 2 und vom Öffnen durch ein Angebot:
ein anderer Build, der Prüfstand SAFE, Netzteilausgang und PROG 5V aus, der Funk
ganz aus und keine Panel-Installation. Verwendet der IOmcu bereits den
enthaltenen Build, bleibt die Taste zum Halten inaktiv, und kein Angebot
öffnet UPDATES. Ein IOmcu einer anderen Protokoll-Hauptversion zeigt KEINE
VERBINDUNG im Band und nimmt das Update trotzdem; sein Angebot öffnet
UPDATES wie jedes andere.

### Geräte-Images

Das Panel-Image bringt nur die IOmcu-Images mit. Die Anwendungs-Images des
C6-Funks, des Dial, des Leistungsmoduls, des Auswuchtmoduls und des
Anzeigemoduls sind Dateien des Release, das das Panel ausführt, Tag `vMAJOR.MINOR.PATCH`
oder `vMAJOR.MINOR.PATCH-rcN` der eigenen Version des Panels, die auch der Web-Flasher und die Release-Seite
anbieten:

| Schritt | Datei | Höchstens Bytes |
| --- | --- | ---: |
| C6-FUNK | `rcbench-c6-<esp_hosted-Version>.bin`, `rcbench-c6-2.13.0.bin` | 1.966.080 |
| DIAL | `rcbench-dial-<Version>.bin` | 3.145.728 |
| DIAL, solange das INFO des verbundenen Dials den Guition K518 nennt | `rcbench-dial-k518-<Version>.bin` | 3.145.728 |
| LEISTUNGSMODUL | `rcbench-node-pwr-<Version>.bin` | 1.572.864 |
| AUSWUCHTMODUL | `rcbench-node-bal-<Version>.bin` | 1.572.864 |
| ANZEIGEMODUL, der Schritt LEISTUNGSMODUL, solange das gebundene Leistungsmodul das Anzeigemodul ES3C28P ist | `rcbench-node-display-<Version>.bin` | 1.572.864 |
| 1.85-MODUL, der Schritt LEISTUNGSMODUL, solange das gebundene Leistungsmodul das Waveshare ESP32-S3-Touch-LCD-1.85 ist (Board 3) | `rcbench-node-ws185-<Version>.bin` | 1.572.864 |
| 1.69-MODUL, der Schritt LEISTUNGSMODUL, solange das gebundene Leistungsmodul das Waveshare ESP32-S3-Touch-LCD-1.69 ist (Board 5) | `rcbench-node-ws169-<Version>.bin` | 1.572.864 |

Das Halten eines Schritts nimmt das Image von einer von drei Stellen, und
die Karte nennt die Datei und die Stelle:

| Zeile der Karte | Woher das Halten es nimmt |
| --- | --- |
| `Das Halten lädt zuerst rcbench-dial-0.24.1-rc8.bin von GitHub.` | GitHub: der Normalfall mit gespeichertem Heimnetz. |
| `Das Halten liest BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin von der SD-Karte.` | Die SD-Karte, Ordner `BENCH/UPDATES`: nach einem fehlgeschlagenen Download, und immer ohne Heimnetz. Das Bedienelement zeigt `2s HALTEN: UPDATE VON DER SD-KARTE`. Ein fehlgeschlagenes Lesen der Karte schickt das nächste Halten wieder zu GitHub. |
| `rcbench-dial-0.24.1-rc8.bin ist geladen und geprüft.` | Der Speicher: Ein früheres Halten hat es geholt. Es bleibt im PSRAM (pseudo-statischer Arbeitsspeicher), bis das Panel neu startet. |

Der Download nimmt den eigenen Download-Weg des Panels ([Der Download](#der-download)):
das Heimnetz, `SHA256SUMS` des Release, dann die Datei, jede über höchstens
3 Weiterleitungen zu den Hosts von GitHub über HTTPS, höchstens 180s ab dem
Start. Der `Content-Length` der Datei ist größer als 0 und höchstens die
Bytes des Schritts; die Datei kommt in einen PSRAM-Puffer dieser Länge, und
ihr SHA-256 muss der sein, den `SHA256SUMS` für sie nennt. Danach geht der
Funk aus, wie nach einer Suche. Das Lesen der Karte nimmt die Datei
gleichen Namens aus `BENCH/UPDATES`; liegt in diesem Ordner auch eine
`SHA256SUMS`, die die Datei nennt, muss der SHA-256 der Datei der dieser
Zeile sein. In beiden Fällen besteht das Image danach die Prüfungen der
Sender: eine ESP-IDF-Anwendung für Chip und Projekt des Geräts, ihr eigener
angehängter SHA-256, für Dial und Modul die Rolle in ihrem Kopf, und die
Version des Release. Die Prüfungen und das Lesen der Karte laufen auf der
Task `devimg` ([Performance: Stacks](Performance-de.md#stacks)).

Die Release-Signatur des Images wird wie die des Panel-Images geprüft
([SECURITY.md](../SECURITY.md)): Der Download holt `<Datei>.sig` neben der
Datei, und das Lesen der Karte nimmt `<Datei>.sig` neben der Datei in
`BENCH/UPDATES`. Eine fehlende `.sig` ist keine Signatur; eine außerhalb
von 8 bis 72 Bytes, oder eine, die sich mit dem Release-Schlüssel nicht
bestätigen lässt, passt nicht. Solange der Build warnt
(`RCBENCH_SIGN_ENFORCE` 0, jeder Build bis zum stabilen Release, das sie
erzwingt), wird ein solches Image behalten und gesendet: Das Band sagt
`rcbench-dial-0.24.1-rc8.bin ist nicht vom rcbench-Release-Schlüssel
signiert.`, und die Karte des Schritts zeigt `rcbench-dial-0.24.1-rc8.bin:
nicht vom rcbench-Release-Schlüssel signiert. Nicht deine? Lade das Release.` oder `Signatur falsch: Lade das Release.` in der Warnfarbe.
Ein Build, der sie erzwingt, lehnt das Image mit `V07` ab.

Das Bedienelement zeigt, was läuft: `DOWNLOAD 43%`, `DATEI WIRD GEPRÜFT`,
`SD-KARTE WIRD GELESEN`. UPDATE ABBRECHEN während des Downloads, des
Lesens der Karte oder der Prüfung eines Funkgeräts verwirft das Update,
das das Halten angefordert hat, und beendet den Download; ein Image, das
danach noch besteht, bleibt für das nächste Halten im Speicher. Hat das Image bestanden, startet das Update, das das Halten
angefordert hat, von selbst, wenn sein Gate offen ist; es wartet bis zu
20.000ms, bis der Funk nach dem Download aus ist, und das Panel beendet
dafür die Zeitabfrage des Funks. Bis zum Start zeigen Zeile und Schritt
das Update als laufend: kein SCHRITT ÜBERSPRINGEN und kein anderes
Halten; auf dem Schritt eines Funkgeräts verwirft UPDATE ABBRECHEN den
Start. Jedes andere geschlossene Gate verwirft
den Start: Das Band nennt den Grund, und das nächste Halten startet das
Update aus dem Image im Speicher.

Ein Download braucht, was eine Suche braucht: ein Heimnetz, den Prüfstand
in SAFE ohne wartendes ARM, Netzteilausgang und PROG 5V aus, keinen Log-Lauf, kein
anderes Update und keine Panel-Installation. Solange ARMED gilt, startet
kein Download: Das Halten des Schritts ist grau, und ein Druck nennt den
Grund im Band. ARMED, das Netzteil, ein Log-Lauf, STOP oder das Öffnen von
WI-FI beenden einen laufenden Download. Kein Ausgang ändert seinen Zustand
wegen eines Downloads, eines Lesens der Karte oder einer Prüfung. Es ist
immer nur ein Image unterwegs.

![Der Schritt des Dial nach einem fehlgeschlagenen Download: Das Halten liest die SD-Karte](img/de/updates-step-dial-card.png)

Ein fehlgeschlagener Versuch steht in der Warnfarbe auf der Karte des
Schritts, mit einem Code aus einem Buchstaben und zwei Ziffern; der Schritt
zeigt `FEHLGESCHLAGEN`, und sein Halten ist der neue Versuch von der
nächsten Stelle:

| Zeile | Codes |
| --- | --- |
| `Download fehlgeschlagen (D10): Keine Verbindung zu GitHub.` | `D` und das Ergebnis des Downloads, in den Worten des eigenen Downloads des Panels ([Der Download](#der-download)): `D04` kein Heimnetz gespeichert, `D05` das Gate, `D06` von außen beendet (ARMED, Netzteil, Log-Lauf, STOP, WI-FI, UPDATE ABBRECHEN), `D07` das Verbinden schlug fehl, `D08` der Funk kam nicht hoch, `D09` die 180s sind abgelaufen, `D10` keine Verbindung, `D11` ein HTTP-Status abgelehnt, `D12` eine Antwort außer Form, `D13` `SHA256SUMS` fehlt oder ohne Zeile der Datei, `D14` der SHA-256 weicht von `SHA256SUMS` ab, `D16` kein Speicher |
| `SD-Karte fehlgeschlagen (S02): BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin fehlt auf der SD-Karte.` | `S01` keine Karte, `S02` keine solche Datei, `S03` das Lesen schlug fehl, `S04` leer oder größer als die Bytes des Schritts, `S05` kein Speicher, `S06` die `SHA256SUMS` der Karte ist außer Form oder nennt die Datei zweimal |
| `Prüfung fehlgeschlagen (V05): Die Datei hat Version 0.23.18, dieses Release 0.24.1-rc8.` | `V01` leer oder größer als die Bytes, `V02` der SHA-256 weicht von der `SHA256SUMS` der Karte ab, `V03` keine Anwendung für Chip und Projekt des Geräts, oder ihr eigener SHA-256 weicht ab, `V04` die Rolle eines anderen Geräts, `V05` eine andere Version, `V07` keine gültige Release-Signatur in einem Build, der sie erzwingt |

Die Konsole nennt jeden Schritt:

    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: download of v0.24.1-rc8's file, job 3
    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: 850816 bytes, SHA-256 as SHA256SUMS; checking
    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: 0.24.1-rc8 850816 bytes, SHA-256 1a2b3c4d, from GitHub
    W (…) devimg: image 1: Download failed (D10): No connection to GitHub.

Aktuelle Einschränkungen:

- Die Dauer eines Downloads in einem echten Netz ist nicht gemessen.
- Ein Panel mit einem Build, zu dem es kein Release gibt (eine Version ohne
  ihr Tag), findet auf GitHub keine Datei: `D13`, weil GitHub für die
  `SHA256SUMS` des Release 404 antwortet. Seine Images kommen von der
  SD-Karte.
- Ein Image bleibt bis zum Neustart des Panels im PSRAM, höchstens die
  vier Byte-Grenzen oben zusammen, 8.257.536 Bytes.
- Solange `RCBENCH_SIGN_ENFORCE` 0 ist, wird ein Image ohne gültige
  Release-Signatur nach der Warnung gesendet: Ein Image von der SD-Karte
  ist dann nur an seine Größe, Chip, Projekt, Rolle und Version, seinen
  eigenen angehängten SHA-256 und eine `SHA256SUMS` der Karte gebunden,
  die es nennt ([SECURITY.md](../SECURITY.md)).

### Der C6-Funk

Unter der Überschrift zeigt EINZELNE UPDATES den ESP32-C6 des Boards, der Wi-Fi und
Bluetooth trägt: `C6-Funk: 2.13.0. Release: 2.13.0b1.`, die Version,
die der C6 beim ersten Start seiner Verbindung seit dem Panel-Start
gemeldet hat, oder `nicht gemeldet`, und die esp_hosted-Version des
C6-Images des Release. Eine Version mit rcbench-Build trägt ihn als `bN`;
die eigenen Builds von esp_hosted und die C6-Images der Releases bis
0.24.1-rc2 tragen keinen ([Der Funk über den ESP32-C6: Das C6-Image](C6-de.md#das-c6-image)).
Darunter `2s HALTEN ZUM C6-FUNK-UPDATE`, oder `2s HALTEN:
C6-FUNK NEU INSTALLIEREN`, solange der C6 Version und Build des Release
meldet. Im Start nach einem Ausfall der C6-Verbindung, mit Bluetooth aus,
steht die Zeile in der Schrift 8 x 16 mit
`Bluetooth ist aus, der C6 startete nicht: Starte das Panel neu.` darunter
([Der Funk über den ESP32-C6: Fehler](C6-de.md#fehler)). Das Halten holt zuerst das Image, solange es nicht im
Speicher ist ([Geräte-Images](#geräte-images)); die Taste zeigt dann
`DOWNLOAD 43%`, `DATEI WIRD GEPRÜFT` oder `SD-KARTE WIRD GELESEN`, und das
Update startet, sobald das Image seine Prüfungen bestanden hat. Während das Update
läuft, zeigt die Taste `C6-UPDATE 37%`, den Anteil des Images, den der C6
angenommen hat. Die Schritte, ihre Grenzen und wie jeder endet, stehen in
[Der Funk über den ESP32-C6: Die Firmware des C6](C6-de.md#die-firmware-des-c6).

![Die Zeile C6-FUNK mit dem C6 im Auslieferungszustand](img/de/updates-c6.png)

Das Halten ist nur aktiv, wenn keiner der Gründe unten zutrifft. Sonst ist
es grau, und ein Tippen darauf zeigt den ersten Grund im Alarmband:

| Band | Bedingung |
| --- | --- |
| `Das C6-Funk-Update läuft.` | Ein Update läuft, oder sein Image ist unterwegs. |
| `Der C6-Funk hat nicht geantwortet. Starte das Panel neu.` | Die Verbindung zum C6 ist seit dem Panel-Start ausgefallen; der C6 wird im Reset gehalten. |
| `ZU WENIG INTERNER RAM für die Verbindung zum C6-Funk. Starte das Panel neu.` | Der Start der Verbindung scheiterte mit weniger als 4.096 Bytes DMA-fähigem internem RAM in einem Block; die Zeile zeigt `C6-Funk: ZU WENIG INTERNER RAM.` und Schritt 3 von UPDATES `ZU WENIG RAM`. |
| `Das C6-Update erfordert SAFE.` | ARMED, oder ein ARM wartet. |
| `Das C6-Update benötigt: Netzteilausgang aus.` | Der Netzteilausgang oder PROG 5V ist an oder schaltet ein; die Zeile nennt, was von beiden. |
| `Das C6-Update wartet: Ein Lauf wird aufgezeichnet. Beende ihn zuerst.` | Ein Log-Lauf ist offen. |
| `Das C6-Update wartet: Eine Platinenzeichnung wird geladen oder gespeichert.` | Eine Platinenzeichnung wird geholt oder behalten. |
| `Das C6-Update wartet auf das Ende des IOmcu-Updates.` | Das IOmcu-Update läuft. |
| `Das C6-Update wartet: Die Installation der Panel-Firmware läuft.` | Download oder Installation des Panels laufen. |
| `Das C6-Update wartet, bis WLAN aus ist: Warte oder tippe auf WI-FI auf WLAN AUS.` | Eine Prüfung, ein Download oder WI-FI hat den Funk an. |
| `Das C6-Update wartet: Bluetooth startet.` | Die Start-Task `blestart` von Bluetooth LE läuft. |
| `Das C6-Update wartet auf das Ende des Funkgeräte-Updates.` | Das Update eines Dial läuft oder wurde angefordert ([Das Dial](#das-dial)). |
| `C6-Update erst ohne Programmierung: Tippe dort auf VERLASSEN, bei ESC WIRE auf PIN ZURÜCK.` | Eine KST-, Hitec- oder ESC-Programmierung belegt einen Port, oder eine Sitzung startet. |
| `Das C6-Update wartet auf die letzte Antwort des C6-Funks.` | Ein Schritt eines beendeten Updates ist aus seinem Aufruf noch nicht zurück. |
| `C6-Funk aktualisiert. Neustart, sobald SAFE und alle Ausgänge aus sind.` | Das Update endete erfolgreich, und der Neustart des Panels steht an: frühestens 3s nach dem Ende, und nur bei einem Prüfstand in SAFE mit allen Ausgängen aus. |

Ein C6, der keine Version meldet, wie der ausgelieferte, bekommt das Update
angeboten. Ein C6, der die Version des Release meldet, bekommt die
Neuinstallation angeboten: Images einer esp_hosted-Version mit anderen
Einstellungen melden dieselbe Version, etwa eines mit 3
Bluetooth-LE-Verbindungen und eines mit 5 ([Der Funk über den ESP32-C6: Das
C6-Image](C6-de.md#das-c6-image)). Das
Alarmband sagt, wie ein Update endete:

| Alarm | Bedeutung |
| --- | --- |
| `C6-Funk auf 2.13.0 aktualisiert. Das Panel startet neu.` | Grün. Der C6 hat das Image angenommen und geprüft; das Panel startet 3s später neu, und der Update-Lauf geht danach weiter ([Nach einem Neustart](#nach-einem-neustart)). |
| `C6-Funk auf 2.13.0 aktualisiert. Neustart, sobald SAFE und alle Ausgänge aus sind.` | Der Neustart wartet: Der Prüfstand ist ARMED, ein Ausgang ist an oder eine Programmierung belegt einen Port ([Der ESP32-C6-Funk](C6-de.md)). |
| `Der C6-Funk nimmt kein Update über SDIO an. Flashe ihn über Header H4.` | Der Beginn-Aufruf ist fehlgeschlagen oder abgelaufen: die Firmware des C6 hat kein Update über SDIO ([Der Funk über den ESP32-C6: Wiederherstellung über Header H4](C6-de.md#wiederherstellung-über-header-h4)). |
| `Der C6-Funk antwortet nicht, WLAN ist aus. Starte das Panel neu.` | Die Verbindung zum C6 ist ausgefallen. |
| `C6-Update abgebrochen: <Grund>. Vorherige Firmware läuft.` | Ein Schreiben, die Prüfung im C6 oder das Aktivieren ist fehlgeschlagen (`Schreiben gescheitert, neu versuchen`, `kam beschädigt an, neu versuchen`, `startete nicht, neu versuchen`), oder ein Schritt blieb über seine Grenze ohne Antwort (`keine Antwort`). |

Vom Start des Updates bis zum Neustart wird ARM mit `ARMED gesperrt: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` abgelehnt, AUSGANG EIN von SUPPLY mit `Netzteil bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.`, PROG 5V EIN mit `PROG 5V bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` und der Start einer
Programmierung mit `Programmierung nicht gestartet: Das C6-Funk-Update läuft. Warte, bis es fertig ist.`. Das WLAN startet nicht, und Installation des Panels, GitHub-Prüfung
und IOmcu-Update warten.

### Die Funkgeräte

Der Eintrag FUNKGERÄTE auf EINZELNE UPDATES zählt die Geräte:
`Verbunden: 1 von 3. Andere Version: 0.` nennt die Geräte, die eine
Version gemeldet haben, und die, deren Zeile eine andere als die
Version des Release anbietet. Ein Tippen auf `FIRMWARE DER FUNKGERÄTE`
öffnet die Seite; während ein Update läuft, zeigt die Taste die
Beschriftung dieser Zeile.

![Der Eintrag FUNKGERÄTE, während das Dial nach seinem Druck fragt](img/de/updates-dial.png)

Die Seite bedeckt EINZELNE UPDATES. Sie hat eine Zeile je Gerät, bei
y 24, 104 und 184 im Körper: DIAL-FIRMWARE, LEISTUNGSMODUL-FIRMWARE
(ANZEIGEMODUL-FIRMWARE, 1.85-MODUL-FIRMWARE oder 1.69-MODUL-FIRMWARE, solange das gebundene Leistungsmodul dieses
Board ist) und AUSWUCHTMODUL-FIRMWARE, darunter bei y 264 die
Zeile DRUCKERDATEIEN ([Druckerdateien](Printers-de.md#druckerdateien-eines-release)). Überschrift und
Zeile nehmen 496px ab x 16 ein, das Halten 480 x 56px ab x 528. Ein Hinweis unter den Zeilen sagt, wie
ein Gerät ein Update annimmt. `ZURÜCK` im rechten Platz der Fußleiste und
das Home-Tag schließen die Seite und zeigen wieder EINZELNE UPDATES; das
Verlassen von UPDATES schließt beide. Es läuft ein Update zur Zeit: Solange eines läuft, ist das
Halten der anderen Zeilen grau.

![Die Seite der Funkgeräte](img/de/updates-devices.png)

| Bedienelement | Wirkung |
| --- | --- |
| `2s HALTEN ZUM DIAL-UPDATE` | Holt das Image des M5Stack Dial aus dem Release, das das Panel ausführt, und sendet es über Bluetooth LE an das verbundene Dial ([Das Dial](#das-dial), [Geräte-Images](#geräte-images)). |
| `2s HALTEN: DIAL-FIRMWARE NEU INSTALLIEREN` | Dasselbe, solange das Dial die Version des Release meldet. |
| `2s HALTEN ZUM LEISTUNGSMODUL-UPDATE` | Holt das Image des Leistungsmoduls aus dem Release und sendet es an das gebundene Leistungsmodul: das des C6-Moduls oder das des Anzeigemoduls auf dem ES3C28P ([Die Sensormodule](#die-sensormodule)). |
| `2s HALTEN: LEISTUNGSMODUL NEU INSTALLIEREN` | Dasselbe, solange das Modul die Version des Release meldet. |
| `2s HALTEN ZUM AUSWUCHTMODUL-UPDATE` | Holt das Image des Auswuchtmoduls aus dem Release und sendet es an das gebundene Auswuchtmodul. |
| `2s HALTEN: AUSWUCHTMODUL NEU INSTALLIEREN` | Dasselbe, solange das Modul die Version des Release meldet. |
| `2s HALTEN: UPDATE VON DER SD-KARTE` | Auf jeder der Zeilen oben, nach einem fehlgeschlagenen Download oder ohne Heimnetz: liest das Image von der SD-Karte ([Geräte-Images](#geräte-images)). |
| `2s HALTEN: DRUCKERDATEIEN LADEN` | Holt die Druckerdateien des Release, das das Panel ausführt, und schreibt sie auf die SD-Karte ([Druckerdateien](Printers-de.md#druckerdateien-eines-release)). |
| `UPDATE ABBRECHEN` | Im mittleren Platz der Fußleiste, solange ein Update läuft; ein einfaches Tippen. Vor END beendet es das Update: Das Gerät verwirft, was es angenommen hat, und behält seine Firmware, und das Band zeigt `<Gerät>-Update abgebrochen: auf UPDATES abgebrochen. Vorherige Firmware läuft.` Ab END installiert das Gerät, was kommt: Die Taste ist grau, ein Tippen zeigt `Das Gerät installiert das Update und hält jetzt nicht an: Warte auf das Ergebnis.` im Band, und das Ergebnis folgt wie ohne das Tippen. |
| `ZURÜCK` | Schließt die Seite: EINZELNE UPDATES erscheint wieder. |

### Das Dial

Die Zeile DIAL-FIRMWARE zeigt die Firmware des M5Stack Dial:
`Dial: 0.24.0. Release: 0.24.1.`, die Version, die INFO des verbundenen
Dial genannt hat, oder `nicht verbunden`, und die Version des Release, das
das Panel ausführt. Daneben `2s HALTEN ZUM
DIAL-UPDATE`, oder `2s HALTEN: DIAL-FIRMWARE NEU INSTALLIEREN`, solange
das Dial diese Version meldet. Das INFO des Dial nennt keinen Release
Candidate: Ein Dial auf einem liest sich wie das finale Release, und jeder
rc seines MAJOR.MINOR.PATCH zählt als die Version, die es ausführt. Das Dial und sein Update stehen
in [Das M5Stack Dial: Update über Bluetooth
LE](Dial-de.md#update-über-bluetooth-le).

Während das Update läuft, zeigt die Taste nacheinander:

| Taste | Schritt |
| --- | --- |
| `DOWNLOAD 43%`, `DATEI WIRD GEPRÜFT`, `SD-KARTE WIRD GELESEN` | das Image des Dial ist unterwegs ([Geräte-Images](#geräte-images)) |
| `DIAL-UPDATE: VERBINDET` | Der Knopf-Link des Dial endet, und das Update verbindet sich mit dem gebundenen Dial |
| `AM DIAL DRÜCKEN ZUM ANNEHMEN: 27s`, auf einem Guition K518 `AM DIAL TIPPEN ZUM ANNEHMEN: 27s` | Das Dial hat BEGIN angenommen und fragt nach einem Druck seiner Bildschirmtaste, das K518 nach einem Tippen auf sein Glas; die Sekunden sind die des Dial |
| `DIAL-UPDATE 37%` | der Anteil des Images, den das Dial angenommen hat |

Das Band sagt `Drücke innerhalb von 30s die Taste am Dial, um das Update
anzunehmen.`, wenn das Dial fragt. Das Halten ist nur aktiv, wenn keiner
der Gründe unten zutrifft. Sonst ist es grau, und ein Tippen darauf zeigt
den ersten Grund im Alarmband:

| Band | Bedingung |
| --- | --- |
| `Das Geräte-Update läuft.` | Ein Update läuft oder wurde angefordert. |
| `Das Geräte-Update erfordert SAFE.` | ARMED, oder ein ARM wartet. |
| `Das Geräte-Update wartet auf das Ende des anderen Updates.` | Das Update des C6 oder des IOmcu, oder Download oder Installation des Panels laufen. |
| `Verbinde das Gerät zuerst auf WIRELESS.` | Kein Dial ist verbunden, oder seine INFO ist noch nicht gekommen. |
| `Die Firmware dieses K518 liest kein Tippen: Flashe es einmal über USB.` | Das verbundene Dial ist ein Guition K518 mit einer Version unter 0.24.1; seine Zeile zeigt `K518: 0.24.0. Einmal über USB flashen.`, sein Schritt `NUR USB` ([Das Update des K518](Dial-de.md#das-update-des-k518)). |

Das Alarmband sagt, wie ein Update endete:

| Alarm | Bedeutung |
| --- | --- |
| `Dial auf 0.24.1 aktualisiert. Verbindet sich von selbst neu.` | Grün. Das Dial hat das Image angenommen, geprüft und installiert und startet neu; sein Knopf-Link verbindet sich wieder aus den Werten von SETUP. |
| `Dial-Update abgebrochen: <Grund>. Vorherige Firmware läuft.` | Das Update endete ohne Installation. |
| `Dial hat sich nach dem Update nicht gemeldet. Prüfe seine Version auf UPDATES.` | Der Link brach nach END ab, oder DONE kam nicht in 15s, und kein Dial hat innerhalb von 60s seine Version gemeldet. |

Bricht der Link nach END ab, kann das Dial gerade installieren: Das Panel
wartet bis zu 60s auf die Version des Dial, nur vom Dial gelesen. Startet
in diesen 60s das Update eines anderen Geräts, meldet es zuerst das
Warten: die Version des Dial, wenn es sie gemeldet hat, sonst `Dial hat
sich nach dem Update nicht gemeldet. Prüfe seine Version auf UPDATES.` Die Version des Images wird als
erledigt gemeldet, eine andere Version als abgebrochen, `Verbindung
verloren`.

| Grund | Ursache |
| --- | --- |
| `keine Verbindung: hole es näher` | keine Verbindung zum Dial innerhalb von 30s |
| `kein Update-Dienst, per USB flashen` | das Dial hat sich ohne den Update-Dienst verbunden: Seine Firmware ist älter als das Update über Bluetooth LE und wird einmal über USB geflasht ([Dial, Flashen über USB](Dial-de.md#flashen-über-usb)) |
| `Verbindung verloren: hole es näher` | der Link endete während der Übertragung |
| `keine Antwort` | das Dial hat einen Schritt nicht innerhalb seiner Grenze oder 3 Abfragen in Folge nicht beantwortet, oder das Dial sah 10s kein Schreiben |
| `Schreiben abgelehnt, neu versuchen` | der Host-Stack hat ein Schreiben abgelehnt |
| `stand 30s still, versuche es neu` | das Dial hat geantwortet, aber sein nächster Offset hat sich 30s nicht bewegt |
| `auf UPDATES abgebrochen` | `UPDATE ABBRECHEN` vor END |
| `Prüfstand nicht SAFE, erst DISARM` | ARMED, oder ein ARM wartete, als das Update starten sollte |
| `Image für ein anderes Gerät` | das Dial hat die Art abgelehnt |
| `Image zu groß, Update über USB` | das Dial hat die Größe abgelehnt |
| `es läuft schon diese Version` | das Dial läuft mit der Version, und das Halten war keine Neuinstallation |
| `nicht in 30s angenommen, nochmal` | kein Druck am Dial |
| `dort abgelehnt: halte sonst neu` | das Halten von 1s am Dial |
| `beschädigt angekommen, nochmal` | der SHA-256 dessen, was das Dial geschrieben hat, weicht ab |
| `sein Flash versagte, neu versuchen` | der Slot des Dial ließ sich nicht öffnen, nicht beschreiben oder nicht zum Boot-Slot machen |
| `Image abgelehnt, Update über USB` | die Image-Prüfung von ESP-IDF auf dem Dial hat es abgelehnt |
| `Fehler 6` | ein anderer Code des Dial, etwa 6 für ein Schreiben außer der Reihe ([protocols/bleota](https://github.com/subtilitas/rcbench/blob/main/protocols/bleota/README.md)) |

Während das Update läuft, wird ARM mit `ARMED gesperrt: Ein Funkgerät wird aktualisiert. Warte, bis es fertig ist.` abgelehnt, und das Update des C6 wartet. AUSGANG EIN des
Netzteils, PROG 5V EIN und der Start einer Programmierung werden mit einem
Alarm abgelehnt, der das Update nennt, zum Beispiel `Netzteil bleibt aus: Das Dial-Update läuft. Warte, bis es fertig ist.`. Download und
Installation der Panel-Firmware warten ebenfalls, mit `Wartet auf das Ende
des Funkgeräte-Updates.`: Ihr Neustart würde die Übertragung abbrechen, und
das Gerät verwirft ein halbes Image. Der Knopf
steuert das Panel vom Halten an nicht, bis sich sein Link wieder verbindet;
diese Lücke ist kein Verlustfehler. Die Dauer der Übertragung ist nicht
gemessen.

### Die Sensormodule

Die Zeilen LEISTUNGSMODUL-FIRMWARE und AUSWUCHTMODUL-FIRMWARE zeigen die
Firmware eines Moduls: `Modul: 0.23.18. Release: 0.24.1-rc8.`, die
Version, die das STATUS-Paket des Moduls auf der laufenden Verbindung
genannt hat, oder `nicht verbunden`, und die Version des Release, das
das Panel ausführt. Eine Zeile, die breiter als ihre 496px ist, steht in
der Schrift 8 x 16.

Ein Modul nennt seinen Release Candidate ab 0.24.1-rc8, als `-rcN` hinter
seiner Version. Ein älteres Modul auf einem Release Candidate nennt nur
MAJOR.MINOR.PATCH, wie ein finales Release. Ein anderes MAJOR.MINOR.PATCH
als das des Release aktualisiert immer. Bei demselben entscheidet der rc,
für das Halten, für `Andere Version` und für den Schritt auf UPDATES:

| Das Modul nennt | Das Release ist | Das Halten |
| --- | --- | --- |
| einen rc | derselbe rc | installiert neu |
| einen rc | ein anderer rc oder das finale Release | aktualisiert |
| keinen rc | ein rc | aktualisiert: Das Modul führt das finale Release aus oder einen rc, den es nicht nennt |
| keinen rc | das finale Release | installiert neu: Ein Modul auf einem rc, den es nicht nennt, liest sich wie eines auf dem finalen Release |

Die Images der beiden Rollen
unterscheiden sich: Die Zeile des Leistungsmoduls sendet das
Leistungs-Image, die des Auswuchtmoduls das Auswucht-Image, und ein
Modul lehnt ein Image einer anderen Update-Art ab. Ein C6-Modul, das in
die andere Rolle gewechselt ist, behält sein Image: Nennt sein CONFIG
seine Update-Art (Bits 4-7), sendet jede der beiden Zeilen das Image
dieser Art. Ein Modul, das vor der Art gebaut ist, nennt 0 und bekommt
das Image seiner Zeile. Die Art ist ab dem ersten CONFIG des Moduls nach
dem Verbinden bekannt (höchstens zweimal erfragt, je 2000ms) und bleibt
über das Halten des Updates bestehen; eine andere Adresse löscht sie. Die Module und ihr Update
stehen in [Die Sensormodule: Update über Bluetooth
LE](Nodes-de.md#update-über-bluetooth-le).

Die Zeile des Leistungsmoduls sendet das Image des Boards, das INFO des
Moduls nennt (Feld `board`): `rcbench-node-pwr-<Version>.bin` für den
ESP32-C6-Zero (Board 1), `rcbench-node-display-<Version>.bin` für das
Anzeigemodul ES3C28P (Board 2), `rcbench-node-ws185-<Version>.bin` für
das Waveshare ESP32-S3-Touch-LCD-1.85 (Board 3) und
`rcbench-node-ws169-<Version>.bin` für das Waveshare
ESP32-S3-Touch-LCD-1.69 (Board 5). Die Zeile nennt das Board des Image, das sie sendet:

| Image | Überschrift | Schritt und Halten | Band |
| --- | --- | --- | --- |
| `rcbench-node-pwr-<Version>.bin` | `LEISTUNGSMODUL-FIRMWARE` | `LEISTUNGSMODUL` | `Leistungsmodul` |
| `rcbench-node-display-<Version>.bin` | `ANZEIGEMODUL-FIRMWARE` | `ANZEIGEMODUL` | `Anzeigemodul` |
| `rcbench-node-ws185-<Version>.bin` | `1.85-MODUL-FIRMWARE` | `1.85-MODUL` | `1.85-Modul` |
| `rcbench-node-ws169-<Version>.bin` | `1.69-MODUL-FIRMWARE` | `1.69-MODUL` | `1.69-Modul` |

Die Konsole des Panels nennt dieselben Boards auf Englisch. Das
Halten und sein Fortschritt nennen das Board wie die Überschrift:
`2s HALTEN ZUM ANZEIGEMODUL-UPDATE`, `2s HALTEN: 1.85-MODUL NEU
INSTALLIEREN`, `ANZEIGEMODUL-UPDATE 37%`. Die BOOT-Frage ist die des
Leistungsmoduls (IO0 am Anzeigemodul). Vor dem ersten Byte hält das Panel das
Image gegen Chip und Update-Art dieses Boards; passt es nicht, endet das
Update mit `Anzeigemodul-Update abgebrochen: Image für eine andere
Platine. Vorherige Firmware läuft.` Ein Board, für das es kein Image
gibt, darunter das eingestellte C6-1.47 (Board 4), zeigt `KEINE FIRMWARE`, und ein Tippen auf das Halten sagt `Dieses Release hat keine Firmware für dieses Gerät: Suche nach einem neueren.`

![Die Seite, während das Leistungsmodul nach seiner BOOT-Taste fragt](img/de/updates-node.png)

Während das Update eines Moduls läuft, zeigt sein Halten nacheinander:

| Taste | Schritt |
| --- | --- |
| `LEISTUNGSMODUL-UPDATE: VERBINDET` | Der eigene Link des Moduls endet, und das Update verbindet sich mit dem gebundenen Modul |
| `BOOT AM MODUL 1s HALTEN: 27s` | Das Modul hat BEGIN angenommen und wartet auf seine BOOT-Taste (GPIO9), 1s gehalten; die Sekunden sind die des Moduls |
| `LEISTUNGSMODUL-UPDATE 37%` | der Anteil des Images, den das Modul angenommen hat |

Die Zeile des Auswuchtmoduls zeigt `AUSWUCHTMODUL-UPDATE: VERBINDET` und
`AUSWUCHTMODUL-UPDATE 37%`. Das Band sagt `Halte innerhalb von 30s die
BOOT-Taste am Modul 1s, um das Update anzunehmen.`, wenn das Modul
fragt. Die Gründe des grauen Haltens sind die des Dial
([Das Dial](#das-dial)); `Verbinde das Gerät zuerst auf WIRELESS.` steht,
bis das Modul verbunden ist, seine INFO angenommen ist und sein erstes
STATUS-Paket auf der Verbindung seine Version genannt hat. Ein
Modul-Image, das seine Prüfung nicht besteht, ist keine Anwendung des
Chips des Moduls (ESP32-C6, für das Anzeigemodul ESP32-S3) und des
Projekts `rcbench-node` mit der Rolle dieses Moduls, ist größer als der Slot des Moduls von 1.572.864 Bytes, oder
sein angehängter SHA-256 weicht ab.

Vom Halten bis zum Ende hält der eigene Client des Moduls seinen Link
beendet, wie es AUS beim Modul tut; SETUP > WIRELESS zeigt das Modul
währenddessen AUS. Dieses Ende zählt als kein Verlust: Das Band zeigt
kein `LEISTUNGSMODUL VERLOREN: SCHALTE ES EIN ODER HOLE ES NÄHER`, und die Verbindung, die nach dem Update
zurückkommt, zeigt ebenfalls keinen Verlust. Die Messwerte eines
Leistungsmoduls und die Messungen eines Auswuchtmoduls ruhen vom Halten
an, bis das Modul zurück ist. Endet das Update, verbindet sich der Client
des Moduls wieder aus den Werten von SETUP, und die Version der Zeile
kommt aus dem ersten STATUS-Paket auf der neuen Verbindung.

Die Zeilen des Alarmbands nennen das Modul: `Leistungsmodul auf 0.24.1-rc8
aktualisiert. Verbindet sich von selbst neu.`, `Auswuchtmodul-Update
abgebrochen: <Grund>. Vorherige Firmware läuft.`, `Leistungsmodul hat
sich nach dem Update nicht gemeldet. Prüfe seine Version auf UPDATES.` Die
Gründe sind die des Dial; `nicht in 30s angenommen, nochmal` heißt, BOOT
wurde am Modul nicht 1s gehalten, und `dort abgelehnt: halte sonst neu` kommt nicht
vor, da ein Modul keine Ablehnungstaste hat.

### Die Erinnerung

![Die Erinnerung](img/de/upd-remind.png)

Die Erinnerung ist ein Kasten von 860 x 480px mit ihren Zeilen in der
Schrift 12 x 24px. JETZT NICHT und NICHT MEHR ERINNERN sind 398 x 56px
nebeneinander; das Halten ist 812 x 64px darunter.

Mit Erinnerung beim Start an und einem gespeicherten Heimnetz sucht das
Panel einmal nach jedem Start. Die Suche wartet auf einen Moment, den der
Prüfstand erlaubt: Splash vorbei, Prüfstand SAFE, Netzteilausgang und PROG 5V aus, kein
offener Aufzeichnungslauf, WI-FI geschlossen und kein Update des
IOmcu angeboten oder im Gang. Sind diese Bedingungen in den ersten 10min nach dem Start nicht erfüllt,
entfällt die Suche für diesen Start.

Findet die Suche ein neueres Release, erscheint die Erinnerung im Menü
(OVERVIEW). Sie wartet, solange der Prüfstand ARMED ist, ARM angefordert
ist, der Netzteilausgang oder PROG 5V eingeschaltet ist oder das IOmcu-Update angeboten
wird oder läuft. Sobald diese Hindernisse
entfallen und das Menü zu sehen ist, öffnet sie sich.

| Bedienelement | Wirkung |
| --- | --- |
| `JETZT NICHT` | Schließt die Erinnerung bis zum nächsten Start des Panels. Verlassen über das Home-Feld wirkt genauso. |
| `NICHT MEHR ERINNERN` | Schaltet Erinnerung beim Start aus und fordert das Speichern an, das im nächsten Moment geschieht, in dem die Einstellungen geschrieben werden dürfen ([Werte behalten](#werte-behalten)). Die OPTIONEN von UPDATES schalten sie wieder ein. |
| `2s HALTEN: LADEN & INSTALLIEREN` | Dasselbe Halten wie auf UPDATES. |

Findet die Suche beim Start kein neueres Release oder scheitert sie, zeigt
sie nichts. Ihr Ergebnis steht auf UPDATES.

### Der Download

Das Halten für 2s bestätigt Download und Installation. Nach dem Download
folgt keine weitere Rückfrage. Das Panel verbindet sich innerhalb von 30s mit dem Heimnetz
und lädt dann drei Dateien des Release-Tags über HTTPS, `SHA256SUMS`,
`rcbench-panel-p4-v0.23.0.bin` und dessen Signatur
`rcbench-panel-p4-v0.23.0.bin.sig`. GitHub beantwortet jede mit einem Redirect zu
seinem Datei-Host; das Panel folgt höchstens 3 Redirects und nur zu
`github.com`, `release-assets.githubusercontent.com` und
`objects.githubusercontent.com`. Dann:

1. `SHA256SUMS` hat höchstens 4096 Bytes und genau eine Zeile für den
   Dateinamen des Images.
2. Das Image kündigt seine Größe an, bevor ein Byte behalten wird. Ein Image
   ohne Größe, mit 0 Bytes oder größer als der Slot (8.126.464 Bytes) wird
   abgelehnt. Das Image liegt im PSRAM (Pseudo-Static Random-Access Memory).
3. Der SHA-256 (Secure Hash Algorithm, 256 Bit) des Images muss mit seinem
   Eintrag in `SHA256SUMS` übereinstimmen.
4. Das Image muss alle Prüfungen für hochgeladene Images bestehen
   ([Installieren](#installieren-panel-update)) und die Version des Releases nennen.
5. Das Panel lädt die Signatur des Images, `rcbench-panel-p4-v0.23.0.bin.sig`,
   nach denselben Regeln und prüft sie ([Die Release-Signatur](#die-release-signatur)).
   Ein HTTP-Status außer 200 heißt keine Signatur, ein Inhalt außerhalb von 8
   bis 72 Bytes eine Signatur, die nicht passt; der Download geht in beiden
   Fällen zur Installation weiter. Eine abgebrochene Verbindung, STOP oder das
   Zeitbudget beenden den Download.

Erst danach beginnt dieselbe Installation wie nach der Bestätigung am
Panel: WLAN vollständig aus, Schreiben, Neustart, Versuchsstart. Zwischen
dem Halten und dem eigentlichen Schreiben bleibt der Flash unverändert.

![Der Download](img/de/panel-download.png)

| Schritt | Zu sehen, solange |
| --- | --- |
| `Verbindung mit Workshop 2.4 wird aufgebaut` | Verbinden und Adresse laufen |
| `SHA256SUMS wird gelesen.` | die erste Datei kommt |
| `Firmware wird heruntergeladen.` | das Image kommt; der Balken und `720896 von 1843200 Bytes (39%)` zählen es |
| `SHA-256-Prüfsumme und Firmware werden geprüft.` | die Prüfungen laufen |

ABBRECHEN beendet den Download. Er endet auch bei STOP, bei ARMED, beim
Einschalten des Netzteilausgangs oder von PROG 5V, beim Beginn eines Aufzeichnungslaufs,
beim Laden einer Platinenzeichnung oder 180s nach dem Halten. Der laufende
Build bleibt erhalten. SCHLIESSEN führt zu UPDATES zurück oder zum Menü,
wenn die Installation aus der Erinnerung gestartet wurde.

![Ein abgebrochener Download](img/de/panel-download-failed.png)

| Zeile | Bedeutung |
| --- | --- |
| `Die Prüfsummen des Release sind nicht lesbar: Versuche es später.` | `SHA256SUMS` fehlt (`HTTP-Status 404.`), ist über 4096 Bytes groß, `Eine Prüfsummenzeile hat ein ungültiges Format.`, `Kein Prüfsummeneintrag für diese Firmware.` oder `Zwei Prüfsummeneinträge für diese Firmware.` |
| `Der Download ist beschädigt (SHA-256). Lade ihn neu.` | Das Image ist nicht das, das das Release nennt. |
| `Die Firmware bestand die Prüfungen des Panels nicht: Lade sie neu.` | Eine der Prüfungen des Image lehnte es ab. |
| `GitHub lehnte die Anfrage ab (HTTP 404): Versuche es später.` | Eine Antwort auf das Image, die weder die Datei noch ein Redirect ist. |
| `GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` | `Mehr als 3 Weiterleitungen.`, `GitHub schickte das Panel zu einer Adresse, der es nicht traut.`, `Die Adresse ist zu lang.` (ein `Location` über 2048 Bytes), `Die Antwort enthält keine Größenangabe.`, `Die Antwort ist leer.`, `Der Download ist zu groß für das Panel.`, `Weniger Daten als angekündigt empfangen.`, `Die Firmware-Datei nennt eine andere Version.` |
| `Zu wenig Speicher für die Firmware: Starte das Panel neu.` | Der PSRAM hatte keinen Platz für die angekündigte Größe. |
| `Keine Antwort in 30s. Prüfe die Internetverbindung, versuche es neu.`, `Keine Antwort in 180s. Prüfe die Internetverbindung, versuche es neu.` | Die 30s des Verbindens oder die 180s des Downloads sind abgelaufen. |

Aktuelle Einschränkungen:

- Wie lange Suche und Download in einem echten Netz dauern, ist nicht
  gemessen.
- Die Gültigkeitszeiträume der Zertifikate werden nicht geprüft: mbedTLS ist ohne seine
  Ablaufprüfung gebaut (`CONFIG_MBEDTLS_HAVE_TIME_DATE` aus, die Vorgabe von
  ESP-IDF).
- Ein Release, dessen Dateien nicht `rcbench-panel-p4-vX.Y.Z.bin` und
  `SHA256SUMS` heißen, lässt sich nicht laden.

## Outputs

Öffne OUTPUTS über die Kachel unter SETUP, die Zeile ZIEL auf MOTOR & ESC, den
ersten Eintrag der PORT-Liste von SERVO, solange kein Pin als SERVO PWM gebunden
ist, oder `OUTPUTS ÖFFNEN` auf der Registerkarte ZUORDNEN von RECEIVER. Das Home-Feld führt zum Ausgangsbildschirm zurück.
Bei geöffneter Protokollliste schließt es zunächst die Liste ohne Auswahl;
OUTPUTS bleibt geöffnet. Der Bildschirm zeigt die an IOmcu-Pins gebundenen
Protokolle, ihre Pins und die Programmierports. Von SETUP aus öffnet der Bildschirm auf der
[Übersicht](#die-übersicht-aus): AUS gewählt, jeder gebundene Pin mit seinem
Protokoll benannt, und kein Pin änderbar, bis ein Protokoll gewählt ist. Von
einer Zeile ZIEL aus zeigt er das von diesem Prüfstand angesteuerte Ziel:

| Geöffnet von | Öffnet auf |
| --- | --- |
| der Kachel OUTPUTS auf SETUP | der Übersicht, AUS |
| der Zeile ZIEL von MOTOR & ESC | dem Protokoll, an das die Gas-Pins gebunden sind; dem Eintrag PROG-PORT eines DShot-Ports ohne Pin daneben; der Übersicht, solange sie an mehrere gebunden sind (`GEMISCHT`), zwei Ports das Gas treiben oder keines bekannt ist |
| der PORT-Liste von SERVO, ZUORDNEN von RECEIVER | SERVO PWM |

![Outputs](img/de/outputs.png)

Eine Bindung hat zwei mögliche Ansichten. Für Platinen mit Zeichnung oder
Form erscheint [die Platinenansicht](#die-platinenansicht); die Pins werden
direkt an der dargestellten Platine gewählt. Platinen ohne diese Angaben
und der [rbmod-Carrier](#auf-dem-rbmod-carrier) verwenden
[die Rasteransicht](#die-rasteransicht).

Du wählst zuerst ein Protokoll und dann dessen Pins. Das entspricht der
Verkabelung nach Geräteart, etwa vier Servokabel und anschließend ein ESC
(Electronic Speed Controller). Mehrere Protokolle können gleichzeitig
gebunden sein; jeder Pin gehört höchstens einem davon.

Jeder angehakte Pin belegt einen Slot auf der [OUTPUTS-Page](Link-de.md#page-map).
Die Slots folgen über alle Protokolle hinweg der Pin-Reihenfolge, mit Kanälen
ab null. Der niedrigste angehakte Pin ist daher Kanal 0, unabhängig von
Auswahlreihenfolge und Protokoll. Alle Protokolle teilen sich acht Slots
und acht Kanäle. PPM rendert acht Kanäle auf seinem
einen Pin, ein Prüfstand mit PPM hat also für nichts anderes Platz. Es läuft
mit 40Hz und nicht mit den 50Hz der übrigen Pulstreiber: acht Kanäle
brauchen 23.300us Rahmen, und 50Hz geben 20.000.

S.BUS und S.BUS FAST legen einen S.BUS-Rahmen auf einen Pin: die Kanäle 1 bis
8 der Bank als S.BUS-Kanäle 1 bis 8, alle 14.000us (S.BUS, 71Hz) oder alle
7.000us (S.BUS FAST, 143Hz). Wie PPM nehmen sie 8 Kanäle auf einem Pin, mehr
als ein Pin geht also nicht, und neben ihnen lässt sich kein weiterer Pin
belegen, außer COPY-S.BUS-Pins (eine aktuelle Grenze: S.BUS- und PWM-Ausgänge sind nicht gleichzeitig
gebunden). Beide stehen in einer zweiten Spalte der Protokollliste, solange der
IOmcu `LINK_CAP_SBUS_OUT` meldet (Link 4.52,
[S.BUS-Ausgang](Link-de.md#sbus-ausgang)); ein IOmcu ohne sie und das Modul der
Boards 3 und 4 zeigen die 8 Einträge der ersten Spalte. S.BUS trägt nur
Servos: die Rolle Gas wird darauf abgelehnt. Die PROG-PORT-Einträge rücken in
eine dritte Spalte. Die erste Spalte der Liste endet in der 8. Zeile, 8 x 48px.

COPY S.BUS ist die dritte Zeile dieser zweiten Spalte. Sie steht in der Liste,
solange die Auswahl einen S.BUS- oder S.BUS-FAST-Pin hält, sonst nicht. Ein
Pin als COPY S.BUS ist ein PWM-Ausgang mit 50Hz, der den Puls eines Kanals der
S.BUS-Leitung trägt, den Wert, den der Rahmen für diesen Kanal trägt, durch
dieselben Endpunkte und denselben Slew
([PWM-Kopie eines S.BUS-Kanals](Link-de.md#pwm-kopie-eines-sbus-kanals)). Er
rendert keinen eigenen Kanal: Er nimmt einen der 8 Slots und keinen der 8
Kanäle, der S.BUS-Pin und bis zu 7 Kopien füllen also die Page. Das Anhaken
eines Pins öffnet eine Liste mit 9 Zeilen, 48px hoch: CH 1 bis CH 8 in zwei
Reihen zu vier und ENTFERNEN, unter dem Titel `COPY S.BUS  GPIO n`. Ein Tipp
auf CH n schreibt die Belegung mit diesem Kanal; ein Tipp auf den Kanal, den
der Pin hat, schließt die Liste und schreibt nichts; ENTFERNEN löst den Pin. Ein
Kanal, den eine andere Kopie hat, ist abgedunkelt und nimmt keinen Druck an: Das
IOmcu lehnt eine zweite Kopie eines Kanals ab. Ein Druck neben die Liste und
das Home-Tag schließen sie ohne Schreiben. PORT-PWM AUS ist ein Stopp und wirkt
auf seinen Druck, während diese Liste, die Pin-Karte oder die Protokollliste
offen ist: Die Liste schließt, und das Segment nimmt den Druck. Dieselbe Liste öffnet ein Tipp auf
einen angehakten COPY-S.BUS-Pin im Raster und auf eine Taste der Board-Ansicht,
und ihre Zeilen stehen dort in der Liste des Dials. Die Zelle des Pins nennt
`COPY S.BUS CHn`, wo andere Pins ihren Pad nennen, und so auch in den Zellen
anderer Protokolle; das Tag der Taste lautet `COPY`. Nimmst du den S.BUS-Pin
weg, hakst ihn ab oder gibst ihn einem anderen Protokoll, fallen die Kopien weg.
Ist COPY S.BUS gewählt und kein S.BUS-Pin da, lässt sich kein Pin anhaken, und
der Grund lautet `COPY S.BUS BRAUCHT EINEN S.BUS-PIN`.

![Die Kanalliste einer Kopie im Raster](img/de/outputs-grid-copy.png)

![Die Kanalliste einer Kopie auf dem Board](img/de/outputs-copy.png)

SERVO PWM und MOTOR PWM erzeugen denselben Puls mit 50Hz. Sie unterscheiden
sich in der Rolle des Kanals: Ohne Kommando geht ein Servokanal in die Mitte,
ein Motorkanal auf null. Da sich das angeschlossene Gerät nicht am Puls
erkennen lässt, legst du die Rolle mit dem Eintrag fest. Binde einen ESC
als MOTOR PWM und ein Ruder als SERVO PWM. Der Gasregler auf MOTOR & ESC
treibt jeden als Motor gebundenen Kanal — MOTOR PWM und die DShot-Einträge —
und lässt die Servokanäle in Ruhe.

Ein MOTOR-PWM-Kanal sendet 0% Gas als Leerlaufpuls und 100% als Vollgaspuls:
1000us und 2000us ab Werk, einstellbar unter MOTOR & ESC, OPTIONEN, in Schritten
von 10us (Leerlaufpuls 800 bis 1600us, Vollgaspuls 1400 bis 2400us). Die
beiden Einstellungen gelten ausschließlich für als Motor gebundene Kanäle: ein SERVO-PWM-Kanal behält 1000 bis 2000us oder den Bereich, den der
SERVO-Bildschirm für das dort gewählte Servo sendet. Eine Änderung erreicht
den IOmcu 300ms nach der letzten Eingabe, solange der Prüfstand SAFE
ist; eine Änderung in ARMED wartet auf das Schalten auf SAFE.
Nach dem Verbindungsaufbau erhält der IOmcu beide Einstellungen, bevor er
Ausgänge ansteuert. Ist der Prüfstand bereits ARMED, bleibt der IOmcu bis
dahin SAFE. Ein
Leerlaufpuls, der nicht mindestens 100us unter dem Vollgaspuls liegt, wird nicht gesendet, und das
Band zeigt `Nicht gesendet: Leerlaufpuls weniger als 100us unter Vollgaspuls. Senke Leerlaufpuls.`.

Ein ESC, dessen Gasweg an einem Sender kalibriert wurde, nimmt den kürzesten
Puls dieses Senders als null. Einen Leerlaufpuls darüber liest der ESC als Gas,
das nicht ganz unten ist, und der ESC gibt den Motor nicht frei; ein ESC kann dann
schnell piepen. Stelle den Leerlaufpuls auf oder unter den kürzesten Senderpuls und den
Vollgaspuls auf oder über den längsten. Bei einem Sender mit 985 bis 2012us
sind das beispielsweise 980us und 2020us.

Kann das Protokoll keinen weiteren Pin belegen, steht der Grund darunter
in Bernstein: `BENÖTIGT 8 KANÄLE, 4 FREI`, `ALLE 8 SLOTS BELEGT` oder
`SERVO PWM BELEGT 8 PINS`. Der Hinweis erklärt die sonst wie ein Defekt wirkende graue Platine.
Bei PPM wird die gesamte Platine grau, sobald ein anderes Protokoll gebunden ist.

![Acht von acht Slots belegt](img/de/outputs-full.png)

Die acht Protokolle stehen in einer Liste. So lässt sich jedes direkt
wählen, ohne die übrigen schrittweise zu durchlaufen.

![Die Protokollliste](img/de/outputs-protocol.png)

Reservierte Pins bleiben sichtbar und lassen sich nicht anhaken. GPIO 3
trägt den Safety-Heartbeat, GPIO 8 bis GPIO 12 gehören zum CAN-Controller
(Controller Area Network). In der [Rasteransicht](#die-rasteransicht) steht die Funktion
unter dem jeweiligen Namen; in der [Platinenansicht](#die-platinenansicht) trägt das Pad ein
rotes Kreuz und hat keine Taste.
So erscheint ein gesuchter GPIO 10 mit Begründung statt als Lücke. [DShot und die
Output-Treiber](DShot-de.md#welcher-pin) hat die ganze Übersicht.

Der Pin des Programmierports des IOmcu, im Auslieferzustand GPIO 13,
lässt sich ebenfalls nicht anhaken. Das Raster nennt ihn `PROG-PORT`; auf der
Platine ist seine Taste grau mit dem Tag `PORT`, und `PROG-PORT` steht in
der Liste BELEGT:

![GPIO 13 gehört dem Programmierport](img/de/outputs-prog.png)

Eine bereits gespeicherte Bindung behält diesen Pin. Der Programmierport
hat dann keinen Pin; VERBINDEN in der Servoprogrammierung zeigt den Hinweis
für einen Port ohne Pin ([der Port](ServoProgrammer-de.md#der-port)).

Ein Pin, den SETUP > SENSORS oder der Abschnitt PD MINI der SUPPLY-Optionen hält, wird ebenso gezeigt und lässt sich
nicht anhaken: die Zelle im Raster ist rot und durchgestrichen, mit dem Halter
unter ihrem Namen; auf der Platine ist die Taste grau mit dem
[Tag](#die-platinenansicht) des Halters, sein Name steht in BELEGT:

| Halter | Pins | Solange |
|---|---|---|
| `SENSORBUS` | Sensor-SDA und das Sensor-SCL danach, ab Werk GPIO 16 und GPIO 17 | INA228 oder AS5600 EIN ist oder ein INA3221 unter SENSORS bestückt ist |
| `PD MINI` | PD mini TX und PD mini RX | PD mini EIN ist, beide Pins gesetzt, auf zwei Pins |
| `PHASENABGRIFF` | Abgriff-Pin, ab Werk GPIO 22 | Phasenabgriff EIN ist |

Der IOmcu reserviert diese Pins für die jeweiligen Geräte. Solange er
antwortet, zeigen deren Zellen den Stand der zuletzt ausgelesenen oder
nach dem Schreiben bestätigten Page. Lehnt der IOmcu eine Pinänderung ab, bleiben die bisherigen Pins belegt;
die angeforderten bleiben frei. Ein Teil, das der IOmcu abgelehnt
hat, hält nichts: ein Abgriff auf einem ADC-Pin (Analog-Digital-Wandler)
von GPIO 26 bis GPIO 29, ein Abgriff, dessen Pin der IOmcu als abgelehnt
meldet, ein Sensorbus, von dem die Page kein Teil einschaltet, jedes Teil
an einem IOmcu ohne seine Page. Antwortet kein IOmcu, oder vor dem ersten
Lesen einer Page, folgen die Zellen den Einstellungen: Sensor-SDA auf -1
hält nichts, der PD mini mit einem Pin auf -1 auch nicht, ein Abgriff auf
einem ADC-Pin auch nicht, ebenso wenig ein Teil, dessen Zeile SETUP als
nicht übernommen markiert. Nach einer Änderung unter SETUP wird der alte Pin freigegeben und der neue
belegt, sobald die Page ihn bestätigt. Dafür ist kein Neustart nötig. Eine Bindung, die den Pin schon hält, behält ihn, wie gegenüber
dem Programmierport; der IOmcu lehnt dem Teil dann seinen Pin ab, und
SETUP markiert die Zeile.

![Sensorbus, PD mini und Phasenabgriff auf ihren Pins](img/de/outputs-iface.png)

### Der Eintrag PROG-PORT

Die Protokollliste von OUTPUTS endet mit einem Eintrag PROG-PORT je Programmierport,
den der IOmcu meldet: 4 ab Protokoll 4.26, 1 bei einem älteren Build.
Ist die Anzahl unbekannt, weil die Verbindung fehlt oder die Page seit
dem Verbindungsaufbau noch nicht ausgelesen wurde, zeigt die Liste einen
Eintrag für Port 1. Ein IOmcu vor Protokoll 4.13 hat keinen Programmierport;
dann fehlt der Eintrag. Bei mehr als einem heißen die Einträge
`PROG-PORT 1`, `PROG-PORT 2`, `PROG-PORT 3` und `PROG-PORT 4`. Ein Programmierport ist ein Ausgang
eigener Art, kein Slot und kein Protokoll
([Link](Link-de.md#die-programmierports)). Jeder Eintrag hat dieselben
Zeilen:

| Zeile | Was sie zeigt und tut |
| --- | --- |
| PIN | `PIN GPIO 13` und sein Pad, `PIN WÄHLEN` in Amber für einen Port ohne Pin, `GPIO 14 BELEGT: WÄHLE NEU` für einen Pin, den der IOmcu nicht hält, `KEIN PIN BEKANNT` vor dem ersten Lesen. Die Tasten der [Platinenansicht](#die-platinenansicht) setzen ihn; die Zeile nimmt keinen Tipp |
| FUNKTION | ein Auswahlfeld mit dem, was der Pin trägt, solange keine Programmiersitzung ihn hält. Ein Tippen öffnet die Liste über den Zeilen darunter: SERVO PWM, KEINE, und bei einem IOmcu ab Protokoll 4.28 DSHOT150, DSHOT300 und DSHOT600. Ein Tippen auf einen Eintrag erbittet ihn beim IOmcu und schließt die Liste; ein Druck neben die Liste schließt sie und erreicht nichts darunter. Das Feld ist vertieft und matt gezeichnet und nimmt kein Tippen an, solange die Zeile gesperrt ist |
| ÜBERWACHT VON | der INA3221-Kanal, der den Port in SETUP > SENSORS überwacht, `ÜBERWACHT VON INA3221 0x41 CH2`: der niedrigste Kanal mit Shunt auf einem bestückten Baustein; `VON KEINEM STROMKANAL ÜBERWACHT`, solange keiner es tut |
| SERVO-TESTER | OUTPUTS \| PORT n: das Ziel des Testers ([das Ziel](ServoProgrammer-de.md#das-ziel)) |
| PORT-PWM | EIN \| AUS: der Puls des Ports, der das Ziel des Testers ist. EIN nimmt ein Tippen; AUS wirkt beim Aufsetzen, was auch immer andere Finger halten |

In der Platinenansicht stehen die Zeilen links neben der Platine. Ihre
Tasten wählen den Port-Pin. In der Rasteransicht stehen die Zeilen unter
der Liste; die Zellen tragen dieselben Namen wie in der Übersicht, und der
Port-Pin ist hervorgehoben. Keine Zelle lässt sich anhaken: Ohne Zeichnung
ist der Port-Pin hier nicht wählbar.

| Funktion | Der Pin | Pin-Regel |
| --- | --- | --- |
| SERVO PWM | der Servopuls aus dem PWM-Generator, solange der Prüfstand für Servos ARMED ist und PORT-PWM auf dem Port des Testers EIN ist; sonst low | ein PWM-Pin, auf keinem Slice eines PWM-Ausgangs und auf keinem Compare-Register eines anderen SERVO-PWM-Ports |
| KEINE | ein Eingang mit seinem Pull-down; kein Puls | jeder freie Pin der Stiftleiste |
| DSHOT150, DSHOT300, DSHOT600 | einfaches DShot mit 150, 300 oder 600kbit/s, ein Frame alle 1ms, solange der Prüfstand für Gas ARMED ist; sonst kein Frame. MOTOR & ESC treibt ihn ([ZIEL](#ziel-nennt-das-protokoll-und-die-pins)) | jeder freie Pin der Stiftleiste, den ein PIO-Block erreicht; keine Slice-Regel |

Port 1 beginnt als SERVO PWM auf GPIO 13, die Ports 2 bis 4 als KEINE ohne
Pin. Der IOmcu hält Pin und Funktion jedes Ports in seinem Flash mit der
Bindung der Ausgänge, sie gehören also zur Platine, nicht zum Panel. Ein Tipp auf FUNKTION oder eine Taste der Platinenansicht fordert eine
Änderung an. Das Panel schreibt sie bei ruhendem Prüfstand: SAFE, kein Test,
kein Sweep und keine Sitzung der Servoprogrammierung. Die gelbe Zeile zeigt
den Zustand der Anforderung: `DER IOMCU NAHM ES NICHT AN: TIPPE NEU ODER WÄHLE ANDERS`, `IOMCU VERLOREN, NICHTS GESCHRIEBEN: PRÜFE DAS CAN-KABEL` oder was sie aufhält: `WARTET AUF SAFE`, `WARTET: BEENDE SERVOTEST ODER SWEEP`, `WARTET: VERLASSE ZUERST KST AUF SERVO`,
`WARTET: VERLASSE ZUERST HITEC AUF SERVO`, `WARTET: VERLASSE ZUERST DIE ESC-PROGRAMMIERUNG` oder `WARTET, BIS DIE PORTS AUSGELESEN SIND`. `WARTET: AUF SAFE, TEST, SWEEP UND PROGRAMMIERUNG BEENDEN` steht
höchstens einen Steuerungsdurchlauf lang, bis das Panel die Anforderung geprüft hat.
Ist der Port das Ziel des Testers, wird er für den Schreibzugriff
freigegeben: Sein Puls endet, das Ziel wechselt zu den Ausgängen. Danach
übernimmt der Tester den Port erneut.

![Der Eintrag PROG-PORT](img/de/outputs-port.png)

![PROG-PORT 2 als DSHOT300, die Liste FUNKTION offen](img/de/outputs-port-dshot.png)

Der gelbe Hinweis darunter nennt den ersten zutreffenden Grund:

| Zeile | Wann |
| --- | --- |
| `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST` | eine KST- oder Chaservo-Sitzung hält einen Port |
| die Zeile der Bitte | die letzte Bitte für diesen Port wartet, wurde abgelehnt oder ging verloren |
| `PORTS NOCH NICHT AUSGELESEN: WARTE KURZ` | die Seite seit dem Linkaufbau nicht gelesen: FUNKTION nimmt kein Tippen an |
| `ESC BELEGT EINEN PIN: TIPPE DORT AUF ZURÜCK, PIN ZURÜCK` | eine Sitzung über die ESC-Signalleitung hält einen Pin |
| `HITEC BELEGT EINEN PORT: VERLASSE HITEC ZUERST` | eine Hitec-Sitzung hält einen Port |
| `GESPERRT: DISARM ODER WARTE AUF DAS ENDE VON TEST, SWEEP` | ARMED, oder ein Test oder Sweep läuft |
| `SERVO-TESTER STEUERT PROG-PORT n`, auf dem Carrier `J1-n PROG-PORT` | der Tester steuert einen anderen Port, Port n |
| `DER SERVO-TESTER BRAUCHT DIE FUNKTION SERVO PWM` | der Port ist KEINE oder DShot: der Tester nimmt ihn nicht als Ziel |
| `NUR SERVO PWM: AKTUALISIERE DEN IOMCU (0.22.0) FÜR MEHR` | der IOmcu hat keine FUNKTION: jeder Port ist SERVO PWM, und die Zeile nimmt kein Tippen an |
| `SERVO-TESTER STEUERT PROG-PORT n` | der Tester steuert diesen Port, Port n: FUNKTION nimmt kein Tippen an |
| `PORT-PWM: WÄHLE ZUERST AUF SERVO MIT PORT EINEN PROG-PORT` | PORT-PWM auf einem Port, der nicht das Ziel des Testers ist |

![PROG-PORT 2, KEINE, die Bitte wartet](img/de/outputs-port2.png)

Die beiden Tester-Segmente schreiben auf diesem Bildschirm keine Page.
Ihre Einstellungen werden im NVS gespeichert und bei ruhendem Prüfstand
an den IOmcu übertragen. Das Wählen eines Eintrags schreibt nichts;
LETZTER SCHREIBVORGANG wird dort nicht angezeigt.

SERVO PWM und MOTOR PWM laufen auf den PWM-Slices, und der IOmcu lehnt
dort zwei Bindungen ab ([Servo-PWM](DShot-de.md#servo-pwm)). Unter diesen beiden Einträgen wird ein kollidierender Pin grau und ohne
Haken dargestellt, wie ein von einem anderen Protokoll belegter Pin.
Darunter steht der Pin, mit dem er kollidiert.

| Zelle | Zeile nach einem Tippen darauf | Regel |
| --- | --- | --- |
| `SLICE VON GPIO 13` | `GPIO 28: TEILT PWM-SLICE MIT PROG-PORT GPIO 13` | der Pin teilt sich einen Slice mit dem Pin eines SERVO-PWM-Programmierports, solange der Port ihn hält, geprüft gegen jeden Port, den der IOmcu meldet; GPIO 13 und GPIO 28 sind Slice 6. Der Pin eines Ports mit KEINE oder DShot steht unter keiner Slice-Regel |
| `KANAL VON GPIO 0` | `GPIO 16: GLEICHER PWM-KANAL WIE GPIO 0` | der Pin teilt sich ein Compare-Register mit einem als SERVO PWM oder MOTOR PWM gebundenen Pin: GPIO 0 und GPIO 16, GPIO 1 und GPIO 17, GPIO 2 und GPIO 18, GPIO 4 und GPIO 20, GPIO 5 und GPIO 21, GPIO 6 und GPIO 22 |

Die Zeile steht in Bernstein unter dem Protokoll bis zur nächsten Auswahl,
zum nächsten Haken, der greift, zum nächsten Besuch des Bildschirms oder zu
einem Wechsel der Platine. Eine Zeile zum Budget des Protokolls (`ALLE 8 SLOTS BELEGT` und die anderen) geht vor. DShot und PPM laufen auf PIO
(Programmable I/O), nicht auf einem Slice, und bekommen beide Pins
angeboten.

Einschränkung: Für die Slice-Regel muss das Panel den Port-Pin vom IOmcu
ausgelesen haben. Bis dahin, bis zu 500ms nach Verbindungsaufbau oder
Port-Pin-Wechsel, bleibt GPIO 28 wählbar. Ein Tipp darauf endet mit
`LETZTER SCHREIBVORGANG: ABGELEHNT`. Andere IOmcu-Prüfungen, etwa zur Pulsrate
der SERVO-Seite auf einem Pin neben MOTOR PWM, können eine Änderung hier
ebenfalls ohne nähere Begründung ablehnen.

Die Pad-Nummer unter jedem Pin entspricht dem Aufdruck auf der Platine.
So findest du denselben Anschluss über die Pad-Nummer oder die GPIO-Nummer
(General-Purpose Input/Output).

Beim Setzen oder Entfernen eines Hakens wird die Bindung sofort geschrieben.
Eine ÜBERNEHMEN-Taste ist nicht vorgesehen, damit keine ungesendete Auswahl
als geltende Verkabelung erscheint. Danach liest das Panel beide Pages
zurück und zeigt den bestätigten Stand des IOmcu. Das Ergebnis steht unter
dem Protokoll als LETZTER SCHREIBVORGANG:

| LETZTER SCHREIBVORGANG | Bedeutung |
| --- | --- |
| `NOCH KEINER` | seit dem Start des Panels wurde nichts geschrieben, oder ein Schreibvorgang wurde nicht gesendet, weil die Bindung auf dem Bildschirm nicht durch ein Lesen bestätigt war |
| `GESCHRIEBEN` | der IOmcu hat jeden Austausch des Schreibvorgangs bestätigt |
| `KEINE VERBINDUNG` | ein Austausch des Schreibvorgangs blieb 1000ms ohne Antwort, oder der Link war unten |
| `ABGELEHNT` | der IOmcu hat geantwortet und abgelehnt: ein Pin, den er nicht binden kann, eine Änderung bei einem Prüfstand in ARMED oder eine Pulsrate, die er nicht zurücksetzen konnte |

An einen IOmcu mit Protokoll 4.10 wird die Bindung als Ganzes
geschrieben: die beiden Pages werden neben den geltenden vorbereitet und von
einem Commit gemeinsam übernommen
([Link](Link-de.md#eine-bindung-als-ganzes)). `KEINE VERBINDUNG` und `ABGELEHNT`
lassen die geltende Bindung dann genau, wie sie war, außer wenn allein die
Bestätigung des Commits verloren geht: dann gilt die Bindung, der Bildschirm
meldet `KEINE VERBINDUNG`, und das Lesen beim nächsten Link-Aufbau zeigt sie. Ein
älterer IOmcu übernimmt die Pages Eintrag für Eintrag, und ein
Schreibvorgang, der mittendrin endet, lässt die Einträge davor in Kraft.

Die Protokollwahl selbst schreibt nichts. Sie bestimmt, welche Pins als
angehakt erscheinen und welchem Protokoll der nächste Haken zugeordnet wird.
Die Pins aller anderen Protokolle bleiben gebunden. Beim Zurückwechseln
erscheint ihr bisheriger Stand; ein weiteres Protokoll löst keine vorhandene
Bindung. Beim Betreten zeigt die Liste AUS, die Übersicht.
Ein gewähltes Protokoll bleibt über das Zurücklesen derselben Platine
gewählt. Beide Ansichten zeigen eine Auswahl.

`DSHOT600 BIDIR` und `DSHOT300 BIDIR` sind die längsten Einträge, 14 Zeichen:

![Der längste Protokollname in der Liste](img/de/outputs-bidir.png)

### Die Rasteransicht

Die Rasteransicht erscheint auf Platinen ohne Zeichnung und Form sowie auf
dem rbmod-Carrier. Ohne belegte Geometrie würde eine Platinenzeichnung keine
verlässliche Zuordnung zu den Pads ermöglichen.

![Das Raster auf einer Platine ohne Form](img/de/outputs-grid.png)

Die linke Spalte ist 300px breit: die Beschriftung PROTOKOLL, die Fläche der
Protokoll-Liste (300 x 64px), darunter Anzahl und Grund in 10 x 20 und am
Fuß der Spalte LETZTER SCHREIBVORGANG mit dem Ergebnis in 20 x 36. Die Pins
liegen in einem Raster aus 4 Spalten zu 7 Zellen, je 167 x 64px
(25,1 x 9,6mm), quer 8px und längs 6px auseinander, ab x 324. Eine Zelle
hält ein Ankreuzfeld von 24px, den Pin-Namen in 16 x 28 (`GPIO 28`, 112px) und darunter, was
den Pin hält, oder sein Pad in 8 x 16, höchstens 18 Zeichen. Die letzte
Rasterzeile endet bei Körper-y 492, 4px über dem Alarmband. Die offene
Protokoll-Liste hält die 8 Protokolle in einer Spalte mit Zeilen von 48px
(7,2mm) ab der Oberkante der Fläche und die Einträge PROG-PORT in der
letzten Spalte mit denselben Zeilen daneben, hinter der S.BUS-Spalte, wo der
IOmcu eine hat; mit 4 Einträgen und ohne S.BUS-Spalte ist die Liste
600 x 392px groß und endet bei Körper-y 436. Darauf wird keine Katze gezeichnet.

Ein Pin, den ein anderes Protokoll hält, wird mit grau gefülltem Kästchen
gezeichnet und mit dem Namen dieses Protokolls darunter, in voller Schrift in
der Ansicht jedes Protokolls, wo ein freier Pin seine Pad-Nummer zeigt; bei
unbestätigter Bindung ist der Name gedimmt. Das ist eine Wahl: ein Tippen
auf die Zelle fragt, ob der Pin zum gewählten Protokoll wechselt, auf einer
Karte neben der Zelle
([Einen Pin zwischen Protokollen verschieben](#einen-pin-zwischen-protokollen-verschieben)).
Ein reservierter Pin ist dagegen rot und durchgestrichen, weil seine feste
Verdrahtung keine Auswahl erlaubt. Ein Tippen auf eine Zelle, die ein
Programmierport oder eine Schnittstelle hält, setzt den Grund unter die
Zählung, `GPIO 13: PROG-PORT. GIB IHN IM EINTRAG FREI` oder `GPIO 16:
SENSORBUS, IN SENSORS`.

Jede Zelle zeigt damit einen von vier Zuständen: in diesem Protokoll angehakt, von einem anderen gehalten und benannt,
reserviert und durchgestrichen, oder frei und mit seiner Pad-Nummer.

### Auf dem rbmod-Carrier

Beim [rbmod-Carrier](Carrier-de.md) ist jede Leitung fest mit ihrem Pin
verlötet. Die Pins lassen sich am Panel nicht wählen. Das Panel liest das Board aus
IDENTITY-Register 5 am Link des IOmcu (Board 2).

![OUTPUTS auf dem Carrier](img/de/outputs-rbmod.png)

- Das Raster hat vier Zellen: J2-1 bis J2-4 auf GPIO 5, 4, 2 und 1,
  J2 Positionen 1 bis 4, oben der Name, darunter der GPIO. Ein Tipp gibt
  dem Ausgang das gewählte Protokoll. Die zugeordneten Ausgänge belegen
  Slots und Kanäle in der Reihenfolge J2-1 bis J2-4, ein nicht
  zugeordneter Ausgang belegt keinen: ist nur J2-3 zugeordnet, ist J2-3
  Kanal 0.
- Rechts vom Raster stehen J2 und J1, wie die untere Wand des Gehäuses sie
  zeigt ([Die Ports neben einem Pin](#die-ports-neben-einem-pin)).
- Ein Protokoll belegt höchstens die 4 Ausgänge: `SERVO PWM BELEGT 4 PINS`.
- J2-1 und J2-2 sind PWM-Slice 2 und teilen eine Framerate. Ein
  Flächenprotokoll und ein Gasprotokoll auf beiden zusammen werden
  abgelehnt. Die Zelle zeigt `SLICE VON J2-2`, ein Tipp darauf
  `J2-1 GPIO 5: GLEICHER PWM-SLICE WIE J2-2 GPIO 4`. DShot läuft auf
  einer Zustandsmaschine des PIO (Programmable Input/Output) und wird
  neben beiden angeboten.
- Die Zeile unter dem Protokoll zählt gegen 4.
- Ein Tippen auf einen Ausgang, den ein anderes Protokoll hält, fragt
  nach dem Verschieben, auf einer Karte über den Spalten 2 und 3; die
  Karte nennt den Ausgang, `DIE LEITUNG AN J2-3 BEKOMMT AB DEM NÄCHSTEN
  ARM DSHOT300.`. Ein Verschieben, das die Regel für Slice 2 bricht, wird
  mit der Zeile oben abgelehnt.

![J2-3 von SERVO PWM unter DSHOT300 angetippt](img/de/outputs-rbmod-take.png)

![Die Empfängerliste an einem Servo-Ausgang](img/de/outputs-rbmod-rx.png)

In der Übersicht (Protokoll AUS) öffnet ein Tipp auf einen Servo-PWM-Ausgang
die Liste `J2-2 VOM EMPFÄNGER` unter seiner Zelle: K 1 bis K 16 in 4 Zeilen zu
je 4, und UMKEHREN und ENTFERNEN in einer Zeile halber Breite, jede mindestens
48px hoch. Ein Tipp ordnet den Bankkanal des Ausgangs diesem Empfängerkanal zu
und schließt die Liste; UMKEHREN dreht einen zugeordneten Eintrag (die 1000us
bis 2000us des Empfängers, gespiegelt über die Grenzen des Ausgangs);
ENTFERNEN gibt den Ausgang an den Prüfstand zurück. Die belegte Zelle zeigt
`RX K5` oder `RX K5 R` in ihrer Unterzeile. Ein Druck neben der Liste
schließt sie. Bei ARMED sind die Zeilen gedimmt und nehmen keinen Druck, und
der Titel lautet `ARMED: ZUM ÄNDERN ERST DISARM`; ein Prüfstand, der zwischen Drücken und Loslassen einer Zeile auf ARMED geht, schreibt nichts. Ein Tipp innerhalb von 400ms nach
dem Schließen der Liste wird verbraucht. Von hier aus werden die ersten 8
Bankkanäle zugeordnet, die der ersten OUTPUTS-Seite. Die Liste und ROHDATEN nennen einen Ausgang nach dem Pin, der ihn trägt
(`J2-2` auf dem Carrier, `GPIO 5` auf einem anderen Board); ein Bankkanal, den
kein gebundener Pin trägt, heißt `OUT06`. Ein Gas-Pin (MOTOR PWM),
ein DShot- und ein PPM-Pin öffnen keine Liste. Die Boardansicht hat keine
Liste; dort wird die Zuordnung auf dem Reiter ZUORDNEN von RECEIVER bearbeitet, der auf
jedem Board dieselbe Liste öffnet ([Receiver](#durchleitung-auf-die-pwm-ausgänge)). Die Zuordnung steht in den Einstellungen `rxp_map0` bis `rxp_map15`, je Bankkanal eine (0 =
Prüfstand, Bits 0 bis 7 der Empfängerkanal, Bit 8 umgekehrt) und bleibt nach
einem Neustart (jede Änderung fordert ein Speichern der Einstellungen an, und jeder Weg, der die Einstellungen ändert, auch Einstellungen laden und ein Verwerfen nach einem fehlgeschlagenen Speichern, meldet den Eintrag an den IOmcu; die Zuordnungs-Einstellungen sind bei ARMED gesperrt, Einstellungen laden führt sie dann als gesperrt auf und lässt sie); der Schalter auf RECEIVER nicht (beim Start immer AUS).

![Ein Eintrag PROG-PORT auf dem Carrier](img/de/outputs-rbmod-port.png)

- Der Eintrag eines Programmierports heißt `J1-1 PROG-PORT` bis `J1-4 PROG-PORT` und nennt seinen Pin, `J1-1 AUF GPIO 0`. PIN
  nimmt keinen Tipp und öffnet keine Pin-Auswahl.
- FUNKTION nimmt keinen Tipp. Sie zeigt `PROGRAMMIERUNG` für FUNC NONE und
  `SERVO PWM` auf dem Port, den der Servotester treibt.
- Mit einem IOmcu ab Protokoll 4.48 erscheinen SERVO-TESTER und PORT-PWM
  wie auf dem Modul. SERVO-TESTER ist `J2` oder der Port, `J1-1`; der Port gilt für den Tester
  und die Programmierung. Es ist dieselbe Auswahl wie die Zeile PORT
  der Programmierbildschirme
  ([Servo-Programmer: Der Port auf dem rbmod-Carrier](ServoProgrammer-de.md#der-port-auf-dem-rbmod-carrier)).
  Das Panel bittet den IOmcu dann um FUNC SERVO PWM auf diesem Port und
  FUNC NONE auf den anderen drei. Das TARGET des IOmcu folgt, sobald der
  Port SERVO PWM liest.
- Für die Auswahl gelten dieselben Sperren wie für SERVO ZIEL: ARMED
  oder angefordertes ARMED, ein laufender Test, Sweep oder Endlagenlauf
  sowie ein von der Programmierung belegter Port. Der Hinweis darunter
  nennt den Grund:
  `GESPERRT: DISARM ODER WARTE AUF DAS ENDE VON TEST, SWEEP` oder
  `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST`.
- J1-1 (GPIO 0; bei V1 ist das J1-2) teilt PWM-Slice 0 mit J2-4 (GPIO 1). Solange J2-4
  einen PWM-Ausgang trägt, wird J1-1 nicht angeboten, und die Zeile
  lautet `J1-1 TEILT PWM-SLICE 0 MIT J2-4 (GPIO 1)`. Die Bindungen von J2-1 bis J2-4 werden für einen Programmierport nicht
  geändert. Ein PWM-Protokoll auf J2-4 setzt J1-1 auf FUNC NONE zurück.
- Die Ports nutzen die festen 5V von M7, geschaltet über GPIO 21.
  PORT-PWM EIN wird bei ausgeschaltetem PROG 5V angenommen. Das Feld
  PROG 5V liegt auf SUPPLY, nicht hier. Auf SERVO schalten ARM und
  ARM + START die 5V ein, und das Verlassen von SERVO schaltet ein dort
  eingeschaltetes PROG 5V aus. Die Zeile lautet dann
  `PORT-PWM EIN: ARM AUF SERVO SCHALTET PROG 5V UND PULSE EIN`, und es geht kein
  Puls hinaus, bis PROG 5V an ist. Der Puls endet, wenn PROG 5V
  ausgeht.
- Mit einem IOmcu vor 4.48 werden SERVO-TESTER und PORT-PWM nicht
  gezeichnet, und die Zeile lautet
  `PIN FEST. AKTUALISIERE DEN IOMCU (4.48) FÜR DEN TESTER`.
- Die Zeile ÜBERWACHT VON nennt den Kanal des INA3221 des Carriers auf den
  5V der Ports, `ÜBERWACHT VON INA3221 PROG 5V`, solange kein Kanal den
  Port selbst misst
  ([Carrier: Der Strommonitor](Carrier-de.md#der-strommonitor)). CH3 misst
  alle vier Ports zusammen.

### Zwei Boards: das Servo Modul

Solange das Servo Modul in SETUP > WIRELESS > SERVO MODUL eingeschaltet ist,
seine Verbindung steht und sein IOmcu antwortet, zeigt OUTPUTS einen
Board-Umschalter: `BENCH-IOMCU` für den eigenen IOmcu des Panels und
`SERVO MODUL` für den des Moduls, jeweils mit den darauf gebundenen Pins
(`4 VON 26 PINS`, `3 VON 9 PINS`), die Bench zuerst. Der IOmcu antwortet,
solange ein Snapshot über den Seitentunnel
([Nodes-servo: Der Seitentunnel des Panels](Nodes-servo-de.md#der-seitentunnel-des-panels))
in den letzten 2500ms vollständig war und IDENTITY Board 3 oder 4 nennt.
Ohne das zeichnet OUTPUTS keinen Umschalter und zeigt nur den IOmcu der
Bench. Ein Schreiben an das Modul hält den Tunnel, und solange läuft kein
Snapshot-Durchlauf; der letzte Snapshot zählt dann, bis das Ergebnis des
Schreibens kommt, höchstens 69000ms. Antwortet das Modul während eines
Besuchs nicht, verschwindet
der Umschalter und der Bildschirm kehrt zur Ansicht der Bench zurück. Ein
Besuch öffnet auf der Platine der Bench, außer einer von ZIEL in MOTOR &
ESC mit den Motoren allein am Modul, der auf der des Moduls öffnet.

![Der Umschalter in der linken Spalte der Rasteransicht](img/de/outputs-node-grid.png)

In der Rasteransicht steht der Umschalter in der linken Spalte, 300 x 60px,
8px über LETZTER SCHREIBVORGANG, seine zwei Segmente je 146px breit. In der
Platinenansicht steht er am Fuß der Spalte BELEGT, 168px breit, die
Segmente je 52px hoch übereinander; die Liste BELEGT, LETZTER
SCHREIBVORGANG und das Lösen aller Pins enden 8px darüber. Der Eintrag
PROG-PORT der Rasteransicht füllt deren linke Spalte, dort erscheint der
Umschalter also bei gewähltem Protokoll oder AUS. Ein Tipp auf ein Segment
wählt sein Board und schreibt nichts.

![Der Umschalter am Fuß der Spalte BELEGT](img/de/outputs-node-board.png)

SERVO MODUL zeigt die Bindung des Moduls:

![Das Raster des Moduls: S4 als SERVO PWM geschrieben](img/de/outputs-node.png)

- Die linke Spalte ist die der Rasteransicht: PROTOKOLL und seine Liste
  mit einem Eintrag `PROG-PORT` am Ende, die Zählung, der Grund, der
  Umschalter und LETZTER SCHREIBVORGANG.
- S1 bis S9 stehen in 3 Reihen zu 3 Zellen, je 225 x 156px, 8px Abstand,
  ab x 324. Eine Zelle zeigt das Kästchen, den Namen des Ausgangs in
  20 x 36, seinen GPIO, die Port-Spannung wie auf KANÄLE von SERVO MODUL
  (`EIN`, `PORT AUS`, `KEIN SCHALT`, `BEC`, `KRIT 4.0A` mit der kritischen Grenze des Ports, oder `--` ohne Frame
  des Moduls in 500ms) und was ihn hält: den Namen eines anderen
  Protokolls, oder rot `PROG-PORT n` für einen Ausgang, den ein
  Programmier-Port des Moduls hält, gleich mit welcher Funktion.
- Ist `PROG-PORT` gewählt, gibt ein Tipp auf einen Ausgang dessen Pin dem
  ersten der 4 Programmierports des Modul-IOmcu ohne Pin, mit FUNKTION SERVO
  PWM: höchstens 2 Austausche. Ein zweiter Tipp gibt ihn frei. Die Zelle eines
  Ausgangs, den ein Port hält, ist angehakt und nennt ihn, `PROG-PORT 1`; hat
  der Port FUNKTION KEINE, ist sie es nicht, und ein Tipp setzt SERVO PWM. Die
  Zählung zeigt `1 VON 4 PINS`. Ein solcher Ausgang nimmt die Programmierer KST
  und HITEC sowie LIMIT RUN und RUDER AUTO von SERVO
  ([Servo](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport));
  LIVE, SWEEP, RUDER und TEST brauchen SERVO PWM.

![S4 mit PROG-PORT dem Programmierport 2 gegeben](img/de/outputs-node-port.png)

- Das Bindungsmodell hat 8 Slots: 8 der 9 Ausgänge nehmen gleichzeitig
  einen Pin (`3 VON 8 PINS`).
- Ein Tipp auf eine Zelle schreibt die Bindung des Moduls sofort: die
  vorbereiteten Seiten und ihr Commit über den Seitentunnel, 33 Austausche
  an einen IOmcu ab Protokoll 4.41, etwa 1 bis 3,3s bei 30 bis 100ms je
  Austausch (berechnet, nicht gemessen). Kein SERVO-Schreiben geht voraus:
  der Tunnel lehnt SERVO ab, und das Frame-Rate-Register des Modul-IOmcu
  bleibt auf seinem Startwert 0. LETZTER SCHREIBVORGANG zeigt `SCHREIBT`,
  bis das Ergebnis kommt.
- Das Raster des Moduls schreibt nie den IOmcu der Bench, und die
  Ansichten der Bench schreiben nie das Modul.
- Die gezeigte Bindung kommt aus dem Snapshot. Nach einem Schreiben zählt
  nur ein Snapshot-Durchlauf, der nach dem Ende des Schreibens begann.

Ein Tipp schreibt nichts, und die Zeile unter dem Protokoll sagt warum,
solange:

| Bedingung | Zeile |
| --- | --- |
| das Modul ARMED ist oder seine ARM-Karte wartet | `SERVO MODUL ARMED: ERST SAFE, DANN ZUORDNEN` |
| eine Programmier-Sitzung den Tunnel des Moduls hält | `PROGRAMMIERUNG BELEGT DAS SERVO MODUL: VERLASSE SIE ERST` |
| ein LIMIT RUN oder RUDER AUTO den Kanal eines Modulports hält, von seinem Start bis zu seinem Ende | `EIN SERVO-LAUF NUTZT DEN MODULPORT: BEENDE IHN AUF SERVO` |
| ein Schreiben unterwegs ist | `WARTE: DER LETZTE SCHREIBVORGANG LÄUFT` |
| ein anderes Protokoll den Ausgang hält | `S3: DSHOT300. WÄHLE DSHOT300 ZUM ABWÄHLEN` |
| ein Programmierport den Ausgang hält und ein Protokoll gewählt ist | `S4: PROG-PORT 1. WÄHLE PROG-PORT ZUM ABWÄHLEN` |
| die QUELLE des Ausgangs nicht BENCH ist, PASS-THROUGH also seinen Pin hält | `S5: QUELLE NICHT BENCH, IM SERVO MODUL BEI KANÄLE SETZEN` |
| `PROG-PORT` gewählt ist und jeder Programmierport einen Pin hat | `ALLE 4 PROG-PORTS HABEN EINEN PIN: EINEN ABWÄHLEN` |
| der Task `rio` des Panels kein Schreiben nahm | `NICHT GESENDET, MODUL BESCHÄFTIGT ODER FORT: TIPPE NEU` |
| die gelesenen Seiten keine Bindung beschreiben | `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU` |
| die Seiten nicht gelesen sind | `PINS NICHT AUSGELESEN: PRÜFE DIE VERBINDUNG` |

Ein Schreiben, das mit KEINE VERBINDUNG oder ABGELEHNT endet, stellt die
zuletzt gelesene oder zuletzt ganz geschriebene Bindung wieder dar: nichts
gilt als gebunden, und ein früheres Schreiben, das der IOmcu nahm, bleibt. Eine
Ablehnung mit Ursache nennt diese unter dem Protokoll, wie an der Bench:

![DSHOT600 auf S5 abgelehnt: kein PIO-Block frei](img/de/outputs-node-refused.png)

Endet ein Tunnel-Austausch des Schreibens unbeantwortet, nach 1000ms, mit
dem Ende der Verbindung oder BUSY, ist das ein Fehler des Panels: sein
STOP wird gesetzt, beide IOmcus gehen auf SAFE und jeder Ausgang schaltet ab
([Nodes-servo: Der Seitentunnel des Panels](Nodes-servo-de.md#der-seitentunnel-des-panels)).
Ein Schreiben ohne Ergebnis nach 69000ms zeigt KEINE VERBINDUNG: 34
Austausche (die 33 des Schreibens und das Lesen der Ursache) mit ihrer
längsten Dauer, je 1000ms für einen KEEPALIVE-Platz und 1000ms für die
Antwort, und 1000ms, bis das Ergebnis den Bildschirm erreicht. Ein
Schreiben, das in diesen Grenzen in beliebigem Tempo antwortet, wird davon
nie abgebrochen.

Nur ein Modul auf Board 4 (dem Servo Modul(9x)) nimmt hier eine Bindung. Ein
Modul auf Board 3 zeigt seine Ausgänge grau und die Zeile
`NUR AM SERVO MODUL(9x), DIES IST PLATINE 3: BINDE EINES`:

![Ein Modul auf Board 3](img/de/outputs-node-b3.png)

Aktuelle Einschränkungen:

- Eine Bindung des Moduls, die das Modell nicht beschreiben kann, wird nur
  angezeigt: das Lösen aller Pins wird für das Modul nicht angeboten.
- Die Bildschirmhilfe hat keine Seiten für das Raster des Moduls.
- Die Schreibzeit über den Tunnel ist nicht gemessen.

### Die Übersicht: AUS

Von SETUP aus öffnet OUTPUTS mit gewähltem AUS. Eine Zeile ZIEL öffnet
stattdessen das Ziel, das der zugehörige Prüfstand ansteuert. AUS ist der erste
Eintrag der Liste und bindet nichts: er nimmt 0 Pins, darum steht unter ihm
keine Pin-Zählung. Mit AUS gewählt zeigt jeder gebundene Pin den
Namen des Protokolls, das ihn hält, in voller Helligkeit; die ganze Bindung
und jeder Pin, den der IOmcu treibt, stehen also auf einem Bildschirm.
Kein Pin lässt sich anhaken oder lösen, und die Zeile unter der Liste sagt
`WÄHLE EIN PROTOKOLL, DANN TIPPE AUF PINS`. Ein Tippen auf einen freien Pin
bewirkt nichts. Ein Tippen auf einen gebundenen Pin schreibt nichts und
fragt nichts; die Zeile nennt dann das Protokoll des Pins,
`GPIO 7: DSHOT600. WÄHLE ERST EIN PROTOKOLL`, bis zur nächsten Wahl oder
zum nächsten Tippen. Das Öffnen des Bildschirms schreibt
nichts. Ein Protokoll in der Liste zu wählen verlässt die Übersicht, AUS zu
wählen kehrt zu ihr zurück; keines von beiden schreibt etwas oder löst eine
Bindung.

AUS bleibt bei erneutem Auslesen, Neuzeichnen, Verbindungsabbruch und
Wiederverbindung sowie beim Verlassen des Bildschirms gewählt, bis du einen
anderen Eintrag wählst. Ein Platinenwechsel setzt die Auswahl immer auf AUS.
Das gilt auch, wenn ein IOmcu während des Besuchs erstmals antwortet oder
gegen eine andere Platine getauscht wird. Ein
zuvor gewähltes Protokoll geht nicht auf die Platine über, die antwortet;
der nächste Tipp schreibt also nichts. Ein Druck auf einen Pin zeigt keine
gedrückte Fläche.

Auch bei gewähltem AUS ist ein Schreibvorgang möglich. Bei Pages, die keine
Bindung beschreiben, lautet die Zeile `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU`,
und `2s HALTEN ZUM LÖSCHEN ALLER PIN-ZUORDNUNGEN` gehalten schreibt eine Bindung
ohne Pin. Dieses Halten ist der Weg aus diesen Pages
([Eine Bindung, die nicht bestätigt ist](#eine-bindung-die-nicht-bestätigt-ist)).

Mit AUS gewählt listet BELEGT jeden gebundenen Pin unter seinem Protokoll:

![AUS zeigt das Protokoll jedes gebundenen Pins](img/de/outputs-off.png)

### Eine Bindung, die nicht bestätigt ist

Der Bildschirm erlaubt Änderungen an einer Bindung erst nach dem Auslesen.
Dabei sind vier Ergebnisse möglich:

| Gelesen | Der Bildschirm |
| --- | --- |
| beide Pages gelesen, und sie beschreiben eine Bindung, auch eine ohne gebundenen Pin | zeigt sie und nimmt Änderungen an |
| eine Page wurde nicht gelesen: keine Antwort in 1000ms, eine Ablehnung, oder der Link ist unten | behält die zuletzt gelesene Bindung, jede Taste grau mit `NICHT AUSGELESEN`; in der Rasteransicht abgedunkelt, mit `PINS NICHT AUSGELESEN: PRÜFE DIE VERBINDUNG` |
| beide Pages gelesen, und keine Bindung beschreibt sie: ein Pin in zwei Slots, eine Rate oder ein Treiber, den kein Protokolleintrag hat, ein Pin außerhalb der Platine oder reserviert, Kanäle nicht in Slot-Reihenfolge | behält die zuletzt gelesene Bindung, abgedunkelt, mit `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU` und der Taste `2s HALTEN ZUM LÖSCHEN ALLER PIN-ZUORDNUNGEN` |
| der IOmcu ist eine Platine, für die dieser Build keine Pin-Tabelle hat | zeigt keine Pins |

Im zweiten und dritten Zustand bewirkt ein Tippen auf eine Taste oder eine
Zelle nichts, und es wird nichts geschrieben. Ein Haken, der kurz vor dem
fehlgeschlagenen Lesen gesetzt wurde, wird zurückgenommen: gezeigt werden die
zuletzt gelesenen Pins, nicht die zuletzt angetippten. Die Protokollliste bleibt bedienbar. Eine Auswahl bestimmt weiterhin,
für welches Protokoll die Pins mit ihrer Pad-Nummer erscheinen. Das Panel liest bei jedem Link-Aufbau erneut und alle
500ms, solange der Link oben und die Bindung nicht bestätigt ist; das erste
Lesen, das eine Bindung ergibt, beendet den Zustand.

![Die zuletzt gelesene Bindung nach einem fehlgeschlagenen Lesen](img/de/outputs-unread.png)

Pages, die keine gültige Bindung beschreiben, werden durch erneutes
Auslesen nicht gültig. `2s HALTEN ZUM LÖSCHEN ALLER PIN-ZUORDNUNGEN`, gehalten, schreibt eine Bindung ohne
Pin: eine Taste von 168 x 80px am Fuß unter BELEGT, deren Tabelle 8px darüber
endet; das Zurücklesen zeigt dann nichts gebunden, und Änderungen werden wieder
angenommen. Es ist der einzige Schreibvorgang, den der Bildschirm in diesem
Zustand sendet. Das Halten wird abgebrochen, wenn der Finger die Taste verlässt, vor 2s
abhebt oder der Bildschirm verlassen wird.

![Pages, die keine Bindung beschreibt](img/de/outputs-odd.png)

Bei einem IOmcu vor 4.10 kann ein während des Schreibens verlorener Frame
diesen Zustand hinterlassen. Bei einem IOmcu mit 4.10 verhindert das Schreiben
dieses Panels den Zustand. Er tritt dort nur bei Pages auf, die ein anderer
Host oder ein älteres Panel im Flash hinterlassen hat.

### Die Platinenansicht

Für eine Platine mit Zeichnung oder Form zeigt OUTPUTS die Platinenansicht.
Die Liste nennt die gebundenen GPIOs; die Zeichnung zeigt, wo du das Kabel
anschließt.

![Die Platinenansicht](img/de/outputs.png)

Die Pads liegen auf der Zeichnung an ihrer tatsächlichen Position. Auf
einem Panel mit 1024 x 600 Pixeln bleiben sie jedoch unter 40 Pixel breit
und damit kleiner als eine Fingerkuppe. Bedient werden deshalb zwei
versetzte Tastenreihen über der Platine und zwei darunter,
50 x 56px (7,5 x 8,4mm), jede an einer geraden Leitung zu ihrem eigenen
Pad. Die Platine ist 600px breit und höchstens 240px hoch gezeichnet,
maßstabsgetreu: der Umriss des RP2350-CAN, 51 x 21mm, wird 582 x 240px
groß. Zwei Tasten einer Reihe stehen zwei Pads auseinander, 8px frei
voneinander, und die untere Reihe endet bei Körper-y 490, über dem
Alarmband. Fläche der Protokoll-Liste (280 x 56px), Anzahl und Grund
stehen oben links; die Tabelle PINS darunter, 171px breit, Zeilen von
36px mit dem Pin-Namen in 16 x 28; BELEGT rechts, 168px breit. Beide
Tabellen stehen 8px frei von der äußersten Taste, die eine 600px breite
Platine haben kann, auch bei einem Pad direkt an ihrer Kante. Die
Protokoll-Liste öffnet über der Platine: die Protokolle in einer Spalte mit
Zeilen von 48px, S.BUS, S.BUS FAST und COPY S.BUS in einer zweiten, solange der
IOmcu sie meldet, und die Einträge PROG-PORT in der letzten Spalte.

LETZTER SCHREIBVORGANG steht rechts der Fläche der Liste, 140 x 56px ab x 296:
die Beschriftung in 8 x 16, das Ergebnis in der größten Schrift von 12 x 24, 10 x 20
und 8 x 16, die es fasst. Auf einer Platine mit einer Taste dort steht es am
Fuß der Spalte BELEGT. Auf einem Eintrag PROG-PORT, der keine Bindung schreibt,
wird es nicht gezeigt.

Mit einem gewählten Eintrag PROG-PORT belegen seine Zeilen die Spalte unter der
Fläche der Liste: die Beschriftung FUNKTION und seine Fläche von 196 x 48px, PIN in
12 x 24 mit dem Pad darunter, ÜBERWACHT VON auf bis zu 3 Zeilen, SERVO-TESTER
und PORT-PWM als Segmentzeilen von 171 x 48px und die gelbe Zeile, 4 Zeilen in
10 x 20 oder 5 in 8 x 16. Die Liste FUNKTION öffnet unter ihrer Fläche, 280px
breit, über der Spalte und der Platine.

Bei jedem Besuch erscheint eine von 8 zufällig gewählten Katzenzeichnungen
unten links oder rechts. Sie hält mindestens 4px Abstand zu Zeilen,
Tasten und Listen und reagiert nicht auf Berührungen. Die Spalte des Eintrags deckt den linken Platz
ab, und eine Katze dort wechselt nach rechts, wenn ein Eintrag gewählt wird.
Eine Katze weicht einer langen Tabelle BELEGT und
`2s HALTEN ZUM LÖSCHEN ALLER PIN-ZUORDNUNGEN`. Die Rasteransicht zeichnet keine.

Aktuelle Einschränkung: Der Kopf hat auf allen Platinen dieselbe Position. Auf einer Platine, deren Shape-Page einen Pin in die obere linke Ecke
ihres Umrisses legt, reichen die Tasten der oberen Reihen bis x 187 nach
links, unter die Fläche der Protokoll-Liste (x 8 bis 288), die Anzahl und
den Grund (bis x 358). Eine solche Taste wird über sie gezeichnet, und ein
Druck auf ihren Teil über der Fläche öffnet die Protokoll-Liste, statt den
Pin zu nehmen. Die Pads des RP2350-CAN in dieser Ecke sind Schienen und
Masse, also liegt keine seiner Tasten dort
(`the_built_in_boards_keys_clear_the_head` in `test_picker_layout`). Eine Taste
über der Fläche von FUNKTION nimmt dort den Druck.

Die Tastenfarbe zeigt die Wirkung eines Tipps:

| Taste | Pin | Ein Tippen |
| --- | --- | --- |
| Elfenbein (Reihe näher an der Platine) oder Ebenholz (Reihe dahinter) | frei | bindet ihn an das gewählte Protokoll |
| Akzentfarbe | im gewählten Protokoll gebunden | gibt ihn zurück |
| grau, die Nummer in 16 x 28 über einem Tag in 8 x 16 | ein anderes Protokoll, ein Programmierport oder eine Schnittstelle hält ihn; der Tag nennt den Halter | der Pin eines anderen Protokolls: fragt nach dem Verschieben ([Einen Pin zwischen Protokollen verschieben](#einen-pin-zwischen-protokollen-verschieben)); der eines Ports oder einer Schnittstelle: ändert nichts und setzt den Grund unter die Zählung |
| grau, nur die Nummer in 20 x 36 | der Pin teilt einen PWM-Slice oder ein Compare-Register mit einem gebundenen Pin oder dem Pin eines Ports, das gewählte Protokoll kann keinen Pin mehr nehmen, oder die Bindung ist nicht bestätigt | ändert nichts; ein Tippen auf einen geteilten Slice oder ein geteiltes Register setzt den Grund unter die Zählung |
| keine, rotes Kreuz auf dem Pad | vom IOmcu reserviert: GPIO 3 Heartbeat, GPIO 8 bis GPIO 12 CAN | — |

Der Tag ist ein Rollenwort von höchstens 5 Zellen, 40px der 50px breiten
Taste: die Nummer endet 33px unter der Oberkante, der Tag reicht von 35px bis
51px, 5px über dem Fuß, wo die runde Ecke 1px nimmt. Das Dial
(M5Stack-Drehknopf) nennt die Taste samt Tag, `GPIO 7 ESC`.

| Tag | Halter |
| --- | --- |
| `ESC` | MOTOR PWM, DSHOT300, DSHOT600, DSHOT300 BIDIR, DSHOT600 BIDIR |
| `SERVO` | SERVO PWM |
| `PPM` | PPM |
| `S.BUS` | S.BUS, S.BUS FAST |
| `COPY` | COPY S.BUS |
| `PORT` | der Programmierport, bei einem Prüfstand mit 1 Port oder solange die Anzahl unbekannt ist |
| `PORT1` bis `PORT4` | dieser Programmierport, bei einem Prüfstand mit 2 bis 4 Ports |
| `BUS` | SENSORBUS |
| `PD` | PD MINI |
| `PHASE` | PHASENABGRIFF |

Eine gehaltene Taste trägt ihren Tag in der Ansicht jedes Protokolls, bei
AUS, in einem PROG-PORT-Eintrag und bei unbestätigter Bindung. BELEGT nennt
das genaue Protokoll.

Benachbarte Tasten unterscheiden sich in Höhe und Farbe, wie die Tasten einer
Klaviatur. Reservierte Pins haben keine Taste, damit sie nicht als wählbar erscheinen.

Oben links steht die Protokollliste. Sie nennt das gewählte Protokoll. Ein
Tippen öffnet sie über der Platine; eine Wahl bestimmt das Protokoll, dem ein
Tippen auf eine Taste zufällt, und schreibt nichts. Ein Tippen neben die offene
Liste schließt sie und wählt nichts. Ein Besuch von SETUP aus öffnet mit AUS
gewählt: keine Taste bindet oder löst einen Pin, bis ein Protokoll gewählt ist,
und die Zeile unter der Liste sagt
`WÄHLE EIN PROTOKOLL, DANN TIPPE AUF PINS`. AUS bleibt über das Zurücklesen
gewählt, bis ein Protokoll gewählt wird, und ein Wechsel der Platine wählt
AUS, was auch gewählt war.

![Die Protokollliste über der Platine](img/de/outputs-protocol.png)

Unter der Liste steht `N VON 8 SLOTS BELEGT`, gezählt über alle Protokolle:
die Protokolle teilen sich die 8 Slots der OUTPUTS-Page. Darunter steht in
Bernstein der Grund, warum keine Taste hinzukommen kann:

| Zeile | Wann |
| --- | --- |
| `ALLE 8 SLOTS BELEGT` | über alle Protokolle sind 8 Pins gebunden |
| `BENÖTIGT 8 KANÄLE, 4 FREI` | PPM, das 8 Kanäle auf einem Pin trägt, bei 4 gebundenen Servo-Pins |
| `SERVO PWM BELEGT 8 PINS` | das gewählte Protokoll hält so viele Pins, wie es nimmt |
| `WÄHLE EIN PROTOKOLL, DANN TIPPE AUF PINS` | AUS ist gewählt |
| `NICHT AUSGELESEN` | die Bindung ist nicht bestätigt |
| `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU` | die Pages beschreiben keine Bindung |

Diese Zeile erklärt, warum eine vollständig graue Platine keine Auswahl erlaubt.
Ein Tippen auf eine gehaltene Taste, das nichts fragt, setzt seinen eigenen
Grund zuerst dorthin, bis zur nächsten Wahl oder zum nächsten Tippen
([Einen Pin zwischen Protokollen verschieben](#einen-pin-zwischen-protokollen-verschieben)).

![Acht von acht Slots belegt](img/de/outputs-full.png)

Links unter PINS stehen die Pins des gewählten Protokolls in
Kanalreihenfolge, jeder mit der auf der Platine aufgedruckten Padnummer in
der Spalte PAD. Rechts unter BELEGT stehen die Pins, die andere Protokolle
halten, jede Gruppe mit Namen und dort eingereiht, wo ihr erster Pin liegt.
Zusammen bilden beide Tabellen die Kanalreihenfolge der OUTPUTS-Page ab. Mit AUS gewählt fehlt die Tabelle PINS, denn AUS
hält keinen Pin; die Slot-Zählung und BELEGT bleiben, und BELEGT führt dann
jeden gebundenen Pin.

Der Pin des Programmierports des IOmcu, ab Werk GPIO 13 (Pad 17), ist grau
mit dem Tag `PORT` gezeichnet, solange kein Protokoll ihn hält, ein Tippen auf ihn ändert
nichts und setzt `GPIO 13: PROG-PORT 1. GIB IHN IM EINTRAG FREI` unter die
Zählung (`PROG-PORT` bei einem Prüfstand mit einem Port), und BELEGT führt ihn als ersten unter `PROG-PORT`, ohne Kanal.
Jeder Port, den der IOmcu meldet, höchstens 4, hält seinen Pin so, jeder
einmal unter dem einen Namen `PROG-PORT` geführt, und die Slice-Regel
unten wird gegen jeden geprüft. Ein
Protokoll, dessen gespeicherte Bindung diesen Pin hält, behält ihn, der
IOmcu gibt dem Port dann keinen Pin, und die Taste gehört diesem
Protokoll wie jede andere.

Die Liste endet mit den Einträgen PROG-PORT. Mit einem gewählten Port setzen
die Tasten den Pin dieses Ports:

| Taste | Ein Tippen |
| --- | --- |
| der Pin des Ports, hervorgehoben | erbittet keinen Pin |
| eine freie Taste | erbittet diesen Pin |
| grau mit Tag, unter dem Namen eines anderen Ports (`PROG-PORT 2`, Tag `PORT2`), eines Protokolls oder einer Schnittstelle | ändert nichts |
| grau, `SLICE VON GPIO 4` oder `KANAL VON GPIO 12`, auf einem SERVO-PWM-Port | ändert nichts; die Zeile sagt `GPIO 5: TEILT PWM-SLICE MIT AUSGANG GPIO 4` oder `GPIO 28: GLEICHER PWM-KANAL WIE GPIO 12` |

Für einen Port mit KEINE lässt sich jeder freie Pin wählen. Die Anforderung
wartet auf einen ruhenden Prüfstand; die gelbe Zeile zeigt dies an. Vor dem
ersten Auslesen der Ports sind alle Tasten grau. Die Zeile lautet `PORTS NOCH NICHT AUSGELESEN: WARTE KURZ`.

![PROG-PORT 3 gewählt](img/de/outputs-port3.png)

Unter SERVO PWM und MOTOR PWM ist auch eine Taste grau, die der IOmcu
auf einem PWM-Slice ablehnt: GPIO 28, solange
der Port GPIO 13 hält, und der Partner eines als PWM gebundenen Pins, GPIO 16
neben GPIO 0. Ein Tippen darauf ändert nichts und setzt den Grund unter die
Zählung: `GPIO 28: TEILT PWM-SLICE MIT PROG-PORT GPIO 13`,
`GPIO 16: GLEICHER PWM-KANAL WIE GPIO 0`.

![GPIO 13 beim Programmierport](img/de/outputs-prog.png)

Ein Pin, den SETUP > SENSORS oder der Abschnitt PD MINI der SUPPLY-Optionen hält, ist ebenso grau, mit dem Tag `BUS`, `PD`
oder `PHASE`, solange kein Protokoll ihn hält, ein Tippen darauf ändert nichts und nennt unter der
Zählung den Bildschirm, der ihn einstellt (`GPIO 16: SENSORBUS, IN SENSORS`,
`GPIO 18: PD MINI, IN SUPPLY`, `GPIO 22: PHASENABGRIFF, IN SENSORS`), und BELEGT führt ihn
nach dem Programmierport unter `SENSORBUS`, `PD MINI` oder `PHASENABGRIFF`
in Rot, ohne Kanal. Welche Pins das sind und wann, steht in der Tabelle
unter [Outputs](#outputs). Nach einer Änderung unter SETUP sowie nach einer Annahme oder Ablehnung
durch den IOmcu werden Tasten und Tabelle im nächsten Frame neu gezeichnet.

![Die Pins der Anschlüsse gehalten und unter BELEGT genannt](img/de/outputs-iface.png)

BELEGT führt jeden Pin, den es hält. Der Name eines Protokolls nimmt eine
Zeile von 20px, ein Pin eine von 28px. Reichen diese über den Fuß der
Tabelle hinaus, ist jede Pin-Zeile 20px hoch, mit dem GPIO in der kleineren
Schrift, dann 16px, dann auch die Namen 16px. Die höchste Tabelle aus
Protokollen ergibt sich mit AUS gewählt, dem Programmierport aufgeführt und
den 8 Slots auf den 6 Protokollen, die einen Kanal je Pin nehmen: 16 Zeilen,
392px der 432px unter der Überschrift. Mit 4 Programmierports und allen
Anschlüssen EIN neben dieser Bindung führt die Tabelle 27 Zeilen, die Ports
und die Anschlüsse zuerst, in den kleineren Zeilen. Eine Tabelle, die dann
noch über den Fuß reicht, hält die Zeilen, die passen, und endet in `+N`,
N die ausgelassenen Zeilen.

![Die höchste BELEGT-Tabelle](img/de/outputs-off.png)

Ein Tippen auf eine Taste schreibt die Bindung sofort, und LETZTER
SCHREIBVORGANG sagt, was daraus wurde. Solange die
Bindung nicht bestätigt ist — ein Lesen schlug fehl, oder die Pages
beschreiben keine Bindung — ist jede Taste grau, eine gehaltene Taste behält
ihren Tag, der Grund steht unter
der Zählung, und ein Tippen auf eine Taste ändert nichts und schreibt nichts.
Die Protokollliste bleibt bedienbar.

Die Pad-Positionen liefert die Platine über die
[Shape-Page](Link-de.md#page-map): Umriss, Raster und die Ecke mit Pad 1.
Ohne diese Angaben zeigt OUTPUTS die Rasteransicht. Eine geschätzte Form
könnte auf das falsche Pad verweisen und würde damit den Zweck der
Platinenansicht verfehlen.

Auch die Platinenzeichnung liefert der IOmcu. Sie entspricht der Zeichnung
aus dem Konfigurator: den
Umriss, die Bauteile als flache Formen und jedes Pad, maßstäblich in
0,01mm ([Die Zeichnung der Platine](Link-de.md#die-zeichnung-der-platine)).
Das Panel zeichnet sie auf das Pad-Raster der Form, die Platine auf dem
Bildschirm ist also angeordnet wie die Platine in deinen Händen. Ohne
Zeichnung werden Umriss und jedes Pad aus der Form gezeichnet, und die
Tasten liegen an denselben Stellen:

![Die Platine ohne Zeichnung](img/de/outputs-shape.png)

Das Panel zeigt eine Zeichnung nur, wenn sie mit der angeschlossenen
Platine übereinstimmt: Umriss und jede Pad-Position stimmen mit der Form überein, jedes
Pin-Pad trägt den GPIO des Katalogs und jedes andere Pad die Masse oder
Versorgung des Katalogs. Bei einer Abweichung wird statt der Zeichnung die Form dargestellt.

Die Zeichnung des RP2350-CAN hat 1.560 Bytes und wird über den Link in 26
Blöcken zu 62 Bytes geholt, in einem Abschnitt von 15ms je Abfrage von
50ms. Wie lange das auf einem Prüfstand dauert, ist nicht gemessen. Das
Panel behält sie in seinem Flash mit Länge, CRC (zyklische Redundanzprüfung)
und Hash der Zeichnung und zeigt die behaltene Kopie nur, solange der
IOmcu dieselben drei meldet; nach einem Flashen mit einer anderen Zeichnung wird diese erneut abgerufen. Das Schreiben in den Flash wartet
auf einen Prüfstand in SAFE mit ausgeschaltetem Netzteil und hält zwischen
zwei Sektoren von 4kB an, wenn der Prüfstand auf ARMED schaltet oder das
Netzteil einschaltet ([Sicherheit](Safety-de.md#verhaltensweisen-die-absicht-sind)).
Ohne Zeichnung oder bei unvollständiger Übertragung wird die Platine aus
ihrer Form gezeichnet.

Von den drei Adern eines Servokabels wird die Signalleitung über die Tasten
zugeordnet. Masse und Versorgung sind direkt auf der Platine markiert,
an einer kurzen Linie vom Pad nach innen:

| Markierung | Pad |
| --- | --- |
| weiße runde Marke, 36px, mit großem **G**, 40px vom Pad nach innen | Masse |
| bernsteinfarbene runde Marke, 32px, mit der Spannung: **5V0**, **3V3** | Versorgung mit fester Spannung |
| bernsteinfarbene runde Marke mit **PWR** | Versorgung, die ein Eingang ist, VSYS: eine Zahl, die nur manchmal stimmt, ist hier schlechter als keine |
| blasses Kreuz auf dem Pad | keines von beidem, etwa RUN und 3V3_EN |

Die Markierungen liegen innerhalb des Umrisses, weil dort der einzige
verbleibende Platz ist: der Raum neben der Platine gehört den Tasten, und eine
Markierung auf dem Pad selbst wäre so klein wie das Pad. Versorgungen sitzen
auf benachbarten Pads, 29px auseinander, also liegt die Marke einer
Versorgung 30px oder 78px vom Pad nach innen, abwechselnd entlang der Reihe;
die tiefere liegt frei von der Marke einer Masse auf dem Nachbarpad.

Sie kommen von der [Pads-Page](Link-de.md#page-map), die vom Katalog getrennt
ist, weil sie dort nicht hineinpassen — eine Page hat 32 Register, und eine
Platine mit 40 Pads hat zwischen beiden mehr Pads als das. Bedient eine Platine diese Page nicht, bleiben Masse und Versorgung auf
dem Bildschirm unmarkiert. Richte dich dann beim Anschließen nach der
Beschriftung der Platine.

### Einen Pin zwischen Protokollen verschieben

![Die Frage-Karte über der Platine](img/de/outputs-take.png)

Ein Tippen auf eine Taste, die ein anderes Protokoll hält, fragt, ob der Pin
zum gewählten Protokoll wechselt. Jedes Protokoll nimmt von jedem anderen,
auch PPM. Die Karte deckt das Feld der höchsten Platine ab, 600 x 240px bei
Körper-x 212 bis 812, y 126 bis 366. Auf einer Platine, die niedriger als
240px gezeichnet ist, kann eine Taste in diesem Feld stehen; für eine solche
Taste rückt die Karte so, dass sie 6px darüber endet oder 6px darunter
beginnt, damit Karte und Tasten die angetippte Taste nie berühren. Diese
Taste behält einen Rand in Akzentfarbe, und ein zweites Tippen auf sie ist
ein Druck neben die Karte. In der
Rasteransicht nimmt die Karte die zwei Spalten fern der angetippten Zelle
ein, 342 x 480px ab Körper-y 8: über den Spalten 2 und 3 für eine Zelle in
Spalte 0 oder 1, sonst über den Spalten 0 und 1. Sie deckt die angetippte
Zelle nie ab; deren Rand wird zur Akzentfarbe.

| Zeile | Schrift | Beispiel |
| --- | --- | --- |
| der Pin und sein Halter | 16 x 28; 12 x 24, wo 16 x 28 breiter als die Karte ist | `GPIO 7: DSHOT600` |
| die Frage | 10 x 20, umbrochen | `GPIO 7 AUS DSHOT600 ENTFERNEN UND SERVO PWM ZUWEISEN?` |
| was der Halter behält, gedimmt | 10 x 20 | `DSHOT600 BEHÄLT 1 PIN.`, `SERVO PWM BEHÄLT 2 PINS.`, `SERVO PWM BEHÄLT KEINEN PIN.` |
| die neue Rolle des Kanals, nur wenn sie wechselt | 10 x 20 | `CH4 WIRD ZUM SERVOKANAL: IN RUHE MITTE.`, `CH0 WIRD ZUM MOTORKANAL: IN RUHE AUS.` |
| die Leitung, in Bernstein | 10 x 20 | `DIE LEITUNG AN PAD 10 BEKOMMT AB DEM NÄCHSTEN ARM SERVO PWM.`; der Carrier nennt seinen Ausgang, `J2-1`; eine Platine ohne Pad-Nummern den GPIO |
| PIN VERSCHIEBEN, ABBRECHEN | 12 x 24 | 240 x 56px nebeneinander auf der Karte der Platine; volle Breite und übereinander, ABBRECHEN unten, auf der Karte des Rasters |

Der Text endet 6px über den Tasten. Wo 10 x 20 darüber hinausläuft, gehen
Rolle und Leitung auf 8 x 16, danach jede Zeile. Der schwierigste deutsche
Fall, DSHOT600 BIDIR gibt GPIO 28 an SERVO PWM ab, zeichnet Rolle und
Leitung auf der Karte der Platine in 8 x 16 (`test_pin_take`).

![Der letzte Pin von SERVO PWM unter DSHOT600 BIDIR angetippt](img/de/outputs-take-last.png)

PIN VERSCHIEBEN ist ein Tippen, kein Halten: das Verschieben schaltet
nichts ein, und das ARM, das das neue Signal treibt, ist ein Halten. PIN
VERSCHIEBEN prüft das Verschieben noch einmal an der Bindung zum Zeitpunkt
des Tippens. Sind Pin, Halter, Protokoll und Platine dieselben und gilt das
Verschieben noch, schreibt es die Bindung einmal, über denselben Weg wie
ein Anhaken: der Pin verlässt seinen Halter und kommt zum gewählten
Protokoll. Kanäle folgen den Pins, also bleibt jede Kanalnummer; nur
Treiber und Rate des verschobenen Slots und die Rolle seines Kanals
wechseln. Ein PPM-Pin, der wechselt, gibt 7 seiner 8 Kanäle frei. Den Pin
zurückzunehmen stellt die Bindung Bit für Bit wieder her: das Verschieben
zurück ist das Rückgängigmachen, eine Taste UNDO gibt es nicht. Jedes
Schreiben einer Bindung setzt jeden PWM-Slot auf seine eigene Rate zurück,
50Hz für ein Servo, auch dieses; das Verschieben zurück stellt keine auf
SERVO gesetzte Framerate wieder her.

ABBRECHEN, der Home-Tag oder ein Druck irgendwo neben der Karte schließt sie
und schreibt nichts; der Druck ist damit verbraucht. Die Karte schließt
auch ohne Schreiben, wenn ein Lesen die Bindung unbestätigt lässt (ein Lesen
schlug fehl, die Verbindung brach ab), ein Zurücklesen einen Pin ändert,
ein anderes Protokoll oder ein Eintrag PROG-PORT gewählt wird, die Platine
wechselt, die Ansicht zwischen Platine und Raster wechselt oder der
Bildschirm verlassen wird. Zwischen zwei Frames verlorene Touch-Ereignisse
lassen einen Druck auf PIN VERSCHIEBEN fallen; die Karte bleibt offen. Ein
zweiter Finger auf der Karte übernimmt den Druck, einer neben der Karte
schließt sie. 400ms lang, nachdem PIN VERSCHIEBEN oder ABBRECHEN die Karte
geschlossen hat, ist ein Druck in der früheren Fläche der Karte in beiden
Ansichten verbraucht: der zweite Tipp eines Doppeltipps wählt keine Taste
und keine Zelle unter der Karte (`test_pin_take`, `test_pin_take_grid`).
Ein Druck auf PORT-PWM AUS bei eingeschaltetem Puls ist nicht verbraucht:
er beendet den Puls in der Fläche wie außerhalb. STOP im Band bleibt wirksam. In der Platinenansicht führt das
Dial PIN VERSCHIEBEN und ABBRECHEN, solange die Karte offen ist, beginnend
bei ABBRECHEN.

Der IOmcu lehnt jede Slot-Änderung an einer ARMED-Bank ab und ein
Schreiben der Bindung, solange die ESC-Draht-Sitzung die Versorgung hält:
LETZTER SCHREIBVORGANG zeigt `ABGELEHNT`, und das Zurücklesen zeigt den
Pin bei seinem Halter. Wer MOTOR & ESC oder SERVO für OUTPUTS verlässt,
schaltet den Prüfstand auf SAFE.

Ab dem nächsten ARM bekommt die Leitung am verschobenen Pin das neue
Signal. Ein dort gelassener ESC bekommt beim ARM auf SERVO die
1500us-Mitte von SERVO PWM; ein dort gelassenes Servo bekommt beim ARM auf
MOTOR & ESC DShot-Frames oder den Idle-Puls von MOTOR PWM. Was ein ESC mit
1500us beim ARM macht, ist nicht gemessen, ebenso wenig, was ein Servo mit
DShot-Frames macht.

Ein Tippen auf einen gehaltenen Pin, das nichts fragt, sagt unter der
Zählung, warum, bis zur nächsten Wahl oder zum nächsten Tippen:

| Zeile | Tippen |
| --- | --- |
| `GPIO 7: DSHOT600. WÄHLE ERST EIN PROTOKOLL` | ein gebundener Pin bei gewähltem AUS |
| `GPIO 13: PROG-PORT 1. GIB IHN IM EINTRAG FREI` | der Pin eines Programmierports; `PROG-PORT` bei einem Prüfstand mit einem Port |
| `GPIO 16: SENSORBUS, IN SENSORS` | ein Pin des Sensorbusses |
| `GPIO 18: PD MINI, IN SUPPLY` | ein Pin des PD mini |
| `GPIO 22: PHASENABGRIFF, IN SENSORS` | der Pin des Phasenabgriffs |
| `BENÖTIGT 8 KANÄLE, 4 FREI` | PPM gewählt, während andere Pins gebunden bleiben |
| `SERVO PWM BELEGT 8 PINS`, `ALLE 8 SLOTS BELEGT` | das gewählte Protokoll nimmt keinen Pin mehr |
| `GPIO 16: GLEICHER PWM-KANAL WIE GPIO 0` | SERVO PWM oder MOTOR PWM auf einem Pin, dessen Compare-Register ein PWM-Pin nutzt |
| `GPIO 28: TEILT PWM-SLICE MIT PROG-PORT GPIO 13` | SERVO PWM oder MOTOR PWM auf dem PWM-Slice eines Programmierports |
| `J2-1 GPIO 5: GLEICHER PWM-SLICE WIE J2-2 GPIO 4` | die Regel für Slice 2 des Carriers |

Ein Eintrag PROG-PORT fragt auf dem Pin eines Protokolls nichts; seine
Taste bleibt grau mit ihrem Tag.

![GPIO 16 des Sensorbusses unter SERVO PWM angetippt](img/de/outputs-take-why.png)

![Die Karte neben dem Raster](img/de/outputs-grid-take.png)

### Der IOmcu hält sie, nicht das Panel

Die Bindung beschreibt die Verkabelung am IOmcu. Er speichert die Pages
OUTPUTS und CHAN_CFG in seinem eigenen Flash und lädt sie beim Start.
Das Panel speichert keine Bindung und sendet keine ungefragt. Nach dem
Verbindungsaufbau liest es die Konfiguration aus und zeigt sie an. So
entspricht die Anzeige auch nach einem Panel-Neustart den konfigurierten Pins.

Das Laden der Bindung konfiguriert die Ausgänge, aktiviert sie jedoch nicht: Jeder
Treiber ist daran gebunden, dass die Rolle seines Pins ARMED ist, was der
IOmcu nur gewährt, solange das ARM-Register diese Rolle nennt, der Link nicht im Failsafe ist
und der Heartbeat vertraut wird. Eine wiederhergestellte Bindung belegt also
ihre Pins und hält sie im Idle, bis jemand auf ARMED schaltet. Kanalbefehle werden nicht wiederhergestellt. Die Konfiguration bleibt
über ein Aus- und Einschalten erhalten, die Gasstellung nicht.

Das Speichern wartet, bis der Prüfstand keine Ausgänge ansteuert, und danach
auf eine Lücke im Busverkehr. Während des Flash-Schreibens hält der IOmcu
bei abgeschalteten Interrupts an und beantwortet keine Anfragen: Auf dem
Inbetriebnahme-Modul wurde ein Speichervorgang mit Löschen und Programmieren
in einem Fenster mit 19.178us gemessen, gegen einen CAN-Frame von etwa
130us und zwei Frames Puffer im Controller. Der Wert beruht auf 1 Probe am Inbetriebnahme-Modul. Löschen und
Page Program sind nicht getrennt voneinander gemessen. Waveshare nennt als
Flash des Moduls einen Puya P25Q32SH, dessen Datenblattmaxima 30ms für das
Löschen eines Sektors und 2,5ms für ein Page Program sind
([Sicherheit](Safety-de.md#schleifen-watchdog-des-iomcu)). Das Panel schickt je Austausch einen
Request-Frame und wartet auf dessen Antwort, bevor es den nächsten schickt;
in den zwei Puffern des Controllers wartet also höchstens ein Request-Frame.
Ein Fenster verzögert diesen Request um höchstens seine Länge, etwa 19ms gegen
die 1000ms Wartezeit des Panels, und verliert keinen. Das Fenster hält für
seine Länge trotzdem jede Antwort und jeden Ausgabeschritt an, deshalb bleibt
es kurz.

Der Sektor wird deshalb nicht je Speichervorgang gelöscht. Zwei Sektoren
halten je sechzehn Records; ein Speichervorgang schreibt den nächsten Record,
und ein Sektor wird erst gelöscht, wenn jeder Record darin überholt ist.
Dieses Löschen wird vor den Speichervorgang gezogen, der es braucht: beim
Booten, bevor der IOmcu antwortet, oder in einem Durchlauf nach dem
Speichervorgang, der zuerst in den anderen Sektor schreibt, sobald der Bus
5ms ruhig war. Gelöscht wird der zurückgelassene Sektor, nicht der gerade
gefüllte, und zwischen dem Löschen und dem Speichervorgang, der es braucht,
liegen die fünfzehn Speichervorgänge dazwischen.
Fünfzehn von sechzehn Speichervorgängen kosten damit ein Page Program und
kein Löschen. Wie lange ein Page Program auf dem Flash des Moduls dauert, ist
nicht gemessen; die Konsolenzeile nach jedem Speichervorgang trägt den Wert.

Bei einem Stromausfall während des Speicherns bleibt die vorherige Bindung
erhalten. Jeder Record trägt die Zahl seiner 0-Bits und deren
Komplement; an ihr scheitert der unvollständige Record, und sein Vorgänger bleibt der neueste gültige. Gelöscht wird nie der Sektor mit dem
noch benötigten Record.

Pages, die der Bildschirm nicht beschreiben kann — ein Pin in zwei Slots,
eine Rate, die kein Eintrag anbietet, ein Pin, der nicht auf dem Header liegt
— werden als solche gezeigt und nicht als „nichts konfiguriert“: siehe [Eine
Bindung, die nicht bestätigt
ist](#eine-bindung-die-nicht-bestätigt-ist).

### Layout

Die eigene Kachel LAYOUT erscheint auf SETUP, wenn der IOmcu eine Platine
mit fest verlöteten Pins meldet, den
[rbmod-Carrier](Carrier-de.md). Die Kachel zeigt dort
`STECKER UND PINS`. Das Home-Feld führt zurück zu SETUP. Der Bildschirm
treibt nichts; sein einziges Bedienelement ist die Wahl CARRIER, V1 oder V2.

![LAYOUT auf dem Carrier](img/de/layout-rbmod.png)

Der Bildschirm folgt der unteren Wand des Gehäuses, von vorn gesehen, das
Display zu dir: J2, dann J1, jede Position eine Karte von 115 x 120px,
Positionen 4 bis 1 von links nach rechts.

| Teil | Enthält | Jede Karte |
| --- | --- | --- |
| J2, `SERVOAUSGÄNGE` | Positionen 4 bis 1: J2-4, J2-3, J2-2, J2-1 | die Position, die Rolle, ihr GPIO und das auf dem Ausgang gebundene Protokoll, `AUS` für keines, `NICHT AUSGELESEN`, bis die Bindung dieses Boards gelesen ist; unter den Positionen 4 und 3 nennt eine rote Klammer VCC_SERVOPORT_A, unter 2 und 1 VCC_SERVOPORT_B |
| J1, `PROGRAMMIERPORTS` | Positionen 4 bis 1: J1-4, J1-3, J1-2, J1-1 | dasselbe, `PROGRAMMIERUNG`; eine Klammer unter allen vier nennt VCC_PROGPORT |
| `WEITERE STECKER` | J3 HEARTBEAT, J5 SENSOR I2C, J4 I2C 2 (`NICHT ANGESTEUERT`), J6 PD MINI, J9 TAP, PROG 5V EN an keinem Stecker, in zwei Reihen zu drei | der Name, was er trägt, sein GPIO |
| Die untere Wand | die untere Wand des Gehäuses von 4mm bis 23mm hinter dem Glas mit 5,6px/mm: XT60, `USB-C EINGANG`, J2 und J1 mit ihren Positionsnummern und den Reihen S, + und - der Pins; links ihrer Mitte `UNTERE WAND, VON VORN GESEHEN` und `OBERER RAND = DISPLAYSEITE` | |

Unter den weiteren Steckern steht CARRIER mit dem Segment V1 | V2, der Version
der Platine (V1 ist Rev 1, V2 ist Rev 2), 48px hoch, und rechts davon zwei
Zeilen.

| Zustand | Erste Zeile | Zweite Zeile |
| --- | --- | --- |
| V2 gilt | `J1, J2: S OBEN (DISPLAYSEITE), + MITTE, GND UNTEN` | leer |
| V1 gilt | `J1, J2: GND OBEN (DISPLAYSEITE), + MITTE, S UNTEN` | `V1 BRAUCHT DREI ÄNDERUNGEN VON HAND. DIE HILFE NENNT SIE.` ([Carrier: Nacharbeit Rev 1](Carrier-de.md#nacharbeit-rev-1)) |
| die andere angetippt, noch nicht ausgelesen | die geltende Version | `WIRD IN DEN IOMCU GESCHRIEBEN` |
| mit BUSY abgelehnt | die geltende Version | `NICHT GEÄNDERT: DISARM, STROM AUS, PORTS FREI, WARTE AUF UPDATES`, gelb |
| aus einem anderen Grund abgelehnt oder keine Antwort | die geltende Version | `NICHT GEÄNDERT, DER IOMCU LEHNTE AB: TIPPE NEU` oder `NICHT GEÄNDERT, IOMCU SCHWEIGT: PRÜFE DAS CAN-KABEL, TIPPE NEU`, gelb; die letzte bleibt bis zum nächsten Tipp oder bis die verlangte Version ausgelesen ist |
| keine Version ausgelesen: keine Verbindung oder das Logic-Analyser-Image | die vom Panel gemerkte Version, gedimmt | `DAS IST DIE NOTIZ DES PANELS: PRÜFE DIE VERBINDUNG ZUM IOMCU`, gelb |
| ein IOmcu vor Protokoll 4.61 | V2, gedimmt | `DIESER IOMCU MERKT KEINE CARRIER-VERSION: AKTUALISIERE IHN (4.61)`, gelb |

Das Segment, die Karten und die Wand zeigen die Version, die aus dem IOmcu
ausgelesen ist. Bei V1 nennen die Karten von J1 an den Positionen 4 bis 1 GPIO
14, 13, 0 und 15. Das Segment ist grau, und ein Tipp auf die andere Version
nennt den Grund im Band:

| Bedingung | Text |
| --- | --- |
| ARMED oder eine Versorgung an, oder eines davon unterwegs | `Die Carrier-Version wechselt nur bei SAFE: DISARM und alle Versorgungen ausschalten.` |
| ein IOmcu vor Protokoll 4.61 | `Die Carrier-Version braucht einen IOmcu ab Protokoll 4.61. Aktualisiere ihn in UPDATES.` |
| keine Verbindung oder das Logic-Analyser-Image | `Die Carrier-Version steht im IOmcu, und er antwortet nicht: Prüfe das CAN-Kabel.` |

Was ein Wechsel mit den gespeicherten Portnummern macht:
[Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2).

![LAYOUT auf einem V1-Carrier](img/de/layout-rbmod-v1.png)

#### Die Ports neben einem Pin

Auf dem Carrier zeichnen die Bildschirme, die einen verlöteten Pin
einstellen oder wählen, die Ports des Gehäuses daneben, in derselben
Ansicht: bei V2 Signal oben (Displayseite), + in der Mitte, GND unten,
bei V1 GND oben und Signal unten, Positionen 4 bis 1 von links nach rechts.

| Bildschirm | Gezeichnet | Hervorgehoben |
| --- | --- | --- |
| OUTPUTS, Rasteransicht | J2 und J1 mit Nummer, Name und GPIO jeder Position, den Netzen am +, der unteren Wand mit 2,75px/mm und drei Zeilen: `V2: S OBEN (DISPLAYSEITE), + MITTE, GND UNTEN` oder `V1: GND OBEN (DISPLAYSEITE), + MITTE, S UNTEN`, `J1, J2: UNTERE WAND, RECHTS`, `SCHIENEN A UND B: PD MINI AN J8`; rechts vom Raster, 380px hoch | die Ausgänge des gewählten Protokolls oder die J1-Position des gezeigten PROG-PORT |
| Die Liste PORT von SERVO | J1, dann J2, kompakt, rechts der Einträge | die J1-Position des Ziels, oder ganz J2 für OUTPUTS |
| Die Listen PORT von KST und HITEC | dasselbe | der gewählte Port |
| SUPPLY, PD mini TX und RX | J6 mit den Pins 1 bis 4, +15V, TX, RX, GND | TX oder RX |
| SENSORS, Sensor-SDA und -SCL | J5 mit den Pins 1 bis 4, 3V3, SCL, SDA, GND | SDA oder SCL |
| SENSORS, 0x40 CH1 und CH2 misst | J2s Positionen 4 bis 1, die zwei der Schiene umrahmt und unterstrichen | die Schiene, die der Kanal misst |

Nach dem Binden oder Lösen eines Protokolls unter OUTPUTS sowie nach einem
Wechsel der Platine oder ihrer Version wird der Bildschirm neu gezeichnet. Auf einem Board mit
gewählten Pins zeigt er `DIESE PLATINE HAT KEINE VERLÖTETEN PINS.` und
`IHRE PINS WERDEN UNTER OUTPUTS GEWÄHLT.`.

## Auswuchten

Auf einer eigenen Seite beschrieben: [Auswuchten](Balance-de.md).

Die Registerkarte WUCHTEN zeigt einen festen Winkel (265°) und zwei feste Werte
(0,42g Vibration, 0,35g zuzufügende Masse), solange kein Auswuchtmodul gebunden und EIN ist; mit einem zeigt sie dessen
sechs Messwerte. Ohne Modul stehen die Marke SIMULIERT und der Text
„Nicht gemessen.“ unter den vier Werten,
20px hoch und 88px breit. Die Registerkarten PRÜFGESTELL und FLUGMODELL zeigen
Platzierungshilfen und tragen keine Marke.

WUCHTEN, PRÜFGESTELL und FLUGMODELL sind Registerkarten von 150 x 48px. Die
Rotorkarte ist 640px breit, ihre Scheibe hat 128px Radius; die rechte Karte
ist 360px breit. PROPELLER und EDF sind 162 x 48px groß, `-` und `+` der
Blattzahl 56 x 48px, die Tippfläche der Zahl 114 x 48px, die vier Werte
Zeilen von 28px. Die Hinweise und die zwei Zeilen der Regeln stehen in
8 x 16; die Köpfe der Regeln und die Beschriftungen, auch die der
Zeichnungen, in 10 x 20. Die Regeln stehen 55px auseinander. Die Felder enden bei Körper-y 436 auf der Fußleiste; sie nennt den Bildschirm und hat weder Halte-Taste noch OPTIONEN ([Die Fußleiste und die Optionsliste](#die-fußleiste-und-die-optionsliste)). Das
Tastenfeld der Blattzahl deckt beide Felder und die Fußleiste ab.

## Unbekannte Bildschirm-IDs

Bei einer unbekannten Bildschirm-ID erscheint die Übersicht.
