# Servo automatisch prüfen

<sub>[English](FirstServoTest.md) · **Deutsch**</sub>

Kann ich diesem Servo noch trauen? TEST misst es in etwa 3 Minuten durch und sagt am
Ende BESTANDEN oder NICHT BESTANDEN. Du brauchst nur das Servo und die RCbench.
Einstellen kannst du, mit welchen Spannungen geprüft wird und ab welchem Strom ein
Servo durchfällt.

**Was ist der Sinn von TEST?** Auf LIVE und SWEEP schaust du zu. TEST misst und
schreibt auf:

- **Wie lange braucht es von Ende zu Ende?** Die Stellzeit, in Millisekunden.
- **Wie viel Strom zieht es**, in Ruhe, beim Fahren und beim Halten?
- **Bis zu welcher Spannung bewegt es sich noch?** So weit darf die Spannung im Modell
  sinken. Das Panel nennt diesen Teil BROWN-OUT.

**Wann brauchst du es?** Wenn du ein gebrauchtes Servo bekommst, nach einem
Getriebetausch, und wenn du zwei Servos vergleichen willst. Einen defekten Zahn oder
ein Zittern sucht TEST nicht. Das siehst du auf [SWEEP](FirstSweep-de.md). Mach
deshalb zuerst SWEEP, dann TEST.

![Die Spannung während TEST: 1 eine Minute hin und her bei 4,8V, 2 eine Minute bei 6,0V, 3 von 5,0V in Stufen abwärts bis 3,0V, bis das Servo stehen bleibt](img/de/first-test-stairs.png)

![Ablauf: Servohorn frei, TEST starten. Steht nach 3min BESTANDEN da? Nein, dort steht NICHT BESTANDEN: den Grund im Ergebnis lesen, das Servohorn frei machen und TEST noch einmal starten. Wieder nicht bestanden? Ja: mit einem gleichen Servo vergleichen, besteht nur das andere, nicht einbauen. Nein, oder gleich bestanden: Das Servo ist in Ordnung, schreibe die Werte auf](img/de/first-test-flow.png)

## Anschließen

Das Servo ist ausgebaut und liegt auf dem Tisch. Am Servohorn hängt nichts, denn TEST
fährt so schnell, wie das Servo kann.

Für den Bericht brauchst du eine SD-Speicherkarte im Panel. Ohne Karte läuft TEST auch,
dann siehst du nur das Ergebnis.

Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die RCbench.
Auf dem Panel erscheint die Startseite. An der RCbench steckt damit nur das
Steckernetzteil. Das Servo liegt bereit.

## Einstellen

