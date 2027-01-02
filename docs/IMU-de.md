# Die Bluetooth-IMU

<sub>[English](IMU.md) · **Deutsch**</sub>

Die Bluetooth-IMU (Inertial Measurement Unit, Trägheitsmesseinheit) ist ein
WitMotion-BWT901CL-Winkelsensor auf einem Ruder. Er sendet den Winkel über
Bluetooth LE (Low Energy, BLE) an das Panel. Der ESP32-C6 des Boards
betreibt den BLE-Controller; der ESP32-P4 betreibt den Host, NimBLE, über
die SDIO-Verbindung (Secure Digital Input/Output), die auch das WLAN nutzt.
Der Sensor braucht kein Kabel zum Panel, kein Pairing und keine PIN.

Der Messwert dient der Messung, nicht als Schutzfunktion. Er gilt 300ms
nach dem letzten Winkel-Frame als veraltet. Ein Servolauf toleriert einmal
je 10s eine Lücke von bis zu 300ms, wie beim AS5600
([Servoverfahren](Servo-de.md)). Nach einem Wechsel der WINKELQUELLE erhält
SERVO im nächsten Anzeigebild den Zustand der neuen Quelle: den gültigen
oder ungültigen IMU-Messwert oder zunächst keinen AS5600-Messwert, bis
dieser Sensor wieder einen liefert.

Beendet ein eingehender Winkel-Frame eine Phase mit veraltetem Messwert
noch vor dem nächsten Anzeigebild, erhält SERVO trotzdem zuerst den
veralteten Zustand. Dazu wird vor dem neuen Messwert ein veralteter
Messwert mit einem Zeitstempel 300ms nach dem vorherigen Winkel-Frame
übergeben.

