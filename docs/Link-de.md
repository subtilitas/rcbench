# Der Link

<sub>[English](Link.md) · **Deutsch**</sub>

Die beiden Platinen kommunizieren über CAN (Controller Area Network) mit
1Mbit/s. Zuerst die Verkabelung, dann die Protokollreferenz.

## Verkabelung

| | |
| --- | --- |
| Bus | Classic CAN (kein CAN FD (Flexible Data Rate)), 1Mbit/s, nur 29-Bit-Identifier |
| Panel | TWAI-Controller (Two-Wire Automotive Interface, der CAN-Controller des ESP32-P4) auf GPIO21 (RX) und GPIO22 (TX; GPIO: General-Purpose Input/Output) zum Transceiver TJA1051T/3 der Platine, getaktet vom 40-MHz-Quarz |
| IOmcu | XL2515 (MCP2515-kompatibel) an `spi1`: SCK GPIO 10, MOSI GPIO 11, MISO GPIO 12, CS GPIO 9, INT GPIO 8; SPI-Takt 10MHz (SPI: Serial Peripheral Interface) |
| Transceiver | SIT65HVD230 (3,3V) auf dem IOmcu-Modul |
| Abschluss | 120Ω an beiden Enden: am Panel der Widerstand H5, ab Werk eingelötet; am RP2350-CAN sein kleiner Schalter auf ON |
| Quarz | der XL2515 braucht einen 16-MHz-Quarz; 8MHz begrenzen den Controller auf 500kbit/s |

Die CAN-Pins des Panels sind ausschließlich für CAN reserviert: CAN und die USB-Konsole (USB:
Universal Serial Bus) laufen gleichzeitig. Pin 1 des CAN-Headers H11 des
Panels ist die 5-V-Schiene der Platine, das Link-Kabel kann das Panel also
versorgen; die Stromaufnahme des Panels auf diesem Weg ist nicht gemessen.

Wenn keine Frames ankommen: [Den Link in Betrieb nehmen](Bringup-de.md).

## Verhalten bei Linkausfall

Der IOmcu setzt nach 200ms ohne Anfrage die Failsafe-Werte; das Panel
meldet nach 1s ohne Antwort einen Linkausfall. Das Failsafe bleibt gesetzt.
Neue Anfragen stoppen den Stillezähler, heben das Failsafe aber nicht auf.
Dazu muss 0x5AFE in das Register CLEAR der Control-Page geschrieben werden.
Ab 4.37 sendet das Panel eine Anfrage, deren Antwort verloren geht, nach
50ms ein zweites Mal; eine verlorene Antwort erreicht deshalb keine der
beiden Grenzen ([Eine verlorene Antwort](#eine-verlorene-antwort)).

Der IOmcu hat außerdem einen Arm-Latch. Er wird bei jedem Start gesetzt,
beim Übergang in Link-Stille, bei einem nicht vertrauenswürdigen Heartbeat
und durch ein abgewiesenes ARM. Solange er gesetzt ist, wird ein Schreiben
von ARM mit NOT_ARMED abgewiesen. Dasselbe CLEAR hebt ihn auf. Der Arm-Latch
ist vom Failsafe unabhängig: STATUS meldet ihn nicht, und ON der Versorgung
prüft ihn nicht. Die Regeln stehen in
[Sicherheit](Safety-de.md#arm-latch).

### Der CAN-Controller des IOmcu

Der XL2515 verliert seine Einstellungen, wenn er von selbst neu startet, zum
Beispiel bei einem Einbruch seiner Versorgung: Er steht dann im
Configuration Mode und beantwortet nichts. Der IOmcu bringt ihn aus seiner
Hauptschleife wieder hoch (`shared/can/include/can_watch.h`):

| | |
| --- | --- |
| Geprüft | nach 200ms ohne Frame, ohne angesteuerten Ausgang, einmal je 1000ms: der Modus in CANSTAT und das Bit-Timing in CNF1 bis CNF3 |
| Neu gestartet | wenn eines davon bei zwei Lesungen hintereinander von dem abweicht, was der IOmcu gesetzt hat; eine einzelne falsche SPI-Übertragung (Serial Peripheral Interface) startet nichts neu: Reset, 10ms, Konfiguration, 1ms, Normal Mode. Die Wartezeiten vergehen zwischen Durchläufen der Hauptschleife |
| Keine Antwort | auch, wenn der Controller beim Start nicht antwortet: ein neuer Versuch alle 1000ms |
| Bus-off | kein Neustart: Der Controller behält seine Einstellungen und kehrt von selbst auf den Bus zurück |
| Ausgänge | unverändert. Die 200ms Stille haben sie abgeschaltet, und Failsafe und Arm-Latch bleiben bis zu einem CLEAR gesetzt |

Verlorene Einstellungen sind nach diesen Grenzen rechnerisch in etwa 1,3s
gefunden und ersetzt; wie lange es dauert, bis das Band des Panels die
Verbindung wieder zeigt, ist nicht gemessen. `restarts` im
[Konsolenbericht](Bringup-de.md#iomcu) zählt, wie oft die Hauptschleife den
Controller hochgebracht hat. Der UART-Transport hat keine solchen
Einstellungen zu verlieren.

### Eine verlorene Antwort

Ab Protokoll 4.37 nummeriert das Panel seine Anfragen und sendet eine
Anfrage ein zweites Mal, wenn ihre Antwort nicht innerhalb von 50ms kommt.
Der IOmcu beantwortet die Wiederholung mit der Antwort, die er der Anfrage
gegeben hat, und führt sie nicht noch einmal aus.

| | |
| --- | --- |
| Austauschnummer | 1 bis 7, für jede Anfrage die nächste, in Bit 13 bis 11 des Identifiers ([Identifier](#identifier)); 0 ist eine Anfrage ohne Nummer. Die Antwort trägt die Nummer ihrer Anfrage |
| Wiederholung | einmal, 50ms nach der Anfrage (`LINK_HOST_RETRY_MS`), und nie 200ms oder später danach (`LINK_HOST_RETRY_LAST_MS`) |
| Timeout | unverändert: 1000ms ab der Anfrage. Geht auch die Wiederholung verloren, endet der Austausch dort wie eine Anfrage ohne Wiederholung |
| IOmcu | hält die Nachrichten des letzten Austauschs mit ihren Antworten, bis zu 8 Nachrichten, 1000ms ab dessen erster Nachricht. Eine Anfrage mit der Nummer dieses Austauschs, die einer gehaltenen Nachricht gleicht, wird aus der Kopie beantwortet, und keine Page wird gelesen oder geschrieben. Eine neue Nummer oder eine Anfrage ohne Nummer verwirft die Kopie |
| Zähler | `retried`: Anfragen, die nach ihrer Wiederholung beantwortet wurden, im Konsolenbericht und in der Logzeile auf der Karte ([Link-Bericht](Bringup-de.md#link-bericht)) |

Die 50ms folgen aus den Antwortzeiten. Die längste Antwort, die der IOmcu
planmäßig gibt, ist ein COMMIT oder ACTIVATE, der zuerst einen
4-KiB-Sektor schreibt, etwa 19,2ms. Ein Speichern des Ausgangsspeichers
verzögert eine Anfrage um dieselbe Zeit (19.178µs für Löschen und
Programmieren, gemessen am Bring-up-Modul). Der Round Trip eines
Austauschs liegt bei 334 bis 1400µs ([Den Link in Betrieb
nehmen](Bringup-de.md)). Eine Antwort, die nach 50ms nicht da ist, ist
verloren und nicht spät. Das Panel pollt alle 50ms, also hat der IOmcu
höchstens 50ms vor der verlorenen eine Anfrage gehört, und die
Wiederholung erreicht ihn etwa 100ms nach dieser Anfrage: die Hälfte
seiner 200-ms-Stillegrenze. Eine beantwortete Wiederholung setzt deshalb
kein `FEHLER 01` und baut keinen Link ab, und der Austausch dauert etwa
50ms statt 1000ms. Heartbeat, das 200-ms-Failsafe und der 1000-ms-Timeout
bleiben unverändert. Wie oft am Prüfstand eine Wiederholung nötig ist,
ist nicht gemessen.

| Anfrage | Wiederholt | Grund |
| --- | --- | --- |
| ein Lesen, READ_HELD eingeschlossen | ja | aus der Kopie beantwortet: ein Lesen, das die Page aus einer Warteschlange beantwortet, oder eines, das Register für READ_HELD hält, läuft einmal, und ein wiederholtes READ_HELD bekommt seine Daten, nicht BUSY |
| ein Schreiben einer Einstellung: CHAN_CFG, OUTPUTS, BIND, SENSE_MAP, TONE und die anderen Einrichtungs-Pages | ja | aus der Kopie beantwortet; die Page wird einmal geschrieben |
| CONTROL: ARM, THROTTLE, MOTOR_POLES, CLEAR | ja | aus der Kopie beantwortet: ARM schaltet einmal auf ARMED, CLEAR hebt das Failsafe einmal auf |
| ein Schreiben, das stoppt: ARM 0, SUPPLY OFF, PROG_SUPPLY OFF | ja | wie jedes Schreiben. Der Stopp am Panel wartet nicht darauf: der Heartbeat endet im Durchlauf des STOP, worauf der Link auch wartet |
| ein Schritt eines Programmierports: KST, HITEC, ESC_WIRE, ESC_DATA, YGE_PROG, YGE_DATA | ja | aus der Kopie beantwortet; Servo oder ESC (Electronic Speed Controller) bekommt den Schritt einmal |
| der Befehl von LA_CTL und die Blocknummer von LA_DATA | ja | aus der Kopie beantwortet; ein Befehl, der mit derselben SEQ erneut kommt, wird bestätigt und nicht noch einmal ausgeführt |
| UPDATE_CTL und UPDATE_DATA bei der Prüfung nach einem Link-up: HASH_RUNNING, BUY, ABORT | ja | aus der Kopie beantwortet |
| das Update selbst, BEGIN bis FINISH | nein | das Update baut zuerst den Link ab und läuft ohne Nummern; ein erneut gesendeter COMMIT schadet nicht ([Die Übertragung](#die-übertragung)) |
| ACTIVATE | nein | der IOmcu startet 20ms nach seiner Antwort neu, und eine Wiederholung könnte das neue Image als eigener Befehl erreichen |
| eine Anfrage, während deren Wartezeit ein STOP kam oder ein Fehler oder ein Bildschirm ein Ausschalten anforderte | nein | die Anfrage kann das ARM sein, das der Stopp überholt hat; sie wartet die 1000ms ab. Das Schreiben des Ausschaltens selbst behält seine Wiederholung |
| jede Anfrage an einen IOmcu älter als 4.37, und die Identity-Abfragen bei abgebautem Link | nein | ohne Nummer: ein älterer IOmcu weist einen nummerierten Frame als Fenster hinter dem Ende einer Page ab, und der IOmcu, der eine Abfrage beantwortet, kann ein älterer sein |

Eine späte Antwort auf eine Anfrage, die schon nach ihrer Wiederholung
beantwortet wurde, trägt die Nummer dieser Anfrage. Die nächste Anfrage
hat eine andere Nummer, also wird die späte Antwort nicht genommen, auch
nicht für dasselbe Fenster, und zählt als `stale`.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.37 | 4.37 | nummeriert; eine verlorene Antwort kostet 50ms |
| 4.37 | 4.36 oder älter | ohne Nummer; eine verlorene Antwort kostet den 1000-ms-Timeout, und der IOmcu setzt nach 200ms Stille `FEHLER 01` |
| 4.36 oder älter | 4.37 | ohne Nummer; der IOmcu hält nichts und antwortet wie ein IOmcu mit 4.36 |

`shared/link/link_host.c` enthält die Wiederholung und
`shared/link/link_dev.c` die Kopie. `test_link_retry` lässt beide über
einen modellierten Bus mit einer Millisekundenuhr laufen: eine verlorene
und wiedergewonnene Antwort (kein Timeout, `retried` 1, der IOmcu nicht
still), eine ebenfalls verlorene Wiederholung (der Timeout bei 1000ms),
eine Anfrage, die vor dem IOmcu verloren geht (die Wiederholung wirkt
einmal), eine erste Antwort, die nach der Wiederholung ankommt (einmal
genommen, die Kopie von der nächsten Anfrage für dasselbe Fenster
abgewiesen), ein Schreiben von 32 Registern, dessen letzte 2 Quittungen
verloren gehen (8-mal geschrieben, nicht 16-mal), ein wiederholtes
READ_HELD, ACTIVATE, eine zurückgenommene Wiederholung, das Fenster bei
49ms, 50ms, 199ms und 200ms und den Überlauf der 32-Bit-ms-Uhr.

### Bus off

Ein CAN-Sender wiederholt einen unbestätigten Frame. Ein gesendetes
Fehlerflag erhöht den Sendefehlerzähler normalerweise um 8. Ein fehlendes
ACK allein muss aber nicht zu Bus off führen: Ein fehlerpassiver Sender
erhöht den Zähler bei fehlendem ACK nicht, wenn er während seines passiven
Fehlerflags kein dominantes Bit erkennt ([Bosch-CAN-Spezifikation, Fault
Confinement](https://www.mi.fu-berlin.de/inf/groups/ag-tech/projects/ScatterWeb/moduleComponents/CanBus_can2spec.pdf)). Bus off beginnt bei einem Sendefehlerzähler
von 256; die Zeit bis dahin hängt von den Fehlern ab
([ESP32-P4-TWAI-Dokumentation](https://docs.espressif.com/projects/esp-idf/en/v5.5.1/esp32p4/api-reference/peripherals/twai.html#bus-errors-and-recovery)).

Der TWAI-Controller (Two-Wire Automotive Interface) des ESP32-P4 kommt nicht
von selbst zurück. `can_twai_recover()` läuft am Identity-Poll, solange der
Link unten ist, einmal pro Sekunde: aus dem Zustand Bus off ruft es
`twai_initiate_recovery()`, wartet die 128 Bus-frei-Signale ab, die der
Controller im Zustand Recovering zählt, und startet ihn aus dem Zustand
Stopped wieder. Auf einem Bus, der die Erholung zulässt, dauert dies bis zu drei Polls,
also rund 3s. Ohne Erholung und Neustart bleibt ein Controller in Bus off
getrennt; die Rückkehr des anderen Moduls startet ihn nicht neu.

Der Report, der bei liegendem Link alle 5s ausgegeben wird, trägt die Zähler:

```
LINK ...
  bus    tx errors 0 rx errors 0 bus errors 0 rx overrun 0 rx missed 0
```

Ein steigender Sendefehlerzähler zeigt Übertragungsfehler an. Fehlende
Bestätigungen durch ACK (Acknowledge) sind eine mögliche Ursache; der
Zähler allein benennt sie nicht. `rx overrun` zählt Frames, für
die der Empfangs-FIFO des TWAI-Controllers keinen Platz hatte, und `rx missed`
Frames, für die die Warteschlange des Treibers mit 16 Plätzen keinen Platz
hatte, beide seit dem Start des Treibers: Frames, die ohne Fehler auf dem Bus
verloren gehen. Die Zeile endet auf `-- BUS
OFF`, wenn das Panel bereits aufgehört hat zu senden. Steht dort statt der
Zähler `the controller is not running`, ist der CAN-Controller gar nicht erst
gestartet — das ist eine andere Diagnose als ein Bus ohne Fehler.

## Protokoll

Das Protokoll verwendet Pages mit bis zu 32 Registern zu je sechzehn Bit.
Gelesen und geschrieben wird in Registerfenstern. Der IOmcu sendet nur als Antwort auf eine Anfrage.
Protokollversion 4.63. Die Major-Version ist Register 0 der Page 0. Die Major
ändert sich, wenn ein Register seine Bedeutung wechselt oder eine Page
umnummeriert wird; die Minor, wenn eine Page oder ein Register am Ende
hinzukommt, was ein älteres Panel ignorieren kann.

Ein IOmcu, der eine andere Protokoll-Major meldet als das Panel, gilt
als abwesend: Der Link wird nicht aufgebaut, der Startbildschirm markiert
den IOmcu-Schritt neben der gemeldeten Version als fehlgeschlagen, und das
Panel protokolliert beide Majors und meldet `Firmware von Panel und IOmcu passt nicht: Einschalten gesperrt. Aktualisiere über UPDATES.`, und kein Steuerbefehl erreicht den IOmcu. Seine Ausgänge bleiben aus,
und das Panel läuft wie ohne angeschlossenen IOmcu. Panel und
IOmcu auf verschiedenen Seiten eines Major-Sprungs werden deshalb
zusammen geflasht.

Register 0 bis 6 von IDENTITY und die beiden Update-Pages, UPDATE_CTL (0xF0)
und UPDATE_DATA (0xF1), sind eingefroren: sie behalten ihre Nummern, ihren
Aufbau und ihre Bedeutung unter jeder späteren Major, und ein IOmcu
jeder späteren Major beantwortet sie. Eine Änderung daran erfordert eine neue Page;
ein Major-Wechsel reicht nicht. Bei einer abweichenden Major liest das Panel
deshalb weiterhin aus, welche Firmware auf dem IOmcu läuft, und bietet sein
eigenes IOmcu-Image an
([Firmware-Update über den Link](#firmware-update-über-den-link)).

### Kompatibilität

Für die Verbindung wird nur die Major verglichen. Unterschiedliche Minors
verhindern weder den Link-Aufbau noch das Schalten auf ARMED. Das Panel liest
die Minor des IOmcu beim Link-Aufbau und nutzt nur die dort verfügbaren Funktionen. Die Tabelle nennt
jede Minor, die eine Page, eine Operation oder eine Regel bringt; die Liste darunter gibt die Einzelheiten. Die Minors 4.4, 4.5,
4.39 und 4.40 stehen dort, wo ihre Register und Bits beschrieben sind, bei SUPPLY, STATUS und BENCH; 4.53 beschreibt diese Seite nicht.

| Minor | Was sie bringt | Was ein älterer IOmcu tut |
| --- | --- | --- |
| 4.1 | Pulsrate von SERVO | das Panel nutzt sie nicht |
| 4.2 | Sweep von SERVO | das Panel nutzt ihn nicht |
| 4.3 | SUPPLY | das Panel nutzt sie nicht |
| 4.6 | RESUME des Sweeps | das Panel nutzt es nicht |
| 4.7 | SENSE (0x2B) und SERVO_SENSE (0x2C) | das Panel sendet an keine der beiden Pages; der IOmcu beantwortet beide mit BAD_PAGE |
| 4.8 | TONE (0x2D) | der IOmcu beantwortet jedes Lesen und Schreiben mit BAD_PAGE; das Panel sendet nichts dorthin |
| 4.9 | Ausgangsencoder von SENSE (ENABLE-Bit 2, Register 26 bis 31) | das Panel schreibt ENABLE-Bit 2 nicht und liest nur die Register 12 bis 25; mit freigegebenem Encoder meldet es `Dieser IOmcu kann den AS5600 noch nicht lesen. Aktualisiere ihn über UPDATES (ab 0.15.0).` |
| 4.10 | BIND_CFG, BIND_OUT und BIND | das Panel nutzt sie nicht |
| 4.11 | SERVO_WIN, `RESETS` von SENSE, ein vorzeichenbehaftetes `CAP_HOLD_MA` | `RESETS` liest 0; das Panel liest SERVO_WIN nicht |
| 4.12 | KST | das Panel nutzt sie nicht |
| 4.13 | PROG mit den Programmierports der KST-Page (0x32); Flag-Bit 11 von SUPPLY; Port-Bit von SERVO_SENSE | das Panel nutzt sie nicht |
| 4.14 | Der Programmierport plant einen Schreibauftrag über mehrere Durchläufe und meldet die Ergebnisse 33 bis 35 | das Panel schreibt dafür nichts anders |
| 4.15 | Operation LEAVE und Schreibregister 28 der KST-Page | das Panel sendet sie nicht |
| 4.16 | Der IOmcu weist einen Slew über 3000 und einen PWM-Endpunkt ab, der länger als sein Frame ist; das Panel schreibt den Bereich eines Ports vor dem Schreiben, das den Puls einschaltet | nicht angegeben |
| 4.17 | TONE weist einen belegten Pin mit BUSY ab | er weist mit BAD_VALUE ab |
| 4.18 | ARM des Panels nennt die Rollen, die es auf ARMED schaltet | nicht angegeben |
| 4.19 | Die Pulsrate von SERVO bestimmt nur die Rate des PWM-Ziels; eine Änderung von TARGET setzt sie auf 0 | nicht angegeben |
| 4.20 | ARTWORK liefert die Zeichnung der Platine mit einem Hash in Register 7 und 8 | das Panel liest ARTWORK nicht |
| 4.21 | STATUS zählt abgelehnte Frames in Register 8 und 9 | das Panel liest sie nicht |
| 4.22 | UPDATE_CTL und UPDATE_DATA nehmen ein neues IOmcu-Image über die Verbindung an | er lehnt beide mit BAD_PAGE ab; das Panel sagt, dass ein Laden über USB nötig ist |
| 4.23 | HITEC (0x34): rohe Transaktionen der Hitec-Servoleitung; KST weist ENTER und ein REBOOT aus PWM mit BUSY ab, solange HITEC den Port hält | er weist HITEC mit BAD_PAGE ab |
| 4.24 | HITEC nimmt den Empfangsmodus einer Leitung der D-Serie im Schreibregister 23 | ein IOmcu mit 4.23 weist das Register mit READ_ONLY ab und empfängt mit dem Pull-up |
| 4.25 | SENSE_MAP (0x35), SENSE_WIN_A und SENSE_WIN_B (0x37, 0x38) | er weist die drei mit BAD_PAGE ab |
| 4.26 | PROG hat 28 Register: Register 24 bis 27 sind die FUNC jedes Ports; der Build hat 4 Ports | das Panel liest 24 Register und bietet die Ports nur SERVO PWM an |
| 4.27 | SENSE_LIMIT (0x36): eine Stromgrenze je Kanal; ein Kanal, dessen Fenster sie überschritten hat, wird markiert, und das Panel behandelt das als Fehler | er weist die Page mit BAD_PAGE ab |
| 4.28 | Die FUNC eines Ports nimmt DSHOT150, DSHOT300 und DSHOT600; FLAGS-Bits 12 bis 15 | er weist diese Werte mit BAD_VALUE ab; das Panel bietet sie erst ab 4.28 an |
| 4.29 | HITEC hält SUPPLY vom OPEN, das einen Port nimmt, bis zum CLOSE, das ihn zurückgibt | er hält SUPPLY nur, solange ein POWER läuft; das Panel liest Flag-Bit 11 in beiden Fällen |
| 4.30 | KST nimmt Bit 5 des Kommandos eines REBOOT: nach dem Versorgungszyklus wartet der Port in LEAVING die Zeit aus Schreibregister 28 | er weist das Bit mit BAD_VALUE ab; das Panel sendet REBOOT ohne das Bit, und der Zyklus endet in PWM |
| 4.31 | SUPPLY schiebt einen OFF des Panels auf, solange der Programmierport in den Speicher des Servos schreibt, höchstens 10000ms; HITEC nimmt Bit 4 des Kommandos eines Schritts | er schaltet den PD mini beim OFF aus und weist das Bit mit BAD_VALUE ab |
| 4.32 | PROG_SUPPLY (0x39) schaltet die eigene Versorgung der Programmierports auf einem Board, das eine hat (rbmod-Carrier, GPIO 21) | er weist die Page mit BAD_PAGE ab |
| 4.33 | SENSE_MAP nimmt WATCH-Werte 0x30, 0x31 und 0x32 der eigenen Schienen eines Boards; der rbmod-Carrier hält seinen INA3221 bei 0x40 | er weist eine Map mit ihnen mit BAD_VALUE ab |
| 4.34 | ESC_WIRE (0x3A) und ESC_DATA (0x3B): die Einstellungen eines ESC über seine Signalleitung; `LINK_CAP_PROGRAM` | er weist beide mit BAD_PAGE ab |
| 4.35 | Die Operation READ_HELD, der zweite Teil eines Lesens von mehr als 16 Registern | er verwirft einen Frame einer unbekannten Operation; das Panel sendet sie ihm nicht |
| 4.36 | Der rbmod-Carrier nimmt FUNC SERVO PWM auf seinen Programmierports | der Carrier weist es mit BAD_VALUE ab; das Panel bietet ihm keine Portwahl an |
| 4.37 | Nummerierte Anfragen; eine Wiederholung wird aus der Kopie des IOmcu beantwortet | er weist einen nummerierten Frame ab; das Panel nummeriert seine Anfragen an ihn nicht |
| 4.38 | BIND-Register 1, `WHY`: die Ursache des letzten abgewiesenen Binding-Schreibens | BIND hat 1 Register und weist ein Lesen von Register 1 mit BAD_RANGE ab; das Panel zeigt `ABGELEHNT` ohne Ursache |
| 4.41 | 16 Slots und 16 Kanäle: CHANNELS_HI, CHAN_CFG_HI, OUTPUTS_HI (0x3C bis 0x3E), BIND_CFG_HI, BIND_OUT_HI (0x3F, 0x40), BIND-Register 2 `COMMIT_ALL`, WATCH 0x40 bis 0x47 | er weist die fünf Pages mit BAD_PAGE und Register 2 mit BAD_RANGE ab; das Panel sendet sie erst ab 4.41 |
| 4.42 | YGE_PROG (0x44) und YGE_DATA (0x45): ein YGE-ESC über seine Telemetrieleitung; `LINK_CAP_YGE` | er weist beide mit BAD_PAGE ab |
| 4.43 | LA_CTL (0x46) und LA_DATA (0x47) im Logikanalysator-Image (`LINK_CAP_LA_IMAGE`) | die normalen Images und ein älterer IOmcu weisen beide mit BAD_PAGE ab |
| 4.44 | Board 4 bedient POWER (0x43) Register 6 bis 12 | der Servoknoten liest sie nur von einem Board 4 ab 4.44 |
| 4.45 | Boards 3 und 4 nehmen die nur schreibbaren `PORT_SET` (13) und `PORT_CLR` (14) von POWER | der Servoknoten nutzt sie nur ab 4.45 |
| 4.46 | Board 4 bedient PASS (0x41) und PASS_STAT (0x42) | der Servoknoten liest sie nur von einem Board 4 ab 4.46 |
| 4.47 | HITEC nimmt Decoder 4 in `DECODE` | er weist den Decoder mit RANGE ab; das Panel sendet ihn erst ab 4.47 und programmiert einen klassischen Hitec-Servo am Port eines Servoknotens erst dann |
| 4.48 | Der rbmod-Carrier nummeriert Programmierports und Ausgänge in der Reihenfolge der Steckerpositionen | ein Carrier von 4.36 bis 4.47 nummeriert seine Ports GPIO 13, 14, 15, 0; das Panel bietet ihm keine Portwahl an |
| 4.49 | Board 4 bedient die nur lesbaren `RAIL_MA` (15) und `CRIT_MA` (16 bis 24) von POWER; seine freien Kanäle starten in PASS-THROUGH | der Servoknoten liest sie nur von einem Board 4 ab 4.49 |
| 4.50 | IDENTITY hat 10 Register; Register 9 `FIRMWARE_RC` ist die rc-Nummer der Firmware | er weist ein Lesen von Register 9 mit BAD_RANGE ab; das Panel zählt das rc als unbekannt, zeigt `0.24.1-rc?` und bietet das IOmcu-Image der eigenen Version an |
| 4.51 | RX_CTL (0x48) und RX_DATA (0x49): der Bus eines Empfängers auf einem Programmierport; `LINK_CAP_RECEIVER` auf Board 1 und 2 | ein älterer IOmcu und Board 3 und 4 weisen beide mit BAD_PAGE ab |
| 4.52 | Ein OUTPUTS-Slot kann den Treiber 5 (S.BUS out) haben; SBUS_CTL (0x4A); `LINK_CAP_SBUS_OUT` (Bit 11) auf Board 1 und 2 | ein älterer IOmcu und Board 3 und 4 weisen die Page mit BAD_PAGE und den Treiber mit BAD_VALUE ab |
| 4.54 | RX_CTL nimmt die Operation REFORMAT | er weist sie mit BAD_VALUE ab |
| 4.55 | RX_PASS (0x4B) dekodiert S.BUS oder SUMD und treibt PWM-Ausgänge | ein IOmcu vor 4.55 und Board 3 und 4 weisen sie mit BAD_PAGE ab |
| 4.56 | Die S.BUS-Skala von Zählwert zu Puls erreicht den IOmcu: `RX_PASS` `ENABLE`-Bits 1 bis 2, `SBUS_CTL` `FLAGS`-Bits 2 bis 3 | er weist ein Skalenbit mit BAD_VALUE ab und arbeitet in der FUTABA-Skala |
| 4.57 | RX_CTL nimmt Bus 7, das PPM-Summensignal | er weist Bus 7 mit der Ablehnung `BUS` ab; das Panel sendet dafür kein OPEN oder REFORMAT |
| 4.58 | RX_PASS dekodiert Bus 7 und treibt die zugeordneten PWM-Ausgänge aus den Slots des Summensignals | er weist `ENABLE` 1 auf Bus 7 mit BAD_VALUE ab; das Panel fragt nicht |
| 4.59 | RX_CTL nimmt Bit 8 von `BUS` mit SUMD und CRSF; RX_FRAME (0x4E) und RX_FRAW (0x4F); `LINK_CAP_RX_FRAMES` (Bit 13) auf Board 1 und 2 | er weist das Bit mit der Ablehnung `BUS` und die Pages mit BAD_PAGE ab |
| 4.60 | RX_PASS dekodiert CRSF, Bus 3, und treibt die zugeordneten PWM-Ausgänge | er weist `ENABLE` 1 darauf mit BAD_VALUE ab; das Panel fragt nicht |
| 4.61 | Der IOmcu des rbmod-Carriers (Board 2) bedient BOARD (0x50), die Version des Carriers, die den GPIO jedes Programmierports bestimmt | ein IOmcu vor 4.61 und jedes andere Board weisen die Page mit BAD_PAGE ab; das Panel nimmt einen Carrier von 4.48 bis 4.60 als V2 |
| 4.62 | BUSTEL_CTL (0x4C) und BUSTEL_DATA (0x4D): ein Telemetriesensor an einem Programmierport; `LINK_CAP_BUSTEL` (Bit 12) auf Board 1 und 2 | ein IOmcu vor 4.62 und Board 3 und 4 weisen beide mit BAD_PAGE ab; das Panel fragt nicht |
| 4.63 | SENSE-Register 7 ist das Front-End des INA228: ein Spannungsfaktor und eine Stromrichtung; BENCH-Flag-Bit 9 markiert einen Strom von -0,5A oder weniger | er weist ein Register 7 außer 0 mit BAD_VALUE ab und damit den ganzen Frame; das Panel sendet ihm 0, und die Zeilen Spannungsfaktor und Stromrichtung zeigen `Ohne Wirkung: Aktualisiere den IOmcu.` Er setzt Bit 9 nie: ein solcher Strom liest sich als 0,00A |

#### Einzelheiten je Minor

- Ab 4.1 nutzt das Panel die Pulsrate von SERVO.
- Ab 4.2 nutzt das Panel den Sweep von SERVO.
- Ab 4.3 nutzt das Panel SUPPLY.
- Ab 4.6 nutzt das Panel RESUME des Sweeps.
- Ab 4.7 nutzt das Panel SENSE und SERVO_SENSE.
- Ab 4.8 nutzt das Panel TONE.
- Ab 4.9 nutzt das Panel den Ausgangsencoder von SENSE.
- Ab 4.10 nutzt das Panel BIND_CFG, BIND_OUT und BIND.
- Ab 4.11 nutzt das Panel SERVO_WIN, `RESETS` von SENSE und ein vorzeichenbehaftetes
  `CAP_HOLD_MA`.
- Ab 4.12 nutzt das Panel KST.
- Ab 4.13 nutzt das Panel PROG, die Programmierports der Servo-Programmier-Page (`KST`,
  0x32), Flag-Bit 11 von SUPPLY und das Port-Bit von SERVO_SENSE.
- Ab 4.14 plant der Programmierport einen Schreibauftrag über mehrere Durchläufe und meldet
  die Ergebnisse 33 bis 35; das Panel schreibt dafür nichts anders.
- Die Operation LEAVE und das Schreibregister 28 dieser Page werden ab 4.15 gesendet.
- Ab 4.16 weist der IOmcu einen Slew über 3000 und einen PWM-Endpunkt ab, der länger als
  sein Frame ist, und das Panel schreibt einem Programmierport seinen Bereich vor dem
  Schreiben, das den Puls des Ports einschaltet ([Ein Puls nicht länger als sein
  Frame](#ein-puls-nicht-länger-als-sein-frame)).
- Ab 4.17 weist die TONE-Page einen belegten Pin mit BUSY statt BAD_VALUE ab, und das Panel
  bietet einen mit BUSY abgewiesenen Frame erneut an ([Ein belegter Pin am
  Phasenabgriff](#ein-belegter-pin-am-phasenabgriff)).
- Ab 4.18 nennt ARM des Panels die Rollen, die es auf ARMED schaltet ([Ein Arm für eine
  Rolle](#ein-arm-für-eine-rolle)).
- Ab 4.19 bestimmt die Pulsrate von SERVO nur die Rate des PWM-Ziels, und eine Änderung von
  TARGET setzt sie auf 0; das Panel zeigt die Rate dann als nicht gesendet, bis es sie
  wieder schreibt.
- Ab 4.20 liefert ARTWORK die Zeichnung der Platine mit einem Hash über sie in Register 7
  und 8, und das Panel liest ARTWORK erst ab 4.20 ([Die Zeichnung der
  Platine](#die-zeichnung-der-platine)).
- Ab 4.21 zählt STATUS in Register 8 und 9 die Frames, die der IOmcu abgelehnt hat, und das
  Panel liest sie erst ab 4.21 ([Abgelehnte Frames](#abgelehnte-frames)).
- Ab 4.22 nehmen UPDATE_CTL und UPDATE_DATA ein neues IOmcu-Image über den Link an; ein
  älterer IOmcu lehnt beide mit BAD_PAGE ab, und das Panel sagt dann, dass ein Laden über
  USB (Universal Serial Bus) nötig ist ([Firmware-Update über den
  Link](#firmware-update-über-den-link)).
- Ab 4.23 fährt HITEC (0x34) rohe Transaktionen der Hitec-Servoleitung auf einem
  Programmierport, und die KST-Page weist ENTER und ein REBOOT aus PWM mit BUSY ab, solange
  HITEC den Port hält; ein älterer IOmcu weist HITEC mit BAD_PAGE ab.
- Ab 4.24 nimmt HITEC den Empfangsmodus einer Leitung der D-Serie im Schreibregister 23; das
  Panel schreibt den Hitec-D-Empfang aus SETUP dorthin, und ein IOmcu mit 4.23 weist das
  Register mit READ_ONLY ab und empfängt mit dem Pull-up. Das Panel nutzt HITEC für die
  Transaktionen der Servoprogrammierung ([Der Programmierport für Servos von
  Hitec](LinkHitec-de.md)).
- Ab 4.25 richtet SENSE_MAP (0x35) bis zu 4 INA3221 mit einem Shunt und einem
  Beobachtungsziel je Kanal ein, und SENSE_WIN_A und SENSE_WIN_B (0x37, 0x38) tragen das
  letzte Fenster jedes Kanals; ein älterer IOmcu weist die drei mit BAD_PAGE ab. Das Panel
  dieses Builds schreibt SENSE_MAP aus SETUP > SENSORS und liest die Fenster-Pages für die
  bestückten Bausteine ([Die INA3221-Map und ihre Fenster](LinkSensors-de.md)).
- Ab 4.26 hat PROG 28 Register: die Register 24 bis 27 sind die FUNC jedes Ports, und der
  Build hat 4 Ports; das Panel liest 24 Register eines älteren IOmcu und bietet dessen Ports
  nur SERVO PWM an ([Die Programmierports](#die-programmierports)).
- Ab 4.27 hält SENSE_LIMIT (0x36) eine Stromgrenze je Kanal und markiert jeden Kanal, dessen
  Fenster sie überschritten hat, was das Panel als Fehler behandelt ([Sicherheit,
  Fehler](Safety-de.md#fehler)); ein älterer IOmcu weist die Page mit BAD_PAGE ab. Das Panel
  schreibt die Grenzen aus SETUP > SENSORS.
- Ab 4.28 nimmt die FUNC eines Ports auch DSHOT150, DSHOT300 und DSHOT600, und die
  FLAGS-Bits 12 bis 15 sagen, dass das DShot eines Ports seinen Pin hält; ein älterer IOmcu
  weist diese Werte mit BAD_VALUE ab, und das Panel bietet sie erst ab 4.28 an.
- Ab 4.29 hält HITEC die SUPPLY-Page vom OPEN, das einen Port nimmt, bis zum CLOSE, das ihn
  zurückgibt, so wie KST sie außerhalb von PWM hält; ein älterer IOmcu hält sie nur, solange
  ein POWER läuft. Das Panel liest das Flag-Bit 11 von SUPPLY in beiden Fällen und schreibt
  nichts anders ([Die Versorgung, solange ein Port gehalten
  ist](LinkHitec-de.md#die-versorgung-solange-ein-port-gehalten-ist)).
- Ab 4.30 nimmt KST Bit 5 im Befehl eines REBOOT aus PROGRAMMING: nach dem Versorgungszyklus
  wartet der Port in LEAVING für die Zeit im Schreibregister 28, bevor PWM folgt. Ein
  älterer IOmcu weist das Bit mit BAD_VALUE ab; das Panel setzt es erst ab 4.30 und schickt
  einem älteren IOmcu den REBOOT ohne das Bit, dessen Zyklus in PWM endet ([Die Wartezeit
  nach einem Versorgungszyklus](LinkKST-de.md#die-wartezeit-nach-einem-versorgungszyklus)).
- Ab 4.31 hält SUPPLY ein OFF, das das Panel schreibt, während ein Programmierport es hält,
  vom PD mini zurück, solange der Port in den Speicher des Servos schreibt, höchstens
  10.000ms nach dem OFF, und weist danach das eigene ON des Ports ab, bis der Port loslässt;
  HITEC nimmt Bit 4 im Kommando eines Schritts, weitere Schritte dieses Schreibens folgen.
  Ein älterer IOmcu schaltet den PD mini beim OFF aus und weist das Bit mit BAD_VALUE ab.
  Das Panel schaltet eine Versorgung, die ein Port hält, bei einem Fehler erst ab 4.31 aus
  und setzt das Bit erst ab 4.31 ([Sicherheit, Die Versorgung eines
  Programmierports](Safety-de.md#die-versorgung-eines-programmierports)).
- Ab 4.32 schaltet PROG_SUPPLY (0x39) die eigene Versorgung der Programmierports auf einem
  Board, das eine hat, GPIO 21 des rbmod-Carriers; ein älterer IOmcu lehnt die Page mit
  BAD_PAGE ab ([Carrier, Versorgung](Carrier-de.md#versorgung)).
- Ab 4.33 nimmt SENSE_MAP die WATCH-Werte der eigenen Schienen eines Boards, 0x30
  Servoschiene A, 0x31 Servoschiene B und 0x32 die 5V der Programmierports, und hält auf dem
  rbmod-Carrier seinen INA3221 auf 0x40 mit seinen drei Kanälen darauf; ein älterer IOmcu
  lehnt eine Map mit ihnen mit BAD_VALUE ab ([Carrier, Der
  Strommonitor](Carrier-de.md#der-strommonitor)).
- Ab 4.34 lesen und schreiben ESC_WIRE (0x3A) und ESC_DATA (0x3B) die Einstellungen eines
  ESC über seinen Signaldraht, und der IOmcu meldet `LINK_CAP_PROGRAM`; ein älterer IOmcu
  lehnt beide mit BAD_PAGE ab ([Die Pages für ESC-Einstellungen](LinkEsc-de.md)).
- Ab 4.35 beantwortet der IOmcu die Op READ_HELD, den zweiten Teil eines Lesens von mehr als
  16 Registern ([Lesen von höchstens 16 Registern](#lesen-von-höchstens-16-registern)); das
  Panel sendet sie keinem älteren IOmcu, der einen Frame mit einer unbekannten Op verwirft.
- Ab 4.36 nimmt der rbmod-Carrier FUNC SERVO PWM auf seinen Programmierports; ein älterer
  Carrier lehnt sie mit BAD_VALUE ab, und das Panel bietet ihm keine Wahl des Ports an.
- Ab 4.37 nimmt der IOmcu nummerierte Anfragen und beantwortet eine Wiederholung aus seiner
  Kopie ([Eine verlorene Antwort](#eine-verlorene-antwort)); das Panel nummeriert seine
  Anfragen nur an einen IOmcu ab 4.37, weil ein älterer einen nummerierten Frame abweist.
- Ab 4.38 hat BIND (0x30) Register 1, `WHY`: die Ursache des letzten abgelehnten Schreibens
  einer Zuordnung. Die BIND-Page eines älteren IOmcu hat 1 Register und lehnt ein Lesen von
  Register 1 mit BAD_RANGE ab; das Panel liest `WHY` nur von einem IOmcu ab 4.38 und zeigt
  sonst `ABGELEHNT` ohne Ursache.
- Ab 4.41 hat die Bank 16 Slots und 16 Kanäle: CHANNELS_HI, CHAN_CFG_HI und OUTPUTS_HI (0x3C
  bis 0x3E) tragen die Kanäle 9 bis 16 und die Slots 9 bis 16, BIND_CFG_HI und BIND_OUT_HI
  (0x3F, 0x40) bereiten sie vor, BIND-Register 2 `COMMIT_ALL` übernimmt alle vier
  vorbereiteten Pages, und WATCH von SENSE_MAP nennt die Ausgänge 9 bis 16 als 0x40 bis
  0x47. Ein älterer IOmcu lehnt die fünf Pages mit BAD_PAGE und Register 2 mit BAD_RANGE ab;
  das Panel sendet sie nur an einen IOmcu ab 4.41 ([Slots und Kanäle 9 bis
  16](#slots-und-kanäle-9-bis-16)).
- Ab 4.42 programmieren YGE_PROG (0x44) und YGE_DATA (0x45) einen YGE-ESC über sein
  Telemetriekabel an einem Programmierport, und der IOmcu meldet `LINK_CAP_YGE`; ein älterer
  IOmcu lehnt beide mit BAD_PAGE ab ([Programmierung für YGE-ESCs](LinkYge-de.md)).
- Ab 4.43 liefert das Logic-Analyser-Image, das `LINK_CAP_LA_IMAGE` meldet, LA_CTL (0x46)
  und LA_DATA (0x47): Sie steuern den Logic Analyser (LA) des Prüfstands und tragen seinen
  Capture. Die normalen Images und ein älterer IOmcu lehnen beide mit BAD_PAGE ab ([Die
  Pages des Logic Analysers](#die-pages-des-logic-analysers)).
- Ab 4.44 liefert Board 4 POWER (0x43) mit den Registern 6 bis 12, Sollwert und Bericht
  seines Schienen-Controllers; das Servo Modul liest sie von einem Board 4 ab 4.44 ([POWER
  auf Board 4](#power-auf-board-4)).
- Ab 4.45 nehmen Board 3 und 4 die nur schreibbaren Register `PORT_SET` (13) und `PORT_CLR`
  (14) von POWER, die Bits von PORT_WANT in einem Schritt setzen und löschen; das Servo
  Modul nutzt sie bei einem IOmcu ab 4.45 ([Die Page POWER](#die-page-power)).
- Ab 4.46 liefert Board 4 PASS (0x41) und PASS_STAT (0x42) wie Board 3; das Servo Modul
  liest sie von einem Board 4 ab 4.46 ([Die Pages PASS und
  PASS_STAT](#die-pages-pass-und-pass_stat)).
- Ab 4.47 nimmt HITEC Dekoder 4 in `DECODE`: ein classic POWER oder LISTEN für 2 Bytes, das
  das erste beantwortet, nimmt beide `+` des classic-Einstiegs in einer Transaktion, und die
  Page prüft ihren Abstand. Ein älterer IOmcu weist den Dekoder mit RANGE ab; das Panel
  sendet ihn nur an einen IOmcu ab 4.47 und programmiert ein classic-Hitec-Servo nur dann an
  einem Port eines Servo Moduls ([Der classic-Einstieg in einer
  Transaktion](LinkHitec-de.md#der-classic-einstieg-in-einer-transaktion)).
- Ab 4.48 nummeriert der rbmod-Carrier seine Programmierports und seine Ausgänge
  entlang ihrer Stecker: PROG-Port 0 ist J1 Position 4 (GPIO 0; ab 4.61 bei V1 GPIO
  15), Ausgangskanal 0 der erste gebundene von J2 Positionen 4 bis 1 (GPIO 5, 4, 2, 1);
  beim Start bringt er eine Zuordnung, Kanaleinstellungen und Messzuordnungen, die ein
  älteres Image gespeichert hat, in diese Reihenfolge. Ein Carrier mit 4.36 bis 4.47
  nummeriert seine Ports GPIO 13, 14, 15, 0, und das Panel bietet ihm keine Wahl des Ports
  an ([Carrier: Gespeicherte Portnummern](Carrier-de.md#gespeicherte-portnummern)).
- Ab 4.49 bedient Board 4 das nur lesbare `RAIL_MA` (15) von POWER, die Strombegrenzung des
  Wandlers, und `CRIT_MA` (16 bis 24), die kritische Grenze des INA3221 jedes Ports; das
  Servo Modul liest die ersten 16 Register von POWER alle 10ms und `CRIT_MA` für ein
  Central, das danach fragt, von einem Board 4 ab 4.49 ([POWER auf Board
  4](#power-auf-board-4)). Dasselbe Image startet die freien Kanäle von Board 4 in
  PASS-THROUGH ([Die Pages PASS und PASS_STAT](#die-pages-pass-und-pass_stat)).
- Ab 4.50 hat IDENTITY 10 Register: Register 9 `FIRMWARE_RC` ist das N von
  `MAJOR.MINOR.PATCH-rcN` der Firmware, 1 bis 255, und 0 bei einem endgültigen Release. Das
  Panel liest es nach der Identity-Page von einem IOmcu seiner Major ab 4.50. Ein IOmcu vor
  4.50 lehnt das Lesen von Register 9 mit BAD_RANGE ab; das Panel zählt den rc dann als
  unbekannt, zeigt die Version als `0.24.1-rc?` und bietet das IOmcu-Image seiner eigenen
  Version an.
- Ab 4.51 nehmen RX_CTL (0x48) und RX_DATA (0x49) den Bus eines Empfängers an einem
  Programmierport auf und tragen seine Bytes, und der IOmcu der Boards 1 und 2 meldet
  `LINK_CAP_RECEIVER`; ein älterer IOmcu und die Boards 3 und 4 lehnen beide mit BAD_PAGE ab
  ([Empfängerbus an einem Programmierport](LinkRx-de.md)).
- Ab 4.52 kann ein OUTPUTS-Slot den Treiber 5 (S.BUS-Ausgang) haben, und SBUS_CTL (0x4A)
  hält die digitalen Kanäle seines Frames und seine Frame-Zähler; der IOmcu der Boards 1 und
  2 meldet `LINK_CAP_SBUS_OUT` (Bit 11), und ein älterer IOmcu und die Boards 3 und 4 lehnen
  die Page mit BAD_PAGE und den Treiber mit BAD_VALUE ab ([S.BUS-Ausgang](#sbus-ausgang)).
- Ab 4.54 nimmt RX_CTL die Operation REFORMAT: die Leitung des gehaltenen Ports wechselt den
  Bus, und der Pin bleibt bei der Page ([Empfängerbus an einem
  Programmierport](LinkRx-de.md)); ein älterer IOmcu lehnt sie mit BAD_VALUE ab.
- Ab 4.55 decodiert RX_PASS (0x4B) S.BUS oder SUMD (ab 4.58 auch PPM, ab 4.60 auch CRSF) auf
  dem IOmcu und treibt PWM-Ausgänge aus den Kanälen des Empfängers; ein IOmcu vor 4.55 und
  die Boards 3 und 4 lehnen sie mit BAD_PAGE ab ([Bus-Empfänger auf den
  PWM-Ausgängen](LinkRx-de.md#bus-empfänger-auf-den-pwm-ausgängen-rx_pass)).
- Ab 4.56 erreicht die Skala von Zählwert zu Puls bei S.BUS ([Empfänger:
  Skala](Receivers-de.md#skala)) den IOmcu: `RX_PASS` `ENABLE` Bit 1 bis 2 für das
  Decodieren und `SBUS_CTL` `FLAGS` Bit 2 bis 3 für den Ausgang. Ein IOmcu vor 4.56 lehnt
  ein Skalabit mit BAD_VALUE ab und arbeitet in der Skala FUTABA.
- Ab 4.57 nimmt RX_CTL den Bus 7, das PPM-Summensignal (Pulse-Position-Modulation): Die
  Leitung trägt die Flanken des Pins, je 2 Bytes ([Der
  PPM-Bus](LinkRx-de.md#der-ppm-bus-bus-7-ab-457)). Ein IOmcu vor 4.57 lehnt Bus 7 mit der
  Ablehnung `BUS` ab, und das Panel sendet ihm für diesen Bus weder OPEN noch REFORMAT.
- Ab 4.58 decodiert RX_PASS den Bus 7 und treibt die zugeordneten PWM-Ausgänge aus den Slots
  des Summensignals ([PPM auf den
  PWM-Ausgängen](LinkRx-de.md#ppm-auf-den-pwm-ausgängen-ab-458)). Ein IOmcu vor 4.58 lehnt
  `ENABLE` 1 auf Bus 7 mit BAD_VALUE ab, und das Panel fragt ihn nicht.
- Ab 4.59 nimmt RX_CTL Bit 8 von `BUS` mit SUMD und CRSF: der IOmcu decodiert die Frames der
  Leitung, und RX_FRAME (0x4E) und RX_FRAW (0x4F) halten den neuesten und die Zähler des
  Decoders. Der IOmcu der Boards 1 und 2 meldet `LINK_CAP_RX_FRAMES` (Bit 13). Ein IOmcu vor
  4.59 lehnt das Bit mit der Ablehnung `BUS` und die Pages mit BAD_PAGE ab ([Decodierte
  Frames](LinkRx-de.md#decodierte-frames-rx_frame-und-rx_fraw-ab-459)).
- Ab 4.60 decodiert RX_PASS CRSF, Bus 3, und treibt die zugeordneten PWM-Ausgänge aus seinen
  Kanälen ([CRSF auf den PWM-Ausgängen](LinkRx-de.md#crsf-auf-den-pwm-ausgängen-ab-460)).
  Ein IOmcu vor 4.60 lehnt `ENABLE` 1 darauf mit BAD_VALUE ab, und das Panel fragt ihn
  nicht.
- Ab 4.61 bedient der IOmcu des rbmod-Carriers (Board 2) [BOARD](#board) (0x50), die Version
  des Carriers, die den GPIO jedes Programmierports bestimmt. Ein IOmcu vor 4.61 und jedes
  andere Board lehnen die Page mit BAD_PAGE ab; das Panel fragt sie nicht und nimmt einen
  Carrier von 4.48 bis 4.60 als V2.
- Ab 4.62 fragen BUSTEL_CTL (0x4C) und BUSTEL_DATA (0x4D) einen Telemetriesensor eines
  Modells an einem Programmierport ab und halten seinen Strom und seine Spannung
  ([Telemetriesensor an einem Programmierport](LinkTelemetry-de.md)). Der IOmcu der Boards 1
  und 2 meldet `LINK_CAP_BUSTEL` (Bit 12).
- Ab 4.63 hält SENSE-Register 7 das Front-End des INA228: Bit 0 bis 14 den Spannungsfaktor in
  0,001, Bit 15 die Stromrichtung ([die Page](#page-map)). BENCH-Flag-Bit 9 markiert einen
  Strom von -0,5A oder weniger.

Der IOmcu liest die Minor des Panels nicht. Ein älteres Panel schreibt keine Page, die es nicht kennt.

| Panel | IOmcu | Link und Schalten auf ARMED | SENSE (0x2B) und SERVO_SENSE (0x2C) |
| --- | --- | --- | --- |
| 4.7 | 4.7 | hoch, schaltet auf ARMED | bedient |
| 4.7 | 4.6 | hoch, schaltet auf ARMED | das Panel sendet an keine der beiden Pages; der IOmcu beantwortet beide mit BAD_PAGE. BENCH-Bits 5 und 6 lesen 0 |
| 4.6 | 4.7 | hoch, schaltet auf ARMED | das Panel liest und schreibt keine der beiden Pages und übergeht BENCH-Bits 5 und 6. Eine Konfiguration, die ein 4.7-Panel im Flash des IOmcu hinterlassen hat, bleibt in Kraft, und ihre zwei Pins bleiben den Ausgängen entzogen. Sobald der IOmcu einen INA228 liest, trägt BENCH dessen Spannung und Strom in denselben Skalen, und das Panel zählt Ladung und Energie selbst aus diesem Strom |

Der IOmcu dieses Builds bedient beide Pages, speichert die Konfiguration im
Flash und reserviert die zugehörigen Pins. Sein Core 1 liest die freigegebenen Bauteile im
1-ms-Takt, und Core 0 trägt ein, was Core 1 gelesen hat; die Nur-Lese-Register
lesen 0, bis Core 1 unter der geltenden Konfiguration gelesen hat, etwa 1ms
nach einer Änderung. Solange der INA228 antwortet, trägt BENCH seine
Spannung und seinen Strom (die Mittelwerte des letzten 50-ms-Fensters), ihr
Produkt als Leistung, die Spitzen des Laufs aus seinen 500-Hz-Messungen
sowie seine Ladung und Energie, mit Bits 5 und 6. An der Flanke zum Treiben
löscht er Bit 6 und die Register für Ladung und Energie im selben Durchlauf
und nicht erst bei seiner nächsten 50-Hz-Abtastung, sodass kein Lesen nach
dem Schalten auf ARMED die Summen des letzten Laufs trägt. Ein Lauf, der mit
antwortendem INA228 beginnt, behält ihn bis zu seinem Ende als Quelle von
BENCH. Bleibt die Antwort des INA228 aus, bleiben diese Felder leer; ein
Wechsel zur Telemetrie des ESC erfolgt nicht. Bei einer Messung der Bewegung ist der
Pegel vor dem Befehl der Mittelwert von CH1 über die 50ms vor der Flanke;
eine Messung, die per ARM ausgelöst wird, während der INA3221 CH1 nicht
liest, endet sofort als verloren und zählt in CAP_SEQ. Das Panel dieses Builds liest bei jedem Link-Aufbau die Register 0
bis 11 von SENSE, schreibt die Einstellung aus SETUP SENSORS Frame für
Frame, wo sie abweicht (`shared/bench/sense_link.c`, `test_sense_link`), und
liest die Identity-Page erneut, nachdem ein Schreiben angenommen ist. Über
SERVO_SENSE startet es keine Bewegungserfassung. SERVO_WIN (0x31) liest es an einem
IOmcu mit 4.11: [Der Fenster-Ring](#der-fenster-ring).

Die Page weist SDA und SCL ab, wenn sie kein Pin-Paar eines Blocks sind,
unabhängig von ENABLE; ein IOmcu von 0.15.0 oder älter nimmt sie mit
ENABLE 0 an und weist das danach freigegebene Bauteil ab. Das Format auf dem
Draht und die Protokoll-Minor sind dieselben. Ein Panel von 0.15.0 oder
älter, dessen zwei Pin-Einstellungen unabhängig sind, sieht die Abweisung bei
der Änderung statt bei der Freigabe: sein Alarm `Sensor-Pins GPIO 15/GPIO 17 abgelehnt. Prüfe SENSORS.`, einmal je Änderung und je Link-Aufbau,
und die Page behält die Pins, die sie hatte. Seine Pins auf −1 werden als
ENABLE 0 mit 0 für den Pin geschrieben und angenommen. Eine
Konfiguration im Flash des IOmcu, deren Pins kein Paar sind, wird
beim Start als Ganzes abgewiesen, und die Page beginnt mit ihren Vorgaben
ohne freigegebenes Bauteil; ein Panel schreibt beim Link-Aufbau, was
abweicht. Das Panel dieses Builds bietet nur Paare an.

TONE (0x2D) ist eine eigene Page, und 4.8 verschiebt sonst nichts:

| Panel | IOmcu | TONE (0x2D) |
| --- | --- | --- |
| 4.8 | 4.8 | bedient |
| 4.8 | 4.7 | der IOmcu beantwortet jedes Lesen und Schreiben der Page mit BAD_PAGE; ein Panel liest beim Link-up die Minor und sendet dorthin nichts |
| 4.7 | 4.8 | das Panel liest und schreibt die Page nicht. Ein Tap, der im Flash des IOmcu steht, startet beim Booten, läuft und wird nie gelesen; sein Pin bleibt den Ausgängen entzogen |

Die Page hat kein eigenes Capability-Bit. Aus der Minor erkennt das Panel,
ob die Page verfügbar ist; FLAGS meldet, ob der Phasenabgriff läuft.

Der IOmcu dieses Builds bedient die Page und speichert die Register 0 bis 6
im Flash (Speicher-Record Version 9, die Register des Taps ab Version 6; ein
Record der Version 3 bis 5 ergibt einen ausgeschalteten Phasenabgriff
mit seinen Standardwerten). Core 0 besitzt die
PIO-State-Machine (PIO: Programmable Input/Output) und ihren DMA-Kanal (DMA:
Direct Memory Access), Core 1 liest den Ring im 1-ms-Takt und lässt den
Detektor laufen, und Core 0 trägt die fertigen Beeps und den Status in die
Page ein. Die Page, der Ring-Leser, der Service und das PIO-Programm, in einem
taktgenauen Modell der State Machine ausgeführt, sind auf dem Host getestet
(`test_tone_page`, `test_edge_ring`, `test_tone_svc`, `test_tone_pio`).

Der Ausgangsencoder gehört zu SENSE, und 4.9 verschiebt sonst nichts: ENABLE
bekommt Bit 2, und die Page wächst von 26 auf 32 Register, 26 bis 30 neu und
31 reserviert.

| Panel | IOmcu | Der Encoder (SENSE Bit 2, Register 26 bis 31) |
| --- | --- | --- |
| 4.9 | 4.9 | bedient |
| 4.9 | 4.8 oder 4.7 | das Panel schreibt ENABLE Bit 2 nicht und liest von SENSE nur die Register 12 bis 25; mit dem Encoder in SETUP freigegeben meldet es `Dieser IOmcu kann den AS5600 noch nicht lesen. Aktualisiere ihn über UPDATES (ab 0.15.0).`, beim Link-up und wenn der Encoder freigegeben wird, während der IOmcu antwortet. Die Page eines 4.8-IOmcu hat 26 Register und weist ein Lesen darüber hinaus ab |
| 4.9 | 4.6 oder älter | an SENSE wird nichts gesendet; dieselbe Meldung |
| 4.8 oder 4.7 | 4.9 | das Panel schreibt Bit 2 nie und liest die Register 26 bis 31 nie. Ein Encoder, den ein 4.9-Panel im Flash des IOmcu hinterlassen hat, bleibt freigegeben und wird gelesen; seine zwei Pins bleiben den Ausgängen entzogen |

Der Encoder ist ein AS5600 von ams OSRAM auf der Ausgangswelle des Servos, an
seiner festen Adresse 0x36 auf dem Bus, den SENSE schon betreibt, standardmäßig
GPIO 16 und GPIO 17. Auf der Page ist nur sein Freigabe-Bit einstellbar:
Pins und die 400kHz werden vom Bus vorgegeben. Jedes Register wird in einer
eigenen Transaktion gelesen, da RAW ANGLE und MAGNITUDE Register sind, die das
Bauteil besonders behandelt: der Adresszeiger läuft nicht über sie hinaus,
und ein Lesen, das von STATUS oder AGC her durch das Weiterzählen dort
ankommt, wird nicht vorausgesetzt. Der IOmcu liest STATUS (1 Byte) und
RAW ANGLE (2 Byte) in jedem zweiten 1-ms-Takt, 500Hz, in den Takten ohne
Rotationseintrag: 217,5µs Buszeit bei 400kHz. In einem von 25 dieser Plätze
liest er stattdessen RAW ANGLE, AGC (1 Byte) und MAGNITUDE (2 Byte):
337,5µs. Das sind 500 Winkellesungen je Sekunde im Abstand von 2ms, 480
STATUS-Lesungen und 20 Lesungen von AGC und MAGNITUDE. Eine Transaktion von N
Byte dauert 9 × (3 + N) + 3 Takte; die Zeit des Controllers zwischen den
Transaktionen ist nicht gezählt und nicht gemessen. Ein ungerader Takt umfasst
CH1 des INA3221, einen weiteren Kanal des INA3221, den Platz des INA228
und den Encoder: 600µs, 720µs in einem Platz mit MAGNITUDE. Ein gerader Takt
bleibt unter 690µs. Der Encoder fügt der Buszeit einer Sekunde 11,1%
hinzu: mit allen drei Kanälen des INA3221 und dem INA228 43,4% ohne ihn
und 54,5% mit ihm.

| Register | Name | Liest |
| ---: | --- | --- |
| 26 | `AS5600_FLAGS` | Bit 0 antwortet an 0x36 mit einem STATUS, den ein AS5600 geben kann; Bit 1 STATUS MD (Magnet erkannt); Bit 2 ML (Feld zu schwach); Bit 3 MH (Feld zu stark); Bit 4 an 0x36 antwortet etwas mit ML und MH zugleich, was kein AS5600 gibt, und wird nicht benutzt; Bit 5 der Winkel und die Bits 1 bis 3 enthalten einen Messwert dieser Konfiguration. Bits 1 bis 3 lesen 0, solange Bit 0 es tut. `AS5600_ANGLE` ist nur eine Position, solange die Bits 0, 1 und 5 alle gesetzt sind |
| 27 | `AS5600_ANGLE` | RAW ANGLE, 0 bis 4095 für eine Umdrehung (360 / 4096 = 0,0879 Grad je Schritt), zuletzt gelesen und ohne Mitte; 0 bis zum ersten Lesen |
| 28 | `AS5600_MAGNITUDE` | die CORDIC-Magnitude (CORDIC: Coordinate Rotation Digital Computer), 12 Bit, mit 20Hz gelesen; 0 bis zum ersten Lesen |
| 29 | `AS5600_SAMPLES` | Winkellesungen modulo 65536: zwei Lesungen der Page mit demselben Zählerstand sind eine Messung |
| 30 | `AS5600_STILL_MS` | wie lange der Winkel innerhalb von 12 Schritten (1,05 Grad) eines Ankers geblieben ist, in ms, bei 65535 gesättigt; 0 ohne Messung und solange MD nicht gesetzt ist |
| 31 | `RESETS` | seit 4.11, und nicht vom Encoder: die Strommonitore, die zurückgesetzt gefunden wurden, der INA228 im Low-Byte und der INA3221 im High-Byte, je modulo 256, seit die geltende Konfiguration angenommen wurde. [Der Fenster-Ring](#der-fenster-ring) nennt die Regel. Ein IOmcu mit 4.10 oder älter liest 0 |

Der Anker ist der Winkel der letzten Messung, die mehr als 12 Schritte vom
vorigen Anker lag, auf dem Kreis über den Sprung von 4095 auf 0 gerechnet. Eine
Bewegung, die zur Zeit t_ende endet und zur Zeit t_lesen gelesen wird, zeigt
`AS5600_STILL_MS` = t_lesen - t_ende auf das 2-ms-Messintervall genau, das
Panel misst das Ende einer Bewegung also in der Auflösung des IOmcu,
unabhängig von seiner eigenen Abfragerate. Das Panel fügt den Zeitfehler
zwischen dem Lesen im IOmcu und dem Eintreffen der Antwort hinzu. Dieser
Fehler ist nicht gemessen. Fällt das Bauteil aus oder gilt eine neue Konfiguration, werden
der Anker und die Register 26 bis 31 gelöscht.

Die Magnetbits sind STATUS (0x0B) Bit 5 MD, Bit 4 ML und Bit 3 MH. Das
Datenblatt (ams AS5600 DS000365 v1-06) sagt zu nicht gesetztem MD: "If the
measured magnet field strength goes below the minimum specified level
(Bz_ERROR), the output is driven low [...] and the MD bit in the STATUS
register is 0", mit Bz_ERROR bei 8 mT. Der Zählerstand ist dann kein gültiger Positionswert: eine Messung ohne MD löscht den Anker, `AS5600_STILL_MS` liest 0, und das Panel gibt diesen Winkel weder an SERVO noch an SENSOR-MITTE oder
einen Lauf weiter. ML und MH sind "AGC maximum gain
overflow, magnet too weak" und "AGC minimum gain overflow, magnet too
strong"; das Datenblatt nennt keine Wirkung auf den Winkel und spezifiziert
sein Rauschen nur für 30 bis 90 mT. Mit gesetztem MD wird der Zählerstand
unabhängig von ML und MH verwendet; das Panel zeigt diese beiden Flags an. Ein
Slot, der MAGNITUDE liest, liest kein STATUS und richtet sich nach dem 2ms
davor gelesenen.

Die STATUS-Bits 7, 6, 2, 1 und 0 sind in der Registerübersicht des
Datenblatts leer, und deren Anmerkung sagt: "Blank fields may contain
factory settings". Diese Bits werden ausmaskiert und nicht ausgewertet. Das
Bauteil hat kein Identitätsregister. Die Erkennung behandelt ein Gerät an
0x36 als AS5600, außer wenn STATUS zugleich ML und MH meldet. Das würde eine
Verstärkung an beiden Enden ihres Bereichs bedeuten: möglich bei einer
Antwort von 0xFF, nicht bei einem AS5600. Diese Ausnahme folgt aus der Bedeutung der beiden Bits; das
Datenblatt nennt sie nicht.

STATUS und RAW ANGLE sind für
die Fehlerzählung eine Messung: ein fehlschlagendes Lesen von RAW ANGLE zählt
als Fehler, auch wenn das STATUS-Lesen davor geantwortet hat; 3 Messungen in
Folge mit fehlschlagendem RAW-ANGLE-Lesen nehmen das Bauteil offline (3
fehlgeschlagene Transaktionen in Folge, wie bei den INA-Bauteilen). Das Panel liest die Register 12
bis 31 alle 40ms, solange der Encoder auf der Page freigegeben ist. Die
Register 26 bis 31 sind nur lesbar; ein Schreiben wird mit READ_ONLY abgewiesen.

### Ein belegter Pin am Phasenabgriff

Die TONE-Page kann einen ersten Frame (Register 0 bis 3) aus zwei
Arten von Gründen abweisen. BAD_VALUE bedeutet, dass der Frame auch nach
einer Änderung anderer Konfigurationen ungültig bleibt: ein Wert außerhalb seines Bereichs, ein
Tonbereich, den der Detektor ablehnt, ein GPIO hinter der Bank, von der
Platine reserviert oder ein ADC-Pin, oder, mit gesetztem ENABLE, ein
IOmcu, dessen Core 1 beim Booten nicht gestartet ist und der bis zu
einem Neustart keine Erfassung ausführt. BUSY (seit 4.17) bedeutet, dass ein
Ausgang, SENSE, SUPPLY oder ein Programmierport den Pin belegt oder dass
der IOmcu die Erfassung vorerst nicht starten kann. Derselbe Frame wird
angenommen, sobald dieser Pin oder diese State-Machine frei ist.

Das Panel (`shared/bench/tone_link.c`) meldet einen abgewiesenen ersten
Frame einmal im Band. Einen mit BUSY abgewiesenen Frame bietet es alle 5s
erneut an (`TONE_LINK_RETRY_MS`), mit jeweils einem Schreibzugriff, und einen mit BAD_VALUE
abgewiesenen schreibt es erst wieder, wenn sich die Konfiguration unter
SETUP SENSORS ändert oder der Link wieder hochkommt.

| Panel | IOmcu | Ein abgewiesener erster Frame |
| --- | --- | --- |
| 4.17 | 4.17 | BUSY: alle 5s erneut angeboten. BAD_VALUE: nach der nächsten Änderung der Konfiguration oder dem Link-up erneut geschrieben |
| 4.17 | 4.16 oder älter | der IOmcu sagt für beides BAD_VALUE. Das Panel bietet den Frame alle 5s erneut an, wenn sein Tonbereich und seine Lücke solche sind, die die Page nimmt (der höchste Ton über dem tiefsten, die Lücke mindestens eine Periode des tiefsten Tons), sonst nicht. Ein Frame, der für einen GPIO hinter der Bank, einen reservierten oder einen ADC-Pin abgewiesen wurde, geht dann alle 5s hinaus und wird jedes Mal abgewiesen |
| 4.16 oder älter | 4.17 | das Panel nimmt BUSY als Abweisung und bietet den ersten Frame alle 5s erneut an, wie bei BAD_VALUE |

`test_tone_page` prüft jeden Grund gegen seinen Code und `test_link_pages`
den Code durch den Dispatcher. `test_tone_link` prüft einen belegten Pin,
der von einer 4.17- und einer 4.16-Page angenommen wird, sobald er frei ist,
ein BAD_VALUE einer 4.16-Page, das in 15s dreimal angeboten wird und nicht
öfter, und ein BAD_VALUE, das in 15s nicht erneut geschrieben wird: von
einer 4.17-Page für einen Pin der Platine und von beiden Pages für Töne,
die nicht gültig sind.

### Eine Bindung als Ganzes

BIND_CFG (0x2E), BIND_OUT (0x2F) und BIND (0x30) kommen mit 4.10 hinzu; 4.10
verschiebt keine bestehenden Pages oder Register. Eine Bindung besteht aus
CHAN_CFG und OUTPUTS mit je 32 Registern, zusammen 16 Frames. Direkte
Schreibzugriffe gelten Frame für Frame. Eine unterbrochene Folge hinterlässt
deshalb eine Mischung aus alter und neuer Bindung. Die drei zusätzlichen
Pages ermöglichen die Übernahme als einen Schritt:

| Page | Register | Regeln |
| --- | --- | --- |
| BIND_CFG | 32, wie CHAN_CFG | eine CHAN_CFG-Page, die nicht gilt. Ein Frame wird nach den Wertregeln von CHAN_CFG geprüft (Rolle 0 oder 1, Slew 0 bis 3000, Endpunkte 400 bis 2500µs) und bei einem Verstoß mit BAD_VALUE abgelehnt, ohne etwas zu speichern. Kein Ausgang ändert sich |
| BIND_OUT | 32, wie OUTPUTS | eine OUTPUTS-Page, die nicht gilt. Ein Frame wird nach den Wertregeln von OUTPUTS geprüft (ein Treiber 0 bis 5, eine Pin-Nummer bis 63) und bei einem Verstoß mit BAD_VALUE abgelehnt. Kein Ausgang ändert sich |
| BIND | 2: `COMMIT`, `WHY`; 3 ab 4.41 mit `COMMIT_ALL` | ein Schreiben von `COMMIT` trägt die CRC (Cyclic Redundancy Check) der 64 vorbereiteten Register. `COMMIT` liest die CRC dessen, was vorbereitet ist. `WHY` (ab 4.38) liest die Ursache des letzten abgelehnten Schreibens einer Zuordnung, nummeriert in der [Page Map](#page-map). `COMMIT_ALL` (ab 4.41) übernimmt auch die _HI-Pages: [Slots und Kanäle 9 bis 16](#slots-und-kanäle-9-bis-16) |

Die CRC ist CRC-16/CCITT-FALSE: Polynom 0x1021, Startwert 0xFFFF, keine
Spiegelung, kein abschließendes XOR, über die 32 Register von BIND_CFG und
dann die 32 von BIND_OUT, jedes als Low-Byte und dann High-Byte, 128 Bytes.

Ein Schreiben von `COMMIT`:

1. wird mit BAD_VALUE abgelehnt, wenn sein Wert nicht die CRC dessen ist, was
   der IOmcu vorbereitet hält. Nichts ändert sich. Ein Frame, der nicht
   ankam, oder ein IOmcu, der seit dem Vorbereiten neu gestartet ist,
   endet hier;
2. beurteilt die vorbereitete CHAN_CFG-Page nach jeder Regel eines
   CHAN_CFG-Schreibens und setzt sie in Kraft, oder lehnt mit BAD_VALUE ab
   und ändert nichts;
3. beurteilt die vorbereitete OUTPUTS-Page nach jeder Regel eines
   OUTPUTS-Schreibens — ARMED, die Pins des Netzteils, des Sensorbusses und
   des Phasenabgriffs, die SERVO-Rate, was das Silizium bindet — und setzt
   sie in Kraft, oder lehnt mit BAD_VALUE ab und setzt die CHAN_CFG-Page von
   vor dem Commit zurück, und mit ihr Rolle, Kommando und Ausgang jedes
   Kanals, wie sie waren;
4. wird bestätigt, und die Bindung wird einmal gespeichert.

Nach dem Ende der Folge enthalten also beide geltenden Pages die alte
Bindung oder beide die neue. Ein Commit, dessen Bestätigung verloren geht,
wurde übernommen: der Host liest die Pages, um es zu erfahren.

Die vorbereiteten Pages werden beim Start aus den geltenden Pages
übernommen. Sie werden nicht im Flash gespeichert und bei Link-Stille nicht
gelöscht; die CRC bindet
einen Commit an die Frames, die ein Host gesendet hat. CHAN_CFG und OUTPUTS
bleiben Eintrag für Eintrag beschreibbar und gelten mit jeder Bestätigung:
so schreibt der SERVO-Bildschirm den Bereich eines Kanals und das Panel die
Endpunkte des Throttle.

| Panel | IOmcu | Eine auf OUTPUTS geänderte Bindung |
| --- | --- | --- |
| 4.10 | 4.10 | vorbereitet und übernommen: SERVO `FRAME_HZ` = 0, 8 Frames an BIND_CFG, 8 an BIND_OUT, `COMMIT`, dann OUTPUTS und CHAN_CFG zurückgelesen. 20 Austausche |
| 4.10 | 4.9 oder älter | das Panel liest die Minor beim Link-up und sendet nichts an die drei Pages. SERVO `FRAME_HZ` = 0 (ab 4.1), 8 Frames an CHAN_CFG, 8 an OUTPUTS, jeder ein eigener bestätigter Austausch und mit der Bestätigung in Kraft, dann beide Pages zurückgelesen. 19 Austausche. Ein mittendrin verlorener Frame lässt die Einträge davor in Kraft; das Panel zeigt die Pages dann, wie sie sich lesen, und schreibt nichts darüber außer einer Bindung ohne Pin |
| 4.9 oder älter | 4.10 | das Panel schreibt die drei Pages nie. Es schreibt CHAN_CFG und OUTPUTS als 8 Frames direkt hintereinander in je einem Austausch, wie zwischen zwei älteren Builds |
| ein anderer Host | 4.10 | ein `COMMIT`, der nicht die CRC der vorbereiteten Pages nennt, wird mit BAD_VALUE abgelehnt; BIND_CFG und BIND_OUT werden Frame für Frame abgelehnt wie oben |

Bei Schreibzugriffen über mehr als einen Frame sendet das Panel pro
Austausch einen Frame mit bis zu 4 Registern. Es wartet auf dessen
Bestätigung, bevor es den nächsten sendet (`link_write_acked()` in `shared/link/link_port.c`). Der
XL2515 hält 2 empfangene Frames, und der IOmcu liest ihn aus seiner
Hauptschleife; da nur ein Anfrage-Frame gleichzeitig unterwegs ist, verzögert ein
verspäteter Durchlauf diesen Frame, ohne ihn durch einen vollen Puffer zu verlieren.
Dasselbe Schreiben als 8 Frames direkt hintereinander verliert 6 davon an
einen Durchlauf von 20ms (`test_bind_link`).

Die Kosten einer Änderung bei einem Panel mit 4.9 oder älter und bei dem Panel dieses Builds mit einem IOmcu mit 4.10:

| | Panel mit 4.9 oder älter | Dieser Build, IOmcu mit 4.10 |
| --- | ---: | ---: |
| Austausche | 5 | 20 |
| Anfrage-Frames | 19 | 20 |
| Antwort-Frames | 33 | 34 |
| Anfrage-Frames gleichzeitig auf dem Bus, höchstens | 8 | 1 |
| CHAN_CFG und OUTPUTS auf die Ausgänge angewendet | 16-mal, einmal je Frame | je einmal, beim Commit |
| Speicheranforderungen an den Flash-Speicher | 16 | 1 |

54 Frames zu etwa 130µs sind in beiden 7ms Buszeit. Ein Austausch fügt den
Schleifendurchlauf des IOmcu und das Aufwachen der Panel-Task hinzu:
[Den Link in Betrieb nehmen](Bringup-de.md) gibt für die Laufzeit eines
Austauschs 334 bis 1400µs aus, das legt die 20 zwischen 7 und 28ms; die
Folge selbst ist auf Hardware nicht gemessen. Die Control-Task des Panels
läuft alle 5ms und sendet die Folge aus einem Durchlauf, dieser Durchlauf
dauert also 2 bis 6 Perioden; die Sicherheitsschleife — die 20-ms-Flanken des
Heartbeats, STOP — läuft darin, zwischen zwei Frames einer Page, sobald 5ms
seit ihrem letzten Lauf vergangen sind, und in allen 5ms, die auf eine
Antwort gewartet wird. Der 50-ms-Poll mit
seinem Schreiben von ARM und THROTTLE verspätet sich um dieselbe Zeit; eine
Änderung wird bei einem Prüfstand in ARMED abgelehnt, kein Prüfstand in ARMED
wartet also darauf. Die 200-ms-Stillegrenze des IOmcu zählt ab der
letzten Anfrage, die er gehört hat, und jeder Austausch der Folge ist eine:
die Folge erreicht diese Stillegrenze unabhängig von ihrer Gesamtdauer nicht,
und ein einzelner Frame, den der IOmcu 200ms lang nicht annimmt, setzt
`FEHLER 01` wie jede Anfrage. An einem IOmcu ab 4.37 wird ein Frame, dessen
Antwort verloren geht, nach 50ms ein zweites Mal gesendet, und die Folge
läuft weiter ([Eine verlorene Antwort](#eine-verlorene-antwort)). Ein Frame,
der zweimal verloren geht oder an einem älteren IOmcu verloren geht,
beendet die Folge nach den 1000ms seines eigenen Austauschs, der Link wird
abgebaut, und die geltende Bindung bleibt unverändert.

`shared/outputs/out_stage.c` ist die Hälfte des IOmcu und
`shared/outputs/bind_link.c` die des Panels, unter `test_bind_link`: die
Folge durch ein Modell des 2-Frame-Puffers mit einem tauben Fenster von
20ms, geöffnet alle 125µs, ein verlorener Frame an jeder der 18 Stellen,
die Timeouts über den Überlauf bei 2^32ms.

### Slots und Kanäle 9 bis 16

Ab 4.41 hat die Bank des IOmcu 16 Slots und 16 Kanäle. Jede Ausgangs-Page
hat eine zweite Page mit demselben Aufbau für die zweiten acht:

| Page | Erste acht | Zweite acht (4.41) |
| --- | --- | --- |
| Kommandos | CHANNELS (0x13), Kanäle 1 bis 8 | CHANNELS_HI (0x3C), Kanäle 9 bis 16 |
| Kanal-Einstellung | CHAN_CFG (0x23), 4 Register je Kanal | CHAN_CFG_HI (0x3D) |
| Slots | OUTPUTS (0x22), 4 Register je Slot | OUTPUTS_HI (0x3E), Slots 9 bis 16 |
| Vorbereitete Einstellung | BIND_CFG (0x2E) | BIND_CFG_HI (0x3F) |
| Vorbereitete Slots | BIND_OUT (0x2F) | BIND_OUT_HI (0x40) |

Register r einer _HI-Page ist Register r ihrer ersten Page für Kanal
r + 9 (CHANNELS_HI), Kanal r / 4 + 9 (CHAN_CFG_HI) oder Slot r / 4 + 9
(OUTPUTS_HI). Der Kanal des Bench-Throttles und die Kanäle der
Programmierports liegen in der Bank des IOmcu hinter Kanal 16 und auf
keiner Page.

Regeln:

- Ein Fenster über das Ende einer Page hinaus wird mit BAD_RANGE
  abgelehnt: ein Schreiben der Kanäle 8 und 9 sind zwei Frames, einer an
  jede Page.
- Ein Slot auf jeder der beiden Pages gibt jede Folge der Kanäle 1 bis 16
  aus. Ein RANGE, dessen erster Kanal und Anzahl über Kanal 16
  hinausreichen, wird mit BAD_VALUE abgelehnt, auf OUTPUTS, OUTPUTS_HI,
  BIND_OUT und BIND_OUT_HI gleich.
- Ein Schreiben an eine der beiden Pages wird mit der anderen Page in
  Kraft beurteilt: ein Pin oder ein Kanal, den schon ein Slot der anderen
  Page hat, wird abgelehnt, ebenso nach jeder Regel aus
  [Eine Bindung als Ganzes](#eine-bindung-als-ganzes), ARMED eingeschlossen.
- BIND-Register 2, `COMMIT_ALL`, nimmt die CRC-16/CCITT-FALSE der vier
  vorbereiteten Pages, 128 Register in der Reihenfolge BIND_CFG, BIND_OUT,
  BIND_CFG_HI, BIND_OUT_HI, das niedrige Byte zuerst. Es beurteilt alle vier
  nach den Regeln von `COMMIT` und setzt alle vier in Kraft oder keine.
  `COMMIT` nimmt nur BIND_CFG und BIND_OUT und lässt CHAN_CFG_HI und
  OUTPUTS_HI, wie sie in Kraft sind; was BIND_CFG_HI und BIND_OUT_HI halten,
  wird nicht übernommen.
- WATCH von SENSE_MAP nennt die Ausgangskanäle 9 bis 16 als 0x40 bis
  0x47. 0x09 bis 0x0F bleiben frei, weil 0x10 Programmierport 1 ist.

| Panel | IOmcu | Eine geschriebene Bindung |
| --- | --- | --- |
| 4.41 | 4.41 | SERVO `FRAME_HZ` = 0, je 8 Frames an BIND_CFG, BIND_OUT, BIND_CFG_HI und BIND_OUT_HI, `COMMIT_ALL`: 34 Austausche. Zurückgelesen als OUTPUTS, CHAN_CFG, OUTPUTS_HI und CHAN_CFG_HI |
| 4.41 | 4.40 oder älter | wie zwischen zwei Builds mit 4.40: 18 Austausche an einen IOmcu ab 4.10. Eine Bindung mit einem gebundenen Slot von 9 bis 16 oder mit einem Slot, dessen Kanalfolge über Kanal 8 hinausreicht, lehnt das Panel ab, bevor etwas gesendet ist: Kanal 8 der Bank dieses IOmcu ist sein Bench-Throttle, 9 bis 12 sind seine Programmierports. Das Lesen fragt nur nach den ersten zwei Pages |
| 4.40 oder älter | 4.41 | das Panel schreibt BIND_CFG und BIND_OUT und `COMMIT`: die Slots 9 bis 16 und die Kanäle 9 bis 16 bleiben, wie sie in Kraft sind |

Das Bindungsmodell des Panels hält die Slots 1 bis 8 für die Boards, die
es heute gibt. Es sendet die Slots 9 bis 16 ungebunden und die Kanäle 9
bis 16, wie CHAN_CFG_HI startet: Ruderflächen mit 1000 bis 2000µs. Ein
Lesen von einem IOmcu ab 4.41 mit einem gebundenen Slot von 9 bis 16 sind
Pages, die keine Bindung beschreibt (`PINBELEGUNG DEFEKT: LÖSCHE SIE AUF OUTPUTS, DANN NEU`): das Panel zeigt sie und schreibt nichts darüber außer einer
Bindung ohne Pin, die `COMMIT_ALL` in allen 16 Slots löscht.

Der Ausgangsspeicher hält beide Hälften in Speichersatz-Version 9, 436
Bytes in seinem 512-Byte-Slot
(`shared/outputs/include/out_store_rec.h`). Ein Satz der Version 8 oder
älter liest sich ohne Slot hinter Slot 8 und mit den Kanälen 9 bis 16,
wie CHAN_CFG_HI startet; das erste Speichern schreibt Version 9. Ein
Slot eines solchen Satzes, dessen Folge über Kanal 8 hinausreicht,
startet ungebunden: unter 4.40 waren seine Kanäle der Bench-Throttle des
IOmcu (Kanal 9, von 1 gezählt), seine Programmierports oder ein Kanal
keiner Page. Eine am Panel erstellte Bindung hält keinen solchen Slot:
ein Motor liegt auf einem der Kanäle 1 bis 8 mit der Rolle THROTTLE und
behält Slot, Rolle und Throttle-Befehl. Ein Slot eines beliebigen
Satzes, dessen Folge über Kanal 16 hinausreicht, startet ebenfalls
ungebunden, und die Bank richtet keinen solchen Slot ein, wie auch immer
eine Page ihn hält: die Kanäle 17 bis 21 der Bank gehören dem
Bench-Throttle und den Programmierports. Ein Image älter als 4.41 liest
keinen Satz der Version 9: es startet aus einem Ein-Page-Satz der
Version 7 oder älter, wenn der Flash noch einen hält, und sonst mit
leerem Speicher.

`test_out16` prüft die Page-Regeln an den Kanälen 8 und 9 und an 16 und
17, die Bindung über beide Hälften, ein Panel mit 4.40 gegen einen IOmcu
mit 4.41 und umgekehrt; `test_outstore` liest einen Satz der Version 8
zurück und speichert ihn als Version 9.

### Ein Speichern, das scheitert

Der IOmcu liest jeden Sektor, den er für ein Speichern löscht, und jeden
Satz, den er programmiert, zurück und vergleicht die Bytes
(`shared/outputs/include/out_store_verify.h`). Ein Speichern hat 3 Versuche,
jeden in einem eigenen Durchlauf, während nichts angesteuert wird. Ein
Sektor, der nach dem Löschen nicht ganz 0xFF ist, und ein Satz, der vom
Geschriebenen abweicht, verbrauchen je einen; ein falscher Satz wird
übersprungen, der nächste Versuch nimmt den nächsten Slot. Nach dem dritten:

- setzt der IOmcu Fault-Bit 6 (`STORE_OFF`), und das Alarmband des Panels
  zeigt `Der IOmcu kann nicht speichern, ein Neustart verwirft alles. Starte ihn neu, dann SPEICHERN.`
- bleibt die laufende Bindung aus dem RAM in Kraft und der zuvor
  gespeicherte Satz der gültige im Flash: Ein Neustart bringt diesen zurück;
- bleibt eine Verdrahtung des PD mini, die nicht im Flash steht, unverbunden
  und ihr ON wird mit NOT_ARMED abgelehnt, weil ein neu gestarteter IOmcu
  das Modul zum Ausschalten nicht fände. Das gilt nach einem gescheiterten
  Speichern und ebenso, wenn der Speicher für diesen Start abgeschaltet ist.
  Eine Verdrahtung, die im Flash steht, bleibt nutzbar.

Das nächste Speichern beginnt mit 3 neuen Versuchen im Abstand von
mindestens 500ms. Solange es läuft, ist das Bit gelöscht; scheitert es,
frühestens nach 1400ms, ist das Bit wieder gesetzt. So erscheint der Alarm
nach jedem gescheiterten Speichern. Die Rückkehr zu der Konfiguration, die
im Flash steht, löscht das Bit ohne Schreiben.

SPEICHERN auf SETUP wird angeboten, solange das Bit gesetzt ist. Ein Druck,
und jedes Schreiben der Einstellungen des Panels, schreibt die Verdrahtung
von SUPPLY noch einmal so in den IOmcu, wie die Page sie hält, sobald ihr
Ausgang aus ist. Solange ein Speichern gescheitert ist, fordert ein
Schreiben auf die Verdrahtung von SUPPLY, auf SENSE, SENSE_MAP, SENSE_LIMIT
oder PROG auch mit gleichem Inhalt ein Speichern an. Ein Speichern enthält
die ganze Konfiguration des IOmcu. Ist der Speicher für diesen Start
abgeschaltet, hilft nur ein Neustart des IOmcu.

Ein Sektor ohne benötigten Inhalt wird vor dem Speichern gelöscht, das ihn
braucht. Liest er sich danach nicht als gelöscht, wird er erst nach einem
guten Speichern erneut gelöscht.

`test_out_store_run` prüft den Ablauf aus Laden, Speichern und Löschen,
`test_out_store_verify` das Zurücklesen, beide auf einem nachgebildeten
Flash. Wie oft ein Speichern auf dem Flash des Moduls scheitert,
ist nicht gemessen.

### Lesen von höchstens 16 Registern

Die Frames einer Antwort kommen direkt hintereinander, und der TWAI-Controller
des Panels hält sie in seinem Empfangs-FIFO nur, bis sein Interrupt sie in die
Warteschlange des Treibers mit 16 Plätzen bringt. Der Interrupt läuft auf Kern 0
auf Level 1 und nicht aus dem IRAM; ein kritischer Abschnitt, ein Flash-Schreiben
mit abgeschaltetem Cache oder der Interrupt einer höher priorisierten Aufgabe
auf diesem Kern hält ihn an. Deshalb fragt ein Lesen höchstens 16 Register ab,
4 Frames (`LINK_READ_REGS_MAX`, `link_read_split()` in
`shared/link/link_port.c`). Der FIFO wird mit 64 Byte angenommen, der Größe
beim Controller der ESP32-Familie: 4 Frames zu 13 Byte lassen 12 Byte frei, ein
5. Frame passte nicht. ESP-IDF v6.1 nennt die FIFO-Größe des ESP32-P4 nicht;
seine Registerbeschreibung nennt einen 7-Bit-Nachrichtenzähler, aber keine FIFO-Größe.

Ein größerer Lesezugriff besteht aus zwei Austauschen. Der erste ist ein READ von 16
Registern. Der IOmcu liest dieses Fenster und bis zu 16 Register danach in
einem Aufruf der Page, beantwortet die 16 und behält den Rest. Der zweite ist
ein READ_HELD (Op 6) des Rests, aus dieser Kopie beantwortet. Beide Teile
geben damit den Zustand beim ersten Austausch wieder. Auch bei einer Page,
die sich mit jedem Messwert ändert, bleibt der gelesene Zustand konsistent. Die Kopie bedient ein READ_HELD für dieselbe Page und denselben Offset.
Das nächste READ von 16 Registern auf irgendeiner Page ersetzt sie. Ein
READ_HELD, für das nichts behalten ist, bekommt ein NACK `BUSY`, eines für
mehr Register als behalten ein NACK `BAD_RANGE`. Nach einem abgelehnten READ_HELD
liest das Panel die Page in einem einzigen größeren Zugriff, der ebenfalls
einen zusammenhängenden Zustand liefert.
Ein IOmcu vor 4.35 bekommt immer das eine breite Lesen, und seine Antwort von
bis zu 9 Frames kann den FIFO überlaufen lassen.

| Lesen | Register | Austausche | Frames, Anfragen und Antworten | Als ein Lesen: Austausche, Frames |
| --- | ---: | ---: | ---: | ---: |
| PROG, alle 500ms | 28 | 2 | 9 | 1, 8 |
| ESC_WIRE-Status, alle 500ms frei und 100ms gehalten | 21 | 2 | 8 | 1, 7 |
| SUPPLY, ab 4.4 | 18 | 2 | 7 | 1, 6 |
| SERVO_WIN | 28 | 2 | 9 | 1, 8 |
| Ein Lesen von 32: SENSE_WIN_A, SENSE_WIN_B, KST, HITEC, SENSE_MAP, ESC_DATA, CATALOGUE, PADS, CHAN_CFG, OUTPUTS, ART_DATA | 32 | 2 | 10 | 1, 9 |

### Der Fenster-Ring

SERVO_WIN (0x31) ist neu in 4.11. 4.11 gibt außerdem Register 31 von SENSE
eine Bedeutung, `RESETS`, und macht `CAP_HOLD_MA` von SERVO_SENSE zu einem
vorzeichenbehafteten Register. Keine Page und kein Register wird verschoben.

SERVO_SENSE zeigt für jeden Kanal nur das letzte 50-ms-Fenster.
Ein Host, dessen Lesezugriffe mehr als 50ms auseinanderliegen, verpasst dort
ein Fenster. SERVO_WIN hält die letzten 4 vollständigen Fenster von INA3221
CH1, dem Servo im Test, 200ms. Ein Host, der jede Fensternummer einmal
verarbeitet, verpasst keines, solange zwei seiner Lesezugriffe höchstens 200ms
auseinanderliegen. Ein Lesen löscht keine Fenster. Geht eine Antwort
auf dem Link verloren, bleiben die Fenster deshalb verfügbar. Die Page ist nur lesbar: jedes Schreiben wird
mit READ_ONLY abgewiesen.

| Register | Name | Liest |
| ---: | --- | --- |
| 0 | `WINDOW` | die Nummer des neuesten vollständigen Fensters, modulo 65536: die Nummer, die Register 12 von SERVO_SENSE zeigt |
| 1 | `FLAGS` | Bit 0 unter der geltenden Konfiguration hat sich ein Fenster geschlossen, `WINDOW` ist also eine Nummer; Bit 7 das Bit 7 von Register 13 von SERVO_SENSE, eine Messung der Bewegung lag an einem Ende des Bereichs |
| 2 | `CAP_STATE` | Register 18 von SERVO_SENSE, wie es in diesem Moment liest |
| 3 | `CAP_SEQ` | Register 19 von SERVO_SENSE |
| 4 + 6 k | `MEAN_MA` | Eintrag k, 0 bis 3, ist Fensternummer `WINDOW` - k modulo 65536: der mittlere Strom in mA, vorzeichenbehaftet |
| 5 + 6 k | `MAX_MA` | die höchste Strommessung in mA, vorzeichenbehaftet |
| 6 + 6 k | `MIN_MA` | die niedrigste Strommessung in mA, vorzeichenbehaftet |
| 7 + 6 k | `MEAN_MV` | die mittlere Busspannung in mV, auf der Lastseite des Shunts |
| 8 + 6 k | `MIN_MV` | die niedrigste Messung der Busspannung in mV |
| 9 + 6 k | `E_FLAGS` | Bit 15 mit dieser Nummer hat sich ein Fenster geschlossen; Bit 8 es enthält Strommessungen; Bit 9 es enthält Spannungsmessungen; Bit 10 eine Strommessung lag am oberen Ende des Bereichs, 163,8mV über dem Shunt; Bit 11 eine am unteren; Bits 0 bis 7 die Zahl der Strommessungen an einem Ende, bei 255 gehalten |

Die Page hat 28 Register. Register 0 bis 15 sind der Kopf und die zwei
neuesten Fenster: eine Anfrage und vier Daten-Frames, wie ein Lesen von
BENCH. Ströme sind auf das mA gerundet und auf -32767 bis 32767 begrenzt,
Spannungen auf 0 bis 65535mV. Der IOmcu liest den Strom von CH1 alle
1ms und seine Busspannung alle 24ms: ein Fenster enthält bis zu 50
Strommessungen und 2 oder 3 Spannungsmessungen.

Ein Eintrag mit gelöschtem Bit 15 liest in allen sechs Registern 0. Für seine
Nummer wurde kein Fenster abgeschlossen: der 1-ms-Takt des IOmcu lief 50ms
oder mehr zu spät und keine Messung fiel in dieses Fenster, oder die Nummer
liegt vor dem ersten Fenster der Konfiguration. Ein Eintrag mit gesetztem
Bit 15 und gelöschten Bits 8 und 9 hat sich ohne Messung geschlossen: der
INA3221 war nicht online.

Eine Strommessung am Ende des Messbereichs geht mit diesem Grenzwert
in den Eintrag ein: 4095 Schritte von 40µV über
dem Shunt oben und 4096 unten, 1,638A und -1,6384A am 0,1-Ω-Shunt. Sie geht
mit diesem Wert in den Mittelwert, den höchsten und den niedrigsten Wert
ein, und die Bits 0 bis 7 zählen sie. Der Strom war betragsmäßig mindestens so groß; um
wie viel größer, ist nicht bekannt. Die Register 0 bis 11 von SERVO_SENSE
lassen eine solche Messung aus ihren Werten heraus, die beiden Pages
unterscheiden sich also für ein Fenster mit einer Messung am Ende des
Bereichs, und nur für ein solches. Der IOmcu wendet auf die Zahl keine
Regel an.

`CAP_STATE`, `CAP_SEQ` und Bit 7 von `FLAGS` sind die von SERVO_SENSE, wie
jene Page im selben Durchlauf liest: ein ARM liest hier ab der
Bestätigung des Schreibens als armed (1), und eine beendete Messung zeigt sich
in dem Lesen, das die Fenster holt.

Die Werte werden nicht dauerhaft gespeichert: Nach einem Neustart des IOmcu
liefern alle Register 0,
ebenso nach einer angenommenen SENSE-Konfiguration, bis sich unter ihr das
erste Fenster schließt.

**Ein Bauteil, das sich selbst zurücksetzt.** Nach einem eigenen Reset
antworten beide Strommonitore weiterhin auf Lesezugriffe, verwenden aber
ihre Einschalt-Konfiguration. Der
INA228 rechnet seinen Strom dann mit ADCRANGE 0: eine Konfiguration mit
ADCRANGE 1, jede, deren Shuntspannung beim Maximalstrom höchstens 40,96mV
beträgt, darunter die Voreinstellung des MATEK I2C-INA-BM, liest ein Viertel
des Stroms.
Der INA3221 wandelt alle drei Kanäle mit 1,1ms, ein CH1-Ergebnis alle
6,6ms, wo die Konfiguration des Prüfstands eines alle 280µs (CH1 allein)
bis 840µs (drei Kanäle) gibt. Der INA228 setzt sich zurück, wenn seine
Versorgung unter etwa 1,26V fällt (TI SLYS021A §7.4.2).

Der IOmcu liest ADC_CONFIG des INA228 und Configuration des INA3221
zurück, je einmal in 40ms. Ein anderer Wert als der geschriebene wird im
selben Takt ein zweites Mal gelesen, ein einzelnes verfälschtes Lesen ist
also kein Reset. Ein Rücklesen von FFFFh wird nicht wiederholt: ein Bus, den
kein Bauteil treibt, liest lauter Einsen, und das Bauteil gilt nach diesem
einen Lesen als verloren. Weichen beide Lesungen ab, oder ist das eine Lesen
FFFFh:

- das Bauteil verliert ONLINE in `FLAGS` von SENSE und wird 1000ms später
  erneut geprüft und konfiguriert;
- sein Byte von `RESETS` (SENSE-Register 31) zählt eins: der INA228 im
  Low-Byte, der INA3221 im High-Byte, je modulo 256, seit die geltende
  Konfiguration angenommen wurde. Der Zähler macht auch einen Reset sichtbar, der zwischen
  zwei Lesungen von `FLAGS` erkannt und behoben wurde;
- die Fenster, die gerade aus dem Bauteil gefüllt werden, werden geleert.
  Beim INA3221 liest der SERVO_WIN-Eintrag dieses Fensters geschlossen und
  ohne Messung, ebenso die Einträge der nächsten 1000ms;
- beim INA228 lesen Ladung und Energie 0, und BENCH-Bit 6 bleibt bis zum
  nächsten Schalten auf ARMED gelöscht; Spannung, Strom und Leistung von BENCH
  lesen leer, solange das Bauteil offline ist;
- eine laufende Messung der Bewegung endet verloren (Zustand 8) und zählt in
  `CAP_SEQ`.

Die Messwerte selbst werden nicht darauf geprüft, ob alle Bits gesetzt sind. Ein Strom- oder
Spannungsregister aus lauter Einsen liest sich als Code -1: -390µA an einem
INA228-Shunt von 200µΩ, -400µA an einem INA3221-Shunt von 0,1Ω und -8mV
Busspannung des INA3221. Solche Messwerte stehen in den Fenstern, bis das
nächste Rücklesen das Bauteil offline nimmt, höchstens 40ms später.

Ein Reset wird innerhalb von 40ms gefunden. Die Messungen zwischen dem
Reset und seiner Entdeckung liegen im Fenster vor dem geleerten, wenn eine
Fenstergrenze dazwischen fällt: die des INA228 bei einem Viertel für eine
Konfiguration mit ADCRANGE 1, die des INA3221 im Wert richtig und je bis zu
6,6ms alt.

Die Rücklesungen belegen eigene Plätze im zyklischen Zeitplan aus 20
Plätzen. Jeder zweite 1-ms-Takt bedient einen Platz; ein Umlauf dauert 40ms: ADC_CONFIG des INA228 und
Configuration des INA3221 mit je 25Hz, wie die Chip-Temperatur des INA228
und Mask/Enable des INA3221. Eine Rücklesung ist ein Lesen von 2 Byte,
120µs. Ein gerader Takt bleibt bei 690µs Buszeit; der Takt, in dem ein
Konfigurationsregister ein zweites Mal gelesen wird, hat 742,5µs.

| Panel | IOmcu | SERVO_WIN (0x31), `RESETS` und `CAP_HOLD_MA` |
| --- | --- | --- |
| 4.11 | 4.11 | bedient. Solange SENSE den INA3221 mit CH1 freigibt, liest das Panel dieses Builds SERVO_WIN bei jedem Poll und von SENSE die Register 12 bis 31, darunter `RESETS`. Es löst keine Messung per ARM aus |
| 4.11 | 4.10 oder älter | der IOmcu beantwortet eine Anfrage an 0x31 mit BAD_PAGE; das Panel liest die Minor beim Link-up und sendet unter 11 nichts dorthin. Es nimmt die Fenster des INA3221 von SERVO_SENSE, das letzte je Lesen, liest den PD mini als Messgerät der Servo-Schiene und meldet einmal `Der Servostrom kommt vom PD mini. Aktualisiere den IOmcu auf 0.16.0 für den INA3221.`. Register 31 liest 0, und ein Bauteil, das sich zurückgesetzt hat, bleibt ONLINE mit seiner Einschalt-Konfiguration. Ein `CAP_HOLD_MA` von 32768 bis 65535 wird mit BAD_VALUE abgewiesen |
| 4.10 oder älter | 4.11 | das Panel liest 0x31 nie und liest Register 31 als reserviertes Register, das es übergeht. Ein Haltestrom, den es schreibt, 0 bis 32767mA, bedeutet dasselbe. Ein zurückgesetzt gefundenes Bauteil liest 1000ms lang offline und dann wieder online |

**Die Lesezugriffe des Panels.** `shared/bench/sense_link.c` verarbeitet jede
Fensternummer von CH1 einmal und gibt die Fenster weiter, das älteste
zuerst. Es liest SERVO_WIN, solange die Minor des IOmcu 11 oder mehr
ist und SENSE den INA3221 mit CH1 freigibt; ohne CH1 oder an einem älteren
IOmcu sind die Fenster die von SERVO_SENSE, das letzte je Lesen
(`shared/bench/sense_link_view.c`).

- Bei jedem Poll liest es die Register 0 bis 15, den Kopf und die zwei
  neuesten Fenster.
- Sind seit dem letzten Lesen, das alle ausstehenden Fenster erfasste,
  mindestens 100ms vergangen, kann ein drittes Fenster geschlossen sein, und gelesen
  wird die ganze Page, die Register 0 bis 27, an Stelle der Register 0 bis
  15. Jedes Fenster kommt dann aus einer Antwort. Einträge aus zwei
  Antworten werden nicht zusammengesetzt: ein Fenster, das dazwischen
  schließt, verschiebt jeden Eintrag um eine Nummer.
- Ein Lesen der Register 0 bis 15, dem mehr als zwei Fenster fehlen, gibt
  nichts weiter, und im selben Poll folgt ein Lesen der ganzen Page.
- Eine Fensternummer, die mehr als 4 hinter der neuesten liegt, hat den
  Ring verlassen. Sie wird als verloren gezählt und nicht weitergegeben.
  Bei Lesezugriffen im Abstand von höchstens 200ms geht keines verloren;
  bei 250ms Abstand eines von fünf.
- Ein Eintrag mit gelöschtem Bit 15 wird als fehlendes Fenster weitergegeben
  und nicht gezählt. Eine übersprungene Nummer, die den Ring vor einem Lesen
  verlassen hat, zählt wie ein verlorenes Fenster: die Page sagt nicht, was sie war.
- Eine auf dem Link verlorene Antwort ändert nichts: dem nächsten Lesen
  fehlen dieselben Fenster und die seither geschlossenen.
- Das erste Lesen nach einem Link-up gibt nichts weiter. Die Weitergabe
  beginnt mit dem Fenster nach dem neuesten, das dieses Lesen zeigt; ein
  Fenster, das vor dem Verlust des Links genommen wurde, wird also nicht
  noch einmal genommen.
- Nach einer Konfiguration, die das Panel geschrieben hat, nach einem Lesen
  mit gelöschtem Bit 0 in `FLAGS` und wenn die neueste Nummer hinter der
  zuletzt genommenen liegt, hat der Ring neu begonnen: jeder geschlossene
  Eintrag des nächsten Lesens wird weitergegeben.
- Höchstens 4 Fenster warten auf die Control-Task. Sie nimmt sie in jedem
  Durchlauf, keines wartet also länger als einen Durchlauf.

CH2 und CH3 haben keinen Ring. Ihre Werte sind das letzte Fenster von
SERVO_SENSE, und die Aufzeichnung des Prüfstands schreibt sie in die Zeile, deren
Fensternummer dieses Lesen zeigte. Schließt ein Fenster zwischen dem Lesen
von SERVO_SENSE und dem von SERVO_WIN eines Polls, hat die Zeile des
dazwischen geschlossenen Fensters keine Werte von CH2 und CH3.

**Das Messgerät der Servo-Schiene.** `shared/bench/servo_source.c`
wählt einmal je Poll das Messgerät für die Servoschiene. Der
Kanal des INA3221, der das Ziel des Servotesters misst, ist das Messgerät,
solange alles Folgende gilt:

| # | Bedingung |
| ---: | --- |
| 1 | SETUP SENSORS hat einen bestückten Baustein mit einem Kanal, der das Ziel des Servotesters misst; dieser Kanal ist CH1 des Bausteins |
| 2 | die Protokoll-Minor des IOmcu ist 11 oder mehr |
| 3 | die Register 0 bis 11 von SENSE sind die verlangte Konfiguration: kein Schreiben offen, kein Frame abgewiesen; mit SENSE_MAP sind sein Enable-Bit des INA3221 und die Register 8 bis 11 die der Zuordnung, und die Register 0 bis 25 von SENSE_MAP sind die verlangte Zuordnung: seit dem Link-Aufbau gelesen, nicht abgelehnt, kein Schreiben offen |
| 4 | das letzte Lesen von SENSE ist jünger als 200ms, und in seinen `FLAGS` sind die Bits 4 und 5 des INA3221 gesetzt und Bit 9 gelöscht |
| 5 | das neueste Fenster von SERVO_WIN hält Strommessungen, und seine Nummer hat sich vor weniger als 200ms bewegt |
| 6 | das Byte des INA3221 in `RESETS` hat sich seit dem Poll davor nicht bewegt |
| 7 | die Bedingungen 1 bis 6 gelten seit 1000ms ohne Unterbrechung |

Das Messgerät ist der PD mini ab dem ersten Poll, in dem eine von 1 bis 6
nicht gilt, und wieder der INA3221 1000ms, nachdem alle gelten. Antwortet
kein IOmcu, ist es das Modell des Panels. Ein übersteuertes Fenster
oder ein negativer Strom führt für sich genommen nicht zum Wechsel des Messgeräts. Das Modul zählt
die Wechsel des Messgeräts, modulo 2^32. Die Antwort und dieser Zähler
stehen im Snapshot der Control-Task mit der Zahl der verlorenen Fenster, und
die Fenster liegen in einer Queue zur Render-Task, 8 tief; ist sie voll,
fällt das älteste weg. Jedes trägt die Antwort und den Zähler des Polls, der
es genommen hat; die Samples des Netzteils tragen sie in ihrer Queue
ebenfalls. Der SERVO-Bildschirm nimmt die Antwort des Snapshots, jedes
Fenster und jedes Sample des Netzteils einmal je Frame und zeigt den
Messwert des Messgeräts in seiner Zeile STROM, der Zeile über dem Plot und
dem Plot ([Screens](Screens-bench-de.md#servo)). Liegen zwei Antworten vor, behält er die
mit dem späteren Zähler. Ein Fenster, dessen Zähler hinter dem geltenden
Messgerät liegt, verwirft er, und ein Sample des Netzteils, dessen Zähler
dahinter liegt, ist kein Punkt des Plots: Snapshot und Queues bilden drei
Übertragungswege, deren Daten unterschiedlich alt sein können. Ein Zähler, der dem geltenden um
mehr als eins voraus ist, bedeutet Wechsel, die der Bildschirm nicht gesehen
hat, und leert den Plot, welches Messgerät es auch ist. Ein automatischer
Servotest verwendet bis zu seinem Ende das Messgerät, das beim Start
gewählt war: ein Lauf am INA3221 endet, wenn ein Fenster, ein Sample des Netzteils
oder der Snapshot ein anderes Messgerät oder einen anderen Wechselzähler
bringt ([Servo](Servo-de.md#der-strommesser-des-laufs)). Das Panel behält,
warum der INA3221 zuletzt aufhörte, das Messgerät zu sein, mit dem Zähler
jenes Polls (`servo_source_dropped()`) und reicht es mit jedem der drei
weiter, damit der Bericht des Laufs die Bedingung nennt: Hat sich der Reset-Zähler
in jenem Poll geändert, wird dies als Grund gespeichert, weil der
IOmcu einen Baustein, den er zurückgesetzt findet, im selben Lesen
offline nimmt. Jedes Fenster trägt den spätesten Zeitpunkt, zu dem es
geschlossen haben kann: den Tick des Panels beim Lesen, abzüglich 50ms für
jedes Fenster nach ihm in diesem Lesen (`sense_link_win_t.taken_ms`).

`test_sense_windows` lässt den modellierten INA3221, den Zeitplan und die
Pages des IOmcu und `sense_link` an einer Uhr laufen: Polls im
Abstand von 50, 53, 55, 100, 150, 199 und 200ms ohne verlorenes Fenster,
von 201 und 250ms mit einer Zahl verlorener Fenster gleich den fehlenden
Nummern, eine verlorene Antwort in einem, zwei und drei Polls
hintereinander, die Fensternummer über 65535 hinweg, die Lesezugriffe über
den Überlauf des Ticks bei 2^32ms, eine geschriebene Konfiguration, ein
Neustart des IOmcu, ein verspäteter Takt des IOmcu, ein
verlorener und wiedergekehrter Link, ein Bauteil, das sich zurücksetzt, und
ein IOmcu mit 4.10. `test_servo_source` prüft den Ausfall jeder einzelnen Bedingung, ein Lesen, das mit 199ms frisch ist und mit 200 und
201ms nicht, den INA3221 zurück bei 1000ms und nicht bei 999ms, einen
zwischen zwei Lesungen behobenen Reset und jeden Timer über den Überlauf
des Ticks.

`shared/sense/sense_sched.c` hält den Ring und führt die Rücklesungen aus,
unter `test_sense_sched`: der Ring nach 1, 4, 5 und 6 Fenstern, über Fenster
65535 hinweg, mit einem um 49, 50 und 51ms und um 5 Fenster verspäteten
Takt, mit 0, 1, 44, 45 und 50 Messungen am Ende des Bereichs; ein Reset,
gefunden an jedem der 40 Takte einer Rotation, das Bauteil zurück bei
1000ms und nicht bei 999ms, über den Überlauf bei 2^32ms; die Buszeit
jedes Takts. `shared/outputs/sense_page.c` hält die Page, unter
`test_sense_page` und `test_link_pages`.

### Die Programmierports

PROG (0x33) kommt mit 4.13 hinzu, ohne Pages oder Register zu verschieben.
Ein Programmierport ist ein eigener Ausgang mit eigenem Pin. Er belegt
weder einen Slot von OUTPUTS noch einen Kanal von CHANNELS. Sein Pin hat
genau eine dieser Funktionen:

- SERVO PWM (Pulsweitenmodulation): ein Servopuls aus dem PWM-Generator, der
  auch die Standard-Servoports treibt. Die Funktion `FUNC` des Ports ist 0.
- KEINE (NONE, seit 4.26): kein Treiber. Der Pin ist für den Port als
  Eingang mit eingeschaltetem Pull-down reserviert und gibt kein Signal aus. `FUNC` 1.
- DSHOT150, DSHOT300, DSHOT600 (seit 4.28): einfaches DShot mit 150, 300
  oder 600kbit/s aus einer eigenen State Machine der PIO (Programmable
  I/O), ein Frame alle 1ms. Der Port ist ein Throttle: MOTOR & ESC treibt
  ihn. `FUNC` 2, 3 und 4. Keine Telemetrie-Leitung: bidirektionales DShot
  gibt es auf einem Port nicht. Eine KST- oder HITEC-Sitzung weist einen
  DShot-Port mit NO_PIN ab: an dieser Leitung hängt ein ESC.
- PROGRAMMING: das Leitungsprotokoll für KST- und Chaservo-Servos, das die
  Servo-Programmier-Page (`KST`, 0x32) ausführt, siehe
  [Der Programmierport für Servos von KST und Chaservo](LinkKST-de.md); oder,
  seit 4.23, das Hitec-Leitungsprotokoll der Hitec-Page (`HITEC`, 0x34),
  siehe [Der Programmierport für Servos von Hitec](LinkHitec-de.md). Auch
  ESC_WIRE (0x3A), YGE_PROG (0x44) und RX_CTL (0x48) belegen einen Port. Ein
  Port wird immer nur von einer Page gehalten.

Die Page unterstützt 4 Ports. Register 0 meldet, wie viele der Build
bereitstellt: 4 ab 4.26, 1 davor. `shared/outputs/prog_port.c` setzt die Regeln um.

| Register | Name | Zugriff | Hält |
| ---: | --- | --- | --- |
| 0 | `COUNT` | lesen | die Ports dieses Builds, 0 bis 4 |
| 1 | `FLAGS` | lesen | Bit n: der PWM-Generator hat den Pin von Port n (SERVO PWM). Bit 4 + n (seit 4.26): der Pin von Port n ist geparkt (NONE). Bit 8 + n: Port n nennt einen Pin, den er nicht hält: der gespeicherte Pin war beim Start vergeben, das Silizium hat ihn abgewiesen, oder für sein DShot war keine PIO-State-Machine frei. Bit 12 + n (seit 4.28): das DShot von Port n hält seinen Pin |
| 2 | `PWM` | lesen, schreiben | Bit n: Port n gibt seinen Puls aus, solange die Bank für die Surfaces ARMED ist. Nicht gehalten |
| 3 | `TARGET` | lesen, schreiben | was Frame Rate, Sweep und Hold von SERVO treiben: 0 die Standard-Servoports, n + 1 Port n. Eine Änderung setzt die Frame Rate von SERVO auf 0 (seit 4.19). Nicht gehalten |
| 4 + 5 n | `PIN` | lesen, schreiben | der IOmcu-GPIO (General-Purpose Input/Output) von Port n, oder 0xFFFF für keinen. Gehalten |
| 5 + 5 n | `CMD` | lesen, schreiben | das Kommando, 0 bis 1000; ein höherer Wert wird als 1000 genommen. Auf einem DShot-Port mit BAD_VALUE abgewiesen, sein Kommando ist das Prüfstandsgas (seit 4.28). Nicht gehalten |
| 6 + 5 n | `SLEW` | lesen, schreiben | wie der Slew von CHAN_CFG: 0 bis 3000, ein höherer Wert wird mit BAD_VALUE abgelehnt, nichts wird gespeichert (seit 4.16). Auf einem DShot-Port nicht angewandt. Gehalten; ein gehaltener Slew über 3000 startet als 3000 |
| 7 + 5 n | `MIN_US` | lesen, schreiben | der Puls bei Kommando 0, 400 bis 2500µs, Standard 1000; solange das `PWM`-Bit des Ports gesetzt ist, höchstens der Frame der Port-Rate minus 1µs (seit 4.16). Gehalten |
| 8 + 5 n | `MAX_US` | lesen, schreiben | der Puls bei Kommando 1000, 400 bis 2500µs, Standard 2000; solange das `PWM`-Bit des Ports gesetzt ist, höchstens der Frame der Port-Rate minus 1µs (seit 4.16). Gehalten |
| 24 + n | `FUNC` | lesen, schreiben | seit 4.26: die Funktion von Port n, 0 SERVO PWM, 1 NONE; seit 4.28 auch 2 DSHOT150, 3 DSHOT300, 4 DSHOT600. Jeder andere Wert wird mit BAD_VALUE abgewiesen, und 2 bis 4 von einem IOmcu mit 4.26 oder 4.27. Standard 0 für Port 0, 1 für die anderen. Gehalten |

Der Puls eines Ports ist ein Kanal der Ausgangsbank: Port n ist Bankkanal
17 + n, über den 16 Ausgangskanälen 0 bis 15 und dem Kanal 16 des Prüfstandsgases.
Das Schalten auf ARMED, die Begrenzung auf 0 bis 1000, der Slew, die Endpunkte und
der Kommando-Timeout von 500ms sind die der Bank und wirken auf einen Port
wie auf einen Standard-Servoport. Ein SERVO-PWM-Port ist eine Surface: er gibt einen
Puls aus, solange die Bank für die Surfaces ARMED ist (ARM 1, 0x0004 oder
0x0006), sein `PWM`-Bit gesetzt ist, der Generator seinen Pin hat
und die Servo-Programmier-Page den Port in PWM hält.

Ein DShot-Port ist ein Throttle (seit 4.28): sein Bankkanal hat die Rolle
und den Ruhewert des Throttles, 0. Das Prüfstandsgas auf CONTROL erreicht ihn,
wie es jeden als Motor gebundenen Slot erreicht, und der Port sendet alle
1ms einen Frame, solange die Bank für den Throttle ARMED ist (ARM 1,
0x0002 oder 0x0006): das Gas als DShot 48 bis 2047, oder 0 in Ruhe.
Solange die Bank nicht für den Throttle ARMED ist (SAFE, nur für die
Surfaces ARMED, STOP, Heartbeat-Verlust, Link-Stille), sendet der Port
keinen Frame, und der ESC läuft in seinen Timeout, wie an einem
Motor-Slot. `PWM`, `TARGET` und `CMD` nennen nie einen DShot-Port; sein
`SLEW`, `MIN_US` und `MAX_US` bleiben für SERVO PWM auf der Page und
werden nicht angewandt. Ein Wechsel der `FUNC` von oder zu DShot setzt den
Kanal auf den Ruhewert der neuen Rolle. Der von `TARGET`
gewählte Port läuft mit der Pulsrate von SERVO (Register 0 von SERVO) oder
mit 50Hz, solange dieses Register 0 enthält. Jeder andere Port läuft mit 50Hz, und die
PWM-Slots laufen mit ihren eigenen OUTPUTS-Raten, solange ein Port das Ziel
ist (seit 4.19).

Der Servotester steuert oder misst einen Port auf drei Wegen:

- `CMD` ist das manuelle Kommando. Es wird mindestens alle 500ms
  geschrieben, wie ein Kanal von CHANNELS.
- `TARGET` richtet Pulsrate, Sweep, Hold und RESUME von SERVO auf einen
  Port. Eine Änderung von `TARGET` beendet einen laufenden oder gehaltenen
  Sweep wie ein SWEEP von 0 und setzt die Pulsrate von SERVO auf 0 (seit
  4.19); das neue Ziel startet also mit 50Hz oder, für die
  Standard-Servoports, mit der eigenen Rate jedes Slots. Eine Änderung weg
  von den Standard-Servoports, solange SERVO eine andere Rate als 0 liest,
  wird mit BAD_VALUE abgewiesen, wenn ein PWM-Slot zurück auf seiner eigenen
  Rate einen Endpunkt hätte, der länger als dieser Frame ist.
- Ein Capture von SERVO_SENSE nennt einen Port mit Bit 11 seines
  Arm-Registers (seit 4.13): die Bits 8 bis 10 sind dann der Port, kein
  Ausgangskanal. Bei einem Port ohne Pulsausgabe wird der Auftrag mit
  BAD_VALUE abgewiesen. Endet die Pulsausgabe, endet auch ein noch laufendes
  Capture.

Pins. Der Pin eines Ports ist nie der Pin eines Slots. Ein Schreiben von
`PIN` wird mit BAD_VALUE abgewiesen für einen Pin, der reserviert ist,
hinter GPIO 63 liegt, einem Slot gehört, von SUPPLY, SENSE oder TONE gehalten
wird oder einem anderen Port gehört. Für einen SERVO-PWM-Port wird er auch
abgewiesen für einen Pin hinter GPIO 47 (kein PWM-Slice), einen, der einen
PWM-Slice oder ein Compare-Register mit dem Pin eines PWM-Slots teilt, und
einen auf dem Compare-Register eines anderen SERVO-PWM-Ports; der Pin eines
NONE- oder DShot-Ports steht unter keiner der PWM-Regeln. Ein DShot-Port
braucht einen PIO-Block, der seinen Pin erreicht, und darin eine freie
State Machine; ohne sie hält der Port keinen Pin, und Bit 8 + n von
`FLAGS` ist gesetzt. Die Ausgangs-Slots gehen vor: ein Schreiben von
OUTPUTS oder BIND, das einen DShot- oder PPM-Slot neu bindet, lässt jeden
DShot-Port los, bindet die Slots und bindet die Ports wieder auf den State
Machines, die übrig sind. Der DShot-Treiber des IOmcu hält 20 Pins, die 16
Slots und die 4 Ports. Ein Schreiben von `FUNC` oder `PIN`, das einen
DShot-Port bindet, wird mit BAD_VALUE abgewiesen und ändert nichts,
solange der PD-mini-UART der Versorgung auf sein Speichern wartet und der
Port ihm keinen PIO-Platz ließe, wie ein Schreiben eines Slots oder von
TONE. Ein auf dem Chip nicht vorhandener Pin wird abgewiesen, wenn der
IOmcu ihn nicht als Eingang konfigurieren kann; das Schreiben wird
zurückgenommen. Ebenso abgewiesen wird ein Schreiben von OUTPUTS oder BIND,
das mit dem Pin oder den PWM-Ressourcen eines Ports kollidiert, sowie ein
Schreiben von SUPPLY, SENSE oder TONE, das dessen Pin belegt.

Kanäle. Der Kanalbereich eines Slots reicht
nie in die Bank-Kanäle 17 bis 20 der Ports: ein Schreiben von OUTPUTS oder
BIND mit einem solchen Slot wird mit BAD_VALUE abgewiesen, und ein
gespeicherter Slot mit einem solchen Bereich startet ungebunden. Zwei Ports
dürfen einen Slice teilen. Der RP2350 betreibt beide Kanäle eines PWM-Slices
mit einem Teiler und einem Wrap-Register, beide Pins laufen also mit einer
Rate. Ein Port, dessen Pin seinen Slice mit dem Pin eines anderen gehaltenen
Ports teilt, nimmt als Rate von SERVO nur 0 oder 50Hz, jede andere wird mit
BAD_VALUE abgewiesen; und solange der `TARGET`-Port mit einer anderen Rate
als 50Hz läuft, wird ein Schreiben von `PIN`, das einen anderen Port auf
seinen Slice legt, mit BAD_VALUE abgewiesen (beides seit 4.19). Weder `PIN`
noch `FUNC` ändern sich, solange die Bank ARMED ist, das `PWM`-Bit des
Ports gesetzt ist, er das `TARGET` ist (vor oder nach dem Frame) oder eine
Leitungs-Page (KST, HITEC) einen Port hält; ein `PIN` wird unter der `FUNC`
beurteilt, die nach dem Frame gelten würde. `PWM` und `TARGET` nennen nur SERVO-PWM-Ports,
deren Pin der Generator hat, und keinen Port, dessen `PIN` oder `FUNC`
derselbe Frame ändert. Ein Schreiben, das ein Register eines Ports erreicht, den
der Build nicht hat, wird mit BAD_VALUE abgewiesen, ein Schreiben von
Register 0 oder 1 mit READ_ONLY. Ein abgewiesenes Schreiben ändert nichts, auch
nicht Pulsrate und Sweep von SERVO.

Ein IOmcu, der keinen Port gespeichert hat, hat Port 0 auf GPIO 13, Pad
17 des Bring-up-Moduls, und die anderen Ports ohne Pin. Der Slice-Partner
von GPIO 13, GPIO 12, ist reserviert, und der Pin mit seinem Compare-Register,
GPIO 29, liegt nicht auf der Stiftleiste. GPIO 13 ist deshalb kein Pin eines
Slots, bis der `PIN` von Port 0 auf einen anderen Pin oder auf 0xFFFF
geschrieben ist. Ein gespeicherter Pin, den beim Start ein Slot, SUPPLY,
SENSE oder TONE belegt, bleibt dort reserviert: der Port hält keinen Pin, und Bit 8 + n
von `FLAGS` ist gesetzt, bis ein anderer `PIN` geschrieben ist.

Die Funktionen werden in einem Wort des Speicherdatensatzes gespeichert, dem
Wort vor den Registern der Ports, das bis 4.26 frei war (`prog_func`): die
Bits 4n bis 4n + 3 halten 1 + die `FUNC` von Port n, 0 keine gespeichert.
Ohne gespeicherte Funktion gilt SERVO PWM für Port 0 und NONE für die
anderen Ports. Das Wort hat keine eigene Version: Datensätze der Version 7 und 8
tragen es an derselben Stelle.

Eine DShot-Funktion wird als 3 bis 5 gespeichert.

| Image, auf das die Platine wechselt | Was es mit dem Wort tut | Zurück auf 4.26 oder neuer |
| --- | --- | --- |
| 4.26 oder 4.27 | liest 3 bis 5 eines DShot-Ports als keinen Wert, den es nimmt: der Port startet auf seiner Standardfunktion und behält seinen Pin, außer die Standardfunktion ist SERVO PWM und der Pin ist kein PWM-Pin | der Port steht auf der Funktion, die das ältere Image zurückgeschrieben hat, der Standardfunktion |
| 4.25 | liest es als frei und schreibt es als 0 zurück | die Ports behalten ihre Pins und stehen auf den Standardfunktionen; ein gehaltener Pin, den ein SERVO-PWM-Port nicht halten kann (hinter GPIO 47), fällt weg |
| älter als 4.25 | liest keinen Datensatz der Version 8 und startet mit leerem Speicher | jeder Port steht auf seinem Standardpin und seiner Standardfunktion |

Das Panel schreibt `PIN` und `FUNC` nur auf Anforderung des Bedieners im
Eintrag PROG-PORT von OUTPUTS
([Bildschirme](Screens-setup-de.md#der-eintrag-prog-port)). Es stellt sie nicht aus
Panel-Einstellungen wieder her: Die Port-Konfiguration gehört wie die
Ausgangsbindung zur Platine. Die Anforderung wartet, bis der Prüfstand in
Ruhe ist. Ein als `TARGET` gewählter Port wird zuerst freigegeben (sein
`PWM`-Bit aus, `TARGET` 0). Nach dem erneuten Lesen der Page schreibt das
Panel das vom Bildschirm angeforderte Ziel zurück.

`PWM` und `TARGET` werden nicht gespeichert. Nach einem Neustart des IOmcu
enthalten beide Register 0: die Standard-Servoausgänge sind das Ziel, und kein
Port pulst. Das Panel schreibt das vom SERVO-Bildschirm angeforderte Ziel
auf einem Prüfstand in Ruhe zurück, sein `PWM`-Bit danach, innerhalb von
500ms, nachdem der Link wieder steht oder das Lesen die Änderung zeigt.
Eine Position, die vor dem Neustart an den Port ging, wird nicht erneut
gesendet. Die ausstehende Freigabe geht an die nun vom IOmcu gewählten
Standard-Servoausgänge. Ist dort keine Surface gebunden, wird die Freigabe
ohne Schreibzugriff abgeschlossen. Ein Prüfstand, der
ARMED war, stoppt mit dem Linkverlust (STOP); der Port gibt keinen Puls
aus, bis der Bediener SERVO EIN wieder hält, und das Einschalten
zentriert zuerst das geltende Ziel. `test_servo_link_restart` fährt einen Neustart in
SAFE und in ARMED, während einer Anforderung, einen, den das Panel nicht als
Linkverlust sieht, zwei hintereinander, einen während eines laufenden
automatischen Servotests, dessen Freigabe ohne Antwort bleibt, einen
Linkverlust ohne Neustart und eine Programmiersitzung, die das Ziel
genommen hat.

| Panel | IOmcu | PROG (0x33) |
| --- | --- | --- |
| 4.13 | 4.13 | bedient |
| 4.13 | 4.12 oder älter | der IOmcu beantwortet eine Anfrage an 0x33 mit BAD_PAGE; das Panel liest die Minor beim Link-up und sendet unter 13 nichts dorthin |
| 4.12 oder älter | 4.13 | das Panel liest und schreibt 0x33 nie: kein Port gibt einen Puls aus, und Port 0 hält GPIO 13 |
| 4.26 | 4.13 bis 4.25 | das Panel liest 24 Register und nimmt jeden Port als SERVO PWM; es erbittet keine `FUNC` und sagt `NUR SERVO PWM: AKTUALISIERE DEN IOMCU (0.22.0) FÜR MEHR` |
| 4.13 bis 4.25 | 4.26 | das Panel liest 24 Register und schreibt `FUNC` nie; ein Port, den es als Ziel setzt, muss SERVO PWM sein, sonst weist der IOmcu das `TARGET` ab |
| 4.28 | 4.26 oder 4.27 | das Panel bietet nur SERVO PWM und NONE an und erbittet keine DShot-`FUNC` |
| 4.26 oder 4.27 | 4.28 | das Panel zeigt einen DShot-Port als NONE und setzt ihn nie als Ziel; das Gas von MOTOR & ESC erreicht ihn trotzdem |

`test_prog_port_fn` prüft die Funktionen: die fünf Werte angenommen und
5, 15, 32768 und 65535 abgewiesen, den Pin eines NONE- oder DShot-Ports
unter den Pin-Regeln und keiner der PWM-Regeln, den Kanal eines
DShot-Ports als Throttle in Ruhe ohne Slew, sein `CMD` abgewiesen, `PWM`
und `TARGET` auf ihm abgewiesen, FLAGS-Bit 12 + n, die gehaltenen Nibbles
3 bis 5, einen Funktionswechsel unter jeder
Sperre, SERVO PWM abgewiesen auf einem Pin, den der Generator nicht nehmen
kann, das Park-Flag, das gehaltene Wort und einen Datensatz, den ein
älteres Image zurückgeschrieben hat. `test_prog_link_ask` prüft die Anforderungen
des Panels. `test_prog_port` prüft die Page: jede Pin-Abweisung in beiden Richtungen,
die Endpunkte bei 399, 400, 2500 und 2501µs, den Slew bei 3000 und 3001 und
einen gehaltenen Slew von 3001 und 65535, eine Pin-Änderung bei einer
Bank in ARMED, einem gesetzten `PWM`-Bit und einem `TARGET`, 0 und 5 Ports
an einem Modell mit 4, einen gespeicherten Pin, der beim Start vergeben
ist, die Rate von SERVO, die nur den Ziel-Port erreicht, eine Änderung des
Ziels, beurteilt bei 50Hz, einen Pin, der nicht auf den Slice eines Ziels
mit eigener Rate darf, und eine Änderung des Ziels, die einem Slot einen
Puls länger als sein Frame ließe. `test_outputs_hw_ports` prüft einen
DShot-Port: gebunden mit 150, 300 und 600kbit/s, bewegt von einem
Wechsel der Rate oder Funktion, keine State Machine mehr frei, einen neu
gebundenen DShot-Slot, der die State Machine des Ports nimmt, ein Frame
alle 1ms nur in ARMED für den Throttle, das Gas bei 1000 als 2047, keiner
bei SAFE, ARM SURFACE und STOP, und die Periode über den Überlauf der
Mikrosekunden-Uhr. Kein Puls und kein Frame eines Ports ist an Hardware
gemessen.

PIO-Budget. Der RP2350 hat 3 PIO-Blöcke mit je 4 State Machines und 32
Instruktionen. Das pico-sdk lädt für jeden Pin eine eigene Kopie eines
Programms. Nach den erzeugten Programmlängen braucht ein einfacher
DShot-Pin 1 State Machine und 4 Instruktionen, ein bidirektionaler 2 und
16, eine Hitec-Leitung 1 und 30 und ihr Precharge-Sampler 1 weitere und
bis zu 12. Zwei bidirektionale Slots, zwei DShot-Ports und eine
Hitec-Leitung mit Precharge brauchen 8 von 12 State Machines und 82 von 96
Instruktionen. Ein Block
erreicht GPIO 0 bis GPIO 31 oder GPIO 16 bis GPIO 47, ein Pin über GPIO 31 kann also
früher abgewiesen werden. Ein bidirektionaler Pin braucht seine 2 State
Machines nebeneinander in einem Block, n und (n + 1) modulo 4. Der Treiber
nimmt den ersten Block, PIO2 abwärts bis PIO0, der den Pin erreicht und ein
solches freies Paar und 16 freie Instruktionen hat; 3 Blöcke tragen so 6
bidirektionale Pins in jeder Reihenfolge des Bindens (`test_out_dshot`).

### Der Programmierport für Servos von KST und Chaservo

Die Servo-Programmier-Page (`KST`, 0x32) hat [eine eigene Seite](LinkKST-de.md):
Versorgungssteuerung, Verlassen ohne Aus- und Einschalten der Versorgung,
Register und die Auswirkungen von STOP, Schalten auf SAFE, Heartbeat-Verlust
und Linkverlust auf eine Sitzung.

### Der Programmierport für Servos von Hitec

Die Hitec-Page (`HITEC`, 0x34) hat [eine eigene Seite](LinkHitec-de.md):
Eintritt in den Programmiermodus und Verlassen des Modus, Transaktionen,
POWER, die Auswirkungen eines Stopps auf den Port und die Register.

### Die Pages für ESC-Einstellungen

ESC_WIRE (0x3A) und ESC_DATA (0x3B) haben [eine eigene Seite](LinkEsc-de.md):
Wahl des Pins, Eintritt in den Programmiermodus und Verlassen des Modus, die
Auswirkungen der Ereignisse auf Leitung und Versorgung und die Register.

### Programmierung für YGE-ESCs

YGE_PROG (0x44) und YGE_DATA (0x45) haben [eine eigene Seite](LinkYge-de.md):
der Programmierport, die Versorgung, die Boot-Wartezeit und die Übernahme, die
Auswirkungen der Ereignisse auf Leitung und Versorgung und die Register.

### Empfängerbus an einem Programmierport

RX_CTL (0x48), RX_DATA (0x49), RX_PASS (0x4B), RX_FRAME (0x4E) und RX_FRAW (0x4F) haben [eine eigene
Seite](LinkRx-de.md): der Programmierport, der Bus, was ein gehaltener Port
blockiert und was er der Bench überlässt, die Stopps, die Blöcke empfangener
Bytes und ihre Bestätigung, die Zuordnung der Kanäle eines Bus-Empfängers auf
die PWM-Ausgänge und die Register.

### Telemetriesensor an einem Programmierport

BUSTEL_CTL (0x4C) und BUSTEL_DATA (0x4D) haben [eine eigene
Seite](LinkTelemetry-de.md): die Kommandos, die Stopps, die Werte mit ihrem Alter
und die Register.

### S.BUS-Ausgang

Ab Protokoll 4.52 sendet ein OUTPUTS-Slot mit dem Treiber S.BUS (Nummer 5)
Frames auf seinem Pin, und SBUS_CTL (0x4A) hält die beiden digitalen Kanäle des Frames und
zählt die Frames. Der IOmcu der Boards 1 und 2 bedient beide und meldet
`LINK_CAP_SBUS_OUT` (Bit 11). Die Boards 3 und 4 lehnen die Page mit BAD_PAGE
und einen Slot mit dem Treiber mit BAD_VALUE ab und melden das Bit nicht. Ein
IOmcu vor 4.52 lehnt die Treibernummer mit BAD_VALUE und die Page mit BAD_PAGE
ab. Der Pin-Treiber ist [`protocols/sbus`](../protocols/sbus/README.md); die
Regeln des Slots stehen in `shared/outputs/outputs.c` und `out_render.c`.

Die Leitung ist 100000 Baud, 8 Datenbits, gerade Parität, 2 Stoppbits,
invertiert: der Pad ist im Ruhezustand low. Ein Zeichen sind 12 Bitzeiten,
120us, und ein Frame aus 25 Zeichen 3000us. Ein Frame sind 16 Kanäle zu 11 Bit
und ein Flag-Byte; die Bits frame lost und failsafe werden nie gesetzt.

| Teil des Slots | Regel |
|---|---|
| Pin | 1; ein Pin eines anderen Slots wird abgelehnt |
| Kanäle | 1 bis 16 ab einem ersten Kanal; die Folge bleibt wie bei jedem Slot innerhalb der Kanäle 1 bis 16. Slot-Kanal k ist S.BUS-Kanal k + 1 |
| Kanäle, die der Slot nicht hat | werden mit 1500us gesendet: raw 1024 in der Skala FUTABA, 992 in FRSKY, 1023 in RADIOLINK |
| Wert | der Puls des Kanals durch seine CHAN_CFG-Endpunkte und seinen Slew, gezählt in der Skala, die `FLAGS` Bit 2 bis 3 nennen (FUTABA, bis geschrieben wird): in FUTABA (1024 ist 1500us, 0,625us je Zähler) ist 1000us raw 224, 2000us raw 1824, von 860us bis 2139us dazwischen ergibt ein Puls einen Zählwert, und die weitesten Endpunkte der Bank, 400us und 2500us, laufen auf 0 und 2047. FRSKY (992 ist 1500us, 0,625us je Zähler) gibt 192 und 1792; RADIOLINK (171 ist 988us, 1024/1703us je Zähler) gibt 191 und 1854 |
| Rolle | Surface. Ein Kanal des Slots mit der Rolle Throttle wird mit BAD_VALUE abgelehnt (BIND WHY 11) |
| Rate-Register | 71, ein Frame alle 14000us, oder 143, alle 7000us. Jeder andere Wert wird mit BAD_VALUE abgelehnt (BIND WHY 11) |
| Slots | ein S.BUS-Slot; ein zweiter wird mit BAD_VALUE abgelehnt (BIND WHY 11) |
| PIO und DMA | 1 State Machine mit 1 Instruktion und 1 DMA-Kanal ([PIO-Budget](#die-programmierports)) |

Frames beginnen auf einem Raster von Fälligkeitszeiten, eine Periode
auseinander. Ein Frame geht im ersten Durchlauf der IOmcu-Schleife bei oder
nach seiner Fälligkeit hinaus. Ein Durchlauf, der bis zu eine halbe Periode zu
spät kommt, verschiebt keinen späteren Frame. Ein Stillstand von einer Periode
oder mehr sendet einen Frame und legt die nächste Fälligkeit eine halbe Periode
danach (7000us, bei 143 3500us), nie einen Schwall. Beide sind länger als die
3000us, die ein Frame auf dem Pin ist, daher beginnt nie ein Frame auf einem
anderen; eine Fälligkeit, die den Pin noch sendend findet, lässt ihren Frame aus
und zählt in `NOT_SENT`.

| Ereignis | Frames | Danach |
|---|---|---|
| SAFE | keine | |
| ARM für die Rolle Surface | der erste Frame im Durchlauf, der auf ARMED schaltet, dann einer je Fälligkeit | |
| ARM allein für die Rolle Throttle | keine | |
| STOP, ABORT, ein Fehler, ein verlorener Heartbeat, eine Verbindung 200ms still | keine nach dem Frame in Arbeit, der höchstens in 3000us endet | der Pad bleibt low |
| ein Kanal 500ms ohne Kommando | die Frames gehen weiter, der Kanal in seiner Ruhe, 1024 | |
| der Slot gelöscht oder neu gebunden | der Frame in Arbeit wird abgeschnitten | `FRAMES` und `NOT_SENT` beginnen bei 0 |

Es geht kein Failsafe-Frame hinaus: dieselben Ereignisse schalten den
PD-mini-Ausgang ab, ein Servo an der Schiene der Bench verliert also zugleich
die Spannung, und ein Servo an eigener Versorgung hält oder fährt, wie sein
eigener Stop-Modus es sagt. Ein Stopp schneidet nie einen Frame ab. Löschen oder
Neubinden des Slots gibt den Pin zurück und schneidet einen Frame ab, der vor
weniger als 3000us begann.

| Register | Name | Bedeutung |
|---|---|---|
| 0 | `FLAGS` | Bit 0 CH17, Bit 1 CH18, in den Bits 0 und 1 des Flag-Bytes des Frames; Bit 2 bis 3 (seit 4.56) die Skala der Zählwerte des Frames, 0 FUTABA, 1 FRSKY, 2 RADIOLINK, ab dem nächsten Frame; liest sich, wie geschrieben; geschrieben; bei jedem Start 0, nicht gespeichert. Ein Wert mit einem Bit über Bit 3 oder eine Skala von 3 wird mit BAD_VALUE abgelehnt. Ein Schreiben, das die Skala ändert, während die Bank ARMED ist, wird mit BUSY abgelehnt und speichert nichts; die Kanäle und die Skala, wie sie steht, werden angenommen |
| 1 | `FRAMES` | Frames seit dem Binden des S.BUS-Slots, modulo 65536; liest 0, solange keiner gebunden ist |
| 2 | `NOT_SENT` | Fälligkeiten, die den Pin noch sendend fanden, modulo 65536 |
| 3 | `SERVO` | der S.BUS-Kanal, 1 bis 16, den Sweep und Hold der SERVO-Page ansteuern; geschrieben; bei jedem Start 0, nicht gespeichert |

`SERVO` richtet das Ziel der SERVO-Page auf einen Kanal des S.BUS-Slots: den
Bankkanal first + `SERVO` - 1, first ist der erste Kanal des Slots. Sweep, Hold
und Resume steuern dann nur diesen Kanal; die anderen Kanäle des Slots behalten,
was sie haben. Bei gebundenem S.BUS-Slot und `SERVO` 0 oder einem Kanal, den
der Slot nicht hat, hat die Page kein Ziel: ein Schreiben, das einen Sweep, einen
Hold oder ein Resume startet, wird mit BAD_VALUE abgelehnt, ein laufender Sweep
oder Hold endet, und ein Schreiben von SWEEP 0 wird angenommen. `SERVO` ist bei
jedem Start des IOmcu 0, ein Sweep, der den IOmcu vor dem Schreiben von `SERVO`
erreicht, bewegt also kein Servo. Ohne gebundenen S.BUS-Slot sind die
Standard-Servoports das Ziel (jede Ruderfläche). Ein Programmierport als Ziel
des Testers (`TARGET` von PROG) hat Vorrang. Ein
Wechsel des Ziels stoppt einen laufenden Sweep und setzt `FRAME_HZ` der
SERVO-Page auf 0. Eine Position geht über die Kanal-Page und erreicht die Kanäle, die
sie nennt.

Ein Schreiben von Register 0 mit einem Bit über Bit 3 oder der Skala 3 oder von Register 3 über 16
wird mit BAD_VALUE abgelehnt, ein Fenster, das Register 1 oder 2 erreicht, mit
READ_ONLY und eines über Register 3 hinaus mit BAD_RANGE; keines ändert die
Page. Die Flags erreichen den Frame, der nach dem Schreiben gebaut wird.

`test_sbus_out` führt die Regeln des Slots und die Frames über einer Attrappe
des Pins aus: die Kanalgrenzen, die Perioden, den Überlauf der
Mikrosekunden-Uhr, einen Stillstand, SAFE, ARM und einen Stopp bei jeder
100us eines Frames; `test_sbus_pio` führt das Programm der State Machine aus
und liest den Pad als UART zurück; `test_sbus_line` führt den Pin-Treiber über
einer Attrappe des pico-sdk aus; `test_sbus_page` führt die Page aus; `test_sbus_servo` führt einen Sweep, einen Hold, ein Resume und eine Position mit Servo 3 über die SERVO-Page und den Renderer aus und liest die Frames: nur Kanal 3 verlässt 1024. Nicht
gemessen: ob ein Servo diese Frames annimmt, welche Perioden ein Servo
akzeptiert, aus welchen Bits ein Servo CH17 und CH18 liest (eine andere Quelle
legt sie auf die Bits 7 und 6), Anstieg und Abfall des Pads auf dem Carrier,
das Zeichentiming auf dem Pad und `NOT_SENT` auf dem Chip.

Das Panel bietet den Treiber als die OUTPUTS-Einträge S.BUS und S.BUS FAST nur
an, solange IDENTITY `LINK_CAP_SBUS_OUT` meldet und die Minor 4.52 oder höher
ist. Es schreibt `FLAGS`, wenn sich der gewünschte Wert ändert, und alle
1.000ms, ein IOmcu, der neu gestartet ist, hält den Wert also innerhalb dieser
Zeit wieder; ein abgelehntes Schreiben wird erst gesendet, wenn sich der Wert
ändert. Es liest `FRAMES` und `NOT_SENT` im selben Durchlauf. `test_sbus_link`
führt das gegen den Code der Page über einem modellierten Bus aus: die Periode
über den Überlauf der 32-Bit-Millisekundenuhr, eine Ablehnung, eine verlorene
Antwort, die Zähler über 65535 und einen IOmcu, der neu gestartet ist.

Die Skala des Ausgangs ist die Einstellung `sbus_out_scale` (die Zeile S.BUS-SKALA
der S.BUS-Zeilen der SERVO-Liste, mit den anderen Zeilen der Liste
gespeichert). Das Panel trägt sie bei einem IOmcu ab 4.56 in `FLAGS` Bit 2 bis 3
ein und sendet einem älteren IOmcu nur die digitalen Kanäle, sodass kein
Schreiben abgelehnt wird; ist eine andere Skala als FUTABA gehalten, lautet die
S.BUS-Überschrift dieser Liste dann `NUR FUTABA-SKALA: AKTUALISIERE DEN IOMCU (4.56) FÜR MEHR`. Eine
Änderung der Skala bewegt jedes Servo an der Leitung ohne Befehl, um 20us
von FUTABA zu FRSKY und um bis zu 39us von FRSKY zu RADIOLINK (bei 2000us), und verlangt deshalb einen SAFE-Prüfstand.
Der IOmcu beantwortet ein Schreiben von `FLAGS`, das Bit 2 bis 3 ändert,
während die Bank ARMED ist, mit BUSY und speichert nichts; ein Schreiben der
Kanäle oder der Skala, wie sie steht, wird angenommen. Die Zeile S.BUS-SKALA
ist bei SERVO oder MOTOR EIN gehalten (`Nur bei SERVO und MOTOR AUS`), und solange ARMED ist,
setzt das Panel die Skala, die der IOmcu zuletzt bestätigt hat, in jedes
Schreiben von `FLAGS` (ein Schreiben, dessen Antwort verloren ging, wird sofort zurückgelesen, und solange das Panel keinen gelesenen Wert hat, sendet es bei ARMED kein `FLAGS` und liest sie zuerst, einmal je Periode); eine Skala, die sich anders geändert hat, etwa durch
eine zurückgespielte Einstellungsdatei, geht also mit dem ersten Durchlauf bei
SAFE hinaus. Ein IOmcu, der ein Schreiben mit einer Skala, von der das Panel
nicht wusste, dass er sie hält, mit BUSY beantwortet, wird bei SAFE nach
1.000ms wieder gefragt, nicht früher. Bei SAFE wirkt eine Änderung ab dem
nächsten Frame. Kein anderer Ausgang folgt der Skala.

### PWM-Kopie eines S.BUS-Kanals

Ein OUTPUTS-Slot mit dem Treiber PWM, einem Kanal und einem ersten Kanal im
Bereich des S.BUS-Slots ist eine Kopie dieses S.BUS-Kanals: sein Pin trägt den
Puls, den der Frame für den Kanal trägt, denselben Wert durch dieselben
Endpunkte und denselben Slew, mit der PWM-Rate des Slots. Es ist der einzige
Fall, in dem zwei Slots einen Kanal teilen; ein PWM-Slot mit 2 Kanälen, ein
PPM- oder DShot-Slot auf einem Kanal der Leitung, eine zweite Kopie eines
Kanals und zwei PWM-Slots auf einem Kanal anderswo bleiben
abgelehnt. Die Kopie hört mit dem Bus auf: SAFE, ein Disarm, ein Fehler und ein
verlorener Heartbeat lassen ihr keinen Puls, wie sie der Leitung keinen Frame
lassen. Eine Kopie rendert, solange ihr S.BUS-Slot ungebunden ist (ein Bind,
den das Silizium abgelehnt hat), weil sie ein eigener PWM-Slot ist.

`test_sbus_copy` liest den kodierten Frame und den Puls für jeden der 8 Kanäle,
beide Reihenfolgen beim Konfigurieren der Slots, die Endpunkte des Kanals, SAFE,
einen Fehler und einen Timeout sowie die genannten Ablehnungen.

OUTPUTS des Panels bietet einen Eintrag, COPY S.BUS, solange ein S.BUS-Pin
gebunden ist; der Kanal 1 bis 8 wird je Pin in einer Liste mit 9 Zeilen gewählt
([Screens](Screens-setup-de.md#outputs)). `outbind_to_slots()` schreibt eine Kopie als
PWM-Slot mit 50Hz und einem Kanal, dem ersten Kanal des S.BUS-Slots plus dem
Kanal des Pins minus 1, und ohne Kanalbudget; `outbind_from_slots()` liest einen
PWM-Slot mit einem Kanal im Bereich des S.BUS-Slots als Kopie zurück und lehnt
eine Page mit zwei Kopien eines Kanals ab. `test_out_copy` hält die Page für
jeden der 8 Kanäle, das Annehmen beider Slots durch die Bank in jeder
Reihenfolge, den Round-Trip und das Entfernen des S.BUS-Pins;
`test_outputs_screen_copy` und `test_picker_screen_copy` halten die Liste im
Raster und auf dem Board.

### Die INA3221-Map und ihre Fenster

SENSE_MAP (0x35), SENSE_LIMIT (0x36), SENSE_WIN_A (0x37) und SENSE_WIN_B
(0x38) haben [eine eigene Seite](LinkSensors-de.md): bis zu 4 INA3221 und
ihre 12 Kanäle, der FAST-Kanal, dem SERVO_WIN und eine Messung auf
SERVO_SENSE folgen, wie SENSE eine geltende Map spiegelt, die Stromgrenzen,
das Fenster jedes Kanals, und der Flash-Record über zwei Pages.

### Identifier

Ein 29-Bit-Extended-Identifier trägt die ganze Adresse; ein Read oder ein
READ_HELD ist deshalb ein Frame ohne Nutzdaten.

| Bits | Feld | Breite | Werte |
| --- | --- | ---: | --- |
| 28..26 | Priorität | 3 | 0 control (die Pages CONTROL, LIMITS, FAILSAFE, SUPPLY und PROG_SUPPLY, ihre Quittungen eingeschlossen), 1 normal (darunter SENSE, SERVO_SENSE und TONE), 2 bulk (UPDATE_CTL und UPDATE_DATA); niedriger gewinnt die Arbitrierung |
| 25..22 | op | 4 | 1 READ, 2 WRITE, 3 DATA, 4 ACK (Acknowledge), 5 NACK (Negative Acknowledge), 6 READ_HELD (ab 4.35) |
| 21..14 | page | 8 | Page Map unten |
| 13..11 | Austauschnummer | 3 | 0 ohne Nummer, 1 bis 7 ab 4.37 ([Eine verlorene Antwort](#eine-verlorene-antwort)); Bit 7 bis 5 des 8-Bit-Offset-Felds |
| 10..6 | offset | 5 | erstes Register in diesem Frame, 0 bis 31 |
| 5..0 | count | 6 | Register in diesem Frame, 0..32 |

Die Priorität folgt aus der Page: CONTROL, LIMITS, FAILSAFE, SUPPLY und
PROG_SUPPLY mit ihren Quittungen sind Klasse 0, die Pages des Firmware-Updates
UPDATE_CTL und UPDATE_DATA sind Klasse 2; alles andere ist Klasse 1
(`link_can_priority()`).

### Frames

Ein Frame trägt bis zu vier Register (8 Byte, Little-Endian). Jeder Frame
trägt seinen eigenen Offset und Count; eine Antwort über mehr als vier
Register besteht also aus mehreren unabhängigen Frames in beliebiger
Reihenfolge, und ein verlorener Frame kostet einen Registerbereich. Der
Host-Poller kennt das angefragte Fenster und ist fertig, sobald jedes
Register eingetroffen ist; der Transport setzt nichts zusammen. In den
Nutzdaten steckt keine CRC (Cyclic Redundancy Check, Prüfsumme); es gelten
die 15-Bit-CRC, der Acknowledge-Slot und die Wiederholung von CAN.

Ein NACK trägt seinen Grund in Register 0:

| Wert | Grund |
| ---: | --- |
| 1 | BAD_PAGE |
| 2 | BAD_RANGE: Offset + Count über das Ende der Page hinaus |
| 3 | READ_ONLY |
| 4 | BAD_VALUE |
| 5 | NOT_ARMED |
| 6 | BUSY: die Page nimmt den Wert, und etwas anderes hält vorerst, was er nennt; derselbe Write wird angenommen, sobald es frei ist. Zuerst bei TONE in 4.17 ([Ein belegter Pin am Phasenabgriff](#ein-belegter-pin-am-phasenabgriff)); die Abschnitte der anderen Pages nennen ihre eigenen Fälle, etwa SUPPLY, die Programmier-Pages und POWER. Ab 4.35 auch ein READ_HELD, für dessen Page und Offset nichts behalten ist |

Ein Schreibzugriff gilt ganz oder gar nicht. Jedes Register eines Frames wird geprüft,
bevor eines davon gespeichert wird; ein NACK lässt die Page also genau so, wie
sie war: keines der bis zu vier Register eines Frames wird übernommen, und
keine mit einem Register verbundene Aktion wird ausgeführt. Das Aufheben eines eingerasteten
Failsafe ist eine solche Nebenwirkung.

Ein NACK ist eine Antwort, kein Linkfehler. Das Panel zählt sie in seinem
Link-Bericht (`nack`, [Inbetriebnahme](Bringup-de.md#link-bericht)): eine
Einstellung aus SETUP, die eine Page ablehnt, ist ein NACK je
abgelehntem Wert, einmal geschrieben, bis sich der Wert ändert, und ein Pin,
den eine Page als anderweitig gehalten ablehnt, eines je Angebot alle 5s.

### Die Header der Pages

Die Register jeder Page, oder einer Gruppe von Pages, die zusammengehören,
stehen in einem eigenen Header, `shared/link/include/link_pages_*.h`, mit den
ersten Minors der Page. `link_page_ids.h` enthält die Page-Nummern,
`link_version.h` die Protokollversion und `link_msg.h` die Gründe, die ein NACK
(Negative Acknowledge) trägt. Eine C-Datei bindet den Header jeder Page ein, die
sie nennt, selbst oder über ihren eigenen Header (`x.h` von `x.c`), und keinen
anderen. Ein neues Register übersetzt damit die Benutzer
seiner Page neu, die erhöhte Minor die Dateien, die Versionen vergleichen. Kein
Header bindet alle Pages ein. `tools/check_link_pages.py --check` prüft die
Includes und höchstens 200 Codezeilen je Header; `--write` korrigiert die
Include-Zeilen, auch die eines Branches, der `link_pages.h` einbindet.

### Page Map

| Page | Name | Zugriff | Register |
| ---: | --- | --- | --- |
| 0x00 | IDENTITY | lesen | Protokoll major, Protokoll minor, Firmware major, minor, patch, Board (1 das von Hand verdrahtete RP2350-CAN, 2 der rbmod-Carrier, 3 der Core2350B des Servo Moduls, 4 das Servo Modul(9x); [Boards mit verlöteten Pins](#boards-mit-verlöteten-pins)), Capabilities-Bitmap (Bit 10, `LINK_CAP_LA_IMAGE`, allein: das Logic-Analyser-Image, [Das LA-Image](LogicAnalyser-de.md#das-la-image)) (Fortsetzung unter der Tabelle) |
| 0x01 | STATUS | lesen | 10 Register (seit 4.21; davor 8): Zustand (0 idle, 1 armed, 2 failsafe), Fault-Bitmap, Uptime in ms (zwei Register), angenommene Anfragen (zwei Register), Empfangsfehlerzähler des XL2515, Sendefehlerzähler des XL2515, seit dem Einschalten abgelehnte CAN-Frames (zwei Register, niederwertige Hälfte zuerst; [Abgelehnte Frames](#abgelehnte-frames)) |
| 0x10 | CONTROL | lesen, schreiben | ARM (0 schaltet auf SAFE; 1 schaltet jeden Ausgang auf ARMED; ab 4.18 schaltet 0x0002 die Throttle-Kanäle, 0x0004 die Surfaces und die SERVO-PWM-Programmierports, 0x0006 beide auf ARMED; ein DShot-Programmierport ist ein Throttle (seit 4.28); jeder andere Wert wird mit BAD_VALUE abgewiesen, [Ein Arm für eine Rolle](#ein-arm-für-eine-rolle)), THROTTLE (0..10000, Hundertstel Prozent, und kommandiert jeden Kanal, den CHAN_CFG als Throttle führt, und seit 4.28 jeden DShot-Programmierport), MOTOR_POLES, (Fortsetzung unter der Tabelle) |
| 0x11 | LIMITS | | deklariert, nicht bedient |
| 0x12 | FAILSAFE | | deklariert, nicht bedient |
| 0x13 | CHANNELS | lesen, schreiben | ein Kommando je Ausgangskanal, 0..1000 des Kanalwegs; die Kanäle 1 bis 8. Ein Lesen gibt das zuletzt geschriebene Kommando, oder was die Bank nach dem Start, nach einem Failsafe und für einen Kanal mit geänderter Rolle hält: die Ruhelage der Rolle, 0 für Throttle und 500 für eine Ruderfläche |
| 0x20 | BENCH | lesen | Spannung (10mV), Strom (10mA), Leistung (W), Drehzahl (min⁻¹), Temperatur des ESC (Electronic Speed Controller, Motorregler) und des Motors (0,1°C, vorzeichenbehaftet), Ladung (mAh), Energie (0,1Wh), Minimalspannung, Maximalstrom, Maximalleistung, Maximaldrehzahl, Flags |
| 0x21 | reserviert | | nicht vergeben; nicht wiederzuverwenden |
| 0x22 | OUTPUTS | lesen, schreiben | je Slot: Treiber (0 keiner, 1 PWM (Pulsweitenmodulation), 2 PPM (Pulspositionsmodulation), 3 DShot, 4 bidirektionales DShot, und seit 4.52 5: S.BUS), Pin, erster Kanal und Kanalzahl in einem Register, Rate in Hz (kbit/s für beide DShot-Treiber; 71 oder 143 für S.BUS); die Slots 1 bis 8 zu vier Registern. Ein Slot gibt jede Folge der Kanäle 1 bis 16 aus; ab 4.41 wird eine Folge über Kanal 16 hinaus mit BAD_VALUE abgelehnt |
| 0x23 | CHAN_CFG | lesen, schreiben | je Kanal: Rolle (0 throttle, 1 surface), Slew (Tausendstel der Spanne je Sekunde, 0 bis 3000, 0 = sofort; ein höherer Wert wird mit BAD_VALUE abgelehnt und nichts wird gespeichert (seit 4.16); ein Slew über 3000, den ein älterer Build im Flash des IOmcu hinterlassen hat, startet als 3000), minimaler und maximaler Puls in µs, 400 bis 2500 und auf einem Kanal, den ein PWM-Slot ausgibt, höchstens dessen Frame minus 1µs (seit 4.16); die Kanäle 1 bis 8 zu vier Registern |
| 0x24 | CATALOGUE | lesen | die eigenen Pins der Platine, je ein Register: GPIO-Nummer (General-Purpose Input/Output) in 6 Bit, die daneben aufgedruckte Pad-Nummer in 6, was ihn hält in 4 (0 frei, 1 Heartbeat, 2 CAN, 3 Flash, 4 Debug, 5 Sensor, 15 sonstiges); 32 Slots, und eine Pad-Nummer von 0 heißt, in diesem Slot ist kein Pin |
| 0x25 | SHAPE | lesen | wo diese Pads liegen: Umriss-Breite und -Höhe in 0,01mm, die Ecke, an der Pad 1 sitzt, und die Pads in einer Reihe gepackt als (Ecke << 8) \| je Reihe, das Raster in 0,01mm und der Abstand von der Kante zur Mitte einer Pad-Reihe. Zwei Reihen auf einem Raster, nummeriert von Pad 1 weg entlang seiner Kante und zurück entlang der gegenüberliegenden. Alles null, wenn der IOmcu keine Form für seine Platine hat — dann wird sie gelistet und nicht gezeichnet |
| 0x26 | ARTWORK | lesen | was die Zeichnung der Platine ist, 9 Register (seit 4.20; davor 7): Blöcke Nutzdaten (0, wenn der IOmcu keine trägt), Breite und Höhe des Umrisses in 0,01mm, Format (0 keines, 2 die Zeichnung der Platine; 1, ein RGB565-Foto, liefern nur 4.19 und älter), Nutzdatenlänge in zwei Registern, eine CRC (zyklische Redundanzprüfung) über die gesamten Nutzdaten mit Startwert null und ein FNV-1a-Hash (Fowler-Noll-Vo) über sie in zwei Registern, die niederwertige Hälfte zuerst. [Die Zeichnung der Platine](#die-zeichnung-der-platine) hat das Layout |
| 0x27 | ART_DATA | lesen, schreiben | die Zeichnung selbst: Register 0 schreiben, um den Block zu nennen, dann die Page lesen. Register 0 liest den gerade bedienten Block zurück, Register 1 bis 31 tragen 62 Bytes davon. Ein Block rückt beim Lesen nicht vor, eine verlorene Antwort wird also erneut angefordert statt übersprungen |
| 0x28 | PADS | lesen | die Pads, die keine Pins sind, je ein Register: die Pad-Nummer in 6 Bit, was es ist in 2 (0 kein Pad und die Liste endet, 1 Masse, 2 eine Versorgung, 3 keines von beiden) und die Spannung in 8 Bit zu Zehntelvolt. Null Volt bei einer Versorgung heißt, sie ist keine feste Spannung — das ist nicht dasselbe wie die 0V einer Masse. 32 Slots, in Pad-Reihenfolge |
| 0x29 | SERVO | lesen, schreiben | Register 0: die Frame Rate in Hz des PWM-Ziels, das `TARGET` von PROG nennt, 40 bis 560, oder 0 für seine eigene Rate. Mit den Standard-Servoports als Ziel: jeder PWM-Ausgang, dessen erster Kanal die Rolle surface hat, 0 für die eigene Rate jedes Slots aus OUTPUTS; mit BAD_VALUE abgewiesen, und nichts ändert sich, wenn ein PWM-Slice damit zwei Raten hätte, und solange sie nicht 0 ist, ebenso ein Schreiben auf CHAN_CFG oder OUTPUTS, das das täte (seit 4.1) (Fortsetzung unter der Tabelle) |
| 0x2A | SUPPLY | lesen, schreiben | ein WeAct PD Power Mini V1 Buck an einem PIO-UART (PIO: Programmable Input/Output) auf zwei Pins des IOmcu (seit 4.3). Register 0 bis 3, ein Frame: Freigabe, der GPIO, der sendet (zum DM des Moduls), und der, der empfängt (sein DP), und die UART-Baudrate-Einstellung des Moduls, 0 bis 6 für 9600, 19200, 38400, 57600, 115200, 230400 und 460800 Baud, oder 7 (seit 4.4), um sie zu finden: der UART versucht nach jedem WHO_AM_I ohne gültige Antwort die nächste Rate, beginnend bei 19200, bis ein Modul einmal geantwortet hat; (Fortsetzung unter der Tabelle) |
| 0x2B | SENSE | lesen, schreiben | zwei I2C-Strommonitore (I2C: Inter-Integrated Circuit) an einem Bus auf zwei Pins des IOmcu, ein TI INA228 im Leistungspfad des ESC und ein TI INA3221 an der Servoversorgung (seit 4.7). Register 0 bis 3, ein Frame: Freigabe (Bit 0 INA228, Bit 1 INA3221, Bit 2 der Ausgangsencoder AS5600 seit 4.9), der SDA-GPIO, der SCL-GPIO und der Takt, 400kHz und kein anderer Wert: bei 100kHz dauert ein Lesezugriff 480 bis 750µs, und der 1-ms-Zeitplan des IOmcu passt nicht (Fortsetzung unter der Tabelle) |
| 0x2C | SERVO_SENSE | lesen, schreiben | die Kanäle des INA3221 und eine Bewegung, gemessen auf dem Takt des IOmcu (seit 4.7). Register 0 bis 11, nur lesen, vier je Kanal ab CH1: mittlerer Strom (mA, vorzeichenbehaftet), höchster Strom (mA, vorzeichenbehaftet), mittlere Busspannung (mV) und niedrigste Busspannung (mV) über das letzte 50-ms-Fenster, die Spannung auf der Lastseite des Shunts. Register 12, nur lesen: die Fensternummer modulo 65536; ein Lesen beendet kein Fenster (Fortsetzung unter der Tabelle) |
| 0x2D | TONE | lesen, schreiben | die Beeps eines ESC, gehört an einer Motorphase über einen Vorwiderstand und eine Z-Dioden-Klemme an einem GPIO des IOmcu, gestempelt von einer PIO-State-Machine mit 26,7ns (seit 4.8). Register 0 bis 3, ein Frame: Freigabe (Bit 0), der GPIO (Standard 22, Pad 29), der tiefste gehörte Ton in Hz (50 bis 2000, Standard 400) und der höchste (über dem tiefsten, bis 6900, Standard 6500) (Fortsetzung unter der Tabelle) |
| 0x2E | BIND_CFG | lesen, schreiben | eine vorbereitete CHAN_CFG-Page, die nicht gilt (ab 4.10): die Register und die Wertregeln von CHAN_CFG. [Eine Bindung als Ganzes](#eine-bindung-als-ganzes) beschreibt die drei Pages |
| 0x2F | BIND_OUT | lesen, schreiben | eine vorbereitete OUTPUTS-Page, die nicht gilt (ab 4.10): die Register und die Wertregeln von OUTPUTS |
| 0x30 | BIND | lesen, schreiben | Register 0 `COMMIT` (ab 4.10): ein Schreiben der CRC-16 der 64 vorbereiteten Register von BIND_CFG und BIND_OUT setzt beide vorbereiteten Pages in Kraft oder keine, mit CHAN_CFG_HI und OUTPUTS_HI, wie sie in Kraft sind; abgelehnt mit BAD_VALUE für einen anderen Wert und für eine Page, die ihre eigenen Regeln ablehnen. Liest die CRC dessen, was vorbereitet ist (Fortsetzung unter der Tabelle) |
| 0x31 | SERVO_WIN | lesen | die letzten 4 vollständigen 50-ms-Fenster von INA3221 CH1, das neueste zuerst (seit 4.11). Register 0: die Nummer des neuesten Fensters modulo 65536. Register 1: Bit 0 ein Fenster hat sich geschlossen, Bit 7 das Bit der Messung der Bewegung für eine Messung am Ende des Bereichs. Register 2 und 3: Zustand und Zähler der Messung von SERVO_SENSE (Fortsetzung unter der Tabelle) |
| 0x32 | `KST` | lesen, schreiben | die Servo-Programmier-Page: das Programmierprotokoll für KST- und Chaservo-Servos auf einem Programmierport (seit 4.12; ein Port und die Versorgung seit 4.13). Ein Lesen gibt 32 Register: Zustand, Flags und Port, `SEQ`, Operation und Frames, Ergebnis und Abweisung, das fehlerhafte Register, 4 Registermasken, den Fingerprint, die gemessene Halbzelle und Antwortverzögerung und das Servo-Image in 16 Registern (Fortsetzung unter der Tabelle) |
| 0x33 | PROG | lesen, schreiben | die Programmierports (seit 4.13): 28 Register, vor 4.26 24. Die Zahl der Ports, Flags, der Pulsschalter und das Ziel des Servotesters in den Registern 0 bis 3, dann 5 Register je Port für 4 Ports: Pin, Kommando, Slew und die zwei Endpunkte, dann die FUNC jedes Ports in 24 bis 27 (seit 4.26). [Die Programmierports](#die-programmierports) nennt die Regeln. Pin, Slew, Endpunkte und FUNC werden im Flash des IOmcu gehalten |
| 0x34 | `HITEC` | lesen, schreiben | rohe Transaktionen der Hitec-Servoleitung auf einem Programmierport (seit 4.23). Ein Lesen gibt 32 Register: Zustand, Flags und Port, `SEQ`, Operation und Zahl der Transaktionen, Ergebnis und Abweisung, Anzahl und Flags des Mitschnitts, das Ergebnis des Dekoders, den dekodierten Wert, `VIEW`, die empfangenen Bytes in 8 Registern und in 16 Registern die Startzeiten der Bytes oder den Lauf (Fortsetzung unter der Tabelle) |
| 0x35 | SENSE_MAP | lesen, schreiben | bis zu 4 INA3221 an 0x40 bis 0x43 auf dem Bus von SENSE (seit 4.25). Register 0 die bestückten Bauteile, Bit a für 0x40 + a; 1 `FAST`, der Kanal, der alle 1ms gelesen wird (0 bis 11, 0xFF keiner); 2 bis 13 der Shunt jedes Kanals in 0,1mΩ (0 aus, 50 bis 10000); 14 bis 25 was jeder Kanal misst (0 nichts, 0x01 bis 0x08 die Ausgangskanäle 1 bis 8, 0x40 bis 0x47 die Ausgangskanäle 9 bis 16 seit 4.41, 0x10 bis 0x13 ein Programmierport, 0x20 die Versorgung, 0x30 bis 0x32 eine eigene Schiene der Platine seit 4.33); (Fortsetzung unter der Tabelle) |
| 0x36 | SENSE_LIMIT | lesen, schreiben | eine Stromgrenze je Kanal von SENSE_MAP (seit 4.27); der IOmcu markiert eine überschrittene Grenze, das Panel behandelt sie als Fehler. Register 0 bis 11 die Grenze jedes Kanals in mA (0 keine, 1 bis 32767), im Flash des IOmcu gehalten; nur lesbar: 12 `OVER`, Bit c ein Fenster von Kanal c über seiner Grenze seit dem letzten Lesen des Registers, das es löscht; 13 `OVER_COUNT`, Kanal-Fenster über der Grenze, modulo 65536; 14 und 15 reserviert. 16 Register. [Die INA3221-Map und ihre Fenster](LinkSensors-de.md#sense_limit) nennt die Regeln |
| 0x37 | SENSE_WIN_A | lesen | das letzte 50-ms-Fenster der Kanäle 0 bis 5 (seit 4.25): die Fensternummer, Flags, und 5 Register je Kanal: mittlerer und höchster Strom (mA, mit Vorzeichen), mittlere und niedrigste Busspannung (mV), Flags. Jedes Schreiben wird mit READ_ONLY abgewiesen. Nichts wird gehalten |
| 0x38 | SENSE_WIN_B | lesen | das der Kanäle 6 bis 11, wie SENSE_WIN_A (seit 4.25) |
| 0x39 | PROG_SUPPLY | lesen, schreiben | die eigene Versorgung der Programmierports auf einem Board, das sie mit einem Pin des IOmcu schaltet: GPIO 21 des rbmod-Carriers, der Enable seines 5V-Abwärtswandlers M7 (seit 4.32). Register 0: Ausgang, 1 ein, 0 aus. Ein ON wird ohne lebenden Heartbeat mit NOT_ARMED abgelehnt, und mit BAD_VALUE auf einem Board ohne den Schalter und solange ein Programmierport die Versorgung hält (Fortsetzung unter der Tabelle) |
| 0x3A | `ESC_WIRE` | lesen, schreiben | die Einstellungen eines ESC über seinen Signaldraht auf dem Pin eines Throttle-Slots oder DShot-Ports (seit 4.34): Zustand, Leitung, Ergebnis, Operationen ([Die Pages für ESC-Einstellungen](LinkEsc-de.md)) |
| 0x3B | `ESC_DATA` | lesen, schreiben | der Block von Page, Entwurf, Name oder Textwerten, den `ESC_WIRE` nennt, 64B (seit 4.34) |
| 0x3C | CHANNELS_HI | lesen, schreiben | die Kanäle 9 bis 16, wie CHANNELS (seit 4.41): Register c ist Kanal c + 9 |
| 0x3D | CHAN_CFG_HI | lesen, schreiben | die Kanäle 9 bis 16, wie CHAN_CFG (seit 4.41): vier Register je Kanal. Bevor etwas geschrieben ist und nach einem Speichersatz der Version 8 oder älter ist jeder Kanal eine Ruderfläche mit 1000 bis 2000µs |
| 0x3E | OUTPUTS_HI | lesen, schreiben | die Slots 9 bis 16, wie OUTPUTS (seit 4.41): vier Register je Slot. Beide Pages werden als eine Bank beurteilt: ein Pin oder ein Kanal, den zwei Slots nennen, wird abgelehnt, gleich auf welcher Page sie stehen |
| 0x3F | BIND_CFG_HI | lesen, schreiben | eine CHAN_CFG_HI-Page, vorbereitet und nicht in Kraft (seit 4.41), wie BIND_CFG |
| 0x40 | BIND_OUT_HI | lesen, schreiben | eine OUTPUTS_HI-Page, vorbereitet und nicht in Kraft (seit 4.41), wie BIND_OUT |
| 0x41 | PASS | lesen, schreiben | die Durchleitung des Servo Moduls und ihre Pulsmessung (Board 3 seit 4.41, Board 4 seit 4.46; Board 1 und 2, Board 4 vor 4.46 und das Konsolen-Image des Servo Modul(9x) lehnen sie mit BAD_PAGE ab): Register 0 bis 8 `SOURCE` von Kanal k (0 OFF, 1 PASS-THROUGH, 2 BENCH), 9 bis 17 `IN_US`, der letzte Puls an Eingang k in µs, 18 bis 26 `OUT_US`, der letzte Puls an Ausgang k wie gemessen, 27 `LOST` (Bit k: Eingang k verloren), 28 `WINDOW`, 29 `FLAGS`, 30 `GLITCH` (Bit k: ein Glitch an Eingang k) (Fortsetzung unter der Tabelle) |
| 0x42 | PASS_STAT | lesen, schreiben | die Zähler der Messung (Board 3 seit 4.41, Board 4 seit 4.46): Register 0 bis 8 `PERIOD`, die Rahmenperiode von Eingang k in µs, 9 bis 17 `MISSED`, 18 bis 26 `FRAMES`, 27 RESET, 28 `GLITCHES`. Register 27 nimmt Schreiben; die übrigen lehnen es mit READ_ONLY ab |
| 0x43 | POWER | lesen, schreiben | der Hauptschalter der Servoschiene und die 9 Portschalter des Servo Moduls (seit 4.41, Board 3 und 4; Board 1 und 2 lehnen sie mit BAD_PAGE ab): Register 0 RAIL (0 oder 1), 1 FITTED (Bit k ein Schalter an Port k; 0 ohne die Schalter), 2 PORT_ON (Bit k Port k an, wie getrieben), 3 PORT_WANT (Bit k das Panel verlangt Port k), 4 TRIPPED (Bits 0 bis 8 das Critical-Alert-Flag von Kanal k, Bit 9 CRIT_N low, Bit 10 ein Schalter in thermischer Abschaltung, Bit 11 ein Auslösen von SENSE_LIMIT), (Fortsetzung unter der Tabelle) |
| 0x44 | `YGE_PROG` | lesen, schreiben | Programmierung für YGE-ESCs über das Telemetriekabel des ESC an einem Programmierport (seit 4.42): Zustand, Leitung, Ergebnis, die Identität der gelesenen Kopie, Operationen ([Programmierung für YGE-ESCs](LinkYge-de.md)) |
| 0x45 | `YGE_DATA` | lesen, schreiben | 32 Werte der gelesenen Kopie, des Entwurfs oder der zuletzt empfangenen Tabelle, der Block, den `YGE_PROG` nennt (seit 4.42) |
| 0x46 | `LA_CTL` | lesen, schreiben | der Logic Analyser des Prüfstands (seit 4.43): 22 Register mit Zustand, SEQ und Ablehnung des letzten Befehls, Format, Span, Maske, Rate, Anzahl, Trigger, Länge, CRC-32, Blöcke, Nummer und Flags des Captures; ein Befehl in den Registern 0 bis 3 und eine Anfrage, bereitgelegt in 4 bis 19 ([Die Pages des Logic Analysers](#die-pages-des-logic-analysers)) |
| 0x47 | `LA_DATA` | lesen, schreiben | der gehaltene Capture, 62 Byte je Block: Register 0 der Block, geschrieben, um ihn zu nennen, Register 1 bis 31 seine Bytes (seit 4.43) |
| 0x48 | `RX_CTL` | lesen, schreiben | der Bus eines Empfängers an einem Programmierport (seit 4.51; Boards 1 und 2): Zustand, Leitung, Port, Bus, Zähler, die Kommandos OPEN, CLOSE, ABORT und STOP und die Bestätigung eines Blocks; Bus 7, das PPM-Summensignal, seit 4.57; Bit 8 von `BUS`, auf dem IOmcu decodierte Frames, seit 4.59 ([Empfängerbus an einem Programmierport](LinkRx-de.md)) |
| 0x49 | `RX_DATA` | lesen | der älteste noch nicht bestätigte Block empfangener Bytes, 62 Bytes: Register 0 seine Sequenznummer, 0 wenn keiner wartet, Register 1 bis 31 seine Bytes (seit 4.51) |
| 0x4A | `SBUS_CTL` | lesen, schreiben | der S.BUS-Ausgang (seit 4.52; Boards 1 und 2): Register 0 `FLAGS` (Bit 0 CH17, Bit 1 CH18, seit 4.56 Bit 2 bis 3 die Skala, geschrieben), 1 `FRAMES` und 2 `NOT_SENT` (gelesen, modulo 65536), 3 `SERVO` (der Kanal, den Sweep und Hold ansteuern, geschrieben) ([S.BUS-Ausgang](#sbus-ausgang)) |
| 0x4B | `RX_PASS` | lesen, schreiben | die Kanäle eines Bus-Empfängers auf den PWM-Ausgängen, auf dem IOmcu decodiert (seit 4.55; Boards 1 und 2): Zustand, Flags, Bus, Zähler, `ENABLE` (Bit 0 EIN, Bit 1 bis 2 die S.BUS-Skala seit 4.56), und die `MAP` der Bank-Kanäle 1 bis 16 ([Bus-Empfänger auf den PWM-Ausgängen](LinkRx-de.md#bus-empfänger-auf-den-pwm-ausgängen-rx_pass)) |
| 0x4C | `BUSTEL_CTL` | lesen, schreiben | ein Telemetriesensor an einem Programmierport (seit 4.62; Boards 1 und 2): Zustand, Port, Bus, Sensor-ID, die gefundenen IDs, Zähler und die Kommandos OPEN, CLOSE, SEARCH, STOP und RESUME ([Telemetriesensor an einem Programmierport](LinkTelemetry-de.md)) |
| 0x4D | `BUSTEL_DATA` | lesen | sein neuester Strom und seine neueste Spannung mit ihrem Alter und der Abstand zwischen Messungen (seit 4.62) |
| 0x4E | `RX_FRAME` | lesen | der neueste Frame einer SUMD- oder CRSF-Leitung, auf dem IOmcu decodiert (seit 4.59; Boards 1 und 2): 32 Register, Frame-Zähler, Flags, Bus und Kanalzahl, Länge, Alter, Fehlerzähler, der Funkbericht, die Kanäle 1 bis 16 in us und die Bytes 64 bis 71; ein Lesen ab Register 0 hält den Frame für beide Pages fest ([Decodierte Frames](LinkRx-de.md#decodierte-frames-rx_frame-und-rx_fraw-ab-459)) |
| 0x4F | `RX_FRAW` | lesen | die Bytes 0 bis 63 des Frames, den `RX_FRAME` festhält, Low-Byte zuerst: 32 Register (seit 4.59) |
| 0x50 | BOARD | lesen, schreiben | nur Board 2 (seit 4.61): Register 0 `REV`, die Version des rbmod-Carriers, 1 V1 oder 2 V2. Im Flash gespeichert; 2 ohne gespeicherten Wert ([BOARD](#board)) |
| 0xE0 | `CONSOLE` | lesen, schreiben | nur in Debug-Konsolen-Builds (`IOMCU_CONSOLE`); das Konsolen-Image des Servo Moduls(9x) ist das eine veröffentlichte Image damit: [Die Prüfstandskonsole](BenchConsole-de.md#über-den-link-ohne-usb-am-iomcu) |
| 0xF0 | UPDATE_CTL | lesen, schreiben | das Firmware-Update des IOmcu selbst (seit 4.22; über Majors eingefroren): 32 Register. Version, Zustand, Fehler, Slot, Sektoren je Slot, nächster Block, Größe des Images, dann das Kommando in Register 8 mit bis zu 3 Argumenten und ein SHA-256-Digest in Register 16 bis 31. Ein Schreiben, das kein Kommando ist, wird mit READ_ONLY abgelehnt. [Firmware-Update über den Link](#firmware-update-über-den-link) hat die Regeln. Nichts wird behalten |
| 0xF1 | UPDATE_DATA | lesen, schreiben | die 64 Byte des aktuellen Blocks, in jedem Register das niederwertige Byte zuerst (seit 4.22; über Majors eingefroren): 32 Register. FINISH nimmt den erwarteten SHA-256 aus Register 0 bis 15. Nichts wird behalten |

**0x00 IDENTITY, Fortsetzung:** Seit 4.41 hat die Page 9 Register: Register 7 die Revision des Chips (SYSINFO CHIP_ID Bits 31 bis 28: 2 bei einem RP2350 A2, 3 bei A3 und A4) und Register 8 die Version seines Boot-ROMs (2 bei A2, 3 bei A3, 4 bei A4), beide 0 auf Board 1 und 2. Seit 4.50 hat sie 10: Register 9 `FIRMWARE_RC`, N von `MAJOR.MINOR.PATCH-rcN`, 1 bis 255, 0 bei einem endgültigen Release; ein Lesen davon vor 4.50 wird mit BAD_RANGE abgelehnt. Das Panel liest Register 0 bis 6 von jedem IOmcu, Register 9 von einem IOmcu seiner Major ab 4.50

**0x10 CONTROL, Fortsetzung:** CLEAR (0x5AFE schreiben, um das Failsafe zu verlassen). Register 0 bis 2 sind der Frame, der auf ARMED schaltet

**0x29 SERVO, Fortsetzung:** Mit einem Programmierport als Ziel: nur der Pin dieses Ports, 0 für 50Hz (seit 4.19, [Die Frame Rate des Ziels](#die-frame-rate-des-ziels)). Ebenso abgewiesen, wenn ein PWM-Ausgang oder ein pulsender Programmierport damit einen Endpunkt hätte, der länger als sein Frame ist (seit 4.16, [Ein Puls nicht länger als sein Frame](#ein-puls-nicht-länger-als-sein-frame)). Eine Änderung von `TARGET` setzt Register 0 auf 0 (seit 4.19). Register 1 bis 4, ein Frame: ein Sweep der Surfaces, Kurve (0 gestoppt, 1 Rechteck, 2 Sinus, 3 Dreieck), Geschwindigkeit in Tausendstel Zyklen je Sekunde (50 bis 5000), Amplitude in Befehlseinheiten zu jeder Seite der Mitte (0 bis 500), Haltezeit an jedem Ende in ms (0 bis 5000); ein Sweep startet oder ändert sich nur, wenn alle vier zusammen geschrieben werden, sonst mit BAD_VALUE abgewiesen, und bei einem Prüfstand in SAFE oder nur für Throttle in ARMED mit NOT_ARMED (seit 4.18); 0 in Register 1 allein hält ihn an, und 4 allein hält jede Surface dort, wo ihr Ausgang gerade ist, unter denselben Regeln für das Schalten auf SAFE und 500ms. Ein Sweep, der beim Beginn des Haltens läuft, behält seine Phase (seit 4.6): wie weit er in der Kurve war, und damit seinen Punkt, sein Verweilen und die erreichten Enden; einer, der seine Bewegungen gemacht hat, wird in der Mitte gehalten, auf der er endete. Ein Schreiben wird an der Page gemessen, wie der nächste Durchlauf des IOmcu sie in diesem Moment hinterließe: ein Sweep nach seiner letzten Bewegung, 500ms ohne Schreiben oder Schalten auf SAFE ist beendet, auch wenn das Schreiben vor dem Durchlauf bedient wird, der ihn beendet. 5 allein (RESUME, seit 4.6) setzt diesen Sweep ab der behaltenen Phase fort; die Surfaces werden sofort wieder entlang der Kurve angesteuert und fahren mit ihrer eigenen Rate von dort hin, wo sie gehalten wurden. RESUME wird mit BAD_VALUE abgewiesen, wenn keine Phase behalten ist (beim Beginn des Haltens lief kein Sweep, oder das Halten endete durch ein Schreiben von 0, eine darübergeschriebene Kurve, ein Schalten auf SAFE, 500ms ohne Schreiben oder einen Neustart), und wenn Register 2 bis 5 etwas anderes lesen, als der angehaltene Sweep fährt; mit NOT_ARMED bei einem Prüfstand in SAFE oder nur für Throttle in ARMED. Ein IOmcu mit 4.5 weist 5 mit BAD_VALUE ab. Register 5: wie viele Enden ein danach gestarteter Sweep erreicht, bevor er anhält, 0 für kein Ende. Register 6, nur lesen: die Enden, die der Sweep erreicht hat. Ein Sweep hält bei einem Schreiben von 0, beim Schalten auf SAFE und wenn er 500ms nicht geschrieben wurde an und lässt jede Surface dort, wo ihr Ausgang gerade ist; Wiederholen hält seine Kurve am Laufen, und ein Sweep, der seine Bewegungen gemacht hat, startet durch Wiederholen nicht neu (seit 4.2). Nichts wird gespeichert: Nach einem Neustart des IOmcu steht überall 0

**0x2A SUPPLY, Fortsetzung:** mit BAD_VALUE abgewiesen bei einem Pin, der reserviert, an einen Ausgang gebunden oder der andere Pin ist, und bei jeder Änderung, solange der Ausgang an verlangt ist oder an sein kann (Bit 6 der Flags). Seit 4.5 wird eine Änderung, nachdem ein Modul geantwortet hat, quittiert und zurückgehalten: Register 0 bis 3 lesen die geltende Verdrahtung, und Flag-Bit 8 ist gesetzt, bis eine nach der Änderung gesendete Zustandslesung des Moduls antwortet, höchstens etwa 1,2s; zeigt sie den Ausgang aus, wird die Änderung übernommen, zeigt sie ihn an oder schlägt sie fehl, wird sie abgewiesen, und Bit 9 ist gesetzt bis zum nächsten Schreiben von Register 0 bis 3. Eine solche Änderung kommt allein, ohne Register 4 bis 6, und ein ON wird mit BAD_VALUE abgewiesen, solange eine zurückgehalten wird. Ein Host älter als 4.5, der die Verdrahtung währenddessen noch einmal schreibt, wird quittiert, und das Zurückhalten geht weiter. Die Pins gehören keinem Ausgang, solange sie gehalten werden. Register 4 bis 6, ein Frame: Ausgang (1 an) und die Sollwerte in mV und mA, bis 20000mV und 3000mA; ein ON wird ohne lebenden Heartbeat mit NOT_ARMED abgewiesen, ebenso solange eine eben geschriebene Verdrahtung noch nicht im Flash ist (gespeichert wird 400ms nach dem letzten Schreiben), und der Ausgang geht aus, wenn der Heartbeat ausbleibt. Register 7 bis 16, nur lesen: Flags (Bit 0 online, Bit 1 Ausgang an, Bits 3..2 Modus 0 normal, 1 Konstantstrom, 2 Überstrom, Bit 4 ein Ausgang, der nicht schalten wollte, Bit 5 Sollwerte, die nicht übernommen wurden, Bit 6 ein Ausgang, der an ist oder an sein kann (an gelesen, ein ON noch nicht bestätigt oder ein OFF, das einem Modul geschuldet ist, das aufgehört hat zu antworten), Bit 7 ein Ausgang, den das Modul selbst abgeschaltet hat, während ON verlangt war; aus gehalten, bis OUTPUT mit 0 geschrieben wird; seit 4.5 Bit 8 eine Verdrahtungsänderung, die auf eine Zustandslesung wartet, und Bit 9 eine, die diese Lesung abgewiesen hat, Bit 10 ein Ausgang, abgeschaltet, weil der Eingang des Moduls bei 2 Lesungen hintereinander unter dem Sollwert plus 500mV lag; aus gehalten, bis OUTPUT mit 0 geschrieben wird, Bit 12 die mV des Eingangs wurden vor 1500ms oder mehr gelesen, während das Modul auf den Rest antwortet; das Register behält den letzten Messwert, und ein IOmcu-Image, das das Bit nicht kennt, liest 0, seit 4.13 Bit 11 ein Programmierport hält die Register 4 bis 6: ein Schreiben, das kein OFF ist, wird mit BAD_VALUE abgewiesen (seit 4.15 jede Änderung eines Sollwerts; davor ein ON und ein Heben der Spannung), siehe [Der Programmierport für Servos von KST und Chaservo](LinkKST-de.md); seit 4.31 wartet ein OFF, das geschrieben wird, während Bit 11 gesetzt ist, auf das Schreiben des Ports in den Speicher des Servos, höchstens 10.000ms nach dem OFF, und das eigene ON des Ports wird danach abgewiesen, bis Bit 11 erlischt, siehe [Sicherheit, Die Versorgung eines Programmierports](Safety-de.md#die-versorgung-eines-programmierports)), mV und mA am Ausgang, die zurückgelesenen Sollwerte, Zustand und mV des Eingangs, genommene Messungen und fehlgeschlagene Transaktionen modulo 65536, und (seit 4.4) die Rate in Gebrauch, 0 bis 6, oder 7, solange AUTO keine gefunden hat. Register 17 (seit 4.4), allein als 1 geschrieben, bei verlangtem Ausgang aus und eingeschaltetem Netzteil, startet das Modul neu (SYSTEM_RESET), sobald es geantwortet hat und sein Ausgang aus gelesen wird; es liest 0. Solange Bit 11 gesetzt ist, wird es mit BUSY abgewiesen; Firmware bis v0.24.1-rc6 nimmt es dann an. Die Verdrahtung wird im Flash des IOmcu gehalten und beim Start mit abgeschaltetem Ausgang gefahren, damit ein Modul, das an blieb, nach einem Neustart abgeschaltet wird; der Befehl wird nicht gespeichert

**0x2B SENSE, Fortsetzung:** Der Zeitplan liest INA3221 CH1 mit 1000Hz, CH2 und CH3 abwechselnd mit je 500Hz, die Busspannung jedes Kanals alle 24ms (41,7Hz), Strom und Spannung des INA228 mit je 500Hz, seine Chip-Temperatur, Mask/Enable des INA3221 und das zurückgelesene Konfigurationsregister jedes Bauteils (seit 4.11) mit je 25Hz und DIAG_ALRT, ENERGY und CHARGE des INA228 mit 50Hz. Beide Module tragen Pull-ups an SDA und SCL, und die liegen parallel: der DAOKAI-INA3221 hat 10kΩ nach VS (3,3V); Wert und Schiene der Pull-ups des MATEK-INA228 sind unbekannt. Der Gesamtwert muss über etwa 1kΩ bleiben: ein I2C-Ausgang zieht 3mA bei 0,4V, und (3,3V − 0,4V) / 3mA sind 967Ω. Unter 10kΩ verkürzt er die Anstiegszeit: die Grenze von 300ns bei 400kHz erlaubt mit 10kΩ allein 35pF Buskapazität, mit weniger mehr. SDA und SCL sind das Paar eines I2C-Blocks (`link_sn_pins_pair()`): die GPIO-Nummer von SDA ist modulo 4 gleich 0 oder 2 (SDA von I2C0 oder I2C1 in der GPIO-Funktionstabelle des RP2350), die von SCL modulo 4 gleich 1 oder 3 auf demselben Block ((GPIO / 2) modulo 2), beide GPIO 0 bis 47. Standard sind GPIO 16 und GPIO 17; der Sensorbus von Board 4 ist GPIO 4 und GPIO 1. Register 4 bis 7, ein Frame: die Adresse des INA228, 0x40 bis 0x4F (Standard 0x45, die des MATEK I2C-INA-BM ab Werk; seine Lötbrücken geben 0x44 oder 0x41); sein Shunt in µΩ, 50 bis 20000 (Standard 200); der Strom, auf den sein Bereich eingestellt ist, in 0,1A, 10 bis 3000 (1,0 bis 300,0A, das Auslegungsmaximum des Prüfstands; Standard 2048). Das Maximum wählt nur ADCRANGE: 1, solange die Shuntspannung dabei höchstens 40,96mV beträgt, 0 bis 163,84mV, und darüber wird das Schreiben abgewiesen. CURRENT_LSB ist der Schritt des Shunt-ADC geteilt durch den Shunt (78,125 nV oder 312,5 nV durch R), damit begrenzen CURRENT und die Shuntspannung gemeinsam, und SHUNT_CAL ist in beiden Bereichen 4096. Ein Shunt, dessen Vollausschlag im gewählten Bereich 2000A übersteigt, wird ebenfalls abgewiesen; unter 81,92µΩ gilt also nur ADCRANGE 1. Die Regel ist die des Treibers, `ina228_calibrate()`; Register 7 das Front-End der INA228-Platine (seit 4.63, davor reserviert): Bit 0 bis 14 der Spannungsfaktor in 0,001, 0 für 1,000 oder 1000 bis 10000 (1,000 bis 10,000), mit dem der IOmcu Spannung, Leistung und Energie des INA228 malnimmt; Bit 15 gesetzt, wenn der Laststrom von IN- nach IN+ fließt, was das Vorzeichen von Strom, Ladung und Energie dreht. Beides ist in jedem Messwert des INA228 auf SENSE und BENCH enthalten. Register 8 bis 11, ein Frame: die Adresse des INA3221, 0x40 bis 0x43 (Standard 0x40); sein Shunt in 0,1mΩ, 50 bis 10000 (5mΩ bis 1Ω, Standard 1000, die 0,1Ω, die bis 1,638A messen); die gelesenen Kanäle, Bits 0..2 für CH1 bis CH3, mindestens einer, solange er freigegeben ist (Standard CH1); Register 11 reserviert. Die reservierten Register lesen 0 und nehmen nur 0. Mit BAD_VALUE abgewiesen: ein Wert außerhalb seines Bereichs, SDA und SCL nicht das Paar eines Blocks, was auch immer ENABLE hält, bei freigegebenem Bauteil ein Pin, der reserviert, an einen Ausgang gebunden oder von SUPPLY gehalten ist, beide Bauteile auf einer Adresse, solange beide freigegeben sind, und jede Änderung bei einem Prüfstand in ARMED; ein Schreiben der geltenden Konfiguration wird angenommen. Ein Frame, der kein Paar ist, wird angenommen: ENABLE 0 mit SDA oder SCL 0, so schreibt ein Panel nicht gesetzte Pins. Die Pins gehören keinem Ausgang, solange eines der Bauteile freigegeben ist, und ein Schreiben auf OUTPUTS, das einen davon bindet, wird abgewiesen. Register 12 bis 25, nur lesen: Flags (Bit 0 INA228 online, Bit 1 seine letzte Identitätslesung war die eines INA228, Bit 2 an seiner Adresse antwortet etwas anderes, Bit 3 ein Strom lag im letzten 50-ms-Fenster oder seit dem Schalten des Laufs auf ARMED am Ende seines Bereichs, Strom und Leistung in BENCH oder ihre Spitzen sind dann Grenzen und keine Werte; Bits 4 bis 6 dieselben drei für den INA3221; Bit 8 der Bus ist auf seinen Pins offen, Bit 9 SDA oder SCL wird low gehalten und wird freigetaktet; Leitungen, die im Ruhezustand low sind und innerhalb von 50µs an den eigenen Pad-Pull-ups von 32 bis 86kΩ steigen, hält nichts (Pins ohne angeschlossenes Bauteil und ohne Pull-up), sie lassen Bit 9 frei, und die Bauteile antworten nicht), die Adressen, die beim letzten Scan geantwortet haben (Bit n für 0x40 + n), DEVICE_ID des INA228 und Die-ID des INA3221 wie gelesen, fehlgeschlagene Transaktionen modulo 65536, die Chiptemperatur des INA228 in 0,1°C (vorzeichenbehaftet) und DIAG_ALRT, seine Ladung in 0,01mAh (vorzeichenbehaftet, 32 Bit, Register 19 und 20, niederwertiges zuerst) und Energie in 0,01Wh (32 Bit, Register 21 und 22, niederwertiges zuerst) seit dem Schalten des Laufs auf ARMED, die Telemetriespannung (10mV) und der Telemetriestrom (10mA) des ESC selbst und ihre Gültigkeitsbits (Bit 0 Spannung, Bit 1 Strom). Register 26 bis 30, nur lesen, seit 4.9: Flags, RAW ANGLE, MAGNITUDE, Zähler und Ruhezeit in ms des Ausgangsencoders (siehe unten). Register 31, nur lesen, seit 4.11: `RESETS`, die zurückgesetzt gefundenen Strommonitore, der INA228 im Low-Byte und der INA3221 im High-Byte, je modulo 256 ([Der Fenster-Ring](#der-fenster-ring)); ein IOmcu mit 4.10 oder älter liest 0. Register 0 bis 11 werden im Flash des IOmcu gehalten

**0x2C SERVO_SENSE, Fortsetzung:** Register 13, nur lesen: Bits 0..2 das Fenster eines Kanals enthält Messungen, Bits 4..6 eine davon lag am Ende des Bereichs (163,8mV über dem Shunt), womit mittlerer und höchster Strom dieses Kanals Untergrenzen sind, Bit 7 dasselbe für die Messung der Bewegung. Register 14 bis 17, ein Frame: eine Messung, Bit 7 gesetzt, der INA3221-Kanal in Bits 0..1, nur CH1 (2 und 3 werden abgewiesen; das Feld bleibt für einen Kanal, der später schnell genug gelesen wird), und in Bits 8..10 der Ausgangskanal (0 bis 7), dessen nächstes geändertes Kommando die Zeitmessung startet, oder mit gesetztem Bit 11 (seit 4.13) der Programmierport in diesen Bits ([Die Programmierports](#die-programmierports)); der Haltestrom, bei dem die Bewegung endet, in mA, vorzeichenbehaftet, -32768 bis 32767 (seit 4.11; davor 0 bis 32767, ein größerer Wert abgewiesen); die Schwelle für Bewegung und das Band für Ankunft, je 1 bis 32767mA. Ein ARM der Messung ist der ganze Frame und startet eine laufende Messung neu. 0 in Register 14 bricht die Messung ab, Zustand 0 idle, und wird nie abgewiesen; der Prüfstand und seine Ausgänge bleiben, wie sie sind; am Anfang des Frames geschrieben, werden die anderen drei nicht gespeichert. Mit BAD_VALUE abgewiesen: jedes andere Schreiben, das nicht der ganze Frame ist, andere Bits in Register 14, ein Wert außerhalb seines Bereichs, ein anderer Kanal als CH1 oder einer, den SENSE nicht liest, und ein Ausgangskanal, der keine Surface an einem PWM-Slot ist, den der IOmcu gebunden hat (ein Pin, dessen Compare-Register ein anderer Pin hält, ist es nicht); mit NOT_ARMED bei einem Prüfstand in SAFE oder nur für Throttle in ARMED (seit 4.18). Ein Prüfstand, der aufhört, die Surfaces zu treiben, beendet eine nicht fertige Messung. Register 18 bis 24, nur lesen: der Zustand (0 idle, 1 armed, 2 wartet auf Bewegung, 3 bewegt sich, 4 angekommen, 5 an einem Endanschlag eingeschwungen, 6 zu spät: Bewegung und keine Ankunft innerhalb von 3000ms plus der Verzögerung des Strommessers, 7 unerkannt: keine Bewegung in dieser Zeit, 8 verloren: der INA3221 hat aufgehört zu antworten, oder binnen 3000ms nach dem ARM der Messung kam keine PWM-Flanke), fertige Messungen modulo 65536, die Zeit vom PWM-Frame mit dem neuen Puls bis zur Bewegung und bis zur Ankunft in 0,1ms, aufgelöst auf das Abtastintervall von CH1, 1ms, höchster und mittlerer gefilterter Strom der Bewegung (mA, vorzeichenbehaftet) und die Zahl der Messungen darin. Nichts wird gespeichert: Nach einem Neustart des IOmcu steht überall 0

**0x2D TONE, Fortsetzung:** Register 4 bis 7, ein Frame: die Tonhöhenänderung in Prozent, die ohne Stille einen neuen Beep beginnt (0 trennt nur an Stille, höchstens 50, Standard 8), die Stille, die einen Beep beendet, in ms (1 bis 100 und mindestens die Periode des tiefsten Tons, Standard 3), die Tonperioden, die einen Beep ausmachen (1 bis 64, Standard 3), und Register 7 reserviert. Das reservierte Register liest 0 und nimmt nur 0. Mit BAD_VALUE abgewiesen: ein Wert außerhalb seines Bereichs, eine Kombination, die der Detektor ablehnt (eine Stille, die kürzer ist als die Periode des tiefsten Tons), und, solange der Tap freigegeben ist, ein GPIO hinter der Bank (63), von der Platine reserviert oder ein ADC-Pin (ADC: Analog-Digital-Wandler): GPIO 26 bis GPIO 29 des RP2350A und GPIO 40 bis GPIO 47 des RP2354B, die nicht fehlertolerant sind, sowie jeder GPIO an einem IOmcu, dessen Core 1 beim Booten nicht gestartet ist (bis zu einem Neustart läuft keine Erfassung). Mit BUSY abgewiesen (seit 4.17; davor BAD_VALUE), solange der Tap freigegeben ist: ein GPIO, der an einen Ausgang gebunden oder von SENSE, SUPPLY oder einem Programmierport gehalten ist, und eine Erfassung, die der IOmcu vorerst nicht starten kann (Core 1 in einem Durchlauf, oder keine PIO-State-Machine und kein DMA-Kanal übrig neben den Ausgängen und der Versorgung) ([Ein belegter Pin am Phasenabgriff](#ein-belegter-pin-am-phasenabgriff)). Der GPIO gehört keinem Ausgang, solange der Tap freigegeben ist, und ein Schreiben auf OUTPUTS, SENSE oder SUPPLY, das ihn nimmt, wird abgewiesen. Eine Änderung wird in ARMED wie in SAFE angenommen: der Tap ist ein Eingang und treibt nichts. Register 8 bis 12, nur lesen: Flags (Bit 0 die Erfassung läuft, Bit 1 der Tap ist freigegeben und sein Pin konnte nicht genommen werden, Bit 2 der Erfassungsring oder die FIFO der State Machine ist seit Beginn der Erfassung übergelaufen, Bit 3 eine Folge von Bursts läuft, Bit 4 das letzte Fenster enthielt einen Ton), die Fensternummer modulo 65536 (Fenster zu 8ms), der Ton des letzten Fensters in 0,1Hz (0 für keinen) und die Tonperioden darin, und die Nummer des neuesten Beeps. Der IOmcu hält die letzten 64 Beeps und nummeriert sie von 1 bis 65535, dann wieder ab 1; die neueste Nummer ist vor dem ersten Beep 0. Register 13, EVT_SEL, ist das einzige beschreibbare Register nach Register 7 und wird nicht gespeichert: die Nummer des Beeps, den die Register 14 bis 21 zeigen. Ein Lesen verbraucht keinen Beep, eine auf dem Link verlorene Antwort verliert also nichts. Register 14 bis 21, nur lesen: noch einmal EVT_SEL, solange dieser Beep unter den 64 ist, sonst 0, wobei Register 15 bis 21 0 lesen; der erste Anstieg des Beeps in ms seit Beginn der Erfassung (32 Bit, Register 15 und 16, niederwertiges zuerst); seine Länge bis zur letzten Flanke in 0,1ms; seine mittlere Tonhöhe in 0,1Hz; seine Bursts; der Träger, mit dem er zerhackt war, in 100-Hz-Schritten (0 nicht zerhackt); Flags (Bit 0 er begann bei einer Tonhöhenänderung ohne Stille davor, Bit 1 er endete bei einer). Register 22 und 23, nur lesen: verlorene Beeps und Lows unter 500ns, die der Detektor ignoriert hat, je modulo 65536. Der 8-µs-Hold-off der Erfassung entfernt jedes Low unter 8µs, bevor der Detektor es sieht; Register 23 liest deshalb am Tap 0. Die Erfassung beginnt, wenn der Tap freigegeben wird oder sein Pin wechselt, und leert dann die 64. Register 0 bis 6 werden im Flash des IOmcu gehalten, und der Tap startet beim Booten. Solange der Tap gesperrt ist, ist der Pin ein Eingang mit eingeschaltetem Pull-down (32 bis 86kΩ), und der bleibt an, solange der Tap läuft. Auf dem Stepping A2 des RP2350 hält der interne Pull-down einen offenen Pin nicht auf Low (Erratum RP2350-E9, etwa 2,2V); der externe Pull-down von 8,2kΩ des Abgriffs nach GND hält ihn

**0x30 BIND, Fortsetzung:** Register 1 `WHY` (ab 4.38), nur lesbar: die Ursache des letzten abgelehnten Schreibens an CHAN_CFG, OUTPUTS, BIND_CFG, BIND_OUT oder BIND, und 0, sobald ein späteres Schreiben an CHAN_CFG, OUTPUTS oder BIND angenommen ist. 1 ein Registerwert außerhalb der Regeln seiner Page; 2 ein `COMMIT`, der nicht die CRC der vorbereiteten Pages nennt; 3 die ESC_WIRE-Page hält einen Ausgang; 4 eine Rolle, ein Throttle-Kanal oder ein Slot ändert sich bei ARMED; 5 auf einer Platine mit gelöteten Pins ein Slot neben den Servoausgängen; 6 Pin, Bank-Kanal oder PWM-Slice eines Programmierports; 7 ein Pin des PD mini der Versorgung; 8 ein Pin des Sensorbus; 9 der Pin des Phasenabgriffs; 10 ein PWM-Slice, den eine Ruderfläche mit anderer Pulsrate teilt; 11 ein Endpunkt länger als der Frame seines PWM-Slots; 12 ein Treiber wurde nicht gebunden (keine PIO-State-Machine, kein Instruktionsspeicher, kein DMA-Kanal oder PWM-Slice frei, oder der Pin abgewiesen); 13 die Slots lassen dem UART der Versorgung keinen PIO-Block. Ein Schreiben darauf wird mit BAD_RANGE abgelehnt. Register 2 `COMMIT_ALL` (ab 4.41): ein Schreiben der CRC-16 der 128 Register von BIND_CFG, BIND_OUT, BIND_CFG_HI und BIND_OUT_HI setzt alle vier in Kraft oder keine, nach den Regeln von `COMMIT`; liest die CRC der vier

**0x31 SERVO_WIN, Fortsetzung:** Dann 4 Einträge zu 6 Registern, Eintrag k ab Register 4 + 6 k für Fensternummer Register 0 - k: mittlerer, höchster und niedrigster Strom (mA, vorzeichenbehaftet), mittlere und niedrigste Busspannung (mV) und Flags (Bit 15 mit dieser Nummer hat sich ein Fenster geschlossen, Bit 8 Strommessungen, Bit 9 Spannungsmessungen, Bit 10 eine Messung am oberen Ende des Bereichs, Bit 11 eine am unteren, Bits 0 bis 7 die Messungen an einem Ende, bei 255 gehalten). Eine Messung am Ende des Bereichs zählt mit dem Ende des Bereichs. Jedes Schreiben wird mit READ_ONLY abgewiesen. [Der Fenster-Ring](#der-fenster-ring) nennt die Regeln. Nichts wird gehalten

**0x32 KST, Fortsetzung:** Die Schreibseite umfasst 29 Register: das Kommando in 0 bis 3, gesendet als ein Frame; das bereitgestellte Image, die Unlock-Menge und die Start-Prüfsumme in 4 bis 24; die Auswahl der Image-Ansicht in 25; Versorgungsspannung und -strom eines ENTER in 26 und 27; und die Wartezeit LEAVE_MS in 28. [Der Programmierport für Servos von KST und Chaservo](LinkKST-de.md) nennt die Regeln. Nichts wird gehalten

**0x34 HITEC, Fortsetzung:** Ein Schreiben nimmt 24: das Kommando in den Registern 0 bis 3, ein Frame, die bereitgestellte Transaktion, Dekoder und Sollwerte eines POWER in 4 bis 21, `VIEW` in 22 und den Empfangsmodus einer Leitung der D-Serie in 23 (seit 4.24). [Der Programmierport für Servos von Hitec](LinkHitec-de.md) nennt die Regeln. Nichts wird gehalten

**0x35 SENSE_MAP, Fortsetzung:** nur lesbar: 26 bis 29 die Die-ID jedes Bauteils, 30 Flags, 31 reserviert. Die Register 0 bis 25 hält der IOmcu im Flash. Solange die Map in Kraft ist, spiegeln Bit 1 von ENABLE und die Register 8 bis 10 von SENSE sie. [Die INA3221-Map und ihre Fenster](LinkSensors-de.md) nennt die Regeln

**0x39 PROG_SUPPLY, Fortsetzung:** Ein OFF wird immer genommen; während ein Port in den Speicher des Servos schreibt, wartet es auf das Ende des Schreibens, höchstens 10.000ms nach dem OFF, und das eigene ON des Ports wird danach abgelehnt, bis der Port loslässt. Der Ausgang geht aus, wenn der Heartbeat endet oder der Link verstummt, und ein OFF wartet auf das Ende eines Frames, den ein Port auf der Leitung hat, höchstens 12ms. Register 1 bis 3, nur lesen: Flags (Bit 0 das Board hat den Schalter, Bit 1 der Pin schaltet die Versorgung ein, Bit 2 ein Programmierport hält sie, Bit 3 das OFF des Panels wartet auf das Schreiben eines Ports), der schaltende GPIO (255 ohne) und die Spannung in mV (5000 auf dem Carrier, 0 ohne). Register 4, Panel: eine 1, allein geschrieben, sagt, dass das Panel die Page kennt; ohne lebenden Heartbeat mit NOT_ARMED abgelehnt, mit BAD_VALUE für jeden anderen Wert; es liest sich 0 ab jedem Start und ab jedem Verlust des Heartbeats. Ein Programmierport schaltet die Versorgung nur ein, solange es 1 liest, also bekommen die Ports eines Panels vor 4.32 sie nie; das Panel schreibt es, sobald ein Lesen 0 findet. Nicht gespeichert: bei jedem Start aus. Auf dem Carrier schalten die Ports für KST und Hitec diese Versorgung statt des PD mini

**0x41 PASS, Fortsetzung:** Register 0 bis 8 nehmen Schreiben; die übrigen lehnen es mit READ_ONLY ab. [Die Pages PASS und PASS_STAT](#die-pages-pass-und-pass_stat) nennt die Regeln

**0x43 POWER, Fortsetzung:** 5 BEC (Bit k Port k las bei der letzten BEC-Prüfung 500mV oder mehr). Register 0 und 3 nehmen Schreiben; die übrigen lehnen es mit READ_ONLY ab. Board 4 ab 4.44: 6 `RAIL_MV`, 7 `STATE`, 8 `REASON`, 9 `VIN_MV`, 10 `RAIL_V_MV`, 11 `HB_PAUSE`, 12 CHECK; Register 6 nimmt Schreiben ([POWER auf Board 4](#power-auf-board-4)). Board 3 und 4 ab 4.45: 13 `PORT_SET` und 14 `PORT_CLR`, nur schreiben, lesen sich 0; Board 3 liest 0 bei 6 bis 12 und lehnt Schreiben dort mit BAD_RANGE ab. Board 4 ab 4.49: 15 `RAIL_MA`, nur lesen, und 16 bis 24 `CRIT_MA` der Ports 0 bis 8, lesen und schreiben. [Die Page POWER](#die-page-power) nennt die Regeln

Fault-Bitmap: Bit 0 Link still, Bit 1 Überstrom, Bit 2 Übertemperatur, Bit 3
Stall, Bit 4 Heartbeat ausgeblieben, Bit 5 Protokollversion abweichend,
Bit 6 der Flash-Speicher des IOmcu ist für diesen Start aus (seit
4.7): sein zweiter Core hat sich nicht für die Flash-Sperre angemeldet,
also wird nichts gespeichert, und über den Link geschriebene
Konfigurationen laufen bis zu einem Neustart aus dem RAM, oder das letzte
Speichern ist gescheitert
([Ein Speichern, das scheitert](#ein-speichern-das-scheitert)), Bit 7 der
eigene Watchdog des IOmcu hat ihn neu gestartet (seit 4.39): Core 0 hat
seine Hauptschleife 500ms nicht durchlaufen, der Neustart hat jeden Ausgang
freigegeben, und das Bit ist vom Start danach bis zu einem CLEAR gesetzt
([Sicherheit](Safety-de.md#schleifen-watchdog-des-iomcu)). Ein älterer
IOmcu hat keinen solchen Watchdog und setzt Bit 7 nie. Bit 8 (seit 4.41,
nur Board 3): der Chip ist älter als das Stepping RP2350 A4, und der IOmcu
treibt nichts ([Das Stepping des Chips](#das-stepping-des-chips)); vom
Start bis zu einem Neustart gesetzt. Auf Board 3 steht Bit 1 für die Bits
0 bis 9 und 11 von TRIPPED der Page POWER und Bit 2 für ihr Bit 10,
solange sie gesetzt sind.
Faults bleiben gesetzt, bis sie gelesen und gelöscht werden; Bit 6 bleibt
bis zu einem Neustart gesetzt, nach einem gescheiterten Speichern, bis das
nächste beginnt; scheitert auch dieses, ist es wieder gesetzt. Bit 0 setzt
voraus, dass über den Link mindestens eine Anfrage gelaufen ist: der
IOmcu ist wach, bevor das Panel pollt, und das Warten auf die erste
Anfrage ist keine Stille.

Capabilities-Bitmap: Bit 0 ESC-Ansteuerung, Bit 1 ESC-Telemetrie, Bit 2
Servo-PWM, Bit 3 Servo-Strommessung, Bit 4 Akkumessung, Bit 5 Empfängerbus,
Bit 6 Vibrationssensor und Indeximpuls, Bit 7 Zellenmonitor, Bit 8
Programmierung, Bit 9 Programmierung für YGE-ESCs (seit 4.42), Bit 11 der S.BUS-Ausgang
(seit 4.52), Bit 12 ein Telemetriesensor an einem Programmierport (seit 4.62), Bit 13 auf dem IOmcu decodierte Empfänger-Frames (seit 4.59). Das
Panel leitet daraus die Markierungen im Menü ab. Bits 3
und 4 beschreiben die konfigurierte Messung: Bit 3 den INA3221, Bit 4 den
INA228, unabhängig davon, ob die konfigurierten Bauteile antworten (seit
4.7). Schreibzugriffe auf SENSE können diese Fähigkeiten ändern. Gilt
SENSE_MAP, bestimmen dessen überwachte Kanäle die Fähigkeit zur
Servostrommessung. Nach einem Schreiben auf SENSE liest das Panel die
Fähigkeiten erneut. Ob ein Bauteil antwortet, melden die FLAGS von SENSE und
BENCH-Bit 5, die das Panel regelmäßig abfragt. Die
Page TONE fügt kein Bit hinzu.

Das rpm-Register trägt 0 bis 65.535rpm. Bei einer Drehzahl über 65.535rpm
steht 65535 darin und Flag-Bit 2 ist gelöscht: eine Grenze, kein Messwert.
Eine Drehzahl, die nichts gemessen hat, steht als 0 mit gelöschtem Bit 2
darin. Das Register der höchsten rpm liest 65535 für eine Spitze über
65.535rpm, mit gesetztem Flag-Bit 8 (seit 4.40): eine Grenze, kein
Messwert. Mit gelöschtem Bit 8 ist es die Spitze, 65535 für genau
65.535rpm. Das Panel zeigt beide Grenzen als `>65535` und protokolliert
die der Drehzahl. Ein IOmcu mit Firmware 0.23.14 oder älter meldet eine
Drehzahl über 65.535rpm als 65535 mit gesetztem Bit 2. Ein IOmcu mit 4.39
oder älter setzt Bit 8 nie: Das Panel zeigt seine höchste Drehzahl von
65535 als 65.535rpm.

BENCH-Flags: Bit 0 Spannung gültig, Bit 1 Strom gültig, Bit 2 Drehzahl
gültig, Bit 3 Temperatur des ESC gültig, Bit 4 Temperatur des Motors gültig,
Bit 5 Spannung, Strom und Leistung sind die des INA228 und nicht die
Telemetrie des ESC (seit 4.7), Bit 6 Ladung und Energie sind die Zähler des
INA228, beim Schalten dieses Laufs auf ARMED gelöscht, und das Bauteil hat
durchgehend geantwortet (seit 4.7), Bit 7 simuliert, Bit 8 die höchste
Drehzahl liegt über 65.535rpm, und ihr Register ist eine Grenze (seit
4.40), Bit 9 der Strom des INA228 ist -0,5A oder weniger (seit 4.63). Die
Register für Strom und Leistung tragen kein Vorzeichen: Mit gesetztem Bit 9
steht 0 darin, Bit 1 bleibt gesetzt, weil das Bauteil antwortet, und die 0
ist kein Messwert. Das Panel dieses Builds zeigt dafür `<-0.5A` und keine
Leistung. Ohne Bit 6 zählt ein
Panel Ladung und Energie selbst aus dem Strom; mit Bit 6 zeigt das Panel
dieses Builds die des INA228, in den Schritten von 0,01mAh und 0,01Wh der
SENSE-Page aus einem Lesen jünger als 100ms, ab 100ms nach Laufbeginn. Die beiden Temperaturen haben getrennte Bits, weil sie aus
verschiedenen Quellen stammen und eine davon meist nicht verfügbar ist: ein ESC
meldet seine eigene Temperatur über die erweiterte DShot-Telemetrie und weiß
nichts über den Motor, den er treibt. Bis Protokoll 3.0 galt Bit 3 für beide;
die Trennung erforderte deshalb einen Major-Wechsel. Dieser IOmcu lässt
Bit 7 gelöscht und meldet nur verfügbare Messwerte. Das Panel verwendet das
mit SIMULATION gekennzeichnete Modell nur, wenn kein IOmcu antwortet.

MOTOR_POLES ist die Magnetzahl des geprüften Motors: eine gerade Zahl
zwischen 2 und 42 oder null für eine unbekannte Zahl. Ein bidirektionaler
DShot-ESC meldet elektrische Perioden, ohne die Polzahl des Motors zu kennen.
Der IOmcu benötigt die Polzahl zur Berechnung der mechanischen Drehzahl.
Bei null meldet er keine Drehzahl. Das Panel sendet sie aus der Einstellung `Motorpole`,
sobald ein IOmcu zu antworten beginnt, erneut bei jeder Änderung der
Einstellung und im Frame, der auf ARMED schaltet, ob eine Änderung offen ist oder
nicht. Ein unbeantworteter Schreibzugriff bleibt offen und wird beim
nächsten 50-ms-Poll wiederholt. Ein abgelehnter Zugriff wartet dagegen auf
die nächste Änderung oder den nächsten Link-Aufbau; eine unveränderte
Wiederholung würde erneut abgelehnt. Der Schutz bei null greift für eine nie gesendete Zahl, nicht
für eine veraltete: jede Zahl, die die Einstellung zulässt, liegt im Bereich,
den die Page annimmt.

Die Endpunkte der Gaskanäle, die Einstellungen `Leerlaufpuls` und
`Vollgaspuls`, gehen über CHAN_CFG und nicht im Frame, der auf ARMED schaltet.
Das Panel sendet sie, wenn ein IOmcu zu antworten beginnt, nach jeder
Änderung und nach jeder Zuordnung, sobald die Änderung 300ms geruht hat, bei
einem Poll, dessen Schreiben von ARM = 0 quittiert wurde: es liest die Page,
schreibt sie nur, wenn die Gaskanäle abweichen, und prüft die gespeicherten
Register aus der Bestätigung. Ein unbeantworteter Lese- oder Schreibzugriff
bleibt offen. Ein abgelehntes Lesen, ein abgelehntes Schreiben,
ein Leerlaufpuls, der nicht mindestens 100us unter dem Vollgaspuls liegt, oder eine Quittung, deren
Gaskanäle ein anderes Paar enthalten, beendet die Wiederholungen mit einem
Hinweis und
sperrt das Schalten auf ARMED, bis eine Änderung, eine Zuordnung oder ein
Link-up das Paar in Kraft bringt. Solange sie bei bestehendem Link offen oder
gesperrt sind, schreibt das Panel kein Schalten auf ARMED und nennt den Grund,
von `Pulsbereich noch nicht an den IOmcu gesendet. Schalte neu ein.` bis
`Kein Pulsbereich vom IOmcu. Aktualisiere die IOmcu-Firmware, dann schalte neu ein.`; [Ein Pulsbereich unterwegs](Safety-de.md#ein-pulsbereich-unterwegs)
hat die Regeln und die Texte. Die Regel ist die des Panels: Der IOmcu übernimmt ein
Schreiben von CHAN_CFG, bevor er es quittiert, und hat keine eigene Regel für
eine Änderung, die er nicht empfangen hat.

Der IOmcu verweigert einen Pin, den er nicht treiben darf — die
Safety-Leitung, die Pins des CAN-Controllers, GPIO 23, GPIO 24, GPIO 25 und GPIO 29 (vom
Modul belegt, nicht herausgeführt) und jede Nummer über GPIO 29 — auf der
OUTPUTS- und der SUPPLY-Page gleichermaßen. Ein OUTPUTS-Schreibzugriff wird mit BAD_VALUE
abgewiesen, wenn die Hardware einen Slot nicht binden kann: wegen eines
solchen Pins oder weil der Phasenabgriff oder der UART der Versorgung die
benötigte PIO-State-Machine, den Instruktionsspeicher oder einen DMA-Kanal belegt;
die geltenden Slots bleiben, und nichts wird gespeichert. Ab 4.38 liest
das Register `WHY` von BIND die Ursache, 12 für einen Slot, den die Hardware
nicht binden kann, und OUTPUTS zeigt sie in seiner Begründungszeile
(`KEIN PLATZ FÜR NOCH EIN PROTOKOLL: SCHALTE EINS AUS`). [DShot und die
Output-Treiber](DShot-de.md) hat den Rest.

Einträge in CHAN_CFG und OUTPUTS werden ganz geschrieben, vier Register auf
einmal. Der Pulsbereich eines Kanals ist standardmäßig 1000..2000µs;
Endpunkte außerhalb von 400..2500µs werden mit BAD_VALUE abgewiesen, ebenso
ein Endpunkt, der länger ist als der Frame des PWM-Ausgangs, der ihn ausgibt
([Ein Puls nicht länger als sein Frame](#ein-puls-nicht-länger-als-sein-frame)). Ein
Kommando außerhalb seines Bereichs wird begrenzt. Zwei Slots auf einem Pin
oder zwei Slots, die denselben Kanal ausgeben, werden abgewiesen. Über das
Schalten auf ARMED entscheidet der IOmcu: ein Schreiben von ARM wird mit
NOT_ARMED abgewiesen, solange der Link im Failsafe ist, dem Heartbeat nicht
vertraut wird oder der Arm-Latch gesetzt ist.

Solange der Prüfstand ARMED ist (die Bank treibt, oder das Register ARM
ist gesetzt), wird ein Schreiben auf OUTPUTS, das irgendein Register ändert,
mit BAD_VALUE abgewiesen, ebenso ein Schreiben auf CHAN_CFG, das die Rolle
eines Kanals ändert oder Rolle, Slew oder Endpunkte eines Kanals mit der
Rolle Throttle. Slew und Endpunkte einer Surface werden in ARMED angenommen,
ebenso ein Schreiben der geltenden Page; ein Schreiben der
geltenden OUTPUTS-Page bindet nichts neu. Die Regel steht in
`outputs_chan_cfg_armed_check()` und `outputs_slots_armed_check()`, unter
`test_link_pages`.

Der Arm-Latch und die Ablehnung in ARMED ändern kein Register und
keinen Frame und tragen deshalb keine eigene Protokollversion. Was eine
Gegenstelle sieht, die ohne sie gebaut wurde:

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| älter | dieser Stand | der Link kommt hoch und der Prüfstand schaltet auf ARMED: dieses Panel schreibt vor jedem Schalten auf ARMED CLEAR. Sein erstes Schalten auf ARMED nach einem STOP kann einmal mit NOT_ARMED abgewiesen werden, weil es feste 100ms wartet; die Ablehnung lässt den Latch gesetzt, und das zweite Halten schaltet auf ARMED. Ein ARM = 1, das es nach einem Neustart des IOmcu schreibt, wird abgewiesen, und bei ihm ist ein Stopp gesetzt |
| dieser Stand | älter | der Link kommt hoch und der Prüfstand schaltet auf ARMED. Das Panel stoppt an der Flanke, an der der Link ausfällt; ein Neustart, den es bemerkt, schaltet also nichts auf ARMED. Ein Neustart, den es nicht bemerkt (die Anfrage wird wiederholt, bis der IOmcu wieder antwortet), wird vom nächsten Poll wieder auf ARMED geschaltet, wie zwischen zwei älteren Ständen. Ein Heartbeat, dem kürzer als ein Poll-Abstand nicht vertraut wurde, setzt dort keinen Latch |
| ein anderer Host | dieser Stand | ein ARM ohne CLEAR seit dem Start des IOmcu wird mit NOT_ARMED abgewiesen; ein Schreiben auf CHAN_CFG oder OUTPUTS wie oben wird mit BAD_VALUE abgewiesen, solange ARM gesetzt ist |

Das Panel schaltet mit zwei Transaktionen auf ARMED. CLEAR geht zuerst und allein:
der IOmcu prüft ARM gegen sein Failsafe, bevor er ein CLEAR aus
demselben Frame anwendet, also wird ein Frame mit beidem genau dann mit
NOT_ARMED abgewiesen, wenn das Clear nötig war. Danach gehen ARM, THROTTLE
und MOTOR_POLES als ein Frame mit drei Registern ab Offset 0, sodass der
IOmcu den Lauf mit der Polzahl beginnt, die das Panel gesendet hat,
oder ihn nicht beginnt. Jeder Poll alle 50ms danach schreibt ARM und
THROTTLE; eine während eines Laufs geänderte Polzahl geht beim nächsten Poll
mit einem eigenen Schreibzugriff. Die Regeln der Page (der Throttle-Bereich, die
Polzahl, die CLEAR-Magic, ARM im Failsafe abgewiesen, und dass eine
Ablehnung nichts speichert) stehen in `shared/link/link_control.c`, unter
`test_link_pages`. Ob der Prüfstand auf ARMED schalten darf und was den Latch setzt
und löst, steht in `shared/safety/safety_gate.c`, unter `test_safety_gate`.

Vor dem CLEAR wartet das Panel, bis der IOmcu dem Heartbeat vertraut:
100ms nach dem vollendeten Halten liest es einmal je Durchlauf von 5ms das
Register 1 von STATUS, bis Bit 4 gelöscht ist, höchstens 200ms länger. Der
IOmcu füllt die Register 0 und 1 von STATUS beim Lesen.

### Ein Arm für eine Rolle

Ab 4.18 legt das Register ARM fest, welche Rollen auf ARMED geschaltet werden. Die Rolle
eines Kanals ist die aus CHAN_CFG: throttle oder surface. Ein
SERVO-PWM-Programmierport ist eine Surface, ein DShot-Programmierport ein
Throttle (seit 4.28).

| ARM | Name | Treibt |
| ---: | --- | --- |
| 0x0000 | kein Name | nichts: ein Schalten auf SAFE |
| 0x0001 | `LINK_ARM_ALL` | jeden Ausgang, wie ein IOmcu vor 4.18 bei jedem Wert außer 0 |
| 0x0002 | `LINK_ARM_THROTTLE` | die Slots, deren Kanäle Throttles sind: Motoren und ESCs; und die DShot-Programmierports (seit 4.28) |
| 0x0004 | `LINK_ARM_SURFACE` | die Slots, deren Kanäle Surfaces sind, und die SERVO-PWM-Programmierports mit gesetztem `PWM`-Bit |
| 0x0006 | beide Rollen-Bits | jeden Ausgang, wie 0x0001 |

Jeder andere Wert wird mit BAD_VALUE abgewiesen und ändert nichts. Er wird
vor dem Failsafe geprüft und setzt daher keinen Arm-Latch. Ein Kanal einer
Rolle, die der Arm nicht umfasst, bleibt in seiner Ruhe, und sein Slot gibt
keinen Puls aus: ein PWM-Pin bleibt low, ein DShot-Slot (digital shot)
sendet keinen Frame. Ein PPM-Slot (Pulspositionsmodulation) trägt alle seine
Kanäle in einem Frame; er läuft, solange der Arm einen davon umfasst, die
anderen in ihrer Ruhe.

Vor einem Wechsel der freigegebenen Rollen muss auf SAFE geschaltet werden. Solange ARM einen Wert
ungleich 0 hält, wird ein Schreiben eines anderen Werts ungleich 0 mit
BAD_VALUE abgewiesen und ändert nichts; dasselbe noch einmal wird angenommen.
Das Panel schreibt zuerst ARM = 0 und den neuen Wert, wenn sich die Leitung
stabilisiert hat, frühestens nach 100ms. Ein Ausgang, der den Arm verlässt, geht
sofort in seine Ruhe, ohne Slew.

STOP, ein Heartbeat, dem nicht vertraut wird, Link-Stille und der Failsafe
setzen ARM auf 0, gleich welche Rollen es nannte, und die ganze Bank geht in
Ruhe. Arm-Latch, CLEAR und der Frame, der auf ARMED schaltet, sind wie unter
[Kompatibilität](#kompatibilität).

Was die Bildschirme schreiben:

| Bildschirm | ARM |
| --- | --- |
| MOTOR & ESC, dessen PROGRAMMIEREN eingeschlossen (der Stick-Lauf) | 0x0002 |
| SERVO | 0x0004 |

SWEEP, HOLD und RESUME der Page SERVO und eine Messung von SERVO_SENSE
brauchen die Surfaces in ARMED: unter 0x0002 werden sie mit NOT_ARMED
abgewiesen. Eine KST-Sitzung nimmt keinen Port, solange die Bank für
irgendeine Rolle ARMED ist.

Die Regeln sind `link_arm_value_ok()` und `link_control_write()` in
`shared/link/link_control.c`, `outputs_arm_roles()` in
`shared/outputs/outputs.c` und `arming_request_arm_roles()` in
`shared/safety/arming.c`, unter `test_link_pages`, `test_outputs`,
`test_safety_gate` und `test_arming`.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.18 | 4.18 | wie oben |
| 4.18 | 4.17 oder älter | das Panel schreibt 0x0001, und der IOmcu schaltet seine ganze Bank wie vor 4.18 auf ARMED: ein Arm auf dem SERVO-Bildschirm treibt auch die Throttle-Kanäle in ihrer Ruhe, einer auf MOTOR & ESC auch die Surfaces und einen pulsenden Programmierport |
| 4.17 oder älter | 4.18 | dieses Panel schreibt 1, und jeder Ausgang ist ARMED |

### Ein Puls nicht länger als sein Frame

Ab 4.16 passt jeder Endpunkt, den ein PWM-Ausgang (Pulsweitenmodulation)
ausgibt, in seinen Frame. Der längste Puls, den ein Frame trägt, ist die
Periode minus 1µs, abgerundet: der letzte Zählerstand bei 1MHz, der den Pin
1µs auf Low lässt. Die Regel ist `out_pwm_pulse_max()` in
`shared/outputs/out_pwm_map.c`.

| Rate | Periode | Längster Endpunkt |
| ---: | ---: | ---: |
| 560Hz | 1785µs | 1784µs |
| 500Hz | 2000µs | 1999µs |
| 400Hz | 2500µs | 2499µs |
| 399Hz und darunter | 2506µs und mehr | 2500µs, die Obergrenze von CHAN_CFG |

Beurteilt wird die Rate, mit der der Ausgang läuft: Register 0 von SERVO für
einen Slot, dessen erster Kanal die Rolle surface hat, solange dieses
Register nicht 0 ist und die Standard-Servoports das Ziel sind, sonst die
eigene OUTPUTS-Rate des Slots; für den Programmierport, den `TARGET` nennt,
Register 0 von SERVO, oder 50Hz, solange es 0 liest, und 50Hz für jeden
anderen Port ([Die Frame Rate des Ziels](#die-frame-rate-des-ziels)). Ein
Kanal wird nach dem längeren seiner beiden Endpunkte beurteilt, ein
vertauschtes Paar zählt also gleich. PPM- (Pulspositionsmodulation) und
DShot-Slots werden nicht beurteilt: ihre Treiber bauen ihre Frames selbst.

Ein Schreiben, das einen längeren Endpunkt hinterließe, wird mit BAD_VALUE
abgewiesen und ändert nichts:

| Schreiben | Abgewiesen, wenn |
| --- | --- |
| CHAN_CFG (0x23) | ein Endpunkt eines Kanals, den ein PWM-Slot ausgibt, länger ist als der Frame dieses Slots |
| OUTPUTS (0x22) | die Rate eines PWM-Slots für die Endpunkte seines Kanals zu schnell ist |
| BIND (0x30) `COMMIT` | die vorbereitete CHAN_CFG-Page, beurteilt mit der vorbereiteten OUTPUTS-Page, die Regel bricht; jede Page für sich darf es |
| SERVO (0x29) Register 0 | das Ziel (eine Surface oder der Ziel-Programmierport mit gesetztem `PWM`-Bit) mit der Rate einen Endpunkt hätte, der länger als sein Frame ist. 0 wird mit den Standard-Servoports als Ziel ebenso beurteilt: es schickt jede Surface zurück auf die eigene Rate ihres Slots |
| PROG (0x33) `TARGET` | die Änderung die Standard-Servoports verlässt, solange Register 0 von SERVO nicht 0 ist, und ein PWM-Slot zurück auf seiner eigenen OUTPUTS-Rate einen Endpunkt hätte, der länger als dieser Frame ist |
| PROG (0x33) `PWM`, `MIN_US`, `MAX_US` | ein Port, dessen `PWM`-Bit nach dem Schreiben gesetzt ist, einen Endpunkt hat, der länger ist als der Frame der Rate dieses Ports |

Die Prüfungen sind `outputs_pulse_check()`, `outputs_chan_cfg_pulse_check()`
und `outputs_slots_pulse_check()` in `shared/outputs/outputs_pages.c` und
`prog_port_write()` in `shared/outputs/prog_port.c`, unter `test_outputs`,
`test_servo_page` und `test_prog_port`.

Ein Standardservobereich von 1000 bis 2000µs wird bei 499Hz angenommen
und bei 500Hz und 560Hz abgewiesen. Die Rate von SERVO gilt nur für ihr Ziel; mit einem
Programmierport als Ziel wird 560Hz also nur abgewiesen, solange der Puls
dieses Ports eingeschaltet ist und einen Endpunkt über 1784µs hat. Eine
gebundene PWM-Surface behält ihre eigene Rate und wird nicht beurteilt.

Beim Start stellt der IOmcu CHAN_CFG und OUTPUTS aus seinem Flash
wieder her. Ein gespeicherter PWM-Slot, dessen Kanal einen Endpunkt hat, der
länger ist als der Frame der eigenen Rate des Slots, startet ungebunden:
OUTPUTS liest für ihn Treiber 0, wie für einen gespeicherten Slot auf den
Kanälen der Ports. Register 0 von SERVO und die `PWM`-Bits von PROG werden
nicht gehalten und starten bei 0, beim Start wird also nichts weiter
beurteilt.

Der PWM-Treiber (`firmware/iomcu/src/out_pwm.c`) begrenzt einen Pegel oberhalb
des letzten Zählerstands des Frames weiterhin auf diesen Zählerstand. Die
Prüfungen der Pages verhindern, dass ein solcher Wert den Treiber erreicht.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.16 | 4.16 | wie oben. Der SERVO-Bildschirm des Panels hält zwischen zwei Pulsen eine Pause von mindestens 1000µs (500µs für ein Heli-Servo) und erhöht die Rate erst, nachdem der schmalere Bereich angekommen ist; mit OUTPUTS als Ziel verlangt er also keine abgewiesene Kombination. Mit einem Programmierport als Ziel schreibt er nur den Bereich des Ports, und seine Rate wird abgewiesen, solange eine gebundene PWM-Surface einen Endpunkt hat, der länger als der Frame ist; der Bildschirm zeigt dann ABGELEHNT (Fortsetzung unter der Tabelle) |
| 4.16 | 4.15 oder älter | der IOmcu nimmt einen längeren Endpunkt. Sein PWM-Treiber kürzt den Puls auf den letzten Zählerstand des Frames, 1784µs bei 560Hz, während Page, Panel und Log den geschriebenen Endpunkt zeigen. Den Bereich, den das Panel vor einem Puls schreibt, nimmt er wie jedes Schreiben eines Bereichs |
| 4.15 oder älter | 4.16 | der SERVO-Bildschirm verhält sich wie oben. Ein `PWM`-Schreiben auf einen Port wird abgewiesen, solange der Port einen Bereich aus einem früheren Profil hält, der nicht zur Port-Rate passt; dieses Panel liest PROG erneut und schreibt es bei seinem nächsten Durchlauf wieder, und der Port gibt keinen Puls aus, bis ein Kommando ihm einen passenden Bereich geschrieben hat |

**4.16, Fortsetzung:** Vor einem Schreiben, das den Puls eines Ports einschaltet, schreibt das Panel dem Port den Bereich, den der Bildschirm nennt

### Die Frame Rate des Ziels

Ab 4.19 treibt Register 0 von SERVO nur das PWM-Ziel, den Ausgang, den
`TARGET` von PROG für den Servotester nennt:

| `TARGET` | Läuft mit der Rate von SERVO | Läuft mit eigener Rate |
| --- | --- | --- |
| 0, die Standard-Servoports | jeder PWM-Slot, dessen erster Kanal eine Surface ist | jeder andere Slot mit seiner OUTPUTS-Rate; jeder Programmierport mit 50Hz |
| n + 1, Programmierport n | der Pin von Port n; 0 heißt 50Hz | jeder Slot mit seiner OUTPUTS-Rate; jeder andere Port mit 50Hz |

Eine Änderung der Rate von SERVO verändert also weder einen Gaskanal noch
einen anderen Slot oder Port. Eine Änderung von `TARGET` setzt Register 0 auf 0:
das neue Ziel startet mit seiner eigenen Rate, und das alte geht auf seine
eigene zurück. Das Panel schreibt die Rate mit der nächsten Position wieder.

Der RP2350 betreibt beide Kanäle eines PWM-Slices mit einem Taktteiler und
einem Wrap-Register; die zwei Pins eines Slices können also nicht mit zwei
Raten laufen. Die Regeln, die einen Slice bei einer Rate halten:

- Ein Slot-Pin teilt keinen Slice mit einem Port-Pin ([Die Programmierports](#die-programmierports)).
- Mit den Standard-Servoports als Ziel wird eine Rate, die eine Surface und
  einen Slot mit anderer Rate auf einen Slice legte, mit BAD_VALUE
  abgewiesen, wie seit 4.1.
- Ein Port, dessen Pin seinen Slice mit dem Pin eines anderen gehaltenen
  Ports teilt, nimmt als Rate von SERVO nur 0 oder 50Hz; jede andere wird
  mit BAD_VALUE abgewiesen.
- Solange der Ziel-Port mit einer anderen Rate als 50Hz läuft, wird ein
  Schreiben von `PIN`, das einen anderen Port auf den Slice des Ziels legt,
  mit BAD_VALUE abgewiesen.

Die Regeln sind `servo_page_write()` in `shared/outputs/servo_page.c` und
`prog_port_write()` in `shared/outputs/prog_port.c`; der IOmcu bindet
die Raten in `ports_apply()` und `target_sync()` in
`firmware/iomcu/src/iomcu_pages.c`.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.19 | 4.19 | wie oben. Das Panel verfolgt `TARGET` auf PROG: eine Änderung, die es liest oder bestätigt schreibt, zählt als Rate 0, und ein `TARGET`-Schreiben ohne Antwort zählt als unbekannte Rate, bis ein Schreiben der Rate ankommt. Der SERVO-Bildschirm zeigt die Rate als nicht gesendet, bis die nächste Position sie trägt |
| 4.19 | 4.16 bis 4.18 | der IOmcu fährt jede PWM-Surface und jeden Programmierport mit der Rate von SERVO, gleich was `TARGET` nennt, und behält sie über eine Änderung von `TARGET`. Das Panel verfolgt unter Minor 19 keine Änderung von `TARGET`, und sein SERVO-Bildschirm sagt, dass jede PWM-Surface mit der Rate läuft. Mit einem Programmierport als Ziel wird die Rate abgewiesen, solange eine gebundene PWM-Surface einen Endpunkt hat, der länger als der Frame ist |
| 4.18 oder älter | 4.19 | der IOmcu setzt die Rate bei einer Änderung von `TARGET` auf 0, während das Panel die Rate zählt, die es zuletzt geschrieben hat. Das Panel zählt dann eine Rate, die mindestens so schnell ist wie die geltende, die Seite, auf der kein Puls zu breit für seinen Frame gesendet wird, und es schreibt die Rate mit seiner nächsten Position wieder |

`test_servo_page`, `test_prog_port`, `test_prog_link` und `test_link_pages`
halten die Rate unabhängig von den Slots, ein Port-Ziel bei 39, 40, 499,
500, 560 und 561Hz gegen den PWM-Bereich und seine Endpunkte, einen
geteilten Slice, der 0 und 50Hz nimmt und 40, 300 und 560Hz abweist, eine
Änderung des Ziels bei einer Bank in ARMED und das Verfolgen einer Änderung von
`TARGET` durch das Panel.

### Die Zeichnung der Platine

Ab 4.20 liefert der IOmcu auf ARTWORK (0x26) und ART_DATA (0x27) eine
Zeichnung seiner eigenen Platine: den Umriss, die Bauteile als flache Formen
und jedes Pad mit dem, was es ist. OUTPUTS zeichnet die Platine daraus
maßstäblich. Eine neue Platine bringt ihre Zeichnung im eigenen
IOmcu-Image mit; das Panel braucht dafür keine Änderung. Die Zeichnung
des RP2350-CAN hat 1.560 Bytes in 26 Blöcken: 40 Pads und 102 Formen auf
einem Umriss von 51,00 × 21,00mm.

Die Nutzdaten sind Little-Endian, in 0,01mm, mit dem Ursprung in der linken
oberen Ecke des Umrisses von der Bauteilseite gesehen, x entlang der
Pad-Reihen.

| Teil | Bytes | Felder |
| --- | --- | --- |
| Kopf | 16 | Version (1), Pads (1 bis 64), Formen (0 bis 400, 16 Bit), Breite und Höhe des Umrisses, Farbe der Platine und der Pad-Ringe in RGB565, Eckenradius des Umrisses, Ringradius, Lochradius (kleiner als der Ringradius), 0 |
| ein Pad | 8 | Pad-Nummer (1 bis 63, aufsteigend), Art (1 Masse, 2 eine Versorgung, 3 keines von beiden, 4 ein GPIO), Wert (die GPIO-Nummer eines GPIO-Pads, die Spannung einer Versorgung in 0,1V, sonst 0), Flags (Bit 0 ein quadratischer Ring), x und y der Mitte |
| eine Form | 12 | Art (1 Rechteck, 2 abgerundetes Rechteck, 3 Kreisscheibe, 4 Linie), Eckenradius eines abgerundeten Rechtecks oder Breite einer Linie (sonst 0), Farbe in RGB565, dann vier Koordinaten: links, oben, Breite und Höhe eines Rechtecks; Mitte und Radius einer Kreisscheibe; beide Enden einer Linie |

Die längsten Nutzdaten haben 5.328 Bytes, 86 Blöcke. Jeder Ring und jede
Form muss innerhalb des Umrisses liegen. Die Länge muss der Gesamtgröße von
Kopf, Pads und Formen entsprechen. Andernfalls weist das Panel die gesamte
Zeichnung ab und verwendet stattdessen SHAPE (0x25). Das Layout ist `LINK_DRAW_*` in
`shared/link/include/link_pages_artwork.h`; `link_drawing_parse()` in
`shared/link/link_drawing.c` ist die Prüfung des Panels.

Das Panel weist auch eine Zeichnung ab, die den anderen Pages der Platine
widerspricht: ein anderer Umriss als der von SHAPE, ein Pad nicht auf dem
Raster von SHAPE oder ein Pad, dessen Art oder Wert von CATALOGUE (0x24) und
PADS (0x28) abweicht. CATALOGUE und PADS bleiben die Quellen der Pin-Informationen; die
Zeichnung ergänzt ihre Positionen.

Das Panel speichert eine abgerufene Zeichnung in seiner Flash-Partition
`boardart` unter der Board-ID, zusammen mit jedem ARTWORK-Register ab
Register 1. Beim Link-Aufbau liest es ARTWORK und zeigt die behaltene
Zeichnung nur, wenn alle gespeicherten Angaben übereinstimmen: Format, Umriss, Länge, CRC und Hash.
Jede andere Zeichnung unter derselben Board-ID wird neu geholt; ein
IOmcu, der mit einer geänderten Zeichnung geflasht wurde, wird also nie
mit der alten gezeigt. Ein Abruf prüft die Nutzdaten gegen CRC und Hash,
bevor sie angezeigt oder gespeichert werden.

`tools/gen_board_drawing.py` schreibt die Zeichnung des IOmcu,
`firmware/iomcu/src/board_drawing_rp2350_can.c`, aus
`configurator/drawings/panel.json` des Konfigurators und weist eine
Zeichnung ab, die das Panel abweisen würde. Die CI (Continuous Integration)
führt es mit `--check` aus.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.20 | 4.20 | wie oben |
| 4.20 | 4.19 oder älter | das Panel liest ARTWORK nicht und zeichnet die Platine aus SHAPE. Das Log sagt `hardware 1 serves no board drawing (protocol 4.19); OUTPUTS draws its shape` |
| 4.19 oder älter | 4.20 | das Panel liest sieben ARTWORK-Register, findet Format 2 und holt nichts: `no photograph from hardware 1: it describes a photograph that cannot be one`. Ein früher behaltenes Foto erscheint weiter |

`test_link_drawing`, `test_board_drawing`, `test_link_artxfer`,
`test_art_fetch`, `test_art_store` und `test_picker_screen` halten das Layout
an seinen Grenzen (64 Pads, 400 Formen, ein Ring, der die Kante berührt, je
einer darüber), abgeschnittene, fehlerhafte oder falsch geprüfte Nutzdaten,
einen Hash, der in einer der beiden Hälften abweicht, einen Linkverlust bei
jeder Transaktion eines Abrufs, eine behaltene Zeichnung unter derselben
Board-ID mit anderem Hash und eine Platine, die der Build des Panels nicht
kennt. `test/tools/test_gen_board_drawing.py` hält den Generator an dieselben
Regeln.

### Die Pages des Logic Analysers

Ab 4.43 liefert das LA-Image (`rcbench-iomcu-la`, die Capabilities von
IDENTITY allein `LINK_CAP_LA_IMAGE`) LA_CTL (0x46) und LA_DATA (0x47). Sie
starten einen Capture des Logic Analysers (LA) des Prüfstands, melden ihn
und tragen ihn zum Panel
([Der Logic Analyser des Prüfstands](LogicAnalyser-de.md#das-la-image)).
Die normalen Images haben keinen LA-Code und lehnen beide Pages mit
BAD_PAGE ab, wie jede Page, die sie nicht liefern. Die Pages halten keinen
Capture. Das tut eine Capture-Quelle, hinter der Schnittstelle `la_src_t`
in `shared/outputs/include/la_page.h`; im LA-Image ist das die Session von
`firmware/iomcu/src/la_hw.c` (`shared/outputs/la_page_run.c`). Pages ohne
Quelle lesen IDLE, löschen Bit 0 von `FLAGS` und lehnen ARM mit
`NO_SOURCE` ab. Die Regeln im Code stehen in `shared/outputs/la_page.c`;
die Seite des Panels ist `shared/outputs/la_xfer.c`.

LA_CTL, lesen. Ein 32-Bit-Wert belegt zwei Register, das niederwertige
Wort zuerst.

| Register | Name | Bedeutung |
| --- | --- | --- |
| 0 | `STATE` | 0 IDLE nichts gehalten oder laufend, 1 WAIT läuft und wartet auf den Trigger, 2 RUN der Trigger hat ausgelöst, 3 DONE ein Capture hat geendet und ist gehalten |
| 1 | `SEQ` | die SEQ des letzten angenommenen Befehls |
| 2 | `REF` | warum der letzte Befehl nichts gestartet hat: 0 er hat gestartet oder hatte nichts zu tun, 1 `ARMED`, 2 `UPDATE`, 3 `NO_SOURCE`, 4 RUNNING, 5 `STAGED`, 6 RANGE, 7 `CONFIG`, 8 `NO_ROOM` |
| 3 | `CFG` | Low-Byte die Ablehnung des letzten ARM durch die Konfigurationsprüfung (`la_err_t`), High-Byte der GPIO, den sie nennt, 0xFF keiner |
| 4 | END | warum der gehaltene Capture geendet hat: 1 der Puffer ist voll, 2 STOP, 3 die Bank hat auf ARMED geschaltet, 4 der Timeout, 5 ein Pin wurde treibend gefunden |
| 5 | `FORMAT` | das Layout, das LA_DATA liefert: 1 edge (5 Byte je Ereignis), 2 breites edge (8 Byte), 3 raw mit 4 Bit je Sample, 4 raw mit 1 Byte |
| 6 | `SPAN` | Low-Byte der GPIO von Zustandsbit 0, High-Byte die Breite des Spans |
| 7, 8 | `MASK` | die Bits der gewählten Pins in einem Zustand |
| 9, 10 | `RATE` | im Modus raw die Samplerate, im Modus edge der Takt der Stempel, Hz |
| 11, 12 | `COUNT` | gehaltene Ereignisse oder Samples |
| 13, 14 | `TRIG` | das Ereignis oder Sample des Triggers; 0xFFFFFFFF keines |
| 15, 16 | `BYTES` | die Länge des Captures, Byte |
| 17, 18 | `CRC` | CRC-32 über die Bytes, wie ZIP sie nimmt (`la_crc32()` auf dem IOmcu, `base_crc32_small()` auf dem Panel) |
| 19 | `BLOCKS` | Blöcke zu 62 Byte |
| 20 | `GEN` | die Nummer des Captures: 1 mehr für jeden gestarteten Capture, modulo 65536 |
| 21 | `FLAGS` | Bit 0 eine Capture-Quelle, Bit 1 der Capture hat einen Zustand verloren, Bit 2 ein gewählter Pin ist einer, den der Prüfstand hält |

`FORMAT`, `SPAN`, `MASK` und `RATE` beschreiben den Capture ab seinem
Start. END, `COUNT`, `BYTES`, `CRC` und `BLOCKS` lesen 0, bis er
gehalten ist. Die Layouts sind die von `protocols/la/include/la_fmt.h`,
mit Ereignis oder Sample 0 bei Byte 0 und einer Kapazität von `COUNT`.

LA_CTL, schreiben. Die Register 0 bis 3 sind ein Frame, ein Befehl: die
Operation (1 ARM, 2 STOP, 3 CLEAR), ihre SEQ, für ARM `link_regs_crc()` der
Register 4 bis 19, und 0. Ein Fenster, das im Frame beginnt oder einen Teil
davon hält, wird mit BAD_RANGE abgelehnt. Die Register 4 bis 19 legen die
Anfrage eines ARM bereit:

| Register | Bereitgelegt |
| --- | --- |
| 4, 5 | die GPIOs der Pins 0 bis 3, je ein Byte, Pin 0 im Low-Byte von Register 4; 0xFF keiner, und kein Pin nach einem 0xFF |
| 6 | Low-Byte der Modus (0 edge, 1 raw), High-Byte der Pull (0 keiner, 1 hoch, 2 runter) |
| 7, 8 | die gewünschte Samplerate im Modus raw, Hz |
| 9 | Low-Byte der Trigger (0 keiner, 1 erste Flanke, 2 Pegel, 3 UART-Muster), High-Byte sein GPIO |
| 10 | Low-Byte der Pegel, High-Byte der Anteil vor dem Trigger, Prozent |
| 11, 12 | der Timeout, ms |
| 13, 14 | die Baudrate des UART-Triggers |
| 15 | Bytes des Musters, 0 bis 8 |
| 16 bis 19 | das Muster, 2 Byte je Register, das erste im Low-Byte |

Ein Befehl, dessen SEQ `SEQ` + 1 modulo 65536 ist, wird angenommen.
Dieselbe SEQ mit derselben Operation ist eine Wiederholung: bestätigt und
nicht noch einmal ausgeführt, also schaltet eine verlorene Bestätigung nie
zweimal auf ARMED. Jede andere SEQ, eine unbekannte Operation oder ein Register 3
ungleich 0 wird mit BAD_VALUE abgelehnt. Ein angenommener Befehl, der
nichts startet, wird bestätigt, und `REF` sagt, warum.

| Befehl | Regel |
| --- | --- |
| ARM | abgelehnt, solange die Bank ARMED ist oder ARM angefragt ist (`ARMED`; im LA-Image ein ARM ungleich null, seit dem letzten Durchlauf auf CONTROL geschrieben), solange eine Firmware-Update-Session oder ein Image auf Probe den IOmcu hält (`UPDATE`), ohne Quelle, solange ein Capture läuft (RUNNING), wenn Register 2 nicht die CRC der bereitgelegten Register ist (`STAGED`), bei bereitgelegten Registern, die keine Anfrage sein können (RANGE), wenn die Konfigurationsprüfung ihn ablehnt (`CONFIG`, `CFG` nennt die Ablehnung) und wenn kein PIO-Block, (Fortsetzung unter der Tabelle) |
| STOP | beendet einen Capture, der wartet oder läuft; die Daten bleiben, und END liest 2. Läuft nichts, tut er nichts |
| CLEAR | verwirft den gehaltenen Capture; abgelehnt, solange einer läuft (RUNNING) |

**Befehl ARM, Fortsetzung:** keine State Machine oder kein DMA-Kanal frei ist (`NO_ROOM`). Angenommen, verwirft er den gehaltenen Capture und nennt Block 0

Ein ARM beendet einen Capture, der wartet oder läuft, im Durchlauf, der
es annimmt, und die Daten bleiben: END liest 3. Im LA-Image lehnt CONTROL
jedes ARM ungleich null mit NOT_ARMED ab, und dieses ARM beendet den
Capture trotzdem. Der LA treibt keinen Pin, also lässt der Failsafe des
Links einen Capture weiterlaufen. Ein beendeter Capture liest RUN, bis
seine CRC-32 die Daten abdeckt (die Session rechnet sie in Stücken von 512
Byte je Durchlauf), dann DONE.

LA_DATA. Ein Schreiben von Register 0 nennt den Block; die Register 1 bis
31 lehnen Schreiben mit READ_ONLY ab. Die Blocknummer wird mit BUSY
abgelehnt, solange kein Capture gehalten ist, und mit BAD_VALUE ab
`BLOCKS`. Ein Lesen liefert die Blocknummer und ihre 62 Bytes, das
Low-Byte eines Registers zuerst; die Bytes nach dem Capture lesen 0.
Solange kein Capture gehalten ist, liest Register 0 0xFFFF und der Rest 0.
Der längste Capture, den die Pages tragen, hat 65.535 Blöcke, 4.063.170
Byte; ein längerer liest `BLOCKS` 0 und wird nicht geliefert.

Das Panel holt einen Capture wie die Zeichnung der Platine: Es nennt einen
Block, liest die Page in einem READ und einem READ_HELD und legt den Block
nur ab, wenn Register 0 der genannte Block ist. Eine unbeantwortete
Transaktion oder ein Block mit einer anderen Nummer wird erneut angefragt,
bis zu 4-mal in Folge; danach hält der Abruf an und macht beim letzten
guten Block weiter, wenn der Link zurück ist. Am Ende liest das Panel
LA_CTL erneut und lehnt einen Capture ab, dessen `GEN`, `BYTES` oder `CRC`
sich geändert hat. Ein Capture, der nicht zu seiner CRC passt, wird noch
einmal ab Block 0 geholt und dann abgelehnt. Ein Block braucht 3 Austausche;
die Rate des Abrufs am Prüfstand ist nicht gemessen.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.43 oder neuer | 4.43 oder neuer | wie oben |
| 4.43 | 4.43, normales Image | der IOmcu lehnt beide Pages mit BAD_PAGE ab; das Panel sendet sie nur an einen IOmcu, der `LINK_CAP_LA_IMAGE` meldet |
| 4.43 | 4.42 oder älter | der IOmcu lehnt beide Pages mit BAD_PAGE ab |
| 4.42 oder älter | 4.43, LA-Image | das Panel liest und schreibt die Pages nie; es sieht einen IOmcu ohne Ausgang |

`test_la_page` hält die Pages an diese Regeln, gegen eine Quelle im
Speicher, und `test_la_page_run` gegen die Session des LA
(`protocols/la/la_run.c`) auf einem Modell der Pins und der Engine. `test_la_xfer` holt einen Capture von 17 Blöcken durch den
eigenen Code des Links (`link_host`, `link_port`, die CAN-Frames,
`link_dev`), mit der Anfrage oder der Antwort jedes Austauschs der Reihe
nach verloren, mit zufällig verlorenen Frames, mit einem Link, der verloren
bleibt, mit einem unterwegs geänderten Block, mit einer CRC, die nicht passt,
und mit einem Capture, der während des Abrufs ersetzt oder verworfen wird.

### Boards mit verlöteten Pins

Register 5 von IDENTITY nennt das Board, für das ein IOmcu-Image gebaut ist.
Das Image wird je Board gebaut (CMake `IOMCU_BOARD`), der Wert steht also
fest im Image.

| Wert | Board | Image | Pins |
|---|---|---|---|
| 1 | RP2350-CAN-Modul, von Hand verdrahtet | `rcbench-iomcu.*` | am Panel gewählt |
| 2 | rbmod-Carrier: dasselbe Modul auf einer Trägerplatine | `rcbench-iomcu-rbmod.*` | verlötet; jede Rolle auf einem Pin |
| 3 | Servo Modul mit einem Waveshare Core2350B (RP2350B) auf seiner Trägerplatine | `rcbench-iomcu-rsn.*` | verlötet; jede Rolle auf einem Pin ([Der Core2350B des Servo Moduls](#der-core2350b-des-servo-moduls)) |
| 4 | Servo Modul(9x): ein RP2354B, verlötet auf seiner Trägerplatine | `rcbench-iomcu-rsn9.*` | verlötet; jede Rolle auf einem Pin ([Das Servo Modul(9x)](#das-servo-modul9x)) |

Die Pins und Stecker des rbmod-Carriers stehen in [Der rbmod-Carrier](Carrier-de.md)
(`shared/outputs/out_board_rbmod.c`).

Auf Board 2 hält der IOmcu jede Rolle auf ihrem Pin:

- CATALOGUE listet die 26 Header-Pins des Moduls. Die Pins der Rollen sind
  frei; jeder andere Pin ist reserviert und wird jeder Page verweigert.
- OUTPUTS und BIND_OUT: ein Slot mit Treiber liegt auf J2-1 bis J2-4
  (GPIO 1, 2, 4 oder 5). Eine Page mit einem Slot mit Treiber auf einem
  anderen Pin wird mit BAD_VALUE abgelehnt. Ein Slot mit Treiber NONE wird
  nicht geprüft.
- PROG: der PIN jedes Ports ist sein eigener Pin (Port 0 GPIO 0, Port 1
  GPIO 13, Port 2 GPIO 14, Port 3 GPIO 15; J1 Positionen 4 bis 1). Steht
  [BOARD](#board) auf V1, sind es GPIO 15, 0, 13 und 14. FUNC ist ab jedem Start NONE; ab
  4.36 nimmt sie NONE oder SERVO PWM, den Puls des Servotesters
  ([Carrier: Der Programmierport](Carrier-de.md#der-programmierport)). Ein
  PIN-Schreiben eines anderen Pins, auch `LINK_PG_PIN_NONE`, und ein
  FUNC-Schreiben einer DShot-Rate werden mit BAD_VALUE abgelehnt; ein
  Carrier mit 4.35 oder älter lehnt auch SERVO PWM ab. SERVO PWM auf dem
  Port an GPIO 0 wird abgelehnt, solange J2-1 (GPIO 1, Slice 0) einen PWM-Slot
  trägt, wie auf jedem Board, und ein auf diesem Slice gebundener PWM-Slot
  lässt den Port zuerst los. Ein OUTPUTS-Schreiben oder ein BIND-Commit,
  das einen PWM-Slot auf den Slice eines SERVO-PWM-Ports legt, wird
  genommen: der Port geht auf FUNC NONE, sein PWM-Bit auf 0 und TARGET auf
  0, wenn es den Port nennt. Ein Port, den eine KST- oder HITEC-Session
  hält, geht nicht zurück, und ein solches Schreiben wird mit BAD_VALUE
  abgelehnt.
- TX und RX von SUPPLY sind GPIO 7 und GPIO 6, SDA und SCL von SENSE GPIO 16
  und GPIO 17, der Pin von TONE GPIO 22. Ein Schreiben eines anderen Pins
  wird mit BAD_VALUE abgelehnt. Die übrigen Register der Pages folgen ihren
  eigenen Regeln.
- SENSE_MAP (seit 4.33): der INA3221 auf 0x40 ist bestückt, CH1 misst 0x31
  (Servoschiene B), CH2 0x30 (Servoschiene A) und CH3 0x32 (die 5V der
  Programmierports). Das Schreiben wird in die Map übernommen und als
  Ganzes geprüft: eine Map ohne Bit 0 in `ENABLE` oder mit einem anderen
  WATCH-Wert auf einem der drei Kanäle wird mit BAD_VALUE abgelehnt. Shunts,
  `FAST` und die Bauteile auf 0x41 bis 0x43 folgen den Regeln der Page.
- Beim Start beginnt jede Rolle auf ihrem Pin, was auch immer der Flash
  behalten hat. Ein Datensatz, den das Image des Moduls geschrieben hat,
  behält seine Enables, Bereiche, Raten und Endpunkte. Ein Slot mit Treiber
  auf einem Pin, der kein Servoausgang ist, wird geleert, und jeder Port
  beginnt als NONE. Die gespeicherte Map bekommt Bit 0 in `ENABLE` und die
  drei WATCH-Werte und gilt; ein Bauteil, dessen drei Shunts 0 sind,
  bekommt auf jedem 100,0mΩ (1000).

GPIO 21 wird ab der ersten Anweisung von `main()` low getrieben; ab der
Hauptschleife treibt ihn die Page PROG_SUPPLY (0x39, seit 4.32), aus, bis
eine Sitzung für KST oder Hitec ihn einschaltet. EN von M7 hat einen
Pull-down, die Versorgung der Programmierports ist also aus, solange der
IOmcu GPIO 21 nicht treibt: im Reset, im BOOTSEL und ohne Versorgung. Auf
dem Carrier schalten die Ports für KST und Hitec diese Versorgung statt
des PD mini, und kein Port hält die Page SUPPLY.

Das Panel bietet jedem IOmcu ein Image für dessen gemeldetes Board an. Das
Release-Panel enthält die Images der Boards 1 und 2. Fehlt das passende Image, wird kein
Update angeboten, und UPDATES zeigt `Dieses Panel hat keine IOmcu-Firmware für diese Platine: Installiere ein Panel-Release.`.

`test/host/test_board_fix.c` hält den Katalog des Carriers gegen seine
Rollen, die Pins jeder Page am Pin der Rolle und an den Pins daneben, einen
Datensatz des Moduls auf den Pins des Carriers, die Map des INA3221 geprüft
und gespeichert und das je Board gewählte
Image.

#### BOARD

Ab 4.61 hält Page 0x50 die Version des rbmod-Carriers. Das normale Image von
Board 2 bedient sie; sein Logic-Analyser-Image und jedes andere Board lehnen
sie mit BAD_PAGE ab.

| Register | Name | Zugriff | Hält |
| --- | --- | --- | --- |
| 0 | `REV` | lesen, schreiben | 1 V1 (Rev 1), 2 V2 (Rev 2). Ausgelesen: die geltende Version |

Ein Schreiben gilt als Ganzes, und die Werte unten gelten vor seiner Antwort:

| Geschrieben | Antwort |
| --- | --- |
| die geltende Version | angenommen, nichts ändert sich; der Datensatz im Flash wird erneut geschrieben, wenn sein letztes Speichern fehlgeschlagen ist |
| die andere Version | angenommen: PROG-Port n (ab 0) ist J1 Position 4 - n dieser Version, Slew und Endpunkte der Ports und die Messzuordnungen 0x10 bis 0x13 gehen auf den Port am selben GPIO, FUNC jedes Ports ist NONE, und der Datensatz im Flash wird mit `order` 1 (V2) oder 2 (V1) geschrieben |
| die andere Version bei ARMED oder angefordertem ARMED, mit einer Programmiersitzung oder einer Empfängerleitung auf einem Port, mit angefordertem Ausgang des PD mini oder PROG 5V oder während eines Firmware-Updates | BUSY, nichts ändert sich |
| jeder andere Wert | BAD_VALUE, nichts ändert sich |
| die andere Version, und der Chip gibt den Ports ihre Pins nicht | BAD_VALUE. Version, Pins und Messzuordnungen bleiben; PWM und TARGET von PROG sind 0 |

Das Panel liest die Page bei jedem Verbindungsaufbau, bevor es PROG und
SENSE_MAP liest, und liest diese zwei nach einem Wechsel erneut
([Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)).

### Der Core2350B des Servo Moduls

Board 3 ist der Waveshare Core2350B (RP2350B, 16MB Flash) des
Servo Moduls, Image `rcbench-iomcu-rsn.*` (CMake `IOMCU_BOARD=rsn`, auf dem
voreingestellten `PICO_BOARD` `pimoroni_pico_plus2_rp2350`: ein RP2350B mit
16MB Flash und dem Chip Select des PSRAM (pseudostatisches RAM) auf
GPIO 47). Ein Image dient Trägerplatinen mit und ohne die Portschalter. Das
Board hat keinen CAN-Controller: GPIO 8 bis 12 sind Enables der
Portschalter, und das Image startet keinen XL2515-Treiber und keinen
Transport für den Link.

| Signal | GPIO | Im Katalog |
|---|---|---|
| S1 bis S9, die Servoausgänge | 16, 18, 20, 22, 24, 26, 28, 30, 32 (PWM-Slices 0 bis 8, Kanal A) | frei |
| IN1 bis IN9, die Empfängereingänge | 17, 19, 21, 23, 25, 27, 29, 31, 33 | reserviert |
| PD mini TX, RX | 34, 35 | frei |
| UART zum ES3C28P, TX und RX | 0, 1 | reserviert |
| RAIL_EN, der Hauptschalter der Schiene | 2 | reserviert |
| HEARTBEAT | 3 | reserviert |
| SENSE SDA, SCL | 4, 5 | frei |
| PORT_EN1 bis PORT_EN9 | 6 bis 14 | nicht gelistet |
| Brücke SW_FITTED | 15 | nicht gelistet |
| CRIT_N, der Critical Alert der INA3221 | 36 | nicht gelistet |
| LED | 39 | reserviert |

Auf Board 3 hält der IOmcu jede Rolle auf ihrem Pin (`shared/outputs/out_board_rsn.c`):

- CATALOGUE listet die 27 gelisteten Pins der Tabelle oben. Pin n von
  Header P1 ist Pad n, Pin n von P2 Pad 16 + n, von P3 Pad 32 + n, von P4
  Pad 48 + n. Ein nicht gelisteter Pin ist reserviert. SHAPE, ARTWORK und
  PADS lesen 0: die Pads liegen an 4 Kanten.
- OUTPUTS und BIND_OUT: ein Slot mit Treiber liegt auf S1 bis S9.
- PROG: der PIN eines Ports ist einer von S1 bis S9 oder
  `LINK_PG_PIN_NONE`; FUNC ist NONE, SERVO PWM oder eine DShot-Rate. Ein
  anderer PIN, auch ein Eingangspin, wird mit BAD_VALUE abgelehnt. Jeder
  Port beginnt ohne Pin und auf NONE.
- TX und RX von SUPPLY sind GPIO 34 und 35. Ein Sollwert über 8400mV wird
  mit BAD_VALUE abgelehnt: die 9,1-V-Klemme an der Schiene setzt bei 8,65V
  ein. Dieselbe Grenze gilt für das ON eines Programmierports (ESC_WIRE,
  KST, Hitec): ein ON des Ports über 8400mV wird abgelehnt, und ESC_WIRE
  lehnt ein solches `ENTER` mit RANGE ab.
- SDA und SCL von SENSE sind GPIO 4 und 5. Ein `ENABLE` mit dem Bit des
  AS5600 wird mit BAD_VALUE abgelehnt. TONE lehnt jedes Schreiben mit
  BAD_VALUE ab: kein Phasenabgriff ist bestückt. PROG_SUPPLY hat keinen
  Schalter und lehnt ON mit BAD_VALUE ab.
- SENSE_MAP: die INA3221 auf 0x40, 0x41 und 0x42 sind bestückt, Kanal k (0
  bis 8) misst Ausgang k + 1 (WATCH 0x01 bis 0x08, 0x40 für S9), jeder an
  einem Shunt von 20,0mΩ (200). Eine Map, die in einem davon abweicht, wird
  mit BAD_VALUE abgelehnt; `FAST` und das Bauteil auf 0x43 folgen den Regeln
  der Page. Beim Start wird die gespeicherte Map so gesetzt und gilt.
- Jeder der 9 Kanäle bekommt eine Critical-Alert-Grenze: 4000mA (80mV über
  20mΩ) oder sein SENSE_LIMIT, wo das niedriger und nicht 0 ist. Der IOmcu
  schreibt die drei Grenzen und Mask/Enable mit CEN (dem Latch des Alerts)
  bei jeder Abfrage eines Bauteils und liest sie zurück; ein Bauteil, das
  sie nicht hält, bleibt offline. Eine geänderte Grenze richtet den
  Sensorbus neu ein.

#### Das Stepping des Chips

Die Ausgänge des Moduls haben keinen externen Pull-down: nur ein Pad des
RP2350 A4 hält sich mit seinem eigenen Pull-down low (Erratum E9 behoben).
Beim Start, bevor ein Ausgang wiederhergestellt wird, liest der IOmcu von
Board 3 `rp2350_chip_version()` und `rp2350_rom_version()` in die Register 7
und 8 von IDENTITY. Er nimmt den Chip mit einer Revision ab 3 und einer
ROM-Version ab 4. Auf jedem anderen Chip treibt er nichts:

- RAIL_EN und PORT_EN1 bis 9 bleiben low, und kein Ausgang wird gebunden:
  jedes Ausgangspad bleibt in seinem Reset-Zustand;
- Fault-Bit 8 von STATUS ist ab dem Start gesetzt;
- ARM, SUPPLY ON, RAIL 1 und Bits von PORT_WANT der Page POWER, jedes
  Schreiben auf KST, HITEC, ESC_WIRE und YGE_PROG, eine PROG-FUNC außer NONE, ein
  Slot mit Treiber auf OUTPUTS, OUTPUTS_HI, BIND_OUT oder BIND_OUT_HI und
  eine `SOURCE` der Page PASS außer BENCH werden mit NOT_ARMED abgelehnt, bevor ihre Page sie sieht
  (`shared/link/link_gate.c`). Jedes OFF wird genommen.

Die LED an GPIO 39 blinkt auf einem A4-Chip 500ms an und 500ms aus, auf
einem abgelehnten 100ms an und 100ms aus.

#### Die Page POWER

POWER (0x43) treibt den Hauptschalter der Schiene an RAIL_EN und die 9
Portschalter an PORT_EN1 bis 9 (`shared/outputs/power_page.c`). Die
Trägerplatine verknüpft RAIL_EN außerdem per UND mit dem Monoflop des
Heartbeats und mit CRIT_N, die Schiene ist also aus, sobald der IOmcu
nicht läuft, der Heartbeat ausbleibt oder ein INA3221 seinen Critical
Alert hält.

- RAIL 1 und ein neues Bit in PORT_WANT werden ohne lebenden Heartbeat
  oder auf einem abgelehnten Chip mit NOT_ARMED abgelehnt. RAIL 1 wird mit
  BUSY abgelehnt, bis alle drei INA3221 mit geschriebenen Critical-Grenzen
  antworten. Der Ausgang eines Ports ist ein Throttle, wenn ein Slot von
  OUTPUTS auf seinem Pin DShot oder bidirektionales DShot ist oder einen
  Throttle-Kanal ausgibt oder ein
  Programmierport seinen Pin als DSHOT150, DSHOT300 oder DSHOT600 oder mit
  einem Throttle-Kanal hält, oder wenn sein `SOURCE` in PASS PASS-THROUGH
  ist und Kanal k in CHAN_CFG ein Throttle ist. Ein neues Bit in PORT_WANT für einen solchen
  Port und RAIL 1 mit einem solchen gehaltenen Bit werden mit BAD_VALUE
  abgelehnt; ohne die Schalter wird RAIL 1 mit BAD_VALUE abgelehnt,
  solange irgendein Port ein Throttle ist. RAIL über 1 und ein Bit hinter
  Port 9 werden mit BAD_VALUE abgelehnt.
- Ein Schreiben, das einen Port einschalten würde, dessen Bit in BEC
  gesetzt ist, wird mit BAD_VALUE abgelehnt: ein neues Bit in PORT_WANT
  mit RAIL 1 oder RAIL 1 mit gehaltenem Bit; ohne die Schalter RAIL 1,
  solange irgendein Bit in BEC gesetzt ist. Ein Port, der schon an ist,
  bleibt an. Dieser Port hat eine eigene Quelle, das BEC eines ESC oder
  einen Akku.
- RAIL 0 und ein gelöschtes Bit in PORT_WANT werden immer genommen. Ein
  Schreiben, das mit RAIL 0 beginnt, schaltet die Schiene aus, bevor
  irgendetwas anderes geprüft wird: wegen eines anderen Registers
  abgelehnt, meldet es die Ablehnung mit ausgeschalteter Schiene und
  unverändertem PORT_WANT. RAIL 0 behält PORT_WANT. Ein genommenes RAIL 1
  löscht TRIPPED.
- `PORT_SET` und `PORT_CLR` (4.45, Board 3 und 4) ändern PORT_WANT Bit für
  Bit, sodass ein Schreiber es nicht vorher liest. Jedes wird allein
  geschrieben, ein Register, sonst wird das Schreiben mit BAD_RANGE
  abgelehnt; ein Bit jenseits von Port 9 mit BAD_VALUE. Beide lesen sich 0.
  `PORT_SET` wird genommen wie ein Schreiben von PORT_WANT, wie es sich
  liest (das beanspruchte Bit einer Sitzung eingeschlossen), mit seinen
  Bits hinzugefügt: jedes neue Bit trifft die Regeln oben und die von
  [Programmieren an der gemeinsamen Schiene](#programmieren-an-der-gemeinsamen-schiene)
  und [POWER auf Board 4](#power-auf-board-4), und die Ablehnung eines
  Bits lehnt das ganze Schreiben mit demselben Code ab. `PORT_CLR` wird
  immer genommen: die Bits werden gelöscht, das gelöschte beanspruchte Bit
  einer Sitzung ist das AUS des Panels für diesen Ausgang, und ein Port,
  der für das Schreiben einer Sitzung an gehalten wird, bleibt bis zu
  dessen Ende an, wie bei jedem AUS. Ein `PORT_SET` mit Bits zählt für das
  Chip-Gate als treibendes Schreiben; `PORT_CLR` nie. RAIL 0 schaltet
  weiter jeden Port aus.
- Ein Port, der an ist, wenn sein Ausgang ein Throttle wird, geht in dem
  Schreiben aus, das ihn dazu macht (OUTPUTS, BIND, CHAN_CFG, PROG oder PASS),
  bevor der nächste Durchlauf der Hauptschleife einen Frame ausgibt: mit den
  Schaltern wird sein Bit in PORT_WANT gelöscht, ohne sie geht RAIL auf 0
  und PORT_WANT bleibt. TRIPPED wird nicht gesetzt. Der Ausgang, den eine
  Sitzung von ESC wire oder YGE als ihr Ziel hält, ist kein Throttle,
  solange sie ihn hält
  ([Programmieren an der gemeinsamen Schiene](#programmieren-an-der-gemeinsamen-schiene)).
- Mit den Portschaltern (SW_FITTED beim Start low, FITTED 0x1FF) ist
  PORT_ON gleich PORT_WANT, solange RAIL 1 ist. Ohne sie (FITTED 0)
  ist jedes Bit von PORT_ON gleich RAIL, PORT_WANT wird gehalten und
  gemeldet, und PORT_EN1 bis 9 bleiben low.
- Ein Fehler löst aus: CRIT_N low in einem Durchlauf der Hauptschleife; ein
  Critical-Alert-Flag (CF1 bis CF3) in einer Lesung von Mask/Enable, die
  neuer ist als die zuletzt geprüfte; ein Auslösen von SENSE_LIMIT auf
  Kanal 0 bis 8, das neuer ist als das zuletzt geprüfte; ein Port, der in
  2 SENSE-Fenstern von 50ms hintereinander unter der halben
  Ausgangsspannung des PD mini liest, jedes ganz nach dem Einschalten des
  Ports geschlossen. Ein Auslösen setzt seine Bits in TRIPPED, löscht
  RAIL, PORT_ON und PORT_WANT und bringt den Prüfstand mit gesetztem
  Arm-Latch in SAFE. Ohne die Schalter findet die Prüfung auf thermische
  Abschaltung an jedem Port die Abschaltung des Hauptschalters. Sobald das
  erste Fenster ganz nach der Änderung geschlossen ist, zählt jedes weitere
  Fenster, wie lange der Port auch an bleibt. Wird der Sensorbus neu
  eingerichtet (eine geänderte Critical-Grenze), zählen seine Fenster ab 0:
  die Prüfungen zählen ab dem ersten Fenster der neuen Reihe, und jeder
  Lauf beginnt neu.
- Ein ausgebliebener Heartbeat und der Failsafe des Links löschen RAIL,
  PORT_ON und PORT_WANT; ein Neustart beginnt mit ihnen gelöscht.
- Die BEC-Prüfung: mit RAIL 0 und jedem Port aus setzt jedes danach ganz
  geschlossene SENSE-Fenster das Bit von Port k in BEC bei 500mV oder mehr
  und löscht es darunter. Ein Port ohne Messung behält sein Bit; mit der
  Schiene oder einem Port an behält BEC die letzte Prüfung.

#### POWER auf Board 4

Auf Board 4, dem Servo Modul(9x), treibt die Page einen Schienen-Controller
statt der Pins (`firmware/iomcu/src/iomcu_rsn9.c`,
`shared/rsn9/include/rsn9_rail.h`): RAIL verlangt von ihm die Schiene bei
`RAIL_MV`, jedes Bit von `PORT_ON` diesen Port. Die Regeln der Register 0
bis 5 oben gelten, mit diesen Unterschieden:

- RAIL 1 braucht vorher keine Antwort der INA3221: der Controller
  schreibt die Critical-Grenzen (`CRIT_MA`, ab Werk 4,0A je Port) bei jedem Start und scheitert
  ohne sie mit INA SETUP. RAIL 1 wird mit BAD_VALUE abgewiesen ohne
  Portschalter (SW_FITTED high, oder die Port-Prüfung fand keinen),
  solange ein fehlgeschlagener Starttest den Controller hält, und während
  ein Testlauf der Prüfstandskonsole läuft (TEST RUNNING), und solange ein
  Fehler steht, den noch kein RAIL 0 gelöscht hat (der eines
  fehlgeschlagenen Konsolentests); `REASON` sagt dann warum.
- Ein Schreiben, das mit RAIL 0 beginnt, schaltet die Schiene zuerst ab,
  auch wenn ein späteres Register das Schreiben abweist (READ_ONLY für die
  Register 7 bis 12, BAD_VALUE für `RAIL_MV`). Dieses Abschalten erreicht
  den Controller auch, wenn RAIL schon 0 liest: mit einem verlorenen
  Heartbeat, dem Failsafe des Links und einem STOP beendet es einen
  Testlauf der Prüfstandskonsole mit abgeschalteter Schiene und löscht
  einen Fehler, der nicht hält.
- `FITTED` ist 0x1FF mit SW_FITTED low und 0 mit SW_FITTED high, bis die
  Port-Prüfung gelaufen ist, danach die Ports, die sie fand. `PORT_ON` sind
  die Ports, die der Controller treibt: ein Port geht in RUN an, mit RAIL
  ab 2,7V.
- Die eigenen Fehler des Controllers lösen die Page mit Bit 12 von
  TRIPPED aus (`LINK_PW_TRIP_RAIL`), ein Critical-Alarm dazu mit Bit 9 und
  dem Bit des Ports: RAIL 0, der Prüfstand SAFE mit gesetztem Arm-Latch.
- `RAIL_MA` (15, ab 4.49, nur lesen) ist die Strombegrenzung des Wandlers
  am Ausgang in mA, das IOUT_LIMIT des TPS55285, wie der Controller es
  zuletzt geschrieben hat. Der Controller setzt es aus dem PD-Vertrag:
  (Vertragsleistung − 3,9W) × 0,9 / 8,4V, mit VIN × 3A statt des Vertrags,
  wenn keiner gelesen ist, 6350mA an einem Akku (keine USB-Quelle
  angeschlossen), mindestens 500mA und höchstens 6350mA (`rsn9_ilim_ma()`,
  `shared/rsn9/rsn9_parts.c`), neu bei jeder PD-Abfrage. Vor dem ersten
  Schreiben liest es sich 0. Ein Schreiben darauf wird mit READ_ONLY
  abgelehnt, auch als Teil eines längeren. Über den Link setzt es nichts.
- `CRIT_MA` (16 bis 24, Port k bei 16 + k, ab 4.49) ist die geltende
  kritische Grenze des INA3221 jedes Ports in mA. Die Alarmleitung CRIT_N
  der INA3221 schaltet den Wandler in Hardware ab, wenn der Strom eines
  Ports seine Grenze überschreitet. Jeder Start des IOmcu setzt 4000mA an
  jedem Port; nichts wird gespeichert. Ein Schreiben nimmt 0 (zurück auf
  4000mA) oder 100 bis 4000mA, in jedem Zustand der Bank, ganz oder gar
  nicht; jeder andere Wert wird mit BAD_VALUE abgelehnt, ein Schreiben
  über Register 24 hinaus mit BAD_RANGE. 100mA sind 50 Schritte der 40µV
  des Bauteils über dem 20mΩ-Shunt (2mA je Schritt). Solange die Schiene
  läuft, schreibt der Controller eine geänderte Grenze in seinen nächsten
  Schritten in das Bauteil, einen Port je Millisekunde, und stoppt die
  Schiene mit `REASON` INA SETUP, wenn das Bauteil sie nicht hält; in
  jedem anderen Zustand schreibt der nächste Start die aller Ports. Eine
  Grenze unter dem Strom des Ports löst wie jeder kritische Alarm aus.
  Eine Programmiersitzung an einem Port meldet `CRIT_MA` dieses Ports als
  ihre Strombegrenzung.
- Die Einrichtung der INA3221 gehört dem Controller. SENSE liest nur ihre
  Shunt- und Busregister, und die Transaktionen des Rail-Controllers auf
  I2C0 gehen durch die Warteschlange von Kern 1 vor denen von SENSE
  ([Bauteile, die ein anderer Master einrichtet](LinkSensors-de.md#bauteile-die-ein-anderer-master-einrichtet)).
- `BEC` ist die BEC-Prüfung des Controllers, keine SENSE-Fenster: alle
  50ms außerhalb eines Starts und seiner Tests wird jeder Port, dessen
  PORT_EN seit 20ms low ist, an seiner geschalteten Seite gelesen (die
  Busspannung des INA3221, 8mV je Schritt). Ab 500mV wird sein Bit
  gesetzt, ein niedrigerer Messwert löscht es, ein stummer Baustein lässt
  es; ein eingeschalteter Port behält sein letztes Bit. Der Controller
  schaltet einen Port nur mit gelöschtem Bit und einem Messwert ein, der
  genommen wurde, seit sein PORT_EN zuletzt low ging, was auch verlangt
  wird; jeder Port wartet also nach einem OFF 20ms bis 70ms, bevor er
  wieder angehen kann. Ein Start, seine Tests und die Port-Prüfung löschen
  den Messwert jedes Ports, also wartet auch das erste Einschalten in RUN
  auf einen. Ein Port, dessen Lesung fehlschlägt, wird nicht
  eingeschaltet. In RUN wird jeder INA3221 mindestens einmal je Runde
  gelesen, an seinem ersten Kanal, wenn keiner seiner Ports fällig ist,
  also wird auch ein Baustein mit allen Ports an geprüft. Ein INA3221,
  der 10 Leserunden hintereinander (500ms) fehlschlägt, gezählt ab dem
  Eintritt der Schiene in RUN, stoppt die Schiene mit `REASON`
  `INA LOST` (26): jeder Port aus und RAIL 0, ein Auslösen wie jeder
  andere Fehler in RUN. Ein Schreiben, das ein Bit in PORT_WANT hinzufügt,
  dessen Bit in `BEC` gesetzt ist, oder RAIL 1 mit dem Bit, wird mit
  BAD_VALUE abgewiesen. Ein Schreiben vor dem ersten Messwert nach einem
  OFF wird nicht abgewiesen; der Port bleibt aus, wenn dieser Messwert
  500mV oder mehr ist. CONNECT, OPEN von ESC wire und das ON einer Sitzung
  werden wie auf Board 3 abgewiesen, mit einer Ausnahme. Nach dem eigenen
  OFF einer Sitzung für den Ausgang, den sie hält (sein Schalter offen
  gesehen), wartet das nächste ON der Sitzung für diesen Ausgang, statt
  abgewiesen zu werden: der Ausgang wird erst eingeschaltet, wenn ein seit
  diesem OFF genommener Messwert unter 500mV liegt. Das ON läuft dann ab
  diesem Messwert durch das übliche Warten. Ohne einen solchen Messwert
  binnen 3000ms nach dem OFF wird das ON abgewiesen, `REASON` liest
  `PORT STILL LIVE` (25), und der Ausgang bleibt aus. `BEC` zeigt das Bit
  immer, wie gelesen.
  Ein Ziel, dessen Eingangskapazität seinen Port nach dem OFF der Sitzung
  länger als 3000ms auf 500mV oder mehr hält, beendet den Power-Cycle der
  Sitzung so: KST und Hitec melden die Versorgung nicht rechtzeitig an,
  ESC wire und YGE beenden ENTER mit dem Ergebnis SUPPLY. Das ON jeder
  Sitzung kommt nach ihrer eigenen Mindestzeit aus (KST 1000ms, Hitec die
  bereitgestellte OFF-Zeit, ESC wire und YGE 250ms plus 50ms), und jede
  Sitzung gibt ihrer Versorgung 3000ms ab ihrem ON, um an gelesen zu
  werden. Eine Hitec-OFF-Zeit unter 100ms mit einer Ladung, die fast
  3000ms zum Fallen braucht, kann den Zyklus mit nicht rechtzeitig
  angegangener Versorgung beenden. Eine Quelle an einem Port beim ersten
  Start nach dem Start des IOmcu lässt die Port-Prüfung mit `PORT SHORT`
  scheitern.
- Hat die Port-Prüfung Schalter gefunden, sind `FITTED` und die eigene
  Maske der Page die gefundenen Ports. Ein Schreiben, das ein Bit in
  PORT_WANT für einen anderen Port hinzufügt, wird mit BAD_VALUE
  abgewiesen, ebenso CONNECT, OPEN von ESC wire und das ON einer Sitzung
  an ihm. `REASON` liest `PORT NOT FOUND` (24) nach einem abgewiesenen
  OPEN oder ON. Ein abgewiesenes CONNECT zeigt sich auf der Page KST oder
  Hitec und lässt `REASON`, wie es ist. Das beanspruchte Bit einer Sitzung
  in PORT_WANT wird nicht als neues Bit des Panels beurteilt. Ein
  Warten einer Sitzung, das abgewiesen endet, lässt den Grund des
  Controllers oder der Port-Prüfung in `REASON`.
- Die Versorgung einer Programmiersitzung ist die Schiene über den
  Schalter ihres Ausgangs
  ([Programmieren an der Schiene von Board 4](#programmieren-an-der-schiene-von-board-4)):
  solange eine Sitzung ihren Ausgang hält, wird ein Schreiben von
  `RAIL_MV`, das den Sollwert ändert, mit BUSY abgewiesen, und Bit k von
  PORT_WANT liest gesetzt wie auf Board 3.

| Register | Name | Bedeutung |
| --- | --- | --- |
| 6 | `RAIL_MV` | der Sollwert, 800 bis 8400mV, 5000 beim Start; ein anderer Wert wird mit BAD_VALUE abgewiesen. Bei laufender Schiene geht der Wandler sofort auf ihn |
| 7 | `STATE` | 0 OFF, 1 ACK, 2 RAMP, 3 F7, 4 F8, 5 F9A, 6 F9B, 7 PORTS, 8 RUN, 9 HOLD, 10 FAULT |
| 8 | `REASON` | der letzte Fehler (`rsn9_reason_t`, `rsn9_reason_name()`), gehalten bis zum nächsten angenommenen RAIL 1 |
| 9 | `VIN_MV` | VIN, mV |
| 10 | `RAIL_V_MV` | RAIL, wie gemessen, mV |
| 11 | `HB_PAUSE` | die Heartbeat-Pause von F8: Bits 15 bis 12 zählen die Anfragen, Bits 11 bis 0 die Pause, ms (300) |
| 12 | CHECK | Bits 8 bis 0 die Ports, deren Schalter die Port-Prüfung fand; Bit 9 die Prüfung ist gelaufen; Bit 10 die gefundenen Ports weichen von SW_FITTED ab; Bit 11 jeder Starttest bestanden seit dem Start des IOmcu |

Der erste Start nach dem Start des IOmcu führt bei 5,0V und vor jedem Port
F7 Schritt 1, F8, F9a, F9b und die Port-Prüfung aus; jeder spätere Start
nur F7 Schritt 1. Ein fehlgeschlagener Gate-Test oder eine
fehlgeschlagene Port-Prüfung hält den Controller bis zum Neustart des
IOmcu.

Die Port-Prüfung liest die Busspannung des INA3221 jedes Ports, die
geschaltete Seite des Ports. Mit allen PORT_EN low liest jeder Port unter
0,5V; ein Port ab 0,5V ist ein Schalter, der bei EN low leitet
(`PORT SHORT`). Dann ein Port nach dem anderen: EN high, 4ms später ist
ein Messwert über 80% von RAIL ein Schalter, darunter ein fehlender oder
offener; EN low, 4ms später ist unter 0,5V oder unter 90% des Messwerts
bei EN high (noch fallend) aus, sonst `PORT SHORT`. Nur die gefundenen
Ports werden eingeschaltet, was SW_FITTED auch sagt.

F8 braucht das Display: der Controller verlangt über `HB_PAUSE` eine
Pause von 300ms, und das Servo Modul liest POWER von einem Board 4 alle
10ms, hält HEARTBEAT für die Pause low, höchstens 500ms, einmal je neuem Zählerstand, und treibt
ihn danach wieder. Die Schiene muss in 251ms nach der Anfrage unter 1,0V
sein: die 211ms des Monoflops, 20ms Abfall und 20ms für den Link. Solange
der Controller in F8 ist, löscht ein verlorener Heartbeat RAIL nicht;
der Controller scheitert mit NO HEARTBEAT, wenn er nicht in 800ms
zurückkommt. Die Ausgänge der Bank gehen beim Verlust aus wie auf jedem
Board, ein armierter Prüfstand geht also beim ersten Start der Schiene
nach einem Neustart auf SAFE.

Während der Controller startet, testet oder wiederholt, öffnet sich kein
Flash-Fenster: ein Fenster nimmt RAIL_EN auf low, und ein Test läse das
als seine eigene Sperre. Ein Fenster bei laufender Schiene nimmt RAIL_EN
auf low (oben); der Controller schaltet alle Ports aus, hält (`STATE` 9)
und startet alle 100ms neu, mit F7 Schritt 1 vor jedem Port.

| Servo Modul | IOmcu | POWER |
| --- | --- | --- |
| 4.44 | Board 4, 4.44 | 13 Register alle 10ms; F8 läuft |
| 4.44 | Board 4, 4.43 oder älter | 6 Register; das Image des IOmcu hält RAIL_EN low |
| 4.43 oder älter | Board 4, 4.44 | 6 Register alle 100ms; die Pausen-Anfrage wird nicht gelesen, F8 scheitert also beim ersten Start mit F8 HEARTBEAT und hält den Controller bis zum Neustart des IOmcu |
| 4.45 | Board 3 oder 4, 4.45 | der Bildschirm schaltet einen Port mit `PORT_SET` und `PORT_CLR` |
| 4.45 | Board 3 oder 4, 4.44 oder älter | der Bildschirm liest PORT_WANT und schreibt es mit geändertem Bit des Ports zurück |

`test/host/test_rsn9_rail.c` hält den Controller und die Port-Prüfung an
einem Modell des Boards an diese Regeln, `test/host/test_rsn9_rail_test.c`
die Testläufe der Konsole, `test/host/test_rsn9_power.c` die
Register, das Auslösen und die Abweisungen, und
`test/host/test_node_srv_poll.c` die Pause und die Abfrage des
Servo Moduls.

#### Throttle-Ausgänge auf Board 3

Jeder Ausgangstreiber läuft auf S1 bis S9: SERVO PWM und MOTOR PWM auf den
PWM-Slices, PPM, DShot150, DShot300, DShot600 und bidirektionales DShot auf
PIO. Ein Throttle-Ausgang folgt den Regeln von [DShot](DShot-de.md) wie auf
den anderen Boards: ein Frame alle 1ms, solange für den Throttle ARMED,
der Pin in Ruhe low, eine bidirektionale Leitung vor dem ersten Frame und
zwischen den Frames an ihren Pull-up freigegeben. SAFE, STOP, ein Fehler,
der Failsafe des Links (200ms Stille) und ein ausgebliebener Heartbeat
(150ms) beenden jeden DShot- und PPM-Frame und jeden PWM-Puls in dem
Durchlauf, der sie sieht; die Pins ruhen low. Die Telemetrie eines
bidirektionalen Ausgangs füllt BENCH wie am Prüfstand, auf welchem Slot er
auch liegt, Slot 9 auf OUTPUTS_HI eingeschlossen.

Die PIO-Blöcke werden nach festen Regeln belegt
(`shared/outputs/rsn_pio.c`), denen, die `tools/pio_budget.py` für Board 3
hält:

| Block | Nimmt |
|---|---|
| PIO0 | den UART des PD mini (12 Wörter, 2 State Machines), MIRROR und CAPTURE; sonst nichts |
| PIO1, PIO2 | die PIO-Ausgänge und die Leitung der einen Programmier-Session; eine Leitung hält ihren Block ganz |

- Jeder Block läuft auf GPIO-Basis 16, beim Start gesetzt, bevor ein
  Programm geladen ist.
- Ein Ausgang geht zuerst in PIO2 und in PIO1, sobald PIO2 voll ist: bis zu
  8 Ausgänge mit einfachem DShot oder PPM, 4 bidirektionale (2 je Block)
  oder eine Mischung davon in 8 State Machines. Ein Ausgang, der keinen
  Block findet, wird mit `WHY` SILICON (12) abgelehnt.
- Kein Ausgang geht in den Block der Leitung einer Session. Eine Leitung
  für KST, ESC wire oder Hitec geht in PIO1, wenn PIO1 keinen Ausgang hält,
  sonst in PIO2, wenn PIO2 keinen hält; mit einem Ausgang in jedem Block
  wird die Session abgelehnt. Eine Leitung für Hitec D mit ihrem
  Precharge-Sampler geht in PIO2, wenn PIO2 keinen Ausgang hält, sonst in
  PIO1, und der Sampler nimmt eine State Machine und 12 Wörter des anderen
  Blocks. Während einer Session teilen sich die Ausgänge den anderen
  Block: 4 mit einfachem DShot, 2 bidirektionale oder 1 bidirektionaler und
  2 einfache; neben dem Sampler von Hitec D 3 einfache oder 1
  bidirektionaler und 1 einfacher.
- Höchstens 6 PPM-Ausgänge: 3 DMA-Kanäle sind fest belegt (CAPTURE 2, der
  Empfang des UART-Links 1), und ein PPM-Ausgang nimmt 2 der 16. Der 7.
  wird mit SILICON abgelehnt.
- Die Belegung wirkt über die Claims: bevor ein Treiber bindet, wird jede
  freie State Machine der Blöcke geclaimt, die die Nutzung nicht nehmen
  darf, und nach dem Binden werden diese Claims freigegeben. Die eigene
  Suche der Treiber (PIO2 abwärts bis PIO0, eine freie State Machine oder
  ein freies benachbartes Paar für bidirektionales DShot) findet dann nur
  die Blöcke, die die Regeln erlauben.
- Bei einem Pad mit einfachem DShot oder PPM ist der Input Enable
  gelöscht, solange sein Block es treibt, auf jedem Board: CAPTURE sieht
  keine seiner Flanken. Ein bidirektionales Pad behält seinen Eingang für
  die Antwort.

SENSE auf Board 3: der INA228 sitzt an J26, am Sensorbus der drei INA3221.
Eine Adresse des INA228, die ein bestückter INA3221 hält, wird mit
BAD_VALUE abgelehnt: 0x40, 0x41 und 0x42 immer, 0x43, wenn SENSE_MAP ein
viertes Bauteil bestückt. Die übrigen bis 0x4F werden genommen, 0x45 und
0x44 des MATEK I2C-INA-BM darunter. Der Ablauf liest die 9 Kanäle und den
INA228 am 400-kHz-Bus in jedem Tick von 1ms:

| Lesung | Ohne FAST-Kanal | Mit S1 als FAST |
|---|---|---|
| Strom jedes Kanals | 111 oder 112 je Sekunde (1000 / 9) | S1 1000 je Sekunde, jeder andere 125 (1000 / 8) |
| Busspannung jedes Kanals | 41 oder 42 je Sekunde | 41 oder 42 je Sekunde |
| INA228 CURRENT, VBUS | je 500 je Sekunde | je 500 je Sekunde |
| INA228 ENERGY, CHARGE | je 50 je Sekunde | je 50 je Sekunde |
| Buszeit des längsten Ticks | 570µs (228 Takte zu 2,5µs) | 690µs (276 Takte) |

`test/host/test_board_fix_rsn.c` hält Katalog, Rollen, Pages und
Critical-Grenzen von Board 3; `test/host/test_chip_gate.c` die Prüfung des
Steppings und die Schreiben, die sie ablehnt; `test/host/test_power_page.c`
die Page POWER, ihr Auslösen und die BEC-Prüfung; `test/host/test_rsn_pio.c`
die Belegung der Blöcke gegen ein Modell der 3 Blöcke, die Tabelle von
Board 3 aus `tools/pio_budget.py` und jede Reihenfolge von bis zu 9
Ausgängen mit jeder Session; `test/host/test_rsn_throttle.c` die Ausgänge
auf S1, S3, S5 und S9 in Ruhe bei SAFE, STOP, einem Fehler, dem Failsafe
und einem ausgebliebenen Heartbeat, BENCH aus der Telemetrie von S9, die
Adressen des INA228 und den Ablauf; `test/host/test_out_dshot.c` eine
bidirektionale Leitung auf S9, die zwischen den Frames high ruht, und den
Eingang eines einfachen Pads, der aus ist, solange sein Block es treibt.

#### Programmieren an der gemeinsamen Schiene

Auf Board 3 läuft eine Sitzung von KST, Hitec, ESC wire oder YGE an jedem der 9
Ausgänge. Die Versorgung ihres Servos ist der PD mini über den Schalter
des Ausgangs (`shared/outputs/prog_rail.c`). Der Ausgang der Sitzung ist
der, dessen Pin ihr Programmierport hält, oder der Pin der Leitung von ESC
wire. Die Programmierspannung des Servos ist der Sollwert des PD mini, also
die Spannung der Schiene für jeden Port.

| Fall | Ohne die Portschalter (FITTED 0) | Mit ihnen (FITTED 0x1FF) |
| --- | --- | --- |
| der Power-Cycle der Sitzung (KST 1000ms, klassischer Hitec-Einstieg 500ms) | RAIL 0 und 1: jedes Servo an der Schiene wird aus- und eingeschaltet | nur Bit k in PORT_WANT; RAIL und die anderen Ports bleiben |
| CONNECT (KST ENTER und REBOOT aus PWM, Hitec OPEN), während ein anderer Kanal aktiv ist | abgelehnt: KST BUSY, Hitec HELD | genommen |
| ein Schreiben, das einen anderen Kanal aktiviert, während eine Sitzung offen ist | mit BUSY abgelehnt (unten) | genommen |
| eine Spannung der Sitzung, die vom Sollwert des PD mini abweicht | die Schiene ändert sich für jeden Port; die anderen Kanäle sind nach der Regel darüber OFF | das Bit in PORT_WANT jedes anderen Ports wird gelöscht, bevor der PD mini sich ändert; ein neues Bit wird mit BUSY abgelehnt, bis die Sitzung loslässt, danach braucht es das 2s-Halten des Panels |
| ein gefundenes BEC (irgendein Bit in BEC) | CONNECT abgelehnt: KST BUSY, Hitec HELD, OPEN von ESC wire HELD | ebenso |

- Ein Kanal ist aktiv, solange ein Slot von OUTPUTS oder ein
  Programmierport mit einer Funktion außer NONE an den Pin seines Ausgangs
  gebunden ist, oder solange sein `SOURCE` in PASS PASS-THROUGH ist. Ein
  Kanal auf BENCH zählt über seinen Slot.
- Ohne die Schalter bleibt jeder andere Kanal für die ganze Sitzung aus:
  von CONNECT (OPEN von ESC wire), bis die Sitzung loslässt, wird ein
  Schreiben, das einen Kanal an einem anderen Ausgang aktiviert, mit BUSY
  abgelehnt, beurteilt beim Schreiben gegen die Sitzungen, wie sie dann
  stehen (`shared/outputs/rail_bind.c`). Das ist ein Schreiben von OUTPUTS
  oder OUTPUTS_HI oder ein COMMIT von BIND, das einen Treiber an einen
  Ausgang bindet, den kein Slot trieb (`WHY` 6, ein Programmierport), ein
  Schreiben von PROG, das einem Port mit Pin eine Funktion außer NONE gibt
  oder einen solchen Port an einen anderen Ausgang legt, und ein Schreiben
  von PASS, das ein `SOURCE` auf PASS-THROUGH setzt. Ein Schreiben, das die
  Kanäle lässt, wie sie sind, oder einen abschaltet, wird genommen. Mit
  den Schaltern folgen diese Schreiben den eigenen Regeln ihrer Pages.
- Die Ports, die eine Sitzung für eine andere Spannung abschaltet, bekommen
  in PASS `SOURCE` OFF, außer einem Kanal auf BENCH, dessen Pin ein Slot
  hält. Ein Kanal kommt nur mit einem neuen Schreiben von PASS zurück auf
  PASS-THROUGH.
- Eine Programmiersitzung zur Zeit auf dem Modul: solange eine Sitzung
  von KST, Hitec oder ESC wire einen Port hält, wird CONNECT an jedem
  anderen Port abgelehnt (KST BUSY, Hitec HELD, ESC wire HELD). Jedes
  CONNECT wird an den Kanälen geprüft, wie sie bei seinem eigenen Frame
  stehen: ein Schreiben von PROG oder OUTPUTS früher im selben Stapel von
  Frames zählt. Das OPEN
  von ESC wire wird am Ausgang seines Ziels geprüft, bevor etwas schaltet:
  abgelehnt mit `NO_PIN`, solange eine KST- oder Hitec-Sitzung einen Port
  hält, mit einem gefundenen BEC und ohne die Schalter, solange ein anderer
  Kanal aktiv ist.
- Das OFF der Sitzung wird immer genommen und lässt den PD mini, wie er
  ist. Ihr ON wird abgelehnt (KST-Ergebnis 32, oder 19 in der Aus-Zeit eines
  Zyklus beim OFF des Panels ohne einen Fehler daneben, Hitec-Ergebnis 3), solange
  TRIPPED steht (bis RAIL 1 des Panels es löscht), ohne lebenden
  Heartbeat, auf einem abgelehnten Chip, bevor die Critical-Grenzen
  gehalten werden, an einem Throttle-Ausgang (unten für ein Ziel von ESC
  wire oder YGE), mit einem gefundenen BEC, ohne die Schalter, während ein anderer Kanal aktiv ist, und nach dem OFF
  des Panels (RAIL 0, PORT_WANT ohne das Bit der Sitzung oder OUTPUT 0 der
  Page SUPPLY) oder einem abgelaufenen ON, bis die Sitzung loslässt. Ein
  Auslösen beendet außerdem den Halt der Sitzung an der Schiene: kein
  späteres ON dieser Sitzung wird genommen.
- Ist der PD mini an der Spannung der Sitzung an und ein anderer Port an,
  lässt das ON der Sitzung die Spannung des PD mini und die anderen Ports,
  wie sie sind. Sonst wird der PD mini auf die Spannung der Sitzung
  gestellt: aus und wieder an, solange der Ausgang der Sitzung aus ist, und
  mit dem Ausgang an nur auf eine Spannung, die nicht höher ist als die,
  mit der er läuft
  ([Die Versorgung eines Programmierports](Safety-de.md#die-versorgung-eines-programmierports)).
- Die Stromgrenze: solange der PD mini ein Servo versorgt (der Ausgang der
  Sitzung an, oder ein anderer Port an der Spannung der Sitzung an), wird
  die Grenze der Sitzung nur genommen, wenn sie niedriger ist als die des
  PD mini, und dann für jeden Port, den der PD mini speist; eine höhere wird
  nicht genommen. Ohne versorgtes Servo wird sie genommen wie erbeten.
- Mit dem Ausgang der Sitzung aus wartet ihr ON auf den PD mini: der
  Ausgang (und ohne die Schalter die Schiene) wird nur auf frische
  Messungen des Ausgangs des PD mini eingeschaltet, genommen nach dem ON
  (SAMPLES weitergezählt; hat das ON den PD mini verstellt, zählt die erste
  Messung danach nicht). Jede zählt mit dem PD mini online, an gelesen, mit
  erbetenem und zurückgelesenem Sollwert an der Spannung der Sitzung und
  seinem Ausgang von 300mV darunter bis 150mV darüber. Eine solche Messung
  schaltet den Ausgang ein, wenn das ON den PD mini nicht verstellt hat;
  wenn doch, 2 oder mehr hintereinander über 100ms. Eine Messung außerhalb
  dieses Bands oder 250ms ohne Messung beginnen das Fenster neu. Jede Regel
  darüber wird in jedem Durchlauf des Wartens und vor dem Einschalten des
  Ausgangs erneut geprüft, so beendet jedes stehende OFF das Warten: RAIL 0,
  PORT_WANT ohne das Bit der Sitzung, OUTPUT 0 der Page SUPPLY (auch
  solange der PD mini für ein laufendes Schreiben an bleibt), ein Auslösen,
  ein ausgebliebener Heartbeat und das eigene OFF der Sitzung. Nicht so innerhalb von 2500ms: der PD mini wird
  ausgeschaltet, wenn das ON ihn verstellt hat, der Ausgang bleibt aus, und
  das ON der Sitzung bleibt abgelehnt. Solange es wartet, liest die
  Versorgung der Sitzung erbeten an, weder an noch aus. Jede Sitzung
  misst, was vom Strom des Servos abhängt, ab dem Durchlauf, in dem ihre
  Versorgung zuerst an liest: ein Hitec-POWER beginnt dann sein Lauschen
  (nur auf Board 3; sonst beim ON), ein KST-Zyklus seine 1000ms Wartezeit,
  ESC wire seinen Einstieg. Ihre eigenen Zeitgrenzen der Versorgung von
  3000ms begrenzen das ganze Warten; ein Hitec-POWER, dessen Versorgung
  abgeschaltet wird, bevor sie an liest, oder die nicht innerhalb von
  3000ms an liest, schaltet sie ab und endet mit Ergebnis 3.
- Ein ON der Sitzung aus RAIL 0 löscht die anderen Bits in PORT_WANT: die
  anderen Ports gehen nur mit dem eigenen Schreiben des Panels an.
- Solange eine Sitzung ihren Ausgang hält, wird ein Schreiben des Panels,
  das diesen Ausgang einschalten würde, mit BUSY abgelehnt. Ein Schreiben,
  das mit RAIL 0 beginnt, wird für RAIL trotzdem genommen. Mit den
  Schaltern gehört Bit k von PORT_WANT der Sitzung, solange sie Ausgang k
  hält: es liest gesetzt, Bit k eines Schreibens schaltet den Ausgang nie
  ein, und ein Schreiben ohne es ist das OFF des Panels für diesen
  Ausgang, wie RAIL 0.
- Das OFF des Panels (RAIL 0, oder PORT_WANT ohne das Bit der Sitzung)
  steht sofort in den Registern und schaltet jeden anderen Port sofort
  aus. Es steht als OFF für die Sitzung, wie der Rest des Schreibens auch
  beantwortet wird, auch in der eigenen Aus-Zeit der Sitzung, und beendet
  ein wartendes ON: das ON der Sitzung wird abgelehnt, und sie endet mit
  dem Ergebnis 32. Solange die Sitzung in den Speicher ihres Geräts schreibt (ein KST
  WRITE, RESTORE oder RELEASE, ein Hitec-Schreiben und seine 150ms
  danach, ein Schreiben von ESC wire, ein Schreiben von YGE vom ersten
  Frame bis zum Ende seines Lesens danach, wie für die Page SUPPLY), bleibt der Ausgang der Sitzung an und
  PORT_ON zeigt ihn, bis das Schreiben endet, höchstens 10000ms nach dem
  OFF. Ab diesem OFF wird das eigene ON der Sitzung abgelehnt, bis sie
  loslässt.
- Ein ausgebliebener Heartbeat, der Failsafe des Links und ein Auslösen
  werden nicht gehalten: die Schiene und jeder Port gehen im
  selben Durchlauf aus, das Schreiben wird abgeschnitten, und das Servo
  hält die Frames, die vor dem Schnitt geschrieben waren. Eine KST-Sitzung
  endet abgebrochen in PWM, und das nächste CONNECT liest das Servo vor
  allem anderen.
- Ein Zielausgang von ESC wire oder YGE, den die Sitzung hält, ist für die
  Regeln der Sitzung, die POWER-Schreiben des Panels und das Halten der
  Throttles in jedem Durchlauf kein Throttle: die Sitzung hält seinen
  Generator, kein Throttle-Puls erreicht ihn. Sein Ziel ist durch seine
  Bindung ein Throttle (ESC wire nimmt nur einen THROTTLE-Slot), ohne
  diese Ausnahme endete also jedes geschaltete ENTER mit dem Ergebnis
  SUPPLY. Ab dem Durchlauf, in dem die Sitzung loslässt, ist der
  Ausgang wieder ein Throttle. Jeder andere Throttle-Ausgang behält die
  Regeln. Das Ziel ist das der Sitzung selbst: der Pin des Ziels von ESC
  wire ab OPEN, bis die Page wieder frei ist (STOPPING und `NOT_BACK`
  eingeschlossen, solange die Leitung keinen Pin hält), oder der Pin des
  Ports, den YGE_PROG hält. Ein Pin, den eine andere Page derweil
  erfragt, etwa der eines abgelehnten KST-ENTER, verschiebt weder die
  Ausnahme noch den Ausgang der Sitzung. Board 4 findet den Ausgang der
  Sitzung auf dieselbe Weise.

`test/host/test_prog_rail.c` hält die Regeln; `test_prog_rail_kst.c` und
`test_prog_rail_hitec.c` lassen eine KST- und eine Hitec-Sitzung mit und
ohne die Schalter darauf laufen, `test_prog_rail_esc.c` und
`test_prog_rail_yge.c` eine Sitzung von ESC wire und von YGE an einem
Throttle-Ausgang; `test_prog_rail_off.c` stellt jedes OFF
gegen ein wartendes ON; `test_rail_bind.c` stellt jedes aktivierende
Schreiben vor, während und nach einer Sitzung, und ein Binden als Throttle
gegen einen versorgten Port.

#### Programmieren an der Schiene von Board 4

Auf Board 4 ist die Versorgung einer Sitzung von KST, Hitec, ESC wire oder
YGE der Wandler des Schienen-Controllers über den Schalter des Ausgangs
(`shared/rsn9/rsn9_prog.c`, `firmware/iomcu/src/iomcu_rsn9.c`). Der
Ausgang der Sitzung wird wie auf Board 3 bestimmt. Jede Regel von
[Programmieren an der gemeinsamen Schiene](#programmieren-an-der-gemeinsamen-schiene)
gilt, mit dem Wandler an der Stelle des PD mini:

| Board 3 | Board 4 |
| --- | --- |
| der Sollwert des PD mini | `RAIL_MV`, der Sollwert des Wandlers; die Spannung der Sitzung wird auf 800mV .. 8400mV begrenzt, und der Controller begrenzt REF auf 063Fh (F13) |
| der PD mini an, RAIL 1 | RAIL 1: der Controller läuft |
| der Schalter von Port k | Bit k von PORT_WANT, das die Port-Freigabe des Controllers treibt |
| frische Messwerte am Ausgang des PD mini (`SAMPLES`) | die RAIL-Messwerte des Controllers, einer je Schritt von 1ms |
| ein Messwert im Band: der PD mini online, an gelesen, sein Sollwert verlangt und zurückgelesen | der Controller in RUN, sein Sollwert verlangt und in REF geschrieben (zurückgelesen, F13), RAIL von 300mV unter bis 150mV über der Spannung |
| der PD mini nach einem Warten, das ihn bewegt hat, aus | RAIL 0 |
| die Stromgrenze der Sitzung | nicht angewandt: IOUT_LIMIT des Wandlers und die Critical-Grenze des INA3221 des Ports (4,0A) gelten; die Sicht der Sitzung meldet 4000mA |
| die Eingangsspannung des PD mini (die Regel von 1,0V Abstand) | nicht gemeldet: der Buck-Boost-Wandler braucht keinen Abstand |

- Ein ON der Sitzung aus RAIL 0 setzt RAIL 1 mit jedem anderen Port aus:
  der Controller führt seinen Start aus, beim ersten Start nach dem Start
  des IOmcu mit jedem Starttest (F7 Schritt 1, F8, F9a, F9b, die
  Port-Prüfung), und der Ausgang geht erst an, wenn RAIL die Spannung
  100ms lang in RUN liest. Am Board-Modell von `test/host/rsn9_fake.h`
  sind das 616ms ab dem ON bei einem ersten Start und 128ms bei einem
  späteren; auf der Hardware nicht gemessen. Das Warten endet bei 2500ms
  abgewiesen, wie auf Board 3, unter den eigenen Versorgungs-Timeouts der
  Sitzungen von 3000ms.
- Das ON wird auch abgewiesen, solange der Controller nicht starten kann:
  keine Portschalter, ein fehlgeschlagener Starttest, der ihn hält, ein
  Testlauf der Prüfstandskonsole, ein Fehler, den noch kein RAIL 0
  gelöscht hat. `REASON` hält dann den Grund des Controllers, wie bei
  einem abgewiesenen RAIL 1. Die Versorgung der Sitzung liest schon vor
  dem Verlangen gesperrt, ESC wire und YGE weisen ENTER also mit
  `SUPPLY_OFF` ab.
- OUTPUT 0 der Page SUPPLY, die die Sitzung hält, ist das OFF des Panels
  für den Ausgang der Sitzung: es wartet auf ein laufendes Schreiben wie
  PORT_WANT ohne Bit k, und das ON der Sitzung bleibt abgewiesen, bis sie
  loslässt.
- In F8 pausiert der Controller den Heartbeat selbst: ein wartendes ON
  wird mit dem Heartbeat als lebend beurteilt, wie die Page. Endet F8 ohne
  ihn, gehen die Page und die Sitzung aus.
- In F8 eines Starts, den das eigene ON der haltenden Sitzung begonnen
  hat, wird die Page der Sitzung (KST, Hitec, ESC wire, YGE) mit dem
  Heartbeat als lebend und ohne die Stopp-Flanke des Heartbeats
  geschrittet, ENTER überdauert also die Pause von 300ms. Der Failsafe
  des Links stoppt sie sofort, wie immer. Ein STOP oder ein Heartbeat,
  der in diesem F8 ausbleibt, ist auf dem IOmcu nicht von der Pause zu
  unterscheiden und erreicht die Sitzung, wenn F8 endet: höchstens 800ms
  nach Beginn der Pause (die 300ms Pause und bis zu 500ms, bis der
  Heartbeat zurückkommt), sonst scheitert der Controller mit NO HEARTBEAT
  und die Page geht aus. Die Schiene ist in diesem ganzen F8 unter 1,0V
  (das Gate sperrt sie), in diesem Fenster ist also nichts versorgt. Ein
  Heartbeat, der außerhalb dieses F8 ausbleibt, stoppt die Sitzung
  sofort.
- Das RAIL 0 des Panels während eines Schreibens der Sitzung erreicht den
  Controller, wenn das Halten für das Schreiben endet (höchstens 10000ms
  nach dem OFF): Wandler und Ausgang der Sitzung bleiben bis dahin an,
  jeder andere Port geht sofort aus.
- Ein Fehler, während die Schiene der Sitzung läuft, löst die Page aus wie
  jeder Fehler des Controllers: jeder Port aus, der Prüfstand SAFE, und
  kein ON dieser Sitzung, bis sie loslässt und das RAIL 1 des Panels
  TRIPPED löscht. Der Write-Hold schiebt ihn nicht auf: `INA LOST`
  während eines Schreibens beendet das Schreiben, denn ein stummer
  INA3221 hat den Überstrom-Stopp seines Ports verloren. Das Servo
  braucht das Schreiben unter Umständen noch einmal.

`test/host/test_rsn9_prog.c` hält diese Regeln am Controller und am
Board-Modell; `test_rsn9_prog_esc.c` und `test_rsn9_prog_yge.c` lassen
eine Sitzung von ESC wire und von YGE darauf laufen.

#### Die Pages PASS und PASS_STAT

PASS (0x41) setzt die Quelle des Ausgangs jedes der 9 Kanäle des Moduls
und meldet die Pulse, die die Messung sieht; PASS_STAT (0x42) hält die
Zähler (`shared/outputs/pass_page.c`, der Decoder in `protocols/passthru`).
Board 3 liefert sie ab 4.41, Board 4 ab 4.46. Kanal k ist der
Servoausgang S(k + 1) mit seinem Empfängereingang IN(k + 1). Die Pins der
Messung kommen in 9 Paaren, ein Ausgang auf GPIO 16 + 2j und sein Eingang
auf GPIO 17 + 2j; jedes Board legt jeden Kanal auf ein Paar, in seiner
eigenen Reihenfolge:

| Board | S1 bis S9, Ausgangs-GPIO | IN1 bis IN9, Eingangs-GPIO |
| --- | --- | --- |
| 3, der Core2350B | 16, 18, 20, 22, 24, 26, 28, 30, 32 | 17, 19, 21, 23, 25, 27, 29, 31, 33 |
| 4, das Servo Modul(9x) | 20, 16, 18, 24, 22, 26, 28, 30, 32 | 21, 17, 19, 25, 23, 27, 29, 31, 33 |

Auf Board 4 erreichen die Empfängereingänge den RP2354B über die Puffer
des Carriers. Die Reihenfolge ist die OUTBIND-Tabelle des Boards (`out[]`
in `shared/outputs/out_board_rsn.c` und `out_board_rsn9.c`); eine
Tabelle, deren Pins keine Permutation der 9 Paare sind, lässt
PASS-THROUGH abgelehnt und setzt `FLAGS` Bit 3 (`pass_page_outs()`). Jede
Regel unten gilt auf beiden Boards gleich.

Zwei PIO-Programme (programmable input/output) laufen ab dem Start in
PIO0, bevor ein Ausgangsslot bindet. MIRROR kopiert jeden Eingang in jedem
Takt auf seinen Ausgang (6,7ns bei 150MHz): eine Flanke erreicht das
Ausgangspad 2 bis 3 Takte, 13,3 bis 20ns, nachdem sie den Eingangspin
erreicht, vor dem Eingangspuffer und dem Ausgangswiderstand der
Trägerplatine, deren Verzögerungen nicht bekannt sind. CAPTURE schiebt bei
jeder Änderung den Zustand aller 18 Pins; zwei verkettete DMA-Kanäle
(direct memory access) schreiben jeden Zustand und den 1-µs-Timer in einen
Ring von 64KiB mit 8192 Ereignissen, den die Hauptschleife in jedem
Durchlauf leert.

| `SOURCE` | Ausgangspad | Ausgang |
| --- | --- | --- |
| 1 PASS-THROUGH | PIO0 (MIRROR), solange die Bank für die Rolle von Kanal k ARMED ist; sonst und in SAFE low getrieben | der Puls des Empfängers |
| 2 BENCH | der auf dem Pin gebundene Ausgangsslot, falls einer | der Ausgang der Bank, wie am Prüfstand |
| 0 OFF | low getrieben | nichts |

- Board 3 startet mit BENCH auf jedem Kanal. Board 4 (das Servo Modul(9x), ab 4.49)
  startet mit PASS-THROUGH auf jedem Kanal, dessen Ausgangspin kein
  gespeicherter OUTPUTS-Slot und kein Programmierport hält, sobald diese
  wiederhergestellt sind (`thru_default()`); ein gehaltener Kanal startet
  mit BENCH. Ohne den Capture (`FLAGS` Bit 3) bleibt jeder Kanal BENCH.
  Die Bank ist beim Start SAFE, also gehört kein Pad MIRROR vor einem ARM
  für die Rolle des Kanals. `SOURCE` wird über einen Neustart nicht
  gehalten.
- Ein Schreiben, das eine `SOURCE` ändert, während die Bank ARMED ist,
  wird mit BUSY abgelehnt; ein Schreiben der geltenden `SOURCE`s wird
  genommen. Werte über 2 werden mit BAD_VALUE abgelehnt. Ein Schreiben wird
  ganz oder gar nicht genommen.
- OFF und PASS-THROUGH halten den Ausgangspin: von BENCH zu einem der
  beiden wird mit BUSY abgelehnt, solange ein Ausgangsslot, ein
  Programmierport, die Versorgung, der Sensorbus, der Phasenabgriff oder die
  ESC-Leitung ihn hält, und ein Schreiben auf OUTPUTS oder PROG, das einen
  gehaltenen Pin nennt, wird wie für einen reservierten Pin abgelehnt. Ein
  Programmierport zählt ab seinem Schreiben von PIN, auch ein SERVO-PWM-Port,
  der vor seiner Session gebunden ist.
- Jeder Durchlauf der Hauptschleife setzt jedes gehaltene Pad neu, auf
  MIRROR oder low, damit ein Pad, das ein anderer Treiber inzwischen
  berührt hat, nach einem Durchlauf zurück ist.
- Ohne die Portschalter (FITTED 0 in POWER) wird ein `SOURCE`, das auf
  PASS-THROUGH wechselt, mit BUSY abgelehnt, solange eine
  Programmiersitzung offen ist
  ([Programmieren an der gemeinsamen Schiene](#programmieren-an-der-gemeinsamen-schiene)).
- PASS-THROUGH wird mit BAD_VALUE abgelehnt, wenn die Messung nicht läuft
  (Bit 3 von `FLAGS`). Auf einem Chip vor dem Stepping A4 startet nichts,
  und jede `SOURCE` außer BENCH wird mit NOT_ARMED abgelehnt.
- Die Rolle von Kanal k ist die von Kanal k in CHAN_CFG. Mit Surfaces
  allein ARMED (ARM 0x0004) bleibt ein Throttle-Kanal auf PASS-THROUGH
  low, und ein Surface-Kanal mit Throttles allein ARMED (ARM 0x0002). Eine
  Rolle, die SAFE wird, oder ein Kanal, dessen Rolle zu einer nicht ARMED
  wechselt, nimmt das Pad des Kanals im nächsten Durchlauf der
  Hauptschleife auf low.
- Ein Pad auf PASS-THROUGH geht in dem Durchlauf der Hauptschleife low, der
  SAFE sieht: ein STOP, der Failsafe, ein ausgebliebener Heartbeat und jeder
  Fehler. Ein Throttle-Kanal auf PASS-THROUGH leitet den Throttle-Puls des
  Empfängers durch; ein verlorenes Empfängersignal lässt den Ausgang low,
  und der eigene Failsafe des ESC greift.
- Die Messung läuft in jedem Zustand, auch in SAFE.

Die Regeln des Decoders, an jedem Eingangs- und Ausgangspin:

| Größe | Regel |
| --- | --- |
| Pulsbreite | Stempel der fallenden Flanke minus Stempel der steigenden, Auflösung 1µs |
| Glitch | ein High unter 400µs oder über 2600µs: gezählt, nicht als Puls genommen |
| Rahmenperiode | steigende zu steigender Flanke zweier genommener Pulse; eine Periode über 1s wird nicht gelernt |
| verpasste Rahmen | eine Lücke über 1,5 Perioden zählt round(Lücke / Periode) - 1; zwei solche Lücken hintereinander, die sich um höchstens 1/8 unterscheiden, sind eine neue Rate, und die zweite zählt nichts |
| verlorenes Signal | kein Puls für 3 Perioden oder 100ms, je nachdem, was länger ist: Breite und Periode lesen 0, und die Lücke, die den Verlust beendet, zählt keinen verpassten Rahmen |

Ein Ausgang mit bidirektionalem DShot wird nicht dekodiert: sein eigener
Empfänger liest die Leitung, und `OUT_US` liest 0. Die Highs eines
Ausgangs mit einfachem DShot sind Glitches.

Die Größen werden in Fenstern von 50ms veröffentlicht. `WINDOW` zählt die
Fenster modulo 65536; `IN_US`, `OUT_US`, `LOST`, `GLITCH` und PASS_STAT
sind die des zuletzt geschlossenen Fensters. `FLAGS` sagt, was seine Größen
unbekannt gemacht hat, eine Messlücke und kein Fehler:

| Bit | Bedeutung |
| ---: | --- |
| 0 | die DMA hat den Ring überrundet: der Leser hat verworfen, was darin war, die Werte von vor diesem Leeren behalten und beim neuesten Zustand neu begonnen |
| 1 | eine Programmier-Session war offen: KST oder Hitec an einem Programmierport, oder ESC wire an einem Programmierport oder einem Ausgangsslot; die Flanken ihrer Leitung fluten den Ring |
| 2 | das FIFO von CAPTURE war voll und hat einen Zustand verworfen: behandelt wie eine Überrundung, das Leeren rückgängig gemacht und der Decoder neu gestartet, damit kein Puls über die Lücke gepaart wird |
| 3 | die Messung läuft nicht; jede Größe liest 0 |

Der Ring hält unter 195.000 Ereignissen/s 42ms, das längste Flash-Fenster.
`tools/pio_budget.py` nennt die Ausgangsmischungen darüber.

PASS_STAT: `MISSED` sättigt bei 65535, `FRAMES` zählt modulo 65536, und
`GLITCHES` (alle Eingänge) sättigt bei 65535. Eine 1 in RESET nimmt die
Zähler des Decoders sofort als neue Null; 0 wird genommen und tut nichts;
über 1 wird mit BAD_VALUE abgelehnt. `PERIOD` ist kein Zähler und bleibt.

`test/host/test_pass_page.c` hält die Pages,
`test/host/test_pass_page_rsn9.c` die Kanalreihenfolge von Board 4, seine
Messwerte und Pads, `test/host/test_pass_decode.c` den Decoder, `test/host/test_pass_ring.c` den Ring und sein Überrunden und
`test/host/test_pass_pio.c` beide PIO-Programme in einem Modell der State
Machine, durchgehend bis in den Decoder.

### Das Servo Modul(9x)

Board 4 ist das Servo Modul(9x): ein RP2354B (der RP2350B-Die mit 2MB
W25Q16JV-Flash im QFN-80-Gehäuse, kein PSRAM), verlötet auf seiner
Trägerplatine, Image `rcbench-iomcu-rsn9.*`
(CMake `IOMCU_BOARD=rsn9`, Board-Header
`firmware/iomcu/boards/rcbench_rsn9.h`, Partitionstabelle
`firmware/iomcu/partitions-rsn9.json`). Die Pins stehen in
`shared/outputs/include/rsn9_pins.h`, der Katalog in
`shared/outputs/out_board_rsn9.c`; die Quelle sind die
Integrationsnotizen des Servo Modul(9x), Abschnitt 10.1, Regeln F1 bis F13.

| Signal | GPIO | Im Katalog |
|---|---|---|
| S1 bis S9, die Servoausgänge | 20, 16, 18, 24, 22, 26, 28, 30, 32 (PWM-Slices 2, 0, 1, 4, 3, 5, 6, 7, 8, Kanal A) | frei, Pad 1 bis 9 |
| IN1 bis IN9, die Empfängereingänge | ein GPIO über jedem Ausgang | reserviert, Pad 1 bis 9 |
| I2C0 SCL, SDA: INA3221 0x40 bis 0x42, HUSB238 0x08, J826 | 1, 4 | frei, Pad 2 und 3 (Pins von J826) |
| UART0 TX, RX zum ES3C28P (UART-Aux-Funktion) | 2, 3 | nicht gelistet |
| PORT_EN1 bis PORT_EN9 | 5, 7, 8, 9, 10, 11, 12, 13, 14 | nicht gelistet |
| CRIT_N | 6 | nicht gelistet |
| LED_STATUS, aktiv high | 15 | nicht gelistet |
| I2C1 SDA, SCL: TPS55285 0x75 | 34, 39 | nicht gelistet |
| RAIL_EN | 35 | nicht gelistet |
| TPS_INT_N | 36 | nicht gelistet |
| HB_MCU, HEARTBEAT über 22kΩ | 37 | nicht gelistet |
| VIN_SENSE (ADC-Eingang 2), RAIL_SENSE (ADC-Eingang 6) | 42, 46 | nicht gelistet |
| SW_FITTED, low mit bestückten Port-Schaltern | 47 | nicht gelistet |
| nicht verbunden | 0, 38, 40, 41, 43, 44, 45 | nicht gelistet |

- CATALOGUE listet die 18 Servoausgänge und Empfängereingänge und den
  Sensorbus, 20 Pins. Das Pad eines Kanals ist die Kanalnummer, die neben
  beiden Steckerleisten gedruckt ist; S3 und IN3 sind also beide Pad 3.
  SCL und SDA tragen ihre Pinnummern an J826, 2 und 3. Jeder nicht
  gelistete Pin ist reserviert. SHAPE, ARTWORK und PADS lesen 0.
- OUTPUTS und BIND_OUT: ein Slot mit Treiber sitzt auf S1 bis S9. PROG:
  der PIN eines Ports ist einer von S1 bis S9 oder `LINK_PG_PIN_NONE`.
- SENSE liegt auf I2C0, SDA GPIO 4 und SCL GPIO 1, ein Paar eines
  I2C-Blocks; ein SENSE-Schreiben anderer Pins wird mit BAD_VALUE
  abgelehnt. SENSE_MAP hält die drei INA3221 an 0x40 bis 0x42 bestückt,
  Kanal c beobachtet S(c + 1), 20-mΩ-Shunts, nur lesend: SENSE liest ihre
  Shunt- und Busregister und schreibt nichts an sie. Der INA228 des
  J826-Moduls gehört SENSE
  ([Bauteile, die ein anderer Master einrichtet](LinkSensors-de.md#bauteile-die-ein-anderer-master-einrichtet)).
- Das Image reserviert beim Start jeden GPIO außer S1 bis S9 sowie GPIO 4
  und GPIO 1 (`RSN9_RESERVED_MASK`, die Maske des Katalogs). Die Pins von
  SENSE werden gegen diese Menge geprüft, daher werden das gespeicherte
  SENSE und SENSE_MAP beim Start übernommen und SENSE_WIN_A und
  SENSE_WIN_B füllen sich ab dem ersten Fenster.
- SUPPLY und TONE halten keinen Pin (`OUTBIND_NO_GPIO`): der HUSB238 und
  der TPS55285 gehören zur Schiene. Das Schreiben eines Pins wird mit
  BAD_VALUE abgelehnt.
- Die PIO-Blöcke laufen auf GPIO-Basis 16 wie auf Board 3, und ein Ausgang
  auf PIO kommt in PIO1 oder PIO2 (`shared/outputs/include/rsn_pio.h`). PIO0 hält
  nur MIRROR und CAPTURE, 6 seiner 32 Worte und 2 seiner 4 State
  Machines: kein PD-mini-UART. Seine 2 freien State Machines nehmen
  nichts auf, da jedes Binden eines Ausgangs oder einer Leitung sie zuerst
  belegt. Die festen DMA-Kanäle sind die 3 von Board 3 (CAPTURE 2, der
  Empfang des UART-Links 1); der VIN- und RAIL-Sampler liest den
  ADC-FIFO aus seinem Interrupt und belegt keinen. Ausgänge, Sitzungen
  und die PPM-Grenze aus
  [Throttle-Ausgänge auf Board 3](#throttle-ausgänge-auf-board-3) gelten
  unverändert; `tools/pio_budget.py --board 4` prüft sie.
- PASS und PASS_STAT (4.46): die Durchleitung von Board 3 auf den Paaren
  aus [Die Pages PASS und PASS_STAT](#die-pages-pass-und-pass_stat), ihr
  Ringe von 64KiB im SRAM. Das Image läuft aus dem SRAM: seine DMA-Ringe
  liegen am oberen Ende der 512KiB, ab 0x2006C000, und vom Ende seines
  `.bss` bis zu ihnen bleiben 15.840 Byte frei (Board 3: 38.940;
  [Performance: IOmcu-SRAM](Performance-de.md#iomcu-sram)). Das
  Konsolen-Image des Servo Modul(9x) lässt die Durchleitung weg: mit dem Code der Konsole
  überlaufen die Ringe den SRAM um 8.396 Byte, und dieses Image lehnt PASS
  und PASS_STAT mit BAD_PAGE ab.
- Der Link läuft auf UART0 mit 1Mbaud, TX GPIO 2 und RX GPIO 3, über die
  UART-Aux-Funktion. Der Heartbeat ist GPIO 37.
- Das Stepping des Chips wird wie auf Board 3 beurteilt: vor A4 wird nichts
  getrieben, und STATUS trägt das Fehlerbit.

Das Image setzt die Pads in der ersten Anweisung von `main()`
(`firmware/iomcu/src/iomcu_rsn9_hw.c`):

| Regel | Pads |
|---|---|
| F2 | GPIO 42 und 46 analog: keine Pulls, Eingangspuffer aus |
| F3 | Pull-down von CRIT_N an. Pull-down von GPIO 37 an, solange UART0 still ist (noch kein Frame, oder 200ms keiner), aus, solange der Link läuft |
| F4 | keine Pulls auf GPIO 1, 4, 34, 39 und 36 |
| F5 | 12mA auf GPIO 1, 4, 34 und 39 |
| F12 | 12mA auf S1 bis S9 |
| sonst | RAIL_EN und PORT_EN1 bis 9 Ausgänge, low; SW_FITTED ein Eingang mit Pull-up; die nicht verbundenen Pins Eingänge mit Pull-down |

Der VIN- und RAIL-Sampler (F1). Der ADC wandelt VIN_SENSE und RAIL_SENSE
im Round Robin mit 20.000 Wandlungen pro Sekunde, ein Paar alle 100µs.
Sein FIFO-Interrupt liest jedes Paar, mit höchster Priorität auf Core 0.
VIN = Wert × 3,31V / 4096 × 37,7 / 4,7 und RAIL = Wert × 3,31V / 4096 ×
133 / 33. Ein VIN unter 8,0V (Wert unter 1235) oder ein RAIL über 9,0V
(Wert über 2763, F13) bei laufender Schiene nimmt RAIL_EN im Interrupt auf
low und hält den Schnitt, bis die Freigabe der Schiene auf low gesetzt
wird. Von der Wandlung bis RAIL_EN low: höchstens 200µs plus der Eintritt
in den Interrupt. Vor jedem Flash-Fenster, das Interrupts bis zu 42ms
sperrt, geht RAIL_EN bei laufender Schiene auf low.

Die Freigabe der Schiene nimmt RAIL_EN nur auf high mit einem A4-Chip,
laufendem Sampler, aktivem Watchdog (F10), keinem gehaltenen Schnitt, VIN
ab 8,0V und RAIL bis 9,0V, und meldet, ob sie es tat. Der
Schienen-Controller läuft über POWER ([POWER auf Board 4](#power-auf-board-4)).
Der Build mit Prüfstandskonsole dieses Boards aktiviert den Watchdog wie
das freigegebene Image.

Aktuelle Einschränkungen:

- Die Werte nehmen ADC_AVDD als 3,31V, den typischen Wert von 3,16V bis
  3,42V. Mit ADC_AVDD an diesen Enden liegt die 8,0V-Schwelle zwischen
  7,64V und 8,27V VIN; die 1%-Widerstände des Teilers kommen mit ±1,5%
  dazu. Nicht an der Hardware gemessen. `rsn9 adc avdd` der
  Prüfstandskonsole setzt das gemessene ADC_AVDD bis zum nächsten Neustart
  ([Die Inbetriebnahme des Servo Modul(9x)](BenchConsole-de.md#die-inbetriebnahme-des-servo-modul9x)).

`test/host/test_board_fix_rsn9.c` hält den Eintrag des Boards, den
Katalog, die Slices, die Tabelle der Port-Freigaben, die Pins der Pages,
die Werte der Schwellen und die Regel des Heartbeat-Pull-downs.

#### Die USB-Statuszeile

Das Image des Servo Modul(9x) schreibt eine Statuszeile aus
key=value-Paaren auf seinen USB-Port (`shared/rsn9/include/rsn9_kv.h`, `firmware/iomcu/src/iomcu_report.c`),
für ein Programm wie die Android-App:

- alle 500ms, solange ein USB-Host den Port offen hat
  (`stdio_usb_connected()`), und sofort, wenn er ihn öffnet;
- nur, wenn der USB-Sendepuffer (2048 Byte) im selben Durchlauf Platz für
  die ganze Zeile hat. Eine Zeile ohne Platz entfällt; das Schreiben wartet nie auf
  einen Host, der nicht liest;
- nur Ausgabe: das Image liest nichts von USB.

Das Konsolen-Image schreibt dieselbe Zeile auf `rsn9 status kv`
([Die Inbetriebnahme des Servo Modul(9x)](BenchConsole-de.md#die-inbetriebnahme-des-servo-modul9x)).

```text
rsn9 kv v=1 state=RUN reason=0 kept=0 latch=0 ask=1 set_mv=5000 vin_mv=12000 rail_mv=4990 en=1 cut=0 on=1 want=1 fit=1FF bec=0 trip=0 hb=1 crit=1 tint=1 swf=1 chk=1 rst=0
```

Die Keys kommen in dieser Reihenfolge, ein Leerzeichen zwischen den
Paaren. Werte sind dezimal; `cut`, `on`, `want`, `fit`, `bec` und `trip`
sind hexadezimal ohne Präfix. Die längste Zeile hat 196 Zeichen, 198 Byte
mit dem CR LF, mit dem der USB-Port sie beendet (197 mit dem LF der
Konsole).

| Key | Wert |
|---|---|
| `v` | die Version der Zeile, 1 |
| `state` | der Zustand des Controllers: OFF, ACK, RAMP, F7, F8, F9A, F9B, PORTS, RUN, HOLD, FAULT |
| `reason` | der letzte Fehler des Controllers, nummeriert wie POWER `REASON` (0 keiner, 1 bis 26) |
| `kept` | der Fehler, den `REASON` bis zum nächsten angenommenen RAIL 1 hält |
| `latch` | 1: ein Starttest ist fehlgeschlagen; gehalten bis zum Neustart des IOmcu |
| `ask` | 1: die POWER-Page fordert die Schiene an |
| `set_mv` | der Sollwert, mV |
| `vin_mv` | VIN, mV |
| `rail_mv` | RAIL gemessen, mV |
| `en` | Pegel von RAIL_EN, 1 high |
| `cut` | die gehaltenen Schnitte des Samplers |
| `on` | POWER `PORT_ON`: Bit k ist Port k+1 |
| `want` | POWER `PORT_WANT` |
| `fit` | POWER `FITTED` |
| `bec` | POWER `BEC` |
| `trip` | POWER TRIPPED |
| `hb` | 1: der Heartbeat des Displays läuft |
| `crit` | Pegel von CRIT_N, 1 high (kein kritischer Alarm) |
| `tint` | Pegel von TPS_INT_N, 1 high (kein Wandlerfehler) |
| `swf` | 1: SW_FITTED liest die Port-Schalter bestückt |
| `chk` | 1: die Port-Prüfung ist zu Ende gelaufen |
| `rst` | Starts aus HOLD seit dem Start des IOmcu |

Ein Leser nimmt nur ganze Zeilen, mit LF beendet: `rsn9_kv_parse()` liest
bis zum ersten CR, LF oder 0, lehnt eine andere Version, einen fehlenden
oder verschobenen Key und einen Wert außerhalb des Bereichs ab und übergeht
Paare nach `rst`, gleich wie lang. Eine Zeile, die
innerhalb der Ziffern von `rst` abgeschnitten ist, wird nicht als
abgeschnitten erkannt. `test/host/test_rsn9_kv.c` hält den Hin- und
Rückweg der Zeile, ihre Länge und den 500ms-Takt.

### Abgelehnte Frames

Ab 4.21 zählt der IOmcu die CAN-Frames, die er empfängt und nicht
dekodiert, und veröffentlicht die Zahl in STATUS (0x01) Register 8 und 9
(`LINK_ST_REFUSED_LO` und `LINK_ST_REFUSED_HI`), die niederwertige Hälfte
zuerst. Ein Frame wird an einer von zwei Stufen abgelehnt, beim UART an
einer von drei:

| Stufe | Abgelehnt | Code |
| --- | --- | --- |
| Empfangspuffer | ein 11-Bit-Identifier, ein Remote Frame (RTR, Remote Transmission Request), ein DLC (Data Length Code) über 8 | `mcp2515_recv_next()` in `shared/can/mcp2515.c` |
| Link-Dekodierung | ein unbekannter Op, ein Count über das Ende einer Page, ein DLC, der nicht zum Count passt (ein READ mit Nutzdaten, ein DATA, dessen Nutzdaten nicht 2 Byte je Register sind) | `link_can_decode_counted()` in `shared/link/link_can.c` |
| UART-Decoder, Boards 3 und 4 | eine falsche CRC-16, ein DLC über 8, ein COBS-Fehler, eine Länge, die nicht zum DLC passt, ein Identifier über 29 Bit, mehr als 16 Byte vor einem 0x00, Bytes vor dem ersten 0x00 ([Der UART-Transport](#der-uart-transport)) | `link_uart_feed()` in `shared/link/link_uart.c` |

Die Frames des CAN-Selbsttests werden beantwortet, nicht abgelehnt, und
nicht gezählt. Ein READ, den ein Panel mit ESP-IDF v5.5.0 oder v5.5.1 als
DLC 8 statt DLC 0 sendet, wird bei der Link-Dekodierung abgelehnt und
gezählt.

Die Zahl ist eine vorzeichenlose 32-Bit-Zahl. Sie ist 0 nach dem Einschalten
und nach jedem Neustart des IOmcu, nichts über den Link setzt sie
zurück, und sie läuft von 4.294.967.295 auf 0 über.

Das Panel liest STATUS alle 500ms, und bei jeder 50ms-Abfrage, solange das
Band HWSTOP zeigt (`status_poll.h`, [STOP-Taster am Prüfstand](Safety-de.md#stop-taster-am-prüfstand)).
Ein Lesen von 10 Registern ist eine Anfrage und 3 Antworten, das schnelle
Lesen fügt also 18 Lesevorgänge, 72 Frames pro Sekunde hinzu, solange HWSTOP
steht. Einen 4.21-IOmcu fragt es nach 10
Registern, einen älteren nach den 8, die seine Page hat: eine 4.20-Page
weist einen Lesezugriff auf 10 Register mit BAD_RANGE ab, und damit fehlte
jeder Zähler von STATUS. Das Panel setzt seinen lokalen Zähler bei jedem
Link-Aufbau zurück und übernimmt den Wert aus dem ersten anschließenden
STATUS-Lesezugriff.

MOTOR & ESC zeigt die Zahl in seiner Kopfzeile nach der Abfragerate und dem
CAN-Fehlerstand, solange der Link steht und die Zahl über 0 liegt:
`Abgelehnte Verbindungsframes: 37`. Kein anderer Bildschirm zeigt sie. Die Logzeile beim Link-up `iomcu  frames ...
refused N` enthält sie ebenfalls. `ui_link_refused_label()` in
`shared/ui/frame/ui_band.c` baut das Label.

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.21 | 4.21 | wie oben |
| 4.21 | 4.20 oder älter | das Panel liest 8 STATUS-Register; die Zahl ist 0, und MOTOR & ESC zeigt kein Label |
| 4.20 oder älter | 4.21 | das Panel liest 8 STATUS-Register und sieht die Zahl nicht |

`test_mcp2515` und `test_link_can` prüfen die Zahl an jeder Stufe, einen
angenommenen Frame, der nichts hinzufügt, und den Überlauf bei 2^32.
`test_link_bringup` trägt die Zahl über CAN-Frames von der Page eines
IOmcu zum Panel, mit einem abgelehnten READ mit DLC 8, 0x0001FFFF
und dem Überlauf, und liest eine 4.20-Page ohne sie. `test_text` prüft das
Label: verborgen bei 0 und ohne Link, gezeigt über 0 auf Englisch und
Deutsch. Der Screenshot `docs/img/de/motor-refused.png` zeigt die Zahl 37.

### Firmware-Update über den Link

Ab 4.22 schreibt das Panel ein neues IOmcu-Image über CAN. Der
IOmcu ist ein RP2350. Sein Boot-ROM nutzt zwei gleich große Image-Slots,
die eine Partitionstabelle festlegt, und startet ein neues Image mit
TBYB (Try Before You Buy) auf Probe. Der Prüfstand hat keinen separaten Bootloader.

Der Flash des IOmcu (Modul mit 4MB, RP2350A):

| Bereich | Größe | Vor 4.22 | Ab 4.22 |
| --- | ---: | --- | --- |
| 0x000000 bis 0x001FFF | 8KiB | Image | Partitionstabelle |
| 0x002000 bis 0x1FEFFF | 2036KiB | Image | Slot A (Partition 0) |
| 0x1FF000 bis 0x3FBFFF | 2036KiB | Platz für das Image, ungenutzt | Slot B (Partition 1) |
| 0x3FC000 bis 0x3FDFFF | 8KiB | ungenutzt | Ausgangsspeicher, Datenpartition `store` (Partition 2) |
| 0x3FE000 bis 0x3FFFFF | 8KiB | Ausgangsspeicher | ungenutzt: einmal für alte Bindungen gelesen, nie geschrieben |

Ein Slot hat 2.084.864 Byte, 509 Sektoren zu 4KiB. Das Standard-Image hat
346.752 Byte, 17% eines Slots, bei 0.24.1-rc8. Der letzte Sektor bleibt ungenutzt, weil die
Umgehung für RP2350-E10 beim Laden einer UF2 (USB Flashing Format) auf einen
Chip mit Stepping A2 ihn löschen kann. `firmware/iomcu/partitions.json` ist
die Tabelle; der Build gibt ihre Offsets an den Code weiter und schlägt fehl,
wenn das Image nicht in einen Slot passt.

Der Speicher wird über seine Speicheradresse gelesen, durch das
XIP-Fenster (Execute In Place), das weder übersetzt noch cacht
(0x1C000000 + Offset): das Boot-ROM bildet den laufenden Slot auf 0x10000000
ab, also ist 0x10000000 + Offset eine Adresse im Slot, nicht im Speicher.
Ein Speicher ohne Eintrag liest einmal den alten Speicher bei 0x3FE000,
sodass die Bindungen das USB-Laden überstehen, das die Tabelle schreibt. Das
erste Speichern geht in den neuen Speicher.

Ein IOmcu ohne die Tabelle (ein Build vor 4.22 oder ein 4.22-Image,
allein über USB auf ein Modul ohne Tabelle geladen) läuft weiter und
meldet keine Slots: das Panel sagt dann, dass ein USB-Laden nötig ist. Das
eine USB-Laden, das die Tabelle schreibt, steht in
[Erster Lauf](FirstRun-de.md#die-partitionstabelle-des-iomcu).

#### Die Pages

UPDATE_CTL (0xF0), 32 Register:

| Register | Name | Bedeutung |
| ---: | --- | --- |
| 0 | `VERSION` | die eigene Version der Update-Register, 1; sie wächst, wenn am Ende ein Register oder Kommando hinzukommt |
| 1 | `STATE` | 0 untätig, 1 hasht den laufenden Slot, 2 empfängt, 3 empfangen, 4 prüft, 5 geprüft, 6 fehlgeschlagen, 7 aktiviert |
| 2 | `ERROR` | Grund der letzten Ablehnung: 0 keiner, 1 keine Slots, 2 Sperre zu, 3 Größe, 4 Reihenfolge, 5 CRC, 6 Flash, 7 Digest, 8 Zustand, 9 ein Image auf Probe, 10 Link still, 11 BUY abgelehnt, 12 kein solches Kommando |
| 3 | `SLOT` | der laufende Slot in Bit 0 bis 3 (0A, 1B, 15 keiner); Bit 8 das laufende Image ist auf Probe und wartet auf BUY; Bit 9 der erste Sektor des anderen Slots wartet auf sein Löschen |
| 4 | `SLOT_SECTORS` | Sektoren zu 4KiB in einem Slot, 509; 0 ohne Tabelle |
| 5 | `NEXT_BLOCK` | der Block, den COMMIT als nächsten nimmt |
| 6, 7 | `SIZE` | Bytes des Images der Sitzung oder des laufenden Slots, den HASH_RUNNING hasht, niederwertige Hälfte zuerst |
| 8 | `CMD` | ein Schreiben ist ein Kommando; ein Lesen gibt das zuletzt angenommene |
| 9 bis 11 | `ARG0` bis `ARG2` | die Argumente des Kommandos |
| 12 | `DIGEST_OF` | was `DIGEST` hält: 0 nichts, 1 den laufenden Slot, 2 das geschriebene Image |
| 13 bis 15 | | lesen 0 |
| 16 bis 31 | `DIGEST` | ein SHA-256-Digest (Secure Hash Algorithm), 32 Byte, in jedem Register das niederwertige Byte zuerst |

Ein Kommando ist ein Frame: ein Schreiben von 1 bis 4 Registern ab Register
8, die Argumente dahinter. Jedes andere Schreiben auf UPDATE_CTL wird mit
READ_ONLY abgelehnt. Ein Kommando, das nicht zum Zustand passt, wird mit
BAD_VALUE abgelehnt, der Grund steht in `ERROR`.

| Kommando | Wert | Argumente | Wirkung |
| --- | ---: | --- | --- |
| HASH_RUNNING | 1 | Bytes, niederwertige und höherwertige Hälfte | SHA-256 der ersten Bytes des laufenden Slots, das TBYB-Flag als gelöscht gelesen; nur untätig |
| BEGIN | 2 | Bytes des Images, niederwertige und höherwertige Hälfte | beginnt eine Sitzung: 1 Byte bis ein Slot, löscht den ersten Sektor des anderen Slots |
| COMMIT | 3 | Blocknummer, CRC-16 | UPDATE_DATA ist dieser Block |
| FINISH | 4 | | vergleicht den SHA-256 des Slots mit UPDATE_DATA Register 0 bis 15 |
| ACTIVATE | 5 | | schreibt den ersten Sektor, liest ihn zurück und startet neu in den Slot |
| ABORT | 6 | | beendet die Sitzung; der Slot hält kein Image |
| BUY | 7 | | behält das Image auf Probe; ohne ein solches bestätigt, ohne etwas zu tun |

UPDATE_DATA (0xF1) hält die 64 Byte eines Blocks in 32 Registern, in jedem
Register das niederwertige Byte zuerst. Nichts auf beiden Pages übersteht
einen Neustart.

#### Die Übertragung

1. Das Panel liest IDENTITY, dann UPDATE_CTL. BAD_PAGE auf UPDATE_CTL oder
   `SLOT` 15 beendet hier: der IOmcu nimmt Images nur über USB.
2. Das Panel hasht das Image, das es mitbringt, 8KiB je Schritt, und sendet
   BEGIN mit seiner Größe.
3. Für jeden 64-Byte-Block, der Reihe nach ab Block 0: 8 Daten-Frames in
   UPDATE_DATA, dann COMMIT mit der Blocknummer und ihrem CRC-16 (Cyclic
   Redundancy Check, CCITT-Polynom 0x1021 mit Startwert 0xFFFF, über die
   Bytes des Blocks). Der letzte Block ist der Rest des Images, und sein CRC
   deckt nur diese Bytes. Jeder Frame wartet auf seine Bestätigung; nichts
   anderes ist unterwegs.
4. Der IOmcu puffert 64 Blöcke und schreibt einen 4-KiB-Sektor, wenn
   der letzte davon committet. Dieses COMMIT wird erst beantwortet, wenn der
   Sektor gelöscht und programmiert ist, etwa 19,2ms.
5. FINISH: der IOmcu hasht den Slot wie geschrieben, mit dem ersten
   Sektor, wie er sein wird, 1KiB je Durchlauf, und vergleicht den Digest.
6. ACTIVATE: der IOmcu schreibt den ersten Sektor zuletzt, liest ihn
   zurück, antwortet und startet 20ms später als Flash-Update-Boot in den
   neuen Slot.
7. Das Boot-ROM prüft den SHA-256 des Images und startet es auf Probe unter
   seinem Watchdog von 16,7s; der IOmcu lässt seinen eigenen
   Schleifen-Watchdog von 500ms bis zum BUY aus
   ([Sicherheit](Safety-de.md#schleifen-watchdog-des-iomcu)). Das Panel wartet 500ms, liest IDENTITY, bis
   das neue Image antwortet, und schreibt BUY. Das Boot-ROM löscht das
   TBYB-Flag im Flash. Danach löscht der IOmcu den ersten Sektor des
   Slots, aus dem er kam, sodass das Boot-ROM beim nächsten Start ein Image
   zur Wahl hat. BUY wird bestätigt, sobald das Boot-ROM es angenommen hat.
   Ein Löschen, das scheitert oder auf die Sperre des Speichers wartet, bleibt
   offen: `SLOT` Bit 9 ist gesetzt, der IOmcu versucht es einmal je
   Sekunde erneut, solange die Sperre offen ist, und ein Start, der den
   ersten Sektor des anderen Slots außerhalb einer Sitzung oder einer Probe
   beschrieben findet, schuldet das Löschen erneut. Das Panel zeigt dafür
   nichts an. Ein IOmcu ohne eine Partitionstabelle, die er schreibt,
   hat keinen anderen Slot und löscht nichts.

Ein Block vor `NEXT_BLOCK` wird bestätigt und nicht noch einmal geschrieben:
ein COMMIT, dessen Bestätigung verloren ging, wird folgenlos erneut gesendet.
Jede andere Blocknummer wird mit ORDER abgelehnt. Ein Block, der seinen CRC
nicht besteht, wird abgelehnt und bis zu 3-mal neu gesendet. Ein teilweise
geschriebener Slot hält kein Image, das das Boot-ROM startet: der erste
Sektor wird bei BEGIN gelöscht und bei ACTIVATE geschrieben.

Das Image, das das Panel sendet, trägt das TBYB-Flag. Das Binary eines
Builds trägt keines, also startet ein über USB geladenes Image als normaler
Boot. Das Panel setzt das Flag in seiner Kopie beim Senden. Die
picobin-Version des Images für das Boot-ROM ist 1000 x Major + Minor und
Patch, 0.18.0 ist also Version 18.0.

#### Grenzen und Fehler

| Bedingung | IOmcu | Panel |
| --- | --- | --- |
| eine Sitzung oder ein Image auf Probe | lehnt ARM mit NOT_ARMED ab; SAFE wird nie abgelehnt | zeigt den Fortschritt, kein Band |
| Sperre des Speichers zu (Bank treibt, Ausgang der Versorgung an, Sitzung der Servo-Programmierung) | lehnt BEGIN, COMMIT und ACTIVATE mit BUSY ab | fragt erneut, gibt nach 10s auf |
| 5s keine Anfrage an UPDATE_CTL oder UPDATE_DATA in einer Sitzung; Anfragen an andere Pages zählen nicht | beendet sie mit Fehler 10 | beginnt wieder bei Block 0 |
| eine Sitzung bei der Prüfung gefunden, die dieses Panel vor einem Neustart oder einem verlorenen Link hinterlassen hat | mit ABORT beendet | prüft weiter: liest den Zustand erneut und fragt nach dem Hash |
| ACTIVATED bei der Prüfung gefunden | startet innerhalb von 20ms neu | liest erneut bis zum Neustart, gibt nach 10s auf |
| ein Neustart mitten in der Übertragung | die Sitzung ist weg | beginnt wieder bei Block 0, höchstens 3-mal |
| 4s keine Antwort | | gibt auf: `keine Antwort` |
| SHA-256 passt bei FINISH nicht | Zustand fehlgeschlagen, Fehler 7 | `kam beschädigt an, versuche es neu`, das alte Image läuft |
| kein BUY innerhalb 16,7s nach dem Neustart | das Boot-ROM startet neu in den alten Slot | gibt nach 12s auf: `startete nicht, versuche es neu` |
| Hash des laufenden Slots oder des Images | | gibt nach 10s auf |

Nach einem gescheiterten oder abgebrochenen Update läuft das alte Image
weiter; der andere Slot enthält kein startfähiges Image. Das nächste Update schreibt ihn wieder ab
Block 0.

#### Welcher Build läuft

Versionsnummern allein identifizieren einen Entwicklungs-Build nicht eindeutig. Beim Link-up vergleicht
das Panel den SHA-256 des mitgebrachten Images, das TBYB-Flag als gelöscht
gelesen, mit HASH_RUNNING des IOmcu über dieselbe Zahl von Bytes.

| Ergebnis | Panel |
| --- | --- |
| gleich | nichts |
| verschieden | der Alarm `IOmcu nutzt einen anderen Build. Aktualisiere ihn auf UPDATES.` oder die Zeile, die nennt, was das Öffnen zurückhält ([Bildschirme](Screens-setup-de.md#iomcu-update)); UPDATES öffnet sich auf dem Menü mit Schritt 2 (IOMCU), solange SERVO und MOTOR AUS sind, der Ausgang der Versorgung aus, der Funk des Panels ganz aus und keine Panel-Installation im Gang |
| ein Image auf Probe | schreibt sofort BUY und meldet `Neue IOmcu-Firmware dauerhaft übernommen.` |
| BAD_PAGE oder keine Slots | der Alarm `IOmcu kann nicht über CAN aktualisiert werden. Installiere die Firmware einmal über USB.` |

Die Prüfung läuft auch bei einer abweichenden Protokoll-Major: die
Identitätsregister und die Update-Pages antworten über Majors hinweg, und das
Update bringt den IOmcu auf die Major des Panels. SCHRITT ÜBERSPRINGEN in
Schritt 2 oder das Home-Feld, das UPDATES verlässt, lehnt das Angebot für
diese IOmcu-Version bis zum nächsten Panel-Neustart ab. Verdeckt der
Busfehler-Bildschirm nach einem Linkverlust UPDATES, bleibt das Angebot
unbeantwortet und kommt beim nächsten Link-Aufbau erneut. Ein älteres
mitgebrachtes Image wird ebenfalls angeboten; die Karte von Schritt 2 sagt
das dann. [Screens](Screens-setup-de.md#iomcu-update) zeigt Angebot und
Fortschritt.

Ein Panel, das ohne `RCBENCH_IOMCU_BIN` gebaut ist, bringt kein Image mit,
prüft nichts und bietet nichts an.

#### Zeit

Für das Image von 0.18 mit 191.592 Byte: 2.994 Blöcke, 9 Austausche je Block,
26.946 Austausche und 47 Sektoren. Ein Frame dauert bei 1Mbit/s 131 bis
160µs, die Buszeit von Anfrage und Bestätigung ist also 7,1 bis 8,6s, und
das Schreiben der Sektoren fügt 0,9s hinzu. Mit der Laufzeit von 334 bis
1400µs je Anfrage und Antwort aus [Budget](#budget) dauern die Austausche
9,0 bis 37,7s. Das ganze
Update, die Hashes des IOmcu und sein Neustart sind nicht gemessen.

Der simulierte IOmcu der Host-Suite führt ein Update in voller Größe
mit dem Image von 0.18.0 (184.872 Byte, 2.889 Blöcke) in 26.104 Austauschen
aus.

#### Kompatibilität des Updates

| Panel | IOmcu | Verhalten |
| --- | --- | --- |
| 4.22 mit Image | 4.21 oder älter | BAD_PAGE: der USB-Alarm; der Link läuft weiter |
| 4.22 mit Image | 4.22, ohne Tabelle | keine Slots: der USB-Alarm |
| 4.22 mit Image | 4.22 oder spätere Minor, mit Tabelle | prüfen, anbieten, aktualisieren |
| 4.22 mit Image | eine andere Major, 4.22 oder später | der Link bleibt unten; prüfen, anbieten, aktualisieren über die eingefrorenen Pages |
| 4.21 oder älter | 4.22 | die Update-Pages werden nie gefragt; der IOmcu läuft wie ein 4.21-IOmcu |

`test_link_update` führt die Pages des IOmcu und die Engine des Panels
über die Link-Schicht gegen einen simulierten Flash und ein simuliertes
Boot-ROM aus: Block 0, der letzte Teilblock, ein Image von genau einem Slot
und eines mit einem Byte mehr, ein CRC-Fehler, Blöcke außer der Reihe und
wiederholt, ein Neustart mitten in der Übertragung, NACKs, ein Linkausfall,
ARM während der Sitzung, eine geschlossene Sperre, ein falscher Digest, ein
fehlendes BUY, das BAD_PAGE eines 4.21-IOmcu sowie eine andere Minor
und Major. Dazu kommen ein Neustart des Panels, der die Sitzung in RECEIVING,
RECEIVED, VERIFYING und VERIFIED zurücklässt, während das gewöhnliche Polling
läuft, eine Sitzung, mit der nur das gewöhnliche Polling spricht, eine
Prüfung, die den fälligen Neustart findet oder einen Neustart, der nie kommt,
ein ABORT bei der Prüfung, das verloren geht, abgelehnt wird oder nicht
greift, und ein Löschen nach BUY, das scheitert oder auf die Sperre wartet, auch über einen
Neustart hinweg. `test_base_sha256` prüft den Hash an den Vektoren aus FIPS 180-4.
`test_link_pages` prüft die eingefrorenen Registernummern.

### Bit Timing

`shared/can/can_timing.c` berechnet die Segmentierung für den Takt jedes
Controllers und verlangt, dass die Bitrate exakt aufgeht. Beide Enden tasten
bei 75% des Bits ab:

| Controller | Takt | Prescaler | Quanta je Bit | tseg1 | tseg2 | sjw |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| TWAI (ESP32-P4) | 40-MHz-Quarz | 2 | 20 | 14 | 5 | 4 |
| XL2515 | 16-MHz-Quarz, intern halbiert | 1 | 8 | 5 | 2 | 2 |

Acht Quanta sind das Minimum für ein Bit. Deshalb braucht der XL2515 für
1Mbit/s einen 16-MHz-Quarz, und deshalb liegt sein Sample Point fest bei
75%; das TWAI-Timing ist darauf abgestimmt. `test_can_timing` prüft die Zeile des
XL2515. Für den TWAI-Controller prüft der Test den Abtastpunkt bei 75% und eine
Sprungbreite von mindestens 2, nicht die Werte der Zeile.

### Der UART-Transport

Board 3, der Core2350B des Servo Moduls, führt den Link statt über
CAN über einen UART (Universal Asynchronous Receiver-Transmitter) zum
ES3C28P des Moduls. Die Frames, die Pages, die Austauschnummern, die
Wiederholung nach 50ms, der Timeout nach 1000ms und der Failsafe nach 200ms
Stille sind die oben beschriebenen; nur die Leitung ist eine andere.
`firmware/iomcu/src/iomcu_link.h` enthält die eine Schnittstelle, die beide
Transporte bedienen, und das Board wählt sie beim Bau des Images: CAN auf
den Boards 1 und 2, den UART auf den Boards 3 und 4. `IOMCU_LINK` in CMake (`can` oder
`uart`) übergeht die Wahl des Boards für eine Inbetriebnahme.

| | |
| --- | --- |
| Leitung | UART0, 1.000.000 Baud, 8N1, ohne Flusssteuerung; TX GPIO 0, RX GPIO 1 (Pull-up) |
| Frame | COBS (Consistent Overhead Byte Stuffing) aus dem 29-Bit-Identifier (4 Byte, Little Endian), dem DLC (Data Length Code), 0 bis 8 Datenbytes und einer CRC-16 (Polynom 0x1021, Startwert 0xFFFF), danach 0x00: 9 bis 17 Byte, 90 bis 170us (`shared/link/link_uart.c`) |
| Abbildung | ein UART-Frame trägt einen CAN-Frame, wie `link_can_encode()` ihn baut; `link_can_decode_counted()` liest ihn |
| Empfang | ein DMA-Kanal (Direct Memory Access) kopiert jedes Byte in einen 1-KiB-Ring im SRAM und startet sich alle 268.434.432 Byte selbst neu; er läuft durch ein 42-ms-Flash-Fenster, das der 32-Byte-FIFO (First In, First Out) des UART allein 320us lang hielte (`shared/link/link_uart_dev.c`) |
| Senden | eine Antwort ganz in 512 Byte eingereiht, drei Antworten zu 8 Frames, und zweimal je Durchlauf in den 32-Byte-FIFO geschoben; kein Aufruf wartet auf die Leitung |
| Start | der Decoder des IOmcu beginnt wie nach einem 0x00, und der IOmcu sendet ein 0x00, damit der Decoder des Moduls an einer Frame-Grenze beginnt |

Ein Frame mit falscher CRC, einem DLC über 8, einem COBS-Fehler, einer
Länge, die nicht zum DLC passt, einem Identifier über 29 Bit, mehr als 16
Byte vor seinem 0x00 oder Bytes vor dem ersten 0x00 wird verworfen und in
STATUS Register 8 und 9 gezählt ([Abgelehnte Frames](#abgelehnte-frames)).
Bytes ohne abschließendes 0x00 laufen in den Frame danach, Rauschen ohne
0x00 am Ende kostet also auch diesen Frame; die Wiederholung 50ms später
holt ihn nach.

Ein Leser, der mehr als 960 Byte hinter dem DMA-Kanal liegt, hat Bytes
verloren: er zählt eine Runde, behält die letzten 960 Byte und verwirft sie
bis zum nächsten 0x00. Eine Runde wird wie ein Empfangsüberlauf bei CAN
gezählt, nicht als abgelehnter Frame. Mit einer Anfrage zur Zeit sendet das
Modul in jedem 42-ms-Fenster höchstens 34 Byte, also überrundet nur
Rauschen den Ring.

STATUS Register 6 und 7 tragen die eigenen Zähler des UART, jeweils modulo
65536: Register 6 die wegen ihrer CRC abgelehnten Frames, Register 7 die
Resyncs (Bytes vor dem ersten 0x00, ein Frame über 16 Byte, ein
COBS-Fehler, eine Runde). Bei CAN tragen sie die Empfangs- und
Sendefehlerzähler des Controllers.

`test_link_uart` prüft das Framing. `test_link_uart_loopback` lässt den
Link-Host des Moduls gegen Ring, Warteschlange und Dispatcher des IOmcu
über einen modellierten UART in Schritten von 10us laufen: den Zähler des
DMA-Kanals über sein Nachladen und über 2^32, die Runde bei 960 und 961
Byte, eine Warteschlange, die eine Antwort ganz oder gar nicht nimmt, die
breiteste Antwort von 136 Byte durch den 32-Byte-FIFO, ein gekipptes Byte
in jeder Richtung und eine Boot-Meldung vor der ersten Anfrage.
`test_link_uart_retry` prüft die Wiederholung nach 50ms und den Timeout
nach 1000ms gegen einen Leser, der 42ms steht, zusätzlich 5ms Verzögerung
je Richtung, eine Antwort nach 48ms und nach 50ms, verlorene Antworten,
Rauschen, das den Ring während des Stillstands überrundet, mit und ohne
0x00 am Ende, und den Überlauf der 32-Bit-Millisekunden.

### Der Seitentunnel des Servo Moduls

Das Panel erreicht den IOmcu des Servo Moduls ohne eigene Leitung:
das Modul führt die Link-Frames des Panels auf seinem UART aus und
beantwortet sie über Bluetooth LE ([Der Seitentunnel](Nodes-servo-de.md#der-seitentunnel),
[Der Seitentunnel des Panels](Nodes-servo-de.md#der-seitentunnel-des-panels)).
Die Frames sind die CAN-Frames oben, je 13 Bytes (Identifier 4, DLC 1,
Daten 8), bis zu 18 in einem SRV_TUN-Write.

| | CAN (der lokale IOmcu) | Der Seitentunnel (der IOmcu des Moduls) |
| --- | --- | --- |
| Aufrufer | der Control-Task, alle 5ms | der Task `rio` des Panels; der Control-Task wartet nie auf ihn |
| Port | `exchange`: eine Anfrage, ihre Antwort-Frames, wie sie ankommen | `link_batch_port()`: alle Frames eines Aufrufs in einem Auftrag (`link_batch_exchange()`) |
| Ein Write von 32 Registern | 8 Anfragen zu 4, jede bestätigt vor der nächsten (`link_write_acked()`) | 1 Auftrag zu 8 Frames; das Modul führt sie einzeln aus und hört beim ersten NACK auf |
| Ein Read von 32 Registern | eine Anfrage zu 16 und ein `READ_HELD` zu 16, ein Stand der Seite (`link_read_split()`) | 8 Reads zu 4 in einem Auftrag, im Modul nacheinander: kein einziger Stand der Seite |
| Austauschnummern, Wiederholung nach 50ms | ab 4.37 | die eigenen des Moduls auf seinem UART; die Frames des Panels tragen die Nummer des Hosts zurück und werden vom Panel nie wiederholt |
| Keine Antwort | 1000ms, die Anfrage aufgegeben | 1000ms ab dem bestätigten Write: TIMEOUT |
| Write-Filter | keiner | die Liste des Moduls; ARM, THROTTLE und CLEAR von CONTROL, POWER, SUPPLY, PASS, SERVO, CHANNELS und jede Seite außerhalb der Liste sind REFUSED |

Die Antworten gehen durch `link_host_accept()` wie die Antwort-Frames auf
CAN, also gibt derselbe Link-Code (`bind_link.c`, `kst_link.c` und die
anderen) über beide Transporte dasselbe ACK, DATA oder NACK zurück.
`test_link_port_batch` prüft das für Writes und Reads von 1 bis 32
Registern, ein NACK an einem mittleren Frame, eine Ablehnung an einem
späteren Frame eines Reads und Antworten, die ausgehen.

### Budget

Ein Poll der Bench-Page ist ein Anfrage-Frame und vier Daten-Frames (13
Register). Bei 20Hz sind das 1,55% des Busses. Solange ein Strommonitor
eingeschaltet ist, liest das Panel die Register 12 bis 25 von SENSE (14
Register, ein Anfrage-Frame und vier Daten-Frames) mit 20Hz, etwa 1,6%, mit
freigegebenem Ausgangsencoder die Register 12 bis 31 (20 Register, ein
Anfrage-Frame und fünf Daten-Frames), etwa 1,9%, und solange der INA3221 eingeschaltet ist, die Register 0 bis 13 von SERVO_SENSE
mit 20Hz, jedes 50-ms-Fenster, etwa 1,6%: zusammen etwa 3,2%.

An einem IOmcu mit 4.11 und mit dem INA3221 auf CH1 liest das Panel
außerdem die Register 0 bis 15 von SERVO_WIN mit 20Hz (16 Register, ein
Anfrage-Frame und vier Daten-Frames, 0,78ms Buszeit je Poll, etwa 1,6%),
und das Lesen von SENSE geht für `RESETS` bis Register 31 (ein Daten-Frame
mehr, 0,16ms, etwa 0,3%). Die drei Lesezugriffe sind dann 16 Frames je
Poll, 2,5ms, etwa 5,0% des Busses, gegen 10 Frames und 3,1% ohne den
Ring. Beginnt ein Poll mindestens 100ms nach dem letzten Lesen, das
alle ausstehenden Fenster erfasste, liest stattdessen die ganze Page, 28 Register,
ein Anfrage-Frame und sieben Daten-Frames: 19 Frames, 2,9ms. Ein Lesen der
Register 0 bis 15 mit folgendem Lesen der ganzen Page, nach einem Ring, der
neu begonnen hat, sind 24 Frames, 3,7ms, einmal. Mit dem Lesen von BENCH
und dem von TONE sind die Lesezugriffe eines Polls höchstens 34 Frames,
5,3ms Buszeit im 50-ms-Poll, und SERVO_WIN ist ein Austausch mehr darin.
Der Ring speichert 200ms, die Fenster überstehen also einen Poll, der viermal
so lange dauert wie seine Periode. `test_sense_windows` hält die Zahl der
Frames. Die Dauer eines Austauschs auf dem Prüfstand ist nicht gemessen.

Solange der
Tap freigegeben ist, sind das Lesen der Register 8 bis 23 von TONE (16
Register, ein Anfrage-Frame und vier Daten-Frames wie beim BENCH-Lesen) mit
20Hz etwa 1,7% mehr, unter 2%, für die drei Pages zusammen 4,9%, und das Lesen von
EVT_SEL und der Register 14 bis 21 je neuem Beep ein Schreib-Frame, eine
Anfrage und zwei Daten-Frames. Jedes Lesen ist ein Austausch
mehr im 50-ms-Poll. Die Nutzlast von Classic CAN
bei 1Mbit/s mit 29-Bit-Identifiern und vollem Bit Stuffing liegt im
ungünstigsten Fall bei etwa 52kB/s; der erwartete Verkehr liegt bei 12 bis
30kB/s.

### Tests

Das Identifier-Layout wird Bit für Bit über den gesamten 29-Bit-Raum
geprüft; der Timing-Rechner ist an von Hand nachgerechnete Beispiele
geprüft; `test_link_loopback` lässt den Host-Poller gegen den
Device-Dispatcher laufen, über einen Bus, der Frames verwirft, verzögert und
umsortiert: geteilte Antworten in umgekehrter Reihenfolge, abgewiesene
Schreibzugriffe, verlorene Teilstücke, die eine Anfrage unbeantwortet lassen
statt halb beantwortet, und der Watchdog des Geräts, der auf einem stillen
Bus auslöst. `test_link_retry` lässt die Wiederholung einer verlorenen
Antwort laufen ([Eine verlorene Antwort](#eine-verlorene-antwort)). `test_bind_link` lässt die Schreib- und Lesefolge einer Bindung
gegen die Page-Regeln des IOmcu laufen, über einen Bus mit dem
2-Frame-Puffer des XL2515: siehe [Eine Bindung als
Ganzes](#eine-bindung-als-ganzes).
