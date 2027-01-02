---
screen: none
title: Wireless
order: 62
---

# Wireless

WIRELESS auf [SETUP](setup.md) enthält die Bluetooth-LE-Geräte (Low Energy) des Panels: die IMU (Inertial Measurement Unit) WitMotion BWT901CL, das M5Stack Dial, einen Drehknopf ohne Kabel, das Leistungsmodul, einen INA228 am XT60 des ESC, das Auswuchtmodul, den Etikettendrucker, einen Supvan T50M Pro, das Winkelmodul und das Servo Modul. Alle erreichen das Panel über den ESP32-C6 des Boards. Das erste IMU EIN, Dial EIN, Leistungsmodul EIN, Auswuchtmodul EIN, Winkelmodul EIN oder Servo Modul EIN startet Bluetooth LE bis zum Neustart des Panels. Die Einstellungen gelten und werden gespeichert wie andere SETUP-Werte.

## Die linke Liste

Die linke, 220px breite Liste hat 7 Einträge: IMU, DIAL, AUSWUCHTMODUL, DRUCKER, WINKELMODUL, SERVO MODUL und LEISTUNGSMODUL. Jeder zeigt seinen Namen und seinen Zustand. Tippe auf einen Eintrag, um seine Einstellungen im 754px breiten rechten Bereich zu sehen. Die Liste funktioniert wie unter [Sensoren](setup-sensors.md#die-linke-liste): ein ausgeschalteter Eintrag zeigt nur seine Einschaltzeile und den Zustand `AUS`, jeder Eintrag behält seine Scrollposition, und die Rücksetztaste nennt den Eintrag, `DIAL ZURÜCKSETZEN`.

## Die IMU

![WIRELESS auf dem IMU-Eintrag, verbunden](view:setup-wireless-imu)
![Dasselbe bei Nullpunkt, Nullpunkt löschen und Kalibrieren](view:setup-wireless-imu-cal)
![Die Zeilen unter ERWEITERT](view:setup-wireless-imu-adv)

![Die IMU aus: IMU und Winkelquelle](view:setup-wireless-imu-off)

Der WitMotion BWT901CL ist ein Winkelsensor für ein Ruder. Er wird über Bluetooth LE durch den ESP32-C6 des Boards verbunden: ohne Kabel, ohne Pairing, ohne PIN. Dieser Eintrag sucht und bindet ihn, zeigt seine aktuellen Winkel, setzt seinen Nullpunkt, kalibriert ihn und enthält seine Einstellungen. Nichts hier steuert einen Ausgang an. Die Wiki-Seite [Die Bluetooth-IMU](https://github.com/subtilitas/rcbench/wiki/IMU-de) beschreibt die Verbindung und die Befehle des Sensors.

Bei ausgeschalteter IMU zeigt der Eintrag nur IMU und Winkelquelle. Eingeschaltet folgen diese Zeilen auf Winkelquelle. Frames und C6-Version stehen nach IMU-Vorzeichen unter der Überschrift ERWEITERT, mit den Einstellungen ab IMU-Rate:

| Zeile | Wert | Was sie tut |
|---|---|---|
| Sensor suchen | `SUCHEN`, `BLUETOOTH STARTET`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH EINSCHALTEN BEENDET` | Tippen öffnet [Search](#search) und sucht 10s lang nach Sensoren in Reichweite. Startet Bluetooth LE noch, wartet die Suche darauf, `BLUETOOTH STARTET`. Abgelehnt bei SERVO oder MOTOR EIN, `KEINE IMU-SUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`; während einer Suche, `SUCHE LÄUFT: SIE ENDET SPÄTESTENS NACH 10s`; und ohne Bluetooth am C6, `KEINE SENSORSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU` |
| Gebundener Sensor | der Name des Sensors, sonst seine Adresse, sonst `KEINS` | Tippen öffnet [Search](#search) mit der Liste der letzten Suche |
| Letzter Fehler | | nur sichtbar, solange die letzte Suche, Verbindung oder ein Schreibzugriff fehlschlug; die Hilfezeile nennt den Fehler (Tabelle unten) |
| Winkel X, Winkel Y, Winkel Z | `+12.30°` | die Winkel ab dem Nullpunkt durch den IMU-Filter, 0,01°, ohne Messwert `---`. Die Achse, die IMU-Achse nennt, heißt `Winkel X: für Läufe` |
| Sensorakku | `3.95V` | der Akku des Sensors aus Frame 0x52, `---` ohne Wert oder über 6,0V |
| Nullpunkt | | Tippen übernimmt die aktuellen Winkel als 0°. Mit Winkelquelle IMU löscht es den Nullpunkt und MAX von RUDER. Ohne Messwert gesperrt, `NOCH KEIN WINKEL: WARTE ODER SCHALTE EIN` |
| Nullpunkt löschen | | Tippen zeigt die Winkel wieder ab dem 0° des Sensors; es löscht ebenfalls den Nullpunkt und MAX von RUDER auf der IMU. Gesperrt, solange kein Nullpunkt gesetzt ist, `KEIN NULLPUNKT GESETZT: NICHTS ZU LÖSCHEN` |
| Kalibrieren | `2s HALTEN: KALIBRIEREN` | 2s Halten auf dem Knopf startet die Kalibrierung des Beschleunigungssensors; halte den Sensor während der 3s still und waagerecht. Vor 2s losgelassen, startet nichts, und das Band zeigt `Halte 2s, um den Beschleunigungssensor zu kalibrieren.`. Gesperrt, solange der Sensor keine Frames sendet, `SENSOR SCHWEIGT: SCHALTE IHN AUS UND EIN`, und während sie läuft, `HALTE DEN SENSOR 3s STILL UND WAAGERECHT` mit dem Countdown. Ihr Ende zeigt das Band: `BESCHLEUNIGUNGSSENSOR KALIBRIERT UND GESPEICHERT`, `KALIBRIERUNG OHNE FRAMES BEENDET. VERSUCHE ES ERNEUT` oder, wenn die Verbindung verloren ging oder ein Schreiben scheiterte, bevor der Sensor gespeichert hatte, `KALIBRIERUNG NICHT IM SENSOR GESPEICHERT: KALIBRIERE ERNEUT` |
| Frames | `RATE 50.0Hz  ALTER 20ms` | die Winkel-Frames der letzten Sekunde und die Zeit seit dem jüngsten auf dem Panel; ohne Messwert `RATE 0.0Hz  KEIN WINKEL` |
| C6-Version | `2.13.0` | die Firmware des ESP32-C6, `---`, wenn der C6 keine meldet |

Ein Messwert gilt 300ms nach dem letzten Winkel-Frame als veraltet. Mit Winkelquelle IMU toleriert ein Servolauf eine Lücke von bis zu 300ms je 10s, wie beim AS5600 ([Servo-Optionen](servo-settings.md)). Eine längere Lücke beendet den Lauf mit `IMU antwortet nicht`, eine zweite innerhalb von 10s mit `IMU 2x in 10s ausgefallen`.

![Kein Sensor gebunden nach einer Suche ohne Fund](view:setup-wireless-imu-error)

| Letzter Fehler | Bedeutung |
|---|---|
| `NICHT VERBUNDEN: SENSOR AN? SCHLIESSE DIE HANDY-APP` | ein Verbindungsaufbau, seine Einrichtung oder die Verbindung schlug fehl; das Panel versucht es jede 1s erneut. Ein mit dem Sensor verbundenes Handy sperrt das Panel aus |
| `KEIN WITMOTION-SENSOR: WÄHLE EINEN ANDEREN` | dem gebundenen Gerät fehlt der Dienst des Sensors; kein neuer Versuch bis zum nächsten Binden |
| `DER SENSOR NAHM DEN BEFEHL NICHT AN: TIPPE NEU` | das Schreiben eines Befehls wurde abgelehnt oder nicht binnen 1s beantwortet; der Rest seiner Gruppe entfällt und geht bei der nächsten Verbindung erneut |
| `KEIN SENSOR: SCHALTE IHN EIN, SCHLIESSE DIE HANDY-APP` | die Suche listete keinen Sensor |
| `KEIN ANDERER SENSOR: SCHALTE DEN ANDEREN EIN` | die Suche listete keinen Sensor, während der gebundene verbunden ist; ein verbundener Sensor sendet keine Advertisements |
| `DIE SUCHE STARTETE NICHT: NOCH EINMAL (CODE <n>)` | Bluetooth lehnte die Suche mit diesem Code ab |

Die Einstellungen:

| Einstellung | Bereich | Vorgabe | Was sie tut |
|---|---|---|---|
| IMU | EIN, AUS | AUS | Bluetooth LE, die Verbindung zum gebundenen Sensor und sein Messwert; das erste EIN startet Bluetooth LE bis zum Neustart des Panels |
| Winkelquelle | AS5600, IMU, NODE | AS5600 | woher die Servoläufe ihren Winkel nehmen ([Servo-Optionen](servo-settings.md)); NODE ist das Winkelmodul unten; auch bei ausgeschalteter IMU gezeigt, damit die Quelle ohne Einschalten der IMU auf den AS5600 zurückgeht |
| IMU-Achse | X, Y, Z | X | der Winkel, den die Servoläufe und RUDER lesen; `Z: 1° MIT MAGNETOMETER` |
| IMU-Vorzeichen | +, - | + | `-` dreht diesen Winkel um |
| IMU-Rate | 10Hz, 20Hz, 50Hz, 100Hz, 200Hz | 50Hz | die Frames des Sensors je Sekunde; nur bei einer Änderung gesendet, sie gilt, nachdem der Sensor aus- und wieder eingeschaltet wurde; ab Werk läuft der Sensor mit 10Hz, und `VERBUNDEN` zeigt die Rate, mit der er läuft |
| IMU-Algorithmus | 6-AXIS, 9-AXIS | 6-AXIS | 9-AXIS nimmt das Magnetometer für Z |
| IMU-Filter | 1 bis 50 | 1 | der Tiefpass des Panels auf dem Winkel; 1 ist aus |
| IMU-Einschwingzeit | 0,5 bis 10,0s, Schritte von 0,5s | 3,0s | RUDER AUTO an der IMU: so lange muss der Winkel halten, bevor eine Messung ihn nimmt |
| IMU-Genauigkeit | 0,05 bis 1,00°, Schritte von 0,05° | 0,10° | RUDER AUTO an der IMU: die Spanne, die der Winkel in dieser Zeit überstreichen darf |

IMU-Filter glättet den Winkel auf dem Panel, je Frame und Achse: der Winkel rückt um 1/k der Differenz zum neuen Frame vor, mit k dem eingestellten Wert. 63% eines Sprungs erreicht er nach etwa k Frames, bei 10Hz also mit IMU-Filter 10 nach etwa 1s. Die Frames je Sekunde sind die Rate, mit der der Sensor läuft und die `VERBUNDEN` zeigt, nicht die erfragte IMU-Rate. Die Winkelzeilen, RUDER, AUTO und die Servoläufe lesen den gefilterten Winkel. Der erste Frame nach einem Verbinden setzt den Filter auf seinen eigenen Wert, und ein Übergang über 180° nimmt den kurzen Weg. AUTO wartet, bis der gefilterte Winkel eingeschwungen ist, bis zu 3000ms plus die Zeit, die der Wert brauchen kann ([Die Bluetooth-IMU](https://github.com/subtilitas/rcbench/wiki/IMU-de#der-filter)).

IMU-Einschwingzeit und IMU-Genauigkeit sind die Regel, die eine Messung von RUDER AUTO an der IMU einhält: Sie nimmt den Winkel, sobald die Messwerte über die letzte Einschwingzeit höchstens die Genauigkeit überspannen. Die BWT901CL im 6-AXIS kriecht nach einem Servoschritt noch 5s bis 10s; mit den Vorgaben liegt der genommene Winkel höchstens 0,07° von dem Wert, auf dem der Messwert zur Ruhe kommt. Eine längere Einschwingzeit oder eine kleinere Genauigkeit macht jede Messung langsamer und genauer; die Wartezeit der Messung wächst mit der Einschwingzeit ([Die Einschwingregel](https://github.com/subtilitas/rcbench/wiki/IMU-de#die-einschwingregel)).

Änderungen an RATE und ALGORITHMUS werden mit dem SAVE-Befehl des Sensors (`FF AA 00 00 00`) gesendet. Bei verbundenem Sensor lautet die Ratenmeldung `RATE GESPEICHERT: SCHALTE DEN SENSOR AUS UND EIN`. Ohne Verbindung erscheint `RATE WIRD BEIM VERBINDEN GESENDET. SCHALTE DEN SENSOR DANACH AUS UND EIN`; das Panel wartet auf Frames. Während der Kalibrierung steht `RATE WIRD NACH DER KALIBRIERUNG GESENDET. SCHALTE DEN SENSOR DANACH AUS UND EIN`. Dann folgt die Änderung erst nach CALSW 0 und SAVE der Kalibrierung.

| Zustand | Wann |
|---|---|
| `AUS` | IMU AUS |
| `BLUETOOTH STARTET` | Bluetooth LE startet: die Verbindung zum C6, der Host, sein Sync |
| `KEIN BLUETOOTH AM C6` | der Host hat keinen Sync mit dem C6; er versucht es weiter |
| `C6 AUSGEFALLEN: NEUSTART` | die Verbindung zum C6 schlug fehl; WLAN und Bluetooth sind bis zum Neustart des Panels aus |
| `BLUETOOTH AUS: C6-FEHLER` | die Verbindung zum C6 schlug beim Start davor fehl: Das Panel startete einmal ohne Bluetooth neu, das WLAN arbeitet ([Der C6-Funk](updates.md#der-c6-funk)); der nächste Neustart startet Bluetooth wieder |
| `KEIN SENSOR GEBUNDEN` | Bluetooth läuft; kein Sensor ist gebunden |
| `SUCHE LÄUFT` | eine Suche läuft |
| `WIRD VERBUNDEN` | das Panel verbindet sich mit dem gebundenen Sensor und richtet seinen Dienst ein |
| `GEBUNDEN` | abonniert, noch kein Winkel-Frame; oder das gebundene Gerät ist kein WitMotion-Sensor |
| `VERBUNDEN 50Hz` | Winkel-Frames in den letzten 300ms, mit dieser Rate |
| `KEINE FRAMES` | abonniert, Frames kamen, keiner in den letzten 300ms |

## Das Dial

![WIRELESS auf dem DIAL-Eintrag, verbunden](view:setup-wireless-dial)

Das M5Stack Dial stellt das Gas auf [MOTOR & ESC](motor.md) und das Horn auf [SERVO](servo.md) LIVE, wie der eigene Drehknopf des Panels. Es schaltet nie etwas ein: SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V und jedes 2s-Halten bleiben am Panel, ebenso STOP.

| Einstellung | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| Dial | EIN, AUS | AUS | Bluetooth LE und die Verbindung zum gebundenen Dial; AUS beendet die Verbindung, und ein ausgeschaltetes Dial ist kein Verlust |
| Dial suchen | `SUCHEN` | | Tippen öffnet [SEARCH](#search) und sucht 10s lang nach den Dials in Reichweite; das Einschalten von SERVO oder MOTOR beendet die Suche, `DURCH EINSCHALTEN BEENDET`; bei SERVO oder MOTOR EIN abgelehnt, mit `KEINE DIAL-SUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS` im Band |
| Gebundenes Dial | `KEINS` oder der Name des Dials | `KEINS` | Tippen öffnet [SEARCH](#search) mit der Liste der letzten Suche. Die Rücksetztaste behält das gebundene Dial |
| Dial-Modell | `M5STACK DIAL`, `GUITION K518`, `NICHT VERBUNDEN` | | das Board, das das verbundene Dial nennt; nur lesbar |
| Dial-Akku | `3.92V`, `SCHWACH 3.45V`, `LEER 3.33V`, `USB`, `NICHT GEMESSEN`, `NICHT VERBUNDEN` | | die Zelle des Dials; `USB`, solange USB es versorgt, `NICHT GEMESSEN` bei einem Dial ohne Messung, dem M5Stack Dial; nur lesbar |
| Dial-Schritt, Gas | 0.5%, 1%, 2%, 5% | 1% | das Gas, das eine Raste verstellt |
| Dial-Schritt, Servo | 0.5°, 1°, 2°, 5° | 1° | der Hornwinkel, den eine Raste verstellt |

Das Panel verbindet sich über die Adresse mit dem gebundenen Dial, ohne Suche, und nach jedem Verlust erneut. Ein Dial in Reichweite, das nicht gebunden ist, wird nie genommen.

Auf den Prüfstandsbildschirmen:

- Eine Drehung bewegt nichts, solange SERVO und MOTOR AUS sind, und Drehungen aus dieser Zeit werden nicht für das Einschalten aufgehoben. Das erste EVENT nach dem Verbinden, ein EVENT mehr als 300ms nach dem letzten und ein Sprung um mehr als 16 Rasten bewegen nichts.
- Ein Druck auf die Bildschirmtaste des Dials setzt bei MOTOR EIN das Gas auf MOTOR & ESC auf 0% und bei SERVO EIN das Horn auf SERVO auf Mitte. 1s Halten schaltet aus, auch während des Einschaltens, und beendet einen ESC-STICK-Lauf wie ABBRECHEN. Auf SERVO beendet es einen Test, einen Lauf von LIMIT RUN und einen Lauf von RUDER AUTO in jeder Phase, auch solange der Lauf das Servosignal für seine Programmiersitzung ausgeschaltet hält.
- Ein Dial, das bei SERVO oder MOTOR EIN verloren geht, ist ein Fehler: 1000ms ohne EVENT oder die Trennung schalten alle Ausgänge aus, und das Band zeigt `DIAL IM BETRIEB VERLOREN: ALLES AUS. HOLE ES NÄHER, DANN SCHALTE NEU EIN`. 500ms ohne EVENT zeigen `500ms NICHTS VOM DIAL: HOLE ES NÄHER`. Die Uhr läuft ab dem ersten EVENT einer Verbindung, ein Verbinden ohne EVENT ist also kein Verlust.
- Solange SERVO und MOTOR AUS sind, navigiert das Dial das Menü, SETUP, die Kacheln von SERVO mit ihren OPTIONEN, MODELL, SEARCH, die Platine von OUTPUTS und jede Auswahlliste: Ein Rahmen in der Akzentfarbe markiert den Eintrag im Fokus, eine Drehung bewegt ihn, ein Druck tippt ihn an und ein Halten von 1s geht zurück wie das Home-Tag. Ein Druck auf eine Zahl öffnet ihr Ziffernfeld; eine Drehung stellt dann den Wert ein, ein Druck ist OK und ein Halten ABBRECHEN. Ein Druck auf eine Zeile mit Ein/Aus oder Optionen stellt sie durch Drehen ein: Ein Druck behält, ein Halten stellt zurück. Kein 2s-Halten am Panel wird vom Dial aus vollendet.
- Andere Bildschirme nehmen keine Drehung des Dials an. Das Dial zeigt ihren Titel und den Zustand des Prüfstands.

| Zustand | Wann |
|---|---|
| `AUS` | Dial AUS |
| `BLUETOOTH STARTET` | Bluetooth LE startet |
| `KEIN BLUETOOTH AM C6` | der Host hat keinen Sync mit dem C6; er versucht es weiter |
| `C6 AUSGEFALLEN: NEUSTART` | die Verbindung zum C6 ist bis zum Neustart des Panels ausgefallen |
| `BLUETOOTH AUS: C6-FEHLER` | Bluetooth ist aus, nachdem die Verbindung zum C6 beim Start davor fehlschlug, bis zum Neustart des Panels |
| `KEIN DIAL GEBUNDEN` | Bluetooth läuft; kein Dial ist gebunden |
| `SUCHE LÄUFT` | eine Suche läuft |
| `WIRD VERBUNDEN` | das Panel verbindet sich mit dem gebundenen Dial und richtet seinen Dienst ein |
| `GEBUNDEN: KEIN DIAL` | das gebundene Gerät bietet keinen Dial-Dienst |
| `VERBUNDEN, KEIN EREIGNIS` | die Verbindung steht; noch kein EVENT |
| `ANDERES PROTOKOLL 2` | die Firmware des Dials spricht eine andere Protokollversion; nichts, was es sendet, wird genommen |
| `VERBUNDEN` | EVENTs in den letzten 500ms |
| `GESTÖRT` | 500ms kein EVENT |
| `DIAL VERLOREN` | 1000ms kein EVENT, oder die Trennung |

## Das Leistungsmodul

![WIRELESS auf dem LEISTUNGSMODUL-Eintrag, verbunden](view:setup-wireless-pnode)

Das Leistungsmodul ist ein ESP32-C6 mit eigener Zelle, der ein INA228-Board in der Zuleitung des ESC (Electronic Speed Controller, Motorregler) liest und seine Messwerte über Bluetooth LE sendet. Das Modul findet den INA228 auf jeder Adresse von 0x40 bis 0x4F. INA228-Quelle legt fest, wessen INA228 MOTOR & ESC zeigt: den des IOmcu, verkabelt, oder den des Moduls.

| Einstellung | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| Leistungsmodul | EIN, AUS | AUS | Bluetooth LE und die Verbindung zum gebundenen Modul; AUS beendet die Verbindung ohne Fehler |
| INA228-Quelle | WIRED, NODE | WIRED | WIRED: der INA228 des IOmcu ([Sensoren](setup-sensors.md)); NODE: die Messwerte des Leistungsmoduls. Auch bei ausgeschaltetem Modul sichtbar, damit die Quelle auf WIRED zurück kann |
| Modul suchen | `SUCHEN` | | Tippen öffnet [SEARCH](#search) und sucht 10s lang nach den Leistungsmodulen in Reichweite; das Einschalten von SERVO oder MOTOR beendet die Suche, `DURCH EINSCHALTEN BEENDET`; bei SERVO oder MOTOR EIN abgelehnt, mit `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS` im Band |
| Gebundenes Modul | `KEINS` oder der Name des Moduls | `KEINS` | Tippen öffnet [SEARCH](#search) mit der Liste der letzten Suche. Zurücksetzen behält das gebundene Modul |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | der im Modul gespeicherte Name, bis 16 Zeichen A bis Z, 0 bis 9, Leerzeichen, `-`, `_`, `.`. Tippen öffnet die Tastatur; OK schreibt ihn zum Modul, ein leerer Name löscht ihn. Gebundenes Modul und Search zeigen ihn. Nur bei SERVO und MOTOR AUS und verbunden |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft. Tippen listet die Rollen seiner Firmware: Leistung und Auswuchten auf dem C6-Zero, Leistung und Winkel auf dem 1.85 und dem 1.69. Eine Wahl startet das Modul in dieser Rolle neu, und es wechselt in den Eintrag dieser Rolle. Nur bei SERVO und MOTOR AUS und verbunden |
| Modulakku | `3.92V`, `SCHWACH 3.41V`, `KEINE ZELLE`, `LESEFEHLER`, `NICHT VERBUNDEN` | | die Zelle des Moduls aus seinem Status jede 1s; `SCHWACH` unter 3.5V |
| INA228 am Modul | `0x40, 500uΩ 327A`, `SHUNT NICHT LESBAR`, `ADRESSE UNLESBAR`, `FAKTOR UNLESBAR`, `NICHT LESBAR` für mehrere, `NICHT GEFUNDEN`, `NICHT VERBUNDEN` | | die Adresse, auf der das Modul seinen INA228 gefunden hat, der Shunt, den das Modul hält, und der Vollausschlag in A des INA228-Bereichs, in dem er an diesem Shunt misst (ein Strom darüber wird begrenzt), aus seiner INFO nach jedem Verbinden und jeder Shunt-Änderung |
| INA228-Adresse | AUTO, 0x40 bis 0x4F | AUTO | AUTO: das Modul sucht 0x40 bis 0x4F ab; eine feste Adresse: das Modul fragt nur diese. Jeder Schritt mit `<` oder `>` schreibt sie zum Modul. Nur bei SERVO und MOTOR AUS und verbunden |
| Platine | MATEK, XT90, EIGENE WERTE, `WIRD GELESEN`, `NICHT LESBAR`, `MODUL-UPDATE NÖTIG`, `NICHT VERBUNDEN` | MATEK | die Messplatine im Modul. Tippen öffnet die Liste. MATEK setzt Modul-Shunt 200µΩ, Spannungsfaktor 1.000 und Stromrichtung NORMAL; XT90 setzt 500µΩ, 4.030 und UMGEKEHRT. Beide wirken sofort und brauchen kein SPEICHERN. EIGENE WERTE ändert nichts: Stelle die drei Zeilen ein. Mit der falschen Platine zeigt die Spannung ein Viertel der echten und der Strom ein Minus. Die höchste Akkuspannung, die die XT90-Platine verträgt, ist nicht bekannt. Nur bei SERVO und MOTOR AUS und verbundenem Modul. `MODUL-UPDATE NÖTIG`: Die Firmware des Moduls hält keine Werte der Platine, und Spannung und Strom kommen, wie sein INA228 sie misst |
| Modul-Shunt | 50 bis 10000µΩ | 200µΩ | der Shunt des INA228-Boards am Modul; der des MATEK I2C-INA-BM hat 200µΩ. Das Panel schreibt ihn nach jedem Verbinden und jeder Änderung zum Modul, wenn das Modul einen anderen hält; das Modul behält ihn über Neustarts. Messbereich am Modul wählt den Bereich des INA228 dazu; INA228 am Modul zeigt den geltenden Vollausschlag. Jede Änderung löscht die Ladungs- und Energiesummen des Moduls. Das eigene SETUP des Anzeigemoduls setzt den Shunt auch; die letzte Änderung gewinnt, und eine Änderung am Modul kommt bei der nächsten Verbindung in diese Einstellung. Ändert sich bei SERVO oder MOTOR EIN nicht. Ein Modul, dessen Firmware keinen Shunt nimmt: `LEISTUNGSMODUL NIMMT KEINEN SHUNT: FIRMWARE AKTUALISIEREN` im Band |
| Spannungsfaktor | 1.000 bis 10.000 | 1.000 | die Akkuspannung geteilt durch die am INA228, für eine Platine mit Spannungsteiler; im Modul gespeichert. Tippen öffnet das Ziffernfeld. Das Modul korrigiert damit Spannung, Leistung und Energie. Jede Änderung löscht die Ladungs- und Energiesummen des Moduls. Nur bei SERVO und MOTOR AUS und verbundenem Modul |
| Stromrichtung | NORMAL, UMGEKEHRT | NORMAL | das Vorzeichen von Strom und Ladung, im Modul gespeichert. Wähle den anderen Wert, wenn eine Last ein Minus zeigt. Eine Änderung löscht die Summen des Moduls. Nur bei SERVO und MOTOR AUS und verbundenem Modul |
| Messbereich am Modul | AUTO, FINE, COARSE, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | AUTO | der Bereich des INA228, im Modul gespeichert. AUTO: ±40,96mV, solange das über dem Shunt 500A erreicht (50 bis 81µΩ), sonst ±163,84mV. FINE: ±40,96mV, 204,8A bei 200µΩ in Schritten von 0,39mA, 327,68A bei 125µΩ. COARSE: ±163,84mV ab 82µΩ, 819,2A bei 200µΩ, 1310,7A bei 125µΩ. Jeder Schritt mit `<` oder `>` schreibt ihn zum Modul; ein Wechsel des Bereichs löscht die Ladungs- und Energiesummen des Moduls. Nur bei SERVO und MOTOR AUS und verbunden. Ein Modul, dessen Firmware keine Bereichswahl hält: `ALTE FIRMWARE`, und ein Schritt zeigt `MODUL HAT KEINE BEREICHSWAHL: FIRMWARE AKTUALISIEREN` |

Spannungsfaktor, Stromrichtung und Messbereich am Modul stehen unter der Überschrift ERWEITERT.

![WIRELESS auf dem LEISTUNGSMODUL-Eintrag, bis Platine und Modul-Shunt gescrollt](view:setup-wireless-pnode-shunt)

![Modulname getippt: die Namenstastatur](view:setup-wireless-pnode-name)

Mit INA228-Quelle auf NODE:

- Spannung, Strom, Leistung, Spitzen, Ladung und Energie von MOTOR & ESC sind die des Moduls, solange die IOmcu-Verbindung steht. Die eigene Telemetrie des ESC bleibt daneben. Die Spalte `source` des Logs zeigt `node`.
- Ein Messwert, der älter als 300ms ist, gilt als keiner.
- Mit Leistungsmodul EIN und einem gebundenen Modul trägt die Kachel MOTOR & ESC im [Menü](overview.md#die-marke-simuliert) keine Marke SIMULIERT, auch bei ausgeschaltetem INA228 des IOmcu und ohne Verbindung zum Modul.
- Das Einschalten auf MOTOR & ESC oder ESC STICK wird abgelehnt, solange Leistungsmodul AUS ist oder in den letzten 100ms kein Messwert kam, mit `Geht nicht an: Leistungsmodul sendet nicht. Verbinde es oder stelle INA228-Quelle auf WIRED.` im Band. Kann das Modul seinen Shunt, seinen Spannungsfaktor oder die Adresse seines INA228 nicht lesen, zeigt das Band `Geht nicht an: Leistungsmodul liest nicht alles. Stelle Platine und Adresse in WIRELESS neu.` und der Eintrag `MODULWERT NICHT LESBAR`. SERVO und OUTPUTS schalten unabhängig vom Modul ein.
- In einem Lauf von MOTOR & ESC oder ESC STICK wird eine Lücke ohne Messwert bis 300ms überbrückt, einmal in 10s. Eine längere Lücke oder eine zweite innerhalb von 10s schaltet alle Ausgänge aus, und das Band zeigt `LEISTUNGSMODUL IM BETRIEB VERLOREN: ALLES AUS. HOLE ES NÄHER, DANN SCHALTE NEU EIN`. Ein SERVO- oder OUTPUTS-Lauf endet nicht am Modul.
- INA228-Quelle, Modul-Shunt, Modulname, INA228-Adresse, Platine, Spannungsfaktor, Stromrichtung und Messbereich am Modul ändern sich bei SERVO oder MOTOR EIN nicht: `KEINE MODULEINSTELLUNG BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`. Ein Modul, dessen Firmware keinen Namen kennt: `MODUL NIMMT KEINEN NAMEN UND KEINE ADRESSE: FIRMWARE AKTUALISIEREN`.
- Die Messwerte des Moduls speisen keine Schutzfunktion: Stromgrenzen und Abschaltungen lesen ihre eigenen Sensoren.

| Zustand | Wann |
|---|---|
| `AUS` | Leistungsmodul AUS |
| `BLUETOOTH STARTET` | Bluetooth LE startet |
| `KEIN BLUETOOTH AM C6` | der Host hat keinen Sync mit dem C6; er versucht es weiter |
| `C6 AUSGEFALLEN: NEUSTART` | die Verbindung zum C6 ist bis zum Neustart des Panels ausgefallen |
| `BLUETOOTH AUS: C6-FEHLER` | Bluetooth ist aus, nachdem die Verbindung zum C6 beim Start davor fehlschlug, bis zum Neustart des Panels |
| `KEIN MODUL GEBUNDEN` | Bluetooth läuft; kein Modul ist gebunden |
| `SUCHE LÄUFT` | eine Suche läuft |
| `WIRD VERBUNDEN` | das Panel verbindet sich mit dem gebundenen Modul und richtet seinen Dienst ein |
| `KEIN LEISTUNGSMODUL` | das gebundene Gerät bietet keinen BLE-Service für Module, oder es ist ein Auswuchtmodul |
| `VERBUNDEN, KEIN MESSWERT` | die Verbindung steht; noch kein Messwert |
| `ANDERES PROTOKOLL 2` | die Firmware des Moduls spricht eine andere Protokollversion; nichts, was es sendet, wird genommen |
| `INA228-SETUP ABGELEHNT` | das Modul nennt einen Shunt und Bereich, die das Panel nicht umrechnen kann; nichts, was es sendet, wird genommen |
| `KEIN INA228 AM MODUL` | das Modul sendet, aber sein INA228 ist nicht online |
| `MODULWERT NICHT LESBAR` | das Modul kann seinen Shunt, seinen Spannungsfaktor oder die Adresse seines INA228 nicht lesen und sendet keinen Messwert; den Shunt sendet das Panel bei SERVO und MOTOR AUS, der Faktor wartet auf Platine, die Adresse auf INA228-Adresse |
| `VERBUNDEN` | ein Messwert in den letzten 300ms |
| `300ms KEIN MESSWERT` | verbunden, 300ms kein Messwert |
| `MODUL VERLOREN` | die Verbindung brach nach einem Messwert ab |

## Das Auswuchtmodul

![WIRELESS auf dem AUSWUCHTMODUL-Eintrag, berichtet](view:setup-wireless-bal)

Das Auswuchtmodul misst Vibration und Index eines Rotors für [Balance](balance.md#das-auswuchtmodul). Es steuert nichts, daher ist sein Verlust kein Fehler.

| Einstellung | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| Auswuchtmodul | EIN, AUS | AUS | Bluetooth LE und die Verbindung zum gebundenen Modul; AUS beendet die Verbindung |
| Modul suchen | `SUCHEN` | | Tippen öffnet [SEARCH](#search) und sucht 10s lang nach den Auswuchtmodulen in Reichweite, `rcbench-bal-XXXX`; das Einschalten von SERVO oder MOTOR beendet die Suche; bei SERVO oder MOTOR EIN abgelehnt, mit `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS` im Band |
| Gebundenes Modul | `KEINS` oder der Name des Moduls | `KEINS` | Tippen öffnet [SEARCH](#search) mit der Liste der letzten Suche. Zurücksetzen behält das gebundene Modul |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | der im Modul gespeicherte Name, bis 16 Zeichen A bis Z, 0 bis 9, Leerzeichen, `-`, `_`, `.`. Tippen öffnet die Tastatur; OK schreibt ihn zum Modul, ein leerer Name löscht ihn. Gebundenes Modul und Search zeigen ihn. Nur bei SERVO und MOTOR AUS und verbunden |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft. Tippen listet die Rollen seiner Firmware: Leistung und Auswuchten auf dem C6-Zero, Leistung und Winkel auf dem 1.85 und dem 1.69. Eine Wahl startet das Modul in dieser Rolle neu, und es wechselt in den Eintrag dieser Rolle. Nur bei SERVO und MOTOR AUS und verbunden |
| Modulakku | `3.91V`, `3.40V NIEDRIG`, `KEIN WERT`, `--` | | die Zelle des Moduls, aus dem STATUS, den das Modul neben seinen Berichten sendet; NIEDRIG unter 3.50V |
| Testmasse | 0.01g bis 20.00g | 0.50g | die Masse, die für die Testläufe auf [MOTOR & ESC](motor.md#wuchten) aufgeklebt wird |

| Zustand | Wann |
|---|---|
| `KEIN MODUL GEBUNDEN` | Bluetooth läuft; kein Modul ist gebunden |
| `GEBUNDEN: KEIN MODUL` | das gebundene Gerät bietet keinen BLE-Service für Module |
| `VERBUNDEN, LIEST INFO` | die Verbindung steht; INFO wird gelesen |
| `ROLLE 1, PROTOKOLL 1` | das Modul ist kein Auswuchtmodul oder spricht ein anderes Protokoll; nichts, was es sendet, wird übernommen |
| `VERBUNDEN, KEIN BERICHT` | seit 1000ms kein Bericht |
| `BERICHTET` | ein Bericht in den letzten 1000ms |

`AUS`, `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `SUCHE LÄUFT` und `WIRD VERBUNDEN` lesen sich wie beim Dial.

## Das Winkelmodul

![WIRELESS auf dem WINKELMODUL-Eintrag, sendet Winkel](view:setup-wireless-ang)
![Dasselbe, bei Nullpunkt und Nullpunkt löschen](view:setup-wireless-ang-zero)

Das Winkelmodul ist ein Waveshare ESP32-S3-Touch-LCD-1.85 oder ESP32-S3-Touch-LCD-1.69 in seiner Rolle ANGLE, an ein Ruder geklemmt. Es sendet die Winkel des Ruders um seine X- und Y-Achse aus seinem Beschleunigungssensor alle 20ms. Dieser Eintrag zeigt sie; mit Winkelquelle NODE lesen die Servoläufe sie wie die der IMU. Es steuert nichts, sein Verlust allein ist also kein Fehler; ein Lauf, der es liest, endet nach einer Lücke über 300ms mit `NODE antwortet nicht` und bei einer zweiten Lücke innerhalb von 10s mit `NODE 2x in 10s ausgefallen`.

1.69-Modul: Die Zelle des gedruckten Gehäuses, Typ 702030 (380mAh), bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards.

| Einstellung | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| Winkelmodul | EIN, AUS | AUS | Bluetooth LE und die Verbindung zum gebundenen Modul; AUS beendet die Verbindung |
| Modul suchen | `SUCHEN` | | Tippen öffnet [Search](#search) und sucht 10s nach Winkelmodulen in Reichweite, `rcbench-ang-XXXX`; das Einschalten von SERVO oder MOTOR beendet die Suche; bei SERVO oder MOTOR EIN abgelehnt, mit `KEINE MODULSUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS` im Band |
| Gebundenes Modul | `KEINS` oder der Name des Moduls | `KEINS` | Tippen öffnet [Search](#search) mit der Liste der letzten Suche. Zurücksetzen behält das gebundene Modul |
| Modulname | der Name des Moduls, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | der auf dem Modul gespeicherte Name, wie beim Auswuchtmodul |
| Modulrolle | `LEISTUNGSMODUL`, `AUSWUCHTMODUL`, `WINKELMODUL`, `ALTE FIRMWARE`, `NICHT VERBUNDEN` | | die Rolle, in der das Modul läuft. Tippen listet die Rollen seiner Firmware: Leistung und Auswuchten auf dem C6-Zero, Leistung und Winkel auf dem 1.85 und dem 1.69. Eine Wahl startet das Modul in dieser Rolle neu, und es wechselt in den Eintrag dieser Rolle. Nur bei SERVO und MOTOR AUS und verbunden |
| Winkel X, Winkel Y | `+12.34° q 0.98g`, `q 0.42g STEIL`, `--` | | der Winkel ab dem Nullpunkt, 0.01°, und q, die Schwerkraft in der Ebene, in der der Winkel gelesen wird, 1.00g bei waagerechter Achse. `STEIL`: q unter 0.50g, das Modul liest um diese Achse keinen Winkel; lege das Modell so, dass das Scharnier waagerecht liegt. `--`: 300ms kein Frame |
| Modulakku | `3.87V`, `3.40V NIEDRIG`, `KEIN WERT`, `--` | | die Zelle des Moduls aus dem STATUS, den es neben seinen Frames sendet; NIEDRIG unter 3.50V |
| Kalibrierung | `KALIBRIERT`, `NICHT KALIBRIERT`, `--` | | die Kalibrierung des Moduls in 6 Lagen, auf seinem eigenen Bildschirm; ohne sie liegt der Offset bei bis zu 100mg und die Skala bis zu 6% daneben |
| Aufwärmen | `WARTEN +0.4°C/min`, `WARTEN`, `FERTIG`, `--` | | das Aufwärmen des Moduls nach dem Einschalten mit der Rate seiner Chiptemperatur; Nullpunkt ist bis `FERTIG` gesperrt |
| Nullpunkt | | | Tippen nimmt die aktuellen Winkel als 0° und setzt auch den Bildschirm des Moduls auf 0.00°. Gesperrt ohne Winkel, `NOCH KEIN WINKEL: SCHALTE DAS MODUL EIN`, und während das Modul aufwärmt, `MODUL WÄRMT AUF`. Nicht gespeichert: Binden, Lösen und Winkelmodul AUS vergessen ihn. Ein älteres Modul, das den Nullpunkt nicht kennt, lehnt ihn ab: der Nullpunkt bleibt am Panel, die Zeile zeigt `NUR PANEL` und das Band `NULLPUNKT NUR AM PANEL, DAS MODUL IST ZU ALT: AKTUALISIERE ES` |
| Nullpunkt löschen | | | Tippen gibt die Winkel wieder ab dem 0° des Moduls; der Bildschirm des Moduls behält seinen Nullpunkt. Gesperrt, solange keiner gesetzt ist, `KEIN NULLPUNKT GESETZT: NICHTS ZU LÖSCHEN` |
| Modul-Achse | X, Y | X | die Achse, die Winkelquelle NODE liest: das Scharnier längs der X- oder Y-Achse des Moduls. Das Modul hat kein Z. Der eigene Bildschirm des Moduls folgt seiner eigenen Einstellung: [Die Achse an zwei Stellen einstellen](#die-achse-an-zwei-stellen-einstellen) |
| Modul-Vorzeichen | +, - | + | `-` kehrt das Vorzeichen um, das die Läufe lesen |
| Modul-Filter | 1 bis 50 | 1 | der Tiefpass des Panels auf den Winkeln des Moduls, Frames bis 63% eines Sprungs; 1 ist aus |
| Modul-Einschwingzeit | 0,5 bis 10,0s | 0,5s | RUDER AUTO misst, sobald der Winkel so lange innerhalb der Modul-Genauigkeit lag |
| Modul-Genauigkeit | 0,05 bis 1,00° | 0,10° | die größte Spanne des Winkels über die Modul-Einschwingzeit |

Modul-Filter, Modul-Einschwingzeit und Modul-Genauigkeit stehen unter der Überschrift ERWEITERT.

| Zustand | Wann |
|---|---|
| `KEIN MODUL GEBUNDEN` | Bluetooth läuft; kein Modul gebunden |
| `GEBUNDEN: KEIN MODUL` | das gebundene Gerät bietet keinen BLE-Service für Module |
| `VERBUNDEN, LIEST INFO` | die Verbindung steht; INFO wird gelesen |
| `ROLLE 2, PROTOKOLL 1` | das Modul ist kein Winkelmodul oder spricht ein anderes Protokoll; nichts davon wird übernommen |
| `PLATINE 1: KEIN WINKEL` | das Modul nennt die Rolle Winkel auf einer anderen Platine als der 1.85, der 1.69 und dem eingestellten C6-1.47; nichts davon wird übernommen |
| `VERBUNDEN, KEIN WINKEL` | 300ms kein Winkel-Frame |
| `SENDET WINKEL` | ein Winkel-Frame in den letzten 300ms |

Das Panel hält 8 Bluetooth-LE-Verbindungen, eine je Gerät: IMU, Dial, die vier Module, den Etikettendrucker und ein Geräte-Update. Ein C6-Funk-Image aus einem früheren Release hält 5 oder 6 und lehnt den Verbindungsaufbau darüber hinaus ab: ein Druck endet dann sofort mit `FUNK VOLL: SCHALTE EIN GERÄT AUS`. Das Panel aktualisiert seinen C6 nicht selbst; 2s HALTEN: C6-FUNK NEU INSTALLIEREN auf [Einzelne Updates](updates.md#einzelne-updates) installiert das Image mit 8 Verbindungen.

`AUS`, `BLUETOOTH STARTET`, `KEIN BLUETOOTH AM C6`, `C6 AUSGEFALLEN: NEUSTART`, `BLUETOOTH AUS: C6-FEHLER`, `SUCHE LÄUFT` und `WIRD VERBUNDEN` lesen sich wie beim Dial.

### Die Achse an zwei Stellen einstellen

Das Modul hat für seinen eigenen Bildschirm eine eigene Achse, ab Werk X. Das Panel sendet seine Modul-Achse nicht zum Modul und liest die des Moduls nicht. Mit Y nur am Panel ist der Lauf richtig, und der Bildschirm des Moduls zeigt einen anderen Winkel.

1. Stelle am Panel Modul-Achse auf die Achse längs des Scharniers.
2. Stelle am Modul denselben Buchstaben ein: SETUP > MONTAGE > MODULACHSE. Auch die Android-App stellt sie ein.
3. Tippe auf Nullpunkt, bewege das Ruder und vergleiche den großen Winkel des Moduls mit Winkel X oder Winkel Y am Panel.

Modul-Vorzeichen `-` kehrt nur den Winkel der Läufe um, nicht den Bildschirm des Moduls.

## Das Servo Modul

![WIRELESS beim Eintrag SERVO MODUL: Board 4, Modulsignal EIN, die Schiene ein](view:setup-wireless-srv)
![Dasselbe Modul bei Modulsignal AUS, bei den Zeilen Signal einschalten und Signal ausschalten](view:setup-wireless-srv-arm)

Das Servo Modul ist eine Anzeigeplatine, ein ES3C28P, neben ihrem eigenen IOmcu (Board 3, der Core2350B, oder Board 4, das Servo Modul(9x)). Das Panel sendet ihm alle 50ms ein Keep-alive, solange das Panel läuft und kein STOP gesetzt ist; dieses Keep-alive ist die Heartbeat-Leitung des Moduls. Ohne es lehnt der IOmcu des Moduls das Modulsignal, die Schiene und jeden Port ab. Das Modul beendet seinen Heartbeat 300ms nach dem letzten Keep-alive, und ein STOP am Panel erreicht es sofort: das Modul hält STOP und schaltet alle Ausgänge aus.

| Einstellung | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| Servo Modul | EIN, AUS | AUS | Bluetooth LE und die Verbindung zum gebundenen Modul; AUS beendet sie, und das Modul hält PANEL WEG |
| Modul suchen | `SUCHEN` | | Tippen öffnet [Search](#search) und sucht 10s nach Servo Modulen in Reichweite, `rcbench-srv-XXXX`; abgelehnt bei SERVO oder MOTOR EIN oder solange das Modul einen Ausgang ein hat |
| Gebundenes Modul | `KEINS` oder der Name des Moduls | `KEINS` | Tippen öffnet [Search](#search) mit der Liste der letzten Suche. Zurücksetzen behält das gebundene Modul |
| Bond | `KEIN BOND`, `PRÜFT`, `BONDED`, `WEG: NEU KOPPELN`, `KOPPELT`, die Zahl und die Restsekunden, `WARTET AUF MODUL`, `FEHLGESCHLAGEN` | | ob die Verbindung mit dem Schlüssel verschlüsselt ist, den beide Seiten halten |
| Modul koppeln | | | 2s halten; solange die Zahl steht, heißt die Zeile `Gleiche Zahl`. Erstes Koppeln, am Modul: neu starten, `MENÜ` in 10s tippen, `BOND >` tippen, `KOPPELN` 2s halten. Dann `Modul koppeln` im 30s-Fenster des Moduls halten und die Zahl auf beiden Bildschirmen vergleichen. Grau ohne Verbindung (`KEIN LINK ZUM MODUL`), während eines Koppelns und solange das Modulsignal EIN ist oder seine Schiene oder ein Port ein ist. `KEIN KOPPELN, LÖSCHEN, LÖSEN: SCHALTE ALLES AUS, VERLASSE PROGRAMMIERUNGEN`: SERVO oder MOTOR ist EIN, eine Versorgung ist ein oder eine Programmierung aktiv |
| Bond löschen | | | 2s halten: löscht den Schlüssel des Panels; grau und abgelehnt wie Modul koppeln, ohne Verbindung aber nicht grau |
| Modulverbindung | `VERBUNDEN, HB EIN`, `ERST MODULSIGNAL`, `PANEL WEG, HB AUS`, `STOP, HB AUS`, `--` | | die Sicht des Moduls auf das Panel und ob seine Heartbeat-Leitung läuft; `ERST MODULSIGNAL`: das Modul nimmt die Verbindung erst an, wenn du auf seinem Bildschirm das Einschalten hältst |
| IOmcu-Board | `4 SERVO MODUL(9x) 4.47`, `3 CORE2350B 4.45`, `KEINER`, `IOMCU VERLOREN`, `--` | | das Board hinter dem Modul und sein Link-Protokoll |
| Modulzustand | `SIGNAL AUS`, `AM MODUL HALTEN`, `WARTET`, `SCHALTET EIN`, `SIGNAL EIN` | | das Modulsignal und sein Einschalten; `AM MODUL HALTEN`, solange die Karte EINSCHALTEN? des Moduls wartet |
| Schiene | `AUS`, `SCHIENE STARTET`, `EIN 6.02V`, `AUSGELÖST 0x1000` | | die Servoschiene und ihre Spannung |
| Eingang | `14.95V`, `--` | | die Spannung, die die Schiene speist |
| Ports ein | `S1 S3`, `KEINE` | | die eingeschalteten Ports |
| Fehler | `KEINE`, `0x0004` | | die Fehler des IOmcu |
| Signal einschalten | | | 2s halten: das Modul zeigt seine Karte EINSCHALTEN?; 2s Halten auf dem Bildschirm des Moduls binnen 10s schaltet das Modulsignal ein, das beendet STOP oder PANEL WEG am Modul. Das Band liest `AM SERVO MODUL BESTÄTIGEN: 2s AUF SEINEM BILDSCHIRM HALTEN, BINNEN 10s`. Auf einer gebundenen Verbindung bei APP MODE ein des Moduls schaltet das Modul sein Signal sofort ein, ohne seine Karte. Gesperrt ohne Zustand vom Modul und solange am Panel ein STOP gesetzt ist |
| Signal ausschalten | | | Tippen: schaltet das Modulsignal aus; die Schiene bleibt, wie sie ist |

`--`: 500ms kein Zustand vom Modul. Das Wort des Eintrags nennt zuerst, was ein ist: `SIGNAL EIN` in Rot, `AM SERVO MODUL BESTÄTIGEN`, `SCHIENE STARTET` in Gelb, `SCHIENE EIN` in Rot mit einem Blitz, `PORTS EIN` ohne Farbe bei ausgeschalteter Schiene, dann `VERBUNDEN`, `STANDALONE`, `PANEL WEG` oder `STOP`. Ein Modul, das verloren geht, während ein Ausgang ein war, ist ein Fehler: am Prüfstand gehen alle Ausgänge aus, `SERVO MODUL VERLOREN, AUSGANG WAR EIN: HOLE ES NÄHER. STOP, 2s HALTEN, DANN NEU EIN`. Das Modul nimmt die Verbindung des Panels erst an, wenn du auf seinem eigenen Bildschirm das Einschalten hältst; nach einem STOP läuft der Heartbeat des Moduls erst nach dem Halten von Modulsignal EIN und dem Halten am Modul wieder; Modulsignal AUS schaltet das Signal danach wieder aus.

## Der Etikettendrucker

![WIRELESS auf dem DRUCKER-Eintrag, die Rolle gelesen](view:printer-idle)
![Ein Etikett, beendet mit DECKEL OFFEN](view:printer-error)
![Die Treiberliste](view:printer-driver)

Der Drucker druckt die Servo-Etiketten von DRUCKEN im SERVO-ETIKETT ([Servo-Einstellungen](servo-settings.md)). Er hat keinen Schalter: das Panel verbindet sich für eine Anfrage und beendet die Verbindung 30s nach seiner letzten Antwort. Eine Anfrage wird während eines Geräte-Updates abgelehnt, ein Update während einer Anfrage oder einer Druckersuche. Eine Druckerdatei beschreibt jeden Drucker: die eingebaute `supvan-t50m-pro.prn` und bis zu 16 Dateien auf der Karte in `BENCH/PRINTER/CONF`. Eine Suche listet jedes Gerät, zu dem eine Datei passt, mit dem Namen der Datei; der T50M Pro zeigt keinen Dienst an, so listet seine Datei die Geräte, deren öffentliche Adresse mit `A4:93:40` beginnt. Eine Suche ohne Treffer zeigt `KEINE DRUCKERDATEI PASST (n GEHÖRT): SIEHE UPDATES`. Das Druckerbündel des Release enthält außerdem `orgsta-s001.prn` für den ORGSTA S001: sie passt zu einem Gerät namens `S001`, dessen öffentliche Adresse mit `06:09:13` beginnt; seine 12mm breiten Etiketten tragen den Code mit 3 Punkten je Modul und darunter Name des Prüflings oder die ID.

| Zeile | Was sie zeigt oder tut |
|---|---|
| Drucker suchen | `SUCHEN`, `SUCHE LÄUFT`, `n GEFUNDEN`, `KEINS GEFUNDEN`, `DURCH EINSCHALTEN BEENDET`; Tippen öffnet [Search](#search) und sucht 10s. Abgelehnt bei SERVO oder MOTOR EIN, während eines Drucks oder Geräte-Updates und während einer Suche, der Grund im Band |
| Gebundener Drucker | sein Name, sonst seine Adresse, sonst `KEINS`; Tippen öffnet [Search](#search) mit der Liste der letzten Suche |
| Treiber | die genutzte Druckerdatei, `T50M PRO V1 EINGEBAUT` oder `NIIMBOT B1 V2 KARTE`; `KEINE DRUCKERDATEI: SIEHE UPDATES` oder `DATEIFEHLER E07 ZEILE 12` einer abgelehnten Datei. Tippen öffnet die Treiberliste: die geltenden Dateien, die zum gebundenen Drucker am besten passende zuerst (Tippen nimmt eine), die abgelehnten Dateien mit Code und Zeile, zuletzt DATEIEN NEU LESEN, das den Kartenordner neu liest |
| Adresse | die gebundene Adresse, `A4:93:40:30:FA:71 P` |
| Zustand | `NICHT GEBUNDEN`, `BEREIT`, `VERBUNDEN`, die Phase der Anfrage (`SENDET 3/5`) oder ihr Ergebnis (`GEDRUCKT, 293 ÜBRIG`, `DECKEL OFFEN`) |
| Rolle | `40x30mm ABST. 3mm`, wie der Drucker sie meldet, `KEIN ETIKETT: LEGE EINE ROLLE EIN`; bei einer Datei mit festen Rollen listet Tippen sie |
| Etiketten übrig | der Zähler des Druckers |
| Drucker lesen | liest Rolle und übrige Etiketten |
| Testetikett | druckt das Testetikett des Bench; nur bei SERVO und MOTOR AUS |

Drucker lesen und Testetikett sind ohne gebundenen Drucker, während einer Anfrage und während eines Updates gesperrt; die Hilfezeile nennt den Grund. Öffnen des Eintrags mit gebundenem Drucker liest seine Rolle einmal. Eine Anfrage, die mit einem Fehler endet, zeigt ihren Text im Band. DRUCKER ZURÜCKSETZEN behält die Bindung. Eine Kartendatei mit der ID der eingebauten und höherer Version ersetzt die eingebaute Datei; eine abgelehnte lässt sie. Ohne Datei mit der ID des Treibers endet ein Druck mit `KEINE DRUCKERDATEI: SIEHE UPDATES` und baut keine Verbindung auf.

## Search

![SEARCH beim Leistungsmodul, zwei Module gefunden](view:setup-wireless-search)
![SEARCH für den Drucker während einer Suche](view:printer-search)

![SEARCH bei der IMU, zwei Sensoren gefunden, vier andere Geräte ausgeblendet](view:setup-wireless-imu-search)

SEARCH findet und bindet die IMU, das Dial, das Leistungsmodul, das Auswuchtmodul, das Winkelmodul, das Servo Modul oder den Etikettendrucker. Sensor suchen, Dial suchen, Modul suchen und Drucker suchen öffnen es und suchen 10s lang; Gebundener Sensor, Gebundenes Dial, Gebundenes Modul und Gebundener Drucker öffnen es mit der Liste der letzten Suche. Die Suche der IMU listet die Geräte, die den Dienst des WitMotion-Sensors anbieten; das Funkmodul des Sensors heißt `HC-06`. Bindung und BINDUNG LÖSEN des Druckers werden während eines Drucks oder Geräte-Updates abgelehnt. Eine abgelehnte Suche nennt den Grund im Band, und SEARCH öffnet mit der letzten Liste. Das Home-Feld führt zurück zu WIRELESS auf den Eintrag des Geräts.

- Die Zeile über der Liste: `SUCHE LÄUFT: NOCH 7s`, `2 GEFUNDEN: ZUM BINDEN EINES ANTIPPEN`, `KEINS GEFUNDEN`, `DURCH EINSCHALTEN BEENDET` oder `NOCH KEINE SUCHE: AKTUALISIEREN ANTIPPEN`.
- Die Liste: bis zu 8 Geräte, das stärkste zuerst, jedes mit Name oder Adresse und Signal in dBm. Das gebundene ist hervorgehoben. Die Liste leert sich beim Start einer Suche und füllt sich an ihrem Ende.
- Rechts: die Art des Geräts, seine Verbindung, das gebundene Gerät mit seiner Adresse unter dem Namen (`P` öffentlich, `R` zufällig) und AKTUALISIEREN, eine neue Suche von 10s. AKTUALISIEREN ist grau, solange eine Suche läuft. Bei der IMU die Geräte, die die letzte Suche hörte und nicht listete: `4 ANDERE GERÄTE AUSGEBLENDET`.

![Die Bindungsfrage](view:setup-wireless-search-bind)

Tippe auf ein Gerät, um es zu binden: Die Frage zeigt Name, Adresse und Signal und das Gerät, das es ersetzt. BINDEN bindet es, von selbst gespeichert, sobald SERVO und MOTOR AUS sind, und SEARCH bleibt und hebt es hervor, sobald es gebunden ist. ABBRECHEN oder das Home-Feld binden nichts. BINDEN bindet nichts, solange eine Suche läuft, `SUCHE LÄUFT: DAS MODUL NACH DEM ENDE WÄHLEN`, oder wenn eine neue Suche die Liste unter der Frage änderte, `MODUL NICHT GEBUNDEN, LISTE GEÄNDERT: WÄHLE ES ERNEUT`; die Texte des Dials nennen das Dial, die der IMU den Sensor. BINDEN der IMU bindet nichts, während ihre Kalibrierung läuft oder Bluetooth LE startet, `JETZT KEINE BINDUNG, KALIBRIERUNG LÄUFT ODER BLUETOOTH STARTET: WARTE`. Nach einem Binden verbindet sich das Panel sofort mit dem Sensor und nach einer verlorenen Verbindung nach 1s erneut.

### Bindung lösen

`2s HALTEN: BINDUNG LÖSEN`, unter AKTUALISIEREN, vergisst das gebundene Gerät. Halte es 2s: Die Verbindung endet, SETUP behält kein Gerät, von selbst gespeichert, sobald SERVO und MOTOR AUS sind, und die Karte zeigt `KEINS`. Vor 2s losgelassen, löst es nichts. Ist nichts gebunden, ist der Knopf grau, und Tippen zeigt `NICHTS GEBUNDEN: KEINE BINDUNG ZU LÖSEN`. Um das Gerät wieder zu nutzen, suche und binde es.

BINDUNG LÖSEN geht auch bei SERVO oder MOTOR EIN, außer beim Servo Modul: Dort wird es abgelehnt, solange SERVO oder MOTOR EIN ist oder ein Ausgang, eine Programmierung oder das Modul aktiv ist. Ein Lauf, der das Gerät nutzt, trifft es wie eine verlorene Verbindung:

- Dial: sofort verloren; bei SERVO oder MOTOR EIN ist das ein Fehler, und jeder Ausgang geht aus.
- Leistungsmodul: Ein Lauf, der seinen INA228 liest, bekommt keinen Messwert und endet nach 300ms als Fehler, jeder Ausgang aus.
- Auswuchtmodul: Seine Messwerte veralten.
- Winkelmodul: Ein Lauf, der seinen Winkel liest, trifft eine Lücke über 300ms und endet mit `NODE antwortet nicht`.
- IMU: Ein Lauf, der ihren Winkel liest, trifft eine Lücke über 300ms und endet mit `IMU antwortet nicht`.

## Verwandte Seiten

- [Setup](setup.md)
- [Die Bildschirmhilfe](band.md#die-bildschirmhilfe)
- [Sensoren](setup-sensors.md)
- [Motor und ESC](motor.md)
- [Balance](balance.md)
- [Servo](servo.md)
- [Sensormodul](https://github.com/subtilitas/rcbench/wiki/Nodes-de#das-panel)
