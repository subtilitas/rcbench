# Spannung einstellen und ein Gerät versorgen

<sub>[English](FirstSupply.md) · **Deutsch**</sub>

Wie viel Strom braucht mein Gerät? SUPPLY ist das eingebaute Netzteil der RCbench.
Du stellst dort die Spannung ein und den höchsten Strom, der fließen darf. Dann
schaltest du ein und liest beides ab. Möglich sind 1V bis etwa 14V und höchstens 3A.

![Die geschlossene RCbench von vorn. Ganz links der Ausgang XT60 für andere Geräte, nie für einen Akku. Daneben der Eingang USB-C für das Steckernetzteil. Rechts der Servo-Port (J2) für Servos mit derselben Spannung wie XT60](img/de/first-supply-ports.png)

Die eingestellte Spannung liegt an zwei Stellen an: am **Servo-Port (J2)** und an
der **XT60-Buchse**. Los geht es hier mit dem Servo-Port.

## Anschließen

Du brauchst ein Servo. Es muss 5,0V vertragen; das steht auf dem Servo oder im
Datenblatt.

Stecke das Steckernetzteil in die 230V-Steckdose, dann das USB-C-Kabel in die RCbench.
Auf dem Panel erscheint die Startseite. An der RCbench steckt damit nur das
Steckernetzteil. Das Servo liegt bereit.

## Einstellen

