# Servo von allein laufen lassen

<sub>[English](FirstSweep.md) · **Deutsch**</sub>

Ist mein Servo in Ordnung? Auf der Seite SWEEP fährt es von allein hin und her, und
du schaust zu. So erkennst du einen defekten Zahn im Getriebe und ein
verschlissenes Poti, zum Beispiel nach einem Getriebetausch. Einstellen kannst du,
wie weit und wie schnell es fährt.

![Drei Linien: Sauber fährt gleichmäßig von Ende zu Ende. Bei einem defekten Zahn springt das Servohorn. Bei einem verschlissenen Poti zittert oder hakt es](img/de/first-sweep-faults.png)

**So soll es sein:** Es muss sauber von Ende zu Ende fahren, ohne Wackler, Zitterer
und Haken.

- **Ein Zahn ist defekt:** Das Servohorn springt, immer an derselben Stelle. Mit
  Gewicht am Servohorn siehst du es deutlicher.
- **Das Poti ist verschlissen:** Das Servohorn zittert oder bleibt kurz hängen. Das
  Poti ist ein kleiner Drehwiderstand im Servo. Er meldet der Elektronik, wo das
  Servohorn gerade steht.

![Ablauf: Servo anstecken, SWEEP starten. Fährt es sauber, ohne Wackler? Nein: Es springt, dann ist es ein Zahn; es zittert oder hakt, dann ist es das Poti. Ja: Wasserflasche anhängen. Hebt es sie, ohne zu springen? Nein: Es springt, dann ist es ein Zahn; es bleibt stehen, dann nimm weniger Wasser. Ja: Das Servo ist in Ordnung](img/de/first-sweep-flow.png)

## Anschließen

Du brauchst:

- die RCbench mit ihrem Steckernetzteil
- ein Servo mit Servohorn. Es liegt lose auf dem Tisch.
- für die Wasserflasche: eine Leiste mit Löchern, eine Schraubzwinge und eine volle
  Flasche mit 1,5 Litern

Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die RCbench.
Auf dem Panel erscheint die Startseite. An der RCbench steckt damit nur das
Steckernetzteil. Das Servo liegt bereit.

## Einstellen

