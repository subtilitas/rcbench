# Telemetriesensor an einem Programmierport

<sub>[English](LinkTelemetry.md) · **Deutsch**</sub>

Diese Seite beschreibt die Link-Pages, die den Telemetriesensor eines Modells an
einem Programmierport lesen. [Der Link](Link-de.md) behandelt Verdrahtung,
Frame-Format, Page-Map und die anderen Pages. GPIO ist General-Purpose
Input/Output, PIO Programmable Input/Output, DMA Direct Memory Access und PWM
Pulsweitenmodulation.

Ab Protokoll 4.62 fragen `BUSTEL_CTL` (0x4C) und `BUSTEL_DATA` (0x4D) einen
Sensor ab und halten seinen Strom und seine Spannung. Ein IOmcu, der sie
bedient, meldet `LINK_CAP_BUSTEL` (Bit 12). Board 1 und 2 bedienen sie. Board 3
und 4 und ein IOmcu vor 4.62 lehnen beide mit `BAD_PAGE` ab, und das Panel fragt
sie nicht.

| Teil | Code |
|---|---|
| Die Regeln der Pages | `shared/outputs/bustel_port.c` |
| Werte, Alter und Abstände | `shared/outputs/bustel_read.c` |
| S.Port | [`protocols/sport`](../protocols/sport/README.md) |
| Die Leitung | [`protocols/btline`](../protocols/btline/README.md) |

Bus 0 ist FrSky S.Port: eine Leitung, 57.600 Baud, invertiert. Einen anderen Bus
gibt es nicht.

Die Pages messen. Sie halten weder das Einschalten noch die Page SUPPLY auf und
schalten keine Versorgung. Kein Wert von ihnen speist eine Grenze, eine Abschaltung oder einen
Fehler.

## Der Weg hinein und zurück

| Kommando | Was geschieht |
|---|---|
| OPEN (1) | Die PWM des Ports endet in diesem Frame. Die Page nimmt den Pin und fragt den Sensor `ID` alle 12ms ab. Auf dem gehaltenen Port wechselt sie den Sensor; der Pin bleibt. |
| CLOSE (2) | Der Pin geht an seinen Port zurück. Nimmt der Port ihn nicht, endet das in `NOT_BACK`; ein weiteres CLOSE versucht es erneut. |
| SEARCH (3) | Die Page nimmt oder behält den Pin und fragt die IDs 0 bis 27 einmal: 336ms. `FOUND` nennt die, die geantwortet haben. Danach steht die Page auf `IDLE`, hält den Port und sendet nichts. |
| STOP (4) | Das Abfragen endet sofort. |
| RESUME (5) | Eine Page in `STOPPED` fragt ihren Sensor wieder ab. |

- Der Port muss seinen Pin haben und eine andere FUNC als DShot, wie bei den
  anderen Leitungs-Pages.
- KST, HITEC, ESC_WIRE, YGE_PROG, RX_CTL und ein Firmware-Update sperren die
  Page, und die Page sperrt sie. Die 5V der Programmierports sind allen
  gemeinsam.
- Solange die Page einen Port hält, wird ein Schreiben der Page PROG, das PIN
  oder FUNC dieses Ports ändert, mit `BUSY` abgelehnt.
- OPEN und eingeschaltete Ausgänge schließen sich nicht aus.
- Die Leitung braucht 12 PIO-Wörter, 1 State Machine und 2 DMA-Kanäle. Neben dem
  PD mini fehlen sie bei 5 bidirektionalen DShot-Ausgängen und bei 3 davon mit
  dem Phase Tap. Das Ergebnis ist dann `NO_ROOM`, der Pin geht zurück, und kein
  Ausgang wird weggenommen.

## Stopps

STOP, ein verlorener Heartbeat, eine stumme Verbindung (200ms), ein Firmware-Update
und der Stopp der Bank beenden das Abfragen in dem Durchlauf, der sie sieht. Der
Pin ist ein Eingang, bevor der Durchlauf weitergeht. Die Page steht auf
`STOPPED`, hält den Port, und jeder Wert ist unbekannt. Von selbst beginnt
nichts wieder: das Panel sendet RESUME, sobald der Stopp gelöst ist. Eine
abgebrochene Suche hat keinen Sensor, und RESUME wird mit `NOT_OPEN` abgelehnt.

Ein falsches Prüfbyte, eine abgeschnittene Antwort und ein stummer Sensor werden
gezählt. Sie stoppen nichts und schalten nichts ab.

## Werte

- Eine Antwort von S.Port trägt einen Wert. Eine Messung ist ein Strom und eine
  Spannung, die beide seit der Messung davor gekommen sind. Ein Sensor, der die
  beiden abwechselnd sendet, gibt alle 24ms eine Messung.
- Ein Wert gilt als gemessen, solange er höchstens 300ms alt ist. Danach ist
  sein Flag gelöscht, sein Register liest 0 und sein Alter 65535: er ist
  unbekannt, nicht 0.
