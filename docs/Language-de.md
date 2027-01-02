# Sprache der Oberfläche

[English](Language.md)

Die Oberfläche des Panels ist auf Englisch und Deutsch verfügbar. Wähle
unter SETUP > PANEL > Sprache zwischen ENGLISH und DEUTSCH. Die Wahl wird
zusammen mit dem Design übernommen; das nächste Bild erscheint ohne
Neustart in der gewählten Sprache. SPEICHERN legt die Wahl wie andere
Einstellungen im NVS (Non-Volatile Storage) ab.

![SETUP auf Deutsch](img/de/setup.png)

## Was der Sprache folgt und was nicht

| Folgt der Sprache | Bleibt, wie es ist |
| --- | --- |
| Beschriftungen, Namen und Hilfetexte der Einstellungen, Alarme im Band, Warnfelder, Ablehnungshinweise, die Details des Splash | die Begriffe unter [Begriffe, die Englisch bleiben](#begriffe-die-englisch-bleiben) |
| der TXT-Bericht (reiner Text) des Servotests, in der Sprache beim Start des Laufs | die CSV-Datei (Comma-Separated Values) des Servotests: Kopfzeile und die Wörter in ihren Zeilen (`test`, `phase`, `mode`), damit Werkzeuge jeden Lauf gleich lesen |
| die Hinweise und Ablehnungen der Stick-Programmierung, und die Familie und die Handgriffe eines ESC-Profils, wo das Profil sie auf Deutsch nennt (`family_de`, `action_de`) | Namen, Punkte und Werte der Profile des ESC (Electronic Speed Controller), die aus den Anleitungen stammen |
| | die Parameternamen des Programmers und ihre Werte, die der Firmware gehören, wie ihre Konfiguratoren sie zeigen; die Schalter und die Drehrichtung eines ESC von YGE sind übersetzt |
| | das Konsolen-Log |

Aktuelle Einschränkungen:

- Ein Alarm, der schon im Band steht, bleibt in der Sprache, in der er
  entstand, bis er ersetzt, weggetippt oder nach 30s (`UI_ALERT_SHOW_S`)
  gelöscht wird. Der gehaltene Alarm für einen Touch-Controller, der beim
  Start nicht antwortete, entsteht in der Sprache aus dem NVS und bleibt bis
  zum Neustart; ohne Touch lässt sich die Sprache bis dahin nicht ändern.
- Die Meldezeile von LOGS, etwa bei einem Fehler beim Öffnen oder Löschen
  oder nach erfolgreichem Löschen, behält ihre Sprache. Erst der nächste
  Öffnungs- oder Löschvorgang ersetzt oder leert sie.
- Der Titel eines schon offenen Tastenfelds oder einer Auswahlliste bleibt
  in seiner Sprache, bis es sich schließt.

## Zahlen

Die Seiten, der TXT-Bericht und die CSV verwenden in jeder Sprache den
Dezimalpunkt: 7.4V, 0.05A. Das entspricht der Darstellung am Sender, in den
ESC-Konfiguratoren und auf der Anzeige des Netzteils. Eine CSV mit
Dezimalkomma bräuchte ein anderes Feldtrennzeichen. Die deutschen Seiten
dieser Dokumentation schreiben im Fließtext das deutsche Dezimalkomma
(7,4V); ein Text, der vom Bildschirm zitiert wird, behält seinen Punkt
(`seit 1.5s kein Messwert`).
Die deutschen Seiten gruppieren die Tausender einer Zahl mit einem Punkt,
wie es die deutschen Bildschirme tun: 10.000ms, 1.228.800 Bytes. Ein
Leerzeichen oder ein Komma gruppiert dort keine Ziffern.
`tools/check_prose.py` schlägt bei einer deutschen Seite fehl, die es tut
(`thousands-de`); Code, Verweisziele und Adressen werden nicht gelesen.

## Begriffe, die Englisch bleiben

Das sind die Wörter, die ein Bediener am Sender, in einem ESC-Konfigurator,
in einer Anleitung oder einem Datenblatt findet, und STOP, das in jeder
Sprache gleich lautet.

- Die Bedienung STOP, SWEEP und PAUSE.
  Die Zeilen auf SERVO sind Deutsch, wo das Wort eine deutsche Entsprechung
  hat: TRIMMUNG, UMKEHREN, PULS MITTE; die Taste, die das Servo zur Mitte
  fährt, heißt ZENTRIEREN. HOLD bleibt als Phasenname des Servotests Englisch. PAUSED,
  der Sweep-Knopf eines angehaltenen Sweeps, ist ein Zustand und nicht die
  Bedienung und heißt PAUSIERT; PAUSE, die Bedienung, bleibt Englisch.
- Die Seitentitel: MOTOR & ESC, SERVO, SUPPLY, RECEIVER, LOGS, SETUP,
  BALANCE, OUTPUTS, SENSORS, SD CARD, WI-FI, FILES, UPDATES, UPDATE,
  PANEL UPDATE, ABOUT, BACKUP, LAYOUT, SEARCH, SETUP CODE,
  IOMCU, KST, HITEC, und LIVE, SWEEP, TEST und LIMIT RUN
  von SERVO; PLANE heißt MODELL, RUDDER heißt RUDER, RUDDER AUTO heißt RUDER AUTO und
  SERVO NODE heißt SERVO MODUL. Der Lauf selbst
  heißt im deutschen Fließtext Endlagenlauf. Die Titel der Busfehler-Seite sind übersetzt: CAN BUS FAULT
  heißt CAN-BUS-FEHLER und LINK LOST heißt VERBINDUNG VERLOREN. Eine Kachel, ein Tab des Streifens von LOGS und das Band des
  Bildschirms, den sie öffnet, tragen dasselbe Wort. Ein Hinweis, der eine
  Seite nennt, nennt sie beim Titel: "der Seite SUPPLY".
- Protokoll- und Modusnamen: DShot, PWM (Pulse-Width Modulation), PPM
  (Pulse-Position Modulation), OneShot, S.BUS, CAN (Controller Area
  Network), BLHeli_S, AM32, ESCape32, VESC, KISS, PD mini, AUTO, CV
  (Constant Voltage), CC (Constant Current), STANDARD PWM, HELI CYCLIC,
  ESC STICK, BUS OFF, und BENCH und SIM im Statusband.
- Die Tabs PASS, LOG, TEST und BUS von SERVO MODUL, seine Quellen
  PASS-THROUGH und BENCH, die Spaltenköpfe CH, PORT, DIFF und FRAMES, VIN,
  GLITCHES, und die Zustände und Auslösegründe der Schiene, wie die Register
  des IOmcu sie nennen (RUN, RAMP, FAULT, CRIT S4). Die übrigen Tabs und
  Köpfe sind deutsch: KANÄLE, VERSORGUNG, GRAFIK, QUELLE, VERPASST, ZUSTAND,
  SPANN.
- Die Parameternamen von YGE, darunter DIRECTION, F3C AUTOROTATION, KEEP MAH
  und BEC UP TO 12V. Ihre Werte sind deutsch: EIN, AUS, NORMAL, UMGEKEHRT.
- Die Begriffe des Fachs: Failsafe, Brown-out, Timing, Endpoint, Live,
  Online, Touch, Display, Pin, Slot, Slice, Pad, Resync, Bad tail, tx err,
  rx err, bus err, Frame, Upload, Build.
- Einheiten, darunter rpm (die Kachel RPM und ihre Einheit auf MOTOR & ESC)
  und rpm/V, die Stickpositionen MIN, MID und MAX und die Tastenbeschriftungen
  DEL, CLR und OK.
- Die Namen, die das Werkzeug des Herstellers den Einstellungen eines KST-
  oder Chaservo-Servos gibt, als Zeilen des Servo-Programmierers: DEAD BAND,
  MAX. DUTY, BOOST, STRETCH, SOFT START, NEUTRAL, PULSE LOWER, PULSE UPPER,
  LEFT ANGLE, RIGHT ANGLE, REVERSION und die Zeilen seines Tabs GESPERRT;
  dazu PORT, BACKUP und Pairing. Die Zeilen derselben Art der
  Hitec-Programmierung: DEAD BAND, SOFT START, NEUTRAL und SMART SENSOR.

## Ablehnungen

Ein Text, der sagt, dass etwas abgelehnt, fehlgeschlagen oder nicht möglich
ist, nennt, was geschah, und dann, was zu tun ist: `WAS: AUSWEG`. Der
Ausweg ist eine Handlung im Imperativ und nennt ein Bedienelement mit den
Wörtern des Bildschirms:
`Geht nicht an: Die Durchleitung ist aus. Schalte DURCHLEITUNG EIN.` Hätte ein Text
Ursachen mit verschiedenen Auswegen, hat jede Ursache ihren eigenen Text. Ein
Fehlercode oder ein Registername steht am Ende in Klammern oder im Log. Ein
READY-Schild behält seine 20 Zellen; ein Tippen darauf zeigt die lange Zeile.

`tools/check_texts.py --check` findet die Texte beider Texttabellen, die mit
mehr als 30 Zeichen "refused", "cannot", "not saved" und Ähnliches sagen und
keine Handlung nennen, auf Englisch oder auf Deutsch
(`tools/refusal_texts.py`). Eine Handlung ist ein Imperativ am Anfang des
Textes oder eines Satzteils nach ":" oder "."; auf Deutsch der ganze Imperativ
("Lege", nicht "einlegen"). Ein Text ohne Handlung steht mit seinem Grund in
`tools/check_texts_refusals.txt`: Das Panel handelt selbst, der Wert wird
nicht geschrieben, oder der Text daneben hat den Ausweg.

Ein Fehler sagt zuerst, was zu tun ist, dann warum. Dieselbe Prüfung zählt
Wörter (`tools/text_length.py`), in beiden Sprachen: höchstens 20 für einen
Alarm, eine Zeile des Bus-Fehler-Bildschirms und jeden Text, der etwas ablehnt,
höchstens 40 für den Kasten eines Felds im Band und die Erklärung einer Seite.
Eine Liste mit Ausnahmen gibt es nicht.

## Die Zustände auf Deutsch

Die vier englischen Wörter für Zustand und Taste sind auf den Bildschirmen
deutsch: EIN und AUS hinter dem Namen dessen, was geschaltet wird, wie in
NETZTEIL EIN. Das Englische behält die vier Wörter, ebenso das Protokoll, die
Register, die Konsole, die Log-Spalten und die Dateinamen.

| Englisch | Deutsch | Wo |
|---|---|---|
| HOLD 2s: ARM | 2s HALTEN: SERVO EIN, 2s HALTEN: MOTOR EIN | die Taste |
| DISARM | SERVO AUS, MOTOR AUS | die Taste |
| ARMED SERVO, ARMED MOTOR | SERVO EIN, MOTOR EIN | das Statusband; SIGNAL EIN bei beiden Rollen zugleich |
| SAFE | SICHER | das Statusband, solange die Verbindung steht, jede Versorgung als aus gelesen ist, kein Fehler ansteht, kein Programmierport belegt ist und am Servo Modul Schiene und Ports aus sind, die Schiene unter 500mV liegt, der PD mini eines Moduls mit Board 3 als aus gelesen ist und weder STOP noch Fehler ansteht (`ui_band_all_off()`) |
| SAFE | SIGNAL AUS | das Statusband in jedem anderen Zustand ohne Pulse: eine Versorgung ist an, oder etwas wurde nicht gelesen |

Ein Servo Modul mit Board 3 sagt in seinem Frame, dass sein PD mini als aus
gelesen ist ([Module](Nodes-servo-de.md)); mit einem älteren Stand des Moduls
bleibt das Statusband bei SIGNAL AUS. Board 4 hat keinen PD mini. Bei
beiden Boards sagt der Frame auch, wenn STATUS oder POWER nicht gelesen ist;
so lange bleibt das Statusband bei SIGNAL AUS. Der Bildschirm des Servo
Moduls folgt derselben Regel für die eigene Schiene und die eigenen Ports
(`nss_all_off()`). Das Dial kennt keine Versorgung und sagt SIGNAL AUS. Die
Wörter ändern kein Halten, kein STOP und keinen Ausgang.

`tools/check_literals.py` findet eines der englischen Wörter in einem
C-Literal, das ein Bildschirm zeichnet, `tools/check_texts.py` eines in einem
deutschen Text oder auf einer deutschen Seite. `tools/state_words.py`, Teil
derselben Prüfung, lässt SICHER nur in 3 benannten Einträgen der Tabellen zu
und findet "Halte EIN", denn das heißt "halte an".

## Glossar

Ein deutsches Wort je englischem Begriff, auf jeder Seite und im Bericht.

Die Tabelle schreibt `tools/gen_glossary.py` aus
`shared/text/glossary.tsv`. "Nicht" nennt die Wörter, die für den Begriff
nicht verwendet werden; "…" steht für weitere Buchstaben.
`tools/check_texts.py --check` findet sie in beiden Texttabellen, in den
ESC-Profilen und den Webseiten und im Fließtext der
Markdown-Seiten. Ein Wort in Großbuchstaben auf einer Seite nennt eine
Beschriftung oder ein Register und zählt nicht. Die Verwendungen, die im
Baum stehen, zählt `tools/check_texts_baseline.txt` je Datei: Eine
Verwendung mehr als die Zahl schlägt fehl. Eine Zahl der beiden Texttabellen
steht dort mit dem Grund, aus dem das Wort bleibt. Nach einer Änderung, die welche
entfernt, senkt `tools/check_texts.py --update` die Zahlen.

Ein Gerät des Prüfstands hat einen Namen. `tools/device_names.py`, Teil
derselben Prüfung, hält Panel, Module, Webseiten und Markdown-Seiten an die
Schreibweise des Glossars für Module und Platinen: `Servo-Modul` und `PD Mini`
schlagen fehl. Ein Web-Text, dessen Englisch ein Gerät nennt, nennt es auch auf
Deutsch.

Auf Deutsch heißt es die RCbench: Teile der RCbench, von der, zur, an der
RCbench. `tools/rcbench_gender.py`, Teil derselben Prüfung, liest jede
Textdatei des Repositorys außer `CHANGELOG.md` und schlägt bei einem
männlichen oder sächlichen Wort davor fehl, auch über einen Zeilenumbruch und
mit einem oder zwei Adjektiven dazwischen: `den RCbench`, `vom RCbench`,
`der fertige RCbench`. Zusammensetzungen wie `rcbench-Image` und Namen von
Dateien sind ausgenommen. Ein Pronomen im Satz danach findet das Werkzeug
nicht.

<!-- glossary -->
| Englisch | Deutsch | Bedeutung oder Gebrauch | Nicht |
| --- | --- | --- | --- |
| SAFE | SICHER, SIGNAL AUS | der Zustand ohne Pulse: SICHER nur, wenn auch jede Versorgung als aus gelesen ist, sonst SIGNAL AUS; nach dem Ausschalten "ist aus" | disarmed, SAFE, entschärf…, Modul sicher |
| ARMED | SERVO EIN, MOTOR EIN, SIGNAL EIN | der Zustand, in dem die Ausgänge ihren Sollwerten folgen: die Rolle steht vor EIN, SIGNAL EIN ohne eine; die Handlung ist "schaltet ein" | ARMED, ARMING, scharf…, schärf…, geschärft…, ungeschärft…, armt, armen |
| ARM, DISARM | SERVO EIN, SERVO AUS; MOTOR EIN, MOTOR AUS | die beiden Tasten, nach dem, was sie schalten; die Befehle auf der Leitung bleiben englisch; die des Servo Moduls sind MODULSIGNAL EIN und MODULSIGNAL AUS | ARM, ARM-…, DISARM |
| STOP | STOP | die Taste und ihr Befehl | STOPP |
| stop | Stopp | das Ereignis: ein Lauf oder die Ausgänge wurden gestoppt | |
| STOP latched | STOP GESETZT | STOP hat gewirkt und bleibt, bis er gelöst wird; eine Ablehnung lautet `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.` | STOP held, STOP is held, STOP active, STOP is active, STOP gehalten, STOP ist gehalten, STOPP gehalten, STOPP am Panel gehalten, STOP am Panel gehalten, STOP gesperrt, STOP am Panel gesperrt, STOP aktiv, STOP ist aktiv, STOP eingerastet, STOP ist eingerastet, eingerastete… STOP, gehaltene… STOP, Stopp eingerastet, STOP rastet, Stopp rastet, verriegelte… STOP, STOP verriegelt, gehaltene… Stopp, eingerastete… Stopp |
| reset a STOP | STOP LÖSEN | 2s halten: `2s HALTEN ZUM LÖSEN` füllt die 19 Zellen der STOP-Taste | clear… STOP, clear… the STOP, clear… a STOP, clear… the latched STOP, clear… a latched STOP, STOP löschen, STOP gelöscht, löscht den STOP, löscht einen STOP, löscht STOP, STOP aufheben, STOP aufgehoben, hebt den STOP auf, Zurücksetzen von STOP, STOP zurückgesetzt, Stopp aufheben, Stopp aufgehoben |
| emergency stop | Not-Aus | der Hardware-Taster in der Heartbeat-Leitung | E-STOP, ESTOP, kill switch, Notstopp, Not-Stopp, Notaus |
| hold, hold to … | halten, … halten | der Druck über 2s; nie ein Zustand | gedrückt halten, gedrückt gehalten |
| HOLD 2s TO … | 2s HALTEN ZUM … | die Beschriftung eines Haltens, das bestätigt, mit einem Verb (`2s HALTEN ZUM SCHREIBEN`); `2s HALTEN: ` steht vor dem, was ein Halten einschaltet oder startet (`2s HALTEN: NETZTEIL EIN`), und vor einer Wendung aus mehreren Wörtern (`2s HALTEN: OHNE SCHREIBEN VERLASSEN`) | |
| trip, current trip, voltage trip | Abschaltung, Überstrom, Überspannung | das Netzteil oder ein Port hat sich selbst abgeschaltet: als Zustand ABGESCHALTET | TRIPPED |
| lost | VERLOREN | die Antworten einer Verbindung oder eines Geräts bleiben aus | LINK GONE, NODE GONE, IOMCU GONE, PANEL GONE, RX GONE, LINK WEG, MODUL WEG, IOMCU WEG, PANEL WEG, RX WEG |
| bench | Prüfstand | das Panel, der IOmcu und was an ihnen angeschlossen ist | test stand, Bench, Teststand, Messplatz |
| BENCH | BENCH | eine Quelle: der Prüfstand steuert diesen Kanal, nicht der Empfänger | |
| Bank | Bank | eine GPIO-Bank des RP2350 oder eine Gruppe von 8 Kanälen, nie der Prüfstand | |
| IOmcu | IOmcu (der) | die Platine mit dem RP2350 | coprocessor…, co-processor…, Koprozessor…, Coprozessor… |
| panel | Panel | das Touch-Display mit dem ESP32-P4 | Bedienteil… |
| supply | Netzteil | der PD mini des Prüfstands, vom Panel eingestellt | PSU, PSUs, power supply, power supplies, Speisung, Speisungen |
| power, feed | Versorgung | was ein Servo, ein ESC oder eine Platine versorgt, gleich aus welcher Quelle | Stromversorgung, Stromversorgungen |
| rail | Schiene | die geschaltete Servospannung der IOmcu-Platine oder eines Moduls | Rail, Rails, Rail-…, …-Rail |
| port | Port | ein Anschluss für ein Servo oder einen ESC | |
| PROG PORT, programming port | PROG-PORT, Programmierport | einer der 4 Anschlüsse des IOmcu zum Programmieren: groß auf einer Seite, das Wort im Fließtext | programmer port, Programmieranschluss, Programmieranschlüsse |
| node | Modul (das) | ein Gerät des Prüfstands mit Funkverbindung: Leistungsmodul (power), Auswuchtmodul (balance), Winkelmodul (angle), Servo Modul (servo), Anzeigemodul (display) | Node, Nodes, Node-…, …-Node, …-Nodes |
| servo node | Servo Modul | das Modul, das Servos und Ports treibt, mit jeder Platine; Genitiv „des Servo Moduls“ | remote servo…, servo module, Servomodul…, Servo-Modul…, Servo-Fernmodul…, Remote-Servo…, Servo-Node… |
| servo node(9x) | Servo Modul(9x) | das Servo Modul mit Platine 4, 9 Servoports und eigener Schiene; kein Leerzeichen vor der Klammer, der Name wird nicht gebeugt; rsn9 nur als Code: eine Datei, ein Befehl, ein Build-Ziel | rsn9… |
| round node | rundes Modul | die Platine Waveshare 1.85 als Modul | Rundmodul… |
| power node | Leistungsmodul | liest Spannung und Strom mit einem INA228 | Power-Modul… |
| balance node | Auswuchtmodul | misst Schwingungen für AUSWUCHTEN | Wuchtmodul… |
| angle node | Winkelmodul | misst den Winkel eines Ruders | |
| display node | Anzeigemodul | zeigt die Messwerte des Prüfstands auf dem ES3C28P | |
| node scan | Modulsuche | | |
| Dial | Dial (das) | der Funk-Drehknopf, wie sein Hersteller ihn nennt | |
| M5Stack Dial | M5Stack Dial | die Platine des Dial | M5 Dial |
| JC3636K518C | JC3636K518C | die Drehknopf-Platine von Guition, kurz K518 | |
| rbmod carrier | rbmod-Carrier | die Platine, die das Modul RP2350-CAN trägt | rbmod-Träger… |
| PD mini | PD mini | das Netzteilmodul des Prüfstands, WeAct Studio PD Power Mini | |
| RP2350-CAN | RP2350-CAN | die Waveshare-Platine des IOmcu | |
| Core2350B | Core2350B | eine Waveshare-Platine des Servo Moduls | |
| ES3C28P | ES3C28P | die Platine des Anzeigemoduls und eines Servo Moduls | |
| INA3221 | INA3221 | der Stromsensor mit 3 Kanälen | |
| INA228 | INA228 | der Akkustromsensor | |
| AS5600 | AS5600 | der magnetische Winkelsensor | |
| link, NO LINK | Verbindung, KEINE VERBINDUNG | die CAN-Verbindung zum IOmcu und die Funkverbindung zu einem Modul; LINK bleibt auf dem Feld der Kopfzeile, und die Link-Page des Protokolls behält ihren Namen | Link, Links |
| protocol page | Page | eine Page mit Registern der Verbindung | |
| output | Ausgang | | |
| channel | Kanal | | |
| input, wiring | Eingang, Anschlüsse | der Eingang eines Netzteils; die Anschlüsse des PD mini | |
| pack, cell | Akku, Zelle | | |
| device under test | Prüfling | | |
| model | Modell | ein Flugmodell, ein ESC-Produkt | |
| terminator, branch | Abschluss, Stichleitung | eines Busses | |
| probe | Testframe | des CAN-Selbsttests | |
| firmware, install, download | Firmware, installieren, laden | laden ist das Halten des Panel-Updates | |
| screen | Seite | eine Seite der Oberfläche | |
| screen, display | Bildschirm | das Glas eines Geräts | |
| board | Platine | eine Leiterplatte; Board nur in Produktnamen und als „Board 4“ | |
| card | Karte | | |
| setting | Einstellung | ein Eintrag in SETUP | |
| OPTIONS | OPTIONEN | die eigenen Einstellungen einer Seite | |
| ADVANCED | ERWEITERT | die Überschrift über den Zeilen einer Liste, die kaum jemand ändert | |
| defaults | Vorgaben | | |
| GRAPH, plot, table | GRAFIK, Grafik, Tabelle | Reiter und Spalten | GRAPH |
| POWER, SOURCE | VERSORGUNG, QUELLE | der Reiter von SERVO MODUL für die Versorgung der Ports, und die Quelle eines Kanals; POWER in Watt ist LEISTUNG | POWER, SOURCE |
| separator, row, column | Trennzeichen, Zeile, Spalte | | |
| ON, OFF | EIN, AUS | | |
| NORMAL, REVERSED | NORMAL, UMGEKEHRT | eines Motors | REVERSED |
| MISSED | VERPASST | Pulse | MISSED |
| VOLT | SPANN. | ein Spaltenkopf | VOLT |
| LINKED | VERBUNDEN | die Sicht des Servo Moduls auf das Panel | LINKED |
| FAULT | FEHLER | ein Zustand | |
| refused | abgelehnt | | |
| SILENT | KEIN SIGNAL | das Urteil des RECEIVER | |
| press, hold | DRÜCKEN, HALTEN | die Bildschirmtaste des Dial (`DRÜCKEN: ÖFFNEN`, `HALTEN: ZURÜCK`) | |
| save, reset, apply, close | speichern, zurücksetzen, übernehmen, schließen | | |
| cancel, abort | abbrechen | | |
| start | starten | START auf einem Knopf | |
| acknowledge, confirm | bestätigen | | |
| refresh, rescan, SCAN AGAIN | aktualisieren, AKTUALISIEREN | eine Liste | |
| set point | Sollwert | | |
| commanded pulse | SOLL-PULSBREITE | SERVO, COMMANDED: wie PULS MIN, PULS MITTE und PULS MAX; die Zeile SET des Netzteils heißt SOLL | |
| current limit | Strombegrenzung | | |
| cap | Grenze | Obergrenze nur für das obere Ende eines Paars | |
| step | Stufe | des Netzteils | |
| threshold | Schwelle | | |
| reading | Messwert | | |
| EFF | WIRK. | die Schätzung des Antriebsstrangs auf MOTOR & ESC, LIVE | |
| peak | Spitze | max auf einer Karte | |
| zero, RESET MAX | Nullpunkt, MAX LÖSCHEN | die genommene Neutrallage | |
| simulated, modelled | simuliert | vom Panel berechnet | |
| throttle | Gas | | |
| run | Lauf | | |
| report | Bericht | | |
| pass, fail, aborted | bestanden, nicht bestanden, abgebrochen | ein Urteil | |
| idle current, holding current | Ruhestrom, Haltestrom | | |
| travel, travel time | Weg, Stellzeit | | |
| stall | blockieren | | |
| movement, dwell, settle | Bewegung, Haltezeit, Einschwingzeit | | |
| PAUSED | PAUSIERT | die Sweep-Taste eines pausierten Sweeps | |
| speed, speed limit, range | Tempo, Tempogrenze, Bereich | des Servotests und eines programmierten Servos | |
| horn, servo horn, servo arm | Servohorn, Horn | der Hebel auf der Abtriebswelle eines Servos | Ruderhornweg…, Ruderhörner… |
| control horn, rudder horn | Ruderhorn | das Horn, das an einem Ruder klebt und an dem das Gestänge endet | |
| surface | Ruder | die Rolle eines Ausgangs | |
| deflection, trailing edge, hinge line | Ausschlag, Hinterkante, Scharnierlinie | eines Ruders | |
| frame rate | Pulsrate | eines Servos | |
| log, log run | Aufzeichnung, Aufzeichnungslauf | eine Aufzeichnung | |
| servo programmer | Servoprogrammierung | | |
| NOT READ | NICHT AUSGELESEN | das Gerät wurde noch nicht gefragt | NICHT GELESEN, noch nicht gelesen |
| connect, disconnect, read, write | verbinden, trennen, auslesen, schreiben | ein Gerät | |
| restore | zurückspielen | ein Backup auf ein Servo | |
| enable | freigeben | das Schreiben auf ein Servo | |
| release | freigeben | einen gehaltenen Programmierport (PORT FREIGEBEN) | |
| series, classic | Serie, klassisch | von Servos | |
| record | Vermerk | eines unterbrochenen Schreibens | |
| store, stored | speichern, gespeichert | ein Backup | |
| verify | prüfen | ein Servo gegen das Gelesene | |
| locked | gesperrt | ein Wert, der gezeigt und nicht geschrieben wird | |
| binding, bind | Zuordnung, zuordnen | die Rolle eines Pins | |
| beep | Piepton | | |
| item, value | Punkt, Wert | eines ESC-Menüs | |
| entry, power-up | Einstieg, Einschalten | in ein ESC-Menü | |
| manual step, MANUAL INTERVENTION REQUIRED, MANUAL | Handgriff, MANUELLER EINGRIFF NÖTIG, MANUELL | am ESC; MANUAL ist ein Schild | |
| DONE | ERLEDIGT | ein Handgriff bestätigt | |
| floor | Grund | des Stroms, Stick-Programmierung | |
| Wi-Fi | WLAN | | |
| network, home network, network name, hidden network | Netzwerk, Heimnetz, Netzwerkname, verstecktes Netzwerk | | |
| access point | WLAN-Hotspot | das eigene WLAN des Panels | |
| access code | Zugangscode | | |
| IP address | IP-Adresse | | |
| forget, unbind | löschen | ein gespeichertes Netz, ein gebundenes Gerät | |
| upload, download | hochladen, herunterladen | | |
<!-- /glossary -->

Eine Beschriftung ist ein Substantiv, wo ein Substantiv reicht. Eine
Anweisung spricht den Bediener im Imperativ mit du an (Prüfe, Tippe, Halte);
kein "Sie". Eine
Beschriftung in Großbuchstaben schreibt ß als SS (SCHLIESSEN, GRÖSSE); Text
in gemischter Schreibung schreibt ß. Das große ẞ (U+1E9E) ist nicht in den
Fonts.

## Die Kodierung

Jeder Text ist UTF-8 (Unicode Transformation Format, 8 Bit), vom C-Quelltext
bis zum TXT-Bericht auf der Karte. `gfx` dekodiert ihn, und ein Codepoint ist
eine Zelle:

- Die sechs Text-Fonts enthalten druckbares ASCII (American Standard Code
  for Information Interchange, 0x20 bis 0x7E), das Gradzeichen ° (U+00B0),
  die sieben deutschen Buchstaben Ä Ö Ü ß ä ö ü (U+00C4, U+00D6, U+00DC,
  U+00DF, U+00E4, U+00F6, U+00FC) und das Ohmzeichen Ω (U+03A9), je 104
  Glyphen. Die beiden Ziffern-Fonts enthalten nur Ziffern und
  Satzzeichen.
- Ein Widerstand wird mit Ω geschrieben, in den Texten der Bildschirme, den
  Einheiten der Einstellungen und den `.TXT`-Berichten: `120Ω`, `2.2kΩ`,
  `100.0mΩ`, `uΩ` für den Shunt des INA228. Das O der Fonts sieht einer
  Null ähnlich, `120Ohm` läse sich als `1200hm`.
  `every_string_writes_the_ohm_as_its_sign` in `test_text` schlägt bei einem
  `Ohm` oder `ohm` in einem davon fehl.
- Die Fonts 10x20, 12x24 und 20x36 haben Versalhöhen von 12, 15 und 23px und
  zeichnen jedes Glyph innerhalb der Zelle; sonst schlägt
  `gen_font.py --check` fehl. Der Ziffern-Font 32x44 (Versalhöhe 40px)
  schneidet am Zellenrand Tinte in sechs Zeichen ab: `#` 5px, `$` 16px,
  `(` 12px, `)` 12px, `,` 23px und `/` 6px (Pixel mit Deckung ab 128
  außerhalb der Zelle). `gen_font.py --check` gibt diese Zahlen aus.
- Ein Codepoint, den ein Font nicht enthält, erscheint als `?`. Ein Byte,
  das keine gültige Folge beginnt, eine abgeschnittene Folge und eine
  überlange Form sind je ein `?`, und der Dekoder liest nie über das
  Endezeichen hinaus.
- Eine Breite ist Zellen mal Zellbreite: `gfx_text_width()` und
  `gfx_text_cells()` zählen Codepoints, und `gfx_text_prefix()` liefert die
  Bytelänge der ersten n Zellen, damit ein Schnitt zwischen zwei Zeichen
  fällt.
- Die Kapazität eines Puffers wird in Bytes angegeben. Jeder der oben
  aufgeführten deutschen Buchstaben belegt zwei Bytes. Das Alarmband fasst
  `UI_ALERT_MAX`: 128 Bytes einschließlich Endezeichen.

UTF-8 hält die Tabellen im Quelltext lesbar und ermöglicht die korrekte
Darstellung des Berichts in einem PC-Editor. Anders als bei einer
Ein-Byte-Codepage darf die Textbreite nicht aus `strlen()` abgeleitet
werden. Die Seiten müssen dafür die oben genannten Funktionen verwenden.

## Die Tabellen

Jeder Text, den die Oberfläche in der Sprache des Bedieners zeigt oder
schreibt, ist ein Eintrag in `shared/text/include/ui_text.def`, mit seinem
Englisch und seinem Deutsch nebeneinander, jedes in einer eigenen Zeile:

```c
UI_TEXT(PL_GRP_PROG_PORT, 40,
    "PROG PORT SERVOS",
    "SERVOS AM PROG-PORT")
```

| Eintrag | Enthält |
| --- | --- |
| `UI_TEXT(ID, cells, en, de)` | einen Text einer Seite, `TR(ID)`, und die Zellen seines Feldes, wo kein Screenshot ihn zeigt (0, wo `--fit` ihn misst) |
| `UI_SETTING_LABEL(SET_..., en, de)` | den Namen einer Einstellung |
| `UI_SETTING_HELP(SET_..., en, de)` | den Hilfetext einer Einstellung |
| `UI_SETTING_CATEGORY(SET_CAT_..., en, de)` | den Namen einer Kategorie |
| `UI_OPTIONS(name)`, `UI_OPTION(en, de)`, `UI_OPTIONS_END(name)` | die Optionen einer Auswahl-Einstellung, eine Zeile je Option in ihrer Reihenfolge |
| `UI_SERVO_TEXT(SERVO_STR_..., en, de)` | die Wörter des Servotests und seines TXT-Berichts |
| `UI_WEB_TEXT(P_..., en, de)` | die WLAN-Seite des Panels |

`NULL` in der deutschen Spalte zeigt das Englische: die Einträge des
Servotests mit leerem Englisch und die Optionen, die in jeder Sprache
dasselbe Wort sind (die Namen der Sprachen, Adressen, Kanäle, Baudraten,
`STABLE` und `TESTING`, `PULL-UP` und `PRECHARGE`). Ein übersetztes Format
wandelt dieselben Argumente in derselben Reihenfolge wie sein Englisch.

Die Tabelle bleibt in einer Datei, die in `tools/check_sizes.txt` steht.
Jede einbindende Datei definiert zuerst die benötigten Makros. Die Tabelle
definiert die übrigen Makros leer und hebt am Ende alle Makrodefinitionen
auf. Nur
Einträge `UI_TEXT` stehen unter einer Bedingung, `#ifdef
RCBENCH_TOUCH_INJECTOR`, und das Define kommt mit dem Include-Pfad von
`shared/text`, sodass jede Datei, die die Tabelle liest, dieselben Einträge
sieht; `test/tools/test_merge_texts.py` schlägt bei jedem anderen Eintrag
unter einer Bedingung fehl.

| Datei | Liest |
| --- | --- |
| `shared/ui/include/frame/ui_text.h` | die IDs `TX_` |
| `shared/ui/frame/ui_text.c` | Englisch und Zellen der Texte der Seiten, die Tabellen jeder anderen Sprache und die Suche: `TR(ID)`, `ui_setting_label()`, `ui_servo_str()` und die übrigen |
| `shared/settings/settings_text.c`, `settings.c`, `settings_opts.h` | das Englisch der Einstellungen: Namen, Hilfetexte, Optionen, Kategorien |
| `shared/servo/servo_str.c` | das Englisch des Servotests, das auch die CSV nutzt |
| `shared/webaccess/wa_page.c` | Englisch und Deutsch der WLAN-Seite |

Die Wörter auf den eigenen Bildschirmen der Module stehen daneben in einer
Tabelle derselben Form, `shared/text/include/node_text.def`. Jedes ihrer
Makros hat einen Leser, sodass das Image eines Moduls die Texte seiner
eigenen Seiten linkt; die Wörter der runden Anzeigen sind die Einträge
`UI_DIAL_TEXT` von `ui_text.def`. Ein Image des ESP32-C6 hat keine Anzeige
und linkt keine.

| Eintrag | Gelesen von | Seiten |
| --- | --- | --- |
| `UI_NODE_TEXT(NS_TX_..., en, de)` | `firmware/node/main/screen/node_text.c`, `ns_text(lang, ID)` | das Anzeigemodul, das 1.85- und das 1.69-Modul |
| `UI_NODE_SRV_TEXT(NSS_T_..., en, de)` | `firmware/node/main/servo_screen/node_srv_view.c`, `nss_text(ID, lang)` | das Servo Modul |
| `UI_NODE_NOTE(NSR_N_..., en, de)` | `firmware/node/main/servo_screen/node_srv_rail.c` | das abgelehnte Einschalten am Servo Modul |

Ein deutsches `NULL` zeigt auch dort das Englische, und `tools/texts.py`
kennzeichnet den Text mit `EN only`. `test_node_text` hält die Tabelle an die
Regeln unten, und die Suite jeder Seite prüft, dass ihre Texte passen.
`tools/check_literals.py --check` schlägt bei einem Paar aus Englisch und
Deutsch in einer C-Quelle außerhalb der beiden Tabellen fehl: ein Array
`[n][2]`, ein Array `[2]` mit der Sprache als Index, beide Seiten eines `?`,
das nach `de`, `..._LANG_DE` oder `..._LANG_EN` fragt, zwei `return` nach
einem `if`, das nach einem davon fragt, und die Felder `en` und `de` einer
Struktur, die dieselbe Datei deklariert. Die Gründe, die
der IOmcu für eine abgelehnte oder abgeschaltete Schiene nennt, bleiben am
Modul und am Panel englisch: Es sind die Namen der Konsole
(`shared/link/link_pw_names.c`).

Die sechs Text-Fonts enthalten druckbares ASCII (0x20 bis 0x7E), das
Gradzeichen °, die 7 deutschen Buchstaben Ä Ö Ü ä ö ü ß und das Ohmzeichen Ω. Jeder andere Codepoint erscheint als
`?`, ebenso ein Byte, das keine gültige UTF-8-Folge beginnt.
`every_drawn_string_has_its_glyphs` in `test_text` hält jeden Text der
Tabelle, den das Panel zeichnet, in jeder Sprache an diese Menge und an
gültiges UTF-8. Die WLAN-Seite zeichnet der Browser; für sie gilt das
nicht. Ein deutscher Eintrag `NULL` zeigt auch dort sein Englisch
(`test_wa_page_de`).

### Die Webseiten

Der Konfigurator, der Flasher, der Log-Viewer und der Inlay-Creator halten
ihre eigenen Texte in ihren Quellen, ein Paar je Text: `key: ['English',
'Deutsch']` in `i18n.ts` und `{ en, de }` beim Teil oder bei der Prüfung in
`configurator/core/catalogue.ts`. Die Wi-Fi-Seite des Panels und ihr
Dateimanager nehmen alle Texte aus `ui_text.def`.

Eine Webseite geht mit jedem Merge online, das Panel bekommt ein neues Wort
mit einem Release. Eine Seite, die eine Taste nennt, nimmt das Wort deshalb
aus der Tabelle eines Releases:

```ts
t(`tap ${EN.PNODE_ROW_SCAN}`, `tippe ${DE.PNODE_ROW_SCAN}`)
```

| Seite | Ihre Wörter kommen aus | Release |
| --- | --- | --- |
| Konfigurator | `configurator/core/panel_words.ts` | das von `configurator/package.json` |
| Flasher | `flasher/src/panel_words.ts` | das stabile Release, das die Seite zuerst anbietet |
| Log-Viewer | `viewer/src/gen/` | keines: Die Wörter benennen die eigenen Kennzahlen und Tabs des Viewers und folgen `main` |
| Inlay-Creator | - | nennt kein Bedienelement des Panels |

- `python3 tools/gen_panel_words.py` schreibt die beiden Dateien, `--check`
  vergleicht sie mit dem Tag. Es listet jedes genannte Wort, das `main` anders
  schreibt als das Release oder nicht hat, und endet mit 0.
- Ein Dial oder ein Modul zeigt Englisch, bis ein Panel ihm eine Sprache gibt:
  Beide Texte nennen, was es zeigt, als `${FRESH.DIAL_NOT_BOUND}`.
- Ein Wort des Panels in Großbuchstaben, das in beiden Sprachen gleich ist,
  steht als Literal und hat eine Zeile in `tools/panel_words_literal.tsv`. Mit
  einer ID in der Zeile schlägt die Prüfung fehl, wenn das Release ein anderes
  Wort zeigt. Eine Beschriftung in Kleinbuchstaben, die als Literal steht,
  wird nicht gefunden.
- `python3 tools/check_web_texts.py --check` schlägt bei einem Text der vier
  Seiten fehl, der nur in einer Sprache steht.

## Einen Text hinzufügen

```bash
python3 tools/texts.py find stop latched      # jeder Text, der den Wörtern ähnelt, in beiden Sprachen, und die Seiten, die sie enthalten
python3 tools/texts.py show RDY_TAG_STOP      # ein Text: Zellen, wer ihn nutzt, die Wörter des Glossars darin
python3 tools/texts.py preview SVN_TAB_GRAPH  # die Ansichten, die ihn zeichnen, EN und DE, nach build/texts/SVN_TAB_GRAPH/
python3 tools/texts.py check                  # die Prüfungen für die Texte, die gegen origin/main geändert sind
```

`find` nennt die ähnlichsten Texte zuerst: Nimm einen vorhandenen Eintrag
statt eines zweiten. Es liest beide Texttabellen, die ESC-Profile und die
Webseiten; ein Text außerhalb der Tabellen heißt
`path:key`. `preview` braucht einen C-Compiler und Pillow und rendert das
Panel, das Dial und die Module; für eine Webseite nennt es den Befehl, der
sie zeigt. `check` nimmt mit `--base` einen anderen Branch und gibt mit
`--list` seine Befehle aus. Es endet mit 0, wenn jede Prüfung bestanden ist,
mit 1, wenn eine fehlschlägt, und mit 2, wenn ein Programm fehlt. Unter
Windows laufen die Befehle in Git Bash mit `python`.

- Ein Eintrag steht im Abschnitt der Seite, die ihn zeichnet, Englisch
  zuerst: `UI_TEXT(ID, cells, "English", "Deutsch")`. `cells` ist die
  Breite des Feldes in Zellen seines Fonts, wo kein Screenshot den Text
  zeigt, und 0, wo eine gerenderte Ansicht ihn zeigt. Ein Formatstring
  mit angegebener Breite wird formatiert an ihr gemessen:
  `test_text_formats` füllt jede Umwandlung mit ihrem breitesten Argument,
  8 Zellen für `%s` und 4 Ziffern für `%u`, oder mit den Argumenten, die
  seine Tabelle `k_args` für den Eintrag nennt. Ein umbrochen gezeichneter
  Text gibt die Zellen aller seiner Zeilen an.
- `TR(ID)` zeichnet ihn. Name und Hilfetext einer Einstellung sind ein
  Eintrag `UI_SETTING_LABEL` und ein Eintrag `UI_SETTING_HELP` für ihre
  ID `SET_`; eine Optionsliste ist ein Block `UI_OPTIONS`, den
  `ENUM_OPTS(name)` in `shared/settings/settings_schema.c` an seine Einstellung
  bindet.
- Zahl und Einheit stehen in beiden Sprachen ohne Leerzeichen: `40s`,
  `6.00V`, `%ums`, `%.2fV`, `100%`, `180°`. Ein Wort nach einer Zahl behält
  sein Leerzeichen: `3 Servos`.
- `test_text` schlägt fehl bei einem Eintrag ohne Deutsch, bei
  einem deutschen Format, das andere Argumente wandelt als sein Englisch,
  bei einem Text, der breiter ist als seine angegebenen Zellen, bei einem
  Buchstaben, den die Fonts nicht enthalten, bei einem Byte, das kein
  gültiges UTF-8 ist, und bei einer ID `SERVO_STR_`, deren Englisch leer
  ist, wo es das nicht sein soll. `servo_str.c` lässt sich nicht kompilieren, wenn die Zahl
  der Einträge `UI_SERVO_TEXT` von `SERVO_STR_COUNT` abweicht.

Ein Branch, der die Texte noch in der Form mit mehreren Dateien hat
(Englisch in `shared/ui/include/ui_text.def` und im Schema der
Einstellungen, Deutsch in `shared/ui/ui_text_de.c`), wird mit
`tools/merge_texts.py` gemergt:

```bash
git merge --no-commit origin/main
python3 tools/merge_texts.py merge "$(git merge-base HEAD origin/main)" origin/main
```

Das Werkzeug wandelt beide Seiten des Merges um und übernimmt die
Textänderungen des Branches mit einem Drei-Wege-Merge in die Tabelle; eine
Änderung, die beide Seiten an denselben Zeilen gemacht haben, bleibt mit
Konfliktmarkierungen stehen.

## Die Passprüfungen

```bash
python3 tools/render_ui.py --fit
```

baut den Renderer mit `GFX_TEXT_TRACE`, zeichnet mehr als 1.000 Ansichten auf
Englisch und auf Deutsch und schlägt fehl, wenn ein Text in einer der beiden
Sprachen

- breiter ist als die Box, die `gfx_text_in()` bekam,
- am Rand des Bereichs abgeschnitten wird, in dem er steht, außer in einer
  Ansicht der Bildschirmhilfe (`help-...`) am Rand der freien Hälfte zum
  Hilfefeld hin, das den Rest der Seite absichtlich verdeckt,
- über die gefüllte Form hinausläuft, auf der er steht,
- einen anderen Text des Bildes überlappt,
- in einer Ansicht der Bildschirmhilfe unter einer Nummernmarke liegt: Es
  zählen die Zeichen, auf ihren Bereich beschnitten, ohne je 2px oben und
  unten, außer eine vor der Marke gezeichnete Fläche verdeckt sie, oder
- von einer später gezeichneten Fläche übermalt und nicht neu
  gezeichnet wird. Nur die Zeichen zählen: eine Fläche über den Leerzeichen,
  mit denen eine Beschriftung aufgefüllt ist, ist kein Befund. OUTPUTS mit
  offener Protokollliste (`outputs-protocol`) ist ausgenommen, weil die
  Liste die Pins daneben absichtlich verdeckt.

Vorübergehend akzeptierte englische Überläufe stehen in `KNOWN_OVERFLOWS`
mit Ansicht, Text und Messwert. Die Liste ist leer. Ein gelisteter Befund
wird als `known` ausgegeben und lässt die Prüfung nicht fehlschlagen.
Dasselbe gilt für einen wortgleichen deutschen Befund zum selben Text an
derselben Stelle. Fehlt ein gelisteter Überlauf im Ergebnis, schlägt die
Prüfung fehl, bis der Eintrag entfernt wird. Sie schlägt auch fehl, wenn
ein Text keine angegebene Breite hat und von keiner Ansicht gezeichnet
wird: einer, den keine Ansicht nachschlägt, und einer, den Ansichten
nachschlagen, ohne ihn zu zeichnen. Ein Text gilt als gezeichnet, wenn der
längste Teil zwischen seinen Umwandlungen im Text einer Ansicht steht, die
ihn nachschlägt.

```bash
python3 tools/check_formats.py
```

kompiliert `shared/` mit jedem Aufruf von `TR()` und jedem Wort des Berichts
durch sein englisches Literal ersetzt, unter `-Wformat=2
-Wformat-nonliteral -Wformat-signedness`, und schlägt bei jeder Warnung
fehl: jedes englische Format passt zu den Argumenten seines Aufrufs. Das
Verzeichnis `firmware/panel/main/` des Panels liegt nicht in `shared/` und ist
nicht abgedeckt.

`test_text` deckt den Rest ab: jede ID hat Deutsch, jedes deutsche Format
wandelt, was sein Englisch wandelt, jeder Text mit angegebener Breite passt
in jeder Sprache hinein, Alarme und Splash-Details passen in ihre Puffer,
übersetzte Einstellungen passen in SETUP und die Optionslisten, und Spalten
und Beschriftungen des Berichts stehen bündig.

`tools/check_docs.py` schlägt fehl, wenn eine deutsche Wiki-Seite in
Backticks das Englische eines Textes zitiert, den der Bildschirm deutsch
zeigt: einen Text der Oberfläche, die Ausgabe eines Formats, mit Zahlen oder Text
an der Stelle seiner Umwandlungen, Name, Hilfetext, Option oder Kategorie einer Einstellung oder
ein Wort des Servotests, auch ein Zitat, das über zwei Zeilen umbricht.
Fließtext ohne Backticks wird nicht geprüft: Er nennt auch
Protokoll-Pages, Befehle an das Netzteil und Beschriftungen der Platine, die
ein Wort mit einer Beschriftung der Oberfläche teilen.

## Eine Sprache hinzufügen

Eine Sprache ist eine weitere Spalte in jedem Eintrag der Tabelle: mehr
als 6.000 Einträge mit ID und mehr als 100 Optionen, einige davon mit leerem Englisch.

1. Ergänze die Spalte in jedem Eintrag von `shared/text/include/ui_text.def`
   und den Parameter in jedem Makro, das eine Spalte liest: 8
   leere Vorgaben am Kopf der Tabelle und 24 Zeilen `#define` in 9 Dateien
   (`ui_text.h`, `ui_text.c`, `settings.c`, `settings_text.c`,
   `settings_opts.h`, `servo_str.c`, `wa_page.c`, `dial_text.h`,
   `dial_text.c`). `NULL` zeigt das Englische.
2. Trage `UI_LANG_xx` in `ui_lang_t` in `shared/ui/include/frame/ui_text.h` ein
   und den Eigennamen der Sprache an derselben Stelle in die Optionsliste
   `language`.
3. Kopiere den deutschen Block in `shared/ui/frame/ui_text.c` (`DE()`, seine
   Tabellen und `ui_lang_de`) für die neue Spalte. Trage `ui_lang_xx` in
   `k_langs` und seine Deklaration in `ui_text.h` ein.
4. Ein Buchstabe, den die Text-Fonts nicht enthalten, kommt in die Liste in
   `FONTS` in `tools/gen_font.py`, und `python3 tools/gen_font.py` erzeugt
   sie neu. Jeder Buchstabe belegt ein Byte je Pixel in jedem der sechs
   Text-Fonts: 72, 128, 200, 288, 448 und 720 Byte in den Fonts 6x12, 8x16,
   10x20, 12x24, 16x28 und 20x36, zusammen 1.856 Byte.
5. Trage die Sprache in `LANGS` in `tools/render_ui.py` und im Argument von
   `test/host/render_screen.c` ein. Führe dann
   `python3 tools/render_ui.py --fit` und `python3 tools/render_ui.py`
   aus.
6. Erweitere `german_has_every_string` in `test/host/test_text.c` auf die
   neue Tabelle, ergänze ihre Spalten in `shared/text/glossary.tsv` und
   übersetze diese Seite.

Die Python-Werkzeuge lesen die Tabelle über `tools/textdb.py`, das die
englische und die deutsche Spalte nach ihrer Position nimmt, ebenso die
Prüfung der Servo-Bedienelemente in `configurator/core/test/help.test.ts`. Die WLAN-Seite wählt ihre Sprache
über einen Schalter, `wifi_access_set_german()`, ein ESC-Profil trägt
seine Familie und seine manuellen Schritte auf Englisch und auf Deutsch
(`family`, `family_de`, `action`, `action_de`), und das M5Stack Dial nimmt
seine Sprache aus dem Sprachfeld des SCREEN-Pakets, 0 Englisch oder 1
Deutsch (`DK_LANG_EN`, `DK_LANG_DE` in `protocols/dialknob`); keines davon
nimmt eine dritte Sprache ohne eigene Änderung.
