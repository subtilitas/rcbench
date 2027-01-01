# Sicherheit

<sub>[English](Safety.md) · **Deutsch**</sub>

Diese Seite beschreibt, wie der Prüfstand anhält, welche externe Schaltung
der Entwurf voraussetzt und welche Verhaltensweisen beabsichtigt sind.

Das Projekt ist in Entwicklung. Die Spalte Stand unten nennt, was gebaut
ist.

## Stoppmechanismen

| Mechanismus | Deckt ab | Stand |
| --- | --- | --- |
| Der Heartbeat bleibt aus | das Panel hängt, wird zurückgesetzt, hat einen Brown-out oder ist abgesteckt; STOP ist gedrückt | an beiden Enden erzeugt und überwacht; das Monoflop, das er steuert, ist nicht bestückt |
| Stille-Watchdog des IOmcu, 200ms | der Link ist in einer der beiden Richtungen tot | gebaut und getestet |
| Schleifen-Watchdog des IOmcu, 500ms | Core 0 des IOmcu bleibt in seiner Hauptschleife stehen: ein Fault, ein `panic()`, eine Schleife ohne Ende | gebaut; die Entscheidungen sind auf dem Host getestet (`test_loop_watch`, `test_reset_cause`) |
| STOP-Kommando über den Link | ein bewusster Stopp, quittiert und gemeldet | geschrieben |
| Watchdog der Render-Schleife, 1000ms | die Render-Schleife des Panels bleibt stehen, während SERVO oder MOTOR EIN ist, ein Lauf von SERVO an einem Port des Servo Moduls anfragt oder läuft, ein Lauf von TEST auf SERVO MODUL über PREP hinaus ist, das Servo Modul Signal EIN, `ARM ASK` oder einen Wechsel meldet oder seine Einschaltkarte wartet, egal was es begann (MODULSIGNAL EIN eingeschlossen), der Ausgang des Netzteils an ist oder die 5V der Programmierports auf dem Carrier an sind | gebaut; die Entscheidung ist auf dem Host getestet (`test_frame_watch`) |

Ein Druck auf STOP stoppt den Heartbeat, schaltet im eigenen
Ausgangsmodell des Panels die Pulse aus und schreibt ARM = 0 auf die Control-Page.
Bei bestehender Verbindung schreibt das Panel ARM und THROTTLE bei jedem
Poll alle 50ms. Beim angeforderten Einschalten von SERVO oder MOTOR wartet es, bis der
IOmcu den Heartbeat als vertrauenswürdig meldet. Dann schreibt es CLEAR
(0x5AFE) separat und anschließend ARM, THROTTLE und MOTOR_POLES in einem
Frame. Beantwortet der IOmcu einen der beiden Schreibvorgänge mit NACK
(negative Quittung), bleiben SERVO und MOTOR AUS.

Eine Berührung von STOP setzt ihn, 2s Halten löst ihn
([STOP: anhalten und lösen](Stop-de.md)).


### Schleifen-Watchdog des IOmcu