Das machst du nur einmal. Hast du schon [ein Servo mit der RCbench
bewegt](FirstServo-de.md#einstellen), ist es erledigt.

![Der Weg in 4 Schritten: SUPPLY auf der Startseite, OPTIONEN, PD mini auf EIN, SPEICHERN](img/de/first-servo-supply.png)

1. Tippe auf der Startseite auf SUPPLY. Steht oben SIMULIERT, ist das Netzteil noch
   nicht freigegeben, und die Seite rechnet nur mit Beispielwerten.
2. Tippe auf OPTIONEN.
3. Schiebe die Liste nach oben, bis PD MINI kommt. So heißt das Netzteil auf dem
   Panel. Stelle PD mini auf EIN.
4. Tippe auf SPEICHERN. Ohne SPEICHERN ist die Einstellung nach dem Ausschalten weg.
5. Tippe einmal links oben auf SUPPLY. Oben steht dann ONLINE: Das Netzteil
   antwortet.

**Von selbst gespeichert wird hier nichts.** Spannung und Strom gelten, bis du die
RCbench ausschaltest. Danach stehen dort wieder 6,0V und 2,0A.

## Beispiel: ein Servo versorgen und den Strom ablesen

Auf dem Panel ist SUPPLY offen. Von der Startseite kommst du mit SUPPLY dorthin.

![SUPPLY vor dem Einschalten: 1 zeigt auf die Zahl bei SPANNUNG, 2 auf die Zahl bei STROMBEGRENZUNG, 3 auf die grüne Taste NETZTEIL EIN](img/de/first-supply-off.png)

1. **Spannung einstellen:** Tippe bei SPANNUNG auf die Zahl, gib 5,0 ein und tippe
   auf OK. Stelle nie mehr ein, als dein Gerät verträgt.
2. **Höchsten Strom prüfen:** Bei STROMBEGRENZUNG steht 2,00A. Das passt für ein
   Servo. Will ein Gerät mehr, lässt das Netzteil nur diesen Strom zu und senkt
   dafür die Spannung. Das schützt bei einem Kurzschluss.
3. ![Ein Servo steckt im Servo-Port (J2), dem linken Anschluss für Servos, auf Platz 1 ganz links. Das orange Signalkabel ist oben](img/de/first-servo-plugged.png)

   **Anstecken:** Der Ausgang ist noch aus, am Servo-Port liegt keine Spannung. Stecke
   das Servo an den Servo-Port (J2), auf den Platz ganz links. Das Signalkabel (orange,
   gelb oder weiß) kommt nach oben. Nur beim älteren Carrier V1 ist es
   [umgekehrt](Carrier-de.md#die-stecker-j1-und-j2).
4. **Einschalten:** Halte unten die grüne Taste NETZTEIL EIN 2 Sekunden. Sie wird
   rot und heißt dann NETZTEIL AUS.
5. ![SUPPLY, eingeschaltet: 1 zeigt auf 5.0V EIN in der oberen Leiste, 2 auf die Spannung, 3 auf den Strom, 4 auf NETZTEIL AUS, 5 auf STOP](img/de/first-supply-on.png)

   **Ablesen:** Oben steht rot 5.0V EIN: Die Spannung liegt an. Rechts steht bei
   SPANN. die gemessene Spannung, fast genau 5V. Bei STROM steht, was das Servo
   braucht.
6. **Ausschalten:** Tippe auf NETZTEIL AUS. Dann liegt keine Spannung an, und du
   kannst das Servo abziehen.

Das Servo bewegt sich hier nicht: SUPPLY gibt ihm nur Spannung, kein Signal. Darum
steht oben SIGNAL AUS. Es braucht so nur wenig Strom, im Bild 0,12A. Wie viel normal
ist, ist bei jedem Servo anders. Zum Bewegen nimmst du
[SERVO](FirstServo-de.md#beispiel-ein-servo-bewegen). Dort gilt dieselbe
eingestellte Spannung.

**Du verlässt die Seite?** Dann schaltet die RCbench den Ausgang aus. **STOP** schaltet
sofort alles aus. Danach hältst du STOP 2 Sekunden, dann geht es weiter.

**Im Browser ausprobieren:** In der
[RCbench im Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de) ist das
Netzteil schon freigegeben und ein Beispiel-Servo angesteckt. Beginne dort mit
Schritt 1 des Beispiels und lass Schritt 3 aus.

## Erweiterungen

### Ein anderes Gerät an der XT60-Buchse

Zum Beispiel: Wie viel Strom braucht die LED-Beleuchtung deines Modells?

Du brauchst ein Kabel mit XT60-Stecker. Plus und Minus müssen zu deinem Gerät passen.
**Stecke nie einen Akku an die XT60-Buchse.** Sie ist nur ein Ausgang.

1. Ziehe alles vom Servo-Port (J2) ab. Er bekommt dieselbe Spannung, und 12V sind für
   ein Servo zu viel.
2. Tippe auf der Startseite auf SUPPLY.
3. Stelle bei SPANNUNG ein, was auf der Beleuchtung steht, zum Beispiel 12,0V, und
   bei STROMBEGRENZUNG 1,0A.
4. Stecke das Kabel an und halte NETZTEIL EIN 2 Sekunden. Die LEDs leuchten, und bei
   STROM steht ihr Verbrauch.
5. Tippe auf NETZTEIL AUS und ziehe das Kabel ab. Stelle SPANNUNG wieder auf 5,0V und
   STROMBEGRENZUNG auf 2,0A, denn beides gilt auch für dein nächstes Servo.

Steht bei MODUS **CC**, will das Gerät mehr Strom, als du erlaubst. Bei **CV** bekommt
es deine Spannung.

### Eine Grenze gegen Vertippen

Tippe bei ausgeschaltetem Ausgang auf OPTIONEN. Stelle Spannung max zum Beispiel auf
6,00V und tippe auf SPEICHERN. Mehr nehmen SUPPLY und SERVO dann nicht an. Die anderen
Zeilen: [Netzteil, Optionen](Screens-bench-de.md#netzteil-optionen).

### Grafik und Tabelle

GRAFIK zeigt Spannung, Strom und Leistung der letzten 30 Sekunden. TABELLE zeigt
eingestellte und gemessene Werte nebeneinander. Steckt eine SD-Speicherkarte, zeichnet
die RCbench jeden Lauf auf: [Das Log](Screens-bench-de.md#das-log).

### Die RCbench mit einem Akku versorgen

Ohne Steckdose, zum Beispiel auf dem Flugplatz, versorgt ein 4S-LiPo-Akku die RCbench.
Dafür baust du ein eigenes Kabel mit Sicherung für den Eingang USB-C. Wie, zeigt
[Ein 4S-LiPo als Eingang](Carrier-de.md#ein-4s-lipo-als-eingang).

## Etwas klappt nicht?

- Oben steht ANTWORTET NICHT oder SIMULIERT:
  [Das Netzteil antwortet nicht](Problems-de.md#antwortet-nicht-oder-simuliert-schalte-in-pd-mini-ein-auf-supply)
- Der Ausgang bleibt nach dem Halten aus:
  [NETZTEIL EIN wirkt nicht](Problems-de.md#der-ausgang-bleibt-nach-dem-2s-halten-auf-ein-aus)
- Der Ausgang geht von allein aus:
  [Das Netzteil hat ausgeschaltet](Problems-de.md#das-alarmband-meldet-dass-der-pd-mini-oder-das-netzteil-seinen-ausgang-ausgeschaltet-hat)

Jede Einzelheit der Seite: [Netzteil](Screens-bench-de.md#netzteil).
