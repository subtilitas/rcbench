# Finden, wo das Servo anstößt

<sub>[English](FirstLimitRun.md) · **Deutsch**</sub>

Wie weit darf mein Servo im Modell fahren? LIMIT RUN findet auf beiden Seiten die
Stelle, an der das Ruder oder das Gestänge anstößt, und nennt dir zwei Zahlen. Damit
stellst du im Sender den Servoweg ein. Einstellen musst du hier nichts.

**Warum?** Ein Servo, das gegen einen Anschlag drückt, zieht die ganze Zeit viel
Strom. Es wird heiß, leert den Akku und kann durchbrennen.

![Oben das Servo im Flügel, das Gestänge und das Ruder zwischen zwei roten Anschlägen. Darunter der Strom: in der Mitte flach, am unteren und am oberen Ende steigt er](img/de/first-limit-stops.png)

Die RCbench bewegt das Servo in kleinen Schritten von der Mitte nach außen und misst
dabei den Strom. Steigt er, ist das Ende gefunden. Dann hört sie sofort auf.

![Ablauf: LIMIT RUN starten. Steht dort GEFUNDEN? Nein: Steht dort FREI, stößt es nicht an; steht dort ABGEBROCHEN, lies den Grund und starte neu. Ja: Sind beide Enden weit weg von 1500us? Nein: Meist klemmt das Gestänge, mach es leichtgängig und starte noch einmal. Ja: beide Werte im Sender einstellen](img/de/first-limit-flow.png)

## Anschließen

Das Servo ist **im Modell eingebaut**, das Gestänge ist eingehängt. Du brauchst dazu:

- die RCbench mit ihrem Steckernetzteil
- meist ein Servo-Verlängerungskabel bis zum Modell

1. Ziehe im Modell den Akku ab und das Servokabel vom Empfänger.
2. Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die
   RCbench. Auf dem Panel erscheint die Startseite.

An der RCbench steckt damit nur das Steckernetzteil. Das Servokabel liegt bereit.

## Einstellen

**Nur beim ersten Mal:** Bereite den Servo-Port (J2) vor, wie es
[Servo anschließen und testen](FirstServo-de.md#einstellen) zeigt. Die RCbench merkt
sich das. Die Spannung musst du nicht einstellen: LIMIT RUN versorgt das Servo immer
mit 5,0V.

**Warum der Servo-Port (J2)?** Dort sucht die RCbench nur und ändert nichts im Servo.
Das passt für jedes Servo. Am Programmierport (J1) liest sie erst die Einstellungen
im Servo aus. Den brauchst du nur für die
[Erweiterung](#erweiterungen).

## Beispiel: das Querruder in einem Modell

![Der Weg: auf der Startseite SERVO antippen, auf der Seite SERVO LIMIT RUN antippen](img/de/first-limit-way.png)

1. Tippe auf der Startseite auf SERVO, dann auf LIMIT RUN.
2. ![LIMIT RUN vor dem Start: 1 zeigt auf J2-1 bei PORT, 2 auf NUR SUCHEN, 3 auf die grüne Taste SERVO EIN + START](img/de/first-limit-ready.png)

   **Prüfen:** Bei PORT steht J2-1. Steht dort etwas anderes, tippe darauf und wähle
   J2 SERVOAUSGÄNGE. Steht bei einer Zeile ein rotes Kreuz, tippe auf die Zeile: Das
   Panel nennt den Grund.
3. ![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

   **Anstecken:** Sieh nach, ob sich das Ruder frei bewegen kann. Stecke dann das Servo
   an den Servo-Port (J2), auf den Platz ganz links. Oben ist der Impuls (orange, gelb
   oder weiß), in der Mitte +, unten - (braun oder schwarz). Die anderen Plätze dort
   bleiben leer: Alle Servos dort fahren zusammen, und der Strom zählt zusammen.
4. Lass das Ruder los. Halte unten SERVO EIN + START 2 Sekunden. Das Ruder geht in die
   Mitte, dann langsam zur einen Seite, zurück und zur anderen. Das dauert etwa eine
   halbe Minute. Brummt es oder verbiegt sich etwas, drücke sofort STOP.
5. ![Das Ergebnis: 1 unteres Ende 1205us, 2 oberes Ende 1845us, 3 ENDLAGEN GEFUNDEN, 4 GRAFIK](img/de/first-limit-found.png)

   **Ablesen:** Die zwei großen Zahlen sind die Enden. Danach ist alles wieder aus.
6. Schreib beide Zahlen auf und ziehe das Servo ab.

**Was bedeuten die Zahlen?** us sind Millionstelsekunden. So lang ist der Impuls, der
dem Servo die Stellung sagt. 1500us ist meist die Mitte. Im Bild darf der Impuls also
von 1205us bis 1845us gehen. Ein kleiner Abstand zum Anschlag, 25us, ist schon
abgezogen.

**Den Sender einstellen:** Stelle im Sender den Servoweg dieses Kanals so ein, dass er auf beiden
Seiten innerhalb der zwei Zahlen bleibt. Viele Sender zeigen us an. Zeigt deiner nur
Prozent, lies die us auf der Seite RECEIVER ab:
[Empfänger anschließen und prüfen](FirstReceiver-de.md).

| Das steht da | Das heißt |
| --- | --- |
| ENDLAGEN GEFUNDEN | Mindestens auf einer Seite stößt es an. |
| FREI bei einem Ende | Auf dieser Seite stößt es bis 1000us oder 2000us nicht an. |
| eine Zahl nah bei 1500us | Das Gestänge klemmt, oder etwas ist im Weg. Hänge es aus und bewege das Ruder mit der Hand: Es muss leicht gehen. Dann starte noch einmal. |
| ENDLAGEN ABGEBROCHEN | Darunter steht der Grund. Die Enden sind dann nicht gefunden: Behebe den Grund und starte neu. |

**Im Browser:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) siehst
du die Seite, aber der Start endet nach kurzer Zeit mit einer Meldung. LIMIT RUN läuft
nur an der echten RCbench. Bei PORT steht dort J2-2.

## Erweiterungen

**Die Grenzen gleich ins Servo schreiben:** Servos von KST, Chaservo und einige von
Hitec merken sich ihre Enden selbst. Dann stößt es auch mit einem falsch
eingestellten Sender nicht an.

[Eingebaute mechanische Endlage](Servo-de.md#eingebaute-mechanische-endlage) zeigt,
welche Servos das können und wie du die alten Werte zurückholst. Steckt eine
SD-Speicherkarte im Panel, sichert die RCbench die alten Werte dort, bevor sie
schreibt. Kann dein Servo es, machst du das:

1. Stecke das Servo an den Programmierport (J1), Platz ganz links. Dort hat es immer
   5V.
2. Tippe bei PORT auf J1-1.
3. Tippe auf OPTIONEN. Stelle bei SERVO deine Marke ein und MODUS auf SUCHEN +
   PROGRAMMIEREN. Tippe auf SPEICHERN.
4. Starte wie oben in Schritt 4.

Weiter geht es mit dem Ausschlag in Grad und Millimetern:
[Messen, wie weit ein Ruder ausschlägt](FirstRudder-de.md).

**Etwas klappt nicht?**

- Es bewegt sich nichts:
  [Ein Servo an J2 bewegt sich nicht](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht).
- Der Lauf bricht ab:
  [Was einen Endlagenlauf beendet](Servo-de.md#was-einen-endlagenlauf-beendet).