**Nur beim ersten Mal:** Bereite den Servo-Port (J2) vor, wie es
[Servo anschließen und testen](FirstServo-de.md#einstellen) zeigt. Die RCbench merkt
sich das.

![Der Weg: auf der Startseite SERVO antippen, auf der Seite SERVO SWEEP antippen](img/de/first-sweep-way.png)

1. Tippe auf der Startseite auf SERVO, dann auf SWEEP.
2. Rechts oben bei PORT muss J2-1 stehen. Steht dort etwas anderes, tippe darauf und
   wähle J2 SERVOAUSGÄNGE.
3. Die Spannung am Servo-Port stellst du selbst ein, von 1V bis etwa 14V: Tippe auf
   SET V, gib 5,0 ein und tippe auf OK. 5,0V passen für die meisten Servos. Stelle nie
   mehr ein, als auf deinem Servo steht. Nach jedem Einschalten der RCbench steht dort
   wieder 6,0V.

## Beispiel: eine Wasserflasche heben

Erst fährt das Servo leer, dann mit Gewicht.

**Ohne Gewicht:**

1. ![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

   Stecke das Servo an den Servo-Port (J2), auf den Platz ganz links. Oben ist der
   Impuls (orange, gelb oder weiß), in der Mitte +, unten - (braun oder schwarz).
2. Halte unten SERVO EIN 2 Sekunden. Das Servo fährt in die Mitte.
3. ![SWEEP, eingeschaltet: 1 zeigt auf die Taste SWEEP, 2 auf den Strom, 3 auf SERVO AUS](img/de/first-sweep-run.png)

   Tippe rechts auf SWEEP. Es fährt los, in gut 2 Sekunden einmal hin und
   zurück.
4. Schau und hör hin. Vergleiche mit dem ersten Bild dieser Seite: Wackelt, zittert oder
   hakt es?
5. Tippe auf SERVO AUS.

**Mit der Flasche:**

![Ein Servo ist mit einer Schraubzwinge am Tisch befestigt. An seinem verlängerten Servohorn hängt eine volle Wasserflasche mit 1,5kg: Loch bei 2cm 3kg·cm, bei 5cm 7,5kg·cm, bei 10cm 15kg·cm](img/de/first-sweep-load.png)

6. Verlängere das Servohorn mit der Leiste auf 5 bis 10cm und klemme das Servo am
   Tisch fest.
7. Suche das Loch aus: Bleib unter der Stellkraft aus dem Datenblatt. Sie gilt für die
   Spannung, die daneben steht. Bei 5cm braucht das Servo 7,5kg·cm, bei 10cm
   15kg·cm. Für ein kleines Servo nimmst du weniger Wasser.
8. ![Die Optionen von SWEEP: 1 zeigt auf Minus bei Tempo 0.20Hz, 2 auf Minus bei Bereich 30%, 3 auf SPEICHERN](img/de/first-sweep-options.png)

   **Langsam stellen:** Tippe auf OPTIONEN. Stelle Tempo auf 0.20 und Bereich auf
   30. Tippe auf SPEICHERN, dann links oben auf SWEEP.
9. Halte SERVO EIN 2 Sekunden. Das Servo hält seine Stellung. Hänge die Flasche ein. **Füße weg.**
10. Tippe auf SWEEP. Das Servo hebt und senkt die Flasche, in gut 5 Sekunden einmal
    hin und zurück. Springt es dabei, ist meist ein Zahn im Getriebe defekt. Bleibt es
    stehen, drücke sofort STOP.
11. Tippe auf PAUSE und nimm die Flasche ab. Tippe dann auf SERVO AUS. Ohne Spannung
    hält das Servo die Flasche nicht.
12. Stelle unter OPTIONEN zurück: Tempo 0.50, Bereich 80. Tippe auf SPEICHERN. Diesen
    Bereich nimmt auch TEST.

**Was du siehst:** Mit der Flasche zieht das Servo mehr Strom, vor allem beim Heben.
Wie viel normal ist, ist bei jedem Servo anders. Vergleiche es am besten mit einem
zweiten vom gleichen Typ.

**Im Browser:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) findest
du alle Tasten, aber die Taste SWEEP bleibt grau. Das Servo fährt nur an der echten
RCbench. Bei PORT steht dort J2-2.

## Erweiterungen

Das alles brauchst du am Anfang nicht:

- **Den ganzen Weg fahren:** Stelle unter OPTIONEN Bereich auf 100. Ab Werk fährt das
  Servo 80% des Wegs.
- **An den Enden warten:** Haltezeit unter OPTIONEN, ab Werk 200ms.
- **Den Strom hinterher ansehen:** Die RCbench schreibt jede Fahrt auf die
  SD-Speicherkarte: [Gespeicherte Messungen ansehen](FirstLogs-de.md).
- **Die Tasten PAUSE und FREIGEBEN und der Regler TEMPO:**
  [Sweep und TEMPO](Servo-de.md#sweep-und-tempo)

Weiter geht es mit TEST, der das Servo mit mehreren Spannungen misst:
[Servo automatisch prüfen](FirstServoTest-de.md).

**Etwas klappt nicht?**

- Es bewegt sich nichts:
  [Ein Servo an J2 bewegt sich nicht](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht).
- Dein Servo braucht mehr als 6,0V: [Mehr als 6,0V](Servo-de.md#mehr-als-60v).
- Das Panel meldet höchstens 1.64A:
  [der Strom ist höher](Problems-de.md#ina3221-0x40-ch2-zeigt-höchstens-164a-der-strom-ist-höher-nimm-kleineren-shunt).
