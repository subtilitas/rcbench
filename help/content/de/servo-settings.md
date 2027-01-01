---
screen: none
title: Servo-Optionen
order: 21
---

# Servo-Optionen

OPTIONEN in der Fußleiste eines [SERVO](servo.md)-Bildschirms öffnet die Liste dieses Bildschirms. Die Liste des Hubs ist das Servoprofil aller Funktionen: AUSGANG und PRÜFLING; OPTIONEN auf LIVE öffnet dieselbe Liste. SWEEP, TEST, RUDER, RUDER AUTO, LIMIT RUN und HITEC haben eigene Listen, KST seine Seite EXPERT MODE. Ein Tippen auf die Typzeile von LIVE, SWEEP und RUDER öffnet das Profil an der Stelle der Liste mit TYP im Blick; ein Tippen auf die Zeile BEREICH der Karten BEREIT von LIMIT RUN und RUDER AUTO oder auf AUSGANG in der Liste von TEST öffnet es mit PULS MIN im Blick. SCHLIESSEN oben rechts in den Zeilen eines Laufs oder das Home-Feld führt zurück. Die Liste einer Funktion öffnet nur bei SERVO AUS; geht das Servo an, schließen sie und jede Seite mit Zeilen, samt Tastenfeld, Auswahl oder Warnung darüber; was dort getippt oder gewählt ist, gilt nicht. Die des Hubs öffnet jederzeit. Keine Liste öffnet, solange eine Sitzung ihren Port hält oder ein Finger noch auf einem anderen Bedienelement liegt. Eine Änderung in einer Liste gilt bis SPEICHERN in der Leiste als nicht gespeichert. Tippe auf eine Zahl für das Tastenfeld, auf eine Auswahl für deren Liste, auf einen Schalter zum Umschalten oder auf NAME für die Tastatur.

## AUSGANG, in der Liste des Hubs

![Die Liste des Hubs](view:servo-settings)

| Option | Bereich | Wirkung |
|---|---|---|
| TYP | STANDARD PWM, NARROW 760, WIDE, HELI CYCLIC, HELI TAIL 760 | wählt das Servoprofil |
| PULSRATE | Liste des Typs oder EIGENE EINSTELLUNG über das Tastenfeld | Häufigkeit der ausgegebenen Pulse |
| PULS MIN, PULS MITTE, PULS MAX | 400 bis 2500us; jedes Ende mindestens 50us von PULS MITTE entfernt | ordnet -90° MIN, 0° MITTE und +90° MAX zu |
| TRIMMUNG | -200 bis +200us, Schritte von 5us | wird zur Mitte addiert; ein Tipp öffnet das Tastenfeld mit `+/-` |
| WEG | 10 bis 90° | begrenzt den Hornweg je Richtung |
| UMKEHREN | EIN, AUS | kehrt die Zuordnung von Winkel zu Puls um |

| Typ | Mitte | Weg | Pulsraten |
|---|---|---|---|
| STANDARD PWM | 1500us | 1000-2000us | 50, 60, 100, 150, 200, 250, 300, 333Hz |
| NARROW 760 | 760us | 660-860us | wie STANDARD PWM |
| WIDE | 1500us | 800-2200us | wie STANDARD PWM, bis 312Hz |
| HELI CYCLIC | 1520us | 820-2220us | 50, 120, 200, 333Hz |
| HELI TAIL 760 | 760us | 410-1110us | 200, 333, 560Hz |

Zwischen Pulsende und nächstem Frame ist eine Pause nötig: mindestens 1ms bei STANDARD PWM, NARROW 760 und WIDE, 0,5ms bei den Heli-Typen. Eine Pulsrate ohne ausreichende Pause wird abgelehnt.

Die Optionen von AUSGANG gelten für die Sitzung. Jeder Neustart kehrt zu STANDARD PWM mit 50Hz zurück.

![Das Tastenfeld der TRIMMUNG, -25us getippt](view:servo-trim-keypad)

Das Tastenfeld für TRIMMUNG hat zwischen Dezimalpunkt und OK die Taste `+/-`. Sie setzt oder entfernt das Minuszeichen vor der Eingabe. OK nimmt -200 bis +200us an und rundet auf den nächsten Schritt von 5us: 13 wird 15, -12 wird -10. Bei -201 bleibt das Tastenfeld offen und hebt den Bereich in der Warnfarbe hervor.

