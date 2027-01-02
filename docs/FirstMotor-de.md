# Motor anschließen und testen

<sub>[English](FirstMotor.md) · **Deutsch**</sub>

Funktioniert mein Motor? Hier lässt du ihn manuell über das Panel laufen, regelst
das Gas und siehst, ob er ruhig und in die richtige Richtung dreht. Auf derselben
Seite stellst du auch Motorregler ein. Ein Zusatzgerät brauchst du nicht.

![Der Anschluss: Vom Motorregler gehen Signal und Minus an den Servo-Port (J2), Platz 2 von links. Der rote Draht bleibt frei und isoliert. Der Motor ist fest montiert, ohne Propeller. Der Akku kommt zuletzt an den Regler](img/de/first-motor-wiring.png)

**Das brauchst du:**

- die fertig aufgebaute RCbench mit ihrem Steckernetzteil
- einen Motor, fest auf einem Brett oder Motorträger verschraubt, **ohne
  Propeller**
- den passenden Motorregler (ESC). Der Motor ist schon angeschlossen.
- den Akku für den Regler. Er liefert den Strom für den Motor.

## Anschließen

Der Regler kommt an den **Servo-Port (J2)**, das ist von vorn gesehen der linke.
Er bekommt dort nur sein Signal, dasselbe wie sonst vom Empfänger. **Der Akku
bleibt ab**, bis er im Beispiel an der Reihe ist.

1. **Roten Draht frei machen:** Drücke am Servostecker des Reglers die kleine
   Lasche über dem roten Draht mit einer Nadel hoch und ziehe den Draht heraus.
   Umwickle seinen Kontakt mit Isolierband. Warum: Viele Regler geben auf dem
   roten Draht eine eigene Spannung für den Empfänger aus. Sie darf nicht an die
   RCbench kommen.
2. **Regler anstecken:** Stecke den Stecker auf den zweiten Platz von links. Das
   Signalkabel (orange, gelb oder weiß) kommt nach oben, Minus (braun oder
   schwarz) nach unten.

Warum der zweite Platz? Der erste, J2-1, gehört schon [deinem
Servo](FirstServo-de.md). So bleibt beides angemeldet. MOTOR EIN schaltet
nur den Motor ein, das Servo bewegt sich nicht.

## Einstellen

Das machst du nur beim ersten Mal. Die RCbench speichert es von selbst.

1. **RCbench einschalten:** Stecke das Steckernetzteil in die 230V-Steckdose,
   dann das USB-C-Kabel in die RCbench. Die Startseite erscheint.
2. ![Der Weg in 4 Schritten: SETUP auf der Startseite, OUTPUTS, Protokoll MOTOR PWM, J2-2](img/de/first-motor-outputs.png)

   **Platz anmelden:** Damit weiß die RCbench, dass an J2-2 ein Motorregler
   steckt. Tippe auf SETUP, dann auf OUTPUTS. Tippe auf das Feld unter PROTOKOLL
   und wähle MOTOR PWM. Tippe dann auf J2-2.

   **Nimm für einen Motorregler nie SERVO PWM:** Ein Servo fährt beim Einschalten
   in die Mitte, für den Regler wäre das Halbgas.

   Fragt das Panel, ob es den Pin verschieben soll? Dann war der Platz für ein
   Servo angemeldet. Ist dort keins mehr angesteckt, tippe auf PIN VERSCHIEBEN.
3. Tippe links oben auf OUTPUTS, dann auf SETUP. Du bist wieder auf der
   Startseite.

## Beispiel: Dreht mein Motor richtig herum?

Zum Beispiel nach dem Anlöten neuer Stecker.

![Der Weg: MOTOR & ESC auf der Startseite antippen, danach steht bei ZIEL J2-2](img/de/first-motor-way.png)

1. **Seite öffnen:** Tippe auf MOTOR & ESC. Rechts bei ZIEL steht J2-2.
2. **Akku anstecken:** Hände und Kabel weg vom Motor, dann den Akku an den Regler
   stecken. Der Regler darf dabei piepen: Er hat noch kein Signal.
3. ![LIVE vor dem Einschalten: 1 zeigt auf SICHER, 2 auf J2-2 bei ZIEL, 3 auf die grüne Taste MOTOR EIN](img/de/first-motor-arm.png)

   **Einschalten:** Oben steht SICHER: An der RCbench ist alles aus. Der Akku am
   Regler zählt nicht dazu. Steht dort SIGNAL AUS, tippe darauf: Der Kasten
   nennt mögliche Gründe. Das Gas steht auf 0. Halte unten MOTOR EIN
   2 Sekunden. Oben steht dann rot MOTOR EIN. Der Regler bekommt Gas 0 und
   bestätigt das meist mit Tönen. Warte sie ab.
