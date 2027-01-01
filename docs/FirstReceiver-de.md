# Empfänger anschließen und prüfen

<sub>[English](FirstReceiver.md) · **Deutsch**</sub>

Was gibt mein Empfänger aus? Auf der Seite RECEIVER siehst du alle Kanäle, die vom
Sender ankommen. Du bewegst einen Knüppel und siehst, welcher Kanal sich bewegt.
Einstellen kannst du, welches Signal dein Empfänger ausgibt und an welchem Platz er
steckt. Du brauchst einen Empfänger, der mit deinem Sender gebunden ist, und ein
Kabel.

![Der Weg des Signals: vom Sender per Funk zum Empfänger, vom Ausgang S.BUS mit 3 Kabeln zum Programmierport (J1), Platz 1 ganz links. Signal oben, + in der Mitte, Minus unten](img/de/first-receiver-path.png)

## Anschließen

**Der richtige Ausgang am Empfänger:** Diese Seite beschreibt S.BUS. Das ist ein
Ausgang, der alle Kanäle über ein einziges Kabel schickt.

- Steht am Empfänger S.BUS, SBUS oder SB? Dann nimm diesen Ausgang.
- Bei manchen Empfängern schaltest du einen Ausgang erst auf S.BUS um, am Empfänger
  oder im Menü des Senders. Das steht in der Anleitung des Empfängers.
