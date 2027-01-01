# Servo anschließen und testen

<sub>[English](FirstServo.md) · **Deutsch**</sub>

Funktioniert mein Servo? Hier steckst du es an, bewegst es manuell über das Panel
und siehst, wie viel Strom es zieht und welche Ansteuerzeit (Impulslänge) es
bekommt. Manche Servos kannst du auch programmieren. Zum Anstecken gibt es zwei
Ports: J1 und J2.

![Die geschlossene RCbench von vorn, links der Eingang USB-C für das Steckernetzteil. Rechts die Ports für Servos: zuerst der Servo-Port (J2) zum Bewegen und Prüfen, rechts daneben der Programmierport (J1) zum Ändern der Einstellungen im Servo. Beide vergrößert, die Plätze 1 bis 4 von links](img/de/first-servo-ports.png)

So findest du dich auf dem Panel bei SERVO zurecht. Was im grünen Rahmen
steht, machst du einmal vorher, Schritt für Schritt unter
[Einstellen](#einstellen). Dann fängst du mit LIVE an:

![Der Plan von SERVO. Vorher einmal, für den Servo-Port (J2): SUPPLY, OPTIONEN, PD mini EIN, SPEICHERN; dann SETUP, OUTPUTS, SERVO PWM, J2-1. Danach geht es von der Startseite zu SERVO und dort zu den Seiten. Zum Anfangen: LIVE, SWEEP. Prüfen und messen: TEST, LIMIT RUN. Servo einstellen: MODELL, KST, HITEC. Mit Zusatzgerät: RUDER, RUDER AUTO, SERVO MODUL. Dazu die Taste OPTIONEN. Neben jeder Seite steht, wofür sie ist und wo das Servo steckt](img/de/menu-plan-servo.png)

Los geht es mit Port 2, dem **Servo-Port (J2)**: Er ist zum Bewegen und Prüfen
da und von vorn gesehen der linke. Der Programmierport (J1) rechts daneben bleibt
frei.

## Anschließen

Du brauchst:

- die fertig aufgebaute RCbench mit ihrem Steckernetzteil
- ein Servo mit Servohorn, damit du die Bewegung siehst. Es liegt lose auf dem
  Tisch.
- die Spannung, die dein Servo verträgt. Sie steht auf dem Servo oder im
  Datenblatt, zum Beispiel "4,8 bis 6V".

![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

1. Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die
   RCbench. Auf dem Panel erscheint die Startseite.
2. Das Servo kommt an den Servo-Port, auf den Platz ganz links. Das Signalkabel
   (orange, gelb oder weiß) ist oben, Minus (braun oder schwarz) unten. Nur beim
   älteren Carrier V1 ist es [umgekehrt](Carrier-de.md#die-stecker-j1-und-j2).

**Stecke das Servo noch nicht an.** Erst kommen die Einstellungen.

## Einstellen

Das musst du nur beim ersten Mal machen: Der Servo-Port (J2) muss mit Spannung
versorgt werden. Die RCbench merkt sich die Einstellungen. Es darf noch **kein
Servo** angesteckt sein.

1. ![Der Weg in 4 Schritten: SUPPLY auf der Startseite, OPTIONEN, PD mini auf EIN, SPEICHERN](img/de/first-servo-supply.png)

   **Netzteil freigeben:** Der Servo-Port bekommt seine Spannung vom PD mini, dem
   einstellbaren Netzteil. Tippe auf SUPPLY, dann auf OPTIONEN. Schiebe die Liste
   nach oben, bis PD MINI kommt. Stelle PD mini auf EIN und tippe auf SPEICHERN.
2. Tippe links oben auf SUPPLY, bis du wieder auf der Startseite bist.
3. ![Der Weg in 4 Schritten: SETUP auf der Startseite, OUTPUTS, Protokoll SERVO PWM, J2-1](img/de/first-servo-outputs.png)

   **Platz anmelden:** Damit weiß die RCbench, dass an J2-1 ein Servo steckt.
   Tippe auf SETUP, dann auf OUTPUTS. Tippe auf das Feld unter PROTOKOLL und wähle
   SERVO PWM. Tippe dann auf J2-1. Das ist der Platz ganz links. Speichern musst
   du nicht, das macht die RCbench von selbst. Was die anderen Einträge
   bedeuten: [Was du bei PROTOKOLL wählst](Glossary-de.md#was-du-bei-protokoll-wählst).

   Fragt das Panel, ob es den Pin verschieben soll? Dann war der Platz für ein
   anderes Gerät angemeldet, zum Beispiel für einen Motorregler. Ziehe es ab und
   tippe auf PIN VERSCHIEBEN.
4. Tippe links oben auf OUTPUTS, dann auf SETUP. Du bist wieder auf der
   Startseite.

**Bis zu 4 Servos:** Tippe in Schritt 3 genauso auf J2-2, J2-3 und J2-4. Auf LIVE
bewegen sich dann alle zusammen. Sie bekommen dieselbe Spannung.

## Beispiel: ein Servo bewegen

![Die Startseite mit einem Rahmen um SERVO, daneben die Seite SERVO mit einem Rahmen um LIVE](img/de/first-servo-way.png)

Tippe auf SERVO, dann auf LIVE. Auf dieser Seite bewegst du ein Servo manuell.

![LIVE vor dem Einschalten: 1 zeigt auf SICHER, 2 auf J2-1 bei PORT, 3 auf SET V, 4 auf die grüne Taste SERVO EIN](img/de/first-servo-arm.png)

1. **Anschluss prüfen:** Rechts oben bei PORT steht J2-1. Steht dort etwas
   anderes, tippe darauf und wähle J2 SERVOAUSGÄNGE.
2. **Spannung einstellen:** Tippe auf SET V, gib 5,0 ein und tippe auf OK. 5,0V
   passen für die meisten Servos. Stelle nie mehr ein, als auf deinem Servo steht.
3. **Anstecken:** Stecke das Servo an den Servo-Port, auf den Platz ganz
   links, das Signalkabel nach oben.
4. **Servo einschalten:** Oben steht SICHER: Alles ist aus. Steht dort SIGNAL
   AUS, tippe darauf: Der Kasten nennt mögliche Gründe. Nimm die Finger vom
   Servo. Halte dann unten die grüne Taste SERVO EIN 2 Sekunden. Oben steht
   danach rot SERVO EIN. Das Servo bekommt seine Spannung und fährt in die
   Mitte.
5. ![LIVE, eingeschaltet: 1 zeigt auf SERVO EIN, 2 auf das gezeichnete Servohorn, 3 auf den Strom, 4 auf SERVO AUS, 5 auf STOP](img/de/first-servo-live.png)

   **Bewegen:** Lege den Finger auf das gezeichnete Servohorn und ziehe nach oben
   oder unten. Das echte Servo geht mit.
6. **Auf den Strom schauen:** Er steht unten bei STROM, in Ampere (A). Beim
   Fahren geht er hoch, im Stand wieder runter.
7. **Ausschalten:** Tippe unten auf SERVO AUS. Am Servo-Port liegt
   keine Spannung mehr.
8. **Abstecken:** Ziehe den Stecker vom Servo ab.

**Bleibt der Strom im Stand hoch?** Dann klemmt etwas, oder das Servo drückt
gegen einen Anschlag. Ein Servo hält seine Stellung, auch wenn du nichts tust.
Muss es sich dabei gegen etwas stemmen, braucht es viel Strom und wird warm.

**STOP** schaltet sofort alles aus. Danach hältst du STOP 2 Sekunden, dann geht
es weiter.

Bewegt sich nichts:
[Ein Servo an J2 bewegt sich nicht](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht).
Dein Servo braucht mehr als 6,0V:
[Mehr als 6,0V](Servo-de.md#mehr-als-60v).

### Läuft es ruhig?

![SWEEP, eingeschaltet: 1 zeigt auf die Taste SWEEP, 2 auf den Strom, 3 auf SERVO AUS](img/de/first-servo-sweep.png)

Auf der Seite SWEEP fährt das Servo von allein gleichmäßig hin und her. So siehst
du, ob es ruhig läuft, zum Beispiel nach einem Getriebetausch. Das Servo steckt
wieder am Servo-Port, ganz links.

1. Tippe links oben auf LIVE. Du bist wieder auf der Seite SERVO.
2. Tippe auf SWEEP. Bei PORT steht J2-1, bei SET V deine Spannung. War die
   RCbench inzwischen aus, steht dort wieder 6,0V: Stelle deine Spannung neu ein.
3. Halte unten SERVO EIN 2 Sekunden.
4. Tippe rechts auf SWEEP. Das Servo fährt los.
5. Schau und hör hin: kein Wackeln, kein Zittern, kein Haken. Springt es immer an
   derselben Stelle, ist meist das Poti defekt. Das ist ein kleiner Drehwiderstand
   im Servo. Er meldet der Elektronik, wo das Servohorn gerade steht.
6. Tippe auf SERVO AUS.

**Tipp:** Wie viel Strom normal ist, ist bei jedem Servo anders. Vergleiche es am
besten mit einem zweiten vom gleichen Typ.

### Hält es eine Wasserflasche?

![Ein Servo ist mit einer Schraubzwinge am Tisch befestigt. An seinem verlängerten Servohorn hängt eine volle Wasserflasche mit 1,5kg: Loch bei 2cm 3kg·cm, bei 5cm 7,5kg·cm, bei 10cm 15kg·cm](img/de/first-servo-load.png)

Verlängere das Servohorn mit einer gelochten Leiste, hänge eine volle
1,5-Liter-Flasche ein und lass SWEEP laufen. Rutscht oder springt das Servo nur
mit der Flasche, ist meist ein Zahn im Getriebe defekt.

Damit nichts kaputtgeht:

- **Loch:** Bleib unter der Stellkraft aus dem Datenblatt. Sie gilt für die
  Spannung, die daneben steht. Für ein kleines Servo nimmst du weniger Wasser.
- **Weg:** Stelle auf SWEEP unter OPTIONEN vor dem Einschalten Bereich auf 30%
  und Tempo auf 0,20Hz. Dann hebt es die Flasche langsam und nicht zu weit.
  Danach stellst du zurück auf 80% und 0,50Hz.
- **Reihenfolge:** Erst SERVO EIN halten, dann die Flasche einhängen, dann
  SWEEP. Zum Schluss auf PAUSE tippen, die Flasche abnehmen, dann SERVO AUS.
  Ohne Spannung hält das Servo die Flasche nicht.
- **Füße weg.** Bleibt das Servo stehen, drücke sofort STOP.

## Erweiterungen

Das alles brauchst du am Anfang nicht:

| Du willst | So geht es |
| --- | --- |
| messen, wie weit ein Ruder ausschlägt | mit dem Winkelmodul, einem kleinen Zusatzgerät: [Das Winkelmodul am Panel](Nodes-angle-de.md) |
| sehen, ob das Servo im Modell seinen Weg nutzt | auch mit dem Winkelmodul: [Passt mein Gestänge?](FirstLinkage-de.md) |
| die Einstellungen im Servo ändern | am Programmierport (J1), mit einem programmierbaren Servo: [KST und Chaservo](ServoProgrammer-de.md), [Hitec](HitecProgrammer-de.md) |
| ein Etikett für dein Servo drucken | mit einem Etikettendrucker: [Druckerdateien für Etikettendrucker](Printers-de.md) |
| 9 weitere Servos anschließen | mit dem Servo Modul, ohne Kabel zur RCbench: [Das Servo Modul](RemoteServo-de.md) |

Was SERVO noch kann, zeigt die [Liste aller Kacheln](Servo-de.md#was-servo-noch-kann),
jede mit Bild.
