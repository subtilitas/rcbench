# Auswuchten

<sub>[English](Balance.md) · **Deutsch**</sub>

Zum ersten Mal hier? [Propeller auswuchten](FirstBalance-de.md) zeigt jeden
Schritt mit Bildern, für einen Propeller mit zwei Blättern.

![BALANCE, Reiter PRÜFGESTELL: der Sensor sitzt am Motorträger, der zweite Sensor schaut auf einen Strich an der Motorglocke](img/de/balance-rig.png)

BALANCE hilft dir, einen Propeller oder Impeller auszuwuchten. Das Panel sagt
dir, an welche Stelle ein Ausgleichsgewicht gehört und wie schwer es sein muss.
Danach läuft der Motor ruhiger.

## Was du brauchst

- **Das Auswuchtmodul.** Das ist ein kleines Zusatzgerät: ein Sensor am Kabel und
  ein Kasten mit eigenem Akku ([Die Module](Nodes-de.md)). Ohne das Modul zeigt
  die Seite nur Beispielwerte und das Wort SIMULIERT.
- **Einen fest montierten Motor,** der auf MOTOR & ESC schon läuft
  ([Motor & ESC](Screens-bench-de.md#motor--esc)).
- **Ein Testgewicht von 0,50g,** zum Beispiel ein Stück Klebeband, auf einer
  Feinwaage abgewogen.
- **Einen Lackstift** für einen Strich auf der Motorglocke.

## Einmal mit dem Panel verbinden

1. Drücke am Modul RESET. Seine Leuchte blinkt blau: Es wartet auf das Panel.
   Öffne am Panel im Menü SETUP > WIRELESS. Tippe links auf AUSWUCHTMODUL.
2. Stelle Auswuchtmodul mit `>` auf EIN. Warte, bis links nicht länger BLUETOOTH
   STARTET steht.
3. Tippe auf Modul suchen und warte 10s.
4. Tippe auf dein Modul, dann auf BINDEN.
5. Tippe oben links auf SEARCH, dann auf SPEICHERN. In der linken Liste steht BERICHTET.

## Die Sensoren anbringen

1. Schraube den Vibrationssensor fest an den Motorträger, so nah am Motor wie
   möglich. Schaumstoff oder weiches Klebeband dämpft und verfälscht die Messung.
2. Mach einen Strich auf die Motorglocke, in einer Linie mit Blatt 1. Hell auf
   dunkler Glocke, dunkel auf heller Glocke.
3. Richte den zweiten Sensor auf diesen Strich. So weiß das Panel, wo Blatt 1
   gerade ist.

An einem fertigen Modell sitzt der Sensor auf dem Motorspant:
[Sensorplatzierung am fertigen Modell](#sensorplatzierung-am-fertigen-modell).

## Das erste Auswuchten

![WUCHTEN auf MOTOR & ESC: oben der nächste Schritt in Grün, darunter REFERENZ und TEST 0°](img/de/motor-balance-step1.png)

Stell dich nie neben den laufenden Propeller, immer dahinter. Bevor du den
Propeller anfasst: auf MOTOR AUS tippen, warten, bis er steht, Akku des
Motorreglers abziehen.

1. Öffne im Menü MOTOR & ESC, bleib auf LIVE und tippe auf WUCHTEN.
2. Wähle PROPELLER oder EDF (Impeller), die Zahl der Blätter und 2 LÄUFE.
3. Halte MOTOR EIN 2s. Gib so viel Gas, dass der Motor gleichmäßig läuft,
   und merk dir den Wert.
4. Tippe auf REFERENZ und warte 2s. Tippe dann auf MOTOR AUS.
5. Klebe das Testgewicht auf Blatt 1.
6. Halte MOTOR EIN 2s, zieh das Gas bis zur orangen Marke auf dem Balken GAS und
   tippe auf TEST 0°. Die Marke ist das Gas von REFERENZ, und mehr bekommt der
   Motor nicht, auch wenn der Balken weiter steht. Warte 2s und tippe auf MOTOR
   AUS.
7. Die Zeile oben sagt das Ergebnis, zum Beispiel `FERTIG: TESTMASSE AB, 0.35g
   HINZU ZWISCHEN 1 UND 2`. Nimm das Testgewicht ab und klebe das
   Ausgleichsgewicht an diese Stelle.
8. Zur Kontrolle: Tippe auf LÖSCHEN und miss noch einmal ab Schritt 3.

Die grüne Taste ist immer die, die als Nächstes dran ist.

## Extras

- **Ohne den zweiten Sensor:** Wähle 4 LÄUFE. Dann klebst du das Testgewicht
  nacheinander an drei Stellen. Bei zwei Blättern geht auch
  [3 LÄUFE](#drei-läufe-ohne-index).
- **Ein anderes Testgewicht:** Stelle sein Gewicht unter SETUP > WIRELESS >
  AUSWUCHTMODUL > Testmasse ein.
- **Die Kachel BALANCE im Menü** zeigt dieselbe Stelle groß am Propeller und zwei
  Bilder zum Anbringen der Sensoren.

## Genauer

Ein Auswuchtergebnis besteht aus einem Betrag und einem Winkel. Das
Verfahren nutzt einen Vibrationssensor und optional einen Indexsensor mit
einem Impuls pro Umdrehung. Zwei Platzierungsfehler verfälschen das Ergebnis,
ohne dass die Anzeige darauf hinweist: Eine nachgiebige Befestigung filtert
die vom Vibrationssensor erfasste Lagerbewegung. Eine Indexmarke auf einem
Blatt liefert einen Impuls pro Blatt statt eines Impulses pro Umdrehung.

## Den Bildschirm einrichten

![Der Rotor und wohin die Masse kommt](img/de/balance.png)

Stelle die Blattzahl (2 bis 12) und den Rotortyp ein. Die Seite rechnet den
gemessenen Winkel zusätzlich in eine Blattangabe um („zwischen Blatt zwei und
drei“).

`-` und `+` ändern die Blattzahl sofort beim Aufsetzen des Fingers. Ein
Tipp auf die Zahl öffnet das Tastenfeld über beiden Karten: 1008 x 428px,
mit Tasten von 242 x 72px und einer Unterkante 4px über dem Alarmband. OK
übernimmt Werte von 2 bis 12. Bei jeder anderen Zahl bleibt das Tastenfeld
offen und zeigt den gültigen Bereich in der Warnfarbe. ABBRECHEN, OK ohne
Eingabe, das Home-Feld und ein Reiter schließen es ohne Änderung.

![Das Tastenfeld der Blattzahl](img/de/balance-keypad.png)

Bei Auswuchtmodul AUS oder ohne gebundenes Modul sind die Anzeigewerte (Vibration 0,42g,
Winkel 265°, zuzufügende Masse 0,35g) feste Werte und keine Messung. Die
Kennzeichnung SIMULIERT und der Text „Nicht gemessen.“ stehen darunter im
selben Statusfeld wie im Menü. Nur der Reiter WUCHTEN trägt diese
Kennzeichnung. Mit verbundenem Modul zeigt der Reiter dessen Messwerte
([Messen mit dem Auswuchtmodul](#messen-mit-dem-auswuchtmodul)).

Bei einem Impeller wird die Korrektur als Winkel auf der Nabe angegeben, weil
eine Blattspitze im Kanal nicht erreichbar ist:

![Ein fünfblättriger Impeller](img/de/balance-edf.png)

Ab 7 Blättern sind die Blätter schmaler gezeichnet (16px an der Wurzel,
10px an der Spitze statt 24px und 16px), so bleiben auch 12 in der Mitte
getrennt:

![Ein Impeller mit 11 Blättern](img/de/balance-edf11.png)

Blattzahl und Rotortyp werden nicht gespeichert: Nach jedem Einschalten
beginnt das Panel mit 2 Blättern und einem Propeller.

## Sensorplatzierung am Prüfstand

![Wohin die Sensoren am Prüfstand kommen](img/de/balance-rig.png)

- Die Indexmarke gehört auf die Motorglocke, nicht auf einen Spinner. Die
  Glocke dreht mit der Welle, ist starr, ist bei jedem Propeller vorhanden und
  lässt sich von unten beobachten, wo nichts die Sichtlinie des Sensors
  kreuzt. Ein Sensor, der von vorn auf einen Spinner zielt, blickt durch die
  Propellerebene und zählt Blätter.
- Die Marke ist ein Stiftstrich, kein Reflexband. Alles, was auf die Glocke
  geklebt wird, ist Masse auf dem Teil, das ausgewuchtet wird. Ein dunkler
  Strich auf heller Glocke und ein heller Strich (ein Lackstift) auf
  dunkler Glocke funktionieren beide mit dem Auswuchtmodul.
- Den Strich in Linie mit Blatt 1 ziehen. Der Bildschirm zählt Blätter und
  Winkel ab der Marke.
- Winkel zählen ab der Marke in der Reihenfolge, in der die Punkte den
  Indexsensor passieren, also gegen die Drehrichtung.
- Der Vibrationssensor gehört auf ein starres Teil, so nah am Lager wie
  möglich. Eine nachgiebige Befestigung ist ein Tiefpassfilter.

## Sensorplatzierung am fertigen Modell

![Wohin die Sensoren am Modell kommen](img/de/balance-aircraft.png)

- Der Beschleunigungssensor gehört flach auf den Motorspant, nicht auf die
  Motorhaube. Die Haube ist eine Verkleidung, oft gummigelagert, und bewegt
  sich gegenüber dem Motorträger.
- Ein flach montierter Dreiachssensor hat zwei Achsen in der Spantebene, quer
  zur Welle. Verwende eine dieser beiden Achsen; die dritte bleibt unberücksichtigt.
- Die Indexmarke gehört auf die Glocke. Ein Spinner wird für den Transport
  abgenommen und in einem anderen Winkel wieder aufgesetzt, was die
  Phasenreferenz der vorherigen Auswuchtung ungültig macht.
- Zurre das Flugzeug fest. Ein frei stehendes Modell wirkt wie eine Feder
  in Reihe mit der Messung.

## Sensorauswahl

Ohne Indeximpuls gibt es keine Phasenreferenz, und gewuchtet wird nach der
Vier-Lauf-Methode: ein Grundlauf, danach eine Probemasse bei 0°, 120° und
240°. Bei zwei Blättern genügen drei Läufe
([Drei Läufe ohne Index](#drei-läufe-ohne-index)). Die Methode misst keine Phase, eine konstante Sensorverzögerung wirkt
sich also nicht aus. Sie braucht Bandbreite: bei 10.000rpm (revolutions per
minute, Umdrehungen pro Minute) liegt die Grundfrequenz bei 167Hz, die eine
IMU (Inertial Measurement Unit, Trägheitssensor), die fusionierte Lagedaten
mit 100Hz liefert, nicht auflösen kann. Nimm einen analogen Sensor (Piezo oder
analoger Beschleunigungssensor), den ein ADC (Analog-Digital-Wandler)
abtastet. Das Auswuchtmodul trägt einen Beschleunigungssensor ADXL335 oder
ADXL337 und tastet ihn mit seinem eigenen ADC ab.

Mit Indeximpuls halbiert sich die Zahl der Läufe, und nur die Schwankung der
Sensorverzögerung zählt; ein konstanter Anteil kürzt sich heraus, weil der
Probelauf die ganze Kette mitmisst. Ein analoger Sensor hat etwa 15µs
Verzögerung, unter 1° bei 10.000rpm. Der ADXL des Auswuchtmoduls mit seinen
4,7nF-Filterkondensatoren hat etwa 150µs, 9° bei 10.000rpm, bei einer
Drehzahl konstant. Eine fusionierte IMU hat etwa 5ms
Verzögerung, weder konstant noch spezifiziert, das sind 300° bei 10.000rpm.

## Was die Messung braucht

Die Messung benötigt einen Beschleunigungssensor und optional einen
Indexsensor. Das Auswuchtmodul trägt beide ([Die Sensormodule](Nodes-de.md),
"Das Auswuchtmodul"): eine Achse eines ADXL335 oder ADXL337 und ein Modul
TCRT5000 an einem ESP32-C6, an eigener Zelle, mit einem Bericht über
Bluetooth LE alle 250ms. Ein Bericht enthält die Drehzahl, die Amplitude von
1x in mg und ihre Phase ab dem Index, die Amplituden von 2x und der
Blattfrequenz, den Effektivwert, eine Güte und Flags. Ohne Index nimmt das
Modul die Drehzahl über seine Characteristic CONTROL und meldet nur die
Amplitude.

## Messen mit dem Auswuchtmodul

Das Auswuchtmodul misst nur. Es steuert keinen Ausgang, sein Verlust bei MOTOR
EIN ist kein Fehler, und seine Tasten gehen auch bei MOTOR EIN.

1. SETUP > WIRELESS > AUSWUCHTMODUL: Auswuchtmodul EIN, dann Modul suchen (10s,
   nur bei SERVO und MOTOR AUS: sonst wird die Suche abgelehnt, und das
   Einschalten beendet eine laufende). Modul suchen öffnet SEARCH
   ([Bildschirme](Screens-setup-de.md#wireless-search)), das die gefundenen
   Module, `rcbench-bal-XXXX`, am Ende der Suche listet; Gebundenes Modul öffnet
   es mit der letzten Liste. Tippen auf ein Modul und BINDEN binden ihn und
   behalten ihn über einen Neustart. Modulakku zeigt die Zelle aus den
   STATUS-Paketen, die das Modul neben seinen Berichten sendet.
2. Blattzahl und Rotorart auf BALANCE oder auf MOTOR & ESC > WUCHTEN
   einstellen; beide Bildschirme zeigen dieselbe Zahl und denselben Rotor.
   Das Panel schreibt die Blattzahl an das Modul (BLADES, am Modul 1 bis
   12).
3. Testmasse (0.01g bis 20.00g, Vorgabe 0.50g) auf die Masse setzen, die
   für die Testläufe aufgeklebt wird. Eine nach den Läufen geänderte
   Testmasse löst die Läufe mit der neuen Masse neu und schreibt eine neue
   CSV-Zeile.
4. Auf MOTOR & ESC > WUCHTEN nennt die Schrittzeile die nächste Handlung,
   und die zu drückende Taste ist grün
   ([Bildschirme](Screens-bench-de.md#wuchten-die-läufe-des-auswuchtmoduls)).
   2 LÄUFE (braucht die Indexmarke) oder 4 LÄUFE wählen. Den Motor mit festem Gas laufen lassen. REFERENZ drücken: das
   Panel mittelt die nächsten 8 Berichte, 2s. Anhalten, die Testmasse auf
   Linie mit Blatt 1 aufkleben, mit gleichem Gas laufen lassen und TEST 0°
   drücken. Bei 4 LÄUFE für die letzten zwei Läufe die Masse auf 120° und
   240° ab Blatt 1 setzen, gegen die Drehrichtung.
5. Die Schrittzeile zeigt
   `FERTIG: TESTMASSE AB, 0.35g HINZU ZWISCHEN 1 UND 2`, und das Panel
   schreibt eine Zeile in `BENCH/BALANCE/BALANCE.CSV`. Die Zeile darunter sagt, was aus
   der Zeile wurde: `Zeile wartet auf die Karte`, `Geschrieben:
   BENCH/BALANCE/BALANCE.CSV` oder `NICHT geschrieben: Prüfe die Karte`;
   `SCHWACH 12% Wirkung: geschrieben` trägt dasselbe bei einem schwachen
   Ergebnis. BALANCE zeigt dasselbe HINZUFÜGEN und WO und markiert die
   Stelle am Rotor.

![BALANCE mit verbundenem Auswuchtmodul](img/de/balance-node.png)

Der Reiter WUCHTEN mit verbundenem Modul:

| Zeile | Zeigt |
| --- | --- |
| VIBRATION | den Betrag der 1x-Komponente in g (mg des Berichts / 1000); ADC-Zählwerte bei einem Piezo; `--` ohne gezählte Umdrehung |
| WINKEL | die Phase der 1x-Komponente ab der Indexmarke, gegen die Drehrichtung; `--` ohne Index |
| DREHZAHL | die Drehzahl des Berichts; `--` ohne gezählte Umdrehung |
| SIGNAL | das Gütewort, unten |
| HINZUFÜGEN, WO | die Korrektur der Läufe, `--` bevor alle Läufe aufgenommen sind |

Ein Bericht, der älter als 1000ms ist (4 Berichtsperioden), zeigt in jedem
Messwert `--`, nie einen alten Wert. Eine abgerissene Verbindung bei
Auswuchtmodul EIN und gebundenem Modul zeigt dasselbe `--` und behält
HINZUFÜGEN und WO der aufgenommenen Läufe, auf BALANCE und auf
MOTOR & ESC > WUCHTEN. Das Modell und SIMULIERT erscheinen nur bei
Auswuchtmodul AUS oder ohne gebundenes Modul.

Ein neuer Bericht zeichnet auf dem Reiter WUCHTEN die vier Werte der
Messzeilen neu und sonst nichts; eine neue Korrektur oder ein Modul, das
kommt oder geht, zeichnet den Bildschirm neu. Die Reiter PRÜFGESTELL und
FLUGMODELL übernehmen nichts vom Modul.

Das Gütewort ist das erste zutreffende, von oben nach unten:

| Wort | Wann |
| --- | --- |
| `SENSORPEGEL` | der Gleichanteil des Beschleunigungssensors liegt außerhalb seines Fensters (`RCNODE_BF_DC_OK` gelöscht): kein Sensor oder ein Verdrahtungsfehler |
| `ÜBERSTEUERT` | ein ADC-Wert am Ende seines Bereichs |
| `DREHZAHLBEREICH` | No-Index-Modus: die geschriebene Drehzahl ergibt eine Umdrehung außerhalb des Bereichs |
| `INDEX VERLOREN` | die längste Umdrehung verging ohne Indexflanke |
| `DREHZAHL NÖTIG` | keine Drehzahl geschrieben, und zwei Spitzen sind die Harmonische der jeweils anderen (`RCNODE_BF_AMBIG`, [das ADXL345-Modul](Nodes-adxl345-de.md#aktuelle-einschränkungen)): Drehzahl eintippen oder vom ESC nehmen |
| `KEIN INDEX` | No-Index-Modus ohne gezählte Umdrehung |
| `KEINE UMDREHUNG` | keine Umdrehung gezählt |
| `EINSCHWINGEN` | weniger als 2 Umdrehungen hinter der Güte |
| `KEIN WINKEL` | No-Index-Modus: der Betrag gilt, der Winkel nicht |
| `GUT n%` | Güte 90% oder mehr |
| `MITTEL n%` | 70% bis 89% |
| `SCHLECHT n%` | unter 70% |

**Ohne Index.** Nach 2 Berichten in Folge ohne Indexflanke schreibt das
Panel höchstens alle 250ms die Drehzahl des Prüfstands an das Modul (RPM),
aus der Telemetrie des ESC oder vom Phasenabgriff, und wieder 0 mit dem
ersten Bericht mit Flanke. Ein simulierter Prüfstand liefert keine
Drehzahl. Die Vier-Lauf-Methode braucht nur die Beträge und geht in diesem
Modus; die Zwei-Lauf-Methode lehnt einen Bericht ohne Index ab.

**Ein Lauf bricht sofort ab** bei 1000ms ohne Bericht, einem Bericht, den
das Modul als unbrauchbar kennzeichnet, einem Bericht ohne Index (zwei
Läufe) oder einer Drehzahl mehr als 5% neben dem ersten Bericht des Laufs.
Die unbrauchbaren Berichte, in der Reihenfolge, in der das Wort gewählt
wird:

| Wort | Der Bericht |
| --- | --- |
| `SENSORFEHLER` | der Gleichanteil des Beschleunigungssensors außerhalb seines Fensters: kein Sensor oder ein Verdrahtungsfehler |
| `ÜBERSTEUERT` | ein ADC-Wert am Ende seines Bereichs |
| `DREHZAHLBEREICH` | No-Index-Modus: die geschriebene Drehzahl ergibt eine Umdrehung außerhalb des Bereichs |
| `INDEXFEHLER` | die längste Umdrehung verging ohne Indexflanke, oder eine Flanke wurde verworfen |
| `MODUS GEÄNDERT` | der Indexmodus oder die Blattzahl änderte sich im Bericht |
| `KEINE UMDREHUNG` | keine Umdrehung gezählt |

Ein Bericht, dessen Güte noch nicht eingeschwungen ist oder dessen
Blattfrequenz nicht gilt, zählt weiter: Betrag und Phase der
1x-Komponente gelten. Ein Testlauf bricht auch ab,
wenn seine mittlere Drehzahl mehr als 5% von der des Referenzlaufs
abweicht (`ANDERE DREHZAHL`): der Löser nimmt nur Läufe einer Drehzahl.
Ein vor der Referenz aufgenommener Testlauf wird an ihr gemessen, sobald
sie fertig ist, und eine neu aufgenommene Referenz lässt jeden Testlauf
abbrechen, der mehr als 5% von ihrer Drehzahl abweicht. Seine Taste zeigt den Grund;
erneut drücken.

**Die Läufe gehören zu einem Modul und einem Rotor.** LÖSCHEN leert alle
Läufe, und ebenso jede dieser Änderungen, mit HINZUFÜGEN und WO: eine
andere Methode (2 LÄUFE, 3 LÄUFE oder 4 LÄUFE), BLÄTTER, PROPELLER oder EDF,
Auswuchtmodul AUS oder EIN, ein Modul mit anderer Adresse gebunden und
ein Neustart des Moduls. Einen Neustart des Moduls erkennt das Panel bei
jedem Verbindungsaufbau: die Uhr des Moduls in INFO liegt mehr als 2s
neben dem Stand, den die Uhr des letzten Berichts und die seither
vergangene Zeit des Panels ergeben. Ein Update des Moduls auf UPDATES,
das installiert, startet es mit seinem neuen Image neu, und die
Verbindung, die zurückkommt, erkennt diesen Neustart, seine Läufe leeren
sich also; ein Update, das ohne Installation endet, startet nichts neu und
behält sie, da das Halten des Updates Auswuchtmodul EIN lässt. Ein
Neustart des Panels beginnt ohne Läufe. Eine abgerissene Verbindung und ein erneutes Verbinden desselben
Moduls behalten die Läufe, und ein Entbinden behält sie, bis ein anderes
Modul gebunden wird. Der Reiter BALANCE folgt keinem Motor- oder
ESC-Profil, und ein Profilwechsel behält die Läufe.

**Die CSV-Zeile.** `BENCH/BALANCE/BALANCE.CSV` erhält in einer neuen Datei
eine Kopfzeile und je Lösung eine Zeile: Methode, Testmasse, Einheit (g
oder counts für ADC-Zählwerte), Betrag, Winkel (zwei Läufe) und Drehzahl jedes Laufs, den
Status des Lösers (`OK`, `WEAK`, `NO_EFFECT`, `INCONSISTENT`, `BAD_INPUT`),
die zuzufügende Masse, ihren Winkel, die Blattzahl und die zwei Blätter,
zwischen denen sie liegt, und in `run0_throttle` bis `run3_throttle` das Gas,
das am Ende jedes Laufs gesendet wurde, in %: unter einer Grenze die Grenze,
nicht der Balken; 0.0 bei einem Motor, den der Prüfstand nicht ansteuert. Eine
Datei, deren Kopfzeile mit `blade_hi` endet, behält sie, und ihre neuen Zeilen
tragen die vier Werte ohne Namen. Ohne Karte entfällt die Zeile mit einer
Konsolenzeile, und die Zeile unter HINZU sagt `NICHT geschrieben`. Eine
Datei, deren letztes Byte kein Zeilenende ist, eine durch Stromausfall
oder gezogene Karte abgeschnittene Zeile, erhält vor der nächsten Zeile
ein Zeilenende, so beginnt die nächste Zeile eine eigene.

**Die Verbindung.** Das Panel liest INFO, sobald die Verbindung steht, und
übernimmt Berichte nur von einem Modul, dessen INFO die Rolle Auswuchten
und Protokoll 1 nennt. Eine Suche listet ein Modul nach der Rolle in
seinen Herstellerdaten, nie nach dem Namen allein; der Name kommt aus dem
Advertising oder der Scan Response. Die Zelle kommt aus den
STATUS-Paketen, die das Modul auf STREAM sendet; die Characteristic
STATUS bleibt für ein Telefon, das Panel liest sie nicht.
CONTROL-Schreibzugriffe (BLADES, RPM) liegen mindestens 250ms auseinander,
so bleibt auf demselben Funk Platz für ein Dial. Einrichtung,
Blattumrechnung und beide Platzierungsanleitungen funktionieren ohne das
Modul.

## Die Grenze der Testläufe

Ein Testlauf dreht den Rotor höchstens mit dem Gas des ersten Laufs. Das Panel
übernimmt das Gas, das es am Ende des REFERENZ-Laufs (OHNE bei 3 LÄUFE) sendet,
und sendet danach den kleineren Wert aus Balken und dieser Grenze. Die Grenze
senkt nur, was gesendet wird: Sie schaltet nichts ein und verzögert kein STOP,
und der Balken behält seinen Wert.

- **Beginn:** sobald der erste Lauf fertig ist. Der Motor behält in diesem Moment
  sein Gas. Bewegt sich das Gas in diesem Lauf um mehr als 1 Punkt, endet er mit
  `DREHZAHL GEÄNDERT`. Ein Lauf ohne Gas vom Prüfstand, etwa ein Motor am
  Empfänger, setzt keine Grenze.
- **Anzeige:** eine orange Marke auf dem Balken GAS und die Zeile darunter mit
  Grenze, Balken und Ausgang
  ([MOTOR & ESC](Screens-bench-de.md#motor--esc)). Der Dial zeigt den Ausgang.
- **Ende:** LÖSCHEN, eine andere Methode, BLÄTTER, der Rotor oder ein gescheiterter
  REFERENZ-Lauf nimmt den Lauf weg. Bei MOTOR EIN bleibt die Grenze dann, wie sie
  war, damit der Motor nicht auf den Balken hochspringt. Mit dem nächsten MOTOR
  AUS ist sie weg.
- **Ein weiterer REFERENZ-Lauf** bei MOTOR EIN kann die Grenze nur senken. Für
  einen mit mehr Gas: LÖSCHEN, MOTOR AUS, MOTOR EIN.
- **Die Option:** MOTOR & ESC > OPTIONEN > `Grenze beim WUCHTEN`, ab Werk EIN. Die
  Knüppelstellungen von ESC STICK hält sie nie.

Die Grenze hält das Gas, nicht die Drehzahl. Ein Akku mit weniger Ladung als im
ersten Lauf dreht den Rotor bei gleichem Gas langsamer. Liegt die Drehzahl mehr
als 5% unter der des ersten Laufs (2% bei 3 LÄUFE), scheitert der Test, und die
Schrittzeile zeigt `WENIGER RPM ALS BEI REFERENZ: AKKU LADEN ODER GRENZE AUS`. Ein
vollerer Akku dreht ihn schneller: weniger Gas geben.

## Drei Läufe ohne Index

Das ADXL345-Modul ([Das ADXL345-Auswuchtmodul](Nodes-adxl345-de.md)) hat
keinen Index: Es misst den Betrag von 1x, nicht seinen Winkel. Bei einem
Zweiblattpropeller (BLADES 2) findet 3 LÄUFE das Blatt und die Masse allein
aus Beträgen, mit einem Klebestreifen als Testmasse:

1. Testmasse auf die Masse des Streifens setzen (wiegen; Vorgabe 0.50g).
2. Auf MOTOR & ESC > WUCHTEN 3 LÄUFE wählen. Den Propeller ohne Streifen
   mit festem Gas laufen lassen und OHNE drücken.
3. Anhalten, den Streifen auf eines der Blätter kleben, ab hier Blatt A,
   auf dem Radius, auf den die Korrektur kommt. Mit gleichem Gas laufen
   lassen, STREIFEN A drücken.
4. Denselben Streifen auf das andere Blatt, Blatt B, auf denselben Radius
   setzen. Laufen lassen, STREIFEN B drücken.

Das Feld zeigt `HINZU 1.23g BLATT B (2.5x)`: die Masse, wie viele Streifen
sie sind, und das Blatt, dessen Lauf leiser war. Die Zeile darunter zeigt
den Standardfehler des Verhältnisses und den Teil der Unwucht quer zu den
Blättern, `+/-0.12x; 45mg quer bleiben`: Eine Masse auf einem Blatt
erreicht ihn nicht; eine Masse an der Nabe oder an der Vorder- oder
Hinterkante eines Blatts erreicht ihn. Von einem Modul ohne Skala
(Beträge in ADC-Zählwerten) steht der Teil quer in Zählwerten
(`+/-0.12x; 45 Werte quer bleiben`), und es gibt kein Ziel; die Masse steht
in jedem Fall in g.

So arbeitet es: Der Streifen fügt entlang der Blattachse dieselbe
Vibration t hinzu, +t auf Blatt A und −t auf Blatt B, 180° auseinander.

```
t^2    = (V1^2 + V2^2) / 2 - V0^2
a_par  = (V1^2 - V2^2) / (4 t)
Masse  = Streifen x |a_par| / t   auf dem Blatt des leiseren Laufs
quer   = sqrt(V0^2 - a_par^2)
```

Zwei Läufe mit Beträgen allein können „der Streifen war auf dem falschen
Blatt“ nicht von „das richtige Blatt, aber viel zu schwer“ unterscheiden;
der dritte Lauf auf dem anderen Blatt kann es. Ein Verhältnis unter 1x
heißt: Der Streifen ist zu schwer, auf diesen Anteil kürzen.

| Zeile | Bedeutet |
| --- | --- |
| `UNTER ZIEL: keine Korrektur nötig.` | 1x des Laufs ohne Streifen ist 0.03g oder weniger |
| `STREIFEN ZU LEICHT: nimm schwereren.` | die Wirkung des Streifens liegt innerhalb von 3 Standardfehlern des Rauschens der Läufe |
| `LÄUFE PASSEN NICHT: neu messen.` | kein Rotor ergibt diese drei Beträge über 3 Standardfehler hinaus |

Ein Lauf, dessen mittlere Drehzahl mehr als 2% von der des Laufs ohne
Streifen abweicht, scheitert mit `ANDERE DREHZAHL` (5% bei 2 LÄUFE und
4 LÄUFE). 3 LÄUFE braucht BLADES 2; bei jeder anderen Blattzahl fällt das
Feld auf 4 LÄUFE zurück. Die CSV-Zeile trägt `three`, die Masse des
Streifens, die drei Beträge und Drehzahlen, den Status (`OK`,
`BELOW_TARGET`, `WEAK`, `INCONSISTENT`, `BAD_INPUT`), die Masse,
`where_deg` 0 für Blatt A oder 180 für Blatt B und das Blatt (1 für A, 2
für B).

Genauigkeit an zufälligen synthetischen Rotoren (`test_vibe_three`, README
von shared/vibe): Mit 1% Rauschen je Lauf und einem Streifen von der Größe
der Unwucht bleibt der Teil entlang der Blätter beim mittleren Rotor bei
1,1% der Unwucht und beim 95. Perzentil bei 3,5%; die Zwei-Lauf-Methode mit
Index und 1° Phasenrauschen lässt 2,6% und 8,0%. Ein Streifen von einem
Drittel der Unwucht lässt bei 1% Rauschen 7,4% und 27,5%; bei 3% Rauschen
weist die Prüfung die meisten solchen Streifen ab.

## Aktuelle Einschränkungen

- Nach 3 LÄUFE zeigt die Kachel BALANCE bei HINZUFÜGEN und WO `--`. Das Ergebnis
  steht nur auf MOTOR & ESC > WUCHTEN.
- Bei einem Propeller mit zwei Blättern können 2 LÄUFE und 4 LÄUFE die Masse
  zwischen die Blätter legen, wo nur die Nabe ist. 3 LÄUFE nennt ein Blatt.
- Die Grenze der Testläufe hält die Drehzahl nicht oben: Sie sendet nie mehr als
  das Gas des ersten Laufs. Testläufe an einem Akku, dessen Spannung nachlässt,
  scheitern mit `ANDERE DREHZAHL`, bis der Akku geladen oder `Grenze beim WUCHTEN`
  AUS ist.
- FILES sieht `BALANCE.CSV` nicht als belegt, während eine Zeile angehängt
  wird. Die Dateiregeln (`shared/files/fm_rules.c`) markieren nur das
  gerade geschriebene Log und das Fehlerprotokoll als belegt. Ein Löschen
  oder Verschieben der Datei in den wenigen ms eines Anhängens kann diese
  Zeile verlieren; die Zeile unter HINZU sagt dann nur `NICHT geschrieben`,
  wenn das Schreiben selbst fehlschlägt.
