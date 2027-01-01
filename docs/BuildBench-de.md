[English](BuildBench.md) | **Deutsch**

# Die RCbench aufbauen

In 8 Schritten vom Paket mit den Teilen zur fertigen RCbench. Jeder Schritt
beginnt mit einem Bild. Die Anleitung gilt für den Carrier V2. Alle
Einzelheiten zum Nachschlagen stehen auf der Seite
[Den Carrier aufbauen](BuildCarrier-de.md).

**Tipp:** Du kannst die RCbench schon vor dem Aufbau ausprobieren,
[im Browser](https://subtilitas.github.io/rcbench/panel-sim/) und ohne Teile.

1. [Welche Teile brauche ich?](#1-welche-teile-brauche-ich)
2. [Vorbereiten, bevor du lötest](#2-vorbereiten-bevor-du-lötest)
3. [Den Carrier löten](#3-den-carrier-löten)
4. [Durchgangsprüfung mit dem Multimeter](#4-durchgangsprüfung-mit-dem-multimeter-bevor-spannung-angelegt-wird)
5. [Software aufspielen](#5-software-aufspielen)
6. [Spannung messen, auf dem Tisch](#6-spannung-messen-auf-dem-tisch)
7. [Kabel anschließen und Probelauf](#7-kabel-anschließen-und-probelauf)
8. [Alles ins Gehäuse einbauen](#8-alles-ins-gehäuse-einbauen)

## 1. Welche Teile brauche ich?

![Tabelle aller Teile mit Bild, Anzahl, Zweck und Bezugsquelle, darunter Kleinteile und Werkzeug](img/de/build-parts.png)

Die Angebote, die geprüft sind und passen, sind auf der Seite
[Teile bei Amazon.de](AmazonParts-de.md) direkt verlinkt. Anzeige: Der Autor des
Projekts bekommt eine Provision, für dich bleibt der Preis gleich.

Einzelheiten: [Teile](BuildCarrier-de.md#teile),
[Werkzeug](BuildCarrier-de.md#werkzeug)

## 2. Vorbereiten, bevor du lötest

![Der RP2350-CAN mit dem kleinen Schalter hinter der grünen Klemme, daneben vergrößert: Ein Pfeil zeigt in Richtung ON](img/de/build-switch-can.png)

![Die USB-C-Platine mit dem DIP-Schalter, daneben vergrößert: Schieber 1 und 2 stehen bei den Zahlen, Schieber 3 bei ON](img/de/build-switch-15v.png)

1. **INA3221:** Mit einem Tropfen Lötzinn die zwei Punkte "A0" und "GND"
   verbinden.
2. **RP2350-CAN:** Schutzfolie vom kleinen Schalter hinter der grünen Klemme
   abziehen, falls eine darauf klebt. Dann den Schieber bis zum Anschlag auf ON
   schieben.
3. **USB-C-Platine:** Schutzfolie vom DIP-Schalter abziehen, falls eine darauf
   klebt. Dann 15V einstellen: 1 aus, 2 aus, 3 ein.
4. **USB-C-Platine prüfen:** Steckernetzteil in die 230V-Steckdose, dann sein
   USB-C-Kabel in die USB-C-Platine stecken. Zwischen GND und VCC müssen 15V
   anliegen. USB-C-Kabel wieder abziehen.
5. **Panel:** Den kleinen Schalter mit der Aufschrift ON OFF auf ON stellen und
   dann mit einem guten Seitenschneider abschneiden. Er bleibt so dauerhaft
   eingeschaltet und stört nicht beim Einbau.

Einzelheiten: [Reihenfolge der Arbeit](BuildCarrier-de.md#reihenfolge-der-arbeit)

## 3. Den Carrier löten

![Der fertig gelötete Carrier, jede Platine und jeder Anschluss mit einer Beschriftung](img/de/build-carrier.png)

Die winzigen Teile sind schon drauf, wenn du den Carrier bestückt bestellst. Du
lötest nur noch die Platinen und Stecker, am besten in dieser Reihenfolge:

1. RP2350-CAN einlöten, danach die weißen Stecker daneben. Andersherum kommst
   du mit dem Lötkolben nicht hin.
2. Die beiden Spannungswandler einlöten, bei beiden auch den Anschluss EN.
3. INA3221 und USB-C-Platine einlöten.
4. Die Anschlüsse J1 und J2 einlöten, Stifte nach außen.

Einzelheiten:
[Wie herum die Module sitzen](BuildCarrier-de.md#wie-herum-die-module-sitzen),
[Reihenfolge der Arbeit](BuildCarrier-de.md#reihenfolge-der-arbeit),
[Leitungen](BuildCarrier-de.md#leitungen)

## 4. Durchgangsprüfung mit dem Multimeter, bevor Spannung angelegt wird

![Der Carrier von oben mit 5 Messstellen: an 3 darf es nicht dauerhaft piepen, an 2 muss es piepen, daneben der Stecker J7 vergrößert](img/de/build-continuity.png)

Am Carrier steckt nichts: kein Steckernetzteil, kein USB-Kabel zum PC, kein
Panel. Stelle das Multimeter auf Durchgang, das ist die Stellung mit dem
Piepton.

**Hier darf es nicht dauerhaft piepen:**

1. USB-C-Platine: +15V und GND
2. Stecker J7: Stift 1 und Stift 3
3. Stecker J4: +3.3V und GND

Ein kurzer Piepser am Anfang ist normal, da lädt sich nur ein Kondensator auf.
Halte die Messspitzen ein paar Sekunden dran. Nur wenn es weiter piept, ist es
ein Kurzschluss.

**Hier muss es piepen:**

4. Stecker J7: Stift 1 und 2, dann Stift 3 und 4
5. PD-mini-Anschluss (VCC) und das Loch PDMINI am INA3221

Einzelheiten:
[Vor dem ersten Einschalten](BuildCarrier-de.md#vor-dem-ersten-einschalten)

## 5. Software aufspielen

Du installierst nichts am PC und programmierst nichts. Das Steckernetzteil
steckt nicht. Hier kommt die Spannung vom PC.

1. Am PC die [Flash-Seite der RCbench](https://subtilitas.github.io/rcbench/flash/)
   öffnen, mit Chrome oder Edge.
2. ![Die Rückseite des Panels, ein USB-C-Kabel geht von einer der beiden Buchsen zum PC](img/de/build-usb-panel.png)

   Das Panel mit einem USB-Kabel an den PC stecken. Beide Buchsen gehen.
3. "Panel installieren oder aktualisieren" anklicken, dann VERBINDEN.
4. Der Browser öffnet ein kleines Fenster. Dort die Platine anklicken und
   bestätigen.
5. SCHREIBEN anklicken und warten, bis "Fertig" da steht. Kabel so lange
   stecken lassen.
6. ![Der Carrier mit dem USB-C-Kabel im RP2350-CAN und nicht in der lila USB-C-Platine, daneben vergrößert: 1 Kabel einstecken, 2 BOOT halten, 3 RESET drücken, 4 BOOT loslassen](img/de/build-usb-can.png)

   Das USB-Kabel vom PC ganz in den RP2350-CAN stecken. Dann BOOT halten, kurz
   RESET drücken und BOOT loslassen.
7. "IOmcu installieren" anklicken, dann "IOmcu auf dem rbmod-Carrier". Danach
   wieder VERBINDEN, Platine anklicken, SCHREIBEN.
8. Steht "Fertig" da, beide USB-Kabel abziehen.

Einzelheiten: [Das erste Image](BuildCarrier-de.md#das-erste-image),
[Erster Lauf: Schnellstart](FirstRun-de.md#schnellstart)

## 6. Spannung messen, auf dem Tisch

![Der Carrier von oben mit 5 Messstellen: 15V an der USB-C-Platine, 5V an J7, 3,3V an J4, 0V an J2 und J1](img/de/build-voltage.png)

Prüfe mit dem Multimeter, ob die korrekte Versorgungsspannung der Platinen
vorhanden ist. Lege den Carrier auf eine Unterlage, die nicht leitet, zum
Beispiel Holz oder Pappe. Unter der Platine darf nichts aus Metall liegen.
Panel, Servos und PD mini sind noch nicht angeschlossen, nur das
Steckernetzteil: erst in die 230V-Steckdose, dann das USB-C-Kabel in die
USB-C-Platine.

**Hier muss Spannung anliegen:**

1. USB-C-Platine, +15V: **15V**
2. Stecker J7, Stift 1: **5V**
3. Stecker J4, Stift 1: **3,3V**

**Hier darf keine Spannung anliegen:**

4. Servo-Port (J2), mittlere Reihe: **0V**
5. Programmierport (J1), mittlere Reihe: **0V**

Stimmt alles: USB-C-Kabel abziehen.

Einzelheiten: [Erstes Einschalten](BuildCarrier-de.md#erstes-einschalten)

## 7. Kabel anschließen und Probelauf

![Kabelplan: 6 Verbindungen zwischen Panel, Carrier, PD mini, STOP-Taster, XT60-Buchse und USB-C-Buchse, Stift für Stift](img/de/build-cables.png)

Das Steckernetzteil steckt nicht. Schließe alles nach dem Kabelplan an, noch
ohne Gehäuse und wieder auf der nicht leitenden Unterlage. Die Kabel vom PD
mini lötest du an J6 und J8 an.

1. **Panel:** Datenleitung und Versorgungsspannung. Schließe Ader für Ader an:
   Ein fertiges 4-adriges Kabel passt nicht eins zu eins auf J7. Bevor der
   Stecker ins Panel kommt, das Steckernetzteil kurz anstecken: Am Stecker
   müssen zwischen 5V und GND +5V anliegen. Dann wieder abziehen.
2. **Sicherheitsleitung:** vom Panel durch den STOP-Taster zum Carrier. Der
   STOP-Taster (Not-Aus) ist ein Öffner: Gedrückt unterbricht er die Leitung.
   Nimm die beiden äußeren Fahnen, C und NC.
3. **PD mini, Eingang:** 15V vom Carrier und zwei Datenleitungen. Welcher
   Lötpunkt am USB-C-Stecker V ist, steht nicht fest: Lies den Aufdruck oder
   miss nach.
4. **PD mini, Ausgang:** zurück zum Carrier, für J2
5. **XT60-Buchse:** am selben Ausgang des PD mini. Sie ist nur ein Ausgang,
   stecke nie einen Akku an.
6. **USB-C-Buchse:** fertiges Verlängerungskabel zur USB-C-Platine

**Prüfen, ohne Spannung:** zwischen den Leitungen L und H etwa 60Ω. Bei 120Ω
steht der Schalter am RP2350-CAN nicht auf ON. Am Panel gibt es dafür nichts
einzustellen: Sein Widerstand ist fest eingelötet.

**Probelauf:** Stecke das USB-C-Kabel vom Steckernetzteil in die USB-C-Buchse
am Verlängerungskabel. Das Panel startet und zeigt das Menü. Miss an der
USB-C-Platine noch einmal die 15V, damit ist auch das Verlängerungskabel
geprüft.

**Tipp:** Die Bedienung des Panels übst du
[im Browser](https://subtilitas.github.io/rcbench/panel-sim/): Dort kann nichts kaputtgehen.

**Danach:** Ziehe das USB-C-Kabel wieder heraus. Erst dann baust du alles ins
Gehäuse ein.

Einzelheiten: [Zum Panel](BuildCarrier-de.md#zum-panel),
[Zum PD mini](BuildCarrier-de.md#zum-pd-mini),
[Fehler und Abhilfe](BuildCarrier-de.md#fehler-und-abhilfe)

## 8. Alles ins Gehäuse einbauen

![Alle Teile der RCbench auseinandergezogen: Panel, Platinen, Carrier, PD mini, STOP-Taster, Gehäuse, XT60-Buchse und der Platz der USB-C-Buchse, jedes mit einer Beschriftung](img/de/gehaeuse-teile.png)

1. Die 8 Gewindeeinsätze mit dem Lötkolben ins Gehäuse einschmelzen.
2. STOP-Taster, XT60-Buchse und USB-C-Buchse von außen einsetzen und
   festschrauben.
3. PD mini mit der Rückseite nach oben einlegen und von außen mit den
   4 Schrauben befestigen, die am PD mini dabei sind.
4. Unter den Carrier an jede der 6 Stellen eine isolierende Scheibe legen, dann
   mit 6 Schrauben M3x6 festschrauben. Keine längeren nehmen.
5. Alle Kabel wieder anstecken, wie im Kabelplan. Eine microSD-Karte in den
   Schlitz TF Card auf der Rückseite des Panels stecken
   ([Bild](FirstLogs-de.md#anschließen)): Im fertigen Gehäuse ist er verdeckt. Die
   Karte speichert deine Messungen.
6. ![Das Panel schräg über dem Gehäuse: 1 Schalter ON OFF abschneiden, 2 die lange Seite mit den Flachbandkabeln in die Vertiefung an der Wand mit dem STOP-Taster, 3 die andere Seite absenken und hineindrücken](img/de/build-panel-in.png)

   Das Panel einsetzen. Sein kleiner Schalter ON OFF ist seit
   [Schritt 2](#2-vorbereiten-bevor-du-lötest) ab. Halte das Panel schräg, etwa
   30 Grad. Setze zuerst die lange Seite mit den Flachbandkabeln in die
   Vertiefung im Rand, an der Wand mit dem STOP-Taster. An dieser Seite sitzen
   auch die zwei langen weißen Stecker. Senke dann die andere Seite ab und
   drücke sie hinein.
7. Das Panel von hinten mit 4 Schrauben M2,5x16 befestigen.

Einzelheiten:
[Schrauben für das Gehäuse](BuildCarrier-de.md#schrauben-für-das-gehäuse),
[Das Panel einsetzen](BuildCarrier-de.md#das-panel-einsetzen)

## Wie geht es weiter?

Die RCbench ist aufgebaut. Weiter geht es mit [dem ersten Start](FirstRun-de.md):
einschalten und das Panel auf Deutsch stellen. Danach kommt [das erste
Servo](FirstServo-de.md). Klappt etwas nicht:
[Probleme und Lösungen](Problems-de.md).

Wer nachmessen will, findet jede Prüfung auf der Seite
[Der erste Start](FirstRun-de.md#genauer).

## Unterwegs mit der RCbench

Ohne Steckdose versorgst du die RCbench mit einer Powerbank. Sie muss über USB-C
15V liefern (USB-C PD), für die volle Leistung 15V bei 3A. Beides steht im
Aufdruck. Stecke sie an die USB-C-Buchse der RCbench, genau wie das
Steckernetzteil.

Mit einem passenden Kabel geht auch ein LiPo-Akku mit 4 Zellen:
[Ein 4S-LiPo als Eingang](Carrier-de.md#ein-4s-lipo-als-eingang).

## Lizenz

Diese Seite und ihre Bilder stehen unter CC BY-NC-SA 4.0 (Creative Commons
Namensnennung - Nicht kommerziell - Weitergabe unter gleichen Bedingungen 4.0
International), Copyright 2026 Julian Wingert, wie alles in `hardware/`.
Bedingungen: [hardware/LICENSE](../hardware/LICENSE).
