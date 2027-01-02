# Gespeicherte Messungen ansehen

<sub>[English](FirstLogs.md) · **Deutsch**</sub>

Wie viel Strom hat mein Servo vorhin gezogen? Die RCbench schreibt jede Messung
von selbst auf eine SD-Speicherkarte. Auf der Seite LOGS siehst du sie dir als
Kurve an, vergleichst sie mit anderen und holst sie auf den Computer. Einstellen
kannst du, was aufgezeichnet wird und in welchen Ordner.

![LOGS mit 5 Nummern: Ordner, Aufzeichnung, ÖFFNEN, FILES, OPTIONEN](img/de/menu-logs.png)

## Anschließen

Hier wird nichts angesteckt. Du brauchst nur eine **microSD-Karte** im Panel. Eine
neue Karte passt so, wie sie aus der Packung kommt, von 4GB bis 2TB. Eine kleine
reicht: Eine Minute Messung braucht weniger als 0,2MB. Liest das Panel eine
Karte nicht, kann es sie formatieren:
[Die Karte lesbar machen](FirstSetup-de.md#die-sd-karte-leeren-oder-lesbar-machen-sd-card).

![Die Rückseite des Panels, der Schlitz TF Card ist vergrößert](img/de/first-logs-card.png)

Der Schlitz sitzt auf der Rückseite des Panels, neben dem Aufdruck TF Card. Im
fertigen Gehäuse ist er verdeckt. Baust du die RCbench gerade erst, schiebe die Karte
in den Schlitz, solange das Panel offen liegt. Ist das Gehäuse schon zu:

1. Ziehe alles ab, was am Servo-Port und am Programmierport steckt, dann das
   Steckernetzteil.
2. Löse hinten die 4 Schrauben, die das Panel halten.
3. Hebe das Panel nur so weit an, wie die Kabel locker bleiben.
4. Schiebe die Karte ganz in den Schlitz.
5. Setze das Panel wieder ein:
   [Alles ins Gehäuse einbauen](BuildBench-de.md#8-alles-ins-gehäuse-einbauen),
   Punkte 6 und 7.

## Einstellen

Du musst nichts einstellen und nichts speichern. Ab Werk ist beides an:

- **Auto-Aufzeichnungen:** Die Aufzeichnung beginnt, wenn du Servo oder Motor
  einschaltest oder auf SUPPLY das Netzteil. Sie endet beim Ausschalten. Ordner BENCH.
- **Testaufzeichnungen:** Jeder TEST, LIMIT RUN und RUDER AUTO schreibt sein
  Ergebnis auf. Ordner USER.

Willst du eines davon nicht, tippe auf LOGS unten auf OPTIONEN, stelle es auf AUS und
tippe auf SPEICHERN.

Der Anfang des Namens sagt, was lief: SERVO, MOTOR oder SUPPL (Netzteil). Die Zahl
dahinter zählt hoch.

## Beispiel: Wie viel Strom zieht mein Servo höchstens?

Du lässt ein Servo etwas heben, zum Beispiel eine
[volle Wasserflasche](FirstSweep-de.md#beispiel-eine-wasserflasche-heben), und liest
danach den höchsten Strom ab. Wie das Servo an den Servo-Port (J2) kommt, zeigt
[Servo anschließen und testen](FirstServo-de.md).

1. **Messen:** Lass das Servo auf SWEEP ein paar Mal hin und her fahren. Tippe
   auf SERVO AUS. Damit ist die Messung gespeichert.
2. Tippe links oben auf SWEEP, dann auf SERVO. Du bist auf der Startseite.
3. ![Der Weg: LOGS auf der Startseite, dann die Messung und ÖFFNEN](img/de/first-logs-open.png)

   **Öffnen:** Tippe auf LOGS. Deine Messung steht ganz oben. Tippe auf sie, dann
   auf ÖFFNEN. Die Kurve erscheint.
4. ![Die Kurve: 1 zeigt auf das Kästchen current, 2 auf die höchste Stelle der rosa Kurve, 3 auf den Wert dort, 4 auf ZURÜCK](img/de/first-logs-peak.png)

   **Kurve lesen:** Von links nach rechts läuft die Zeit. Jede Farbe ist ein
   Messwert: pulse (Impuls), angle (Winkel), current (Strom), voltage (Spannung).
   Das Kästchen darüber hat dieselbe Farbe. Der Winkel kommt von einem
   Zusatzgerät. Ohne das Gerät fehlt er.
5. **Höchsten Strom ablesen:** Im Kästchen current stehen klein der kleinste und
   der größte Wert. `0.1..1.1` heißt: höchstens 1,1A. Heißt das Kästchen bei dir
   `ch1 current`, ist es auch der Strom.
6. **Die Stelle finden:** Tippe auf die höchste Stelle der rosa Kurve. Groß im
   Kästchen steht dann der Wert genau dort. Mit `<` und `>` gehst du in kleinen
   Schritten weiter.
7. **Schließen:** Tippe auf ZURÜCK. Die Datei bleibt auf der Karte.

Im Bild ist der Strom beim Heben hoch und beim Ablassen niedrig. Jede Kurve füllt die
ganze Höhe, auch wenn sich ihr Wert kaum ändert: Die gelbe Spannung sinkt hier nur um
0,05V. Die RCbench
schreibt etwa 20 Werte in der Sekunde auf. Eine noch kürzere Spitze kann fehlen.

**Im Browser üben:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) liegt
auf LOGS nur eine Messung von einem Motor, `MOTOR001`. Öffnen, ablesen und die
beiden Linien funktionieren dort genauso. Eigene Messungen, WLAN und Bildschirmfoto
brauchen die echte RCbench.

## Erweiterungen

### Zwei Stellen vergleichen

![Die Linien A und B in der Kurve: 1 Linie A, 2 CURSOR, 3 Linie B, 4 die Zeit B-A](img/de/first-logs-cursors.png)

Mit zwei Linien, A und B, misst du, was dazwischen liegt. Das Panel nennt sie
CURSOR. Beispiel: Wie lange braucht das Servo für einmal hin und zurück?

1. Tippe auf eine Spitze der Kurve.
2. Tippe auf CURSOR. Die Linie B erscheint.
3. Ziehe B mit dem Finger auf die nächste Spitze.
4. Unten rechts steht bei `B-A` die Zeit dazwischen. In den Kästchen stehen die
   Werte bei A, bei B und der Unterschied.

ANALYSE zeigt für das Stück dazwischen den kleinsten, den größten und den mittleren
Wert. CURSOR noch einmal antippen, und B ist weg.

### Eine Datei auf den Computer holen

![WI-FI mit 5 Nummern: Netzwerk, Passwort, IP-Adresse, Zugangscode, WLAN AUS](img/de/first-logs-wifi.png)

Das funktioniert ohne Kabel. Die RCbench macht dafür ein eigenes WLAN.

1. Schalte Servo, Motor, Netzteil und PROG 5V aus. Tippe auf LOGS unten auf WI-FI, dann
   auf WLAN-HOTSPOT. Bleib auf dieser Seite, bis du fertig bist: Verlässt du sie, geht
   das WLAN aus.
2. Verbinde den Computer mit dem WLAN, das bei Netzwerk steht. Das Passwort steht
   darunter. Solange hat der Computer über dieses WLAN kein Internet.
3. Öffne den Browser und gib oben die IP-Adresse ein: `http://192.168.4.1/`
4. Gib den Zugangscode ein, der auf dem Panel steht.
5. ![Die Seite im Browser: 1 links deine Messung, 2 rechts die Ergebnisse, 3 HERUNTERLADEN](img/de/first-logs-download.png)

   **Datei wählen:** In der linken Spalte ist die neueste Messung schon markiert. Eine
   andere wählst du, indem du auf ihren Namen tippst. In der rechten Spalte stehen die
   Ergebnisse von TEST, LIMIT RUN und RUDER AUTO.
6. **Herunterladen:** Tippe auf HERUNTERLADEN.
7. Hast du alles, tippe auf dem Panel auf WLAN AUS.

Die Datei ist eine CSV-Datei, eine Tabelle als Text. Der
[Log-Viewer](https://subtilitas.github.io/rcbench/logs/) zeigt sie im Browser als
Kurve. Dafür brauchst du wieder Internet.

Du kannst auch die Karte in den Computer stecken. Bei geschlossenem Gehäuse ist das
WLAN einfacher.

### Ein Bildschirmfoto machen

![Zwei Bilder: 1 die leere Stelle oben in der Leiste, 2 die Taste SPEICH.](img/de/first-logs-shot.png)

Das funktioniert auf jeder Seite mit der Leiste oben. Auch hier muss die Karte im
Panel stecken.

1. Halte den Finger 1 Sekunde auf die leere Stelle oben, zwischen dem Namen der
   Seite und den runden Feldern. Oben erscheint kurz `Screenshot aufgenommen.`
2. Lass los. Das Bild erscheint klein, mit einem Namen wie SHOT0001. Ist ein
   Servo oder Motor eingeschaltet, kommt es erst nach dem Ausschalten.
3. Tippe auf SPEICH. Das Bild liegt auf der Karte im Ordner `screenshots`.

Auf den Computer holst du es wie eben. Tippe in der linken Spalte auf die Taste mit
BENCH/LOGS, dann auf die mit BENCH. Dann siehst du die ganze Karte. Tippe zweimal
auf `screenshots`, einmal auf dein Bild, dann auf HERUNTERLADEN.

### Kurz genannt

- **Bis zu 4 Messungen übereinanderlegen:** MEHR, dann VERGLEICH. So siehst du ein
  Servo vor und nach dem Fetten.
  [Dateien vergleichen](Screens-bench-de.md#bis-zu-4-dateien-vergleichen)
- **TABELLE:** rechnet für ein Servo die wichtigsten Zahlen aus, zum Beispiel
  mittleren und höchsten Strom.
  [Die Kennzahlen](Screens-bench-de.md#grafik--tabelle-die-kennzahlen-eines-laufs)
- **FILES:** Dateien umbenennen, kopieren und löschen.
  [FILES](Screens-bench-de.md#files)
- **Fremde CSV-Datei zeichnen:** Lege sie auf die Karte und öffne sie auf LOGS.
  Das Panel zeigt zuerst, welche Spalten es erkannt hat. Wähle bis zu 4 und tippe
  auf GRAFIK. [LOGS genauer](Screens-bench-de.md#logs-genauer)

**Etwas klappt nicht?**

- Die Liste ist leer: [Ein Lauf wird nicht aufgezeichnet](Problems-de.md#ein-lauf-wird-nicht-aufgezeichnet).
- Das Panel nimmt die Karte nicht:
  [Karte ohne FAT32 oder exFAT](Problems-de.md#karte-ohne-fat32exfat-setup--sd-card--karte-formatieren).
- Das WLAN lässt sich nicht einschalten:
  [Die Tasten auf WI-FI sind grau](Problems-de.md#die-tasten-auf-wi-fi-sind-grau).
