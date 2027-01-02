# Propeller auswuchten

<sub>[English](FirstBalance.md) · **Deutsch**</sub>

Läuft mein Propeller rund? Ist ein Blatt schwerer als das andere, rüttelt der
Propeller am Motor. Die RCbench misst dieses Rütteln (die Vibration) und sagt dir,
auf welches Blatt wie viel Klebestreifen gehört. Danach läuft er ruhiger.

**Du brauchst dafür das [Auswuchtmodul](Nodes-de.md), ein Zusatzgerät.** Ohne das
Modul zeigt BALANCE nur Beispielwerte und das Wort SIMULIERT.

**Achtung, hier dreht sich ein Propeller:** Der Motorträger ist am Tisch
festgeschraubt. Du stehst hinter dem Motor, STOP in Reichweite. Neben und vor dem
Propeller steht niemand. Fass den Propeller nur an, wenn er steht und der Akku ab
ist.

![Der Aufbau von der Seite: Der Motorträger ist am Tisch fest verschraubt, der Sensor sitzt am Motorträger, sein Kabel geht zum Kasten des Moduls. Du stehst hinter dem Motor mit STOP in Reichweite. Neben und vor dem Propeller steht niemand](img/de/first-balance-rig.png)

**Das brauchst du außerdem:**

- den Motor mit Regler, fest montiert und einmal **ohne Propeller** gelaufen:
  [Motor anschließen und testen](FirstMotor-de.md)
- einen Propeller mit zwei Blättern
- Klebestreifen, alle gleich lang. Eine Waage brauchst du nicht.

## Anschließen

Der Akku des Motorreglers ist ab. Der Regler steckt wie beim Motortest am
Servo-Port (J2), zweiter Platz von links.

1. **Sensor anschrauben:** Schraube den Sensor fest an den Motorträger, so nah am
   Motor wie möglich. Der Pfeil auf seinem Deckel zeigt quer zur Motorwelle.
   Warum: Der Propeller rüttelt quer zur Welle. Schaumstoff oder Klebeband
   dazwischen schluckt das Rütteln.
2. **Kabel festmachen:** Es darf nicht im Luftstrom flattern und nicht an den
   Propeller kommen. Der Kasten des Moduls liegt hinter dem Motor.
