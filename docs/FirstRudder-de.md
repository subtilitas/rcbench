# Messen, wie weit ein Ruder ausschlägt

<sub>[English](FirstRudder.md) · **Deutsch**</sub>

Wie weit schlägt mein Ruder aus, und sind links und rechts gleich? Die Seite RUDER
bewegt das Servo im Modell und zeigt dazu den Ausschlag in Grad und in Millimetern.
So stellst du die Werte ein, die in der Anleitung deines Modells stehen. Du brauchst
dafür ein Zusatzgerät: das Winkelmodul.

![Ein Ruder steht nach oben. Das Winkelmodul ist am Ruder festgeklemmt. Der Ausschlag ist der Winkel in Grad. Die Hinterkante zeigt den Weg in Millimetern. Die Länge geht vom Scharnier bis zur Hinterkante](img/de/first-rudder-throw.png)

Das Winkelmodul sitzt auf dem Ruder und funkt seinen Winkel zum Panel. Die Millimeter
rechnet das Panel aus der Länge des Ruders aus.

![Ablauf: 1000us und 2000us antippen. Ändert sich der Winkel? Nein: Modul-Achse von X auf Y stellen und noch einmal. Ja: Ist er so groß, wie du willst? Nein: das Gestänge in ein anderes Loch hängen und noch einmal. Ja: Grad und mm aufschreiben](img/de/first-rudder-flow.png)

## Anschließen

Das Servo ist **im Modell eingebaut**, das Gestänge ist eingehängt. Du brauchst dazu:

- die RCbench mit ihrem Steckernetzteil
- das Winkelmodul mit der Klammer, die zur Dicke deines Ruders passt
- ein Lineal
- meist ein Servo-Verlängerungskabel bis zum Modell
- die zwei Enden, an denen dein Servo im Modell anstößt. Die misst du mit LIMIT RUN:
  [Finden, wo das Servo anstößt](FirstLimitRun-de.md). 1000us und 2000us sind der ganze
  Weg eines Servos, im Modell kann das Ruder vorher anstoßen.

1. Ziehe im Modell den Akku ab und das Servokabel vom Empfänger.
2. Lege das Modell so hin, dass das Scharnier des Ruders waagerecht liegt. Das Modul
   misst mit der Schwerkraft. Für das Seitenruder legst du das Modell auf die Seite.
3. Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die
   RCbench. Auf dem Panel erscheint die Startseite.

An der RCbench steckt damit nur das Steckernetzteil. Servokabel und Winkelmodul liegen
bereit.

## Einstellen

**Nur beim ersten Mal:**

