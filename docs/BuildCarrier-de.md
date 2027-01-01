[English](BuildCarrier.md) | **Deutsch**

# Den Carrier aufbauen

Zum ersten Mal? [Die RCbench aufbauen](BuildBench-de.md) zeigt den Weg in 8
Schritten mit Bildern. Diese Seite ist die Referenz mit allen Werten.

Der rbmod-Carrier ist die Leiterplatte unter dem IOmcu
(Input/Output-Mikrocontroller) des Prüfstands. Er verbindet das
Waveshare-Modul RP2350-CAN, einen USB-C-PD-Trigger (Power Delivery), zwei
Buck-Wandler und einen Strommonitor INA3221 und führt 4 Programmierports (J1)
und 4 Servoausgänge (J2) heraus. Diese Seite gilt für Rev 2 (V2) und führt von der
leeren Platine bis zum ersten Link mit dem Panel. Pins, Versorgungen und
Grenzwerte stehen in [Der rbmod-Carrier](Carrier-de.md). Schaltplan, Platine
und Fertigungsdaten liegen in
[hardware/carrier](../hardware/carrier/README.md), dort steht auch, wie man
die Platine bestellt. Eine Platine der Rev 1 (V1) braucht zusätzlich die
[Nacharbeit Rev 1](Carrier-de.md#nacharbeit-rev-1) und CARRIER auf V1 auf
SETUP > LAYOUT ([V1 oder V2](Carrier-de.md#v1-oder-v2)).

![Der bestückte Carrier von oben](../hardware/carrier/images/board-top.png)

## Teile

### Module

| Bezeichnung | Modul | Anzahl | Befestigung |
| --- | --- | --- | --- |
| M1 | Waveshare RP2350-CAN, 21mm x 51mm | 1 | auf 2 Stiftleisten mit 20 Pins, 2,54mm, gelötet |
| M5 | INA3221-Platine von DAOKAI, 3 Kanäle, 38,0mm x 31,8mm, Shunts mit 0,1Ω (R100) | 1 | 1 Stiftleiste mit 8 Pins, 2,54mm, und Litze in den großen Löchern |
| M6 | USB-C-PD-Trigger, 31mm x 20mm, DIP-Schalter mit 3 Stellen | 1 | flach auf dem Carrier, Litze in 2 Löchern |
| M7, M8 | Buck-Wandler Mini560 mit 5V Ausgang, 30mm x 18mm, Eingang 6V bis 20V, Enable-Pad EN | 2 | je 4 Stiftleisten mit 2 Pins, 2,54mm, und ein Draht in EN |

Die Seite [Teile bei Amazon.de](AmazonParts-de.md#das-brauchst-du-für-die-rcbench)
nennt M6, M7, M8, die USB-C-Verlängerung und die XT60-Buchse des Gehäuses
und die JST-PH-Stecker mit dem, was du vor der Bestellung prüfst.

Die einstellbare Versorgung sitzt nicht auf der Platine: Der PD mini, ein
WeAct PD Power Mini V1 Buck, wird mit Leitungen angeschlossen, die in die
Löcher von J6 und J8 gelötet sind. In seinem USB-C-Eingang steckt ein
USB-C-Stecker mit Lötpunkten: ein USB-C-Stecker auf einer kleinen Platine mit 4
Lötpunkten, 1 Stück ([Teile bei Amazon.de](AmazonParts-de.md#das-brauchst-du-für-die-rcbench)).
Welcher seiner Lötpunkte V ist, ist nicht für jede Platine bekannt: Lies den
Aufdruck oder miss nach, und prüfe, dass V und G nicht verbunden sind.

Zum Gehäuse des Prüfstands gehört auch eine USB-C-Verlängerung, von der Buchse
in seiner Wand zum USB-C-Eingang von M6. Nimm eine, die zu USB 3.1 oder 3.2
kompatibel ist. Mit einer anderen Verlängerung arbeiteten USB-C-PD-Ladegeräte
an einem Prüfstand nicht: Sie leitete nicht alle Signale weiter. PD handelt die
Spannung über die Leitung CC (Configuration Channel) des Kabels aus.

### Stecker

| Bezeichnung | Teil | Anzahl |
| --- | --- | --- |
| J1, J2 | gewinkelte Stiftleiste, 3 Reihen mit 4 Pins, 2,54mm | 2 |
| J3, J9 | JST PH, 2 Pins, 2,0mm, stehend, B2B-PH-K | 2 |
| J4, J5, J7 | JST PH, 4 Pins, 2,0mm, stehend, B4B-PH-K | 3 |

### SMD-Teile

Alle 17 SMD-Teile (Surface-Mounted Device, oberflächenmontiert) sitzen auf
der Oberseite. Mit der
[Stückliste und der Bestückungsdatei](../hardware/carrier/README.md#order-the-board)
bestückt sie der Leiterplattenhersteller.

| Bezeichnung | Wert | Bauform | Anzahl | LCSC-Nummer |
| --- | --- | --- | --- | --- |
| C1, C3 | 100nF 25V | 0603 | 2 | C1590 |
| C2 | 47µF 25V | 1210 | 1 | C90142 |
| D1 | Zenerdiode onsemi 1SMB5913BT3G: 3,3V ±5% (3,13V bis 3,47V) bei 113,6mA, 3W bei 75°C Anschlusstemperatur, 550mW bei 25°C Umgebung; der Schaltplan nennt sie `D_Zener 3V` | SMB | 1 | C53169 |
| D2 | Zenerdiode onsemi 1SMB5919BT3G: 5,6V ±5% (5,32V bis 5,88V) bei 66,9mA | SMB | 1 | C70260 |
| R1 bis R8 | 120Ω | 1206 | 8 | C17909 |
| R9 | 4,7kΩ | 1206 | 1 | C137262 |
| R10 | 2,2kΩ | 0402 | 1 | C82680 |
| R11 | 10kΩ | 0402 | 1 | C25744 |
| R12 | 100kΩ | 0402 | 1 | C25741 |

### Nicht bestückt

| Teil | Grund |
| --- | --- |
| Filterkondensator (Elko) 25V 1500µF aus älteren Teilelisten | Er hat keinen Platz auf der Platine. Am Versorgungseingang verhindert er, dass USB-C PD arbeitet. Der Kondensator des Eingangs ist C2 mit 47µF. |
| J6, J8 | Die Platine hat an diesen beiden Stellen keine Stecker. Die Leitungen des PD mini sind in ihre Löcher gelötet. |

## Werkzeug

- Lötkolben und Lötzinn
- Seitenschneider
- Multimeter mit Messbereichen für Widerstand und Gleichspannung
- USB-C-PD-Ladegerät mit mindestens 45W, das 15V bei 3A anbietet
- Computer mit USB-Port für das erste Image des IOmcu

## Wie herum die Module sitzen

Halte den Carrier so, dass J7, J3, J4, J5 und J9 an der oberen Kante liegen.
Die beiden Bilder zeigen dieselbe Lage, von oben und nach links oder rechts
umgedreht. Ein quadratisches Pad ist Pin 1. An J1 und J2 ist das quadratische
Pad (Pin 1) Position 4: Von vorn auf das geschlossene Gehäuse gesehen zählen
die Positionen 1 bis 4 von links nach rechts. Die Bilder nennen jede Reihe nach
Position und GPIO, `J1-4  GPIO 0`.

![Pads und Netze von oben, J1 und J2 nach Position und GPIO](../hardware/carrier/images/pads-top.png)

![Pads und Netze von unten, links und rechts sind vertauscht, J1 und J2 nach Position und GPIO](../hardware/carrier/images/pads-bottom.png)

| Modul | Von oben | Von unten |
| --- | --- | --- |
| M1 | USB-C an der linken Kante, die CAN-Schraubklemme rechts; Pad 1 unten links, Pad 40 oben links | USB-C rechts; Pad 1 unten rechts, Pad 40 oben rechts |
| M7, M8 | die Ausgangspads zu M1, die Eingangspads zu M6; + links, EN rechts | + rechts, EN links |
| M6 | USB-C an der linken Kante, in der Aussparung; GND oben, + unten | USB-C rechts; GND oben, + unten |
| M5 | die 8-polige Reihe links mit VS oben, die 6 Kanallöcher rechts mit CH3 oben | die 8-polige Reihe rechts, die Kanallöcher links |

Jedes Modul liegt mit den Bauteilen nach oben. Die Pads von M1 werden von oben
gezählt: Auf der Lötseite laufen die Nummern spiegelverkehrt.

## Reihenfolge der Arbeit

| Schritt | Arbeit | Grund für diese Stelle |
| --- | --- | --- |
| 1 | SMD-Teile, falls der Leiterplattenhersteller sie nicht bestückt hat. Die Kathodenmarke von D1 und D2 zeigt zur Kante mit J6 und J8. | R10 liegt zwischen J3 und J4; C1 bis C3, R11 und R12 liegen zwischen M6 und M5. |
| 2 | An M5 die Lötbrücke A0 nach GND schließen. | Die Adresse ist dann 0x40, die das Image liest. Im Lieferzustand sind alle vier A0-Brücken offen, und die Adresse wechselt zwischen 0x40 und 0x41. |
| 3 | An M6 die Schutzfolie über dem DIP-Schalter abziehen, falls eine darauf liegt. Den DIP-Schalter auf 15V stellen: S1 aus, S2 aus, S3 ein. Ladegerät anschließen und 15V zwischen VCC und GND des Moduls messen. Ladegerät trennen. | Spannung und Polung sind bekannt, bevor M7 und M8 daran hängen. |
| 4 | M1 mit seinen 2 Stiftleisten | Die JST-PH-Stecker stehen neben der Reihe der Pads 21 bis 40 und sind dem Lötkolben im Weg. |
| 5 | J3, J4, J5, J7, J9 | nach M1, aus demselben Grund |
| 6 | M7 und M8 mit ihren Stiftleisten und EN von M7 | ab hier in beliebiger Reihenfolge |
| 7 | M5: die 8-polige Stiftleiste, dann die Kanallöcher | |
| 8 | M6 | |
| 9 | J1 und J2, die Pins zeigen über die Kante nach außen | |
| 10 | Die Leitungen des PD mini, in die Löcher von J6 und J8 gelötet | |

EN von M7 muss verbunden sein: Dort schaltet GPIO (General-Purpose
Input/Output) 21 die 5V der Programmierports. EN von M8 hat auf dem Carrier kein
Netz; der Wandler liest ein offenes EN als ein. Auch das Loch VPU von M5 hat
kein Netz.

Ein zweiter R100 auf den Shunts von CH1 und CH2 verdoppelt den Messbereich der
Servoschienen auf 3,28A
([Vollausschlag der Schienenkanäle](Carrier-de.md#vollausschlag-der-schienenkanäle)).

## Leitungen

| Verbindung | Leitung |
| --- | --- |
| die Kanallöcher von M5 zum Carrier | Litze, 1mm² bis 1,5mm² |
| + und GND von M6 zum Carrier | Litze, 1mm² bis 1,5mm² |
| J7 zu den 5V des Panels | Silikonlitze mit 22AWG (0,33mm²) genügt; Pin 1 und Pin 2 sind beide +5V, eine zweite Leitung ist also möglich und nicht nötig |

Wenn dir die dünne mitgelieferte 5V-Leitung des Panels nicht genügt: Schneide
sie direkt am Stecker ab, löte Silikonlitze an den Stummel und sichere die
Stelle mit Heißkleber.

### Zum PD mini

| Pad | Signal | Am PD mini |
| --- | --- | --- |
| J6 Pin 1 | +15V | V seines USB-C-Eingangs |
| J6 Pin 2 | TX, GPIO 7 | DM (D-) seines USB-C-Eingangs |
| J6 Pin 3 | RX, GPIO 6 | DP (D+) seines USB-C-Eingangs |
| J6 Pin 4 | GND | GND seines USB-C-Eingangs |
| J8 Pin 1 | VCC_PDMINI | + des Ausgangs |
| J8 Pin 2 | GND | - des Ausgangs |

Auch die XT60-Buchse des Gehäuses ist ein Ausgang: Sie führt den Ausgang des
PD mini, für einen ESC (Electronic Speed Controller, Motorregler) beim
Programmieren oder als kleines Labornetzteil. Sie ist nur ein Ausgang: Stecke
keinen Akku an und speise dort keine Versorgung ein. Ein 4S-LiPo kommt an den
USB-C-Eingang ([Ein 4S-LiPo als Eingang](Carrier-de.md#ein-4s-lipo-als-eingang)).

### Zum Panel

| Carrier | Panel | Zweck |
| --- | --- | --- |
| CAN-Klemme von M1, CANH | H11, Pin H | CAN (Controller Area Network) |
| CAN-Klemme von M1, CANL | H11, Pin L | CAN |
| J7 Pin 1, +5V | H11, Pin 5V | Versorgung des Panels |
| J7 Pin 3, GND | H11, Pin GND | Rückleitung der Versorgung und von CAN |
| J3 Pin 1, HEARTBEAT | P3, IO28 | ohne ihn schaltet der IOmcu nicht ein |
| J3 Pin 2, GND | P3, GND | Rückleitung des Heartbeats |

![Kabelplan: 6 Verbindungen zwischen Panel, Carrier, PD mini, STOP-Taster, XT60-Buchse und USB-C-Buchse, Stift für Stift](img/de/build-cables.png)

Die Klemme von M1 führt CANH, GND, CANL, gezählt von der Seite des Pads 20.
Beide GND-Leitungen sind dasselbe Netz. Eine genügt für die Funktion; die
zweite gibt jedem Kabel seine eigene Rückleitung.

Der Bus braucht 120Ω an beiden Enden, zusammen etwa 60Ω zwischen CANH und CANL:

| Ende | 120Ω |
| --- | --- |
| M1 | der kleine Schalter hinter der CAN-Klemme: Schiebe ihn auf ON. Der Aufdruck ON nennt die Stellung; wie der Schieber dort aussieht, ist nicht bekannt |
| Panel | der Widerstand H5 neben dem Aufdruck CAN, ab Werk eingelötet. Dort ist nichts einzustellen. Eine Brücke an dieser Stelle würde CANH und CANL kurzschließen |

Verbinde H11 Pin für Pin mit J7. H11 führt ab Pin 1 5V, GND, H und L, J7 führt
+5V, +5V, GND und GND. Ein fertiges 4-adriges Kabel, das Pin 1 mit Pin 1
verbindet, legt +5V an GND des Panels. Bevor der Stecker in H11 kommt, schließe
das Ladegerät an und miss +5V zwischen seinen Kontakten 5V und GND. Trenne
danach das Ladegerät.

Der STOP-Taster (Not-Aus) sitzt in der Leitung von J3 Pin 1 zu IO28. Sein
Öffner, die äußeren Fahnen C und NC, führt die Leitung. Die mittlere Fahne NO
bleibt frei. Die Namen der Fahnen stammen aus der Zeichnung des Verkäufers: C
gegen NC misst nahe 0Ω bei gelöstem Taster und offen bei gedrücktem Taster.

J3 und J9 nehmen denselben Stecker mit 2 Kontakten. Das Kabel des Heartbeats
gehört in J3. In J9 verbindet es IO28 des Panels mit GND, denn beide Pins von J9
sind ein Netz.

## Vor dem ersten Einschalten

Trenne alles: kein USB, kein Ladegerät, kein Panel. Stelle das Messgerät auf
Widerstand. Die Messleitungen selbst haben 0,1Ω bis 0,2Ω, ein so kleiner Wert
ist also eine direkte Verbindung.

| Zwischen | Erwartet | Ein anderer Wert bedeutet |
| --- | --- | --- |
| + und GND von M6 | keine direkte Verbindung | Lötbrücke am Netz +15V oder ein Modul falsch herum |
| J7 Pin 1 und Pin 3 | keine direkte Verbindung | Lötbrücke am Netz +5V |
| J7 Pin 1 und Pin 2 | direkt: beide +5V | Pin nicht verlötet |
| J7 Pin 3 und Pin 4 | direkt: beide GND | Pin nicht verlötet |
| J4 Pin 1 (+3,3V) und Pin 4 (GND) | etwa 1,9kΩ, mit vertauschten Messleitungen etwa 500Ω | direkte Verbindung: Lötbrücke am Netz +3,3V |
| J9 Pin 1 und Pin 2 | direkt: ein Netz, der Eingang des Phasenabgriffs | Pin nicht verlötet |
| J8 Pin 1 und VIN1+, VIN2+ von M5 | direkt | die Litze im Loch ist nicht verlötet |
| J8 Pin 1 und VIN3+ von M5 | etwa 225kΩ: Kanal 3 hat eine andere Quelle | direkte Verbindung: Lötbrücke |
| OUT+ von M7 und VIN3+ von M5 | direkt | OUT+ oder VIN3+ ist nicht verlötet |
| das Pad EN auf M7 und GND | 2,2kΩ (R10) oder weniger | höher: EN ist nicht mit dem Carrier verbunden, und die 5V der Programmierports sind dann immer an |

Diese Messungen finden ein Modul M1, das verdreht sitzt oder von der falschen
Seite gezählt ist. Miss vom Stecker zum Pad auf dem Modul.

| Von | Zum Pad von M1 | Erwartet |
| --- | --- | --- |
| J1 Signal, Positionen 1, 2, 3, 4 | 20, 19, 17, 1 | je 120Ω |
| J2 Signal, Positionen 1, 2, 3, 4 | 2, 4, 6, 7 | je 120Ω |
| J3 Pin 1 | 5 | direkt |
| J5 Pin 2, Pin 3 | 22, 21 | direkt |
| J9 Pin 1 | 29 | 4,7kΩ |

### Schrauben für das Gehäuse

Die Tabelle gilt für das Gehäuse des Prüfstands,
[`rcbench_case_body`](../hardware/mechanical/README.md#cases-and-printed-parts-modelscasing).
Ein Gewindeeinsatz ist ein Gewinde aus Messing, das du mit dem Lötkolben in
den Kunststoff einschmilzt.

Das erste Bild zeigt das geöffnete Gehäuse mit jeder Platine beschriftet. Das
zweite zeigt alle Teile des Prüfstands auseinandergezogen.

![Das geöffnete Gehäuse des Prüfstands: das Panel umgeklappt, der Carrier mit USB-C-Platine, zwei Spannungswandlern, RP2350-CAN und INA3221, der PD mini, der STOP-Taster, die XT60-Buchse und der Platz der USB-C-Buchse, jedes mit einer Beschriftung](img/de/gehaeuse-offen.png)

![Alle Teile des Prüfstands auseinandergezogen: Panel, Platinen, Carrier, PD mini, STOP-Taster, Gehäuse, XT60-Buchse und der Platz der USB-C-Buchse, jedes mit einer Beschriftung](img/de/gehaeuse-teile.png)

| Teil | Schraube | Länge | Anzahl | Gewindeeinsatz |
| --- | --- | --- | --- | --- |
| Carrier, auf seinen 6 Pfosten | M3, Senkkopf oder Linsenkopf | 6mm | 6 | 6 × M3, 4,0mm lang, in Löchern von 4,0mm × 5,0mm; auf jedem Pfosten unter dem Carrier eine isolierende M3-Scheibe, 7,0mm × 0,5mm |
| XT60-Buchse, von außen | M3, Senkkopf | 6mm oder 8mm | 2 | 2 × M3, 4,0mm lang, in Löchern von 4,0mm × 5,0mm |
| Panel, von hinten | M2,5, Senkkopf | 16mm | 4 | keiner: Das Gewinde ist im Panel |
| PD mini, von hinten | die 4 Schrauben, die am PD mini dabei sind; als Ersatz M2, Senkkopf, Kopf höchstens 3,6mm | Ersatz: 4mm, höchstens 5mm | 4 | keiner: Das Gewinde ist im PD mini |
| USB-C-Buchse | M3, Senkkopf | 6mm | 2 | keiner: Das Gewinde ist in der Buchse |

Die Buchse ist das Ende der USB-C-Verlängerung. Stecke das Ladegerät vor dem
endgültigen Einbau in die Buchse und miss 15V an M6, wie unter
[Erstes Einschalten](#erstes-einschalten).

Zwei Sorten Schrauben genügen: 10 Senkkopfschrauben M3 × 6mm und 4
Senkkopfschrauben M2,5 × 16mm ([Einkaufsliste mit Reserve](AmazonParts-de.md#schrauben-der-einkaufszettel)).

Nimm keine längeren Schrauben. Eine Linsenkopfschraube M3 × 8mm im Carrier stößt
auf den Gehäuseboden darunter. Eine Senkkopfschraube M3 × 8mm endet mit der
Scheibe rechnerisch etwa 0,5mm über dem Boden: Dreh sie von Hand ein und hör auf,
wenn sie blockiert, bevor sie klemmt. Eine Schraube M2,5 × 20mm stößt an das Panel.

Die isolierenden Scheiben halten Metall von einer Leiterbahn fern. Auf der
Unterseite des Carriers beginnt die 5V-Leiterbahn der Programmierports
(VCC_PROGPORT) 2,0mm neben der Mitte des Lochs zwischen J1 und J2, 75mm von der
linken und 23mm von der oberen Kante. Der Gewindeeinsatz aus Metall darunter
würde bis unter sie reichen. Alle 6 Pfosten bekommen eine Scheibe, damit der
Carrier eben liegt.

Sieh dir dieses Loch an, bevor du den Carrier einschraubst. Miss bei
eingesetzter Schraube von der Schraube zu den +-Pins von J1 und zu GND: Beide
müssen offen sein.

Das [von dschmibee bearbeitete Gehäuse](https://subtilitas.github.io/rcbench/contributions/de/#rcbench-case-dschmibee)
nimmt dieselben Schrauben, ohne Gewindeeinsätze und ohne Scheiben: Seine 8
Löcher für den Carrier und die XT60-Buchse sind 2,5mm weit, und du schneidest
die M3-Gewinde in den Kunststoff. Nimm einen M3-Gewindeschneider. Eine
M3-Schraube, in die 3 Nuten mit schneidenden Kanten längs geschliffen sind,
schneidet sie auch. Schneide in PLA (Polylactid) sehr langsam und kühle bei
Bedarf mit Isopropanol oder Spiritus.

### Das Panel einsetzen

![Das Panel schräg über dem Gehäuse: 1 Schalter ON OFF abschneiden, 2 die lange Seite mit den Flachbandkabeln in die Vertiefung an der Wand mit dem STOP-Taster, 3 die andere Seite absenken und hineindrücken](img/de/build-panel-in.png)

1. Stelle den kleinen Schalter ON OFF an der Rückseite des Panels auf ON und
   schneide ihn mit einem Seitenschneider ab. Sonst stößt er um etwa 1,3mm an
   die Wand des Gehäuses.
2. Halte das Panel schräg, etwa 30 Grad. Setze zuerst die lange Seite mit den
   Flachbandkabeln und den beiden 12-poligen Steckern in die Vertiefung im
   Rand. Sie liegt an der Wand mit dem STOP-Taster, gegenüber der XT60-Buchse.
3. Senke die andere Seite ab und drücke sie hinein.
4. Befestige das Panel von hinten mit den 4 Schrauben M2,5 × 16mm.

## Das erste Image

Lade das Image, bevor der Carrier seine 15V bekommt. VBUS der USB-Buchse des
Moduls und das Netz +5V mit J7 sind ein Netz. Trenne deshalb vorher M6 und das
Panel.

1. Entpacke `rcbench-iomcu-rbmod-vX.Y.Z.zip` aus dem
   [Release](https://github.com/subtilitas/rcbench/releases).
2. Verbinde die USB-Buchse von M1 mit dem Computer und stecke das Kabel ganz
   ein. Halte BOOT (BOOTSEL), drücke RESET und lass es los, lass BOOT los. Das
   Modul zeigt das Laufwerk `RP2350`.
3. Kopiere `rcbench-iomcu-rbmod-install.uf2` auf das Laufwerk. Das Laufwerk
   verschwindet: Das Modul startet sein Image.
4. Die USB-Konsole schreibt alle 3s `rcbench-iomcu: running from slot A`.
5. Trenne das USB-Kabel.

`rcbench-iomcu` ohne `rbmod` ist das Image für ein von Hand verdrahtetes Modul.
Seine Pins sind nicht die des Carriers. Das Image des Panels und der Flasher im
Browser stehen in [Erster Lauf](FirstRun-de.md#aus-den-release-assets).

## Erstes Einschalten

Benutze ein USB-C-PD-Ladegerät mit mindestens 45W, das 15V bei 3A anbietet, an der
USB-C-Buchse von M6. Panel, Servos und PD mini bleiben getrennt. Miss gegen GND:

| Punkt | Erwartet | Ein anderer Wert bedeutet |
| --- | --- | --- |
| + von M6 | 15V | 5V: Der DIP-Schalter steht nicht auf 15V, oder die Quelle bietet keine 15V an |
| J7 Pin 1 | 5V | 0V: M8 hat keinen Eingang oder ist nicht verlötet. Deutlich neben 5V: M8 ist kein 5V-Wandler; schließe das Panel nicht an |
| J4 Pin 1, J5 Pin 1 | 3,3V | 0V: M1 hat keine 5V, oder sein Pad 36 ist nicht verlötet |
| J1, die +-Pins | 0V | 5V: EN von M7 ist offen |
| J2, die +-Pins | 0V | eine Spannung: Lötbrücke; ohne den PD mini haben die Servoschienen keine Quelle |
| Pad 31 von M1 (GPIO 26) | 1,36V | 0,45V: Der Eingang liegt auf 5V |

Trenne danach das Ladegerät, schließe Panel und PD mini an, miss etwa 60Ω
zwischen CANH und CANL und schließe das Ladegerät wieder an. 120Ω bedeuten, dass
ein Abschluss fehlt.

## Was der Bildschirm zeigen muss

1. Der Startbildschirm zeigt `VERBINDUNG  OK  CAN 1Mbit/s` und führt zum Menü.
2. SETUP hat die Kachel LAYOUT, `STECKER UND PINS`. Sie gibt es nur mit dem
   Image des Carriers.
3. SETUP > SENSORS zeigt `0x40 bestückt` EIN, ohne Tasten zum Ändern.
4. SUPPLY > OPTIONEN > PD MINI zeigt TX an GPIO 7 und RX an GPIO 6. Stelle PD
   mini auf EIN und die Baudrate auf AUTO, dann SPEICHERN. Die Kopfzeile von
   SUPPLY zeigt `ONLINE`. Nach einem Start ist der Ausgang AUS.

![LAYOUT](img/de/layout-rbmod.png)

Ein Servostecker kommt mit der Signalleitung nach oben in J1 und J2, + in der
Mitte und GND unten. Die Positionen zählen 1 bis 4 von links nach rechts.

## Fehler und Abhilfe

| Symptom | Ursache | Abhilfe |
| --- | --- | --- |
| `KEIN IOMCU` am Panel | keine Versorgung, kein Image, oder die CAN-Leitungen erreichen M1 nicht | Lies die USB-Konsole von M1. Keine Zeilen: Image erneut laden. `requests served` bei 0: CANH, CANL und GND prüfen. `CAN did not answer on SPI`: Der CAN-Controller auf dem Modul antwortet nicht ([Den Link in Betrieb nehmen](Bringup-de.md#iomcu)) |
| `Geht nicht an: IOmcu ohne Heartbeat` | die Leitung von J3 Pin 1 zu IO28 ist offen oder ein STOP-Taster darin | Leitung und Taster prüfen |
| Keine Kachel LAYOUT, Pins lassen sich ändern, PD mini TX und RX zeigen -1 | es läuft das Image für ein von Hand verdrahtetes Modul | `SITZT DAS MODUL AUF DEM RBMOD-CARRIER?` mit JA beantworten, oder `rcbench-iomcu-rbmod-install.uf2` laden ([Das generische Image auf dem Carrier](Carrier-de.md#das-generische-image-auf-dem-carrier)) |
| `EINGANG 5.1V: BENÖTIGT 15V`, oder ein Servo an J1 antwortet nicht auf VERBINDEN | der Carrier bekommt 5V | DIP-Schalter von M6 auf 15V, eine Quelle mit 15V ([Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)). Stecke die Quelle direkt in M6: Kommen die 15V dann, nimm eine Verlängerung, die zu USB 3.1 oder 3.2 kompatibel ist |
| Der PD mini bleibt offline | PD mini steht ab Werk auf AUS, oder TX und RX sind vertauscht | EIN, Baud AUTO, SPEICHERN; J6 Pin 2 und Pin 3 prüfen |
| `INA3221 antwortet nicht unter 0x40, eines unter 0x41. Stelle diese Adresse auf SENSORS ein.` | die Lötbrücke A0 von M5 ist offen | A0 nach GND schließen |
| Etwa 225kΩ zwischen VCC PD und VIN3+ | so vorgesehen: Kanal 3 misst den Ausgang von M7 | keine; miss VIN3+ gegen OUT+ von M7 |
| Etwa 1,9kΩ zwischen +3,3V und GND | so vorgesehen | keine |
| 5V an J1, während PROG 5V AUS ist | EN von M7 ist offen | EN verlöten; 2,2kΩ oder weniger nach GND messen |
| Signale von J1 oder J2 am falschen Pad | M1 verdreht oder seine Pads von der Lötseite gezählt | mit den Bildern oben vergleichen; Pad 1 ist das quadratische |
| Keine 15V von einer Quelle, die sie anbietet | der Elko mit 1500µF sitzt am Eingang | ausbauen |
| J1-n liegt nicht an Position n von J1 von links | ein Image `v0.24.2-rc2` oder älter zählt von rechts, eines 0.24.0 oder älter nummeriert die Ports anders ([Die Stecker J1 und J2](Carrier-de.md#die-stecker-j1-und-j2)); oder CARRIER auf SETUP > LAYOUT nennt die andere Version, V1 oder V2 | aktualisieren; die Version der Platine auf SETUP > LAYOUT wählen |

## Lizenz

Diese Seite und die Bilder der Platine stehen unter CC BY-NC-SA 4.0 (Creative
Commons Namensnennung - Nicht kommerziell - Weitergabe unter gleichen
Bedingungen 4.0 International), Copyright 2026 Julian Wingert, wie alles in
`hardware/`. Bedingungen: [hardware/LICENSE](../hardware/LICENSE).
