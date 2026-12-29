# Die Begriffe des RCbench

<sub>[English](Glossary.md) · **Deutsch**</sub>

RCbench ist ein Prüfstand für die Elektronik in Modellflugzeugen. Diese Seite
erklärt die Wörter, denen du beim Aufbauen und Benutzen des RCbench zuerst
begegnest. Vorkenntnisse in Elektronik brauchst du dafür nicht. Welche Wörter die Texte des Projekts benutzen, englisch und deutsch
nebeneinander, steht in [Sprache der Oberfläche](Language-de.md#glossar).

## Die Teile

Das Bild zeigt das geöffnete Gehäuse des RCbench mit jeder Platine beschriftet.

![Das geöffnete Gehäuse des RCbench: das Panel umgeklappt, der Carrier mit seinen Platinen, der PD mini, der STOP-Taster, die XT60-Buchse und der Platz der USB-C-Buchse, jedes mit einer Beschriftung](img/de/gehaeuse-offen.png)

### Panel

Das Panel ist der Touchscreen mit 7 Zoll, an dem du den RCbench bedienst.
In ihm steckt ein kleiner Rechner.

![Das Menü auf dem Panel, die erste Seite seiner Hilfe ist offen](img/de/help-overview.png)

### IOmcu

Der IOmcu (Input/Output-Mikrocontroller) ist der zweite kleine Rechner, die
Hände des RCbench. Er erzeugt die Signale für Servos und Motoren, liest
die Sensoren und schaltet die Ausgänge ab, wenn das Panel ausfällt. Er ist
eine Platine mit dem Namen RP2350-CAN.

![Die Platine RP2350-CAN von oben](../configurator/public/pictures/08-rp2350-can-b-thumb.webp)

### Carrier

Der Carrier ist eine Trägerplatine, auf die du die Module lötest. Er ersetzt
die meisten einzelnen Drähte und ist der empfohlene Weg zum RCbench: [Den
Carrier aufbauen](BuildCarrier-de.md).

![Der Carrier mit seinen Modulen von oben](../hardware/carrier/images/board-top.png)

### ESC, der Motorregler

ESC (Electronic Speed Controller) ist das englische Wort für Motorregler. Er
sitzt zwischen Akku und Motor und bestimmt, wie schnell der Motor dreht.

### Servohorn

Das Servohorn ist der kleine Hebel oben auf dem Servo; manche sagen
Servohebel oder Servoarm. Der Hebel am Ruder ist ein anderes Teil.

### PD mini

Der PD mini ist ein kleines Netzteil, das der RCbench selbst einstellt: 1
bis 20V und bis 3A. Seinen Strom bekommt er von einem USB-C-Ladegerät mit PD
(Power Delivery). Damit fordert ein Gerät vom Ladegerät eine höhere Spannung
an. Sein Ausgang bleibt 0,7V unter der Eingangsspannung. Beim von Hand
verdrahteten RCbench reichen die 20V nur mit einem Ladegerät, das 20V
anbietet. Auf dem Carrier speisen 15V den PD mini: Dort sind es 1 bis etwa
14V.

![Der PD mini mit seinem Display und der grünen Schraubklemme](../configurator/public/pictures/02-pd-mini-thumb.webp)

### Modul

Ein Modul ist ein kleines Gerät mit eigener Versorgung, das abseits des
RCbench misst und seine Werte an das Panel funkt. Ein Winkelmodul zum
Beispiel klemmt am Ruder. Auf dem Panel steht für ein Modul auch NODE.

![Das 1.69-Modul in seinem Gehäuse mit Klammer](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

## Messen

### INA228

Die Erweiterungsplatine INA228 misst Spannung und Strom, wie ein Multimeter
ohne Anzeige. Am RCbench misst sie, was der Motorregler zieht. Ihren Namen
hat sie von dem Chip, der darauf sitzt. Für einen Motor ist das
Leistungsmodul der bessere Weg: Es hat auch einen INA228, funkt die Werte
und hält den hohen Strom des Motors, zum Beispiel 100A, vom RCbench fern.

![Eine Platine mit INA228 und zwei gelben XT90-Steckern](../configurator/public/pictures/15-current-sensor-top-thumb.webp)

### INA3221

Die Erweiterungsplatine INA3221 misst auch Spannung und Strom, aber auf 3
Kanälen zugleich. Am RCbench misst sie die Servos. Auf dem Carrier ist sie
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

### SAFE

SAFE ist der Ruhezustand des RCbench: Kein Servo und kein Motor bekommt
ein Signal. Das Panel zeigt das Wort oben an.

![Das Panel bei SAFE, mit der Erklärung des Wortes](img/de/band-safe.png)

### ARM und ARMED

ARM ist die Taste, mit der du den RCbench einschaltest: Du hältst sie 2s.
Danach ist er ARMED: Servo oder Motor können sich bewegen.

![Das Panel bei ARMED, mit der roten Taste DISARM](img/de/band-armed.png)

### STOP

STOP ist die rote Taste oben rechts am Panel. Ein Druck schaltet sofort alle
Ausgänge des RCbench ab. Ein Akku, der am Motorregler steckt, bleibt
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
einzige Leitung. Der RCbench sendet 8.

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
