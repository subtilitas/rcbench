---
screen: none
title: Probleme und Lösungen
order: 90
---

# Probleme und Lösungen

Jeder Eintrag beginnt mit dem, was du siehst. Danach folgen die Ursache und die Schritte. Am Anfang klappt etwas nicht? Sieh zuerst unter [Die ersten fünf](#die-ersten-fünf) nach. Danach stehen die Abschnitte in der Reihenfolge, in der man beim Aufbau auf sie trifft. Texte in `code` stehen so auf dem Panel. Ein Fehler auf dem Panel endet mit seiner Nummer auf dieser Seite, zum Beispiel `Problem 12`: Suche auf der Seite danach. Einen Fehler ohne Nummer findest du über seinen Text.

Der IOmcu (Input/Output-Mikrocontroller) ist das Modul RP2350-CAN. Der rbmod-Carrier ist die Platine, die dieses Modul trägt ([Der rbmod-Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de)).

Steht dein Problem nicht hier, eröffne ein [Issue](https://github.com/subtilitas/rcbench/issues). Nenne die Platine, die Firmware-Versionen von Panel und IOmcu, die Schritte und den genauen Text auf dem Bildschirm. SETUP > PANEL > Über rcbench zeigt die Versionen.

## Die ersten fünf

### Am Servo-Port (J2) bewegt sich nichts

Problem 106

**Was du siehst:** Das Servo steckt am Servo-Port, dem linken der beiden Anschlüsse. Du hältst SERVO EIN, und es bleibt stehen.

**Warum:** Der Servo-Port hat keine Spannung, sein Platz ist nicht angemeldet, oder auf dem Panel ist ein anderer Anschluss gewählt.

**Was du tust:**

1. Prüfe den Stecker: ganz links am Servo-Port, das Signalkabel (orange, gelb oder weiß) oben. Nur beim älteren Carrier V1 ist es unten.
2. Gib das Netzteil frei: Tippe auf der Startseite auf SUPPLY, dann auf OPTIONEN. Stelle PD mini auf EIN und tippe auf SPEICHERN.
3. Melde den Platz an: Tippe auf der Startseite auf SETUP, dann auf OUTPUTS. Wähle SERVO PWM und tippe auf J2-1.
4. Tippe auf der Startseite auf SERVO, dann auf LIVE. Rechts oben bei PORT muss J2-1 stehen. Wenn nicht, tippe darauf und wähle `J2 SERVOAUSGÄNGE`.
5. Halte SERVO EIN 2s. Oben steht dann rot SERVO EIN. Ziehe am gezeichneten Servohorn.

**Mehr:** Mit Bildern: [Servo anschließen und testen](https://github.com/subtilitas/rcbench/wiki/FirstServo-de#einstellen). Genauer: [Ein Servo an J2](#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht)

### Am Programmierport (J1) bewegt sich nichts

Problem 107

**Was du siehst:** Das Servo steckt am Programmierport, dem rechten der beiden Anschlüsse, und bleibt stehen.

**Warum:** Der Programmierport ist zum Ändern der Einstellungen im Servo da und hat keine Spannung, bis du verbindest.

**Was du tust:**

1. Willst du das Servo bewegen, stecke es links daneben an den Servo-Port (J2): [Servo anschließen und testen](https://github.com/subtilitas/rcbench/wiki/FirstServo-de).
2. Willst du seine Einstellungen ändern, tippe auf der Startseite auf SERVO, dann auf KST oder HITEC. Bei PORT muss der Platz deines Servos stehen, J1-1 ist der ganz links.
3. Halte VERBINDEN 2s. Danach liest das Panel das Servo aus.

**Mehr:** [Ein Servo an J1 hat keine Spannung](#ein-servo-an-j1-hat-keine-spannung), [Ein Servo an J1 hat Spannung und bewegt sich nicht](#ein-servo-an-j1-hat-spannung-und-bewegt-sich-nicht)

### Das Panel bleibt dunkel

Problem 108

**Was du siehst:** Das Steckernetzteil steckt, und das Panel zeigt nichts.

**Warum:** Das Panel bekommt keine Spannung, oder seine Software fehlt.

**Was du tust:**

1. Stecke das Steckernetzteil in die 230V-Steckdose und sein Kabel ganz in die RCbench. Probiere eine andere Steckdose und ein anderes USB-C-Kabel.
2. Ziehe das USB-C-Kabel ab und öffne das Gehäuse. Prüfe das Kabel vom Stecker J7 des Carriers zum Panel.
3. Ziehe dieses Kabel vom Panel ab und stecke das Steckernetzteil wieder an. Am Stecker müssen zwischen 5V und GND 5V anliegen. Ziehe das Steckernetzteil dann ab und stecke das Kabel wieder an.
4. Prüfe den kleinen Schalter ON OFF auf der Rückseite des Panels. Er muss auf ON stehen, auch wenn du ihn abschneidest.
5. Sind die 5V da, spiele die Software noch einmal auf das Panel: [Software aufspielen](https://github.com/subtilitas/rcbench/wiki/BuildBench-de#5-software-aufspielen).

**Mehr:** [Der erste Start](https://github.com/subtilitas/rcbench/wiki/FirstRun-de) zeigt, was erscheint, wenn alles stimmt. [Erstes Einschalten](https://github.com/subtilitas/rcbench/wiki/BuildCarrier-de#erstes-einschalten) nennt die Messwerte.

### `EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN`

Problem 9

**Was du siehst:** diese Zeile unten in Rot auf dem Panel, oder ein Servo am Programmierport (J1), das nicht auf VERBINDEN antwortet.

**Warum:** Die RCbench bekommt 5V statt 15V, weil das Steckernetzteil, sein Kabel oder die Verlängerung im Gehäuse die 15V nicht liefert.

**Was du tust:**

1. Ziehe das USB-C-Kabel von der RCbench ab.
2. Nimm ein Steckernetzteil mit USB-C PD (Power Delivery) und mindestens 45W. Im Aufdruck müssen 15V und 3A stehen.
3. Öffne das Gehäuse. Auf der USB-C-Platine muss der DIP-Schalter auf 15V stehen: 1 aus, 2 aus, 3 ein.
4. Stecke das Steckernetzteil direkt in die USB-C-Platine, ohne die Verlängerung des Gehäuses. Kommen die 15V dann, ersetze die Verlängerung durch eine, die zu USB 3.1 oder 3.2 kompatibel ist.

**Grenze:** Die Zeile braucht einen PD mini, der in den Einstellungen eingeschaltet ist und antwortet. Ohne ihn warnt am Eingang nichts.

**Mehr:** Die USB-C-Platine ist M6, der USB-C-Trigger des rbmod-Carriers. PD handelt die Spannung über die Leitung CC (Configuration Channel) des Kabels aus; eine Verlängerung im Gehäuse leitete nicht alle Signale weiter. Bei 5V am Eingang hat der Wandler des Programmierports zu wenig für seine eigenen 5V: [Die Eingangsversorgung](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-eingangsversorgung)

### Das Display passt nicht in das Gehäuse

Problem 1

**Was du siehst:** Das Glas des Panels stößt an den Rand des Gehäuses, bevor das Panel plan aufliegt.

**Warum:** Das Gehäuse ist ohne Spiel gezeichnet, deshalb geht das Panel nur schräg hinein, und sein kleiner Schalter ON OFF auf der Rückseite stößt an die Wand.

**Was du tust:** Drücke nicht auf eine Ecke des Glases. [Das Bild](https://github.com/subtilitas/rcbench/blob/main/docs/img/de/build-panel-in.png) zeigt den Weg.

1. Stelle den kleinen Schalter ON OFF auf ON und schneide ihn mit einem Seitenschneider ab.
2. Halte das Panel schräg, etwa 30 Grad. Setze zuerst die lange Seite mit den Flachbandkabeln in die Vertiefung im Rand, an der Wand mit dem STOP-Taster.
3. Senke die andere Seite ab und drücke sie hinein.

**Mehr:** [Das Panel einsetzen](https://github.com/subtilitas/rcbench/wiki/BuildCarrier-de#das-panel-einsetzen). Das Glas sitzt etwa 0,5mm außermittig zu den Schraublöchern seiner Platine: [Das Display im Gehäuse (englisch)](https://github.com/subtilitas/rcbench/blob/main/hardware/mechanical/README.md#the-bench-enclosures-display)

## Aufbau und Versorgung

### Der Lötkolben erreicht die Pins des Moduls auf dem Carrier nicht

Problem 2

**Was du siehst:** Die JST-PH-Stecker stehen neben einer Pinreihe des Moduls RP2350-CAN und sind dem Lötkolben im Weg.

**Warum:** Die Stecker wurden vor dem Modul gelötet.

**Was du tust:**

1. Löte zuerst das Modul RP2350-CAN.
2. Löte danach die JST-PH-Stecker.

### Eine Teileliste nennt einen Elko mit 25V 1500µF, und der Carrier hat keinen Platz dafür

Problem 3

**Was du siehst:** Nach dem Aufbau bleibt ein Filterkondensator übrig.

**Warum:** Einige ältere Teilelisten nennen ihn. Der rbmod-Carrier verwendet ihn nicht. Ein Kondensator dieser Größe am Versorgungseingang verhindert, dass USB-C PD (Power Delivery) 15V aushandelt.

**Was du tust:** Lass ihn weg. Entferne ihn, falls er am Eingang sitzt.

### Die großen Löcher der INA3221-Platine und des USB-C-Triggers brauchen einen Draht

Problem 4

**Was du siehst:** Zwei Gruppen von Löchern auf dem rbmod-Carrier sind zu groß für eine Stiftleiste.

**Warum:** Durch sie fließen der Versorgungsstrom des Prüfstands und der Strom der Servos.

**Was du tust:** Nimm Litze mit 1mm² bis 1,5mm².

### Das Gehäuse hat neben dem USB-C-Eingang eine XT60-Buchse

Problem 5

**Was du siehst:** zwei Stecker für Strom an der unteren Wand des Gehäuses.

**Warum:** Nur USB-C ist ein Eingang. Die XT60-Buchse führt den Ausgang des PD mini, des einstellbaren Netzteils des Prüfstands.

**Was du tust:**

1. Versorge den Prüfstand über USB-C.
2. Versorge über die XT60-Buchse einen ESC (Electronic Speed Controller, Motorregler), während du seine Einstellungen programmierst, oder benutze sie als kleines Labornetzteil.
3. Schließe an die XT60-Buchse keinen Akku und kein Netzteil an.

### Zwei GND-Leitungen führen vom Panel zum IOmcu

Problem 6

**Was du siehst:** Das CAN-Kabel und das Heartbeat-Kabel enthalten je eine GND-Leitung.

**Warum:** Jedes Kabel führt seine eigene Rückleitung neben den Signalen. Beide Leitungen sind dasselbe Netz.

**Was du tust:** Schließe beide an. Für die Funktion genügt eine.

### Ein Messgerät zeigt eine Verbindung zwischen Pins des Carriers

Problem 7

**Was du siehst:** Das Messgerät piept oder zeigt am Carrier ohne Versorgung einen kleinen Widerstand.

**Warum:** Diese Werte sind am rbmod-Carrier normal:

| Zwischen | Messwert |
|---|---|
| J7 Pin 1 und Pin 2 | verbunden: beide +5V |
| J7 Pin 3 und Pin 4 | verbunden: beide GND |
| J9 Pin 1 und Pin 2 | verbunden: beide der Eingang des Phasenabgriffs |
| J4 Pin 1 (+3,3V) und Pin 4 (GND) | etwa 1,9kΩ, mit vertauschten Messleitungen etwa 500Ω |

**Was du tust:** Vergleiche deinen Wert mit der Tabelle. Eine direkte Verbindung zwischen J4 Pin 1 und Pin 4 oder zwischen J7 Pin 1 und Pin 3 ist ein Kurzschluss: Suche eine Lötbrücke, bevor du die Versorgung anschließt.

### Ein Messgerät zeigt etwa 225kΩ zwischen VCC\_PDMINI und VIN3+ des INA3221

Problem 8

**Was du siehst:** Kanal 1 und 2 zeigen eine direkte Verbindung, Kanal 3 nicht.

**Warum:** Das ist so vorgesehen. Kanal 1 und 2 messen die Servoschienen, die der PD mini speist. Kanal 3 misst die 5V der Programmierports, die ein eigener Wandler liefert, M7.

**Was du tust:** Miss VIN3+ gegen den Ausgang von M7. Das ist eine direkte Verbindung. Die Messleitungen selbst haben 0,1Ω bis 0,2Ω.

**Mehr:** [Der Strommonitor](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-strommonitor)

### Das Alarmband nennt den 4S-Akku, der den Prüfstand versorgt

Problem 105

**Was du siehst:** Eine Zeile im Alarmband nennt den Akku oder die Eingangsspannung, und ein roter Chip AKKU LEER oder KEIN 4S steht im Band.

**Warum:** SETUP > PANEL > 4S-LiPo-Wächter steht auf EIN, und der PD mini liest den USB-C-Eingang des Prüfstands bei 12,0V oder weniger, über 17,0V oder gar nicht. 12,0V sind 3,00V pro Zelle. Der Wächter schaltet nichts ab, und der Prüfstand zieht weiter Strom aus dem Akku.

**Was du tust:** Suche die Zeile in der Tabelle und tu, was dort steht.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Akku bei 11.9V, 2.97V pro Zelle: zu niedrig. Stecke den Akku ab.` | Der Akku hat seit 3s 3,00V pro Zelle oder weniger. Beende, was läuft, stecke den Akku ab und lade ihn. |
| `Eingang 9.9V: kein 4S-Akku oder zu tief entladen. Stecke den Akku ab.` | Der Eingang liegt unter 2,50V pro Zelle. Stecke den Akku ab und zähle seine Zellen. Ein 4S-Akku mit dieser Spannung ist zu tief entladen. |
| `Eingang 20.0V: zu hoch für einen 4S-Akku. Stecke ihn ab, ein voller hat 16.8V.` | Der Eingang liegt über 17,0V. Ein Akku mit 5 Zellen oder ein auf 20V gestelltes Ladegerät zeigt sich so. Stecke ihn ab. |
| `4S-Akku nicht überwacht: Messwert des PD mini fehlt. Prüfe den PD mini auf SUPPLY.` | Seit 10s kein Messwert. Schalte den PD mini in den OPTIONEN von SUPPLY ein und prüfe seine Kabel. Mit dem 15V-Ladegerät stelle den Wächter auf AUS. |

**Grenze:** Der Wächter liest die Spannung des ganzen Akkus, nicht die einzelner Zellen, und trennt ihn nicht.

**Mehr:** [Ein 4S-LiPo als Eingang](https://github.com/subtilitas/rcbench/wiki/Carrier-de#ein-4s-lipo-als-eingang)

### `ANTWORTET NICHT` oder `SIMULIERT: SCHALTE IN PD MINI EIN` auf SUPPLY

Problem 10

**Was du siehst:** Die Kopfzeile von SUPPLY zeigt einen dieser Texte oder `PD MINI OHNE PINS`. RECEIVER zeigt `PD MINI ANTWORTET NICHT` oder `KEIN PD MINI EINGERICHTET`.

**Warum:** Der PD mini steht in den Einstellungen auf AUS (die Vorgabe), seine Pins sind nicht gesetzt, seine beiden Signalleitungen sind vertauscht, oder die Baudraten sind verschieden.

**Was du tust:**

1. Öffne SUPPLY > OPTIONEN und scrolle zu PD MINI.
2. Stelle PD mini auf EIN.
3. Stelle PD mini TX auf den IOmcu-Pin, der mit DM des Moduls verbunden ist, und PD mini RX auf den Pin an DP. Auf dem rbmod-Carrier sind beide fest: TX GPIO 7, RX GPIO 6.
4. Stelle PD mini Baud auf AUTO.
5. Tippe auf SPEICHERN.

**Prüfung:** Die Kopfzeile von SUPPLY zeigt `ONLINE` und die Baudrate. Der Ausgang ist nach jedem Start AUS; das ist der Normalzustand.

**Mehr:** [Die Zeilen des PD mini](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#die-zeilen-des-pd-mini)

### Die Ausgangsspannung des PD mini lässt sich nicht höher stellen

Problem 11

**Was du siehst:** An einem Eingang mit 5V endet der Sollwert bei 4,3V.

**Warum:** Der PD mini setzt die Spannung nur herab. Sein Ausgang bleibt mindestens 0,7V unter dem Eingang.

**Was du tust:** Speise den PD mini aus einer USB-C-PD-Quelle mit höherer Spannung.

**Mehr:** [Netzteil](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#netzteil)

## Erster Start

### Welche Datei zu meiner Platine gehört

Problem 12

**Was du siehst:** Ein Release enthält mehrere Dateien für den IOmcu.

**Warum:** Die Pins der Platinen sind verschieden belegt. Jede Platine hat deshalb ihr eigenes Image.

**Was du tust:** Nimm die Datei für deine Platine. Sie ist für das erste Laden über USB.

| Platine | Datei | Im Archiv |
|---|---|---|
| Modul RP2350-CAN, von Hand verdrahtet | `rcbench-iomcu-install.uf2` | `rcbench-iomcu-vX.Y.Z.zip` |
| dasselbe Modul auf dem rbmod-Carrier | `rcbench-iomcu-rbmod-install.uf2` | `rcbench-iomcu-rbmod-vX.Y.Z.zip` |
| Servo Modul(9x) | `rcbench-iomcu-rsn9-install.uf2` | `rcbench-iomcu-rsn9-vX.Y.Z.zip` |
| Panel | `rcbench-panel-merged.bin` | `rcbench-panel-p4-vX.Y.Z.zip` |

**Mehr:** [Erster Lauf: Aus den Release-Assets](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#aus-den-release-assets)

### Der Web-Flasher meldet, dass der Browser kein Web Serial oder kein WebUSB hat

Problem 13

**Was du siehst:** `Dieser Browser kann keine Software auf eine Platine spielen.` und unter Technische Details `Dieser Browser hat weder Web Serial noch WebUSB.` Oder eine Aufgabe ist grau und nennt eines der beiden.

**Warum:** Der Web-Flasher schreibt über diese beiden Schnittstellen. Er läuft in Chrome oder Edge auf einem Desktop-Computer.

**Was du tust:** Öffne die Seite in Chrome oder Edge, oder flashe ohne Browser:

1. IOmcu: Stecke das USB-Kabel ganz ein. Halte BOOT, drücke RESET und lass es los, lass BOOT los. Das Modul zeigt das Laufwerk `RP2350`.
2. Kopiere die Installationsdatei für deine Platine auf das Laufwerk.
3. Panel: Schreibe `rcbench-panel-merged.bin` mit `esptool.py`. Der Befehl steht in [Erster Lauf](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#aus-den-release-assets).

### Das Laufwerk `RP2350` verschwindet nach dem Kopieren

Problem 14

**Was du siehst:** Das Laufwerk schließt sich, sobald die Datei kopiert ist. Manche Computer melden ein entferntes Laufwerk.

**Warum:** Das ist das normale Ende des Ladens. Das Modul startet in sein neues Image.

**Was du tust:** Nichts weiter. Zur Prüfung öffne den USB-Port des IOmcu in einem seriellen Terminal: Er schreibt alle 3s `rcbench-iomcu: running from slot A`.

**Mehr:** [Die Partitionstabelle des IOmcu](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#die-partitionstabelle-des-iomcu)

### Auf dem rbmod-Carrier lassen sich Pins ändern, oder PD mini TX und RX zeigen -1

Problem 15

**Was du siehst:** SETUP hat keine Kachel LAYOUT, und OUTPUTS zeigt eine Platine statt der Felder J2-1 bis J2-4. Das Panel fragt `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?`. Es kann auch `Generisches IOmcu-Image auf dem rbmod-Carrier. Installiere rcbench-iomcu-rbmod auf UPDATES.` zeigen.

**Warum:** Auf dem IOmcu läuft `rcbench-iomcu`, das Image für ein von Hand verdrahtetes Modul. Mit dem Image des Carriers sind die Pins fest.

**Was du tust:** Antworte mit JA, ohne das Gehäuse zu öffnen:

1. Steht die Frage nicht auf dem Bildschirm, öffne SETUP > IOMCU und tippe unter RBMOD-CARRIER auf ERNEUT FRAGEN. Das geht, solange SERVO und MOTOR AUS sind und nichts läuft.
2. JA öffnet UPDATES. Halte die Taste von Schritt 2 IOMCU 2s. Ist Schritt 1 PANEL offen, führt SCHRITT ÜBERSPRINGEN zu Schritt 2.
3. Nach dem Neustart hat SETUP die Kachel LAYOUT.

**Grenze:** Ohne RBMOD-CARRIER auf SETUP > IOMCU kann das Panel nicht fragen: Es antwortet kein IOmcu, oder er nimmt kein Update über CAN an. Lade `rcbench-iomcu-rbmod-install.uf2` über USB.

**Mehr:** [Das generische Image auf dem Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de#das-generische-image-auf-dem-carrier)

### Nach dem Flashen über USB fehlen die Einstellungen des Panels

Problem 16

**Was du siehst:** Das Panel startet mit seinen Vorgaben, und die Module sind nicht gebunden.

**Warum:** `rcbench-panel-merged.bin` an 0x0 überschreibt auch den Teil des Flash, in dem die Einstellungen liegen.

**Was du tust:**

1. Liegt eine Sicherung auf der Karte, öffne SETUP > SD CARD > Einstellungen laden.
2. Nimm beim nächsten Mal den Web-Flasher. Er behält die Einstellungen, solange „Einstellungen behalten“ unter Erweitert nicht abgewählt ist. Mit `esptool.py` nimm `@flash_args`.
3. Tippe vor dem Flashen auf SETUP > SD CARD > Einstellungen sichern. Ein Update über WLAN behält die Einstellungen.

**Mehr:** [Die Sicherung der Einstellungen](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sd-card-die-sicherung-der-einstellungen)

### Der IOmcu wird bei einem Start gefunden und beim nächsten nicht

Problem 17

**Was du siehst:** `KEIN IOMCU` bei manchen Starts, mit derselben Verdrahtung.

**Warum:** Die Versorgung kann zu schwach sein. Am USB-Port eines Computers oder an einem dünnen Kabel bricht die Spannung ein, während das Panel startet.

**Was du tust:**

1. Nimm bei einem von Hand verdrahteten Prüfstand für das Panel ein Ladegerät mit mindestens 3A bei 5V und ein kurzes Kabel.
2. Stelle beim rbmod-Carrier den USB-C-Trigger auf 15V und nimm ein USB-C-PD-Ladegerät mit mindestens 45W, das 15V bei 3A anbietet.
3. Startet der Prüfstand weiter unterschiedlich, gehe nach [`KEIN IOMCU` vor dem Menü](#kein-iomcu-vor-dem-menü) vor.

### `INA3221 antwortet nicht unter 0x40, eines unter 0x41. Stelle diese Adresse auf SENSORS ein.`

Problem 18

**Was du siehst:** diese Zeile im Alarmband, manchmal nur bei einzelnen Starts.

**Warum:** Die vier Lötbrücken A0 des Moduls von DAOKAI sind im Lieferzustand offen. Seine Adresse wechselt dann zwischen 0x40 und 0x41.

**Was du tust:** Schließe auf dem Modul die Brücke A0 nach GND. Die Adresse ist dann 0x40.

**Mehr:** [Strommonitore](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#8-strommonitore-ina228-ina3221)

### Eine Kachel im Menü zeigt `SIMULIERT`

Problem 19

**Was du siehst:** Die Marke steht auf der Kachel, obwohl Teile angeschlossen sind.

**Warum:** Die Quelle für die Werte dieser Seite ist nicht eingerichtet. Bei MOTOR & ESC ist das der Stromsensor, nicht der ESC. Ohne IOmcu an der Verbindung tragen auch MOTOR & ESC, SERVO und RECEIVER die Marke.

**Was du tust:** Richte die Quelle ein:

| Kachel | Quelle |
|---|---|
| MOTOR & ESC | INA228 EIN unter SETUP > SENSORS, oder unter SETUP > WIRELESS ein gebundenes Leistungsmodul mit Leistungsmodul EIN und INA228-Quelle NODE |
| SUPPLY | PD mini EIN auf SUPPLY > OPTIONEN unter PD MINI |
| BALANCE | Auswuchtmodul EIN und ein Modul gebunden unter SETUP > WIRELESS |
| RECEIVER | ein Release neuer als `v0.24.1-rc6` auf Panel und IOmcu, mit dem Modul RP2350-CAN |

**Mehr:** [Die Marke SIMULIERT](https://subtilitas.github.io/rcbench/help/de/overview.html)

## Verbindung zum IOmcu

### `KEIN IOMCU` vor dem Menü

Problem 20

**Was du siehst:** einen bernsteinfarbenen Balken mit `KEIN IOMCU` und `Kein IOmcu hat geantwortet.` Die Taste TIPPEN ZUM FORTFAHREN führt in das Menü in Simulation.

**Warum:** Am CAN-Bus (Controller Area Network) antwortet kein IOmcu. Er hat keine Versorgung, trägt kein rcbench-Image, oder die Leitungen erreichen ihn nicht.

**Was du tust:**

1. Schalte beide Platinen aus und miss zwischen CAN H und CAN L. Etwa 60Ω sind richtig. Bei 120Ω fehlt ein Abschluss.
2. Prüfe CAN H an CAN H, CAN L an CAN L und GND an GND. Pin 1 des Steckers H11 am Panel führt 5V, kein Signal.
3. Öffne den USB-Port des IOmcu in einem seriellen Terminal. Er schreibt alle 3s einen Bericht. Auf dem rbmod-Carrier sind die USB-Buchse des Moduls und die +5V des Carriers ein Netz: Trenne vorher die eigene Versorgung des Carriers.
4. Lies den Bericht:

| Die Konsole des IOmcu | Bedeutung |
|---|---|
| keine Zeilen oder kein serieller Port | es läuft kein Image: Lade die Installationsdatei erneut ([Welche Datei zu meiner Platine gehört](#welche-datei-zu-meiner-platine-gehört)) |
| `CAN did not answer on SPI` | der CAN-Controller auf dem Modul antwortet nicht: kein Fehler der Busleitungen |
| `rcbench-iomcu: CAN up`, `requests served` bleibt bei 0 | es kommt nichts an: Prüfe die drei Leitungen |
| `rcbench-iomcu: CAN up`, `requests served` steigt | die Anfragen kommen an, die Antworten kommen nicht zurück |

**Mehr:** [Die Verbindung in Betrieb nehmen](https://github.com/subtilitas/rcbench/wiki/Bringup-de#iomcu)

### Ein roter Bildschirm mit Testframes vor dem Menü

Problem 21

**Was du siehst:** `Kein Testframe kam zurück.`, `Testframes kamen mit veränderten Daten zurück.`, `Einige Testframes gingen verloren.` oder `Testframes gingen verloren: Teste noch einmal.`

**Warum:** Das Panel sendet bei jedem Start Testframes über den CAN-Bus. Sie kamen nicht oder verändert zurück.

**Was du tust:**

1. Arbeite die Liste auf dem Bildschirm von oben ab.
2. Starte das Panel neu. Der Test läuft erneut.
3. Willst du inzwischen das Menü sehen, halte 2s HALTEN ZUM BESTÄTIGEN. Der Prüfstand läuft in Simulation und steuert keinen Ausgang an.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Kein Testframe kam zurück.`

Problem 22

**Was du siehst:** der rote Balken `CAN-BUS-FEHLER` vor dem Menü. Die Überschrift ist `Kein Testframe kam zurück.` WAS DAS BEDEUTET lautet `Keine Antwort am Bus. Die beiden Platinen können keine Daten austauschen.`

**Warum:** kein Frame des Starttests ist über den Bus gekommen. Der IOmcu hat keinen Strom oder läuft mit einem anderen Release, CANH und CANL sind vertauscht, oder ein Abschlusswiderstand fehlt.

**Was du tust:** Prüfe in der Reihenfolge der Liste auf dem Bildschirm.

1. Lies die USB-Konsole des IOmcu: Sie meldet CAN up.
2. Verbinde CANH mit CANH und CANL mit CANL. Vertausche sie nicht.
3. Beide Platinen müssen Firmware aus demselben Release nutzen.
4. Miss bei ausgeschaltetem Prüfstand den Widerstand zwischen CANH und CANL. Etwa 60Ω sind richtig. Bei 120Ω fehlt einer der beiden Abschlusswiderstände.
5. Starte das Panel neu. Der Test läuft bei jedem Start erneut.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Testframes kamen mit veränderten Daten zurück.`

Problem 23

**Was du siehst:** der rote Balken `CAN-BUS-FEHLER` vor dem Menü. Die Überschrift ist `Testframes kamen mit veränderten Daten zurück.` WAS DAS BEDEUTET lautet `Frames kommen mit veränderten Daten an. Prüfe Verkabelung und Bit-Timing.`

**Warum:** Frames kommen über den Bus und kommen falsch an. Ein fehlender Abschlusswiderstand spiegelt sie, und der Abtastzeitpunkt oder das Bit-Timing der beiden Enden kann abweichen.

**Was du tust:** Prüfe in der Reihenfolge der Liste auf dem Bildschirm.

1. Schalte den Prüfstand aus. Prüfe auf etwa 60Ω zwischen CANH und CANL.
2. Bei 120Ω fehlt einer der beiden Abschlusswiderstände.
3. Halte die Stichleitung zu jeder Platine unter 30cm.
4. Verdrille CANH und CANL. Halte Abstand zu Motorleitungen.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Einige Testframes gingen verloren.`

Problem 24

**Was du siehst:** der rote Balken `CAN-BUS-FEHLER` vor dem Menü. Die Überschrift ist `Einige Testframes gingen verloren.` WAS DAS BEDEUTET lautet `Einige Frames gehen verloren. Der Bus meldet Fehler.`

**Warum:** der Bus ist grenzwertig. Frames, die mit Busfehlern verloren gehen, wurden auf der Leitung verfälscht: durch den Abschluss, das Timing oder die Länge.

**Was du tust:** Prüfe in der Reihenfolge der Liste auf dem Bildschirm.

1. Schalte den Prüfstand aus. Prüfe auf etwa 60Ω zwischen CANH und CANL.
2. Halte den gesamten Bus unter 5m und jede Stichleitung unter 30cm.
3. Verdrille CANH und CANL. Halte Abstand zu Motorleitungen.
4. Prüfe, ob alle Stecker richtig sitzen.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Testframes gingen verloren: Teste noch einmal.`

Problem 25

**Was du siehst:** der rote Balken `CAN-BUS-FEHLER` vor dem Menü. Die Überschrift ist `Testframes gingen verloren: Teste noch einmal.` WAS DAS BEDEUTET lautet `Frames kamen korrekt an, wurden aber ungelesen verworfen. Kein Verkabelungsfehler.`

**Warum:** die Frames kamen auf der Leitung korrekt an, und das Panel hat sie nicht rechtzeitig gelesen: Ein Empfangspuffer ist übergelaufen. Die Verkabelung ist nicht die Ursache.

**Was du tust:** Melde es mit den Zahlen.

1. Starte das Panel neu. Der Test läuft bei jedem Start erneut.
2. Kommt es wieder, fotografiere die Zahlen rechts auf dem Bildschirm und melde den Fehler.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Panel vom Bus getrennt.` oder `Panel verbindet sich neu.`

Problem 26

**Was du siehst:** der Bus-Fehler-Bildschirm öffnet sich, wenn eine Verbindung, die lief, 4s lang verloren war. Der Balken lautet `VERBINDUNG VERLOREN`, die Überschrift `Panel vom Bus getrennt.` oder `Panel verbindet sich neu.` WAS DAS BEDEUTET lautet `Zu viele Frames blieben unbestätigt. Der Controller sendet nicht mehr.` oder `Der Controller wartet vor dem Neuverbinden auf Busruhe. Warte 3s.` Bei SERVO oder MOTOR EIN bleibt der Bildschirm geschlossen; das Alarmband meldet dann die verlorene Verbindung.

**Warum:** zu viele Frames blieben unbestätigt, darum hat der CAN-Controller des Panels das Senden eingestellt. Er wartet vor dem Neuverbinden auf Busruhe. Eine fehlende Bestätigung hat mehrere Ursachen, darunter ein IOmcu ohne Strom und ein abgezogenes Kabel.

**Was du tust:** Warte. Das Panel verbindet sich von selbst neu.

1. Warte 3s. Das Panel versucht jede Sekunde, sich neu zu verbinden.
2. Kommt die Verbindung von selbst zurück, liegt kein Defekt vor.
3. Bleibt das Problem, fotografiere diese Seite und melde den Fehler. Prüfe den Strom des IOmcu und die CAN-Leitungen wie unter [`KEIN IOMCU` vor dem Menü](#kein-iomcu-vor-dem-menü).

**Mehr:** [Bus off](https://github.com/subtilitas/rcbench/wiki/Link-de#bus-off)

### `Verbindung antwortet nicht mehr.`

Problem 27

**Was du siehst:** der Bus-Fehler-Bildschirm mit dem Balken `VERBINDUNG VERLOREN` und der Überschrift `Verbindung antwortet nicht mehr.` WAS DAS BEDEUTET lautet `Der Controller ist am Bus, aber kein Gerät bestätigt seine Frames.` Die rechte Spalte lautet `läuft`.

**Warum:** der CAN-Controller des Panels ist am Bus, und kein Gerät bestätigt seine Frames. Der IOmcu ist aus, oder die Leitungen erreichen ihn nicht.

**Was du tust:** Prüfe in der Reihenfolge der Liste auf dem Bildschirm.

1. Prüfe die LED am IOmcu. Hat er noch Strom?
2. Prüfe, ob alle Stecker richtig sitzen.
3. Ist beides in Ordnung, fotografiere diese Seite.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `CAN-Controller des Panels ist gestoppt.` oder `Controller-Zustand nicht auslesbar.`

Problem 28

**Was du siehst:** der Bus-Fehler-Bildschirm mit dem Balken `VERBINDUNG VERLOREN` und einer dieser Überschriften. WAS DAS BEDEUTET lautet `Der Controller wurde nach dem Stopp nicht neu gestartet. Das ist ein Fehler im Panel.` oder `Der Treiber läuft nicht. Es können keine Daten gesendet werden.`

**Warum:** der Controller wurde nach dem Stopp nicht neu gestartet, oder sein Treiber läuft nicht, darum können keine Daten gesendet werden. Der Fehler liegt in der Firmware des Panels, nicht an der angeschlossenen Prüfstand-Hardware.

**Was du tust:** Melde es.

1. Fotografiere diese Seite und melde den Fehler.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `Geht nicht an: IOmcu ohne Heartbeat.`

Problem 29

**Was du siehst:** Die Zeile endet mit `Prüfe Leitung IO28-GPIO 3 oder STOP-Taster (FEHLER 10).` Mit der Einstellung für einen STOP-Taster lautet sie `Geht nicht an: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung, IO28 zu GPIO 3.`

**Warum:** Der IOmcu sieht keine Flanken auf der Heartbeat-Leitung. Die Leitung ist offen, oder ein STOP-Taster darin ist gedrückt.

**Was du tust:**

1. Löse den STOP-Taster.
2. Prüfe die Leitung von IO28 am Stecker P3 des Panels zu GPIO 3 des IOmcu. Auf dem rbmod-Carrier liegt GPIO 3 an J3.
3. Halte SERVO EIN oder MOTOR EIN erneut.

**Mehr:** [Der Heartbeat-Draht](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#3-der-heartbeat-draht)

### `Das Netzteil bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.`

Problem 30

**Was du siehst:** Das Band zeigt `FEHLER 01`, und das Netzteil schaltet nicht ein. Bei den 5V der Programmierports beginnt die Zeile mit `PROG 5V bleibt aus: Der IOmcu ist noch gestoppt.`

**Warum:** Die Verbindung war 200ms still, zum Beispiel bei einem Neustart des Panels. Der IOmcu hält seinen Failsafe, bis er gelöscht wird. Das 2s-Halten von EIN löscht ihn, aber nur bei SERVO und MOTOR AUS, mit FEHLER 01 als einzigem Fehler und ohne gehaltenen Programmierport.

**Was du tust:**

1. Drücke STOP. Alles bleibt aus, und kein Ausgang schaltet ein.
2. Halte STOP 2s. Das Lösen löscht den Failsafe.
3. Halte NETZTEIL EIN oder PROG 5V EIN erneut 2s. Ein Neustart ist nicht nötig.

**Mehr:** [Verhalten bei Linkausfall](https://github.com/subtilitas/rcbench/wiki/Link-de#verhalten-bei-linkausfall)

### `Das Netzteil bleibt aus: kein Heartbeat (FEHLER 10). Prüfe STOP-Taster und Heartbeat-Leitung.`

Problem 31

**Was du siehst:** Das Band zeigt `FEHLER 10`, und das Netzteil schaltet nicht ein. Bei den 5V der Programmierports lautet die Zeile `PROG 5V bleibt aus: kein Heartbeat am IOmcu. Prüfe STOP-Taster und Heartbeat-Leitung.` Mit Hardware-STOP auf EIN zeigt das Band HWSTOP, und die Zeile lautet `Das Netzteil bleibt aus: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung.`

**Warum:** Der IOmcu sieht keine Flanken auf der Heartbeat-Leitung. Die Leitung ist offen, oder ein STOP-Taster darin ist gedrückt. STOP am Panel hebt das nicht auf.

**Was du tust:**

1. Löse den STOP-Taster.
2. Prüfe die Leitung von IO28 am Stecker P3 des Panels zu GPIO 3 des IOmcu.
3. Halte NETZTEIL EIN oder PROG 5V EIN erneut 2s.

**Mehr:** [Der Heartbeat-Draht](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#3-der-heartbeat-draht)

### `Firmware von Panel und IOmcu passt nicht: Einschalten gesperrt. Aktualisiere über UPDATES.`

Problem 32

**Was du siehst:** diese Zeile im Alarmband. Der Splash markiert den Schritt IOmcu als fehlgeschlagen, neben der Version, die der IOmcu gemeldet hat.

**Warum:** der IOmcu meldet eine andere Hauptversion des Verbindungsprotokolls als das Panel. Das Panel behandelt ihn als abwesend: Die Verbindung bleibt unten, kein Schreibzugriff erreicht den IOmcu, und seine Ausgänge bleiben aus.

**Was du tust:** Bringe beide Platinen auf ein Release.

1. Öffne UPDATES.
2. Aktualisiere den IOmcu oder das Panel, so dass beide Firmware eines Releases nutzen. Startet kein Update über CAN, lade die Installationsdatei über USB ([Welche Datei zu meiner Platine gehört](#welche-datei-zu-meiner-platine-gehört)).

**Mehr:** [Protokoll](https://github.com/subtilitas/rcbench/wiki/Link-de#protokoll)

### `DER IOMCU HING UND STARTETE NEU: PULSE AUS. SCHALTE NEU EIN; KOMMT ES WIEDER, MELDE ES`

Problem 33

**Was du siehst:** diese Zeile im Alarmband, mit `FEHLER 80` im Band.

**Warum:** der Watchdog des IOmcu hat ihn neu gestartet, nachdem seine Hauptschleife 500ms stillstand. SERVO und MOTOR bekommen keine Pulse mehr, der Ausgang des Netzteils geht erst danach aus. Die Konsole des IOmcu schreibt `reset LOOP_WATCHDOG`.

**Was du tust:** Schalte neu ein, um weiterzumachen.

1. Halte SERVO EIN oder MOTOR EIN 2s. Der Fehler geht mit dem nächsten Einschalten, mit dem FAILSAFE LÖSEN von SERVO EIN + START oder mit dem Lösen von STOP.
2. Kommt es wieder, melde es mit der Version des IOmcu.

**Mehr:** [Schleifen-Watchdog des IOmcu](https://github.com/subtilitas/rcbench/wiki/Safety-de#schleifen-watchdog-des-iomcu)

## STOP und Sicherheitsstopps

### `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.`

Problem 34

**Was du siehst:** SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V EIN oder der Start eines Tests wird mit dieser Zeile abgelehnt. STOP bleibt rot in einem hellen Rahmen, und der Zustandschip im Band zeigt STOP.

**Warum:** ein STOP bleibt gesetzt, wenn der Finger abhebt, wenn der Bildschirm wechselt und wenn die Verbindung zurückkommt. Das Halten von SERVO EIN oder MOTOR EIN löst ihn nicht.

**Was du tust:** Löse den STOP.

1. Halte STOP 2s in einer ununterbrochenen Berührung. Die Füllung geht von Rot zur Farbe des Rahmens.
2. Halte SERVO EIN, MOTOR EIN, NETZTEIL EIN oder PROG 5V EIN erneut 2s. Nach dem Lösen bleibt alles aus.

**Grenze:** der IOmcu muss binnen 2s alle Ausgänge aus melden, und keine zweite Berührung darf das Halten stören ([STOP nicht gelöst](#stop-nicht-gelöst-nach-dem-halten)).

**Mehr:** [STOP: anhalten und lösen](https://github.com/subtilitas/rcbench/wiki/Stop-de)

### STOP nicht gelöst nach dem Halten

Problem 35

**Was du siehst:** das Band zeigt `STOP nicht gelöst: IOmcu meldete nicht binnen 2s alles aus. Halte STOP noch einmal 2s.` oder `STOP nicht gelöst: Zweite Berührung oder Touch-Aussetzer im Halten. Halte STOP 2s erneut.`

**Warum:** erste Zeile: Der IOmcu hat nicht binnen 2000ms alle Ausgänge als aus gelesen, darum bleibt die Sperre, und der Heartbeat bleibt zurückgehalten. Zweite Zeile: Eine zweite Berührung, ein verlorenes Touch-Ereignis oder ein Touch-Controller, der 100ms nicht antwortete, hat das Halten gestört.

**Was du tust:** Halte STOP noch einmal.

1. Halte STOP 2s in einer Berührung. Halte jeden anderen Finger vom Bildschirm fern.
2. Kommt die erste Zeile wieder, prüfe, ob der Ausgang des Netzteils und PROG 5V aus sind und die Verbindung steht.

**Mehr:** [STOP: anhalten und lösen](https://github.com/subtilitas/rcbench/wiki/Stop-de)

### `Das Bild stand 1s still, alles ist aus. Schalte neu ein; kommt es wieder, melde es.`

Problem 36

**Was du siehst:** diese Zeile im Alarmband, nachdem der Bildschirm wieder zeichnet.

**Warum:** die Render-Schleife bewegte sich 1000ms nicht, während SERVO oder MOTOR EIN war, der Ausgang des Netzteils an war oder ein Lauf an einem Servo Modul lief. Der Prüfstand hat sich selbst gestoppt wie bei STOP: Der Heartbeat fiel, und die Ausgänge schalteten ab.

**Was du tust:** Schalte neu ein, um weiterzumachen.

1. Halte SERVO EIN oder MOTOR EIN 2s. Eine Schleife, die sich erholt, schaltet nichts ein.
2. Kommt es wieder, melde es.

**Mehr:** [Watchdog der Render-Schleife](https://github.com/subtilitas/rcbench/wiki/Safety-de#watchdog-der-render-schleife)

### `Der Touchscreen antwortet nicht: Einschalten gesperrt. Schalte das Panel aus und ein.`

Problem 37

**Was du siehst:** diese Zeile im Alarmband nach dem Startbildschirm. Sie hat kein x.

**Warum:** der Touch-Controller hat beim Start nicht geantwortet. Der Alarm bleibt bis zum Neustart, weil keine Berührung zum Antippen da ist. SERVO und MOTOR sind nach dem Start AUS und gehen nicht an.

**Was du tust:** Starte das Panel neu.

1. Schalte das Panel aus und ein.

**Mehr:** [Das Alarmband](https://github.com/subtilitas/rcbench/wiki/Screens-de#das-alarmband)

### Das Panel ist nach einem Fehler oder nach einem Einbruch der Versorgungsspannung neu gestartet

Problem 38

**Was du siehst:** nach dem Startbildschirm zeigt das Alarmband `Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (PANIC).` oder `Panel neu gestartet: Versorgungsspannung eingebrochen (BROWNOUT). Prüfe Kabel und Netzteil.`

**Warum:** der letzte Reset des Panels war ein Fehler seiner Firmware (PANIC, INT\_WATCHDOG, TASK\_WATCHDOG, WATCHDOG oder CPU\_LOCKUP) oder ein Einbruch der Versorgungsspannung (BROWNOUT oder POWER\_GLITCH). Wie nach jedem Start sind SERVO und MOTOR AUS.

**Was du tust:** Richte dich nach dem Wort in der Klammer.

1. Nach einem Fehler der Firmware: Melde ihn mit dem Wort in der Klammer.
2. Nach einem Einbruch der Versorgungsspannung: Prüfe Kabel und Netzteil. Nimm ein kurzes Kabel und ein Ladegerät wie unter [Der IOmcu wird bei einem Start gefunden und beim nächsten nicht](#der-iomcu-wird-bei-einem-start-gefunden-und-beim-nächsten-nicht).

**Mehr:** [Ein Start im Fehlerprotokoll](https://github.com/subtilitas/rcbench/wiki/Screens-de#ein-start-im-fehlerprotokoll)

### `Einschalten gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.`

Problem 39

**Was du siehst:** SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V EIN oder der Start einer Programmierung wird mit einer Zeile dieser Art abgelehnt. Das Update des IOmcu lautet `Einschalten gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.`, das des C6-Funks `Einschalten gesperrt: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` und das eines Bluetooth-Geräts `Einschalten gesperrt: Ein Funkgerät wird aktualisiert. Warte, bis es fertig ist.` Die anderen drei lauten `Netzteil bleibt aus: das Dial-Update läuft. Warte, bis es fertig ist.`, `PROG 5V bleibt aus: das IOmcu-Update läuft. Warte, bis es fertig ist.` und `Programmierung nicht gestartet: das Modul-Update läuft. Warte, bis es fertig ist.`

**Warum:** ein Update läuft: das des IOmcu, des C6-Funks oder des Dial, des Leistungsmoduls oder des Auswuchtmoduls. Das WLAN startet währenddessen nicht. AUS, STOP und das VERLASSEN einer Programmierung werden nie abgelehnt.

**Was du tust:** Warte das Ende des Updates ab.

1. Warte, bis das Update endet. Das Panel zeigt seinen Fortschritt auf UPDATES.
2. Halte das EIN oder den Start der Programmierung erneut.

**Grenze:** wie lange ein Update dauert, ist nicht gemessen.

**Mehr:** [Das Update über SDIO](https://github.com/subtilitas/rcbench/wiki/C6-de#das-update-über-sdio)

### `Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`

Problem 40

**Was du siehst:** diese Zeile, wenn SERVO EIN oder MOTOR EIN gehalten wird, oder `PROG 5V bleibt aus: Eine Programmierung belegt einen Port. Tippe dort auf VERLASSEN.`, wenn PROG 5V EIN gehalten wird. Der Zustandschip im Band zeigt in Bernstein `PROG 2`, mit der Nummer des Ports, am rbmod-Carrier `PROG J1-3`.

**Warum:** eine Sitzung der Servoprogrammierung belegt einen Programmierport und seine 5V. SERVO und MOTOR gehen auf keiner Seite an, solange das gilt. Das Verlassen von SERVO behält den belegten Port.

**Was du tust:** Verlasse die Programmierung.

1. Öffne die Programmierung auf SERVO.
2. Tippe auf VERLASSEN.
3. Halte SERVO EIN, MOTOR EIN oder PROG 5V EIN erneut.

**Mehr:** [Der Programmierport](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-programmierport)

## Updates

### `IOmcu kann nicht über CAN aktualisiert werden. Installiere die Firmware einmal über USB.`

Problem 41

**Was du siehst:** diese Zeile im Alarmband nach einem Start.

**Warum:** Der Flash des IOmcu hat keine Partitionstabelle. Das ist bei 0.18.0 und älter so, und bei einem Image, das ohne seine Installationsdatei geladen wurde.

**Was du tust:**

1. Lade die Installationsdatei für deine Platine einmal über USB ([Welche Datei zu meiner Platine gehört](#welche-datei-zu-meiner-platine-gehört)).
2. Spätere Updates kommen vom Panel über CAN, auf UPDATES.

**Mehr:** [Der IOmcu über CAN](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#der-iomcu-über-can)

### `GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` auf einem Panel mit 0.23.18 oder älter

Problem 42

**Was du siehst:** Die Suche nach Updates endet mit dieser Zeile und einer der Zeilen in der Tabelle. Das Panel steht auf TESTING.

**Warum:** Diese Panels können die Liste der Releases nicht lesen:

| Zweite Zeile | Ursache |
|---|---|
| `Der Versionstext hat ein ungültiges Format.` | ein Release Candidate wie `v0.24.0-rc1` ist unter den 5 neuesten Releases |
| `Der Download ist zu groß für das Panel.` | Panels mit 0.21.0 bis 0.23.18: die Liste ist größer als 262.144 Bytes |

**Was du tust:** Installiere ein neueres Release von Hand:

1. Lade `rcbench-panel-p4-vX.Y.Z.bin` und `rcbench-panel-p4-vX.Y.Z.bin.sig` aus dem Release herunter.
2. Lade beide auf der WLAN-Seite des Panels hoch. Oder flashe das Panel mit dem [Web-Flasher](https://subtilitas.github.io/rcbench/flash/).
3. Danach findet das Panel neue Releases selbst. Die Einstellung STABLE ist nicht betroffen.

**Mehr:** [Updates](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#updates)

## Servo und Empfänger

### Ein Servo an J2 des rbmod-Carriers bewegt sich nicht

Problem 43

**Was du siehst:** Das Servo an J2 steht still, obwohl SERVO EIN ist.

**Warum:** PORT steht auf einem Programmierport von J1, die Position an J2 ist nicht als SERVO PWM zugeordnet, oder J2 hat keine Versorgung. Ein Image 0.24.0 oder älter nennt J2 in der Liste PORT `OUTPUTS`.

**Was du tust:**

1. Öffne SETUP > OUTPUTS, wähle SERVO PWM und tippe auf das Feld der Position, J2-1 bis J2-4.
2. Öffne SERVO, tippe auf PORT und wähle `J2 SERVOAUSGÄNGE`.
3. J2 bekommt seine Versorgungsspannung vom PD mini. Richte ihn ein ([`ANTWORTET NICHT`](#antwortet-nicht-oder-simuliert-schalte-in-pd-mini-ein-auf-supply)).
4. Halte SERVO EIN 2s.

**Mehr:** [Carrier: Am Panel](https://github.com/subtilitas/rcbench/wiki/Carrier-de#am-panel)

### Der Servotest steuert den falschen Anschluss an

Problem 44

**Was du siehst:** Das Servo steht still, und ein anderes bewegt sich.

**Warum:** Der Servotester steuert entweder die Servoausgänge oder einen Programmierport an, nie beides. Er behält die Wahl über einen Neustart.

**Was du tust:**

1. Lies die Taste PORT auf SERVO. Sie nennt, was angesteuert wird, zum Beispiel `J2-1,2 SERVO PWM` am rbmod-Carrier oder `GPIO 2 SERVO PWM` an einem Modul.
2. Stecke das Servo an diesen Anschluss, oder tippe auf PORT und wähle den richtigen.

**Mehr:** [Der Programmierport](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-programmierport)

### J1-1 liegt nicht an der ersten Position von J1

Problem 45

**Was du siehst:** Das Servo steckt an Position 1 von J1, PORT zeigt `J1-1 PROG-PORT`, und eine andere Position bewegt sich.

**Warum:** Der Carrier ist ein V1, und das Panel führt ihn als V2 ([V1 oder V2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#v1-oder-v2)), oder auf dem Panel läuft ein älteres Image. Ein Image `v0.24.2-rc2` oder älter zählt von rechts, eines 0.24.0 oder älter gibt den Ports andere Nummern; bei einem V2:

| J1 von links | GPIO | Nach `v0.24.2-rc2` | `v0.24.1-rc1` bis `v0.24.2-rc2` | 0.24.0 und älter |
|---|---|---|---|---|
| 1 | 15 | J1-1 | J1-4 | PROG-PORT 3 |
| 2 | 14 | J1-2 | J1-3 | PROG-PORT 2 |
| 3 | 13 | J1-3 | J1-2 | PROG-PORT 1 |
| 4 | 0 | J1-4 | J1-1 | PROG-PORT 4 |

**Was du tust:** Öffne SETUP > LAYOUT. Die Seite zeichnet J1 und J2 mit den Namen der laufenden Firmware. Von vorne gesehen liegt Position 1 links.

**Mehr:** [Die Stecker J1 und J2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-stecker-j1-und-j2)

### Wie herum ein Servostecker an J1 und J2 gehört

Problem 46

**Was du siehst:** drei Pins übereinander, ohne Führung für den Stecker.

**Warum:** Die Anschlüsse sind offene Stiftleisten.

**Was du tust:** Stecke das Servo beim rbmod V2 mit der Signalleitung nach oben. Signal liegt oben, + in der Mitte, GND unten. Beim V1 steckst du es mit der Signalleitung nach unten: GND liegt oben, Signal unten.

**Mehr:** [Die Stecker J1 und J2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-stecker-j1-und-j2)

### Ein Servo an J1 hat Spannung und bewegt sich nicht

Problem 47

**Was du siehst:** PROG 5V zeigt EIN, der gewählte PROG-PORT ist die Position des Servos, und das Servo bekommt keinen Puls.

**Warum:** Der Carrier ist ein V1, und das Panel führt ihn als V2. Die zwei verbinden die Positionen von J1 in anderer Reihenfolge mit den GPIOs.

**Was du tust:** Schalte SERVO, MOTOR und alle Versorgungen aus. Öffne SETUP > LAYOUT und tippe bei CARRIER auf V1. Wähle danach den PROG-PORT der Position des Servos erneut.

**Mehr:** [V1 oder V2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#v1-oder-v2)

### Ein Servo an J1 hat keine Spannung

Problem 48

**Was du siehst:** 0V zwischen + und GND an J1.

**Warum:** Die 5V der Programmierports sind aus, bis eine Seite sie einschaltet. Beim Verlassen dieser Seite gehen sie wieder aus.

**Was du tust:** Halte die Taste 2s, die zu deiner Aufgabe gehört:

| Aufgabe | Taste |
|---|---|
| das Servo auf LIVE, SWEEP oder RUDER bewegen | SERVO EIN |
| ein Servo auf KST oder HITEC auslesen oder programmieren | VERBINDEN, bei SERVO und MOTOR AUS |
| jeder andere Zweck | PROG 5V EIN auf SUPPLY |

**Mehr:** [Der Programmierport](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-programmierport)

### `INA3221 0x40 CH2 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.`

Problem 49

**Was du siehst:** diese Zeile, während sich ein Servo bewegt. Die Zahl nach CH ist der Kanal.

**Warum:** Der Shunt des Moduls mit 0,1Ω misst bis 1,638A. Ein größeres Servo zieht zu Beginn einer Bewegung für einige ms mehr. Der Wert ist eine Untergrenze. Der Prüfstand bleibt eingeschaltet.

**Was du tust:** Um höhere Ströme der Servoschienen zu messen:

1. Schalte die Versorgung aus und löte je einen zweiten Shunt mit 0,1Ω auf den von CH1 und den von CH2.
2. Stelle auf SETUP > SENSORS 0x40 CH1 Shunt und 0x40 CH2 Shunt auf 50.0mΩ. Der Messbereich reicht dann bis 3,28A.
3. Um nur die Zeile auszublenden, stelle Messbereichswarnung auf SETUP > SENSORS > SENSORBUS auf AUS.

**Mehr:** [Vollausschlag der Schienenkanäle](https://github.com/subtilitas/rcbench/wiki/Carrier-de#vollausschlag-der-schienenkanäle)

### RECEIVER zeigt `KEIN SIGNAL`

Problem 50

**Was du siehst:** Die Spuren bleiben mit angeschlossenem Empfänger leer.

**Warum:** Es kommen keine Frames an. Der Empfänger hat keinen Strom, steckt an einem anderen Port oder sendet einen Bus, auf den die Seite nicht hört. Releases bis `v0.24.1-rc6` haben keinen Empfängereingang: Sie zeigen bei jedem Empfänger `KEIN SIGNAL`.

**Was du tust:**

1. Schließe den Empfänger an eine Position von J1 an.
2. Wähle auf RECEIVER diesen Port und den Bus `AUTO`.
3. Halte PROG 5V EIN 2s.
4. Schalte den Sender ein. Manche Empfänger senden ohne ihn nichts.
5. Lies die Zeile unter `KEIN SIGNAL`. Sie nennt den Grund.

**Mehr:** [Einen Empfänger anschließen](https://github.com/subtilitas/rcbench/wiki/Receivers-de#einen-empfänger-anschließen)

### Das Band nennt den AS5600

Problem 51

**Was du siehst:** das Band zeigt eine der vier Zeilen der Tabelle, jeweils eine.

**Warum:** der Ausgangsencoder AS5600 ist auf SENSORS freigegeben. Das Band nennt den Zustand seiner Kabel und seines Magneten.

| Meldung | Ursache |
|---|---|
| `Der AS5600 antwortet nicht unter 0x36. Prüfe die Kabel oder schalte ihn auf SENSORS aus.` | freigegeben und 2,5s nach der Übernahme seiner Einstellung ohne Antwort, oder er hat geantwortet und schweigt seitdem |
| `AS5600 erkennt keinen Magneten. Prüfe den Magneten an der Servoabtriebswelle.` | er antwortet, ein Winkel wurde gelesen, und das Bit für den erkannten Magneten ist gelöscht. GEMESSEN zeigt `---`, und ein Lauf protokolliert und bewertet keinen Winkel |
| `AS5600: Magnetfeld zu schwach. Bringe den Magneten näher heran.` | das Bit für den erkannten Magneten und das Bit für zu schwach sind gesetzt. Der Winkel wird benutzt |
| `AS5600: Magnetfeld zu stark. Vergrößere den Abstand zum Magneten.` | das Bit für den erkannten Magneten und das Bit für zu stark sind gesetzt. Der Winkel wird benutzt |

**Was du tust:** Tue, was die Zeile sagt.

1. Bei der ersten Zeile: Prüfe die Kabel des AS5600, oder schalte ihn auf SENSORS aus.
2. Bei den anderen Zeilen: Rücke den Magneten an der Servoabtriebswelle näher heran oder weiter weg, bis die Zeile verschwindet.

**Mehr:** [SENSORS: der Ausgangsencoder](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sensors-der-ausgangsencoder)

## Servoprogrammierer

### VERBINDEN im Hitec-Programmierer endet mit einer Zeile, oder ein Auslesen endet

Problem 52

**Was du siehst:** eine Zeile auf der Seite HITEC nennt den IOmcu, den Port, STOP oder ein Protokoll, oder sagt, dass das Servo nicht antwortete, dass eine Antwort beschädigt war oder dass ein Schritt endete.

**Warum:** die Firmware des IOmcu ist 0.21.1 oder neuer, der Port nennt einen Pin, SERVO und MOTOR sind AUS, und kein STOP ist gesetzt. Der IOmcu lehnt VERBINDEN ab, wenn eines davon nicht zutrifft, und kann eine Sitzung von sich aus beenden. Der Programmierer liest das Servo Register für Register: Ein Auslesen, das bei jedem Versuch scheitert, ein ABBRECHEN oder ein STOP beendet den Schritt, und die Werte im Panel bleiben, wie sie vorher waren.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Danach verbinde erneut oder tippe auf ALLES AUSLESEN. Wo VERBINDEN eine Versorgung einschaltet, zeigt die Taste 2s HALTEN: VERBINDEN und braucht 2s Halten.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Dieser IOmcu kann noch kein Hitec-Servo programmieren: Aktualisiere ihn.` | Die Firmware des IOmcu ist älter als 0.21.1. Die zweite Zeile lautet `Aktualisiere den IOmcu auf Version 0.21.1 oder neuer.` |
| `Der Port ist belegt: Beende KST, ESC, Empfänger, Ausgang oder Update, oder trenne einen BEC.` | Ein anderer Ausgang, eine Programmierung, der Empfänger oder ein Update belegt den Port, oder die Plusader eines BEC ist angeschlossen. |
| `Gestoppt: Drücke STOP, dann halte ihn 2s.` | Ein STOP ist gesetzt. Löse ihn, dann tippe auf VERBINDEN. |
| `Der IOmcu ist noch von vorhin gestoppt und lehnte ab.` | Der Schritt wurde abgelehnt, weil der IOmcu noch von vorhin gestoppt ist. Mit FEHLER 10 im Band nennt die Zeile den STOP-Taster und die Heartbeat-Leitung. An einem Port des Servo Moduls nennt die zweite Zeile SERVO EIN auf LIVE. |
| `Der IOmcu beendete das Programmieren, der Port ist im Testermodus: Nutze VERBINDEN.` | Der Port ging ohne Befehl dieses Panels zurück auf PWM. |
| `Der IOmcu antwortete nicht rechtzeitig: Prüfe das CAN-Kabel, dann ALLES AUSLESEN.` | Ein Befehl wurde nicht innerhalb von 2000ms angenommen, oder eine Anfrage hatte nach 30.000ms kein Ergebnis. |
| `Der IOmcu hat keinen Platz für die Leitung: Schalte auf OUTPUTS ein Protokoll aus.` | Für den Port wurde keine freie Leitung gefunden. |
| `Das Netzteil hat den POWER-Befehl nicht ausgeführt. Prüfe den PD mini.` | POWER endete mit SUPPLY, und der PD mini tat nicht, was verlangt war. |
| `Der IOmcu kann diesen Schritt gerade nicht: Tippe auf VERLASSEN, dann VERBINDEN (Code 7).` | Eine Ablehnung ohne eigene Meldung. Die Zahl ist der Code des IOmcu. |
| `Das Servo antwortete bei 0x32 nicht: Prüfe den Stecker, dann ALLES AUSLESEN.` | Jeder Versuch bei einer Adresse scheiterte. Prüfe den Stecker, dann tippe auf ALLES AUSLESEN. |
| `Die Antwort des Servos war beschädigt: Der Prüfstand liest erneut (Code 14).` | Ein Versuch scheiterte. Der Prüfstand liest erneut. Die Zahl ist ein Code des Fehlers. |
| `Noch nicht ausgelesen. Tippe auf VERBINDEN, das liest alle Werte aus.` | Das Servo wurde noch nicht ausgelesen. VERBINDEN liest alle Werte. |
| `ABBRECHEN beendete diesen Schritt: Tippe zum Fortsetzen auf ALLES AUSLESEN.` | ABBRECHEN beendete den Schritt. |
| `Gestoppt. Der Pin ist frei. Tippe auf LÖSEN zum Fortsetzen oder auf VERLASSEN.` | Der Prüfstand wurde ausgeschaltet. Der Pin ist frei. LÖSEN setzt fort. |
| `Gestoppt. Der Pin ist frei. Drücke STOP, dann halte ihn 2s.` | Ein STOP ist gesetzt. Der Pin ist frei. Löse den STOP. |

**Mehr:** [Hitec-Programmer: Meldungen](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer-de#meldungen); [Hitec-Programmer: STOP, Ausschalten und eine verlorene Verbindung](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer-de#stop-ausschalten-und-eine-verlorene-verbindung)

### Der Hitec-Programmierer nimmt eine Änderung oder ein Verlassen nicht an

Problem 53

**Was du siehst:** ein Tippen auf einen Wert, auf VERLASSEN oder ein Schreiben endet mit einer Zeile zum Wert oder zu ungeschriebenen Änderungen.

**Warum:** eine Änderung ändert einen Entwurf im Panel, und das Tastenfeld nimmt nur Werte an, die die Einstellung zulässt. Der Wert einer Nachbarzelle kann eine Änderung sperren. Nichts erreicht das Servo vor dem 2s-Halten auf n WERTE SCHREIBEN.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Diese Einstellung nimmt den Wert nicht an: Wähle einen anderen.` | Der Wert liegt außerhalb des Bereichs oder der Schritte der Einstellung. Das Tastenfeld zeigt den Bereich. |
| `Nur Anzeige: Der Prüfstand schreibt diesen Wert nicht.` | Die Zeile dient nur der Anzeige. |
| `Ein Nachbarwert passt nicht, nichts geändert: Tippe auf ALLES AUSLESEN, dann versuche es neu.` | Ein Nachbarwert passt nicht. Nichts wurde geändert. Tippe auf ALLES AUSLESEN, dann versuche es neu. |
| `Ein benötigter Wert wurde nicht ausgelesen. Tippe auf ALLES AUSLESEN.` | Ein Wert, den die Änderung braucht, wurde nicht ausgelesen. Tippe auf ALLES AUSLESEN. |
| `Die Reihenfolge stimmt nicht: Setze ENDE LINKS unter NEUTRAL unter ENDE RECHTS.` | Bei einem Servo der D-Serie müssen die drei Positionen in der Reihenfolge ENDE LINKS, NEUTRAL, ENDE RECHTS stehen. |
| `DREHRICHTUNG spiegelt die Positionen. Eine läge außerhalb von 1 bis 16383.` | DREHRICHTUNG spiegelt NEUTRAL und beide Enden. Eines davon läge außerhalb von 1 bis 16383. |
| `Geänderte Werte sind noch nicht geschrieben. Schreibe sie zuerst oder verwirf sie unter WEITERES.` | Änderungen stehen im Entwurf. Schreibe sie oder verwirf sie unter WEITERES. |
| `Prüfsumme von 0x00-0x1C falsch: Servo ignoriert evtl. PWM oder zieht viel Strom. Nutze PRÜFSUMME REPARIEREN.` | Die gespeicherten Werte eines klassischen Servos summieren sich nicht zu 0 modulo 256. PRÜFSUMME zeigt `FALSCH`. WEITERES > PRÜFSUMME REPARIEREN schreibt den Ausgleichswert. |

**Mehr:** [Hitec-Programmer: Ändern](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer-de#ändern)

### Der Hitec-Programmierer meldet, dass ein Schreiben nicht geprüft wurde oder unterbrochen war

Problem 54

**Was du siehst:** eine Zeile auf der Seite HITEC nach einem Schreiben nennt das Register, den gespeicherten Wert oder das Speichern. Die Schreibfreigabe ist geschlossen.

**Warum:** ein Schreiben, das auf irgendeine Art außer geprüft endet, schließt die Freigabe. Der Vermerk des Schreibens steht auf der Karte, bis ein Schreiben oder ZURÜCKSPIELEN geprüft endet oder bis er verworfen wird. Solange er steht, werden n WERTE SCHREIBEN und PRÜFSUMME REPARIEREN abgelehnt.

**Was du tust:** tippe auf ALLES AUSLESEN. Die Zeile nach dem Auslesen vergleicht das Servo mit dem Vermerk. Nennt sie ZURÜCKSPIELEN, spiele die Werte vor dem Schreiben zurück oder verwirf den Vermerk, wenn er zu einem anderen Servo gehört.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Servowerte stimmen nach dem Schreiben nicht überein. Tippe auf ALLES AUSLESEN.` | Das Zurücklesen fand andere Werte als die des Entwurfs. Der Vermerk steht. |
| `Schreiben bei Register 0x54 unterbrochen. Tippe auf ALLES AUSLESEN.` | Das Servo nahm die Register der D-Serie vor diesem an. Es ist nichts gespeichert. |
| `Schreiben vor dem Speichern im Servo unterbrochen. Tippe auf ALLES AUSLESEN.` | Das Servo nahm die Register an und speicherte sie nicht. |
| `Schreiben nach dem Speichern, vor dem Neustart unterbrochen. Tippe auf ALLES AUSLESEN.` | Das Servo speicherte die Register. Der Neustart steht aus. |
| `Alle Werte gesendet. Ihre Prüfung wurde unterbrochen. Tippe auf ALLES AUSLESEN.` | Das Servo nahm alle Werte an. Das Zurücklesen endete nicht. |
| `Schreiben bei gespeichertem Wert 0x06 unterbrochen. Tippe auf ALLES AUSLESEN.` | Das Servo hält die neue Zelle womöglich ohne ihren Ausgleich. Die zweite Zeile lautet `Das Servo ignoriert evtl. PWM oder zieht viel Strom. Nutze nach ALLES AUSLESEN PRÜFSUMME REPARIEREN.` |
| `Gespeicherter Wert 0x06 ist geschrieben, seine Prüfsumme in 0x1C nicht. Tippe auf ALLES AUSLESEN.` | Das Servo hält die neue Zelle und den alten Ausgleich, die Prüfsumme ist also falsch. Dieselbe zweite Zeile folgt. |
| `Benutze dieses Servo nicht. ZURÜCKSPIELEN stellt die Werte vor dem Schreibvorgang wieder her.` | Nach dem Auslesen hält das Servo teils alte, teils neue Werte. Die erste Zeile lautet `Das Servo enthält alte und neue Werte gemischt.` |
| `Schreiben und PRÜFSUMME REPARIEREN gesperrt. Spiele unter ZURÜCKSPIELEN Werte zurück oder verwirf den Vermerk.` | Ein Vermerk steht. Spiele die gesicherten Werte zurück oder verwirf den Vermerk. |
| `HITEC.TXT auf der Karte ist nicht lesbar, das Panel übergeht sie. Lösche sie am Computer.` | Die Prüfung des Vermerks `HITEC.TXT` schlägt fehl, und das Panel benutzt ihn nicht. Lösche die Datei am Computer. |

**Mehr:** [Hitec-Programmer: Der Vermerk eines Schreibvorgangs](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer-de#der-vermerk-eines-schreibvorgangs)

### Der Hitec-Programmierer speichert eine Datei nicht oder lädt sie nicht

Problem 55

**Was du siehst:** eine Zeile auf der Seite HITEC nach einem Speichern, Laden oder ZURÜCKSPIELEN nennt die Karte, die Datei oder das Servo.

**Warum:** eine Servodatei ist eine Textdatei in `BENCH/HITEC/CONF` der SD-Karte des Panels und heißt `HITEC001` bis `HITEC999`. Das Panel prüft vor dem Laden ihre Prüfsummenzeile, ihre Serie und ihr Layout. Eine von Hand geänderte Datei lässt sich nicht laden. Ein Zurückspielen startet nur für das Servo, aus dem das Backup stammt.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Nicht gespeichert: Nimm den Schreibschutz weg. Hilft das nicht, prüfe BENCH/HITEC/CONF am Computer.` | Die Karte ist schreibgeschützt, oder `BENCH`, `BENCH/HITEC` oder `BENCH/HITEC/CONF` ist auf der Karte eine Datei und kein Ordner. Nimm den Schreibschutz weg. Hilft das nicht, prüfe die Ordner am Computer. |
| `Die Datei ist beschädigt, ihr Ende fehlt: Wähle eine andere.` | Die Datei endet vor ihrer Prüfzeile. Die zweite Zeile lautet `Von Hand geänderte Dateien gehen nicht: Wähle eine, die der Prüfstand gespeichert hat.` |
| `1 gespeicherter Wert außerhalb der Einstellungen weicht ab. Er wird nicht geladen.` | Ein Wert außerhalb der Einstellungen weicht zwischen Datei und Servo ab. Er wird nicht geladen. |
| `Halte nur, wenn dies das Servo des Backups ist: Der Prüfstand kann es nicht prüfen.` | ZURÜCKSPIELEN: Ein Servo der D-Serie hat kein Seriennummernregister, das der Prüfstand kennt, und ein klassisches Servo hat vielleicht keine Seriennummer. Das 2s-Halten bestätigt das Gerät. Halte nur, wenn es das Servo des Backups ist. |
| `Nicht gestartet, evtl. ist es nicht das Servo des Backups: Verbinde dieses, lies es aus.` | ZURÜCKSPIELEN startete nicht, weil dies nicht sicher das Servo des Backups ist. Verbinde das Servo des Backups und lies es aus. Die zweite Zeile lautet `Bestätige es mit 2s Halten auf der Seite ZURÜCKSPIELEN.` |
| `2 gespeicherte Werte außerhalb der Einstellungen weichen ab. Sie werden nicht geladen.` | Werte außerhalb der Einstellungen weichen zwischen Datei und Servo ab. Sie werden nicht geladen. Die Zeile für einen Wert lautet `1 gespeicherter Wert außerhalb der Einstellungen weicht ab. Er wird nicht geladen.` |
| `Werte außerhalb der Einstellungen, nicht geschrieben: 1.` | Auf der Seite von VERLASSEN: Geladene Zellen, die zu keiner Einstellung gehören, werden gezählt und nicht geschrieben. |

**Mehr:** [Hitec-Programmer: Servodateien](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer-de#servodateien)

### SERVO BEWEGEN oder ANSCHLAG SUCHEN im Hitec-Programmierer endet mit einer Zeile

Problem 56

**Was du siehst:** eine Zeile auf der Seite HITEC nennt ein blockiertes Servohorn, einen Strom, den AS5600, die Versorgung oder eine Suche, die keinen Anschlag fand.

**Warum:** SERVO BEWEGEN bewegt das Servohorn durch Befehle und beurteilt jeden Durchlauf. Ein Klemmen setzt das Horn auf die letzte freie Position abzüglich 75 Zählwerte (1,0°) Richtung NEUTRAL zurück und beendet die Schleife. Ein Klemmen ist kein Fehler, und die Versorgung bleibt ein. Ein hartes Ende schließt die Schreibfreigabe bis ALLES AUSLESEN.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Servo bei 6000 blockiert, zurück auf 6167. Drücke STOP, bevor du das Servohorn anfasst.` | Die Position bleibt mehr als 150 Zählwerte hinter einem Befehl zurück, der steht oder nach außen geht, bei 2 Durchläufen hintereinander. |
| `0.4s lang 800mA oder mehr, zurück auf 6167. Drücke STOP, bevor du das Servohorn anfasst.` | Der Strom des PD mini bleibt 400ms bei 80% der Strombegrenzung der Sitzung oder darüber. |
| `Der AS5600-Winkel folgt nicht, zurück auf 6167. Drücke STOP, bevor du das Servohorn anfasst.` | Der AS5600-Winkel bewegt sich weniger als die Hälfte einer befohlenen Änderung von 3° oder mehr. |
| `Die Servoversorgung ging aus, SERVO BEWEGEN ist beendet: Schalte sie ein, dann VERBINDEN.` | Der Ausgang des PD mini zeigt aus oder liefert keinen Wert. |
| `Der AS5600 schweigt, SERVO BEWEGEN ist beendet: Prüfe seine Kabel und SENSORS.` | Ein Messwert des AS5600 vom Start ist weg. |
| `Nach SERVO BEWEGEN sind die Servowerte nicht bekannt. Tippe vor dem Schreiben auf ALLES AUSLESEN.` | Ein hartes Ende ließ die Servowerte unbekannt. Die Schreibfreigabe bleibt zu, bis ALLES AUSLESEN läuft. |
| `In 40s kein Anschlag gefunden. Die Suche endete bei 3100.` | 40s nach dem Tippen, der Weg zu NEUTRAL eingeschlossen, fanden kein Klemmen. Die Änderungen bleiben unverändert. |
| `ANSCHLAG SUCHEN beendet. Die Änderungen sind unverändert.` | Ein zweites Tippen auf die Taste beendete die Suche. Die Änderungen bleiben unverändert. |
| `Anschlag bei 8152, zu nah an NEUTRAL, nichts geändert: Prüfe Servohorn und Gestänge.` | Das Klemmen liegt dort, wo der Endpunkt nicht außerhalb von NEUTRAL läge. Die Änderungen bleiben unverändert. |

**Mehr:** [Hitec: SERVO BEWEGEN und ANSCHLAG SUCHEN](https://github.com/subtilitas/rcbench/wiki/HitecMove-de)

### VERBINDEN im Servoprogrammierer endet mit einer Zeile zum Port oder zur Versorgung

Problem 57

**Was du siehst:** die Zeile unter VERBINDEN auf der Seite KST nennt den Port, die Spannung, den Strom oder den PD mini, und es beginnt keine Sitzung.

**Warum:** der IOmcu oder das Panel lehnt VERBINDEN ab, bevor die Sitzung beginnt. Der Port hat keinen Pin, existiert nicht oder ist belegt, SERVO oder MOTOR ist EIN, oder das Netzteil kann die Programmierspannung und den Strom nicht liefern, die die Sitzung am PD mini einstellt.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Verbinde danach erneut. Wo VERBINDEN eine Versorgung einschaltet, zeigt die Taste 2s HALTEN: VERBINDEN und braucht 2s Halten.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Dieser PROG-PORT hat keinen Pin: Gib ihm einen auf OUTPUTS.` | Der IOmcu hat für diesen Port keinen Pin, oder ein Slot von OUTPUTS belegt ihn. Gib dem Port auf OUTPUTS einen Pin. |
| `Diesen Port hat der IOmcu nicht: Tippe auf PORT und wähle einen anderen.` | Der IOmcu hat weniger Ports als der verlangte. Tippe auf PORT und wähle einen anderen. |
| `Der Port ist belegt: Beende Ausgang, Programmierung oder Update, oder trenne die Plusader des BEC.` | Ein anderer Ausgang, eine Programmierung oder ein Update belegt den Port, oder die Plusader eines BEC ist angeschlossen. Tu, was die Zeile sagt. |
| `SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.` | SERVO oder MOTOR ist EIN oder schaltet gerade ein. Der IOmcu lehnt dasselbe von sich aus ab. Tippe auf SERVO AUS oder MOTOR AUS, dann auf VERBINDEN. |
| `Programmierspannung oder -strom überschreitet die SUPPLY-Grenzen.` | PROGRAMMIERSPANNUNG liegt über der Spannungsgrenze der Seite SUPPLY, oder STROMBEGRENZUNG über deren Stromgrenze. Es wird nichts gesendet. Die zweite Zeile lautet `Senke den Wert unter WEITERES oder erhöhe die Grenze. Es wurde nichts übernommen.` |
| `Das Netzteil kann diese Spannung oder diesen Strom nicht: Senke den Wert unter WEITERES.` | Die Spannung liegt über 8,4V, die Strombegrenzung außerhalb von 50mA bis 3000mA, oder die Spannung der Sitzung liegt weniger als 0,7V unter der Eingangsspannung des PD mini. Die Versorgung bleibt, wie sie ist. Senke den Wert unter WEITERES. |
| `Die Versorgung liegt unter 4.8V, zu wenig zum Programmieren: Stelle mindestens 4.8V ein.` | Die Programmierspannung oder die Spannung eines eingeschalteten Ausgangs liegt unter 4,8V. Die Versorgung bleibt, wie sie ist. Stelle mindestens 4,8V ein. |
| `Der PD mini antwortet nicht oder ist aus: Prüfe seine Kabel und OPTIONEN auf SUPPLY.` | Der PD mini antwortet nicht oder ist aus. Prüfe seine Kabel und OPTIONEN auf SUPPLY. |
| `Die Versorgung hat nicht innerhalb von 3000ms geschaltet. Prüfe die Versorgung.` | Der PD mini zeigte innerhalb von 3000ms nicht den verlangten Wert. Der Port ist wieder in PWM, und ein Ausgang, den dieses VERBINDEN einschaltete, ist wieder aus. Prüfe die Versorgung. |
| `Kein Servo verbunden. Tippe zuerst auf VERBINDEN.` | Ein Bedienelement, das eine Sitzung braucht, wurde getippt, während kein Servo verbunden ist. Tippe auf VERBINDEN. |

**Mehr:** [Servoprogrammierer: Der Port](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#der-port)

### VERBINDEN im Servoprogrammierer meldet, dass der IOmcu noch gestoppt ist

Problem 58

**Was du siehst:** die Zeile unter VERBINDEN oder nach einem STOP nennt STOP oder den Heartbeat.

**Warum:** in einem IOmcu ist ein STOP gesetzt, oder der IOmcu traut seinem Heartbeat nicht. Ein gesetzter STOP bleibt, wenn der Finger abhebt und wenn die Verbindung zurückkommt. Der IOmcu lehnt die Sitzung ab, bis er gelöst ist.

**Was du tust:** suche die Zeile in der Tabelle, löse den Stopp wie beschrieben und tippe erneut auf VERBINDEN.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der IOmcu ist noch von vorhin gestoppt: Drücke STOP, dann halte ihn 2s.` | Die Verbindung schwieg 200ms und der Failsafe verriegelte (FEHLER 01), oder der IOmcu startete mit verriegeltem FEHLER 01 neu. Der Reset von STOP löst ihn. |
| `Der IOmcu des Servo Moduls ist noch gestoppt: Schalte auf LIVE ein und wieder aus.` | Der Port gehört zum Servo Modul, und dessen IOmcu hat den Failsafe verriegelt oder traut seinem Heartbeat nicht. Nur das Einschalten löst es am Modul. Der FEHLER-Chip des Bands zeigt den IOmcu des Prüfstands, nicht den des Moduls. |
| `Der IOmcu des Servo Moduls ist noch gestoppt: Tippe erst auf VERLASSEN, halte SERVO EIN auf LIVE, dann SERVO AUS.` | Dasselbe an einem Port des Moduls, solange die Sitzung den Port hält: Das Panel lehnt das Einschalten ab. Tippe zuerst auf VERLASSEN. |
| `Der IOmcu bekommt keinen Heartbeat (FEHLER 10): Prüfe STOP-Taster und Heartbeat-Leitung.` | Der IOmcu traut dem Heartbeat nicht (FEHLER 10 im Band). Er löst sich, wenn die Heartbeat-Leitung wieder Flanken zeigt, nicht durch STOP. |
| `Der IOmcu ist gestoppt (HWSTOP): Löse den STOP-Taster oder prüfe seine Leitung.` | Dasselbe mit Hardware-STOP auf EIN unter SETUP > PANEL: Das Band zeigt HWSTOP. |
| `Gestoppt: Drücke STOP, dann halte ihn 2s. Dann VERBINDEN, bei belegtem Port ALLES AUSLESEN.` | Ein STOP oder ein gesetzter STOP beendete den Vorgang. Der Port verlangt ALLES AUSLESEN vor allem anderen. Die steuerbare Servoversorgung ist ausgeschaltet. |
| `Gestoppt: Drücke STOP, dann halte ihn 2s.` | Dieselbe Zeile, wenn nur noch das Lösen von STOP fehlt. |

**Mehr:** [Servoprogrammierer: Der Port](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#der-port); [Servoprogrammierer: Stopps und Ausfälle](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#stopps-und-ausfälle)

### Der Servoprogrammierer liest kein Servo aus

Problem 59

**Was du siehst:** VERBINDEN oder ALLES AUSLESEN endet mit einer Zeile, nach der kein Servo antwortete.

**Warum:** das Servo antwortete am Port nicht. Die Ursache ist der Stecker, die Versorgung oder der Port. Der IOmcu weiß nicht, ob eine Platine die Antwort des Servos zum Pin zurückführt. Ein Servo an einem Port, der das nicht tut, beendet VERBINDEN mit der ersten Zeile der Tabelle.

**Was du tust:** prüfe Stecker, Versorgung und Port, dann tippe erneut auf VERBINDEN oder ALLES AUSLESEN.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Kein Servo antwortet. Prüfe Stecker, Versorgung und Port.` | Beim VERBINDEN antwortete kein Servo. |
| `Servo konnte nicht ausgelesen werden. Prüfe den Stecker, dann tippe auf ALLES AUSLESEN.` | Ein Auslesen des Servos schlug fehl. |
| `Porttreiber ausgefallen. Tippe auf ALLES AUSLESEN.` | Der IOmcu meldet einen Ausfall des Porttreibers. Tippe auf ALLES AUSLESEN. |
| `Das Servo ist nicht zum Programmieren verbunden: Nutze VERBINDEN.` | Der Port ist nicht im Programmiermodus. Tippe auf VERBINDEN. |

**Mehr:** [Servoprogrammierer: Randbedingungen](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#randbedingungen)

### Der Servoprogrammierer schreibt nichts, oder ein Schreiben schlägt fehl

Problem 60

**Was du siehst:** eine Zeile nach dem 2s-Halten auf n WERTE SCHREIBEN sagt, dass nichts geschrieben wurde oder dass ein Schreiben fehlschlug. Eine Zeile zu einem Register nennt es und die Zahl der erledigten Schreibvorgänge, zum Beispiel `Register 03. 1 Schreibvorgang abgeschlossen.`

**Warum:** der IOmcu plant die Reihenfolge der Register, bevor er schreibt, und lehnt eine Menge von Werten ab, die er nicht sicher ordnen kann, oder Werte, die beschädigt ankamen. Dann erreicht nichts das Servo. Ein Schreiben kann auch unterwegs scheitern: Das Servo nahm ein Register nicht an, oder was es enthält, weicht vom Geschriebenen ab. Die Tabelle sagt für jeden Fall, was das Servo enthält.

**Was du tust:** suche die Zeile in der Tabelle. Wo das Servo im Zweifel ist, benutze es nicht, bevor ZURÜCKSPIELEN oder ein Auslesen es geklärt hat. Wo nichts gesendet wurde, ändere weniger Werte und schreibe erneut.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Schreiben gescheitert, das Servo behält die alten Werte: Prüfe den Stecker, schreibe neu.` | Das Servo hält, was es hielt. Prüfe den Stecker, dann schreibe erneut. |
| `Schreiben gescheitert, der alte Wert steht wieder: Prüfe den Stecker, schreibe neu.` | Das Servo hält, was es hielt. Prüfe den Stecker, dann schreibe erneut. |
| `Schreiben fehlgeschlagen. Zuvor geschriebene Werte bleiben. Tippe auf ALLES AUSLESEN.` | Das Servo hält die Register, die vor dem fehlgeschlagenen geschrieben wurden, und in den anderen den alten Wert. ALLES AUSLESEN kommt vor dem nächsten Schreiben. |
| `Schreiben fehlgeschlagen. Der Vorgang ließ sich nicht rückgängig machen.` | Das Servo ist im Zweifel. Spiele es zurück, wie [Ein unterbrochenes Schreiben](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#ein-unterbrochenes-schreiben) beschreibt. |
| `Das Servo enthält nicht die geschriebenen Werte: Lies es erneut aus, dann schreibe neu.` | Das Servo ist im Zweifel. Lies es erneut aus, dann schreibe erneut. |
| `Was nach dem Schreiben im Servo steht, ist unklar, SCHREIBEN ist gesperrt.` | SCHREIBEN bleibt gesperrt. Die zweite Zeile lautet `Nutze ZURÜCKSPIELEN: Es nimmt das Backup dieser Sitzung.` Mit dem Zurückspielen kehren die Werte des ersten Auslesens der Sitzung zurück. |
| `Für diese Werte gibt es keine sichere Reihenfolge: Schreibe weniger auf einmal.` | Für diese Werte gibt es keine sichere Reihenfolge. Schreibe weniger auf einmal. |
| `Zu viele Änderungen auf einmal, nichts geschrieben: Ändere weniger, dann schreibe neu.` | Der IOmcu gibt die Planung der Reihenfolge ohne Ergebnis auf. Die Sitzung läuft weiter und die offenen Werte bleiben. Die zweite Zeile lautet `Teile die Änderungen auf. Schreibe weniger Werte auf einmal.` |
| `Der IOmcu nahm die Reihenfolge nicht an, nichts geschrieben: Tippe auf ALLES AUSLESEN.` | Der IOmcu nahm die Reihenfolge nicht an. Tippe auf ALLES AUSLESEN. |
| `Die Werte kamen beschädigt an, nichts geschrieben: Schreibe sie erneut.` | Die Werte kamen beschädigt an. Schreibe sie erneut. |
| `Der IOmcu lässt diese Werte nicht zu: Tippe auf ALLES AUSLESEN, dann ändere weniger davon.` | Der IOmcu lässt diese Werte nicht zu. Tippe auf ALLES AUSLESEN, dann ändere weniger davon. |
| `Der IOmcu verstand diesen Schritt nicht: ALLES AUSLESEN. Bleibt es dabei, melde es.` | Der IOmcu verstand den Schritt nicht. Tippe auf ALLES AUSLESEN. Bleibt es dabei, melde es. |
| `Das Panel fragte falsch: Tippe auf ALLES AUSLESEN. Bleibt es dabei, melde es.` | Die Anfrage des Panels war falsch. Tippe auf ALLES AUSLESEN. Bleibt es dabei, melde es. |

**Mehr:** [Servoprogrammierer: Schreiben](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#schreiben)

### Der Servoprogrammierer meldet ein unterbrochenes Schreiben oder startet ein Zurückspielen nicht

Problem 61

**Was du siehst:** `Schreiben wurde unterbrochen. Die Einstellungen können unvollständig sein.` bleibt auf dem Reiter SERVO stehen. Darunter steht `Benutze das Servo nicht. Schließe es an GPIO 13 an und tippe auf ALLES AUSLESEN.` Nach dem 2s-Halten auf ZURÜCKSPIELEN kann eine Zeile sagen, dass das Backup nicht zu diesem Servo gehört oder dass das Zurückspielen nicht bestätigt wurde.

**Warum:** ein Schreiben gilt als unterbrochen, wenn die Verbindung abreißt, der IOmcu oder das Panel neu startet, ABBRECHEN oder ein Stopp es beendet oder kein Ergebnis rechtzeitig eintrifft. Das Panel behält einen Vermerk, der vor dem Schreiben angelegt wurde. Auf einer Karte übersteht der Vermerk ein Aus- und Einschalten des Prüfstands. Jedes Bedienelement außer VERBINDEN, ALLES AUSLESEN, ZURÜCKSPIELEN und VERLASSEN ist aus, bis das Servo gelesen ist. Das Backup der Sitzung gehört zu dem Servo, aus dem es gelesen wurde. Ein Auslesen, das sich vom Backup in einem Feld unterscheidet, das kein Schreiben der Sitzung änderte, gilt als anderes Servo. Die Schreibfreigabe schließt, die Liste von ZURÜCKSPIELEN enthält das Backup der Sitzung nicht, und es wird kein Zurückspielen davon gesendet.

**Was du tust:** schließe das Servo an dem genannten Port an und tippe auf ALLES AUSLESEN. Das Auslesen vergleicht das Servo mit dem Vermerk. Die Zeile danach sagt, welcher Fall gilt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Ist dies das Servo, dessen Schreibvorgang an GPIO 13 unterbrochen wurde?` | Das Servo hält Register für Register das Abbild vor dem Schreiben oder das Abbild, das das Schreiben hinterlassen sollte. Die Zeile darunter lautet `Es enthält die alten Werte.` oder `Es enthält die neuen Werte.` Das Panel kann das Servo des Schreibens nicht von einem zweiten Servo mit denselben Werten unterscheiden. Ist es das Servo des Schreibens, verwirf den Vermerk mit `Verwirf den Vermerk zum unterbrochenen Schreibvorgang.` in der Liste von ZURÜCKSPIELEN. Wenn nicht, behält VERLASSEN den Vermerk für das Servo des Schreibens. |
| `Das Servo enthält alte und neue Werte gemischt.` | Das Servo hält alte und neue Werte gemischt. Benutze es nicht. ZURÜCKSPIELEN bietet das Backup der Sitzung an, solange die Sitzung lebt, als `Werte vor dem unterbrochenen Schreibvorgang.` Die zweite Zeile lautet `Benutze dieses Servo nicht. Spiele das Backup mit ZURÜCKSPIELEN zurück.` |
| `Der unterbrochene Schreibvorgang betraf ein anderes Servo.` | Das gelesene Servo ist nicht das Servo des Vermerks: Ein Register hält weder den Wert vor dem Schreiben noch den Wert, den das Schreiben hinterlassen sollte, oder das Servo sitzt an einem anderen Port. Es wird nichts zurückgespielt, geändert oder geschrieben. ZURÜCKSPIELEN enthält nur den Eintrag, der den Vermerk verwirft. Die zweite Zeile lautet `Es war an GPIO 13 angeschlossen. Verwirf den Vermerk unter ZURÜCKSPIELEN.` |
| `Das ist ein anderes Servo. Das Backup dieser Sitzung gehört nicht dazu.` | Das Servo am Port ist ein anderes. VERLASSEN und VERBINDEN beginnen eine Sitzung, deren Backup dieses Servos ist. Ein Auslesen des ersten Servos bringt dessen Backup zurück. Die zweite Zeile lautet `Tippe auf VERLASSEN, dann VERBINDEN: Die neue Sitzung hat ein eigenes Backup.` |
| `ZURÜCKSPIELEN wurde nicht bestätigt: Halte seine Taste 2s.` | Das Halten auf ZURÜCKSPIELEN endete vor 2s. Halte die Taste 2s. |
| `Lies zuerst das Servo aus. Tippe auf ALLES AUSLESEN.` | Nach einem unsicheren Schreiben fehlt das Backup der Sitzung in der Liste von ZURÜCKSPIELEN, bis das Servo gelesen ist. |
| `2 gesperrte Werte weichen ab. Sie bleiben unverändert.` | Auf der Seite des Zurückspielens: Gesperrte Werte des Servos weichen vom Backup ab. Ein Zurückspielen lässt sie. Die Zeile für einen Wert lautet `1 gesperrter Wert weicht ab. Er bleibt unverändert.` |

**Mehr:** [Servoprogrammierer: Ein unterbrochenes Schreiben](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#ein-unterbrochenes-schreiben); [Servoprogrammierer: Zurückspielen](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#zurückspielen)

### Der Servoprogrammierer nennt die Karte

Problem 62

**Was du siehst:** ein Schreiben, Zurückspielen, Speichern oder Laden endet mit einer Zeile zur Karte, oder der Reiter SERVO sagt, dass es keine Backup-Datei gibt.

**Warum:** das Schreiben einer Sitzung sichert zuerst die Werte des Servos als Datei auf der Karte. Die Karte muss FAT32 oder exFAT sein (File Allocation Table; extended FAT). Die Dateien liegen in `BENCH/KST/CONF` und heißen `KST001` bis `KST999`. Kann die Karte die Datei nicht aufnehmen, sendet ein Speichern, Zurückspielen oder Laden nichts an das Servo. Ein 2s-Halten auf n WERTE SCHREIBEN ohne Karte geht ohne Datei: ZURÜCKSPIELEN geht nur in dieser Sitzung. `Das Backup dieser Sitzung liegt nur im Speicher des Prüfstands.` `Es geht beim Sitzungsende oder bei Stromausfall am Prüfstand verloren.`

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Halte danach erneut n WERTE SCHREIBEN. Um eine Backup-Datei zu bekommen, lege vor dem Schreiben eine Karte ein. Eine Karte ohne FAT32 oder exFAT oder eine, die sich nicht lesen lässt, gilt als nicht vorhanden.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Keine Karte, nichts ins Servo geschrieben. Lege eine Karte ein.` | Es steckt keine Karte im Schacht. Lege eine Karte ein. |
| `Karte ohne FAT32 oder exFAT, nichts ins Servo geschrieben. Nimm eine andere Karte.` | Die Karte ist NTFS (New Technology File System), GPT (GUID Partition Table) oder nicht formatiert. Nimm eine andere Karte oder formatiere sie auf SETUP > SD CARD. Das löscht sie. |
| `Karte nicht lesbar, nichts ins Servo geschrieben. Lege sie neu ein.` | Die Karte lässt sich nicht lesen. Lege sie neu ein. |
| `Die Karte ist voll, nichts ins Servo geschrieben. Lösche Dateien.` | Die Karte ist voll, oder `KST001` bis `KST999` sind beim Backup vor einem Schreiben alle vergeben. Lösche Dateien auf der Karte. |
| `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Lege sie neu ein.` | Die Karte schlug beim Schreiben der Datei fehl oder antwortete nicht innerhalb von 5s. Lege sie neu ein. |
| `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Prüfe die Karte.` | Die Karte nahm den Vermerk des Schreibens, `KST.TXT`, nicht innerhalb von 3s an. Das Schreiben wird nicht gesendet. Prüfe die Karte. |
| `Nicht gespeichert: Nimm den Schreibschutz weg. Hilft das nicht, prüfe BENCH/KST/CONF am Computer.` | Die Karte ist schreibgeschützt, oder `BENCH`, `BENCH/KST` oder `BENCH/KST/CONF` ist auf der Karte eine Datei und kein Ordner. Nimm den Schreibschutz weg. Hilft das nicht, prüfe die Ordner am Computer. |
| `Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.` | Es steckt keine Karte im Schacht. Lege eine Karte ein, dann halte n WERTE SCHREIBEN. |
| `Karte ohne FAT32 oder exFAT, also keine Backup-Datei. Nimm eine andere Karte.` | Die Karte ist nicht FAT32 oder exFAT. Nimm eine andere Karte. |
| `Karte nicht lesbar, also keine Backup-Datei. Lege sie neu ein.` | Die Karte lässt sich nicht lesen. Lege sie neu ein. |
| `Keine Karte, keine Backup-Datei: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege eine Karte ein.` | Dasselbe auf der Seite des Zurückspielens, ohne Karte. |
| `Keine Karte: Die alten Werte bleiben nur im Panel. Lege eine Karte ein, um sie zu sichern.` | Auf der Seite eines Zurückspielens oder Lösens, das zuerst die Datei sichert, ohne Karte: Die alten Werte bleiben nur im Panel. |
| `Karte nicht lesbar: Die alten Werte bleiben nur im Panel. Lege sie neu ein.` | Dieselbe Seite mit einer Karte, die sich nicht lesen lässt. |
| `Karte nicht lesbar: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege sie neu ein.` | Dieselbe Zeile auf dem Reiter SERVO mit einer Karte, die sich nicht lesen lässt: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege die Karte neu ein. |

**Mehr:** [Servoprogrammierer: Speichern](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#speichern); [Servoprogrammierer: Das Backup vor dem ersten Schreiben](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#das-backup-vor-dem-ersten-schreiben)

### Der Servoprogrammierer lädt eine Datei nicht

Problem 63

**Was du siehst:** ein Tippen auf eine Datei in DATEIEN endet mit einer Zeile der Tabelle. Der Entwurf bleibt, wie er war.

**Warum:** eine Servodatei ist eine Textdatei in `BENCH/KST/CONF` mit einer Prüfsummenzeile, einer Typzeile und einer Zeile je Wert. Das Panel lehnt eine Datei ab, die es nicht lesen kann, eine mit falscher Prüfsumme und eine mit einem Wert außerhalb seines Bereichs.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Eine Datei mit einem falschen Wert lässt sich am Computer korrigieren. Ohne ihre Prüfsummenzeile lädt eine Datei als bearbeitete Datei.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Keine Servodateien auf der Karte: Speichere zuerst eine.` | Auf der Karte liegt keine Servodatei. Speichere zuerst eine. |
| `Die Karte lässt sich nicht lesen: Lege sie neu ein.` | Die Karte lässt sich nicht lesen oder antwortete nicht innerhalb von 5s. Lege sie neu ein. |
| `Das ist keine Datei mit Servowerten: Wähle eine andere.` | Die Datei ist keine Servodatei. Wähle eine andere. |
| `Zeile 12 der Datei ist nicht lesbar: Wähle eine andere Datei.` | Die Zeile ist nicht lesbar. Wähle eine andere Datei. |
| `Die Datei ist beschädigt oder geändert: Wähle eine andere.` | Die Prüfsummenzeile ist vorhanden und falsch. Die zweite Zeile lautet `Ohne Prüfsummenzeile wird sie als bearbeitete Datei geladen.` |
| `Die Datei ist für V6, TYP sagt V8: Wähle eine andere Datei oder korrigiere TYP.` | Die Datei ist von einem anderen Servotyp als dem unter TYP gewählten. Wähle eine andere Datei oder korrigiere TYP. |
| `SERVOTYP VOR DEM LADEN WÄHLEN` | Ein Tippen auf eine Datei ohne gewählten Typ öffnet zuerst diese Liste. Die Wahl setzt den Typ, und das Laden folgt. ABBRECHEN lädt nichts. |
| `Ein neuerer Prüfstand schrieb diese Datei: Aktualisiere das Panel, um sie zu laden.` | Eine spätere Formatversion schrieb die Datei. Aktualisiere das Panel, um sie zu laden. |
| `Nicht geladen, Zeile 9: MAX. DUTY liegt außerhalb. Korrigiere sie oder wähle eine andere Datei.` | Ein Wert der Zeile liegt außerhalb seines harten Limits. Korrigiere ihn in der Datei oder wähle eine andere Datei. |
| `Nicht geladen, Zeile 9: Ein Wert liegt außerhalb. Korrigiere ihn oder wähle eine andere Datei.` | Dasselbe, ohne Namen für den Wert. |
| `Nicht geladen. Korrigiere diesen Wert in der Datei oder wähle eine andere:` | Werte der Datei verletzen zusammen ein hartes Limit. Die Zeile des Limits folgt. Korrigiere den Wert in der Datei oder wähle eine andere Datei. |
| `KST.TXT auf der Karte ist nicht lesbar, das Panel übergeht sie. Lösche sie am Computer.` | Die Prüfung des Vermerks `KST.TXT` schlägt fehl, und das Panel benutzt ihn nicht. Lösche die Datei am Computer. |
| `Typ nicht gewählt. 20k_sel deutet auf V6 hin. Prüfe das Etikett und stelle TYP ein.` | Es ist kein Servotyp gewählt. Das Servo speichert seinen Typ nicht. Der Vorschlag stammt aus einer Antriebseinstellung des Servos und ist eine Vermutung. TYP zeigt `V6?` oder `V8?`. Prüfe das Etikett und wähle TYP. |
| `2 gesperrte Werte weichen ab. Sie werden nicht geschrieben.` | Gesperrte Werte der Datei weichen vom Servo ab. Sie werden nie geschrieben. Die Zeile für einen Wert lautet `1 gesperrter Wert weicht ab. Er wird nicht geschrieben.` |

**Mehr:** [Servoprogrammierer: Laden](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#laden)

### Der Servoprogrammierer nimmt einen Wert nicht an oder zeigt ein Servo, das er nicht schreibt

Problem 64

**Was du siehst:** ein Tippen auf einen Wert, ein Laden oder ein Zurückspielen endet mit einer Zeile, die ein Feld und ein Limit nennt, oder der Reiter SERVO zeigt dauerhaft eine Zeile über ein Servo, das der Prüfstand liest und nicht schreibt.

**Warum:** jedes Feld hat harte Limits, die der Prüfstand einhält. Ein Tippen, das eines verletzen würde, ändert nichts und sagt welches. Ein Zurückspielen oder Laden, das eines verletzen würde, wird ebenso abgelehnt, mit der Zeile des Limits unter der Ablehnung. Der IOmcu vergleicht außerdem das Abbild des Servos mit dem Layout des bekannten Servos: Ein Abbild, das durchfällt, wird angezeigt und nie geschrieben, und ein Servo im Modus Gyro Servo wird gelesen und nicht geschrieben, weil die Grenzen dieses Modus nicht bekannt sind.

**Was du tust:** stelle bei einem Limit den Wert so ein, wie die Zeile sagt, und tippe erneut. Ändere bei einem Zurückspielen zuerst den Wert mit n WERTE SCHREIBEN, dann spiele zurück. Ändere ein Servo, das nur lesbar ist, mit dem Programmer des Herstellers.

| Text im Panel | Feld |
|---|---|
| `Backup nicht geschrieben. Ändere zuerst diesen Wert mit WERTE SCHREIBEN:` | Das Zurückspielen würde ein Limit verletzen. Die Zeile des Limits folgt. Ändere diesen Wert zuerst mit n WERTE SCHREIBEN. |
| `MAX. DUTY liegt über dem höchsten Wert: Senke ihn.` | Feld MAX. DUTY. |
| `MAX. DUTY liegt unter dem niedrigsten Wert: Erhöhe ihn.` | Feld MAX. DUTY. |
| `Im Servo stehen zwei verschiedene Werte für MAX. DUTY: Stelle MAX. DUTY neu ein.` | Feld MAX. DUTY, von dem das Servo zwei Kopien hält. |
| `BOOST liegt über dem höchsten Wert: Senke ihn.` | Feld BOOST. |
| `Der Prüfstand kennt diesen STRETCH-Wert nicht: Wähle einen anderen.` | Feld STRETCH. |
| `TEMPO liegt über dem höchsten Wert: Senke es.` | Feld TEMPO. |
| `TEMPOGRENZE braucht ein TEMPO über dem niedrigsten: Erhöhe TEMPO.` | Felder TEMPOGRENZE und TEMPO. |
| `Die Failsafe-Position liegt unter dem niedrigsten Wert: Erhöhe sie.` | Failsafe-Position. |
| `Die Failsafe-Position liegt über dem höchsten Wert: Senke sie.` | Failsafe-Position. |
| `Die Failsafe-Position liegt außerhalb: Setze sie zwischen PULSE LOWER und PULSE UPPER.` | Failsafe-Position. |
| `Die Failsafe-Zeit liegt unter dem niedrigsten Wert: Erhöhe sie.` | Failsafe-Zeit. |
| `Die Failsafe-Zeit liegt über dem höchsten Wert: Senke sie.` | Failsafe-Zeit. |
| `PULSE LOWER liegt unter dem niedrigsten Wert: Erhöhe ihn.` | Feld PULSE LOWER. |
| `PULSE LOWER liegt zu nah an NEUTRAL: Senke ihn.` | Felder PULSE LOWER und NEUTRAL. |
| `PULSE UPPER liegt über dem höchsten Wert: Senke ihn.` | Feld PULSE UPPER. |
| `PULSE UPPER liegt zu nah an NEUTRAL: Erhöhe ihn.` | Felder PULSE UPPER und NEUTRAL. |
| `PULSE LOWER und PULSE UPPER liegen zu nah beieinander: Vergrößere den Abstand.` | Felder PULSE LOWER und PULSE UPPER. |
| `NEUTRAL liegt unter dem niedrigsten Wert: Erhöhe ihn.` | Feld NEUTRAL. |
| `NEUTRAL liegt über dem höchsten Wert: Senke ihn.` | Feld NEUTRAL. |
| `LEFT ANGLE darf nicht 0 sein: Stelle 1 oder mehr ein.` | Feld LEFT ANGLE. |
| `RIGHT ANGLE darf nicht 0 sein: Stelle 1 oder mehr ein.` | Feld RIGHT ANGLE. |
| `Nur Lesen: Der Prüfstand kennt diesen Servotyp nicht.` | Das Abbild fällt bei der Prüfung des Layouts durch. |
| `Seine Werte passen zu keinem bekannten Servo. Ändere es mit dem Programmer des Herstellers.` | Die zweite Zeile des Hinweises darüber. |
| `Der Prüfstand kennt die Grenzen dieses Gyro-Modus nicht: Ändere ihn mit dem Programmer des Herstellers.` | Das Servo ist im Modus Gyro Servo. |
| `Nur Anzeige: Der Prüfstand schreibt diesen Wert nicht.` | Ein Tippen auf eine Zeile des Reiters GESPERRT, der Werte bei KST EXPERT MODE EIN zeigt. Keine Änderung betrifft sie. Der Hinweis auf dem Reiter lautet `Nur Anzeige. Funktion oder Datenformat sind nicht bestätigt.` |

**Grenze:** die Zahlenwerte der Limits jedes Felds stehen nicht auf dieser Seite.

**Mehr:** [Servoprogrammierer: Ein Wert, den ein hartes Limit ablehnt](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#ein-wert-den-ein-hartes-limit-ablehnt); [Servoprogrammierer: Ein Servo mit unbekanntem Layout](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#ein-servo-mit-unbekanntem-layout)

### VERLASSEN im Servoprogrammierer endet mit einer Zeile zum Versorgungszyklus

Problem 65

**Was du siehst:** eine Zeile zum Versorgungszyklus, zum Warten vor PWM oder zum PD mini steht nach VERLASSEN, ABBRECHEN oder STOP.

**Warum:** nach einem Schreiben, Zurückspielen oder Lösen des Pairings schaltet VERLASSEN eine steuerbare Servoversorgung durch: Der Ausgang ist 1000ms aus, dann ein, und die geschriebenen Werte wirken ab diesem Einschalten. Danach bleibt die Leitung so lange tief, wie WARTEN VOR PWM einstellt, bevor PWM beginnt. Ein Stopp, ABBRECHEN oder eine Versorgung, die abschaltet, bricht diese Wartezeit ab.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `VERLASSEN wurde vor dem Ende der Wartezeit unterbrochen: Prüfe das Servo vor dem Einsatz.` | ABBRECHEN, STOP oder eine ausgefallene Versorgung beendete die Wartezeit. Das Servo ist aus dem Programmiermodus. Prüfe das Servo vor dem Einsatz. |
| `Der Versorgungszyklus wurde gestoppt, der PD mini ist aus: Schalte ihn auf SUPPLY ein.` | Der Ausgang der Versorgung ging während des Zyklus aus, und der Port ist sofort in PWM. Schalte den PD mini auf SUPPLY wieder ein. |
| `Der Versorgungszyklus wurde gestoppt, PROG 5V ist aus: Halte VERBINDEN 2s, das schaltet ein.` | Dasselbe an einem Port, der aus PROG 5V läuft. Halte VERBINDEN 2s, um es wieder einzuschalten. |
| `Der Versorgungszyklus wurde gestoppt, die Schiene des Servo Moduls ist aus: Halte VERBINDEN 2s.` | Dasselbe an einem Port des Servo Moduls. Halte VERBINDEN erneut 2s. |
| `WARTEN VOR PWM wirkte nicht: Aktualisiere den IOmcu, um es zu nutzen.` | Die Firmware des IOmcu ist älter und kennt kein Warten nach dem Zyklus: Der Port ist 1000ms nach dem Einschalten der Versorgung in PWM, was auch WARTEN VOR PWM hält. Aktualisiere den IOmcu, um das Warten zu nutzen. |
| `Verlassen mit PD mini erfordert IOmcu-Firmware ab 0.17.0.` | Die Firmware des IOmcu ist älter als 0.17.0 und ein PD mini antwortet: Das Panel sendet kein VERLASSEN. Die Sitzung bleibt. Die zweite Zeile lautet `STOP beendet die Sitzung und schaltet die Versorgung aus.` |

**Mehr:** [Servoprogrammierer: Verlassen](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#verlassen)

### Der Servoprogrammierer meldet, dass der IOmcu nicht antwortete oder einen Schritt nicht kann

Problem 66

**Was du siehst:** eine Zeile auf der Seite KST nennt den IOmcu, das CAN-Kabel, ein Update oder einen Code.

**Warum:** Panel und IOmcu tauschen je Schritt einen Befehl und eine Antwort. Ein Befehl, der nicht angenommen wird, eine Antwort, die ausbleibt, ein IOmcu, der für den Schritt zu alt ist, und eine Antwort, die dieses Panel nicht kennt, haben je eine Zeile.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der IOmcu antwortet nicht: Prüfe seine Versorgung und das CAN-Kabel.` | Der IOmcu antwortet zu Beginn eines Schritts nicht. Prüfe seine Versorgung und das CAN-Kabel. |
| `Dieser IOmcu kann noch kein Servo programmieren.` | Der IOmcu hat keine Seite für den Servoprogrammierer. Aktualisiere ihn. Die zweite Zeile lautet `Aktualisiere den IOmcu auf Version 0.17.0 oder neuer.` |
| `Dieser IOmcu kann diesen Schritt noch nicht: Aktualisiere ihn.` | Der IOmcu kennt diesen Schritt nicht. Aktualisiere ihn. |
| `Der IOmcu nahm den Befehl nicht an: Versuche es erneut (Code 5).` | Der IOmcu lehnte den Befehl ab. Die Zahl ist der Code des IOmcu. Versuche es erneut. |
| `Der IOmcu kann diesen Schritt gerade nicht: Tippe auf VERLASSEN, dann auf VERBINDEN.` | Der IOmcu lehnte den Schritt ohne eigene Meldung ab. Tippe auf VERLASSEN, dann auf VERBINDEN. |
| `Verbindung während des Vorgangs verloren. Tippe auf ALLES AUSLESEN.` | Die Verbindung riss während des Vorgangs ab. Tippe auf ALLES AUSLESEN. |
| `IOmcu neu gestartet. VERBINDEN, dann ALLES AUSLESEN.` | Der IOmcu startete neu: Seine Sitzung und das Backup sind weg, der Port ist in PWM, und das Servo wurde nicht aus dem Programmiermodus geführt. Die zweite Zeile lautet `Schalte zuerst die Servoversorgung aus und wieder ein.` |
| `Das Programmieren endete, Versorgung aus oder IOmcu neu gestartet.` | Der Port liest PWM nach einem Auslesen, einem Schreiben oder einem angeforderten Auslesen, und kein Befehl des Programmierers setzte ihn dorthin. Die Werte und das Backup im Panel sind weg. Die zweite Zeile lautet `Schalte die Servoversorgung aus und ein, dann VERBINDEN.` |
| `Dieses Panel kennt die Antwort des IOmcu nicht: Aktualisiere das Panel (Code 255).` | Der IOmcu meldete ein Ergebnis, für das dieses Panel keine Zeile hat. Aktualisiere das Panel. |
| `Kein Ergebnis vom IOmcu. Tippe auf ALLES AUSLESEN.` | Kein Ergebnis eines Vorgangs kam in 30s oder in 120s ab seinem Start. Der Vorgang wird abgebrochen. Tippe auf ALLES AUSLESEN. |
| `Keine Antwort vom IOmcu. Tippe auf ALLES AUSLESEN.` | Drei Austausche hintereinander blieben unbeantwortet. Tippe auf ALLES AUSLESEN. |

**Mehr:** [Servoprogrammierer: Stopps und Ausfälle](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer-de#stopps-und-ausfälle)

### Eine Serie für ein Modell startet nicht oder meldet ein ungespeichertes Ergebnis

Problem 67

**Was du siehst:** eine Zeile auf den Seiten SERIE nennt das Servo Modul, den Prüfstand oder die Karte. Die Serie startet nicht, oder das letzte Ergebnis ist nicht auf der Karte.

**Warum:** eine Serie ist ein Lauf für jedes Servo des Modells. Ein Modell kann auf einem Servo Modul stehen, das gebunden, verbunden und neu genug sein muss. Ein Lauf braucht einen Prüfstand, der nicht beschäftigt ist, und SERVO und MOTOR müssen AUS sein. Alles geht nach jedem Servo auf die Karte.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `KEIN SERVO DIESES MODELLS MACHT MIT: GIB IHM EINES` | NEUE SERIE STARTEN findet kein Servo des Modells, das mitmacht. |
| `DER PRÜFSTAND IST BESCHÄFTIGT: WARTE ODER SCHALTE SERVO UND MOTOR AUS` | Die Werte des Laufs wurden abgelehnt, weil SERVO oder MOTOR EIN oder der Prüfstand beschäftigt ist. |
| `SERVO MODUL DES MODELLS AUS ODER NICHT GEBUNDEN: SIEH AUF WIRELESS NACH` | Das Modell steht auf einem Servo Modul, und es ist keines gebunden, oder es ist aus. |
| `DIE FIRMWARE DES SERVO MODULS IST ZU ALT: AKTUALISIERE SIE` | Die Firmware des Moduls ist älter, als die Serie braucht. |
| `SERVO MODUL NICHT VERBUNDEN: SCHALTE ES EIN` | Die Verbindung des Moduls ist nicht frisch. |
| `EIN ANDERES PANEL ODER TELEFON HAT DAS SERVO MODUL: ERST DORT TRENNEN` | Die Verbindung des Moduls hält ein anderes Panel oder ein Telefon. |
| `SERVO MODUL NICHT GEKOPPELT. STARTE MODUL NEU: MENÜ, BOND, KOPPELN HALTEN. DANN Modul koppeln` | Das Modul ist verbunden und nicht gekoppelt. |
| `KEINE SD-KARTE: DAS LETZTE ERGEBNIS IST NICHT GESPEICHERT. LEGE EINE EIN` | Es steckt keine Karte, während das letzte Ergebnis ansteht. |
| `DAS LETZTE ERGEBNIS IST NICHT GESPEICHERT: SPEICHERE ES UNTEN` | Das Speichern des letzten Ergebnisses scheiterte. |
| `DAS LETZTE ERGEBNIS IST NICHT AUF DER KARTE` | Der Titel der Frage, wenn du das Modell mit einem Ergebnis verlässt, das nicht auf der Karte ist. Darunter steht: `Es bleibt mit dem Modell im Panel, bis du das Modell speicherst oder die Änderungen verwirfst. Ein Neustart verliert es.` |
| `SERIE 3 IST NICHT LESBAR. STARTE EINE NEUE.` | Die Datei der Serie ist nicht lesbar. |

**Mehr:** [Modelle: Ein Modell am Servo Modul](https://github.com/subtilitas/rcbench/wiki/Planes-de#ein-modell-am-servo-modul)

## Motor und ESC

### Der ESC piept, solange MOTOR AUS ist

Problem 68

**Was du siehst:** Der ESC wiederholt seine Töne, bis du MOTOR EIN hältst.

**Warum:** Der Prüfstand sendet bei MOTOR AUS kein Signal, und der ESC meldet das fehlende Signal. Das ist kein Fehler.

**Was du tust:**

1. Halte MOTOR EIN 2s. Der Prüfstand sendet dann das Signal.
2. Soll der ESC leiser werden, ändere auf MOTOR & ESC > PROGRAMMIEREN bei AM32 die Pieptonlautstärke, bei BLHeli\_S und Bluejay die Pieptonstärke und die Beacon-Stärke.

**Mehr:** [Ein gestoppter Pin wird low getrieben](https://github.com/subtilitas/rcbench/wiki/DShot-de#ein-gestoppter-pin-wird-low-getrieben)

### Der ESC piept nach MOTOR EIN, und der Motor läuft nicht an

Problem 69

**Was du siehst:** MOTOR ist EIN, der Ausgang steht auf MOTOR PWM, und der ESC nimmt das Gas 0 nicht an.

**Warum:** Der ESC ist auf einen Sender kalibriert, dessen kürzester Puls unter den 1000us des Prüfstands liegt.

**Was du tust:**

1. Öffne MOTOR & ESC > OPTIONEN.
2. Stelle Leerlaufpuls auf den kürzesten Puls des Senders oder darunter.
3. Stelle Vollgaspuls auf den längsten Puls oder darüber. Beispiel: Ein Sender mit 985us bis 2012us braucht 980us und 2020us.
4. Tippe auf SPEICHERN und halte MOTOR EIN erneut.

**Mehr:** [Hilfe: Motoreinstellungen](https://subtilitas.github.io/rcbench/help/de/motor-settings.html)

### Der ESC läuft und zeigt keine Telemetrie

Problem 70

**Was du siehst:** keine Drehzahl auf MOTOR & ESC, während der Motor dreht.

**Warum:** Der Pin ist DSHOT300 oder DSHOT600 zugeordnet. Diese Protokolle haben keinen Rückweg.

**Was du tust:**

1. Schalte SERVO und MOTOR aus und öffne SETUP > OUTPUTS.
2. Ordne den Pin DSHOT300 BIDIR oder DSHOT600 BIDIR zu.
3. Die Drehzahl kommt von jedem ESC, der antwortet. Spannung, Strom und Temperatur kommen nur von Firmware mit Extended Telemetry.

**Mehr:** [Bidirektionales DShot](https://github.com/subtilitas/rcbench/wiki/DShot-de#bidirektionales-dshot)

### Die Drehzahl ist um einen festen Faktor falsch

Problem 71

**Was du siehst:** Die Drehzahl weicht bei jeder Geschwindigkeit um denselben Faktor von einem Drehzahlmesser ab.

**Warum:** Motorpole passt nicht zum Motor. Die Vorgabe ist 14.

**Was du tust:** Zähle die Magnete der Glocke und stelle Motorpole auf MOTOR & ESC > OPTIONEN ein.

**Mehr:** [Polzahl](https://github.com/subtilitas/rcbench/wiki/DShot-de#polzahl)

### Ein ESC mit BLHeli\_32 lässt sich nicht programmieren

Problem 72

**Was du siehst:** PROGRAMMIEREN hat keinen Eintrag für BLHeli\_32.

**Warum:** Was zum Lesen seiner Einstellungen nötig ist, ist nicht veröffentlicht.

**Was du tust:** Nimm für die Einstellungen das Werkzeug des Herstellers. Erkennung, DShot-Kommandos und Telemetrie laufen am Prüfstand.

**Mehr:** [ESCs mit BLHeli\_32-Firmware](https://github.com/subtilitas/rcbench/wiki/BLHeli32-de)

## ESC-Programmierung

### VERBINDEN an der ESC-Signalleitung endet mit einer Zeile zum Ziel oder zum IOmcu

Problem 73

**Was du siehst:** eine Zeile auf der Seite ESC-Signalleitung nennt den Ausgang, den Pin, die Spannung, den Heartbeat oder den IOmcu. Es beginnt keine Sitzung.

**Warum:** der IOmcu nimmt für die Sitzung den Signalpin des Ziels und lehnt ab, wenn das Ziel nicht existiert, keinen Pin hat oder belegt ist oder wenn der IOmcu seinem Heartbeat nicht traut. Das Panel lehnt Spannungs- und Stromgrenzen ab, die das Netzteil nicht liefern kann.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Halte danach VERBINDEN erneut 2s.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Diesen Ausgang hat der IOmcu nicht: Wähle ein anderes ZIEL.` | Der IOmcu hat keinen Ausgang dieses ZIELs. Wähle ein anderes ZIEL. |
| `Dieser Ausgang hat keinen Pin: Gib ihm einen auf OUTPUTS.` | Der Ausgang hat keinen Pin. Gib ihm einen auf OUTPUTS. |
| `Ein Wert passt nicht, oder SPANNUNG liegt zu nah am Eingang: Senke SPANNUNG.` | Ein Wert passt nicht, oder SPANNUNG liegt zu nah an der Eingangsspannung. Senke SPANNUNG. |
| `Der IOmcu bekommt keinen Heartbeat: Prüfe STOP-Taster und Heartbeat-Leitung.` | Der IOmcu traut seinem Heartbeat nicht. Prüfe den STOP-Taster und die Heartbeat-Leitung, dann versuche es erneut. |
| `Modul gestoppt: Tippe auf ZURÜCK oder PIN ZURÜCK, schalte auf LIVE ein und wieder aus.` | Der IOmcu eines Servo Moduls ist noch gestoppt. Nur das Einschalten löst es am Modul. |
| `Der IOmcu lehnte die Anfrage ab: Tippe auf PIN ZURÜCK, dann VERBINDEN.` | Der IOmcu lehnte die Anfrage ab. |
| `Der IOmcu antwortet nicht: Prüfe seine Versorgung und das CAN-Kabel.` | Der IOmcu antwortet nicht. |
| `Dieser IOmcu kann noch keinen ESC programmieren: Aktualisiere ihn.` | Der IOmcu hat keine Seite für die ESC-Programmierung. |
| `Der IOmcu hat keinen Platz für diese Leitung: Schalte auf OUTPUTS ein Protokoll aus.` | Der IOmcu hat keinen Platz für die Leitung des Pins. |
| `Das Netzteil fiel aus, alles ist aus: Prüfe es, dann PIN ZURÜCK und VERBINDEN.` | Das Netzteil fiel während der Sitzung aus. Alle Ausgänge sind aus. |

**Mehr:** [ESC-Signalleitung: Verbinden](https://github.com/subtilitas/rcbench/wiki/EscWire-de#verbinden)

### Die Seite ESC-Signalleitung liest keinen ESC oder liest einen, den sie nicht schreibt

Problem 74

**Was du siehst:** eine Zeile auf der Seite ESC-Signalleitung sagt, dass keine Antwort kam, dass das Auslesen scheiterte oder dass der ESC nicht bekannt ist, oder der Reiter IDENTITÄT zeigt `NUR LESEN` an Stelle von `SCHREIBBAR`, mit einem Grund, und SCHREIBEN fehlt.

**Warum:** die Sitzung hält den Signalpin, versorgt den ESC und wartet die EINSTIEGSZEIT ab (0,5s bis 120s, Voreinstellung 3,0s), bevor sie fragt. Verkabelung, Versorgung und EINSTIEGSZEIT entscheiden, ob der ESC antwortet. Der Prüfstand schreibt nur Layouts, Revisionen und Einstellungen, die er kennt. Jeden anderen ESC liest er und nennt den Grund.

**Was du tust:** suche die Zeile oder den Grund in der Tabelle. Wo er sagt, den Prüfstand zu aktualisieren, installiere eine neuere Version. Sonst nimm das Programm des Herstellers.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Keine Antwort. Prüfe Verkabelung, Versorgung und EINSTIEGSZEIT.` | Der ESC antwortete nicht. Prüfe die Verkabelung und die Versorgung. Eine längere EINSTIEGSZEIT gibt dem ESC mehr Zeit zum Start. |
| `Auslesen gescheitert, nichts geändert: Prüfe den Stecker, dann NEU AUSLESEN.` | Das Auslesen scheiterte. Der Entwurf ist unverändert. Prüfe den Stecker, dann tippe auf NEU AUSLESEN. |
| `Der ESC wurde nicht ausgelesen: Tippe auf NEU AUSLESEN.` | Ein Schreiben oder Verlassen braucht zuerst ein Auslesen. |
| `Der Prüfstand kennt diesen ESC nicht: Nimm das Programm des Herstellers.` | Die Firmware oder das Layout ist dem Prüfstand nicht bekannt. Der ESC wird nicht geschrieben. |
| `SimonK geht hier nicht: Nimm dessen eigenes Programm.` | SimonK wird über diese Seite nicht programmiert. |
| `Die Sitzung endete mit einem Fehler: Tippe auf PIN ZURÜCK, dann VERBINDEN.` | Die Sitzung endete mit einem Fehler. |
| `NUR LESEN: DER PRÜFSTAND SCHREIBT LAYOUT 7 NICHT. AKTUALISIERE IHN` | Das Layout der Einstellungsseite ist neuer, als der Prüfstand kennt. |
| `NUR LESEN: DER PRÜFSTAND SCHREIBT REVISION 5 NICHT. AKTUALISIERE IHN` | Die Revision der Einstellungsseite ist neuer, als der Prüfstand kennt. |
| `Nur lesen: Der ESC nennt unbekannte Einstellungen. Aktualisiere den Prüfstand.` | Der ESC nennt Einstellungen, für die der Prüfstand kein Feld hat. |
| `NUR LESEN: DER PRÜFSTAND KENNT DIESEN ESC NICHT. AKTUALISIERE IHN (CODE 12)` | Der Prüfstand kennt diesen ESC nicht. Die Zahl ist der Code des ESC. |

**Mehr:** [ESC-Signalleitung: Verbinden](https://github.com/subtilitas/rcbench/wiki/EscWire-de#verbinden); [ESC-Signalleitung: Die Einstellungen](https://github.com/subtilitas/rcbench/wiki/EscWire-de#die-einstellungen)

### Ein Schreiben auf der Seite ESC-Signalleitung schlug fehl

Problem 75

**Was du siehst:** eine Zeile auf der Seite nach SCHREIBEN sagt, dass das Schreiben scheiterte, dass der ESC verstummte oder dass die Schutzprüfung es anhielt.

**Warum:** die Sitzung schreibt, liest zurück und meldet das Ergebnis. Ein Schreiben, das auf halbem Weg stoppt, lässt die Einstellungen des ESC im Zweifel. Nach `LOST` und `TORN` sind alle Ausgänge aus.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Schreiben gescheitert, der ESC behält die alten Werte: Tippe erneut auf SCHREIBEN.` | Der ESC behält seine alten Werte. Schreibe erneut. |
| `LOST: Der ESC verstummte beim Schreiben, alles aus. PIN ZURÜCK, VERBINDEN: Lies aus.` | Der ESC verstummte während des Schreibens. Tippe auf PIN ZURÜCK, dann VERBINDEN und lies aus. |
| `Der ESC antwortete mit ERROR: Tippe auf NEU AUSLESEN, dann versuche den Wert erneut.` | Der ESC lehnte den Wert ab. Lies erneut aus, dann versuche den Wert erneut. |
| `Die Schutzprüfung des Prüfstands hielt das Schreiben an: Tippe auf NEU AUSLESEN.` | Die Schutzprüfung des Prüfstands hielt das Schreiben an. Es wurde nichts gesendet. Tippe auf NEU AUSLESEN. |
| `TORN: Einstellungen halb geschrieben, alles aus. PIN ZURÜCK, VERBINDEN: Spiele zurück.` | Die Einstellungen sind halb geschrieben. Tippe auf PIN ZURÜCK, VERBINDEN, dann spiele das Backup zurück. |
| `Der ESC hat andere Werte als gelesen, nichts geschrieben: Zuerst NEU AUSLESEN.` | Der ESC hat andere Werte als gelesen. Es wurde nichts geschrieben. Lies zuerst aus. |

**Mehr:** [ESC-Signalleitung: Schreiben](https://github.com/subtilitas/rcbench/wiki/EscWire-de#schreiben)

### Die Seite ESC-Signalleitung behält den Pin nach einem Stopp oder Fehler, oder das Einschalten wird wegen eines Pins abgelehnt

Problem 76

**Was du siehst:** die Seite bietet nach einem Stopp, einem Fehler oder einem abgelehnten Befehl STOP LÖSEN und PIN ZURÜCK an, oder nur PIN ZURÜCK, oder das Alarmband lehnt das Einschalten wegen eines ESC-Pins ab. Eine Zeile nennt den nächsten Schritt.

**Warum:** die Sitzung hält den Signalpin von VERBINDEN bis PIN ZURÜCK oder ZURÜCK. Ein Stopp oder Fehler beendet den Schritt und behält den Pin. Nach einem Stopp oder Fehler hält das Panel das Netzteil verriegelt aus, bis der Pin frei ist, sodass die Versorgung nicht einschalten kann, solange die Sitzung den Pin hält. SERVO und MOTOR gehen nicht an, solange ein Pin belegt ist.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Gestoppt: Drücke STOP, dann halte ihn 2s.` | Ein Stopp beendete den Schritt. Bei gesetztem STOP des Panels erscheint nur PIN ZURÜCK, und STOP LÖSEN braucht zuerst das Lösen von STOP. |
| `Ein Stopp beendete den Schritt: Löse ihn, dann tippe auf PIN ZURÜCK und VERBINDEN.` | Ein Stopp beendete diesen Schritt. |
| `Nichts gesendet, ein Stopp kam zuvor: Löse ihn, dann starte neu.` | Ein Stopp kam, bevor der Befehl hinausging. Es wurde nichts gesendet. |
| `ABBRECHEN hat den Vorgang beendet: Der Pin bleibt belegt.` | ABBRECHEN beendete den Vorgang. ABBRECHEN wirkt beim Drücken. Der Pin bleibt belegt. |
| `Der IOmcu nahm den Befehl nicht an: Tippe auf PIN ZURÜCK, dann VERBINDEN.` | Der IOmcu nahm den Befehl nicht an. |
| `Der IOmcu antwortete nicht: Prüfe das CAN-Kabel, dann versuche es erneut.` | Der IOmcu antwortete nicht. |
| `Der Ausgang nahm den Pin nicht zurück, kein Einschalten: Tippe auf PIN NOCHMALS.` | Der Ausgang nahm den Pin nicht zurück. Das Einschalten bleibt gesperrt, bis er es tut. PIN NOCHMALS fordert den Ausgang erneut auf, den Pin zurückzunehmen. |
| `Die Sitzung hält den Pin. Zuerst: PIN ZURÜCK.` | Ein zweiter Schritt braucht zuerst den Pin zurück. |
| `Geht nicht an: ESC-Programmierung belegt einen Pin. Öffne sie, tippe ZURÜCK oder PIN ZURÜCK.` | SERVO und MOTOR gehen nicht an, solange die ESC-Programmierung einen Pin belegt. Öffne PROGRAMMIEREN und verlasse den ESC dort mit ZURÜCK oder PIN ZURÜCK. |
| `ESC-Leitung: GPIO 0 nahm den Pin nicht zurück, kein Einschalten. Tippe dort PIN NOCHMALS.` | Ein Gas-Slot oder ein Port nahm seinen Pin nach der ESC-Sitzung nicht zurück. Das Einschalten bleibt gesperrt, bis er es tut. Öffne PROGRAMMIEREN und tippe dort auf PIN NOCHMALS. |
| `ESC-Leitung: MODUL S3 nahm den Pin nicht zurück, kein Einschalten. Tippe dort PIN NOCHMALS.` | Dasselbe für einen Port eines Servo Moduls. |
| `YGE-ESC: GPIO 0 nahm den Pin nicht zurück, kein Einschalten. Tippe dort PIN NOCHMALS.` | Dasselbe nach einer YGE-ESC-Sitzung. Tippe auf der YGE-Seite auf PIN NOCHMALS. |
| `YGE-ESC: MODUL S3 nahm den Pin nicht zurück, kein Einschalten. Tippe dort PIN NOCHMALS.` | Dasselbe nach einer YGE-ESC-Sitzung an einem Port eines Servo Moduls. |

**Mehr:** [ESC-Signalleitung: Stops und andere Schreiber](https://github.com/subtilitas/rcbench/wiki/EscWire-de#stops-und-andere-schreiber)

### Die Seite ESC-Signalleitung schreibt nicht und nennt die Karte

Problem 77

**Was du siehst:** eine Zeile auf der Seite nennt die Karte, das Backup oder den Schreibvermerk. DATEIEN, SCHREIBEN oder ein Löschen endet damit.

**Warum:** das erste Schreiben einer Sitzung sichert die Werte des ESC in `BENCH/ESCW/CONF` als `ESCW001-AM32.TXT` bis `ESCW999-AM32.TXT`, und jedes Schreiben sichert seinen Vermerk `ESCW.TXT`. Fehlt die Karte oder scheitert das Sichern, verlangt die Seite eine Bestätigung, und ein Schreiben ohne Backup geht nur nach dem roten 2s-Halten auf `2s HALTEN: OHNE BACKUP`. `Ohne Backup kann der Prüfstand die alten Werte nicht zurückspielen.`

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Karte beschäftigt: SCHREIBEN wartet auf ihre Antwort.` | Die Karte hat eine Anfrage noch nicht beantwortet. SCHREIBEN wartet auf die Antwort. |
| `Die Karte antwortete zu spät, nichts geladen. Versuche es erneut.` | Die Karte antwortete zu spät. Es wurde nichts geladen. Versuche es erneut. |
| `Die Karte ist voll oder ESCW001 bis ESCW999 sind belegt: Lösche Dateien.` | Die Karte ist voll, oder alle 999 Namen der Backups sind vergeben. Lösche Dateien. |
| `Die Karte nimmt die Datei nicht an: Prüfe ihren Schreibschutz.` | Die Karte nimmt die Datei nicht an. Prüfe ihren Schreibschutz. |
| `Schreiben auf die Karte gescheitert: Lege sie neu ein.` | Das Schreiben auf die Karte scheiterte. Lege sie neu ein. |
| `Lesen der Karte gescheitert: Lege sie neu ein.` | Das Lesen der Karte scheiterte. Lege sie neu ein. |
| `Die Datei ist nicht mehr auf der Karte: Wähle eine andere.` | Die Datei fehlt auf der Karte. Wähle eine andere Datei. |
| `Die Karte löschte die Datei nicht: Prüfe ihren Schreibschutz.` | Die Karte löschte die Datei nicht. Prüfe ihren Schreibschutz. |
| `Nichts geschrieben, kein Schreibvermerk auf der Karte: Prüfe sie, dann SCHREIBEN.` | Die Karte nahm den Schreibvermerk nicht an. Es wurde nichts geschrieben. Prüfe die Karte, dann schreibe erneut. |
| `Nichts geschrieben, kein Backup fasst die Melodie (`music`): Ändere sie, NEU AUSLESEN.` | Eine Zeile `music` enthält ein Byte außerhalb von 0x20 bis 0x7E. Es entsteht keine Backup-Datei, und es wird nichts geschrieben. Ändere die Melodie, dann NEU AUSLESEN. |

**Mehr:** [ESC-Signalleitung: Schreiben](https://github.com/subtilitas/rcbench/wiki/EscWire-de#schreiben)

### Die Seite ESC-Signalleitung lädt eine Datei nicht oder spielt ein Backup nicht zurück

Problem 78

**Was du siehst:** eine Zeile auf der Seite beginnt mit `Nicht geladen:` oder `Nicht zurückgespielt:` und endet mit einem Code. Eine abgelehnte Datei ändert nichts im Entwurf. Ein abgelehntes Zurückspielen sendet nichts an den ESC.

**Warum:** der Prüfstand liest eine Datei vollständig, bevor er sie lädt. Der Grund stammt aus den Dateicodes 1 bis 18 und den Restore-Codes 1 bis 11 der Seite [Ablehnungscodes](https://github.com/subtilitas/rcbench/wiki/EscWire-de#ablehnungscodes). Eine Zeilennummer zählt ab 1.

**Was du tust:** wähle eine andere Datei. Eine Datei mit einem Wert, den sein Feld nicht nimmt, lässt sich am Computer korrigieren.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Nicht geladen: diese Zeile gehört nicht hierher. Wähle eine andere (Code 8).` | Die Zeile ist nicht das, was das Format an dieser Stelle hat (Code 8). |
| `Nicht geladen: der Prüfstand kennt diesen Firmware-Namen nicht. Wähle eine andere (Code 9).` | Das Format kennt den Firmware-Namen nicht (Code 9). |
| `Nicht geladen: die Datei hat nicht die Länge, die ihre Firmware braucht. Wähle eine andere (Code 10).` | Die Zahl der Bytes passt nicht zur Firmware (Code 10). |
| `Nicht geladen: die Datei ist beschädigt oder wurde geändert. Wähle eine andere (Code 11).` | Die Prüfsumme passt nicht (Code 11). |
| `Ein Wert der Datei passt nicht: Korrigiere ihn oder wähle eine andere Datei.` | Ein Wert der Datei ist keiner, den sein Feld nimmt. Diese Ablehnung hat eine eigene Zeile ohne Code. |
| `Dieses Backup passt nicht zum ESC: Wähle ein anderes (Code 10).` | Ein Zurückspielen wird abgelehnt. Die Codes sind 1 bis 11 der Restore-Tabelle. |
| `Nicht zurückgespielt: die Datei nennt ihren ESC nicht. Wähle eine andere. (Code 11)` | Die Datei enthält keinen Namen zum Vergleichen (Restore-Code 11). |

**Mehr:** [ESC-Signalleitung: Ablehnungscodes](https://github.com/subtilitas/rcbench/wiki/EscWire-de#ablehnungscodes)

### STARTEN bei der ESC-STICK-Programmierung wird abgelehnt

Problem 79

**Was du siehst:** eine Zeile neben STARTEN auf der Seite MOTOR & ESC > PROGRAMMIEREN > `ESCs per Gasknüppel` nennt den Gas-Pin, das Netzteil oder ein Profil. Der Lauf startet nicht.

**Warum:** ein Lauf braucht einen Gas-Pin, den das Panel aus dem IOmcu gelesen hat, einen PD mini, von dem bekannt ist, dass er beim Start aus ist, und ein Profil von der Art, die die Engine fährt. 26 der 74 Profile sind von dieser Art.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der Gas-Pin ist noch nicht ausgelesen. Prüfe die Verbindung zum IOmcu.` | Das Panel hat die Zuordnung des Gas-Pins noch nicht aus dem IOmcu gelesen. |
| `Netzteil ist simuliert. START benötigt einen PD mini.` | Der PD mini steht auf SUPPLY > OPTIONEN auf AUS, daher tritt das Netzteilmodell des Panels an seine Stelle und schaltet nichts. |
| `Prüfe die Kabel des PD mini oder schalte ihn auf SUPPLY aus: Das Panel sieht nicht, ob er aus ist.` | STARTEN braucht einen Messwert, der nicht älter als 1000ms ist und in dem das Netzteil seinen Ausgang aus meldet, mit 20mA oder weniger für 200ms. Kein Messwert, ein älterer oder ein Netzteil, das nicht antwortet, lehnt STARTEN ab. |
| `Netzteil AUS ist nicht bestätigt. Schalte es aus. Die Handgriffe erscheinen, sobald AUS bestätigt ist.` | Ein Lauf mit Handgriffen wartet, bis AUS des Netzteils bestätigt ist. |
| `Der Prüfstand kann dieses Profil nicht (Grund): Mache es von Hand.` | Die Engine fährt dieses Profil nicht. Die Klammer nennt den Grund. Führe die Schritte von Hand aus. |

**Mehr:** [Stick-Programmierung: Vor einem Lauf](https://github.com/subtilitas/rcbench/wiki/StickProgramming-de#vor-einem-lauf)

### Ein Lauf der ESC-STICK-Programmierung endet mit einem Grund

Problem 80

**Was du siehst:** die Seite nennt, wie der Lauf endete. Nach jedem Ende ist das Gas auf MIN, das Netzteil aus und MOTOR AUS. Ein Grund, der ein Fehler ist, lässt die rote Signalsäule leuchten.

**Warum:** der Lauf zählt die Pieptöne des ESC am Phasenabgriff oder am Strom eines INA3221-Kanals und überwacht das Netzteil. Jeder Grund der Tabelle beendet den Lauf.

**Was du tust:** suche den Grund in der Tabelle, tu, was er sagt, und starte den Lauf neu.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der Prüfstand hat wegen Touch oder IOmcu gestoppt. Lies den Grund in der Meldungsleiste.` | Der Prüfstand löste selbst einen Stopp aus: Touch 500ms stumm, Touch-Ereignisse verloren bei einem Druck auf STOP oder beim Einschalten, oder Ablehnung oder Failsafe des IOmcu. Das Band nennt welche. |
| `Das Netzteil ging aus, von selbst oder per Abschaltung. Prüfe SUPPLY, dann starte neu.` | Der Ausgang ging aus: eine Abschaltung oder ein EIN, das das Netzteil verfallen ließ. |
| `1000ms kein Messwert vom Netzteil. Prüfe die Kabel des PD mini, dann starte neu.` | Der Zähler der Messwerte des Netzteils bewegte sich 1000ms nicht. |
| `Messwerte kamen zu langsam für PIEPTON MIN oder PAUSE MIN. Erhöhe sie in OPTIONEN.` | Drei späte INA3221-Fenster kamen hintereinander. |
| `Das Netzteil ging in 3000ms nicht an. Prüfe seinen Eingang auf SUPPLY, dann starte neu.` | Der Ausgang wurde nicht innerhalb von 3000ms als ein gemeldet. |
| `Das Netzteil bestätigte AUS nicht in 3000ms. Trenne seinen Eingang, wenn es noch an ist.` | Das Netzteil meldete seinen Ausgang nicht aus, bei gesunkenem Strom, innerhalb von 3000ms nach der Aufforderung des Laufs. Das rote Licht leuchtet. |
| `Eine Berührung ging verloren, bevor MOTOR EIN war. Starte neu.` | Touch-Ereignisse gingen verloren, bevor MOTOR EIN war. |
| `Ein Piepton ging auf dem Weg zum Panel verloren. Starte neu.` | Der Phasenabgriff verlor einen Piepton, oder ein Piepton erreichte den Lauf nicht. |
| `Der Phasenabgriff hielt während des Laufs an. Prüfe ihn auf SENSORS, dann starte neu.` | Die Aufnahme des Phasenabgriffs hielt an, oder kein Statuslesen sagt, dass sie läuft. |
| `Die erwarteten Pieptöne kamen nicht. Prüfe das Profil oder erhöhe ZEITLIMIT in OPTIONEN.` | Keine gewünschte Gruppe von Pieptönen wirkte innerhalb von ZEITLIMIT. |

**Mehr:** [Stick-Programmierung: Wie ein Lauf endet](https://github.com/subtilitas/rcbench/wiki/StickProgramming-de#wie-ein-lauf-endet)

### VERBINDEN auf der YGE-Seite endet mit einer Zeile zum Port

Problem 81

**Was du siehst:** eine Zeile auf der Seite YGE-ESCs nennt den Port, einen Pin oder den IOmcu. Es beginnt keine Sitzung.

**Warum:** die Sitzung nimmt für den ESC den Telemetriepin eines Programmierports. Sie wird abgelehnt, wenn der IOmcu den Port nicht hat, der Port keinen Pin hat oder der Prüfstand belegt ist. Die Seite warnt: `Schließe nur Telemetriesignal und Masse an. Zieh das Gaskabel ab; seine mittlere Ader (BEC) bleibt vom Prüfstand getrennt.` BEC steht für Battery Eliminator Circuit.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt. Halte danach erneut VERBINDEN.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Diesen Port hat der IOmcu nicht: Wähle einen anderen PORT.` | Der IOmcu hat weniger Ports als der verlangte. Wähle einen anderen PORT. |
| `Dieser Port hat keinen Pin: Gib ihm einen auf OUTPUTS.` | Der Port hat keinen Pin. Gib ihm einen auf OUTPUTS. |
| `Der IOmcu kann diesen Schritt gerade nicht: Tippe auf PIN ZURÜCK, dann VERBINDEN.` | Der IOmcu lehnte den Schritt in seinem jetzigen Zustand ab. |
| `Dieser IOmcu kann noch keinen YGE-ESC programmieren: Aktualisiere ihn.` | Der IOmcu hat keine Seite für YGE-ESCs. |

**Mehr:** [YGE-ESC-Programmierung: Verbinden](https://github.com/subtilitas/rcbench/wiki/YgeProgramming-de#verbinden)

### Die YGE-Seite beendet die Sitzung mit allen Ausgängen aus

Problem 82

**Was du siehst:** eine Zeile auf der Seite YGE-ESCs sagt, dass der ESC nicht antwortete, seine Tabelle nicht sandte oder dass die Verbindung endete. Alle Ausgänge sind aus.

**Warum:** ein Stopp, ein Fehler, ein verlorener Heartbeat oder eine Verbindung, die 200ms schweigt, parkt die Leitung und schaltet den PD mini und die 5V der Programmierports sofort aus, auch während eines Schreibens. Die Seite bietet dann PIN ZURÜCK an. Der IOmcu liest die Tabelle vor einem Schreiben erneut und lehnt es ab, wenn sie von dem Auslesen abweicht, aus dem der Entwurf entstand.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der ESC antwortete nicht, alles aus: Prüfe den Stecker, PIN ZURÜCK, VERBINDEN.` | Der ESC antwortete nicht. Prüfe den Stecker. Tippe auf PIN ZURÜCK, dann VERBINDEN. |
| `Der ESC sandte nicht alle Einstellungen, alles aus: Tippe auf PIN ZURÜCK, VERBINDEN.` | Der ESC sandte nicht alle Einstellungen. Tippe auf PIN ZURÜCK, dann VERBINDEN. |
| `Verbindung endete mit Fehler, alles aus: Tippe auf PIN ZURÜCK, dann VERBINDEN.` | Die Verbindung endete mit einem Fehler. Tippe auf PIN ZURÜCK, dann VERBINDEN. |
| `Die Schutzprüfung des IOmcu hielt das Schreiben an: Tippe auf NEU AUSLESEN.` | Die Schutzprüfung des IOmcu hielt das Schreiben an. Es wurde nichts gesendet. Tippe auf NEU AUSLESEN. |
| `Die Einstellungen sind nicht vollständig gelesen: Tippe zuerst auf NEU AUSLESEN.` | Die Tabelle wurde nicht vollständig gelesen. Tippe zuerst auf NEU AUSLESEN. |
| `Nicht geschrieben: BEC VOLTAGE nimmt diesen Wert nicht an. Ändere ihn (Index 25, Code 3).` | Das Feld nimmt den Wert nicht an. Ändere ihn. Die Zahlen sind der Index der Tabelle und der Code des IOmcu. BEC VOLTAGE nimmt 5,5V bis 8,4V, solange BEC UP TO 12V aus ist. |

**Mehr:** [YGE-ESC-Programmierung: Stopps und andere Schreiber](https://github.com/subtilitas/rcbench/wiki/YgeProgramming-de#stopps-und-andere-schreiber)

### Die YGE-Seite schreibt oder lädt nicht und nennt die Karte oder die Datei

Problem 83

**Was du siehst:** eine Zeile auf der Seite YGE-ESCs nennt die Karte, die Backup-Datei oder einen Wert einer Datei.

**Warum:** das erste Schreiben einer Sitzung sichert zuerst das Backup `BENCH/YGE/CONF/YGE001-<Typ>.TXT`, zum Beispiel `YGE001-5712` für den Typcode 5712. DATEIEN listet `YGE001` bis `YGE999`. Eine Datei eines anderen ESC-Typs oder mit einem Wert außerhalb der schreibbaren Menge wird mit dem Grund abgelehnt, und der Entwurf bleibt.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Die Karte antwortete zu spät, nichts geladen. Versuche es erneut.` | Die Karte antwortete zu spät. Es wurde nichts geladen. Versuche es erneut. |
| `Die Karte ist voll oder YGE001 bis YGE999 sind belegt: Lösche Dateien.` | Die Karte ist voll, oder alle 999 Namen sind vergeben. Lösche Dateien. |
| `Die Karte antwortete 10s nicht, nichts geschrieben: Lege sie neu ein.` | Die Karte antwortete nicht innerhalb von 10s. Es wurde nichts geschrieben. Lege sie neu ein. |
| `Ausgelesenes ergibt keine Datei: Tippe auf NEU AUSLESEN.` | Was das Auslesen lieferte, ergibt keine Datei. Tippe auf NEU AUSLESEN. |
| `Sie hält einen Wert, den dieser ESC nicht nimmt. Wähle eine andere.` | Die Datei enthält einen Wert, den der ESC nicht nimmt. Die Zeile beginnt mit `Datei nicht geladen:`. Wähle eine andere Datei. |

**Mehr:** [YGE-ESC-Programmierung: Dateien](https://github.com/subtilitas/rcbench/wiki/YgeProgramming-de#dateien)

## Versorgung und Stromsensoren

### Das Alarmband meldet, dass der PD mini oder das Netzteil seinen Ausgang ausgeschaltet hat

Problem 84

**Was du siehst:** das Alarmband nennt den PD mini, die Eingangsspannung, eine Grenze oder den IOmcu. Der Ausgang von SUPPLY ist aus.

**Warum:** der PD mini, der IOmcu oder das Panel hat den Ausgang ausgeschaltet. Der Ausgang bleibt aus, bis du ihn mit dem 2s-Halten auf NETZTEIL EIN wieder einschaltest.

**Was du tust:** suche die Zeile in der Tabelle, beseitige die Ursache, dann schalte den Ausgang auf SUPPLY wieder ein.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `PD mini aus: Eingang 6.18V, nötig 6.0V + 0.5V. Senke die Spannung.` | Die Eingangsspannung des PD mini fiel unter den Sollwert plus 0,5V. Zwei aufeinanderfolgende Messwerte lösen das aus. Vom Einbruch bis zur Abschaltung vergeht etwa 1,0s bei sofortigen Antworten. Das Band nennt beide Werte. Senke die Spannung oder erhöhe den Eingang. |
| `Der PD mini schaltete sich selbst ab. Prüfe Last und Eingang, dann schalte ihn ein.` | Der PD mini schaltete sich selbst ab. Prüfe die Last und seinen Eingang. |
| `Das Netzteil überschritt die Grenze 1.50A, es ist aus. Prüfe die Last.` | Das Netzteil überschritt die Abschaltgrenze, die du gesetzt hast. Die Einheit ist A bei einer Stromgrenze und V bei einer Spannungsgrenze. Prüfe die Last. |
| `Der IOmcu schaltete das Netzteil aus. Sieh ins Statusband, dann schalte es wieder ein.` | Der IOmcu schaltete den Ausgang aus. Das Band nennt den Grund. |
| `Das Netzteil antwortet nicht, es ist aus. Prüfe seine Kabel, dann schalte es ein.` | Das Netzteil hat aufgehört zu antworten. Das Panel schaltet den Ausgang aus, damit er nicht von selbst zurückkommt, wenn das Netzteil wieder antwortet. |
| `Keine Werte vom Netzteil, es ist aus. Prüfe seine Kabel, dann schalte es ein.` | Von einem PD mini, der antwortet, kam 3000ms lang kein Messwert. Prüfe seine Kabel. |

**Mehr:** [Screens: Netzteil](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#netzteil)

### Der PD mini schaltet nicht ein, nimmt einen Wert nicht an oder seine Pins werden abgelehnt

Problem 85

**Was du siehst:** eine Zeile im Alarmband oder auf SUPPLY sagt, dass der PD mini nicht antwortet, nicht schaltet, die Spannung nicht annimmt oder dass sich seine Pins oder Anschlüsse änderten.

**Warum:** das Panel steuert den PD mini über den IOmcu, über seine Pins und eine serielle Leitung. NETZTEIL EIN ist grau und nimmt kein Halten an, solange der Kopf `ANTWORTET NICHT` zeigt. Der IOmcu lehnt reservierte Pins, Ausgangspins, Pins des Sensorbusses oder des Phasenabgriffs und den anderen Pin des PD mini ab. Er ändert die Pins nur, solange der Ausgang des Moduls AUS zeigt. Die Meldung verschwindet, sobald ein Lesen die verlangte Verdrahtung bestätigt.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `PD mini antwortet nicht. Prüfe seine Pins in den OPTIONEN und die Kabel.` | Ein Tippen auf NETZTEIL EIN, solange der Kopf `ANTWORTET NICHT` zeigt. Prüfe die Pins unter OPTIONEN und die Kabel. |
| `Das Netzteil ging nicht an. Prüfe Eingang und Kabel des PD mini, dann versuche es neu.` | Das Netzteil ging nicht an. Prüfe Eingang und Kabel des PD mini, dann versuche es neu. |
| `Der PD mini schaltete nicht. Bleibt er an, trenne seinen Eingang. Prüfe die Kabel.` | Der PD mini schaltete nicht. Bleibt er an, trenne seinen Eingang, dann prüfe die Kabel. |
| `Der PD mini nahm Spannung oder Strom nicht an. Prüfe seine Kabel, dann stelle neu ein.` | Der PD mini nahm Spannung oder Strom nicht an. Prüfe seine Kabel, dann stelle neu ein. |
| `Dieser IOmcu kann den PD mini nicht zurücksetzen. Aktualisiere ihn oder trenne den PD mini.` | Die Firmware des IOmcu ist zu alt, um den PD mini zurückzusetzen. Aktualisiere ihn oder trenne den PD mini. |
| `Dieser IOmcu kann den PD mini noch nicht steuern. Aktualisiere ihn über UPDATES.` | Der IOmcu hat keine Seite für den PD mini. |
| `PD-mini-Pins abgelehnt. Prüfe sie in den OPTIONEN von SUPPLY.` | Der IOmcu lehnte die Pins ab. Zum Beispiel wird RX auf GPIO 17 abgelehnt, wenn Sensor SDA GPIO 16 ist, weil SCL dann GPIO 17 ist. Wähle andere Pins. |
| `Der IOmcu nahm die neuen Pins nicht an, der PD mini ist evtl. noch an. Trenne ihn.` | Der Zustand des Moduls war EIN oder das Lesen scheiterte, daher nahm der IOmcu die Pins nicht an. Das Modul kann sich zwischen Lesungen über seine Taste oder AUTO OUT selbst einschalten. Trenne seinen Eingang. |
| `Die Anschlüsse des PD mini änderten sich, er ist aus. Schalte ihn auf SUPPLY wieder ein.` | Eine Änderung der Anschlüsse erreichte einen eingeschalteten Ausgang, zum Beispiel VERWERFEN nach einem abgelehnten Speichern auf der Warnung beim Verlassen von SETUP. Der Ausgang wird ausgeschaltet. |
| `Das Netzteil wurde im SETUP geändert, es ist aus. Schalte es auf SUPPLY wieder ein.` | Das Netzteil wurde auf SETUP geändert. Der Ausgang wird ausgeschaltet. |

**Mehr:** [Screens: Netzteil](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#netzteil); [Screens: Die Zeilen des PD mini](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#die-zeilen-des-pd-mini)

### Der Ausgang bleibt nach dem 2s-Halten auf EIN aus

Problem 86

**Was du siehst:** eine Zeile im Alarmband sagt, dass der Ausgang oder PROG 5V aus bleibt. Das Halten der Taste ist zu Ende.

**Warum:** ein EIN, das 2s gehalten wird, gilt nur, wenn zwischen dem Beginn des Haltens und dem Befehl nichts dazwischen kam. Ein STOP, ein AUS, eine Änderung der PD-mini-Anschlüsse, eine verlorene Berührung oder ein laufendes Bluetooth-Koppeln lässt das Panel das EIN verwerfen. Eine Servo- oder ESC-Programmierung, die einen Port oder das Netzteil belegt, lehnt es ebenfalls ab.

**Was du tust:** suche die Zeile in der Tabelle, tu, was sie sagt, und halte die Taste erneut.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Der Ausgang bleibt aus: Nach dem Halten kam ein STOP oder sein Lösen. Halte die Taste neu.` | Nach dem Halten kam ein STOP oder sein Lösen. |
| `Der Ausgang bleibt aus: Nach dem Halten kam ein AUS. Halte die Taste noch einmal.` | Nach dem Halten kam ein AUS. |
| `PROG 5V bleibt aus: Nach dem Halten kam ein AUS. Halte die Taste noch einmal.` | Nach dem Halten von PROG 5V EIN kam ein AUS. |
| `Der Ausgang bleibt aus: Die PD-mini-Anschlüsse änderten sich. Halte die Taste noch einmal.` | Die Anschlüsse des PD mini änderten sich nach dem Halten. |
| `Beim Einschalten ging eine Berührung verloren, PROG 5V bleibt aus. Halte die Taste erneut.` | Beim Einschalten ging eine Berührung verloren. Der Prüfstand schaltet SERVO und MOTOR aus. |
| `Das Netzteil bleibt aus: Ein Bluetooth-Koppeln läuft. Schließe es zuerst ab.` | Das Flash-Schreiben der Schlüssel eines Koppelns blockiert NETZTEIL AUS und die Abschaltungen. Schließe zuerst das Koppeln ab. |
| `Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.` | Der Servoprogrammierer belegt das Netzteil. Öffne ihn auf SERVO und tippe auf VERLASSEN. |
| `ESC-Programmierung belegt das Netzteil. Öffne sie, tippe auf ZURÜCK oder PIN ZURÜCK.` | Die ESC-Programmierung belegt das Netzteil. |
| `Eine Programmierung belegt einen PROG-Port und dessen 5V. Tippe dort auf VERLASSEN.` | Ein Programmierport belegt das PROG 5V. Solange er es tut, schaltet ein Tippen auf das PROG-5V-Feld nichts. |

**Mehr:** [Carrier: Das Feld PROG 5V](https://github.com/subtilitas/rcbench/wiki/Carrier-de#das-feld-prog-5v)

### Das Alarmband meldet, dass PROG 5V fehlt, ausgefallen ist oder nicht bestätigt wurde

Problem 87

**Was du siehst:** das Alarmband nennt PROG 5V mit einer Spannung des INA3221-Kanals. Alle Ausgänge sind aus, auch SERVO und MOTOR.

**Warum:** INA3221 0x40 CH3 misst die 5V der Programmierports auf dem Carrier. Nach jedem EIN liest das Panel 50ms-Mittelwerte dieser Spannung. Ein Befund ist ein Fehler des Prüfstands. Das nächste PROG 5V EIN startet den 5V-Wandler neu.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `PROG 5V FEHLT: 3.1V NACH 200ms. PRÜFE DIE VERSORGUNGSSPANNUNG` | Bis 200ms nach dem EIN kein Messwert von 4750mV oder mehr. Bei einem Eingang von 5V kann der Wandler keine 5V erzeugen. Was er dort erzeugt, ist nicht gemessen. |
| `PROG 5V brach ein (INA3221 0x40 CH3: 0.12V), alles aus. Prüfe Servo und Kabel.` | Nachdem die 5V einmal 4750mV oder mehr erreichten, fielen zwei aufeinanderfolgende Messwerte unter 3000mV, beide mindestens 500ms nach dem EIN. Ein bremsendes Servo speist Energie in die 5V zurück, und eine Zenerdiode an der Schiene nimmt sie auf. Prüfe das Servo und die Verkabelung. |
| `PROG 5V EIN wurde nicht bestätigt. Prüfe das CAN-Kabel, dann versuche es neu.` | Der IOmcu antwortete nicht auf das EIN. Das AUS folgt. Prüfe das CAN-Kabel. |

**Mehr:** [Carrier: PROG 5V fehlt oder ausgefallen](https://github.com/subtilitas/rcbench/wiki/Carrier-de#prog-5v-fehlt-oder-ausgefallen)

### Das Alarmband meldet, dass die Sensoreinstellung abgelehnt wurde

Problem 88

**Was du siehst:** eine Zeile im Alarmband endet mit `Prüfe SENSORS.` oder nennt die Sensoreinstellung. Der betroffene Monitor bleibt aus.

**Warum:** das Panel sendet dem IOmcu die Pins, die Adressen, die Shunts und die Grenzen der Strommonitore (INA228 und INA3221). Der IOmcu lehnt eine Einstellung ab, die er nicht nutzen kann, und behält, was er hielt. Eine abgelehnte Einstellung wird erst wieder geschrieben, wenn sie sich auf SETUP > SENSORS ändert.

**Was du tust:** suche die Zeile in der Tabelle, korrigiere den Eintrag auf SETUP > SENSORS und prüfe, dass die Zeile verschwunden ist.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `SDA oder SCL der Sensoren nicht festgelegt. Prüfe SENSORS.` | Ein Monitor ist eingeschaltet und ein Pin steht auf -1. Keiner der beiden Monitore wird auf der Seite eingeschaltet. |
| `INA228 und INA3221 nutzen beide 0x40. Prüfe SENSORS.` | Der INA228 liegt auf der Adresse eines bestückten INA3221. Keiner von beiden wird gelesen. |
| `Sensor-Pins GPIO 16/GPIO 17 abgelehnt. Prüfe SENSORS.` | Der IOmcu lehnte die Pins ab: Sie sind an einen Ausgang gebunden, vom PD mini oder vom Phasenabgriff belegt oder reserviert. Beide Monitore bleiben aus. Die Zeile steht 30s oder bis zum Tippen, einmal je Änderung. |
| `INA228-Shunt oder Höchststrom abgelehnt. Prüfe SENSORS.` | Die Spannung des Shunts beim Höchststrom überschreitet 163,84mV, oder der Bereich, den er ergibt, überschreitet 2000A. Der INA228 bleibt aus. |
| `INA228 Shunt x Höchststrom über 163.84mV: an 1000uΩ bis 163.8A. Prüfe SENSORS.` | Dasselbe, mit dem höchsten Strom, den der Shunt zulässt. |
| `INA3221-Einstellungen abgelehnt. Prüfe SENSORS.` | Der IOmcu lehnte die INA3221-Einstellung ab. Er behält, was er hielt. |
| `INA3221 0x41 hat alle Kanäle aus. Prüfe SENSORS.` | Ein bestückter Baustein hat alle drei Shunts auf AUS. Es wird keine Zuordnung geschrieben, bis einer wieder an ist. |
| `INA3221-Grenzen abgelehnt. Prüfe SENSORS.` | Der IOmcu lehnte das Schreiben der Grenzen ab. Er behält die Grenzen, die er hielt, und das Panel schreibt erst wieder, wenn sich eine Grenze ändert. |
| `SERVO oder MOTOR ist EIN. Sensorwerte bleiben. Schalte aus, dann ändere SENSORS erneut.` | SERVO oder MOTOR ist EIN, und der IOmcu behält die Einstellung, die er hält. |

**Mehr:** [Screens: SENSORS: die Strommonitore](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sensors-die-strommonitore)

### Das Alarmband meldet, dass ein Stromsensor nicht antwortet

Problem 89

**Was du siehst:** eine Zeile im Alarmband nennt einen INA228 oder INA3221 und eine Adresse oder den Sensorbus.

**Warum:** ein Sensor, der eingeschaltet ist und 2,5s nach seiner Einstellung nicht antwortet oder nach einer Antwort verstummt, hat die erste Zeile der Tabelle. Der IOmcu sucht auf dem Bus nach einem Gerät dort, wo der Baustein sein könnte. Eine Leitung, die tief liest, ohne dass etwas sie hält, etwa Pins ohne Baustein und ohne Pull-up, ist kein blockierter Bus.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `INA228 antwortet nicht unter 0x45. Prüfe Kabel und SENSORS.` | Prüfe die Kabel und die Adresse auf SENSORS. |
| `INA228 antwortet nicht unter 0x45, eines unter 0x44. Stelle diese Adresse auf SENSORS ein.` | Die Suche fand ein Gerät unter einer anderen Adresse. Stelle diese Adresse auf SENSORS ein. |
| `Gerät an 0x40 (1408h) ist kein INA3221 und bleibt ungenutzt. Prüfe die Adresse auf SENSORS.` | Etwas antwortet unter der Adresse des Bausteins mit einer anderen Kennung. Das Gerät wird nicht benutzt. Prüfe die Adresse auf SENSORS. |
| `Sensorbus blockiert, das Panel versucht ihn zu lösen. Bleibt es dabei, prüfe die Sensorkabel.` | Der IOmcu fand SDA oder SCL tief gehalten und taktet den Bus frei. Bleibt die Zeile, prüfe die Sensorkabel. |
| `INA3221 hat sich zurückgesetzt. Prüfe seine Versorgung.` | Der IOmcu fand den INA3221 in seiner Einschalt-Einstellung und stellte ihn 1000ms später neu ein. Die Zeile erscheint einmal je Zurücksetzen. Die Fenster dieser 1000ms enthalten keine Messwerte. |

**Mehr:** [Screens: SENSORS: die Strommonitore](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sensors-die-strommonitore)

### Das Alarmband meldet, dass ein Stromsensor über seinem Bereich oder seiner Grenze liegt

Problem 90

**Was du siehst:** eine Zeile im Alarmband nennt den INA228 oder einen INA3221-Kanal mit einem Strom.

**Warum:** ein INA228 las das Ende seines Bereichs im letzten Fenster von 50ms, oder ein INA3221-Kanal überschritt die für ihn gesetzte Grenze. Keine der beiden Zeilen erscheint bei Messbereichswarnung AUS, außer der Grenze eines Kanals.

**Was du tust:** suche die Zeile in der Tabelle und tu, was sie sagt.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Mehr Strom, als der INA228 zeigen kann. Erhöhe INA228-Höchststrom auf SENSORS.` | Der INA228 las das Ende seines Bereichs im letzten Fenster von 50ms oder seit dem Einschalten. Erhöhe INA228-Höchststrom auf SENSORS. |
| `INA3221 0x41 CH2 (PORT 1) ging über seine Grenze von 0.80A. Prüfe die Last.` | Ein Fenster des Kanals überschritt seine Grenze seit dem letzten Lesen. Das Ziel in Klammern ist, was der Kanal beobachtet. Prüfe die Last. |
| `Ein INA3221-Kanal ging über seine Grenze, welcher ist unbekannt. Prüfe die Lasten.` | Der Zähler der Überschreitungen stieg, und die Antwort, die den Kanal nennt, kam nicht an. Die Zeile erscheint nach dem Lesen beim nächsten Verbindungsaufbau. |

**Mehr:** [Screens: SENSORS: die Strommonitore](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sensors-die-strommonitore)

### Das Alarmband meldet, dass der Strom des INA228 rückwärts fließt

Problem 109

**Was du siehst:** `Der INA228-Strom fließt rückwärts. Prüfe Stromrichtung auf SENSORS oder WIRELESS.` im Alarmband während eines Motorlaufs. MOTOR & ESC zeigt den Strom mit dem verdrahteten INA228 und mit dem Servo Modul als `<-0.5A`, mit einem Leistungsmodul mit Minuszeichen.

**Warum:** der Motor läuft, und der INA228 las 1s lang -0,5A oder weniger. Auf manchen Platinen sitzt der Akku auf der Seite des Shunts, auf der der Chip den Strom andersherum liest. Die XT90-Platine ist eine davon.

**Was du tust:** stelle die Platine einmal ein. Der Motor muss dafür nicht laufen.

1. Tippe auf MOTOR AUS.
2. Verdrahteter INA228: Öffne SETUP > SENSORS > INA228. Leistungsmodul: Öffne SETUP > WIRELESS und tippe auf LEISTUNGSMODUL.
3. Stelle Platine für die XT90-Platine auf XT90. Ändere bei jeder anderen Platine Stromrichtung.
4. Tippe auf SPEICHERN.

**Prüfung:** der nächste Motorlauf zeigt den Strom ohne Minuszeichen.

**Grenze:** die Zeile kommt einmal je Einschalten. Ein ESC, der den Motor bremst, speist einen echten Strom in den Akku zurück; solange das Gas fällt, meldet das Panel nichts. Der INA228 eines Servo Moduls hat keine Zeile Platine und keine Zeile Stromrichtung.

**Mehr:** [Screens: SENSORS: die Strommonitore](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sensors-die-strommonitore)

### Das Alarmband meldet, dass der IOmcu ein Gerät noch nicht lesen kann

Problem 91

**Was du siehst:** eine Zeile im Alarmband sagt, dass dieser IOmcu etwas noch nicht kann, und nennt UPDATES oder eine Version.

**Warum:** Panel und IOmcu haben verschiedene Firmware-Versionen, und das Panel schaltet ein Gerät ein, für das die Firmware des IOmcu keine Seite hat.

**Was du tust:** aktualisiere den IOmcu auf UPDATES. Nennt die Zeile eine Version, installiere diese oder eine neuere.

| Text im Panel | Bedeutung und was du tust |
|---|---|
| `Dieser IOmcu kann die Stromsensoren noch nicht lesen. Aktualisiere ihn über UPDATES.` | Ein Strommonitor ist eingeschaltet und die Firmware des IOmcu ist dafür zu alt. Die Zeile erscheint beim Verbindungsaufbau und wenn ein Monitor bei antwortendem IOmcu eingeschaltet wird. |
| `Der Servostrom kommt vom PD mini. Aktualisiere den IOmcu auf 0.16.0 für den INA3221.` | Der INA3221 ist mit CH1 an und die Firmware des IOmcu ist älter als 0.16.0. Dann misst der PD mini die Servoschiene. |
| `Dieser IOmcu kann den AS5600 noch nicht lesen. Aktualisiere ihn über UPDATES (ab 0.15.0).` | Der AS5600 ist eingeschaltet, und der IOmcu ist älter als 0.15.0. |
| `Dieser IOmcu kann den Phasenabgriff noch nicht lesen. Aktualisiere ihn über UPDATES.` | Der Phasenabgriff ist eingeschaltet, und der IOmcu hat keine Seite dafür. |

**Mehr:** [Die Verbindung zum IOmcu](https://github.com/subtilitas/rcbench/wiki/Link-de)

## Module und Bluetooth

### Welches Modul ich brauche

Problem 92

**Was du siehst:** Die Dokumentation nennt mehrere Funkplatinen.

**Warum:** Jedes Modul hat eine Aufgabe. Der Prüfstand läuft ohne jedes davon.

**Was du tust:** Wähle nach der Aufgabe. Die Tabelle mit den Platinen steht in der [README](https://github.com/subtilitas/rcbench/blob/main/README-de.md#module).

| Aufgabe | Modul |
|---|---|
| den Strom eines ESC ohne Leitungen zum Prüfstand messen | Leistungsmodul, Anzeigemodul, rundes Modul oder 1.69-Modul |
| einen Propeller oder Impeller auswuchten | Auswuchtmodul |
| den Winkel eines Ruders messen | 1.69-Modul oder rundes Modul in der Rolle ANGLE |
| bis zu 9 Servos entfernt vom Prüfstand testen | Servo Modul |
| Werte mit einem kabellosen Drehknopf verstellen | M5Stack Dial |

**Mehr:** [Die Sensormodule](https://github.com/subtilitas/rcbench/wiki/Nodes-de)

### `Geht nicht an: Leistungsmodul sendet nicht. Verbinde es oder stelle INA228-Quelle auf WIRED.`

Problem 93

**Was du siehst:** Diese Zeile im Warnband, wenn du auf MOTOR & ESC oder ESC STICK einschaltest.

**Warum:** INA228-Quelle steht auf NODE, und in den letzten 100ms kam kein Messwert des Leistungsmoduls.

**Was du tust:**

1. Schalte das Modul ein und warte, bis SETUP > WIRELESS seine Verbindung zeigt.
2. Ist kein Modul gebunden, tippe auf Modul suchen, dann auf das Modul, dann auf BINDEN.
3. Um ohne das Modul zu arbeiten, stelle INA228-Quelle auf WIRED.

**Mehr:** [Das Leistungsmodul auf WIRELESS](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#wireless-das-leistungsmodul)

### `Geht nicht an: Leistungsmodul liest nicht alles. Stelle Platine und Adresse in WIRELESS neu.`

Problem 94

**Was du siehst:** Diese Zeile im Warnband, wenn du auf MOTOR & ESC oder ESC STICK einschaltest, und `MODULWERT NICHT LESBAR` auf SETUP > WIRELESS.

**Warum:** Der Speicher des Moduls gab seinen Shunt, seinen Spannungsfaktor oder die Adresse seines INA228 nicht zurück. Das Modul sendet dann keinen Messwert: Mit falschem Shunt oder Faktor ist jeder Wert falsch. Den Shunt sendet das Panel von selbst, Faktor und Adresse brauchen eine Wahl.

**Was du tust:**

1. Öffne den Eintrag LEISTUNGSMODUL in SETUP > WIRELESS. Zeigt INA228-Adresse `NICHT LESBAR`, tippe auf `>`: Sie zeigt `AUTO`, das passt für ein Modul mit einem INA228. Bei mehreren schalte weiter bis zur richtigen Adresse. Zeigt Platine `NICHT LESBAR`, tippe darauf und wähle die Messplatine im Modul.
2. Kommt die Zeile beim nächsten Start des Moduls wieder, behält sein Speicher keinen Wert: Tausche das ESP32-Board des Moduls.
3. Um ohne das Modul zu arbeiten, stelle INA228-Quelle auf WIRED.

**Mehr:** [Ein Shunt oder eine Adresse, die nicht lesbar sind](https://github.com/subtilitas/rcbench/wiki/Nodes-setup-de#ein-shunt-oder-eine-adresse-die-nicht-lesbar-sind)

### `SERVO MODUL: SCHIENE EVTL. NOCH EIN. MODUL STROMLOS MACHEN.`

Problem 95

**Was du siehst:** Die Zeile endet mit `PRÜFSTAND-AUSGÄNGE AUS`. Statt der Schiene kann sie Ports nennen, zum Beispiel `S3` oder `S1-S3`. Jedes Einschalten wird abgelehnt mit `GEHT NICHT AN: SERVO MODUL HAT EIN AUS NICHT ANGENOMMEN. TRENNE SEINE VERSORGUNG`.

**Warum:** Das Panel hat ein AUS gesendet, und das Servo Modul hat es 1000ms lang nicht angenommen. Das Panel hat alle Ausgänge des Prüfstands ausgeschaltet und wiederholt das AUS.

**Was du tust:**

1. Bleib von den Servos am Modul weg. Trenne die Versorgung des Moduls.
2. Danach kann das Band `SERVO MODUL VERLOREN, AUSGANG WAR EIN: HOLE ES NÄHER. STOP, 2s HALTEN, DANN NEU EIN` zeigen. Das ist die verlorene Verbindung.
3. Löse den STOP: Halte ihn 2s.
4. Schließe die Versorgung des Moduls wieder an und warte, bis SETUP > WIRELESS seine Verbindung zeigt.

**Mehr:** [Ein AUS, das das Modul nicht annimmt](https://github.com/subtilitas/rcbench/wiki/Nodes-servo-de#ein-aus-das-das-modul-nicht-annimmt)

### `KOPPELN GESCHEITERT. STARTE MODUL NEU: MENÜ IN 10s, BOND, KOPPELN HALTEN. DANN Modul koppeln`

Problem 96

**Was du siehst:** Diese Zeile im Band, und `FEHLGESCHLAGEN` 3s lang in der Zeile Bond auf SETUP > WIRELESS > SERVO MODUL.

**Warum:** Das Koppeln endete nicht innerhalb von 30s mit einer bestätigten Zahl. Meist ist das Koppelfenster des Moduls zu. Es öffnet 30s lang nach 2s Halten von `KOPPELN`, und `KOPPELN` erreicht man nur über `MENÜ`, das nach dem Einschalten oder einem Neustart 10s lang erscheint. Weitere Ursachen: Die Zahl wurde nicht innerhalb von 30s auf beiden Bildschirmen bestätigt, `NEIN` oder `Nicht die gleiche Zahl` wurde gedrückt, oder die Verbindung endete.

**Was du tust:**

1. Starte das Modul neu: Schalte seine Versorgung aus und ein.
2. Tippe innerhalb von 10s auf `MENÜ` im Startbildschirm, dann auf `BOND >`.
3. Halte `KOPPELN` 2s lang. Das Fenster ist 30s offen.
4. Halte innerhalb der 30s `Modul koppeln` 2s lang auf SETUP > WIRELESS > SERVO MODUL. Vergleiche die Zahl auf beiden Bildschirmen und halte `GLEICHE ZAHL` am Modul und `Gleiche Zahl` am Panel 2s lang.

**Mehr:** [Bonding](https://github.com/subtilitas/rcbench/wiki/Nodes-servo-de#bonding)

### `KEINE FIRMWARE` beim Leistungsmodul auf UPDATES

Problem 97

**Was du siehst:** Ein Tippen zeigt `Dieses Release hat keine Firmware für dieses Gerät: Suche nach einem neueren.`

**Warum:** Das Modul ist ein Waveshare ESP32-C6-Touch-LCD-1.47. Dieses Board ist eingestellt, und die Releases enthalten kein Image dafür.

**Was du tust:** Benutze das Modul mit der Firmware weiter, die es hat. Nimm für ein neues Modul das runde Modul.

**Mehr:** [Das eingestellte C6-1.47-Modul](https://github.com/subtilitas/rcbench/wiki/Nodes-de#das-eingestellte-c6-147-modul)

### Das 1.69-Modul geht aus, sobald die Taste PWR losgelassen ist

Problem 98

**Was du siehst:** An der Zelle leuchtet der Bildschirm, solange PWR gehalten ist, und wird beim Loslassen dunkel.

**Warum:** Boards vor V2 führen die Selbsthaltung an einen anderen Pin (IO35 statt IO41). Das Image hält dort die Versorgung nicht.

**Was du tust:** Lies die Version auf dem Board ab. Nimm ein Board ab V2.0.

**Mehr:** [Das 1.69-Modul](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169-de#pins)

## SD-Karte, Dateien und WLAN

### `Karte ohne FAT32/exFAT: SETUP > SD CARD > Karte formatieren.`

Problem 99

**Was du siehst:** diese Zeile auf LOGS, oder `nicht FAT32/exFAT` beim Start.

**Warum:** Die Karte ist mit NTFS oder einem anderen Dateisystem formatiert, oder sie hat eine GPT-Partitionstabelle.

**Was du tust:**

1. Kopiere die Dateien, die du brauchst, von der Karte. Das Formatieren löscht sie.
2. Öffne SETUP > SD CARD und tippe auf Karte formatieren, die letzte Zeile.
3. Halte 2s HALTEN ZUM FORMATIEREN 2s lang und warte auf `Formatiert:`.

**Mehr:** [Karte formatieren](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sd-card-karte-formatieren)

### Ein Lauf wird nicht aufgezeichnet

Problem 100

**Was du siehst:** das Band nennt die Karte, wenn ein Lauf startet, mit einer der fünf Meldungen der Tabelle.

**Warum:** es wurde keine Laufdatei angelegt. Der Lauf selbst geht weiter.

**Was du tust:** Suche die Meldung in der Tabelle und tue, was die letzte Spalte sagt.

| Meldung | Was geschah | Was du tust |
|---|---|---|
| `Keine Karte: Der Lauf wird nicht aufgezeichnet. Lege eine ein, dann schalte neu ein.` | keine Karte ist eingebunden, der Lauf wurde nie geöffnet | Lege eine Karte ein, dann schalte neu ein. |
| `Karte ohne FAT32 oder exFAT: Lauf nicht aufgezeichnet. Formatiere sie auf SETUP > SD CARD.` | die Karte trägt kein FAT-Volume, darum ist nichts eingebunden | Formatiere die Karte: SETUP > SD CARD > Karte formatieren. Das löscht sie. |
| `Karte nicht lesbar: Der Lauf wird nicht aufgezeichnet. Lege sie neu ein.` | die Karte ließ sich nicht auflisten oder ein Name nicht suchen, oder sie wird nicht eingebunden | Lege die Karte neu ein. |
| `Karte nimmt keine Datei an: Lauf nicht aufgezeichnet. Prüfe den Riegel oder lösche in FILES.` | es ließ sich keine Laufnummer anlegen | Prüfe den Riegel, oder lösche Dateien in FILES. |
| `Die Karte ist zu langsam: Lauf nicht aufgezeichnet. Nimm eine andere Karte.` | jede Zeile wurde verworfen, darum gibt es keine Datei für diesen Lauf | Nimm eine andere Karte. |

**Mehr:** [Die Meldungen der Karte in einem Lauf](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#die-meldungen-der-karte-in-einem-lauf)

### Eine Aufzeichnung hat Lücken oder endet früh

Problem 101

**Was du siehst:** das Band zeigt eine der vier Meldungen der Tabelle, während ein Lauf aufgezeichnet wird oder wenn er endet.

**Warum:** es gibt eine Laufdatei, und Zeilen fehlen oder das Ende fehlt. Ein fehlgeschlagenes Schreiben oder Schließen ist ein Fehler: Der Prüfstand schaltet SERVO, MOTOR und das Netzteil aus.

| Meldung | Was geschah |
|---|---|
| `Die Karte war zu langsam: Die Aufzeichnung hat Lücken. Nimm eine andere Karte.` | einige Zeilen wurden verworfen; die Zeitspalte der Datei zeigt, wo |
| `Die Karte nimmt keine Daten mehr an: Die Aufzeichnung endet hier. Prüfe die Karte.` | ein Schreibzugriff im Lauf ist fehlgeschlagen; jede spätere Zeile wird abgewiesen. Eine Karte, die im Lauf gezogen wird, fällt an diesem Fehler auf |
| `Die Karte nahm keine Daten mehr an: Das Ende des Laufs fehlt. Prüfe die Karte.` | derselbe Fehler, beim Schließen des Laufs noch einmal gemeldet |
| `Kartenfehler beim letzten Schreiben: Das Ende der Aufzeichnung fehlt. Prüfe die Karte.` | das Schließen ist fehlgeschlagen, darum fehlen die Zeilen seit dem letzten Übertragen in der Datei |

**Was du tust:** Prüfe die Karte, dann wiederhole den Lauf.

1. Prüfe, ob die Karte ganz im Steckplatz sitzt und ihr Riegel offen ist.
2. Nimm eine andere Karte, wenn dieselbe Meldung wiederkommt.
3. Wiederhole den Lauf.

**Mehr:** [Die Meldungen der Karte in einem Lauf](https://github.com/subtilitas/rcbench/wiki/Screens-bench-de#die-meldungen-der-karte-in-einem-lauf)

### Die Browserseite zeigt den gesuchten Lauf nicht

Problem 102

**Was du siehst:** Der Lauf steht in keiner der beiden Spalten, oder die Seite zeigt einen Ordner, den du vorher geöffnet hast.

**Warum:** Die linke Spalte öffnet im Ordner Auto-Aufzeichnungen (`BENCH/LOGS`), die rechte im Ordner Testaufzeichnungen (`USER/LOGS`). In jeder ist die neueste Aufzeichnung gewählt. Die Läufe eines Servos mit Etikett liegen in keinem von beiden, sondern im Ordner des Servos in `Servos`. Ein Tab im Browser behält die Ordner, die du darin geöffnet hast.

**Was du tust:**

1. Tippe auf AKTUALISIEREN.
2. Bei einem Servo mit Etikett tippe auf die Taste mit dem Ordnernamen, bis sie den Namen der Karte zeigt. Öffne `Servos`, dann den Ordner mit der Nummer vom Etikett. Das erste Tippen wählt einen Ordner, das zweite öffnet ihn.
3. Willst du wieder beide Log-Ordner sehen, gib die Adresse des Panels in einem neuen Tab ein.

**Mehr:** [Welche Logs geschrieben werden, und wohin](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#sd-card-welche-logs-geschrieben-werden-und-wohin)

### Dateien tragen das Jahr 1980

Problem 103

**Was du siehst:** Ein Computer zeigt 1980 bei Dateien, die der Prüfstand geschrieben hat. INFO auf DATEIEN zeigt `nicht bekannt`.

**Warum:** Das Panel hat keine Uhr, die ohne Strom läuft. Nach jedem Einschalten ist die Zeit nicht gestellt.

**Was du tust:** Öffne WI-FI und verbinde das Panel mit deinem Heimnetz. Es holt sich dann die Zeit aus dem Internet. Dateien, die vorher geschrieben wurden, behalten ihr Datum.

**Mehr:** [Zeitzone und Uhr](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#panel-zeitzone-und-uhr)

### Die Tasten auf WI-FI sind grau

Problem 104

**Was du siehst:** Die Karte rechts zeigt `WLAN benötigt: SERVO AUS, MOTOR AUS, Netzteilausgang aus.` und `Es darf kein Aufzeichnungslauf offen sein.`

**Warum:** Das WLAN startet nur in diesem Zustand.

**Was du tust:**

1. Tippe auf SERVO AUS oder MOTOR AUS.
2. Schalte aus, was die Zeile nennt: den Ausgang des Netzteils, PROG 5V oder beide.
3. Zeigt die Karte `WLAN bleibt aus, das Update von IOmcu oder C6-Funk läuft: Warte auf sein Ende.`, warte das Ende des Updates ab.
4. Starte das WLAN erneut.

**Mehr:** [WLAN](https://github.com/subtilitas/rcbench/wiki/Screens-setup-de#wlan)
