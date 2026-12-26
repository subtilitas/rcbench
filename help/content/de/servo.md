---
screen: SERVO
title: Servo
order: 20
---

# Servo

SERVO steuert ein Servo, misst seinen Strom an der Servoschiene, testet es bei mehreren Versorgungsspannungen und sucht die Weggrenzen im eingebauten Zustand. Öffne die Seite über SERVO im [Menü](overview.md). Sie beginnt auf ihrem Hub.

## Der Hub

![Der SERVO-Hub](view:servo-hub)

Der Hub enthält zehn Kacheln, oben über die ganze Breite MODELL und darunter neun. Jede öffnet eine eigene Seite:

| Kachel | Seite |
|---|---|
| MODELL | die Modelle auf der Karte, jedes mit Servos, Ports und Ausschlägen ([Modelle](plane.md)) |
| LIVE | Hornwinkel, Zifferblatt und darunter SOLL-PULSBREITE, GEMESSEN und STROM |
| SWEEP | Zifferblatt mit SWEEP; seine Liste stellt KURVE, TEMPO, BEREICH und Haltezeit ein ([Servo-Optionen](servo-settings.md)) |
| TEST | AUTOMATISCHER TEST mit Zusammenfassung, letztem Ergebnis und Datei; SUPPLY-Grenzen als Anzeige; die Grafik der Versorgung und die Laufanzeige darunter; die Karte BEREIT und 2s HALTEN: ARM + START |
| LIMIT RUN | die Enden, die der letzte Lauf fand, seine Zustandszeilen, die Karte BEREIT und 2s HALTEN: ARM + START |
| RUDER | Ausschlag in ° und mm, LÄNGE, 1000us, ZENTRIEREN, 2000us, NULLPUNKT und MAX LÖSCHEN ([Ruderausschlag](servo-rudder.md)) |
| RUDER AUTO | das Feld AUTO; es programmiert KST-, Chaservo- oder Hitec-Endpunkte auf den vorgegebenen Ausschlag |
| KST, HITEC | die Programmierung dieses Herstellers über der linken Karte ([Servoprogrammierung](servo-programmer.md)) |
| SERVO MODUL | die 9 Kanäle, die Schiene und die Ports des Servo Moduls über Bluetooth LE (Low Energy) ([SERVO MODUL](#servo-modul)) |

KST und HITEC sind grau, solange dem IOmcu die Fähigkeit fehlt oder eine andere Sitzung den Port hält. Ein Tipp nennt den Grund. Die Fußleiste des Hubs zeigt SERVO mit der Portzeile und OPTIONEN. OPTIONEN öffnet das Servoprofil, das jede Funktion nutzt ([Servo-Optionen](servo-settings.md)). Der Hub steuert nichts an: Der Prüfstand ist dort SAFE.

Home führt von einer Funktionsseite zum Hub und vom Hub zum Menü. Das Verlassen einer Funktionsseite schaltet den Prüfstand auf SAFE. PROG 5V auf dem Carrier bleibt von einer SERVO-Seite zur nächsten an und geht aus, wenn SERVO verlassen wird; auf dem Hub zeigt die Fußleiste dann `PROG 5V EIN 5.02V 0.120A` in der Warnfarbe, ohne Messwert `--V --A`.

LIVE, SWEEP und RUDER zeigen rechts die Taste PORT und die Zeilen von BEREIT, darunter die Bedienelemente. TEST, LIMIT RUN, RUDER AUTO, KST und HITEC zeigen die Taste PORT und die Karte BEREIT. Die Fußleiste enthält den Namen der Funktion mit der Portzeile, ARM (2s HALTEN: ARM + START auf TEST, LIMIT RUN und RUDER AUTO, WERTE SCHREIBEN der Sitzung auf KST und HITEC) und OPTIONEN für die Liste der Seite; die von LIVE ist das Servoprofil. Jedes Bedienelement ist mindestens 48px (7,2mm) hoch. Der Drehknopf bewegt das Horn nur auf LIVE, SWEEP, RUDER und RUDER AUTO.

## In Ruhe

![SERVO bei SAFE](view:servo)

Bei SAFE erscheint das Horn gedimmt, und die linke LIVE-Karte zeigt `ZUERST ARM`. Das Zifferblatt nimmt keine Positionsbefehle an. Der IOmcu schreibt auf jeden Servo-PWM-Pin (Pulsweitenmodulation) eine Pulslänge von null.

Die Messwerte von LIVE, am Fuß der linken Karte:

| Anzeige | Inhalt |
|---|---|
| SOLL-PULSBREITE | von der Seite vorgegebene Pulsbreite in us |
| GEMESSEN | Winkel der gewählten Quelle AS5600 oder IMU, -180,0 bis +179,9°. Der AS5600 muss eingeschaltet sein und seinen Magneten erkennen. Ohne Messwert steht `---`. |
| STROM | Servoschienenstrom des aktiven Messgeräts in Hundertstel Ampere |

Die rechte Karte von LIVE, von oben:

| Zeile | Inhalt |
|---|---|
| Taste PORT | Angesteuerter Ausgang, der Platz zuerst: `J2-1 SERVO PWM`, `J1-1 PROG-PORT`, an einem Modul `GPIO 2 SERVO PWM`, `GPIO 13 PROG-PORT 1`, oder eine Warnung. Ein Tipp öffnet die Liste, in der er gewählt wird ([die Taste PORT](servo-settings.md#die-taste-port)). |
| BEREIT | Eine Zeile je Prüfung: PORT, NULLPUNKT, VERSORGUNG und ARM; SWEEP hat keinen NULLPUNKT, RUDER zeigt dazu WINKEL. NULLPUNKT ist der Nullpunkt, von dem GEMESSEN misst: ein Tippen mit Messwert übernimmt den Zählerstand des AS5600 als SENSOR-MITTE, bei WINKELQUELLE IMU den NULLPUNKT der IMU, bei ARMED oder SAFE. |
| SET V, SET A | Sollwerte des PD mini; ein Tipp öffnet das Tastenfeld von SUPPLY. Am Programmierport des Carriers `PROG 5V`, `5V FEST`. |
| Grafik | Volt, Ampere und Watt dessen, was das Servo speist, über die letzten 9.0s, rechts von SET A, unter einer Legende wie `5.02V  0.120A  0.60W`. |
| TEMPO | Maximale Bewegungsgeschwindigkeit des Ausgangs; 100% gibt Befehle unverändert weiter. TEMPO und sein Wert stehen links vom Regler. |
| Typzeile | Aktiver Servotyp, Pulsrate und Pulsbereich, etwa `STANDARD PWM  50Hz  1000-2000`. Ein Tippen öffnet das [Servoprofil](servo-settings.md) bei TYP, nur bei SAFE. |
| ZENTRIEREN, FREIGEBEN | SWEEP zeigt SWEEP und FREIGEBEN. |
| Schienenzeile | Messgerät dessen, was das Servo speist, links, Volt und Ampere rechts, etwa `6.00V  0.120A`. |

Das Zeichen einer Zeile von BEREIT ist ihr Zustand ([Die Zeichen von BEREIT](#die-zeichen-von-bereit)). Ein Tipp behebt die Zeile, wo das geht, oder nennt sie im Alarmband.

| Zeile | Zeigt |
|---|---|
| PORT | die Portzeile. Auf einem Programmierport mit PORT-PWM aus gelb: ARM schaltet PORT-PWM ein |
| VERSORGUNG | was das Servo speist: PROG 5V am Programmierport des Carriers, PD MINI, wo ein PD mini antwortet, VERSORGUNG, wo keiner antwortet. `ARM SCHALTET EIN` bei SAFE und aus; `EIN` oder `EIN 6.00V` in Rot, solange es das Servo speist; `FREMD GESPEIST`, wenn die Schiene bei PD mini aus 3,0V oder mehr hat; `EXTERN`, wenn kein PD mini antwortet; `TIPPEN: HV-WARNUNG` über 6,0V |
| WINKEL, RUDER | die Winkelquelle; `KEIN WINKEL: PRÜFE KABEL ODER VERBINDUNG` öffnet beim Tippen ihre Optionen |
| NULLPUNKT, RUDER | `GESETZT`; `SETZE DEN NULLPUNKT MIT DEM RUDER IN NEUTRALLAGE` setzt beim Tippen den Nullpunkt |
| ARM | `2s HALTEN`, `ARM ANGEFRAGT`, solange die Schritte von ARM laufen, `ARMED` in Rot; rot mit Grund, solange eine Programmierung oder ein Lauf ARM sperrt |

## ARMED

![SERVO bei ARMED SERVO](view:servo-armed)

1. Halte ARM 2s. Auf LIVE, SWEEP und RUDER schaltet das Halten zuerst ein, was aus ist: PORT-PWM auf einem Programmierport, dann PROG 5V oder den Ausgang des PD mini. Es wartet bis zu 1000ms auf ihre Rückmeldung, dann bis zu 500ms auf ARMED. Das Band zeigt danach ARMED SERVO, die Taste heißt DISARM.
2. Ziehe auf LIVE an einer beliebigen Stelle des Bogens, um eine Position vorzugeben. Der kräftige Arm zeigt die gemessene, der blasse die vorgegebene Position.
3. Beim Loslassen bleibt die Position aktiv. Die Seite wiederholt den letzten Befehl; das Servo hält seine Stellung.
4. Tippe auf DISARM, drücke STOP oder verlasse die Seite, um auf SAFE zu schalten. Auf LIVE, SWEEP und RUDER schalten DISARM und STOP auch PROG 5V und den Ausgang des PD mini aus. Ein Verlassen schaltet den PD mini aus; PROG 5V bleibt zwischen den SERVO-Seiten an.

Solange die Schritte von ARM laufen, zeigt die Taste den Schritt in Gelb, etwa `START, SCHRITT 3 VON 5: RÜCKMELDUNG`. Ein Druck darauf beendet sie mit allen Ausgängen aus. Ein Schritt, der scheitert, schaltet alle Ausgänge aus und nennt sich im Band, etwa `PROG 5V FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`.

ARM schaltet den PD mini nie über 6,0V ein: die Zeile VERSORGUNG zeigt dann `TIPPEN: HV-WARNUNG` in Rot, und ein Tipp öffnet NUR HV-SERVOS. ARM lässt den PD mini auch aus, wenn ein INA3221 die Schiene bei PD mini aus mit 3,0V oder mehr misst. Ohne INA3221-Fenster auf der Schiene misst sie nichts, und ARM schaltet den PD mini ein.

ARMED SERVO steuert Servoausgänge und einen pulsenden PROG-PORT an. Gasausgänge erhalten keinen Puls.

| Bedienelement | SAFE | ARMED |
|---|---|---|
| Zifferblatt | gesperrt | gibt die Position unter dem Finger vor |
| Drehknopf | gesperrt; Drehungen werden verworfen | bewegt das Horn ausgehend vom Sollwert |
| ZENTRIEREN | gesperrt und gedimmt | gibt PULS MITTE plus TRIMMUNG vor |
| SWEEP, PAUSE, PAUSIERT | gesperrt und gedimmt | startet, pausiert und setzt den Sweep fort |
| FREIGEBEN | sendet die Freigabe | stellt Ruder auf ihre Ruheposition: 1500us bei STANDARD PWM, 760us bei NARROW 760 |
| TEMPO | einstellbar | einstellbar; gehaltene Position wird mit neuer Rate erneut gesendet |
| 2s HALTEN: ARM + START auf TEST | schaltet ARMED und startet nach dem Halten den automatischen Test | startet nach dem Halten den automatischen Test |

Beim Schalten auf ARMED wird die Mitte zwischen den Kanalendpunkten ohne TRIMMUNG vorgegeben. Das erste Ziehen oder Drehen beginnt dort. SWEEP bleibt grau, wenn kein Ruder zugeordnet ist, die Verbindung fehlt oder der IOmcu älter als 0.10.0 ist.

## Das Messgerät der Servoschiene

Die Schienenzeile auf LIVE, SWEEP und RUDER und die Zeile über der Grafik auf den anderen Funktionsseiten nennen das Messgerät der Servoschiene:

| Name | Messgerät |
|---|---|
| `INA 0x41 CH2` | INA3221-Kanal, der unter SETUP > SENSORS das Testerziel überwacht, hier CH2 an 0x41. Angezeigt werden Mittelwerte von Strom und Spannung des letzten Fensters von 50ms, mit 20 Punkten pro Sekunde. |
| `PD MINI` | letzter PD-mini-Messwert oder Netzteilmodell des Panels |

![Der INA3221 als Messgerät der Schiene](view:servo-ina)
![Ein übersteuertes Fenster, in der Warnfarbe](view:servo-clipped)

Der INA3221 wird nach 1000ms erfüllter Voraussetzungen zum Messgerät: Ein bestückter Kanal überwacht das Testerziel, der IOmcu ist mindestens Version 0.16.0, und Fenster mit Strommesswerten treffen ein. Vor IOmcu 0.22.0 wird CH1 des gewählten Bausteins verwendet. Erreicht ein Messwert die Bereichsgrenze, etwa 1,638A bei 0,1Ω Shunt, erscheint das Fenster in der Warnfarbe. Sein Mittelwert ist dann nur eine Grenze, kein verlässlicher Messwert.

![Das Netzteilmodell des Panels als Messgerät, mit der Marke SIMULIERT](view:servo-model)

Ist der PD mini unter SUPPLY > PD MINI deaktiviert, wird das Netzteilmodell des Panels verwendet. Die Grafik zeigt SIMULIERT, und auf der Schienenzeile folgt SIMULIERT auf den Namen; die Werte sind berechnet.

Fehlende Messwerte erscheinen als `---` bei STROM auf LIVE, als `--` in der Messzeile und als Lücke in der Grafik.

## Das Netzteil auf SERVO

LIVE, SWEEP und RUDER haben die Zeile VERSORGUNG und die SET-Zeile: ARM schaltet die Versorgung ein, DISARM schaltet sie aus. TEST, LIMIT RUN und RUDER AUTO schalten sie über ihr Halten und ihren Lauf. Auf KST und HITEC schaltet VERBINDEN der Sitzung sie ein, und ein Tippen auf die Zeile der Versorgung schaltet sie aus, solange sie EIN zeigt. Kein SERVO-Bildschirm hat AUSGANG EIN: es liegt auf SUPPLY.

- Ein Tipp auf SET V oder SET A öffnet das Tastenfeld von SUPPLY über der linken Karte, in den AUSGANGSGRENZEN von SUPPLY. OK setzt den Wert auf SUPPLY: ein Sollwert auf beiden Bildschirmen.
- Ein bei eingeschaltetem Ausgang eingegebener Wert wartet auf die Rückfrage von SUPPLY, wo OPTIONEN > TASTENFELD unter RÜCKFRAGE IM BETRIEB sie verlangt, bei ARMED wie bei SAFE. Eine Spannung über 6.0V wartet auf NUR HV-SERVOS.
- Solange ein Programmierport den PD mini hält, sind SET V und SET A blass, und ein Tipp nennt den Grund im Alarmband.
- Die Strombegrenzung, SET A von SUPPLY, steht auf der Karte BEREIT von TEST, LIMIT RUN und RUDER AUTO: ein Tippen auf PD MINI öffnet ihr Tastenfeld über der linken Karte ([Die Strombegrenzung](#die-strombegrenzung)).
- Beim Verlassen schaltet SERVO einen von hier eingeschalteten Ausgang aus.
- Lässt VERLASSEN einer Programmiersitzung den Ausgang eingeschaltet, fragt SERVO nach Wiederherstellung der vorherigen Sollwerte ([Servoprogrammierung](servo-programmer.md)). Bei PORT FREIGEBEN, STOP, Fehler, Verbindungsverlust oder Neustart entfällt die Frage. Die Sitzungswerte bleiben bis zum nächsten AUS.

Auf dem [rbmod-Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de) haben die Programmierports eine eigene 5V-Schiene an GPIO 21. Kein SERVO-Bildschirm zeigt das Feld PROG 5V; SUPPLY zeigt es. Auf LIVE, SWEEP und RUDER zeigt die Zeile VERSORGUNG PROG 5V, und ARM schaltet sie ein, auf LIMIT RUN und RUDER AUTO das Halten. Die SET-Zeile zeigt dann `PROG 5V`, `5V FEST` und nimmt kein Tippen an; Grafik und Schienenzeile zeigen den INA3221-Kanal, der die 5V überwacht, etwa `INA PROG 5V` in der Zeile. Ohne Messwert dieses Kanals zeigt die Zeile `PROG 5V KEIN MESSWERT` und `--V  --A`, nie die Werte des PD mini. Auf KST und HITEC zeigt die Zeile der Versorgung EIN, solange die 5V an sind; ein Tippen schaltet sie aus.

Solange ein Programmierport die 5V hält, schaltet das Tippen nichts, und das Band nennt die Sperre. Beim Verlassen von SERVO schaltet eine von ARM, vom Halten oder von VERBINDEN aktivierte Schiene aus, auch nach einer Sitzung, die sie aus- und eingeschaltet hat. Solange eine Sitzung den Port belegt, schaltet sie mit der Portfreigabe aus.

Bei eingeschaltetem PROG 5V bedeuten zwei Fenster unter 3000mV einen Ausfall der 5V-Schiene. Ein möglicher Grund ist Rückspeisung eines bremsenden Servos, durch die M7 wegen Überspannung abschaltet. Der Prüfstand geht auf SAFE, alle Ausgänge schalten aus. Das Band zeigt `PROG 5V brach ein (INA3221 0x40 CH3: 0.12V), alles aus. Prüfe Servo und Kabel.` ARM, das Halten oder PROG 5V EIN auf SUPPLY schaltet sie erneut ein. Ohne überwachenden INA3221-Kanal oder während eine Servoprogrammierung einen Port belegt, ist diese Überwachung inaktiv.

### Die Zeichen von BEREIT

Jede Karte BEREIT und die Karte einer [Serie von MODELL](plane.md) zeigen den Zustand einer Zeile als Zeichen. Eine Karte mit einem roten Kreuz nimmt kein START an, eine ohne nimmt es an. Eine Serie von MODELL wartet auch ohne Kreuz: auf den Punkt von NUR EIN SERVO und auf ANNEHMEN am Servo Modul(9x).

| Zeichen | Zustand |
|---|---|
| grüner Haken | erfüllt |
| rotes Kreuz | fehlt: sperrt START, ARM oder VERBINDEN. Ein Ausgang, der an ist, sagt es: `EIN: UNTER 4.8V` |
| grüner Pfeil | START, ARM oder VERBINDEN erledigt es selbst |
| gelber Blitz | ein Ausgang ist über diese Zeile an |
| grauer Strich | nicht nötig: wartet auf PORT, oder der Teil ist aus |
| gelbes Dreieck | sieh nach; es sperrt nichts. Eine Schiene mit `KEIN MESSWERT` kann an sein |

Die erste Zeile zeigt BEREIT, LÄUFT, ARMED oder was fehlt: `1 FEHLT: MESSGERÄT ANTIPPEN` nennt die Zeile, deren Tippen es beheben kann, `2 FEHLEN: PORT ANTIPPEN` die erste von zweien. Bei `1 FEHLT: ARM`, ohne ANTIPPEN, behebt es kein Tippen; ein Tippen auf die Zeile nennt den Grund im Alarmband.

### Die Strombegrenzung

Der automatische Test, der Endlagenlauf und RUDER AUTO laufen mit SET A von SUPPLY, wo ein PD mini das Servo speist. Die Zeile PD MINI der Karte BEREIT zeigt sie nach der Spannung: `EIN 2.00A` auf TEST, `EIN 5.0V 2.00A` auf LIMIT RUN und RUDER AUTO, `EIN BEI START 2.00A`, solange das Halten oder die Stufen den Ausgang einschalten. Die Listen von LIMIT RUN und RUDER AUTO führen sie als STROM, `SET A 2.00A`.

- Ein Tippen auf die Zeile, wenn sie nicht rot ist, oder auf STROM öffnet das Tastenfeld von SUPPLY: STROMBEGRENZUNG in A innerhalb der Grenzen und AUSGANGSGRENZEN von SUPPLY. OK setzt SET A; SET V bleibt.
- Bei eingeschaltetem Ausgang kommt zuerst die Frage von SUPPLY, wie auf SUPPLY: `AUSGANG IST EINGESCHALTET`, ÜBERNEHMEN oder ABBRECHEN.
- Kein Tastenfeld, solange ein Lauf oder seine Startschritte laufen oder ein Programmierport das Netzteil belegt.
- Ohne PD mini begrenzt die eigene Versorgung des Servos den Strom: STROM zeigt `--`, gesperrt, und keine Zeile zeigt einen Strom. Der Programmierstrom der KST- und HITEC-Seite gilt nur für deren Sitzungen.

![LIVE auf dem Carrier: ARM schaltet PORT-PWM und PROG 5V ein](view:servo-rbmod)

![NUR HV-SERVOS](view:servo-hv)

Standardservos sind für 4,8 bis 6,0V ausgelegt. Eine Erhöhung von höchstens 6,0V auf über 6,0V öffnet NUR HV-SERVOS. Halte 2s HALTEN ZUM ÜBERNEHMEN, um die Spannung anzuwenden; ABBRECHEN verwirft sie. AUSGANG EIN bei einem Sollwert über 6,0V öffnet dieselbe Warnung, ebenso ein Tipp auf die rote Zeile VERSORGUNG von LIVE.

## SWEEP und PAUSE

SWEEP folgt der KURVE in den OPTIONEN der Seite SWEEP: Rechteck, Sinus oder Dreieck. TEMPO reicht von 0,05 bis 5Hz, BEREICH von 10 bis 100% des Wegs. Der IOmcu taktet die Kurve unabhängig von der Verbindung. Während der Bewegung heißt die Taste PAUSE. Ein Tipp hält die aktuelle Position; die Taste heißt dann PAUSIERT. Tippe erneut, um dort fortzufahren.

![Ein angehaltener Sweep](view:servo-paused)

![TEMPO BEGRENZT DEN SWEEP](view:servo-sweep)

`TEMPO BEGRENZT DEN SWEEP` ersetzt die TEMPO-Beschriftung in der Warnfarbe, wenn TEMPO die schnellste geforderte Kurvenänderung begrenzt. Die Bewegung folgt dann Rampen. Erhöhe TEMPO oder senke TEMPO beziehungsweise BEREICH unter OPTIONEN > SWEEP. Mit den Vorgaben Sinus, 0,5Hz, BEREICH 80% und WEG 90° je Richtung verschwindet die Warnung bei TEMPO 63%.

Berühren des Zifferblatts, ZENTRIEREN, FREIGEBEN, STOP, SAFE oder Verlassen der Seite beendet den Sweep.

## Der automatische Test

Halte 2s HALTEN: ARM + START in der Fußleiste von TEST 2s, um die gewählten Spannungsstufen auszuführen. Bei SAFE schaltet das Halten PORT-PWM ein, wo der Port es braucht, schaltet ARMED und startet den Lauf; die Stufen des Laufs schalten den PD mini bei der Spannung jeder Stufe ein. Jedes Ende eines Laufs, BESTANDEN eingeschlossen, schaltet den Prüfstand auf SAFE. Jede Stufe misst den Strom in Ruhe, Bewegung und Halten sowie die Stellzeit. Der Brown-out-Lauf sucht die Spannung, bei der die Bewegung aussetzt.

Die Karte BEREIT an der Stelle des Ausgangsfelds nennt, was das Halten braucht: PORT, MESSGERÄT, WINKEL, PD MINI, STUFEN, BEREICH und ARM, zuletzt LOG. LOG zeigt die Testaufzeichnungen, `EIN` oder `AUS`; ein Tippen schaltet und speichert sie und wird abgelehnt, solange ein Lauf oder seine Startschritte laufen. Ein Tippen auf BEREICH öffnet die Liste des Tests bei ihrer Zeile Bereich. WINKEL nennt die Winkelquelle, die der Test liest, `AS5600 AUS` oder `IMU X+ KEIN MESSWERT`, wenn er keine liest; die Zeile verweigert nichts, und ein Tippen darauf öffnet die [Liste WINKELQUELLE](servo-rudder.md#die-winkelquelle). Eine rote Zeile macht das Halten grau ([Die Zeichen von BEREIT](#die-zeichen-von-bereit)). Ein Tipp auf das graue Halten nennt die erste rote Zeile im Alarmband, etwa `STUFEN: KEINE STUFE GEWÄHLT`. Rote Gründe sind unter anderem `NETZTEIL ANTWORTET NICHT`, `BEREICH ZU KLEIN`, `STUFE AUSSERHALB DER GRENZEN`, `BERICHT WIRD NOCH GESCHRIEBEN` und `SCHIENE UNTER SPANNUNG BEI PD MINI AUS: FREMD GESPEIST`: Der INA3221 misst 3.0V oder mehr auf der Schiene bei ausgeschaltetem PD mini. Carrier-Programmierports haben feste 5V; Netzteilstufen erreichen sie nicht: `PROG-PORTS LAUFEN MIT FESTEN 5V: KEINE STUFEN`. Der Prüfstand hat 500ms, um ARMED zu melden; danach scheitert die Folge als `ARM: ...`, alle Ausgänge aus.

PD MINI zeigt den Ausgang und SET A von SUPPLY, die Strombegrenzung jeder Stufe: `EIN 2.00A`, `EIN BEI START 2.00A`, solange die Stufen ihn einschalten. Ein Tippen darauf öffnet das Tastenfeld von SET A ([Die Strombegrenzung](#die-strombegrenzung)). MESSGERÄT nennt das Messgerät des Laufs; zeigt es PD MINI, öffnet ein Tippen [Sensoren](setup-sensors.md) am INA3221, der das Ziel überwacht, und der Home-Tag führt zurück zu TEST.

![TEST mit seiner Laufkarte](view:servo-test)

Die Zusammenfassung nennt Stufen und Dauer, etwa `4.8V, 6.0V, BROWN-OUT, JE 60s`. Darunter folgen Status, letztes Ergebnis und Dateien, etwa `ZULETZT: BESTANDEN ATEST004.CSV + .TXT`. Bei Abbruch steht dort stattdessen der Grund, etwa `ZULETZT: ABGEBROCHEN - Verbindung verloren`.

![Ein Testlauf](view:servo-run)

Beim Laufstart bleibt TEST sichtbar; die Statuszeile nennt die aktuelle Stufe. Ein Feld unter der Karte zeigt Stufe und Phase. Neben seinem TEST BEENDEN steht das Messgerät: `PD mini`, ein INA-Kanal wie `INA 0x41 CH2` oder `SIMULATION`.

TEST BEENDEN, STOP, SAFE, Verbindungsverlust, Verlassen der Seite, Berühren des Zifferblatts, ZENTRIEREN, SWEEP, FREIGEBEN, Tippen auf einen Sollwert oder Ändern der Servo-Optionen beendet den Lauf vorzeitig. Dabei schaltet der Ausgang aus und das Servo wird freigegeben. Ein INA3221-Lauf endet außerdem beim Wechsel des Messgeräts oder nach 200ms ohne Fenster mit Strom und Spannung (4 Fenster zu 50ms): `0.2s kein INA3221-Fenster`. Diese Fenster versorgen die Schutzfunktion Blockierschwelle; bei dieser Lücke kann der Lauf nicht fortgesetzt werden.

Wird der AS5600 von Beginn an genutzt, toleriert der Lauf einmal innerhalb von 10s einen Ausfall bis 300ms. Hohe Motor- oder ESC-Ströme sowie das Einstecken eines Bausteins können den Sensorbus stören. Während der Lücke werden keine Winkel bewertet. Der Bericht nennt sie, etwa `AS5600-Aussetzer: 1, längster 120ms. ...`; die CSV-Spalte `angle gap (ms)` enthält die Dauer.

Ein längerer Ausfall beendet den Lauf mit `AS5600 antwortet nicht`, ein zweiter innerhalb von 10s mit `AS5600 2x in 10s ausgefallen`. Beide Fehler schalten den Ausgang aus und den Prüfstand auf SAFE. Bei WINKELQUELLE IMU lauten die entsprechenden Gründe `IMU antwortet nicht` und `IMU 2x in 10s ausgefallen`, bei WINKELQUELLE NODE `NODE antwortet nicht` und `NODE 2x in 10s ausgefallen`.

![Ein Ergebnis](view:servo-result)
![Ein Ergebnis, vom INA3221 gemessen](view:servo-result-ina)

Das Feld zeigt das Ergebnis bis SCHLIESSEN, die Zeile ZULETZT auf der Karte bis zum nächsten Lauf. Enthalten sind BESTANDEN, NICHT BESTANDEN oder ABGEBROCHEN mit Grund, längste Stellzeit, höchster Haltestrom und gespeicherte Dateien. Diese heißen `ATESTnnn.CSV` und bei geschriebenem Bericht `+ .TXT` in `USER/LOGS`. Bei Testaufzeichnungen AUS unter [SETUP](setup.md#sd-card) > SD CARD steht `TESTAUFZEICHNUNGEN AUS`; es wird keine Datei geschrieben. GRAFIK in der Zeile der Datei im Feld öffnet `ATESTnnn.CSV` als Grafik unter [Logs](logs.md); das Home-Feld dort führt hierher zurück.

## Der Endlagenlauf

Der Endlagenlauf sucht mechanische Anschläge an beiden Enden des eingebauten Servowegs. Danach kann er LEFT ANGLE und RIGHT ANGLE im Servo verringern, sodass es vor dem Anschlag stoppt. Die Kachel LIMIT RUN im Hub öffnet seinen Bildschirm; OPTIONEN in der Fußleiste öffnet die [Liste des Laufs](servo-settings.md#die-optionen-des-endlagenlaufs).

![Der Endlagenlauf, bereit](view:servo-limrun-ready)

1. Tippe auf OPTIONEN in der Fußleiste, dann auf MODUS, um NUR SUCHE oder SUCHEN + PROGRAMMIEREN zu wählen.
2. Tippe bei PORT auf PROG-PORT auf SERVO in der Karte BEREIT und wähle KST/CHASERVO, HITEC D-SERIE oder HITEC KLASSISCH, den Programmierer der Sitzungen des Laufs. Die Wahl gehört dem Endlagenlauf und wird gespeichert; RUDER AUTO hat seine eigene. Bei KST/CHASERVO stelle SERVOPULSE auf BEHALTEN oder 1000-2000; die Vorgabe ist BEHALTEN.
3. Tippe auf das Home-Feld, um zu LIMIT RUN zurückzukehren.
4. Mit einem Winkelmodul: halte zuerst ARM auf LIVE, das Ruder noch frei. Das Servo fährt mit seiner eigenen Geschwindigkeit auf PULS MITTE. Klemme das Modul an, sobald das Servo dort steht, und öffne dann LIMIT RUN; das Servo bleibt stehen. Nimm das Modul nach STOP, NICHT BESTANDEN oder einem Fehler vor dem nächsten ARM ab und beginne diesen Schritt von vorn.
5. Halte 2s HALTEN: ARM + START in der Fußleiste. Es stellt ein PD mini auf 5,0V. Bei SAFE schaltet es PORT-PWM ein, dann PROG 5V oder den Ausgang des PD mini, wartet bis zu 1000ms auf deren Rückmeldung EIN, das PD mini auf 5,0V, schaltet ARM, wartet bis zu 500ms auf ARMED und startet den Lauf. Ein Tipp oder kürzeres Halten startet nichts und zeigt `Halte 2s, um Port und Versorgung einzuschalten, ARM und den Endlagenlauf zu starten.` im Alarmband. An einem gekoppelten Servo Modul mit APP MODE ein ist das das einzige Halten. Zeigt die Zeile ARM `2s HIER, 2s AM MODUL`, halte auch 2s auf der Karte des Moduls.
6. Während des Laufs zeigt das Halten LAUF BEENDEN. Die Zustandszeilen zeigen Phase, Seite und Puls. Nach dem letzten Befehl des Laufs ist der Prüfstand wieder SAFE; PROG 5V oder der Ausgang des PD mini ist aus, an einem Servo Modul sein Port und die Schiene. Die Karte sagt, ob das Servo Strom hat: `SERVO OHNE VERSORGUNG`, oder `SERVO HAT NOCH STROM: SEINE VERSORGUNG AUSSCHALTEN`, wo eine Versorgung es speist, die der Prüfstand nicht schaltet. Diese Zeile lesen, bevor eine Hand an die Anlenkung geht. Der nächste Lauf schaltet die Versorgung mit seinem eigenen Halten wieder ein; an einem Servo Modul Schiene und Port zuerst unter SERVO MODUL > VERSORGUNG einschalten.

Die linke Karte zeigt den Modus, dann Ausgang und Messgerät: `AUSGANG GPIO 13 PROG-PORT 1, STROM INA3221 0x41 CH2` oder `AUSGANG GPIO 2 SERVO PWM, STROM INA3221 0x40 CH1`. UNTERES ENDE und OBERES ENDE zeigen die Enden des letzten Laufs in us, oder `FREI`. Die Zustandszeilen darunter nennen den laufenden Schritt, warum das Halten gesperrt ist, und das letzte Ergebnis mit seiner Datei.

Die Karte BEREIT rechts zeigt, was der Start braucht, eine Zeile je Punkt: PORT, SERVO, MESSGERÄT, WINKEL, SCHIENE, BEREICH, PROGRAMMER, die Versorgung (PROG 5V auf dem [rbmod-Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de), PD MINI, wo das PD mini das Servo speist), PORT-PWM und ARM. PROG 5V zeigt `EIN 5.0V`, PD MINI mit SET A von SUPPLY `EIN 5.0V 2.00A`; ein Tippen auf ein PD MINI, das nicht rot ist, öffnet das Tastenfeld von SET A ([Die Strombegrenzung](#die-strombegrenzung)). [Die Zeichen von BEREIT](#die-zeichen-von-bereit) zeigen den Zustand jeder Zeile. Ein Tippen auf PORT öffnet die Port-Auswahl, auf SERVO die drei Programmierer über der linken Spalte, auf BEREICH das [Servoprofil](servo-settings.md) bei PULS MIN, auf WINKEL die [Liste WINKELQUELLE](servo-rudder.md#die-winkelquelle), die nichts verweigert, auf ein rotes MESSGERÄT [Sensoren](setup-sensors.md) am INA3221, auf ein rotes PD MINI mit `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` die Grenzen in der Optionsliste von [SUPPLY](supply.md). Ein Tippen auf eine andere rote Zeile oder auf das graue Halten nennt sie im Alarmband.

Der Lauf verwendet ausschließlich den INA3221-Kanal für das Testerziel. Solange eine dieser Bedingungen gilt, ist ihre Zeile rot, das Halten grau, und die erste Zustandszeile nennt den Grund:

| Zeile | Text | Bedingung |
|---|---|---|
| PROG 5V | `PROG 5V AUS: START SCHALTET ES EIN` | SAFE auf dem rbmod-Carrier mit PORT auf einem Programmierport und PROG 5V aus. Ein Pfeil: das Halten schaltet es ein |
| ARM | `ZUERST ARM` | der Prüfstand ist SAFE. Ein Pfeil: das Halten schaltet ARM |
| PORT | `KEIN SERVO-PWM-PIN`, `PINS NICHT AUSGELESEN` | PORT sind die Ausgänge des Prüfstands, und kein Ausgang ist als SERVO PWM zugeordnet, oder die Zuordnung ist noch nicht ausgelesen |
| PORT | `J1-1 TEILT PWM-SLICE 0 MIT J2-4 (GPIO 1)` | PORT ist J1-1 des rbmod-Carriers, und J2-4 trägt einen PWM-Ausgang. Wähle einen anderen Port, oder löse J2-4 auf OUTPUTS |
| PORT | `PROG-PORT 1 HAT KEINEN PIN: SETZE EINEN AUF OUTPUTS`, `PROG-PORT 1 STEHT NICHT AUF SERVO PWM: SIEHE OUTPUTS` | von Hand verdrahtetes Board: der Port hat keinen Pin oder eine andere Funktion. Stelle es auf OUTPUTS ein |
| MESSGERÄT | `KEIN SERVOSTROMMESSER: RICHTE DEN INA3221 AUF SENSORS EIN` | kein Kanal eines bestückten INA3221 überwacht in SETUP > SENSORS das Ziel des Testers |
| MESSGERÄT | `INA3221 NICHT ERREICHBAR` | keine Verbindung, oder der INA3221 antwortet nicht |
| MESSGERÄT | `NOCH KEIN MESSWERT VOM INA3221: WARTE KURZ` | der INA3221 ist noch nicht das Messgerät |
| MESSGERÄT | `DER INA3221 WIRD FÜR DIESEN PORT EINGESTELLT, HÖCHSTENS 3s` | PORT wechselte auf einen anderen Kanal des INA3221. Gelb, das Halten bleibt grau, bis es vorbei ist |
| SCHIENE | `SERVOVERSORGUNG UNTER 3.0V ODER UNBEKANNT: SCHALTE SIE EIN` | das letzte INA3221-Fenster hat keine Schienenspannung oder weniger als 3,0V: ein ausgeschalteter Ausgang liest 0V. Gelb bei SAFE, wo die Versorgung des Haltens die Schiene speist |
| PROGRAMMER | `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST` | PORT ist PROG-PORT, und eine Sitzung eines Programmers hält den Port; vor PORT-PWM genannt |
| PORT-PWM | `PORT-PWM AUS: DISARM, SCHALTE ES IN OUTPUTS EIN` | PORT ist PROG-PORT mit PORT-PWM aus, der Prüfstand ARMED |
| PORT-PWM | `PORT-PWM AUS: SCHALTE ES IN OUTPUTS EIN` | dasselbe bei SAFE. Gelb: das Halten schaltet es ein |
| PORT-PWM | `PORT-PWM EIN, WARTET AUF SAFE: DISARM, DANN ARM` | PORT ist PROG-PORT mit PORT-PWM ein, und sein Puls ist noch aus. Gelb bei SAFE: die Rückmeldung wartet auf ihn |
| BEREICH | `STELLE PULS MITTE ZWISCHEN PULS MIN UND PULS MAX` | der Pulsbereich enthält PULS MITTE nicht |
| ARM | `BERICHT WIRD NOCH GESCHRIEBEN` | ein Test oder ein Lauf ist im Gang, oder sein Bericht geht noch auf die Karte |
| PD MINI | `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` | ein PD mini speist das Servo, und die Grenzen von SUPPLY lassen 5,0V aus; ein Tippen öffnet die Grenzen in der Optionsliste von SUPPLY |

### Die Versorgung: 5,0V

Endlagenlauf und RUDER AUTO programmieren mit 5,0V. Jede Programmiersitzung eines Laufs fordert 5,0V, KST/Chaservo wie Hitec, mit und ohne PD mini. Die Programmierspannung der KST- und HITEC-Seite gilt für keinen Lauf; die Seiten nutzen sie weiter. Speist ein PD mini das Servo, stellt das Halten es auf 5,0V, bevor etwas einschaltet, und es bleibt nach dem Lauf auf 5,0V eingestellt, sein Ausgang aus, wie der Lauf auch endet. Ein PD mini, das nicht mit 5,0V antwortet, lässt den Start fehlschlagen: `PD MINI FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`, und alle Ausgänge gehen aus.

### Die Suche

Die Suche beginnt in der Mitte und geht zuerst zur unteren Pulsseite, in Schritten von 10us. Jede Position dauert 250ms: 120ms Einschwingen, danach Mittelung der folgenden Fenster. Ein Anschlag gilt als erkannt, wenn der Strom sowohl über dem 1,8-Fachen des freien Stroms als auch mindestens 0,15A darüber liegt. Der gemeldete Endpunkt liegt 25us vor dieser Position. PULS MIN und PULS MAX des Prüfstands bleiben unverändert.

| PORT | Suche |
|---|---|
| SERVO-PWM-Pin | Von PULS MITTE bis PULS MIN und PULS MAX, ohne Servoregister zu lesen oder zu schreiben. |
| PROG-PORT | Zuerst Auslesesitzung, danach von NEUTRAL des Servos bis PULSE LOWER und PULSE UPPER, nie darüber hinaus. |
| PROG-PORT, NUR SUCHE, ein Servo antwortet nicht | Von PULS MITTE bis PULS MIN und PULS MAX; die Karte sagt `SERVOWERTE NICHT AUSGELESEN`. |

Bei PROG-PORT hält die Auslesesitzung PULS MITTE, schaltet auf SAFE, liest mit VERBINDEN aus, gibt den Port mit VERLASSEN zurück und schaltet wieder auf ARMED. Vor dieser Sitzung erfolgt keine Suchbewegung. Bei KST/Chaservo endet der Lauf vor der Suche als NICHT BESTANDEN, wenn:

- bei SUCHEN + PROGRAMMIEREN oder SERVOPULSE 1000-2000 kein KST- oder Chaservo-Servo antwortet (`kein KST/Chaservo ausgelesen`). Für jedes andere Servo gilt NUR SUCHE mit SERVOPULSE BEHALTEN;
- NEUTRAL außerhalb von PULSE LOWER und PULSE UPPER liegt (`NEUTRAL außerhalb LOWER/UPPER`);
- der Servopulsbereich nicht innerhalb von PULS MIN und PULS MAX liegt (`Servopulse außerhalb MIN/MAX`). Der Prüfstand ist wieder SAFE, und die linke Karte nennt beide Bereiche.

Scheitert das erste VERBINDEN aus anderem Grund oder wird das Auslesen nicht abgeschlossen, endet der Lauf als ABGEBROCHEN mit `PROG-PORT-Sitzung gescheitert`.

![Die Pulse des Servos außerhalb von PULS MIN und PULS MAX](view:servo-limrun-range)

Ein KST-Servo verwendet ab Werk PULSE LOWER 900,0us und PULSE UPPER 2100,0us. STANDARD PWM reicht nur von 1000 bis 2000us; mit BEHALTEN wird dieses Servo daher abgelehnt. Wähle SERVOPULSE 1000-2000 oder einen PWM-Typ, der 900 bis 2100us abdeckt.

SERVOPULSE 1000-2000 schreibt während der Auslesesitzung PULSE LOWER 1000,0us und PULSE UPPER 2000,0us und liest sie zurück, bevor die Suche beginnt. NEUTRAL bleibt unverändert. Stimmen beide Werte bereits, entfällt das Schreiben. Bei NUR SUCHE sind dies die einzigen geschriebenen Werte.

### LEFT ANGLE und RIGHT ANGLE programmieren

Für KST/Chaservo benötigt SUCHEN + PROGRAMMIEREN PORT auf PROG-PORT mit aktivem PWM und eine schaltbare Servoversorgung. Bei manueller Verdrahtung ist dies ein PD mini mit eingeschaltetem Ausgang; das Halten stellt es auf 5,0V. Geschriebene Werte gelten erst nach Aus- und Einschalten.

Ohne PD mini sind SUCHEN + PROGRAMMIEREN und SERVOPULSE 1000-2000 gesperrt. Die linke Karte zeigt `NUR DIE SUCHE LÄUFT: PROGRAMMIEREN BRAUCHT EINEN PD MINI`. NUR SUCHE ist bei mindestens 4,8V im letzten INA3221-Fenster möglich. Ist ein PD mini vorhanden, muss sein Ausgang eingeschaltet sein. Ein Port ohne PWM oder eine Schiene unter 4,8V ohne PD mini sperrt auch NUR SUCHE.

Auf dem rbmod-Carrier übernimmt PROG 5V die Portversorgung und die Versorgungszyklen. Bei eingeschalteter Schiene sind SUCHEN + PROGRAMMIEREN und SERVOPULSE verfügbar. Andernfalls zeigt die Zeile PROG 5V bei SAFE `START SCHALTET EIN`: das Halten schaltet es ein. Der PD mini an den Servoschienen wird für diesen Portlauf weder verwendet noch überwacht.

An den normalen Prüfstandsausgängen gilt NUR SUCHE: MODUS ist in der Liste gesperrt mit `Nur an einem PROG-PORT: wähle einen mit PORT`. Jeder KST/Chaservo-Lauf am PROG-PORT, einschließlich NUR SUCHE, liest zuerst das Servo aus. Antwortet keines, geht NUR SUCHE ohne die Werte weiter; ein Lauf, der schreibt, endet mit `kein KST/Chaservo ausgelesen`. Für Hitec gelten die unten beschriebenen Voraussetzungen.

![Kein PD mini: der Lauf schreibt nichts](view:servo-limrun-nopd)

![Der Endlagenlauf beim Programmieren](view:servo-limrun)

Geschrieben wird in Sitzungen der [Servoprogrammierung](servo-programmer.md):

1. Das Servo fährt mit einer Rampe in die Mitte und bleibt dort 1000ms. Die Rampe braucht 1,0s für das Größere von PULS MITTE - PULS MIN und PULS MAX - PULS MITTE, höchstens 500us in 1,0s: 500us bei STANDARD PWM, WIDE und HELI CYCLIC, 350us bei HELI TAIL 760, 100us bei NARROW 760.
2. Der Lauf schaltet den Prüfstand auf SAFE.
3. VERBINDEN liest das Servo aus.
4. Ein Schreibvorgang erfolgt mit allen Grenzprüfungen der Servoprogrammierung.
5. VERLASSEN gibt den Port an PWM zurück.
6. Der Lauf schaltet auf ARMED und sucht dieselbe Seite erneut.

Vor dem ersten Schreiben werden die Servowerte auf der Karte gesichert. Die Berechnung nimmt einen linearen Weg an: Bei PULSE LOWER und PULSE UPPER erreicht das Servo den durch LEFT ANGLE und RIGHT ANGLE festgelegten vollen Weg. Der Weganteil bei Puls p lautet `(p - NEUTRAL) / (PULSE LOWER oder UPPER - NEUTRAL)`. Die Einheit der Winkelregister ist unbekannt; der lineare Zusammenhang wurde nicht gemessen.

Jede Seite mit erkanntem Anschlag erhält normalerweise zwei Schreibvorgänge. v0 ist dabei der ursprüngliche Registerwert:

1. Der Vorhalt: v0 x der Anteil am ersten blockierten Puls x 1,03, aufgerundet. Der Anschlag bleibt erreichbar, nahe an der Pulsgrenze. Der Lauf sucht diese Seite erneut. Ist sie dort frei, endet der Lauf als NICHT BESTANDEN, `kein Anschlag nach dem Vorhalt`.
2. Der Endwert: der Vorhalt x der Anteil am letzten freien Puls dieser Suche, abgerundet.

Beispiel: NEUTRAL 1500,2us, PULSE LOWER 900,0us, v0 150, die erste Suche frei bei 1000us und blockiert bei 990us. Der Vorhalt ist 150 x 0,850 x 1,03 = 132. Bei 132 ist die Suche frei bis 930us; der Endwert ist 132 x 0,950 = 125.

Würde der Vorhalt den Anschlag nahe der Pulsgrenze um weniger als 20us verschieben, schreibt der Lauf sofort den Endwert: v0 mal Weganteil beim letzten freien Puls der ersten Suche. Das erste Schreiben auf der ersten blockierten Seite ermittelt außerdem das zuständige Register.

Zum Schluss werden beide Enden erneut geprüft. Sind beide frei, lautet das Ergebnis BESTANDEN; bei einem verbleibenden Anschlag NICHT BESTANDEN. Höchstens 8 Werte werden geschrieben: zwei Pulsgrenzen, zwei je Seite und zwei zur Registerbestimmung. Werte unter 50 überschreiten eine weiche Grenze; das Halten beim Start erteilt die Zustimmung.

### Hitec-Servos

![Die Auswahl SERVO des Endlagenlaufs](view:servo-limrun-family)

![Die Optionen von LIMIT RUN, SERVO auf HITEC D-SERIE](view:servo-limrun-hitec)

Bei SERVO auf HITEC D-SERIE oder HITEC KLASSISCH verwendet der Lauf die [Hitec-Servoprogrammierung](servo-programmer.md) in dieser Serie, gleich, was SERIE auf der HITEC-Seite zeigt. Mit HITEC D-SERIE zeigt die Liste unter SERVO den Hitec-D-Empfang, die Einstellung der HITEC-Seite. LEFT END und RIGHT END entsprechen bei D-Serie 0xB2 und 0xB0 in Zählschritten relativ zu NEUTRAL 0xC2. Classic-Servos verwenden die rohen Zellen 0x14 und 0x13, bei CCW vertauscht.

Hitec hat keine Pulsregister; SERVOPULSE ist gesperrt. Der Lauf verwendet ein nicht gemessenes Pulsmodell: NEUTRAL 1500,0us, voller Weg bei 850,0us und 2150,0us für D-Serie beziehungsweise 900,0us und 2100,0us für Classic. PULS MIN und PULS MAX müssen diesen Bereich enthalten. Sonst ist BEREICH rot mit `HITEC: STELLE PULS MIN/MAX AUF 850-2150us`. TYP WIDE mit 800 bis 2200us deckt beide ab.

- Bei D-Serie speichert der Schreibvorgang die Werte und startet das Servo innerhalb der Sitzung neu; ein PD mini ist nicht nötig.
- Classic-Servos benötigen bei jeder Sitzung, auch zum Auslesen, einen PD mini oder PROG 5V auf dem rbmod-Carrier: `Klassische Servos brauchen einen schaltbaren PD mini: Richte ihn auf SUPPLY ein.`
- Das Halten von 2s auf ARM + START bestätigt die in ÄNDERUNG PRÜFEN genannten Risiken. Jeder Schreibvorgang öffnet die Schreibfreigabe für sich und schließt sie danach.
- Antwortet beim ersten VERBINDEN kein Servo, endet SUCHEN + PROGRAMMIEREN mit `kein Hitec-Servo ausgelesen`. NUR SUCHE geht von PULS MIN bis PULS MAX weiter.
- Vor dem ersten Schreiben entsteht die Sicherungsdatei HITEC001 bis HITEC999. Lade und schreibe sie zum Wiederherstellen unter DATEIEN der Hitec-Servoprogrammierung. Die linke Karte fordert dazu mit `HITEC001 IN DATEIEN LADEN` auf.

### Was einen Endlagenlauf beendet

Jeder dieser Gründe beendet den Lauf als ABGEBROCHEN, mit abgeschaltetem Ausgang und dem Prüfstand auf SAFE. Der Puls endet, wo er steht; das Servo fährt nicht in die Mitte:

- LAUF BEENDEN, STOP, SAFE, Verbindungsverlust, Verlassen der Seite oder Änderung der Servo-Optionen;
- Wechsel weg vom INA3221 als Messgerät oder 200ms ohne INA3221-Fenster (`0.2s kein INA3221-Fenster`);
- bei AS5600 seit Laufbeginn ein Ausfall über 300ms (`AS5600 antwortet nicht`) oder ein zweiter innerhalb von 10s (`AS5600 2x in 10s ausgefallen`). Bei WINKELQUELLE IMU gelten dieselben Grenzen mit `IMU antwortet nicht` und `IMU 2x in 10s ausgefallen`, bei WINKELQUELLE NODE mit `NODE antwortet nicht` und `NODE 2x in 10s ausgefallen`. Kürzere, seltenere Lücken werden toleriert und im Bericht gezählt;
- während der Suche ein Fenster ohne Schienenspannung (`kein Spannungswert im Fenster`) oder mit Mittelwert unter 3,0V, einschließlich des ersten Fensters (`Netzteil oder Spannung geändert`);
- ein Einzelwert ab 3,0A, ein Wert an der INA3221-Bereichsgrenze oder Fenstermittelwerte über 1,0A für 400ms;
- Suchdauer über 40s, fehlender Zustandswechsel des Prüfstands innerhalb von 3s oder ein Programmierschritt über 150s;
- außerhalb der Programmiersitzungen eine Änderung von Netzteilsollwerten oder Ausgang, auch durch einen erst nach Laufbeginn antwortenden PD mini, unabhängig von dessen Ausgangszustand. Während der Suche gilt auch eine Abweichung der Schienenspannung um mehr als 1,0V vom ersten Fenster als Abbruchgrund. Bei Carrier-Programmierports wird stattdessen PROG 5V überwacht;
- bei einer späteren Sitzung ein anderes Servo oder geänderte REVERSION, Pulse oder Wertebereiche (`Servo hat andere Werte`).

NICHT BESTANDEN beendet den Puls ebenso. Nach GEFUNDEN, FREI und BESTANDEN fährt das Servo zuerst in die Mitte, `ZUR MITTE` auf der linken Karte. STOP oder LAUF BEENDEN auf diesem Weg schaltet alle Ausgänge sofort aus und behält das Ergebnis: die Karte zeigt `AUF DEM RÜCKWEG BEENDET`. Eine ausgefallene Winkelquelle beendet dort nichts; ein Fehler beendet den Lauf als ABGEBROCHEN. Ein Servo, das an einem Ende stehen blieb, fährt beim nächsten ARM mit seiner eigenen Geschwindigkeit in die Mitte.

![Ein nach einem Schreiben beendeter Lauf](view:servo-limrun-stopped)

Nach dem Lauf bleiben die zuletzt geschriebenen Werte im Servo. Die linke Karte fordert `ZURÜCKSPIELEN IN KST`. Bei KST/Chaservo wähle VERBINDEN und ALLES AUSLESEN, danach unter ZURÜCKSPIELEN `Werte vor dem Endlagenlauf.` Eine spätere Sitzung legt beim ersten Schreiben ein eigenes Backup an.

![ZURÜCKSPIELEN nach einem Endlagenlauf](view:servo-limrun-restore)

### Das Ergebnis

Die Zustandszeilen behalten das Ergebnis bis zum nächsten Lauf: Urteil, Grund oder Werte und Berichtdateiname. UNTERES ENDE und OBERES ENDE zeigen die Enden, die der Lauf zuerst fand.

| Ergebnis | Bedeutung |
|---|---|
| GEFUNDEN | NUR SUCHE: Anschlag erkannt, Endpunkte werden gemeldet. |
| FREI | Kein Anschlag erkannt; nichts geschrieben. |
| BESTANDEN | Programmiert und beide Enden bei der letzten Suche frei, etwa `LINKS 150>87  RECHTS 150>95`. |
| NICHT BESTANDEN | Weiterhin ein Anschlag oder Servo nicht programmierbar. |
| ABGEBROCHEN | Schutzfunktion, Bedienung, Verbindung, Messgerät, Netzteil oder Servoprogrammierung hat den Lauf beendet. |

![Ein programmiertes Servo](view:servo-limrun-pass)
![Nur Suche](view:servo-limrun-found)

Der Lauf schreibt unabhängig von BERICHT `LIMITnnn.CSV` und den Bericht `LIMITnnn.TXT` in `USER/LOGS`, außer bei Testaufzeichnungen AUS. Die CSV hält eine Zeile je Stellung, die die Suchen bewertet haben, höchstens 600: die Suche (1 die erste, 2 nach einem Schreiben, 3 die letzte Prüfung), die Seite, den Puls in us, den Strom in A, die Schienenspannung in V, den Winkel, BASE, FREE oder BOUND, den freien Strom, die Schwelle und in der blockierten Zeile den Endpunkt. Ein Lauf, der keine Stellung bewertet hat, schreibt nur den Bericht. GRAFIK neben dem Namen des Berichts auf der Karte öffnet `LIMITnnn.CSV` als Grafik unter [Logs](logs.md); das Home-Feld dort führt hierher zurück. Der Bericht enthält Suchausgang, Endpunkte beider Suchen, Servopulse und mögliche Pulsänderungen sowie LEFT ANGLE und RIGHT ANGLE vorher und nachher. Hinzu kommen Weganteile, Vorhalt und Endwert, geschriebene Werte, Anzahl der Schreibvorgänge und Sitzungen, Messgerät, bei vorhandenem AS5600 die Winkel jeder letzten freien Position sowie Ergebnis oder Abbruchgrund. WLAN und Updates warten, bis die Berichtdatei geschlossen ist.

## SERVO MODUL

![SERVO MODUL: KANÄLE](view:snode)

SERVO MODUL öffnet von der letzten Kachel; ihre Zeile nennt das gebundene Modul und seine Verbindung. Die Kachel ist grau mit `KEIN SERVO MODUL GEBUNDEN`, solange Servo Modul unter WIRELESS in SETUP AUS ist oder kein Modul gebunden ist. Der Bildschirm hat sechs Tabs: KANÄLE, PASS, VERSORGUNG, GRAFIK, LOG und TEST. Der Schienenstreifen darunter hält den Knopf der Schiene und ihren Zustand, den Sollwert, VIN, den Gesamtstrom, die eingeschalteten Ports und die Pakete je Sekunde des Stroms mit seinen Lücken. Die Fußzeile nennt die aktiven Ausgänge des Moduls und hält ARM oder DISARM.

- Ein Wert, der älter als 300ms ist, zeigt `--`.
- SCHIENE EIN, das EIN eines Ports, AKTIVE PORTS EIN, das Erhöhen des Sollwerts bei eingeschalteter Schiene und ARM sind 2s-Halten. ARM öffnet die Karte des Moduls: halte dort binnen 10s 2s. Auf einer gebundenen Verbindung bei APP MODE ein des Moduls schaltet ARM das Modul ohne seine Karte auf ARMED.
- SCHIENE AUS, PORT AUS, ALLE PORTS AUS und DISARM wirken beim Drücken, auch als zweiter Finger.
- Eine Quelle wechselt mit einem Tippen, solange das Modul SAFE ist; die Liste hält OFF, PASS-THROUGH, BENCH und ALLE 9: PASS-THROUGH.
- Ein Tippen auf eine Zeile von KANÄLE öffnet ihre Kanalansicht mit den letzten 10s von Strom und Puls. PORT AUS, oder das 2s-Halten für EIN, steht dort in der Fußzeile.

![PASS](view:snode-pass)
![VERSORGUNG](view:snode-power)

GRAFIK zeichnet in 9 Kacheln je eine Kurve je Kanal: Strom, Puls (ein in Weiß, aus in Cyan) oder Portspannung über 10s oder 60s, jede Kachel auf eigener Skala oder alle auf einer (SKALA). Ein Fenster, das der Funk verlor, unterbricht die Kurve; darüber wird nichts gezogen. SPITZEN NULLEN setzt jede Spitze zurück, ein Tippen auf eine Kachel öffnet ihre Kanalansicht.

![GRAFIK](view:snode-graph)

LOG schreibt `RSRVnnn.CSV`, eine Zeile je Fenster, 20 oder 10 je Sekunde: Zeit, Fensternummer, Zustand und je Kanal Quelle, Puls aus und ein, mittlerer und höchster Strom und Portspannung. Solange das Modul ARMED ist und Auto-Aufzeichnungen EIN, läuft ein Auto-Log im Ordner Auto-Aufzeichnungen; LOG STARTEN schreibt ein manuelles Log in den Ordner Testaufzeichnungen, SAFE oder ARMED, bis LOG STOPPEN. LÜCKEN zählt die fehlenden Fensternummern. GRAFIK öffnet das letzte Log in LOGS.

![LOG](view:snode-log)

TEST fährt den automatischen Test mit bis zu 9 Servos zugleich, die Schiene des Moduls als Versorgung und den Messer jedes Ports als den seines Servos. KANÄLE, BEWEGUNG, EINBRUCH-GRENZE und HV-SERVO gehören dem Tab; Stufen und Grenzen kommen aus dem SERVO-TEST. 2s HALTEN: ARM + START setzt QUELLE BENCH, fragt ARM an (2s am Modul halten) und schaltet dann die Schiene und die Ports des Laufs ein. Jede Stufe schwingt ein, misst den Ruhestrom, bewegt jeden Servo allein und dann alle zusammen zum oberen Ende und zurück und misst den Haltestrom. Ein Urteil je Kanal: BESTANDEN, NICHT BESTANDEN oder NICHT MESSBAR; der Lauf besteht nicht, wenn ein Kanal nicht besteht oder der Einbruch die EINBRUCH-GRENZE erreicht. TEST BEENDEN wirkt beim Drücken. Ein Blockieren, ein zweites spätes Fenster binnen 10s oder eine Schiene, die in 3000ms nicht auf ihrer Stufe ist, beendet den Lauf als Fehler: SAFE, jeder Ausgang aus. Bei Testaufzeichnungen EIN schreibt der Lauf `NTESTnnn.CSV` und `NTESTnnn.TXT`.

![TEST](view:snode-test-done)

Eine Ablehnung des Moduls erscheint als Hinweis. Eine Auslösung der Schiene sendet SAFE und jedes AUS und zeigt einen Alarm auf jedem Bildschirm. Das Verlassen von SERVO MODUL schaltet das Modul auf SAFE; Schiene und Ports bleiben, wie sie sind. Die Einzelheiten stehen in den [Servo-Abläufen](https://github.com/subtilitas/rcbench/blob/main/docs/Servo-de.md#servo-modul-die-kanäle-des-servo-moduls).

## Aktuelle Einschränkungen

- Beim Netzteilmodell entsprechen Testströme der Modelllast, nicht dem angeschlossenen Servo.
- Die Einheit von LEFT ANGLE und RIGHT ANGLE ist unbekannt. Der Endlagenlauf nimmt einen linearen Zusammenhang zwischen Puls und Weg an; dieser wurde nicht gemessen.
- Bis zum ersten Positionsbefehl laufen die Pins mit der im IOmcu aktiven Rate, nach einem Neustart mit 50Hz.
- Die Zeilen von KANÄLE (33px) und PASS (27px) auf SERVO MODUL sind niedriger als die 48px der anderen Bedienelemente.
- SERVO MODUL setzt keinen SENSE_LIMIT-Alarm; die kritische Grenze von 4.00A ist fest.
- Die 20 Zeilen je Sekunde des Logs von SERVO MODUL sind nicht an Hardware gemessen.

## Verwandte Seiten

- [Servo-Optionen](servo-settings.md): Typ, Pulsrate, Pulse, Sweep, Laufeinstellungen und die Taste PORT.
- [Servoprogrammierung](servo-programmer.md): die Kacheln KST und HITEC.
- [Netzteil](supply.md): PD mini.
- [Sensoren](setup-sensors.md): INA3221 und AS5600.
