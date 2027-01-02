# Der Bildschirm des Anzeigemoduls und die eigenen Einstellungen der Module

<sub>[English](Nodes-setup.md) · **Deutsch**</sub>

![Das eigene SETUP des Leistungsmoduls: NAME, ANZEIGE und LICHT](img/de/node-setup-list.png)

Hier geht es um das Leistungsmodul mit Bildschirm: was sein Bildschirm zeigt und was
du am Modul selbst einstellst. Das meiste kann bleiben, wie es ist. Hast du das
Modul noch nicht verbunden, beginne hier:
[Das Leistungsmodul](Nodes-de.md#das-leistungsmodul).

## So kommst du in die Einstellungen

1. Schalte das Modul aus und wieder ein.
2. Tippe innerhalb von 10s auf SETUP.
3. Tippe auf eine Zeile und wähle den Wert. SEITE 2, 3 und 4 zeigen weitere Zeilen.
4. Tippe auf SPEICHERN.

| Zeile | Was du dort einstellst | Musst du das? |
| --- | --- | --- |
| NAME | einen eigenen Namen, zum Beispiel für zwei gleiche Module | nein |
| PLATINE | welche Messplatine im Modul sitzt: MATEK oder XT90; sie stellt die nächsten drei Zeilen ein | nur mit einer anderen Platine als der von MATEK |
| SHUNT | die Zahl der Messplatine; nur damit stimmt der Strom | nein, PLATINE stellt sie ein |
| SPANNUNGSFAKTOR | um wie viel die Platine die Spannung teilt | nein, PLATINE stellt ihn ein |
| STROMRICHTUNG | ob eine Last als Plus zählt | nur, wenn eine Last ein Minus zeigt |
| INA228-ADRESSE | an welcher Adresse die Messplatine antwortet | nein, AUTO findet sie |
| INA228-MESSBEREICH | wie fein das Modul den Strom misst | nein, AUTO passt |
| ANZEIGE | Zahlen oder eine Kurve | nach Geschmack |
| LICHT | einen Leuchtstreifen, wenn du einen angebaut hast | nein |
| I2C-SCAN | nichts; das Modul sucht nur, welche Bauteile antworten | nur bei der Fehlersuche |

## Genauer

Diese Seite beschreibt die Bildschirme des Anzeigemoduls: das Messbild (den
Wertebildschirm oder den Graphbildschirm), den Startbildschirm und das
eigene SETUP des Moduls. Sie beschreibt auch
die Einstellungen, die jedes Modul selbst hält (NAME, INA228-ADRESSE,
SHUNT, SPANNUNGSFAKTOR, STROMRICHTUNG), wie das Panel sie über die Verbindung schreibt und wie Panel und
Modul den Shunt gleich halten. Teile, Verdrahtung und Pakete des Moduls
stehen in [Die Sensormodule](Nodes-de.md).

| Teil | Wo |
| --- | --- |
| das Messbild: Werte, Höchst- und Tiefstwert, Touch, Formate, Zeichnen, in der Host-Suite | `firmware/node/main/screen/node_view.c` |
| das Modell des Graphbildschirms: Fenster, Spalten, Achsen, PEAK, Laufuhr, Wh und Ah, in der Host-Suite | `firmware/node/main/screen/node_graph.c` |
| Aufteilung, Texte und Zeichnen des Graphbildschirms, in der Host-Suite | `firmware/node/main/screen/node_gview.c` |
| die 8 TMP1075: Reihenfolge der Kacheln, Lesen, verlorene Sensoren, in der Host-Suite | `firmware/node/main/sensor/node_temp.c` |
| der TMP1075-Codec, in der Host-Suite | `shared/sense/tmp1075.c` |
| Startbildschirm und SETUP: Bildschirme, Tippen, Zeiten, Änderungen, in der Host-Suite | `firmware/node/main/screen/node_setup.c` |
| ihr Zeichnen, in der Host-Suite | `firmware/node/main/screen/node_setup_view.c` |
| die Wörter auf Englisch und Deutsch, in der Host-Suite | `shared/text/include/node_text.def`, `firmware/node/main/screen/node_text.c` |
| das Zeichnen des Startbildschirms und die Fußzeile der Tasten, geteilt mit dem [Servo Modul](Nodes-servo-de.md#der-startbildschirm), in der Host-Suite | `firmware/node/main/screen/node_ui.c` |
| der I2C-SCAN (Inter-Integrated Circuit), in der Host-Suite | `firmware/node/main/common/node_scan.c` |
| die eigenen Einstellungen des Moduls und ihre Regeln, in der Host-Suite | `firmware/node/main/common/node_store.c` |
| die Einstellungen im NVS (nichtflüchtiger Speicher), die Schreibzugriffe, CONFIG auf STREAM | `firmware/node/main/common/node_set.c` |
| der Anzeige-Task: Bildschirme, Touch, die Buszugriffe des Scans | `firmware/node/main/screen/node_disp.c`, `firmware/node/main/sensor/node_pwr.c` |
| die Seite des Panels: CONFIG, NAME und INA228-ADRESSE, in der Host-Suite | `shared/node_link/node_cfg_link.c` |
| die Abgleichregel des Shunts, in der Host-Suite | `protocols/rcnode/rcnode_cfg.c` (`rcnode_shunt_sync()`) |

## Farben und Formen

Die Module zeichnen mit dem dunklen Thema des Panels: `nui_color()` in
`shared/dial/nui_frame.c` liest die Rollen aus `shared/theme/ui_theme.c`,
und `tools/check_palette.py --check` schlägt bei einer Farbe fehl, die in
einem Bildschirm eines Moduls steht.

| Teil | Aussehen |
| --- | --- |
| eine Karte, ein Graph, ein Feld | zwei Ecken geschnitten: es sagt etwas |
| eine Taste, eine Kachel, eine Zeile, die etwas öffnet | runde Ecken von 8px: Sie nimmt einen Finger an |
| der Titel einer Seite, `rcbench` | dunkel auf dem Schild in Cyan, oben rechts und unten links geschnitten |
| die geltende Wahl | ihr Wort und ihr Rand in Cyan |
| SPEICHERN, OK, SETUP, MENÜ | cyan, dunkler Text: Sie schalten keinen Ausgang ein |
| Volt, Ampere, Watt, Temperaturen | gelb, pink, blau, kupfern, wie am Panel |
| was eingeschaltet ist | rot mit einem Blitz |
| STOP und ein AUS, das alles ausschaltet | voll rot, beim Druck |

## Der Startbildschirm

![Der Startbildschirm](img/de/node-splash.png)

Nach dem Einschalten zeigt das Anzeigemodul 10s lang den Startbildschirm
(`NS_SPLASH_MS`, 10.000ms): den Produktnamen `rcbench`, die Rolle
`LEISTUNGSMODUL`, den eigenen Namen des Moduls, wenn es einen hat, die
Firmware (`FIRMWARE 0.24.2-rc5`) und `JuWi made`. Ein Balken unten wird über
die 10s kürzer. Nach den 10s zeigt das Modul das Messbild.

Der Startbildschirm trägt eine SETUP-Taste von 200 × 52px. Ein Tippen
darauf öffnet das SETUP des Moduls. Die Taste ist der einzige Weg in SETUP
und steht die ganzen 10s, ob sich ein Panel verbindet oder nicht:

| Ereignis in den 10s | Ergebnis |
| --- | --- |
| kein Tippen | das Messbild nach 10s |
| Tippen auf SETUP, mit oder ohne verbundenes Panel | SETUP öffnet sich |
| ein Panel oder ein Telefon verbindet sich | nichts ändert sich: der Startbildschirm läuft weiter, SETUP bleibt wählbar |

Ein offenes SETUP bleibt offen, wenn sich ein Panel oder ein Telefon
verbindet. Messbild, Graphbildschirm und jeder andere Bildschirm haben
keinen Weg in SETUP: Ein Neustart (Aus- und Einschalten) zeigt den
Startbildschirm wieder.

Startbildschirm und SETUP zeigen Englisch, oder Deutsch, wenn das zuletzt
verbundene Panel LANG Deutsch schrieb (im NVS gehalten). `JuWi made` lautet
in beiden gleich.

## SETUP am Modul

![Die Zeilen des SETUP](img/de/node-setup-list.png)

SETUP nimmt nur Tippen: kein Halten, kein Wischen. Es hat vier Seiten mit
bis zu drei Zeilen von 48px über einer Fußzeile aus drei Tasten von
96 × 48px; das Band zeigt die Seite, `1/4` bis `4/4`. Jede Zeile ändert eine
Kopie des Werts; vor SPEICHERN erreicht nichts das Bauteil oder den
Speicher. Alle Seiten ändern dieselbe Kopie. Jeder Bildschirm des SETUP hat
ZURÜCK als Taste unten links in der Fußzeile, und jedes Bedienelement ist
48px hoch oder höher.

| Seite | Zeile oder Taste | Wert | Tippen |
| --- | --- | --- | --- |
| 1 | NAME | der Name, oder `KEINER` | öffnet die Tastatur |
| 1 | ANZEIGE | `WERTE` oder `GRAFIK` | öffnet die Auswahlliste |
| 1 | LICHT | `AUS`, `LEISTUNG` oder `TEMPERATUR` | öffnet die Auswahlliste |
| 2 | PLATINE | `MATEK`, `XT90` oder `EIGENE WERTE` | öffnet die Auswahlliste |
| 2 | SHUNT | der Shunt, `200uΩ` | öffnet das Ziffernfeld |
| 2 | SPANNUNGSFAKTOR | der Faktor, `1.000` | öffnet das Ziffernfeld |
| 3 | STROMRICHTUNG | `NORMAL` oder `UMGEKEHRT` | öffnet die Auswahlliste |
| 3 | INA228-ADRESSE | `AUTO`, oder die feste Adresse (`0x45`) | öffnet die Auswahl: AUTO und die INA228, die der Scan fand |
| 3 | INA228-MESSBEREICH | `AUTO`, `FINE` oder `COARSE` | öffnet die Auswahlliste |
| 4 | I2C-SCAN | `ZUM SCANNEN TIPPEN`, oder `n GEFUNDEN` nach einem Scan | scannt und listet die Antworten |
| alle | ZURÜCK (links) | | verlässt SETUP; nichts wird gespeichert |
| alle | SEITE 2, SEITE 3, SEITE 4, SEITE 1 (Mitte) | | zeigt die nächste Seite |
| alle | SPEICHERN (rechts) | | speichert die Werte und startet das Messbild neu |

**SPEICHERN.** Jeder geänderte Wert geht ins NVS. Ein neuer Shunt, ein neuer
Spannungsfaktor oder eine neue Stromrichtung stellt das Bauteil neu ein; eine neue Adresseinstellung beendet die Bindung und
startet die Suche damit; eine neue Bereichswahl stellt das Bauteil auf
ihren ADCRANGE neu ein; ein neuer Name geht in die Werbung (Advertising).
Höchst- und Tiefstwerte beginnen neu. Ein geänderter Shunt startet die Uhr
der eigenen Änderung des Moduls, die das Panel beim Verbinden liest
(unten).

**Ende ohne Bedienung.** 60s ohne Tippen im SETUP (`NS_IDLE_MS`,
60.000ms) wirken wie ZURÜCK: Die Änderungen verfallen, das Messbild kommt.

**Werbung.** Solange SETUP offen ist, wirbt das Modul nicht. Kein Panel
verbindet sich, und ein Prüfstand sieht das Modul nicht. ZURÜCK,
SPEICHERN und das Ende ohne Bedienung starten die Werbung wieder.

### NAME

![Die Tastatur für NAME](img/de/node-setup-name.png)

Die Tastatur hat zwei Seiten mit Tasten von 32px Breite und 48px Höhe. ABC
hält A bis Z und DEL. Die Seitentaste (`123`, dann `ABC`) in der Fußzeile
zeigt die Ziffernseite: 0 bis 9, `-`, `_`, `.`, LEER (6 Zellen), CLR
(3 Zellen) und DEL. Der Name hat höchstens 16 Zeichen; DEL nimmt das
letzte, CLR alle. Die Zahl rechts im Feld zeigt `11/16`. OK entfernt
Leerzeichen an beiden Enden. Ein leerer Name ist kein Name: Das Modul
heißt dann `rcbench-pwr-XXXX`, nach seiner Adresse. ZURÜCK behält den
alten Namen.

![Die Tastatur für NAME, Ziffernseite](img/de/node-setup-digits.png)

### I2C-SCAN

![Seite 4 des SETUP](img/de/node-setup-page4.png)

![Die Antworten des I2C-SCAN](img/de/node-setup-scan.png)

Der Scan fragt jede 7-Bit-Adresse von 0x08 bis 0x77 einmal (112 Adressen)
mit einem Adressbyte und einem STOP, ohne Datenbyte. Nur an einer
antwortenden Adresse von 0x40 bis 0x4F sendet er Daten: einen
Schreibzugriff von 1 Byte, den Registerzeiger 3Eh (MANUFACTURER_ID), dann
einen wiederholten START und ein Lesen von 2 Byte; von einem Bauteil mit
5449h dasselbe mit 3Fh (DEVICE_ID). Ein INA228 antwortet mit Die 228h
(`ina228_identity_ok()`, die Suche des Leistungsmoduls, die es ebenso
macht). An einer antwortenden Adresse von 0x40 bis 0x5F ohne INA228 liest
er ebenso DIEID (0Fh): Ein TMP1075 antwortet mit 7500h. Der Zeiger wählt
das zu lesende Register; kein Register wird je beschrieben. Jede Antwort
erscheint als Feld; der Text eines INA228 ist grün, der eines TMP1075
kupfern. 0x00 bis 0x07 und 0x78 bis 0x7F sind reservierte I2C-Adressen und
werden nicht gefragt. Bei mehr als 30 Antworten zeigen sich 29, und das
30. Feld zeigt `+N`. ERNEUT (unten rechts)
scannt noch einmal; ZURÜCK führt zu den Zeilen. Die Felder sind
Ergebnisse, keine Bedienelemente.

Auf dem Display-Board antwortet der Touch-Controller auf 0x38 und der
Audio-Codec auf 0x18. Der Scan teilt den Bus mit dem Abtaster des INA228
und mit dem Touch; der Bustreiber hält die Zugriffe auseinander. Seine
Wirkung auf die Samplezahl der Fenster während des Scans ist nicht
gemessen.

### INA228-ADRESSE

![Die Auswahl der INA228-ADRESSE](img/de/node-setup-addr.png)

AUTO sucht 0x40 bis 0x4F ab und nimmt den ersten INA228, wie das
Leistungsmodul ab Werk ([Der INA228](Nodes-de.md#der-ina228)). Eine feste
Adresse fragt nur diese eine, mit derselben Prüfung, und findet kein
Bauteil an einer anderen. Die Auswahl bietet AUTO, jeden INA228 des
letzten Scans und die aktive feste Adresse, wenn der Scan sie nicht fand.
Ohne Scan scannt die Auswahl zuerst. Die Auswahl zeigt AUTO und bis zu 12
Felder von 50 × 48px je Seite. Bei mehr als 12 Möglichkeiten (bis zu 16
INA228 und die feste Adresse) steht eine Taste SEITE n im mittleren Platz
der Fußzeile und zeigt die nächste Seite; nach der letzten kommt wieder
die erste, und jede Adresse bleibt wählbar. Tippen wählt; ERNEUT (unten
rechts) scannt wieder; ZURÜCK behält die Einstellung.

### PLATINE, SPANNUNGSFAKTOR und STROMRICHTUNG

![Seite 2 des SETUP](img/de/node-setup-page2.png)

![Die Auswahlliste von PLATINE](img/de/node-setup-board.png)

MATEK und XT90 schreiben SHUNT, SPANNUNGSFAKTOR und STROMRICHTUNG mit einer Wahl
([die Werte](Nodes-de.md#der-ina228)). Die Zeile zeigt die Platine, deren drei
Werte gelten, und EIGENE WERTE bei allen anderen. EIGENE WERTE ändert nichts:
Für eine Platine, die nicht in der Liste steht, stellst du die drei Zeilen ein.
SPEICHERN legt die Werte ab.

![Das Ziffernfeld für SPANNUNGSFAKTOR](img/de/node-setup-factor.png)

Das Ziffernfeld des Faktors setzt den Punkt selbst: Die Ziffern 4030 zeigen
`4.030`. OK nimmt 1.000 bis 10.000; ein anderer Wert wird abgelehnt, und der
Bereich wird bernsteinfarben.

![Seite 3 des SETUP](img/de/node-setup-page3.png)

STROMRICHTUNG ist `NORMAL` oder `UMGEKEHRT`, bei jeder Platine: Wähle die andere,
wenn eine Last ein Minus zeigt.

### SHUNT

![Das Ziffernfeld für SHUNT](img/de/node-setup-shunt.png)

Das Ziffernfeld nimmt bis zu 5 Ziffern. OK nimmt 50 bis 10.000µΩ, den
Bereich von MODUL-SHUNT am Panel; ein anderer Wert wird abgelehnt, und
`50-10000uΩ` wird bernsteinfarben. Die Tasten sind 76 × 48px groß, in 4 Spalten
und 3 Zeilen; ZURÜCK behält den alten Shunt.

### ANZEIGE, LICHT und INA228-MESSBEREICH

![Seite 1 des SETUP](img/de/node-setup-list.png)

ANZEIGE und LICHT sind eigene Einstellungen des
Anzeigemoduls (Entscheidungen D7, D14): Kein Panel liest oder schreibt
sie, und sie liegen im NVS unter `screen` und `light` im Namensraum
`node`. INA228-MESSBEREICH ist MESSBEREICH AM MODUL des Panels
([Der INA228-Bereich](#der-ina228-bereich)): derselbe Wert unter dem
Schlüssel `range`, den auch ein RANGE-Schreiben des Panels ändert. Ein
gespeicherter Wert außerhalb des Bereichs liest sich als Vorgabe, außer bei
SHUNT, SPANNUNGSFAKTOR, STROMRICHTUNG und INA228-ADRESSE ([Ein Shunt oder eine Adresse, die nicht lesbar
sind](#ein-shunt-oder-eine-adresse-die-nicht-lesbar-sind)).

| Zeile | Werte | Vorgabe |
| --- | --- | --- |
| ANZEIGE | `WERTE`: der Wertebildschirm (unten); `GRAFIK`: der Graphbildschirm | `WERTE` |
| LICHT | `AUS`, `LEISTUNG`, `TEMPERATUR`: was der LED-Streifen an IO44 zeigt | `AUS` |
| INA228-MESSBEREICH | `AUTO`, `FINE` (ADCRANGE 1), `COARSE` (ADCRANGE 0 ab 82µΩ) | `AUTO` |

Tippen auf eine Zeile öffnet ihre Auswahlliste mit Optionen von 48px Höhe;
der geltende Wert hat Wort und Rand in Cyan. Tippen auf einen Wert übernimmt
ihn und zeigt die Seite wieder; ZURÜCK behält den geltenden Wert.

![Die Auswahlliste von ANZEIGE](img/de/node-setup-screen.png)

![Die Auswahlliste von LICHT](img/de/node-setup-light.png)

LICHT wählt, was der LED-Streifen an IO44 zeigt: [Der LED-Streifen](#der-led-streifen).

![Die Auswahlliste von INA228-MESSBEREICH](img/de/node-setup-range.png)

## Das Messbild

![Das Anzeigemodul, verbunden mit einem Panel auf Deutsch](img/de/node-values.png)

Der Bildschirm ist 320 × 240 groß, im Querformat. Das Band oben nennt die
Verbindung (30px hoch): ohne Verbindung `STANDALONE`, `VERBUNDEN`, sobald
ein Central verbunden ist und abonniert hat. Darunter liegen drei Zeilen
von 52px: Spannung, Strom und Leistung. Jede Zeile zeigt ihren aktuellen
Wert in 32x44-Ziffern und rechts der Linie ihren Höchstwert
(Dreieck nach oben) und Tiefstwert (Dreieck nach unten). Die Fußzeile hält die Taste
LÖSCHEN.

| Wert | Anzeige | Bereich |
| --- | --- | --- |
| Spannung | 2 Nachkommastellen | 0.00V bis 99.99V |
| Strom | 1 Nachkommastelle | -999.9A bis 999.9A |
| Leistung | 1 Nachkommastelle unter 100W, sonst ganze Watt | -99999W bis 99999W |

Der Bildschirm schreibt Zahlen mit Punkt, wie das Panel. Jeder Wert wird
kaufmännisch von null weg gerundet und auf seinen Bereich begrenzt; die
Einheit folgt ohne Leerzeichen (`12.60V`, `35.2A`, `443W`). Die aktuellen
Werte sind der Mittelwert der 20ms-Fenster des INA228 seit dem letzten
Bild, 5 Bilder je Sekunde (`NV_FRAME_MS`, 200ms): etwa 10 Fenster je Bild.
Die Leistung eines Fensters ist seine mittlere Spannung mal seinem
mittleren Strom. Höchst- und Tiefstwert sind die einzelner Fenster seit
dem Start, dem letzten Zurücksetzen oder dem letzten SPEICHERN im SETUP;
sie liegen im RAM, ein Neustart löscht sie. Ein Fenster ohne Sample oder
mit nur übersteuerten Stromsamples zählt nicht. Ohne Fenster seit dem
letzten Bild zeigen die Werte `--`, und das Band zeigt `KEIN SENSOR`.

![Kein Fenster vom INA228](img/de/node-no-sensor.png)

![Der gespeicherte Shunt ist nicht lesbar](img/de/node-not-readable.png)

Nur was sich geändert hat, wird gezeichnet und zum Display gesendet: Ein
Bild mit einem neuen Wert sendet den Teil seiner Zeile, nicht das ganze
Bild von 153.600 Byte.

### Touch im Messbild

| Berührung | Wirkung |
| --- | --- |
| ein Tippen auf LÖSCHEN (216, 188, 96 × 48px, Fußzeile rechts) | setzt alle sechs zurück |

Sonst hat der Touch keine Funktion: kein Halten, kein Wischen und kein
Tippen auf eine Zeile. Die Taste liest `LÖSCHEN`, solange ein Panel auf
Deutsch verbunden ist, sonst das englische Wort RESET. Sie wirkt beim Loslassen eines
Tippens; der Druck endet 60ms nach dem letzten gelesenen Kontakt, und der
Touch wird alle 20ms gelesen. Das Zurücksetzen ist keine
Sicherheitsaktion: Es löscht Höchst- und Tiefstwerte auf dem Bildschirm
und nichts, worauf der Prüfstand wirkt.

Der FT6336G meldet das Hochformat des Panels; die Firmware dreht es für den
Bildschirm im Querformat. Dass die Drehung zum Board passt, ist nicht
bestätigt: Jedes Tippen schreibt seinen Punkt auf die Konsole (`disp: tap
at 260,60: highest and lowest reset`). `NC_LCD_TURN` 1 in `nc_board_es3c28p.h`
dreht Bildschirm und Touch um 180°.

### Sprache

Die Texte des Messbilds sind englisch. Solange ein Panel verbunden ist,
folgen sie seiner Sprache: Das Panel schreibt LANG nach CONTROL, nach INFO
bei jeder Verbindung und bei jedem Wechsel seiner Sprache
([protocols/rcnode](../protocols/rcnode/README.md)). Auf Deutsch zeigt der
Bildschirm `VERBUNDEN`, `KEIN SENSOR` und `LÖSCHEN`. Ohne
Verbindung sind die Texte des Messbilds wieder englisch. Das Modul behält
das letzte LANG für Startbildschirm und SETUP.

## Der Graphbildschirm

![Der Graphbildschirm 1,5s in einem F5B-Lauf](img/de/node-graph-peak.png)

ANZEIGE `GRAFIK` zeigt die letzten 5,00s der 20ms-Fenster des INA228 als
Graph neben den drei Werten. Die Bilder spielen einen F5B-Motorlauf an
einem 10S-Akku ab (`test/host/f5b_replay.c`): 195,7A 0,402s nach dem Gas,
-24,9A beim Abschalten.

| Teil | Feld (x, y, w, h) | Zeigt |
| --- | --- | --- |
| obere Leiste | 0, 0, 320, 20 | den NAME des Moduls, sonst `RPN`; den LICHT-Chip ([Der LED-Streifen](#der-led-streifen)); die Laufuhr `mm:ss.s`; das Verbindungszeichen, ein gefüllter grüner Punkt bei verbundenem Panel, ein Ring ohne; die Zellen des Akkus, `10S`, nach dem ersten Lauf |
| Wertekarten | 4, 24, je 116 × 34, Abstand 38 | Spannung, Strom und Leistung: die Mittel der Fenster der letzten 100ms |
| Graph | 126, 24, 190, 112 | Strom gefüllt und als Linie (pink), Leistung (blau), Spannung (gelb), Gitterlinien, der PEAK |
| Temperaturkacheln | 4, 144, je 36 × 28, Abstand 39 | IN+, IN-, OUT+, OUT-, SHUNT, FET, BAND, BUCK: der Messwert jedes TMP1075 in ganzen Grad (`24C`) auf seiner Farbe; `--` ohne einen |
| Summen | 8, 188, 212, 48 | Wh und Ah des Laufs; MAX, der heißeste Messwert (`MAX 71C`), `MAX --` ohne einen |
| LÖSCHEN | 216, 188, 96, 48 | ein Tippen setzt den Lauf zurück |

| Wert | Anzeige | Bereich |
| --- | --- | --- |
| Spannung | 2 Nachkommastellen | 0.00V bis 99.99V |
| Strom | 1 Nachkommastelle unter 100A, sonst ganze Ampere | -9999A bis 9999A |
| Leistung | ganze Watt | -9999W bis 99999W |
| Energie | 2 Nachkommastellen | 0.00Wh bis 9999.99Wh |
| Ladung | 3 Nachkommastellen | -999.999Ah bis 999.999Ah |

**Der Graph.** 250 Fenster auf 186 Spalten, das neueste rechts. Der Strom
einer Spalte ist der höchste ihrer Fenster, so behält ein einzelnes
20ms-Fenster seine Höhe; ihre Spannung ist die niedrigste. Die Achsen
folgen Entscheidung D2:

| Achse | Oben | Unten |
| --- | --- | --- |
| Strom | die erste Stufe von 50, 100, 200, 300, 500A auf oder über dem höchsten Messwert seit dem Zurücksetzen; sie schrumpft im Lauf nicht | -15% der Oberkante, -30A bei 200A |
| Spannung | die Ruhespannung vor dem Lauf, auf 1V aufgerundet: 41V bei 40,26V | die Oberkante minus 20%: 32,8V bei 41V |
| Leistung | Strom-Oberkante mal Spannungs-Oberkante: 8.200W bei 200A und 41V | 0W auf 0A des Stroms |

Gitterlinien liegen bei 0A und alle 10A (Oberkante 50A), 25A (100A), 50A
(200A) oder 100A (300A, 500A). PEAK markiert den höchsten Strom-Messwert
der Fenster im Graph seit dem Zurücksetzen, ab 5A (Entscheidung D5). Ein Wert
außerhalb seiner Achse wird am Achsenende gezeichnet.

**Der Lauf.** Ein Lauf beginnt mit dem 5. Fenster in Folge über 5A, 100ms
(Entscheidung D6). Seine Uhr zählt ab dem ersten dieser Fenster und läuft
bis zum Zurücksetzen; ein späterer Motorlauf startet sie nicht neu. Wh und Ah
sind ENERGY und CHARGE des INA228 seit dem Start des Laufs, alle 500ms
gelesen; vor dem ersten Lauf zeigen beide 0. Die Zellen sind die
Ruhespannung beim Start des Laufs durch 4,2V, aufgerundet (Entscheidung
D13).

**Temperaturen.** rpn trägt 8 TMP1075 auf 0x48 bis 0x4F am Bus des
INA228. Der Abtaster liest jeden 55. Takt von 1130µs (62,15ms) einen,
also jeden alle 497,2ms: einmal DIEID (7500h), dann TEMP, 2 Byte, 113µs
bei 400kHz. Nichts wird geschrieben; jedes Bauteil behält seine
Einstellung nach dem Einschalten, Dauerwandlung alle 27,5ms (TI
SBOS854F). Ein Messwert hält 2 fehlgeschlagene Lesungen; die 3. in Folge
(1,5s) zeigt `--` und fragt wieder DIEID. Ein Zug bei hängendem Bus sendet
nichts und zählt als fehlgeschlagene Lesung. Ein Bauteil mit anderer DIEID
wird nicht gelesen. Die Kacheln nehmen diese Adressen:

![Der Graphbildschirm mit 7 Messwerten und einem verlorenen](img/de/node-graph-temps.png)

| Kachel | Adresse | Ort auf rpn2 |
| --- | --- | --- |
| IN+ | 0x48 | unbekannt |
| IN- | 0x49 | unbekannt |
| OUT+ | 0x4A | unbekannt |
| OUT- | 0x4B | unbekannt |
| SHUNT | 0x4C | unbekannt |
| FET | 0x4D | unbekannt |
| BAND | 0x4E | unbekannt |
| BUCK | 0x4F | unbekannt |

| Farbe | Temperatur |
| --- | --- |
| blau (`UI_C_POWER`) | 24C und darunter |
| grün (`UI_C_OK`) | 35C |
| bernstein (`UI_C_WARN`) | 50C |
| rot (`UI_C_DANGER`) | 70C und darüber |

Zwischen zwei Stufen ist die Farbe linear. Die INA228-Suche des
Leistungsmoduls fragt auch 0x48 bis 0x4F; sie nimmt nur MANUFACTURER_ID
5449h mit Die 228h, bindet also nie einen TMP1075 und beschreibt keinen.

**Touch.** Ein Tippen auf LÖSCHEN (216, 188, 96 × 48px, Fußzeile rechts)
setzt den Lauf zurück: PEAK, Uhr, Wh, Ah, die Stromachse und Höchst- und
Tiefstwerte der Karten. Sonst hat der Touch keine Funktion: kein Halten,
kein Wischen, kein Tippen auf Graph oder Karten. Die Summen stehen
links von LÖSCHEN in der Fußzeile.

**Bilder.** Der Graphbildschirm zeichnet alle 100ms ein Bild
(Entscheidung D3), der Wertebildschirm alle 200ms. Jedes Bild zeichnet das
Graphfeld; Karten, Uhr und Summen nur, wenn sich ihr Text ändert.

![Der Graphbildschirm in Ruhe](img/de/node-graph-idle.png)

![Der Graphbildschirm, die gespeicherte Adresse ist nicht lesbar](img/de/node-graph-not-readable.png)

![Der Graphbildschirm 0,6s in einem F5B-Lauf](img/de/node-graph-run.png)

## Der LED-Streifen

![Der Graphbildschirm mit LICHT LEISTUNG 1,0s in einem F5B-Lauf](img/de/node-graph-light.png)

J403 von rpn trägt 28 WS2812B-LEDs mit 160 LED/m. Das Anzeigemodul
treibt ihren DIN von IO44 (RXD0 an der Buchse P2, über R38 100Ω): Reihenfolge
G, R, B, 800kHz. LICHT im SETUP wählt, was der Streifen zeigt; der Chip in
der oberen Leiste zeigt es an.

**Pegel der Datenleitung.** rpn puffert die Datenleitung: U403, ein TI
SN74LV1T125DBVR an +5V_DISP, nimmt IO44 über J401 Pin 4 (10kΩ-Pull-down
R411) und treibt STRIP_DIN (J403 Pin 2) über R410 330Ω. Die
High-Schwelle des Eingangs ist 2,0V bei VCC 4,5V bis 5,5V, also treibt ihn
die 3,3V von IO44. Der High-Pegel des Ausgangs ist VCC - 0,1V: 4,1V bis
4,7V bei +5V_DISP von 4,2V bis 4,8V. Der Streifen hängt an derselben
Schiene, seine Schwelle von 0,7 x VDD ist also 2,9V bis 3,4V und der
Abstand 1,2V bis 1,3V. Die Werte stammen aus dem Schaltplan und dem
TI-Datenblatt; keiner ist gemessen.

| LICHT | Streifen | Chip |
| --- | --- | --- |
| `AUS` | ein Bild ganz aus, dann gibt das Modul IO44 frei: der RMT-Kanal (Remote Control Transceiver) gelöscht, IO44 ein Eingang mit seinem Pull-down | `LICHT:AUS` (englisch `LIGHT:OFF`), grau (92, 102, 114), weiße Schrift |
| `LEISTUNG` | die Leistung des neuesten 20ms-Fensters über der höchsten Fensterleistung des Laufs; Anteil 0 unter einem Höchstwert von 100W, vor dem ersten Lauf und bei Leistung bis 0W | `LICHT:PWR` (englisch `LIGHT:PWR`) |
| `TEMPERATUR` | der heißeste TMP1075 mit Messwert, 24C bis 70C (Entscheidung D8); ganz aus ohne Messwert | `LICHT:TEMP` (englisch `LIGHT:TEMP`) |

**Farbe.** Der Anteil läuft von 0 bis 255. Die Farbe geht von Türkis
(26, 217, 242) bei 0 zu Orange (255, 89, 20) bei 255 entlang
u = (Anteil / 255)^0,8; die Helligkeit von 38 (15%) bei 0 bis 255 bei
255, linear (Entscheidung D4). Jedes Byte ist Farbe x Helligkeit / 255.
Der Chip nimmt die Farbe vor der Helligkeit, damit er lesbar bleibt, wenn
der Streifen dunkel ist. Seine Schrift ist fast schwarz (3, 6, 10) oder
fast weiß (242, 246, 250), je nachdem, welche auf der Fläche das höhere
Kontrastverhältnis nach WCAG 2.x (Web Content Accessibility Guidelines)
hat: mindestens 5,95:1 über die 256 Farben der Rampe, 11,84:1 auf Türkis,
6,47:1 auf Orange, 5,37:1 (weiß) auf dem Grau von AUS. Der Text des Chips
folgt der Sprache der Anzeige; der längste, `LICHT:TEMP` und `LIGHT:TEMP`,
hat 10 Zeichen, 60px bei 6 x 12, die volle Breite des Chips.

![Der Graphbildschirm mit LICHT TEMPERATUR bei 71C](img/de/node-graph-light-temp.png)

**Die Grenze von 0,80A** (Entscheidung D11). Der Schätzwert je LED ist
2.100µA + (g + r + b) / 255 x 20.000µA (Entscheidung D12). Mit S als Summe
der 84 Bytes des Bilds darf S höchstens 9.450 sein:
(800.000µA - 28 x 2.100µA) x 255 / 20.000µA, abgerundet. In einem Bild
darüber wird jedes Byte b zu floor(b x 9.450 / S). `node_strip_show()`
rechnet das auf seiner eigenen Kopie jedes Bilds, direkt vor dem Senden,
in jeder Betriebsart: `ls_limit()` (die Skalierung und ihre Prüfung), dann
noch einmal `ls_check()` auf den Bytes, die hinausgehen. Die Prüfung
rechnet den Schätzwert aus den Bytes neu und sendet ein Bild über
800.000µA ganz aus. Nichts sonst in der Firmware ruft das Senden auf
(`test/tools/test_strip_seam.py`); `test_node_strip` zeichnet jedes Bild
auf, das eine Attrappe der Hardware senden würde, darunter ein gebautes
Bild in vollem Weiß und 200.000 Zufallsbilder, und findet keines über
800.000µA.

| Bild | S | Nach der Grenze | Schätzwert |
| --- | --- | --- | --- |
| volles Weiß | 21.420 | jedes Byte 112, S 9.408 | 796.683µA |
| Orange bei 255 | 10.192 | Bytes 236, 82, 18 (R, G, B) | 796.683µA |
| Türkis bei 38 | 1.988 | unverändert | 214.722µA |
| ganz aus | 0 | unverändert | 58.800µA |

Volles Weiß ohne Grenze sind 1.738.800µA.

**Zeiten.** Der Task `strip` erneuert den Streifen alle 40ms, 25-mal je
Sekunde (Entscheidung D3), mit Priorität 3: über `disp` (2), damit ein
Bild der Anzeige mit bis zu 50,5ms SPI keine Erneuerung aufhält, und unter
den BLE-Tasks (6) und `pwr`. Sein Stack ist 3.072B groß. Jede Erneuerung
liest LICHT, holt die Eingänge unter der Sperre der Werte
(`node_vals_light()`), baut und sendet ein Bild; `rmt_transmit()` reiht das Bild ein und kehrt zurück. Der
RMT-Kanal läuft mit 20MHz und DMA (Direct Memory Access) in einen Puffer
von 1.024 Symbolen (4.096B); ohne DMA-Kanal nimmt er einen RMT-Block von
48 Symbolen.

| Symbol | High | Low |
| --- | --- | --- |
| Bit 0 | 0,40µs | 0,85µs |
| Bit 1 | 0,80µs | 0,45µs |
| Reset | keins | 300µs |

Ein Bild sind 672 Bits, 840µs, dazu 300µs Reset: 1,14ms, 2,9% der 40ms.

**Start.** Nach dem Einschalten und nach jedem Reset sendet `strip` ein
Bild ganz aus, bei jedem Wert von LICHT: Die WS2812B behalten ihre letzten
Farben, solange ihre 5V bleiben, ein Reset nur
des ESP32-S3 auf dem ES3C28P ließe sie also leuchten. Bei LICHT `AUS` gibt das Modul IO44 nach diesem Bild frei. Der Kanal
geht erst, wenn ein Bild ganz aus hinausging: Ein fehlgeschlagenes, auch
das beim Start, sendet das Modul alle 40ms neu, solange LICHT auf `AUS`
steht, ohne Grenze. Bis dahin zeigt `strip` `IO44 driven`, `fails` zählt
25 je Sekunde hoch, und `frame` und `cap` gelten dem letzten Bild, das
hinausging.
Eine Änderung im SETUP wirkt ab der nächsten Erneuerung nach SPEICHERN.

**Abschalten.** Bevor das Modul schläft, sich ausschaltet oder neu
startet, wird der Streifen dunkel: CONTROL OFF und SLEEP von einem
verbundenen Panel oder einer anderen Gegenstelle, `off` und `sleep` an der
Konsole und jeder Neustart (der Neustart nach dem Firmware-Update und
jedes andere `esp_restart()`, über den Shutdown-Handler von ESP-IDF)
senden zuerst ein Bild ganz aus und warten, bis es hinausging, bis zu 3
Versuche von höchstens 10ms. Dann hält der RMT-Kanal an, und IO44 ist ein
Eingang mit seinem Pull-down, damit DIN nicht offen hängt. Scheitern alle
3 Versuche, meldet das Modul das im Log und schläft, schaltet aus oder
startet trotzdem neu; der Streifen behält dann womöglich sein letztes
Bild, höchstens 0,80A, bis seine 5V weg sind. Ein Panic, ein Reset durch
den Watchdog und ein Brownout führen keinen Handler aus: Der Streifen
bleibt, wie er war, bis zum Bild ganz aus beim nächsten Start.

**Der Prüfstand.** Der Streifen ist kein Ausgang des Prüfstands. Er bleibt
wie eingestellt, während ein Panel verbunden und SERVO oder MOTOR EIN ist, und hat keinen
Teil am STOP (Entscheidung D15).

**Konsole.** `strip` gibt den Zustand des Streifens aus; `strip white`
sendet 10s lang volles Weiß durch dieselbe Grenze, für die Prüfung am
Board unten. Die Zeile zeigt das Format mit den aus der Rampe gerechneten
Werten für Anteil 128; `n` steht für den freien Stack, der nicht gemessen
ist.

```text
node> strip
mode POWER, share 128, frame 579271µA, cap PASS, shows 1520, fails 0, white off, IO44 driven, stack free nB
```

| Feld | Bedeutung |
| --- | --- |
| mode | OFF, POWER, TEMPERATURE (die Konsole schreibt englisch): LICHT bei der letzten Erneuerung |
| share | 0 bis 255; -1, solange der Streifen dunkel ist |
| frame | der Schätzwert des zuletzt gesendeten Bilds, µA |
| cap | das letzte Bild: PASS (unverändert), SCALED, OFF (der Ruhestrom allein erreicht die Grenze), REFUSED (die Prüfung sandte es ganz aus) |
| shows, fails | gesendete Bilder seit dem Start; Bilder, die das RMT nicht nahm |
| white | `strip white` läuft |
| IO44 | `driven`, solange der RMT-Kanal ihn hält, `let go` bei LICHT AUS; `, down`, nachdem der Streifen für Schlaf, Aus oder Neustart dunkel wurde |
| stack free | der kleinste freie Stack von `strip` seit dem Start |

**Prüfung des Stroms am Board (B1).** Die Grenze rechnet mit 20.000µA je
Kanal und 2.100µA Ruhestrom je LED. Der wirkliche Strom des Streifens ist
nicht gemessen. An rpn mit dem Streifen an J403:

1. Ein Amperemeter in die 5V-Leitung von J403 setzen.
2. An der Konsole: `strip white`. 10s lang zeigt der Streifen das
   begrenzte volle Weiß, Bytes von 112.
3. Den Strom ablesen. Der Schätzwert ist 796,7mA; über 800mA sind die
   Konstanten `LS_I_CH_UA` und `LS_I_Q_UA` in
   `shared/ledstrip/include/ledstrip.h` zu niedrig.
4. LICHT auf AUS stellen und den Ruhestrom der 28 LEDs ablesen
   (Schätzwert 58,8mA).

## Die Einstellungen über die Verbindung

Jedes Modul hält seinen NAME selbst; das Leistungsmodul auch INA228-
ADRESSE, SHUNT, SPANNUNGSFAKTOR und STROMRICHTUNG. Ein Modul ohne Bildschirm (das Leistungsmodul auf dem
C6-Zero und das Auswuchtmodul) bekommt sie vom Panel: SETUP > WIRELESS,
LEISTUNGSMODUL oder AUSWUCHTMODUL
([Bildschirme](Screens-setup-de.md#wireless-das-leistungsmodul)).

![WIRELESS beim Eintrag LEISTUNGSMODUL](img/de/setup-wireless-pnode.png)

| Zeile am Panel | Eintrag | Werte | Druck |
| --- | --- | --- | --- |
| Modulname | LEISTUNGSMODUL, AUSWUCHTMODUL | der Name des Moduls; ohne Namen `rcbench-pwr-XXXX`; `NICHT VERBUNDEN`; `ALTE FIRMWARE` | öffnet die Namenstastatur mit dem Namen; OK schreibt NAME, ein leerer Name löscht ihn |
| Modulrolle | LEISTUNGSMODUL, AUSWUCHTMODUL, WINKELMODUL | die Rolle aus INFO, als Name ihres Eintrags; `NICHT VERBUNDEN`; `ALTE FIRMWARE` | listet die Rollen des Images; eine Wahl schreibt ROLE ([Die Rolle](#die-rolle)) |
| INA228-Adresse | LEISTUNGSMODUL | `AUTO`, `0x40` bis `0x4F`, `NICHT VERBUNDEN`, `ALTE FIRMWARE` | `<` und `>` schalten AUTO, 0x40 ... 0x4F, AUTO; jeder Schritt schreibt I228, vom zuletzt erbetenen Wert aus, bis CONFIG des Moduls antwortet: Zwei schnelle Schritte gehen zwei Adressen weiter |
| Platine | LEISTUNGSMODUL | `MATEK`, `XT90`, `EIGENE WERTE`, `WIRD GELESEN`, `NICHT VERBUNDEN`, `MODUL-UPDATE NÖTIG` | öffnet die Auswahlliste; MATEK und XT90 setzen Modul-Shunt, speichern ihn und schreiben FRONT ([unten](#die-werte-der-platine-über-die-verbindung)) |
| Modul-Shunt | LEISTUNGSMODUL | 50 bis 10.000uΩ | die Einstellung des Panels; der Abgleich unten |
| Spannungsfaktor | LEISTUNGSMODUL | 1.000 bis 10.000, oder wie Platine, wenn keiner da ist | öffnet das Ziffernfeld; OK schreibt FRONT |
| Stromrichtung | LEISTUNGSMODUL | `NORMAL`, `UMGEKEHRT`, oder wie Platine, wenn keine da ist | öffnet die Auswahlliste; eine Wahl schreibt FRONT |

![Die Namenstastatur am Panel](img/de/setup-wireless-pnode-name.png)

Keine Moduleinstellung ändert sich, solange SERVO oder MOTOR EIN ist oder
ein Einschalten wartet: Die Zeilen zeigen `Nur bei SERVO und MOTOR AUS`,
ein Druck zeigt `KEINE MODULEINSTELLUNG BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`, und ein vorher erbetener Schreibzugriff wartet, bis beide AUS sind. Ein
nicht verbundenes Modul zeigt `MODUL NICHT VERBUNDEN, EINSTELLUNGEN GESPERRT: SCHALTE ES EIN`; ein Modul aus der Zeit vor diesen Einstellungen
zeigt `MODUL NIMMT KEINEN NAMEN UND KEINE ADRESSE: FIRMWARE
AKTUALISIEREN` (`MODUL NIMMT KEINEN NAMEN: FIRMWARE AKTUALISIEREN` beim
Auswuchtmodul). Dieselben Texte zeigen sich, wenn die Zeile die Anfrage
durchlässt, die Steuerung sie aber ablehnt, etwa weil die Verbindung
dazwischen abriss. Ein Schreibzugriff, den das Modul ablehnt, zeigt `DAS MODUL NAHM DIE EINSTELLUNG NICHT AN: STELLE SIE NEU EIN`. Ein NAME oder eine INA228-ADRESSE,
die beim Abriss der Verbindung wartet oder unterwegs ist, geht auf der
nächsten Verbindung nicht erneut: Das Band zeigt `VERBINDUNG GETRENNT, EINSTELLUNG NICHT GESCHRIEBEN: SETZE SIE NEU`.

Gebundenes Modul zeigt den Namen des Moduls. Das Panel hält ihn bei
SERVO und MOTOR AUS im SETUP (`SET_TEXT_PNODE_NAME`, `SET_TEXT_BNODE_NAME`), so zeigt er
sich auch, solange das Modul fehlt. Ein Modul mit Namen wirbt mit ihm als
vollständigem Namen, so listet WIRELESS SEARCH es mit Namen (`XT90
MAIN`), auch auf einem Panel aus der Zeit vor dem Namen.

### Die Werte der Platine über die Verbindung

Platine, Spannungsfaktor und Stromrichtung zeigen die eigenen Werte des Moduls:
Das Panel speichert keinen davon. Es liest sie mit FRONT nach dem CONFIG des
Moduls, bei SERVO und MOTOR AUS, und zeigt bis zur Antwort `WIRD GELESEN`. Eine Änderung
geht sofort zum Modul und braucht kein SPEICHERN. Der Shunt einer gewählten
Platine ist der Modul-Shunt des Panels: Das Panel speichert ihn mit der Wahl, und
der Abgleich schreibt ihn zum Modul. Jeder Wert, den das Modul sendet, ist
korrigiert; das Panel korrigiert keinen.

| Modul | Panel | Was gilt |
| --- | --- | --- |
| mit FRONT | mit FRONT | die Werte oben |
| mit FRONT | älterer Stand | das SETUP des Moduls stellt die Platine ein; das Panel zeigt die korrigierten Werte und hat keine Zeilen dafür |
| vor FRONT | mit FRONT | die Zeilen zeigen `MODUL-UPDATE NÖTIG`, ein Druck zeigt `MODUL KENNT KEINE PLATINE, WERTE OHNE KORREKTUR: FIRMWARE AKTUALISIEREN`, und die Werte kommen, wie der INA228 sie misst: an einer XT90-Platine ein Viertel der Spannung und ein Minus |

### Die Rolle

Ein Modul, dessen Image zwei Rollen fährt, wechselt sie über MODULROLLE
in seinem Eintrag. Die Liste hält die Rollen seines Images, nach dem Board
aus INFO und der Image-Art aus CONFIG (`devimg_node_roles()` in
`shared/devupd/devimg_roles.c`; die eigene Tabelle des Moduls ist
`firmware/node/main/common/node_roles.c`, und `test_devimg_board` hält beide auf
dieselben Rollen):

| Board (INFO) | Image-Art (CONFIG) | Gelistete Rollen |
| --- | --- | --- |
| C6-Zero (1) | 2 `rcbench-node-pwr`, 3 `rcbench-node-bal` | LEISTUNGSMODUL, AUSWUCHTMODUL |
| ES3C28P (2) | 4 `rcbench-node-display` | nur LEISTUNGSMODUL: keine Liste |
| 1.85 (3) | 6 `rcbench-node-ws185` | LEISTUNGSMODUL, WINKELMODUL |
| 1.69 (5) | 8 `rcbench-node-ws169` | LEISTUNGSMODUL, WINKELMODUL |
| C6-1.47 (4), [eingestellt](Nodes-de.md#das-eingestellte-c6-147-modul) | 7, ältere Releases | LEISTUNGSMODUL, WINKELMODUL |

- Tippen ohne Liste nennt den Grund auf dem Band: `MODUL NICHT VERBUNDEN, EINSTELLUNGEN GESPERRT: SCHALTE ES EIN`, `ALTE FIRMWARE` für
  ein Modul, dessen CONFIG keine Image-Art nennt, `DIE FIRMWARE DIESES MODULS KENNT NUR EINE ROLLE: NICHTS ZU WÄHLEN`. Bei SERVO oder MOTOR EIN ist die Zeile gesperrt, wie die
  übrigen Moduleinstellungen.
- Die Wahl einer anderen Rolle schreibt ROLE (0x0C) bei SERVO und MOTOR AUS. Das Band
  zeigt `DAS MODUL STARTET ALS AUSWUCHTMODUL NEU UND WECHSELT DORTHIN`.
  Das Modul hält die Rolle im NVS und startet etwa 200ms nach dem
  Schreiben in ihr neu.
- Abgelehnt wird die Wahl, solange der Eintrag der neuen Rolle ein
  anderes Modul gebunden hat: `AUSWUCHTMODUL HAT EIN ANDERES MODUL:
  ERST DORT BINDUNG LÖSEN`.
- Sobald INFO des Moduls auf derselben Adresse die neue Rolle nennt,
  zieht das Panel das Modul um: Der Eintrag der neuen Rolle übernimmt
  seine Adresse und seinen eigenen Namen und schaltet EIN, der alte Eintrag
  löst die Bindung, beides wird gespeichert, und das Band zeigt `DAS
  MODUL STEHT JETZT UNTER AUSWUCHTMODUL`. Bei SERVO oder MOTOR EIN
  und solange ein Einschalten wartet, wartet der Umzug.
- Ein Modul behält seine Rolle, solange ein Akku am XT60 des
  Leistungsmoduls hängt oder ein Firmware-Update läuft. Das sagt es nur an
  seiner Konsole: Die Einträge am Panel bleiben, wie sie sind, und das Band
  zeigt keine Ablehnung.
- Das Update-Image folgt der Image-Art, nicht der Rolle
  ([Bauen und Flashen](Nodes-de.md#bauen-und-flashen)). UPDATES
  sendet einem Modul in der Winkelrolle kein Image; seine Zeile dort nennt die
  Version und `PER USB`. Auf LEISTUNG umgestellt,
  nehmen der 1.85 und der 1.69 ihr Image über die Zeile des
  Leistungsmoduls, die für sie 1.85-MODUL-FIRMWARE und 1.69-MODUL-FIRMWARE
  zeigt.

### Die Pakete

| Schreibzugriff oder Paket | Bytes | Wirkung |
| --- | --- | --- |
| CONFIG (0x08) | 1 | das Modul sendet RCNODE_T_CONFIG auf STREAM sofort und nach jeder Änderung auf dieser Verbindung |
| NAME (0x09) | 17: Op, 16 Bytes mit NUL aufgefüllt | der Name; "" löscht ihn |
| I228 (0x0A) | 2: Op, 0 AUTO oder 0x40 bis 0x4F | die INA228-ADRESSE; nur Leistungsrolle |
| RANGE (0x0B) | 2: Op, 0 AUTO, 1 FINE, 2 COARSE | MESSBEREICH AM MODUL; nur Leistungsrolle |
| ROLE (0x0C) | 2: Op, 1 POWER, 2 BALANCE, 4 ANGLE | MODULROLLE; das Modul startet in der Rolle neu |
| SHUNT (0x07) | 3 | der Shunt, und der Wert, auf den sich beide Enden einigen |
| FRONT (0x28) | 4: Op, Bit 0 umgekehrt, der Faktor in 0,001 (0 liest) | SPANNUNGSFAKTOR und STROMRICHTUNG; nur Leistungsrolle; das Modul sendet danach RCNODE_T_PWR_FRONT sofort und nach jeder Änderung auf dieser Verbindung |
| RCNODE_T_PWR_FRONT (0x04) | 10 | Bit 0 umgekehrt, der Faktor in 0,001; 0, wenn er nicht lesbar ist |
| RCNODE_T_CONFIG (0x32) | 30 | Flags (Bit 1: das Modul hält MESSBEREICH AM MODUL, Bits 2-3 seine Wahl), Adresseinstellung, Shunt, vereinbarter Shunt, Alter der eigenen Änderung in s, der Name |

Die Aufbauten stehen in [protocols/rcnode](../protocols/rcnode/README.md).
Ein gespeicherter Name außerhalb des Bereichs gilt als kein Name.

## Ein Shunt oder eine Adresse, die nicht lesbar sind

Mit einem falschen Shunt ist jeder Strom um das Verhältnis der Shunts falsch,
mit einem falschen Faktor jede Spannung, und AUTO an Stelle einer festen Adresse
findet womöglich ein anderes Bauteil. Ein gespeicherter SHUNT, eine
INA228-ADRESSE oder ein SPANNUNGSFAKTOR mit seiner STROMRICHTUNG, die das NVS
nicht zurückgibt oder die außerhalb des Bereichs liegen, haben deshalb keine Vorgabe;
die Vorgabe gilt nur, wo nie ein Wert gespeichert wurde. Das NVS verwirft einen
beschädigten Eintrag und meldet, dass es keinen gibt: Fehlt der Shunt neben
einem gespeicherten vereinbarten Shunt, gilt er als nicht lesbar. Bei der
INA228-ADRESSE und beim SPANNUNGSFAKTOR hält ein zweiter Eintrag fest, dass
einer gespeichert wurde. Ist
das ganze NVS gelöscht oder die Flash-Seite mit den Einträgen verloren, gilt
der Wert als nie gespeichert: 200µΩ, AUTO, 1.000 und NORMAL wie bei einem neuen Modul. Bis ein
nicht lesbarer Wert neu geschrieben ist, sendet das Leistungsmodul keinen
Messwert:

- die Fenster tragen kein Sample, keinen Strom, keine Spannung und kein
  `RCNODE_WF_ONLINE`, dazu `RCNODE_WF_NO_ADDR`, solange die Adresse nicht
  lesbar ist, und `RCNODE_WF_NO_FRONT`, solange es der Faktor nicht ist; das Paket der Akkumulatoren trägt kein Flag;
- STATUS trägt den Sensorzustand `RCNODE_SENSOR_UNPROBED` (1) ohne
  `RCNODE_ST_SENSOR`; ein Akku ab 5V setzt weiter `RCNODE_ST_PACK` und hält
  das Modul wach und in seiner Rolle;
- CONFIG trägt 0 für den Shunt und den vereinbarten Shunt und AUTO für die
  Adresse, und RCNODE_T_PWR_FRONT 0 für den Faktor. INFO nennt die 200µΩ, mit denen das Modul misst.

Der Bildschirm des Moduls zeigt Striche mit `SHUNT NICHT LESBAR`, `ADRESSE UNLESBAR`
oder `FAKTOR UNLESBAR`, und die Zeile im SETUP zeigt `NICHT LESBAR`. SPEICHERN ohne
einen neuen Wert für die Zeile lässt sie, wie sie ist.

![Shunt und Faktor sind nicht lesbar](img/de/node-setup-not-readable.png)

Ein Panel schreibt seinen eigenen MODUL-SHUNT von selbst zum Modul, sobald SERVO
und MOTOR AUS sind, wie bei jedem Shunt, der abweicht. Die Adresse wartet auf
eine Hand: INA228-Adresse des Moduls am Panel, wo der erste Schritt `AUTO`
gibt, oder das SETUP des Moduls. Der Faktor wartet auf eine Wahl bei Platine oder
einen Wert bei Spannungsfaktor. Das Panel zeigt so lange
`MODULWERT NICHT LESBAR` und lehnt ein Einschalten ab, das BENCH liest; INA228 am
Modul nennt, was davon fehlt, und fehlt allein der Shunt, zeigt und
schaltet die Adresse wie sonst ([Das Einschalten](Nodes-de.md#das-panel)). Ein Panel, das vor diesem
Text gebaut wurde, zeigt `KEIN INA228 AM MODUL` und keinen Messwert und lehnt
das Einschalten auch ab. Startet ein Modul in einem Lauf ohne einen solchen Wert neu,
endet der Lauf wie bei einer Lücke von mehr als 300ms.

## Der Shunt im Gleichschritt

MODUL-SHUNT am Panel und das eigene SETUP des Moduls setzen beide den
Shunt. Die letzte Änderung gewinnt. Das Modul hält zwei Werte: den
aktiven Shunt und den Shunt, auf den sich beide Enden zuletzt einigten
(`shunt_agreed`), den Wert des letzten SHUNT-Schreibzugriffs. Eine
Änderung im SETUP des Moduls setzt den Shunt und behält den vereinbarten
Wert; ein SHUNT-Schreibzugriff setzt beide. CONFIG trägt beide und die Zeit
seit der eigenen Änderung des Moduls in s (`shunt_age_s`), oder keine,
wenn das Modul seit seinem Start keine machte.

Nach INFO auf jeder Verbindung schreibt das Panel CONFIG und hält jeden
SHUNT-Schreibzugriff zurück, bis CONFIG kommt. Dann entscheidet
`rcnode_shunt_sync()` mit der Einstellung des Panels, Shunt und
vereinbartem Wert des Moduls, dem Alter am Modul und der Zeit seit der
Änderung der Panel-Einstellung:

| Einstellung des Panels gegen vereinbart | Shunt des Moduls gegen vereinbart | Ergebnis |
| --- | --- | --- |
| gleich | gleich | nichts |
| geändert | gleich | das Panel schreibt SHUNT mit seiner Einstellung |
| gleich | geändert | das Panel übernimmt den Shunt des Moduls in MODUL-SHUNT und schreibt SHUNT damit, so vermerkt das Modul ihn als vereinbart |
| auf den Wert des Moduls geändert | geändert | das Panel schreibt SHUNT damit, so vermerkt das Modul ihn als vereinbart |
| geändert | auf einen anderen Wert geändert | die jüngere Änderung gewinnt; eine Änderung unbekannten Alters ist älter als jede bekannte; gleiches Alter, oder zweimal unbekannt, geht an das Modul |

Das Alter am Panel ist ab der ersten Änderung von MODUL-SHUNT nach dem
Start des Panels bekannt; eine Änderung von vor dem Start gilt als
unbekannt. Das Alter am Modul endet bei 65.534s (18,2h), und das am Panel
zählt nicht weiter: Zwei ältere Änderungen sind gleich alt, und der Wert
des Moduls bleibt. Das Alter am Modul ist von seiner eigenen Änderung bis zu
seinem nächsten Neustart bekannt. So gewinnt eine Änderung im SETUP des
Moduls kurz vor einer Verbindung gegen einen Panel-Wert aus einer früheren
Sitzung, und ein MODUL-SHUNT, der nach der Änderung am Modul geändert
wurde, gewinnt gegen sie.

Nichts davon läuft, solange SERVO oder MOTOR EIN ist oder ein Einschalten
wartet; es läuft nach dem nächsten Ausschalten. Die Übernahme in MODUL-SHUNT
fordert ein Speichern an. Das Messbild eines Laufs liest den
Shunt aus INFO: Das erneute Lesen von INFO nach jedem SHUNT wartet, solange
SERVO oder MOTOR EIN ist oder der Lauf des Messbilds läuft.

**Ein CONFIG, das nicht kommt.** Das Panel fragt CONFIG ein zweites Mal,
wenn innerhalb von 2000ms (`NCL_WAIT_MS`) nach der Antwort auf die erste
Frage keines kommt. Ohne CONFIG 2000ms nach der zweiten gilt das Modul
als eines aus der Zeit vor CONFIG (unten), und das Panel schreibt SHUNT
nach der Regel von INFO. Ein CONFIG, das danach kommt, wird nach der
Tabelle oben neu entschieden, auch wenn der Wert des Panels der schon
geschriebene ist: Eine Änderung am Modul darin kommt zurück in
MODUL-SHUNT und wird zum Modul geschrieben. Ein Modul auf einer
Verbindung mit einer MTU (maximale Übertragungseinheit) unter 33 kann die
30 Bytes von CONFIG gar nicht senden; bei ihm überschreibt die Regel von
INFO eine Änderung am Modul.

**Ältere Enden.** Ein Modul aus der Zeit vor CONFIG lehnt es mit
ATT-Fehler 0x13 ab; das Panel schreibt dann SHUNT, wann immer INFO einen
anderen Shunt nennt. Ein Panel aus der
Zeit vor CONFIG schreibt es nie, also sendet das Modul ihm nie
RCNODE_T_CONFIG; INFO behält seine 20 Bytes. Ein solches Panel schreibt
SHUNT, wann immer INFO einen anderen Shunt nennt: Es überschreibt eine
Änderung am Modul.

## Der INA228-Bereich

MESSBEREICH AM MODUL im Eintrag LEISTUNGSMODUL des Panels wählt den
ADCRANGE des INA228. Das Modul behält ihn (NVS-Namespace `node`,
Schlüssel `range`) über Neustarts; ein gespeicherter Wert außer 0, 1 und 2
gilt als AUTO. Das Panel zeigt die Wahl des Moduls aus CONFIG und
schreibt RANGE bei jedem Schritt, wenn SERVO und MOTOR AUS sind. Das SETUP des Moduls zeigt sie
als INA228-MESSBEREICH auf Seite 3; SPEICHERN dort speichert sie unter
demselben Schlüssel, und das nächste CONFIG bringt sie zum Panel.

| Wahl | ADCRANGE | Zweck |
| --- | --- | --- |
| AUTO (ab Werk) | 1, solange 40,96mV über dem Shunt 500A erreichen (50 bis 81µΩ), sonst 0 | 500A an jedem Shunt, der sie erreicht |
| FINE | 1 (±40,96mV, 78,125nV je Schritt) | der feinste Schritt: der 200µΩ-Shunt des MATEK bis 204,8A mit 0,39mA |
| COARSE | 0 (±163,84mV, 312,5nV je Schritt) ab 82µΩ; darunter 1, wo 0 die 2000A des Treibers überschreitet | der weiteste Bereich |

Die Werte stammen aus dem Datenblatt des INA228 (SBOSA20, Table 7-9),
2^19 Schritte je Richtung; ein CURRENT-Schritt ist der ADC-Schritt durch
den Shunt.

| Shunt | AUTO | FINE | COARSE |
| --- | --- | --- | --- |
| 50µΩ | 819,2A, 1,5625mA | 819,2A | 819,2A (ADCRANGE 1) |
| 81µΩ | 505,6A, 0,9645mA | 505,6A | 505,6A (ADCRANGE 1) |
| 82µΩ | 1.998,0A, 3,8110mA | 499,5A | 1.998,0A |
| 125µΩ (rpn2: 4 x 500µΩ) | 1.310,7A, 2,5mA | 327,68A, 0,625mA | 1.310,7A |
| 200µΩ (MATEK) | 819,2A, 1,5625mA | 204,8A, 0,39mA | 819,2A |
| 500µΩ | 327,68A, 0,625mA | 81,92A, 0,156mA | 327,68A |
| 10.000µΩ | 16,384A, 0,03125mA | 4,096A, 0,0078mA | 16,384A |

Bei 125µΩ in AUTO lesen 499A, 500A und 501A unbegrenzt auf einen Schritt
von 2,5mA genau (`test_node_pwr_sens`); in FINE begrenzen sie bei
327,68A. Ein Wechsel des ADCRANGE stellt das Bauteil neu ein und löscht
CHARGE und ENERGY. INFO nennt den geltenden ADCRANGE (20 Bytes,
Protokoll 1); die Fenster tragen µA, die das Modul skaliert hat; das
Panel liest INFO neu, wenn CONFIG eine andere Wahl nennt, und rechnet
CHARGE, ENERGY und die Grenze damit. INA228 am Modul zeigt den geltenden
Vollausschlag: `0x40, 125uΩ 1310A`.

| Modul | Panel | Was das Panel zeigt |
| --- | --- | --- |
| mit MESSBEREICH AM MODUL | älterer Stand | Strom, Ladung und Energie richtig im Bereich aus INFO; keine Zeile MESSBEREICH AM MODUL; das Modul behält seine Wahl |
| vor MESSBEREICH AM MODUL, mit CONFIG | mit MESSBEREICH AM MODUL | MESSBEREICH AM MODUL zeigt `ALTE FIRMWARE`; ein Schritt zeigt `MODUL HAT KEINE BEREICHSWAHL: FIRMWARE AKTUALISIEREN` und sendet nichts; INA228 am Modul zeigt den Bereich des Moduls |
| vor dieser Bereichsregel (immer ADCRANGE 1) | mit MESSBEREICH AM MODUL | wie oben; 327,68A bei 125µΩ, darüber der Vollausschlag als begrenzt |

## Sicherheit

- Das Modul hat keinen Teil am STOP des Prüfstands: STOP des Panels und
  des IOmcu wirken auf ihre eigenen Ausgänge, und nichts im
  Startbildschirm oder SETUP des Moduls erreicht sie.
- SETUP öffnet sich nur über die Taste des Startbildschirms, in den 10s
  nach dem Einschalten, und das Modul wirbt nicht, solange SETUP offen ist:
  Kein Prüfstand liest ein Modul, dessen Einstellungen gerade geändert
  werden. Ein Panel, das sich später verbindet, beendet ein offenes SETUP
  nicht.
- Das Panel schreibt bei SERVO oder MOTOR EIN keine Moduleinstellung und übernimmt
  keine.
- Der I2C-SCAN beschreibt kein Register: Seine einzigen Datenbytes sind
  die 1-Byte-Registerzeiger 3Eh und 3Fh an antwortenden Adressen von 0x40
  bis 0x4F.
- Ein gespeicherter Name außerhalb des Bereichs gilt als keiner; ein Shunt
  oder eine Adresse, die nicht lesbar sind, halten die Messwerte an.

## Aktuelle Einschränkungen

- Der Strom des Streifens ist nicht gemessen (Prüfung B1): Die 20mA je
  Kanal der Grenze sind der gesetzte Wert; Datenblätter des WS2812B
  nennen 12mA bis 20mA.
- Der Pegel von IO44 vom Einschalten bis zum ersten Bild ganz aus ist nicht
  gemessen.
- Ein Panic, ein Reset durch den Watchdog oder ein Brownout lässt den
  Streifen mit seinem letzten Bild leuchten, höchstens 0,80A, bis zum Bild
  ganz aus beim nächsten Start: Diese Resets führen keinen
  Shutdown-Handler aus. Dasselbe gilt, wenn alle 3 Versuche vor Schlaf,
  Aus oder Neustart scheitern.
- Der Stack von `strip` (3.072B) ist an keinem Board gemessen: Die eigenen
  Aufrufe des Moduls brauchen höchstens 368B (`-fstack-usage`), die
  RMT-Einrichtung und die Log-Aufrufe von ESP-IDF sind nicht gezählt.
  `strip` gibt den freien Stack aus.
- Die Reihenfolge der Kacheln folgt dem Mock-up, nicht dem Schaltplan von
  rpn2 (Entscheidung D9), der nicht gelesen ist: Welchen Ort jede Adresse
  misst, ist unbekannt.
- Ein TMP1075, der neu startet, liest 0C, bis seine erste Wandlung 27,5ms
  später endet; eine Lesung in dieser Zeit zeigt bis zu 497,2ms lang 0C.
- Der Graphbildschirm auf dem ES3C28P ist nicht an einem Board gemessen:
  die Zeit für Zeichnen und Senden eines Bilds bei 10 Bildern je Sekunde
  und der Stack des `disp`-Tasks mit dem Zeichnen des Graphs.

- Ein Panel aus der Zeit vor CONFIG überschreibt einen im SETUP des
  Moduls geänderten Shunt bei seiner nächsten Verbindung.
- Die INA228-ADRESSE am Panel schreibt bei jedem Schritt: Von AUTO bis
  0x4F sind es 16 Schreibzugriffe, und das Modul sucht bei jedem neu.
- Zwei Panels, die sich abwechselnd mit demselben Modul verbinden,
  tauschen den Shunt hin und her: Der vereinbarte Wert ist der des
  Moduls, einer für alle Panels. Schrieb Panel A 500 und hält Panel B
  300 aus einer eigenen früheren Änderung, sieht B bei seiner Verbindung
  die eigene Einstellung als geändert und die des Moduls nicht und
  schreibt 300; die nächste Verbindung von A macht dasselbe mit 500.
- Eine Verbindung mit einer MTU unter 33 trägt kein CONFIG: Das Panel
  fällt nach den zwei Fragen, 4000ms, auf die Regel von INFO zurück und
  überschreibt eine Änderung am Modul.
- Startbildschirm, SETUP und Scan auf dem ES3C28P sind an einem
  gelieferten Board nicht gemessen: die Drehung des Touch, die Zeit des
  Scans auf dem Bus und seine Wirkung auf den Abtaster.