4. ![LIVE, eingeschaltet: 1 zeigt auf MOTOR EIN, 2 auf den Balken GAS, 3 auf MOTOR AUS, 4 auf STOP](img/de/first-motor-live.png)

   **Gas geben:** Ziehe den Balken bei GAS langsam nach rechts, bis der Motor
   läuft. `-1` und `+1` ändern das Gas um 1%.
5. **Hinschauen und hinhören:** Dreht er so herum, wie dein Propeller es braucht?
   Läuft er gleichmäßig, ohne Ruckeln?
6. **Ausschalten:** Tippe auf MOTOR AUS. Das Signal ist sofort weg, der
   Motor läuft aus.
7. **Akku abziehen,** und zwar als Erstes. MOTOR AUS schaltet nur das Signal
   aus: Solange der Akku steckt, hat der Regler Spannung.
8. **Falsche Richtung?** Tausche zwei der drei Motorkabel und fang wieder bei
   Schritt 1 an.
9. **Regler abstecken,** wenn du fertig bist.

**STOP** schaltet sofort alles aus, nicht nur den Motor. Danach hältst du STOP 2
Sekunden, dann geht es weiter.

**Was sonst noch ausschaltet:** Verlässt du die Seite oder reißt die Verbindung
zwischen Panel und Carrier ab, geht das Signal von selbst aus. Beim nächsten
Einschalten beginnt das Gas immer bei 0.

**Im Browser** ist manches anders: J2-2 ist dort schon für ein Servo angemeldet,
bei ZIEL steht J2-1, und MOTOR EIN funktioniert nicht.

## Erweiterungen

- **Drehzahl:** Kann dein Regler DShot (ein digitales Signal), wähle auf OUTPUTS
  statt MOTOR PWM den Eintrag DSHOT300 BIDIR. Dann meldet er die Drehzahl über
  dasselbe Kabel. Stelle dazu auf MOTOR & ESC unter OPTIONEN die Motorpole ein:
  Zähle die Magnete der Glocke. Beispiel: 14 Magnete, also 14.
- **Spannung, Strom und Leistung:** Dafür brauchst du das
  [Leistungsmodul](Nodes-de.md#das-leistungsmodul). Es ist ein kleines Messgerät,
  kommt zwischen Akku und Regler und sendet seine Werte per Bluetooth. Ohne das
  Modul stehen dort Striche. Beispiel: Du siehst, welcher von zwei Motoren bei
  gleichem Gas mehr Strom zieht.
- **Aufzeichnung:** Steckt eine SD-Speicherkarte im Panel, wird jeder Lauf von
  selbst gespeichert. Du findest ihn unter [LOGS](Screens-bench-de.md#logs).
- **Regler einstellen:** Unter PROGRAMMIEREN änderst du die Einstellungen im
  Motorregler. [Welcher Regler, welche
  Zeile?](Screens-bench-de.md#den-motorregler-einstellen)
- **Propeller auswuchten:** Dafür brauchst du das Auswuchtmodul.
  [Propeller auswuchten](FirstBalance-de.md)

### Genauer

- MOTOR PWM ist ein Puls von 1000us bei Gas 0 bis 2000us bei Vollgas, 50-mal in
  der Sekunde. Beide Enden stellst du unter OPTIONEN ein.
- MOTOR & ESC schaltet keine Versorgung. Solange der PD mini aus ist, legt die
  RCbench keine Spannung an die mittlere Reihe von J2.
- Bei MOTOR AUS bleibt die Signalleitung auf 0V, ohne Pulse. Beim Ausschalten
  und bei STOP enden die Pulse ohne Rampe. Wie schnell ein Regler danach den
  Motor abschaltet, bestimmt der Regler; gemessen ist es nicht.
- Hört der IOmcu, der Steuerchip auf dem Carrier, 200ms lang nichts vom Panel,
  schaltet er selbst alle Ausgänge aus.
- Beim älteren Carrier V1 steckt der Stecker
  [umgekehrt](Carrier-de.md#die-stecker-j1-und-j2): Signal nach unten.
- Eine von Hand verdrahtete RCbench hat kein J2. Dort wählst du auf OUTPUTS den Pin.
- Alles über die Seite: [Motor & ESC](Screens-bench-de.md#motor--esc). Wie die
  RCbench anhält: [Sicherheit](Safety-de.md).

**Etwas klappt nicht?**

- Der Regler piept nach MOTOR EIN weiter, der Motor bleibt stehen:
  [Problem 69](Problems-de.md#der-esc-piept-nach-motor-ein-und-der-motor-läuft-nicht-an).
- Der Motor läuft, aber die Drehzahl fehlt:
  [Der ESC läuft und zeigt keine Telemetrie](Problems-de.md#der-esc-läuft-und-zeigt-keine-telemetrie).
- Bei ZIEL steht KEIN MOTOR-PIN: [Melde den Platz noch einmal an](#einstellen).