**Nur beim ersten Mal:** Bereite den Servo-Port (J2) vor, wie es
[Servo anschließen und testen](FirstServo-de.md#einstellen) zeigt. Die RCbench merkt
sich das.

**Warum der Servo-Port (J2)?** TEST ändert die Spannung selbst. Das funktioniert nur
dort. Der Programmierport (J1) hat immer 5V.

**Verträgt dein Servo 6,0V?** Das steht auf dem Servo oder im Datenblatt. TEST nimmt
ab Werk 4,8V und 6,0V, egal was bei SET V steht. Verträgt es keine 6,0V:

1. Tippe auf der Startseite auf SERVO, dann auf TEST und unten auf OPTIONEN.
2. Stelle Stufe 6.0V auf AUS.
3. Tippe auf SPEICHERN, dann links oben zweimal auf TEST und einmal auf SERVO. Du bist
   wieder auf der Startseite.

Sonst musst du nichts einstellen.

## Beispiel: ein gebrauchtes Servo prüfen

![Der Weg: auf der Startseite SERVO antippen, auf der Seite SERVO TEST antippen](img/de/first-test-way.png)

1. Tippe auf der Startseite auf SERVO, dann auf TEST.
2. ![TEST vor dem Start: 1 zeigt auf J2-1 bei PORT, 2 auf die Stufen 4.8-6.0V, 3 auf den Bereich 1100-1900us, 4 auf die grüne Taste SERVO EIN + START](img/de/first-test-ready.png)

   **Prüfen:** Bei PORT steht J2-1. Steht dort etwas anderes, tippe darauf und wähle
   J2 SERVOAUSGÄNGE. Bei BEREICH steht 1100-1900us. Steht dort weniger, hast du den
   Bereich auf SWEEP verstellt: Stelle ihn unter OPTIONEN zurück auf 80.
3. ![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

   **Anstecken:** Stecke das Servo an den Servo-Port (J2), auf den Platz ganz links.
   Oben ist der Impuls (orange, gelb oder weiß), in der Mitte +, unten - (braun oder
   schwarz). Die anderen Plätze dort bleiben leer: TEST misst den Strom von allen
   zusammen.
4. Nimm die Finger vom Servo. Halte unten SERVO EIN + START 2 Sekunden. Das Servo fährt
   hin und her, mit kurzen Pausen.
5. ![TEST läuft: 1 zeigt auf STUFE 1 VON 3, 2 auf TEST BEENDEN](img/de/first-test-run.png)

   **Warten:** Es dauert etwa 3 Minuten. Zum Schluss sinkt die Spannung Stufe für
   Stufe, das Servo wird langsamer und bleibt vielleicht stehen. Das gehört dazu.
6. Danach ist alles wieder aus. Ziehe das Servo ab.

### BESTANDEN

![TEST BESTANDEN: 1 das Ergebnis, 2 die Stellzeit 700ms, 3 der Haltestrom 0.12A, 4 die Dateien](img/de/first-test-pass.png)

Das Servo ist jede Strecke ganz gefahren und hat nie zu viel Strom gezogen. Schreib
dir Stellzeit und Haltestrom auf. Die Zahlen sagen dir etwas, wenn du vergleichst:
mit einem zweiten vom gleichen Typ oder mit demselben Servo nach einem Jahr. Die
Stellzeit ist etwas zu lang, denn die RCbench liest sie am Strom ab.

### NICHT BESTANDEN

![TEST NICHT BESTANDEN: 1 das Ergebnis, 2 der Grund, 3 der Bericht mit der Endung .TXT](img/de/first-test-fail.png)

Der Grund steht gleich darunter, mit dem Messwert und der Grenze. Ab Werk gibt es
zwei:

| Dort steht | Das heißt | Das machst du |
| --- | --- | --- |
| BLOCKIERT | Es hat mehr als 1,50A gezogen. | Hing etwas am Servohorn? Nimm es ab und starte noch einmal. Sonst läuft es schwer: Getriebe ansehen und fetten. Ein starkes Servo kann auch gesund so viel ziehen. Dann vergleiche es mit einem zweiten vom gleichen Typ. |
| BEWEGUNGEN NICHT BEENDET | Es war nach 3 Sekunden noch nicht am Ende. | Getriebe und Motor ansehen. |

Starte TEST danach noch einmal. Besteht es wieder nicht, und ein gleiches Servo
besteht: Baue es nicht ein. Zieht das gleiche Servo auch so viel Strom, ist das bei
diesem Typ normal, und dein Servo ist in Ordnung. Kommen beide zu spät an, sagt TEST
nicht, ob deins in Ordnung ist: Schau es dir auf [SWEEP](FirstSweep-de.md) an.

**Alle Messwerte** stehen im Bericht. Auf der Startseite tippst du auf LOGS und oben
auf USER. Tippe auf die Datei ATEST mit der Endung .TXT, dann auf ÖFFNEN.

### Etwas anderes

- **NICHT MESSBAR:** Das Servo braucht so wenig Strom, dass TEST nicht jede Bewegung
  erkennt. Das kommt bei kleinen Servos vor. Es ist kein Fehler. Schau es dir auf
  SWEEP an.
- **ABGEBROCHEN:** Darunter steht der Grund, zum Beispiel STOP.

**Im Browser:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) läuft
TEST mit einem ausgedachten Servo. Bei PORT steht dort J2-2. Den Bericht gibt es dort
nicht. Für einen zweiten TEST lädst du die Seite neu.

## Erweiterungen

Das alles brauchst du am Anfang nicht. Du findest es auf TEST unter OPTIONEN.

- **Servo für mehr als 6,0V (HV-Servo):** Stelle HV-SERVO auf EIN, dann prüft TEST auch
  bei 7,4V und 8,4V. Die Taste heißt dann TIPPEN: HV-WARNUNG. Nach jedem Einschalten
  der RCbench steht HV-SERVO wieder auf AUS.
- **Eigene Grenzen:** Bei GRENZWERTE stellst du ein, ab wie viel Strom ein Servo
  durchfällt.
- **Kürzer oder länger:** Ab Werk fährt es bei jeder Spannung 60 Sekunden. Testzeit
  ändert das.
- **Alles über das Verfahren:** [Automatischer Test](Servo-de.md#automatischer-test)

Weiter geht es mit dem Servo im Modell:
[Finden, wo das Servo anstößt](FirstLimitRun-de.md).

**Etwas klappt nicht?**

- Es bewegt sich nichts:
  [Ein Servo an J2 bewegt sich nicht](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht).
- TEST nimmt den falschen Anschluss:
  [Der Servotest steuert den falschen Anschluss an](Problems-de.md#der-servotest-steuert-den-falschen-anschluss-an).
