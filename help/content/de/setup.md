---
screen: SETUP
title: Setup
order: 60
---

# Setup

Zum ersten Mal hier? [Die RCbench einstellen](https://github.com/subtilitas/rcbench/wiki/FirstSetup-de) erklärt jede Kachel in einem Satz, mit Bildern.

SETUP enthält die prüfstandsweiten Paneleinstellungen in den Kategorien PANEL, SENSORS, WIRELESS und SD CARD. ESC-Einstellungen (Electronic Speed Controller) stehen unter [MOTOR & ESC, OPTIONEN](motor-settings.md). Öffne SETUP im [Menü](overview.md), um das Raster aus 3 mal 3 Kacheln zu sehen. Jede Kategorie öffnet ihre Einstellungsliste über die volle Seitenbreite.

## Die Kacheln

![Die Kacheln, alles gespeichert](view:setup)

| Kachel | Zweite Zeile | Ziel |
|---|---|---|
| PANEL | `DESIGN, SPRACHE, DREHKNOPF` | Einstellungen des Panels. |
| SENSORS | `STROM, WINKEL, PHASENABGRIFF` | [Sensoren](setup-sensors.md): Sensorbus, Strommonitore INA228 und INA3221, AS5600, Phasenabgriff und QR-Scanner. Links stehen 9 Einträge, rechts die Einstellungen der Auswahl. |
| OUTPUTS | `PROTOKOLLE, PINS, PLATINE` | [Ausgänge](outputs.md): Funktion der IOmcu-Pins auf einer Platinenzeichnung. |
| SD CARD | `LOGS, BROWSER-SCHREIBEN, BACKUP` | Aufzeichnungsarten, Speicherordner, Voraussetzungen für Browser-Schreibzugriffe und die Sicherung der Einstellungen. |
| WI-FI | `NETZWERK, DATEIEN, UPLOAD` | [WLAN](wifi.md): Funkverbindung für Kartendateien und Firmware-Images im Browser. |
| WIRELESS | `IMU, DIAL, MODULE, DRUCKER` | [Wireless](setup-wireless.md): die IMU mit Suche, Bindung, aktuellen Winkeln, NULLPUNKT und dem 2s-Hold der Kalibrierung, das M5Stack Dial, das Leistungsmodul mit INA228-Quelle, das Auswuchtmodul mit seiner Testmasse, das Winkelmodul, das Servo Modul und der Etikettendrucker. |
| UPDATES | `VERSIONEN AUF GITHUB` | [Updates](updates.md): Suche nach neuerer Panel-Firmware und Update-Erinnerung. |
| IOMCU | `LOGIC-ANALYSER-IMAGE` | [IOMCU](#iomcu): das Logic-Analyser-Image des IOmcu, ein Capture und seine Sicherung auf die Karte. |
| LAYOUT | `STECKER UND PINS` | [Layout](layout.md): nur auf dem rbmod-Carrier mit fest verlöteten Pins. |

1 Platz bleibt frei; auf dem Carrier belegt ihn LAYOUT. Wie bei den Listen steht unten rechts die Speichertaste. Sie zeigt ungespeicherte Änderungen aus allen Kategorien an:

![Die Kacheln mit einem ungespeicherten Wert](view:setup-hub-dirty)

Das Home-Feld oben links führt jeweils eine Ebene zurück:

| Ausgangspunkt | Ziel des Home-Felds |
|---|---|
| Kategorieliste | Kacheln; die Listenposition bleibt erhalten. |
| Kacheln | Menü; bei ungespeicherten Werten erscheint zuerst eine [Warnung](#mit-ungespeicherten-werten-verlassen). |
| OUTPUTS, WI-FI, UPDATES, IOMCU | Kacheln. Wurde OUTPUTS über ZIEL auf MOTOR & ESC, von SERVO oder von RECEIVER geöffnet, führt es dorthin zurück; WI-FI kehrt entsprechend zu LOGS oder UPDATES zurück. Offene Listen oder Tastaturen schließen zuerst. |

## Einen Wert ändern

![Die Kacheln, alles gespeichert](view:setup)

Die Liste ist 984px breit, auf SENSORS 754px, und zeigt 6 Zeilen zu 64px. Eine 48px hohe Leiste darunter enthält Kategoriename, KATEGORIE ZURÜCKSETZEN und Speichertaste. Sie endet 4px über dem Alarmband, sodass Meldungen keine Tasten oder Zeilen verdecken.

Eine Zeile zeigt die Einstellung, eine Hilfezeile und ihren Wert mit Einheit. Eine Zahl hat die Tasten `-` und `+`; ein Schalter oder eine Auswahl hat `<` und `>`.

- **Tippen**: Eine Taste ändert den Wert einmal, wenn du innerhalb der Taste und höchstens 8px vom Druckpunkt entfernt loslässt.
- **Halten**: Die Wiederholung beginnt nach 0,45s mit 8 Schritten pro Sekunde. Ab 2,25s sind es 30 Schritte pro Sekunde.
- **Scrollen**: Ziehe die Liste senkrecht um mehr als 8px, um ohne Wertänderung zu scrollen.
- **Tastenfeld**: Tippe auf einen Zahlenwert zwischen `-` und `+`. Das Tastenfeld zeigt Einstellung, Bereich und Einheit; die Nachkommastellen entsprechen der Schrittweite. OK rundet auf den nächsten Schritt: Aus 73% Helligkeit werden 75%, und ein Hinweis im Alarmband nennt den gespeicherten Wert und den Schritt, etwa `Dimmen nach: 5min gespeichert, Schritte von 5min.` Werte außerhalb des Bereichs lassen das Tastenfeld offen und heben den Bereich in der Warnfarbe hervor. Auch innerhalb des angezeigten Bereichs können Werte unzulässig sein. Dann erscheint stattdessen ein Grund: `0 oder 5.0 bis 1000.0mΩ` bei einem Shunt zwischen 0 und 5,0mΩ, `0 oder 10 bis 32767mA` bei einer Stromgrenze zwischen 0 und 10mA, `Zulässige Bus-Pins: 0 4 6 14 16 18 20 26` bei einem unzulässigen Sensor-SDA-Pin oder `Der andere PD-mini-Pin hat diesen GPIO: Wähle einen anderen`. Die nächste Eingabe zeigt wieder den Bereich. ABBRECHEN oder das Home-Feld verwirft die Eingabe. Setze einen nicht zugeordneten Pin (-1) mit `-`; Pin-Tastenfelder haben keine Taste `+/-`.
- Es wird nur ein Finger verarbeitet. Ein zweiter hat keine Wirkung, solange der erste drückt oder scrollt.

Ein geänderter Wert gilt sofort. KATEGORIE ZURÜCKSETZEN setzt jeden Wert der offenen Kategorie auf seine Vorgabe zurück; auf SENSORS tut `INA228 ZURÜCKSETZEN` das allein für den gewählten Eintrag.

| Taste | Wirkung |
|---|---|
| KATEGORIE ZURÜCKSETZEN | Stellt die Vorgaben der offenen Kategorie sofort wieder her. |
| GESPEICHERT, SPEICHERN, BEI STILLSTAND, NICHT GESPEICHERT | Zustände der Speichertaste; siehe unten. |

## Die Werte behalten

![Ein geänderter Wert, SPEICHERN wird angeboten](view:setup-dirty)

SPEICHERN schreibt geänderte Werte in den Flash. Werden alle Werte auf ihren gespeicherten Stand zurückgestellt, gilt nichts mehr als geändert: Die Taste zeigt wieder `GESPEICHERT`, und eine ausstehende Speicheranforderung entfällt.

| Beschriftung | Bedeutung |
|---|---|
| `GESPEICHERT` | Alle Werte sind gespeichert; die Taste hat keine Wirkung. |
| `SPEICHERN` | Ungespeicherte Werte vorhanden, oder der IOmcu konnte seine Einstellungen nicht speichern (FEHLER 40); ein Druck fordert das Schreiben an. |
| `BEI STILLSTAND` | Schreibvorgang wartet auf einen ruhenden Prüfstand. |
| `NICHT GESPEICHERT` | Schreiben fehlgeschlagen; ein Druck versucht es erneut. |

Geschrieben wird im ersten Frame, in dem SERVO, MOTOR, Netzteilausgang und PROG 5V aus sind und keine Platinenzeichnung geladen oder gespeichert wird. Bei SERVO oder MOTOR EIN zeigt die Taste bis zum Ausschalten `BEI STILLSTAND`. Ungespeicherte Werte gelten bis zum Ausschalten des Panels. Das Verlassen einer Liste oder der Kachelseite speichert sie nicht.

`NICHT GESPEICHERT` sagt nicht aus, wie viel bereits im Flash steht. Nach einem teilweise fehlgeschlagenen Schreibvorgang können einzelne Schlüssel aktualisiert sein. Der nächste Start kann daher alte und neue Werte mischen. Bis zum erfolgreichen Speichern bleibt die Taste bei `NICHT GESPEICHERT` oder `SPEICHERN`, auch wenn du alle Werte zurückstellst.

## Mit ungespeicherten Werten verlassen

![Ein ungespeicherter Wert, am Home-Feld](view:setup-leave)

Das Home-Feld auf der Kachelseite führt zum Menü. Zeigt die Speichertaste `SPEICHERN` oder `NICHT GESPEICHERT`, erscheint zuerst eine Warnung. Sie listet jeden geänderten Wert als `Name: gespeichert -> jetzt`, mit demselben Zahlenformat und derselben Einheit wie in der Liste. Als gespeicherter Stand gelten die beim Start geladenen oder zuletzt erfolgreich geschriebenen Werte.

Die Warnung umfasst auch den Prüflingsnamen (DUT, device under test) und Einstellungen anderer Seiten, etwa SERVO, ESC STICK und MOTOR & ESC. Ein Speichervorgang schreibt sie alle.

| Taste | Wirkung |
|---|---|
| BLEIBEN | Schließt die Warnung und zeigt wieder die Kacheln; Listen behalten Kategorie und Position. |
| VERWERFEN | Stellt alle aufgelisteten Werte wie bei einer manuellen Änderung auf den gespeicherten Stand zurück und öffnet das Menü. |
| SPEICHERN | Fordert wie die Speichertaste das Schreiben an und öffnet das Menü. |

- VERWERFEN sendet zurückgestellte Pin- oder Portwerte sofort an den IOmcu. Eine wiederhergestellte PD-mini-Verdrahtung schaltet wie eine manuelle Änderung den Netzteilausgang aus.
- Bei SERVO oder MOTOR EIN ist VERWERFEN gedimmt und ohne Wirkung. Die Zeile `VERWERFEN wartet, bis SERVO und MOTOR AUS sind.` erklärt das. BLEIBEN und SPEICHERN bleiben verfügbar.
- PWM-Ziel und Port-PWM werden nicht zurückgestellt, solange die Servoprogrammierung den Port belegt. Sie bleiben ungespeichert.
- Bei mehr als 10 Änderungen erscheinen 9 einzelne Werte und eine Zusammenfassung: bei 12 Änderungen `und 3 weitere`.
- Nach einem fehlgeschlagenen Speicherversuch erscheint `Speichern fehlgeschlagen. Tippe erneut auf SPEICHERN.` VERWERFEN fordert dann auch das Schreiben der zurückgestellten Werte an, da der Flash bereits teilweise geändert sein kann.

![Zwölf ungespeicherte Werte](view:setup-leave-many)

Eine Änderung unter [MOTOR & ESC, OPTIONEN](motor-settings.md) fordert automatisch das Speichern an. Dabei werden auch ungespeicherte SETUP-Werte geschrieben.

Die Warnung entfällt, wenn keine ungespeicherten Werte vorliegen, bereits eine Speicherung angefordert ist (`BEI STILLSTAND`) oder OUTPUTS, WI-FI beziehungsweise UPDATES geöffnet wird. STOP stoppt den Prüfstand und lässt die Warnung offen. Eine automatisch geöffnete Seite, etwa CAN-BUS-FEHLER nach Verbindungsverlust, schließt die Warnung. Die Werte gelten weiter und bleiben ungespeichert.

## PANEL

![PANEL](view:setup-application)

| Einstellung | Bereich | Vorgabe | Was sie tut |
|---|---|---|---|
| Design | DUNKEL, HELL | DUNKEL | das Farbschema, ab dem nächsten Frame |
| Helligkeit | 20 bis 100%, Schritte von 5 | 100 | skaliert die Palette |
| Bilddrehung | NORMAL, 180° | NORMAL | dreht Bild und Touch um 180°, ab dem nächsten Frame; gesperrt bei SERVO oder MOTOR EIN |
| Sprache | ENGLISH, DEUTSCH | ENGLISH | die Sprache der Oberfläche, ab dem nächsten Frame, ohne Neustart |
| Zeitzone | UTC, LONDON, BERLIN, HELSINKI, NEW YORK, CHICAGO, DENVER, LOS ANGELES, TOKYO, SYDNEY | BERLIN | die Zone, in der Dateidaten geschrieben und gezeigt werden, Sommerzeit eingeschlossen |
| Dimmen nach | 0 bis 60min, Schritte von 5 | 0 | die Minuten ohne Touch bei ruhendem Prüfstand, bis die Beleuchtung auf 20% sinkt; 0 dimmt nie ([Dimmen nach](#dimmen-nach)) |
| Drehknopf | EIN, AUS | AUS | ein MT6701 unter 0x06 an einem eigenen Bus, IO30 und IO31 des Headers P3 (I2C: Inter-Integrated Circuit), ändert Gas auf MOTOR & ESC oder das Horn auf SERVO |
| Drehknopfbereich | 90 bis 720°, Schritte von 10 | 270 | der Knopfwinkel, der den Regler über seinen ganzen Weg bewegt |
| Hardware-STOP | EIN, AUS | AUS | für einen Prüfstand mit STOP-Taster in der Heartbeat-Leitung: Das Band zeigt den Heartbeat-Fehler als roten Chip HWSTOP statt FEHLER 10 ([HWSTOP](band.md#hwstop)). Ein unterbrochenes Kabel zeigt ebenfalls HWSTOP. Was der Prüfstand bei dem Fehler tut, bleibt gleich |
| 4S-LiPo-Wächter | EIN, AUS | AUS | für einen 4S-LiPo-Akku am USB-C-Eingang des Prüfstands anstelle des 15V-Ladegeräts: zeigt seine Spannung auf SUPPLY und im Menü und warnt bei 12,0V, 3,00V pro Zelle. Er schaltet nichts ab und trennt den Akku nicht ([Ein 4S-LiPo als Eingang](supply.md#ein-4s-lipo-als-eingang)) |
| Kontrast | 60 bis 140%, Schritte von 5 | 100 | verstärkt den Abstand der Farben zum Mittelgrau |
| Ein Finger schiebt | EIN, AUS | AUS | ein Finger verschiebt eine vergrößerte Grafik unter [Logs](logs.md#die-grafik) |
| Tastaturtransparenz | AUS, 25%, 50% | AUS | wie viel des Texts durch die Tastatur des Texteditors auf [Files](files.md#der-texteditor) scheint; andere Tastaturen bleiben deckend |
| Demo-Modus | EIN, AUS | AUS | blendet das Wasserzeichen SIMULATION ab dem nächsten Bild aus; das Band zeigt weiter SIM, und die Kacheln zeigen weiter SIMULIERT. Das Panel zeichnet das Wasserzeichen nur, solange kein IOmcu antwortet, die Einstellung ändert also nichts an einem Prüfstand mit IOmcu |

Kontrast, Ein Finger schiebt, Tastaturtransparenz und Demo-Modus stehen unter der Überschrift ERWEITERT am Ende der Liste, nach [Über rcbench](#über-rcbench).

Bilddrehung dreht jeden ausgegebenen Frame über den PPA (Pixel-Processing Accelerator) des ESP32-P4 und passt die Touch-Koordinaten an. Ein Kontakt bei (x, y) unter NORMAL liegt bei 180° an (1023 - x, 599 - y). Kontakte des Touch-Injectors werden nicht gedreht. Bei SERVO oder MOTOR EIN hat die Einstellungszeile keine Tasten.

Dauert das Kopieren eines Frames länger als 50ms, kehren Bild und Touch gemeinsam zu NORMAL zurück. Das Band meldet den Vorgang. Die Einstellung bleibt 180°, sodass der nächste Start die Drehung erneut versucht.

![Bilddrehung auf 180° bei SERVO oder MOTOR EIN](view:setup-rotation)

Das Panel hat keinen RTC-Chip (Real-Time Clock). Nach dem Einschalten ist die Uhr ungestellt. Sie erhält die Zeit über NTP (Network Time Protocol): Jede Verbindung zum Heimnetz fragt `pool.ntp.org` einmal für höchstens 30000ms ab. Endet die Verbindung vorher, bleibt das Funkmodul für die Antwort höchstens 30000ms eingeschaltet. Das Einschalten von SERVO oder MOTOR, STOP, Netzteilbetrieb, eine Aufzeichnung oder eine Installation schaltet es sofort aus. Ein nicht antwortender erster DNS-Server (Domain Name System) verzögert die Anfrage nach jeder Verbindung um etwa 7s.

Ein Software-Neustart erhält die Uhrzeit. FAT speichert Zeitstempel als Ortszeit beim Schreiben. Ein späterer Wechsel der Zeitzone ändert vorhandene Dateizeitstempel nicht. Bis zur NTP-Antwort erhalten Dateien das Jahr 1980; FILES INFO zeigt dafür `nicht bekannt`. Im Access-Point-Modus wird kein Zeitserver abgefragt.

![Zeitzone auf LOS ANGELES](view:setup-time-zone)

![SETUP im hellen Design](view:setup-light)

### Dimmen nach

Nach den eingestellten Minuten ohne Touch sinkt das Tastverhältnis der PWM (Pulsweitenmodulation) der Hintergrundbeleuchtung von 100% auf 20%. 0, die Vorgabe, dimmt nie. Wie viel Licht 20% Tastverhältnis geben, ist nicht gemessen.

- Gedimmt wird nur, solange der Prüfstand ruht, nach denselben Regeln wie beim Popup des Screenshots: nichts eingeschaltet, keine Sitzung, kein Lauf, kein Test, kein Update und kein FAULT. SERVO EIN, MOTOR EIN, ein Ausgang, der einschaltet, oder ein FAULT setzt sofort 100%. Eine Zeile ins Fehlerprotokoll der Karte, alle 5s am simulierten Prüfstand, solange kein IOmcu antwortet, zählt nicht.
- AKKU LEER und KEIN 4S, die roten Chips des 4S-LiPo-Wächters, halten das Bild hell.
- FAULT 01 allein hält das Bild nicht hell. Der IOmcu meldet es nach einem Neustart des Panels bis zum nächsten Einschalten, zum 2s-Halten von EIN einer Versorgung oder zum Lösen von STOP. Jedes andere FAULT-Bit hält es hell, und der Chip FAULT zeigt jedes Bit.
- Ein Touch setzt 100% und startet die Minuten neu.
- Der erste Druck auf ein gedimmtes Bild weckt es nur: Er öffnet, stellt und schaltet nichts. Ein zweiter Druck wirkt. Solange der Prüfstand nicht ruht, wirkt jeder Druck.
- Ein Druck auf STOP stoppt den Prüfstand immer, gedimmt oder nicht, und weckt das Bild.
- Eine Drehung des Drehknopfs weckt das Bild nicht.

### Der Drehknopf

- Der Drehknopf ändert Werte um den Drehweg, nicht entsprechend seiner absoluten Stellung. Bei einem Bereich von 270° ändert eine Vierteldrehung Gas um 33,3 Prozentpunkte.
- Er schaltet SERVO und MOTOR nie ein. Drehungen bei SERVO AUS oder MOTOR AUS haben keine Wirkung und werden verworfen.
- Der erste Messwert nach Einschalten oder Sensorausfall setzt den Bezug, ohne den Ausgang zu bewegen.
- Ein aufliegender Finger auf dem Gasregler oder dem SERVO-Zifferblatt hat Vorrang vor dem Drehknopf.
- Der Sensor wird alle 10ms ausgelesen. Änderungen über 90° zwischen zwei Messwerten werden verworfen.

Der MT6701 arbeitet im I2C-Modus mit MODE auf High unter Adresse 0x06. Sein Bus wird von keinem anderen Bauteil der Platine genutzt. Das Panel fragt dafür weder die GT911-Adressen 0x14 und 0x5D des Touch-Busses noch die reservierten I2C-Adressen 0x00 bis 0x03 und 0x78 bis 0x7F ab. Ohne Sensor prüft `Drehknopf` EIN alle 100ms, ob 0x06 antwortet. Die Host-Tests zeigen keine weiteren Auswirkungen; am Panel wurde dies nicht gemessen. Zur Verdrahtung siehe [Bauen](https://github.com/subtilitas/rcbench/blob/main/docs/Building-de.md#verdrahtung-des-drehknopfs).

### Über rcbench

![ABOUT oben](view:setup-about)

Über rcbench, die letzte Zeile von PANEL über ERWEITERT, öffnet ABOUT. Es zeigt die Version der Panel-Firmware und die des IOmcu, den Designer, die Lizenzen des Projekts (MIT für Firmware und Software, CC BY-NC-SA 4.0 für die Hardware-Entwürfe), den Markenhinweis, jede Fremdkomponente der Panel- und der IOmcu-Firmware mit Lizenz und Copyright-Zeilen und die Lizenztexte, die diese Lizenzen zur Firmware verlangen.

- **Scrollen**: auf den Zeilen ziehen; je 24px eine Zeile.
- **Balken**: auf den Balken rechts drücken, um dorthin zu springen, oder seinen Griff ziehen. Sein Weg umfasst die ganze Spalte.
- **SEITE HOCH**, **SEITE RUNTER**: 17 Zeilen, eine Seite.
- **ZURÜCK** oder das Home-Tag: zurück zur Liste von PANEL, wo sie verlassen wurde.

![ABOUT bis zu den Lizenzen gescrollt](view:setup-about-licences)

Dieselbe Tabelle steht auf der [Seite Lizenzen](https://github.com/subtilitas/rcbench/blob/main/docs/Licenses-de.md).

## SD CARD

![SD CARD](view:setup-card)

| Einstellung | Bereich | Vorgabe | Was sie tut |
|---|---|---|---|
| Auto-Aufzeichnungen | EIN, AUS | EIN | eine Aufzeichnung je Lauf von SERVO, MOTOR und Netzteil in Ordner Auto-Aufzeichnungen: `SERVOnnn.CSV`, `MOTORnnn.CSV`, `SUPPLnnn.CSV`; das Log des Servo Moduls `RSRVnnn.CSV`, solange das Modulsignal EIN ist |
| Testaufzeichnungen | EIN, AUS | EIN | `ATESTnnn.CSV` und Bericht des AUTOMATISCHEN TESTS, `LIMITnnn.CSV` und Bericht von LIMIT RUN und `RUDDRnnn.CSV` und Bericht von RUDER AUTO in Ordner Testaufzeichnungen |
| Schreiben per Browser | OFFEN, ZUGANGSCODE, HALTEN, AUS | OFFEN | was die Browserseite von WI-FI braucht, um die Karte zu ändern: [WLAN](wifi.md#schreiben-per-browser) |
| Ordner Auto-Aufzeichnungen | ein Ordner | `BENCH/LOGS` | wohin Auto-Aufzeichnungen schreibt |
| Ordner Testaufzeichnungen | ein Ordner | `USER/LOGS` | wohin Testaufzeichnungen schreibt |

- AUS erzeugt keine Datei, vergibt keine Nummer und unterdrückt Kartenmeldungen für diese Aufzeichnungsart.
- Wird Auto-Aufzeichnungen während eines Laufs ausgeschaltet, endet dessen Datei an dieser Stelle. Wird es bei SERVO EIN, MOTOR EIN oder während eines Netzteillaufs eingeschaltet, beginnt dort eine Datei. Ein Lauf von SERVO oder die Serie eines Modells beginnt keine: er schreibt seine eigene Datei unter Testaufzeichnungen.
- Testaufzeichnungen wird ausgewertet, wenn `2s HALTEN: SERVO EIN + START` auf TEST oder LIMIT RUN den Lauf startet. Diese Wahl gilt bis zum Laufende. Bei AUS zeigt SERVO statt des Dateinamens `TESTAUFZEICHNUNGEN AUS`.
- Bei Testaufzeichnungen EIN entscheidet BERICHT unter PRÜFLING in den OPTIONEN des SERVO-Hubs, ob `ATESTnnn.TXT` geschrieben wird.
- Das Fehlerprotokoll `BENCH/RCBENCH.LOG` wird unabhängig von Auto-Aufzeichnungen geschrieben.
- [Logs](logs.md#was-ein-lauf-schreibt) beschreibt die Ordner.

Tippe auf eine Ordnerzeile, um ihre Tastatur zu öffnen. Die Taste `.` gibt `/` ein. OK übernimmt den Ordner in Großbuchstaben, SPEICHERN speichert ihn. ABBRECHEN oder das Home-Feld behält den bisherigen Ordner. Eine Änderung während eines Laufs gilt erst für die nächste Datei; der laufende Vorgang bleibt im ursprünglichen Ordner. Die nächste Nummer richtet sich nach dem Inhalt des neuen Ordners. Beide Einstellungen dürfen denselben Ordner verwenden.

![Die Ordner-Tastatur mit einem abgelehnten Ordner](view:setup-folder)

Bei einem unzulässigen Ordner bleibt die Tastatur offen und die Einstellung unverändert. Neben dem Titel steht der Grund:

| Abgelehnt | Beispiel | Zeile |
|---|---|---|
| ein Ordnername leer, oder `/` am Anfang, am Ende oder doppelt | `/LOGS`, `LOGS/`, `A//B` | `Ein Ordnername ist leer` |
| über 8 Zeichen in einem Ordnernamen | `BENCHLOGS`; `BENCHLOG` wird genommen | `Höchstens 8 Zeichen je Ordner` |
| über 2 Ordner | `A/B/C`; `A/B` wird genommen | `Höchstens 2 Ordnerebenen` |
| ein Zeichen außer A-Z, 0-9, `_` und `-` | `MY LOGS` | `Nur A-Z, 0-9, _ und -` |
| ein Gerätename von Windows: CON, PRN, AUX, NUL, COM1 bis COM9, LPT1 bis LPT9 | `AUX/LOGS` | `Reservierter Name` |
| `BENCH/ESC`, `BENCH/KST`, `BENCH/HITEC`, `BENCH/ESCW`, `BENCH/YGE`, `BENCH/PRINTER`, `BENCH/BALANCE`, `BENCH/SETUP` oder `BENCH/LA`, die eigenen Dateien des Prüfstands | `BENCH/KST`; `BENCH/KSTX` wird genommen | `Für Prüfstand-Dateien reserviert` |

Einstellungen sichern und Einstellungen laden legen die Einstellungen des Panels auf die Karte und laden sie zurück. Siehe [Sicherung der Einstellungen](setup-backup.md). Die letzte Zeile, Karte formatieren, [löscht und formatiert die Karte](setup-backup.md#karte-formatieren).

## SENSORS

SENSORS listet Sensorbus, INA228, vier INA3221, AS5600 und Phasenabgriff des IOmcu und den QR-Scanner des Panels. Jedes hat einen Eintrag in der linken Liste. Siehe [Sensoren](setup-sensors.md).

## WIRELESS

WIRELESS listet die 7 Bluetooth-LE-Geräte des Panels: die IMU, das Dial, das Auswuchtmodul, den Etikettendrucker, das Winkelmodul, das Servo Modul und das Leistungsmodul. Jedes hat einen Eintrag in der linken Liste. Siehe [Wireless](setup-wireless.md).

## IOMCU

![IOMCU mit dem normalen Image](view:iomcu)

IOMCU wechselt den IOmcu zwischen seinem normalen Image und seinem Logic-Analyser-Image und führt unter dem Logic-Analyser-Image einen Capture aus. Das Panel enthält beide Images für das Modul und für den rbmod-Carrier. Das Logic-Analyser-Image zeichnet einen Pin auf, während der Programmer eines Herstellers mit einem Servo oder ESC spricht. Es treibt keinen Pin und schaltet keine Versorgung: nur Signal und GND anschließen.

- **2s HALTEN: LOGIC ANALYSER INSTALLIEREN** installiert über das IOmcu-Update das Logic-Analyser-Image für das Board, das der IOmcu meldet. Nach dem Neustart folgt der Hinweis `IOmcu läuft mit dem Logic-Analyser-Image.` Abgelehnt mit einem Hinweis, solange kein IOmcu antwortet, SERVO oder MOTOR EIN ist, der Funk an ist oder das Panel installiert, und wenn das Panel kein Logic-Analyser-Image für das Board enthält.
- Solange das Logic-Analyser-Image läuft, zeigt der Modus-Chip im Band `LA`. MOTOR & ESC, SERVO, OUTPUTS, SUPPLY und die Instrumente bleiben zu; ein Tippen darauf zeigt einen Hinweis. Ist eine dieser Seiten offen, wenn das Image startet, wechselt die Anzeige zu IOMCU.
- Bei einem IOmcu mit dem generischen Image zeigt **RBMOD-CARRIER** die Antwort auf `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?`. **ERNEUT FRAGEN** öffnet die Frage.

![Die Frage nach dem rbmod-Carrier](view:board-ask)

Die Frage öffnet von selbst im Menü bei der ersten Verbindung mit einem solchen IOmcu, solange SERVO und MOTOR AUS sind und nichts läuft. **JA** öffnet [Updates](updates.md), wo 2s Halten in Schritt 2 das Image des Carriers installiert. **JA** und **NEIN** werden gespeichert. **ERNEUT FRAGEN** nimmt ein JA sofort zurück; ein NEIN bleibt bis zu einer anderen Antwort. **X** schließt die Frage bis zum nächsten Start.

![IOMCU mit dem Logic-Analyser-Image, ein Capture gespeichert](view:iomcu-la)

- **`-` und `+`** gehen die freien Pins des Boards in GPIO-Reihenfolge durch.
- **EDGE** oder **RAW 1MHz**: der Modus des Captures.
- **AUFNEHMEN** (Tippen) startet einen Capture auf dem Pin: Trigger auf der ersten Flanke, 10% davor behalten, kein Pull, 10.000ms Timeout. Ein laufender Abruf endet zuerst. Weitere Einstellungen: `la arm` auf der Konsole.
- **STOP** wirkt beim Drücken und beendet den Capture; seine Daten bleiben.
- **AUF KARTE SPEICHERN** holt den gehaltenen Capture ins Panel und schreibt `BENCH/LA/LAnnn.SR`, eine sigrok-Session-Datei, und `LAnnn.TXT`, die Begleitdatei. Die Zeile unter den Zählern folgt dem Abruf: `HOLE BLOCK k VON n`, `IOMCU VERLOREN: DER ABRUF GEHT WEITER, SOBALD ER DA IST`, `SCHREIBE AUF DIE KARTE`, dann `GESPEICHERT` oder `NICHT GESPEICHERT` mit dem Grund. Nach einer verlorenen Verbindung setzt der Abruf dort fort, wo er stand; ein Abruf, der über 15s wartet oder die Verbindung ein 9. Mal verliert, endet.
- **2s HALTEN: ZURÜCK ZUM NORMALEN IMAGE** bringt das normale Image zurück. Der Hinweis `IOmcu läuft wieder mit dem normalen Image.` folgt.

Dateien, Zeilen der Begleitdatei und die Konsole: [Logic Analyser](https://github.com/subtilitas/rcbench/blob/main/docs/LogicAnalyser-de.md#das-panel).

## Verwandte Seiten

- [Netzteil](supply.md): die Verdrahtung des PD mini, in der Optionsliste von SUPPLY.
- [Sensoren](setup-sensors.md)
- [Wireless](setup-wireless.md)
- [Sicherung der Einstellungen](setup-backup.md)
- [Ausgänge](outputs.md)
- [Updates](updates.md)
- [Netzteil](supply.md), [Servo-Optionen](servo-settings.md) und [Motor-Optionen](motor-settings.md): die Einstellungen, die auf ihren eigenen Bildschirmen stehen.