3. **Nur mit einem zweiten Sensor,** der auf die Motorglocke schaut: Mach ihm einen
   Strich auf die Glocke, wie es [Die Sensoren
   anbringen](Balance-de.md#die-sensoren-anbringen) zeigt.
4. **Propeller festschrauben,** zuletzt. Der Akku ist dabei ab.

## Einstellen

Das machst du nur beim ersten Mal. Danach findet das Panel das Modul von selbst.

![Der Weg in 6 Schritten: SETUP auf der Startseite, WIRELESS, AUSWUCHTMODUL, der Pfeil nach rechts, Modul suchen, SPEICHERN](img/de/first-balance-node.png)

1. Drücke am Modul RESET. Seine Leuchte blinkt blau: Es wartet auf das Panel.
2. Tippe am Panel auf SETUP, dann auf WIRELESS, dann links auf AUSWUCHTMODUL.
3. Stelle Auswuchtmodul mit `>` auf EIN. Warte, bis links nicht länger BLUETOOTH
   STARTET steht.
4. Tippe auf Modul suchen und warte 10 Sekunden. Dein Modul erscheint in der
   Liste.
5. Tippe auf dein Modul, dann auf BINDEN.
6. Tippe links oben auf SEARCH, dann auf SPEICHERN. In der Liste steht
   BERICHTET: Die Messwerte kommen an.
7. Tippe links oben auf SETUP, bis du wieder auf der Startseite bist.

## Beispiel: einen Propeller mit zwei Blättern auswuchten

Du misst dreimal: ohne Klebestreifen, mit einem Streifen auf dem ersten Blatt, mit
demselben Streifen auf dem zweiten. Der Streifen ist das Testgewicht. An der
Änderung erkennt das Panel, welches Blatt zu leicht ist und wie viel fehlt.

![Die 3 Messungen: OHNE ohne Streifen, STREIFEN A mit Streifen auf einem Blatt, STREIFEN B mit demselben Streifen auf dem anderen Blatt](img/de/first-balance-strips.png)

**Die erste Messung**

1. ![WUCHTEN vor dem Einschalten: 1 zeigt auf WUCHTEN, 2 auf 3 LÄUFE, 3 auf 2 BLÄTTER, 4 auf PROPELLER, 5 auf MOTOR EIN](img/de/first-balance-set.png)

   **Messung wählen:** Tippe auf MOTOR & ESC, dann auf WUCHTEN, dann auf 3 LÄUFE.
   Es müssen 2 BLÄTTER und PROPELLER gewählt sein.
2. **Akku anstecken,** dann hinter den Motor stellen.
3. **Einschalten:** Halte MOTOR EIN 2 Sekunden. Oben steht dann rot MOTOR EIN. Das
   Gas beginnt bei 0. Warte die Töne des Reglers ab.
4. ![WUCHTEN, eingeschaltet: 1 zeigt auf den Balken GAS, 2 auf die Zeile mit Vibration und Drehzahl, 3 auf OHNE, 4 auf MOTOR AUS, 5 auf STOP](img/de/first-balance-bare.png)

   **Gas geben:** Ziehe GAS langsam auf, bis der Motor gleichmäßig läuft. Merk dir
   die Drehzahl, zum Beispiel 6000rpm (Umdrehungen pro Minute). KEIN WINKEL
   daneben ist hier in Ordnung.
5. **Messen:** Tippe auf OHNE und warte 2 Sekunden. Unter OHNE steht dann eine
   Zahl, zum Beispiel 0.42g. Je kleiner sie ist, desto ruhiger läuft der
   Propeller. Bei 0.03g oder weniger ist er rund genug: Dann bist du
   nach Schritt 6 fertig.
6. **Ausschalten:** Tippe auf MOTOR AUS. Warte, bis der Propeller steht, und zieh
   den Akku ab. Erst danach fasst du den Propeller an.

**Die zweite und dritte Messung**

7. **Streifen auf Blatt A:** Klebe einen Streifen auf ein Blatt und drück ihn gut
   fest. Dieses Blatt heißt Blatt A. Merk dir, wie weit er von der Mitte weg ist.
8. ![WUCHTEN mit dem Streifen auf A: 1 zeigt auf die orange Marke im Balken GAS, 2 auf die große Zahl, 3 auf STREIFEN A, 4 auf MOTOR AUS](img/de/first-balance-limit.png)

   Mach die Schritte 2 bis 6 noch einmal, mit zwei Unterschieden: **Zieh das Gas
   bis zur orangen Marke** und tippe diesmal auf STREIFEN A. Die Marke ist die
   Grenze: so viel Gas wie bei der ersten Messung. Mehr bekommt der Motor nicht,
   auch wenn du weiter ziehst. Warum: Das Panel kann nur Messungen bei gleicher
   Drehzahl vergleichen.
9. **Streifen auf Blatt B:** Zieh den Streifen ab und klebe ihn auf das andere
   Blatt, gleich weit von der Mitte.
10. Mach die Schritte 2 bis 6 noch einmal, wieder bis zur Marke, und tippe auf
    STREIFEN B.

**Das Ergebnis**

11. ![Das Ergebnis: 1 zeigt auf die Zeile FERTIG, 2 auf die drei Messungen, 3 auf LÖSCHEN](img/de/first-balance-done.png)

    **Lesen:** Oben steht zum Beispiel `FERTIG: STREIFEN AB, 1.00g HINZU AUF BLATT
    B (2.0x)`. 2.0x heißt: zwei Streifen auf Blatt B. Bei 0.5x reicht ein halber.
12. **Ausgleichen:** Nimm den Teststreifen ab. Klebe so viele Streifen auf das
    genannte Blatt, gleich weit von der Mitte wie vorher.
13. **Nachmessen:** Tippe auf LÖSCHEN und mach die Schritte 2 bis 6 noch einmal. Die
    Zahl unter OHNE ist kleiner als bei der ersten Messung. Ein Rest bleibt oft,
    weil ein Gewicht auf einem Blatt nicht jede Unwucht trifft.

**STOP** schaltet sofort alles aus. Danach hältst du STOP 2 Sekunden, dann geht es
weiter. Das Wort STOP in der grünen Zeile heißt nur: Motor anhalten. Dafür reicht
MOTOR AUS.

**Im Browser** gibt es kein Modul: Unter WUCHTEN steht KEIN AUSWUCHTMODUL, und
MOTOR EIN funktioniert nicht.

## Erweiterungen

- **Drei Blätter und mehr, oder ein Impeller:** Wähle 4 LÄUFE. Nach der Messung
  ohne Gewicht klebst du das Testgewicht nacheinander an drei Stellen rundum. Beim
  Impeller (EDF) kommt es auf die Nabe. [So geht
  es](Balance-de.md#messen-mit-dem-auswuchtmodul)
- **Mit Strich auf der Motorglocke:** Hat dein Modul den zweiten Sensor, reichen 2
  LÄUFE. Er sieht den Strich einmal je Umdrehung. So weiß das Panel auch, in
  welcher Stellung des Propellers es am stärksten rüttelt. Dieser Winkel heißt
  Phase, auf dem Panel WINKEL. [So geht es](Balance-de.md#das-erste-auswuchten)
- **Am fertigen Modell:** Der Sensor kommt flach auf den Motorspant, nahe an die
  Schrauben, nicht an die Motorhaube. Binde das Heck fest. Ein Bild zeigt die
  Kachel BALANCE unter FLUGMODELL.
  [Genauer](Balance-de.md#sensorplatzierung-am-fertigen-modell)
- **Ohne die Grenze:** Tippe auf MOTOR & ESC auf OPTIONEN und stelle Grenze beim
  WUCHTEN auf AUS. Dann suchst du dieselbe Drehzahl selbst.
  [Genauer](Balance-de.md#die-grenze-der-testläufe)
- **Ergebnis in Gramm:** Wiege einen Streifen und stelle sein Gewicht unter SETUP >
  WIRELESS > AUSWUCHTMODUL bei Testmasse ein, ab Werk 0.50g. Dann stimmt auch die
  Angabe in Gramm. Die Zahl der Streifen stimmt immer.
- **Ergebnisse aufheben:** Mit einer SD-Speicherkarte im Panel landet jedes
  Ergebnis in der CSV-Datei `BENCH/BALANCE/BALANCE.CSV`.
- **Andere Sensoren:** Der Bewegungssensor (IMU) ersetzt das Auswuchtmodul nicht. Er
  sendet fertige Winkel, nicht das Rütteln selbst, und ist dafür zu langsam:
  10.000rpm sind 167 Umdrehungen in der Sekunde. [Sensorauswahl](Balance-de.md#sensorauswahl)
- **Grenze:** Das Auswuchtmodul ohne zweiten Sensor misst bis 38.400rpm.
  [Das Modul selbst bauen](Nodes-adxl345-de.md)

**Etwas klappt nicht?** Die Zeile über den Tasten nennt immer den nächsten
Schritt.

- ANDERE DREHZAHL: Die Drehzahl darf höchstens 2% von der ersten Messung abweichen,
  bei 6000rpm sind das 120rpm. Die Zeile oben sagt, was hilft. Zu langsam an der
  Marke: Der Akku ist leerer als bei der ersten Messung, lade ihn. Zu schnell: Nimm
  mit `-1` etwas Gas weg. Dann tippe noch einmal.
- STREIFEN ZU LEICHT: Nimm einen längeren Streifen, tippe auf LÖSCHEN und fang neu
  an.
- BALANCE zeigt SIMULIERT:
  [Eine Kachel im Menü zeigt SIMULIERT](Problems-de.md#eine-kachel-im-menü-zeigt-simuliert).
- Der Motor läuft nicht an:
  [Problem 69](Problems-de.md#der-esc-piept-nach-motor-ein-und-der-motor-läuft-nicht-an).