1. Bereite den Servo-Port (J2) vor, wie es
   [Servo anschließen und testen](FirstServo-de.md#einstellen) zeigt.
2. Bereite das Winkelmodul vor:
   [Einmal vorbereiten, am Modul](Nodes-angle-de.md#einmal-vorbereiten-am-modul).
3. Verbinde es mit dem Panel:
   [Einmal mit dem Panel verbinden](Nodes-angle-de.md#einmal-mit-dem-panel-verbinden).

Die RCbench merkt sich das alles.

## Beispiel: der Ausschlag eines Querruders

![Der Weg: auf der Startseite SERVO antippen, auf der Seite SERVO RUDER antippen](img/de/first-rudder-way.png)

1. Schalte das Winkelmodul ein und klemme es flach auf das Ruder, eine Kante parallel
   zum Scharnier. Warte 2 Minuten. Solange es warm wird, verschiebt
   sich sein Winkel um bis zu 0,5°.
2. Tippe auf der Startseite auf SERVO, dann auf RUDER. Rechts oben bei PORT muss J2-1
   stehen. Steht dort etwas anderes, tippe darauf und wähle J2 SERVOAUSGÄNGE.
3. ![RUDER vor dem Einschalten: 1 zeigt auf die Zeile WINKEL, 2 auf LÄNGE 50mm, 3 auf SET V, 4 auf die grüne Taste SERVO EIN](img/de/first-rudder-ready.png)

   **Modul wählen:** Tippe rechts auf die Zeile WINKEL und wähle dein Modul. Die
   RCbench merkt es sich.
4. **Länge eingeben:** Miss mit dem Lineal vom Scharnier bis zur Hinterkante, zum
   Beispiel 50mm. Tippe auf das Feld neben LÄNGE, gib die Zahl ein und tippe auf OK.
   Ohne Länge siehst du nur Grad.
5. **Spannung:** Am Servo-Port stellst du sie selbst ein, von 1V bis etwa 14V. Tippe auf
   SET V, gib 5,0 ein und tippe auf OK. Nach jedem Einschalten
   der RCbench steht dort wieder 6,0V.
6. ![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

   **Anstecken:** Sieh nach, ob sich das Ruder frei bewegen kann. Stecke dann das Servo
   an den Servo-Port (J2), auf den Platz ganz links. Oben ist der Impuls (orange, gelb
   oder weiß), in der Mitte +, unten - (braun oder schwarz).
7. Halte unten SERVO EIN 2 Sekunden. Das Ruder geht in die Mitte.
8. ![RUDER, eingeschaltet: 1 zeigt auf NULLPUNKT, 2 auf 1000us, 3 auf 2000us, 4 auf den Ausschlag in Grad, 5 auf die Hinterkante in Millimetern, 6 auf MAX](img/de/first-rudder-live.png)

   **Null setzen:** Tippe auf NULLPUNKT, solange das Ruder in der Mitte steht. Der
   Ausschlag steht auf 0.
9. **Ausschlagen:** Stößt dein Servo vor 1000us oder 2000us an? Dann tippe mehrmals auf
   -10us bis zum unteren Ende, danach auf +10us bis zum oberen. Bei einem Panel mit
   Drehknopf drehst du ihn. Stößt es nicht an, tippe auf 1000us, warte, bis das Ruder
   steht, dann auf 2000us.
10. **Ablesen:** Neben MAX steht der größte Ausschlag auf beiden Seiten. Im Bild sind
    es 21,8° und 24,3°, an der Hinterkante 18,6mm und 20,6mm. + und - sagen nur, zu
    welcher Seite.
11. Tippe auf SERVO AUS und ziehe das Servo ab.

**Passt der Ausschlag nicht?** Zu groß: Hänge das Gestänge am Servohorn weiter innen
ein. Zu klein: weiter außen. Dann miss noch einmal. Kleine Unterschiede stellst du im
Sender ein.

**Und die andere Seite?** Klemme das Winkelmodul um, stecke das zweite Servo an und
mach ab Schritt 7 alles genauso, auch NULLPUNKT.

**Im Browser:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) kannst
du die Tasten ausprobieren. Ein Winkelmodul gibt es dort nicht, deshalb steht kein
Winkel da. Bei PORT steht dort J2-2.

## Erweiterungen

Das alles brauchst du am Anfang nicht:

- **Den Ausschlag ins Servo schreiben:** RUDER AUTO bewegt ein programmierbares Servo,
  misst dabei und stellt es so ein, dass das Ruder deinen Winkel erreicht:
  [AUTO-Endpoints](Servo-de.md#auto-endpoints).
- **Wofür ist die Taste WEG GENUTZT?** Sie sagt, ob Servohorn und Ruderhorn
  zueinander passen: [Passt mein Gestänge?](FirstLinkage-de.md)
- **Alle Ruder eines Modells nacheinander:** [Modelle](Planes-de.md)
- **Genauer über das Messen:** [Ruderausschlag](Servo-de.md#ruderausschlag)

**Etwas klappt nicht?**

- Der Winkel bleibt fast gleich, obwohl sich das Ruder dreht: Stelle SETUP > WIRELESS >
  WINKELMODUL > Modul-Achse von X auf Y.
- Das Modul erscheint nicht: [Das Winkelmodul am Panel](Nodes-angle-de.md).
- Es bewegt sich nichts:
  [Ein Servo an J2 bewegt sich nicht](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht).