- Eine Antwort ohne neuen Wert lässt das Alter weiterlaufen.
- Ein Sensor kann mehrere Ströme oder Spannungen senden. Es zählt die mit der
  niedrigsten Daten-ID.
- Die Register der Abstände gelten für die letzten 5s. Der längste enthält die
  Zeit seit der neuesten Messung.
- Keine Quelle nennt eine Daten-ID für eine Ladung in mAh. `MAH` liest 0, und
  sein Flag ist gelöscht.

## Register

`BUSTEL_CTL`, lesen. Zähler und Zeiten bleiben bei 65535 stehen.

| Register | Name | Bedeutung |
|---|---|---|
| 0 | `STATE` | 0 frei, 1 fragt einen Sensor ab, 2 Suche, 3 `IDLE`, 4 `STOPPED`, 5 `NOT_BACK` |
| 1 | `SEQ` | die letzte angenommene `SEQ` |
| 2 | `OP` | die letzte Operation, die begann |
| 3 | `RESULT` | unteres Byte das Ergebnis dieser Operation, oberes Byte, warum das letzte Kommando nichts begann |
| 4 | `PIN` | der gehaltene GPIO; 0xFF für keinen |
| 5 | `PORT` | der gehaltene Programmierport; 0xFF für keinen |
| 6 | `BUS` | der Bus; 0xFF für keinen |
| 7 | `ID` | der abgefragte Sensor; 0xFF für keinen |
| 8, 9 | `FOUND` | die letzte Suche: Bit n für ID n, unteres Wort zuerst |
| 10 | `POLLS` | Abfragen seit OPEN, SEARCH oder RESUME |
| 11 | `ANSWERS` | ganze Antworten mit richtigem Prüfbyte |
| 12 | `BAD` | Antworten mit falschem Prüfbyte, Stoppbit, Stuffing oder falscher Länge |
| 13 | `SILENT` | Abfragen ohne Antwort |
| 14 | `T_MS` | ms in diesem Zustand |
| 15 | `ERR_PPM` | der Fehler der Bitzeit der Leitung |

Ergebnisse: 1 fertig, 2 `NO_ROOM`, 3 durch einen Stopp beendet, 4 `NOT_BACK`.
Ablehnungen: 1 `BUSY`, 2 `TARGET`, 3 `HELD`, 4 `UNSAFE`, 5 `NOT_OPEN`, 6
`NO_PIN`, 7 `BUS`, 8 `ID`.

`BUSTEL_CTL`, schreiben: Register 0 bis 3 in einem Frame, `CMD`, `SEQ`, `PORT` und
`SENSOR`, mit dem Bus im oberen und der ID im unteren Byte. `SEQ` ist die letzte plus 1. Der zuletzt angenommene Frame, noch
einmal gesendet, wird bestätigt und einmal ausgeführt. Eine andere `SEQ` wird
mit `BAD_VALUE` abgelehnt.

`BUSTEL_DATA`, nur lesen:

| Register | Name | Bedeutung |
|---|---|---|
| 0 | `SEQ` | Messungen, modulo 65536 |
| 1 | `FLAGS` | Bit 0 `VOLT` ist gemessen, Bit 1 `CURR`, Bit 2 `MAH` |
| 2 | `VOLT` | 10mV |
| 3 | `CURR` | 10mA, mit Vorzeichen |
| 4 | `V_AGE` | Alter der Spannung, ms; 65535 unbekannt |
| 5 | `A_AGE` | Alter des Stroms, ms; 65535 unbekannt |
| 6 | `IV_MIN` | kürzester Abstand zweier Messungen, ms |
| 7 | `IV_MEAN` | mittlerer Abstand, ms |
| 8 | `IV_MAX` | längster Abstand, ms |
| 9 | `IV_N` | Abstände, für die die drei stehen |
| 10 | `ID` | der Sensor; 0xFF für keinen |
| 11 | `MAH` | die eigene Ladungszählung des Sensors |
| 12 bis 15 | | lesen 0 |

## Die Seite des Panels

SETUP > SENSORS > BUS-SENSOR stellt Port und Sensor ein
([die Seite](Screens-setup-de.md#sensors-der-bus-sensor)). Das Panel liest den
Zustand alle 200ms und die Werte alle 50ms, höchstens ein Austausch je Durchlauf
von 5ms. Zum Alter zählt es die Zeit seit dem Lesen: auch ohne Verbindung ist ein Wert
nach 300ms unbekannt. Ein Stopp am Panel schreibt STOP; ist kein Stopp mehr
wirksam, schreibt das Panel RESUME. Eine Ablehnung und NO ROOM werden alle 1000ms
neu versucht. Ein IOmcu ohne das Fähigkeitsbit wird nichts gefragt.

## Nicht gemessen

- Die Zeit von einer Abfrage bis zur Antwort und der Pegel der Leitung, solange
  niemand sendet.
- Ob ein Sensor seine Werte abwechselnd sendet und wie oft er misst.
- Der Strom, den PROG 5V einem Sensor gibt.
