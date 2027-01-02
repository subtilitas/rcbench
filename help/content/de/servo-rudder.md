---
screen: none
title: Ruderausschlag
order: 23
---

# Ruderausschlag

Zum ersten Mal hier? [Messen, wie weit ein Ruder ausschlägt](https://github.com/subtilitas/rcbench/wiki/FirstRudder-de) zeigt jeden Schritt mit Bildern.

RUDER im Hub von [SERVO](servo.md) steuert ein Servo und zeigt den Ruderausschlag. Die Anzeige nennt Grad ab einem Nullpunkt und bei eingegebener Ruderflächentiefe auch Millimeter an der Hinterkante. WINKELQUELLE wählt den AS5600-Ausgangsencoder oder die IMU: ein Tippen auf die Zeile WINKEL öffnet [ihre Liste](#die-winkelquelle). Wie bei GEMESSEN auf LIVE folgt das Vorzeichen der Richtung des Sollwinkels. Die rechte Karte zeigt die Taste PORT und die Zeilen von BEREIT: PORT, WINKEL, NULLPUNKT, VERSORGUNG und SIGNAL. SERVO EIN in der Fußleiste schaltet PORT-PWM und die Versorgung ein, wo sie aus sind, und dann das Servosignal ([SERVO, SERVO EIN](servo.md#servo-ein)).

![RUDER bei SERVO AUS](view:servo-rudder)

## Die Anzeige

| Teil | Anzeige |
|---|---|
| AUSSCHLAG | Winkel ab NULLPUNKT, -180,0 bis +179,9° vom AS5600, -180,00 bis +180,00° von der IMU, ab 100,00° in kleineren Ziffern. Vor dem Nullsetzen gilt SENSOR-MITTE des AS5600 oder Zählwert 0 der IMU als Bezug; ohne Messwert steht `---`. |
| HINTERKANTE | L x sin(Ausschlag) bei LÄNGE L mm: der vorzeichenbehaftete Wert eines senkrecht an die Hinterkante gehaltenen Lineals. |
| MAX | Größter Ausschlag je Seite seit NULLPUNKT oder MAX LÖSCHEN, in ° und mm. |

Der Millimeterwert ist der Abstand der Hinterkante von der Neutralebene, nicht die zurückgelegte Bogenlänge. Bei 30° und 100mm Ruderflächentiefe beträgt er 50,0mm.

## Die Seitenansicht

Die Seitenansicht steht rechts neben den Statuszeilen, mit der Nasenkante links. Sie zeigt die feste Fläche grau, das Scharnier und das Ruder als cyanfarbenen Keil im angezeigten Winkel. Positiver Ausschlag hebt die Hinterkante an. Striche markieren 0, ±30, ±60 und ±90°; gestrichelte Linien zeigen MAX je Seite. Die Zeichnung endet bei ±90°, die Zahlenanzeige läuft darüber hinaus weiter. Die gezeichnete Ruderlänge bleibt fest. Ohne Messwert liegt das Ruder gedimmt auf der Neutrallinie.

![Die Fläche bei -85,0°](view:servo-rudder-85)

## LÄNGE

LÄNGE ist der Abstand von der Scharnierlinie zur Hinterkante: 0 oder 10 bis 500mm in Schritten von 1mm. Die Einstellung bleibt nach einem Neustart erhalten. Tippe darauf, um das Tastenfeld zu öffnen. Werte von 1 bis 9mm werden mit `0 oder 10 bis 500mm` abgelehnt. Bei 0 zeigt die Anzeige nur Grad und fordert in der mm-Spalte die LÄNGE an.

![LÄNGE nicht gesetzt: nur Grad](view:servo-rudder-nolength)

## Das Servo ansteuern

![RUDER bei SERVO EIN, auf 2000us](view:servo-rudder-armed)

| Bedienelement | SERVO AUS | SERVO EIN |
|---|---|---|
| 1000us, 2000us | gesperrt und gedimmt | gibt diesen Puls vor, begrenzt durch WEG und den Pulsbereich des eingestellten Typs |
| ZENTRIEREN | gesperrt und gedimmt | gibt PULS MITTE plus TRIMMUNG vor |
| Drehknopf | gesperrt; Drehungen werden verworfen | bewegt das Horn ausgehend vom Sollwert, wie auf LIVE; bei laufendem AUTO gesperrt |
| -10us, +10us | gesperrt und gedimmt | verschiebt den Sollpuls um 10us; gehalten wiederholt es nach 0,45s mit 8 Schritten je Sekunde und ab 2,25s mit 30; ein Halten endet an WEG oder an PULS MIN oder MAX, je nachdem, was zuerst kommt |
| NULLPUNKT | setzt den aktuellen Winkel als Neutrallage und löscht MAX; ohne Messwert grau. Ein Nullpunkt am AS5600 wird gespeichert und kommt nach einem Neustart zurück; ein Nullpunkt an der IMU gilt bis zum Neustart, weil ihre Verbindung nicht authentifiziert ist. Änderungen an WINKELQUELLE, IMU-Achse, IMU-Vorzeichen oder IMU-Algorithmus sowie NULLPUNKT oder NULLPUNKT LÖSCHEN in [Wireless](setup-wireless.md#die-imu) verwerfen Nullpunkt und MAX. | ebenso; bei laufendem AUTO gesperrt |
| MAX LÖSCHEN | löscht MAX und behält den Nullpunkt | ebenso; bei laufendem AUTO gesperrt |

-10us und +10us stehen rechts von MAX LÖSCHEN, solange `Drehknopf` unter SETUP > PANEL AUS ist oder EIN mit einem Knopf, der nicht antwortet; ein antwortender Knopf blendet sie aus. Ein Knopfsensor, der ohne Magnet darüber antwortet, gilt als antwortend, da er keinen Magnetstatus meldet: stelle `Drehknopf` auf AUS, um die Tasten zu bekommen. 1000us, ZENTRIEREN, 2000us, -10us und +10us wirken beim Drücken, und der Puls bleibt beim Loslassen stehen. LÄNGE, NULLPUNKT und MAX LÖSCHEN wirken, wenn du einen Tipp darauf loslässt. PULS unter den Tasten zeigt den Sollpuls. SERVO AUS, STOP oder das Verlassen der Seite schaltet das Servo aus. [RUDER AUTO](#ruder-auto) programmiert die Endpunkte auf einer eigenen Seite.

## WEG GENUTZT

WEG GENUTZT unter den Zustandszeilen sagt, wie viel vom Servoweg der gewünschte Ausschlag nutzt, für ein Servo, das nicht programmiert wird. Tippe auf NULLPUNKT, halte SERVO EIN und tippe auf 1000us, dann auf 2000us: MAX nimmt beide Enden auf. Tippe danach auf WEG GENUTZT.

![WEG GENUTZT auf RUDER: 44% des Wegs](view:servo-rudder-travel)

SOLL - und SOLL + sind der gewünschte Ausschlag je Seite; RUDER AUTO nimmt sie für 1000us und 2000us. Von 80% bis 100% steht dort GUT. Sonst nennt die Ansicht einen Faktor für das Servohorn und einen für das Ruderhorn: Ändere einen davon, tippe auf MAX LÖSCHEN und fahre beide Enden noch einmal an. ZURÜCK schließt die Ansicht. Dieselbe Karte für ein Servo, das RUDER AUTO programmiert: [WEG GENUTZT nach einem Lauf](#weg-genutzt-nach-einem-lauf).

## Die Winkelquelle

Ein Tippen auf die Zeile WINKEL von BEREIT, mit Messwert oder ohne, öffnet bei SERVO AUS die Liste WINKELQUELLE über der linken Karte. Bei SERVO EIN oder während eines Laufs wird das Tippen verweigert, der Grund steht im Band. Die Liste fasst bis zu 10 Einträge:

| Eintrag | Ein Tippen |
|---|---|
| `AS5600` | setzt WINKELQUELLE AS5600 und schließt die Liste |
| `AS5600: AUS IN SETUP` | öffnet den Eintrag AS5600 unter [Sensoren](setup-sensors.md); das Home-Tag kehrt hierher zurück |
| ein Sensor, `HC-06 00:0C:BF:08:19:29 P -50dBm`: Name, seine ganze Adresse, ihr Typ (`P` öffentlich, `R` zufällig), das Signal; in zwei Spalten auf zwei Zeilen | bindet ihn, schaltet die IMU ein und setzt WINKELQUELLE IMU |
| `KEINE IMU GEFUNDEN` | die letzte Suche fand keine; das Tippen nennt die üblichen Ursachen im Band |
| `KEINE ANDERE IMU GEFUNDEN` | die letzte Suche fand keine, während der gebundene Sensor verbunden ist: ein verbundener Sensor sendet keine Advertisements, seine Zeile darüber bleibt die einzige |
| `IMU SUCHEN` | schaltet die IMU ein, falls aus, und sucht 10s, sobald Bluetooth LE läuft; die Liste bleibt offen und zeigt `SUCHE: 10s`, danach die gefundenen Sensoren |
| ein Winkelmodul, `rcbench-ang-3A10 -52dBm`, bei WINKELMODUL EIN unter [Wireless](setup-wireless.md) | bindet es und setzt WINKELQUELLE NODE; während eine Modulsuche läuft, nimmt nur das gebundene Modul eine Wahl an |
| `KEIN MODUL GEFUNDEN` | die letzte Modulsuche fand keinen |
| `MODUL SUCHEN` | sucht 10s nach Winkelmodul; die Liste bleibt offen |

Die gültige Quelle steht in der Akzentfarbe. Bei eingeschalteter IMU ohne gebundenen Sensor startet das Öffnen der Liste von selbst eine Suche.

![Die Liste WINKELQUELLE: AS5600 gültig, zwei Sensoren gefunden](view:servo-rudder-angle)

![Sechs gefundene Sensoren in zwei Spalten, zwei mit gleichem Adressende](view:servo-rudder-angle-many)

![Eine laufende Suche](view:servo-rudder-angle-scan)

![AS5600 aus in SETUP, eine Suche ohne Fund](view:servo-rudder-angle-none)

## Die Statuszeilen

| Zeile | Bedeutung |
|---|---|
| `WINKEL: AS5600`, `WINKEL: IMU X+` | Quelle liefert Messwerte; bei der IMU stehen Achse und Vorzeichen dabei. |
| `WINKEL: AS5600 AUS IN SETUP` | AS5600 unter SETUP > SENSORS ausgeschaltet. |
| `WINKEL: AS5600 KEIN MESSWERT`, `WINKEL: IMU X+ KEIN MESSWERT` | Quelle eingeschaltet, aber ohne Messwert; bei der IMU auch ausgeschaltet oder nicht verbunden. |
| `AS5600 OHNE MAGNET: PRÜFE IHN` | Sensor meldet keinen Magneten. |
| `WINKEL: KEINE VERBINDUNG` | Keine Verbindung zum IOmcu, der RP2350-Platine. |
| `KEIN NULLPUNKT: SETZE IHN IN DER MITTE` | NULLPUNKT noch nicht gesetzt. |
| `ZUERST EINSCHALTEN` | SERVO ist AUS. |

## RUDER AUTO

RUDER AUTO, eine eigene Kachel im Hub, programmiert ein KST-, Chaservo- oder Hitec-Servo am Programmierport so, dass 1000us und 2000us den je Seite vorgegebenen Ausschlag erreichen. Sein SERVO, KST/CHASERVO, HITEC D-SERIE oder HITEC KLASSISCH, ist die eigene gespeicherte Wahl von RUDER AUTO, getrennt von der des Endlagenlaufs; ein Tippen auf die Zeile SERVO der Karte BEREIT wählt es. Die dritte Zeile nennt sie, etwa `SERVO HITEC D-SERIE`.

Die linke Karte hält Anzeige, Sollwerte, RESERVE und TOLERANZ, NULLPUNKT und MAX LÖSCHEN, die Seitenansicht und die Statuszeilen. Die Seitenansicht zeigt beide Sollwerte als bernsteinfarbene gestrichelte Linien: 1000us auf der negativen, 2000us auf der positiven Seite, oder jeweils auf der vom letzten Lauf gemessenen Seite.

![RUDER AUTO an den Ausgängen des Prüfstands: PORT rot, das Halten grau](view:servo-rudder-auto)

| Zeile | Einstellung |
|---|---|
| 1000us, 2000us | Soll-Ausschlag je Seite, 0,5 bis 90,0°, Vorgabe 20,0°. Bei gesetzter LÄNGE stehen daneben die mm an der Hinterkante. |
| RESERVE | Nur KST und Chaservo, 0 bis 50%, Vorgabe 10%: Jede Seite des Pulsbereichs des Servos reicht um RESERVE % ihrer Spanne ab dem NEUTRAL des Servos weiter, PULSE LOWER 1000us - (NEUTRAL - 1000us) x RESERVE und PULSE UPPER 2000us + (2000us - NEUTRAL) x RESERVE: 950 bis 2050us bei NEUTRAL 1500us und 10%, 680 bis 2180us bei NEUTRAL 1640us und 50%. 1000us und 2000us erreichen weiter das Soll; nach der linearen Abbildung erreicht 2050us 22,0° bei 20,0°, so bewegt eine Trimmung des Senders über 2000us die Fläche noch. An einem Hitec-Servo zeigt es 0%, und ein Tippen zeigt `RESERVE NUR MIT KST/CHASERVO: STELLE SIE AUF 0`; der gespeicherte Wert bleibt für KST. |
| TOLERANZ | Zulässige Abweichung vom Soll, 0,1 bis 5,0°, Vorgabe 0,5°. Jedes Soll muss über 2 x TOLERANZ liegen; sonst wird das Halten verweigert, und die erste Statuszeile zeigt `ERHÖHE DIE SOLLWINKEL ÜBER 2 x TOLERANZ`. |

Die erste Statuszeile zeigt den Pulsbereich, mit dem ein Lauf das Servo zurücklässt, und seine Enden nach der linearen Abbildung, etwa `PULS 950-2050us: 22.0°, 22.0°`, das Ende bei 950us zuerst. Nur die Endlagensuche fährt die erweiterten Enden an; jede Messung danach fährt 1000us, 2000us und die Mitte an. Was ein KST mit einem Puls über seinem PULSE UPPER macht, ist nicht dokumentiert und nicht gemessen.

### BEREIT

Die Karte BEREIT rechts zeigt, was der Start braucht, eine Zeile je Punkt: PORT, SERVO, MESSGERÄT, WINKEL, NULLPUNKT, BEREICH, PROGRAMMER, die Versorgung (PROG 5V auf dem [rbmod-Carrier](https://github.com/subtilitas/rcbench/wiki/Carrier-de), PD MINI, wo das PD mini das Servo speist), PORT-PWM und SIGNAL. PROG 5V zeigt `EIN 5.0V`, PD MINI mit SET A von SUPPLY `EIN 5.0V 2.00A`; ein Tippen auf ein PD MINI, das nicht rot ist, öffnet das Tastenfeld von SET A ([Die Strombegrenzung](servo.md#die-strombegrenzung)). [Die Zeichen von BEREIT](servo.md#die-zeichen-von-bereit) zeigen den Zustand jeder Zeile. Ein Soll innerhalb der doppelten Toleranz hat keine Zeile: die erste Zeile zeigt dann `1 FEHLT: TOLERANZ ANTIPPEN`. Ein Tippen auf PORT öffnet die Port-Auswahl, auf SERVO die drei Programmierer über der linken Spalte, auf BEREICH das [Servoprofil](servo-settings.md) bei PULS MIN, auf WINKEL die [Liste WINKELQUELLE](#die-winkelquelle), auf einen roten NULLPUNKT setzt es den Nullpunkt, auf ein rotes MESSGERÄT öffnet es [Sensoren](setup-sensors.md), auf ein rotes PD MINI mit `PD MINI: 5.0V AUSSERHALB SEINER GRENZEN` die Grenzen in der Optionsliste von [SUPPLY](supply.md). Ein Tippen auf eine andere rote Zeile nennt sie im Alarmband. Die Zeile unter den Zeilen ist das Messgerät des Laufs.

![Auf dem rbmod-Carrier, SERVO AUS: PROG 5V, PORT-PWM und SIGNAL mit Pfeil, das Halten grün](view:servo-rudder-auto-rbmod)

### SERVO EIN + START

Halte mit einem Winkelmodul zuerst SERVO EIN auf LIVE, das Ruder noch frei. Das Servo fährt mit seiner eigenen Geschwindigkeit auf PULS MITTE. Klemme das Modul an, sobald das Servo dort steht, und öffne dann RUDER AUTO; das Servo bleibt stehen. Nimm das Modul nach STOP, NICHT BESTANDEN oder einem Fehler vor dem nächsten Einschalten ab und beginne von vorn.

Setze zuerst NULLPUNKT bei neutraler Ruderfläche. Halte dann 2s HALTEN: SERVO EIN + START in der Fußleiste. Das Halten stellt ein PD mini auf 5,0V, schaltet PORT-PWM ein, dann PROG 5V oder den Ausgang des PD mini. Es wartet bis zu 1000ms auf deren Rückmeldung EIN, das PD mini auf 5,0V, und auf ein danach genommenes Messfenster, schaltet das Servosignal ein, wartet bis zu 500ms auf dessen Rückmeldung und startet den Lauf. Der Puls läuft erst ab diesem Schritt. Die Taste zeigt den Schritt in Gelb, die erste Zeile `START, SCHRITT 3 VON 5: RÜCKMELDUNG`. Ein Tippen darauf stoppt die Folge. Während der Schritte nehmen die linke Karte, OPTIONEN und die Karte BEREIT keinen Druck an, und der Lauf startet mit den Einstellungen beim Auslösen des Haltens. Während des Laufs heißt sie LAUF BEENDEN; ein Druck beendet den Lauf sofort.

![Die Folge wartet auf die Rückmeldung von PROG 5V](view:servo-rudder-auto-start-rbmod)

Ein fehlgeschlagener Schritt nennt sich im Alarmband und in der ersten Zeile, etwa `PROG 5V FEHLGESCHLAGEN: KEINE ANTWORT IN 1000ms. PRÜFE CAN-KABEL, HALTE NEU`, und schaltet alle Ausgänge aus: SERVO, PROG 5V und der Ausgang des PD mini sind aus.

![PROG 5V ohne Rückmeldung in 1000ms](view:servo-rudder-auto-failed-rbmod)

Der Lauf liest das Servo aus und setzt bei KST den Pulsbereich auf den der RESERVE ab dem gelesenen NEUTRAL: 950,4 bis 2049,6us bei NEUTRAL 1500us und 10%, auf die 0,8us-Schritte des KST zur Mitte hin gerundet, 1000,0 bis 2000,0us bei 0%. Ein NEUTRAL außerhalb von 1360 bis 1640us beendet den Lauf beim Auslesen mit `NEUTRAL außerhalb 1360-1640us`, vor jedem Schreiben. SERVOPULSE, die Einstellung des Endlagenlaufs, ändert das nicht. Wo PULS MIN und PULS MAX des Prüfstands enger sind als der Bereich der RESERVE, weitet der Lauf sie an seinem Ende darauf, für die Sitzung, und engt sie nie ein; der Bericht nennt es, `PULS MIN/MAX 1000-2000 -> 950-2050us`, und die dritte Zeile den Bereich, der gilt, `MIN/MAX 950-2050us`. Jede Fahrt ist bei jeder RESERVE eine Rampe von 500us in 1,0s, kein Sprung, wegen eines auf das Ruder geklemmten Winkelmoduls; die Zeiten unten zählen ab ihrem Ende. Je Seite fährt er das Servo in die Mitte, wartet dort, bis der Winkel ruhig ist, und fährt dann den Endpuls an, sodass jedes Ende von der Mitte her erreicht wird; er wartet auf einen 500ms lang ruhigen Winkel und schreibt einen neuen Endpunkt. Mit der IMU muss nur die IMU-Achse ruhig sein; die anderen Achsen dürfen sich bewegen. Mit der IMU wartet er zusätzlich, bis der Winkel für die IMU-Einschwingzeit, Vorgabe 3,0s, innerhalb der IMU-Genauigkeit geblieben ist, Vorgabe 0,10° ([SETUP > WIRELESS > IMU](setup-wireless.md#die-imu)): Der Sensor kriecht nach dem Stillstand des Servos noch einige Sekunden. Mit den Vorgaben nimmt eine Messung an der BWT901CL im 6-AXIS den Winkel 6,5s bis 10,4s nach dem Ankommen der Fläche, höchstens 0,07° von dem Wert, auf dem der Messwert zur Ruhe kommt, und ein Lauf mit einem Schreiben je Seite dauert etwa 140s bis 200s, davon die Suche 43s bis 50s. Mit einem IMU-Filter über 1 wartet er zusätzlich, bis der gefilterte Winkel eingeschwungen ist. Eine Messung wartet höchstens 3000ms, an der IMU dazu 10000ms und die IMU-Einschwingzeit, dazu das längste Einschwingen des Filters; der Bericht nennt die Wartezeit, und eine bis dahin nicht ruhige Fläche beendet den Lauf mit `Ruder nicht rechtzeitig ruhig`. Er schreibt höchstens 8-mal je Seite, jeweils in einer eigenen Programmiersitzung mit 5,0V und Aus- und Einschalten des Servos ([Die Versorgung: 5,0V](servo.md#die-versorgung-5-0v)); ein PD mini bleibt nach dem Lauf auf 5,0V eingestellt, sein Ausgang aus. Der Stromschutz des Endlagenlaufs bleibt durchgehend aktiv. Blockiert das Ruder vor dem Zielwert, endet der Lauf mit `Ruder klemmt bei x°`.

Jeder Lauf beginnt mit der Suche des Endlagenlaufs, bevor etwas anderes angefahren wird: von der Mitte in Schritten von 10us nach außen bis zum Bereich der RESERVE ab dem NEUTRAL, 950us und 2050us bei NEUTRAL 1500us und 10%, 936us und 2036us bei NEUTRAL 1640us, zuerst die Seite 1000us, dann die Seite 2000us. Eine Stellung mit mehr als 1,8 x dem Freistrom und 0,15A darüber ist blockiert; das Ende der Seite liegt 25us zurück zur Mitte. Die Suche programmiert nichts. Sie hält das Servo unterwegs auf 1000us und auf 2000us und nimmt dort die erste Messung, mit derselben Einschwingregel. Steht das Servo hinter diesem Puls, fährt es zuerst auf die Mitte, so erreicht jede Messung ihren Puls von der Seite der Mitte. Die erste Zeile zeigt `SUCHE 1230us: SCHRITT 28 VON 100`, die vierte die Enden, `UNTERES ENDE 995us, OBERES ENDE FREI`. Die Enden begrenzen jeden späteren Puls. Ein Ende innerhalb von 1000us oder 2000us wird für seinen Winkel gehalten, ebenfalls von der Mitte erreicht. Liegt er um mehr als die TOLERANZ unter dem SOLL, endet der Lauf mit `ANSCHLAG BEI 1225us VOR DEM SOLL`, ohne Schreiben, jeder Ausgang aus. Sonst liegt der Anschlag hinter dem Soll: Die Seite wird ab dann an ihrem Ende gemessen, jeder Winkel nach der linearen Abbildung auf 1000us (2000us) skaliert, und das Schreiben verkürzt den Weg. Bericht und CSV führen jeden Schritt: Puls, Strom, Winkel.

Welcher Endpunkt welche Seite bewegt: bei einem Hitec-Servo der D-Serie mit CW ist LEFT END die 1000us-Seite und RIGHT END die 2000us-Seite. Bei jedem anderen Servo findet es das erste Schreiben: zuerst der Endpunkt mit dem Namen der Seite, der andere, wenn sich die Seite nicht bewegt. Eine Seite, die ihr Ziel schon erreicht, bekommt kein Schreiben; das erste Schreiben der anderen Seite findet beide. Zwei Schreibvorgänge hintereinander, die ihre Seite nicht bewegen oder in die falsche Richtung, beenden den Lauf mit `Schreiben bewegt 2000us-Seite nicht` (oder 1000us-Seite). Kein Schreiben bewegt einen Endpunkt mehr als 50% von der ersten Schätzung weg, die der Lauf für ihn macht (sein Wert beim Lesen x Sollwert / erste Messung); eines, das es täte, beendet den Lauf mit `Endpoint zu weit von der Schätzung`. Ein Schreiben zählt, sobald seine erwartete Änderung mindestens TOLERANZ beträgt; es hat die Seite bewegt, wenn sich der Winkel um die Hälfte der erwarteten Änderung oder um TOLERANZ geändert hat, je nachdem was kleiner ist. Bei jedem Ende schalten das Servo und der Netzteilausgang aus. Während des Laufs sind NULLPUNKT und MAX LÖSCHEN gesperrt.

Nach einem Lauf, der geschrieben hat, misst der Lauf 1000us, 2000us und die Mitte noch einmal (NACHMESSEN), jede mit derselben Regel, und endet in der Mitte. STOP auf diesem letzten Weg schaltet alle Ausgänge sofort aus und behält BESTANDEN, mit `AUF DEM RÜCKWEG BEENDET` in der dritten Zeile; eine ausgefallene Winkelquelle beendet dort nichts. Jedes Ende kommt wie im Hauptdurchgang von der Mitte, die Mitte von 2000us. Jedes Ende muss innerhalb der TOLERANZ seines Solls liegen, die Mitte innerhalb der TOLERANZ um den NULLPUNKT. Alle drei werden gemessen; eine außerhalb beendet den Lauf mit NICHT BESTANDEN, etwa `Mitte beim Nachmessen außer Toleranz`. Die fünfte Zeile zeigt die drei, `NACHMESSEN +0.03°, -0.02°, MITTE +0.05°`, in der Reihenfolge 1000us, 2000us, Mitte: jedes Ende ab seinem Soll, die Mitte ab dem NULLPUNKT; rot bei der ersten außerhalb, grün, sobald alle drei innerhalb liegen. Der Bericht führt sie unter NACHMESSEN. Nach BESTANDEN sagt die letzte Zeile, ob das Servo Strom hat, `SERVO OHNE VERSORGUNG` oder `SERVO HAT NOCH STROM: SEINE VERSORGUNG AUSSCHALTEN`: sie lesen, bevor eine Hand an die Anlenkung geht. Ein Lauf ohne Schreiben misst nicht nach: seine zwei Messungen liegen nach der letzten Änderung.

Die zweite Zeile nennt das Ergebnis; nach BESTANDEN zeigt sie jeden Endpunkt vorher und nachher so, wie die Programmierseite ihn zeigt, mit Einheit: `Zählwerte` bei einem Hitec-Servo der D-Serie (8192 die Mitte, wie WEG auf der HITEC-Seite), `Rohwert` bei KST und einem Hitec-Classic-Servo. Die dritte nennt den Bericht RUDDRnnn.TXT; GRAFIK rechts von TOLERANZ öffnet dann RUDDRnnn.CSV als Grafik unter [Logs](logs.md), und das Home-Feld dort führt hierher zurück. Hat ein nicht bestandener Lauf Einstellungen geschrieben oder einen Schreibvorgang abgebrochen, steht dort stattdessen `ZURÜCKSPIELEN: KST001` mit dem Namen der Backup-Datei, bei Hitec `ZURÜCKSPIELEN: HITEC001`, bis ein Lesen oder Schreiben auf der KST- oder HITEC-Seite die Werte vor dem Lauf zeigt oder Werte, die der Lauf nicht hinterlassen hat.

Mit der IMU als WINKELQUELLE auf Achse Z (Gieren) zeigt die Zeile WINKEL `IMU-GIEREN DRIFTET: DREHE SIE, ACHSE X ODER Y` in Rot, und das Halten wird verweigert, in 6-AXIS und in 9-AXIS: das Gieren driftet in 6-AXIS etwa 2,4° in 100s und blieb in 9-AXIS am Prüfstand 38° daneben stehen, mehr als TOLERANZ. Rollen und Nicken halten sich an der Schwerkraft. Drehe den Sensor um 90°, sodass das Scharnier seine Achse X oder Y ist. Ein Tippen auf die Zeile bietet `IMU-ACHSE X NEHMEN (ROLLEN)` und `IMU-ACHSE Y NEHMEN (NICKEN)`; eine Wahl setzt und speichert sie. Eine andere Achse oder ein anderer Algorithmus benötigt einen neuen NULLPUNKT.

Mit WINKELQUELLE NODE zeigt die Zeile WINKEL den Zustand des [Winkelmoduls](setup-wireless.md). `MODUL GETRENNT`, `SCHARNIER ZU STEIL` (`LEGE DAS MODELL MIT DEM SCHARNIER WAAGERECHT`: unter 0,50g Schwerkraft auf der Modul-Achse) und `MODUL UNKALIBRIERT` sind hier rot und verweigern das Halten. `MODUL WÄRMT AUF` (sein Winkel driftet noch, und der NULLPUNKT von LIVE und von SETUP wird abgelehnt) und `MODULAKKU NIEDRIG` sind gelb. Auf TEST und LIMIT RUN ist nur `SCHARNIER ZU STEIL` rot; auf RUDER ist jeder Zustand gelb.

![Die OPTIONEN von RUDER AUTO](view:servo-rudder-auto-settings)

Die OPTIONEN von RUDER AUTO führen die Ziele, RESERVE, TOLERANZ, SERVO, SERVOPULSE und WINKELQUELLE, dann STROM und Warten vor PWM wie die [Liste des Endlagenlaufs](servo-settings.md#die-optionen-des-endlagenlaufs): STROM ist SET A von SUPPLY, Warten vor PWM die Wartezeit des KST-Programmierers, die VERLASSEN des Laufs sendet. Dann der Name des Prüflings, die Notiz zum Lauf und die Testaufzeichnungen: der Name des Hubs, der über dem Bericht steht, die Notiz des Hubs, die die Spalte `info` der CSV trägt, und der Schalter von SETUP > SD CARD. Mit Testaufzeichnungen AUS schreibt der Lauf weder RUDDRnnn.TXT noch RUDDRnnn.CSV. Die Karte BEREIT hat zehn Zeilen, so viele, wie sie fasst; die Testaufzeichnungen sind hier eine Zeile der Liste.

### WEG GENUTZT nach einem Lauf

Nach einem Lauf steht WEG GENUTZT an der Stelle der Karte BEREIT. Die Karte sagt, wie viel vom ganzen Weg des Servos das Ruder nutzt. Von 80% bis 100% steht dort GUT. Darunter dreht das Servo für den Ausschlag zu wenig: Es verschenkt Drehmoment, und das Spiel seines Getriebes ist am Ruder stärker zu sehen. Über 100% erreicht das Gestänge das Soll nicht.

![WEG GENUTZT: 44% sind zu wenig, zwei Wege zu 98%](view:servo-rudder-auto-travel-rbmod)

Ändere einen Hebel, nicht beide: das Servohorn um den Faktor auf der Karte, 0,5x für die halbe Länge, oder das Ruderhorn, 2,0x für die doppelte Länge. Die Zahl rechts ist der Anteil danach. Lass RUDER AUTO dann noch einmal laufen; es misst das neue Gestänge und schreibt die Endpoints dafür.

VOLLER WEG ist der Endwert eines KST- oder Chaservo-Servos, der für den ganzen Weg des Servos steht, zu Beginn 150; ein Tippen gibt ihn ein, 50 bis 255. Der Weg eines Hitec-Servos gilt wie gelesen. BEREIT bringt die Karte BEREIT zurück, WEG über GRAFIK zeigt WEG GENUTZT wieder. Solange der Prüfstand eingeschaltet ist, ist die Karte verborgen. Der Bericht führt dieselben Zahlen unter GESTÄNGE.

## Was der Winkel ist

Der AS5600 misst den Winkel der Servoabtriebswelle. Durch ein Gestänge kann der Ruderausschlag vom Wellenwinkel abweichen; diese Differenz wird nicht gemessen. Die IMU misst den Winkel des Teils, an dem sie befestigt ist. Auf der Ruderfläche misst sie deren eigenen Winkel.
