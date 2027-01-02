# Der Bildschirm des Servo Moduls

<sub>[English](Nodes-servo.md) · **Deutsch**</sub>

![Der Bildschirm des Servo Moduls mit 3 Plätzen: oben die Kurve des Stroms, unten je Platz eine Kachel](img/de/node-srv-3.png)

Das Servo Modul(9x) hat einen eigenen kleinen Touchscreen. Dort siehst du, wie viel
Strom jedes Servo zieht, und kannst alles ausschalten. Bedienen musst du es dort
kaum: Eingestellt wird am Panel.

Hast du das Modul noch nicht verbunden, beginne hier:
[Das Servo Modul](RemoteServo-de.md#einmal-verbinden).

## Was du am Bildschirm tun kannst

- **Ablesen:** Jede Kachel ist ein Platz, S1 bis S9. Sie zeigt Spannung, Signal und
  Strom. Tippe auf eine Kachel für mehr Werte.
- **Ausschalten:** SCHIENE AUS nimmt allen Servos sofort die Spannung. Die Schiene
  ist der gemeinsame Plusanschluss aller 9 Plätze.
- **Einschalten bestätigen:** Fragt das Modul nach, halte die Taste 2s.
- **Einstellen:** Nach dem Einschalten steht 10s lang die Taste MENÜ da. Dahinter
  liegen BOND (das Panel koppeln), SPRACHE, HELLIGKEIT und NEUSTART.

Verpasst du die 10s, schalte das Modul aus und wieder ein.

## Genauer

Der ES3C28P des Servo Moduls ([Das Servo Modul](Nodes-de.md#das-servo-modul))
zeigt die Ausgänge des IOmcu, den er abfragt, auf seinem
320x240-Touchscreen: Board 3, der Core2350B, oder Board 4, der RP2354B
des Servo Modul(9x). Der Bildschirm liest die Seiten aus
[Die Verbindung zum Core2350B](Nodes-de.md#die-verbindung-zum-core2350b)
und schreibt nur eine Registerseite: POWER, um die Servoschiene und die
Versorgung jedes Ports zu schalten ([Die Schiene](#die-schiene)). Die
Kanal-Writes eines Centrals kommen hinzu: POWER RAIL_MV, PASS SOURCE,
PASS_STAT RESET und CHANNELS ([Der Kanalstrom](#der-kanalstrom)). Der Code
ist `firmware/node/main/servo_screen/node_srv_view.c` (Modell, Aufteilung, Texte),
`node_srv_draw.c` (Zeichnen), `node_srv_rail.c` (Zustand, Gründe und
Ablehnungen der Schiene), `node_srv_touch.c` (Berührung),
`node_srv_spl.c` (der Startbildschirm), `node_srv_menu.c` (MENÜ und seine
Seiten), `node_srv_uiset.c` (die eigenen Einstellungen des Bildschirms),
`node_ui.c` (der Startbildschirm und die Fußzeile, die die
Bildschirme des Anzeigemoduls teilen) und `node_srv_disp.c` (die Task
`sdisp`); alle außer der letzten laufen in der Host-Testsuite und in `tools/render_node.py`, das die Bilder dieser Seite
zeichnet.

Das Servo Modul mit Board 4 ist das Servo Modul(9x). In Dateinamen,
Befehlen und Code heißt es `rsn9`: `rcbench-iomcu-rsn9-install.uf2`,
`rsn9 status`, `IOMCU_BOARD=rsn9`.

## Der Startbildschirm

![Der Startbildschirm, 3,8s nach dem Start](img/de/node-srv-splash.png)

Nach jedem Einschalten und Neustart zeigt der Bildschirm 10s lang den
Startbildschirm (`NUI_SPLASH_MS`, 10.000ms), wie das Anzeigemodul
([Der Startbildschirm](Nodes-setup-de.md#der-startbildschirm)): `rcbench`,
die Rolle `SERVO MODUL`, den beworbenen Namen des Moduls, `FIRMWARE
<Version>`, `JuWi made` und am Fuß einen 8px hohen Balken, der über die
10s kürzer wird. Die Taste `MENÜ` ist 200x52px groß, bei x 60, y 164. Ein
Tipp darauf öffnet [MENÜ](#menü); das ist der einzige Weg dorthin.
Aufteilung, Farben und Zeichnen sind die des Anzeigemoduls (`node_ui.c`).

| Ereignis in den 10s | Ergebnis |
| --- | --- |
| kein Tipp | die Übersicht nach 10s |
| ein Tipp auf `MENÜ`, mit oder ohne verbundenes Panel | MENÜ; ZURÜCK führt dort zur Übersicht |
| ein Panel oder eine App verbindet sich | nichts: der Startbildschirm bleibt, ein offenes MENÜ bleibt offen |
| POWER ist gelesen und die Schiene oder ein Port liest sich als an, oder ein SCHIENE EIN läuft, ob die übrigen Seiten gelesen sind oder nicht | sofort die Übersicht, damit `SCHIENE AUS` greifbar ist |
| die Einschaltkarte | deckt den Startbildschirm zu; er erscheint wieder, wenn die Karte schließt und Zeit übrig ist |

Das Anzeigemodul beendet seinen Startbildschirm, wenn ein Panel
verbindet. Das Servo Modul nicht: ein Telefon koppelt, während BOND offen
ist, und BOND braucht MENÜ, während ein Central verbindet. Nach den 10s hat
die Übersicht keine MENÜ-Taste: MENÜ öffnet sich wieder nach dem nächsten
Einschalten oder Neustart. Der Startbildschirm zeigt Englisch, oder
Deutsch, wenn die Wahl SPRACHE oder das verbundene Panel es sagt
([SPRACHE](#menü)); `JuWi made` lautet in beiden gleich.

**Ein unvollständiges Image.** Die Servorolle startet nur mit ihrem Teil des
Bluetooth-LE-Dienstes, der Prüfung, die STOP annimmt und jeden anderen Write
nach dem Bond der Verbindung beurteilt (`node_srv_ble.c`). Ohne sie lehnt
`node_role_start()` die Rolle ab: HEARTBEAT und das Gate des MOSFETs an RUN
liegen auf Low, die Verbindung zum Core2350B, Bluetooth LE und die Konsole
starten nicht, das Log nennt den Grund, und der Bildschirm zeigt ihn, bis das
Modul über USB geflasht wird. Ein Servo-Write, den keine Prüfung annimmt,
wird mit dem ATT-Fehler 0x0E beantwortet, nicht mit Erfolg.

![FIRMWARE NICHT VOLLSTÄNDIG: alle Ausgänge bleiben aus](img/de/node-srv-bad-fw.png)

## Die Übersicht

![Das Servo Modul mit 3 Ausgängen auf PASS-THROUGH](img/de/node-srv-3.png)

| Teil | Feld | Inhalt |
| --- | --- | --- |
| Band | y 0 bis 22 | `SERVO MODUL` ab x 8, `SERVO MODUL(9x)` sobald IDENTITY Board 4 liest, keine Taste; der Verbindungspunkt und `VERBUNDEN`, `STANDALONE`, `PANEL WEG`, `STOP` oder `IOMCU WEG` ab x 180; die Zustandspille bei x 256, 60x14: `SICHER`, wenn auch Schiene, Ports und PD mini aus gelesen sind, die Schiene unter 500mV liegt, kein Port belegt ist, kein Einschalten läuft und kein Fehler ansteht, sonst ohne Pulse `SIGNAL AUS`, mit Pulsen `SIGNAL EIN` in Rot, `FAILSAFE` in Bernstein. Ein gekoppeltes Panel, das seinen Namen gesendet hat (SRV_WHO), steht mit ihm da, etwa `rcbench-1A2B`, links der Pille an der Stelle des Wortes, und bei STOP oder PANEL WEG ab x 8 |
| Graph | x 4, 312 breit, von y 26 bis 4px über den Kacheln | der Strom jedes aktiven Ausgangs über 10s, eine Farbe je Ausgang (Cyan, Gelb, Blattgrün, Pink, Violett, Braun, Blau, Türkis, Weiß für S1 bis S9: keine ist das Grün, Bernstein oder Rot eines Zustands), unterhalb von y 34; das Skalenende 1A, 2A, 3A, 5A, 10A, 20A oder 30A, das erste ab dem größten Wert |
| Schienenleiste | oben im Graphen, y 28 bis 52 | die Taste SCHIENE bei x 6, 104x24; ab x 116 der Zustand der Schiene und ihre Spannung, darunter der Grund oder VIN; rechts der Strom der aktiven Ausgänge zusammen ([Die Schiene](#die-schiene)) |
| Kacheln, 1 bis 3 aktiv | eine Reihe, 62px hoch, 312px, 154px und 155px oder 102px breit | `S<k> PT` (PASS-THROUGH) oder `S<k> BN` (BENCH) und `>`, die Spannung, der Ausgangspuls, der Strom, `PK` und die Spitze |
| Kacheln, 4 bis 9 aktiv | 3 je Reihe, 40px hoch, 102px breit, 3px Abstand | Beschriftung und `>`, Spannung, Ausgangspuls, Strom |

Der Graph ist mit 0 bis 3 aktiven Ausgängen 144px hoch, mit 4 bis 6 Ausgängen 123px
und mit 7 bis 9 Ausgängen 80px. Die Kacheln enden 4px über dem unteren Rand.

![Ein aktiver Ausgang: eine Kachel von 312px](img/de/node-srv-1.png)

Ein Ausgang ist nach der eigenen Regel des IOmcu für die Schiene aktiv:
seine SOURCE auf PASS ist PASS-THROUGH (Board 3, und Board 4 ab Protokoll 4.46), ein Slot von OUTPUTS
oder OUTPUTS_HI ist an seinen Pin gebunden, oder ein Programmierport von
PROG mit einer Funktion außer NONE hält seinen Pin (`S3 PG`, eine
Programmiersitzung oder der Puls des Ports; ein in FLAGS abgelehnter Port
hält keinen). SOURCE BENCH, beim Start von
Board 3 die jedes Kanals, ist für sich nicht aktiv; Board 4 startet seine
freien Kanäle in PASS-THROUGH
([Die Standardquelle auf Board 4](#die-standardquelle-auf-board-4)): ausgeliefert zeigt es alle 9 Kacheln. Ein inaktiver Ausgang
hat keine Kachel und keine Kurve; die Kacheln rücken zusammen.

Die Kurve ist der mittlere Strom des Messfensters, 200 Werte. Das Modul
liest WIN_A und WIN_B 50ms nach seinem letzten Lesen, daher bleibt ab und
zu ein 50ms-Fenster des IOmcu ungelesen: die Kurve hält dafür den nächsten
Wert, sein Maximum fehlt in der Spitze, und die Kanalansicht zählt diese
Fenster neben SPITZE (`SPITZE (3 FEHLEN)`) bis zum nächsten Rücksetzen.
Die Spitze ist das höchste gelesene Fenstermaximum seit dem letzten
Rücksetzen. Nach einer neuen IDENTITY beginnen Kurve und Spitzen
leer.

![6 aktive Ausgänge, Signal EIN, der Port von S6 ohne Versorgung](img/de/node-srv-6.png)

Ein Port, dessen PORT_ON-Bit gelöscht ist, zeigt statt seiner Spannung
`PORT AUS` in Bernstein, `AUS`, wo die Beschriftung keinen Platz dafür
lässt (`S3 BD1200` auf einer Kachel von 102px). Ein PASS-THROUGH-Ausgang, dessen Empfängereingang
verloren ist, zeigt statt seines Pulses `RX WEG`. Ein Gas (ein DShot- oder
bidirektionaler DShot-Slot oder, sobald CHAN_CFG gelesen ist, ein Slot,
in dessen Bereich irgendein Kanal die ROLE Gas hat) hat keine Kurve: seine Beschriftung trägt das Protokoll
(`S3 D600`, `BD300`, `D1200`, `PPM`, `PWM`), der Platz des Pulses das geltende
THROTTLE (`42%`) und der Platz des Stroms die Drehzahl aus BENCH
(`12340rpm`, `--rpm` ohne eine).

![9 aktive Ausgänge, Signal EIN, S3 ein DShot600-Gas, der Empfänger von S2 verloren](img/de/node-srv-9.png)

Ohne aktiven Ausgang zeigt der Kachelbereich `KEIN AKTIVER AUSGANG` in
Bernstein. Bevor der IOmcu angenommen ist, und nach jeder angenommenen
IDENTITY, bis jede Seite des Bildschirms wieder gelesen ist, zeigt er
`WARTE AUF DEN IOMCU`; die vor dieser IDENTITY gelesenen Seiten sind
gelöscht. Solange der IOmcu verloren ist, zeigt er
`IOMCU VERLOREN: KEINE WERTE`, was immer die Seiten zuletzt hielten.

![Kein aktiver Ausgang](img/de/node-srv-none.png)

## Die Kanalansicht

![Die Kanalansicht von S2](img/de/node-srv-chan.png)

Ein Tipp auf eine Kachel öffnet die Kanalansicht dieses Ausgangs: Name und
GPIO (`S2 GP18`), seine Quelle (`PASS-THROUGH` in Cyan, `BENCH`,
`PROGRAMMIERPORT` oder das Protokoll des Gases in Bernstein) und in zwei Spalten Puls ein und Puls
aus, die Pulsrate des Eingangs und die seit dem letzten Rücksetzen von
PASS_STAT verpassten Frames, Strom und Spitze, Spannung und
Port-Versorgung (`EIN` rot mit einem Blitz bei eingeschalteter Schiene und ohne Farbe ohne sie, `AUS` in Bernstein). Ein Gas zeigt GAS statt Puls aus und DREHZAHL statt
Strom. Board 3, und Board 4 ab Protokoll 4.46, messen beide Pulse; Board
4 vor 4.46 zeigt bei Signal EIN den Puls, auf den sein PWM-Slot gesetzt
ist (MIN_US von CHAN_CFG plus der Anteil des
Befehls an MAX_US - MIN_US), und `--` für Puls ein, Pulsrate und verpasste
Frames. Wird ein Ausgang inaktiv, während seine Ansicht offen ist, kehrt
der Bildschirm zur Übersicht zurück.

Die Fußzeile der Kanalansicht ist 48px hoch und trägt drei Tasten, je
96px breit, bei x 8, 112 und 216, mit der Unterkante bei y 236: `ZURÜCK`
(ein Tipp führt zur Übersicht), die Taste SCHIENE und die Taste PORT des
Ausgangs. Eine Beschriftung, die für 96px zu lang ist, bricht am
Doppelpunkt (`2s:` über `SCHIENE EIN`).

## Berührung

Jede Aktion ist eine Taste mit ihrem Wort darauf, auf dem Startbildschirm,
in MENÜ und in der Fußzeile der Kanalansicht 48px hoch oder mehr. Eine
Berührung anderswo bewirkt nichts: der Titel, der Graph und der Text der
Karte sind kein Ziel, und kein Halten wirkt neben einer Taste. Kein
Bildschirm öffnet oder verlässt sich durch Wischen oder Ziehen.

| Berührung | Wirkung |
| --- | --- |
| Startbildschirm: ein Tipp auf `MENÜ` (200x52px) | öffnet [MENÜ](#menü) |
| ein Tipp auf `ZURÜCK`, die erste Taste der Fußzeile (96x48px) der Kanalansicht und jeder MENÜ-Seite | Kanalansicht und MENÜ: zur Übersicht; BOND, MODUL-INFO, SPRACHE und HELLIGKEIT: zu MENÜ |
| ein Tipp auf eine Kachel (ihre Beschriftung endet mit `>`) | öffnet ihre Kanalansicht |
| ein Druck auf `SCHIENE AUS` oder `PORT AUS` | schaltet die Schiene oder den Port beim Druck aus und beendet ein VERBINDEN, ein VERLASSEN und einen Lauf des Panels an diesem Modul ([Safety](Safety-de.md)) |
| 2s Halten auf `2s: SCHIENE EIN` oder `2s HALTEN: PORT EIN` | schaltet sie ein, wenn das Halten auslöst; der Balken der Taste wächst ab 300ms |

`ZURÜCK` zeigt Wort und Rand in Cyan vom Druck auf die Taste bis zum
Loslassen und
wirkt beim Loslassen. Auf BOND ist sie grau und nimmt keinen Tipp, solange
der Zahlenvergleich läuft oder auf das Panel wartet. Der FT6336G wird alle
20ms auf dem I2C-Bus des Boards gelesen (IO16 SDA, IO15 SCL, 400kHz). Ein
Druck beginnt mit dem ersten Lesen, das einen Finger sieht, und endet 60ms
nach dem letzten, das einen sah; ein Druck, der vor dem Halten endet, ist
ein Tipp. Das Halten löst beim ersten Lesen 2000ms oder mehr nach
Druckbeginn aus, während der Finger liegt, einmal. Tipp und Halten sind
ortsfest: ein Finger, der sich mehr als 12px in x oder y vom Druckbeginn
entfernt, macht daraus einen bewegten Druck, der weder tippt noch hält.
Ein bewegter Druck, der 40px nach unten kommt, mit 40px oder weniger
seitlich, schließt die Einschaltkarte und bewirkt sonst nichts. Die Tasten von
MENÜ wirken innerhalb ihrer Felder; das Berührfeld der anderen Tasten
reicht 4px über ihre Ränder, nicht ins Band. Der Controller meldet einen
Punkt: ein zweiter Finger auf dem Glas wird nicht gesehen, und der Druck
des ersten Fingers läuft weiter.

## MENÜ

![MENÜ: SICHER, alles aus](img/de/node-srv-menu.png)

MENÜ öffnet sich vom [Startbildschirm](#der-startbildschirm) aus. Es
bedeckt den Bildschirm unter dem Band mit 6 Tasten, 154x48, 2 je Reihe,
und `ZURÜCK` in der Fußzeile (96x48px bei x 8, wie im SETUP des
Anzeigemoduls):

| Taste | Wirkung |
| --- | --- |
| `BOND >` | öffnet [BOND](#bonding), beim Tipp |
| `MODUL-INFO >` | öffnet MODUL-INFO, beim Tipp |
| `SPRACHE >` | öffnet SPRACHE, beim Tipp; die geltende Wahl unter dem Wort |
| `HELLIGKEIT >` | öffnet HELLIGKEIT, beim Tipp; die Stufe unter dem Wort |
| `SPITZENWERTE ZURÜCKSETZEN`, `2s HALTEN` | setzt die Spitze jedes Ausgangs zurück, wenn das Halten auslöst; der Balken der Taste wächst ab 300ms |
| `NEUSTART`, `2s HALTEN` | startet das Modul neu, wenn das Halten auslöst; grau mit `ERST ALLES AUS`, außer das Modulsignal ist AUS, die Seiten des IOmcu sind gelesen, die Schiene ist aus und nicht angefordert, und jeder Port ist aus |

![SPITZENWERTE ZURÜCKSETZEN 1,2s gehalten](img/de/node-srv-hold.png)

![Board 4, Signal EIN mit Schiene ein: NEUSTART grau](img/de/node-srv-menu-busy.png)

Das Halten sendet nur die Anforderung. Der Control-Task (`srv`) prüft den
aktuellen Zustand, wenn er sie annimmt: Signal AUS, die Seiten des IOmcu gelesen,
die Schiene aus und nicht angefordert, kein EIN wartend, jeder Port aus und
keine Einschaltkarte offen. Schlägt eine Bedingung fehl, schreibt er
`srv: RESTART refused` mit dem Grund ins Log und das Modul läuft weiter.
Sonst schuldet er POWER für die Schiene und jeden Port AUS, lehnt danach
jedes EIN, ARM und RUN ab und startet den ES3C28P neu, sobald der IOmcu das
AUS beantwortet hat: frühestens nach 100ms, spätestens nach 500ms. Der
Neustart schaltet nichts ein: Schiene und Ports bleiben aus, bis ein
Bildschirm oder ein Central sie wieder einschaltet.

![MODUL-INFO](img/de/node-srv-info.png)

MODUL-INFO zeigt, nur zum Lesen: den beworbenen Namen des Moduls, seine
Firmware, das Board aus IDENTITY, die eigene Bluetooth-LE-Adresse des
Moduls, Protokoll und Firmware des IOmcu aus IDENTITY (`FW 0.24.2-rc5`, `-rc?` von einem IOmcu vor Protokoll 4.50), die Verbindung mit dem Namen des gekoppelten Panels und
die geltende Sprache mit ihrer Quelle. Ein noch unbekannter Wert lautet
`UNBEKANNT`.

Die letzte Zeile, `IOMCU-HEARTBEAT`, sagt, ob der IOmcu den Heartbeat
annimmt, den das Modul treibt. `ERKANNT`: STATUS des IOmcu ist gelesen und
sein FAULTS-Bit 4 (`LINK_FAULT_HEARTBEAT`) ist gelöscht. `NICHT ERKANNT`:
das Bit ist gesetzt, der IOmcu antwortet auf RAIL ON und ARM mit
`NOT_ARMED`; als Erstes die Leitung vom Heartbeat-Ausgang des Moduls zum
Heartbeat-Eingang des IOmcu prüfen. `---`: STATUS ist seit dem letzten
IDENTITY nicht gelesen, oder der IOmcu ist weg. Der IOmcu nennt die Leitung
nach 4 Intervallen von 4ms bis 150ms lebendig; die Zeile lautet in den
ersten Intervallen nach einem Start `NICHT ERKANNT`. Der `NODE HEARTBEAT`
des Telefons zeigt den eigenen Ausgang des Moduls (`RCNODE_SF_BEAT`) und ist
von dieser Zeile unabhängig.

Der Servo-Frame trägt die Zeile in zwei Flags (`RCNODE_SF_HB_KNOWN` 0x0800
und `RCNODE_SF_HB_SEEN` 0x1000): beide gelöscht `---`, `HB_KNOWN` allein
`NICHT ERKANNT`, beide `ERKANNT`. Ein Modul ohne die Flags sendet beide
gelöscht.

![SPRACHE: VOM PANEL gilt](img/de/node-srv-lang.png)

SPRACHE hat 3 Tasten, 312x48: `VOM PANEL`, `ENGLISH` und `DEUTSCH`. Ein
Tipp übernimmt diese Wahl sofort auf jeder Seite und speichert sie. Die
geltende Wahl hat Wort und Rand in Cyan. Die Zeile rechts von `ZURÜCK` nennt
die Sprache des verbundenen Panels, oder `KEIN PANEL VERBUNDEN: ENGLISH`.

![HELLIGKEIT bei 75%](img/de/node-srv-bright.png)

HELLIGKEIT hat `-` und `+`, je 96x80, links und rechts der Stufe, und `ZURÜCK` in der Fußzeile. Ein
Tipp ändert die Hintergrundbeleuchtung um 25% zwischen 25% und 100%,
sofort, und speichert sie; bei 25% sind `-` und bei 100% `+` grau und
bewirken nichts. Keine Stufe schaltet die Beleuchtung aus. Der Hintergrundlicht-Pin des ES3C28P (IO45, high an)
trägt ein PWM (Pulsweitenmodulation) von 5kHz aus dem LEDC (LED controller) des
ESP32-S3 mit 10 Bit Tastverhältnis; 100% ist ein dauerndes High, und die
gespeicherte Stufe gilt ab dem Start.

Beide Einstellungen liegen im NVS (non-volatile storage), Namensraum
`srvui`: `lang` (0 VOM PANEL, 1 ENGLISH, 2 DEUTSCH) und `bright` (25, 50,
75 oder 100). Ein fehlender oder unbekannter Wert lädt als VOM PANEL und
100%.

## Die Schiene

![Board 4, Signal EIN, die Schiene ein bei 5,02V](img/de/node-srv-rail-on.png)

Die Schienenleiste zeigt die Servoschiene, wie die Seite POWER sie meldet:

| Zustand | Board 3 | Board 4 (ab Protokoll 4.44) | Farbe |
| --- | --- | --- | --- |
| `SCHIENE AUS` | RAIL 0, TRIPPED 0 | STATE 0 (OFF) | grau |
| `SCHIENE STARTET` | das SCHIENE EIN des Bildschirms läuft (Schritt und Warten des PD mini) | STATE 1 bis 7 oder 9 (die Schritte des Starts, HOLD) | Bernstein |
| `SCHIENE EIN <V>` | RAIL 1, die Ausgangsspannung des PD mini | STATE 8 (RUN), RAIL_V | rot, hinter einem Blitz |
| `SCHIENE FEHLER` | ein Bit in TRIPPED gesetzt | STATE 10 (FAULT) | rot |

Unter dem Zustand schreibt die Leiste den Grund: auf Board 4 REASON mit
Namen (`PORT NOT FOUND`, `PORT STILL LIVE`, `INA LOST` und die 23 übrigen),
mit dem Port, wo die Seite ihn nennt: `CRIT S3` aus dem CF-Bit in TRIPPED,
`PORT NOT FOUND S9` aus PORT_WANT gegen die gefundenen Bits der
Portprüfung. Auf Board 3 die Wörter von TRIPPED: `OVERCURRENT S<k>`,
`CRIT ALERT`, `SWITCH THERMAL`, `SENSE LIMIT`, `RAIL STOPPED`, durch Kommas
getrennt. RAIL 1 bei ausgeschaltetem Ausgang des PD mini schreibt
`PD MINI AUS`. Ohne Grund zeigt die Zeile VIN (Board 3 den Eingang des PD mini, Board 4
VIN_MV). Die Namen stammen aus `shared/link/link_pw_names.c`, der Tabelle,
die auch die Konsole des Servo Modul(9x) nutzt; sie bleiben englisch.

![Board 4, die Schiene gestoppt: PORT NOT FOUND S9](img/de/node-srv-rail-fault.png)

Die Taste SCHIENE zeigt `SCHIENE AUS`, solange RAIL 1 ist, solange das
SCHIENE EIN des Bildschirms läuft und auf Board 3, solange der PD mini,
den der Bildschirm eingeschaltet hat, ein ist; sonst `2s: SCHIENE EIN`. Solange die Seiten
nach einer IDENTITY warten oder der IOmcu verloren ist, bietet die Taste
kein EIN: sie zeigt `SCHIENE AUS`, solange POWER RAIL 1 liest, ein
SCHIENE EIN läuft oder POWER noch nicht gelesen ist, sonst `SCHIENE`, die
nichts tut. Die Kanalansicht wiederholt die Taste
SCHIENE in ihrer Fußzeile, ihr EIN als `2s HALTEN: SCHIENE EIN`, und daneben die Taste des Ports:
`2s HALTEN: PORT EIN`, `PORT AUS` oder `KEIN PORTSCHALTER` (kein FITTED-Bit,
Board 3 oder ein Board 4 ohne den Schalter), die nichts tut. Ein EIN wirkt
nach vollständigem 2s-Halten, nie beim Druck, seine Taste ist grün umrandet; ein AUS wirkt beim Druck: `SCHIENE AUS` ist voll rot, `PORT AUS`, ein Port der Schiene, rot umrandet.
Ein Halten tut, wofür sein Druck begann: ein Druck auf `SCHIENE AUS` oder
`PORT AUS` wird kein EIN, wenn die Taste unter dem Finger wechselt. Eine Änderung
der Verbindung (STANDALONE, PANEL WEG, STOP, der IOmcu verloren oder eine
neue IDENTITY) beendet den laufenden Druck: sein Halten löst nicht aus.

![Die Kanalansicht von S2 auf Board 4, sein Port aus, 1,2s gehalten](img/de/node-srv-port.png)

| Taste | Board 4 | Board 3 |
| --- | --- | --- |
| SCHIENE EIN | RAIL 1 | 1: SUPPLY lesen; OUTPUT 1 mit SET_MV und SET_MA der Seite in einem Frame, vom Modul abgelehnt, wenn die Seite nicht aktiv ist, der PD mini schweigt oder ein Sollwert 0 ist; übersprungen, wenn der PD mini schon ein ist. 2: warten, bis SUPPLY auf 2 Messwerten mindestens 100ms auseinander ON innerhalb von -300mV und +150mV um SET_MV meldet, höchstens 2500ms. 3: RAIL 1 |
| SCHIENE AUS | RAIL 0 | RAIL 0, danach SUPPLY OUTPUT 0, wenn der Bildschirm den PD mini eingeschaltet hat |
| PORT EIN | IOmcu ab 4.45: `PORT_SET` mit dem Bit des Ports; älter: PORT_WANT lesen, dann mit dem Bit geschrieben | ebenso |
| PORT AUS | ab 4.45: `PORT_CLR` mit dem Bit des Ports, wiederholt bis zur Antwort; älter: PORT_WANT lesen, dann ohne das Bit geschrieben, beides erneut beim nächsten Durchgang, wenn eines unbeantwortet bleibt; abgelehnt: PORT_WANT 0, alle Ports aus | ebenso |

RAIL ist der Hauptschalter der Ports. SCHIENE AUS behält die Wahl der Ports: Das nächste
SCHIENE EIN versorgt die Ports, die ein waren. Die Schreibungen, die nach einem STOP, einem
Fehler oder einem Verlust alles ausschalten, löschen beides.

Auf Board 3 schaltet ein SCHIENE EIN, das nach dem Schritt des PD mini
scheitert (abgelehnt, unbeantwortet, Wartezeit abgelaufen, ein STOP, ein
Verlust, ein SCHIENE AUS), den PD mini wieder aus, wenn der Bildschirm ihn
eingeschaltet hat, und auf ein unbeantwortetes RAIL 1 folgt RAIL 0. Ein
PD mini, den das Panel eingeschaltet hat, bleibt beim SCHIENE AUS des
Bildschirms ein; die Alles-aus-Schreibvorgänge eines STOP oder eines
Verlusts schalten ihn aus, gleich wer ihn eingeschaltet hat. Liest RAIL 0,
während der PD mini, den der Bildschirm eingeschaltet hat, ein ist und
kein SCHIENE EIN läuft (eine Auslösung, ein Löschen durch den IOmcu),
schreibt das Modul von sich aus SUPPLY OUTPUT 0. Ein EIN, während ein
anderes EIN läuft, das des Bildschirms oder eines Centrals, wird nicht
gesendet: es endet abgelehnt, `ABGELEHNT: EIN LÄUFT`, und das erste läuft
weiter.

Jedes EIN geht einmal hinaus und wird nicht wiederholt. Ein EIN lehnt das
Modul ab, solange das Panel nicht VERBUNDEN ist (STANDALONE, PANEL WEG,
300ms kein KEEPALIVE), ein STOP gesetzt ist, der IOmcu verloren oder als anderes
Board angenommen ist oder die Alles-aus-Schreibvorgänge ausstehen; ohne
verbundenes Panel sind die EIN-Tasten grau. Ein EIN, das auf das Senden
oder auf den PD mini wartet, fällt beim nächsten Pumpen (1ms) weg, sobald
eine dieser Bedingungen gilt, und ein AUS, gedrückt während ein EIN
unterwegs ist, gibt das EIN auf. Der IOmcu lehnt RAIL 1, ein neues
PORT_WANT-Bit und SUPPLY OUTPUT 1 ohne den Heartbeat des Panels ab
(NOT_ARMED), SUPPLY OUTPUT 1 auch, solange die SUPPLY-Verdrahtung auf den
Flash wartet (NOT_ARMED), RAIL 1 auf Board 3, bevor die kritischen Grenzen
gesetzt sind (BUSY), RAIL 1 mit einem Gas oder einem BEC an einem aktiven
Port, auf Board 4 mit gesetztem REASON (BAD_VALUE), und das Bit eines
Ports an einem Gas oder einem BEC (BAD_VALUE). Nach einem abgelehnten
Schreiben von POWER liest das Modul POWER erneut, bevor der Bildschirm
die Ablehnung zeigt. Eine Ablehnung ersetzt 3s lang den Titel im Band:

| Ablehnung | Band |
| --- | --- |
| kein verbundenes Panel | `ABGELEHNT: KEIN PANEL` |
| STOP gesetzt | `ABGELEHNT: STOP GESETZT` |
| IOmcu verloren oder anderes Board | `ABGELEHNT: KEIN IOMCU, PRÜFE KABEL` |
| Alles-aus-Schreibvorgänge oder das AUS des Bildschirms ausstehend | `ABGELEHNT: AUSGÄNGE GEHEN AUS` |
| Board 3: SUPPLY nicht aktiv oder der PD mini schweigt | `ABGELEHNT: KEIN PD MINI, SIEHE KABEL` |
| Board 3: SET_MV oder SET_MA 0 | `ABGELEHNT: PD MINI AM PANEL SETZEN` |
| ein anderes EIN läuft | `ABGELEHNT: EIN LÄUFT` |
| Board 3: SUPPLY NOT_ARMED bei laufendem Heartbeat | `ABGELEHNT: PD MINI AM PANEL SICHERN` |
| Board 3: SUPPLY BAD_VALUE (ein Programmierport hält ihn, die Seite aus) | `ABGELEHNT: PRÜFE PD-MINI-EINGANG` |
| Board 3: die Wartezeit lief ab | `ABGELEHNT: PD MINI NICHT BEI <V>` |
| Board 3: der PD mini ging während des Wartens aus | `ABGELEHNT: PD MINI GING AUS` |
| NOT_ARMED | `ABGELEHNT: PRÜFE HEARTBEAT, STOP` |
| BUSY, Board 3 RAIL | `ABGELEHNT: LIMITS AM PANEL SETZEN` |
| BUSY, sonst | `ABGELEHNT: IOMCU BELEGT, NOCHMAL` |
| BAD_VALUE, Board 4 RAIL mit gesetztem REASON | `ABGELEHNT: ` und der Name von REASON |
| BAD_VALUE, RAIL ohne REASON | `ABGELEHNT: GAS ODER BEC AN EINEM PORT` |
| BAD_VALUE, ein Port | `ABGELEHNT: GAS ODER BEC AN S<k>` |
| BAD_PAGE oder ein anderes NACK | `ABGELEHNT: NICHT AUF DIESEM BOARD` |
| keine Antwort | `ABGELEHNT: KEINE ANTWORT, NOCHMAL` |
| ein EIN eines Centrals, das keine Freigabe eines Laufs deckt ([Die Freigabe des Panels](#die-freigabe-des-panels)) | `ABGELEHNT: ERST MODULSIGNAL EIN` |
| das AUS eines Ports abgelehnt, PORT_WANT 0 an seiner Stelle geschrieben | `S<k> AUS ABGELEHNT: PORTS AUS` |
| PORT_WANT 0, RAIL 0 oder SUPPLY OUTPUT 0 abgelehnt: die Alles-aus-Schreibvorgänge | `AUS ABGELEHNT: ALLES AUS` |

![Ein abgelehntes SCHIENE EIN: kein Heartbeat](img/de/node-srv-refused.png)

Bei einem IOmcu ab 4.45 setzt und löscht der IOmcu das Bit des Ports
selbst (`PORT_SET`, `PORT_CLR`): nichts wird vorher gelesen, und ein Bit,
das ein anderer Schreiber geändert hat, wird nie überschrieben. Bei einem
älteren IOmcu liest das Modul PORT_WANT unmittelbar vor jedem Schreiben,
nie aus der Kopie des Bildschirms, die 100ms alt sein kann, und jedes
Schreiben von PORT_WANT geht einmal hinaus, ohne die Wiederholung der
Verbindung. Derzeitige Einschränkung mit einem IOmcu älter als 4.45: was
PORT_WANT auf dem IOmcu zwischen der Antwort auf dieses Lesen und dem
Eintreffen des Schreibens ändert, wird überschrieben. Ein Bit, das der
IOmcu in dieser Zeit gelöscht hat, wird wieder gesetzt, und auf Board 4
wird das Port-Bit einer Programmiersitzung, das PORT_WANT gesetzt liest,
solange die Sitzung den Port hält, zurückgeschrieben und als neues Bit
genommen, wenn die Sitzung in dieser Zeit endet. Das Fenster ist einen
Austausch lang; seine Länge auf dem ES3C28P ist nicht gemessen. Ein im
Schreiben eines AUS zurückgeschriebenes Bit kann der IOmcu als neues Bit
ablehnen; das AUS geht dann nicht verloren, sondern schaltet alle Ports
aus (PORT_WANT 0).

Das Modul schreibt POWER nur nach der geltenden IDENTITY. Nach einem
verlorenen IOmcu liest es IDENTITY erneut vor jedem Schreiben von POWER.
Ein IOmcu, der innerhalb der 1000ms, die das Modul einen Verlust nennt,
in ein Image älter als 4.45 neu startet, beantwortet `PORT_SET` oder
`PORT_CLR` mit BAD_RANGE: das Modul sendet beide nicht wieder, liest
IDENTITY erneut vor seinem nächsten Schreiben von POWER, und ein so
abgelehntes AUS eines Ports geht als PORT_WANT 0 hinaus, alle Ports aus.
Das BAD_RANGE gilt dem Bildschirm als Verlust: ein laufendes SCHIENE EIN
fällt weg, ein PD mini, den der Bildschirm eingeschaltet hat, bleibt
seiner und wird nach der neuen IDENTITY ausgeschaltet (SUPPLY OUTPUT 0),
und das Warten auf den PD mini beurteilt kein SUPPLY, das seitdem nicht
gelesen ist.

Ein AUS geht vor jedem Lesen, wird wiederholt, bis der IOmcu es
bestätigt, und lässt zwischen seinen Schreibvorgängen den
Alles-aus-Schreibvorgängen und CONTROL den Vortritt, die RAIL, PORT_WANT
und SUPPLY selbst ausschalten. Auf ein abgelehntes AUS eines Ports folgt
sofort PORT_WANT 0, alle Ports aus. Ein abgelehntes PORT_WANT 0, RAIL 0
oder SUPPLY OUTPUT 0 hat kein sichereres Schreiben nach sich: das Modul
schaltet das Signal aus und schuldet die Alles-aus-Schreibvorgänge, die eine
Ablehnung als Antwort nehmen. Sonst stoppt ein AUS den
Prüfstand nicht und ändert das Signal nicht. Ein STOP, ein
verlorenes Panel und ein verlorener IOmcu schalten die Schiene über die
Alles-aus-Schreibvorgänge des Moduls aus
([Das Servo Modul](Nodes-de.md#das-servo-modul)), was immer der
Bildschirm zeigt.

## Die Verbindung zum Panel

Das Panel erreicht das Servo Modul über den BLE-Service der Module aus
`protocols/rcnode` ([rcnode](../protocols/rcnode/README.md)). 21
Steuer-Writes gehören der Servorolle; der GATT-Callback (Generic Attribute
Profile) gibt sie sofort an den Task `srv`, neben der Warteschlange des
Modul-Tasks, damit ein STOP nie hinter einem anderen Write wartet
(`node_srv_frame.c`). Das Panel schreibt die ersten vier; SRV_PWREP und
SRV_POWER sind für einen Central, der die Schiene selbst schaltet, etwa
die Android-App ([Schaltvorgänge eines Centrals](#schaltvorgänge-eines-centrals));
das Panel sendet SRV_POWER auch für seine Bildschirme von SERVO MODUL.
SRV_WINREP bis SRV_CMD sind der Kanalstrom und seine Writes
([Der Kanalstrom](#der-kanalstrom)). SRV_TUN trägt Link-Frames zum IOmcu
([Der Seitentunnel](#der-seitentunnel)), SRV_THR einen Gaswert
([Gas eines Centrals](#gas-eines-centrals)), SRV_SUB ein Seitenabo
([Seitenabos](#seitenabos)), SRV_STALL die Regel des Blockierstopps
([Der Blockierstopp](#der-blockierstopp)), die das Panel für TEST auf
SERVO MODUL sendet, SRV_ACCEPT fragt die ANNEHMEN-Karte an
([Die Einschaltkarte](#die-einschaltkarte)), SRV_RUN ist das ARM eines Laufs an
einem Modulport ([Die Laufreigabe](#die-laufreigabe)), und SRV_TRIP setzt
die kritische Grenze eines Ports ([Kritische Grenzen](#kritische-grenzen)).

Ein STOP und ein SAFE gehen vor jedem Write, der vor ihnen kam
(`node_srv_pump.c`). Sie sind Zähler neben der Warteschlange des Tasks `srv`
mit 16 Plätzen, so wie die AUS Bits neben ihr sind; eine volle Warteschlange
verliert keines der drei. Ein ARM, RUN, ACCEPT, Kartenhalten oder EIN, das
vor dem STOP oder dem SAFE kam, wird verworfen: ARM, RUN und Halten bei
einem STOP mit dem Ereignis ARM gescheitert und arm_why 2, das ACCEPT mit
dem Ereignis der Einschaltkarte (0x40), damit sein Central auf keine Karte
wartet, das EIN als REFUSED mit why STOP 2 oder, bei einem SAFE, OFF OWED 4.
Ein EIN, das vor dem Eintreffen des SAFE angenommen wurde, läuft weiter, und
ein Port oder die Schiene, die eingeschaltet sind, bleiben es: ein SAFE
schaltet keines von beiden aus. Ein SETMV, SOURCE, TRIP oder CMD, das beim
Annehmen des STOP wartet, wird wie auf einer gestoppten Verbindung
beurteilt, auch wenn dem STOP ein ARM folgt. Ein ARM, das nach dem STOP kam,
wird nach seinen eigenen Regeln beurteilt ([Die Einschaltkarte](#die-einschaltkarte)).

| Write | Bytes | Das Modul tut |
| --- | --- | --- |
| SRV_KA (0x13), Flags 0 | 2 | ein KEEPALIVE: LINKED aus STANDALONE; der Heartbeat läuft, solange der IOmcu antwortet und die Verbindung angenommen ist |
| SRV_KA, `RCNODE_KA_STOP` (0x01) | 2 | ein KEEPALIVE, das STOP hält: keine Flanke, die Aus-Schreibvorgänge |
| SRV_STOP (0x14) | 1 | STOP, gesetzt; verwirft ARM, RUN, ACCEPT, Kartenhalten und EIN, die vor ihm kamen |
| SRV_ARM (0x15) | 3 | öffnet die Einschaltkarte mit dem 16-Bit-Wert; nur ihr 2s-Halten am Modul schaltet das Signal ein, außer von einem gebundenen Central bei APP MODE ein, das es sofort einschaltet ([Die Einschaltkarte](#die-einschaltkarte)) |
| SRV_SAFE (0x16) | 1 | ARM 0 sofort geschrieben, kein Halten; schließt die Einschaltkarte; verwirft ARM, RUN, ACCEPT, Kartenhalten und EIN, die vor ihm kamen |
| SRV_PWREP (0x17) | 1 | `RCNODE_T_SRV_PW` auf STREAM neben jedem Frame, bis die Verbindung endet |
| SRV_POWER (0x18) | 4 | Byte 1: 1 EIN, 0 AUS; Bytes 2 und 3: 0x8000 die Schiene oder das Bit eines Ports (0x0001 S1 bis 0x0100 S9). Ein AUS wie das AUS des Bildschirms; ein EIN nach den Regeln des EIN am Bildschirm |
| SRV_WINREP (0x19) | 2 | Byte 1: die Periode des Stroms in Schritten von 50ms, 1 oder 2; 0 beendet ihn |
| SRV_KAT (0x1A) | 4 | SRV_KA mit der Uhr des Centrals: Byte 1 die Flags, Bytes 2 und 3 die Uhr in ms, untere 16 Bit |
| SRV_SETMV (0x1B) | 4 | Byte 1: 0x01 das 2s-Halten des Centrals ging voraus; Bytes 2 und 3: der Sollwert der Schiene, 800 bis 8400mV |
| SRV_SOURCE (0x1C) | 4 | Byte 1: OFF 0, PASS-THROUGH 1, BENCH 2; Bytes 2 und 3: die Kanäle, Bit k S<k+1>, 0x0001 bis 0x01FF |
| SRV_PEAKS (0x1D) | 2 | Byte 1: 0x01 die Spitzen des Moduls, 0x02 die PASS_STAT-Zähler des IOmcu |
| SRV_CMD (0x1E) | 19 | 9 Kommandos zu 16 Bit, S1 zuerst: 0 bis 1000 des Wegs des Kanals, 0xFFFF keins |
| SRV_TUN (0x1F) | 6 + 13n, höchstens 240 | der Seitentunnel: bis zu 18 Link-Frames zum IOmcu, ein KEEPALIVE wie SRV_KAT mit denselben Flags und derselben Uhr |
| SRV_THR (0x20) | 6 | Byte 1: seq; Bytes 2 und 3: THROTTLE 0 bis 10000; Bytes 4 und 5: die Gasausgänge, die es treibt, Bit k S<k+1>. CONTROL THROTTLE, solange jünger als 150ms |
| SRV_SUB (0x21) | 6 | Byte 1: Slot 0 bis 3; Byte 2: Seite; Byte 3: Offset; Byte 4: Anzahl 1 bis 32, Offset + Anzahl höchstens 32; Byte 5: Periode in Schritten von 50ms, 1 bis 20, 0 beendet den Slot |
| SRV_STALL (0x22) | 6 | Bytes 1 und 2: die Kanäle, Bit k S<k+1>, 0 beendet die Regel; Bytes 3 und 4: die Schwelle, 1 bis 32767mA; Byte 5: Fenster in Folge, 1 bis 20 |
| SRV_ACCEPT (0x23) | 1 | nimmt die Verbindung eines gekoppelten Panels sofort an, solange APP MODE ein ist, an einem Modul, das SRV_GRANT annimmt; sonst öffnet es die ANNEHMEN-Karte, deren 2s-Halten am Modul sie annimmt. Beendet ein Halten (Latch), schaltet kein Signal und nichts anderes ein |
| SRV_RUN (0x24) | 4 | Byte 1: 1 Beginn, 0 Ende, 2 Beginn unter der Freigabe des Panels, 3 Ende, dem ein Port derselben Reihe folgt; Bytes 2 und 3: der ARM-Wert zum Beginn, 0 bei 0 und 3, bei 2 die Nummer des Laufs. Ein Beginn ohne die Freigabe des Laufs öffnet die RUN-Karte; mit der Freigabe dieses Centrals und dieser Rollen schaltet er das Signal sofort ein; mit einer Nummer schaltet er es unter dieser Freigabe ein oder wird abgelehnt, nie mit einer Karte. Ein Ende beendet die Freigabe |
| SRV_GRANT (0x26) | 18 | Bytes 1 und 2: die Nummer des Laufs, nicht 0; Byte 3: der Port, 1 (S1) bis 9 (S9); Bytes 4 und 5: der ARM-Wert; dann 6 Sollwerte zu 16 Bit, 800 bis 8400mV, 0 für die unbenutzten am Ende. Das 2s-Halten an einem gekoppelten Panel für einen Lauf an einem Port ([Die Freigabe des Panels](#die-freigabe-des-panels)) |
| SRV_WHO (0x27) | 17 | der Name des gekoppelten Panels, 1 bis 16 Zeichen: der Bildschirm nennt das Panel, bis die Verbindung endet |
| SRV_TRIP (0x25) | 4 | Byte 1: der Port, 0 (S1) bis 8 (S9), oder 0xFF nur für den Bericht; Bytes 2 und 3: die kritische Grenze, 0 (der Standard, 4000mA) oder 100 bis 4000mA, 0 mit 0xFF. POWER `CRIT_MA` dieses Ports, und `RCNODE_T_SRV_LIM` auf STREAM bis zum Ende der Verbindung ([Kritische Grenzen](#kritische-grenzen)) |
| LANG (0x06) | 2 | die Sprache des Bildschirms, über den Modul-Task |

Einen anderen Write nimmt das Modul nicht an: ATT-Fehler 0x13.

Alle 100ms sendet das Modul seinen Zustand auf STREAM als
`RCNODE_T_SRV`, 26 Bytes, neben STATUS alle 1000ms:

| Feld | Inhalt |
| --- | --- |
| panel | `STANDALONE` 0, `LINKED` 1, `PANEL LOST` 2, `STOP` 3 |
| arm | `SAFE` 0, `ARM WAIT` 1, `ARM WRITE` 2, `ARMED` 3, `ARM ASK` 4: `SAFE` mit offener Einschaltkarte |
| flags | der Heartbeat läuft; IDENTITY angenommen; der IOmcu verloren; das RAIL ON des Bildschirms läuft; das letzte KEEPALIVE trug STOP; RAIL liest 1; die Verbindung angenommen; 0x0080 die ANNEHMEN-Karte wartet auf ihr Halten; 0x0100 ein THROTTLE ist abgelaufen und seine Null gehalten ([Gas eines Centrals](#gas-eines-centrals)); 0x2000 das Modul nimmt auf dieser Verbindung die Freigabe des Panels an ([Die Freigabe des Panels](#die-freigabe-des-panels)) |
| board, minor | Board (3 oder 4) und Protokoll-Minor aus IDENTITY; 0 vor IDENTITY |
| faults | STATUS FAULTS |
| tripped, fitted, port_on | POWER TRIPPED, FITTED und PORT_ON, Bit k Port k |
| PD mini aus | Bit 14 (0x4000) der Bytes 18 und 19, neben PORT_ON: Der PD mini von Board 3 ist als aus gelesen. Gelöscht, solange er an ist, an sein kann, von einem Port belegt ist, neu verdrahtet wird oder nicht antwortet, und solange SUPPLY nicht gelesen oder der IOmcu verloren ist. Ein Modul mit einem Stand vor diesem Bit setzt es nie, und Board 4 hat keinen PD mini |
| ungelesen | Bit 15 (0x8000) der Bytes 18 und 19, beide Boards: STATUS oder POWER ist seit dem letzten IDENTITY nicht gelesen, oder der IOmcu ist verloren. RAIL, faults, tripped, port_on und rail_mv lesen dann 0, ohne aus zu sein. Ein Modul mit einem Stand vor diesem Bit setzt es nie |
| rail_mv, vin_mv | Board 4: POWER RAIL_V_MV und VIN_MV; Board 3: SUPPLY V_MV und VIN_MV, der PD mini, der die Schiene speist; 0 ungelesen, und bei Board 4 vor Protokoll 4.44 immer 0 |
| events | seit dem letzten Frame: STOP angenommen, KEEPALIVE verloren, Verbindung verloren, IOmcu verloren, ARM gescheitert, ARMED, die Einschaltkarte ohne Halten geschlossen, 0x80 ein Blockierstopp |
| arm_why | Byte 25: warum das letzte Einschalten scheiterte, 0 bis 9 (Tabelle unten); 0, wenn keiner scheiterte |

Die Felder des IOmcu lesen 0, bis IDENTITY angenommen ist. Ein Frame, den
die Warteschlange verwirft, verwirft seine Ereignisse mit; die
Zustandsfelder des nächsten Frames stehen für sie. Die ATT-MTU (Maximum
Transmission Unit) muss 29 oder mehr sein; das Modul fragt 247 an.

Das Modul setzt `arm_why`, wo es das Ereignis ARM gescheitert (0x10)
meldet, und behält den Wert bis zum nächsten ARM-Versuch: ein ARM, ein RUN
oder das Halten auf einer Karte. Ein angenommenes ARM löscht ihn. Ein
Neustart löscht ihn. Ein Modul eines früheren Releases sendet 0, was ein
Central als keinen Grund liest.

| arm_why | Name | Das ARM scheiterte, weil |
| --- | --- | --- |
| 0 | none | seit dem Neustart oder dem letzten Versuch kein ARM scheiterte |
| 1 | NO PANEL | keine BLE-Verbindung, kein KEEPALIVE in den letzten 300ms, oder die Einschaltkarte vor dem Halten weg war |
| 2 | STOP | der letzte KEEPALIVE das STOP-Flag trägt oder ein STOP nach dem ARM kam, bevor das Modul es annahm |
| 3 | NO IOMCU | der IOmcu stumm oder verloren ist oder nicht Platine 3 oder 4 mit Link-Protokoll 4.41 oder höher |
| 4 | ROLES | der ARM-Wert weder alle Rollen noch eine nicht leere Menge aus THROTTLE und SURFACE ist |
| 5 | OFF OWED | die Aus-Schreibvorgänge nicht alle beantwortet sind |
| 6 | BUSY | ein Einschalten wartet oder andere Rollen schon eingeschaltet sind |
| 7 | ARM WAIT | das Einschalten 300ms auf eine vertrauenswürdige Leitung wartete und aufgab |
| 8 | IOMCU NACK | der IOmcu den Arming-Frame ablehnte oder nicht annahm, oder CONTROLs ARM bei Signal EIN ablehnte |
| 9 | NO GRANT | der Lauf eine Freigabe nannte, die beendet ist, nie angenommen wurde oder für einen anderen Port oder eine andere Spannung gilt ([Die Freigabe des Panels](#die-freigabe-des-panels)) |

Die Konsole des Moduls gibt den Grund mit dem Ereignis aus, zum Beispiel
`srv: ARM failed: SAFE, 7 ARM wait timed out`. Ein ARM, das an einem Modul
bei Signal EIN fehlschlägt, ist ein Fehler: Das Panel setzt seinen STOP, und das
Alarmband nennt einen IOmcu, der nicht antwortet oder ablehnt, einen STOP oder
eine Firmware, die den Lauf nicht kennt, zum Beispiel
`MODUL-IOMCU LEHNTE AB: LIES FEHLER UNTER WIRELESS. DRÜCKE STOP, HALTE IHN 2s, DANN NEU EIN`; bei jedem anderen Code zeigt es `MODULSIGNAL GING NICHT AN: ALLES AUS. DRÜCKE STOP, HALTE IHN 2s, DANN SCHALTE NEU EIN`.
Ein ARM, das abgelehnt wird, während die Einschaltkarte wartet, setzt keinen STOP,
und das Band verlangt das nächste, zum Beispiel
`GEHT NICHT AN, IOMCU DES MODULS 300ms OHNE SICHERE LEITUNG: ALLES AUS. SCHALTE NEU EIN`.

### Schaltvorgänge eines Centrals

SRV_POWER schaltet die Schiene und die Ports wie die Tasten des
Bildschirms ([Die Schiene](#die-schiene)): ein AUS beim Write, sofort
fällig und wiederholt, bis der IOmcu es beantwortet; ein EIN einmal, nach
den Regeln des Bildschirms. Ein Central sendet ein EIN erst nach 2s
Halten auf seinem eigenen Bildschirm; das Modul lehnt es ab auf einer
Verbindung ohne ein auf der Einschaltkarte gehaltenes ARM oder ein ARM eines
gebundenen Centrals bei APP MODE ein ([Die Einschaltkarte](#die-einschaltkarte)), ohne KEEPALIVE in
den letzten 300ms, mit gesetztem STOP, ohne IOmcu oder solange die
Aus-Schreibvorgänge ausstehen. Das Ende des EIN eines Centrals zeigt das
Band des Moduls wie das des Bildschirms (`ABGELEHNT: KEIN PANEL` und die
anderen). SRV_POWER schaltet das Signal nicht ein: auf Board 4 braucht RAIL 1
den Heartbeat, der nur auf einer angenommenen Verbindung läuft. Das EIN
eines Centrals braucht ein auf der Einschaltkarte gehaltenes ARM auf der
Verbindung dieses Centrals. `srv ka on` der Konsole nimmt die Verbindung
für den Heartbeat und den Bildschirm an, nie für das EIN eines Centrals,
solange es steht und danach; die Annahme durch die Karte endet mit der
Verbindung des Centrals (`ABGELEHNT: KEIN PANEL`).

Nach SRV_PWREP sendet das Modul `RCNODE_T_SRV_PW`, 24 Bytes, neben jedem
Frame, alle 100ms, bis die Verbindung endet. Das seq von STREAM zählt
beide Pakete.

| Feld | Inhalt |
| --- | --- |
| seq_end | zählt die beendeten EIN und die abgelehnten AUS, die des Bildschirms und eines Centrals gleich; läuft bei 256 über |
| result, why, nack, what | das letzte davon: TAKEN 0, REFUSED 1 (why), NACK 2 (der NACK-Code des IOmcu), NO ANSWER 3, TIMEOUT 4, SUPPLY OFF 5, PORTS OFF 6, ALL OFF 7; why NO PANEL 1, STOP 2, NO IOMCU 3, OFF OWED 4, NO PD MINI 5, PD MINI NOT SET 6, ON UNDER WAY 7; what 0x8000 die Schiene oder das Bit eines Ports, plus 0x4000, wenn der PD-mini-Schritt von Board 3 es beendete |
| want, bec | POWER PORT_WANT und BEC, Bit k Port k |
| set_mv | Board 4 ab Protokoll 4.44: POWER RAIL_MV; Board 3: SUPPLY SET_MV; 0 ungelesen |
| state, reason, check | Board 4 ab Protokoll 4.44: POWER STATE (0 bis 10), REASON und CHECK; Board 3 und Board 4 vor 4.44 (ohne Register 6 bis 12): state 0xFF, reason und check 0 |
| ka_gap_ms | die längste Zeit zwischen zwei KEEPALIVEs in der letzten vollen Sekunde, 0 ohne zwei, höchstens 65535 |

Die Felder des IOmcu lesen 0 und state 0xFF, bis IDENTITY angenommen ist.
Das Paket sagt nicht, wer das beendete EIN verlangt hat: ein Central
erkennt sein eigenes Ende an `what` und daran, dass seq_end nach seinem
Write weiterzählt. Die ATT-MTU muss 27 oder mehr sein.

### Ein AUS am Modul

Einen Ausgang, den `SCHIENE AUS`, `PORT AUS` oder `ALLES AUS` auf dem
Bildschirm des Moduls ausschaltet, schaltet kein Central wieder ein, bis ein
Mensch neu gehalten hat. Das Modul erkennt ein neues Halten an der Zeit: ein
Halten von 2s, das nach dem Druck beginnt, erreicht das Modul frühestens
2000ms danach, über jede Verbindung und von einem Panel jeder Version. Das
Modul wartet 2500ms (`NSG_OFF_MS`): ein Halten, das beim Druck schon lief,
kommt um den Weg über die Verbindung später als 2000ms an. Was vor den 2500ms
ankommt, wird abgelehnt.

Das Panel beendet sein eigenes Halten: Mit dem nächsten Frame des Moduls, der
den Druck zählt (alle 100ms), endet jedes laufende 2s-Halten am Panel ohne
Befehl, ebenso eines, das in den 500ms danach beginnt. Das Band zeigt `Halten beendet: Am Servo Modul wurde AUS gedrückt. Halte neu.`

| Was nach dem Druck ankommt | Ergebnis |
| --- | --- |
| SRV_POWER EIN für den Ausgang innerhalb von 2500ms | abgelehnt, Grund 4 (OFF OWED) |
| dasselbe, solange die Freigabe eines Laufs steht, die des Panels oder die der RUN-Karte | abgelehnt bis zur nächsten Freigabe, gleich wie lange der Lauf weitergeht |
| SRV_GRANT für den Port innerhalb von 2500ms: der nächste Port einer Reihe oder ein Halten, das beim Druck lief | abgelehnt |
| ein WRITE im Tunnel von KST ENTER oder REBOOT, Hitec POWER, ESC wire ENTER oder YGE ENTER, solange der Ausgang eines Programmierports ausgehalten wird | CLOSED 5; CLOSE, LEAVE und ABORT gehen durch |
| SRV_SETMV über dem geltenden Sollwert, solange die Freigabe eines Laufs steht, nach `SCHIENE AUS` oder `ALLES AUS` | abgelehnt, Grund 16 |
| das THROTTLE | geht mit dem Druck auf 0; jedes SRV_THR danach wird als 0 angenommen. Nach dem ARM, der es freigibt, beginnt es mit einem SRV_THR von 0 |

`SCHIENE AUS` und `ALLES AUS` gelten für die Schiene, alle 9 Ports und das
THROTTLE, `PORT AUS` für seinen Port und für ein THROTTLE auf diesem Port. Das
THROTTLE ist wieder frei mit einer am Modul gehaltenen Einschalt- oder RUN-Karte oder
mit dem SRV_ARM eines gebundenen Centrals ab 2500ms nach dem Druck. Auch das Panel
sendet in einem Motorlauf ab dann 0, und das Band zeigt `DER MOTOR BLEIBT BEI 0:
AM SERVO MODUL WURDE AUS GEDRÜCKT. MOTOR AUS, DANN HALTE MOTOR EIN`. Die
Freigabe steht weiter und das Modulsignal bleibt EIN, es entsteht also kein
`STOP GESETZT`. Ein EIN, das auf dem Bildschirm des Moduls gehalten wird, gilt
sofort.

Aktuelle Einschränkungen:

- Ohne die Freigabe eines Laufs kann ein Panel, das die Bits 14 und 15 des Frames nicht liest, mit einem
  VERBINDEN oder einem Einrichten weitermachen und mehr als 2500ms nach dem
  Druck ein EIN verlangen: dieses EIN wird angenommen.
- Mit einem Panel bis Version 0.24.1-rc7 endet ein Halten, das beim Druck lief,
  als Fehler mit STOP, und sein Motor bleibt ohne angezeigten Grund bei 0.
- Ein Panel, das die Bits nicht liest, beendet auch sein Halten nicht. Das Modul lehnt das
  SRV_GRANT dieses Haltens innerhalb von 2500ms ab, und am Panel ist
  `STOP GESETZT`; ein SRV_GRANT, das 1000ms ohne Antwort blieb, wird erneut
  gesendet und kann später ankommen: es wird angenommen.
- Ohne die Freigabe eines Laufs gelten für SRV_SETMV die Regeln wie sonst: ein
  höherer Sollwert schaltet nichts ein.
- Ein ARM oder EIN, das an einem anderen Central in den 500ms nach dem Druck
  gehalten wird, wird einmal abgelehnt oder lässt das THROTTLE bei 0: neu halten.
- Der Frame nennt den Ausgang des Drucks nicht. Das Panel rechnet ihn dem Motor
  zu, wenn die Schiene aus ist, ein Port des Motors binnen 500ms ausgeht oder bei
  einem Gas über 0 vorher schon aus war, oder die Ausgänge des Moduls nicht
  gelesen sind: `PORT AUS` eines anderen Ports stellt den Motor dann auch auf 0.
  Bei Gas 0 und einem Port des Motors, der vor dem Druck aus war, hält das Modul
  0, und das Panel nennt keinen Grund.

### Der Kanalstrom

Nach SRV_WINREP sendet das Servo Modul das letzte Fenster jedes Kanals und
die Zähler der Eingänge auf STREAM, bis die Verbindung endet
(`node_srv_win.c`). Es füllt sie aus den Seiten, die die Abfrage liest:
PASS und SENSE_WIN_A/B alle 50ms, PASS_STAT alle 500ms, POWER alle 10ms
auf Board 4 ab Protokoll 4.44 ([Die gelesenen Seiten](#die-gelesenen-seiten)).
Das seq von STREAM zählt diese Pakete wie die Frames: eine Nummer über
`RCNODE_T_SRV`, `RCNODE_T_SRV_PW`, `RCNODE_T_SRV_WIN` und
`RCNODE_T_SRV_PASS`, vergeben nur für ein Paket, das hinausgeht. Das
Panel zählt eine Lücke darin als verlorenes Paket; STATUS hat sein
eigenes seq.

| Paket | Bytes | Alle | ATT-MTU |
| --- | ---: | --- | ---: |
| `RCNODE_T_SRV_WIN` (0x52) | 124 | 50ms (WINREP 1) oder 100ms (WINREP 2) | 127 oder mehr |
| `RCNODE_T_SRV_PASS` (0x53) | 62 | 500ms, solange der IOmcu PASS_STAT hat | 65 oder mehr |

`RCNODE_T_SRV_WIN`:

| Bytes | Feld | Inhalt |
| --- | --- | --- |
| 0-5 | Header | Typ 0x52, das seq von STREAM, die µs-Uhr des Moduls |
| 6-7 | num | die Nummer des Pakets auf dieser Verbindung, ab 0, modulo 65536: eine beim Central fehlende Nummer ist ein auf Funk verlorenes Paket |
| 8-9 | swin | das Messfenster des IOmcu, SENSE_WIN_A WINDOW |
| 10-11 | active | Bit k: S<k+1> aktiv (PASS-THROUGH, ein gebundener OUTPUTS-Slot oder ein Programmierport mit Funktion) |
| 12 | state | das arm-Feld von `RCNODE_T_SRV`, 0 bis 4 |
| 13 | flags | 0x01 ein Messfenster geschlossen; 0x02 swin wie im letzten Paket; 0x04 der IOmcu hat PASS; 0x08 LAPPED, 0x10 SESSION, 0x20 STALL, 0x40 NO CAPTURE (PASS FLAGS); 0x80 IDENTITY angenommen und der IOmcu nicht verloren |
| 14-15 | ka_ms | die Uhr des letzten SRV_KAT, 0 vor einem |
| 16-17 | ka_age_ms | ms von der Ankunft dieses SRV_KAT bis zu diesem Paket, höchstens 65535 |
| 18-19, 20-21 | lost, glitch | PASS LOST und GLITCH, Bit k Eingang k |
| 22-23, 24-25 | have_i, have_v | Bit k: das Fenster hat Strom-, Spannungswerte |
| 26-29 | src, clip | Bit 0-17: 2 Bit je Kanal, S1 in Bit 0-1: OFF 0, PASS-THROUGH 1, BENCH 2; 0 ohne PASS. Bit 18-26: Bit 18+k, das Fenster von S<k+1> hat einen Stromwert am Ende des Messbereichs (SENSE_WIN CLIP_HI oder CLIP_LO), einen Wert, den mittlere und höchste mA auslassen; gesetzt auch ohne das have_i-Bit, wenn jeder Wert am Ende lag |
| 30 | op_seq | die beendeten Kanal-Writes (SETMV, SOURCE, PEAKS, ein abgelehntes oder gescheitertes CMD, ein Wechsel des Urteils über SRV_THR), läuft bei 256 über |
| 31-33 | op, op_res, op_why | der letzte davon: seine Op; TAKEN 0, REFUSED 1, NACK 2, NO ANSWER 3; bei REFUSED der Grund unten, bei NACK der NACK-Code des IOmcu |
| 34-123 | 9 Kanäle zu 10 Bytes, S1 zuerst | mittlere mA (mit Vorzeichen), höchste mA (mit Vorzeichen), mittlere mV, OUT µs, IN µs des Fensters; 0 ohne Werte, ein Puls 0 für keinen oder verloren |

Board 4 vor Protokoll 4.46 hat kein PASS: Flag 0x04 ist aus, src, lost,
glitch und IN lesen 0, und OUT ist der Puls, auf den der Slot des Kanals
bei Signal EIN kommandiert ist. Jedes Feld des IOmcu liest 0, bis
IDENTITY angenommen ist und solange der IOmcu verloren ist.

`RCNODE_T_SRV_PASS`: Header, PASS_STAT GLITCHES (16 Bit), dann 9 Eingänge
zu 6 Bytes, IN1 zuerst: PERIOD µs, MISSED (höchstens 65535), FRAMES
(modulo 65536).

Die Kanal-Writes und wer sie machen darf. Das Tor ist die EIN-Regel von
SRV_POWER: ein auf der Einschaltkarte des Moduls gehaltenes ARM auf dieser
Bluetooth-LE-Verbindung (`srv ka on` der Konsole zählt nie), ein KEEPALIVE
binnen 300ms ohne STOP, der IOmcu antwortet, kein Aus-Schreibvorgang
offen. Jedes AUS geht ohne das Tor.

| Write | Angenommen | Abgelehnt (op_why) | Write an den IOmcu |
| --- | --- | --- | --- |
| SRV_SETMV, niedriger oder gleich | immer | NO IOMCU 3; NO RAIL 7: nicht Board 4 ab Protokoll 4.44, oder POWER noch nicht gelesen | POWER RAIL_MV |
| SRV_SETMV, höher, Schiene aus | das Tor | der Grund des Tors, 1 bis 4 | POWER RAIL_MV |
| SRV_SETMV, höher, RAIL 1 oder das RAIL ON des Moduls läuft | das Tor und das Halte-Flag in Byte 1 | HOLD 6 | POWER RAIL_MV |
| SRV_SOURCE OFF | immer | NO IOMCU 3; NO PASS 8: keine PASS-Seite oder PASS noch nicht gelesen | PASS SOURCE 0 bis 8, die übrigen Kanäle wie gelesen |
| SRV_SOURCE PASS-THROUGH oder BENCH | das Tor, Signal AUS | der Grund des Tors; ARMED 5: Signal EIN am Modul oder IOmcu | wie SOURCE OFF |
| SRV_PEAKS 0x01 | immer | | keiner: der Bildschirm des Moduls setzt seine Spitzen zurück |
| SRV_PEAKS 0x02 | das Tor, PASS | der Grund des Tors; NO PASS 8 | PASS_STAT RESET 1 |
| SRV_CMD | das Tor; CHAN_CFG und CHAN_CFG_HI gelesen; ein CMD jünger als 150ms, wenn es an der Reihe ist | der Grund des Tors; NO BENCH 9: kein Kanal davon ist SOURCE BENCH mit einem gebundenen Slot, der kein Gas ist; STALE 10 | CHANNELS oder CHANNELS_HI, der erste Kanal des Slots, ein Link-Frame für bis zu 4 benachbarte Register |

Ein abgelehntes SRV_THR bleibt für 3 Pakete die genannte Operation, bei 1
Schritt 150ms. Von den Operationen, die inzwischen enden, wird die letzte
danach genannt, unter dem nächsten op_seq; ein neueres Urteil über SRV_THR
wird sofort genannt, und eine seither genannte Operation beendet die
wartende. Die erste Ablehnung jedes Laufs wird genannt, auch wenn
der Lauf davor mit derselben endete.

Die Gründe des Tors: NO PANEL 1, STOP 2, NO IOMCU 3, OFF OWED 4. Der IOmcu
nimmt SOURCE nur bei Signal AUS: ein SOURCE OFF bei Signal EIN erreicht
ihn und wird dort abgelehnt (op_res NACK, BUSY). Auf einem IOmcu ohne PASS
(Board 4 vor 4.46) nimmt jeder gebundene Kanal, der kein Gas ist, CMD. Das
Modul reiht bis zu 8 SETMV-, SOURCE- und PEAKS-Writes ein und beendet
einen neunten sofort als NO ANSWER; ein CMD ersetzt das vorige und geht
höchstens alle 20ms an den IOmcu. Ein ganz angenommenes CMD zählt nicht in
op_seq. Der IOmcu nimmt die 9 Register von SOURCE in mehr als einem
Link-Frame: ein SOURCE, das mit NACK oder ohne Antwort endet, kann zum Teil
stehen, also wartet das nächste SOURCE, bis PASS wieder gelesen ist, und
baut auf dem auf, was der IOmcu hält. Das Alter eines CMD wird vor jedem
seiner Link-Frames neu geprüft, und nach 150ms geht kein Frame erneut: ein
CMD, das unterwegs 150ms alt wird, sendet keinen weiteren Frame, behält die
schon angenommenen und endet als REFUSED, STALE 10. Ein nicht
geschriebenes CMD lässt das letzte Kommando des IOmcu stehen. Die Writes weichen CONTROL, dem AUS des Bildschirms und den
Aus-Schreibvorgängen wie die Lesevorgänge der Abfrage.

Raten, aus den Paketgrößen berechnet: 124 Bytes x 20/s = 2.480B/s,
`RCNODE_T_SRV_PASS` 124B/s, `RCNODE_T_SRV` 260B/s, STATUS 20B/s; vom
Panel SRV_KAT (4 Bytes x 20/s). Ob der Funk 20 Pakete zu 124 Bytes je
Sekunde trägt (Messung M1 des Plans) und die Umlaufzeit der Uhr von
SRV_KAT (M2) sind auf Hardware nicht gemessen. WINREP 2 halbiert den Strom
auf 10 Pakete je Sekunde.

### Der Seitentunnel

Mit SRV_TUN liest und schreibt ein Central die Seiten des IOmcu durch das
Modul (`node_srv_tun.c`, `node_srv_tunq.c`). Ein Write trägt bis zu 18
Link-Frames; das Modul antwortet auf STREAM mit `RCNODE_T_SRV_TANS`, 9 +
13n Bytes, ein Antwort-Frame je gelaufenem Frame. Das Format steht in
[rcnode](../protocols/rcnode/README.md#the-page-tunnel). Ein SRV_TUN ist
auch ein KEEPALIVE: seine Flags und seine Uhr zählen wie die eines
SRV_KAT, das STOP-Flag eingeschlossen, und das KEEPALIVE wird vor dem
Stapel genommen.

Das Modul hält einen Stapel. Es führt die Frames der Reihe nach aus, je
Runde des Tasks `srv` einen eigenen Austausch auf dem UART, nach den
Kanal-Writes und vor dem nächsten Lesevorgang der Abfrage; CONTROL, das
AUS des Bildschirms und die Aus-Schreibvorgänge laufen zwischen zwei
Frames, und der Write von CONTROL alle 50ms kommt vor dem nächsten Frame,
wenn er fällig ist; ein Stapel verzögert ARM und THROTTLE also nie. Ebenso
der fällige Lesevorgang von STATUS: alle 500ms, alle 50ms, solange ein ARM
auf ein fehlerfreies STATUS wartet, das es binnen seiner 300ms braucht.
Jeder Frame wird geprüft, wenn er an der Reihe ist:

| Frame | Beendet den Stapel als |
| --- | --- |
| nicht ein READ von 1 bis 4 Registern oder ein WRITE von 1 bis 4 (READ_HELD, ein Antwort-Op, ein kaputter Identifier) | REFUSED 1, an seinem Index |
| ein WRITE außerhalb der erlaubten Liste unten | REFUSED 1 |
| ein WRITE, während die EIN-Regel von SRV_POWER das Tor schließt | CLOSED 5 |
| ein READ auf einer Verbindung ohne Halten auf der Karte des Moduls (ARM oder ACCEPT) | CLOSED 5 |
| ein NACK des IOmcu | DONE 0, das NACK die letzte Antwort |
| keine Antwort, oder eine Antwort 1000ms oder mehr nach dem Start des Frames | NO ANSWER 2 |
| der Austausch weicht CONTROL, dem AUS des Bildschirms oder den Aus-Schreibvorgängen | DROPPED 3 |
| jeder Frame beantwortet | DONE 0 |

| Ereignis | Ergebnis |
| --- | --- |
| ein STOP (auch ein zweiter STOP auf einer gestoppten Verbindung), offene Aus-Schreibvorgänge, das Ende der Verbindung | der laufende und ein wartender Stapel enden als DROPPED 3, mit den zuvor beantworteten Frames; der Austausch des laufenden Frames wird vor dem Senden oder Wiederholen aufgegeben, kein Write des Stapels erreicht den IOmcu nach seinem DROPPED |
| ein SRV_TUN mit STOP-Flag | sein STOP hält; der Stapel endet als DROPPED 3, n 0, und keiner seiner Frames läuft |
| ein SRV_TUN, während ein Stapel wartet oder läuft | BUSY 4, n 0; der erste Stapel läuft weiter |

Das Modul führt jeden Frame mit eigenen Austauschnummern aus und antwortet
mit denen des Centrals. Die erlaubte Liste für Writes, ganze Seiten:
OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI, BIND_CFG, BIND_OUT, BIND,
BIND_CFG_HI, BIND_OUT_HI, KST, PROG, HITEC, SENSE_LIMIT, ESC_WIRE,
ESC_DATA, YGE_PROG, YGE_DATA; auf CONTROL nur MOTOR_POLES (Register 2).
Jede andere Seite ist für Writes zu: ARM, THROTTLE und CLEAR auf CONTROL,
PASS, POWER, SUPPLY, CHANNELS, SERVO, PROG_SUPPLY, FAILSAFE, LIMITS, die
Update-Seiten und eine später hinzugefügte Seite, bis sie in die Liste
kommt. Diese prüft das Modul über seine eigenen Writes (SRV_ARM,
SRV_SAFE, SRV_POWER, SRV_SETMV, SRV_SOURCE, SRV_CMD). Lesevorgänge gehen
an der Liste vorbei.

Durchsatz, berechnet und nicht gemessen: ein SRV_TUN mit 18 Frames dauert
1 bis 2 Verbindungsintervalle (30 bis 100ms bei den 30 bis 50ms des
Panels) und etwa 3ms auf dem UART. Eine Antwort mit 18 Frames braucht eine
ATT MTU von 246; bei einer kleineren MTU sendet ein Central (MTU - 12) / 13
Frames.

### Gas eines Centrals

SRV_THR setzt CONTROL THROTTLE am IOmcu des Moduls (`node_srv_thr.c`).
Ein Central sendet eines alle 50ms, solange ein Gasausgang am Modul läuft.
Der IOmcu schreibt einen THROTTLE an jeden Ausgang, dessen Slot ein
Gasausgang ist (DShot, oder ein PWM- oder PPM-Slot, in dessen Bereich
irgendein Kanal die CHAN_CFG ROLE Gas hat: ein PPM-Slot gibt seinen ganzen
Bereich aus) und an jeden DShot-Programmierport; der Write nennt darum die Ausgänge, die der Central meint, und das
Modul nimmt ihn nur, wenn es genau diese sind. Ein Tunnel-WRITE auf eine
Seite der Belegung markiert die fünf Zeilen der Belegung als veraltet,
bevor sein Frame hinausgeht, und fordert sie sofort an; das nächste Lesen
einer Zeile löscht ihre Markierung. Das Modul prüft jedes SRV_THR, wenn
sein Task `srv` es nimmt:

| SRV_THR | Ergebnis (op_why) |
| --- | --- |
| seq gleich dem zuletzt geprüften auf dieser Verbindung | eine Wiederholung: nicht genommen, nicht genannt |
| das Modulsignal nicht EIN, oder EIN ohne das Gas in seinen Rollen | abgelehnt, NOT ARMED 11 |
| die Verbindung dieses Centrals hat kein Halten auf der Karte des Moduls (ARM oder ACCEPT): ein ARM, das `srv ka on` der Konsole über eine Trennung hielt, gehört nicht dem nächsten Central | abgelehnt, NO PANEL 1 |
| die Belegung nicht gelesen (IDENTITY, dann OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI und PROG), oder nach einem Tunnel-WRITE auf OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI, PROG oder eine BIND-Seite nicht neu gelesen, oder die genannten Ausgänge sind nicht genau die Gasausgänge | abgelehnt, NOT THROTTLE 12 |
| ein Wert ungleich 0, solange die Null des Ablaufs gehalten ist | nicht geschrieben, THR AGED 13 |
| ein Wert ungleich 0 vor der ersten 0 seit dem ARM | nicht geschrieben, THR FIRST 15 |
| sonst | genommen; geschrieben mit dem nächsten Write von CONTROL, alle 50ms |

Ein Urteil, das sich vom letzten SRV_THR unterscheidet, nennen die
op-Felder von `RCNODE_T_SRV_WIN` einmal (op 0x20): bei 20 Writes je
Sekunde nennte der Strom sonst nichts anderes. Ein genommenes SRV_THR nach
Ablehnungen heißt TAKEN.

Das erste SRV_THR nach einem ARM zählt nur mit 0; bis dahin ist THROTTLE
0. Ein Central, das seinen Lauf bei 0 beginnt, wie jedes Panel mit dem
Regler auf 0%, sieht keinen Unterschied. Eines, das es nicht tut, darunter
ein älteres Panel, dessen Regler vor dem ersten angekommenen SRV_THR
bewegt wurde, bekommt keinen Motor, bis es eine 0 sendet; ein älteres Panel
zeigt dazu keine Zeile.

Das Alter: CONTROL trägt einen THROTTLE, der jünger als 150ms ist, gezählt ab seiner Ankunft; eine Ankunft bis 100ms nach der Uhr, mit der sie verglichen wird, zählt als Alter 0. Bei
150ms schreibt das Modul 0 und hält die Null, auch wenn das nächste
SRV_THR im selben Durchlauf ankommt (das Alter wird bei seiner Ankunft vor
ihm geprüft): spätere SRV_THR ungleich 0
werden nicht geschrieben, das Flag 0x0100 von `RCNODE_T_SRV` ist gesetzt,
und das Modul behält sein Signal bis zu den 300ms des KEEPALIVE. Ein SRV_THR
von 0 beendet das Halten, und der nächste Wert wird wieder geschrieben;
das nächste angenommene ARM und das Ende der Verbindung beenden es auch,
ein SAFE nicht. Ein Central, der Gas gibt, nimmt das Flag als Fehler und
beendet seinen Lauf. Ohne das Halten schneidet eine Funklücke von 150 bis
299ms den Motor ab, und das nächste SRV_THR stellt das alte Gas in einem
Schritt wieder her. Ein STOP, die Aus-Schreibvorgänge, ein SAFE und das
Halten PANEL LOST schreiben THROTTLE 0 sofort. Das Panel sendet SRV_THR
und SRV_SUB für einen Lauf von MOTOR & ESC an einem Ausgang des Moduls
([Der Motorlauf des Panels](#der-motorlauf-des-panels)); das Modul nimmt
sie von jedem Central, der die Karte hält.

SRV_CMD schreibt nie einen Gasausgang: der CHANNELS-Write des IOmcu
erreichte ihn (sein Bankkanal trägt die Gasrolle), also lässt das Modul
jeden Kanal aus, dessen Slot ein Gasausgang ist, und jeden Ausgang eines
DShot-Programmierports, gleich welche SOURCE
([Der Kanalstrom](#der-kanalstrom)). Gas geht nur über SRV_THR.

### Seitenabos

Mit SRV_SUB liest das Modul einen Bereich einer Seite des IOmcu in einer
Periode und sendet ihn auf STREAM als `RCNODE_T_SRV_PAGE`
(`node_srv_sub.c`, `node_srv_subq.c`): BENCH und SENSE für einen
Motorlauf, ohne jedes Mal über Funk zu lesen. Das Modul hat 4 Slots. Das
Format steht in
[rcnode](../protocols/rcnode/README.md#throttle-and-page-subscriptions).

| Ereignis | Ergebnis |
| --- | --- |
| ein SRV_SUB mit Periode 1 bis 20 auf einer Verbindung mit einem Halten auf der Karte des Moduls (ARM oder ACCEPT) | der Slot läuft: der erste Lesevorgang sofort, dann einer je Periode |
| dasselbe auf einer Verbindung ohne solches Halten | REFUSED 2, why NO PANEL 1; der Slot läuft nicht |
| ein SRV_SUB mit Periode 0 | der Slot endet: ENDED 1 |
| ein beantworteter Lesevorgang | DATA 0 mit den Registern, age_ms 0 |
| ein Lesevorgang, den der IOmcu ablehnt (BAD_PAGE, BAD_RANGE) | NACK 3 mit seinem Code; der Slot endet |
| ein Lesevorgang ohne Antwort oder zurückgestellt | die letzten Register erneut, age_ms ab ihrer Antwort; vor der ersten Antwort nichts |
| das Ende der Verbindung | jeder Slot endet |

Ein SRV_SUB für einen laufenden Slot ersetzt ihn. Die Lesevorgänge gehen
einer je Runde des Tasks `srv`, nach dem Frame des Seitentunnels, der am
längsten überfällige Slot zuerst, und weichen CONTROL, dem AUS des
Bildschirms und den Aus-Schreibvorgängen wie die Lesevorgänge der
Abfrage. Nach einem Lesevorgang nimmt eine fällige Zeile der regulären
Abfrage die nächste Runde: ein Slot, dessen Lesevorgang nach 1000ms
abläuft, ist sofort wieder fällig und hielte sonst POWER, die Telemetrie
und die Zeilen der Belegung zurück. Ein Central nimmt eine Seite nach 2 Perioden und 100ms als
veraltet (`rcnode_page_stale_ms()`): 200ms bei Periode 1, 2100ms bei
Periode 20.

Last, berechnet und nicht gemessen: BENCH (13 Register) und SENSE (14)
bei 50ms fügen 40 Lesevorgänge je Sekunde auf dem UART hinzu, etwa 70
Link-Frames je Sekunde neben denen der Abfrage
([Die gelesenen Seiten](#die-gelesenen-seiten)).

### Der Blockierstopp

SRV_STALL setzt eine Regel, die das Modul dort prüft, wo die Messfenster
ankommen, alle 50ms (`node_srv_stall.c`, `node_srv_stallq.c`): kein
Fenster geht vor der Prüfung über Funk.

| Ereignis | Ergebnis |
| --- | --- |
| ein SRV_STALL mit Kanälen auf einer Verbindung mit einem Halten auf der Karte des Moduls (ARM oder ACCEPT) | die Regel steht, jeder Zähler bei 0; op-Felder TAKEN, why 0 |
| dasselbe auf einer Verbindung ohne solches Halten | abgelehnt, NO PANEL 1; keine Regel |
| ein SRV_STALL mit Kanälen 0 | die Regel endet, auch auf einer Verbindung ohne das Halten |
| ein neues Fenster auf der eigenen Seite des Kanals (S1 bis S6 SENSE_WIN_A, S7 bis S9 SENSE_WIN_B, jede Seite mit eigener Fensternummer): ein Kanal der Regel mit Strommessungen und einem Mittel auf oder über der Schwelle | sein Zähler steigt um 1 |
| ein neues Fenster auf seiner Seite: unter der Schwelle oder ohne Strommessungen | sein Zähler beginnt wieder bei 0 |
| ein Zähler erreicht die verlangten Fenster | ein Blockierstopp: STOP gesetzt, jeder Ausgang aus (die Aus-Schreibvorgänge, auf einer schon gestoppten Verbindung erneut fällig), Ereignis 0x80, op-Felder op 0x22, TAKEN, why der Kanal 1 (S1) bis 9 (S9); eine offene ARM- oder ANNEHMEN-Karte schließt wie bei jedem STOP; die Regel endet |
| Fenster, die die Abfrage zwischen zwei gelesenen nicht las, eine Seite erneut mit derselben Nummer gelesen | zählen nicht und brechen keinen Zähler |
| eine neue IDENTITY | jeder Zähler bei 0 |
| das Ende der Verbindung | die Regel endet |

1 Fenster zu 50ms ist der kürzeste Blockierstopp, 20 Fenster (1000ms) der
längste. Der STOP hält wie jeder STOP: das nächste ARM oder ACCEPT
braucht die Karte des Moduls, oder ein ARM eines gebundenen Centrals bei
APP MODE ein. Das Panel sendet SRV_STALL für den TEST von SERVO MODUL
und für LIMIT RUN und RUDER AUTO an einem Modulport.

### Die Standardquelle auf Board 4

Board 4, das Servo Modul(9x), startet mit jedem freien Kanal in PASS-THROUGH: der
Empfänger treibt die Servos, sobald die Bank für ihre Rolle eingeschaltet ist,
ohne Panel und ohne App. Der IOmcu setzt das bei seinem Start
([Link: Die Pages PASS und PASS_STAT](Link-de.md#die-pages-pass-und-pass_stat)),
und das Modul stellt es wieder her, solange kein Central es verbunden
hält (`node_srv_chan.c`):

| Ereignis | Quelle |
| --- | --- |
| der Start des IOmcu (ab 4.49) | PASS-THROUGH auf jedem Kanal, dessen Ausgangspin kein gespeicherter OUTPUTS-Slot und kein Programmierport hält; BENCH auf den übrigen; ohne den Capture überall BENCH |
| ein SRV_SOURCE eines Centrals, der Tipp auf die PORT-Zeile des Panels oder die Quellenliste von SERVO MODUL, bei Signal AUS | wie geschrieben, solange dieses Central das Modul verbunden hält |
| das Ende der Verbindung, PANEL LOST, ein STOP, oder der Start des Moduls ohne Central | sobald das Modulsignal AUS ist, PASS gelesen ist und der IOmcu antwortet: jeder Kanal, der BENCH liest, zurück auf PASS-THROUGH, ein Register je Schreiben; ein Kanal, dessen Pin ein Slot oder ein Port hält, wird allein abgelehnt und bleibt BENCH; OFF bleibt OFF; ein Schreiben ohne Antwort wird alle 500ms wiederholt, bis es angenommen oder abgelehnt ist oder ein Central sich verbindet |
| Board 3 | BENCH beim Start; das Modul schreibt nichts zurück |

Jede Sicherheitsregel gilt weiter. Die Bank ist bei jedem Start ohne Signal, und
nichts treibt vor einem ARM. Das Pad eines PASS-THROUGH-Kanals gehört dem
Empfänger nur, solange die Bank für die Rolle dieses Kanals eingeschaltet ist;
bei Signal AUS ist es low. STOP, ein Fehler, der Link-Failsafe und PANEL
LOST schalten die Bank aus und nehmen jedes Pad weg. Nichts davon wird
über einen Neustart der Versorgung gehalten.

Ein PASS-THROUGH-Kanal hält seinen Ausgangspin. Ein OUTPUTS-Schreiben, das
einen Slot daran bindet, wird wie für einen reservierten Pin abgelehnt,
also braucht ein Servolauf an einem Modulport zuerst BENCH: LIVE, SWEEP,
RUDER, LIMIT RUN und RUDER AUTO von SERVO lehnen das Einschalten mit `MODUL S<k>: QUELLE
IST NICHT BENCH` in der Zeile der Karte BEREIT ab, bis ein Tipp auf die
PORT-Zeile BENCH verlangt. TEST von SERVO MODUL verlangt BENCH für seine
Kanäle selbst. MOTOR & ESC an einem Modulport braucht einen Gas-Slot am
Port, und ein Kanal mit gespeichertem Slot startet in BENCH.

### Kritische Grenzen

SRV_TRIP setzt die kritische Grenze eines Ports: das Critical-Register des
INA3221 dieses Ports, dessen Alarm CRIT_N auf low zieht und den Wandler
der Schiene in Hardware abschaltet, ohne Firmware ([Link: POWER auf Board
4](Link-de.md#power-auf-board-4), Register `CRIT_MA`). Nur Board 4 ab
Protokoll 4.49. Der Bereich ist 100mA bis 4000mA, 0 für den Standard
4000mA. Das Bauteil vergleicht in Schritten von 40µV über dem 20mΩ-Shunt
des Ports, 2mA je Schritt, also sind 100mA 50 Schritte und ein Schritt 2%
der niedrigsten Grenze. Eine Wandlung aller 9 Ports dauert 840µs (3
Kanäle, je 140µs für Shunt und Bus, ohne Mittelung; berechnet, nicht
gemessen). Das Panel setzt keine Grenze; SERVO MODUL zeigt die jedes Ports.

| Write | Angenommen | Abgelehnt (op_why) | Write an den IOmcu |
| --- | --- | --- | --- |
| SRV_TRIP, eine Grenze ungleich 0 auf oder unter der geltenden | immer | NO IOMCU 3; NO CRIT 14: nicht Board 4 ab Protokoll 4.49, oder POWER noch nicht gelesen | POWER `CRIT_MA` k |
| SRV_TRIP, jede andere Änderung: höher, 0 (zurück auf 4000mA), oder die geltende Grenze nicht bestätigt (noch nicht gelesen, ihr letztes Lesen fehlgeschlagen, ein Schreiben ohne TAKEN, eine neue IDENTITY) | das Tor | der Grund des Tors, 1 bis 4; NO CRIT 14 | POWER `CRIT_MA` k |
| SRV_TRIP mit Port 0xFF | immer, nur Grenze 0 | | keiner: nur der Bericht |

Die op-Felder melden es als op 0x25. Der IOmcu nimmt den Wert in jedem
Zustand der Bank. Solange die Schiene läuft, schreibt der Controller eine
geänderte Grenze in seinen nächsten Schritten in das Bauteil, einen Port
je Millisekunde; sonst beim nächsten Start mit denen aller Ports. Eine
Grenze unter dem Strom des Ports löst sofort aus.

Was eine Auslösung tut, bleibt: CRIT_N low stoppt die Schiene (`REASON`
CRIT 5), das Register TRIPPED von POWER hält das Bit des Ports und Bit 9 bis zum nächsten
RAIL 1 von POWER, die Bank schaltet aus, mit gesetztem Arm-Latch bis zu einem
CLEAR, und der Frame des Moduls und das Panel nennen den Port (`CRIT
S4`). Die Grenzen werden nicht gespeichert: jeder Start des IOmcu setzt
4000mA an jedem Port. Sie zu speichern bräuchte eine neue Satzversion des
Ausgangsspeichers, die jedes ältere IOmcu-Image als keinen Satz liest; ein
Wechsel zurück auf ein älteres Image verlöre also jede gespeicherte
Zuordnung. Ein Central setzt seine Grenzen nach dem Verbinden aus dem
Bericht unten wieder.

Ab dem ersten SRV_TRIP auf einer Verbindung, auch einem nur für den
Bericht, sendet das Modul `RCNODE_T_SRV_LIM` auf STREAM alle 500ms bis zum
Ende der Verbindung, und nach jedem Schreiben sofort einmal. Vor jedem
liest es POWER `CRIT_MA`. Das Panel fragt es einmal je Verbindung an,
nach SRV_PWREP.

| Byte | Feld |
| --- | --- |
| 0-5 | Kopf, Typ 0x56 |
| 6 | Flags: 0x01 `limit_ma` gelesen, 0x02 `rail_ma` gelesen, 0x04 `trip` gelesen |
| 7 | 0 |
| 8-9 | `rail_ma`: die Strombegrenzung des Wandlers, POWER `RAIL_MA`, mA |
| 10-11 | `trip`: Bits 0 bis 9 des POWER-Registers TRIPPED, Bit k der kritische Alarm von Port k, Bit 9 CRIT_N low |
| 12-29 | `limit_ma` S1 bis S9, je 2 Bytes, mA, 100 bis 4000 |

30 Bytes; die ATT-MTU muss 33 oder mehr sein. Die Grenze eines Ports, die
das Modul nicht bestätigt hat, liest sich 0. Ein Feld mit gelöschtem
Flag liest sich 0: Board 3, ein IOmcu vor 4.49, oder noch nicht gelesen.
Eine App, die vor dem Paket gebaut ist, fragt nie danach.

SENSE_LIMIT, der einstellbare Alarm je Kanal, ist eine eigene Einstellung:
die LIMIT-Zeilen von SETUP > SENSORS des Panels schreiben ihn über den
Seitentunnel, und auf Board 4 schaltet er am IOmcu nichts
([Link: SENSE_LIMIT](LinkSensors-de.md#sense_limit)).

Die eigene Strombegrenzung der Schiene, `rail_ma`, ist keine Einstellung:
der IOmcu setzt das IOUT_LIMIT des Wandlers aus dem PD-Vertrag
([Link: POWER auf Board 4](Link-de.md#power-auf-board-4)), und die App
liest es hier. Die Spannung der Schiene stellt die App mit SRV_SETMV.

### Die Einschaltkarte

![Die Einschaltkarte, 1,2s gehalten, die Schiene ein](img/de/node-srv-ask.png)

Ein ARM über Bluetooth LE von einer Verbindung ohne Bond, oder bei APP
MODE aus, schaltet allein kein Signal ein (`node_srv_ask.c`). Es öffnet die Einschaltkarte über den ganzen Bildschirm
unter dem Band: `EINSCHALTEN?`, die Adresse des schreibenden Centrals, was
es einschaltet (`ALLE SIGNALE GEHEN AN` für `LINK_ARM_ALL`, 0x0001),
`2s HALTEN: SIGNAL EIN` mit dem Balken des Haltens und die verbleibenden
Sekunden. 2s Halten auf der Taste `2s HALTEN: SIGNAL EIN` gibt das ARM an die
Regeln weiter; deren Prüfungen folgen wie zuvor. Eine Berührung anderswo
auf der Karte bewirkt nichts.

| Ereignis, während die Karte steht | Ergebnis |
| --- | --- |
| 2s Halten auf `2s HALTEN: SIGNAL EIN` | die Karte schließt; das ARM geht an die Regeln, die beim Annehmen die Verbindung annehmen |
| ein Druck auf `2s HALTEN: SIGNAL EIN`, der vor 2s endet oder sich bewegt | die Karte schließt |
| 10s ohne Halten | die Karte schließt |
| die Verbindung endet, oder 300ms kein KEEPALIVE | die Karte schließt |
| STOP, oder ein KEEPALIVE mit STOP-Flag | die Karte schließt; der STOP hält wie immer |
| ein Ausschalten vom Panel (SRV_SAFE) | die Karte schließt |
| ein weiteres ARM | dieselben Rollen vom selben Central: ihre 10s beginnen neu, ein laufendes Halten bleibt; andere Rollen oder ein anderes Central: eine neue Karte, ein laufendes Halten bestätigt nichts |
| der Druck auf `SCHIENE AUS` (Schiene ein) | RAIL 0 sofort; die Karte bleibt |

Ein Halten bestätigt nur die Karte, auf der es begann: eine Karte, die
während des Drucks schloss und neu öffnete, schaltet kein Signal ein. Der
Frame liest `ARM ASK`, solange die Karte steht, und ein Schließen ohne
Halten sendet das Ereignis der Einschaltkarte.

SRV_ACCEPT eines gebundenen Centrals wird bei APP MODE ein ohne Karte angenommen
(`nsg_accept()`): die Verbindung ist angenommen, und STOP oder PANEL LOST endet,
mit den Prüfungen des Haltens auf der Karte. Es wartet bis zu 2000ms auf den
IOmcu oder die Aus-Schreibvorgänge. Es schreibt kein ARM und schaltet nichts ein;
jede Freigabe davor ist beendet. Eine so oder durch ein ARM ohne Karte
angenommene Verbindung ist nur angenommen, solange APP MODE ein und die
Verbindung ein Bond ist: endet eines davon, endet das Annehmen sofort, ein Lauf
mit ihm, das Signal und alle Ausgänge aus. Das braucht Platine 4 mit IOmcu-Protokoll
4.44 oder neuer (Flag 0x2000).

In jedem anderen Fall öffnet SRV_ACCEPT dieselbe Karte als ANNEHMEN-Karte: `PANEL ANNEHMEN`,
die Adresse des Centrals, `SCHALTET NICHTS EIN` und `2s HALTEN:
ANNEHMEN`. Sie schließt wie die Einschaltkarte. Ihr 2s-Halten nimmt die
Verbindung an und beendet STOP oder PANEL LOST; es wird
abgelehnt, solange das letzte KEEPALIVE STOP trägt, solange
Aus-Schreibvorgänge offen sind, ohne IOmcu oder ohne KEEPALIVE in den
letzten 300ms. Es schreibt kein ARM: das Modulsignal bleibt AUS, und der
Heartbeat läuft. Eine Anfrage zum Einschalten ersetzt eine offene ANNEHMEN-Karte
durch eine neue Karte und umgekehrt, also bestätigt ein auf der einen
begonnenes Halten nichts auf der anderen. Solange die ANNEHMEN-Karte
wartet, liest das arm-Feld des Frames `SAFE`, und Flag 0x0080 ist gesetzt.

Ein gebundenes Central schaltet bei APP MODE ein ohne die Karte das Signal ein
(`nsg_arm()`, `node_srv_grant.c`). Das Modul beurteilt den Bond aus
seinem eigenen Verbindungszustand, auf der Verbindung, auf der der Write
kam, beim Write und erneut, wenn das ARM angenommen wird: verschlüsselt,
authentifiziert (Numeric Comparison), die Schlüssel gespeichert und ein
16-Byte-Schlüssel (`nbd_bonded()`). Kein Feld, das das Central sendet,
zählt.

| Die schreibende Verbindung | APP MODE | Ergebnis |
| --- | --- | --- |
| ein Bond | ein | das ARM geht sofort an die Regeln, mit allen ihren Prüfungen; eine offene Karte schließt |
| ein Bond | aus | die Einschaltkarte öffnet |
| verschlüsselt ohne gespeicherte Schlüssel, ohne MITM-Schutz, mit einem Schlüssel unter 16 Bytes, oder unverschlüsselt | ein oder aus | die Einschaltkarte öffnet |

Die Prüfungen der Regeln sind die des Haltens auf der Karte: ein
KEEPALIVE in den letzten 300ms, kein STOP-Flag auf dem letzten
KEEPALIVE, der IOmcu angenommen und antwortend, die Aus-Schreibvorgänge
beantwortet. Ein abgelehntes ARM öffnet keine Karte: der nächste Frame
trägt das Ereignis ARM gescheitert (0x10) mit dem Grund in arm_why, und
arm bleibt `SAFE`. Ein
angenommenes ARM zählt überall auf dieser Seite wie ein auf der Karte
gehaltenes ARM: es nimmt die Verbindung an, beendet STOP oder
PANEL LOST und lässt EIN, Lesen, Abos und die Blockierregel des Centrals
durch. Ein KEEPALIVE beendet nie ein Halten: nach jedem STOP schaltet das
gebundene Central mit seinem eigenen SRV_ARM wieder ein, das die App
erst nach 2s Halten auf ihrem eigenen Bildschirm sendet. Die Flags 0x0200
(gebunden) und 0x0400 (APP MODE) des Frames sagen einem Central, welchen
der beiden Wege sein ARM nimmt.

Das Modul kann das Panel nicht von einem Telefon unterscheiden: beide
senden SRV_ARM. Bei APP MODE ein schaltet auch MODULSIGNAL EIN des Panels
auf einer gebundenen Verbindung ohne die Karte das Signal ein.

Eine Verbindung ist angenommen, sobald auf ihr ein auf der Karte
gehaltenes ARM oder ACCEPT angenommen ist, ein ARM oder ACCEPT eines
gebundenen Centrals bei APP MODE ein, oder solange `srv ka on` an der Konsole
steht. Bis dahin machen ihre KEEPALIVEs das Modul LINKED, aber der
Heartbeat bleibt aus und der Bildschirm lehnt jedes EIN ab. Eine Trennung
beendet das Annehmen. [Signaturen der Releases](ReleaseSignatures-de.md) nennt, was ein
unbekanntes Central in Reichweite kann und was nicht.

### Die Laufreigabe

Ein LIMIT RUN oder RUDER AUTO an einem Modulport geht für jede Sitzung des
Servoprogrammierers auf Signal AUS und danach wieder auf Signal EIN. Das Panel sendet
jedes dieser ARMs als SRV_RUN-Beginn (`node_srv_grant.c`). Unter der
[Freigabe des Panels](#die-freigabe-des-panels) öffnet sich keine Karte. Ohne sie
öffnet das erste die RUN-Karte: die Einschaltkarte mit
dem Titel `LAUF EINSCHALTEN?`. Ihr 2s-Halten schaltet das Signal ein wie das
der Einschaltkarte und gibt den Lauf für dieses Central und diese Rollen frei. Die
späteren ARMs des Laufs brauchen keine Karte.

| Ereignis | Ergebnis |
| --- | --- |
| SRV_RUN-Beginn ohne Freigabe | die RUN-Karte öffnet sich; ihr Halten schaltet das Signal ein und gibt den Lauf frei |
| SRV_RUN-Beginn mit der Freigabe, gleiches Central und gleiche Rollen | das ARM geht sofort an die Regeln, mit jeder Prüfung eines ARM; eine Ablehnung beendet die Freigabe |
| SRV_RUN-Beginn von einem anderen Central oder mit anderen Rollen | die Freigabe endet; die RUN-Karte öffnet sich |
| SRV_RUN-Ende (Ende des Laufs, Bildschirm verlassen) | die Freigabe endet |
| SRV_SAFE | ARM 0 sofort; die Freigabe bleibt |
| SRV_ARM oder SRV_ACCEPT | die Freigabe endet; die Karte öffnet sich wie immer, oder SRV_ARM eines gebundenen Centrals bei APP MODE ein schaltet das Signal sofort ein |
| STOP, ein KEEPALIVE mit STOP-Flag, ein Blockierstopp | die Freigabe endet |
| PANEL LOST, Ende der Verbindung | die Freigabe endet |
| der IOmcu 1000ms still | die Freigabe endet |
| Signal AUS für 30000ms | die Freigabe endet; der nächste SRV_RUN-Beginn öffnet die Karte |

Jedes Halten (Latch) beendet die Freigabe zuerst: ein ARM nach einem STOP
oder PANEL LOST braucht das Halten auf der Karte, oder SRV_ARM eines
gebundenen Centrals bei APP MODE ein ([Die Einschaltkarte](#die-einschaltkarte)). Die Freigabe
schaltet selbst kein Signal ein und wird nie in den Flash geschrieben: ein
Neustart des Moduls beendet sie. Das Panel sendet SRV_RUN nur vom
Ablauf EIN + START eines LIMIT RUN oder RUDER AUTO bis zum Ende des
Laufs; jedes andere ARM ist SRV_ARM. Ein Modul ohne SRV_RUN beantwortet
es mit ATT-Fehler 0x13, und das Warten des Panels auf Signal EIN endet nach
11000ms.

### Die Freigabe des Panels

Eine Serie eines Flugzeugs an einem Servo Modul(9x) startet allein mit dem 2s-Halten am
Panel, ebenso ein LIMIT RUN oder RUDER AUTO vom Bildschirm SERVO. Das Panel sendet SRV_GRANT, sobald sein Halten vollständig ist, vor der
Spannung, der Schiene, dem Port und dem Einschalten dieses Laufs. Das Modul nimmt es nur
als Ganzes an:

- die Verbindung ist beim Write und beim Annehmen ein Bond, und APP MODE ist
  ein;
- die Verbindung ist angenommen, kein STOP und kein PANEL LOST ist gesetzt, das
  letzte KEEPALIVE trägt kein STOP, das Modulsignal ist AUS, der IOmcu antwortet und
  kein Aus-Schreibvorgang ist offen;
- die Nummer des Laufs ist auf dieser Verbindung höher als die letzte, 1 nach 65535, und
  auf einer neuen Verbindung nicht die letzte;
- das Modul nimmt jeden Sollwert nach seinen eigenen Grenzen an, wie bei einem
  Halten auf seinem eigenen Bildschirm (Platine 4, IOmcu-Protokoll 4.44 oder
  neuer).

Flag 0x2000 (`RCNODE_SF_RUN_FREE`) im Frame des Moduls sagt, dass das Modul es
auf dieser Verbindung annimmt. Für diese Freigabe öffnet sich keine Karte.
Solange sie steht:

| Ereignis | Ergebnis |
| --- | --- |
| SRV_RUN 2 mit der Nummer des Laufs | das ARM geht an die Regeln, mit jeder Prüfung eines ARM. Abgelehnt, wenn ein anderer Port ein ist oder der geltende Sollwert über dem höchsten der Freigabe liegt; eine Ablehnung beendet die Freigabe |
| SRV_POWER EIN für einen anderen Port oder für die Schiene bei höherem Sollwert | abgelehnt, Grund 8 |
| SRV_SETMV über dem geltenden Sollwert | nur für einen Sollwert der Freigabe angenommen, sonst abgelehnt, Grund 16. Ein niedrigerer wird immer angenommen, ebenso jedes AUS |
| SRV_GRANT erneut mit denselben Bytes | das Wort des Laufs: seine 30000ms beginnen neu |
| SRV_GRANT, das unter derselben Nummer abweicht, oder jedes andere bei Signal EIN | abgelehnt; die Freigabe endet |
| 30000ms kein Wort des Laufs, bei Signal AUS oder EIN | die Freigabe endet |
| `SCHIENE AUS`, `PORT AUS` oder `ALLES AUS` auf dem Schirm des Moduls gedrückt | der Ausgang geht sofort aus; das Panel beendet den Lauf, das Einrichten oder die Reihe mit dem nächsten Frame des Moduls (alle 100ms) und damit die Freigabe. Kein `STOP GESETZT` entsteht dabei, und der nächste Port braucht ein neues Halten. Ein EIN, das vom Panel schon unterwegs ist, wird abgelehnt ([Ein AUS am Modul](#ein-aus-am-modul)) |
| APP MODE aus oder der Bond weg | die Freigabe endet |
| das Ende des Laufs, SRV_ARM, SRV_ACCEPT, STOP auf einer der beiden Seiten, PANEL LOST, Ende der Verbindung, der IOmcu 1000ms still | die Freigabe endet |

SRV_SAFE allein lässt die Freigabe stehen: ein Lauf geht für jede Sitzung des
Servoprogrammierers auf Signal AUS, mit einer Frage an die Person bis zu mehreren
Minuten. Ein Ausschalten durch eine Person beendet den Lauf am Panel, und das Ende des
Laufs beendet die Freigabe. Eine Freigabe, die bei Signal EIN, durch das fehlende
Wort, durch eine Ablehnung oder durch APP MODE endet, schaltet alle Ausgänge
aus, ebenso eine, deren Wort bei Signal AUS fehlt.

Nach einer Freigabe, die vor dem Ende ihres Laufs endete, oder einem abgelehnten
SRV_GRANT nimmt das Modul auf dieser Verbindung vom Panel kein EIN, keinen höheren
Sollwert und kein THROTTLE an: Grund 8 bei einem EIN, Grund 16 bei den beiden anderen.
Ein STOP, ein Blockierstopp oder PANEL LOST bewirkt dasselbe auf einer Verbindung, die
eine Freigabe hatte. Die nächste
Freigabe, ein angenommenes SRV_ARM oder ein Halten auf einer Karte des Moduls beendet
das, SRV_ACCEPT nicht. Ein AUS und ein niedrigerer Sollwert werden immer angenommen.

Die Ablehnung hindert ein EIN von vor dem STOP, oder eines, das ein Lauf wiederholt,
wieder einzuschalten. Das eigene Halten einer Person ist an einer Nummer zu erkennen:
Auf einer Verbindung, die eine Freigabe hatte, sendet das vollständige 2s-Halten von
`SCHIENE EIN`, vom EIN eines Ports, vom EIN der aktiven Ports, von einem höheren
Sollwert bei Schiene ein oder von START auf SERVO MODUL > TEST für dessen ersten Sollwert
SRV_GRANT mit der nächsten Nummer und dem geltenden Sollwert, dann SRV_RUN 0, dann das
EIN oder den Sollwert (`srv_node_held()`). Das Modul prüft dieses SRV_GRANT wie das eines Laufs. Es beendet
die Ablehnung also nur auf einer gebundenen Verbindung bei APP MODE ein, angenommen,
ohne gesetzten STOP oder PANEL LOST und bei Signal AUS. Es schaltet kein Signal ein, und keine
Freigabe bleibt danach stehen. Bei einem STOP, SAFE, dem AUS oder
einer Abschaltung der Schiene verwirft das Panel es mit dem EIN. Nach
einem Lauf, der mit STOP endete, ist der Weg zurück also `SCHIENE EIN`, das EIN des
Ports, dann START. Die Ablehnung ist dann für jedes EIN, jeden Sollwert und
jedes THROTTLE vorbei. Ein EIN ohne solche Nummer wird wie zuvor abgelehnt.

Bei Schiene aus ist `+0.1` ein Tippen und trägt keine Nummer. Nach einem STOP lehnt das
Modul diesen höheren Sollwert ab, Grund 16, bis `SCHIENE EIN` gehalten wurde: Die Schiene
kommt mit dem Sollwert von vor dem STOP, und der höhere folgt mit seinem eigenen Halten.

Ein SRV_RUN 0, dessen Zeit abläuft oder das scheitert, geht erneut, nach 20ms wenn es
scheiterte, vor jeder späteren Freigabe, jedem ARM, EIN oder Sollwert. Es trägt keine
Nummer: Allein diese Reihenfolge hält es davon ab, eine spätere Freigabe zu beenden.

Ein ARM des Laufs ohne seine Freigabe wird mit arm_why 9 abgelehnt; das
Panel beendet den Lauf und zeigt `DAS SERVO MODUL HÄLT DEN START DIESES LAUFS NICHT MEHR: ALLES AUS. HALTE START NEU`.

Das Panel sendet das Wort alle 5000ms, aus dem Schritt des Laufs selbst: ein
Lauf, der hängt, sendet keines. Ein Stopp, das Ende der Verbindung oder des
Bonds am Panel beendet die Nummer endgültig, auch auf der nächsten Verbindung.
Die Freigabe steht nur im RAM des Moduls, also beendet sie ein Neustart auf
jeder der beiden Seiten. In einer Reihe von ZUR MITTE hat jeder Port seine eigene
Freigabe, alle unter dem einen Halten für die Reihe. Das SRV_RUN-Ende eines Ports
trägt 3, solange die Reihe steht, und 0 an ihrem Ende.

| Modul | Panel | Halten |
| --- | --- | --- |
| nimmt SRV_GRANT an | sendet es | nur am Panel |
| nimmt SRV_GRANT an, aber nicht in dem Zustand, in dem das Halten auf SERVO es findet (unten) | sendet keines | am Panel, dann `LAUF EINSCHALTEN?` am Modul; das Panel sagt es vor dem Halten |
| nimmt SRV_GRANT an | älter | am Panel, dann `LAUF EINSCHALTEN?` am Modul |
| älter, oder Platine 3 | sendet es | am Panel, dann `LAUF EINSCHALTEN?` am Modul; das Panel sagt es vor dem Halten |

Eine Serie richtet das Modul unter ihrer Freigabe ein. SERVO nimmt Schiene und
Ports, wie eine Person sie gelassen hat. Es sendet deshalb nur dann eine Freigabe,
wenn kein anderer Port ein ist und der Sollwert gelesen ist und bei 4.90 bis 5.10V
liegt. Die Freigabe nennt 5.00V und diesen Sollwert. Sonst würde
das Modul das ARM des Laufs ablehnen, und die RUN-Karte fragt. Die Zeile SIGNAL der
READY-Karte zeigt dann `2s HIER, 2s AM MODUL` statt `START SCHALTET EIN`. Ist das
Modulsignal EIN, wird START abgelehnt, und keine Karte öffnet sich. TEST an
einem Modulport sendet keine Freigabe: Sein ARM ist SRV_ARM, das ein gebundenes
Panel bei APP MODE ein ohne Karte bekommt. Das Modul kann ein gekoppeltes Telefon nicht von einem
gekoppelten Panel unterscheiden: beide haben einen Bond. Die Handy-App sendet
kein SRV_GRANT.

Solange ein Lauf unter seiner Freigabe steht, deckt die RUN-Seite jede Seite des
Bildschirms am Modul zu. Sie kommt mit dem ersten EIN oder ARM unter der Freigabe,
bevor dieser Ausgang ein ist, und spätestens 500ms nach der Freigabe
(`NSG_SHOW_MS`). Der Bildschirm zeichnet sie binnen 100ms. Bis dahin bleibt die Seite darunter, und ihr `SCHIENE AUS`
und `PORT AUS` wirken. Die kurze Freigabe eines Haltens für ein EIN zeigt also
keine RUN-Seite. Die Seite zeigt den Port, das Panel mit seinem Namen oder seiner
Adresse, was Spannung hat, und `STOP`, 280x56px. Was Spannung hat, steht rot hinter einem Blitz da, ein laufender Start in Bernstein: `AUSGANG EIN` bei einem
Port, `ALLE PORTS EIN` bei allen, `SCHIENE EIN` bei der Schiene allein, jeweils mit deren
Spannung, `SCHIENE STARTET` oder `AUSGANG AUS`. Ein Port ohne Schalter (FITTED 0) folgt der
Schiene und zählt mit ihr als ein: An einem Träger ohne Portschalter versorgt eine Freigabe
für einen Port jedes eingesteckte Servo. STOP wirkt
beim Druck: es hält, beendet die Freigabe und schaltet die Schiene und jeden Port
aus. Nichts anderes auf der Seite wirkt. Zwischen zwei Ports einer Reihe bleibt die
Seite, mit `S3 FERTIG, REIHE LÄUFT NOCH`, dem, was Spannung hat, und `STOP`, höchstens 40000ms. Sie
schließt mit dem Ende des Laufs oder der Reihe, einem STOP, PANEL LOST, dem Ende der
Verbindung oder APP MODE aus. Die Übersicht zeigt neben VIN `PANEL: OHNE HALTEN`, solange
das Modul einen Bond hat, APP MODE ein ist und das Modul SRV_GRANT annimmt.

![S3 läuft vom Panel aus, der Ausgang ein mit 5,02V](img/de/node-srv-run.png)

![Ohne Portschalter: ein Lauf an S3, alle Ports ein](img/de/node-srv-run-all.png)

![Zwischen zwei Ports einer Reihe: S3 fertig, der Ausgang aus](img/de/node-srv-run-next.png)

![Die Übersicht sagt, dass ein gekoppeltes Panel hier kein Halten braucht](img/de/node-srv-free.png)

## Das Panel und das Servo Modul

Der Client des Panels (`shared/node_link/srv_node.c`,
`firmware/panel/main/panel_srv.c`) läuft im Task `blec` als Owner 7 des
Bluetooth-LE-Hubs, alle 5ms. SETUP > WIRELESS > SERVO MODUL bindet und
zeigt das Modul
([WIRELESS: das Servo Modul](Screens-setup-de.md#wireless-das-servo-modul)). INFO
muss Protokoll 1, die Servorolle (3) und das ES3C28P (Platine 2) nennen;
vorher sendet das Panel keinen Write und nimmt keinen Frame.

| Was | Wann | Zeit |
| --- | --- | --- |
| SRV_KA, Flags 0 | der Control-Task lief in den letzten 100ms und kein STOP ist gesetzt | alle 50ms |
| SRV_KA mit `RCNODE_KA_STOP` | der Control-Task lief in den letzten 100ms und der STOP des Panels ist gesetzt oder die Berührung tot | alle 50ms |
| kein SRV_KA | der Control-Task lief 100ms nicht, das Panel startet neu, Servo Modul AUS, die Verbindung getrennt | das Modul hält PANEL LOST 300ms nach dem letzten KEEPALIVE |
| SRV_STOP | jeder neue Stopp des Panels (`arming_stop_count()`) und jeder Fehler, auf den es reagiert | der erste Write; er wartet nur auf einen laufenden Write und geht erneut, wenn dieser scheitert |
| SRV_ARM, Wert `LINK_ARM_ALL` (0x0001) für MODULSIGNAL EIN, sonst die Rollen eines Laufs; an seiner Stelle SRV_RUN-Beginn (0x24) vom EIN + START eines LIMIT RUN oder RUDER AUTO an einem Modulport bis zum Ende des Laufs (`srv_node_run_scope()`), mit der Nummer seiner Freigabe, wo eine steht | der eine Zustand des Prüfstands nahm das ARM an ([Sicherheit, Zwei IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)): 2s Halten von MODULSIGNAL EIN, mit einem Frame der letzten 500ms, laufendem Control-Task und keinem gesetzten oder offenen STOP; öffnet die Einschaltkarte des Moduls (auf einer gebundenen Verbindung bei APP MODE ein schaltet es das Signal sofort ein) oder die RUN-Karte ([Die Laufreigabe](#die-laufreigabe)) | nach STOP, SAFE und dem fälligen KEEPALIVE |
| SRV_GRANT (0x26) | das 2s-Halten einer Serie oder von LIMIT RUN oder RUDER AUTO auf SERVO ist an einem Modulport vollständig, an einem Modul, das es annimmt (`srv_node_run_go()`); erneut alle 5000ms, solange der Lauf Schritte macht | nach STOP, SAFE, den AUS, dem fälligen KEEPALIVE und SRV_RUN-Ende; vor THROTTLE, ARM, EIN und SETMV |
| SRV_WHO (0x27), `rcbench-` und die letzten zwei Bytes der Adresse des Panels in Hex | einmal je Verbindung, auf einer gebundenen Verbindung zu einem Modul, das SRV_GRANT annimmt | zuletzt, solange nichts anderes offen ist |
| SRV_RUN-Ende | der Rahmen eines solchen Laufs endet, solange die Verbindung steht (das Ende des Laufs, die Seite verlassen); mit 3 zwischen zwei Ports der Reihe von ZUR MITTE | nach SAFE, einmal |
| SRV_ACCEPT (0x23, 1 Byte) | der eine Zustand des Prüfstands fordert die Annahme-Karte des Moduls an; ein Stopp und SAFE verwerfen es | wie SRV_ARM |
| SRV_SAFE | Drücken von MODULSIGNAL AUS, jeder Kontakt; SERVO AUS während eines Laufs an einem Modulport; jedes Ausschalten am Prüfstand, das das Modul mitnimmt | nach einem offenen STOP, vor dem KEEPALIVE; verwirft offenes ARM, ACCEPT, EIN und CMD |
| SRV_POWER AUS, SRV_SOURCE OFF | ein Tippen der Bildschirme von SERVO MODUL: die Schiene, ein Port, die Quelle eines Kanals | nach SAFE, vor dem KEEPALIVE, bis auf einen zwischen zwei AUS; erneut fällig, wenn der Write scheitert, nach 20ms (`SRV_OFF_RETRY_MS`) oder nach einem Ablauf ohne Antwort sofort, bis das Modul ihn annimmt oder die Verbindung endet; ARM, ACCEPT und die Schreibzugriffe der Kanäle warten dahinter. Einer, den das Modul ablehnt (ein ATT-Fehler außer 0x09, 0x0E und 0x11, die einen vorübergehenden Mangel nennen), wird verworfen: Zeigt der nächste Frame die Schiene oder den Port noch ein oder nach einem SOURCE OFF das Modulsignal EIN, ist das ein Fehler des Panels: das Signal und alle Ausgänge aus. Ein AUS, das das Modul 1000ms (`SRV_OFF_LATE_MS`) nach der Anforderung nicht angenommen hat, ist überfällig: [Ein AUS, das das Modul nicht annimmt](#ein-aus-das-das-modul-nicht-annimmt) |
| SRV_WINREP | einmal je Verbindung nach INFO, mit 1 Schritt (20 Pakete je Sekunde), solange SERVO MODUL oben ist oder ein Lauf an einem Modulport läuft, sonst 2 (10), und bei jeder Änderung der Rate; einer ohne Antwort geht erneut, einer, den das Modul ablehnt, nicht | nach ARM |
| SRV_PWREP | einmal je Verbindung, beim ersten Öffnen von SERVO MODUL, wenn ein Bildschirm den Seitentunnel braucht ([Das ACCEPT des Panels](#das-accept-des-panels)) oder das Ziel von SERVO ein Modulport ist (`srv_pwrep_need()`); das Schienenpaket kommt dann alle 100ms bis zum Ende der Verbindung | nach WINREP |
| SRV_KAT statt SRV_KA | ab dem WINREP, das das Servo Modul annahm | alle 50ms, wie SRV_KA |
| SRV_TUN statt SRV_KAT | ein Auftrag des Seitentunnels wartet ([Der Seitentunnel des Panels](#der-seitentunnel-des-panels)) | im Platz des KEEPALIVE, mit dessen Flags und Uhr |
| SRV_POWER EIN, SRV_SETMV, SRV_SOURCE, SRV_PEAKS, SRV_STALL, SRV_CMD | die Bildschirme von SERVO MODUL; die PORT-Zeile von SERVO fragt SOURCE BENCH an; TEST von SERVO MODUL sowie LIMIT RUN und RUDER AUTO von SERVO an einem Modulport senden SRV_STALL; LIVE, SWEEP und RUDER sowie TEST von SERVO MODUL senden SRV_CMD, solange ihr Lauf an einem Modulport eingeschaltet ist ([Servo](Servo-de.md#live-sweep-und-rudder-an-einem-modulport)): ein EIN nach seinem 2s-Halten, ein CMD bei einer Änderung seines Werts, höchstens alle 50ms, keiner 150ms alt oder älter | nach WINREP, in dieser Reihenfolge, jeder einmal; ein Stopp des Panels verwirft die offenen |
| SRV_SAFE, SRV_POWER AUS der Schiene und jedes gewünschten oder eingeschalteten Ports | ein Frame, dessen TRIPPED auf dieser Verbindung von 0 wechselt (die Schiene hat ausgelöst) | wie SAFE und die AUS oben; offene EIN entfallen |
| LANG | einmal je Verbindung nach INFO und bei jedem Wechsel der Sprache des Panels | zuletzt |

Jeder Write geht mit Antwort, einer nach dem anderen. Beim
Verbindungsintervall des Panels von 30 bis 50ms braucht ein Write ein bis
zwei Intervalle, ein STOP erreicht das Modul hinter einem laufenden
KEEPALIVE also etwa 100ms nach dem Druck; auf Hardware ist das nicht
gemessen. Ein Write, der 50ms oder länger braucht, macht bei jedem
Abschluss ein KEEPALIVE wieder fällig; ein offenes ARM oder LANG geht
dann zuerst, solange das letzte KEEPALIVE jünger als 150ms ist und das
STOP-Flag trug, das das Panel will. Bei Writes von 60 oder 100ms
gehen beide also binnen 300ms, und KEEPALIVEs erreichen das Modul
weniger als 300ms auseinander. Was auch immer die Writes anhält, die eigene Grenze des Moduls
von 300ms für das Alter des KEEPALIVE beendet den Heartbeat und schreibt
die Aus-Schreibvorgänge
([Sicherheit am Servo Modul](Nodes-de.md#sicherheit-am-servo-modul)). Ein
Modul, das einen Ausgang ein zeigte (Signal EIN oder das Einschalten,
RAIL 1 oder das laufende RAIL ON des Bildschirms, ein Port ein) und dessen
Verbindung endet oder dessen Frames 500ms ausbleiben, ist ein Fehler des
Panels: das Signal und alle Ausgänge aus, wie bei jedem Fehler. Er setzt
außerdem den STOP des Panels, was auch immer der eigene Prüfstand treibt
(`error_sites_remote()`): ein SRV_STOP geht, und jedes KEEPALIVE trägt
das STOP-Flag, bis der STOP gelöst ist; ein Modul, dessen Frames
ausbleiben, während seine Writes noch ankommen, schaltet so seine
Ausgänge aus.

Ein Servo Modul, das vor dem Strom gebaut ist, lehnt SRV_WINREP an seiner
Op ab (ATT-Fehler 0x13): es bekommt SRV_KA und nimmt keinen
Kanal-Write. Ein Modul, das es annahm, streamt ab dem Write; das Panel
setzt jedes `RCNODE_T_SRV_WIN` aus den 40-Byte-Ereignissen zusammen, in
die sein Host eine Notification schneidet (40, 40, 40 und 4 Bytes), und
hält das Modell, das die Bildschirme von SERVO MODUL lesen
(`shared/node_link/srv_win.c`):

| Wert | Regel |
| --- | --- |
| frisch | das letzte `RCNODE_T_SRV_WIN` jünger als 300ms, T_ka; vor dem ersten zählt das Alter ab dem WINREP |
| Lücken | ein num-Schritt von 2 bis 200 zählt die Pakete dazwischen; dieselbe num noch einmal zählt als Wiederholung; ein größerer Schritt (das Modul startete den Strom neu) als Neustart, keine Lücke |
| per_s | Pakete in der letzten vollen Sekunde |
| Umlaufzeit | die Uhr des Panels minus ka_ms jedes Pakets, dessen Echo weiterging; minus ka_age_ms der Anteil des Funks |
| Spitzen | je Kanal das höchste Fenstermaximum seit SRV_PEAKS 0x01 oder dem Start des Stroms |

Jedes Ereignis trägt seinen Versatz in der Notification und deren Nummer
(`panel_ble.c`). Ein Teil setzt ein Paket nur aus derselben Notification
an dem Versatz fort, an dem das Paket steht; jeder andere verwirft das Paket, und ein
Teil nach Versatz 0 beginnt nie eines: zwei Notifications werden nie zu
einem Paket zusammengesetzt.
Solange der Frame des Moduls `ARMED` oder das Einschalten liest, ist
ein Strom, dessen letztes Paket 300ms oder älter ist, ein Fehler des
Panels, einmal bis wieder ein Paket kommt: der Alarm, dass das Servo Modul bei
Signal EIN verloren ging, das Signal und alle Ausgänge aus, wie bei den ausbleibenden Frames oben.
Solange er `ARMED` liest und SRV_CMDs verlangt sind, sind auch 450ms
(`SRV_CMD_GAP_MS`) seit dem Senden des letzten, den das Modul annahm, ein
Fehler: SRV_SAFE steht aus, und kein SRV_CMD geht, bis der Frame `ARMED`
verlassen hat. Sind alle Kanäle auf 500 verlangt, ihre Ruhe, ist die Grenze
4000ms (`SRV_CMD_REST_MS`): Blockierregel, SCHIENE EIN und die EIN der Ports
eines TESTs gehen vor seinem ersten SRV_CMD. Ein Bond, der bei verlangten
SRV_CMDs verloren geht, ist sofort derselbe Fehler. Bei Writes von 150ms
oder mehr ist jeder Write ein KEEPALIVE,
und es geht gar kein SRV_CMD.
Bei 10 Paketen je Sekunde liegen 100ms zwischen den Paketen, das zählt
nicht als Verlust. MODULSIGNAL EIN wird abgelehnt, solange der Strom läuft
und sein letztes Paket nicht frisch ist, beim Anfordern und noch einmal,
wenn das ARM gehen würde: ein ARM, das hinter einem anderen Write wartet,
während der Strom veraltet, wird verworfen.

Der Control-Task gibt dem Client bei jedem Durchlauf seinen Zustand
(`srv_faults_follow()` in `panel_supply.c`): die Zeit des Durchlaufs, das
STOP-Halten oder eine tote Berührung, und die gezählten Stopps und Fehler.

### Ein AUS, das das Modul nicht annimmt

Ein AUS scheitert so lange, wie das Modul oder der Bluetooth-Stack des Panels
mit einem vorübergehenden Status antwortet: ein voller Puffer (Status 6) oder
der ATT-Fehler 0x09, 0x0E oder 0x11. Der Ausgang am Modul bleibt dann ein.

- 1000ms nach der Anforderung ist es ein Fehler des Panels: Signal aus, alle
  Ausgänge aus, der STOP des Panels gesetzt. Das Band nennt den Ausgang und
  was zu tun ist: `SERVO MODUL: SCHIENE EVTL. NOCH EIN. MODUL STROMLOS
  MACHEN. PRÜFSTAND-AUSGÄNGE AUS`, oder die Ports, `SERVO MODUL: S1-S3 EVTL.
  NOCH EIN. ...`.
- Das Panel sendet einen Write nach dem anderen. Für ein AUS, das noch nicht
  gesendet ist, beginnen die 1000ms neu, wenn das Modul ein anderes AUS, einen
  STOP oder ein SAFE annimmt. KEEPALIVEs und andere Writes erneuern nichts. Ein
  gesendetes AUS behält seine Zeit.
- Höchstens 12 Writes, die die Zeit erneuern, gehen einem AUS voraus, solange
  kein Ausgang erneut ausgeschaltet wird: 10 AUS (die Schiene, 9 Ports, die
  Quellen in einem Write, ohne das eigene) und 2 STOP oder SAFE. Rechnerisch
  kommt der Fehler des letzten AUS dann weniger als 13000ms nach der
  Anforderung, und weniger als 23000ms, wenn Ausgänge zwischendurch erneut
  ausgeschaltet werden. In der Host-Simulation mit 100ms je Write und SAFE,
  Schiene und 9 Ports zugleich kommt er bei 2801ms, und bei 4401ms, wenn auch
  ein STOP scheitert.
- Zwischen zwei AUS geht ein KEEPALIVE, sobald der letzte 150ms alt ist, und
  einer vor dem ersten AUS der Schiene, sobald er 200ms alt ist. In der
  Host-Simulation mit 30 bis 140ms je Write behält das Modul das Panel durch
  alle AUS von ALLE PORTS AUS, vom Ende eines TEST auf 9 Kanälen und von einem
  Auslösen der Schiene. Ab 150ms je Write dauern zwei Writes die 300ms des
  Moduls, und es hält PANEL LOST. Ab 500ms je Write kann ein AUS als überfällig
  gelten, obwohl das Modul es annimmt.
- Ein SAFE geht vor einem fälligen KEEPALIVE. Hat das Modul es angenommen, geht
  dieser KEEPALIVE vor dem nächsten AUS. Ein SAFE während der AUS kann auf einer
  langsamen Verbindung dennoch in PANEL LOST enden: in der Host-Simulation ab
  101ms je Write, und von 76 bis 99ms je Write, wenn es direkt nach dem ersten
  AUS der Schiene am Ende eines TEST oder bei einem Auslösen der Schiene kommt.
  Das Modul schaltet dann selbst alle Ausgänge aus. War sein Signal EIN oder ein
  Ausgang in seinem letzten Frame ein, nimmt das Panel es als Fehler: alle
  Ausgänge des Prüfstands aus.
- Das AUS der Schiene geht zuerst, und solange es scheitert als jedes zweite AUS
  erneut. Von den anderen geht ein nie gesendetes vor einem gescheiterten, und
  die gescheiterten wechseln sich ab: Ein Ausgang, dessen AUS scheitert, hält
  kein anderes AUS auf, und der Alarm nennt nur diesen Ausgang.
- Ein STOP oder SAFE, das scheitert, geht 20ms später erneut, nach einem Ablauf
  ohne Antwort sofort; dazwischen gehen die AUS. Ein KEEPALIVE trägt dann das
  STOP-Flag. Bei einem gescheiterten SAFE ohne STOP geht keiner, und das Modul
  stoppt 300ms nach dem letzten.
- Das AUS geht alle 20ms erneut, bis das Modul es annimmt oder die Verbindung
  endet, auch wenn das Modul es von da an ablehnt.
- Bis dahin wird jedes Einschalten am Prüfstand, das des Moduls wie ein lokales, und
  jedes ACCEPT abgelehnt: `GEHT NICHT AN: SERVO MODUL HAT EIN AUS NICHT ANGENOMMEN. TRENNE SEINE VERSORGUNG`. Auch SCHIENE EIN, das EIN der
  Ports, der START eines TEST, ALLE 9 LESEN und jede Programmiersitzung an
  einem Modulport werden abgelehnt, ebenso eine andere Quelle für einen Kanal,
  dessen SOURCE OFF überfällig ist. SUPPLY am Prüfstand bleibt erlaubt. Das Lösen eines STOP ändert daran nichts.
- Nimmt das Modul das AUS an, enden die Ablehnungen. Der STOP bleibt gesetzt,
  bis er gelöst wird, wie nach jedem Fehler. Das nächste AUS hat seine eigenen
  1000ms.
- Ein zweites AUS, das 1000ms alt wird, während eines überfällig ist, ist kein
  weiterer Fehler.
- Das Ende der Verbindung verwirft das AUS. Mit einem aktiven Ausgang im
  letzten Frame ist es der Fehler eines verlorenen Moduls, `SERVO MODUL MIT
  EINGESCHALTETEM AUSGANG VERLOREN`, auch nach dem Trennen der Versorgung. Ein
  laufendes Modul schaltet seine Ausgänge aus, wenn es die Verbindung verliert.
- Ein AUS, das das Modul vorher endgültig ablehnt, hat den Fehler `SERVO MODUL
  LEHNTE EIN AUS AB`, geht nicht erneut und hält kein Einschalten auf.

### Der Seitentunnel des Panels

Das Panel liest und schreibt die Seiten des IOmcu im Servo Modul durch
[den Seitentunnel](#der-seitentunnel) mit dem Link-Code seines eigenen
IOmcu, auf einem eigenen Task, `rio` (`shared/node_link/rio.c`,
`firmware/panel/main/panel_rio.c`). Der Control-Task und sein Durchlauf
von 5ms nehmen nicht teil: ein Austausch über Funk dauert 30 bis 100ms.
Der Task `blec` sendet die Writes (`shared/node_link/srv_tun.c`):

| Regel | Wert |
| --- | --- |
| Aufträge | einer zur Zeit, 1 bis 144 Link-Frames, gesendet als SRV_TUN-Writes zu 18 Frames (ab einer ATT-MTU von 246; bei kleinerer MTU (MTU - 12) / 13); der nächste Write wartet auf die Antwort des vorigen |
| wann ein Write geht | nur im Platz des KEEPALIVE: der Control-Task lief in den letzten 100ms, der Strom läuft, ein KEEPALIVE ist fällig; Flags und Uhr werden bei diesem Senden eingetragen |
| Antwort | `RCNODE_T_SRV_TANS` mit dem Tag des Writes (1 bis 255, nie 0); eine mit anderem Tag ist verspätet und wird verworfen; zusammengesetzt aus 40-Byte-Ereignissen, 243 Bytes in 7 |
| keine Antwort | 1000ms nach dem bestätigten Write: TIMEOUT; 999ms ist rechtzeitig, eine Antwort bei 1000ms ist ebenfalls TIMEOUT |
| ein Write, den kein KEEPALIVE nimmt | 1000ms, nachdem er fällig wurde: NOT SENT, wenn nichts vom Auftrag ging, sonst TIMEOUT |
| BUSY 4 | derselbe Write beim nächsten KEEPALIVE noch einmal, solange sein erstes BUSY jünger als 1000ms ist; bei 1000ms BUSY, und danach geht kein weiterer Versuch |
| DONE mit weniger Antworten als Frames | die letzte Antwort ist ein NACK: der Auftrag endet DONE |
| REFUSED, NO ANSWER, DROPPED, CLOSED | der Auftrag endet mit den Antworten davor; nichts wird erneut gesendet, ein Write mit DROPPED also nie wiederholt (er kann angekommen sein) |
| ein STOP des Panels (gesetzt, Berührung tot, ein offener STOP) | ein noch nicht gesendeter Write geht nicht: NOT SENT, oder DROPPED, wenn ein Teil des Auftrags ging; ein Auftrag während des Stopps endet NOT SENT; ein laufender Write wartet auf die Antwort des Moduls |
| Ende der Verbindung | LINK END, wenn ein Write des Auftrags ging, sonst NOT SENT |
| das Modul lehnt die Op SRV_TUN ab (ein ATT-Fehler, 0x101 bis 0x1FF) | NONE; auf dieser Verbindung geht kein SRV_TUN mehr |
| der eigene Bluetooth-Stack des Panels sendet einen Write nicht (kein Puffer, belegt) | der Write geht beim nächsten KEEPALIVE noch einmal, binnen der 1000ms, die er fällig ist |

`rio` hält einen `link_host_t` über einen Batch-Port (`link_batch_port()`,
`shared/link/link_port.c`): ein Write oder Read von bis zu 32 Registern
ist ein Auftrag von bis zu 8 Frames zu 4 Registern. Ein Read über mehr als
4 Register sind dann mehrere Reads, die das Modul nacheinander ausführt,
kein einziger Stand der Seite. Jeder Austausch hat einen Modus:

| Modus | Genutzt von | TIMEOUT, NO ANSWER, LINK END, BUSY | DROPPED, CLOSED, REFUSED, NOT SENT |
| --- | --- | --- | --- |
| Sitzung | eine Programmiersitzung, ein Bind-Write, ein Power-Write | ein Fehler des Panels: `SERVO MODUL 1000ms STUMM: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN VERBINDEN`, der STOP des Panels gesetzt, an beiden IOmcus das Signal und alle Ausgänge aus (`error_sites_remote()`); der IOmcu im Modul beendet einen laufenden Schreibvorgang nach seiner eigenen Regel | kein Fehler |
| Abbild | die Reads des Abbilds | kein Fehler; das Abbild veraltet | kein Fehler |

Das Abbild: alle 1000ms, solange der Tunnel steht und keine Sitzung ihn
hält, eine Seite je Schritt, sodass eine Anfrage höchstens eine Seite
wartet: IDENTITY (7 Register); CATALOGUE einmal je Verbindung und erneut,
wenn sich IDENTITY ändert; OUTPUTS und CHAN_CFG, ab Protokoll 4.41 auch
OUTPUTS_HI und CHAN_CFG_HI; PROG. Eine Seite, die der IOmcu ablehnt,
fehlt; jeder andere Fehler beendet den Durchlauf und behält das Gelesene.
Ein Abbild, dessen letzter vollständiger Durchlauf 2500ms oder älter ist,
ist veraltet. Reads brauchen eine Verbindung, die das Modul mit einem
Halten auf seiner Karte angenommen hat: bis dahin endet jeder Durchlauf
CLOSED. Anfragen von bis zu 4 Reads oder Writes warten höchstens zu
viert, Sitzungen vor Reads des Abbilds; ihr Ergebnis geht an einen
Callback auf `rio`. Eine Anfrage, deren Modus oder Registerfenster außerhalb
des Bereichs liegt, wird schon beim Anfragen abgelehnt, also erreicht jede
angenommene Anfrage ihren Callback. `rio` wartet auf einen Auftrag so lange,
wie diese Grenzen bei der MTU der Verbindung dauern können, 7000ms je Write
(`srv_tun_job_ms_max()`), und 1000ms mehr; ein Auftrag, von dem kein Write
in die MTU passt, wird nicht gesendet.

Nicht gemessen: die Zeit eines Auftrags über Funk und ob die
ausgehandelte MTU 18 Frames trägt.

Auf einer gebundenen Verbindung bei APP MODE ein des Moduls schaltet
MODULSIGNAL EIN das Signal sofort ein ([Die Einschaltkarte](#die-einschaltkarte)).
Sonst schaltet MODULSIGNAL EIN allein nichts ein: das Modul öffnet seine
Einschaltkarte, und die Seite liest
`AM MODUL HALTEN`, solange der Frame des Moduls `ARM ASK` liest. Das
Band liest `AM SERVO MODUL BESTÄTIGEN: 2s AUF SEINEM BILDSCHIRM HALTEN,
BINNEN 10s`, wenn die Karte öffnet, und `MODULSIGNAL AM MODUL NICHT BESTÄTIGT: ES BLEIBT AUS. SCHALTE NEU EIN, DANN HALTE 2s AM MODUL`, wenn sie ohne Halten schließt. Das Modul
nimmt die Verbindung des Panels erst mit einem auf seiner Karte
gehaltenen ARM oder ACCEPT an, oder einem ARM ohne die Karte: bis dahin
liest MODULVERBINDUNG `ERST MODULSIGNAL`, und der Heartbeat bleibt aus.
Auch das Halten STOP und PANEL LOST des Moduls endet nur mit einem
solchen ARM oder Halten; nach jedem Stopp läuft der Heartbeat des Moduls
also erst nach einem Halten am Modul wieder, oder nach MODULSIGNAL EIN auf
einer gebundenen Verbindung bei APP MODE ein; MODULSIGNAL AUS lässt es danach verbunden, mit Heartbeat und Signal AUS.
Das Panel fordert die Annahme-Karte selbst an, wo ein Bildschirm den
Seitentunnel braucht ([Das ACCEPT des Panels](#das-accept-des-panels)).
Bei `ARM ASK` ist das Signal AUS: ein Modul, das
verloren geht, während seine Karte wartet, ist kein Fehler des Panels.

### Programmierer an den Ports des Moduls

Die Programmierer KST und HITEC führen ihre Sitzungen an `MODUL S1` bis
`MODUL S9`, wenn das Ziel von SERVO ein Modulport ist. Der IOmcu des
Moduls führt die Sitzung an seinem Programmierport, dessen PIN der GPIO
dieses Ports ist (Platine 4: S1 bis S9 = GPIO 20, 16, 18, 24, 22, 26, 28,
30, 32), wie die Seite PROG des Abbilds ihn liest. Das Panel schreibt für
eine Sitzung nie einen PIN: ein PIN steht im Flash des IOmcu und wird auf
OUTPUTS des Moduls gesetzt, Eintrag `PROG-PORT`
([Bildschirme](Screens-setup-de.md#zwei-boards-das-servo-modul)). LIMIT RUN und
RUDER AUTO von SERVO nehmen ihre Pulse vom selben Port
(`shared/node_link/rio_pulse.c`): Bereich, CMD und PWM-Bit von PROG, durch den Tunnel
geschrieben, das PWM-Bit des Ports an vom Einrichten vor dem Einschalten bis zum Ende
des Laufs. Solange der Puls läuft, läuft kein Austausch eines Programmierers
und kein Durchlauf des Abbilds. Ein PWM-Bit, das das Abbild bei Signal AUS und ohne
Lauf zeigt, wird abgeschaltet. Für einen solchen Lauf geht kein SRV_CMD, und
weder das Modul noch sein IOmcu braucht dafür eine Seite oder
Protokollversion über PROG hinaus. Ein zweites KST-Linkmodul und ein zweites
HITEC-Linkmodul laufen auf `rio` (`shared/node_link/rio_prog.c`,
`firmware/panel/main/panel_rio_prog.c`); die lokalen Programmierer auf
dem Control-Task bleiben unberührt. Die Modelle der Bildschirme geben ihre
Befehle an den Control-Task, der sie an `rio` weitergibt,
solange das Ziel ein Modulport ist oder eine Sitzung einen hält.

| Regel | Wert |
| --- | --- |
| CONNECT (KST ENTER oder REBOOT, HITEC OPEN) | angenommen mit stehendem Tunnel, einem Abbild jünger als 2500ms, Platine 4, einem Programmierport auf dem Pin des Ports, der kein DShot-Gas ist, keinem gesetzten STOP, SERVO und MOTOR AUS am Prüfstand, einem Frame des Moduls mit `SAFE` (nicht `ARMED`, beim Einschalten oder `ARM ASK`) und keiner anderen Sitzung an einem Modulport; sonst BUSY, nichts gesendet, der Grund im Band. Das ENTER nach dem REBOOT desselben CONNECT gilt 10000ms lang mit dem Abbild, mit dem der REBOOT beurteilt wurde: Der REBOOT hält das Abbild an |
| ein classic-Hitec-OPEN | wie oben, und der IOmcu des Moduls ab Link-Protokoll 4.47, der beide `+` des classic-Einstiegs in einer Transaktion nimmt ([Der classic-Einstieg in einer Transaktion](LinkHitec-de.md#der-classic-einstieg-in-einer-transaktion)); unter 4.47 abgewiesen, nichts gesendet |
| die Spannung | eine Sitzung mit einer anderen Spannung als dem Sollwert der Schiene schaltet die anderen Ports des Moduls aus und hält sie aus, bis sie endet (Regel der Platine 4). Ist ein anderer Port an, fragt der Bildschirm vorher: `KST MIT 5.00V SCHALTET S1, S2, S4 AUS`, ABBRECHEN oder `2s HALTEN: VERBINDEN`. Ist der Sollwert nicht gelesen (noch kein SRV_PW-Frame), fragt er, sobald ein anderer Port an ist. Nach der Sitzung bleiben Sollwert und Ports, wie sie sie ließ |
| Austausche | höchstens 2 KST-Austausche und ein HITEC-Durchlauf je 10ms-Durchlauf von `rio`, jeder ein Tunnelauftrag |
| der Tunnel gehalten | solange eine Sitzung einen Modulport hält oder eine Operation unterwegs ist, sobald auf der Verbindung ein Abbild vollständig war: kein Abbild-Durchlauf, und jeder Austausch im Modus Sitzung |
| ein Tunnelauftrag, der in einer Sitzung ausläuft, ohne Antwort bleibt, mit der Verbindung endet oder BUSY bleibt | ein Fehler des Panels: STOP gesetzt, an beiden IOmcus das Signal aus, jeder Ausgang aus |
| der Tunnel verloren, während eine Sitzung einen Modulport hält | ein Fehler des Panels, einmal je Verlust, außer der STOP des Panels ist schon gesetzt; eine Operation unterwegs endet NO ANSWER |
| jeder neue Stopp des Panels | beide Linkmodule brechen ab: ein nicht gesendeter Befehl fällt weg, ein ABORT folgt, sobald der Tunnel wieder läuft; die Abschalt-Writes des Moduls schalten die Versorgung der Sitzung aus |
| ein KST-Ergebnis, das ein Fehler ist | ein Fehler des Panels, wie an einem lokalen Port |
| kein Modulziel und keine Sitzung | kein Verkehr zu den Seiten KST und HITEC des Moduls |

Ein KST-WRITE durch den Tunnel sind die 6 vorbereiteten Fenster des
Panels, der Befehl und 2 VIEW-Writes, 4 Register je Frame, dazwischen
Statusreads alle 50ms; die Bytes des Servos laufen zwischen dem IOmcu des
Moduls und dem Servo. `test_rio_prog` und `test_rio_prog_hitec` führen
beide Programmierer durch das Tunnelmodell gegen die Seiten KST und HITEC
des IOmcu: ENTER, READ ALL, WRITE, LEAVE, OPEN und CLOSE, jedes Tor, ein
NACK, die Fehler des Tunnels in einer Sitzung und im Leerlauf, ein
Stopp, der Verlust der Verbindung und der Überlauf der 32-Bit-Uhr.

Nicht gemessen: die Zeit eines KST-Writes und einer Hitec-Sitzung durch
den Tunnel.

### ESC-Programmierung an den Ports des Moduls

Die Seiten ESC-Leitung und YGE von MOTOR & ESC > PROGRAMMIEREN programmieren
einen ESC (Fahrtregler) an `MODUL S1` bis `MODUL S9`. Ihre Zeile PORT
listet zuerst die lokalen Ziele, dann jeden Modulport, an dem das Modul
ein Ziel hat. Ein zweites Linkmodul für die ESC-Leitung und ein zweites
YGE-Linkmodul laufen auf `rio` (`shared/node_link/rio_esc.c`, im selben Dienst
wie die für KST und HITEC). Der IOmcu des Moduls führt die Sitzung wie
der lokale ([LinkEsc](LinkEsc-de.md), [LinkYge](LinkYge-de.md)).

| Seite | Ziel von `MODUL S<k>` am IOmcu des Moduls |
| --- | --- |
| ESC-Leitung | der Slot von OUTPUTS (untere oder obere Seite), dessen PIN der GPIO von S<k> ist und der einen Gas-Kanal ausgibt; sonst der Programmierport auf diesem Pin mit einer DShot-Funktion (`LINK_EW_TARGET_PORT`) |
| YGE | der Programmierport, dessen PIN der GPIO von S<k> ist |

| Regel | Wert |
| --- | --- |
| CONNECT (OPEN) | angenommen mit stehendem Tunnel, keiner anderen Sitzung an einem Modulport (KST, HITEC oder die andere ESC-Seite), einem Abbild jünger als 2500ms, Platine 4, einem Ziel auf dem Pin, keinem BEC am Port, keinem gesetzten STOP, SERVO und MOTOR AUS am Prüfstand und einem Frame des Moduls mit `SAFE`, in dieser Reihenfolge geprüft; sonst BUSY, nichts gesendet, `MODUL S3:` und der Grund auf der Seite |
| ein Modulsignal EIN für einen Lauf, der das Gas des Ports treibt | abgewiesen wie ein Modul, dessen Signal nicht AUS ist |
| Versorgung GESCHALTET | SPANNUNG 0.80V bis 8.40V (Bereich des Sollwerts der Schiene) und keine Strombegrenzung des Panels; die Grenzen von SUPPLY gelten nur für lokale Ports. Platine 4 speist den ESC aus der Schiene über den Schalter des Ports; eine andere Spannung als der Sollwert der Schiene schaltet jeden anderen Port aus. Ist ein anderer Port an, wird CONNECT abgewiesen mit `ESC MIT 7.40V SCHALTET S1, S9 AUS. SCHALTE SIE ERST AUS, ODER NIMM VON HAND`; ist der Sollwert nicht gelesen, wird es abgewiesen, sobald ein anderer Port an ist. VON HAND oder die Spannung des Sollwerts wird angenommen |
| Austausche | höchstens 2 je Modul je 10ms-Durchlauf von `rio`, jeder ein Tunnelauftrag; ein Statusread von ESC_WIRE (21 Register) sind 6 Aufträge |
| der Tunnel gehalten | solange eine Sitzung einen Modulport hält oder eine Anfrage unterwegs ist, sobald auf der Verbindung ein Abbild vollständig war |
| ein Tunnelauftrag, der in einer Sitzung ausläuft (1000ms), ohne Antwort bleibt, mit der Verbindung endet oder BUSY bleibt | ein Fehler des Panels: STOP gesetzt, an beiden IOmcus das Signal aus, jeder Ausgang aus; der STOP der Seite folgt durch den Tunnel und parkt die Leitung bei ausgeschalteter Versorgung |
| der Tunnel verloren, während eine Sitzung einen Modulport hält | ein Fehler des Panels, einmal je Verlust, außer sein STOP ist schon gesetzt; der Stopp PANEL LOST des Moduls trennt dort Leitung und Versorgung |
| jeder neue Stopp des Panels | die Operation STOP der Seite (`page_req_stop_follow()`) |
| ein steigendes FAULT, `TORN`, `LOST`, ein nicht zurückgegebener Pin | gemeldet wie an einem lokalen Port und ein Fehler des Panels; ein nicht zurückgegebener Pin meldet `ESC-Leitung: MODUL S3 nahm den Pin nicht zurück, kein Einschalten. Tippe dort PIN NOCHMALS.` |
| ein Befehl, den die volle Warteschlange zu `rio` verliert (4 tief) | dem Modell des Bildschirms mit BUSY beantwortet, das sein Warten beendet |
| kein Modulport gewählt und keine Sitzung | kein Verkehr zu den Seiten ESC_WIRE und YGE_PROG des Moduls |

`test_rio_esc` und `test_rio_esc_yge` führen beide Seiten durch das
Tunnelmodell gegen die Seiten ESC_WIRE und YGE_PROG des IOmcu an den
simulierten ESCs: OPEN, ENTER, READ, WRITE eines Blocks, LEAVE und CLOSE,
jedes Tor, die Fehler des Tunnels in einer Sitzung und im Leerlauf, ein
Stopp, der Verlust der Verbindung, `TORN`, ein nicht zurückgegebener Pin
und der Überlauf der 32-Bit-Uhr. `test_esc_wire_node` und
`test_yge_panel_node` prüfen die Zeilen PORT und die Abweisungen.

Nicht gemessen: die Zeit eines Lesens und Schreibens eines ESC durch den
Tunnel.

### Der eine Zustand des Prüfstands

Jedes Einschalten des Moduls läuft über den einen Zustand des Prüfstands
([Sicherheit, Zwei IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)).
Ein direkt beim Client angefordertes Einschalten, von MODULSIGNAL EIN oder der Seite
SERVO MODUL, wird verworfen, bevor es geht, und an ihn übergeben; er sendet
SRV_ARM einmal (SRV_RUN während eines LIMIT RUN oder RUDER AUTO an einem
Modulport) oder lehnt mit einer Zeile im Band ab. MODULSIGNAL EIN wird
abgelehnt, solange am Prüfstand SERVO oder MOTOR EIN ist:
`SCHALTE ERST AUS: DAS MODULSIGNAL GEHT VOR DEM PRÜFSTAND AN`. Ein beim
Client angefordertes Ausschalten geht wie angefordert und schaltet auch SERVO
und MOTOR am Prüfstand aus. MODULSIGNAL AUS wirkt beim Drücken, auch für einen
zweiten oder dritten Kontakt. Ein mit MODULSIGNAL EIN eingeschaltetes Modul
behält sein Signal, wenn SETUP > WIRELESS verlassen wird; ein danach gestarteter
lokaler Lauf nimmt den lokalen Prüfstand dazu, und das Band zeigt
`MOTOR EIN + MODUL`. STOP, PANEL LOST, Verlust des IOmcu, ein Auslösen
oder ein Fehler des Moduls, während es steuert, und Signal EIN am Modul
ohne Einschalten des Panels sind Fehler des Panels.

### Das ACCEPT des Panels

Das Modul beantwortet jeden Auftrag des Seitentunnels einer Verbindung,
die nicht angenommen ist, mit CLOSED. Das Panel sendet SRV_ACCEPT (0x23: ein
gekoppeltes Panel ist bei APP MODE ein sofort angenommen, sonst verlangt die
Annahme-Karte des Moduls dort 2s Halten; es beendet den Latch des Moduls, ohne
ARM) über den einen
Zustand des Prüfstands, wenn ein Bildschirm den Tunnel zu brauchen
beginnt (`srv_accept.h`):

| Bildschirm | Braucht den Tunnel |
| --- | --- |
| OUTPUTS | mit dem Servo Modul eingeschaltet und verbunden: die Platinenwahl und die Zuweisungen des Moduls |
| LIVE, SWEEP, RUDER, TEST, LIMIT RUN, RUDER AUTO, KST und HITEC von SERVO | mit dem Ziel von SERVO an einem Modulport: SERVO EIN und START prüfen OUTPUTS und CHAN_CFG des Moduls |
| SERVO MODUL | auf seinen Tabs TEST und BUS: START und ALLE 9 LESEN prüfen die Seiten des Moduls |
| ESC-Draht- und YGE-Programmierer von MOTOR | solange sie mit eingeschaltetem Modul offen sind: die Modulports, die sie anbieten, werden durch den Tunnel gelesen, daher muss vorher kein Port gewählt sein |

Ein SRV_ACCEPT geht für jedes Mal, das ein Bildschirm ihn zu brauchen
beginnt. Das Band zeigt AM MODUL HALTEN, solange die Karte wartet, wie
bei der Einschaltkarte. Keins geht, solange die Verbindung schon eine Karte
hält, solange das Paar eine Karte hält oder auf eine wartet, solange das
Modul nicht `SAFE` liest, solange am Prüfstand SERVO oder MOTOR EIN
ist oder einschaltet, oder solange der STOP des Panels gesetzt ist; ein Bedarf, der eins davon
findet, fragt, sobald es endet. Solange der Bedarf steht, geht kein
zweites SRV_ACCEPT, ob die Karte gehalten, ohne Halten geschlossen oder
nach 11000ms aufgegeben wurde; den Bildschirm zu verlassen und wieder zu
öffnen fragt erneut. Eine neue Verbindung fragt erneut.

Ein Modul, dessen Frame Flag 0x2000 trägt, fragt niemanden. Auf einer neuen
Verbindung sendet das Panel ihm SRV_ACCEPT von selbst. Dieses ACCEPT ist nie die Antwort
auf einen STOP:

- Ein STOP am Modul, sein Blockierstopp oder PANEL LOST bei bestehender Verbindung setzt den
  eigenen STOP des Panels, auch wenn nichts ein ist. Das Band nennt das Modul.
- Das 2s-Halten von STOP am Panel setzt ihn zurück. Danach sendet das Panel
  SRV_ACCEPT, sobald der Frame des Moduls kein STOP-Flag mehr zeigt.
- Ein STOP, den das Panel auf einer neuen Verbindung findet, gilt genauso.
- Nach einem eigenen STOP nimmt das Modul kein solches ACCEPT an, bevor es den STOP des
  Panels gesehen hat; es öffnet stattdessen die Karte.

Eine Reihe von ZUR MITTE, das Einrichten eines Ports und der Schritt einer Serie enden beim STOP
des Moduls, bei PANEL LOST und bei einem Fehler des Moduls mit dem Frame, der es zeigt, und
brauchen ein neues Halten. Ein älteres Modul oder eines mit APP MODE aus verlangt das Halten, und das
Panel sagt es.

## Bonding

Das Modul bindet sich an das Panel und an die Telefon-App mit LE (Low
Energy) Secure Connections und Numeric Comparison: beide Seiten zeigen
dieselbe 6-stellige Zahl, der Bediener bestätigt sie auf beiden. Der Schlüssel hat 16 Byte; beide
Seiten halten ihn im NVS (nichtflüchtiger Speicher) über Neustarts. Das
Modul hält höchstens 3 Bonds.

Koppeln, einmal je Panel und Modul. Die Schritte sind am Servo Modul und
am Servo Modul(9x) dieselben; der Name im Band, `SERVO MODUL(9x)`, ist der
einzige Unterschied. Zuerst ist das Modul gebunden und verbunden: SETUP >
WIRELESS > SERVO MODUL, Servo Modul EIN, das Modul unter `Modul suchen`
gewählt. Ohne Verbindung ist `Modul koppeln` grau und liest `KEIN LINK ZUM
MODUL`.

1. Am Modul: neu starten. Schalte seine Versorgung aus und ein: Der
   Startbildschirm erscheint nur nach dem Einschalten oder einem Neustart.
2. Innerhalb der 10s des Startbildschirms `MENÜ` tippen. Nach den 10s hat die
   Übersicht kein `MENÜ`: starte das Modul noch einmal neu.
3. `BOND >` tippen. Der BOND-Bildschirm öffnet sich.
4. `KOPPELN` 2s halten: das Koppelfenster ist 30s offen.
5. Am Panel, innerhalb der 30s: SETUP > WIRELESS > SERVO MODUL, `Modul koppeln`
   2s halten.
6. Beide Bildschirme zeigen die Zahl, höchstens 30s. Vergleichen. Am
   Modul `GLEICHE ZAHL` 2s halten, am Panel `Gleiche Zahl` 2s halten.
   `NEIN` am Modul und `Nicht die gleiche Zahl` am Panel lehnen beim
   Drücken ab.
7. Das Modul zeigt `GEKOPPELT`, das Panel `BONDED`.

Das Modul zeigt `MENU`, `BOND >` und `PAIR`, wenn seine SPRACHE-Wahl oder die
Sprache des verbundenen Panels Englisch ist. Kommt innerhalb der 30s keine
Zahl, zeigt das Panel 3s lang `FEHLGESCHLAGEN`, und das Band liest `KOPPELN
GESCHEITERT. STARTE MODUL NEU: MENÜ IN 10s, BOND, KOPPELN HALTEN. DANN
Modul koppeln`: beginne wieder bei Schritt 1.

Das Panel koppelt, löscht den Bond und löst die Bindung nur bei SERVO
und MOTOR AUS und mit ausgeschalteten Netzteilen und nimmt kein Einschalten
und kein ON an, solange ein Koppeln läuft ([Sicherheit](Safety-de.md)). Ein Modul, das
das Netzteil des Panels oder ein Port speist, lässt sich so nicht koppeln: es
braucht dafür eine andere Quelle.

Die Telefon-App koppeln, einmal je Telefon und Modul:

1. Am Modul: neu starten, auf dem Startbildschirm `MENÜ` tippen, dann `BOND >`, und `KOPPELN` 2s halten. Das
   Fenster ist 30s offen.
2. In der App: die Seite `SERVO MODUL`, `MIT MODUL KOPPELN`, dann binnen der 30s
   `KOPPELN STARTEN`.
3. Der Kopplungsdialog von Android und das Modul zeigen die Zahl.
   Vergleichen. Im Dialog von Android bestätigen und am Modul `GLEICHE
   ZAHL` 2s halten.
4. Das Modul zeigt `GEKOPPELT`; die Zeile `BOND` der App liest gebunden.

Der Bond belegt einen der 3 Plätze des Moduls, wie der eines Panels.

Solange die Schiene oder ein Port an ist, zeigt der BOND-Bildschirm rechts
in der Fußzeile (96x48px bei x 216) `ALLES AUS`, in jedem Kopplungszustand, auch beim Vergleich und
beim Warten. Ein Druck darauf schaltet die Schiene und jeden Port sofort
aus, ohne Halten.

![Der BOND-Bildschirm: das Panel gebunden, KOPPELN 1,2s gehalten](img/de/node-srv-bond.png)

![Das Koppelfenster mit 21s Rest, eine App ohne Bond verbunden](img/de/node-srv-bond-open.png)

![Der Vergleich: 123 456, 24s Rest](img/de/node-srv-bond-cmp.png)

Außerhalb seines Fensters lehnt das Modul jedes Koppeln ab, bevor ein
Schlüssel entsteht. Ein Koppeln ohne Vergleich oder mit
kürzerem Schlüssel hinterlässt keinen Bond: das Modul löscht die Schlüssel
und beendet den Link.

Das Modul nimmt jedes Schreiben auf CONTROL nach seiner Operation und dem
Link (`rcnode_srv_bond_class()`); ein abgelehntes Schreiben bekommt den
ATT-Fehler 0x80 (`RCNODE_ATT_BOND`):

| Schreiben | Jedes Central, APP MODE ein | Jedes Central, APP MODE aus | Gebundenes Central |
| --- | --- | --- | --- |
| Lesen, SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP 0xFF (der Bericht), LANG | ja | ja | ja |
| SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | ja | nein | ja |
| SRV_ACCEPT, SRV_SOURCE PASS oder BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT | nein | nein | ja |

SRV_RUN gehört dem Panel: die Handy-App sendet es nicht, und das Halten
seiner RUN-Karte gibt die späteren ARMs des Laufs ohne Karte frei, mehr als
das ARM mit der Karte eines Centrals ohne Bond. Ein SRV_RUN eines Centrals ohne Bond
bekommt 0x80, mit APP MODE ein oder aus, und seine RUN-Karte öffnet nie.

Solange APP MODE ein ist, sagt der BOND-Bildschirm auf Board 4 mit
IOmcu-Protokoll 4.44 oder neuer `GEKOPPELTES PANEL STARTET LAUF OHNE HALTEN HIER`
([Die Freigabe des Panels](#die-freigabe-des-panels)).

STOP, SAFE und jedes AUS gehen von jedem Central durch. APP MODE ist ab
Werk ein: die Telefon-App verbindet sich, liest, schaltet das Signal ein (ohne
Bond mit der Karte des Moduls, gebunden ohne sie:
[Die Einschaltkarte](#die-einschaltkarte)), stellt die Spannung der Schiene
(SRV_SETMV) und die kritische Grenze jedes Ports (SRV_TRIP) ein und
schaltet Schiene und Ports.
Die Zeile `APP MODE`
des BOND-Bildschirms zeigt `EIN` in Grün oder `AUS` in Amber. Die Taste darunter,
140px breit, nennt die Handlung: `APP MODE AUSSCHALTEN`, solange er ein ist,
und `APP MODE EINSCHALTEN`, solange er aus ist. 2s Halten schaltet den Modus
um; das Modul behält die Wahl. Konnte das Modul den Modus nicht speichern, gilt
er und steht in Rot, mit `NOCH NICHT GESPEICHERT, WIRD WIEDERHOLT: LASS ES AN`
in der Mitte des Bildschirms, bis er gespeichert ist; ein Neustart davor bringt
womöglich den Modus davor. Das Modul schreibt ihn nach 10s noch einmal, dann
jedes Mal nach der doppelten Zeit, höchstens nach 1h, und nur bei Signal AUS mit
Schiene und Ports aus: Ein Schreiben in den Flash hält das Modul an. Es
schreibt den geltenden Modus und schaltet ihn nie um. Ein gespeicherter
Modus, der beim Start nicht lesbar ist, gibt `AUS` in Rot und
`APP MODE NICHT LESBAR: AUS BIS ZUM EINSCHALTEN HIER`. Mit APP MODE aus liest ein
ungebundenes Central nur und schaltet nur aus. Ein zweiter Eintrag hält fest,
dass ein Modus gespeichert wurde: Ein beschädigter, den das NVS (nichtflüchtiger
Speicher) verwirft, gilt damit als nicht lesbar. Ist das ganze NVS gelöscht
oder die Flash-Seite mit beiden verloren, ist APP MODE an wie bei einem neuen
Modul.

Jeder Servo-Frame (RCNODE_T_SRV) trägt beides für den Link, auf dem er
geht: Flag 0x0200 (`RCNODE_SF_BONDED`), solange das Modul den Link als
gebunden zählt, Flag 0x0400 (`RCNODE_SF_APP_MODE`), solange APP MODE an
ist.

Was das Modul zeigt:

| Wo | Gebundener Link | Link ohne Bond |
| --- | --- | --- |
| das Wort des Links im Band | der Name des Panels, sonst `BONDED` | `APP LINK`, bernstein |
| die Einschaltkarte, unter der Adresse | `PANEL MIT BOND`, grün | `GERÄT OHNE BOND`, bernstein |
| DIESER LINK auf dem BOND-Bildschirm | `BONDED`, grün | `OHNE BOND`, bernstein |

Jeder Link verschlüsselt mit dem gespeicherten Schlüssel. Das Panel
startet die Verschlüsselung selbst. Android verschlüsselt einen
gebundenen Link nur, wenn das Peripheriegerät darum bittet oder ein
Attribut es verlangt, und kein Attribut des Moduls verlangt
Verschlüsselung: eine App ohne Bond liest weiter. Also bittet das Modul.
Verbindet sich ein Central, für dessen Identitätsadresse das Modul
Schlüssel gespeichert hat, sendet das Modul sofort einen Security
Request (`node_srv_bsec_connected()`, `nbd_should_secure()`). Der
Controller löst die private Adresse eines Telefons mit dem gespeicherten
IRK (Identity Resolving Key) vor der Suche auf. Ein Central ohne
gespeicherte Schlüssel bekommt keinen Request, und auf einem Telefon
ohne Bond öffnet sich kein Kopplungsdialog. Das Konsolenlog nennt jeden
Fall (`stored bond, security request rc 0`, `no stored bond, no security
request`).

| Nach dem Security Request | Was das Modul tut |
| --- | --- |
| das Central verschlüsselt mit dem gespeicherten Schlüssel | der Link ist ein Bond: `BONDED`, Flag 0x0200 |
| die Verschlüsselung scheitert | es behält seine Schlüssel; der Link gilt als ohne Bond |
| das Central hat seinen Schlüssel verloren und will koppeln | außerhalb des Fensters behält es die alten Schlüssel und lehnt ab; im Fenster löscht es sie, und das Koppeln läuft |
| das Central antwortet nicht | der Link bleibt unverschlüsselt und gilt als ohne Bond |

Das Panel startet die Verschlüsselung auf jedem Link zum Modul, für das es
einen Schlüssel hält. Seine SETUP-Zeile `Bond` zeigt `PRÜFT`, dann
`BONDED`. Bis dahin sendet es nur die Schreiben der ersten Zeile und lehnt
MODULSIGNAL EIN und jeden Lauf auf den Ausgängen des Moduls ab mit `MODULSIGNAL GEHT OHNE BOND NICHT AN: KOPPLE ZUERST DAS SERVO MODUL`.

| Fall | Was geschieht | Was tun |
| --- | --- | --- |
| das Modul verlor den Bond (ALLE LÖSCHEN, Flash gelöscht) | die Verschlüsselung des Panels scheitert; `Bond` zeigt `WEG: NEU KOPPELN` | neu koppeln; das Panel löscht zuerst seinen alten Schlüssel |
| das Panel verlor den Bond (`Bond löschen`) | `Bond` zeigt `KEIN BOND` | neu koppeln; das Modul ersetzt bei offenem Fenster den alten Schlüssel |
| Modul getauscht | das neue Modul hat keinen Bond; BINDUNG LÖSEN löscht den Schlüssel des alten | das neue Modul binden, koppeln |
| Panel getauscht | das Modul hält noch den Bond des alten Panels | ALLE LÖSCHEN am Modul, koppeln |
| 3 Bonds am Modul | das Modul zeigt `BONDS VOLL: ERST ALLE LÖSCHEN` | ALLE LÖSCHEN, koppeln |
| der Link endet während des Vergleichs | beide Seiten zeigen das gescheiterte Koppeln | neu koppeln |
| Modul-Firmware vor dem Bonding | das Koppeln scheitert | das Modul aktualisieren |
| Panel-Firmware vor dem Bonding | das Modul lehnt die eigenen Schreiben des Panels mit 0x80 ab | das Panel aktualisieren |

`ALLE LÖSCHEN` am Modul (2s halten) löscht jeden Bond und beendet den
Link. `Bond löschen` am Panel (2s halten) löscht den Schlüssel des Panels
für das Modul. Solange der letzte Frame des Moduls, egal wie alt, nicht
`SAFE` liest oder die Schiene oder ein Port an ist, nimmt weder das noch
`Modul koppeln` ein Halten, und BINDUNG LÖSEN wird abgelehnt; die Zeile liest
`MODULSIGNAL EIN: ERST MODULSIGNAL AUS` oder `SCHIENE/PORT AM MODUL AN: ERST ALLES AUS`,
denn ohne den Bond erreicht außer STOP, SAFE und den AUS kein Befehl des
Panels das Modul.

### Der Motorlauf des Panels

Ein Lauf von MOTOR & ESC, dessen Gasausgänge am Modul liegen
([Screens, MOTOR & ESC am Servo Modul](Screens-bench-de.md#motor--esc-am-servo-modul)),
schreibt über den Client des Panels (`srv_thr.c`):

| Write | Wann |
| --- | --- |
| SRV_THR, das Gas des Laufs und seine Ausgänge | sofort, wenn das Modul für den Lauf eingeschaltet ist, dann alle 50ms: 0, bis am Prüfstand MOTOR EIN ist, das Modul eine 0 genommen und der Lauf danach 0 verlangt hat oder ESC STICK seine erste Knüppelstellung; wieder 0 nach 150ms, in denen keines das Modul erreichte, bis der Lauf 0 verlangt; seq zählt um 1 hoch, läuft von 255 auf 0 über und beginnt auf jeder Verbindung bei 0 |
| SRV_THR mit 0 | sofort nach dem SRV_STOP eines Stopps und am Ende des Laufs; erneut nach einer Zeitüberschreitung; kein anderer Wert als 0, solange das Panel gestoppt steht |
| SRV_SUB Slot 0, BENCH-Register 0 bis 12, Periode 1 (50ms) | solange die Motoren des Laufs am Modul liegen; erneut 250ms nach einer Ablehnung (noch keine Karte auf der Verbindung gehalten), sofort nach einer Zeitüberschreitung und auf jeder neuen Verbindung |
| SRV_SUB Slot 1, SENSE-Register FLAGS (12), Periode 1 (50ms) | mit Slot 0, nach ihm, nach denselben Regeln: das Clip-Bit des INA228 neben seinen Messwerten |
| SRV_SUB Slot 0, Periode 0 | einmal, wenn die Motoren das Modul verlassen |
| kein SRV_THR, kein SRV_SUB | auf einem Link ohne Bond; jeder Wechsel des Bonds beginnt beide neu (seq 0, SUB geschuldet); das Ende des Bonds in einem Lauf ist ein Fehler: STOP gesetzt, sofort SRV_STOP, THROTTLE des Moduls 0 bei 150ms |

SRV_THR und SRV_SUB gehen nach STOP, SAFE und den Aus-Writes und vor
einem fälligen KEEPALIVE, solange der letzte jünger als 150ms ist. Im Lauf geht höchstens
ein anderer Write zwischen zwei THROTTLEs: ein nach einem anderen Write fälliges THROTTLE
geht vor allem außer STOP, SAFE und den Aus-Writes, ein SUB nur direkt nach einem THROTTLE;
bei 60ms je Write liegen zwei THROTTLEs höchstens 120ms auseinander. Ein geschuldetes THROTTLE von 0 wartet nie. Das Alter der Seite ist die Zeit seit ihrer Ankunft plus ihr eigenes
`age_ms`.

## Ein Central zur Zeit

Das Modul hält eine Bluetooth-LE-Verbindung. Ein Panel und ein Telefon sind nie
zugleich verbunden, zwei Panels auch nicht: wer zuerst verbindet, hält das Modul.
Solange er es hält, wirbt das Modul alle 1000ms einmal, mit denselben Daten wie
ohne Verbindung; nichts darin nennt das Panel. Einen zweiten Central, der
verbindet, weist es mit dem Trennungsgrund 0x14 ab und nimmt keinen seiner Writes
an. Es verlangt die Trennung alle 100ms erneut, bis die Verbindung weg ist
(`firmware/nodecore/ble/nc_link.h`). Ein Panel zeigt dann `VON ANDEREM GERÄT
BELEGT` in SETUP > WIRELESS, und die Serie eines Flugzeugs nennt es vor dem Start.
Es versucht es nach 1000ms erneut und verbindet, sobald das Modul frei ist. Ein
Panel, das neu startet, zeigt dasselbe, bis seine eigene alte Verbindung am Modul
abgelaufen ist.
Das Modul hält PANEL LOST,
wenn eine Verbindung endet, also beginnt der nächste Central an einem
Modul mit Signal AUS und allen Ausgängen aus. Ein ARM oder ACCEPT beendet das Halten: auf der
Karte des Moduls gehalten, oder ohne sie von einem Bond, solange APP MODE ein ist. Für jeden Central gelten
dieselben Regeln: sein KEEPALIVE, sein STOP, sein ARM über die Karte,
seine EIN nach der Karte.

Aktuelle Einschränkung: ein zweiter Central kann das Modul nicht
beobachten oder stoppen, solange der erste verbunden ist. Sein STOP
erreicht das Modul nur über seine eigene Verbindung. Der Bildschirm des
Moduls behält `SCHIENE AUS` und `PORT AUS` oder das `STOP` der RUN-Seite, die beim Druck wirken, welcher
Central auch verbunden ist.

## Die gelesenen Seiten

Die Zeilen ab PASS in der Tabelle von
[Die Verbindung zum Core2350B](Nodes-de.md#die-verbindung-zum-core2350b)
speisen den Bildschirm: PASS und PASS_STAT auf Board 3 und auf Board 4 ab
4.46, CHANNELS und CHANNELS_HI auf Board 4 vor 4.46 (es hat dort keine
PASS-Seite; mit PASS braucht der Bildschirm keinen befohlenen Puls), die
16 Register von POWER auf Board 4 ab 4.49 (13 ab 4.44, 6 davor; `RAIL_MA`
das letzte), `CRIT_MA` von POWER alle 500ms auf einer
Verbindung, die SRV_TRIP sandte, BENCH, solange ein Ausgang als Gas gebunden ist,
OUTPUTS und CHAN_CFG mit ihren HI-Hälften und PROG alle 1000ms auf
beiden. Mit PASS kommen etwa 220 Link-Frames je Sekunde hinzu (PASS
160, BENCH 65, solange ein Gas gebunden ist, PASS_STAT 16, OUTPUTS und
CHAN_CFG 32, PROG 1): bei
höchstens 17 Bytes je Frame und 10 Bit je Byte etwa 4% der Leitung mit
1MBaud.

Nur eine Antwort DATA geht in den Bildschirm. Ein Lesen, das NACK
BAD_PAGE beantwortet, ist eine Page, die der IOmcu nicht hat: die Zeile
zählt als gelesen, ihre Page liest sich 0 und wird nie als Messwert
gezeigt, und die Zeile bleibt bis zur nächsten IDENTITY fehlend. Fehlen
PASS oder PASS_STAT auf einem Board 4 mit 4.46, wie das
Konsolen-Image des Servo Modul(9x) antwortet, wechselt der Bildschirm zu CHANNELS und
CHANNELS_HI und dem befohlenen Puls, wie auf einem Board 4 vor 4.46. Jede
andere Antwort auf ein Lesen wird nicht genommen, und die Zeile wird zu
ihrer Periode erneut gelesen.

## Bilder und Sprache

Ein Bild wird alle 100ms gezeichnet und sofort nach einem Tipp oder einer
Änderung des Haltebalkens. Band, Graph und Kachelbereich werden nur
gezeichnet, wenn sich ihr Inhalt geändert hat, und nur Gezeichnetes geht
zur Anzeige. Das Bild von 153.600 Bytes liegt im PSRAM; ohne PSRAM oder
ohne Anzeige läuft das Modul ohne Bildschirm, und Verbindung, Regeln und
Heartbeat warten nicht auf ihn.

Die Texte folgen SPRACHE ([MENÜ](#menü)): `ENGLISH` und `DEUTSCH` gelten
auf jeder Seite, verbunden oder nicht; mit `VOM PANEL`, der Vorgabe, sind
sie englisch, außer ein verbundenes Panel hat LANG Deutsch geschrieben,
und englisch ohne Verbindung. `FAILSAFE`,
`STANDALONE`, `STOP`, `PASS-THROUGH` und `BENCH`
bleiben englisch.