Das Winkelmodul ist die andere Winkelquelle über Bluetooth LE: Mit
WINKELQUELLE NODE laufen seine Frames durch ein eigenes IMU-Modell, mit
demselben Filter, derselben Ruhezeit, Veraltungszeit und Einschwingregel
wie auf dieser Seite, mit den Einstellungen des Moduls (Modul-Achse X oder
Y, Modul-Vorzeichen, Modul-Filter, Modul-Einschwingzeit 0,5s,
Modul-Genauigkeit 0,10°;
[Servoverfahren](Servo-de.md#das-winkelmodul-als-winkelquelle)). Das
Modul sendet kein Gieren, die Ablehnung der Achse Z durch RUDER AUTO
unten hat dort also nichts zu verweigern.

WitMotion, BWT901CL und HC-06 sind Namen von Produkten ihrer Hersteller,
ISSC und Microchip sind Namen ihrer Inhaber, und Bluetooth ist eine Marke
ihres Inhabers. rcbench ist unabhängig: nicht mit ihnen verbunden, nicht
von ihnen unterstützt oder gesponsert. Die Namen sagen, mit welchen Geräten
und welchem Dienst das Panel spricht.
[Rechtliche Hinweise und Haftungsausschluss](../README-de.md#rechtliche-hinweise-und-haftungsausschluss)
enthält den Hinweis des Projekts.

| Teil | Wo |
| --- | --- |
| die BLE-Central: Suchliste, Verbinden, GATT-Erkundung (Generic Attribute Profile), Abonnieren, Schreiben, Wiederholungen; die Verbindung der IMU nutzt ihr ISSC-Profil | `protocols/bleuart`, kein Funkcode |
| der Hub: die BLE-Clients des Panels an einem Host, Events an den jeweiligen Client, ein Scan oder Verbindungsaufbau zur Zeit | `protocols/bleuart/bleuart_hub.c` |
| Frames und Befehle des Sensors | `protocols/witmotion`, kein Pin-Treiber |
| der Messwert: Winkel, der Tiefpass, Nullpunkt, Ruhezeit, Rate, Akku, Alter | `shared/bench/imu.c` |
| die Seite des Sensors: der Messwert, seine Befehle, die Kalibrierung, die Lücken, die Übergabe an SERVO; ohne Funk | `shared/ui/wireless/imu_sensor.c` |
| die BLE-Verbindung: die Central für die IMU, ihre Geräte, Fehler und die Version des C6 in den Typen der Ansicht | `shared/ui/wireless/imu_ble.c` |
| die Steuerung: verbindet die Verbindung mit der Seite des Sensors, der Verbindungszustand, die Ansicht | `shared/ui/wireless/imu_ctl.c` |
| die Sicht und die Befehle, die die Bildschirme teilen | `shared/ui/wireless/imu_view.c` |
| SETUP > WIRELESS > IMU: Suche, Bindung, aktuelle Zeilen, NULLPUNKT, NULLPUNKT LÖSCHEN, KALIBRIEREN und die Einstellungen | `shared/ui/wireless/wireless_imu.c`, `shared/ui/wireless/wireless_pane.c` |
| der Task `blec`: Events hinein und Aktionen hinaus für jeden Client über den Hub, alle 5ms | `firmware/panel/main/panel_blec.c` |
| die Seite der IMU in diesem Task und die Anbindung an den Frame-Task | `firmware/panel/main/panel_imu.c` |
| der Start von NimBLE, seine Aufrufe und seine Callbacks | `firmware/panel/main/panel_ble.c` |

## Start

Das erste IMU EIN (SETUP > WIRELESS > IMU oder IMU SUCHEN in der Liste
WINKELQUELLE von SERVO bei ausgeschalteter IMU, und beim Einschalten mit gespeichertem IMU EIN)
startet Bluetooth LE: die Verbindung zum C6, den
Host-Task `nimble_host` und das Warten von 3.000ms auf seinen Sync
([Der Funk über den ESP32-C6, Bluetooth LE über den
ESP32-C6](C6-de.md#bluetooth-le-über-den-esp32-c6)). Bluetooth LE
bleibt bis zum Neustart des Panels; IMU AUS beendet nur die Suche und die
Verbindung. Die Verbindung zum C6 dauert bei einem C6, der nicht antwortet,
bis zu etwa 25s. Eine gescheiterte Verbindung hält den C6 bis zum Neustart
des Panels im Reset: WLAN und Bluetooth sind aus.

| Zustand | Bedeutung |
| --- | --- |
| BLUETOOTH STARTET | der Start läuft |
| KEIN BLUETOOTH AM C6 | der Host hat keinen Sync mit dem C6; er versucht es weiter, ein später Sync hebt den Zustand auf |
| C6 AUSGEFALLEN: NEUSTART | die Verbindung zum C6 schlug fehl |
| KEIN SENSOR GEBUNDEN | Bluetooth läuft, kein Sensor ist gebunden |
| SUCHE LÄUFT | eine Suche läuft |
| WIRD VERBUNDEN | ein Verbindungsaufbau oder seine GATT-Schritte laufen, auch nach einem Abbruch |
| GEBUNDEN | abonniert und noch kein Winkel-Frame; oder das gebundene Gerät ist kein WitMotion-Sensor |
| VERBUNDEN 50Hz | Winkel-Frames binnen 300ms, mit der gezeigten Rate |
| KEINE FRAMES | abonniert, die Frames blieben aus |

## Suchen und binden

Sensor suchen (SETUP > WIRELESS > IMU) öffnet SEARCH und startet eine
aktive Suche von 10.000ms mit dem
Duplikatfilter des Controllers. Ein Gerät wird gelistet, wenn seine
Advertising-Daten die 16-Bit-UUID 0x18F0 oder die 128-Bit-UUID des
ISSC-Transparent-UART-Dienstes enthalten; jedes andere Gerät wird als
ausgeblendet gezählt. 0x18F0 ist keine Vergabe der Bluetooth SIG, deshalb
prüft das Verbinden den Dienst. Die Liste fasst 8 Geräte, das stärkste
zuerst: Name, Adresse und RSSI (Received Signal Strength Indication), zum
Beispiel `HC-06  -50dBm`, die Adresse unter dem Namen des gebundenen auf
der Karte von SEARCH. SEARCH zählt die Geräte, die es hörte und nicht
listete, `4 ANDERE GERÄTE AUSGEBLENDET`. Das Funkmodul des Sensors meldet
den Namen `HC-06`.

Sensor suchen steht, solange die IMU an ist. Startet Bluetooth LE noch,
zeigt sein Wert `BLUETOOTH STARTET`, und die Suche geht hinaus, sobald
Bluetooth LE läuft. Ohne Sync mit dem C6 (`KEIN BLUETOOTH AM C6`) und bei
ausgefallenem C6 zeigt das Band `KEINE SENSORSUCHE, BLUETOOTH NICHT BEREIT: WARTE ODER STARTE DAS PANEL NEU`, und keine Suche startet. IMU SUCHEN auf SERVO schaltet in
SETUP IMU EIN (gespeichert), wenn sie aus ist, und wartet ebenso. Eine
Suche, die auf Bluetooth LE wartet, endet ohne Scan, wenn der Start in
`KEIN BLUETOOTH AM C6` endet und wenn SERVO oder MOTOR eingeschaltet wird.

Solange SERVO oder MOTOR EIN ist, starten Sensor suchen, AKTUALISIEREN von
SEARCH und IMU SUCHEN auf SERVO keinen Scan, und das Band zeigt `KEINE
IMU-SUCHE BEI SERVO/MOTOR EIN: SCHALTE ERST AUS`. Dasselbe gilt, solange ein
Einschalten wartet: Vom Ende des Haltens, bis der IOmcu zum ersten Mal EIN
meldet, öffnet SEARCH, kein Scan läuft, und das Band zeigt denselben Text. Ein Scan, der beim Einschalten
läuft, wird beendet; die Liste behält, was er bis dahin gehört hat. Die
Scans des Dial und der Module folgen derselben Regel
([Dial](Dial-de.md)).

Ein Tippen auf eine Zeile von SEARCH öffnet seine Bindungsfrage, und
BINDEN bindet diesen Sensor sofort; BINDEN bindet nichts, während die
Kalibrierung läuft oder Bluetooth LE startet, `JETZT KEINE BINDUNG, KALIBRIERUNG LÄUFT ODER BLUETOOTH STARTET: WARTE`. SETUP behält seine
Adresse mit dem Adresstyp, `00:0C:BF:08:19:29 P` (öffentlich) oder `... R`
(zufällig), als `imu_ble` und seinen Namen als `imu_name`, 23 Zeichen, und
fordert das Speichern an. Gespeichert wird in nvs im nächsten Frame mit
SERVO und MOTOR AUS und ohne Versorgung an oder im Anlauf. IMU AUS behält die Bindung;
bei IMU EIN nach einem Neustart verbindet sich das Panel ohne Suche mit
ihr. Eine neue Bindung ersetzt sie, und `2s HALTEN: BINDUNG LÖSEN` auf
SEARCH leert `imu_ble` und `imu_name` und fordert Speichern an, was die
Verbindung beendet. Eine HC-05-Bindung wird nicht
übernommen; einmal suchen und binden. Den Schlüssel `imu_addr` des HC-05
löscht der erste Start aus nvs.
Ein neu gebundener Sensor ersetzt den vorigen.
Eine Suche bei verbundenem Sensor behält die Verbindung; eine Suche während
eines laufenden Verbindungsaufbaus bricht diesen ab, und die Versuche gehen
nach der Suche weiter. Ein verbundener Sensor sendet keine Advertisements,
also listet keine Suche den gebundenen, solange er verbunden ist (GEBUNDEN,
VERBUNDEN oder KEINE FRAMES). Eine Suche ohne Fund zeigt dann `KEIN ANDERER SENSOR: SCHALTE DEN ANDEREN EIN` in der Zeile Letzter Fehler des IMU-Eintrags und `KEINE ANDERE IMU
GEFUNDEN` in der Liste WINKELQUELLE von SERVO, die Zeile des gebundenen
Sensors darüber.

Die Liste WINKELQUELLE von SERVO, von den Zeilen WINKEL auf RUDER und RUDER
AUTO, listet dieselben Sensoren und bindet auf dieselbe Weise: eine Wahl
bindet den Sensor, schaltet IMU EIN und setzt WINKELQUELLE auf IMU. Ihr
IMU SUCHEN schaltet IMU EIN, falls aus, und startet die Suche, sobald
Bluetooth LE läuft ([Servoverfahren, Winkelquelle](Servo-de.md#winkelquelle)).

## Die Verbindung

| Schritt | Zeitgrenze | Scheitert als |
| --- | ---: | --- |
| Verbinden mit der gebundenen Adresse, Intervall 30 bis 50ms, Latenz 0, Supervision Timeout 4.000ms, Connect-Scan 30ms je 60ms | 5.000ms | KEINE VERBINDUNG, erneut nach 7.000ms bei einem Fehler, den der Host meldet (darunter HCI 0x3E), nach 1.000ms bei der Zeitgrenze; jeder weitere Connect ohne Antwort wartet doppelt so lange wie der vorige, bis 30.000ms, bis ein Scan, ein Binden oder eine Verbindung neu beginnen lässt |
| den ISSC-Dienst 49535343-FE7D-4AE5-8FA9-9FAFD205E455 finden | 5.000ms | KEIN WITMOTION-SENSOR, kein neuer Versuch bis zum nächsten Binden oder IMU AUS und EIN |
| seine Characteristics: 1E4D mit NOTIFY, 8841 mit WRITE oder WRITE NO RESPONSE | 5.000ms | KEIN WITMOTION-SENSOR |
| der CCCD von 1E4D (Client Characteristic Configuration Descriptor) | 5.000ms | KEIN WITMOTION-SENSOR |
| MTU-Austausch (Maximum Transmission Unit), 247 erfragt | 5.000ms | nur protokolliert |
| Abonnieren: 0x0001 in den CCCD | 5.000ms | KEINE VERBINDUNG, erneut nach 1.000ms |
| 6DAA einmal lesen, protokolliert | 5.000ms | nur protokolliert |

Jede Notification auf 1E4D trägt den UART-Strom des Sensors in Stücken von
bis zu 20 Bytes, nicht an Frame-Grenzen geschnitten. Der WitMotion-Parser
nimmt jede Stückgröße; eine verlorene Notification zerstört einen Frame,
den er als fehlerhaft zählt und neu synchronisiert. Nach einem Abbruch der
Verbindung (Grund in der Konsolenzeile) verbindet sich das Panel nach
1.000ms neu. Eine Änderung der Verbindungsparameter, die der Sensor
verlangt, wird angenommen und protokolliert. Die Characteristics ACA3 und
6DAA werden nie beschrieben.

Die Verbindung der IMU ist eine von bis zu 8 am BLE-Host des Panels: Host
und C6-Image halten je 8 Verbindungen (`CONFIG_BT_NIMBLE_MAX_CONNECTIONS`,
`CONFIG_BT_LE_MAX_CONNECTIONS`), für die IMU, den Dial, 4 Sensormodule,
den Etikettendrucker und ein Geräte-Update. Das sind die 8 Clients des Hubs, aufgezählt in
`PANEL_BLEC_CLIENTS` (`firmware/panel/main/panel_blec.h`). Die Tokens der IMU
tragen Owner 0. Der Hub lässt über alle Clients einen Scan oder einen
Verbindungsaufbau zur Zeit laufen:

| Die IMU will | während ein anderer Client | Der Hub |
| --- | --- | --- |
| einen Scan | sich verbindet | bricht dessen Verbindungsaufbau ab und startet den Scan, sobald dessen Event kam, spätestens nach 2.000ms |
| einen Scan | sucht | beendet den Scan der IMU sofort mit Status 0xFFFD (belegt): `DIE SUCHE STARTETE NICHT: NOCH EINMAL (CODE 65533)` |
| eine Verbindung | sucht oder sich verbindet | reiht die IMU in die Warteschlange des Hubs ein, wer zuerst kommt, zuerst, und antwortet belegt, oder mit ihrem Zug (0xFFFC), sobald der nächste Zug der IMU gehört; die IMU versucht es nach 1.000ms erneut, mit ihrem Zug nach 20ms, ihr Fehler bleibt, und verbindet sich nach höchstens einem Versuch jedes anderen Clients |

Ist kein anderer Client aktiv, läuft jede Aktion und jedes Event der IMU
sofort durch. Ein C6-Image mit 3 Verbindungen lehnt eine vierte ab; die
Konsolenzeile nennt das (unten). Ein solches Image meldet esp_hosted 2.13.0
wie das Image des Release mit 5 Verbindungen, deshalb bietet die Zeile C6
RADIO auf SETUP > UPDATES > EINZELNE UPDATES dafür
`2s HALTEN: C6-FUNK NEU INSTALLIEREN` an.

Die Verbindungswerte sind so gewählt, wie eine Handy-Central sie
erfragt, nicht gegen andere gemessen; sie stehen zusammen in
`protocols/bleuart/include/bleuart.h` (`BLEU_ITVL_*`, `BLEU_LATENCY`,
`BLEU_SUPERVISION`, `BLEU_CONN_SCAN_*`). Das Verbinden nimmt den eigenen
Adresstyp, den der Sync ermittelt hat (`ble_hs_id_infer_auto()`). An einem
Panel (Station, 2026-11-05) verband der erste Versuch 1,09s nach dem
Tippen, und die ersten Frames kamen 1,88s danach. Der Controller stellte
die Verbindung danach auf Intervall 20ms und Supervision Timeout 5.120ms.
Die MTU ergab 64.

KEINE VERBINDUNG lautet `NICHT VERBUNDEN: SENSOR AN? SCHLIESSE DIE HANDY-APP`: Ein mit dem Sensor verbundenes Handy sperrt das Panel aus, weil ein
verbundenes Peripheriegerät das Werben einstellt. Jede Central in Reichweite
kann sich mit dem Sensor verbinden; er hat kein Pairing.

Die Verbindung ist nicht authentifiziert: Der ISSC-Dienst des Sensors
bietet weder Pairing noch Bonding. Ein BLE-Gerät in Reichweite, das die
Verbindung zur gespeicherten Adresse bekommt und den ISSC-Dienst anbietet,
kann Winkel-Frames senden, die das Panel als die des Sensors nimmt. Der
Lauf von RUDER AUTO mit WINKELQUELLE IMU programmiert daraus Endpoints.
[Signaturen der Releases](ReleaseSignatures-de.md) führt das als aktuelle Einschränkung. Der Nullpunkt von
RUDER an der IMU gilt deshalb bis zum Neustart und wird nie gespeichert;
ein Nullpunkt am AS5600 schon.

RUDER AUTO verweigert die IMU-Achse Z, Gieren, in 6-AXIS und in 9-AXIS.
An einer BWT901CL am Prüfstand, gegen 0,5° Toleranz von RUDER AUTO:

| IMU-Algorithmus | Gieren an einem Ruder |
| --- | --- |
| 6-AXIS | driftet 2,4° in 100s: kein Magnetometer hält es |
| 9-AXIS | stieg um 24°, während sich das Ruder bewegte, fiel zurück und blieb bei stromlosem Servo 38° daneben stehen; vermutet wird das Magnetfeld des Servos nahe am Sensor, nicht gemessen |

Achse X (Rollen) und Y (Nicken) halten sich an der Schwerkraft und
bleiben in beiden Modi erlaubt. Montiere den Sensor so, dass das
Scharnier seine Achse X oder Y ist: um 90° gedreht gegenüber einer
Montage auf Gieren. Mit gespeicherter Achse Z zeigt die Zeile WINKEL der
BEREIT-Karte `IMU-GIEREN DRIFTET: DREHE SIE, ACHSE X ODER Y` in Rot, und
SERVO EIN + START wird verweigert. Ein Tippen auf die Zeile öffnet die Liste
IMU-GIEREN mit dem Titel `DREHE DIE IMU UM 90°, SCHARNIER AUF X ODER Y`
und den zwei Achsen, die funktionieren, und keiner anderen: `IMU-ACHSE X
NEHMEN (ROLLEN)`, `IMU-ACHSE Y NEHMEN (NICKEN)`. Eine Wahl schreibt
IMU-Achse und speichert sie wie SETUP > WIRELESS. SETUP > WIRELESS bietet
Achse Z weiter an; TEST und LIMIT RUN lesen sie für ihre Winkelspalten.
Ein anderer IMU-Algorithmus verwirft Nullpunkt und MAX von RUDER, wie
eine andere Achse oder ein anderes Vorzeichen.

## Der Sensor

Frames: 0x55, der Typ, vier int16-Wörter Little-Endian, das untere Byte der
Summe. Das Panel nutzt 0x53 (die Winkel, 180° bei 32768, und die
Firmware-Version) und 0x52 (den Akku, das vierte Wort ohne Vorzeichen,
V x 100). Es erfragt beim Sensor nur diese beiden (RSW, unten). Ein
0x51-Frame von einem Sensor mit anderem RSW füllt die Temperatur des
Messwerts (°C x 100), die kein Bildschirm und keine Konsolenzeile zeigt;
0x54 bleibt ungenutzt. Nur ein Winkel-Frame macht den Messwert gültig.

| Befehl | Bytes | Gesendet |
| --- | --- | --- |
| Entsperren | `FF AA 69 88 B5` | vor jedem anderen Befehl; auf der älteren Firmware harmlos (an diesem Sensor nicht gemessen) |
| RSW, SAVE | `FF AA 02 0C 00`, `FF AA 00 00 00` | einmal je Verbindung, wenn deren erste 8 gültige Frames andere Typen als 0x52 und 0x53 zeigen |
| CALSW 1, 3s, CALSW 0, SAVE | `FF AA 01 01 00`, `FF AA 01 00 00`, `FF AA 00 00 00` | `2s HALTEN: KALIBRIEREN` in SETUP > WIRELESS > IMU, verbunden |
| RATE, SAVE | `FF AA 03 <code> 00`, `FF AA 00 00 00` | eine Änderung von IMU-Rate: 0x06 10Hz, 0x07 20Hz, 0x08 50Hz, 0x09 100Hz, 0x0B 200Hz |
| AXIS6, SAVE | `FF AA 24 01 00` (6-AXIS) oder `FF AA 24 00 00` (9-AXIS), `FF AA 00 00 00` | eine Änderung von IMU-Algorithmus |

Die Befehle gehen auf 8841, im Abstand von 50ms, einer zur Zeit, jeder
binnen 1.000ms beantwortet. Hat 8841 WRITE, schreibt das Panel mit
Antwort; hat es nur WRITE NO RESPONSE, ohne. Ein abgelehntes oder
unbeantwortetes Schreiben verwirft den Rest seiner Gruppe und zeigt `DER SENSOR NAHM DEN BEFEHL NICHT AN: TIPPE NEU`. Wofür die Gruppe war, steht
bei der nächsten Verbindung wieder an: der Ausstieg aus einer
Kalibrierung (Unlock, CALSW 0, SAVE), ein RSW, eine RATE oder ein
ALGORITHMUS, mit den dann aktuellen Werten aus SETUP. IMU AUS lässt ein laufendes
Schreiben genauso scheitern; eine durch IMU AUS beendete Kalibrierung
sendet CALSW 0 und SAVE also, sobald der Sensor wieder verbunden ist. Eine
Gruppe geht auf einer Verbindung ganz oder gar nicht: Eine Verbindung, die
zwischen zwei Befehlen einer Gruppe endet, in einer Lücke von 50ms,
verwirft den Rest, und die ganze Gruppe steht ab ihrem Unlock bei der
nächsten Verbindung wieder an. Eine Verbindung, die zwischen Unlock und
CALSW 1 am Start einer Kalibrierung endet, lässt die Kalibrierung
scheitern.

Eine Kalibrierung ist fertig, sobald ihr SAVE geschrieben ist: mit Antwort hat
der Sensor ihn beantwortet, ohne hat der C6 ihn gesendet. Nach den 3s bleibt
ihre Zeile bis dahin gesperrt. Endet die Verbindung vorher, scheitert ein
Schreiben oder geht IMU auf AUS, meldet das Band `KALIBRIERUNG NICHT IM SENSOR
GESPEICHERT: KALIBRIERE ERNEUT`. Der Ausstieg bei der nächsten Verbindung
beendet den Kalibriermodus des Sensors und speichert, was der Sensor dann hat;
er kann sich inzwischen bewegt haben, kalibriere deshalb erneut. Ein
abgelehntes Unlock oder CALSW 1 am Start der Kalibrierung lässt sie sofort
scheitern, und ihr Ausstieg geht wie nach jedem Ende. Eine Änderung von RATE oder
ALGORITHMUS bei nicht verbundenem Sensor wartet, bis dessen Frames
eintreffen. Eine Änderung während der Kalibrierung wartet bis nach CALSW 0
und SAVE. Unlock, die Schreibbefehle und SAVE werden erst gemeinsam
eingereiht, wenn alle in die 8 Befehlsplätze passen. Bis dahin wartet die
Änderung; gesendet wird der dann aktuelle Wert aus SETUP. Eine neue RATE
gilt erst, nachdem der Sensor aus- und wieder eingeschaltet wurde.

RATE geht nur bei einer Änderung zum Sensor, nicht bei jedem Verbinden:
jede RATE kommt mit einem SAVE in den Flash des Sensors, und die Rate gilt
erst nach dem Aus- und Einschalten. RATE in SETUP ist das, was das Panel
erfragt, Vorgabe 50Hz. Der Sensor läuft mit der zuletzt gespeicherten
Rate, ab Werk 10Hz. Die Zeile Frames und der Zustand des IMU-Eintrags, SETUP > WIRELESS > IMU, zeigen
die Rate, mit der die Winkel-Frames ankommen, gemessen am Panel. Welche
RATE-Werte über die BLE-Verbindung passen, hängt von den Frames je
Messung ab (RSW, unten).

RSW (Register 0x02) legt fest, welche Frames der Sensor sendet. Ab Werk ist
es 0x1E: 0x51, 0x52, 0x53 und 0x54, 4 Frames zu 11 Bytes je Messung. Das
Panel schreibt 0x0C: 0x52 und 0x53, 2 Frames je Messung. Der Datenstrom
dient als Rücklesen. Das Panel prüft die ersten 8 gültigen Frames jeder
Verbindung, 2 Messungen bei 0x1E und 4 bei 0x0C. Andere Typen, oder kein
0x52 darunter, machen RSW fällig: Unlock, RSW 0x0C, SAVE, einmal auf
dieser Verbindung, in einer Gruppe mit einer gleichzeitig fälligen
Änderung von RATE oder ALGORITHMUS. Ein Sensor, der nur 0x52 und 0x53
sendet, bekommt kein Schreiben, sein Flash also kein SAVE dafür. Ein
abgelehntes RSW-Schreiben steht bei der nächsten Verbindung wieder an, wie
eine RATE. Der Sensor speichert RSW mit dem SAVE, es bleibt also über das
Aus- und Einschalten des Sensors erhalten. Ob ein neues RSW sofort gilt
oder erst nach dem Aus- und Einschalten, ist nicht gemessen; bis es gilt,
schreibt jede Verbindung es erneut.

Die Kapazität der Verbindung, gemessen an einem Panel (Station,
2026-11-06): der Sensor lag still in höchstens 1m Abstand, der C6 lief mit
esp_hosted 2.13.0, MTU 64, Verbindungsintervall 16 x 1,25ms (20ms).

| Rate, RSW | Zeit | Frames | Fehlerbytes |
| --- | --- | --- | --- |
| etwa 144Hz, 0x1E | 50s | 28.467: 569 Frames/s, etwa 6,3kB/s | 23.955 |
| 10Hz, 0x1E | 36min | 71.912 | 8 |

Fehlerbytes sind falsche Summen plus Resync-Bytes (`bad` in der
Konsolenzeile). Die Verbindung trägt etwa 570 Frames/s. Bei 4 Frames je
Messung läuft sie oberhalb von etwa 140Hz über. Bei 2 Frames je Messung
reicht sie für etwa 285Hz, 200Hz passen also; 200Hz bei RSW 0x0C sind
noch nicht gemessen.

Derzeitige Einschränkung: der Sensor behält RSW 0x0C in seinem Flash. Ein
anderes Gerät, das den Sensor danach liest, eine App auf dem Telefon oder
ein Flugcontroller, bekommt nur noch 0x52- und 0x53-Frames, keine
Beschleunigung (0x51) und kein Magnetfeld (0x54). Die App des Sensors
stellt RSW zurück.

IMU AUS
während einer Kalibrierung beendet sie mit FAILED; ihr CALSW 0 und SAVE
gehen beim nächsten Verbinden.

NULLPUNKT übernimmt die aktuellen Winkel auf dem Panel als Nullpunkt. Dabei
wird nichts an den Sensor gesendet. Der Nullpunkt geht beim Neustart
verloren. Die Zeile NULLPUNKT auf SERVO LIVE fordert bei WINKELQUELLE IMU
denselben NULLPUNKT an.

## Der Filter

IMU-Filter (SETUP > WIRELESS > IMU, Schlüssel `imu_filter`) ist ein
Tiefpass auf dem Winkel, auf dem Panel. Er läuft einmal je Winkel-Frame und
Achse:

```text
deg += (new - deg) / k        k = IMU-Filter, 1 bis 50, Vorgabe 1
```

| Wert | Wirkung |
| --- | --- |
| 1 | keine Filterung: der Winkel jedes Frames, wie er kam |
| k | jeder Frame bewegt den Winkel um 1/k des Rests; 63% eines Sprungs erreicht er nach etwa k Frames |
| 0 oder über 50, gespeichert | gilt als 1 oder 50 |

Die Zeitkonstante beträgt etwa k Frames. Sie hängt also von der Rate ab,
mit der der Sensor läuft: seiner gespeicherten Rate, nicht der RATE in
SETUP (siehe oben). Bei 10Hz braucht IMU-Filter 10 etwa 1s bis 63% eines
Sprungs, bei 50Hz etwa 0,2s.

- Jeder Messwert nutzt den gefilterten Winkel: die Winkelzeilen des IMU-Eintrags,
  NULLPUNKT, RUDER, AUTO, der Servotest und der LIMIT RUN.
- Der erste Winkel-Frame nach einem Verbinden, einem Neuverbinden, einem
  Binden, IMU EIN oder einem veralteten Messwert setzt den Filter: der
  Winkel beginnt beim Wert dieses Frames, nicht bei 0.
- Die Differenz wird zuerst auf -180 bis 180° gefaltet. Ein Übergang von
  179,9° auf -179,9° bewegt den Winkel 0,2° auf dem kurzen Weg, nicht über
  0. Das gilt für jede Achse.

Die Ruhezeit ist die des Sensors und gilt je Achse: der Winkel einer Achse
innerhalb von 0,5° (`IMU_STILL_DEG`) um den ersten Frame der Strecke
dieser Achse. RUDER AUTO, der Servotest und LIMIT RUN lesen die
Ruhezeit der Einstellung IMU-Achse, deren Winkel sie nehmen. Die beiden
anderen Achsen dürfen sich bewegen: ein Pitch, der mit 1°/s wandert, hält
die Ruhezeit eines ruhigen Yaw nicht auf 0. Solange der gefilterte Winkel
einer Achse dem des Sensors um mehr als 0,05° (`IMU_SETTLE_DEG`)
nachläuft, zeigt die Ruhezeit dieser Achse 0. Das Panel bestimmt diesen
Rest je Achse aus dem Abstand beim ersten Frame der Strecke, je Frame mit
(1 - 1/k) verkleinert. Ist er 0,05° oder weniger, zählt die Ruhezeit ab
dem Stillstand des Sensors. Auch danach zeigt sie auf jedem Frame 0,
solange der gefilterte Winkel mehr als 0,05° vom Frame entfernt liegt; ein
Wandern innerhalb der 0,5° hält sie also auf 0, bis der Filter nachgezogen
hat. AUTO auf RUDER wartet auf 500ms Ruhezeit und nimmt damit einen
eingeschwungenen Winkel, höchstens 0,05° vom Sensorwert entfernt. AUTO
wartet nach dem letzten Puls der Rampe einer Fahrt
([Servo](Servo-de.md#die-rampe-der-fahrten-eines-laufs)) bis zu 3.000ms plus das längste Einschwingen des
Filters (`imu_filter_settle_ms()`): die Frames, die ein Abstand von 180°
bis auf 0,05° braucht, zum 1,5-Fachen der gemessenen Frame-Periode,
höchstens 300ms je Frame. Das sind 0ms bei IMU-Filter 1, 11.700ms bei
IMU-Filter 10 mit 10Hz und 60.900ms bei IMU-Filter 50 mit 10Hz. An der
IMU enthält die Wartezeit zusätzlich 10.000ms für das Kriechen des
Sensors und die IMU-Einschwingzeit (unten). Der Bericht nennt die
Wartezeit: `spätestens 27700ms nach der Bewegung` bei IMU-Filter 10 mit
10Hz und der vorgegebenen Einschwingzeit.

## Die Einschwingregel

Die Ruhezeit allein hält einen Sensor nicht, der nach einem Schritt
kriecht. Die BWT901CL im 6-AXIS bewegt sich nach einem Servoschritt noch
5s bis 8s auf ihren Endwert zu, der Restfehler x0,55 je Sekunde (eine
Zeitkonstante von etwa 1,7s; Prüfstand 2026-11-17, IMU-Filter 1, 100Hz,
5,00V und 6,00V). Über 500ms bleibt dieses Kriechen innerhalb 0,5°, die
Ruhezeit ist also 0,6s bis 2,3s nach dem Ankommen der Fläche erfüllt,
0,8° bis 0,9° von dem Wert, auf dem der Messwert zur Ruhe kommt
(RUDDR044). Ihr Ausläufer ist noch langsamer: unter einem Fenster von
2,0s innerhalb 0,20° lagen Messungen 4,1s bis 6,2s nach dem Ankommen der
Fläche 0,14° bis 0,26° von dem Wert, der 10s später stand, der Messwert
mit 0,07°/s bis 0,1°/s in Bewegung (Prüfstand 2026-11-18), eine zweite
Komponente mit einer Zeitkonstante von etwa 3,5s.

RUDER AUTO an der IMU wartet deshalb zusätzlich, bis der Winkel über die
letzte IMU-Einschwingzeit innerhalb der IMU-Genauigkeit geblieben ist
(`shared/servo/servo_settle.c`). Die Messwerte seit dem Befehl liegen in
100ms-Fächern mit ihrem kleinsten und größten Winkel; der Winkel zählt,
sobald die Fächer, die vom neuesten Messwert die IMU-Einschwingzeit
zurückreichen, höchstens die IMU-Genauigkeit überspannen.

| Einstellung | Schlüssel | Bereich | Schritt | Vorgabe |
| --- | --- | --- | --- | --- |
| IMU-Einschwingzeit | `imu_settle_s` | 0,5 bis 10,0s | 0,5s | 3,0s |
| IMU-Genauigkeit | `imu_prec` | 0,05 bis 1,00° | 0,05° | 0,10° |

Ein Messwert, der sich seinem Endwert als e x exp(-t / tau) nähert,
bewegt sich über ein Fenster W um e x (exp(W / tau) - 1). Ein Fenster W
innerhalb P lässt höchstens P / (exp(W / tau) - 1) übrig: 0,03° mit den
Vorgaben bei tau 1,7s, 0,08° bei tau 3,5s. Beide Einstellungen gelten ab
dem Start des Laufs. Der Servotest und LIMIT RUN nutzen sie nicht:
der Servotest misst die Zeit einer Bewegung mit der Ruhezeit und
entscheidet nichts über den Winkel, und LIMIT RUN berichtet den
Winkel an der weitesten freien Stellung ohne Ruheprüfung. Was die Regel
für einen Lauf bedeutet, steht unter
[Servo: AUTO-Endpoints](Servo-de.md#auto-endpoints).

Derzeitige Einschränkung: bei IMU-Filter über 1 zählt eine Bewegung des
Servotests als verspätet, wenn der gefilterte Winkel bis zum nächsten
Befehl nicht eingeschwungen ist. Eine rechtzeitig eingeschwungene Bewegung
wird bis zum Stillstand des Sensors gemessen.

Das Modell in `shared/bench/imu.c` nimmt auch die Winkel eines anderen
Sensors: `imu_feed_angles(m, roll, pitch, yaw, now_ms)`, ein Aufruf je
Frame, in Grad und in ms der 32-Bit-Uhr. Diese Winkel durchlaufen
denselben Filter, dieselbe Ruhezeit, Rate und Veraltung wie ein
Winkel-Frame des WitMotion; dieselben Winkel zu denselben Zeiten ergeben
auf beiden Wegen denselben Messwert (`test_imu_angles`). Die Winkel
behalten ihre Float-Auflösung, nicht die Stufe des WitMotion von
180° / 32768 (0,0055°). Ein Winkel unter -180° oder ab 180° wird zuerst
auf -180 bis 180° gefaltet. Ein Frame mit einem nicht endlichen Winkel
wird ganz verworfen; der Messwert veraltet 300ms nach dem letzten
endlichen Frame. Ein so übergebener Frame zählt in der Rate und lässt
Frame-Zahl, Version, Akku und Temperatur unverändert. Das Panel
gibt Roll und Pitch des Winkelmoduls so weiter
(`shared/ui/wireless/ang_node.c`); die Frames des BWT901CL gehen durch `imu_feed()`.

## Konsolenzeilen

Die Zeilen tragen die Tags `imu` und `ble`:

```text
I (…) imu: IMU ON: starting Bluetooth LE
I (…) ble: synced in <n>ms, own address type <t>
I (…) ble: scan for 10000ms
I (…) ble: connect to 00:0C:BF:08:19:29 type 0 for 5000ms
I (…) ble: connect: own address type 0, interval 24-40 x 1.25ms, latency 0, timeout 400 x 10ms, scan 96/48 x 0.625ms
I (…) ble: connect: last report <r>dBm, <a>ms ago
I (…) ble: connect: status 0x0, handle <h>, token <k>
I (…) ble: connect: record: handle <h>, peer 00:0C:BF:08:19:29 type 0 (over the air type 0), own type 0, role 0, interval <i> x 1.25ms, latency 0, timeout <s> x 10ms, clock accuracy <c>
I (…) ble: MTU exchange: status 0, MTU <m>
I (…) ble: 6DAA: 8 bytes 00 0C 00 0C 00 00 00 02
I (…) imu: link <a> -> <b>, error <e> code 0x<c>
I (…) imu: <n> frames in 1000ms, rate <r>Hz, roll <x> pitch <y> yaw <z> deg, bad <k>, battery <v>V, <d> events dropped
I (…) imu: command FF AA 69 88 B5
I (…) ble: disconnect: reason 0x<r>, handle <h>, token <k>
I (…) ble: disconnect: record: handle <h>, peer …
I (…) ble: connect: failed to be established, reason 0x<r>
W (…) ble: connect refused by the C6 radio, HCI 0x<c>: it holds no further link; a C6 image with 3 links takes no fourth: install the release's C6 image with the C6 RADIO hold in SETUP > UPDATES
```

Die letzte Zeile kommt bei HCI 0x09 (Connection Limit Exceeded) und 0x07
(Memory Capacity Exceeded). Welchen der beiden der Controller des C6
liefert, ist nicht gemessen. Grund 0x23E ist HCI 0x3E, Verbindung nicht aufgebaut, wie NimBLE ihn
meldet (0x200 + HCI-Code). `ble controller` im Konsolen-Build schickt die
Controller-Init- und Enable-Anfragen des C6 erneut
([BenchConsole-de.md](BenchConsole-de.md)).

`<n> frames` zählt Frames aller Typen; die Rate zählt Winkel-Frames.

## Grenzen

| Punkt | Wert |
| --- | --- |
| Akku | 250mAh, 4h je Ladung (Datenblatt) |
| Ausgaberate | 0,2 bis 200Hz, ab Werk 10Hz; das Panel bietet 10 bis 200Hz, Vorgabe 50Hz |
| BLE-Durchsatz | etwa 570 Frames/s, etwa 6,3kB/s, an einem Panel (Station, 2026-11-06, MTU 64, Intervall 20ms); 4 Frames je Messung laufen oberhalb von etwa 140Hz über, 2 Frames je Messung (RSW 0x0C) reichen für etwa 285Hz; 200Hz bei RSW 0x0C sind nicht gemessen |
| Verbinden | an einem Panel (Station, 2026-11-05) verbanden diese Werte beim ersten Versuch; mit Intervall 15ms, Supervision Timeout 1.000ms und einem Connect-Scan 10ms/10ms endeten 35 Versuche bei -59dBm mit HCI 0x3E |
| Genauigkeit X, Y | 0,05° (Datenblatt), 0,2° (Webseite des Herstellers) |
| Genauigkeit Z | 1° nach der Kalibrierung des Magnetometers, die der Servomotor stört; die Drift von Z ohne diese Kalibrierung ist nicht angegeben |
| der Winkel eines Laufs | der automatische Test urteilt in AS5600-Zählerständen: 360 / 4096 = 0,088° je Zähler; RUDER, AUTO, der LIMIT RUN und GEMESSEN nehmen die Grad, wie sie kommen, angezeigt auf 0,01° |
| ein Verbindungsabbruch | ob das Funkmodul des Sensors Bytes, die es nicht senden kann, puffert oder verwirft, ist nicht bekannt; das Panel verbindet sich bei IMU EIN nach 1.000ms neu |
| WLAN neben BLE | der C6 teilt seinen Funk zeitlich; die Wirkung auf beide ist nicht gemessen |
| Verbindungen am Host | 8 (IMU, Dial, 4 Sensormodule, Etikettendrucker, Geräte-Update); ein C6-Image, gebaut vor `CONFIG_BT_LE_MAX_CONNECTIONS=8`, hält 6, eines vor `=6` hält 5, eines vor `=5` hält 3; die IMU neben anderen Verbindungen ist nicht gemessen |
| Schreiben | ob ein Schreiben auf 8841 den Sensor erreicht, ist nicht gemessen |
| das Alter des Messwerts | veraltet nach 300ms |
