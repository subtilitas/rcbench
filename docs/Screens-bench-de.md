# Bildschirme: Arbeiten am Prüfstand

<sub>[English](Screens-bench.md) · **Deutsch**</sub>

Hier steht zu jeder Kachel der Startseite, was du damit tun kannst. Jeder
Abschnitt beginnt mit einem Bild und den ersten Schritten. Unter „genauer“ folgen
alle Einzelheiten. Neu hier? Beginne mit [dem ersten Servo](FirstServo-de.md) oder
[Motor anschließen und testen](FirstMotor-de.md).

Die obere Leiste und die Halte-Tasten erklärt [Bildschirme](Screens-de.md), die
Kacheln von SETUP [Bildschirme: SETUP](Screens-setup-de.md).

- [Motor & ESC](#motor--esc)
- [Servo](#servo)
- [Netzteil](#netzteil)
- [Receiver](#receiver)
- [Logs](#logs)
- [Files](#files)
- [Auswuchten](#auswuchten)

## Motor & ESC

![MOTOR & ESC mit 7 Nummern: LIVE und PROGRAMMIEREN, Grafik, Gas, MOTOR AUS, Messwerte, ZIEL, OPTIONEN](img/de/menu-motor.png)

MOTOR & ESC lässt einen Motor laufen und zeigt dabei seine Werte. Unter
PROGRAMMIEREN stellst du den ESC ein, das ist der Motorregler.

**Das brauchst du:** einen fest montierten Motor ohne Propeller, seinen
Motorregler und dessen Akku. Der Regler steckt am Servo-Port (J2), das ist der
linke. Nur Signal und Minus kommen an die RCbench, die mittlere Ader bleibt
frei.

**Zum ersten Mal hier?** [Motor anschließen und testen](FirstMotor-de.md)
führt dich mit Bildern vom Anstecken bis zum Gasgeben. Danach geht es immer so:

1. Tippe auf MOTOR & ESC. Bei ZIEL steht der Platz deines Reglers.
2. Stecke zuletzt den Akku an den Regler.
3. Halte MOTOR EIN 2 Sekunden. Oben steht dann rot MOTOR EIN.
4. Ziehe den Balken bei GAS.
5. Tippe auf MOTOR AUS. Der Regler bekommt kein Signal mehr, der Akku bleibt noch
   an.
6. Ziehe zuerst den Akku ab.

**Was du hier tun kannst:**

- **LIVE:** den Motor laufen lassen.
- **GRAFIK:** sehen, wie sich die Werte in den letzten 30 Sekunden verändert
  haben.
- **TABELLE:** alle Werte als Zahlen, mit dem höchsten oder niedrigsten Wert.
- **SPITZENWERTE ZURÜCKSETZEN:** die gemerkten Höchstwerte löschen, zum Beispiel
  vor dem Vergleich zweier Propeller.
- **LOG UMBENENNEN:** der letzten Aufzeichnung einen Namen geben, zum Beispiel den
  des Motors.
- **OPTIONEN:** Angaben zu Akku und Motor eintragen und den Gasweg einstellen.
- **PROGRAMMIEREN:** die Einstellungen im Motorregler ändern.

### Den Motorregler einstellen

![PROGRAMMIEREN mit 3 Zeilen: Regler per Gasknüppel, Regler mit AM32, Bluejay, BLHeli_S oder ESCape32, Regler von YGE](img/de/menu-program.png)

Tippe oben auf PROGRAMMIEREN und wähle die Zeile, die zu deinem Regler passt:

- **AM32, Bluejay, BLHeli_S, ESCape32:** Die RCbench liest die Einstellungen über
  das Signalkabel aus. Du änderst sie am Panel.
  [So geht es](EscWire-de.md)
- **YGE-ESCs:** Dasselbe für Regler von YGE, über das Telemetriekabel.
  [So geht es](YgeProgramming-de.md)
- **ESCs per Gasknüppel:** Für Regler, die du sonst mit dem Sender und Pieptönen
  einstellst. Die RCbench übernimmt den Knüppel und zählt mit. Dafür brauchst du
  eine kleine Zusatzschaltung.
  [So geht es](StickProgramming-de.md)

### Extras für Motoren

- **Spannung, Strom und Leistung** misst das [Leistungsmodul](Nodes-de.md), ein
  kleines Messgerät zwischen Akku und Regler. Es sendet per Bluetooth. Ohne das
  Modul stehen dort Striche, außer dein Regler meldet die Werte selbst.
- **Die Drehzahl** meldet ein Regler, der DShot kann. Wähle dafür auf
  [OUTPUTS](Screens-setup-de.md#outputs) DSHOT300 BIDIR statt MOTOR PWM.
- **WUCHTEN** hilft beim Auswuchten. Dafür brauchst du das
  [Auswuchtmodul](Balance-de.md).

### MOTOR & ESC genauer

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

Die Fußleiste zeigt `[MOTOR & ESC] [MOTOR EIN / MOTOR AUS] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)).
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
48px über MOTOR EIN.

MOTOR EIN belegt das mittlere Feld der Fußleiste, y 444 bis 492 des Inhalts,
x 348 bis 676. Es wirkt auf LIVE und auf der Liste von PROGRAMMIEREN. Eine
geöffnete Programmiersitzung verdeckt Leiste und Fußleiste. Der
eingeschaltete Drehknopf ändert auf LIVE das Gas
([der Knopf](Screens-setup-de.md#panel-der-drehknopf)). Auf PROGRAMMIEREN und über der
Optionsliste hat eine Drehung keine Wirkung.

Das Home-Feld führt eine Navigationsebene zurück:

| Von | Das Home-Feld führt zu |
| --- | --- |
| dem Tastenfeld über der Optionsliste | der Liste; der Wert bleibt unverändert |
| der Optionsliste | LIVE oder PROGRAMMIEREN, über die Warnung beim Verlassen, solange eine Änderung ungeschrieben ist |
| einer Sitzung auf PROGRAMMIEREN | eine Ebene höher in der Sitzung; von ihrer obersten Ebene zur Liste von PROGRAMMIEREN ([Programmieren](#programmieren)) |
| der Tastatur von LOG UMBENENNEN | LIVE oder der Liste von PROGRAMMIEREN; nichts wird umbenannt |
| LIVE oder der Liste von PROGRAMMIEREN | dem Menü; der Motor schaltet aus |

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

Das Gas lässt sich auch in den beiden Warnzuständen bewegen. MOTOR EIN schaltet
die gesamte Ausgangsgruppe ein, nicht nur die hier genannten Pins.

Tippe auf ZIEL, um [OUTPUTS](Screens-setup-de.md#outputs) zu öffnen. Die Seite zeigt das den
Gas-Pins zugeordnete Protokoll, den Eintrag PROG-PORT bei alleiniger
Gasansteuerung durch einen DShot-Programmierport oder die Übersicht bei
mehreren oder unbekannten Protokollen. Das Verlassen von MOTOR & ESC
schaltet den Motor aus.

Das Home-Feld auf OUTPUTS führt zur Aufgabe zurück, auf der du ZIEL
angetippt hast. Öffnest du zwischendurch eine andere Seite, beginnt der
nächste Aufruf von MOTOR & ESC wie über die Menükachel auf LIVE. ZIEL ist
in folgenden Fällen grau und nimmt keinen Druck an:

| Bedingung | Grund |
| --- | --- |
| MOTOR EIN, eine unbeantwortete Anfrage zum Ein- oder Ausschalten | eine Zuordnung ändert die angesteuerten Pins |
| MOTOR EIN gehalten | der Druck gehört MOTOR EIN |
| die [Servoprogrammierung](ServoProgrammer-de.md) hält einen Port | das Einschalten ist aus demselben Grund gesperrt |

### MOTOR & ESC am Servo Modul

Motoren können an den Ausgängen S1 bis S9 eines Servo Modul(9x)
(Platine 4) laufen. Ordne sie auf [OUTPUTS](Screens-setup-de.md#outputs), Platine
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
| `GPIO 0 MODUL S3` in Warnfarbe | Gasausgänge auf beiden Platinen: MOTOR EIN wird abgelehnt |

MOTOR EIN schaltet zuerst das Modulsignal ein, dann den IOmcu des Prüfstands,
wie jeder Lauf mit dem Modul ([Sicherheit, Zwei
IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)): das Band zeigt
`AM MODUL HALTEN`, bei eingeschalteter Schiene des Moduls `MODUL SCHIENE EIN`,
bis die Karte des Moduls 2s auf seinem Bildschirm gehalten wurde, binnen 10s,
dann `MOTOR EIN + MODUL`. Das Modulsignal ist nur für die Gasrolle EIN, der
IOmcu des Prüfstands für seine Gasrolle wie in jedem Lauf von MOTOR & ESC.
Schiene und Ports des Moduls schaltet MOTOR EIN nicht. Der IOmcu des Moduls
bildet die Drehzahl aus bidirektionalem DShot mit der Polzahl des Motors, wie
der des Prüfstands: das Panel schreibt sie über den Seitentunnel auf jeder
Verbindung, bei jeder Änderung, solange der Lauf nicht treibt, und erneut 1000ms
nach einem nicht bestätigten Write. Leerlauf- und Vollgaspuls schreibt es ebenso
in jeden Kanal mit Gasrolle der CHAN_CFG-Pages des Moduls, solange der Snapshot
einen zeigt, der sie nicht hält, erneut 1000ms nach seinem letzten Write. Ein
Neustart des IOmcu des Moduls bei stehender Verbindung setzt seine Polzahl auf 0
zurück: das Panel liest alle 500ms die Laufzeit des IOmcu, nimmt eine Laufzeit,
die mehr als 500ms hinter der letzten plus der Zeit zwischen den Lesungen liegt,
als Neustart, schreibt dann die Polzahl erneut und beurteilt die Endpunkte erst
aus einem Snapshot-Durchlauf, der danach begann. Der Endpunkt-Write und ein
Zuordnungs-Write von OUTPUTS laufen nie auf einer Lesung: solange der
Endpunkt-Write unterwegs ist, wird ein Tippen auf das Raster des Moduls
abgelehnt, und die Endpunkte werden nur aus einem Snapshot-Durchlauf beurteilt
und geschrieben, der nach dem Ende des letzten Zuordnungs-Writes begann. MOTOR
EIN braucht eine Laufzeit-Lesung, die jünger als 1000ms ist; ein Neustart in den
letzten 500ms vor dem Halten kann unbemerkt bleiben. Das Einschalten wird ohne
einen Write aus diesen Gründen abgelehnt, in dieser Reihenfolge:

| Bandzeile | Bedingung |
| --- | --- |
| `GEHT NICHT AN: MOTORAUSGÄNGE SEIT DEM DRUCK GEÄNDERT. SIEH ZIEL AN, DANN SCHALTE EIN` | die geltenden Gasausgänge des Prüfstands oder des Moduls sind nicht die, die ZIEL beim Druck auf MOTOR EIN zeigte; die des Moduls gelten als weg, wenn sein Snapshot 2500ms alt ist. Das Einschalten geht an keine Platine |
| `GEHT NICHT AN: DER LINK ZUM SERVO MODUL HAT KEINEN BOND: KOPPLE ZUERST DAS SERVO MODUL` | der Link zum Modul hat keinen Bond ([Nodes-servo, Bonding](Nodes-servo-de.md#bonding)) |
| `GEHT NICHT AN: MOTORPINS AM PRÜFSTAND UND AM SERVO MODUL. LASS AUF OUTPUTS NUR EINE PLATINE` | Gasausgänge am IOmcu des Prüfstands und am Modul |
| `GEHT NICHT AN: DIESER LAUF BRAUCHT DAS SERVO MODUL(9x). BINDE EINS UNTER WIRELESS IM SETUP` | der IOmcu des Moduls ist nicht Platine 4 |
| `GEHT NOCH NICHT AN: SERVO MODUL HAT DIE POLZAHL NICHT ÜBERNOMMEN. WARTE, DANN SCHALTE EIN` | der IOmcu des Moduls hat die Polzahl von MOTOR & ESC auf dieser Verbindung nicht bestätigt |
| `GEHT NOCH NICHT AN: SERVO MODUL FEHLEN LEERLAUF- UND VOLLGASPULS. WARTE, DANN SCHALTE EIN` | der Snapshot zeigt einen Kanal mit Gasrolle im CHAN_CFG des Moduls (und CHAN_CFG_HI ab Protokoll 4.41), dessen Bereich nicht Leerlaufpuls bis Vollpuls ist |
| `GEHT NOCH NICHT AN: SCHIENE DES SERVO MODULS NICHT AUSGELESEN. WARTE, DANN SCHALTE EIN` | kein Schienenpaket vom Modul binnen 500ms |
| `GEHT NICHT AN: EIN BEC SPEIST EINEN MOTORAUSGANG DES SERVO MODULS. TRENNE DIE PLUSADER DES BEC` | das Schienenpaket meldet ein BEC an einem Ausgang des Laufs |
| `GEHT NICHT AN: KEINE INA228-MESSWERTE VOM SERVO MODUL. PRÜFE DIE KABEL DES INA228 AM MODUL` | INA228-QUELLE ist SERVO MODUL, und die BENCH-Page des Moduls hat keine Spannungs- und Strommessung seines INA228 (`SENSED` gesetzt), die 99ms alt oder jünger ist, oder kein Übersteuerungsbit seines INA228 (SENSE-FLAGS), das 99ms alt oder jünger ist; die Telemetrie des ESC zählt nicht |

Vom angenommenen Einschalten bis zu seinem Ende behält der Lauf die Ausgänge,
für die es angenommen wurde: ZIEL zeigt sie, und ein veralteter Snapshot des
Moduls ändert sie nicht. Ab MODULSIGNAL EIN sendet das Panel dem Modul alle 50ms
ein Gas, 0 bis auch am Prüfstand MOTOR EIN ist ([Nodes-servo, Der Motorlauf des
Panels](Nodes-servo-de.md#der-motorlauf-des-panels)). Ein Lauf beginnt bei 0:
das Gas zählt, sobald das Modul eine 0 genommen hat, die erste BENCH-Page des
Laufs kam und der Regler nach beidem auf 0% stand. Ein Regler, der vorher
angehoben wurde oder während 150ms lang kein Gas das Modul erreichte, startet
keinen Motor; das Band zeigt
`DER MOTOR BLEIBT BEI 0: DAS SERVO MODUL FOLGTE NICHT. STELLE ZUERST DAS GAS AUF 0`.
Die Knüppelstellung von ESC STICK am Beginn des Laufs zählt ohne den Regler und
ohne die Page: sie folgt der 0 des Moduls, und die Versorgung des Laufs ist noch
aus. Nach einer Lücke von 150ms zeigt sein Band
`ESC STICK: KNÜPPEL BLEIBT BEI 0, DAS SERVO MODUL FOLGTE NICHT: STARTE DEN LAUF NEU`.
Ein am Modul gedrücktes AUS, das den Ausgang des Motors betrifft, stellt das Gas
bis zum nächsten Einschalten auf 0 ([Ein AUS am
Modul](Nodes-servo-de.md#ein-aus-am-modul)).

Diese Fälle beenden den Lauf als Fehler, STOP gesetzt und alle Ausgänge
aus, auch vor MOTOR EIN:

| Bandzeile | Bedingung |
| --- | --- |
| `MOTORPINS DES MODULS BEI MOTOR EIN GEÄNDERT: PRÜFE OUTPUTS. STOP, 2s HALTEN, DANN NEU EIN` | vor der ersten BENCH-Page des Laufs: die Ausgänge des Moduls lesen sich anders als die des Laufs; oder sie werden nicht gelesen (der Snapshot 2500ms alt, oder eine Page davon fehlt), sofort, solange das Modulsignal EIN ist, nach 1500ms, solange seine Karte wartet |
| `SERVO MODUL LEHNTE DAS GAS AB: ALLES AUS. DRÜCKE STOP, HALTE IHN 2s, DANN SCHALTE NEU EIN` | das Modul nennt ein abgelehntes SRV_THR des Laufs |

STOP sendet SRV_STOP und danach sofort THROTTLE 0. Ohne THROTTLE schreibt
das Modul bei 150ms 0 und hält es; das Panel nimmt das Halten als Fehler.
Ohne KEEPALIVE schaltet das Modul sein Signal bei 300ms aus. Jeder Fehler beendet
den Lauf mit allen Ausgängen aus, auch denen des Moduls.

Gas und BENCH-Page gehen nur über einen Link mit Bond; das Modul lehnt SRV_THR,
SRV_SUB und SRV_STALL von einem Link ohne Bond ab. Endet der Bond im Lauf, ab
dem angenommenen Einschalten, ist das ein Fehler: ab diesem Durchlauf geht kein
THROTTLE mehr, der STOP des Panels wird gesetzt, SRV_STOP geht und alle Ausgänge
werden ausgeschaltet; das Band zeigt
`BOND ZUM SERVO MODUL VERLOREN: ALLES AUS. DRÜCKE STOP, HALTE IHN 2s, DANN KOPPLE ES NEU`.
Die eigene Regel des Moduls schreibt 150ms nach dem letzten THROTTLE 0,
innerhalb der 300ms des KEEPALIVE.

Die BENCH-Page des Moduls kommt alle 50ms, solange die Motoren am Modul liegen.
Sie liefert die Drehzahl, ihre Spitze und die Temperaturen des ESC; mit
INA228-QUELLE `SERVO MODUL` (SETUP > WIRELESS, nur bei SERVO und MOTOR AUS
einstellbar) auch Spannung, Strom und Leistung, und die Quellspalte des Logs
lautet `node`; ein Lauf am IOmcu des Prüfstands liest mit SERVO MODUL dessen
INA228. Eine Page, die 200ms alt ist, zeigt Drehzahl, Spannung und Strom als
`--`; ab 2000ms auch die Temperaturen. Mit QUELLE SERVO MODUL ist CLIPPED das
des INA228 des Moduls, aus seinen SENSE-FLAGS alle 50ms; ohne dieses Bit, 199ms
alt oder jünger, zeigen Spannung, Strom und Leistung `--`. Während der Lauf
treibt, kommt die erste Page binnen 1000ms nach MODULSIGNAL EIN; eine Lücke von
200ms wird einmal in 10s überbrückt; eine zweite Lücke binnen 10s oder eine
Lücke von 300ms beendet den Lauf als Fehler mit der Bandzeile
`MOTORMESSWERTE DES MODULS BLIEBEN AUS: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN NEU EIN`.

[ESC STICK](#esc-stick) an einem Ausgang des Moduls zählt die Pieptöne des ESC
nur aus dem INA228 des Moduls, eine Strommessung je Page von 50ms; RUN wird mit
`KEINE PIEPTONQUELLE` abgelehnt, solange INA228-QUELLE nicht SERVO MODUL ist
oder binnen 200ms keine Page mit Spannung und Strom des INA228 des Moduls
(`SENSED` gesetzt) kam. Solange die Einschaltkarte des Moduls wartet, wartet MOTOR
SCHALTET EIN auf die 11000ms des Paars; seine 3000ms zählen ab der Antwort der
Karte, und eine aufgegebene oder abgelehnte Karte beendet den Lauf sofort mit
`MOTOR GING NICHT AN`. Ob eine Page von 50ms jeden Piepton von 128ms erfasst,
ist nicht bekannt.

Aktuelle Einschränkungen: die Pages des Moduls werden nur auf einer Verbindung
gelesen, die einen Halt auf der Karte des Moduls nahm (MODULSIGNAL EIN oder
seine Annahmekarte), und die BENCH-Page wird vorher abgelehnt: bis dahin nennt
ZIEL keinen Ausgang des Moduls, und die INA228-Messung, die MOTOR EIN mit QUELLE
SERVO MODUL braucht, kann nicht kommen. Jeder Gasausgang des Moduls bekommt das
eine THROTTLE.

### Der Plot zeigt einen Lauf

![Motor und ESC, Telemetrie angehalten](img/de/motor-held.png)

Die Grafik zeichnet einen Lauf auf. Sie läuft nur bei MOTOR EIN: Das Einschalten
löscht sie, das Ausschalten hält sie an. Während der Aufzeichnung steht
`TELEMETRIE LIVE` über der Grafik, beim angehaltenen Lauf `LETZTE TELEMETRIE`.
Vor dem ersten Einschalten steht dort `TELEMETRIE INAKTIV` und in der Grafik
`Noch kein Lauf aufgezeichnet.` Die rechte Achsenbeschriftung zeigt während der
Aufzeichnung `JETZT`, am Ende eines angehaltenen Laufs `ENDE`. Beide
Zeitbeschriftungen, `JETZT` oder `ENDE` und die Spanne links, liegen auf dem
Hintergrund der Grafik, 2px um ihre Zeichen: Eine Kurve am unteren Rand läuft
unter ihnen. Messwertanzeigen, TABELLE, Summen und Temperaturleiste werden bei
MOTOR EIN und AUS laufend aktualisiert.

Die Grafik ist 600 x 184px groß. Bei 20 Abtastungen pro Sekunde decken ihre
600 Spalten 30,0s ab. Bei längeren Läufen zeigt sie die letzten 30,0s;
der frühere Verlauf bleibt in der CSV-Datei.

Die Kurve endet beim Ausschalten, auch wenn der Motor danach noch
ausläuft. MOTOR AUS fordert 0% Gas an. Das Auslaufen der Luftschraube ist in
den laufenden Messwertanzeigen sichtbar, nicht in der Grafik oder der
CSV-Datei; diese schließt ebenfalls beim Ausschalten.

Das Einschalten löscht die Grafik. Das Lösen eines gesetzten
STOP lässt MOTOR AUS; die Kurve des gestoppten Laufs bleibt daher
bis zum nächsten Einschalten erhalten. Jedes Einschalten beginnt eine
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

Das Gas lässt sich nur bei MOTOR EIN ändern:

| Bedienelement | MOTOR AUS | MOTOR EIN |
| --- | --- | --- |
| Die Reglerbahn | abgelehnt: kein Befehl, Schieberegler und Anzeige bleiben; gedimmt gezeichnet | bewegt das Gas um den Weg des Fingers |
| `-1`, `+1` | abgelehnt; gedimmt gezeichnet | schalten um einen Prozentpunkt |
| Drehknopf | abgelehnt; die Drehung wird nicht gespeichert | bewegt das Gas von seinem Wert aus |
| MOTOR EIN | schaltet nach seinem Halten von 2s die Gas-Ausgänge ein; gesperrt gezeichnet und ohne Wirkung, solange die [Servoprogrammierung](ServoProgrammer-de.md) einen Port hält | heißt dann MOTOR AUS und schaltet bei einem Tipp aus |
| SPITZENWERTE ZURÜCKSETZEN | setzt die Spitzen zurück | setzt die Spitzen zurück |
| GRAFIK, TABELLE | wechseln die Ansicht von LIVE | wechseln die Ansicht von LIVE |

**Die Grenze beim Wuchten.** Ein fertiger REFERENZ-Lauf (OHNE bei 3 LÄUFE) setzt
die Grenze der Läufe danach: das Gas, das am Ende des Laufs gesendet wurde.
Gesendet wird der kleinere Wert aus Balken und Grenze. Solange die Grenze gilt,
zeigt das die Karte:

![Der Balken bei 76%, die Grenze bei 64%: die Zahl ist der Ausgang](img/de/motor-balance-limit.png)

- eine orange Marke auf der Bahn an der Grenze;
- die Zeile unter der Bahn: `GRENZE 64.0% (REFERENZ, 11706rpm)  BALKEN 76.0%
  AUSGANG 64.0%`;
- steht der Balken über der Marke, ist die große Zahl der Ausgang und
  orange. Der Balken bleibt, wo er eingestellt ist.

Die Option `Grenze beim WUCHTEN` schaltet sie, ab Werk EIN
([Auswuchten](Balance-de.md#die-grenze-der-testläufe)).

Bei MOTOR AUS steht unter der Reglerbahn `ZUERST EINSCHALTEN`. Die Gasbedienung
bleibt gesperrt, bis der Prüfstand MOTOR EIN meldet, auch zwischen dem Ende der
Haltegeste und dieser Meldung. Die Sperre beginnt ebenfalls sofort, wenn die
Seite das Ausschalten anfordert (durch Antippen oder Verlassen) oder STOP bei
MOTOR EIN gedrückt wird. Sie bleibt bestehen, solange die Meldung MOTOR AUS des
Prüfstands aussteht.

Jedes Ausschalten setzt das Gas auf 0%: MOTOR AUS, STOP, Verbindungsverlust, ein
nicht antwortender Touch-Controller oder das Verlassen der Seite. Regler,
Anzeige und `-1`/`+1` bleiben bis zum nächsten Einschalten bei 0,0%. Das erste
`+1` oder eine erste Knopfdrehung um 1% fordert danach 1,0% an. Auch ein
Stick-Lauf unter PROGRAMMIEREN beginnt bei 0%, obwohl er ohne Halten der Taste
MOTOR EIN einschaltet.

Eine von der Seite angeforderte, aber beim Ausschalten noch nicht vom Panel
gesendete Gasvorgabe wird verworfen. Liegt beim Ein- oder Ausschalten ein Finger
auf der Reglerbahn, kann er nichts ändern. Hebe ihn ab und setze ihn erneut auf.

Halte MOTOR EIN 2s. Die Füllung wechselt dabei von Grün nach Gefahrenrot. Am Ende
des Farbwechsels schaltet der Motor ein. Früheres Loslassen
bricht die Haltegeste ab; das Loslassen selbst schaltet nie ein.

Der Finger muss während der gesamten Haltegeste auf MOTOR EIN bleiben.
Herausgleiten bricht sie ab; Zurückgleiten setzt sie nicht fort. Hebe den Finger
ab und drücke erneut, um eine neue Haltegeste zu beginnen. Ein Ausschalten
beendet auch eine noch gehaltene Berührung. So kann die zum Anhalten verwendete
Berührung den Motor nicht 2s später erneut einschalten.

Sobald das Halten vollständig ist, blitzt die ganze Taste zweimal in der Folge
Weiß, Schwarz, Rot auf, 50ms je Farbe ([Das
Aufblitzen](Screens-de.md#das-aufblitzen)). Bei MOTOR EIN bleibt sie gefahrenrot
und dient als MOTOR AUS. MOTOR AUS wirkt sofort beim Aufsetzen, ohne Halten oder
Warten auf das Loslassen. MOTOR AUS und STOP halten den Ausgang ohne Rampe an.
SPITZENWERTE ZURÜCKSETZEN löscht die Spitzenmarken und lässt die laufenden
Messwerte unverändert.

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
letzten Fenster oder seit dem Einschalten das Ende des Messbereichs erreicht hat.
Strom und Leistung beziehungsweise ihre Spitzen sind dann Grenzwerte,
keine genauen Messwerte.

![TABELLE, während der Strom rückwärts fließt](img/de/motor-table-rev.png)

Ein Strom von -0,5A oder weniger des verdrahteten INA228 oder dessen am Servo
Modul steht als `<-0.5A` da (BENCH-Flag Bit 9, seit Link-Protokoll 4.63). Die
Leistung hat dann keinen Messwert, die Zellen `current` und `power` der CSV-Datei des Laufs
bleiben leer, und beides zählt nicht in mAh und Wh, die das Panel selbst summiert. Spitzen sind die eines
Stroms vorwärts: Ein Lauf, dessen Strom nur rückwärts floss, hat die Spitze
0.00A. Zwischen -0,5A und 0A steht 0.00A. Läuft der Motor, fällt das Gas
nicht und bleibt der Strom 1s lang bei -0,5A oder weniger, sagt das Band
einmal je Einschalten: `Der INA228-Strom fließt rückwärts. Prüfe Stromrichtung auf SENSORS oder WIRELESS.`.
Der Motor läuft weiter. Ein Motor, den das Servo Modul antreibt, zeigt `<-0.5A`,
und das Band sagt nichts. Mit einem IOmcu älter als 4.63 steht ein solcher Strom
als 0.00A da, und das Band schweigt. Die Ursache ist die Seite des Shunts, auf
der der Akku sitzt; [Platine und Stromrichtung](Screens-setup-de.md#die-platine-des-ina228)
stellen es für den verdrahteten INA228 richtig.

Unter den Kanälen zeigt `ESC MELDET` Telemetriespannung und -strom des ESC
aus der SENSE-Page. `Abw.` ist der ESC-Wert minus INA228-Wert. Meldet ein
ESC einen Strom, den er nicht misst, kann die Abweichung so groß wie der
Messwert sein. Antwortet der INA228 während eines Laufs nicht weiter,
bleiben Spannung, Strom und Leistung bis zum Laufende leer. Die Anzeige
wechselt nicht zur ESC-Telemetrie. Die gemessenen Spitzen des Laufs bleiben
hier und in der rechten Leiste sichtbar. Ohne INA228 zeigen die Kanäle
ESC-Telemetrie; `ESC MELDET` ist ausgeblendet.

Solange BENCH-Flag Bit 6 gesetzt ist, stammen die mAh- und Wh-Summen im Feld
STEUERUNG vom INA228. Er summiert Ladung und Energie seit dem Einschalten bei
jeder Wandlung und meldet sie in Schritten von 0,01mAh und 0,01Wh. Beim
Einschalten entfernt der IOmcu die Summen des vorherigen Laufs und Bit 6 aus der
BENCH-Page. Das Panel berechnet außerdem die ersten 100ms selbst. Dadurch kann
eine vor dem Einschalten erstellte Page keine alten Summen in den neuen Lauf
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

`time` ist die seit dem Einschalten verstrichene Zeit in Sekunden, geschrieben auf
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
  das der IOmcu bestätigt hat. Hält die Grenze beim Wuchten den Balken, ist es
  die Grenze, nicht der Balken. Der IOmcu gibt es ohne Rampengrenze aus.
  Ein Gas, das das Panel nach diesem Lesen in derselben Abfrage schreibt,
  steht in der nächsten Zeile. Ein Schreiben, das der IOmcu ablehnt oder
  nicht beantwortet, ändert nichts. Ein Schreiben von `ARM = 0`, etwa nach
  STOP, setzt 0. Die Verzögerung vom Schreiben bis zum Pin ist nicht
  gemessen. Einen Failsafe, den der IOmcu ohne Schreiben selbst einnimmt,
  sieht das Panel nicht.
- In einer `model`-Zeile ist es das Gas, mit dem das Modell läuft: der
  Befehl nach der Rampengrenze.
- Solange der Motor nicht EIN ist, steht 0.0 darin.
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

Eine durch SERVO EIN begonnene SERVO-Datei hat keine Spalte `throttle`: SERVO
EIN schaltet keinen Motor. Vor `source` hat sie zwei zusätzliche Spalten:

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
  - Ladung und Energie zählt das Panel aus diesen Messwerten seit dem Einschalten,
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
[WIRELESS: das Leistungsmodul](Screens-setup-de.md#wireless-das-leistungsmodul)) oder vom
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

Steht Bus-Sensor auf EIN ([SENSORS: der
Bus-Sensor](Screens-setup-de.md#sensors-der-bus-sensor)), zeigt TABELLE rechts
neben den Zeilen des ESC Spannung und Strom dieses Sensors als zweiten Messwert,
`BUS-SENSOR 23.28V`. Ein unbekannter Wert steht als `--`. Die Kanäle, die Summen
und die Grenzwerte behalten ihre eigene Quelle.

![TABELLE mit dem Messwert eines Bus-Sensors](img/de/motor-table-bus-sensor.png)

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
- Solange ein solcher Lauf Pulse ausgibt, sendet der Strom des Moduls 20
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
  des Moduls, hat 55 Spalten und eine Kopfzeile von höchstens 983 Bytes, mit den
  vier des Bus-Sensors 59 und 1074.
  LOGS liest bis zu 64 Spalten. Firmware 0.24.0 liest höchstens 32 und
  weist eine Datei mit den Spalten von 2 oder mehr Ports ab: 33 Spalten und
  mehr.

#### Spalten des Bus-Sensors in einer Laufdatei

Eine SERVO- oder MOTOR-Datei hat vor `source`, nach den Spalten des Servo
Moduls, vier Spalten des Telemetriesensors, wenn Bus-Sensor bei der ersten Zeile
des Laufs auf EIN stand
([SENSORS: der Bus-Sensor](Screens-setup-de.md#sensors-der-bus-sensor)).

| Spalte | Einheit | Inhalt |
| --- | --- | --- |
| `bus sensor voltage (V)` | V, auf 0,01 | wie der Sensor sie nennt |
| `bus sensor current (A)` | A, auf 0,01 | wie der Sensor ihn nennt |
| `bus sensor age (ms)` | ms | das Alter des älteren der beiden bei der Abtastung |
| `bus sensor interval (ms)` | ms | der mittlere Abstand zweier Messwerte über die letzten 5s |

Eine Zelle ist leer, solange ihr Wert unbekannt ist: 300ms ohne Antwort oder ein
Stopp. Nie steht eine 0 für einen unbekannten Wert. Ein Sensor, der langsamer
ist als die Zeilen, eine alle 50ms, wiederholt seinen Messwert in den Zeilen
dazwischen.

#### Ereignisse in einer Laufdatei

MOTOR-, SERVO- und SUPPL-Dateien tragen eine Spalte `event` zwischen
`source` und `info` (`shared/logfile/log_event.c`). Ihre Zelle ist in jeder
Zeile leer außer in diesen:

| Zelle | Zeile | Bedeutung |
| --- | --- | --- |
| `STOP` | die letzte des Laufs | ein STOP des Bedieners beendete den Lauf: der STOP des Panels oder der STOP-Taster am Prüfstand mit SETUP > PANEL > Hardware-STOP auf EIN |
| `ERROR <Stelle>` | die letzte des Laufs | ein Fehler schaltete die Ausgänge ab; die Stelle nennt ihn |
| `SAFE` | die letzte des Laufs | ein MOTOR- oder SERVO-Lauf endete mit dem Ausschalten |
| `OFF` | die letzte des Laufs | ein Netzteillauf endete mit dem abgeschalteten Ausgang |
| `END` | die letzte des Laufs | der Lauf endete bei eingeschalteten Ausgängen: Auto logs ausgeschaltet, das Einschalten von SERVO oder MOTOR übernahm die Aufzeichnung des Netzteillaufs, oder ein Lauf von SERVO oder MODELL begann |
| `CARD` | die erste Zeile nach einer Lücke | die Warteschlange des Loggers wies vor dieser Zeile eine oder mehr Zeilen ab |

Die Stellen:

| Stelle | Fehler |
| --- | --- |
| `LIMIT` | ein INA3221-Kanal über seiner Grenze |
| `PROG5V` | die 5V der Programmierports fehlen nach einem EIN oder brechen darunter weg |
| `WATCHDOG` | der IOmcu von seinem Watchdog neu gestartet |
| `TOUCH` | Touch verloren, während ein Einschalten von SERVO oder MOTOR, ein Netzteil-EIN oder ein PROG-5V-EIN übergeben wurde |
| `SUPPLY` | ein Ereignis der SUPPLY-Seite, das ein Fehler ist |
| `TRIP` | CURRENT TRIP oder VOLTAGE TRIP des Panels |
| `READING` | das Netzteil schweigt oder antwortet ohne Messwert |
| `CARD` | ein Schreiben auf die Karte schlug fehl |
| `PROG` | ein Sitzungsfehler eines Programmers |
| `DIAL` | das Dial bei SERVO oder MOTOR EIN verloren |
| `NODE` | die Messwerte des Leistungsmoduls verloren |
| `LINK` | der IOmcu lehnte das Einschalten ab, auch ein wiederholtes bei SERVO oder MOTOR EIN, verstummte oder erschien bei SERVO oder MOTOR EIN; mit SETUP > PANEL > Hardware-STOP auf AUS auch der STOP-Taster am Prüfstand |
| `RENDER` | die Zeichenschleife des Panels stand 1000ms still, während ein Ausgang an war |

- Die letzte Zeile des Laufs ist eine eigene Zeile: ihre Zeit, das
  Ereignis, jede andere Zelle leer, so viele Zellen wie der Kopf. Ihre Zeit
  ist die Zeit des Laufs beim Ausschalten oder beim Abschalten des
  Ausgangs, nach der Zeile der letzten Messung.
- Der erste STOP oder Fehler seit dem Start des Laufs ist das Endwort, wenn
  der Lauf mit abgeschalteten Ausgängen endet. Ein Fehler, der die Ausgänge
  an ließ, etwa bei einem Programmierport, der das Netzteil hält, ist das
  Endwort `SAFE` oder `OFF` des Ausschaltens, das ihm folgt.
- Der STOP-Taster am Prüfstand und ein unterbrochenes Heartbeat-Kabel
  öffnen beide die Heartbeat-Leitung, und das Panel kann sie nicht
  unterscheiden ([STOP-Taster am
  Prüfstand](Safety-de.md#stop-taster-am-prüfstand)). Mit SETUP > PANEL >
  Hardware-STOP auf EIN folgt auf ein abgelehntes Einschalten ein Lesen von STATUS,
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

Mit IOmcu-Protokoll 4.11 und eingeschaltetem CH1 erreicht jedes CH1-Fenster die
Datei, solange aufeinanderfolgende Lesezugriffe höchstens 200ms
auseinanderliegen. Ein Sprung über mehr als 1 in `window` bedeutet ein
verlorenes Fenster oder eine vom IOmcu übersprungene Nummer. Bei MOTOR AUS
erfasste Fenster werden nicht geschrieben. CH1 berücksichtigt übersteuerte
Abtastungen am Ende des Bereichs, 1,638A am Shunt mit 0,1Ω, und bewahrt das
Vorzeichen negativer Ströme. CH2 und CH3 stehen in ihrer Fensterzeile, wenn das
Panel beide Pages innerhalb dieses Fensters liest. In nachgeholten Zeilen
bleiben sie leer.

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
  Versorgung überwacht ([SENSORS](Screens-setup-de.md#sensors-die-ina3221-bausteine)).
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
Am rbmod-Carrier ist port n J1-(5 - n); out n ist der n-te belegte Ausgang, gezählt ab J2-4.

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
- Für jeden Lauf eine fingerhohe Taste, unter ihrer Beschriftung der Zustand des
  Laufs: REFERENZ und TEST 0° bei 2 LÄUFE, REFERENZ, TEST 0°, TEST 120° und TEST
  240° bei 4 LÄUFE, OHNE, STREIFEN A und STREIFEN B bei 3 LÄUFE. Ein Druck nimmt
  die nächsten 8 Berichte auf, 2s, während die anderen Tasten warten. Der
  Zustand: `LÄUFT n/8`, der Mittelwert (`0.42g 265°` bei zwei Läufen, der Betrag
  bei vier) oder der Grund des Abbruchs: `KEIN BERICHT` (1000ms ohne Bericht),
  `SENSORFEHLER`, `ÜBERSTEUERT`, `DREHZAHLBEREICH`, `INDEXFEHLER`,
  `MODUS GEÄNDERT` (ein Bericht, den das Modul als unbrauchbar kennzeichnet,
  [Auswuchten](Balance-de.md#messen-mit-dem-auswuchtmodul)), `DREHZAHL NÖTIG`
  (keine Drehzahl geschrieben, und zwei Spitzen sind die Harmonische der jeweils
  anderen), `KEINE UMDREHUNG`, `KEIN INDEX` (zwei Läufe brauchen den Index),
  `DREHZAHL GEÄNDERT` (mehr als 5% vom ersten Bericht des Laufs, oder im
  Referenzlauf das Gas um mehr als 1 Punkt bewegt) oder, unter
  einem Testlauf, `ANDERE DREHZAHL` (seine mittlere Drehzahl mehr als 5% von der
  der Referenz). Bei Auswuchtmodul AUS oder ohne gebundenes Modul nimmt
  AUSWUCHTMODUL diese Reihe ein, 600 x 48px: bei MOTOR AUS öffnet es SETUP >
  WIRELESS auf dem Eintrag AUSWUCHTMODUL, und das Home-Feld dort führt zurück zu
  MOTOR & ESC. Bei MOTOR EIN ist es grau, öffnet nichts, und das Band zeigt
  `TIPPE ERST AUF MOTOR AUS: AUSWUCHTMODUL ÖFFNET SETUP NUR BEI MOTOR AUS`.
- Die untere Reihe, Tasten 48px hoch in 8 x 16: 2 LÄUFE, 3 LÄUFE (nur bei
  BLÄTTER 2, [Auswuchten](Balance-de.md#drei-läufe-ohne-index)), 4 LÄUFE
  und LÖSCHEN, je 60px; `-` (48px), die Blattzahl (`2 BLÄTTER`, 88px) und
  `+` (48px); PROPELLER (84px) und EDF (50px). Blattzahl und Rotor sind die
  von BALANCE: eine Änderung auf einem der beiden Bildschirme zeigt der
  andere. `-` und `+` stellen beim Aufsetzen 2 bis 12 ein. Ein Tipp auf die
  Zahl öffnet bei MOTOR AUS ihr Tastenfeld, das von BALANCE (1008 x 428px ab
  Körper-y 64, Tasten 242 x 72px); bei MOTOR EIN zeigt das Band
  `TIPPE FÜR DIE EINGABE DER BLÄTTER AUF MOTOR AUS; - UND + GEHEN BEI MOTOR EIN`.
  Das Tastenfeld deckt MOTOR AUS ab, daher schließt es das Einschalten;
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

Gilt die Grenze (`Grenze beim WUCHTEN` EIN und der erste Lauf mit dem Gas des
Prüfstands gefahren), steht in den Schritten 3 bis 5 `GAS BIS GRENZE` statt
`GLEICHES GAS`, und ein wegen seiner Drehzahl abgelehnter Test sagt, was hilft:

| Drehzahl des Tests | Schrittzeile |
| --- | --- |
| unter der des ersten Laufs, das Gas mehr als 1 Punkt unter der Grenze | `ANDERE DREHZAHL ALS BEI REFERENZ: GAS BIS GRENZE, TEST 0° DRÜCKEN` |
| darunter, das Gas an der Grenze | `WENIGER RPM ALS BEI REFERENZ: AKKU LADEN ODER GRENZE AUS, TEST 0° DRÜCKEN` |
| darüber | `MEHR RPM ALS BEI REFERENZ: WENIGER GAS, TEST 0° NOCHMAL DRÜCKEN` |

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

Die Tasten wirken beim Drücken und steuern keinen Ausgang, daher gehen sie auch
bei MOTOR EIN; AUSWUCHTMODUL und das Tastenfeld der Blattzahl brauchen MOTOR
AUS. Ohne frischen Bericht nimmt eine Lauftaste nichts auf, und das Band zeigt
`NICHTS VOM AUSWUCHTMODUL, NICHTS GEMESSEN: SCHALTE ES EIN`.

### LOG UMBENENNEN

![Die Tastatur von LOG UMBENENNEN](img/de/motor-logname.png)

LOG UMBENENNEN gibt dem MOTOR-Log, das dieser Prüfstand seit dem
Einschalten geschlossen hat, ein Label hinter seiner Nummer: Aus
`MOTOR042.CSV` wird `MOTOR042_kv1200.CSV`. Der Lauf behält Nummer, Art und
Platz unter [Logs](#logs), und der nächste Lauf erhält die Nummer darüber.

LOG UMBENENNEN ist ein Tipp, kein Halten: Umbenennen schaltet keinen
Ausgang. Der Knopf ist aktiv, solange alles davon gilt:

- MOTOR ist AUS, und MOTOR EIN wird nicht gehalten;
- keine Log-Datei ist offen: kein Lauf, keine CSV und kein Bericht eines Tests;
- seit dem Einschalten wurde ein MOTOR-Log geschlossen;
- die Karte, auf die das Log geschrieben wurde, ist noch eingebunden.

Sonst ist er gedimmt, und ein Tipp nennt den ersten Grund im Alarmband:

| Bedingung | Meldung |
| --- | --- |
| MOTOR EIN, auch nur gehalten | `SERVO oder MOTOR ist EIN, die Karte nur lesbar: erst ausschalten.` |
| eine Log-Datei offen | `Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.` |
| eine Umbenennung läuft | `Die Karte ist belegt. Benenne die Datei gleich noch einmal um.` |
| seit dem Einschalten kein MOTOR-Log | `Seit dem Start kein MOTOR-Log.`; bei Auto-Aufzeichnungen AUS `AUTO-AUFZEICHNUNGEN AUS unter SD CARD.` |
| die Karte seit dem Lauf entnommen oder getauscht | `MOTOR042.CSV ist nicht auf der Karte. Tippe in LOGS auf eine andere.` |

Die Meldung verschwindet, sobald der Knopf wieder aktiv ist, etwa wenn MOTOR
wieder AUS ist, und wenn die Tastatur öffnet. Eine seither gesetzte Meldung
bleibt.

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

Die Tastatur verdeckt MOTOR EIN und das Gas. MOTOR bleibt AUS, der
Drehknopf wirkt nicht, und ein Einschalten von anderer Stelle
schließt die Tastatur. Das Band mit STOP bleibt sichtbar.

Die Logger-Task des Panels benennt die Datei unter der Auftragssperre der Karte
um, die FILES und die Schreibzugriffe des Browsers teilen, und wartet höchstens
100ms darauf. Das Umbenennen ist ein Umbenennen von FILES: SERVO und MOTOR AUS,
ohne offene Log-Datei, die Namensregeln, und kein vorhandener Name wird
überschrieben. FatFs läuft auf diesem Panel ohne Dateisperre
(`CONFIG_FATFS_FS_LOCK` 0), und eine offen umbenannte Datei verlöre ihre
späteren Zeilen; die Sperre hält das Log geschlossen. Die Antwort erscheint im
Alarmband: ein Umbenennen als Erfolg, 4s in Grün, jedes andere Ergebnis als rote
Meldung für 30s.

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

OPTIONEN in der Fußleiste öffnet die 9 Einstellungen für Akku, Motor und
Gasausgang (`SET_CAT_ESC`) als Optionsliste, in Schemareihenfolge unter
drei Überschriften
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)):

| Überschrift | Einstellungen |
| --- | --- |
| AKKU | Zellen, Kapazität, Innenwiderstand |
| MOTOR | Motorpole, Nenn-kV, Grenze beim WUCHTEN |
| GASAUSGANG | Leerlaufpuls, Vollgaspuls, Rampengrenze |

Die Liste öffnet bei MOTOR AUS ohne gehaltenes MOTOR EIN und schließt, sobald
MOTOR eingeschaltet wird. Ihre Leiste zeigt
`[MOTOR & ESC] [MOTOR & ESC ZURÜCKSETZEN] [SPEICHERN]`; unter dem Namen stehen
Protokoll und Pins von ZIEL.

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

Leerlaufpuls und Vollgaspuls ändern sich nur bei MOTOR AUS. Der IOmcu übernimmt
die Endpunkte, solange MOTOR AUS ist, 300ms nach der letzten Änderung. Beim
Einschalten werden keine Endpunkte gesendet. Bei MOTOR EIN ist die Liste
geschlossen; wird MOTOR bei offener Liste eingeschaltet, schließt sie, und ein
offenes Endpunkt-Tastenfeld schließt mit ihr, ohne die Eingabe zu übernehmen.

Die 2s-Haltegeste gibt einer zuvor eingegebenen Änderung Zeit, den IOmcu zu
erreichen. Ist bei bestehender Verbindung noch eine Übertragung offen, wird das
Einschalten mit `Pulsbereich noch nicht an den IOmcu gesendet. Schalte neu ein.`
abgelehnt; MOTOR bleibt AUS. Lehnt der IOmcu das Paar ab oder speichert er
andere Werte, bleibt das Einschalten gesperrt. Eine Meldung nennt die nötige
Änderung. Erst eine Änderung hier, eine Zuordnung auf OUTPUTS oder eine
wiederhergestellte Verbindung kann das Paar wirksam machen ([Ein Pulsbereich
unterwegs](Safety-de.md#ein-pulsbereich-unterwegs)). Die übrigen 6 Einstellungen
lassen sich jederzeit ändern.

Alle Einstellungen nutzen einen gemeinsamen Speicher. Eine Änderung gilt
sofort; SPEICHERN fordert das Schreiben an. Das Panel schreibt den gesamten
Speicher im ersten Frame mit SERVO, MOTOR und Netzteilausgang aus und ohne
geladene oder gerade abgerufene Platinenzeichnung, derselbe Vorgang, den
SPEICHERN auf SETUP anfordert ([Werte behalten](Screens-setup-de.md#werte-behalten)).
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

Tippe auf die Gasknüppel-Zeile, um ESC STICK eine Ebene tiefer zu öffnen. Die
Sitzung belegt die gesamte Breite und verdeckt Aufgabenbereich, rechte Leiste
und Registerkarten. MOTOR EIN und Registerkarten können dadurch keine Berührung
erhalten. Beim Öffnen schaltet der Motor bei Bedarf aus, auch wenn ein anderer
Finger MOTOR AUS hält. Anstelle der Registerkarten erscheint ein
Ausgangsstreifen mit einer Zeile in der Schrift 10 x 20 ab x 12, y 4:

![ESC STICK unter dem Ausgangsstreifen](img/de/motor-stick.png)

```
ZIEL GPIO 0 GPIO 1 DSHOT300   NETZTEIL 7.60V  1.00A   MOTOR AUS
```

| Teil | Zeigt |
| --- | --- |
| `ZIEL` | das Protokoll und die zugeordneten Gas-Pins, wie sie die Zeile ZIEL des Felds STEUERUNG nennt, in höchstens 26 Zeichen; in der Warnfarbe, solange kein Pin zugeordnet oder die Zuordnung nicht ausgelesen ist |
| `NETZTEIL` | den gemeldeten Ausgangszustand des PD mini: `NETZTEIL 7.60V  1.00A`; `NETZTEIL EIN`, solange er eingeschaltet ist, aber Spannungs- und Stromwerte fehlen; `NETZTEIL AUS`; `NETZTEIL --`, solange das Netzteil nicht antwortet |
| `MOTOR AUS` oder `MOTOR EIN` | der Zustand des Motors; MOTOR EIN in der Gefahrenfarbe |

Der Streifen ist höchstens 100 Zeichen breit, 1000px, auf Englisch und auf
Deutsch. Er wird neu gezeichnet, wenn sich sein Text ändert. Seine Werte
stehen mit Dezimalpunkt, wie auf dem Panel.

In der Herstellerliste von ESC STICK schließt das Home-Feld die Sitzung und
führt zu PROGRAMMIEREN zurück, von dort zum Menü. Das Verlassen von MOTOR & ESC
auf jeder Ebene beendet einen Stick-Lauf, schaltet den von ihm eingeschalteten
Netzteilausgang aus, schaltet den Motor aus und schließt ESC STICK. Beim
Zurückkehren zeigt PROGRAMMIEREN seine Liste.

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
| Fußleiste | y 444 bis 492, 4px über dem Alarmband ([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)): `[ESC STICK] [START n / ABBRECHEN / OK] [OPTIONEN]` auf der Seite eines Profils, ihrem Lauf und ihrem Ergebnis |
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
beenden den Lauf: Gas auf MIN, Netzteil aus, MOTOR AUS. Grün an der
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

OPTIONEN in der Fußleiste öffnet die Optionsliste ([Die Fußleiste und die
Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)): Spannung und
Strombegrenzung unter NETZTEIL, die Zeiten der Pieptöne unter TIMING UND
ERKENNUNG. Keine davon ist gemessen. OPTIONEN nimmt einen Druck bei MOTOR AUS
und ohne laufenden Lauf an; sonst ist es grau, und ein Tippen zeigt
`OPTIONEN nur bei SERVO und MOTOR AUS. Schalte zuerst aus.` im Meldeband. Ein
Einschalten unter der offenen Liste schließt sie.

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

Zum ersten Mal hier? [Wohin mit dem Servo: J1 oder
J2?](Servo-de.md#wohin-mit-dem-servo-j1-oder-j2) erklärt die Anschlüsse, die
Spannung und die ersten Schritte.

SERVO öffnet auf seinem Hub: oben über die ganze Breite die Kachel MODELL,
1004 x 96px bei x 10 und y 10 des Bildschirms, darunter neun Kacheln von
328 x 96px bei x 10, 348 und 686 und y 116, 222 und 328, in der
Reihenfolge der Nutzung.

| Kachel | Bildschirm | Zeigt |
| --- | --- | --- |
| MODELL | MODELL | die Modelle auf der Karte, jedes mit Servos, Ports und Ausschlägen ([Modelle](Planes-de.md)) |
| LIVE | LIVE | das Zifferblatt, den Drehknopf, die Anzeigen SOLL-PULSBREITE, GEMESSEN und STROM; OPTIONEN öffnet das Servoprofil |
| SWEEP | SWEEP | das Zifferblatt mit dem Sweep; OPTIONEN öffnet KURVE, TEMPO, BEREICH und HALTEZEIT |
| TEST | TEST | das Feld AUTOMATISCHER TEST, die Grenzen von SUPPLY, der Verlauf und das Feld des Laufs, die Karte BEREIT an der Stelle des Ausgangsfelds, 2s HALTEN: SERVO EIN + START in der Fußleiste; OPTIONEN öffnet die Liste des automatischen Tests |
| LIMIT RUN | LIMIT RUN | Modus- und Ausgangszeile, UNTERES ENDE und OBERES ENDE und die Zustandszeilen auf der linken Karte, die Karte BEREIT statt des Ausgangsfelds, 2s HALTEN: SERVO EIN + START in der Fußleiste; OPTIONEN öffnet MODUS, SERVO, SERVOPULSE, STROM, Warten vor PWM, den Namen des Prüflings, die Notiz zum Lauf und die Testaufzeichnungen ([Starten](Servo-de.md#starten)) |
| RUDER | RUDER | Ausschlag in ° und mm, LÄNGE, 1000us, ZENTRIEREN, 2000us, NULLPUNKT und MAX LÖSCHEN, -10us und +10us ohne antwortenden Drehknopf ([Ruderausschlag](Servo-de.md#ruderausschlag)) |
| RUDER AUTO | RUDER AUTO | das Feld von AUTO statt LÄNGE und der Fahrtasten, GRAFIK rechts von TOLERANZ nach einem Lauf ([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)), die Karte BEREIT statt des Ausgangsfelds, 2s HALTEN: SERVO EIN + START in der Fußleiste ([AUTO-Endpoints](Servo-de.md#auto-endpoints)) |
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

Der Hub steuert nichts. Seine Fußleiste zeigt SERVO mit der Portzeile darunter,
einen leeren mittleren Platz und OPTIONEN, das die Liste des Servoprofils
öffnet. Solange die 5V der Programmierports EIN lesen, steht im mittleren Platz
`PROG 5V EIN 5.02V 0.120A` in Rot hinter einem Blitz, das letzte Fenster des
INA3221-Kanals, der die 5V überwacht, ohne Fenster `PROG 5V EIN --V --A`: die 5V
schalten nur die Funktionsbildschirme, und sie bleiben von einem
SERVO-Bildschirm zum nächsten an. Auf dem Hub ist SERVO AUS: jedes Verlassen
eines Funktionsbildschirms schaltet aus.

Das Home-Feld führt eine Ebene hinauf: vom Funktionsbildschirm zum Hub,
vom Hub ins Menü. Eine Liste, die Zeilen eines Laufs oder ein Feld darüber
schließt zuerst. Auf KST und HITEC ist das Home-Feld der Weg aus der
Sitzung: es beendet eine Sitzung, die keinen Port hält, und führt zum Hub
([Programmierer](#programmierer)).

Jeder Funktionsbildschirm hat denselben Rahmen. Das linke Feld ist 620px breit
und reicht von y 8 bis zum Feldboden bei y 436. Das rechte Feld, x 636 bis 1016,
beginnt mit der Taste PORT (y 8 bis 56). Auf LIVE, SWEEP und RUDER trägt es die
Zeilen von BEREIT und die Bedienelemente darunter, auf TEST, LIMIT RUN, RUDER
AUTO, KST und HITEC die Karte BEREIT. Kein Funktionsbildschirm hat NETZTEIL EIN
oder ein Feld PROG 5V: NETZTEIL EIN gehört zu SUPPLY, und das 2s-Halten von
SERVO EIN schaltet die Versorgung ein. TEST, LIMIT RUN und RUDER AUTO setzen SET
A von SUPPLY über ihre Zeile PD MINI. Die Fußleiste bei y 444 bis 492 hat drei
Plätze von 328 x 48px: den Namen der Funktion mit der Portzeile darunter, SERVO
EIN oder SERVO AUS (WERTE SCHREIBEN auf KST und HITEC) und OPTIONEN. OPTIONEN
ist grau, solange SERVO EIN ist oder ein Sweep oder ein Lauf läuft, und nennt
das beim Tippen im Alarmband. Auf LIVE öffnet OPTIONEN das Servoprofil, die
Liste des Hubs ([Einstellungen](#einstellungen)).

LIVE, SWEEP und RUDER zeigen BEREIT unter der Taste PORT: Zeilen von 30px ab y
96, jede mit [Zeichen](#die-zeichen-einer-ready-zeile), Bezeichnung von 10
Zellen und Zustand von 20. LIVE hat PORT, NULLPUNKT, VERSORGUNG und SIGNAL;
SWEEP hat PORT, VERSORGUNG und SIGNAL; RUDER hat PORT, WINKEL, NULLPUNKT,
VERSORGUNG und SIGNAL. 4px unter der letzten Zeile folgt die SET-Zeile, y 220
bis 268 auf LIVE, y 190 bis 238 auf SWEEP und y 250 bis 298 auf RUDER: SET V und
SET A, je 80 x 48px, 8px Abstand, und die Grafik bis zum Ende der Spalte, 180 x
48px.

| Element | LIVE | SWEEP | RUDER |
| --- | --- | --- | --- |
| TEMPO | Regler x 716 bis 1004, y 274 bis 314 (288 x 40px); TEMPO über seinem Wert in den 60px links davon | Bezeichnung bei y 244, Regler bei y 268 bis 308 über die ganze Spalte (356 x 40px) | keines |
| Typzeile, 356 x 32px | y 324 bis 356 | y 318 bis 350 | y 318 bis 350 |
| Tasten, je 174 x 48px | ZENTRIEREN und FREIGEBEN, y 360 bis 408 | SWEEP und FREIGEBEN, y 356 bis 404 | keine |

Ein Tippen auf die Typzeile öffnet das Servoprofil, die Liste des Hubs, an
der Stelle der OPTIONEN-Liste mit TYP im Blick; es öffnet nur bei SERVO AUS und
nennt sonst die Ablehnung im Alarmband, wie OPTIONEN. Die Schienenzeile bei
y 412 nennt das Messgerät dessen, was das Servo speist, und zeigt seine
Volt und Ampere, `5.02V  0.120A`, ohne Messwert `--V  --A`; mit dem
Netzteilmodell des Panels folgt SIMULIERT auf den Namen.

SET V und SET A sind die Sollwerte von SUPPLY, keine Kopie. Tippen öffnet das
Tastenfeld von SUPPLY, SPANNUNG oder STROMBEGRENZUNG, in den Grenzen von SUPPLY,
eingeengt durch dessen AUSGANGSGRENZEN. Ein Wert, der bei eingeschaltetem
Ausgang eingegeben wird, wartet auf die Rückfrage von SUPPLY, wo OPTIONEN,
RÜCKFRAGE IM BETRIEB, TASTENFELD sie verlangt, bei SERVO EIN wie bei SERVO AUS;
eine Spannung über 6.0V wartet auf das 2s-Halten der HV-Warnung. Solange ein
Programmierport den PD mini hält, sind die Werte blass, und Tippen nennt den
Grund im Alarmband. Am Programmierport des rbmod-Carriers läuft das Servo an den
festen PROG 5V: die Zeile zeigt `PROG 5V` über `5V FEST` und nimmt kein Tippen
an. Die Grafik ist die, die jeder Funktionsbildschirm zeigt, unten.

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

| Zeile | Haken, an: Blitz | Pfeil: SERVO EIN erledigt es | Dreieck oder Strich: SERVO EIN ist nicht gesperrt | Kreuz: SERVO EIN wird abgelehnt |
| --- | --- | --- | --- | --- |
| PORT | die Portzeile; auf einem Programmierport ist PORT-PWM an | auf einem Programmierport bei SERVO AUS mit PORT-PWM aus, `J1-1 PWM AUS` | PORT-PWM aus, und SERVO EIN schaltet es nicht ein, etwa solange eine Programmierung den Port hält; kein Ziel, oder seine Pins sind nicht ausgelesen | ein Port, der keinen Puls gibt, mit seinem Grund |
| WINKEL, RUDER | der Name der Winkelquelle | - | Dreieck, `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` | - |
| NULLPUNKT, LIVE | `GESETZT` | - | Strich, `NICHT GESETZT`: LIVE treibt auch ohne ihn; ein Tippen setzt den Nullpunkt, von dem GEMESSEN misst | - |
| NULLPUNKT, RUDER | `GESETZT` | - | Dreieck, `NICHT GESETZT`; ein Tippen setzt den Nullpunkt | - |
| VERSORGUNG | Blitz: `EIN` für PROG 5V, `EIN 6.00V` für den PD mini. Haken: die Schiene hat 3.0V oder mehr ohne PD mini, `FREMD GESPEIST` | bei SERVO AUS und aus, `GEHT MIT SERVO AN` | Dreieck: eine Schiene mit 3.0V oder mehr bei PD mini aus, `FREMD GESPEIST`, und SERVO EIN lässt den PD mini aus; kein PD mini antwortet, `EXTERN`; ein Programmierport hält den PD mini. Strich: PROG 5V wartet auf einen Port mit Kreuz | ein Sollwert über 6.0V, `TIPPEN: HV-WARNUNG`; PROG 5V nicht ausgelesen oder von einem Programmierport belegt |
| SIGNAL | Blitz, `EIN` | `2s HALTEN`; `SCHALTET EIN`, solange die Schritte des Haltens laufen, an einem Modulport `AM MODUL HALTEN` | Strich: eine andere Zeile nennt den Grund, aus dem SERVO EIN abgelehnt wird | eine Servoprogrammierung, ein Endlagenlauf oder ein automatischer Test, der das Einschalten sperrt, mit Namen |

Die Bezeichnung der Zeile VERSORGUNG nennt die Quelle: PROG 5V am
Programmierport des rbmod-Carriers, PD MINI, wo ein PD mini antwortet,
VERSORGUNG, wo keiner antwortet. Ein Tippen auf eine Zeile nennt ihren
Zustand im Alarmband, zum Beispiel `VERSORGUNG: Kein PD mini antwortet: Schalte die Servoversorgung selbst. Oder richte einen auf SUPPLY ein.`, außer das Tippen
behebt ihn. PORT öffnet die Portliste, WINKEL die Liste WINKELQUELLE
([Servo](Servo-de.md#winkelquelle)), die rote Zeile VERSORGUNG über 6.0V die
HV-Warnung. Keine Zeile nimmt einen Druck an,
solange ein anderer Druck gehalten wird oder die Schritte von SERVO EIN laufen.
NULLPUNKT nimmt sein Tippen bei SERVO EIN und bei SERVO AUS: ein Nullpunkt treibt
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

Die Schritte von SERVO EIN prüfen die Schiene in jedem Frame neu, bis sie das
EIN des PD mini anfordern. Eine Schiene, die bis dahin von anderswo
gespeist wird, beendet sie abgelehnt, alle Ausgänge aus. Aktuelle
Einschränkung: vom EIN des PD mini bis zu seiner Rückmeldung, bis zu
1000ms, kann der INA3221 eine an die Schiene angeschlossene Versorgung
nicht vom Ausgang des PD mini unterscheiden. Eine in dieser Zeit
angeschlossene Versorgung speist die Schiene neben dem PD mini, und die
Schritte schalten SERVO ein.

![LIVE auf dem rbmod-Carrier: PORT-PWM und PROG 5V hinter Pfeilen, SERVO EIN schaltet sie ein](img/de/servo-rbmod.png)

RUDER AUTO und LIMIT RUN behalten die Taste PORT und zeigen eine Karte BEREIT an
der Stelle des Ausgangsfelds: Zeilen von 30px ab y 96, je zehn, so viele, wie
die Karte über der Schienenzeile bei y 404 fasst, jede mit einem
[Zeichen](#die-zeichen-einer-ready-zeile), einer Bezeichnung von 10 Zellen und
einem Zustand von 20. Jeder Zustand steht auf einem erhabenen Schild von 24px
Höhe, sein rechtes Ende um 30° gegen die Senkrechte geschnitten, und die
Schilder einer Karte teilen die linke Kante, die der breiteste angezeigte
Zustand braucht: sein Text, je 9px links und rechts und der Schnitt von 14px.
Die Mitte ihrer Fußleiste ist 2s HALTEN: SERVO EIN + START, das PORT-PWM und die
Versorgung einschaltet, auf ihre Rückmeldung wartet, die Pulse einschaltet und
den Lauf in einem Halten startet ([Servo:
AUTO-Endpoints](Servo-de.md#auto-endpoints), [Servo:
Starten](Servo-de.md#starten)). Nichts vom Ausgangsfeld nimmt auf einem der
beiden Bildschirme einen Druck an. Ein Tippen auf BEREICH, PULS MIN bis PULS
MAX, öffnet das Servoprofil mit PULS MIN im Blick. Die Testaufzeichnungen haben
auf keiner der beiden vollen Karten eine Zeile: ihre OPTIONEN-Listen führen sie,
neben dem Namen des Prüflings.

TEST zeigt an derselben Stelle eine Karte BEREIT: acht Zeilen ab y 96, PORT,
MESSGERÄT, WINKEL, PD MINI, STUFEN, BEREICH, SIGNAL und LOG, und die
Schienenzeile bei y 404. WINKEL nennt die Winkelquelle, gelb, solange sie
eingeschaltet ist und nicht antwortet; sie verweigert nichts, und ein Tippen
darauf öffnet die Liste WINKELQUELLE ([Servo](Servo-de.md#winkelquelle)). Ein
Tippen auf BEREICH öffnet die OPTIONEN-Liste von TEST bei ihrer Zeile Bereich.
LOG zeigt die Testaufzeichnungen: `EIN`, oder `AUS` hinter einem Strich, dann
schreibt ein Lauf keine Datei. Ein Tippen schaltet sie um und speichert; während
eines Laufs oder seiner Startschritte wird es mit
`LOG: Der Lauf behält seine Einstellung. Schalte nach dem Lauf um.` abgelehnt,
und die Zeile zeigt den Stand vom Start des Laufs. LOG verweigert nichts. Die
Mitte seiner Fußleiste ist 2s HALTEN: SERVO EIN + START, das PORT-PWM
einschaltet, wo der Port es braucht, die Pulse einschaltet und den automatischen
Test in einem Halten startet; die Stufen des Laufs schalten den PD mini bei der
Spannung jeder Stufe. Während des Laufs lautet die Taste TEST BEENDEN und
beendet den Lauf beim Drücken. Die Grafik dessen, was das Servo speist, steht im
linken Feld unter den Grenzen von SUPPLY.

KST und HITEC behalten die Taste PORT und zeigen an der Stelle des
Ausgangsfelds eine Karte BEREIT: PORT, die Versorgung, die VERBINDEN der
Sitzung schaltet, und SERVO, das gelesene Servo; HITEC hat unter PORT
zusätzlich SERIE, D-SERIE oder KLASSISCH, deren Tippen die beiden über dem
linken Feld öffnet, solange die Sitzung keinen Port hält. Solange
die Versorgung EIN zeigt, schaltet ein Tippen auf ihre Zeile sie aus, auch
unter einem Feld über dem linken Feld. Die Mitte ihrer Fußleiste ist
WERTE SCHREIBEN der Sitzung; keiner der beiden Bildschirme hat SERVO EIN
([Programmierer](#programmierer)).

![RUDER AUTO auf dem rbmod-Carrier, die Folge SERVO EIN + START wartet auf die Rückmeldung von PROG 5V](img/de/servo-rudder-auto-start-rbmod.png)

PROG 5V, eingeschaltet von SERVO EIN auf LIVE, SWEEP oder RUDER oder von SERVO
EIN + START auf LIMIT RUN und RUDER AUTO, bleibt von einem SERVO-Bildschirm zum
nächsten an, auch auf dem Hub, und schaltet aus, sobald SERVO zu einem anderen
Bildschirm verlassen wird. Das Ende eines Laufs von LIMIT RUN oder RUDER AUTO
schaltet es aus.

Tastenfeld, Tastatur, Liste, Warnung, Bestätigungsdialog oder
Servoprogrammierung verdecken das linke Feld bis zum Feldboden. Das
rechte Feld, die Taste PORT und die Fußleiste bleiben sichtbar.

LIVE zeigt oben links den Winkel des Servohorns, darunter bei SERVO AUS
`ZUERST EINSCHALTEN`, sowie das Servo-Zifferblatt mit 150px Radius. Am unteren
Rand stehen drei gleich breite Anzeigen: SOLL-PULSBREITE in Mikrosekunden,
GEMESSEN in Grad und STROM in Ampere. Name und Einheit stehen über 44px hohen
Ziffern; die Anzeigen enden 8px über dem Feldboden. +90 und -90 stehen links
ihrer Skalenstriche.

Zahlen, die nicht in ihre 198px breite Spalte passen, etwa ein auf
`-1000000.00` begrenzter Strom, verwenden eine kleinere Schrift. Diese
Anzeigen erscheinen nur auf LIVE; die anderen Bildschirme zeigen den
Strom in der Zeile über der Grafik.

Das Servohorn wird mit Subpixelgenauigkeit gezeichnet. Seine Spitze liegt
98px von der Welle entfernt, bewegt sich 1,7px pro Grad und bleibt bei
jedem Schritt höchstens 0,1px von der berechneten Position entfernt.
Eine Bewegung zeichnet nur die umschließenden Rechtecke der alten und
neuen Position in jedem Bildpuffer neu, etwa 160px breit, sowie die
Ziffern für Winkel, SOLL-PULSBREITE und GEMESSEN. Die beiden Felder
werden nicht vollständig neu gezeichnet.

Ziehe bei SERVO EIN auf dem Bogen des LIVE-Zifferblatts, um eine Position
vorzugeben. Der kräftige Arm zeigt die gemessene, der blasse die
angeforderte Position. Ihr Abstand entspricht der Verzögerung des Servos.
Ringe um die Spitze pulsieren, solange das Servo angesteuert wird.

Beim Abheben bleibt die Position gehalten: Die Seite wiederholt den letzten
Befehl alle SERVO_HOLD_MS. **FREIGEBEN** führt die Ruder in die Mitte ihres Wegs
zurück, lässt die Pins aber zugeordnet und pulsend. Erst SERVO AUS beendet die
Pulsflanken; das Verlassen von SERVO schaltet ebenfalls aus.

Der eingeschaltete Drehknopf bewegt das Servohorn auf LIVE, SWEEP, RUDER
und RUDER AUTO von seiner aktuellen Position aus
([der Knopf](Screens-setup-de.md#panel-der-drehknopf)). Auf dem Hub, TEST, LIMIT RUN, KST,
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
Servohorn und der gesendete Puls folgen dem gefilterten Winkel; bei
90°/s Fingerbewegung liegen sie 1,8° zurück.

Der Filter gleicht die unterschiedlichen Intervalle der Touch-Abfragen
(10,5ms) und Frames (16,6ms) aus. Bei 90°/s bewegt sich das Servohorn
1,0° bis 1,8° pro Frame, ungefiltert wären es 0,5° bis 2,1°. Nach normalem
Loslassen läuft das Ziel bis zum letzten Fingerwinkel weiter und legt
99% des Restwegs in 100ms zurück.

Jeder andere Befehl beendet den Filter sofort: SERVO AUS, STOP, FREIGEBEN,
ZENTRIEREN, SWEEP oder eine Knopfdrehung, selbst wenn sie denselben Puls wie der
letzte Filterbefehl ergibt. Auch eine vorzeitige Unterbrechung der Ziehbewegung
beendet ihn: ein Finger auf dem Statusband, STOP oder Alarmband, ein Druck mit
der Track-ID des ziehenden Fingers, nachdem dessen Abheben verloren ging, oder
das Hineingleiten des ziehenden Fingers ins Statusband. Ein zweiter Finger an
anderer Stelle der Seite lässt die Ziehbewegung weiterlaufen: Auf SPEED ändert
er die Rate, und die laufende Bewegung übernimmt sie. Ein zweiter Finger auf dem
Zifferblatt nimmt dem ersten nichts; ZENTRIEREN, SWEEP und FREIGEBEN unter einem
zweiten Finger beenden die Ziehbewegung und übernehmen das Servohorn. Der Filter
stoppt am erreichten Winkel und sendet keine weiteren Befehle. Bei SERVO AUS
bewegt er nichts. Das nächste Einschalten beginnt in Ruhelage ohne verbleibende
Zieheingabe.

SERVO steuert die der Rolle Ruder zugeordneten Kanäle. Pins und Protokolle
ergeben sich aus deren Zuordnung. Die acht PPM-Kanäle zählen ebenfalls
als Ruder; ein zugeordneter PPM-Ausgang folgt SERVO wie ein SERVO-PWM-Ausgang.
Ohne zugeordneten Ruderkanal sendet die Seite keinen Positionsbefehl und
kein Pin bewegt sich.

TEMPO begrenzt die Bewegung des Ausgangs in Grad pro Sekunde des
Servohornwegs. Bei 100% werden Befehle unmittelbar weitergegeben; das
Servo bewegt sich mit seinem eigenen Tempo. Unter 100% verändert der
Prüfstand den Sollwert entlang einer Rampe. Bei 30% dauert derselbe Weg
dreimal so lange wie bei 90%. Eine Änderung gilt sofort für eine gehaltene
Position. Ohne Rückmeldung folgt die Zeichnung demselben Tempo; bei 100%
springt sie direkt zur angeforderten Position.

**Vor jeder Servobewegung SERVO EIN.** SERVO EIN aktiviert die Ruderausgänge und
einen pulsenden PROG-PORT. Gas-Ausgänge senden dabei keinen Puls ([Einschalten
je Rolle](Link-de.md#ein-arm-für-eine-rolle)). Sind die Ruderausgänge aus,
schreibt der IOmcu Pulse der Länge null auf die PWM-Pins und die Seite nimmt
keine Position an. Die Sollposition ändert sich nur, wenn das Servo ihr folgen
kann.

SERVO EIN benötigt dieselbe 2s-Haltegeste und denselben Farbwechsel wie auf
MOTOR & ESC. Bei SERVO EIN heißt die Taste SERVO AUS, ein Druck schaltet aus.
Auch das Verlassen von SERVO schaltet aus und gibt den Pin frei. Eine
unsichtbare Seite kann so weder ein Servo halten noch SERVO EIN lassen.

Auf LIVE, SWEEP und RUDER schaltet SERVO EIN auch ein, was aus ist und was es
schalten kann: PORT-PWM auf einem Programmierport, dann PROG 5V auf dem
rbmod-Carrier oder den Ausgang des PD mini. Der Hinweis des Haltens lautet
`Halte 2s: Port, Versorgung und Pulse gehen an.`, und die Taste blinkt 300ms,
wenn das Halten auslöst. Das Halten führt dann die gemeinsamen Schritte des
Starts von RUDER AUTO aus: PORT-PWM, die Versorgung, ihre Rückmeldung in 1000ms,
dann das Signal in 500ms. Die Taste nennt jeden Schritt in Gelb,
`RÜCKMELDUNG ...`; ein Tippen darauf beendet sie mit allem aus. Ein Schritt, der
scheitert, schaltet alle Ausgänge aus und nennt sich im Alarmband, zum Beispiel
`PROG 5V FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`;
das Band geht, wenn der Bildschirm verlassen wird. Ist nichts aus, schaltet das
Halten die Pulse sofort ein.

Der IOmcu weist jedes ON einer Versorgung ab, solange sein Failsafe ausgelöst
ist (FEHLER 01, zum Beispiel nach einem Neustart nur des Panels). Zeigt das Band
beim Halten FEHLER 01 und kein FEHLER 10, beginnen die Schritte mit FAILSAFE
LÖSEN: Das Panel schreibt CLEAR, dasselbe Schreiben wie vor jedem Einschalten,
bei SERVO AUS, und liest STATUS erneut. FEHLER 01 muss innerhalb von 500ms
erlöschen; sonst enden die Schritte mit allem aus und
`FAILSAFE LÖSEN FEHLGESCHLAGEN: NACH 500ms NOCH AUSGELÖST`. FAILSAFE LÖSEN hebt
nur auf, was das CLEAR vor dem Einschalten aufhebt. FEHLER 10, ein gedrückter
STOP und ein Programmierer, der einen Port hält, bleiben. Bei einem FEHLER 01,
der erst nach dem ON der Versorgung gelesen wird, enden die Schritte sofort mit
`Das Netzteil bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.`
und warten auf keine Rückmeldung. Bei FEHLER 10 enden sie sofort mit
`Das Netzteil bleibt aus: kein Heartbeat (FEHLER 10). Prüfe STOP-Taster und Heartbeat-Leitung.`
Zeigt das Band stattdessen HWSTOP, lautet die Zeile
`Das Netzteil bleibt aus: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung.`

NETZTEIL EIN und PROG 5V EIN auf SUPPLY sowie die Servoversorgung und PROG 5V
EIN auf RECEIVER beginnen mit demselben FAILSAFE LÖSEN. Am Ende des 2s-Haltens
schreibt das Panel CLEAR, wenn SERVO und MOTOR AUS sind, FEHLER 01 als einziger
Fehler steht, kein STOP gesetzt ist, kein Port gehalten wird und der Link
steht. Das ON geht, sobald FEHLER 01 erloschen ist; vorher ist nichts an. Nach
500ms endet das Halten mit `FAILSAFE LÖSEN FEHLGESCHLAGEN: NACH 500ms NOCH
AUSGELÖST` und ohne ON. Ein STOP in der Wartezeit verwirft das ON
([Arm-Latch](Safety-de.md#arm-latch), `test_on_clear`).

Bei SERVO oder MOTOR EIN, einem gehaltenen Port oder einem weiteren Fehler neben
FEHLER 01 wird das ON nicht gesendet, und das Alarmband sagt es. Weist das Panel
oder der IOmcu ein ON von AUSGANG auf SUPPLY oder der Servoversorgung auf
RECEIVER ab, erscheinen die zwei Warnungen von oben. Bei PROG 5V EIN lauten sie
`PROG 5V bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.`
und
`PROG 5V bleibt aus: kein Heartbeat am IOmcu. Prüfe STOP-Taster und Heartbeat-Leitung.`
Das Lösen von STOP löscht FEHLER 01 auf jedem Bildschirm, FEHLER 10 nicht
(`test_supply_refused`).

SERVO EIN lässt den PD mini aus, wenn sein Sollwert über 6.0V liegt: nur die
HV-Warnung von NETZTEIL EIN schaltet ihn dann ein, und ein Tippen auf die
rote Zeile VERSORGUNG öffnet sie. SERVO EIN lässt ihn auch aus neben einer
Schiene, die ein INA3221 bei PD mini aus mit 3.0V oder mehr misst; ohne
INA3221-Fenster auf der Schiene misst sie nichts, und SERVO EIN schaltet den PD
mini ein. Eine rote Zeile lehnt das Halten ab und nennt sich im
Alarmband.

Auf diesen drei Bildschirmen schalten SERVO AUS, STOP, ein Fehler und eine
verlorene Verbindung alle Ausgänge aus: die Pulse, PROG 5V und den Ausgang des
PD mini. Ein Verlassen schaltet die Pulse und den PD mini aus; PROG 5V bleibt
zwischen den SERVO-Bildschirmen an.

Die Bedienelemente verhalten sich je nach Zustand so:

| Bedienelement | SERVO AUS | SERVO EIN |
| --- | --- | --- |
| Das Zifferblatt | abgelehnt: kein Befehl, Horn und SOLL-PULSBREITE bleiben | fordert die Stellung unter dem Finger an |
| Drehknopf | abgelehnt; die Drehung wird nicht gespeichert | bewegt das Horn vom befohlenen Wert aus |
| -10us, +10us auf RUDER, solange `Drehknopf` AUS ist oder der Knopf nicht antwortet | abgelehnt; gedimmt gezeichnet | verschiebt den Puls um 10us vom befohlenen Wert aus, Halten wiederholt; ein Halten endet an WEG oder an PULS MIN oder MAX, je nachdem, was zuerst kommt |
| ZENTRIEREN | abgelehnt; gedimmt gezeichnet | fordert PULS MITTE plus TRIMMUNG an |
| SWEEP, PAUSE, PAUSIERT | abgelehnt; gedimmt gezeichnet | startet, pausiert und setzt den Sweep fort |
| FREIGEBEN | sendet die Freigabe; der gezeigte Wert bleibt | zentriert die Ruderflächen; der gezeigte Wert wird zur Ruhelage |
| TEMPO | wird gesetzt; sendet nichts | wird gesetzt; eine gehaltene Stellung wird mit der neuen Rate erneut gesendet |
| Die Liste des Hubs: TYP, PULSRATE, PULS MIN, MITTE und MAX, TRIMMUNG, WEG, UMKEHREN | werden auf dem Hub gesetzt, wo SERVO AUS ist; das nächste Einschalten ruht unter ihnen | nicht erreichbar: das Verlassen eines Funktionsbildschirms zum Hub schaltet aus |
| PORT | ein Tippen öffnet die Liste mit OUTPUTS und den 4 Programmierports | gesperrt; nennt die Sperre im Alarmband |
| SET V, SET A auf LIVE, SWEEP und RUDER | ein Tippen öffnet das Tastenfeld | ein Tippen öffnet das Tastenfeld |
| Die Zeilen von BEREIT auf LIVE, SWEEP und RUDER | ein Tippen behebt die Zeile oder nennt ihren Zustand | kein Druck |
| 2s HALTEN: SERVO EIN + START auf TEST | schaltet SERVO ein und startet den Lauf nach der Haltegeste | startet den Lauf nach der Haltegeste |

Bei SERVO AUS ist das Servohorn abgeblendet und LIVE zeigt `ZUERST EINSCHALTEN`.
Servohorn und SOLL-PULSBREITE behalten die zuletzt angesteuerte Position,
nach einem Neustart PULS MITTE. Eine bei SERVO AUS geänderte Pulsbreite ändert
die für diesen Winkel angezeigten Mikrosekunden; WEG begrenzt den Winkel
nicht.

Die Spalte SERVO AUS gilt bereits, sobald die Seite das Ausschalten anfordert,
durch Antippen oder Verlassen, oder STOP bei SERVO EIN gedrückt wird, bevor die
Meldung SERVO AUS eintrifft. Sweep, Pause, gehaltene Position und automatischer
Test enden mit dieser Anforderung.

Beim Einschalten wird die Sollposition zur Ruhelage der Pins: der Mitte zwischen
den Kanalendpunkten, 1500us bei STANDARD PWM oder 760us bei NARROW 760, ohne
TRIMMUNG. Ohne Rückmeldung erscheint das Servohorn sofort dort. Die erste
Ziehbewegung oder Knopfdrehung beginnt bei diesem Wert, unabhängig von der
vorherigen Anzeige. Eine Drehung um 1% mit STANDARD PWM fordert 1510us an. Eine
Änderung von Typ oder Pulsbreite bei SERVO EIN vor dem ersten Positionsbefehl
verschiebt Ruhelage und Anzeige gemeinsam.

Liegt beim Ein- oder Ausschalten oder bei einem Stopp ein Finger auf dem
Zifferblatt, kann er nichts ändern. Hebe ihn ab und drücke erneut. Eine noch
nicht gesendete Position, ein Sweep oder eine Pause wird beim Ausschalten oder
beim Stopp verworfen. Eine Knopfdrehung in diesem Zustand wird zurückgenommen;
die Anzeige kehrt zum Wert davor zurück.

FREIGEBEN bei SERVO EIN stellt dieselbe Ruhelage wie das Einschalten her: 1500us bei
STANDARD PWM oder 760us bei NARROW 760, ohne TRIMMUNG. Die Sollposition
folgt; das Servohorn wird mit TEMPO dorthin laufend gezeichnet. Eine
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
([SENSORS](Screens-setup-de.md#sensors-die-ina3221-bausteine)). Vor IOmcu-Protokoll 4.25 ist
das CH1 des einzelnen über SENSE ausgelesenen Bausteins.

![Das Modell des Panels als Netzteil](img/de/servo-model.png)

Auf dem [rbmod-Carrier](Carrier-de.md#versorgung) zeigt kein SERVO-Bildschirm
das Feld PROG 5V. Auf LIVE, SWEEP und RUDER nennt die Zeile VERSORGUNG PROG 5V,
und SERVO EIN schaltet sie ein; auf LIMIT RUN und RUDER AUTO tut es SERVO EIN +
START. Auf KST und HITEC zeigt die Zeile der Versorgung EIN, solange die 5V an
sind, und ein Tippen schaltet sie aus. Hält ein Programmierport die 5V, schaltet
das Tippen nichts, und das Alarmband meldet
`Eine Programmierung belegt einen PROG-Port und dessen 5V. Tippe dort auf VERLASSEN.`
Beim Verlassen von SERVO werden die von SERVO EIN, von SERVO EIN + START oder
von VERBINDEN der Servoprogrammierung eingeschalteten 5V abgeschaltet, auch nach
einer Sitzung, die sie aus- und eingeschaltet hat. Solange eine Sitzung den Port
hält, bleiben die 5V an und gehen mit der Portfreigabe aus, außer SERVO wurde
zuvor wieder geöffnet; wird SERVO in der Auszeit des Versorgungszyklus der
Sitzung verlassen, kommen die 5V nicht wieder. Ein laufendes VERBINDEN wird
abgebrochen, und seine 5V gehen aus.

SUPPLY zeigt das Feld PROG 5V ([Netzteil](#netzteil)); die Regeln stehen
unter [Carrier, Das Feld PROG 5V](Carrier-de.md#das-feld-prog-5v). Nach
jedem ON, dem des Felds, von SERVO EIN oder einer Sitzung, müssen die 5V
innerhalb von 200ms 4750mV oder mehr lesen; sonst gehen alle Ausgänge aus
und die Bandmeldung `PROG 5V FEHLT: 3.1V NACH 200ms. VERSORGUNGSSPANNUNG PRÜFEN`.
Zwei Fenster unter 3000mV danach lösen denselben Fehler aus, mit
`PROG 5V brach ein (INA3221 0x40 CH3: 0.12V), alles aus. Prüfe Servo und Kabel.`
([Carrier, PROG 5V fehlt oder ausgefallen](Carrier-de.md#prog-5v-fehlt-oder-ausgefallen)).
Solange der PD mini den Eingang des Carriers unter 13,5V liest, zeigt die
Zeile PROG 5V der Karte BEREIT auf KST, HITEC, LIMIT RUN und RUDER AUTO
`EINGANG 5.1V < 15V` in Rot, und VERBINDEN und SERVO EIN + START werden mit
`EINGANG 5.1V: BENÖTIGT 15V. VERSORGUNGSSPANNUNG PRÜFEN` abgelehnt
([Carrier, Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)).

![KST mit dem Eingang bei 5,1V: VERBINDEN abgelehnt](img/de/servo-kst-rbmod-input.png)

![Die KST-Programmierung hält die 5V](img/de/servo-kst-rbmod.png)

Das Messgerät wird bei jeder Abfrage gewählt
([die Strommonitore](Screens-setup-de.md#sensors-die-strommonitore)). Der INA3221 übernimmt,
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

GEMESSEN zeigt den Servohornwinkel aus der gewählten Quelle AS5600, IMU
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
SERVO EIN schaltet das Netzteil ein, SERVO AUS und STOP schalten es aus. Am
Programmierport des rbmod-Carriers steht dort PROG 5V mit festen 5V, ohne
Druck.

- Tippe auf einen Sollwert, um das Tastenfeld über dem linken Feld zu
  öffnen. Werte außerhalb der Grenzen werden wie auf SUPPLY begrenzt.
- Bei eingeschaltetem Ausgang wartet ein eingegebener Sollwert auf
  NETZTEIL IST EINGESCHALTET mit ÜBERNEHMEN und ABBRECHEN. Ausgenommen ist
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
  Sitzungssollwerten eingeschaltet, fragt SERVO unter NETZTEIL IST
  EINGESCHALTET nach deren Wiederherstellung:
  `Netzteil-Sollwerte 5.50V 2.00A am eingeschalteten Ausgang wiederherstellen?`
  mit JA und NEIN. JA behandelt die Werte wie eine Eingabe, einschließlich
  NUR HV-SERVOS. NEIN behält die Sitzungssollwerte bis zum nächsten AUS
  ([Servoprogrammierung, Die Versorgung](ServoProgrammer-de.md#die-versorgung)).
  Andere Arten der Portfreigabe lösen diese Rückfrage nicht aus.

- Über einem Spannungssollwert von 6,0V, unabhängig vom Eingabeort, schaltet
  SERVO EIN den PD mini nicht ein. Die Zeile VERSORGUNG hat dann ein Kreuz und zeigt
  `TIPPEN: HV-WARNUNG`; ein Tippen öffnet NUR HV-SERVOS mit der Spannung. Nur
  das vollständige 2s HALTEN: NETZTEIL EIN dort schaltet ein; STOP beendet das
  Halten.
- Beim Verlassen schaltet SERVO einen Ausgang aus, den es über SERVO EIN, die
  HV-Warnung, einen Test oder VERBINDEN eingeschaltet hat. Hält eine
  Servoprogrammierung den Port, bleibt der Ausgang an, damit Sitzung und
  Schreibvorgang nicht unterbrochen werden. Er schaltet bei der Portfreigabe
  aus, außer SERVO wurde zuvor wieder geöffnet. In der Auszeit des
  Versorgungszyklus der Sitzung verlassen, kommt der Ausgang nicht wieder. Ein
  laufendes VERBINDEN wird abgebrochen, und sein Ausgang geht aus. Auch eine
  noch ausstehende Einschaltanforderung von SERVO zählt dazu, wenn der Port das
  Netzteil übernimmt. Ein von einer anderen Seite eingeschalteter Ausgang bleibt
  unverändert; einer, den keine Seite eingeschaltet hat, geht aus (siehe
  SUPPLY). Servoprogrammierung, Tastenfelder und Dialoge gehören zu SERVO; ihr
  Öffnen ist kein Verlassen.

**SWEEP führt eine Kurve auf dem IOmcu aus.** Ihr Timing hängt damit nicht
von der Verbindung ab. Die Liste von SWEEP bestimmt KURVE (Rechteck, Sinus
oder Dreieck) und TEMPO (0,05 bis 5 Zyklen pro Sekunde). HALTEZEIT des
automatischen Tests bestimmt die Pause an jedem Ende. Die Kurve liegt
um PULS MITTE. BEREICH ist ein Anteil des erlaubten Wegs, begrenzt durch
WEG und den näheren Wert von PULS MIN und MAX. TEMPO im rechten Feld
begrenzt die Bewegung wie eine Ziehbewegung; TRIMMUNG gilt nicht.

Das Panel berechnet dieselbe Kurve und richtet ihr Timing nach dem Start
des IOmcu aus. Erst nach dessen Bestätigung zeichnet es einen neuen oder
fortgesetzten Sweep; bis dahin bleibt das Servohorn an der Ausgangsposition.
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
setzt das Panel das Servohorn dann auf die geschätzte Ausgangsposition
zum Bestätigungszeitpunkt, aus Kurve und Tempobegrenzung berechnet.
Eine inzwischen geänderte TEMPO-Einstellung erreicht den IOmcu erst beim
Fortsetzen.

Nach einem Tipp auf PAUSIERT bleibt das Servohorn stehen, bis das
Fortsetzen bestätigt ist. Das Panel fährt dann von der gespeicherten
Phase aus weiter, anhand der Zeitpunkte beider Bestätigungen. Das gilt
auch, wenn der Tipp vor der HOLD-Bestätigung eintrifft: Diese setzt das
Servohorn weiterhin auf die gehaltene Position; von dort geht es weiter.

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
Das Panel gibt dann die Ruder zur Mitte frei und zeichnet das Servohorn
dort. Ebenso endet die Pause, wenn HOLD erst nach einer Wiederholung oder
mehr als 500ms beantwortet wird. Der IOmcu könnte freigegeben und an
anderer Stelle wieder gehalten haben; der Winkel ist dem Panel dann
unbekannt. Das Ende der Pause verhindert, dass eine spätere Profiländerung
diesen unsicheren Winkel anfordert.

Verbindungsverlust beendet Sweep und Pause und zeichnet das Servohorn in
Ruhelage. Der IOmcu setzt die Ruder 500ms nach dem letzten empfangenen
Schreiben in Ruhe. Nach Rückkehr der Verbindung werden keine alten Sweep-
oder Haltebefehle gesendet; der nächste Tipp startet einen neuen Sweep.

Zifferblatt, ZENTRIEREN, FREIGEBEN, STOP, das Ausschalten und das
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

SWEEP ist bei SERVO EIN mit zugeordnetem Ruder, bestehender Verbindung und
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

**2s HALTEN: SERVO EIN + START beginnt den automatischen Test** in der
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
| PORT | der Port, der das Servo ansteuert | PORT-PWM aus bei SERVO AUS | ein Port, den eine Programmierung hält; PORT-PWM aus bei SERVO EIN; ein Programmierport des rbmod-Carriers mit festen 5V: `PROG-PORTS LAUFEN MIT FESTEN 5V: KEINE STUFEN` |
| MESSGERÄT | das Messgerät der Servoschiene | - | - |
| PD MINI | der Ausgang und SET A von SUPPLY, die Strombegrenzung des Laufs: `EIN 2.00A` | `EIN BEI START 2.00A`: der PD mini aus, die Stufen des Laufs schalten ihn ein | kein Netzteil antwortet; der PD mini aus, während der INA3221 3.0V oder mehr auf der Schiene misst: `SCHIENE UNTER SPANNUNG BEI PD MINI AUS: FREMD GESPEIST` |
| STUFEN | die Stufen, `4.8-6.0V, BROWN-OUT` | eine Stufe über 6.0V, hinter einem Dreieck: ein Tipp öffnet NUR HV-SERVOS | keine Stufe gewählt; eine Stufe außerhalb der Spannungsgrenzen von SUPPLY |
| BEREICH | die beiden Enden in us | - | BEREICH und WEG legen beide Enden auf PULS MITTE |
| SIGNAL | EIN | AUS: das Halten schaltet ein; `--` hinter einem Strich, solange ein anderer Grund das Halten sperrt | ein Endlagenlauf oder RUDER AUTO läuft; ein Bericht wird noch geschrieben |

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
`AUSSERHALB GRENZEN`, `PWM FEHLT: ERST AUS`, `SERVOPROGRAMMIERUNG`,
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

Das Halten dauert 2s, weil es die Pulse und das Netzteil einschaltet und das
Servo bewegt. Die Einstellungen werden gelesen, wenn das Halten auslöst; eine
Änderung danach gilt für den nächsten Lauf. Der Prüfstand hat 500ms, um SERVO
EIN zu melden; danach scheitert die Folge als `SIGNAL: ...`, SERVO und alle
Ausgänge aus. Bei eingeschaltetem HV-SERVO und einer Stufe über 6.0V öffnet ein
Tipp stattdessen NUR HV-SERVOS mit der höchsten Stufe; dessen 2s HALTEN: SERVO
EIN + START schaltet ein und startet. Jeder Neustart schaltet HV-SERVO aus.

TEST bleibt beim Start sichtbar; die Zustandszeile nennt die aktuelle
Stufe. Ein 346px breites Lauffeld unter dem Feld, ab y 204, zeigt Stufe
und Phase sowie neben TEST BEENDEN das Messgerät: `PD mini`, einen
INA3221-Kanal wie `INA 0x41 CH2` oder `SIMULATION`. Der Lauf verwendet bis
zum Ende das beim Start gewählte Messgerät
([Der Strommesser des Laufs](Servo-de.md#der-strommesser-des-laufs)) und
steuert Servo, Sollwerte und Schalter von SUPPLY.

Jedes Ende des Laufs, BESTANDEN und TEST BEENDEN eingeschlossen, schaltet SERVO
aus; der nächste Lauf schaltet es mit seinem Halten wieder ein. Der Lauf endet
vorzeitig mit Ausgang aus und zur Mitte freigegebenem Servo bei TEST BEENDEN (in
der Fußleiste oder im Lauffeld), STOP, SERVO AUS, Verbindungsverlust, Verlassen
von SERVO, Berühren des Zifferblatts, ZENTRIEREN, SWEEP, FREIGEBEN, Antippen
eines Sollwerts, Änderungen von Typ, Pulsen, TRIMMUNG, WEG, UMKEHREN oder TEMPO,
verlorenen Touch-Ereignissen oder den Netzteilbedingungen in [der
Liste](Servo-de.md#was-einen-lauf-beendet).

Nach dem Lauf werden die vorherigen SUPPLY-Sollwerte wiederhergestellt,
unabhängig von der sichtbaren Seite. Das wartet auf den gesendeten
AUS-Befehl und einen danach erfassten Messwert, mit dem das Netzteil
selbst AUS bestätigt. Die Panelanforderung genügt nicht: Der PD mini folgt
erst einen Verbindungsaustausch und eine Modultransaktion später. Keine
Einschaltanforderung darf ausstehen, und NETZTEIL EIN darf weder auf SUPPLY
noch auf der HV-Warnung von SERVO gehalten werden. Nach dem Laufende geänderte Sollwerte
bleiben unverändert.

![Ein Lauf](img/de/servo-run.png)

Das Ergebnis bleibt bis SCHLIESSEN im Feld des Laufs und bis zum nächsten Lauf
unter ZULETZT. Es zeigt BESTANDEN mit der längsten Stellzeit und dem höchsten
Haltestrom oder NICHT BESTANDEN oder ABGEBROCHEN mit Grund, dazu die in
`USER/LOGS` gespeicherten Dateien: `ATESTnnn.CSV` und `+ .TXT`, sobald der
vollständige Bericht die Karte erreicht hat. Bei Testaufzeichnungen AUS
unter [Setup](Screens-setup-de.md#setup) > SD CARD steht `TESTAUFZEICHNUNGEN AUS`; es werden
keine Dateien geschrieben. GRAFIK in der Zeile der Datei im Feld öffnet
`ATESTnnn.CSV` als Grafik in LOGS
([GRAFIK auf den Ergebniskarten](#grafik-auf-den-ergebniskarten)).

![Ein Ergebnis](img/de/servo-result.png)

Ein Lauf mit INA3221-Fenstern nennt das Messgerät auch im Ergebnis, wie
in der Zeile über der Grafik:

![Ein Ergebnis am INA3221](img/de/servo-result-ina.png)

NICHT BESTANDEN nennt in einer Zeile die erste überschrittene Grenze, den
Messwert des Laufs und dahinter die Grenze. Die Reihenfolge ist
Blockierschwelle, Haltestrom, Ruhestrom und Stellzeit, dann Bewegungen, die
begannen und nicht endeten. Der Bericht listet jede Grenze
([Automatischer Test](Servo-de.md#automatischer-test)).

| Zeile | Was überschritten ist |
| --- | --- |
| `BLOCKIERT: 1.240A ÜBER 1.00A` | die Blockierschwelle |
| `HALTESTROM 0.122A ÜBER 0.100A` | Haltestrom max |
| `RUHESTROM 0.122A ÜBER 0.100A` | Ruhestrom max |
| `STELLZEIT 700ms ÜBER 500ms` | Stellzeit max |
| `BEWEGUNGEN NICHT BEENDET: 2` | Bewegungen, die begannen und ihr Ende nicht erreichten |

![Ein Ergebnis über der Grenze des Haltestroms](img/de/servo-result-fail.png)

**2s HALTEN: SERVO EIN + START beginnt die Endlagensuche** auf LIMIT RUN.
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

Die zehn Zeilen der Karte BEREIT sind PORT, SERVO, MESSGERÄT, WINKEL, SCHIENE,
BEREICH, PROGRAMMER, die Versorgung (PROG 5V, PD MINI oder VERSORGUNG), PORT-PWM
und SIGNAL. PROG 5V zeigt `EIN 5.0V`, PD MINI mit SET A von SUPPLY
`EIN 5.0V 2.00A`, und ein Tipp auf PD MINI öffnet das Tastenfeld von SET A
([Servo: Die Strombegrenzung des
Laufs](Servo-de.md#die-strombegrenzung-des-laufs)). 2s HALTEN: SERVO EIN + START
stellt ein PD mini auf 5,0V, schaltet PORT-PWM und die Versorgung ein, liest sie
zurück, schaltet die Pulse ein und startet den Lauf ([Servo: Die 5,0V des
Laufs](Servo-de.md#die-50v-des-laufs)). Während des Laufs zeigt das Halten LAUF
BEENDEN, und OPTIONEN ist grau. Für jedes Schreiben schaltet der Lauf SERVO
selbst aus und wieder ein; die Zeile SIGNAL zeigt AUS, solange eine Sitzung die
Pulse aus hält. Nach dem letzten Befehl des Laufs gehen SERVO und die Versorgung
des Servos aus. STOP, SERVO AUS, Link-Verlust, das Verlassen des Bildschirms,
ein Abbruchgrund des automatischen Tests oder ein NICHT BESTANDEN beenden den
Lauf mit allen Ausgängen aus; nach einem NICHT BESTANDEN in einer Sitzung geht
die Versorgung aus, sobald das LEAVE den Port zurückgegeben hat. Der Lauf
schreibt `LIMITnnn.CSV`, eine Zeile je bewerteter Stellung, und den Bericht
`LIMITnnn.TXT`. Urteil, Werte oder Endlagen und `LIMITnnn.TXT`, bei
ausgeschalteten Testaufzeichnungen `TESTAUFZEICHNUNGEN AUS`, bleiben bis zum
nächsten Lauf auf den Zustandszeilen. GRAFIK neben der Zeile des Berichts öffnet
`LIMITnnn.CSV` als Grafik in LOGS ([GRAFIK auf den
Ergebniskarten](#grafik-auf-den-ergebniskarten)).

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
| Kreuz auf einer Scheibe | rot | fehlt: sperrt START, SERVO EIN oder VERBINDEN; ein Ausgang, der an ist, sagt es, `EIN: UNTER 4.8V` |
| Pfeil | grün | START, SERVO EIN oder VERBINDEN erledigt es selbst, `START SCHALTET EIN` |
| Blitz | rot, der Wert auch | Spannung oder Pulse sind über diese Zeile an, und eine Versorgung zeigt `EIN`: die Versorgung, der Puls, SIGNAL |
| Strich | grau | nicht nötig: wartet auf PORT, oder der Teil ist aus |
| Dreieck | gelb | sieh nach: es sperrt nichts; eine Schiene mit `KEIN MESSWERT` kann an sein; ein Port, den eine Sitzung hält: seine Spannung nennt die Zeile der Versorgung |

Die erste Zeile der Karte sagt, was als Nächstes kommt:

| Zeile | Bedeutung |
| --- | --- |
| `BEREIT` | START, SERVO EIN oder VERBINDEN nimmt einen Druck an |
| `1 FEHLT: MESSGERÄT ANTIPPEN` | ein Grund dagegen, und die Zeile, deren Tippen ihn beheben kann; bei mehreren die erste solche Zeile und die Anzahl, `2 FEHLEN: PORT ANTIPPEN` |
| `1 FEHLT: SIGNAL` | kein Tippen auf der Karte behebt es; ein Tippen auf die Zeile nennt den Grund im Alarmband |
| `LÄUFT` | die Schritte des Starts, der Lauf oder ein Schritt der Sitzung laufen |
| `SERVO EIN`, rot hinter einem Blitz | die Pulse am Servo sind an |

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
| BEREIT, Versorgung | PROG 5V am rbmod-Carrier, PD MINI, wo einer antwortet, sonst VERSORGUNG. `EIN BEI VERBINDEN` hinter einem Pfeil, solange aus; `EIN` hinter einem Blitz, solange an, dann schaltet ein Druck sie aus wie NETZTEIL AUS (PROG 5V nicht, solange ein Port sie hält). KST ohne Versorgung, die der Prüfstand schaltet: `AUS, EIN VON HAND` hinter einem Dreieck. Hitec D-Serie ohne: `UNVERÄNDERT`. KLASSISCH ohne: rot `BRAUCHT PD MINI`. Rot auch bei Grenzen von SUPPLY gegen die Sitzung, `ÜBER SUPPLY-GRENZE`, und unter 4.8V |
| BEREIT, SERVO | grau `NICHT VERBUNDEN` vor VERBINDEN, rot mit einem Grund gegen VERBINDEN, der weder am Port noch an der Versorgung liegt (`STOP GESETZT`, `SERVO/MOTOR IST EIN`, `KEINE VERBINDUNG`), `LÄUFT` hinter einem Pfeil, solange ein Schritt läuft, `NICHT AUSGELESEN` hinter einem Dreieck bei gehaltenem Port ohne gelesenes Servo, nach dem Lesen das Modell (Hitec) oder der Typ (KST, `V6?` für die Vermutung aus 20k_sel) |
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
sind fest: J1-1 GPIO 15, J1-2 GPIO 14, J1-3 GPIO 13, J1-4
GPIO 0 bei V2; bei V1 GPIO 14, 13, 0 und 15
([Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)). Die Liste zeichnet J1 und J2 rechts ihrer
Einträge ([Die Ports neben einem Pin](Screens-setup-de.md#die-ports-neben-einem-pin)).
Die Wahl setzt SERVO-TESTER und fordert für diesen Port SERVO PWM, für
die anderen drei KEINE an. Der Tester wartet auf die Auslesebestätigung.

Solange ein Port gehalten wird, öffnet das Home-Feld PROGRAMMIERMODUS VERLASSEN.
Während des Wechsels in den Programmiermodus oder zurück hat es keine Wirkung.
Das Verlassen von SERVO erhält den gehaltenen Port, und der Zustandschip des
Bands nennt ihn auf jeder Seite: `PROG 2` in Bernsteinfarbe, auf dem
rbmod-Carrier `PROG J1-3`. Eine gehaltene Sitzung, die nicht sichtbar ist,
öffnet auf ihrem eigenen Bildschirm wieder: von einem anderen
SERVO-Funktionsbildschirm wechselt das Panel dorthin. KST und HITEC haben kein
SERVO EIN. Auf den anderen SERVO-Bildschirmen und auf MOTOR & ESC ist das
Einschalten gesperrt. Ein Druck zeigt
`Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`
STOP bleibt überall aktiv, ZENTRIEREN und FREIGEBEN auf LIVE. SOLL-PULSBREITE
zeigt `---`, weil der Tester keine Pulse an den gehaltenen Port sendet.

Der Reiter SERVO von KST beginnt mit einem Kopf: Port und GPIO,
`GPIO 13 PROG-PORT 1` (ohne Port `KEIN PROG-PORT GESETZT` in der
Warnfarbe), über der Versorgung, die VERBINDEN stellt: `PD MINI  5.0V
1000mA` mit antwortendem PD mini, `5V FEST` am Carrier oder
`VERSORGUNG UNVERÄNDERT`. Während der
Portbelegung sind die Sollwerte und NETZTEIL EIN auf SUPPLY und den anderen
SERVO-Bildschirmen gesperrt; NETZTEIL AUS und ein Druck auf die Zeile PD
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

Bei gehaltenem Port gelten dieselben Regeln für das Einschalten und
Netzteilbedienung wie bei KST, einschließlich der getrennten 5V am Carrier. Ein
gesperrtes Netzteilelement meldet beim Antippen
`Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.`
DATEIEN nimmt bei gehaltenem Port einen Druck an und öffnet `BENCH/HITEC/CONF`,
mit 5 Dateien pro Seite, zu zweit in einer Zeile, unter dem Speichereintrag. Ein
neuer Name öffnet die Tastatur; Dateien für andere Modelle oder außerhalb
weicher Regeln öffnen DIESE DATEI PRÜFEN.

ZURÜCKSPIELEN schreibt das Sitzungsbackup zurück; wo der Prüfstand nicht
prüfen kann, ob das Servo das des Backups ist, bestätigt sein 2s Halten das
Exemplar. WEITERES enthält für
klassische Servos WERKSEINSTELLUNG. Ein Port einer anderen HITEC-Sitzung
öffnet mit PORT FREIGEBEN; 2s Halten gibt ihn bei unveränderter Versorgung
an PWM zurück. [Servoprogrammierung für Hitec-Servos](HitecProgrammer-de.md)
beschreibt Zeilen, Ablauf und Meldungen.

SERVO BEWEGEN, die fünfte Zeile von WEG bei einem Servo der D-Serie, fährt das
Servohorn auf die bearbeitete Position, während SERVO AUS bleibt ([SERVO BEWEGEN
in der Hitec-Programmierung](HitecMove-de.md)). Ein Tippen auf AUS öffnet seine
Seite; 2s HALTEN: BEWEGEN schaltet es ein. Solange es an ist, zeigen NEUTRAL,
ENDE LINKS und ENDE RECHTS Tasten `-` und `+` mit 56 x 48px um einen 140px
breiten Wert; eine Taste ändert beim Drücken um 8 Zählwerte und wiederholt nach
0.45s mit 8Hz, ab 2.25s mit 30Hz. Der Name der verfolgten Zeile steht in der
Akzentfarbe. Die Hinweise zeigen Port und GPIO, `POSITION 3344 (-65.1°)` mit dem
AS5600-Winkel und dem Versorgungsstrom, die Reichweite und den Hinweis zur
Endlage. Ein Druck auf EIN, ein Wechsel der Registerkarte und das Home-Feld
schalten es aus; die Taste zeigt WARTEN, bis das Servo neu gestartet ist.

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
| der Hub | das Servoprofil: AUSGANG mit TYP, PULSRATE, PULS MIN, PULS MITTE, PULS MAX, TRIMMUNG, WEG, UMKEHREN und HV-SERVO; PRÜFLING mit NAME, Notiz zum Lauf und BERICHT; SERVO-ETIKETT, das die Liste mit ID-PRÄFIX, SERVO-ID, NEUE ID, Name des Prüflings und DRUCKEN öffnet ([Servo](Servo-de.md#zeilen-servo-etikett)) |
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
OPTIONEN-Liste: ein Tippen auf die Typzeile von LIVE, SWEEP und RUDER öffnet es
mit TYP im Blick, ein Tippen auf die Zeile BEREICH der Karten BEREIT von LIMIT
RUN und RUDER AUTO und auf die Zeile AUSGANG von TEST mit PULS MIN im Blick.
Seine Leiste nennt SERVO. Es folgt der Liste einer Funktion: es öffnet nur bei
SERVO AUS und schließt, sobald SERVO eingeschaltet wird. Das Home-Feld schließt
es, und der Funktionsbildschirm erscheint wieder.

Die Liste einer Funktion öffnet nur bei SERVO AUS, ohne Sweep und ohne Lauf;
wird SERVO darunter eingeschaltet, schließt sie, ebenso die Seite von KST. Die
eigene OPTIONEN-Taste der Laufkarte folgt derselben Regel und ist grau, solange
sie ablehnt. Die Liste des Hubs öffnet jederzeit: der Hub steuert nichts. Keine
Liste öffnet, solange eine Sitzung eines Programmers ihren Port hält
(`SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST`) oder ein Finger noch
auf einem anderen Bedienelement des Bildschirms liegt: einem Halten, einer
Taste, der Skala, TEMPO oder der Sitzung
(`Ein Finger hält noch ein anderes Element. Lass es erst los.`). Die Liste von
PORT folgt der zweiten Regel ebenso, beim Öffnen und bei der Wahl. Das Profil
gilt für die Sitzung: bei jedem Neustart STANDARD PWM mit 50Hz. Ein Tippen auf
TYP oder PULSRATE öffnet die Auswahl über dem linken Teil der Liste; ein Typ
oder eine Rate, die ein nicht dafür gebautes Servo zerstören kann, gilt erst,
nachdem ihre Warnung 2s gehalten wurde. Ein Tippen auf einen Puls, TRIMMUNG oder
WEG öffnet dort das Tastenfeld.

Die Kopfzeile von AUSGANG sagt, ob die Pulsrate die Pins erreicht hat, in
Warnfarbe, wenn nicht. Ein Tippen auf WINKELQUELLE schließt die
Liste und öffnet die Liste WINKELQUELLE ([Servo](Servo-de.md#winkelquelle)).

Die Seite KST EXPERT MODE hat ein eigenes Layout: ihr Name über einem
48px hohen, 193px breiten Wertefeld ab y 64, darunter ein Hinweis, und der
Speicherstatus unter dem Namen der Seite. SCHLIESSEN oben rechts oder das Home-Feld führt zur
Karte zurück.

Die Liste des automatischen Tests hat 23 Zeilen unter sechs Überschriften. Die
Zeile jeder Überschrift sagt, was ihre Zeilen gerade bewirken: SPANNUNGSSTUFEN
die Stufen eines Laufs oder `KEINE STUFE GEWÄHLT` in Warnfarbe; BROWN-OUT den
Lauf am geltenden Netzteil,
`Ab 5.00V abwärts in 0.20V-Schritten bis 3.30V, 10 Spannungen`; GRENZWERTE eine
Blockierschwelle, die kein Messwert erreicht, in Warnfarbe; BEREICH die Enden
des Laufs, `1100-1900us`, in Warnfarbe, solange sie nicht beiderseits von PULS
MITTE liegen. AUSGANG unter BEREICH zeigt das Profil wie die Typzeile,
`STANDARD PWM  50Hz  1000-2000`; ein Tippen öffnet das Profil. Stufe 7.4V und
Stufe 8.4V nehmen bei HV-SERVO AUS keinen Druck an, Testzeit keinen bei Länge
nach BEWEGUNGEN, Bewegungen keinen bei ZEIT; jede nennt den Grund an Stelle
ihrer Hilfezeile, `Nur mit HV-SERVO EIN`. TEST ZURÜCKSETZEN setzt jede Zeile auf
ihre Vorgabe und HV-SERVO auf AUS. Die Liste öffnet nur bei SERVO AUS und
schließt, sobald SERVO eingeschaltet wird oder ein Lauf startet.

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
ausgeschaltet ([der Ausgangsencoder](Screens-setup-de.md#sensors-der-ausgangsencoder)). Der
Sensor ergänzt den Servohornwinkel unter GEMESSEN sowie in CSV und Bericht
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
TEST zurück. Das Verlassen von SERVO schaltet es aus, beendet Sweep
oder Test und schaltet eine von SERVO eingeschaltete Versorgung aus;
daher teilt die Taste die Sperre der Taste PORT: SERVO EIN, ein Sweep, ein
Lauf oder eine Programmierung, die den Port hält.

![Die Liste von PORT](img/de/servo-port.png)
![Die Liste von PORT auf dem Carrier, J1 und J2 daneben](img/de/servo-port-rbmod.png)

Die Taste PORT, x 636 bis 1016 und y 8 bis 56 über dem Ausgangsfeld, nennt die
angesteuerten Pins und ihr Protokoll. Ein Tippen öffnet die Liste der
SERVO-PWM-Pins (`OUTPUTS`, bis sie gelesen sind) und PROG-PORT 1 bis PROG-PORT 4
über dem linken Feld; eine Wahl setzt SERVO-TESTER, die im NVS (nichtflüchtiger
Speicher) gespeicherte Einstellung ZIEL, wie es die Zeilen SERVO-TESTER von
OUTPUTS tun, und fordert das Speichern an. Ein Programmierport mit Pin steht mit
ihm in der Liste, `GPIO 13 PROG-PORT 1`. Auf dem rbmod-Carrier heißen die
Einträge `J2 SERVOAUSGÄNGE` und `J1-1 PROG-PORT` bis `J1-4 PROG-PORT`
([Portnamen](#portnamen)), und ein vom Carrier abgelehnter Port zeigt seine
Ablehnung und nimmt keine Wahl an. Die Einträge nehmen dort die linke Spalte, J1
und J2 stehen in der rechten ([Die Ports neben einem
Pin](Screens-setup-de.md#die-ports-neben-einem-pin)). Ohne Carrier, mit
gelesener Bindung und keinem als SERVO PWM gebundenen Ausgang, lautet der erste
Eintrag `OUTPUTS: KEIN PIN, OUTPUTS ÖFFNEN`: eine Wahl setzt OUTPUTS als Ziel
und öffnet OUTPUTS auf dem Protokoll SERVO PWM, wo dessen Pins gebunden werden.
Das Verlassen schaltet SERVO aus wie jeder andere Weg hinaus. Das Home-Feld dort
führt zu dem SERVO-Bildschirm zurück, auf dem die Liste geöffnet wurde: LIVE,
SWEEP, TEST, LIMIT RUN, RUDER oder RUDER AUTO. Die Taste folgt dem wirklich
angesteuerten Ziel, auch bei ausstehendem Schreibvorgang oder einem
angeforderten Port ohne Pin.

Die Taste PORT ist bei SERVO EIN oder angefordertem Einschalten, während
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

Ein Modulziel bleibt das Ziel, was das Modul auch tut. Solange das Einschalten
darauf abgelehnt wird, zeigen die Taste PORT und die Fußleiste `MODUL S3` in der
Warnfarbe, und der Grund steht im Alarmband und auf der READY-Karte. Bei
verbundenem Modul mit Platine 4 treiben LIVE, SWEEP und RUDDER den Port, sobald
er Befehle nimmt
([Servo](Servo-de.md#live-sweep-und-rudder-an-einem-modulport)), ebenso LIMIT
RUN und RUDER AUTO; das Halten von TEST startet SERVO MODUL > TEST an dem Port
([Servo](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport)). KST und
HITEC führen ihre Sitzungen am Modulport aus und haben kein SERVO EIN. Ein
Modulziel fällt nie auf die lokalen Ausgänge zurück. Ein Panel ohne Modulports
liest ein gespeichertes MODUL S1 bis MODUL S9 als OUTPUTS.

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

`J1-1` ist Position 1 des Steckers, den die Platine mit J1 beschriftet. Von
vorn auf das geschlossene Gehäuse gesehen zählen die Positionen 1 bis 4 von links
nach rechts, und jede Liste bietet sie in dieser Reihenfolge an. Der GPIO hinter
einer Position folgt der Version, die auf LAYOUT gewählt ist ([Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)). Eine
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

Eine Zeile „misst“ von SENSORS nennt am Carrier dieselben Plätze, `J1-4` oder `J2-1`,
und ihre Tasten gehen sie der Reihe nach durch: J2-1 bis J2-4, dann J1-1 bis J1-4.
AUSGANG n steht dort für einen Ausgangskanal, den kein gebundener Pin von J2 trägt.

Die Einstellungen, die Modelldateien, der Flash des IOmcu und das Protokoll halten
stattdessen eine Nummer: Port n ist J1-(5 - n), Ausgang n
J2-(5 - n) ([Carrier: Die Stecker J1 und J2](Carrier-de.md#die-stecker-j1-und-j2)). Der
Bericht eines Endlagenlaufs und von RUDER AUTO schreibt den GPIO neben den Port,
`J1-4 PROG-PORT, GPIO 0`.

Ein Panel, dessen Einstellungen von einem Image stammen, das von rechts zählte, sagt
einmal im Band `J1 und J2 zählen jetzt von links 1 bis 4. Keine Einstellung geändert.`
Es verlangt keine Antwort, und ein neues Panel zeigt es nicht.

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

Bei einem Programmierport nennt die Taste PORT als einfachen Text dessen Nummer
und den vom IOmcu gemeldeten GPIO, etwa `GPIO 13 PROG-PORT 1`. Testerbefehle
verändern dann die Standard-Servo-PWM-Ausgänge nicht. Diese halten bei SERVO EIN
ihre Ruhepulse in der Mitte zwischen den Endpunkten.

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
Pin lässt. Bei SERVO AUS stellt das Panel den gewählten Port innerhalb einer
Page-Abfrage, 500ms, wieder her, ohne auf das Einschalten zu warten.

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
Ein Profilwechsel bei SERVO EIN in Ruhelage sendet die Ruhelage mit der Rate
neu; ein Wechsel während ausstehendem Einschalten gilt für dieses Einschalten.

Eine höhere Rate wird erst gesendet, nachdem alle Pulsbreiten angekommen
sind. Jede andere Rate geht ihnen voraus; breitere Pulse warten auf ihre
Übernahme. So wird keine hohe Rate mit den breiteren Pulsen eines
langsameren Profils kombiniert. AUSGANG meldet das Ergebnis:

| Hinweis | Bedeutung |
| --- | --- |
| Aktiv | die Rate läuft auf dem Ziel, das der IOmcu hält, benannt nach seiner PROG-Page: `Aktiv: OUTPUTS laufen mit 330Hz.` (`J2 SERVOAUSGÄNGE` auf dem Carrier) oder `Aktiv: GPIO 13 PROG-PORT 1 läuft mit 330Hz.`, der Port mit der Nummer, die ZIEL nennt: PORT 1, PORT 2, PORT 3 oder PORT 4. Der Hinweis steht in der Warnfarbe, solange dieses Ziel vom gewählten ZIEL abweicht (zweite Zeile `Der gewählte PORT ist nicht aktiv.`; PROG-PORT ohne an den Port zugeordneten Pin lässt OUTPUTS das Ziel), solange das Port-Ziel keinen Pin hat, solange PORT-PWM AUS ist (`Keine Pulse: Schalte PORT-PWM EIN.`; auf dem rbmod-Carrier mit PORT-PWM EIN und PROG 5V aus `PROG 5V AUS: SERVO EIN SCHALTET SIE MIT EIN`, als Überschrift von AUSGANG) und solange das Ziel unbekannt ist. Mit einem IOmcu vor Protokoll 4.19 lautet der Hinweis "jedes PWM-Ruder läuft mit": ein solcher IOmcu fährt jede PWM-Ruder mit der Rate, gleich was ZIEL nennt. Ohne Verbindung lauten beide `Pulsrate unbekannt, kein IOmcu: Prüfe das CAN-Kabel.` in der Warnfarbe: ein IOmcu, der bei unterbrochener Verbindung neu startet, fährt jeden Pin wieder mit seiner eigenen Rate. Mit einem gewählten Port eines Servo Moduls steht dort `Aktiv: MODUL S1 läuft mit 50Hz.` und `Das Modul gibt die Rate vor, nicht PULSRATE.` oder `MODUL S1: seine Rate ist nicht bekannt.`, solange die Pages des Moduls keinen Ausgang am Pin des Ports enthalten |
| Die Pulsrate wird mit der nächsten Position | noch nicht geschrieben |
| ABGELEHNT | ein Puls des Ziels (eines Ruders, oder des Programmierports, solange sein Puls eingeschaltet ist) ist länger als der Frame bei dieser Rate, oder ein Pin des Ziels teilt sich einen PWM-Slice mit einem Ausgang auf einer anderen Rate; die Pins behalten ihre Rate |
| Dieser IOmcu nimmt keine Pulsrate | Protokoll 4.0: jeder PWM-Ausgang läuft mit den 50Hz seiner Zuordnung |

Ein IOmcu-Neustart oder eine auf OUTPUTS geschriebene Zuordnung setzt
jeden Slot auf seine eigene Rate zurück, bei Servos 50Hz. Die Seite
sendet ihre Rate mit der nächsten Position anhand der aktiven Zuordnung
erneut. Ein Zuordnungsschreibvorgang wartet, wenn das Zurücksetzen
unbeantwortet (`KEINE VERBINDUNG` auf OUTPUTS) oder abgelehnt (`ABGELEHNT`) ist.

Das Einschalten bleibt auf jeder Seite gesperrt, solange die Rate von ZIEL unbekannt
ist: `Pulsrate des Servos unbekannt. Halte SERVO EIN erneut.` Ein bei fehlender
Verbindung angefordertes Einschalten erreicht den IOmcu erst nach erfolgreichem
Zurücksetzen.

AUSGANG-Einstellungen, HV-SERVO, MODUS und SERVOPULSE des Endlagenlaufs gelten für
die Sitzung. SWEEP, automatischer Test, PRÜFLING und ZIEL werden im NVS
gespeichert. Eine Änderung in einer OPTIONEN-Liste gilt bis SPEICHERN in
der Leiste als nicht gespeichert. Eine Wahl unter PORT fordert das
Schreiben sofort an; es erfolgt im
ersten Frame bei ruhendem Prüfstand ([Werte behalten](Screens-setup-de.md#werte-behalten)).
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

![SUPPLY mit 5 Nummern: Spannung, Strombegrenzung, Ausgang, Messwerte, OPTIONEN](img/de/menu-supply.png)

SUPPLY ist das einstellbare Netzteil der RCbench. Du stellst Spannung und
höchsten Strom ein und siehst, was wirklich anliegt und fließt.

**Zum ersten Mal hier?** [Spannung einstellen und ein Gerät versorgen](FirstSupply-de.md)
zeigt jeden Schritt mit Bildern.

**Das brauchst du:** ein Gerät, dessen Versorgungsspannung du kennst. Es kommt an
die XT60-Buchse. Dort gibt es 1V bis etwa 14V und höchstens 3A. Die Buchse ist nur
ein Ausgang: Stecke dort nie einen Akku an.

**Einmal vorbereiten:** Öffne SUPPLY, dann OPTIONEN. Stelle unter PD MINI die Zeile
PD mini auf EIN und tippe auf SPEICHERN. Tippe links oben auf SUPPLY.

**So schaltest du ein Gerät ein:**

1. Ziehe Servos und Regler vom Servo-Port (J2) ab. Er bekommt dieselbe Spannung.
2. Tippe bei SPANNUNG auf die Zahl, gib die Spannung ein und tippe auf OK.
3. Stelle bei STROMBEGRENZUNG ein, wie viel Strom höchstens fließen darf.
4. Stecke das Gerät an. Noch liegt keine Spannung an.
5. Halte NETZTEIL EIN 2 Sekunden.
6. Zum Ausschalten tippst du auf NETZTEIL AUS.

**Was du hier tun kannst:**

- **GRAFIK:** Spannung, Strom und Leistung der letzten 30 Sekunden.
- **TABELLE:** eingestellte und gemessene Werte nebeneinander.
- **MODUS:** zeigt CV, wenn deine Spannung anliegt. Bei CC will das Gerät mehr Strom,
  als du erlaubst, und die Spannung sinkt.
- **SPITZENWERTE ZURÜCKSETZEN:** die gemerkten Höchstwerte löschen.
- **OPTIONEN:** Grenzen festlegen, die niemand aus Versehen überschreitet.

Verlässt du die Seite, geht der Ausgang aus. Für ein Servo nimmst du
[SERVO](FirstServo-de.md#beispiel-ein-servo-bewegen): Dort schaltet SERVO
EIN die Spannung mit ein. Über 6,0V fragt SERVO vorher nach.

**Extra:** PROG 5V EIN schaltet die festen 5V am Programmierport (J1) von Hand ein.
Beim Einstellen eines Servos macht die RCbench das selbst.

### SUPPLY genauer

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

Die Fußleiste zeigt `[SUPPLY] [NETZTEIL EIN / AUS] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)).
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

Die 380px breite rechte Leiste zeigt vier 64px hohe Messwertfelder SPANN.,
STROM, LEIST. und MODUS, darunter STEUERUNG mit mAh und Wh des Laufs in der
Titelzeile und SPITZENWERTE ZURÜCKSETZEN (264 x 48px), rechts davon GRAFIK (84 x
48px), sobald seit dem Einschalten ein SUPPL-Log geschlossen wurde ([GRAFIK auf
den Ergebniskarten](#grafik-auf-den-ergebniskarten)). NETZTEIL EIN / AUS ist das
mittlere Feld der Fußleiste, y 444 bis 492 des Inhalts, x 348 bis 676, wo MOTOR
& ESC die Taste MOTOR EIN hat. Beide Spalten enden bei y 436 des Inhalts.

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

**NETZTEIL EIN benötigt 2s Halten**, mit derselben Geste und demselben
Farbwechsel wie MOTOR EIN. Die Taste ist grau und nimmt kein Halten an, solange
die Kopfzeile `ANTWORTET NICHT` zeigt: Ein Tippen sagt
`PD mini antwortet nicht. Prüfe seine Pins in den OPTIONEN und die Kabel.`
NETZTEIL AUS wirkt beim Aufsetzen: Ein Finger, der von der Taste rutscht, oder
ein verlorenes Touch-Signal hat ausgeschaltet. STOP schaltet den Ausgang auf
jeder Seite aus. Dasselbe gilt für andere Stopps: einen nicht antwortenden
Touch-Controller, verlorene Touch-Ereignisse beim Einschalten, bevor ein ganzer
Frame EIN gesehen hat, einen IOmcu, der SERVO oder MOTOR nicht EIN hält, ein
nicht antwortendes Netzteil oder eine Abschaltung. Der Ausgang bleibt bis zum
erneuten Einschalten aus.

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

NETZTEIL EIN und AUS, SPITZENWERTE ZURÜCKSETZEN und die Messwerte bleiben unter
Tastenfeld und Rückfrage aktiv. Die Optionsliste öffnet nur bei ausgeschaltetem
Ausgang, NETZTEIL AUS liegt also nie darunter. Jeweils nur ein Finger bedient
die Seite: Hält einer ein Bedienelement, hat ein zweiter Finger auf der Seite
keine Wirkung, außer auf NETZTEIL AUS und PROG 5V AUS: Ein Stopp schaltet beim
Aufsetzen jedes Fingers aus.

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

Mit SETUP > PANEL > 4S-LiPo-Wächter auf EIN zeigt die Kopfzeile den Akku an
der Stelle der Pins, `PD MINI   AKKU 15.2V 3.80V/ZELLE`: in Rot bei 12,0V oder
weniger, und ohne Messwert `AKKU NICHT ÜBERWACHT` in Bernstein. Der niedrige
Eingang zählt dann ab 6,0V statt 13,5V
([Carrier, Ein 4S-LiPo als Eingang](Carrier-de.md#ein-4s-lipo-als-eingang)).

![SUPPLY mit dem Akku bei 11,9V](img/de/supply-rbmod-pack-low.png)

### Netzteil, Optionen

OPTIONEN in der Fußleiste öffnet eine Optionsliste
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)):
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
einer anderen Seite. Sie verdeckt den ganzen Inhalt; NETZTEIL EIN liegt
darunter, also schaltet nichts den Ausgang ein, solange sie offen ist.

Tippe auf den Wert einer Zahl für das Tastenfeld. Die Tastenfelder der Grenzen
nehmen den Bereich des Netzteils an, die der Startwerte den Bereich der
Sollwerte; ein Wert außerhalb wird abgelehnt. Eine Änderung gilt sofort,
SPEICHERN fordert das Schreiben an. Es wartet auf einen Frame bei SERVO und
MOTOR AUS ohne ausstehendes Einschalten, Netzteilausgang aus ohne ausstehendes
EIN und ohne geladene oder gerade abgerufene Platinenzeichnung. Ungespeicherte
SETUP-Änderungen werden mitgeschrieben. Flash-Schreiben hält beide Kerne
einschließlich NETZTEIL AUS und Abschaltprüfung an und wartet deshalb auf diese
Bedingungen.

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
der das Netzteil hält, und bei SERVO oder MOTOR EIN nimmt es keinen Druck an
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
eine Zeile alle 50ms, solange Auto-Aufzeichnungen unter [Setup](Screens-setup-de.md#setup) > SD CARD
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

Prüfstandsläufe haben Vorrang bei der Aufzeichnung: SERVO EIN oder MOTOR EIN
während eines Netzteillaufs schließt dessen Datei. Ist der Ausgang beim nächsten
Ausschalten noch an, beginnt eine neue Netzteildatei. Ihre Ladung und Energie
zählen wie die Anzeige ab den Summen seit EIN weiter; die erste Zeile muss daher
nicht bei 0 beginnen. Netzteilberechnung und Aufzeichnung behalten ihren eigenen
50ms-Takt, während die Control-Task auf die Verbindung wartet. Ein nicht
antwortender IOmcu reduziert daher weder Grafikpunkte noch Aufzeichnungszeilen.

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
| Ausgang an oder eine Einschaltanforderung unterwegs, von jeder Seite, am PD mini oder am Modell | ändert nichts; die Liste schließt im nächsten Frame | `Netzteil EIN: schalte es zuerst aus` |
| ein Programmierport hält das Netzteil | ändert nichts | `Ein Programmierport belegt das Netzteil` |
| SERVO oder MOTOR EIN | ändert nichts; auch `settings_set()` und eine Rücksetzung lassen die Zeilen unverändert | `Nur bei SERVO und MOTOR AUS` |

Ein offenes Pin-Tastenfeld schließt bei Eintritt eines dieser Zustände,
ohne die Eingabe zu übernehmen. Auch eine laufende Berührung wird
abgebrochen; Loslassen ändert nichts. Bei SERVO, MOTOR und Ausgang aus erreichen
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

![RECEIVER mit 5 Nummern: Signalart, Platz, PROG 5V EIN, LIVE, Kanäle](img/de/menu-receiver.png)

RECEIVER zeigt, was dein Empfänger ausgibt. Bewegst du am Sender einen Knüppel,
bewegt sich hier die Linie des Kanals mit. Was du brauchst und wie du ihn
ansteckst, Schritt für Schritt: [Empfänger anschließen und prüfen](FirstReceiver-de.md).
Jede Einzelheit zu den Signalen: [Empfängerbusse](Receivers-de.md).

- **KANÄLE:** alle Kanäle auf einen Blick.
- **ROHDATEN:** was genau auf dem Kabel ankommt, für die Fehlersuche.
- **ZUORDNEN:** festlegen, welcher Kanal welches Servo am Servo-Port (J2) bewegt.
- **DURCHLEITUNG EIN:** Der Empfänger bewegt die zugeordneten Servos, wie im Modell.

### RECEIVER genauer

![Receiver](img/de/analyser.png)

### Durchleitung auf die PWM-Ausgänge

![ROHDATEN mit der Durchleitung LIVE](img/de/analyser-pass-rbmod.png)

![Die Durchleitung bei SERVO EIN abgelehnt](img/de/analyser-pass-armed-rbmod.png)

Der rechte Platz der Fußleiste ist der Schalter DURCHLEITUNG, 328 x 48px, in 12
x 24. Wie NETZTEIL EIN und AUS sagt er, was ein Druck tut: `DURCHLEITUNG EIN` in
Grün, grau, solange ein EIN abgelehnt würde, und `DURCHLEITUNG AUS` in Rot,
solange die Durchleitung ein ist. Er ist ein Tipp, kein Halten: er schaltet
keine Spannung und keine Versorgung (das tut das Feld der Servoversorgung), und
ein Ausgang pulst erst nach dem SERVO EIN, das dieser Bildschirm trägt (unten).
EIN wirkt beim Loslassen auf dem Schalter, bei SERVO und MOTOR AUS, mit einem
IOmcu ab Link 4.55 und dem Bus S.BUS, SUMD, CRSF oder PPM (PPM mit einem IOmcu
ab Link 4.58, CRSF mit einem ab 4.60; bei AUTO der gefundene Bus); sonst nennt
die Zeile unter dem Zustand den Grund (`SERVO/MOTOR EIN: ERST AUS`,
`ERST UNTER ZUORDNEN WÄHLEN`, `AUSGÄNGE UNGELESEN: PRÜFE CAN`,
`PINBELEGUNG DEFEKT: OUTPUTS`, `AB 4.55: AKTUALISIERE DEN IOMCU`,
`PPM AB 4.58: AKTUALISIERE IOMCU`, `CRSF AB 4.60: AKTUALISIERE IHN`,
`AUTO FAND NICHTS: WÄHLE BUS`, `KEIN IOMCU: PRÜFE DAS CAN-KABEL`;
`NICHT ÜBERNOMMEN: NEU TIPPEN` nach einem EIN, das beim Lösen des Failsafe noch
wartete), und der Tipp antwortet mit
`Durchleitung nur mit S.BUS, SUMD, CRSF, PPM: Wähle eines.`,
`Dieser IOmcu leitet PPM nicht: Aktualisiere ihn (4.58).`,
`Dieser IOmcu leitet CRSF nicht: Aktualisiere ihn (4.60).` oder
`AUTO fand keinen Bus: Empfänger einschalten oder Bus wählen.` AUS wirkt beim
Drücken und wird nie abgelehnt. Bei ausgeschalteter Durchleitung nennt der
mittlere Platz den Zustand (AUS, WARTEN, LIVE, HALTEN, FAILSAFE, SILENT) in 12 x
24 und darunter den Grund in 10 x 20.

![ROHDATEN mit SERVO EIN, eingeschaltet auf RECEIVER](img/de/analyser-pass-disarm-rbmod.png)

Solange die Durchleitung freigegeben ist, ziehen der Zustand und sein Grund
unter den Namen RECEIVER im linken Platz um (das Zustandswort und der Grund,
höchstens 31 Zeichen), und der mittlere Platz, 328 x 48px, trägt wie auf jeder
Seite 2s HALTEN: SERVO EIN: ein Halten von 2s in denselben Farben wie dort
(grün, das zu rot übergeht), `SCHALTET EIN` in Bernstein, solange der Prüfstand
nicht geantwortet hat (höchstens 3s; danach geht ein Ausschalten, und das Band
sagt `Keine Antwort in 3s, SERVO bleibt AUS. Halte SERVO EIN noch einmal.`; ein
später eintreffendes Einschalten wird mit einem weiteren zurückgenommen), und
`SERVO AUS` in Rot, sobald SERVO EIN ist; es wirkt beim Drücken und schaltet
PROG 5V und den Ausgang des PD mini mit aus. SERVO EIN setzt die
Oberflächen-Rolle über den Dienst des Panels zum Einschalten, mit dem
Pulsbereich des SERVO-Profils als den Grenzen, über die der Empfänger skaliert
wird, so dass das Band, STOP und jeder Stopp-Weg wie bei jedem Einschalten
wirken. Es nimmt einen Druck nur bei SERVO und MOTOR AUS und solange kein
SERVO-Lauf die Rolle hält
(`Ein SERVO-Lauf hält die Ausgänge. Beende ihn zuerst.`). Ein Halten endet, wenn
der Finger den Platz verlässt, SERVO oder MOTOR eingeschaltet ist oder die
Durchleitung ausgeht. Ein Halten gehört dem Kontakt, der es begonnen hat: seine
Bewegungen und sein Abheben erreichen es, was sonst offen oder gehalten ist, und
ein zweiter Finger anderswo lässt es weiterlaufen, wie beim Halten von SERVO EIN
auf SERVO. AUS und SERVO AUS wirken mit dem Druck, was auch darüber offen ist:
die Liste von RECEIVER und die Hilfeblase oder die Anleitung des RX>PWM-Chips,
die mit dem Druck schließen. Jedes Ende des Einschaltens beendet auch ein
Halten, das noch nichts angefordert hat, so dass auf ein AUS kein Einschalten
folgt. Die Steuerung wendet ein Einschalten der Durchleitung nur an, solange die
Durchleitung an ist, und lehnt es sonst mit
`Geht nicht an: Die Durchleitung ist aus. Schalte DURCHLEITUNG EIN.` ab. Jedes
Ende des Einschaltens (AUS, Verlassen, ein verlorener Touch, die 3s Wartezeit,
ein verlorener Link, die Durchleitung, die aus irgendeinem Grund ausgeht) nimmt
ein Einschalten zurück, das das Panel noch nicht abgeholt hat, und sendet ein
Ausschalten; der Teil verfolgt das Einschalten weiter, welcher Bildschirm auch
gezeigt wird, bis SERVO AUS gesehen wird, so dass ein spät eintreffendes
Einschalten zurückgenommen wird. Mit den Standard-Ausgängen als SERVO-Ziel
schreibt SERVO EIN die Bildrate und die Grenzen des Profils in der Reihenfolge,
die der IOmcu annimmt (zuerst die niedrigere Rate, wenn die Pulse länger werden,
zuerst die Grenzen, wenn die Rate steigt). SERVO EIN gilt für die
Standard-Ausgänge, welches Ziel SERVO auch hat: sein Pulsbereich und seine
Geschwindigkeit gehen an die Oberflächen der Bank, und ein Programmierport als
SERVO-Ziel bekommt nichts. Bevor SERVO eingeschaltet wird, bekommt jede
Oberfläche der Bank unter diesem Bereich den Befehl auf ihre Mitte, so dass eine
Oberfläche, die die Zuordnung auslässt, keinen Befehl aus der Zeit vor einem
Neustart des Panels wieder aufnimmt; ein Kanal, den der Empfänger speist, nimmt
davon nichts. Ein Schritt der Vorbereitung, der abgelehnt oder nicht beantwortet
wird (kein Link, die Bildrate, der Pulsbereich, das Zentrieren), oder ein Stopp
dazwischen schaltet nichts ein und lehnt das Einschalten unter seinem Stempel
ab, mit dem Grund im Band
(`Geht nicht an: Der IOmcu antwortet nicht. Prüfe Versorgung und CAN-Kabel.`,
`Geht nicht an: Ein Pin teilt den Takt, andere Pulsrate. Senke PULSRATE oder gleiche sie an.`,
`Geht nicht an: Der IOmcu nahm PULS MIN und MAX nicht an. Ändere sie in OPTIONEN.`,
`Geht nicht an: Der IOmcu zentrierte die Ausgänge nicht. Halte SERVO EIN erneut.`);
der Bildschirm liest die Ablehnung und beendet das Eigentum. Die Nebenwirkungen
des Einschaltens auf dem SERVO-Bildschirm (die Absicherung des Profils, die Ruhe
nach einer Profiländerung) wirken nicht auf ein Einschalten von RECEIVER. SERVO
EIN wartet, bis ein Lesen von RX_PASS zeigt, dass jeder MAP-Eintrag auf dem
IOmcu der ist, den das Panel will (EIN wartet vor dem Freigeben auf dasselbe);
weicht einer ab, etwa weil der IOmcu einen Map-Frame wegen eines ungültigen
Eintrags ganz abgelehnt hat, wird ein Druck auf SERVO EIN abgelehnt und der
erste abweichende Ausgang genannt
(`Geht nicht an: Der IOmcu hat einen anderen Kanal für GPIO 7. Schalte DURCHLEITUNG AUS und EIN.`);
die Steuerung prüft dasselbe dort, wo das Einschalten angewendet wird. Ein
Eintrag der Zuordnung gehört zum Pin seines Ausgangs. Eine Änderung in OUTPUTS
und eine vom IOmcu gemeldete Belegung (ein Ersatzboard, eine Wiederherstellung)
zählen die Bankkanäle neu: Jeder Ausgang, der ein Servo-PWM bleibt, behält
seinen Empfängerkanal und UMKEHREN, und das Panel speichert die Zuordnung. Ein
neu belegter Ausgang beginnt ohne Kanal. Der Eintrag eines Ausgangs, der kein
Servo-PWM mehr ist, verlässt die Zuordnung, und das Band sagt es
(`Ein Ausgang ist kein Servo-PWM mehr, sein Eintrag ist aus der Zuordnung entfernt. Prüfe ZUORDNEN.`);
er kommt zurück, wenn der IOmcu die Änderung ablehnt. Der IOmcu nimmt eine neue
Belegung nur bei SERVO und MOTOR AUS an, wenn kein Ausgang einen Puls trägt.
DURCHLEITUNG bleibt dabei EIN. Von der Änderung an, bis das Panel die Ausgänge
zurückgelesen und der IOmcu die neue Zuordnung hat, wird SERVO EIN abgelehnt;
solange die Ausgänge ungelesen sind, mit
`Ausgänge noch nicht ausgelesen: Prüfe die Verbindung zum IOmcu.`, und ZUORDNEN
nimmt aus demselben Grund keinen Kanal an. Ein noch unbeantwortetes Einschalten
von RECEIVER endet, sobald eine Belegung geschrieben wird. Die Steuerung hält
fest, wer das geltende Einschalten verlangt hat (MOTOR, SERVO, RECEIVER);
RECEIVER liest SERVO EIN, SERVO AUS und das Ende des eigenen Einschaltens nur an
einem Einschalten, das es besitzt, und ein SERVO AUS von RECEIVER beendet
keines, das ein anderer Bildschirm verlangt hat. Jedes eigene Ende von RECEIVER
(OFF, Verlassen, ein verlorener Touch, die 3s Wartezeit, ein Stopp) hebt eine
Zahl über jedes bis dahin gesendete Einschalten. Die Zahl wächst nur und ist
kein Eintrag einer Warteschlange. Ein Einschalten auf oder unter ihr wird
überall abgelehnt, wo es wartet, und ein geltendes auf oder unter ihr wird
ausgeschaltet und hält den Heartbeat sofort zurück, wie jedes Ausschalten,
sodass ein blockierender Austausch die Ausgänge nicht weiter treibt. Ein
Einschalten, das vor dem Eintreffen abgebrochen wird, lehnt seinen Stempel ab,
was das Eigentum beendet. Ein SERVO AUS von RECEIVER gibt die Standard-Ausgänge
allein durch das Ausschalten frei: es fordert keine Freigabe des SERVO-Ziels an,
so dass ein dort gewählter Programmierport kein Schreiben von Mitte, Bereich
oder Rate bekommt. Ein Befehl zum Einschalten behält seinen Stempel über die 3s
Wartezeit hinaus, bis der Prüfstand ihn annimmt oder ablehnt; eine späte
Ablehnung beendet daher das Eigentum. AUS und SERVO AUS wirken beim Drücken auch
bei geöffneter Liste oder gehaltenem anderem Bedienelement; EIN und SERVO EIN
nicht. Verlässt man RECEIVER, während ein von dort gesendetes Einschalten steht,
beantwortet oder nicht, geht ein Ausschalten; das Eigentum an einem Einschalten
endet nur mit der Ablehnung des Prüfstands, einem hier gedrückten SERVO AUS oder
wenn erst SERVO EIN und dann SERVO AUS gesehen wird. Ein Einschalten von einem
anderen Bildschirm bleibt. Die Durchleitung bleibt beim Verlassen freigegeben.
Bei SERVO EIN sind ENABLE und die Zuordnung gesperrt, nach dem eigenen Zustand
des Panels (ein bei SERVO EIN verlorener Link lässt sie wieder frei, sobald das
Panel ausgeschaltet hat); AUS wirkt und gibt die zugeordneten Ausgänge in Ruhe
an den Prüfstand zurück.

ROHDATEN listet jeden zugeordneten Ausgang rechts der Rohbytes, 8 Zeilen je
Spalte im Abstand von 24px: `J2-2 <- CH1 1512us`, bei einem umgekehrten mit
`REV` dahinter. Die Breite ist der Puls, den der IOmcu am Ausgang treibt. Eine
Zeile ohne Puls steht in der blassen Farbe und zeigt den Zustand (`AUS`,
`WARTEN`, `HALTEN`, `FAILSAFE`, `SILENT`), `AUS` auch bei LIVE mit SERVO AUS,
oder `--` ([Empfänger auf
PWM-Ausgängen](Receivers-de.md#empfänger-auf-pwm-ausgängen)). Die Liste nimmt
keinen Tipp; die Zuordnung wird auf dem Reiter ZUORDNEN bearbeitet.

![Der Reiter ZUORDNEN am Board RP2350-CAN](img/de/analyser-map.png)

ZUORDNEN zeigt jeden Servo-PWM-Ausgang der ersten 8 Bankkanäle als Feld von
348 x 48px, 2 je Zeile und in der Reihenfolge der Bankkanäle, auf dem rbmod-Carrier J2-1 bis J2-4:
`GPIO 0 <- CH1`, auf dem rbmod-Carrier `J2-1 <- CH1` ([Portnamen](#portnamen)), bei einem umgekehrten mit `REV` dahinter, `GPIO 13 <- KEINER`
bei einem Ausgang, den der Prüfstand treibt. Die Felder kommen aus der Belegung,
die das Panel vom IOmcu gelesen hat, gleich welche Ansicht OUTPUTS hat. Ein Tipp
auf ein Feld öffnet die Liste `GPIO 1 VOM EMPFÄNGER`, dieselbe, die das Raster
von [OUTPUTS](Screens-setup-de.md#outputs) an einer Zelle öffnet: K 1 bis K 16, UMKEHREN und
ENTFERNEN. Eine Zeile schreibt die Zuordnung und schließt die Liste; ein Druck
daneben schließt sie. Die Liste steht in der Karte über den Versorgungen und
verdeckt weder deren AUS noch das AUS der Durchleitung und SERVO AUS, die auch bei
offener Liste beim Drücken wirken. Die Felder, die sie erreicht, werden nicht
gezeichnet. Sie schließt, wenn RECEIVER verlassen wird
und wenn ihr Ausgang anders belegt wird.

| Zustand | ZUORDNEN zeigt |
| --- | --- |
| SERVO oder MOTOR EIN | `SERVO EIN: ZUM ÄNDERN ERST AUS` in Bernsteinfarbe unter den Feldern; die Liste öffnet mit gedimmten Zeilen |
| vom Druck auf SERVO EIN, bis dieses Einschalten abgelehnt oder verworfen oder SERVO wieder AUS ist, ohne Antwort höchstens 6,5s nach dem Halten | `SCHALTET EIN: ZUM ÄNDERN ERST AUS` in Bernsteinfarbe; eine offene Liste schließt, ein Tipp auf ein Feld ändert nichts und nennt denselben Grund |
| kein Ausgang als SERVO PWM belegt | `Kein Ausgang steht auf SERVO PWM: Tippe auf OUTPUTS ÖFFNEN.` und die Taste `OUTPUTS ÖFFNEN`, 240 x 48px: ein Tipp öffnet OUTPUTS auf SERVO PWM, und das Home-Feld dort führt zurück zu RECEIVER |
| gelesene Pages, die keine Belegung beschreiben | `PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU` und `OUTPUTS ÖFFNEN` |
| keine Belegung gelesen | `Ausgänge noch nicht ausgelesen: Prüfe die Verbindung zum IOmcu.` |

![Acht Ausgänge zugeordnet, SERVO EIN](img/de/analyser-map-full.png)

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

Das 260px breite Zustandsfeld rechts zeigt den Zustand in 20 x 36 und bis zu
drei Erklärungszeilen in 12 x 24. BUS, RATE, FRAMES, RESYNC, BAD TAIL (BAD CRC
bei einem Bus, dessen Frames mit einem CRC enden, BAD SLOT bei PPM) und LEITUNG
stehen in 26px hohen Zeilen. Die 36px hohen Leuchten für CH17 und CH18 stehen
nebeneinander, zeigen gesetzte Digitalkanäle, sind nicht antippbar und
erscheinen nur bei S.BUS. KANÄLE, ROHDATEN und ZUORDNEN sind 98 x 48px große
Registerkarten im Abstand von 4px. ROHDATEN zeigt die Bytes des letzten Frames,
acht pro Zeile, bis zu 72 Bytes (bei PPM den Sync-Slot, die Mark mit ihrer
Polarität und einen Eintrag `CHnn 1500us` je Slot, 8 je Spalte, 4 bis 16
Kanäle), sowie die Decoderzähler und die Leitungszähler (PARITY, FRAMING, LOST,
DROPPED, BYTES, BURSTS; [ROHDATEN](Receivers-de.md#rohdaten)) in 8 x 16 und die
Liste der Ausgänge, die der Empfänger steuert (unten). Die Felder enden bei
Körper-y 436 auf der Fußleiste; sie nennt den Bildschirm und enthält den Zustand
der Durchleitung oder SERVO EIN / SERVO AUS und den Schalter DURCHLEITUNG, kein
OPTIONEN ([Die Fußleiste und die
Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)).

Rechts der Reiter stehen zwei Auswahlfelder, 48px hoch: der Bus (eine Liste mit
AUTO, S.BUS, SUMD, CRSF, EX125, EX250 und PPM) und der Programmierport, benannt
wie auf der Seite SERVO, `J1-2 PROG-PORT` (`GPIO 14 PROG-PORT 2` auf einem
Modul, `PROG-PORT 2`, solange dessen Pin nicht bekannt ist). Das Port-Feld
öffnet eine Liste der vier Ports; eine Zeile wählt den Port, ein Tipp daneben
schließt die Liste. Unter den Spuren stehen auf jedem Reiter die Versorgungen,
48px hoch: am rbmod-Carrier das Feld PROG 5V für den Empfänger an J1 und rechts
davon das Feld der Servoversorgung für die Servos an J2, je 356px; auf einem
Board ohne PROG 5V das Feld der Servoversorgung allein, 724px breit. Jedes hat
zwei Zeilen in 8 x 16 und einen Knopf von 136 x 48px: EIN ist ein 2s-Halten, AUS
wirkt beim Drücken jedes Fingers, auch neben einer offenen Liste. Das AUS der
Servoversorgung steht ganz über der S.BUS-Liste; ihr EIN wird nicht gezeichnet,
solange diese Liste bis dorthin reicht. Das Feld der Servoversorgung zeigt bei
ausgeschaltetem Ausgang des PD mini `SOLL 6.00V GRENZE 2.00A` und `6.00V EIN`,
bei eingeschaltetem die gemessenen `6.01V  0.420A 2.52W` und `6.00V AUS`, und
ohne PD mini keinen Knopf. SERVO AUS schaltet beide Versorgungen aus, egal
welche Seite sie eingeschaltet hat; beim Verlassen von RECEIVER geht aus, was
RECEIVER eingeschaltet hat ([Die
Servoversorgung](Receivers-de.md#die-servoversorgung)). Die Seite fordert die
Leitung beim IOmcu an, wenn sie nach oben kommt, und gibt sie zurück, wenn sie
geht ([Empfängerbusse](Receivers-de.md)).

![Receiver am rbmod-Carrier](img/de/analyser-rbmod.png)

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
der Hinweis lautet `PPM braucht einen IOmcu ab Protokoll 4.57. Den IOmcu updaten.`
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

![LOGS mit 5 Nummern: Ordner, Aufzeichnung, ÖFFNEN, FILES, OPTIONEN](img/de/menu-logs.png)

LOGS zeigt, was die RCbench aufgezeichnet hat. Du siehst jeden Lauf als Grafik und
kannst bis zu 4 Läufe vergleichen, zum Beispiel ein Servo vor und nach dem Fetten.
Zum ersten Mal hier? [Gespeicherte Messungen ansehen](FirstLogs-de.md) zeigt jeden
Schritt mit Bildern.

**Das brauchst du:** eine SD-Speicherkarte (FAT32 oder exFAT) im Panel. Dann wird
jeder Lauf von selbst als CSV-Datei gespeichert.

**So siehst du dir einen Lauf an:**

1. Wähle oben den Ordner: BENCH für Läufe mit SERVO EIN, mit MOTOR EIN und mit
   dem Netzteil, USER für TEST, LIMIT RUN und RUDER AUTO.
2. Tippe auf eine Datei. MOTOR, SERVO oder SUPPL am Anfang des Namens sagt, was lief.
   Die höchste Nummer ist der neueste Lauf.
3. Tippe auf ÖFFNEN. Die Grafik erscheint.
4. Tippe in die Grafik: Oben stehen die Werte an dieser Stelle.
5. ZURÜCK führt wieder zur Liste.

**Was du hier tun kannst:**

- **MEHR > VERGLEICH:** bis zu 4 Läufe übereinanderlegen.
- **CURSOR und ANALYSE:** zwei Stellen markieren und sehen, was dazwischen geschah.
- **LÖSCHEN:** die gewählte Datei löschen. Das Panel fragt vorher.
- **WI-FI:** das WLAN einrichten, um die Dateien am Computer zu holen.
- **OPTIONEN:** einstellen, was aufgezeichnet wird und in welchen Ordner.
- **FILES:** Dateien kopieren und umbenennen ([FILES](#files)).

**Extra:** Am Computer zeigt der [Log-Viewer im
Browser](#log-viewer-im-browser) dieselben Dateien.

### LOGS genauer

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
([PANEL: Zeitzone und Uhr](Screens-setup-de.md#panel-zeitzone-und-uhr)). Die Größe belegt
100px am Zeilenende. Dateityp und Laufdauer erscheinen nicht.

Die Tastenzeile von y 388 bis 436 endet auf der Fußleiste des
Bildschirms. Links stehen AKTUALISIEREN (140 x 48px) und WI-FI
(100 x 48px), rechts LÖSCHEN und ÖFFNEN (140 x 48px). WI-FI öffnet
[WLAN](Screens-setup-de.md#wlan) aus jedem Listenzustand; dessen Home-Feld führt hierher
zurück. In der LÖSCHEN-Rückfrage und in Dateiansichten fehlt WI-FI.
Dateimeldungen nutzen zwischen WI-FI und LÖSCHEN bis zu zwei Zeilen mit
37 Zeichen.

Unter der Dateiliste steht die Fußleiste `[LOGS] [ ] [OPTIONEN]`
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)).
LOGS hat keine Halte-Taste in der Mitte. OPTIONEN öffnet die Liste
SD CARD von [Setup](Screens-setup-de.md#setup) mit den Aufzeichnungsschaltern und Ordnern;
deren Home-Feld führt hierher zurück. Importansicht, Grafik, Bericht und
LÖSCHEN-Rückfrage nutzen den ganzen Körper und zeigen keine Fußleiste.

Die Importansicht zeigt ERKANNT (400px) neben der Spaltenliste (600px,
7 Zeilen bei 48px Abstand), darunter vier Tasten von 246 x 52px.
Die Grafik ist 992 x 316px groß, mit vier Datenreihen-Chips von 240 x 44px
darüber. Darunter stehen die Zeitmarken mit der Cursorzeile rechtsbündig,
dann ZURÜCK (140 x 52px), `<`, `>`, `-`, `+`, ALLES und CURSOR (96 x 52px,
8px Abstand), ANALYSE (88 x 52px) und rechts MEHR (140 x 52px). MEHR öffnet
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
- Eine Reihe hat die Farbe ihrer Größe ([Tastenfarben](Screens-de.md#tastenfarben)), eine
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
  Cursor allein bleibt auf einer Zeile, die die Grafik zeichnet. Ein Tippen auf einen Chip hebt seine Reihe hervor,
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

![Ein MOTOR-Lauf mit den Cursorn A und B: die Werte an beiden und B-A](img/de/logs-plot-cursors.png)
![Dasselbe Paar mit ANALYSE](img/de/logs-plot-analysis.png)
![Zwei Cursor auf einem LIMIT RUN](img/de/logs-limit-cursors.png)
![Ihre Zahlen: keine Zeitachse](img/de/logs-limit-analysis.png)

Die Tasten der Grafik und ihre zwei Cursor (`shared/ui/logs/log_graph_events.c`,
`log_cursors.c`, `log_grab.c`, `log_cards.c`, `shared/logfile/log_span.c`,
`log_meas.c`) wirken in jeder
Grafik: einem Lauf über seiner Zeit, einer Datei nach Zeilennummer und
einer XY-Grafik.

| Taste | Wirkung | Gehalten |
| --- | --- | --- |
| `<`, `>` | der Cursor eine Zeile zurück oder weiter; in einer XY-Grafik zur nächsten gezeichneten Zeile | wiederholt |
| `-` | doppeltes Fenster um den Cursor, bis zum ganzen Lauf | wiederholt |
| `+` | halbes Fenster um den Cursor, bis 8 Zeilen | wiederholt |
| ALLES | der ganze Lauf | keine Wiederholung |
| CURSOR | B SETZEN: setzt Cursor B ein Viertel der Grafik rechts vom Cursor, der von da an A ist, oder links davon, wo rechts kein Platz ist; B WEG: entfernt B | keine Wiederholung |
| ANALYSE | ZEIGEN: die Chips wechseln von den Werten an A und B zu den Zahlen dazwischen; SCHLIESSEN: zurück | keine Wiederholung |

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
- CURSOR und ANALYSE nennen in ihrer zweiten Zeile, was ein Tippen
  bewirkt. Eine graue Taste nennt den Grund: `NUR GRAFIK` über der Tabelle,
  `NUR 1 DATEI` im Vergleich, `EINE ZEILE` bei einer Datei mit einer Zeile,
  `NUR MIT B` auf ANALYSE bei einem Cursor.
- Mit zwei Cursorn nimmt ein Druck innerhalb von 24px um die Linie eines
  Cursors, also 48px breit, diesen Cursor: von zweien in Reichweite den
  näheren, bei gleichem Abstand den zuletzt bewegten. Ihn bewegen von da an
  der Finger, `<`, `>`, der Drehknopf und der Dial. Er bleibt auf seiner
  Zeile, bis der Finger 6px gegangen ist, und folgt dann in dem Abstand, in
  dem er genommen wurde. Ein Druck an anderer Stelle der Grafik setzt den
  bewegten Cursor dorthin. Die zwei dürfen aneinander vorbei und behalten
  ihre Namen. Ein Druck außerhalb der Grafik nimmt keinen.
- Ein zweiter Finger beginnt einen Zoom, und der erste galt keinem Cursor:
  beide Cursor und der bewegte sind wie davor; ein Cursor, der schon mehr
  als 10px gezogen ist, bleibt, wo das Ziehen ihn ließ. Ein Zoom bewegt
  keinen von zwei Cursorn, also bleiben ihre Zahlen.
- Ein Cursor, der bis auf 12px an den Rand der Grafik gezogen wird,
  schiebt ein vergrößertes Fenster weiter, im Tastentakt um je ein
  Vierundsechzigstel der Zeilen des Fensters, bis zum Ende des Laufs.
- Ein Cursor außerhalb einer vergrößerten Grafik hat sein Schild an dem
  Rand, hinter dem er liegt, `<A` oder `B>`. Ein Druck auf die 48 x 48px am
  Fuß dieses Rands nimmt ihn und holt das Fenster zu ihm. Liegen beide
  hinter einem Rand, steht der ruhende über dem bewegten.
- Ist Ein Finger schiebt eingeschaltet, zieht ein Finger, der einen Cursor
  nimmt, diesen Cursor; von anderer Stelle verschiebt er das Fenster.
- Eine Drehung des Drehknopfs oder des Dial bewegt den zuletzt bewegten
  Cursor: eine Zeile je Raste des Dial, eine Zeile je 256 der 16384
  Schritte einer Umdrehung des Drehknopfs (64 Zeilen je Umdrehung), der
  Rest bleibt für die nächste Drehung. Der Cursor geht erst alle Zeilen
  der Drehung, dann folgt das Fenster einmal. Bei offener Liste von MEHR und
  außerhalb der Grafik bewegt eine Drehung nichts. LOGS treibt keinen
  Ausgang.
- Mit zwei Cursorn nennt die Zeile unter der Grafik beide, ihren Abstand,
  B weniger A, und dessen Kehrwert als Frequenz:
  `A 5.300s  |  B 9.300s  |  B-A 4.000s  |  0.25Hz` bei einem Lauf mit
  Zeitspalte, `A 1040us  |  B 1280us  |  B-A 240us` in einer XY-Grafik,
  `A Zeile 100  |  B Zeile 98  |  B-A -2 Zeilen` bei einer Datei ohne
  Zeitspalte. Zwei Cursor bei einer Zeit haben keine Frequenz. Die
  x-Beschriftungen, die die Zeile berühren würden, entfallen.
- Der bewegte Cursor ist eine durchgezogene Linie mit dem gefüllten Schild
  `<A>`, der andere eine gestrichelte Linie mit einem umrandeten `A`. Beide
  Linien haben die Textfarbe, die keine Ereignislinie hat, und liegen über
  den Ereignislinien: ein Cursor auf einer Zeile `END` bleibt sichtbar.
- Mit zwei Cursorn sind die Chips Karten von 240 x 92px, und die Grafik ist
  268px statt 316px hoch. Eine Karte zeigt den Wert ihrer Reihe an A, an B
  und `B-A` in 10 x 20, in den Nachkommastellen ihres Werts. `B-A` ist aus
  der Differenz gerundet, nicht aus den zwei gezeigten Werten. Ein Tippen
  irgendwo auf die Karte hebt ihre Reihe hervor und blendet sie aus.
- Eine Zelle ohne Zahl, leer oder unlesbar, zeigt am Cursor `---` und hat
  kein `B-A`; die Linie hält den Wert davor. Ein Lauf öffnet mit dem Cursor
  auf der letzten Zeile, die eine Zahl enthält, nicht auf seiner Zeile
  `END`.
- Eine neue Datei oder der andere Reiter von RUDER AUTO beginnt mit einem
  Cursor und den Werten.

ANALYSE zeigt auf den Karten die Zahlen von A bis B, beide Zeilen
eingeschlossen, in 8 x 16 (`shared/logfile/log_meas.c`):

| Zahl | Von | Definition |
| --- | --- | --- |
| MIN, MAX | jeder Reihe | die kleinste und die größte Zahl |
| MITTEL | jeder Reihe | die Summe der Zahlen durch ihre Anzahl: eine Zeile wiegt 1, gleich wie lang ihr Zeitschritt ist |
| S-S | jeder Reihe | Spitze-Spitze, MAX weniger MIN |
| ANSTIEG | jeder Reihe, über der Zeit | `B-A` durch die Zeit von A bis B, in der Einheit der Reihe je Sekunde |
| Ladung, mAh | einem Strom | die Trapeze des Stroms über der Zeit |
| Energie, Wh | einem Strom mit seiner Spannung | die Trapeze von Spannung mal Strom |
| MITTEL, W | einem Strom mit seiner Spannung | die Energie durch die Zeit, die ihre Trapeze abdecken |

- Ein Strom zählt mit seinem Vorzeichen: ein Lauf, der bremst, nimmt von
  seiner Ladung und seiner Energie.
- Eine Lücke fügt Ladung und Energie nichts hinzu, und die Karte sagt dann
  `LÜCKEN` in der Warnfarbe. Eine Lücke ist eine Zeit, zu der keine Zeile
  eine Zahl enthält, und ein Zeitschritt über der Schwelle oben. Zeilen
  einer Zeit sind ein Zeitpunkt: eine Abfrage, die zwei INA3221-Fenster
  las, schreibt zwei Zeilen einer Zeit, die Zellen des Messgeräts nur in
  der zweiten, und das ist keine Lücke.
- Ein Strom ist eine Spalte in A, mA oder uA, die nicht `limit`, `free`,
  `threshold` oder ein `max` heißt.
- Die Energie nimmt die Spannung der eigenen Quelle des Stroms, nach den
  Namen, die die Firmware schreibt: `current` mit `voltage`, `ina current`
  mit `ina voltage`, `ch1 current` mit `ch1 voltage`, ebenso `out 3`,
  `port 1`, `supply`, `rail a`, `prog 5v`, `node s3` und `s3`. Beide müssen
  unter den bis zu 4 gezeichneten Spalten sein. `esc current` und jeder
  andere Name zeigt `Wh: SPANNUNG FEHLT`. Die Spannung eines
  INA3221-Kanals ist die niedrigste seines Fensters, seine Energie also
  eine untere Grenze.
- Eine XY-Grafik und eine Datei ohne Zeitspalte zeigen `KEINE ZEITACHSE`
  statt Anstieg, Ladung und Energie. In einer XY-Grafik liegen die Zeilen
  dazwischen, die zwischen den zwei Linien stehen: jede gezeichnete Zeile,
  deren x von dem von A bis zu dem von B liegt, in jeder Suche und
  Richtung.
- Die Zahlen kommen aus den geladenen Zeilen, also ergeben ein vergrößertes
  Fenster und der ganze Lauf für ein Cursorpaar dieselben Zahlen. Bei mehr
  als 8.192 Zeilen zwischen den Cursorn werden sie beim Loslassen
  berechnet; bis dahin zeigt die Karte `...`.

Fußzeile und Kopfzeile:

- Die Zellen, die sich nicht als Zahl lesen (`3 ZELLEN UNLESBAR`), stehen
  rechtsbündig in der Kopfzeile in der Warnfarbe.
- Solange TABELLE zu sehen ist, sind `-`, `+`, ALLES, CURSOR und ANALYSE grau; `<`,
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
  ALLES, CURSOR und ANALYSE sind gedimmt und nehmen keinen Druck an. Ein zuvor gesetzter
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
Vorgaben. Andere Ordner wählst du unter [Setup](Screens-setup-de.md#setup) > SD CARD mit
Ordner Auto-Aufzeichnungen und Ordner Testaufzeichnungen:

| Ordner | Name | Lauf |
| --- | --- | --- |
| `BENCH/LOGS` | `SERVOnnn.CSV` | ein Einschalten auf LIVE, SWEEP oder RUDER auf SERVO; ein Lauf von SERVO oder MODELL beginnt keine ([Servo](Servo-de.md#gelabelte-servos-ablage)) |
| `BENCH/LOGS` | `MOTORnnn.CSV` | ein Einschalten mit MOTOR EIN auf MOTOR & ESC oder durch einen Stick-Lauf auf dessen PROGRAMMIEREN |
| `BENCH/LOGS` | `SUPPLnnn.CSV` | ein Einschalten des SUPPLY-Ausgangs, solange SERVO und MOTOR AUS sind |
| `BENCH/LOGS` | `RSRVnnn.CSV` | eine Zeit mit MODULSIGNAL EIN, eine Zeile je Fensterpaket, 57 Spalten ([Format](Servo-de.md#log)) |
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
dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.24.2-rc4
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

Der Name folgt der Seite, die eingeschaltet hat: Gas-Ausgänge ergeben
`MOTORnnn`, Ruder `SERVOnnn`. Ein IOmcu vor Protokoll 4.18 aktiviert bei jedem
Einschalten auch die Gas-Ausgänge. SERVO EIN schreibt dennoch `SERVOnnn.CSV`.

Ein Laufname darf hinter seiner Nummer ein Label tragen:
`MOTOR042_kv1200.CSV`. [LOG UMBENENNEN](#log-umbenennen) auf Motor & ESC
schreibt eines; FILES und ein PC können es auch. Das Label folgt auf ein `_` und hat 1 oder mehr
Bytes, auch Punkte und weitere `_`. Hinter einem Präfix aus fünf
Buchstaben hat es höchstens 46 Bytes, damit der ganze Name in die 59
Bytes passt, die FILES annimmt. Ein Name mit Label ist derselbe Lauf wie
der Name ohne: Er behält Nummer, Art und Platz in der Liste, und der
nächste Lauf erhält die Nummer darüber. `MOTOR042kv.CSV`, `MOTOR042_.CSV`
und `MOTOR0420_x.CSV` sind keine Läufe.

Zwei Schalter unter [Setup](Screens-setup-de.md#setup) > SD CARD bestimmen die Aufzeichnung.
Auto-Aufzeichnungen AUS verhindert Dateien in `BENCH/LOGS` und schließt
eine laufende Datei beim Ausschalten. Testaufzeichnungen AUS verhindert
Dateien in `USER/LOGS`; ein Test behält die Auswahl vom Start. Beide sind
standardmäßig EIN. Die Fehleraufzeichnung `BENCH/RCBENCH.LOG` wird
unabhängig davon geschrieben.

Ein geänderter Ordner unter [Setup](Screens-setup-de.md#setup) > SD CARD gilt für die nächste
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
`Karte ohne FAT32 oder exFAT: Test nicht aufgezeichnet. Formatiere sie auf SETUP > SD CARD.` oder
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
`Karte ohne FAT32/exFAT: SETUP > SD CARD > Karte formatieren.` oder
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

MODELLE listet je Modell einen Ordner, `Planes/<Modell>`. ÖFFNEN geht hinein;
oben stehen seine Serien, die letzte zuerst. ÖFFNEN auf `batch_NNN.csv` zeigt
die [Übersicht](Planes-de.md#das-ende) dieser Serie auf dem Bildschirm MODELL,
ÖFFNEN auf `plane.csv` das Modell; beides braucht SERVO und MOTOR AUS. Es geht
auch bei eingeschalteter Versorgung oder MODULSIGNAL EIN: Die Übersicht steuert
nichts an. Hält MODELL ein anderes Modell mit ungespeicherten Änderungen, fragt
es zuerst. HOCH, das Home-Feld oder eine andere Registerkarte verlassen den
Ordner. LÖSCHEN entfernt die Datei einer Serie; für `plane.csv` und für einen
Ordner gibt es das nicht.

LOGS lädt 48 Einträge pro Seite aus einem Ordner mit bis zu 999 Läufen.
Zuerst stehen nummerierte Läufe und Berichte, höchste Nummer zuerst,
dann die Läufe im Ordner eines Servos nach ihrer Art (`limit run`,
`rudder auto`, `automatic test`, `servo run`), je Art die höchste Nummer
zuerst, danach andere Dateien nach Namen. Innerhalb einer Seite steht der neueste
nummerierte Lauf oben.

„Neuester“ bezieht sich auf die Nummer im Dateinamen. Das Datum hängt von
der Paneluhr ab. Sie startet nach dem Einschalten ungestellt und wird im
Heimnetz über NTP (Network Time Protocol) gesetzt
([PANEL: Zeitzone und Uhr](Screens-setup-de.md#panel-zeitzone-und-uhr)). Zuvor geschriebene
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

Die Grafik verteilt Zeilen gleichmäßig nach Zeilennummer. Beschriftung und
Cursoranzeige verwenden die Zeitspalte relativ zur ersten Zeile. Die Dauer in
der Kopfzeile ist letzte minus erste Zeit. Fehlende Zeilen ergeben Sprünge in
den angezeigten Zeiten, keine breiteren Grafiklücken. Aktuelle Dateien von
Läufen mit SERVO oder MOTOR EIN verwenden verstrichene Echtzeit. Dateien aus
Firmware 0.15.0 oder älter unterschätzen die Laufdauer (siehe Motor & ESC, die
CSV-Datei).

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

LÖSCHEN fragt vor dem Entfernen der gewählten Datei nach. Der Dialog nennt Name
und Größe. Erst Drücken und Loslassen von LÖSCHEN in diesem Dialog bestätigt.
ABBRECHEN oder Verlassen schließt ohne Löschung. Eine vom Logger offene Datei
kann nicht gelöscht werden. Solange SERVO oder MOTOR EIN ist oder ein Lauf
aufgezeichnet wird, ist LÖSCHEN grau und löscht nichts, wie jeder Schreibvorgang
in FILES: Ein Tipp darauf zeigt in der Fußzeile
`SERVO oder MOTOR ist EIN, die Karte nur lesbar: erst ausschalten.` oder
`Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.`
Ein Einschalten oder ein Lauf, der bei offenem Dialog startet, verweigert dessen
LÖSCHEN mit derselben Zeile. Eine gelöschte Datei verschwindet auch aus offenen
Import- und Grafikansichten.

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
| `Keine Karte: Der Lauf wird nicht aufgezeichnet. Lege eine ein, dann schalte neu ein.` | keine Karte ist eingebunden, der Lauf wurde nie geöffnet |
| `Karte ohne FAT32 oder exFAT: Lauf nicht aufgezeichnet. Formatiere sie auf SETUP > SD CARD.` | die Karte im Steckplatz trägt kein FAT-Volume, keine Karte ist eingebunden ([Das Format der SD-Karte](#das-format-der-sd-karte)) |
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
ist ein Fehler: SERVO, MOTOR und Netzteil gehen aus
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
sein Bericht). Sie ist grau, solange SERVO oder MOTOR EIN ist und solange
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
| `SERVO oder MOTOR ist EIN. Für die Grafik erst ausschalten.` | SERVO oder MOTOR ist EIN |
| `Der Lauf wird noch geschrieben: Warte einen Moment.` | die Datei des Laufs ist noch offen |
| `LIMIT013.CSV ist nicht auf der Karte. Tippe in LOGS auf eine andere.` | die Karte im Slot ist nicht die, auf die der Lauf schrieb, oder die Datei ist umbenannt oder gelöscht |

Ein Tipp auf die aktive Taste verlässt die Karte zu LOGS, auf dem Reiter der
Datei mit der Datei offen, als Grafik bei einer Datei, die eine Vorlage erkennt.
Das Verlassen der Karte schaltet SERVO oder MOTOR aus, wie jeder Weg aus einem
Prüfstandsbildschirm. Das Home-Feld auf dieser Grafik führt zurück zur Karte,
deren Ergebnis weiter dasteht. LOGS, später über seine Kachel geöffnet, zeigt
seine Liste. Die Grafik treibt keinen Ausgang und zeigt kein Ziel. Die Taste
wirkt beim Loslassen des Fingers, der sie gedrückt hat, über der Taste; ein
zweiter Finger anderswo und ein Loslassen, das aufs Band gerutscht ist, öffnen
nichts.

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
Dateisystem wird nicht eingebunden. [SETUP > SD CARD > Karte
formatieren](Screens-setup-de.md#sd-card-karte-formatieren) gibt ihr ein
Format, das das Panel liest.

Verwende zum Formatieren am Computer den SD Memory Card Formatter der SD
Association.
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

| Steckplatz | [Splash](Screens-de.md#splash), Zeile SD-Karte | LOGS | Lauf im Band |
|---|---|---|---|
| leer | `keine Karte` | `Keine Karte. Setze eine Karte ein und tippe auf AKTUALISIEREN.` | `Keine Karte: Der Lauf wird nicht aufgezeichnet. Lege eine ein, dann schalte neu ein.` |
| eine Karte ohne FAT- oder exFAT-Volume: NTFS, GPT oder nicht formatiert | `nicht FAT32/exFAT` | `Karte ohne FAT32/exFAT: SETUP > SD CARD > Karte formatieren.` | `Karte ohne FAT32 oder exFAT: Lauf nicht aufgezeichnet. Formatiere sie auf SETUP > SD CARD.` |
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
(4.096 Bytes). [WLAN](Screens-setup-de.md#wlan) listet Dateien jeder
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
und ihr Minimum, Maximum und Mittel im Bild. CURSOR setzt einen zweiten
Cursor: Die Seite nennt dann den Wert jeder Spalte bei A, bei B und den
Unterschied, die Zeit dazwischen mit ihrem Kehrwert als Frequenz, die
Kennzahlen der Zeilen dazwischen und Ladung, Energie und mittlere Leistung
eines Stroms, nach den Regeln des Panels. Er liest bis zu 1.000.000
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
Unterschied zu Datei 1. PNG SPEICHERN schreibt die Grafik, mit beiden
Cursorn und ihren Kennzahlen, als PNG-Datei mit 1280px Breite ([viewer/README.md](../viewer/README.md)). ORDNER ÖFFNEN zeigt
die [Serie](Planes-de.md#9-die-übersicht-lesen) eines Modells von der Karte und
von dort aus ihre Läufe.

## Files

![FILES mit 4 Nummern: linker Bereich, rechter Bereich, KOPIEREN, ÖFFNEN](img/de/menu-files.png)

Mit FILES räumst du die SD-Speicherkarte auf, ohne Computer. Auf beiden Seiten siehst
du je einen Ordner. **Das brauchst du:** eine SD-Speicherkarte im Panel.

**So kopierst du eine Datei:**

1. Tippe auf LOGS, dann oben auf FILES.
2. Öffne rechts den Ordner, in den die Datei soll: Tippe zweimal auf ihn. Der Knopf
   darüber führt einen Ordner zurück.
3. Suche links die Datei und tippe auf sie.
4. Tippe auf KOPIEREN. Danach liegt die Datei in beiden Ordnern.

**Was du hier tun kannst:**

- **ÖFFNEN:** einen Bericht oder eine Textdatei lesen und ändern.
- **KOPIEREN, VERSCHIEBEN:** die gewählte Datei in den anderen Bereich legen.
- **UMBENENNEN:** einen Namen geben, den du wiederfindest.
- **LÖSCHEN:** die gewählte Datei löschen. Das Panel fragt vorher.
- **NEU:** einen Ordner oder eine leere Textdatei anlegen.
- **INFO:** Größe und Datum ansehen.

Steht FEST neben einem Ordner, braucht ihn die RCbench. Er behält seinen Namen und
seinen Platz.

### FILES genauer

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
([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)).
OPTIONEN öffnet die Liste SD CARD von [Setup](Screens-setup-de.md#setup); deren Home-Feld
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
gelesen: `servo run_nnn.csv` eines Laufs mit SERVO EIN auf der Registerkarte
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

SPEICHERN ist gesperrt, solange SERVO oder MOTOR EIN ist, ein Lauf aufgezeichnet
wird oder der Logger die Datei schreibt. Die Meldung nennt den Grund, etwa
`SERVO oder MOTOR ist EIN, die Karte nur lesbar: erst ausschalten.`; die
Änderungen bleiben erhalten. Wird während des Speicherns SERVO oder MOTOR
eingeschaltet oder beginnt ein Lauf, stoppt das Speichern vor dem nächsten
Block, entfernt `.NEW` und lässt die Originaldatei unverändert. Die Meldung
lautet `Gestoppt, SERVO oder MOTOR ist EIN: Schalte aus, dann starte neu.` oder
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
[Datei-API](Screens-setup-de.md#die-datei-api) der WLAN-Seite. Vor dem Öffnen von `.NEW` liest
derselbe Speicherauftrag die Kartendatei erneut und berechnet ihre
Prüfsumme. Für 1MiB zu speichernden Text werden daher zuerst 1MiB gelesen;
die Dauer dieses Lesens ist nicht gemessen. Im Schritt, der die alte Datei
entfernt, vergleicht der Auftrag ihre Größe mit den summierten Bytes: Eine
inzwischen gewachsene Datei, etwa `BALANCE.CSV` mit einer Zeile, die eine
Lösung der Auswuchtung angehängt hat, gilt als geändert, bleibt bestehen,
und `.NEW` wird entfernt.

Wurde die Datei inzwischen geändert oder entfernt, etwa durch den
WLAN-Editor oder einen Upload ([Schreiben per Browser](Screens-setup-de.md#schreiben-per-browser)),
lehnt SPEICHERN den Schreibzugriff ab. Die Meldung lautet
`<Name> wurde seit dem Lesen auf der Karte geändert.` Der Dialog
UNGESPEICHERTE ÄNDERUNGEN zeigt
`<Name> wurde auf der Karte geändert. NEU LESEN verwirft deine ungespeicherten Änderungen.`
über ABBRECHEN, NEU LESEN und ÜBERSCHREIBEN mit je 208 x 56px.

ABBRECHEN erhält die Änderungen; ein erneutes SPEICHERN wird wieder abgelehnt.
NEU LESEN verwirft sie und lädt die Kartendatei in den Betrachter. Halte
ÜBERSCHREIBEN 2s lang. Früheres Loslassen schreibt nichts und zeigt
`Halte 2s, um zu überschreiben.` im Alarmband. Wegrutschen von der Taste, das
Home-Feld oder ein Einschalten brechen das Halten ohne Schreibzugriff ab.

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

STOP hält den Prüfstand an, ohne den Editor zu schließen oder dessen Text zu
verwerfen. Für SPEICHERN gelten weiterhin die oben beschriebenen Sperren bei
SERVO oder MOTOR EIN und laufender Aufzeichnung. Verlässt du FILES auf einem
anderen Weg, bleibt ein Editor mit ungespeicherten Änderungen erhalten. Bei der
Rückkehr zu FILES erscheint er wieder.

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

FILES schreibt nur, solange SERVO und MOTOR AUS sind und keine
Aufzeichnungsdatei offen ist. Bei SERVO oder MOTOR EIN oder laufender
Aufzeichnung sind KOPIEREN, VERSCHIEBEN, UMBENENNEN, LÖSCHEN und NEU gedimmt.
Die Meldung lautet
`SERVO oder MOTOR ist EIN, die Karte nur lesbar: erst ausschalten.` oder
`Ein Lauf wird aufgezeichnet, die Karte ist nur lesbar: Warte auf sein Ende.`
Durchsehen, Lesen von Dateien, INFO und AKTUALISIEREN bleiben verfügbar. Dabei
gelten weiterhin die normalen Beschränkungen für gesperrte Dateien und Dateien,
die gerade geschrieben werden.

![FILES, während SERVO oder MOTOR EIN ist](img/de/files-armed.png)
![FILES, während ein Test aufgezeichnet wird](img/de/files-logging.png)

Wird während des Kopierens SERVO oder MOTOR eingeschaltet oder beginnt
eine Aufzeichnung, stoppt die Kopie vor dem nächsten 16KiB-Block.
Die unvollständige Kopie wird entfernt; die Meldung lautet
`Gestoppt, SERVO oder MOTOR ist EIN: Schalte aus, dann starte neu.` oder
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
bekanntes Datum aus ([PANEL: Zeitzone und Uhr](Screens-setup-de.md#panel-zeitzone-und-uhr)).

![Die Auswahl von NEU](img/de/files-new.png)

NEU öffnet über der Taste eine Auswahl aus ORDNER und TEXTDATEI mit je
56px hohen Zeilen. Drücke außerhalb der Liste, um sie zu schließen.

### Die Tastatur für Namen

![Die Tastatur für eine neue Textdatei](img/de/files-name.png)

UMBENENNEN und NEU verwenden die [WLAN](Screens-setup-de.md#wlan)-Tastatur über den gesamten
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

## Auswuchten

BALANCE zeigt dir, wohin an einem Propeller oder Impeller ein Ausgleichsgewicht
gehört. Du brauchst dafür das Auswuchtmodul, ein Zusatzgerät. Schritt für Schritt mit
Bildern: [Propeller auswuchten](FirstBalance-de.md). Alle Einzelheiten:
[Auswuchten](Balance-de.md).

### BALANCE genauer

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
Zeichnungen, in 10 x 20. Die Regeln stehen 55px auseinander. Die Felder enden bei Körper-y 436 auf der Fußleiste; sie nennt den Bildschirm und hat weder Halte-Taste noch OPTIONEN ([Die Fußleiste und die Optionsliste](Screens-de.md#die-fußleiste-und-die-optionsliste)). Das
Tastenfeld der Blattzahl deckt beide Felder und die Fußleiste ab.