- Steht dort SUMD, CRSF, EX Bus oder PPM? Das geht auch:
  [Ein anderes Signal](#ein-anderes-signal).
- Stehen dort nur Zahlen wie 1, 2, 3? Das sind Ausgänge für je ein Servo. RECEIVER
  zeigt sie nicht an.

**Das Kabel:** An beiden Enden sitzt ein Stecker wie am Servo. Ein normales
Verlängerungskabel passt nicht, es hat an einem Ende Stifte.

**Die Spannung:** Die RCbench versorgt den Empfänger mit 5V. Sieh im Datenblatt
nach, ob er sie verträgt. **Ein Akku oder ein Motorregler darf nicht am Empfänger
stecken.**

![Der Stecker auf Platz 1: oben Impuls (Signal), in der Mitte +, unten Minus](img/de/first-servo-pins.png)

1. **Am Empfänger:** Stecke das Kabel auf den Ausgang S.BUS. Der Aufdruck am
   Empfänger zeigt, wo Signal, + und Minus sind.
2. **An der RCbench:** Stecke das andere Ende an den Programmierport (J1), von vorn
   gesehen der rechte, auf den Platz ganz links. Das Signalkabel kommt nach oben,
   Minus nach unten. Noch liegt dort keine Spannung an. Nur beim älteren Carrier V1
   ist es [umgekehrt](Carrier-de.md#die-stecker-j1-und-j2).

## Einstellen

![Der Weg in 4 Schritten: RECEIVER auf der Startseite, S.BUS, J1-1, PROG 5V EIN](img/de/first-receiver-set.png)

1. Schalte die RCbench ein und tippe auf der Startseite auf RECEIVER.
2. **Signal:** Im ersten Feld oben muss S.BUS stehen. Steht dort etwas anderes,
   tippe darauf und wähle S.BUS.
3. **Platz:** Im Feld daneben muss J1-1 PROG-PORT stehen. Das ist der Platz ganz
   links.

Beides merkt sich die RCbench von selbst. Dass rechts noch KEIN SIGNAL steht, ist
richtig: Der Empfänger hat noch keine Spannung.

## Beispiel: Welcher Knüppel bewegt welchen Kanal?

1. Schalte den Sender ein.
2. **Empfänger einschalten:** Halte PROG 5V EIN 2 Sekunden. Am Programmierport
   liegen dann 5V an. Am Empfänger leuchtet meist eine Lampe.
3. ![RECEIVER mit Signal: 1 LIVE, 2 die Linie eines Kanals, 3 der Balken](img/de/first-receiver-live.png)

   **Warten:** Rechts oben steht gleich LIVE in Grün. Das Signal vom Sender
   kommt an. Die Taste unten heißt dann PROG 5V AUS, im Bild steht dort noch EIN.
4. **Knüppel bewegen:** Bewege nur einen Knüppel, langsam hin und her. Bei einem
   Kanal, zum Beispiel CH02, wandern die Linie und der kleine Balken mit. CH02 heißt
   Kanal 2. So findest du jeden Knüppel und jeden Schalter.
5. **Den Wert lesen:** Die obere Zahl neben dem Balken ist die Länge des Impulses in
   µs (Millionstelsekunden). In der Mitte sind es etwa 1500.
6. **Sender ausschalten:** So siehst du, was dein Empfänger im Modell macht, wenn
   das Signal wegbleibt. Meist steht dort FAILSAFE, und die Kanäle zeigen die Werte,
   die für diesen Fall eingestellt sind. Bei manchen Empfängern steht KEIN SIGNAL.
   Steht dort weiter LIVE, hält der Empfänger die letzten Werte und meldet den
   Ausfall nicht.
7. **Aufräumen:** Tippe auf PROG 5V AUS und ziehe den Empfänger ab. Auch beim
   Verlassen der Seite gehen die 5V aus.

![Drei Felder: KEIN SIGNAL, LIVE und FAILSAFE, darunter je ein Satz](img/de/first-receiver-states.png)

- **KEIN SIGNAL:** Vom Empfänger kommt nichts an.
- **FAILSAFE:** Der Empfänger läuft, hört aber den Sender nicht. Er schickt
  Ersatzwerte.

Hast du STOP gedrückt, sind die 5V aus. Halte STOP 2 Sekunden, schalte PROG 5V
wieder ein und tippe auf das Feld KEIN SIGNAL.

**Im Browser üben:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de)
kannst du Signal und Platz wählen. Ein Empfänger fehlt dort, deshalb bleibt es bei
KEIN SIGNAL. Statt PROG 5V EIN steht dort unten nur die Taste 6.00V EIN.

## Erweiterungen

### Ein anderes Signal

SUMD kommt von Graupner, CRSF von Crossfire und ExpressLRS, EX Bus von Jeti. PPM
ist ein älteres Signal, auch dabei laufen alle Kanäle über ein Kabel. Angesteckt wird
alles gleich.

1. Tippe oben auf S.BUS und wähle AUTO. Die RCbench sucht dann selbst, ein
   Durchgang dauert etwa 4 Sekunden.
2. Bei BUS rechts steht, was sie gefunden hat, zum Beispiel AUTO SUMD.

CRSF, EX Bus und PPM melden kein FAILSAFE. Ohne Sender steht dort KEIN SIGNAL, oder
LIVE mit den Ersatzwerten. Mehr dazu: [Empfängerbusse](Receivers-de.md#unterstützung).

**Ausgänge für je ein Servo:** Zum Prüfen steckst du dort ein Servo an.

### Servos mit dem Sender bewegen

Der Empfänger bewegt dann Servos am Servo-Port (J2), wie im Modell. Der Servo-Port
muss dafür [vorbereitet](FirstServo-de.md#vorbereitung) sein. Beispiel: Kanal 2
bewegt das Servo an J2-1.

1. Stelle auf SUPPLY die Spannung ein, die dein Servo verträgt. Stecke das Servo an
   J2-1, ganz links.
2. Tippe auf RECEIVER auf ZUORDNEN, dann auf das Feld von J2-1. Wähle K 2.
3. Halte unten PROG 5V EIN 2 Sekunden, dann die Taste mit deiner Spannung rechts
   daneben, zum Beispiel 6.00V EIN. Warte auf LIVE.
4. Tippe auf DURCHLEITUNG EIN. Halte dann ARM (einschalten) 2 Sekunden. Das Servo
   folgt dem Knüppel.
5. Tippe auf DISARM (ausschalten). Damit sind auch beide Spannungen aus.

Alles dazu: [Empfänger auf PWM-Ausgängen](Receivers-de.md#empfänger-auf-pwm-ausgängen)

### Für die Fehlersuche

- **RATE** sagt, wie oft in der Sekunde der Empfänger alle Kanäle schickt. So ein
  Paket heißt Frame.
- **FRAMES** zählt die Pakete. **BAD TAIL** zählt die beschädigten und soll auf 0
  bleiben.
- **ROHDATEN** zeigt, was genau auf dem Kabel ankommt.
  [ROHDATEN](Receivers-de.md#rohdaten)

**Etwas klappt nicht?**

- Es bleibt bei KEIN SIGNAL:
  [RECEIVER zeigt KEIN SIGNAL](Problems-de.md#receiver-zeigt-kein-signal).
- PROG 5V geht nicht an oder fällt aus:
  [PROG 5V fehlt](Problems-de.md#das-alarmband-meldet-dass-prog-5v-fehlt-ausgefallen-ist-oder-nicht-bestätigt-wurde).