Jede Sicherung des IOmcu wird aus der Hauptschleife seines Core 0
abgefragt: die Heartbeat-Überwachung, die 200ms Stille des Links, der
Schritt der Ausgänge und der Durchlauf des Netzteils. Ein PWM-Ausgang und
ein PPM-Frame wiederholen sich ohne den Prozessor, und der Ausgang des PD
mini und die 5V der Programmierports bleiben, wie sie zuletzt gesetzt
wurden. Der Watchdog des RP2350 beendet einen Core 0, der in der Schleife
stehen bleibt: Er setzt den Chip 500ms (`LOOP_WATCH_PERIOD_MS`) nach dem
letzten Nachladen zurück. Die Regeln stehen in
[`loop_watch.h`](https://github.com/subtilitas/rcbench/blob/main/shared/safety/include/loop_watch.h).

| | |
| --- | --- |
| Nachladen | am Anfang eines Durchlaufs der Hauptschleife, einmal je Durchlauf, und direkt vor jedem Flash-Fenster (einem Löschen oder Programmieren des Output-Store oder des Updates), damit kein Zurücksetzen in einen Schreibvorgang fällt; nirgends sonst. Nur die ersten 6 Fenster eines Durchlaufs laden nach, mehr enthält ein Durchlauf nicht: Eine Schleife, die immer weitere Fenster öffnet, bekommt kein weiteres Nachladen und wird 500ms nach dem sechsten zurückgesetzt |
| Eingeschaltet | beim ersten Durchlauf, nach dem Startpfad |
| Nicht eingeschaltet | solange das Image nach einem Update auf Probe läuft, bis zu seinem BUY: Dann gehört der Watchdog 16,7s lang dem Boot-ROM. Nie im Bench-Konsolen-Build (`IOMCU_CONSOLE=ON`), außer in dem des Servo Modul(9x), in dem er immer läuft ([sein Konsolen-Image](#das-konsolen-image-des-servo-modul9x)) |
| Ein Debugger | ein vom Debugger angehaltener Core hält den Zähler an |
| Nicht überwacht | der Startpfad vor dem ersten Durchlauf, höchstens 3.500ms für das Ausschalten des PD mini; Core 1, der den Sensorbus liest |

Was das Zurücksetzen an den Ausgängen bewirkt:

| Ausgang | Nach dem Zurücksetzen |
| --- | --- |
| PWM, PPM, DShot und die Leitungen der Programmierports | jeder Pin wird beim Zurücksetzen freigegeben: kein Puls, kein Frame. Ein ESC (Electronic Speed Controller) stoppt nach seinem eigenen Signal-Timeout, ein Servo hält keine Position |
| 5V der Programmierports (rbmod-Carrier, GPIO 21) | beim Zurücksetzen freigegeben, als erste Handlung des Starts auf Low getrieben |
| Ausgang des PD mini | bleibt über das Zurücksetzen an; der Start schaltet ihn binnen 3.500ms (`SUPPLY_PAGE_BOOT_OFF_MS`) aus, wenn seine Anschlüsse gespeichert sind |
| Arm-Latch | vom Start an gesetzt, bis ein CLEAR kommt: Nichts treibt, bevor der Bediener SERVO EIN oder MOTOR EIN hält |

Vom Stillstand des Core 0 bis zur Freigabe der Pins vergehen höchstens
500ms.

Der von Hand verdrahtete Prüfstand und der rbmod-Carrier nutzen das Modul Waveshare
RP2350-CAN. Die [Produktseite](https://www.waveshare.com/rp2350-can.htm)
von Waveshare nennt als Flash den P25Q32SH-UXH-IR; die Firmware liest den
Baustein nicht aus. Das Datenblatt des Puya P25Q32SH, V1.8 vom 2023-10-27,
Tabelle 5-4, nennt für das Löschen eines Sektors 16ms typisch und 30ms
maximal und für das Programmieren einer Page 1,6ms typisch und 2,5ms
maximal. Das längste Fenster ist der 4KiB-Sektor des Updates, 16 Pages:
40.000µs, dazu 2.000µs als Annahme für den Weg in den Kommandomodus des
Flash und zurück.

Die Periode gegen die längste Zeit zwischen zwei Nachladungen, 108.250µs:

| Vom Nachladen vor einem Flash-Fenster bis zum Anfang des nächsten Durchlaufs | µs |
| --- | --- |
| das Warten des Fensters, bis Core 1 steht, `OUT_STORE_LOCKOUT_MS` | 10.000 |
| das Fenster beim Maximum des Bausteins | 42.000 |
| sein Warten, bis Core 1 wieder läuft | 10.000 |
| 2 Umverdrahtungen von TONE, je `TONE_CORE1_WAIT_US` | 10.000 |
| `can_drain()` vor dem Neustart des Updates | 35.000 |
| die Konsolenzeile des Store | 1.000 |
| der Rest eines Durchlaufs, gemessenes Maximum | 250 |

500ms sind das 4,6-Fache dieser Summe. Ein Fenster darf 433.750µs dauern,
bevor das Zurücksetzen hineinfällt, das 10-Fache des Maximums des
Bausteins. Auf dem Inbetriebnahme-Modul wurde ein Fenster mit 19.178µs gemessen (ein
Löschen und ein Programmieren einer Page, 1 Messung). Ein Durchlauf enthält
höchstens 6 Fenster; ein Durchlauf mit allen wurde nicht gemessen.

Ein Neustart durch diesen Watchdog druckt `reset LOOP_WATCHDOG` auf der
Konsole des IOmcu ([Inbetriebnahme des Links](Bringup-de.md)) und setzt
das STATUS-Fault-Bit 7 (`LINK_FAULT_WATCHDOG`, Link-Protokoll 4.39) bis zu
einem CLEAR. Das Panel behandelt das Bit beim ersten Lesen, das es zeigt,
als Fehler: SERVO und MOTOR sind mit dem Neustart ohne Pulse, der Ausgang des
Netzteils geht erst danach aus,
die Leiste zeigt `FEHLER 80` und das Alarmband
`DER IOMCU HING UND STARTETE NEU: PULSE AUS. SCHALTE NEU EIN; KOMMT ES WIEDER, MELDE ES`. Das Bit geht mit dem nächsten Einschalten, mit
FAILSAFE LÖSEN beim Halten von EIN + START oder mit dem Lösen von STOP. Der
16,7s-Timer des Boot-ROM bei einem nicht gekauften Update und ein über USB
angeforderter Neustart setzen es nicht.

### Watchdog der Render-Schleife

Die Control-Task liest den Touch, prüft das Rechteck von STOP und erzeugt
den Heartbeat ohne die Render-Schleife. Steht die Render-Schleife, wirkt
STOP weiter und sonst nichts. SERVO AUS, MOTOR AUS, der Gas-Schieberegler, das Zifferblatt
von SERVO und NETZTEIL AUS gehören der Render-Schleife, und die Ausgänge behalten ihr
letztes Kommando.

Die Render-Schleife erhöht einen Zähler bei jedem Durchlauf. Die
Control-Task liest ihn in jedem Durchlauf alle 5ms und in der Wartezeit
jedes Link-Austauschs. Ist SERVO oder MOTOR EIN, fragt ein Lauf von SERVO
an einem Port des Servo Moduls an oder läuft er (`snl_watched()`), ist ein
Lauf von TEST auf SERVO MODUL über PREP hinaus, von seinem Einschalten bis das
Modul nach dem Ende Signal AUS meldet (`snt_watched()`), meldet das Servo Modul
Signal EIN, `ARM ASK` oder einen Wechsel oder hält das Paar ein Einschalten von ihm oder
wartet darauf, egal was es begann, MODULSIGNAL EIN allein eingeschlossen
(`srv_pair_node_live()`), ist der
Ausgang des Netzteils an oder zählen auf dem rbmod-Carrier die 5V der
Programmierports für die Sperren als an
([Die 5V der Programmierports auf dem Carrier](#die-5v-der-programmierports-auf-dem-carrier))
und hat sich der Zähler 1000ms lang nicht bewegt
(`FRAME_WATCH_MS`, `shared/safety/include/frame_watch.h`), ist das ein
Stopp des Prüfstands selbst, auf dem Weg, den STOP nimmt:

- der Heartbeat fällt im selben Durchlauf weg, und der IOmcu geht
  innerhalb von 150ms in den sicheren Zustand;
- der Ausgang des Netzteils schaltet im selben Durchlauf ab;
- ein Lauf von SERVO an einem Port des Servo Moduls endet mit dem Stopp: kein
  Befehl geht danach an das Modul;
- der Hinweis `Das Bild stand 1s still, alles ist aus. Schalte neu ein; kommt es wieder, melde es.` erscheint, sobald die Render-Schleife wieder zeichnet. Eine
  Schleife, die nie wieder zeichnet, zeigt nichts Neues.

Der Stopp bleibt gesetzt wie STOP. Eine Schleife, die wieder läuft, schaltet
nichts ein; erst SERVO EIN, MOTOR EIN oder das Lösen von STOP löst
ihn. Ein Stillstand ergibt einen Stopp, und der nächste Stillstand
beginnt mit der nächsten Bewegung des Zählers.

Die Zeit läuft ab der letzten Bewegung des Zählers, nicht ab dem Einschalten.
Eine Schleife, die stehen blieb, nachdem sie ein Einschalten
abgeschickt hatte, stoppt den Prüfstand im ersten Durchlauf, der SERVO oder
MOTOR EIN oder den Ausgang an findet. Der Watchdog stoppt bei SERVO und MOTOR AUS nicht, solange sowohl der
Netzteil-Ausgang als auch die 5V der Programmierports inaktiv sind. In
diesem Zustand können die Installation eines Panel-Updates, das Laden
einer Aufzeichnung auf LOGS und das Speichern der Einstellungen die
Schleife anhalten. Die Installation beginnt nur bei SERVO und MOTOR AUS mit
ausgeschaltetem Netzteil und hält den Heartbeat beim Schreiben absichtlich
an. Beim Start sind SERVO und MOTOR AUS und das Netzteil aus.

Die Grenze von 1000ms berücksichtigt die längsten Durchläufe der
Render-Schleife auf einer Seite, die einen Ausgang steuert:

| Aufruf im Durchlauf | Höchstens |
| --- | --- |
| Kopie der PPA (Pixel-Processing Accelerator) für `Bilddrehung` 180° | 50ms Budget (`GFX_TURN_BUDGET_US`), nach einer Zeitüberschreitung dann eine Kopie des Bildes mit 1.228.800 Bytes, nicht gemessen |
| Flip: das Warten auf das Frame-done-Ereignis | 200ms (`FLIP_WAIT_MS`) |
| Zeichnen, ein ganzes Neuzeichnen eingeschlossen (ein Tastenfeld öffnet, ein Bildschirmwechsel) | auf dem ESP32-P4 nicht gemessen |
| Ein Kommando an die Control-Task in eine volle Queue | 5ms pro Kommando |
| Die Konsolenzeile alle 300 Frames | etwa 11ms bei 115200 Baud, nicht gemessen |
| Speichern der Einstellungen | nie, während SERVO oder MOTOR EIN ist, ein Einschalten wartet, das Netzteil an ist oder ein ON wartet (`flash_gate_open()`) |
| Kartenzugriff der Servoprogrammierung (SERVO > KST) | eine Statusabfrage der Karte oder das Einbinden, dann das Lesen des Vermerks (`KST.TXT`); jedes Kartenkommando ist durch den Treiber auf 1000ms begrenzt, nicht gemessen |
| LOGS: Liste, Öffnen und Zeichnen einer Aufzeichnung | jeder Verzeichniseintrag und jeder Lesevorgang zählt als Fortschritt (`panel_card.c`); der Kartentreiber begrenzt jeden Lesevorgang, nicht gemessen |

Der begrenzte Teil, 50ms + 200ms + die Kopie + das Zeichnen, ist etwa
300ms. 1000ms ist etwa das Dreifache davon und das Doppelte der 500ms, nach
denen ein schweigender Touch-Controller SERVO und MOTOR ausschaltet.

Bekannte Einschränkungen:

- Sendet das Display keine Frame-done-Ereignisse mehr, wartet jeder Flip
  200ms. Die Schleife läuft dann etwa 4-mal pro Sekunde, und der Watchdog
  löst nicht aus: SERVO AUS, MOTOR AUS und die anderen Bedienelemente wirken weiter, auf
  einem Bild, das sich nicht ändert.
- Die Servoprogrammierung greift im Render-Task auf die Karte zu. Während
  einer Sitzung ist der Netzteil-Ausgang eingeschaltet. Dauert eine
  Statusabfrage oder das Einbinden der Karte 1000ms oder länger, stoppt der
  Prüfstand und beendet die Sitzung. Dies kann etwa geschehen, wenn ein
  anderer Task gerade auf dieselbe Karte schreibt.
- Beim Verlassen von SERVO bleibt der Ausgang, oder die 5V der
  Programmierports am Carrier, bis zur Portfreigabe an, wenn eine offene
  Sitzung eines Programmierports die Versorgung hält. Dauert ein einzelner
  Kartenzugriff auf LOGS dann 1000ms oder länger, stoppt der Prüfstand und
  beendet die Sitzung des Ports.

## Eine Versorgung gehört der Seite, die sie eingeschaltet hat

Jedes EIN einer Spannung ist ein Halten von 2s auf einem Bedienelement, das sie
nennt, und jedes AUS wirkt beim Drücken. Das Verlassen der Seite, die den
Ausgang des PD mini eingeschaltet hat, schaltet ihn aus: SUPPLY, SERVO, ESC
STICK und RECEIVER (`supply_by_t`); für die 5V der Programmierports auf dem
Carrier gilt dasselbe. Das Verlassen zählt auch für ein EIN, das angefordert,
unterwegs oder noch ohne Antwort ist. Ein Ausgang, den eine andere Seite
eingeschaltet hat, bleibt, wie er ist; einer, den keine eingeschaltet hat, geht
aus (unten). Solange ein Programmierport die
Versorgung hält, steht das AUS aus und geht, sobald der Port loslässt. Die
Servoversorgung von RECEIVER speist die Ausgänge, die der Empfänger steuert:
das Verlassen schaltet SERVO und die Versorgung aus, im selben Bild
([Die Servoversorgung](Receivers-de.md#die-servoversorgung);
`test_analyser_supply`).

SERVO AUS auf LIVE, SWEEP, RUDER und RECEIVER schaltet beim Drücken jeden Ausgang
aus: das Servosignal, PROG 5V und den Ausgang des PD mini, egal
welche Seite sie eingeschaltet hat, ein EIN unterwegs eingeschlossen
(`svs_all_off()`, `analyser_supply_all_off()`). Auf RECEIVER verliert der
Empfänger an PROG 5V seine Versorgung mit den Servos.

## Fehler

Ein Fehler schaltet jeden Ausgang aus, auch SERVO und MOTOR. Als
Fehler gilt hier eine Störung, die den vom Prüfstand gesteuerten Vorgang
beendet. Ein von dir ausgelöstes AUS oder eine Änderung zählt nicht
als Fehler.

Die Ausgänge sind die Servo-PWM-Slots und DShot-Throttle-Kanäle der Bank,
die vier Programmierports (Servo-PWM, DShot, die KST-Leitung, die
Hitec-Leitung), der Ausgang des PD (Power Delivery) mini und auf dem
rbmod-Carrier die eigenen 5V der Programmierports an GPIO 21
([Die 5V der Programmierports auf dem Carrier](#die-5v-der-programmierports-auf-dem-carrier)). Der Phase Tap
auf der Protokollseite TONE ist ein Eingang und steuert keinen Ausgang. Das
Panel ist mit keinem Ausgang direkt verdrahtet. Es steuert sie über die
Verbindung zum IOmcu und den Heartbeat; der IOmcu reagiert selbstständig,
wenn einer der beiden ausfällt.

| Störung | Servo-PWM und DShot, an der Bank und an den Ports | KST- und Hitec-Sitzungen | Ausgang des PD mini | Wer handelt |
| --- | --- | --- | --- | --- |
| Link 200ms still, der IOmcu läuft | kein Puls ab demselben Durchlauf | abgebrochen, Leitung freigegeben | im selben Durchlauf aus angefordert, auch ein für ein Schreiben zurückgehaltenes OFF | der IOmcu (`safety_gate_step()`); das Panel setzt bei SERVO oder MOTOR EIN einen Stopp |
| Der IOmcu im Reset oder in BOOTSEL gehalten | Pins sind Eingänge | Pins sind Eingänge | bleibt, wie er war | niemand: [Grenzen der Hardware](#grenzen-der-hardware) |
| Der IOmcu neu gestartet | aus, mit Latch bis CLEAR und dem nächsten Einschalten | keine offen | gelesen und ausgeschaltet vor dem Rest des Starts | der IOmcu (`supply_boot_off()`) |
| Heartbeat am IOmcu verloren | kein Puls binnen 150ms | abgebrochen | aus angefordert, auch ein für ein Schreiben zurückgehaltenes OFF | der IOmcu |
| Das Panel neu gestartet, hängend oder abgesteckt | kein Puls binnen 150ms | abgebrochen | aus angefordert | der IOmcu, über den Heartbeat |
| Die Render-Schleife des Panels 1000ms still | kein Puls binnen weiterer 150ms | abgebrochen | aus | die Control-Task des Panels (`frame_watch.h`), dann der IOmcu |
| STOP | kein Puls binnen 150ms | abgebrochen | aus | das Panel, dann der IOmcu |
| Messgerät oder Netzteil eines Laufs fällt aus (`0.2s kein INA3221-Fenster` und die anderen Fehler in [Servo, Was einen Lauf beendet](Servo-de.md#was-einen-lauf-beendet)) | aus | keine offen: bei einem Lauf ist SERVO EIN | aus | der SERVO-Bildschirm |
| Der Ausgangsencoder AS5600 eines Laufs, ab dem Start in Gebrauch, antwortet länger als 300ms nicht, oder erneut weniger als 10s nach dem Beginn des letzten Ausfalls (`AS5600 antwortet nicht`, `AS5600 2x in 10s ausgefallen`); mit WINKELQUELLE IMU dieselben Lücken der Messwerte der IMU (`IMU antwortet nicht`, `IMU 2x in 10s ausgefallen`), mit WINKELQUELLE NODE die des Winkelmoduls (`NODE antwortet nicht`, `NODE 2x in 10s ausgefallen`); eine kürzere, seltenere Lücke beendet den Lauf nicht ([Servo, Der Ausgangsencoder](Servo-de.md#der-ausgangsencoder)) | aus | keine offen: bei einer Sitzung sind SERVO und MOTOR schon AUS | aus | der SERVO-Bildschirm |
| Eine Sitzung, die der Link oder der Heartbeat abbricht | wie in den Zeilen oben | Transaktion abgebrochen | aus, nach einem Frame auf der Leitung, höchstens 12ms | der IOmcu |
| Ein Schreiben auf die Karte scheitert während eines Laufs, oder das letzte Festschreiben oder Schließen des Lauf-Logs oder der CSV-Datei (comma-separated values) des automatischen Tests danach, einmal je Lauf | aus | die Versorgung des Ports aus, nach einem laufenden Schreiben ([unten](#die-versorgung-eines-programmierports)) | aus; die eines Ports nach seinem Schreiben, höchstens 10000ms | das Panel (`card_faults_follow()`), der IOmcu für das Schreiben |
| Die Abschaltschwelle des Panels für das Netzteil (ÜBERSTROM oder ÜBERSPANNUNG auf SUPPLY) | aus | die Versorgung des Ports aus, nach einem laufenden Schreiben | aus; die eines Ports nach seinem Schreiben, höchstens 10000ms | das Panel, der IOmcu für das Schreiben |
| Ein INA3221-Kanal über seiner Grenze | aus | die Versorgung des Ports aus, nach einem laufenden Schreiben | aus; die eines Ports nach seinem Schreiben, höchstens 10000ms | das Panel, beim Lesen von `OVER` alle 200ms, mit einer Konsolenzeile je Kanal ([Bildschirme](Screens-setup-de.md#sensors-die-ina3221-bausteine)); der IOmcu für das Schreiben |
| Die 5V der Programmierports auf dem Carrier fehlen oder fallen unter einem ON aus, dem des Panels oder einer Sitzung: kein INA3221-Fenster mit 4750mV oder mehr bis 200ms nach dem ON, oder 2 neue Fenster unter 3000mV 500ms oder mehr danach ([Carrier, PROG 5V fehlt oder ausgefallen](Carrier-de.md#prog-5v-fehlt-oder-ausgefallen)) | aus | die 5V der Sitzung aus, nach einem laufenden Schreiben; unter einer Sitzung wartet der Befund auf ein Lesen der Page, das GPIO 21 noch als ein liest | aus | das Panel, mit einer Warnung und einer Konsolenzeile; der IOmcu für das OFF von PROG_SUPPLY |
| Eine Stromgrenze eines Laufs: Blockierschwelle, Konstantstrom, 3,0A, 1,0A für 400ms | aus | keine offen: bei einer Suche ist SERVO EIN | aus | der SERVO-Bildschirm |
| Ein Schritt der Startfolge von SERVO scheitert auf LIVE, SWEEP, RUDER oder RUDER AUTO: PORT-PWM, PROG 5V oder der PD mini ohne Rückmeldung in 1000ms, SERVO nicht EIN in 500ms, ein Tippen auf das Halten, ein STOP ([Servo: AUTO-Endpoints](Servo-de.md#auto-endpoints)) | aus | keine offen: Einschalten ist gesperrt, solange eine Sitzung einen Port hält | aus; PROG 5V ebenfalls aus | der SERVO-Bildschirm (`svs_all_off()`) |
| Der eigene Schutz des PD mini, sein absinkender Eingang, keine Antwort, kein Messwert, ein abgewiesenes oder losgelassenes ON, ein Ausgang oder Sollwert, der nicht übernommen wird, ein ON über verlorene Touch-Ereignisse hinweg | aus | die Versorgung des Ports aus, nach einem laufenden Schreiben | aus, wo er sich schalten lässt: der Schutz des Moduls und ein absinkender Eingang sofort, auch während eines Schreibens; der Rest nach dem Schreiben eines Ports, höchstens 10000ms | der Treiber des IOmcu für den Ausgang, das Panel für SERVO und MOTOR |
| Ein KST- oder Hitec-Vorgang endet in einer Störung des Servos oder der Leitung (`kst_link_outcome_fault()`, `hitec_prog_ses_fault()`), oder die ESC_WIRE-Page meldet `FAULT` oder erreicht `NOT_BACK` (`page_req_faults()`) | schon aus: eine Sitzung läuft nur bei SERVO und MOTOR AUS | die Versorgung des Ports aus; der Vorgang ist zu Ende | aus | das Panel (`prog_faults_follow()`) |
| Das M5Stack Dial geht bei SERVO oder MOTOR EIN, wartendem Einschalten oder einem anfragenden oder laufenden Lauf von SERVO an einem Port des Servo Moduls oder einem Lauf von TEST auf SERVO MODUL über PREP hinaus oder einem Servo Modul mit Signal EIN oder einer wartenden Einschaltkarte, egal was es begann, MODULSIGNAL EIN allein eingeschlossen, verloren (`snl_dial_live()`, `srv_pair_node_live()`; der STOP erreicht das Modul): 1000ms ohne EVENT nach seinem ersten, oder der Disconnect ([Das M5Stack Dial](Dial-de.md#der-link)); jeder Verlust ein Fehler | aus | keine offen: eine Sitzung läuft nur bei SERVO und MOTOR AUS | aus | der Control-Task des Panels (`dial_faults_follow()`), aus dem Zähler, den der Bluetooth-Task führt |
| Die Messwerte des Leistungsmoduls gehen in einem Lauf, der BENCH liest, dem von MOTOR & ESC oder ESC STICK, bei SERVO oder MOTOR EIN oder wartendem Einschalten mit INA228-QUELLE NODE verloren: mehr als 300ms kein Messwert, oder eine zweite Lücke weniger als 10s nach dem Beginn der letzten, die Regel der Messsensoren; ein SERVO- oder OUTPUTS-Lauf liest keinen INA228 und endet nicht am Modul; ein solches Einschalten wird abgelehnt, solange das Modul AUS ist oder in den letzten 100ms keinen Messwert sendete ([Die Sensormodule](Nodes-de.md#das-panel)); die Messwerte speisen keine Schutzfunktion | aus | keine offen: eine Sitzung läuft nur bei SERVO und MOTOR AUS | aus | der Control-Task des Panels (`pnode_faults_follow()`), aus dem Zähler, den der Bluetooth-Task führt |

"aus" in der Spalte für Servo-PWM und DShot heißt: Das Panel schaltet SERVO
und MOTOR aus. Solange diese Anforderung steht, hält
es den Heartbeat zurück, sodass der IOmcu binnen 150ms sicher abschaltet,
auch wenn die Control-Task des Panels in einem Austausch wartet. Sind SERVO
und MOTOR schon AUS, werden sie nicht noch einmal ausgeschaltet: Dann
würde der zurückgehaltene Heartbeat die Sitzung eines
Programmierports beenden, obwohl die Ausgangsbank bereits aus ist. Die Regel
ist `error_stop()` in `shared/safety/error_stop.c`, getestet in
`test_error_stop`. Die Control-Task wendet sie dort, wo sie einen Fehler
findet, über `shared/safety/error_sites.c` an, getestet in
`test_error_sites`.

Nach einem Fehler schaltet kein Befehl etwas ein, der vor ihm gegeben wurde.
Jedes ON eines Netzteils, jedes Einschalten von SERVO und MOTOR, jeder Gas- und Servobefehl und jedes FAILSAFE LÖSEN trägt den Fehlerzähler von vor dem Ende seines Haltens. Ein
Lauf fordert manches ON und manches Einschalten erst Sekunden später an: die eines
automatischen Tests, eines LIMIT RUN, eines RUDER AUTO, des Zentrierens
einer Serie, von SERVO MODUL > TEST und eines Laufs von ESC STICK tragen den
Zähler vom Halten, das den Lauf begann (`run_span_on()`). Die Control-Task
lehnt einen Befehl ab, dessen Zähler sich bewegt hat (`cmd_on_judge()`,
`cmd_judge()` in `shared/safety/cmd_judge.c`, getestet in
`test_cmd_judge`), und vergleicht die Zähler eines Einschaltens nach dem letzten
Leeren der Touch-Queue noch einmal. Die Meldung des Fehlers bleibt stehen,
und der Bildschirm zeigt SERVO und MOTOR aus. Ein Einschalten, das abgelehnt wird, weil
danach ein gedrückter STOP, dessen Lösen, ein AUS oder eine
verlorene Berührung kam, nennt das im Statusband (`cmd_say_arm()`,
`cmd_say_on()`). Ein Stopp des Prüfstands selbst, wegen einer verlorenen
Verbindung oder eines abgelehnten Schreibens von ARM, hat eine eigene Meldung, und
die bleibt stehen.
Ein Ziel, das sich seit dem Druck geändert hat, hat eigene Worte
([Ein Auftrag gilt für das Ziel, für das er gedrückt wurde](#ein-auftrag-gilt-für-das-ziel-für-das-er-gedrückt-wurde)).

Der IOmcu schaltet die Versorgung eines Programmierports selbst ein, sobald
dort eine Sitzung beginnt. Deshalb trägt auch ein Start den Zähler: das
VERBINDEN von KST, Hitec, ESC-Signalleitung und YGE, an einem Programmierport des
Prüfstands und am Port eines Servo Moduls, vom Tippen oder Halten bis zu dem
ENTER, das es abschließt. Es ist der Zähler vom Beginn des Bildes davor
(`cmd_asked_step()`): älter als eine Berührung, die noch in der Queue steht,
und als ein Halten, auf das eine Seite ein Bild später reagiert. Ein Start mit
älterem Zähler wird abgelehnt
(`kst_prog_cmd_late()` und die drei Gegenstücke), einer, den der IOmcu oder das
Modul noch nicht übernommen hat, wird beim Fehler verworfen
(`kst_link_error()` und die Gegenstücke), und die Seite zeigt `Ein Fehler hat vor dem Start alles ausgeschaltet. Versuche es noch einmal.` Ein Vorgang einer
offenen Sitzung läuft weiter, auch ein WRITE, und ebenso LEAVE.

Ein KST- oder Hitec-VERBINDEN, das fragt, ob ein Servo da ist, nimmt ein
stummes Servo als Antwort und nicht als Fehler: das VERBINDEN eines Laufs,
der den Hersteller vom Servo liest, solange er noch einen weiteren zu
versuchen hat, getestet in `test_servo_run_search`, und jedes VERBINDEN von
ALLE 9 LESEN auf SERVO MODUL. Antwortet auch beim letzten Hersteller kein
Servo, endet der Lauf als Fehler. Eine Versorgung, die nicht schaltet, und
eine verlorene Verbindung sind bei jedem VERBINDEN Fehler, eine falsche oder
abgeschnittene Antwort beim VERBINDEN von Hitec. Der Einstieg von KST kann
eine unlesbare Antwort nicht von Stille unterscheiden: Eine abgeschnittene
Antwort, eine falsche und eine dauerhaft auf High liegende Leitung enden mit
demselben Ergebnis, kein Servo antwortet (`enter_advance()` in
`protocols/kst/kst_session.c`), und ein VERBINDEN, das fragt, nimmt sie als
Stille.

Die Zeilen oben gelten für einen IOmcu ab Link 4.31. Mit einem älteren
IOmcu behält ein Programmierport, der das Netzteil hält, es bei einem
Fehler, den das Panel findet: das Panel schaltet SERVO und MOTOR aus und sendet kein
OFF, weil dieser IOmcu ein Schreiben in den Speicher des Servos mittendrin
abbrechen würde (`error_sites_keeps()`). Das gilt für jeden Fehler oben,
den das Panel findet, darunter ein Netzteil, das nicht antwortet oder
keinen Messwert liefert, ein ON über verlorene Touch-Ereignisse hinweg und
ein ON, das die Page SUPPLY abweist, während das ON eines Ports auf ihr
steht. In den folgenden Fällen wird weiterhin abgeschaltet, unabhängig davon, wer
das Netzteil hält:

- ein verlorener Heartbeat oder Link: der IOmcu schaltet ab;
- die eigenen Abschaltschwellen des Panels für das Netzteil, ÜBERSTROM und
  ÜBERSPANNUNG: das Panel schaltet den Ausgang zuerst aus
  (`error_sites_cut()`);
- der eigene Schutz des PD mini und ein absinkender Eingang: das Modul oder
  der IOmcu hat den Ausgang schon ausgeschaltet, und das Panel folgt
  (`error_sites_page_keeps()`). Einem ON, das die Page losgelassen hat,
  folgt es ebenso; die Page lässt ein ON nur los, wenn kein Port sie hält.

Ein Port hält das Netzteil, solange zwei Angaben es sagen: FLAGS-Bit 11
der Page SUPPLY (`LINK_SP_PORT`), so wie das Panel es zuletzt gelesen hat,
und eine KST- oder Hitec-Sitzung mit einem Port, so wie das Panel die Page
KST oder HITEC zuletzt gelesen hat (`supply_link_port_holds()`). Der Port gilt als freigegeben, sobald eine der beiden Angaben dies meldet. Auf einem IOmcu vor
4.29 hält eine Hitec-Sitzung das Netzteil vom OFF eines POWER bis zum Ende
seines Zuhörens, und ein Fehler zwischen zwei POWER schaltet es aus. Ein
IOmcu vor 4.13 hat dieses Bit nicht, und dort hält kein Port das Netzteil.
Das Panel liest die Page SUPPLY alle 100ms, solange der PD mini in Gebrauch
ist, die Page KST alle 50ms, solange ihr Port nicht in PWM ist, und die
Page HITEC alle 100ms, solange sie einen Port hält, und alle 5ms, solange
eine Anfrage läuft. Ein Port, der das Netzteil zwischen zwei Lesevorgängen
der Page SUPPLY übernimmt, bekommt das OFF eines Fehlers in dieser Lücke.
Ein Port, der loslässt, zählt bis zum ersten beantworteten Lesen einer der
beiden Pages, das ihn frei zeigt. Ein Fehler zwischen dem
Loslassen im IOmcu und diesem Lesen lässt den Ausgang an (derzeitige
Grenze, nur IOmcu vor 4.31); die Lücke wächst, solange die Lesevorgänge
unbeantwortet bleiben. Ab 4.31 ändert das Halten nichts: das Panel schreibt
das OFF in jedem Fall, und der IOmcu hält es für ein laufendes Schreiben
zurück.

Die 5V der Programmierports auf dem Carrier haben keine solche Ausnahme. Ihre Page, PROG_SUPPLY, gibt es ab
4.32, und jeder IOmcu, der sie bedient, hält das OFF für ein Schreiben zurück; ihr eigenes Port-Bit
(`LINK_PS_PORT`) geht nicht in die Regel ein. Auf dem Carrier lässt eine KST- oder Hitec-Sitzung das Bit der
Page SUPPLY gelöscht, weil die Ports an den 5V hängen und nicht am PD mini (`ports_tell_supply()`). Während einer
solchen Sitzung kannst du den PD mini weiter bedienen: SUPPLY nimmt
NETZTEIL EIN und Sollwerte an (`supply_link_session_blocks()`), ebenso der IOmcu. Eine ESC-Sitzung setzt das Bit auf jeder Platine, auch auf dem Carrier, weil GESCHALTET den ESC
aus dem PD mini versorgt. SUPPLY lehnt dann Sollwerte und EIN ab und sagt, dass die ESC-Programmierung sie
hält (`SUP_HELD_REFUSED_ESC`). Auf jeder anderen Platine sperrt eine Sitzung mit einem Port sowohl EIN als auch Sollwertänderungen
am PD mini. Nur NETZTEIL AUS funktioniert.

Ein Port hält nur den Ausgang des PD mini. Die Simulation des Panels hat
keinen zugeordneten Port; ein Fehler schaltet sie aus. Ein Netzteil, das nicht
antwortet oder keinen Messwert liefert und das kein Port hält, wird
ausgeschaltet, damit es nicht von selbst wieder angeht, wenn es wieder
antwortet. Behält ein Port es, wird die Störung einmal behandelt und
genannt, solange sie besteht, wieder, wenn sie in die andere Störung
übergeht, und noch einmal, wenn der Port loslässt, was den Ausgang
ausschaltet. Ein ON, das die Page wegen einer Verdrahtung abweist, die die
Einstellungen nennen und die die Page abgewiesen hat, gehört wieder dem
Port, solange er die Page hält (`supply_link_keep()`); lässt der Port los,
wird das ON abgewiesen und ausgeschaltet.

### Die Versorgung eines Programmierports

Eine KST- oder Hitec-Sitzung hält den Ausgang des PD mini, solange sie einen
Port hat, auf einer Platine ohne eigene 5V der Programmierports. Bei einem Fehler schreibt das Panel das OFF der Versorgung an den
IOmcu, gleich wer sie hält und ob es den Ausgang an liest oder nicht
(`supply_link_cut()`). Der IOmcu entscheidet aus seinem eigenen Zustand, ob
ein Schreiben in den Speicher des Servos läuft (`supply_page.h`):

- Kein Schreiben läuft: das OFF erreicht den PD mini im nächsten Durchlauf
  des IOmcu.
- Ein Schreiben läuft: OUTPUT liest sofort 0; der PD mini und die Sicht des
  Ports auf ihn bleiben an, bis das Schreiben endet, und das OFF erreicht
  den PD mini im Durchlauf danach, spätestens 10000ms nach dem OFF
  (`SUPPLY_PAGE_WRITE_WAIT_MS`). Der Port bricht sich nicht mitten im
  Schreiben selbst ab.
- Ein KST-Schreiben ist ein WRITE, ein RESTORE oder ein RELEASE der Sitzung,
  von der Pause vor seinem ersten Schreib-Frame bis zum Ende der
  Rücklesungen seines letzten, und 150ms danach (`KST_PORT_WRITE_TAIL_MS`,
  `kst_port_writing()`). Sein Planen und die vollen Lesevorgänge vor dem
  ersten und nach dem letzten Schreib-Frame senden kein Schreiben und
  werden sofort abgebrochen. Ein ENTER, ein READ_ALL, ein VERIFY, ein
  Versorgungszyklus und ein LEAVE schreiben nichts.
- Ein Hitec-Schreiben läuft, solange ein SEND läuft, dessen Frame
  schreibt, und 150ms danach (`HITEC_PORT_WRITE_TAIL_MS`), oder solange das
  letzte Kommando der HITEC-Page seinen Schritt mit MORE gestartet hat
  (`CMD` Bit 4, `hitec_port_writing()`). Der IOmcu erkennt einen
  schreibenden Frame an seinen Bytes: ein classic-WRITE_EEPROM oder
  -WRITE_RAM, eine Schreibanfrage der D-Serie, Speichern und Neustart
  eingeschlossen, mit oder ohne MORE. Ein Lesen und ein LISTEN schreiben
  nichts, ein OFF währenddessen wird nicht zurückgehalten. Wie lange ein
  Servo nach einem schreibenden Frame Versorgung braucht, ist nicht
  gemessen; die 150ms liegen über der längsten Pause, die ein
  Programmiergerät des Herstellers danach lässt, 128ms
  ([Ein OFF während eines Schreibens](LinkHitec-de.md#ein-off-während-eines-schreibens)).
  Der Programmierer des Panels markiert jeden Schritt eines Schreibens außer dem letzten
  (`hitec_ses_step_t.more`): einen Planschritt vor dem letzten und einen
  classic-Versuch, der wiederholt werden kann. Die Prüfstandskonsole
  markiert einen Schritt mit `more`
  ([Die Prüfstandskonsole](BenchConsole-de.md)).
- Ein Schreiben von ESC wire und ein Schreiben von YGE halten das OFF
  genauso zurück. Ein YGE-Schreiben läuft vom ersten Frame bis zum Ende
  seines Lesens danach (`yge_port_writing()`); ein STOP, ABORT oder ein
  Fehler bricht es trotzdem sofort ab
  ([Was jedes Ereignis tut](LinkYge-de.md#was-jedes-ereignis-tut)).
  Die Versorgung einer Sitzung von ESC wire oder YGE ist auf jeder Platine
  der PD mini, nie PROG_SUPPLY.
- Ein verlorener Heartbeat oder ein stiller Link wird nicht zurückgehalten:
  sofort aus, nach einem Frame auf der Leitung, höchstens 12ms.

Das OFF, das ein Bildschirm verlangt, geht denselben Weg an einen IOmcu ab
Protokoll 4.31 (`supply_link_ask_off()`): im Versorgungszyklus einer Sitzung liest
das Panel den Ausgang noch bis zu 100ms lang aus, nachdem der Port ihn wieder
eingeschaltet hat. Wird SERVO verlassen, während eine Sitzung den Port hält,
bleibt sein OFF offen. Es geht einmal in der Aus-Zeit des Zyklus und noch
einmal, wenn der Port loslässt (`supply_own.h`); der Ausgang geht so nach dem
Ende der Sitzung aus oder bleibt aus.

Vom OFF des Panels, bis der Port die Versorgung loslässt, weist der IOmcu
das eigene ON des Ports ab: ein KST-Versorgungszyklus in seiner Aus-Zeit
endet in PWM mit Ergebnis 19 und ausgeschalteter Versorgung, oder mit 32
(SUPPLY), einem Fehler, wenn während des Haltens sonst etwas gestört war;
ein Hitec-POWER schaltet sie aus, sein ON wird abgewiesen (RESULT 3), und
der Port bleibt ohne Versorgung gehalten bis CLOSE. Ein KST-Port, der den
Ausgang nach einem Schreiben aus findet, hält ihn 1000ms aus und kehrt nach
PWM zurück.

Nach einem OFF schaltet kein Programmierer eine Versorgung ohne ein neues
VERBINDEN ein. Das Panel zählt jedes dort verlangte OFF, das des Ausgangs des
PD mini, von PROG 5V und von Port oder Schiene eines Servo Moduls
(`prog_offs_asked()`), und ein VERBINDEN trägt den Zähler vom Tippen. Der
nächste Befehl eines VERBINDEN geht nicht hinaus, sobald sich der Zähler
bewegt hat: das ENTER von KST nach seinem Versorgungszyklus, der Einstieg von
Hitec, das ENTER der ESC-Signalleitung und von YGE nach ihrem OPEN. Ein Start,
der noch unterwegs ist, wird wie bei einem Fehler verworfen (oben), und die
Seite zeigt `Versorgung nach VERBINDEN ausgeschaltet, sie bleibt aus. Verbinde noch einmal.` Die Suiten `test_supply_cycle_kst`, `_hitec`, `_esc` und
`_yge` drücken NETZTEIL AUS in jeder Phase eines VERBINDEN, die ersten zwei auch
in jeder Phase eines VERLASSEN.

Ein OFF, das am Servo Modul selbst gedrückt wird, `PORT AUS`, `SCHIENE AUS`
oder `ALLES AUS` auf seinem Bildschirm KOPPELN, steht auch im Zähler. Das
Modul zählt sie modulo 4 in den Bits 14 und 15 seines Frames
(`RCNODE_SF_OFFS_MASK`), und das Panel zählt die Differenz zweier Frames einer
Verbindung dazu (`srv_node_offs()`): der erste Frame einer Verbindung ist der
Anfang, ein verlorener Frame oder ein neu gestartetes Modul zählt also kein
eigenes OFF. Der Frame kommt alle 100ms. Ein Start, den der IOmcu des Moduls
davor annahm, könnte den Port nach dem OFF einschalten; das Panel verlangt
deshalb während eines VERBINDEN auch selbst das OFF des Ports
(`prog_node_off_pressed()`), und der IOmcu hält es gegen das eigene ON der
Sitzung. Vier Drücke zwischen zwei
angekommenen Frames zählen als keiner. Ein OFF, das eine Zentrale verlangt,
und eines, das das Modul selbst auslöst, stehen nicht darin. Ein Panel oder
Modul ohne diese Bits kennt den Zähler nicht: dort hält ein OFF am
Modul ein VERBINDEN vom Panel nicht auf, ein STOP am Modul schon
(`node_srv_pol_power_on()`, geprüft in `test_node_srv_power`).

Das Modul lehnt selbst ab, was beim Druck schon unterwegs war: ein ON einer
Zentrale für diesen Ausgang, einen Befehl eines Programmierers, der die
Versorgung einschaltet, und den nächsten Port einer Reihe, bis 2500ms nach dem
Druck, so lange wie ein neues Halten von 2s dauert und 500ms, und unter der
Freigabe eines Laufs bis zur nächsten. Das Panel beendet jedes Halten, das
läuft, wenn das Modul den Druck zählt. Ein Gas dieses Ausgangs geht auf 0 und
bleibt dort bis zum nächsten Einschalten
([Ein AUS am Modul](Nodes-servo-de.md#ein-aus-am-modul)). Die Suite
`test_plane_batch_node_off` drückt es alle 20ms eines Einrichtens über eine
Verbindung von 0 bis 100ms je Richtung, mit einem bis zu 200ms später erneut
gesendeten ON: kein ON dieses Ausgangs folgt.
Sie drückt es auch alle 100ms im 2s-Halten, in den letzten 500ms alle 20ms:
nichts aus diesem Halten startet.

Ein Lauf endet mit einem OFF, das jemand seit seinem Start gedrückt hat
(`off_press.h`): `PROG 5V AUS`, `NETZTEIL AUS`, eine rote Versorgungszeile
unter BEREIT, `SCHIENE AUS`, `PORT AUS` und `ALLES AUS` am Panel und die am
Servo Modul. Das gilt für AUTOMATISCHER TEST, LIMIT RUN, RUDER AUTO, ZUR MITTE,
SERVO MODUL > TEST, ALLE 9 LESEN und die Ports eines Stapels, auch in der Zeit
zwischen zwei Läufen eines Haltens. Der Lauf verlangt seine eigenen OFF und
schaltet nichts wieder ein; SERVO geht aus.
`test_servo_run_carrier_stop` und `test_servo_run_node_stop` drücken eines in
einem Raster über einen ganzen Lauf.

Ein Versorgungsausgang, der an ist, den kein Programmierport hält und den kein
Bildschirm eingeschaltet hat, geht aus, wenn einer seiner Bildschirme verlassen
wird (`supply_own_nobodys()`): nach einem Neustart nur des Panels kann der
Ausgang an sein, ohne dass ihn ein Bildschirm eingeschaltet hat. Die Regel gilt
für den Ausgang des PD mini beim Verlassen von SUPPLY, SERVO, MOTOR & ESC
(ESC STICK) oder RECEIVER und für PROG 5V auf einem Board, das es schaltet, beim
Verlassen von SUPPLY, SERVO oder RECEIVER. Das Band zeigt dann `Das Netzteil war an, ohne dass ein Bildschirm es wollte, jetzt aus. Kommt es wieder, melde es.`, dasselbe mit
`PROG 5V aus`, oder nennt beide in einer Zeile. Jeder von beiden bleibt an,
solange ein Lauf arbeitet (ein Test, ZUR MITTE, eine Serie, ein Stick-Lauf) oder
DURCHLEITUNG an ist; das nächste Verlassen danach schaltet ihn aus.

Die längsten berechneten Schreibfolgen enden innerhalb von 10000ms.
Diese Zeiten sind berechnet, nicht gemessen: ein KST-Schreiben mit 33 Schritten
dauert 1,93s auf der Leitung nach seinem Planen; ein classic-Hitec-Schreiben
mit 56 Schritten und dem Zurücklesen von 36 Zellen 2,9s und ein Schreiben
der D-Serie mit 21 Registern, Speichern, 1000ms Warten nach dem Neustart
und Zurücklesen 3,5s, bei 32ms je Schritt auf der Host-Schleife des Panels. Das zweite Lesen vor dem Plan eines Hitec-Schreibens ([Das zweite Lesen](HitecProgrammer-de.md#das-zweite-lesen)) schreibt nichts und hält kein Ausschalten auf.

Gibt ein Port das Netzteil bei eingeschaltetem Ausgang frei, bleiben seine Sollwerte wirksam. Deine Sollwerte gelten wieder beim nächsten Ausschalten oder wenn du die Rückfrage auf SERVO nach VERLASSEN mit JA beantwortest. Diese Rückfrage erscheint nur nach VERLASSEN, nicht nach einer anderen Freigabe. Bei JA über 6,0V sind NUR HV-SERVOS und 2s Halten erforderlich ([Servo-Programmierer, Die Versorgung](ServoProgrammer-de.md#die-versorgung)).

Eine Sitzungsstörung beendet einen Vorgang wegen eines Problems mit dem
Servo oder der Leitung. KST: kein Servo, ein Register ohne 3 gleiche
Lesungen, ein Servo, das sich unter dem Plan geändert hat, ein Schreibvorgang,
der fehlschlug, rückgängig gemacht wurde, unvollständig blieb oder ein
anderes Register änderte, eine Prüfung mit Abweichung, ein Fehler des Treibers,
eine Versorgung, die nicht schaltete. Hitec: kein Servo, eine falsche
Antwort beim Einstieg, ein gescheitertes Lesen, ein classic-Schreiben ohne
Antwort, ein Zurücklesen mit Abweichung, ein Schritt, den der Decoder
abwies. Keine Störung: eine Ablehnung, ein Plan, der nichts sendet, ABBRECHEN
und ein Schritt, den ein Stopp oder eine verlorene Verbindung abbricht; die
beenden die Sitzung selbst.

#### Die gemeinsame Schiene des Servo Moduls

Am Servo Modul mit Board 3 läuft das Servo der Sitzung am PD
mini über den Schalter seines Ausgangs, und das OFF des Panels für diesen
Ausgang (RAIL 0 von POWER oder sein gelöschtes Bit in PORT_WANT) wartet
auf ein Schreiben wie das OFF des PD mini: jeder andere Port geht sofort
aus, der Ausgang der Sitzung, wenn das Schreiben endet, höchstens 10000ms
nach dem OFF. Ein ausgebliebener Heartbeat, der Failsafe des Links und ein
Auslösen schalten die Schiene und jeden Port sofort ab, und keine Sitzung
schaltet sie wieder ein, bis RAIL 1 des Panels TRIPPED löscht. Es läuft
eine Programmiersitzung zur Zeit. Ohne die Portschalter wird VERBINDEN
abgelehnt, solange ein anderer Kanal aktiv ist, und solange die Sitzung
offen ist, wird jedes Schreiben, das einen anderen Kanal aktivieren würde
(ein Slot von OUTPUTS, die Funktion eines Programmierports,
PASS-THROUGH), mit BUSY abgelehnt; mit ihnen schaltet eine
Sitzung mit einer anderen Spannung als der der Schiene jeden anderen Port
aus. Der Ausgang der Sitzung wird erst eingeschaltet, wenn der PD mini die
Spannung der Sitzung liest, höchstens 150mV darüber, und jedes stehende
OFF (RAIL 0, das gelöschte Bit in PORT_WANT, das OFF der Page SUPPLY, ein
Auslösen, ein ausgebliebener Heartbeat) beendet dieses Warten. VERBINDEN
wird abgelehnt, solange die
BEC-Prüfung 500mV oder mehr an irgendeinem Port findet, und ein
POWER-Schreiben des Panels, das einen Port mit gesetztem Bit in BEC
einschalten würde, wird mit BAD_VALUE abgelehnt. Der Ausgang, den eine
Sitzung von ESC wire oder YGE als ihr Ziel hält, ist für diese Regeln kein
Throttle, solange sie ihn hält; jeder andere Throttle-Ausgang behält die
Sperre
([Link, Programmieren an der gemeinsamen Schiene](Link-de.md#programmieren-an-der-gemeinsamen-schiene)).

Auf dem Servo Modul(9x) (Board 4) läuft das Servo der Sitzung am Wandler des
Schienen-Controllers über den Schalter seines Ausgangs, nach denselben
Regeln, mit dem Sollwert des Wandlers als Spannung der Sitzung. Ein ON der
Sitzung aus RAIL 0 startet die Schiene mit den Starttests des Controllers
vor jedem Port und wird abgewiesen, solange der Controller nicht starten
kann (keine Portschalter, ein fehlgeschlagener Starttest, ein Testlauf der
Konsole), mit dem Grund in `REASON` von POWER. Das OFF der Page SUPPLY,
das die Sitzung hält, ist das OFF des Panels für den Ausgang der Sitzung.
Kein Port wird ohne einen Messwert unter 500mV eingeschaltet, der genommen
wurde, seit sein Schalter zuletzt öffnete. Nach dem eigenen OFF der
Sitzung wartet ihr nächstes ON auf diesen Messwert, höchstens 3000ms, und
wird dann mit `REASON` PORT STILL LIVE abgewiesen. Ein INA3221, der in
RUN 500ms lang nicht antwortet, stoppt die Schiene mit `REASON` INA LOST,
auch während eines Schreibens: der Überstrom-Stopp des Bausteins fehlt,
und das Servo braucht das Schreiben unter Umständen noch einmal
([Link, Programmieren an der Schiene von Board 4](Link-de.md#programmieren-an-der-schiene-von-board-4)).

#### Die 5V der Programmierports auf dem Carrier

Auf dem [rbmod-Carrier](Carrier-de.md#versorgung) laufen die
Programmierports am 5V-Abwärtswandler M7, geschaltet über GPIO 21 (Link
4.32, die Page PROG_SUPPLY). Der PD mini speist nur die Servoschienen. Die
Servoprogrammierungen für KST und Hitec schalten die 5V für eine Sitzung ein und aus,
und das Feld PROG 5V auf SUPPLY und auf RECEIVER schaltet sie von Hand
([Carrier, Das Feld PROG 5V](Carrier-de.md#das-feld-prog-5v)). SERVO
EIN auf LIVE, SWEEP und RUDER von SERVO schaltet sie ein, bevor das Servosignal
kommt, und SERVO AUS dort schaltet sie aus. Auf dem Carrier lesen die Servoprogrammierungen den PD mini
nicht aus. Sein Sollwert führt weder unter 4,8V zu einer Ablehnung von
VERBINDEN noch bestimmt er die Spannung beim Aus- und Einschalten. Die
Grenzen auf SUPPLY gelten nur für die Servoschienen, nicht für VERBINDEN. Sind die
5V als an gelesen, schalten VERBINDEN und VERLASSEN nach einem Schreiben
sie aus und wieder ein, wie den Ausgang des PD mini; sind sie aus,
schaltet VERBINDEN das Servo ein. Die Page folgt den Regeln der Page SUPPLY für einen Port:

- Ein Fehler schreibt das OFF der Page, wer immer sie hält und was immer
  das Panel von ihr liest (`error_sites.c`, `prog_supply_link_cut()`). Ein
  Schreiben in den Speicher des Servos hält sie an, bis es endet,
  höchstens 10000ms; vom OFF an, bis der Port loslässt, wird das eigene ON
  des Ports abgelehnt.
- Ein verlorener Heartbeat oder ein stummer Link schaltet sie sofort aus,
  nach einem Frame auf der Leitung, höchstens 12ms.
- Bei jedem Start des IOmcu ist sie aus, ab der ersten Anweisung von
  `main()` low getrieben; der Pull-down an EN von M7 hält sie aus, solange
  der IOmcu GPIO 21 nicht treibt.
- Ein ON vom Panel wird ohne aktiven Heartbeat mit NOT_ARMED abgelehnt.
  Hält ein Port die Versorgung, lautet die Ablehnung BAD_VALUE.
- Ein Port schaltet sie nur ein, nachdem das Panel seit dem letzten
  Verlust des Heartbeats das Register 4 der Page (PANEL) geschrieben hat.
  Ein Panel vor Link 4.32, das weder diese Versorgung noch ihre Sperren
  kennt, schreibt es nie, daher erhalten seine Servoprogrammierungen keine 5V.
- Eine Firmware-Installation, ein Update des IOmcu, ein Schreiben in den
  Flash des Panels und das WLAN des Panels warten, solange die 5V
  an sind, seit dem Aufbau des Links oder seit einem Lesen ohne Antwort
  nicht gelesen wurden, ein Port sie hält oder ein ON oder OFF aussteht, so
  wie sie auf den Ausgang des PD mini warten (`prog_supply_link_live()`).
- Nach jedem ON, dem des Felds, von SERVO EIN und einer Sitzung, muss INA3221
  0x40 CH3 innerhalb von 200ms 4750mV oder mehr lesen, und ein späteres
  Absinken unter 3000mV für zwei Fenster ist derselbe Fehler: alle
  Ausgänge aus
  ([Carrier, PROG 5V fehlt oder ausgefallen](Carrier-de.md#prog-5v-fehlt-oder-ausgefallen)).
- M7 läuft aus dem Netz +15V, dem Eingang des Carriers über den
  PD-Trigger M6. Solange der PD mini am selben Eingang ihn unter 13,5V
  liest, werden PROG 5V EIN, ein VERBINDEN von KST oder Hitec und SERVO
  EIN + START von LIMIT RUN und RUDER AUTO mit `EINGANG 5.1V: BENÖTIGT 15V.
  VERSORGUNGSSPANNUNG PRÜFEN` abgelehnt, und nichts wird geschaltet
  ([Carrier, Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)).
  Ohne Messwert des PD mini gilt nur die Prüfung nach dem ON.
- Mit SETUP > PANEL > 4S-LiPo-Wächter auf EIN gelten dieselben Ablehnungen
  unter 6,0V, dem kleinsten Eingang von M7. Der Wächter selbst warnt bei
  12,0V, 3,00V pro Zelle. Er ist kein Fehler: Kein Ausgang geht aus, und
  nichts wird abgelehnt. Er trennt den Akku nicht, liest keine einzelnen
  Zellen und braucht einen PD mini, der antwortet
  ([Carrier, Ein 4S-LiPo als Eingang](Carrier-de.md#ein-4s-lipo-als-eingang)).
  Schließe nie Ladegerät und Akku gleichzeitig an.

SUPPLY zeigt ihren Zustand unter AUSGANG: `PROG-PORTS 5V, GPIO 21: EIN`,
`AUS` oder `UNBEKANNT`, wenn das letzte Lesen ohne Antwort blieb. Der
Kern liegt in `shared/outputs/prog_supply.c`, getestet in `test_prog_supply`.
Die Panel-Seite liegt in `shared/bench/prog_supply_link.c`, getestet in
`test_prog_supply_link`, das Feld `shared/ui/supply/prog5v_box.c` unter
`test_prog5v_box`.

Aktuelle Einschränkungen:

- Ein Fehler während eines Schreibens hält das Servo versorgt, bis das
  Schreiben endet, höchstens 10000ms. Ein Schreiben, das dann noch läuft,
  mit Wiederholungen, über einen langsamen Link oder Schritt für Schritt an
  der Prüfstandskonsole getippt, wird mittendrin getrennt.
- Jedes OFF, das das Panel schreibt, wird für ein Schreiben genauso
  zurückgehalten: das OFF des Bedieners auf SUPPLY und die eigenen
  Abschaltschwellen des Panels (ÜBERSTROM, ÜBERSPANNUNG) ebenso wie das
  eines Fehlers. Der eigene Schutz des PD mini und die Abschaltung des IOmcu
  für einen absinkenden Eingang wirken sofort, auch während eines
  Schreibens.
- Ein Hitec-Schreiben, das nach einem Schritt mit MORE in einer Störung
  endet, hält das OFF zurück bis zum nächsten Kommando der HITEC-Page oder
  10000ms.
- Eine Sitzungsstörung beendet die Sitzung und schaltet die Versorgung aus. Nach
  einem gescheiterten KST-Schreiben endet das eigene Backup der Sitzung
  mit ihr; der Vermerk vor dem Schreiben bleibt, und das Lesen nach
  VERBINDEN vergleicht das Servo damit
  ([Ein unterbrochenes Schreiben](ServoProgrammer-de.md#ein-unterbrochenes-schreiben)).
- Die Fehlerbits des IOmcu auf STATUS für Überstrom, Übertemperatur und
  Stall (`LINK_FAULT_OVERCURRENT`, `LINK_FAULT_OVERTEMP`,
  `LINK_FAULT_STALL`) sind definiert, werden aber von keinem Code gesetzt.
- Die Meldungen nennen den Fehler und sagen nicht, dass SERVO und MOTOR
  aus sind; die Leiste zeigt SIGNAL AUS oder SICHER.
- Mit einem IOmcu älter als 4.31 bleibt ein Netzteil, das ein Port über
  eine fehlende Antwort oder einen fehlenden Messwert hinweg behält, an,
  bis der Port loslässt. Das Panel hat währenddessen keinen gültigen
  Messwert, daher greifen ÜBERSTROM und ÜBERSPANNUNG nicht; der eigene
  Schutz des PD mini und die Abschaltung des IOmcu für einen absinkenden
  Eingang greifen.

### Grenzen der Hardware

Firmware kann nicht eingreifen, wenn die Platine nicht läuft:

- Der IOmcu im Reset oder in BOOTSEL gehalten. Seine Pins sind Eingänge,
  die Bank und die Ports senden also keinen Puls, aber ein offener Eingang
  eines Servos oder ESC (Electronic Speed Controller) kann einen Pegel
  lesen. Der PD mini hat seinen UART nur am IOmcu und behält seinen Ausgang,
  bis der IOmcu wieder läuft. Das Monoflop unten deckt das nicht ab: das
  Panel sendet seinen Heartbeat weiter. Ein Pull-down an jeder
  Signalleitung deckt die Pulse ab; ein zweites Monoflop, das die
  Hauptschleife des IOmcu selbst nachtriggert und dieselben Schalter und
  einen Schalter hinter dem PD mini steuert, deckte den Rest ab. Keines von
  beiden ist spezifiziert.
- Panel und IOmcu beide weg. Nichts schaltet den PD mini oder den
  Leistungspfad. Abgedeckt durch das Monoflop.
- Der PD mini antwortet auf seinem UART nicht. Der IOmcu sendet ein blindes
  OFF nur an ein Modul, das geantwortet hat und dessen OFF-Argument bekannt
  ist. Das Monoflop deckt das nicht ab, solange beide Platinen laufen. Ein
  Lastschalter hinter dem Ausgang des PD mini, offen, solange ihn kein Pin
  des IOmcu geschlossen hält, deckte es ab; er ist nicht spezifiziert.

Am Bring-up-Prüfstand blieb der Ausgang des PD mini während eines
Ausfalls des IOmcu von 15s in BOOTSEL an, und ein Power-on-Reset trennt das
USB des IOmcu für 14,5 bis 15s. Wie lange ein echter Reset den PD mini vor
dem OFF des Starts anlässt, ist nicht gemessen.

## ESC-Einstellungen über die Signalleitung

[Die Pages für ESC-Einstellungen](LinkEsc-de.md#was-jedes-ereignis-tut) nennen Leitung und Versorgung für jedes von SERVO oder MOTOR EIN, STOP, verlorenem Link, Fehler und Neustart. Solange die Page einen Pin hält, lassen sich SERVO und MOTOR nicht einschalten, und ein Fehler parkt die Leitung und schaltet den PD mini aus.

Ein gestoppter DShot-Pin wird in beiden Modi low getrieben, auch bei bidirektionalem DShot: ab der Zuordnung, bei SERVO und MOTOR AUS, STOP, einem Fehler, einem verlorenen Link und der Failsafe-Flanke, bis zum nächsten Einschalten ([DShot](DShot-de.md#ein-gestoppter-pin-wird-low-getrieben)). Eine bidirektionale Leitung, die ohne Frames high liegt, wäre die Eintrittsbedingung der Bootloader von Familie S, Bluejay und AM32. Ein Pin, den die Session für ESC-Einstellungen hält, ist an die Session freigegeben und wird nicht low getrieben.

## Vorausgesetzte externe Schaltung: das Monoflop

Die Sicherheitsleitung ist GPIO28 (General-Purpose Input/Output) des Panels,
ein freier Pin der 7-Zoll-ESP32-P4-Displayplatine: IO28 des 12-poligen
Headers P3 (`PANEL_HEARTBEAT_PIN` in `board_pins.h`). Sie trägt Flanken,
keinen Pegel. Das Output Enable des IOmcu und der Leistungspfad für Servos
und ESC (Electronic Speed Controller, Motorregler) müssen hinter einem
retriggerbaren Monoflop liegen, das nur angezogen bleibt, solange Flanken
eintreffen. Absturz, hängender Task, Reset, Brown-out und abgestecktes Kabel
führen dann zum selben Ergebnis: keine Flanken, kein Ausgang, unabhängig von
der Firmware an beiden Enden.

Das Zeitfenster des Monoflops beträgt etwa 150ms. Der Heartbeat kommt aus
der Control-Task des Panels. Diese läuft alle 5ms auf dem Kern, der nicht
zeichnet; ihre Periode hängt daher nicht von der Zeit zum Zeichnen eines
Frames ab. Das Fenster von 150ms liegt innerhalb des Link-Failsafes von
200ms des IOmcu. Die Reserve gegenüber der Task-Periode fängt verspätete
Durchläufe ab.

Das Monoflop sitzt auf den Trägerplatinen des Servo Moduls, Board 3
und Board 4 (das Servo Modul(9x)): dort schaltet es die Servoschiene zusammen mit
RAIL_EN und CRIT_N frei. Das RP2350-CAN-Modul und der rbmod-Carrier haben
keins. Auf dem Bring-up-Prüfstand erreichen die
Flanken über eine direkte Leitung vom Heartbeat-Pin des Panels den GPIO 3 des IOmcu, weshalb
sich dieser Prüfstand einschalten lässt.
Auf dem Servo Modul(9x) erreicht der Heartbeat des Displays am IOmcu GPIO 37
über 22kΩ ([Link: Das Servo Modul(9x)](Link-de.md#das-servo-modul9x)).

Das Monoflop wird von den Flanken des Panels nachgetriggert und nimmt die
Ausgänge weg, wenn diese ausbleiben. Was es gegenüber der direkten Leitung
hinzufügt: Es tut das, ohne dass die Firmware des IOmcu etwas tun muss.
Die folgende Tabelle unterscheidet drei Fälle. Das Monoflop deckt zusätzlich
den mittleren Fall ab:

| | Direkte Leitung und Firmware | Mit Monoflop |
|---|---|---|
| Das Panel sendet keinen Heartbeat mehr, der IOmcu läuft fehlerfrei | schaltet die Pulse aus nach HEARTBEAT_MAX_GAP_MS | dasselbe, nach seiner eigenen Zeit |
| Das Panel sendet keinen Heartbeat mehr und der IOmcu kann nicht handeln (hängt, oder bedient seinen Monitor nicht) | der Schleifen-Watchdog des IOmcu setzt ihn 500ms nach seinem letzten Durchlauf zurück: Jeder Pin wird freigegeben, der PD mini geht binnen 3.500ms nach dem Start aus | die Ausgänge fallen trotzdem weg, ohne die 500ms |
| Das Panel läuft fehlerfrei und der IOmcu verhält sich falsch | einen Core 0, der in seiner Schleife stehen bleibt, setzt der Schleifen-Watchdog zurück; für einen, der sie durchläuft und falsch treibt, bleiben STOP am Panel und der Link-Watchdog | **keine Hilfe**: das Panel sendet weiter den Heartbeat, das Monoflop bleibt bestromt |

Die dritte Zeile ist kein Fall, für den das Monoflop da ist. Der
[Schleifen-Watchdog des IOmcu](#schleifen-watchdog-des-iomcu) deckt den
stehenden Core in den Zeilen zwei und drei ab; er ist ein Teil desselben
Chips und läuft an demselben Takt und derselben Versorgung, also ist er kein
zweiter Kanal. Einen IOmcu, der seine Schleife durchläuft und falsch treibt,
deckt keine Hardware in diesem Entwurf ab. Solange das Monoflop fehlt, sind
die Firmware an beiden Enden und der Watchdog des Chips die gesamte
Verriegelung.

## Heartbeat-Überwachung

Der IOmcu prüft den Heartbeat zusätzlich in der Firmware, weil ein
Monoflop Heartbeat und Rauschen nicht unterscheiden kann. Die Konstanten aus
[`heartbeat.h`](https://github.com/subtilitas/rcbench/blob/main/shared/safety/include/heartbeat.h):

| | Wert | |
| --- | ---: | --- |
| Flankenabstand des Panels | 20ms | `HEARTBEAT_PERIOD_MS`, eine Flanke alle 20ms, also alle 4 Perioden der Control-Task zu 5ms, nicht je Frame |
| Akzeptierter Abstand | 4–150ms | kürzer gilt als Rauschen; länger bedeutet, dass die für STOP zuständige Schleife steht |
| Gute Abstände, bevor der Leitung vertraut wird | 4 | 80ms bei der Rate des Panels |

Die Prüfung ist asymmetrisch: vier gute Abstände, bevor der Leitung vertraut
wird; ein schlechter Abstand oder ein stilles Fenster, und das Vertrauen ist
weg. Der IOmcu verweigert das Einschalten, solange der Leitung nicht
vertraut wird, und schaltet seine Ausgänge aus und setzt seinen Arm-Latch,
sobald sie ausbleibt. Ein Flash-Fenster (17 bis 25ms) hält die Schleife an, die die Leitung abtastet. Die Schleife meldet dem Monitor die Länge jedes Fensters (`heartbeat_mon_window()`); der Monitor rechnet sie den beiden Abständen neben der als Nächstes abgetasteten Flanke zu, bevor er mit 4ms vergleicht. Das Vertrauen in die Leitung bleibt: kein FAULT 10, kein Arm-Latch, kein abgewiesenes Einschalten von SERVO, MOTOR oder der Versorgung. Die Obergrenze von 150ms bleibt.

Der Heartbeat wird von der Control-Task erzeugt, die STOP besitzt und alle 5ms
auf Kern 1 läuft, dem Kern, der nicht zeichnet. Er kommt nicht von einem
Timer oder einer Peripherie und nicht aus der Schleife, die zeichnet: ein
Panel, das aufgehört hat zu zeichnen, lässt sich noch stoppen. Den Touch-Controller
liest eine eigene Task, Priorität 5 auf Kern 0, dem Kern, der zeichnet. Die
Control-Task nimmt deren Ereignisse aus einer Queue und beurteilt den
Controller nach der Zeit seit dessen letzter Antwort: 500ms ohne Antwort
schalten SERVO und MOTOR aus und stoppen den Heartbeat. Der Eingang des
IOmcu hat einen Pull-down, sodass ein unversorgtes oder abgestecktes
Panel als Leitung ohne Flanken gelesen wird.

## STOP-Taster am Prüfstand

Ein STOP-Taster am Prüfstand liegt in Reihe mit der Heartbeat-Leitung,
zwischen Panel-GPIO28 und IOmcu-GPIO 3. Gedrückt öffnet er die Leitung. Ein
unterbrochenes oder abgezogenes Kabel öffnet sie genauso, und der IOmcu
kann beides nicht unterscheiden: In beiden Fällen kommen keine Flanken.

| Schritt | Was geschieht |
| --- | --- |
| Die Leitung öffnet | 150ms keine Flanke (`HEARTBEAT_MAX_GAP_MS`): Der IOmcu misstraut der Leitung, schaltet seine Ausgänge aus, setzt seinen Arm-Latch und setzt STATUS-Bit 10, LINK_FAULT_HEARTBEAT. Der PD-mini-Ausgang geht aus |
| Das Band | FEHLER 10; mit SETUP > PANEL > Hardware-STOP auf EIN ein roter Chip HWSTOP an der Stelle von FEHLER. Die Einstellung ändert das Band und das Endwort eines Laufs, sonst nichts |
| Gedrückt bei SERVO oder MOTOR EIN | der IOmcu lehnt das nächste Schreiben von ARM durch das Panel mit NOT_ARMED ab, 50 bis 55ms nachdem er der Leitung misstraut. Das Panel setzt einen Stopp vom IOmcu: seine Bank ohne Pulse, das Kommando auf 0, ein Lauf beendet, alle Ausgänge aus, der Zustandschip im Band SIGNAL AUS, solange Bit 10 steht. Es hält seinen eigenen Heartbeat 300ms an (`ARMING_STOP_WITHHOLD_MS`) und lässt die Leitung dann wieder flanken; der Stopp bleibt gesetzt, also geht nichts ohne neues Halten an. Die Zelle `event` des Laufs: Mit EIN liest das Panel STATUS, nachdem die Ausgänge aus sind, und Bit 10 ohne Bit 01 schreibt `STOP`; jede andere Antwort, keine Antwort oder die Einstellung AUS schreibt `ERROR LINK` ([Ereignisse in einer Laufdatei](Screens-bench-de.md#ereignisse-in-einer-laufdatei)) |
| Die Leitung schließt | die erste Flanke beendet eine Lücke über 150ms und zählt als schlechter Abstand; 4 gute Abstände von 20ms später vertraut der IOmcu der Leitung und löscht Bit 10, 80 bis 100ms nachdem die Leitung schließt. Das Bit rastet nicht ein |
| Das Band wieder | das Panel liest STATUS alle 500ms, bei der ersten 50ms-Abfrage nach 500ms, also im Abstand von 500 bis 555ms. Solange das Band HWSTOP zeigt, liest es STATUS stattdessen bei jeder 50ms-Abfrage, im Abstand von 50 bis 55ms, und das erste Lesen ohne Bit 10 beendet das (`status_poll.h`). Das Bild nach dem Lesen zeichnet das Band ohne das Bit, mit etwa 60Hz. HWSTOP verschwindet 80 bis etwa 180ms nachdem die Leitung schließt; FEHLER 10, mit AUS, 80 bis etwa 680ms |
| SERVO EIN, MOTOR EIN | gesperrt, bis jemand die Taste 2s hält: Der Arm-Latch des IOmcu bleibt bis CLEAR gesetzt, und das Panel schreibt CLEAR, sobald STATUS Bit 10 als gelöscht liest ([Das erste Einschalten nach einem Stopp](#das-erste-einschalten-nach-einem-stopp)) |

Die 80 bis 180ms und die 80 bis 680ms sind aus diesen Perioden berechnet:
100ms für den IOmcu, 55ms oder 555ms bis zum nächsten Lesen, 3ms des
Bench-Lesens davor und 17ms bis zum nächsten Bild. Sie sind nicht gemessen.
Bis ein Lesen Bit 10 enthält, bleiben die Lesevorgänge 500ms auseinander,
daher erscheint HWSTOP 150 bis etwa 730ms nach dem Drücken des Tasters. Das
schnelle Lesen fügt, solange HWSTOP steht, 18 STATUS-Lesevorgänge pro
Sekunde hinzu, 72 CAN-Frames ([Link](Link-de.md#abgelehnte-frames)). Das
Prellen eines Tasters kommt mit seiner eigenen Dauer hinzu: Jeder
Prellabstand unter 4ms gilt als Rauschen und startet die 4 guten Abstände
neu. Das Prellen eines bestimmten Tasters ist nicht gemessen.

Bei SERVO oder MOTOR EIN gedrückt beginnen die 300ms des Panels bis etwa 210ms nach dem
Drücken: 150ms für den IOmcu, 55ms bis zum nächsten Schreiben von ARM, ein
Durchlauf von 5ms. Ein Taster, der vor dem Ende der 300ms gelöst wird, bis
etwa 510ms nach dem Drücken, lässt HWSTOP bis etwa 700ms nach dem Drücken
stehen. Diese Zeiten sind berechnet, nicht gemessen. Ein Druck kürzer als
150ms abzüglich der Zeit seit der letzten Flanke lässt keine Lücke, die der
IOmcu sieht, und nichts stoppt. Auf dem Host getestet in `test_safety_gate`,
der Druck 200ms bis 2s gehalten in 55 Phasen der Abfrage.

Solange der eigene STOP des Panels gesetzt ist, während sein Lösen läuft
und 1000ms danach (`STOP_LATCH_GRACE_MS`), hält das Panel die Leitung selbst
an, und das Band lässt Bit 10 in beiden Formen weg ([STOP: anhalten
und lösen](Stop-de.md)). Ein in dieser Zeit gedrückter Taster erscheint, sobald
die Frist endet. Bei unterbrochener Verbindung zeigt das Band keine
Fehlerbits, also weder FEHLER 10 noch HWSTOP. Auf dem Host getestet in
`test_band_hwstop`.

## Arm-Latch

Der IOmcu hält einen Arm-Latch. Solange er gesetzt ist, wird ein
Schreiben von ARM mit NOT_ARMED abgewiesen, und die Bank gibt keine Pulse aus,
was immer im Register ARM steht.

| Setzt den Latch | Bedingung |
| --- | --- |
| Ein Start des IOmcu | Einschalten, ein Reset, der RUN-Pin, ein Neuflashen |
| Stille auf dem Link | 200ms ohne Anfrage, zusammen mit dem Link-Failsafe |
| Der Heartbeat verliert das Vertrauen | auf einer Leitung, der vertraut wird: ein Abstand unter 4ms oder über 150ms, oder 150ms ohne Flanke. Eine Leitung, der nicht vertraut wird, setzt bei einem verworfenen Abstand keinen Latch |
| Ein abgewiesenes ARM | ein Schreiben von ARM, das mit NOT_ARMED beantwortet wurde; ein CLEAR mit anschließend abgewiesenem ARM lässt den Latch also gesetzt |

Eines löscht ihn: das Schreiben von 0x5AFE in CLEAR auf der Control-Page.
Dasselbe Schreiben verlässt den Link-Failsafe (FEHLER 01). Den Fehler des
Heartbeat (FEHLER 10) berührt es nicht; der erlischt erst, wenn die Leitung
wieder Flanken zeigt. Das Panel schreibt CLEAR an vier Stellen, jede ein
2s-Halten einer Person:

| Schreibt | Bedingung |
| --- | --- |
| Das Einschalten | SERVO EIN oder MOTOR EIN 2s gehalten; CLEAR, sobald der IOmcu dem Heartbeat vertraut, dann der Frame, der einschaltet |
| Das Lösen von STOP | der STOP-Latch gelöst und der IOmcu meldet alle Ausgänge aus ([STOP: anhalten und lösen](Stop-de.md)) |
| FAILSAFE LÖSEN, der erste der Schritte von SERVO EIN auf SERVO | SERVO EIN oder SERVO EIN + START 2s gehalten bei SERVO und MOTOR AUS, während STATUS FEHLER 01 und nicht FEHLER 10 zeigt; nicht bei gedrücktem STOP, bei einem Programmierer, der einen Port hält, und ohne Link. FEHLER 01 muss innerhalb von 500ms erlöschen (`SERVO_SEQ_CLEAR_MS`), sonst enden die Schritte mit allen Ausgängen aus |
| FAILSAFE LÖSEN vor dem eigenen ON einer Versorgung: NETZTEIL EIN und PROG 5V EIN auf SUPPLY, die Servoversorgung und PROG 5V EIN auf RECEIVER | EIN 2s gehalten bei SERVO und MOTOR AUS, während STATUS FEHLER 01 und keinen anderen Fehler zeigt; nicht bei gesetztem STOP, bei einem Programmierer, der einen Port hält, und ohne Link. FEHLER 01 muss innerhalb von 500ms erlöschen, sonst wird das ON nicht gesendet |

FAILSAFE LÖSEN gibt es, weil der IOmcu in seinem Failsafe jedes ON einer
Versorgung abweist und die Schritte von SERVO EIN PROG 5V oder den PD mini
einschalten, bevor das Servosignal kommt. Es schreibt kein ARM und schaltet
nichts ein. Jeder Ausgang braucht weiter sein eigenes EIN.

Vor dem eigenen ON einer Versorgung prüft das Panel die Bedingungen am Ende
des Haltens, in jedem Frame der Wartezeit und an einem STATUS, der direkt vor
dem Schreiben gelesen wird. Das ON geht, sobald FEHLER 01 erloschen ist. Ein
STOP, ein AUS, das Verlassen des Bildschirms, ein Touch-Verlust oder ein Fehler
in der Wartezeit verwirft das ON, und ein CLEAR, das noch in der Warteschlange
steht, wird nicht geschrieben. Fehlt eine Bedingung oder fällt sie weg,
zeigt das Alarmband den Grund, und das ON wird nicht gesendet.

Ein EIN der DURCHLEITUNG, das noch auf die Leitung des Empfängers wartet,
endet bei einem Fehler wie bei einem Stopp (`rx_pass_link_error()`); eine
laufende Durchleitung bleibt an.

Jedes CLEAR geht durch eine Funktion (`start_clear_write()`). Sie beendet ein
EIN der DURCHLEITUNG, das noch auf die Leitung des Empfängers wartet: der
IOmcu schließt die Leitung in seinem Failsafe, und ohne diesen Schritt folgten
die Ausgänge dem Empfänger allein durch das CLEAR. RECEIVER zeigt dann `NICHT
ÜBERNOMMEN: NEU TIPPEN`. Die Leitung des Empfängers öffnet von selbst wieder;
sie ist ein Eingang. Eine laufende Durchleitung bleibt an.

Host-getestet in `test_servo_start_seq`, `test_servo_drive_ready`,
`test_servo_rauto_seq`, `test_start_clear`, `test_on_clear` und
`test_supply_refused`; der Control-Task, der sie aufruft, ist nicht
host-getestet.

Das Schreiben von ARM, das das Panel bei jedem
Poll alle 50ms bei SERVO oder MOTOR EIN sendet, trägt kein CLEAR und bringt
einen IOmcu mit gesetztem Latch daher nie zurück.

Der Latch ist vom Link-Failsafe getrennt. Das ON der Versorgung und die
STATUS-Page lesen das Failsafe und den Heartbeat und nicht den Latch: nach
einem Start meldet STATUS Idle ohne Fault-Bit, und ein ON der Versorgung wird
vor dem ersten Einschalten von SERVO oder MOTOR angenommen. Der Latch steht nicht auf STATUS. Ein
IOmcu mit gesetztem Latch zeigt sich als abgewiesenes Einschalten, das das
Panel als `Der IOmcu hat ausgeschaltet. Schalte neu ein.` meldet. Ist das Modulsignal
EIN oder die Einschaltkarte des Servo Moduls offen, lautet die Meldung
`IOmcu und Servo Modul haben ausgeschaltet. Drücke STOP, halte ihn 2s, dann schalte neu ein.`:
Das Einschalten des Modulsignals wird abgelehnt, bis STOP gelöst ist.

Das Panel hat für dieselben Ereignisse eine eigene Regel. Antwortet der
IOmcu nicht, während SERVO oder MOTOR EIN ist oder ein Einschalten
auf die Leitung wartet, setzt das Panel bei diesem Poll einen Stopp: die
eigene Bank schaltet die Pulse aus, das Gas geht auf null, eine gehaltene
Servo-Position wird losgelassen, und der Heartbeat stoppt. Eine ausbleibende
Antwort wird nach dem Timeout von 1000ms bemerkt, oder sofort, wenn der
CAN-Controller (Controller Area Network) des Panels bus-off ist. Jeder
Austausch zählt, nicht nur das Lesen der Bench-Page im Poll: das Schreiben
von ARM und THROTTLE, das darauf folgt, ein Page-Dienst, ein Servo-Refresh,
das Lesen von STATUS. Endet einer ohne Antwort, gilt der Link beim nächsten
Durchlauf der Control-Task als ausgefallen, und bis dahin sendet das Panel
nichts mehr darauf. Solange SERVO oder MOTOR EIN ist oder ein Einschalten
wartet, wird der Stopp gesetzt, sobald dieser Austausch endet, ohne auf den
Durchlauf zu warten. Eine Bank,
die ohne angeschlossenen IOmcu eingeschaltet ist, der simulierte Prüfstand,
wird auf dieselbe Weise bei dem Poll gestoppt, bei dem ein IOmcu zum
ersten Mal antwortet, bevor ein ARM an ihn geschrieben wird.

### Neustart des IOmcu während eines Laufs

Der IOmcu stellt seine Ausgangszuordnung aus dem Flash wieder her und
startet mit gesetztem Latch und ohne Kommando. Die Bank des Panels ist noch
bis zu 1000ms eingeschaltet. Zwei Fälle:

- Das Panel bemerkt den Ausfall. Es setzt einen Stopp und
  schreibt von da an ARM = 0.
- Das Panel bemerkt ihn nicht, weil die Anfrage wiederholt wurde, bis der neu
  gestartete IOmcu antwortete. Sein nächstes Schreiben von ARM wird
  mit NOT_ARMED abgewiesen, und bei dieser Antwort setzt das Panel einen
  Stopp.

In beiden Fällen bleiben die Ausgänge aus, bis du SERVO EIN oder MOTOR EIN hältst. Auf dem Host
getestet in `test_safety_gate` für Ausfälle von 5, 30, 50, 60, 300, 1000 und
5000ms bei je 55 Reset-Phasen und drei Modellen der Leitung. Wie lange der IOmcu vom Reset bis zu seinem ersten
beantworteten Frame braucht, ist nicht gemessen.

Der Ausgang des PD mini wird zuerst ausgeschaltet. Gleich nachdem die
Verdrahtung wiederhergestellt ist, und vor dem Sensorbus, dem Löschen im
Speicher, Core 1 und dem CAN-Controller, liest der IOmcu das Modul und
schreibt OFF an einen Ausgang, der an gelesen wird (`supply_boot_off()`).
Nach einem fehlgeschlagenen WHO_AM_I wird die Anfrage erneut gesendet
(`pdmini_hurry()`), mit 415ms je Versuch. Unter AUTO werden so alle sieben
Raten in 2,9s versucht. Das
Warten endet, wenn das Modul aus gelesen wird, oder nach 3500ms
(`SUPPLY_PAGE_BOOT_OFF_MS`); ein Modul, das nicht antwortet, verzögert den
Link bei jedem Start um so viel. Auf dem Host getestet in
`test_supply_boot`: ein bei fester Rate angelassenes Modul ist binnen 100ms
nach Beginn des Wartens aus, und bei jeder AUTO-Rate binnen 3500ms.

### Das erste Einschalten nach einem Stopp

Der Heartbeat wird zurückgehalten, solange ein Stopp gesetzt ist. Ein
Stopp allein aus der Ablehnung von ARM durch den IOmcu hält ihn 300ms an
(`ARMING_STOP_WITHHOLD_MS`), das Doppelte der 150ms-Grenze des IOmcu; dann
flankt die Leitung wieder, und der Stopp bleibt gesetzt
([STOP-Taster am Prüfstand](#stop-taster-am-prüfstand)). Ein
Einschalten löst den Stopp am Panel, der Heartbeat läuft wieder, und der Monitor
des IOmcu braucht fünf Flanken, bevor er der Leitung vertraut: 100 bis
125ms bei den 5ms der Control-Task. Das Panel wartet 100ms, liest dann
einmal je Durchlauf das Fault-Register von STATUS, bis das Heartbeat-Bit
gelöscht ist, und schreibt erst dann CLEAR und den Frame, der einschaltet. Ist
das Bit 300ms nach dem vollendeten Halten nicht gelöscht, gibt das Panel
das Einschalten auf und schreibt nichts, der
Latch des IOmcu bleibt also gesetzt. Eine Antwort, die später als
diese 300ms zurückkommt, wird nicht verwendet, was immer sie sagt.

Der Alarm nennt die Ursache aus den Fehlerbits des IOmcu zum Zeitpunkt der
Ablehnung ([Bildschirme, Ein Einschalten, das der IOmcu ablehnt](Screens-de.md#ein-einschalten-das-der-iomcu-ablehnt)).

Dieselben 300ms gelten durch die Schreibvorgänge, die folgen. Das Panel
fragt die Frist vor dem CLEAR und vor dem Frame, der einschaltet, erneut ab,
weil das Freigeben des Servos davor und das CLEAR selbst spät beantwortet
werden können. Ist die Frist vor dem CLEAR abgelaufen, wird das Einschalten wie
oben aufgegeben, und nichts wird geschrieben. Ist sie nach einem quittierten
CLEAR abgelaufen, wird kein Frame geschrieben, und das Panel setzt einen Stopp:
das CLEAR hat den Latch des IOmcu gelöst, und kein Register
setzt ihn wieder, also hält der Stopp den Heartbeat zurück, und der
IOmcu setzt seinen Latch, sobald er der Leitung nicht vertraut,
innerhalb von 150ms. Die Grenze der Frist ist der Frame, der einschaltet,
selbst. Er wird zur Frist oder davor geschrieben, und seine Quittung kann
bis zum Timeout von 1000ms (`LINK_HOST_TIMEOUT_MS`) später eintreffen; der
IOmcu hat dann die angefragte Rolle eingeschaltet, in Ruhe: Gas 0
für MOTOR & ESC und dessen Stick-Läufe, Ruderflächen zentriert für SERVO. Das Panel macht das nicht rückgängig. Bleibt ein Austausch des Einschaltens
unbeantwortet (das Lesen von STATUS, das Freigeben des Servos, CLEAR oder
der Frame, der einschaltet), hat er den Timeout von 1000ms abgewartet
oder die Leitung nicht erreicht: das ist der Link, der unter einem Einschalten
ausfällt, und das Panel setzt einen Stopp wie oben. Eine Ablehnung ist
eine Antwort und lässt SERVO und MOTOR AUS, ohne Stopp. Ohne
angeschlossenen IOmcu schaltet das Panel seine eigene Bank nach den
100ms ein.

### Ein Pulsbereich unterwegs

Der Frame zum Einschalten enthält ARM, THROTTLE und die Polzahl,
aber kein CHAN_CFG. Leerlaufpuls und Vollgaspuls werden separat an den IOmcu
übertragen. Eine Änderung, eine auf OUTPUTS geschriebene Zuordnung, eine
Link-up-Flanke oder der Start des Panels markiert dieses Wertepaar als noch
zu übertragen. Auch ein Neustart oder Update des IOmcu erzeugt eine
Link-up-Flanke. Das Panel überträgt das Paar bei einem Poll im Takt von
50ms, nachdem ARM = 0 quittiert wurde und mindestens 300ms
(`ENDPOINTS_SETTLE_MS`) seit der letzten Änderung vergangen sind. Es liest
CHAN_CFG, weist das Paar den Gaskanälen zu und schreibt die Seite, falls sie
abweicht. Der IOmcu übernimmt CHAN_CFG in seine Ausgänge, bevor er das
Schreiben quittiert. Die Quittung enthält die gespeicherten Werte.

| Ergebnis des Abgleichs | Ausstehendes Wertepaar | Einschalten bei bestehendem Link |
| --- | --- | --- |
| die Seite hält das Paar schon | erledigt, nichts geschrieben | geht weiter |
| das Schreiben wird quittiert, und jeder Gaskanal hat das Paar gespeichert | erledigt | geht weiter |
| das Lesen oder das Schreiben bleibt unbeantwortet | offen, beim nächsten Poll erneut gesendet | `Pulsbereich noch nicht an den IOmcu gesendet. Schalte neu ein.` |
| das Lesen wird abgelehnt | beendet, `Der IOmcu nennt seinen Pulsbereich nicht. Aktualisiere ihn über UPDATES.` | `Kein Pulsbereich vom IOmcu. Aktualisiere die IOmcu-Firmware, dann schalte neu ein.` |
| der Leerlaufpuls liegt weniger als 100us unter dem Vollgaspuls | beendet, nichts gesendet, `Nicht gesendet: Leerlaufpuls weniger als 100us unter Vollgaspuls. Senke Leerlaufpuls.` | `Leerlaufpuls weniger als 100us unter Vollgaspuls. Ändere einen, dann schalte neu ein.` |
| das Schreiben wird abgelehnt | beendet, `Der IOmcu nimmt diesen Pulsbereich nicht an. Ändere Leerlaufpuls oder Vollgaspuls.` | `IOmcu hat den Pulsbereich abgelehnt. Ändere Leerlaufpuls, Vollgaspuls oder ZIEL.` |
| das Schreiben wird quittiert, und ein Gaskanal hat ein anderes Paar gespeichert | beendet | `Der IOmcu hat einen anderen Pulsbereich. Ändere Leerlaufpuls oder Vollgaspuls.` |

Die Warnung zu einem abgelehnten oder vertauschten Wertepaar verschwindet
vor Ablauf ihrer 30s aus der Leiste, sobald ein späterer Abgleich das
verlangte Paar auf der Seite findet oder das Schreiben bestätigt wird.
Dasselbe gilt für `Der IOmcu nimmt die Polzahl nicht an. Ändere Motorpole in OPTIONEN auf MOTOR & ESC.`: Diese Meldung
verschwindet, sobald eine spätere Polzahl übernommen wird.

Das Panel prüft den Zustand des Pulsbereichs vor CLEAR, nach der Freigabe
des Servos und dem Aktualisieren der Pulsrate. Ist der Bereich gesperrt
oder noch nicht übertragen, schreibt es nichts, auch kein CLEAR. Die
Ausgänge bleiben aus und in Ruhe. Nach einem quittierten
CLEAR prüft es erneut. Traf während CLEAR eine Änderung ein, sendet es
keinen Frame zum Einschalten. Die dritte Prüfung folgt nach der
Quittung dieses Frames. Traf während seiner Übertragung eine Änderung
ein, schreibt das Panel im nächsten Austausch ARM = 0: der IOmcu ist für diesen einen Austausch in Ruhe eingeschaltet
auf dem Bereich, den er hielt (Dauer nicht gemessen), und die Bank des
Panels schaltet nicht ein. Die Bildschirme des Panels können dort
keine Änderung veröffentlichen: die beiden Zeilen auf OPTIONEN sind
gesperrt, solange MOTOR EIN gehalten wird und solange ein Einschalten auf seine Antwort
wartet. VERWERFEN auf SETUP, das einen ungespeicherten Wert zurücksetzen
kann, liegt auf einem anderen Bildschirm und nimmt keinen Tipp an, solange
SERVO oder MOTOR EIN ist, und das Verlassen von MOTOR & ESC oder SERVO
schaltet beide aus.

Die Control-Task übernimmt sowohl den Abgleich des Pulsbereichs als auch
das Einschalten. Beide können daher nicht gleichzeitig übertragen
werden. Ein abgelehntes Einschalten wird nicht automatisch wiederholt;
halte die Taste erneut. STOP ist davon unberührt. Auch ein abgelehntes oder abweichend
gespeichertes Wertepaar wird nicht automatisch erneut gesendet. Nach einer
Änderung, einer Zuordnung oder einem Link-up bleibt die Sperre bestehen,
bis ein Abgleich das verlangte Paar bestätigt. Eine erneute Ablehnung
behält die Sperre bei und nennt den Grund.

Wer einen IOmcu angeschlossen hat, der die Seite ablehnt, liest beim
Link-up `Der IOmcu nennt seinen Pulsbereich nicht. Aktualisiere ihn über UPDATES.` und bei jedem
Halten von MOTOR EIN oder SERVO EIN `Kein Pulsbereich vom IOmcu. Aktualisiere die IOmcu-Firmware, dann schalte neu ein.`. Mit diesem IOmcu gehen SERVO und MOTOR nicht
an. Das Panel bietet beim Link-up das IOmcu-Image an, das es mitbringt,
nach seinem eigenen Halten von 2s; der IOmcu startet nach dem Update neu,
und der folgende Link-up markiert das Paar erneut zur Übertragung. Ohne IOmcu schaltet die
eigene Bank des Panels ein.

Eine Änderung zur Zeit 0 wird beim ersten Poll ab 300ms abgeglichen: Ein
Poll bei 299ms lässt sie offen, ein Poll bei 300ms verarbeitet sie. Die Zeit wird
modulo 2^32ms genommen, also läuft die Ruhezeit über den Überlauf der
Millisekundenuhr hinweg. Die Zeilen der beiden Werte auf OPTIONEN sind
gesperrt, solange MOTOR EIN gehalten wird, und das Halten dauert 2s, also ist eine
Änderung vor dem Druck in der Regel während des Haltens abgeglichen.

Ohne Link schaltet die eigene Bank des Panels ein, und nichts wird
geschrieben. Kehrt der Link zurück, wird das Paar erneut zur Übertragung markiert, und
der IOmcu bleibt bis zu einer Antwort ohne Pulse; eine Ablehnung von vor dem Link-up
dauert also bis zum ersten Poll danach, und nur dann weiter, wenn dieser
Poll erneut abgelehnt wird. Auf dem Host getestet in `test_endpoints_link`
und `test_arming`. Die Control-Task des Panels, die den Zustand liest und
den Hinweis zeigt, ist nicht in der Coverage-Zahl.

## Ein Auftrag gilt für das Ziel, für das er gedrückt wurde

Was ein Servo oder einen ESC antreibt oder versorgt, wird auf dem Bildschirm
verlangt und von einer anderen Task des Panels ausgeführt: von der
Steuer-Task für den Prüfstand, von der Bluetooth-Task für einen Port des
Servo Moduls. Dazwischen kann sich das Ziel ändern: durch eine
Einstellungssicherung, die von einer langsamen Karte spät gelesen wird, oder
einen Port, der an einen anderen Pin gebunden wird. Der Auftrag trägt sein
Ziel (`shared/base/include/order_target.h`), und die Task, die ihn ausführt,
vergleicht es mit dem Ziel dieses Augenblicks.

| Auftrag | Ziel genommen | Anderes Ziel bei der Ausführung |
| --- | --- | --- |
| SERVO EIN von LIVE, SWEEP, RUDER und das Einschalten eines Laufs | am Beginn des 2s-Haltens, bei einem Lauf an seinem Start | abgelehnt, SERVO bleibt AUS, `ABGELEHNT: SERVOPORT SEIT DEM DRUCK GEÄNDERT. PRÜFE PORT, DRÜCKE DANN NOCH EINMAL` |
| Eine Position, ZENTRIEREN, ein Sweep | beim Druck, in einem Lauf das des Laufs | nichts bewegt sich, dieselbe Meldung; ein laufender Sweep bleibt stehen, wo er ist (HOLD), am Prüfstand und am Modul |
| VERBINDEN von KST und HITEC | bei VERBINDEN | nichts wird versorgt, `Der Port hat sich nach VERBINDEN geändert, nichts startete. Prüfe PORT, verbinde neu.` |
| VERBINDEN von ESC WIRE und YGE | bei VERBINDEN, der auf der Seite gewählte Port | nichts wird versorgt; YGE meldet dasselbe, ESC WIRE nennt seine Zeile ZIEL |
| STOP, SERVO AUS, MOTOR AUS, NETZTEIL AUS, Loslassen, Anhalten, Abbrechen, VERLASSEN | keines | sofort ausgeführt, nie verglichen |

Verglichen wird:

| Auftrag | Verglichen |
| --- | --- |
| Aufträge von SERVO am Prüfstand | der Ausgang: OUTPUTS oder PORT 1 bis 4; bei einem Port auch sein GPIO |
| Aufträge von SERVO am Servo Modul | der Port S1 bis S9 und das Board des IOmcu im Modul |
| VERBINDEN von KST und HITEC am Prüfstand | der Port und sein GPIO |
| VERBINDEN von KST und HITEC am Servo Modul | der Port S1 bis S9; bei KST auch sein Programmierport am Modul |
| VERBINDEN von ESC WIRE und YGE | der Port des Servo Moduls, oder dass es einer des Prüfstands ist. Der Ausgang des Prüfstands steht mit seiner Nummer im Auftrag; sein GPIO wird nicht verglichen |

Bei OUTPUTS wird kein GPIO verglichen: die Servokanäle können mehrere haben.
Ein Fehler oder ein AUS einer Versorgung seit dem Druck wird vor einem
geänderten Port genannt.

Bei unverändertem Ziel wird ein Auftrag in dem Durchlauf ausgeführt, der ihn
nimmt, ohne Warten und ohne Ablehnung. Ein Board oder Pin, den eine Seite nicht kennt, entscheidet
nichts.

Solange ein Lauf an einem Port des Servo Moduls eingeschaltet ist, zeigen SERVO und
der Dial den Zustand EIN und bieten das Ausschalten an, gleich welches Ziel gewählt ist. Das
Ausschalten geht an den Prüfstand und, solange ein solcher Lauf oder ein Auftrag dafür
besteht, auch an das Modul; Anhalten und Loslassen gehen dann an das Modul,
und auch an den Prüfstand, wenn das Ziel einer seiner Ausgänge ist. Eine
Position, ZENTRIEREN oder ein Sweep für einen anderen Ausgang als den
eingeschalteten Port bewegt nichts und hält den laufenden Sweep an: `ABGELEHNT: EIN ANDERER
PORT DES SERVO MODULS HAT SIGNAL. SCHALTE ERST AUS, DANN NEU EIN`. Abbrechen und VERLASSEN von KST und HITEC gehen an
das Board, das die Sitzung hält. Eine Einstellungssicherung wird nicht
geladen, solange ein Lauf an einem Port des Servo Moduls eingeschaltet ist,
wie bei SERVO oder MOTOR EIN. Das Ziel bleibt, wie es ist, solange eine KST- oder
HITEC-Sitzung einen Port hält.

Nicht in der Tabelle stehen Aufträge, die ihren Port selbst tragen oder nur
einen Ausgang haben: das EIN des PD mini, PROG 5V, SERVO EIN von RECEIVER, die
Anfragen des Bildschirms SERVO MODUL. Ein Servo Modul mit demselben Board,
das an die Stelle eines anderen gebunden wird, wird nicht unterschieden.

Auf dem Host getestet in `test_order_target`, `test_cmd_judge`,
`test_servo_order_at` und mit den Tasks des Panels selbst in
`test_panel_arm_order`, `test_panel_prog_order` und `test_panel_snode`.

## Zwei IOmcus: Prüfstand und Servo Modul

Mit verbundenem Servo Modul (SETUP > WIRELESS > SERVO MODUL) steuert das
Panel zwei IOmcus: den eigenen über CAN (LOCAL) und den des Moduls über
Bluetooth LE (NODE). Beide teilen einen Zustand des Prüfstands
(`shared/safety/bench_pair.c`, einmal pro Durchlauf des Control-Tasks von
`firmware/panel/main/panel_pair.c` ausgeführt). Das lokale Einschalten ist das von
`arming.c`; ohne verbundenes Modul läuft es allein.

| Regel | Was das Panel tut |
| --- | --- |
| Jedes Einschalten des Moduls | läuft über das Paar, egal wer es anfordert (MODULSIGNAL EIN in SETUP > WIRELESS, die Seite SERVO MODUL, der Lauf der Seite SERVO an einem Modulport): ein SRV_ARM pro 2s Halten, keins solange die Karte des Moduls wartet, keins solange das Modul für die Rollen des Laufs schon eingeschaltet ist |
| Einmal Halten je Lauf auf der RUN-Karte (LIMIT RUN, RUDER AUTO an einem Modulport ohne die Freigabe des Panels) | vom Ablauf EIN + START des Laufs bis zu seinem Ende geht jedes Einschalten als SRV_RUN: das erste öffnet die RUN-Karte des Moduls, deren 2s-Halten den Lauf für das Panel und die Rollen des Laufs freigibt; das Einschalten nach jeder Sitzung des Programmierers braucht keine Karte. Die Freigabe endet mit dem Lauf (SRV_RUN-Ende), einem STOP, jedem Fehler (dem STOP des Panels), einem Halten (Latch), PANEL LOST, der Verbindung, dem IOmcu 1000ms still, einem Einschalten oder ACCEPT außerhalb des Laufs und 30000ms Signal AUS. Jedes freigegebene Einschalten wird wie jedes andere geprüft; Signal AUS, Port AUS und Schiene AUS bei jedem Ende bleiben ([Die Laufreigabe](Nodes-servo-de.md#die-laufreigabe)) |
| Einmal Halten für einen Lauf an einem Servo Modul(9x): den einer Serie sowie LIMIT RUN und RUDER AUTO von SERVO | allein das 2s-Halten am Panel, auf einer gebundenen Verbindung bei APP MODE ein: SRV_GRANT nennt einen Lauf, einen Port, seine Rollen und seine Sollwerte (ohne Portschalter versorgt die Schiene jedes eingesteckte Servo), und das Modul lehnt jedes andere EIN, jede andere Erhöhung und jedes andere Einschalten des Signals ab, solange die Freigabe steht. Sie endet mit dem Lauf, einem STOP auf einer der beiden Seiten, jedem Fehler, der Verbindung, APP MODE aus, einem Neustart auf einer der beiden Seiten und nach 30000ms ohne Wort des Laufs. Endet sie vor dem Lauf, lehnt das Modul jedes EIN, jede Erhöhung und jedes THROTTLE des Panels ab, bis zur nächsten Freigabe, einem Einschalten des Modulsignals oder einer Karte ([Die Freigabe des Panels](Nodes-servo-de.md#die-freigabe-des-panels)) |
| Eine Sitzung eines Servoprogrammierers | jedes Einschalten des Moduls abgelehnt, solange eine Sitzung einen lokalen Programmierport oder einen Modulport hält (`panel_rio_prog_held()`), wie ein lokales Einschalten: `Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`, nichts geschrieben |
| Die Rollen des Einschaltens | die, die der Anfordernde nennt (`srv_pair_ask_need()`): MODULSIGNAL EIN jede Rolle (`LINK_ARM_ALL`), Board 3 oder 4; LIVE, SWEEP, RUDER, LIMIT RUN und RUDER AUTO der Seite SERVO an einem Modulport und TEST von SERVO MODUL nur Ruder (`LINK_ARM_SURFACE`), Board 4, so dass ein Lauf eines Servos keinen Kanal einschaltet, der als Motor oder als PASS-through-Gas gebunden ist |
| Bereitschaft zum Einschalten | Rahmen des Moduls jünger als 500ms, Kanalpaket jünger als 300ms, sein IOmcu erkannt und antwortend, Platine 3 oder 4 (Platine 4 für einen Lauf einer Prüfstandsseite), kein STOP am Panel. Ein Lauf, der Schiene oder Port des Moduls einschaltet, braucht zudem den vom Modul gemeldeten Sollwert: gelesen, höchstens 6000mV und gleich dem des Laufs. Eine Ablehnung schreibt an keinen IOmcu |
| Reihenfolge | erst das Modul, dann der lokale Prüfstand. Das lokale Einschalten beginnt erst, wenn der Rahmen des Moduls Signal EIN meldet |
| Die Karte des Moduls | 11000ms nach dem SRV_ARM aufgegeben (das Modul schließt sie nach 10000ms). Die Frist wird geprüft, bevor ein Rahmen mit Signal EIN gilt. ASK END, ARM FAILED, ein STOP oder PANEL LOST am Modul, ein Rahmen älter als 500ms, ein Kanalpaket 300ms alt, das Ende der Verbindung, ein STOP, eine tote Berührung oder das Ausschalten beenden das Warten; jedes Ende sendet SRV_SAFE |
| Modulsignal EIN, dann ein lokaler Lauf | das lokale Einschalten wie immer; das Modulsignal bleibt EIN |
| SERVO oder MOTOR am Prüfstand EIN, dann ein Lauf, der das Modul braucht | abgelehnt, nichts geschrieben: `SCHALTE ERST AUS: DAS MODULSIGNAL GEHT VOR DEM PRÜFSTAND AN` |
| Ein Lauf mit anderen Rollen des Moduls | das Modulsignal aus, dann erneut seine Karte mit der Vereinigung der Rollen |
| SERVO AUS, MOTOR AUS, Ende eines Laufs, Verlassen mit Ausschalten | SRV_SAFE und das lokale Ausschalten im selben Durchlauf des Control-Tasks, dazu AUS für Schiene und Ports, die das Einschalten mit eingeschaltet hat. Ein lokales Einschalten, das nach dem des Moduls abgelehnt wird, sendet dasselbe SRV_SAFE und AUS. Ein Ausschalten des Moduls (MODULSIGNAL AUS, die Seite SERVO MODUL) schaltet auch SERVO und MOTOR am Prüfstand aus |
| STOP, jeder Fehler auf einer der Seiten | der STOP des Panels wird gesetzt: zuerst SRV_STOP, das STOP-Flag in jedem KEEPALIVE, alle lokalen Ausgänge aus |
| Schiene und Ports des Laufs | erst eingeschaltet, wenn beide IOmcus Signal EIN melden, durch das 2s Halten des Einschaltens selbst: nur die Ports des Laufs, nie ein Sollwert über 6000mV. Die Schiene muss unter 3000ms nach der vom Modul bestätigten POWER-EIN-Schreibung RUN mit eingeschalteten Ports melden; 3000ms oder mehr, oder ein EIN ohne Bestätigung binnen 1000ms, ist ein Fehler |

Ein nur mit MODULSIGNAL EIN eingeschaltetes Modul behält sein Signal, solange am
Prüfstand SERVO und MOTOR AUS sind und eine Seite verlassen wird: Das Verlassen
von SETUP > WIRELESS sendet nichts. Die Seite SERVO MODUL sendet beim
Verlassen SRV_SAFE, wenn das Modulsignal EIN ist oder seine Karte offen ist, und
dieses Ausschalten wirkt an beiden. Ein lokales Ausschalten nimmt
das Modul nur mit, solange am Prüfstand SERVO oder MOTOR EIN ist
oder das Einschalten wartet, solange die Folge eines Einschaltens läuft oder solange das Modul für
einen Lauf gehalten wird, der auch den lokalen Prüfstand eingeschaltet hat.

Solange das Modul beteiligt ist (vom Paar eingeschaltet gehalten, oder sein
letzter Rahmen zeigte einen aktiven Ausgang), ist jedes davon ein Fehler,
einmal bis das Modul wieder ruht: ein STOP am Modul, PANEL LOST oder ein
KEEPALIVE älter als 300ms am Modul, sein IOmcu stumm, ARM FAILED, das
Modul schaltet sein Signal ohne SRV_SAFE des Panels aus, ein neues TRIPPED-Bit, ein
neues FAULTS-Bit bei Signal EIN, STATE der Platine 4 wird FAULT, Schiene oder
Port des Laufs aus, ein am Modul gealtertes Gas (Flag 0x0100 im
Servo-Rahmen gesetzt, im Rahmen davor nicht: 150ms kein THROTTLE, als 0
geschrieben). Ein STOP am Modul bei SERVO oder MOTOR EIN am Prüfstand ist ebenfalls
ein Fehler. Ein vom Panel ausgelöster STOP ist keiner: Das Panel stand
gestoppt, das letzte KEEPALIVE trug das STOP-Flag, oder ein Stopp des
Panels kam in den letzten 1000ms. Ein Blockierstopp am Modul (Ereignis
0x80) ist ein Fehler, solange das Modul beteiligt oder am Prüfstand
SERVO oder MOTOR EIN ist, unabhängig von Stopps des Panels; sein Alarm nennt
die Blockade, nicht einen STOP. Ein Rahmen mit Signal EIN oder dem Wechsel dorthin, während das Paar
kein Einschalten des Moduls hält, ist SRV_SAFE und ein Fehler; Rahmen binnen
1000ms nach dem eigenen Ausschalten oder Stopp des Panels sind das Modul beim
Nachziehen und kein Fehler. Der Zustandschip des Bands liest das Modul aus
dessen eigenem Rahmen: `MOTOR EIN + MODUL`, `MODULSIGNAL EIN`,
`AM MODUL HALTEN` (gelb), `MODUL SCHIENE EIN` (rot mit einem Blitz, SERVO
und MOTOR AUS mit eingeschalteter Leistung am Modul), `MODUL PORT EIN` (gelb, der
Schalter eines Ports ein bei ausgeschalteter Schiene) und `MODUL VERLOREN`
beim gesetzten STOP eines Fehlers des Moduls ([Das Statusband](Screens-de.md#das-statusband)).

Ein messender Lauf darf ein Fenster der Kanalpakete verlieren: Eine Lücke
von 2 Perioden plus 50ms (150ms bei Paketen alle 50ms, 250ms bei 100ms)
wird einmal in 10000ms hingenommen und gezählt; eine zweite binnen
10000ms ist ein Fehler. Ein Paket 300ms alt bei Modulsignal EIN ist sofort ein
Fehler (die Regel des Modul-Controllers oben). Der TEST-Lauf von SERVO
MODUL sowie LIMIT RUN und RUDER AUTO von SERVO an einem Modulport messen
auf Kanälen des Moduls und halten diese Regel selbst
([Servo, SERVO MODUL](Servo-de.md#servo-modul-die-kanäle-des-servo-moduls),
[Servo, TEST, LIMIT RUN und RUDER AUTO an einem Modulport](Servo-de.md#test-limit-run-und-ruder-auto-an-einem-modulport));
kein Bildschirm übergibt sie dem Paar.

STATE der Platine 4 und der Sollwert des Moduls kommen aus dem
Schienenpaket (RCNODE_T_SRV_PW), gelesen solange es jünger als 500ms ist.
Das Modul sendet es alle 100ms, einmal pro Verbindung angefordert, sobald
SERVO MODUL zum ersten Mal oben ist, ein Bildschirm den Seitentunnel
braucht oder das Ziel von SERVO ein Modulport ist.

### Beide IOmcus nebeneinander

[Das Servo Modul in den Bildschirmen des Prüfstands](RemoteServo-de.md)
nennt die Bildschirme, die das Modul treiben.

| Thema | Der IOmcu des Prüfstands (LOCAL) | Der IOmcu des Moduls (NODE) |
| --- | --- | --- |
| Erreicht über | das Panel über CAN; ein Austausch wird nach 50ms wiederholt und nach 1000ms aufgegeben (`LINK_HOST_TIMEOUT_MS`) | den ES3C28P über einen UART mit 1.000.000 Baud, mit derselben Wiederholung und Aufgabe; der ES3C28P hört das Panel über Bluetooth LE, alle 50ms ein KEEPALIVE |
| Heartbeat-Draht | der des Panels, alle 20ms eine Flanke; keine, solange der STOP des Panels gesetzt ist | IO21 des ES3C28P, alle 20ms eine Flanke, solange KEEPALIVEs ohne STOP-Flag auf einer Verbindung ankommen, auf der die Karte des Moduls gehalten wurde |
| Geht von selbst sicher | Link 200ms still; 150ms keine Heartbeat-Flanke | dieselben Regeln an seinem UART und an IO21 |
| Das Panel steht (hängt, startet neu, sein Control-Task 100ms still) | sein Heartbeat endet: der IOmcu geht binnen 150ms sicher | kein KEEPALIVE: 300ms nach dem letzten, oder sofort bei einer Trennung, rastet der ES3C28P mit PANEL WEG ein, IO21 endet und die Aus-Schreibungen gehen (ARM 0, THROTTLE 0, RAIL 0, PORT_WANT 0, OUTPUT 0) |
| Der ES3C28P verliert seinen IOmcu | | 1000ms keine Antwort: IOMCU WEG, Signal aus; 3000ms: ein RUN-Puls startet den IOmcu mit gesetztem Arm-Latch neu |
| Wer einschaltet | das 2s Halten von SERVO EIN oder MOTOR EIN am Panel, dann die Folge aus [Das erste Einschalten nach einem Stopp](#das-erste-einschalten-nach-einem-stopp) | die Einschaltkarte des Moduls: das SRV_ARM des Panels öffnet sie, 2s Halten auf dem Bildschirm des Moduls binnen 10s schaltet ein; das Panel gibt die Karte nach 11000ms auf. Das SRV_ARM eines gebundenen Centrals bei APP MODE ein des Moduls schaltet ohne die Karte ein ([Die Einschaltkarte](Nodes-servo-de.md#die-einschaltkarte)) |
| Rollen | der Lauf des Bildschirms | Modulsignal EIN in SETUP > WIRELESS und `2s HALTEN: MODULSIGNAL EIN` auf SERVO MODUL: jede Rolle (`LINK_ARM_ALL`), Board 3 oder 4; LIVE, SWEEP, RUDER, LIMIT RUN, RUDER AUTO von SERVO und TEST von SERVO MODUL: nur Ruder (`LINK_ARM_SURFACE`), Board 4 |
| Reihenfolge | als zweiter: ein lokales Einschalten kommt zu einem vorher eingeschalteten Modulsignal hinzu; ein Lauf, der das Modul braucht, während am Prüfstand SERVO oder MOTOR EIN ist, wird abgelehnt | als erster |
| Halten pro Lauf | das Halten von SERVO EIN oder MOTOR EIN am Panel | das Halten am Panel und 2s Halten auf einer Karte des Moduls: für einen Lauf einer Serie, LIMIT RUN und RUDER AUTO allein das Halten am Panel, an einem gekoppelten Modul mit APP MODE ein ([Die Freigabe des Panels](Nodes-servo-de.md#die-freigabe-des-panels)); ohne diese Freigabe ein Halten auf der RUN-Karte für den ganzen Lauf (SRV_RUN, [Die Laufreigabe](Nodes-servo-de.md#die-laufreigabe)); für jeden anderen Lauf das Halten der Einschaltkarte für jedes Einschalten des Moduls. Die Freigabe endet mit dem Lauf, einem STOP, jedem Fehler, einem Latch, PANEL LOST, dem Ende der Verbindung, dem IOmcu 1000ms still, einem Einschalten oder ACCEPT außerhalb des Laufs und nach 30000ms Signal AUS |
| ACCEPT | keine | SRV_ACCEPT: ein gekoppeltes Panel ist bei APP MODE ein sofort angenommen, an einem Servo Modul(9x), das die Freigabe des Panels annimmt; sonst nimmt 2s Halten am Modul die Verbindung an und beendet einen STOP- oder PANEL-LOST-Latch, schaltet kein Signal und nichts anderes ein. APP MODE aus beendet ein Annehmen ohne Halten sofort, einen Lauf mit ihm. OUTPUTS, jeder Funktionsbildschirm von SERVO an einem Modulport, die Tabs TEST und BUS von SERVO MODUL, ESC wire und YGE fordern sie an ([Das ACCEPT des Panels](Nodes-servo-de.md#das-accept-des-panels)) |
| STOP | der STOP des Panels, der STOP-Taster am Prüfstand: der Heartbeat endet im selben Durchlauf des Control-Tasks | der STOP des Panels erreicht ihn als SRV_STOP, die erste Schreibung, die geht, und als STOP-Flag in jedem KEEPALIVE bis zum Lösen des STOP; das Modul verwirft jedes Einschalten, das vor dem STOP kam ([Die Verbindung zum Panel](Nodes-servo-de.md#die-verbindung-zum-panel)); auf dem eigenen Bildschirm des Moduls wirken SCHIENE AUS und PORT AUS beim Drücken; die Blockierregel (SRV_STALL) eines Laufs stoppt ihn am Modul: TEST von SERVO MODUL bei seiner Blockierschwelle für 20 Fenster von 50ms, LIMIT RUN und RUDER AUTO bei 1.00A für 8 Fenster (400ms), und das Panel beendet den Lauf 2 Fenster nach der Regel des Moduls |
| Ausschalten | ARM 0 auf der Control-Seite | SRV_SAFE im selben Durchlauf des Control-Tasks wie das lokale Ausschalten, nach den Regeln oben |
| Fehler, die einen Lauf beenden | jede Zeile von [Fehler](#fehler) | das Modul verloren bei aktivem Ausgang (Ende der Verbindung, Rahmen 500ms alt); ein AUS der Schiene, eines Ports oder einer Quelle, das das Modul 1000ms nicht annimmt, wonach bis zur Annahme kein Einschalten angenommen wird ([Ein AUS, das das Modul nicht annimmt](Nodes-servo-de.md#ein-aus-das-das-modul-nicht-annimmt)); sein Kanalstrom 300ms alt bei Signal EIN; 450ms kein vom Modul angenommener Kanalbefehl bei Signal EIN unter Befehlen neben der Mitte, oder 4000ms in ihr, und der unter Befehlen verlorene Bond (LIVE, SWEEP, RUDER, TEST von SERVO MODUL); ein Auftrag einer Sitzung im Seitentunnel ohne Antwort für 1000ms; STOP, PANEL LOST, Verlust des IOmcu, Auslösung oder Fehler am Modul, solange es beteiligt ist; Signal EIN am Modul ohne Einschalten des Panels; bei TEST, LIMIT RUN oder RUDER AUTO an Modulports zudem ein zweites spätes Fenster binnen 10000ms und die eigene Blockierbewertung des Panels, bei LIMIT RUN und RUDER AUTO ein abgeschnittener Stromwert (das Clip-Bit des Fensters) und ein Puls jenseits des CHAN_CFG-Bereichs des Modulkanals. Jeder setzt den STOP des Panels: am Prüfstand und am Modul alle Ausgänge aus |
| Render-Loop-Watchdog, 1000ms | bei SERVO oder MOTOR EIN, eingeschaltetem Netzteilausgang, aktiven 5V der Programmierports des Carriers | solange ein Lauf von SERVO an einem Modulport anfragt oder läuft, bei einem TEST-Lauf von seinem Einschalten, bis das Modul Signal AUS meldet, und solange das Modul Signal EIN, `ARM ASK` oder einen Wechsel meldet oder seine Einschaltkarte wartet, egal was es begann, ein nur mit MODULSIGNAL EIN eingeschaltetes Modul bei SERVO und MOTOR AUS eingeschlossen (`srv_pair_node_live()`) |
| M5Stack Dial verloren (1000ms ohne EVENT, oder die Trennung) | ein Fehler bei SERVO oder MOTOR EIN oder wartendem Einschalten | ein Fehler, solange ein Lauf von SERVO an einem Modulport anfragt oder läuft, ein TEST-Lauf nach PREP ist oder das Modul Signal EIN, `ARM ASK` oder einen Wechsel meldet oder seine Einschaltkarte wartet, egal was es begann, ein nur mit MODULSIGNAL EIN eingeschaltetes Modul eingeschlossen |
| Alter eines Befehls | ARM und THROTTLE alle 50ms geschrieben | ein Kanalbefehl (SRV_CMD), 150ms alt, wird weder vom Panel gesendet noch vom Modul geschrieben; der IOmcu des Moduls lässt einen Kanal 500ms nach dem letzten Schreiben los, und das Panel beendet den Lauf als Fehler 450ms nach dem Senden des letzten, den das Modul annahm, 4000ms, solange alle Servos in die Mitte befohlen sind |
| Nach einem STOP | 2s Halten von STOP setzt den Latch zurück ([STOP](Stop-de.md)) | ein Halten auf der Einschalt- oder ANNEHMEN-Karte des Moduls beendet seinen Latch, oder das SRV_ARM oder SRV_ACCEPT eines gebundenen Centrals bei APP MODE ein; ein STOP an einem Servo Modul(9x), das niemanden fragt, setzt auch den STOP des Panels, und das ACCEPT geht erst, wenn eine Person diesen mit 2s Halten zurückgesetzt hat; keine Reihe, kein Einrichten und kein Schritt einer Serie geht danach weiter, und jeder Lauf braucht ein neues Halten; ein KEEPALIVE nie; das Lesen im Seitentunnel bleibt offen, bis die Verbindung endet |

Aktuelle Einschränkungen: Kein Bildschirm fordert ein Einschalten beider IOmcus
an, und keiner fordert, dass das Einschalten Schiene oder Ports des Moduls
einschaltet. Die Reihenfolge Modul-dann-lokal in einem Einschalten, die Leistung
des Laufs durch das Einschalten und die RUN-Frist sind nur auf dem Host getestet
(`test_bench_pair`, `test_bench_pair_halts`, `test_bench_pair_acts`,
`test_srv_pair`). Nicht an Hardware gemessen.

## Das Konsolen-Image des Servo Modul(9x)

Ein Release trägt das Konsolen-Image des Servo Modul(9x) als eigenes Asset,
`rcbench-iomcu-rsn9-console-vX.Y.Z.zip`
([Die Prüfstandskonsole](BenchConsole-de.md#die-inbetriebnahme-des-servo-modul9x)).
Es fügt dem Prüfstand zwei Wege zum Schreiben hinzu:

- Jeder Host am USB-Port des Carriers (J301) schreibt jede Link-Page,
  CONTROL und ARM eingeschlossen, und schaltet die Servoschiene mit
  `rsn9 rail <V>` und `rsn9 port <k> on`;
- das Display, der Master am Link des Carriers, sendet dieselben Zeilen
  über die CONSOLE-Page (0xE0), wie bei jedem Konsolen-Image. Die
  Firmware des Servo Moduls sendet keine.

Der Carrier fragt nicht nach: Ein Terminal auf einem PC sendet eine Zeile
so, wie sie getippt ist.

Jede Regel der Page gilt für beide, wie für die eigenen Page-Schreibzugriffe
des Displays:

- der lebende Heartbeat des Displays: ohne ihn werden RAIL 1 und jedes
  Port-ON abgelehnt, und ein verlorener Heartbeat schaltet die Schiene ab;
- ein Chip des Steppings A4;
- SW_FITTED oder die Schalter, die die Port-Prüfung fand;
- die BEC-Prüfung: Ein Port mit 500mV oder mehr auf seiner geschalteten
  Seite wird nicht eingeschaltet;
- die Stoppwege: STOP, der Link-Failsafe und das Arm-Latch;
- der Schleifen-Watchdog (Regel F10): Die Freigabe der Schiene in
  `firmware/iomcu/src/iomcu_rsn9_hw.c` liest WATCHDOG_CTRL_ENABLE und nimmt
  RAIL_EN nur bei gesetztem Bit auf high.

Das Release-Image des Servo Modul(9x), `rcbench-iomcu-rsn9-vX.Y.Z.zip`, liest nichts von
USB: Es schreibt nur seinen Bericht und seine Statuszeile
([Link: Die USB-Statuszeile](Link-de.md#die-usb-statuszeile)). CI schlägt
fehl, wenn das Release-Image ein Konsolenwort enthält oder dem
Konsolen-Image seine Befehle fehlen. Ein `_Static_assert` in
`firmware/iomcu/src/main.c` lässt einen Build mit `IOMCU_BOARD=rsn9`, das Konsolen-Image
eingeschlossen, scheitern, der `loop_watch_init()` das „Watchdog aus“ der
Prüfstandskonsole übergäbe (`LOOP_WATCH_CONSOLE_OFF()`,
`test/host/test_loop_watch.c`).

Aktuelle Einschränkungen:

- Ein Programm am USB-Port, eine Remote-Debug-Sitzung eingeschlossen,
  sendet eine Schaltzeile ohne Bestätigung durch den Carrier. Lade das
  Konsolen-Image nur auf einen Carrier, dessen Servos frei von allem sind,
  was sie treffen könnten.

## Der Web-Flasher und der Flash des IOmcu

Der RP2354B des Servo Modul(9x) hat 2MB Flash, die übrigen IOmcu-Boards 4MB.
Auf einem 2MB-Teil beginnt eine Adresse über 2MB wieder am Anfang des
Flashs. Die Installation eines 4MB-Boards (sie löscht Slot B, 2044KiB bis
4080KiB) würde dort die Partitionstabelle und Slot A löschen und dann das
Image eines anderen Boards mit dessen Pinbelegung schreiben. Der Web-Flasher
hält jedes Schreiben und Löschen im Flash des gewählten Boards, lehnt eine
lokale Datei ab, deren Partitionstabelle darüber hinausreicht, und liest vor
dem ersten Löschen den Flash am Kabel: FLASH_DEVINFO aus dem OTP
(einmal programmierbarer Speicher), sonst ob
sich die ersten 512 Byte bei 2MB wiederholen
([flasher/README.md](../flasher/README.md)). Passt es nicht, endet das
Schreiben, ohne dass etwas gelöscht ist.

Aktuelle Einschränkungen:

- Auf einem Teil ohne FLASH_DEVINFO im OTP und mit leerem oder
  gleichförmigem Anfang kann der Flasher 2MB nicht von 4MB unterscheiden
  und schreibt das Image des gewählten Boards. Ob ein RP2354B mit
  FLASH_DEVINFO im OTP ausgeliefert wird, ist nicht bekannt.
- USB FLASH der Android-App macht diese Prüfung nicht.

## Verhaltensweisen, die Absicht sind

- STOP bleibt gesetzt: alles bleibt aus, bis STOP 2s
  gehalten ist und der IOmcu alles aus meldet ([STOP: anhalten und lösen](Stop-de.md)).
- STOP schließt die Rückfrage NETZTEIL IST EINGESCHALTET auf SUPPLY und SERVO. Jeder
  Bildschirm zählt die Stopps, die ihm gemeldet werden, und eine Rückfrage
  gilt nur unter dem Zählerstand, mit dem sie gestellt wurde. Ein ÜBERNEHMEN
  im selben Frame wie STOP ändert also keinen Sollwert, auch wenn das
  Netzteil den Ausgang erst eine Messung später als aus meldet.
- Die Verdrahtung des PD mini (Abschnitt PD MINI der SUPPLY-Optionen) ändert sich, sobald das
  Modul einmal geantwortet hat, nur auf eine nach der Änderung gesendete
  Zustandslesung, die den Ausgang aus zeigt. Ein Modul, das sich in den
  500ms zwischen zwei Lesungen selbst eingeschaltet hat, behält seine Pins
  und damit seinen Weg zum OFF; der IOmcu schaltet es ab.
- Einen eingeschalteten Ausgang des PD mini, dessen Eingangsspannung bei 2 Lesungen
  hintereinander unter dem Sollwert plus 0,5V liegt, schaltet der
  IOmcu ab und meldet es dem Panel danach. Der Abstand von 0,5V ist
  nicht gemessen: die Regel kann einen Lauf abbrechen, der durchgehalten
  hätte. Sollwerte sind auf 0,7V unter der Eingangsspannung begrenzt, 0,2V
  über dieser Linie: sinkt die Eingangsspannung unter Last um weniger als
  0,2V, schaltet nichts ab. Ein ON, verlangt während die Eingangsspannung
  unter 1,5V liegt, wird nicht geschrieben.
- Das Einschalten ist ein zwei Sekunden langes Halten auf SERVO EIN oder MOTOR EIN, und das
  Kommando geht ab, wenn das Halten durchgelaufen ist, nicht wenn der Finger
  abhebt. Das Ausschalten ist ein Druck.
- Das Panel schreibt seinen eigenen Flash nur bei SERVO und MOTOR AUS,
  ohne wartendes Einschalten, mit ausgeschaltetem
  Netzteil-Ausgang und ohne eingereihtes ON. Ein Ausgang, den ein
  Programmier-Port nach dem OFF noch anhält, zählt als an; das Speichern der
  Einstellungen wartet und folgt, wenn der Port loslässt. Flash-Auto-Suspend ist aus,
  also hält jedes Löschen und Schreiben beide Kerne des Panels an, die
  Control-Task mit Heartbeat, STOP, NETZTEIL AUS und den Abschaltungen des
  Netzteils eingeschlossen. Die Regel ist `flash_gate_open()` in
  `shared/safety/flash_gate.c`, unter `test_flash_gate`. Ein Einschalten, das ein
  Bildschirm eingereiht und die Control-Task noch nicht übernommen hat,
  zählt als wartend (`flash_gate_arm()`). Sie hält das
  Speichern der Einstellungen und das Ablegen der Zeichnung der Platine zurück.
  Das Einschalten von SERVO, MOTOR und Netzteil wird für einen Schreibvorgang nie
  verweigert: der Schreibvorgang wartet. Die Ausnahme sind die
  Bluetooth-Schlüssel für den Bond mit dem Servo Modul, denn der Host legt sie
  ab, wenn das Modul antwortet. `Modul koppeln`, `Bond löschen` und
  BINDUNG LÖSEN werden abgelehnt, solange SERVO, MOTOR oder das Modulsignal
  EIN ist, ein Einschalten wartet oder ein Netzteil an ist, auch ein Ausgang, den ein
  Programmier-Port hält und dessen OFF aussteht, oder ein Programmer einen Port
  hält. Solange ein Koppeln läuft, höchstens 90s, werden SERVO EIN, MOTOR EIN,
  NETZTEIL EIN, PROG 5V EIN und der Start einer Programmiersitzung mit einem Hinweis
  abgelehnt; STOP, SERVO AUS, MOTOR AUS und NETZTEIL AUS wirken wie immer.
  `Nicht die gleiche Zahl` beendet das Koppeln beim Drücken. Der Host erreicht
  den Speicher nur durch dieses Tor (`flash_gate_keys()`,
  `srvb_holds_keys()`, unter `test_flash_gate` und `test_srv_bond`). Das Ablegen (2 Löschvorgänge zu 4kB
  und 2 Schreibvorgänge für die 1.560 Bytes große Zeichnung des RP2350-CAN)
  läuft einen Sektor pro 5-ms-Durchlauf der Control-Task und hält zwischen
  zwei Sektoren an, wenn SERVO oder MOTOR EIN ist oder das Netzteil
  einschaltet. Es macht beim ersten sicheren Durchlauf mit demselben Sektor
  weiter. Sein Header wird zuerst gelöscht und zuletzt geschrieben; ein
  angehaltenes oder durch Stromausfall abgebrochenes Ablegen hinterlässt also
  keine auffindbare Zeichnung für die Platine, und der nächste Link-Aufbau
  holt sie neu. Die Dauer eines Löschvorgangs auf dem Flash des Panels
  ist nicht gemessen.
- Ein Stick-Lauf auf MOTOR & ESC > PROGRAMMIEREN schaltet MOTOR über dieselbe Policy ein, nachdem
  seine Warnung (PROPELLER AB? MOTOR GESICHERT?) 2s gehalten ist. Danach
  setzt er das Gas auf die Einstiegsstellung des Profils, bevor er das
  Netzteil einschaltet; bei den meisten ESCs ist das der Knüppel auf MAX: so
  wird ihr Menü betreten. Der ESC gibt dann sein Programmiermenü aus und
  treibt nicht, aber in seltenen Fällen kann ein Motor anlaufen und drehen;
  deshalb verlangt die Warnung einen Lastwiderstand anstelle des Motors oder
  einen fest montierten Motor ohne Propeller. Das
  Einschalten des Haltens wartet einen Frame im Bildschirm; ein STOP oder ein verlorenes
  Touch-Ereignis in diesem Frame nimmt es zurück und beendet den Lauf, damit
  es den Stopp nicht lösen kann. STOP, ein Ausschalten, ein verlorener
  Link, ABBRECHEN und das Verlassen des Bildschirms beenden den Lauf mit dem Gas
  auf Minimum, dem Netzteil aus und MOTOR aus, in einem
  Schritt. Ein Lauf, der wie geplant endet, schaltet zuerst das Netzteil aus
  und bewegt den Knüppel, wenn das Netzteil selbst den Ausgang aus meldet.
  [Stick-Programmierung](StickProgramming-de.md).
- Einem Halten werden höchstens 250ms pro Frame gutgeschrieben, es erstreckt
  sich also über mindestens acht Frames mit stehendem Druck. Die Dauer eines
  Frames wird an seinem Anfang gemessen und an seinem Ende angewendet; ohne
  die Obergrenze schreibt ein einzelner verspäteter Frame einem Halten Zeit
  gut, das entstand, während derselbe Frame seine Touch-Events zustellte. Das
  Halten zum Einschalten und die Quittierung des Bus-Fault nehmen beide
  diese Obergrenze. Beide sind das eine Halten aller Bildschirme
  (`ui_hold_t`): Ein Wechsel des Bildschirms und ein AUS am Servo Modul
  beenden es, und eine neue Meldung auf dem Bus-Fault-Bildschirm verlangt
  einen neuen Druck.
- Ein Frame, der Touch-Events verloren hat, bricht die laufende Geste ab.
  Eine volle Touch-Queue verwirft ihren ältesten Eintrag, um den neuesten
  aufzunehmen. Keine Auswahl des zu verwerfenden Ereignisses ist für sich
  sicher: Fehlt das Loslassen, bleibt auf einer Seite ein Druck aktiv.
  Fehlt das Drücken, lässt sich das spätere Loslassen keinem Druck
  zuordnen. Auch die Bewegung, mit der ein Finger eine Taste verlässt,
  ist nötig, um ein Halten abzubrechen. Der Render-Task
  leert die Queue auf dem anderen Kern. Das Prüfen eines Eintrags legt
  daher nicht fest, welcher Eintrag entfernt wird. Stattdessen nummeriert der eine
  Erzeuger jeder Queue jedes Event, das er anbietet, ob die Queue es behält
  oder nicht, und der Verbraucher findet einen Verlust als Lücke in den
  Nummern: am ersten Event danach, bevor es behandelt wird, oder am Ende
  eines Leerens gegen die Nummer, die der Erzeuger vor dem Leeren
  veröffentlicht hat. Kein Zähler, der auf einem Kern steigt, muss rechtzeitig
  auf dem anderen gelesen werden. Der Render-Task sagt dann jeder Seite, dass
  ihr erfasster Berührungszustand veraltet ist, nicht nur der obersten, weil ein Event,
  das den Verlust überlebt hat, von der Seite mit dem Druck weg navigiert haben
  kann; jede Seite verwirft jede laufende Geste. Das kommandiert nichts,
  genau wie ein frühes Loslassen, mit der einen Ausnahme weiter unten. Beide
  Queues sind nummeriert: die Event-Queue des Treibers verwirft ihren
  ältesten Eintrag aus demselben Grund, und eine Lücke, die die Control-Task
  dort findet, reist als eigener Eintrag zum Render-Task, vor den Events, die
  ihr folgten. Der Render-Task leert die Queue unmittelbar vor dem Tick des
  Frames noch einmal, damit ein Event, das während des Durchlaufs verloren
  geht, in diesem Frame beantwortet wird und nicht erst im nächsten. Das
  Frame-Log führt die in jeder Queue fehlenden Events als
  `TOUCHLOST <Panel>/<Treiber>`.
- Jedes Bedienelement mit einem gespeicherten Zustand zwischen Drücken
  und Loslassen bricht seine laufende Geste ab. MOTOR & ESC, SERVO und CAN-BUS-FEHLER haben eine Geste, die auf einem
  Timer fertig wird, ohne diesen Abbruch würde ein verlorenes Release dort von selbst
  einschalten oder quittieren; die Kacheln der Übersicht, die Zellen auf OUTPUTS
  und in der Auswahl, die Tasten des Einstellungs-Bildschirms, die
  Tasten, Zeilen und die LÖSCHEN-Rückfrage des Log-Viewers und die Tab-Zeilen
  von MOTOR & ESC, RECEIVER und BALANCE wirken stattdessen auf das Release,
  und ein gehaltener Druck besitzt eine Track-ID, die der Controller
  wiederverwendet; ein späterer Kontakt, der woanders begann, wird dann für
  das fehlende Release gehalten. Die LÖSCHEN-Rückfrage bleibt bei einem Abbruch
  offen und nimmt den nächsten frischen Druck an. HOME und STOP sind die eigene
  Geste des Routers, und er bricht sie selbst ab.
- Der Router ordnet jeden Kontakt vom Drücken bis zum Loslassen genau
  einem Empfänger zu. Eine Seite bekommt ein Move oder ein Release nur für einen
  Kontakt, dessen Druck sie bekommen hat. Ein Kontakt, der auf dem Statusband
  (den oberen 60px) oder auf dem Alarmband aufsetzt, gehört dem Router, bis
  er abhebt, wohin er auch wandert. Die Ausnahme ist ein Druck auf ein
  Bedienelement, das anhält, was der Prüfstand treibt (SERVO AUS, MOTOR AUS, NETZTEIL AUS,
  PROG 5V AUS, solange die 5V der Ports EIN lesen, ABBRECHEN eines
  Stick-Laufs, TEST BEENDEN, LAUF BEENDEN), das die Seite
  dem Router nennt (`safe_at` in ui_screen.h): Unter dem Alarmband, bei
  offenem Hilfe-Kasten eines Chips oder bei offener Bildschirmhilfe gehört
  er der Seite, und Band, Kasten oder Hilfe schließen sich. SERVO EIN und
  MOTOR EIN werden nie genannt, also startet ein Druck darauf unter keinem davon ein Halten.
  Die Bildschirmhilfe schaltet nie etwas ein oder aus und sendet keinen Befehl.
  Ein Druck auf STOP bei offener Hilfe schließt sie und stoppt beim Druck,
  auf jeder Seite und mit einem Hinweis im Alarmband. Das Öffnen der Hilfe
  lässt die Kontakte der Seite los wie ein Druck auf das Band, ein Halten auf
  SERVO EIN oder MOTOR EIN wird also abgebrochen und ein Gas-Drag endet. Solange die Hilfe offen
  ist, bewegt ein Dreh am Knopf nichts (`ui_router_take_knob()`). Bei SERVO
  oder MOTOR EIN bietet die Hilfe nur Seiten an, deren Dock kein Bedienelement aus
  `safe_at` und kein Rechteck verdeckt, das die Seite sichtbar halten muss,
  etwa die ZIEL-Zeile; `test_help_pages` prüft das Dock jeder solchen Seite
  in einem Raster von 8px. SUPPLY und SERVO lassen außerdem, bei SERVO AUS
  wie bei SERVO EIN, jede Seite weg, deren Dock NETZTEIL AUS verdecken würde,
  solange der Netzteilausgang an ist, oder PROG 5V AUS, solange die 5V der
  Ports EIN lesen, und SERVO jede Seite, deren Dock die
  linke Karte verdeckt, solange ein Test, ein Endlagenlauf oder AUTO läuft.
  SERVO bietet bei SERVO EIN keine Seite an: jedes Dock verdeckt einen Teil von
  SERVO AUS in der Fußleiste;
  `test_help_guides` prüft jede angebotene Seite. Ein Kontakt, der beim Bildschirmwechsel
  oder beim Verlust von Touch-Events auf dem Glas lag, gehört niemandem, bis
  er abhebt und neu aufsetzt. Ein Kontakt der Seite, der das Statusband
  erreicht, wird für die Seite an der letzten Stelle losgelassen, die sie
  bekommen hat, und gehört von da an dem Router: Ein Drag auf einem
  Schieberegler oder dem Zifferblatt endet mit dem Wert von dieser Stelle,
  ein Halten ist abgebrochen, und der Weg auf dem Band wird nicht angewendet.
  Ohne dieses Release bleibt der Drag an seiner Track-ID hängen, und ein
  späterer Kontakt mit derselben ID, der vom Band in den Bildschirm wandert,
  bewegt den Wert um seinen eigenen Weg vom Ursprung des ersten Drags aus.
  Das Release trägt eine Marke (`TOUCH_FLAG_NO_TAP`), ebenso das Release, das
  der Tracker für einen Kontakt erzeugt, der mehr als 120px von der Stelle
  des vorigen Reports entfernt liegt. Ein markiertes Release beendet einen
  Druck oder einen Drag und löst kein Bedienelement aus: Der Finger hat dort
  nicht abgehoben. Ein Bedienelement nimmt es trotzdem an, weil es etwas
  anhält: NETZTEIL AUS. STOP, MOTOR AUS auf MOTOR & ESC, SERVO AUS auf SERVO und TEST
  BEENDEN in der Fußleiste von TEST haben schon beim Aufsetzen gewirkt, und
  ihr Release tut nichts.
  STOP und das Home-Feld reagieren auf einen Druck, der auf ihnen aufsetzt:
  Ein Kontakt, der vom Bildschirm auf STOP rutscht, drückt nichts. Ein Druck,
  den der Router der Seite vorenthält (auf dem Band, auf STOP, dem Home-Feld,
  einem Chip oder dem Alarmband), lässt die Kontakte der Seite ebenso los,
  an ihrer letzten Stelle im Bildschirm und markiert: Ein laufender Drag auf
  dem Zifferblatt oder einem Schieberegler endet bei diesem Druck, und nichts,
  was er getrieben hat, wird danach kommandiert. Die
  Tabelle fasst 5 Kontakte, so viele meldet der GT911; ein sechster erreicht
  keine Seite.
- Ein Bedienelement, das eine Einstellung ändert, wirkt auf ein Tippen und
  nicht auf das Aufsetzen. Auf SETUP stellt eine Taste `-` oder `+`, wenn der
  Finger, der sie gedrückt hat, innerhalb von ihr abhebt, in x und in y
  höchstens 8px vom Aufsetzpunkt entfernt; die Liste scrollt von überall,
  die Tasten eingeschlossen, und ein Scrollen ändert keinen Wert. Eine
  gehaltene Taste stellt ab 0,45s nach dem Aufsetzen. Die Bedienelemente von
  ESC STICK folgen derselben Regel, VORGABEN und die Tasten des Stick-Timings
  eingeschlossen. ABBRECHEN eines Stick-Laufs wirkt beim Aufsetzen, ebenso
  jedes Anhalten auf den Prüfstandsbildschirmen, STOP, SERVO AUS
  und MOTOR AUS eingeschlossen: Anhalten wartet nie auf ein Abheben, das ausbleiben kann.
  Ein Druck auf SERVO AUS oder MOTOR AUS startet kein Halten, also schaltet ein Finger, der auf
  der Taste bleibt, nichts ein, wenn sie wieder EIN zeigt; das Einschalten bleibt
  ein Halten von 2s.
- Die Seiten verlassen sich dafür nicht auf den Router. Ein Druck mit der
  Track-ID eines Drags auf einem Schieberegler oder dem SERVO-Zifferblatt,
  der noch hängt, beendet diesen Drag, wo auch immer der Druck landet, und
  das Verlassen von SERVO beendet einen Drag auf dem Zifferblatt. Ein Druck
  mit einer anderen Track-ID ist ein zweiter Finger und lässt den Drag
  weiterlaufen: Ein Finger zieht das SERVO-Zifferblatt, ein anderer zieht
  TEMPO. SUPPLY erfasst jeweils einen aktiven Druck; ein Druck
  mit der Track-ID des gehaltenen sagt, dass dieser Kontakt weg ist, und der
  gehaltene Druck wird verworfen, wie ein Touch-Verlust ihn verwirft. Nicht
  am Panel gemessen: ob der GT911 einem einzelnen Finger bei
  aufeinanderfolgenden Berührungen dieselbe Track-ID gibt.
- Ein Stopp wirkt beim Aufsetzen und zählt, was auch immer andere Finger
  halten. Der erste Kontakt, und ein zweiter, dritter oder weiterer,
  während andere Kontakte eigene Drücke halten, wirkt beim Aufsetzen:
  SERVO AUS, MOTOR AUS, TEST BEENDEN, SERVO EIN + START während eines Laufs oder seiner Schritte,
  ABBRECHEN eines Stick-Laufs und der ESC-, KST- und Hitec-Sitzung, die
  Versorgungszeile von KST und Hitec, solange sie EIN zeigt, auf SUPPLY
  NETZTEIL AUS und PROG 5V AUS, auf OUTPUTS PORT-PWM AUS und im Overlay des
  Hitec-Programmers EIN von SERVO BEWEGEN und die Taste von ANSCHLAG
  SUCHEN, deren Seite sucht. Ein Einschalten, das ein Halten angefragt
  hat und das nicht beantwortet ist, zählt als eingeschaltet: Die Taste
  zeigt NETZTEIL AUS, PROG 5V AUS, SERVO AUS oder MOTOR AUS, und ein Druck
  nimmt das Einschalten zurück. Ein Finger, der vom Bedienelement rutscht, und
  ein Touch-Signal, das unter dem Druck abreißt, haben bereits gestoppt.
  Ein Abheben schaltet nie ein, was ein Stopp
  ausgeschaltet hat: Ein Finger auf dieser Hitec-Zeile verliert sein
  Tippen, und ein Halten auf NETZTEIL EIN oder PROG 5V EIN endet, sobald das
  AUS zurückgemeldet ist.
- ABBRECHEN der Sitzungen von ESC-Signalleitung und YGE beendet jeden
  anderen Druck mit: Ein Finger auf VERSORGUNG EIN sendet beim Abheben
  nichts. Bis ABBRECHEN an die Control-Task gegangen ist, wird kein anderer
  Befehl angenommen. Die Seite mit ABBRECHEN deckt ein offenes Tastenfeld, eine Liste
  oder eine Rückfrage ab, und ABBRECHEN schließt sie. Eine Bedingung sagt für
  beide Sitzungen, wo ein Druck ABBRECHEN ist (`esc_abort_at()`). Auf HITEC deckt das Tastenfeld einer Position
  SERVO BEWEGEN und ANSCHLAG SUCHEN ab, während das Horn folgt: Dort wirkt
  STOP im Band, oder die Zeile, sobald das Tastenfeld zu ist.
- Die Control-Task prüft das Rechteck von STOP bei jedem Aufsetzen selbst,
  unabhängig von den Seiten und vom Frame, und stoppt den Prüfstand beim
  Aufsetzen: Der Heartbeat fällt im selben Durchlauf weg, und der IOmcu
  geht innerhalb von 150ms in den sicheren Zustand. Ein Druck, der auf STOP
  aufsetzt und vor dem Abheben davon weggeführt wird, stoppt trotzdem. Bricht
  der Strom der Touch-Ereignisse ab, während STOP gehalten wird, kommandiert das nichts
  weiter: Der Druck hat den Prüfstand schon gestoppt.
- Ein Druck auf SERVO AUS oder MOTOR AUS schaltet beim Aufsetzen aus, also verliert ein
  Release, das eine volle Queue verschluckt, nichts. Ein Abbruch bei SERVO
  oder MOTOR EIN, während ein Druck auf die Taste zum Einschalten noch liegt, dessen Halten nicht ausgelöst hat,
  schaltet ebenfalls aus: Die Taste unter diesem Finger zeigt SERVO AUS oder MOTOR AUS.
  Das Einschalten hat sein Kommando schon abgesetzt, wenn der Finger abhebt,
  ein vorzeitig abgebrochenes Halten sendet daher keinen Befehl. Ein Abbruch verwirft außerdem ein Einschalten, das die
  Seite bereits abgesetzt hat und die Anwendung noch nicht abgeholt hat --
  ein Kommando wird im Frame nach dem absetzenden weitergereicht, und der
  Frame, der einen Verlust bemerkt, bricht vor diesem Weiterreichen ab. Ein
  Einschalten, das schon bei der Control-Task liegt, trägt, wie oft der
  Render-Task Gesten verworfen hatte, und die Nummer des letzten Events, das
  er genommen hatte. Die Control-Task leert zuerst die Queue des Treibers und
  verwirft dann ein Einschalten, wenn der Render-Task seither Gesten
  verworfen hat oder einen Verlust-Eintrag noch nicht genommen hatte. Ein
  Einschalten für einen Port des Servo Moduls trägt dieselben zwei Zahlen
  zum Bluetooth-Task, der es nach derselben Regel ablehnt, bevor das Modul
  gefragt wird (`snl_touch_ok()`). Er beurteilt dieses Einschalten, nachdem die
  Control-Task die Queue des Treibers seit dem Absetzen einmal geleert hat,
  5ms bis 10ms später, und lehnt es nach 100ms ohne Leeren oder mit einem
  Ausschalten dahinter ab (`arm_pump_judge()`). Ist
  das Einschalten ausgeführt, macht jeder Verlust (der Render-Task
  verwirft Gesten, oder im Strom des Treibers fehlt eine Nummer) es
  rückgängig, bis der Render-Task den Zustand EIN bestätigt; das tut
  ein Frame nur, wenn er bei SERVO oder MOTOR EIN begann und den Strom vollständig fand. Die
  Control-Task sieht in jeder Wartezeit einer Link-Transaktion nach, nicht
  nur einmal pro Durchlauf, und stoppt von dort wie bei STOP: der Heartbeat
  fällt sofort ab, und der IOmcu geht innerhalb von 150ms in
  den sicheren Zustand, wie lang der Rückstau hinter dem Einschalten auch
  ist. Ein Frame, der
  vor dem Veröffentlichen begann, bricht Seiten ab, die SERVO und MOTOR noch
  für AUS halten, und die setzen kein Ausschalten ab; also muss die
  Control-Task es tun. Nach der Bestätigung sehen die Seiten einen Verlust
  bei SERVO oder MOTOR EIN. Über einen Verlust hinweg schaltet also
  nichts ein. Ein abgesetztes Ausschalten bleibt.
- Das Gas ändert sich entsprechend der Strecke, um die du den Finger
  bewegst. Die Stelle, an der du aufsetzt, setzt keinen Gaswert. Auch ein
  Druck am Ende der Reglerbahn sendet daher keinen Befehl. Ein Ziehen über
  die ganze Bahn fordert den gesamten Wertebereich an. Erfolgt es innerhalb
  eines Polls von 50ms, entsteht am Pin ein Sprung von 0 auf 100%.
  Schieberegler für ungefährliche Einstellungen, etwa die
  SWEEP-Geschwindigkeit auf SERVO, lassen sich weiterhin durch Antippen
  direkt einstellen.
- Ein Ausgangswert ändert sich nur bei MOTOR EIN auf MOTOR & ESC und
  bei SERVO EIN auf SERVO. Solange das Signal nicht an ist, ändert
  kein Bedienelement der beiden Bildschirme den Wert, den es kommandiert:
  Nichts wird gepostet, der Wert und seine Anzeige bleiben, das
  Bedienelement wird gedimmt gezeichnet, und der Bildschirm zeigt
  `ZUERST EINSCHALTEN`. Eine Drehung des Drehknopfs in dieser Zeit wird nicht
  für später gespeichert. Die Ablehnung reicht vom Ausschalten, bis der Prüfstand
  SERVO oder MOTOR EIN meldet, umfasst also die Zeit zwischen einem durchgelaufenen Halten zum
  Einschalten und der Antwort des Prüfstands. Von einem Ausschalten an, das ein Bildschirm
  anfordert, oder einem STOP bei SERVO oder MOTOR EIN, bis der Prüfstand beide
  AUS meldet, werden die Bedienelemente
  ebenfalls abgelehnt und gedimmt gezeichnet, solange das Ausschalten auf das
  Abholen wartet und danach. Auf SERVO enden ein Sweep, eine Pause, eine
  gehaltene Stellung und ein Lauf des automatischen Tests dort, wo das Ausschalten
  oder das STOP angefordert wird, und ein
  FREIGEBEN in dieser Zeit wird gesendet und bewegt keinen Wert. Ein
  laufender Drag endet beim Einschalten, beim Ausschalten und bei einem STOP, und ein
  Finger, der auf dem Bedienelement liegt, bewegt nichts, bis er abhebt und
  neu drückt. Ein Wert, den der Bildschirm
  gepostet und die Anwendung beim Ausschalten oder bei STOP noch nicht abgeholt
  hat, wird verworfen. Die einzige Ausnahme ist ein Hitec-Servo in seiner
  Programmiersitzung ([Ein Hitec-Servo bewegt sich bei SERVO AUS](#ein-hitec-servo-bewegt-sich-bei-servo-aus)).
- Jedes Einschalten beginnt bei der Ruhelage des Kanals, nicht dort, wo der letzte
  Lauf das Bedienelement gelassen hat.
  - MOTOR & ESC: Der Gas-Schieberegler, seine Schritte `-1` und `+1` und der
    Drehknopf sind die Bedienelemente. MOTOR AUS setzt das Gas auf 0%, und
    es bleibt dort bis zum nächsten Einschalten; der erste Schritt danach
    postet also 1,0%. Das Halten auf MOTOR EIN setzt den Schieberegler auf 0%,
    wenn es anfordert, und ebenso der Wechsel auf MOTOR EIN bei einem Einschalten, das
    dieses Halten nicht angefordert hat, wie bei einem Knüppel-Lauf auf
    PROGRAMMIEREN.
  - SERVO: Das Zifferblatt, der Drehknopf, ZENTRIEREN und SWEEP sind die
    Bedienelemente. Bei SERVO AUS bleiben das Horn und die gezeigte Pulsbreite
    auf der zuletzt gefahrenen Stellung. Beim Einschalten wird der Wert zur
    Ruhelage der Ruderfläche, die die Pins treiben, sobald dabei der
    Freigabeschritt abgeschlossen ist: die Mitte zwischen den Endpunkten des Kanals,
    1500us über 1000 bis 2000us und 760us über 660 bis 860us. Die erste
    Eingabe nach dem Einschalten beginnt dort.
- FREIGEBEN auf SERVO ist keine Stellung und wird bei SERVO AUS
  angenommen, wo es keinen Wert bewegt. Bei SERVO EIN
  stellt es die Pins in die Ruhelage, und der gezeigte Wert wird
  zu dieser Ruhelage, wie beim Einschalten: Ein laufender Drag endet, und die
  erste Eingabe danach beginnt bei der Ruhelage. Die Freigabe, mit der ein
  Lauf des automatischen Tests endet, tut dasselbe.
- Das Verlassen eines Prüfstandsbildschirms schaltet SERVO und MOTOR aus.
- Der Drehknopf (ein Winkelsensor MT6701 unter 0x06; SETUP, PANEL, `Drehknopf`,
  standardmäßig AUS) bewegt das Gas auf MOTOR & ESC und das Horn auf SERVO um
  die Strecke, die er gedreht wird, wie der Slider, und es gelten dieselben
  Regeln. Er schaltet nie ein: Dafür musst du SERVO EIN oder MOTOR EIN halten. Auf beiden
  Bildschirmen bewegt eine Drehung bei SERVO und MOTOR AUS nichts
  und wird nicht für später gespeichert; nach dem Einschalten bewegt der Knopf auf MOTOR & ESC
  von 0% aus weiter und auf SERVO von der Ruhelage aus. Das Verlassen des
  Bildschirms schaltet SERVO und MOTOR aus. Die
  erste Messung nach dem
  Einschalten, eine Messung, die nicht eintrifft (ein NACK oder ein
  Timeout von 5ms), und ein
  Sprung über 90deg zwischen zwei Messungen setzen jeweils die Referenz neu
  und bewegen nichts; ein Knopf, der aufhört zu antworten, trägt also nichts
  bei, und kein letzter Wert bleibt als Kommando stehen. Ein Finger auf
  Track oder Zifferblatt besitzt den Wert gegenüber dem Knopf für den ganzen
  Frame, in dem er das Bedienelement berührt hat, und auf SERVO besitzen ein
  Sweep, ein Testlauf und das Einstellungsfeld das Horn. Ein Frame, der
  Touch-Ereignisse verloren hat, oder in dem der Router überhaupt navigiert
  hat, verwirft die Bewegung des Knopfs. Das Kommando des Knopfs geht mit dem
  nächsten Frame hinaus; findet dieser Frame zuerst verlorene
  Touch-Ereignisse, wird das Kommando zurückgenommen, und der Wert kehrt auf
  den Stand vor dem Knopf zurück. Der Knopf ersetzt nie ein
  anderes wartendes Kommando als ein Gas oder eine Horn-Position: Ein
  vollendetes Einschalten, ein Ausschalten, ein Freigeben und ein Zurücksetzen
  der Spitzen bleiben stehen, und seine Bewegung wird verworfen.
  Der Knopf wird von einer eigenen Task auf dem Kern gelesen, den der Renderer
  benutzt, nie von der Control-Task, mit 5ms Bus-Timeout für jede
  Transaktion eines Polls: eine Adressprobe, solange er keine Referenz hat, dann drei
  Lesezugriffe. Bei einer fehlgeschlagenen Transaktion kommt die Fehlerbehandlung des
  Treibers hinzu: ein Reset des Controllers und ein Freigeben des Busses, das bis
  zu 50ms länger wartet, solange SDA low gehalten wird. Der Knopf hängt an einem
  eigenen I2C-Controller (I2C_NUM_1, IO30 und IO31 des Headers P3), und
  nichts sonst liegt an diesem Bus; ein Sensor, der SDA low hält,
  verzögert also nur die Knopf-Task. Der Touch-Controller hängt am anderen
  Controller (I2C_NUM_0, GPIO7 und GPIO8), und ein Touch-Controller, der
  500ms schweigt, schaltet SERVO und MOTOR aus (`ARMING_TOUCH_DEAD_MS`).
  Das Lesen des Touch liegt nicht auf dem Weg des Heartbeats: die
  Control-Task erzeugt den Heartbeat und benutzt keinen der beiden I2C-Busse.
  Der Touch-Bus trägt den GT911 bei 0x5D und den Touch-Injektor eines Builds
  mit ihm bei 0x14. Das Panel legt weder den Knopf noch ein anderes selbst
  angeschlossenes Gerät auf diese beiden Adressen oder auf die, die die
  I2C-Spezifikation reserviert, 0x00 bis 0x03 und 0x78 bis 0x7F
  (`shared/bench/include/panel_i2c.h`). Dass auf dem Bus des Knopfs nichts
  auf seiner Adresse 0x06 antwortet, beruht darauf, dass der Bus allein dem
  Knopf gehört; was auf der Platine antwortet, ist nicht gemessen.
- Das M5Stack Dial ist ein zweiter Drehknopf über Bluetooth LE auf dem Weg
  und mit den Regeln des Drehknopfs. Kein Ereignis des Dial schaltet etwas
  ein; ein Dial, das bei SERVO oder MOTOR EIN oder während eines Laufs von SERVO an
  einem Port des Servo Moduls verloren geht, ist ein Fehler
  ([Fehler](#fehler)); bei SERVO oder MOTOR EIN läuft keine Suche nach dem Dial. Seine
  Regeln und ihre Grenzen: [Das M5Stack Dial](Dial-de.md#sicherheit).
- Antwortet der Touch-Controller 500ms lang nicht, schaltet der Prüfstand SERVO und
  MOTOR aus und verweigert das Einschalten. Das Panel ist der einzige Ort mit einem
  STOP-Knopf.
- Nach einem Link-Failsafe schaltet der IOmcu nicht wieder ein, wenn
  Verkehr zurückkehrt. Das Failsafe wird durch das Schreiben eines definierten
  Werts (0x5AFE) auf die Control-Page verlassen. Dasselbe gilt nach einem
  Start des IOmcu und nach einem Heartbeat, dem nicht vertraut
  wurde: siehe [Arm-Latch](#arm-latch).
- Ein Link, der bei SERVO oder MOTOR EIN ausfällt, ist am Panel ein Stopp. Er
  bleibt gesetzt, bis das nächste Einschalten oder das Lösen von STOP ihn löst.
- Solange SERVO oder MOTOR EIN ist, weist der IOmcu mit BAD_VALUE ein
  Schreiben auf OUTPUTS ab, das einen Slot ändert, und ein Schreiben auf
  CHAN_CFG, das die Rolle eines Kanals oder irgendetwas an einem
  Throttle-Kanal ändert. Slew und Pulsbereich einer Surface werden auch dann
  angenommen: der SERVO-Bildschirm schreibt sie mit jeder Position. Das Panel
  schreibt eine Zuordnung und den Pulsbereich des Gases nur bei SERVO und MOTOR AUS.
- Bei totem Link, verlorenem Heartbeat und absinkendem Eingang des PD mini
  handelt der IOmcu aus eigener Befugnis und meldet den Fehler beim
  nächsten Poll. Seine Fehlerbits für Überstrom, Übertemperatur und Stall
  setzt nichts ([Fehler](#fehler)).
- Ein Einschalten nennt die Rollen, die es treibt ([Link, Ein Arm für eine
  Rolle](Link-de.md#ein-arm-für-eine-rolle)). MOTOR EIN auf MOTOR & ESC und ein
  Stick-Lauf auf dessen PROGRAMMIEREN schalten die Throttle-Ausgänge ein, ARM
  0x0002. SERVO EIN schaltet die Surfaces und den Pin des PROG-PORT ein, ARM
  0x0004. Ein Pin einer Rolle, die das Einschalten nicht nennt, sendet keinen Puls,
  wie bei SERVO und MOTOR AUS. Ein IOmcu älter als Protokoll
  4.18 nimmt jedes ARM ungleich 0 als ganze Bank; an ihm treibt also jeder
  gebundene Pin.
- Die Durchleitung des Servo Moduls folgt derselben Regel je
  Kanal: ein Kanal auf PASS-THROUGH leitet den Puls des Empfängers nur
  durch, solange ARM die Rolle seines Kanals nennt (CHAN_CFG). Mit ARM
  0x0004 bleibt das Pad eines Throttle-Kanals low, ein Empfänger treibt
  also nie einen ESC während eines Laufs nur der Surfaces, und umgekehrt
  mit ARM 0x0002. Der IOmcu prüft das in jedem Durchlauf der Hauptschleife
  ([Link, Die Pages PASS und PASS_STAT](Link-de.md#die-pages-pass-und-pass_stat)).
- Das Servo Modul(9x) (Board 4) startet jeden freien Kanal auf
  PASS-THROUGH, und sein Modul stellt BENCH-Kanäle wieder auf
  PASS-THROUGH, wenn kein Central es verbunden hält (das Ende der
  Verbindung, PANEL LOST, ein STOP). Die Pads entscheidet weiter die Regel
  oben: die Bank startet ohne Signal, ein PASS-THROUGH-Pad ist low, bis ARM
  die Rolle des Kanals nennt, und STOP, ein Fehler, der Failsafe und PANEL
  LOST nehmen es weg. Das Modul schreibt die Quelle nur bei Signal AUS
  zurück. Nichts davon wird über einen Neustart der Versorgung gehalten
  ([Servo Modul: Die Standardquelle auf Board
  4](Nodes-servo-de.md#die-standardquelle-auf-board-4)).
- Das Einschalten der anderen Rolle geht über ein Ausschalten. Das Panel schreibt
  ARM = 0, wartet mindestens 100ms und schreibt dann die neuen Rollen; den
  Wechsel von einem ARM ungleich 0 zu einem anderen weist der IOmcu
  mit BAD_VALUE ab.
- STOP, das Ausbleiben des Heartbeat, Stille auf dem Link und ein
  Ausschalten setzen jeweils das ganze ARM auf 0, gleich welche Rollen es
  nannte, und jeder Ausgang hört auf.
- Bei SERVO oder MOTOR EIN treibt der Prüfstand jeden gebundenen Pin der eingeschalteten Rollen, ob
  ihn etwas kommandiert oder nicht. Ein Kanal, der 500ms lang kein Kommando bekommt,
  wird auf der Ruhelage seiner Rolle ausgegeben: gestoppt bei throttle,
  zentriert bei surface. Zentriert ist die Mitte der Endpunkte dieses Kanals
  — 1500us über den voreingestellten 1000 bis 2000us, 760us über den 660
  bis 860us eines schmalen Servos. Das Timeout legt den Kanal auf diese
  Ruhelage und lässt den Pin weiter treiben; beendet werden die Flanken durch
  das Ausschalten.
- 1500us an einem Empfängerausgang sind etwa halbes Gas. Was ein ESC tut,
  der noch keinen Puls gesehen hat und dann 1500us bekommt, ist an diesem
  Prüfstand nicht gemessen: er kann mit etwa halbem Gas laufen, und er kann
  das Anlaufen verweigern, bis er einen Stopp gesehen hat. Ein Pin, der
  als Servoausgang gebunden ist, kann daher einen laufenden Motor führen.
- Das Gas erreicht einen Kanal mit der Rolle surface nicht, weil es die Pins
  kommandiert, die die Bindung als Motoren führt. Ein Schreiben auf die
  CHANNELS-Page erreicht ihn, weil diese Page Kanäle über den Index adressiert
  und nicht über die Rolle.
- In den ersten 500ms nach dem Einschalten steht ein Kanal nicht auf
  seiner Ruhelage. Das Einschalten stempelt die Uhr jedes Kanals, sodass
  ein Kommando, das bei SERVO und MOTOR AUS gegeben wurde, nicht überfällig
  ist und ausgegeben wird, bis es überfällig wird. Was ausgegeben wird, hängt
  vom Slew des Kanals ab: ohne Slew ist der erste Schritt die ganze Strecke,
  der Kanal steht also auf diesem Kommando; mit Slew hat das Ausschalten ihn
  bereits auf die Ruhelage gestellt und er rampt von dort, höchstens
  `slew_per_s * 500 / 1000` weit, bevor der Timeout ihn zurückholt. In beiden
  Fällen treibt er, und beendet wird das durch das Ausschalten.
- Die Grenze beim Wuchten (`shared/bench/rpm_limit.c`) senkt das Gas, das das
  Panel sendet, auf das Gas eines fertigen REFERENZ-Laufs, bei jedem Gasbefehl
  und einmal in jedem Durchlauf des Control-Tasks. Gesendet wird der kleinere von
  zwei Werten, nie mehr als der Balken. STOP, MOTOR AUS, der Heartbeat, die
  Überwachung der Verbindung und jeder Fehler setzen das Gas auf 0 wie ohne sie.
  Ein bei MOTOR EIN gelöschter REFERENZ-Lauf lässt die Grenze stehen, bis der
  MOTOR aus ist ([Auswuchten](Balance-de.md#die-grenze-der-testläufe)).
- Die Einstellung `Rampengrenze`, 5 bis 300%/s, gilt für die Gas-Bank des
  Panels. Diese Bank ist der simulierte Prüfstand: Ihr durch die Rampe begrenzter Wert wird
  vom Telemetrie-Simulator gelesen und sonst von nichts, und nur solange die
  Verbindung unterbrochen ist. Einem antwortenden IOmcu wird stattdessen das rohe
  Kommando geschickt, und `outbind_to_chan_cfg()` schreibt für keinen Kanal
  einen Slew, ein als Gasausgang zugeordneter Pin springt also im nächsten
  1-ms-Durchlauf darauf. Das physische Gas wird nicht gerampt, per
  Entscheidung: die Bank rampt ein Throttle nur aufwärts, ein Ramp auf dem
  Draht würde also nur den Anstieg verlangsamen und sonst nichts. [STATUS.md,
  Not planned](https://github.com/subtilitas/rcbench/blob/main/STATUS.md#not-planned).

### Ein Hitec-Servo bewegt sich bei SERVO AUS

Ein Hitec-Servo darf sich bewegen, während SERVO AUS ist, und nur
in einer gehaltenen Programmiersitzung. Das ist die einzige Ausnahme von der
Regel, dass sich ein Ausgangswert nur bei SERVO oder MOTOR EIN ändert.
SERVO und MOTOR gehen nicht an, solange die HITEC-Seite einen Port hält
([LinkHitec, STOP](LinkHitec-de.md#stop-schalten-auf-safe-heartbeat-verlust-und-link-verlust)), und ein Hitec-Servo nimmt sein Ziel über
den Programmierdraht, nicht als Pulsbreite.

Die Regel:

- Eine Bewegung setzt eine Sitzung im Programmiermodus voraus (`hitec_session_move()`;
  sonst abgelehnt mit `HITEC_SES_ERR_NOT_IN_MODE`). D series: ein Ziel von 0
  bis 6000 in Register 0x1E geschrieben, dann Register 0x0C, die Position,
  zurückgelesen. Classic: `66` mit einem Ziel von 3600 bis 8400 (900 bis
  2100us), dann `65`. Ein Ziel außerhalb des Bereichs wird abgelehnt
  (`HITEC_SES_ERR_ARG`).
- Eine Bewegung schreibt nur ins RAM des Servos: keine EEPROM-Zelle, kein
  Speichern (0x70), kein Neustart. Kein Schritt einer Bewegung trägt MORE,
  ein OFF der Versorgung während einer Bewegung wird also nicht für ein
  Schreiben gehalten ([Die Versorgung eines Programmierports](#die-versorgung-eines-programmierports)).
  Ein Wert erreicht den nichtflüchtigen Speicher des Servos nur durch einen
  Schreibvorgang mit Backup, Vermerk und Zurücklesen.
- Die kommandierte Position bewegt sich höchstens 150 Zähler (2,0deg) je
  Durchlauf und bleibt innerhalb der Reichweite der gespeicherten Endpunkte
  des Servos: der Positionen der Ziele 0 und 6000, 2606 bis 13743 bei einem
  D485HW im Werkszustand (`hitec_live_d_command()`).
- Jeder Durchlauf wird beurteilt (`hitec_live_judge()`). Er gilt als
  blockiert, wenn die gelesene Position bei einem Kommando, das steht oder
  nach außen geht, in 2 Durchläufen hintereinander mehr als 150 Zähler vom
  Kommando entfernt liegt, wenn der Strom der Versorgung 400ms lang bei oder
  über 80% der Stromgrenze der Sitzung liegt (800mA bei den
  voreingestellten 1000mA), oder wenn der AS5600-Winkel, sofern verbaut,
  sich um weniger als die Hälfte einer kommandierten Änderung von 3deg oder
  mehr bewegt hat. Eine Blockierung setzt das Kommando auf die letzte freie
  Position zurück, 75 Zähler (1,0deg) zur Neutralstellung hin.
- Die Abbildung gilt nur für ein auf CW gestelltes Servo
  (`hitec_live_d_ends()`).
- Bewegungen schaltet SERVO BEWEGEN auf dem Reiter WEG ein
  ([SERVO BEWEGEN in der Hitec-Programmierung](HitecMove-de.md), `hitec_move.h`),
  mit einem 2s langen Halten und nur mit einem antwortenden PD mini mit
  eingeschaltetem und gemessenem Ausgang: STOP schaltet den PD mini aus und
  damit das Servo. Die eigene Stromgrenze des PD mini ist die feste
  Obergrenze. Die festen 5V des rbmod-Carriers haben keinen Strommesswert:
  dort wird SERVO BEWEGEN abgelehnt.
- Der Zustandschip des Bands zeigt auf jeder Seite `BEWEGUNG` in Rot mit einem Blitz,
  solange SERVO BEWEGEN läuft, `PROG n`, solange eine KST-, HITEC-, YGE- oder
  ESC-Leitungssitzung einen Programmierport belegt (`PROG J1-n` auf dem rbmod-Carrier), `PROG BELEGT`, solange sie einen anderen
  Pin oder einen Port des Servo Moduls belegt (`ui_band_safe_drives()`, `prog_hold.h`).
- ANSCHLAG SUCHEN läuft in der Schleife von SERVO BEWEGEN und mit dessen
  Zustimmung: es fährt das Servohorn von der Neutralstellung nach außen,
  37 Zählwerte alle 2 Durchläufe, bis eine Beurteilung blockiert, bis zum
  Rand der Reichweite und höchstens 40s lang. Es sucht die Blockierung,
  darum ist sie kein Fehler; die Blockierschwelle und die eigene
  Stromgrenze des PD mini begrenzen die Kraft gegen den Anschlag wie bei
  jedem Durchlauf. Es schreibt nichts: die gefundene Endlage kommt nur in
  den Entwurf.
- Der Drehknopf bewegt nichts, solange SERVO BEWEGEN an ist: die Tasten
  `-`/`+` und das Tastenfeld ändern die Position, die Regel des Drehknopfs
  bei SERVO AUS bleibt.
- Eine Blockierung fährt das Servohorn zurück und beendet die Schleife mit
  ihrer Endfolge: 0x1E = 3000, der Neustart des Servos (0x46 = 1) und ein
  Lesen, das mit dem Start der Schleife verglichen wird. Eine Blockierung
  ist kein Fehler; die Versorgung bleibt an.
- Ein STOP, ein Ausschalten der Pulse am Prüfstand, eine verlorene Verbindung,
  ein Ausgang des PD mini, der aus liest oder keinen Messwert liefert, ein
  AS5600-Messwert vom Start, der wegfällt, und ein gescheitertes
  Positionslesen beenden die Schleife sofort, ohne Endfolge. Jedes davon
  ist ein Fehler: die Programmierung zählt eine Sitzungsstörung
  (`hitec_prog_gate_faults()`), und alle Ausgänge gehen aus, die
  Versorgung des Servos eingeschlossen ([Fehler](#fehler)). Ein Messwert,
  der eine Beurteilung speist, bekommt keine Aussetzer-Toleranz. ABBRECHEN
  vor dem Ende führt die Endfolge aus und ist kein Fehler.
- Jeder Durchlauf schreibt 0x1E, einen Schreib-Frame der D-Serie. Der IOmcu
  hält das OFF eines Fehlers 150ms danach zurück (`HITEC_PORT_WRITE_TAIL_MS`,
  [Die Versorgung eines Programmierports](#die-versorgung-eines-programmierports)).
  Die Schleife sendet keinen Frame mehr, sobald das Panel den Ausgang aus
  liest; das OFF erreicht den PD mini also höchstens 150ms nach dem
  letzten Frame des laufenden Durchlaufs.

Aktuelle Einschränkungen:

- Jede Schwelle der Beurteilung ist gewählt, nicht mit einem Servohebel an
  einem Anschlag gemessen. Der Blockierstrom eines D485HW ist nicht bekannt.
- Ob das Servo der Ziellinie unter 400 und über 5600 folgt oder an seinen
  Endpunkten stehen bleibt, ist nicht gemessen; die Reichweite nimmt an,
  dass die Linie weitergeht.
- Ob ein Servo der D series ohne Frames sein letztes Ziel hält, ist nicht
  gemessen. Ein Ausschalten nur der Pulse (ARM = 0) stoppt den Port und
  lässt die Versorgung an ([LinkHitec, STOP](LinkHitec-de.md#stop-schalten-auf-safe-heartbeat-verlust-und-link-verlust));
  bei SERVO BEWEGEN schaltet das Panel dann selbst alle Ausgänge aus.
- Die Zeit von einem STOP während SERVO BEWEGEN bis zur ausgeschalteten
  Versorgung des Servos ist nicht gemessen (Prüfstandsschritt L0.5 des
  Hitec-Plans verlangt 500ms oder weniger).
- Ob ein Neustart einen nicht gespeicherten RAM-Wert verwirft, ist nicht
  gemessen.
- Die Abbildung eines auf CCW gestellten Servos ist nicht gemessen.

## Heartbeat statt Enable-Pegel

Ein statischer Enable-Pegel versagt, wenn die Firmware mit gesetztem Pin
hängen bleibt. Bleiben Flanken aus, läuft das Zeitfenster ab. Die Periodenprüfung in der
Firmware weist eine kurzgeschlossene Leitung oder eine Leitung mit
Nachschwingungen ab, die ein Monoflop allein akzeptieren würde.

Das Panel hat keine Leitung zu irgendeinem Ausgang.
