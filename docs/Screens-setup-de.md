# Bildschirme: SETUP

<sub>[English](Screens-setup.md) · **Deutsch**</sub>

![SETUP auf der RCbench mit Carrier: 9 Kacheln, unten rechts die Taste zum Speichern](img/de/setup-rbmod.png)

In SETUP legst du einmal fest, was an der RCbench steckt und wie sie sich verhalten
soll. Das meiste kann bleiben, wie es ist. Du brauchst dafür kein weiteres Gerät.

**Zum ersten Mal hier?** [Die RCbench einstellen](FirstSetup-de.md) zeigt mit Bildern, welche
Kachel wofür ist.

## Was du am Anfang einstellst

1. **Die Sprache.** Tippe im Menü auf SETUP, dann auf PANEL. Die vierte Zeile heißt
   Language. Stelle sie mit `>` auf DEUTSCH.
2. **Speichern.** Tippe unten rechts auf SPEICHERN. Ohne SPEICHERN ist eine Änderung
   nach dem Ausschalten weg.
3. **Den Platz deines Servos oder Motorreglers** am Servo-Port (J2): Tippe oben
   links auf SETUP, dann auf OUTPUTS, und melde ihn dort an
   ([Outputs](#outputs)). Am Programmierport (J1) meldest du nichts an.

[Servo anschließen und testen](FirstServo-de.md) zeigt jeden Schritt mit Bildern, auch das
Netzteil für den Servo-Port, das du einmal freigibst.

## Kachel für Kachel

| Kachel | Was du dort tust | Musst du etwas ändern? |
| --- | --- | --- |
| PANEL | Sprache, Helligkeit, helles oder dunkles Design | die Sprache, sonst nichts |
| [SENSORS](#sensors-die-geteilte-ansicht) | Sensoren einschalten, die mit Kabel an der RCbench hängen, und den Scanner für Etiketten | nein; mit dem Carrier ist die Strommessung der Servos schon eingestellt |
| [OUTPUTS](#outputs) | festlegen, was an J2 steckt: Servo oder Motorregler | ja, für jeden Platz an J2, den du nutzt |
| [SD CARD](#sd-card-welche-logs-geschrieben-werden-und-wohin) | wählen, was auf die SD-Speicherkarte aufgezeichnet wird, und die Einstellungen sichern | nein; Aufzeichnungen sind eingeschaltet |
| [WI-FI](#wlan) | dein WLAN eintragen, Dateien im Browser holen | nur für Updates und zum Kopieren ohne Kartenleser |
| [WIRELESS](#wireless-search) | Zusatzgeräte per Bluetooth verbinden | nur wenn du eines hast: [Die Module](Nodes-de.md) |
| [UPDATES](#updates) | neue Software aus dem Internet aufspielen | nein; ab und zu nachsehen |
| [IOMCU](#iomcu) | Spezialwerkzeug: Signale auf Leitungen aufzeichnen | nein |
| [LAYOUT](#layout) | ansehen, wo J1 und J2 sitzen und wie herum der Stecker gehört | nur beim älteren Carrier V1: Wähle dort V1 |

LAYOUT gibt es nur mit dem Carrier. Hast du dich verstellt, setzt die Taste
ZURÜCKSETZEN unten in der Mitte die offene Liste auf die Werte ab Werk.

## Extras

- **Neue Software:** Trage zuerst unter WI-FI mit HEIMNETZ WÄHLEN dein WLAN ein. Tippe
  dann unter UPDATES auf NACH UPDATES SUCHEN und folge der Karte rechts.
- **Einstellungen sichern:** Tippe unter SD CARD auf Einstellungen sichern. Dann hast
  du eine Kopie auf der Karte.
- **Akku und Motor:** Diese Werte stehen nicht hier, sondern unter
  [MOTOR & ESC, Optionen](Screens-bench-de.md#motor--esc-optionen).

## Genauer

Das Band, die Halte-Tasten und die anderen gemeinsamen Teile
stehen in [Bildschirme](Screens-de.md), die Seiten, die ansteuern, messen und
aufzeichnen, in [Bildschirme: Arbeiten am Prüfstand](Screens-bench-de.md).

- [Setup](#setup)
- [WLAN](#wlan)
- [IOMCU](#iomcu)
- [IOmcu-Update](#iomcu-update)
- [Updates](#updates)
- [Outputs](#outputs)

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
  ([MOTOR & ESC, Optionen](Screens-bench-de.md#motor--esc-optionen)).
- Vier eigene Bildschirme: OUTPUTS ([Outputs](#outputs)), WI-FI ([WLAN](#wlan)),
  UPDATES ([Updates](#updates)) und IOMCU ([IOMCU](#iomcu)). Das Band jedes
  Bildschirms nennt ihn wie seine Kachel, und das Band dieser Seite zeigt
  SETUP. Die Kacheln zeilenweise: PANEL, SENSORS, OUTPUTS; SD CARD, WI-FI,
  WIRELESS; UPDATES, IOMCU.
  Die Bluetooth-IMU hat keine Kachel: Sie ist der erste Eintrag von
  WIRELESS ([Die Bluetooth-IMU](#die-bluetooth-imu)). [Files](Screens-bench-de.md#files) ist ein
  Tab der Kachel [LOGS](Screens-bench-de.md#logs).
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
552 des Panels, 4px über dem Alarmband ([Das Alarmband](Screens-de.md#das-alarmband)).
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
standardmäßig aus; Einzelheiten stehen unter [Logs](Screens-bench-de.md#logs). Tastaturtransparenz legt fest, wie viel des
Texts durch die Tastatur des Texteditors scheint: AUS, 25% oder 50%,
standardmäßig AUS; beschrieben unter [Der Texteditor](Screens-bench-de.md#der-texteditor).
Demo-Modus blendet das Wasserzeichen SIMULATION aus und lässt den SIM-Chip des
Bands stehen ([Das Statusband](Screens-de.md#das-statusband)). Hardware-STOP,
standardmäßig AUS, zeigt den Heartbeat-Fehler als HWSTOP statt FEHLER 10
([HWSTOP](Screens-de.md#hwstop)). 4S-LiPo-Wächter, standardmäßig AUS, ist für
einen 4S-Akku am USB-C-Eingang des Prüfstands: Das Panel zeigt seine Spannung,
warnt bei 12,0V, 3,00V pro Zelle, und schaltet nichts ab
([Carrier](Carrier-de.md#ein-4s-lipo-als-eingang)). Über rcbench öffnet ABOUT
([PANEL: Über rcbench](#panel-über-rcbench)).

![PANEL gescrollt: Hardware-STOP gespeichert EIN, 4S-LiPo-Wächter, Über rcbench, die Überschrift ERWEITERT](img/de/setup-hw-stop.png)

Diese Listen mit mehr als 12 Zeilen, also mehr als zwei Ansichten zu je 6,
enden mit ihren seltenen Zeilen unter einer 34px hohen Überschrift:

| Liste | Zeilen darüber | Überschrift | Zeilen darunter |
| --- | --- | --- | --- |
| PANEL | 11 | ERWEITERT | Kontrast, Ein Finger schiebt, Tastaturtransparenz, Demo-Modus |
| WIRELESS, IMU | 13, dazu Letzter Fehler, solange es einen gibt | ERWEITERT | Frames, C6-Version, IMU-Rate, IMU-Algorithmus, IMU-Filter, IMU-Einschwingzeit, IMU-Genauigkeit |
| WIRELESS, LEISTUNGSMODUL | 11 | ERWEITERT | Spannungsfaktor, Stromrichtung, Messbereich am Modul |
| WIRELESS, WINKELMODUL | 14 | ERWEITERT | Modul-Filter, Modul-Einschwingzeit, Modul-Genauigkeit |

SERVO MODUL auf WIRELESS hat 15 Zeilen und keine Überschrift: Signal ausschalten wirkt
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
  solange SERVO oder MOTOR EIN ist ([PANEL: Bilddrehung](#panel-bilddrehung)).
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

![Bilddrehung auf 180°, während SERVO oder MOTOR EIN ist: die Zeile hat keine Tasten](img/de/setup-rotation.png)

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
  der Konsole. Auf SERVO LIVE beim Schwenken, SERVO EIN, las ein Lauf am
  Prüfplatz TURN 3,8 bis 4,8ms und 30,2fps, gegen 39 bis 45fps bei NORMAL:
  mit der Kopie braucht jeder Frame zwei Panel-Frames
  ([Performance](Performance-de.md#auf-dem-board)). Auf dem Host kopiert
  SERVO LIVE beim Schwenken im Mittel 77.093px je Frame, MOTOR & ESC LIVE
  bei MOTOR EIN 192.911px, ein ruhender Bildschirm 0px (`test_gfx_turn`).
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
- Solange SERVO oder MOTOR EIN ist, bleibt die Einstellung gesperrt. Die Zeile
  hat keine Tasten, ihre Hilfezeile und das Band bei einem Druck zeigen
  `Nur bei SERVO und MOTOR AUS`, und KATEGORIE ZURÜCKSETZEN und VERWERFEN ändern
  sie nicht. Eine Drehung bewegt jedes Bedienelement unter dem Finger weg, STOP
  eingeschlossen. Es gilt dieselbe Regel wie für Leerlaufpuls und Vollgaspuls
  unter MOTOR & ESC, OPTIONEN: Änderungen sind nur bei SERVO und MOTOR AUS erlaubt.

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
- Die Zeile ist bei SERVO oder MOTOR EIN nicht gesperrt: Sie bewegt kein
  Bedienelement.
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
- Endet eine Verbindung während einer offenen Anfrage, bleibt das Funkmodul bis
  zur Antwort oder höchstens 30000ms eingeschaltet. Das gilt beim regulären Ende
  der Release-Prüfung, bei AUS auf WI-FI, beim Verlassen von WI-FI und nach
  10min Leerlauf. Die Konsole sagt
  `wifi: radio held for the NTP answer, 30000ms at most from the request`. Das
  Einschalten von SERVO oder MOTOR, auch ein angefordertes, das der Versorgung,
  der Beginn eines Aufzeichnungslaufs, STOP, eine Installation, START eines
  IOmcu-Updates, ein Ausfall des Funkmoduls, ein verlorenes Netz, 16 falsche
  Zugangscodes und eine neue WI-FI- oder GitHub-Sitzung schalten das Funkmodul
  sofort aus. Die Anfrage endet dann ohne Antwort, und die Uhr bleibt bis zur
  nächsten Verbindung unverändert. Wie lange eine Antwort in einem echten Netz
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
- Die Uhr im Band (`04:17`) ist die Zeit des Laufs seit dem Einschalten, nicht die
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
- Gedimmt wird nur, solange der Prüfstand ruht, nach denselben Bedingungen wie
  beim Popup des Screenshots ([Das Popup](Screens-de.md#das-popup)): SERVO und
  MOTOR AUS ohne wartendes Einschalten, Netzteil und PROG 5V aus, nichts am
  Servo Modul an, kein Port gehalten, keine Programmiersitzung, kein
  Kartenauftrag, kein Sweep, kein Test, kein LIMIT RUN, kein ESC-STICK-Lauf,
  kein Update, kein FAULT-Bit und keine offene Aufzeichnung. Ein Frame, der eine
  davon findet, setzt sofort 100% und startet die Minuten neu. SERVO EIN, MOTOR
  EIN oder ein eingeschalteter Ausgang stehen nie hinter einem gedimmten Bild.
- Auch AKKU LEER und KEIN 4S, die roten Chips des 4S-LiPo-Wächters, halten
  das Bild hell.
- FAULT 01, LINK_SILENT, allein zählt nicht. Der IOmcu meldet es nach
  einem Neustart des Panels, und es steht bis zum nächsten Einschalten, bis zum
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
  NETZTEIL AUS, SERVO AUS, MOTOR AUS oder ABBRECHEN wirkt beim ersten Druck.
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
- Der Knopf schaltet nichts ein. Dafür bleibt das Halten von SERVO EIN oder
  MOTOR EIN nötig.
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
  Kommando auf den Frame, etwa ein gerade abgeschlossenes Einschalten, ein
  Ausschalten, das Zurücksetzen der Spitzen oder eine Freigabe, wird die
  Knopfbewegung dieses Frames verworfen und nicht nachgeholt.
- Auf SERVO hat eine Drehung bei SERVO AUS keine Wirkung und wird nicht
  nachgeholt. Das Einschalten setzt das Horn auf die Ruhelage; die nächste
  Drehung beginnt dort. Ein vorgemerkter, noch nicht gesendeter Drehbefehl wird
  beim Ausschalten oder bei STOP zurückgenommen. Auch auf MOTOR & ESC bleiben
  Drehungen bei MOTOR AUS ohne Wirkung. Das Ausschalten setzt den Schieberegler
  auf 0%; die nächste Drehung nach dem Einschalten beginnt dort.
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

Ein verbundenes M5Stack Dial navigiert das Menü, SETUP, die Kacheln von SERVO
und seine Liste OPTIONEN, die Platinenansicht von OUTPUTS, MODELL, SUCHE von
WIRELESS, die Auswahllisten und die Warnung beim Verlassen, solange SERVO und
MOTOR AUS sind ([Navigation und SET](Dial-de.md#navigation-und-set)). Ein
2px-Rahmen in der Akzentfarbe markiert den Eintrag im Fokus; eine Rastung bewegt
ihn einen Eintrag weiter und läuft an beiden Enden um. PRESS tippt den Eintrag,
HOLD tut, was das Home-Tag tut. Eine Zahl, die das Ziffernfeld nimmt, wird auf
ihrem Ziffernfeld durch Drehen eingestellt: PRESS ist OK, HOLD ist ABBRECHEN.
Kein Rahmen erscheint, solange das Dial AUS oder nicht verbunden ist, bei SERVO
oder MOTOR EIN, bei offener Hilfe, offenem Screenshot-Popup oder offener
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
Einträge von 220 x 48px im Abstand von 48px. SENSORS hat 10, von oben
nach unten SENSORBUS, INA228, INA3221 0x40 bis 0x43, AS5600, PHASENABGRIFF,
SCANNER und BUS-SENSOR. Ziehen auf der Liste verschiebt sie, und ein Balken
rechts daneben zeigt die Lage. Ein Eintrag nimmt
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
| INA228 | ein Zustand der Tabelle unten, oder `ADRESSE WIE INA3221` | 7 |
| INA3221 0x40 bis 0x43 | ein Zustand der Tabelle unter [SENSORS: die INA3221-Bausteine](#sensors-die-ina3221-bausteine) | 10 |
| AS5600 | `EIN`, `VOM IOMCU ABGELEHNT` | 2 |
| PHASENABGRIFF | `EIN`, `VOM IOMCU ABGELEHNT` | 7 |
| SCANNER | ein Zustand der Tabelle unter [SENSORS: der QR-Scanner](#sensors-der-qr-scanner) | 12; 2 im ausgeschalteten Zustand |
| BUS-SENSOR | der Messwert, oder ein Zustand der Tabelle unter [SENSORS: der Bus-Sensor](#sensors-der-bus-sensor) | 10; 11 auf einem Board, das die 5V seiner Programmierports schaltet |

- Bei einem ausgeschalteten Eintrag mit Einschaltzeile erscheint nur diese
  Zeile; sein Zustand lautet `AUS`. EIN blendet die übrigen Zeilen ein.
- Ein Eintrag wird beim Loslassen gewählt, wenn der Finger auf ihm bleibt
  und höchstens 8px vom Aufsetzpunkt entfernt ist. Eine weitere Bewegung
  wählt nichts. Nach oben oder unten verschiebt sie die linke Liste, wenn diese
  mehr Einträge als Platz hat, und nie die Zeilen. Ein geöffnetes Tastenfeld sperrt die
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
| Platine | MATEK, XT90, EIGENE WERTE | MATEK | die Platine, auf der der INA228 sitzt ([die Platine](#die-platine-des-ina228)) |
| INA228-Adresse | 0x40 bis 0x4F | 0x45 | der MATEK I2C-INA-BM ab Werk; seine Lötbrücken geben 0x44 oder 0x41 |
| INA228-Shunt | 50 bis 20000µΩ, Schritte von 1µΩ | 200 | der des MATEK |
| Spannungsfaktor | 1,000 bis 10,000, Schritte von 0,001 | 1,000 | damit wird die Spannung des INA228 malgenommen; 4,030 für die XT90-Platine |
| Stromrichtung | NORMAL, UMGEKEHRT | NORMAL | UMGEKEHRT dreht das Vorzeichen von Strom, Ladung und Energie |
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

#### Die Platine des INA228

![Die Liste der Platinen, XT90 gewählt](img/de/setup-sensors-ina228-board.png)

Platine schreibt drei Werte auf einmal. Sie ist keine eigene Einstellung: Die
Zeile nennt die Platine, deren drei Werte gerade stehen, und bei drei anderen
EIGENE WERTE. Für eigene Werte änderst du die drei Zeilen; ein Tipp auf EIGENE
WERTE ändert nichts und sagt das.

| Platine | INA228-Shunt | Spannungsfaktor | Stromrichtung |
| --- | --- | --- | --- |
| MATEK, das I2C-INA-BM | 200µΩ | 1,000 | NORMAL |
| XT90, die Platine BIFRC V1.1 | 500µΩ | 4,030 | UMGEKEHRT |

INA228-Adresse und INA228-Höchststrom bleiben, wie sie sind. 500µΩ nehmen bis
300,0A (150mV).

- Spannungsfaktor: Eine Platine kann die Akkuspannung teilen, bevor der INA228
  sie liest. Der IOmcu nimmt Spannung, Leistung und Energie mit dem Faktor mal.
  Der Faktor deiner Platine ist die Akkuspannung am Multimeter geteilt durch
  die Spannung, die das Panel bei 1,000 zeigt. Die XT90-Platine ergab 4,027 mit
  einem 2S-Akku und 4,026 mit einem 3S-Akku. Zwei Widerstände mit 1% geben von
  Platine zu Platine bis etwa 1,5% Unterschied (gerechnet).
- Die höchste Akkuspannung der XT90-Platine ist nicht bekannt. Der Faktor ist
  Rechnung und erlaubt keine Spannung.
- Stromrichtung: Der INA228 liest einen Laststrom positiv, wenn er von IN+ nach
  IN- fließt. Auf der XT90-Platine fließt er andersherum, gemessen an einer
  Platine. UMGEKEHRT macht ihn positiv.
- Faktor und Richtung wirken mit einem IOmcu ab Link-Protokoll 4.63. Mit einem
  älteren sind beide Zeilen markiert, solange sie nicht auf 1,000 und NORMAL
  stehen, und zeigen `Ohne Wirkung: Aktualisiere den IOmcu.`. Der Shunt wirkt
  mit jedem IOmcu.

![XT90 an einem IOmcu älter als 4.63](img/de/setup-sensors-ina228-old.png)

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
SENSE-Page des IOmcu (Protokoll 4.7), nur bei SERVO und MOTOR AUS,
und nur, was von dem abweicht, was die Page hält: der IOmcu lehnt eine
Änderung ab, solange er Ausgänge treibt, und legt jede Änderung im Flash ab.
Bei jedem Verbindungsaufbau liest das Panel die Page zunächst aus.
Bereits übernommene Einstellungen werden daher nicht erneut geschrieben.
Nach einem Verbindungsaufbau schreibt es erst, wenn SETUP die Pins und Kanäle
des antwortenden Boards übernommen hat. Bleibt die Antwort auf ein Schreiben
aus, kann der IOmcu es trotzdem übernommen haben: Das Panel liest die Page
erneut, bevor es vergleicht. Ändern sich die eigenen Werte eines Monitors, während beide eingeschaltet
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
([TABELLE](Screens-bench-de.md#tabelle-und-was-der-esc-meldet)).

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
([Servo](Screens-bench-de.md#servo)); der Servotest liest den PD mini, welches es auch ist.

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
| `Mehr Strom, als der INA228 zeigen kann. Erhöhe INA228-Höchststrom auf SENSORS.` | der INA228 hat im letzten 50ms-Fenster oder seit dem Einschalten das Ende seines Bereichs gelesen; bei Messbereichswarnung AUS nicht gemeldet |
| `Der INA228-Strom fließt rückwärts. Prüfe Stromrichtung auf SENSORS oder WIRELESS.` | der INA228 las 1s lang -0,5A oder weniger, während der Motor lief und das Gas nicht fiel; einmal je Einschalten gesagt ([TABELLE](Screens-bench-de.md#tabelle-und-was-der-esc-meldet)) |
| `INA3221 0x40 CH1 zeigt höchstens 1.64A, der Strom ist höher. Nimm kleineren Shunt.` | ein Kanal des Bausteins, den SERVO_SENSE liest, hat das obere Ende seines Bereichs erreicht; der Strom ist sein Vollausschlag; bei Messbereichswarnung AUS nicht gemeldet |
| `Der IOmcu kann nicht speichern, ein Neustart verwirft alles. Starte ihn neu, dann SPEICHERN.` | STATUS-Fehlerbit 6: der IOmcu speichert in diesem Boot nichts, die Einstellung, die Bindungen und die Verdrahtung des Netzteils sind bei seinem Neustart verloren; einmal je Link-Aufbau gesagt |
| `Der Servostrom kommt vom PD mini. Aktualisiere den IOmcu auf 0.16.0 für den INA3221.` | der INA3221 ist mit CH1 eingeschaltet, und der IOmcu spricht Protokoll 4.7 bis 4.10: er hat keinen Fenster-Ring, und der PD mini ist das Messgerät der Servoschiene. Gesagt beim Link-Aufbau und wenn der INA3221 eingeschaltet wird, während er antwortet |
| `INA3221 hat sich zurückgesetzt. Prüfe seine Versorgung.` | der IOmcu fand den INA3221 mit seiner Einschalt-Konfiguration und hat ihn 1000ms später neu eingestellt; einmal je Reset gesagt. Die Fenster dieser 1000ms halten keine Messungen |

Eine abgelehnte Einstellung wird erst wieder geschrieben, wenn sie sich unter
SETUP ändert. Pins, die das Paar eines I2C-Blocks sind und abgelehnt wurden,
weil ein Ausgang, der PD mini oder die Platine einen davon hält, werden alle 5s
ohne weiteren Alarm erneut angeboten; einen Pin unter OUTPUTS oder SUPPLY
freizugeben macht den Bus daher verfügbar. Ein bloßer Antwortausfall eines
Monitors schaltet SERVO und MOTOR nicht aus. Davon getrennt können die
konfigurierten INA3221-Stromgrenzen den Prüfstand abschalten, wie unten
beschrieben.

Ein Einstellungsalarm verschwindet, sobald seine Ursache behoben ist, auch vor
Ablauf der 30s: `SDA oder SCL der Sensoren nicht festgelegt.` und
`INA228 und INA3221 nutzen beide 0x40.` mit der Änderung, die die Einstellung
richtigstellt, und eine Ablehnung, sobald der IOmcu den Frame wie verlangt hält:
sofort, wenn der Wert auf den zurückgestellt wird, den die Page noch hält, sonst
wenn das Schreiben des neuen Werts übernommen ist, 500ms nach der letzten
Änderung und bei SERVO und MOTOR AUS (`sense_link_event_stands()`). Wurde eine
Meldung vor ihrer Anzeige verdrängt und ist ihre Ursache beim nächsten
Anzeigeversuch behoben, entfällt sie. Meldungen aus Messungen (keine Antwort,
andere Kennung, Bereichsgrenze, blockierter Bus) bleiben 30s lang oder bis zum
Antippen stehen.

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
| ab einer Änderung | das Schreiben bestätigt ist: 500ms nach der letzten Änderung, und bei den Strommonitoren erst bei SERVO und MOTOR AUS |
| auf einem Wert, den der IOmcu abgelehnt hat | der Wert auf einen geändert ist, den er annimmt; bei anderswo belegten Pins, bis der Versuch alle 5s angenommen wird |
| auf INA228 oder AS5600 auf EIN, während die Page das Bauteil aus hat | die Ursache weg ist: ein abgelehnter Frame, Sensor-SDA auf −1, der INA228 auf der Adresse eines bestückten INA3221, ein IOmcu älter als das Bauteil |
| auf Spannungsfaktor und Stromrichtung bei einem IOmcu älter als 4.63 | der IOmcu aktualisiert ist oder die Zeilen auf 1,000 und NORMAL stehen |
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
| 0x40 CH1 misst | KEINE, AUSGANG 1 bis AUSGANG 8, PORT 1 bis 4, NETZTEIL | AUSGANG 1 für 0x40 CH1, KEINE für jeden anderen Kanal | worin der Shunt des Kanals liegt: ein Ausgangskanal, ein Programmierport oder die Versorgungsschiene. Auf dem rbmod-Carrier nennt die Zeile den Steckplatz, `J1-4` oder `J2-1` ([Portnamen](Screens-bench-de.md#portnamen)) |
| 0x40 CH1 Shunt | AUS, 5,0 bis 1000,0mΩ, Schritte von 0,1mΩ | 100,0 | AUS: der Kanal wird nicht gelesen. Der R100 des DAOKAI misst bis 1,64A |
| 0x40 CH1 Grenze | AUS, 10 bis 32767mA, Schritte von 10mA mit den Pfeilen | AUS | ein 50ms-Fenster, dessen höchster Strom sie überschreitet, wird auf dem Band gesagt, und SERVO, MOTOR und der Ausgang des Netzteils gehen aus ([Sicherheit, Fehler](Safety-de.md#fehler)). AUS: keine Grenze |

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
| `NOCH NICHT GESCHRIEBEN` | eine Änderung wartet: 500ms nach der letzten Änderung, und nur bei SERVO und MOTOR AUS |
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
liest das Panel die gesamte Page aus, ebenso nach einem Schreiben, das
abgelehnt wurde oder ohne Antwort blieb.
Solange die Page eine Grenze hält, die nicht AUS ist, liest es alle 200ms
OVER und OVER_COUNT, bei SERVO und MOTOR EIN wie AUS; dieses Lesen löscht OVER im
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
SERVO, MOTOR und jeder Ausgang gehen aus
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

Das Panel schreibt die Zuordnung in die Page SENSE_MAP des IOmcu (Protokoll
4.25), die abweichenden Register in Frames von 2 bis 4: die bestückten
Bausteine, den Kanal, der mit 1kHz gelesen wird, die zwölf Shunts und was jeder
Kanal misst. Wie bei SENSE liest es die Page bei jedem Verbindungsaufbau
zunächst aus. Es schreibt nur abweichende Werte, 500ms nach der letzten Änderung
und nur bei SERVO und MOTOR AUS. Nach einem Verbindungsaufbau und nach einem
Schreiben ohne Antwort wartet und liest es wie bei SENSE. Der IOmcu prüft jeden
Frame einzeln; für das Panel gilt ein Frame als übernommen, sobald der IOmcu ihn
annimmt. Eine abgelehnte Zuordnung wird erst wieder geschrieben, wenn sie sich
ändert. Solange ein Baustein bestückt ist, liest das Panel alle 500ms die IDs
und Zustände der Bausteine. Bleibt die Antwort eines Bausteins aus oder meldet
er eine andere Identität, zeigt das Band dies einmal, wie beim INA228. Für den
unten beschriebenen Baustein, über den SENSE berichtet, entstehen diese
Meldungen aus den SENSE-Lesezugriffen selbst.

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
der letzten Änderung und nur bei SERVO und MOTOR AUS, an einen IOmcu,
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
Änderung bei SERVO und MOTOR EIN wie AUS an. Seine Zeilen folgen den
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
davon ([ESC STICK](Screens-bench-de.md#esc-stick)).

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

### SENSORS: der Bus-Sensor

![BUS-SENSOR mit einem Messwert von 23,28V und 36,00A](img/de/setup-bus-sensor.png)

BUS-SENSOR liest den Strom- und Spannungssensor eines Modells über seine
FrSky-S.Port-Leitung an einem Programmierport. Zum ersten Mal hier:
[Mit einem Sensor aus dem Modell messen](FirstBusSensor-de.md). Die Werte sind
zum Ansehen und für den Log. Keiner davon geht in einen Grenzwert, das
Einschalten oder einen Fehler ein. Sie stehen hier, in
[TABELLE](Screens-bench-de.md#tabelle-und-was-der-esc-meldet) auf MOTOR & ESC
und in der
[Laufdatei](Screens-bench-de.md#spalten-des-bus-sensors-in-einer-laufdatei).

| Zeile | Art | Inhalt |
| --- | --- | --- |
| Bus-Sensor | Einstellung, EIN oder AUS, Vorgabe AUS | AUS: der Port ist wieder frei, gesendet wird nichts |
| Port | Auswahlliste mit 4 Einträgen | der Programmierport. Ein anderer Port löscht den gewählten Sensor |
| Port-5V | 2s halten für ein, drücken für aus | die 5V aller Programmierports, für einen Sensor ohne eigene Versorgung. Nur auf einem Board, das sie schaltet. Das Verlassen von SETUP schaltet sie nicht aus, solange Bus-Sensor auf EIN steht; die Kopfzeile zeigt sie auf jeder Seite. Bus-Sensor auf AUS schaltet sie aus, wenn diese Zeile sie eingeschaltet hat |
| Suchen | Taste | fragt alle 28 IDs einmal ab, 336ms. Ohne gewählten Sensor läuft die Suche von selbst; der einzige gefundene Sensor wird übernommen |
| Sensor | Auswahlliste der gefundenen, höchstens 8 | die Nummer des Sensors, 1 bis 28 |
| Messwert | Text | Spannung und Strom; `--` für einen unbekannten Wert |
| Leistung | Text | ihr Produkt |
| Neuer Wert alle | Text | mittlerer und längster Abstand zweier Messwerte der letzten 5s |
| Tempo | Text | `SCHNELL GENUG`: kein Abstand über 70ms bei 50 oder mehr. `NUR ANZEIGE`: einer war länger. `ZÄHLT`: noch unter 50 |
| Alter | Text | des älteren der beiden Werte. Über 300ms ist der Wert unbekannt |
| Bus | Text | `S.PORT` |

| Zustand | Farbe | Bedeutung |
| --- | --- | --- |
| ein Messwert | grün | mindestens ein Wert ist höchstens 300ms alt |
| `FRAGT AB`, `SUCHT` | gedimmt | der Sensor oder jede ID wird abgefragt |
| `PORT WÄHLEN` | bernstein | kein Port ist gewählt |
| `2 GEFUNDEN: WÄHLE` | bernstein | tippe auf Sensor |
| `KEIN SENSOR GEFUNDEN` | bernstein | keine ID hat geantwortet: prüfe den Stecker, die Versorgung und den am Sensor eingestellten Bus |
| `KEINE ANTWORT` | bernstein | der gewählte Sensor gab 300ms lang keinen Wert |
| `GESTOPPT` | bernstein | ein Stopp wirkt; ist er aufgehoben, wird der Sensor wieder abgefragt |
| `KEIN PLATZ NEBEN AUSG.` | bernstein | die Ausgänge belegen den PIO-Platz des IOmcu (PIO: programmierbare Ein- und Ausgabe); neuer Versuch alle 1s. Kein Ausgang wird weggenommen |
| `PORTS BELEGT` | bernstein | ein Programmiergerät, RECEIVER oder ein Update hält einen Port |
| `IOMCU ZU ALT: UPDATE` | bernstein | Link-Protokoll unter 4.62 |

![BUS-SENSOR, die Zeilen bis ans Ende verschoben](img/de/setup-bus-sensor-more.png)

![BUS-SENSOR, zwei Sensoren gefunden und keiner gewählt](img/de/setup-bus-sensor-choose.png)

![BUS-SENSOR ohne Antwort, Port-5V aus](img/de/setup-bus-sensor-5v.png)

Die Link-Seiten und die Zeiten auf der Leitung: [Telemetriesensor an einem
Programmierport](LinkTelemetry-de.md).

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
| Sensor suchen | `SUCHEN`, `BLUETOOTH STARTET`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und fordert eine Suche von 10s an. Startet Bluetooth LE noch, wartet die Suche und geht hinaus, sobald es läuft. Bei SERVO oder MOTOR EIN zeigt das Band `KEINE IMU-SUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; ohne Bluetooth am C6 oder mit ausgefallenem C6 `KEINE SENSORSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`. SEARCH öffnet in jedem Fall |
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
| SERVO MODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `GEBUNDEN: KEIN MODUL`, `VERBUNDEN, LIEST INFO`, `ROLLE r, PROTOKOLL p`, `PLATINE b: KEIN SERVO`, `VERBUNDEN, KEIN ZUSTAND`, `SIGNAL EIN`, `SCHIENE EIN`, `PORTS EIN`, `VERBUNDEN`, `STANDALONE`, `PANEL WEG`, `STOP` ([WIRELESS: das Servo Modul](#wireless-das-servo-modul)) | 1 bei AUS; 15 bei EIN, 16, solange ein Koppeln seine Zahl zeigt |
| LEISTUNGSMODUL | `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `KEIN MODUL GEBUNDEN`, `SUCHE LÄUFT`, `WIRD VERBUNDEN`, `KEIN LEISTUNGSMODUL`, `VERBUNDEN, KEIN MESSWERT`, `ANDERES PROTOKOLL n`, `INA228-SETUP ABGELEHNT`, `KEIN INA228 AM MODUL`, `MODULWERT NICHT LESBAR`, `VERBUNDEN`, `300ms KEIN MESSWERT`, `MODUL VERLOREN` ([WIRELESS: das Leistungsmodul](#wireless-das-leistungsmodul)) | 2 bei AUS: Leistungsmodul und INA228-QUELLE; 14 bei EIN, die letzten 3 unter ERWEITERT |

![WIRELESS auf dem DIAL-Eintrag](img/de/setup-wireless-dial.png)

![WIRELESS auf dem DIAL-Eintrag mit einem Guition K518 bei schwachem Akku](img/de/setup-wireless-dial-k518.png)

Die Zeilen des DIAL-Eintrags ([Das M5Stack Dial](Dial-de.md#das-panel)):

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Dial | EIN, AUS | AUS | die Verbindung zum gebundenen Dial; AUS beendet sie ohne Fehler |
| Dial suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang; das Einschalten beendet die Suche; bei SERVO oder MOTOR EIN sucht es nicht, und das Band zeigt `KEINE DIAL-SUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; während eine Suche läuft, startet Tippen keine, und das Band zeigt `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; bevor Bluetooth LE läuft, `KEINE DIAL-SUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`. SEARCH öffnet in jedem Fall |
| Gebundenes Dial | der Name des gebundenen Dials, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Dial-Modell | `M5STACK DIAL`, `GUITION K518`, `NICHT VERBUNDEN` | | das Board, das das INFO des verbundenen Dials nennt; nur lesbar |
| Dial-Akku | `3.92V`, `SCHWACH 3.45V` (STATUS Bit4), `LEER 3.33V` (Bit5), `USB`, `NICHT GEMESSEN`, `NICHT VERBUNDEN` | | die Zelle aus dem STATUS des Dials, gelesen nach INFO und alle 5s, solange es verbunden ist, alle 2s bei einem schwachen Akku; `USB`, solange USB es versorgt, `NICHT GEMESSEN` bei einem Dial ohne Messung (dem M5Stack Dial); nur lesbar |
| Dial-Schritt, Gas | 0.5%, 1%, 2%, 5% | 1% | das Gas, das eine Raste auf MOTOR & ESC verstellt |
| Dial-Schritt, Servo | 0.5°, 1°, 2°, 5° | 1° | der Hornwinkel, den eine Raste auf SERVO verstellt |

DIAL ZURÜCKSETZEN setzt Dial auf AUS und die Schritte auf 1% und 1° zurück; das
gebundene Dial bleibt. Das Band zeigt `500ms NICHTS VOM DIAL: HOLE ES NÄHER`,
wenn ein verbundenes Dial verstummt,
`DIAL VERLOREN: SCHALTE ES EIN ODER HOLE ES NÄHER`, wenn es bei SERVO und MOTOR
AUS verloren geht, und
`DIAL IM BETRIEB VERLOREN: ALLES AUS. HOLE ES NÄHER, DANN SCHALTE NEU EIN` für
den Fehler bei SERVO oder MOTOR EIN.

### WIRELESS: das Leistungsmodul

![WIRELESS auf dem LEISTUNGSMODUL-Eintrag](img/de/setup-wireless-pnode.png)

Der LEISTUNGSMODUL-Eintrag verbindet das INA228-Leistungsmodul
([Sensormodul](Nodes-de.md#das-panel)) und legt fest, wessen INA228
Spannung, Strom, Leistung und Summen von MOTOR & ESC liefert.

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Leistungsmodul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie ohne Fehler |
| INA228-Quelle | WIRED, NODE, SERVO MODUL | WIRED | WIRED: der INA228 des IOmcu unter SENSORS; NODE: die Messwerte des Leistungsmoduls; SERVO MODUL: der INA228 am Servo Modul. Auch bei ausgeschaltetem Modul sichtbar, damit die Quelle ohne Einschalten des Moduls auf WIRED zurück kann |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Leistungsmodulen; das Einschalten beendet die Suche; bei SERVO oder MOTOR EIN sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall. Ein Auswuchtmodul wird nicht gelistet |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SERVO und MOTOR AUS zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SERVO und MOTOR AUS die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
| Modulakku | `3.92V`, `SCHWACH 3.41V`, `KEINE ZELLE`, `LESEFEHLER`, `NICHT VERBUNDEN` | | die Zellspannung aus dem letzten STATUS des Moduls, alle 1000ms gesendet; `SCHWACH` unter 3.5V, `KEINE ZELLE` an USB allein |
| INA228 am Modul | `0x45, 200uΩ 204A`, `NICHT GEFUNDEN`, `SHUNT NICHT LESBAR`, `ADRESSE UNLESBAR`, `FAKTOR UNLESBAR`, `NICHT LESBAR` | | Adresse, Shunt und Vollausschlag des Bausteins, den das Modul liest |
| INA228-Adresse | `AUTO`, `0x40` bis `0x4F`, `NICHT LESBAR`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | `AUTO` | `<` und `>` schalten sie; jeder Schritt schreibt I228 bei SERVO und MOTOR AUS zum Modul |
| Platine | `MATEK`, `XT90`, `EIGENE WERTE`, `NICHT LESBAR`, `WIRD GELESEN`, `MODUL-UPDATE NÖTIG`, `NICHT VERBUNDEN` | `MATEK` | die Messplatine im Modul. Tippen öffnet bei SERVO und MOTOR AUS die Liste; MATEK oder XT90 setzt Modul-Shunt, Spannungsfaktor und Stromrichtung sofort und speichert, EIGENE WERTE ändert nichts ([Die Platine](Nodes-de.md#der-ina228)) |
| Modul-Shunt | 50 bis 10000uΩ | 200uΩ | der Shunt des INA228 am Modul, abgeglichen mit dem eigenen Wert des Moduls ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Spannungsfaktor | 1.000 bis 10.000 | 1.000 | die Akkuspannung geteilt durch die am INA228, im Modul gespeichert. Tippen öffnet das Ziffernfeld, OK schreibt ihn bei SERVO und MOTOR AUS zum Modul |
| Stromrichtung | `NORMAL`, `UMGEKEHRT` | `NORMAL` | das Vorzeichen des Stroms, im Modul gespeichert. Tippen öffnet bei SERVO und MOTOR AUS die Liste; wähle den anderen Wert, wenn eine Last ein Minus zeigt |
| Messbereich am Modul | `AUTO`, `FINE`, `COARSE`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | `AUTO` | der Messbereich des INA228, FINE 40.96mV oder COARSE 163.84mV; `<` und `>` schalten ihn bei SERVO und MOTOR AUS ([Der INA228-Bereich](Nodes-setup-de.md#der-ina228-bereich)) |

![Die Auswahl von Platine](img/de/setup-wireless-pnode-board.png)

![Die Liste am Ende: Spannungsfaktor, Stromrichtung und Messbereich am Modul unter ERWEITERT](img/de/setup-wireless-pnode-adv.png)

LEISTUNGSMODUL ZURÜCKSETZEN setzt Leistungsmodul auf AUS, INA228-Quelle auf
WIRED und Modul-Shunt auf 200uΩ zurück; das gebundene Modul bleibt,
ebenso Spannungsfaktor und Stromrichtung im Modul. Die
Signalstärke eines verbundenen Moduls wird nicht angezeigt: sein STATUS
trägt keine, und die dBm der Trefferliste stammen aus der Suche.

Mit INA228-Quelle auf NODE:

- Die Messwerte des Moduls ersetzen die INA228-Werte, solange die
  IOmcu-Verbindung steht: `ina voltage`, `ina current` und die Spalte
  `source` des Logs zeigen `node`. Die eigene Telemetrie des ESC bleibt
  daneben.
- Ein Messwert, der älter als 300ms ist, gilt als keiner: Spannung, Strom
  und Leistung erscheinen als nicht gemessen.
- Das Einschalten auf MOTOR & ESC oder ESC STICK wird abgelehnt, solange
  Leistungsmodul AUS ist oder in den letzten 100ms kein Messwert kam; das Band
  zeigt
  `Geht nicht an: Leistungsmodul sendet nicht. Verbinde es oder stelle INA228-Quelle auf WIRED.`
  Kann das Modul seinen Shunt, seinen Spannungsfaktor oder die Adresse seines INA228 nicht lesen, zeigt
  es
  `Geht nicht an: Leistungsmodul liest nicht alles. Stelle Platine und Adresse in WIRELESS neu.`
  und der Eintrag `MODULWERT NICHT LESBAR` ([Ein Shunt oder eine Adresse, die
  nicht lesbar
  sind](Nodes-setup-de.md#ein-shunt-oder-eine-adresse-die-nicht-lesbar-sind)).
  Die ARMs von SERVO und OUTPUTS lesen keinen INA228 und werden nicht abgelehnt.
- Ein Lauf von MOTOR & ESC oder ESC STICK zählt auf das Modul. Eine Lücke
  ohne Messwert von bis zu 300ms wird überbrückt, einmal in 10s. Eine
  längere Lücke oder eine zweite innerhalb von 10s nach dem Beginn der
  ersten ist ein Fehler: alle Ausgänge aus, und das Band zeigt
  `LEISTUNGSMODUL IM BETRIEB VERLOREN: ALLES AUS. HOLE ES NÄHER, DANN SCHALTE NEU EIN`.
  Ein SERVO- oder OUTPUTS-Lauf endet nicht am Modul.
- INA228-Quelle ändert sich bei SERVO oder MOTOR EIN nicht: ihre Zeile hat keine
  Tasten, und ein Druck darauf zeigt `Nur bei SERVO und MOTOR AUS` auf dem Band.
- Die Messwerte des Moduls speisen keine Schutzfunktion: das Stromlimit
  des IOmcu und die Abschaltungen des Panels lesen ihre eigenen Sensoren.

Das Band zeigt `LEISTUNGSMODUL, 300ms KEIN MESSWERT: HOLE ES NÄHER`, wenn ein verbundenes
Modul keine Messwerte mehr sendet, und `LEISTUNGSMODUL VERLOREN: SCHALTE ES EIN ODER HOLE ES NÄHER`, wenn die
Verbindung bei SERVO und MOTOR AUS abbricht.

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
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Modulen, die die Rolle Auswuchten anzeigen; das Einschalten beendet die Suche; bei SERVO oder MOTOR EIN sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SERVO und MOTOR AUS zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SERVO und MOTOR AUS die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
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
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s lang nach Modulen, die die Rolle Winkel (Rolle 4) anzeigen; das Einschalten beendet die Suche; bei SERVO oder MOTOR EIN sucht es nicht, und das Band zeigt `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; bevor Bluetooth LE läuft, `KEINE MODULSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`. SEARCH öffnet in jedem Fall |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | Tippen öffnet die Namenstastatur; OK schreibt NAME bei SERVO und MOTOR AUS zum Modul ([Die eigenen Einstellungen der Module](Nodes-setup-de.md#die-einstellungen-über-die-verbindung)) |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft; Tippen listet bei SERVO und MOTOR AUS die Rollen seines Images, eine Wahl schreibt ROLE, das Modul startet in ihr neu und wechselt in den Eintrag dieser Rolle ([Die Rolle](Nodes-setup-de.md#die-rolle)) |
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

![WIRELESS beim Eintrag SERVO MODUL: Board 4, MODULSIGNAL EIN, die Schiene ein](img/de/setup-wireless-srv.png)

Der Eintrag SERVO MODUL verbindet das Servo Modul, ein ES3C28P
neben seinem eigenen IOmcu
([Das Servo Modul](Nodes-de.md#das-servo-modul)). Das KEEPALIVE des
Panels über diese Verbindung lässt die Heartbeat-Leitung des Moduls
laufen: ohne verbundenes Panel lehnt sein IOmcu das Einschalten, RAIL 1 und jedes
Port-EIN ab
([Das Panel und das Servo Modul](Nodes-servo-de.md#das-panel-und-das-servo-modul)).

| Zeile | Werte | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| Servo Modul | EIN, AUS | AUS | die Verbindung zum gebundenen Modul; AUS beendet sie, und das Modul hält PANEL WEG 300ms nach dem letzten KEEPALIVE |
| Modul suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s nach Modulen, die die Servorolle (Rolle 3) senden; abgelehnt bei SERVO oder MOTOR EIN oder solange das Modul einen Ausgang ein zeigt |
| Gebundenes Modul | der Name des gebundenen Moduls, sonst seine Adresse, sonst `KEINS` | `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Bond | `KEIN BOND`, `PRÜFT`, `BONDED`, `WEG: NEU KOPPELN`; während des Koppelns `KOPPELT`, die Zahl zum Vergleich mit ihren Sekunden, `WARTET AUF MODUL`, `FEHLGESCHLAGEN` | | die verschlüsselte, geprüfte Verbindung zum Modul; nur Anzeige |
| Modul koppeln | `2s HALTEN: KOPPELN`; `Gleiche Zahl` mit `2s HALTEN: GLEICH`, solange die Zahl zu sehen ist | | 2s Halten koppelt innerhalb der 30s, die KOPPELN am Modul öffnet ([Das Servo Modul](Nodes-servo-de.md)). Gesperrt, mit dem Grund in der Hilfezeile, ohne Verbindung, während eines Koppelns und solange das Modulsignal EIN ist oder seine Schiene oder ein Port ein ist. Ist SERVO oder MOTOR EIN, eine Versorgung ein oder eine Programmierung aktiv, bewirkt das Halten nichts und das Band zeigt `KEIN KOPPELN, LÖSCHEN, LÖSEN: SCHALTE ALLES AUS, VERLASSE PROGRAMMIERUNGEN` |
| Nicht die gleiche Zahl | | | nur, solange die Zahl zu sehen ist: Tippen lehnt das Koppeln ab |
| Bond löschen | `2s HALTEN: LÖSCHEN` | | 2s Halten löscht den Schlüssel des Panels; gesperrt und abgelehnt wie Modul koppeln, ohne Verbindung aber nicht gesperrt |
| Modulverbindung | `VERBUNDEN, HB EIN`, `ERST MODULSIGNAL`, `STANDALONE, HB AUS`, `PANEL WEG, HB AUS`, `STOP, HB AUS`, `--` | | die Sicht des Moduls auf das Panel und ob seine Heartbeat-Leitung läuft; `ERST MODULSIGNAL`: das Modul nimmt die Verbindung erst mit einem auf seinem Bildschirm gehaltenen Einschalten an |
| IOmcu-Board | `4 SERVO MODUL(9x) 4.47`, `3 CORE2350B 4.45`, `KEINER`, `IOMCU VERLOREN`, `--` | | der IOmcu hinter dem Modul: Board 4 (das Servo Modul(9x)) oder 3 (der Core2350B), und sein Link-Protokoll; `KEINER` vor seiner IDENTITY, `IOMCU VERLOREN` nach 1000ms ohne Antwort |
| Modulzustand | `SIGNAL AUS`, `AM MODUL HALTEN`, `WARTET`, `SCHALTET EIN`, `SIGNAL EIN` | | das Ein- und Ausschalten der Pulse, wie das Modul es führt; `AM MODUL HALTEN`, solange die Einschaltkarte des Moduls auf ihr 2s-Halten wartet |
| Schiene | `AUS`, `SCHIENE STARTET`, `EIN 6.02V`, `AUSGELÖST 0x1000` | | die Servoschiene laut POWER, mit ihrer Spannung (Board 4 RAIL_V_MV, Board 3 der Ausgang des PD mini); AUSGELÖST mit dem Register TRIPPED von POWER |
| Eingang | `14.95V`, `--` | | die Spannung, die die Schiene speist: Board 4 VIN, Board 3 der Eingang des PD mini |
| Ports ein | `S1 S3`, `KEINE` | | die Ports, die POWER als ein liest, S1 bis S9 |
| Fehler | `KEINE`, `0x0004` | | STATUS FAULTS des IOmcu |
| Signal einschalten | `2s: SIGNAL EIN`, `AM MODUL HALTEN` | | 2s Halten schreibt SRV_ARM an das Modul, das seine Einschaltkarte öffnet ([Die Einschaltkarte](Nodes-servo-de.md#die-einschaltkarte)); 2s Halten auf dem Bildschirm des Moduls binnen 10s schaltet das Modulsignal nach den Regeln des Moduls ein und beendet damit einen gesetzten STOP oder PANEL WEG. Mit Bond und APP MODE des Moduls ein schaltet es sofort ein, ohne seine Karte. Das Band liest `AM SERVO MODUL BESTÄTIGEN: 2s AUF SEINEM BILDSCHIRM HALTEN, BINNEN 10s`, und `MODULSIGNAL AM MODUL NICHT BESTÄTIGT: ES BLEIBT AUS. SCHALTE NEU EIN, DANN HALTE 2s AM MODUL`, wenn die Karte ohne Halten schließt; gesperrt mit `NOCH NICHTS VOM MODUL: SCHALTE ES EIN` ohne Frame in den letzten 500ms und mit `GESTOPPT: DRÜCKE STOP, DANN HALTE IHN 2s`, solange der STOP des Panels gesetzt ist |
| Signal ausschalten | | | Tippen schaltet die Pulse sofort aus, kein Halten; die Schiene bleibt |

Jede Live-Zeile liest `--` ohne Frame in den letzten 500ms. Das Wort des
Eintrags in der linken Liste nennt zuerst, was ein ist: `SIGNAL EIN` (oder
`WARTET`, `SCHALTET EIN`) in Rot, dann `AM SERVO MODUL BESTÄTIGEN`,
`SCHIENE STARTET` in Gelb, `SCHIENE EIN` in Rot mit einem Blitz und `PORTS EIN`
in Gelb bei ausgeschalteter Schiene, dann die Sicht des Moduls auf das Panel:
`VERBUNDEN` in Grün, `STANDALONE`, `PANEL WEG` und `STOP` in Gelb. Die Wörter
sind die des Moduls auf seinem eigenen Bildschirm.

![Dasselbe Modul bei MODULSIGNAL AUS, gezogen bis Signal einschalten und Signal ausschalten](img/de/setup-wireless-srv-arm.png)

Ein am Panel abgelehntes Einschalten sagt im Band warum:
`MODULSIGNAL GEHT NICHT AN, GESTOPPT: DRÜCKE STOP, HALTE IHN 2s, DANN SCHALTE NEU EIN`
,
`SERVO MODUL SENDET NICHTS: SCHALTE SEINE VERSORGUNG EIN UND WARTE AUF DIE VERBINDUNG`
oder `MODULSIGNAL GEHT OHNE BOND NICHT AN: KOPPLE ZUERST DAS SERVO MODUL`. Ein
Modul, das verloren geht, während es einen Ausgang ein zeigte (das Modulsignal
EIN oder im Einschalten, die Schiene ein oder im Start, ein Port ein), ist ein
Fehler des Panels: alle Ausgänge aus, und das Band liest
`SERVO MODUL VERLOREN, AUSGANG WAR EIN: HOLE ES NÄHER. STOP, 2s HALTEN, DANN NEU EIN`;
ein Modul mit MODULSIGNAL EIN unter einem Lauf, das 450ms keine Befehle annimmt
oder dessen Bond verloren geht, liest
`SERVO MODUL NAHM KEINE BEFEHLE AN: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN NEU EIN`;
ein Modul, das ein AUS ablehnt und den Ausgang weiter ein zeigt, liest
`SERVO MODUL LEHNTE EIN AUS AB: ALLES AUS. TRENNE SEINE VERSORGUNG, WENN NOCH EINER AN IST`;
ein Modul, das ein AUS 1000ms nicht annimmt, liest
`SERVO MODUL: SCHIENE EVTL. NOCH EIN. MODUL STROMLOS MACHEN. PRÜFSTAND-AUSGÄNGE AUS`
oder nennt seine Ports, und Signal einschalten zeigt
`AUS NICHT GENOMMEN: TRENNE DIE VERSORGUNG`, bis es das AUS annimmt ([Ein AUS,
das das Modul nicht
annimmt](Nodes-servo-de.md#ein-aus-das-das-modul-nicht-annimmt)); das Log des
Laufs nennt es an der Stelle `NODE`. SERVO MODUL ZURÜCKSETZEN setzt Servo Modul
auf AUS zurück; das gebundene Modul bleibt. Ein Modul, dessen INFO eine andere
Rolle oder ein anderes Protokoll nennt, liest `ROLLE r, PROTOKOLL p`, eines, das
die Servorolle auf einer anderen Platine als dem ES3C28P (Platine 2) nennt,
`PLATINE b: KEIN SERVO`, und keiner von beiden bekommt ein KEEPALIVE.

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
Rolle bei SERVO und MOTOR AUS sofort, so füllen sich Rolle und Etiketten übrig: für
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
| Drucker suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `SUCHE ABGEBROCHEN` | Tippen öffnet SEARCH ([WIRELESS: SEARCH](#wireless-search)) und sucht 10s nach Druckern; bei SERVO oder MOTOR EIN zeigt das Band `KEINE DRUCKERSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; während einer Anfrage `DRUCK LÄUFT: NACH DEM ENDE SUCHEN`; während eines Geräte-Updates `KEINE DRUCKERSUCHE WÄHREND EINES UPDATES: WARTE SEIN ENDE AB`; während einer Suche `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; ist Bluetooth LE 10s nach dem Tippen nicht bereit, `BLUETOOTH STARTET NOCH: WARTE, DANN SUCHE NEU`. Das Einschalten beendet eine Suche. SEARCH öffnet in jedem Fall |
| Gebundener Drucker | der Name des gebundenen Druckers, sonst seine Adresse, sonst `KEINS` | Tippen öffnet SEARCH mit der Liste der letzten Suche, ohne Suche |
| Treiber | `T50M PRO V1 EINGEBAUT`, `NIIMBOT B1 V2 KARTE`, `KEINE DRUCKERDATEI: SIEHE UPDATES`, `DATEIFEHLER E07 ZEILE 12` | die Druckerdatei, die den gebundenen Drucker treibt (`prn_drv`); Tippen öffnet die Treiberliste unten |
| Adresse | `A4:93:40:30:FA:71 P` oder `--` | die gebundene Adresse und ihr Typ |
| Zustand | `NICHT GEBUNDEN`, `BEREIT`, `VERBUNDEN`, `SUCHE LÄUFT`, `VERBINDET`, `LIEST ROLLE`, `BAUT ETIKETT`, `SENDET 3/5`, `DRUCKT`, `PRÜFT ZÄHLER`, `ROLLE GELESEN`, `GEDRUCKT, 293 ÜBRIG` oder der Fehler der letzten Anfrage | Verbindung und letzte Anfrage |
| Rolle | `40x30mm ABST. 3mm`, `KEIN ETIKETT: LEGE EINE ROLLE EIN`, `--` | Etikettengröße und Abstand, wie der Drucker sie meldet; bei einer Druckerdatei mit `roll source fixed` die gewählte Rolle: Tippen listet die Rollen der Datei, die angetippte bleibt in `prn_roll` |
| Etiketten übrig | `293`, `--` | der Zähler des Druckers für die Rolle |
| Drucker lesen | der Name des gebundenen Druckers | Tippen liest Rolle und übrige Etiketten; gesperrt ohne gebundenen Drucker (`KEIN DRUCKER GEBUNDEN: suche oben einen`), während einer Anfrage (`DRUCKER BELEGT: warte, bis die letzte Anfrage endet`) und während eines Updates (`UPDATE LÄUFT: nach dem Update drucken`) |
| Testetikett | der Name des gebundenen Druckers | Tippen druckt das Testetikett des Bench; die Sperren von Drucker lesen und `KEIN DRUCK BEI SERVO/MOTOR EIN ODER IM LAUF: schalte aus` |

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
Rolle, liest die Rolle einmal, bei SERVO und MOTOR AUS. DRUCKER ZURÜCKSETZEN ändert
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
| `SERVO/MOTOR EIN: ERST AUSSCHALTEN` | SERVO oder MOTOR ist EIN |

### WIRELESS: SEARCH

![SEARCH beim Leistungsmodul, zwei Module gefunden](img/de/setup-wireless-search.png)

SEARCH findet und bindet die IMU, das Dial, Leistungs-, Auswucht-, Winkel- und
Servo Modul und den Etikettendrucker. Sensor suchen, Dial suchen, Modul suchen
und Drucker suchen öffnen es und fordern eine Suche von 10s an; Gebundener
Sensor, Gebundenes Dial, Gebundenes Modul und Gebundener Drucker öffnen es mit
der Liste der letzten Suche, ohne Suche. Eine Suche, die die Zeile ablehnt
(SERVO oder MOTOR EIN, eine laufende Suche, Bluetooth nicht bereit), nennt den
Grund im Band, und SEARCH öffnet mit der letzten Liste. Das Home-Feld führt
zurück zu SETUP > WIRELESS auf den Eintrag des Geräts.

| Teil | Wo, Koordinaten im Körper | Was er zeigt oder tut |
| --- | --- | --- |
| Zustandszeile | x 16, y 12 | `SUCHE LÄUFT: NOCH 7s` während einer Suche, von 10s abwärts gezählt; `n GEFUNDEN: ZUM BINDEN EINES ANTIPPEN`; `KEINS GEFUNDEN`; `SUCHE ABGEBROCHEN`; `NOCH KEINE SUCHE: AKTUALISIEREN ANTIPPEN` |
| Fundliste | Zeilen von 640 x 48px im Abstand von 52px ab x 16, y 44 | die Geräte der letzten Suche, das stärkste zuerst, bis zu 8: der Name, sonst die Adresse, und der RSSI, `rcbench-pwr-3456  -58dBm`; das gebundene in der Akzentfarbe hervorgehoben. Der Controller leert die Liste beim Start einer Suche und füllt sie an ihrem Ende |
| Karte | x 680, 328px breit, y 12 bis 154 | die Art des Geräts, seine Verbindung wie in der linken Liste, `GEBUNDEN` und der Name des gebundenen Geräts, sonst seine Adresse, sonst `KEINS`; unter einem Namen seine Adresse mit ihrem Typ in der Schrift 8 x 16px bei y 138 |
| AKTUALISIEREN | 328 x 56px bei x 680, y 156 | eine neue Suche von 10s mit den Regeln von Dial suchen und Modul suchen; grau während einer Suche, dort zeigt Tippen `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s` |
| BINDUNG LÖSEN | 328 x 56px bei x 680, y 228 | `2s HALTEN: BINDUNG LÖSEN`, ein Halten von 2s, das das gebundene Gerät vergisst (unten); vor 2000ms losgelassen zeigt das Band `Halte 2s, um die Bindung zu lösen.`; grau, solange nichts gebunden ist, dort zeigt Tippen `NICHTS GEBUNDEN: KEINE BINDUNG ZU LÖSEN` |
| Ausgeblendete | x 680, y 300, Schrift 10 x 20px | nur bei der IMU: die Geräte, die die letzte Suche hörte und nicht listete, `4 ANDERE GERÄTE AUSGEBLENDET`; keine während einer Suche oder ohne solche |

![SEARCH bei der IMU, zwei Sensoren gefunden und vier ausgeblendet](img/de/setup-wireless-imu-search.png)

![Die Bindungsfrage von SEARCH](img/de/setup-wireless-search-bind.png)

Tippen auf ein gefundenes Gerät öffnet die Bindungsfrage anstelle der Liste, 700
x 280px bei x 162, y 100: `LEISTUNGSMODUL BINDEN?` (`IMU BINDEN?`,
`DIAL BINDEN?`, `AUSWUCHTMODUL BINDEN?`), der Name des Geräts, seine Adresse und
sein RSSI, das gebundene Gerät, das es ersetzt,
`SPEICHERT SICH VON SELBST, WENN SERVO UND MOTOR AUS SIND`, dann ABBRECHEN und
BINDEN, je 300 x 56px. ABBRECHEN und das Home-Feld schließen sie und binden
nichts. BINDEN fordert beim Controller die Bindung des Geräts an seinem Platz in
der Liste an; die Frage schließt, und SEARCH bleibt. Karte und hervorgehobene
Zeile folgen, sobald der Controller es gebunden hat, und das Panel behält
Adresse und Name in SETUP und speichert sie bei SERVO und MOTOR AUS von selbst,
sonst, sobald beide aus sind.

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

SERVO oder MOTOR EIN lehnt BINDUNG LÖSEN nur beim Servo Modul ab, ebenso eine
eingeschaltete Versorgung, eine Programmierung, die einen Port hält, und ein
Modul mit MODULSIGNAL EIN oder mit Schiene oder Port ein: Der Prüfstand muss ruhen,
während der Schlüssel des Moduls gelöscht wird. Zum Prüfstand zeigt das Band
`KEIN KOPPELN, LÖSCHEN, LÖSEN: SCHALTE ALLES AUS, VERLASSE PROGRAMMIERUNGEN`.
Bei den übrigen trifft das Lösen, was das Gerät nutzt, wie eine verlorene
Verbindung:

| Gerät | Während ein Lauf es nutzt |
| --- | --- |
| Dial | ein Dial in VERBUNDEN oder GESTÖRT ist sofort verloren; bei SERVO oder MOTOR EIN ist das ein Fehler: jeder Ausgang aus |
| Leistungsmodul | die Messwerte enden; ein Lauf, der auf das Modul zählt (INA228-QUELLE NODE, ein Lauf, der BENCH liest), überbrückt den Ausfall bis 300ms und endet dann als Fehler, jeder Ausgang aus; das Einschalten mit NODE wird abgelehnt, solange kein Messwert kommt |
| Auswuchtmodul | die Messwerte veralten; das Modul treibt keinen Ausgang, sonst geschieht nichts |
| Winkelmodul | ein Lauf, der seinen Winkel liest, überbrückt den Ausfall bis 300ms und endet dann |
| Drucker | abgelehnt, während eine Anfrage läuft; der Drucker treibt keinen Ausgang |

![SEARCH während einer Suche nach dem Dial](img/de/setup-wireless-search-scan.png)

### SD CARD: welche Logs geschrieben werden, und wohin

![SD CARD](img/de/setup-card.png)

| Einstellung | Bereich | Vorgabe | Schreibt |
| --- | --- | --- | --- |
| Auto-Aufzeichnungen | AUS, EIN | EIN | `SERVOnnn.CSV`, `MOTORnnn.CSV` und `SUPPLnnn.CSV` in Ordner Auto-Aufzeichnungen: eine Aufzeichnung je Lauf von SERVO, MOTOR und Netzteil; `RSRVnnn.CSV` je Zeit mit MODULSIGNAL EIN |
| Testaufzeichnungen | AUS, EIN | EIN | `ATESTnnn.CSV` mit seiner `ATESTnnn.TXT`, `LIMITnnn.CSV` mit seiner `LIMITnnn.TXT` und `RUDDRnnn.CSV` mit seiner `RUDDRnnn.TXT` in Ordner Testaufzeichnungen: den AUTOMATISCHEN TEST, LIMIT RUN und RUDER AUTO, jeweils wie die Einstellung beim Start des Laufs steht |
| Schreiben per Browser | OFFEN, ZUGANGSCODE, HALTEN, AUS | OFFEN | selbst nichts: was ein Browser braucht, um die Karte über die Seite von WI-FI zu ändern ([Schreiben per Browser](#schreiben-per-browser)) |
| Ordner Auto-Aufzeichnungen | ein Ordner, siehe unten | `BENCH/LOGS` | wohin Auto-Aufzeichnungen schreibt |
| Ordner Testaufzeichnungen | ein Ordner, siehe unten | `USER/LOGS` | wohin Testaufzeichnungen schreibt |

- Bei AUS werden weder Dateien geschrieben noch Nummern vergeben.
  Kartenmeldungen für diese Art von Lauf bleiben ebenfalls aus.
- Die Einstellung Auto-Aufzeichnungen wird bei jedem Durchlauf der Control-Task gelesen.
  Schaltest du während eines Laufs auf AUS, wird seine Datei geschlossen.
  Schaltest du während eines Laufs von SERVO, MOTOR oder Netzteil auf EIN, beginnt
  eine neue Datei, aber keine, solange ein Lauf von SERVO oder MODELL den
  Prüfstand hält.
- Testaufzeichnungen wird gelesen, wenn 2s HALTEN: SERVO EIN + START auf TEST
  oder LIMIT RUN den Lauf startet.
  Der Test behält den Zustand vom Start. Bei AUS
  zeigen die Laufkarte und der Kasten auf LIVE `TESTAUFZEICHNUNGEN AUS` an der
  Stelle der Dateinamen.
- BERICHT unter PRÜFLING in den OPTIONEN des SERVO-Hubs entscheidet bei Testaufzeichnungen EIN,
  ob `ATESTnnn.TXT` geschrieben wird.
- Das Fehlerprotokoll, `BENCH/RCBENCH.LOG`, wird unabhängig von beiden
  geschrieben.
- [Logs](Screens-bench-de.md#logs) nennt die Namen und die Nummerierung.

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
| Einstellungen laden | öffnet BACKUP | keiner | `Nicht bei SERVO oder MOTOR EIN: erst ausschalten` |

**Die Dateien.** Alle liegen in `BENCH/SETUP`, einem FEST-Ordner von
[Files](Screens-bench-de.md#files):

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
Kopie ist kein Fehler des Prüfstands: Ausgänge, Netzteil, SERVO und MOTOR bleiben,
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
  bei SERVO oder MOTOR EIN, ohne gewählte Datei und für eine Datei, die keine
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

`<Datei> geladen: n geändert, m abgelehnt`, dann jede abgelehnte Zeile: ihre
Nummer, ihr Schlüssel, ihr Code und der Grund. Die ersten 16 abgelehnten Zeilen
bleiben erhalten; eine Zeile darunter zählt den Rest. Eine ganz abgelehnte Datei
lädt nichts und zeigt `<Datei> ist defekt: Lade eine neue (n/m).` Eine Datei,
deren Lesen in einem Frame endet, der SERVO oder MOTOR EIN sieht oder ein
Einschalten, das wartet oder eingereiht ist, wird ebenfalls nicht geladen, wie
auch immer der Prüfstand beim Halten stand:
`<Datei> nicht geladen. Schalte erst aus.`

**Das Angebot beim Start.** Ein Panel, das nur mit den Standardwerten startet
(das NVS hielt keine Einstellungen oder nach einem Löschen die Standardwerte),
liest beim ersten Einhängen der Karte deren neueste Datei. Hält diese andere
Einstellungen, öffnet BACKUP über dem Menü, sobald SERVO und MOTOR AUS sind und
das Panel das Menü zeigt:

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
# PORT n is the link's number. rbmod carrier: J1-(5 - n).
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
  16.000.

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

### SD CARD: Karte formatieren

Karte formatieren, die letzte Zeile von SETUP > SD CARD, löscht die Karte und
gibt ihr ein neues Dateisystem. Sie ist für eine Karte, die das Panel nicht
liest, und für eine Karte, die leer werden soll.

![FORMATIEREN: was auf der Karte ist, und die Taste zum Halten](img/de/setup-format.png)

Beim Öffnen prüft das Panel den Steckplatz und zählt, was auf der Karte ist:

| Zeile | Zählt |
| --- | --- |
| Servos mit Etikett | Ordner in `Servos` mit einer Servo-ID |
| Gespeicherte Modelle | Ordner in `Planes` |
| Logs | `.CSV`-Dateien außerhalb von `Planes` |
| Backups von Servos und ESCs | Dateien in den Ordnern der Servo- und ESC-Programmierung |
| Druckerdateien | Dateien in `BENCH/PRINTER/CONF` |
| Alle Dateien | jede Datei und ihre Größe |

Ein Ordner, der sich nicht lesen lässt, ergänzt eine Zeile: Auf der Karte ist
mehr, als die Zahlen sagen. Eine Karte, die das Panel nicht einbindet, hat
keine Zahlen:

![FORMATIEREN bei einer Karte, die das Panel nicht liest](img/de/setup-format-unknown.png)

- WI-FI: ERST HERUNTERLADEN öffnet WI-FI, dessen Seite die ganze Karte als
  eine ZIP-Datei herunterlädt. Die genannte Zeit ist mit 700kB/s gerechnet.
  Das Home-Tag von WI-FI führt hierher zurück, und die Karte wird neu
  gezählt.
- 2s HALTEN ZUM FORMATIEREN startet das Formatieren. Loslassen vor 2s zeigt
  `Halte 2s, um die Karte zu löschen und zu formatieren.` und schreibt
  nichts.
- ZURÜCK oder das Home-Tag führt zurück zu SD CARD.

**Was die Taste sperrt.** Der Grund steht über den Tasten. Einer, der während
des Haltens dazukommt, beendet das Halten:

![FORMATIEREN, während ein Browser eine Datei lädt](img/de/setup-format-held.png)

- SERVO oder MOTOR EIN, oder ein Einschalten, das wartet oder eingereiht
  ist; ein Servo Modul, das eingeschaltet ist oder nicht antwortet;
- ein Netzteil, das eingeschaltet ist oder gerade schaltet;
- ein Lauf, dessen Aufzeichnung offen ist;
- eine offene Servo- oder ESC-Programmierung;
- ein Update eines Geräts;
- ein Auftrag, der auf die Karte schreibt: FILES, ein Bildschirmfoto, eine
  Sicherung der Einstellungen, ein Modell, ein Etikett;
- jede offene Datei der Karte, etwa ein Download im Browser.

Nach dem Halten prüft das Panel alles noch einmal. Es prüft auch, ob die Karte
die gezeigte ist, an Seriennummer und Größe. Bevor alle Prüfungen bestanden
sind, wird nichts geschrieben.

**Beim Formatieren** zählt ein Balken die geschriebenen Sektoren:

![FORMATIEREN läuft](img/de/setup-format-running.png)

Solange lässt sich die Seite nicht verlassen, und keine Datei der Karte wird
geöffnet. STOP und die Steuerung der Ausgänge laufen weiter. Ein Formatieren
lässt sich nicht abbrechen. Der erste Schreibzugriff löscht den ersten Sektor
der Karte. Wird sie mittendrin gezogen oder fällt die Spannung aus, gilt sie
deshalb als nicht formatiert, nie als halbes Dateisystem. Stecke sie ein und
formatiere sie noch einmal. Die Dauer ist nicht gemessen.

| Karte | Neues Format | Geschrieben |
| --- | --- | --- |
| 32MB bis 2GB | FAT16 | unter 0,3MB |
| 4GB bis 32GB | FAT32 | 7,8MB auf einer Karte mit 32GB |
| 64GB bis 2TB | exFAT | 2,2MB auf einer Karte mit 64GB, 8,2MB auf einer mit 256GB |

Die Karte hat eine MBR-Partitionstabelle mit einer Partition. Sie beginnt bei
4MiB, auf einer Karte bis 2GB bei 64KiB. Den Rest der Karte überschreibt das
Panel nicht: Ein Programm zur Wiederherstellung findet alte Dateien
vielleicht noch, bis neue ihren Platz einnehmen.

**Danach** ist die Karte eingebunden. Darauf sind die beiden
Aufzeichnungsordner und die Einstellungen des Panels
(`BENCH/SETUP/AUTO1.TXT`), und sie heißt wie vorher:

![FORMATIEREN fertig](img/de/setup-format-done.png)

Die Servo-Etiketten zählen weiter: Das Panel legt den Ordner der höchsten
Servo-ID leer wieder an. Bei einer Karte, die das Panel nicht liest, kennt es
diese ID nur, wenn es die Karte vorher gelesen hat und seitdem nicht
ausgeschaltet war. Die Druckerdateien holt SETUP > UPDATES wieder.

Ein Formatieren, das nicht gelang, nennt den Grund und einen Code.
AKTUALISIEREN zählt die Karte neu:

![FORMATIEREN nach einem Schreibfehler](img/de/setup-format-failed.png)

| Code | Was geschah | Karte |
| --- | --- | --- |
| 1 | eine Datei der Karte war offen | unverändert |
| 2 | der Prüfstand war in Betrieb | unverändert |
| 3 | keine Karte antwortet | unverändert |
| 4 | eine andere Karte als die gezeigte | unverändert |
| 5 | kleiner als 32MB oder größer als 2TB | unverändert |
| 6 | kein Speicher | unverändert |
| 7 | die Karte nimmt nichts mehr an | unverändert |
| 8 | ein Schreibzugriff schlug fehl, oder die Karte wurde gezogen | gelöscht, nicht formatiert |
| 9 | das neue Dateisystem lässt sich nicht einbinden | gelöscht |
| 10 | das neue Dateisystem nimmt keinen Ordner an | formatiert |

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

Ein Druck fordert das Speichern zunächst an. Das Schreiben der Einstellungen
bestätigt eine Page im NVS (Non-Volatile Storage). Dabei schaltet die
Flash-Operation des ESP32-P4 den Cache ab; währenddessen kann keiner der beiden
Kerne Code aus dem Flash ausführen. Geschrieben wird im ersten Frame, in dem
SERVO und MOTOR AUS sind und kein Einschalten wartet, der Ausgang des Netzteils
und PROG 5V aus sind und kein ON eingereiht ist und keine Zeichnung der Platine
geholt oder abgelegt wird. Auf dem Einstellungs-Bildschirm ist das der nächste
Frame, und die Beschriftung steht auf `GESPEICHERT`. Bei SERVO oder MOTOR EIN
steht die Anforderung als `BEI STILLSTAND`, bis beide ausgeschaltet sind.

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

Bei SERVO oder MOTOR EIN ist VERWERFEN inaktiv gezeichnet, und die Zeile
`VERWERFEN wartet, bis SERVO und MOTOR AUS sind.` sagt warum. Mehrere Werte auf
einmal zurückzustellen, Pins darunter, ist auf einem laufenden Prüfstand eine
Änderung, die der Bediener in diesem Moment nicht vorgenommen hat. BLEIBEN und
SPEICHERN wirken auch dann; ein Speichern wartet als `BEI STILLSTAND` auf das
Ausschalten. Nach einem abgelehnten Speichern steht die Zeile
`Speichern fehlgeschlagen. Tippe erneut auf SPEICHERN.` in der Gefahrenfarbe.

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

## WLAN

![WI-FI, kein Heimnetz gespeichert](img/de/wifi.png)

WI-FI stellt zwei Browserfunktionen bereit: Dateien auf der Karte herunterladen
und im Rahmen von [Schreiben per Browser](#schreiben-per-browser) ändern sowie
ein Panel-Firmware-Image hochladen. Öffne den Bildschirm über seine Kachel auf
[SETUP](#setup), die Taste WI-FI auf [LOGS](Screens-bench-de.md#logs) oder die Taste auf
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
| Tastatur | 1008 x 484px, Tasten von 93 x 71px ([Tastatur](Screens-de.md#tastenfeld-tastatur-und-die-gemeinsamen-bedienelemente)) |

Das WLAN startet nur, wenn SERVO, MOTOR, der Netzteilausgang und PROG 5V aus
sind, kein Aufzeichnungslauf offen ist und kein Update des IOmcu oder des
C6-Funks läuft. Andernfalls sind die Starttasten grau. Die Karte nennt die
fehlende Bedingung:

![Der Funk darf nicht starten](img/de/wifi-blocked.png)

Das WLAN schaltet sich beim Einschalten von SERVO oder MOTOR, bei STOP, beim
Einschalten des Netzteilausgangs oder von PROG 5V, beim Beginn eines
Aufzeichnungslaufs, beim Start eines Updates des IOmcu oder des C6-Funks, nach
10min ohne Anfrage oder nach 16 falschen Zugangscodes aus. Die Karte nennt den
Grund: `WLAN ausgeschaltet: SERVO oder MOTOR ist EIN.`,
`WLAN ausgeschaltet: STOP.`, `WLAN ausgeschaltet: Eine Versorgung ging an.`,
`WLAN ausgeschaltet: Aufzeichnungslauf gestartet.`,
`WLAN nach 10min ohne Anfrage ausgeschaltet.`,
`WLAN ist nach 16 falschen Zugangscodes aus. Schalte es wieder ein.`,
`WLAN ausgeschaltet: Update von IOmcu oder C6-Funk.`,
`WLAN konnte nicht starten. Versuche es neu oder starte das Panel neu.` oder
`WLAN konnte nicht starten, zu wenig Speicher ist frei. Starte das Panel neu.`
Ein STOP oder ein Einschalten von SERVO oder MOTOR verwirft auch ein
hochgeladenes Image, das am Panel wartet. Solange der Funk läuft, laufen der
Link zum IOmcu und der Heartbeat wie auf jedem anderen Bildschirm.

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

`Kein WPA2- oder WPA3-Netzwerk gefunden. Gehe näher, tippe auf AKTUALISIEREN.`
bedeutet, dass die abgeschlossene Suche kein geeignetes Netz gefunden hat.
Meldet das Funkmodul eine fehlgeschlagene Suche, wird sie wiederholt: höchstens
3 Suchen (`WA_SCAN_TRIES`) innerhalb derselben 10s. Scheitert jede, lehnt das
Funkmodul die Suche ab oder endet sie nicht in den 10s, steht an der Stelle der
Liste `WLAN konnte nicht starten. Versuche es neu oder starte das Panel neu.`;
ein STOP, ein Einschalten von SERVO oder MOTOR, der eingeschaltete
Netzteilausgang oder ein geöffneter Aufzeichnungslauf hinterlässt dort seine
eigene Zeile. AKTUALISIEREN versucht es erneut. HEIMNETZ WÄHLEN ist nur bei
ausgeschaltetem WLAN verfügbar. Bei laufendem Access Point oder verbundenem
Panel bietet der Bildschirm zunächst WLAN AUS an.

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
([Tastenfeld, Tastatur und die gemeinsamen Bedienelemente](Screens-de.md#tastenfeld-tastatur-und-die-gemeinsamen-bedienelemente)).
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
- Außer für Release-Suche und Download ist das Panel nur verbunden, solange
  dieser Bildschirm offen ist. Eine dauerhafte Verbindung bei SERVO und MOTOR
  AUS ist nicht implementiert.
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

Mit HALTEN steht 2s HALTEN: BROWSER DARF SCHREIBEN neben WLAN AUS, 460 x 60px ab
Körper-x 548. Loslassen vor 2s erlaubt nichts und zeigt
`Halte 2s, um Schreiben per Browser zu erlauben.` im Warnband. Nach dem Halten
heißt die Taste BROWSER-SCHREIBEN AUS und reagiert auf einen Tipp. Schreiben
bleibt erlaubt, bis das Funkmodul abschaltet (WLAN AUS, der Bildschirm
verlassen, 10min ohne Anfrage, SERVO EIN, MOTOR EIN, STOP, der Netzteilausgang,
ein aufgezeichneter Lauf, 16 falsche Codes) oder du BROWSER-SCHREIBEN AUS
antippst. Die nächste Sitzung beginnt ohne Schreibberechtigung.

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
6. die Regeln und die Schreibsperre von FILES, wie für FILES selbst: SERVO und
   MOTOR AUS, kein aufgezeichneter Lauf, die Ordner des Prüfstands, die Vermerke
   der Servoprogrammierung, die Dateien des Loggers, die Namen, die die Tastatur
   des Panels tippt. `If-Match` und `If-None-Match` eines PUT werden hier,
   direkt vor dem Schreiben, noch einmal verglichen, also wird eine Datei
   abgelehnt, die sich änderte, während der Body ankam. Die Schreibbedingungen
   werden vor jedem weiteren Stück von 16KiB geprüft. Ein Einschalten von SERVO
   oder MOTOR hält den Schreibzugriff deshalb am nächsten Stück an und entfernt
   seine `.NEW`-Datei.

Eine Ablehnung vor Schritt 4 schließt die Verbindung mit der Antwort: Der
Body erreicht keinen Puffer des Panels, die noch ankommenden Bytes werden wie
oben verworfen. Solange SERVO oder MOTOR EIN ist, der Netzteilausgang
an ist oder ein Lauf aufgezeichnet wird, ist der Funk aus und die Seite gar
nicht erreichbar.

### Die Seite

Die HTML-Seite (Hypertext Markup Language) enthält alle Skripte und Stile
selbst. Sie funktioniert daher auch auf einem Telefon ohne weitere
Netzverbindung. Sie folgt der Sprache des Panels und hat zwei Teile.

**Panel-Firmware.** Die installierte Version, eine Dateiauswahl, Hochladen mit
Fortschrittsbalken und die Antwort des Panels als Textzeile. Die Datei ist das
Release-Asset `rcbench-panel-p4-vX.Y.Z.bin`. Eine Datei, die größer als der Slot
des Panels ist, 8.126.464 Bytes, wird abgewiesen, bevor ein Byte gesendet ist.
Vor der Installationsfrage prüft das Panel das vollständige Image: den
ESP-Image-Header für den ESP32-P4 (Chip-ID 0x0012), den Projektnamen
`rcbench-panel` der Anwendung, eine Version der Form MAJOR.MINOR.PATCH oder
MAJOR.MINOR.PATCH-rcN und den angehängten SHA-256 (Secure Hash Algorithm, 256
Bit). Solange ein Image wartet, wird ein weiterer Upload abgewiesen. Verwirf das
wartende Image mit ABBRECHEN am Panel, bevor du ein anderes hochlädst. STOP, ein
Einschalten von SERVO oder MOTOR und das Verlassen von WI-FI verwerfen einen
Upload und schalten das WLAN aus. Einer, der noch ankommt, bekommt keine
Antwort: Die Seite zeigt `Der Upload wurde unterbrochen.` Einer in der Prüfung
bekommt `Der Upload wurde am Panel verworfen.` Eine zweite Dateiauswahl nimmt
die Release-Signatur des Images, `rcbench-panel-p4-vX.Y.Z.bin.sig`, 8 bis 72
Bytes; eine andere Größe weist die Seite ab, bevor ein Byte gesendet ist
(`Das ist keine Signaturdatei (8 bis 72 Bytes): Wähle die .sig-Datei des Release.`).
Die Signatur ist optional. Sie geht in derselben Anfrage wie das Image mit, und
die Antwort des Panels endet mit dem, was der Release-Schlüssel sagt ([Die
Release-Signatur](#die-release-signatur)). Während ein Upload läuft, zeigt der
Bildschirm die empfangenen Bytes. Der Upload schreibt keinen Flash: Das Panel
hält die Datei im PSRAM (Pseudo-Static Random-Access Memory), bis PANEL UPDATE
sie schreibt. Das Panel schreibt das Image erst nach dem Halten auf PANEL UPDATE
in den Flash ([Installieren: PANEL UPDATE](#installieren-panel-update)). Während
es schreibt, tastet der DSI-Host (Display Serial Interface) die Framebuffer
weiter per DMA (Direct Memory Access) aus dem PSRAM ab, und sein Interrupt läuft
während jedes Flash-Löschens (`CONFIG_LCD_DSI_ISR_CACHE_SAFE=y` in
`firmware/panel/sdkconfig.defaults`). Was die Anzeige während des Löschens
zeigt, ist nicht gemessen.

**Dateien auf der Karte.** Die Karte in zwei Spalten, wie [FILES](Screens-bench-de.md#files)
sie zeigt, gelesen über [die Datei-API](#die-datei-api). Sie ändert die
Karte nur, so weit [Schreiben per Browser](#schreiben-per-browser) es
erlaubt. Jede
Spalte ist ein Ordner, bis zu 48 Einträge je Seite, Ordner zuerst, dann
Namen ohne Rücksicht auf Groß- und Kleinschreibung. Die linke Spalte öffnet
im Ordner Auto-Aufzeichnungen (vorgegeben `BENCH/LOGS`), die rechte im Ordner Testaufzeichnungen (vorgegeben
`USER/LOGS`). In jeder ist die neueste Aufzeichnung gewählt, auf welcher Seite sie auch steht, und die linke Spalte ist
die aktive: HERUNTERLADEN holt so die neueste Aufzeichnung der Läufe von SERVO, MOTOR und Netzteil. Die neueste ist
das Lauf-Log oder der Bericht mit der höchsten Nummer, wie in LOGS. Nennen beide Einstellungen denselben Ordner,
öffnet die linke Spalte im Stammverzeichnis. Ein Ordner, den es auf der Karte noch nicht gibt, zeigt
`Dieser Ordner ist nicht auf der Karte: Tippe auf AKTUALISIEREN.`, bis AKTUALISIEREN ihn findet. Der Browser merkt sich beide Ordner für seinen Tab, solange dieselbe Karte
im Slot steckt; eine Spalte, in der keine Zeile, keine Seite und kein Ordner angetippt wurde, wählt beim
erneuten Laden der Seite wieder ihre neueste Aufzeichnung. Nach einem Kartenwechsel öffnen beide Spalten wieder an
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
  Enter ist ÖFFNEN. Der erste Tipp auf die Zeile, die die Seite selbst
  gewählt hat, wählt auch sie nur aus.
- AKTUALISIEREN, INFO, HERUNTERLADEN und ÖFFNEN, am Fuß des Fensters,
  wirken auf den gewählten Eintrag der aktiven Spalte. Eine Taste, die abgelehnt würde, ist
  gedimmt, und ein Tipp darauf sagt unter den Tasten, warum.

| Taste | Was sie tut |
|---|---|
| AKTUALISIEREN | fragt den Zustand des Panels neu und liest dann jede Spalte auf der Seite neu, die sie zeigt; jede Auswahl bleibt auf ihrem Eintrag. [AKTUALISIEREN](Screens-bench-de.md#aktualisieren) in FILES liest seine Seiten ebenso und wählt zusätzlich den neuesten Lauf. Eine seitdem getauschte Karte beginnt beide Spalten wieder in den beiden Log-Ordnern |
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

Ein getippter oder hochgeladener Name folgt der Tastatur des Panels ohne die
deutschen Buchstaben: 1 bis 59 Bytes ASCII (American Standard Code for
Information Interchange); Buchstaben, Ziffern, Leerzeichen und Zeichen außer
`" * / : < > ? \ |`; kein Punkt und kein Leerzeichen an einem Ende. Ein Eintrag,
dessen Pfad ein Zeichen außerhalb von ASCII enthält, die deutschen Buchstaben
eingeschlossen, wird nur auf FILES umbenannt, verschoben und gelöscht. Eine
Schreibtaste ist gedimmt, solange das Panel keinen Schreibzugriff annimmt (die
Einstellung, das Halten, SERVO oder MOTOR EIN, ein Lauf), ohne Auswahl,
UMBENENNEN und VERSCHIEBEN auf einem Ordner des Prüfstands, auf den Vermerken
der Servoprogrammierung und auf einer Datei, die der Logger schreibt; ein Tipp
darauf sagt, warum. Mit Schreiben per Browser ZUGANGSCODE und ZUGANGSCODE aus
fragt der erste Schreibzugriff in einem Kasten nach dem Code. CODE SENDEN
schickt ihn an `/code`, ohne die Seite zu verlassen, und der Schreibzugriff, der
gefragt hat, geht noch einmal hinaus. Trifft die Antwort erst nach ABBRECHEN des
Dialogs ein, wird nichts gesendet. Bei einem falschen Code erscheint die Eingabe
erneut.

Der Betrachter zeigt die Datei nur lesend über der Seite: Pfad, Größe,
NUR LESEN, `ZEILE 23 VON 57` für die oberste Zeile, `GEMISCHTE ZEILENENDEN`
für eine Datei mit mehr als einer Art und SCHLIESSEN (oder Escape). Seine
Zeilen sind gefärbt, wie der [Textbetrachter](Screens-bench-de.md#der-textbetrachter) des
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
([der Texteditor](Screens-bench-de.md#der-texteditor)), und die Notiz sagt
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
| `GET /api/status` | JSON (JavaScript Object Notation): Name, Version und Sprache des Panels, `"writes"` `open` oder `closed` mit dem ersten Grund, aus dem ein Schreibzugriff zum Zeitpunkt der Anfrage abgelehnt wird, und seinem Text (`WRITES_OFF`; `ARMED` oder `LOGGING`, solange die Schreibsperre greift; `WRITES_HOLD`; leer, wenn offen) und `"mode"`, die Einstellung (`OPEN`, `CODE`, `HOLD`, `OFF`; bei `CODE` entscheidet der Code jedes Schreibzugriffs), Mount-Nummer, Name, Größe und freie Bytes der Karte, die Grenzen: 48 Einträge je Seite, 1.048.576 Bytes und 65.536 Zeilenenden je Datei, und die Log-Ordner, die SETUP > SD CARD nennt: `"user_logs"` (vorgegeben `USER/LOGS`) und `"auto_logs"` (vorgegeben `BENCH/LOGS`) |
| `GET /api/list?path=P&go=G&key=N&key_dir=D` | JSON: bis zu 48 Einträge des Ordners `P`, Ordner zuerst, dann Namen ohne Rücksicht auf Groß- und Kleinschreibung, wie FILES sie listet. Jeder Eintrag hat Namen, ob er ein Ordner ist, Bytes, Art (`FOLDER`, `RUN`, `REPORT`, `KST`, `PROFILE`, `FAULT`, `CSV`, `JSON`, `TEXT`, `OTHER`), Platz (`FREE`, `FIXED`, `LOCKED`, `FAULT`, `SERVO` für `Servos` und den ID-Ordner eines Servos) und ob der Logger ihn schreibt. Dazu die Mount-Nummer, die Einträge vor der Seite, die Summe des Ordners, die nicht gelisteten Einträge und ob davor und danach eine Seite steht. `G` ist `first` (voreingestellt), `last`, `newest`, `next`, `prev` oder `same`; die letzten drei nennen die Seite über den Eintrag `N` an ihrem Rand, `D` 1 für einen Ordner. `newest` liest die Seite mit dem Lauf-Log oder Bericht der höchsten Nummer und nennt ihn in `"newest"`; ohne einen ist es die erste Seite und `""`. |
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
| `ARMED`, `LOGGING` | 409 | SERVO oder MOTOR wurde eingeschaltet, oder ein Lauf wird aufgezeichnet: Die Karte ist nur lesbar |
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

Das Panel prüft eine ECDSA-Signatur (Elliptic Curve Digital Signature Algorithm)
P-256 über das ganze Image gegen den öffentlichen Release-Schlüssel, der in
seiner Firmware steht ([Sicherheitsrichtlinie](ReleaseSignatures-de.md)). Bis
zum stabilen Release, das die Signatur erzwingt, wird ein Image ohne gültige
Signatur mit dem einen Halten von 2s und dieser Warnung installiert. Ein Build
mit `RCBENCH_SIGN_ENFORCE=1` hält stattdessen nach dem Halten an: PANEL UPDATE
zeigt den Grund und ein zweites Halten von 2s,
`2s HALTEN: TROTZDEM INSTALLIEREN`. Vor dem Ende dieses Haltens wird nichts
geschrieben; ABBRECHEN, STOP, das Einschalten von SERVO oder MOTOR und das
Verlassen des Bildschirms verwerfen das Image.

![Ein Build, der die Signatur erzwingt: das zweite Halten](img/de/panel-update-anyway.png)

Halte `2s HALTEN ZUM INSTALLIEREN` für 2s gedrückt. Die Installation lässt sich
nur am Panel starten. Dafür müssen SERVO, MOTOR, Netzteilausgang und PROG 5V aus
und jeder Aufzeichnungslauf beendet sein. Es darf weder eine Platinenzeichnung
geladen oder gespeichert werden noch ein IOmcu-Update laufen
(`Installation wartet auf das Ende des IOmcu-Updates.`). ABBRECHEN verwirft das
Image.

![Schreiben](img/de/panel-update.png)

Das Halten schaltet zuerst den Funk aus. Dann stoppt die Control-Task seine
Abfragen und hält den Heartbeat absichtlich zurück, sodass der IOmcu
seine Ausgänge im Failsafe hält, wie bei jedem Neustart des Panels.
PANEL UPDATE nimmt den ganzen Bildschirm, ohne Band und ohne STOP: Nichts
kann dahinter eingeschaltet werden. Ein Balken von 64px trägt den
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
werden. Ab 30s nach dem Start genügt die laufende Bildschirmschleife, unabhängig
von den übrigen Bedingungen. Die Bestätigung schreibt otadata und wartet deshalb
auf einen zulässigen Flash-Schreibzeitpunkt. Dafür gelten dieselben Regeln wie
beim Speichern der Einstellungen: nicht, solange SERVO oder MOTOR EIN ist oder
ein Einschalten wartet, nicht bei eingeschaltetem Netzteilausgang oder PROG 5V
und nicht, solange eine Platinenzeichnung abgerufen oder gespeichert wird. Die
Konsole sagt, wie es ausging:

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
`2s HALTEN: LOGIC ANALYSER INSTALLIEREN`. Darunter nennt eine Ablehnung ihren
Grund in 2 Zeilen der Schrift 10 x 20px: ein laufendes Update, SERVO oder MOTOR
EIN, ein Einschalten unterwegs
(`SERVO oder MOTOR schaltet gerade ein. Schalte aus, dann halte wieder.`) oder
kein Logic-Analyser-Image für das Board. Der Hold startet das IOmcu-Update mit
dem Logic-Analyser-Image des Boards, das der IOmcu meldet. Ein IOmcu mit dem
Logic-Analyser-Image wird gegen dieses Image geprüft: Es erscheint kein
Update-Angebot zum normalen Image.

Bei einem IOmcu mit dem generischen Image enthält die linke Spalte auch
RBMOD-CARRIER: die Antwort auf `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?` und
ERNEUT FRAGEN, 408 x 56px, das die Frage über IOMCU öffnet
([Carrier: Die Frage](Carrier-de.md#die-frage)). ERNEUT FRAGEN ist grau,
solange der Prüfstand nicht SICHER und untätig ist, ein STOP gesetzt ist oder
ein Alarm ansteht, mit dem Grund darunter, und solange das Panel die Teile
des Carriers von selbst erkennt.

![IOMCU mit gespeichertem NEIN](img/de/iomcu-carrier.png)

![IOMCU mit dem Logic-Analyser-Image, ein Capture gespeichert](img/de/iomcu-la.png)

Mit dem Logic-Analyser-Image enthält die rechte Spalte von oben nach
unten: den Pin mit `-` und `+`, die Tabs EDGE und RAW 1MHz, AUFNEHMEN und STOP
nebeneinander, AUF KARTE SPEICHERN und unten
`2s HALTEN: ZURÜCK ZUM NORMALEN IMAGE`.

- AUFNEHMEN ist ein Tippen. STOP wirkt beim Drücken, wie jeder Stopp.
- AUF KARTE SPEICHERN ist abgelehnt, solange ein Speichern läuft.
- Solange das Logic-Analyser-Image antwortet, bleiben MOTOR & ESC, SERVO
  und seine Funktionsseiten, OUTPUTS, SUPPLY, RECEIVER und
  BALANCE zu: Ein Tippen auf ihre Kachel zeigt
  `IOmcu läuft mit dem Logic-Analyser-Image. IOMCU unter SETUP schaltet zurück.`
  im Alarmband. Eine davon, die offen ist, wenn das Image
  startet, wechselt zu IOMCU, sobald kein Finger auf dem Panel liegt. Der Modus-Chip im Band zeigt `LA`.
- Das Home-Tag führt zurück zu den Kacheln.

## IOmcu-Update

Enthält der Panel-Build ein IOmcu-Image, bietet er es an, sobald der verbundene
IOmcu einen anderen Build verwendet. Die Prüfung läuft bei jedem
Verbindungsaufbau und vergleicht SHA-256-Digests (Secure Hash Algorithm), keine
Versionsnummern. Ein anderer Build ist ein Angebot: Es öffnet
[Updates](#updates) mit Schritt 2 (IOMCU) als aktuellem Schritt, einmal je
Angebot, auf dem Menü, solange SERVO und MOTOR AUS sind, der Ausgang der
Versorgung und PROG 5V aus, der Funk des Panels ganz aus und keine Installation
eines Panel-Images im Gang. Das Band sagt im selben Frame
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
| SERVO, MOTOR, Netzteilausgang und PROG 5V aus | `IOmcu nutzt einen anderen Build. UPDATES öffnet, wenn SERVO, MOTOR und Netzteil AUS sind.` |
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

Nach dem vollständigen Halten beginnt das Update. Die normale Verbindung zum
IOmcu wird unterbrochen, die Ausgänge sind aus, und der IOmcu und das Panel
lehnen das Einschalten bis zum Ende des Updates ab. Die Fortschrittsanzeige
füllt den Bildschirm. Er hat kein Band und kein STOP, wie der
Bus-Fehler-Bildschirm: hinter ihm können SERVO und MOTOR nicht eingeschaltet
werden. Bis zum Ende des Updates lehnt das Panel auf jedem Bildschirm SERVO EIN
und MOTOR EIN
(`Einschalten gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.`),
NETZTEIL EIN des Netzteils, PROG 5V EIN und den Start einer Programmierung ab,
zum Beispiel mit
`Netzteil bleibt aus: Das IOmcu-Update läuft. Warte, bis es fertig ist.` Das
WLAN startet nicht: WI-FI meldet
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
IOmcu-Images mit; die Images des C6-Funks und der Bluetooth-Geräte sind Dateien
des Release, das das Panel ausführt, und das Halten ihres Schritts holt
sie ([Geräte-Images](#geräte-images)). Ein neueres Panel-Release bringt
neuere Images für jeden späteren Schritt, darum kommt PANEL zuerst. Der C6-Funk kommt vor den
Bluetooth-Geräten: Ihre Übertragung läuft über seinen Bluetooth-LE-Controller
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
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste))
lautet `[UPDATES] [UPDATE ABBRECHEN] [OPTIONEN]`; der mittlere Platz
bleibt leer, außer während der Übertragung eines Geräts. Die Updates und
Neuinstallationen des IOmcu, des C6-Funks und der Bluetooth-Geräte außerhalb der
Reihe stehen auf EINZELNE UPDATES, einer Seite, die die Zeile Einzelne
Updates der OPTIONEN öffnet ([Einzelne Updates](#einzelne-updates)).

| Bedienelement | Wirkung |
| --- | --- |
| `NACH UPDATES SUCHEN` | Fragt GitHub einmal. `ABBRECHEN` auf derselben Taste, solange die Suche läuft. In der Akzentfarbe nur, solange kein Schritt aktuell ist. Grau, solange ein Update des IOmcu, des C6-Funks oder eines Bluetooth-Geräts läuft. |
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
- SERVO, MOTOR, Netzteilausgang und PROG 5V ausgeschaltet und keinen
  offenen Aufzeichnungslauf. Sonst ist die Taste grau, und die Karte sagt
  `WLAN benötigt: SERVO AUS, MOTOR AUS, Netzteilausgang aus.` und
  `Es darf kein Aufzeichnungslauf offen sein.`;
- kein laufendes Update des IOmcu, des C6-Funks oder eines Bluetooth-Geräts und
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

Vom Ende eines C6-Updates bis zum Neustart danach (3.000ms bei ausgeschalteten
Ausgängen, sonst bis dahin) zeigt C6-FUNK `WIRD GEPRÜFT` und ist der aktuelle
Schritt, auch auf der enthaltenen Version: Die letzte Karte erscheint in dieser
Zeit nicht.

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

![Ein Schritt, gesperrt bei SERVO oder MOTOR EIN](img/de/updates-held.png)

Ein Schritt, dessen Sperre der Bediener aufheben kann, ist gesperrt: SERVO oder
MOTOR EIN, ein wartendes Einschalten, der Netzteilausgang oder PROG 5V an, ein
offener Aufzeichnungslauf, WLAN an, eine Platinenzeichnung, die geladen wird,
eine Programmierung, die einen Port hält, eine Panel-Installation. Das
Bedienelement ist grau, die Karte nennt den Grund, und ein Druck auf das
Bedienelement nennt ihn im Meldeband. Ein laufendes Halten endet ohne Auslösen,
wenn sich sein Schritt unter dem Finger ändert: Die Sperre greift, die
Verbindung fällt weg, ein neueres Release kommt herein. Es kehrt mit dem Zustand
nicht zurück.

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

Steht ein Lauf und ist ein Schritt offen, öffnet sich UPDATES einmal je Start
von selbst: im Menü, nach dem Splash, bei SERVO und MOTOR AUS, ohne wartendes
Einschalten, mit Netzteilausgang und PROG 5V aus, ganz ausgeschaltetem Funk des
Panels und ohne laufende Panel-Installation, also unter den Bedingungen, unter
denen ein Angebot des IOmcu es öffnet. UPDATES öffnet einmal, wenn beide fällig
sind: Das Öffnen durch den Lauf kommt im Frame zuerst, das Angebot gilt dort als
gezeigt, und ein in diesem Start schon gezeigtes UPDATES, von Hand oder für ein
Angebot geöffnet, verbraucht das Öffnen des Laufs. Ein Start mit Lauf verbraucht
eine der 2 Öffnungen der Notiz, also öffnet ein Lauf UPDATES bei höchstens 2
Starts, ein Stromausfall dazwischen eingeschlossen.

![Schritt 2 nach dem Neustart des Panels](img/de/updates-run-iomcu.png)

Solange eine Bedingung das Öffnen zurückhält, nennt das Meldeband sie
einmal, und wieder, wenn sich der Grund ändert:

| Band | Bedingung |
| --- | --- |
| `Update-Lauf: UPDATES öffnet, wenn SERVO, MOTOR und alle Versorgungen AUS sind.` | SERVO oder MOTOR EIN, ein wartendes Einschalten, oder Netzteilausgang oder PROG 5V an oder im Einschalten |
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
  Bluetooth-Geräte veröffentlicht hat: Vorher gilt jedes Gerät als nicht
  gebunden. Dieses Ende kommt vor dem Öffnen: Ein Start, der keinen
  offenen Schritt findet, beendet den Lauf, ohne UPDATES zu öffnen, etwa
  nach einer Neuinstallation des C6 mit allen Schritten aktuell.

Das Löschen ist ein Schreiben in den Flash, und ein Schreiben in den Flash hält
beide Kerne an, darunter die Steuer-Task mit Heartbeat und STOP. Ein Lauf, der
endet, während SERVO oder MOTOR EIN ist, ein Einschalten wartet oder ein
Netzteilausgang an ist oder angeht, behält seine Notiz, bis SERVO, MOTOR und die
Ausgänge aus sind.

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
Bluetooth-Geräte.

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
| `WLAN ausgeschaltet: SERVO oder MOTOR ist EIN.`, `...: Eine Versorgung ging an.`, `...: Aufzeichnungslauf gestartet.`, `...: STOP.` | Die Suche endete deshalb. |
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
des IOmcu, des C6-Funks oder eines Bluetooth-Geräts. Die Seite öffnet über die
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
| `Das Update benötigt: SERVO AUS, MOTOR AUS, Netzteilausgang aus.` | SERVO oder MOTOR EIN, ein wartendes Einschalten, oder Netzteilausgang oder PROG 5V ist an oder schaltet ein. Die Zeile nennt, was an ist: `Netzteilausgang`, `PROG 5V` oder `Netzteilausgang und PROG 5V`. |
| `Wartet, bis das WLAN des Panels aus ist.` | Eine Suche, ein Download oder der Bildschirm WI-FI hat den Funk an, oder er schaltet noch ab. |
| `Wartet: Die Installation der Panel-Firmware läuft.` | Eine Panel-Installation ist im Gang. |
| `Ausgänge bleiben aus. Einschalten ist bis zum Ende des Updates gesperrt.` | Das Halten startet das Update. Bei einem älteren Image lautet die Zeile `Die Firmware auf diesem Panel ist älter.` in der Warnfarbe, bei gleicher Versionsnummer `Gleiche Versionsnummer, aber ein anderer Build.` |

Die Bedingungen sind die von Schritt 2 und vom Öffnen durch ein Angebot:
ein anderer Build, SERVO, MOTOR, Netzteilausgang und PROG 5V aus, der Funk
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
| `Das Halten lädt zuerst rcbench-dial-0.24.2-rc5.bin von GitHub.` | GitHub: der Normalfall mit gespeichertem Heimnetz. |
| `Das Halten liest BENCH/UPDATES/rcbench-dial-0.24.2-rc5.bin von der SD-Karte.` | Die SD-Karte, Ordner `BENCH/UPDATES`: nach einem fehlgeschlagenen Download, und immer ohne Heimnetz. Das Bedienelement zeigt `2s HALTEN: UPDATE VON DER SD-KARTE`. Ein fehlgeschlagenes Lesen der Karte schickt das nächste Halten wieder zu GitHub. |
| `rcbench-dial-0.24.2-rc5.bin ist geladen und geprüft.` | Der Speicher: Ein früheres Halten hat es geholt. Es bleibt im PSRAM (pseudo-statischer Arbeitsspeicher), bis das Panel neu startet. |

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
([Signaturen der Releases](ReleaseSignatures-de.md)): Der Download holt `<Datei>.sig` neben der
Datei, und das Lesen der Karte nimmt `<Datei>.sig` neben der Datei in
`BENCH/UPDATES`. Eine fehlende `.sig` ist keine Signatur; eine außerhalb
von 8 bis 72 Bytes, oder eine, die sich mit dem Release-Schlüssel nicht
bestätigen lässt, passt nicht. Solange der Build warnt
(`RCBENCH_SIGN_ENFORCE` 0, jeder Build bis zum stabilen Release, das sie
erzwingt), wird ein solches Image behalten und gesendet: Das Band sagt
`rcbench-dial-0.24.2-rc5.bin ist nicht vom rcbench-Release-Schlüssel
signiert.`, und die Karte des Schritts zeigt `rcbench-dial-0.24.2-rc5.bin:
nicht vom rcbench-Release-Schlüssel signiert. Nicht deine? Lade das Release.` oder `Signatur falsch: Lade das Release.` in der Warnfarbe.
Ein Build, der sie erzwingt, lehnt das Image mit `V07` ab.

Das Bedienelement zeigt, was läuft: `DOWNLOAD 43%`, `DATEI WIRD GEPRÜFT`,
`SD-KARTE WIRD GELESEN`. UPDATE ABBRECHEN während des Downloads, des
Lesens der Karte oder der Prüfung eines Bluetooth-Geräts verwirft das Update,
das das Halten angefordert hat, und beendet den Download; ein Image, das
danach noch besteht, bleibt für das nächste Halten im Speicher. Hat das Image bestanden, startet das Update, das das Halten
angefordert hat, von selbst, wenn sein Gate offen ist; es wartet bis zu
20.000ms, bis der Funk nach dem Download aus ist, und das Panel beendet
dafür die Zeitabfrage des Funks. Bis zum Start zeigen Zeile und Schritt
das Update als laufend: kein SCHRITT ÜBERSPRINGEN und kein anderes
Halten; auf dem Schritt eines Bluetooth-Geräts verwirft UPDATE ABBRECHEN den
Start. Jedes andere geschlossene Gate verwirft
den Start: Das Band nennt den Grund, und das nächste Halten startet das
Update aus dem Image im Speicher.

Ein Download braucht, was eine Suche braucht: ein Heimnetz, SERVO und MOTOR AUS
ohne wartendes Einschalten, Netzteilausgang und PROG 5V aus, keinen Log-Lauf,
kein anderes Update und keine Panel-Installation. Solange SERVO oder MOTOR EIN
ist, startet kein Download: Das Halten des Schritts ist grau, und ein Druck
nennt den Grund im Band. SERVO oder MOTOR EIN, das Netzteil, ein Log-Lauf, STOP
oder das Öffnen von WI-FI beenden einen laufenden Download. Kein Ausgang ändert
seinen Zustand wegen eines Downloads, eines Lesens der Karte oder einer Prüfung.
Es ist immer nur ein Image unterwegs.

![Der Schritt des Dial nach einem fehlgeschlagenen Download: Das Halten liest die SD-Karte](img/de/updates-step-dial-card.png)

Ein fehlgeschlagener Versuch steht in der Warnfarbe auf der Karte des
Schritts, mit einem Code aus einem Buchstaben und zwei Ziffern; der Schritt
zeigt `FEHLGESCHLAGEN`, und sein Halten ist der neue Versuch von der
nächsten Stelle:

| Zeile | Codes |
| --- | --- |
| `Download fehlgeschlagen (D10): Keine Verbindung zu GitHub.` | `D` und das Ergebnis des Downloads, in den Worten des eigenen Downloads des Panels ([Der Download](#der-download)): `D04` kein Heimnetz gespeichert, `D05` das Gate, `D06` von außen beendet (SERVO oder MOTOR EIN, Netzteil, Log-Lauf, STOP, WI-FI, UPDATE ABBRECHEN), `D07` das Verbinden schlug fehl, `D08` der Funk kam nicht hoch, `D09` die 180s sind abgelaufen, `D10` keine Verbindung, `D11` ein HTTP-Status abgelehnt, `D12` eine Antwort außer Form, `D13` `SHA256SUMS` fehlt oder ohne Zeile der Datei, `D14` der SHA-256 weicht von `SHA256SUMS` ab, `D16` kein Speicher |
| `SD-Karte fehlgeschlagen (S02): BENCH/UPDATES/rcbench-dial-0.24.2-rc5.bin fehlt auf der SD-Karte.` | `S01` keine Karte, `S02` keine solche Datei, `S03` das Lesen schlug fehl, `S04` leer oder größer als die Bytes des Schritts, `S05` kein Speicher, `S06` die `SHA256SUMS` der Karte ist außer Form oder nennt die Datei zweimal |
| `Prüfung fehlgeschlagen (V05): Die Datei hat Version 0.23.18, dieses Release 0.24.2-rc5.` | `V01` leer oder größer als die Bytes, `V02` der SHA-256 weicht von der `SHA256SUMS` der Karte ab, `V03` keine Anwendung für Chip und Projekt des Geräts, oder ihr eigener SHA-256 weicht ab, `V04` die Rolle eines anderen Geräts, `V05` eine andere Version, `V07` keine gültige Release-Signatur in einem Build, der sie erzwingt |

Die Konsole nennt jeden Schritt:

    I (…) devimg: rcbench-dial-0.24.2-rc5.bin: download of v0.24.2-rc5's file, job 3
    I (…) devimg: rcbench-dial-0.24.2-rc5.bin: 850816 bytes, SHA-256 as SHA256SUMS; checking
    I (…) devimg: rcbench-dial-0.24.2-rc5.bin: 0.24.2-rc5 850816 bytes, SHA-256 1a2b3c4d, from GitHub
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
  die es nennt ([Signaturen der Releases](ReleaseSignatures-de.md)).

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
| `Für das C6-Update müssen SERVO und MOTOR AUS sein.` | SERVO oder MOTOR EIN, oder ein Einschalten wartet. |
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
| `C6-Funk aktualisiert. Neustart, sobald alle Ausgänge aus sind.` | Das Update endete erfolgreich, und der Neustart des Panels steht an: frühestens 3s nach dem Ende, und nur bei SERVO und MOTOR AUS mit allen Ausgängen aus. |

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
| `C6-Funk auf 2.13.0 aktualisiert. Neustart, sobald alle Ausgänge aus sind.` | Der Neustart wartet: SERVO oder MOTOR ist EIN, ein Ausgang ist an oder eine Programmierung belegt einen Port ([Der ESP32-C6-Funk](C6-de.md)). |
| `Der C6-Funk nimmt kein Update über SDIO an. Flashe ihn über Header H4.` | Der Beginn-Aufruf ist fehlgeschlagen oder abgelaufen: die Firmware des C6 hat kein Update über SDIO ([Der Funk über den ESP32-C6: Wiederherstellung über Header H4](C6-de.md#wiederherstellung-über-header-h4)). |
| `Der C6-Funk antwortet nicht, WLAN ist aus. Starte das Panel neu.` | Die Verbindung zum C6 ist ausgefallen. |
| `C6-Update abgebrochen: <Grund>. Vorherige Firmware läuft.` | Ein Schreiben, die Prüfung im C6 oder das Aktivieren ist fehlgeschlagen (`Schreiben gescheitert, neu versuchen`, `kam beschädigt an, neu versuchen`, `startete nicht, neu versuchen`), oder ein Schritt blieb über seine Grenze ohne Antwort (`keine Antwort`). |

Vom Start des Updates bis zum Neustart wird das Einschalten mit
`Einschalten gesperrt: Das C6-Funk-Update läuft. Warte, bis es fertig ist.`
abgelehnt, NETZTEIL EIN von SUPPLY mit
`Netzteil bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.`, PROG
5V EIN mit
`PROG 5V bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` und
der Start einer Programmierung mit
`Programmierung nicht gestartet: Das C6-Funk-Update läuft. Warte, bis es fertig ist.`.
Das WLAN startet nicht, und Installation des Panels, GitHub-Prüfung und
IOmcu-Update warten.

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
| `Für das Geräte-Update müssen SERVO und MOTOR AUS sein.` | SERVO oder MOTOR EIN, oder ein Einschalten wartet. |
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
| `SERVO/MOTOR EIN: erst ausschalten` | SERVO oder MOTOR EIN, oder ein Einschalten wartete, als das Update starten sollte |
| `Image für ein anderes Gerät` | das Dial hat die Art abgelehnt |
| `Image zu groß, Update über USB` | das Dial hat die Größe abgelehnt |
| `es läuft schon diese Version` | das Dial läuft mit der Version, und das Halten war keine Neuinstallation |
| `nicht in 30s angenommen, nochmal` | kein Druck am Dial |
| `dort abgelehnt: halte sonst neu` | das Halten von 1s am Dial |
| `beschädigt angekommen, nochmal` | der SHA-256 dessen, was das Dial geschrieben hat, weicht ab |
| `sein Flash versagte, neu versuchen` | der Slot des Dial ließ sich nicht öffnen, nicht beschreiben oder nicht zum Boot-Slot machen |
| `Image abgelehnt, Update über USB` | die Image-Prüfung von ESP-IDF auf dem Dial hat es abgelehnt |
| `Fehler 6` | ein anderer Code des Dial, etwa 6 für ein Schreiben außer der Reihe ([protocols/bleota](https://github.com/subtilitas/rcbench/blob/main/protocols/bleota/README.md)) |

Während das Update läuft, wird das Einschalten mit
`Einschalten gesperrt: Ein Funkgerät wird aktualisiert. Warte, bis es fertig ist.`
abgelehnt, und das Update des C6 wartet. NETZTEIL EIN des Netzteils, PROG 5V EIN
und der Start einer Programmierung werden mit einem Alarm abgelehnt, der das
Update nennt, zum Beispiel
`Netzteil bleibt aus: Das Dial-Update läuft. Warte, bis es fertig ist.`.
Download und Installation der Panel-Firmware warten ebenfalls, mit
`Wartet auf das Ende des Funkgeräte-Updates.`: Ihr Neustart würde die
Übertragung abbrechen, und das Gerät verwirft ein halbes Image. Der Knopf
steuert das Panel vom Halten an nicht, bis sich sein Link wieder verbindet;
diese Lücke ist kein Verlustfehler. Die Dauer der Übertragung ist nicht
gemessen.

### Die Sensormodule

Die Zeilen LEISTUNGSMODUL-FIRMWARE und AUSWUCHTMODUL-FIRMWARE zeigen die
Firmware eines Moduls: `Modul: 0.23.18. Release: 0.24.2-rc5.`, die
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

Die Zeilen des Alarmbands nennen das Modul: `Leistungsmodul auf 0.24.2-rc5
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

Mit Erinnerung beim Start an und einem gespeicherten Heimnetz sucht das Panel
einmal nach jedem Start. Die Suche wartet auf einen Moment, den der Prüfstand
erlaubt: Splash vorbei, SERVO und MOTOR AUS, Netzteilausgang und PROG 5V aus,
kein offener Aufzeichnungslauf, WI-FI geschlossen und kein Update des IOmcu
angeboten oder im Gang. Sind diese Bedingungen in den ersten 10min nach dem
Start nicht erfüllt, entfällt die Suche für diesen Start.

Findet die Suche ein neueres Release, erscheint die Erinnerung im Menü
(OVERVIEW). Sie wartet, solange SERVO oder MOTOR EIN ist, ein Einschalten
angefordert ist, der Netzteilausgang oder PROG 5V eingeschaltet ist oder das
IOmcu-Update angeboten wird oder läuft. Sobald diese Hindernisse entfallen und
das Menü zu sehen ist, öffnet sie sich.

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

ABBRECHEN beendet den Download. Er endet auch bei STOP, beim Einschalten von
SERVO oder MOTOR, beim Einschalten des Netzteilausgangs oder von PROG 5V, beim
Beginn eines Aufzeichnungslaufs, beim Laden einer Platinenzeichnung oder 180s
nach dem Halten. Der laufende Build bleibt erhalten. SCHLIESSEN führt zu UPDATES
zurück oder zum Menü, wenn die Installation aus der Erinnerung gestartet wurde.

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

Auf OUTPUTS meldest du an, was an J2 steckt: ein Servo oder ein Motorregler.
Ohne Anmeldung bekommt der Platz kein Signal. J1 brauchst du nicht anzumelden.
Servo und Motor müssen dafür ausgeschaltet sein.

Wähle zuerst als Protokoll die Signalart: SERVO PWM für ein Servo, MOTOR PWM
oder eine Zeile mit DSHOT für einen Motorregler. Tippe dann auf den Platz, zum
Beispiel J2-1. Die RCbench merkt sich das auch nach dem Ausschalten. Weiter
geht es mit dem [ersten Servo](FirstServo-de.md#beispiel-ein-servo-bewegen)
oder mit [Motor & ESC](Screens-bench-de.md#motor--esc).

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
von 10us (Leerlaufpuls 800 bis 1600us, Vollgaspuls 1400 bis 2400us). Die beiden
Einstellungen gelten ausschließlich für als Motor gebundene Kanäle: ein
SERVO-PWM-Kanal behält 1000 bis 2000us oder den Bereich, den der
SERVO-Bildschirm für das dort gewählte Servo sendet. Eine Änderung erreicht den
IOmcu 300ms nach der letzten Eingabe, solange MOTOR AUS ist; eine Änderung bei
MOTOR EIN wartet auf das Ausschalten. Nach dem Verbindungsaufbau erhält der
IOmcu beide Einstellungen, bevor er Ausgänge ansteuert. Ist das Panel bereits
eingeschaltet, bleibt der IOmcu bis dahin aus. Ein Leerlaufpuls, der nicht
mindestens 100us unter dem Vollgaspuls liegt, wird nicht gesendet, und das Band
zeigt
`Nicht gesendet: Leerlaufpuls weniger als 100us unter Vollgaspuls. Senke Leerlaufpuls.`.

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
| SERVO PWM | der Servopuls aus dem PWM-Generator, solange SERVO EIN ist und PORT-PWM auf dem Port des Testers EIN ist; sonst low | ein PWM-Pin, auf keinem Slice eines PWM-Ausgangs und auf keinem Compare-Register eines anderen SERVO-PWM-Ports |
| KEINE | ein Eingang mit seinem Pull-down; kein Puls | jeder freie Pin der Stiftleiste |
| DSHOT150, DSHOT300, DSHOT600 | einfaches DShot mit 150, 300 oder 600kbit/s, ein Frame alle 1ms, solange MOTOR EIN ist; sonst kein Frame. MOTOR & ESC treibt ihn ([ZIEL](Screens-bench-de.md#ziel-nennt-das-protokoll-und-die-pins)) | jeder freie Pin der Stiftleiste, den ein PIO-Block erreicht; keine Slice-Regel |

Port 1 beginnt als SERVO PWM auf GPIO 13, die Ports 2 bis 4 als KEINE ohne Pin.
Der IOmcu hält Pin und Funktion jedes Ports in seinem Flash mit der Bindung der
Ausgänge, sie gehören also zur Platine, nicht zum Panel. Ein Tipp auf FUNKTION
oder eine Taste der Platinenansicht fordert eine Änderung an. Das Panel schreibt
sie bei ruhendem Prüfstand: SERVO und MOTOR AUS, kein Test, kein Sweep und keine
Sitzung der Servoprogrammierung. Die gelbe Zeile zeigt den Zustand der
Anforderung: `DER IOMCU NAHM ES NICHT AN: TIPPE NEU ODER WÄHLE ANDERS`,
`IOMCU VERLOREN, NICHTS GESCHRIEBEN: PRÜFE DAS CAN-KABEL` oder was sie aufhält:
`WARTET, BIS SERVO UND MOTOR AUS SIND`, `WARTET: BEENDE SERVOTEST ODER SWEEP`,
`WARTET: VERLASSE ZUERST KST AUF SERVO`,
`WARTET: VERLASSE ZUERST HITEC AUF SERVO`,
`WARTET: VERLASSE ZUERST DIE ESC-PROGRAMMIERUNG` oder
`WARTET, BIS DIE PORTS AUSGELESEN SIND`.
`WARTET: SCHALTE AUS, BEENDE TEST, SWEEP UND PROGRAMMIERUNG` steht höchstens
einen Steuerungsdurchlauf lang, bis das Panel die Anforderung geprüft hat. Ist
der Port das Ziel des Testers, wird er für den Schreibzugriff freigegeben: Sein
Puls endet, das Ziel wechselt zu den Ausgängen. Danach übernimmt der Tester den
Port erneut.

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
| `GESPERRT: SCHALTE AUS ODER WARTE, BIS TEST ODER SWEEP ENDET` | SERVO oder MOTOR EIN, oder ein Test oder Sweep läuft |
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
| `ABGELEHNT` | der IOmcu hat geantwortet und abgelehnt: ein Pin, den er nicht binden kann, eine Änderung bei SERVO oder MOTOR EIN oder eine Pulsrate, die er nicht zurücksetzen konnte |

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

- Das Raster hat vier Zellen: J2-1 bis J2-4 auf GPIO 1, 2, 4 und 5,
  J2 Positionen 1 bis 4, oben der Name, darunter der GPIO. Ein Tipp gibt
  dem Ausgang das gewählte Protokoll. Die zugeordneten Ausgänge belegen
  Slots und Kanäle in der Reihenfolge J2-4 bis J2-1, ein nicht
  zugeordneter Ausgang belegt keinen: ist nur J2-3 zugeordnet, ist J2-3
  Kanal 0.
- Rechts vom Raster stehen J2 und J1, wie die untere Wand des Gehäuses sie
  zeigt ([Die Ports neben einem Pin](#die-ports-neben-einem-pin)).
- Ein Protokoll belegt höchstens die 4 Ausgänge: `SERVO PWM BELEGT 4 PINS`.
- J2-3 und J2-4 sind PWM-Slice 2 und teilen eine Framerate. Ein
  Flächenprotokoll und ein Gasprotokoll auf beiden zusammen werden
  abgelehnt. Die Zelle zeigt `SLICE VON J2-3`, ein Tipp darauf
  `J2-4 GPIO 5: GLEICHER PWM-SLICE WIE J2-3 GPIO 4`. DShot läuft auf
  einer Zustandsmaschine des PIO (Programmable Input/Output) und wird
  neben beiden angeboten.
- Die Zeile unter dem Protokoll zählt gegen 4.
- Ein Tippen auf einen Ausgang, den ein anderes Protokoll hält, fragt nach dem
  Verschieben, auf einer Karte über den Spalten 2 und 3; die Karte nennt den
  Ausgang, `DIE LEITUNG AN J2-3 BEKOMMT AB DEM NÄCHSTEN EINSCHALTEN DSHOT300.`.
  Ein Verschieben, das die Regel für Slice 2 bricht, wird mit der Zeile oben
  abgelehnt.

![J2-3 von SERVO PWM unter DSHOT300 angetippt](img/de/outputs-rbmod-take.png)

![Die Empfängerliste an einem Servo-Ausgang](img/de/outputs-rbmod-rx.png)

In der Übersicht (Protokoll AUS) öffnet ein Tipp auf einen Servo-PWM-Ausgang die
Liste `J2-2 VOM EMPFÄNGER` unter seiner Zelle: K 1 bis K 16 in 4 Zeilen zu je 4,
und UMKEHREN und ENTFERNEN in einer Zeile halber Breite, jede mindestens 48px
hoch. Ein Tipp ordnet den Bankkanal des Ausgangs diesem Empfängerkanal zu und
schließt die Liste; UMKEHREN dreht einen zugeordneten Eintrag (die 1000us bis
2000us des Empfängers, gespiegelt über die Grenzen des Ausgangs); ENTFERNEN gibt
den Ausgang an den Prüfstand zurück. Die belegte Zelle zeigt `RX K5` oder
`RX K5 R` in ihrer Unterzeile. Ein Druck neben der Liste schließt sie. Bei SERVO
oder MOTOR EIN sind die Zeilen gedimmt und nehmen keinen Druck, und der Titel
lautet `SERVO EIN: ZUM ÄNDERN ERST AUS`; ein Einschalten zwischen Drücken und
Loslassen einer Zeile schreibt nichts. Ein Tipp innerhalb von 400ms nach dem
Schließen der Liste wird verbraucht. Von hier aus werden die ersten 8 Bankkanäle
zugeordnet, die der ersten OUTPUTS-Seite. Die Liste und ROHDATEN nennen einen
Ausgang nach dem Pin, der ihn trägt (`J2-2` auf dem Carrier, `GPIO 5` auf einem
anderen Board); ein Bankkanal, den kein gebundener Pin trägt, heißt `OUT06`. Ein
Gas-Pin (MOTOR PWM), ein DShot- und ein PPM-Pin öffnen keine Liste. Die
Boardansicht hat keine Liste; dort wird die Zuordnung auf dem Reiter ZUORDNEN
von RECEIVER bearbeitet, der auf jedem Board dieselbe Liste öffnet
([Receiver](Screens-bench-de.md#durchleitung-auf-die-pwm-ausgänge)). Die
Zuordnung steht in den Einstellungen `rxp_map0` bis `rxp_map15`, je Bankkanal
eine (0 = Prüfstand, Bits 0 bis 7 der Empfängerkanal, Bit 8 umgekehrt) und
bleibt nach einem Neustart (jede Änderung fordert ein Speichern der
Einstellungen an, und jeder Weg, der die Einstellungen ändert, auch
Einstellungen laden und ein Verwerfen nach einem fehlgeschlagenen Speichern,
meldet den Eintrag an den IOmcu; die Zuordnungs-Einstellungen sind bei SERVO
oder MOTOR EIN gesperrt, Einstellungen laden führt sie dann als gesperrt auf und
lässt sie); der Schalter auf RECEIVER nicht (beim Start immer AUS). Die
Einstellungen `rxp_out0` bis `rxp_out15` halten dieselben Einträge mit dem GPIO
ihres Ausgangs, je Ausgang eine (GPIO in Bits 9 bis 14, der Eintrag in Bits 0
bis 8). Nach einem Start, einem Stromausfall, dem Laden von Einstellungen oder
einem Verwerfen legt das Panel die Zuordnung daraus für die Belegung an, die der
IOmcu meldet: Ein Ausgang behält seinen Empfängerkanal, was auch sonst belegt
ist, und der Eintrag eines Ausgangs ohne Servo-PWM verlässt die Zuordnung mit
der Meldung im Band. `rxp_sum` und `rxp_sum_end`, die Summe von `rxp_map0` bis
`rxp_map15` vor und hinter ihnen, zeigen dem Panel, ob ein älteres Image die
Zuordnung danach geändert hat; dann gelten die Kanäle in `rxp_map0` bis
`rxp_map15` bei der Belegung, die der IOmcu meldet. Einstellungen und Dateien
eines älteren Images haben nur diese Kanäle: Prüfe ZUORDNEN, wenn du eine solche
Datei bei einer anderen Belegung lädst als der, mit der sie gespeichert wurde.

![Ein Eintrag PROG-PORT auf dem Carrier](img/de/outputs-rbmod-port.png)

- Der Eintrag eines Programmierports heißt `J1-1 PROG-PORT` bis `J1-4 PROG-PORT` und nennt seinen Pin, `J1-4 AUF GPIO 0`. PIN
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
- Für die Auswahl gelten dieselben Sperren wie für SERVO ZIEL: SERVO oder MOTOR
  EIN, ein angefordertes Einschalten, ein laufender Test, Sweep oder
  Endlagenlauf sowie ein von der Programmierung belegter Port. Der Hinweis
  darunter nennt den Grund:
  `GESPERRT: SCHALTE AUS ODER WARTE, BIS TEST ODER SWEEP ENDET` oder
  `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST`.
- J1-4 (GPIO 0; bei V1 ist das J1-3) teilt PWM-Slice 0 mit J2-1 (GPIO 1). Solange J2-1
  einen PWM-Ausgang trägt, wird J1-4 nicht angeboten, und die Zeile
  lautet `J1-4 TEILT PWM-SLICE 0 MIT J2-1 (GPIO 1)`. Die Bindungen von J2-1 bis J2-4 werden für einen Programmierport nicht
  geändert. Ein PWM-Protokoll auf J2-1 setzt J1-4 auf FUNC NONE zurück.
- Die Ports nutzen die festen 5V von M7, geschaltet über GPIO 21. PORT-PWM EIN
  wird bei ausgeschaltetem PROG 5V angenommen. Das Feld PROG 5V liegt auf
  SUPPLY, nicht hier. Auf SERVO schalten SERVO EIN und SERVO EIN + START die 5V
  ein, und das Verlassen von SERVO schaltet ein dort eingeschaltetes PROG 5V
  aus. Die Zeile lautet dann
  `PORT-PWM EIN: SERVO EIN SCHALTET PROG 5V UND SIGNAL EIN`, und es geht kein
  Puls hinaus, bis PROG 5V an ist. Der Puls endet, wenn PROG 5V ausgeht.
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
| das Modulsignal EIN ist oder die Einschaltkarte des Moduls wartet | `MODULSIGNAL IST EIN: SCHALTE ES ERST AUS, DANN ORDNE ZU` |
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
STOP wird gesetzt, an beiden IOmcus enden die Pulse, und jeder Ausgang schaltet ab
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
Blöcken zu 62 Bytes geholt, in einem Abschnitt von 15ms je Abfrage von 50ms. Wie
lange das auf einem Prüfstand dauert, ist nicht gemessen. Das Panel behält sie
in seinem Flash mit Länge, CRC (zyklische Redundanzprüfung) und Hash der
Zeichnung und zeigt die behaltene Kopie nur, solange der IOmcu dieselben drei
meldet; nach einem Flashen mit einer anderen Zeichnung wird diese erneut
abgerufen. Das Schreiben in den Flash wartet auf SERVO, MOTOR und Netzteil AUS
und hält zwischen zwei Sektoren von 4kB an, wenn SERVO, MOTOR oder das Netzteil
eingeschaltet wird
([Sicherheit](Safety-de.md#verhaltensweisen-die-absicht-sind)). Ohne Zeichnung
oder bei unvollständiger Übertragung wird die Platine aus ihrer Form gezeichnet.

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
| die Leitung, in Bernstein | 10 x 20 | `DIE LEITUNG AN PAD 10 BEKOMMT AB DEM NÄCHSTEN EINSCHALTEN SERVO PWM.`; der Carrier nennt seinen Ausgang, `J2-1`; eine Platine ohne Pad-Nummern den GPIO |
| PIN VERSCHIEBEN, ABBRECHEN | 12 x 24 | 240 x 56px nebeneinander auf der Karte der Platine; volle Breite und übereinander, ABBRECHEN unten, auf der Karte des Rasters |

Der Text endet 6px über den Tasten. Wo 10 x 20 darüber hinausläuft, gehen
Rolle und Leitung auf 8 x 16, danach jede Zeile. Der schwierigste deutsche
Fall, DSHOT600 BIDIR gibt GPIO 28 an SERVO PWM ab, zeichnet Rolle und
Leitung auf der Karte der Platine in 8 x 16 (`test_pin_take`).

![Der letzte Pin von SERVO PWM unter DSHOT600 BIDIR angetippt](img/de/outputs-take-last.png)

PIN VERSCHIEBEN ist ein Tippen, kein Halten: das Verschieben schaltet nichts
ein, und SERVO EIN oder MOTOR EIN, das das neue Signal treibt, ist ein Halten.
PIN VERSCHIEBEN prüft das Verschieben noch einmal an der Bindung zum Zeitpunkt
des Tippens. Sind Pin, Halter, Protokoll und Platine dieselben und gilt das
Verschieben noch, schreibt es die Bindung einmal, über denselben Weg wie ein
Anhaken: der Pin verlässt seinen Halter und kommt zum gewählten Protokoll.
Kanäle folgen den Pins, also bleibt jede Kanalnummer; nur Treiber und Rate des
verschobenen Slots und die Rolle seines Kanals wechseln. Ein PPM-Pin, der
wechselt, gibt 7 seiner 8 Kanäle frei. Den Pin zurückzunehmen stellt die Bindung
Bit für Bit wieder her: das Verschieben zurück ist das Rückgängigmachen, eine
Taste UNDO gibt es nicht. Jedes Schreiben einer Bindung setzt jeden PWM-Slot auf
seine eigene Rate zurück, 50Hz für ein Servo, auch dieses; das Verschieben
zurück stellt keine auf SERVO gesetzte Framerate wieder her.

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

Der IOmcu lehnt jede Slot-Änderung an einer eingeschalteten Bank ab und ein
Schreiben der Bindung, solange die ESC-Draht-Sitzung die Versorgung hält:
LETZTER SCHREIBVORGANG zeigt `ABGELEHNT`, und das Zurücklesen zeigt den
Pin bei seinem Halter. Wer MOTOR & ESC oder SERVO für OUTPUTS verlässt,
schaltet den Motor oder das Servo aus.

Ab dem nächsten Einschalten bekommt die Leitung am verschobenen Pin das neue
Signal. Ein dort gelassener ESC bekommt bei SERVO EIN die 1500us-Mitte von SERVO
PWM; ein dort gelassenes Servo bekommt bei MOTOR EIN DShot-Frames oder den
Idle-Puls von MOTOR PWM. Was ein ESC mit 1500us beim Einschalten macht, ist
nicht gemessen, ebenso wenig, was ein Servo mit DShot-Frames macht.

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
| `J2-4 GPIO 5: GLEICHER PWM-SLICE WIE J2-3 GPIO 4` | die Regel für Slice 2 des Carriers |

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

Das Laden der Bindung konfiguriert die Ausgänge, aktiviert sie jedoch nicht:
Jeder Treiber ist daran gebunden, dass die Rolle seines Pins eingeschaltet ist,
was der IOmcu nur gewährt, solange das Register zum Einschalten diese Rolle
nennt, der Link nicht im Failsafe ist und der Heartbeat vertraut wird. Eine
wiederhergestellte Bindung belegt also ihre Pins und hält sie im Idle, bis
jemand einschaltet. Kanalbefehle werden nicht wiederhergestellt. Die
Konfiguration bleibt über ein Aus- und Einschalten erhalten, die Gasstellung
nicht.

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
Positionen 1 bis 4 von links nach rechts.

| Teil | Enthält | Jede Karte |
| --- | --- | --- |
| J2, `SERVOAUSGÄNGE` | Positionen 1 bis 4: J2-1, J2-2, J2-3, J2-4 | die Position, die Rolle, ihr GPIO und das auf dem Ausgang gebundene Protokoll, `AUS` für keines, `NICHT AUSGELESEN`, bis die Bindung dieses Boards gelesen ist; unter den Positionen 1 und 2 nennt eine rote Klammer VCC_SERVOPORT_A, unter 3 und 4 VCC_SERVOPORT_B |
| J1, `PROGRAMMIERPORTS` | Positionen 1 bis 4: J1-1, J1-2, J1-3, J1-4 | dasselbe, `PROGRAMMIERUNG`; eine Klammer unter allen vier nennt VCC_PROGPORT |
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
| mit BUSY abgelehnt | die geltende Version | `NICHT GEÄNDERT: SCHALTE ALLES AUS, PORTS FREI, WARTE AUF UPDATES`, gelb |
| aus einem anderen Grund abgelehnt oder keine Antwort | die geltende Version | `NICHT GEÄNDERT, DER IOMCU LEHNTE AB: TIPPE NEU` oder `NICHT GEÄNDERT, IOMCU SCHWEIGT: PRÜFE DAS CAN-KABEL, TIPPE NEU`, gelb; die letzte bleibt bis zum nächsten Tipp oder bis die verlangte Version ausgelesen ist |
| keine Version ausgelesen: keine Verbindung oder das Logic-Analyser-Image | die vom Panel gemerkte Version, gedimmt | `DAS IST DIE NOTIZ DES PANELS: PRÜFE DIE VERBINDUNG ZUM IOMCU`, gelb |
| ein IOmcu vor Protokoll 4.61 | V2, gedimmt | `DIESER IOMCU MERKT KEINE CARRIER-VERSION: AKTUALISIERE IHN (4.61)`, gelb |

Das Segment, die Karten und die Wand zeigen die Version, die aus dem IOmcu
ausgelesen ist. Bei V1 nennen die Karten von J1 an den Positionen 1 bis 4 GPIO
14, 13, 0 und 15. Das Segment ist grau, und ein Tipp auf die andere Version
nennt den Grund im Band:

| Bedingung | Text |
| --- | --- |
| SERVO, MOTOR oder eine Versorgung an, oder eines davon unterwegs | `Die Carrier-Version wechselt nur, wenn alles aus ist: Schalte SERVO, MOTOR und alle Versorgungen aus.` |
| ein IOmcu vor Protokoll 4.61 | `Die Carrier-Version braucht einen IOmcu ab Protokoll 4.61. Aktualisiere ihn in UPDATES.` |
| keine Verbindung oder das Logic-Analyser-Image | `Die Carrier-Version steht im IOmcu, und er antwortet nicht: Prüfe das CAN-Kabel.` |

Was ein Wechsel mit den gespeicherten Portnummern macht:
[Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2).

![LAYOUT auf einem V1-Carrier](img/de/layout-rbmod-v1.png)

#### Die Ports neben einem Pin

Auf dem Carrier zeichnen die Bildschirme, die einen verlöteten Pin
einstellen oder wählen, die Ports des Gehäuses daneben, in derselben
Ansicht: bei V2 Signal oben (Displayseite), + in der Mitte, GND unten,
bei V1 GND oben und Signal unten, Positionen 1 bis 4 von links nach rechts.

| Bildschirm | Gezeichnet | Hervorgehoben |
| --- | --- | --- |
| OUTPUTS, Rasteransicht | J2 und J1 mit Nummer, Name und GPIO jeder Position, den Netzen am +, der unteren Wand mit 2,75px/mm und drei Zeilen: `V2: S OBEN (DISPLAYSEITE), + MITTE, GND UNTEN` oder `V1: GND OBEN (DISPLAYSEITE), + MITTE, S UNTEN`, `J1, J2: UNTERE WAND, RECHTS. 1 IST LINKS`, `SCHIENEN A UND B: PD MINI AN J8`; rechts vom Raster, 380px hoch | die Ausgänge des gewählten Protokolls oder die J1-Position des gezeigten PROG-PORT |
| Die Liste PORT von SERVO | J1, dann J2, kompakt, rechts der Einträge | die J1-Position des Ziels, oder ganz J2 für OUTPUTS |
| Die Listen PORT von KST und HITEC | dasselbe | der gewählte Port |
| SUPPLY, PD mini TX und RX | J6 mit den Pins 1 bis 4, +15V, TX, RX, GND | TX oder RX |
| SENSORS, Sensor-SDA und -SCL | J5 mit den Pins 1 bis 4, 3V3, SCL, SDA, GND | SDA oder SCL |
| SENSORS, 0x40 CH1 und CH2 misst | J2s Positionen 1 bis 4, die zwei der Schiene umrahmt und unterstrichen | die Schiene, die der Kanal misst |

Nach dem Binden oder Lösen eines Protokolls unter OUTPUTS sowie nach einem
Wechsel der Platine oder ihrer Version wird der Bildschirm neu gezeichnet. Auf einem Board mit
gewählten Pins zeigt er `DIESE PLATINE HAT KEINE VERLÖTETEN PINS.` und
`IHRE PINS WERDEN UNTER OUTPUTS GEWÄHLT.`.
