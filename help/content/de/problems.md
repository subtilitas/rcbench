---
screen: none
title: Probleme und Lösungen
order: 90
---

# Probleme und Lösungen

Jeder Eintrag beginnt mit dem, was das Panel zeigt oder was du am Prüfstand siehst. Danach folgen die Ursache und die Schritte. Die Abschnitte stehen in der Reihenfolge, in der man beim Aufbau auf sie trifft. Texte in `code` stehen so auf dem Panel. Suche auf der Seite nach dem Text auf dem Bildschirm, um dein Problem zu finden.

Der IOmcu (Input/Output-Mikrocontroller) ist das Modul RP2350-CAN. Der rbmod-Carrier ist die Platine, die dieses Modul trägt ([Der rbmod-Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de)).

Steht dein Problem nicht hier, eröffne ein [Issue](https://github.com/subtilitas/rcbench/issues). Nenne die Platine, die Firmware-Versionen von Panel und IOmcu, die Schritte und den genauen Text auf dem Bildschirm. SETUP > PANEL > Über rcbench zeigt die Versionen.

## Aufbau und Versorgung

### Das Display passt nicht in das Gehäuse

**Was du siehst:** Das Glas stößt an den Rand des Fensters, bevor die Platine plan aufliegt.

**Warum:** Das Gehäuse ist ohne Spiel gezeichnet. Das Glas sitzt etwa 0,5mm außermittig zu den Schraublöchern der Platine.

**Was du tust:** Drücke nicht auf eine Ecke des Glases.

1. Schneide den Schalter an der Displayplatine mit einem Seitenschneider ab.
2. Lege die Seite mit den Flachbandkabeln in die Vertiefung im Rand.
3. Drücke das Display an der Stelle des Schalters vorbei hinein, dann den Rest.

**Mehr:** [Das Display im Gehäuse (englisch)](https://github.com/subtilitas/rcbench/blob/main/hardware/mechanical/README.md#the-bench-enclosures-display)

### Der Lötkolben erreicht die Pins des Moduls auf dem Carrier nicht

**Was du siehst:** Die JST-PH-Stecker stehen neben einer Pinreihe des Moduls RP2350-CAN und sind dem Lötkolben im Weg.

**Warum:** Die Stecker wurden vor dem Modul gelötet.

**Was du tust:**

1. Löte zuerst das Modul RP2350-CAN.
2. Löte danach die JST-PH-Stecker.

### Eine Teileliste nennt einen Elko mit 25V 1500µF, und der Carrier hat keinen Platz dafür

**Was du siehst:** Nach dem Aufbau bleibt ein Filterkondensator übrig.

**Warum:** Einige ältere Teilelisten nennen ihn. Der rbmod-Carrier verwendet ihn nicht. Ein Kondensator dieser Größe am Versorgungseingang verhindert, dass USB-C PD (Power Delivery) 15V aushandelt.

**Was du tust:** Lass ihn weg. Entferne ihn, falls er am Eingang sitzt.

### Die großen Löcher der INA3221-Platine und des USB-C-Triggers brauchen einen Draht

**Was du siehst:** Zwei Gruppen von Löchern auf dem rbmod-Carrier sind zu groß für eine Stiftleiste.

**Warum:** Durch sie fließen der Versorgungsstrom des Prüfstands und der Strom der Servos.

**Was du tust:** Nimm Litze mit 1mm² bis 1,5mm².

### Das Gehäuse hat neben dem USB-C-Eingang eine XT60-Buchse

**Was du siehst:** zwei Stecker für Strom an der unteren Wand des Gehäuses.

**Warum:** Nur USB-C ist ein Eingang. Die XT60-Buchse führt den Ausgang des PD mini, des einstellbaren Netzteils des Prüfstands.

**Was du tust:**

1. Versorge den Prüfstand über USB-C.
2. Versorge über die XT60-Buchse einen ESC (Electronic Speed Controller, Motorregler), während du seine Einstellungen programmierst, oder benutze sie als kleines Labornetzteil.
3. Schließe an die XT60-Buchse keinen Akku und kein Netzteil an.

### Zwei GND-Leitungen führen vom Panel zum IOmcu

**Was du siehst:** Das CAN-Kabel und das Heartbeat-Kabel enthalten je eine GND-Leitung.

**Warum:** Jedes Kabel führt seine eigene Rückleitung neben den Signalen. Beide Leitungen sind dasselbe Netz.

**Was du tust:** Schließe beide an. Für die Funktion genügt eine.

### Ein Messgerät zeigt eine Verbindung zwischen Pins des Carriers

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

**Was du siehst:** Kanal 1 und 2 zeigen eine direkte Verbindung, Kanal 3 nicht.

**Warum:** Das ist so vorgesehen. Kanal 1 und 2 messen die Servoschienen, die der PD mini speist. Kanal 3 misst die 5V der Programmierports, die ein eigener Wandler liefert, M7.

**Was du tust:** Miss VIN3+ gegen den Ausgang von M7. Das ist eine direkte Verbindung. Die Messleitungen selbst haben 0,1Ω bis 0,2Ω.

**Mehr:** [Der Strommonitor](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-strommonitor)

### `EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN`

**Was du siehst:** diese Zeile im Alarmband, oder ein Servo an J1, das nicht auf VERBINDEN antwortet.

**Warum:** Der rbmod-Carrier bekommt 5V statt 15V. Der Wandler der Programmierports hat dann zu wenig Eingangsspannung für seine 5V.

**Was du tust:**

1. Trenne den Prüfstand von der Versorgung.
2. Stelle den DIP-Schalter des USB-C-Triggers auf 15V.
3. Nimm ein USB-C-PD-Ladegerät mit mindestens 45W, das 15V bei 3A anbietet.

**Grenze:** Die Zeile braucht einen PD mini, der in den Einstellungen eingeschaltet ist und antwortet. Ohne ihn warnt am Eingang nichts.

**Mehr:** [Die Eingangsversorgung](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-eingangsversorgung)

### `ANTWORTET NICHT` oder `SIMULIERT: SCHALTE IN PD MINI EIN` auf SUPPLY

**Was du siehst:** Die Kopfzeile von SUPPLY zeigt einen dieser Texte oder `PD MINI OHNE PINS`. RECEIVER zeigt `PD MINI ANTWORTET NICHT` oder `KEIN PD MINI EINGERICHTET`.

**Warum:** Der PD mini steht in den Einstellungen auf AUS (die Vorgabe), seine Pins sind nicht gesetzt, seine beiden Signalleitungen sind vertauscht, oder die Baudraten sind verschieden.

**Was du tust:**

1. Öffne SUPPLY > OPTIONEN und scrolle zu PD MINI.
2. Stelle PD mini auf EIN.
3. Stelle PD mini TX auf den IOmcu-Pin, der mit DM des Moduls verbunden ist, und PD mini RX auf den Pin an DP. Auf dem rbmod-Carrier sind beide fest: TX GPIO 7, RX GPIO 6.
4. Stelle PD mini Baud auf AUTO.
5. Tippe auf SPEICHERN.

**Prüfung:** Die Kopfzeile von SUPPLY zeigt `ONLINE` und die Baudrate. Der Ausgang ist nach jedem Start AUS; das ist der Normalzustand.

**Mehr:** [Die Zeilen des PD mini](https://github.com/subtilitas/rcbench/wiki/Screens-de#die-zeilen-des-pd-mini)

### Die Ausgangsspannung des PD mini lässt sich nicht höher stellen

**Was du siehst:** An einem Eingang mit 5V endet der Sollwert bei 4,3V.

**Warum:** Der PD mini setzt die Spannung nur herab. Sein Ausgang bleibt mindestens 0,7V unter dem Eingang.

**Was du tust:** Speise den PD mini aus einer USB-C-PD-Quelle mit höherer Spannung.

**Mehr:** [Netzteil](https://github.com/subtilitas/rcbench/wiki/Screens-de#netzteil)

## Erster Start

### Welche Datei zu meiner Platine gehört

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

**Was du siehst:** `Dieser Browser hat weder Web Serial noch WebUSB.` oder eine der beiden Zeilen, die nur eines davon nennen.

**Warum:** Der Web-Flasher schreibt über diese beiden Schnittstellen. Er läuft in Chrome oder Edge auf einem Desktop-Computer.

**Was du tust:** Öffne die Seite in Chrome oder Edge, oder flashe ohne Browser:

1. IOmcu: Halte BOOTSEL, während du seine USB-Buchse verbindest. Das Modul zeigt das Laufwerk `RP2350`.
2. Kopiere die Installationsdatei für deine Platine auf das Laufwerk.
3. Panel: Schreibe `rcbench-panel-merged.bin` mit `esptool.py`. Der Befehl steht in [Erster Lauf](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#aus-den-release-assets).

### Das Laufwerk `RP2350` verschwindet nach dem Kopieren

**Was du siehst:** Das Laufwerk schließt sich, sobald die Datei kopiert ist. Manche Computer melden ein entferntes Laufwerk.

**Warum:** Das ist das normale Ende des Ladens. Das Modul startet in sein neues Image.

**Was du tust:** Nichts weiter. Zur Prüfung öffne den USB-Port des IOmcu in einem seriellen Terminal: Er schreibt alle 3s `rcbench-iomcu: running from slot A`.

**Mehr:** [Die Partitionstabelle des IOmcu](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#die-partitionstabelle-des-iomcu)

### Auf dem rbmod-Carrier lassen sich Pins ändern, oder PD mini TX und RX zeigen -1

**Was du siehst:** SETUP hat keine Kachel LAYOUT, und OUTPUTS zeigt eine Platine statt der Felder J2-1 bis J2-4. Das Panel fragt `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?`. Es kann auch `Generisches IOmcu-Image auf dem rbmod-Carrier. Installiere rcbench-iomcu-rbmod auf UPDATES.` zeigen.

**Warum:** Auf dem IOmcu läuft `rcbench-iomcu`, das Image für ein von Hand verdrahtetes Modul. Mit dem Image des Carriers sind die Pins fest.

**Was du tust:** Antworte mit JA, ohne das Gehäuse zu öffnen:

1. Steht die Frage nicht auf dem Bildschirm, öffne SETUP > IOMCU und tippe unter RBMOD-CARRIER auf ERNEUT FRAGEN. Das geht, solange der Prüfstand SAFE ist und nichts läuft.
2. JA öffnet UPDATES. Halte die Taste von Schritt 2 IOMCU 2s. Ist Schritt 1 PANEL offen, führt SCHRITT ÜBERSPRINGEN zu Schritt 2.
3. Nach dem Neustart hat SETUP die Kachel LAYOUT.

**Grenze:** Ohne RBMOD-CARRIER auf SETUP > IOMCU kann das Panel nicht fragen: Es antwortet kein IOmcu, oder er nimmt kein Update über CAN an. Lade `rcbench-iomcu-rbmod-install.uf2` über USB.

**Mehr:** [Das generische Image auf dem Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de#das-generische-image-auf-dem-carrier)

### Nach dem Flashen über USB fehlen die Einstellungen des Panels

**Was du siehst:** Das Panel startet mit seinen Vorgaben, und die Module sind nicht gebunden.

**Warum:** `rcbench-panel-merged.bin` an 0x0 überschreibt auch den Teil des Flash, in dem die Einstellungen liegen.

**Was du tust:**

1. Liegt eine Sicherung auf der Karte, öffne SETUP > SD CARD > Einstellungen laden.
2. Nimm beim nächsten Mal den Web-Flasher. Er behält die Einstellungen, solange „Einstellungen behalten“ unter Erweitert nicht abgewählt ist. Mit `esptool.py` nimm `@flash_args`.
3. Tippe vor dem Flashen auf SETUP > SD CARD > Einstellungen sichern. Ein Update über WLAN behält die Einstellungen.

**Mehr:** [Die Sicherung der Einstellungen](https://github.com/subtilitas/rcbench/wiki/Screens-de#sd-card-die-sicherung-der-einstellungen)

### Der IOmcu wird bei einem Start gefunden und beim nächsten nicht

**Was du siehst:** `KEIN IOMCU` bei manchen Starts, mit derselben Verdrahtung.

**Warum:** Die Versorgung kann zu schwach sein. Am USB-Port eines Computers oder an einem dünnen Kabel bricht die Spannung ein, während das Panel startet.

**Was du tust:**

1. Nimm bei einem von Hand verdrahteten Prüfstand für das Panel ein Ladegerät mit mindestens 3A bei 5V und ein kurzes Kabel.
2. Stelle beim rbmod-Carrier den USB-C-Trigger auf 15V und nimm ein USB-C-PD-Ladegerät mit mindestens 45W, das 15V bei 3A anbietet.
3. Startet der Prüfstand weiter unterschiedlich, gehe nach [`KEIN IOMCU` vor dem Menü](#kein-iomcu-vor-dem-menü) vor.

### `INA3221 antwortet nicht unter 0x40, eines unter 0x41. Stelle diese Adresse auf SENSORS ein.`

**Was du siehst:** diese Zeile im Alarmband, manchmal nur bei einzelnen Starts.

**Warum:** Die vier Lötbrücken A0 des Moduls von DAOKAI sind im Lieferzustand offen. Seine Adresse wechselt dann zwischen 0x40 und 0x41.

**Was du tust:** Schließe auf dem Modul die Brücke A0 nach GND. Die Adresse ist dann 0x40.

**Mehr:** [Strommonitore](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#8-strommonitore-ina228-ina3221)

### Eine Kachel im Menü zeigt `SIMULIERT`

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

**Was du siehst:** `Kein Testframe kam zurück.`, `Testframes kamen mit veränderten Daten zurück.`, `Einige Testframes gingen verloren.` oder `Testframes gingen verloren: Teste noch einmal.`

**Warum:** Das Panel sendet bei jedem Start Testframes über den CAN-Bus. Sie kamen nicht oder verändert zurück.

**Was du tust:**

1. Arbeite die Liste auf dem Bildschirm von oben ab.
2. Starte das Panel neu. Der Test läuft erneut.
3. Willst du inzwischen das Menü sehen, halte 2s HALTEN ZUM BESTÄTIGEN. Der Prüfstand läuft in Simulation und steuert keinen Ausgang an.

**Mehr:** [Der Bus-Fehler-Bildschirm](https://github.com/subtilitas/rcbench/wiki/Bringup-de#der-bus-fehler-bildschirm)

### `ARM abgelehnt: IOmcu ohne Heartbeat.`

**Was du siehst:** Die Zeile endet mit `Prüfe Leitung IO28-GPIO 3 oder STOP-Taster (FEHLER 10).` Mit der Einstellung für einen STOP-Taster lautet sie `ARM abgelehnt: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung, IO28 zu GPIO 3.`

**Warum:** Der IOmcu sieht keine Flanken auf der Heartbeat-Leitung. Die Leitung ist offen, oder ein STOP-Taster darin ist gedrückt.

**Was du tust:**

1. Löse den STOP-Taster.
2. Prüfe die Leitung von IO28 am Stecker P3 des Panels zu GPIO 3 des IOmcu. Auf dem rbmod-Carrier liegt GPIO 3 an J3.
3. Halte ARM erneut.

**Mehr:** [Der Heartbeat-Draht](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#3-der-heartbeat-draht)

### `Das Netzteil bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.`

**Was du siehst:** Das Band zeigt `FEHLER 01`, und das Netzteil schaltet nicht ein. Bei den 5V der Programmierports beginnt die Zeile mit `PROG 5V bleibt aus: Der IOmcu ist noch gestoppt.`

**Warum:** Die Verbindung war 200ms still, zum Beispiel bei einem Neustart des Panels. Der IOmcu hält seinen Failsafe, bis er gelöscht wird. Das 2s-Halten von EIN löscht ihn, aber nur bei SAFE, mit FEHLER 01 als einzigem Fehler und ohne gehaltenen Programmierport.

**Was du tust:**

1. Drücke STOP. Der Prüfstand bleibt SAFE, und kein Ausgang schaltet ein.
2. Halte STOP 2s. Das Lösen löscht den Failsafe.
3. Halte EIN erneut 2s. Ein Neustart ist nicht nötig.

**Mehr:** [Verhalten bei Linkausfall](https://github.com/subtilitas/rcbench/wiki/Link-de#verhalten-bei-linkausfall)

### `Das Netzteil bleibt aus: kein Heartbeat (FEHLER 10). Prüfe STOP-Taster und Heartbeat-Leitung.`

**Was du siehst:** Das Band zeigt `FEHLER 10`, und das Netzteil schaltet nicht ein. Bei den 5V der Programmierports lautet die Zeile `PROG 5V bleibt aus: kein Heartbeat am IOmcu. Prüfe STOP-Taster und Heartbeat-Leitung.`

**Warum:** Der IOmcu sieht keine Flanken auf der Heartbeat-Leitung. Die Leitung ist offen, oder ein STOP-Taster darin ist gedrückt. STOP am Panel hebt das nicht auf.

**Was du tust:**

1. Löse den STOP-Taster.
2. Prüfe die Leitung von IO28 am Stecker P3 des Panels zu GPIO 3 des IOmcu.
3. Halte EIN erneut 2s.

**Mehr:** [Der Heartbeat-Draht](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#3-der-heartbeat-draht)

## Updates

### `IOmcu kann nicht über CAN aktualisiert werden. Installiere die Firmware einmal über USB.`

**Was du siehst:** diese Zeile im Alarmband nach einem Start.

**Warum:** Der Flash des IOmcu hat keine Partitionstabelle. Das ist bei 0.18.0 und älter so, und bei einem Image, das ohne seine Installationsdatei geladen wurde.

**Was du tust:**

1. Lade die Installationsdatei für deine Platine einmal über USB ([Welche Datei zu meiner Platine gehört](#welche-datei-zu-meiner-platine-gehört)).
2. Spätere Updates kommen vom Panel über CAN, auf UPDATES.

**Mehr:** [Der IOmcu über CAN](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#der-iomcu-über-can)

### `GitHub sandte eine Antwort, die das Panel nicht nutzen kann: Versuche es später.` auf einem Panel mit 0.23.18 oder älter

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

**Mehr:** [Updates](https://github.com/subtilitas/rcbench/wiki/Screens-de#updates)

## Servo und Empfänger

### Ein Servo an J2 des rbmod-Carriers bewegt sich nicht

**Was du siehst:** Das Servo an J2 steht still, obwohl SERVO auf ARMED ist.

**Warum:** PORT steht auf einem Programmierport von J1, die Position an J2 ist nicht als SERVO PWM zugeordnet, oder J2 hat keine Versorgung. Ein Image 0.24.0 oder älter nennt J2 in der Liste PORT `OUTPUTS`.

**Was du tust:**

1. Öffne SETUP > OUTPUTS, wähle SERVO PWM und tippe auf das Feld der Position, J2-1 bis J2-4.
2. Öffne SERVO, tippe auf PORT und wähle `J2 SERVOAUSGÄNGE`.
3. J2 bekommt seinen Strom vom PD mini. Richte ihn ein ([`ANTWORTET NICHT`](#antwortet-nicht-oder-simuliert-schalte-in-pd-mini-ein-auf-supply)).
4. Halte ARM 2s.

**Mehr:** [Carrier: Am Panel](https://github.com/subtilitas/rcbench/wiki/Carrier-de#am-panel)

### Der Servotest steuert den falschen Anschluss an

**Was du siehst:** Das Servo steht still, und ein anderes bewegt sich.

**Warum:** Der Servotester steuert entweder die Servoausgänge oder einen Programmierport an, nie beides. Er behält die Wahl über einen Neustart.

**Was du tust:**

1. Lies die Taste PORT auf SERVO. Sie nennt, was angesteuert wird, zum Beispiel `J2-1,2 SERVO PWM` am rbmod-Carrier oder `GPIO 2 SERVO PWM` an einem Modul.
2. Stecke das Servo an diesen Anschluss, oder tippe auf PORT und wähle den richtigen.

**Mehr:** [Der Programmierport](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-programmierport)

### J1-1 liegt nicht an der ersten Position von J1

**Was du siehst:** Das Servo steckt an Position 1 von J1, PORT zeigt `J1-1 PROG-PORT`, und eine andere Position bewegt sich.

**Warum:** Der Carrier ist ein V1, und das Panel führt ihn als V2 ([V1 oder V2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#v1-oder-v2)), oder die Nummern sind die eines älteren Release. Sie haben sich mit `v0.24.1-rc1` geändert; bei einem V2:

| Position an J1 | GPIO | Ab `v0.24.1-rc1` | 0.24.0 und älter |
|---|---|---|---|
| 1 | 0 | J1-1 | PROG-PORT 4 |
| 2 | 13 | J1-2 | PROG-PORT 1 |
| 3 | 14 | J1-3 | PROG-PORT 2 |
| 4 | 15 | J1-4 | PROG-PORT 3 |

**Was du tust:** Öffne SETUP > LAYOUT. Die Seite zeichnet J1 und J2 mit den Namen der laufenden Firmware. Von vorne gesehen liegt Position 1 rechts.

**Mehr:** [Die Stecker J1 und J2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-stecker-j1-und-j2)

### Wie herum ein Servostecker an J1 und J2 gehört

**Was du siehst:** drei Pins übereinander, ohne Führung für den Stecker.

**Warum:** Die Anschlüsse sind offene Stiftleisten.

**Was du tust:** Stecke das Servo beim rbmod V2 mit der Signalleitung nach oben. Signal liegt oben, + in der Mitte, GND unten. Beim V1 steckst du es mit der Signalleitung nach unten: GND liegt oben, Signal unten.

**Mehr:** [Die Stecker J1 und J2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#die-stecker-j1-und-j2)

### Ein Servo an J1 hat Spannung und bewegt sich nicht

**Was du siehst:** PROG 5V zeigt EIN, der gewählte PROG-PORT ist die Position des Servos, und das Servo bekommt keinen Puls.

**Warum:** Der Carrier ist ein V1, und das Panel führt ihn als V2. Die zwei verbinden die Positionen von J1 in anderer Reihenfolge mit den GPIOs.

**Was du tust:** Öffne bei SAFE und mit allen Versorgungen aus SETUP > LAYOUT und tippe bei CARRIER auf V1. Wähle danach den PROG-PORT der Position des Servos erneut.

**Mehr:** [V1 oder V2](https://github.com/subtilitas/rcbench/wiki/Carrier-de#v1-oder-v2)

### Ein Servo an J1 hat keine Spannung

**Was du siehst:** 0V zwischen + und GND an J1.

**Warum:** Die 5V der Programmierports sind aus, bis eine Seite sie einschaltet. Beim Verlassen dieser Seite gehen sie wieder aus.

**Was du tust:** Halte die Taste 2s, die zu deiner Aufgabe gehört:

| Aufgabe | Taste |
|---|---|
| das Servo auf LIVE, SWEEP oder RUDER bewegen | ARM |
| ein Servo auf KST oder HITEC auslesen oder programmieren | VERBINDEN, bei SAFE |
| jeder andere Zweck | PROG 5V EIN auf SUPPLY |

**Mehr:** [Der Programmierport](https://github.com/subtilitas/rcbench/wiki/Carrier-de#der-programmierport)

### `INA3221 0x40 CH2 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.`

**Was du siehst:** diese Zeile, während sich ein Servo bewegt. Die Zahl nach CH ist der Kanal.

**Warum:** Der Shunt des Moduls mit 0,1Ω misst bis 1,638A. Ein größeres Servo zieht zu Beginn einer Bewegung für einige ms mehr. Der Wert ist eine Untergrenze. Der Prüfstand bleibt eingeschaltet.

**Was du tust:** Um höhere Ströme der Servoschienen zu messen:

1. Schalte die Versorgung aus und löte je einen zweiten Shunt mit 0,1Ω auf den von CH1 und den von CH2.
2. Stelle auf SETUP > SENSORS 0x40 CH1 Shunt und 0x40 CH2 Shunt auf 50.0mΩ. Der Messbereich reicht dann bis 3,28A.
3. Um nur die Zeile auszublenden, stelle Messbereichswarnung auf SETUP > SENSORS > SENSORBUS auf AUS.

**Mehr:** [Vollausschlag der Schienenkanäle](https://github.com/subtilitas/rcbench/wiki/Carrier-de#vollausschlag-der-schienenkanäle)

### RECEIVER zeigt `KEIN SIGNAL`

**Was du siehst:** Die Spuren bleiben mit angeschlossenem Empfänger leer.

**Warum:** Es kommen keine Frames an. Der Empfänger hat keinen Strom, steckt an einem anderen Port oder sendet einen Bus, auf den die Seite nicht hört. Releases bis `v0.24.1-rc6` haben keinen Empfängereingang: Sie zeigen bei jedem Empfänger `KEIN SIGNAL`.

**Was du tust:**

1. Schließe den Empfänger an eine Position von J1 an.
2. Wähle auf RECEIVER diesen Port und den Bus `AUTO`.
3. Halte PROG 5V EIN 2s.
4. Schalte den Sender ein. Manche Empfänger senden ohne ihn nichts.
5. Lies die Zeile unter `KEIN SIGNAL`. Sie nennt den Grund.

**Mehr:** [Einen Empfänger anschließen](https://github.com/subtilitas/rcbench/wiki/Receivers-de#einen-empfänger-anschließen)

## Motor und ESC

### Der ESC piept, während der Prüfstand auf SAFE steht

**Was du siehst:** Der ESC wiederholt seine Töne bis ARM.

**Warum:** Der Prüfstand sendet vor ARM kein Signal, und der ESC meldet das fehlende Signal. Das ist kein Fehler.

**Was du tust:**

1. Halte ARM 2s. Der Prüfstand sendet dann das Signal.
2. Soll der ESC leiser werden, ändere auf MOTOR & ESC > PROGRAMMIEREN bei AM32 die Pieptonlautstärke, bei BLHeli\_S und Bluejay die Pieptonstärke und die Beacon-Stärke.

**Mehr:** [Ein gestoppter Pin wird low getrieben](https://github.com/subtilitas/rcbench/wiki/DShot-de#ein-gestoppter-pin-wird-low-getrieben)

### Der ESC piept nach ARM, und der Motor läuft nicht an

**Was du siehst:** Der Prüfstand steht mit MOTOR PWM auf ARMED, und der ESC nimmt das Gas 0 nicht an.

**Warum:** Der ESC ist auf einen Sender kalibriert, dessen kürzester Puls unter den 1000us des Prüfstands liegt.

**Was du tust:**

1. Öffne MOTOR & ESC > OPTIONEN.
2. Stelle Leerlaufpuls auf den kürzesten Puls des Senders oder darunter.
3. Stelle Vollgaspuls auf den längsten Puls oder darüber. Beispiel: Ein Sender mit 985us bis 2012us braucht 980us und 2020us.
4. Tippe auf SPEICHERN und halte ARM erneut.

**Mehr:** [Hilfe: Motoreinstellungen](https://subtilitas.github.io/rcbench/help/de/motor-settings.html)

### Der ESC läuft und zeigt keine Telemetrie

**Was du siehst:** keine Drehzahl auf MOTOR & ESC, während der Motor dreht.

**Warum:** Der Pin ist DSHOT300 oder DSHOT600 zugeordnet. Diese Protokolle haben keinen Rückweg.

**Was du tust:**

1. Schalte den Prüfstand auf SAFE und öffne SETUP > OUTPUTS.
2. Ordne den Pin DSHOT300 BIDIR oder DSHOT600 BIDIR zu.
3. Die Drehzahl kommt von jedem ESC, der antwortet. Spannung, Strom und Temperatur kommen nur von Firmware mit Extended Telemetry.

**Mehr:** [Bidirektionales DShot](https://github.com/subtilitas/rcbench/wiki/DShot-de#bidirektionales-dshot)

### Die Drehzahl ist um einen festen Faktor falsch

**Was du siehst:** Die Drehzahl weicht bei jeder Geschwindigkeit um denselben Faktor von einem Drehzahlmesser ab.

**Warum:** Motorpole passt nicht zum Motor. Die Vorgabe ist 14.

**Was du tust:** Zähle die Magnete der Glocke und stelle Motorpole auf MOTOR & ESC > OPTIONEN ein.

**Mehr:** [Polzahl](https://github.com/subtilitas/rcbench/wiki/DShot-de#polzahl)

### Ein ESC mit BLHeli\_32 lässt sich nicht programmieren

**Was du siehst:** PROGRAMMIEREN hat keinen Eintrag für BLHeli\_32.

**Warum:** Was zum Lesen seiner Einstellungen nötig ist, ist nicht veröffentlicht.

**Was du tust:** Nimm für die Einstellungen das Werkzeug des Herstellers. Erkennung, DShot-Kommandos und Telemetrie laufen am Prüfstand.

**Mehr:** [ESCs mit BLHeli\_32-Firmware](https://github.com/subtilitas/rcbench/wiki/BLHeli32-de)

## Module und Bluetooth

### Welches Modul ich brauche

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

### `Kein ARM: Leistungsmodul sendet nicht. Verbinde es oder stelle INA228-Quelle auf WIRED.`

**Was du siehst:** Diese Zeile im Warnband, wenn du ARM auf MOTOR & ESC oder ESC STICK hältst.

**Warum:** INA228-Quelle steht auf NODE, und in den letzten 100ms kam kein Messwert des Leistungsmoduls.

**Was du tust:**

1. Schalte das Modul ein und warte, bis SETUP > WIRELESS seine Verbindung zeigt.
2. Ist kein Modul gebunden, tippe auf Modul suchen, dann auf das Modul, dann auf BINDEN.
3. Um ohne das Modul zu arbeiten, stelle INA228-Quelle auf WIRED.

**Mehr:** [Das Leistungsmodul auf WIRELESS](https://github.com/subtilitas/rcbench/wiki/Screens-de#wireless-das-leistungsmodul)

### `SERVO MODUL: SCHIENE EVTL. NOCH EIN. MODUL STROMLOS MACHEN.`

**Was du siehst:** Die Zeile endet mit `PRÜFSTAND-AUSGÄNGE AUS`. Statt der Schiene kann sie Ports nennen, zum Beispiel `S3` oder `S1-S3`. Jedes ARM wird abgelehnt mit `KEIN ARM: SERVO MODUL HAT EIN AUS NICHT ANGENOMMEN.`

**Warum:** Das Panel hat ein AUS gesendet, und das Servo Modul hat es 1000ms lang nicht angenommen. Das Panel hat alle Ausgänge des Prüfstands ausgeschaltet und wiederholt das AUS.

**Was du tust:**

1. Bleib von den Servos am Modul weg. Trenne die Versorgung des Moduls.
2. Danach kann das Band `SERVO MODUL BEI AUSGANG EIN VERLOREN: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN ARM` zeigen. Das ist die verlorene Verbindung.
3. Löse den STOP: Halte ihn 2s.
4. Schließe die Versorgung des Moduls wieder an und warte, bis SETUP > WIRELESS seine Verbindung zeigt.

**Mehr:** [Ein AUS, das das Modul nicht annimmt](https://github.com/subtilitas/rcbench/wiki/Nodes-servo-de#ein-aus-das-das-modul-nicht-annimmt)

### `KEINE FIRMWARE` beim Leistungsmodul auf UPDATES

**Was du siehst:** Ein Tippen zeigt `Dieses Release hat keine Firmware für dieses Gerät: Suche nach einem neueren.`

**Warum:** Das Modul ist ein Waveshare ESP32-C6-Touch-LCD-1.47. Dieses Board ist eingestellt, und die Releases enthalten kein Image dafür.

**Was du tust:** Benutze das Modul mit der Firmware weiter, die es hat. Nimm für ein neues Modul das runde Modul.

**Mehr:** [Das eingestellte C6-1.47-Modul](https://github.com/subtilitas/rcbench/wiki/Nodes-de#das-eingestellte-c6-147-modul)

### Eine kleine Zelle am 1.69-Modul wird an USB heiß

**Was du siehst:** Die Zelle wird warm oder dick, während USB-C angeschlossen ist.

**Warum:** Der Laderegler des Waveshare ESP32-S3-Touch-LCD-1.69 kann mehr Strom geben, als die Zelle verträgt. Drei Boards laden mit geschätzt höchstens 350mA, der Schaltplan stellt 2A ein. Keine Firmware ändert ihn.

**Was du tust:**

1. Ziehe USB-C ab, dann nimm die Zelle vom Board. Benutze diese Zelle nie wieder.
2. Schließe USB-C nur ohne Zelle an, oder mit einer Zelle ab 2000mAh, die für 2A zugelassen ist.
3. Lade eine kleinere Zelle an einem eigenen Ladegerät, bis der Ladestrom des Boards gemessen ist und der Hersteller der Zelle ihn erlaubt.

**Mehr:** [Der Laderegler des 1.69-Moduls](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169-de#der-laderegler)

### Das 1.69-Modul geht aus, sobald die Taste PWR losgelassen ist

**Was du siehst:** An der Zelle leuchtet der Bildschirm, solange PWR gehalten ist, und wird beim Loslassen dunkel.

**Warum:** Boards vor V2 führen die Selbsthaltung an einen anderen Pin (IO35 statt IO41). Das Image hält dort die Versorgung nicht.

**Was du tust:** Lies die Version auf dem Board ab. Nimm ein Board ab V2.0.

**Mehr:** [Das 1.69-Modul](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169-de#pins)

## SD-Karte, Dateien und WLAN

### `Karte ohne FAT32 oder exFAT. Formatiere sie am Computer.`

**Was du siehst:** diese Zeile auf LOGS, oder `nicht FAT32/exFAT` beim Start.

**Warum:** Die Karte ist mit NTFS oder einem anderen Dateisystem formatiert, oder sie hat eine GPT-Partitionstabelle.

**Was du tust:**

1. Kopiere die Dateien, die du brauchst, von der Karte. Das Formatieren löscht sie.
2. Formatiere die Karte am Computer mit FAT32 oder exFAT und einer MBR-Partitionstabelle. Das Panel formatiert keine Karte.
3. Stecke die Karte ein und tippe auf AKTUALISIEREN.

**Mehr:** [Das Format der SD-Karte](https://github.com/subtilitas/rcbench/wiki/Screens-de#das-format-der-sd-karte)

### Die Browserseite zeigt die neuesten Aufzeichnungen nicht

**Was du siehst:** Die rechte Spalte zeigt `USER/LOGS` ohne den Lauf, den du suchst.

**Warum:** `USER/LOGS` enthält die Berichte des automatischen Tests, von LIMIT RUN und von RUDER AUTO. Die Aufzeichnungen der Läufe in ARMED und des Netzteils liegen in `BENCH/LOGS`.

**Was du tust:**

1. Öffne in der linken Spalte `BENCH`, dann `LOGS`. Das erste Tippen wählt einen Ordner, das zweite öffnet ihn.
2. Sollen alle Aufzeichnungen in einem Ordner liegen, stelle Ordner Auto-Aufzeichnungen auf SETUP > SD CARD auf `USER/LOGS`.

**Mehr:** [Welche Logs geschrieben werden, und wohin](https://github.com/subtilitas/rcbench/wiki/Screens-de#sd-card-welche-logs-geschrieben-werden-und-wohin)

### Dateien tragen das Jahr 1980

**Was du siehst:** Ein Computer zeigt 1980 bei Dateien, die der Prüfstand geschrieben hat. INFO auf DATEIEN zeigt `nicht bekannt`.

**Warum:** Das Panel hat keine Uhr, die ohne Strom läuft. Nach jedem Einschalten ist die Zeit nicht gestellt.

**Was du tust:** Öffne WI-FI und verbinde das Panel mit deinem Heimnetz. Es holt sich dann die Zeit aus dem Internet. Dateien, die vorher geschrieben wurden, behalten ihr Datum.

**Mehr:** [Zeitzone und Uhr](https://github.com/subtilitas/rcbench/wiki/Screens-de#panel-zeitzone-und-uhr)

### Die Tasten auf WI-FI sind grau

**Was du siehst:** Die Karte rechts zeigt `WLAN benötigt SAFE und einen ausgeschalteten Netzteilausgang.` und `Es darf kein Aufzeichnungslauf offen sein.`

**Warum:** Das WLAN startet nur in diesem Zustand.

**Was du tust:**

1. Tippe auf DISARM.
2. Schalte den Ausgang des Netzteils aus.
3. Zeigt die Karte `WLAN bleibt aus, das Update von IOmcu oder C6-Funk läuft: Warte auf sein Ende.`, warte das Ende des Updates ab.
4. Starte das WLAN erneut.

**Mehr:** [WLAN](https://github.com/subtilitas/rcbench/wiki/Screens-de#wlan)
