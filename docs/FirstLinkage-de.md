# Passt mein Gestänge?

<sub>[English](FirstLinkage.md) · **Deutsch**</sub>

Nutzt mein Servo seinen Weg? Ist das Servohorn zu lang, dreht das Servo für den vollen
Ausschlag nur ein kleines Stück. Dann verschenkt es Kraft, und das Spiel in seinem
Getriebe lässt das Ruder stärker wackeln. Die RCbench misst, wie viel von seinem Weg das
Servo nutzt, und sagt dir, welchen Hebel du änderst. Gut sind 80% bis 100%.

![Zwei Gestänge mit demselben Ausschlag von 20°. Oben ein langes Servohorn: Das Servo nutzt 44%, zu wenig. Unten das halbe Servohorn: 98%, gut. Die Teile: Servohorn auf dem Servo, Gestänge zum Ruder, Ruderhorn am Ruder](img/de/first-linkage-levers.png)

**Du brauchst dafür das [Winkelmodul](Nodes-angle-de.md), ein Zusatzgerät.** Es wird auf
das Ruder geklemmt und misst dessen Winkel.

**Was du noch brauchst:**

- ein Modell mit einem programmierbaren Servo von KST, Chaservo oder Hitec. Mit einem
  anderen Servo funktioniert es auch: [siehe Erweiterungen](#erweiterungen).
- Das Scharnier des Ruders liegt waagerecht. Für ein Seitenruder legst du das Modell auf
  die Seite.

## Anschließen

![Ein Servo steckt im Programmierport (J1), dem rechten Anschluss für Servos, auf dem Platz ganz links. Das orange Signalkabel ist oben](img/de/first-servo-program.png)

1. Ziehe im Modell den Akku ab und das Servokabel vom Empfänger.
2. Stecke das Servo in den **Programmierport (J1)**, auf den Platz ganz links. Das
   Signalkabel (orange, gelb oder weiß) ist oben. Nur beim älteren Carrier V1 kommt es
   nach unten.
3. Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die
   RCbench. Auf dem Panel erscheint die Startseite.

Das Winkelmodul liegt neben dem Modell bereit.

## Einstellen

Das machst du nur beim ersten Mal. Die RCbench merkt es sich.

1. Bereite das Winkelmodul vor:
   [Einmal vorbereiten, am Modul](Nodes-angle-de.md#einmal-vorbereiten-am-modul).
2. Mach es dem Panel bekannt:
   [Einmal mit dem Panel verbinden](Nodes-angle-de.md#einmal-mit-dem-panel-verbinden).

## Beispiel: ein Querruder mit 20° Ausschlag

**Das Servo in die Mitte stellen**

1. Schalte das Winkelmodul ein und lege es wieder neben das Modell. Es wird 2 Minuten
   lang warm.
2. Tippe auf der Startseite auf SERVO, dann auf LIVE. Tippe rechts oben auf PORT und
   wähle J1-1.
3. Nimm die Finger vom Ruder. Halte unten SERVO EIN 2 Sekunden. Das Servo fährt in die
   Mitte.
4. Klemme das Winkelmodul flach auf das Ruder, eine Kante parallel zum Scharnier.

**Den Lauf einstellen und starten**

5. Tippe links oben auf LIVE, dann auf RUDER AUTO.

   ![RUDER AUTO vor dem Start: 1 zeigt auf PORT, 2 auf SERVO, 3 auf WINKEL, 4 auf den Ausschlag bei 1000us und 2000us, 5 auf NULLPUNKT, 6 auf 2s HALTEN: SERVO EIN + START](img/de/first-linkage-set.png)

6. Tippe auf die Zeile SERVO und wähle deinen Hersteller. Tippe auf die Zeile WINKEL und
   wähle dein Winkelmodul.
7. Tippe auf `1000us` und gib 20 ein, dann auf `2000us` und gib 20 ein. So weit soll das
   Ruder nach jeder Seite ausschlagen.
8. Warte, bis das Winkelmodul 2 Minuten an ist. Solange es warm wird, verschiebt sich
   sein Winkel um bis zu 0,5°. Steht das Ruder gerade, tippe auf NULLPUNKT.
9. Steht unter BEREIT eine Zeile rot, tippe darauf: Das Panel sagt, was fehlt. Ist keine
   Zeile rot, halte `2s HALTEN: SERVO EIN + START` 2 Sekunden. Das Servo bewegt das
   Ruder mehrmals hin und her. Die RCbench schreibt die Endpunkte so ins Servo, dass das
   Ruder 20° erreicht. Am Ende schaltet sie alles aus, und links steht BESTANDEN.

**Das Ergebnis lesen**

10. Rechts erscheint WEG GENUTZT.

    ![WEG GENUTZT: 1 zeigt auf 44% ZU WENIG, 2 auf das Servohorn, 3 auf das Ruderhorn, 4 auf den Anteil nach der Änderung](img/de/first-linkage-result.png)

    Hier nutzt das Servo nur 44%. SERVOHORN 0.5x heißt: Hänge das Gestänge am Servohorn
    halb so weit von der Mitte ein. Oder du nimmst ein doppelt so langes Ruderhorn, 2.0x.
    Danach nutzt das Servo 98%.
11. Ziehe das Servo ab und ändere **einen** der beiden Hebel, nicht beide.
12. Stecke das Servo wieder an und beginne bei Schritt 1. Die RCbench misst das
    neue Gestänge und stellt das Servo dafür ein.

![Der Ablauf: RUDER AUTO laufen lassen. Steht links BESTANDEN? Nein: den Grund lesen und beheben, dann noch einmal. Ja: Steht rechts 80% bis 100%? Nein: einen Hebel so ändern, wie es auf dem Panel steht, und RUDER AUTO noch einmal laufen lassen. Ja: Das Gestänge passt](img/de/first-linkage-flow.png)

**SOLL NICHT ERREICHT** heißt: Der Anteil liegt über 100%. Das Servo dreht, so weit es
kann, und das Ruder kommt trotzdem nicht so weit. Dann muss das Servohorn länger oder das
Ruderhorn kürzer werden. Auch diesen Faktor nennt das Panel.

**KEIN BESSERER FAKTOR** heißt: Der nächste Schritt von 0,1x wäre nicht besser. Lass die
Hebel, wie sie sind.

**STOP** schaltet sofort alles aus. Danach hältst du STOP 2 Sekunden, dann geht es weiter.

## Erweiterungen

- **Ein Servo, das sich nicht programmieren lässt:** Das funktioniert, wenn sich das Ruder
  von 1000us bis 2000us frei bewegt. Stößt es vorher an, stimmt der Anteil nicht. Ist es
  frei, miss den Ausschlag am Servo-Port (J2), wie es
  [Messen, wie weit ein Ruder ausschlägt](FirstRudder-de.md) zeigt, mit den Tasten 1000us
  und 2000us. Stehen neben MAX beide Seiten, tippe auf WEG GENUTZT.
  [Genauer](Servo-de.md#weg-genutzt-auf-ruder)
- **Alle Ruder eines Modells:** MODELL geht von einem zum nächsten und zeigt nach jedem den
  genutzten Weg: [Modelle](Planes-de.md)
- **Wie gerechnet wird,** und was VOLLER WEG heißt: [Weg genutzt](Servo-de.md#weg-genutzt)
