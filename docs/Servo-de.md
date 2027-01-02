# Servoverfahren

<sub>[English](Servo.md) · **Deutsch**</sub>

SERVO bewegt ein Servo, misst seinen Strom und stellt Servos ein.

Zum ersten Mal hier? [Servo anschließen und testen](FirstServo-de.md) zeigt es mit Bildern,
Schritt für Schritt.

## Wohin mit dem Servo: J1 oder J2?

![Die geschlossene RCbench von vorn, links mit dem Ausgang XT60 und dem Eingang USB-C. Rechts die beiden Anschlüsse für Servos: zuerst der Servo-Port (J2) zum Bewegen und Prüfen mit einstellbarer Spannung, daneben der Programmierport (J1) zum Ändern der Einstellungen im Servo, immer 5V. Beide vergrößert, die Plätze 1 bis 4 von links](img/de/first-servo-ports.png)

Von vorn gesehen sitzt J2 links und J1 rechts.

![Der Servostecker auf Platz 1, daneben die Plätze 2, 3 und 4. Oben: Impuls (Signal), orange, gelb oder weiß. Mitte: +, rot. Unten: Minus, braun oder schwarz](img/de/first-servo-pins.png)

**Servo-Port (J2):** Hier bewegst und prüfst du Servos. Die Spannung stellst du
ein.

**Programmierport (J1):** Hier änderst du die Einstellungen im Servo, zum
Beispiel die Mitte. Er hat immer 5V.

**Welche Spannung?** Sie steht im Datenblatt oder auf dem Servo. Stelle nie
mehr ein, als dort steht.

Weiter: [den Servo-Port einmal vorbereiten](FirstServo-de.md#einstellen),
dann [das Servo anstecken und
bewegen](FirstServo-de.md#beispiel-ein-servo-bewegen).

### Genauer

- Jeder Port hat 4 Plätze für Servostecker, von links nach rechts 1 bis 4. Das
  Panel nennt sie J2-1 bis J2-4 und J1-1 bis J1-4.
- Beim älteren Carrier V1 ist es umgekehrt: Signal unten, Minus oben
  ([V1 oder V2](Carrier-de.md#die-stecker-j1-und-j2)).
- **Servo-Port:** 1V bis etwa 14V. Alle Servos daran bekommen dieselbe Spannung,
  zusammen höchstens 3A. Jeden Platz meldest du einmal auf SETUP > OUTPUTS an.
- **Programmierport:** Es arbeitet nur der Platz, den du bei PORT auswählst. Zum
  Programmieren kommt auch ein HV-Servo (Hochvolt) hierher. Wie viel Strom er
  höchstens liefert, ist nicht gemessen.
- Ein Servo, das 5V verträgt, kannst du auch am Programmierport bewegen, ohne
  Vorbereitung: Tippe auf LIVE auf PORT und wähle den Platz, zum Beispiel
  `J1-1 PROG-PORT`.
- Ist J2-1 angemeldet, lässt sich J1-4 nicht auswählen (beim Carrier V1 J1-3).
  Nimm dann einen anderen Platz.
- Nach jedem Einschalten der RCbench steht SET V wieder auf 6,0V. SET A daneben
  ist der höchste Strom, ab Werk 2A.
- Bewegt sich nichts:
  [Ein Servo am Servo-Port](Problems-de.md#ein-servo-an-j2-des-rbmod-carriers-bewegt-sich-nicht),
  [ein Servo am Programmierport](Problems-de.md#ein-servo-an-j1-hat-keine-spannung).
- Eine von Hand verdrahtete RCbench hat kein J1 und J2: Dort wählst du die Pins
  auf SETUP > OUTPUTS, und auch die Programmierports hängen am PD mini.

Bei PORT wählst du auf dem Panel den Anschluss. Rechts daneben siehst du die
Stifte:

![Die Liste PORT auf LIVE: links die Auswahl J2 SERVOAUSGÄNGE und J1-1 bis J1-4, rechts daneben die Stifte von J1 und J2, Signal oben](img/de/servo-port-rbmod.png)

### Mehr als 6,0V

Moderne HV-Servos brauchen zum Beispiel 7,4V oder 8,4V. Dafür fragt das Panel
zweimal nach:

1. Tippe auf SET V und gib die Spannung ein. Das Panel zeigt NUR HV-SERVOS: Halte
   die Taste dort 2s.
2. Stecke das Servo an den Servo-Port. Noch liegt keine Spannung an.
3. Tippe auf die rote Zeile PD MINI. NUR HV-SERVOS erscheint noch einmal: Halte
   2s, dann liegt die Spannung an.
4. Halte SERVO EIN 2s. Weiter geht es wie auf
   [Servo anschließen und testen](FirstServo-de.md#beispiel-ein-servo-bewegen).

## Was SERVO noch kann

![Die Seite SERVO mit allen Kacheln](img/de/servo-hub-rbmod.png)

Der Plan sagt, womit du anfängst und wo das Servo jeweils steckt. Der grüne Rahmen
gilt für den Servo-Port (J2); der Programmierport (J1) braucht ihn nicht:

![Der Plan von SERVO. Vorher einmal, für den Servo-Port (J2): SUPPLY, OPTIONEN, PD mini EIN, SPEICHERN; dann SETUP, OUTPUTS, SERVO PWM, J2-1. Danach geht es von der Startseite zu SERVO und dort zu den Seiten. Zum Anfangen: LIVE, SWEEP. Prüfen und messen: TEST, LIMIT RUN. Servo einstellen: MODELL, KST, HITEC. Mit Zusatzgerät: RUDER, RUDER AUTO, SERVO MODUL. Dazu die Taste OPTIONEN. Neben jeder Seite steht, wofür sie ist und wo das Servo steckt](img/de/menu-plan-servo.png)

| Bild | Das machst du dort |
| --- | --- |
| ![LIVE mit gezeichnetem Servo, Strom und Spannung](img/de/servo-first-armed-rbmod.png) | **LIVE**: Servo manuell über das Panel bewegen und dabei Strom, Spannung und Steuersignal sehen. Anschluss: Servo-Port. [Servo anschließen und testen](FirstServo-de.md) |
| ![SWEEP mit der Taste SWEEP](img/de/servo-sweep-first-rbmod.png) | **SWEEP**: Das Servo fährt von allein hin und her. So siehst du, ob es ruhig läuft. Anschluss: Servo-Port. [Servo von allein laufen lassen](FirstSweep-de.md) |
| ![TEST mit dem Ergebnis BESTANDEN](img/de/servo-test-first-pass-rbmod.png) | **TEST**: Misst ein Servo nacheinander mit mehreren Spannungen, zum Beispiel nach einem Getriebetausch, und sagt am Ende, ob es bestanden hat. Anschluss: Servo-Port. [Servo automatisch prüfen](FirstServoTest-de.md) |
| ![LIMIT RUN mit beiden gefundenen Enden](img/de/servo-limrun-first-found-rbmod.png) | **LIMIT RUN**: Findet, wo ein eingebautes Servo anstößt. Anschluss: Servo-Port. [Finden, wo das Servo anstößt](FirstLimitRun-de.md) |
| ![RUDER mit dem Ausschlag in Grad und Millimeter](img/de/servo-rudder-first-armed-rbmod.png) | **RUDER**: Zeigt, wie weit ein Ruder ausschlägt, in Grad und in Millimetern. Anschluss: Servo-Port. Zum Messen brauchst du das Winkelmodul, siehe Extras. [Messen, wie weit ein Ruder ausschlägt](FirstRudder-de.md) |
| ![MODELL mit der Zeichnung eines Seglers und seinen Servos](img/de/plane-edit.png) | **MODELL**: Alle Servos eines Modells nacheinander einstellen und links mit rechts vergleichen. Anschluss: Programmierport, 4 Servos auf einmal. Du brauchst eine SD-Speicherkarte im Panel. [Modelle](Planes-de.md) |
| ![KST mit einem Servo am Programmierport](img/de/servo-kst-rbmod.png) | **KST**: Die Einstellungen auslesen und ändern, die in einem Servo von KST oder Chaservo gespeichert sind, zum Beispiel Mitte und Drehrichtung. Anschluss: Programmierport. [KST und Chaservo](ServoProgrammer-de.md) |
| ![HITEC mit einem ausgelesenen Servo](img/de/servo-hitec-read.png) | **HITEC**: Dasselbe für Servos von Hitec. Anschluss: Programmierport. [Hitec](HitecProgrammer-de.md) |

### Extras

Hierfür brauchst du Zusatzgeräte. Am Anfang lässt du sie weg.

| Bild | Das machst du dort |
| --- | --- |
| ![Der Bildschirm des Winkelmoduls mit dem Ausschlag](img/de/rnode-angle.png) | **Winkelmodul**: Ein kleines Gerät mit Bluetooth, das du ans Ruder klemmst. Es misst den Winkel. Mit dem Winkelmodul siehst du auf LIVE auch den gemessenen Winkel. [Das Winkelmodul](Nodes-angle-de.md) |
| ![RUDER AUTO vor dem Start](img/de/servo-rudder-auto-rbmod.png) | **RUDER AUTO**: Du gibst den gewünschten Ausschlag ein, die RCbench stellt ihn in einem Servo von KST, Chaservo oder Hitec ein. Anschluss: Programmierport, dazu das Winkelmodul. [Ausschlag einstellen lassen](#auto-endpoints) |
| ![SERVO MODUL mit den Plätzen S1 bis S9](img/de/snode.png) | **SERVO MODUL**: Ein Zusatzgerät mit 9 weiteren Plätzen für Servos, über Bluetooth. Die Servos steckst du an das Modul. [Das Servo Modul](RemoteServo-de.md) |
| ![Die Liste SERVO-ETIKETT](img/de/servo-label-rows.png) | **Etiketten und Scanner**: Jedes Servo bekommt eine Nummer. Ein Etikettendrucker druckt sie, ein Scanner liest sie wieder ein, und die RCbench ordnet die Ergebnisse dem Servo zu. Keine eigene Kachel: OPTIONEN auf der Seite SERVO. [Etiketten](#gelabelte-servos-ablage) |

Ab hier beschreibt die Seite jedes Verfahren im Einzelnen.

## Eingebaute mechanische Endlage

### Zweck

LIMIT RUN misst ein Servo im eingebauten Zustand. Bei einem KST-, Chaservo-
oder unterstützten Hitec-Servo am Programmierport kann er auch die eigenen
Weggrenzen des Servos verringern.

Im Sender gesetzte Endpunkte sind Schätzungen. Ein Servo, das gegen einen mechanischen Anschlag drückt, zieht
Blockierstrom, solange diese Stellung angefordert wird. Wo der Anschlag
liegt, hängt vom Einbau ab. Die beiden Enden des Ruderwegs unterscheiden
sich; miss deshalb beide.

### Verfahren

Die Suche schreitet von der Mitte nach außen, in Schritten von 10µs Pulsweite
(etwa 0,9° bei einem Servo mit 11µs je Grad Weg), bis 600µs von der Mitte
und nie über 500 oder 2500µs hinaus. Ein letzter Schritt unter 10µs erreicht
dieses Ende, so wird das Ende selbst gemessen.
Nach jedem Schritt wartet sie 120ms, bis das Servo steht, und mittelt den
Strom über 80ms. Solange die Fläche frei läuft, ist der Strom flach und
niedrig. Das Gestänge gilt als blockiert, wenn der Strom das 1,8-Fache des
Grundstroms im freien Lauf übersteigt und mindestens 0,15A darüber liegt. Die Suche stoppt beim ersten solchen Schritt. Als Endpunkt meldet sie
die letzte freie Pulsweite, um weitere 25µs zur Mitte zurückgenommen.

Der Grundstrom ist das Mittel der ersten 3 Stellungen: Mitte, 10µs und 20µs.
Bei 10µs und 20µs ist ein Strom über dem 1,8-Fachen des niedrigsten davor und 0,15A
darüber nur ein Verdacht. Ein Digitalservo kann in der Mitte mit 0,03A ruhen und nach
der ersten Bewegung mit 0,2 bis 0,45A halten. Die Suche misst dann die gespiegelte
Stellung auf der anderen Seite der Mitte, höchstens 20µs, und die verdächtige noch
einmal, je zweimal, über die Mitte und zurück; eine Prüfung dauert 1,0 bis 2,1s länger, und eine Seite kann zwei haben:

| Messung | Bedeutung |
| --- | --- |
| auf dieser Seite jedes Mal höher, im Mittel um mehr als 0,35A | blockiert |
| auf der anderen Seite ebenso hoch, oder einmal niedrig, wo er hoch war | der eigene Haltestrom des Servos; die Suche geht weiter |
| auf dieser Seite höher, um 0,35A oder weniger | kein Anschlag: eine einseitig belastete Fläche misst sich so; die Suche geht weiter |

Innerhalb von 20µs um die Mitte nicht gefunden: ein Anstieg um 0,35A oder weniger und
ein weicher Anschlag, dessen Strom über mehrere Stellungen steigt, weil jede den
Grundstrom hebt; Anschläge auf beiden Seiten; ein Anschlag, an dem die Fläche schon in
der Mitte liegt. In einer Simulation wird ein harter Anschlag mit 0,4A oder mehr über
dem Freistrom ab 0µs gefunden. Ein Gestänge, das über 45µs nachgibt, gilt bei einem
Anschlag bei 0 oder 5µs mit 0,4 bis 1,1A in 25 bis 28% der Suchen als frei. Eine Last allein
auf einer Seite von 0,35A oder mehr innerhalb von 10µs gilt als blockiert.
Stromkurven echter Servos neben der Mitte sind nicht aufgezeichnet.

Ein Endpunkt liegt nie jenseits der Mitte: blockiert das Gestänge innerhalb von 30µs,
ist er die Mitte selbst.

Am Prüfstand sucht der Endlagenlauf (`shared/servo/servo_limrun.c`) zuerst
die untere Seite, dann die obere. Wo, hängt vom Ziel ab:

| PORT | Zuerst gelesen | Suche |
| --- | --- | --- |
| ein SERVO-PWM-Pin auf OUTPUTS | nichts | PULS MITTE bis PULS MIN und PULS MAX |
| PROG-PORT, KST/CHASERVO | eine Lesesitzung der [Servoprogrammierung](ServoProgrammer-de.md) | NEUTRAL des Servos bis zu seinem eigenen PULSE LOWER und PULSE UPPER, nie darüber hinaus |
| PROG-PORT, NUR SUCHEN, ein Servo, das nicht antwortet | dieselbe Sitzung, vergeblich | PULS MITTE bis PULS MIN und PULS MAX |

Speist die [Durchleitung des
Empfängers](Receivers-de.md#empfänger-auf-pwm-ausgängen) einen Ausgang, lehnt
jede SERVO-Funktion das Einschalten für jedes Ziel ab mit
`PWMnn wird von der Empfängerdurchleitung gesteuert. Erst ausschalten.`: LIVE,
SWEEP, TEST, LIMIT RUN, RUDER und RUDER AUTO, in ihren BEREIT-Karten und im
2s-Halten SERVO EIN + START. Eingeschaltet wird je Rolle für die ganze Bank,
daher wird auch ein PROG-Port als Ziel abgelehnt: die Oberflächen-Rolle wird,
solange ein Ausgang gespeist wird, auf RECEIVER gesetzt. Ein Tor entscheidet für
alle (`servo_arm_refusal()`, es hält auch die Ablehnung des Node-Ziels). Ein
Einschalten von SERVO, das gefragt oder gehalten ist, wenn der Empfänger zu
speisen beginnt, endet mit SERVO AUS und demselben Text im Alarm; was RECEIVER
eingeschaltet hat, bleibt EIN. Der IOmcu lehnt außerdem ein HALTEN auf einem
gespeisten Kanal ab.

Der Abstand zu diesem Ende ersetzt die 600µs. Der Strom wird in Fenstern von 50ms am zugeordneten INA3221-Kanal
gemessen; jede Stellung dauert deshalb 250ms. Vor jeder Suche
und vor jeder Sitzung fährt das Servo mit der Rampe unten in die Mitte und
wird dort 1000ms gehalten, gezählt ab dem letzten Puls der Rampe: die
Bewegung muss vor der Messung des Grundstroms abgeschlossen sein.

#### Die Rampe der Fahrten eines Laufs

LIMIT RUN und RUDER AUTO fordern jede Fahrt als Rampe an: das Größere von
PULS MITTE - PULS MIN und PULS MAX - PULS MITTE in 1,0s, höchstens 500us in
1,0s (`shared/servo/servo_ramp.c`), an den Ausgängen des Prüfstands und am Port
eines Servo Moduls, mit jeder Winkelquelle. Ein auf das Ruder geklemmtes
Winkelmodul wiegt 74g; nach einer Schätzung hält ein voller Ausschlag in
1,0s oder mehr an einem 2m-Modell mit einer Reibung von 0,2 an der Klemme,
ein Sprung mit der eigenen Geschwindigkeit des Servos nicht. Beides ist
nicht gemessen.

| Regel | Wert |
| --- | --- |
| Rate | STANDARD PWM, WIDE und HELI CYCLIC 500us in 1,0s, HELI TAIL 760 350us, NARROW 760 100us: ein schmales Profil dreht das Servo mit weniger us gleich weit. RUDER AUTO braucht 1000 bis 2000us, seine Rate ist daher bei jeder RESERVE 500us in 1,0s |
| Pulse | höchstens alle 20ms einer, bei 500us in 1,0s 10us weiter |
| der erste Puls einer Fahrt | 10us sofort, bei jeder Rate; damit verlässt das Servo einen Anschlag |
| ein später Frame | der nächste Puls holt höchstens 50ms auf, 25us bei 500us in 1,0s; der Rest verlängert die Fahrt |
| am Port eines Servo Moduls | der Seitentunnel trägt je Auftrag einen Puls (30 bis 100ms, berechnet), daher liegt ein Puls bei 40ms je Auftrag bis zu 50us vom vorigen |
| die Stellungen der Suche | je ein Schritt von 10us sofort, bei jeder Rate |
| was ab dem letzten Puls der Rampe zählt | die 1000ms in der Mitte, die 40s einer Suche und Ruhezeit, Einschwingfenster und Wartezeit einer Messung von RUDER AUTO |
| der Schutz | gilt während einer Rampe wie in jeder Phase; kein Fenster einer Rampe geht in den Freistrom ein |
| GEFUNDEN, FREI, BESTANDEN | der Lauf endet 200ms nach der Rampe zurück auf PULS MITTE (Phase `ZUR MITTE`). Auf diesem Weg wird nichts gemessen: eine ausgefallene Winkelquelle beendet nichts. STOP, LAUF BEENDEN, SERVO AUS, eine verlorene Verbindung oder eine geschaltete oder neu eingestellte Versorgung schaltet dort alle Ausgänge sofort aus und behält das Ergebnis, ohne ZURÜCKSPIELEN dafür anzubieten: die Karte zeigt `AUF DEM RÜCKWEG BEENDET`, der Bericht `Hinweis:         auf dem Rückweg zu PULS MITTE beendet - STOP; das Ergebnis gilt`. Ein Fehler beendet den Lauf dort als ABGEBROCHEN |
| STOP, LAUF BEENDEN, SERVO AUS, NICHT BESTANDEN, jeder Fehler | der Puls endet, wo er steht, im selben Schritt, und das Ausschalten wird angefordert; danach geht nichts von der Rampe hinaus |

Was keine Rampe erreicht: die eigene Bewegung des Servos auf PULS MITTE, wenn
das Einschalten den Puls bringt. Nach einer Sitzung des Programmierers stand das
Servo vor dem Ausschalten auf PULS MITTE und bewegt sich nur um das, was es ohne
Strom verloren hat. Beim Einschalten durch SERVO EIN + START und beim ersten
Einschalten nach einem Lauf, der mit STOP, NICHT BESTANDEN oder einem Fehler
endete, fährt es von dort, wo es steht, mit seiner eigenen Geschwindigkeit.

Klemme ein Winkelmodul für LIMIT RUN und RUDER AUTO in dieser Reihenfolge an:

1. Halte SERVO EIN auf LIVE, das Ruder noch frei. Das Servo fährt mit seiner
   eigenen Geschwindigkeit auf PULS MITTE.
2. Klemme das Modul an, sobald das Servo dort steht.
3. Öffne den Bildschirm des Laufs. Das Verlassen von LIVE schaltet SERVO aus;
   das Servo bekommt keinen Puls und bleibt stehen. Setze für RUDER AUTO
   NULLPUNKT.
4. Halte SERVO EIN + START.

Nimm das Modul nach STOP, NICHT BESTANDEN oder einem Fehler vor dem nächsten
Einschalten ab und beginne wieder bei Schritt 1.

Der automatische Test misst die Geschwindigkeit des Servos und fordert
Sprünge an, auch mit WINKELQUELLE NODE.

Dauer: der Host-Test begrenzt eine vollständige Suche gegen das modellierte
Servo auf unter 12s. Ein Lauf am Prüfstand ist nicht gemessen.

### Starten

![LIMIT RUN an einem PROG-PORT hinter einem PD mini, SERVO AUS: PD MINI an, START schaltet ein, das Halten angeboten](img/de/servo-limrun-ready.png)

Der Endlagenlauf hat einen eigenen Bildschirm im Rahmen jedes
SERVO-Funktionsbildschirms. Der Bildschirm steht in
`shared/ui/servo_run/servo_limit_panel.c`, seine linke Karte in
`shared/ui/servo_run/servo_limit_card.c`, seine Karte BEREIT in
`shared/ui/servo_run/servo_limit_ready.c` und `shared/ui/servo_run/servo_ready.c`.

- Die linke Karte hält die Moduszeile, die Ausgangszeile, UNTERES ENDE
  und OBERES ENDE und die Zustandszeilen. Die Moduszeile lautet `SUCHEN +
  PROGRAMMIEREN, SERVOPULSE 1000-2000` oder `NUR SUCHEN`. Die Ausgangszeile
  nennt, was der Lauf treibt und liest: `AUSGANG GPIO 13 PROG-PORT 1,
  STROM INA3221 0x41 CH2`, oder an den Ausgängen des Prüfstands `AUSGANG
  GPIO 2 SERVO PWM, STROM INA3221 0x40 CH1`. Der Kanal ist der, der in
  SETUP > SENSORS das Ziel des Testers überwacht, der niedrigste mit Shunt
  auf einem bestückten Baustein; `STROM INA3221`, solange keiner es tut.
- UNTERES ENDE und OBERES ENDE, je 295 x 96px: das Ende, das der letzte
  Lauf zuerst fand, in us; `FREI`, wo er vor PULS MIN oder PULS MAX keinen
  Anschlag fand; `-` vor dem ersten Lauf.
- Die Zustandszeilen ab y 178 der Karte, 24px Abstand: Titel und Schritt
  des Laufs, während er läuft, etwa `LIMIT RUN, 6 VON 8 WERTEN` und
  `KONTROLLE UNTERES ENDE 1350us`; sonst der Schritt der Startfolge, oder der
  Fehler der letzten Startfolge, oder warum das Halten gesperrt ist; warum
  der gewählte Modus nicht angeboten wird; das letzte Ergebnis; der
  Hinweis des Modus.
- OPTIONEN öffnet die Liste des Laufs: MODUS (NUR SUCHEN oder SUCHEN +
  PROGRAMMIEREN), SERVO (KST/CHASERVO, HITEC D-SERIE oder HITEC KLASSISCH, der
  Programmierer, an den die Sitzungen des Laufs gehen,
  [Hitec-Servos](#hitec-servos)), SERVOPULSE (BEHALTEN oder 1000-2000), STROM,
  Warten vor PWM des Programmierers, den Namen des Prüflings, die Notiz zum Lauf
  und die Testaufzeichnungen. STROM ist SET A von SUPPLY ([Die Strombegrenzung
  des Laufs](#die-strombegrenzung-des-laufs)). Name und Notiz sind die des Hubs,
  die Testaufzeichnungen die von SETUP > SD CARD: je eine Einstellung, welche
  Liste sie auch setzt; die Karte BEREIT hat keinen Platz für eine Zeile LOG.
  Der Lauf programmiert mit 5,0V und hat keine Zeile für die Spannung ([Die 5,0V
  des Laufs](#die-50v-des-laufs)) und keine für den Programmierstrom: kein Lauf
  wendet ihn an. Mit SERVO auf HITEC D-SERIE folgt unter SERVO der
  Hitec-D-Empfang (PULL-UP oder PRECHARGE), dieselbe gespeicherte Einstellung
  wie auf der [HITEC-Seite](HitecProgrammer-de.md). An den Ausgängen des
  Prüfstands sind MODUS, SERVO und SERVOPULSE gesperrt mit
  `Nur an einem PROG-PORT: wähle einen mit PORT`. SERVOPULSE ist gesperrt,
  solange SERVO auf HITEC steht. MODUS beginnt bei NUR SUCHEN, SERVOPULSE bei
  BEHALTEN. Die Liste schließt, wenn SERVO oder MOTOR eingeschaltet wird oder
  die Startschritte beginnen.
- SERVO ist die eigene gespeicherte Einstellung des Endlagenlaufs
  (`lim_family`), KST/CHASERVO, bis eine andere gewählt wird. Ein Tippen
  auf die Zeile SERVO der Karte BEREIT oder der Liste öffnet die drei
  Einträge; eine Wahl wird sofort gespeichert. RUDER AUTO hat seine
  eigene (`rauto_family`): eine Wahl auf einem Bildschirm lässt die des
  anderen stehen. Das Öffnen der KST- oder HITEC-Programmierung und die
  SERIE der HITEC-Seite ändern keine von beiden. Eine Wahl wird
  abgelehnt, solange SERVO oder MOTOR EIN ist, ein Lauf oder eine
  Startfolge läuft oder eine Programmierung den Port hält.
- Die Karte BEREIT an der Stelle der Ausgangskarte, zehn Zeilen zu 30px
  von y 96 bis y 396, 4px über der Schienenzeile: PORT, SERVO, MESSGERÄT,
  WINKEL, SCHIENE, BEREICH, PROGRAMMER, die Versorgung, PORT-PWM und SIGNAL,
  je ein [Zeichen](Screens-bench-de.md#die-zeichen-einer-ready-zeile), die
  Bezeichnung und der Zustand. WINKEL nennt die Winkelquelle und verweigert
  nichts: ein Haken, solange der Lauf einen Winkel liest, ein Strich und
  `AS5600 AUS` bei ausgeschalteter Quelle, ein Dreieck und `AS5600 KEIN
  MESSWERT`, `IMU X+ KEIN MESSWERT` oder `NODE X+ KEIN MESSWERT`, solange eine eingeschaltete
  Quelle keinen liefert: der Lauf misst dann [keine Winkel](#eine-stumme-winkelquelle). Die Versorgungszeile heißt PROG 5V am Programmierport des
  rbmod-Carriers, PD MINI, wo ein PD mini das Servo speist, sonst
  VERSORGUNG. PROG 5V zeigt `EIN 5.0V` und PD MINI `EIN 5.0V 2.00A`,
  die 5.0V des Laufs und SET A von SUPPLY, `EIN BEI START 2.00A`, solange
  das Halten es einschaltet; ist es mit einer anderen Spannung an,
  steht diese da, `EIN 7.4V 2.00A`, und das Halten stellt 5.0V ein. VERSORGUNG zeigt die mittlere Spannung der Schiene.
  SCHIENE und VERSORGUNG zeigen `KEIN MESSWERT` hinter einem Dreieck,
  solange der INA3221 schweigt: was die Schiene speist, kann an sein. An den Ausgängen des Prüfstands zeigt
  SERVO `NUR SUCHEN` in Grau, PROGRAMMER und PORT-PWM `--`.
- Ein Tippen auf PORT öffnet die PORT-Auswahl; auf WINKEL die
  [Liste WINKELQUELLE](#winkelquelle); auf BEREICH das Servoprofil, die
  Liste des Hubs, mit PULS MIN im Blick, nur bei SERVO AUS; auf SERVO die Auswahl
  SERVO, KST/CHASERVO, HITEC D-SERIE und HITEC KLASSISCH über der linken
  Spalte, an den Ausgängen des Prüfstands nennt das Band `SERVO:
  Nur an einem PROG-PORT: wähle einen mit PORT`; auf ein rotes MESSGERÄT
  öffnet es SETUP > SENSORS an dem INA3221, dessen Kanal das Ziel des
  Testers überwacht, sonst am ersten bestückten, und das Home-Feld dort
  führt zu LIMIT RUN zurück; auf ein rotes PD MINI mit
  `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` öffnet es die Einstellungen von
  SUPPLY bei AUSGANGSGRENZEN; auf ein PD MINI ohne Kreuz öffnet es
  das Tastenfeld von SET A
  ([Die Strombegrenzung des Laufs](#die-strombegrenzung-des-laufs)). Ein
  Tippen auf eine andere rote oder graue Zeile nennt sie im Alarmband,
  `ZEILE: Grund`.
- 2s HALTEN: SERVO EIN + START in der Mitte der Fußleiste, 328 x 48px, grün,
  solange keine Zeile rot ist. Es startet die Startfolge von RUDER AUTO:
  PORT-PWM, PROG 5V oder das PD mini, die Rückmeldung in 1000ms, das Einschalten
  in 500ms, der Start ([AUTO-Endpoints](#auto-endpoints)). Ein fehlgeschlagener
  Schritt nennt sein Teil, und jeder Fehler, STOP, Link-Verlust und jedes
  Verlassen endet mit SERVO AUS und allen Ausgängen aus. Das Halten blendet von
  grün nach gelb über und blinkt 300ms, wenn es auslöst. Während des Laufs zeigt
  es LAUF BEENDEN in Rot. Eine Zeile, die unter dem Finger rot wird, lässt das
  Halten fallen.
- Der Lauf startet mit den Einstellungen, wie sie beim Auslösen des
  Haltens standen.
- Nach dem letzten Befehl des Laufs schaltet sich SERVO aus: die Fußleiste hat
  kein SERVO AUS. Was das Servo gespeist hat, geht mit dem Lauf aus, wie er auch
  endet; nach GEFUNDEN, FREI oder BESTANDEN sagt die Karte, ob das Servo Strom
  hat ([Die Servoversorgung nach einem
  Lauf](#die-servoversorgung-nach-einem-lauf), [Was einen Endlagenlauf
  beendet](#was-einen-endlagenlauf-beendet)).
- Während des Laufs zeigt die Zeile SIGNAL den Zustand, wie er ist: EIN mit dem
  Blitz, oder AUS mit einem Haken, solange eine Sitzung des Programmierers die
  Pulse aus hält, wie das Band.

![Der Endlagenlauf beim Programmieren](img/de/servo-limrun.png)

Der Lauf liest den INA3221 und sonst nichts. Die Messwerte des PD mini und
das Modell des Panels werden abgelehnt, bevor etwas angesteuert wird. Der
Text gehört zu einer Zeile der Karte BEREIT (`test_servo_limrun_ready`),
die Zeile ist rot, das Halten grau, und die erste Zustandszeile nennt ihn.
Bei SERVO AUS stehen die Texte, die das Halten selbst erledigt, mit einem Pfeil auf
ihrer Zeile und sperren nichts. Eine rote Zeile zeigt die Kurzform des Textes,
wo der Text länger als die 20 Zellen der Zeile ist; das Alarmband und ein
Tippen auf die Zeile nennen den ganzen Text
([AUTO-Endpoints](#auto-endpoints)).

| Zeile | Text | Kurzform | Bedingung |
| --- | --- | --- | --- |
| PROG 5V | `PROG 5V AUS: START SCHALTET SIE EIN` | `PROG 5V AUS` | SERVO AUS auf dem rbmod-Carrier mit PORT auf einem Programmierport und PROG 5V aus. Vor `ZUERST EINSCHALTEN` genannt: der Puls des Ports braucht PROG 5V und wird nur bei SERVO AUS freigegeben ([Carrier](Carrier-de.md#der-programmierport)). Ein Pfeil: das Halten schaltet es ein |
| SIGNAL | `ZUERST EINSCHALTEN` | der Text | SERVO ist AUS. Ein Pfeil: `START SCHALTET EIN`; ein Strich und `--`, solange ein anderer Grund das Halten sperrt |
| SIGNAL | `BERICHT WIRD NOCH GESCHRIEBEN` | `SCHREIBT BERICHT` | ein automatischer Test oder ein Endlagenlauf läuft, oder sein Bericht geht noch auf die Karte |
| PORT | `KEIN SERVO-PWM-PIN`, `PINS NICHT AUSGELESEN` | der Text, `NICHT AUSGELESEN` | PORT auf den Ausgängen des Prüfstands, ohne einen SERVO PWM zugeordneten Ausgang oder mit noch nicht ausgelesener Zuordnung: die Worte der Taste PORT. Vor dem Messgerät genannt: auf dem rbmod-Carrier überwacht ein Kanal eine Schiene, und die Ausgänge liegen erst auf einer Schiene, wenn einer zugeordnet ist ([Carrier: Der Strommonitor](Carrier-de.md#der-strommonitor)) |
| PORT | `J1-4 TEILT PWM-SLICE 0 MIT J2-1 (GPIO 1)` | `PWM-SLICE BELEGT` | PORT auf J1-4 des rbmod-Carriers, solange J2-1 einen PWM-Ausgang trägt: der IOmcu nimmt an diesem Port kein SERVO PWM an. SERVO EIN auf LIVE wird mit demselben Text abgelehnt |
| PORT | `PROG-PORT 1 HAT KEINEN PIN: SETZE EINEN AUF OUTPUTS`, `PROG-PORT 1 STEHT NICHT AUF SERVO PWM: SIEHE OUTPUTS`, `PROG-PORT 1 NIMMT KEIN SERVO PWM: WÄHLE EINEN ANDEREN` | `PORT OHNE PIN`, `NICHT SERVO PWM`, `VOM IOMCU ABGELEHNT` | der Port, wie ihn die PROG-Page des IOmcu zeigt: kein Pin oder eine andere Funktion auf einem von Hand verdrahteten Board; auf dem Carrier ein SERVO PWM, das der IOmcu nicht annahm. Nicht, solange eine Änderung des Ports auf ihre Antwort wartet |
| MESSGERÄT | `KEIN SERVOSTROMMESSER: RICHTE DEN INA3221 AUF SENSORS EIN` | `NICHT EINGERICHTET` | kein Kanal eines bestückten INA3221 überwacht in SETUP > SENSORS das Ziel des Testers, an einem IOmcu älter als 4.25 überwacht CH2 oder CH3 es, ein IOmcu älter als Protokoll 4.11, oder eine SENSE-Page, die die Einrichtung nicht hält |
| MESSGERÄT | `INA3221 NICHT ERREICHBAR` | `NICHT ERREICHBAR` | kein Link, das Bauteil antwortet nicht, oder sein Reset-Zähler hat sich geändert |
| MESSGERÄT | `NOCH KEIN MESSWERT VOM INA3221: WARTE KURZ` | `NOCH KEINE FENSTER` | der INA3221 ist noch nicht das Messgerät der Servoschiene: seine Einrichtung ist seit weniger als 1000ms bestätigt, oder kein Fenster mit Strom in den letzten 200ms |
| MESSGERÄT | `DER INA3221 WIRD FÜR DIESEN PORT EINGESTELLT, HÖCHSTENS 3s` | `WIRD EINGESTELLT` | das Ziel wechselte vor weniger als 3s auf einen anderen Kanal des INA3221 (500ms Ruhe, bevor die Einrichtung geschrieben wird, 2500ms, bis der Baustein antwortet), und die Einrichtung ist nicht bestätigt, der Baustein antwortet nicht oder es gibt noch kein Fenster. Gelb, und das Halten bleibt grau. Nach den 3s ist die Zeile rot mit einem der Texte darüber |
| SCHIENE | `SERVOVERSORGUNG UNTER 3.0V ODER UNBEKANNT: SCHALTE SIE EIN` | `UNTER 3.0V` | das letzte INA3221-Fenster enthält keine Schienenspannung, oder ihr Mittel liegt unter 3,0V (`SERVO_LIMRUN_RAIL_MIN_MV`). An einem ausgeschalteten Ausgang werden 0V gemessen, und eine Suche dort fände zwei freie Enden an einem Servo, das sich nie bewegt hat. 3,0V liegen unter den 4,8V, für die Servos üblicherweise angegeben sind, so dass die Schiene einer einzelnen Lithiumzelle noch startet; die Spannung, bei der ein bestimmtes Servo stehen bleibt, ist nicht gemessen. Gelb bei SERVO AUS, wo die Versorgung des Haltens die Schiene speist: PROG 5V am Port des Carriers, ein PD mini mit ausgeschaltetem Ausgang. Gelb auch in RÜCKMELDUNG, solange die Versorgung, die die Schritte eingeschaltet haben, die Schiene hochfährt |
| PROGRAMMER | `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST` | `SERVOPROGRAMMIERUNG` | PORT auf PROG-PORT, und eine Sitzung eines Programmers hält den Port. Vor PORT-PWM genannt: die Sitzung ist der Grund, dass kein Puls läuft, gleich was PORT-PWM sagt |
| PORT-PWM | `PORT-PWM AUS: ERST SERVO AUS, DANN IN OUTPUTS EINSCHALTEN` | `PWM FEHLT: ERST AUS` | PORT auf PROG-PORT mit PORT-PWM aus, bei SERVO oder MOTOR EIN |
| PORT-PWM | `PORT-PWM AUS: SCHALTE ES IN OUTPUTS EIN` | `PORT-PWM AUS` | dasselbe bei SERVO und MOTOR AUS. Ein Pfeil: das Halten schaltet es ein und speichert es |
| PORT-PWM | `PORT-PWM EIN, WARTET: ERST SERVO AUS, DANN SERVO EIN` | `WARTET AUF SERVO AUS` | PORT auf PROG-PORT mit PORT-PWM ein, kein Programmer hält den Port, und sein Puls ist noch aus. Der Puls wird nur bei SERVO AUS freigegeben, und das Panel des rbmod-Carriers fordert ihn nur mit PROG 5V ein an. Ein Pfeil bei SERVO AUS: die Rückmeldung wartet auf ihn |
| BEREICH | `STELLE PULS MITTE ZWISCHEN PULS MIN UND PULS MAX` | `MITTE AUSSERHALB` | PULS MITTE liegt nicht zwischen PULS MIN und PULS MAX |
| PD MINI | `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` | `5.0V NICHT ERLAUBT` | ein PD mini speist das Servo, und der erlaubte Sollwertbereich von SUPPLY, eingeengt durch seine AUSGANGSGRENZEN, lässt 5,0V aus. Ein Tippen auf die Zeile öffnet die Einstellungen von SUPPLY bei AUSGANGSGRENZEN |

### Die Weggrenzen des Servos programmieren

SUCHEN + PROGRAMMIEREN wird für ein Servo am Programmierport angeboten: PORT auf
PROG-PORT, der Port in PWM und eine Versorgung für die 5,0V des Laufs.
Versorgt ein PD mini den Port, muss sein Ausgang eingeschaltet sein oder
auf einer Schiene unter 3,0V vom Halten eingeschaltet werden, und START
stellt ihn auf 5,0V. Ohne PD mini muss die mittlere Schienenspannung im
letzten INA3221-Fenster 4,8V oder mehr betragen. Auf dem rbmod-Carrier muss
zusätzlich PROG 5V eingeschaltet sein. Ein PD mini an den anderen
Servoausgängen versorgt den Programmierport nicht. An den Ausgängen des
Prüfstands sucht der Lauf nur: MODUS ist in der Liste des Laufs gesperrt,
und die Zeile SERVO der Karte BEREIT zeigt NUR SUCHEN. Am PROG-PORT beginnt
jeder Lauf mit einer Lesesitzung, deshalb halten die übrigen Bedingungen
auch NUR SUCHEN an: das Halten bleibt grau, die Zeile der Bedingung ist rot,
und die erste Zustandszeile nennt sie.

| Zeile | Text | Kurzform | Bedingung |
| --- | --- | --- | --- |
| PROGRAMMER | `EINE PROGRAMMIERUNG HÄLT DEN PORT: VERLASSE SIE ERST` | `NICHT IM PWM-MODUS` | der Programmierer hält den Port, oder der Port ist nicht für einen Lauf bereit |
| PD MINI | `PROGRAMMIEREN: NETZTEIL AUS` | `NETZTEIL IST AUS` | ein PD mini antwortet mit ausgeschaltetem Ausgang auf einer anderweitig gespeisten Schiene: die Lesesitzung schaltete ihn neben dem Netzteil ein, das die Schiene speist. Auf einer Schiene unter 3,0V zeigt er bei SERVO AUS einen Pfeil, und das Halten schaltet das PD mini ein |
| SCHIENE | `ZU WENIG ZUM PROGRAMMIEREN: STELLE 4.8V ODER MEHR EIN` | `UNTER 4.8V` | kein PD mini antwortet, und die Servoschiene liegt im letzten Fenster des INA3221 unter 4,8V oder ist nicht gelesen |

Ein KST- oder Chaservo-Servo übernimmt geschriebene Werte nach einem
Aus- und Einschalten
([der Versorgungszyklus](ServoProgrammer-de.md#der-versorgungszyklus)).
Der Lauf kann dafür den PD mini oder die 5V-Versorgung der
Programmierports auf dem Carrier schalten. Ohne beides sind SUCHEN +
PROGRAMMIEREN und **SERVOPULSE** auf 1000-2000 nicht verfügbar. Ein Tipp
darauf zeigt
`KEIN PD MINI ZUM SCHALTEN: RICHTE EINEN AUF SUPPLY EIN`.
War eines davon schon gewählt, sagt die linke Karte
`NUR DIE SUCHE LÄUFT: PROGRAMMIEREN BRAUCHT EINEN PD MINI`,
START bleibt möglich, und der Lauf liest das Servo nur aus und sucht. Hitec-Servos der D-Serie starten nach dem
Schreiben selbst neu und brauchen für diesen Schritt keine schaltbare
Versorgung, wie unten beschrieben.

![Kein PD mini: der Lauf schreibt nichts](img/de/servo-limrun-nopd.png)

Versorgt ein PD mini den Port, schaltet jedes VERBINDEN seinen Ausgang
1s aus und wieder ein; VERLASSEN nach einem Schreiben ebenso. Auf dem
Carrier übernimmt die feste 5V-Versorgung der Programmierports diese
Zyklen. Die Suche nach dem Schreiben prüft das Servo deshalb mit den
bereits wirksamen neuen Werten.

#### Die 5,0V des Laufs

Endlagenlauf und RUDER AUTO programmieren mit 5,0V
(`SERVO_LIMRUN_SUPPLY_MV`, `shared/ui/servo_run/servo_run_supply.c`).

- Jede Programmiersitzung eines Laufs fordert 5000mV, KST/Chaservo wie
  Hitec, mit und ohne PD mini. Die Programmierspannung der KST- und
  HITEC-Seite (`SET_SERVO_PROG_V`) erreicht keinen Lauf, was sie auch
  hält und was die KST-Seite beim Öffnen geladen hat. Die Seiten nutzen
  sie weiter, und das Ende des Laufs gibt ihrem Programmierer die
  Spannung der Einstellung zurück.
- Die Stromgrenze der Sitzung ist SET A von SUPPLY, wo ein PD mini das
  Servo speist ([Die Strombegrenzung des Laufs](#die-strombegrenzung-des-laufs)).
- Speist ein PD mini das Servo, stellt START den Sollwert von SUPPLY vor
  den Schritten auf 5,0V, SET A bleibt. Ein schon eingeschalteter
  Ausgang wird eingeschaltet auf 5,0V gesenkt oder angehoben. Der
  Sollwert des PD mini bleibt nach dem Lauf auf 5,0V, nach Ende, Abbruch
  und Fehler gleich; sein Ausgang ist aus.
- Der Schritt RÜCKMELDUNG wartet, bis der Messwert des PD mini 5,0V mit
  eingeschaltetem Ausgang zeigt. Ein PD mini, das nicht mit 5,0V
  antwortet, lässt ihn nach 1000ms fehlschlagen: `PD MINI FEHLGESCHLAGEN:
  KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`, der Lauf startet nicht, und alle Ausgänge
  gehen aus.
- Das PD mini meldet seinen Ausgang EIN, bevor der Ausgang gestiegen ist:
  an einem D485HW las der INA3221 die Schiene danach mit 0,10V, 2,48V und
  4,99V in Bildern im Abstand von 100ms. Die Rückmeldung gibt der Schiene
  dieselben 1000ms, um 3,0V zu erreichen. Eine Schiene, die nach 1000ms
  noch unter 3,0V liegt, lässt den Schritt fehlschlagen: `PD MINI
  FEHLGESCHLAGEN: SERVOVERSORGUNG UNTER 3.0V ODER UNBEKANNT: EINSCHALTEN`, und alle
  Ausgänge gehen aus.
- Ein erlaubter Sollwertbereich ohne 5,0V (der von SUPPLY, eingeengt
  durch seine AUSGANGSGRENZEN) sperrt das Halten: PD MINI ist rot mit
  `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN`, und ein Tippen auf die Zeile
  öffnet die Einstellungen von SUPPLY bei AUSGANGSGRENZEN. Mit
  eingeschaltetem Ausgang des PD mini öffnet SUPPLY seine Live-Ansicht,
  und sein Alarmband nennt, warum die Liste zu bleibt, wie bei der
  GRENZEN-Taste von TEST. Nimmt SUPPLY bei START keinen Sollwert an,
  zeigt die erste Zustandszeile `DER PD MINI NAHM 5.0V NICHT AN: PRÜFE SEINE KABEL`, und
  kein Schritt wird getan.
- PROG 5V des Carriers ist fest 5V und hat keinen Sollwert.

#### Die Strombegrenzung des Laufs

Ein Lauf von LIMIT RUN und RUDER AUTO und jede Stufe des automatischen
Tests laufen mit SET A von SUPPLY, wo ein PD mini das Servo speist
(`shared/ui/servo_run/servo_run_supply.c`).

- Die Zeile PD MINI der Karte BEREIT zeigt sie nach der Spannung:
  `EIN 5.0V 2.00A` auf LIMIT RUN und RUDER AUTO, `EIN 2.00A` auf TEST,
  `EIN BEI START 2.00A`, solange das Halten oder die Stufen den Ausgang
  einschalten. Der Zustand bleibt in Englisch und Deutsch in seinen 20
  Zellen, auch mit drei Stellen mA (`EIN BEI START 2.125A`).
- Die Listen OPTIONEN von LIMIT RUN und RUDER AUTO führen sie als
  STROM, `SET A 2.00A`.
- Ein Tippen auf die Zeile, wenn sie nicht rot ist, oder auf STROM öffnet das
  Tastenfeld von SUPPLY über der linken Spalte: STROMBEGRENZUNG in A, zwei
  Nachkommastellen, innerhalb der Grenzen von SUPPLY, eingeengt durch
  seine AUSGANGSGRENZEN. OK setzt SET A und behält SET V. Ein Wert
  außerhalb des Bereichs lässt das Tastenfeld offen und nennt den Bereich.
- Bei eingeschaltetem Ausgang und Rückfrage Tastenfeld von SUPPLY an (die
  Vorgabe) kommt zuerst die Frage von SUPPLY: `NETZTEIL IST EINGESCHALTET`, die
  Änderung als `2.00 -> 1.50A`, ÜBERNEHMEN oder ABBRECHEN. Ein Ausgang, der
  unter der Frage ausgeht, nimmt sie unbeantwortet mit, wie auf SUPPLY.
- Die Zeile nimmt kein Tippen, solange ein Lauf oder seine Startschritte
  laufen, wie die anderen Zeilen von TEST dann keines nehmen; die Zeile
  PD MINI von TEST zeigt die Grenze, mit der der Lauf begann. Belegt ein
  Programmierport das Netzteil, lehnt das Tastenfeld mit
  `Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.`
  ab, der Ablehnung von SUPPLY.

Speist kein PD mini das Servo, begrenzt die eigene Grenze der externen
Versorgung oder M7 des rbmod-Carriers den Strom. Die Sitzung eines Laufs
fragt weiter den Programmierstrom der Programmierer (`SET_SERVO_PROG_I`)
an, und der IOmcu speichert ihn und wendet nichts an: er schaltet keine
Versorgung, die er nicht hält (`shared/outputs/kst_port.c`), und PROG 5V
des Carriers nimmt keine Strombegrenzung
(`firmware/iomcu/src/iomcu_kst.c`). STROM zeigt dann `--`, gesperrt mit
`Kein PD mini speist das Servo: stelle dessen Netzteil ein`, und die Zeile
der Versorgung zeigt keinen Strom. Die KST- und die HITEC-Seite stellen
den Programmierstrom für ihre eigenen Sitzungen.

#### Zuerst lesen

Jeder Lauf auf PROG-PORT, auch NUR SUCHEN, beginnt mit einer Lesesitzung. Das
Servo steht auf PULS MITTE, der Lauf schaltet SERVO aus, VERBINDEN liest alle
Register, VERLASSEN gibt den Port zurück, und der Lauf schaltet SERVO ein.
Vorher wird nichts angesteuert.

- NUR SUCHEN mit SERVOPULSE auf BEHALTEN braucht keine Antwort. Antwortet beim
  ersten VERBINDEN kein Servo, zum Beispiel ein analoges, gibt VERLASSEN den
  Port zurück, SERVO ist wieder EIN, und die Suche geht von PULS
  MITTE bis PULS MIN und PULS MAX, wie an einem SERVO-PWM-Pin. Die Karte sagt
  `SERVOWERTE NICHT AUSGELESEN: GESUCHT VON 1000 BIS 2000us`, der Bericht
  `Werte des Servos nicht ausgelesen: kein Servo hat geantwortet.`, und die
  Zelle `info` der ersten Zeile der CSV `values=not read`. Sind beide Enden frei und
  jedes 50ms-Mittel des Stroms unter 20mA, endet der Lauf als NICHT
  BESTANDEN, `kein Strom eines Servos`: Der Port kann leer sein. Auf dem
  Carrier misst der INA3221 jedes Servo an J1; ein anderes gestecktes kann
  einen leeren Port verdecken.
- Ein Lesen, das anders scheitert, beendet den Lauf vor jeder Suche: NICHT
  BESTANDEN, `kein KST/Chaservo ausgelesen`, wenn SUCHEN + PROGRAMMIEREN oder
  SERVOPULSE auf 1000-2000 kein Servo findet, das antwortet, oder das
  gelesene Servo Werte hält, die die harten Regeln nicht annehmen;
  ABGEBROCHEN, `PROG-PORT-Sitzung gescheitert`, wenn das erste VERBINDEN aus
  einem anderen Grund scheitert oder sein Lesen nicht abschließt. Jedes
  spätere VERBINDEN, ein
  VERLASSEN oder ein Schritt, der nicht abschließt, beendet den Lauf als
  ABGEBROCHEN mit demselben Grund.
- Die Sitzung schaltet die Versorgung des Servos aus und ein, wo der Prüfstand
  das kann, und sendet die Frames der Programmierung auf der Signalleitung:
  bei KST und Chaservo High-Pegel von 25us und 51us, 32 Leseanfragen höchstens
  23ms auseinander. Was ein Servo ohne Programmierung daraus macht, ist nicht
  gemessen; es kann zucken. Der Stromschutz läuft durch die Sitzung weiter.
- NEUTRAL nicht zwischen PULSE LOWER und PULSE UPPER beendet ihn als NICHT
  BESTANDEN, `NEUTRAL außerhalb LOWER/UPPER`.
- PULSE LOWER bis PULSE UPPER nicht innerhalb von PULS MIN bis PULS MAX
  des Prüfstands beendet ihn als NICHT BESTANDEN, `Servopulse außerhalb
  MIN/MAX`. SERVO bleibt AUS, nichts wird angesteuert, die
  Versorgung geht nach dem LEAVE aus, und linke Karte und Bericht nennen
  beide Bereiche, zum Beispiel `900-2100 NICHT IN 1000-2000us`.

Den Bereich eines KST- oder Chaservo-Servos prüft der Lauf erst nach dem Lesen:
PULSE LOWER und PULSE UPPER sind Register des Servos, und die Lesesitzung
braucht die Versorgung eingeschaltet. Die Karte BEREIT kann ein solches Servo
vor dem Halten nicht ablehnen, also schaltet SERVO EIN + START PORT-PWM, die
Versorgung und die Pulse für einen Lauf ein, der beim Lesen endet. Der Bereich
eines Hitec-Servos ist der seines Modells und wird vor dem Halten auf der Zeile
BEREICH geprüft.

Ein KST-Servo im Lieferzustand hält PULSE LOWER 900,0µs und PULSE UPPER
2100,0µs. PULS MIN und PULS MAX des PWM-Typs STANDARD sind 1000µs und
2000µs, also wird dieses Servo bei BEHALTEN abgelehnt. SERVOPULSE auf
1000-2000, oder ein PWM-Typ, dessen Bereich 900 bis 2100µs enthält, lässt
es laufen.

SERVOPULSE auf 1000-2000 schreibt in der Lesesitzung PULSE LOWER 1000,0µs
und PULSE UPPER 2000,0µs, bevor etwas angesteuert wird, und liest sie
zurück. NEUTRAL wird nicht geschrieben. Ein Servo, das diese Werte schon
hält, bekommt kein Schreiben. NEUTRAL außerhalb des neuen Bereichs beendet
den Lauf als NICHT BESTANDEN, bevor etwas angesteuert wird, mit
ZURÜCKSPIELEN im Angebot. Die Einstellung wirkt mit NUR SUCHEN und mit
SUCHEN + PROGRAMMIEREN; mit NUR SUCHEN sind die Pulse das einzige Schreiben, und der
Hinweis in den Einstellungen des Laufs sagt `NUR SUCHEN: SETZT NUR PULSE LOWER/UPPER`.

#### Die Register und das Modell

LEFT ANGLE und RIGHT ANGLE sind die eigenen Weggrenzen des Servos, je ein
8-Bit-Register, in einer unbekannten Einheit. Der kleinste zulässige Wert ist bei einem KST 1; die harten Grenzen der
Servoprogrammierung schließen 0 aus. Ein Wert unter 50 ist eine weiche Grenze; das Halten von 2s
beim Start ist die Zustimmung dazu.

Der Lauf setzt einen linearen Zusammenhang zwischen Pulsweite und
Servoweg voraus. PULSE LOWER und PULSE UPPER sind die
Eingangspulse, bei denen das Servo den vollen Weg erreicht, den LEFT ANGLE
und RIGHT ANGLE setzen. Zwischen NEUTRAL und diesem Puls ist der Weg linear
im Puls; darüber hinaus hält das Servo den vollen Weg. Der Anteil einer
Seite beim Puls p ist

```text
f = (p - NEUTRAL) / (P_lim - NEUTRAL)
```

mit P_lim gleich PULSE LOWER auf der unteren und PULSE UPPER auf der oberen
Seite, so wie das Servo sie während der Suche hält. Die Einheit von LEFT
ANGLE und RIGHT ANGLE ist unbekannt, und der lineare Zusammenhang ist eine
Annahme, keine Messung. Eine blockierte Seite, deren letzter freier Puls
nicht jenseits von NEUTRAL liegt, beendet den Lauf vor jedem Schreiben als
NICHT BESTANDEN, `freies Ende vor NEUTRAL`.

Ein Ende ab 40% des Weges seiner Seite wird geschrieben. Der Weg ist der, den
die Pulse des Servos angeben, NEUTRAL bis P_lim: bei 600µs sind das 240µs. Darunter
fragt das Panel jedes Mal, ob es geschrieben werden soll, denn ein Klemmen oder ein
verdrehtes Horn misst sich wie ein Anschlag. Die 40% sind gewählt, nicht gemessen
(`SERVO_LIMRUN_ASK_PCT`).

![Ein Ende bei 11% des Weges](img/de/servo-limrun-ask.png)
![Beide Enden](img/de/servo-limrun-ask-two.png)

Die Frage kommt, wenn beide Seiten gesucht sind, bevor ein Ende geschrieben
wird. Die Pulse von SERVOPULSE auf 1000-2000 stehen dann schon im Servo,
geschrieben von der Sitzung, die es las. SERVO ist AUS, ohne Puls. Der Ausgang
des PD mini, oder die PROG 5V am Port des rbmod-Carriers, geht aus.

| Auf der Seite | Was es tut |
| --- | --- |
| `UNTERES ENDE 1445us: 16 von 150, 11%` | das Ende, der Wert, der es wäre, der gelesene Wert, der Anteil am Weg. LINKS oder RECHTS steht dort, sobald ein Lauf gefunden hat, welcher von beiden die Seite begrenzt |
| 2s HALTEN: SCHREIBEN | dieses Ende wird geschrieben |
| NICHT SCHREIBEN, ein Tippen | dieses Ende bleibt, wie es ist |
| 2s HALTEN: WEITER | sind alle Enden beantwortet, das letzte durch das Tippen, und ist noch ein anderes zu schreiben: der Lauf geht weiter |

Die Versorgung kommt durch die Sitzung nach einem Halten über 2s wieder und durch nichts
anderes. Ist nichts zu schreiben, endet der Lauf sofort. WEITER wartet 60s nach der letzten Antwort
(`SERVO_ASK_GO_MS`). Nach 300s ohne Antwort
(`SERVO_ASK_END_MS`), bei STOP, verlorener Verbindung, verlassener Seite und bei jedem Fehler
endet er, und kein Ende wird geschrieben.

Ein gelassenes Ende behält seinen Wert: Sein Register wird nicht geschrieben, auch nicht zur Probe. Das
andere wird nur geschrieben, wenn ein früherer fehlgeschlagener Lauf gefunden hat, welcher Wert welche Seite
begrenzt. Dann wird nur sein eigener Wert geschrieben und geprüft. Ist das nicht bekannt, wird bei einem
gelassenen Ende nichts geschrieben, und der Lauf endet mit der letzten Antwort. Die Seite sagt es vorher: `Das Panel weiß noch
nicht, welcher Wert welche Seite begrenzt. Bleibt ein Ende stehen, wird nichts geschrieben.` Der
Ausweg: Horn oder Gestänge richten und neu laufen lassen. Mit einem gelassenen Ende endet der
Lauf als NICHT BESTANDEN, `ein Ende gelassen, wie gewählt`: die erste Zeile der
Karte sagt `UNTERES ENDE NICHT GESCHRIEBEN, 11%: DEINE WAHL`.

![Die Karte, nachdem beide Enden gelassen wurden](img/de/servo-limrun-ask-left.png)

Die Suche nach dem ersten Wert kann ein Ende unter 40% finden, das vorher darüber lag.
Dieselbe Seite sagt dann `Ein Probewert steht im Servo.` NICHT SCHREIBEN beendet den Lauf
dort. Der Probewert und die Werte, die für die andere Seite geschrieben sind, bleiben im Servo, und
ZURÜCKSPIELEN wird angeboten. Ein einmal erlaubtes Ende wird nicht noch einmal gefragt.

![Nach dem ersten Wert](img/de/servo-limrun-ask-again.png)

Tausche das Servo nicht, solange die Seite steht. Die Sitzung danach vergleicht die vorher gelesenen Werte,
und die Seriennummer, wenn das Servo eine nennt, und beendet den Lauf bei einem Unterschied, bevor sie schreibt.

Nach einem Lauf mit SUCHEN + PROGRAMMIEREN, der früh endete, NICHT BESTANDEN oder ABGEBROCHEN, sagen Karte und
Bericht, was LEFT und RIGHT gegenüber vorher enthalten, `LINKS 150>81  RECHTS 150>150`: wie zuletzt gelesen, oder
wie zuletzt gesendet, wenn der Lauf mit einem Schreiben unterwegs endete. Unverändert sagt die Karte
`LINKS 150  RECHTS 150, WIE VOR DEM LAUF`.

Die Versorgung bleibt während der Frage an: an einem Port des Servo Moduls, dessen Schiene die
Sitzungen des Panels nicht schalten, an einem Servo der Hitec-D-Serie, dessen Sitzung
keine Versorgung einschaltet, und wo das Servo anderswoher gespeist wird. Die Seite sagt es.

Ein Servo Modul nimmt den ersten Puls des Laufs nach dem Halten auf seiner
eigenen Karte an. Das gilt, bis das Modulsignal 30s AUS war. Dauert die Frage
länger, öffnet das Modul seine Karte vor dem nächsten Puls noch einmal, nachdem
der Wert geschrieben ist: `AM MODUL BESTÄTIGEN: 2s AUF SEINER ANZEIGE HALTEN`.
Wird sie nicht binnen 10s gehalten, endet der Lauf mit allen Ausgängen aus, der
Wert steht im Servo, und ZURÜCKSPIELEN wird angeboten.

In einer MODELL-Serie an einem Modul, dem das 2s-Halten am Panel genügt, öffnet das Modul keine
zweite Karte. Das Halten gilt, solange die Frage steht, bis zu 300s und 60s für WEITER. Das Modul
beendet es bei einem STOP, beim Ausschalten von APP MODE oder 30s nach der letzten Nachricht des
Laufs. Es schaltet dann seine Schiene und seine Ports ab, und der Lauf endet, ohne den
gefragten Wert zu schreiben: `Netzteilausgang abgeschaltet`, nach einem STOP `STOP`.

Die 40% beziehen sich auf den Weg, der im Servo gespeichert ist, LEFT ANGLE und RIGHT
ANGLE wie gelesen, nicht auf den Weg des Servotyps. Nach einem Lauf, der mit einem
geschriebenen Wert gescheitert ist, beziehen sie sich auf die Werte vor diesem Lauf,
bis ein Lauf besteht oder die Werte zurück sind
([Die Werte vor einem fehlgeschlagenen Lauf](#die-werte-vor-einem-fehlgeschlagenen-lauf)). Ein neuer Lauf
ohne ZURÜCKSPIELEN ist nicht gesperrt und fragt wieder, statt die Enden Schritt für Schritt zu senken. Bis ein Schreiben gezeigt hat, welcher Wert
welche Seite begrenzt, zählt für beide der kleinere: Nach einem unterbrochenen Lauf, der 93 von
150 in LEFT ließ, liest sich ein Ende bei 57% der Pulse als 35%, und das Panel fragt.

#### Zwei Schreibvorgänge je blockierter Seite

v0 ist der Wert, den das Register der Seite beim Lesen hält.

1. Der Vorhalt: `v1 = ceil(v0 x fb x 1.03)`, fb der Anteil am ersten
   blockierten Puls der ersten Suche, höchstens v0 und mindestens der
   kleinste Wert. Der erste blockierte Puls liegt am Anschlag oder
   dahinter, also bleibt der Anschlag bei v1 erreichbar und rückt nahe an
   die Pulsgrenze. Die Seite wird erneut gesucht. Ist sie dort frei, endet
   der Lauf als NICHT BESTANDEN, `kein Anschlag nach dem Vorhalt`, ohne
   zweites Schreiben und mit ZURÜCKSPIELEN im Angebot.
2. Der Endwert: `v2 = floor(v1 x f1)`, f1 der Anteil am letzten freien Puls
   der Vorhalt-Suche, mindestens der kleinste Wert. Kein Abstand kommt
   hinzu: der letzte freie Puls liegt einen Schritt von 10µs vor dem
   blockierten. Eine Vorhalt-Suche, die weit innerhalb der Pulsgrenze
   anläuft, ergibt v2 ebenso; kein weiterer Vorhalt folgt.

Durchgerechnet am modellierten Servo des Hosts: NEUTRAL 1500,2µs, PULSE
LOWER 900,0µs, v0 150, der Anschlag bei 1000µs. Die erste Suche ist frei
bei 1000µs und läuft bei 990µs an: fb = 510,2 / 600,2 = 0,850, v1 =
ceil(150 x 0,850 x 1,03) = 132. Bei 132 ist die Suche frei bis 930µs:
f1 = 570,2 / 600,2 = 0,950, v2 = floor(132 x 0,950) = 125. Bei 125 endet
der volle Weg bei 1000,2µs.

Der Vorhalt entfällt, wo v1 nicht unter v0 läge, oder wo das Modell den
Anschlag um weniger als 20µs verschiebt: d0 x (v0 - v1) / v1 unter 20µs,
d0 der Abstand des letzten freien Pulses der ersten Suche von NEUTRAL. Eine Suche könnte eine so kleine Verschiebung nicht von einer
unveränderten Endlage unterscheiden. Die erste
Suche zählt dann als die des Vorhalts, und `v2 = floor(v0 x f0)`, f0 der
Anteil an ihrem letzten freien Puls: ein Schreibvorgang für diese Seite.

#### Welches Register welche Seite begrenzt

Die Protokollnotizen sagen nicht, welche Pulsseite jedes Register begrenzt,
und nicht, wie REVERSION das ändert. Der Lauf findet es beim ersten
Schreiben der ersten blockierten Seite: dieser Wert geht nur an LEFT ANGLE
(an RIGHT ANGLE, wo LEFT ANGLE schon den kleinsten Wert hat), und die Seite
wird gesucht. Das Ende hat sich bewegt, wenn es frei ist oder sein
Endpunkt 20µs weiter außen liegt. Ein Ende, das innerhalb von 20µs blieb,
schickt LEFT ANGLE auf seinen Wert zurück und den aus dem v0 von RIGHT
ANGLE neu berechneten Wert an RIGHT ANGLE; bewegt es sich dann, begrenzt
RIGHT ANGLE diese Seite. Bleibt das Ende bei beiden versuchten Registern unverändert, endet der
Lauf als NICHT BESTANDEN, `LEFT/RIGHT ANGLE: Seite
unklar`. Dasselbe gilt, wenn sich das Ende um 20µs oder mehr nach innen bewegt.
Blockiert eine Seite noch beim kleinsten Registerwert, endet der Lauf
als NICHT BESTANDEN, `blockiert beim kleinsten Winkel`. Ein Register, dessen Seite nie blockierte, bleibt unverändert.

Zuletzt werden beide Enden noch einmal gesucht: BESTANDEN, wenn beide frei
sind, NICHT BESTANDEN `Endlage blockiert weiterhin`, wenn eines anläuft.
Nach NICHT BESTANDEN folgt kein weiteres Schreiben. Mit ZURÜCKSPIELEN
kannst du die Werte vor dem Lauf wiederherstellen.

#### Sitzungen

Der Lauf schreibt in Sitzungen des [Programmierers](ServoProgrammer-de.md):

1. Das Servo fährt mit [der Rampe](#die-rampe-der-fahrten-eines-laufs) auf PULS MITTE zurück und wird dort 1000ms gehalten.
2. Der Lauf schaltet SERVO aus.
3. VERBINDEN nimmt den Port und liest alle Register.
4. Das Schreiben: die Schreibfreigabe offen, die Felder des Laufs, die
   Freigabe wieder zu. Es ist das gewöhnliche Schreiben des
   Programmierers mit jeder Grenzprüfung, und es liest die Werte zurück.
5. VERLASSEN gibt den Port an PWM zurück.
6. Der Lauf schaltet SERVO ein und sucht die Seite, für die
   geschrieben wurde.

Die Lesesitzung schreibt nichts außer den Pulsen von SERVOPULSE. Ein
VERLASSEN, das dieser Link oder diese Versorgung nicht abschließt, beendet
den Lauf, bevor sich ein Wert ändert. Das erste Schreiben des Laufs sichert
die Werte des Servos in eine Datei auf der Karte, wie das erste Schreiben
des Programmierers; die späteren Sitzungen sichern nicht. Jede spätere
Sitzung liest das Servo erneut. Ein anderer Typ, umgeschaltete REVERSION,
ein anderer Bereich der Werte, die die harten Regeln annehmen, andere
Pulse, oder LEFT ANGLE und RIGHT ANGLE anders, als der Lauf sie zuletzt
schrieb, beenden den Lauf als ABGEBROCHEN, `Servo hat andere Werte`, bevor
er wieder schreibt.

| Konstante | Wert | Zweck |
| --- | ---: | --- |
| `SERVO_LIMRUN_WRITES_MAX` | 8 | Registerwerte, die ein Lauf höchstens schreibt: PULSE LOWER und PULSE UPPER (2), Vorhalt und Endwert auf jeder Seite (4), und das erste Schreiben von LEFT ANGLE mit seinem Wert zurück, wenn RIGHT ANGLE diese Seite begrenzt (2). Eine Sitzung, deren Werte darüber gingen, wird nicht gesendet: NICHT BESTANDEN `Grenze von 8 Werten erreicht` |
| `SERVO_LIMRUN_OVERSET_PCT` | 3% | der Vorhalt über dem Anteil am ersten blockierten Puls |
| `SERVO_LIMRUN_STD_LOWER_DUS`, `SERVO_LIMRUN_STD_UPPER_DUS` | 1000,0µs, 2000,0µs | was SERVOPULSE auf 1000-2000 schreibt |
| `SERVO_LIMRUN_MOVED_US` | 20µs | ein Ende, das sich bewegt hat oder blieb; die kleinste Verschiebung des Anschlags, für die ein Vorhalt geschrieben wird |
| `SERVO_LIMRUN_RETURN_MS` | 1000ms | in der Mitte vor jeder Suche und vor jedem Ausschalten, ab dem letzten Puls der Rampe |

Ein eigener Protokollschritt zum dauerhaften Speichern ist nicht bekannt;
ebenso wenig ein Schreibbefehl, der nur das RAM ändert. Jeder Schreibvorgang
schreibt ein Register und liest es zur Kontrolle zurück. Ob ein KST-Servo den
Wert bei jedem Schreiben im EEPROM (elektrisch löschbarer programmierbarer
Nur-Lese-Speicher) ablegt und wie viele Schreibvorgänge dieser Speicher
verträgt, ist unbekannt; die Grenze hält einen Lauf bei 8 Werten. Ein Lauf
mit beiden Enden blockiert und SERVOPULSE auf 1000-2000 schrieb am
modellierten Servo des Hosts 6 Werte in 4 Schreibvorgängen und 4
Sitzungen, 90,5s, mit REVERSION AUS, und 8 Werte in 5 Schreibvorgängen
und 5 Sitzungen, 103,1s, mit REVERSION EIN.

Die gefundenen Enden werden nicht auf PULS MIN und PULS MAX des
Prüfstands angewendet.

### Hitec-Servos

Mit SERVO auf HITEC D-SERIE oder HITEC KLASSISCH übernimmt die
[Hitec-Servoprogrammierung](HitecProgrammer-de.md#läufe) die Sitzungen des
Laufs in dieser Serie, gleich, was die Zeile SERIE der HITEC-Seite hält.
Suche, Vorhalt, Zuordnung und Prüfung sind die oben beschriebenen.

![Die Optionen von LIMIT RUN, SERVO auf HITEC D-SERIE](img/de/servo-limrun-hitec.png)

![Die Auswahl SERVO des Endlagenlaufs über der linken Spalte](img/de/servo-limrun-family.png)

Was anders ist:

| | D-SERIE | KLASSISCH |
| --- | --- | --- |
| LINKS, RECHTS | LEFT END (0xB2), RIGHT END (0xB0) | LEFT END und RIGHT END: Zelle 0x14 und Zelle 0x13 an einem CW-Servo, an einem CCW-Servo vertauscht |
| Einheit | Zählwerte ab NEUTRAL 0xC2: 0xC2 - 0xB2 und 0xB0 - 0xC2; 74,5 je Grad an einem Standardservo | die rohe Zelle, 0 bis 255, Einheit unbekannt |
| Bereich eines Schreibens | 1 Zählwert bis zum kleineren von 0xC2 - 1 und 16383 - 0xC2 | 0 bis 255 |
| Pulse: NEUTRAL, voller Weg | 1500,0us; 850,0us und 2150,0us: das Zielmodell aus `hitec_live.h`, t = (us - 750) x 4, Ziele 400 und 5600 | 1500,0us; 900,0us und 2100,0us, der PWM-Bereich von Hitec |
| Ein Schreiben | die Register im Abstand von 20ms, das Speichern (0x70), 100ms, der Neustart (0x46), 1000ms, das Zurücklesen | jede Zelle mit ihrem Ausgleich in 0x1C, das Zurücklesen von 0x00 bis 0x23 |
| Versorgung | wie sie ist: die D-Serie übernimmt ein Schreiben nach ihrem eigenen Neustart | ein PD mini, oder PROG 5V am rbmod-Carrier, für jede Sitzung, auch das Lesen: Einstieg und VERLASSEN schalten die Versorgung aus und ein |

- Ein Hitec-Servo hat keine Pulsregister. Der Lauf nimmt die Pulse der
  Tabelle, die nicht gemessen sind, und sucht bis zu ihnen: PULS MIN und
  PULS MAX müssen sie enthalten, sonst bleibt 2s HALTEN: SERVO EIN + START grau
  und BEREICH rot mit
  `HITEC: STELLE PULS MIN/MAX AUF 850-2150us` (KLASSISCH: `900-2100us`),
  auf der Zeile `BRAUCHT 850-2150us`.
  Der TYP WIDE, 800 bis 2200us, enthält beide. SERVOPULSE wird nicht
  angezeigt.
- KLASSISCH ohne PD mini oder PROG 5V hält das Halten grau und die
  Versorgungszeile rot mit
  `Klassische Servos brauchen einen schaltbaren PD mini: Richte ihn auf SUPPLY ein.`, auf der Zeile `BRAUCHT PD MINI`.
- Die 2s Halten von SERVO EIN + START sind die Zustimmung, die ÄNDERUNG
  PRÜFEN verlangt: die Schreibvorgänge des Laufs zeigen keine Seite, und
  jeder öffnet die Schreibfreigabe für sich und schließt sie an seinem
  Ende. Ein Wert außerhalb des Bereichs wird abgelehnt, nicht
  begrenzt.
- Ein erstes VERBINDEN, auf das kein Servo antwortet, beendet SUCHEN +
  PROGRAMMIEREN als NICHT BESTANDEN mit `kein Hitec-Servo ausgelesen`; NUR
  SUCHE geht ohne die Werte des Servos weiter ([Zuerst lesen](#zuerst-lesen)).
  Ein Servo, dessen Endpoints sich nicht ändern lassen, beendet jeden Lauf so.
- Die Backup-Datei HITEC001 bis HITEC999 wird vor dem ersten Schreiben
  des Laufs gespeichert. Nach einem NICHT BESTANDEN, das geschrieben hat, bringt ZURÜCKSPIELEN
  auf der Seite HITEC beide Endpunkte zurück. Die linke Karte nennt den Eintrag,
  `VORHER: HITEC001`, oder ohne Datei seine beiden Werte, `VORHER: 3351/13003`.
- Der Bericht nennt die Register, `LEFT END (0xB2): 4841 vorher, 2341
  nachher`, das Servo als `Hitec D SERIES, DIRECTION CW` und die Pulse als
  Pulsmodell.

Am modellierten D485HW des Hosts, beide Enden blockiert, schrieb ein Lauf
4 Werte in 3 Schreibvorgängen und 4 Sitzungen, 114,5s. Welche Hornstellung
ein Endpoint der D-Serie an einem CCW-Servo ergibt, welche klassische
Zelle welche Seite begrenzt, die Einheit der klassischen Zelle und ob der
Weg beider Serien linear von der Pulsweite abhängt, ist nicht gemessen.
Der Zuordnungsschritt ermittelt das Register jeder Seite wie bei einem
KST-Servo,
und ein NICHT BESTANDEN mit `LEFT/RIGHT ANGLE: Seite unklar` (die
KST-Wörter, auch für LEFT END und RIGHT END) oder `Endlage blockiert weiterhin` beendet einen Lauf, dessen Servo dem Modell nicht folgt.

### Schutzmechanismen

| Schutz | Wert | Wirkung |
| --- | ---: | --- |
| Stromobergrenze | 3,0A | Abbruch, bei jedem 1-ms-Messwert eines Fensters geprüft |
| Der INA3221 an seiner Messgrenze | ein abgeschnittener Messwert | Abbruch |
| Stall-Timeout | Fenstermittel über 1,0A für 400ms | Abbruch |
| Kein Fenster | 200ms, 4 Fenster zu 50ms | Abbruch; `SERVO_TEST_WIN_STALE_MS`, der Wert des automatischen Tests. Ein Fenster ohne Strommesswert zählt nicht als Fenster. Die drei Schutzmechanismen darüber verwenden diese Fenster; für eine Lücke gilt deshalb keine zusätzliche Toleranzzeit |
| Der AS5600, ab dem Start in Gebrauch | länger als 300ms keine Antwort oder eine erneute Lücke innerhalb von weniger als 10s seit Beginn der vorherigen | Abbruch als Fehler, `AS5600 antwortet nicht` oder `AS5600 2x in 10s ausgefallen`, mit WINKELQUELLE IMU `IMU antwortet nicht` oder `IMU 2x in 10s ausgefallen`, mit WINKELQUELLE NODE `NODE antwortet nicht` oder `NODE 2x in 10s ausgefallen`; bei einer kürzeren, selteneren Lücke läuft der Test weiter, ohne dabei Winkelwerte zu übernehmen, wie im automatischen Test ([Der Ausgangsencoder](#der-ausgangsencoder)). Der Bericht hat die Zeile `AS5600-Aussetzer: N, längster Mms. ...`, wenn N größer als 0 ist |
| Eine Suche | 40s | Abbruch: 1000µs Weg sind 100 Stellungen zu 250ms, 25s |
| Ein Schritt des Programmierers | 150s | Abbruch: VERBINDEN mit seinem Lesen, ein Schreiben oder VERLASSEN |
| Das Ein- und Ausschalten | 3s | Abbruch, wenn SERVO 3s nach der Anforderung nicht AUS oder EIN ist |
| Das Netzteil | Sollwerte und Ausgang, ein oder aus, wie bei seiner ersten Messung, ob es antwortet oder nicht, in jeder Phase außer den Sitzungen des Programmierers (VERBINDEN bis VERLASSEN), denen das Netzteil gehört; ein Ausgang, der beim Start aus ist und eingeschaltet wird, oder ein Netzteil, das beim Start nicht antwortet und später antwortet, mit ein- oder ausgeschaltetem Ausgang, beendet den Lauf als `Netzteil oder Spannung geändert`, so wird neben einer Schiene, die anderswo gespeist wird, kein zweites Netzteil eingeschaltet; ein VERBINDEN wird nicht gesendet, solange ein PD mini antwortet, mit dem der Lauf nicht begonnen hat, oder dessen Ausgang aus ist: der Lauf endet, wie eine Messung außerhalb einer Sitzung ihn beendet, mit `Netzteil oder Spannung geändert` für einen PD mini, mit dem der Lauf nicht begonnen hat, und mit `Netzteilausgang abgeschaltet` für seinen eigenen; während einer Suche zudem die Schienenspannung innerhalb 1,0V des ersten Fensters | Abbruch |
| Die Schienenspannung im Fenster einer Suche | in jedem Fenster einer Suche vorhanden, ihr Mittel bei 3,0V oder mehr (`SERVO_LIMRUN_RAIL_MIN_MV`), das erste Fenster eingeschlossen | Abbruch, bevor das Fenster die Suche bewegt: `kein Spannungswert im Fenster` ohne Wert, `Netzteil oder Spannung geändert` unter 3,0V; Bezug des 1,0-V-Bands ist das erste Fenster des Laufs, das die Spannung enthält |
| Schrittweite | 10µs | begrenzt die Änderung der angeforderten Pulsweite je Schritt; wie stark das Horn dabei gegen einen Anschlag drückt, hängt vom Einbau ab |

Sie gelten in jeder Phase. Suche und Schutzmechanismen verwenden den Betrag des
Stroms. Bei umgekehrtem Shunt wird der Strom eines blockierenden Servos stärker
negativ; die Blockierung wird trotzdem wie bei richtig eingebautem Shunt
erkannt. Ein Messwert von -32768mA zählt als 32768mA, über der Grenze von 3,0A.
Der Lauf folgt den Regeln des SERVO-Bildschirms und des Programmierports für das
Einschalten: es wird abgelehnt, solange der Port gehalten wird, ein gesetzter
STOP oder verlorene Touch-Ereignisse halten SERVO AUS, und ein Einschalten, das
nicht ankommt, beendet den Lauf.

Der Abgleich ist `test/host/servo_sync.c` und läuft in der Host-Suite gegen ein
modelliertes Servo (`test/host/servo_sim.c`); kein Firmware-Image enthält ihn.

### Was einen Endlagenlauf beendet

STOP, LAUF BEENDEN in der Fußleiste von LIMIT RUN, ein Ausschalten durch den
Bediener, Linkverlust, das Verlassen des Bildschirms, die manuelle Übernahme des
Servos, eine Änderung an den Einstellungen des Servos, verlorene
Touch-Ereignisse, der INA3221, der aufhört, das Messgerät zu sein, und ein
Netzteil, das aufhört zu antworten, auslöst, ausschaltet oder dessen Sollwerte
sich ändern: die Gründe des automatischen Tests, in [Was einen Lauf
beendet](#was-einen-lauf-beendet). Das Aus- und Einschalten durch den Lauf
selbst beendet nichts. Jeder Grund beendet den Lauf als ABGEBROCHEN, mit
ausgeschaltetem Ausgang und SERVO AUS. Das beendet den Puls, wo er steht: das
Servo fährt nicht in die Mitte. Auf dem Rückweg nach der letzten Messung behält
ein Ende, das kein Fehler ist, das Ergebnis ([Die
Rampe](#die-rampe-der-fahrten-eines-laufs)). Fehler darunter sind ein Wert an
der Grenze von 3,0A, ein abgeschnittener Wert, 1,0A für 400ms, ein Fenster ohne
Spannung der Schiene und die Fehler des automatischen Tests, die beiden des
AS5600 eingeschlossen ([Sicherheit, Fehler](Safety-de.md#fehler)). In einer
Sitzung des Programmierers ist SERVO schon AUS, und eine Lücke des AS5600, die
den Lauf dort beendet, fordert kein Ausschalten an. Ein Lauf, der endet, während
er auf SERVO EIN wartet, fordert zudem das Ausschalten an: ein Einschalten, das
er anforderte und das der Prüfstand noch nicht übernommen hat, schaltet SERVO
nach dem Ende nicht ein. Ein Start des Panels löscht den Lauf ohne Bericht.

Ein Lauf, der als NICHT BESTANDEN endet, schaltet SERVO und die Versorgung des
Servos aus: den Ausgang des PD mini und PROG 5V am Port des rbmod-Carriers. Ein
NICHT BESTANDEN in einer Sitzung des Programmierers fordert zuerst LEAVE an, und
die Versorgung geht aus, sobald der Port zurück ist. Ein Ende als GEFUNDEN, FREI
oder BESTANDEN fährt das Servo mit der Rampe auf PULS MITTE zurück, schaltet
dann SERVO und die Versorgung aus.

#### Die Servoversorgung nach einem Lauf

LIMIT RUN nach GEFUNDEN, FREI oder BESTANDEN und RUDER AUTO nach BESTANDEN
schalten die Versorgung des Servos aus wie MODELL nach jedem Lauf: PROG 5V am
Port des rbmod-Carriers, den Ausgang des PD mini, oder Port und Schiene eines
Servo Moduls. PROG 5V speist alle vier Programmierports des Carriers,
die Schiene eines Servo Moduls die Servos an seinen anderen Ports, und ein PD
mini speist womöglich die Servos von PASS-THROUGH: sie verlieren damit ihren
Strom. Das Ergebnis bleibt auf der
Seite, und eine ihrer Zeilen sagt nach den Messwerten, ob das Servo Strom hat
(`shared/ui/servo_run/servo_run_power.c`):

| Zeile | Wann |
| --- | --- |
| `SERVO OHNE VERSORGUNG` | was das Servo speist, liest AUS |
| `SERVOVERSORGUNG WIRD ABGESCHALTET` | eine Versorgung, die der Prüfstand schaltet, liest noch EIN, in den ersten 2000ms nach dem Ende |
| `SERVO HAT NOCH STROM: SEINE VERSORGUNG AUSSCHALTEN`, in Rot mit einem Blitz | es liest danach noch EIN, oder sofort, wo der Prüfstand nicht schaltet: eine fremde Versorgung, oder ein wieder eingeschalteter Ausgang |
| `SERVOVERSORGUNG UNBEKANNT, EVTL. AN: PRÜFE SENSORS`, in der Warnfarbe | ein Messwert fehlt: kein INA3221-Fenster der Servoschiene in den letzten 1000ms, PROG 5V nicht gelesen, oder ein Servo Modul, das keine Daten sendet |

Ein PD mini und PROG 5V sind aus, wo ihr Ausgang AUS liest und der INA3221
die Schiene unter 3,0V. Bei 3,0V oder mehr speist eine andere Versorgung das
Servo, und die Zeile sagt, dass es Strom hat. Für eine fremde Versorgung gilt
allein der INA3221. Für ein Servo Modul gelten seine Daten: die Schiene ist an
nach ihrem Schalter oder ab 3,0V, und erreicht das Servo, solange der
Schalter des Ports nicht aus ist.

Was danach Strom braucht, schaltet ihn mit seinem eigenen 2s-Halten ein: SERVO
EIN + START des nächsten Laufs, SERVO EIN auf LIVE, SWEEP und RUDER, VERBINDEN
auf KST und HITEC. An einem Servo Modul schalten LIMIT RUN und RUDER AUTO weder
Schiene noch Port ein: beide zuerst unter SERVO MODUL > VERSORGUNG einschalten.

Die zuletzt geschriebenen Werte bleiben im Servo. Ein Lauf, der schrieb und
nicht bestand, zeigt auf der linken Karte `VORHER: KST001` und `ZURÜCKSPIELEN IN KST`, an
einem Hitec-Servo `ZURÜCKSPIELEN IN HITEC`. Ein
Schreiben, das nach dem Senden scheitert, ohne Antwort oder mit einer
Antwort, die der Programmierer nicht annimmt, gilt als geschrieben: ein Teil
davon kann angekommen sein. Ebenso ein Schreiben, das dem Programmierer
übergeben und beim Ende des Laufs nicht beantwortet ist, auch nach einem
STOP in seiner Sitzung; die Zeile `Backup:` nennt dann die Datei, die diese
Sitzung davor gespeichert hat. Ein Schreiben, das der Programmierer vor dem
Senden ablehnt, gilt als keines.
ZURÜCKSPIELEN im Programmierer gibt nach VERBINDEN und ALLES AUSLESEN die Werte vor dem Lauf zurück,
als gewöhnliches Schreiben von LEFT ANGLE, RIGHT ANGLE, PULSE LOWER und PULSE UPPER
([Die Werte vor einem fehlgeschlagenen Lauf](#die-werte-vor-einem-fehlgeschlagenen-lauf)).
Eine Sitzung nach dem Lauf ist unabhängig davon; ihr erstes Schreiben
legt eine eigene Backup-Datei an.

![Ein Lauf, nach einem Schreiben beendet](img/de/servo-limrun-stopped.png)
![ZURÜCKSPIELEN nach einem Endlagenlauf](img/de/servo-limrun-restore.png)

### Die Werte vor einem fehlgeschlagenen Lauf

LIMIT RUN mit SUCHEN + PROGRAMMIEREN und RUDER AUTO führen einen Eintrag für jeden Lauf, der schrieb und
nicht bestand: die beiden Endregister, wie der Lauf sie las, bei KST und Chaservo auch PULSE LOWER
und PULSE UPPER, die Backup-Datei, das Datum und das Label des Servos. Karte und Bericht des Laufs
nennen den Eintrag mit seiner Datei, `VORHER: KST001`, oder ohne Karte mit seinen Werten,
`VORHER: 150/150 900-2100us`.

**Mit Label.** Gib dem Servo ein [Label](#gelabelte-servos-ablage) und scanne oder wähle es vor dem Lauf.
ZURÜCKSPIELEN auf der Seite KST oder HITEC bietet dann die Werte an, die dieses Servo vor seinem
ersten fehlgeschlagenen Lauf hatte, solange es noch das hält, was der letzte fehlgeschlagene Lauf
hinterließ. Ein BESTANDEN mit dem Label oder ZURÜCKSPIELEN schließt diesen Eintrag. Sind seitdem Werte
von Hand gesetzt, oder klebt das Label auf einem anderen Servo, bietet ZURÜCKSPIELEN von sich aus keinen
Eintrag an, der nächste fehlgeschlagene Lauf legt einen eigenen an, und ein Mensch wählt aus der Liste.
Der ältere von zwei Einträgen bleibt dann nach einem BESTANDEN, bis zu seinem ZURÜCKSPIELEN oder
VERWERFEN. Ein unterbrochenes ZURÜCKSPIELEN geht mit demselben Eintrag weiter: Schließe es vor dem
nächsten Lauf ab. Ein von Hand gewählter Eintrag eines anderen Servos zählt ab dem Halten als der dieses
Servos und schließt sich, sobald seine Werte im Servo stehen: Für das andere Servo stehen sie dann nur noch
in der Datei des Laufs.

**Ohne Label, oder mit Werten, die nicht passen.** Das Panel kann zwei Servos eines Modells nicht unterscheiden. Es zeigt deshalb eine
Liste, und ein Mensch wählt aus: ZURÜCKSPIELEN, `Werte vor einem Fehllauf (4).`. Vergleiche Werte und
Datei mit dem Bericht des Laufs. Die Seite eines Eintrags nennt die alten und die neuen
Werte und schreibt nichts vor dem Halten über 2s. Sie nennt den Lauf und das Label des Servos, an dem
dieser Lauf war.

![Die Liste von ZURÜCKSPIELEN ohne Label](img/de/servo-limrun-records.png)
![Einer davon, vor dem Halten](img/de/servo-limrun-record.png)

| In der Liste | Bedeutung |
| --- | --- |
| Reihenfolge | die Einträge mit der Seriennummer oder dem Label des Servos, dann einer, der als einziger passt, dann die übrigen, dann die eines anderen Labels; in jeder Gruppe der neueste zuerst |
| `PASST` | das Servo hält die Werte, die dieser Lauf sendete oder zuletzt in ihm sah |
| `KEINE DATEI` | der Lauf hat keine Backup-Datei gespeichert: keine Karte |
| `NACH KST001` | der Lauf begann mit dem, was der fehlgeschlagene Lauf KST001 hinterließ. Der Eintrag von KST001 steht darüber und hat die Werte von vor beiden |
| die ID eines Labels | das Label des Servos, an dem der Lauf war |
| VERWERFEN, 2s halten | entfernt den Eintrag. Die Datei bleibt auf der Karte |

Ein klassisches Hitec-Servo nennt eine Seriennummer; sie benennt das Servo wie ein Label. Ein BESTANDEN
schließt jeden Eintrag mit derselben Seriennummer, mit einem Label die Einträge dieses Labels, die zu
Beginn des Laufs zum Servo passten. Ein Eintrag wird auch geschlossen durch sein ZURÜCKSPIELEN, durch VERWERFEN, oder als ältester, wenn ein neunter Lauf nicht besteht. Von Hand
gesetzte Werte, eine unter DATEIEN geladene Datei und ein BESTANDEN ohne Label schließen nichts. Das
Panel behält bis zu 8 Einträge.

Ein neuer Lauf wird bei offenen Einträgen nicht abgelehnt. Die 40% von LIMIT RUN zählen von den Werten
vor dem ersten fehlgeschlagenen Lauf: von den weitesten der Einträge, die zum Servo passen, und der
Einträge mit seiner Seriennummer.

Der Eintrag geht vor jedem Schreiben an das Servo in den Speicher des Panels.
Dieser Speicher übersteht einen Neustart, auch einen durch den Watchdog, keinen
Stromausfall. Das Flash des Panels bekommt einen geänderten Eintrag nach dem
Lauf, wenn SERVO, MOTOR und die Versorgungen aus sind, weil ein Schreiben ins
Flash STOP und die Auslösung der Versorgung für einige zehn Millisekunden
anhält. Ein Panel, das zwischen dem ersten Schreiben und diesem Moment seinen
Strom verliert, hat keinen Eintrag: es bleibt die Backup-Datei auf der Karte,
und ohne Karte sind die Werte verloren. Nimmt das Flash den Eintrag nicht an,
meldet das Band `DIE ALTEN SERVOWERTE WERDEN NOCH GESICHERT: WARTE KURZ`, und
nach 10s folgt der nächste Versuch.

### Ergebnisse

- Ein Endpunkt wird bereits um 25µs zurückgenommen gemeldet.
- „Keine Endlage gefunden“ (`FREI`) heißt: die Suche hat das Ende ihres
  Wegs gemessen, ohne dass das Gestänge blockiert ist: PULS MIN oder PULS
  MAX an einem SERVO-PWM-Pin, PULSE LOWER oder PULSE UPPER des Servos am
  PROG-PORT.
- Ein Endpunkt gleich PULS MITTE (am PROG-PORT NEUTRAL des Servos) heißt: auf dieser
  Seite stieg der Strom bei 10, 20 oder 30µs. Ein Anschlag ist eine Ursache, ein
  schwergängiges Gestänge oder eine Last auf dieser Seite eine andere. Die Karte nennt
  Strom und Puls, `OBERES ENDE: 0.92A BEI 1520us, FREI 0.12A`, und `MANUELL PRÜFEN, OB
  DAS GESTÄNGE FREI LÄUFT`. Ein solches Ende wird nie geschrieben: LIMIT RUN mit
  SUCHEN + PROGRAMMIEREN und RUDER AUTO enden als NICHT BESTANDEN, `Strom steigt neben der
  Mitte`. Nach der ersten Suche ist noch nichts geschrieben. Für die Suche nach dem
  ersten Wert gilt dasselbe: dieser Wert bleibt im Servo, und ZURÜCKSPIELEN wird angeboten.
- Nach einem Ende unter 40% des Weges seiner Seite fragt das Panel, bevor es geschrieben
  wird ([Die Frage](#verfahren)). Der Bericht hat eine Zeile für jedes Ende:
  `Oberes Ende: bei 1645us, 19% des Weges, 28 von 150; gefragt: nicht geschrieben`.
  Die Zeile der CSV, die das Ende fand, hat Anteil und Antwort in ihrer letzten Zelle.
  Steht ein Wert dieses Laufs im Servo, nennen Karte und Bericht zuerst die Werte vor
  dem Lauf und die im Servo, `LINKS 150>86  RECHTS 150>80`, und `VOR EINEM
  NEUEN LAUF IN KST ZURÜCKSPIELEN`.
  RUDER AUTO fragt hier nichts: seine Werte folgen dem am SOLL gemessenen
  Winkel, nicht dem Ende, und ein Ende vor dem SOLL bekommt keinen Wert.
- Drückt die Fläche schon in der Mitte gegen einen Anschlag, unterscheidet die
  Suche das nicht von einer schwergängigen: vor der Mitte gibt es keinen
  Messwert. Diese Seite kann `FREI` melden, mit einem Freistrom weit über dem der
  anderen Seite.
- Eine Endlage nahe der Mitte kann eine Schwergängigkeit im Gestänge sein,
  etwa ein klemmender Umlenkhebel oder eine streifende Schubstange, statt des
  Endes des Ruderwegs.

| Urteil | Bedeutung |
| --- | --- |
| GEFUNDEN | nur Suche: eine Endlage blockiert; die Endpunkte werden gemeldet |
| FREI | keine Endlage blockiert; nichts wird geschrieben |
| BESTANDEN | programmiert, und beide Enden in der letzten Suche frei |
| NICHT BESTANDEN | der Lauf endete wie geplant und eine Endlage blockiert weiterhin, oder das Servo lässt sich nicht programmieren |
| ABGEBROCHEN | ein Schutz, der Bediener, der Link, das Messgerät, das Netzteil oder der Programmierer hat ihn beendet |

Die Zustandszeilen der linken Karte zeigen bis zum Start des nächsten
Laufs das Urteil, den Grund oder die Werte (`LINKS 150>87  RECHTS 150>95`),
ZURÜCKSPIELEN, beide Bereiche oder den Ausgang, an dem der Lauf begann, und
den Dateinamen des Berichts. UNTERES ENDE und OBERES ENDE zeigen die Enden,
die der Lauf zuerst fand.

![Ein programmiertes Servo](img/de/servo-limrun-pass.png)
![Nur Suche](img/de/servo-limrun-found.png)
![Die Pulse des Servos außerhalb von PULS MIN und PULS MAX](img/de/servo-limrun-range.png)

Der Lauf schreibt `LIMITnnn.CSV`, eine Zeile je Stellung, die seine Suchen
bewertet haben, und den Bericht `LIMITnnn.TXT` unter derselben Nummer in
`USER/LOGS`, der nächsten freien Nummer dieses Ordners, unabhängig davon, was
BERICHT auf PRÜFLING sagt. Ein Lauf, der vor seiner ersten bewerteten
Stellung endet, schreibt nur den Bericht. Mit Testaufzeichnungen AUS unter
SETUP > SD CARD wird keine der beiden Dateien geschrieben
([Setup](Screens-setup-de.md#sd-card-welche-logs-geschrieben-werden-und-wohin)). Während eines Laufs schreiben weder die Prüfstands- noch die
Netzteilaufzeichnung eine Zeile. Die Laufzeit und Summen der
Netzteilaufzeichnung werden weitergezählt. Vom Start bis zum Schließen
der Berichtsdatei auf der Karte gilt der Lauf als offener Aufzeichnungslauf: WLAN und ein Update warten
darauf, wie auf die CSV eines Laufs. Ein Lauf am modellierten
Servo des Hosts mit REVERSION AUS und SERVOPULSE auf 1000-2000; die
Anschläge bei 1150µs und 1880µs Hornweg liegen bei 1208µs und 1817µs
Eingangspuls, sobald PULSE LOWER und PULSE UPPER 1000,0µs und 2000,0µs
sind:

```text
RCBENCH SERVO-ENDLAGEN-BERICHT
Ergebnis:        BESTANDEN
Prüfling:        SERVO
Firmware:        rcbench 0.24.2-rc5
Modus:           Suche, dann LEFT ANGLE und RIGHT ANGLE programmiert
Ausgang:         GPIO 13 PROG-PORT 1, 50Hz
Pulsbereich:     Mitte 1500us, 1000-2000us
Gesucht:         von 1500us bis 1000us und 2000us
Strom:           INA3221 0x40 CH1, Fenster zu 50ms, Shunt 100.0mΩ
Suchregel:       Schritte zu 10us, 120ms warten, Mittel über 80ms; blockiert über 1.8 x frei und +0.15A
Schutz:          ein Messwert ab 3.0A, über 1.0A für 400ms, 200ms kein Fenster, 40s je Suche
Dauer:           90.5s
AS5600:          nicht eingebaut, keine Winkel

ENDEN (die Suche vor dem Programmieren)
Unteres Ende:    blockiert bei 1200us, Endpunkt 1235us; frei 0.120A, blockiert 0.627A
Oberes Ende:     blockiert bei 1820us, Endpunkt 1785us; frei 0.120A, blockiert 0.322A

PROGRAMMIEREN (LEFT ANGLE und RIGHT ANGLE, Einheit unbekannt)
Servo:           20k_sel 1, REVERSION AUS
Servopulse:      NEUTRAL 1500.2us, PULSE LOWER 900.0us, PULSE UPPER 2100.0us
Pulse schreiben: PULSE LOWER 900.0 -> 1000.0us, PULSE UPPER 2100.0 -> 2000.0us
LEFT ANGLE:      150 vorher, 87 nachher; begrenzt das untere Ende
                 Anteil frei 0.580, blockiert 0.600; Vorhalt 93, Anteil 0.940; Endwert 87
RIGHT ANGLE:     150 vorher, 95 nachher; begrenzt das obere Ende
                 Anteil frei 0.620, blockiert 0.640; Vorhalt 99, Anteil 0.960; Endwert 95
Verfahren:       linear im Puls; Vorhalt +3% auf den Anteil am ersten blockierten Puls, dann der Anteil, den seine Suche frei fand
Schreibvorgänge: Werte geschrieben 6, Schreibvorgänge gesendet 4, Grenze 8 Werte; Sitzungen 4
Backup:          KST001, die Werte vor dem Lauf

ENDEN NACH DEM PROGRAMMIEREN (beide neu gesucht)
Unteres Ende:    frei bis 1000us; frei 0.120A
Oberes Ende:     frei bis 2000us; frei 0.120A

Einheit: Die Einheit von LEFT ANGLE und RIGHT ANGLE ist unbekannt. Der Weg wird als linear zur Pulsbreite von NEUTRAL bis PULSE LOWER und PULSE UPPER angenommen. Das ist nicht gemessen.
Stellungen:      bewertet 265, alle in der CSV
Prüfstand: die gefundenen Enden werden nicht auf PULS MIN und PULS MAX angewendet.
```

Mit eingebautem AS5600 hat jedes Ende eine Zeile mit dem Winkel des Horns
an seiner letzten freien Stellung, `AS5600 +38.5° an der letzten freien
Stellung`. Ein Lauf, der schrieb und nicht bestand, hat eine Zeile
`Zurückspielen:`. Ein Lauf, der kein Schreiben sendete, hat keine Zeile
`Backup:`: die Werte vor dem Lauf liegen ab dem ersten Schreiben vor.
Die Zeile `Backup:` nennt die Datei, die das erste Schreiben dieses
Laufs sicherte, auch wenn dieses Schreiben gesendet wurde und verloren ging,
nie die Datei eines früheren Laufs. Die Zeile `Gesucht:` nennt Mitte und Enden der Suche; ein
Lauf, der vor seiner ersten Suche endete, hat keine. Ein Lauf an einem
SERVO-PWM-Pin oder mit einem Servo, das nicht antwortete, hat keine Zeile `Servopulse:`.

`LIMITnnn.CSV` enthält eine Zeile je Stellung, die eine Suche bewertet hat,
in der Reihenfolge der Bewertung: jede Suche von ihrer Mitte nach außen, die
untere Seite zuerst. Die Zellen trennt `;`, mit Dezimalpunkt, wie in jeder
CSV des Prüfstands. Die Datei hält höchstens 600 Zeilen
(`SERVO_LIMRUN_ROWS_MAX`), etwa 27kB: 6 Suchen über 1000µs Weg in Schritten
zu 10µs. Eine Stellung, die nach Zeile 600 bewertet wird, wird gezählt und
nicht geschrieben; die Zeile `Stellungen:` des Berichts nennt beide Zahlen,
`Stellungen:      bewertet 637, in der CSV 600, über ihrer Grenze 37`. Ein
Lauf, der keine Stellung bewertet hat, hat keine Zeile `Stellungen:`.

| Spalte | Inhalt |
| --- | --- |
| `row` | die Nummer der Zeile ab 1 |
| `search` | `1` die erste Suche einer Seite, `2` eine Suche nach einem Schreiben (die des Vorhalts oder die, die findet, welches Register die Seite begrenzt), `3` die letzte Prüfung |
| `side` | `LOW` (kürzere Pulse) oder `HIGH` |
| `pulse (us)` | der befohlene Puls |
| `current (A)` | der mittlere Strom über die 80ms der Stellung, auf 1mA |
| `voltage (V)` | die Schienenspannung des INA3221-Fensters, das die Stellung bewertete, auf 10mV |
| `angle (deg)` | der Winkel der Winkelquelle ab SENSOR-MITTE, auf 0.01°; leer ohne Winkel |
| `state` | `BASE` für die ersten 3 Stellungen jeder Suche, die den freien Strom bilden, außer eine ist `BOUND`; `FREE` unter der Schwelle; `BOUND` darüber, die letzte Zeile der Suche |
| `free (A)` | der freie Strom der Suche nach der Stellung: das Mittel ihrer `BASE`-Zeilen; in einer `BOUND`-Zeile unter den ersten 3 der Strom auf der anderen Seite der Mitte |
| `threshold (A)` | der größere Wert aus 1.8 x frei und frei + 0.15A, + 0.35A in einer `BOUND`-Zeile unter den ersten 3; leer in einer `BASE`-Zeile |
| `end point (us)` | in einer `BOUND`-Zeile der Endpunkt, den die Suche meldet, 25µs innerhalb der letzten freien Stellung; sonst leer |
| `info` | in Zeile 1 die Beschreibung des Laufs: Name des Prüflings, Notiz zum Lauf, Datum, Firmware, Servotyp, Messgerät und Winkelquelle ([Logs](Screens-bench-de.md#logs)); in der letzten Zeile eines abgebrochenen Laufs der Schlüssel `end`; sonst leer |

Der programmierte Lauf oben, seine ersten Zeilen und die blockierte Zeile
seiner ersten Suche:

```text
row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;free (A);threshold (A);end point (us);info
1;1;LOW;1500;0.120;6.00;;BASE;0.120;;;dut=SERVO&note=greased&date=2026-11-24T10:31&fw=0.24.2-rc5&servo=DIGITAL&meter=INA3221 0x41 CH2
2;1;LOW;1490;0.119;6.00;;BASE;0.120;;;
3;1;LOW;1480;0.120;6.00;;BASE;0.120;;;
4;1;LOW;1470;0.121;6.00;;FREE;0.120;0.270;;
31;1;LOW;1200;0.627;6.00;;BOUND;0.120;0.270;1235;
```

LOGS listet `LIMITnnn.CSV` neben seinem Bericht, die CSV zuerst; LÖSCHEN auf
der CSV entfernt auch den Bericht ([Logs](Screens-bench-de.md#logs)). Eine
`LIMITnnn.TXT` von Firmware 0.23.17 und älter hat keine CSV daneben.

Der vollständige Endlagenlauf und die Zahlen oben wurden nicht an einem echten
Servo gemessen. Unbekannt bleiben die Einheit von LEFT ANGLE und RIGHT ANGLE,
ihre Zuordnung zu den Pulsseiten an einem echten KST- oder Chaservo-Servo,
Bewegungen beim Schreiben einer Grenze, die Dauer einer Sitzung an der Hardware
und die Zeit von VERLASSEN bis zu einem wirksamen Einschalten. Bei den Versuchen
mit der Servoprogrammierung an einem Chaservo überstanden geschriebene Werte
einen Versorgungszyklus. Die Persistenz bei KST-Servos und über wiederholte
Zyklen ist nicht gemessen.

## Zwei Servos auf einer Ruderfläche abgleichen

### Zweck

Zwei Servos an einer Fläche (Doppelquerruder, geteiltes Höhenruder) arbeiten
gegeneinander, sobald ihr Weg oder ihre Mitte nicht übereinstimmen, und ziehen
dafür dauerhaft zusätzlichen Strom. Die Fläche zeigt kein sichtbares Zeichen.

### Verfahren

Die beiden hören am Punkt des kleinsten Gesamtstroms auf, gegeneinander zu
arbeiten. Die Suche hält Servo A fest und fährt eine Korrektur an Servo B
durch, in der Mitte und bei ±300µs Ausschlag:

- ein Unterschied in der Mitte ist ein Offsetfehler (Trimmung);
- ein Unterschied an einem Ende ist ein Wegfehler für dieses Ende.

Jede Stufe führt 3 Suchläufe mit je 7 Punkten aus. Der erste Suchlauf deckt
±40µs um den Startpunkt der Stufe ab: 0µs bei der Mittenstufe, der Ausschlag
von ±300µs bei den Endstufen. Jeder spätere Suchlauf ist auf den besten Punkt
des vorigen zentriert und deckt ±13µs, dann ±4µs ab. Jeder Punkt wartet 120ms plus die Fahrzeit bei angenommenen
0,8µs/ms und mittelt den Strom dann über 100ms. Ein Minimum gilt, wenn der
Strom über den Suchlauf um mindestens 0,08A schwankt. Die Stromobergrenze
für das Paar liegt bei 4,0A.

Jedes Ende bekommt seine eigene Korrektur; ein Gestänge mit Horn und
Schubstange ist nicht symmetrisch zur Mitte. Ein Sensor für den gemeinsamen Strom beider Servos genügt.

### Ergebnisse

- Ein Paar, das bereits abgeglichen ist, liefert ein Minimum bei Korrektur
  null.
- „Kein Minimum“ heißt: der Strom schwankt über den breitesten Suchlauf um
  weniger als 0,08A.
- Zwei Servos, die sich einig sind und beide falsch stehen, erzeugen keinen
  Stromunterschied. Dieser Fall braucht den Beschleunigungssensor oder eine
  Sichtprüfung.

## Automatischer Test

### Zweck

Der automatische Test misst den Strom in Ruhe, während der Bewegung
und beim Halten einer Endstellung. Er schätzt die Stellzeit bei den für
das Servo vorgesehenen Spannungen und sucht die Spannung, bei der keine
Bewegung mehr erkennbar ist (Brown-out). Ohne eingeschaltete Winkelquelle
(siehe unten) misst er keine Hornposition. Bewegung wird aus dem Strom
des Netzteils abgeleitet, das das Servo versorgt: am PD mini (WeAct PD
Power Mini V1), wenn der Abschnitt PD MINI der SUPPLY-Optionen ihn freigibt, sonst am Netzteilmodell
des Panels. Ein Lauf am Modell ist im Bericht als Simulation gekennzeichnet; seine
Messwerte sind simuliert. Ist der INA3221 beim Start des Laufs das Messgerät der
Servo-Schiene und das Netzteil der PD mini, liest der Lauf stattdessen den
INA3221-Kanal, der das Ziel des Testers überwacht, in 50-ms-Fenstern: siehe
[Der Strommesser des Laufs](#der-strommesser-des-laufs).

Starte den Test mit 2s HALTEN: SERVO EIN + START in der Fußleiste von TEST auf
SERVO: Bei SERVO AUS schaltet das Halten PORT-PWM ein, wo der Port es braucht,
fordert das Einschalten an, wartet bis zu 500ms auf SERVO EIN und startet den
Lauf mit den Einstellungen, die es beim Auslösen gelesen hat. Jedes Ende eines
Laufs, BESTANDEN eingeschlossen, schaltet SERVO aus. Die
[Bildschirmbeschreibung](Screens-bench-de.md#servo) erklärt die Bedienung und
die Karte BEREIT. Der Ablauf ist in `shared/servo/servo_test.c` implementiert;
die unten genannten Konstanten stehen in `servo_test.h`.

### Verfahren

Die Spannungsstufen sind Stufe 4.8V und Stufe 6.0V des Laufs (Liste OPTIONEN von TEST), und mit HV-SERVO an Stufe 7.4V und Stufe 8.4V. HV-SERVO ist nach jedem Neustart aus. Die
Enden des Laufs liegen um Bereich des Wegs beiderseits von PULS MITTE:
Bereich in der Liste von TEST ist die Einstellung von SWEEP, und AUSGANG
darunter öffnet das Servoprofil. Haltezeit ist ebenfalls die von SWEEP,
Name des Prüflings, Notiz zum Lauf und Bericht die des Hubs. Ein
Lauf mit einer Stufe über 6,0V startet nur über die Warnung NUR HV-SERVOS,
2s gehalten. Die Strombegrenzung im Lauf ist SET A von SUPPLY, die die
Zeile PD MINI der Karte BEREIT zeigt und ein Tippen dort setzt
([Die Strombegrenzung des Laufs](#die-strombegrenzung-des-laufs)).

Jede Stufe durchläuft diese Phasen:

| Phase | Das Servo | Endet |
| --- | --- | --- |
| SETZEN | auf PULS MITTE; die Spannung wird verlangt; die erste Stufe schaltet den Ausgang ein | wenn das Netzteil den Sollwert auf 0,05V genau zurückliest, spätestens nach 3000ms |
| EINSCHWINGEN | auf PULS MITTE | nach Einschwingzeit des Laufs |
| RUHE | auf PULS MITTE: der Ruhestrom ist der Mittelwert der Messwerte, das Ruherauschen ihre Standardabweichung | nach 1000ms |
| BEWEGEN | ein Sprung auf ein Ende, ohne Rampe: TEMPO gilt nicht | bei der Ankunft oder nach 3000ms plus der Verzögerung des Strommessers (3300ms am PD mini): verspätet mit erkannter Bewegung, unerkannt ohne |
| HOLD | an diesem Ende: der Haltestrom ist der Mittelwert der Messwerte | nach Haltezeit, mindestens 600ms |

Die beiden Enden sind die von SWEEP: BEREICH des Wegs zu beiden Seiten von
PULS MITTE, ohne Trim. Mit den Vorgaben (BEREICH 80%, WEG +/-90 Grad,
PULS MIN 1000us, MAX 2000us) sind das 1100 und 1900us. KURVE und TEMPO
gelten nur für SWEEP.

Auch nach einem vollständig abgeschlossenen Lauf werden der Ausgang und SERVO
ausgeschaltet. Die Hornanzeige und SOLL-PULSBREITE behalten die zuletzt vom Lauf
angeforderte Stellung.

Die ersten beiden Bewegungen jeder Stufe gehen von der Mitte zum unteren
und dann zum oberen Ende. Sie messen den Haltestrom an beiden Enden und
zählen nicht zum Ergebnis. Danach folgen Bewegungen von Ende zu Ende:
entweder die unter Bewegungen gewählte Anzahl oder so lange wie Testzeit
vorgibt, abhängig von Länge nach. Je Stufe werden höchstens
1000 Bewegungen gezählt.

- **Schwelle:** je Stufe der größere Wert aus 0,020A
  (`SERVO_TEST_MOVE_MIN_A`) und dem 3-fachen (`SERVO_TEST_NOISE_K`)
  Ruherauschen, der Standardabweichung der Messwerte in RUHE. Der Bericht
  nennt sie in der Spalte `Schw.`. Ein Servo, dessen Messwerte in Ruhe um
  0,010A streuen, hat eine Schwelle von 0,030A.
- **Bewegung:** ein Messwert, der mehr als die Schwelle vom Wert vor dem
  Befehl entfernt ist: darüber, oder darunter, wenn das Servo ein Ende
  verlässt, an dem es gegen einen Anschlag gedrückt hat.
- **Ankunft:** Nach erkannter Bewegung muss zunächst ein Messwert um
  mehr als die Schwelle über dem Haltestrom des Zielendes liegen. Als
  Ankunft zählt dann der erste Messwert, der wieder innerhalb von 0,05A
  (`SERVO_TEST_BAND_A`) um diesen Haltestrom liegt. Ein Messwert, der noch
  um mehr als die Schwelle darüber liegt, gilt weiterhin als Bewegung,
  auch wenn er schon im Band von 0,05A liegt. Das breitere Band erkennt
  deshalb keine Ankunft zu früh. Fällt der Strom stattdessen um mehr als
  0,05A unter den Haltestrom, etwa nach einem Stromstoß beim
  Beschleunigen, gilt die folgende Regel. Die Halteströme beider Enden
  können sich um mehr als 0,05A unterscheiden. Ein Messwert noch auf dem
  Niveau des Startendes oder ein steigender Strom beim Durchlaufen des
  Zielniveaus zählt deshalb nicht als Ankunft.
- **Ankunft bei einem höheren Halte- als Bewegungsstrom**, etwa an einem
  mechanischen Anschlag: Der Strom überschreitet das Halteniveau nicht.
  Als Ankunft zählt deshalb der erste von zwei aufeinanderfolgenden
  Messwerten nach erkannter Bewegung, die jeweils höchstens 0,05A vom
  Halteniveau und voneinander abweichen. Ein Strom, der das Zielniveau
  mit weniger als 0,05A Anstieg je Messwert durchläuft, kann dabei
  irrtümlich als Ankunft erkannt werden.
- **Nicht unterscheidbar:** Liegt der Bewegungsstrom innerhalb von 0,05A
  um den Haltestrom des Ziels, lässt sich das bewegte Servo nicht von
  einem bereits angekommenen unterscheiden. Die ersten zwei Messwerte
  nach erkannter Bewegung bestimmen dann die Ankunft.
- **Fenster:** eine Bewegung hat 3000ms (`SERVO_TEST_TRAVEL_TIMEOUT_MS`)
  plus die Verzögerung des Strommessers, um anzukommen: 3300ms am PD mini,
  dessen Messwerte eine Ankunft etwa 300ms später zeigen. Die Verzögerung
  wird addiert, statt die letzten 300ms des Fensters unbeurteilt zu
  lassen: ein Servo, das bei 2900ms ankommt, zeigt das bei etwa 3200ms
  und wird gemessen, und eine Bewegung, die nie ankommt, ist trotzdem
  verspätet, 300ms später. Ein Messwert am Ende des Fensters oder danach,
  3300ms am PD mini, ist nie eine Ankunft: die Bewegung ist verspätet.
- **Unerkannt:** eine gezählte Bewegung ohne Messwert jenseits der Schwelle
  binnen des Fensters. Der Strom unterscheidet sie nicht von einem stillstehenden
  Servo: sie wird weder gemessen noch als verspätet gezählt, und der Bericht
  zählt sie in der Spalte `Unerk.`. Eine Stufe, bei der keine Bewegung
  erkannt wurde, lautet `NICHT MESSBAR`.
- **Stellzeit:** vom Befehl bis zum Messwert der Ankunft.
- **Strom in Bewegung:** der Mittelwert der Messwerte zwischen Befehl und
  Ankunft; der Spitzenwert ist der höchste davon.

Das Ankunftsband bleibt bei 0,05A, während sich die Bewegungsschwelle an
das Ruherauschen anpasst. Beim Nachspielen der beiden unten beschriebenen
Prüfstandsläufe liefern ein Band von 0,05A und ein Band in Höhe der
Schwelle dieselben Stellzeiten, auf die Millisekunde genau. Messwerte um
mehr als die Schwelle über dem Haltestrom gelten in beiden Fällen noch
als Bewegung. Entscheidend ist daher die angepasste Bewegungsschwelle. Eine feste
Bewegungsschwelle von 0,10A, der Wert der Firmware 0.13.0, übersieht den
MG90S, der sich mit 0,04 bis 0,077A über 0,001A Haltestrom bewegt: keine
Bewegung wird erkannt, jede läuft nach 3000ms aus und zählt als verspätet,
und der Lauf lautet NICHT BESTANDEN.

**Einschränkung: die Bewegung zur Mitte kann in RUHE reichen.** Mit
Einschwingzeit 500ms tragen die Messwerte in RUHE noch das Ende der Bewegung
der Stufe zur Mitte: beim 1102HB bei 5,00V 0,025A, fallend auf 0,003A,
aus der Verzögerung des PD mini von 0,3s und der Bewegung selbst. Das hebt
den Ruhemittelwert und das Rauschen und damit die Schwelle: dort 0,026A
statt 0,020A. Eine längere Einschwingzeit vermeidet diese Überlagerung.

**Brown-out.** Nach den Stufen, mit BROWN-OUT an: ab 5,00V
(`SERVO_TEST_BROWNOUT_START_V`) oder der geltenden Spannungsgrenze, wenn
die niedriger ist, in Schritten von Brown-out-Schritt abwärts bis
Brown-out Mindestspannung, der Untergrenze, oder bis zum kleinsten Sollwert des Netzteils,
wenn der höher liegt. Brown-out-Schritt ist 0,1 bis 1,0V, vorgegeben 0,20V
(`SERVO_TEST_BROWNOUT_STEP_V`); Brown-out Mindestspannung ist 2,0 bis 4,8V,
vorgegeben 3,00V (`SERVO_TEST_BROWNOUT_FLOOR_V`). Beide werden unter
BROWN-OUT in der Liste OPTIONEN von TEST gesetzt, deren Überschriftzeile
den Lauf am geltenden Netzteil nennt, und im NVS (nichtflüchtiger
Speicher) gehalten.
Die k-te Spannung ist der Start abzüglich k Schritten, auf 0,01V. Die
geltende Grenze ist die niedrigste aus SPANNUNG MAX, dem Höchstwert des
Netzteils und beim PD mini seiner Eingangsspannung abzüglich 0,7V. Liegt die Untergrenze zwischen zwei regulären Stufen, wird sie als letzte
Stufe angefahren; dieser letzte Schritt ist kürzer als Brown-out-Schritt: Brown-out Mindestspannung 3,1V in Schritten von 0,20V geht 5,0, 4,8 ...
3,2, 3,1V, und 4,8V in Schritten von 1,0V geht 5,0, 4,8V. Am Modell, dessen
kleinster Sollwert 3,3V ist, geht der vorgegebene Lauf 5,0, 4,8 ... 3,4,
3,3V, und eine Brown-out Mindestspannung unter 3,3V endet ebenfalls dort. Liegt Brown-out Mindestspannung bei oder über der Startspannung, wird nur die
Startspannung geprüft. Bei einer Grenze von 4,5V und Brown-out
Mindestspannung 4,8V läuft der Test deshalb nur bei 4,5V. Die
feinste Einstellung, 2,0V in Schritten von 0,1V, verlangt 31 Spannungen
(`SERVO_TEST_BROWNOUT_MAX`). Jede Spannung durchläuft SETZEN, EINSCHWINGEN
und RUHE, dann zwei Bewegungen (`SERVO_TEST_BROWNOUT_MOVES`), von der Mitte
zum oberen Ende und weiter zum unteren, jede 600ms gehalten. Bei einer Spannung wird **keine Bewegung** erkannt, wenn kein Messwert
der beiden Bewegungen um mehr als die zugehörige Schwelle vom Strom vor
dem jeweiligen Befehl abweicht. Die Schwelle stammt aus der RUHE-Messung
bei dieser Spannung. Der Lauf abwärts endet bei der ersten
Spannung ohne Bewegung; der Bericht nennt sie, die niedrigste, bei der sich
das Servo noch bewegt hat, und die Schwelle der zuletzt gelaufenen
Spannung. Keine Bewegung schon bei der ersten Spannung, 5,00V, lautet
`nicht messbar`: ein Servo, an dem nie Bewegung erkannt wurde, kann sich
unter der Schwelle bewegen.

| Konstante | Wert | Bedeutung |
| --- | ---: | --- |
| `SERVO_TEST_MOVE_MIN_A` | 0,020A | die kleinste Schwelle: Bewegung; über dem Wert des Ziels, noch nicht angekommen |
| `SERVO_TEST_NOISE_K` | 3 | die Schwelle in Ruherauschen, wo das größer ist |
| `SERVO_TEST_BAND_A` | 0,05A | am Haltestrom angekommen |
| `SERVO_TEST_PDMINI_LAG_MS` | 300ms | die Verzögerung des PD mini, wie der Bericht sie nennt |
| `SERVO_TEST_IDLE_MS` | 1000ms | die Ruhestrommessung |
| `SERVO_TEST_HOLD_MIN_MS` | 600ms | das kürzeste gemessene Halten |
| `SERVO_TEST_TRAVEL_TIMEOUT_MS` | 3000ms | eine Bewegung, die nicht angekommen ist, ist verspätet, nach diesem Wert plus der Verzögerung des Strommessers |
| `SERVO_TEST_SET_TOL_V` | 0,05V | ein zurückgelesener Sollwert |
| `SERVO_TEST_SET_TIMEOUT_MS` | 3000ms | für den Sollwert und für das Einschalten |
| `SERVO_TEST_STALE_MS` | 1500ms | kein neuer Messwert beendet den Lauf |
| `SERVO_TEST_STALL_ABORT_MS` | 1000ms | so lange über Blockierschwelle beendet den Lauf |
| `SERVO_TEST_CC_ABORT_MS` | 1000ms | so lange Netzteil im Konstantstrom beendet den Lauf |
| `SERVO_TEST_WIN_STALE_MS` | 200ms | ein Lauf am INA3221: so lange kein Fenster beendet ihn; 4 Fenster von 50ms. Der Endlagenlauf teilt den Wert |
| `SERVO_TEST_WIN_MS` | 50ms | ein Fenster des INA3221 |
| `SERVO_TEST_NEG_IDLE_A` | 0,020A | ein Ruhestrom unter minus diesem Wert wird als Richtung des Shunts berichtet |
| `SERVO_TEST_BROWNOUT_START_V` | 5,00V | wo der Brown-out-Lauf beginnt |
| `SERVO_TEST_BROWNOUT_STEP_V` | 0,20V | Vorgabe von Brown-out-Schritt: jeder Schritt abwärts |
| `SERVO_TEST_BROWNOUT_STEP_MIN_V`, `_MAX_V` | 0,10V, 1,00V | Bereich von Brown-out-Schritt |
| `SERVO_TEST_BROWNOUT_FLOOR_V` | 3,00V | Vorgabe von Brown-out Mindestspannung: die niedrigste verlangte Spannung |
| `SERVO_TEST_BROWNOUT_FLOOR_MIN_V`, `_MAX_V` | 2,00V, 4,80V | Bereich von Brown-out Mindestspannung |
| `SERVO_TEST_BROWNOUT_MAX` | 31 | die meisten Spannungen eines Laufs: (5,0 - 2,0) / 0,1 + 1 |
| `SERVO_TEST_BROWNOUT_MOVES` | 2 | Bewegungen je Brown-out-Spannung |

### Zeitauflösung

Ein Messwert zählt einmal. Beim PD mini ist der Zähler das Register SAMPLES
der SUPPLY-Seite: die Zahl der beantworteten Ausgangsmessungen des Moduls,
vom IOmcu gezählt. Ein Lesen der Seite, bei dem SAMPLES stehen
geblieben ist, bringt keinen neuen Messwert, gleich welche Spannung und
welchen Strom es trägt (ein Display-Lesen auf dem IOmcu, das langsam
war (bis 400ms, `PDMINI_REPLY_MS`) oder fehlschlug, lässt die letzten stehen),
und ein Lauf ohne neuen Messwert über 1,5s endet. Als Zeitstempel erhält der Messwert die Panelzeit der ersten Abfrage,
die diesen Zählerstand liefert. Das Modell zählt seine eigenen Schritte
und versieht sie selbst mit Zeitstempeln. Der IOmcu liest den
Ausgang des PD mini alle 100ms (`PDMINI_DISPLAY_MS`), das Panel die Seite
alle 100ms (`SUPPLY_LINK_READ_MS`); ein neuer Messwert erreicht den Test
also bestenfalls alle 100ms, beim Modell alle 50ms. Springt SAMPLES
zwischen zwei Lesevorgängen um mehr als eins, erreichen die Messwerte
dazwischen den Test nie: der Bericht zählt sie in seiner Zeile `Skipped`, und
die Rate des Netzteils schließt sie ein. Der Bericht nennt beide Raten, im
Lauf gemessen, und den mittleren Abstand zweier Messwerte, die den Test
erreicht haben.

Die Stellzeit endet am ersten Messwert, der wieder am Haltestrom liegt.
Sie kann deshalb um bis zu ein Messintervall zu lang ausfallen. Sie enthält auch den Weg des Befehls
vom Panel zum Pin: Render-Schleife, Control-Task, CAN-Link (Controller Area
Network) und den nächsten PWM-Frame (Pulsweitenmodulation). Diese
Verzögerung ist nicht gemessen. Wie der PD mini einen Messwert mittelt, ist
nicht bekannt.

**Die Messwerte des PD mini sind verzögert und wiederholen sich.** Zwei
Läufe am Prüfstand mit dem PD mini auf 0.13.0, ein MG90S und ein 1102HB,
lasen ihn alle 102 bis 106ms. Vom Befehl bis zum ersten Messwert 0,02A
über dem Wert davor vergehen im Median 0,31s, und ein Strom wiederholt sich
oft über mehrere Messwerte. Jede am PD mini abgelesene Stellzeit ist darum
eine Obergrenze: beim MG90S 771 bis 989ms für ein Servo mit etwa 0,1s je
60 Grad. Der Bericht sagt das in seinen Zeilen `Verzögerung`,
`Wiederholung` und `Stellzeiten`, und Stellzeit max kann einen Lauf am PD mini
nicht scheitern lassen: ihre Zeile nennt die längste Stellzeit und lautet
`Obergrenze, nicht gegen die Grenze geprüft`. Was den Strom misst, wird dem
Lauf beschrieben (`servo_test_meter_t`: ein Name, die Verzögerung, ob sich
Messwerte wiederholen, ob Stellzeiten eine Obergrenze sind); ein schnellerer
Stromsensor setzt seine eigenen Werte und lässt Stellzeit max prüfen. Ein Lauf
am Netzteilmodell des Panels nennt keine eigene Verzögerung und prüft
Stellzeit max wie der PD mini: gar nicht.

Am INA3221 ist ein Messwert ein Fenster, gezählt an der Nummer des Fensters:
springt sie zwischen zwei Fenstern, die der Lauf bekam, um mehr als eins,
zählt die Zeile `Übersprungen` die fehlenden. Das Panel nimmt jedes Fenster
einmal und in Reihenfolge. Die Warteschlange zum Bildschirm fasst 8;
dauert ein Frame länger als 400ms, gehen die ältesten Fenster verloren. Die Zeit eines Fensters ist der
späteste Zeitpunkt, zu dem es geschlossen haben kann: die Panelzeit des
Lesens, das es brachte, abzüglich 50ms für jedes Fenster, das nach ihm
schloss und im selben Lesen kam. Fenster, die zusammen ankommen, liegen im
Lauf und in der CSV also 50ms auseinander, wie die, die einzeln ankommen.

### Der Strommesser des Laufs

Ein Lauf liest von seinem Start bis zu seinem Ende ein Messgerät: das
Messgerät der Servo-Schiene, wie das Panel es beim Start des Laufs nennt
([Link](Link-de.md#der-fenster-ring)).

| | PD mini | der INA3221-Kanal |
| --- | --- | --- |
| Der Lauf liest es, wenn | der INA3221 beim Start des Laufs nicht das Messgerät der Schiene ist oder das Netzteil das Modell des Panels ist | der INA3221 beim Start des Laufs das Messgerät der Schiene ist und das Netzteil der PD mini |
| Ein Messwert | ein Messwert des Netzteils, alle 102 bis 106ms | ein 50-ms-Fenster des Kanals, der das Ziel des Testers überwacht, 20 je Sekunde |
| Strom | der Messwert | das Mittel des Fensters. Die Spitze ist der höchste oder der tiefste 1-ms-Messwert des Fensters, je nachdem, welcher weiter von null liegt |
| Spannung | der Messwert am Ausgang des Netzteils | die Busspannung des Kanals an der Lastseite des Shunts: das Mittel des Fensters in `Ist V`, sein tiefster Messwert in `V min` |
| RUHE und HOLD | die Messwerte, die in der Phase genommen wurden | die Fenster, die ganz in der Phase liegen; eines, das vor ihr begann, gehört zu keiner. Am modellierten Prüfstand der Host-Suite liegen in den 1000ms von RUHE 19 bis 20 Fenster und in 600ms Halten 11 bis 12 |
| BEWEGEN | die Messwerte ab dem Befehl | die Fenster ab dem, das beim Befehl offen ist |
| Stellzeit | bis zum Messwert, der die Ankunft zeigt: um bis zu einen Messwert und etwa 300ms Verzögerung zu lang | bis zum Fenster, das die Ankunft zeigt: um bis zu zwei Fenster und den Poll, der sie liest, zu lang, 145ms |
| Stellzeit max | berichtet, nicht geprüft | berichtet, nicht geprüft |
| Eine Bewegung ist verspätet nach | 3300ms | 3050ms |
| Spannung und Strom des Netzteils | jede Zahl und jede Zeile | nicht verwendet und nicht aufgezeichnet |
| Zustand des Netzteils: antwortet, Ausgang, Abschaltung, zurückgelesener Sollwert, Modus | gelesen | gelesen |

Beim INA3221 ermittelt das Panel die Stellzeit aus den Messfenstern. Die
Bewegungsaufzeichnung des IOmcu, die eine Bewegung in 1ms ab dem
PWM-Frame misst, verwendet der Lauf nicht.

- **Bis zum Ende gehalten.** Ein Lauf am INA3221 endet ABGEBROCHEN, wenn der
  INA3221 aufhört, das Messgerät der Schiene zu sein, mit der Bedingung, die
  ausfiel, als Grund (siehe
  [Was einen Lauf beendet](#was-einen-lauf-beendet)), und wenn ihn 200ms
  lang kein Fenster erreicht (`SERVO_TEST_WIN_STALE_MS`). Er läuft nie mit
  dem PD mini weiter: die beiden Messgeräte stimmen nicht überein. In einem
  aufgezeichneten Lauf eines MS24 war der höchste Messwert des PD mini
  0,390A und der höchste 1-ms-Messwert des INA3221 1,637A. Ein Lauf am PD
  mini verwendet ihn weiter, auch wenn der INA3221 währenddessen als
  Messgerät verfügbar wird.
- **Warum nicht der INA3221.** Ein Lauf am PD mini, bei dem ein INA3221
  unter SETUP > SENSORS bestückt ist, hat die Berichtszeile `INA3221: nicht verwendet: <Grund>`:
  `IOmcu-Firmware älter als 0.16.0`, `der IOmcu hält
  seine Einstellung nicht`, `er antwortet nicht`, `kein Fenster mit Strommesswert in den letzten 200ms`, `er hat sich zurückgesetzt`, `er arbeitet seit weniger
  als 1s` oder `das Netzteil ist vom Panel simuliert`.
- **Strom mit Vorzeichen.** Ein negativer Strom ist ein Messwert.
  Ruhestrom max, Haltestrom max, Blockierschwelle und die Spitze nehmen seinen Betrag,
  CSV und Bericht behalten das Vorzeichen. Ein Lauf, dessen Ruhestrom in
  einer Stufe unter -0,020A liegt (`SERVO_TEST_NEG_IDLE_A`), hat die
  Berichtszeile `Strom in Ruhe negativ: Richtung des Shunts`.
- **Übersteuern.** Der INA3221 misst Shuntspannungen bis 163,8mV:
  1,638A an einem Shunt von 0,1Ω, 3,276A an 0,05Ω. Ein abgeschnittener
  Messwert geht mit dem Wert der Messgrenze in sein Fenster ein. Mittelwert,
  Spitze und Bewertung beruhen weiterhin auf den vom Baustein gelieferten
  Werten. Die CSV-Spalte `clipped` zählt solche Messwerte je Fenster;
  die Berichtszeile `Übersteuert` zählt Fenster mit mindestens einem davon.
  Bei Übersteuerung sind die Stromangaben nur Untergrenzen. Die Anzahl
  abgeschnittener Messwerte entscheidet nicht über das Ergebnis. Ein
  höherer tatsächlicher Strom wird weiterhin als Messgrenze angezeigt.
  Welcher Shunt bestückt ist, bestimmt daher den messbaren Strombereich.
- **Der Spannungsabfall am Shunt.** `Ist V` und `V min` werden hinter dem
  Shunt gemessen. Der Sollwert wird für den Abfall nicht angehoben: am
  Bereichsende fallen am Shunt 0,164V ab, bei jedem Shuntwert, und die
  Berichtszeile `Shunt` sagt das.

### Blockieren und Konstantstrom

| Regel | Bedingung | Wirkung |
| --- | --- | --- |
| Blockierschwelle | ein Messwert nach Einschwingzeit in einer Spannungsstufe, dessen Betrag über Blockierschwelle liegt | NICHT BESTANDEN |
| 1s über Blockierschwelle | Messwerte über Blockierschwelle über 1000ms (`SERVO_TEST_STALL_ABORT_MS`) ohne einen bei oder unter dem Wert, in jeder Phase und im Brown-out-Lauf | der Lauf endet, `1s über Blockierschwelle` |
| 1s Konstantstrom | das Netzteil meldet in jedem Messwert Konstantstrom (CC, constant current), 1000ms (`SERVO_TEST_CC_ABORT_MS`) ab dem ersten | der Lauf endet, `1s im Konstantstrom`, gleich wie Blockierschwelle steht |
| Konstantstrom unter 1s | | nichts endet und nichts fällt durch; die Berichtszeile `Konstantstrom` nennt die Zahl solcher Messwerte und die längste Folge vom ersten bis zum letzten |
| Blockierschwelle bei oder über der Strombegrenzung | beim Start des Laufs | der Lauf startet. Die Karte AUTOMATISCHER TEST und der Bericht sagen `Blockierschwelle 3.00A: muss unter Strombegrenzung 2.00A` |
| Blockierschwelle bei oder über dem Bereich des INA3221 | beim Start des Laufs mit dem INA3221 als Messgerät | der Lauf startet. Die Karte AUTOMATISCHER TEST und der Bericht sagen `Blockierschwelle 2.00A: muss unter INA3221-Bereich 1.638A` |

- Jeder Vergleich eines Stroms mit Ruhestrom max, Haltestrom max und Blockierschwelle
  geschieht in ganzen mA, im Urteil wie im Bericht: ein Messwert von 0,050A
  gegen eine Grenze von 0,05A besteht, 0,051A nicht.
- Am PD mini zählen die 1000ms ab dem ersten Messwert über Blockierschwelle:
  ein Messwert 999ms später lässt den Lauf laufen, einer 1000ms später
  beendet ihn.
- Am INA3221 ist der Messwert das Mittel des Fensters, gleich wie hoch sein
  höchster Messwert ist, und die 1000ms zählen ab dem Beginn des ersten
  Fensters über Blockierschwelle: 20 Fenster in Folge beenden den Lauf.
- Ein Netzteil im Konstantstrom hält seine Strombegrenzung; kein Messwert
  liegt also über einer Blockierschwelle bei oder über dieser Grenze.
  Blockierschwelle steht ab Werk auf 1,50A, unter dem Startstrom des Netzteils
  von 2,00A und unter dem Bereich des INA3221 von 1,638A an seinem
  0,1-Ω-Shunt: mit den Werkswerten tragen die Karte AUTOMATISCHER TEST und der
  Bericht keine der beiden Zeilen `muss unter`. Bei oder über der Grenze
  beendet die Konstantstrom-Regel den Lauf: ein Servo am Anschlag, das die
  Grenze zieht, beendet ihn 1,0 bis 1,1s, nachdem das Netzteil Konstantstrom
  meldet.
- Mit dem INA3221 an seinem 0,1-Ω-Shunt und Blockierschwelle auf 1,65A oder
  höher ist Blockierschwelle unerreichbar. Ein Servo am Anschlag, das weniger
  zieht als die Grenze des Netzteils und mehr als 1,638A, liest sich den
  ganzen Lauf als 1,638A; der Bericht hat dann die Zeile `Übersteuert` und
  die Zeile `muss unter`. Blockierschwelle auf 1,60A oder tiefer oder ein
  Shunt von 0,05Ω legt Blockierschwelle in den Bereich.
- Eine gespeicherte Blockierschwelle bleibt, wie sie gespeichert ist; die
  Werkseinstellung 1,50A gilt für einen Prüfstand ohne gespeicherten Wert.

Nicht gemessen: was der PD mini mit einem Servo am Anschlag meldet
(Konstantstrom oder Überstrom, und ob er selbst abschaltet) und wie lange er
nach einem Einschaltstrom Konstantstrom hält. Im aufgezeichneten Lauf des
MS24 hielt er ihn zweimal 0,43s lang während unauffälliger Bewegungen, bei 0,004
bis 0,342A.

### Der Ausgangsencoder

Ein magnetischer Winkelsensor AS5600 auf der Ausgangswelle des Servos, in SETUP,
SENSORS unter AS5600 eingestellt (Standard AUS) und vom IOmcu gelesen
([Link](Link-de.md), SENSE-Register 26 bis 31), fügt einem Lauf den Winkel des
Horns hinzu. Die aus dem Strom ermittelten Ergebnisse bleiben unverändert. Der
Winkel geht nicht in das Urteil ein und hat keinen Grenzwert. Ist AS5600
ausgeschaltet, verhalten sich Lauf, CSV und Bericht wie ohne den Sensor. Der
IOmcu übernimmt die SENSE-Einstellungen nur bei SERVO und MOTOR AUS. Ein Lauf
nutzt den Winkel erst, wenn der IOmcu AS5600 als eingeschaltet bestätigt hat.
Schaltest du AS5600 bei SERVO oder MOTOR EIN ein, fehlen deshalb die
Winkelspalten, bis die Einstellung nach dem Ausschalten übernommen wurde.

Der Winkel ist der 12-Bit-Zählerstand des Sensors minus der Mitte (AS5600-Mitte
oder SENSOR-MITTE in den OPTIONEN von LIVE und RUDER oder die Zeile NULLPUNKT
auf LIVE, die jeweils den aktuellen Zählerstand nehmen, wenn das Servo in
Neutral steht), in Grad von -180 bis knapp unter 180. Der
Sensor zählt in der Richtung hoch, auf die sein DIR-Pin gelegt ist; der Test
nimmt an, dass der Winkel mit der Pulsbreite steigt, eine DIR-Beschaltung in
die andere Richtung zeigt sich also als Winkelfehler vom Doppelten des Wegs.
Die Sollwinkel entsprechen der Anzeige: -90 Grad bei PULS MIN, +90 bei
PULS MAX, mit UMKEHREN und TRIMMUNG. Bei UMKEHREN an wird der gemessene Winkel
genauso negiert, auf der Seite, im Bericht und in der CSV; ein Horn an der angeforderten Endstellung zeigt dann keinen Fehler. Ein Servo, das über diese Spanne weniger als
90 Grad dreht, zeigt den Unterschied als Winkelfehler.

Der Zählerstand springt von 4095 auf 0. Jeder Winkel beschreibt deshalb
eine Position auf einer Umdrehung. Differenzen und Mittelwerte werden
auf dem Kreis berechnet; der Übergang über null wird dabei berücksichtigt. Der Abstand einer Bewegung von ihrem Start wird auf dem kürzeren
Weg genommen, 0 bis 180 Grad: zwei Positionen 1 Schritt beiderseits der halben Umdrehung von
der Mitte liegen 0,18 Grad auseinander, nicht 359,8. Die Endwinkel einer Stufe
an einem Ende werden als Abstände vom ersten von ihnen gemittelt, und der
Mittelwert wird auf den Kreis zurückgelegt; Enden bei +179,9 und -179,9 Grad
ergeben also 180 (angezeigt als -180.00), nicht 0. Auch der Winkelfehler wird
auf -180 bis +180 Grad gefaltet.

Der Sensor unterscheidet nur eine Umdrehung, und das begrenzt, was für ein
Servo berichtet wird, das mehr als 180 Grad dreht:

| Fall | Berichtet |
| --- | --- |
| die Enden mehr als 180 Grad auseinander, jedes innerhalb von 180 Grad um die Mitte (-100 und +100) | beide Endwinkel und beide Fehler, wie sie sind; die beiden Enden werden nie voneinander subtrahiert |
| ein Ende mehr als 180 Grad von der Mitte (+200) | der Endwinkel um 360 Grad versetzt (-160); der Winkelfehler stimmt, solange der befohlene Winkel dieselbe Position nennt (+200), weil er gefaltet wird |
| eine Bewegung, die innerhalb von 2,0 Grad um eine ganze Umdrehung von ihrem Start endet | unbewegt |
| die Richtung einer Bewegung und die Umdrehungen eines Windenservos | nicht beurteilt, nicht gezählt |

Für jede Bewegung, vom Befehl bis zum nächsten Befehl (Konstanten in
`servo_test.h`):

| Begriff | Regel |
| --- | --- |
| bewegt | der Winkel verlässt `SERVO_TEST_ENC_MOVED_DEG`, 2,0 Grad, um den Winkel vor dem Befehl, auf dem kürzeren Weg; dieser Messwert muss jünger sein als `SERVO_TEST_ENC_STALE_MS`, 500ms, sonst wird die Bewegung nicht beurteilt |
| beruhigt | nach der Bewegung ein Messwert, dessen Ruhezeit mindestens `SERVO_TEST_ENC_HOLD_MS`, 100ms, beträgt und deren Ruhe nach dem Befehl begann. Der Winkel ist dann so lange innerhalb von `SERVO_TEST_ENC_TOL_COUNTS`, 12 Schritten oder 1,05 Grad, eines Ankers geblieben |
| Stellzeit (Winkel) | der Beginn dieser Ruhe minus der Befehl: der Moment, in dem der Winkel in die Toleranz um seinen Endwert kam |
| Endwinkel | der Winkel beim letzten Messwert vor dem nächsten Befehl, bei einer beruhigten Bewegung |
| Winkelfehler | der mittlere Endwinkel an einem Ende, auf dem Kreis ab dem ersten Endwinkel der Stufe dort gemittelt, minus der befohlene Winkel dieses Endes, auf -180 bis +180 Grad gefaltet |
| unbewegt | der Winkel verließ die 2,0 Grad nie |
| spät | er bewegte sich und war vor dem nächsten Befehl keine 100ms ruhig |

Die Toleranz ist `SENSE_ENC_STILL_TOL` des IOmcu; `test_as5600` hält
beide gleich. Der IOmcu ermittelt die Ruhezeit mit seinem Messintervall von 2ms,
die Stellzeit hängt also nicht davon ab, wie oft das Panel die Page liest (alle
40ms). Sie beginnt beim Befehl, wie der Test ihn ausgibt, und enthält den
Weg des Befehls zum Pin: die Render-Schleife, den Control-Task, den Link und
den nächsten PWM-Frame, bis zu einem Poll-Intervall und einem Frame, nicht
gemessen. Sie endet, sobald der Winkel höchstens 1,05 Grad vom Endwert abweicht.
Der Arm kann sich während des verbleibenden Wegs noch bewegen: bei einem Servo mit 0,09 Grad je Mikrosekunde und 1,2µs je
Millisekunde etwa 10ms. Berichtet werden nur gezählte Bewegungen; die
Bewegungen, die das Horn zuerst an jedes Ende stellen, nicht. Eine Bewegung
fällt aus den Zählungen des Winkels heraus, weder unbewegt noch spät, wenn der
Winkel eine Lücke hat, während sie offen ist, und sie sich noch nicht beruhigt
hatte (ein als ungültig markierter Messwert oder einer, der auf Messwerte
folgt, die nach einem Stillstand der Anzeige von 320ms oder mehr auf dem Weg
zum Bildschirm verloren gingen, löscht den Winkelverlauf), wenn
sie keinen Startwinkel hat und wenn der Lauf aus einem anderen Grund als dem
Abschluss endet (STOP, Ausschalten, Linkverlust, Versorgungsfehler, Blockade),
bevor sie sich beruhigt hat: ihr Fenster wurde abgeschnitten, und die
Ergebnisse aus dem Strom zählen so eine Bewegung auch nicht. Eine Bewegung,
die sich vor der Lücke oder dem Abbruch beruhigt hatte, behält ihr Ergebnis.

Der Winkel ist nur ein Messwert, solange der Sensor seinen Magneten erkennt
(STATUS MD, [Link](Link-de.md)). Meldet er keinen, ist sein Zählerstand keine
Position. Das Panel verwendet ihn nicht als Winkel. Der Lauf erhält
einen ungültigen Messwert mit Begründung, die Winkelspalte der CSV bleibt
leer und eine noch nicht abgeschlossene Bewegung ohne bestätigte Ruhe
wird wie oben aus der Auswertung ausgeschlossen. Der Bericht hat
dann die Zeile `Kein Magnet: AS5600 meldete N-mal keinen Magneten. ...`; N zählt, wie
oft der Sensor im Lauf aus einem anderen Zustand zu "kein Magnet" wechselte,
ein in diesem Zustand gestarteter Lauf eingeschlossen. Ein als zu schwach oder
zu stark gemeldeter Magnet (ML, MH) bei gesetztem MD lässt den Winkel in
Gebrauch: das Datenblatt nennt keine Wirkung auf den Winkel und spezifiziert
sein Rauschen nur für 30 bis 90mT. Der Bericht zählt diese Messwerte: `Feld:
N Messwert(e) bei zu schwachem Magnetfeld, M bei zu starkem. ...`. Keine der
beiden Zeilen steht im Bericht, wenn ihre Zahlen 0 sind.

Der Bericht bekommt eine Kopfzeile (`Encoder:`), eine Tabelle je Stufe (den
mittleren Endwinkel und seinen Fehler an jedem Ende, die mittlere und die
längste Stellzeit, die gezählten, unbewegten und späten Bewegungen) und die
befohlenen Winkel mit den Regeln oben. Die Tabelle des Stroms und seine Spalte
`Stell.` bleiben, die beiden Zeiten stehen also nebeneinander: am PD mini ist
die aus dem Strom eine Obergrenze und hinkt dem Horn um etwa 0,3s nach, die aus dem Winkel
nicht. Die CSV bekommt drei Spalten, `angle (deg)` in jeder Zeile, deren
Winkelmesswert jünger als 500ms ist, `travel angle (ms)` in der ersten
Zeile, die zur Zeit des Messwerts, der die Beruhigung fand, oder danach
genommen wurde, und `angle gap (ms)` in der ersten Zeile zur Zeit des
Messwerts, der eine Lücke des nicht antwortenden Bausteins beendete, oder
danach. Jede Zeile nimmt den neuesten Winkelmesswert, der zur Zeit der
Zeile oder davor genommen wurde, aus den letzten 16 Messwerten (etwa 640ms);
die Reihenfolge, in der das Panel Messwerte und Zeilen abarbeitet, schiebt
also keinen Winkel in die falsche Zeile. Der Bericht vermerkt, dass das Totband nicht
gemessen wird: es braucht Schritte, die kleiner sind als die Bewegungen von
Ende zu Ende, und der Test macht keine. Die Zeile GEMESSEN der Seite SERVO
zeigt den aktuellen Winkel, solange AS5600 an ist. Fällt der Link aus, wird
der Messwert gelöscht: die Zeile zeigt Striche, und SENSOR-MITTE setzt nichts,
bis mit dem Link wieder ein Messwert eintrifft. Dasselbe gilt, solange der
Sensor keinen Magneten meldet.

Bleibt die Antwort eines seit Laufbeginn verwendeten AS5600 aus, beginnt
eine Messlücke des Encoders. Motor- und ESC-Läufe mit hohem Strom stören den
gemeinsamen I2C-Bus, und ein Baustein, der während eines Laufs an den Bus
gesteckt wird, lässt einen anderen daran kurz ausfallen; kein Schutzmechanismus hängt vom Winkel ab, deshalb toleriert der Lauf
eine solche Lücke (Konstanten in
`servo_gap.h`):

| Lücke | Lauf |
| --- | --- |
| bis 300ms (`SERVO_GAP_MAX_MS`), Beginn 10.000ms (`SERVO_GAP_EVERY_MS`) oder mehr nach dem Beginn der Lücke davor | geht weiter: die Winkelspalte der CSV ist darin leer, eine Bewegung, die über die Lücke offen und nicht beruhigt war, fällt wie oben heraus, ab dem nächsten Messwert zählen die Winkel wieder |
| länger als 300ms | endet im ersten Durchlauf nach 300ms, oder mit dem Messwert, der eine Lücke von 301ms beendet: `AS5600 antwortet nicht` |
| Beginn weniger als 10.000ms nach dem Beginn der Lücke davor, 9999ms eingeschlossen | endet mit ihrem Beginn: `AS5600 2x in 10s ausgefallen` |

Beide Abbruchgründe gelten als Fehler: Der Ausgang und SERVO werden
ausgeschaltet. Eine Lücke beginnt mit der Abfrage der Control-Task, die den
Baustein nicht antwortend findet (das SENSE-Lesen alle 40ms), und endet mit dem
ersten Lesen eines antwortenden Bausteins, mit Winkel oder mit "kein Magnet".
Ein Lauf, der startet, während der Baustein nicht antwortet, läuft [ohne
Winkel](#eine-stumme-winkelquelle) und hat keine Lücken. Ein Messwert ohne
Magnet ist keine Lücke: der Baustein antwortet. Eine übergelaufene Warteschlange
zum Bildschirm (oben) ist auch keine: am IOmcu fehlte kein Lesen des Bausteins.
Der Bericht hat die Zeile `AS5600-Aussetzer: N, längster Mms. ...`, wenn N
größer als 0 ist, und die Spalte `angle gap (ms)` der CSV die Länge jeder Lücke,
durch die der Lauf fuhr. Ein Lauf ohne AS5600 in Gebrauch hat keine Lücken. Das
Band sagt
`Der AS5600 antwortet nicht unter 0x36. Prüfe die Kabel oder schalte ihn auf SENSORS aus.`,
wenn der Baustein verstummt, und nimmt die Zeile mit dem ersten Lesen zurück,
das ihn antwortend findet: ein Baustein, den seine Kontakte beim Einstecken noch
einmal verlieren, hinterlässt kein "antwortet nicht" über einem Encoder, der
antwortet.

Diese Toleranzzeit gilt nur für die Winkelmessung. Ein Messwert, von dem ein Schutz abhängt,
beendet einen Lauf bei seinem ersten Ausfall: die Fenster des INA3221
speisen den Stopp von Blockierschwelle ([Was einen Lauf
beendet](#was-einen-lauf-beendet)), die Messwerte des Netzteils seine
Abschaltungen. Ein INA3221, der verstummt, während eine Lücke des AS5600
offen ist, beendet den Lauf sofort mit dem Grund des INA3221.

#### Eine stumme Winkelquelle

LIMIT RUN und der Servotest starten auch, wenn die Winkelquelle, der AS5600,
die IMU oder das Winkelmodul, eingeschaltet ist und nicht antwortet. Der Lauf
misst dann keine Winkel, wie bei ausgeschalteter Quelle: keine Winkelspalten,
keine Lücken. Das gilt bis zum Ende des Laufs, auch wenn die Quelle zu
antworten beginnt. Die Zeile WINKEL der Karte BEREIT ist vorher gelb, `AS5600
KEIN MESSWERT`. Die Karte zeigt während des Laufs und danach `AS5600 ANTWORTET
NICHT: OHNE WINKEL GESTARTET`, der Bericht `Winkelquelle:    AS5600 antwortet
nicht, ohne Winkel gestartet`. Nach einem solchen Lauf hat die Karte
AUTOMATISCHER TEST keine Zeile für den Hinweis auf eine Blockierschwelle, die
kein Messwert übersteigen kann: Der Bericht nennt sie. Eine Serie von MODELL
prüft die Quelle beim Start jedes Servos neu ([Modelle](Planes-de.md#die-dateien)).

RUDER AUTO braucht den Winkel: Seine Zeile WINKEL ist rot, solange die Quelle
schweigt, und das Halten wird abgelehnt.

#### Winkelquelle

WINKELQUELLE legt fest, woher Servotest, LIMIT RUN und
SERVO-Aufzeichnung den Hornwinkel beziehen: `AS5600` als Vorgabe, `IMU`
oder `NODE`. Bei `IMU` wird die gewählte IMU-Achse mit dem IMU-Vorzeichen
verwendet, bezogen auf den NULLPUNKT, den SETUP > WIRELESS > IMU oder die Zeile
NULLPUNKT auf LIVE setzt. Bei `NODE` ist es die Modul-Achse des
Winkelmoduls, X oder Y, mit dem Modul-Vorzeichen, bezogen auf den
NULLPUNKT, den SETUP > WIRELESS > WINKELMODUL oder die Zeile NULLPUNKT auf
LIVE setzt ([Das Winkelmodul als Winkelquelle](#das-winkelmodul-als-winkelquelle)). Die
Einstellung ist die zweite Zeile unter SETUP > WIRELESS > IMU, auch bei
ausgeschalteter IMU gezeigt, und steht in der Liste WINKELQUELLE.

Die Liste WINKELQUELLE öffnet sich über der linken Spalte, von der Zeile WINKEL
der Karte BEREIT auf RUDER, RUDER AUTO, TEST und LIMIT RUN und von der Zeile
WINKELQUELLE der OPTIONEN von RUDER und RUDER AUTO, nur bei SERVO und MOTOR AUS:
SERVO oder MOTOR EIN, ein angefordertes Einschalten, ein Lauf oder ein
gehaltener Druck verweigern sie, und ein Einschalten schließt sie. Der Code ist
`shared/ui/servo_run/servo_angle_pick.c`. Ihre Einträge, von oben, höchstens 10:

| Eintrag | Was ein Tippen tut |
| --- | --- |
| `AS5600` | WINKELQUELLE AS5600, gespeichert; die Liste schließt |
| `AS5600: AUS IN SETUP` (verweigert, gelb) | öffnet SETUP > SENSORS am AS5600; das Home-Tag dort kehrt zurück |
| der gebundene Sensor, `HC-06 00:0C:BF:08:19:29 P`, wenn die letzte Suche ihn nicht listete | IMU EIN, falls aus, WINKELQUELLE IMU, gespeichert; die Liste schließt |
| jeder Sensor der letzten Suche, `HC-06 00:0C:BF:08:19:29 P -50dBm`: der Name (`OHNE NAMEN` ohne einen) auf 18 Zeichen gekürzt, die ganze Adresse, ihr Typ (`P` öffentlich, `R` zufällig), die RSSI (Empfangsfeldstärke) | bindet ihn, wenn er nicht der gebundene ist, IMU EIN, falls aus, WINKELQUELLE IMU, gespeichert; die Liste schließt. Solange keine Bindung angenommen wird (kein Sync mit dem C6, die Kalibrierung läuft, die IMU ist aus), ist jeder Sensor außer dem gebundenen verweigert: ein Tippen nennt den Grund im Alarmband und ändert nichts |
| `KEINE IMU GEFUNDEN` (verweigert) nach einer Suche ohne Fund, oder `SUCHE FEHLGESCHLAGEN: n` | nennt `KEIN SENSOR: SCHALTE IHN EIN, SCHLIESSE DIE HANDY-APP` oder den Code im Alarmband |
| `KEINE ANDERE IMU GEFUNDEN` (verweigert) nach einer Suche ohne Fund, während der gebundene Sensor verbunden ist: ein verbundener Sensor sendet keine Advertisements, seine Zeile bleibt darüber | nennt `KEIN ANDERER SENSOR: SCHALTE DEN ANDEREN EIN` im Alarmband |
| `IMU SUCHEN` | IMU EIN, falls aus, gespeichert; die Suche startet, sobald Bluetooth LE läuft. Die Liste bleibt offen: der Eintrag zeigt `BLUETOOTH STARTET`, solange der Start läuft, `SUCHE: 10s`, solange die Suche läuft, danach stehen die gefundenen Sensoren oder `KEINE IMU GEFUNDEN` in der Liste. Ohne Sync mit dem C6 ist der Eintrag als `KEIN BLUETOOTH AM C6` verweigert, bei ausgefallenem C6 als `C6 AUSGEFALLEN: NEUSTART` |
| das gebundene Winkelmodul, `RUDDER L`, wenn die letzte Modulsuche es nicht listete (nur bei WINKELMODUL EIN) | WINKELQUELLE NODE, gespeichert; die Liste schließt |
| jedes Winkelmodul der letzten Suche, `rcbench-ang-3A10 -52dBm`: der Name (ohne einen die Adresse) auf 20 Zeichen gekürzt und die RSSI; höchstens 3, das gebundene zuerst, wo immer die Suche es listet (nur bei WINKELMODUL EIN) | bindet es, wenn es nicht das gebundene ist, WINKELQUELLE NODE, gespeichert; die Liste schließt. Solange eine Modulsuche läuft, ist jedes Modul außer dem gebundenen verweigert: ein Tippen nennt `SUCHE LÄUFT: DAS MODUL NACH DEM ENDE WÄHLEN` |
| `KEIN MODUL GEFUNDEN` (verweigert) nach einer Modulsuche ohne Fund (nur bei WINKELMODUL EIN) | nennt sich selbst im Alarmband |
| `MODUL SUCHEN` (nur bei WINKELMODUL EIN) | startet eine Modulsuche von 10s, die Suche von SETUP > WIRELESS > WINKELMODUL > SUCHEN; die Liste bleibt offen, der Eintrag zeigt `SUCHE: 10s`. Während Bluetooth LE startet, ohne Sync mit dem C6 und bei ausgefallenem C6 ist er mit diesem Zustand verweigert |

Der gültige Eintrag steht in der Akzentfarbe: der AS5600, bei WINKELQUELLE
IMU der gebundene Sensor, bei WINKELQUELLE NODE das gebundene
Winkelmodul. Bei WINKELMODUL EIN folgen die Moduleinträge auf `IMU
SUCHEN` (`shared/ui/servo_run/servo_angle_node.c`), und die Sensoren der IMU geben
ihnen Plätze ab: mit 8 gefundenen Sensoren und 8 Modul sind die 10
Einträge `AS5600`, 4 Sensoren, `IMU SUCHEN`, 3 Module und `MODUL
SUCHEN`. Ein gebundener Sensor, den die Kürzung fallen ließe, nimmt
den letzten Sensorplatz; das gebundene Modul steht unter den Modulen
zuerst. Bei WINKELMODUL AUS hält die Liste keinen Moduleintrag; SETUP >
WIRELESS > WINKELMODUL schaltet ihn ein. Öffnet sich die Liste bei eingeschalteter IMU,
ohne gebundenen Sensor, ohne Suche seit dem Start und ohne Fehler, startet
sofort eine Suche. Die Liste folgt dem Zustand der IMU in jedem Bild,
solange kein Finger auf ihr liegt; eine Wahl bindet den Sensor der
Adresse und des Adresstyps (öffentlich oder zufällig), aus denen ihr
Eintrag gebaut wurde. Mit 8 gefundenen Sensoren hält die Liste
`AS5600`, die 8 und `IMU SUCHEN` in zwei Spalten zu 5; ein gebundener
Sensor, den die Suche nicht listete, nimmt den Platz des achten ein. Zwei
Sensoren, deren Adressen gleich enden, sind unterscheidbar: jeder
Sensoreintrag nennt die ganze Adresse und ihren Typ. Eine Spalte, bis zu
5 Einträge, zeigt einen Eintrag in einer Zeile mit Zeichen von 10 x 20;
in zwei Spalten zu je 295px nimmt ein Sensoreintrag zwei Zeilen, Name und
RSSI in 10 x 20 über der Adresse und ihrem Typ in 8 x 16.

Eine Suche bei verbundenem Sensor behält die Verbindung
([Die Bluetooth-IMU](IMU-de.md#suchen-und-binden)).

Der IMU-Winkel wird in Zählerstände des AS5600 umgerechnet. Dadurch
gelten die oben beschriebenen Regeln auch für diese Quelle:

```
count = round(angle x 4096 / 360) mod 4096     center count 0
```

Ein Zählschritt entspricht 0,088°. Der Servotest beurteilt und meldet den
Winkel der IMU in dieser Schrittweite. Der Messwert trägt zudem die Grad
der IMU, wie sie kommen: GEMESSEN, RUDER, AUTO, die Winkelzeilen des LIMIT
RUN und das SERVO-Laufprotokoll nehmen diese, und die Bildschirme zeigen
sie auf 0,01°. Der Winkel der IMU durchläuft zuerst ihren IMU-Filter
([Die Bluetooth-IMU](IMU-de.md#der-filter)). Die angegebene Sensorauflösung beträgt 0,05 bis
0,2° auf X und Y sowie 1° auf Z. Z benötigt das Magnetometer; dies ist
am Prüfstand nicht gemessen. AS5600-Mitte gilt nicht für die IMU,
und SENSOR-MITTE übernimmt keinen Zählerstand von ihr. Die Zeile
NULLPUNKT auf LIVE folgt der Quelle: SENSOR-MITTE aus dem Zählerstand des
AS5600, bei WINKELQUELLE IMU der eigene NULLPUNKT der IMU
([Bildschirme](Screens-bench-de.md#servo)).

| | AS5600 | IMU | NODE |
| --- | --- | --- | --- |
| ein Lauf liest Winkel, wenn | AS5600 an ist, der IOmcu es an hält und das letzte Lesen beim Start einen Winkel hatte oder keinen Magneten meldete | beim Start ein Messwert unter 300ms Alter angezeigt wird | wie bei der IMU |
| Ruhezeit | die des IOmcu, 12 Zählschritte (1,05°) | die eigene der IMU, nur die der Einstellung IMU-Achse (`IMU_STILL_DEG`, 0,5°, `imu.h`); die anderen Achsen dürfen sich bewegen | derselbe Code, nur die der Modul-Achse |
| Lücke | antwortet nicht | 300ms kein Messwert (`IMU_STALE_MS`) | 300ms kein Frame |
| Bericht, `Encoder:` | `AS5600 an der Welle des Servohorns, Mittenwert N` | `IMU X+, in AS5600-Zählschritten (0.088° je Schritt)` | `NODE X+, in AS5600-Zählschritten (0.088° je Schritt)` |

Für Lücken der IMU und des Moduls gilt dieselbe Toleranz wie für den
AS5600: höchstens 300ms, wobei der Beginn der vorherigen Lücke mindestens
10s zurückliegen muss. Längere oder häufigere Lücken beenden den Lauf.
Beide Berichte tragen die Zeile `Winkelquelle:    AS5600`,
`Winkelquelle:    IMU X+` oder `Winkelquelle:    NODE X+`. Der Bericht von
LIMIT RUN nennt die Quelle in der Winkelzeile jeder Endlage. Die CSV des
Servotests hat die Spalte `angle source` zuletzt, nach den Spalten des
Messgeräts, mit `AS5600`, `IMU X+` oder `NODE X+` in jeder Zeile; eine
Datei ohne die Spalte liest LOGS nach denselben Spaltennamen, und
VERGLEICHEN in LOGS nennt `NODE X+` gegen `IMU X+` eine andere
Winkelquelle. `angle (deg)` der SERVO-Aufzeichnung enthält den Winkel
dieser Quelle, wie er unter GEMESSEN angezeigt wird.

Ein Lauf mit der IMU, der an einer Lücke endet, nennt im Abbruchgrund die
IMU, auf der Karte und im Bericht: `IMU antwortet nicht` für eine Lücke über
300ms, `IMU 2x in 10s ausgefallen` für eine zweite Lücke innerhalb von 10s.
Ein Lauf mit dem Winkelmodul nennt das Modul: `NODE antwortet nicht` und
`NODE 2x in 10s ausgefallen`. Die Lückenzeile seines Berichts lautet
`NODE-Lücken: N, längste Mms. ...`.

#### Das Winkelmodul als Winkelquelle

WINKELQUELLE `NODE` liest das Winkelmodul, ein Waveshare
ESP32-S3-Touch-LCD-1.85 oder ESP32-S3-Touch-LCD-1.69 in der Rolle ANGLE, gebunden unter SETUP > WIRELESS > WINKELMODUL
([Sensormodul](Nodes-angle-de.md)). Das Modul sendet die
Winkel um seine X- und Y-Achse alle 20ms; Gieren sendet es nicht. Das
Panel gibt jeden Frame in ein eigenes IMU-Modell des Moduls
(`shared/bench/imu.c` über `imu_feed_angles()`, der Winkel um X als Rollen,
um Y als Nicken, Gieren 0.0). Filter, Ruhezeit, Rate und die 300ms
Veraltungszeit sind so derselbe Code wie für die Winkel der BWT901CL, mit
den Einstellungen des Moduls (`shared/ui/wireless/ang_node.c`,
`firmware/panel/main/panel_ang.c`). Ein Lauf liest Modul-Achse mit
Modul-Vorzeichen dieses Modells, in den AS5600-Zählschritten oben, und
die Bildschirme zeigen seinen Winkel auf 0,01°.

| Einstellung | Schlüssel | Bereich | Schritt | Vorgabe |
| --- | --- | --- | --- | --- |
| Modul-Achse | `nod_axis` | X, Y | | X |
| Modul-Vorzeichen | `nod_sign` | +, - | | + |
| Modul-Filter | `nod_filter` | 1 bis 50 Frames | 1 | 1 |
| Modul-Einschwingzeit | `nod_settle_s` | 0,5 bis 10,0s | 0,5s | 0,5s |
| Modul-Genauigkeit | `nod_prec` | 0,05 bis 1,00° | 0,05° | 0,10° |

Sie sind die letzten Zeilen unter SETUP > WIRELESS > WINKELMODUL.
Modul-Achse gilt nur am Panel: Der eigene Bildschirm des Moduls folgt der
MODULACHSE, die am Modul eingestellt ist ([Die zwei Einstellungen der
Achse](Nodes-angle-de.md#die-zwei-einstellungen-der-achse)).
Modul-Filter ist der Tiefpass des IMU-Filters auf den Winkeln des
Moduls; RUDER AUTO rechnet sein längstes Einschwingen zur Wartezeit
einer Messung, wie das des IMU-Filters. Modul-Einschwingzeit und
Modul-Genauigkeit sind die Einschwingregel von RUDER AUTO am Modul
(unten): 0,5s als Vorgabe, gegen 3,0s der IMU, weil der
Beschleunigungssensor des Moduls kein Kriechen eines Fusionsfilters zeigt
([Sensormodul](Nodes-angle-de.md)).

Der Nullpunkt des Moduls gehört dem Panel: NULLPUNKT unter SETUP >
WIRELESS > WINKELMODUL oder die Zeile NULLPUNKT auf LIVE mit WINKELQUELLE
NODE nimmt die Winkel des Moduls in diesem Frame als 0° und schreibt
`RCNODE_OP_ZERO`, damit der Bildschirm des Moduls im selben Moment 0.0°
zeigt. Er wird nie gespeichert: Er gilt bis zum Neustart, NULLPUNKT
LÖSCHEN, dem Lösen der Bindung oder Winkelmodul AUS. Ein neuer
Nullpunkt, eine andere Modul-Achse oder ein anderes Modul-Vorzeichen
verwirft Nullpunkt und MAX von RUDER wie bei der IMU, ebenso ein anderes
gebundenes Modul, das Lösen der Bindung und WINKELMODUL AUS, ob der
eigene Nullpunkt des Moduls gesetzt ist oder nicht. Solange das Modul
das Scharnier der Modul-Achse als zu steil meldet (Schwerkraft unter
0,50g auf dieser Achse), lesen die Läufe keinen Winkel von ihm, wie auch
WINKELMODUL in SETUP keinen zeigt. Der erste Frame mit wieder flacher
Achse setzt den Modul-Filter neu, sodass kein Winkel der steilen Strecke
einen Lauf erreicht. Die Verbindung des
Moduls ist nicht authentifiziert, wie die der IMU ([Signaturen der Releases](ReleaseSignatures-de.md)).

Die BEREIT-Zeilen WINKEL zeigen bei WINKELQUELLE NODE den Zustand des Moduls,
den ersten, der zutrifft (`shared/ui/servo_run/servo_angle_node.c`). Rot
verweigert SERVO EIN + START; gelb verweigert nichts. RUDER hat kein SERVO EIN +
START und fährt ohne Winkel, seine Zeile ist deshalb höchstens gelb, ein
Dreieck.

| Zustand, Kurzform | RUDER AUTO | TEST, LIMIT RUN | RUDER |
| --- | --- | --- | --- |
| `MODUL GETRENNT`: WINKELMODUL AUS, kein Modul gebunden oder seine Verbindung nicht aufgebaut | rot | gelb | gelb |
| `SCHARNIER ZU STEIL`: das Flag des Moduls für die Modul-Achse, Schwerkraft unter 0,50g auf dieser Achse | rot | rot | gelb |
| `MODUL UNKALIBRIERT`: das Flag des Moduls, ein Versatz bis 100mg | rot | gelb | gelb |
| `MODUL WÄRMT AUF`: das Flag des Moduls, sein Winkel driftet noch; der NULLPUNKT von LIVE und von SETUP wird mit denselben Worten abgelehnt | gelb | gelb | gelb |
| `MODULAKKU NIEDRIG`: die Zelle des Moduls niedrig | gelb | gelb | gelb |

Das Steil-Flag der anderen Achse zählt nicht. RUDER AUTO auf dem Schirm SERVO
liest die Achse, die Modul-Achse nennt; nur eine Serie eines Modells liest den
Winkel um die Scharnierlinie ([Modelle](Planes-de.md#wie-das-modul-sitzt)). Ein laufender Lauf behält
seine Zeile, wie er gestartet ist; seine Lücken und Ausfälle beenden ihn,
wie die Abbruchtabelle sie nennt.

### Was einen Lauf beendet

Jeder Abbruch schaltet den Ausgang aus und schreibt trotzdem einen
Bericht mit ABGEBROCHEN und dem Grund. Jedes Ende schaltet SERVO aus. Der
Grund steht auch in der zweiten Zeile des Ergebniskastens auf LIVE und in
der letzten Zeile der Karte AUTOMATISCHER TEST (`ZULETZT: ABGEBROCHEN -
STOP`), die dann den Grund statt der Dateien nennt.

`STOP` ist ein gedrückter STOP. Hat ein Fehler des Prüfstands den Lauf
beendet, nennen Bericht, Karte und CSV ihn mit seinem Ort, `ERROR LIMIT` oder
`ERROR DIAL`, in den Wörtern der Spalte `event` der Auto-Aufzeichnungen
([Ereignisse](Screens-bench-de.md#ereignisse-in-einer-laufdatei)); `ERROR` allein
ist ein Fehler ohne genannten Ort. Das gilt ebenso für LIMIT RUN und
RUDER AUTO. Es zählt der erste STOP oder Fehler seit dem Start des Laufs. Eine
nach einem Fehler gescheiterte Session des Programmers nennt diesen Fehler. Eine
Ursache, die der Lauf selbst fand, ein abgeschaltetes Netzteil oder ein
stummes Messgerät, behält ihre eigenen Wörter. Die Kennzahl des Grundes
([Kennzahlen](#kennzahlen-der-gründe)) bleibt die dessen, was der Lauf sah,
102 bei verlorenem Link. Firmware 0.24.0 und älter nennt keinen Ort.

Diese Enden sind Fehler: ein Netzteil, das nicht antwortet oder abgeschaltet
hat, kein neuer Messwert, ein Ausgang, der nicht anging, ein nicht bestätigter
Sollwert, eine Stufe über der Grenze, Blockierschwelle, Konstantstrom, jeder
Grund des INA3221 und beide Gründe jeder Winkelquelle, des AS5600, der IMU und
des Moduls ([Sicherheit, Fehler](Safety-de.md#fehler)). Ausgeschaltet wird auch
durch STOP, das Verlassen der Seite, das Berühren der Bedienelemente, das Ändern
der Einstellungen, NETZTEIL AUS und verlorene Touch-Ereignisse. Eine vom Lauf
angeforderte, aber vom Panel noch nicht gesendete Stufe, wenn SERVO
ausgeschaltet wird oder der Prüfstand stoppt, wird nicht gesendet. Nach dem Lauf
bleiben die Hornanzeige und SOLL-PULSBREITE auf der zuletzt vom Lauf
angeforderten Stellung. Nach dem Lauf werden die vorherigen Sollwerte von SUPPLY
wiederhergestellt, unabhängig von der geöffneten Seite. Das geschieht erst, wenn
der Ausschaltbefehl des Laufs gesendet wurde, eine spätere Messung den Ausgang
als ausgeschaltet bestätigt, kein Einschaltbefehl unterwegs ist und NETZTEIL EIN
weder auf SERVO noch auf SUPPLY gehalten wird. Sollwerte, die du nach dem Lauf
geändert hast, bleiben erhalten.

| Grund im Bericht | Ursache |
| --- | --- |
| `STOP` | STOP in der Leiste |
| `SERVO ausgeschaltet` | SERVO AUS oder alles andere, was SERVO ausgeschaltet hat |
| `Verbindung verloren` | die Verbindung zum IOmcu ging während des Laufs verloren |
| `Seite SERVO verlassen` | eine andere Seite wurde geöffnet |
| `vom Bediener gestoppt` | TEST BEENDEN, ein Finger auf der Skala, ZENTRIEREN, SWEEP, FREIGEBEN, ein Tippen auf einen Sollwert, ein Programmierer, geöffnet aus dem Hub |
| `Servo-Optionen geändert` | Typ, Pulsrate, Pulse, Trimmung, Weg, Umkehrung oder TEMPO geändert |
| `Touch-Ereignisse verloren` | zwischen zwei Frames gingen Ereignisse verloren |
| `Netzteil antwortet nicht` | ein Messwert als nicht antwortend markiert |
| `Netzteil abgeschaltet` | der Ausgang ging durch eine Abschaltschwelle aus |
| `Netzteilausgang abgeschaltet` | der Ausgang ging anders aus, NETZTEIL AUS eingeschlossen |
| `seit 1.5s kein Messwert` | `SERVO_TEST_STALE_MS` |
| `Netzteilausgang blieb aus` | 3000ms nach dem ON nicht an |
| `Sollwert 3s nicht bestätigt` | das Netzteil hat die Spannung einer Stufe nicht übernommen |
| `Stufe über Spannungsgrenze` | eine Stufe über der geltenden Grenze: SPANNUNG MAX oder die Eingangsspannung des PD mini abzüglich 0,7V |
| `1s über Blockierschwelle` | `SERVO_TEST_STALL_ABORT_MS` |
| `1s im Konstantstrom` | das Netzteil meldete `SERVO_TEST_CC_ABORT_MS` lang Konstantstrom |
| `0.2s kein INA3221-Fenster` | ein Lauf am INA3221: `SERVO_TEST_WIN_STALE_MS` ohne ein Fenster mit Strom und Spannung. Ein Durchlauf 199ms nach dem letzten Fenster lässt den Lauf laufen, einer bei 200ms beendet ihn |
| `INA3221 setzte sich zurück` | ein Lauf am INA3221: der Reset-Zähler des Bausteins hat sich geändert |
| `INA3221 antwortet nicht` | ein Lauf am INA3221: kein Lesen von SENSE in 200ms zeigt den Baustein online und erkannt an einem Bus, der nicht hängt |
| `INA3221-Fenster ohne Stromwert` | ein Lauf am INA3221: das neueste Fenster enthält keine Strommesswerte, oder seine Nummer steht seit 200ms |
| `INA3221-Einstellung fehlt` | ein Lauf am INA3221: der IOmcu hört auf, die Einstellung zu halten, oder SETUP hat den INA3221 aus |
| `INA3221 misst nicht mehr` | ein Lauf am INA3221: das Messgerät wechselte, und das Panel nannte die Bedingung nicht |
| `AS5600 antwortet nicht` | ein Lauf mit AS5600 in Gebrauch: der Baustein antwortet länger als `SERVO_GAP_MAX_MS`, 300ms, nicht ([Der Ausgangsencoder](#der-ausgangsencoder)) |
| `AS5600 2x in 10s ausgefallen` | ein Lauf mit AS5600 in Gebrauch: der Baustein verstummte weniger als `SERVO_GAP_EVERY_MS`, 10.000ms, nach Beginn der vorherigen Lücke |
| `IMU antwortet nicht` | ein Lauf mit WINKELQUELLE IMU: länger als `SERVO_GAP_MAX_MS`, 300ms, kein Messwert der IMU ([Winkelquelle](#winkelquelle)) |
| `IMU 2x in 10s ausgefallen` | ein Lauf mit WINKELQUELLE IMU: die IMU verstummte weniger als `SERVO_GAP_EVERY_MS`, 10.000ms, nach Beginn der vorherigen Lücke |
| `NODE antwortet nicht` | ein Lauf mit WINKELQUELLE NODE: länger als `SERVO_GAP_MAX_MS`, 300ms, kein Frame des Winkelmoduls ([Das Winkelmodul als Winkelquelle](#das-winkelmodul-als-winkelquelle)) |
| `NODE 2x in 10s ausgefallen` | ein Lauf mit WINKELQUELLE NODE: das Modul verstummte weniger als `SERVO_GAP_EVERY_MS`, 10.000ms, nach Beginn der vorherigen Lücke |

Die sechs Gründe eines Laufs am INA3221 sind die Bedingungen, unter denen der
INA3221 das Messgerät der Schiene ist. Jeder beendet den Lauf in der ersten
Abfrage, die ihn findet: die Fenster des INA3221 speisen den Stopp von
Blockierschwelle, der immer aktiv ist (0,1A bis 5,0A, kein AUS). Für fehlende
INA3221-Fenster gibt es deshalb keine zusätzliche Toleranzzeit. Die Gründe
des Netzteils gelten an beiden Messgeräten: sein Zustand wird in jedem Lauf
gelesen.

Eine Stufe wird nie über der Grenze verlangt: ein Lauf, dessen Stufen
außerhalb des Bereichs des Netzteils liegen, wird bei START abgelehnt, und
eine Grenze, die während des Laufs sinkt, beendet ihn vor der Stufe darüber.

### Urteil

Die Spannungsstufen erhalten das Urteil NICHT BESTANDEN, wenn eine der
folgenden Bedingungen erfüllt ist. Der Brown-out-Lauf wird berichtet,
aber nicht gegen diese Grenzen bewertet:

- der höchste Ruhestrom liegt über Ruhestrom max;
- der höchste Haltestrom liegt über Haltestrom max;
- die längste Stellzeit liegt über Stellzeit max, wo der Strommesser
  Stellzeiten misst (nicht der PD mini und nicht die Fenster des INA3221);
- ein Messwert nach Einschwingzeit liegt über Blockierschwelle;
- eine gezählte Bewegung war verspätet: Bewegung erkannt, keine Ankunft
  binnen des Fensters, 3000ms plus der Verzögerung des Strommessers.

Sonst NICHT MESSBAR, wenn eine gezählte Bewegung unerkannt blieb oder der
Brown-out-Lauf bei seiner ersten Spannung keine Bewegung erkannte, und
BESTANDEN, wenn keines davon zutrifft. Ein Lauf nur aus dem Brown-out, der
nichts erkennt, lautet NICHT MESSBAR, nicht BESTANDEN. Seine Zeile
`Ergebnis` lautet dann `keine Bewegung erkannt bei 5.00V, der ersten
Spannung des Brown-out`, und `Brown-out-Start` unter den Grenzen nennt
dieselbe Spannung mit NICHT MESSBAR. NICHT MESSBAR sagt, dass der Strom nicht jede
Bewegung zeigen konnte: ein Servo, das sich unter der Schwelle bewegt, und
eines, das stillsteht, lesen sich gleich. Die Zeile `Ergebnis` nennt, bei
wie vielen der gezählten Bewegungen keine Bewegung erkannt wurde, und
`Unerkannt` deren Zahl. Ein Servo, das sich nicht bewegt, lautet NICHT
MESSBAR, nicht NICHT BESTANDEN. Kam keine Bewegung an, gibt es keine
längste Stellzeit, und die Zeile `Stellzeit` lautet `längste --` und
`nicht gemessen, keine Bewegung erreichte das Ziel`, an jedem Strommesser.

Eine Bestehensgrenze von 0 ist ausgeschaltet. Blockierschwelle wird dagegen
immer geprüft. Ein
Strom wird mit seinem Betrag und in ganzen mA verglichen: siehe
[Blockieren und Konstantstrom](#blockieren-und-konstantstrom).

### Dateien

Ein Lauf nimmt die nächste Laufnummer des Ordners `USER/LOGS`, und die
eigene Task der SD-Karte schreibt seine Dateien dorthin: `ATESTnnn.CSV`, eine
Zeile je Messwert des Messgeräts des Laufs, und mit BERICHT an (OPTIONEN >
PRÜFLING) `ATESTnnn.TXT`. Die Nummer gehört zu einer Reihe mit den
`LIMITnnn`-Dateien der Endlagenläufe in diesem Ordner
([Logs](Screens-bench-de.md#logs)). Mit Testaufzeichnungen AUS unter SETUP > SD CARD,
gelesen beim Start des Laufs, schreibt der Lauf keine Datei, und das Ergebnis
nennt `TESTAUFZEICHNUNGEN AUS`. Die Karte BEREIT von TEST zeigt sie in
ihrer Zeile LOG, `EIN`, oder `AUS` hinter einem Strich; ein Tippen dort schaltet und
speichert sie wie SETUP > SD CARD und wird abgelehnt, solange ein Lauf
oder seine Startschritte laufen. Ein Lauf ist eine CSV: das eigene
Laufaufzeichnung des Prüfstands bei SERVO EIN schreibt keine Zeile, solange ein Lauf
läuft. Seine Zeitspalte springt über den Lauf, und seine Zeilen beginnen
wieder, wenn der Lauf endet. Eine Nummer, die nur ein
`ATESTnnn.TXT` trägt, dessen CSV am Computer gelöscht wurde, ist trotzdem
vergeben, damit kein Bericht überschrieben wird. Ein Bericht, dessen Name während des
Tests auf die Karte kam, wird nicht geschrieben; die Leiste sagt
`Kein Bericht: Auf der Karte liegt eine Datei dieses Namens. Wiederhole den Test dafür.`
Die CSV ist dann vollständig. LÖSCHEN in der
Aufzeichnungsansicht löscht mit einem Lauf seinen Bericht. Ein Lauf, den die Karte nicht
annimmt, sagt das in der Leiste und im Ergebnis, `NICHT AUFGEZEICHNET`. Zeilen, für
die die Warteschlange zur Karte keinen Platz hatte, zählt der Bericht. Vom
Start des Laufs, bis die Karte seine CSV und seinen Bericht geschlossen hat,
gilt der Lauf als offener Aufzeichnungslauf, die Zeit zwischen dem OPEN der Datei und
seiner Antwort eingeschlossen: WLAN und ein Update warten darauf, und die
Aufzeichnungsansicht listet und öffnet die Datei, die noch geschrieben wird, nicht.

Die CSV verwendet Semikolons als Trennzeichen und den Dezimalpunkt,
wie jede Aufzeichnung des Prüfstands:

| Spalte | Einheit | Bedeutung |
| --- | --- | --- |
| `time (s)` | s | wann das Panel den Messwert hatte, ab Laufbeginn |
| `test` | | `STEP` oder `BROWN-OUT` |
| `step` | | die Stufe, 1 bis n in der Reihenfolge des Laufs |
| `phase` | | `SET`, `SETTLE`, `IDLE`, `MOVE` oder `HOLD` |
| `command (us)` | us | der befohlene Impuls |
| `position (us)` | us | die gemessene Stellung; leer, weil nichts sie misst |
| `set (V)` | V | die Spannung der Stufe |
| `voltage (V)` | V | die des Messgeräts: am Ausgang des Netzteils, oder die mittlere Busspannung des Kanals im Fenster |
| `limit (A)` | A | die Strombegrenzung |
| `current (A)` | A | der des Messgeräts, mit Vorzeichen: der Messwert des Netzteils, oder das Mittel des Fensters |
| `power (W)` | W | Spannung mal Strom |
| `mode` | | der des Netzteils: `CV`, `CC` oder `OFF`. Am INA3221 der Modus des letzten Messwerts des Netzteils, leer vor dem ersten |
| `travel (ms)` | ms | in der Zeile einer Ankunft: die Stellzeit dieser Bewegung |
| `angle (deg)` | deg | bei verwendeter Winkelquelle: der Winkel des Horns ab der Mitte, aus dem neuesten Messwert, der zur Zeit der Zeile oder davor genommen wurde; leer, wenn dieser älter als 500ms ist oder fehlt |
| `travel angle (ms)` | ms | bei verwendeter Winkelquelle: in der Zeile nach einer beruhigten Bewegung ihre Stellzeit aus dem Winkel |
| `angle gap (ms)` | ms | bei verwendeter Winkelquelle: in der ersten Zeile zur Zeit des Messwerts, der eine Lücke des nicht antwortenden Bausteins beendete, oder danach, die Länge der Lücke; sonst leer |
| `meter` | | `INA3221`, `PDMINI` oder `MODEL`, in jeder Zeile |
| `window` | | am INA3221: die Nummer des Fensters, modulo 65536; ein Schritt von mehr als 1 sind Fenster, die den Lauf nie erreichten |
| `current max (A)` | A | am INA3221: der höchste 1-ms-Messwert des Fensters |
| `current min (A)` | A | am INA3221: sein tiefster |
| `voltage min (V)` | V | am INA3221: der tiefste Messwert der Busspannung im Fenster |
| `clipped` | | am INA3221: Messwerte des Fensters an einem Bereichsende, bei 255 gehalten |
| `angle source` | | bei verwendeter Winkelquelle: ihr Name, `AS5600`, `IMU X+` oder `NODE X+`, in jeder Zeile |
| `info` | | in der ersten Zeile die Beschreibung des Laufs: Name des Prüflings, Notiz zum Lauf, Datum, Firmware, Servotyp, Messgerät und Winkelquelle ([Logs](Screens-bench-de.md#logs)); in der letzten Zeile eines abgebrochenen Laufs der Schlüssel `end`; in jeder weiteren Zeile leer |

Die CSV eines abgebrochenen Laufs endet mit einer eigenen Zeile: `time (s)`
ist die Zeit des Endes, `info` der Grund, `end=STOP` oder `end=ERROR LIMIT`,
und jede andere Zelle ist leer.

Die sechs Messgerätespalten stehen ohne Winkeldaten an Position 14 bis
19, mit Winkeldaten an Position 17 bis 22. Bei verwendeter Winkelquelle
folgt ihr Name in Spalte 23. `info` ist die letzte Spalte, 20 oder 24. Beim PD mini und beim Modell bleiben die
fünf Spalten nach `meter` leer. Auch ältere Dateien mit weniger Spalten
lassen sich öffnen: 13 ohne AS5600 oder 15 beziehungsweise 21 mit AS5600.
Die Aufzeichnungsansicht erkennt die Spalten an den Namen in der Kopfzeile.

Der Bericht steht in der Sprache, die beim Start seines Laufs gilt; jedes
seiner Wörter ist ein Eintrag in `shared/text/include/ui_text.def`, mit
Englisch und Deutsch ([Sprache der Oberfläche](Language-de.md)).
Die CSV ist in jeder Sprache englisch.

Der Bericht der Wiedergabe eines Laufs eines MG90S-Mikroservos am Prüfstand
mit dem PD mini (`test/host/fixtures/servo-mg90s.csv`), mit Stellzeit max
auf 800ms:

```
RCBENCH SERVOTEST-BERICHT
Ergebnis:        BESTANDEN
Prüfling:        MG90S
Firmware:        rcbench 0.24.2-rc5
Aufzeichnung:    .CSV mit derselben Dateinummer; eine Zeile je Netzteilmesswert
Netzteil:        PD mini
Strom:           PD mini
Spannung:        PD mini
Messwerte:       9.1/s vom Netzteil erfasst, 9.1/s im Test angekommen
Übersprungen:    0 vom Netzteil erfasste Messwerte erreichten den Test nicht
Auflösung:       ein Messwert alle 109ms; die gemessene Stellzeit kann um bis zu dieses Intervall zu lang sein
Verzögerung:     etwa 300ms von einer Stromänderung bis zum Messwert, der sie zeigt
Wiederholung:    mehrere aufeinanderfolgende Messwerte können denselben Wert enthalten
Stellzeiten:     Obergrenzen; nicht mit der eingestellten Grenze verglichen
Konstantstrom:   0 Messwerte des Netzteils, längste Folge 0ms
Dauer:           184.0s
CSV-Zeilen:      1684 geschrieben, 0 wegen voller Warteschlange verloren

AKTIVE EINSTELLUNGEN
Typ:             STANDARD PWM, Mitte 1500us, 1000-2000us, Trimmung +0us, Umkehren AUS
Pulsrate:        50Hz
Kann zerstören:  keine aktiv
HV-Servo:        AUS, keine Stufe über 6.0V
Endlagen:        1100us und 1900us (BEREICH 80% von WEG +/-90°)
Stufen:          4.80V 6.00V
Brown-out:       ab 5.00V abwärts in Schritten von 0.20V bis 3.00V
Strombegrenzung: 2.00A
Zeiten:          Einschwingzeit 500ms, Ruhezeit 1000ms, Haltezeit 200ms (Haltestrom über 600ms gemessen)
Länge:           60s je Stufe
Grenzen:         Ruhestrom AUS, Haltestrom AUS, Stellzeit 800ms, Blockieren 1.50A

ERGEBNISSE JE STUFE (Ströme in mA, Zeiten in ms)
 Soll   Ist     V                             Halten Halten
    V     V   min   Ruhe  Schw. Beweg. Spitze  unten   oben Stell. Längste  Anz. Spät Unerk.
 4.80  4.80  4.80      4     20     37     65      1      1    861     989    41    0      0
 6.00  6.00  5.99      1     20     40     77      1      1    892     978    41    0      0
Schw.: Bewegungsschwelle = max(0.020A, 3 x Ruherauschen), bezogen auf den Strom vor dem Befehl.
Ankunft: Der Strom muss zuerst um Schw. über dem Haltestrom der Endlage liegen. Danach gilt der erste Messwert innerhalb 0.05A des Haltestroms.
Spät: erkannte Bewegungen, die ihr Ziel nicht innerhalb von 3300ms erreichten.
Unerk.: Bewegungen ohne erkannten Bewegungsbeginn; keine Stellzeit gemessen, nicht als spät gezählt.

BROWN-OUT
Bewegung erkannt bei jeder Stufe bis 3.00V; tiefer nicht gemessen.
Bewegung erkannt: Ein Strommesswert weicht um mehr als Schw. (0.023A bei 3.00V) vom Wert vor der Bewegung ab.

VERGLEICH MIT GRENZEN
Ruhestrom        Höchstwert 0.004A, Grenze AUS: nicht geprüft
Haltestrom       Höchstwert 0.001A, Grenze AUS: nicht geprüft
Stellzeit        längste 989ms, Grenze 800ms: Obergrenze, nicht gegen die Grenze geprüft
Blockierschwelle Höchstwert 0.077A, Grenze 1.50A: BESTANDEN
Verspätet        0 Bewegungen: BESTANDEN
Unerkannt        0 Bewegungen: BESTANDEN
Brown-out-Start  Bewegung erkannt bei 5.00V: BESTANDEN

NICHT GEMESSEN
Position: Die Lage des Servohorns wird nicht gemessen. Alle Ergebnisse beruhen auf dem Netzteilstrom.
Stromspitzen zwischen zwei Messwerten: das Netzteil meldet einen Wert je Messung.
Übertragungszeit des Befehls vom Panel zum Pin; in jeder Stellzeit enthalten.
```

Jede Bewegung ist an der Schwelle von 0,020A erkannt und kommt an. Der
Brown-out-Teil spielt bei jeder Spannung die Antwort bei 5,00V ab und sagt
nichts über dieses Servo unter 5,00V.

Dieselbe Wiedergabe eines 1102HB, das 0,015 bis 0,029A hält und in
Bewegung bis 0,039 bis 0,044A zieht, lautet `NICHT MESSBAR - bei 25 von 46
gezählten Bewegungen keine Bewegung am Stromverlauf erkannt`: seine Bewegungen zum
oberen Ende verlassen die 0,028A des unteren Endes und überschreiten sie
nie um 0,020A. Mit der festen Schwelle von 0,10A (Firmware 0.13.0) lautet dasselbe Servo
NICHT BESTANDEN, alle 34 gezählten Bewegungen verspätet. Ein abgebrochener Lauf zeigt `Ergebnis: ABGEBROCHEN -
<Grund>`. Unter einer abgeschnittenen Stufe steht eine Zeile `(verkürzt)`,
unter einer Stufe, deren gezählte Bewegungen alle unerkannt blieben, eine
Zeile `NICHT MESSBAR`, bei beidem beides in einer Zeile. Eine nie erreichte
Stufe zeigt `nicht ausgeführt`. Die Zeilen der Stufentabelle sind höchstens
92 Zeichen breit, so breit wie eine Zeile der Aufzeichnungsansicht: Ströme in ganzen
mA nehmen je 6 Zeichen, die Spaltenköpfe zwei Zeilen. `Kann zerstören` nennt das rote Schild, wenn
ein Heli-Typ oder eine Pulsrate über 60Hz gilt.

Ein Lauf am INA3221 hat diese Zeilen anstelle derer des PD mini, hier vom
modellierten Prüfstand der Host-Suite:

```
Aufzeichnung:    .CSV mit derselben Dateinummer; eine Zeile je INA3221-Fenster
Netzteil:        PD mini
Strom:           INA3221 0x40 CH1, Shunt 100.0mΩ, Bereich 1.638A
Spannung:        INA3221 0x40 CH1, Lastseite des Shunts
Shunt:           Spannungsabfall bis 0.164V am Ende des Messbereichs; der Sollwert wird nicht zum Ausgleich erhöht
Messwerte:       20.0/s abgeschlossene INA3221-Fenster, 20.0/s im Test angekommen
Übersprungen:    0 Fenster des INA3221 erreichten den Test nie
Auflösung:       ein Fenster alle 50ms; die Stellzeit kann um bis zu zwei Fenster plus Abfragezeit zu lang sein
Verzögerung:     etwa 50ms von einer Stromänderung bis zum Messwert, der sie zeigt
Stellzeiten:     Obergrenzen; nicht mit der eingestellten Grenze verglichen
...
Position: Die Lage des Servohorns wird nicht gemessen. Alle Ergebnisse beruhen auf dem Strom des oben genannten INA3221-Kanals.
Strom zwischen zwei Messwerten dieses Kanals im Abstand von 1ms: Ein Fenster enthält deren Mittel-, Höchst- und Tiefstwert.
```

### Was nicht gemessen ist

Ein Tester hat drei Prüfstandsläufe mit Firmware 0.13.0 und dem PD mini
aufgezeichnet: mit einem MG90S-Mikroservo, einem Digitalservo 1102HB und
einem Digitalservo MS24. Das MS24, in Bewegung 0,16 bis 0,18A, bestand. MG90S
und 1102HB lauteten NICHT BESTANDEN, jede Bewegung verspätet, weil die Firmware 0.13.0
die Bewegungsschwelle auf 0,10A festlegte; beide Servos bewegten sich. Die Host-Suite spielt die gekürzten CSVs von MG90S und 1102HB
(`test/host/fixtures/`) gegen den Testablauf nach. Hinzu kommt ein
MS24-ähnlicher Fall mit den dreifachen Stromwerten des MG90S.
Die Host-Suite prüft den Ablauf außerdem mit `servo_sim` und
`supply_sim`, seine Steuerung durch die Seite SERVO und das erneute
Einlesen der CSV durch den Parser der Aufzeichnungsansicht. Nicht gemessen: die Mittelung des PD mini und die
Verzögerung des Befehls bis zum Pin.

`test_servo_test_win`, `test_servo_test_win_read` und `test_servo_test_win_chain` fahren den Test mit dem INA3221 als Messgerät auf dem Host: der modellierte INA3221 führt den Strom von `servo_sim`,
Zeitplan und Seiten des IOmcu machen daraus Fenster, `sense_link`
nimmt jedes einmal und `servo_source` nennt das Messgerät, neben einem
Modell des PD mini, das alle 104ms gelesen wird. Zwei Aufzeichnungen von
einem Prüfstand auf 0.14.0 werden wiedergegeben: die ganze CSV eines MS24 am
PD mini (`servo-ms24-pdmini.csv`) mit ihren zwei Abschnitten im
Konstantstrom, und die parallel geschriebene Prüfstandsaufzeichnung
(`servo-ms24-windows.csv`), das 1309 der 3817 Fenster enthält, die der
INA3221 schloss, und einen Lauf am INA3221 an seiner ersten Lücke von mehr als
200ms beendet: auf Fenster 19804 folgt 20409, 30,25s später. Der Lauf liest
50 Fenster und zählt die 5 Fensternummern, die vor dieser Lücke fehlen, als
ausgelassen. Nicht am Prüfstand gemessen: wie weit ein Fenster hinter dem Horn
liegt, ob das 50-ms-Mittel die Bewegungen eines Servos zeigt, die der PD mini
nicht zeigt, was der Kanal mit einem Servo am Anschlag liest, und die
Konstantstrom-Regel an einem PD mini.

## Die befohlene Stellung folgt SERVO EIN

Die auf SERVO angezeigte Sollposition ändert sich nur bei SERVO EIN, wenn
die Ausgänge den Steuerbefehlen folgen.

| Prüfstand | Befohlene Stellung |
| --- | --- |
| SERVO AUS | die zuletzt gefahrene Stellung; Zifferblatt, Drehknopf, ZENTRIEREN und SWEEP werden abgelehnt, und nichts wird gesendet |
| beim Einschalten | die Ruhelage der Ruderfläche: die Mitte zwischen den Endpunkten des Kanals, ohne TRIMMUNG |
| SERVO EIN | was Zifferblatt, Knopf, ZENTRIEREN, ein Sweep oder ein Lauf befehlen |

| TYP | Endpunkte | Wert beim Einschalten |
| --- | --- | ---: |
| STANDARD PWM | 1000 bis 2000us | 1500us |
| NARROW 760 | 660 bis 860us | 760us |
| WIDE | 800 bis 2200us | 1500us |
| HELI CYCLIC | 820 bis 2220us | 1520us |

Die Ruhelage wird durch `outputs_role_rest()` in `shared/outputs/outputs.c`
bestimmt. Diesen Wert gibt der IOmcu bei SERVO EIN auf einem Kanal ohne aktiven
Steuerbefehl aus, umgerechnet auf den Pulsbereich der Bildschirmbefehle. Dieser
Bereich ist auf PULS MITTE zentriert; ein PULS MITTE abseits der Mitte zwischen
PULS MIN und MAX ist also der Wert beim Einschalten. TRIMMUNG verändert die
angeforderten Stellungen, lässt die Ruhelage aber unverändert. Mit TRIMMUNG +20
werden beim Einschalten 1500us angezeigt; ein Befehl für 0deg entspricht dagegen
1520us.

Ein Sweep endet beim Ausschalten, und seine zuletzt gezeichnete Stellung bleibt
auf dem Bildschirm; keine seiner Stellungen wird nach dem Ausschalten gesendet.
Die Bedienelemente im Einzelnen: [Bildschirme](Screens-bench-de.md#servo).

Das Panel zentriert die Ruderflächen, bevor es SERVO einschaltet, und der
Bildschirm zeigt die Ruhelage, wenn der Prüfstand SERVO EIN meldet; die Zeit
zwischen beidem ist auf einem Prüfstand nicht gemessen.

## SERVO EIN schaltet die Versorgung auf LIVE, SWEEP und RUDER

LIVE, SWEEP und RUDER zeigen Zeilen von BEREIT an der Stelle der Ausgangskarte:
PORT, VERSORGUNG und SIGNAL, auf LIVE dazu NULLPUNKT und auf RUDER WINKEL und
NULLPUNKT zwischen PORT und VERSORGUNG
([Bildschirme](Screens-bench-de.md#servo)). Die Zeilen sind
`shared/ui/servo_run/servo_drive_ready.c`. Ein Tippen auf die Zeile WINKEL von
RUDER öffnet bei SERVO AUS die [Liste WINKELQUELLE](#winkelquelle), mit Messwert
oder ohne. Das 2s-Halten von SERVO EIN schaltet ein, was das Servo braucht und
aus ist, und dann die Pulse, mit den Schritten 1 bis 4 der
[Startfolge](#auto-endpoints):

| Teil | SERVO EIN schaltet es ein, wenn | SERVO EIN lässt es aus, wenn |
| --- | --- | --- |
| PORT-PWM | das Ziel ein PROG PORT ist und die Option AUS steht | ein Programmierport den Port hält |
| PROG 5V | der Programmierport des rbmod-Carriers das Ziel ist | ein Programmierport die 5V hält oder die 5V nicht ausgelesen sind: die Zeile ist rot |
| Ausgang des PD mini | ein PD mini antwortet und das Servo speist | sein Sollwert über 6.0V liegt: nur die HV-Warnung von NETZTEIL EIN schaltet ihn dann ein, und die rote Zeile VERSORGUNG öffnet diese Warnung beim Tippen. Ein INA3221 misst die Schiene bei PD mini aus mit 3.0V oder mehr: die Schiene ist fremd gespeist. Ein Programmierport hält den PD mini |

Ist jeder Teil schon an, schaltet das Halten die Pulse sofort ein. Ein
gescheiterter Schritt nennt sich im Alarmband und schaltet alle Ausgänge aus.
Auf diesen Bildschirmen schalten SERVO AUS, STOP, ein Fehler und eine verlorene
Verbindung die Pulse, PROG 5V und den Ausgang des PD mini aus. Ein Verlassen
schaltet die Pulse und den PD mini aus; PROG 5V bleibt zwischen den
SERVO-Bildschirmen an und schaltet aus, wenn SERVO verlassen wird.

Ohne INA3221-Fenster auf der Schiene misst sie nichts: SERVO EIN schaltet den PD
mini auch neben einer Schiene ein, die ein anderes Netzteil speist.

Eine Zeile, deren Text länger als ihre 20 Zellen ist, zeigt die Kurzform
des Textes, und ein Tippen auf die Zeile nennt den ganzen Text im
Alarmband:

| Zeile | Text | Kurzform |
| --- | --- | --- |
| PROG 5V | `Eine Programmierung belegt einen PROG-Port und dessen 5V. Tippe dort auf VERLASSEN.` | `GESPERRT` |
| PD MINI | `Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.`, dasselbe für die ESC-Programmierung | `SERVOPROGRAMMIERUNG`, `ESC-PROGRAMMIERUNG` |
| WINKEL | `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` | `KEIN MESSWERT` |
| NULLPUNKT | `SETZE DEN NULLPUNKT MIT DEM RUDER IN NEUTRALLAGE` | `NICHT GESETZT` |
| SIGNAL | `Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`, der Pin der ESC-Programmierung | `SERVOPROGRAMMIERUNG`, `ESC-PROGRAMMIERUNG` |
| PORT | `PINS NICHT AUSGELESEN`, 21 Zellen | `NICHT AUSGELESEN` |

### SET V, SET A und die Grafik

Unter den Zeilen von BEREIT auf LIVE, SWEEP und RUDER trägt die SET-Zeile
die Sollwerte des PD mini und die Grafik der Versorgung
([Bildschirme](Screens-bench-de.md#servo)):

| Teil | Tut | Grenzen |
| --- | --- | --- |
| SET V, SET A | Tippen öffnet das Tastenfeld SPANNUNG oder STROMBEGRENZUNG von SUPPLY; OK setzt den Wert auf SUPPLY | die Grenzen von SUPPLY, eingeengt durch dessen AUSGANGSGRENZEN. Bei eingeschaltetem Ausgang und OPTIONEN, RÜCKFRAGE IM BETRIEB, Rückfrage Tastenfeld EIN erst die Rückfrage von SUPPLY, bei SERVO EIN wie bei SERVO AUS. Eine Spannung über 6.0V: erst das 2s-Halten der HV-Warnung. Abgewiesen, der Grund im Alarmband, solange ein Programmierport den PD mini hält |
| Grafik | Spannung, Strom und Leistung dessen, was das Servo speist, die letzten 9.0s, 180 x 48px, unter einer Legende `5.02V  0.120A  0.60W` | die Grafik, die jeder Funktionsbildschirm zeigt ([Bildschirme](Screens-bench-de.md#servo)): KST und HITEC unter den Zeilen von BEREIT, TEST unter den Grenzen von SUPPLY, LIMIT RUN unter seinen Zustandszeilen, RUDER AUTO rechts von NULLPUNKT und MAX LÖSCHEN |

Am Programmierport des rbmod-Carriers läuft das Servo an den festen PROG
5V. Die Zeile zeigt `PROG 5V` über `5V FEST` an Stelle von SET V und SET A
und nimmt kein Tippen an. Grafik und Schienenzeile lesen den
INA3221-Kanal, der die PROG 5V überwacht (0x40 CH3 des Carriers), ein
Punkt je 50ms-Fenster. Ohne Fenster dieses Kanals zeigt die
Schienenzeile `PROG 5V KEIN MESSWERT` und `--V  --A`, die Grafik nimmt
keinen Punkt, und die Werte des PD mini stehen nie dafür. NETZTEIL EIN bleibt bei
SUPPLY: auf diesen Bildschirmen schaltet das 2s-Halten von SERVO EIN die
Versorgung ein.

## Ruderausschlag

### Zweck

RUDER steuert ein Servo und zeigt, wie weit die Fläche ausschlägt, die es
bewegt: in Grad ab einem Nullpunkt und, mit eingegebener Länge der Fläche,
in mm an der Hinterkante. Es beantwortet „wie viele mm schlägt dieses Ruder
aus“ ohne Lineal am Modell. Die Geometrie steht in
`shared/servo/servo_rudder.c`, die Seite in
`shared/ui/servo_run/servo_rudder_panel.c`.

### Verfahren

- Der Winkel entspricht GEMESSEN auf LIVE und stammt aus der unter
  WINKELQUELLE gewählten Quelle: AS5600 relativ zu SENSOR-MITTE, IMU oder
  Winkelmodul, umgerechnet in AS5600-Zählerstände relativ zu 0. UMKEHREN
  kehrt das Vorzeichen um. Die erste Zustandszeile nennt die Quelle,
  `AS5600`, `IMU X+` mit der gewählten IMU-Achse und dem IMU-Vorzeichen,
  oder `NODE X+` mit Modul-Achse und Modul-Vorzeichen.
- NULLPUNKT speichert seine Referenz relativ zum rohen Zählwert 0 der
  Quelle. Eine spätere Änderung von SENSOR-MITTE verändert den Ausschlag
  deshalb nicht. Änderst du WINKELQUELLE, IMU-Achse oder IMU-Vorzeichen,
  werden Nullpunkt und MAX verworfen, ebenso bei einem anderen
  IMU-Algorithmus. Dasselbe gilt für NULLPUNKT und NULLPUNKT LÖSCHEN in
  SETUP > WIRELESS > IMU, für eine andere Modul-Achse, ein anderes
  Modul-Vorzeichen und NULLPUNKT, NULLPUNKT LÖSCHEN oder das Lösen des
  Winkelmoduls. Die Anzeige entspricht dann wieder dem Zustand vor dem
  Setzen des RUDER-Nullpunkts.
- Ein Nullpunkt am AS5600 übersteht einen Neustart. NULLPUNKT speichert
  ihn (Einstellungen `rud_zero` und `rud_zero_key`), und beim Start kommt
  er zurück, solange der AS5600 die WINKELQUELLE ist; MAX nicht. Eine
  andere WINKELQUELLE in den Einstellungen verwirft auch den gespeicherten
  Nullpunkt; ein Wechsel zurück braucht einen neuen NULLPUNKT.
- Ein Nullpunkt an der IMU oder am Winkelmodul gilt bis zum Neustart und
  wird nie gespeichert. Die BLE-Verbindung (Bluetooth Low Energy) der IMU ist nicht
  authentifiziert ([IMU](IMU-de.md#die-verbindung), [Signaturen der Releases](ReleaseSignatures-de.md)): Ein
  Gerät an der Stelle des Sensors darf beim NULLPUNKT keinen Nullpunkt
  hinterlassen, der die Sitzung überdauert.
- Ein Nullpunkt und ein MAX mit dem Winkelmodul sind nach einem Lauf RUDER AUTO in
  der Serie eines Modells weg: NULLPUNKT neu setzen.
- NULLPUNKT nimmt den aktuellen Winkel als Neutrallage der Fläche. Der
  Ausschlag ist der Winkel ab ihr, auf -180 bis unter 180° gefaltet. Vor
  NULLPUNKT ist der Ausschlag der Winkel selbst.
- LÄNGE L ist der Abstand von der Scharnierlinie bis zur Hinterkante, 0 oder
  10 bis 500mm (Einstellung `rud_len_mm`, 0 = nicht gesetzt). Der Weg ist
  L x sin(Ausschlag): der Abstand der Hinterkante von der Neutralebene, was
  ein senkrecht an die Hinterkante gehaltenes Lineal anzeigt. Bei 30° zeigt
  eine Fläche von 100mm einen Weg von 50,0mm; der Bogen L x Ausschlag
  ergäbe 52,4mm.
- MAX hält den größten Ausschlag je Seite, aus jedem angezeigten Messwert,
  auf RUDER und RUDER AUTO. NULLPUNKT und MAX LÖSCHEN löschen ihn.
- Die Seitenansicht rechts der Zustandszeilen zeichnet die Fläche im
  Schnitt, die Nasenkante links: eine graue feste Fläche, das Scharnier
  und das Ruder als cyanfarbener Keil im angezeigten Ausschlag. Positiver
  Ausschlag zeichnet die Hinterkante nach oben, also wie das Vorzeichen
  von HINTERKANTE. Das Ruder ist 62px lang, in einer Fläche von
  190 x 152px; Striche markieren 0, ±30, ±60 und ±90°, gestrichelte
  Linien das MAX jeder Seite und im Kasten von AUTO die beiden Sollwerte
  in Bernstein. Ein Ausschlag über ±90° wird bei ±90° gezeichnet; die
  Zahlen bleiben, wie sie sind. Ohne Messwert liegt das Ruder gedimmt auf
  der Neutrallinie. Die Zeichnung steht in `shared/ui/servo_run/servo_rudder_flap.c`.
- 1000us und 2000us befehlen diese Pulse als Winkel des eingestellten Typs,
  begrenzt auf WEG und den Pulsbereich des Typs; ZENTRIEREN befiehlt PULS MITTE
  plus TRIMMUNG. Alle drei und der Drehknopf wirken nur, solange SERVO EIN ist.
  Die Taste PORT und die Zeile PORT der Karte BEREIT nennen den Pin, den sie
  ansteuern.
- -10us und +10us verschieben den Sollpuls um 10us (`RUD_STEP_US`) vom Sollpuls
  aus, etwa 0,9° bei einem Servo mit 11us je Grad. Bei TEMPO unter 100% kann der
  Sollpuls dem Horn vorauslaufen. Sie stehen rechts von MAX LÖSCHEN, x 358 bis
  433 und 443 bis 518, y 240 bis 288, je 75 x 48px, solange `Drehknopf` unter
  SETUP > PANEL AUS ist oder der MT6701 an 0x06 seine letzte Abfrage nicht
  beantwortet hat; ein antwortender Knopf blendet sie aus. Der MT6701 meldet
  über I2C keinen Magnetstatus; ein Sensor, der ohne Magnet darüber antwortet,
  gilt als antwortender Knopf: die Tasten bleiben ausgeblendet, `Drehknopf` AUS
  holt sie zurück. Ein Druck macht einen Schritt; Halten wiederholt nach 0,45s
  mit 8 Schritten je Sekunde und ab 2,25s mit 30, wie die Tasten `-` und `+` der
  Programmierungen. Ein Halten endet an WEG oder an PULS MIN oder MAX, je
  nachdem, was zuerst kommt. Bei einem Typ, dessen Pulsbereich über 1000 bis
  2000us hinausreicht, WIDE oder HELI CYCLIC, liegt das jenseits des Pulses, den
  1000us oder 2000us fahren: -10us gehalten endet bei WEG 90 auf WIDE bei 800us.
  Nach dem Loslassen bleibt der Puls stehen. Sie wirken nur bei SERVO EIN und
  sind gezeichnet wie die Fahrtasten: grün bei SERVO EIN, grau bei SERVO AUS.
  Die letzte Abfrage des Knopfs wird in jedem Frame gelesen; eine verpasste
  Abfrage zeigt die Tasten, bis die nächste antwortet, frühestens 100ms später.

| Messwert | Auflösung | Bereich |
| --- | --- | --- |
| AUSSCHLAG | AS5600: 0,1° angezeigt, 4096 Schritte je Umdrehung, 0,088°; IMU: 0,01° angezeigt, die Grad, wie sie kommen | AS5600: -180,0 bis +179,9°; IMU: -180,00 bis +180,00° |
| HINTERKANTE | 0,1mm angezeigt | -500,0 bis +500,0mm |

### Weg genutzt auf RUDER

WEG GENUTZT unter den Zustandszeilen sagt, wie viel vom Servoweg der
gewünschte Ausschlag nutzt. Das ist für ein Servo, das nicht programmiert
wird: Der Weg ist der von 1000us bis 2000us, so wie er ist. Geschrieben wird
nichts.

![WEG GENUTZT auf RUDER: Das Ruder geht 45° nach beiden Seiten, gewünscht sind 20°, 44%](img/de/servo-rudder-travel.png)

1. Tippe auf NULLPUNKT, wenn das Ruder gerade steht.
2. Halte SERVO EIN, tippe auf 1000us, dann auf 2000us. MAX nimmt beide Enden
   auf.
3. Tippe auf WEG GENUTZT. SOLL - und SOLL + stehen an der Stelle von LÄNGE:
   der gewünschte Ausschlag je Seite, 0,5 bis 90,0°. Ein Tippen öffnet das
   Tastenfeld. Sie sind auch die Ausschläge von RUDER AUTO, `rud_defl_lo`
   für - und `rud_defl_hi` für +.
4. Ändere einen Hebel wie angezeigt, tippe auf MAX LÖSCHEN und fahre beide
   Enden noch einmal an.

Die Zahlen sind die aus [Weg genutzt](#weg-genutzt), mit MAX als Winkel des
ganzen Wegs und einer RESERVE von 0%. 1000us, MITTE, 2000us, NULLPUNKT und
MAX LÖSCHEN bleiben; ZURÜCK, rechts neben MAX LÖSCHEN, schließt die Ansicht.
Vor dem NULLPUNKT steht dort `KEIN NULLPUNKT: SETZE IHN IN DER MITTE`, bevor beide Enden
angefahren sind `FAHRE 1000us UND 2000us AN`.

### Grenzen

- Der AS5600 misst die Servoabtriebswelle. Ein Gestänge zwischen Horn und
  Fläche lässt den Ausschlag der Fläche von dem der Welle abweichen; der
  Unterschied ist nicht gemessen. Die IMU misst das, woran sie befestigt
  ist.
- Der Ausschlag ist nicht gefiltert: das Rauschen eines Messwerts zeigt
  sich in seinen Zehnteln und kann MAX darum erhöhen. Das Rauschen des
  AS5600 am Prüfstand ist nicht gemessen.
- UMKEHREN ändert das angezeigte Vorzeichen und erhält den Nullpunkt.
  MAX speichert die Seiten in der ursprünglichen Sensorrichtung; mit
  UMKEHREN tauschen sie deshalb auf dem Bildschirm die Seiten.

## AUTO-Endpoints

### Zweck

AUTO, auf der eigenen Seite RUDER AUTO, programmiert die
Endpoints eines KST-, Chaservo- oder Hitec-Servos so, dass 1000us und 2000us den je
Seite eingegebenen Ausschlag erreichen, gemessen an der Winkelquelle. Es
schließt den Regelkreis über den Winkel der Fläche statt über einen nach
Augenmaß eingestellten Weg am Sender. An einem KST- oder Chaservo-Servo
liegt RESERVE in der Pulslänge: Der Pulsbereich des Servos reicht über
1000us und 2000us hinaus, so dass ein Sender bei vollem Knüppel plus
Trimmung, über 2000us, die Fläche noch bewegt. Der Lauf steht in
`shared/servo/servo_rudder_auto.c`, sein Schritt am Prüfstand in
`shared/ui/servo_run/servo_rudder_auto_run.c`, der Bildschirm in
`shared/ui/servo_run/servo_rudder_auto_panel.c`, seine Karte BEREIT in
`shared/ui/servo_run/servo_rudder_auto_ready.c` und `shared/ui/servo_run/servo_ready.c`. AUTO vertraut der Winkelquelle: Mit
WINKELQUELLE IMU oder NODE nimmt es die Winkel, die die
Bluetooth-Verbindung liefert, und diese Verbindung ist nicht
authentifiziert ([Signaturen der Releases](ReleaseSignatures-de.md), die Bluetooth-IMU und das Winkelmodul).

### Ablauf

![RUDER AUTO auf dem rbmod-Carrier, SERVO AUS: PROG 5V, PORT-PWM und SIGNAL mit Pfeil, das Halten angeboten](img/de/servo-rudder-auto-rbmod.png)

- Die linke Karte hält die Anzeige, Soll bei 1000us und bei 2000us,
  RESERVE und TOLERANZ, NULLPUNKT und MAX LÖSCHEN, die Seitenansicht und
  fünf Zustandszeilen. Die Seitenansicht zeigt zusätzlich das Soll bei
  1000us auf der negativen und das bei 2000us auf der positiven Seite,
  jedes auf der Seite, auf der der letzte Lauf es gemessen hat. Solange
  der Lauf läuft, sind NULLPUNKT und MAX LÖSCHEN abgelehnt und gedimmt,
  damit der Lauf ab dem Nullpunkt misst, mit dem er begann, und der
  Drehknopf bewegt nichts.
- Soll bei 1000us und bei 2000us: der Ausschlag, den jede Seite erreichen
  soll, 0,5 bis 90,0° in Schritten von 0,5°, vorgegeben 20,0°
  (Einstellungen `rud_defl_lo`, `rud_defl_hi`). Mit gesetzter LÄNGE zeigt
  die Zeile die mm an der Hinterkante neben den Grad. RESERVE: 0 bis 50%,
  10% (`rud_margin`), nur KST/Chaservo (unten). TOLERANZ: 0,1 bis 5,0°,
  vorgegeben 0,5°
  (`rud_tol`). Ein Tippen öffnet das Tastenfeld. Dieselben vier, SERVO,
  SERVO-PULSE, WINKELQUELLE, STROM, Warten vor PWM, der Name des
  Prüflings, die Notiz zum Lauf und die Testaufzeichnungen stehen in
  OPTIONEN. STROM ist SET A
  von SUPPLY, wie auf LIMIT RUN ([Die Strombegrenzung des
  Laufs](#die-strombegrenzung-des-laufs)); Warten vor PWM ist die
  Wartezeit des KST-Programmierers, die VERLASSEN des Laufs sendet. Der
  Name ist der des Hubs, die Testaufzeichnungen die von SETUP > SD CARD;
  die Karte BEREIT hat keinen Platz für eine Zeile LOG.
- Der Zielwert einer Seite, bei 1000us und 2000us, ist ihr Soll: Soll
  20,0° wird bei 2000us als 20,0° gemessen und programmiert, was RESERVE
  auch zeigt.
- RESERVE p% weitet jede Seite des Pulsbereichs des Servos um p% der
  Spanne dieser Seite ab dem NEUTRAL N des Servos, wie die Lesesitzung es
  liest:

  ```text
  PULSE LOWER = 1000us - (N - 1000us) x p/100
  PULSE UPPER = 2000us + (2000us - N) x p/100
  ```

  Nach der linearen Abbildung ab N erreicht jedes Ende dann Soll x (1 +
  RESERVE): 22,0° für 20,0° bei 10%. Bei N 1500us reicht der Bereich bei
  10% von 950 bis 2050us und bei 50% von 750 bis 2250us. Bei N 1640us,
  dem höchsten NEUTRAL des KST, sind es 936 bis 2036us bei 10% und 680
  bis 2180us bei 50%; bei N 1360us, dem niedrigsten, 964 bis 2064us bei
  10% und 820 bis 2320us bei 50%. Über N 1360 bis 1640us und RESERVE 0
  bis 50% bleiben PULSE LOWER und PULSE UPPER in 680 bis 2320us, innerhalb
  der 500 bis 2500us der Register (`kst_limits.h`, KST_PULSE_RAW_MIN,
  KST_PULSE_RAW_MAX). Ein gelesenes NEUTRAL außerhalb von 1360 bis
  1640us, dem eigenen NEUTRAL-Bereich des KST (KST_NEUTRAL_RAW_MIN,
  KST_NEUTRAL_RAW_MAX), beendet den Lauf beim Auslesen als FAIL mit
  `NEUTRAL außerhalb 1360-1640us`, vor jedem Schreiben. Der KST hält
  seine Pulse in Schritten von 0,8us (`kst_reg.c`, CONV_PULSE), daher
  schreibt der Lauf jedes Ende zur Mitte hin gerundet: 950,4us und
  2049,6us bei N 1500us und 10%, 750,4us und 2249,6us bei 50%, 1000,0us
  und 2000,0us bei 0% bei jedem N (`servo_rauto_kst_pulses()`). Die
  Endlagensuche fährt das Servo bis zum Bereich der Reserve ab dem
  gelesenen NEUTRAL, 950us und 2050us bei N 1500us und 10%, 936us und
  2036us bei N 1640us, und zeichnet den Winkel unterwegs auf; jede Messung
  danach fährt nur 1000us, 2000us und PULS MITTE an. Die erweiterten Enden
  werden nicht gegen ein Soll beurteilt.
- SERVOPULSE ist eine Einstellung des Endlagenlaufs und wirkt nicht auf
  AUTO. AUTO schreibt an einem KST- oder Chaservo-Servo den Bereich der
  Reserve, was SERVOPULSE auch zeigt: bei RESERVE 0% sind das 1000,0 bis
  2000,0us, der Bereich von SERVOPULSE auf 1000-2000; bei RESERVE p%
  1000-2000, jede Seite um p% ihrer Spanne ab NEUTRAL geweitet.
- PULS MIN und PULS MAX des Prüfstands: Wo sie enger sind als der Bereich
  der Reserve, weitet der Lauf sie darauf, sobald das Servo die Pulse der
  Reserve hält, so in der Lesesitzung gelesen oder nach dem Pulsschreiben
  zurückgelesen. Der Bereich der Reserve sind die Pulse des Servos in
  ganzen us, PULSE LOWER abgerundet und PULSE UPPER aufgerundet. Er engt
  sie nie ein: Eine Seite, die schon weiter ist, behält ihren Wert. PULS
  MIN und MAX 1000 bis 2000us werden bei N 1500us und 10% zu 950 bis
  2050us; 900 bis 2000us werden zu 900 bis 2050us; bei N 1640us und 50%
  werden 1000 bis 2000us zu 680 bis 2180us. Die Änderung
  tritt mit dem Ende des Laufs in Kraft, bei SERVO AUS, und gilt für die
  Sitzung wie jede Änderung des Servoprofils: Das Profil steht nicht im
  NVS (nichtflüchtiger Speicher), ein Neustart setzt STANDARD PWM, 1000
  bis 2000us. Der Bericht nennt sie (`Prüfstandspulse: PULS MIN/MAX
  1000-2000 -> 950-2050us, für die Sitzung`), ebenso die dritte
  Zustandszeile nach dem Lauf mit dem Bereich, der gilt, `BERICHT
  RUDDR007.TXT, MIN/MAX 950-2050us`, eine Zeile von 40 Zeichen auf
  Englisch und Deutsch. Ein Pulsschreiben, das ein Ende abbricht, oder
  eines, das andere Pulse oder ein anderes NEUTRAL als das gelesene
  zurückliest, beendet den Lauf und weitet nichts. Mit dem weiteren
  Bereich nimmt der Endlagenlauf bei BEHALTEN die Pulse des Servos an
  (sonst verweigert er mit `Servopulse außerhalb MIN/MAX`), und LIVE fährt
  bis 2050us.
- Was ein KST- oder Chaservo-Servo mit einem Puls außerhalb von PULSE
  LOWER bis PULSE UPPER macht, ist nicht dokumentiert und nicht gemessen.
  In diesem Lauf liegen nur die äußersten Schritte der Suche, 950us und
  2050us bei N 1500us und 10%, durch die Rundung unten darüber. Der zur
  Mitte gerundete
  Bereich des Servos liegt höchstens 0,8us an jedem Ende innerhalb der
  geweiteten PULS MIN und MAX (0,4us bei N 1500us und 10%), daher sendet
  LIVE auf PULS MIN oder MAX einen Puls bis so weit jenseits von PULSE
  LOWER oder PULSE UPPER, höchstens der Schritt des KST von 0,8us.
- An einem Hitec-Servo (HITEC D-SERIE, HITEC KLASSISCH) ist RESERVE 0%:
  Das Servo hat keine Pulsregister, und der Lauf setzt nur LEFT END und
  RIGHT END. Mit SERVO auf einem Hitec-Eintrag zeigt RESERVE auf der Karte
  `RESERVE 0%`, gedimmt; ein Tippen nennt `RESERVE NUR MIT KST/CHASERVO: STELLE SIE AUF 0` im
  Alarmband und öffnet kein Tastenfeld. Die Zeile RESERVE der OPTIONEN
  zeigt 0% und ist mit `Nur KST- und Chaservo-Servos` gesperrt. Das
  gespeicherte `rud_margin` bleibt wie gesetzt und gilt wieder mit SERVO
  auf KST/CHASERVO. Der Lauf richtet 1000us und 2000us auf das Soll, und
  der Bericht zeigt `Reserve:         0%: nur KST/Chaservo, ein
  Hitec-Servo hat keine Pulsregister`.
- Jedes Soll muss über 2 x TOLERANZ liegen, um 0,001° oder mehr: Ein
  Messwert innerhalb der TOLERANZ eines solchen Zielwerts liegt mindestens
  die TOLERANZ vom Nullpunkt entfernt und gibt seiner Seite eine Richtung.
  RESERVE zählt nicht. Bei einem kleineren Soll wird das Halten
  verweigert, bevor etwas geschaltet wird, die erste Zeile der linken Karte
  und das Alarmband zeigen `ERHÖHE DIE SOLLWINKEL ÜBER 2 x TOLERANZ`, und die erste
  Zeile von BEREIT `1 FEHLT: TOLERANZ ANTIPPEN`. Keine
  Zeile von BEREIT ist dafür rot. Ein Soll von 1,0° gegen TOLERANZ 0,5°
  wird bei jeder RESERVE verweigert; TOLERANZ 0,4° startet.
- Die Karte BEREIT an der Stelle der Ausgangskarte, 380 x 374px: eine Zeile je
  Prüfung des Starts, je 30px, ein
  [Zeichen](Screens-bench-de.md#die-zeichen-einer-ready-zeile), die Bezeichnung
  und der Zustand. Der Zustand einer Zeile fasst 20 Zellen: ein Text der
  Startprüfung, der länger ist, zeigt eine eigene Kurzform, `GIEREN GESPERRT`
  für `IMU-GIEREN DRIFTET: DREHE SIE, ACHSE X ODER Y`, und das Alarmband und ein
  Tippen auf die Zeile nennen den ganzen Text. Die Kurzformen sind eine Tabelle,
  `k_tags` in `shared/ui/servo_run/servo_ready_tag.c`, für jede Karte BEREIT;
  `test_servo_ready_tags` und `test_servo_node_tags` halten jeden Text, der eine
  Zeile erreichen kann, nach seiner Kurzform auf 20 Zellen, auf Englisch und
  Deutsch. Am Port eines Servo Moduls lässt die Kurzform den Namen des Ports
  weg: `MODULSIGNAL EIN` für
  `MODUL S1: DAS MODULSIGNAL IST EIN. SCHALTE ES ERST AUS`. Die Portzeile ist
  die der Taste PORT in 20 Zellen: `GPIO 13 PORT 1 PWM AUS` steht als
  `PROG-PORT 1 PWM AUS`, und Ausgänge mit SERVO PWM nennen die Pins, die passen,
  und die Zahl der übrigen. Die Zeile der Versorgung zeigt wie beim
  Endlagenlauf: PD MINI `EIN 5.0V 2.00A` mit SET A von SUPPLY, wo ein PD mini
  das Servo speist. Die Schienenzeile unter den Zeilen nennt das Messgerät des
  Laufs mit Volt und Ampere.
- Ein Tippen auf PORT öffnet die PORT-Auswahl; auf SERVO die Auswahl
  SERVO, KST/CHASERVO, HITEC D-SERIE und HITEC KLASSISCH über der linken
  Spalte; auf BEREICH das Servoprofil, die Liste des Hubs, mit PULS MIN im
  Blick, nur bei SERVO AUS; auf einen roten NULLPUNKT mit Messwert setzt es den
  Nullpunkt; auf WINKEL die [Liste WINKELQUELLE](#winkelquelle), rot oder
  nicht; auf ein rotes MESSGERÄT öffnet es SETUP > SENSORS an dem
  INA3221, dessen Kanal
  das Ziel des Testers überwacht (sonst am ersten bestückten); auf ein
  rotes PD MINI mit `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` öffnet es die
  Einstellungen von SUPPLY bei AUSGANGSGRENZEN; auf ein grünes oder gelbes
  PD MINI das Tastenfeld von SET A. Ein Tippen auf eine andere rote oder
  graue Zeile nennt sie im Alarmband, `ZEILE: Grund`.
- 2s HALTEN: SERVO EIN + START in der Mitte der Fußleiste, 328 x 48px, grün,
  solange keine Zeile rot ist. Es startet die Startfolge
  (`shared/servo/servo_start_seq.c`, gemeinsam mit dem Endlagenlauf und
  dem automatischen Test). Das Halten blendet von grün nach gelb über und
  blinkt 300ms, wenn es auslöst.
- Die sechs Zeilen: der Schritt der Startfolge, etwa `START, SCHRITT 3 VON
  5: RÜCKMELDUNG`, oder der Puls der Endlagensuche und ihr Schritt beider
  Seiten, etwa `SUCHE 1230us: SCHRITT 28 VON 100`, oder der Schritt des
  Laufs, etwa `EINSCHWINGEN 2000us:
  SCHREIBEN 1/8, SITZUNGEN 2`, oder der Fehler der letzten Startfolge,
  oder der Grund der ersten roten Zeile, oder der Pulsbereich, mit dem
  der Lauf das Servo zurücklässt, und seine Enden nach der linearen
  Abbildung, `PULS 950-2050us: 22.0°, 22.0°`, 950us zuerst (Hitec: `PULS
  1000-2000us: 20.0°, 20.0°`); das
  Ergebnis, `BESTANDEN: 150>92, 150>92` mit dem Wert jedes Endpoints davor
  und danach, oder `NICHT BESTANDEN: Grund`; das Servo, das der Lauf
  programmiert, `SERVO KST/CHASERVO` oder `SERVO HITEC D-SERIE`, während
  er läuft und vor dem ersten Lauf; danach die Datei des Berichts, oder
  `ZURÜCKSPIELEN: KST001` nach einem NICHT BESTANDEN oder einem Abbruch, der geschrieben
  hat oder ein Schreiben unterwegs abbrach, das angekommen sein kann,
  danach PULS MIN und MAX des Prüfstands, wo der Lauf sie geweitet hat; die
  Enden der Endlagensuche ab ihrem Beginn, `UNTERES ENDE 995us, OBERES
  ENDE FREI`: das Ende in us, wo die Seite blockiert, FREI, wo sie das Ende
  der Reserve frei erreicht, `-` für eine noch nicht gesuchte Seite; das
  Nachmessen, sobald seine erste Messung vorliegt, `NACHMESSEN +0.03°,
  -0.02°, MITTE +0.05°`: 1000us, 2000us und die Mitte, jedes Ende ab seinem
  Sollwert, die Mitte ab dem Nullpunkt, `-` für eine noch nicht gemessene. Die Zeile wird
  rot bei der ersten außerhalb der Toleranz und grün, sobald alle drei
  innerhalb liegen; nach BESTANDEN, ob das Servo Strom hat
  ([Die Servoversorgung nach einem Lauf](#die-servoversorgung-nach-einem-lauf)).
- Das Servo ist die Zeile SERVO: die eigene gespeicherte Einstellung von
  RUDER AUTO (`rauto_family`), KST/CHASERVO, HITEC D-SERIE oder HITEC
  KLASSISCH, getrennt von der des Endlagenlaufs. Die Auswahl SERVO der
  Karte und die Zeile SERVO der OPTIONEN setzen sie, sonst nichts. Mit
  HITEC D-SERIE zeigt die Liste unter SERVO den Hitec-D-Empfang. An einem
  Hitec-Servo sind die Endpoints LEFT END und
  RIGHT END in den Einheiten aus [Hitec-Servos](#hitec-servos), die
  Lesesitzung schreibt keine Pulse, und ein Servo der D-Serie braucht kein
  PD mini.

Die Startfolge, jeder Schritt eine Zustandszeile und die Beschriftung des
Haltens:

| Schritt | Tut | Endet mit |
| --- | --- | --- |
| FAILSAFE LÖSEN | CLEAR an den IOmcu, wenn STATUS beim Halten FEHLER 01 und nicht FEHLER 10 zeigt: das Schreiben, das jedes Einschalten zuerst macht, bei SERVO AUS ([Arm-Latch](Safety-de.md#arm-latch)). Nur dann als Schritt 1 gezeigt | FEHLER 01 erlischt innerhalb von 500ms; noch gesetzt nach 500ms lässt den Schritt fehlschlagen |
| 1 PORT-PWM | PORT-PWM EIN, gespeichert, wenn das Ziel ein PROG-PORT ist und die Einstellung AUS | sofort |
| 2 PROG 5V oder PD MINI | PROG 5V EIN am Port des rbmod-Carriers; der Ausgang des PD mini EIN, wo es das Servo speist, mit SET V und SET A von SUPPLY, SET V die 5,0V, die START gestellt hat | sofort |
| 3 RÜCKMELDUNG | wartet, bis PROG 5V oder der Ausgang des PD mini EIN zurückmeldet, der Messwert des PD mini auf 5,0V, dann das PORT-PWM-Bit des IOmcu (das Panel setzt es nur bei SERVO AUS; der Puls selbst läuft nur bei SERVO EIN), dann auf ein INA3221-Messfenster, das nach beiden begann. Die Zeilen werden an diesem Fenster geprüft. Eine niedrige Schiene (`SERVOVERSORGUNG UNTER 3.0V ODER UNBEKANNT: SCHALTE SIE EIN`, `ZU WENIG ZUM PROGRAMMIEREN: STELLE 4.8V ODER MEHR EIN`) wird an jedem weiteren Fenster geprüft, bis die 1000ms um sind, da der Ausgang der Versorgung erst nach ihrer Rückmeldung EIN steigt; jede andere rote Zeile lässt den Schritt am ersten fehlschlagen | 1000ms ab Schritt 2 für alle drei; ein Teil ohne Rückmeldung lässt den Schritt fehlschlagen, ebenso eines, das erst nach den 1000ms zurückmeldet, oder eine Schiene, die nach 1000ms noch niedrig ist |
| 4 SIGNAL | Einschalten, wenn SERVO AUS ist | SERVO EIN innerhalb von 500ms; ein SERVO EIN, das erst nach den 500ms kommt, lässt den Schritt fehlschlagen |
| 5 START | der Lauf startet über die Prüfung der Tabelle unten | sofort |

Ein Teil, das schon EIN meldet, wird nicht erneut angefragt: ein von Hand
eingerichteter Prüfstand durchläuft dieselben Schritte. Ein fehlgeschlagener
Schritt nennt sich im Alarmband und in der ersten Zeile,
`PROG 5V FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`,
`SIGNAL FEHLGESCHLAGEN: SERVO GING IN 500ms NICHT AN. HALTE NEU`,
`FAILSAFE LÖSEN FEHLGESCHLAGEN: NACH 500ms NOCH AUSGELÖST`,
`Das Netzteil bleibt aus: Der IOmcu ist noch gestoppt. Drücke STOP, dann halte ihn 2s.`
sofort, wenn ein nach dem ON der Versorgung gelesenes FEHLER 01 PROG 5V oder den
PD mini abweist,
`Das Netzteil bleibt aus: kein Heartbeat (FEHLER 10). Prüfe STOP-Taster und Heartbeat-Leitung.`
sofort, wenn FEHLER 10 das tut,
`Das Netzteil bleibt aus: HWSTOP. Löse den STOP-Taster oder prüfe seine Leitung.`,
wenn das Band ihn als HWSTOP zeigt, `<Schritt> FEHLGESCHLAGEN: <Grund>` für eine
Zeile, die unterwegs rot wird, `<Schritt> FEHLGESCHLAGEN: ERROR LIMIT` für einen
Fehler des Prüfstands mit seinem Ort, `<Schritt> FEHLGESCHLAGEN: STOP` für ein
Tippen auf das Halten, ein STOP oder einen Touch-Verlust. Das Band des Fehlers
geht, wenn der Bildschirm verlassen wird. Eine rote Zeile nennt den Schritt
ihres Teils: eine Versorgungszeile nennt PROG 5V oder PD MINI,
`PROG 5V FEHLGESCHLAGEN: ZU WENIG ZUM PROGRAMMIEREN: STELLE 4.8V ODER MEHR EIN`
für eine Schiene, die nach der Rückmeldung von 5V EIN die 1000ms der Rückmeldung
lang niedrig bleibt; die Zeile PORT-PWM nennt PORT PWM; die Zeile SIGNAL nennt
SIGNAL. Jeder Fehler fragt SERVO AUS, PROG 5V AUS und den Ausgang des PD mini
AUS an: am Ende sind SERVO und alle Ausgänge aus. Ein Verlassen von RUDER AUTO
während der Startfolge beendet sie wie jedes Verlassen: SERVO AUS, und PROG 5V
bleibt für einen anderen SERVO-Bildschirm an, bis SERVO verlassen wird. Während
der Startfolge zeigt das Halten den Schritt in Gelb, ein Druck darauf stoppt
sie, gleich was über dem Bildschirm offen ist; während des Laufs zeigt es LAUF
BEENDEN in Rot, ein Druck beendet den Lauf sofort. Während der Startfolge nehmen
die Zeilen der linken Karte, OPTIONEN, PORT und die Karte BEREIT keinen Druck
an. Der Lauf startet mit den Einstellungen, wie sie beim Auslösen des Haltens
standen. PORT-PWM bleibt nach einem Fehler EIN, und das Bit des IOmcu mit ihm:
SERVO ist danach AUS, und der Port sendet bis zum nächsten Einschalten keinen
Puls. Die 1000ms und 500ms sind Konstanten in `servo_start_seq.h`, auf dem Host
bei 900ms und 1100ms und bei 400ms und 600ms getestet (`test_servo_start_seq`).
Auf dem Bildschirm startet ein bei 800ms zurückgemeldetes PROG 5V den Lauf,
eines bei 1100ms schlägt fehl (`test_servo_rauto_seq`): eine Rückmeldung bei
900ms lässt von den 1000ms zu wenig für das Bit des Ports und ein 50ms-Fenster
danach.

Die Zeilen sind die Prüfungen des Starts, `rauto_blocked()`
(`shared/ui/servo_run/servo_rudder_auto_ready.c`), in deren Reihenfolge; jeder Text
gehört zu genau einer Zeile (`test_servo_ready`). Eine Zeile ist rot und das
Halten grau, solange:

| Zeile | Bedingung | Text | Kurzform |
| --- | --- | --- | --- |
| PORT | PORT die Ausgänge des Prüfstands sind oder der Ausgang sonst nicht der Programmierport ist | `AUTO PROGRAMMIERT EIN SERVO AM PROG-PORT`. Vor dem Messgerät genannt: auf dem rbmod-Carrier überwacht kein Kanal die Ausgänge, bis einer als SERVO PWM zugeordnet ist | `KEIN PROG-PORT` |
| MESSGERÄT | das Messgerät nicht für den Servostrom eingerichtet, nicht erreichbar oder ohne Messfenster ist | die Zeile des Endlagenlaufs | die Kurzform des Endlagenlaufs |
| PROGRAMMER | eine Sitzung eines Programmierers den Port hält oder der Programmierer nicht im PWM-Modus ist | `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST`, `EINE PROGRAMMIERUNG HÄLT DEN PORT: VERLASSE SIE ERST` | `SERVOPROGRAMMIERUNG`, `NICHT IM PWM-MODUS` |
| PROG 5V, PD MINI, VERSORGUNG | SERVO EIN mit PROG 5V aus, ein Port hält es; eine Schiene unter 4.8V ohne PD mini; kein PD mini und kein PROG 5V, um die Versorgung eines KST/Chaservo- oder klassischen Hitec-Servos aus- und einzuschalten; ein erlaubter Bereich von SUPPLY ohne die 5.0V des Laufs | die Zeile des Endlagenlaufs; `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` für den Bereich, wobei ein Tippen auf die Zeile die Einstellungen von SUPPLY bei AUSGANGSGRENZEN öffnet. START stellt das PD mini auf 5.0V ([Die 5,0V des Laufs](#die-50v-des-laufs)). PROG 5V ist fest 5V und hat keinen Sollwert | die Kurzform des Endlagenlaufs; `5.0V NICHT ERLAUBT` |
| PORT-PWM | SERVO EIN mit dem Puls des Ports aus | `PORT-PWM AUS: ERST SERVO AUS, DANN IN OUTPUTS EINSCHALTEN`, `PORT-PWM EIN, WARTET: ERST SERVO AUS, DANN SERVO EIN` | `PWM FEHLT: ERST AUS`, `WARTET AUF SERVO AUS` |
| BEREICH | PULS MIN über 1000us, PULS MAX unter 2000us oder PULS MITTE nicht strikt zwischen 1000us und 2000us liegt | `STELLE PULS MIN AUF 1000, PULS MAX AUF 2000us` | `BRAUCHT 1000-2000us` |
| BEREICH | der Bereich, den die Befehle der Suche tragen, PULS MIN bis MAX auf den der Reserve für jedes NEUTRAL von 1360us bis 1640us geweitet und symmetrisch um PULS MITTE (`servo_rauto_cmd_range()`), reicht über 2500us oder unter 400us, die Grenzen, die ein Befehl nennen kann (LINK_CC_CEILING_US, LINK_CC_FLOOR_US). PULS MITTE 1750us bei RESERVE 10% ergibt 936-2564us | `RESERVE-BEREICH ÜBER 2500us`, `RESERVE-BEREICH UNTER 400us` | `ÜBER 2500us`, `UNTER 400us` |
| BEREICH | die PULSRATE des Profils lässt nach dem höchsten Puls dieses Bereichs weniger als seine Pause: 1000us bei STANDARD PWM, NARROW 760 und WIDE, 500us bei den Heli-Profilen, die Regel, an die die PULSRATE gebunden ist (`max_rate_for()`). STANDARD PWM bei 333Hz und RESERVE 50%: 2320us bei einem NEUTRAL von 1360us, 301Hz oder weniger. Die Rate wird nicht geändert; der Lauf lässt sie, wie sie gesetzt ist | `RESERVE: SENKE PULSRATE AUF 301Hz ODER WENIGER` | `BRAUCHT 301Hz` |
| WINKEL | die IMU-Achse Z (Gieren) gewählt ist, in 6-AXIS und in 9-AXIS: an einer BWT901CL driftet das Gieren in 6-AXIS 2,4° in 100s und bleibt in 9-AXIS 38° daneben stehen, gegen 0,5° Toleranz. Ein Tippen öffnet die Liste IMU-GIEREN, `IMU-ACHSE X NEHMEN (ROLLEN)`, `IMU-ACHSE Y NEHMEN (NICKEN)`, für einen um 90° gedrehten Sensor, dessen Achse X oder Y das Scharnier ist; eine Wahl schreibt die Einstellung und speichert sie ([IMU](IMU-de.md#die-verbindung)) | `IMU-GIEREN DRIFTET: DREHE SIE, ACHSE X ODER Y` | `GIEREN GESPERRT` |
| WINKEL | bei WINKELQUELLE NODE WINKELMODUL AUS ist oder das Modul nicht gebunden, nicht verbunden oder seine Verbindung verloren ist | `MODUL GETRENNT: SCHALTE ES EIN UND BINDE ES` | `MODUL GETRENNT` |
| WINKEL | bei WINKELQUELLE NODE das Modul das Scharnier der Modul-Achse als zu steil meldet, seine Schwerkraftkomponente unter 0,50g | `LEGE DAS MODELL MIT DEM SCHARNIER WAAGERECHT` | `SCHARNIER ZU STEIL` |
| WINKEL | bei WINKELQUELLE NODE das Modul nicht kalibriert ist, ein Versatz bis 100mg | `MODUL UNKALIBRIERT: KALIBRIERE ES AM MODUL` | `MODUL UNKALIBRIERT` |
| WINKEL | die Winkelquelle keinen Messwert liefert | `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` | `KEIN MESSWERT` |
| NULLPUNKT | kein Nullpunkt gesetzt ist | `SETZE DEN NULLPUNKT MIT DEM RUDER IN NEUTRALLAGE` | `NICHT GESETZT` |
| SIGNAL | ein anderer Lauf läuft oder ein Bericht noch geschrieben wird | die Zeile des Laufs, wie auf TEST | `TEST LÄUFT`, `SCHREIBT BERICHT`; `LIMIT RUN LÄUFT` ganz |

Eine Zeile mit einem Text, der das Halten sperrt, ist rot, auch wenn ein
anderer ihrer Texte einer ist, den das Halten erledigt: ein Bericht, der
noch geschrieben wird, steht rot auf SIGNAL, nicht `START SCHALTET EIN`.

Ein Pfeil bei SERVO AUS, vom Halten erledigt: `PROG 5V AUS: START SCHALTET SIE EIN`
(PROG 5V), `PROGRAMMIEREN: NETZTEIL AUS` (PD MINI, nur solange der INA3221 die
Schiene unter 3.0V misst: eine Schiene, die bei ausgeschaltetem Ausgang mehr
misst, wird anderweitig versorgt, und die Zeile ist rot),
`PORT-PWM AUS: SCHALTE ES IN OUTPUTS EIN` und
`PORT-PWM EIN, WARTET: ERST SERVO AUS, DANN SERVO EIN` (PORT-PWM), und
`ZUERST EINSCHALTEN` (SIGNAL, auch solange das Einschalten angefragt ist).

### Verfahren

- Jede Fahrt, die Anfahrt, die Messung, das Nachmessen und der Rückweg auf
  PULS MITTE, geht mit [der Rampe](#die-rampe-der-fahrten-eines-laufs) des
  Endlagenlaufs, 500us in 1,0s bei jeder RESERVE. Eine Zeit, die unten ab einem Befehl zählt,
  zählt ab dem letzten Puls der Rampe. BESTANDEN endet 200ms nach der
  Rückkehr auf PULS MITTE; ein STOP auf diesem Weg behält BESTANDEN, und eine
  ausgefallene Winkelquelle beendet dort nichts. Ein Winkelmodul wird nach
  einem Einschalten mit freiem Ruder angeklemmt, in den Schritten dort.
- Die Lesesitzung hält das Servo 1000ms auf PULS MITTE und fordert das
  Ausschalten an. VERBINDEN liest das Servo aus. Nur bei KST/Chaservo werden
  PULSE LOWER und PULSE UPPER auf den Bereich der Reserve ab dem gelesenen
  NEUTRAL geschrieben, wenn sie davon abweichen, 950,4us und 2049,6us bei N
  1500us und 10%. Danach folgen VERLASSEN und das Einschalten.
- Die Endlagensuche (Phase SUCHE,
  `shared/servo/servo_rudder_auto_search.c`), in jedem Lauf, vor jedem
  anderen Puls: die Suche des Endlagenlaufs (`shared/servo/servo_limit.c`)
  auf der Seite 1000us, dann auf der Seite 2000us. Jede Seite beginnt auf
  PULS MITTE, 1000ms gehalten, und geht in Schritten von 10us nach außen
  bis zum Bereich der Reserve ab dem gelesenen NEUTRAL
  (`servo_rauto_pulse_range()`): 950us und 2050us bei N 1500us und 10%,
  936us und 2036us bei N 1640us und 10%, 1000us und 2000us bei 0% und an
  Hitec. Je Schritt wartet sie 120ms und mittelt die
  Fenster des INA3221 über 80ms. Das Mittel der ersten 3 Schritte ist der
  Freistrom. Eine Stellung mit mehr als 1,8 x dem Freistrom und mehr als
  0,15A darüber ist blockiert; den zweiten und dritten Schritt prüft die Suche an der
  anderen Seite der Mitte ([Verfahren](#verfahren)), ohne Zeile im Bericht; das Ende
  der Seite ist die letzte freie
  Stellung, 25us zurück zur Mitte. Eine Seite, die bis zum Ende der
  Reserve frei ist, hat dieses Ende. Die Suche programmiert nichts. Ihr
  Schutz ist der des Endlagenlaufs, 3,0A sofort und über 1,0A für 400ms,
  neben dem des Laufs unten. Vom Beginn der Suche bis zum Ende des Laufs
  tragen die eigenen Befehle des Laufs den Bereich der Reserve als den
  Bereich eines Befehls (`servo_rauto_drive_range()`), daher erreicht der
  Pin 950us und 2050us bei 10% mit PULS MIN und MAX auf 1000 bis 2000us;
  die Ausgabeschicht hält einen Puls auf dem Bereich seines Befehls
  (`shared/outputs/servo_link.c`). PULS MIN und MAX selbst ändern sich nur
  durch das Weiten am Ende des Laufs; jeder Befehl nach dem Ende, auch
  einem frühen, trägt den Bereich des Prüfstands. Der Start wird
  verweigert, wo dieser Bereich nicht zu nennen ist (die Zeile BEREICH
  unten), daher verwirft die Ausgabeschicht ihn nie für die üblichen
  1000-2000us. Eine Strecke über 1,0A, die vor einem Halten auf 1000us
  oder 2000us begann, endet mit dem Halten: der Sucher nimmt währenddessen
  keinen Messwert, und der eigene Schutz des Laufs überwacht den Strom.
- Die erste Messung ist die der Suche. Sobald die Suche 1000us (2000us)
  oder eine Stellung dahinter frei gefunden hat, hält sie das Servo auf
  1000us (2000us) und nimmt dort den Winkel nach der Regel der Messung
  unten, gezählt ab dem Befehl von 1000us (2000us); dann geht sie weiter.
  Eine Seite, die vor 1000us (2000us) blockiert, hat ihre erste Messung
  stattdessen an ihrem gefundenen Ende (unten).
  Die Schritte von 10us lassen wenig Kriechen, und der Winkel gilt nach
  derselben Regel als eingeschwungen wie bei jeder Messung: 500ms ruhig
  und an der IMU mit den Vorgaben innerhalb 0,10° über 3,0s, spätestens
  16.000ms nach dem Befehl. Liegt PULS MITTE neben dem 10us-Raster, 1505us,
  landen die Schritte auf 1005us und 995us; sobald 995us frei gefunden ist,
  fährt das Servo auf PULS MITTE, wartet dort nach der Regel der Messung
  und fährt dann für die erste Messung auf 1000us. 1000us wird so von der
  Seite der Mitte erreicht, wie bei jeder späteren Messung (die Anfahrt
  unten). Ein blockiertes 995us beendet die Seite wie jede Blockade,
  1000us wird nie gehalten. Sind
  beide Seiten gesucht, gelten die zwei ersten Messungen wie jede Messung,
  die Seite 1000us zuerst, und der Lauf schreibt die erste Seite außerhalb
  der Toleranz, misst nach oder besteht.
- UNTERES ENDE und OBERES ENDE begrenzen jeden Puls, den der Lauf nach der
  Suche fährt; ein Puls darüber beendet den Lauf wie unten.
- Ein Ende innerhalb des Endpulses, UNTERES ENDE über 1000us oder OBERES
  ENDE unter 2000us, wird für seinen Winkel nach der Regel der Messung
  gehalten. Das Servo steht an der Blockade, hinter dem Ende, und fährt
  daher zuerst auf PULS MITTE und wartet dort wie bei einer Anfahrt.
  Schwingt er bis zur Wartezeit der Messung nicht ein, gilt der
  Winkel, den die Suche am letzten freien Schritt der Seite aufgezeichnet
  hat, und der Bericht nennt das. Dieser Winkel steht nach der linearen
  Abbildung ab dem Puls, an dem er genommen wurde, für das Ende: 3,0° bei
  1450us, 50us von einer PULS MITTE von 1500us, sind 1,5° an einem Ende von
  1475us. Der Winkel, wie das Ende ihn liest, entscheidet, nach einem
  Rückgriff der skalierte:
  - Unter SOLL - TOLERANZ hält das Gestänge das Ruder vor dem Soll an, und
    der Lauf endet mit NICHT BESTANDEN, `ANSCHLAG BEI 1225us VOR DEM SOLL`
    in der Box: kein Wert geschrieben, scheitert die Seite 1000us, bleibt
    die Seite 2000us ungesucht, jeder Ausgang aus.
  - Ab SOLL - TOLERANZ, die Grenze eingeschlossen, liegt der Anschlag
    hinter dem Soll. Die Messungen der Seite, im Hauptdurchgang wie beim
    Nachmessen, fahren das Ende statt 1000us (2000us) an, und dieser Winkel
    ist ihre erste Messung. Jeder dort gemessene Winkel steht nach der
    linearen Abbildung ab PULS MITTE für den Endpuls: x 500 / (1500 -
    1075) = x 1,176 bei einem Ende von 1075us. Das Schreiben und das
    Nachmessen beurteilen diesen Wert gegen das SOLL wie jede Messung, das
    Schreiben verkürzt also den Weg. Die Schritt- und Nachmesszeilen des
    Berichts nennen den Puls des Endes und diesen Wert. Beispiel: SOLL
    20,0°, Blockade bei 1040us, das Ende 1075us bei 25,5°: 30,0° bei
    1000us nach der Abbildung, 150 Zählwerte auf 100 geschrieben, beim
    Nachmessen 17,0° bei 1075us, 20,0° nach der Abbildung
    (`test_servo_rauto_search`).
  Das Ende liegt 25us vor der Blockade: bei 10% endet ein Servo, das bei
  970us blockiert und bei 980us frei ist, bei 1005us, innerhalb von
  1000us; eines, das bei 960us blockiert, endet bei 995us, außerhalb, und
  wird bei 1000us gemessen.
- Jede Stellung, die die Suche beurteilt hat, ist eine Zeile des
  Berichts, `1230us  0.152A  -16.20°`, und eine Zeile der CSV, höchstens
  160 (152 bei RESERVE 50%).
- Die Anfahrt: jede Messung nach der Suche fährt das Servo zuerst auf den Puls, von dem
  sie kommt, wartet dort nach ihrer eigenen Regel und fordert dann ihren
  Puls an (Phase ANFAHRT, die erste Zeile `ANFAHRT 1500us: ...`). Jedes
  Ende, im Hauptdurchgang wie beim Nachmessen, kommt von PULS MITTE; die
  Mitte des Nachmessens kommt von 2000us, wo ihre Messung davor den Winkel
  nahm, ohne eigene Anfahrt. Das Halten der Suche für eine erste Messung
  kommt ebenfalls von PULS MITTE, wo das Servo hinter seinem Puls steht
  (oben). Ein Puls wird so immer von derselben Seite erreicht: am Prüfstand am 2026-11-18 las ein Servowert 46,86° von der
  Mitte und 46,58° von 2000us, die Mitte +0,02° von 2000us und +0,35° von
  1000us. Eine Anfahrt nimmt keinen Winkel und beendet den Lauf wie eine
  Messung, wenn sie nicht ruhig wird.
- Für eine Messung wird der Endpuls angefordert. Ab 500ms nach dem
  Befehl zählt der erste Winkel, der seit 500ms ruhig ist. Mit der IMU
  ist das die Ruhezeit der Einstellung IMU-Achse allein, und der Winkel
  muss zusätzlich über die letzte IMU-Einschwingzeit innerhalb der
  IMU-Genauigkeit geblieben sein, gezählt ab dem Befehl (die
  Einschwingregel unten). Mit dem Winkelmodul sind es die Ruhezeit der
  Modul-Achse, Modul-Genauigkeit und Modul-Einschwingzeit. Liegt bis zur Wartezeit der Messung kein Winkel
  vor, endet der Lauf mit `Ruder nicht rechtzeitig ruhig`. Die Wartezeit
  ist 3.000ms nach dem Befehl; mit der IMU zusätzlich 10.000ms für das
  Kriechen des Sensors, die IMU-Einschwingzeit und das längste
  Einschwingen des IMU-Filters: 16.000ms mit den Vorgaben. Mit dem
  Winkelmodul dieselben Glieder mit den Einstellungen des Moduls:
  13.500ms mit den Vorgaben.
- Die Einschwingregel, an der IMU und am Winkelmodul (`shared/servo/servo_settle.c`). Die
  Messwerte seit dem Befehl liegen in 100ms-Fächern mit ihrem kleinsten
  und größten Winkel. Eine Messung nimmt den Winkel, sobald die Fächer,
  die vom neuesten Messwert die IMU-Einschwingzeit zurückreichen, höchstens
  die IMU-Genauigkeit überspannen. Beide sind Einstellungen unter SETUP >
  WIRELESS > IMU, für das Winkelmodul Modul-Einschwingzeit und
  Modul-Genauigkeit unter SETUP > WIRELESS > WINKELMODUL:

  | Einstellung | Schlüssel | Bereich | Schritt | Vorgabe |
  | --- | --- | --- | --- | --- |
  | IMU-Einschwingzeit | `imu_settle_s` | 0,5 bis 10,0s | 0,5s | 3,0s |
  | IMU-Genauigkeit | `imu_prec` | 0,05 bis 1,00° | 0,05° | 0,10° |
  | Modul-Einschwingzeit | `nod_settle_s` | 0,5 bis 10,0s | 0,5s | 0,5s |
  | Modul-Genauigkeit | `nod_prec` | 0,05 bis 1,00° | 0,05° | 0,10° |

  Ein Messwert, der sich seinem Endwert als e x exp(-t / tau) nähert,
  bewegt sich über ein Fenster W um e x (exp(W / tau) - 1); ein Fenster W
  innerhalb P lässt also höchstens P / (exp(W / tau) - 1) übrig. Die
  BWT901CL im 6-AXIS kriecht nach einem Servoschritt mit tau etwa 1,7s,
  der Restfehler x0,55 je Sekunde (Prüfstand 2026-11-17, 5,00V und 6,00V,
  IMU-Filter 1, 100Hz), und mit einem langsameren Ausläufer: unter 2,0s
  innerhalb 0,20° lagen Messungen 4,1s bis 6,2s nach dem Ankommen 0,14°
  bis 0,26° von dem Wert, der 10s später stand, der Messwert noch mit
  0,07°/s bis 0,1°/s in Bewegung (Prüfstand 2026-11-18, 5,0V). Die Tests
  setzen diesen Ausläufer als zweite Komponente mit tau 3,5s an. Mit den
  Vorgaben lässt die Regel höchstens 0,08° bei tau 3,5s und 0,03° bei tau
  1,7s übrig, innerhalb der kleinsten Toleranz von 0,1°. Auf den
  gemessenen Kurven, mit 100Hz in den Lauf gespeist
  (`test_servo_rauto_settle`), nimmt der Lauf den Winkel 6,5s nach dem
  Ankommen der Fläche bei einem Schritt, der überschießt und zurückkriecht
  (Mitte nach 1000us), 9,4s bei einem, der zu kurz bleibt und
  weiterkriecht (Mitte nach 2000us), 9,3s bei der Rückkehr zur Mitte und
  10,4s auf dem langsamen Ausläufer, jeweils innerhalb 0,07° vom Endwert.
  Die Ruheprüfung allein, 500ms innerhalb 0,5°, nimmt diese Winkel 0,5s
  nach dem Ankommen, 0,8° bis 2,7° vom Endwert. Der AS5600 hat kein Fenster: seine Messung ist die
  Ruheprüfung allein.
- Die Richtung einer Seite ist das Vorzeichen ihrer ersten Messung. Beide
  Seiten mit einem Vorzeichen beenden den Lauf mit `Endpoint einer Seite fehlt`.
- Eine Seite außerhalb der Toleranz bekommt Wert x Sollwert / gemessen,
  begrenzt auf den Bereich des Registers. Ein Wert, der auf den geltenden
  rundet, geht einen Zählwert zum Sollwert hin.
- Welches Register welche Seite bewegt. Ein Hitec-Servo der D-Serie mit
  CW hat LEFT END (0xB2) bei 1000us und RIGHT END (0xB0) bei 2000us, bekannt
  aus dem Lesen: die Ziellinie der D-Serie legt 1000us zwischen Ziel 400
  (0xB2) und 3000 (0xC2) (`hitec_live.h`), wie an einem D485HW gemessen. Bei jedem anderen Servo (KST/Chaservo, Hitec Classic, ein
  Servo der D-Serie mit CCW) ist die Seite nicht bekannt, und das erste
  Schreiben findet sie. Dieses Schreiben geht an das Register mit dem
  Namen der Seite (LEFT für 1000us), wenn REVERSION (Hitec: CCW) aus ist,
  sonst an das andere. Das Register hat die Seite bewegt, wenn sie in der
  Toleranz landet oder sich um mindestens die Hälfte der erwarteten
  Änderung zum Sollwert hin bewegt. Die Hälfte in die andere Richtung
  beendet den Lauf mit `Endpoint einer Seite fehlt`. Bleibt die Seite
  stehen, bekommt das andere Register den Wert, und das erste geht auf
  seinen Wert zurück. Bleibt sie wieder stehen, endet der Lauf mit
  `Schreiben bewegt 1000us-Seite nicht` oder `... 2000us-Seite nicht`. Das
  gefundene Register bewegt diese Seite, das andere die andere Seite. Eine
  Seite, die bei ihrer ersten Messung in der Toleranz liegt, bekommt kein
  Schreiben: das erste Schreiben der anderen Seite findet beide.
- Jedes Schreiben wird an seiner Wirkung gemessen. E ist die Summe der
  Änderungen, die das Modell für die Schreibvorgänge einer Seite seit dem
  letzten erwartet, das sie bewegt hat; O ist die gemessene Änderung seit
  der Messung vor dem ersten davon. Sie haben die Seite bewegt, wenn sie in
  der Toleranz landet, oder wenn |E| mindestens die Toleranz ist und O um
  mindestens |E| / 2 oder die Toleranz, je nachdem was kleiner ist, in
  Richtung E liegt. Bei 0,5° Toleranz braucht eine erwartete Änderung von
  2,4° also 0,5°, eine von 0,6° braucht 0,3°. Zwei solche Schreibvorgänge
  ohne Bewegung der Seite, Bewegungen in die falsche Richtung
  eingeschlossen, beenden den Lauf mit `Schreiben bewegt 1000us-Seite
  nicht` oder `... 2000us-Seite nicht`. Schreibvorgänge mit |E| unter der
  Toleranz werden nicht bewertet: das Rauschen der Winkelquelle hat diese
  Größe. Aus demselben Grund beendet ein einzelnes Schreiben den Lauf
  nicht.
- Jedes Schreiben ist begrenzt: der neue Wert eines Registers liegt
  innerhalb von 50% der ersten Schätzung des Modells, Wert0 x Sollwert /
  gemessen0, mit Wert0 dem Wert des Registers beim Lesen und gemessen0 der
  ersten Messung der Seite. Ein Wert darüber hinaus beendet den Lauf vor
  dem Schreiben mit `Endpoint zu weit von der Schätzung`. Beispiel: 150
  Zählwerte bei 30° und 49,5° Sollwert ergeben eine Schätzung von 247,5
  und eine Grenze von 124 bis 371.
- Jedes Schreiben ist eine Sitzung: das Servo 1000ms auf PULS MITTE
  gehalten, SERVO AUS, VERBINDEN, Schreiben und Kontrolllesen, VERLASSEN mit dem für
  diese Servofamilie nötigen Versorgungszyklus, SERVO EIN und erneutes Messen
  der Seite. Hitec-Servos der D-Serie starten bereits beim Schreiben
  selbst neu. Die Datei mit den Werten vor dem Lauf wird vor dem
  ersten Schreiben gespeichert.
- BESTANDEN: beide Seiten innerhalb der Toleranz, jede nach dem letzten
  Schreiben gemessen, und an einem programmierten Servo das Nachmessen
  innerhalb. Eine Seite außerhalb nach 8 Schreibvorgängen beendet den Lauf
  mit `8 Schreibvorgänge je Seite`.
- Das Nachmessen (Phase NACHMESSEN,
  `shared/servo/servo_rudder_auto_verify.c`): ein Lauf, der Werte oder
  Pulse des Servos geändert hat, misst 1000us, 2000us und PULS MITTE noch
  einmal, jede eine Messung mit der Einschwingregel, und endet auf PULS
  MITTE. Jedes Ende gilt gegen sein Soll, die Mitte gegen den
  Nullpunkt, innerhalb der Toleranz. Die erweiterten Enden der Reserve
  werden nicht gemessen. Alle drei werden gemessen; eine
  außerhalb beendet den Lauf mit NICHT BESTANDEN, `1000us beim
  Nachmessen außer Toleranz`, `2000us ...` oder `Mitte beim Nachmessen
  außer Toleranz`, genannt wird die erste außerhalb. Die Werte bleiben
  geschrieben, und ZURÜCKSPIELEN wird wie nach jedem NICHT BESTANDEN
  angeboten. Ein Lauf ohne Schreiben misst nicht nach: seine zwei Messungen
  liegen nach der letzten Änderung. Das Nachmessen fährt innerhalb PULS
  MIN und PULS MAX mit den 5,0V des Laufs; der Schutz unten gilt darin,
  und STOP beendet es wie jede andere Phase.
- Die Zahlen des Kriechens oben sind nach Sprüngen mit der eigenen
  Geschwindigkeit des Servos gemessen. Nach einer Rampe ist das Kriechen
  nicht gemessen; Fenster und Band der Regel sind dieselben.
- Die Dauer eines Laufs, auf den Kurven oben mit den Vorgaben der IMU und
  einem Servo, das je Seite ein Schreiben braucht
  (`test_servo_rauto_settle`): 7,6s bis 11,4s vom Befehl einer Messung bis
  zu ihrem Winkel, die Rampe eingeschlossen; eine Anfahrt 3,0s, wo das Servo schon in der Mitte
  steht, bis so lang wie eine Messung, wo es von einem Ende kommt; das
  Nachmessen 38s bis 57s; die Endlagensuche 43s bis 50s bei RESERVE 0%,
  ihre zwei ersten Messungen eingeschlossen; der ganze Lauf 141s bis
  199s.
- NICHT BESTANDEN endet wie jedes Ende mit losgelassenem Servo, SERVO AUS und
  den Versorgungen aus (siehe Schutz). Nach einem Lauf mit NICHT BESTANDEN oder
  ABGEBROCHEN, der einen Wert geändert hat, nennt die dritte Zeile der AUTO-Box,
  wie die Werte vor dem Lauf zurückkommen: `ZURÜCKSPIELEN: KST001` mit dem Namen
  der Backup-Datei, oder ohne Datei die Werte,
  `ZURÜCKSPIELEN: 150/150 900-2100us`. Der Lauf schreibt selbst keinen Wert
  zurück. Die Zeile nennt wieder den Bericht, sobald ein späteres Lesen oder
  Schreiben auf der KST- oder HITEC-Seite die Werte vor dem Lauf zeigt oder
  Werte, die der Lauf nicht hinterlassen hat; ein Lesen mit den Werten, die der
  Lauf hinterlassen hat, lässt sie stehen. Nach einem Ende mit fehlender Antwort
  auf ein Schreiben löschen sie nur die Werte vor dem Lauf.

### Schutz

Der des Endlagenlaufs, in jeder Phase:

| Bedingung | Ende |
| --- | --- |
| ein Messwert im Abstand von 1ms ab 3000mA oder an der Messgrenze abgeschnitten | ABGEBROCHEN |
| Fenstermittel über 1000mA für 400ms vor dem Sollwert minus der Toleranz | NICHT BESTANDEN, `Ruder klemmt bei x°` |
| dasselbe am Sollwert oder darüber | ABGEBROCHEN, Blockieren |
| 200ms kein Fenster | ABGEBROCHEN |
| solange der Lauf das Servo bewegt: ein Fenster ohne Schienenspannung | ABGEBROCHEN, `kein Spannungswert im Fenster` |
| solange der Lauf das Servo bewegt: die mittlere Schienenspannung eines Fensters unter 3,0V oder mehr als 1,0V neben der des ersten, ab 1000ms nach SERVO EIN: eine eingeschaltete Versorgung kann noch steigen | ABGEBROCHEN, `Netzteil oder Spannung geändert`; auf dem Rückweg nach der letzten Messung bleibt BESTANDEN |
| der Winkel über 300ms verloren oder eine zweite Lücke binnen 10s | ABGEBROCHEN, `Winkelquelle ausgefallen` |
| eine abgelehnte Sitzung oder ein Rücklesen, das vom Schreiben abweicht | ABGEBROCHEN |
| ein Ende, das die Suche an PULS MITTE findet | NICHT BESTANDEN, `Strom steigt neben der Mitte`, kein Endpunkt geschrieben |
| ein Ende, das die Suche innerhalb von 1000us oder 2000us findet, mit dem Ruder dort unter SOLL - TOLERANZ, oder ein Puls über UNTERES ENDE oder OBERES ENDE nach der Suche | NICHT BESTANDEN, `ANSCHLAG BEI 1225us VOR DEM SOLL` |
| WINKELQUELLE, IMU-Achse oder IMU-Vorzeichen geändert: der Nullpunkt wird verworfen | ABGEBROCHEN |
| STOP, SERVO AUS, SERVO verlassen, Messgerät oder Versorgung geändert | ABGEBROCHEN |

Jedes Ende lässt das Servo los, fordert SERVO AUS an und schaltet den Ausgang
der Versorgung aus; ein Lesen in der ersten Sitzung, das kein Servo findet,
fordert zuerst ein LEAVE an, damit der Port zurückkommt, und schaltet die
Versorgung aus, sobald das LEAVE vorbei ist. Während des Laufs zeigt die Zeile
SIGNAL EIN, oder AUS, solange eine Sitzung des Programmierers die Pulse aus
hält. Die zuletzt geschriebenen Werte bleiben im Servo. ZURÜCKSPIELEN auf der
Seite KST oder HITEC bringt die Werte vor dem Lauf zurück ([Die Werte vor einem
fehlgeschlagenen Lauf](#die-werte-vor-einem-fehlgeschlagenen-lauf)).

### Ergebnisse

Der Bericht RUDDRnnn.TXT und die CSV RUDDRnnn.CSV, eine Zeile je Messung,
gehen nach USER/LOGS. RUDDR, nicht RUDDER: ein 8.3-Name fasst 5 Buchstaben
und 3 Ziffern. Der Bericht nennt das Servo, den Ausgang, die Winkelquelle
und das Messgerät, eingegebene Ausschläge und Toleranz, die Reserve mit
den geschriebenen Pulsen und den erweiterten Enden nach dem linearen
Modell (`Reserve:         10%: Servopulse 950.4-2049.6us; nach dem
linearen Modell erreicht 950us 22.0°, 2050us 22.0°; nur in der Suche
angefahren`;
bei einem NEUTRAL außer 1500,0us nennt die Zeile es, `Reserve:
10% ab NEUTRAL 1640.0us: Servopulse 936.0-2036.0us; ...`), das
Pulsschreiben und PULS MIN und MAX des Prüfstands, wo der Lauf sie
geweitet hat, die Endpoints davor und
danach mit der Seite, die jeder bewegt, die Schreibvorgänge und Sitzungen,
die Backup-Datei, die Endlagensuche (ihre Regel, `Schritte: 10us ab
1500us, ...`, UNTERES ENDE und OBERES ENDE, `Unteres Ende:
blockiert bei 960us, Endpunkt 995us; frei 0.150A, blockiert 1.500A`,
`Oberes Ende:     frei bis 2050us; frei 0.150A` oder `nicht gesucht`,
für ein Ende innerhalb des Endpulses sein Winkel, `-25.50° am Ende
1075us; die Seite dort gemessen, ihre Winkel auf 1000us skaliert nach der
linearen Abbildung (x 1.176)`, dann eine Zeile je beurteilter Stellung), die Regel der Messung (`Messung: Winkel 500ms stabil,
Spanne höchstens 0.10° über 3.0s, spätestens 16000ms nach der Bewegung` an
der IMU), jede Messung mit Registerwert, Winkel und der Angabe, ob sie
innerhalb der Toleranz liegt, und das Nachmessen: eine Zeile je Messung,
`1500us  gemessen 0.05°  Soll 0.00°  innerhalb`, oder `Kein Schreiben:
Die Messungen oben gelten.` Die CSV führt die Messungen des Nachmessens
nach den Schritten, `V` in der Spalte write und die Spalte value leer,
und danach die Stellungen der Suche, `S` in der Spalte write, der Strom
in mA in der Spalte value und der Winkel in der Spalte measured. Drei
Spalten nach `within` benennen jede Zeile ohne diese Regel: `kind`
(`STEP`, `VERIFY` oder `SEARCH`), `pulse (us)` (der Puls, bei dem die Zeile
gemessen wurde) und `current (A)` (der mittlere Strom einer `SEARCH`-Zeile,
auf 1mA; in den anderen Zeilen leer). Die ersten 9 Spalten sind die von
Firmware 0.23.17 und älter, unverändert. Die letzte Spalte, `info`, hält
die Beschreibung des Laufs in der ersten Zeile und in der letzten eines
abgebrochenen Laufs den Schlüssel `end` ([Logs](Screens-bench-de.md#logs)).
LOGS liest Dateien mit 9 und mit 13 Spalten gleich:

```text
step;side (us);write;value;measured (deg);goal (deg);measured (mm);goal (mm);within;kind;pulse (us);current (A);info
1;1000;0;;30.00;27.50;50.00;46.17;0;STEP;1000;;dut=AILERON L&date=2026-11-24T10:31&fw=0.24.2-rc5&servo=DIGITAL&angle=IMU X+
7;1000;V;;27.60;27.50;46.33;46.17;1;VERIFY;1000;;
10;1500;S;150;0.00;;;;;SEARCH;1500;0.150;
```

Endpoints erscheinen so, wie die Programmierseite sie zeigt, mit der
Einheit in den Registerzeilen des Berichts (`(Zählwerte)`, `(Rohwert)`) und
in der BESTANDEN-Zeile der Box:

| Servo | Einheit | Beispiel |
| --- | --- | --- |
| Hitec D-Serie | Positions-Zählwerte, 8192 die Mitte, wie WEG auf der HITEC-Seite sie unter `ENDE LINKS (ZÄHLWERTE)` und `ENDE RECHTS (ZÄHLWERTE)` zeigt | `LEFT END (0xB2): 3351 vorher, 3466 nachher (Zählwerte)` |
| Hitec Classic | die rohe Zelle, Einheit unbekannt, wie auf der HITEC-Seite | `LEFT END (CELL 0x14): 162 vorher, 170 nachher (Rohwert)` |
| KST/Chaservo | der rohe Registerwert, Einheit unbekannt, wie auf der KST-Seite | `LEFT ANGLE:      150 vorher, 92 nachher (Rohwert)` |

Der Lauf selbst rechnet mit dem Abstand jedes Endpoints von NEUTRAL (bei
der D-Serie 8192 - LEFT END und RIGHT END - 8192); eine Funktion,
`servo_rauto_reg_of()`, macht daraus den angezeigten Wert, und ein
Host-Test hält sie gleich dem `hitec_run_to_reg()` des Schreibwegs. Der
Bericht von LIMIT RUN nennt einen Endpoint der D-Serie weiter als
Abstand von NEUTRAL.

### Weg genutzt

Nach einem Lauf steht die Karte WEG GENUTZT an der Stelle der Karte BEREIT.
Sie sagt, wie viel vom ganzen Weg des Servos das Ruder nutzt und welcher
Hebel zu ändern ist, wenn es zu wenig ist. Ein Servo, das für den größten
Ausschlag nur 44% seines Weges dreht, verschenkt Drehmoment, und das Spiel
seines Getriebes wird am Ruder zu einem größeren Winkel.

![WEG GENUTZT nach einem Lauf: 44%, zu wenig; ein Servohorn mit 0,5x der Länge oder ein Ruderhorn mit 2,0x der Länge nutzt 98%](img/de/servo-rudder-auto-travel-rbmod.png)

| Teil | Zeigt |
| --- | --- |
| `44% ZU WENIG` | den Anteil der Seite, die mehr nutzt. 80% bis 100% ist GUT, weniger ZU WENIG. Über 100% ist das Soll nicht zu erreichen: SOLL NICHT ERREICHT |
| `1000us 20.0° VON 45.0°` | das Soll und den Winkel, den das Ruder beim ganzen Weg des Servos erreicht; rechts der Anteil dieser Seite |
| SERVOHORN, RUDERHORN | den Faktor je Hebel für sich und den Anteil, den das Ruder danach nutzt. Ändere einen davon, nicht beide |
| VOLLER WEG | den Endwert eines KST- oder Chaservo-Servos, der für den ganzen Weg steht, 50 bis 255, vorgegeben 150 (Einstellung `rud_full`). Ein Tippen öffnet das Tastenfeld. Der Weg eines Hitec-Servos gilt WIE GELESEN |
| BEREIT | zurück zur Karte BEREIT. WEG, über GRAFIK, zeigt WEG GENUTZT wieder |

Die Karte schaltet nichts. Sie geht beim nächsten Start und solange der
Prüfstand eingeschaltet ist. Die Zahlen kommen aus den beiden ersten
Messungen des Laufs, vor seinem ersten Schreiben:

```text
Anteil einer Seite = Soll x gelesener Wert / (gemessener Winkel x VOLLER WEG)
k = sin(Soll x (1 + RESERVE)) / sin(voller Winkel x (1 + RESERVE))
Servohorn = k, aufgerundet auf 0,1
Ruderhorn = 1 / k, abgerundet auf 0,1
```

Die Seite mit dem größeren k entscheidet, so verliert keine Seite ihr Soll.
RESERVE kürzt sich im Anteil heraus: Sie weitet Soll und Weg gleich. Ein
gelesener Wert über VOLLER WEG gilt als ganzer Weg. Ein Hebel, dessen Faktor
auf 1,0 gerundet wird, oder ein Servohorn über 9,9x gibt keinen Rat.

| Soll | Voller Winkel | Genutzt | Servohorn | Danach | Ruderhorn | Danach |
| --- | --- | --- | --- | --- | --- | --- |
| 20° | 45° | 44% | 0,5x | 98% | 2,0x | 98% |
| 20° | 30° | 67% | 0,7x | 98% | 1,4x | 96% |
| 12° | 45° | 27% | 0,4x | 75% | 3,3x | 99% |
| 20° | 18° | 111% | 1,2x | 92% | 0,9x | 100% |

Lass RUDER AUTO nach der Änderung noch einmal laufen: Es misst das neue
Gestänge und schreibt die Endpoints, die zu ihr passen.

Der Bericht führt dieselben Zahlen unter `GESTÄNGE`, und die Zelle `info`
der CSV in der ersten Zeile den Schlüssel `linkage`, zum Beispiel
`linkage=44% arm 0.5x horn 2.0x full 150`, wo er in die 208 Bytes der Zelle
passt. Ein Lauf, der endete, bevor beide Seiten gemessen waren, an einem
Anschlag vor dem Soll oder mit beiden Enden auf einer Seite des Nullpunkts,
hat weder Karte noch Zeilen. Ein Lauf, der später nicht bestand, hat beides.

### Grenzen

- Das Modell ist linear: der Ausschlag am Endpuls gilt als proportional zum
  Wert des Endpoints ab dem Nullpunkt der Fläche. Ein nicht lineares Servo kann mehr Schreibvorgänge benötigen oder den
  Zielwert verfehlen. Der Lauf misst nach jedem Schreiben.
- Eingegeben werden Grad; ein Soll in mm an der Hinterkante nicht.
- Eine Messung des Nachmessens außerhalb der Toleranz beendet den Lauf mit
  NICHT BESTANDEN; der Lauf schreibt danach keine Korrektur. Eine Seite,
  die der Hauptdurchgang um weniger als den Restfehler der Einschwingregel
  (0,08° mit den Vorgaben auf dem langsamen Ausläufer der BWT901CL)
  innerhalb der Toleranz nahm, kann beim Nachmessen außerhalb liegen.
- WEG GENUTZT nimmt ein Gestänge an, das in Mittelstellung rechtwinklig auf
  beiden Hebeln steht. Mit einem anderen Winkel ist der Faktor eine
  Schätzung; der nächste Lauf misst. Welchen Winkel ein KST-Servo beim
  Endwert 150 erreicht und ob er darüber noch wächst, ist nicht gemessen.
- Die Zahlen der Einschwingregel stammen von einem Sensor, einer BWT901CL
  im 6-AXIS mit IMU-Filter 1, an einem Aufbau, an zwei Tagen. 9-AXIS,
  IMU-Filter über 1 am Prüfstand und andere Sensoren sind nicht gemessen.
  Das tau von 3,5s des langsamen Ausläufers ist an 12 Vergleiche
  angepasst, keine gemessene Kurve. Ein Sensor, der langsamer kriecht,
  kann mehr als 0,1° übrig lassen; eine längere IMU-Einschwingzeit deckt
  das ab.
- Ein Servo der D-Serie hält bei 1000us nach dem Zielmodell aus
  `hitec_live.h` bei 76,9% des Wegs zu seinem Endpoint an; das ist nicht
  gemessen, der Lauf misst nach jedem Schreiben. Die Zuordnung der
  D-Serie an einem CCW-Servo ist nicht gemessen; der Lauf findet sie beim
  ersten Schreiben.
- Eine Drift der Winkelquelle in Richtung der erwarteten Änderung sieht
  aus wie eine bewegte Seite. Eine BWT901CL im 6-Achs-Modus auf Gieren
  driftet 2,4° in 100s (ein Lauf am Prüfstand). Ein Register, das auf
  so einer Messung gefunden wurde, wird an den folgenden Schreibvorgängen
  gemessen: 2 ohne Bewegung der Seite beenden den Lauf. Eine Drift, die
  mit jedem Schreiben Schritt hält, wird nicht erkannt.
- Die Grenze von 50% um die erste Schätzung ist gewählt, nicht gemessen.
  Sie ist weiter, als ein Servo braucht, das dem Modell folgt: mit den
  Zahlen von Lauf 2 am Prüfstand (LEFT END 4726, erste Messung 50,02°,
  Sollwert 49,5°) reicht sie von 2339 bis 7015, und das letzte Schreiben
  dieses Laufs, 6627, liegt darin.

## S.BUS-Servos

OUTPUTS belegt einen Pin als S.BUS (Rahmen alle 14.000us, 71Hz) oder S.BUS
FAST (alle 7.000us, 143Hz); der Pin trägt bis zu 8 Servos, jedes auf einen der
S.BUS-Kanäle 1 bis 8 eingestellt ([Screens](Screens-setup-de.md#outputs),
[Carrier](Carrier-de.md#sbus-servos-an-j2)). Bei ZIEL OUTPUTS und mit den
Ruder-Pins als S.BUS belegt enden die OPTIONEN-Listen von LIVE und SWEEP in
einem S.BUS-Block:

| Zeile | Wert |
| --- | --- |
| S.BUS | Rate der Leitung und die Zähler des IOmcu, `71Hz  1234 Rahmen  0 nicht gesendet`, etwa einmal je Sekunde gelesen, modulo 65536; `71Hz  Rahmen nicht gelesen`, solange sie fehlen |
| S.BUS-Servo | S.BUS 1, S.BUS 2, S.BUS 3, S.BUS 4, S.BUS 5, S.BUS 6, S.BUS 7 oder S.BUS 8, S.BUS 1 voreingestellt: der Kanal, den die Seite ansteuert |
| S.BUS-Skala | FUTABA, FRSKY oder RADIOLINK, FUTABA voreingestellt: wie der Puls jedes Kanals zum rohen Zählwert des Frames wird ([Skala](Receivers-de.md#skala)); mit den anderen Zeilen der Liste gespeichert, ab Link 4.56; die Zeile nimmt eine Änderung nur bei SERVO und MOTOR AUS an (sonst `Nur bei SERVO und MOTOR AUS`). Ein IOmcu vor 4.56 sendet FUTABA, was die Zeile auch hält, und die S.BUS-Zeile lautet dann `NUR FUTABA-SKALA: AKTUALISIERE DEN IOMCU (4.56) FÜR MEHR` |
| S.BUS CH17, S.BUS CH18 | AN oder AUS; bei jedem Start AUS |

![Die Liste von LIVE mit einem S.BUS-FAST-Ausgang](img/de/servo-sbus-settings.png)

LIVE, SWEEP und FREIGEBEN steuern den Kanal, den S.BUS-Servo nennt: eine
Position geht an diesen Kanal der Bank, und der Sweep, sein Hold und sein Resume
laufen allein auf diesem Kanal, weil das Panel das Servo in `SERVO` der
SBUS_CTL-Page des IOmcu schreibt ([S.BUS-Ausgang](Link-de.md#sbus-ausgang)). Die
anderen 7 Kanäle der Leitung behalten, was sie haben, 1500us, bis sie
angesteuert werden. Ein Release stellt alle 8 zurück. Solange S.BUS gebunden
ist, ist kein PWM-Ausgang gleichzeitig gebunden, außer einem COPY-S.BUS-Pin, der
den Puls des Kanals trägt, den S.BUS-Servo nennt, wenn er diesen Kanal kopiert.
Die Liste öffnet nur bei SERVO AUS, das Servo wird also bei SERVO AUS gewählt.
Die beiden Flag-Kanäle sind die Bits 0 und 1 des Flag-Bytes des Rahmens; sie
gehen sofort zum IOmcu und dann alle 1.000ms
([S.BUS-Ausgang](Link-de.md#sbus-ausgang)).

Eine Position, ein Sweep, ein Hold und ein Resume gehen erst zum IOmcu, wenn
es `SERVO` mit dem Servo bestätigt hat, das der Befehl nennt: Nach jedem
Schreiben von `SERVO` liest das Panel das Register zurück, und was das IOmcu
liefert, ist der bestätigte Wert; ein Schreiben, dessen Antwort verloren ging,
abgelehnt wurde oder nie ankam, lässt den Wert unbekannt, bis ein Lesen ihn
liefert, und ein früher gesendeter Sweep würde das Servo bewegen, das das IOmcu
noch hält. Bis dahin wartet der Befehl und
wird alle 100ms erneut versucht. Kommt die Quittung nicht innerhalb von
2.000ms, wird der Befehl verworfen, ein Sweep erscheint als abgelehnt und das
Band zeigt `Kein Befehl gesendet: IOmcu bestätigte das S.BUS-Servo nicht in 2s. Versuche es neu.` Nach einem Neustart des IOmcu steht `SERVO` dort auf 0, und
Befehle warten, bis es wieder geschrieben ist. Ein Release geht sofort.

Der Puls des Rads ist der S.BUS-Wert in der Skala, die die Zeile S.BUS-Skala
nennt, FUTABA voreingestellt (1024 ist 1500us, 0,625us je Zähler): 1000us sind
roh 224 und 2000us roh 1824; in FRSKY ist 1500us roh 992 (1000us 192, 2000us
1792), in RADIOLINK roh 1023 (1000us 191, 2000us 1854). Eine Änderung der Zeile
bewegt jedes Servo an der Leitung ohne Befehl, um 20us von FUTABA zu FRSKY und
um bis zu 39us von FRSKY zu RADIOLINK (bei 2000us), und wird deshalb nur bei
SERVO und MOTOR AUS angenommen: die Zeile ist bei SERVO oder MOTOR EIN gehalten,
der IOmcu beantwortet eine geänderte Skala dann mit BUSY, und eine Skala, die
sich im Betrieb anders geändert hat, geht mit dem ersten Durchlauf nach dem
Ausschalten hinaus; sie wirkt ab dem nächsten Frame. Bei SERVO AUS wird nichts
gesendet; STOP, ein Fehler und eine verlorene Verbindung beenden die Rahmen nach
dem laufenden, der höchstens 3.000us dauert, und die Servos halten ihre Position
oder folgen ihrem eigenen Failsafe, den sie selbst festlegen. TEST, LIMIT RUN
und RUDER AUTO messen über die PWM-Servoschiene und kennen kein S.BUS-Servo: mit
S.BUS belegt senden sie an den Kanal, den S.BUS-Servo nennt, und messen nichts,
was das S.BUS-Servo tut. Welche Perioden und welche Flag-Bit-Positionen ein
Servo annimmt und wie ein Servo auf die 20Hz-Positionsupdates des Panels
antwortet, ist nicht gemessen.

## Sweep und TEMPO

SWEEP auf der Seite SWEEP von SERVO fährt das Servo die Kurve aus deren
OPTIONEN ab, mit deren Tempo in Hz über deren Bereich, an jedem Ende für
die Haltezeit gehalten. Bereich und Haltezeit sind je eine Einstellung mit
der Liste von TEST.
TEMPO auf der rechten Karte begrenzt, wie schnell sich der Ausgang bewegen
darf. Ist TEMPO langsamer als die schnellste Änderung, die die Kurve
verlangt, bestimmt TEMPO die Bewegung statt der Kurve, und die Zeile von
TEMPO lautet in der Warnfarbe TEMPO BEGRENZT DEN SWEEP
([Bildschirme](Screens-bench-de.md#servo)).

Die schnellste Änderung, mit f der Rate von SWEEP in Hz und A der
Amplitude in Grad (BEREICH des Wegs zu beiden Seiten von PULS MITTE):

| KURVE | Schnellste Änderung | Wo |
| --- | --- | --- |
| Rechteck | ein Sprung | bei jedem Wechsel des Endes |
| Sinus | 2 pi f A | durch die Mitte |
| Dreieck | 4 f A | überall |

TEMPO unter 100% erlaubt 3,6 Grad/s je Prozent: 36 Grad/s bei 10%,
356,4 Grad/s bei 99%. Bei 100% wird der Befehl nicht verlangsamt, und
nichts wird begrenzt. Ein Rechteck ist bei jedem TEMPO unter 100%
begrenzt. Haltezeit beeinflusst diese Grenze nicht: Sie verlängert die Pausen an
den Enden, nicht die Bewegung dazwischen. Die Zeile folgt den Einstellungen, vor dem Druck auf SWEEP und
während er läuft. `sweep_slew_limited()` in `shared/servo/servo_sweep.c`
entscheidet das, in den Befehlseinheiten, in denen der IOmcu die Rampe
fährt.

| Seite SWEEP | A | Schnellste Änderung | Verschwindet ab TEMPO |
| --- | ---: | ---: | ---: |
| Sinus, 0,5Hz, BEREICH 80%, WEG +/-90 Grad | 72 Grad | 226 Grad/s | 63% |
| Dreieck, 0,5Hz, BEREICH 80%, WEG +/-90 Grad | 72 Grad | 144 Grad/s | 40% |
| Rechteck, beliebig | beliebig | ein Sprung | 100% |

Die Zeile verschwindet, wenn TEMPO steigt oder TEMPO (die Rate) oder
BEREICH auf der Seite SWEEP sinkt.

Die Warnung vergleicht die angeforderte Kurve mit TEMPO. Ein Servo,
das langsamer als beide Vorgaben läuft, kann den tatsächlichen Sweep
ebenfalls begrenzen. Die Warnung verwendet jedoch keine Messung des
Hornwinkels.

PAUSE, der Sweep-Knopf während ein Sweep läuft, hält den Ausgang dort, wo
er gerade steht, und der Knopf heißt PAUSIERT, gefüllt in der Warnfarbe.
Ein Tippen auf PAUSIERT setzt den Sweep ab der Phase fort, an der er
angehalten wurde, bei einem IOmcu mit Protokoll 4.6; ein älterer
startet die Kurve von vorn. Ein angehaltener Sweep ist der Moment, TEMPO zu
erhöhen: die Pause bleibt, und das Fortsetzen läuft mit der neuen Rate.

## Gelabelte Servos: Ablage

Mit einem aktiven gelabelten Servo gehen dessen Läufe in einen eigenen
Ordner, `Servos/<id>`, zum Beispiel `Servos/KST_X10-0000A`. Eine ID ist ein
Präfix von 1 bis 17 Zeichen, ein `-` und eine Seriennummer von 5 Zeichen
`00000` bis `ZZZZZ`. Das aktive Servo setzen NEUE ID, eine Wahl aus den 6
neuesten IDs der Karte, ein Scan seines Labels oder seine getippte ID; nach
einem Neustart ist keines aktiv.

### Zeilen SERVO-ETIKETT

![Die Zeile SERVO-ETIKETT am Ende der Liste des Hubs](img/de/servo-label-dut.png)

![Die Liste SERVO-ETIKETT](img/de/servo-label-rows.png)

![Die Auswahl von SERVO-ID: KEINE, die 6 neuesten IDs der Karte und ID TIPPEN](img/de/servo-label-pick.png)

Jede SERVO-Liste mit Name des Prüflings (die des Hubs, von LIVE, TEST, LIMIT RUN
und RUDER AUTO) hat eine Zeile SERVO-ETIKETT. Ihr Wert ist die ID des aktiven
Servos oder `KEINE`. Ein Tippen öffnet an ihrer Stelle die Liste SERVO-ETIKETT,
von allen fünf dieselbe; das Home-Feld führt zurück zu der Liste, aus der sie
kam, an dieselbe Stelle. Von jeder aus ist DRUCKEN zwei Tipps entfernt. Die
fünf Zeilen stehen auf einer Seite:

| Zeile | Wert | Ein Tippen |
| --- | --- | --- |
| ID-Präfix | das Präfix, das NEUE ID nimmt (`srv_pfx`, vorgegeben `SERVO`) | die Namenstastatur, höchstens 17 Zeichen; Leerzeichen an den Enden fallen weg, innen bleiben sie; OK fordert sofort ein Speichern an |
| SERVO-ID | die ID des aktiven Servos oder `KEINE` | eine Auswahl von bis zu 8 Zeilen zu 52px: `KEINE`, die 6 neuesten IDs der Karte, `ID TIPPEN` |
| NEUE ID | `NÄCHSTE` und die ID, die NEUE ID macht, `NÄCHSTE KST_X10-00008` | die nächste ID, ihr Ordner und dieses Servo aktiv |
| Name des Prüflings | der Name, eine Einstellung mit den anderen Listen | die Namenstastatur |
| DRUCKEN oder NOCHMAL DRUCKEN | der Name des gebundenen Druckers; Phase und Fortschritt des Auftrags; `GEDRUCKT, 293 ÜBRIG` oder der Fehler | das Etikett des aktiven Servos auf dem gebundenen Drucker |

- `KEINE` löscht das aktive Servo; eine ID der Liste macht es als Wahl
  aktiv. Eine offene Liste behält die IDs, die sie zeigt, während der
  Durchgang der Karte sich erneuert: ein Tippen nimmt die gezeichnete ID,
  und eine ID, die die Karte beim Tippen nicht unter ihren 6 neuesten hat, wird
  mit `NICHT MEHR AUF DER KARTE: wähle neu` abgelehnt.
- Die Zeilen zeichnen sich neu, wenn sich das Servo oder die IDs der Karte
  außerhalb der Liste ändern: die Antwort auf NEUE ID, ein Scan.
- `ID TIPPEN` öffnet die Namenstastatur mit dem gespeicherten Präfix und
  seinem `-`, für ein Servo, dessen Etikett nicht zur Hand oder nicht
  lesbar ist. Die Tastatur nimmt 23 Zeichen. OK macht Kleinbuchstaben
  in der genommenen ID groß und kürzt nichts; eine abgelehnte Eingabe
  bleibt im Feld, wie getippt. Eine Eingabe, die keine ID ist, wird auf der
  Tastatur abgelehnt, die offen bleibt; ihre Zeile nennt die verletzte
  Regel:

  | Verletzte Regel | Zeile |
  | --- | --- |
  | nichts vor dem letzten `-` | `Gib vor dem - einen Präfix ein` |
  | nach dem letzten `-` nicht 5 Zeichen aus `0-9`, `A-Z` | `5 aus 0-9, A-Z nach dem letzten -` |
  | ein Zeichen außer `A-Z`, `0-9`, Leerzeichen, `-`, `_`, `.` | `Präfix: A-Z, 0-9, Leerzeichen, - _ .` |
  | ein Leerzeichen am Rand, ein `.` vorn | `Entferne Leerzeichen am Rand, . vorn` |

  Eine angenommene ID läuft genau wie eine gescannte Zeile (Screens-de.md,
  Servo-Chip): dieselben Hinweise, dieselbe Ablehnung während eines Laufs,
  Name des Prüflings aus dem neuesten Lauf eines bekannten Servos und `NEU AUF
  DIESER KARTE` für eine ID, die die Karte nicht hat; ihren Ordner legt
  ihr erster Lauf an. Der Kasten des Chips sagt, dass die ID getippt
  wurde. Eine getippte ID fällt nie als Wiederholung weg.
- SERVO-ID und NEUE ID sind gesperrt, solange ein Lauf das aktive Servo
  hält: `LAUF AKTIV: der Lauf behält sein Servo bis zum Ende`. NEUE ID ist
  von ihrem Tippen bis zur Antwort der Karte mit `NEUE ID LÄUFT: die Karte
  antwortet` gesperrt, und gesperrt, ihr Wert leer, mit `KEINE KARTE, keine ID zu zählen: lege eine ein`
  (keine Karte oder ein Durchgang durch `Servos`, der nicht bis zum Ende
  las), `KEINE FREIE ID, ZZZZZ ist belegt: ändere den ID-Präfix`, `PRÄFIX BEGINNT MIT .:
  ID-Präfix ändern` und `Dieser ID-Präfix geht nicht: nimm A-Z, 0-9, Leerz., - _ .` für ein Präfix mit einem anderen Zeichen.
- DRUCKEN druckt das Etikett des aktiven Servos auf dem Drucker, der in
  SETUP > WIRELESS > DRUCKER gebunden ist (Screens-setup-de.md, WIRELESS: der
  Etikettendrucker): den QR-Code der ID, die ID und den Namen des Prüflings, gesetzt für
  die Rolle, die der Drucker meldet. Die Zeile heißt NOCHMAL DRUCKEN,
  für ein Servo, dessen Etikett in dieser Sitzung gedruckt wurde, gleich
  welches Servo beim Ende des Auftrags aktiv war (das Panel behält die
  letzten 8 gedruckten IDs), und für ein Servo, dessen ID von seinem
  Etikett kam, gescannt oder getippt; das Tippen ist dasselbe. Ein Etikett gilt als gedruckt, wenn
  der Etikettenzähler des Druckers um 1 fällt.
- Die Druckerdatei steuert den Auftrag: Verbindung, Rollengrenzen,
  Etikettengeometrie, Bilddatenstrom, Befehle, Antworten und Schritte
  ([protocols/printers/README.md](../protocols/printers/README.md)). Die
  Engine in `protocols/prnengine` führt sie aus. Die Firmware enthält die
  Datei des T50M Pro, `supvan-t50m-pro.prn`, einkompiliert und beim Start
  mit demselben Leser gelesen wie jede andere Druckerdatei. Weitere Dateien
  liegen auf der Karte in `BENCH/PRINTER/CONF`; die Treiber-Zeile in SETUP >
  WIRELESS > DRUCKER nennt die genutzte Datei
  ([Druckerdateien für Etikettendrucker](Printers-de.md)). Das
  Druckerbündel des Release enthält außerdem `orgsta-s001.prn` für den
  ORGSTA S001, dessen 12mm breite Etiketten das schmale Layout nehmen, den Code mit 3 Punkten je Modul
  ([Drucker mit einer Datei](Printers-de.md#drucker-mit-einer-datei)).
- Der Wert von DRUCKEN folgt dem Auftrag ab dem Tippen: `VERBINDET`,
  `LIEST ROLLE`, `BAUT ETIKETT`, `SENDET 3/5`, `DRUCKT`, `PRÜFT ZÄHLER`,
  dann `GEDRUCKT, 293 ÜBRIG` oder der Text des Fehlers, der auch ins Band
  geht. Das Ergebnis bleibt bis zur nächsten Anfrage oder bis ein anderes
  Servo aktiv ist; ein Auftrag, der bei geschlossener Liste endet, zeigt
  es beim nächsten Öffnen. Im Leerlauf nennt der Wert den gebundenen
  Drucker.
- DRUCKEN ist gesperrt, der Grund in seiner Hilfezeile: ohne aktives Servo
  (`KEINE SERVO-ID: wähle, tippe oder erstelle oben eine`), ohne gebundenen
  Drucker (`KEIN DRUCKER GEBUNDEN: binde einen in SETUP auf WIRELESS`), während
  einer Anfrage oder Druckersuche
  (`DRUCKER BELEGT: warte, bis die letzte Anfrage endet`), bei SERVO oder MOTOR
  EIN oder während ein Lauf das Servo hält
  (`KEIN DRUCK BEI SERVO/MOTOR EIN ODER IM LAUF: schalte aus`) und während eines
  Geräte-Updates (`UPDATE LÄUFT: nach dem Update drucken`). Ein Auftrag wird
  nicht über die Zeile gestoppt; `print stop` auf der Konsole stoppt ihn.

![DRUCKEN nennt den gebundenen Drucker](img/de/servo-label-print.png)

![Ein Etikett in SENDET, DRUCKEN gesperrt](img/de/servo-label-printing.png)

![Das Etikett gedruckt: NOCHMAL DRUCKEN](img/de/servo-label-printed.png)

- SERVO-ETIKETT ZURÜCKSETZEN setzt ID-Präfix auf die Vorgabe. Der Name des
  Prüflings und das aktive Servo bleiben.
- Die Zeilen der Debug-Konsole unten tun dasselbe wie die Zeilen.

| Lauf | Datei in `Servos/<id>` | Bericht |
| --- | --- | --- |
| LIMIT RUN | `limit run_NNN.csv` | `limit run_NNN.txt` |
| RUDER AUTO | `rudder auto_NNN.csv` | `rudder auto_NNN.txt` |
| AUTOMATISCHER TEST | `automatic test_NNN.csv` | `automatic test_NNN.txt` |
| ein Lauf mit SERVO EIN aus LIVE, SWEEP oder RUDER | `servo run_NNN.csv` | keiner |

- NNN zählt je Art von 000 bis 999: eins über der höchsten Nummer, die
  diese Art als CSV oder Bericht hat. Eine Lücke wird nicht gefüllt. Ein
  Bericht teilt die Nummer seiner CSV; ein LIMIT RUN ohne beurteilte
  Stellung nimmt für den Bericht allein die nächste Nummer.
- Ein Test nimmt sein Servo bei START, ein SERVO-Lauf beim Einschalten,
  und behält es bis zur letzten Datei. Solange ein Lauf es hält, wird ein
  neues Servo abgelehnt.
- Der Inhalt jeder Datei ist der desselben Laufs in einem Log-Ordner. Die
  Zelle `info` trägt den Schlüssel `id`, und jeder Bericht hat unter dem
  Prüfling die Zeile `Servo-ID:`.
- Eine Art, die 999 enthält, nimmt keinen weiteren Lauf: der Lauf geht
  ohne Aufzeichnung weiter, und das Band meldet `999 ist für LIMIT RUN belegt: Lauf nicht aufgezeichnet. Lösche die Datei in FILES.` Die 3 anderen Arten dieses Servos
  zählen weiter.
- Testaufzeichnungen und Auto-Aufzeichnungen entscheiden weiter, ob ein Test oder ein
  SERVO-Lauf eine Datei schreibt.
- LIMIT RUN, RUDER AUTO, der AUTOMATISCHE TEST und ZUR MITTE eines Modells schalten
  SERVO und die Versorgung selbst ein und beginnen keine
  Auto-Aufzeichnung: keine `servo run_NNN.csv`, `SERVOnnn.CSV` oder
  `SUPPLnnn.CSV` vom ersten Schritt des Haltens bis zu SERVO AUS und zur
  abgeschalteten Versorgung nach dem Ende, für die Versorgung höchstens
  2000ms. Eine offene endet dort. Mit Testaufzeichnungen AUS hinterlassen diese Läufe
  keine Datei; ZUR MITTE schreibt nie eine. Das gilt auch für einen
  Lauf, den MODELL startet. Am Anschluss eines Servo Moduls gehört
  der Prüfstand nicht dem Lauf: seine Auto-Aufzeichnungen, etwa
  `SUPPLnnn.CSV`, laufen weiter. Ein LIMIT RUN oder RUDER AUTO dort schreibt
  bei Auto-Aufzeichnungen EIN auch das Log des Moduls,
  `RSRVnnn.CSV` im Ordner Auto-Aufzeichnungen: eine Zeile je Fenster des
  Moduls ([Format](#log)).
- Ohne aktives Servo geht jeder Lauf in seinen Log-Ordner,
  `ATESTnnn.CSV` und so weiter.
- Ein Scan eines Servos mit Läufen auf der Karte setzt den Namen des Prüflings aus seinen
  Läufen ([Seiten](Screens-de.md#servo-chip)).
- Die Ergebniskarten zeigen den Namen, den der Logger schrieb, und GRAFIK
  öffnet diese Datei in diesem Ordner. Ein Ordner fasst bis zu 31 Zeichen,
  daher öffnet sich jede ID bis 23 Zeichen vollständig.
- NEUE ID bildet die nächste ID aus ID-Präfix (`srv_pfx`, Vorgabe `SERVO`)
  und der höchsten Seriennummer auf der Karte unter jedem Präfix und legt
  den Ordner sofort an: zwei NEUE ID ergeben zwei IDs. Eine neue Karte
  beginnt bei `00000`; bei `ZZZZZ` wird NEUE ID abgelehnt. Die Karte ist der
  einzige Zähler: eine zweite Karte zählt für sich.

Zeilen der Debug-Konsole (Build `RCBENCH_PANEL_CONSOLE`):

| Zeile | Wirkung |
| --- | --- |
| `servo` | das aktive Servo, die ID-Ordner der Karte, die nächste Seriennummer, die 6 neuesten IDs, die Zeit des Durchlaufs in ms, der zuletzt abgelegte Lauf |
| `servo new` | NEUE ID mit ID-Präfix; die Konsole nennt die ID oder den Grund, warum keine entstand |
| `servo id KST_X10-0000A` | diese ID aktiv, wie eine Wahl |
| `servo none` | kein Servo aktiv |

Die Konsole gibt auch den Durchlauf von `Servos` aus (`servo ids: 12
folders, walk 40ms`) und jede Nummernvergabe in einem Servo-Ordner mit
ihrer Zeit in us. Nicht gemessen: der Durchlauf von 1.000 ID-Ordnern und
die Anlegezeit in einem Ordner mit 999 Läufen einer Art.

<a id="servo-node-die-kanäle-des-servomoduls"></a>

## SERVO MODUL: die Kanäle des Servo Moduls

SERVO MODUL zeigt die 9 Kanäle, die Schiene und die 9 Portschalter des
Servo Moduls ([Servo Modul](Nodes-servo-de.md)) über Bluetooth LE (Low
Energy). Der Bildschirm öffnet von der letzten Kachel des SERVO-Hubs. Die
Zeile der Kachel nennt das gebundene Modul und seine Verbindung
(`rcbench-srv-5B20 RAIL ON`, das Wort aus SETUP > WIRELESS), oder das Wort
allein, wenn beide breiter als die Kachel sind. Die Kachel ist grau mit
`KEIN SERVO MODUL GEBUNDEN`, solange Servo Modul in SETUP > WIRELESS AUS ist
oder kein Modul gebunden ist; ein Tippen nennt dann den Grund. Das Home-Tag
führt zurück zum Hub.

![Der SERVO-Hub mit gebundenem Servo Modul](img/de/servo-hub-node.png)

Der Bildschirm zeigt die Werte so, wie das Modul sie sendet:

| Paket | Takt | Inhalt |
| --- | --- | --- |
| `RCNODE_T_SRV_WIN` | alle 50ms, solange SERVO MODUL oben ist, sonst alle 100ms | je Kanal: Puls ein und aus, Mittel und Höchstwert des Stroms im Fenster, mittlere Portspannung; die Quellen; das Ende des letzten Kanal-Writes |
| `RCNODE_T_SRV_PASS` | alle 500ms | je Eingang: Periode, fehlende Frames, Frames; Glitches aller Eingänge |
| `RCNODE_T_SRV_PW` | alle 100ms ab dem ersten Öffnen von SERVO MODUL bis zum Ende der Verbindung | der Sollwert, STATE, REASON und CHECK von Board 4, PORT_WANT, BEC, das Ende des letzten EIN |
| `RCNODE_T_SRV` | alle 100ms | der Zustand des Moduls, die Schiene, VIN, PORT_ON, FITTED, TRIPPED |

Ein Kanalwert, der älter als 300ms ist, zeigt `--`; die PASS-Zähler zeigen
`--` nach 1500ms. Der Schienenstreifen nennt die Pakete je Sekunde und die
Lücken, die das Panel auf dieser Verbindung zählte (`20/s LÜCKEN 3`).

Der Takt des Stroms: 20 Pakete je Sekunde, solange der Bildschirm oben
ist oder ein Lauf an einem Modulport läuft (LIMIT RUN, RUDER AUTO und
TEST von SERVO sowie SERVO MODUL > TEST), sonst 10. Der Strom läuft auf jeder Verbindung zu einem Modul, das ihn
annimmt, denn sein Ausfall bei MODULSIGNAL EIN ist ein Fehler des
Panels. Bei 10 je Sekunde braucht er die halbe Funkzeit, solange kein
Bildschirm ihn liest, und die Grenze von 300ms überbrückt weiter 2
verlorene Pakete. Der Durchsatz bei 20 je Sekunde ist auf Hardware nicht
gemessen.

### Der Rahmen

![SERVO MODUL: KANÄLE, MODULSIGNAL EIN](img/de/snode.png)

| Teil | Inhalt |
| --- | --- |
| Tabs | KANÄLE, PASS, VERSORGUNG, GRAFIK, LOG, TEST, BUS, je 140px |
| Schienenstreifen | der Knopf der Schiene; der Zustand der Schiene, rot, solange sie ein ist; SOLL, der Sollwert; GESAMT, die Fenstermittel der Kanäle zusammen; PORTS n/9, gelb, solange ein Port ohne die Schiene ein ist; VIN; Takt und Lücken des Stroms; rechts, solange ein Log läuft, ein roter Punkt mit seinem Namen und seiner Zeit (`RSRV007 00:42`). Passen nicht alle Felder, entfallen zuerst Takt und Lücken, dann VIN, dann PORTS; der Zustand der Schiene, ein Fehler und ein gelbes Feld bleiben |
| Fußzeile | der Name des Tabs; die aktiven Ausgänge des Moduls; MODULSIGNAL EIN oder MODULSIGNAL AUS |

Die Zeile der Fußzeile nennt, was das Modul gerade treibt:
`S1-S6 AKTIV: 5 PASS, 1 BENCH` in Rot, solange das Modulsignal EIN ist,
`SCHIENE EIN 6.02V, PORTS S1-S6` in Rot bei MODULSIGNAL AUS mit Schiene ein,
`Port eingeschaltet, Schiene aus` in Gelb, solange ein Port ohne die Schiene ein
ist, wie das MODUL PORT EIN des Bands, sonst `MODUL: KEIN AUSGANG AKTIV`. Das
`EIN` des Ports und der Rand seiner Kachel sind dann gelb. Ein Kanal ist aktiv,
wenn das Modulsignal EIN ist, seine Quelle nicht AUS ist und sein Port Strom hat
(ein Port ohne Schalter folgt der Schiene) oder eine eigene Versorgung (BEC).
Der IOmcu treibt den Puls nur nach Quelle und Modulsignal; ohne aktuelles
Schienenpaket, in dem ein BEC nicht bekannt ist, zählt jeder Kanal mit Quelle
als aktiv.

| Bedienelement | Geste | Wirkung |
| --- | --- | --- |
| ein Tab | Tippen | öffnet ihn |
| `2s: SCHIENE EIN` | 2s Halten | die Schiene ein (SRV_POWER) |
| `SCHIENE AUS` | Drücken | die Schiene aus; jeder Port geht mit ihr aus |
| `2s HALTEN: MODULSIGNAL EIN` | 2s Halten | SRV_ARM: das Modul öffnet seine Einschaltkarte; das Modulsignal geht an auf 2s Halten am Modul binnen 10s |
| `2s AM MODUL HALTEN` | Drücken | SRV_SAFE: die Karte wartet am Modul; das Drücken beendet sie |
| `MODULSIGNAL AUS` | Drücken | SRV_SAFE |

Jedes Bedienelement, das Strom einschaltet, ist ein 2s-Halten; jedes AUS wirkt
beim Drücken, auch als zweiter oder dritter Finger, während ein anderer Druck
gehalten wird. Ein AUS und der STOP des Panels beenden ein laufendes EIN-Halten:
es endet ohne Wirkung. Ein Auslösen der Schiene beendet es ebenso und verwirft
jede noch wartende Anforderung, die etwas einschaltet: SCHIENE EIN, das EIN
eines Ports, MODULSIGNAL EIN, einen Quellwechsel und ein Erhöhen des Sollwerts.
Nach dem Auslösen schaltet nichts ohne neues Halten ein. Das Verlassen von SERVO
MODUL schaltet das Modulsignal aus, wenn es EIN ist, die Karte des Moduls wartet
oder ein Einschalten von diesem Bildschirm ausging, das das Modul noch nicht
beantwortet hat, auch wenn kein Frame kommt und der letzte es so zeigte oder auf
dieser Verbindung noch keiner kam; Schiene und Ports bleiben, wie sie sind, und
die Kachel des Hubs nennt sie.

Das Modul nimmt ein EIN erst nach einem Einschalten, das auf dieser Verbindung an
seinem eigenen Bildschirm gehalten wurde. Bis dahin sind SCHIENE EIN, das
EIN eines Ports, AKTIVE PORTS EIN und das Erhöhen des Sollwerts grau, und
ein Tippen zeigt
`ERST MODULSIGNAL EIN: HALTE DIE TASTE 2s, WENN DAS MODUL FRAGT, AUCH DORT`. Mit gesetztem
STOP des Panels zeigen sie `GESTOPPT: DRÜCKE STOP, DANN HALTE IHN 2s`, ohne Frame der
letzten 500ms `NOCH NICHTS VOM MODUL: SCHALTE ES EIN`.

Ist das Modul verbunden und kam 500ms lang kein Frame, ist nicht bekannt, was
ein ist: Das Display des Moduls oder seine App kann es eingeschaltet haben.
Jedes AUS ist dann da, gleich was der letzte Frame zeigte: SCHIENE AUS,
MODULSIGNAL AUS, ALLE PORTS AUS und das PORT AUS jedes Ports mit Schalter, aller
9, wenn kein Frame dieser Verbindung sie nannte. Ein Druck sendet das AUS. Ohne
Verbindung lässt sich nichts senden: ALLE PORTS AUS ist grau, und ein Tippen
sagt `KEIN LINK ZUM MODUL`.

### KANÄLE

| Spalte | Inhalt |
| --- | --- |
| CH | S1 bis S9 |
| QUELLE | PASS-THROUGH in Cyan, BENCH in Gelb, AUS in Grau |
| PORT | EIN, PORT AUS, KEIN SCHALT, BEC, KRIT und die kritische Grenze des Ports nach einer kritischen Auslösung (ab Werk KRIT 4.0A) |
| EIN, AUS | der letzte Puls ein und aus, in Mikrosekunden; KEIN RX bei verlorenem Eingang |
| Balken | 800us bis 2200us: ein als Umriss oben, aus gefüllt unten |
| STROM | das Mittel im Fenster, mit Balken bis zur kritischen Grenze des Ports (ab Werk 4.00A) und der Marke der Spitze |
| SPITZE | der höchste Fenster-Höchstwert seit SPITZEN NULLEN oder dem Start des Stroms |
| SPANN. | die mittlere Spannung des Ports im Fenster |

Ein Tippen auf eine Zeile öffnet ihre Kanalansicht. Ein Tippen auf ihre Quelle
öffnet bei MODULSIGNAL AUS die Liste: AUS, PASS-THROUGH, BENCH und ALLE 9:
PASS-THROUGH. Eine Quelle wechselt mit einem Tippen: das Modul treibt vor dem
Einschalten keinen Ausgang. Bei MODULSIGNAL EIN zeigt ein Tippen
`QUELLE ÄNDERN: TIPPE ERST AUF MODULSIGNAL AUS`.

![KANÄLE, MODULSIGNAL AUS, die Quellenliste von S6](img/de/snode-source.png)

### Die Kanalansicht

![Die Kanalansicht von S2](img/de/snode-channel.png)

Puls ein und aus, Strom, Spitze, Spannung, die kritische Grenze, die
Pulsrate des Eingangs, fehlende Frames und Frames; rechts die letzten 10s
von Strom und Puls, gezeichnet wie auf GRAFIK. `< S1` und `S3 >`
wechseln zum Nachbarkanal, SPITZEN NULLEN setzt die Spitzen aller Kanäle
zurück (SRV_PEAKS 0x01), ZURÜCK ZU KANÄLEN und das Home-Tag führen zurück.
Der Knopf des Ports ist PORT AUS beim Drücken, rot umrandet, solange der Port ein ist,
sonst 2s HALTEN: PORT EIN.

### PASS

![PASS, MODULSIGNAL EIN](img/de/snode-pass.png)

Empfänger ein gegen Servo aus für alle 9: EIN, AUS, DIFF (aus weniger ein,
gelb, wenn nicht 0), beide Pulse auf einem Balken, PULSRATE aus der Periode
des Eingangs, VERPASST und FRAMES seit ZÄHLER NULLEN. Ein BENCH-Kanal zeigt
nur AUS, ein AUS-Kanal nur EIN. Unter den Zeilen: die Glitches aller
Eingänge und der Zustand der Erfassung.

| Bedienelement | Geste | Wirkung |
| --- | --- | --- |
| eine Zeile, von CH bis x 262 | Tippen, nur bei MODULSIGNAL AUS | die Quellenliste; sie öffnet rechts vom Finger |
| ALLE PASS-THROUGH, ALLE BENCH | Tippen, nur bei MODULSIGNAL AUS | ein SRV_SOURCE für alle 9 |
| ZÄHLER NULLEN | Tippen | SRV_PEAKS 0x02: VERPASST, FRAMES und GLITCHES des IOmcu |

### VERSORGUNG

![VERSORGUNG, MODULSIGNAL AUS, die Schiene ein](img/de/snode-power.png)

Die Karte der Schiene: RAIL gemessen, VIN, GESAMT, der Sollwert (0.80V bis
8.40V) mit -0.1 und +0.1, und ZUSTAND, PORTPRÜFUNG, die kritische Grenze
(ab Werk `4.00A JE PORT`; der Wert des Moduls, wenn alle Ports denselben
haben, sonst `JE PORT GESETZT`) und die Ports mit BEC. 9 Kacheln zeigen
je Port Quelle, Strom, Spannung und seinen Knopf.

| Bedienelement | Geste | Wirkung |
| --- | --- | --- |
| -0.1 | Tippen, wiederholt beim Halten | der Sollwert 0.10V tiefer, sofort geschrieben |
| +0.1 | Tippen, wiederholt beim Halten | Schiene aus: sofort geschrieben; Schiene ein: das Feld wird `2s HALTEN: 5.30V` |
| `2s HALTEN: 5.30V` | 2s Halten | SRV_SETMV mit dem Halte-Flag |
| `2s HALT: EIN` auf einer Kachel | 2s Halten | dieser Port ein |
| `PORT AUS` auf einer Kachel, rot umrandet | Drücken | dieser Port aus |
| ALLE PORTS AUS, voll rot | Drücken | alle 9 Ports aus, jedes wartende oder offene Port-EIN verworfen; die Schiene bleibt |
| `2s HALTEN: AKTIVE PORTS EIN` | 2s Halten | jeder aktive Port mit Schalter, ohne BEC, der aus ist |

Ein geschriebener Sollwert bleibt auf den Tasten, bis das Modul ihn
zurückliest; schnelle Schritte zählen so zusammen. Ein wartender Sollwert
weicht einem späteren, und ein Schritt zurück auf den zurückgelesenen Wert
wird ebenfalls geschrieben, so endet das Modul beim Wert auf den Tasten.
Die Tasten zeigen
wieder den Wert des Moduls nach 1500ms ohne Rücklesen, bei einem
abgelehnten SRV_SETMV, bei einem STOP und am Ende der Verbindung; ein noch
im Panel wartender Sollwert entfällt dann. Ein AUS lässt den
geschriebenen Wert auf den Tasten. Die Schritte bleiben zwischen 0.80V
und 8.40V.

![VERSORGUNG, ein Erhöhen wartet auf sein Halten](img/de/snode-raise.png)

Ein Port ohne Schalter zeigt KEIN SCHALT, einer mit eigener Versorgung BEC;
ein Tippen nennt den Grund. Jeder Port geht in einem eigenen Write: ALLE
PORTS AUS sind 9 Writes zu je 1 bis 2
Verbindungsintervallen.

### GRAFIK

![GRAFIK, MODULSIGNAL EIN, Strom über 10s](img/de/snode-graph.png)

9 Kacheln von 332x90px, S1 oben links, je eine Kurve. Eine Kachel nennt
die Quelle des Kanals, seinen aktuellen Wert und beim Strom seine Spitze, die
SPITZEN NULLEN zurücksetzt (`0.48A  SP 1.92A`). Eine Farbe je Größe: 9 Farben in einem
Diagramm sind nicht zu unterscheiden.

| Bedienelement | Geste | Wirkung |
| --- | --- | --- |
| 10s, 60s | Tippen | die Spanne: 200 Fächer von 50ms oder 200 von 300ms |
| STROM, PULS, SPANNUNG | Tippen | die Größe: der mittlere Strom des Fensters; Puls ein (weiß) und aus (cyan) von 800us bis 2200us; die mittlere Spannung des Ports |
| `SKALA: EIGENE`, `SKALA: GEMEINSAM` | Tippen | jede Kachel ihr eigenes Oben, oder eines für alle 9: 1A, 2A, 3A, 5A oder 10A beim Strom; bei der Spannung der Bereich, auf 0.5V gerundet, mindestens 1V |
| SPITZEN NULLEN | Tippen | die Spitzen aller Kanäle (SRV_PEAKS 0x01) |
| eine Kachel | Tippen | die Kanalansicht |

Die Zeitachse ist die des Stroms: jedes Paket rückt sie um den Schritt
seiner Fensternummer mal der Periode des Stroms weiter (50ms bei 20 Paketen
je Sekunde, 100ms bei 10), nicht um seine Ankunft; das Timing des Funks
verschiebt keinen Wert. Ein Fach hält das Mittel der Werte seiner Pakete;
ein Kanal ohne Strom- oder Spannungswerte im Fenster und ein Puls von 0
tragen nichts bei. Eine fehlende Fensternummer (ein Paket, das der Funk
verlor) unterbricht die Kurve dort: über die fehlende Zeit wird keine Linie
gezogen. Bei 10 Paketen je Sekunde bleibt jedes zweite 50ms-Fach der
10s-Spanne leer, und die Linie läuft darüber. Eine Kachel, deren Port
keinen Strom und keinen Wert hat, zeigt `PORT AUS`; RX LOST markiert bei PULS
einen verlorenen Eingang.

![GRAFIK, Puls über 60s](img/de/snode-graph-pulse.png)

![GRAFIK, Portspannung auf einer Skala](img/de/snode-graph-volt.png)

Die Kurven beginnen neu, sobald kein aktuelles Fenster steht (die
Verbindung endet, ein anderes Modul wird gebunden, der Strom stockt 300ms)
oder die Zahl der Pakete fällt.

### LOG

![LOG, ein Auto-Log läuft](img/de/snode-log.png)

Das Log des Servo Moduls ist `RSRVnnn.CSV`, eine Zeile je Fensterpaket: 20
Zeilen je Sekunde, oder 10, solange der Strom mit 10 läuft. Auf LOG ist
keine Katze gezeichnet.

| Log | Beginnt | Endet | Ordner |
| --- | --- | --- | --- |
| auto | MODULSIGNAL EIN bei Auto-Aufzeichnungen EIN (SETUP > SD CARD) | MODULSIGNAL AUS, Auto-Aufzeichnungen AUS, LOG STOPPEN, das Modul fort | Ordner Auto-Aufzeichnungen, vorgegeben `BENCH/LOGS` |
| manuell | LOG STARTEN, bei MODULSIGNAL EIN oder AUS, bei Testaufzeichnungen EIN | LOG STOPPEN, das Modul fort | Ordner Testaufzeichnungen, vorgegeben `USER/LOGS` |

Es läuft ein Log zugleich: ein Einschalten während eines manuellen Logs startet
kein Auto-Log. Nach LOG STOPPEN oder einem Kartenfehler in einer Zeit mit
MODULSIGNAL EIN, eines Auto-Logs oder eines manuellen, bleibt diese Zeit ohne
Log; das nächste MODULSIGNAL EIN startet eines. EIN und AUS stammen aus dem
Zustand jedes Fensterpakets, so sind die Fenster mit EIN, die zusammen mit dem
ersten Fenster mit AUS am Panel ankommen, alle Zeilen des Logs. Bei
Testaufzeichnungen AUS sagt LOG STARTEN
`TESTAUFZEICHNUNGEN steht auf AUS, ohne Datei. Schalte es unter SD CARD EIN.`

Die linke Karte nennt die Datei und ihren Ordner, was sie startete, ihre
Zeit, ihre Zeilen und ihre Lücken, den Takt des Stroms,
Auto-Aufzeichnungen und Testaufzeichnungen wie SETUP sie setzt, und den Zustand der Datei. LOG STOPPEN wirkt beim
Drücken, auch als zweiter Finger. GRAFIK öffnet das zuletzt geschlossene
Log in LOGS. Die rechte Karte listet die letzten 8 Fenster eines Kanals
(`< S1`, `S3 >` wählen ihn): Fensternummer, Puls ein und aus, mittlerer und
höchster Strom, Portspannung.

![LOG, ein manuelles Log beendet](img/de/snode-log-ended.png)

Die Spalten, getrennt durch `;`:

| Spalte | Inhalt |
| --- | --- |
| `time (ms)` | die Ankunft des Pakets am Panel, ab der ersten Zeile des Logs |
| `window` | die Paketnummer des Moduls, modulo 65536 |
| `state` | SAFE, ARMING, ARMED, CONFIRM |
| `s<k> source` | OFF, PASS, BENCH; leer, solange der IOmcu kein PASS bedient |
| `s<k> out (us)`, `s<k> in (us)` | der letzte Puls aus und ein; leer ohne |
| `s<k> current (mA)`, `s<k> max (mA)` | der mittlere und höchste Strom des Fensters; leer ohne Werte |
| `s<k> voltage (mV)` | die mittlere Spannung des Ports; leer ohne Werte |

3 Spalten und je 6 für S1 bis S9 ergeben 57. Ein Paket, das der Funk
verlor, hat keine Zeile: seine Fensternummer fehlt, und LÜCKEN zählt es.
Eine Zeile hat etwa 0.25kB, 5kB/s bei 20 Zeilen je Sekunde (aus den Spalten
geschätzt, nicht an einer Karte gemessen). LOGS öffnet die Datei über
`time (ms)` mit dem Strom von S1 bis S4; SPALTEN wählt andere.

Die Karte wird wie bei der Datei eines Laufs behandelt: keine Karte, ein
voller Ordner oder eine volle Karte, oder ein Ordner, den die Karte
ablehnt, schreiben keine Datei, das Band sagt es, und das Log endet
(`KARTE VOLL: SCHAFFE PLATZ`); ein fehlgeschlagenes Schreiben oder Schließen
ist ein Kartenfehler des Panels, ein Fehler, der jeden Ausgang ausschaltet.

### TEST

![TEST, bereit](img/de/snode-test.png)

TEST ist der automatische Test von bis zu 9 Servos in einem Lauf. Die
Schiene des Moduls ist die Versorgung, der INA3221-Kanal jedes Ports ist
der Messer seines Servos. Stufen, Zeiten und Grenzen des Laufs sind die
Einstellungen von SERVO > TEST, gelesen beim START: die eingeschalteten
Stufen 4.80V, 6.00V, 7.40V und 8.40V, Einschwingzeit, Haltezeit, Bereich,
BROWN-OUT mit Brown-out Mindestspannung und Brown-out-Schritt, Ruhestrom max, Haltestrom max
und Blockierschwelle. Der Tab fügt 4 Wahlen hinzu:

| Wahl | Werte | Vorgabe |
| --- | --- | --- |
| KANÄLE | beliebige von S1 bis S9; STANDARD | jeder Port mit Schalter, ohne BEC, mit einem SERVO-PWM-Slot, der kein Gas ist |
| BEWEGUNG | EINZELN + ALLE, EINZELN, ALLE ZUSAMMEN | EINZELN + ALLE |
| EINBRUCH-GRENZE | AUS, 0.20V, 0.30V, 0.50V, 0.75V, 1.00V | 0.50V |
| HV-SERVO | AUS; EIN nach 2s Halten auf `2s HALTEN: NUR HV-SERVOS` | AUS |

Die Wahlen gelten bis zu einem Neustart. Sie ändern sich, solange kein
Lauf geht; ein Tippen während eines Laufs sagt
`DER TEST LÄUFT: ERST TEST BEENDEN`. Die Stufen 7.40V und 8.40V laufen nur
bei HV-SERVO EIN. HV-SERVO geht beim Aufsetzen auf AUS, auch neben einer
offenen Liste; unter dem Feld der Liste gehört ein Druck der Liste.

![TEST, die Liste KANÄLE](img/de/snode-test-list.png)

`2s HALTEN: SIGNAL + START` startet einen Lauf. Er wird mit dem ersten Grund im
Band abgelehnt: kein Modul, kein Kanalstrom, der STOP des Panels, MODULSIGNAL
EIN, kein Kanal gewählt,
`S3: KEIN SERVO-PWM-SLOT ODER EIN GAS: ORDNE IN OUTPUTS EINEN ZU`,
`S4: EINE ANDERE QUELLE (BEC) SPEIST DIESEN PORT. TRENNE DEREN PLUSADER`, keine
Stufe, der Sollwert nicht gelesen, ein manuelles Log auf LOG läuft, oder die
Dateien des letzten Laufs gehen noch auf die Karte. Der Lauf bindet keinen Slot:
das macht OUTPUTS.

Ein Lauf, in seiner Reihenfolge:

| Zustand | Was geschieht | Endet |
| --- | --- | --- |
| PREP | jeder eingeschaltete Port außerhalb des Laufs schaltet zuerst aus, weil die Schiene gemeinsam ist, und der Bericht nennt sie; QUELLE BENCH für die Kanäle des Laufs mit anderer Quelle; der Sollwert der ersten Stufe | das Modul liest sie zurück, die Ports außerhalb des Laufs aus: SIGNAL; 3000ms: der Lauf endet, nichts eingeschaltet |
| SIGNAL | SRV_ARM an das Modul nur für die Rolle SURFACE auf Platine 4, so bleibt ein PASS-through-Gas aus: seine Karte wartet auf 2s Halten an seiner Anzeige | das Modulsignal EIN: POWER; die Karte geschlossen oder 11000ms: der Lauf endet, Modulsignal AUS |
| POWER | die Blockierregel des Moduls (SRV_STALL), jeder Kanal des Laufs in der Mitte, SCHIENE EIN, das EIN jedes Ports des Laufs | die Schiene auf der Stufe auf 0.05V genau und jeder Port des Laufs ein, unter 3000ms nach dem EIN; bei 3000ms ein Fehler |
| SETZEN | der Sollwert einer späteren Stufe; ein Anheben trägt das Halten des Laufs | die Schiene auf 0.05V genau daran unter 3000ms; bei 3000ms ein Fehler |
| EINSCHWINGEN | jeder Kanal in der Mitte | Einschwingzeit |
| RUHE | in der Mitte: Ruhestrom und sein Rauschen je Kanal | 1000ms |
| EINZELN | jeder Kanal nacheinander zum oberen Ende, gehalten, zurück zur Mitte; die anderen halten die Mitte | die Ankunft jeder Bewegung, oder 3000ms plus 150ms; das Halten das Längere von Haltezeit und 600ms |
| ALLE ZUSAMMEN | jeder Kanal zugleich zum oberen Ende, gehalten, zurück | wie EINZELN |
| BROWN-OUT | ab 5.00V abwärts um Brown-out-Schritt bis Brown-out Mindestspannung: SETZEN, EINSCHWINGEN, RUHE, alle zum oberen Ende und zurück; BACK wird ab dem letzten Fenster von OUT bei dieser Spannung bewertet | die Bewegung jedes Kanals fort, oder die niedrigste Spannung |

Das Einschalten durch den Lauf besteht dieselbe Prüfung wie ein lokales
Einschalten: ein seit dem START-Halten verlorenes Berührungsereignis lehnt es
ab, keine Karte öffnet, und der Lauf endet mit
`BERÜHRUNG VERLOREN, GING NICHT AN: STARTE NEU`, MODULSIGNAL AUS angefragt, kein
Fehler. Ein Einschalten, das nicht zum Modul geht, weil nach START ein AUS kam
oder eines aussteht, beendet den Lauf ebenso mit
`DAS MODULSIGNAL GING NICHT AN: STARTE NEU`.

Vom Halten, bis Schiene und Ports eingeschaltet sind, beendet eine verlorene
Verbindung des Panels zu seinem eigenen IOmcu oder ein neuer Fehler im Band den Lauf,
alle Ausgänge aus: `IOMCU DES PANELS VERLOREN: PRÜFE DAS CAN-KABEL` oder `FEHLER DES IOMCU AM PANEL: TIPPE OBEN AUF FEHLER`. Was vor dem Halten schon so war, beendet nichts: der Test startet auch an
einem Panel ohne sein IOmcu.

Das obere Ende ist die Mitte plus Bereich des halben Wegs des Kanals
(80%: Befehl 900 von 1000, 1900us auf einem Kanal von 1000us bis 2000us).
Eine Bewegung wird aus den Fenstermitteln bewertet, wie der Einzeltest
einen Messwert bewertet: Bewegung mehr als die Schwelle vom Pegel vor dem
Befehl, Ankunft zurück auf 0.05A am Haltepegel des Ziels. IDLE und HOLD
nehmen die Fenster mit einem Zeitstempel 150ms oder mehr nach Beginn der
Phase; ein Fenster mit einem Stempel davor gehört nicht zur Phase, und
eines mit einem Stempel vor dem Sollwert einer Stufe nicht zu dieser Stufe.
Solange der Lauf treibt, gehen seine Befehle alle 100ms erneut an das
Modul, so kommt ein Befehl, den die Warteschlange des Panels oder der
Controller verworfen hat, mit dem nächsten an.

![TEST, ein Lauf bei 4.80V](img/de/snode-test-run.png)

Die rechte Karte listet die Kanäle des Laufs mit den Werten der laufenden
Stufe oder der zuletzt gelaufenen: das Urteil (während des Laufs der Strom
aktuell oder BEWEGT), Ruhe-, Halte- und Spitzenstrom, die niedrigste
Portspannung und die Bewegungen mit Bewegung von den gezählten. Ein Tippen
auf eine Zeile listet die Werte des Kanals je Stufe und seine
Brown-out-Spannung; ein Tippen kehrt zurück. Die Tabelle behält nach dem
Ende die Kanäle des letzten Laufs, auch wenn das Modul fort ist.

Je Kanal und Stufe: Ruhestrom, Haltestrom (der höhere von EINZELN und ALLE
ZUSAMMEN), das höchste Fenstermaximum, das niedrigste Fenstermittel der
Portspannung, gezählte Bewegungen und Bewegungen mit Bewegung. Je Stufe:
die niedrigste Schiene, die höchste Summe der Fenstermittel der Kanäle des
Laufs und der Einbruch, der Sollwert weniger die niedrigste Portspannung der
Stufe.

Urteil je Kanal:

| Urteil | Wann |
| --- | --- |
| NICHT BESTANDEN | Ruhestrom über Ruhestrom max, Haltestrom über Haltestrom max (0 schaltet diese Grenze ab), oder ein vorzeichenbehaftetes Fenstermittel auf der Blockierschwelle oder darüber, wie das Modul es bewertet; ein negativer Strom ist kein Blockieren |
| NICHT MESSBAR | eine gezählte Bewegung zeigte keine Bewegung |
| BESTANDEN | sonst |

Der Lauf ist nicht bestanden, wenn ein Kanal nicht besteht oder der
Einbruch einer Stufe die EINBRUCH-GRENZE erreicht: bei 0.50V besteht ein
Einbruch von 0.49V, einer von 0.50V nicht. Eine Stufe, die ein Stopp
abkürzt, wird nach dem bis dahin erreichten Einbruch bewertet. Die Stellzeit wird nicht
bewertet: 50ms-Fenster messen keine Bewegungszeit.

![TEST, der Lauf vollständig](img/de/snode-test-done.png)

Was einen Lauf beendet. Jedes Ende schaltet die Blockierregel, die Ports
des Laufs, die Schiene und das Modulsignal aus, alles zugleich; jedes AUS
geht vor jedem anderen Schreiben an das Modul.

| Ende | Fehler des Panels |
| --- | --- |
| TEST BEENDEN, beim Drücken, auch als zweiter oder dritter Finger | nein |
| der STOP des Panels, MODULSIGNAL AUS, das Modulsignal geht aus, SERVO MODUL verlassen | nein |
| das Modul verloren (500ms kein Frame), sein Strom verloren (300ms kein Fenster), 450ms kein Befehl vom Modul angenommen, wenn ein Servo neben seiner Mitte steht (auch wenn die Render-Schleife so lange steht), oder 4000ms, wenn alle in der Mitte stehen, der Bond verloren, ein Auslösen der Schiene | der eigene Fehler des Moduls, einmal gezählt, wo er gefunden wird |
| der Blockierstopp des Moduls: ein Kanal des Laufs 1000ms auf der Blockierschwelle: 20 der 50ms-Messfenster des Moduls, bei 20 oder 10 Paketen je Sekunde; das Modul sperrt STOP und nennt den Kanal | der STOP des Moduls ist der Fehler des Panels |
| ein Kanal auf der Blockierschwelle 2 Fenster über die Regel des Moduls hinaus, während das Modulsignal EIN bleibt | ja: `TEST AM SERVO MODUL: SERVO BLOCKIERT, MODUL STOPPTE NICHT: MACHE HORN FREI` |
| die Schiene 3000ms nach ihrem EIN oder dem Sollwert einer Stufe nicht auf der Stufe | ja: `TEST AM SERVO MODUL: SCHIENE IN 3000ms NICHT AUF STUFE: PRÜFE VERSORGUNG` |
| eine späte Fensterlücke, 2 Perioden plus 50ms (150ms bei 20 Fenstern je Sekunde, 250ms bei 10) bis unter 300ms, ein zweites Mal binnen 10s nach der ersten | ja: `TEST AM SERVO MODUL: WERTE DES MODULS ZWEIMAL ZU SPÄT: STELLE ES NÄHER` |

Der Render-Watchdog des Panels überwacht einen Lauf von seinem Einschalten, bis
das Modulsignal nach dem Ende AUS liest: eine Render-Schleife, die 1000ms steht,
ist ein STOP des Prüfstands, und der Lauf endet mit jedem AUS. Ein in dieser
Zeit verlorenes Dial ist ebenso ein Fehler mit dem STOP. Ein Fenster ohne
Strommesswerte auf einem Kanal beginnt seine Blockierzählung neu, und ein Paket,
das der Funk verlor, die jedes Kanals, wie am Modul, das die Fenster dazwischen
sah.

Eine späte Lücke in 10s wird überbrückt: die CSV nennt sie in `gap (ms)`, der
Bericht zählt sie. Jeder Fehler sperrt den STOP des Panels: Pulse und jeder
Ausgang aus, die des Moduls eingeschlossen. Nach dem Ende, sobald das
Modulsignal AUS liest, bekommen die Kanäle des Laufs die Quellen zurück, die sie
vor dem Lauf hatten. Ein Quellenwechsel wartet, solange das Panel gestoppt
steht, und entfällt, wenn die Verbindung endet.

![TEST, die Werte von S2 je Stufe](img/de/snode-test-steps.png)

Ein Lauf bei Testaufzeichnungen EIN schreibt `NTESTnnn.CSV` und seinen
Bericht `NTESTnnn.TXT` in den Ordner Testaufzeichnungen, in einer
Nummernreihe mit `ATESTnnn`, `LIMITnnn` und `RUDDRnnn`. Ein Lauf schreibt
daneben keine `RSRVnnn.CSV`: kein Auto-Log startet, solange er geht, und
LOG STARTEN wird abgelehnt. GRAFIK öffnet die CSV in LOGS, BERICHT den
Bericht.

Die CSV hält eine Zeile je Fenster vom Beginn von POWER bis zum Ende des
Laufs, getrennt durch `;`:

| Spalte | Inhalt |
| --- | --- |
| `time (s)` | die Ankunft des Fensters am Panel, ab dem Beginn von POWER; ein Fenster mit einem Stempel davor gehört nicht zum Lauf |
| `step (V)` | der Sollwert der Stufe |
| `phase` | `power`, `set`, `settle`, `idle`, `move one`, `hold one`, `back one`, `move all`, `hold all`, `back all`, `brown-out`, `brown-out back` |
| `moving` | 1 während einer Bewegung |
| `rail (V)`, `vin (V)` | Schiene und Eingang aus dem Frame des Moduls |
| `window` | die Paketnummer des Moduls, modulo 65536 |
| `gap (ms)` | die Länge einer späten Lücke in der ersten Zeile danach, sonst 0 |
| `s<k> pulse (us)` | der letzte Puls hinaus; leer ohne |
| `s<k> current (A)`, `s<k> max (A)` | Mittel und höchster Strom des Fensters; leer ohne Messwerte |
| `s<k> voltage (V)` | die mittlere Spannung des Ports; leer ohne Messwerte |

Die letzten 4 Spalten wiederholen sich für jeden Kanal des Laufs: 8 und 4
je Kanal, 44 für 9. Die CSV hat keine Spalte `info`. Zeilen warten in
einem Ring von 16 auf die Karte; eine Zeile, die ihn voll findet, wird
nicht geschrieben, und der Bericht zählt sie. Der Bericht nennt den
Prüfling, das Modul und das Linkprotokoll seines IOmcu, die Datei, die
Kanäle, die Stufen, BEWEGUNG, HV-SERVO, die Grenzen, ob das Modul die
Blockierregel nahm, eine Tabelle je Stufe mit einer Zeile je Kanal, das
Urteil je Kanal mit seinen Gründen, das Urteil des Laufs, die
Brown-out-Spannungen (`nicht erreicht` für einen Gang, vor dem der Lauf
endete, `bewegt bis 4.50V, tiefere Spannungen nicht erreicht` für einen
abgekürzten), die späten Lücken, die verlorenen Fenster und die
nicht geschriebenen Zeilen, und `Beendet: VOLLSTÄNDIG` oder `ABGEBROCHEN:`
mit dem Ende.

### BUS

BUS zeigt, was jede der 9 Leitungen des Moduls trägt, und öffnet die
Programmierer an einem Port. Seine Zeilen lesen den Schnappschuss des
Seitentunnels von der IOmcu des Moduls (OUTPUTS, CHAN_CFG, PROG), aktuell
für 2500ms.

![BUS, S3 gewählt](img/de/snode-bus.png)

| Spalte | Inhalt |
| --- | --- |
| CH | `S1` bis `S9`; ein Tippen wählt die Zeile (Akzentrahmen) |
| AUF DER LEITUNG | der OUTPUTS-Slot am GPIO des Ports: `SERVO PWM`, `MOTOR PWM` (Rolle Gas), `PPM`, `DSHOT150` bis `DSHOT600` (auch bidirektional); sonst ein Programmierport, dessen PIN dieser GPIO ist, `PROG-PORT` (oder `DSHOT600` für einen, der DShot ausgibt); sonst `KEINE`; `--` ohne aktuellen Schnappschuss. Eine Sitzung, die den Port hält, nennt ihren Programmierer: `KST`, `HITEC D`, `ESC WIRE`, `YGE` |
| DETAIL | Takt und Kanalbereich eines SERVO-PWM-Slots (`50Hz 1000-2000us`) oder `PASS-THROUGH IN5`, solange die Quelle PASS-THROUGH ist; `GAS 50Hz`, `GAS`, `GAS, BIDIREKTIONAL`; `PROG-PORT 3` |
| SITZUNG / SERVO | der Schritt von ALLE 9 LESEN am Port, an dem es arbeitet; `BEC 5.12V AM PORT` (gelb); der Befund von ALLE 9 LESEN; `KEIN PORTSTROM: GAS`; `SITZUNG OFFEN`; `NICHT VERBUNDEN` für einen Programmierport |
| PORT | das Stromschild des Ports, wie auf KANÄLE |

Die Fußreihe wirkt auf die gewählte Zeile:

| Bedienelement | Geste | Wirkung |
| --- | --- | --- |
| `KST`, `HITEC` | Tippen | das Ziel von SERVO auf `MODUL S<k>`, dann SERVO > KST oder SERVO > HITEC; abgelehnt mit dem Grund unter der TARGET-Sperre von SERVO oder ohne Modul mit Platine 4 |
| `ESC WIRE`, `YGE` | Tippen | PORT der Seite auf `MODUL S<k>`, dann MOTOR & ESC > PROGRAM mit offener Seite; abgelehnt mit `MODUL S3: ESC WIRE KANN DIESEN PORT NICHT NUTZEN. ORDNE IHN AUF OUTPUTS ZU`, wo die Seite den Port nicht listet |
| `2s HALTEN: ALLE 9 LESEN` | 2s halten | ALLE 9 LESEN; mit einem Modulport ein ist es `ALLE 9 LESEN`, ein Tippen, das zuerst fragt |
| `VERLASSEN` | Drücken | solange ALLE 9 LESEN läuft: beendet es |

Das VERBINDEN des Programmierers behält dort sein 2s-Halten, seine Frage
nach der Spannung und seine BEREIT-Karte, deren Zeile MODULSCHIENE die
Schiene des Moduls und den Port nennt.

ALLE 9 LESEN liest das Servo an jedem Port über die Sitzungen von KST und
HITEC, S1 bis S9 der Reihe nach. Es schreibt nichts in ein Servo. Ein Port
ist zur Zeit ein:

1. Ein Port wird übersprungen, und seine Zeile sagt warum: ein BEC daran
   (`ÜBERSPRUNGEN: BEC, TRENNE DESSEN PLUSADER`), kein Schienenpaket in 500ms
   (`ÜBERSPRUNGEN: BEC UNGEPRÜFT, LIES NEU`), ein Gas daran
   (`ÜBERSPRUNGEN: GAS AM PORT, PRÜFE OUTPUTS`: ein Slot der Rolle Gas, ein DShot-Treiber,
   ein DShot-Programmierport), kein Schalter bestückt, oder kein
   Programmierport auf seinem Pin.
2. Das Ziel von SERVO geht auf `MODUL S<k>`. Die Speisung des
   Programmierers nennt den Pin des Ports binnen 2000ms, sonst
   `PROGRAMMIERUNG IN 2s NICHT BEREIT: LIES NEU`. Eine Sitzung hält den Seitentunnel,
   daher wird der Schnappschuss der IOmcu des Moduls erst nach dem Ende der
   Sitzung davor erneuert (ein Durchgang alle 1000ms, veraltet nach
   2500ms): eine Ablehnung wegen eines noch nicht gelesenen Schnappschusses
   wird bis zu 3500ms ab dem Zug des Ports (und erneut ab dem von HITEC D)
   abgewartet, und erst eine, die dann noch steht, liest
   `VERBINDEN ABGELEHNT: LIES DEN PORT EINZELN`.
3. VERBINDEN von KST mit seinem Lesen. Antwortet kein Servo: VERBINDEN von
   HITEC D mit seinem Lesen. Klassische Hitec-Servos werden nicht
   versucht; SERVO > HITEC programmiert sie an einem Modulport eines
   IOmcu ab Link-Protokoll 4.47. Die Zeile liest
   `KST V8 GELESEN`, `HITEC D485HW GELESEN` oder
   `KEIN KST, KEIN HITEC D: PRÜFE DEN STECKER`. Ein Port ohne Antwort ist
   kein Fehler, der nächste wird gelesen.
4. VERLASSEN, dann das AUS des Ports. Der nächste Port beginnt, sobald
   dieser aus liest, binnen 1000ms.

Die Frage nach der Spannung: mit einem Modulport ein öffnet das Tippen
`MODULPORTS GEHEN AUS` mit `ALLE 9 LESEN MIT 5.00V SCHALTET S3 AUS`, dem
Sollwert der Schiene, ABBRECHEN und `2s HALTEN: ALLE 9 LESEN`. Die Spannung
ist die Programmierspannung der Programmierer (`SET_SERVO_PROG_V`),
höchstens die 6.00V eines Standardservos. ALLE 9 LESEN liest sie und den
Programmierstrom vor jedem VERBINDEN neu, mit oder ohne zuvor geöffnete
Seite eines Programmierers, und KST und HITEC D nehmen dieselben Werte. Ihr
Halten schaltet diese Ports aus; das erste VERBINDEN wartet, bis alle 9 aus
lesen.

![BUS, die Frage vor ALLE 9 LESEN](img/de/snode-bus-ask.png)

ALLE 9 LESEN wird abgelehnt, mit dem Grund im Band, ohne Modul oder seinen
Zustand, mit gesetztem STOP des Panels, an einem Modul mit Platine 3, bei SERVO,
MOTOR oder MODULSIGNAL EIN, während ein TEST-Lauf läuft, ohne aktuellen
Schnappschuss, solange ein Programmierer einen Port hält oder nicht frei ist,
unter der TARGET-Sperre von SERVO, und ohne Schienenpaket.

| Ende | Band | Ausgeschaltet |
| --- | --- | --- |
| jeder Port war dran | `ALLE 9 LESEN: 2 SERVOS GELESEN, 3 PORTS ÜBERSPRUNGEN` | der letzte Port, durch sein AUS |
| `VERLASSEN`, beim Drücken, auch als zweiter oder dritter Finger | `ALLE 9 LESEN BEI S3 VERLASSEN` | die Sitzung verlassen, ein laufender Vorgang abgebrochen; der Port |
| `SCHIENE AUS`, `ALLE PORTS AUS` oder das AUS eines Ports, auf jedem Tab, beim Drücken | `ALLE 9 LESEN BEI S3 VERLASSEN` | dasselbe, und was das AUS ausschaltet |
| SERVO MODUL verlassen | keines | dasselbe |
| der STOP des Panels oder ein Fehler | `ALLE 9 LESEN DURCH STOPP AUS, ALLE MODULPORTS AUS. DRÜCKE STOP, HALTE IHN 2s, LIES NEU` | der Vorgang abgebrochen, alle 9 Ports |
| Verbindung oder Rahmen des Moduls weg | `ALLE 9 LESEN ABGEBROCHEN, MODUL VERLOREN: HOLE ES NÄHER, DRÜCKE STOP, HALTE IHN 2s` | dasselbe |
| ein Port nicht aus in 1000ms | `ALLE 9 LESEN ABGEBROCHEN, S3 IN 1000ms NICHT AUS: ALLE MODULPORTS AUS. LIES NEU` | dasselbe |
| ein VERBINDEN mit Lesen oder ein VERLASSEN ohne Ende in 30s | `ALLE 9 LESEN ABGEBROCHEN, S3 IN 30s NICHT FERTIG: ALLE MODULPORTS AUS. LIES IHN EINZELN` | dasselbe |
| ein zweiter Modulport liest ein neben dem gelesenen (etwa das EIN von VERSORGUNG) | `ALLE 9 LESEN ABGEBROCHEN, EIN ZWEITER PORT GING EIN: ALLE MODULPORTS AUS. LIES NEU` | dasselbe |

ALLE 9 LESEN läuft weiter, während ein anderer Tab gezeigt wird; VERLASSEN
liegt auf BUS, und SCHIENE AUS im Schienenstreifen beendet es von jedem Tab.
TEST und ALLE 9 LESEN schließen einander aus, da beide Schiene und Ports des
Moduls schalten: START von TEST wird mit
`START: ALLE 9 LESEN LÄUFT AUF BUS, ERST VERLASSEN` abgelehnt, solange der
Lauf geht, und ALLE 9 LESEN, solange ein TEST-Lauf geht.

Jedes Ende stellt das Ziel von SERVO zurück, sobald keine Sitzung es hält.
Die Regeln der Programmierer gelten weiter: ein Tunnelauftrag, der in einer
Sitzung abläuft, ist ein Fehler des Panels
([Programmierer an einem Modulport](#programmierer-an-einem-modulport)).

### Ablehnungen und die Auslösung der Schiene

Die AUS, die der Bildschirm ans Panel gibt, gehen vor jeder anderen
Anfrage und gehen nie verloren: MODULSIGNAL AUS, das AUS der Schiene, die AUS der
Ports und QUELLE AUS sind je ein Merker oder eine Maske der Kanäle, und
jedes verwirft die wartenden EIN, die es aufhebt; ein QUELLE AUS nimmt
nur seine Kanäle aus einem wartenden Quellwechsel. Die Spuren der
Kanalansicht beginnen neu, sobald kein aktuelles Fenster vorliegt: die
Verbindung endet, ein anderes Modul wird gebunden oder der Strom stockt
300ms.

Das Modul prüft jede Anfrage erneut. Eine Ablehnung kommt im Fensterpaket
(Sollwert, Quelle, Reset) oder im Schienenpaket (EIN von Schiene und Port)
zurück und erscheint als Hinweis, solange SERVO MODUL oben ist, etwa
`SERVO MODUL LEHNT SOLLWERT AB: SCHIENE IST EIN. ZUM ERHÖHEN 2s HALTEN`.

![Die Schiene hat an S4 ausgelöst](img/de/snode-fault.png)

Ein Frame, dessen TRIPPED auf dieser Verbindung von 0 wechselt, ist eine
Auslösung der Schiene: das Panel sendet MODULSIGNAL AUS, das AUS der Schiene und ein
AUS für jeden Port, den der IOmcu will oder treibt, und verwirft jedes
offene EIN. Der Alarm lautet
`SCHIENE DES SERVO MODULS AUS: CRIT S4. ALLES AUS. PRÜFE SERVOS UND KABEL`
auf jedem Bildschirm. Der Schienenstreifen zeigt SCHIENENFEHLER mit dem
Grund, die Zeile des Ports KRIT mit der kritischen Grenze des Ports, ab
Werk KRIT 4.0A ([Servo Modul: Kritische Grenzen](Nodes-servo-de.md#kritische-grenzen)). Eine Auslösung, die beim Aufbau der
Verbindung schon besteht, wird gezeigt und sendet nichts.

### Grenzen von SERVO MODUL

- Die Zeilen von KANÄLE sind 33px hoch, die von PASS 27px, unter den 48px
  (7.2mm) der anderen Bedienelemente: nur so passen 9 Zeilen.
- Der Drehknopf wirkt auf SERVO MODUL nicht.
- Die kritische Grenze (ab Werk 4.00A je Port) ist der einzige schnelle Stopp der Kanäle
  des Moduls außerhalb eines TEST-Laufs, dessen Blockierregel am Modul
  läuft; die Kopie eines Fensters im Panel ist 50ms bis 300ms alt. Ein
  Modul, das die Blockierregel ablehnt, lässt die kritische Grenze als
  einzigen schnellen Stopp eines TEST-Laufs: der Bericht sagt es.
- Die Zeilen von BUS sind 27px hoch, unter den 48px der anderen
  Bedienelemente. Die Programmierer, die es öffnet, laufen auf ihren
  eigenen Bildschirmen; der Schienenstreifen von SERVO MODUL liegt nicht
  über ihnen.
- ALLE 9 LESEN liest KST- und Hitec-D-Servos. Es liest keinen ESC über ESC
  WIRE oder YGE: ein Port mit Gas wird übersprungen. Seine Zeit je Port ist
  nicht an Hardware gemessen.
- Die Zeilen von TEST sind 30px hoch, unter den 48px der anderen
  Bedienelemente. Seine Wahlen bleiben über einen Neustart nicht erhalten.
  Der Lauf setzt QUELLE BENCH, bindet aber keinen SERVO-PWM-Slot: das macht
  OUTPUTS. SCHIENE EIN eines Laufs zählt ab der Anforderung des Panels,
  30ms bis 100ms bevor das Modul sie nimmt (ein oder zwei
  Verbindungsintervalle, berechnet): die Grenze von 3000ms ist um so viel
  kürzer als eine ab der Bestätigung des Moduls.
- Die niedrigste Portspannung von TEST ist das niedrigste Fenstermittel:
  ein Einbruch kürzer als ein Fenster, 50ms, erscheint gemindert. Der
  INA3221 misst die Spannung eines Ports alle 24ms.
- Das Schienenpaket wird einmal je Verbindung angefordert; es kommt dann
  alle 100ms bis zum Ende der Verbindung, auch nach dem Verlassen von
  SERVO MODUL.
- SENSE_LIMIT, der einstellbare Alarm je Kanal, wird nicht auf SERVO MODUL
  gesetzt: das Modul nimmt kein Schreiben von SENSE_LIMIT. Die kritische
  Grenze jedes Ports setzt die Handy-App (SRV_TRIP); SERVO MODUL zeigt sie
  und setzt keine
  ([Servo Modul: Kritische Grenzen](Nodes-servo-de.md#kritische-grenzen)).
- Die Zeit einer Logzeile ist die Ankunft des Pakets am Panel; das Timing
  des Funks verschiebt sie um bis zu ein Verbindungsintervall (nicht
  gemessen).
- Die 20 Zeilen je Sekunde des Logs sind nicht an Hardware gemessen
  (Messung M1 des Plans).

## Ports des Servo Moduls als Ziel

Die Liste PORT von SERVO nennt die Ports des Servo Moduls `MODUL S1` bis
`MODUL S9`, solange SERVO MODUL in SETUP > WIRELESS eingeschaltet ist.
Eine Wahl braucht ein verbundenes Modul, dessen IOmcu Platine 4 ist; die
Ports eines Moduls mit Platine 3 werden hier nicht angeboten. Das Ziel
bleibt der Modulport, nie die lokalen Ausgänge. LIVE, SWEEP, RUDER,
LIMIT RUN und RUDER AUTO treiben einen Modulport; das Halten von TEST
startet SERVO MODUL > TEST an diesem Port
([TEST, LIMIT RUN und RUDER AUTO an einem Modulport](#test-limit-run-und-ruder-auto-an-einem-modulport)).
KST und HITEC führen ihre Sitzungen am Modulport und haben kein SERVO EIN.
[Bildschirme](Screens-bench-de.md#servo) beschreibt die Liste, die Ablehnungen
und die Portnamen.

### Programmierer an einem Modulport

KST und HITEC führen ihre Sitzungen an einem Modulziel. Die PORT-Zeile
der Sitzung und die Zeile PORT der BEREIT-Karte lesen `MODUL S3`; die
Versorgungszeile liest MODULSCHIENE, `EIN BEI VERBINDEN` mit der Spannung
der Sitzung, oder `EIN` hinter einem Blitz, solange der Port an liest, und
ein Tippen schaltet den Port dann aus wie das AUS des Bildschirms
SERVO MODUL. VERBINDEN wird abgelehnt, mit dem Namen des Ports und dem Grund
im Band und rot in der Zeile PORT, solange:

| Grund | Band |
| --- | --- |
| kein Seitentunnel zum Modul | `MODUL S3: SERVO MODUL NICHT BEREIT. SCHALTE ES EIN, AKTUALISIERE SEINE FIRMWARE` |
| der IOmcu des Moduls nicht binnen 2500ms gelesen (das Modul nimmt Reads nur auf einer Verbindung, die ein Halten auf seiner Karte angenommen hat) | `MODUL S3: DER IOMCU DES MODULS WIRD NOCH AUSGELESEN. WARTE KURZ` |
| der IOmcu des Moduls ist nicht Platine 4 | `MODUL S3: NUR AM SERVO MODUL(9x), DIESES HAT PLATINE 3. NIMM EINEN PROG-PORT` |
| kein Programmierport des Moduls auf dem Pin des Ports | `MODUL S3: KEIN PROG-PORT AUF DEM PIN. ORDNE IHN AUF OUTPUTS ZU` |
| dieser Programmierport ist ein DShot-Gas | `MODUL S3: SEIN PROGRAMMIERPORT IST EIN DSHOT-GAS. ÄNDERE IHN AUF OUTPUTS` |
| der STOP des Panels gesetzt | `MODUL S3: GESTOPPT. DRÜCKE STOP, DANN HALTE IHN 2s` |
| SERVO oder MOTOR EIN | `MODUL S3: SERVO ODER MOTOR IST EIN, ERST AUSSCHALTEN` |
| das Modulsignal EIN, beim Einschalten oder mit offener Einschaltkarte am Modul | `MODUL S3: DAS MODULSIGNAL IST EIN. SCHALTE ES ERST AUS` |
| der andere Programmierer hält einen Modulport | `MODUL S3: EINE ANDERE PROGRAMMIERUNG BELEGT EINEN MODULPORT. TIPPE DORT AUF VERLASSEN` |
| ein BEC speist den Port | `MODUL S3: EINE ANDERE QUELLE (BEC) SPEIST DIESEN PORT. TRENNE DEREN PLUSADER` |
| HITEC mit der klassischen Serie (HS-5xxx, HS-7xxx), der IOmcu des Moduls unter Link-Protokoll 4.47 | `MODUL S3: KEINE KLASSISCHE HITEC AM MODUL. NIMM EINEN PROG-PORT ODER D-SERIE` |

Der Einstieg eines klassischen Hitec-Servos wartet auf das zweite `+` des
Servos, das 250 bis 267ms nach dem ersten kommt. Ab Link-Protokoll 4.47
nimmt der IOmcu des Moduls beide `+` in einer Transaktion und prüft ihren
Abstand selbst
([Der classic-Einstieg in einer Transaktion](LinkHitec-de.md#der-classic-einstieg-in-einer-transaktion)),
der Einstieg braucht also keinen Schritt des Panels dazwischen und läuft
durch den Seitentunnel. Aktuelle Einschränkung: ein Modul mit älterem IOmcu
weist die klassische Serie mit der Zeile oben ab. Sein Einstieg bräuchte
ein Lauschen, das das Panel startet, sobald es das erste `+` zurückgelesen
hat, und durch den Tunnel kann dieses Lauschen nach dem zweiten `+`
starten. Die D-Serie hat kein solches Fenster und läuft an Modulports
jedes IOmcu mit der HITEC-Page.

Die Spannung der Sitzung ist auf 8.4V begrenzt, den höchsten Sollwert der
Modulschiene, ohne Stromgrenze des Panels. Die Grenzen des
SUPPLY-Bildschirms, die feste PROG 5V des Trägers und die Prüfung ihres
Eingangs gelten nur für die eigenen Ports des Panels: auf dem Träger setzt
der Programmierer Spannung und Strom eines Modulports wie bei einem PD
mini, und der SUPPLY-Bildschirm des Panels wird nicht gehalten. Eine Sitzung mit einer anderen Spannung als dem Sollwert der
Modulschiene schaltet die anderen Ports des Moduls aus, bis sie endet.
Ist ein anderer Port an, öffnet VERBINDEN zuerst die Seite `MODULPORTS
GEHEN AUS`: `KST MIT 5.00V SCHALTET S1, S2, S4 AUS`, der Sollwert, mit
dem die anderen Ports laufen (oder dass er nicht gelesen ist), ABBRECHEN und
`2s HALTEN: VERBINDEN`. Ein Grund, der kommt, während die Seite offen ist,
lehnt bei ihrem Halten ab. Die Regeln der Sitzung durch den Seitentunnel,
ihre Fehler und ihre Stopps stehen in
[Programmierer an den Ports des Moduls](Nodes-servo-de.md#programmierer-an-den-ports-des-moduls).

### LIVE, SWEEP und RUDDER an einem Modulport

Die Befehle des Bildschirms erreichen das Modul als seine BENCH-Befehle
(`RCNODE_OP_SRV_CMD`, [Servo Modul](Nodes-servo-de.md)). SERVO EIN braucht, in
dieser Reihenfolge; die erste, die fehlt, ist der Text der Zeile SIGNAL und des
Bands:

| Prüfung | Zeile |
| --- | --- |
| der Kanalstrom des Moduls läuft, sein letztes Paket jünger als 300ms | `MODUL S3: DAS SERVO MODUL SENDET KEINE KANÄLE. SCHALTE ES AUS UND EIN` |
| OUTPUTS und CHAN_CFG der IOmcu des Moduls über den Seitentunnel binnen 2500ms gelesen | `MODUL S3: AUSGÄNGE DES MODULS WERDEN NOCH AUSGELESEN. WARTE KURZ` |
| ein PWM-Slot treibt den GPIO des Ports (S1 bis S9 = GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32) | `MODUL S3: KEIN SERVO PWM ZUGEWIESEN, AUF OUTPUTS ZUWEISEN` |
| kein Programmierport hält den Pin anstelle des Slots | `MODUL S3: PROG-PORT BELEGT DEN PIN, AUF OUTPUTS SERVO PWM ZUWEISEN` |
| der erste Kanal des Slots ist eine Fläche (CHAN_CFG ROLE 1) | `MODUL S3: ALS GAS ZUGEORDNET, NICHT ALS SERVO. ÄNDERE ES AUF OUTPUTS` |
| seine QUELLE ist BENCH, wo die IOmcu PASS bedient | `MODUL S3: QUELLE IST NICHT BENCH, TIPPE DIE PORT-ZEILE FÜR BENCH` |
| die Schiene des Moduls ist an | `MODUL S3: MODULSCHIENE AUS, TAB VERSORGUNG VON SERVO MODUL SCHALTET SIE EIN` |
| der Port ist an, wo er einen Schalter hat | `MODUL S3: PORT AUS, TAB VERSORGUNG VON SERVO MODUL SCHALTET IHN EIN` |

Die BEREIT-Zeilen eines Modulziels:

| Zeile | Zeigt |
| --- | --- |
| PORT | `MODUL S3 1500us`: OUT, den Puls, den das Modul am Pin misst (Platine 4 vor Protokoll 4.46: den befohlenen Puls); `MODUL S3 --us` ohne einen; oder den Zustand der ersten fehlenden Prüfung (`KEIN KANALSTROM`, `NICHT AUSGELESEN`, `KEIN SERVO PWM`, `PROG-PORT BELEGT IHN`, `GAS`, `TIPPEN: BENCH`) |
| MODULSCH. | `EIN 6.02V`, `AUS`, `S3 AUS`, `--` ohne den Strom |
| SIGNAL | `2s HALTEN`, `AM MODUL HALTEN`, solange die Karte des Moduls wartet, `EIN` |

Ein Tippen auf PORT, solange die QUELLE des Kanals nicht BENCH ist und SERVO AUS
ist, fragt das Modul nach QUELLE BENCH; sonst öffnet es die Liste PORT.

Das 2s-Halten von SERVO EIN schaltet keine Versorgung ein: weder die lokale noch
Schiene oder Port des Moduls. Es fragt MODULSIGNAL EIN über den einen Zustand
des Prüfstands an ([Sicherheit, Zwei
IOmcus](Safety-de.md#zwei-iomcus-prüfstand-und-servo-modul)), der die Karte des
Moduls öffnet: 2s Halten auf dem Bildschirm des Moduls binnen 10s. Der
Bildschirm liest EIN, sobald der Frame des Moduls EIN liest. Das Einschalten
wird abgelehnt, wenn binnen 1000ms nach dem Halten keine Karte geht (der eine
Zustand des Prüfstands hat es abgelehnt, seine Zeile im Band), wenn die Karte
ohne ihr Halten schließt, und 11000ms nach dem Halten. Ein Modulsignal, das vor
dem Halten EIN war (MODULSIGNAL EIN), zählt für den Lauf 1000ms nach dem Halten,
ohne seither an das Modul gesendetes AUS.

Solange SERVO EIN ist, wirken Position, ZENTRIEREN, FREIGEBEN, SWEEP und HALTEN
wie an einem lokalen Port; Drehknopf, Dial und die Auslenkung von RUDER treiben
den Port über sie. TEMPO wendet das Panel an. Der Puls geht an das Modul als 0
bis 1000 von CHAN_CFG MIN_US bis MAX_US des Modulkanals. Ein Befehl geht, wenn
sich sein Wert ändert, höchstens alle 50ms, und derselbe Wert alle 100ms erneut,
damit die IOmcu des Moduls, die einen Kanal 500ms nach dem letzten Schreiben
loslässt, eine Position oder das Verweilen eines Sweeps hält; das Panel sendet
keinen, der 150ms oder älter ist, und das Modul schreibt auch keinen. Eine
Sweep-Kurve kürzer als 1000ms, eine Rate von SWEEP über 1.00Hz, wird abgelehnt
mit `SWEEP AM MODULPORT LÄUFT MIT HÖCHSTENS 1.00Hz: STELLE TEMPO NIEDRIGER`. Ein
HALTEN, FREIGEBEN oder ein Befehl, der einen Sweep beendet, beendet den Lauf
(MODULSIGNAL AUS an das Modul), wenn er den Befehlsring des Panels mit 8
Einträgen voll findet, statt verloren zu gehen. Eine Render-Schleife, die 1000ms
steht, stoppt den Lauf, wie sie einen lokalen stoppt. Ein laufender Sweep, über
1.00Hz gestellt, hält an, wo er ist. Ein neues TEMPO, oder ein neuer Bereich,
der die Kurve gleich lässt, lässt einen laufenden Sweep in seiner Phase
weiterlaufen.

Der Lauf endet, und kein Befehl geht danach, bei SERVO AUS (MODULSIGNAL AUS an
das Modul beim Drücken), jedem STOP und jedem Fehler, der Verbindung des Moduls
ohne Frame für 500ms, seinem 300ms alten Kanalstrom, dem Frame des Moduls,
dessen Signal AUS liest, 450ms ohne einen Befehl, den das Modul annahm, dem
Verlust des Bonds bei stehender Verbindung und dem Verlust der Verbindung zur
lokalen IOmcu (der Bildschirm beendet seinen Sweep und schaltet SERVO aus). Die
450ms (`SRV_CMD_GAP_MS`) zählen ab dem Senden des letzten Befehls, den das Modul
annahm, 50ms vor den 500ms, nach denen das Servo seine Position für die Ruhe des
Kanals verlässt; ein später angenommener Befehl entschuldigt sie nicht. Bis ein
Befehl neben der Mitte verlangt ist, und nachdem einer der Mitte angenommen
wurde, steht das Servo selbst in der Ruhe, und die Grenze ist 4000ms
(`SRV_CMD_REST_MS`). Ein unter Befehlen verlorener Bond zählt sofort. Beides ist
ein Fehler: STOP wird gesetzt, an Modul und Prüfstand gehen alle Ausgänge aus,
und das Band liest
`SERVO MODUL NAHM KEINE BEFEHLE AN: HOLE ES NÄHER. DRÜCKE STOP, HALTE IHN 2s, DANN NEU EIN`.
Danach geht kein Befehl; einer, der bei den 450ms schon unterwegs ist, erreicht
das Modul noch, also kann ein Servo, das seine Position verließ, dorthin
zurückgehen, bis das AUS da ist. Ist noch kein Befehl verlangt, beendet ein
verlorener Bond den Lauf allein mit MODULSIGNAL AUS. STROM, die Schienenzeile
und der Plot zeigen den mittleren Strom und die Spannung des Ports aus dem
Kanalstrom des Moduls, mit dem Namen des Ports (`MODUL S3`) als Messgerät; jede
liest Striche, sobald das letzte Paket des Stroms 300ms alt ist. Der Plot nimmt
einen Punkt je Kanalpaket (20 oder 10 je Sekunde), keinen von einem lokalen
Messgerät; seine Zeitachse ist die Periode des Stroms, und ein Wechsel der
Periode startet ihn neu. SWEEP wird angeboten, wenn am Modulport eine Fläche
zugewiesen ist, was die lokalen Ausgänge der IOmcu auch zeigen.

Grenzen an einem Modulport:

- Eine Bluetooth-Verbindung, deren Writes je 150ms oder länger dauern,
  trägt keinen Befehl: mit jeder Antwort ist wieder ein KEEPALIVE fällig,
  das das Modulsignal EIN hält, also endet der Lauf an den 450ms oben. Writes
  bis 149ms tragen die Befehle des Laufs; mit einem weiteren Write des Panels
  zwischen zweien davon, etwa einem Tippen auf SERVO MODUL, bis 85ms. Eine
  einzelne Störung, die die 300ms des Moduls für das KEEPALIVE und die
  300ms des Stroms einhält, beendet keinen Lauf (`test_servo_node_gap`,
  sonst Writes von 15ms). Die Dauer eines Writes ist nicht an Hardware
  gemessen.
- SERVO EIN schaltet weder Schiene noch Port des Moduls ein; der Tab VERSORGUNG
  von SERVO MODUL tut es, mit seinem eigenen 2s-Halten.
- Der Lauf schaltet am Modul nur die Ruder ein (`LINK_ARM_SURFACE`) und nur auf
  Board 4: ein Kanal, als Motor oder als PASS-through-Gas gebunden, bleibt aus,
  mit Strom oder ohne. MODULSIGNAL EIN schaltet jede Rolle ein (`LINK_ARM_ALL`).
  Ein Modul, das MODULSIGNAL EIN für jede Rolle eingeschaltet ließ, bleibt es
  für den Lauf. Kein SERVO-Bildschirm befiehlt einen Gaskanal: SRV_CMD schreibt
  nie einen.
- Ein Puls jenseits des CHAN_CFG-Bereichs des Modulkanals wird an dessen
  Ende gehalten; der Bereich des Profils ändert den des Moduls nicht.
- Die Bildschirme von SERVO weisen keinen Slot an der IOmcu des Moduls zu;
  die Zeile nennt OUTPUTS, wo diese Zuweisung geschieht.
- Ein Befehl erreicht das Servo bis zu etwa 150ms nach einem lokalen bei
  50ms Verbindungsintervall: berechnet, nicht gemessen.

### TEST, LIMIT RUN und RUDER AUTO an einem Modulport

Der IOmcu des Moduls misst keine Stellzeit an einem Modulport.
SERVO_SENSE und SERVO_WIN bedienen einen INA3221-Kanal, den FAST-Kanal
von SENSE_MAP; der Seitentunnel nimmt keinen Schreibzugriff auf
SENSE_MAP oder SERVO_SENSE; und eine Erfassung nennt einen Ausgangskanal
0 bis 7, S9 hat also keinen. Jeder Lauf an einem Modulport liest
stattdessen den Kanal des Ports aus den 50ms-Messfenstern des Moduls in
RCNODE_T_SRV_WIN: mittleren und höchsten Strom und mittlere
Portspannung, gestempelt mit der Ankunft des Pakets am Panel. Das Paket
trägt keinen niedrigsten Strom und keine niedrigste Spannung; beide
lesen als Mittelwert. Ein Stromwert am Ende des Messbereichs des
INA3221 fehlt im mittleren und höchsten Strom, und das Clip-Bit des
Pakets für den Port markiert sein Fenster: LIMIT RUN und RUDER AUTO
enden daran wie an einem lokalen Wert am Bereichsende, ein Fehler mit
allen Ausgängen aus. Die Stellzeit wird an einem Modulport nicht
bewertet.

2s HALTEN: SERVO EIN + START von TEST bei einem Modulziel startet SERVO MODUL >
TEST nur an diesem Port ([TEST](#test)) mit den Stufen, Grenzen und
HV-SERVO von SERVO > TEST und öffnet SERVO MODUL auf dem Tab TEST. Dort
zeigt sich der Lauf, TEST BEENDEN stoppt ihn beim Drücken, und seine
Dateien NTESTnnn werden geschrieben. Die Zeile PORT der BEREIT-Karte
nennt, was SERVO MODUL > TEST ablehnt; MESSGERÄT liest `MODUL S3`, MODULSCH.
die Schiene, die der Lauf selbst einschaltet und einstellt.

LIMIT RUN und RUDER AUTO lesen und programmieren das Servo auf der
Leitung, auf der sie pulsen, und der IOmcu gibt einen Pin an einen
Besitzer: einen OUTPUTS-Slot oder einen Programmierport. An einem Modulport
nutzen beide Läufe einen Programmierport des Modul-IOmcu für die Pulse und
die Sitzungen, wie der PROG-PORT des Panels bei einem lokalen Servo. S3 für
einen Lauf einrichten:

1. SERVO MODUL > KANÄLE, ein Tippen auf das Quellen-Tag von S3: BENCH. Bis
   dahin hält PASS-THROUGH den Pin des Ausgangs.
2. OUTPUTS, Segment `SERVO MODUL`: ist SERVO PWM auf S3 angehakt, SERVO PWM
   wählen und S3 abwählen.
3. Die Liste PROTOKOLL, letzte Zeile, `PROG-PORT`: S3 antippen. Die Zelle
   zeigt `PROG-PORT 1`.
4. SERVO MODUL > VERSORGUNG: die Schiene auf 5.00V und ein, S3 ein.
5. SERVO, PORT `MODUL S3`, KST oder HITEC als Programmierer, LIMIT RUN oder
   RUDER AUTO, `2s HALTEN: SERVO EIN + START`. Zeigt die Zeile SIGNAL
   `2s HIER, 2s AM MODUL`, dann das 2s-Halten der RUN-Karte am Modul.

Der Port bleibt eingerichtet: er steht im Flash des IOmcu. LIVE, SWEEP,
RUDER und TEST brauchen stattdessen SERVO PWM auf dem Pin. Ein Servo, das
kein Programmierer liest, läuft im LIMIT RUN mit NUR SUCHEN und SERVOPULSE
auf BEHALTEN: die Suche geht dann von PULS MITTE bis PULS MIN und PULS MAX,
wie an einem lokalen Port. SUCHEN + PROGRAMMIEREN und RUDER AUTO enden nach
dem ersten VERBINDEN, ohne ein Ende zu suchen.

START braucht, nach Kanalstrom und Seiten des Moduls wie bei LIVE:

| Prüfung | Zeile PORT | Zeile im Band |
| --- | --- | --- |
| nichts hält den Pin des Ports | `KEIN PROG-PORT` | `MODUL S3: DER LAUF BRAUCHT PROG-PORT AUF DEM PIN. ORDNE IHN AUF OUTPUTS ZU` |
| ein OUTPUTS-Slot hält ihn | `AUSGANG BELEGT IHN` | `MODUL S3: EIN AUSGANG BELEGT DEN PIN, DER LAUF BRAUCHT PROG-PORT: AUF OUTPUTS ÄNDERN` |
| der Programmierport hat FUNKTION KEINE | `FUNKTION KEINE` | `MODUL S3: SEIN PROG-PORT HAT FUNKTION KEINE, AUF OUTPUTS UNTER PROG-PORT ANTIPPEN` |
| der Slot eines Gases oder ein DShot-Programmierport | `GAS` | `MODUL S3: ALS GAS ZUGEORDNET, NICHT ALS SERVO. ÄNDERE ES AUF OUTPUTS` |
| QUELLE ist nicht BENCH | `TIPPEN: BENCH` | `MODUL S3: QUELLE IST NICHT BENCH, TIPPE DIE PORT-ZEILE FÜR BENCH` |

LIMIT RUN und RUDER AUTO laufen an einem Modulport mit ihren eigenen
Schritten:

| Teil | An einem Modulport |
| --- | --- |
| Messung | die Fenster des Ports; die Stille der Messung ist die 300ms des Kanalstroms, nicht die 200ms des INA3221 |
| Pulsrate | die 50Hz des Programmierports, die der Bericht festhält und die Ratenprüfung von RUDER AUTO auf BEREICH liest; die Rate des lokalen Profils erreicht das Modul nicht |
| Befehle | Writes auf CMD des Ports durch den Seitentunnel, bei jeder Änderung und alle 100ms, je ein Tunnel-Job (30 bis 100ms, berechnet); ein abgelehnter Befehl oder 400ms ohne angenommenen ab dem Senden des letzten, auch wenn ein später die Lücke beendet, ist ein Fehler mit allen Ausgängen aus |
| Versorgung | die Schiene des Moduls über den Schalter des Ports; kein PD mini, kein PROG 5V, kein PORT PWM |
| Schiene | 4.90 bis 5.10V vor START (`MODUL S3: MODULSCHIENE AUF 5.00V STELLEN, TAB VERSORGUNG VON SERVO MODUL`): die Sitzungen des Programmierers laufen mit 5.00V, und der Lauf schaltet weder Schiene noch Port |
| Programmierer | KST und HITEC D-Serie über den Seitentunnel ([Programmierer an einem Modulport](#programmierer-an-einem-modulport)); der Schalter des Ports schaltet das Servo für jede Sitzung aus und ein |
| SIGNAL | das 2s-Halten am Panel für den ganzen Lauf, an einem gekoppelten Modul mit APP MODE ein, ohne anderen Port ein und mit dem Sollwert bei 4.90 bis 5.10V ([Die Freigabe des Panels](Nodes-servo-de.md#die-freigabe-des-panels)). Sonst zeigt die Zeile SIGNAL `2s HIER, 2s AM MODUL`: Das erste Einschalten öffnet die RUN-Karte des Moduls (`LAUF EINSCHALTEN?`), und ihr Halten gibt die Freigabe für den Lauf ([Die Laufreigabe](Nodes-servo-de.md#die-laufreigabe)). Ist das Modulsignal vorher EIN, wird START abgelehnt. Das Einschalten nach jeder Sitzung des Programmierers braucht keine Karte. Ablauf und Lauf warten für jedes Einschalten bis zu 12000ms (die Karte schließt nach 10000ms, das Panel gibt nach 11000ms auf, eine Sekunde mehr für den Frame, der es liest). Die Freigabe endet mit dem Lauf, einem STOP, jedem Fehler, der Verbindung, dem Dial oder dem Verlassen des Bildschirms; der nächste Lauf braucht ein neues Halten |
| Blockieren | die Blockierregel des Moduls am Port, 1.00A für 400ms: 8 der 50ms-Messfenster des Moduls, bei jeder Rate des Kanalstroms (20 oder 10 Pakete je Sekunde). Der Lauf fordert den Strom mit 20 Paketen je Sekunde an. Das Panel bewertet die empfangenen Fenster auch, jedes einmal, und stoppt 2 Fenster nach der Regel des Moduls; ein Fenster, das der Strom nicht trug (bei 10 Paketen je Sekunde jedes zweite), zählt nie, und die Zählung des Panels beginnt danach neu. Ein Fenster ohne Strommessung des Ports beginnt beide Zählungen neu |

Jedes Einschalten richtet zuerst den Port ein, solange das Modulsignal AUS ist:
MIN_US und MAX_US auf die Pulse des Laufs, SLEW auf 0, den Befehl auf die Mitte,
den Puls ein. Der Bereich ist PULS MIN bis PULS MAX; für RUDER AUTO erweitert
auf den seiner Marge für jeden NEUTRAL von 1360us bis 1640us, wie seine Zeile
BEREICH ihn prüft (936 bis 2064us bei 10% mit STANDARD PWM); für einen LIMIT RUN
der Hitec-D-Serie 850 bis 2150us. Er liegt symmetrisch um PULS MITTE, daher ist
die Mitte, auf der der Puls beim Einschalten des Moduls steht, der Puls, von dem
die Rampen des Laufs ausgehen. CMD des Ports hat darüber 1000 Schritte, 1.1us je
Schritt bei 10% und 1.6us bei 50%. Die drei Werte stehen im Flash des IOmcu und
werden nur geschrieben, wo sie abweichen. Ein Port, der nicht binnen 1000ms
eingerichtet ist oder einen Write ablehnt, lehnt das Einschalten ab: keine Karte
öffnet, und der Pin bleibt ruhig. Nach dem Lauf geht der Puls des Ports wieder
aus. TEST treibt einen OUTPUTS-Slot, dessen CHAN_CFG-SLEW der IOmcu des Moduls
selbst anwendet: es lehnt START auf PORT bei einem SLEW ungleich 0 ab
(`MODUL S3: DAS MODUL BEGRENZT DEN AUSGANG AUF 0.1%/s. ORDNE AUF OUTPUTS PROG-PORT ZU`,
SLEW in Zehnteln eines Prozents der Spanne je Sekunde). Vom Start bis zum Ende
hält ein Lauf den Port, wie START ihn fand: seine ARMs nach jeder Sitzung des
Programmierers und seine Bereichsprüfung nehmen ihn, auch wenn die Sitzung das
Abbild des Moduls im Seitentunnel veralten lässt (2500ms), und OUTPUTS schreibt
solange keine Bindung des Moduls.

Ein Ablauf SERVO EIN + START, der vor dem Lauf scheitert (sein Einschalten nicht
in 12000ms angenommen, eine Zeile darunter abgelehnt), sendet dem Modul
MODULSIGNAL AUS, Port AUS und Schiene AUS und schaltet keine lokale Versorgung.

Was einen Lauf an einem Modulport beendet, jedes mit MODULSIGNAL AUS, Port AUS und
Schiene AUS sofort angefordert (ein Fehler
schaltet alle Ausgänge ab), und die Zeile `ABGEBROCHEN` des Berichts mit dem
Grund:

| Ende | Grund im Bericht | Fehler |
| --- | --- | --- |
| LAUF BEENDEN, beim Drücken | `vom Bediener gestoppt` | nein |
| STOP des Panels | `STOP` | nein: der STOP ist schon gesetzt |
| ein Fehler des Prüfstands, Verlust des Dial | `ERROR` mit seinem Ort, `ERROR DIAL` | nein: der STOP ist schon gesetzt |
| Verbindung des Moduls ohne Frame für 500ms | `Servo Modul weg` | ja |
| kein Fenster für 300ms | `Servo Modul weg` | ja |
| ein Fenster zweimal in 10s verspätet: 2 Perioden plus 50ms oder mehr (150ms bei 20 Paketen je Sekunde, 250ms bei 10); eine Verspätung wird überbrückt | `Modulfenster 2x spät in 10s` | ja |
| das Modulsignal geht aus, während der Lauf treibt | `Modulsignal ging aus` | ja |
| der Blockierstopp des Moduls | `Blockierstopp am Servo Modul` | ja |
| die Blockierbewertung des Panels | `1s über Blockierschwelle` | ja |
| eine Sitzung des Programmierers über den Seitentunnel 1000ms ohne Antwort | `Modulsitzung weg: 1000ms` | ja |
| Auslösen der Schiene | `Netzteil abgeschaltet` | ja |
| die eigenen Schutzregeln des Laufs: ein Messwert bei 3.0A, das Ende der Messung, die Blockierregel des LIMIT RUN und ein Fenster ohne Schiene; bei RUDER AUTO das Festlaufen und die Winkelquelle | der Grund des Laufs | ja |
| die eigenen Ergebnisse des Laufs: der Wechsel der Bank nicht in 12000ms, ein Schritt des Programmierers, was das Servo hält | der Grund des Laufs | nein; jeder Ausgang aus |
| ein Puls jenseits des Bereichs des Ports, den das Modul an dessen Ende halten würde | `Puls über Modulkanalbereich` | ja |

Jedes als Fehler markierte Ende zählt als einer: das Panel hält seinen STOP, und
das Alarmband liest `LAUF AM SERVO MODUL BEENDET: <Grund>. ALLE AUSGÄNGE AUS`.

Grenzen an einem Modulport:

- Die Freigabe der RUN-Karte endet nach 30000ms MODULSIGNAL AUS; das nächste
  Einschalten öffnet dann wieder die RUN-Karte. Eine Sitzung des Programmierers,
  die länger dauert, braucht ein zweites Halten.
- Stellzeit, Zeitmessung der Bewegung und der Brown-out-Gang von SERVO >
  TEST laufen wie in SERVO MODUL > TEST, nicht wie im lokalen TEST.
- Die Blockierregel mit 1.00A für 400ms ist die von LIMIT RUN; die
  Blockierschwelle von SERVO > TEST gilt nicht für LIMIT RUN und RUDER
  AUTO.
- Nicht an Hardware gelaufen: die Laufreigabe zwischen den Sitzungen, die
  Ankunftsschwankung der Fenster bei belegtem Funk und der Brown-out-Gang
  am Sollwert der Schiene.

## Servoläufe ohne SERVO-Seite

`shared/ui/include/servo_run/servo_run.h` startet RUDER AUTO, LIMIT RUN, TEST und
CENTER für eine andere Seite des Panels: eine Konfiguration, eine Liste
dessen, was den Start zurückhält, 2s Halten, der Zustand, STOP und ein
Ergebnis. Die Läufe, ihr Schutz und ihre Dateien sind die der SERVO-Seiten;
die Einstellungen der SERVO-Seiten stehen nach einem Lauf unverändert. Die
Serien von [MODELL](Planes-de.md) laufen darauf.

- CENTER bringt den Servo eines Ports auf PULS MITTE und hält ihn dort, bis der
  Strom 500ms lang innerhalb von 100mA bleibt, frühestens 1000ms nach dem
  letzten Puls der Fahrt. Wo der Servo steht, ist nicht bekannt: Der erste Puls
  ist schon PULS MITTE, und der Servo fährt mit seiner eigenen Geschwindigkeit
  dorthin, ohne Rampe. Dann gehen SERVO und alle Ausgänge aus. Ein Servo, der in
  5s nicht zur Ruhe kommt, beendet den Lauf mit allen Ausgängen aus. Das
  Ergebnis hält zwei Ströme, jeder der Mittelwert von Fenstern zu 50ms: den
  höchsten, die Fahrt eingeschlossen, und den in Ruhe. Ein höchster Strom unter
  20mA beendet CENTER als FAIL, kein Servo zu sehen: Das ist der kleinste Strom,
  an dem eine Bewegung erkannt wird. Ein Servo, der schon auf PULS MITTE stand
  und mit weniger hält, endet ebenso. Ein Strom in Ruhe über 150mA beendet es
  als FAIL, blockiert oder belastet. Um so viel liegt er über dem freien Strom,
  wenn LIMIT RUN ein Klemmen sieht, hier von 0 aus gezählt. Die Grenzen 100mA
  und 150mA sind gewählt, nicht gemessen. CENTER läuft mit 5.0V, liest keinen
  Servo und schreibt keine Datei.
- RUDER AUTO und LIMIT RUN können nach einer ersten Bewegung fragen, bevor
  etwas geschrieben wird: Der Servo geht von PULS MITTE 20% des Wegs zu PULS
  MAX, höchstens 100us, bleibt dort, und die Änderung des Winkels wird
  genannt, beim Winkelmodul die Schwerkraft davor und danach, die die Scharnierlinie zeigt. Der Aufrufer antwortet weiter
  oder beenden. Die Frage kommt nur, wenn der Aufrufer sie einschaltet.
- Ein Lauf, der schreibt, kann den Servo vor dem ersten Schreiben mit einem
  erwarteten vergleichen: Hersteller, Modell, Seriennummer, Endpoints und
  Pulse. Weichen sie ab, fragt er. Ein Servo von KST oder Chaservo nennt seine
  Register und weder Modell noch Seriennummer; ein anderes 20k_sel zählt als
  anderes Modell, das gleiche 20k_sel sagt über das Modell nichts. Ein
  Hitec-Servo der D-Serie nennt sein Modell, ein klassischer Hitec-Servo
  Namen und Seriennummer.
- STOP beendet den Lauf sofort, auch während einer Frage. Ohne Antwort in 30s
  endet der Lauf mit allen Ausgängen aus. Während der Vergleich wartet, beendet
  ein Fehler den Lauf sofort: Versorgung weg, ausgelöst oder aus, die Schiene
  unter 3.0V, der Programmierer ohne den Port, und an einem Port des
  Servo Moduls ein Ausschalten oder ein Fehler des Moduls.
- Die Familie des Programmierers lässt sich vom Servo lesen: Der Lauf
  verbindet sich als der Hersteller, den das Etikett des Servos nennt, ohne
  einen als KST, und als der nächste, solange kein Servo antwortet. Ein
  Hersteller ohne Antwort ist kein Fehler, solange ein weiterer übrig ist;
  ist keiner übrig, endet der Lauf mit allen Ausgängen aus und Code 201. LIMIT RUN
  und RUDER AUTO programmieren mit 5.0V. LIMIT RUN weist einen Hitec-Servo
  ab, dessen Pulse, 850us bis 2150us bei der D-Serie und 900us bis 2100us bei
  einem klassischen, nicht innerhalb von PULS MIN und MAX liegen. Betrifft das
  eine Familie, die der Lauf nach der ersten versucht, enthält die Liste vor
  dem Start eine Warnung.
- TEST nimmt 4.8V, 6.0V, 7.4V oder 8.4V. Bei WINKELQUELLE NODE enthält die
  Liste vor dem Start eine Warnung: TEST bewegt den Servo mit voller
  Geschwindigkeit, und das Winkelmodul am Ruder kann sich lösen. An einem
  Modulport setzt der Aufrufer BEWEGUNG und EINBRUCH-GRENZE,
  und die Dateien gehen als `automatic test_nnn.csv` und `.txt` in den Ordner
  des Servos.

### Kennzahlen der Gründe

Ein Ergebnis nennt seinen Grund mit einer Zahl, die über die
Firmwareversionen gleich bleibt. 1 bis 99 ist das Ende durch einen Menschen:
das Ergebnis heißt STOPPED. Ab 100 heißt es ABORTED, FAIL oder NOT STARTED. Die
Namen sind die von `servo_run_code_t`.

| Kennzahl | Name | Grund |
|----------|------|-------|
| 0 | `SERVO_RUN_C_NONE` | kein Grund: der Lauf hat bestanden, oder keiner ist beendet |
| 1 | `SERVO_RUN_C_STOP` | STOP gedrückt: der des Panels oder der des Laufs |
| 2 | `SERVO_RUN_C_LEFT` | die Seite verlassen, oder der Lauf von seinem Aufrufer beendet |
| 3 | `SERVO_RUN_C_SETTINGS` | eine Einstellung des Laufs geändert |
| 4 | `SERVO_RUN_C_DECLINED` | eine Frage des Laufs mit seinem Ende beantwortet |
| 5 | `SERVO_RUN_C_NO_ANSWER` | keine rechtzeitige Antwort: 30s, 300s für ein Ende nahe der Mitte |
| 100 | `SERVO_RUN_C_BENCH_STOP` | ein Stopp, den niemand gedrückt hat: die Gegenstelle, ein toter Touch, ein Fehler. Der Text dieses und jedes anderen Grundes nennt den Ort eines Fehlers dahinter, `ERROR TOUCH` |
| 101 | `SERVO_RUN_C_DISARMED` | SERVO ging im Lauf aus, durch SERVO AUS oder durch einen Fehler |
| 102 | `SERVO_RUN_C_LINK` | die Verbindung zur IOmcu verloren |
| 103 | `SERVO_RUN_C_TOUCH` | Touch-Ereignisse verloren |
| 104 | `SERVO_RUN_C_NO_SWITCH` | SERVO ging nicht aus oder nicht an, als der Lauf es verlangte |
| 105 | `SERVO_RUN_C_FAULT` | ein Fehler des IOmcu im Band während eines Starts oder der Reihe von CENTER |
| 110 | `SERVO_RUN_C_SUPPLY_LOST` | das Netzteil antwortet nicht |
| 111 | `SERVO_RUN_C_SUPPLY_TRIP` | das Netzteil hat abgeschaltet |
| 112 | `SERVO_RUN_C_SUPPLY_OFF` | der Ausgang des Netzteils ging aus |
| 113 | `SERVO_RUN_C_SUPPLY_STALE` | seit 1.5s kein neuer Messwert des Netzteils |
| 114 | `SERVO_RUN_C_SUPPLY_NOT_ON` | der Ausgang des Netzteils kam nicht |
| 115 | `SERVO_RUN_C_SUPPLY_SET` | ein Sollwert nicht übernommen |
| 116 | `SERVO_RUN_C_SUPPLY_CAP` | eine Stufe über den Grenzen des Netzteils |
| 117 | `SERVO_RUN_C_SUPPLY_CC` | das Netzteil in der Strombegrenzung |
| 118 | `SERVO_RUN_C_SUPPLY_CHANGED` | Sollwerte oder die Spannung der Schiene geändert |
| 119 | `SERVO_RUN_C_RAIL_LOW` | ein Messfenster ohne die Spannung der Schiene |
| 120 | `SERVO_RUN_C_METER_STALE` | kein Messfenster des INA3221 |
| 121 | `SERVO_RUN_C_METER_RESET` | der INA3221 hat sich zurückgesetzt |
| 122 | `SERVO_RUN_C_METER_SILENT` | der INA3221 antwortet nicht |
| 123 | `SERVO_RUN_C_METER_EMPTY` | Messfenster ohne Strom |
| 124 | `SERVO_RUN_C_METER_SETUP` | die Einrichtung des INA3221 ist weg |
| 125 | `SERVO_RUN_C_METER_OTHER` | ein anderer Messer hat übernommen |
| 130 | `SERVO_RUN_C_AS5600_SILENT` | kein Winkel vom AS5600 |
| 131 | `SERVO_RUN_C_AS5600_GAPS` | dasselbe zweimal in 10s |
| 132 | `SERVO_RUN_C_IMU_SILENT` | kein Winkel von der IMU |
| 133 | `SERVO_RUN_C_IMU_GAPS` | dasselbe zweimal in 10s |
| 134 | `SERVO_RUN_C_ANGLE_SILENT` | kein Winkel vom Winkelmodul |
| 135 | `SERVO_RUN_C_ANGLE_GAPS` | dasselbe zweimal in 10s |
| 136 | `SERVO_RUN_C_ANGLE_LOST` | RUDER AUTO: die Winkelquelle gibt keinen |
| 140 | `SERVO_RUN_C_NODE_LOST` | die Verbindung zum Servo Modul verloren |
| 141 | `SERVO_RUN_C_NODE_LATE` | Messfenster des Servo Moduls zu spät |
| 142 | `SERVO_RUN_C_NODE_LEFT` | das Modulsignal ging aus |
| 143 | `SERVO_RUN_C_NODE_STALL` | der Blockierstopp des Servo Moduls |
| 144 | `SERVO_RUN_C_NODE_SESSION` | die Sitzung des Programmierers über das Servo Modul abgerissen |
| 145 | `SERVO_RUN_C_NODE_RANGE` | ein Puls über dem Bereich des Modulkanals |
| 146 | `SERVO_RUN_C_NODE_TRIP` | die Schiene des Servo Moduls hat ausgelöst |
| 147 | `SERVO_RUN_C_NODE_RAIL` | die Schiene des Servo Moduls oder der Port kam in 3000ms nicht |
| 148 | `SERVO_RUN_C_NODE_PREP` | Port des Servo Moduls nicht eingerichtet: Quellen, Sollwert oder Einstellungen nicht zurückgelesen |
| 149 | `SERVO_RUN_C_NODE_CARD` | das Halten auf der Karte des Servo Moduls blieb aus |
| 150 | `SERVO_RUN_C_NODE_CMD` | das Servo Modul nahm keine Befehle an |
| 151 | `SERVO_RUN_C_NODE_SAFE` | am Servo Modul ausgeschaltet, während der Vergleich wartet |
| 152 | `SERVO_RUN_C_NODE_ERROR` | ein Fehler am Servo Modul, während der Vergleich wartet, beim Start oder zwischen zwei Ports |
| 153 | `SERVO_RUN_C_NODE_ARM` | MODULSIGNAL EIN nicht angenommen: abgelehnt, oder ein AUS kam danach |
| 154 | `SERVO_RUN_C_NODE_STOP` | STOP am Servo Modul gedrückt |
| 200 | `SERVO_RUN_C_PROG` | eine Sitzung des Programmierers ist gescheitert |
| 201 | `SERVO_RUN_C_NO_SERVO` | kein Servo des Programmierers gelesen |
| 202 | `SERVO_RUN_C_WRITE` | ein Schreiben abgelehnt oder verloren |
| 203 | `SERVO_RUN_C_WRITE_CAP` | die meisten Schreibvorgänge eines Laufs erreicht |
| 204 | `SERVO_RUN_C_OTHER_VALUES` | der Servo hält andere Werte, als der Lauf schrieb |
| 205 | `SERVO_RUN_C_MAPPING` | das Ende, das ein Register bewegt, nicht gefunden |
| 206 | `SERVO_RUN_C_RESERVE` | eine RESERVE über 0% bei einem Hitec-Servo |
| 300 | `SERVO_RUN_C_CURRENT` | ein Messwert von 3.0A oder mehr |
| 301 | `SERVO_RUN_C_CLIPPED` | ein Messwert über dem Bereich des Messers |
| 302 | `SERVO_RUN_C_STALL` | der Servo blockiert |
| 303 | `SERVO_RUN_C_BINDS` | das Ruder klemmt vor seinem Ausschlag |
| 304 | `SERVO_RUN_C_NOT_STILL` | der Winkel kam nicht rechtzeitig zur Ruhe |
| 305 | `SERVO_RUN_C_NOT_AT_REST` | CENTER: der Servo nicht ruhig in 5s |
| 306 | `SERVO_RUN_C_SEARCH_LONG` | eine Suche über ihrer Zeit |
| 307 | `SERVO_RUN_C_SMALLEST` | der Servo klemmt beim kleinsten Wert |
| 308 | `SERVO_RUN_C_STILL_BINDS` | ein Ende klemmt nach dem Programmieren |
| 309 | `SERVO_RUN_C_NO_STOP` | kein Anschlag nach dem Schreiben gefunden |
| 310 | `SERVO_RUN_C_BEFORE_NEUTRAL` | ein freies Ende nicht hinter NEUTRAL |
| 311 | `SERVO_RUN_C_NEUTRAL` | NEUTRAL außerhalb der Pulse des Servos |
| 312 | `SERVO_RUN_C_RANGE` | die Pulse des Servos über PULS MIN oder PULS MAX hinaus |
| 313 | `SERVO_RUN_C_REGISTER` | der Ausschlag braucht einen Wert außerhalb des Registers |
| 314 | `SERVO_RUN_C_NO_EFFECT` | Schreiben bewegt das Ruder nicht |
| 315 | `SERVO_RUN_C_VALUE_FAR` | ein Wert zu weit von seiner Schätzung, nicht geschrieben |
| 316 | `SERVO_RUN_C_VERIFY` | eine letzte Messung neben dem Ziel |
| 317 | `SERVO_RUN_C_STOP_SHORT` | ein mechanischer Anschlag vor dem Ausschlag |
| 318 | `SERVO_RUN_C_LIMITS` | TEST: eine Grenze seines Berichts überschritten |
| 319 | `SERVO_RUN_C_NOT_SEEN` | CENTER: unter 20mA auf dem ganzen Weg und in Ruhe; LIMIT RUN ohne Antwort: beide Enden frei, unter 20mA auf dem ganzen Weg |
| 320 | `SERVO_RUN_C_LOADED` | CENTER: über 150mA in Ruhe |
| 321 | `SERVO_RUN_C_AT_CENTER` | ein Ende höchstens 30us neben der Mitte: der Strom steigt daneben |
| 322 | `SERVO_RUN_C_END_NEAR` | ein Ende unter 40% des Weges seiner Seite, vom Menschen gelassen |
| 323 | `SERVO_RUN_C_ROOM` | RUDER AUTO in der Serie eines Modells: das gelesene Servo dreht das Ruder zu nahe an die Senkrechte für das Winkelmodul; nichts geschrieben |
| 325 | `SERVO_RUN_C_NEW_CENTER` | FINE CENTER: das neue NEUTRAL liegt außerhalb von 1360 bis 1640us; nichts geschrieben. FINE CENTER ist in jedem Image gesperrt (`SERVO_FINE_KST_SIGN`, [Modelle](Planes-de.md)), deshalb endet kein Lauf damit |
| 326 | `SERVO_RUN_C_NARROW` | LOAD RUN: unter 200us zwischen den beiden Enden. Keine Seite startet einen LOAD RUN, deshalb endet kein Lauf damit |
| 400 | `SERVO_RUN_C_REFUSED` | der Start abgelehnt: servo_run_blocked() listet, warum |
| 401 | `SERVO_RUN_C_START_PWM` | der Start: kein Puls am Port |
| 402 | `SERVO_RUN_C_START_5V` | der Start: PROG 5V kam nicht |
| 403 | `SERVO_RUN_C_START_PD` | der Start: der PD mini kam nicht |
| 404 | `SERVO_RUN_C_START_ARM` | der Start: SERVO ging nicht an |
| 405 | `SERVO_RUN_C_START_RUN` | der Lauf lehnte seinen Start ab |
| 406 | `SERVO_RUN_C_START_FAILSAFE` | der Start: das Failsafe der IOmcu steht |

## Voraussetzungen

Die Strommessung an der Servoschiene. Die Endlagensuche liest den
INA3221-Kanal, der das Ziel des Testers überwacht, verdrahtet und
bestückt in SETUP > SENSORS, und sonst nichts. Der Abgleich braucht einen Sensor für den gemeinsamen Strom beider
Ausgänge; dieser Sensor ist nicht bestückt, der Abgleich läuft deshalb nur mit
einem simulierten Servo. Die Vorgabewerte stammen aus `servo_limit_defaults()`
in `shared/servo/` und `servo_sync_defaults()` in `test/host/`. Der automatische Test liest den INA3221 oder den PD mini, oder läuft am
Netzteilmodell des Panels. Das Programmieren von LEFT ANGLE und RIGHT ANGLE
braucht den Programmierport ([Servo-Programmierer](ServoProgrammer-de.md)).

Der PWM-Treiber (Pulsweitenmodulation) des IOmcu erzeugt die Pulse;
[DShot und die Ausgangstreiber](DShot-de.md) beschreibt ihn.
Die geplanten Arbeiten stehen in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
