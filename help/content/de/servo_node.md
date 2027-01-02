---
screen: SERVO_NODE
title: Servo Modul
order: 25
---

# Servo Modul

SERVO MODUL zeigt und steuert vom Panel aus die 9 Servoports des Servo Moduls, S1 bis S9. Jeder Port hat ein Servosignal, einen gemessenen Strom und eine gemessene Spannung und, wo die Platine einen hat, einen eigenen Schalter für die Versorgung. Das Panel erreicht das Modul über Bluetooth LE (Low Energy). SERVO MODUL öffnet sich über die letzte Kachel von [SERVO](servo.md); das Feld oben links führt dorthin zurück.

![SERVO MODUL: KANÄLE bei MODULSIGNAL EIN](view:snode)

## Was du hier tun kannst

| Aufgabe | Tab |
|---|---|
| sehen, was jedes Servo bekommt und aufnimmt | [KANÄLE](#kanäle), [GRAFIK](#grafik) |
| einen Empfänger zu den Servos durchleiten und beide Pulse vergleichen | [PASS](#pass) |
| die Servospannung stellen, die Schiene und einzelne Ports schalten | [VERSORGUNG](#versorgung) |
| Puls, Strom und Spannung aller Ports aufzeichnen | [LOG](#log) |
| bis zu 9 Servos in einem Lauf testen | [TEST](#test) |
| eine Servo- oder ESC-Programmierung an einem Port öffnen oder alle 9 Servos auslesen | [BUS](#bus) |

Ein einzelnes Servo von Hand bewegen, ein Sweep und ein Endlagenlauf an einem Modulport stehen auf [SERVO](servo.md): Wähle dort `MODUL S1` bis `MODUL S9` als PORT. Was ein Port trägt, stellst du auf [Ausgänge](outputs.md) ein, Segment SERVO MODUL.

## Ein Servo in Betrieb nehmen

1. Binde das Modul einmal: SETUP > WIRELESS > SERVO MODUL, Servo Modul EIN, Modul suchen, dann das Modul in der Liste. Kopple beide auch dort ([Wireless](setup-wireless.md#das-servo-modul)). Bis dahin steht auf der Kachel von SERVO `KEIN SERVO MODUL GEBUNDEN`.
2. Öffne SERVO MODUL und den Tab VERSORGUNG. Stelle mit `-0.1` und `+0.1` einen Sollwert ein, den jedes Servo am Modul verträgt: Eine Schiene versorgt alle Ports.
3. Tippe unter KANÄLE auf die Quelle des Kanals: PASS-THROUGH für den Empfänger, BENCH für das Panel. Das geht nur bei MODULSIGNAL AUS.
4. Halte `2s HALTEN: MODULSIGNAL EIN` für 2s. Zeigt das Modul seine Karte, halte binnen 10s 2s auf dem Bildschirm des Moduls. Ist am Modul APP MODE ein, schaltet ein gekoppeltes Panel das Modulsignal ohne Karte ein. Ab hier folgt ein versorgtes Servo seiner Quelle.
5. Halte `2s: SCHIENE EIN` für 2s, dann `2s HALT: EIN` auf der Kachel des Ports oder `2s HALTEN: AKTIVE PORTS EIN` für jeden genutzten Port.
6. Zum Beenden: `MODULSIGNAL AUS`, `SCHIENE AUS` und `PORT AUS` wirken, sobald du sie berührst. STOP am Panel schaltet das Modulsignal und jeden Ausgang aus.

Das Verlassen von SERVO MODUL schaltet das Modulsignal aus. Schiene und Ports bleiben, wie sie sind; die Kachel auf SERVO nennt sie.

## Der Streifen und die Fußzeile

| Teil | Was es zeigt oder tut |
|---|---|
| `2s: SCHIENE EIN`, `SCHIENE AUS` | die Servospannung aller Ports. EIN braucht ein 2s-Halten und davor ein MODULSIGNAL EIN auf dieser Verbindung; AUS wirkt beim Drücken und schaltet jeden Port mit aus |
| Zustand der Schiene | `SCHIENE AUS`, `SCHIENE STARTET`, `SCHIENE EIN 6.02V` in Rot, `SCHIENENFEHLER` mit dem Grund |
| SOLL, GESAMT, PORTS, VIN | der Sollwert, der Strom aller Kanäle zusammen, die eingeschalteten Ports, die Spannung, die das Modul speist |
| `20/s LÜCKEN 3` | die Pakete pro Sekunde vom Modul und die auf dieser Verbindung verlorenen |
| Fußzeile | der Tab und was aktiv ist: `S1-S6 AKTIV: 5 PASS, 1 BENCH` in Rot, `SCHIENE EIN 6.02V, PORTS S1-S6` in Rot oder `MODUL: KEIN AUSGANG AKTIV` |
| `2s HALTEN: MODULSIGNAL EIN`, `2s AM MODUL HALTEN`, `MODULSIGNAL AUS` | schaltet das Modulsignal ein; wartet auf das Halten am Modul; schaltet es beim Drücken aus |

Ein Wert, der älter als 300ms ist, zeigt `--`.

## KANÄLE

Eine Zeile je Port: seine Quelle, seine Versorgung, der Puls vom Empfänger und der Puls zum Servo, beide auf einem Balken, dann STROM, SPITZE und SPANN. `KEIN RX` steht an der Stelle eines Pulses, der nicht vom Empfänger kommt.

| Tippen auf | Wirkung |
|---|---|
| eine Quelle | öffnet die Liste AUS, PASS-THROUGH, BENCH und ALLE 9: PASS-THROUGH; nur bei MODULSIGNAL AUS |
| den Rest einer Zeile | öffnet die Ansicht des Kanals |

![Die Quellenliste von S6](view:snode-source)

| PORT zeigt | Bedeutung |
|---|---|
| EIN | der Port hat Versorgung |
| PORT AUS | der Schalter des Ports ist aus |
| KEIN SCHALT | die Platine hat keinen Schalter dafür: Der Port folgt der Schiene |
| BEC | eine andere Quelle, ein BEC (battery eliminator circuit), speist den Port. Das Modul versorgt ihn nicht; trenne zuerst die Plusader des BEC |
| KRIT 4.0A | der Port erreichte seine kritische Grenze und stoppte die Schiene |

Die Ansicht des Kanals zeigt dieselben Werte groß, dazu Pulsrate, verpasste und empfangene Pulse des Eingangs und die letzten 10s von Strom und Puls. `< S1` und `S3 >` gehen zum Nachbarkanal, SPITZEN NULLEN beginnt die Spitze jedes Kanals neu, der Schalter des Ports steht in der Fußzeile.

![Die Ansicht von S2](view:snode-channel)

## PASS

PASS stellt den Puls des Empfängers neben den des Servos. DIFF ist aus minus ein, in us, gelb, wenn er nicht 0 ist. PULSRATE ist die des Eingangs, VERPASST zählt Pulse, die nicht rechtzeitig kamen, FRAMES die angekommenen. Unter den Zeilen stehen die Glitches aller Eingänge und der Zustand der Erfassung.

![PASS](view:snode-pass)

ALLE PASS-THROUGH gibt alle 9 Kanäle dem Empfänger, ALLE BENCH alle 9 dem Panel, beides nur bei MODULSIGNAL AUS. ZÄHLER NULLEN setzt VERPASST, FRAMES und GLITCHES auf 0.

## VERSORGUNG

![VERSORGUNG, die Schiene ein](view:snode-power)

Die Karte der Schiene steht neben je einer Kachel pro Port.

- `-0.1` und `+0.1` stellen den Sollwert zwischen 0.80V und 8.40V und laufen weiter, solange du sie hältst. Ist die Schiene ein, wartet eine höhere Spannung: Das Feld zeigt `2s HALTEN: 6.30V` und will 2s gehalten werden. Eine niedrigere gilt sofort.
- PORTPRÜFUNG nennt die gefundenen Ports, KRIT. GRENZE den Strom, bei dem ein Port die Schiene stoppt (ab Werk 4.00A), BEC GEFUNDEN die Ports mit anderer Quelle.
- `2s HALT: EIN` auf einer Kachel schaltet diesen Port ein, `PORT AUS`, rot umrandet, beim Drücken aus.
- ALLE PORTS AUS wirkt beim Drücken und lässt die Schiene, wie sie ist. Ist das Modul verbunden und sendet keinen Zustand, sind SCHIENE AUS, PORT AUS, ALLE PORTS AUS und MODULSIGNAL AUS alle da und gehen hinaus, gleich was vorher ein war. AKTIVE PORTS EIN schaltet jeden genutzten Port ein, der einen Schalter und keinen BEC hat.

![Eine höhere Spannung wartet auf ihr Halten](view:snode-raise)

## GRAFIK

![GRAFIK](view:snode-graph)

9 Kacheln, je Kanal eine Kurve: STROM, PULS (REIN weiß, RAUS cyan) oder SPANNUNG über 10s oder 60s. `SKALA: EIGENE` gibt jeder Kachel ihren Bereich, `SKALA: GEMEINSAM` allen denselben. Pakete, die der Funk verlor, lassen eine Lücke. Tippen auf eine Kachel öffnet die Ansicht des Kanals.

## LOG

![LOG](view:snode-log)

LOG schreibt `RSRVnnn.CSV`, eine Zeile je Paket, 20 oder 10 pro Sekunde, mit Puls, Strom und Spannung aller 9 Kanäle.

- Bei Auto-Aufzeichnungen EIN auf [SD CARD](setup.md#sd-card) wird von selbst aufgezeichnet, solange das Modulsignal EIN ist.
- LOG STARTEN zeichnet bei MODULSIGNAL EIN oder AUS auf, bis LOG STOPPEN. Dafür müssen Testaufzeichnungen EIN sein.
- LÜCKEN zählt die Pakete, die nicht ankamen. GRAFIK öffnet die letzte Aufzeichnung auf [Logs](logs.md).

Die rechte Karte listet die letzten 8 Pakete eines Kanals.

## TEST

TEST fährt den automatischen Test an bis zu 9 Servos. Die Schiene versorgt sie, und jeder Port misst sein eigenes Servo. Die Servos bewegen sich: Halte ihre Servohörner frei.

![TEST, bereit](view:snode-test)

| Auswahl | Was sie einstellt |
|---|---|
| KANÄLE | die Servos des Laufs; STANDARD nimmt jeden Port mit Schalter, SERVO-PWM-Slot und ohne BEC |
| BEWEGUNG | EINZELN, ALLE ZUSAMMEN oder beides |
| EINBRUCH-GRENZE | wie weit die Spannung eines Ports unter die Stufe fallen darf, bevor der Lauf nicht besteht; AUS bewertet es nicht |
| HV-SERVO | ein 2s-Halten gibt die Stufen 7.40V und 8.40V frei, für Servos, die dafür ausgelegt sind |

Die Spannungsstufen und die Stromgrenzen sind die von TEST auf [SERVO](servo.md).

1. Ordne auf [Ausgänge](outputs.md) jedem Port einen SERVO-PWM-Slot zu.
2. Halte `2s HALTEN: SIGNAL + START`, und am Modul, wenn sich dort die Karte öffnet. Ports außerhalb des Laufs gehen aus, denn die Schiene ist gemeinsam.
3. Warte, oder beende den Lauf mit TEST BEENDEN, das beim Drücken wirkt.
4. Lies die Tabelle: Ruhe-, Halte- und höchster Strom, die tiefste Portspannung und die erkannten Bewegungen. Tippen auf eine Zeile zeigt die Stufen dieses Servos. GRAFIK und BERICHT öffnen die Dateien des Laufs.

![Ein Lauf vollständig](view:snode-test-done)

| Urteil | Bedeutung |
|---|---|
| BESTANDEN | jeder Wert liegt in den Grenzen |
| NICHT BESTANDEN | der Ruhe- oder der Haltestrom lag über seiner Grenze, oder der Strom erreichte die Blockierschwelle |
| NICHT MESSBAR | eine Bewegung war im Strom nicht zu sehen: Prüfe den Stecker und ob sich das Servo dreht |

Der Lauf besteht auch dann nicht, wenn die Spannung eines Ports bis zur EINBRUCH-GRENZE einbricht.

## BUS

![BUS, S3 gewählt](view:snode-bus)

BUS zeigt, was jeder Port trägt. Tippen auf eine Zeile wählt den Port; KST, HITEC, ESC WIRE und YGE öffnen dann diese Programmierung an ihm. Eine Servoprogrammierung braucht PROG-PORT am Port ([Ausgänge](outputs.md)).

`2s HALTEN: ALLE 9 LESEN` liest das KST- oder Hitec-D-Servo an jedem Port nacheinander aus, immer nur ein Port ein, und schreibt nichts. Ist ein Port ein, steht dort `ALLE 9 LESEN`, und ein Tippen fragt erst, denn die Ports gehen aus. VERLASSEN beendet es beim Drücken. Klassische Hitec-Servos liest du einzeln mit HITEC aus.

![Die Frage vor ALLE 9 LESEN](view:snode-bus-ask)

## Meldungen

| Das Panel meldet | Was zu tun ist |
|---|---|
| `KEIN SERVO MODUL GEBUNDEN: SUCHE UND BINDE EINS IN SETUP UNTER WIRELESS` | binde das Modul auf [Wireless](setup-wireless.md#das-servo-modul) |
| `KEIN LINK ZUM MODUL` | ein AUS kann nicht hinaus: Hole das Modul näher oder schalte es ein |
| `NOCH NICHTS VOM MODUL: SCHALTE ES EIN` | versorge das Modul und warte auf seine Verbindung |
| `ERST MODULSIGNAL EIN: HALTE DIE TASTE 2s, WENN DAS MODUL FRAGT, AUCH DORT` | das Modul nimmt ein EIN erst nach einem MODULSIGNAL EIN auf dieser Verbindung an |
| `QUELLE ÄNDERN: TIPPE ERST AUF MODULSIGNAL AUS` | drücke MODULSIGNAL AUS, dann ändere die Quelle |
| `GESTOPPT: DRÜCKE STOP, DANN HALTE IHN 2s` | am Panel ist STOP gesetzt: Löse ihn |
| `MODULSIGNAL AM MODUL NICHT BESTÄTIGT: ES BLEIBT AUS. SCHALTE NEU EIN, DANN HALTE 2s AM MODUL` | die 10s für das Halten am Modul sind vorbei |
| `MODULSIGNAL GEHT OHNE BOND NICHT AN: KOPPLE ZUERST DAS SERVO MODUL` | kopple Panel und Modul auf Wireless |
| `5.12V AN S8: EINE ANDERE QUELLE (BEC) SPEIST DEN PORT. TRENNE ERST DEREN PLUSADER` | nimm die Plusader des BEC oder des ESC aus dem Stecker des Ports |
| `SCHIENE DES SERVO MODULS AUS: CRIT S4. ALLES AUS. PRÜFE SERVOS UND KABEL` | S4 erreichte seine kritische Grenze. Ziehe das Servo ab, suche ein blockiertes Servohorn oder einen Kurzschluss, dann schalte neu ein |
| `SERVO MODUL VERLOREN, AUSGANG WAR EIN: HOLE ES NÄHER. STOP, 2s HALTEN, DANN NEU EIN` | die Funkverbindung riss ab, während ein Ausgang ein war. Folge dem Text |
| `S3: KEIN SERVO-PWM-SLOT ODER EIN GAS: ORDNE IN OUTPUTS EINEN ZU` | TEST braucht SERVO PWM an S3 |
| `SERVO MODUL LEHNT ... AB: ...` | das Modul nahm die Anforderung nicht an; die zweite Hälfte nennt den Grund und was zu tun ist |

![Eine Abschaltung an S4](view:snode-fault)

## Aktuelle Einschränkungen

- Die Zeilen von KANÄLE (33px), PASS (27px) und BUS (27px) sind niedriger als die 48px der anderen Bedienelemente.
- Die kritische Grenze wird hier gezeigt und nicht hier eingestellt.
- Ein Einbruch, der kürzer als ein 50ms-Fenster ist, erscheint verkleinert.
- TEST bewertet keine Stellzeit: 50ms-Fenster messen keine Bewegungszeit. Die Auswahl bleibt nach einem Neustart nicht erhalten.
- Die 20 Zeilen pro Sekunde der Aufzeichnung sind nicht an Hardware gemessen.
- Ein Modul mit Platine 3 hat diese Seite und MODULSIGNAL EIN. Seine Ports stehen auf SERVO und OUTPUTS nicht zur Wahl.

## Verwandte Seiten

- [Servo](servo.md): LIVE, SWEEP, RUDER und die Läufe an einem Modulport.
- [Wireless](setup-wireless.md#das-servo-modul): das Modul binden und koppeln.
- [Ausgänge](outputs.md): was jeder Port trägt.
- [Der eigene Bildschirm des Servo Moduls](https://github.com/subtilitas/rcbench/blob/main/docs/Nodes-servo-de.md): seine Karten, seine Schiene und sein Menü.
- [Jede Zahl von SERVO MODUL](https://github.com/subtilitas/rcbench/blob/main/docs/Servo-de.md#servo-modul-die-kanäle-des-servo-moduls).
