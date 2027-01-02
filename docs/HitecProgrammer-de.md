# Servoprogrammierung für Hitec-Servos

<sub>[English](HitecProgrammer.md) · **Deutsch**</sub>

Auf der Seite HITEC änderst du die Einstellungen, die in einem Hitec-Servo
gespeichert sind, zum Beispiel Mitte, Endpunkte und Drehrichtung. Du brauchst
nur das Servo. Stecke am besten eine SD-Speicherkarte ins Panel: Darauf sichert
die RCbench die alten Werte vor dem ersten Schreiben.

![Ein Servo steckt im Programmierport (J1), dem rechten Anschluss für Servos, auf dem Platz ganz links. Das orange Signalkabel ist oben](img/de/first-servo-program.png)

Stecke das Servo in den Programmierport (J1), Signal (orange, gelb oder weiß)
nach oben. Nur beim älteren Carrier V1 kommt es nach unten. Auch ein HV-Servo
(Hochvolt) kommt hierher.

Öffne im Menü SERVO, dann HITEC. Tippe zuerst auf PORT und wähle den Platz,
zum Beispiel J1-1 ganz links. Wähle dann unter SERIE, was du hast: D-SERIE für Servos wie das D485HW,
KLASSISCH für HS-5xxx und HS-7xxx. Halte danach VERBINDEN 2s. Weiter:
[VERBINDEN](#verbinden) und [Ändern](#ändern).

Die Servoprogrammierung liest die Einstellungen eines Hitec-Servos über
seine Signalleitung aus, zeigt sie decodiert und als gespeicherte Werte
und schreibt geänderte Werte zurück. Vor jedem Schreiben legt
sie einen Vermerk mit den aktuellen Werten des Servos an. Du kannst
Einstellungen auch in einer Datei speichern, eine Datei in den Entwurf
laden und das Backup der Sitzung zurückspielen.

Die Seite HITEC deckt die linke Karte von
[SERVO](Screens-bench-de.md#servo) ab. Das Home-Feld führt zum Hub zurück, solange die
Servoprogrammierung keinen Port hält; die Sitzung hat kein SCHLIESSEN. Die
rechte Karte ist die Karte BEREIT mit PORT, SERIE, der Versorgung, die
**VERBINDEN** schaltet, und dem gelesenen Servo; die Mitte der Fußleiste
ist **WERTE SCHREIBEN** der Sitzung. Die Seite hat kein **SERVO EIN**
([Bildschirme: Programmierer](Screens-bench-de.md#programmierer)). Die Kachel ist mit
`IOMCU OHNE SERVO PWM` ausgegraut und lässt sich nicht öffnen, solange der
IOmcu, die RP2350-Platine, kein Servo-PWM (Pulsweitenmodulation) meldet.
Das gilt auch, wenn kein IOmcu antwortet.

Die Zeile SERIE der Karte BEREIT, die zweite ihrer vier Zeilen, zeigt
D-SERIE oder KLASSISCH, die Serie, mit der das nächste VERBINDEN arbeitet
(SET_HITEC_SERIES). Ein Tippen öffnet die beiden über der linken Karte; eine
Wahl wird sofort gespeichert und lädt die Optionen der Servoprogrammierung
neu. Solange die Sitzung den Port hält oder ein VERBINDEN läuft, zeigt die
Zeile die Serie der Sitzung, und ein Tippen nennt
`Tippe zuerst auf VERLASSEN: die Sitzung behält ihre Serie.` im Alarmband.

![Die Auswahl SERIE von HITEC über der linken Karte](img/de/servo-hitec-card-series.png)

Hitec ist ein Name oder eine Marke des jeweiligen Inhabers. rcbench ist
unabhängig: Es ist mit diesem Inhaber weder verbunden noch von ihm
unterstützt oder gefördert. Der Name bezeichnet die Servos, die die
Servoprogrammierung unterstützt.
[Rechtliche Hinweise und Haftungsausschluss](../README-de.md#rechtliche-hinweise-und-haftungsausschluss)
enthält den Hinweis des Projekts.

Zwei Serien werden gelesen und geschrieben:

| Serie | Servos | Leitung | Gelesen | Geschrieben |
| --- | --- | --- | --- | --- |
| D-SERIE | D485HW und die übrigen Servos der D-Serie | 115.200bit/s, invertiert | 21 Register | die Register jeder geänderten Einstellung im Abstand von 20ms, das Speichern (0x70 = 0xFFFF), 100ms, der Neustart (0x46 = 1), 1000ms, dann die 21 Register zurückgelesen |
| KLASSISCH | HS-5xxx und HS-7xxx | 19.200bit/s | 100 Zellen: 0x00 bis 0x23, 0x30 bis 0x53, der Name 0x60 bis 0x6F, das Datum 0x70 bis 0x73, die Seriennummer 0x80 bis 0x87, und die Version | jede geänderte Zelle, dann der Ausgleich in Zelle 0x1C, jede mit `+ +` beantwortet, im Abstand von 2ms; dann die Zellen 0x00 bis 0x23 zurückgelesen |

Das Registermodell und seine Codierungen stammen von 1 D485HW (20.10.2026)
und von je 1 HS-5645MG, HS-7955TG und HS-5955TG (18.10. bis 20.10.2026)
([`protocols/hitec`](../protocols/hitec/README.md)). Die Protokoll-Page beschreibt
[Der Programmierport für Servos von Hitec](LinkHitec-de.md).

![Die Programmierung, der Tester hält den Port](img/de/servo-hitec.png)

## Voraussetzungen

- Der IOmcu spricht Protokoll 4.23 oder neuer. Mit einem älteren sagt der
  Reiter SERVO `Dieser IOmcu kann noch kein Hitec-Servo programmieren: Aktualisiere ihn.` und
  `Aktualisiere den IOmcu auf Version 0.21.1 oder neuer.`
- SERVO-TESTER unter SETUP > OUTPUTS steht auf einem Port, PORT 1, PORT 2,
  PORT 3 oder PORT 4, und der Port nennt einen Pin. Mit OUTPUTS lautet der Kopf
  `KEIN PROG-PORT GESETZT`, und VERBINDEN sagt `Zum Programmieren muss das
  Servo am Programmierport angeschlossen sein.`
  Auf dem rbmod-Carrier mit einem IOmcu ab Protokoll 4.48 wählt die Zeile
  PORT den Port: ein Tipp auf ihre Beschriftung öffnet J1-1 bis
  J1-4, und VERBINDEN ohne Port sagt `Tippe auf die PORT-Zeile und wähle einen Programmierport.` ([Servo-Programmer: Der Port auf dem
  rbmod-Carrier](ServoProgrammer-de.md#der-port-auf-dem-rbmod-carrier)).
- SERVO und MOTOR sind AUS. VERBINDEN wird abgelehnt bei SERVO oder MOTOR EIN,
  bei einem angeforderten Einschalten und mit einem Finger auf SERVO EIN:
  `SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.`
  Ein gesetzter STOP lehnt es ebenfalls ab:
  `Gestoppt: Drücke STOP, dann halte ihn 2s.`
- Ein klassisches Servo geht nur beim Einschalten in den Programmiermodus.
  Der Prüfstand muss seine Versorgung deshalb aus- und einschalten können.
  VERBINDEN für KLASSISCH braucht entweder einen antwortenden PD mini oder
  die schaltbare feste 5V-Versorgung des rbmod-Carriers. Ohne beides erscheint
  `Klassische Servos brauchen einen schaltbaren PD mini: Richte ihn auf SUPPLY ein.`
- Hitec-D-Empfang unter WEITERES legt den Empfangsmodus für die D-Serie
  fest: PULL-UP oder PRECHARGE
  ([Empfangsmodus](LinkHitec-de.md#empfangsmodus)). VERBINDEN wartet, bis
  der IOmcu diesen Modus hält: `Der IOmcu stellt den Empfang noch ein: Warte kurz, dann VERBINDEN.`
- Wenn der PD mini das Servo versorgt, gilt die Programmierspannung der
  KST-Servoprogrammierung (SET_SERVO_PROG_V, WEITERES >
  PROGRAMMIERSPANNUNG). Eine Hitec-Sitzung verwendet 4,8V bis 6,0V: Eine
  höhere Einstellung wird auf 6,0V begrenzt, und der Reiter SERVO sagt
  `Hitec-Programmierung läuft mit höchstens 6.0V.` Die Strombegrenzung liegt
  bei 50mA bis 3000mA. Beide müssen innerhalb der Grenzen von SUPPLY liegen,
  sonst sagt VERBINDEN `Programmierspannung oder -strom überschreitet die
  SUPPLY-Grenzen.` Der rbmod-Carrier verwendet stattdessen seine feste
  5V-Versorgung. Die Sollwerte des PD mini und die SUPPLY-Grenzen gelten
  nicht für diese Versorgung.

## Der Reiter SERVO

Die Zeilen stehen in der Reihenfolge der Arbeit, wie bei KST: der Kopf,
ALLES AUSLESEN und der Platz der Marke, DATEIEN und WEITERES,
ZURÜCKSPIELEN und n WERTE SCHREIBEN.

| Zeile | Spalte 0 | Spalte 1 |
| --- | --- | --- |
| 0 | Kopf: Port und Versorgung | VERBINDEN, ABBRECHEN, WARTEN, VERLASSEN, PORT FREIGEBEN, 260px |
| 1 | SERVO: ALLES AUSLESEN | SERIE vor VERBINDEN, NACH STOP, solange der Port gehalten ist |
| 2 | DATEIEN | WEITERES |
| 3 | ZURÜCKSPIELEN | n WERTE SCHREIBEN, 220px |

| Zeile | Was sie tut |
| --- | --- |
| Kopf | Zwei Zeilen: der Port und sein GPIO mit der Serie, `GPIO 13 PROG-PORT 1  D-SERIE`, auf dem rbmod-Carrier `J1-1 PROG-PORT  D-SERIE`; dort öffnet ein Tipp darauf vor VERBINDEN die Liste der Programmierports, dann die Empfangsart und die Versorgung, die VERBINDEN einstellt, `RX PRECHARGE  5.0V 1000mA` (`VERSORGUNG BLEIBT` bei einem Servo der D-Serie ohne PD mini und ohne feste 5V-Versorgung des Carriers). Die erste Zeile steht in der Warnfarbe, solange kein Port gesetzt ist. Die 260px breite Taste lautet VERBINDEN, ABBRECHEN, während der Port in den Programmiermodus wechselt oder Werte ausgelesen werden, WARTEN, VERLASSEN, solange der Port gehalten ist, und PORT FREIGEBEN, solange eine andere Sitzung ihn hält |
| SERVO | ALLES AUSLESEN liest die Werte der Serie erneut aus. Das ausgelesene Modell, `D485HW` oder `HS-5645MG`, steht in der Zeile SERVO der Karte BEREIT und in der untersten Zeile |
| SERIE | Vor VERBINDEN: D-SERIE oder KLASSISCH; in den SERVO-Einstellungen gespeichert (SET_HITEC_SERIES), derselbe Wert wie die Zeile SERIE der Karte BEREIT. Solange der Port gehalten ist, nennt der Kopf die Serie, und NACH STOP steht an dieser Stelle |
| NACH STOP | Solange der Port gehalten ist: LÖSEN nach dem Ausschalten am Prüfstand: Der IOmcu löscht das Flag STOPPED des Ports. Das Auslesen geht weiter; war die Versorgung ausgeschaltet, beginnt der Einstieg erneut |
| DATEIEN | Die Servodateien auf der Karte, Speichern und Laden ([Servodateien](#servodateien)); aus, bis der Port gehalten ist |
| WEITERES | Programmierspannung und Strombegrenzung, jede auf dem Tastenfeld, und [Hitec-D-Empfang](#hitec-d-empfang), solange der Tester den Port hat. Solange der Port gehalten ist: ÄNDERUNGEN VERWERFEN, wenn eine Änderung besteht, PRÜFSUMME REPARIEREN bei einer falschen klassischen Prüfsumme und WERKSEINSTELLUNG für ein gelesenes klassisches Servo ([WERKSEINSTELLUNG](#werkseinstellung)) |
| ZURÜCKSPIELEN | Das Backup der Sitzung zurück ins Servo, solange es vom Servo abweicht; das Exemplar bestätigt, wo der Prüfstand es nicht prüfen kann ([Zurückspielen des Backups der Sitzung](#zurückspielen-des-backups-der-sitzung)); solange ein Vermerk zu einem unterbrochenen Schreibvorgang besteht: die Werte davor zurück ins Servo, oder der Vermerk verworfen ([Der Vermerk eines Schreibvorgangs](#der-vermerk-eines-schreibvorgangs)) |
| n WERTE SCHREIBEN | Der Entwurf ins Servo nach 2s Halten ([Schreiben](#schreiben)); `1 WERT SCHREIBEN` für einen, aus ohne |

Die Hinweise beginnen 8px unter der letzten Zeile: zuerst die Statuszeile
mit dem aktuellen Vorgang des Ports. Die letzte Meldung steht in der
untersten Zeile über der Fußleiste. Brauchen die Hinweise mehr Zeilen, als
zwischen beiden stehen, blättern sie: `1/2` steht rechts in der letzten
Zeile der Hinweise, ein Tipp auf die Hinweise zeigt die nächste Seite. Jedes
Bedienelement ist mindestens 48px hoch und endet 4px über dem
Meldungsband, wie bei der KST-Servoprogrammierung
([Seiten](Screens-bench-de.md#programmierer)).

![Ein D485HW gelesen](img/de/servo-hitec-read.png)
![Die Liste SERIE](img/de/servo-hitec-series.png)
![Ein laufendes Lesen](img/de/servo-hitec-reading.png)
![VERBINDEN nach 1s des Haltens](img/de/servo-hitec-connect-hold.png)

## VERBINDEN

VERBINDEN ist eine Halte-Taste von 2s, wo die Sitzung die Servoversorgung schaltet: PROG 5V des Carriers, ein
antwortender PD mini oder KLASSISCH ([Servo-Programmierer, Der Port](ServoProgrammer-de.md#der-port)). Die Schritte
unten beginnen mit dem vollständigen Halten; ein vom Bediener versorgtes Servo der D-Serie nimmt ein Tippen. Loslassen
vor 2s zeigt `Halte 2s, um zu verbinden und die Versorgung des Ports einzuschalten.` FREIGEBEN und VERLASSEN nehmen ein Tippen; ABBRECHEN wirkt beim Aufsetzen.

Ohne PD mini und ohne PROG 5V ist VERBINDEN für ein KLASSISCH-Servo grau
und nimmt kein Halten an. Ein Tippen sagt `Klassische Servos brauchen einen schaltbaren PD mini: Richte ihn auf SUPPLY ein.`,
und die Zeile PD MINI der Karte BEREIT zeigt rot `BRAUCHT PD MINI`. Die
anderen Gründe stehen unter [Tastenfarben](Screens-de.md#tastenfarben).

1. OPEN: Der IOmcu beendet PWM am Port. Nach 50ms ohne Pulse übernimmt der
   Leitungstreiber die freigegebene Leitung.
2. Der Einstieg:
   - D-Serie: Bei schaltbarer Versorgung folgt auf POWER mit einer Auszeit
     von 0ms eine Startwartezeit von 1000ms. Dazu verwendet der Prüfstand
     die Programmierspannung eines antwortenden PD mini oder die feste
     5V-Versorgung des Carriers. Ohne beides bleibt die externe Versorgung
     unverändert.
   - Klassisch: POWER schaltet die Versorgung aus. Ab der Bestätigung,
     dass sie aus ist, vergehen 500ms ([VERLASSEN](#verlassen) nennt die
     gesamte Auszeit). Dann wird sie eingeschaltet, und LISTEN wartet auf
     das `+` des Servos. Sein zweites `+` folgt 250ms bis 267ms später;
     anschließend liest 0x67 die Version aus. Ein IOmcu ab Link-Protokoll
     4.47 nimmt beide `+` im LISTEN des POWER und prüft ihren Abstand
     selbst; das zweite `+` wartet so auf keinen Schritt des Panels
     ([Der classic-Einstieg in einer Transaktion](LinkHitec-de.md#der-classic-einstieg-in-einer-transaktion)).
     Das läuft an den eigenen Ports des Panels und an den Ports eines
     Servo Moduls. Ein älterer IOmcu bekommt für das zweite `+` ein eigenes
     LISTEN, und ein Servo Modul mit einem solchen weist die klassische
     Serie ab ([Servo, Programmierer an einem Modulport](Servo-de.md#programmierer-an-einem-modulport)).
3. ALLES AUSLESEN: die Werte der Serie, jede Adresse mit 3 Versuchen.
4. Das Modell wird erkannt: D-Serie an Register 0x00 (34485 ist der
   D485HW), klassisch an den Namenszellen. Die Meldung nennt es:
   `Servo der D-Serie, Modell 34485, ID 0.` oder
   `Klassisches Servo HS-5645MG, Version 0x16.` Ein Modell, das das
   Registermodell nicht kennt, wird im Aufbau des nächstliegenden gelesen,
   und der Reiter SERVO sagt welches: `Modell unbekannt. Die Felder werden wie beim D485HW interpretiert.`

Im Host-Modell (`test_hitec_prog`) dauert VERBINDEN bei der D-Serie 2,4s,
davon 1,2s der Einstieg, und bei einem klassischen Servo 4,2s bei 16ms je
Frame und 7,6s bei 33ms: ein klassisches Lesen braucht 2 Frames je Zelle.
Am Prüfstand sind diese Zeiten nicht gemessen.

Solange der Port gehalten ist:

- SERVO EIN und MOTOR EIN sind ausgegraut. Ein Druck darauf schaltet nichts und
  zeigt
  `Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`
  im Alarmband, auf den anderen SERVO-Seiten wie auf MOTOR & ESC; HITEC selbst
  hat kein SERVO EIN. STOP wirkt. SERVO AUS hat nichts zu beenden: SERVO und
  MOTOR können nicht EIN sein, solange der Port gehalten ist.
- Wenn der PD mini die Programmierports versorgt, sind seine Sollwerte und
  NETZTEIL EIN auf der Seite SUPPLY gesperrt. Ein Tipp darauf zeigt
  `Die Servoprogrammierung belegt das Netzteil: Tippe dort zuerst auf VERLASSEN.`
  NETZTEIL AUS wirkt, ebenso ein Tippen auf die Zeile PD MINI der Karte BEREIT,
  solange sie EIN liest. Ab Protokoll 4.29 hält der IOmcu seine SUPPLY-Page
  zusätzlich von OPEN bis CLOSE ([Die Versorgung, solange ein Port gehalten
  ist](LinkHitec-de.md#die-versorgung-solange-ein-port-gehalten-ist)). Die
  Sollwerte von vor VERBINDEN kommen nach dem Verlassen zurück, sobald der
  Ausgang aus ist, oder über die Frage von SERVO auf den eingeschalteten Ausgang
  nach einem Verlassen, das ihn eingeschaltet lässt ([VERLASSEN](#verlassen);
  [Servoprogrammierung, Die Versorgung](ServoProgrammer-de.md#die-versorgung)).
  Die feste 5V-Versorgung des Carriers sperrt den PD mini nicht.
- Die Kachel KST und die Zeile ZIEL von MOTOR & ESC
  nehmen keinen Druck an, und ESC STICK startet keinen Lauf.

## Die Wertereiter

BEWEGUNG, WEG, SCHUTZ und INFO zeigen den Entwurf: die zuletzt vollständig
ausgelesenen Werte mit den noch nicht geschriebenen Änderungen. Bekannte
Codierungen werden decodiert angezeigt, mit dem gespeicherten Wert in
Klammern daneben, etwa `CW (0)`. Ein Wert mit unbekannter Codierung erscheint
als `RAW 1234` in der Warnfarbe. Du kannst einen schreibbaren Wert antippen,
solange der Port gehalten und nicht gestoppt ist
([Ändern](#ändern)). Solange die Werte eine Änderung annehmen,
schließen die Hinweise des Reiters mit dem Hinweis, den jede
Servoprogrammierung zeigt:
`Tippe zum Ändern auf einen Wert. * markiert Änderungen. n WERTE SCHREIBEN schreibt sie.`

| Reiter | D-Serie | Klassisch |
| --- | --- | --- |
| BEWEGUNG | TEMPO, DEAD BAND, SOFT START | TEMPO, DEAD BAND, AUFLÖSUNG |
| WEG | NEUTRAL, ENDE LINKS, ENDE RECHTS in Servo-Zählern mit Grad, die Einheit in den Namen `NEUTRAL (ZÄHLWERTE)`, `ENDE LINKS (ZÄHLWERTE)`, `ENDE RECHTS (ZÄHLWERTE)` (220° über 16383 Zähler, 8192 die Mitte; RUDER AUTO zeigt Endpoints in denselben Zählwerten), DREHRICHTUNG, [SERVO BEWEGEN](#servo-bewegen) | MITTE in Mikrosekunden, ENDE LINKS, ENDE RECHTS als Rohwerte (Einheit unbekannt), DREHRICHTUNG |
| SCHUTZ | FAILSAFE (AUS, KRAFTLOS oder eine Position in Mikrosekunden), ÜBERLASTSCHUTZ, SMART SENSOR, EMPFINDLICHKEIT (roh) | FAILSAFE, FAILSAFE-POSITION, ÜBERLASTSCHUTZ |
| INFO | MODELL, ID, POSITION und die Register 0x04, 0x22, 0x8A, 0x8C, 0xD4 und 0xD6 roh | MODELL, VERSION, DATUM, SERIENNR., PRÜFSUMME |

Ein klassisches Abbild, dessen Zellen 0x00 bis 0x1C modulo 256 nicht 0
ergeben, zeigt PRÜFSUMME `FALSCH` und den Hinweis `Prüfsumme von 0x00-0x1C falsch: Servo ignoriert evtl. PWM oder zieht viel Strom. Nutze PRÜFSUMME REPARIEREN.` Ein HS-7955TG mit falscher Prüfsumme
zog bei SERVO EIN und SWEEP 0,88 bis 0,89A, an der Grenze des PD mini von
1,00A, die Spannung fiel auf 4,0 bis 4,2V; mit richtiger Prüfsumme zieht es
0,12 bis 0,28A (ein Servo, einmal gemessen). WEITERES > PRÜFSUMME
REPARIEREN schreibt den Ausgleich in 0x1C.

![WEG eines D485HW](img/de/servo-hitec-travel.png)
![BEWEGUNG eines D485HW](img/de/servo-hitec-motion.png)
![SCHUTZ eines D485HW](img/de/servo-hitec-protect.png)
![INFO eines D485HW](img/de/servo-hitec-info.png)
![Ein HS-5645MG gelesen](img/de/servo-hitec-classic.png)
![WEG eines HS-5645MG](img/de/servo-hitec-classic-travel.png)
![SCHUTZ eines HS-5645MG](img/de/servo-hitec-classic-protect.png)
![INFO eines HS-5645MG](img/de/servo-hitec-classic-info.png)

## Ändern

Ein Wert wird im Entwurf auf dem Panel geändert. Vor
[n WERTE SCHREIBEN](#schreiben) erreicht nichts das Servo. Vor einem Wert,
der vom Servo abweicht, steht ein `*` in Cyan.

| Parameter | Eingabe | Werte |
| --- | --- | --- |
| D-Serie TEMPO | Tastenfeld | 10% bis 100% in Schritten von 10% |
| D-Serie DEAD BAND, klassisch DEAD BAND | Liste | Stufen 1 bis 5 |
| D-Serie SOFT START | Liste | 20%, 40%, 60%, 80%, 100% |
| D-Serie NEUTRAL, ENDE LINKS, ENDE RECHTS | Tastenfeld | 1 bis 16383 Zähler; ENDE LINKS unter NEUTRAL unter ENDE RECHTS |
| D-Serie DREHRICHTUNG, klassisch DREHRICHTUNG | Liste | CW, CCW |
| D-Serie FAILSAFE | Liste, dann das Tastenfeld für POSITION | AUS, KRAFTLOS oder eine Position von 900us bis 2100us |
| D-Serie ÜBERLASTSCHUTZ, klassisch ÜBERLASTSCHUTZ | Liste | AUS, 10% bis 50% in Schritten von 10% |
| D-Serie SMART SENSOR, klassisch FAILSAFE | Liste | EIN, AUS |
| D-Serie ID | Tastenfeld | 0 bis 255 |
| klassisch TEMPO | Tastenfeld | 10% bis 100% in Schritten von 10% |
| klassisch MITTE | Tastenfeld | 900,00us bis 2100,00us in Schritten von 0,25us |
| klassisch ENDE LINKS, ENDE RECHTS | Tastenfeld | 0 bis 255, roh |
| klassisch FAILSAFE-POSITION (HS-5xxx) | Tastenfeld | 900,00us bis 2100,00us in Schritten von 0,25us |

Bereiche und Schritte sind in `protocols/hitec/hitec_reg.c` festgelegt.
Das Tastenfeld zeigt den Bereich. Es lehnt Werte außerhalb der zulässigen
Schritte und Positionen der D-Serie in falscher Reihenfolge mit einer
Begründung ab: `Diese Einstellung nimmt den Wert nicht an: Wähle einen anderen.`
oder `Die Reihenfolge stimmt nicht: Setze ENDE LINKS unter NEUTRAL unter ENDE RECHTS.`

Eine Änderung passt auch abhängige Werte im Entwurf an, wie die
Programmiergeräte von Hitec. DREHRICHTUNG der D-Serie spiegelt NEUTRAL und
beide Enden. Bei klassischen Servos setzt MITTE beide Endpunkte auf 0x10;
DREHRICHTUNG tauscht sie und übernimmt die Failsafe-Position aus den
Werkszellen 0x49 und 0x4A. Jede klassische Änderung berechnet den Ausgleich
in Zelle 0x1C neu. Eine DREHRICHTUNG der D-Serie, die weder als 0 noch als 1
gespeichert ist, wird allein geändert, ohne Spiegelung. Änderst du einen
Rohwert, ersetzt ihn der gewählte Tabellenwert. ÄNDERUNGEN VERWERFEN unter
WEITERES stellt den Rohwert im Entwurf wieder her.

### Ein Wert, der einen zweiten Blick braucht

Ein Wert, der eine Regel der folgenden Tabelle bricht, öffnet ÄNDERUNG PRÜFEN mit der Zeile
des Felds, `TEMPO: 100% -> 20%`, der Wert des Servos zuerst, und einer
Zeile je Regel. **2s HALTEN ZUM ÜBERNEHMEN** übernimmt ihn; **ABBRECHEN**
oder das Home-Feld lässt den Entwurf, wie er war.

| Regel | Warnung |
| --- | --- |
| TEMPO unter 30% | `Ein zu langsames Servo kann zum Kontrollverlust über das Modell führen.` |
| DEAD BAND unter dem des Servos | `Ein kleiner DEAD BAND-Wert kann Pendeln und Erwärmung verursachen.` |
| ÜBERLASTSCHUTZ ausgeschaltet | `Ohne Überlastschutz erhitzt sich ein blockiertes Servo.` |
| ein Endpunkt, der von dem des Servos abweicht | `Endpunkt geändert. Dadurch ändert sich auch der Servoweg je Knüppelbewegung.` |
| NEUTRAL oder MITTE, die von der des Servos abweicht | `Die Mitte verschiebt sich. Eine Seite kommt näher an den mechanischen Anschlag.` |
| DREHRICHTUNG umgekehrt | `Drehrichtung umgekehrt. Prüfe vor dem Flug alle Ruder.` |
| eine Failsafe-Position mehr als 300us von 1500us entfernt | `Die Failsafe-Position liegt weit von der Mitte entfernt.` |

Eine Bestätigung gilt für diesen Wert und für Werte, die auf derselben
Seite näher am Wert des Servos liegen. Ein größerer Abstand oder ein
Wechsel auf die andere Seite erfordert eine neue Bestätigung. Steht ENDE
LINKS beispielsweise auf 3300 und bestätigst du 3351, wird 3301 ohne
Rückfrage übernommen; 3299 und 3352 musst du erneut bestätigen. Verglichen
wird mit dem zuletzt vollständig ausgelesenen Wert. Schreiben, Auslesen
oder ÄNDERUNGEN VERWERFEN löscht alle Bestätigungen. Ein gespeicherter Wert
mit unbekannter Codierung lässt sich nicht vergleichen. Deshalb musst du
jede Änderung daran bestätigen.

![Die Liste von SOFT START](img/de/servo-hitec-list.png)
![Ein geänderter Wert](img/de/servo-hitec-edit.png)
![TEMPO auf dem Tastenfeld](img/de/servo-hitec-keypad.png)
![ÄNDERUNG PRÜFEN](img/de/servo-hitec-soft.png)
![Die Liste von ÜBERLASTSCHUTZ mit 6 Einträgen](img/de/servo-hitec-overload.png)
![TEMPO unter dem Finger](img/de/servo-hitec-row-down.png)

## SERVO BEWEGEN

SERVO BEWEGEN, die Zeile unter DREHRICHTUNG auf WEG eines Servos der
D-Serie, fährt das Servohorn auf das bearbeitete NEUTRAL, ENDE LINKS oder
ENDE RECHTS, in der gehaltenen Sitzung, obwohl SERVO AUS bleibt.
Es braucht ein PD mini mit eingeschaltetem Ausgang und DREHRICHTUNG CW,
und 2s Halten schaltet es ein. Es speichert nie.
Solange es läuft, sucht ANSCHLAG SUCHEN an der Stelle von DREHRICHTUNG
den Anschlag einer Seite und setzt ENDE LINKS oder ENDE RECHTS im
Entwurf, ohne zu schreiben.
[SERVO BEWEGEN in der Hitec-Programmierung](HitecMove-de.md) beschreibt die
Seite, die Tasten `-`/`+`, die Beurteilung, das Ende, ANSCHLAG SUCHEN und
jede Ablehnung und Meldung.

![SERVO BEWEGEN an, ENDE LINKS verfolgt](img/de/servo-hitec-move-on.png)

## Die Schreibfreigabe

Jedes Schreiben des Modells prüft eine Schreibfreigabe; standardmäßig ist
sie zu. Ein 2s-Halten, das ein Schreiben sendet (**n WERTE SCHREIBEN**, die
Halteseite von ZURÜCKSPIELEN, PRÜFSUMME REPARIEREN oder WERKSEINSTELLUNG),
öffnet sie bis zum Ende dieses Vorgangs samt Zurücklesen. Einen Schalter
dafür gibt es nicht: das Halten ist die Zustimmung.

Die Freigabe schließt:

- bei jedem Aufruf der Seite SERVO,
- bei jedem VERBINDEN und jedem VERLASSEN,
- wenn die Verbindung zum IOmcu abbricht,
- bei einem STOP und bei einem Ausschalten am Prüfstand,
- wenn ein Schreibvorgang ohne erfolgreiche Prüfung endet,
- wenn beim Auslesen andere Werte gefunden werden als die gespeicherten.

Sie öffnet sich nur, wenn der Port gehalten und nicht gestoppt ist, das Servo
im Programmiermodus ausgelesen wurde, SERVO und MOTOR AUS sind und kein STOP
gesetzt ist. Wo nicht, startet ein Druck auf **n WERTE SCHREIBEN** kein
Halten, und der Reiter nennt den Grund sofort.

## Schreiben

**n WERTE SCHREIBEN** zählt die Unterschiede zwischen Entwurf und Servo. Sie
steht auf dem Reiter SERVO und in der Fußzeile unter jedem Reiter; beide
arbeiten gleich. 2s Halten darauf startet den Schreibvorgang; die Taste geht
dabei von Grün nach Bernstein über. Loslassen vor 2s sendet nichts, ein Tipp
zeigt `Halte 2s, um zu schreiben.` Ein Druck, den die Sitzung ablehnt, startet
kein Halten, und der Reiter nennt den Grund sofort. Keine Seite listet die
Werte vor dem Schreiben: jeder geänderte Wert ist auf seinem Reiter mit `*`
markiert, und [VERLASSEN](#verlassen) listet sie.

Solange Änderungen warten, sagen die Hinweise unter den Zeilen des Reiters
SERVO, was das Schreiben außer den Werten tut, in der Textfarbe eines
Hinweises:

| Serie | Hinweis |
| --- | --- |
| D-SERIE | `Das Servo speichert und startet neu. Es ignoriert Signale 1s lang.` |
| KLASSISCH | `Nach jedem gespeicherten Wert wird die Prüfsumme in 0x1C geschrieben.` |
| Beide, mit gespeicherten Werten außerhalb der Einstellungen im Entwurf (eine geladene Datei oder ein Backup) | `Werte außerhalb der Einstellungen, auch geschrieben: n.` |

Die Hinweise gehen mit den Änderungen. Sie stehen nach den übrigen
Hinweisen des Reiters, der höchstens 6 hält; ein Hinweis, der nicht über
die Meldung passt, wird nicht gezeichnet.

Beim Drücken, im Reiter und in der Fußzeile, fragt das Panel eine
eingehängte Karte, ob sie antwortet, mit einem Kommando SEND_STATUS
(CMD13), und sendet ohne eingehängte Karte nichts. Eine beim Drücken
gefundene Karte wird noch einmal gefragt, wenn das 2s-Halten vollständig
ist. Fehlt sie dann, hält sie das Schreiben auf: nichts
wird gesendet, die Änderungen bleiben, und das Band sagt
`Karte entnommen. Halte erneut, um ohne Backup zu schreiben.` Das nächste
2s-Halten, beim Drücken ohne Karte, schreibt ohne Backup-Datei und hält
den Vermerk im RAM ([Ohne Karte](#ohne-karte)).

1. Das zweite Lesen dessen, wovon der Plan abhängt
   ([Das zweite Lesen](#das-zweite-lesen)). Zwei Lesevorgänge, die
   voneinander abweichen, beenden das Schreiben hier, ohne dass etwas
   gesendet wird.
2. Die Backup-Datei, vor dem ersten Schreiben der Sitzung mit eingelegter
   Karte. Das Schreiben wartet bis zu 5000ms auf die Karte.
3. Der Vermerk: die Werte des Servos, die Werte, die das Schreiben
   hinterlassen soll, die Serie, der Port und sein GPIO. Mit eingelegter
   Karte geht er zuerst nach `BENCH/HITEC/CONF/HITEC.TXT`, und das
   Schreiben wartet darauf: eine Karte, die ihn nicht innerhalb von 3000ms
   annimmt, beendet das Schreiben mit `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Prüfe die Karte.` Ohne Karte bleibt der Vermerk im
   Arbeitsspeicher. Der Abschluss einer älteren Kartenanfrage gibt diesen
   Schreibvorgang nicht frei. Das gilt auch für den Vermerk eines
   abgebrochenen Schreibvorgangs und für das Löschen eines Vermerks. Erst
   wenn sein eigener Vermerk gespeichert ist, beginnt das Schreiben ins
   Servo. Die 3000ms zählen ab dem Start des Schreibvorgangs.
4. Der Plan von `hitec_plan()`: nur die Einstellungen, die sich ändern.
   D-Serie: die Register der Einstellung, wie das HFP-30 sie schreibt, im
   Abstand von 20ms, dann das Speichern, 100ms, der Neustart und 1000ms.
   Klassisch: jede Zelle einer geänderten Einstellung, dann der Ausgleich
   in Zelle 0x1C, jede mit `+ +` beantwortet, mit 3 Versuchen.
5. Zur Prüfung werden die 21 Register der D-Serie oder die klassischen
   Zellen 0x00 bis 0x23 erneut ausgelesen und mit dem Entwurf verglichen.
6. `2 Werte geschrieben und geprüft.` oder `1 Wert geschrieben und
   geprüft.` beendet es, löscht den Vermerk und schließt die Freigabe.

Im Host-Modell (`test_hitec_prog_reread`) dauert ein Schreiben eines Werts
bei der D-Serie 3,2s bei 16ms je Frame und 3,5s bei 33ms, bei einem
klassischen Servo 2,4s und 4,9s, das zweite Lesen eingeschlossen. Am
Prüfstand sind diese Zeiten nicht gemessen.

Das Schreiben wird abgelehnt bei SERVO oder MOTOR EIN oder einem angeforderten
Einschalten, mit gesetztem STOP, an einem gestoppten Port, ohne gelesenes Servo,
ohne Änderung, solange ein Vermerk eines früheren Schreibens besteht und solange
eine Anfrage an die Karte (DATEIEN, Speichern oder Laden) auf ihre Antwort
wartet. Port, Prüfstand, STOP, Einstieg und Freigabe werden erneut geprüft, wenn
die Karte den Vermerk angenommen hat: eine inzwischen durch einen Aufruf der
Seite SERVO geschlossene Freigabe, ein STOP oder ein Finger auf SERVO EIN
beendet das Schreiben, bevor ein Schritt hinausgeht, mit der Meldung der
Ablehnung, und löscht seinen Vermerk, auch auf der Karte. Eine so geschlossene
Freigabe sagt `Schreiben vor dem Senden gesperrt. Halte die Taste erneut 2s.`

![Das Halten zum Schreiben nach 1s](img/de/servo-hitec-write.png)
![Ein laufendes Schreiben](img/de/servo-hitec-writing.png)
![Ein Schreiben fertig](img/de/servo-hitec-written.png)
![Das Halten zum Schreiben nach 1s, klassisch](img/de/servo-hitec-classic-write.png)

### Das zweite Lesen

Eine klassische Antwort enthält keine Prüfsumme. Ein falsch ausgelesener
Wert kann deshalb unbemerkt in den Plan eingehen. Beim Auslesen am Prüfstand
ergab Zelle 0x17 einmal 0x04, obwohl das Servo 0x05 enthielt. Vor jedem
Schreiben werden daher alle Adressen, von denen der Plan abhängt, erneut
ausgelesen: nach der Haltebestätigung und vor dem Ausführen des Plans. Die
Werte werden mit denen verglichen, aus denen der Plan erstellt wurde:

| Schreiben | Erneut gelesen |
| --- | --- |
| Klassisch: n WERTE SCHREIBEN, die Werte einer geladenen Datei, PRÜFSUMME REPARIEREN, ZURÜCKSPIELEN eines Vermerks | Zellen 0x00 bis 0x23, der Ausgleich 0x1C eingeschlossen: 36 |
| Klassisch: ZURÜCKSPIELEN des Backups der Sitzung | Zellen 0x00 bis 0x23 und die Seriennummer 0x80 bis 0x86: 43 |
| Klassisch: WERKSEINSTELLUNG | Zellen 0x00 bis 0x23 und der Werksblock 0x30 bis 0x53, aus dem ihre Werte stammen: 72 |
| D-Serie: jedes Schreiben | die 12 Register, die ein Plan schreibt (`hitec_writable()`): 0x32, 0x44, 0x4C, 0x4E, 0x54, 0x5E, 0x60, 0x6C, 0x9C, 0xB0, 0xB2, 0xC2 |

Eine Antwort der D-Serie trägt eine Summe, und die D-Serie wird trotzdem
zweimal gelesen. Die Statuszeile lautet `Zweites Auslesen vor dem Schreiben: 5 von 36.`, und **ABBRECHEN** ist die Taste des Kopfs.

- Die Lesevorgänge stimmen in jeder Adresse überein: das Schreiben geht
  weiter mit der Backup-Datei, dem Vermerk und dem Plan.
- Sie weichen in einer Adresse ab: `Zwei Auslesevorgänge weichen bei 0x17 ab. Lies mit ALLES AUSLESEN erneut aus.` Die erste abweichende Adresse wird
  genannt. Nichts wird geplant, vermerkt, gespeichert oder gesendet; das
  erste Ausleseergebnis bleibt die Grundlage. Die Änderungen bleiben
  erhalten, die Schreibfreigabe schließt. Ein erneutes Halten auf **n WERTE SCHREIBEN** vergleicht ein neues
  zweites Ausleseergebnis mit demselben ersten. **ALLES AUSLESEN** ersetzt
  die Grundlage durch ein neues vollständiges Ausleseergebnis.
- **ABBRECHEN**, ein STOP oder ein fehlgeschlagenes Lesen während des
  zweiten Lesens beendet das Schreiben ebenso, mit `ABBRECHEN beendete diesen Schritt: Tippe zum Fortsetzen auf ALLES AUSLESEN.`, der Zeile des STOP oder `Das Servo antwortete bei 0x17 nicht: Prüfe den Stecker, dann ALLES AUSLESEN.`

Die Zeit, die das zweite Lesen hinzufügt, gemessen im Host-Modell
(`test_hitec_prog_reread`) vom Ende des Haltens bis zum Ende des Lesens:

| Erneut gelesen | Frame von 16ms | Frame von 33ms |
| --- | --- | --- |
| Klassisch, 36 Zellen | 1152ms | 2376ms |
| Klassisch WERKSEINSTELLUNG, 72 Zellen | 2304ms | 4752ms |
| D-Serie, 12 Register | 704ms | 792ms |

Ein klassisches Lesen braucht 2 Frames je Zelle. Am Prüfstand sind diese
Zeiten nicht gemessen.

![Zwei Lesevorgänge, die abweichen](img/de/servo-hitec-classic-reread.png)

| Meldung | Das Servo |
| --- | --- |
| `Servowerte stimmen nach dem Schreiben nicht überein. Tippe auf ALLES AUSLESEN.` | hält Werte, die das Zurücklesen anders als im Entwurf fand; der Vermerk bleibt |
| `Schreiben bei Register 0x54 unterbrochen. Tippe auf ALLES AUSLESEN.` | hat die Register der D-Serie davor angenommen; nichts ist gespeichert |
| `Schreiben vor dem Speichern im Servo unterbrochen. Tippe auf ALLES AUSLESEN.` | hat die Register angenommen, ungespeichert |
| `Schreiben nach dem Speichern, vor dem Neustart unterbrochen. Tippe auf ALLES AUSLESEN.` | hat sie gespeichert; der Neustart steht aus |
| `Alle Werte gesendet. Ihre Prüfung wurde unterbrochen. Tippe auf ALLES AUSLESEN.` | hat alle angenommen; das Zurücklesen endete nicht |
| `Schreiben bei gespeichertem Wert 0x06 unterbrochen. Tippe auf ALLES AUSLESEN.` und `Das Servo ignoriert evtl. PWM oder zieht viel Strom. Nutze nach ALLES AUSLESEN PRÜFSUMME REPARIEREN.` | hält vielleicht die neue Zelle ohne ihren Ausgleich |
| `Gespeicherter Wert 0x06 ist geschrieben, seine Prüfsumme in 0x1C nicht. Tippe auf ALLES AUSLESEN.` und dieselbe zweite Zeile | hält die neue Zelle und den alten Ausgleich: die Prüfsumme ist falsch |
| `Ein Schreibvorgang ist ungeprüft. Tippe vor dem nächsten Schreiben auf ALLES AUSLESEN.` | ein Schreiben, bei dem ein Schritt hinausging, lässt offen, was das Servo hält; ALLES AUSLESEN kommt vor dem nächsten Schreiben |

Ein Schreiben, das anders als geprüft endet, schließt die Freigabe ebenso.

## Der Vermerk eines Schreibvorgangs

Der Vermerk besteht vom Start eines Schreibens, bis das Schreiben geprüft
endet, das Schreiben endet, bevor ein Schritt das Servo erreicht hat, ein
ZURÜCKSPIELEN geprüft endet oder er verworfen wird. Mit Karte
wird er beim nächsten Start des Panels wieder gelesen: ein Panel, das
während eines Schreibens neu startet, behält ihn. Dann sagt das
Meldungsband `Schreiben wurde unterbrochen. Die Einstellungen können unvollständig sein.` und `Benutze das Servo nicht. Schließe es an GPIO 13 an und tippe auf ALLES AUSLESEN.`, und der Reiter SERVO behält die
erste Zeile, bis ein Servo gelesen ist. Solange das Schreiben läuft, zeigt der Reiter stattdessen den Schritt des Schreibens. Das nächste vollständige Lesen
vergleicht das Servo mit dem Vermerk, Adresse für Adresse über die
Adressen, die ein Schreiben ändert:

| Das Servo hält | Meldung | ZURÜCKSPIELEN bietet |
| --- | --- | --- |
| die Werte vor dem Schreiben | `Ist dies das Servo, dessen Schreibvorgang an GPIO 13 unterbrochen wurde?` `Es enthält die alten Werte. Ist es dasselbe Servo, verwirf den Vermerk unter ZURÜCKSPIELEN.` | das Zurückspielen, das dann nichts sendet und den Vermerk löscht, und das Verwerfen |
| die Werte, die das Schreiben hinterlassen sollte | dieselbe erste Zeile und `Es enthält die neuen Werte. Ist es dasselbe Servo, verwirf den Vermerk unter ZURÜCKSPIELEN.` | das Zurückspielen und das Verwerfen |
| von beiden etwas | `Das Servo enthält alte und neue Werte gemischt.` `Benutze dieses Servo nicht. ZURÜCKSPIELEN stellt die Werte vor dem Schreibvorgang wieder her.` | das Zurückspielen und das Verwerfen |
| eine andere Serie, einen anderen Port oder ein anderes Modell der D-Serie, oder einen Wert, der keiner von beiden ist | `Der unterbrochene Schreibvorgang betraf ein anderes Servo.` `Es war an GPIO 13 angeschlossen. Verwirf den Vermerk unter ZURÜCKSPIELEN.` | nur das Verwerfen |

Der klassische Ausgleich 0x1C wird nicht verglichen: ein Schreiben, das
zwischen einer Zelle und ihrem Ausgleich abbricht, hinterlässt dort einen
dritten Wert. ZURÜCKSPIELEN schreibt die Werte vor dem Schreiben als
eigenes Schreiben zurück, mit der Halteseite `ZURÜCKSPIELEN`
und ihrem Zurücklesen; der Vermerk bleibt, bis das geprüft endet.
`Verwirf den Vermerk zum unterbrochenen Schreibvorgang.` entfernt ihn ohne
Schreiben. Solange ein Vermerk besteht, werden n WERTE SCHREIBEN und
PRÜFSUMME REPARIEREN abgelehnt: `Schreiben und PRÜFSUMME REPARIEREN gesperrt. Spiele unter ZURÜCKSPIELEN Werte zurück oder verwirf den Vermerk.`
Die Dateiverwaltung zeigt `HITEC.TXT` und `HITEC.NEW` nur mit INFO: eine
Änderung von Hand könnte falsche Werte an ein Servo senden.

![Nach einem Schreiben, dessen Prüfung scheiterte](img/de/servo-hitec-verify.png)
![ZURÜCKSPIELEN](img/de/servo-hitec-restore.png)

## Servodateien

Eine Servodatei ist eine Textdatei im Ordner `BENCH/HITEC/CONF` der
SD-Karte des Panels, `<Name>.TXT`, neben dem Vermerk `HITEC.TXT`. Das Panel
legt beim ersten Speichern jede fehlende Ebene des Ordners an: `BENCH`,
`BENCH/HITEC`, dann `BENCH/HITEC/CONF`. Eine Datei hält den Satz, den ALLES
AUSLESEN liest: 21 Register eines Servos der D-Serie, 100 Zellen eines
klassischen Servos und seine Version.

```
RCBENCH HITEC 1
series=D
model=D485HW
image=86B500271FC1000000000000000100010FFF000000010FFF000009C410FE006432CB0D17200000000000
backup=0
check=1E29
```

| Zeile | Inhalt |
| --- | --- |
| 1 | `RCBENCH HITEC 1`, das Format; der Vermerk hat dieselbe erste Zeile und `port=` als dritte |
| `series=` | `D` oder `C` |
| `model=` | der Name des Modells, `D485HW` oder `HS-5645MG`; `D series 34999` für eine Modellnummer der D-Serie, die das Registermodell nicht nennt; die Namenszellen wie gelesen für einen anderen klassischen Namen; `?` für keinen. 1 bis 20 druckbare Zeichen |
| `image=` | D-Serie: die Register in der Reihenfolge, in der ALLES AUSLESEN sie liest, je 4 Hexadezimalziffern, 84 Ziffern. Klassisch: die Zellen 0x00 bis 0x23, 0x30 bis 0x53, 0x60 bis 0x6F, 0x70 bis 0x73 und 0x80 bis 0x87, je 2 Ziffern, 200 Ziffern |
| `version=` | nur klassisch, 2 Ziffern, wo das Lesen eine fand |
| `backup=` | `1` für eine Backup-Datei ([Das Backup vor dem ersten Schreiben](#das-backup-vor-dem-ersten-schreiben)), `0` für jedes andere Speichern |
| `check=` | die CRC-16 (zyklische Redundanzprüfung) aller Bytes vor dieser Zeile, 4 Ziffern |

Zeilen enden nur mit LF (Zeilenvorschub). Hexadezimale Buchstaben stehen
in Großschreibung.
Eine Datei eines D485HW hat 149 Bytes, eine eines HS-5645MG 279 Bytes; das
Panel liest höchstens 320 Bytes. Eine Datei, deren Prüfsumme nicht stimmt
oder deren Zeilen nicht diese in dieser Reihenfolge sind, wird ganz
abgelehnt: eine von Hand bearbeitete Datei wird nicht geladen. Eine Datei
ohne die Zeile `backup=` wird geladen; sie zählt als Backup-Datei, wenn ihr
Name ein vorgeschlagener Name ist, `HITEC001` bis `HITEC999`.

**DATEIEN** öffnet die Liste. Sie nimmt einen Tipp an, wenn der Port gehalten,
das Servo im Programmiermodus und gelesen ist, kein Lesen nach einem Schreiben
aussteht, der Port nicht gestoppt, SERVO und MOTOR AUS und kein STOP gesetzt
ist; sonst sagt der Tipp, warum nicht. Speichern und Laden öffnen keine
Schreibfreigabe: eine Datei ändert den Entwurf im Panel, nie das Servo.

Der erste Eintrag speichert, in einer eigenen Zeile. Darunter stehen die
Dateien nach Namen sortiert, 5 je Seite, zu zweit in einer Zeile, jede mit
dem Modell, das ihre Datei nennt; `Zeige weitere Dateien an.` nimmt das
Feld nach der letzten Datei, frei von ABBRECHEN. Jede Liste mit mehr als 5
Einträgen steht zu zweit in einer Zeile, ein Eintrag breiter als eine
Spalte in einer eigenen Zeile. Die
Dateien mit einem vorgeschlagenen Namen, `HITEC` und 3 Ziffern, stehen
zusammen an der Stelle von `HITEC000`, die höchste Nummer zuerst. Bei mehr
als 5 Dateien zählt sie der Titel, `DATEIEN 1 BIS 5 VON 7`, und `Zeige weitere Dateien an.` blättert weiter, nach der letzten zurück zur ersten
Seite. Das Panel fragt die Karte nach jeder Seite und wartet höchstens
5000ms darauf: sonst `Die Karte lässt sich nicht lesen: Lege sie neu ein.`

![Die Dateien auf der Karte](img/de/servo-hitec-files.png)
![Die zweite Seite von 7 Dateien](img/de/servo-hitec-files-next.png)
![Eine Karte ohne Servodateien](img/de/servo-hitec-files-none.png)

### Speichern

`Speichere die Servowerte in einer neuen Datei.` öffnet die Tastatur
mit dem nächsten freien vorgeschlagenen Namen, `HITEC001` bis `HITEC999`.
Die Tastatur nimmt bis zu 16 Zeichen: A bis Z, 0 bis 9, `-`, `_` und den
Punkt. **OK** speichert die zuletzt ausgelesenen Servowerte. Änderungen im
Entwurf stehen nicht in der Datei. Vor dem Speichern wird der Name geprüft;
vorhandene Dateien werden nicht ersetzt. Der Namensvergleich unterscheidet
nicht zwischen Groß- und Kleinschreibung. Dateien mit längeren Namen bis
32 Zeichen werden ebenfalls aufgelistet und geladen.

![Der Name einer neuen Datei](img/de/servo-hitec-name.png)
![Ein vergebener Name](img/de/servo-hitec-name-exists.png)

| Ergebnis | Angezeigt |
| --- | --- |
| Gespeichert | `Servowerte auf der Karte gespeichert: WING-L.` |
| Ein Punkt am Anfang oder Ende, oder ein reservierter Name: `HITEC`, `CON`, `PRN`, `AUX`, `NUL`, `COM1` bis `COM9`, `LPT1` bis `LPT9`, allein oder vor einem Punkt | die Tastatur öffnet sich wieder unter `UNGÜLTIGER NAME`; `Dieser Name ist reserviert oder beginnt oder endet mit einem Punkt: Gib einen anderen ein.` |
| Eine Datei hat den Namen | die Tastatur öffnet sich wieder unter `NAME VERGEBEN. WÄHLE EINEN ANDEREN.`; `Eine Datei hat diesen Namen schon und bleibt: Gib einen anderen ein.` |
| Keine Karte | `Keine Karte, nichts ins Servo geschrieben. Lege eine Karte ein.` |
| Karte voll, oder `HITEC001` bis `HITEC999` beim Backup vor einem Schreiben alle vergeben | `Die Karte ist voll, nichts ins Servo geschrieben. Lösche Dateien.` |
| Die Karte ist schreibgeschützt, oder `BENCH`, `BENCH/HITEC` oder `BENCH/HITEC/CONF` ist auf der Karte eine Datei und kein Ordner | `Nicht gespeichert: Nimm den Schreibschutz weg. Hilft das nicht, prüfe BENCH/HITEC/CONF am Computer.` |
| Die Karte scheitert am Schreiben der Datei oder antwortet nicht innerhalb von 5000ms | `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Lege sie neu ein.` |

Schließt die Karte das Speichern erst nach dem Ablauf der 5000ms ab,
bleibt die angelegte Datei erhalten. Die angezeigte Meldung bleibt
unverändert.

### Das Backup vor dem ersten Schreiben

Das Backup der Sitzung enthält die ersten nach VERBINDEN vollständig
ausgelesenen Werte und liegt im Arbeitsspeicher des Panels. Wird beim
späteren Auslesen dasselbe Servo erkannt, bleibt es unverändert. Wird das
Servo als ein anderes behandelt, ersetzt das neue Ausleseergebnis das Backup.

Ein klassisches Servo gilt als anders, wenn Name, Datum, Seriennummer oder
Version abweichen. Ein Servo der D-Serie gilt als anders, wenn seine
Modellnummer abweicht oder seine Werte nicht zur Folge der Auslese- und
Schreibvorgänge dieser Sitzung passen. Der Port ist gehalten, also schreibt
nur diese Sitzung ins Servo. Ein Ausleseergebnis der D-Serie wird dem zuvor
ausgelesenen Servo zugeordnet, wenn:

- kein Schreiben der Sitzung ungeprüft ist und jedes Register, das ein
  Schreiben sendet, den Wert des Lesens davor hält; oder
- ein Schreiben ungeprüft ist (seine Prüfung scheiterte, oder es wurde
  unterbrochen) und der Vermerk dieses Schreibens die Werte erklärt: das
  Lesen findet die Werte vor dem Schreiben, seine neuen Werte oder von
  beiden etwas ([Der Vermerk eines
  Schreibvorgangs](#der-vermerk-eines-schreibvorgangs)). Ist der Vermerk
  verworfen, entscheiden die Werte, gegen die Werte, die die gescheiterte
  Prüfung zurückgelesen hat.

Der Vergleich bezieht sich auf das vorige Ausleseergebnis, nicht auf das
Backup. Erfolgreich geprüfte Schreibvorgänge der Sitzung, einschließlich
der ID 0x32, erhalten deshalb die Zuordnung. Ein zweites Exemplar eines
Modells, das ohne VERLASSEN oder VERBINDEN an den Port kommt, beendet das
Backup deshalb beim ersten vollständigen Auslesen, wenn seine
Seriennummer (klassisch) oder seine ID 0x32 (D-Serie) von der des
Exemplars abweicht, von dem das Backup stammt. Wird ein Servo als ein
anderes behandelt, erscheint

```
Werte weichen vom letzten Auslesen ab. Wird als anderes Servo behandelt.
Sein Backup enthält die Werte dieses Auslesevorgangs.
```

Die Zeile der Backup-Datei entfällt, ZURÜCKSPIELEN bietet das Backup des
ersten Servos nicht an, und das erste Schreiben auf das neue Servo
speichert eine eigene Backup-Datei. Besteht ein Vermerk, steht seine Zeile
an der Stelle dieser beiden. VERLASSEN, das nächste VERBINDEN, eine
verlorene Verbindung und ein Neustart des Panels beenden das Backup; das
erste Lesen der nächsten Sitzung ist ihr Backup ohne diese Zeilen. Eine automatische oder manuelle Speicherung zählt nur für das Backup,
das bei der Anfrage bestand. Eine späte Antwort nach VERLASSEN und
VERBINDEN oder nach dem Auslesen eines anderen Servos gilt nicht als
Speicherung des neuen Backups.

![Ein anderes Servo in der Sitzung gelesen](img/de/servo-hitec-other-servo.png)

Ist eine Karte eingebunden, speichert der erste Schreibvorgang einer
Sitzung, der einen Schritt sendet, zuerst das Backup ohne Nachfrage in
einer neuen Datei unter dem nächsten vorgeschlagenen Namen. Das gilt für
n WERTE SCHREIBEN, PRÜFSUMME REPARIEREN, ZURÜCKSPIELEN und WERKSEINSTELLUNG. Die Halteseite von ZURÜCKSPIELEN, PRÜFSUMME REPARIEREN und WERKSEINSTELLUNG sagt `Die bisherigen
Servowerte werden vor dem Schreiben in einer neuen Kartendatei gesichert.`
und die Zustandszeile `Backup-Datei wird auf der Karte gespeichert.`,
solange die Karte arbeitet. Das Servo erhält nichts, bevor die Karte die
Datei hält. Eine Karte, die voll oder schreibgeschützt ist, die am
Schreiben scheitert, die zwischen Anfrage und Datei den Steckplatz verlässt
oder die nicht innerhalb von 5000ms antwortet, beendet das Schreiben mit
den Zeilen der Tabelle oben, und nichts wird ins Servo geschrieben.
ABBRECHEN und STOP, während die Karte arbeitet, beenden das Schreiben
ebenso. Eine Datei, die die Karte nach den 5000ms anlegt, hält das Backup
trotzdem; das Schreiben geht nicht von selbst weiter. Der Reiter SERVO
nennt dann die Datei: `Backup-Datei dieser Sitzung: HITEC003.` Ein
Speichern von Hand vor dem ersten Schreiben zählt als diese Datei, solange
das Servo noch die Werte des Backups hält. Ein Speichern von Hand nach
einem Schreiben hält die geschriebenen Werte und lässt die Zeile, wie sie
ist. Die Backup-Datei und jedes Speichern von Hand des Servos, wie die
Sitzung es vorfand, vor dem ersten Schreiben tragen `backup=1`; jedes andere
Speichern trägt `backup=0`. Eine passende klassische Backup-Datei kann auch gespeicherte Zellen ohne
änderbare Einstellung zurückspielen
([Laden einer Backup-Datei](#laden-einer-backup-datei)).

![Die Backup-Datei unterwegs](img/de/servo-hitec-backup-saving.png)
![Die Backup-Datei genannt](img/de/servo-hitec-backup-file.png)

#### Ohne Karte

Ohne eingebundene Karte bleibt das Schreiben möglich. Solange Änderungen
warten, zeigt der Reiter SERVO `Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.` in der Warnfarbe, und 2s Halten auf **n WERTE SCHREIBEN** sendet
das Schreiben ohne Datei. Eine Karte, die während dieses Haltens entnommen
wird, hält das Schreiben einmal auf ([Schreiben](#schreiben)). Die Halteseiten der anderen Schreibvorgänge
zeigen drei zusätzliche Zeilen:

```
Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.
Das Backup dieser Sitzung liegt nur im Speicher des Prüfstands.
Es geht beim Sitzungsende oder bei Stromausfall am Prüfstand verloren.
```

Nach dem Schreiben zeigt der Reiter SERVO `Keine Karte, keine Backup-Datei: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege eine Karte ein.` Eine
später in der Sitzung eingelegte Karte erhält das Backup mit dem nächsten
Schreiben. Die Datei enthält die Werte vom Beginn der Sitzung. Wird die
Karte nach dem Speichern der Backup-Datei entfernt, bleiben weitere
Schreibvorgänge möglich. Diese Halteseiten zeigen dann `Keine Karte: Die alten Werte bleiben nur im Panel. Lege eine Karte ein, um sie zu sichern.` Eine eingelegte Karte, die sich nicht einbinden lässt,
gilt als nicht vorhanden. Anstelle von `Keine Karte: Lege eine ein` nennt die Meldung die erkannte Ursache, wie bei der
KST-Servoprogrammierung ([Ohne
Karte](ServoProgrammer-de.md#ohne-karte)).

![Das Backup nur im Arbeitsspeicher](img/de/servo-hitec-nofile.png)

### Laden

Tippe auf eine Datei, um sie zu laden. Die Zellen oder Register jedes
änderbaren Werts werden unverändert in den Entwurf übernommen; unbekannte
Codierungen bleiben Rohwerte. Bei einem klassischen Entwurf wird der
Ausgleich in Zelle 0x1C neu berechnet. Geänderte Werte sind mit `*` markiert,
und **n WERTE SCHREIBEN** zählt sie. Das Servo erhält erst Werte nach 2s
Halten auf dieser Taste.

![Eine geladene Datei](img/de/servo-hitec-file-loaded.png)

| Datei | Angezeigt |
| --- | --- |
| Geladen | `WING-L geladen. 2 Werte weichen von den Servowerten ab.` oder `WING-L geladen. 1 Wert weicht von den Servowerten ab.` |
| Hält die änderbaren Werte des Servos | `WING-L stimmt mit den Servowerten überein. Nichts zu schreiben.`; der Entwurf wird zu den Werten des Servos, und eine Änderung von vor dem Laden fällt samt ihren Bestätigungen weg |
| Werte außerhalb der änderbaren weichen ab | eine zweite Zeile: `2 gespeicherte Werte außerhalb der Einstellungen weichen ab. Sie werden nicht geladen.` oder `1 gespeicherter Wert außerhalb der Einstellungen weicht ab. Er wird nicht geladen.` |
| Eine Backup-Datei des gelesenen Servos, deren Werte außerhalb der änderbaren abweichen | DIESE DATEI PRÜFEN mit `Werte außerhalb der Einstellungen, auch geladen: 1.`; nach dem Halten dieselbe Zeile unter der Zeile des Ladens ([Laden einer Backup-Datei](#laden-einer-backup-datei)) |
| Von der anderen Serie | `Die Datei ist für KLASSISCH, dieses Servo ist D-SERIE: Wähle eine andere Datei.` |
| Vom anderen klassischen Layout | `Die Datei ist für HS-7xxx-Servos, dieses Servo ist HS-5xxx: Wähle eine andere Datei.` |
| Von einem anderen Modell desselben Layouts, oder jenseits einer weichen Regel | DIESE DATEI PRÜFEN, unten; `Bestätige die Warnungen, bevor du diese Datei lädst.` |
| Eine falsche Prüfsumme | `Die Datei ist beschädigt oder geändert: Wähle eine andere.` `Von Hand geänderte Dateien gehen nicht: Wähle eine, die der Prüfstand gespeichert hat.` |
| Endet vor ihrer Prüfzeile | `Die Datei ist beschädigt, ihr Ende fehlt: Wähle eine andere.` und dieselbe zweite Zeile |
| Eine Zeile, die nicht die fällige ist | `Zeile 5 der Datei ist nicht lesbar: Wähle eine andere Datei.` und dieselbe zweite Zeile |
| Keine Servodatei, oder größer als 320 Bytes | `Das ist keine Datei mit Servowerten: Wähle eine andere.` |
| Die Karte lässt sich nicht lesen oder antwortet nicht innerhalb von 5000ms | `Die Karte lässt sich nicht lesen: Lege sie neu ein.` |

![Eine Datei der anderen Serie](img/de/servo-hitec-file-series.png)
![Eine beschädigte Datei](img/de/servo-hitec-file-damaged.png)

DIESE DATEI PRÜFEN öffnet sich vor dem Übernehmen in den Entwurf, wenn die
Datei ein anderes Modell nennt. Dann erscheinen `Dateimodell D series 34999, Servomodell
D485HW.` und `Werte eines anderen Modells eignen sich möglicherweise nicht für dieses Servo.`
Die Seite erscheint auch, wenn ein Dateiwert eine Warnregel auslöst, die
der aktuelle Servowert einhält. Sie nennt die Datei, die abweichenden Werte
und dieselben Warnungen wie beim Ändern einzelner Werte
([Ein Wert, der einen zweiten
Blick braucht](#ein-wert-der-einen-zweiten-blick-braucht)).

Warnungen haben Vorrang vor Wertzeilen. Die letzte passende Wertzeile zählt
die übrigen, etwa `und 3 weitere`; bei Bedarf entfallen alle Wertzeilen.
Passen die Warnungen trotzdem nicht über die Haltetaste, führt **2s HALTEN ZUM
FORTFAHREN** zum nächsten Teil. Der Dateiname bleibt darüber sichtbar.
Eine Datei eines anderen Modells, die alle 7 Regeln auslöst, braucht auf
Englisch und auf Deutsch 2 Teile. **2s HALTEN ZUM LADEN** im letzten Teil
übernimmt die Werte in den Entwurf und bestätigt jede Warnregel für ihren
Wert. **ABBRECHEN** lässt den Entwurf in jedem Teil unverändert.

![Ein Wert jenseits einer weichen Regel](img/de/servo-hitec-file-check.png)
![Eine Datei eines anderen Modells](img/de/servo-hitec-file-model.png)
![Ein anderes Modell jenseits aller Regeln, der erste Teil](img/de/servo-hitec-file-warnings.png)
![Der zweite Teil](img/de/servo-hitec-file-warnings-next.png)

#### Was eine Datei nicht lädt

Eine normale Datei lädt nur änderbare Werte in den Entwurf. Das Schreiben
ins Servo ist ein eigener Schritt. Unverändert bleiben bei der D-Serie
die Register 0x00 (das Modell), 0x04, 0x22, 0x64 (EMPFINDLICHKEIT), 0xD4
und 0xD6; bei klassischen Servos die Zellen ohne änderbare Einstellung in
0x00 bis 0x23, die Werkszellen 0x30 bis 0x53, Name, Datum, Seriennummer
und Version. Die Position der D-Serie, Register 0x0C, und der klassische
Ausgleich, Zelle 0x1C, zählen nicht als Unterschiede. ZURÜCKSPIELEN des
Sitzungsbackups und eine passende Backup-Datei können zusätzlich sonst
nicht änderbare klassische Zellen übernehmen, die der Schreibplan
unterstützt. Der folgende Abschnitt beschreibt diesen Umfang.
Schreibgeschützte Identitäts- und Werksdaten werden dabei nicht geschrieben.

#### Laden einer Backup-Datei

Eine Backup-Datei ist eine Datei mit `backup=1` oder eine Datei ohne Zeile
`backup=` unter einem vorgeschlagenen Namen, `HITEC001` bis `HITEC999`.
Eine Backup-Datei des gelesenen Servos lädt jede Adresse, die ein
Schreiben sendet, wie ZURÜCKSPIELEN des Backups der Sitzung: die
klassischen Zellen 0x00 bis 0x23 ohne den Ausgleich 0x1C und die 12
Register der D-Serie 0x32, 0x44, 0x4C, 0x4E, 0x54, 0x5E, 0x60, 0x6C, 0x9C,
0xB0, 0xB2 und 0xC2. Die Datei wird dem ausgelesenen Servo zugeordnet, wenn Serie und Layout
passen und die folgenden Identitätsfelder übereinstimmen:

| Serie | Verglichen mit dem gelesenen Servo |
| --- | --- |
| D-Serie | die Modellnummer, Register 0x00 |
| Klassisch | die Namenszellen 0x60 bis 0x6F, die Datumszellen 0x70 bis 0x73, die Seriennummernzellen 0x80 bis 0x87 und die Version |

Eine Backup-Datei eines anderen Servos und jede Datei mit `backup=0` lädt
wie jede andere Datei. Jedes der 12 Register der D-Serie ist ein änderbarer
Wert; eine Backup-Datei der D-Serie lädt also, was jede Datei lädt.

WERKSEINSTELLUNG eines HS-7955TG ändert Zelle 0x22, AUFLÖSUNG, die keine
Änderung erreicht. Nach VERLASSEN ist das Backup der Sitzung weg; die vor
WERKSEINSTELLUNG gespeicherte Backup-Datei `HITEC001` bringt 0x22 mit den 4
Werten der Zellen 0x08, 0x13, 0x14 und 0x1B zurück.

Weicht eine klassische Zelle außerhalb der änderbaren Werte ab, öffnet
sich zuerst DIESE DATEI PRÜFEN mit `Werte außerhalb der Einstellungen, auch geladen: 1.`. **2s HALTEN ZUM LADEN** übernimmt die
Zellen in den Entwurf, und die Meldung zeigt dieselbe Zeile unter
`HITEC001 geladen. 5 Werte weichen von den Servowerten ab.` Eine Zelle, die
keine Wertzeile nennt, zählt als Wert von **n WERTE SCHREIBEN**, und das Schreiben sendet die Zelle. ZURÜCKSPIELEN,
PRÜFSUMME REPARIEREN und WERKSEINSTELLUNG warten darauf wie auf eine
Änderung; ÄNDERUNGEN VERWERFEN verwirft sie.

![Eine Backup-Datei mit einer Zelle ohne Einstellung](img/de/servo-hitec-classic-file-backup.png)

## Zurückspielen des Backups der Sitzung

**ZURÜCKSPIELEN** bietet `Backup der zuerst in dieser Sitzung ausgelesenen
Werte.` an, solange das Backup in einer Adresse, die ein Schreiben sendet,
vom Servo abweicht: jedes Register der D-Serie und jede klassische Zelle
0x00 bis 0x23, die ein Plan schreibt, rohe Werte eingeschlossen.

Ein klassisches Servo, dessen Seriennummer, 7 ASCII-Ziffern in den Zellen
0x80 bis 0x86, das Auslesen und das Backup gleich halten, ist das Exemplar,
von dem das Backup stammt. Für es öffnet ein Tipp ZURÜCKSPIELEN wie unten.
Ein Servo der D-Serie hat kein Register mit einer Seriennummer, das der
Prüfstand kennt: seine ID 0x32 ist eine Einstellung, und zwei Exemplare
eines Modells können dieselbe ID und dieselben Werte halten. Ein
klassisches Servo mit einer Zelle der Seriennummer, die keine ASCII-Ziffer
ist, hat ebenfalls keine Seriennummer. Für beide trägt die Seite
ZURÜCKSPIELEN drei Zeilen mehr, und ihr 2s Halten bestätigt das Exemplar:

```
Halte nur, wenn dies das Servo des Backups ist: Der Prüfstand kann es nicht prüfen.
Servo: D485HW, ID 0 (0x32).
Backup vor 5s ausgelesen.
```

Ein klassisches Servo ohne Seriennummer zeigt `Servo: HS-5645MG, keine
Seriennummer.` Das Alter steht bis 119s in Sekunden und ab 120s in ganzen
Minuten. Die drei Zeilen nehmen den Platz von drei Werten ein: Die Seite
hat 2 Zeilen für die Werte, die sich ändern. ABBRECHEN verlässt die Seite,
ohne zu schreiben. Ein Tipp an eine andere Stelle der Seite bewirkt
nichts. Ein Druck kürzer als 2s zeigt `Halte 2s, um zurückzuspielen.` im
Band und schreibt nichts. Ein Finger, der die Schaltfläche verlässt, und
eine abgebrochene Berührung beenden das Halten, ohne etwas zu senden; ein
STOP während des Haltens lehnt das Schreiben vor dem ersten Schritt ab.
Die Bestätigung gilt für dieses eine Schreiben.

Das zweite Lesen des Schreibens liest bei einem klassischen Servo die
Seriennummer erneut, bei einem Servo der D-Serie die Register, die ein
Plan schreibt, die ID 0x32 eingeschlossen. Ein Servo mit anderer
Seriennummer oder ID, das nach dem letzten ALLES AUSLESEN an den Port
kommt, beendet das Schreiben, bevor ein Schritt hinausgeht, ob gehalten
oder nicht, mit der ersten abweichenden Zelle oder dem ersten abweichenden
Register: `Zwei Auslesevorgänge weichen bei 0x32 ab. Lies mit ALLES
AUSLESEN erneut aus.`

![ZURÜCKSPIELEN des Backups einer D-Serie, das Exemplar wird erfragt](img/de/servo-hitec-restore-unit.png)

Ein Tipp öffnet ZURÜCKSPIELEN: die Werte, die sich ändern, `Dieses Backup wird ohne
Prüfung der Grenzwerte zurückgespielt.`, die Zahl der klassischen Zellen
ohne änderbaren Wert, die es zurückschreibt, `Werte außerhalb der Einstellungen, auch zurückgespielt: 1.`, und die Zeilen der
Backup-Datei. **2s HALTEN ZUM ZURÜCKSPIELEN** schreibt es als Schreiben:
zuerst die Backup-Datei, wenn keine es hält, der Vermerk, die Schritte und
das Zurücklesen. Es endet mit `Backup zurückgespielt und geprüft.` Es
braucht keine offene Änderung. Besteht ein Vermerk eines
unterbrochenen Schreibens, behält es diesen und braucht zuerst dessen
Vergleich durch ALLES AUSLESEN, wie ZURÜCKSPIELEN des Vermerks.

![Die Liste ZURÜCKSPIELEN](img/de/servo-hitec-restore-backup.png)
![ZURÜCKSPIELEN des Backups der Sitzung eines HS-5645MG](img/de/servo-hitec-restore-page.png)

## WERKSEINSTELLUNG

Nur klassische Servos. Ein klassisches Servo hält seine Werkswerte in den
Zellen 0x30 bis 0x53, im selben Aufbau wie seine Einstellungen in den
Zellen 0x00 bis 0x23. Das Zurücksetzen des HPP-21 Plus kopiert sie
darüber, am Prüfstand am 18.10.2026 für das HS-5645MG und das HS-7955TG
mitgeschnitten. WERKSEINSTELLUNG unter WEITERES plant dieselbe Kopie aus
den eigenen Werkszellen des Servos, wie gelesen, mit berechnetem
Ausgleich, und öffnet eine Seite mit `Alle Einstellungen werden auf die Werkswerte zurückgesetzt.`, `Quelle sind die im Servo gespeicherten Werkswerte 0x30-0x53.`, den Werten, die sich ändern, der Zahl der Zellen ohne
Einstellung, die sie schreibt, `Werte außerhalb der Einstellungen, auch geschrieben: 1.`, der Zeile zum Servohorn und den Zeilen der Backup-Datei. **2s HALTEN ZUM SCHREIBEN** schreibt sie als
Schreiben und endet mit `Werkswerte geschrieben und geprüft.` Sie braucht
keine offene Änderung und keinen Vermerk. Sie wird
angeboten, solange eine Zelle von 0x00 bis 0x23, die ein Schreiben sendet,
von ihrer Werkszelle abweicht, auch eine, die keine Einstellung nennt; ein
Servo, dessen Zellen die Werkswerte schon halten, erhält `Nichts zu schreiben: Ändere zuerst einen Wert.`

Die Servoprogrammierung bietet WERKSEINSTELLUNG für die D-Serie nicht an.
Der Rücksetzbefehl des Servos (Register 0x6E = 0x0F0F, wie vom HFP-30
gesendet) hinterlässt Werte, die vorher nicht bekannt sind. Eine Halteseite
kann sie deshalb nicht auflisten, und für die Prüfung fehlen erwartete
Vergleichswerte.

![WEITERES eines klassischen Servos](img/de/servo-hitec-classic-more-factory.png)
![WERKSEINSTELLUNG](img/de/servo-hitec-classic-factory.png)
![WERKSEINSTELLUNG geschrieben](img/de/servo-hitec-classic-factory-done.png)
![WERKSEINSTELLUNG einer Zelle ohne Einstellung](img/de/servo-hitec-classic-factory-cell.png)

## PRÜFSUMME REPARIEREN

Ein klassisches Servo, dessen Zellen 0x00 bis 0x1C modulo 256 nicht 0
ergeben, zeigt PRÜFSUMME `FALSCH`, und der Reiter SERVO sagt
`WEITERES > PRÜFSUMME REPARIEREN schreibt den gespeicherten Wert 0x1C.` PRÜFSUMME
REPARIEREN unter WEITERES öffnet eine Seite, die den Wert der Zelle und den
Ausgleich nennt, `Schreibt Wert 0x1C: 0x5F -> 0x5E. Die Summe der Werte 0x00-0x1C ist danach 0.`; ihr Halten schreibt
den Ausgleich allein, mit seinem Vermerk und dem Zurücklesen der Zellen
0x00 bis 0x23. Es braucht keine bestehende Änderung (n WERTE
SCHREIBEN schreibt den Ausgleich mit den Änderungen) und keinen Vermerk.

![Eine falsche klassische Prüfsumme](img/de/servo-hitec-classic-sum.png)
![PRÜFSUMME REPARIEREN](img/de/servo-hitec-classic-repair.png)

## VERLASSEN

Das Home-Feld oder VERLASSEN im Kopf öffnet
PROGRAMMIERMODUS VERLASSEN; 2s Halten auf `2s HALTEN ZUM VERLASSEN`
verlässt ihn:

- D-Serie: ein Neustart des Servos (Register 0x46 = 1), das danach 1s lang
  Signale ignoriert; die Versorgung bleibt unverändert.
- Klassisch: Der PD mini oder die feste 5V-Versorgung des Carriers wird
  aus- und eingeschaltet. Die Auszeit von 500ms beginnt mit der Bestätigung,
  dass der Ausgang aus ist. Beim PD mini sendet der Treiber die
  bestätigende Leseanfrage 250ms nach dem Ausschalten (`PDMINI_CONFIRM_MS`).
  Nach dem Auslesen der Sollwerte und des aktiven Slots schaltet er wieder
  ein. Der Ausgang des PD mini ist etwa 760ms aus: An einem Modul wurden
  762ms bei der Schwelle von 1,4V eines Logikanalysators gemessen. Der
  Anteil der eigenen Schaltzeit des Moduls ist nicht separat gemessen.

Dann CLOSE: der Port ist wieder in PWM, und die Meldung sagt
`Der Port ist wieder im Testermodus.` VERLASSEN wird auch an einem gestoppten
Port, bei SERVO oder MOTOR EIN und mit gesetztem STOP angenommen: den Neustart
lehnt ein gestoppter Port ab, das CLOSE wird immer angenommen.

Wird SERVO verlassen, während ein VERBINDEN läuft, das erste Lesen
eingeschlossen, wird es abgebrochen und der Port geschlossen; der Ausgang
des PD mini oder PROG 5V des Carriers geht sofort aus. Am Port eines
Servo Moduls und ohne schaltbare Versorgung folgt auf den Abbruch das
VERLASSEN wie oben, und die Versorgung bleibt an. Eine offene Sitzung behält
Port und Versorgung bis VERLASSEN.

![PROGRAMMIERMODUS VERLASSEN, D-Serie](img/de/servo-hitec-leave.png)
![PROGRAMMIERMODUS VERLASSEN, klassisch](img/de/servo-hitec-classic-leave.png)

Mit ungeschriebenen Änderungen beginnt die Seite mit `Noch nicht geschriebene
Änderungen gehen verloren.` und listet jede Änderung mit Name, Wert des Servos
und Wert des Entwurfs, `SOFT START: 20% -> 60%`, in der Reihenfolge der Reiter;
bei mehr Änderungen als Zeilen zählt die letzte Zeile den Rest. Geladene Zellen
ohne Einstellung zählt `Werte außerhalb der Einstellungen, nicht geschrieben: 1.`
**2s HALTEN: OHNE SCHREIBEN VERLASSEN** verwirft die Änderungen, schreibt nichts
und verlässt wie oben; **BLEIBEN** schließt die Seite und behält sie.

![PROGRAMMIERMODUS VERLASSEN mit zwei ungeschriebenen Änderungen](img/de/servo-hitec-leave-edits.png)
![Das Halten von PROGRAMMIERMODUS VERLASSEN nach 1s](img/de/servo-hitec-leave-hold.png)

Wenn der PD mini das Servo versorgt, endet VERLASSEN bei beiden Serien
normalerweise mit eingeschaltetem Ausgang bei Programmierspannung und
Strombegrenzung der Sitzung. Weichen die Sollwerte von vor VERBINDEN davon
ab, fragt SERVO, sobald der Port wieder in PWM ist: `Netzteil-Sollwerte 5.50V 2.00A am eingeschalteten Ausgang wiederherstellen?`, unter NETZTEIL IST
EINGESCHALTET, mit der Änderung jedes abweichenden Sollwerts.

- **JA** gibt dem eingeschalteten Ausgang beide Sollwerte von vor
  VERBINDEN. Eine Spannung, die von 6,0V oder darunter über 6,0V steigt,
  öffnet zuerst NUR HV-SERVOS, und **2s HALTEN ZUM ÜBERNEHMEN** gibt beide
  Sollwerte; sein ABBRECHEN behält die der Sitzung.
- **NEIN** behält die Sollwerte der Sitzung. Die von vor VERBINDEN kommen
  beim nächsten Ausschalten des Ausgangs zurück.

Die Frage kommt einmal je Verlassen, und nicht:

- solange ein KST- oder Hitec-Programmierport das Netzteil belegt; übernimmt
  ein Port das Netzteil bei geöffneter Frage, wird die Frage geschlossen;
- solange ein Tastenfeld, eine Liste, eine Warnung oder eine andere Frage
  von SERVO offen ist oder NETZTEIL EIN gehalten wird: sie folgt, sobald
  diese geschlossen sind;
- nachdem der Ausgang zwischen dem Verlassen und der Frage ausging, ein
  Fehler ihn ausschaltete oder ein STOP kam; ein Ausschalten, das
  angefordert wird, während sie steht, NETZTEIL AUS eingeschlossen,
  schließt sie bereits vor der Bestätigung, dass der Ausgang aus ist;
- innerhalb eines Endlagenlaufs, dessen Lesesitzung durch dasselbe
  Verlassen geht;
- wenn sich nach dem Verlassen ein Sollwert änderte oder die Sollwerte von
  vor VERBINDEN nach Begrenzung auf die SUPPLY-Grenzen denen der Sitzung
  gleichen;
- bei jedem anderen Ende des Haltens des Ports am Netzteil: PORT
  FREIGEBEN, ein STOP, ein Fehler, ein verlorener Link, ein Neustart des
  Panels oder des IOmcu, ein Port, den der IOmcu ohne Verlassen
  zurückgibt, oder Ports, die auf ihre eigene Versorgung wechseln, während
  eine Sitzung den PD mini hält. Bei eingeschaltetem Ausgang bleiben die
  Sollwerte der Sitzung dann bis zum nächsten Ausschalten.

Die Frage steht nur auf SERVO. Endet ein Verlassen, während eine andere
Seite angezeigt wird, kommt die Frage, sobald SERVO wieder
angezeigt wird, solange der Ausgang eingeschaltet bleibt. Bleibt sie
unbeantwortet, wenn SERVO verlassen wird, ist sie weg, wie bei NEIN.

![Die Frage nach dem Verlassen](img/de/servo-hitec-restore-ask.png)
![JA über 6,0V](img/de/servo-hitec-restore-hv.png)

## STOP, Ausschalten und eine verlorene Verbindung

| Ereignis | Der Port | Was der Bediener tut |
| --- | --- | --- |
| STOP, gedrückt oder vom Prüfstand selbst | Der IOmcu bricht die Transaktion nach dem Frame auf der Leitung ab, behält den Port mit losgelassenem Pin und setzt STOPPED. Das Panel setzt den Stopp und hält den Heartbeat zurück | `Gestoppt. Der Pin ist frei. Drücke STOP, dann halte ihn 2s.`, und keine Zeile bietet LÖSEN an. LÖSEN und ALLES AUSLESEN werden bei gesetztem STOP abgelehnt: der IOmcu würde das CLEAR als UNSAFE ablehnen. Halte STOP 2s und schließe das Lösen ab. Danach setzt LÖSEN fort oder VERLASSEN beendet die Sitzung |
| Ein Ausschalten am Prüfstand allein | STOPPED, kein gesetzter Stopp | `Gestoppt. Der Pin ist frei. Tippe auf LÖSEN zum Fortsetzen oder auf VERLASSEN.` LÖSEN setzt das Auslesen fort |
| ABBRECHEN | Der Vorgang endet; der Port bleibt gehalten | ALLES AUSLESEN erneut, oder VERLASSEN |
| Die Verbindung verstummt | Der Failsafe des IOmcu löst aus, und der Port bleibt gehalten; das Modul des Panels zählt ihn nicht als seinen | Sobald die Verbindung zurück ist, sagt die Programmierung `Eine andere Hitec-Verbindung belegt diesen Port.` und bietet PORT FREIGEBEN an |
| Das Panel startet neu | Wie bei einer verlorenen Verbindung | Wie bei einer verlorenen Verbindung |
| Ein Fehler des Prüfstands ([Sicherheit, Fehler](Safety-de.md#fehler)) oder ein Vorgang, der in einer Störung des Servos oder der Leitung endet: kein Servo, eine falsche Antwort beim Einstieg, ein gescheitertes Lesen, ein klassisches Schreiben ohne Antwort, ein Zurücklesen mit Abweichung, ein Schritt, den der Decoder abwies | Ein laufendes Schreiben endet zuerst: der IOmcu hält die Versorgung bis zu seinem letzten Schritt und 150ms danach an, höchstens 10000ms. Dann wird die schaltbare Servoversorgung (PD mini oder feste 5V des Carriers) ausgeschaltet, und der Port bleibt ohne Versorgung gehalten: das ON eines POWER wird abgewiesen. Ein IOmcu älter als Link 4.31 lässt die Versorgung an ([Die Versorgung eines Programmierports](Safety-de.md#die-versorgung-eines-programmierports)) | VERLASSEN, dann VERBINDEN |

Am Sitzungsende entfallen Meldungen über den aktuellen Zustand: das
Auslesen, eine verglichene oder geladene Datei, eine abgelehnte Änderung
und einen wartenden Schreibvorgang. Ergebnisse bleiben sichtbar: ein
Schreibvorgang und seine Prüfung, eine gespeicherte oder abgelehnte Datei,
der Abschluss eines Vorgangs und jede Meldung in der Gefahrenfarbe.

![STOP gesetzt](img/de/servo-hitec-stopped.png)

## Ein Port, den eine andere Sitzung hält

Ein Port, den die HITEC-Page hält und den dieses Panel nicht geöffnet hat, von
der Prüfstandskonsole geöffnet oder über eine verlorene Verbindung oder einen
Neustart des Panels gehalten, lässt die Hitec-Zeile aktiv: die Programmierung
öffnet sich mit dem Kopf `GPIO 13 PROG-PORT 1  BELEGT` und
`Andere Hitec-Sitzung belegt ihn.` PORT FREIGEBEN öffnet eine Seite; 2s Halten
auf `2s HALTEN ZUM FREIGEBEN` sendet CLOSE, das der IOmcu annimmt, ob er dem
Heartbeat traut oder nicht. Die Versorgung bleibt unverändert. Der Port muss
freigegeben sein, bevor das Einschalten möglich ist. Ist am Panel ein STOP
gesetzt, halte STOP 2s und schließe zuerst das Lösen ab. Sind die normalen
Voraussetzungen zum Einschalten erfüllt, hebt das Einschalten den ausgelösten
Failsafe des IOmcu auf.

![Ein Port, den eine andere Sitzung hält](img/de/servo-hitec-other.png)
![PORT FREIGEBEN](img/de/servo-hitec-release.png)
![Der Port freigegeben](img/de/servo-hitec-released.png)

## Meldungen

| Zeile | Wann |
| --- | --- |
| `Kein Servo der D-Serie antwortet. Prüfe Stecker, Empfangsart und Serie.` | beim letzten von 3 Versuchen eines Lesens der D-Serie kam kein Byte |
| `Kein klassisches Servo hat nach dem Einschalten geantwortet. Prüfe Stecker und Serie.` | innerhalb von 2s nach dem Einschalten kam kein `+` |
| `Unerwartete Antwort beim Einstieg in den Programmiermodus. Prüfe die Serie.` | es kamen Bytes, die nicht zum Einstieg passen |
| `Die Antwort des Servos war beschädigt: Der Prüfstand liest erneut (Code 14).` | ein Versuch schlug fehl; der Code ist der des Decoders (`hitec_rx_t`) |
| `Das Servo antwortete bei 0x32 nicht: Prüfe den Stecker, dann ALLES AUSLESEN.` | jeder Versuch an einer Adresse schlug fehl |
| `Zwei Auslesevorgänge weichen bei 0x17 ab. Lies mit ALLES AUSLESEN erneut aus.` | das zweite Lesen vor einem Schreiben weicht vom Lesen ab, aus dem der Plan entsteht ([Das zweite Lesen](#das-zweite-lesen)) |
| `Der IOmcu ist noch von vorhin gestoppt und lehnte ab.` | OPEN oder CLEAR mit UNSAFE abgelehnt; bei FEHLER 10 oder HWSTOP im Band nennt die Zeile den STOP-Taster und die Heartbeat-Leitung. An einem Port des Servo Moduls nennt die zweite Zeile SERVO EIN auf LIVE: das Modul schreibt CLEAR nur beim Einschalten |
| `Der IOmcu beendete das Programmieren, der Port ist im Testermodus: Nutze VERBINDEN.` | der Port ging ohne Befehl dieses Panels zurück in PWM |
| `Der IOmcu antwortete nicht rechtzeitig: Prüfe das CAN-Kabel, dann ALLES AUSLESEN.` | ein Befehl wurde nicht innerhalb von 2000ms angenommen, oder eine Anfrage hatte nach 30.000ms kein Ergebnis |
| `Das Netzteil hat den POWER-Befehl nicht ausgeführt. Prüfe den PD mini.` | POWER endete mit SUPPLY |
| `Der IOmcu hat keinen Platz für die Leitung: Schalte auf OUTPUTS ein Protokoll aus.` | OPEN fand keine freie Leitung |
| `Der IOmcu kann diesen Schritt gerade nicht: Tippe auf VERLASSEN, dann VERBINDEN (Code 7).` | eine Ablehnung ohne eigene Meldung |

![Klassisches VERBINDEN ohne PD mini](img/de/servo-hitec-nopd.png)
![WEITERES](img/de/servo-hitec-more.png)

## Hitec-D-Empfang

Hitec-D-Empfang steht unter WEITERES zur Verfügung, solange der Tester den
Port hält. Auch SERIE lässt sich nur dann ändern. Die Liste bietet zwei
Modi, die im NVS unter `hitec_rx` gespeichert werden:

| Modus | Die Leitung | Hinweis |
| --- | --- | --- |
| PULL-UP (Vorgabe) | ein Widerstand von 2,2kΩ von der Signalleitung zur Servoversorgung zieht die Leitung auf High; der IOmcu liest sie bei freigegebenem Ausgang | `PULL-UP braucht 2.2kΩ an der Signalleitung` |
| PRECHARGE | kein Widerstand; der IOmcu treibt das Pad alle 1086,7ns für 100,0ns auf High und tastet es 113,3ns nach dem Loslassen ab | `PRECHARGE: kein Pull-up an der Signalleitung` |

Fehlt der gespeicherte Wert oder ist er unlesbar, gilt PULL-UP. Das Panel
schreibt den Modus bei jedem Verbindungsaufbau und nach jeder Änderung auf die
HITEC-Page, unabhängig davon, ob SERVO oder MOTOR EIN ist. Der IOmcu übernimmt
ihn beim nächsten OPEN einer Leitung der D-Serie; laufende Sitzungen bleiben
unverändert.

Während einer Sitzung lässt sich der Modus nicht ändern: WEITERES zeigt
die Zeile nicht, und die Portzeile nennt den aktiven Modus (`RX PULL-UP`).
Eine beim Sitzungsstart noch offene Auswahlliste schließt sich. Wähle
VERLASSEN, stelle den Modus ein und wähle erneut VERBINDEN. VERBINDEN wartet
auf die Bestätigung des IOmcu: `Der IOmcu stellt den Empfang noch ein: Warte kurz, dann VERBINDEN.`
Klassische Servos (HS-5xxx, HS-7xxx) benötigen keinen dieser Modi und
ignorieren die Einstellung. Sie gilt sowohl für Leitungen dieser
Servoprogrammierung als auch für die der [Prüfstandskonsole](BenchConsole-de.md).

Unter den beiden Modi sagt die Liste, was der IOmcu nicht hält:

| Die Zeile lautet | Solange |
| --- | --- |
| `Der IOmcu nahm es nicht an: Stelle neu ein.` | der Wert noch nicht bestätigt ist oder der IOmcu ihn abgewiesen hat |
| `Nur PULL-UP: Aktualisiere den IOmcu (0.22.0).` | PRECHARGE eingestellt ist und der IOmcu Protokoll 4.23 spricht: er hat kein Register für den Modus |
| `IOmcu zu alt für Hitec: Aktualisiere ihn (0.21.1).` | PRECHARGE eingestellt ist und der IOmcu Protokoll 4.22 oder älter spricht: er hat keine HITEC-Seite |

Keine Zeile, solange kein IOmcu antwortet, und keine für PULL-UP an einem älteren
IOmcu.

![Die Liste von Hitec-D-Empfang](img/de/servo-hitec-rx.png)

## Läufe

Ein Lauf ist eine Folge von Schreibvorgängen eines SERVO-Werkzeugs, ohne
eine eigene Bestätigungsseite für jeden Schreibvorgang, wie beim
Endlagenlauf eines KST-Servos
([Die Weggrenzen des Servos programmieren](Servo-de.md#die-weggrenzen-des-servos-programmieren)).
Die Servoprogrammierung bietet dafür eine Schnittstelle für Hitec-Servos
(`shared/bench/include/hitec_prog_run.h`,
`shared/ui/include/prog_servo/hitec_panel_run.h`). LIMIT RUN und RUDER AUTO
des SERVO-Bildschirms, jeder mit seinem eigenen SERVO auf HITEC D-SERIE
oder HITEC KLASSISCH, starten Läufe über sie
([Servo: Hitec-Servos](Servo-de.md#hitec-servos)). Das VERBINDEN eines
Laufs nimmt die Serie dieses SERVO, nicht SERIE auf dieser Seite; das Ende
des Laufs setzt SERIE wieder in die Programmierung. Der D-Empfang
(PULL-UP oder PRECHARGE) ist die eine Einstellung, die die Liste WEITERES
dieser Seite und die Listen der Läufe teilen.

Die Sitzungen eines Laufs programmieren mit 5,0V, mit und ohne PD mini,
nie mit PROGRAMMIERSPANNUNG (SET_SERVO_PROG_V). Speist ein PD mini das
Servo, stellt START es auf 5,0V, und es bleibt nach dem Lauf
auf 5,0V eingestellt, sein Ausgang aus
([Servo: Die 5,0V des Laufs](Servo-de.md#die-50v-des-laufs)). Die
Strombegrenzung ist SET A von SUPPLY mit PD mini, ohne PD mini die eigene
Versorgung des Servos ([Servo](Servo-de.md#die-strombegrenzung-des-laufs)). Das Ende des Laufs gibt der
Programmierung Spannung und Strom der Einstellungen zurück, die die
eigenen Sitzungen dieser Seite verwenden.

Ein Lauf schreibt ENDE LINKS und ENDE RECHTS und sonst nichts, in
Wegeinheiten:

| Serie | Links | Rechts | Einheit | Ein Lauf nimmt |
| --- | --- | --- | --- | --- |
| D-SERIE | 0xC2 - 0xB2 | 0xB0 - 0xC2 | Zähler ab NEUTRAL 0xC2; 74,5 je Grad an einem Standardservo (Handbuch der D-Serie) | 1 bis zum kleineren von 0xC2 - 1 und 16383 - 0xC2: 8191 bei NEUTRAL 8192 |
| KLASSISCH | Zelle 0x14 an einem CW-Servo, 0x13 an einem CCW-Servo | Zelle 0x13 an einem CW-Servo, 0x14 an einem CCW-Servo | die Zelle roh | 0 bis 255 |

CW und CCW sind DREHRICHTUNG, wie gelesen: Register 0x5E der D-Serie,
Bit 0 der klassischen Zelle 0x1B. Ein Servo der D-Serie zählt in beiden
Richtungen gleich.

- Halte die Starttaste 2s, um einen Lauf zu starten. Damit bestätigst du
  auch die Warnregel von ÄNDERUNG PRÜFEN für die Änderungen des Laufs an
  ENDE LINKS und ENDE RECHTS. Jeder Schreibvorgang des Laufs öffnet die
  Schreibfreigabe für sich und schließt sie am Ende wieder. Eine Änderung auf den Reitern der
  Programmierung öffnet auch während eines Laufs ÄNDERUNG PRÜFEN. Außerhalb
  eines Laufs schreibt die Schnittstelle nichts und sagt `Schreiben vor dem Senden gesperrt. Halte die Taste erneut 2s.`
- Ein Wert außerhalb des Bereichs wird abgelehnt, nicht begrenzt: nichts
  wird geändert, nichts gesendet, und die Freigabe bleibt zu.
- Jeder Schreibvorgang eines Laufs ist ein Schreiben wie n WERTE SCHREIBEN:
  das zweite Lesen, der Vermerk auf der Karte, dann die Register der
  D-Serie im Abstand von 20ms, das Speichern (0x70 = 0xFFFF), 100ms, der
  Neustart (0x46 = 1), 1000ms und das Zurücklesen der 21 Register; oder
  jede klassische Zelle mit ihrem Ausgleich in 0x1C, dann das Zurücklesen
  der Zellen 0x00 bis 0x23. Ein Lauf zählt ein Schreiben als erledigt,
  wenn sein Zurücklesen beide Werte hält. Ein Schreiben, dessen
  Zurücklesen abweicht, lässt den Schritt des Laufs scheitern; die Werte,
  die das Servo hält, liest der Lauf aus diesem Zurücklesen.
- Die Backup-Datei: das erste Schreiben des Laufs, das einen Schritt
  sendet, speichert das Backup der Sitzung unter dem nächsten
  vorgeschlagenen Namen, HITEC001 bis HITEC999, bevor etwas ans Servo
  geht. Die Datei hält das Servo, wie der Lauf es vorfand. Eine spätere
  Sitzung desselben Laufs, nach VERLASSEN und VERBINDEN, speichert keine
  Datei: ihr eigenes Backup hält die früheren Schreibvorgänge des Laufs.
  Ohne Karte liegt das Backup nur im RAM, und VERLASSEN beendet es.
- ZURÜCKSPIELEN nach einem Lauf, der nicht bestand, bringt beide Enden zurück: mit Label der
  Eintrag `Werte vor dem Endlagenlauf.`, ohne Label die Werte, die in einer Liste gewählt werden
  ([Servo: Die Werte vor einem fehlgeschlagenen Lauf](Servo-de.md#die-werte-vor-einem-fehlgeschlagenen-lauf)).
  Die Backup-Datei des Laufs, unter DATEIEN geladen ([Laden einer Backup-Datei](#laden-einer-backup-datei))
  und mit n WERTE SCHREIBEN geschrieben, bringt jede Adresse zurück, die ein Schreiben sendet. ZURÜCKSPIELEN des
  Sitzungsbackups stellt die Werte vom Beginn dieser Sitzung wieder her;
  in einer späteren Sitzung desselben Laufs enthalten sie bereits frühere
  Änderungen des Laufs. An einem Servo der D-Serie fragt seine Seite nach
  dem Exemplar ([Zurückspielen des Backups der
  Sitzung](#zurückspielen-des-backups-der-sitzung)).

![Die Liste der Einträge in ZURÜCKSPIELEN](img/de/servo-hitec-records.png)
![Ein gewählter Eintrag, vor dem Halten](img/de/servo-hitec-record.png)

- Das Ende des Laufs schließt die Schreibfreigabe, verwirft
  den Entwurf und setzt Programmierspannung und -strom auf die Werte der
  Einstellungen zurück.
- Welche Hornstellung ein Ende der D-Serie an einem CCW-Servo ergibt und
  welche klassische Zelle an einem CCW-Servo welche Seite begrenzt, ist
  nicht gemessen; die Wegeinheiten folgen dem Registermodell
  (`protocols/hitec`).

## Bekannte Grenzen

- Klassische Schreibvorgänge über den IOmcu sind an einem Servo gelaufen,
  einem HS-7955TG (Prüfstand, 25.10.2026): Zelle 0x02 und der Ausgleich
  0x1C, über einen Aus- und Einschaltvorgang erhalten. Jede andere Zelle,
  die Zellen 0x1D bis 0x23, die ein Schreiben ohne Ausgleich sendet, und der
  Datenspeicherbefehl 0x64 sind nicht gemessen; die Programmierung sendet
  kein 0x64.
- Das Schreibverhalten der D-Serie ist an 1 D485HW durch Mitschnitte des
  HFP-30 gemessen. Der IOmcu hat außerdem das ID-Register 0x32 und die
  Smart-Sensor-Register 0x6C und 0x44 eines D485HW geschrieben und erneut
  ausgelesen. Diese einzelnen Schreibvorgänge bestätigen keine vollständigen
  Schreibpläne oder Programmiersitzungen auf Hardware; diese sind im
  Host-Modell getestet. Ob ein Stromausfall beim Speichern den Flash des
  Servos unbeschädigt lässt, ist nicht gemessen. Geschriebene, noch nicht
  gespeicherte Werte gehen beim nächsten Ausschalten verloren. VERBINDEN
  schaltet die Versorgung der D-Serie aus und ein, wenn ein PD mini oder
  die feste 5V-Versorgung des Carriers verfügbar ist. Eine externe
  Versorgung bleibt unverändert.
- Die Regeln von ÄNDERUNG PRÜFEN vergleichen mit dem letzten vollständigen
  Lesen, nicht mit dem Backup der Sitzung.
- Das Backup der Sitzung liegt im Arbeitsspeicher des Panels: VERLASSEN,
  VERBINDEN, eine verlorene Verbindung und ein Neustart des Panels beenden
  es. Nach einer verlorenen Verbindung ist das Backup der neuen Sitzung das
  Servo, wie sie es dann vorfindet, mit den Werten des unterbrochenen
  Schreibens; der Vermerk des Schreibens und die Backup-Datei der alten
  Sitzung halten die Werte davor.
- Der Prüfstand kann zwei Servos der D-Serie eines Modells mit derselben
  ID 0x32 nicht unterscheiden, ebenso wenig zwei klassische Servos ohne
  Seriennummer; ZURÜCKSPIELEN des Sitzungsbackups fragt nach der
  Bestätigung, dass das Servo am Port das ist, von dem das Backup stammt.
  Ob sich ein anderes Register der D-Serie als 0x32 zwischen zwei
  Exemplaren eines Modells unterscheidet, ist nicht gemessen.
- Eine außerhalb des Panels geschriebene oder bearbeitete Servodatei wird
  nicht geladen.
- Der Vermerk wird nur beim Start des Panels von der Karte gelesen.
  Später eingelegte Karten werden nicht nach einem Vermerk durchsucht.
  Ohne eingebundene Karte bleibt der Vermerk im Arbeitsspeicher und geht
  bei einem Neustart des Panels verloren. Scheitert das Löschen des
  Vermerks auf der Karte, bleibt er dort erhalten. Beim nächsten Start
  meldet das Panel diesen Schreibvorgang als unterbrochen.
- SERVO BEWEGEN bewegt nur Servos der D-Serie, nur mit CW und nur mit
  einem PD mini. MITTE und Endlagen klassischer Servos werden als Zahlen
  geändert; das Servo fährt nicht dorthin.
- WERKSEINSTELLUNG wird für die D-Serie nicht angeboten; bei einem
  klassischen Servo ist sie die Kopie der Zellen 0x30 bis 0x53 durch das
  HPP-21 Plus, nur im Host-Modell getestet.
- POWER beim Einstieg der D-Serie schaltet eine steuerbare Versorgung
  auch bei einer Auszeit von 0ms aus und wieder ein. Mit einem PD mini oder
  der festen 5V-Versorgung des Carriers startet das Servo daher bei jedem
  VERBINDEN neu.
- Ein klassisches Lesen braucht 2 Frames der Anzeige je Zelle; bei 33ms je
  Frame dauern 100 Zellen im Host-Modell 6,6s.
