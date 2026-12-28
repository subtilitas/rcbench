# DShot und die Output-Treiber

<sub>[English](DShot.md) · **Deutsch**</sub>

Der IOmcu hat fünf Ausgangstreiber: Servo-PWM (Pulse-Width Modulation),
PPM (Pulse-Position Modulation), DShot, bidirektionales DShot und S.BUS. Diese
Seite beschreibt die Ausgangssignale der ersten vier und die empfangenen
Antworten; der fünfte steht unter [S.BUS-Ausgang](Link-de.md#sbus-ausgang).

Die gemeinsamen Regeln stehen in `shared/outputs/`: Weg, Rolle,
Ruhelage, Slew, Begrenzung, Arming und Timeout bei ausbleibendem
Link-Verkehr. Sie gelten für alle fünf Ausgangstreiber. Hier geht es
um die Signale auf der Leitung.

## Welche Platine

IOmcu-Platinen haben unterschiedliche Pin-Belegungen. Für die
Inbetriebnahme dient ein von Hand verkabeltes Modul im Pico-Formfaktor.
Bei Platinen mit verlöteten Ausgängen sind die Zuordnungen fest. Ein
Pin-Index kann auf einer anderen Platine einen anderen Pin bezeichnen
oder dort gar nicht vorhanden sein.

Der IOmcu sagt deshalb im Hardware-Register der
[Identity-Page](Link-de.md#page-map), welche Platine er ist, und das Panel
bietet die Pins dieser Platine an und keine anderen. Ein Platinenwechsel
verwirft jede Auswahl, denn ein Pin-Index auf der einen Platine bedeutet auf
der anderen einen anderen Pin.

Für eine bekannte Platine nutzt das Panel den eingebauten Katalog.
Dieser geprüfte Katalog benennt das Signal an jedem reservierten Pin
und bleibt während des Betriebs unverändert.

Eine unbekannte Platine beschreibt ihre Pins auf der
[Catalogue-Page](Link-de.md#page-map): die herausgeführten GPIOs, die
aufgedruckten Pad-Nummern und die Belegung der für Ausgänge gesperrten
Pins. So kann das Panel auch einen IOmcu verwenden, der neuer als sein
eingebauter Katalog ist.

Die [Shape-Page](Link-de.md#page-map) ergänzt den Platinenumriss, das
Pad-Raster und die Ecke mit Pad 1. Mit diesen Angaben kann das Panel
die Platine zeichnen. Antwortet die Shape-Page nicht, verwendet es nur
den Katalog und zeigt keine Zeichnung. Eine geratene Form könnte auf
das falsche Pad der tatsächlichen Platine verweisen.

Was eine Platine nicht kann, ist einen ihrer Pins sicher machen. Der
IOmcu reserviert seinen eigenen Satz an seinem eigenen Ende, was die
Catalogue-Page auch sagt — ein falscher Katalog kostet also einen Pin und
nicht die Safety-Leitung. Eine Platine, die sich weder beschreibt noch bekannt
ist, bietet gar nichts an: eine Pin-Belegung zu raten ist der Weg, auf dem ein
Output auf der Safety-Leitung landet.

Bei einer Platine mit verlöteten Ausgängen konfiguriert der IOmcu die
festen Zuordnungen selbst. Das Panel zeigt die zurückgelesenen Werte
an, erlaubt aber keine Änderungen, die die Platine nicht unterstützt.

## Welcher Pin

Auf einer von Hand verkabelten Platine ist kein Ausgangspin in der Firmware
festgelegt. Ein Slot auf der
[OUTPUTS-Page](Link-de.md#page-map) trägt seine Pinnummer, der Pin ist also eine
Einstellung und kein Build.

Der IOmcu verweigert einen Pin, den er nicht treiben darf: GPIO 3 (die
Safety-Heartbeat-Leitung), GPIO 8 bis GPIO 12 (SPI (Serial Peripheral Interface) und
Interrupt des CAN-Controllers (Controller Area Network)), die vier Pins, die das
Bring-up-Modul belegt und nicht herausführt — GPIO 23 (der MODE-Pin des
Wandlers auf dem Modul), GPIO 24 (VBUS-Messung), GPIO 25 (LED1) und GPIO 29
(VSYS-Messung) — und jede Nummer über dem letzten GPIO (General-Purpose
Input/Output), den das Modul hat: GPIO 30 und aufwärts, 29 ist der höchste Pin des
RP2350A. Die Menge gehört zum Modul und folgt nicht der SDK-Board-Datei, für die
das Image gebaut wird. Die PD-mini-Pins der SUPPLY-Page werden an dieselbe Menge
gebunden. Ein Schreiben mit einem Slot, den der IOmcu nicht binden kann, wird mit
BAD_VALUE abgelehnt, und die geltenden Slots bleiben. Ab Protokoll 4.38 nennt
das Register `WHY` der BIND-Page die Ursache ([Page-Map](Link-de.md#page-map)),
und OUTPUTS zeigt sie in seiner Begründungszeile.

Ein PIO-Block (Programmable Input/Output) adressiert 32 Pins ab Basis
0 oder 16. Die Basis bleibt fest, solange der Block ein Programm
enthält. Der Treiber wählt den Block deshalb erst bei der Zuordnung
des Slots, wenn der Pin bekannt ist. Erreicht kein freier Block den
Pin, wird die Zuordnung abgelehnt. Auf dem Servo Modul (Board 3)
steht jeder Block auf Basis 16, und die Blöcke werden nach festen Regeln
belegt: PIO0 hält die feste Last, die Ausgänge nehmen PIO1 und PIO2, und
die Leitung einer Programmier-Session hält einen davon ganz
([Link: Throttle-Ausgänge auf Board 3](Link-de.md#throttle-ausgänge-auf-board-3)).

Bei einem Pad mit einfachem DShot ist der Input Enable gelöscht, solange
sein Block es treibt, und kommt beim Stopp zurück, wo das Pad dem
Prozessor gehört und low getrieben wird: nichts liest eine einfache
Leitung zurück. Ein bidirektionales Pad behält seinen Eingang, weil der
Empfänger die Antwort darauf liest.

## Servo-PWM

Hardware-PWM, kein PIO: das Bauteil hat 12 Slices und 24 Kanäle, und ein
Servopuls ist genau das, was ein Slice erzeugt. Der Zähler läuft mit 1MHz, ein
Puls ist also eine Anzahl Mikrosekunden und die Frame-Dauer 1.000.000 geteilt
durch die Rate.

| | |
| --- | --- |
| Frame Rate | 40 bis 560Hz |
| Puls | 400 bis 2500µs und höchstens die Periode minus 1µs, außerhalb verweigert |
| Auflösung | 1µs |

Ein Puls ist nie so lang wie sein Frame. Der längste, den ein Frame trägt, ist
die Periode minus 1µs, abgerundet: der letzte Zählerstand, der den Pin 1µs
auf Low lässt.

| Rate | Periode | Längster Puls |
| ---: | ---: | ---: |
| 560Hz | 1785µs | 1784µs |
| 500Hz | 2000µs | 1999µs |
| 400Hz | 2500µs | 2499µs |
| 399Hz und darunter | 2506µs und mehr | 2500µs, die Obergrenze |

Ein Schreiben auf CHAN_CFG, OUTPUTS, BIND, SERVO oder PROG, das einem
PWM-Ausgang einen längeren Endpunkt hinterließe, wird mit BAD_VALUE
verweigert, und nichts ändert sich. Beurteilt wird die Rate, mit der der
Ausgang läuft: die von SERVO für eine Surface, solange sie nicht 0 ist, sonst
die eigene des Slots. Ein Standardservo mit 1000 bis 2000µs nimmt also
499Hz und wird bei 500Hz und 560Hz verweigert. Ein gespeicherter Slot,
dessen Endpunkt nicht zu seiner eigenen Rate passt, startet ungebunden. Die
Regel ist `out_pwm_pulse_max()` und `outputs_pulse_check()`; [der
Link](Link-de.md#ein-puls-nicht-länger-als-sein-frame) hat die Seite der Pages.

Ein Slice enthält zwei Kanäle mit einem gemeinsamen Zähler. Beide Pins
verwenden deshalb dieselbe Pulsrate. Eine weitere Zuordnung mit einer
anderen Rate wird auf einem belegten Slice abgelehnt. Die Rate wird
nicht geändert, weil dies den bereits aktiven Ausgang beeinflussen
würde.

Die SERVO-Page setzt eine Frame Rate für ihr Ziel. Mit den Standard-Servoports
als `TARGET` von PROG ist das jeder PWM-Ausgang, dessen erster Kanal die Rolle
surface hat, über die Rate, die die Bindung dem Slot gibt; mit einem
Programmierport als Ziel ist es nur der Pin dieses Ports, und jeder Slot behält
die Rate, die seine Bindung ihm gibt (Protokoll 4.19,
[der Link](Link-de.md#die-frame-rate-des-ziels)). Sie wird
mit BAD_VALUE verweigert, wenn sie eine Surface von der Rate des Ausgangs neben
ihr auf demselben Slice wegbewegen würde, und solange sie eine Rate hält, wird
auch ein Schreiben auf CHAN_CFG oder OUTPUTS verweigert, das dasselbe täte --
eine Surface, die Throttle wird, ein Throttle, der neben eine Surface gebunden
wird. Sie wird nicht gespeichert: Nach einem Neustart läuft jeder Slot mit
seiner eigenen Rate.

GPIO-Nummern falten sich auf die 12 Slices. GPIO 0 bis GPIO 31 nehmen Slice
(Pin / 2) modulo 8, GPIO 32 bis GPIO 47 nehmen Slice 8 + (Pin / 2) modulo 4, und der
Kanal ist in beiden Bereichen das unterste Bit der Pinnummer. Zwei Pins mit
Abstand 16 unterhalb von GPIO 32 sind damit derselbe Kanal desselben Slice,
oberhalb von GPIO 32 ist der Abstand 8. Ein Kanal ist ein Compare-Register und ein
Compare-Register ist eine Pulsweite, der zweite Pin eines solchen Paars wird
also verweigert statt gebunden: Ihn zu binden würde ihn auf die Pulsweite des
ersten Pins legen, und eine Leitung folgte der anderen, ohne dass ein
Bildschirm es sagt.

Sechs dieser Paare sind auf dem Header, den der IOmcu anbietet, beide
frei: GPIO 0 und GPIO 16, GPIO 1 und GPIO 17, GPIO 2 und GPIO 18, GPIO 4 und GPIO 20, GPIO 5 und GPIO 21,
GPIO 6 und GPIO 22. Jeder Pin eines Paars ist benutzbar, beide zusammen nicht.

## PPM

Ein Pin, bis zu acht Kanäle. Ein Frame ist eine Folge von 300-µs-Marks; die Zeit
vom Beginn eines Marks bis zum Beginn des nächsten ist die Pulsweite eines
Kanals. Nach dem letzten Kanal folgen ein abschließender Mark und die Sync-Lücke,
und diese Lücke sagt einem Empfänger, wo der nächste Frame beginnt.

Kanalzahl und Frame Rate sind nicht unabhängig. Acht Kanäle zu 2000µs
verbrauchen bereits 16ms eines 22,5-ms-Frames. Der Prüfstand verweigert einen
Frame, dessen Sync-Lücke unter 3000µs fiele — die kürzeste Lücke, die kein
Empfänger als Kanal lesen kann, denn die Kanalobergrenze liegt bei 2500µs.

Der kürzeste Frame, der n Kanäle bei jedem denkbaren Befehl trägt, ist

    n × 2500µs + 300µs + 3000µs

also 23,3ms für acht Kanäle — acht Kanäle bei 50Hz werden verweigert, acht bei
40Hz nicht. Die Verweigerung erfolgt beim Konfigurieren des Slots, nicht erst,
wenn die Knüppel das Ende ihres Wegs erreichen.

Die Polarität ist eine Pad-Invertierung, kein anderes Programm.

Der Frame wird von einem Paar DMA-Kanälen (Direct Memory Access) abgespielt, die
sich gegenseitig neu auslösen; der Prozessor liegt damit nicht im Zeitpfad. Der
Frame-Puffer wird während des Abspielens an Ort und Stelle überschrieben: ein
mitten im Frame geänderter Kanal wirkt im nächsten Frame, der Rest dieses Frames
trägt die vorherigen Werte.

## DShot

Sechzehn Bit: elf Wert, eines fordert Telemetrie auf der separaten seriellen
Leitung an, vier Prüfsumme. Höchstwertiges Bit zuerst. Es gibt kein Startbit und
kein Idle-Muster — die Bitdauer ist die gesamte Synchronisation, beide Seiten
einigen sich also per Konfiguration auf die Rate.

| Bit | High für |
| --- | --- |
| 0 | 37,5% der Bitdauer |
| 1 | 75% |

Die State Machine läuft mit dem Achtfachen der Bitrate, weil acht die kleinste
Zyklenzahl ist, die beide Anteile ganzzahlig macht. DShot600 sind damit 4,8MHz.

Der Wert ist nicht über seinen ganzen Bereich ein Gasbefehl:

| Wert | Bedeutung |
| ---: | --- |
| 0 | Motor Stop |
| 1 bis 47 | Commands: Beeps, Drehrichtung, 3D-Mode, Save Settings, Extended Telemetry |
| 48 bis 2047 | Gas |

Ein Kommando muss zehnmal wiederholt werden, bevor ein ESC (Electronic
Speed Controller) darauf reagiert. Ein einmal gesendetes Kommando bleibt
ohne Wirkung und kann deshalb wie ein Treiberfehler wirken.

Der Prüfstand bildet den Weg so ab, dass ein Befehl von null Motor Stop ist und
alles darüber in 48 bis 2047 landet. Ein Treiber, der den Weg direkt auf 0 bis
2047 abbildete, sendete auf dem Weg vom Leerlauf nach oben Beeps und
Drehrichtungswechsel. Ein Befehl über der Spanne von 1000 wird auf null, Motor
Stop, abgebildet, nicht auf volles Gas.

`out_dshot_bind()` gibt false zurück, wenn der Pin bereits mit einer
anderen Rate oder einem anderen Modus zugeordnet ist. Der bisherige
Ausgang läuft weiter. Gib den Pin vor einer Zuordnung mit anderen
Einstellungen frei.

Frames sind mit 1kHz fällig. Diese Rate steht nicht auf der Leitung: das
Ratenfeld der OUTPUTS-Page ist bei DShot eine Bitrate und keine Frame Rate, der
Prüfstand wählt sie also. 1kHz ist das Zwanzigfache der 50Hz, mit denen der
IOmcu misst, das Fünfzigfache der 20Hz, mit denen das Panel pollt, und liegt
weit innerhalb des Signal-Timeouts jedes ESC.

Die Fälligkeiten bilden ein festes Raster im Abstand von 1000µs
(`OUT_RENDER_DSHOT_PERIOD_US`). Die Hauptschleife des IOmcu sendet einen Frame
im ersten Durchlauf ab seiner Fälligkeit, ein Frame geht also um bis zu einen
Durchlauf zu spät hinaus. Ein später Frame verschiebt keinen späteren Frame.
Zwei Regeln begrenzen das Raster (`OUT_RENDER_DSHOT_MIN_US`, 500µs):

- ein Frame, der mehr als 500µs zu spät hinausgeht, legt die nächste
  Fälligkeit 500µs nach sich;
- ein Durchlauf nach einem Stillstand von einer Periode oder mehr sendet einen
  Frame und nicht einen für jede verpasste Fälligkeit, und die nächste
  Fälligkeit liegt 500µs danach.

Der Abstand zweier Frames ist 1000µs plus die Verspätung des zweiten minus die
des ersten, auf jeden späten Frame folgt also ein Abstand unter 1000µs. Bei der
Fälligkeitsprüfung ist der Abstand nie kleiner als 500µs. Am Pin kann er um
die Zeit von der Fälligkeitsprüfung bis zum Eintreffen des Frames im PIO-FIFO
(First In First Out) kürzer sein: ein Interrupt auf Core 0 dazwischen, etwa
der des USB-Stacks (Universal Serial Bus), verzögert diesen Frame und nicht
den nächsten. `test_dshot_cadence` hält das Raster, die 500µs, den Stillstand
und den Überlauf der 32-Bit-Mikrosekundenuhr fest.

Die Pins bekommen 1000 Frames pro Sekunde, solange kein Durchlauf mehr als
500µs zu spät kommt. Zwei Teile eines Durchlaufs tragen mehr Arbeit als der
Rest, und keiner wartet:

| Teil eines Durchlaufs | Dauer | Code |
| --- | --- | --- |
| Eine Link-Anfrage, deren Antwort mehr als einen CAN-Frame hat, bis zu 8 Frames für 32 Register | kein Warten auf den Bus: die Antwort kommt ganz in eine Warteschlange und geht über die 3 Sendepuffer des Controllers hinaus, der älteste zuerst, bis zu 3 Frames je Pumpen und bis zu 6 je Durchlauf (zweimal Pumpen), jeder Stapel erst, wenn der vorige hinausgegangen ist; ein Pumpen, das 3 Frames lädt, braucht 51 SPI-Bytes, etwa 50µs bei 10MHz, aus den Byte-Zahlen geschätzt, nicht gemessen | `can_service()` in `firmware/iomcu/src/iomcu_can.c`, `shared/can/can_txq.c` |
| Der Konsolenbericht alle 3s, bis zu 1659 Byte in 12 Zeilen | eine Zeile je Durchlauf, formatiert nur, wenn der USB-Sendepuffer Platz für 256 Byte hat; ein Host, der nichts mehr abholt, kostet eine Platzprüfung je Durchlauf; die Kosten einer Zeile sind nicht gemessen | `can_report()` in `firmware/iomcu/src/iomcu_report.c`, `shared/bench/report_steps.c` |

Ein Durchlauf über 500µs kostet die Frames, die in ihm fällig werden. Die
letzte Zeile des Berichts nennt den längsten Durchlauf, die Durchläufe über
500µs und den längsten der beiden Teile seit dem Bericht davor
([Inbetriebnahme](Bringup-de.md#iomcu)). Frames pro Sekunde und die Abstände
zwischen Frames an einem Pin sind mit dem Raster nicht gemessen.

**Während der Prüfstand nicht treibt, wird nichts gesendet.** Keine Frames heißt
keine Flanken, und ein ESC stoppt nach seinem eigenen Timeout auf Stille. Stattdessen ausdrückliche Nullen zu senden hielte ihn armed und wartend, und so soll
ein Prüfstand in SAFE von der ESC-Seite aus nicht aussehen.

**Ein Pin, der keine Frames sendet, wird low getrieben**, in beiden Modi: von
der Zuordnung bis zum ersten Frame und von jedem Stopp bis zum nächsten Lauf.
Ein Stopp ist SAFE, STOP, ein Fehler, ein verlorener Link und die
Failsafe-Flanke; jeder schaltet die Bank auf SAFE, und der Durchlauf, der das
tut, ruft `out_dshot_stop()` auf.

## Bidirektionales DShot

Derselbe Frame mit invertierter Leitung und komplementierter Prüfsumme, sodass
ein auf ein Protokoll eingestellter ESC das andere ignoriert, statt darauf zu
reagieren. Es ist eine eigene Treibernummer auf der
[OUTPUTS-Page](Link-de.md#page-map) und kein Flag: die beiden sind verschiedene
Leitungen, nicht eine Leitung mit einer Einstellung.

Nach jedem Frame gibt der IOmcu die Leitung frei, und der ESC antwortet
darauf, etwa 30µs später, mit 21 Bit bei fünf Vierteln der DShot-Rate. Der
Turnaround geschieht im PIO-Block — der Transmitter gibt den Pin frei und setzt
ein Flag, der Receiver startet auf dieses Flag — denn 30µs sind keine Frist,
die eine Schleife einhalten kann.

Die Antwort ist GCR-codiert (Group-Coded Recording). Jedes Nibble eines
16-Bit-Werts wird zu einem Fünf-Bit-Codewort, das häufige Pegelwechsel
erzeugt. Die Codierung ist differenziell: Jedes Bit ergibt sich aus dem
vorigen Bit exklusiv-oder den Daten. `x ^ (x >> 1)` macht diese
Codierung rückgängig. Das erste gesendete Bit ist null. Die fallende
Flanke vom Ruhepegel markiert damit den Beginn des Bursts.

Die 16 Bit sind zwölf Nutzdaten und vier Prüfsumme, und die Prüfsumme ist das
Komplement der eines ausgehenden Frames. Jeder Ein-Bit-Fehler wird gefangen: die
Prüfung ist das Exklusiv-Oder der vier Nibbles, und ein gekipptes Bit verändert
genau eines davon.

Die Nutzdaten sind eine Periode, keine Drehzahl:

    period_us = Mantisse (9 Bit) << Exponent (3 Bit)
    elektrische rpm = 60.000.000 / period_us

Nutzdaten von 0x0FFF heißen, dass der Motor sich nicht dreht.

### Die Invertierung sitzt am Pad, und sie kommt zuletzt

Die Leitung wird vom Output-Override des Pads invertiert und nicht vom
PIO-Programm. Derselbe Pin liest also den wahren Pegel der Leitung, sobald der
Transmitter sie losgelassen hat, und der Pull-up hält dazwischen den Idle-Pegel.

Der Override wird **nach** der Initialisierung der State Machine gesetzt, nie
davor. Diese Initialisierung beginnt mit `pio_gpio_init()`, das
`gpio_set_function()` ist, und das weist das ganze Steuerregister des Pads zu,
statt es zu maskieren. Der Override liegt in diesem Register und geht verloren.
Der Pull-up nicht, denn Pulls liegen im Pad-Block; ein Pin, der seine
Invertierung verloren hat, ruht also weiterhin high und sieht wie ein
Protokollfehler aus und nicht wie ein Pin-Fehler.

Bei der Zuordnung wird das Register zurückgelesen. Ist die benötigte
Polarität nicht gesetzt, wird die Zuordnung abgelehnt. Die Reihenfolge
der Initialisierung ist deshalb entscheidend; kein anderer Teil des
Treibers erkennt eine verlorene Invertierung.

### Ein gestoppter Pin wird low getrieben

Zwischen den Frames eines Laufs liegt die Leitung über den Pull-up des Pads
auf high, 32 bis 86kΩ an 3.3V. Ein Pin, der keine Frames sendet, nicht: ab der
Zuordnung und ab jedem Stopp treibt der IOmcu ihn low. Eine Leitung, die ohne
Frames high liegt, ist die Eintrittsbedingung der Bootloader der ESC-Firmware
Familie S (BLHeli_S), Bluejay und AM32.

Den Low-Pegel treibt der PIO-Block. Der Ausgangs-Latch des Pins wird auf 1
gesetzt, was der Inverter des Pads zu low macht, und danach die Richtung auf
Ausgang. Der Latch kommt zuerst, damit ein Pad, das ein abgeschnittener Frame
high getrieben hat, direkt auf low geht. Das Pad bleibt beim Block, und die
Invertierung, die die Zuordnung gesetzt und zurückgelesen hat, bleibt stehen.
Der Pull-up kommt erst, wenn der Pin low getrieben wird, damit die Zuordnung
kein High zeigt.

Bei ARM geht die Leitung mindestens 500µs vor dem ersten Frame auf ihren
High-Idle zurück:

| Schritt | Zeit | Code |
| --- | --- | --- |
| Der erste fällige Durchlauf des Laufs lässt den Pin auf seinen Pull-up los und sendet nichts | 0 | `service_dshot()` in `shared/outputs/out_render.c` ruft `out_render_hw_dshot_wake()`, das `out_dshot_wake()` ruft (`firmware/iomcu/src/outputs_hw.c`) |
| Der erste Frame: die erste der zehn Wiederholungen von `DSHOT_CMD_EDT_ENABLE` bei Gas null | die nächste Fälligkeit: 1000µs nach der Fälligkeit des Wake-Durchlaufs (`OUT_RENDER_DSHOT_PERIOD_US`) und mindestens 500µs nach dem Wake (`OUT_RENDER_DSHOT_MIN_US`) | `out_dshot_send()` |
| Der Befehl nach der Anfrage | 11ms nach Laufbeginn | `service_dshot()` |

Der ESC sieht die Leitung 500µs oder länger high, bevor der erste Frame
kommt: 1000µs abzüglich der Länge des Durchlaufs, der auf ARMED schaltet, weil
die Fälligkeit des Wake-Durchlaufs die Uhr des letzten Durchlaufs bei SAFE
ist. Der Wake-Durchlauf
sendet keinen Frame, also behält die Anfrage alle zehn Wiederholungen.
`out_dshot_send()` lässt einen Pin, der noch low ruht, los und sendet nichts,
also beginnt kein Frame auf einer Low-Leitung. `test_out_dshot` hält den Pegel
des Pads bei jedem Schritt fest, `test_outputs_hw` die 1000µs nach einem
pünktlichen Wake, auch über den Überlauf der 32-Bit-Mikrosekundenuhr.

Ein Pin, den die ESC-Signalleitungs-Session übernimmt, wird vorher
freigegeben: Er ist ein einfacher Eingang, die Session setzt die Leitung, und
die Low-Ruhe gilt für ihn nicht. Nach der Session wird der Pin wieder
zugeordnet und ruht low.

Solange der Pin low ruht, läuft ein angeschlossener ESC in seiner eigenen
Firmware und sieht kein Signal. ARMED ist er nicht: Frames bekommt er erst
nach ARM. Seine Töne in dieser Zeit sind seine eigenen Kein-Signal-Töne, kein
Fehler der Bank:

| Firmware | Ton ohne Signal | Einstellung, die ihn ändert |
| --- | --- | --- |
| BLHeli_S, Bluejay | der Beacon, nach der Beacon-Verzögerung | Beacon Strength, Beacon Delay |
| AM32 | die Startmelodie, nach einem Neustart alle 2s | Pieptonlautstärke, 0 bis 11, letzte Zeile im Tab EINGANG der [ESC-Signalleitung](EscWire-de.md); 0 schaltet jeden Ton ab, auch beim Einschalten und bei ARM |

Die AM32-Zeile folgt dem AM32-Quelltext (`Src/main.c`, der Signal-Timeout von 2s
ohne ARM); einzelne AM32-Versionen sind nicht geprüft.

Nicht gemessen: die Anstiegszeit der losgelassenen Leitung, die vom Pull-up
und von der Kapazität der Leitung abhängt; welche Idle-Zeit ein ESC vor seinem
ersten Frame braucht; ob ein ESC, der auf einer Low-Leitung neu startet, wie
AM32 nach 0,5s bis 2s ohne Frames, aus den folgenden Frames bidirektionales
DShot annimmt.

### Die Antwort wird abgetastet, nicht gemessen

Der IOmcu tastet die Leitung mit dem Fünffachen der Antwort-Bitrate ab
und dekodiert die Daten in Software. Der ESC verwendet seinen eigenen
Quarz; seine Bitrate kann ein oder zwei Prozent von der des Prüfstands
abweichen. Über 21 Bit kann diese Abweichung einen festen Abtastpunkt
aus dem Bit verschieben. Der Dekoder setzt seine Phase deshalb bei
jeder Flanke zurück, ähnlich einem UART (Universal Asynchronous
Receiver-Transmitter) am Startbit, und liest jedes Bit in der Mitte
seines Fensters. `test_dshot_telem` prüft dies mit 4,75 und 5,25
Abtastungen je Bit.

### Polzahl

Ein ESC meldet elektrische Perioden und weiß nicht, woran er angeschraubt ist;
mechanische rpm (Revolutions per Minute) brauchen also die Magnetzahl des
Motors. Das ist die eine Zahl, die die Leitung nicht trägt. Das Panel sendet sie
aus der Einstellung `Motorpole`, sobald ein IOmcu zu antworten beginnt,
erneut bei jeder Änderung der Einstellung und erneut vor dem Schreibvorgang,
der auf ARMED schaltet, sofern eine Änderung noch offen ist, auf der
[CONTROL-Page](Link-de.md#page-map). Ein
Schreibvorgang, den niemand beantwortet, bleibt offen und geht beim nächsten
50-ms-Poll erneut hinaus; einen, den der IOmcu ablehnt, wiederholt sie
nicht, er wartet auf die nächste Änderung oder die nächste Link-up-Flanke.

Bis die Polzahl eintrifft, meldet der IOmcu keine Drehzahl. Das Feld
bleibt leer, weil eine geratene Polzahl eine plausible, aber falsche
Drehzahl ergeben könnte.

Das gilt nur für null. Jede gerade Zahl zwischen 2 und 42 wird angenommen und
setzt das Gültig-Bit der Drehzahl. Eine ungerade wird abgelehnt, denn ein
Tippfehler, der bis zum anderen Ende käme, würde eine plausible falsche
Drehzahl auf den Bildschirm bringen. Ein IOmcu mit einer veralteten Zahl
meldet
also die tatsächliche Drehzahl mal die Polzahl des Motors geteilt durch die
gehaltene Zahl. Ein 12-poliger Motor an einem Prüfstand, der noch 14 hält,
liest 14,3% zu wenig; bleibt 12 stehen und der Motor hat 14 Pole, liest er
16,7% zu viel. Die Richtung folgt der Änderung, und die Enden des Bereichs
sind in beide Richtungen ein Faktor 21: ein 42-poliger Motor, der als 2
umgerechnet wird, liest das Einundzwanzigfache seiner Drehzahl, ein 2-poliger
als 42 ein Einundzwanzigstel. Zu beachten ist die gewöhnliche Änderung, denn
einen Faktor 21 sieht man sofort und 14% nicht.

### Extended Telemetry

Ein ESC, dem Command 13 gesendet wurde, schiebt zwischen die Drehzahl-Frames
Frames für Temperatur, Spannung, Strom, Stress und Status, markiert durch das
oberste Nibble der Nutzdaten.

Der Prüfstand fragt mit Command 13 und fragt erneut, bis der ESC antwortet.
Eine Anfrage sind zehn Frames Command 13 hintereinander, 10ms bei 1.000Hz.
Eine Anfrage geht nur anstelle eines Frames mit Throttle null hinaus, sie
verzögert also nie ein Throttle, und Command 13 liegt im Command-Bereich, es
dreht sich also nichts, während sie hinausgeht:

- die erste Anfrage beginnt mit dem ersten Frame mit Throttle null eines
  Laufs;
- die nächste beginnt 500ms nach der letzten Wiederholung der vorigen,
  solange das Throttle auf null bleibt;
- ein Throttle über null geht in seinem eigenen Frame hinaus, und eine
  Anfrage, die es unterbricht, beginnt wieder bei ihrer ersten Wiederholung;
- das Fragen endet mit dem ersten Extended-Frame, der zurückkommt, oder nach
  10 Anfragen ohne einen;
- jeder Lauf fragt neu, denn Extended Telemetry ist eine Laufzeit-Einstellung,
  die ein ESC bei einem Neustart vergisst, und zwischen zwei Läufen kann ein
  anderer ESC angesteckt werden.

Das Wiederholen ist für ESCs mit AM32-Firmware. Ein ESC mit AM32 2.21 nimmt
ein Command nur an, solange er armed ist und der Motor steht, und er armt
sich nach 1s Throttle null selbst, gezählt ab dem ersten Frame, den er
hört (`Src/dshot.c:157`,
`Src/main.c:1353-1356`). Ein Prüfstand in SAFE sendet keine Frames, und
die AM32-Firmware startet nach 0,5s ohne Frame neu, wenn der ESC armed ist,
und nach 2s, wenn nicht. Jeder Lauf beginnt also mit einem ESC, der nicht
armed ist. Eine Anfrage nur in den ersten 10ms eines Laufs kommt an, bevor
der ESC sie annehmen kann. `test_dshot_edt` prüft den Ablauf gegen ein Modell
dieser Regeln: ein ESC mit AM32-Firmware, der aus der Stille bei Throttle null
startet, nimmt die dritte Anfrage an, 1,02s nach Beginn des Laufs. Die
Drehzahl hängt davon nicht ab: ein ESC mit AM32-Firmware beantwortet einen
bidirektionalen Frame mit einer Periode, ob gefragt wurde oder nicht.

Gelesen werden Antworten als Extended Telemetry ab der ersten Wiederholung der
ersten Anfrage. Ein ESC mit AM32-Firmware beantwortet Command 13 einmal, mit
einem Status-Frame
(`0xE00`) nach der sechsten Wiederholung, und als Drehzahl gelesen wäre dieser
Frame eine Periode von null und keine Antwort.

Jeder der zehn Frames trägt das Telemetry-Bit gesetzt. Bei einem Wert von 1
bis 47 markiert dieses Bit den Frame für die BLHeli_S-Firmware-Familie (Bluejay) als
Command: sie verwirft ein Command mit gelöschtem Telemetry-Bit und setzt dabei
ihren Wiederholungszähler zurück, sodass zehn Frames ohne das Bit nie die
sechs Wiederholungen erreichen, die ihr Command-Handler zählt. Die
AM32-Firmware hat diese Sperre nicht und nimmt beide Frames an. An einem bidirektionalen Pin lautet
der Frame mit dem Bit `0x01B5` und ohne es `0x01A4`: andere Nutzdaten und
ein anderes Prüfsummen-Nibble. `test_dshot_frame` hält dieses Wort fest. Die
zweite Bedeutung des Bits ist eine Anforderung auf der separaten seriellen
Telemetry-Leitung, die auf diesem Prüfstand niemand liest.

Aus den Bits allein sind die beiden nicht zu unterscheiden: das Nibble, das
einen Extended-Frame markiert, ist in einem Drehzahl-Frame ein gewöhnlicher
Exponent mit Mantisse, und nur ein ESC mit eingeschalteter Extended Telemetry
garantiert die Normalisierung, die sie trennt. Der Decoder nimmt den Modus
deshalb als Argument entgegen, statt ihn zu erschließen. Ein ESC, der Command
13 ignoriert **und** nicht normalisiert, bekommt deshalb einzelne
Drehzahl-Frames als Temperatur oder Spannung gelesen. Das ist ungemessen, und der
Grund, die ersten Anzeigen an einem neuen ESC zu prüfen.

Aus diesen Telemetrie-Frames stammt die ESC-Temperatur der
Prüfstandsanzeige. Auch Spannung und Strom kommen von dort, solange auf der
SENSE-Page kein INA228 eingeschaltet ist; mit einem sind Spannung, Strom und
Leistung die des INA228. Jeder Telemetriewert gilt 2000ms lang als aktuell, die Drehzahl
200ms. Extended-Frames treffen nur wenige Male je Sekunde ein, während
jeder Frame eine Periode zurückliefert. Die Leistung wird aus Spannung
und Strom berechnet. Ihre Anzeige bleibt leer, bis beide Werte
eingetroffen sind.

## Was auf der Leitung nicht bestätigt ist

Die Implementierung ist aus der veröffentlichten Beschreibung des Protokolls
geschrieben. Alles Folgende wird von der Host-Suite gegen Frames geprüft, die
derselbe Code baut; das belegt die Arithmetik und nicht die Leitung.

Die folgende Beobachtung stammt von einem ESC ohne Messgerät am Pin.
Sie ist ein Hinweis auf die Funktion, keine Messung des Leitungssignals.

- **Bidirektionales DShot600 gegen einen ESC** (#172): ein Skystars 35A mit AM32 2.21, Target `JUPITER_35A_F421` (der
  AM32-Konfigurator zeigt es gekürzt als `JUPITER_35A_F42`), an einem
  4S-Pack, gebunden auf GPIO 0. Version 0.8.2 hat seine Drehzahl dekodiert
  (2593rpm). Version 0.9.1 hat mit der wiederholten Anfrage oben seine
  Extended Telemetry eingeschaltet: bei 0% Gas zeigte MOTOR & ESC 14,75V,
  72,0A und eine ESC-Temperatur von 41°C. Der Tester hat die Spannung als
  richtig gemeldet. Strom und Temperatur wurden dekodiert und gegen nichts
  geprüft: 72,0A im Stand, und 81,00A, die DshotDisplay an einem anderen Tag
  vom selben ESC las, sehen nach einem Eingang ohne Stromsensor dahinter aus
  und nicht nach einer Messung.

Nichts hiervon war an einem Oszilloskop, und jeder bidirektionale Punkt unten
ist über diesen einen ESC hinaus unbestätigt:

- die Antwortrate von fünf Vierteln der DShot-Rate;
- die Konvention für das führende Bit des Group Code;
- die Turnaround-Verzögerung, und ob 30µs das ist, was ein ESC tatsächlich
  wartet;
- die Einheiten der Extended-Telemetry-Frames für Strom (1A je Zählwert)
  und Temperatur (1°C je Zählwert) sowie die Stress-, Status- und
  Debug-Frames; nur die Spannung (0,25V je Zählwert) ist gegen einen Wert
  gelesen, den der Tester kannte;
- ob ESCs mit anderer Firmware als AM32 Command 13 unter der wiederholten
  Anfrage annehmen: ESCs mit Bluejay- und BLHeli_32-Firmware sind nicht gemessen;
- ob der Hinweis "mindestens 35ms warten" in der Spezifikation zu Command 13
  oder zu Command 12 (Save Settings) gehört. Die Tabelle lässt beide Lesarten
  zu, und der Prüfstand wartet in keinem Fall: auf die zehnte Wiederholung
  einer Anfrage folgt bei der nächsten Fälligkeit das Throttle oder ein weiterer
  Frame mit Throttle null. Das klärt der Text der Spezifikation und keine
  Platine;
- jedes Bit-Timing, gegen die Toleranz eines echten ESC statt gegen die
  Spezifikation;
- die Low-Ruhe eines gestoppten bidirektionalen Pins und das Loslassen 500µs
  bis 1000µs vor dem ersten Frame, und ob ein ESC danach sein Arming
  abschließt;
- die Frame Rate und die Abstände zwischen Frames an einem Pin mit dem
  Fälligkeitsraster.

## Wo der Code liegt

| | |
| --- | --- |
| Frames, Group Code, Prüfsumme, Drehzahl, Sampler | `protocols/dshot/` |
| PPM-Frame-Layout | `protocols/ppm/` |
| Weg, Rolle, Ruhelage, Slew, Arming, Timeout | `shared/outputs/` |
| Welchen PWM-Slice und -Kanal ein GPIO erreicht | `shared/outputs/out_pwm_map.c` |
| PIO-Programme und ihre Treiber für PPM und DShot | `protocols/ppm/rp2350/`, `protocols/dshot/rp2350/` |
| Backend für Hardware-PWM | `firmware/iomcu/src/out_pwm.c` |
| Bindung der Bank an die Pins, Reihenfolge der Bindungen und die Frames | `shared/outputs/out_render.c` |
| Die Pin-Treiber hinter der Bindung | `firmware/iomcu/src/outputs_hw.c` |