## Die Warnung bei schnellen Raten

![KANN DAS SERVO ZERSTÖREN](view:servo-warning)

Ein Heli-Typ oder eine Pulsrate über 60Hz kann ein ungeeignetes Servo zerstören. Die Auswahl öffnet eine Warnung in der Gefahrfarbe und nennt den gewählten Typ oder die Rate. Halte 2s HALTEN ZUM ÜBERNEHMEN, um die Wahl anzuwenden. ABBRECHEN, Abrutschen mit dem Finger oder Verlassen der Seite verwirft sie. Ein aktiver gefährlicher Typ oder eine solche Rate bleibt auf der rechten Karte rot.

Die Kopfzeile von AUSGANG zeigt den Status der Pulsrate, in Warnfarbe, solange die Rate die Pins nicht erreicht hat:

| Hinweis | Bedeutung |
|---|---|
| `Aktiv: Ausgänge laufen mit 330Hz.` | Der IOmcu verwendet die Rate am aktiven Ziel. |
| `Die Pulsrate wird mit der nächsten Position an den IOmcu gesendet.` | Noch nicht geschrieben. |
| `ABGELEHNT: ...` | Ein Puls ist länger als der Frame, oder ein Pin teilt einen PWM-Slice mit anderer Rate. Die Pins behalten ihre Rate. |
| `Pulsrate unbekannt, kein IOmcu: Prüfe das CAN-Kabel.` | Kein IOmcu antwortet. |

## Die Liste von SWEEP

![Die Liste von SWEEP](view:servo-sweep-page)

| Option | Bereich | Vorgabe | Was sie tut |
|---|---|---|---|
| KURVE | RECHTECK, SINUS, DREIECK | SINUS | die Kurve von SWEEP und der Bewegungen des Tests |
| TEMPO | 0,05 bis 5Hz | 0,5Hz | Kurvenzyklen pro Sekunde |
| BEREICH | 10 bis 100% | 80% | der Anteil des Wegs, der durchfahren wird; der Bereich des automatischen Tests |
| Haltezeit | 0 bis 5000ms | 200ms | an jedem Ende gehalten; die Haltezeit des automatischen Tests |

## Die Optionen des automatischen Tests

![Die Liste OPTIONEN von TEST](view:servo-test-settings)

OPTIONEN in der Fußleiste von TEST oder ein Tippen auf BEREICH auf der Karte BEREIT von TEST öffnet die Liste des automatischen Tests, nur bei SERVO AUS. Sie hat 22 Zeilen unter sechs Überschriften; die Zeile jeder Überschrift sagt, was ihre Zeilen gerade bewirken, die von BEREICH die Enden des Laufs, `1100-1900us`. SPEICHERN in der Leiste behält eine Änderung; wer mit einer Änderung geht, wird nach SPEICHERN oder VERWERFEN gefragt. TEST ZURÜCKSETZEN setzt jede Zeile auf ihre Vorgabe und HV-SERVO auf AUS. Die Liste schließt, sobald das Servo angeht oder ein Lauf startet. Bereich und Haltezeit sind auch die von SWEEP, Name des Prüflings, Notiz zum Lauf und Bericht die des Hubs: je eine Einstellung, welche Liste sie auch setzt.

