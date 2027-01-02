---
screen: MOTOR
title: Motor und ESC
order: 10
---

# Motor und ESC

MOTOR & ESC steuert einen ESC (Electronic Speed Controller) und zeichnet Spannung, Strom, Leistung und Drehzahl eines Laufs über der Zeit auf. Öffne die Seite über die Kachel MOTOR & ESC im [Menü](overview.md). Sie beginnt immer mit LIVE. Zum ersten Mal hier? [Motor anschließen und testen](https://github.com/subtilitas/rcbench/wiki/FirstMotor-de) zeigt jeden Schritt mit Bildern.

## Der Aufbau

Die obere Leiste bietet zwei Aufgaben: LIVE und PROGRAMMIEREN. Tippe auf eine Aufgabe, um zu wechseln. LIVE behält dabei die gewählte Ansicht, GRAFIK, TABELLE oder WUCHTEN. LOG UMBENENNEN rechts in der Leiste gibt dem letzten MOTOR-Log ein Label ([Das Log eines Laufs](#das-log-eines-laufs)).

| Aufgabe | Linke Spalte |
|---|---|
| LIVE | Grafik oder Tabelle und Gasregler |
| PROGRAMMIEREN | Liste der ESC-Programmierer ([Programmieren](#programmieren)) |

Die rechte Spalte ist bei beiden Aufgaben gleich: die Temperaturen in einer Zeile, vier Anzeigen und die Karte STEUERUNG mit Summen in der Titelzeile, ZIEL und SPITZENWERTE ZURÜCKSETZEN. Eine unter PROGRAMMIEREN geöffnete Sitzung verdeckt beide Spalten und die Fußleiste.

Die Fußleiste unten hat drei Felder:

| Feld | Was es tut |
|---|---|
| MOTOR & ESC | der Name der Seite; darunter Protokoll und Pins des Gases, `KEIN MOTOR-PIN` in der Warnfarbe ohne Pin |
| MOTOR EIN / MOTOR AUS | 2s halten schaltet ein, ein Druck schaltet aus ([Ein Lauf](#ein-lauf)) |
| OPTIONEN | öffnet die [Motor-Optionen](motor-settings.md): Akku, Motor und Gasausgang; grau, solange SERVO oder MOTOR EIN ist |

Das Home-Feld oben links führt jeweils eine Ebene zurück:

| Ausgangspunkt | Ziel des Home-Felds |
|---|---|
| Tastenfeld über der Optionsliste | die Liste; der Wert bleibt unverändert |
| die Optionsliste | LIVE oder PROGRAMMIEREN; vorher die Frage nach einer ungespeicherten Änderung |
| Sitzung auf PROGRAMMIEREN | eine Ebene höher in der Sitzung, dann zur Liste von PROGRAMMIEREN |
| Tastatur von LOG UMBENENNEN | LIVE oder Liste von PROGRAMMIEREN; nichts wird umbenannt |
| LIVE oder Liste von PROGRAMMIEREN | Menü; der MOTOR geht aus |

## Programmieren

![Die Liste von PROGRAMMIEREN](view:motor-program)

PROGRAMMIEREN bietet drei Wege zur ESC-Programmierung. `ESCs per Gasknüppel` öffnet [ESC STICK](motor-stick.md) und steuert die als Gas zugeordneten Pins. `AM32, Bluejay, BLHeli_S, ESCape32`, rechts mit `SIGNALLEITUNG`, öffnet die [Programmierung über die Signalleitung](motor-wire.md). `YGE-ESCs`, rechts mit `OPENYGE`, öffnet [die YGE-Sitzung](motor-yge.md). Diese beiden Zeilen bleiben gedimmt, bis der IOmcu die benötigte Fähigkeit meldet. Solange der Prüfstand keinen Stick-Lauf tragen kann, nennt die Gasknüppel-Zeile den ersten Grund in der Warnfarbe, etwa `START BRAUCHT PD MINI` oder `KEINE PIEPTONQUELLE`, und öffnet ESC STICK trotzdem; die Herstellerliste zeigt dasselbe Kennzeichen in ihrer Kopfzeile.

ESC STICK verdeckt beide Spalten und die Fußleiste. Anstelle der Reiter erscheint ein einzeiliger Ausgangsstreifen:

`ZIEL GPIO 0 GPIO 1 DSHOT300   NETZTEIL 7.60V  1.00A   MOTOR AUS`

- ZIEL: Protokoll und Pins des Laufs. Die Warnfarbe erscheint, wenn kein Pin zugeordnet ist oder die Zuordnung noch nicht ausgelesen wurde.
- NETZTEIL: Ausgangsmesswerte des PD mini, `NETZTEIL EIN` ohne Messwerte, `NETZTEIL AUS` oder `NETZTEIL --`, wenn das Netzteil nicht antwortet.
- MOTOR AUS oder MOTOR EIN: ob das Gas Pulse bekommt.

Solange ESC STICK geöffnet ist, lassen sich MOTOR EIN und die Reiter nicht drücken. Beim Öffnen geht der MOTOR aus, falls er EIN ist. Das Verlassen von MOTOR & ESC beendet den Lauf, schaltet den MOTOR aus und schließt ESC STICK.

## Vor dem ersten Lauf

![Verbindung steht, noch kein Lauf, kein Motor-Pin zugeordnet](view:motor-idle)

- Bis zum ersten MOTOR EIN lautet die Beschriftung der Grafik `TELEMETRIE INAKTIV`; die Grafik zeigt `Noch kein Lauf aufgezeichnet.`.
- Bei MOTOR AUS steht unter dem Balken `ZUERST EINSCHALTEN`. Der Balken und die Tasten `-1` und `+1` sind gedimmt und nehmen keine Eingabe an.
- Die Anzeigen zeigen `---`, solange kein Wert gemeldet wurde.
- ZIEL zeigt `KEIN MOTOR-PIN` in der Warnfarbe, wenn die Zuordnung ausgelesen wurde und kein Motor-Pin zugeordnet ist. Ordne unter [Ausgänge](outputs.md) einen Pin zu.

## ZIEL

ZIEL oben auf der Karte STEUERUNG nennt die Gasausgänge nach Pin und Protokoll: `GPIO 0 GPIO 1 DSHOT300`, am rbmod-Carrier `J2-1,2 DSHOT300`. Es sind die Pins, die unter [Ausgänge](outputs.md) als MOTOR PWM oder mit einem DShot-Protokoll zugeordnet sind. Das Wertefeld fasst 25 Zeichen. Passt die Pin-Liste nicht hinein, ersetzt eine Anzahl die übrigen Pins: `GPIO 0 GPIO 1 +6 DSHOT300`.

| ZIEL zeigt | Bedingung |
|---|---|
| `GPIO 0 GPIO 1 DSHOT300` | Protokoll und Gas-Pins in Pin-Reihenfolge |
| `GPIO 0 GPIO 4 GEMISCHT` | Die Gas-Pins nutzen mindestens zwei Protokolle, oder einer nutzt eine Pulsrate, die keinem Protokoll auf OUTPUTS entspricht. |
| `GPIO 0 GPIO 1` | Alle Gas-Pins nutzen Pulsraten, die keinem Protokoll auf OUTPUTS entsprechen. |
| `KEIN MOTOR-PIN` | Zuordnung ausgelesen, kein Motor-Pin zugeordnet; Warnfarbe |
| `PINS NICHT AUSGELESEN` | Verbindung unterbrochen, Pages nicht ausgelesen oder keine Pin-Karte für die Platine vorhanden; Warnfarbe |

Tippe auf ZIEL, um [Ausgänge](outputs.md) beim zugeordneten Gas-Protokoll zu öffnen. Bei mehreren Protokollen oder unbekanntem Protokoll öffnet sich die Übersicht. Wie bei jedem Verlassen von MOTOR & ESC geht der MOTOR aus. Das Home-Feld auf OUTPUTS führt zu der Aufgabe zurück, von der du gekommen bist.

ZIEL erscheint gesperrt und nimmt keinen Tipp an:

- solange MOTOR oder SERVO EIN ist oder das Ein- oder Ausschalten auf Antwort wartet;
- solange MOTOR EIN gehalten wird;
- solange die [Servoprogrammierung](servo-programmer.md) einen Port belegt.

MOTOR EIN schaltet die gesamte Gruppe der Gasausgänge ein, auch Pins, die hier nicht genannt sind.

## Ein Lauf

![Ein Lauf bei MOTOR EIN ohne IOmcu: SIM und das Wasserzeichen SIMULATION](view:motor)

1. Halte MOTOR EIN 2s. Die Füllung geht von Grün nach Rot über. Am Ende des Übergangs geht der MOTOR an. Lässt du früher los, ändert sich der Zustand nicht, und das Alarmband zeigt `Halte 2s, um einzuschalten.`.
2. Ziehe den Gasregler. Er folgt dem Weg des Fingers und springt nicht zur Stelle, an der du aufsetzt. `-1` und `+1` ändern den Wert um einen Prozentpunkt.
3. Tippe auf MOTOR AUS oder drücke STOP, um den Lauf zu beenden. Beide stoppen den Ausgang sofort, ohne Rampe, und setzen Gas auf 0%. Bei MOTOR AUS bleiben ESC-Akku und Netzteil an.

Bei MOTOR EIN lautet die Beschriftung der Grafik `TELEMETRIE LIVE`; am rechten Rand steht `JETZT`. MOTOR EIN erscheint gesperrt, solange die [Servoprogrammierung](servo-programmer.md) einen Port belegt.

| Bedienelement | MOTOR AUS | MOTOR EIN |
|---|---|---|
| Balken | gesperrt und gedimmt | bewegt den Gasregler um den Weg des Fingers |
| `-1`, `+1` | gesperrt und gedimmt | ändern den Wert um einen Prozentpunkt |
| Drehknopf | gesperrt; Drehungen werden verworfen | ändert Gas ausgehend vom aktuellen Wert |
| MOTOR EIN, MOTOR AUS | MOTOR EIN: schaltet nach 2s Halten ein | MOTOR AUS: schaltet beim Aufsetzen aus |
| SPITZENWERTE ZURÜCKSETZEN | löscht die Spitzenmarken | löscht die Spitzenmarken |
| GRAFIK, TABELLE, WUCHTEN | wechseln die Ansicht von LIVE | wechseln die Ansicht von LIVE |

Beim Verlassen der Seite, auch über ZIEL, schaltet der Prüfstand den MOTOR aus und setzt Gas auf 0%. Dasselbe geschieht bei Verbindungsverlust oder ausbleibender Antwort des Touch-Controllers.

Solange kein IOmcu antwortet, zeigt das Band SIM, und SIMULATION steht quer über der Seite. Alle Werte stammen dann aus dem Panelmodell. SETUP, PANEL, Demo-Modus EIN blendet das Wasserzeichen SIMULATION aus; SIM bleibt.

## Ein gehaltener Lauf

![Die Grafik hält den Lauf nach MOTOR AUS](view:motor-held)

Beim Ausschalten friert die Grafik ein. Ihre Beschriftung lautet `LETZTE TELEMETRIE`, am rechten Rand steht `ENDE`. Das nächste MOTOR EIN löscht sie. Mit 600 Spalten bei 20 Messungen pro Sekunde deckt sie 30,0s ab. Bei längeren Läufen zeigt sie die letzten 30,0s; die CSV-Datei (Comma-Separated Values) auf der Karte enthält den gesamten Lauf.

Die Anzeigen, die Ansicht TABELLE, die Summen und der Temperaturstreifen bleiben immer live, bei MOTOR EIN und MOTOR AUS.

## Die Abfragerate und die Temperaturen

Auf LIVE stehen GRAFIK, TABELLE und WUCHTEN unter dem Titel der Telemetriekarte, daneben die Abfragerate und die Fehlerzahl der Verbindung. Hat der IOmcu seit dem Einschalten Link-Frames abgelehnt, erscheint deren Anzahl in der Zeile darunter. Über der rechten Spalte stehen bei jeder Aufgabe drei Temperaturen: ESC und MOT aus der Prüfstands-Page des IOmcu, MCU vom ESP32-P4-Chip im Panel.

![37 abgelehnte Link-Frames in der Zeile](view:motor-refused)

## TABELLE

![Die Ansicht TABELLE mit einem INA228 als Quelle](view:motor-table)

TABELLE zeigt Spannung, Strom, Leistung und Drehzahl mit ihren Spitzenwerten. Ohne gemeldeten Wert steht beim jeweiligen Kanal `--`.

- Ist der INA228 unter SETUP, SENSORS eingeschaltet und antwortet er, liefert er Spannung, Strom und Leistung. Es sind die Mittelwerte des letzten Messfensters von 50ms im IOmcu, ausgelesen mit 20Hz. Die Überschrift lautet `INA228`.
- `ÜBERSTEUERT` folgt der Überschrift, wenn ein Strommesswert die Messbereichsgrenze erreicht hat. Strom und Leistung sind dann Grenzwerte, keine gemessenen Werte.
- `<-0.5A` beim Strom heißt: Er fließt mit 0,5A oder mehr rückwärts durch den INA228; die Leistung zeigt dann `--`. Stelle [Platine oder Stromrichtung](setup-sensors.md#die-platine-des-ina228) einmal ein.
- `ESC MELDET` zeigt Spannung und Strom aus der ESC-Telemetrie. `Abw.` ist der ESC-Wert minus dem INA228-Wert.
- Ohne INA228 stammen die Werte aus der ESC-Telemetrie; `ESC MELDET` entfällt.
- Die Drehzahl stammt aus der bidirektionalen DShot-Telemetrie. Nicht gemessene Größen bleiben leer und werden nicht simuliert.

## WUCHTEN

![WUCHTEN mit beiden Läufen der Zwei-Lauf-Methode](view:motor-balance)

WUCHTEN nimmt die Läufe einer Auswuchtung mit dem Auswuchtmodul auf ([Balance](balance.md#das-auswuchtmodul)). Die Tasten wirken beim Drücken und steuern keinen Ausgang, daher gehen sie auch bei MOTOR EIN.

- Die obere Zeile nennt die eine nächste Handlung, und die zu drückende Taste ist grün: `1 BLÄTTER, PROPELLER/EDF WÄHLEN, MOTOR SELBST MIT FESTEM GAS LAUFEN LASSEN`, `2 GAS RUHIG HALTEN, REFERENZ DRÜCKEN`, `3 STOP, 0.50g AUF BLATT 1 KLEBEN, GLEICHES GAS, TEST 0° DRÜCKEN` und am Ende `FERTIG: TESTMASSE AB, 0.35g HINZU ZWISCHEN 2 UND 1`. Ein abgebrochener Lauf nennt seinen Grund und die Taste, die erneut zu drücken ist.
- Die Zeile darunter zeigt Vibration, Winkel, Drehzahl und Signal des Moduls, rechts die Testmasse. Ein Bericht, der älter als 1000ms ist, oder eine abgerissene Verbindung zeigt `--`. Bei Auswuchtmodul AUS oder ohne gebundenes Modul nimmt AUSWUCHTMODUL die Reihe der Lauftasten ein; bei MOTOR AUS öffnet es den Eintrag des Moduls in [SETUP](setup.md) > WIRELESS.
- `-`, die Blattzahl und `+` (2 bis 12) sowie PROPELLER und EDF sind die der Kachel BALANCE: eine Änderung auf einem der beiden Bildschirme zeigt der andere. Ein Tipp auf die Zahl öffnet bei MOTOR AUS ihr Tastenfeld.
- 2 LÄUFE: REFERENZ ohne Testmasse, dann TEST 0° mit der Testmasse auf Linie mit Blatt 1. Braucht die Indexmarke. 4 LÄUFE: REFERENZ, dann die Testmasse bei 0°, 120° und 240° ab Blatt 1, gegen die Drehrichtung. 3 LÄUFE (2 Blätter, ohne Index): OHNE, dann ein Klebestreifen auf Blatt A (STREIFEN A), dann derselbe Streifen auf Blatt B (STREIFEN B); das Ergebnis nennt das Blatt und die Masse in g und in Streifen ([Auswuchten](balance.md)).
- Jede Taste nimmt die nächsten 8 Berichte auf, 2s, bei gleichem Gas. Unter der Taste: `LÄUFT n/8`, das Ergebnis oder `KEIN BERICHT`, `SENSORFEHLER`, `ÜBERSTEUERT`, `DREHZAHLBEREICH`, `INDEXFEHLER`, `MODUS GEÄNDERT` (ein Bericht, den das Modul als unbrauchbar kennzeichnet, beendet den Lauf sofort), `DREHZAHL NÖTIG` (keine Drehzahl geschrieben, und zwei Spitzen sind die Harmonische der jeweils anderen: Drehzahl eintippen), `KEINE UMDREHUNG`, `KEIN INDEX`, `DREHZAHL GEÄNDERT` (mehr als 5%) oder unter einem Testlauf `ANDERE DREHZAHL`: seine mittlere Drehzahl weicht mehr als 5% von der der Referenz ab, und nur Läufe einer Drehzahl ergeben ein Ergebnis. Erneut drücken nimmt den Lauf neu auf.
- Der erste Lauf (REFERENZ, oder OHNE bei 3 LÄUFE) setzt die Grenze der Läufe danach: sein Gas. Eine orange Marke auf dem Balken GAS zeigt sie, mehr bekommt der Motor nicht, und die Zeile unter dem Balken nennt `GRENZE`, `BALKEN` und `AUSGANG`. Zieh das Gas bis zur Marke. Nach LÖSCHEN bleibt die Grenze bis MOTOR AUS. `Grenze beim WUCHTEN` in OPTIONEN schaltet sie, ab Werk EIN.
- LÖSCHEN leert alle Läufe. Ebenso leeren sie die andere Methode, BLÄTTER, PROPELLER oder EDF, Auswuchtmodul AUS oder EIN, ein anderes gebundenes Modul und ein Neustart des Moduls. Eine abgerissene Verbindung und ein erneutes Verbinden desselben Moduls behalten die Läufe.
- Sind alle Läufe aufgenommen: `FERTIG: TESTMASSE AB, 0.35g HINZU ZWISCHEN 1 UND 2` und eine Zeile in `BENCH/BALANCE/BALANCE.CSV`. Die Zeile darunter sagt `Geschrieben` oder `NICHT geschrieben`. Eine neue Testmasse löst die Läufe neu und schreibt eine neue Zeile. `SCHWACH`, `OHNE WIRKUNG`, `LÄUFE PASSEN NICHT` oder `KEIN ERGEBNIS` nennen, warum das Ergebnis zweifelhaft ist oder fehlt.

## kV, rpm/V und WIRK.

Der Kopf der Grafik zeigt Nenn-kV, gemessene Drehzahl je Volt und WIRK. (geschätzter Wirkungsgrad). WIRK. ist die gemessene Drehzahl je Volt geteilt durch Nenn-kV, begrenzt auf 199%. Stelle `Nenn-kV` in der Optionsliste von MOTOR & ESC ein: 0 bis 10000rpm/V, Vorgabe 0. Bei 0 bleibt das kV-Feld leer, und WIRK. entfällt. WIRK. berücksichtigt nur Kupferverluste einschließlich der ESC-Verluste. Es ist daher eine obere Grenze, kein Wirkungsgrad an der Welle.

## Das Log eines Laufs

Ist Auto-Aufzeichnungen unter [SETUP](setup.md#sd-card) > SD CARD EIN, beginnt jedes MOTOR EIN eine Datei `MOTORnnn.CSV` in `BENCH/LOGS` auf der SD-Karte (Secure Digital) des Panels. Bei bestehender Verbindung erzeugt jede beantwortete Abfrage eine Zeile. An einem Prüfstand wurden etwa 19 Zeilen pro Sekunde gemessen; für andere Prüfstände liegen keine Messungen vor. Beim Ausschalten schließt die Datei. Öffne sie unter [Logs](logs.md), um den Lauf als Grafik anzuzeigen.

Die Zeile jeder Abtastung hält neben `rpm` und `power` das Gas, das das Panel vorgibt: Spalte `throttle (%)`, 0 bis 100% auf 0,1%, für PWM- und DShot-Ausgänge gleich. Solange MOTOR AUS ist, steht 0.0 darin. Eine Zeile, die nur ein INA3221-Fenster hält, hat die Zelle leer.

![Die Tastatur von LOG UMBENENNEN](view:motor-logname)

LOG UMBENENNEN gibt dem seit dem Start des Panels geschlossenen MOTOR-Log ein Label hinter seiner Nummer: Aus `MOTOR042.CSV` wird `MOTOR042_kv1200.CSV`. Der Lauf behält Nummer und Platz unter [Logs](logs.md).

- LOG UMBENENNEN ist ein Tipp. Es wirkt, solange MOTOR AUS ist, MOTOR EIN nicht gehalten wird, keine Log-Datei offen ist und die Karte des Logs noch steckt. Sonst ist es gedimmt, und ein Tipp nennt den Grund im Alarmband, etwa `Seit dem Start kein MOTOR-Log.`
- Die Tastatur bearbeitet nur das Label, höchstens 46 Bytes. Sie öffnet mit dem Label der Datei, der Cursor an seinem Ende; `<-`, `->` und ein Tippen in den Text bewegen den Cursor. OK bei leerem Feld entfernt das Label.
- Die Tastatur verdeckt MOTOR EIN. ABBRECHEN oder das Home-Feld schließt sie ohne Änderung.
- Das Alarmband meldet `Log umbenannt: MOTOR042_kv1200.CSV` 4s lang in Grün oder den Grund in Rot, etwa `MOTOR042_kv1200.CSV gibt es dort schon: Wähle einen anderen Namen.`
- Nach einem Neustart bleibt der Knopf gedimmt, bis der nächste MOTOR-Lauf endet. Ältere Logs benennst du unter [Files](files.md) um.
- GRAFIK links von LOG UMBENENNEN öffnet dieses Log als Grafik unter [Logs](logs.md); das Home-Feld dort führt hierher zurück. Die Taste erscheint, sobald seit dem Start ein MOTOR-Log geschlossen wurde, grau bei MOTOR EIN oder solange ein Log offen ist; ein Tipp nennt dann den Grund im Alarmband.

## Verwandte Seiten

- [Die Bildschirmhilfe](band.md#die-bildschirmhilfe): "?" im Band öffnet die Hilfe dieser Seite.
- [Motor-Optionen](motor-settings.md): Akku, Nenn-kV, Motorpole, Leerlaufpuls und Vollgaspuls.
- [ESC STICK](motor-stick.md): ESC über sein Gasknüppel-Menü programmieren.
- [Ausgänge](outputs.md): Pins für die Gassteuerung.
- [Setup](setup.md): Drehknopf.
- [Sensoren](setup-sensors.md): INA228.
