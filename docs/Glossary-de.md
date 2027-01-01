# Die Begriffe der RCbench

<sub>[English](Glossary.md) · **Deutsch**</sub>

![Die RCbench von vorn: XT60-Buchse, USB-C-Buchse für das Steckernetzteil, Servo-Port (J2) mit einem angesteckten Servo, Programmierport (J1) und oben das Panel, auf dem du tippst](img/de/start-bench.png)

RCbench ist ein Prüfstand für die Elektronik in RC-Modellen. Hier steht jedes
Wort, dem du am Anfang begegnest, mit einem Satz erklärt. Vorkenntnisse in
Elektronik brauchst du dafür nicht. Bilder zu vielen Wörtern stehen
[weiter unten](#genauer).

## Das Gerät und seine Anschlüsse

| Wort | Was es ist |
| --- | --- |
| **Panel** | Der Bildschirm mit 7 Zoll, auf dem du tippst. |
| **Servo-Port (J2)** | Der linke der beiden Anschlüsse für Servos: Hier bewegst und prüfst du ein Servo, die Spannung stellst du ein. |
| **Programmierport (J1)** | Der rechte der beiden Anschlüsse für Servos: Hier änderst du die Einstellungen im Servo, immer mit 5V. |
| **Platz** | Eine der 4 Stellen für einen Stecker an jedem Port, gezählt von links: J2-1 ist der erste Platz am Servo-Port. |
| **USB-C-Buchse** | Hier kommt das Steckernetzteil hinein, das die RCbench mit 15V versorgt. |
| **XT60-Buchse** | Ein Ausgang mit derselben Spannung wie der Servo-Port; stecke hier nie einen Akku an. |
| **STOP-Taster** | Der rote Taster am Gehäuse, der alle Ausgänge sofort abschaltet, auch wenn das Panel nicht reagiert. |

## Ein- und ausschalten

| Wort | Was es bedeutet |
| --- | --- |
| **SICHER** | An der RCbench ist alles aus: kein Signal für Servo und Motor, und das eingebaute Netzteil gibt keine Spannung aus. |
| **SIGNAL AUS** | Servo und Motor bekommen kein Signal, aber etwas anderes ist vielleicht noch an, zum Beispiel das Netzteil. |
| **SERVO EIN**, **MOTOR EIN** | Die grüne Taste, die du 2 Sekunden hältst, damit sich Servo oder Motor bewegen können. Dieselben Worte stehen danach rot oben auf dem Panel. |
| **SIGNAL EIN** | Servo und Motor bekommen beide ihr Signal und können sich jederzeit bewegen. |
| **SERVO AUS**, **MOTOR AUS** | Die Taste, die Servo oder Motor mit einem Tippen ausschaltet. |
| **STOP** | Die rote Taste oben rechts, die alles sofort abschaltet; danach hältst du sie 2 Sekunden, um weiterzumachen. |

Frühere deutsche Versionen und das englische Panel zeigen andere Wörter:

| Ältere Version oder Englisch | Deutsches Panel |
| --- | --- |
| **ARM** | SERVO EIN oder MOTOR EIN |
| **DISARM** | SERVO AUS oder MOTOR AUS |
| **ARMED** | SERVO EIN, MOTOR EIN oder SIGNAL EIN |
| **SAFE** | SICHER, wenn alles aus ist, sonst SIGNAL AUS |

## Strom, Spannung, Signal

| Wort | Was es ist |
| --- | --- |
| **Spannung**, in Volt (V) | Der Druck, der den Strom antreibt; sie muss zu deinem Servo passen. |
| **Strom**, in Ampere (A) | Das, was wirklich fließt; je schwerer es das Servo hat, desto mehr. |
| **Leistung**, in Watt (W) | Spannung mal Strom. |
| **Impuls** (Signal) | Das kurze Zeichen auf dem orangen, gelben oder weißen Kabel, das dem Servo sagt, wohin es fahren soll. |
| **µs** (Mikrosekunde) | Eine Millionstelsekunde; so wird die Länge eines Impulses angegeben, 1500µs ist meist die Mitte. |
| **HV-Servo** | Ein Servo für höhere Spannung, zum Beispiel 7,4V oder 8,4V. |

## Die Kacheln der Startseite

| Kachel | Was du dort machst |
| --- | --- |
| **SERVO** | Servos bewegen, prüfen und einstellen. |
| **MOTOR & ESC** | Einen Motor mit seinem Motorregler laufen lassen und den Regler einstellen. |
| **SUPPLY** | Das eingebaute Netzteil einstellen und einschalten. |
| **RECEIVER** | Sehen, was ein Empfänger ausgibt. |
| **BALANCE** | Einen Propeller auswuchten, mit einem Zusatzgerät. |
| **LOGS** | Aufgezeichnete Messungen von der SD-Speicherkarte ansehen. |
| **SETUP** | Die RCbench einstellen: Sprache, Anschlüsse, WLAN. |

## Auf der Seite SERVO

| Wort | Was es ist |
| --- | --- |
| **LIVE** | Das Servo von Hand über das Panel bewegen. |
| **SWEEP** | Das Servo fährt von allein hin und her. |
| **TEST** | Das Servo wird von allein mit mehreren Spannungen geprüft. |
| **LIMIT RUN** | Die RCbench sucht, wo ein eingebautes Servo anstößt. |
| **RUDER** | Zeigt, wie weit ein Ruder ausschlägt, mit einem Zusatzgerät. |
| **RUDER AUTO** | Stellt den gewünschten Ausschlag im Servo ein, mit einem Zusatzgerät. |
| **MODELL** | Alle Servos eines Modells nacheinander einstellen. |
| **KST**, **HITEC** | Die Einstellungen in einem Servo dieser Hersteller auslesen und ändern; KST gilt auch für Chaservo. |
| **PORT** | Zeigt, welcher Anschluss gerade arbeitet; tippe darauf, um einen anderen zu wählen. |
| **SET V** | Die Spannung, die das Servo bekommt. |
| **SET A** | Der höchste Strom, den das Servo bekommt. |
| **BEREIT** | Die Liste, die zeigt, was vor dem Einschalten noch fehlt. |
| **NULLPUNKT** | Die Stellung, von der aus der Winkel gemessen wird. |
| **TEMPO** | Wie schnell das Servo fährt. |
| **ZENTRIEREN** | Fährt das Servo in die Mitte. |
| **VERBINDEN** | Baut auf KST und HITEC die Verbindung zum Servo auf: 2 Sekunden halten. |

## Weitere Wörter auf dem Panel

| Wort | Was es bedeutet |
| --- | --- |
| **OPTIONEN** | Öffnet die Einstellungen der Seite, auf der du bist. |
| **SPEICHERN** | Behält deine Änderung auch nach dem Ausschalten. |
| **OUTPUTS** | Die Seite in SETUP, auf der du angibst, was an welchem Platz steckt. |
| **SERVO PWM** | Das übliche Signal für Servos; das wählst du auf OUTPUTS für dein Servo. |
| **PD MINI** | Das eingebaute Netzteil, das die Spannung für den Servo-Port macht. |
| **PROG 5V** | Die festen 5V am Programmierport. |
| **SIMULIERT** | Hier rechnet das Panel mit Beispielwerten, weil ein Teil fehlt oder ausgeschaltet ist. |
| **KEIN IOMCU** | Das Panel erreicht den zweiten Rechner im Gehäuse nicht. |
| **Modul** | Ein kleines Zusatzgerät, das ohne Kabel mit dem Panel verbunden ist. |

## Was du bei PROTOKOLL wählst

Auf SETUP > OUTPUTS gibst du an, was an einem Platz steckt. Für ein normales
Servo ist es immer SERVO PWM. Die anderen brauchst du erst später:

| Eintrag | Wofür |
| --- | --- |
| **SERVO PWM** | Ein normales Servo. In Ruhe steht es in der Mitte. |
| **MOTOR PWM** | Ein Motorregler mit dem üblichen Signal. In Ruhe steht das Gas auf 0. |
| **DSHOT300**, **DSHOT600** | Ein Motorregler, der das digitale Signal DShot versteht. Die Zahl ist die Geschwindigkeit des Signals. |
| **DSHOT300 BIDIR**, **DSHOT600 BIDIR** | Wie DSHOT, der Regler meldet dabei die Drehzahl zurück. |
| **PPM** | 8 Kanäle nacheinander über ein einziges Kabel, für ein Gerät, das PPM liest. |
| **S.BUS**, **S.BUS FAST** | Bis zu 8 Servos mit S.BUS an einem einzigen Platz. |
| **AUS** | Nur ansehen, was an welchem Platz angemeldet ist. |

SERVO PWM und MOTOR PWM senden denselben kurzen Impuls, 50-mal in der Sekunde. Seine
Länge bedeutet für ein Servo etwas anderes als für einen Motorregler:

| Länge des Impulses | Servo | Motorregler |
| --- | --- | --- |
| 1000µs | fährt an das eine Ende | Gas 0 |
| 1500µs | fährt in die Mitte | Halbgas |
| 2000µs | fährt an das andere Ende | Vollgas |

Beim Einschalten sendet SERVO PWM 1500µs und MOTOR PWM 1000µs. **Wähle nie SERVO PWM
für einen Motorregler:** Er bekommt sonst beim Einschalten Halbgas.

Was zusammen geht:

- Jeder der 4 Plätze von J2 bekommt seinen eigenen Eintrag, zum Beispiel J2-1 ein
  Servo und J2-2 einen Motorregler.
- J2-3 und J2-4 sind ein Paar: SERVO PWM auf dem einen und MOTOR PWM auf dem
  anderen geht nicht. Das Panel sagt es dir dann.
- PPM und S.BUS brauchen alle 8 Kanäle der RCbench. Die anderen Plätze von J2
  bleiben dann ohne eigenes Signal.

## Genauer

Ab hier stehen die Teile und die Fachwörter mit Bild. Welche Wörter die Texte
des Projekts benutzen, englisch und deutsch nebeneinander, steht in
[Sprache der Oberfläche](Language-de.md#glossar).

## Die Teile

Das Bild zeigt das geöffnete Gehäuse der RCbench mit jeder Platine beschriftet.

![Das geöffnete Gehäuse der RCbench: das Panel umgeklappt, der Carrier mit seinen Platinen, der PD mini, der STOP-Taster, die XT60-Buchse und der Platz der USB-C-Buchse, jedes mit einer Beschriftung](img/de/gehaeuse-offen.png)

### Panel

Das Panel ist der Touchscreen mit 7 Zoll, an dem du die RCbench bedienst.
In ihm steckt ein kleiner Rechner.

![Das Menü auf dem Panel, die erste Seite seiner Hilfe ist offen](img/de/help-overview.png)

### IOmcu

Der IOmcu (Input/Output-Mikrocontroller) ist der zweite kleine Rechner, die
Hände der RCbench. Er erzeugt die Signale für Servos und Motoren, liest
die Sensoren und schaltet die Ausgänge ab, wenn das Panel ausfällt. Er ist
eine Platine mit dem Namen RP2350-CAN.

![Die Platine RP2350-CAN von oben](../configurator/public/pictures/08-rp2350-can-b-thumb.webp)

### Carrier

Der Carrier ist eine Trägerplatine, auf die du die Module lötest. Er ersetzt
die meisten einzelnen Drähte und ist der empfohlene Weg zur RCbench: [Den
Carrier aufbauen](BuildCarrier-de.md).

![Der Carrier mit seinen Modulen von oben](../hardware/carrier/images/board-top.png)

### ESC, der Motorregler

ESC (Electronic Speed Controller) ist das englische Wort für Motorregler. Er
sitzt zwischen Akku und Motor und bestimmt, wie schnell der Motor dreht.

### Servohorn

Das Servohorn ist der kleine Hebel oben auf dem Servo; manche sagen
Servohebel oder Servoarm. Der Hebel am Ruder ist ein anderes Teil.

### PD mini

Der PD mini ist ein kleines Netzteil, das die RCbench selbst einstellt: 1
bis 20V und bis 3A. Ihn versorgt ein Steckernetzteil mit USB-C PD
(Power Delivery). Damit fordert ein Gerät vom Netzteil eine höhere Spannung
an. Sein Ausgang bleibt 0,7V unter der Eingangsspannung. Bei der von Hand
verdrahteten RCbench reichen die 20V nur mit einem Steckernetzteil,
das 20V anbietet. Auf dem Carrier speisen 15V den PD mini: Dort sind es 1 bis etwa
14V.

![Der PD mini mit seinem Display und der grünen Schraubklemme](../configurator/public/pictures/02-pd-mini-thumb.webp)

### Modul

Ein Modul ist ein kleines Gerät mit eigener Versorgung, das abseits der
RCbench misst und seine Werte an das Panel funkt. Ein Winkelmodul zum
Beispiel klemmt am Ruder. Auf dem Panel steht für ein Modul auch NODE.

![Das 1.69-Modul in seinem Gehäuse mit Klammer](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

## Messen

### INA228

Die Erweiterungsplatine INA228 misst Spannung und Strom, wie ein Multimeter
ohne Anzeige. An der RCbench misst sie, was der Motorregler zieht. Ihren Namen
hat sie von dem Chip, der darauf sitzt. Für einen Motor ist das
Leistungsmodul der bessere Weg: Es hat auch einen INA228, funkt die Werte
und hält den hohen Strom des Motors, zum Beispiel 100A, von der RCbench fern.

![Eine Platine mit INA228 und zwei gelben XT90-Steckern](../configurator/public/pictures/15-current-sensor-top-thumb.webp)

### INA3221

Die Erweiterungsplatine INA3221 misst auch Spannung und Strom, aber auf 3
Kanälen zugleich. An der RCbench misst sie die Servos. Auf dem Carrier ist sie
schon dabei.

![Die INA3221-Platine mit ihren 3 Kanälen](../configurator/public/pictures/16-ina3221-front-thumb.webp)

### Shunt

Ein Shunt ist ein sehr kleiner Widerstand in der Stromleitung. Je mehr Strom
fließt, desto mehr Spannung fällt an ihm ab. Daraus berechnet die
Erweiterungsplatine den Strom.

### AS5600

Die Erweiterungsplatine AS5600 ist ein Sensor für Winkel. Sie liest einen
Magneten, der sich mit dem Servo dreht, und erkennt so, wie weit sich das
Servo gedreht hat.

![Die AS5600-Platine neben einer Stiftleiste](../configurator/public/pictures/10-as5600-b-thumb.webp)

### LIMIT RUN

Der LIMIT RUN sucht, wie weit sich ein eingebautes Servo bewegen kann. Er
fährt langsam nach außen und erkennt am Strom, wo das Servo blockiert.

## Sicher bedienen

### SICHER und SIGNAL AUS

SICHER heißt: An der RCbench ist alles aus. Kein Servo und kein Motor bekommt
ein Signal, und das eingebaute Netzteil gibt keine Spannung aus. Ein Akku, den
du direkt an den Motorregler steckst, zählt nicht dazu: Er bleibt an. Das Panel
zeigt das Wort oben an. Ist nur das Signal aus und das Netzteil vielleicht noch
an, steht dort SIGNAL AUS.

![Das Panel bei SICHER, mit der Erklärung des Wortes](img/de/band-safe.png)

### SERVO EIN und MOTOR EIN

SERVO EIN und MOTOR EIN sind die Tasten, mit denen du Servo oder Motor
einschaltest: Du hältst sie 2s. Danach steht SERVO EIN oder MOTOR EIN oben auf
dem Panel: Servo oder Motor können sich bewegen. SERVO AUS und MOTOR AUS
schalten mit einem Tippen wieder aus.

![Das Panel bei MOTOR EIN, mit der roten Taste MOTOR AUS](img/de/band-armed.png)

### STOP

STOP ist die rote Taste oben rechts am Panel. Ein Druck schaltet sofort alle
Ausgänge der RCbench ab. Ein Akku, der am Motorregler steckt, bleibt
angeschlossen.

![Das Panel nach einem Druck auf STOP](img/de/band-stop.png)

### Not-Aus

Der Not-Aus ist ein echter Taster neben dem Bildschirm. Er wirkt wie STOP
und braucht den Bildschirm nicht.

![Der rote Not-Aus-Taster](../configurator/public/pictures/11-estop-front-thumb.webp)

### Heartbeat

Der Heartbeat (Herzschlag) ist ein regelmäßiges Signal vom Panel an den
IOmcu über eine eigene Leitung. Bleibt es aus, schaltet der IOmcu seine
Ausgänge ab.

## Signale und Verbindungen

### PWM

PWM (Pulsweitenmodulation) ist das übliche Signal für Servos. Die Länge
eines kurzen Impulses sagt dem Servo, wohin es fahren soll: 1500µs ist bei
den meisten Servos die Mitte.

### DShot

DShot ist ein digitales Signal für Motorregler. Es überträgt das Gas als
Zahl, nicht als Länge eines Impulses.

### PPM

PPM (Pulspositionsmodulation) schickt mehrere Kanäle nacheinander über eine
einzige Leitung. Die RCbench sendet 8.

### I2C

I2C (Inter-Integrated Circuit) ist die Art, wie die Sensoren mit dem IOmcu
reden: 2 Datenleitungen, SDA und SCL, dazu Plus und Minus.

### CAN

CAN (Controller Area Network) ist die Verbindung zwischen Panel und IOmcu.
Sie hat 3 Leitungen: CAN H, CAN L und GND (Masse).

### GPIO

Ein GPIO (General-Purpose Input/Output) ist ein Kontakt des Chips im IOmcu,
den die Firmware als Eingang oder Ausgang nutzen kann. Die Zahl dahinter,
wie bei GPIO 3, sagt, welcher es ist.

### Pad und Port

Ein Pad ist eine Metallfläche auf einer Platine, an die du einen Draht
lötest. Ein Port ist ein Anschluss für ein Servo oder einen Motorregler.

## Die Software

### Firmware

Firmware ist die Software in einem Gerät. Panel und IOmcu haben jeweils ihre
eigene.

### Flash und flashen

Flash ist der Speicher, der seinen Inhalt auch ohne Strom behält. Eine
Platine flashen heißt, die Firmware hineinzuschreiben. Beim ersten Mal
brauchst du dafür ein USB-Kabel und den
[Web-Flasher](https://subtilitas.github.io/rcbench/flash/), eine Seite im
Browser. Danach holt sich das Panel neue Firmware über WLAN und gibt dem
IOmcu seinen Teil weiter.

### Release

Ein Release ist eine fertige Version der Firmware mit einer Nummer, zum
Beispiel 0.24.0.
