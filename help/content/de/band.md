---
screen: none
title: Statusband und STOP
order: 2
---

# Statusband und STOP

Das Statusband belegt die oberen 60px jeder Seite außer Splash, Busfehler-Seite, PANEL UPDATE und Fortschrittsanzeige des IOmcu-Updates. Es zeigt den Seitennamen und den Zustand des Prüfstands und enthält STOP.

## Was das Band zeigt

Von links nach rechts stehen das Home-Feld mit dem Seitennamen, die Status-Chips, ein "?" bei verfügbarer Hilfe und STOP am rechten Rand.

| Chip | Anzeige |
|---|---|
| VERBINDUNG, KEINE VERBINDUNG | ob der IOmcu auf dem CAN-Bus (Controller Area Network) antwortet |
| BENCH, SIM | BENCH, solange der IOmcu antwortet und die Seiten seine Ausgänge ansteuern; SIM, solange das Panel sein eigenes Modell berechnet |
| INJECT | ersetzt BENCH und SIM, solange ein Touch-Injector an der I2C-Adresse 0x14 (Inter-Integrated Circuit) antwortet; das Panel sucht ihn einmal beim Start |
| FEHLER 01 bis FEHLER 7F | ein vom IOmcu gemeldeter Fehlercode; ohne Fehler ist der Chip ausgeblendet |
| HWSTOP | rot an der Stelle von FEHLER, solange [SETUP > PANEL > Hardware-STOP](setup.md#panel) EIN ist und das Heartbeat-Bit (10) gesetzt ist: Der STOP-Taster des Prüfstands ist gedrückt oder sein Kabel unterbrochen |
| AKKU LEER, KEIN 4S | rot, mit [SETUP > PANEL > 4S-LiPo-Wächter](setup.md#panel) auf EIN: Der Akku am USB-C-Eingang des Prüfstands hat 12,0V oder weniger, 3,00V pro Zelle, oder der Eingang liegt über 17,0V. Der Kasten nennt die Spannung. Stecke den Akku ab; `4S`, wo die Reihe zu wenig Platz hat |
| Servo-ID | das aktive Servo, links der anderen Chips: das beschriftete Servo, unter dem der nächste Lauf abgelegt wird; in der Akzentfarbe, solange ein Lauf es hält; `-0000A`, wo die Reihe zu wenig Platz hat |
| SICHER, SIGNAL AUS, MOTOR EIN, SERVO EIN, SIGNAL EIN, STOP | ob alles aus ist oder welche Ausgänge Pulse bekommen; STOP, solange STOP gesetzt ist; PROG und BEWEGUNG, solange eine Programmierung einen Programmierport belegt oder ein Hitec-Servo bewegt |
| Laufzeituhr | die Laufdauer seit SERVO EIN oder MOTOR EIN in Minuten und Sekunden; nach dem Ausschalten bleibt die Dauer des letzten Laufs stehen |

Das Home-Feld führt zum [Menü](overview.md).

## Der Zustandschip

| Chip | Ausgänge mit Pulsen |
|---|---|
| SICHER | keine, und das Netzteil, PROG 5V und das Servo Modul sind aus. Ein direkt angesteckter Akku, ein Netzteil, das unter SUPPLY > OPTIONEN auf AUS steht, oder ein Servo Modul, das in SETUP auf AUS steht, kann trotzdem an sein |
| SIGNAL AUS | keine, aber vielleicht ist nicht alles aus: Eine Versorgung oder das Servo Modul ist an oder antwortet nicht, die Verbindung zum IOmcu fehlt, ein Port ist belegt, oder ein Fehler oder STOP steht an, auch am Servo Modul. Zeigt das Servo Modul `PANEL WEG` oder `STOP`, etwa nach einem Neustart des Panels, halte auf SERVO MODUL MODULSIGNAL EIN 2s, bestätige die Karte am Modul und tippe dann auf MODULSIGNAL AUS; zeigt das Modul schon PANEL ANNEHMEN, genügt dort `2s HALTEN: ANNEHMEN` |
| PROG 2 (bernsteinfarben) | der Programmierport, den eine KST-, HITEC-, YGE- oder ESC-Sitzung belegt, am rbmod-Carrier nach seinem Steckplatz, `PROG J1-3`, oder nach seinem GPIO, `PROG GPIO 13`, solange die Version des Carriers nicht ausgelesen ist; er bleibt belegt, wenn der Bildschirm der Sitzung verlassen wird, und das Einschalten ist bis VERLASSEN oder PIN ZURÜCK auf ihrer Seite gesperrt. `PROG BELEGT`, solange die Sitzung den Pin eines Ausgangs oder einen Port des Servo Moduls belegt, und solange die Nummer des Ports nicht bekannt ist |
| BEWEGUNG (roter Rand, Blitz) | das Servo, das [SERVO BEWEGEN](servo-programmer.md) am belegten Port bewegt, obwohl SERVO AUS ist |
| MOTOR EIN | die Gas-Ausgänge, eingeschaltet durch MOTOR EIN auf MOTOR & ESC oder durch einen Stick-Lauf unter PROGRAMMIEREN |
| SERVO EIN | die Servoausgänge und ein pulsender PROG-PORT, eingeschaltet auf SERVO |
| SIGNAL EIN | alle zugeordneten Ausgänge, bei einem IOmcu älter als 0.18.0 |

Erhält ein Kanal 500ms lang keinen Befehl, nimmt er auch bei SERVO EIN oder MOTOR EIN seine Ruheposition ein: Gas geht auf 0%, ein Servo auf die Mitte seines Wegs.

Ältere deutsche Versionen und das englische Panel zeigen andere Wörter für dieselben Tasten und Zustände:

| Altes Wort | Auf dem deutschen Panel | Bedeutung |
|---|---|---|
| ARM | SERVO EIN oder MOTOR EIN | 2s halten schaltet die Pulse ein |
| DISARM | SERVO AUS oder MOTOR AUS | ein Druck schaltet sie aus |
| ARMED | SERVO EIN oder MOTOR EIN | Pulse sind an: Servo oder Motor können sich bewegen |
| SAFE | SICHER oder SIGNAL AUS | SICHER: alles ist aus. SIGNAL AUS: keine Pulse, aber vielleicht ist nicht alles aus |

Auf der Seite SERVO MODUL heißen sie MODULSIGNAL EIN und MODULSIGNAL AUS. Protokoll, Konsole und CSV-Dateien behalten die englischen Wörter.

## STOP

STOP wirkt auf jeder Seite mit Statusband. Ein Druck schaltet sofort alle Ausgänge, den Netzteilausgang und die 5V der Programmierports aus. STOP bleibt gesetzt. Ein Seitenwechsel, ein gelöschter Alarm, die Rückkehr der Verbindung oder ein Halten von SERVO EIN oder MOTOR EIN löst ihn nicht.

![Ein gesetzter STOP und sein Kasten](view:band-stop)

- Ein gesetzter STOP bleibt rot mit hellem Rahmen (dunkel im hellen Thema). Die Taste zeigt `GESTOPPT` über `2s HALTEN ZUM LÖSEN`, der Zustandschip zeigt STOP. SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V EIN, VERBINDEN und der Start eines Tests oder Laufs werden mit `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.` abgelehnt. Diese Meldung verschwindet im Frame nach dem abgeschlossenen Lösen aus dem Band.
- Halte STOP 2s, um ihn zu lösen. Die Füllung wechselt dabei von Rot zur Farbe des Rahmens. Das Panel wartet anschließend, bis der IOmcu alle Ausgänge als aus meldet, frühestens 500ms nach dem letzten STOP. Dann sendet es wieder den Heartbeat. Danach bleibt alles aus. Zum Einschalten jedes Ausgangs musst du dessen Taste erneut halten.
- Antwortet der IOmcu nicht innerhalb von 2s, bleibt STOP gesetzt. Das Alarmband meldet `STOP nicht gelöst: IOmcu meldete nicht binnen 2s alles aus. Halte STOP noch einmal 2s.` Halte STOP erneut.
- Ein Halten, in das eine zweite Berührung von STOP oder ein Touch-Aussetzer fällt, löst nichts. Das Alarmband meldet `STOP nicht gelöst: Zweite Berührung oder Touch-Aussetzer im Halten. Halte STOP 2s erneut.`
- Jeder Druck auf STOP stoppt erneut. Zum Lösen muss ein Finger die vollen 2s auf STOP bleiben. Loslassen vor 2s zeigt `Halte 2s, um den STOP zu lösen.`. Abgleiten von STOP, ein zweiter Finger auf dem Band, ein Seitenwechsel, verlorene Touch-Ereignisse oder ein 100ms lang nicht antwortender Touch-Controller verhindern das Lösen.
- Ein Neustart des Panels löst den Stopp. Nach dem Start sind SERVO, MOTOR und alle Ausgänge aus.

- STOP reagiert sofort, wenn der Finger auf der Taste aufsetzt. Hineingleiten vom übrigen Bildschirm löst keinen Stopp aus. Wer auf STOP aufsetzt und danach wegrutscht, hat den Stopp bereits ausgelöst.
- STOP reagiert auch auf einen zweiten Finger, während der erste einen Regler zieht. Die Ziehbewegung endet mit dem Druck auf STOP.
- Bei geöffnetem Hilfefeld eines Chips schließt STOP das Feld und stoppt sofort.

## Hilfe zu den Chips

![Der Kasten unter dem Chip VERBINDUNG](view:band-link)
![Der Kasten unter dem Chip SICHER](view:band-safe)

Tippe auf einen Chip, um sein Hilfefeld zu öffnen. Es erklärt den aktuellen Zustand und was du tun kannst. Das Feld ist 640px breit und erscheint 4px unter dem Band. Ein Tipp auf einen anderen Chip wechselt zu dessen Hilfe. Andere Berührungen schließen das Feld, ohne die darunterliegende Bedienung auszulösen. Ausgenommen sind SERVO AUS, MOTOR AUS, NETZTEIL AUS, ABBRECHEN eines Stick-Laufs, TEST BEENDEN und LAUF BEENDEN: Sie wirken mit demselben Druck. Ein Seitenwechsel schließt das Feld ebenfalls. Solange es offen ist, folgt der Text dem aktuellen Zustand.

![Der Kasten unter MOTOR EIN](view:band-armed)
![AM MODUL HALTEN: Die Karte des Moduls wartet auf das Halten](view:band-node-confirm)
![MODUL VERLOREN: ein STOP durch einen Fehler des Servo Moduls](view:band-node-lost)

![VERBINDUNG mit 37 abgelehnten Link-Frames](view:band-link-refused)

Hat der IOmcu seit dem Einschalten Verbindungsframes abgelehnt, zeigt das Hilfefeld von VERBINDUNG am Ende ihre Anzahl, etwa `Abgelehnte Verbindungsframes: 37`.

## FEHLER-Codes

![Der Kasten von FEHLER mit drei gesetzten Bits](view:band-fault)

Das Hilfefeld von FEHLER ist 1008px breit und erstreckt sich über das Panel. Jedes gesetzte Bit hat einen eigenen Absatz:

| Code | Name | In diesem Release gesetzt, wenn |
|---|---|---|
| 01 | LINK_SILENT | der IOmcu 200ms keine Anfrage gehört und alle Ausgänge ausgeschaltet hat; bleibt bis zum nächsten Einschalten, bis zum 2s-Halten von EIN einer Versorgung oder bis zum Lösen von STOP |
| 02 | OVERCURRENT | nie |
| 04 | OVERTEMP | nie |
| 08 | STALL | nie |
| 10 | HEARTBEAT | die Sicherheitsleitung vom Panel steht, obwohl das Panel sie treibt: bei gedrücktem Not-Aus oder offener Heartbeat-Leitung; ein gesetzter STOP zeigt stattdessen STOP |
| 20 | VERSION | nie |
| 40 | STORE_OFF | der IOmcu kann in diesem Start nicht in seinen Flash schreiben, oder sein letztes Speichern ist gescheitert; Einstellungen, die er bekommt, gelten bis zu seinem Neustart. SPEICHERN auf SETUP speichert erneut |
| 80 | WATCHDOG | der Watchdog des IOmcu hat ihn neu gestartet, nachdem seine Hauptschleife 500ms stand; die Pulse sind aus, der Ausgang des Netzteils geht erst danach aus, und das Alarmband zeigt `DER IOMCU HING UND STARTETE NEU: PULSE AUS. SCHALTE NEU EIN; KOMMT ES WIEDER, MELDE ES`; bleibt bis zum nächsten Einschalten |

Bei einem Bit, das dieses Release nicht setzt, fordert das Hilfefeld dazu auf, beide Platinen mit demselben Release zu flashen.

## HWSTOP

![HWSTOP und sein Kasten](view:band-hwstop)

Ein STOP-Taster am Prüfstand liegt in der Heartbeat-Leitung zwischen Panel und IOmcu. Ein gedrückter Taster und ein unterbrochenes oder abgezogenes Kabel öffnen beide die Leitung, und der IOmcu setzt Bit 10, HEARTBEAT. Mit SETUP > PANEL > Hardware-STOP auf AUS, der Vorgabe, zeigt das Band `FEHLER 10`. Mit EIN zeigt das Band an der Stelle von FEHLER einen roten Chip `HWSTOP`.

- Der Prüfstand reagiert in beiden Fällen gleich: Motor- und Servoausgänge und der PD-mini-Ausgang sind aus, und das Einschalten ist gesperrt.
- HWSTOP unterscheidet einen gedrückten Taster nicht von einem unterbrochenen Kabel. Verschwindet es nach dem Lösen des Tasters nicht, prüfe das Kabel und seine Stecker.
- Zum Aufheben löse den Taster oder repariere das Kabel. HWSTOP verschwindet 80 bis 180ms, nachdem die Leitung wieder geschlossen ist, ohne dass du etwas einschaltest: Der IOmcu vertraut der Leitung nach 4 guten Heartbeat-Intervallen von 20ms, und solange HWSTOP steht, liest das Panel den Status des IOmcu alle 50ms statt alle 500ms.
- Bei SERVO EIN oder MOTOR EIN gedrückt beendet der Taster den Lauf: Das Panel nimmt das Ausschalten des IOmcu als Stopp, der Zustandschip zeigt SIGNAL AUS, und das Panel hält seinen eigenen Heartbeat 300ms an. Ein in dieser Zeit gelöster Taster lässt HWSTOP bis etwa 700ms nach dem Drücken stehen; später gelöst verschwindet HWSTOP wie oben.
- Danach bleibt alles aus. Halte SERVO EIN oder MOTOR EIN 2s, um wieder einzuschalten.
- Gleichzeitig gesetzte weitere Bits stehen im Kasten von HWSTOP, der wie der von FEHLER über das Panel reicht. Sobald HWSTOP verschwindet, zeigt das Band sie wieder als FEHLER-Code.
- Solange der eigene STOP des Panels gesetzt ist, während sein Lösen läuft und 1000ms danach hält das Panel den Heartbeat selbst an, und das Band zeigt weder HWSTOP noch FEHLER 10.

## Servo-Chip

![Der Servo-Chip und sein Kasten](view:band-servo)

Ein Scan des Etiketts eines Servos macht es zum aktiven Servo; NEUE ID und eine Wahl aus den letzten IDs tun dasselbe. Der Chip zeigt seine ID auf jeder Seite, ein Neustart löscht es. Ein Scan wechselt keine Seite und startet nichts.

- Während eines Laufs hat der Chip die Akzentfarbe als Fläche, und ein Scan eines anderen Etiketts wird abgelehnt: `LAUF AKTIV: ER BLEIBT BEI KST_X10-0000A. NACH DEM LAUF SCANNEN.` Scanne nach dem Lauf erneut.
- Ein Code, der nicht genau eine ID ist, zeigt `KEINE SERVO-ID:` und seine ersten 24 Zeichen. Kleinbuchstaben, Leerzeichen und ein fehlender Bindestrich werden nicht umgewandelt oder gekürzt.
- Dasselbe Etikett erneut innerhalb 3,0s wird verworfen; nach 3,0s sagt der Hinweis `BEREITS AKTIV`.

## Screenshot

Halte die unmarkierte Lücke zwischen Home-Feld und Chips 1s lang. Nach 1s meldet das Band `Screenshot aufgenommen.`; das anschließende Loslassen löst nichts weiter aus. Ein Druck auf einen Chip, das Home-Feld, "?" oder STOP nimmt keinen Screenshot auf. Herausgleiten aus der Lücke, ein zweiter Finger oder ein verlorener Touch bricht die Geste ab.

Der Screenshot zeigt die aktuelle Anzeige samt Band und geöffneten Feldern, Listen oder Tastenfeldern. Die Aufnahme erfolgt auch bei SERVO EIN oder MOTOR EIN sofort und beeinflusst keinen Ausgang. STOP, SERVO AUS und MOTOR AUS bleiben aktiv. Im Speicher liegt jeweils ein Bild; eine weitere Aufnahme ersetzt es, ein Neustart verwirft es. Splash, Busfehler-Seite, PANEL UPDATE und Fortschrittsanzeige des IOmcu-Updates haben kein Band und unterstützen diese Geste nicht.

![Das Popup des Screenshots](view:shot-popup)

Das Speicher-Popup wartet, bis der Prüfstand ruht: SERVO und MOTOR AUS, Netzteilausgang und PROG 5V aus, kein belegter Port, keine Programmiersitzung, kein Sweep, Test, Lauf, Update, FEHLER oder offene Aufzeichnung. Die Verbindung muss bestehen, außer der Prüfstand läuft in der Simulation. Entfällt eine dieser Bedingungen, schließt sich das Popup. Das Bild bleibt gespeichert und wartet, bis alle Bedingungen wieder erfüllt sind.

- Ändere den Namen mit der Tastatur, bis zu 55 Bytes. Die Vorgabe ist `SHOT` mit der nächsten Nummer. Die Endung `.PNG` bleibt fest. `<-`, `->` und ein Tippen in den Namen bewegen den Cursor, wie auf [FILES](files.md).
- `SPEICH.` schreibt `screenshots/<Name>.PNG` auf die Karte und legt einen fehlenden Ordner an. Bereits vergebene Namen werden abgelehnt; keine Datei wird überschrieben.
- ABBRECHEN verwirft das Bild. Scheitert das Speichern, etwa bei fehlender oder voller Karte, bleibt das Popup mit dem Bild geöffnet.
- Die Datei ist ein PNG (Portable Network Graphics) mit 1024 x 600px, das du im Browser oder auf einem PC ansehen kannst. Sie erscheint in [FILES](files.md) und auf der WLAN-Seite.

## Die Bildschirmhilfe

![Die Hilfe des Menüs auf Seite 1](view:help-overview)

"?", 8px links von STOP, öffnet die Hilfe zur aktuellen Seite. Das Menü, MOTOR & ESC mit ESC STICK, SUPPLY, SERVO mit KST und HITEC, RECEIVER, SERVO MODUL, OUTPUTS, SETUP, LOGS, FILES, WI-FI und UPDATES haben eine Hilfe; die anderen Seiten haben kein "?". Jede Hilfeseite markiert bis zu 5 Bedienelemente mit Nummern und Eckmarkierungen. Eine Nummer steht neben oder auf ihrem Bedienelement, wo sie keinen Text der Seite verdeckt. Ein Feld von 480 x 488px auf einer Bildschirmhälfte nennt ihre Namen und Funktionen, mit höchstens 3 Zeilen pro Bedienelement. Die andere Hälfte läuft weiter. In der letzten Zeile steht die Adresse dieser Hilfe.

- VORIGE und NÄCHSTE blättern durch die Hilfe. Sie ersetzen das Home-Feld im Band und bleiben auf jeder Seite an derselben Stelle. Wiederholtes Tippen auf dieselbe Position blättert weiter. SCHLIESSEN unten im Hilfefeld oder "?" schließt die Hilfe.
- Ein Tipp an eine andere Stelle schließt die Hilfe, ohne die darunterliegende Bedienung auszulösen.
- STOP schließt die Hilfe und stoppt sofort. SERVO AUS, MOTOR AUS, NETZTEIL AUS, ABBRECHEN eines Stick-Laufs, TEST BEENDEN und LAUF BEENDEN wirken ebenfalls mit demselben Druck.
- Der Drehknopf hat bei geöffneter Hilfe keine Wirkung.
- Bei SERVO EIN oder MOTOR EIN zeigt die Hilfe nur Seiten, die weder ein Bedienelement zum Anhalten eines Ausgangs noch eine ZIEL-Zeile verdecken.
- Auf SUPPLY und SERVO fehlen die Hilfeseiten, deren Hilfefeld NETZTEIL AUS verdeckt, solange der Netzteilausgang an ist. Während ein Test, ein Endlagenlauf oder AUTO läuft, bietet SERVO keine Hilfeseite: sein Stopp bleibt sichtbar.

![Die Hilfe von SERVO auf Seite 1 in LIVE](view:help-servo)
![Die Hilfe von SUPPLY auf Seite 1 in LIVE](view:help-supply)

Auf KST und HITEC kommen zuerst die Hilfeseiten der Sitzung, mit dem Hilfefeld rechts: auf dem Reiter SERVO VERBINDEN und das Auslesen, dann die Dateien, ZURÜCKSPIELEN und n WERTE SCHREIBEN; auf einem anderen Reiter seine Werte. Danach folgt die Hilfeseite zur Karte BEREIT, mit dem Hilfefeld links. Die Hilfeseiten der Sitzung fehlen, solange die Zeile der Versorgung in der Karte BEREIT EIN zeigt und solange eine Liste, ein Tastenfeld, eine Seite oder eine Tastatur der Sitzung offen ist. Auf HITEC gibt es keine Hilfeseite, solange SERVO BEWEGEN das Servohorn fährt: Jedes Hilfefeld verdeckt einen Teil seines EIN.

![Die Hilfe von KST auf Seite 1](view:help-servo-kst)

MOTOR & ESC hat eine Hilfeseite für LIVE oder die Liste von PROGRAMMIEREN mit dem Hilfefeld rechts, dann die Hilfeseite der rechten Spalte mit dem Hilfefeld links: ZIEL, die Messwerte, SPITZENWERTE ZURÜCKSETZEN, MOTOR EIN und OPTIONEN. Jedes Hilfefeld verdeckt einen Teil von MOTOR EIN und MOTOR AUS, daher bietet MOTOR & ESC nur bei MOTOR AUS Hilfeseiten. Über ESC STICK hat die Hilfe zwei Seiten zur Liste der Hersteller oder Modelle und zwei zu einem Profil: ZURÜCK, ein Punkt und der Hinweis, warum START nicht geht, dann die Stufentasten, MANUELLER EINGRIFF NÖTIG, START und OPTIONEN. Ein Lauf, sein Ergebnis, die Warnung vor dem Start, die Handgriffe und die Tastatur der Suche haben keine Hilfeseiten.

![Die Hilfe von MOTOR & ESC auf Seite 1 in LIVE](view:help-motor)
![Die Hilfe von ESC STICK auf Seite 1 bei einem Profil](view:help-motor-stick)

RECEIVER hat zwei Seiten zu jedem Reiter, SERVO MODUL zwei zu jedem Reiter und zu einem Kanal, drei auf TEST nach einem Lauf. Eine Seite fehlt, solange ihr Feld SERVO AUS, MODULSIGNAL AUS, DURCHLEITUNG AUS, SCHIENE AUS oder das AUS eines Ports verdeckt. VERSORGUNG von SERVO MODUL hat nur Seiten, solange die Schiene und jeder Port aus sind: ALLE PORTS AUS liegt unter jedem der beiden Felder.

![Die Hilfe von RECEIVER auf Seite 1](view:help-receiver)
![Die Hilfe von SERVO MODUL auf Seite 1](view:help-servo-node)

OUTPUTS, SETUP, LOGS, FILES, WI-FI und UPDATES haben eigene Hilfeseiten für jeden Zustand: Kacheln, Liste und SENSORS auf SETUP, Platinenansicht, Eintrag PROG PORT und Rasteransicht auf OUTPUTS, Dateiliste, Importansicht und Grafik auf LOGS, die Spalten auf FILES, WLAN aus und an auf WI-FI, die Seite, ihre Optionsliste, EINZELNE UPDATES und die Seite der Funkgeräte auf UPDATES. Auf Hilfeseite 1 steht das Hilfefeld rechts. Ein Bedienelement, das das Hilfefeld zum Teil verdeckt, wird markiert, wo es sichtbar ist. Diese Seiten steuern keinen Ausgang an, daher bleiben alle ihre Hilfeseiten auch bei SERVO EIN oder MOTOR EIN sichtbar.

![Die Hilfe von SETUP auf Seite 1](view:help-setup)
![Die Hilfe von OUTPUTS auf Seite 1](view:help-outputs)
![Die Hilfe von LOGS auf Seite 1](view:help-logs)
![Die Hilfe von FILES auf Seite 1](view:help-files)
![Die Hilfe von WI-FI auf Seite 1](view:help-wifi)
![Die Hilfe von UPDATES auf Seite 1](view:help-updates)

## Das Alarmband

![Ein Alarm am unteren Rand des Menüs](view:overview-alert)

Eine Störung, die die geöffnete Seite nicht anzeigt, erscheint in einem roten, 44px hohen Band am unteren Bildschirmrand. Es verdeckt die darunterliegenden Inhalte. SERVO EIN, MOTOR EIN und die Bedienelemente zum Anhalten des Prüfstands enden oberhalb des Bands.

- Eine Nummer am Ende, etwa `(Problem 34)`, ist sein Eintrag auf [Probleme und Lösungen](problems.md): Suche auf der Seite danach.
- Ein Alarm verschwindet nach 30s. Ein neuer Alarm beginnt diese Zeit erneut. Der Hinweis einer [Halte-Taste](#halte-tasten) erscheint dagegen 4s lang in Bernsteinfarbe und weicht einem Alarm.
- Grün heißt 4s lang: Was du verlangt hast, hat geklappt, etwa `ASW 28 GESPEICHERT` auf [MODELL](plane.md). Ein Alarm und ein Hinweis gehen vor. Das Ende eines gelungenen Updates bleibt 30s lang grün.
- Tippe auf das Band, um den Alarm vorzeitig zu löschen. Am rechten Rand steht ein `x`. Die Seite darunter erhält weder diesen Tipp noch die Berührung eines zweiten Fingers auf dem Band.
- SERVO AUS, MOTOR AUS, NETZTEIL AUS, ABBRECHEN eines Stick-Laufs, TEST BEENDEN und LAUF BEENDEN liegen oberhalb des Bands. Ein Druck darauf führt die Aktion aus; der Alarm bleibt. Das Band blockiert Berührungen von SERVO EIN, MOTOR EIN und NETZTEIL EIN, soweit sie darunterliegen.
- Die beim Start angezeigte Meldung "Der Touchscreen antwortet nicht: Einschalten gesperrt. Schalte das Panel aus und ein." bleibt bis zum Neustart und hat kein `x`.
- "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (PANIC)." oder "Panel neu gestartet: Versorgungsspannung eingebrochen (BROWNOUT). Prüfe Kabel und Netzteil." erscheint nach einem Start, dem ein Fehler vorausging. Der Grund jedes Starts steht in `BENCH/RCBENCH.LOG` auf der Karte.

## Halte-Tasten

Eine Halte-Taste wirkt nach 2s Berührung. PROG 5V EIN, n WERTE SCHREIBEN und jede Taste mit der Beschriftung `2s HALTEN: ...` oder `2s HALTEN ZUM ...` verwenden diese Geste. Loslassen vor 2s sendet keinen Befehl. Stattdessen erscheint der Hinweis 4s lang in Bernsteinfarbe im Alarmband, etwa `Halte 2s, um einzuschalten.`.

- Der Hinweis erscheint nur, wenn du den Finger auf der Taste loslässt. Er erscheint nicht nach dem Herausrutschen, bei verlorenem Touch, bei einer Berührung mit einem zweiten Finger oder auf einer Seite ohne Statusband.
- Nach 2s oder länger ist die Aktion bereits ausgelöst; beim Loslassen erscheint kein Hinweis.
- Ein kurzer Tipp ist keine Störung. Deshalb ist der Hinweis eine Mitteilung und kein Alarm. Ein Tipp auf das Band löscht ihn vorzeitig. Ein bestehender Alarm verdeckt den Hinweis, und ein neu eintreffender Alarm ersetzt ihn.
- STOP löscht den Hinweis sofort, ebenso ein neuer FEHLER-Code oder ein fehlerbedingtes Ausschalten von SERVO oder MOTOR.
- Die Hinweise stehen jeweils nach `Halte 2s, um`: `einzuschalten.`, `den Ausgang einzuschalten.`, `zu übernehmen.`, `den Test zu starten.`, `den Endlagenlauf zu starten.`, `freizugeben.`, `zu schreiben.`, `zurückzuspielen.`, `fortzufahren.`, `zu verlassen.`, `zu laden.`, `den Port freizugeben.`, `zu reparieren.`, `zu starten.`, `zu installieren.`, `zu laden und zu installieren.`, `den IOmcu zu aktualisieren.`, `alle Pin-Zuordnungen zu löschen.` und `den STOP zu lösen.`
- Jede Halte-Taste blitzt auf, sobald ihr Halten vollständig ist: die ganze Taste weiß, schwarz, dann in ihrer neuen Farbe, zweimal, 50ms je Farbe, 300ms insgesamt. Das Aufblitzen beginnt mit dem Halten, nicht mit der Antwort des Prüfstands. Eine Taste, die mit ihrem Halten verschwindet, etwa `2s HALTEN ZUM ÜBERNEHMEN` einer Warnung, blitzt dort, wo sie war.

## Tastenfarben

Die Füllung einer Taste sagt, was ein Druck mit einem Ausgang macht.

| Füllung | Bedeutet | Tasten |
|---|---|---|
| grün | ein Druck schaltet einen Ausgang ein, startet einen Lauf oder schreibt ein Servo | SERVO EIN, MOTOR EIN, NETZTEIL EIN, PROG 5V EIN, `2s HALTEN: SERVO EIN + START` auf TEST, RUDER AUTO und LIMIT RUN, ZENTRIEREN und SWEEP, 1000us, ZENTRIEREN und 2000us des Ruders, VERBINDEN, n WERTE SCHREIBEN, DURCHLEITUNG EIN; auf SERVO MODUL SCHIENE EIN, MODULSIGNAL EIN und das EIN eines Ports |
| rot | ein Ausgang, SERVO oder MOTOR ist EIN oder ein Schreiben läuft; ein Druck hält es an. Keine voll rote Taste startet, speichert, löscht oder verlässt | SERVO AUS, MOTOR AUS, MODULSIGNAL AUS, NETZTEIL AUS, DURCHLEITUNG AUS, SCHIENE AUS, LAUF BEENDEN, PAUSE während eines Sweeps, ABBRECHEN; STOP immer |
| bernstein | läuft oder wartet, noch nichts aktiv | PAUSIERT, WARTEN, `BEI STILLSTAND`; n WERTE SCHREIBEN geht über sein 2s-Halten von Grün nach Bernstein über |
| grau, blasse Beschriftung | nimmt gerade keinen Druck an | ein Tipp auf ein graues `2s HALTEN: SERVO EIN + START` zeigt den Grund 4s im Alarmband |
| neutral | ändert einen Wert, öffnet eine Seite oder gibt einen Port zurück | `-` `+`, Wertfelder, KATEGORIE ZURÜCKSETZEN, VERWERFEN, MAX LÖSCHEN, NULLPUNKT des Ruders, VERLASSEN, Kacheln, ÖFFNEN, SCHLIESSEN; ein gewählter Reiter ist cyan |

LÖSCHEN auf FILES und LOGS und `NICHT GESPEICHERT` auf SETUP sind neutral mit roter Beschriftung.

ZURÜCK geht einen Schritt zurück und verliert nichts, SCHLIESSEN schließt, was über einer Seite liegt, ABBRECHEN verwirft eine Eingabe oder beantwortet eine Frage mit Nein, VERLASSEN beendet eine Sitzung mit einem Servo oder ESC.

## Berührungen nahe am Band

- Eine auf dem Band begonnene Berührung bleibt dem Band zugeordnet. Ziehst du den Finger in die Seite darunter, bewegt er dort nichts.
- Ziehst du eine auf der Seite begonnene Berührung nach oben ins Band, gilt sie an der letzten Position innerhalb der Seite als losgelassen. Ein Schieberegler oder das SERVO-Drehrad behält den dortigen Wert. Eine Haltegeste auf SERVO EIN, MOTOR EIN oder NETZTEIL EIN wird abgebrochen.
- NETZTEIL AUS, PROG 5V AUS, SERVO AUS, MOTOR AUS und TEST BEENDEN in der Fußleiste von TEST wirken bereits beim Aufsetzen: Ziehen und Loslassen ändern nichts.
- Ein Druck auf das Statusband, STOP oder Alarmband beendet die Ziehbewegung eines anderen Fingers an einem Schieberegler oder am SERVO-Drehrad.