| Überschrift | Option | Bereich | Vorgabe | Was sie tut |
|---|---|---|---|---|
| SPANNUNGSSTUFEN | Stufe 4.8V, Stufe 6.0V | EIN, AUS | EIN | die Netzteilstufen |
| SPANNUNGSSTUFEN | HV-SERVO | EIN, AUS | AUS | fügt Stufe 7.4V und Stufe 8.4V hinzu; bei jedem Neustart aus |
| SPANNUNGSSTUFEN | Stufe 7.4V, Stufe 8.4V | EIN, AUS | EIN | die HV-Stufen; ein Druck nur mit HV-SERVO EIN |
| BROWN-OUT | Brown-out | EIN, AUS | EIN | führt den Lauf nach den Netzteilstufen aus |
| BROWN-OUT | Brown-out Mindestspannung | 2.0 bis 4.8V | 3.0V | letzte Spannung des Laufs; ein höherer minimaler Netzteilsollwert beendet ihn bereits dort |
| BROWN-OUT | Brown-out-Schritt | 0.1 bis 1.0V | 0.2V | Spannungsabnahme je Stufe; ein kürzerer letzter Schritt endet genau bei der Mindestspannung |
| GRENZWERTE | Blockierschwelle | 0.1 bis 5.0A | 1.50A | über diesem Strom gilt das Servo als blockiert |
| GRENZWERTE | Ruhestrom max | 0 bis 5.00A | 0, nicht geprüft | nicht bestanden über diesem Wert in Ruhe |
| GRENZWERTE | Haltestrom max | 0 bis 5.00A | 0, nicht geprüft | nicht bestanden über diesem Wert beim Halten eines Endes |
| GRENZWERTE | Stellzeit max | 0 bis 5000ms | 0, nicht geprüft | nicht bestanden über diesem Wert von Ende zu Ende |
| DAUER UND ZEITEN | Länge nach | ZEIT, BEWEGUNGEN | ZEIT | wie jede Netzteilstufe bemessen wird |
| DAUER UND ZEITEN | Testzeit | 5 bis 3600s | 60s | die Dauer einer Stufe; ein Druck nur bei Länge nach ZEIT |
| DAUER UND ZEITEN | Bewegungen | 1 bis 1000 | 20 | die Bewegungen einer Stufe; ein Druck nur bei Länge nach BEWEGUNGEN |
| DAUER UND ZEITEN | Haltezeit | 0 bis 5000ms | 200ms | an jedem Ende gehalten, im Test und bei SWEEP |
| DAUER UND ZEITEN | Einschwingzeit | 0 bis 10000ms | 500ms | Wartezeit nach einer Netzteilstufe vor dem Messen |
| BEREICH | Bereich | 10 bis 100% | 80% | der Anteil des Wegs, den die Bewegungen beiderseits von PULS MITTE abdecken |
| BEREICH | AUSGANG | das Profil | STANDARD PWM 50Hz 1000-2000 | Typ, Pulsrate und Pulsbereich in Kraft; ein Tippen öffnet das Profil |
| PRÜFLING | Name des Prüflings | bis 23 Zeichen | SERVO | steht über jedem Bericht |
| PRÜFLING | Notiz zum Lauf | bis 23 Zeichen | leer | der Zustand des Laufs, `greased` oder `200g on the horn`, in der Spalte `info` der Datei jedes Laufs, bis sie geändert wird ([Logs](logs.md#was-ein-lauf-schreibt)) |
| PRÜFLING | Bericht | EIN, AUS | EIN | ein Textbericht zu jeder Testaufzeichnung |

![NUR HV-SERVOS](view:servo-hv)

Ist HV-SERVO eingeschaltet und eine Stufe über 6.0V gewählt, ist 2s HALTEN: SERVO EIN + START ein Tipp, der zuerst NUR HV-SERVOS öffnet und die höchste Stufe nennt; dessen 2s HALTEN: SERVO EIN + START schaltet das Servo ein und startet.

## Der Brown-out-Lauf

![Die Liste bei BROWN-OUT](view:servo-brownout)

Nach den Netzteilstufen beginnt der Lauf bei 5.0V oder der niedrigeren Spannungsgrenze. Er senkt die Spannung jeweils um den Schritt bis zur Mindestspannung und endet bei der ersten Spannung ohne Bewegung. Die Zeile der Überschrift BROWN-OUT nennt den Lauf am geltenden Netzteil und die Zahl der Spannungen, höchstens 31: `Ab 5.00V abwärts in 0.20V-Schritten bis 3.30V, 10 Spannungen`. Liegt die Mindestspannung bei oder über der Startspannung, wird nur die Startspannung geprüft.

## Die Optionen des Endlagenlaufs

![Die Liste von LIMIT RUN an den Ausgängen des Prüfstands](view:servo-limits)

OPTIONEN in der Fußleiste von LIMIT RUN öffnet die Liste. Außerhalb eines PROG-PORTs sind MODUS, SERVO und SERVOPULSE gesperrt mit `Nur an einem PROG-PORT: wähle einen mit PORT`.

| Option | Bereich | Vorgabe | Wirkung |
|---|---|---|---|
| MODUS | NUR SUCHEN, SUCHEN + PROGRAMMIEREN | NUR SUCHEN | SERVO EIN + START sucht die Enden und programmiert optional LEFT ANGLE und RIGHT ANGLE. Ein Tippen schaltet um. |
| SERVO | KST/CHASERVO, HITEC D-SERIE, HITEC KLASSISCH | KST/CHASERVO | Nur bei PORT auf PROG PORT. Wählt Servoprogrammierung und Serie für die Sitzungen des Laufs ([Hitec-Servos](servo.md#hitec-servos)); ein Tippen öffnet die drei. Gehört dem Endlagenlauf, getrennt von RUDER AUTO; dieselbe wie die Zeile SERVO der Karte BEREIT. |
| Hitec-D-Empfang | PULL-UP, PRECHARGE | PULL-UP | Nur unter SERVO auf HITEC D-SERIE. Wie die IOmcu eine Antwort der D-Serie empfängt; die Einstellung der HITEC-Seite. |
| SERVOPULSE | BEHALTEN, 1000-2000 | BEHALTEN | Nur bei PORT auf PROG PORT und SERVO KST/CHASERVO. 1000-2000 setzt PULSE LOWER und PULSE UPPER vor der Suche auf 1000,0 und 2000,0us. |
| STROM | Grenzen von SUPPLY | SET A von SUPPLY | die Strombegrenzung des Laufs, SET A von SUPPLY, wo ein PD mini das Servo speist: ein Tippen öffnet das Tastenfeld von SUPPLY. Ohne PD mini `--`, gesperrt: die eigene Versorgung des Servos begrenzt den Strom |
| Warten vor PWM | 0 bis 10000ms | 100ms | vom Ende des Programmierens bis zum ersten Puls |
| Name des Prüflings | bis 23 Zeichen | SERVO | NAME des Hubs; steht über jedem Bericht |
| Notiz zum Lauf | bis 23 Zeichen | leer | die Notiz des Hubs; in der Spalte `info` der CSV des Laufs |
| Testaufzeichnungen | EIN, AUS | EIN | die von SETUP > SD CARD: AUS, ein Lauf schreibt weder LIMITnnn.CSV noch LIMITnnn.TXT |

Die Liste hat keine Spannung: ein Lauf programmiert mit 5,0V ([Die Versorgung: 5,0V](servo.md#die-versorgung-5-0v)). Die Liste von RUDER AUTO endet mit denselben Zeilen Name des Prüflings, Notiz zum Lauf und Testaufzeichnungen. Die Karten BEREIT beider Seiten haben zehn Zeilen, so viele, wie sie fassen; die Testaufzeichnungen sind dort eine Zeile der Liste und nur auf TEST eine Zeile der Karte.

## Die Grenzen von SUPPLY

Die aktiven Spannungs- und Stromgrenzen begrenzen Sollwerte und Laufstufen. Sie stehen unter der Karte von TEST in einer Taste wie `GRENZEN 21.00V 5.00A: SUPPLY ÖFFNEN`. Tippe darauf, um sie unter der Optionsliste von [SUPPLY](supply.md) einzustellen. Das Home-Feld führt zurück. Bei gesperrter Taste PORT ist die Taste grau, weil das Verlassen von SERVO das Servo ausschalten würde.

## PRÜFLING, in der Liste des Hubs

![NAME auf der Tastatur](view:servo-name)

| Option | Wirkung |
|---|---|
| NAME | Prüflingsname mit bis zu 23 Zeichen; steht über jedem Bericht. |
| Notiz zum Lauf | der Zustand des Laufs, bis 23 Zeichen, auf der Namenstastatur: steht in der Spalte `info` der Datei jedes Laufs, auch SERVO, MOTOR und SUPPLY, bis sie geändert wird; vorgegeben leer |
| BERICHT | Speichert neben jeder Testaufzeichnung einen Textbericht `ATESTnnn.TXT`, solange Testaufzeichnungen unter SETUP > SD CARD EIN ist. |

## SERVO-ETIKETT, in jeder Liste mit Name des Prüflings

![Die Liste SERVO-ETIKETT](view:servo-label-rows)
![Die Auswahl von SERVO-ID](view:servo-label-pick)

Die Listen des Hubs, von LIVE, TEST, LIMIT RUN und RUDER AUTO haben die Zeile SERVO-ETIKETT: das beschriftete Servo, unter dem der nächste Lauf abgelegt wird, in `Servos/<id>` auf der Karte. Die Zeile zeigt seine ID oder KEINE. Ein Tippen öffnet die Liste SERVO-ETIKETT, von allen fünf dieselbe; das Home-Feld führt zurück zu der Liste, aus der sie kam.

| Zeile | Wirkung |
|---|---|
| ID-Präfix | der Teil vor dem `-`, den NEUE ID nimmt, bis 17 Zeichen, vorgegeben `SERVO`; Leerzeichen an den Enden fallen weg; OK fordert sofort ein Speichern an |
| SERVO-ID | die ID des aktiven Servos oder KEINE; ein Tippen öffnet KEINE, die 6 neuesten IDs der Karte und ID TIPPEN. KEINE löscht es; eine ID macht es aktiv |
| NEUE ID | `NÄCHSTE` und die nächste ID, `NÄCHSTE KST_X10-00008`; ein Tippen macht sie, ihren Ordner und dieses Servo aktiv |
| Name des Prüflings | der Name, der unter der ID gedruckt wird, dieselbe Einstellung wie in den anderen Listen |
| DRUCKEN | das Etikett des aktiven Servos auf dem Drucker, der unter [Wireless](setup-wireless.md#der-etikettendrucker) gebunden ist: sein QR-Code, seine ID und der Name des Prüflings. Der Wert nennt den Drucker, folgt dann dem Auftrag, `SENDET 3/5`, und endet bei `GEDRUCKT, 293 ÜBRIG` oder dem Fehler, der auch ins Band geht |

ID TIPPEN öffnet die Tastatur mit dem gespeicherten Präfix und seinem `-`, für ein Servo, dessen Etikett nicht zur Hand ist. Sie nimmt 23 Zeichen, macht Kleinbuchstaben groß und kürzt nichts. Eine Eingabe, die keine ID ist, lehnt die Tastatur mit der verletzten Regel ab, etwa `5 aus 0-9, A-Z nach dem letzten -`. Eine angenommene ID wirkt wie ein Scan ihres Etiketts: dieselben Hinweise im Meldeband, der Name des Prüflings aus dem neuesten Lauf eines bekannten Servos, `NEU AUF DIESER KARTE` für eine ID, die die Karte nicht hat.

SERVO-ID und NEUE ID sind gesperrt, solange ein Lauf das aktive Servo hält, `LAUF AKTIV`. NEUE ID ist außerdem ohne Karte (`KEINE KARTE`), bei `ZZZZZ` (`KEINE FREIE ID`) und mit einem Präfix, das mit `.` beginnt, gesperrt; die Zeile nennt den Grund.

![DRUCKEN, der Drucker gebunden](view:servo-label-print)
![Das Etikett gedruckt: NOCHMAL DRUCKEN](view:servo-label-printed)

DRUCKEN heißt NOCHMAL DRUCKEN für ein Servo, dessen Etikett in dieser Sitzung gedruckt wurde, eine der letzten 8 gedruckten IDs, und für ein Servo, dessen ID gescannt oder getippt wurde; das Tippen ist dasselbe. DRUCKEN ist gesperrt ohne aktives Servo, ohne gebundenen Drucker, während einer Anfrage, bei SERVO oder MOTOR EIN oder wenn ein Lauf das Servo hält (`SERVO/MOTOR EIN: ERST AUSSCHALTEN`) und während eines Geräte-Updates. Ein Ergebnis bleibt bis zur nächsten Anfrage oder einem anderen Servo, auch nachdem die Liste verlassen wurde.

## Die Liste von RUDER und die Seite von KST

![Die Liste von RUDER mit eingeschaltetem Winkelsensor](view:servo-encoder)
![KST EXPERT MODE EIN](view:servo-dut-expert)

| Option | Ort | Wirkung |
|---|---|---|
| SENSOR-MITTE | Listen von LIVE und RUDER | Übernimmt per Tipp den aktuellen AS5600-Zählwert von 0 bis 4095 als Mitte, während das Servo neutral steht. Bei WINKELQUELLE IMU ohne Wirkung. |
| WINKELQUELLE | Listen von RUDER und RUDER AUTO | Ein Tippen öffnet die [Liste WINKELQUELLE](servo-rudder.md#die-winkelquelle): AS5600, die gefundenen IMUs und IMU SUCHEN. |
| KST EXPERT MODE | OPTIONEN auf KST | Ob der [Programmierer für KST- und Chaservo-Servos](servo-programmer.md#kst-expert-mode) DEAD BAND, BOOST, STRETCH, PAIRING LÖSEN und den Reiter GESPERRT zeigt; standardmäßig AUS, EIN nach 2s Halten, AUS mit einem Tipp. |

WINKELQUELLE wählt AS5600 oder IMU für die Laufwinkel. IMU-Winkel werden in AS5600-Zählschritten von 0,088° verwendet. Die Test-CSV nennt die Quelle in ihrer letzten Spalte `angle source`, beide Berichte in der Zeile `Winkelquelle:`.

Schalte den AS5600 an der Hornwelle unter [Sensoren](setup-sensors.md) ein oder aus. PORT-PWM, der Puls am Programmierport, wird ausschließlich im Eintrag PROG-PORT unter [Ausgänge](outputs.md#der-eintrag-prog-port) eingestellt.

## Die Taste PORT

![Die Taste PORT mit PROG-PORT](view:servo-target)
![Die Liste von PORT](view:servo-port)

Die Taste PORT über der Ausgangskarte nennt den angesteuerten Port, seinen Platz zuerst: am rbmod-Carrier Stecker und Position, an einem Modul den GPIO. Die Portzeile der Fußleiste wiederholt ihn. Tippe darauf für die Liste der Servoausgänge (als SERVO PWM zugeordnete Pins) und der 4 Programmierports. Eine Wahl setzt SERVO-TESTER wie der Eintrag PROG-PORT unter [Ausgänge](outputs.md#der-eintrag-prog-port) und wird gespeichert. Auf dem rbmod-Carrier nennt ein abgelehnter Port den Grund und nimmt keine Wahl an. Ohne Carrier und ohne als SERVO PWM gebundenen Pin lautet der erste Eintrag `OUTPUTS: KEIN PIN, OUTPUTS ÖFFNEN`: eine Wahl setzt OUTPUTS und öffnet [Ausgänge](outputs.md) auf dem Protokoll SERVO PWM, um einen zu binden. Das Home-Feld dort führt zum SERVO-Bildschirm zurück.

Bei SERVO oder MOTOR EIN und während des Einschaltens, während Sweep, automatischem Test oder Endlagenlauf und bei belegtem Programmierport ist die Taste grau und gesperrt; ein Tippen nennt die Sperre im Alarmband. Sie bleibt neben Listen, Seiten und Servoprogrammierung sichtbar.

![Der Eintrag PROG-PORT von OUTPUTS](view:outputs-port)

| Zeile | Bedeutung |
|---|---|
| `GPIO 4 SERVO PWM`, `GPIO 2 GPIO 4 SERVO PWM` | Als SERVO PWM zugeordnete GPIOs (General-Purpose Inputs/Outputs). Weitere Pins werden als Anzahl wie `+2` angezeigt. |
| `J2-1,2,4 SERVO PWM` | Dasselbe am rbmod-Carrier: J2 Positionen 1, 2 und 4. |
| `J1-1 PROG-PORT`, `J1-1 PROG-PORT PWM AUS` | J1 Position 1 des rbmod-Carriers, mit Puls und ohne. |
| `GPIO 13 PROG-PORT 1` | Programmierport 1 und sein Pin. |
| `GPIO 13 PORT 1 PWM AUS` | Port ist das Ziel, gibt aber keinen Puls aus, in der Warnfarbe. |
| `KEIN SERVO-PWM-PIN` | Kein Pin ist als SERVO PWM zugeordnet. |
| `PINS NICHT AUSGELESEN` | Zuordnung noch nicht ausgelesen. |
| `UNBEKANNT` | Programmierport-Page des IOmcu noch nicht ausgelesen. |
| `KEINE VERBINDUNG` | Kein IOmcu antwortet; der Tester sendet nichts. |

Die Taste folgt dem aktiven Ziel des IOmcu, nicht dem Einstellwert. Eine Änderung von SERVO-TESTER wartet auf einen ruhenden Prüfstand.

## Die Werte behalten

AUSGANG, HV-SERVO, MODUS des Endlagenlaufs und SERVOPULSE gelten nur für die Sitzung. SERVO des Endlagenlaufs und von RUDER AUTO werden bei der Wahl geschrieben. SWEEP, Optionen des automatischen Tests, PRÜFLING samt KST EXPERT MODE und ZIEL werden im NVS (nichtflüchtiger Speicher) gespeichert. Wie bei den Netzteiloptionen erfolgt das Schreiben im nächsten Frame, in dem SERVO, MOTOR und der Netzteilausgang aus sind. Eine Änderung in einer Liste schreibt SPEICHERN in ihrer Leiste.
